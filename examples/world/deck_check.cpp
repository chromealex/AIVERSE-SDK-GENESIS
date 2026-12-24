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
struct Hall : Core { Hall() { dPlan={2,0,0,0}; } };
int main() {
    honest<Front>("hangar",-8,76,-17,22,33); honest<Front>("its left side",2,70,0,8,33); honest<Front>("ship and men",5,44,0,9,20); honest<Front>("hall and way to the lift",70,133,-2,8,8); honest<Front>("stairs",69,82,0,17,31.5f); honest<Front>("control room",65,79,11,18,17); honest<Front>("back of the hangar",49,76,0,14,30); honest<Core>("shaft of the reactor",260,400,-5,13,9); honest<Hall>("hall of the reactor",0,16000,-8000,8000,8000); honest<Hall>("its gate",-30,70,-60,60,40); honest<Hall>("its lift",10,60,-2,14,13); honest<Gun>("post of the great gun",-1,18,0,3.7,6.6); honest<Gun>("shaft of the beam",14,67,-25,27,60); honest<Gun>("platforms",16,24,-1,3,9); honest<Ward>("cells",-1,78,0,4,6); honest<Ward>("press",58,75,-18,2,19); honest<Well>("row of lifts",-6,46,-40,40,46); honest<Well>("chasm",60,90,-20,20,60); honest<Well>("bridge",46,110,-4,6,46); honest<Well>("column",102,148,-30,30,60); honest<Dock>("great hangar",0,268,0,46,70); honest<Bay>("small hangar",0,58,0,13,17); honest<Command>("council",-1,33,0,5.5,9); honest<Command>("bridge",31,58,-1.6,7,11.2); honest<Duct>("port",-8,132,-2,13,9);
    // The press: its long walls come together, the ends stand still.
    { const auto free=[](float near_, float x, float z) { Ward f; f.dRoom={0,near_,0,0}; return f.room(vec3(x,-12.6f,z)); }; for (const float n:{0.f,.5f,1.f}) {
        if (free(n,61.5f,15)<.1f || free(n,72.9f,15)<.1f || free(n,60.6f,15)>0) fail("an end of the press moved",n); if (free(n,67.2f,15)<1) fail("no room in the press",n); }
      for (const float s:{-1.f,1.f}) if (free(0,65.6f,15+s*3)<.1f || free(1,65.6f,15+s*3)>0) fail("a long wall of the press stands",s); }
    constexpr double kDown=78990; Way w; w.enter({-90,11,0},0,0,kDown); within("the middle",w.middle(),kDown-13,kDown+13);
    const auto trip=[&](Stop s, double most) {
        w.to(s); double t=0, close=1e9, turn=0; auto head=w.axes();
        for (;w.going() && !w.out() && t<200;t+=1/60.) { const int level=w.level(); w.step(1/60.); if (w.eye().x>1 || !w.opening().wide) close=std::min(close,w.room(w.eye())); const auto a=w.axes(); if (level==w.level()) turn=std::max(turn,genesis::planet::length(a.back-head.back)); head=a; if (!std::isfinite(w.eye().x+w.eye().y+w.eye().z)) { fail("lost"); return; } }
        std::printf("stop %d in %.1f s, nearest wall %.2f, fastest turn %.3f\n",int(s),t,close,turn); within("time",t,.5,most); within("wall",close,.3,1e9); within("turn a frame",turn,0,.045); if (s!=Mouth && w.stop()!=s) fail("stop",w.stop(),s);
    };
    trip(Hangar,40); trip(Duel,40); trip(Booth,40); trip(Reactor,90); trip(Hangar,90); trip(Reactor,90); trip(Prison,45); trip(Rubbish,30); trip(Towers,50); trip(Abyss,50); trip(Tractor,30); trip(GreatHangar,50); trip(SmallHangar,40); trip(Meeting,40); trip(Bridge,30); trip(Gunnery,45); trip(Barrel,30); trip(Duel,40); trip(Rubbish,50); trip(Mouth,90); if (!w.out() || w.level()) fail("not out");
    for (const int level:{3,4,6}) { w.enter({-90,level==6 ? 1. : 10.,0},0,0,kDown,level); trip(level==3 ? GreatHangar : level==4 ? SmallHangar : Port,60); trip(Mouth,40); if (!w.out() || w.level()!=level) fail("not out of level",level); }
    // From the port straight to the reactor and back, and on from there: the two tubes are one, no leap where one goes over into the other.
    w.enter({-90,1,0},0,0,kDown,6); trip(Reactor,120); if (w.level()!=kCore) fail("the port does not reach the reactor",w.level()); trip(Port,120); if (w.level()!=kDuct) fail("not back in the port",w.level()); trip(Prison,120); trip(Port,120);
    // Another goal in the middle of a ride: the lift comes to rest first. A level that is not ready holds it.
    w.enter({-90,11,0},0,0,kDown); w.set(Duel); w.to(Prison); while (w.state().z<.5) w.step(1/60.); w.wait(true); for (int i=0;i<600;++i) w.step(1/60.); if (w.level()!=0 || w.state().x>0) fail("the lift did not wait",w.level(),w.state().x); w.wait(false); w.to(Tractor); { double t=0; for (;w.going() && t<90;t+=1/60.) w.step(1/60.); if (w.stop()!=Tractor) fail("another goal",w.stop()); }
    std::mt19937 r(7); std::uniform_real_distribution<double> u(-1,1);
    for (int i=Hangar;i<kStops;++i) if (const Stop s=Stop(i);nodeOf(s)>=0) {
        w.enter({-90,11,0},0,0,kDown); w.set(s); within("at the stop",w.room(w.eye()),.4,1e3);
        for (int k=0;k<80;++k) { w.stroke(u(r),u(r),u(r)*.6,k%5==0); w.look(u(r)*900,u(r)*300); for (int i=0;i<60;++i) { w.step(1/60.); const double d=w.room(w.eye()); if (d<.05) fail("in the wall",d,w.level()*1000+w.eye().x); if (w.opening().wide && w.eye().x<-70) break; } }
        w.stroke(0,0,0,false); w.to(Mouth); double t=0; for (;t<300 && !w.out();t+=1/30.) { w.step(1/30.); } if (!w.out()) fail("no way home from",w.eye().y,w.eye().x);
    }
    std::printf(bad ? "%d errors\n" : "ok\n",bad); return bad ? 1 : 0;
}
