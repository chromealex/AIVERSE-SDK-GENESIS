// Line host for the GENESIS Studio module: loads it like Studio's native loader
// and answers one request per stdin line, {"op": name, "params": {...}}, with one
// stdout line {"ok": true, "result": <reply>} or {"ok": false, "error": text}.
// `studio_host <module> [projectDir]`. Used by tests/studio_panel.mjs to drive
// the panel against the real module without Studio.
#include "engine/platform/PluginJson.h"
#include <iostream>
#include <string>
#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#else
#include <dlfcn.h>
#endif

using aiverse::plugins::json::Value;
using Reply = void (*)(void*, int, const char*);
using Request = void (*)(const char*, const char*, const char*, void*, Reply);

int main(int argc, char** argv) {
    if (argc < 2) return 2;
#if defined(_WIN32)
    auto handle = LoadLibraryA(argv[1]);
    auto invoke = handle ? reinterpret_cast<Request>(GetProcAddress(handle, "aiverseStudioPluginV1")) : nullptr;
#else
    auto handle = dlopen(argv[1], RTLD_NOW | RTLD_LOCAL);
    auto invoke = handle ? reinterpret_cast<Request>(dlsym(handle, "aiverseStudioPluginV1")) : nullptr;
#endif
    if (!invoke) { std::cerr << "cannot load " << argv[1] << '\n'; return 1; }
    const std::string project = argc > 2 ? argv[2] : "";
    std::string line;
    while (std::getline(std::cin, line)) {
        Value request;
        Value out = Value::object();
        if (!aiverse::plugins::json::parse(line, request) || !request.isObject()) {
            out.set("ok", Value::boolean_(false)).set("error", Value::string("bad request line"));
        } else {
            const std::string op = request["op"].str();
            const auto* p = request.find("params");
            const std::string params = p ? aiverse::plugins::json::dump(*p) : "{}";
            struct Answer { int error = -1; std::string text; } a;
            invoke(op.c_str(), project.c_str(), params.c_str(), &a, [](void* c, int error, const char* text) {
                auto& x = *static_cast<Answer*>(c);
                x.error = error;
                x.text = text ? text : "";
            });
            Value result;
            if (a.error == 0 && aiverse::plugins::json::parse(a.text, result))
                out.set("ok", Value::boolean_(true)).set("result", std::move(result));
            else
                out.set("ok", Value::boolean_(false)).set("error", Value::string(a.text));
        }
        std::cout << aiverse::plugins::json::dump(out) << std::endl;
    }
    return 0;
}
