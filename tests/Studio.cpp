// Loads the GENESIS Studio module the way Studio's generic native loader does
// (aiverse-studio-plugin-1) and checks its operations. Independent of the
// world reply's schema number and design fields.
#include "engine/platform/PluginJson.h"
#include <cstdio>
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

Answer call(Request invoke, const char* op, const std::string& params) {
    Answer a;
    int calls = 0;
    struct Ctx { Answer* a; int* calls; } ctx{&a, &calls};
    invoke(op, "", params.c_str(), &ctx, [](void* c, int error, const char* text) {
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
    CHECK(ops.isArray() && ops.arr.size() == 2);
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
    for (const auto& op : ops.arr)
        if (op["name"].str() == "genesis_world") {
            const auto& p = op["schema"]["properties"];
            for (auto key : {"preset", "generations", "seed", "style", "budgetMs", "creatures", "summary", "gravityMilliG"})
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

    for (auto bad : {R"({"preset":"venus"})", R"({"lineage":"human"})", R"({"gravityMilliG":"high"})",
                     R"({"summary":1})", "[]", "{"}) {
        auto a = call(invoke, "genesis_world", bad);
        CHECK(a.error != 0 && !a.text.empty());
    }
    auto unknown = call(invoke, "genesis_other", "{}");
    CHECK(unknown.error != 0);
    std::cout << "studio plugin: " << ops.arr.size() << " operations, " << world["creatures"].arr.size()
              << " creatures, summary " << brief.text.size() << " of " << full.text.size() << " bytes\n";
    return 0;
} catch (const std::exception& e) {
    std::cerr << "FAILED: " << e.what() << '\n';
    return 1;
}
