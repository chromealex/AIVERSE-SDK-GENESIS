// Who of a people wears what (src/Wardrobe.h): the cold puts the cape on, work takes it off, the poor save the dye before the cape, and no two hems and colours are alike.
#include "Wardrobe.h"
#include <cstdio>
#include <set>

namespace W=aiverse::genesis::wardrobe;
static int failed=0;
static void check(bool ok, const char* what, double a=0, double b=0) { if (ok) return; ++failed; std::printf("FAILED %s: %.3f %.3f\n",what,a,b); }

int main() {
    // The alpha of a point: the piece comes back whole, how loose it hangs within half a step, skin stays apart. The shader reads it the same way (Herd.h).
    for (int n=0;n<W::kNumbers;++n) for (int k=0;k<=100;++k) { const int a=W::alpha(n,k/100.); check(a>=0 && a<=253,"alpha out of its place",a); const int back=253-a; check(back%16==n,"another piece",n,back%16); check(std::fabs(back/16/14.-k/100.)<=.5/14+1e-9,"hangs otherwise",k/100.,back/16/14.); }
    // A people with bare skin: a shirt, breeches, a warm cape and a collar.
    W::Wardrobe w; w.any=true; w.heat=53; w.own=.75f; const auto put=[&](int i, float clo, float tight, float hours, float low, float high, bool dyes) { auto& g=w.of[std::size_t(i)]; g.on=true; g.clo=clo; g.tight=tight; g.hours=hours; g.low=low; g.high=high; g.dyes=dyes; g.made={.5f,.2f,.15f}; g.other={.2f,.25f,.5f}; g.plain={.62f,.55f,.42f}; };
    put(W::Under,.25f,.2f,40,.45f,.8f,true); put(W::Legs,.2f,.4f,16,.1f,.8f,true); put(W::Over,.9f,.6f,50,.6f,.8f,true); put(W::Cowl,.03f,.2f,2,1.2f,1.2f,true);
    { W::Wardrobe b; check(W::read(W::say(w),b) && b.any,"the name of the material does not come back"); for (std::size_t i=0;i<W::kRoles;++i) { const auto &x=w.of[i], &y=b.of[i]; check(x.on==y.on && x.dyes==y.dyes && x.fixed==y.fixed && std::fabs(x.clo-y.clo)<1e-3 && std::fabs(x.low-y.low)<1e-3 && std::fabs(x.plain[2]-y.plain[2])<1e-3,"a piece told otherwise",double(i)); }
      check(!W::read("dye .5 .3 .1 0 0",b) && !W::read("wear 53",b) && !W::read("wear 53 1 9 0 1",b) && !W::read("wear 53 1 0 2 1 1",b),"reads what is none"); }
    const auto share=[&](int role, double air, double rain, double work, double means, double life=.4) { int n=0; for (std::uint32_t i=0;i<2000;++i) n+=W::dress(w,{true,float(air),float(rain),float(work),float(life),float(means),false,i/4+1,i+1}).has(role); return n/2000.; };
    { const double freezing=share(W::Over,-8,0,.4,1), cool=share(W::Over,10,0,.4,1), hot=share(W::Over,30,0,.4,1); check(freezing>.97 && hot<.05 && cool>.15 && cool<.9,"the cape does not follow the cold",freezing,hot); double last=1.01; for (double t=-10;t<=32;t+=2) { const double s=share(W::Over,t,0,.4,1); check(s<=last+.02,"warmer, and more capes",t,s); last=s; }
      check(share(W::Over,8,0,1,1)<share(W::Over,8,0,.1,1)-.25,"who digs is as wrapped as who sits",share(W::Over,8,0,1,1),share(W::Over,8,0,.1,1)); check(share(W::Over,18,0,.1,1,.95)>share(W::Over,18,0,.1,1,.4)+.1,"the old do not feel the cold"); check(share(W::Over,22,1,.4,1)>.95,"no cape in the rain",share(W::Over,22,1,.4,1));
      for (double t:{-10.,10.,35.}) check(share(W::Under,t,0,.9,1)==1 && share(W::Legs,t,0,.9,.1)==1,"somebody stands bare",t); }
    // Means: the bell curve of logarithms has the index it was asked for and a mean of one.
    for (double g:{W::kGathers,W::kGardens,W::kPloughs}) { constexpr int n=4000; double all=0, weighed=0; for (int i=0;i<n;++i) { const double m=W::means((i+.5)/n,g); all+=m; weighed+=m*(i+.5)/n; } const double gini=2*weighed/all-1; check(std::fabs(gini-g)<.012,"not as unequal as asked",g,gini); check(std::fabs(all/n-1)<.02,"the mean house has not the mean",all/n); }
    { double poor=0, rich=0; int cape=0; for (std::uint32_t i=0;i<500;++i) { W::Need n{true,-8,0,.4f,.4f,.35f,false,i,i+1}; const auto a=W::dress(w,n); n.means=2; const auto b=W::dress(w,n); poor+=a.worn; rich+=b.worn; check(a.lasts>b.lasts,"the poor wear it no longer",a.lasts,b.lasts); check(!a.has(W::Jewels),"beads before the cape"); cape+=b.has(W::Over); } check(poor>rich+50,"the clothes of the poor are as new",poor,rich); check(cape==500,"no cape for the rich",cape); check(share(W::Over,-8,0,.4,.12)<.05,"a cape for nothing"); }
    // Work takes the hem up; it never goes over where it may.
    { double digs=0, sits=0; for (std::uint32_t i=0;i<1000;++i) for (int k=0;k<2;++k) { const auto o=W::dress(w,{true,5,0,k ? 1.f : .1f,.4f,1,false,i,i+1}); const double h=o.hem[W::Under]<-100 ? w.of[W::Under].low : o.hem[W::Under]; check(h>=w.of[W::Under].low-1e-6 && h<=w.of[W::Under].high,"a hem out of its place",h); (k ? digs : sits)+=h; } check(digs>sits+60,"who digs has not tucked it up",digs/1000,sits/1000); }
    // A crowd of two hundred at one hour: how many differ at a glance, by what is on, by the hem in steps of a hand and by a colour in thirds.
    { std::set<std::array<int,5>> looks; for (std::uint32_t i=0;i<200;++i) { const auto o=W::dress(w,{true,9,0,float(i%5)*.25f,float(W::dice(i,1)),float(W::means(W::dice(i/4,2),W::kGardens)),false,i/4+1,i+1}); const auto& t=o.tint[o.has(W::Over) ? W::Over : W::Under]; const auto third=[](double v) { return int(std::floor(std::log(v)/.35)); }; looks.insert({int(o.off&63),int(o.hem[W::Under]*10),third(t[0]),third(t[1]),third(t[2])}); for (const auto& c:o.tint) { check(W::packed(c)<16777216 && W::packed(c)==std::floor(W::packed(c)),"a colour a float does not hold"); for (float x:c) check(x>0 && x<=4,"a colour out of its place",x); } } check(looks.size()>90,"a crowd of copies",double(looks.size())); std::printf("%d looks among 200 at one hour\n",int(looks.size())); }
    { const W::Need n{true,9,0,.4f,.4f,1,false,3,7}; const auto a=W::dress(w,n), b=W::dress(w,n); check(a.off==b.off && a.tint==b.tint && a.hem==b.hem,"not the same twice"); check(W::dress(w,{}).off==0 && W::dress({},n).off==0,"undressed who has nothing to choose"); }
    if (!failed) std::puts("wardrobe ok"); return failed ? 1 : 0;
}
