// What a people puts together out of its stuffs alone (src/Cells.h, docs/cells.md): the numbers of a planet come in, the cells go out. Takes minutes, so it is run ahead.
//   cells_told @YEAR SEED TRIALS out.mass < numbers.json      the year of their own story (src/Choice.h, src/Means.h); or STEP:WATTS:PEOPLE for a step of src/Nation.h
//        out.mass: src/Mass.h, for a scene; a line of JSON with the cells and the reckoning goes to stdout
#include "Cells.h"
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
    using namespace aiverse::genesis; int era=0, people=40; double watts=100; const bool own=argc>1 && argv[1][0]=='@'; if (argc<4 || (!own && std::sscanf(argv[1],"%d:%lf:%d",&era,&watts,&people)!=3) || era<0 || era>=nation::kEras) { std::fprintf(stderr,"cells_told @YEAR|STEP:WATTS:PEOPLE SEED TRIALS [out.mass]\n"); return 2; }
    const std::string numbers{std::istreambuf_iterator<char>(std::cin),{}}; const ::genesis::planet::Json j(numbers); const auto at=::genesis::world::shelterSite(j); if (!at.present) { std::cout<<"\n"; return 0; }
    cells::Site s; s.place=at.place; s.body=at.body; s.time=shelter::time(at.work,at.body,nation::Era(era),watts,people); s.light=at.work.ground.flux; s.eyes=at.folk.bigEyes*(at.folk.day ? 1 : 3); s.people=std::min(at.folk.band,30);
    const auto& g=at.work.ground; const auto knows=[&](const char* k) { const auto* t=at.work.find(k); return t && t->state>nation::State::Spare && int(t->era)<=era; }; cells::Hands h; h.fire=at.folk.fire && g.tame; h.trees=g.trees>.05; h.plants=std::max({g.trees,g.mats,g.grass})>.05; h.ice=g.warmC<-9; h.stone=g.rock>.02;
    h.heat=knows("glass") ? 4 : knows("cast") && h.fire ? 1 : 0; if (knows("iron")) h.heat=std::max(h.heat,5.); h.living=knows("living") ? 3 : 0; h.spin=knows("film") ? 5 : 0; if (own) { const auto home=::genesis::world::shelterHome(at); const double year=std::atof(argv[1]+1); const means::People people(home,at.seed,at.folk,year); const auto m=people.at(year); s.time=m.time; h=m.hands; } s.have=cells::stuffs(h,s.body.heightM/4.5,s.time.fuelHours,s.soil,s.place.rainMm); pieces::lay(s,h,s.body.heightM/4.5);
    if (const char* g=std::getenv("STORE")) { s.sleeps=0; if (std::sscanf(g,"%lf:%lf",&s.store.m3,&s.store.hours)!=2) return 2; }       // STORE=M3:HOURS for goods in place of sleepers
    const auto seed=std::uint64_t(std::atoi(argv[2])); const int trials=std::atoi(argv[3]); const auto made=truing::made(s,cells::opened(s,cells::tidy(s,cells::live(s,cells::ground(s,22),seed,trials,trials/20)),seed)); s=made.site; const auto& k=made.house; const auto& v=k.verdict; const auto& b=k.block;
    if (argc>4) { std::vector<std::uint8_t> o; cells::mass(s,b,std::uint32_t(seed)).write(o); std::ofstream(argv[4],std::ios::binary).write(reinterpret_cast<const char*>(o.data()),std::streamsize(o.size())); }
    std::printf("{\"seed\":%d,\"era\":%d,\"nx\":%d,\"ny\":%d,\"nz\":%d,\"ground\":%d,\"c\":%.4f,\"tall\":%.3f,\"people\":%d,\"net\":%.0f,\"gives\":%.0f,\"cost\":%.0f,\"build\":%.0f,\"dug\":%.1f,\"laid\":%.1f,\"kg\":%.0f,\"sleepers\":%.1f,\"night\":%.1f,\"noon\":%.1f,\"lux\":%.0f,\"head\":%.2f,\"door\":%.2f,\"worst\":%.2f,\"tried\":%d,\"need\":[",int(seed),era,b.nx,b.ny,b.nz,b.ground,b.c,s.body.heightM,s.people,v.net,v.gives,v.cost,v.build,v.dug,v.laid,v.kg,v.sleepers,v.nightC,v.noonC,v.lux,v.headM,v.doorM,v.worst,k.tried);
    for (int i=0;i<cells::kNeeds;++i) std::printf("%s%.0f",i ? "," : "",v.need[std::size_t(i)]); std::printf("],\"kinds\":["); for (std::size_t i=0;i<s.have.size();++i) std::printf("%s[%d,%.3f,%d,%.2f,%d,%d]",i ? "," : "",int(s.have[i].kind),s.have[i].fill,int(s.have[i].tight),s.have[i].gap/b.c,s.have[i].in,int(s.have[i].moves)); std::printf("],\"s\":["); for (int i=0;i<b.size();++i) std::printf("%s%d",i ? "," : "",int(b.s[std::size_t(i)])); std::printf("]}\n");
}
