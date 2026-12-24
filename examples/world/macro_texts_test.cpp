// The shader texts that are put together by replacing pieces of other texts (tools/macro/EngineGlsl.h, Macro.h, Pave.h): a piece that is no longer
// there throws, and in the browser that stops the whole scene the first time somebody comes near the ground. No device is needed.
#include "Macro.h"
#include "Pave.h"
#include <cstdio>
#include <exception>

int main() {
    try {
        for (const bool dense:{false,true}) if (genesis::macro::engineGlsl(dense).empty()) return 1;
        for (const bool lean:{false,true}) for (const bool grains:{false,true}) {
            const auto s=genesis::world::Macro::glsl(9,3,lean,grains);
            if (s.find("void macroGround(")==std::string::npos) { std::printf("no macroGround, lean %d grains %d\n",lean,grains); return 1; }
        }
    } catch (const std::exception& e) { std::printf("failed: %s\n",e.what()); return 1; }
    std::puts("macro texts: fine"); return 0;
}
