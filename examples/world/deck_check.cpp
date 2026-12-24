// Checks of the way through the Death Star: the camera goes to every stop and back out without touching a wall, and a hand cannot push it into one.
#include "Deck.h"
#include <cstdio>
#include <random>
using namespace genesis::world::deck;
static int bad=0;
static void fail(const char* what, double a=0, double b=0) { if (++bad<20) std::printf("%s %.4g %.4g\n",what,a,b); }
static void within(const char* what, double is, double low, double high) { if (!(is>=low && is<=high)) fail(what,is,low); }
int main() {
    constexpr double kDown=78990; Way w; w.enter({-90,11,0},0,0,kDown); within("the middle",w.middle(),kDown-13,kDown+13);
    double l=w.stopAt(Reactor), near=1e9; Vec at{}; for (double s=95;s<l;s+=s<420 || s>l-1300 ? .25 : 37) { const Vec p=w.track(s); const double d=w.room(p); if (d<near) { near=d; at=p; } } std::printf("nearest wall to the way %.2f at %.1f %.1f %.1f\n",near,at.x,at.y,at.z); within("way",near,.6,99);
    const auto trip=[&](Stop s, double most) {
        w.to(s); double t=0, close=1e9, turn=0; auto head=w.axes();
        for (;w.going() && !w.out() && t<200;t+=1/60.) { w.step(1/60.); if (w.eye().x>1) close=std::min(close,w.room(w.eye())); const auto a=w.axes(); turn=std::max(turn,genesis::planet::length(a.back-head.back)); head=a; if (!std::isfinite(w.eye().x+w.eye().y+w.eye().z)) { fail("lost"); return; } }
        std::printf("stop %d in %.1f s, nearest wall %.2f, fastest turn %.3f\n",int(s),t,close,turn); within("time",t,.5,most); within("wall",close,.3,1e9); within("turn a frame",turn,0,.045); if (s!=Mouth && w.stop()!=s) fail("stop",w.stop(),s);
    };
    trip(Hangar,40); trip(Corridor,40); trip(Shaft,40); trip(Reactor,70); trip(Hangar,90); trip(Reactor,90); trip(Shaft,70); trip(Mouth,60); if (!w.out()) fail("not out");
    std::mt19937 r(7); std::uniform_real_distribution<double> u(-1,1);
    for (const Stop s:{Hangar,Corridor,Shaft,Reactor}) {
        w.enter({-90,11,0},0,0,kDown); w.set(s); within("at the stop",w.room(w.eye()),.5,1e3);
        for (int k=0;k<80;++k) { w.stroke(u(r),u(r),u(r)*.6,k%5==0); w.look(u(r)*900,u(r)*300); for (int i=0;i<60;++i) { w.step(1/60.); const double d=w.room(w.eye()); if (d<.05) fail("in the wall",d,w.eye().x); if (w.eye().x<-70) break; } }
        w.stroke(0,0,0,false); w.to(Mouth); double t=0; for (;t<300 && !w.out();t+=1/30.) { w.step(1/30.); } if (!w.out()) fail("no way home from",w.eye().y,w.eye().x);
    }
    std::printf(bad ? "%d errors\n" : "ok\n",bad); return bad ? 1 : 0;
}
