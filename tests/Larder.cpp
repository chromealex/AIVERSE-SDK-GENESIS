// The food of a planet as its own peoples find it, and how they live on it (src/Larder.h, docs/society.md): the Earth, a dry Earth, Nox; and a history with those who live by robbing.
#include "../src/Decline.h"
#include "../src/Larder.h"
#include "../src/Phenomena.h"
#include "Peoples.h"
#include <cstdio>
#include <string_view>
using namespace aiverse::genesis; using society::Eats;

static int bad=0;
static void check(bool ok, const char* what, double a=0, double b=0) { if (!ok) { std::printf("FAIL %s %.4g %.4g\n",what,a,b); ++bad; } }
static double heads(const larder::Homeland& h, society::Who w) { w.eats=h.living.eats; return h.living.found.way.n*society::heads(h.living.found.year,society::body(w,h.spot.ground)); }

int main() {
    bodyplan::Environment earth; earth.temperature_C=15; earth.rain_mm=990; society::Who who;
    {   const auto a=larder::places(earth,365.25), b=larder::places(earth,365.25); check(a.size()>4 && a.size()==b.size(),"places",double(a.size())); double share=0;
        for (std::size_t i=0;i<a.size();++i) { const auto& g=a[i].ground; share+=a[i].share; check(g.handMJ==b[i].ground.handMJ && g.fieldMJ==b[i].ground.fieldMJ,"the same twice"); check(g.handMJ>0 && g.gameMJ>0 && g.leafMJ>g.handMJ && (g.herdMJ>g.gameMJ || std::string_view(a[i].name)=="woods"),"more leaves than seeds, more milk than game but under trees, where tame beasts find little grass",g.leafMJ,g.handMJ); }
        check(share>0 && share<=1,"shares of the planet",share);
        const auto wild=larder::home(a,who); const double n=heads(wild,who); std::printf("Earth, wild food: %.0f together on %s\n",n,wild.spot.name); check(wild.living.found.lives && n>=8 && n<=120 && !wild.living.found.way.one,"camps of people",n);
        for (const auto& s:a) { const auto l=society::living(s.ground,who); if (!l.found.lives) continue; const bool bare=std::string_view(s.name)=="barrens"; if (l.eats==Eats::fields && !bare) check(l.found.way.home,"who sows where it rains stays",s.ground.rainMm); if (bare) check(!l.found.way.home,"in the barrens they walk on, with herds or with seed",s.ground.rainMm); check(!l.found.way.one,"no one mother for all"); }
        auto cold=earth; cold.oxygen_permille=0; check(larder::beasts(cold).grazerKg<=0 || larder::beasts(cold).grazerKg!=larder::beasts(earth).grazerKg,"another air, other beasts"); }
    // How many share a food: more where bodies may be larger, fewer without nights and without trees.
    {   auto e=earth; const auto k=larder::kinds(e,true); check(k.leaf>8 && k.leaf<14 && k.game>4 && k.game<k.leaf && k.hand>100 && k.hand<250,"kinds on the Earth",k.leaf,k.hand); e.gravity_mg=2000; const auto h=larder::kinds(e,true); check(h.leaf<k.leaf && h.game<k.game,"heavy worlds have fewer large ones",h.leaf); e.gravity_mg=1000; e.locked=1; check(larder::kinds(e,true).hand==k.hand/2,"no nights, no second shift"); check(larder::floors(1200)==2 && larder::floors(200)==1,"trees"); }
    // Nox has 951 mm of rain and air to breathe. Those who eat leaves live in families there; one mother for all pays in its small barrens only, and only if the young are born tiny.
    {   bodyplan::Environment nox; nox.gravity_mg=1115; nox.pressure_Pa=130000; nox.oxygen_permille=180; nox.temperature_C=25; nox.light_permille=993; nox.red_permille=772; nox.ocean_permille=500; nox.rain_mm=951; nox.carbon_ppm=2000; nox.locked=1; nox.day_hours=283;
        society::Who w; w.kg=85; w.eats=Eats::leaves; w.lives=71; w.grown=16.7; for (int tiny=0;tiny<2;++tiny) { w.eggKg=(tiny ? 1e-4 : .05)*w.kg; w.care=tiny ? .3 : 1; const auto all=larder::places(nox,11.78,w.kg); const auto h=larder::home(all,w); double one=0, land=0; for (const auto& s:all) { const auto f=society::living(s.ground,w,false).found; land+=s.share; if (f.lives && f.way.one) one+=s.share; }
            std::printf("Nox, %s young: %.0f together, one mother on %.1f %% of the land\n",tiny ? "tiny" : "large",heads(h,w),100*one/land); check(h.living.found.lives && !h.living.found.way.one,"most of Nox lives in families",heads(h,w)); check(tiny ? one<.1*land : one==0,"the house of one mother",one,land); } }
    // Those who rob: called off, nobody does; else the same answer twice.
    {   const auto all=peoples::all(); const auto& p=all[0]; const auto run=[&](bool on) { decline::Tale t; decline::Trial calm; calm.raids=on; choice::live(decline::with(phenomena::with(p.home,p.seed),p.seed,&t,calm,true),-10000,0); return t; };
        const auto count=[](const decline::Tale& t) { int n=0; for (const auto& e:t.met.events) n+=e.what==among::What::Raids; return n; }; const auto off=run(false), a=run(true), b=run(true); double took=0; for (const auto& r:off.met.rows) check(r.robbed==0,"nobody robs where it was not asked for"); for (const auto& r:a.met.rows) took=std::max(took,r.robbed);
        std::printf("%s: %d raids told of, at most %.1f %% of the food\n",p.name,count(a),100*took); double last=0; int n=0; for (const auto& r:a.met.rows) if (r.year>-500) { last+=r.robbed; ++n; } check(last/std::max(n,1)<.1*took,"they end",last/std::max(n,1),took); check(count(off)==0 && count(a)>0,"raids",count(off),count(a)); check(took>0 && took<.25,"a part of the food",took); check(a.met.events.size()==b.met.events.size() && a.met.fought==b.met.fought && a.met.fought!=off.met.fought,"the same twice"); }
    if (!bad) std::puts("larder: ok"); return bad ? 1 : 0;
}
