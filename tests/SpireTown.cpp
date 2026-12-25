// A town of fliers out of a wood (src/SpireTown.h): trunks first, spires when they can, one building in the end, and none of it without its cause.
#include "SpireTown.h"
#include <cstdio>
using namespace aiverse::genesis::city;
namespace { int bad=0; void check(bool ok, const char* what, double a=0, double b=0) { if (!ok) { ++bad; std::printf("FAIL %s: %g %g\n",what,a,b); } } }
int main() {
    const auto g=ground(500,2,[](double, double) { return 5.; },[](double x, double) { return x>90 ? 2. : -1.; }); Folk f; f.go=Go::wing; f.heightM=1.13; f.kg=16.4; f.gravity=5.68; f.airDense=2.6; f.speed=6; f.span=2.4; f.kin=6; f.seed=5; const Wood w; const Matter m;
    // Whoever builds higher needs a wider foot, and more than in proportion; the more so in a storm.
    { double was=0, slope=0; for (double h:{20.,40.,80.,120.}) { const double foot=1.8*std::exp(h*footing(f,m,1.8,h)), k=(foot-1.8)/h; check(foot>was && k>slope,"no wider foot for the height",h,foot); was=foot; slope=k; } auto wild=m; wild.storm=90; check(footing(f,wild,1.8,60)>footing(f,m,1.8,60)*1.1,"the storm asks for nothing",footing(f,wild,1.8,60),footing(f,m,1.8,60)); }
    const auto many=[](double y) { return 60+4000/(1+std::exp(-(y-200)/40)); }; const auto a=spires(g,f,w,m,{0,0},420,15,many,{0,120,420}), b=spires(g,f,w,m,{0,0},420,15,many,{420}); const auto &first=a.plans[0], &last=a.plans.back();
    check(a.plans.size()==3 && b.plans[0].tops==last.tops,"the same people build another town"); check(first.aloft>50 && first.tallest==0,"does not begin on trunks",first.aloft,first.tallest); check(last.aloft==0 && last.tallest>30,"no spires",last.aloft,last.tallest); check(last.share>.7,"does not grow together",last.share,last.wholes); check(last.trunks.size()<first.trunks.size(),"no trunk felled");
    { double heads=0; for (const auto& s:last.all) heads+=s.heads; check(heads>.9*last.people,"people without a roof",heads,last.people); } for (int j=0;j<last.n;++j) for (int i=0;i<last.n;++i) if (last.tops[std::size_t(j*last.n+i)]>.6 && last.x0+(i+.5)*last.c>92) { check(false,"stands in the water",i,j); j=last.n; break; }
    // Whoever never learns to build stays on the trunks.
    { auto dull=m; dull.learns=1e12; dull.clumsy=12; const auto o=spires(g,f,w,dull,{0,0},420,15,many,{420}); check(o.plans[0].aloft>.8*o.plans[0].people,"spires without the craft",o.plans[0].aloft); }
    std::printf("%d heads, %.0f m high, %d buildings, %.0f%% in one\n",last.people,last.tallest,last.wholes,last.share*100); if (bad) return 1; std::puts("ok"); return 0;
}
