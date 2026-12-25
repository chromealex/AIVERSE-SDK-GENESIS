// One place of one people through the years (src/Line.h): line_told SEED TRIALS out-prefix YEAR... < numbers.json. A line of numbers a step goes to stdout, out-prefixYEAR.mass and .cells beside it.
#include "Line.h"
#include "Means.h"
#include "Pieces.h"
#include "ShelterSite.h"
#include "True.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>

int main(int argc, char** argv) {
    using namespace aiverse::genesis; if (argc<5) { std::fprintf(stderr,"line_told SEED TRIALS out-prefix YEAR...\n"); return 2; }
    const std::string numbers{std::istreambuf_iterator<char>(std::cin),{}}; const ::genesis::planet::Json j(numbers); const auto at=::genesis::world::shelterSite(j); if (!at.present) return 1; const auto home=::genesis::world::shelterHome(at); const means::People people(home,at.seed,at.folk,std::atof(argv[argc-1])); cells::Line line;
    for (int a=4;a<argc;++a) { const double year=std::atof(argv[a]); const auto m=people.at(year); cells::Site s; s.place=at.place; s.body=at.body; s.time=m.time; s.light=at.work.ground.flux; s.eyes=at.folk.bigEyes*(at.folk.day ? 1 : 3); s.people=std::min(at.folk.band,30); s.have=cells::stuffs(m.hands,s.body.heightM/4.5,s.time.fuelHours,s.soil,s.place.rainMm); pieces::lay(s,m.hands,s.body.heightM/4.5);
        const auto& o=line.next(s,std::uint64_t(std::atoi(argv[1]))+std::uint64_t(a)*100,std::atoi(argv[2])); const auto& v=o.house.verdict; std::printf("{\"year\":%.0f,\"kept\":%d,\"handed\":%.0f,\"fresh\":%.0f,\"net\":%.0f,\"build\":%.0f,\"lux\":%.0f,\"sleepers\":%.1f}\n",year,int(o.kept),o.handed,o.fresh,v.net,v.build,v.lux,v.sleepers); std::fflush(stdout);
        s=o.site; const std::string name=std::string(argv[3])+argv[a]; std::vector<std::uint8_t> bytes; cells::mass(s,o.house.block,1).write(bytes); std::ofstream(name+".mass",std::ios::binary).write(reinterpret_cast<const char*>(bytes.data()),std::streamsize(bytes.size()));
        const auto& b=o.house.block; std::ofstream f(name+".cells"); f<<"{\"nx\":"<<b.nx<<",\"ny\":"<<b.ny<<",\"nz\":"<<b.nz<<",\"ground\":"<<b.ground<<",\"c\":"<<b.c<<",\"tall\":"<<s.body.heightM<<",\"lux\":"<<int(v.lux)<<",\"sleepers\":"<<v.sleepers<<",\"build\":"<<int(v.build)<<",\"kinds\":["; for (std::size_t i=0;i<s.have.size();++i) f<<(i ? "," : "")<<"["<<int(s.have[i].kind)<<","<<s.have[i].fill<<","<<int(s.have[i].tight)<<"]"; f<<"],\"s\":["; for (std::size_t i=0;i<b.s.size();++i) f<<(i ? "," : "")<<int(b.s[i]); f<<"]}\n"; }
}
