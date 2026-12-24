#pragma once
// Which build of the SDK this is. The SDK version changes with releases only, while the
// code changes every day, and two builds that differ anywhere in src/ may step a world differently.
//
//   save::build()    "0.1.0+3f9c1a0b7d52": the SDK version and a hash of the sources in src/
//
// The hash comes from GenesisBuild.h, which cmake/GenesisBuild.cmake writes into the build tree
// (this repository, the template game), or from the zip of the light SDK. It covers file names and contents without line-end
// differences, so a Windows checkout of the same commit has the same id. Compiled without it the
// id is "0.1.0+unstamped", and two such builds cannot be told apart: stamp what plays over a network.
#include <string>
#if __has_include(<GenesisBuild.h>)
#include <GenesisBuild.h>       // this build's own, by CMake
#elif __has_include("GenesisPackage.h")
#include "GenesisPackage.h"     // the zip of the light SDK: the sources as they were packed
#endif
#ifndef GENESIS_BUILD
#define GENESIS_BUILD "unstamped"
#endif

namespace aiverse::genesis::api {
inline constexpr const char* sdkVersion="0.1.0";
}
namespace aiverse::genesis::save {
inline std::string build() { return std::string(api::sdkVersion)+"+"+GENESIS_BUILD; }
inline bool stamped() { return std::string(GENESIS_BUILD)!="unstamped"; }
} // namespace aiverse::genesis::save
