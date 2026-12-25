// Verenitsa, the city in the clouds of Eola (examples/world/SkytownPlan.h, docs/eola.md): the camera is led to every place without touching anything, nobody
// falls from a terrace, and what is drawn stays within what is called solid.
#include "../examples/world/SkytownForm.h"
#include "../examples/world/Course.h"
#include "../examples/world/Dive.h"
#include <cstdio>
#include <cstdlib>
using namespace genesis::world::skytown;

static int bad=0;
static void check(bool ok, const char* what, double a=0, double b=0, double c=0) { if (!ok) { std::printf("FAIL %s %.2f %.2f %.2f\n",what,a,b,c); ++bad; } }

int main() {
    for (int s=0;s<kStops;++s) { const V p=Ride::place(s); check(solid(p)>.35,"stop in a wall",s,solid(p)); }
    // From every stop to every other; a hand's width stays free all the way, and nobody waits for minutes.
    for (int a=0;a<kStops;++a) for (int b=0;b<kStops;++b) if (a!=b) {
        Ride r; r.start(Ride::place(a),Ride::sight(a),b); double t=0, least=1e9, turn=0; V look=r.look(), where{}; while (r.on() && t<400) { r.step(1/30.); t+=1/30.; const double g=solid(r.eye()); if (g<least) { least=g; where=r.eye(); } turn=std::max(turn,std::acos(std::min(1.,genesis::world::camp::dot(look,r.look())))*30); look=r.look(); }
        check(!r.on() && t<100,"the way takes too long",a,b,t); check(least>.3,"the way touches something",a,b,least); if (least<=.3) std::printf("   at %.1f %.1f %.1f\n",where.x,where.y,where.z); check(hyp(r.eye()-Ride::place(b))<.05,"arrives",a,b); check(turn<1.1,"the head turns too fast",a,b,turn);
        if (a==0) std::printf("stop %d in %.0f s, nearest %.2f m\n",b,t,least); }
    // On foot, straight on in every direction from the terraces, the bridge and the moorings: always a floor under the feet, never in a wall.
    for (const int s:{int(Terrace),int(Market),int(Crossing),int(Moorings),int(Hall),int(Workshop)}) for (int k=0;k<24;++k) { V p=Ride::place(s); const double t=2*kPi*k/24; p.z=floorUnder(p)+kEye; V was=p;
        for (int i=0;i<4000;++i) { V q=clear(stride(p,p+V{std::cos(t)*.05,std::sin(t)*.05,0})); if (floorUnder({q.x,q.y,p.z})<-1e8) { check(false,"fell",s,k,i); break; } q.z=floorUnder({q.x,q.y,p.z})+kEye; p=q; check(solid(p)>-.01 || bad>20,"walks in a wall",s,k,solid(p)); }
        check(hyp(p-was)>.5 || s==Workshop || s==Crossing || s==Moorings,"cannot walk",s,k,hyp(p-was)); }
    // The nearest solid is never farther than a point that is drawn. Leaves, lamps, cloth and rails give way.
    int over=0, seen=0; for (int n=0;n<kHulls;++n) { const auto m=hull(n,true); for (std::size_t i=0;i<m.points.size();i+=7) { const auto& q=m.points[i]; const int stuff=q.n[3]; if (stuff!=kSkin && stuff!=kWall) continue; ++seen; if (solid({q.x,q.y,q.z})>1.2) ++over; } std::printf("hull %d: %zu triangles near, %zu far\n",n,m.index.size()/3,hull(n,false).index.size()/3); }
    check(over<seen/200,"drawn beyond what is solid",over,seen); std::printf("links %zu triangles\n",links().index.size()/3);
    // The flight to the city ends with the eye at the very place, though the planet is flat at its poles and the camera's foot sinks as it comes near.
    { using namespace genesis::world; const double R=9.7*6371e3; const auto over=[&](Vec p, double far) { const double r=length(p); const Vec d=p*(1/r); const double y=d.y/.93; return r-R/std::sqrt(d.x*d.x+y*y+d.z*d.z)+3e5*std::max(0.,1-std::log(far/100)/std::log(2e4)); };
      const Vec up=normalize(Vec{.5,.087,-.86}), east=normalize(cross(Vec{0,1,0},up)), north=cross(up,east), flat=normalize(north+east*.8), eye=up*(R-2090-2*R*.0005), look=normalize(flat*.9886-up*.1504); const Spot s=spotOf(eye,look,100.,2e6,over);
      const Vec foot=s.direction, e=normalize(cross(Vec{0,1,0},foot)), n=cross(foot,e), at=foot*length(eye+look*s.distance)+(foot*std::cos(s.tilt)-(n*std::cos(s.heading)+e*std::sin(s.heading))*std::sin(s.tilt))*s.distance;
      check(length(at-eye)<.1 && std::fabs(over(eye+look*s.distance,s.distance))<1,"the flight ends elsewhere",length(at-eye),over(eye+look*s.distance,s.distance),s.distance); }
    // Down to a place from high over it the eyes stay ahead: never steeper than thirty degrees.
    { const V o=Ride::place(Out); Ride r; r.start(o+V{-227,-200,1150},Ride::sight(Out),Out); double low=0, t=0; while (r.on() && t<200) { r.step(.05); t+=.05; low=std::min(low,r.look().z); } check(!r.on() && low>-.5,"looks at its feet",low,t); }
    // No hand on it: two minutes later the camera is where it was, however long a picture takes.
    for (const int s:{int(Out),int(Front),int(Under),int(Moorings)}) for (const double dt:{1/60.,1.,8.}) for (const bool led:{true,false}) { const double R=6.2e7; genesis::world::Dive d; const V p=Ride::place(s); d.start(0,{0,0,1},p.z-2150,0,0,false,-1e9); if (led) d.lead(p.z-2150); d.beside(solid(p));
        for (double t=0;t<120;t+=dt) d.step(std::min(dt,.1),R,[](auto) { return -1e9; }); check(std::fabs(d.height()-(p.z-2150))<1e-3,"sinks by itself",s,dt,d.height()-(p.z-2150)); }
    if (bad) { std::printf("%d faults\n",bad); return 1; } std::puts("fine"); return 0;
}
