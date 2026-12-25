// genesis_wild on Android: an app has no shell environment, so the settings genesis_wild reads from
// the environment (GENESIS_QUALITY, GENESIS_WILD_SCRIPT, GENESIS_WILD_REPORT, AIVERSE_*...) come from
// a file in the app's external files dir, which adb can write without root or a debuggable build:
//
//   /sdcard/Android/data/<package>/files/genesis.env      one KEY=value per line, # starts a comment
//
// The file is the whole configuration: AIVERSE_* variables and arguments that the engine took from the
// debug.aiverse.* system properties (global on the phone, so another AIVERSE app's test settings) are
// dropped first. The process then runs in that dir, so relative paths (GENESIS_WILD_REPORT=mobile.json) land there
// and `adb pull` fetches them. The creature cache defaults to <files>/creatures: copy a cache baked on
// a desktop there (the app cannot run genesis_bake, Creatures.h reads the cache only).
// tools/android/wild_apk.sh builds the APK, tools/android/wild_run.sh runs it with a given env.
// Elsewhere apply() does nothing.
#pragma once
#if defined(__ANDROID__)
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
#include <unistd.h>
#include <vector>
extern char** environ;
#endif

namespace aiverse::genesis::scene::android_env {

#if defined(__ANDROID__)
inline std::string trim(std::string s) {
    const auto b=s.find_first_not_of(" \t\r\n");
    if (b==std::string::npos) return {};
    return s.substr(b,s.find_last_not_of(" \t\r\n")-b+1);
}

// Returns the argument count genesis_wild should use (adb's debug.aiverse.args are not for it).
inline int apply(int argc) {
    if (argc>1) std::printf("android env: ignoring %d argument(s) from debug.aiverse.args\n",argc-1);
    std::vector<std::string> props;
    for (char** e=environ;e && *e;++e) if (std::string(*e).rfind("AIVERSE_",0)==0) props.emplace_back(std::string(*e).substr(0,std::string(*e).find('=')));
    for (const auto& k:props) { unsetenv(k.c_str()); std::printf("android env: dropped %s from debug.aiverse.env*\n",k.c_str()); }
    std::string package;
    { std::ifstream in("/proc/self/cmdline",std::ios::binary); std::getline(in,package,'\0'); }
    if (const auto colon=package.find(':'); colon!=std::string::npos) package.resize(colon);   // ":process" suffix
    if (package.empty()) return 1;
    const std::string dir="/storage/emulated/0/Android/data/"+package+"/files";
    if (chdir(dir.c_str())!=0) { std::fprintf(stderr,"android env: no %s\n",dir.c_str()); return 1; }
    std::ifstream in(dir+"/genesis.env");
    for (std::string line; std::getline(in,line);) {
        line=trim(line);
        const auto eq=line.find('=');
        if (line.empty() || line[0]=='#' || eq==std::string::npos) continue;
        const std::string key=trim(line.substr(0,eq)), value=trim(line.substr(eq+1));
        setenv(key.c_str(),value.c_str(),1);
        std::printf("android env: %s=%s\n",key.c_str(),value.c_str());
    }
    setenv("GENESIS_SCENE_CACHE",(dir+"/creatures").c_str(),0);
    std::fflush(stdout);
    return 1;
}
#else
inline int apply(int argc) { return argc; }
#endif

} // namespace aiverse::genesis::scene::android_env
