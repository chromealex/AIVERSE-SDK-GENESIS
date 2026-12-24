// The layer of clouds goes over a giant wave: SurgeLift.h against Surge.h.
#include "Surge.h"
#include <cstdio>
#include <cstdlib>

using namespace genesis::world;
static void must(bool ok, const char* what) { if (!ok) { std::fprintf(stderr,"surge lift: %s\n",what); std::exit(1); } }

int main() {
    const double R=7008100, jd=2461398.25, base=800, deg=180/genesis::planet::kPi; Surge s([](int) -> const Air* { return nullptr; }); s.set(0,R,{});
    // From an eye 5 km up, near or far from the crest: the bottom of the clouds, 800 m over the still sea, never comes down to the water, over summits it rises as they do, and between two waves it lies where it was.
    const auto [lat,lon]=s.great(.7,jd); double least=1e9, most=0, top=0;
    for (double from:{-20e3,-3e3,0.,2e3,60e3}) {
        const Vec eye=genesis::planet::direction(lat*deg,(lon+from/R)*deg)*(R+5000); const SurgeLift l=s.lift(eye,jd); must(l.east.w>900,"there is a wave");
        for (double y=lat-.03;y<lat+.03;y+=.0007) { const double c=s.crest(lon,y,jd); for (double x=-3e4;x<3e4;x+=170) {
            const Vec up=genesis::planet::direction(y*deg,(c+x/R)*deg); const double wave=s.heightAt(up,jd), rise=l.over(eye,up*(R+base)-eye); least=std::min(least,base+rise-wave); most=std::max(most,rise); top=std::max(top,wave);
            if (std::fabs(s.before(up,jd))>25e3) must(rise<60,"far from the crest nothing is lifted"); } }
    }
    std::printf("clouds at least %.0f m over the water, lifted by %.0f m at most, the wave %.0f m\n",least,most,top);
    must(least>300,"the water never reaches the clouds"); must(top>1000 && most>800 && most<1000,"and they follow the wave");
    // It fades with the wave itself for an eye that leaves, without a jump, and there is none at the poles.
    double was=1e9; for (double h=5e3;h<4e5;h*=1.05) { const double k=s.lift(genesis::planet::direction(lat*deg,lon*deg)*(R+h),jd).east.w; must(k<=was+1e-3 && (was>1e8 || was-k<130),"no jump on the way up"); was=k; }
    must(was==0,"from space there is no lift"); must(s.lift(genesis::planet::direction(80,10)*(R+1e3),jd).east.w==0,"none at the poles"); must(SurgeLift{}.over({R,0,0},{0,1e3,0})==0,"and none without waves");
    // The shader has the same numbers.
    const std::string g=SurgeLift::kGlsl; for (const char* w:{"6e4*sin","3.4e4*sin","/1.1e6","/4.2e5","1500.*sin(y/47000.)","420.*sin(y/13000.+2.)","x<0.?1500.:3000.","2.5e5)-500."}) must(g.find(w)!=std::string::npos,w);
    must(SurgeLift::kFront==1500 && SurgeLift::kBack==3000 && SurgeLift::kRound==500,"numbers of the shader");
}
