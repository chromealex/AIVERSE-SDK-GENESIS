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
    // The elastic body agrees that it stands: no softer than three times what was reckoned, and its matter not pressed beyond what cracks it.
    { const later::Body h(s,a.plan,a.sum); const auto q=peoples::ask(s,a.plan,a.sum,h); check(q.cells>50 && q.sway<1/50.,"it stands in the storm"); check(q.press<2*q.bearPress,"its matter bears it"); }
    std::printf(bad ? "%d failed\n" : "later: ok\n",bad); return bad!=0;
}
