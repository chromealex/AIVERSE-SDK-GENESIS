// What every way of building finds for one people in one year, weighed by one reckoning (src/Ways.h):
//   ways_told SEED PEOPLE out-prefix YEAR... < numbers.json
// A line a house goes to stdout, the best first; out-prefixYEAR-N.mass beside it.
#include "Deep.h"
#include "Means.h"
#include "Pieces.h"
#include "ShelterSite.h"
#include "WaysKnown.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
#include <thread>

int main(int argc, char** argv) {
    using namespace aiverse::genesis; if (argc<5) { std::fprintf(stderr,"ways_told SEED PEOPLE out-prefix YEAR...\n"); return 2; }
    const std::string numbers{std::istreambuf_iterator<char>(std::cin),{}}; const ::genesis::planet::Json j(numbers); const auto at=::genesis::world::shelterSite(j); if (!at.present) return 1;
    double last=-1e9; for (int a=4;a<argc;++a) last=std::max(last,std::atof(argv[a])); const means::People people(::genesis::world::shelterHome(at),at.seed,at.folk,last);
    for (int a=4;a<argc;++a) {
        const double year=std::atof(argv[a]); const auto m=people.at(year); cells::Site s; s.place=at.place; s.body=at.body; s.time=m.time; s.light=at.work.ground.flux; s.eyes=at.folk.bigEyes*(at.folk.day ? 1 : 3); s.people=std::atoi(argv[2]);
        s.have=cells::stuffs(m.hands,s.body.heightM/4.5,s.time.fuelHours,s.soil,s.place.rainMm); pieces::lay(s,m.hands,s.body.heightM/4.5);
        hollows::Who who; who.wideM=s.body.wideM; who.longM=s.body.wideM*.7; who.highM=s.body.heightM; auto life=hollows::lives(who,s,at.seed); life.heads=s.people;
        const auto seed=std::uint64_t(std::atoll(argv[1])); const int hands=int(std::max(1u,std::thread::hardware_concurrency())); const auto all=ways::weigh(s,ways::gather(s,seed,{ways::lumps(),ways::squares(s.people,m.hands),ways::outlines(who,life),ways::skins(),ways::bred(bred::Nature::of(s,at.work.ground,m.hands)),deep::dug},hands),{},0,0,hands);
        for (std::size_t i=0;i<all.size();++i) { const auto& w=all[i]; const auto& v=w.verdict; std::printf("{\"year\":%.0f,\"n\":%zu,\"way\":\"%s\",\"stands\":%d,\"worth\":%.0f,\"m2\":%.0f,\"chambers\":%d,\"net\":%.0f,\"gives\":%.0f,\"build\":%.0f,\"sleepers\":%.1f,\"nightC\":%.1f,\"lux\":%.0f,\"over\":%.2f,\"worst\":%.2f,\"loose\":%.0f,\"fine\":%.0f,\"hung\":%d,\"door\":%.2f,\"mended\":%d}\n",year,i,w.built.way.c_str(),int(w.stands),w.worth,w.floorM2,w.chambers,v.net,v.gives,v.build,v.sleepers,v.nightC,v.lux,v.over,v.worst,v.loose,w.block.fine,w.hung,v.doorM,w.mended);
            std::vector<std::uint8_t> bytes; w.built.mass.write(bytes); std::ofstream(std::string(argv[3])+argv[a]+"-"+std::to_string(i)+".mass",std::ios::binary).write(reinterpret_cast<const char*>(bytes.data()),std::streamsize(bytes.size())); }
        std::fflush(stdout);
    }
}
