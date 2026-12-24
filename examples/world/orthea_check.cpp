// Checks of the way over the living ocean of Orthea: every stop is reached from every other without touching anything, a hand cannot push the camera
// into what stands there, and the field never promises more room than there is.
#include "Orthea.h"
#include <cstdio>
#include <random>
namespace o=genesis::world::orthea; using genesis::planet::Vec;
static int bad=0;
static void within(const char* what, double is, double low, double high) { if (!(is>=low && is<=high) && ++bad<20) std::printf("%s: %.4g, not %.4g to %.4g\n",what,is,low,high); }
int main() {
    o::Way w; w.enter(2600,0,-.4); double least=1e9, longest=0;
    for (int a=1;a<o::kStops;++a) for (int b=1;b<o::kStops;++b) if (a!=b) {
        w.set(o::Stop(a)); w.to(o::Stop(b)); double t=0; for (;w.going() && t<60;t+=1/60.) { w.step(1/60.); least=std::min(least,w.room(w.eye())); }
        const auto s=o::Way::seat(o::Stop(b)); within("at the stop",genesis::planet::length(w.eye()-s.at),0,40); within("stop",w.stop(),b,b); longest=std::max(longest,t);
    }
    std::printf("nearest thing on the way %.2f m, longest way %.1f s\n",least,longest); within("wall",least,1.5,1e3); within("time",longest,3,16);
    w.set(o::Columns); w.to(o::Away); for (int i=0;i<900 && !w.out();++i) w.step(1/60.); within("out",w.out(),1,1);
    std::mt19937 r(7); std::uniform_real_distribution<double> u(-1,1);
    for (int a=1;a<o::kStops;++a) { w.set(o::Stop(a)); for (int k=0;k<14;++k) { w.stroke(u(r),u(r),u(r)*.6-.2,k%4==0); w.look(u(r)*900,u(r)*300); for (int i=0;i<60;++i) { w.step(1/60.); within("hand",w.room(w.eye()),.3,1e5); } } within("side",std::hypot(w.eye().x,w.eye().z),0,o::Way::kSide+20); }
    // They grow, stand and sink back, and never jump.
    { o::Way q; double was=q.grown(), low=1, high=0, jump=0; for (int i=0;i<15000;++i) { q.step(1/60.); const double g=q.grown(); jump=std::max(jump,std::fabs(g-was)); low=std::min(low,g); high=std::max(high,g); was=g; } within("sunk",low,0,.001); within("grown",high,.999,1); within("jump",jump,0,.001); }
    // Spheres of the size the field names hold nothing.
    genesis::world::orthea::Field g; int n=0; const double at[][4]={{-1900,-2300,800,350},{-900,-4300,3500,700},{3900,-5200,800,1400},{0,0,110,900},{1500,-1900,1500,250}};
    for (int i=0;i<60000;++i) {
        const auto& c=at[i%5]; g.pWhen={float((u(r)+1)*300),float(std::min(1.,u(r)+1)),1,0}; const Vec p{c[0]+u(r)*c[2],(u(r)+1)*.5*c[3],c[1]+u(r)*(i%5==1 ? 500 : c[2])}; const double d=g.room({float(p.x),float(p.y),float(p.z)}); if (d<1) continue; ++n;
        const double a=u(r)*genesis::planet::kPi, h=u(r), k=std::sqrt(1-h*h); const Vec q=p+Vec{std::cos(a)*k,h,std::sin(a)*k}*(d*.98); within("room",g.room({float(q.x),float(q.y),float(q.z)}),-.5,1e9);
    }
    std::printf("%d places\n%s\n",n,bad ? "BAD" : "ok"); return bad ? 1 : 0;
}
