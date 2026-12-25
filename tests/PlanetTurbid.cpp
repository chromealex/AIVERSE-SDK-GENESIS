// How muddy fresh water is from place to place (examples/planet/Turbid.h).
#include "../examples/planet/Turbid.h"
#include <cstdio>
#include <algorithm>
using namespace genesis::planet;

static int failed=0;
static void check(bool ok, const char* what) { if (!ok) { std::printf("FAILED: %s\n",what); ++failed; } }

int main() {
    const double R=5.9e6; const auto spot=[&](double x, double y) { return normalize(Vec{x/R,1,y/R})*R; };
    // The mean and the spread of a walk of ten kilometres along one kind of water.
    struct Walk { double least=1, most=0, mean=0, step=0; };
    const auto walk=[&](double deep, double run, double soft, double mouth) {
        Walk o; double was=-1; const int n=10000;
        for (int i=0;i<n;++i) { const double m=Turbid::at({spot(i*1.,i*.3),deep,run,soft,mouth,7,0}); check(m>=0 && m<=1,"between clear and thick"); o.least=std::min(o.least,m); o.most=std::max(o.most,m); o.mean+=m/n; if (was>=0) o.step=std::max(o.step,std::fabs(m-was)); was=m; }
        return o;
    };
    const Walk lake=walk(2,0,.5,0), bank=walk(.2,0,.5,0), deep=walk(25,0,.5,0), gravel=walk(1,.7,.1,0), silt=walk(1,.7,.9,0), mouth=walk(2,.1,.5,1);
    std::printf("mean of a lake %.2f (%.2f to %.2f), its bank %.2f, its deep %.3f, a current over gravel %.2f, over silt %.2f, a mouth %.2f; a metre changes %.3f and %.3f\n",lake.mean,lake.least,lake.most,bank.mean,deep.mean,gravel.mean,silt.mean,mouth.mean,bank.step,silt.step);
    check(lake.most>3*std::max(lake.least,.01),"one lake is clear here and thick there");
    check(bank.mean>1.3*lake.mean && lake.mean>3*deep.mean,"thicker at the bank, clearer in the deep");
    check(silt.mean>3*gravel.mean,"a current is thick over silt and clear over gravel");
    check(mouth.mean>1.5*lake.mean,"a river brings its silt along");
    check(bank.step<.09 && silt.step<.09,"no edge anywhere");
    // A wide mesh leaves out what it cannot hold, and the rest stays where it was.
    double off=0; for (int i=0;i<2000;++i) { const Vec p=spot(i*37.,i*11.); off+=std::fabs(Turbid::at({p,2,0,.5,0,7,0})-Turbid::at({p,2,0,.5,0,7,30}))/2000; }
    check(off<.35*lake.mean,"a coarse tile shows the same water");
    double mean=0; for (int i=0;i<5000;++i) { const double s=Turbid::stir(spot(i*97.,i*31.),10,0); check(s>=.35 && s<=2.2,"the sea keeps to its measure"); mean+=s/5000; }
    std::printf("the sea at ten metres: %.2f of the measured mean; coarse tiles off by %.3f\n",mean,off); check(std::fabs(mean-1)<.12,"on the whole the sea is as thick as measured");
    check(Turbid::sight(20,0)==20 && Turbid::sight(20,1)<1 && Turbid::sight(6.5,.3)<Turbid::sight(6.5,.1),"the more silt, the shorter the sight");
    if (!failed) std::puts("turbid ok"); return failed ? 1 : 0;
}
