// genesis_export: creatures and plants as engine-ready GLB for Blender, Unity and Unreal
// (docs/export.md).
//
//   genesis_export asset <vector.json> <out.glb> [--name N] [--seed N] [--gravity G] [--mechanics F] [--blend] [--tubes] [--static] [--usdz] [--usda]
//   genesis_export world <request.json|preset> <out-dir> [--seed S] [--budget SEC] [--usdz] [--creatures-only] [--plants-only]
//   genesis_export wild <request.json|preset> <out-dir> [--seed N] [--texture 512] [--only NUMBER|pNUMBER] [--people] [--no-sea] [--no-plants] [--list]
//
// `asset` meshes one morphospace/1 vector (animal or plant) and writes out.glb plus out.glb.json
// (gait speed, clips, bones, faces). Animals get the SDF mesher (src/Bake.h, with its
// resolution ladder) and their Walk / Swim / Flap / ... clips; plants and --tubes get per-part
// tubes (src/MorphTubes.h) and, with --static or for plants, a static mesh. --usdz also writes
// out.usdz (one package), --usda out.usda with its textures in textures/ (src/MorphUsd.h).
//
// `world` asks the genesis plugin for a world (method `world`, as the demo scene does), takes every
// breed the scene would bake (examples/scene/Lineage.h: grazer lines, one predator / flyer / crawler /
// swimmer per viable plan) and every viable plant layer, and exports each one by running `asset` in a
// child process (a mesher crash, or a mesh slower than --budget seconds, default 120, costs one
// asset, which is then retried with tubes). It writes
// <out-dir>/creatures/*.glb, <out-dir>/plants/*.glb and <out-dir>/world.json, the manifest.
//
// `wild` writes the generated animals and plants of the planet (src/Wildlife.h, src/WildFlora.h, those games get from
// kit::populate and kit::flourish): <out-dir>/<number>_<niche>.glb with pictures, skin, clips and coarser copies,
// <out-dir>/p<number>_<layer>.glb, and <out-dir>/wild.json.
#include "Bake.h"
#include "Kit.h"
#include "Lineage.h"
#include "engine/platform/Plugins.h"
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#ifndef _WIN32
#include <unistd.h>
#endif

namespace fs = std::filesystem;
namespace pj = aiverse::plugins::json;
using namespace aiverse::genesis::scene;
namespace mo = aiverse::genesis::morph;
namespace bodyplan = aiverse::genesis::bodyplan;

namespace {
std::string slurp(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    if (!f) throw std::runtime_error("cannot read " + p.string());
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}

void put(const fs::path& path, const std::string& bytes) {
    const fs::path tmp = path.string() + ".part";
    {
        std::ofstream out(tmp, std::ios::binary);
        out << bytes;
        if (!out) throw std::runtime_error("cannot write " + tmp.string());
    }
    fs::rename(tmp, path);
}

std::string quote(const std::string& s) {
    std::string out = "\"";
    for (char c : s) {
        if (c == '"' || c == '\\') out += '\\';
        out += c;
    }
    return out + "\"";
}
// One argument for the system shell (paths, names): POSIX double quotes or a cmd.exe quoted path.
std::string shellArg(const std::string& s) {
#ifdef _WIN32
    return "\"" + s + "\"";
#else
    std::string out = "'";
    for (char c : s) out += c == '\'' ? std::string("'\\''") : std::string(1, c);
    return out + "'";
#endif
}

// Names go into glTF JSON as they are: keep them to [A-Za-z0-9_-].
std::string ident(std::string s) {
    for (char& c : s)
        if (!std::isalnum((unsigned char)c) && c != '_' && c != '-') c = '_';
    return s.empty() ? "genesis" : s;
}

std::string sidecar(const bake::Result& r, const std::string& name, const char* kind, const std::string& mesher) {
    std::ostringstream s;
    s << "{\"version\":\"genesis-export/1\",\"name\":" << quote(name) << ",\"kind\":\"" << kind
      << "\",\"mesher\":\"" << mesher << "\",\"faces\":" << r.faces << ",\"vertices\":" << r.vertices
      << ",\"bones\":" << r.bones << ",\"missingParts\":" << r.missing << ",\"lift\":" << r.lift << ",\"walking\":"
      << (r.walking ? "true" : "false");
    if (r.walking) s << ",\"gait\":{\"pattern\":" << quote(r.pattern) << ",\"stride\":" << r.stride << ",\"speed\":" << r.speed
                     << ",\"cycle\":" << r.cycle << "}";
    s << ",\"clips\":[";
    for (std::size_t i = 0; i < r.clips.size(); ++i) s << (i ? "," : "") << quote(r.clips[i]);
    s << "]";
    if (r.mechanics) s << ",\"mechanics\":" << aiverse::genesis::mechanics::json(*r.mechanics, *r.body);
    s << "}";
    return s.str();
}

int asset(int argc, char** argv) {
    if (argc < 4) throw std::runtime_error("usage: genesis_export asset <vector.json> <out.glb> [options]");
    const fs::path in = argv[2], out = argv[3];
    bake::Options o;
    o.motion = true;
    std::string name = ident(out.stem().string());
    bool usdz = false, usda = false;
    for (int i = 4; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--seed" && i + 1 < argc) o.seed = std::uint32_t(std::stoul(argv[++i]));
        else if (a == "--gravity" && i + 1 < argc) o.gravity = std::stod(argv[++i]);
        else if (a == "--name" && i + 1 < argc) name = ident(argv[++i]);
        else if (a == "--tubes") o.tubes = true;
        else if (a == "--loft") o.loft = true;
        else if (a == "--blend") o.blend = o.anatomy = true;
        else if (a == "--manoeuvres") o.manoeuvres = true;
        else if (a == "--faces") o.faces = true, o.live = true;   // blendshape face + emotion clips
        else if (a == "--fur") o.fur = true;                     // needs --coat
        else if (a == "--coat" && i + 1 < argc) {
            mo::Json doc;
            std::string error;
            if (!aiverse::plugins::json::parse(slurp(argv[++i]), doc, &error)) throw std::runtime_error("coat JSON: " + error);
            o.coat = mo::parseCoat(doc);
        }
        else if (a == "--mechanics" && i + 1 < argc) {
            // {"environment":{world keys},"plan":{a bodyPlans entry or an atlas species}}: check the finished body.
            pj::Value doc;
            std::string error;
            if (!pj::parse(slurp(argv[++i]), doc, &error)) throw std::runtime_error("mechanics JSON: " + error);
            o.judge = bake::judge(aiverse::genesis::kit::readPlan(doc["plan"]), aiverse::genesis::kit::readEnvironment(doc["environment"]));
        }
        else if (a == "--static") o.skinned = false;
        else if (a == "--usdz") usdz = true;
        else if (a == "--usda") usda = true;
        else if (a == "--budget" && i + 1 < argc) {
            // Wall-clock cap for the mesher: the process is killed (SIGALRM) and `world` falls back to tubes.
#ifndef _WIN32
            alarm(unsigned(std::stoul(argv[++i])));
#else
            ++i;
#endif
        }
        else throw std::runtime_error("unknown option " + a);
    }
    const std::string vector = slurp(in);
    const auto traits = mo::parseTraits(vector);
    const bool plant = mo::buildPlan(traits, o.seed).parts.at(0).plant;
    if (plant) o.tubes = true, o.skinned = false;   // see docs/export.md: plants are static props
    o.name = name;
    o.extras["generator"] = "genesis_export";
    o.extras["kind"] = plant ? "plant" : "animal";
    o.extras["seed"] = (long long)o.seed;
    o.extras["mesher"] = o.blend ? "blend" : o.loft ? "loft" : o.tubes ? "tubes" : "sdf";
    if (out.has_parent_path()) fs::create_directories(out.parent_path());
    o.usd = usdz || usda;
    o.progress = out.string() + ".rung";
    const auto r = bake::bake(vector, o);
    fs::remove(o.progress);
    for (const auto& f : r.failures) std::cerr << "genesis_export: " << f << "\n";
    if (out.has_parent_path()) fs::create_directories(out.parent_path());
    put(out, r.glb);
    put(out.string() + ".json", sidecar(r, name, plant ? "plant" : "animal", o.blend ? "blend" : o.loft ? "loft" : o.tubes ? "tubes" : "sdf"));
    if (usdz) {
        fs::path p = out;
        put(p.replace_extension(".usdz"), mo::writeUsdz(r.usd, name + ".usda"));
    }
    if (usda) {
        fs::path p = out;
        put(p.replace_extension(".usda"), r.usd.layer);
        for (const auto& [rel, bytes] : r.usd.files) {
            const fs::path f = out.parent_path() / rel;
            fs::create_directories(f.parent_path());
            put(f, bytes);
        }
    }
    std::cerr << "genesis_export: " << out.string() << " faces " << r.faces << " bones " << r.bones << " clips " << r.clips.size()
              << (o.blend ? " (blend)" : o.loft ? " (loft)" : o.tubes ? " (tubes)" : "") << "\n";
    return 0;
}

// genesis_export player <out.glb> [--height M] [--build B] [--hair]: the humanoid player figure of the scenes.
int player(int argc, char** argv) {
    if (argc < 3) throw std::runtime_error("usage: genesis_export player <out.glb> [--height M] [--build B] [--hair]");
    const fs::path out = argv[2];
    mo::HumanoidLook look;
    bool hair = false;
    for (int i = 3; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--height" && i + 1 < argc) look.height = std::stod(argv[++i]);
        else if (a == "--build" && i + 1 < argc) look.build = std::stod(argv[++i]);
        else if (a == "--hair") hair = true;
        else throw std::runtime_error("unknown option " + a);
    }
    bake::Options o;
    o.fur = hair;   // hair shells on the hair cap and brows
    o.name = ident(out.stem().string());
    o.extras["generator"] = "genesis_export";
    o.extras["kind"] = "player";
    o.extras["mesher"] = "loft";
    const auto r = bake::bakeHumanoid(look, o);
    if (out.has_parent_path()) fs::create_directories(out.parent_path());
    put(out, r.glb);
    put(out.string() + ".json", sidecar(r, o.name, "player", "loft"));
    std::cerr << "genesis_export: " << out.string() << " faces " << r.faces << " bones " << r.bones << " clips " << r.clips.size() << " (loft)\n";
    return 0;
}

std::string callWorld(const std::string& args) {
    int calls = 0;
    aiverse::plugins::Result result;
    aiverse::plugins::call("genesis", "world", args, [&](const auto& r) { ++calls; result = r; });
    aiverse::plugins::pump();
    aiverse::plugins::pump();
    if (calls != 1 || !result.ok) throw std::runtime_error("world method failed: " + result.data);
    return result.data;
}

int world(int argc, char** argv, const char* self) {
    if (argc < 4) throw std::runtime_error("usage: genesis_export world <request.json|preset> <out-dir> [options]");
    std::string request = argv[2];
    const fs::path dir = argv[3];
    std::string seed = "genesis";
    bool creatures = true, plants = true;
    int budget = 120;
    bool usdz = false;
    for (int i = 4; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--seed" && i + 1 < argc) seed = argv[++i];
        else if (a == "--creatures-only") plants = false;
        else if (a == "--plants-only") creatures = false;
        else if (a == "--budget" && i + 1 < argc) budget = std::stoi(argv[++i]);
        else if (a == "--usdz") usdz = true;
        else throw std::runtime_error("unknown option " + a);
    }
    if (fs::exists(request)) request = slurp(request);
    else request = R"({"preset":)" + quote(request) +
                   R"(,"creatures":[{"role":"producer"},{"role":"grazer"},{"role":"predator"}]})";
    const std::string reply = callWorld(request);
    const Spec spec = readWorld(reply);
    pj::Value doc;
    std::string error;
    if (!pj::parse(reply, doc, &error)) throw std::runtime_error("world reply: " + error);

    struct Job { std::string name, vector, folder; std::uint32_t seed = 7; double gravity = 1; bool plant = false; };
    std::vector<Job> jobs;
    if (creatures)
        for (const auto& b : breeds(spec, seed)) {
            std::string n = bodyplan::name(b.niche);
            if (b.niche == bodyplan::Niche::grazer) n += "_line" + std::to_string(b.line);
            jobs.push_back({ident(n), b.vector, "creatures", b.seed, double(b.gravityMilliG)/1000., false});
        }
    if (plants)
        for (const auto& p : doc["plantPlans"].arr) {
            if (!p["viable"].boolean() || !p.find("vector")) continue;
            jobs.push_back({ident(p["layer"].str() + "_" + p["habit"].str()), pj::dump(p["vector"]), "plants", 7, 1, true});
        }
    fs::create_directories(dir / "vectors");
    std::ostringstream manifest;
    manifest << "{\"version\":\"genesis-export-world/1\",\"preset\":" << quote(spec.preset) << ",\"seed\":" << quote(seed)
             << ",\"gravityMilliG\":" << spec.gravityMilliG << ",\"assets\":[";
    int ok = 0, failed = 0;
    for (std::size_t i = 0; i < jobs.size(); ++i) {
        const auto& j = jobs[i];
        fs::create_directories(dir / j.folder);
        const fs::path vec = dir / "vectors" / (j.name + ".json"), glb = dir / j.folder / (j.name + ".glb");
        put(vec, j.vector);
        auto run = [&](bool tubes) {
            std::ostringstream cmd;
            cmd << shellArg(self) << " asset " << shellArg(vec.string()) << " " << shellArg(glb.string()) << " --name " << j.name
                << " --seed " << j.seed << " --gravity " << j.gravity << (tubes ? " --tubes" : " --budget " + std::to_string(budget))
                << (usdz ? " --usdz" : "");
#ifdef _WIN32
            // cmd.exe drops the first and last quote of a line that starts with one: wrap it once more.
            return std::system(("\"" + cmd.str() + "\"").c_str()) == 0;
#else
            return std::system(cmd.str().c_str()) == 0;
#endif
        };
        bool done = run(false);
        if (!done && !j.plant) {
            std::cerr << "genesis_export: " << j.name << ": SDF mesher failed or ran over " << budget << " s, retrying with tubes\n";
            fs::remove(glb.string() + ".rung");
            done = run(true);
        }
        if (!done) { ++failed; continue; }
        ++ok;
        manifest << (ok > 1 ? "," : "") << "{\"file\":" << quote((fs::path(j.folder) / (j.name + ".glb")).generic_string());
        if (usdz) manifest << ",\"usdz\":" << quote((fs::path(j.folder) / (j.name + ".usdz")).generic_string());
        manifest
                 << ",\"vector\":" << quote((fs::path("vectors") / (j.name + ".json")).generic_string())
                 << ",\"export\":" << slurp(glb.string() + ".json") << "}";
    }
    manifest << "]}";
    put(dir / "world.json", manifest.str() + "\n");
    std::cerr << "genesis_export: world " << spec.preset << ": " << ok << " assets, " << failed << " failed -> "
              << (dir / "world.json").string() << "\n";
    return failed ? 1 : 0;
}

int wild(int argc, char** argv) {
    namespace kit = aiverse::genesis::kit;
    namespace wildlife = aiverse::genesis::wildlife;
    if (argc < 4) throw std::runtime_error("usage: genesis_export wild <request.json|preset> <out-dir> [options]");
    std::string request = argv[2];
    const fs::path dir = argv[3];
    kit::Population people;
    people.waterM = 1e6f;
    int texture = 512;
    std::string only;
    bool list = false, plants = true;
    for (int i = 4; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--seed" && i + 1 < argc) people.seed = std::stoull(argv[++i]);
        else if (a == "--texture" && i + 1 < argc) texture = std::stoi(argv[++i]);
        else if (a == "--only" && i + 1 < argc) only = argv[++i];
        else if (a == "--people") people.people = true;
        else if (a == "--no-sea") people.waterM = 0;
        else if (a == "--no-plants") plants = false;
        else if (a == "--list") list = true;
        else throw std::runtime_error("unknown option " + a);
    }
    if (fs::exists(request)) request = slurp(request);
    else request = "{\"preset\":" + quote(request) + "}";
    kit::Planet planet;
    std::string why;
    if (!kit::read(callWorld(request), planet, &why)) throw std::runtime_error(why);
    std::ostringstream manifest;
    manifest << "{\"version\":\"genesis-export-wild/1\",\"planet\":" << quote(planet.name) << ",\"seed\":" << people.seed << ",\"animals\":[";
    int count = 0;
    for (const auto& k : kit::kinds(planet, people)) {
        if (!only.empty() && std::to_string(k.number) != only) continue;
        const std::string name = std::to_string(k.number) + "_" + bodyplan::name(k.plan.niche);
        std::cerr << "genesis_export: " << name << ": " << k.description << "\n";
        manifest << (count++ ? "," : "") << "{\"number\":" << k.number << ",\"niche\":\"" << bodyplan::name(k.plan.niche) << "\",\"description\":"
                 << quote(k.description) << ",\"group\":[" << k.least << "," << k.most << "]";
        if (!list) {
            const auto b = wildlife::body(k, texture);
            fs::create_directories(dir);
            put(dir / (name + ".glb"), b.glb);
            manifest << ",\"file\":" << quote(name + ".glb") << ",\"faces\":" << b.faces << ",\"bones\":" << b.bones << ",\"length\":" << b.length
                     << ",\"height\":" << b.tall << ",\"clips\":[";
            for (std::size_t i = 0; i < b.clips.size(); ++i) manifest << (i ? "," : "") << quote(b.clips[i]);
            manifest << "],\"gaits\":{";
            for (std::size_t i = 0; i < b.gaits.size(); ++i) manifest << (i ? "," : "") << quote(b.gaits[i].first) << ":" << b.gaits[i].second;
            manifest << "}";
        }
        manifest << "}";
    }
    manifest << "],\"plants\":[";
    int grown = 0;
    if (plants) for (const auto& k : kit::plantKinds(planet, {.seed = people.seed})) {
        const std::string number = "p" + std::to_string(k.number), name = number + "_" + k.layer;
        if (!only.empty() && number != only) continue;
        std::cerr << "genesis_export: " << name << ": " << k.description << "\n";
        manifest << (grown++ ? "," : "") << "{\"number\":" << k.number << ",\"layer\":" << quote(k.layer) << ",\"description\":" << quote(k.description)
                 << ",\"share\":" << k.share;
        if (!list) {
            const auto b = aiverse::genesis::wildflora::body(k, texture);
            fs::create_directories(dir);
            put(dir / (name + ".glb"), b.glb);
            manifest << ",\"file\":" << quote(name + ".glb") << ",\"faces\":" << b.faces << ",\"height\":" << b.tall << ",\"width\":" << b.wide;
        }
        manifest << "}";
    }
    count += grown;
    if (!count) throw std::runtime_error(!only.empty() ? "no kind with this number; see --list" : "nothing lives on this planet");
    manifest << "]}\n";
    fs::create_directories(dir);
    put(dir / "wild.json", manifest.str());
    std::cerr << "genesis_export: " << count << " kinds -> " << (dir / "wild.json").string() << "\n";
    return 0;
}
}  // namespace

int main(int argc, char** argv) try {
    const std::string cmd = argc > 1 ? argv[1] : "";
    if (cmd == "asset") return asset(argc, argv);
    if (cmd == "world") return world(argc, argv, argv[0]);
    if (cmd == "player") return player(argc, argv);
    if (cmd == "wild") return wild(argc, argv);
    std::cerr << "usage: genesis_export asset <vector.json> <out.glb> [--name N] [--seed N] [--gravity G] [--blend] [--tubes] [--static] [--usdz] [--usda]\n"
                 "       genesis_export world <request.json|preset> <out-dir> [--seed S] [--budget SEC] [--usdz] [--creatures-only] [--plants-only]\n"
                 "       genesis_export wild <request.json|preset> <out-dir> [--seed N] [--texture 512] [--only NUMBER|pNUMBER] [--people] [--no-sea] [--no-plants] [--list]\n";
    return 2;
} catch (const std::exception& e) {
    std::cerr << "genesis_export: " << e.what() << "\n";
    return 1;
}
