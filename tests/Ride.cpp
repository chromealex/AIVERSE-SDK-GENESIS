// What a people rides in its towns, src/Ride.h and src/RideOf.h: nothing is told to fly, so where the air is thin nobody does; whoever knows no engine walks; nothing goes on less force than
// its weight and drag ask. Run with a word to see all of it.
#include "../src/RideOf.h"
#include "Peoples.h"

#include <cstdio>
#include <string>
#include <thread>
#include <vector>

namespace ri=aiverse::genesis::ride; namespace go=aiverse::genesis::goods; using ri::Hold; using ri::Way;

int main(int argc, char**) {
    struct Case { std::string name; ri::Place p; ri::Town t; }; std::vector<Case> all; const auto add=[&](const char* n, const ri::Place& p) { all.push_back({n,p,{}}); };
    ri::Place base; base.farKm=60; base.landHours=4; base.tubeHours=14; add("base",base);
    auto p=base; p.airDense=.05; add("thin air",p); p=base; p.tubes=false; add("no tubes",p); p=base; p.storeJ=0; add("no engines",p); p.flyMps=12; add("flyers without engines",p); p=base; p.wet=true; p.airDense=1000; p.sound=1480; p.swimMps=1.5; add("water",p); p=base; p.airDense=5; p.gravity=5; p.tubeHours=40; add("thick air",p);
    p=base; p.hears=0; p.loudest=ri::bearable(p.kg,p.tallM,p.airDense,p.sound,0); add("deaf",p);
    p=base; p.perM2=.006; p.highM=5; p.deckM=5; p.liftMps=.5; p.storeJ=8e6; p.engineW=700; p.react=1.5; p.steers=p.blades=p.wings=p.gas=false; p.mjHours=.0015; p.landHours=2; p.tubeHours=40; p.kgHours=.5; add("Earth 2000",p);
    const std::size_t made=all.size(); for (const auto& q:peoples::all()) { const auto home=aiverse::genesis::phenomena::with(q.home,q.seed); const auto story=aiverse::genesis::choice::live(home,-10000,9000); const double up=aiverse::genesis::choice::upYear(story); const go::Years years(home,story,q.seed); go::Frame f; f.massKg=q.home.ground.bodyKg; f.heightM=1.7*std::cbrt(f.massKg/65); f.gravityG=q.home.ground.gravityG; ri::Place shape; shape.perM2=.015; shape.highM=12; shape.farKm=40; for (double year:{up-1500,up+100}) add((std::string(q.name)+(year<up ? " before engines" : " later")).c_str(),ri::placeOf(years.at(year),f,shape)); }
    std::vector<std::thread> hands; for (std::size_t h=0;h<4;++h) hands.emplace_back([&,h] { for (std::size_t i=h;i<all.size();i+=4) all[i].t=ri::town(all[i].p,1,1000); }); for (auto& h:hands) h.join();

    int bad=0; const auto need=[&](bool ok, const std::string& who, const char* what) { if (!ok) { ++bad; std::printf("FAILED %s: %s\n",who.c_str(),what); } }; const auto share=[](const ri::Town& t, auto is) { double s=0; for (const auto& b:t.bands) for (std::size_t i=0;i<b.best.size();++i) if (is(b.best[i])) s+=b.share*b.takes[i]; return s; }; const auto flies=[](const ri::Ride& r) { return r.way==Way::Open && r.hold!=Hold::Body; };
    for (const auto& c:all) { const auto& t=c.t; double sum=0; need(t.meanM>0 && t.hours>.2 && t.hours<2,c.name,"hours under way that nobody spends"); need(t.noiseDb<c.p.loudest+4,c.name,"louder than they bear");
        for (const auto& b:t.bands) { sum+=b.share; double took=0; double last=0; need(!b.best.empty(),c.name,"a way nobody can go"); for (std::size_t i=0;i<b.best.size();++i) { const auto& r=b.best[i]; took+=b.takes[i]; need(r.can && r.hours>=last && std::isfinite(r.kg+r.watts+r.hours),c.name,"numbers or their order"); last=r.hours; if (r.hold==Hold::Body) continue;
                need(r.mps<c.p.sound && r.kg>c.p.kg*r.seats,c.name,"lighter than who sits in it"); need(r.abreast*.3*c.p.tallM<r.wideM+.3,c.name,"seats wider than the hull");
                if (r.blades>0) { const double W=r.kg*c.p.gravity, A=ri::kPi/4*r.bladeM*r.bladeM*r.blades*(r.ring ? 2 : 1); need(r.hoverW>=std::pow(W,1.5)/std::sqrt(2*c.p.airDense*A)*.98,c.name,"hangs on less than the air asks"); need(r.tipMps<c.p.sound*.76,c.name,"blades quicker than sound"); need(r.blades%r.across==0 && r.blades/r.across>=2,c.name,"tips over its nose"); }
                if (r.spanM>0) need(2*r.kg*c.p.gravity/(c.p.airDense*r.mps*r.mps*r.spanM*r.chordM)<.96,c.name,"a wing that cannot bear it"); need(r.way!=Way::Open || c.p.wet || (std::max(r.longM,r.spanM)<=c.p.gapM*.4+1e-9),c.name,"too large to come down between the walls"); }
            need(std::fabs(took-1)<1e-9,c.name,"shares of a way"); } need(std::fabs(sum-1)<1e-6,c.name,"shares of all ways");
        if (argc>1) std::printf("%-26s %6.1f km %.2f h, on foot or wing %.2f, wheels %.2f, tubes %.2f, air or water %.2f, %.0f dB\n",c.name.c_str(),t.meanM/1000,t.hours,share(t,[](const ri::Ride& r) { return r.hold==Hold::Body; }),share(t,[](const ri::Ride& r) { return r.hold==Hold::Wheel && r.way==Way::Ground; }),share(t,[](const ri::Ride& r) { return r.way==Way::Tube; }),share(t,flies),t.noiseDb); }
    const auto of=[&](const char* n) -> const ri::Town& { for (const auto& c:all) if (c.name==n) return c.t; std::abort(); }; const auto rides=[](const ri::Ride& r) { return r.hold!=Hold::Body; };
    need(share(of("thin air"),flies)==0,"thin air","something flies where there is no air to speak of"); need(share(of("no tubes"),[](const ri::Ride& r) { return r.way==Way::Tube; })==0,"no tubes","a tube nobody can dig"); need(share(of("no engines"),rides)==0 && of("no engines").meanM<3000,"no engines","rides without force"); need(share(of("flyers without engines"),[](const ri::Ride& r) { return r.way==Way::Open; })>.9 && of("flyers without engines").meanM>of("no engines").meanM*3,"flyers","those who fly by themselves walk");
    need(share(of("water"),[](const ri::Ride& r) { return r.blades>0 || r.hold==Hold::Wheel; })==0,"water","blades or wheels under water"); need(share(of("thick air"),flies)>share(of("base"),flies),"thick air","flying does not pay better where the air is thick, weight small and rock dear"); need(share(of("Earth 2000"),flies)==0 && share(of("Earth 2000"),[](const ri::Ride& r) { return r.hold==Hold::Wheel; })>.6 && of("Earth 2000").hours>.6 && of("Earth 2000").hours<1.4,"Earth 2000","not the Earth as it was");
    for (std::size_t i=made;i<all.size();++i) if (all[i].name.find("before")!=std::string::npos) need(share(all[i].t,flies)==0,all[i].name,"flies before it can know how"); else need(share(all[i].t,rides)>.5,all[i].name,"walks though it has engines");
    need(share(of("deaf"),flies)>share(of("base"),flies)*3 && of("deaf").noiseDb>of("base").noiseDb+10,"deaf","those who hear nothing keep quiet");
    for (const auto& c:all) { const auto g=ri::going(c.t); need(g.mps>.9*std::min(1.,c.p.walkMps) && g.mps<c.p.sound && g.lostS>=0 && g.lostS<1800 && g.apart>=0 && g.apart<=1,c.name,"door to door in no time or never"); if (argc>1) std::printf("%-26s %5.1f m/s and %4.0f s, apart %.2f, %.1f m2 of street each\n",c.name.c_str(),g.mps,g.lostS,g.apart,g.laneM2); }
    { const auto a=ri::town(base,5,200), b=ri::town(base,5,200); need(a.meanM==b.meanM && a.noiseDb==b.noiseDb && a.bands[5].best[0].kg==b.bands[5].best[0].kg,"base","the same seed, another town"); }
    if (argc<2) std::puts(bad ? "ride: FAILED" : "ride: ok"); return bad ? 1 : 0;
}
