#pragma once
// A real planet for the scenes (genesis_scene, genesis_wild) from the environment:
//
//   GENESIS_SCENE_PLANET=<catalogue id>            e.g. mars, venus, proxima-b, toi-700d (genesis_exoplanet --list)
//   GENESIS_SCENE_EXOPLANET=<exoplanet request>    a JSON object (starts with '{') or the path of a file holding one,
//                                                  e.g. what GENESIS Studio's exoplanet panel saves
//
// The planet replaces the request's preset; a request that already names "planet" or "exoplanet"
// (the command line) wins over the environment.
#include "engine/platform/PluginJson.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>

namespace aiverse::genesis::scene {

// Returns false (and prints why) when GENESIS_SCENE_EXOPLANET is set but unreadable.
inline bool planetFromEnv(plugins::json::Value& request) {
    namespace pj=plugins::json;
    if (request.find("planet") || request.find("exoplanet")) return true;
    const char* id=std::getenv("GENESIS_SCENE_PLANET");
    const char* ex=std::getenv("GENESIS_SCENE_EXOPLANET");
    if ((!id || !*id) && (!ex || !*ex)) return true;
    auto forget=[&](const char* key) {
        auto& o=request.obj;
        o.erase(std::remove_if(o.begin(),o.end(),[&](const pj::Member& m) { return m.first==key; }),o.end());
    };
    forget("preset");
    if (ex && *ex) {
        std::string text=ex;
        if (text.find_first_not_of(" \t\r\n")!=std::string::npos && text[text.find_first_not_of(" \t\r\n")]!='{') {
            std::ifstream f(text);
            if (!f) { std::fprintf(stderr,"GENESIS_SCENE_EXOPLANET: cannot read %s\n",ex); return false; }
            std::stringstream ss; ss<<f.rdbuf(); text=ss.str();
        }
        pj::Value v;
        std::string error;
        if (!pj::parse(text,v,&error) || !v.isObject()) {
            std::fprintf(stderr,"GENESIS_SCENE_EXOPLANET: not an exoplanet request object (%s)\n",error.c_str());
            return false;
        }
        // A saved request may itself name a catalogue planet: {"planet":"trappist-1e","ageGyr":3}.
        request.set("exoplanet",v);
        return true;
    }
    request.set("planet",pj::Value::string(id));
    return true;
}

} // namespace aiverse::genesis::scene
