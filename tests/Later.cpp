// Late houses (src/Later.h, src/Foot.h, docs/later.md): the foot widens for a reason, and what is built follows from bodies and prices, not from luck.
//   c++ -std=c++20 -O2 tests/Later.cpp -o later && ./later
#include "../tools/world/later_check.h"
#include "../tools/world/later_table.h"
#include <cstdio>
#include <string>
using namespace aiverse::genesis;
static int bad=0; static void check(bool ok, const char* what) { if (!ok) { ++bad; std::printf("FAIL %s\n",what); } }
static const peoples::Row& row(const char* id) { for (const auto& r:peoples::rows()) if (std::string(r.id)==id) return r; std::printf("no such people: %s\n",id); std::exit(2); }
int main() {
    // A stem: wider below than above; the higher, the stormier or the softer the ground, the wider its foot. A long mast is held by its foot only as far as the ground holds.
    { const foot::Matter steel{1.4e8,1.4e8,7850,2e11,false}, brick{1.7e6,0,1900,6e9,true}; const auto of=[](const foot::Matter& m, double H, double storm, double soil) { const foot::Load l[]{{H*.5,8000,1500*storm*storm},{H*.98,8000,2000*storm*storm}}; return foot::stem(m,{9.81,soil,1.22,28*storm,.05},l,2,H,0,.3); };
      for (const auto& m:{steel,brick}) { const auto a=of(m,20,1,2.5e5), b=of(m,60,1,2.5e5), c=of(m,20,1.6,2.5e5), d=of(m,20,1,6e4); check(a.r[0]>=a.r[foot::kSlices-1] && b.r[0]>b.r[foot::kSlices-1],"wider below"); check(b.foot>1.2*a.foot,"three times as high, a wider foot"); check(c.foot>a.foot,"more storm, a wider foot"); check(d.foot>=a.foot,"softer ground, no narrower foot"); check(a.sway<=1/149. && b.sway<=1/149.,"the top stays"); const double A=foot::kSlices ? 3.14159265*a.foot*a.foot : 1; check(a.N/A+4*a.M/(A*a.foot)<=2.5e5*1.001,"the ground bears it"); } }
    // The same numbers, the same house; and it keeps to its own rules.
    const auto& fly=row("aera"); const auto tale=peoples::story(fly,7); const double y=peoples::when(fly,*tale,18,true); check(y>peoples::when(fly,*tale,3,false) && y<1e8,"engines come after kilns"); const auto f=peoples::folk(fly,*tale,y); const auto s=later::amid(later::site(f),7,3000); const auto a=later::live(s,7,8000), b=later::live(s,7,8000); check(a.any && a.sum.net==b.sum.net && a.sum.high==b.sum.high,"twice the same"); check(a.sum.over<=1e-6 && a.sum.heads>1,"within its rules");
    // Who minds strangers lives apart; who does not shares one hull.
    { auto g=f; g.shy=0; const auto t=later::amid(later::site(g),7,3000); const auto k=later::live(t,7,8000); check(k.any && k.sum.own>3*a.sum.own,"without fear of strangers they share a hull"); }
    // Who has no eyes has no panes.
    { auto g=f; g.who.eyes=false; const auto t=later::amid(later::site(g),7,3000); const auto k=later::live(t,7,8000); bool blind=k.any; for (int i=0;i<k.plan.tiers;++i) blind=blind && k.sum.tiers[std::size_t(i)].pane==0; check(blind,"no eyes, no panes"); }
    // Of a few searches there is one the elastic body does not refute, and that one is built: it sways little in the storm, and its matter is not pressed beyond what cracks it.
    { const auto k=peoples::proved(s,7,8000,4,false); check(k.held>0 && k.asked.solved && k.asked.cells>50 && k.asked.sway<1/75.,"it stands in the storm"); check(k.asked.press<1.1*k.asked.bearPress && k.asked.pull<1.1*k.asked.bearPull,"its matter bears it"); }
    // Whirls shake what swings slowly and is slim, and heavy walls take less of it; a beam's own beat is that of the books, 3.516/2pi sqrt(EJ/m L^4).
    { using namespace later::detail; std::array<Piece,64> p; for (auto& q:p) q={100./64,1000*100./64,1e12}; const double beat=swings(p.data(),64), book=3.516/(2*later::kPi)*std::sqrt(1e12/(1000*1e8)); check(std::fabs(beat/book-1)<.03,"a beam swings as it should"); check(shaken(.2,20,200,2e7,1.22,40)>2*shaken(.2,40,200,8e7,1.22,40),"the slim one is shaken more"); check(shaken(.2,20,200,2e7,1.22,40)>1.9*shaken(.2,20,200,4e7,1.22,40),"the heavy one less"); }
    // Who never drives engines is asked in the year when they have learnt all.
    { auto r=row("serpents"); r.home=peoples::Home::Seabed; const auto t=peoples::story(r,7); const double y3=peoples::when(r,*t,3,false), y18=peoples::when(r,*t,18,true); check(y3>1e8 || (y18>=y3 && y18<1e8),"a late age for all who come as far as kilns"); }
    std::printf(bad ? "%d failed\n" : "later: ok\n",bad); return bad!=0;
}
