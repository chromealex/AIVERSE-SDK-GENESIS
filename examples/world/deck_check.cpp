// Checks of the way through the Death Star: the camera goes to every stop and back out without touching a wall, and a hand cannot push it into one.
#include "Deck.h"
#include <cstdio>
#include <random>
using namespace genesis::world::deck;
static int bad=0;
static void fail(const char* what, double a=0, double b=0) { if (++bad<20) std::printf("%s %.4g %.4g\n",what,a,b); }
static void within(const char* what, double is, double low, double high) { if (!(is>=low && is<=high)) fail(what,is,low); }
// The rule of a field: no wall lies nearer than it says. Points are thrown into the free ball it promises.
template<class T> void honest(const char* name, float x0, float x1, float y0, float y1, float z) {
    T f; f.dRoom={1,.4f,0,0}; std::mt19937 r(3); std::uniform_real_distribution<float> u(0,1), g(-1,1); int lies=0, free=0; for (int i=0;i<400000;++i) {
        const vec3 p(x0+(x1-x0)*u(r),y0+(y1-y0)*u(r),z*g(r)); const float d=f.room(p); if (d<=0) continue; ++free; const float a=g(r), b=g(r), c=g(r), l=std::sqrt(a*a+b*b+c*c)+1e-6f, s=d*u(r); if (f.room(vec3(p.x+a/l*s,p.y+b/l*s,p.z+c/l*s))<-.002f) ++lies; }
    std::printf("%s: %d points in the open, %d lies\n",name,free,lies); if (lies || free<1000) fail(name,lies,free);
}
int main() {
    honest<Ward>("cells",-1,78,0,4,6); honest<Ward>("press",58,75,-18,2,19); honest<Well>("chasm",-1,55,-20,20,15); honest<Well>("column",50,96,-30,30,22); honest<Dock>("great hangar",0,268,0,46,70); honest<Bay>("small hangar",0,58,0,13,17); honest<Council>("council",-1,33,0,5.5,9); honest<Duct>("port",-8,132,-2,13,9);
    constexpr double kDown=78990; Way w; w.enter({-90,11,0},0,0,kDown); within("the middle",w.middle(),kDown-13,kDown+13);
    const auto trip=[&](Stop s, double most) {
        w.to(s); double t=0, close=1e9, turn=0; auto head=w.axes();
        for (;w.going() && !w.out() && t<200;t+=1/60.) { const int level=w.level(); w.step(1/60.); if (w.eye().x>1 || !w.opening().wide) close=std::min(close,w.room(w.eye())); const auto a=w.axes(); if (level==w.level()) turn=std::max(turn,genesis::planet::length(a.back-head.back)); head=a; if (!std::isfinite(w.eye().x+w.eye().y+w.eye().z)) { fail("lost"); return; } }
        std::printf("stop %d in %.1f s, nearest wall %.2f, fastest turn %.3f\n",int(s),t,close,turn); within("time",t,.5,most); within("wall",close,.3,1e9); within("turn a frame",turn,0,.045); if (s!=Mouth && w.stop()!=s) fail("stop",w.stop(),s);
    };
    trip(Hangar,40); trip(Corridor,40); trip(Shaft,40); trip(Reactor,70); trip(Hangar,90); trip(Reactor,90); trip(Shaft,70); trip(Prison,45); trip(Rubbish,30); trip(Abyss,50); trip(Tractor,30); trip(GreatHangar,50); trip(SmallHangar,40); trip(Meeting,40); trip(Shaft,40); trip(Rubbish,50); trip(Mouth,90); if (!w.out() || w.level()) fail("not out");
    for (const int level:{3,4,6}) { w.enter({-90,level==6 ? 1. : 10.,0},0,0,kDown,level); trip(level==3 ? GreatHangar : level==4 ? SmallHangar : Port,60); trip(Mouth,40); if (!w.out() || w.level()!=level) fail("not out of level",level); }
    // From the port straight to the reactor and back, and on from there: the two tubes are one, no leap where one goes over into the other.
    w.enter({-90,1,0},0,0,kDown,6); trip(Reactor,120); if (w.level()) fail("the port does not reach the reactor",w.level()); trip(Port,120); if (w.level()!=6) fail("not back in the port",w.level()); trip(Prison,120); trip(Port,120);
    // Another goal in the middle of a ride: the lift comes to rest first. A level that is not ready holds it.
    w.enter({-90,11,0},0,0,kDown); w.set(Corridor); w.to(Prison); while (w.state().z<.5) w.step(1/60.); w.wait(true); for (int i=0;i<600;++i) w.step(1/60.); if (w.level()!=0 || w.state().x>0) fail("the lift did not wait",w.level(),w.state().x); w.wait(false); w.to(Tractor); { double t=0; for (;w.going() && t<90;t+=1/60.) w.step(1/60.); if (w.stop()!=Tractor) fail("another goal",w.stop()); }
    std::mt19937 r(7); std::uniform_real_distribution<double> u(-1,1);
    for (const Stop s:{Hangar,Corridor,Shaft,Reactor,Prison,Rubbish,Abyss,Tractor,GreatHangar,SmallHangar,Meeting,Port}) {
        w.enter({-90,11,0},0,0,kDown); w.set(s); within("at the stop",w.room(w.eye()),.4,1e3);
        for (int k=0;k<80;++k) { w.stroke(u(r),u(r),u(r)*.6,k%5==0); w.look(u(r)*900,u(r)*300); for (int i=0;i<60;++i) { w.step(1/60.); const double d=w.room(w.eye()); if (d<.05) fail("in the wall",d,w.level()*1000+w.eye().x); if (w.opening().wide && w.eye().x<-70) break; } }
        w.stroke(0,0,0,false); w.to(Mouth); double t=0; for (;t<300 && !w.out();t+=1/30.) { w.step(1/30.); } if (!w.out()) fail("no way home from",w.eye().y,w.eye().x);
    }
    // The wheel leads to the wall under the pointer, which stays under it, and back again.
    for (const Stop s:{Hangar,GreatHangar,Prison,Meeting}) for (const genesis::planet::Vec by:{genesis::planet::Vec{0,0,1},{.3,-.1,1},{-.35,.12,1},{.1,-.25,1}}) {
        w.enter({-90,11,0},0,0,kDown); w.set(s); const auto n=genesis::planet::normalize(by); const auto room=[&](genesis::planet::Vec p) { return w.room(p); }; const auto t=w.axes(); const auto d=t.right*n.x+t.up*n.y+t.back*-n.z, from=w.eye(); const double far=genesis::world::Reach::sight(from,d,Way::kBody,room); const auto goal=from+d*far;
        for (int k=0;k<600;++k) { if (k<400 && k%6==0) w.wheel(-.16,by); w.step(1/60.); const auto to=goal-w.eye(); if (far<139 && genesis::planet::length(to)>1.5 && genesis::planet::dot(genesis::planet::normalize(to),d)<.9998 && w.room(w.eye())>.6) { fail("the wall under the pointer moved",k,s); break; } }
        const double left=genesis::planet::length(goal-w.eye()); if (far<139 && left>.5) fail("not come to the wall",left,s); if (far>=139) continue; for (int k=0;k<200;++k) { if (k<120 && k%6==0) w.wheel(.16,by); w.step(1/60.); } if (genesis::planet::length(goal-w.eye())<left+.5) fail("not back from the wall",left,s);
    }
    std::printf(bad ? "%d errors\n" : "ok\n",bad); return bad ? 1 : 0;
}
