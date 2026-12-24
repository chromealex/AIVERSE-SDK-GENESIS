// Verenitsa, the city in the clouds of Eola (examples/world/SkytownPlan.h, docs/eola.md): the camera is led to every place without touching anything, nobody
// falls from a terrace, and what is drawn stays within what is called solid.
#include "../examples/world/SkytownForm.h"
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
    if (bad) { std::printf("%d faults\n",bad); return 1; } std::puts("fine"); return 0;
}
