// The house a people raises out of long poles and flat sheets (src/Frames.h, docs/frames.md): the numbers of a planet come in, the house goes out. Some ten seconds.
//   frames_told YEAR SEED TRIALS out.mass < numbers.json      the year of their own story (src/Choice.h, src/Means.h)
//        out.mass: what was dug (src/Mass.h) and after it what was raised (src/Raised.h); a line of JSON with the sheets and the reckoning goes to stdout
#include "Frames.h"
#include "Means.h"
#include "Pieces.h"
#include "ShelterSite.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>

int main(int argc, char** argv) {
    using namespace aiverse::genesis; if (argc<4) { std::fprintf(stderr,"frames_told YEAR SEED TRIALS [out.mass]\n"); return 2; }
    const std::string numbers{std::istreambuf_iterator<char>(std::cin),{}}; const ::genesis::planet::Json j(numbers); const auto at=::genesis::world::shelterSite(j); if (!at.present) { std::cout<<"\n"; return 0; }
    cells::Site s; s.place=at.place; s.body=at.body; s.light=at.work.ground.flux; s.eyes=at.folk.bigEyes*(at.folk.day ? 1 : 3); s.people=std::min(at.folk.band,30); const double year=std::atof(argv[1]); const means::People people(::genesis::world::shelterHome(at),at.seed,at.folk,year); const auto m=people.at(year); s.time=m.time;
    s.have=cells::stuffs(m.hands,s.body.heightM/4.5,s.time.fuelHours,s.soil,s.place.rainMm); pieces::lay(s,m.hands,s.body.heightM/4.5); const auto seed=std::uint64_t(std::atoi(argv[2])); frames::Life life(s,m.hands,seed,std::atoi(argv[3])); while (!life.step(1000)) {} const auto& k=life.kept(); const auto& y=life.yard(); const auto& v=k.verdict; const auto r=frames::raised(y,k);
    if (argc>4) { std::vector<std::uint8_t> o; frames::dug(k,std::uint32_t(seed)).write(o); r.write(o); std::ofstream(argv[4],std::ios::binary).write(reinterpret_cast<const char*>(o.data()),std::streamsize(o.size())); }
    std::printf("{\"seed\":%d,\"year\":%.0f,\"tall\":%.3f,\"net\":%.0f,\"build\":%.0f,\"kg\":%.0f,\"sleepers\":%.1f,\"night\":%.1f,\"noon\":%.1f,\"lux\":%.0f,\"litres\":%.0f,\"tank\":%.1f,\"poles\":%zu,\"leaves\":%zu,\"sunk\":%.2f,\"sheets\":[",int(seed),year,s.body.heightM,v.net,v.build,k.told.kg,v.sleepers,v.nightC,v.noonC,v.lux,k.told.rain.litres,k.told.rain.tank,r.poles.size(),r.leaves.size(),k.shape.sunk*k.block.c);
    for (std::size_t i=0;i<k.shape.sheets.size();++i) { const auto& q=k.shape.sheets[i]; std::printf("%s{\"az\":%d,\"tilt\":%.0f,\"far\":%.2f,\"cup\":%d,\"kind\":\"%s\",\"thick\":%.3f}",i ? "," : "",q.az,q.tilt,q.far,int(q.cup),q.skin ? fabric::kNames[std::size_t(y.skins[std::size_t(q.skin-1)].kind)] : "",k.told.thick[i]); } std::printf("]}\n");
}
