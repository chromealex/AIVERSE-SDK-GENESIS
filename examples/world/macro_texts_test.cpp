// The shader texts that are put together by replacing pieces of other texts (tools/macro/EngineGlsl.h, Macro.h, Pave.h): a piece that is no longer
// there throws, and in the browser that stops the whole scene the first time somebody comes near the ground. No device is needed.
#include "Macro.h"
#include "Pave.h"
#include <cstdio>
#include <exception>
#include <regex>

int main() {
    try {
        for (const bool dense:{false,true}) if (genesis::macro::engineGlsl(dense).empty()) return 1;
        for (const bool lean:{false,true}) for (const bool grains:{false,true}) {
            const auto s=genesis::world::Macro::glsl(9,3,lean,grains);
            if (s.find("void macroGround(")==std::string::npos) { std::printf("no macroGround, lean %d grains %d\n",lean,grains); return 1; }
            // A part of a vector of a block asked by a changing number, list[a][i], beside the same of an own vector: Direct3D refuses the program, and its first
            // drawing takes the card away (docs/world-viewer.md, "Windows").
            std::smatch m; if (std::regex_search(s,m,std::regex(R"(\w+\[[^\[\]]*\]\[[^\[\]]*[A-Za-z_][^\[\]]*\])"))) { std::printf("a part of a vector by a changing number: %s\n",m.str().c_str()); return 1; }
        }
        // Every bed of a canyon has its own stone, a material of layers.json (Strata.h); the old crystalline rock and the plateau have the body's own.
        using M=genesis::world::Macro; int own=0; for (int k=0;k<=genesis::planet::Strata::kLast;++k) { const int s=M::stoneOf(k); if (s<-1 || s>=M::kBeds) return 1; own+=s<0; }
        if (own!=2 || M::stoneName(M::stoneOf(genesis::planet::Strata::kRed))!="limestone" || M::stoneName(M::stoneOf(11))!="sandstone") { std::puts("the stones of the beds"); return 1; }
    } catch (const std::exception& e) { std::printf("failed: %s\n",e.what()); return 1; }
    std::puts("macro texts: fine"); return 0;
}
