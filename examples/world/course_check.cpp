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
    double height(int, double d, double tilt) const override { return d*std::cos(tilt)-sunk(d); }
    double reach(int i, double h, double tilt) const override { double a=std::log(kLow), b=std::log(1e8); for(int k=0;k<60;++k) { const double m=(a+b)/2; (height(i,std::exp(m),tilt)<h ? a : b)=m; } return std::exp((a+b)/2); }
};
int bad=0;
void fail(const std::string& what) { if(++bad<=20) std::printf("FAIL %s\n",what.c_str()); }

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
    Test w(s); w.date=2461397; const int n=int(s.bodies.size()); constexpr double dt=1/60.; constexpr int H=900;
    const auto name=[&](int i) { return s.bodies[std::size_t(i)].id; };

    // Down, a look around, and out again: by the wheel and by itself.
    double ground=0;
    for(int i=0;i<n;++i) for(int how=0;how<2;++how) {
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

    // Over the poles: a hand drags the overview up to one and beyond, the wheel goes in and out to a point beside it, a glide passes by. North never jumps to the other side.
    for(int i:{earth,saturn,mars}) for(int south=0;south<2;++south) {
        const std::string what=name(i)+(south ? " south pole" : " north pole"); const double side=south ? -1 : 1; const Axes b=w.anchor(i).axes;
        // How much the picture turns about its own middle in a frame: that is what the eye takes for a jump.
        double roll=0; View was; const auto see=[&](Course& c) { const View& v=c.view(); const Axes n=w.anchor(i).axes; const Vec x=n.in(v.axes.x), y=n.in(v.axes.y), ox=b.in(was.axes.x); if(was.focus>0) roll=std::max(roll,std::fabs(std::atan2(dot(ox,y),dot(ox,x)))*180/genesis::planet::kPi); was=v; was.axes={b.out(x),b.out(y),b.out(n.in(v.axes.z))}; };
        { Course c; Spot at; at.direction=genesis::planet::direction(70*side,40); at.distance=0; c.start(w,i); c.step(w,dt); see(c); for(int k=0;k<400;++k) { c.pan(k%40<20 ? 2 : -2,9*side,H); c.step(w,dt); see(c); }
          if(roll>4) fail(what+": the drag turns the picture by "+std::to_string(roll)+" degrees in a frame"); if(std::fabs(c.spot().direction.y)<.99) fail(what+": cannot be looked at from above"); }
        for(const double x:{-.2,-.05,.02,.15}) for(const double y:{-.15,.01,.2}) { roll=0; was={}; Course c; Spot at; at.direction=genesis::planet::direction(89*side,40); at.distance=s.bodies[std::size_t(i)].radius*3; c.start(w,i,at); c.step(w,dt); see(c);
          for(int turn=0;turn<4;++turn) { for(int k=0;k<60;++k) { c.wheel(-.06,x,y); c.step(w,dt); see(c); } for(int k=0;k<60;++k) { c.wheel(.06); c.step(w,dt); see(c); } }
          if(roll>(std::hypot(x,y)<.03 ? .3 : 1.6)) fail(what+": the wheel turns the picture by "+std::to_string(roll)+" degrees in a frame"); }
        { roll=0; was={}; Course c; Spot at, to; at.direction=genesis::planet::direction(75*side,40); at.distance=4e5; at.heading=.3; to=at; to.direction=genesis::planet::direction(76*side,-139); to.heading=2; c.start(w,i,at); c.step(w,dt); see(c); c.fly(w,i,to); for(int k=0;k<600;++k) { c.step(w,dt); see(c); }
          if(roll>4) fail(what+": a glide turns the picture by "+std::to_string(roll)+" degrees in a frame"); if(std::fabs(c.spot().heading-2)>1e-6) fail(what+": a glide ends with another heading"); }
    }
    // The wheel keeps the ground under the pointer where it is.
    { Course c; Spot at; at.direction=genesis::planet::direction(20,30); at.distance=2e6; c.start(w,moon,at); c.step(w,dt); const double R=s.bodies[std::size_t(moon)].radius, x=.12, y=-.08;
      const auto under=[&] { const View& v=c.view(); const Axes a=w.anchor(moon).axes; const Vec e=a.in(v.eye), d=a.in(course::unit(v.axes.x*x+v.axes.y*y-v.axes.z)); const double m=dot(e,d); return genesis::planet::normalize(e+d*(-m-std::sqrt(std::max(0.,m*m-dot(e,e)+R*R)))); };
      const Vec was=under(); for(int k=0;k<30;++k) { c.wheel(-.1,x,y); for(int q=0;q<4;++q) c.step(w,dt); } if(length(under()-was)*R>c.spot().distance*.12) fail("the wheel loses the point under the pointer by "+std::to_string(length(under()-was)*R/c.spot().distance)+" of the distance"); }

    // Another choice on the way, and a destination that is slow to load.
    { Course c; c.start(w,earth); Watch one; c.step(w,dt); one.see(w,c.view(),"again"); c.fly(w,saturn); const int next[]={mars,iss,kepler,moon};
      for(int b:next) { for(int k=0;k<100;++k) { c.step(w,dt); one.see(w,c.view(),"again"); } c.fly(w,b); }
      for(int k=0;k<1500;++k) { c.step(w,dt); one.see(w,c.view(),"again"); }
      if(c.flying() || c.body()!=moon) fail("another choice: never comes");
      if(one.turn>5 || one.jump>.35) fail("another choice: "+std::to_string(one.turn)+" degrees, "+std::to_string(one.jump)); }
    { Course c; c.start(w,earth); c.fly(w,mars); c.ready(false); for(int k=0;k<1200;++k) c.step(w,dt); const double wait=c.view().focus; if(!c.flying() || wait<1e7) fail("does not wait for the destination");
      c.ready(true); for(int k=0;k<400;++k) c.step(w,dt); if(c.flying()) fail("does not go on after waiting"); }
    // Ahead into a giant from its overview, a look around in the clouds, back out the same way, in again and out by looking up.
    { Air air{s}; Course c; air.c=&c; air.giant=saturn; air.date=w.date; c.start(air,saturn); const double R=s.bodies[std::size_t(saturn)].radius; double most=0, high=0; Vec was;
      const auto go=[&](double ahead, double seconds) { for(int k=0;k<int(seconds/dt);++k) { if(ahead) c.cruise(ahead*dt,0); c.step(air,dt); const Vec e=c.view().eye; if(!std::isfinite(length(e))) { fail("into a giant: not a number"); return; } high=length(e)-R; if(length(was)>0) most=std::max(most,length(e-was)/(std::fabs(high)+2e4)); was=e; } };
      go(0,.1); most=0; was={}; go(1,60); if(high>-2e4) fail("ahead does not lead into the clouds: "+std::to_string(high/1e3)+" km");
      go(0,3); const Vec still=c.view().eye; for(int k=0;k<40;++k) { c.turn(6,-3); c.step(air,dt); } if(length(c.view().eye-still)>3e3) fail("a look around in the clouds moves the camera "+std::to_string(length(c.view().eye-still)/1e3)+" km"); was=c.view().eye;
      if(dot(c.view().axes.z,c.view().eye)>0 && dot(c.view().axes.z,course::unit(c.view().eye))>.2) fail("no look at the horizon and up");
      go(0,1); for(int k=0;k<300;++k) c.turn(0,-6); go(1,60); if(!c.inOverview()) fail("up does not lead out: "+std::to_string(high/1e3)+" km");
      go(0,.5); go(1,60); if(high>-2e4) fail("not in again"); go(-1,150); if(high<1e6) fail("backwards does not lead out: "+std::to_string(high/1e3)+" km");
      if(most>.2) fail("a jump on the way into a giant: "+std::to_string(most)); }
    std::printf("%d flights: at most %.2f degrees and %.2f of the distance a frame, %.1f s; over the ground %.2f degrees; %d failures\n",flights,all.turn,all.jump,longest,ground,bad);
    return bad ? 1 : 0;
}
