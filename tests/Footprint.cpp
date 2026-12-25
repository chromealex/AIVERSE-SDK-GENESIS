// What a people does to its own planet (src/Footprint.h): balances hold, ways differ, the harm comes back.
#include "../src/Footprint.h"
#include <cstdio>
#include <cstdlib>
using namespace aiverse::genesis::footprint;
#define REQUIRE(x) do { if (!(x)) { std::printf("line %d: %s\n",__LINE__,#x); std::exit(1); } } while (0)
static Mark run(int craft, Back& back, bool tell, double watts=1) {
    Place p; p.radius=5.224e6; p.gravity=7.3; p.land=.45; Mark m; back={};      // a planet like Vihor
    for (int y=0;y<8000;y+=5) { const int e=y<4000 ? 1 : y<5400 ? 2 : y<6000 ? 3 : y<6500 ? 4 : y<6700 ? 5 : y<6900 ? 6 : y<7000 ? 7 : y<7500 ? 8 : 9; const double grown=y<4000 ? 1e4*std::exp(y/800.) : y<6000 ? 1.5e6*std::exp((y-4000)/420.) : std::min(1.75e8*std::exp((y-6000)/160.),y<7500 ? 6e9 : 5e10);
        const double each[]{100,150,250,600,2000,4000,6000,8000,10000,12000}; back=step(m,p,{grown,watts*grown*each[e],e,craft},5); REQUIRE(m.woods>=0 && m.woods<=1.01 && m.soil>0 && m.soil<=1 && m.ice>=0 && m.ice<=1 && m.kinds>0 && back.feeds>0 && back.feeds<=1 && std::isfinite(m.warmK));
        if (tell && (y%1000==0 || (y>=6000 && y%250==0) || y==7995)) std::printf("%d era %d people %.1e cleared %.2f woods %.2f soil %.2f kinds %.2f co2 +%.1f Pa warm %+.2f heat %.3f ice %.2f sea %+.2f mend %.2f feeds %.2f\n",y,e,grown,m.cleared,m.woods,m.soil,m.kinds,m.co2Pa,m.warmK,m.heatWm2,m.ice,m.seaM,m.mend,back.feeds); }
    return m;
}
int main(int argc, char**) {
    Back a, b, c; const bool tell=argc>1; const Mark cast=run(0,a,tell), grown=run(1,b,tell), same=run(0,c,false);
    REQUIRE(cast.warmK==same.warmK && a.feeds==c.feeds);                      // the same people leave the same mark
    REQUIRE(grown.woods>cast.woods && grown.kinds>cast.kinds && grown.warmK<cast.warmK);
    REQUIRE(cast.warmK>.3 && cast.warmK<8 && cast.kinds<.9);
    { Place p; Mark m; for (int i=0;i<400;++i) { const auto k=step(m,p,{0,0,0,0},5); REQUIRE(k.feeds==1 && k.drownedM==0); } REQUIRE(m.woods==1 && m.kinds==1 && m.co2Pa==0 && m.ice>.999); }      // nobody there: nothing changes
    { Place p; Mark m; for (int i=0;i<40;++i) step(m,p,{2e9,8e11,3,0},5); const double low=m.woods; for (int i=0;i<200;++i) step(m,p,{1e4,1e6,1,0},5); REQUIRE(low<.88 && 1-m.woods<.1*(1-low) && m.kinds<.99); }      // left alone the woods return, the lost kinds do not
    std::puts("footprint: ok"); return 0;
}
