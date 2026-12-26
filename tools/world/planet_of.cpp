// The planet of a people of peoples_table.h as numbers, for those whose world has no page of its own: enough for examples/planet/Imagine.h to draw its relief and for world_city_ground to find a shore on it.
//   c++ -std=c++20 -O2 -Isrc tools/world/planet_of.cpp -o planet_of && ./planet_of serpents > numbers.json && world_city_ground serpents.ground < numbers.json
// Pull, air, warmth, sea, rain and star are those of the table, the size is that of peoples::story(); how it turns and what its ground looks like is in spin.h. The land comes out of a seed, and the seed out of the name.
#include "../../src/Pigment.h"
#include "spin.h"
#include <cstdio>
#include <string>
int main(int argc, char** argv) {
    namespace pg=aiverse::genesis::pigment; if (argc<2) { std::fputs("planet_of WHO\n",stderr); return 2; } for (const auto& r:peoples::rows()) if (r.id==std::string(argv[1])) {
        const auto turn=peoples::spin(r); const auto ground=peoples::soil(r); const auto tint=[](const auto& c) { char b[64]; std::snprintf(b,sizeof b,"[%.3f,%.3f,%.3f]",double(c[0])/1000,double(c[1])/1000,double(c[2])/1000); return std::string(b); }; std::fprintf(stderr,"a day of %.1f h, tilted %.0f degrees%s; %s\n",turn.dayHours,turn.tiltDeg,turn.locked ? ", one face to its star" : "",ground.why.c_str());
        // The red share of its light, from the star the other way round.
        int red=1; for (int i=1;i<1000;++i) if (std::fabs(double(pg::starKelvin(i))-r.starK)<std::fabs(double(pg::starKelvin(red))-r.starK)) red=i;
        // GIVEN(planet-of): 4.57 billion years old and 400 parts of carbon dioxide in a million; nothing in the table says otherwise.
        const double rain=r.rainMm>=0 ? r.rainMm : peoples::rains(r.sea,r.warmC), radius=peoples::sizeKm(r), au=turn.au; const long Pa=std::lround(101325*r.atm);
        std::printf("{\"schema\":1,\"name\":\"%s\",\"seed\":\"%llu\",\"radiusKm\":%.1f,\"gravityG\":%.3f,\"dayHours\":%.1f,\"tiltDeg\":%.1f,\"locked\":%s,\"rocky\":true,\"stage\":\"animals\",\"climate\":\"temperate\",\"surfaceC\":%.1f,\"pressurePa\":%ld,\"sea\":\"%s\",\"overcast\":false,\"rainMm\":%.0f,\"ground\":{\"kind\":\"soil\",\"soil\":%s,\"rock\":%s,\"sand\":%s},\"star\":{\"temperatureK\":%.0f,\"radiusRad\":0.00465,\"fluxEarth\":1},\"relief\":\"drawn\",\"color\":\"model\",\"cover\":\"model\",\"photo\":false,",r.id,static_cast<unsigned long long>(turn.seed),radius,r.g,turn.dayHours,turn.tiltDeg,turn.locked ? "true" : "false",r.warmC,Pa,r.sea>0 ? "water" : "none",rain,tint(ground.soilR).c_str(),tint(ground.rockR).c_str(),tint(ground.sandR).c_str(),r.starK);
        std::printf("\"make\":{\"env\":[%ld,%ld,%ld,%ld,1000,%d,%ld,%.0f,400,%d,%ld,%ld,%ld,0],\"is\":[1,1,1,%d,0],\"ageGyr\":4.57,\"oceans\":%.3f,\"cloud\":-1}}\n",std::lround(r.g*1000),Pa,std::lround(r.oxygen*1000),std::lround(r.warmC),red,std::lround(r.sea*1000),rain,int(turn.locked),std::lround(turn.tiltDeg*10),std::lround(turn.dayHours),std::lround(au*1000),r.sea>0,r.sea/.71); return 0; }
    std::fputs("no such people\n",stderr); return 1;
}
