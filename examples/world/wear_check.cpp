// How large the pieces of a wall are and what years do to them (src/Wear.h) on places nobody has seen, without a picture: it goes the way of the physics, and on the Earth it comes near what is measured there (docs/wear.md).
//   c++ -std=c++20 -O2 -Isrc examples/world/wear_check.cpp -o wear_check && ./wear_check
#include "Wear.h"
#include "Upkeep.h"
#include <cstdio>
#include <string>

using namespace aiverse::genesis;

namespace {
int bad=0;
void check(bool ok, const std::string& what) { if (!ok) { ++bad; std::printf("FAIL %s\n",what.c_str()); } }
bool in(double v, double lo, double hi) { return std::isfinite(v) && v>=lo && v<=hi; }
}

int main() {
    fabric::Place earth; fabric::Stuff wall; wear::Sky sky; const auto home=wear::wall(earth,wall,sky,2.5);
    std::printf("Earth, a round house of 5 m: boards %.2f m on show, %.3f wide, gap %.3f; lift %.2f m, cracks every %.3f m, %.4f open; splash %.2f m; bleached %.2f a year, worn %.5f m\n",home.boards.showM,home.boards.wideM,home.boards.gap,home.earth.liftM,home.earth.crackM,home.earth.openM,home.splashM,home.bleach,home.wornM);
    check(in(home.splashM,.15,.60),"rain on the Earth throws the ground to the knee"); check(in(home.earth.liftM,.35,.70),"a day's lift of cob"); check(in(home.earth.crackM,.08,.35),"plates of dry clay"); check(in(1/home.bleach,1,5),"boards go grey in some years");
    const auto with=[&](auto&& change, double bend=2.5) { auto p=earth; auto s=wall; auto a=sky; change(p,s,a); return wear::wall(p,s,a,bend); };
    { const auto light=with([](auto& p, auto&, auto&) { p.gravity=.3; }), thin=with([](auto& p, auto&, auto&) { p.airKgM3=.2; }), heavy=with([](auto& p, auto&, auto&) { p.gravity=2; });
        check(light.splashM>home.splashM && home.splashM>heavy.splashM,"on a light planet the earth flies higher"); check(thin.splashM>home.splashM*2,"in thin air drops fall faster"); check(light.earth.liftM>home.earth.liftM && home.earth.liftM>heavy.earth.liftM,"wet earth stands higher where it weighs less"); }
    { const auto dry=with([](auto& p, auto&, auto&) { p.rain=60; p.warm=35; p.cold=25; }), wet=with([](auto& p, auto&, auto&) { p.rain=2500; }), none=with([](auto& p, auto&, auto&) { p.rain=0; });
        check(dry.boards.gap>wet.boards.gap,"dry wood shrinks"); check(dry.earth.openM/dry.earth.crackM>wet.earth.openM/wet.earth.crackM,"dry clay gapes"); check(dry.boards.showM>wet.boards.showM,"rows lie closer where it rains"); check(wet.crust>dry.crust && wet.stain>dry.stain,"water feeds what grows on walls"); check(none.stain==0 && none.splashM<.1,"no rain, no stains"); }
    { const auto small=with([](auto&, auto&, auto&) {},1), wide=with([](auto&, auto&, auto&) {},4), flat=with([](auto&, auto&, auto&) {},60); check(small.boards.showM<wide.boards.showM && wide.boards.showM<flat.boards.showM,"the rounder the house, the shorter its boards"); check(flat.boards.bent && !small.boards.bent,"a board follows a gentle bend"); }
    check(with([](auto& p, auto&, auto&) { p.light=3; }).bleach>home.bleach,"a strong star bleaches faster"); check(with([](auto& p, auto&, auto&) { p.lifeless=true; }).crust==0,"nothing grows where nothing lives"); check(with([](auto&, auto& s, auto&) { s.years=20; }).wornM>home.wornM,"what falls sooner wears faster"); check(with([](auto&, auto&, auto& a) { a.windMs=12; }).driven>home.driven,"wind leans on rain");
    int all=0; for (double g:{.05,.3,1.,2.5}) for (double air:{.01,.3,1.2,9.}) for (double rain:{0.,80.,800.,4000.}) for (double warm:{-30.,10.,45.}) for (double bend:{.4,2.,8.,80.}) { ++all; const auto w=with([&](auto& p, auto&, auto&) { p.gravity=g; p.airKgM3=air; p.rain=rain; p.warm=warm+8; p.cold=warm-8; },bend); const auto f=wear::fitted(w.boards,.62);
        check(in(w.boards.showM,.1,6) && in(w.boards.wideM,.04,.22) && in(w.boards.gap,.01,.08) && in(w.earth.liftM,.1,2) && in(w.earth.crackM,.1,.3) && in(w.earth.openM,1e-4,.01) && in(w.splashM,.04,2.5) && in(w.bleach,.001,4) && in(w.stain,0,.2) && in(w.crust,0,.1) && in(w.driven,.05,.9),"out of all bounds at g "+std::to_string(g)+", air "+std::to_string(air)); check(std::fabs(.62/f.wideM-std::round(.62/f.wideM))<1e-9,"a round of boards closes"); }
    // A street of one plan: no two alike, neighbours of one year nearer to each other than to those of another, and money shows.
    { using K=fabric::Kind; for (K k:{K::Cob,K::Fired,K::Timber,K::Living,K::Woven,K::Concrete}) { fabric::Stuff s=wall; s.kind=k; s.years=60; double same=0, other=0, rich[3]{}, poor[3]{}; int alike=0; const int n=400; upkeep::Keeping last; for (int i=0;i<n;++i) { const auto of=[&](double wealth, double year, std::uint64_t who) { return upkeep::keeping(s,{40,wealth,who,std::uint64_t(i),year}); }; const auto a=of(.9,100,std::uint64_t(i)*3+1), b=of(.9,100,std::uint64_t(i)*3+2), c=of(.9,190,std::uint64_t(i)*3+2), d=of(.1,100,std::uint64_t(i)*3+1); same+=std::fabs(a.tone-b.tone); other+=std::fabs(a.tone-c.tone); alike+=i && a.tone==last.tone; last=a; const auto add=[](double* o, const upkeep::Keeping& q) { o[0]+=q.mended; o[1]+=q.ragged; o[2]+=q.paint>0; }; add(rich,a); add(poor,d);
            for (const auto& q:{a,b,c,d}) check(in(q.tone,.55,1.6) && in(q.warm,-1,1) && in(q.mended,0,.6) && in(q.ragged,0,.6) && in(q.coat,0,40) && (upkeep::takesPaint(k) || !q.paint),"a house kept out of all bounds"); }
        check(!alike && same<other,"one batch is nearer to itself"); check(rich[0]>poor[0] && rich[1]<poor[1],"who has the means mends"); check(!upkeep::takesPaint(k) || rich[2]>poor[2]*1.5,"and paints"); const auto fresh=upkeep::keeping(s,{0,.5,7,1,100}); check(fresh.mended==0 && fresh.ragged==0 && fresh.coat==0,"a new house wants nothing"); } check(upkeep::paintLasts(earth)>4 && upkeep::paintLasts(earth)<25,"paint lasts some ten years on the Earth"); }
    check(wear::done(.4,0)==0 && wear::done(.4,1e4)>.999 && wear::done(.4,3)>wear::done(.4,2),"what years do goes one way"); std::printf("%d places, %d wrong\n",all,bad); return bad!=0;
}
