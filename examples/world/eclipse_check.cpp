// Checks of Eclipse.h against the sky we know: the Moon before the Sun, Saturn's rings, a moon in the shadow of its planet.
#include "Eclipse.h"
#include "Tele.h"
#include <cstdio>
using namespace genesis::world;
static int bad=0;
static void near(const char* what, double is, double want, double by) { if (!(std::fabs(is-want)<=by)) { ++bad; std::printf("%s: %.6g, expected %.6g\n",what,is,want); } }

/// The light left by a ball straight before a star, by a sum over fine rings.
static double plain(double star, double ball, double off) {
    double l=0, all=0; const int n=4000;
    for (int i=0;i<n;++i) { const double r=(i+.5)/n*star, w=r*(1-.6*(1-std::sqrt(1-r*r/(star*star)))); all+=w;
        double hid=0; if (off<=1e-12) hid=r<ball; else { const double c=(r*r+off*off-ball*ball)/(2*r*off); hid=c>=1 ? 0 : c<=-1 ? 1 : std::acos(c)/kPi; } l+=w*(1-hid); }
    return l/all;
}
int main() {
    const double sun=6.957e8, au=1.495978707e11, moon=1737.4e3; eclipse::Cover c;
    const auto at=[&](double d, double off, double r) { c.star({0,0,au},sun); c.ball({Vec{std::sin(off),0,std::cos(off)}*d,r}); return c.open(); };
    near("total, the Moon at 363 000 km",at(3.57e8,0,moon),0,1e-3);
    // Annular, the Moon at 405 000 km: a ring of a tenth of the light.
    for (double d:{4.0e8,4.05e8,5e8}) for (double off:{0.,.001,.003,.006}) near("light left",at(d,off,moon),plain(std::asin(sun/au),std::asin(moon/d),off),.012);
    near("far beside",at(4e8,.02,moon),1,0); near("reach",c.reach(),0,0);
    double was=2; for (double off=.0095;off>0;off-=.0002) { const double o=at(3.6e8,off,moon); if (o>was+1e-9) { ++bad; std::printf("the light grows on the way in\n"); } was=o; }
    at(3.6e8,0,moon); near("penumbra of the Moon, km",c.reach()/1e3,1737+4.65e-3*3.6e5,30);
    // Behind the star, or the eye inside: nothing.
    c.star({0,0,au},sun); if (c.ball({{0,0,2*au},7e7}) || c.ball({{0,0,1e6},2e6})) { ++bad; std::printf("hides from behind\n"); }
    // A flattened ball turned by its pole.
    c.star({0,0,1e12},sun*.1); c.ball({{0,9.5e6,1e9},1e7,.1,{0,1,0}}); near("over the pole of a flat ball",c.open(),1,.02); c.star({0,0,1e12},sun*.1); c.ball({{9.5e6,0,1e9},1e7,.1,{0,1,0}}); near("at its equator",c.open(),0,.02);
    // Rings half open let the square of their light through when seen at 30 degrees.
    c.star({0,0,1e12},sun); c.rings({0,-1e7,1e9},{0,std::sqrt(.75),-.5},1e7,3e7,[](double) { return .5; }); near("rings aslant",c.open(),.25,.01);
    c.star({0,0,1e12},sun); c.rings({0,0,1e9},{0,.5,-std::sqrt(.75)},1e7,3e7,[](double) { return .5; }); near("through the gap at the planet",c.open(),1,.001);
    // A moon of a giant goes through its shadow; its light is red there.
    Space s; Body star; star.id="star"; star.look=Body::Star; star.radius=sun; s.bodies.push_back(star);
    Body p; p.id="p"; p.parent=0; p.look=Body::Giant; p.radius=7e7; p.a=au; p.n=1e-9; p.p={1,0,0}; p.q={0,0,-1}; s.bodies.push_back(p);
    Body m; m.id="m"; m.parent=1; m.look=Body::Globe; m.radius=3e6; m.a=1e9; m.n=1; m.p={1,0,0}; m.q={0,0,-1}; s.bodies.push_back(m);
    const auto all=[](int, double) { return 1.; }; const auto behind=eclipse::cover(s,2,0,{},s.epoch,all), before=eclipse::cover(s,2,0,{},s.epoch+kPi,all);
    near("behind its planet",behind.open(),0,1e-9); if (behind.red()<=0) { ++bad; std::printf("no red light\n"); } near("before it",before.open(),1,0);
    near("the planet, its moon passing",eclipse::cover(s,1,0,{},s.epoch+kPi,all).open(),plain(std::asin(sun/au),.003,0),.01);
    near("the shadow is wider than the moon",eclipse::share(behind,3e6),0,1e-9);
    // An hour somebody chose: the star is put behind the planet, then beside it.
    { const double jd=s.epoch+kPi; const Vec giant=normalize(s.from(2,1,jd)), beside=normalize(cross(giant,std::fabs(giant.y)<.9 ? Vec{0,1,0} : Vec{1,0,0}));
      near("put behind the giant",eclipse::cover(s,2,0,{},jd,all,&giant).open(),0,1e-9); near("put beside it",eclipse::cover(s,2,0,{},jd,all,&beside).open(),1,0); }
    const auto spot=eclipse::cover(s,1,0,normalize(s.from(1,0,s.epoch+kPi))*7e7,s.epoch+kPi,all); near("its shadow on the clouds, from near",eclipse::share(spot,1e5),spot.open(),1e-9); near("and from afar",eclipse::share(spot,7e7),1,1e-9);
    if (spot.open()>.9) { ++bad; std::printf("the moon throws no shadow: %g\n",spot.open()); }
    // The long lens: draws near without a swing, looks straight at the body, comes back to the usual picture and lets go.
    {
        Tele t; const Axes eye; const Vec way=normalize({.3,.2,-1}), up{0,1,0}; t.hold(3,.1,4); double last=t.fov(); for (int i=0;i<600 && t.step(1/60.);++i) { if (t.fov()>last+1e-12 || t.fov()<.1-1e-6) { ++bad; std::printf("the lens swings\n"); break; } last=t.fov(); }
        near("lens, radians",t.fov(),.1,1e-4); const Axes a=t.turn(eye,way,up); near("eyes on the body",dot(a.z,way),-1,1e-12); near("upright",dot(a.x,up),0,1e-12); near("square",dot(a.x,cross(a.y,a.z)),1,1e-12);
        t.free(); for (int i=0;i<600 && t.on();++i) t.step(1/60.); near("let go",t.on(),0,0); near("the usual picture",t.fov(),Tele::kWide,0); near("eyes as they were",dot(t.turn(eye,way,up).z,eye.z),1,1e-12);
    }
    std::printf(bad ? "%d wrong\n" : "eclipses: all right\n",bad); return bad!=0;
}
