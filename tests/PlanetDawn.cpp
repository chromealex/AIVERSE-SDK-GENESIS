// Orthros (examples/planet/DawnFront.h, Razors.h, examples/world/RefugeForm.h): its wall of dawn walks with the star, its ridges have no step on which a mesh
// would stand in teeth, and its refuge is shut before the wall is there.
#include "../examples/planet/DawnFront.h"
#include "../examples/planet/Razors.h"
#include "../examples/world/RefugeForm.h"
#include <cstdio>

using namespace genesis::planet;

namespace {
int failed=0;
void check(bool good, const char* what, double got) { std::printf("%s %s: %g\n",good ? "ok  " : "FAIL",what,got); failed+=!good; }
/// A bare ball under the ridges.
struct Ball final : Surface {
    double radius() const override { return 5.7339e6; }
    double height(Vec, double) const override { return 0; }
    double sea() const override { return -1e9; }
    void fill(const Tile&, int n, double* h, Cover*) const override { std::fill(h,h+(n+3)*(n+3),0.); }
};
}

int main() {
    const double R=5.7339e6, day=52*3600; DawnFront w; w.tall=3200;
    // The star goes west over a planet that turns to the east. Its foot is where the wait says, at the hour it says, at every latitude.
    double worst=0, speed=0; int waits=0;
    for (const double lat:{-70.,-30.,0.,45.,80.44}) for (double t=0;t<day;t+=day/37) {
        const Vec d=direction(lat,20); const auto star=[&](double s) { return direction(0,-s/day*360); }; const double left=w.wait(d,star(t),R,day);
        check(left>=-.11*day && left<=day,"the wait lies within a day",left/day); const auto p=w.at(d,star(t+left),R); worst=std::max(worst,std::fabs(w.inside(d,star(t+left),R))); check(p.morning>.99,"it comes in the morning",p.morning); ++waits;
        speed=std::max(speed,std::fabs(w.at(d,star(t+left+30),R).in-w.at(d,star(t+left-30),R).in)/60*3.6);
    }
    check(worst<400,"metres from the foot when the wait is over",worst); check(speed>680 && speed<700,"km/h at the equator",speed);
    check(w.wait(direction(90,0),direction(0,0),R,day)>1e17,"no wall at the very pole",1);
    check(w.share(direction(0,20),2,direction(0,20+90.56),R)>.5,"the ash is thick in the wall",w.share(direction(0,20),2,direction(0,20+90.56),R)); check(w.share(direction(0,20),2,direction(0,20-89),R)==0,"none in the evening",0);

    // Along lines the height is halved down to a millimetre wherever it is steep: a step would stay steep for ever.
    const Razors ridges(std::make_unique<Ball>(),640,77); double steepest=0, highest=-1e9, lowest=1e9;
    for (int line=0;line<240;++line) {
        const Vec a=direction(-60+line*.51,line*37.7), b=normalize(cross(a,direction(10+line,line*11))); double before=0;
        for (int i=0;i<=400;++i) {
            const double s=i*5.; const auto at=[&](double m) { return ridges.height(normalize(a*R+b*m),.05); }; const double h=at(s); highest=std::max(highest,h); lowest=std::min(lowest,h);
            if (i && std::fabs(h-before)>6) { double lo=s-5, hi=s, hl=before, hh=h; for (int k=0;k<13;++k) { const double m=(lo+hi)/2, hm=at(m); if (std::fabs(hm-hl)>std::fabs(hh-hm)) { hi=m; hh=hm; } else { lo=m; hl=hm; } } steepest=std::max(steepest,std::fabs(hh-hl)); }
            before=h;
        }
    }
    check(steepest<.05,"no step: metres over a millimetre",steepest); check(highest>400 && highest<1500,"the highest ridge, m",highest); check(lowest>-200,"the lowest place, m",lowest);
    // A coarse mesh sees the same land, blunter: nothing stands on single points.
    double off=0; for (int i=0;i<4000;++i) { const Vec d=direction(-80+i*.04,i*7.3); off=std::max(off,std::fabs(ridges.height(d,40)-ridges.height(d,20))); } check(off<140,"what one finer level moves, m",off);
    // The refuge: whole forms, a gate that is shut before the wall is there and by day, a hall one can stand in behind rock.
    namespace refuge=genesis::world::refuge; using P=genesis::world::camp::V; long wild=0, points=0;
    for (const auto& m:{refuge::rock(),refuge::works(),refuge::leaf(1),refuge::leaf(-1)}) { for (const auto& p:m.points) { ++points; if (!(std::fabs(p.x)+std::fabs(p.y)+std::fabs(p.z)<300)) ++wild; } for (const auto n:m.index) if (n>=m.points.size()) ++wild; }
    check(points>60000 && !wild,"points of the refuge out of place",double(wild));
    double most=0; for (double t=0;t<3600;t+=1) most=std::max(most,std::fabs(refuge::open(t+1,false)-refuge::open(t,false)));
    check(refuge::open(3600,false)==1 && refuge::open(400,false)==0 && refuge::open(-50,false)==0 && refuge::open(1e9,true)==0,"gate open an hour before the wall",refuge::open(3600,false)); check(most<.1,"most the gate moves in a second",most);
    const bool stands=!refuge::solid(P{0,40,2},0) && !refuge::solid(P{0,-20,2},0) && !refuge::solid(P{0,refuge::kGateY,2},1) && refuge::solid(P{0,refuge::kGateY,2},0) && refuge::solid(P{17,40,3},1); check(stands,"hall and gate stand where the camera feels them",stands);
    std::printf("%d waits, %d failed\n",waits,failed); return failed ? 1 : 0;
}
