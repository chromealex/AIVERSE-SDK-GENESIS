#pragma once
// Shared by the tutorial programs: a synchronous plugin call for console tools and tests.
// In a game you pass a callback to plugins::call and the platform loop pumps it every frame.
#include "engine/platform/PluginJson.h"
#include "engine/platform/Plugins.h"
#include <cstdio>
#include <cstdlib>
#include <string>

namespace tutorial {
namespace json=aiverse::plugins::json;

inline json::Value call(const std::string& method,const std::string& request) {
    aiverse::plugins::Result result;
    bool done=false;
    aiverse::plugins::call("genesis",method,request,[&](const aiverse::plugins::Result& r) { result=r; done=true; });
    for (int i=0;i<4 && !done;++i) aiverse::plugins::pump();
    if (!done || !result.ok) {
        std::fprintf(stderr,"genesis %s failed: %s\n",method.c_str(),done ? result.error.c_str() : "no reply");
        std::exit(1);
    }
    return json::parseOr(result.data);
}

inline void expect(bool ok,const char* what) {
    if (!ok) { std::fprintf(stderr,"tutorial check failed: %s\n",what); std::exit(1); }
}
} // namespace tutorial
