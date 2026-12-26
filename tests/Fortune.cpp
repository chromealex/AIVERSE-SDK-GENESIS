// How unlike the means of the houses of a town are (src/Fortune.h) and where they get on and off (src/Stops.h, docs/metro.md).
#include "Fortune.h"
#include "Stops.h"
#include <cmath>
#include <cstdio>

using namespace aiverse::genesis;
int main() {
    int bad=0; const auto check=[&](bool ok, const char* what) { if (!ok) { std::printf("BAD: %s\n",what); ++bad; } };
    for (const double bond:{.35,.5,.7,.98}) {
        const auto f=fortune::of(bond); check(std::fabs(fortune::upTo(f,1)-1)<.01,"all of them have everything"); check(std::fabs(.4*fortune::mean(f,0,.4)+.45*fortune::mean(f,.4,.85)+.15*fortune::mean(f,.85,1)-1)<.01,"the mean is one");
        check(fortune::mean(f,0,.4)<fortune::mean(f,.4,.85) && fortune::mean(f,.4,.85)<fortune::mean(f,.85,1),"the richer have more");
        double all=0; for (int i=0;i<400;++i) all+=fortune::at(f,(i+.5)/400)/400; check(std::fabs(all-1)<.03 && fortune::at(f,.1)<fortune::at(f,.9),"house by house it is the same");
    }
    check(fortune::mean(fortune::of(.35),.85,1)>fortune::mean(fortune::of(.98),.85,1),"where more goes round the rich are less rich");
    // A line every 600 m is worth the walk it saves; over a field of such stops nothing is won or lost, and one who calls a cabin to the door has no stop to live by.
    ride::Town t; ride::Band b; b.metres=3000; b.share=1; ride::Ride line; line.use=ride::Use::Line; line.way=ride::Way::Ground; line.lineM=600; b.best={line}; b.takes={1}; t.bands={b}; ride::Place p; const auto s=stops::of(t,p); check(std::fabs(s.everyM-600)<1 && std::fabs(s.lines-1)<1e-9 && s.padsM2==0,"stops as far apart as the line has them");
    double sum=0; for (int j=0;j<60;++j) for (int i=0;i<60;++i) sum+=stops::saves(s,p,std::hypot(i*10-295.,j*10-295.)); check(std::fabs(sum/3600)<.03*stops::saves(s,p,0),"nothing on the whole"); check(stops::saves(s,p,0)>stops::saves(s,p,200),"the nearer the better");
    t.bands[0].best[0].use=ride::Use::Own; const auto door=stops::of(t,p); check(door.lines==0 && stops::saves(door,p,0)==0,"from door to door there are no stops");
    t.bands[0].best[0].way=ride::Way::Open; t.bands[0].best[0].hold=ride::Hold::Blow; t.bands[0].best[0].berthM=10; t.bands[0].best[0].standS=60; check(stops::of(t,p).padsM2>0,"what comes out of the air needs room to stand");
    // As many ways down as make walk and shafts cheapest together: a tenth more or fewer costs more.
    { const double ends=30, shaft=700, walk=1.3, n=stops::ways(1,shaft,walk,ends); const auto cost=[&](double k) { return k*shaft+ends*.38*1.2/walk/3600/std::sqrt(k); }; check(n>0 && cost(n)<cost(n*1.1) && cost(n)<cost(n*.9),"the cheapest number of ways down"); check(stops::ways(1,shaft,walk,8*ends)>3.9*n,"more of them where more come"); }
    std::printf(bad ? "%d bad\n" : "ok\n",bad); return bad ? 1 : 0;
}
