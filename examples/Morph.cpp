// Morphospace runtime CLI: `morph plan <vector.json> <seed>` prints the canonical plan.
#include "MorphRemesh.h"
#include "MorphGait.h"
#include "MorphMotion.h"
#include "MorphEmotion.h"
#include "MorphUv.h"
#include "MorphSheet.h"
#include "MorphCoat.h"
#include "MorphRepair.h"
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <optional>
#include <sstream>
using namespace aiverse::genesis::morph;
// Thin organs are swept (MorphSheet.h) unless MORPH_NOSHEETS is set.
// MORPH_PROFILE=game: the in-game mesher profile (PartMeshOptions::game).
static PartMeshOptions profile() {
    const char* p = std::getenv("MORPH_PROFILE");
    if (p && std::string(p) == "game") return PartMeshOptions::game();
    require(!p || std::string(p) == "bake", "MORPH_PROFILE is game or bake");
    return {};
}

static PartMesh meshForExport(const Plan& planned, const PartMeshOptions& po) {
    Plan plan = coarsenPlan(planned, po);  // game profile: thin round parts thickened
    if (std::getenv("MORPH_NOSHEETS")) return meshPlan(plan, po);
    Body body(plan, po.sdf);
    return meshSheets(plan, body, po);
}
static std::string slurp(const char* path) {
    std::ifstream f(path, std::ios::binary);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}
// `morph export <vector.json> <seed> <mesh.json|-> <out.glb> [--gait] [--gaits] [--actions] [--motion] [--manoeuvres] [--emotions] [--gravity G] [--mass KG] [--coat coat.json]`
// --emotions adds Fear, Threat, Curious (face, tail and organs; walkers also hold the posture on their legs).
// --manoeuvres adds Soar/Hover/Dive/Bank*, SwimFast/SwimLeft/SwimRight/Jet, GlideLeft/Right (implies --motion).
// --gaits adds the faster gaits and transitions, --actions Jump/Climb/Dig/Paddle (both imply --gait).
// mesh.json: {"positions":[[x,y,z]...], "faces":[[a,b,c]...], "owners":[part...], "colors"?:[[r,g,b,a]...]}
// ("-" runs the C++ mesher and labels each face by the nearest part).
static Mesh readMesh(const std::string& text, std::vector<Vec4>* colors) {
    Json doc;
    std::string error;
    require(aiverse::plugins::json::parse(text, doc, &error), "mesh JSON");
    Mesh mesh;
    for (auto& p : doc["positions"].arr) mesh.positions.push_back({p.arr.at(0).num(), p.arr.at(1).num(), p.arr.at(2).num()});
    for (auto& f : doc["faces"].arr) mesh.faces.push_back({(int)f.arr.at(0).i64(), (int)f.arr.at(1).i64(), (int)f.arr.at(2).i64()});
    for (auto& o : doc["owners"].arr) mesh.owners.push_back((int)o.i64());
    if (auto* c = doc.find("colors"))
        for (auto& x : c->arr) colors->push_back({x.arr.at(0).num(), x.arr.at(1).num(), x.arr.at(2).num(), x.arr.at(3).num()});
    return mesh;
}

static int exportGlb(const Plan& plan, std::uint32_t seed, int argc, char** argv) {
    require(argc >= 6, "usage: morph export <vector.json> <seed> <mesh.json|-> <out.glb> [--gait] [--gaits] [--actions] [--motion] [--manoeuvres] [--emotions] [--gravity G] [--mass KG] [--coat coat.json]");
    bool walk = false, move = false, ladder = false, acts = false, turns = false, moods = false;
    double gravity = 1, mass = 0;
    std::optional<CoatLook> coat;
    for (int i = 6; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--gait") walk = true;
        else if (a == "--gaits") walk = ladder = true;
        else if (a == "--actions") walk = acts = true;
        else if (a == "--mass" && i + 1 < argc) mass = std::stod(argv[++i]);
        else if (a == "--motion") move = true;
        else if (a == "--manoeuvres") move = turns = true;
        else if (a == "--emotions") moods = true;
        else if (a == "--gravity" && i + 1 < argc) gravity = std::stod(argv[++i]);
        else if (a == "--coat" && i + 1 < argc) {
            // The `coat` method's reply (or its "coat" object): painted pattern and cover tiles.
            Json doc;
            require(aiverse::plugins::json::parse(slurp(argv[++i]), doc), "coat JSON");
            coat = parseCoat(doc);
        } else fail("unknown option " + a);
    }
    auto t0 = std::chrono::steady_clock::now();
    std::vector<Vec4> colors;
    Mesh mesh;
    std::optional<Surface> repaired;  // labelled mesher: folds relaxed before export
    if (std::string(argv[4]) == "-") {
        // Labelled mesher output (MorphLabel.h): faces carry their part, joins are checked.
        PartMeshOptions po = profile();
        if (auto* r = std::getenv("MORPH_RES")) po.mesh.resolution = std::stod(r);
        if (auto* b = std::getenv("MORPH_BUDGET")) po.remesh.budget = std::stod(b);
        PartMesh pm = meshForExport(plan, po);
        for (auto& issue : pm.issues) std::cerr << "mesher issue: " << issue << "\n";
        // Coarse (game) meshes can carry slivers whose float32 corner normals face back;
        // the same repair the scene bake runs (MorphRepair.h). Clean meshes pass unchanged.
        Repair fix = repairForExport(plan, pm);
        if (fix.repaired != 0 || fix.hardened > 0 || fix.dropped > 0)
            std::cerr << "export repair: " << fix.repaired << " unfold passes, " << fix.hardened << " hard corners, "
                      << fix.dropped << " zero-area faces dropped\n";
        repaired = std::move(fix.surface);
        mesh.positions = std::move(pm.positions);
        mesh.faces = std::move(pm.faces);
        mesh.owners = std::move(pm.faceParts);
        if (auto* dump = std::getenv("MORPH_DUMP")) {
            std::ofstream out(dump);
            out << "{\"positions\":[";
            for (size_t i = 0; i < mesh.positions.size(); ++i) {
                auto& p = mesh.positions[i];
                out << (i ? "," : "") << "[" << pyFloat(p[0]) << "," << pyFloat(p[1]) << "," << pyFloat(p[2]) << "]";
            }
            out << "],\"faces\":[";
            for (size_t i = 0; i < mesh.faces.size(); ++i)
                out << (i ? "," : "") << "[" << mesh.faces[i][0] << "," << mesh.faces[i][1] << "," << mesh.faces[i][2] << "]";
            out << "],\"owners\":[";
            for (size_t i = 0; i < mesh.owners.size(); ++i) out << (i ? "," : "") << mesh.owners[i];
            out << "]}\n";
        }
    } else mesh = readMesh(slurp(argv[4]), &colors);
    auto t1 = std::chrono::steady_clock::now();
    {
        std::vector<char> used(plan.parts.size(), 0);
        for (int o : mesh.owners) used.at(o) = 1;
        std::string hidden;
        for (size_t i = 0; i < used.size(); ++i)
            if (!used[i]) hidden += " " + plan.parts[i].id;
        if (!hidden.empty()) std::cerr << "parts without faces (not Q1):" << hidden << "\n";
    }
    Surface surface = repaired ? std::move(*repaired) : makeSurface(plan, mesh.positions, mesh.faces, mesh.owners);
    if (!colors.empty()) {
        require(colors.size() == surface.positions.size(), "color count");
        surface.colors = colors;
    }
    if (coat) paintCoat(plan, surface, *coat, seed);
    surface = unwrap(surface);
    Skin skin = bindSkin(plan, surface);
    Materials pbr = coat ? buildCoatMaterials(plan, surface, seed, *coat) : buildMaterials(plan, surface, seed);
    std::vector<AnimClip> clips;
    std::vector<int> walking;
    std::vector<AnimClip> postures;  // gait poses under the emotion clips
    auto binding = (walk || moods) ? bindGait(plan, skin) : std::nullopt;
    if (walk) require(binding.has_value(), "no walking legs in this plan");
    if (moods && binding && !walk) {
        aiverse::genesis::gait::Options opt;
        opt.gravity = gravity;
        opt.poses = emotionPoses();
        auto result = aiverse::genesis::gait::solve(binding->rig, opt);
        for (size_t i = result.clips.size() - opt.poses.size(); i < result.clips.size(); ++i)
            postures.push_back(toAnim(result.clips[i], *binding));
        walking = binding->legParts;
    }
    if (walk) {
        aiverse::genesis::gait::Options opt;
        opt.gravity = gravity;
        opt.gaits = ladder;
        opt.actions = acts;
        opt.massKg = mass;
        if (moods) opt.poses = emotionPoses();
        auto result = aiverse::genesis::gait::solve(binding->rig, opt);
        for (size_t i = 0; i < result.clips.size(); ++i)
            (i + opt.poses.size() >= result.clips.size() ? postures : clips).push_back(toAnim(result.clips[i], *binding));
        walking = binding->legParts;
        std::cerr << "gait " << result.pattern << " legs " << binding->rig.legs.size() << " speed " << result.speed
                  << " m/s cycle " << result.cycle << " s unreachable " << result.checks.unreachable
                  << " slip " << result.checks.maxStanceSlip << "\n";
        for (auto& g : result.gaits)
            std::cerr << "  " << g.name << " " << g.pattern << " speed " << g.speed << " m/s cycle " << g.cycle << " s\n";
    }
    if (move) {
        // Swim, Slither, Flap, Glide, Snap, Sway: whatever organs the plan has.
        MotionOptions mo;
        mo.manoeuvres = turns;
        auto extra = motionClips(plan, skin, mo, walking);
        std::cerr << "motion";
        for (auto& c : extra) std::cerr << " " << c.name;
        std::cerr << "\n";
        clips.insert(clips.end(), extra.begin(), extra.end());
    }
    if (moods) {
        auto faces = emotionClips(plan, skin, walking);
        std::cerr << "emotions";
        for (auto& c : faces) {
            for (auto& p : postures)
                if (p.name == c.name) c = mergeClips(p, c);
            std::cerr << " " << c.name;
            clips.push_back(c);
        }
        std::cerr << "\n";
    }
    std::string glb = writeGlb(surface, skin, pbr, clips);
    auto t2 = std::chrono::steady_clock::now();
    std::ofstream(argv[5], std::ios::binary) << glb;
    auto ms = [](auto a, auto b) { return std::chrono::duration<double, std::milli>(b - a).count(); };
    std::cerr << "export vertices " << surface.positions.size() << " faces " << surface.faces() << " bones "
              << skin.bones.size() << " materials " << pbr.materials.size() << " bytes " << glb.size()
              << " mesh ms " << ms(t0, t1) << " export ms " << ms(t1, t2) << "\n";
    return 0;
}

int main(int argc, char** argv) try {
    if (argc < 4) {
        std::cerr << "usage: morph plan|digest|motion <vector.json> <seed> [--manoeuvres]\n";
        return 2;
    }
    std::string cmd = argv[1];
    auto traits = parseTraits(slurp(argv[2]));
    auto seed = (std::uint32_t)std::stoul(argv[3]);
    auto plan = buildPlan(traits, seed);
    if (cmd == "plan") std::cout << canonicalJson(plan) << "\n";
    else if (cmd == "digest") std::cout << planDigest(plan) << "\n";
    else if (cmd == "motion") {
        // Non-walking clips on the plan skeleton (no mesh): name, animated joints,
        // largest joint travel over the loop relative to the plan size, loop closure.
        std::vector<std::vector<rig::Seg>> byPart;
        Skin skin = skeleton(plan, byPart);
        Vec3 lo{INFINITY, INFINITY, INFINITY}, hi{-INFINITY, -INFINITY, -INFINITY};
        for (auto& b : skin.bones)
            for (int c = 0; c < 3; ++c) lo[c] = std::min(lo[c], b.pivot[c]), hi[c] = std::max(hi[c], b.pivot[c]);
        double size = std::max({hi[0] - lo[0], hi[1] - lo[1], hi[2] - lo[2], 1e-9});
        auto qmul = [](const Vec4& a, const Vec4& b) {
            return Vec4{a[3]*b[0] + a[0]*b[3] + a[1]*b[2] - a[2]*b[1], a[3]*b[1] - a[0]*b[2] + a[1]*b[3] + a[2]*b[0],
                        a[3]*b[2] + a[0]*b[1] - a[1]*b[0] + a[2]*b[3], a[3]*b[3] - a[0]*b[0] - a[1]*b[1] - a[2]*b[2]};
        };
        auto qrot = [&](const Vec4& q, const Vec3& v) {
            Vec4 r = qmul(qmul(q, {v[0], v[1], v[2], 0.}), {-q[0], -q[1], -q[2], q[3]});
            return Vec3{r[0], r[1], r[2]};
        };
        std::cout << "[";
        MotionOptions mo;
        mo.manoeuvres = argc > 4 && std::string(argv[4]) == "--manoeuvres";
        auto clips = motionClips(plan, skin, mo);
        for (size_t c = 0; c < clips.size(); ++c) {
            auto& clip = clips[c];
            std::map<int, const std::vector<Vec4>*> rot;
            bool unit = true, loop = true;
            for (auto& [bone, keys] : clip.rotations) {
                rot[bone] = &keys;
                for (auto& q : keys) unit &= std::fabs(q[0]*q[0] + q[1]*q[1] + q[2]*q[2] + q[3]*q[3] - 1) < 1e-9;
                for (int k = 0; k < 4; ++k) loop &= std::fabs(keys.front()[k] - keys.back()[k]) < 1e-9;
            }
            double travel = 0;
            for (size_t f = 0; f < clip.times.size(); ++f) {
                std::vector<Vec4> wr(skin.bones.size());
                std::vector<Vec3> wp(skin.bones.size());
                for (size_t j = 0; j < skin.bones.size(); ++j) {
                    auto& b = skin.bones[j];
                    Vec4 local = rot.count((int)j) ? (*rot[(int)j])[f] : Vec4{0., 0., 0., 1.};
                    if (b.parent < 0) wr[j] = local, wp[j] = b.translation;
                    else wr[j] = qmul(wr[b.parent], local), wp[j] = add(wp[b.parent], qrot(wr[b.parent], b.translation));
                    travel = std::max(travel, std::sqrt(std::pow(wp[j][0] - b.pivot[0], 2) + std::pow(wp[j][1] - b.pivot[1], 2) +
                                                        std::pow(wp[j][2] - b.pivot[2], 2)));
                }
            }
            std::cout << (c ? "," : "") << "{\"name\":\"" << clip.name << "\",\"joints\":" << clip.rotations.size()
                      << ",\"travel\":" << travel/size << ",\"unit\":" << (unit ? "true" : "false")
                      << ",\"loop\":" << (loop ? "true" : "false") << "}";
        }
        std::cout << "]\n";
    }
    else if (cmd == "sheet") {
        // Thin-organ mesher summary: swept spans, joins, smoothness and topology.
        auto t0 = std::chrono::steady_clock::now();
        PartMeshOptions po = profile();
        if (auto* r = std::getenv("MORPH_RES")) po.mesh.resolution = std::stod(r);
        if (std::getenv("MORPH_NOREMESH")) po.remeshStages = 0;
        SheetOptions so;
        if (auto* x = std::getenv("MORPH_RING")) so.ring = std::stoi(x);
        if (std::getenv("MORPH_NOSHEETS")) so.aspect = INFINITY;
        Body body(plan, po.sdf);
        SheetReport rep;
        if (std::getenv("MORPH_SPANS")) {
            SheetMesher sm(body, po, so);
            sm.verbose = sm.planOnly = true;
            sm.run();
            return 0;
        }
        auto s = meshSheets(plan, body, po, so, &rep);
        double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        Mesh m{s.positions, s.faces, {}};
        auto d = dihedral(m);
        auto topo = checkTopology(m);
        std::printf("{\"sheets\":%d,\"spans\":%d,\"dcFaces\":%d,\"sweptFaces\":%d,\"faces\":%zu,\"joins\":%zu,"
                    "\"issues\":%zu,\"above30\":%d,\"maxDeg\":%.2f,\"manifold\":%s,\"ms\":%.0f}\n",
                    rep.sheets, rep.spans, rep.dcFaces, rep.swept, s.faces.size(), s.joins.size(), s.issues.size(),
                    d.above30, d.maxDeg, topo.ok() ? "true" : "false", ms);
        for (size_t i = 0; i < s.issues.size() && i < 10; ++i) std::cerr << "  issue " << s.issues[i] << "\n";
        if (std::getenv("MORPH_VERBOSE") && rep.kinds.size() == s.faces.size()) {
            std::unordered_map<std::uint64_t, int> first;
            std::map<std::string, int> hist;
            auto nrm = [&](int f) {
                auto t = s.faces[f];
                return unit(cross(sub(s.positions[t[1]], s.positions[t[0]]), sub(s.positions[t[2]], s.positions[t[0]])));
            };
            for (int f = 0; f < (int)s.faces.size(); ++f)
                for (int k = 0; k < 3; ++k) {
                    int a = s.faces[f][k], b = s.faces[f][(k+1)%3];
                    auto key = edgeKey(std::min(a, b), std::max(a, b));
                    auto it = first.find(key);
                    if (it == first.end()) { first[key] = f; continue; }
                    double ang = std::acos(std::clamp(dot(nrm(f), nrm(it->second)), -1., 1.))*180/PI;
                    if (ang <= 30) continue;
                    int x = rep.kinds[f], y = rep.kinds[it->second];
                    hist[std::to_string(std::min(x, y)) + "-" + std::to_string(std::max(x, y)) + " " +
                         plan.parts[s.faceParts[f]].id + (isSheet(plan.parts[s.faceParts[f]], so.aspect) ? " sheet" : "")]++;
                }
            for (auto& [k, n] : hist) std::fprintf(stderr, "  above30 %s x%d\n", k.c_str(), n);
        }
        if (auto* path = std::getenv("MORPH_OBJ")) {
            std::ofstream f(path);
            for (auto& p : s.positions) f << "v " << p[0] << " " << p[1] << " " << p[2] << "\n";
            for (auto& t : s.faces) f << "f " << t[0] + 1 << " " << t[1] + 1 << " " << t[2] + 1 << "\n";
        }
    }
    else if (cmd == "surface") {
        // Surface contract as JSON (morphospace mesh.finish field names).
        auto t0 = std::chrono::steady_clock::now();
        PartMeshOptions po = profile();
        if (auto* r = std::getenv("MORPH_RES")) po.mesh.resolution = std::stod(r);
        if (auto* a = std::getenv("MORPH_ALPHA")) po.remesh.alpha = std::stod(a);
        if (auto* x = std::getenv("MORPH_OUTER")) po.sdf.outerBlend = std::stod(x);
        auto s = meshForExport(plan, po);
        double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        Mesh m{s.positions, s.faces, {}};
        std::cerr << "faces " << s.faces.size() << " joins " << s.joins.size() << " issues " << s.issues.size()
                  << " topology " << checkTopology(m).text() << " ms " << ms << "\n";
        for (size_t i = 0; i < s.issues.size() && i < 20; ++i) std::cerr << "  issue " << s.issues[i] << "\n";
        auto f32 = [](double x) { return pyFloat((double)(float)x); };
        std::cout << "{\"positions\":[";
        for (size_t i = 0; i < s.positions.size(); ++i) {
            auto& p = s.positions[i];
            std::cout << (i ? "," : "") << "[" << f32(p[0]) << "," << f32(p[1]) << "," << f32(p[2]) << "]";
        }
        std::cout << "],\"indices\":[";
        for (size_t i = 0; i < s.faces.size(); ++i)
            for (int k = 0; k < 3; ++k) std::cout << (i || k ? "," : "") << s.faces[i][k];
        std::cout << "],\"faceParts\":[";
        for (size_t i = 0; i < s.faceParts.size(); ++i)
            std::cout << (i ? "," : "") << "\"" << plan.parts[s.faceParts[i]].id << "\"";
        std::cout << "],\"joins\":[";
        for (size_t i = 0; i < s.joins.size(); ++i) {
            auto& j = s.joins[i];
            std::cout << (i ? "," : "") << "{\"child\":\"" << plan.parts[j.child].id << "\",\"parent\":\""
                      << plan.parts[j.parent].id << "\",\"loop\":[";
            for (size_t k = 0; k < j.loop.size(); ++k) std::cout << (k ? "," : "") << j.loop[k];
            std::cout << "]}";
        }
        std::cout << "],\"issues\":" << s.issues.size() << "}\n";
    }
    else if (cmd == "profile") {
        SdfOptions so;
        if (auto* x = std::getenv("MORPH_INNER")) so.innerBlend = std::stod(x);
        Body body(plan, so);
        double z0 = std::stod(argv[4]), z1 = std::stod(argv[5]);
        double ang = std::stod(argv[6]);
        Vec3 dir{std::cos(ang), std::sin(ang), 0};
        double prevR = 0, prevSlope = 0;
        for (int i = 0; i <= 80; ++i) {
            double z = z0 + (z1 - z0)*i/80;
            double lo = 0, hi = .5;
            for (int it = 0; it < 60; ++it) {
                double mid = .5*(lo + hi);
                if (body(add(Vec3{0, 0, z}, dir, mid)) < 0) lo = mid; else hi = mid;
            }
            double slope = i ? std::atan2(lo - prevR, (z1 - z0)/80)*180/PI : 0;
            std::printf("z %.4f r %.5f slope %.1f dslope %.1f\n", z, lo, slope, i > 1 ? slope - prevSlope : 0.);
            prevR = lo;
            prevSlope = slope;
        }
    }
    else if (cmd == "probe") {
        Body body(plan);
        body.debug = true;
        auto p = body.probe({std::stod(argv[4]), std::stod(argv[5]), std::stod(argv[6])}, std::stod(argv[7]));
        std::cout << p.d << " " << p.owner << " " << p.feature << "\n";
    }
    else if (cmd == "raw") {
        auto t0 = std::chrono::steady_clock::now();
        SdfOptions so;
        if (auto* x = std::getenv("MORPH_INNER")) so.innerBlend = std::stod(x);
        if (auto* x = std::getenv("MORPH_OUTER")) so.outerBlend = std::stod(x);
        Body body(plan, so);
        MeshOptions mo;
        if (auto* r = std::getenv("MORPH_RES")) mo.resolution = std::stod(r);
        Mesher mesher(body, mo);
        auto mesh = mesher.run();
        {
            std::map<int, int> hist;
            for (auto& n : mesher.nodes)
                if (n.child < 0 && n.vertex >= 0) hist[n.size]++;
            for (auto [k, c] : hist) std::cerr << "  leaf " << k*mesher.unit << " x" << c << "\n";
            std::map<std::string, int> own;
            for (auto& n : mesher.nodes)
                if (n.child < 0 && n.vertex >= 0 && n.size == 1) {
                    auto p = body.probe(mesh.positions[n.vertex], 0);
                    static int printed = 0;
                    if (p.feature < 1e-4 && printed++ < 3) std::cerr << "    at " << mesh.positions[n.vertex][0] << " " << mesh.positions[n.vertex][1] << " " << mesh.positions[n.vertex][2] << "\n";
                    own[p.owner >= 0 ? plan.parts[p.owner].id + " f=" + std::to_string(p.feature).substr(0, 7) : "-"]++;
                }
            int shown = 0;
            for (auto& [k, c] : own)
                if (c > 300 && shown++ < 25) std::cerr << "   finest " << k << " x" << c << "\n";
        }
        std::cerr << "dc faces " << mesh.faces.size() << " " << checkTopology(mesh).text() << "\n";
        if (!std::getenv("MORPH_NOREMESH")) {
            RemeshOptions ro;
            if (auto* a = std::getenv("MORPH_ALPHA")) ro.alpha = std::stod(a);
            Remesher rm(body, mesh, ro);
            rm.verbose = true;
            if (auto* st = std::getenv("MORPH_STAGES")) rm.stages = std::stoi(st);
            mesh = rm.run();
        }
        auto t1 = std::chrono::steady_clock::now();
    {
        std::vector<char> used(plan.parts.size(), 0);
        for (int o : mesh.owners) used.at(o) = 1;
        std::string hidden;
        for (size_t i = 0; i < used.size(); ++i)
            if (!used[i]) hidden += " " + plan.parts[i].id;
        if (!hidden.empty()) std::cerr << "parts without faces (not Q1):" << hidden << "\n";
    }
        std::cerr << "vertices " << mesh.positions.size() << " faces " << mesh.faces.size() << " nodes "
                  << mesher.nodes.size() << " ms " << std::chrono::duration<double, std::milli>(t1 - t0).count() << "\n";
        if (std::getenv("MORPH_ANALYZE")) {
            std::unordered_map<std::uint64_t, int> edges;
            std::map<std::string, int> causes;
            auto nrm = [&](int f) {
                auto t = mesh.faces[f];
                return unit(cross(sub(mesh.positions[t[1]], mesh.positions[t[0]]), sub(mesh.positions[t[2]], mesh.positions[t[0]])));
            };
            for (int f = 0; f < (int)mesh.faces.size(); ++f)
                for (int k = 0; k < 3; ++k) {
                    int a = mesh.faces[f][k], b = mesh.faces[f][(k+1)%3];
                    auto key = edgeKey(std::min(a, b), std::max(a, b));
                    auto it = edges.find(key);
                    if (it == edges.end()) { edges[key] = f; continue; }
                    double ang = std::acos(std::clamp(dot(nrm(f), nrm(it->second)), -1., 1.))*180/PI;
                    if (ang <= 30) continue;
                    Vec3 mid = scale(add(mesh.positions[a], mesh.positions[b]), .5);
                    auto p = body.probe(mid);
                    double len = norm(sub(mesh.positions[a], mesh.positions[b]));
                    // shortest edge among the two faces
                    double shortest = INFINITY;
                    for (int g : {f, it->second})
                        for (int j = 0; j < 3; ++j)
                            shortest = std::min(shortest, norm(sub(mesh.positions[mesh.faces[g][j]], mesh.positions[mesh.faces[g][(j+1)%3]])));
                    std::string cause = plan.parts[p.owner].id + (len/p.local > .8 ? " coarse" : shortest < .1*len ? " sliver" : " other");
                    causes[cause]++;
                    static int shown = 0;
                    if (p.owner == 0 && shown++ < 400 && std::getenv("MORPH_ANALYZE")[0] == '2')
                        std::cout << mid[0] << " " << mid[1] << " " << mid[2] << " " << ang << " " << len << " " << p.local << "\n";
                }
            for (auto& [c, n] : causes) std::cerr << "  bad " << c << " x" << n << "\n";
        }
        std::vector<int> bad;
        std::cerr << "topology " << checkTopology(mesh, &bad).text() << "\n";
        for (size_t i = 0; i < bad.size() && i < 12; ++i) {
            auto f = mesh.faces[bad[i]];
            auto c = scale(add(add(mesh.positions[f[0]], mesh.positions[f[1]]), mesh.positions[f[2]]), 1./3);
            auto p = body.probe(c);
            std::cerr << "  bad face at " << c[0] << " " << c[1] << " " << c[2] << " owner "
                      << (p.owner >= 0 ? plan.parts[p.owner].id : "-") << " feature " << p.feature << "\n";
        }
        if (std::getenv("MORPH_QUIET")) return 0;
        std::cout << "{\"positions\":[";
        for (size_t i = 0; i < mesh.positions.size(); ++i) {
            auto& p = mesh.positions[i];
            std::cout << (i ? "," : "") << "[" << pyFloat(p[0]) << "," << pyFloat(p[1]) << "," << pyFloat(p[2]) << "]";
        }
        std::cout << "],\"faces\":[";
        for (size_t i = 0; i < mesh.faces.size(); ++i) {
            auto& f = mesh.faces[i];
            std::cout << (i ? "," : "") << "[" << f[0] << "," << f[1] << "," << f[2] << "]";
        }
        std::cout << "]}\n";
    }
    else if (cmd == "export") return exportGlb(plan, seed, argc, argv);
    else return 2;
    return 0;
} catch (const std::exception& e) {
    std::cerr << "morph: " << e.what() << "\n";
    return 1;
}
