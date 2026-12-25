// The walker without a picture: pace and jump by gravity, slopes and obstacles, and the prints it leaves in the ground.
//   c++ -std=c++20 -O2 -I. examples/world/foot_check.cpp -o foot_check && ./foot_check
#include "Foot.h"
#include "../planet/Tracks.h"
#include <cstdio>
#include <memory>

using namespace genesis::planet;
using genesis::world::Foot;
namespace {
int bad=0;
void check(bool ok, const char* what, double v) { if (!ok) { ++bad; std::printf("FAIL %s: %g\n",what,v); } }
struct Ball final : Surface {
    double r; explicit Ball(double R) : r(R) {}
    double radius() const override { return r; }
    double height(Vec,double) const override { return 100; }
    double sea() const override { return -1e30; }
    void fill(const Tile&, int n, double* h, Cover* c) const override { for (int i=0;i<(n+3)*(n+3);++i) { *h++=100; *c++={}; } }
};
} // namespace
int main() {
    constexpr double R=1737400;
    const Vec from=direction(10,20); const auto flat=[](Vec) { return 100.; }; const auto open=[](Vec) { return true; };
    const auto apart=[&](Vec a, Vec b) { return length(a-b)*R; };
    // Pace and jump on the Moon, at any frame rate.
    for (const double dt:{1/144.,1/30.,.1}) {
        Foot f; f.start(0,from,.7,0,1.62,true); f.push(1,0,false);
        for (double t=0;t<10;t+=dt) f.step(dt,R,flat,open);
        check(f.speed()>.8 && f.speed()<1,"a walk on the Moon, m/s",f.speed()); const double v=f.speed();
        f.push(1,0,true); for (double t=0;t<3;t+=dt) f.step(dt,R,flat,open); check(f.speed()>1.4 && f.speed()>v,"a lope, m/s",f.speed());
        f.push(0,0,false); for (double t=0;t<4;t+=dt) f.step(dt,R,flat,open); check(f.speed()==0,"stands still",f.speed());
        check(std::fabs(f.height()-101.7)<.01,"the eye at 1.7 m",f.height());
        double top=0, air=0; f.jump(); for (double t=0;t<4;t+=dt) { f.step(dt,R,flat,open); top=std::max(top,f.lift()); air+=f.lift()>0 ? dt : 0; }
        check(top>.36 && top<.46,"John Young's jump, m",top); check(air>1.1 && air<1.7,"seconds in the air",air); check(f.lift()==0,"back on the ground",f.lift());
    }
    { Foot f; f.start(0,from,0,0,9.81,false); double top=0; f.jump(); for (int i=0;i<300;++i) { f.step(.01,R,flat,open); top=std::max(top,f.lift()); } check(top>.3 && top<.4,"a jump on the Earth, m",top); }
    { Foot f; f.start(0,from,0,0,3.71,true,-1949); check(std::fabs(f.height()+1947.3)<.01,"the eye stands over the ground before the first step",f.height()); }
    // A wall is not climbed and not passed, a slope is.
    { const auto wall=[&](Vec d) { return apart(d,from)>5 ? 130. : 100.; }; Foot f; f.start(0,from,1,0,1.62,true); f.push(1,0,true); for (int i=0;i<1500;++i) f.step(.05,R,wall,open); check(apart(f.direction(),from)<5.01,"stops at a wall, m",apart(f.direction(),from)); }
    { const auto slope=[&](Vec d) { return 100+.4*apart(d,from); }; Foot f; f.start(0,from,1,0,1.62,true); f.push(1,0,false); for (int i=0;i<400;++i) f.step(.05,R,slope,open); check(apart(f.direction(),from)>12,"climbs a slope of 22 degrees, m",apart(f.direction(),from)); }
    { const Vec e=normalize(cross(Vec{0,1,0},from)), n=cross(from,e), rock=normalize(from+n*(6/R)+e*(.2/R)); const auto free=[&](Vec d) { return apart(d,rock)>1.5; };
      Foot f; f.start(0,from,0,0,1.62,true); f.push(1,0,false); double near=1e9; for (int i=0;i<600;++i) { f.step(.05,R,flat,free); near=std::min(near,apart(f.direction(),rock)); } check(near>1.49,"goes round a craft",near); check(apart(f.direction(),from)>8,"and further",apart(f.direction(),from)); }
    // Prints: pressed where the walker went, none under a jump, none beside.
    auto g=Tracks::bare(std::make_unique<Ball>(R)); auto* tracks=dynamic_cast<Tracks*>(g.get()); check(tracks!=nullptr,"a bare ground takes prints",0); if (!tracks) return 1;
    Foot f; f.start(0,from,kPi/2,0,1.62,true); f.push(1,0,false); double leapFrom=0, leapTo=0; std::vector<std::pair<double,double>> flights;
    for (int i=0;i<700;++i) { if (i==350) f.jump(); const bool was=f.lift()>0; f.step(.05,R,flat,open); const double x=apart(f.direction(),from); if (!was && f.lift()>0) leapFrom=x; if (was && f.lift()==0) leapTo=x; for (const auto& [p,b]:f.trail()) tracks->tread(p,b); }
    const double whole=apart(f.direction(),from); const Vec e=normalize(cross(Vec{0,1,0},from)), n=cross(from,e); int in=0, flying=0, beside=0;
    for (double x=0;x<whole;x+=.01) for (int k=-20;k<=20;++k) { const Vec p=normalize(from+e*(x/R)+n*(k*.01/R)); const bool low=g->height(p,.004)<99.992; if (low) { ++in; if (x>leapFrom+.35 && x<leapTo-.35) ++flying; } if (g->height(normalize(from+e*(x/R)+n*((k+(k<0 ? -40 : 40))*.01/R)),.004)!=100) ++beside; }
    const double prints=in*1e-4/.045; check(prints>whole/.62*.55 && prints<whole/.62*1.3,"prints on the way",prints); check(leapTo-leapFrom>.9,"the jump carries on, m",leapTo-leapFrom); check(flying==0,"no prints under a jump",flying); check(beside==0,"none beside the way",beside);
    // What is pressed stays when the walk goes on.
    const Vec old=normalize(from+e*(3.1/R)); double before[41]; for (int k=0;k<41;++k) before[k]=g->height(normalize(old+n*((k-20)*.01/R)),.004);
    for (int i=0;i<4000;++i) { f.step(.05,R,flat,open); for (const auto& [p,b]:f.trail()) tracks->tread(p,b); }
    double moved=0; for (int k=0;k<41;++k) moved=std::max(moved,std::fabs(before[k]-g->height(normalize(old+n*((k-20)*.01/R)),.004))); check(moved==0,"old prints stay",moved);
    // The print of a heavy foot: shown again after it was taken away it is the same one, not one twice as deep.
    const auto deep=[&] { double least=1e9; for (int k=-20;k<=20;++k) least=std::min(least,g->height(normalize(old+n*((k*.01+30)/R)),.004)); return least; }; const Vec there=normalize(old+n*(30/R));
    const double level=deep(); tracks->paw(there,0,false,1,1); const double once=deep(); tracks->unpaw(); check(deep()==level,"a print is taken away",deep()-level); tracks->paw(there,0,false,1,1);
    check(once<level-.01 && deep()==once,"a step shown again",deep()-once);
    if (!bad) std::printf("foot: ok, %.0f m, %.0f prints\n",whole,prints);
    return bad!=0;
}
