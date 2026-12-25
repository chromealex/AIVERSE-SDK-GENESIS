// The history of the people of an imagined planet, for the page: its numbers come in, nationTold() of NationLand.h goes out; an empty line: nobody.
//   nation_told MOONS < numbers.json      tools/world/nations.py asks it for every planet of a systems.json
#include "NationLand.h"
#include <iostream>
#include <iterator>

int main(int argc, char** argv) {
    const std::string numbers{std::istreambuf_iterator<char>(std::cin),{}};
    const auto p=genesis::world::peopled(numbers,argc>1 ? std::atoi(argv[1]) : 0); auto told=genesis::world::nationTold(p.history); const auto shell=genesis::world::shellTold(p.history,p.land);
    if (!shell.empty()) { told.pop_back(); told+=",\"shell\":"+shell+"}"; }      // what the scene draws round their planet, CityShell.h
    if (const auto craft=genesis::world::craftTold(p.history); !craft.empty()) { told.pop_back(); told+=",\"tree\":"+craft+"}"; }
    std::cout<<told<<"\n";
}
