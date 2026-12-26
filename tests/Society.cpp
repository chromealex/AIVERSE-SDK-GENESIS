// How many live together and how (src/Society.h, docs/society.md): beasts and people of the Earth come out as they are, and a house with one mother and raiding riders are there where they pay and nowhere else.
#include "../src/Society.h"
#include <cstdio>
using namespace aiverse::genesis; using namespace aiverse::genesis::society;

static int bad=0;
static void check(bool ok, const char* what, double a=0, double b=0) { if (!ok) { std::printf("FAIL %s %.3f %.3f\n",what,a,b); ++bad; } }
static Food food(double day, double find, double stays, double lasts, double seen) { Food f; f.dayMJ=day; f.findMJ=find; f.stays=stays; f.lasts=lasts; f.seenM=seen; f.keeps=5; return f; }
static double all(const Land& l, const Body& b, const char* name, Found& f) { f=best(l,b); const double n=f.lives ? f.way.n*heads(f.year,b) : 0; std::printf("%-22s %6.0f together, %s, %s\n",name,n,f.way.one ? "one mother" : "every pair for itself",f.way.home ? "a home" : "walk on"); return n; }

int main() {
    Found f;
    {   // The same digger in dry land, where food lies in few large roots, and in wet, where it lies in many small ones.
        Body b; b.kg=.035; b.needMJ=.05; b.loadMJ=.1; b.kmDay=.01; b.goes=2; b.fatDays=20; b.lives=20; b.grown=.6; b.bornKg=.008; b.knows=20; b.hearsM=5; b.shuts=.7;
        const double dry=all({food(30,500,20000,300,.1),{.3,1}},b,"mole-rat, dry",f); check(f.way.one && f.way.home && dry>30 && dry<400,"naked mole-rats: 75 on the average, 300 at most",dry);
        b.kg=.1; b.needMJ=.1; b.loadMJ=.3; b.lives=6; b.grown=.8; b.bornKg=.03; b.knows=10; const double wet=all({food(40,.4,3000,10,.1),{.3,1}},b,"mole-rat, wet",f); check(!f.way.one && wet<20,"mole-rats of wet lands: a family",wet); check(dry>4*wet,"dry land makes the large house",dry,wet);
    }
    // Whom one knows and who hears him. Not used to set the numbers: geladas know twenty to thirty (Bergman 2010); the voice of a larger body goes further, in air as thin as that of Mars hardly any does.
    {   const double gelada=acquainted(.13), us=body(Who{}).knows; check(gelada>15 && gelada<45,"geladas",gelada); check(us>140 && us<160,"we",us); Who w; w.headM=.15; check(body(w).knows<.6*us,"a small head knows fewer",body(w).knows); w.headM=0; w.kg=20; check(body(w).knows<us,"a small body feeds a smaller brain",body(w).knows);
        const double wood=called(65,1.2,1.013e5,0,false), open=called(65,1.2,1.013e5,1,false); check(wood>80 && wood<250 && open>1.4*wood && open<400,"among trees and in the open",wood,open); check(called(200,1.2,1.013e5,1,false)>open && called(65,.02,1500,1,false)<.8*open && called(65,1,1e5,1,true)>10*open,"heavier, thinner, in water"); check(std::abs(called(65,6,5e5,1,false)/open-1)<.2,"in dense air the voice is louder and so is the wind"); check(called(65,0,0,1,false)==1,"no air, no voice"); check(shown(65,0)<=40 && shown(65,1)>shown(65,0),"signs need a clear view"); }
    {   Body b; b.kg=1e-4; b.needMJ=5e-5; b.loadMJ=1e-3; b.kmDay=30; b.fatDays=3; b.lives=3; b.grown=.06; b.bornKg=1e-7; b.pace=3; b.knows=5; b.hearsM=5; b.shuts=.8; auto l=food(20,2,8,6,10); l.leanDays=150; l.keeps=700; check(all({l,{8,.01}},b,"honeybee",f)>1000 && f.way.one && f.way.home,"bees: one mother and thousands"); }
    {   Body b; b.kg=40; b.needMJ=18; b.kmDay=25; b.fatDays=12; b.lives=10; b.grown=1.5; b.bornKg=7; b.knows=15; b.hearsM=5000; b.shuts=.6; auto l=food(8,400,400,4,300); l.gets=.004; l.strength=250; const double wolf=all({l,{.05,300}},b,"wolf",f); check(wolf>4 && wolf<45,"wolves: a pack",wolf);
        b.kg=50; b.kmDay=12; b.lives=14; b.grown=2.5; b.bornKg=8; b.knows=5; b.hearsM=1000; b.loadMJ=150; b.shuts=.4; l=food(4,90,400,4,60); l.gets=.05; l.strength=25; l.shy=1; const double cat=all({l,{.01,150}},b,"leopard",f); check(cat<5,"leopards: alone but for the young",cat); }
    // People before they sowed, on the lands of the Earth: camps of a dozen to some sixty.
    const Ground forest{2200,2400,26,0,365,false,300}, savanna{900,750,24,120,365,false,300}, steppe{450,320,8,190,365,true,2500}, desert{120,140,24,250,365,false,400}, wood{1200,800,10,150,365,true,2500};
    for (const auto* g:{&forest,&savanna,&steppe,&desert,&wood}) { const Who w; const auto l=land(*g,w); const auto b=body(w); const double n=all(l,b,"people, wild food",f); check(f.lives && n>=8 && n<=90,"camps of people",n,g->rainMm); check(!f.way.one,"people: no single mother"); check(f.perKm2>.005 && f.perKm2<1,"people to a square kilometre",f.perKm2); }
    // Learnt ways: who sows has a home, who herds in dry land has none.
    { Who w; const auto a=living(savanna,w), b=living(desert,w); check(a.eats==Eats::fields && a.found.way.home,"fields where it rains"); check(b.eats==Eats::herds && !b.found.way.home,"herds, and no home, where it does not"); check(living(desert,w,false).eats==Eats::mixed,"nothing tamed, no herds"); }
    // Robbing pays riders beside fields and herds; not those who sow against those who sow, nor those on foot who have little.
    {   const auto rob=[](const Ground& a, const Ground& b, bool tames) { Who wa, wb; const auto A=living(a,wa,tames), B=living(b,wb,tames); wa.eats=A.eats; wb.eats=B.eats; const auto p=prey(land(b,wb),body(wb),B.found,wb); return raids(wa,body(wa),A.found,p,100,dealing(wa,wb,body(wa),A.found,B.found,100),B.found.perKm2/A.found.perKm2); };
        check(rob(desert,savanna,true).pays,"riders of the dry land rob the fields"); check(rob(desert,desert,true).pays,"and each other's herds"); check(!rob(savanna,wood,true).pays,"fields do not rob fields a hundred kilometres off"); check(rob(desert,savanna,true).ends!=strife::Ends::Peace,"it ends in war or in tribute");
        for (const auto* a:{&forest,&savanna,&steppe,&desert,&wood}) for (const auto* b:{&forest,&savanna,&steppe,&desert,&wood}) check(!rob(*a,*b,false).pays,"nobody lives by robbing those who live from hand to mouth"); }
    // Many thinking peoples: one mother for all is rare, needs small young and is not among those who hunt large beasts or bear few and large ones.
    {   int n=0, one=0, big=0, roam=0, dry=0, still=0; std::uint64_t x=7; const auto u=[&](double a, double b) { x=x*6364136223846793005ull+1442695040888963407ull; return a+(b-a)*double(x>>40)/double(1<<24); };
        for (int i=0;i<2500;++i) { const double T=u(-3,30), rain=u(100,2500), tilt=u(0,60), days=u(150,900), kg=u(12,250), care=u(.1,1); const auto g=mean(T,rain,tilt,days); Who w; w.kg=kg; w.care=care; w.eggKg=kg*barter::pow(10,-5.2+3.9*care); w.grown=u(4,20); w.lives=w.grown*u(3,5); w.eats=Eats(i%3); w.warm=i%2==0; w.digs=i%5==0; w.kin=u(.25,.5);
            const auto a=best(land(g,w),body(w)), b=best(land(g,w),body(w)); check(a.way.n==b.way.n && a.left==b.left,"the same twice"); if (!a.lives) continue; ++n; if (a.way.one) { dry+=rain<700; auto wetter=g; wetter.rainMm=1500; wetter.leanDays=0; wetter.nppGm2=1800; still+=best(land(wetter,w),body(w)).way.one; } roam+=!a.way.home; one+=a.way.one; if (a.way.one) { big+=w.eats==Eats::meat || w.eggKg>.03*kg; check(a.way.n>=8,"one mother has a house",a.way.n); } }
        std::printf("%d peoples: %d with one mother, %d without a home\n",n,one,roam); check(n>2000,"most can live",n); check(one>0 && one<n/10,"one mother: some, not many",one,n); check(roam>n/20 && roam<n*3/4,"some walk on, some stay",roam,n); check(dry==one,"one mother: where food lies far apart in large patches",dry,one); check(still==0,"the same bodies in a rich wet land do without her",still); check(big*10<=one,"none of them bears few and large or hunts",big,one); }
    return bad ? 1 : 0;
}
