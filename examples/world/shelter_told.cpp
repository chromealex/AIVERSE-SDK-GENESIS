// What a people came to live in and why (src/Shelter.h, docs/shelter.md), for a page: the numbers of a planet come in, one line of JSON goes out.
//   shelter_told STEP:WATTS:PEOPLE ... < numbers.json      --plain first: looks count nothing. STEP 0..9 as nation::Era; WATTS for one head, PEOPLE of the largest town, both from nations.json
// Every step begins with the house of the one before. An empty line: nobody lives there.
#include "ShelterSite.h"
#include <iostream>
#include <iterator>

namespace {
using namespace aiverse::genesis; namespace sh=shelter;
std::string text(const std::string& s) { return "\""+s+"\""; }
std::string num(double v, int digits=2) { char b[40]; std::snprintf(b,sizeof b,"%.*f",digits,v); return b; }
std::string both(const std::string& ru, const std::string& en) { return "["+text(ru)+","+text(en)+"]"; }
std::string both(nation::Said s) { return both(s.ru,s.en); }
std::string parts(const ::genesis::world::building::Building& b) {
    std::string o="["; for (const auto& p:b.parts) { o+=std::string(o.size()>1 ? "," : "")+"{\"kind\":"+std::to_string(int(p.kind))+",\"of\":"+std::to_string(p.of)+",\"at\":["+num(p.x)+","+num(p.y)+","+num(p.z)+"],\"to\":["+num(p.x1)+","+num(p.y1)+","+num(p.z1)+"],\"half\":["+num(p.long_)+","+num(p.wide)+"],\"square\":"+num(p.square,0)+",\"thick\":"+num(p.thick)+",\"hole\":["+num(p.angle,3)+","+num(p.up)+","+num(p.radius)+","+std::to_string(int(p.use))+"],\"fabric\":"+std::to_string(p.fabric)+",\"profile\":["; bool first=true; for (const auto& k:p.profile) { o+=std::string(first ? "" : ",")+"["+num(k[0],3)+","+num(k[1],3)+"]"; first=false; } o+="]}"; } return o+"]"; }
std::string house(const sh::View& v, const sh::Sum& s, bool smoke) {
    const auto w=sh::describe(v); std::string o="{\"said\":"+both(w.ru,w.en)+",\"storeys\":"+std::to_string(v.storeys)+",\"highM\":"+num(v.highM)+",\"wideM\":"+num(v.wideM)+",\"deepM\":"+num(v.deepM)+",\"belowM\":"+num(v.belowM)+",\"heads\":"+num(v.heads,1)+",\"perHead\":"+num(v.perHead,1)+",\"gapM\":"+num(v.gapM,1)+",\"winterC\":"+num(v.winterC,0)+",\"summerC\":"+num(v.summerC,0)+",\"hours\":"+num(v.hours,0)+",\"lasts\":"+num(v.lasts,0)+",\"use\":"+num(s.use,0)+",\"easeHours\":"+num(s.ease,0)+",\"charmHours\":"+num(s.charm,0)+",\"cost\":"+num(s.cost,0)+",\"gain\":["; for (int i=0;i<sh::kGains;++i) o+=std::string(i ? "," : "")+"["+text(sh::kGainSaid[std::size_t(i)].ru)+","+text(sh::kGainSaid[std::size_t(i)].en)+","+num(v.gain[std::size_t(i)],0)+"]"; return o+"],\"parts\":"+parts(sh::building(v,1,smoke))+"}"; }
}

int main(int argc, char** argv) {
    const std::string numbers{std::istreambuf_iterator<char>(std::cin),{}}; const ::genesis::planet::Json j(numbers); const auto site=::genesis::world::shelterSite(j); if (!site.present) { std::cout<<"\n"; return 0; }
    const auto &folk=site.folk; const auto &work=site.work; const auto &place=site.place; const auto &body=site.body; const auto& g=work.ground; const auto fit=sh::fitted(folk,place,g.flux); sh::Asked ask; ask.ease=fit.judge(); sh::Parts at;
    taste::World seen; seen.starK=site.starK; seen.haze=j.number("air.hazeMicroPerM",120)*1e-6; seen.rainMm=g.rainMm; seen.cloud=g.cloud; const auto likes=taste::folk(folk,taste::kinOf(folk,g.rainMm),seen); const sh::Looks looks{likes.innate}; const bool plain=argc>1 && std::string(argv[1])=="--plain"; if (!plain) ask.charm=looks.judge();
    std::string o="{\"charm\":"+num(plain ? 0 : likes.weight,3)+",\"heightM\":"+num(folk.heightM)+",\"massKg\":"+num(folk.massKg,0)+",\"place\":{\"gravity\":"+num(place.gravity)+",\"warmC\":"+num(place.warmC,1)+",\"seasonC\":"+num(place.seasonC,1)+",\"dayC\":"+num(place.dayC,1)+",\"rainMm\":"+num(place.rainMm,0)+",\"stormMps\":"+num(place.stormMps,0)+",\"oxygen\":"+num(place.oxygen)+"},\"steps\":["; bool first=true;
    for (int i=plain ? 2 : 1;i<argc;++i) {
        int era=0, people=40; double watts=100; if (std::sscanf(argv[i],"%d:%lf:%d",&era,&watts,&people)!=3 || era<0 || era>=nation::kEras || people<1) { std::fprintf(stderr,"STEP:WATTS:PEOPLE, not %s\n",argv[i]); return 2; }
        auto time=sh::time(work,body,nation::Era(era),watts,people); if (!plain) time.charm=likes.weight; const auto f=sh::seek(place,body,time,at,ask); at=f.parts; const bool smoke=folk.fire && era<int(nation::Era::Driven);
        o+=std::string(first ? "" : ",")+"{\"era\":"+std::to_string(era)+",\"people\":"+std::to_string(people)+",\"tried\":"+std::to_string(f.tried)+",\"nothing\":"+num(f.nothing,0)+",\"net\":"+num(f.sum.net,0)+",\"house\":"+house(f.view,f.sum,smoke)+",\"way\":["; first=false;
        for (std::size_t k=0;k<f.steps.size();++k) { const auto& s=f.steps[k]; const auto w=sh::describe(sh::measure(place,body,time,s.parts,ask)); o+=std::string(k ? "," : "")+"{\"won\":"+num(s.won,0)+",\"by\":"+both(sh::because(s.by))+",\"said\":"+both(w.ru,w.en)+"}"; } o+="],\"rivals\":["; bool one=true;
        const auto left=[&](const sh::Found& of, const sh::Asked& asked) { one=true; for (const auto& r:sh::rivals(place,body,time,of,asked)) { const auto w=sh::describe(sh::measure(place,body,time,r.parts,asked)); o+=std::string(one ? "" : ",")+"{\"part\":"+both(sh::kGenes[r.gene].name)+(r.no==weigh::No::None ? ",\"loses\":"+num(r.loses,0)+",\"by\":"+both(sh::because(r.by))+",\"said\":"+both(w.ru,w.en) : ",\"no\":"+both(weigh::kNoSaid[std::size_t(r.no)]))+"}"; one=false; } o+="]"; };
        left(f,ask);
        if (people>300) { const auto t=sh::town(place,body,time,at,ask); o+=",\"town\":{\"radiusM\":"+num(t.radiusM,0)+",\"streets\":"+(t.streets ? "true" : "false")+",\"streetM\":"+num(t.streetM,1)+",\"mainM\":"+num(t.mainM,1)+",\"rings\":["; for (std::size_t k=0;k<t.rings.size();++k) { const auto& q=t.rings[k]; o+=std::string(k ? "," : "")+"{\"toM\":"+num(q.toM,0)+",\"storeys\":"+std::to_string(q.view.storeys)+",\"highM\":"+num(q.view.highM,1)+",\"gapM\":"+num(q.view.gapM,1)+",\"perKm2\":"+num(q.perKm2,0)+",\"landHours\":"+num(q.landHours,1)+"}"; } o+="],\"middle\":"+house(t.rings.front().view,t.rings.front().sum,false)+",\"rivals\":["; sh::Found m; m.view=t.rings.front().view; m.parts=m.view.parts; auto dear=ask; dear.landHours=t.rings.front().landHours; m.view=sh::measure(place,body,time,m.parts,dear); m.sum=sh::sum(m.view,time); left(m,dear); o+="}"; }
        o+="}"; }
    std::cout<<o<<"]}\n";
}
