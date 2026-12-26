// Reckons the long history of life on one planet and keeps it, so that a visitor's device only has to go on from its end:
//   g++ -std=c++20 -O2 -ffp-contract=off -Isrc tools/history.cpp -o history && ./history SEED MY OUT.txt gravity_mg=864 pressure_Pa=90000 ...
// SEED: as a page holds it (Atlas), MY: million years, 540 for all the time animals have had on Earth (some five minutes on one core, 140 kB packed).
// The planet: the fields of bodyplan::Environment by name, in its own whole numbers; what is not said is the Earth's. `descent::Descent(descent::world(e),text,seed)` goes on from the file.
#include "Descent.h"
#include <cstdlib>
#include <fstream>
#include <iostream>
using namespace aiverse::genesis;
int main(int count, char** given) {
    if (count<4) { std::cerr<<"history SEED MY OUT.txt [field=number ...]\n"; return 2; }
    bodyplan::Environment e; for (int i=4;i<count;++i) { const std::string word=given[i]; const auto cut=word.find('='); const std::string name=word.substr(0,cut); if (cut==std::string::npos) { std::cerr<<"no number in "<<word<<'\n'; return 2; } const long long v=std::atoll(word.c_str()+cut+1); bool known=false;
        const auto field=[&](const char* n, auto& f) { if (name==n) { f=static_cast<std::remove_reference_t<decltype(f)>>(v); known=true; } };
        field("gravity_mg",e.gravity_mg); field("pressure_Pa",e.pressure_Pa); field("oxygen_permille",e.oxygen_permille); field("temperature_C",e.temperature_C); field("light_permille",e.light_permille); field("red_permille",e.red_permille); field("radiation_permille",e.radiation_permille);
        field("magnetic_permille",e.magnetic_permille); field("ocean_permille",e.ocean_permille); field("rain_mm",e.rain_mm); field("locked",e.locked); field("carbon_ppm",e.carbon_ppm); field("nitrogen_permille",e.nitrogen_permille); field("edge_nm",e.edge_nm); if (!known) { std::cerr<<"no field "<<name<<'\n'; return 2; } }
    descent::Descent d(descent::world(e),std::strtoull(given[1],nullptr,10)); d.until(std::atof(given[2])); std::ofstream(given[3])<<d.kept(); int land=0, large=0, walk=0; for (const auto& k:d.living) if (!descent::wet(d.world.places[std::size_t(k.place)].realm)) { ++land; large+=k.trait.kg>1; walk+=k.trait.kg>1 && k.trait.stands; }
    std::cout<<d.ageMy<<" My, "<<d.tries<<" children, "<<d.living.size()<<" kinds, "<<land<<" on land, "<<large<<" of them over a kilogram, "<<walk<<" of those on legs\n"; return 0; }
