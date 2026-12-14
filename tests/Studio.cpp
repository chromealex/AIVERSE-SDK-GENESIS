// Loads the GENESIS Studio module the way Studio's generic native loader does
// (aiverse-studio-plugin-1) and checks its operations. Independent of the
// world reply's schema number and design fields.
#include "engine/platform/PluginJson.h"
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>
#include <stdexcept>
#include <string>
#if defined(_WIN32)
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
    CHECK(ops.isArray() && ops.arr.size() == 4);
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
    auto small = parsed(brief.text);
    CHECK(small["experiment"].str() == "world" && small["creatures"].arr.size() == world["creatures"].arr.size());
    CHECK(brief.text.find("\"recipe\"") == std::string::npos && brief.text.size() < full.text.size());
    for (size_t i = 0; i < small["creatures"].arr.size(); ++i)
        CHECK(small["creatures"].arr[i]["role"].str() == world["creatures"].arr[i]["role"].str());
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
