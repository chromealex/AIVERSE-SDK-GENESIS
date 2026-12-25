// From which side somebody is seen whole (examples/world/Prospect.h), on grounds with a slope at every side in turn, and the camera that goes there (Course::face).
#include "Course.h"
#include "Prospect.h"
#include <chrono>
#include <cstdio>
#include <functional>
using namespace genesis::world;
namespace planet=genesis::planet; using planet::Vec;

static int bad=0;
static void check(bool ok, const char* what, double a=0, double b=0) { if(!ok) { std::printf("failed: %s (%g, %g)\n",what,a,b); ++bad; } }

int main() {
    constexpr double R=6e6, rad=planet::kPi/180; const Vec up=planet::normalize(Vec{.5,.3,-.7}), e=planet::normalize(planet::cross({0,1,0},up)), n=planet::cross(up,e);
    // Ground told by metres to the east and north of the place; `height` as World.cpp gives it.
    using Land=std::function<double(double,double)>;
    const auto over=[&](const Land& l) { return [&,l](Vec d, double& h) { h=l(planet::dot(d,e)*R,planet::dot(d,n)*R); return true; }; };
    const auto off=[](double a) { return std::fabs(course::wrap(a)); };
    for(const double tilt:{80.,88.}) for(int asked=0;asked<360;asked+=20) {
        const Prospect p{up,29,tilt*rad,asked*rad,6.5,8};
        const auto flat=p.best(R,over([](double, double) { return 120.; })); check(off(flat.heading-p.heading)<1e-9 && flat.tilt==p.tilt && flat.cost<.2,"over a plain the side asked for stays",asked,flat.cost);
        // Hills farther off are a view, not a hindrance.
        const auto hills=p.best(R,over([](double x, double y) { return std::hypot(x,y)>250 ? 25. : 0.; })); check(off(hills.heading-p.heading)<1e-9,"a far horizon turns nobody",asked);
        // A wall of a hundred metres at one side of the place, 12 m from it: whoever would stand in it or behind it goes elsewhere, and is not brought farther round than needed.
        for(int at=0;at<360;at+=30) { const double s=std::sin(at*rad), c=std::cos(at*rad); const Land wall=[=](double x, double y) { return std::clamp((x*s+y*c-12)*3,0.,100.); };
            const auto b=p.best(R,over(wall));
            check(p.cost(R,b.heading,b.tilt,over(wall))<.75,"beside a wall there is a free side",asked,at);
            if(off(p.heading-(at+90)*rad)<1*rad) check(off(b.heading-p.heading)<100*rad,"no farther round than needed",asked,at); }
        // The slope of the picture that was sent in: beside the way from the eye to the animal, over the left third.
        { const double h=p.heading; const Land left=[=](double x, double y) { const double a=x*std::sin(h)+y*std::cos(h), r=x*std::cos(h)-y*std::sin(h); return std::clamp((-r-4)*1.4,0.,30.)*(a<-5 ? 1 : 0); };
            const auto b=p.best(R,over(left)); const double before=p.cost(R,h,p.tilt,over(left)), after=p.cost(R,b.heading,b.tilt,over(left)); check(before>.5 && after<before*.5,"a slope over the left third is gone round",before,after); }
        // At the bottom of a pit it is seen from higher up.
        { const Land pit=[](double x, double y) { return std::clamp((std::hypot(x,y)-9)*1.2,0.,14.); }; const auto b=p.best(R,over(pit)); check(p.cost(R,b.heading,b.tilt,over(pit))<=p.cost(R,p.heading,p.tilt,over(pit)),"in a pit it gets no worse",asked); }
        check(p.best(R,[](Vec, double&) { return false; }).cost<0,"unknown ground decides nothing");
    }
    // The camera: told of another side on its way or on arriving it turns without a leap, and ends there exactly.
    Space space; { Body b; b.id="sun"; b.look=Body::Star; b.radius=7e8; space.bodies.push_back(b); b=Body{}; b.id="ball"; b.look=Body::Globe; b.radius=R; b.parent=0; space.bodies.push_back(b); }
    SpaceWorlds w(space);
    for(const int when:{0,20,70,100000}) { Course c; Spot from{up,3000,.3,.5}; c.start(w,1,from); c.step(w,1/60.); Spot to{planet::normalize(up+e*(900/R)),29,2.4,88*rad}; c.fly(w,1,to);
        double was=1e9, most=0; const double goal=to.heading-2.6; bool told=false; for(int i=0;i<1500;++i) { if(!told && (i>=when || !c.bound())) { told=c.face(goal,1.3); check(told,"it is taken"); }
            c.step(w,1/60.); const double h=c.spot().heading; if(was<1e8) most=std::max(most,off(h-was)); was=h; }
        check(off(c.spot().heading-goal)<1e-3 && std::fabs(c.spot().tilt-1.3)<1e-3 && std::fabs(c.spot().distance-29)<1e-6,"it ends at the new side",when,c.spot().heading); check(most<.13,"and turns without a leap",when,most); }
    { const Prospect p{up,29,88*rad,1,6.5,8}; int asked=0; const auto g=[&](Vec d, double& h) { ++asked; h=planet::dot(d,e)*R; return true; }; p.best(R,g); std::printf("heights asked: %d\n",asked); }
    if(!bad) std::puts("prospect: all right"); return bad!=0;
}
