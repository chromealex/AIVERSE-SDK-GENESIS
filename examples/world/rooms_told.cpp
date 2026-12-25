// The house of one people through the years, with all that is done in it (src/Rooms.h, docs/rooms.md):
//   rooms_told SEED TRIES out-prefix PEOPLE YEAR[:LAND]... < numbers.json
// LAND: hours a year a square metre of ground costs the neighbours (tall::land); 0: there is enough. Of TRIES searches, side by side, the best is taken.
// A line of numbers a year goes to stdout, out-prefixYEAR.mass (src/Mass.h) beside it; with a price of land out-prefixYEAR-landLAND.mass.
#include "Means.h"
#include "Pieces.h"
#include "Rooms.h"
#include "ShelterSite.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
#include <thread>

int main(int argc, char** argv) {
    using namespace aiverse::genesis;
    if (argc<6) { std::fprintf(stderr,"rooms_told SEED TRIES out-prefix PEOPLE YEAR[:LAND]...\n"); return 2; }
    const std::string numbers{std::istreambuf_iterator<char>(std::cin),{}}; const ::genesis::planet::Json j(numbers); const auto at=::genesis::world::shelterSite(j); if (!at.present) return 1;
    double last=-1e9; for (int a=5;a<argc;++a) last=std::max(last,std::atof(argv[a]));
    const auto home=::genesis::world::shelterHome(at); const means::People people(home,at.seed,at.folk,last); bool all=true;
    for (int a=5;a<argc;++a) {
        double year=0, land=0; std::sscanf(argv[a],"%lf:%lf",&year,&land); const auto m=people.at(year);
        cells::Site c; c.place=at.place; c.body=at.body; c.time=m.time; c.light=at.work.ground.flux; c.eyes=at.folk.bigEyes*(at.folk.day ? 1 : 3); c.people=std::min(at.folk.band,30); c.landHours=land;
        c.have=cells::stuffs(m.hands,c.body.heightM/4.5,c.time.fuelHours,c.soil,c.place.rainMm); pieces::lay(c,m.hands,c.body.heightM/4.5);
        auto s=rooms::site(c,std::atoi(argv[4]),&m.hands); if (land>0) s.gapM=s.aroundM=6;      // where land is dear the neighbours stand close
        std::vector<rooms::Kept> found(std::size_t(std::max(1,std::atoi(argv[2])))); std::vector<std::thread> hands;
        for (std::size_t i=0;i<found.size();++i) hands.emplace_back([&,i] { found[i]=rooms::live(s,std::uint64_t(std::atoll(argv[1]))+i); }); for (auto& h:hands) h.join();
        const rooms::Kept* best=&found[0]; for (const auto& f:found) if (f.sum.net>best->sum.net) best=&f;
        const auto& v=best->sum; if (v.net<=0) { std::printf("{\"year\":%.0f,\"land\":%g,\"net\":0}\n",year,land); all=false; continue; }
        char name[64]; if (land>0) std::snprintf(name,sizeof name,"%.0f-land%g",year,land); else std::snprintf(name,sizeof name,"%.0f",year);
        std::vector<std::uint8_t> bytes; rooms::mass(s,best->plan,1).write(bytes); std::ofstream(std::string(argv[3])+name+".mass",std::ios::binary).write(reinterpret_cast<const char*>(bytes.data()),std::streamsize(bytes.size()));
        const auto kind=[&](int i) { return fabric::kNames[int(s.from.have[std::size_t(i)].kind)]; };
        std::printf("{\"year\":%.0f,\"land\":%g,\"net\":%.0f,\"build\":%.0f,\"rooms\":%d,\"floors\":%d,\"courts\":%d,\"floorM2\":%.0f,\"footM2\":%.0f,\"load\":%.2f,\"walls\":\"%s\",\"roof\":\"%s\"}\n",year,land,v.net,v.build,v.rooms,v.floors,v.courts,v.floorM2,v.footM2,rooms::stands(s,best->plan),
            kind(s.skins[std::size_t(best->plan.pick.outer)].stuff),kind(s.roofs[std::size_t(best->plan.pick.top)][1].skin)); std::fflush(stdout);
    }
    return all ? 0 : 1;
}
