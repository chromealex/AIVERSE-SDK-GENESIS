// What a people keeps in the house, what it has buildings for, and what is done under the sky (src/Purpose.h, src/Commons.h):
//   purpose_told YEAR PEOPLE HOUSEHOLD BUILD [prefix] < numbers.json      BUILD: hours that a square metre of their houses took; HOME=m2 of floor a head; prefix: writes the form of every building with a roof; TRIES=n
#include "Means.h"
#include "Purpose.h"
#include "ShelterSite.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>

int main(int argc, char** argv) {
    using namespace aiverse::genesis; if (argc<5) { std::fprintf(stderr,"purpose_told YEAR PEOPLE HOUSEHOLD BUILD [prefix]\n"); return 2; }
    const std::string numbers{std::istreambuf_iterator<char>(std::cin),{}}; const ::genesis::planet::Json j(numbers); const auto at=::genesis::world::shelterSite(j); if (!at.present) return 1; const double year=std::atof(argv[1]);
    const means::People people(::genesis::world::shelterHome(at),at.seed,at.folk,year); const auto m=people.at(year); purpose::Town t; t.place=at.place; t.body=at.body; t.time=m.time; t.can=people.life.at(year); t.then=people.years.at(year); t.people=std::atof(argv[2]); t.household=std::atof(argv[3]); t.gathered=m.gathered;
    const char* home=std::getenv("HOME_M2"); t.homeM2=t.household*(home ? std::atof(home) : 3*t.body.lie()); t.floorHours=std::atof(argv[4])/std::max(1.,t.time.patience)+3*t.time.hand;
    cells::Site s; s.place=at.place; s.body=at.body; s.time=m.time; s.light=at.work.ground.flux; s.eyes=at.folk.bigEyes*(at.folk.day ? 1 : 3); s.people=std::max(1,int(t.household)); s.have=cells::stuffs(m.hands,s.body.heightM/4.5,s.time.fuelHours,s.soil,s.place.rainMm); hollows::Who who; who.wideM=s.body.wideM; who.longM=s.body.wideM*.7; who.highM=s.body.heightM; const auto hs=hollows::site(s,who,hollows::lives(who,s,at.seed)); commons::Town c; c.heads=t.people; c.farM=1.5*workplace::farM(t.people,t.landM2); c.roofM=2*s.body.heightM; const auto site=commons::site(hs,c); t.lost=std::min(.85,hs.windLoss+hs.wetLoss);
    const auto p=purpose::plan(t); const auto& q=p.parted; std::printf("{\"year\":%.0f,\"people\":%.0f,\"household\":%.0f,\"each\":%.0f,\"atHome\":%.0f,\"home\":\"%s\",\"undone\":\"%s\"}\n",year,t.people,t.household,q.each,q.atHome,purpose::told(p.needs,q.home,true).c_str(),purpose::told(p.needs,q.undone,true).c_str());
    // How much of it hangs on what is not counted: every guess halved and doubled, and who then still shares a roof.
    if (std::getenv("SURE")) { static constexpr std::array<double purpose::Guess::*,10> all{&purpose::Guess::eaten,&purpose::Guess::blaze,&purpose::Guess::asks,&purpose::Guess::tell,&purpose::Guess::sit,&purpose::Guess::robbed,&purpose::Guess::stout,&purpose::Guess::foul,&purpose::Guess::loud,&purpose::Guess::herd}; static constexpr const char* names[]{"eaten","blaze","asks","tell","sit","robbed","stout","foul","loud","herd"};
        for (std::size_t i=0;i<all.size();++i) for (double f:{.5,2.}) { auto u=t; u.guess.*all[i]*=f; const auto r=purpose::plan(u); std::printf("{\"guess\":\"%s\",\"times\":%.1f,\"each\":%.0f,\"home\":\"%s\",\"buildings\":[",names[i],f,r.parted.each,purpose::told(r.needs,r.parted.home,true).c_str()); bool first=true; for (const auto& b:r.parted.all) { std::printf("%s\"%s%s x%d\"",first ? "" : ",",b.roof ? "" : "(sky) ",purpose::told(r.needs,b.what,true).c_str(),b.count); first=false; } std::puts("]}"); } return 0; }
    int k=0; const char* tries=std::getenv("TRIES"); for (const auto& b:q.all) { std::printf("{\"for\":\"%s\",\"share\":%.0f,\"count\":%d,\"roof\":%d,\"m2\":%.1f,\"fireW\":%.0f,\"saves\":%.0f",purpose::told(p.needs,b.what,true).c_str(),b.share,b.count,int(b.roof),b.floorM2,b.fireW,b.saves);
        if (argc>5 && b.roof) { const auto f=commons::live(site,purpose::ask(t,p.needs,b),at.seed,tries ? std::atoi(tries) : 60000); std::printf(",\"any\":%d,\"net\":%.0f,\"build\":%.0f,\"areaM2\":%.1f,\"underM2\":%.1f,\"highM\":%.1f,\"units\":%d,\"heads\":%.0f,\"seats\":%.0f,\"m3\":%.0f",int(f.any),f.sum.net,f.sum.build,f.sum.areaM2,f.sum.underM2,f.sum.highM,f.form.n,f.ask.heads,f.sum.seats,f.ask.cubic); if (f.any) { const auto mass=commons::mass(commons::Solid(site,f.form),std::uint32_t(at.seed)); std::vector<std::uint8_t> bytes; mass.write(bytes); const std::string name=std::string(argv[5])+std::to_string(k)+".mass"; std::ofstream(name,std::ios::binary).write(reinterpret_cast<const char*>(bytes.data()),std::streamsize(bytes.size())); std::printf(",\"file\":\"%s\"",name.c_str()); } }
        std::puts("}"); ++k; } }
