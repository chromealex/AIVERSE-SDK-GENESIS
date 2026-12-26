// Every means a people carries its loads by (Haul.h), let run without a window: they set out, arrive, load and set out again; nothing jumps, drives through a house or
// another load, or goes on the land when it belongs on the water.
//   c++ -std=c++20 -O2 -Isrc -I. examples/world/haul_check.cpp -o haul_check && ./haul_check
#include "Dwellers.h"
#include "Haul.h"
#include <chrono>
#include <cstdio>
#include <set>
#include <string>

using namespace genesis::world; using nation::Era;
namespace {
int bad=0; void check(bool ok, const std::string& what) { if (!ok && ++bad<=40) std::printf("FAIL %s\n",what.c_str()); }
nation::Land toy() { nation::Land l; l.seed=7; l.sea=0; l.moons=1; l.high=[](nation::V d, double) { return 260*std::sin(d.x*7+1)*std::cos(d.z*9)+30*std::sin(d.y*900)*std::cos(d.x*700); }; l.water=[](nation::V, double) { return 0.; }; l.cover=[](nation::V d, double) { nation::Cover c; c.warm=30-45*d.y*d.y; c.grass=.5+.4*std::sin(d.x*50); c.trees=.4-.3*std::sin(d.x*50); c.rock=.15; return c; }; return l; }
}
int main() {
    const auto land=toy(); kindred::Traits folk; folk.present=folk.fire=folk.settled=true; const auto h=nation::history(land,folk);
    for (const double year:{h.since[1]+400,h.since[2]+500,h.since[3]+150}) for (int kind=0;kind<8;++kind) for (const bool told:{false,true}) {
        // Told by the model: a load that fills a common street, and who draws it; the kind is given, so that every one of them is tried.
        cart::Cart by; if (told) { by.known=true; by.id=1+kind; by.carry=nation::Carry(kind); by.driven=year>h.since[3]; by.on=by.carry==nation::Carry::Wheels && by.driven ? cart::On::Rail : cart::On::Ground; by.loadKg=kind==1 ? 150 : 1000; by.wideM=std::cbrt(by.loadKg/792); by.longM=2.2*by.wideM; by.highM=.9*by.wideM; by.mps=by.driven ? 5 : 1.3; by.wheels=4; by.wheelM=.4; by.beasts=by.driven ? 0 : 2; by.crew=by.driven ? 0 : 1; by.many=year>h.since[3] ? 34 : year>h.since[2] ? 9 : 2.5; }
        nation::Town t; if (!nation::plan(h,land,0,year,t)) { check(false,"no plan"); continue; } auto ways=h.ways; ways.carry=nation::Carry(kind); const auto era=h.era(year); const std::string at=std::string(nation::kEraNames[std::size_t(era)])+" "+nation::kCarryNames[std::size_t(kind)]+(told ? ", told" : "");
        nation::Plot pier; bool made=false; if (kind==6) for (const auto& p:t.plots) made|=p.kind==nation::Kind::Dock; if (kind==6 && !made) { pier.id=9999; pier.kind=nation::Kind::Dock; pier.x=t.radius+20; pier.z=0; pier.heading=1.5708; pier.width=3; pier.depth=14; pier.node=0; t.plots.push_back(pier); }
        const Haul::Ground ground{[&](double x, double z) { if (kind==6 && x>t.radius+22) return -4.; const auto p=nation::over(t.dir,land.radius,x,z); return land.high(p,1); },[&](double x, double) { return kind==6 && x>t.radius+22 ? -.6 : -1e9; }};
        Haul a; a.set(t,era,ways,folk,ground,year,told ? &by : nullptr); auto was=a.all(); double worst=0, twist=0, walls=0, dry=0, close=0, all=0, moving=0, ms=0; std::set<std::uint32_t> gone; constexpr int n=12000;
        for (int i=0;i<n;++i) { const auto t0=std::chrono::steady_clock::now(); a.step(.05,1); ms+=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count();
            for (std::size_t k=0;k<was.size();++k) { const auto& w=a.all()[k]; if (w.trip!=was[k].trip) gone.insert(w.id); if (w.out>.05 && was[k].out>.05) { worst=std::max(worst,(std::hypot(w.x-was[k].x,w.z-was[k].z)-.02)/(.05*w.top)); twist=std::max(twist,std::fabs(std::remainder(w.turn-was[k].turn,6.283185))/.05); } if (i%40==0) { ++all; moving+=w.moving; if (w.kind==nation::Carry::Floats) { if (w.out>.3 && w.x<t.radius+21) ++dry; } else if (w.kind!=nation::Carry::Gliders && w.out>.3) { for (const auto& p:t.plots) if (Dwellers::solid(p.kind) && p.gone>year) { const double dx=w.x-p.x, dz=w.z-p.z, s=std::sin(p.heading), c=std::cos(p.heading); if (std::fabs(c*dx-s*dz)<p.width/2 && std::fabs(s*dx+c*dz)<p.depth/2) { ++walls; break; } } for (std::size_t j=0;j<k;++j) if (std::hypot(a.all()[j].x-w.x,a.all()[j].z-w.z)<(told ? by.longM*.8 : .8*w.size) && a.all()[j].out>.3) { ++close; break; } } } was[k]=w; } }
        // The ground under a town is told finer later: masts and threads go with it.
        if (kind==2) { double lift=0; Haul b; const auto rough=[&](double x, double z) { return ground.height(x,z)+lift; }; b.set(t,era,ways,folk,{rough,ground.water},year,told ? &by : nullptr); check(!b.level(),at+": moves on firm ground"); lift=40; const double foot=b.masts()[0].foot; check(b.level() && std::fabs(b.masts()[0].foot-foot-40)<1e-6 && !b.level(),at+": hangs in the air"); for (const auto& w:b.all()) check(w.way.empty() || std::fabs(w.lift-rough(w.x,w.z))<30,at+": its cabins stay behind"); }
        std::printf("%-26s people %5d: %2zu carriers, %3zu masts, %4zu threads, %2zu mouths; on the way %3.0f%%, set out again %zu, quickest %.2f of its speed, turn %.1f/s, in walls %.1f%%, in another %.1f%%, dry %.1f%%, %.4f ms\n",at.c_str(),t.population,a.all().size(),a.masts().size(),a.spans().size(),a.mouths().size(),100*moving/std::max(all,1.),gone.size(),worst,twist,100*walls/std::max(all,1.),100*close/std::max(all,1.),100*dry/std::max(all,1.),ms/n);
        check(!a.all().empty(),at+": nothing carries"); check(worst<1.6,at+": jumps"); check(gone.size()*10>=a.all().size()*8,at+": they stand"); check(walls<=all*.02,at+": through houses"); check(close<=all*.05,at+": one in another"); check(dry==0,at+": boats on land"); check(twist<3.2,at+": whirls");
    }
    std::printf("%s\n",bad ? "FAILED" : "ok"); return bad!=0;
}
