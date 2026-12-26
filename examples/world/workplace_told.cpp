// Which machines one people shares in a year, and what stands where they work (src/Workplace.h, src/Commons.h):
//   workplace_told YEAR PEOPLE HOUSEHOLD BUILD out.mass < numbers.json      PEOPLE: of the village; HOUSEHOLD: who live together; BUILD: hours that a square metre of their houses took; TRIES=n
#include "Means.h"
#include "ShelterSite.h"
#include "Workplace.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>

int main(int argc, char** argv) {
    using namespace aiverse::genesis; if (argc<6) { std::fprintf(stderr,"workplace_told YEAR PEOPLE HOUSEHOLD BUILD out.mass\n"); return 2; }
    const std::string numbers{std::istreambuf_iterator<char>(std::cin),{}}; const ::genesis::planet::Json j(numbers); const auto at=::genesis::world::shelterSite(j); if (!at.present) return 1; const double year=std::atof(argv[1]), heads=std::atof(argv[2]);
    const means::People people(::genesis::world::shelterHome(at),at.seed,at.folk,year); const auto m=people.at(year); cells::Site s; s.place=at.place; s.body=at.body; s.time=m.time; s.light=at.work.ground.flux; s.eyes=at.folk.bigEyes*(at.folk.day ? 1 : 3); s.people=std::max(1,std::atoi(argv[3])); s.have=cells::stuffs(m.hands,s.body.heightM/4.5,s.time.fuelHours,s.soil,s.place.rainMm);
    workplace::Village v; v.people=heads; v.household=std::atof(argv[3]); v.floorHours=std::atof(argv[4])/std::max(1.,s.time.patience)+3*s.time.hand; const auto w=workplace::place(people.life.at(year),people.years.at(year),s.body,s.time,v);
    for (const auto& b:w.all) std::printf("{\"need\":\"%s\",\"by\":\"%s\",\"kg\":%.0f,\"watts\":%.0f,\"units\":%.2f,\"hours\":%.3f,\"saves\":%.1f,\"m2\":%.1f,\"costs\":%.0f,\"shared\":%.0f,\"home\":%d}\n",devise::kWant[std::size_t(b.need)].name.en,devise::told(b.by,false).c_str(),b.by.kg,b.by.watts,b.units,b.hours,b.saves,b.floorM2,b.costs,b.shared,int(b.home));
    if (!w.any()) { std::puts("{\"shared\":0}"); return 0; }
    hollows::Who who; who.wideM=s.body.wideM; who.longM=s.body.wideM*.7; who.highM=s.body.heightM; const auto hs=hollows::site(s,who,hollows::lives(who,s,at.seed)); commons::Town t; t.heads=heads; t.farM=1.5*workplace::farM(heads,v.landM2); t.roofM=2*s.body.heightM; const auto site=commons::site(hs,t); const auto ask=workplace::ask(w,site); const char* tries=std::getenv("TRIES"); const auto k=commons::live(site,ask,at.seed,tries ? std::atoi(tries) : 60000);
    std::printf("{\"shared\":%.0f,\"workers\":%.0f,\"m2\":%.1f,\"hours\":%.0f,\"saves\":%.0f,\"way\":%.0f,\"fireW\":%.0f,\"any\":%d,\"net\":%.0f,\"build\":%.0f,\"areaM2\":%.1f,\"highM\":%.1f,\"houses\":%d,\"stuff\":%d}\n",w.people,w.workers,w.floorM2,w.hours,w.saves,w.wayHours,w.firedW,int(k.any),k.sum.net,k.sum.build,k.sum.areaM2,k.sum.highM,k.form.n,int(k.form.stuff));
    if (k.any) { const auto mass=commons::mass(commons::Solid(site,k.form),std::uint32_t(at.seed)); std::vector<std::uint8_t> bytes; mass.write(bytes); std::ofstream(argv[5],std::ios::binary).write(reinterpret_cast<const char*>(bytes.data()),std::streamsize(bytes.size())); }
}
