// The history of the people of an imagined planet, for the page: its numbers come in, nationTold() of NationLand.h goes out; an empty line: nobody.
//   nation_told MOONS < numbers.json      tools/world/nations.py asks it for every planet of a systems.json
#include "NationLand.h"
#include <iostream>
#include <iterator>

int main(int argc, char** argv) {
    const std::string numbers{std::istreambuf_iterator<char>(std::cin),{}};
    std::cout<<genesis::world::nationTold(genesis::world::peopled(numbers,argc>1 ? std::atoi(argv[1]) : 0).history)<<"\n";
}
