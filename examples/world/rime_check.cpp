// Checks of the way through the place on Mann: the camera goes to every stop and back without touching a wall, and a hand cannot push it into one.
#include "Rime.h"
#include <cstdio>
#include <random>
using namespace genesis::world::rime;
static int bad=0;
static void fail(const char* what, double a=0, double b=0) { if (++bad<20) std::printf("%s %.4g %.4g\n",what,a,b); }
static void within(const char* what, double is, double low, double high) { if (!(is>=low && is<=high)) fail(what,is,low); }
int main() {
    Way w; w.enter(); double near=1e9; Vec at{}; for (double s=0;s<w.length();s+=2) { const Vec p=w.track(s); const double d=Way::room(p); if (d<near) { near=d; at=p; } }
    std::printf("way %.0f m, nearest wall %.2f at %.0f %.0f %.0f\n",w.length(),near,at.x,at.y,at.z); within("wall beside the way",near,2,1e3);
    const auto trip=[&](Stop s, double most) {
        w.to(s); double t=0, close=1e9, turn=0; auto head=w.axes(); for (;w.going() && !w.out() && t<200;t+=1/60.) { w.step(1/60.); close=std::min(close,Way::room(w.eye())); const auto a=w.axes(); turn=std::max(turn,genesis::planet::length(a.back-head.back)); head=a; }
        std::printf("stop %d in %.1f s, nearest wall %.2f, fastest turn %.3f\n",int(s),t,close,turn); within("time",t,.5,most); within("wall",close,1,1e3); within("turn a frame",turn,0,.03); if (s!=Away && w.going()) fail("not there");
    };
    // One comes in seeing clearly: a white picture for four seconds stood here once. One leaves through the mist, which closes and opens without a jump.
    w.enter(); w.to(Glacier); double thick=0, jump=0, blind=0, was=w.mist(); for (int i=0;i<600;++i) { w.step(1/60.); thick=std::max(thick,w.mist()); } within("mist on the way in",thick,0,.01);
    w.to(Away); for (int i=0;i<12000 && !w.out();++i) { w.step(1/60.); jump=std::max(jump,std::fabs(w.mist()-was)); was=w.mist(); blind+=was>.8 ? 1/60. : 0; } within("mist on the way out",w.mist(),.99,1); within("seconds of white on the way out",blind,0,.8); within("mist a frame",jump,0,.05); w.enter();
    trip(Glacier,40); trip(Cloud,40); trip(Pit,50); trip(Hollow,60); trip(Brine,60); trip(Deep,60); trip(Pit,90); trip(Brine,70); trip(Deep,60); trip(Away,170); if (!w.out()) fail("not out");
    std::mt19937 r(7); std::uniform_real_distribution<double> u(-1,1);
    for (const Stop s:{Glacier,Cloud,Pit,Hollow,Brine,Deep}) {
        w.enter(); w.set(s); within("at the stop",Way::room(w.eye()),2,1e3); std::printf("stop %d at %.0f %.0f %.0f heading %.2f %.2f\n",int(s),w.eye().x,w.eye().y,w.eye().z,w.heading(),w.pitch());
        for (int k=0;k<40;++k) { w.stroke(u(r),u(r),u(r)*.6,k%5==0); w.look(u(r)*900,u(r)*300); for (int i=0;i<60;++i) { w.step(1/60.); const double d=Way::room(w.eye()); if (d<.1) fail("in the wall",d,int(s)); } }
    }
    // Anywhere on the planet: free of walls, the same each time, another place beside it; up into the mist and out; a stop from there by way of the mist.
    int same=0; for (int i=0;i<400;++i) {
        const double lat=u(r)*89, lon=u(r)*180, R=5135030, high=20+u(r)*u(r)*1500; Way a, b; a.enter(lat,lon,R,high,1,-.3); b.enter(lat,lon,R,high,1,-.3); within("mist where one comes in",a.mist(),0,.35); if (Way::room(a.eye())<Way::kBody) fail("in a wall at",lat,lon); if (genesis::planet::length(a.eye()-b.eye())>0) fail("not the same place",lat,lon);
        if (std::fabs(a.eye().x)>8000 || std::fabs(a.eye().z)>700) fail("far off",a.eye().x,a.eye().z); b.enter(lat+.08,lon,R,high,1,-.3); same+=genesis::planet::length(a.eye()-b.eye())<300;
        if (i%40) continue; for (int k=0;k<240;++k) { a.stroke(1,0,-.4,true); a.step(1/60.); if (Way::room(a.eye())<.1) fail("in the wall",lat,lon); } const auto [x,z]=a.gone(); if (std::hypot(x,z)<5) fail("not moved",x,z); a.stroke(0,0,0,false);
        if (i%80) { a.to(Away); double t=0; for (;t<40 && !a.out();t+=1/60.) a.step(1/60.); if (!a.out() || a.mist()<.99) fail("no way up",t,a.mist()); } else { a.to(Glacier); double t=0; for (;t<60 && (a.free() || a.going());t+=1/60.) a.step(1/60.); if (a.free() || a.stop()!=Glacier) fail("no way to the stop",t,a.stop()); }
    }
    if (same>25) fail("neighbours alike",same);
    std::printf(bad ? "%d errors\n" : "ok\n",bad); return bad ? 1 : 0;
}
