// Where the house of a people lies through the years, on open ground, in a wall, under water, in ice or by a spring (src/Deep.h, docs/deep.md):
//   deep_told SEED out-prefix PEOPLE YEAR[:gills]... < numbers.json
// :gills: the same planet for a people that breathes its water. A line of numbers for every section of the land goes to stdout, the best house of all as out-prefixYEAR.mass (src/Mass.h).
#include "Deep.h"
#include "Means.h"
#include "ShelterSite.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <iterator>

int main(int argc, char** argv) {
    using namespace aiverse::genesis; if (argc<5) { std::fprintf(stderr,"deep_told SEED out-prefix PEOPLE YEAR[:gills]...\n"); return 2; }
    const std::string numbers{std::istreambuf_iterator<char>(std::cin),{}}; const ::genesis::planet::Json j(numbers); const auto at=::genesis::world::shelterSite(j); if (!at.present) { std::puts("{\"people\":0}"); return 1; }
    double last=-1e9; for (int a=4;a<argc;++a) last=std::max(last,std::atof(argv[a])); const auto home=::genesis::world::shelterHome(at); const means::People people(home,at.seed,at.folk,last); const std::uint64_t seed=std::uint64_t(std::atoll(argv[1]));
    for (int a=4;a<argc;++a) {
        const double year=std::atof(argv[a]); const bool gills=std::strstr(argv[a],":gills")!=nullptr; const auto m=people.at(year); cells::Site c; c.place=at.place; c.body=at.body; c.time=m.time; c.light=at.work.ground.flux; c.eyes=at.folk.bigEyes*(at.folk.day ? 1 : 3); c.people=std::max(1,std::atoi(argv[3])); auto hands=m.hands; if (gills) { hands.fire=false; hands.hotK=0; hands.heat=0; c.body.fire=false; c.time.fuelHours=shelter::kNone; }
        c.have=cells::stuffs(hands,c.body.heightM/4.5,c.time.fuelHours,c.soil,c.place.rainMm); deep::Who who; who.gills=gills; who.homeC=std::max(2.,at.place.warmC); const auto lands=deep::lands(at.work.ground,c,who); double most=0; std::vector<std::uint8_t> bytes;
        for (std::size_t i=0;i<lands.size();++i) { const auto s=deep::site(c,lands[i],who); const auto k=deep::live(s,seed+i,4000,5); const auto& v=k.sum; if (k.plan.all.empty() || v.net<=0) { std::printf("{\"year\":%.0f,\"land\":\"%s\",\"net\":0}\n",year,lands[i].name.c_str()); continue; }
            const auto name=[&](int w) { return fabric::kNames[int(s.from.have[std::size_t(s.walls[std::size_t(w)%s.walls.size()])].kind)]; };
            std::printf("{\"year\":%.0f,\"land\":\"%s\",\"net\":%.0f,\"build\":%.0f,\"hollows\":%zu,\"floorM2\":%.0f,\"insideC\":%.1f,\"outsideC\":%.1f,\"downM\":%.1f,\"bar\":%.2f,\"lux\":%.0f,\"wall\":\"%s\",\"thickM\":%.2f,\"lies\":\"%s\"}\n",year,lands[i].name.c_str(),v.net,v.build,k.plan.all.size(),v.floorM2,v.insideC,v.outsideC,v.downM,v.bar,v.lux,name(k.plan.wall),v.thick,deep::told(v).c_str()); std::fflush(stdout);
            if (v.net>most) { most=v.net; bytes.clear(); deep::mass(s,k.plan,std::uint32_t(seed)).write(bytes); } }
        if (!bytes.empty() && std::strcmp(argv[2],"-")) { char f[32]; std::snprintf(f,sizeof f,"%.0f.mass",year); std::ofstream(std::string(argv[2])+f,std::ios::binary).write(reinterpret_cast<const char*>(bytes.data()),std::streamsize(bytes.size())); }
    }
    return 0;
}
