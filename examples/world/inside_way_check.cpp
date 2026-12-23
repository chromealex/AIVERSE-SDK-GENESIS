// Checks of the way into an icy moon: the camera never touches a wall, comes to every stop and back out, and the numbers told beside it are right.
#include "Inside.h"
#include <cstdio>
#include <random>
using namespace genesis::world::inside;
static int bad=0;
static void fail(const char* what, double a=0, double b=0) { if (++bad<20) std::printf("%s %.4g %.4g\n",what,a,b); }
static void within(const char* what, double is, double low, double high) { if (!(is>=low && is<=high)) fail(what,is,low); }
int main() {
    for (const auto& m:kMoons) {
        std::printf("%s: water at %.0f m, bed at %.0f m\n",m.id,m.table(),m.bed());
        Way w; w.enter(m,30,.4,-.5);
        const auto trip=[&](Stop s, double most) {
            w.to(s); double t=0, close=1e9, turn=0; Vec was=w.eye(); Way::Turn head=w.axes();
            for (;w.going() && !w.out() && t<200;t+=1/60.) { w.step(1/60.); const Vec e=w.eye(); if (e.y<0) close=std::min(close,w.room(e)); const auto a=w.axes(); turn=std::max(turn,genesis::planet::length(a.back-head.back)); head=a;
                if (!std::isfinite(e.x+e.y+e.z)) { fail("lost"); return; } was=e; }
            std::printf("  stop %d in %.1f s, nearest wall %.2f, fastest turn %.3f\n",int(s),t,close,turn); within("time",t,1,most); within("wall",close,.15,1e9); within("turn a frame",turn,0,.045);
        };
        trip(Table,30); trip(Ceiling,40); trip(Bed,60); { const auto r=w.reading(); within("bed under the eye",r.bed,1,20); within("pressure at the bed, MPa",r.pressure/1e6,m.id[1]=='n' ? 6 : 100,m.id[1]=='n' ? 7 : 200); }
        trip(Ceiling,60); trip(Table,40); trip(Mouth,40); if (!w.out()) fail("not out");
        // A swimmer who pushes at random for minutes stays out of the ice and the rock.
        std::mt19937 r(7); std::uniform_real_distribution<double> u(-1,1);
        for (const Stop s:{Table,Ceiling,Bed}) {
            w.enter(m,30,0,0); w.to(s); for (int i=0;i<20000 && w.going();++i) w.step(1/60.);
            for (int k=0;k<60;++k) { w.stroke(u(r),u(r),u(r)*.6,k%5==0); w.look(u(r)*900,u(r)*300); for (int i=0;i<60;++i) { w.step(1/60.); if (w.going()) break; const double d=w.room(w.eye()); if (d<.05) fail("in the wall",d,w.eye().y); } if (w.going()) break; }
            // From wherever that was, home again.
            w.stroke(0,0,0,false); w.to(Mouth); double t=0; for (;t<300 && !w.out();t+=1/30.) w.step(1/30.); if (!w.out()) fail("no way home from",w.eye().y,w.eye().x);
        }
    }
    // Known numbers. Fast travel hides detail, slow travel never does.
    const Moon& e=*moon("enceladus"); within("water table, m",-e.table(),400,700); if (moon("mimas")) fail("no such way");
    { Way w; w.enter(e,30,0,0); w.to(Bed); double most=0; for (int i=0;i<9000 && w.going();++i) { w.step(1/60.); most=std::max(most,w.rush()); } within("rush on the way",most,.95,1); for (int i=0;i<200;++i) w.step(1/60.); within("rush at rest",w.rush(),0,.001); }
    std::printf(bad ? "%d errors\n" : "ok\n",bad); return bad ? 1 : 0;
}
