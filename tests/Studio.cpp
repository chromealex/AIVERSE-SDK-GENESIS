// Loads the GENESIS Studio module the way Studio's generic native loader does
// (aiverse-studio-plugin-1) and checks its operations. Independent of the
// world reply's schema number and design fields.
#include "engine/platform/PluginJson.h"
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <algorithm>
#include <cctype>
#include <iostream>
#include <set>
#include <stdexcept>
#include <string>
#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#else
#include <dlfcn.h>
#endif

using namespace aiverse;
using plugins::json::Value;
#define CHECK(test) do { if (!(test)) throw std::runtime_error(#test); } while(false)

using Reply = void (*)(void*, int, const char*);
using Request = void (*)(const char*, const char*, const char*, void*, Reply);

struct Answer { int error = -1; std::string text; };

Answer call(Request invoke, const char* op, const std::string& params, const char* project = "") {
    Answer a;
    int calls = 0;
    struct Ctx { Answer* a; int* calls; } ctx{&a, &calls};
    invoke(op, project, params.c_str(), &ctx, [](void* c, int error, const char* text) {
        auto& x = *static_cast<Ctx*>(c);
        ++*x.calls;
        x.a->error = error;
        x.a->text = text ? text : "";
    });
    CHECK(calls == 1);
    return a;
}

Value parsed(const std::string& text) {
    Value v;
    std::string error;
    if (!plugins::json::parse(text, v, &error)) throw std::runtime_error("Invalid JSON: " + error);
    return v;
}

int main(int argc, char** argv) try {
    CHECK(argc == 2);
#if defined(_WIN32)
    auto handle = LoadLibraryA(argv[1]);
    CHECK(handle);
    auto invoke = reinterpret_cast<Request>(GetProcAddress(handle, "aiverseStudioPluginV1"));
#else
    auto handle = dlopen(argv[1], RTLD_NOW | RTLD_LOCAL);
    if (!handle) throw std::runtime_error(dlerror());
    auto invoke = reinterpret_cast<Request>(dlsym(handle, "aiverseStudioPluginV1"));
#endif
    CHECK(invoke);

    // Operation list: what StudioPlugin.cpp validates (name, object schema, unique, "genesis_" prefix).
    auto list = call(invoke, "", "{}");
    CHECK(list.error == 0);
    auto ops = parsed(list.text);
    CHECK(ops.isArray() && ops.arr.size() == 11);
    std::set<std::string> names;
    for (const auto& op : ops.arr) {
        const auto name = op["name"].str();
        CHECK(name.rfind("genesis_", 0) == 0 && name.size() <= 64);
        for (char c : name) CHECK((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_');
        CHECK(op["schema"].isObject() && op["schema"]["type"].str() == "object");
        CHECK(!op["description"].str().empty());
        CHECK(names.insert(name).second);
    }
    CHECK(names.count("genesis_world") && names.count("genesis_world_options"));
    CHECK(names.count("genesis_form_mesh") && names.count("genesis_populate"));
    CHECK(names.count("genesis_catalog") && names.count("genesis_share") && names.count("genesis_describe"));
    CHECK(names.count("genesis_exoplanet") && names.count("genesis_atlas") && names.count("genesis_wildlife") && names.count("genesis_wildflora"));
    for (const auto& op : ops.arr)
        if (op["name"].str() == "genesis_world") {
            const auto& p = op["schema"]["properties"];
            for (auto key : {"preset", "generations", "seed", "style", "budgetMs", "creatures", "summary", "gravityMilliG",
                             "timeline", "atEpoch", "interventions"})
                CHECK(p.find(key));
        }

    auto options = call(invoke, "genesis_world_options", "{}");
    CHECK(options.error == 0);
    auto o = parsed(options.text);
    CHECK(o["presets"].arr.size() == 6 && o["styles"].arr.size() == 4 && o["roles"].arr.size() == 3);
    CHECK(o["scary"].arr.size() == 3 && o["limits"]["generations"]["max"].i64() == 512);

    auto full = call(invoke, "genesis_world", R"({"preset":"earth"})");
    if (full.error) throw std::runtime_error("world failed: " + full.text);
    auto world = parsed(full.text);
    CHECK(world["experiment"].str() == "world" && world["creatures"].isArray() && !world["creatures"].arr.empty());
    CHECK(full.text.find("\"recipe\"") != std::string::npos);

    auto brief = call(invoke, "genesis_world", R"({"preset":"earth","summary":true})");
    if (brief.error) throw std::runtime_error("summary failed: " + brief.text);
    auto summary = parsed(brief.text);
    CHECK(summary["experiment"].str() == "world" && summary["creatures"].arr.size() == world["creatures"].arr.size());
    CHECK(brief.text.find("\"recipe\"") == std::string::npos && brief.text.size() < full.text.size());
    for (size_t i = 0; i < summary["creatures"].arr.size(); ++i)
        CHECK(summary["creatures"].arr[i]["role"].str() == world["creatures"].arr[i]["role"].str());
    // Same request, same reply.
    CHECK(call(invoke, "genesis_world", R"({"summary":true,"preset":"earth"})").text == brief.text);

    // History: timeline, rewind and interventions pass through to `world`.
    auto past = parsed(call(invoke, "genesis_world", R"({"summary":true,"timeline":8,"atEpoch":128,)"
        R"("interventions":[{"epoch":50,"act":"pin","niche":"swimmer"}]})").text);
    CHECK(past["evolution"]["atEpoch"].i64() == 128 && past["evolution"]["timeline"].arr.size() == 2);
    CHECK(past["evolution"]["events"].arr[0]["result"].str() == "applied");
    for (auto bad : {R"({"preset":"venus"})", R"({"lineage":"human"})", R"({"gravityMilliG":"high"})",
                     R"({"summary":1})", "[]", "{"}) {
        auto a = call(invoke, "genesis_world", bad);
        CHECK(a.error != 0 && !a.text.empty());
    }
    // Draft form mesh: queued, then ready from the worker; a repeat is a cache hit.
    std::string vector;
    for (const auto& p : world["bodyPlans"].arr)
        if (p["niche"].str() == "grazer") vector = plugins::json::dump(p["vector"]);
    CHECK(!vector.empty());
    auto first = parsed(call(invoke, "genesis_form_mesh", R"({"vector":)" + vector + "}").text);
    CHECK(first["status"].str() == "pending" || first["status"].str() == "ready");
    const auto t0 = std::chrono::steady_clock::now();
    auto ready = call(invoke, "genesis_form_mesh", R"({"wait":120000,"vector":)" + vector + "}");
    CHECK(ready.error == 0);
    auto mesh = parsed(ready.text);
    if (mesh["status"].str() != "ready") throw std::runtime_error("mesh: " + ready.text.substr(0, 300));
    CHECK(mesh["key"].str() == first["key"].str());
    CHECK(mesh["positions"].arr.size() == 3 * size_t(mesh["vertices"].i64()));
    CHECK(mesh["faces"].arr.size() == 3 * size_t(mesh["triangles"].i64()) && mesh["triangles"].i64() > 1000);
    CHECK(mesh["faceParts"].arr.size() == size_t(mesh["triangles"].i64()) && !mesh["parts"].arr.empty());
    const auto t1 = std::chrono::steady_clock::now();
    CHECK(call(invoke, "genesis_form_mesh", R"({"vector":)" + vector + "}").text == ready.text);
    CHECK(std::chrono::steady_clock::now() - t1 < std::chrono::milliseconds(500));
    for (auto bad : {R"({})", R"({"vector":[]})", R"({"vector":{"version":"x"}})", R"({"vector":{},"color":1})"}) {
        auto a = call(invoke, "genesis_form_mesh", bad);
        CHECK(a.error != 0 && !a.text.empty());
    }

    // Population: same request, same plan; counts within budgets; saved into the project.
    auto pop = call(invoke, "genesis_populate", R"({"preset":"earth","save":false,"areaM":500,"maxAgents":200})");
    if (pop.error) throw std::runtime_error("populate failed: " + pop.text);
    auto population = parsed(pop.text);
    CHECK(population["schema"].str() == "genesis.population/1" && population["animals"].arr.size() == 5);
    CHECK(population["plants"].arr.size() == 4 && population["world"]["experiment"].str() == "world");
    CHECK(population["spawn"]["agents"].i64() > 0 && population["spawn"]["agents"].i64() <= 200);
    long long present = 0;
    for (const auto& a : population["animals"].arr) {
        long long grouped = 0;
        for (const auto& g : a["groups"].arr) {
            grouped += g["count"].i64();
            CHECK(std::llabs(g["centerM"].arr[0].i64()) <= 250 && std::llabs(g["centerM"].arr[1].i64()) <= 250);
        }
        CHECK(grouped == a["spawn"].i64() && a["spawn"].i64() <= std::max(a["count"].i64(), a["groupSize"].i64()));
        if (a["present"].b) { ++present; CHECK(a["spawn"].i64() > 0); }
    }
    CHECK(present >= 4);  // Earth: grazers, predators, flyers, crawlers and swimmers
    CHECK(pop.text.find("\"recipe\"") == std::string::npos);
    CHECK(call(invoke, "genesis_populate", R"({"save":false,"areaM":500,"maxAgents":200,"preset":"earth"})").text == pop.text);
    const auto dir = std::filesystem::temp_directory_path() / "genesis-studio-check";
    std::filesystem::remove_all(dir);
    std::filesystem::create_directories(dir);
    auto saved = call(invoke, "genesis_populate", R"({"preset":"ocean","name":"sea-1"})", dir.string().c_str());
    if (saved.error) throw std::runtime_error("populate save failed: " + saved.text);
    CHECK(parsed(saved.text)["saved"].str() == "genesis/sea-1.population.json");
    CHECK(std::filesystem::exists(dir / "genesis" / "sea-1.population.json"));
    std::filesystem::remove_all(dir);
    for (auto bad : {R"({"areaM":10})", R"({"name":"../x"})", R"({"save":1})", R"({"preset":"venus","save":false})"}) {
        auto a = call(invoke, "genesis_populate", bad);
        CHECK(a.error != 0 && !a.text.empty());
    }
    CHECK(call(invoke, "genesis_populate", R"({"preset":"earth"})").error != 0);  // save without a project

    // World codes: short, round-trip, checksummed; the decoded request grows the same world.
    const char* shared = R"({"preset":"earth","seed":3,"gravityMilliG":1800,"temperatureC":-5,"style":"cute","generations":96,)"
        R"("creatures":[{"role":"predator","count":2,"legs":4,"scary":"low","maxSizeMm":1500},{"role":"producer"}],)"
        R"("interventions":[{"epoch":300,"act":"mutate","niche":"grazer","change":"cover","cover":"scales"},)"
        R"({"epoch":400,"act":"move","niche":"swimmer","to":"crawler"},{"epoch":500,"act":"pin","niche":"flyer"}],"summary":true})";
    auto coded = parsed(call(invoke, "genesis_share", std::string(R"({"request":)") + shared + "}").text);
    const auto codeText = coded["code"].str();
    CHECK(codeText.rfind("G1-", 0) == 0 && codeText.size() < 120);
    const auto simple = parsed(call(invoke, "genesis_share", R"({"request":{"preset":"earth","seed":3,"gravityMilliG":1800}})").text)["code"].str();
    CHECK(simple.size() <= 24);  // e.g. G1-0408-0G1G-2...
    auto back = parsed(call(invoke, "genesis_share", R"({"code":")" + codeText + R"("})").text);
    CHECK(plugins::json::dump(back["request"]) == plugins::json::dump(coded["request"]));
    CHECK(back["request"]["interventions"].arr.size() == 3 && back["request"]["creatures"].arr[0]["maxSizeMm"].i64() == 1500);
    CHECK(back["request"]["temperatureC"].i64() == -5 && !back["request"].find("summary"));
    auto direct = parsed(std::string(shared));
    direct.obj.erase(std::remove_if(direct.obj.begin(), direct.obj.end(), [](const auto& kv) { return kv.first == "summary"; }), direct.obj.end());
    auto viaCode = back["request"];
    viaCode.set("summary", Value::boolean_(true));
    direct.set("summary", Value::boolean_(true));
    CHECK(parsed(call(invoke, "genesis_world", plugins::json::dump(viaCode)).text)["bodyPlans"].arr.size() == 5);
    CHECK(plugins::json::dump(parsed(call(invoke, "genesis_world", plugins::json::dump(viaCode)).text)["bodyPlans"]) ==
          plugins::json::dump(parsed(call(invoke, "genesis_world", plugins::json::dump(direct)).text)["bodyPlans"]));
    auto lower = codeText;
    for (auto& c : lower) c = char(std::tolower(c));
    CHECK(call(invoke, "genesis_share", R"({"code":")" + lower + R"("})").error == 0);
    auto typo = codeText;
    typo[5] = typo[5] == 'A' ? 'B' : 'A';
    CHECK(call(invoke, "genesis_share", R"({"code":")" + typo + R"("})").error != 0);
    for (auto bad : {R"({})", R"({"request":{"preset":"venus"}})", R"({"request":{"color":1}})", R"({"code":"X1-AAAA"})"})
        CHECK(call(invoke, "genesis_share", bad).error != 0);

    // Catalog: curated planets with codes; save, list, load and delete worlds in the project.
    auto cat = parsed(call(invoke, "genesis_catalog", R"({"action":"list"})").text);
    CHECK(cat["builtin"].arr.size() >= 8 && cat["saved"].arr.empty() && !cat["projectOpen"].b);
    for (const auto& p : cat["builtin"].arr) {
        auto w = call(invoke, "genesis_world", plugins::json::dump(p["request"]));
        if (w.error) throw std::runtime_error(p["id"].str() + ": " + w.text);
    }
    const auto worlds = std::filesystem::temp_directory_path() / "genesis-studio-catalog";
    std::filesystem::remove_all(worlds);
    std::filesystem::create_directories(worlds);
    const auto proj = worlds.string();
    auto keep = call(invoke, "genesis_catalog", std::string(R"({"action":"save","name":"cold-1","note":"холодный мир","request":)") + shared + "}", proj.c_str());
    if (keep.error) throw std::runtime_error("catalog save: " + keep.text);
    CHECK(parsed(keep.text)["code"].str() == codeText);
    CHECK(std::filesystem::exists(worlds / "genesis" / "worlds" / "cold-1.world.json"));
    auto listed = parsed(call(invoke, "genesis_catalog", R"({"action":"list"})", proj.c_str()).text);
    CHECK(listed["saved"].arr.size() == 1 && listed["saved"].arr[0]["note"].str() == "холодный мир");
    CHECK(listed["saved"].arr[0]["summary"]["plans"].arr.size() == 5);
    auto loaded = parsed(call(invoke, "genesis_catalog", R"({"action":"load","name":"cold-1"})", proj.c_str()).text);
    CHECK(plugins::json::dump(loaded["request"]) == plugins::json::dump(coded["request"]));
    CHECK(call(invoke, "genesis_catalog", R"({"action":"delete","name":"cold-1"})", proj.c_str()).error == 0);
    CHECK(parsed(call(invoke, "genesis_catalog", R"({"action":"list"})", proj.c_str()).text)["saved"].arr.empty());
    for (auto bad : {R"({"action":"load","name":"cold-1"})", R"({"action":"save","name":"../x","request":{}})",
                     R"({"action":"save","name":"x"})", R"({"action":"burn"})", R"({"action":"list","x":1})"})
        CHECK(call(invoke, "genesis_catalog", bad, proj.c_str()).error != 0);
    CHECK(call(invoke, "genesis_catalog", R"({"action":"save","name":"x","request":{}})").error != 0);  // no project
    std::filesystem::remove_all(worlds);

    // Description -> request draft (Russian and English), valid for world.
    auto describe = [&](const std::string& text) {
        auto a = call(invoke, "genesis_describe", R"({"text":")" + text + R"("})");
        if (a.error) throw std::runtime_error("describe: " + a.text);
        return parsed(a.text);
    };
    auto cold = describe("Холодная болотистая планета, хищник не страшный, до 1,5 м");
    CHECK(cold["request"]["temperatureC"].i64() == -5 && cold["request"]["rainMm"].i64() == 2500);
    const auto& cast = cold["request"]["creatures"].arr;
    CHECK(cast.size() == 3 && cast[2]["role"].str() == "predator" && cast[2]["scary"].str() == "low");
    CHECK(cast[2]["maxSizeMm"].i64() == 1500 && !cold["understood"].arr.empty() && cold["code"].str().rfind("G1-", 0) == 0);
    auto red = describe("A hot desert world around a red dwarf, 2.5 g, seed 42");
    CHECK(red["request"]["preset"].str() == "redStar" && red["request"]["temperatureC"].i64() == 35);
    CHECK(red["request"]["rainMm"].i64() == 400 && red["request"]["gravityMilliG"].i64() == 2500 && red["request"]["seed"].i64() == 42);
    auto sea = describe("Тёплый ОКЕАНСКИЙ мир с милыми существами");
    CHECK(sea["request"]["oceanPermille"].i64() == 900 && sea["request"]["temperatureC"].i64() == 27);
    CHECK(sea["request"]["style"].str() == "cute");
    CHECK(describe("Season of nice photos")["request"].obj.size() == 1);  // no false hits: only the preset
    for (auto bad : {R"({})", R"({"text":""})", R"({"text":"x","mood":1})"})
        CHECK(call(invoke, "genesis_describe", bad).error != 0);


    // Real planets: catalogue, a quick reply (cached), summary, background jobs, world from a planet, saving.
    auto catalogue = parsed(call(invoke, "genesis_exoplanet", R"({"catalogue":true})").text);
    CHECK(catalogue["planets"].arr.size() >= 15 && catalogue["planets"].arr[0]["id"].str() == "earth");
    CHECK(catalogue["planets"].arr[0]["measured"]["semiMajorAU"].num() == 1);
    auto e0 = std::chrono::steady_clock::now();
    auto t1e = call(invoke, "genesis_exoplanet", R"({"planet":"trappist-1e","massEarth":0.8})");
    auto e1 = std::chrono::steady_clock::now();
    CHECK(t1e.error == 0);
    auto t1eAgain = call(invoke, "genesis_exoplanet", R"({"planet":"trappist-1e","massEarth":0.8})");
    auto e2 = std::chrono::steady_clock::now();
    CHECK(t1eAgain.text == t1e.text && e2 - e1 <= e1 - e0);
    auto exoReply = parsed(t1e.text);
    CHECK(exoReply["experiment"].str() == "exoplanet" && exoReply["derived"]["massEarth"]["value"].num() == 0.8);
    CHECK(!exoReply["verdict"]["climate"].str().empty() && exoReply["request"].isObject());
    auto exoBrief = call(invoke, "genesis_exoplanet", R"({"planet":"trappist-1e","massEarth":0.8,"summary":true})");
    CHECK(exoBrief.error == 0 && exoBrief.text.size() < t1e.text.size() && exoBrief.text.find("\"how\"") == std::string::npos);
    CHECK(parsed(exoBrief.text)["verdict"]["climate"].str() == exoReply["verdict"]["climate"].str());
    auto job = parsed(call(invoke, "genesis_exoplanet", R"({"planet":"mars","timeline":[1,4.57],"background":true})").text);
    CHECK(job["status"].str() == "pending" || job["status"].str() == "ready");
    auto done = parsed(call(invoke, "genesis_exoplanet", R"({"planet":"mars","timeline":[1,4.57],"background":true,"wait":60000})").text);
    CHECK(done["status"].str() == "ready" && done["reply"]["timeline"].arr.size() == 2);
    auto badJob = parsed(call(invoke, "genesis_exoplanet", R"({"planet":"mars","mood":1,"background":true,"wait":60000})").text);
    CHECK(badJob["status"].str() == "failed" && !badJob["error"].str().empty());
    for (auto bad : {R"({"planet":"nowhere"})", R"({"planet":"mars","massEarth":"x"})", R"({"planet":"mars","wait":-1})",
                     R"({"planet":"mars","saveAs":"../x"})"})
        CHECK(call(invoke, "genesis_exoplanet", bad, proj.c_str()).error != 0);
    auto fromPlanet = parsed(call(invoke, "genesis_world", R"({"planet":"kepler-442b","summary":true})").text);
    CHECK(fromPlanet["exoplanet"]["id"].str() == "kepler-442b" && !fromPlanet["plantPlans"].arr.empty());
    auto savedPlanet = parsed(call(invoke, "genesis_exoplanet", R"({"planet":"toi-700d","atAgeGyr":9,"saveAs":"toi-old"})", proj.c_str()).text);
    CHECK(savedPlanet["saved"].str() == "genesis/exoplanet/toi-old.json");
    CHECK(std::filesystem::exists(std::filesystem::path(proj) / "genesis" / "exoplanet" / "toi-old.json"));
    CHECK(call(invoke, "genesis_exoplanet", R"({"planet":"toi-700d","saveAs":"x"})").error != 0);  // no project
    std::filesystem::remove_all(worlds);
    // The atlas answers from the worker: ready with the atlas, or failed when this GENESIS has no atlas method.
    auto atlas = parsed(call(invoke, "genesis_atlas", R"({"planet":"earth","wait":120000})").text);
    CHECK(atlas["status"].str() == "ready" || (atlas["status"].str() == "failed" && !atlas["error"].str().empty()));
    if (atlas["status"].str() == "ready") CHECK(atlas["reply"]["experiment"].str() == "atlas");
    // Generated animals: the list, a draft of one, its .glb in the project.
    auto wild = parsed(call(invoke, "genesis_wildlife", R"({"preset":"superEarth","seed":7,"wait":120000})").text);
    CHECK(wild["status"].str() == "ready" && wild["reply"]["kinds"].arr.size() >= 8);
    const auto wildNumber = plugins::json::dump(wild["reply"]["kinds"].arr[0]["number"]);
    const auto one = R"({"preset":"superEarth","seed":7,"wait":120000,"number":)" + wildNumber;
    auto wildDraft = parsed(call(invoke, "genesis_wildlife", (one + "}").c_str()).text)["reply"]["mesh"];
    CHECK(wildDraft["triangles"].i64() > 100 && wildDraft["faces"].arr.size() == std::size_t(wildDraft["triangles"].i64()) * 3);
    CHECK(wildDraft["faceParts"].arr.size() == std::size_t(wildDraft["triangles"].i64()) && !wildDraft["parts"].arr.empty());
    const auto kept = std::filesystem::temp_directory_path() / "genesis-studio-animals";
    std::filesystem::remove_all(kept);
    std::filesystem::create_directories(kept);
    for (int i = 0; i < 2; ++i) {   // again after the file is deleted: written again, not answered from the cache
        auto savedAnimal = parsed(call(invoke, "genesis_wildlife", (one + R"(,"texture":256,"save":true})").c_str(), kept.string().c_str()).text);
        CHECK(savedAnimal["status"].str() == "ready");
        const auto file = kept / savedAnimal["reply"]["saved"].str();
        CHECK(std::filesystem::file_size(file) > 100000);
        std::filesystem::remove(file);
    }
    auto green = parsed(call(invoke, "genesis_wildflora", R"({"preset":"superEarth","seed":7,"wait":120000})").text);
    CHECK(green["status"].str() == "ready" && green["reply"]["kinds"].arr.size() >= 6);
    const auto tree = R"({"preset":"superEarth","seed":7,"wait":120000,"number":)" + plugins::json::dump(green["reply"]["kinds"].arr[0]["number"]);
    CHECK(parsed(call(invoke, "genesis_wildflora", (tree + "}").c_str()).text)["reply"]["mesh"]["triangles"].i64() > 100);
    auto savedTree = parsed(call(invoke, "genesis_wildflora", (tree + R"(,"texture":256,"save":true})").c_str(), kept.string().c_str()).text);
    CHECK(savedTree["status"].str() == "ready" && std::filesystem::file_size(kept / savedTree["reply"]["saved"].str()) > 50000);
    std::filesystem::remove_all(kept);
    CHECK(call(invoke, "genesis_wildlife", (one + R"(,"save":true})").c_str()).error != 0);   // no project
    CHECK(call(invoke, "genesis_wildlife", R"({"save":true})", proj.c_str()).error != 0);
    CHECK(parsed(call(invoke, "genesis_wildlife", R"({"number":999,"wait":120000})").text)["status"].str() == "failed");
    auto unknown = call(invoke, "genesis_other", "{}");
    CHECK(unknown.error != 0);
    std::cout << "studio plugin: " << ops.arr.size() << " operations, " << world["creatures"].arr.size()
              << " creatures, summary " << brief.text.size() << " of " << full.text.size() << " bytes, draft mesh "
              << mesh["triangles"].i64() << " triangles in " << std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count()
              << " ms, population " << population["spawn"]["agents"].i64() << " animals\n";
    return 0;
} catch (const std::exception& e) {
    std::cerr << "FAILED: " << e.what() << '\n';
    return 1;
}
