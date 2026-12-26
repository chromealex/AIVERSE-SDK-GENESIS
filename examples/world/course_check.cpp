// The camera without a picture: down to the ground and back, and flights between all kinds of bodies.
//   c++ -std=c++20 -O2 -I. examples/world/course_check.cpp -o course_check && ./course_check
#include "Course.h"
#include <cstdio>

using namespace genesis::world;

namespace {
struct Test : SpaceWorlds {
    using SpaceWorlds::SpaceWorlds;
    double ground(int i, Vec d, double) const override { return space.bodies[std::size_t(i)].look==genesis::world::Body::Globe ? 3000*std::sin(d.x*40)*std::cos(d.z*31) : 0; }
};
/// Saturn with the way down of Giant.h, in short.
struct Air final : Test {
    using Test::Test; const Course* c=nullptr; int giant=-1;
    static constexpr double kOpen=250e3, kLow=1.5e3, kBend=25e3, kEnd=6.8e7;
    static double sunk(double d) { return d>=kOpen ? 0 : kBend*std::sinh(std::asinh(kEnd/kBend)*std::min(1.,std::log(kOpen/d)/std::log(kOpen/kLow))); }
    Anchor anchor(int i) const override { Anchor a=Test::anchor(i); if(i==giant) { a.closest=kLow; a.level=kOpen; } return a; }
    double ground(int i, Vec d, double k) const override { return i==giant ? -sunk(c->spot().distance) : Test::ground(i,d,k); }
    double skin(int i, Vec d, double k) const override { return i==giant ? 0 : Test::ground(i,d,k); }
    double height(int, double d, double tilt) const override { return d*std::cos(tilt)-sunk(d); }
    double reach(int i, double h, double tilt) const override { double a=std::log(kLow), b=std::log(1e8); for(int k=0;k<60;++k) { const double m=(a+b)/2; (height(i,std::exp(m),tilt)<h ? a : b)=m; } return std::exp((a+b)/2); }
};
/// A craft with a model: a ball in its middle.
struct Hull final : Test {
    using Test::Test;
    double touch(int i, Vec eye, Vec d) const override { const double R=space.bodies[std::size_t(i)].radius*.6, m=dot(eye,d), q=m*m-dot(eye,eye)+R*R; return q<0 ? -1 : -m-std::sqrt(q); }
};
/// Hills on hills, from 1800 m down to 2 m; `finest`: smaller ones have not come yet.
struct Hills final : SpaceWorlds {
    using SpaceWorlds::SpaceWorlds; double finest=0;
    double ground(int i, Vec d, double) const override {
        const Vec p=d*space.bodies[std::size_t(i)].radius; double h=0, a=120, l=1800;
        for(int o=0;o<11 && l>=finest;++o) { h+=a*std::sin(p.x/l*6.28+o*1.7)*std::cos(p.y/l*6.28+o*.9)*std::sin(p.z/l*6.28+1.1*o+.6); a*=.52; l*=.5; } return h;
    }
};
/// The ground of another age is not made yet: a floor stands high over it.
struct Early final : Test { using Test::Test; bool made=false; double ground(int i, Vec d, double k) const override { return made ? Test::ground(i,d,k) : space.bodies[std::size_t(i)].radius*.03; } };
/// A train on the ground of a planet: 100 m long, five metres up, going north at 40 m/s.
struct Rails final : SpaceWorlds {
    using SpaceWorlds::SpaceWorlds; int train=-1, planet=-1; double lat=48.9, lon=2.36;
    double ground(int, Vec, double) const override { return 40; }
    Vec inside(int i) const { return i==train ? SpaceWorlds::anchor(planet).axes.out(genesis::planet::direction(lat,lon)*(space.bodies[std::size_t(planet)].radius+45)) : Vec{}; }
    Vec apart(int a, int b) const override { const int i=a==train ? planet : a, j=b==train ? planet : b; const Vec v=inside(b)-inside(a); return i==j ? v : SpaceWorlds::apart(i,j)+v; }
    Anchor anchor(int i) const override { if(i!=train) return SpaceWorlds::anchor(i); Anchor a=SpaceWorlds::anchor(planet); a.radius=50; a.closest=4; a.craft=true; a.host=planet; a.star=a.star-inside(i); return a; }
};
int bad=0;
void fail(const std::string& what) { if(++bad<=30) std::printf("FAIL %s\n",what.c_str()); }

/// Follows a camera frame by frame: how far it turns, how far the eye jumps against the distance to what it looks at.
struct Watch {
    double turn=0, jump=0, zoom=0; View was; Vec eye; bool first=true;
    void see(const Worlds& w, const View& v, const std::string& name) {
        const Vec all=v.eye+v.axes.x+v.axes.y+v.axes.z;
        if(!std::isfinite(length(all)+v.focus)) { fail(name+": not a number"); return; }
        if(!first) {
            const double a=std::acos(course::clamp((dot(v.axes.x,was.axes.x)+dot(v.axes.y,was.axes.y)+dot(v.axes.z,was.axes.z)-1)/2,-1,1))*180/genesis::planet::kPi;
            turn=std::max(turn,a); jump=std::max(jump,length(v.body==was.body ? w.anchor(v.body).axes.in(v.eye)-eye : v.eye-was.from(w,v.body))/std::min(v.focus,was.focus)); zoom=std::max(zoom,std::fabs(std::log(v.focus/was.focus)));
        }
        was=v; eye=w.anchor(v.body).axes.in(v.eye); first=false;
    }
};
bool sees(const Worlds& w, const View& v, int i, double aspect) {
    const Vec d=v.from(w,i)*-1; const double z=-dot(d,v.axes.z);
    return z>0 && std::fabs(dot(d,v.axes.x)/(z*Course::kLens*aspect)+v.lens[0])<1 && std::fabs(dot(d,v.axes.y)/(z*Course::kLens)+v.lens[1])<1;
}
}

int main() {
    using B=genesis::world::Body;
    constexpr double au=1.495978707e11, tau=2*genesis::planet::kPi;
    Space s;
    const auto add=[&](const char* id, int parent, B::Look look, double km, double a, double days, double tilt, double phase) {
        B b; b.id=id; b.parent=parent; b.look=look; b.radius=km*1000; b.a=a; b.n=days>0 ? tau/days : 0; b.m0=phase; b.e=days>0 ? .03 : 0;
        const Vec n=genesis::planet::normalize({std::sin(tilt)*.7,std::sin(tilt)*-.7,std::cos(tilt)}); b.p=genesis::planet::normalize(cross({.3,1,.1},n)); b.q=cross(n,b.p);
        b.pole[0]=phase*50; b.pole[1]=90-tilt*57; b.pole[3]=360; s.bodies.push_back(b); return int(s.bodies.size())-1;
    };
    const int sun=add("sun",-1,B::Star,695700,0,0,0,0);
    add("mercury",sun,B::Rock,2440,.387*au,88,.5,1); const int venus=add("venus",sun,B::Globe,6052,.723*au,225,.45,3);
    const int earth=add("earth",sun,B::Globe,6371,au,365.25,.41,.4), moon=add("moon",earth,B::Rock,1737,3.844e8,27.3,.45,2);
    const int iss=add("iss",earth,B::Point,.055,6.79e6,.0644,.9,1), hubble=add("hubble",earth,B::Point,.007,6.92e6,.0663,.5,4);
    const int webb=add("webb",earth,B::Point,.011,1.5e9,180,.4,3), mars=add("mars",sun,B::Globe,3390,1.524*au,687,.43,3.5);
    add("phobos",mars,B::Rock,11,9.376e6,.319,.6,1); add("jupiter",sun,B::Giant,69911,5.2*au,4333,.42,5); const int saturn=add("saturn",sun,B::Giant,58232,9.54*au,10759,.4,2);
    s.bodies[std::size_t(saturn)].rings[1]=1.4e8; add("titan",saturn,B::Globe,2575,1.2219e9,15.9,.5,4); add("dactyl",sun,B::Rock,.7,2.86*au,1768,.45,.2);
    add("bennu",sun,B::Rock,.245,1.126*au,436,.5,5); add("neptune",sun,B::Giant,24622,30*au,60190,.41,6); add("pluto",sun,B::Rock,1188,39.5*au,90560,.7,1); const int voyager=add("voyager",sun,B::Point,.009,165*au,1e6,.9,2);
    const int star=add("proxima",-1,B::Star,107000,4.02e16,0,1.2,0), other=add("proxima-b",star,B::Globe,7160,.0485*au,11.2,1,1), farStar=add("kepler",-1,B::Star,770000,1.7e19,0,.3,2), kepler=add("kepler-b",farStar,B::Globe,10400,1.05*au,385,.3,2);
    // A cluster with a star of its own: light-years wide, nothing to stand on.
    const int cluster=add("pleiades",-1,B::Place,3e11,0,0,0,0), alcyone=add("alcyone",cluster,B::Star,6e6,0,0,.2,1); s.bodies[std::size_t(cluster)].at=course::sky(56.6,24.1)*(135.*3.0857e16); s.bodies[std::size_t(cluster)].fit=400; s.bodies[std::size_t(alcyone)].at={1.1e16,-8e15,2e16};
    Test w(s); w.date=2461397; const int n=int(s.bodies.size()); constexpr double dt=1/60.; constexpr int H=900;
    const auto name=[&](int i) { return s.bodies[std::size_t(i)].id; };
    // A craft of the cards has a number past the list (World::kCrafts): it is in no system, and nothing is read there.
    if(s.root(1<<20)!=-1 || s.starOf(1<<20)!=-1 || s.root(-1)!=-1 || s.starOf(-1)!=-1 || s.root(moon)!=sun || s.starOf(moon)!=sun) fail("the root of a craft");

    // Down, a look around, and out again: by the wheel and by itself.
    double ground=0;
    for(int i=0;i<n;++i) for(int how=0;how<2;++how) if(!s.airy(i)) {
        Course c; c.layout(.62,.5,.37); c.start(w,i); Watch down, out;
        const auto run=[&](int frames, Watch& to) { for(int k=0;k<frames;++k) { w.date+=dt/86400; c.step(w,dt); to.see(w,c.view(),name(i)); } };
        run(5,down); for(int k=0;k<60;++k) { c.wheel(-.5); run(6,down); } run(60,down);
        if(!(c.view().altitude<s.bodies[std::size_t(i)].radius*.2+10)) fail(name(i)+": does not reach the ground");
        for(int k=0;k<120;++k) { c.turn(5,-2); c.pan(3,2,H); run(1,down); }
        if(how) for(int k=0;k<80;++k) { c.wheel(.5); run(6,out); } else c.rise();
        run(900,out); if(how) { if(c.spot().tilt || c.moving()) fail(name(i)+": the wheel leaves a tilt"); c.rise(); run(900,out); }
        if(!c.inOverview() || c.spot().tilt || c.moving()) fail(name(i)+(how ? ": the wheel" : ": rise()")+" does not end in the overview");
        if(out.turn>2.6) fail(name(i)+": turns by "+std::to_string(out.turn)+" degrees in a frame on the way out");
        if(down.turn>2.6) fail(name(i)+": turns by "+std::to_string(down.turn)+" degrees in a frame over the ground");
        ground=std::max({ground,down.turn,out.turn});
    }

    // Out from half way with any heading, as far as the place where the overview begins, and in again.
    for(const int i:{mars,moon,saturn}) for(const double part:{.3,.6,1.2,2.4}) for(const double heading:{-3.,-1.5,.5,2.4,3.1}) {
        Course c; c.layout(.62,.5,.37); Spot from; from.direction=genesis::planet::direction(45,178); from.distance=s.bodies[std::size_t(i)].radius*part; from.heading=heading; from.tilt=part<1 ? .5 : 0;
        c.start(w,i,from); Watch way; const auto run=[&](int frames) { for(int k=0;k<frames;++k) { w.date+=dt/86400; c.step(w,dt); way.see(w,c.view(),name(i)); } };
        run(5); for(int k=0;k<60;++k) { c.wheel(.12); run(5); } run(600);
        if(c.spot().tilt || c.spot().heading) fail(name(i)+": does not come level half way out");
        for(int k=0;k<60;++k) { c.wheel(-.12); run(5); } run(60);
        if(way.turn>2.6) fail(name(i)+": turns by "+std::to_string(way.turn)+" degrees in a frame half way out");
        ground=std::max(ground,way.turn);
    }

    // From everything to everything.
    int flights=0; Watch all; double longest=0;
    const auto fly=[&](int a, int b, bool low, std::optional<Spot> at) {
        const std::string what=name(a)+" to "+name(b)+(low ? " from the ground" : "")+(at ? " to a place" : "");
        Course c; c.layout(.62,.5,.37); Spot start; start.direction=genesis::planet::direction(20,30); start.distance=s.bodies[std::size_t(a)].radius*.01; start.tilt=1.2; start.heading=2.5;
        if(low) c.start(w,a,start); else c.start(w,a);
        Watch one; bool both=false; double t=0, egg=1; c.step(w,dt); one.see(w,c.view(),what); c.fly(w,b,at);
        for(;(c.moving()) && t<40;t+=dt) {
            w.date+=dt/86400; c.step(w,dt); const View& v=c.view(); one.see(w,v,what); if(sees(w,v,a,1.78) && sees(w,v,b,1.78)) both=true;
            if(c.flying() && s.bodies[std::size_t(a)].parent!=b) { const Vec d=v.from(w,b)*-1; const double l=length(d), z=-dot(d,v.axes.z)/l; if(z>0 && std::fabs(dot(d,v.axes.x)/(l*z*Course::kLens*2.4)+v.lens[0])<1 && s.bodies[std::size_t(b)].radius/l>.01) egg=std::max(egg,1/z); }
            if(c.flying()) for(int i=0;i<n;++i) { const double r=s.bodies[std::size_t(i)].radius; if(length(v.from(w,i))<r*.999) { fail(what+": through "+name(i)); break; } }
        }
        if(egg>1.12) fail(what+": the disc is drawn out "+std::to_string(egg)+" times");
        ++flights; longest=std::max(longest,t);
        if(!low && !at && (a==earth || a==mars || a==moon || a==saturn) && (b==earth || b==mars || b==moon || b==saturn) && t>3.4) fail(what+": takes "+std::to_string(t)+" s");
        if(t>=40 || c.body()!=b || (!at && !c.inOverview())) fail(what+": never comes");
        if(!both) fail(what+": the two are never in one picture");
        if(at && (std::fabs(c.spot().distance/at->distance-1)>1e-6 || std::fabs(c.spot().tilt-at->tilt)>1e-6)) fail(what+": another place");
        if(one.turn>5 || one.jump>.35) fail(what+": "+std::to_string(one.turn)+" degrees, "+std::to_string(one.jump)+" of the distance in a frame");
        all.turn=std::max(all.turn,one.turn); all.jump=std::max(all.jump,one.jump);
    };
    for(int a=0;a<n;++a) for(int b=0;b<n;++b) if(a!=b) { fly(a,b,false,{}); if((a+b)%5==0) fly(a,b,true,{}); }
    Spot site; site.direction=genesis::planet::direction(38,-34); site.distance=2; site.tilt=1.1; site.heading=1; fly(earth,moon,false,site); fly(iss,mars,true,site); fly(kepler,moon,false,site);
    (void)venus; (void)hubble; (void)webb; (void)voyager; (void)other;

    // From far outside, where the whole system is in sight, and from above the Galaxy: straight from there, never back by the body left behind.
    for(int b=1;b<n;++b) for(int how=0;how<2;++how) {
        const std::string what=(how ? "above the Galaxy to " : "outside the system to ")+name(b);
        Course c; c.layout(.62,.5,.37); Spot from; from.direction=genesis::planet::direction(30,40); from.distance=s.bodies[0].radius*2.5; if(!how) c.start(w,sun,from); else c.start(w,sun);
        Watch one; c.step(w,dt); if(how) { c.fly(w,kepler); for(int k=0;k<2000 && c.view().galaxy<.5;++k) c.step(w,dt); if(c.view().galaxy<.5) fail(what+": not above it"); } else for(int k=0;k<900;++k) { if(k<200) c.wheel(.2); c.step(w,dt); }
        one.see(w,c.view(),what); const Vec was=c.view().from(w,sun); const double off=length(was); if(!how && off<s.bodies[0].radius*6) fail(what+": not far enough");
        c.fly(w,b); c.step(w,dt); one.see(w,c.view(),what); if(length(c.view().from(w,sun)-was)>off*.3) fail(what+": starts elsewhere"); double t=0; for(;c.moving() && t<40;t+=dt) { w.date+=dt/86400; c.step(w,dt); one.see(w,c.view(),what); }
        if(t>=40 || c.body()!=b) fail(what+": never comes"); if(one.turn>5 || one.jump>.35) fail(what+": "+std::to_string(one.turn)+" degrees, "+std::to_string(one.jump)+" of the distance in a frame");
    }

    // The overview from a chosen side (the Death Star): as far as the free part of the picture asks, however it changes on the way, and from that side.
    for(int how=0;how<4;++how) {
        const std::string what="overview from a side, "+std::to_string(how); const double first=how==1 ? .24 : .37, last=how==0 ? .37 : .24; const Vec side=genesis::planet::direction(6,-28);
        Spot at; at.direction=side; at.distance=s.bodies[std::size_t(mars)].radius*4; at.whole=true; Course c; c.layout(.6,.5,first); c.start(w,earth); c.step(w,dt); c.fly(w,mars,at); double t=0; Watch one;
        for(;(c.moving() || t<.5) && t<40;t+=dt) { if(t>=(how==2 ? .5 : how==3 ? 1e9 : 0)) c.layout(.6,.5,last); w.date+=dt/86400; c.step(w,dt); one.see(w,c.view(),what); }
        if(how==3) { c.layout(.6,.5,last); for(int k=0;k<600;++k) c.step(w,dt); }
        Course home; home.layout(.6,.5,last); home.start(w,mars); home.step(w,dt); if(t>=40 || c.body()!=mars) fail(what+": never comes");
        if(std::fabs(c.spot().distance/home.spot().distance-1)>.01) fail(what+": stands at "+std::to_string(c.spot().distance/home.spot().distance)+" of the way"); if(dot(c.spot().direction,side)<.9999) fail(what+": from another side"); if(one.jump>.35) fail(what+": jumps");
    }

    // The sticks: the head turns and the eye stays; a full stroke goes a few heights a second, however far the point looked at is.
    for(double h:{2.,300.,20000.,100000.,900000.}) {
        Course c; Spot at; at.direction=genesis::planet::direction(20,30); at.distance=h/std::cos(.9); at.tilt=.9; at.heading=.4; c.start(w,earth,at); c.step(w,dt);
        const Vec eye=c.view().eye; const double high=c.view().altitude;
        for(int k=0;k<60;++k) { c.gaze(1,.4,dt); c.step(w,dt); }
        if(length(c.view().eye-eye)>high*.05) fail("gaze: the eye leaves by "+std::to_string(length(c.view().eye-eye)/high)+" heights");
        if(c.spot().heading-.4<.5 || c.spot().tilt<=.9) fail("gaze: the head does not turn");
        if(h>1e4) { for(int k=0;k<200;++k) { c.gaze(.2,1,dt); c.step(w,dt); } for(int k=0;k<400;++k) { c.gaze(0,-1,dt); c.step(w,dt); }        // to the horizon and straight down
            if(length(c.view().eye-eye)>std::max(6500.,high*.02)) fail("gaze: from the horizon the eye comes back "+std::to_string(length(c.view().eye-eye)/high)+" heights away"); }
        const Vec from=c.view().eye; for(int k=0;k<60;++k) { c.drive(0,1,dt); c.step(w,dt); }
        const double way=length(c.view().eye-from), s=60*dt; if(way<high*.5*s || way>(high*3+3)*s) fail("drive: "+std::to_string(way/s)+" m/s at "+std::to_string(high)+" m");
    }

    // Another camera hands over: from any height and look the picture goes on as it was, and the eyes come down to the ground without haste.
    { double jump=0, turn=0; for(int i:{earth,mars,moon}) for(double h:{.4,3.,60.,3000.,2.5e4}) for(double look:{-1.57,-1.1,-.4,-.05,.3,1.2}) for(double heading:{-2.5,0.,.9,3.1}) {
        const std::string what=name(i)+" hands over at "+std::to_string(h)+" m, look "+std::to_string(look); const Vec up=genesis::planet::direction(-16.6,145.9); const double R=s.bodies[std::size_t(i)].radius;
        const Vec e=genesis::planet::normalize(cross(Vec{0,1,0},up)), north=cross(up,e), a=north*std::cos(heading)+e*std::sin(heading), right=genesis::planet::normalize(cross(a,up)), back=(a*std::cos(look)+up*std::sin(look))*-1;
        const Vec eye=up*(R+w.ground(i,up,.01)+h); const Axes own{right,cross(back,right),back}, b=w.anchor(i).axes; Course c; c.start(w,i); c.step(w,dt); c.take(w,i,eye,own);
        const View v=c.view(); const double off=length(b.in(v.eye)-eye), bend=length(b.in(v.axes.z)-own.z)+length(b.in(v.axes.x)-own.x);
        if(off>.006+h*.002 || bend>1e-3) fail(what+": the eye jumps "+std::to_string(off)+" m, the view "+std::to_string(bend));
        jump=std::max(jump,off/h); View was=v; const auto run=[&](int frames, double wheel) { for(int k=0;k<frames;++k) { if(wheel && k%6==0) c.wheel(wheel); c.step(w,dt); const View& n=c.view(); turn=std::max(turn,2*std::asin(std::min(1.,length(b.in(n.axes.z)-b.in(was.axes.z))/2))*180/genesis::planet::kPi); if(length(n.eye-was.eye)>std::max(was.focus,n.focus)*.35) fail(what+": the eye leaps on the way out"); was=n; } };
        run(200,0); if(look<-.2 && (length(b.in(was.axes.z)-own.z)>.02 || length(b.in(was.eye)-eye)>.1+h*.15)) fail(what+": does not stay, "+std::to_string(length(b.in(was.axes.z)-own.z))+", "+std::to_string(length(b.in(was.eye)-eye))+" m");
        run(600,.3); if(turn>2.6) fail(what+": turns by "+std::to_string(turn)+" degrees in a frame"); turn=0; } }

    // The ground of another age comes while the camera hangs on the floor over it or is still on the way: it goes on to its place by itself, without a leap.
    for(const double tilt:{0.,.9,1.2}) for(const int wait:{20,60,1200}) for(int hand=0;hand<3;++hand) {
        const std::string what="ground of another age, tilt "+std::to_string(tilt)+", after "+std::to_string(wait)+" frames"+(hand ? hand>1 ? ", wheel at a point" : ", wheel" : "");
        Early e{s}; e.date=w.date; Course c; Spot far, to; far.direction=to.direction=genesis::planet::direction(45,-100); far.distance=3e6; to.distance=hand ? 6e5 : 500; to.tilt=tilt; to.heading=.4;
        c.start(e,earth,far); c.step(e,dt); c.fly(e,earth,to); for(int k=0;k<(hand ? 600 : wait);++k) c.step(e,dt);
        const auto push=[&] { if(hand>1) c.wheel(-.3,{.1,-.1,Course::kLens*1.6,Course::kLens}); else c.wheel(-.3); };
        if(hand) for(int k=0;k<600+wait;++k) { if(k%6==0) push(); c.step(e,dt); }
        const Axes b=e.anchor(earth).axes; View was=c.view(); e.made=true; c.pass(e,earth,b.in(was.eye),{b.in(was.axes.x),b.in(was.axes.y),b.in(was.axes.z)});
        if(length(c.view().eye-was.eye)>3e3) fail(what+": the eye jumps "+std::to_string(length(c.view().eye-was.eye)/1e3)+" km");
        const Vec place=c.spot().direction; const double top=length(was.eye); double up=0, side=0;
        double leap=0, turn=0; for(int k=0;k<900;++k) { const double high=std::max(was.altitude,c.view().altitude); was=c.view(); c.step(e,dt); leap=std::max(leap,length(c.view().eye-was.eye)/(high+20)); turn=std::max(turn,length(c.view().axes.z-was.axes.z)); up=std::max(up,length(c.view().eye)-top); if(!hand && wait>1000) side=std::max(side,length(c.spot().direction-place)); }
        if(!hand && (up>200 || side>1e-9)) fail(what+": rises by "+std::to_string(up/1e3)+" km, looks "+std::to_string(side*6371)+" km aside");
        const double off=std::acos(std::min(1.,dot(c.spot().direction,to.direction)))*s.bodies[std::size_t(earth)].radius;
        if(!hand && (std::fabs(c.spot().distance-500)>1 || off>1 || std::fabs(c.spot().tilt-tilt)>1e-3)) fail(what+": stops at "+std::to_string(c.spot().distance)+" m, "+std::to_string(off/1e3)+" km aside");
        if(hand && c.view().altitude>4e4) fail(what+": hangs at "+std::to_string(c.view().altitude/1e3)+" km");
        if(leap>.35 || turn>.09) fail(what+": a leap of "+std::to_string(leap)+", a turn of "+std::to_string(turn));
    }

    // The hand does not wait for the ground: it turns, drags and comes nearer while the flat ball gives way to rough ground a kilometre higher or lower and that to the
    // true one, at once or little by little. The camera ends about as high over it as it would have with the same hand over the ground that is there from the start.
    { struct Coming final : SpaceWorlds { using SpaceWorlds::SpaceWorlds; double high=0, was=0, now=0, k=1; 
        double at(int i, Vec d, double stage) const { if(!stage) return 0; Hills h(space); h.date=date; h.finest=stage; return high+h.ground(i,d,0); }
        double ground(int i, Vec d, double) const override { return k>=1 ? at(i,d,now) : at(i,d,was)*(1-k)+at(i,d,now)*k; } };
      Space one; genesis::world::Body rock; rock.id="rock"; rock.look=genesis::world::Body::Globe; rock.radius=6.371e6; one.bodies.push_back(rock); double worst=1; std::string where;
      for(double high:{1046.,-1400.}) for(double tilt:{.5,1.396}) for(double distance:{12.,60.,400.}) for(int hand=0;hand<5;++hand) for(int slow:{0,25}) for(int place=0;place<4;++place) {
        double end[2]; for(int whole=0;whole<2;++whole) { Coming h(one); h.date=w.date; h.high=high; if(whole) h.now=1; Course c; Spot at; at.direction=genesis::planet::direction(-2.65+place*.7,37.25); at.distance=distance; at.tilt=tilt; c.start(h,0,at);
            const Course::Aim aim{.2,-.3,Course::kLens*1.6,Course::kLens}; double since=1e9; const auto next=[&](double stage) { if(whole) return; h.was=h.now; h.now=stage; h.k=slow ? 0 : 1; since=0; };
            for(int f=0;f<620;++f) {
                if(f==60) next(400); if(f==150) next(50); if(f==240) next(1); if(slow && since<=slow) h.k=since++/slow;
                if(f<420 && f%15==7) { if(hand==0) c.turn(h,4,0); else if(hand==1) c.turn(h,3,-1); else if(hand==2) c.pan(3,2,900); else if(hand==3) c.wheel(-.03,aim); else if(f%45==7) c.wheel(-.05); else c.turn(h,2,0); }
                c.step(h,dt); }
            const Vec e=h.anchor(0).axes.in(c.view().eye); const double r=length(e); end[whole]=r-rock.radius-h.ground(0,e*(1/r),0); }
        // Over a hollow it is as high as it was sent, or as its foot on the slope makes it.
        const double low=std::min(end[1],hand<3 ? distance*std::cos(tilt) : 1e30), off=std::max((end[0]+1)/(end[1]+1),(low+1)/(end[0]+1)); const std::string what="by hand while the ground comes: "+std::to_string(high)+" m, tilt "+std::to_string(tilt)+", "+std::to_string(distance)+" m, hand "+std::to_string(hand)+(slow ? ", slowly" : "")+", place "+std::to_string(place);
        if(!(end[0]>0) || off>4) fail(what+": "+std::to_string(end[0])+" m high instead of "+std::to_string(end[1])); if(off>worst) { worst=off; where=what; } }
      std::printf("by hand while the ground comes: at most %.2f times as high or low, %s\n",worst,where.c_str()); }

    // From the ground of one age to that of another, which is higher or lower there: the camera keeps its height, on foot and on the way.
    for(const double drop:{-900.,-40.,700.}) for(const int wait:{5,40,900}) {
        struct Hills final : Test { using Test::Test; double drop=0; bool made=false; double ground(int i, Vec d, double k) const override { return Test::ground(i,d,k)+(made ? 0 : drop); } } e{s}; e.drop=drop; e.date=w.date;
        const std::string what="ground of another age "+std::to_string(-drop)+" m higher, after "+std::to_string(wait)+" frames"; Course c; Spot far, to; far.direction=genesis::planet::direction(45,-100.02); to.direction=genesis::planet::direction(45,-100); far.distance=to.distance=60; far.tilt=to.tilt=1.2;
        c.start(e,earth,far); c.step(e,dt); c.fly(e,earth,to); for(int k=0;k<wait;++k) c.step(e,dt);
        const Axes b=e.anchor(earth).axes; const View v=c.view(); e.made=true; c.pass(e,earth,b.in(v.eye),{b.in(v.axes.x),b.in(v.axes.y),b.in(v.axes.z)}); for(int k=0;k<900;++k) c.step(e,dt);
        const Vec p=b.in(c.view().eye); const double r=length(p), high=r-s.bodies[std::size_t(earth)].radius-e.ground(earth,p*(1/r),.01);
        if(high<10 || high>45) fail(what+": stands at "+std::to_string(high)+" m");
    }

    // A place that is still loading: the camera and the place come together. The way is slower from its beginning on, never stands and never knocks; what does not come holds it for a while only.
    { double early=0, alone=0; std::string all; Arrival a;
      for(const bool near:{false,true}) for(const double takes:{0.,.6,2.,3.5,30.,-1.}) for(const int how:{0,1,2}) {      // -1: nothing ever comes; how: evenly, quickly at first, in steps that look like nothing for a while
          const std::string what="a place that takes "+std::to_string(takes)+" s"+(near ? ", from near by, " : ", from the overview, ")+std::to_string(how);
          Course c; Spot from, to; from.direction=genesis::planet::direction(44,9); from.distance=9000; from.tilt=.6; to.direction=genesis::planet::direction(46.5,8); to.distance=1500; to.tilt=1; to.heading=1;
          if(near) c.start(w,earth,from); else c.start(w,earth); for(int k=0;k<30;++k) c.step(w,dt);
          a.begin(100); c.fly(w,earth,to); c.expect(takes==0 ? 0 : a.usual()); double t=0, v=0, slow=1e9, knock=0, share=0, first=-1; Watch one; Spot was=c.spot(); const double R=s.bodies[std::size_t(earth)].radius, S=std::log(was.distance/1500);
          const auto here=[&](double t) { if(takes<0) return .1; const double x=takes>0 ? std::min(t/takes,1.) : 1; return how==0 ? x : how==1 ? 1-(1-x)*(1-x) : std::floor(x*5)/5; };
          for(;c.bound() && t<20;) { t+=dt; c.step(w,dt); one.see(w,c.view(),what); share=here(t); c.expect(c.bound() ? a.left(share,100+t) : 0);
              const Spot q=c.spot(); const double u=std::hypot(std::log(q.distance/was.distance),length(q.direction-was.direction)*R/was.distance)/dt; was=q; if(first<0 && u>S*.02) first=t; if(!near && t>.5 && q.distance>to.distance*1.6) { slow=std::min(slow,u); if(v>0) knock=std::max(knock,std::fabs(u-v)); } v=u; }
          if(takes==0) alone=t; if(how==0) { char b[64]; std::snprintf(b,sizeof b," %g:%.1f",takes,t); all+=b; }
          if(t>Course::kLinger+2.2) fail(what+": there after "+std::to_string(t)+" s only");
          if(takes==0 && t>2.7) fail(what+": there after "+std::to_string(t)+" s");
          if(takes>0 && takes<4) { early=std::max(early,takes*Arrival::kEnough-t); if(t<takes*Arrival::kEnough-.45) fail(what+": the camera is there "+std::to_string(takes-t)+" s before it"); if(t>std::max(takes,2.)+1.6) fail(what+": the camera comes "+std::to_string(t-takes)+" s after it"); }
          if(first<0 || first>.35) fail(what+": sets out after "+std::to_string(first)+" s"); if(!near && slow<S*.02) fail(what+": stands on the way"); if(knock>S*.12) fail(what+": knocks, "+std::to_string(knock/S));
          if(one.turn>5 || one.jump>.35) fail(what+": "+std::to_string(one.turn)+" degrees, "+std::to_string(one.jump)+" of the distance in a frame");
      }
      std::printf("places that load, seconds to load : seconds of the flight:%s; the camera at most %.2f s early\n",all.c_str(),early); }

    // Over the poles: a hand drags the overview up to one and beyond, the wheel goes in and out to a point beside it, a glide passes by. North never jumps to the other side.
    for(int i:{earth,saturn,mars}) for(int south=0;south<2;++south) {
        const std::string what=name(i)+(south ? " south pole" : " north pole"); const double side=south ? -1 : 1; const Axes b=w.anchor(i).axes;
        // How much the picture turns about its own middle in a frame: that is what the eye takes for a jump.
        double roll=0; View was; const auto see=[&](Course& c) { const View& v=c.view(); const Axes n=w.anchor(i).axes; const Vec x=n.in(v.axes.x), y=n.in(v.axes.y), ox=b.in(was.axes.x); if(was.focus>0) roll=std::max(roll,std::fabs(std::atan2(dot(ox,y),dot(ox,x)))*180/genesis::planet::kPi); was=v; was.axes={b.out(x),b.out(y),b.out(n.in(v.axes.z))}; };
        { Course c; Spot at; at.direction=genesis::planet::direction(70*side,40); at.distance=0; c.start(w,i); c.step(w,dt); see(c); for(int k=0;k<400;++k) { c.pan(k%40<20 ? 2 : -2,9*side,H); c.step(w,dt); see(c); }
          if(roll>4) fail(what+": the drag turns the picture by "+std::to_string(roll)+" degrees in a frame"); if(std::fabs(c.spot().direction.y)<.99) fail(what+": cannot be looked at from above"); }
        for(const double x:{-.2,-.05,.02,.15}) for(const double y:{-.15,.01,.2}) { roll=0; was={}; Course c; Spot at; at.direction=genesis::planet::direction(89*side,40); at.distance=s.bodies[std::size_t(i)].radius*3; c.start(w,i,at); c.step(w,dt); see(c);
          for(int turn=0;turn<4;++turn) { for(int k=0;k<60;++k) { c.wheel(-.06,{x/Course::kLens,y/Course::kLens,Course::kLens,Course::kLens}); c.step(w,dt); see(c); } for(int k=0;k<60;++k) { c.wheel(.06); c.step(w,dt); see(c); } }
          if(roll>(std::hypot(x,y)<.03 ? .3 : 2.5)) fail(what+": the wheel turns the picture by "+std::to_string(roll)+" degrees in a frame"); }
        { roll=0; was={}; Course c; Spot at, to; at.direction=genesis::planet::direction(75*side,40); at.distance=4e5; at.heading=.3; to=at; to.direction=genesis::planet::direction(76*side,-139); to.heading=2; c.start(w,i,at); c.step(w,dt); see(c); c.fly(w,i,to); for(int k=0;k<600;++k) { c.step(w,dt); see(c); }
          if(roll>4) fail(what+": a glide turns the picture by "+std::to_string(roll)+" degrees in a frame"); if(std::fabs(c.spot().heading-2)>1e-6) fail(what+": a glide ends with another heading"); }
    }
    // The wheel keeps what is under the pointer under it: 20 clicks in, 20 out, in the middle and at the edge of the picture and of the disc,
    // at any height and at any body. Measured in pixels of a picture 900 high.
    { double worst=0; int held=0; std::string where;
      Air air{s}; air.giant=saturn; air.date=w.date; 
      const auto run=[&](const Worlds& w, int i, const std::string& what, Spot at, double lens, double px, double py, bool must) {
          Course c; air.c=&c; if(lens) c.layout(.5+lens/2,.5,.37); c.start(w,i,at.distance>0 ? std::optional<Spot>(at) : std::nullopt); for(int k=0;k<3;++k) c.step(w,dt);
          const Course::Aim aim{px,py,Course::kLens*1.6,Course::kLens}; Vec p; bool on=false, in=true; double off=0, jump=0, turn=0, first=0; View was;
          const auto see=[&] { const View& v=c.view(); const Axes a=w.anchor(i).axes; const Vec eye=a.in(v.eye);
              if(was.focus>0) { const double sinks=i==saturn && v.focus<Air::kOpen*2 ? Air::kEnd : 0; jump=std::max(jump,length(v.eye-was.eye)/(std::min(v.focus,was.focus)+sinks)); turn=std::max(turn,2*std::asin(std::min(1.,length(v.axes.x-was.axes.x)/2))*57.3); }
              was=v; if(!c.held(p)) { if(on && must && in) fail(what+", pointer at "+std::to_string(px)+" "+std::to_string(py)+": lets go on the way in"); return; } const Vec d=a.out(p-eye); const double z=-dot(d,v.axes.z);
              if(z<=0) { off=1e9; return; } const double e=std::hypot((dot(d,v.axes.x)/z/aim.wide+v.lens[0]-px)*720,(dot(d,v.axes.y)/z/aim.tall+v.lens[1]-py)*450); if(!on) first=e; on=true; off=std::max(off,e); };
          const double from=length(c.view().eye); double close=from;
          for(int f:{-1,1}) { in=f<0; for(int k=0;k<20;++k) { c.wheel(f*.12,aim); for(int q=0;q<5;++q) { c.step(w,dt); see(); close=std::min(close,length(c.view().eye-w.anchor(i).axes.out(p))); } } for(int k=0;k<40;++k) { c.step(w,dt); see(); } }
          const std::string all=what+", pointer at "+std::to_string(px)+" "+std::to_string(py);
          if(must && !on) fail(all+": nothing held"); if(on) ++held; if(off>worst) { worst=off; where=all; }
          if(on && off>1) fail(all+": the point leaves the pointer by "+std::to_string(off)+" pixels, at first "+std::to_string(first));
          if(jump>.6) fail(all+": the eye leaps by "+std::to_string(jump)+" of the distance"); if(turn>12) fail(all+": the camera turns by "+std::to_string(turn)+" degrees in a frame");
      };
      const auto places=[&](const Worlds& w, int i, const std::string& what, Spot at, double lens, double edge, bool must=true) {       // edge: of the disc, share of half the height
          for(double r:{0.,.5,.93}) for(int k=0;k<(r>0 ? 8 : 1);++k) { const double a=k*.7854+.2, x=lens+r*edge*std::cos(a)/1.6, y=r*edge*std::sin(a); if(std::fabs(x)<1 && std::fabs(y)<1) run(w,i,what,at,lens,x,y,must); }
      };
      for(int i:{sun,earth,moon,mars,saturn,saturn+1,saturn+2,other}) {
          const double R=s.bodies[std::size_t(i)].radius; const Worlds& in=i==saturn ? static_cast<const Worlds&>(air) : w;
          for(double lens:{0.,.4}) { Course c; air.c=&c; if(lens) c.layout(.5+lens/2,.5,.37); c.start(in,i); c.step(in,dt); const double e=length(c.view().eye), disc=std::tan(std::asin(R/e))/Course::kLens; places(in,i,name(i)+" from its overview",{},lens,std::min(disc,.95)); }
          for(double lat:{12.,89.5,-88.}) for(double h:{R*2,R*.1,R*.004}) for(double tilt:{0.,.7}) {
              Spot at; at.direction=genesis::planet::direction(lat,40); at.distance=h; at.heading=.6; at.tilt=tilt; const double disc=std::tan(std::asin(R/(R+h)))/Course::kLens;
              if(tilt==0) places(in,i,name(i)+" at "+std::to_string(lat)+" from "+std::to_string(h/1e3)+" km",at,0,std::min(disc,.95),i!=saturn || h>Air::kOpen); else run(in,i,name(i)+" aslant from "+std::to_string(h/1e3)+" km",at,0,.5,-.6,false);
          }
      }
      { Space far; B b; b.id="hole"; b.parent=-1; b.look=B::Hole; b.radius=3e10; b.a=4e20; b.fit=10; b.q={0,0,1}; far.bodies.push_back(b); Test h(far); h.date=w.date;
        for(double x:{-.3,0.,.2}) for(double y:{-.25,.1}) { Course c; c.start(h,0); c.step(h,dt); run(h,0,"black hole",{},0,x,y,true); } }
      { Hull h{s}; h.date=w.date; int on=0; for(double x=-.3;x<=.3;x+=.05) for(double y:{-.2,0.,.1}) { Course t; t.start(h,iss); t.step(h,dt); const Course::Aim aim{x,y,Course::kLens*1.6,Course::kLens}; t.wheel(-.1,aim); t.step(h,dt); if(t.free()) { ++on; run(h,iss,"model of a craft",{},0,x,y,true); } } if(on<5) fail("the pointer never takes hold of a craft: "+std::to_string(on)); }
      // A craft by its model, a ring by its plane, a black hole by the plane through its middle.
      for(int i:{iss,webb}) for(double x:{-.12,0.,.1}) for(double y:{-.1,.08}) run(w,i,name(i),{},0,x,y,true);
      for(double x:{-.75,.75,-.62}) run(air,saturn,"ring",{},0,x/1.6,.02,false);
      { Course c; Spot at; at.direction=genesis::planet::direction(35,40); at.distance=3e8; int rings=0; for(double x=-.9;x<=.9;x+=.1) for(double y=-.5;y<=.5;y+=.1) { Course t; t.start(w,saturn,at); t.step(w,dt); const Course::Aim aim{x,y,Course::kLens*1.6,Course::kLens}; t.wheel(-.1,aim); t.step(w,dt); if(t.free()) { ++rings; run(w,saturn,"Saturn's ring",at,0,x,y,true); } } if(rings<10) fail("the pointer never takes hold of the ring: "+std::to_string(rings)); }
      std::printf("the wheel: %d places held, at most %.3f pixels off (%s)\n",held,worst,where.c_str()); }

    // Over hills the wheel, the hand and the sticks go smoothly: from one frame to the next the way of the eye bends little against its height and the look hardly at all,
    // nothing goes through the ground, and finer ground that comes on the way makes no jump. The held point stays under the pointer.
    { double worst=0, off=0; std::string where; int seen=0; constexpr double kPi=genesis::planet::kPi;
      for(double R:{3.39e6,1.737e6,6.371e6}) for(double tilt:{.3,.9,1.2,1.4}) for(double dist:{8.,60.,900.,9000.}) for(int how=0;how<6;++how) for(double lat:{14.505,-30.}) for(bool fresh:{false,true}) {
          Space one; B b; b.id="hills"; b.look=B::Globe; b.radius=R; one.bodies.push_back(b); Hills h(one); h.date=w.date; h.finest=fresh ? dist*.2 : 0; const double heading=how%2 ? 2.6 : .3; const double py[]={-.5,0,.38};
          const std::string what="hills, "+std::to_string(dist)+" m, tilt "+std::to_string(tilt)+", "+(how<3 ? "pointer at "+std::to_string(py[how]) : how==3 ? "wheel alone" : how==4 ? "hand" : "sticks")+(fresh ? ", finer ground comes" : "");
          Course c; Spot at; at.direction=genesis::planet::direction(lat,-130.514); at.distance=dist; at.tilt=tilt; at.heading=heading; c.start(h,0,at); for(int k=0;k<60;++k) c.step(h,dt); const Course::Aim aim{.2,how<3 ? py[how] : 0,Course::kLens*1.6,Course::kLens}; Vec e1, e2, z1, z2, p; double shake=0;
          for(int k=0;k<440;++k) { if(fresh && k==60) h.finest=0; const int f=k<100 ? -1 : k>=200 && k<300 ? 1 : 0; if(f && k%5==0) { if(how<3) c.wheel(f*.1,aim); else if(how==3) c.wheel(f*.1); } if(how==4 && k<300) c.pan(1.5,3,H); if(how==5) c.drive(0,k<300 ? .7 : 0,dt); c.step(h,dt);
              const Axes a=h.anchor(0).axes; const View& v=c.view(); const Vec e=a.in(v.eye), z=a.in(v.axes.z); const double r=length(e), high=r-R-h.ground(0,e*(1/r),0); if(high<=0) { fail(what+": through the ground, frame "+std::to_string(k)); break; }
              if(k>1 && !(fresh && k>=59 && k<90)) { const double s=std::max(length(e-e1*2+e2)/std::clamp(high*8,.02,std::max(v.focus,.02))*20,length(z-z1*2+z2)*180/kPi); if(s>shake) shake=s; }
              else if(k>1 && length(e-e1)>std::max(v.focus,high*8)*.35) fail(what+": a leap when finer ground comes");
              if(how<3 && c.held(p) && !fresh) { ++seen; const Vec d=a.out(p)-v.eye; const double n=-dot(d,v.axes.z); off=std::max(off,std::hypot((dot(d,v.axes.x)/n/aim.wide+v.lens[0]-aim.x)*720,(dot(d,v.axes.y)/n/aim.tall+v.lens[1]-aim.y)*450)); }
              e2=e1; e1=e; z2=z1; z1=z; }
          if(shake>worst) { worst=shake; where=what; } if(shake>2) fail(what+": shakes, "+std::to_string(shake)); }
      // From a ridge to a slope half a kilometre away: the first click must not throw the eye up.
      { struct Ridge final : SpaceWorlds { using SpaceWorlds::SpaceWorlds; Vec at, on; double ground(int, Vec d, double) const override { const double x=dot(d-at,on)*6.371e6; return x>0 ? std::max(-x*.6,-400.) : 0; } };
        Space one; B b; b.id="ridge"; b.look=B::Globe; b.radius=6.371e6; one.bodies.push_back(b); Ridge h(one); h.date=w.date; h.at=genesis::planet::direction(20,30); const Vec e=genesis::planet::normalize(cross(Vec{0,1,0},h.at)); h.on=cross(h.at,e);
        Course c; Spot at; at.direction=h.at; at.distance=8; at.tilt=1.2; c.start(h,0,at); for(int k=0;k<60;++k) c.step(h,dt); const Course::Aim aim{.1,.2,Course::kLens*1.6,Course::kLens}; const auto high=[&] { return length(c.view().eye); }; double most=0, was=high(); Vec p; double far=0, last=0; const auto over=[&] { const Vec e=h.anchor(0).axes.in(c.view().eye); const double r=length(e); return r-6.371e6-h.ground(0,e*(1/r),0); }; const double before=over();
        for(int k=0;k<500;++k) { if(k<200 && k%5==0) c.wheel(k<100 ? -.1 : .1,aim); c.step(h,dt); if(c.held(p)) { last=length(h.anchor(0).axes.out(p)-c.view().eye); if(k<100) far=std::max(far,last); } if(k<100) most=std::max(most,high()-was); was=high(); }
        if(far<200) fail("the ridge: no far point held, "+std::to_string(far)); if(most>.3) fail("the ridge: a click throws the eye up by "+std::to_string(most)+" m"); if(over()>before*1.2+std::max(last-far,0.)*.4 || over()<before*.5) fail("the ridge: in and out again ends at "+std::to_string(over())+" m, not "+std::to_string(before)); }
      // Down to a centimetre on any solid body, at any slope of the look, and to a stone on the way, never into it.
      { struct Pebble final : SpaceWorlds { using SpaceWorlds::SpaceWorlds; Vec at; double size=0, late=0; double stone(int, Vec eye, Vec d, double far) const override { if(!(size>0) || (late>0 && length(eye-at)>late)) return -1; const Vec o=eye-at; const double m=dot(o,d), q=m*m-(dot(o,o)-size*size); if(q<0) return -1; const double t=-m-std::sqrt(q); return t>0 && t<far ? t : -1; } };
        double least=9, most=0;
        for(double R:{250.,2.5e5,1.7374e6,2.4103e6,3.39e6,6.371e6}) for(double tilt:{0.,.5,1.,1.3}) for(double size:{0.,.03,.4}) for(double late:{0.,1.}) {
            Space one; B b; b.id="rock"; b.look=B::Globe; b.radius=R; one.bodies.push_back(b); Pebble h(one); h.date=w.date; Course c; Spot at; at.direction=genesis::planet::direction(14.7,-56); at.distance=4; at.tilt=tilt; at.heading=1; c.start(h,0,at); for(int k=0;k<60;++k) c.step(h,dt);
            const Axes a=h.anchor(0).axes; h.at=at.direction*(R+size*.5); h.size=size; h.late=late; const Course::Aim aim{0,0,Course::kLens*1.6,Course::kLens}; const std::string what="down to "+std::to_string(R)+" m, tilt "+std::to_string(tilt)+", stone "+std::to_string(size); Vec was=a.in(c.view().eye); double end=9;
            for(int k=0;k<900;++k) { if(k<800 && k%4==0) c.wheel(-.12,aim); c.step(h,dt); const Vec e=a.in(c.view().eye); if(length(e)<=R) { fail(what+": through the ground"); break; } if(size>0 && length(e-h.at)<=size) { fail(what+": into the stone"); break; } end=size>0 ? length(e-h.at)-size : length(e)-R; if(size>0) end=std::min(end,length(e)-R); }
            least=std::min(least,end); most=std::max(most,end); if(end>.0125) fail(what+": stops at "+std::to_string(end)+" m"); }
        // The rough ground gives way to the true one while the eye is at it, lower or higher: it stays at its centimetre, and in the very frame the camera goes with it.
        struct Late final : SpaceWorlds { using SpaceWorlds::SpaceWorlds; double at=0; double ground(int, Vec, double) const override { return at; } };
        for(double by:{-334.,-.4,.3,250.}) for(double tilt:{.5,1.2}) for(int when:{300,498,505,515,560,600}) { Space one; B b; b.id="late"; b.look=B::Globe; b.radius=6.371e6; one.bodies.push_back(b); Late h(one); h.date=w.date; Course c; Spot at; at.direction=genesis::planet::direction(23,5); at.distance=3; at.tilt=tilt; c.start(h,0,at); for(int k=0;k<60;++k) c.step(h,dt);
            const Course::Aim aim{0,0,Course::kLens*1.6,Course::kLens}; const auto over=[&] { return length(c.view().eye)-6.371e6-h.at; };
            for(int k=0;k<900;++k) { if(k<500 && k%4==0) c.wheel(-.12,aim); if(k==when) h.at=by; const double was=over()+(k==when ? by : 0); c.step(h,dt); if(std::fabs(over()-was)>.5) { fail("late ground: the eye leaps "+std::to_string(over()-was)+" m over it in a frame, frame "+std::to_string(when)+", by "+std::to_string(by)); break; } if(over()<=0) { fail("late ground: through it"); break; } } if(over()>.0125) fail("late ground: the eye hangs at "+std::to_string(over())+" m, frame "+std::to_string(when)+", by "+std::to_string(by)); }
        // Land that comes little by little, while the wheel leads down: a mountain grows through the place or a hollow opens. The way goes on over it, the look stays.
        for(double by:{7055.,900.,-900.}) for(double steep:{0.,.5}) for(int over:{30,150}) { struct Grows final : SpaceWorlds { using SpaceWorlds::SpaceWorlds; Vec at, on; double k=0, by=0, steep=0; double ground(int, Vec d, double) const override { return k*(by+dot(d-at,on)*6e6*steep); } };
            Space one; B b; b.id="grows"; b.look=B::Globe; b.radius=6e6; one.bodies.push_back(b); Grows h(one); h.date=w.date; h.by=by; h.steep=steep; h.at=genesis::planet::direction(36.8,31.7); h.on=genesis::planet::normalize(cross(Vec{0,1,0},h.at)); Course c; Spot at; at.direction=h.at; at.distance=652; at.tilt=.87; c.start(h,0,at); for(int k=0;k<60;++k) c.step(h,dt);
            const Course::Aim aim{.1,-.1,Course::kLens*1.6,Course::kLens}; double least=9, end=0; const Vec look=c.view().axes.z; for(int k=0;k<1000;++k) { if(k<800 && k%5==0) c.wheel(-.1,aim); if(k>20) h.k=course::smooth(0,1,(k-20.)/over); c.step(h,dt); const Vec e=h.anchor(0).axes.in(c.view().eye); const double r=length(e); end=r-6e6-h.ground(0,e*(1/r),0); if(end<=0) { fail("growing land: through it"); break; } if(k<20+over) least=std::min(least,dot(c.view().axes.z,look)); }
            const std::string what="land grows by "+std::to_string(by)+" m in "+std::to_string(over)+" frames, slope "+std::to_string(steep); if(end>.05) fail(what+": the wheel stops at "+std::to_string(end)+" m"); if(least<std::cos(.12)) fail(what+": the look turns by "+std::to_string(std::acos(least)*57.3)); }
        // Among hills on hills, wherever the pointer is: the eye goes along the look by steps that fit its height, nothing throws it up or aside, and once the wheel
        // stands it stands. Low over the ground a few clicks once led hundreds of metres away, and a second after the wheel the camera slid aside by half its height.
        for(int run=0;run<240;++run) {
            const auto r=[&,i=0]() mutable { const double x=std::sin((run+1)*12.9898+(++i)*78.233)*43758.5453; return x-std::floor(x); }; auto roll=r;
            Space one; B b; b.id="hills"; b.look=B::Globe; b.radius=6.3e6; one.bodies.push_back(b); Hills h(one); h.date=w.date; Course c; Spot at; at.direction=genesis::planet::direction(61.9,-66+run*.01); at.distance=std::pow(10,.5+1.8*roll()); at.tilt=1.5*roll(); at.heading=6.28*roll(); c.start(h,0,at); for(int k=0;k<60;++k) c.step(h,dt);
            const auto eye=[&] { return h.anchor(0).axes.in(c.view().eye); }; const auto high=[&](Vec e) { const double l=length(e); return l-b.radius-h.ground(0,e*(1/l),0); }; const std::string what="wheel among hills, run "+std::to_string(run);
            for(int group=0;group<8;++group) {
                const Course::Aim aim{1.8*roll()-.9,1.8*roll()-.9,Course::kLens*1.6,Course::kLens}; const int clicks=1+int(5*roll()); const Vec from=eye(); Vec was=from, rest=from; const double a=std::max(high(from),.05); double knock=0, slid=0;
                for(int k=0;k<clicks*6+110;++k) { if(k<clicks*6 && k%6==0) c.wheel(-.13,aim); c.step(h,dt); const Vec e=eye(); knock=std::max(knock,length(e-was)/std::max(high(e),.05)); was=e; if(k==clicks*6+45) rest=e; if(k>clicks*6+45) slid=std::max(slid,length(e-rest)); }
                if(knock>.4) fail(what+": a knock of "+std::to_string(knock)+" heights"); if(length(was-from)>a*clicks*2.5+.05) fail(what+": "+std::to_string(clicks)+" clicks lead "+std::to_string(length(was-from))+" m away from "+std::to_string(a)+" m");
                if(slid>std::max(high(was),.05)*.05) fail(what+": slides "+std::to_string(slid)+" m after the wheel, "+std::to_string(high(was))+" m high");
            } }
        // The way down in one go from high above, with a hand that never rests: the pointer stands, wanders, leaps to another place, or there is none (the buttons, the slider);
        // over hills, down a crater, over terraces, on worlds large and small, at any slope of the look. No picture is more than a part of the height away from the last one.
        // What was held from high above once turned the whole camera round the body near the ground: a leap of nine heights in a frame.
        struct Land final : SpaceWorlds { using SpaceWorlds::SpaceWorlds; int kind=0; Vec at; double R=1;
            double ground(int, Vec d, double) const override { const Vec p=d*R; double h=0, a=kind==3 ? 500 : kind==1 ? 25 : 120, l=kind==3 ? 3000 : kind==1 ? 300 : 1800;
                for(int o=0;o<11;++o) { h+=a*std::sin(p.x/l*6.28+o*1.7)*std::cos(p.y/l*6.28+o*.9)*std::sin(p.z/l*6.28+1.1*o+.6); a*=.52; l*=.5; }
                if(kind==1) { const double r=length(d-at)*R; h+=r<500 ? 0 : r<1000 ? (r-500)*1.6 : std::max(800-(r-1000)*.5,-400.); }
                if(kind==2) { const double n=std::floor(h/40); h=n*40+40*course::smooth(.85,1,h/40-n); } return h; } };
        // The planet turns under all this, and now and then the page hangs for a second and a half: 700 m of the ground of an Earth go by in that picture. The eye stands over its place all the same.
        const auto tick=[&](Land& h, Course& c, int k) { h.date+=(k%50==17 ? 1.5 : dt)/86400; c.step(h,dt); };
        double leapt=0, turned=0; const char* hands[]={"stands","wanders","leaps","is not there"};
        for(int run=0;run<1600;++run) {
            const auto r=[&,i=0]() mutable { const double x=std::sin((run+1)*12.9898+(++i)*78.233)*43758.5453; return x-std::floor(x); }; auto roll=r; const double sizes[]={6.3e6,3.39e6,1.7374e6,2.5e5};
            Space one; B b; b.id="land"; b.look=B::Globe; b.pole[1]=66; b.pole[3]=361; b.radius=sizes[int(4*roll())]; one.bodies.push_back(b); Land h(one); h.date=w.date; h.R=b.radius; h.kind=run%4; h.at=genesis::planet::direction(42.6,160.9); const int hand=run/4%4;
            Course c; Spot at; at.direction=course::unit(h.at+Vec{roll()-.5,roll()-.5,roll()-.5}*(1600/h.R)); at.distance=std::pow(10,.7+4.3*roll()); at.tilt=1.5*roll(); at.heading=6.28*roll(); c.start(h,0,at); for(int k=0;k<60;++k) c.step(h,dt);
            const auto eye=[&] { return h.anchor(0).axes.in(c.view().eye); }; const auto high=[&](Vec e) { const double l=length(e); return l-h.R-h.ground(0,e*(1/l),0); };
            Course::Aim aim{1.6*roll()-.8,1.6*roll()-.8,Course::kLens*1.6,Course::kLens}; const int every=1+int(8*roll()); const double push=every<3 ? .03 : .13; Vec was=eye(), look=c.view().axes.z; double leap=0, turn=0;
            for(int k=0;k<560;++k) { const bool on=k%240<120; if(hand==1) { aim.x+=.004*std::sin(k*.05); aim.y+=.004*std::cos(k*.037); } if(hand==2 && on && k%30==0) { aim.x=1.6*roll()-.8; aim.y=1.6*roll()-.8; }
                if(on && k%every==0) { if(hand==3) c.wheel(-push); else c.wheel(-push,aim); } tick(h,c,k); const Vec e=eye(), z=c.view().axes.z; const double over=high(e); if(over<=0) { leap=1e9; break; }
                leap=std::max(leap,length(e-was)/std::max({over,high(was),.05})); turn=std::max(turn,2*std::asin(std::min(1.,length(z-look)/2))*57.3); was=e; look=z; }
            leapt=std::max(leapt,leap); turned=std::max(turned,turn);
            if(leap>.6 || turn>5.5) fail("down in one go, run "+std::to_string(run)+", land "+std::to_string(h.kind)+", the pointer "+hands[hand]+": a leap of "+std::to_string(leap)+" heights, a turn of "+std::to_string(turn)+" degrees"); }
        std::printf("down in one go: at most %.2f heights and %.2f degrees a frame\n",leapt,turned);
        // The page moves the date by several seconds at once (run%7==3: time is sped up and the scene tells the camera itself), whatever the camera does then: takes hold, comes nearer, lets go. The eye stays with the ground.
        double thrown=0;
        for(int run=0;run<240;++run) {
            Space one; B b; b.id="land"; b.look=B::Globe; b.radius=6.371e6; b.pole[3]=360.9856; one.bodies.push_back(b); Land h(one); h.date=w.date; h.R=b.radius; h.at=genesis::planet::direction(46.5,8); Course c; Spot at; at.direction=h.at; at.distance=run%2 ? 1500 : 300; at.tilt=run%3 ? 1.13 : .3; c.start(h,0,at); for(int k=0;k<60;++k) c.step(h,dt);
            const Course::Aim aim{.1,-.1,Course::kLens*1.6,Course::kLens}; Vec was=h.anchor(0).axes.in(c.view().eye); double most=0;
            for(int k=0;k<200;++k) { if(k<20 && k%4==0) { if(run%5) c.wheel(-.2,aim); else c.wheel(-.2); } if(k==run%120) { const Axes a=h.anchor(0).axes; h.date+=6./86400; if(run%7==3) { const Axes n=h.anchor(0).axes; c.carry(n.y,std::atan2(dot(cross(a.x,n.x),n.y),dot(a.x,n.x)),0); } } c.step(h,dt); const Vec e=h.anchor(0).axes.in(c.view().eye); most=std::max(most,length(e-was)); was=e; }
            thrown=std::max(thrown,most); if(most>at.distance*.3) fail("the date moved in frame "+std::to_string(run%120)+": the eye was thrown "+std::to_string(most)+" m"); }
        std::printf("the date moves by six seconds: a step of %.1f m at most\n",thrown);
        // A drag and a turn of the head over hills, however flat the look: neither throws the eye. Along a flat look a turn once went round a point kilometres ahead,
        // and the eye flew over the mountains by eight of its heights in a frame.
        double dragged=0, swung=0, still=0;
        for(int run=0;run<800;++run) {
            const auto r=[&,i=0]() mutable { const double x=std::sin((run+1)*12.9898+(++i)*78.233)*43758.5453; return x-std::floor(x); }; auto roll=r; const double sizes[]={6.3e6,3.39e6,1.7374e6,2.5e5};
            Space one; B b; b.id="land"; b.look=B::Globe; b.pole[1]=66; b.pole[3]=361; b.radius=sizes[int(4*roll())]; one.bodies.push_back(b); Land h(one); h.date=w.date; h.R=b.radius; h.kind=run%4; h.at=genesis::planet::direction(42.6,160.9); const bool turn=run/4%2, after=run/8%2;
            Course c; Spot at; at.direction=course::unit(h.at+Vec{roll()-.5,roll()-.5,roll()-.5}*(1600/h.R)); at.distance=std::pow(10,1+3.5*roll()); at.tilt=1.4*roll(); at.heading=6.28*roll(); c.start(h,0,at); for(int k=0;k<60;++k) c.step(h,dt);
            if(after) { const Course::Aim aim{roll()-.5,roll()-.5,Course::kLens*1.6,Course::kLens}; for(int k=0;k<70;++k) { if(k<25) c.wheel(-.03,aim); tick(h,c,k); } }
            const auto eye=[&] { return h.anchor(0).axes.in(c.view().eye); }; const auto high=[&](Vec e) { const double l=length(e); return l-h.R-h.ground(0,e*(1/l),0); }; const double way=6.28*roll(), part=3+8*roll(); Vec was=eye(); double leap=0, rest=0;
            for(int k=0;k<120;++k) { if(k<50) { if(turn) c.turn(h,part*std::cos(way),part*std::sin(way)); else c.pan(part*std::cos(way),part*std::sin(way),H); } tick(h,c,k); const Vec e=eye(); const double over=high(e), by=length(e-was)/std::max({over,high(was),.05}); if(over<=0) { leap=1e9; break; } leap=std::max(leap,by); if(k>70) rest=std::max(rest,by); was=e; }
            (turn ? swung : dragged)=std::max(turn ? swung : dragged,leap); still=std::max(still,rest);
            if(leap>1 || rest>.03) fail(std::string(turn ? "a turn" : "a drag")+(after ? " after the wheel" : "")+" over hills, run "+std::to_string(run)+": a leap of "+std::to_string(leap)+" heights, "+std::to_string(rest)+" after the hand"); }
        std::printf("over hills in a frame: a drag %.2f heights, a turn %.2f, %.3f when the hand is gone\n",dragged,swung,still);
        // What is seen under the pointer when the wheel begins stays under it, nearer and farther. The point is looked for here, finer than the camera does, and not asked of it.
        double most1=0, all1=0; int begun=0;
        for(int run=0;run<360;++run) {
            const auto r=[&,i=0]() mutable { const double x=std::sin((run+1)*12.9898+(++i)*78.233)*43758.5453; return x-std::floor(x); }; auto roll=r; const double sizes[]={6.3e6,3.39e6,1.7374e6,2.5e5};
            Space one; B b; b.id="land"; b.look=B::Globe; b.pole[1]=66; b.pole[3]=361; b.radius=sizes[int(4*roll())]; one.bodies.push_back(b); Land h(one); h.date=w.date; h.R=b.radius; h.kind=run%4; h.at=genesis::planet::direction(42.6,160.9);
            Course c; Spot at; at.direction=course::unit(h.at+Vec{roll()-.5,roll()-.5,roll()-.5}*(1600/h.R)); at.distance=std::min(std::pow(10,.7+5*roll()),h.R*.2); at.tilt=1.4*roll(); at.heading=6.28*roll(); c.start(h,0,at); for(int k=0;k<60;++k) c.step(h,dt);
            for(int go=0;go<8;++go) {
                const int way=roll()<.5 ? -1 : 1; const bool pad=roll()<.5; const Course::Aim aim{1.6*roll()-.8,1.6*roll()-.8,Course::kLens*1.6,Course::kLens}; const int clicks=3+int(8*roll()); const Axes a=h.anchor(0).axes; const View v0=c.view();
                const Vec e=a.in(v0.eye), d=a.in(course::unit(v0.axes.x*((aim.x-v0.lens[0])*aim.wide)+v0.axes.y*((aim.y-v0.lens[1])*aim.tall)-v0.axes.z)); const auto over=[&](double t) { const Vec p=e+d*t; const double l=length(p); return l-h.R-h.ground(0,p*(1/l),0); };
                double t=0, was=0, hit=-1; for(int k=0;k<4000 && t<h.R;++k) { const double o=over(t); if(o<=0) { for(int q=0;q<50;++q) { const double m=(was+t)/2; (over(m)>0 ? was : t)=m; } hit=was; break; } was=t; t+=std::max(o*.3,t*.002+.002); }
                const Vec p=e+d*hit; double last=0; if(hit>0) ++begun;
                for(int k=0;k<clicks*6+48;++k) { if(k<clicks*6 && (pad || k%6==0)) c.wheel(way*(pad ? .02 : .16),aim); tick(h,c,k); if(hit<=0) continue; const View& v=c.view(); const Vec q=h.anchor(0).axes.out(p)-v.eye; if(length(q)<.03 || length(v.eye)>h.R*1.5) break;
                    const double z=-dot(q,v.axes.z), off=z>0 ? std::hypot((dot(q,v.axes.x)/z/aim.wide+v.lens[0]-aim.x)*720,(dot(q,v.axes.y)/z/aim.tall+v.lens[1]-aim.y)*450) : 9999; most1=std::max(most1,std::fabs(off-last)); all1=std::max(all1,off); last=off;
                    if(std::fabs(off)>30) { fail("under the pointer, run "+std::to_string(run)+", go "+std::to_string(go)+(way<0 ? " in" : " out")+": "+std::to_string(off)+" pixels away, "+std::to_string(hit)+" m off"); break; } } } }
        if(most1>5) fail("under the pointer: a step of "+std::to_string(most1)+" pixels"); if(begun<2000) fail("under the pointer: only "+std::to_string(begun)+" points");
        std::printf("under the pointer: %d points, at most %.1f pixels a frame, %.1f in all\n",begun,most1,all1);
        // The pointer beside a ball: the ball grows under it, and from then on the wheel leads to what is there. In the sky over the ground: to the horizon on that side.
        { Space one; B b; b.id="ball"; b.look=B::Globe; b.radius=1.7374e6; one.bodies.push_back(b); SpaceWorlds h(one); h.date=w.date; Course c; c.start(h,0); for(int k=0;k<60;++k) c.step(h,dt); const Course::Aim aim{.6,.1,Course::kLens*1.6,Course::kLens}; Vec p; bool took=false; double off=0;
          for(int k=0;k<700;++k) { if(k<400 && k%5==0) c.wheel(-.1,aim); c.step(h,dt); if(!c.held(p)) continue; took=true; const View& v=c.view(); const Vec d=h.anchor(0).axes.out(p)-v.eye; const double n=-dot(d,v.axes.z); off=std::max(off,std::hypot((dot(d,v.axes.x)/n/aim.wide+v.lens[0]-aim.x)*720,(dot(d,v.axes.y)/n/aim.tall+v.lens[1]-aim.y)*450)); }
          if(!took || off>2) fail("beside a ball: "+std::string(took ? "held off by " : "never held ")+std::to_string(off)); }
        for(double side:{-.6,.6}) { Space one; B b; b.id="plain"; b.look=B::Globe; b.radius=1.7374e6; one.bodies.push_back(b); SpaceWorlds h(one); h.date=w.date; Course c; Spot at; at.direction=genesis::planet::direction(10,20); at.distance=300; at.tilt=1.4; c.start(h,0,at); for(int k=0;k<60;++k) c.step(h,dt);
          const Axes a=c.view().axes; const Vec from=c.view().eye; const Course::Aim aim{side,.9,Course::kLens*1.6,Course::kLens}; for(int k=0;k<200;++k) { if(k<60 && k%5==0) c.wheel(-.1,aim); c.step(h,dt); }
          const Vec went=c.view().eye-from; const double ahead=-dot(went,a.z), aside=dot(went,a.x); if(!(ahead>30) || std::fabs(aside/ahead-side*aim.wide)>.1) fail("pointer in the sky: went "+std::to_string(ahead)+" ahead, "+std::to_string(aside)+" aside"); }
        // A crater with steep walls and a lake in it: down to the lake the eye stays in it and is never thrown out over the rim.
        { struct Crater final : SpaceWorlds { using SpaceWorlds::SpaceWorlds; Vec at; double ground(int, Vec d, double) const override { const double r=length(d-at)*6e6; return r<700 ? 0 : r<800 ? (r-700)*8 : std::max(800-(r-800)*.4,0.); } };
          for(double tilt:{0.,.4,.8,1.1}) for(double y:{-.6,0.,.5}) for(double x:{-.6,.3}) { Space one; B b; b.id="crater"; b.look=B::Globe; b.radius=6e6; one.bodies.push_back(b); Crater h(one); h.date=w.date; h.at=genesis::planet::direction(36.8,31.7); Course c; Spot at; at.direction=h.at; at.distance=6000; at.tilt=tilt; c.start(h,0,at); for(int k=0;k<60;++k) c.step(h,dt);
            const Course::Aim aim{x,y,Course::kLens*1.6,Course::kLens}; const auto place=[&](double& r, double& high) { const Vec e=h.anchor(0).axes.in(c.view().eye); const double l=length(e); r=length(e*(1/l)-h.at)*6e6; high=l-6e6; }; double r, high, was, step=0; place(r,was); bool in=false;
            for(int k=0;k<1500;++k) { if(k<1100 && k%5==0) c.wheel(-.1,aim); c.step(h,dt); place(r,high); step=std::max(step,high-was); was=high; if(high<700 && r<700) in=true; if(in && (r>800 || high>805)) { fail("crater: thrown out, "+std::to_string(r)+" m from the middle, "+std::to_string(high)+" m up, tilt "+std::to_string(tilt)+", pointer "+std::to_string(x)+" "+std::to_string(y)); break; } }
            if(step>3) fail("crater: up by "+std::to_string(step)+" m in a frame, tilt "+std::to_string(tilt)+", pointer "+std::to_string(x)+" "+std::to_string(y)); } }
        // From orbit in and out again by the same strokes, clicks, trackpad or fingers, in quick pictures and slow ones: it ends where it began.
        for(double from:{0.,1.05,1.17,1.6}) for(int way=0;way<3;++way) for(double frame:{dt,.05}) { Space one; B b; b.id="orbit"; b.look=B::Globe; b.radius=6.371e6; one.bodies.push_back(b); SpaceWorlds h(one); h.date=w.date; Course c; c.start(h,0); c.step(h,dt);
            if(from>0) { Spot at; at.direction=genesis::planet::direction(20,30); at.distance=c.spot().distance*from; c.start(h,0,at); } for(int k=0;k<120;++k) c.step(h,frame); const double was=c.spot().distance; const Course::Aim aim{0,0,Course::kLens*1.6,Course::kLens};
            const auto go=[&](double by) { for(int k=0;k<(way ? 40 : 5);++k) { if(way==2) c.zoom(h,std::exp(by*.025),aim); else c.wheel(by*(way ? .025 : .2),aim); for(int i=0;i<(way ? 1 : 6);++i) c.step(h,frame); } for(int k=0;k<200;++k) c.step(h,frame); };
            go(-1); const double low=c.spot().distance; go(1); if(!(low<was*.5) || std::fabs(c.spot().distance/was-1)>.01) fail("orbit: in and out again from "+std::to_string(was/1e3)+" km ends at "+std::to_string(c.spot().distance/1e3)+" km, way "+std::to_string(way)+", frame "+std::to_string(frame)); }
        // A table mountain, its wall a metre wide from the plain to the top. Drawn against it by hand, slowly, fast and in pictures a twentieth of a second long, straight and
        // at a slant: the eye never stands in the rock, never leaps up the wall in one picture, goes along it, and is on the top in the end.
        { struct Table final : SpaceWorlds { using SpaceWorlds::SpaceWorlds; Vec at, on; double tall=120; double ground(int, Vec d, double) const override { return std::clamp(dot(d-at,on)*6e6,0.,1.)*tall; } }; double most=0, least=1e9; int walls=0; std::string worst;
          for(double tall:{15.,120.,900.}) for(double far:{12.,60.,300.}) for(double tilt:{.5,1.1,1.45}) for(double aside:{0.,8.}) for(double hand:{2.,9.}) for(double frame:{dt,.05}) {
            Space one; B b; b.id="table"; b.look=B::Globe; b.radius=6e6; one.bodies.push_back(b); Table h(one); h.date=w.date; h.tall=tall; h.at=genesis::planet::direction(36.8,31.7); h.on=genesis::planet::normalize(cross(Vec{0,1,0},h.at)); const Vec wall=genesis::planet::normalize(cross(h.at,h.on));
            const std::string what="table of "+std::to_string(tall)+" m, from "+std::to_string(far)+" m, tilt "+std::to_string(tilt)+", hand "+std::to_string(aside)+" "+std::to_string(hand)+", frame "+std::to_string(frame);
            Course c; Spot at; at.direction=genesis::planet::normalize(h.at-h.on*(far*.4/6e6)); at.distance=far; at.tilt=tilt; at.heading=kPi/2; c.start(h,0,at); for(int k=0;k<60;++k) c.step(h,dt);
            const auto place=[&](double& x, double& y, double& over, double& high) { const Vec e=h.anchor(0).axes.in(c.view().eye); const double l=length(e); const Vec d=e*(1/l); x=dot(d-h.at,h.on)*6e6; y=dot(d-h.at,wall)*6e6; high=l-6e6; over=high-h.ground(0,d,0); };
            double x, y, over, high, was, from, y0; place(x,y0,over,was); from=x; const double start=was; double step=0, leapt=0;
            for(int k=0;k<9000 && x<far*.5+5;++k) { c.pan(aside,hand,H); c.step(h,frame); place(x,y,over,high); step=high-was; was=high; if(over<.004) { fail(what+": in the rock by "+std::to_string(-over)+" m, frame "+std::to_string(k)); break; } if(step>leapt) leapt=step; if(std::fabs(c.view().altitude-over)>.05+over*.01) { fail(what+": says "+std::to_string(c.view().altitude)+" m, is "+std::to_string(over)); break; } }
            if(!(from<0)) continue; if(x<1) { fail(what+": does not come up, stands "+std::to_string(x)+" m from the wall"); continue; } ++walls; least=std::min(least,over);
            const double way=std::max(tall-start,0.); if(leapt>way*(frame>.02 ? .4 : .2)+std::max(start,2.)*.45) fail(what+": up by "+std::to_string(leapt)+" m in a frame"); if(way>0 && leapt/way>most && way>5) { most=leapt/way; worst=what; } if(aside>0 && !(std::fabs(y-y0)>5)) fail(what+": does not go along the wall");
            for(int k=0;k<200;++k) c.step(h,frame); place(x,y,over,high); if(over<.004 || c.moving()) fail(what+": does not come to rest on the top"); }
          std::printf("table mountains: %d times up the wall, at most %.2f of it in a frame (%s)\n",walls,most,worst.c_str()); }
        std::printf("the wheel goes down to %.1f..%.1f cm over ground and stones\n",least*100,most*100); }
      if(!seen) fail("hills: nothing held"); if(off>8) fail("hills: the point leaves the pointer by "+std::to_string(off)+" pixels"); std::printf("hills: the worst knock %.2f (%s), the held point at most %.2f pixels off\n",worst,where.c_str(),off); }
    // Belts and clouds of comets have no ground. The way to them never goes by the Sun, there they stay, and the hand turns them as it turns a planet:
    // half the height of the picture is the same angle for everything that is met from its overview, and the horizon stays level.
    { const auto belt=[&](double m) { Spot at; at.direction=genesis::planet::direction(28,0); at.distance=m; return at; }; double least=9, most=0, near=9, jump=0, turn=0;
      Space far; { B b; b.id="hole"; b.look=B::Hole; b.radius=3e10; b.fit=10; far.bodies.push_back(b); } Test h(far); h.date=w.date;
      const auto drag=[&](const Worlds& w, int i, double m, const std::string& what) {
          for(int side=0;side<2;++side) { Course c; if(m>0) c.start(w,i,belt(m)); else { Spot at; at.direction=genesis::planet::direction(5,0); c.start(w,i); c.step(w,dt); at.distance=c.spot().distance; c.start(w,i,at); } for(int k=0;k<200;++k) c.step(w,dt);
              const Axes a=w.anchor(i).axes; if(m>0 && std::fabs(c.spot().distance/m-1)>1e-6) fail(what+": does not stay in its overview");
              const auto to=[&] { const Vec e=a.in(c.view().eye); return std::pair{std::atan2(-e.z,e.x),std::asin(e.y/length(e))}; }; const auto was=to(); Watch one; one.see(w,c.view(),what);
              for(int k=0;k<45;++k) { if(side) c.pan(0,5,H); else c.pan(10,0,H); c.step(w,dt); one.see(w,c.view(),what); if(std::fabs(a.in(c.view().axes.x).y)>1e-3) fail(what+": the horizon leans"); }
              const auto is=to(); const double angle=side ? std::fabs(is.second-was.second)*2 : std::fabs(course::wrap(is.first-was.first)); if(one.turn>6) fail(what+": the hand turns it by "+std::to_string(one.turn)+" degrees in a frame");
              if(side && was.second+angle>1.4) continue; least=std::min(least,angle); most=std::max(most,angle);
          } };
      for(double m:{1.5e12,3.5e12,1.1e13}) drag(w,sun,m,"belt at "+std::to_string(m/1e9)+" million km");
      for(int i:{sun,earth,moon,saturn,mars,iss,voyager,other}) drag(w,i,0,name(i)); drag(h,0,0,"black hole");
      // The same stroke from close by to as far as the wheel goes, met directly or by the wheel with the pointer aside: never faster than in the overview.
      { double fast=0, full=0; std::string who; const auto stroke=[&](const Worlds& w, int i, const std::string& body) {
            const double R=w.anchor(i).radius; Course o; o.start(w,i); o.step(w,dt); const double over=o.spot().distance;
            for(double m:{R*.05,R,over,over*20,over*500,1.1e13}) for(int free=0;free<2;++free) { if(m>1.2e13) continue; const std::string what=body+" from "+std::to_string(m/1e3)+" km"+(free ? ", after the wheel" : ""); Course c; Spot at; at.direction=genesis::planet::direction(15,20); at.distance=m; c.start(w,i,at); for(int k=0;k<5;++k) c.step(w,dt);
                if(free) { const Course::Aim aim{.21,-.17,Course::kLens*1.6,Course::kLens}; for(int k=0;k<6;++k) { c.wheel(k<3 ? .1 : -.1,aim); for(int q=0;q<8;++q) c.step(w,dt); } for(int k=0;k<240;++k) c.step(w,dt); }
                const Axes a=w.anchor(i).axes; double all=0; Vec z=a.in(c.view().axes.z); for(int k=0;k<45;++k) { c.pan(10,k%2 ? 2 : -2,H); c.step(w,dt); const Vec n=a.in(c.view().axes.z); const double d=2*std::asin(std::min(1.,length(n-z)/2))*57.3; all+=d; z=n; if(d>fast) { fast=d; who=what; } if(d>2.2) { fail(what+": 10 pixels turn it by "+std::to_string(d)+" degrees"); break; } }
                full=std::max(full,all); if(m>=over*.99 && all<35) fail(what+": hardly turns, "+std::to_string(all)); if(m>=over*.99 && std::fabs(a.in(c.view().axes.x).y)>.02) fail(what+": the horizon leans by "+std::to_string(std::asin(a.in(c.view().axes.x).y)*57.3)); } };
        for(int i:{sun,earth,moon,moon-2,mars+1,saturn,iss,voyager,other,star}) stroke(w,i,name(i)); stroke(h,0,"black hole");
        { Space tiny; B b; b.id="grs1915"; b.look=B::Hole; b.radius=36.6e3; b.fit=10; tiny.bodies.push_back(b); Test t(tiny); t.date=w.date; stroke(t,0,"small black hole"); }
        // Whole systems of other stars from overlook() of examples/site/scene.js, any latitude and any place of the picture: one angle, and nothing goes on after the hand.
        { double least=9, most=0; const struct { const char* id; double R, m; } far[]={{"Proxima from 33.5 million km",1.073e8,3.354e10},{"Kepler-90",8.35e8,6.8e11},{"TRAPPIST-1",8.3e7,4.2e10},{"the Solar System",6.957e8,1.1e13},{"GRS 1915+105",3.66e4,1.3417e8},{"a pulsar",1.2e4,3e11}};
          for(const auto& q:far) for(double lat:{0.,24.,50.,-70.}) for(double part:{.37,.2,.12}) for(int H:{600,900,1400}) { Space one; B b; b.id=q.id; b.look=q.R<1e5 ? B::Hole : B::Star; b.radius=q.R; one.bodies.push_back(b); Test t(one); t.date=w.date;
              Course c; c.layout(.65,.46,part); Spot at; at.direction=genesis::planet::direction(lat,20); at.distance=q.m; c.start(t,0,at); for(int k=0;k<5;++k) c.step(t,dt);
              const Axes a=t.anchor(0).axes; const auto lon=[&] { const Vec e=a.in(c.view().eye); return std::atan2(-e.z,e.x); }; const double from=lon(); for(int k=0;k<H/2/10;++k) { c.pan(10,0,H); c.step(t,dt); } const double angle=std::fabs(course::wrap(lon()-from)); least=std::min(least,angle); most=std::max(most,angle);
              const Vec rest=c.view().eye; for(int k=0;k<60;++k) c.step(t,dt); if(length(c.view().eye-rest)>q.m*1e-6) fail(std::string(q.id)+": goes on turning after the hand"); }
          std::printf("whole systems: half a picture of the hand is %.1f to %.1f degrees\n",least*57.2958,most*57.2958); if(most/least>1.01) fail("whole systems turn by different angles"); }
        std::printf("a stroke of 10 pixels turns any body by at most %.2f degrees (%s), half a picture by at most %.0f\n",fast,who.c_str(),full); }
      if(most/least>1.35) fail("half a picture of the hand is from "+std::to_string(least*57.3)+" to "+std::to_string(most*57.3)+" degrees");
      for(double m:{1.5e12,3.5e12,1.1e13}) for(int from:{sun,earth,moon,iss,saturn,voyager}) for(int low=0;low<3;++low) {
          const std::string what=name(from)+(low==1 ? " from the ground" : low==2 ? " on the way elsewhere" : "")+" to a belt at "+std::to_string(m/1e9)+" million km"; Course c; Spot at; at.direction=genesis::planet::direction(20,30); at.distance=s.bodies[std::size_t(from)].radius*.02;
          if(low==1) c.start(w,from,at); else c.start(w,from); for(int k=0;k<5;++k) c.step(w,dt); if(low==2) { c.fly(w,from==sun ? earth : sun); for(int k=0;k<90;++k) c.step(w,dt); }
          const auto off=[&] { return length(c.view().eye+w.apart(c.view().body,sun)*-1); }; const double start=off(); double min=1e30; Watch one; one.see(w,c.view(),what); c.fly(w,sun,belt(m)); int frames=0;
          for(;frames<1500;++frames) { c.step(w,dt); one.see(w,c.view(),what); min=std::min(min,off()); if(!c.moving()) break; }
          const double share=min/std::min(start,m); if(from!=sun && low!=2) near=std::min(near,share); if(share<(from==sun || low==2 ? .7 : .85)) fail(what+": goes by the Sun, "+std::to_string(share)+" of the way it was away");
          if(c.moving() || c.body()!=sun || std::fabs(c.spot().distance/m-1)>1e-6) fail(what+": does not come"); jump=std::max(jump,one.jump); turn=std::max(turn,one.turn); if(one.jump>.35 || one.turn>6) fail(what+": a jump, "+std::to_string(one.jump)+", "+std::to_string(one.turn)+" degrees");
          if(low==0) { c.fly(w,sun); for(int k=0;k<1500;++k) c.step(w,dt); if(!c.inOverview()) fail(what+": no way back to the Sun"); }
      }
      // From every side of the Earth: from half of its orbit the straight way of a station leads through the planet.
      { const double date=w.date; double worst=0; for(double m:{1.5e12,1.1e13}) for(int to:{sun,moon,saturn}) for(int k=0;k<24;++k) {
          if(to!=sun && m>2e12) continue;
          w.date=date+k*(tau/s.bodies[std::size_t(iss)].n)/24; Course c; c.start(w,iss); for(int j=0;j<5;++j) c.step(w,dt); Watch one; const std::string what="iss, side "+std::to_string(k)+", to "+name(to); one.see(w,c.view(),what);
          if(to==sun) c.fly(w,sun,belt(m)); else c.fly(w,to); for(int j=0;j<1500 && c.moving();++j) { c.step(w,dt); one.see(w,c.view(),what); }
          worst=std::max(worst,one.jump); if(c.moving()) fail(what+": does not come"); if(one.jump>.35 || one.turn>6) fail(what+": a jump, "+std::to_string(one.jump)+", "+std::to_string(one.turn)+" degrees");
        } w.date=date; std::printf("from the station past the Earth: at most %.2f of the distance a frame\n",worst); }
      // The pointer at the belt itself: that part of it stays under the pointer, out again and on to a planet from there.
      for(double x:{-.5,.3,.7}) for(double y:{-.4,.35}) { Course c; c.start(w,sun,belt(1.5e12)); c.step(w,dt); const Course::Aim aim{x,y,Course::kLens*1.6,Course::kLens}; const std::string what="belt, pointer at "+std::to_string(x)+" "+std::to_string(y); Vec p; Watch one; one.see(w,c.view(),what);
          for(int f:{-1,1}) for(int k=0;k<20;++k) { c.wheel(f*.12,aim); for(int q=0;q<5;++q) { c.step(w,dt); one.see(w,c.view(),what); if(!c.held(p)) { fail(what+": lets go"); continue; } const View& v=c.view(); const Vec d=w.anchor(sun).axes.out(p)-v.eye; const double z=-dot(d,v.axes.z), e=std::hypot((dot(d,v.axes.x)/z/aim.wide+v.lens[0]-x)*720,(dot(d,v.axes.y)/z/aim.tall+v.lens[1]-y)*450); if(z<=0 || e>1) fail(what+": leaves the pointer by "+std::to_string(e)+" pixels"); } }
          for(int k=0;k<100;++k) { c.step(w,dt); one.see(w,c.view(),what); } c.fly(w,mars); double min=1e30; for(int k=0;k<1200;++k) { c.step(w,dt); one.see(w,c.view(),what); min=std::min(min,length(c.view().eye+w.apart(c.view().body,sun)*-1)); } if(c.flying() || c.body()!=mars) fail(what+": no way on to Mars"); if(min<1e11) fail(what+": to Mars by the Sun"); if(one.jump>.4 || one.turn>6) fail(what+": a jump on the way, "+std::to_string(one.jump)+", "+std::to_string(one.turn)+" degrees"); }
      std::printf("belts: half a picture of the hand is %.0f to %.0f degrees; on the way there at least %.2f of the first distance from the Sun, %.2f degrees and %.2f a frame\n",least*57.3,most*57.3,near,turn,jump); }

    // A star among its planets is come to by the wheel, wherever the pointer is and however small it is: a neutron star is 12 km across half of it.
    { struct Tiny : SpaceWorlds { using SpaceWorlds::SpaceWorlds; int star=0; double radius=0; Anchor anchor(int i) const override { Anchor a=SpaceWorlds::anchor(i); if(i==star && radius>0) { a.radius=radius; a.closest=3; a.bare=true; } return a; } };
      const auto belt=[&](double m) { Spot at; at.direction=genesis::planet::direction(28,0); at.distance=m; return at; }; double most=0, turn=0;
      for(double radius:{0.,8e7,12e3}) for(double from:{1.5e12,2e10}) for(double x:{-.5,0.,.3}) for(double y:{-.4,0.,.35}) for(int how:{0,1}) {
          if(!radius && (x || y || how)) continue;       // around the Sun there are belts to come to: only its light leads to it
          Tiny h{s}; h.date=w.date; h.star=sun; h.radius=radius; Course c; c.start(h,sun,belt(from)); Watch one; c.step(h,dt); const std::string what="to a star of "+std::to_string(radius/1e3)+" km from "+std::to_string(from/1e9)+" mln km, pointer "+std::to_string(x)+" "+std::to_string(y)+(how ? ", buttons" : "");
          const Course::Aim aim{x,y,Course::kLens*1.6,Course::kLens}; const double R=h.anchor(sun).radius;
          for(int k=0;k<500;++k) { if(how) c.wheel(-.12); else c.wheel(-.12,aim); for(int q=0;q<4;++q) { c.step(h,dt); one.see(h,c.view(),what); } }
          const double left=length(c.view().eye)-R; most=std::max(most,one.jump); turn=std::max(turn,one.turn);
          if(one.jump>.35 || one.turn>6) fail(what+": a jump, "+std::to_string(one.turn)+" degrees and "+std::to_string(one.jump));
          if(!(left<R)) fail(what+": stands at "+std::to_string(left/1e3)+" km");
      }
      std::printf("to a star among its planets: %.2f degrees and %.2f of the distance a frame\n",turn,most); }

    // Clicks of a mouse's wheel from the overview to the ground and back: the eye goes evenly, its speed does not leap at a click.
    { double most=0; for(double every:{.16,.083}) for(double x:{0.,.2}) { Hills h{s}; h.date=w.date; Course c; c.start(h,earth); for(int k=0;k<60;++k) c.step(h,dt); const Course::Aim aim{x,-x*.7,Course::kLens*1.6,Course::kLens};
      for(int f:{-1,1}) { double t=0, next=0; Vec a, b; bool there=false; for(int k=0;k<3600 && !there;++k) { t+=dt; while(t>=next) { c.wheel(f*.192,aim); next+=every; } c.step(h,dt); const Vec e=h.anchor(earth).axes.in(c.view().eye);
          if(k>1) most=std::max(most,length(e-b*2+a)/dt/std::max(c.view().altitude,.1)); a=b; b=e; there=f<0 ? c.view().altitude<30 : c.view().altitude>5e6; } if(!there) fail("clicks of the wheel do not lead there"); } }
      if(most>.8) fail("clicks of the wheel knock the camera: "+std::to_string(most)); std::printf("clicks of the wheel from orbit to 30 m and back: the speed changes by at most %.2f heights a second a frame\n",most); }

    // Two fingers from 1000 km to the ground: several moves a picture, the middle between them wanders, and the hand turns or tilts a little all the while.
    for(int how=0;how<4;++how) for(int moves:{1,3}) { Hills h{s}; h.date=w.date; Course c; Spot at; at.direction=genesis::planet::direction(46,8); at.distance=1e6; c.start(h,earth,at); for(int k=0;k<60;++k) c.step(h,dt);
      const std::string what="two fingers "+std::to_string(how)+" by "+std::to_string(moves); const auto side=[&] { const Axes a=h.anchor(earth).axes; const Vec x=a.in(c.view().axes.x), up=course::unit(a.in(c.view().eye)), e=course::unit(cross(Vec{0,1,0},up)); return std::atan2(dot(x,cross(up,e)),dot(x,e)); };      // which way the right side of the picture points: straight down the heading means nothing
      const double from=c.view().altitude, north=side(); double most=0, asked=1; Vec was;
      for(int pinch=0;pinch<10;++pinch) { for(int k=0;k<20;++k) { for(int m=0;m<moves;++m) { const double x=(how ? .01 : 0.)*((k*moves+m)%3-1), f=std::exp(-1./(20*moves)); if(c.view().altitude>300) asked*=f; c.zoom(h,f,{x,-x,Course::kLens*.5,Course::kLens}); if(how>1) c.turn(h,how==2 ? ((k*moves+m)%2 ? .4 : -.4) : 1.,how==2 ? 0. : -.2); }
          c.step(h,dt); const Vec e=h.anchor(earth).axes.in(c.view().eye); if(!std::isfinite(length(e))) { fail(what+": not a number"); return 1; } if(length(was)>0) most=std::max(most,length(e-was)/std::max(c.view().focus,300.)); was=e; }
        for(int k=0;k<20;++k) c.step(h,dt); }
      std::printf("%s: %.0f km to %.3f km, asked for %.3f, at most %.2f of the distance a frame, turned by %.2f, tilt %.2f\n",what.c_str(),from/1e3,c.view().altitude/1e3,from*asked/1e3,most,course::wrap(side()-north),c.spot().tilt);
      if(!(c.view().altitude<std::max(from*asked*2.5,1500.))) fail(what+": stuck"); if(most>.35) fail(what+": a jump"); if(how<3 && std::fabs(course::wrap(side()-north))>.1) fail(what+": turns by itself"); if(how==3 && std::fabs(course::wrap(side()-north))<.3) fail(what+": does not turn"); }

    // Another choice on the way, and a destination that is slow to load.
    // From one foreign galaxy to another: M82, M31 and M51 where they stand. As calm as from the Earth, and no longer.
    { using course::kKpc; Space g=s; const auto isle=[&](const char* id, double ra, double dec, double mpc, double kpc) {
          B b; b.id=id; b.look=B::Place; b.radius=kpc*kKpc*.2; b.fit=5; b.at=course::sky(ra,dec)*(mpc*1e3*kKpc); g.bodies.push_back(b); return int(g.bodies.size())-1; };
      const int m82=isle("galaxy-m82",148.97,69.68,3.53,6.6), m31=isle("galaxy-m31",10.68,41.27,.78,22), m51=isle("galaxy-m51",202.47,47.2,8.4,16); Test f{g}; f.date=w.date;
      for(const auto [a,b]:{std::pair{earth,m31},{earth,m51},{m82,m31},{m31,m51},{m51,earth}}) {
          const std::string what=g.bodies[std::size_t(a)].id+" to "+g.bodies[std::size_t(b)].id; Course c; c.start(f,a); for(int k=0;k<5;++k) c.step(f,dt); c.fly(f,b); Watch one; double t=0; one.see(f,c.view(),what);
          while(c.flying() && t<60) { c.step(f,dt); t+=dt; one.see(f,c.view(),what); }
          std::printf("%s: %.1f s, turn %.2f, jump %.3f, zoom %.3f\n",what.c_str(),t,one.turn,one.jump,one.zoom);
          if(c.body()!=b || t<8 || t>19) fail(what+": "+std::to_string(t)+" s"); if(one.turn>3 || one.jump>.35) fail(what+": "+std::to_string(one.turn)+" degrees, "+std::to_string(one.jump)); } }
    { Course c; c.start(w,earth); Watch one; c.step(w,dt); one.see(w,c.view(),"again"); c.fly(w,saturn); const int next[]={mars,iss,kepler,moon};
      for(int b:next) { for(int k=0;k<100;++k) { c.step(w,dt); one.see(w,c.view(),"again"); } c.fly(w,b); }
      for(int k=0;k<1500;++k) { c.step(w,dt); one.see(w,c.view(),"again"); }
      if(c.flying() || c.body()!=moon) fail("another choice: never comes");
      if(one.turn>5 || one.jump>.35) fail("another choice: "+std::to_string(one.turn)+" degrees, "+std::to_string(one.jump)); }
    // A world that is not ready: the camera starts with the press all the same, never stands still, does not come near before its time, and goes on at once when the world is there.
    // `anew`: its ground comes as another body in the same place, with other poles; so does that of the world the flight began at.
    { Space two=s; const auto twin=[&](int i) { auto b=two.bodies[std::size_t(i)]; b.pole[1]-=25; b.pole[0]+=40; two.bodies.push_back(b); return int(two.bodies.size())-1; }; const int titan=[&] { int i=0; while(name(i)!="titan") ++i; return i; }();
      Test w2(two); w2.date=w.date; double late=0, quick=0, lifts=0;
      for(const int from:{earth,moon,saturn}) for(const int to:{mars,titan,kepler}) for(const double load:{.7,1.5,4.,8.,1e9}) for(const bool anew:{false,true}) {
        const std::string what=name(from)+" to "+name(to)+", ready after "+std::to_string(load)+(anew ? " s, put in anew" : " s"); two.bodies.resize(s.bodies.size()); Course c; c.start(w2,from); for(int k=0;k<5;++k) c.step(w2,dt);
        const int first=twin(from), second=twin(to); const double overview=[&] { Course q; q.start(w2,to); q.step(w2,dt); return length(q.view().eye); }(); const bool far=to==kepler;
        Watch one; one.see(w2,c.view(),what); c.fly(w2,to); double t=0, near=1e30, slow=1, p=0, begins=0; bool changed=false, left=false; int end=to;
        while(c.flying() && t<40) { t+=dt; if(anew && t>.4 && !left) { left=true; c.become(w2,from,first); } if(anew && t>=load && !changed) { changed=true; c.become(w2,to,second); end=second; }
          c.ready(t>=load || t>15); c.step(w2,dt); one.see(w2,c.view(),what); const double q=c.progress(); if(begins==0 && q>0) begins=t; if(t>.5 && c.flying() && q<.99) slow=std::min(slow,(q-p)/dt); p=q; if(t<std::min(load,8.)) near=std::min(near,length(c.view().from(w2,end))/overview); }
        if(begins>dt*3.5) fail(what+": starts after "+std::to_string(begins)+" s"); if(c.flying() || c.body()!=end) fail(what+": does not come"); const double most=load>40 ? 24 : far ? std::max(15.5,load+10) : std::max(4.3,load+2.8); if(t>most) fail(what+": there after "+std::to_string(t)+" s");
        if(!far) { if(load<1) quick=std::max(quick,t); if(load==8) late=std::max(late,t); } if(slow<2e-3) fail(what+": stands still on the way, "+std::to_string(slow)); if(near<3) fail(what+": too near before it is ready, "+std::to_string(near));
        for(int k=0;k<60;++k) { c.step(w2,dt); one.see(w2,c.view(),what); } if(!c.inOverview()) fail(what+": not in the overview"); if(one.turn>6 || one.jump>.35) fail(what+": turns "+std::to_string(one.turn)+" degrees, jumps "+std::to_string(one.jump)); }
      // At rest over a world that is put in anew nothing jumps; one that is not in the scene yet is left for at once.
      for(const double m:{0.,2e6,4e3}) { two.bodies.resize(s.bodies.size()); const int next=twin(mars); Spot at; at.direction=genesis::planet::direction(20,30); at.distance=m; Course c; if(m>0) c.start(w2,mars,at); else c.start(w2,mars); Watch one; for(int k=0;k<60;++k) c.step(w2,dt); one.see(w2,c.view(),"anew");
        c.become(w2,mars,next); for(int k=0;k<200;++k) { c.step(w2,dt); one.see(w2,c.view(),"anew"); } if(c.body()!=next || one.jump>.1 || one.turn>4) fail("put in anew under the eye, "+std::to_string(m)+" m: turns "+std::to_string(one.turn)+" degrees, jumps "+std::to_string(one.jump));
        const double was=length(c.view().eye); c.lift(); for(int k=0;k<18;++k) { c.step(w2,dt); one.see(w2,c.view(),"lift"); } if(length(c.view().eye)<was+m*.02+1) fail("does not draw back at once from "+std::to_string(m)+" m"); { double before=length(c.view().eye); for(int k=0;k<360;++k) { if(k%21==0) c.lift(true); c.step(w2,dt); one.see(w2,c.view(),"lift"); if(k%60==59) { const double now=length(c.view().eye); if(now<before*1.02) fail("stands still while the next world is looked for, from "+std::to_string(m)+" m"); before=now; } } }
        c.fly(w2,saturn); for(int k=0;k<1500 && c.flying();++k) { c.step(w2,dt); one.see(w2,c.view(),"lift"); } if(c.body()!=saturn || c.flying() || one.jump>.35) fail("drawn back: does not go on, "+std::to_string(one.jump)); }
      // From low over a world to another: the disc of the next one is in sight soon, and no height or tilt keeps the camera where it is.
      for(const double m:{1e3,1e4,1e5,3e6,8e6}) for(const double tilt:{0.,.9}) { Course c; Spot at; at.direction=genesis::planet::direction(20,30); at.distance=m; at.tilt=tilt; c.start(w,earth,at); for(int k=0;k<5;++k) c.step(w,dt); Watch one; const std::string what="up from "+std::to_string(int(m))+" m, tilt "+std::to_string(tilt); one.see(w,c.view(),what);
        const Vec eye=c.view().eye; c.fly(w,mars); double t=0, disc=0; for(int k=0;k<6;++k) c.step(w,dt); if(length(c.view().eye-eye)<m*1e-3) fail(what+": does not start at once"); one=Watch{}; t=.1; const double R=s.bodies[std::size_t(mars)].radius;
        while(c.flying() && t<20) { t+=dt; c.step(w,dt); one.see(w,c.view(),what); if(disc==0 && 2*std::asin(std::min(1.,R/length(c.view().from(w,mars))))>20*genesis::planet::kPi/180) disc=t; } lifts=std::max(lifts,disc); if(c.flying() || t>5) fail(what+": there after "+std::to_string(t)+" s"); if(one.turn>6 || one.jump>.35) fail(what+": turns "+std::to_string(one.turn)+" degrees, jumps "+std::to_string(one.jump)); }
      std::printf("from the ground of one world the next is a disc of 20 degrees after %.1f s\n",lifts);
      std::printf("worlds that load: there after %.1f s when ready at .7 s, after %.1f s when ready at 8 s\n",quick,late); }
    // A star that grows old (World::setLives): it shrinks before a camera that stands, then the camera comes up to what is left, smoothly.
    { Space old=s; Test w3(old); w3.date=w.date; Course c; c.start(w3,0); for(int k=0;k<5;++k) c.step(w3,dt); auto& R=old.bodies[0].radius; const double R0=R, far=length(c.view().eye);
      if(!c.still()) fail("a star before the camera is not in the overview"); for(int k=0;k<120;++k) { R=R0*std::pow(.01,(k+1)/120.); c.step(w3,dt); } for(int k=0;k<60;++k) c.step(w3,dt);
      if(std::fabs(length(c.view().eye)/far-1)>.25) fail("a star that shrinks takes the camera along: "+std::to_string(length(c.view().eye)/far)); if(c.still()) fail("held twice");
      c.fly(w3,0); Watch one; double t=0; while(!c.inOverview() && t<12) { t+=dt; c.step(w3,dt); one.see(w3,c.view(),"to what is left of a star"); } for(int k=0;k<90;++k) c.step(w3,dt);
      if(t>8 || one.jump>.35 || std::fabs(length(c.view().eye)/far/.01-1)>.05) fail("to what is left of a star: "+std::to_string(t)+" s, jumps "+std::to_string(one.jump)+", stands at "+std::to_string(length(c.view().eye)/far)); }
    { Space old=s; Test w3(old); w3.date=w.date; Course c; auto& R=old.bodies[0].radius; const double R0=R; Spot at; at.direction=genesis::planet::direction(20,30); at.distance=R0*.5; c.start(w3,0,at); for(int k=0;k<5;++k) c.step(w3,dt);
      for(int k=0;k<100;++k) { const double was=R; R=R0*std::pow(300,(k+1)/100.); c.grown(w3,R/was); c.step(w3,dt); const double x=length(c.view().eye)/R; if(x<1.4 || x>1.6) { fail("a star that grows comes over the camera: "+std::to_string(x)); break; } } }
    // To a train or an airliner near the eye: low and short, never through the ground, and it is in the picture at the end.
    for(const double high:{300.,2500.,60e3,260e3}) for(const double off:{0.,.01,.05}) { Rails r{s}; r.date=w.date; r.train=iss; r.planet=earth; Course c; Spot at; at.direction=genesis::planet::direction(48.9+off,2.36-off); at.distance=high; at.tilt=.5; at.heading=1;
      const std::string what="to a train from "+std::to_string(int(high))+" m, "+std::to_string(off)+" degrees"; const double R=s.bodies[std::size_t(earth)].radius; c.start(r,earth,at); for(int k=0;k<5;++k) c.step(r,dt); c.fly(r,iss); Watch one; double top=0, low=1e30, t=0;
      do { t+=dt; r.date+=dt/86400; r.lat+=40*dt/111195; c.step(r,dt); const double h=length(c.view().from(r,earth))-R; top=std::max(top,h); low=std::min(low,h); one.see(r,c.view(),what); } while(c.flying() && t<30);
      if(c.flying() || t>9) fail(what+": "+std::to_string(t)+" s"); if(top>high*1.2+8000) fail(what+": rises to "+std::to_string(top)+" m"); if(low<43) fail(what+": goes down to "+std::to_string(low)+" m"); if(!sees(r,c.view(),iss,1.6)) fail(what+": it is not in the picture"); if(one.turn>6 || one.jump>.3) fail(what+": turns "+std::to_string(one.turn)+" degrees, jumps "+std::to_string(one.jump)); }
    // Ahead into a giant from its overview, a look around in the clouds, back out the same way, in again and out by looking up.
    { Air air{s}; Course c; air.c=&c; air.giant=saturn; air.date=w.date; c.start(air,saturn); const double R=s.bodies[std::size_t(saturn)].radius; double most=0, high=0; Vec was;
      const auto go=[&](double ahead, double seconds) { for(int k=0;k<int(seconds/dt);++k) { if(ahead) c.cruise(ahead*dt,0); c.step(air,dt); const Vec e=c.view().eye; if(!std::isfinite(length(e))) { fail("into a giant: not a number"); return; } high=length(e)-R; if(length(was)>0) most=std::max(most,length(e-was)/(std::fabs(high)+2e4)); was=e; } };
      go(0,.1); most=0; was={}; go(1,60); if(high>-2e4) fail("ahead does not lead into the clouds: "+std::to_string(high/1e3)+" km");
      go(0,3); const Vec still=c.view().eye; for(int k=0;k<40;++k) { c.turn(6,-3); c.step(air,dt); } if(length(c.view().eye-still)>3e3) fail("a look around in the clouds moves the camera "+std::to_string(length(c.view().eye-still)/1e3)+" km"); was=c.view().eye;
      if(dot(c.view().axes.z,c.view().eye)>0 && dot(c.view().axes.z,course::unit(c.view().eye))>.2) fail("no look at the horizon and up");
      go(0,1); for(int k=0;k<300;++k) c.turn(0,-6); go(1,60); if(!c.inOverview()) fail("up does not lead out: "+std::to_string(high/1e3)+" km");
      go(0,.5); go(1,60); if(high>-2e4) fail("not in again"); go(-1,150); if(high<1e6) fail("backwards does not lead out: "+std::to_string(high/1e3)+" km");
      if(most>.2) fail("a jump on the way into a giant: "+std::to_string(most)); }
    // The camera of the film: at both ends it is the one that stands there, and in between no step is long for what is seen.
    { Test r{s}; r.date=w.date; for(const auto& [from,to]:{std::pair{earth,mars},std::pair{mars,saturn},std::pair{moon,earth},std::pair{0,earth}}) { Course c, q; Spot a, b; a.direction=genesis::planet::direction(20,30); a.distance=s.bodies[std::size_t(from)].radius*3; b.direction=genesis::planet::direction(-10,140); b.distance=s.bodies[std::size_t(to)].radius*2.4; b.tilt=.3;
      const std::string what="the film from "+s.bodies[std::size_t(from)].id+" to "+s.bodies[std::size_t(to)].id; const auto at=[&](double k) { c.between(r,from,a,to,b,k); c.step(r,dt); }; const auto same=[&](int body, const Spot& spot) { q.start(r,body,spot); q.step(r,dt); return length(c.view().from(r,body)-q.view().from(r,body))<1e-3*spot.distance && length(c.view().axes.z-q.view().axes.z)<1e-2; };
      at(1e-5); if(!same(from,a)) fail(what+": does not begin where it stands"); Vec was=c.view().from(r,to), look=c.view().axes.z; double jump=0, turn=0; for(int k=1;k<=1200;++k) { at(k/1200.*(1-1e-5)+5e-6); const Vec e=c.view().from(r,to); jump=std::max(jump,length(e-was)/c.view().focus); turn=std::max(turn,length(c.view().axes.z-look)); was=e; look=c.view().axes.z; }
      at(1-1e-5); if(!same(to,b)) fail(what+": does not end where it stands"); if(jump>.12 || turn>.02) fail(what+": a jump of "+std::to_string(jump)+", a turn of "+std::to_string(turn)); at(.5); if(!c.flying()) fail(what+": it stands on the way"); c.start(r,to,b); c.step(r,dt); if(c.flying()) fail(what+": it never ends"); } }
    // Time that runs fast: over a world the camera keeps its place among the stars, on the ground it goes round with the ground, and a hand moves it as ever.
    for(const int i:{earth,mars,moon,saturn}) for(const double keep:{1.,0.}) for(const double tilt:{0.,1.2}) { Test r{s}; r.date=w.date; Course c; Spot at; at.direction=genesis::planet::direction(40,30); at.distance=s.bodies[std::size_t(i)].radius*(keep>0 ? 3 : .002); at.tilt=tilt; at.heading=.7;
      c.start(r,i,at); for(int k=0;k<60;++k) c.step(r,dt); const auto look=[&] { const Axes a=r.anchor(i).axes; const View& v=c.view(); const Vec e=course::unit(v.eye); return keep>0 ? std::array<Vec,3>{e,v.axes.x,v.axes.z} : std::array<Vec,3>{a.in(e),a.in(v.axes.x),a.in(v.axes.z)}; };
      const auto first=look(); auto was=first; double most=0, jump=0; const auto next=[&](bool still) { const Axes a=r.anchor(i).axes; r.date+=.004; const Axes b=r.anchor(i).axes; c.carry(b.y,std::atan2(dot(cross(a.x,b.x),b.y),dot(a.x,b.x)),keep); c.step(r,dt);
        const auto now=look(); for(int n=0;n<3;++n) { if(still) most=std::max(most,length(now[std::size_t(n)]-first[std::size_t(n)])); jump=std::max(jump,length(now[std::size_t(n)]-was[std::size_t(n)])); } was=now; };
      const std::string what="fast time over "+s.bodies[std::size_t(i)].id+(keep>0 ? " from orbit" : " on the ground")+", tilt "+std::to_string(tilt); for(int k=0;k<200;++k) next(true); if(most>(keep>0 ? 1e-3 : 2e-2)) fail(what+": the camera wanders by "+std::to_string(most));
      for(int k=0;k<40;++k) { c.turn(r,2,0); next(false); } if(jump>.08) fail(what+": a hand makes it jump by "+std::to_string(jump)); }
    std::printf("%d flights: at most %.2f degrees and %.2f of the distance a frame, %.1f s; over the ground %.2f degrees; %d failures\n",flights,all.turn,all.jump,longest,ground,bad);
    return bad ? 1 : 0;
}
