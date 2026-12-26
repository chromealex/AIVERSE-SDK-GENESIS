// The planet of a people of peoples_table.h as numbers, for those whose world has no page of its own: enough for examples/planet/Imagine.h to draw its relief and for world_city_ground to find a shore on it.
//   c++ -std=c++20 -O2 -Isrc tools/world/planet_of.cpp -o planet_of && ./planet_of serpents > numbers.json && world_city_ground serpents.ground < numbers.json
// Pull, air, warmth, sea, rain and star are those of the table, the size is that of peoples::story(). The land comes out of a seed, and the seed out of the name.
#include "../../src/Pigment.h"
#include "later_table.h"
#include <cstdio>
#include <string>
int main(int argc, char** argv) {
    namespace pg=aiverse::genesis::pigment; if (argc<2) { std::fputs("planet_of WHO\n",stderr); return 2; } for (const auto& r:peoples::rows()) if (r.id==std::string(argv[1])) {
        std::uint64_t seed=1469598103934665603ull; for (const char* c=r.id;*c;++c) seed=(seed^std::uint64_t(static_cast<unsigned char>(*c)))*1099511628211ull;
        // The red share of its light, from the star the other way round.
        int red=1; for (int i=1;i<1000;++i) if (std::fabs(double(pg::starKelvin(i))-r.starK)<std::fabs(double(pg::starKelvin(red))-r.starK)) red=i;
        // GIVEN(planet-of): a day of 24 hours, an axis as slanted as ours, ground of our colours, 4.57 billion years; nothing in the table says otherwise.
        const double rain=r.rainMm>=0 ? r.rainMm : peoples::rains(r.sea,r.warmC), radius=6371*std::sqrt(std::max(.2,r.g)), au=std::sqrt(std::pow(r.starK/5772,4)); const long Pa=std::lround(101325*r.atm);
        std::printf("{\"schema\":1,\"name\":\"%s\",\"seed\":\"%llu\",\"radiusKm\":%.1f,\"gravityG\":%.3f,\"dayHours\":24,\"tiltDeg\":23,\"locked\":false,\"rocky\":true,\"stage\":\"animals\",\"climate\":\"temperate\",\"surfaceC\":%.1f,\"pressurePa\":%ld,\"sea\":\"%s\",\"overcast\":false,\"rainMm\":%.0f,\"ground\":{\"kind\":\"soil\",\"soil\":[0.2,0.16,0.12],\"rock\":[0.2,0.19,0.17],\"sand\":[0.33,0.28,0.2]},\"star\":{\"temperatureK\":%.0f,\"radiusRad\":0.00465,\"fluxEarth\":1},\"relief\":\"drawn\",\"color\":\"model\",\"cover\":\"model\",\"photo\":false,",r.id,static_cast<unsigned long long>(seed),radius,r.g,r.warmC,Pa,r.sea>0 ? "water" : "none",rain,r.starK);
        std::printf("\"make\":{\"env\":[%ld,%ld,%ld,%ld,1000,%d,%ld,%.0f,400,0,230,24,%ld,0],\"is\":[1,1,1,%d,0],\"ageGyr\":4.57,\"oceans\":%.3f,\"cloud\":-1}}\n",std::lround(r.g*1000),Pa,std::lround(r.oxygen*1000),std::lround(r.warmC),red,std::lround(r.sea*1000),rain,std::lround(au*1000),r.sea>0,r.sea/.71); return 0; }
    std::fputs("no such people\n",stderr); return 1;
}
