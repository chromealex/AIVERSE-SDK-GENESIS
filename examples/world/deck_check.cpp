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
// The lift (Lift.h): on every level one flies in and has the board before the eyes; each button takes one to its level and lets one out; nothing touches a wall.
static void lifts(double down) {
    struct Cabin0 : LiftField { float room(vec3 p) { return std::min(cabin(p),leaves(p)); } }; honest<Cabin0>("cabin",-1.8f,3,-.1f,2.7f,1.6f);
    for (int from=0;from<kButtonCount;++from) for (int to=0;to<kButtonCount;++to) {
        Way w; w.enter({-90,11,0},0,0,down); w.set(kButtons[from].stop); w.to(Cabin); double t=0; for (;w.going() && t<60;t+=1/60.) w.step(1/60.); for (int i=0;i<90;++i) w.step(1/60.);
        if (!w.aboard() || w.stop()!=Cabin || w.door()<1) fail("not in the cabin",from,t);
        // A ray to the middle of each button meets it, one past the board meets none; what is drawn there is the button.
        const Vec e=w.eye(); const auto ray=[&](double y, double z) { Lift l=kLifts[w.level()]; if (w.level()==kCore) l.x+=w.middle()-Way::kHall; const double c=std::cos(l.yaw), s=std::sin(l.yaw); return Vec{l.x-1.382*c-z*s,y,l.z-1.382*s+z*c}-e; };
        const double p=lift::pitch(kButtonCount); const auto high=[&](int i) { return 1.54+(kButtonCount*.5-.5-i)*p; }; for (int i=0;i<kButtonCount;++i) { if (w.buttonAt(ray(high(i),.2))!=i) fail("another button",i,w.buttonAt(ray(high(i),.2))); const Vec q=e+ray(high(i),0); within("the button is not where it is pressed",w.room(q),-.006,.02); }
        if (w.buttonAt(ray(high(0)+p,0))>=0 || w.buttonAt(ray(high(0),.5))>=0 || w.buttonAt(ray(high(0),0)*-1)>=0) fail("a button beside the board");
        if (!w.press(to)) { fail("no press",from,to); continue; } if (from!=to && w.press(from)) fail("a press during the ride"); const bool rides=from!=to; if (w.trip().on()!=rides) fail("no ride",from,to);
        double close=1e9, most=0, turn=0; bool shut=!rides; auto head=w.axes(); int level=w.level(); t=0; do { w.step(1/60.); t+=1/60.; if (w.level()!=level) { if (w.door()>0) fail("the level changed behind an open door"); level=w.level(); head=w.axes(); } shut|=w.door()<=0; close=std::min(close,w.room(w.eye())); most=std::max(most,w.trip().speed()); turn=std::max(turn,genesis::planet::length(w.axes().back-head.back)); head=w.axes(); } while ((w.trip().on() || w.aboard()) && t<20);
        for (int i=0;i<60;++i) w.step(1/60.); if (w.level()!=kButtons[to].level || w.aboard() || !shut) fail("the lift did not come",from,to); within("a wall in the lift",close,.3,1e9); within("speed of the lift",most,rides ? .99 : 0,1); within("turn a frame in the lift",turn,0,.045);
    }
    // Two places of one level: the small hangar has its own door, its button is that of the great one and opens there.
    { Way w; w.enter({-90,11,0},0,0,down); w.set(SmallHangar); w.to(Cabin); for (int i=0;i<3600 && w.going();++i) w.step(1/60.); if (!w.press(buttonOf(kDock)) || w.trip().on()) fail("the small hangar is another level"); for (int i=0;i<240;++i) w.step(1/60.); if (w.level()!=kBay || w.aboard()) fail("not let out in the small hangar"); }
    // A hand that flies in by itself; a press from the doorway draws one in before the doors shut; a page's button during a ride; a level that is not ready.
    Way w; w.enter({-90,11,0},0,0,down); w.set(Duel); if (w.press(0)) { const Vec e=w.inCabin(w.eye()); if (e.x>3.4) fail("a press from the corridor"); }
    w.set(Cabin); w.look(genesis::planet::kPi/.0032,0); w.stroke(1,0,0,false); for (int i=0;i<600 && w.inCabin(w.eye()).x<1.3;++i) w.step(1/60.); w.stroke(0,0,0,false); if (!w.press(1)) fail("no press from the doorway"); for (int i=0;i<900 && w.trip().on();++i) { w.step(1/60.); if (w.door()<.6 && w.inCabin(w.eye()).x>1.0) { fail("shut in the door",w.inCabin(w.eye()).x,w.door()); break; } } if (w.level()!=kButtons[1].level) fail("not taken from the doorway");
    w.set(Cabin); w.press(3); for (int i=0;i<60;++i) w.step(1/60.); w.to(Meeting); double t=0; for (;w.going() && t<60;t+=1/60.) w.step(1/60.); if (w.stop()!=Meeting) fail("another goal in the lift",w.stop());
    w.set(Cabin); w.press(3); w.wait(true); for (int i=0;i<900;++i) w.step(1/60.); if (w.level()!=kCommand || w.door()>0 || w.trip().speed()<.9) fail("the lift did not wait for its level"); w.wait(false); for (int i=0;i<900;++i) w.step(1/60.); if (w.level()!=kButtons[3].level || w.trip().on()) fail("the lift stayed");
}
// The passages (Ways.h) and their locks: every node hangs in the open and every way between two of them is clear; one comes to each of them, and through each lock both by itself and by hand.
static void passages(double down) {
    Way w; w.enter({-90,11,0},0,0,down); w.wait(true);
    for (const auto& e:tree::edges()) if (e.how==tree::kFoot && (kNodes[e.a].level==kWays || e.a>=tree::kGateways)) {
        double close=1e9, where=0; const Vec a=w.at(e.a), b=w.at(e.b);
        for (int i=0;i<=200;++i) { const Vec p=a+(b-a)*(i/200.); w.place(kNodes[e.a].level,p,0); const double d=w.room(p); if (d<close) { close=d; where=i/200.; } } if (close<.3) { std::printf("edge %d %d (level %d) at %.2f\n",e.a-tree::kWalk,e.b-tree::kWalk,kNodes[e.a].level,where); fail("no way between two nodes",close); } }
    // By itself, from and to every new place.
    double longest=0; for (const Stop a:{Passage,Cargo,Post,Pipes,Old,Feed,Service}) for (int b=Hangar;b<kStops;++b) if (Stop(b)!=a && Stop(b)!=Mouth && Stop(b)!=Cabin && nodeOf(Stop(b))>=0) for (const bool back:{false,true}) {
        w.enter({-90,11,0},0,0,down); w.set(back ? Stop(b) : a); w.to(back ? a : Stop(b)); double t=0, close=1e9, turn=0; auto head=w.axes(); for (;w.going() && t<200;t+=1/60.) { const int level=w.level(); w.step(1/60.); close=std::min(close,w.room(w.eye())); const auto x=w.axes(); if (level==w.level()) turn=std::max(turn,genesis::planet::length(x.back-head.back)); head=x; }
        longest=std::max(longest,t); if (w.stop()!=(back ? a : Stop(b)) || close<.25 || turn>.06 || t>=200) { std::printf("%d to %d%s: at %d, %.1f s, wall %.2f, turn %.3f\n",int(a),b,back ? " back" : "",int(w.stop()),t,close,turn); fail("a way through the passages"); } }
    std::printf("the longest way of the passages takes %.0f s\n",longest);
    // By hand: straight through each lock and back; a level that is not ready keeps the doors shut; one who turns round in the chamber gets out again.
    for (int i=0;i<kLockCount;++i) {
        w.enter({-90,11,0},0,0,down); w.set(Service); w.place(kWays,w.at(tree::kGateways+4*i+2),kLocks[i].wturn*genesis::planet::kPi/2+genesis::planet::kPi);
        const auto fly=[&](double seconds) { for (int k=0;k<int(seconds*60);++k) { w.step(1/60.); const double d=w.room(w.eye()); if (d<.05) { fail("in the wall of a lock",i,d); break; } } };
        w.wait(true); w.stroke(.35,0,0,false); fly(8); if (w.level()!=kWays) fail("the lock did not wait",i); w.stroke(-.35,0,0,false); fly(8); if (w.level()!=kWays || std::fabs(w.inLock(i,w.eye()).x)<2.8) fail("not let out again",i,w.inLock(i,w.eye()).x);
        w.wait(false); w.stroke(.35,0,0,false); for (int k=0;k<1200 && !(w.level()==kLocks[i].level && w.inLock(i,w.eye()).x<-3.6);++k) fly(1/60.); if (w.level()!=kLocks[i].level) { fail("not through the lock",i,w.inLock(i,w.eye()).x); continue; } if (w.inLock(i,w.eye()).x>-3.6) fail("stuck in the lock",i,w.inLock(i,w.eye()).x);
        w.stroke(-.35,0,0,false); for (int k=0;k<1200 && !(w.level()==kWays && w.inLock(i,w.eye()).x>3.6);++k) fly(1/60.); if (w.level()!=kWays || w.inLock(i,w.eye()).x<3.6) fail("not back through the lock",i,w.inLock(i,w.eye()).x); }
}
// A polished floor shows a shut door and not what is behind it: rays that would come from the floor to the leaf end at it. The steps are those of walk() in DeckLayer.h, as far as .8 m up.
static void mirrors() {
    Common rule; int rays=0, through=0; const auto door=[&](const auto& field, float x, float side, float half, float high) {      // the leaf stands across x, one looks along side
        for (float back=.3f;back<16;back*=1.35f) for (float eye=.5f;eye<2.4f;eye+=.45f) for (float y=.05f;y<std::min(high,.75f);y+=.05f) for (float z=-half;z<=half;z+=half*.25f) {
            const float foot=back*y/(eye+y), l=std::sqrt(foot*foot+y*y+z*z*foot*foot/(back*back)), dx=side*foot/l, up=y/l, dz=z*foot/back/l; const vec3 p(x-side*foot,.01f,z*(1-foot/back)); const auto at=[&](float t, float over) { return field(vec3(p.x+dx*t,p.y+up*t+over,p.z+dz*t)); };
            if (at(0,.1f)<.09f) continue; ++rays; float wall=.02f; while (wall<30 && at(wall,0)>.002f) wall+=.01f;      // where the ray does end
            float t=.06f; for (int i=0;i<72;++i) { const float r=at(t,0); if (r<.002f || up*t>.8f) break; const float far=rule.mirrorFar(t,up); t+=rule.mirrorAsks(far,r,up) ? rule.mirrorStep(far,std::max(r,0.f),at(t,rule.mirrorOver())) : std::max(r,far); }
            if (t>wall+.35f) ++through; } };
    Bay bay; Dock dock; Command command; door([&](vec3 p) { return bay.room(p); },54.45f,1,.7f,2.2f); door([&](vec3 p) { return dock.room(p); },264.45f,1,.7f,2.2f); door([&](vec3 p) { return command.room(p); },1.55f,-1,.7f,2.2f);
    // A lock of the passages, both leaves shut; its near one stands 2.8 m before its middle.
    struct Shut : Common { float room(vec3 p) { return lock(std::min(p.y,std::max(3-p.y,-1.f)),p,dLockA,0); } } lock; lock.dLockA={0,0,0,4}; door([&](vec3 p) { return lock.room(p); },2.8f,-1,.9f,2.4f);
    std::printf("mirrors: %d rays to shut doors, %d through them\n",rays,through); if (through || rays<3000) fail("a floor shows what is behind a shut door",through,rays);
}
int main() {
    mirrors();
    honest<Front>("hangar",-8,76,-17,22,33); honest<Front>("its left side",2,70,0,8,33); honest<Front>("round the ship",5,44,0,9,20); honest<Front>("hall and way to the lift",70,133,-2,8,8); honest<Front>("stairs",69,82,0,17,31.5f); honest<Front>("control room",65,79,11,18,17); honest<Front>("back of the hangar",49,76,0,14,30); honest<Core>("shaft of the reactor",260,400,-5,13,9); honest<Hall>("hall of the reactor",0,16000,-8000,8000,8000); honest<Hall>("its gate",-30,70,-60,60,40); honest<Hall>("its lift",10,60,-2,14,13); honest<Gun>("post of the great gun",-1,18,0,3.7,6.6); honest<Gun>("shaft of the beam",14,67,-25,27,60); honest<Gun>("platforms",16,24,-1,3,9); honest<Ward>("cells",-1,78,0,4,6); honest<Ward>("press",58,75,-18,2,19); honest<Well>("row of lifts",-6,46,-40,40,46); honest<Well>("chasm",60,90,-20,20,60); honest<Well>("bridge",46,110,-4,6,46); honest<Well>("column",102,148,-30,30,60); honest<Dock>("great hangar",0,268,0,46,70); honest<Bay>("small hangar",0,58,0,13,17); honest<Command>("council",-1,33,0,5.5,9); honest<Command>("bridge",31,58,-1.6,7,11.2); honest<Duct>("port",-8,132,-2,13,9); honest<Seven>("way to the seven blades",-1,11,0,3,1.8f); honest<Seven>("the seven blades",8,52,-1.3f,22,11); honest<Seven>("its seat",34,40,-1.3f,3.6f,3);
    honest<Ways>("shaft of the station",-6,8,-125,65,7); honest<Ways>("passages 1",8,60,60,64,40); honest<Ways>("passages 2",8,95,29.5f,40,64); honest<Ways>("passages 3",8,66,-1,5,36); honest<Ways>("passages 4",8,76,-37,-25,45); honest<Ways>("passages 5",8,66,-61,-56,64); honest<Ways>("passages 6",8,46,-91,-83,48); honest<Ways>("passages 7",8,45,-121,-116,36);
    { struct Gate : Ways { float room(vec3 p) { dLockA={64.85f,0,0,30}; dRoom.w=.5f; return locks(Ways::room(p),p); } }; honest<Gate>("lock",58,70,-.2f,4,3); }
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
    trip(Hangar,40); trip(Duel,40); trip(Booth,40); trip(Reactor,90); trip(Hangar,90); trip(Reactor,90); trip(Prison,45); trip(Rubbish,30); trip(Towers,50); trip(Abyss,50); trip(Tractor,30); trip(GreatHangar,50); trip(SmallHangar,40); trip(Meeting,40); trip(Bridge,30); trip(Gunnery,45); trip(Barrel,30); trip(Blades,45); trip(Duel,40); trip(Rubbish,50); trip(Mouth,90); if (!w.out() || w.level()) fail("not out");
    for (const int level:{3,4,6}) { w.enter({-90,level==6 ? 1. : 10.,0},0,0,kDown,level); trip(level==3 ? GreatHangar : level==4 ? SmallHangar : Port,60); trip(Mouth,40); if (!w.out() || w.level()!=level) fail("not out of level",level); }
    // From the port straight to the reactor and back, and on from there: the two tubes are one, no leap where one goes over into the other.
    w.enter({-90,1,0},0,0,kDown,6); trip(Reactor,120); if (w.level()!=kCore) fail("the port does not reach the reactor",w.level()); trip(Port,120); if (w.level()!=kDuct) fail("not back in the port",w.level()); trip(Prison,120); trip(Port,120);
    passages(kDown);
    // Another goal in the middle of a ride: the lift comes to rest first. A level that is not ready holds it.
    w.enter({-90,11,0},0,0,kDown); w.set(Duel); w.to(Prison); while (w.state().z<.5) w.step(1/60.); w.wait(true); for (int i=0;i<600;++i) w.step(1/60.); if (w.level()!=0 || w.state().x>0) fail("the lift did not wait",w.level(),w.state().x); w.wait(false); w.to(Tractor); { double t=0; for (;w.going() && t<90;t+=1/60.) w.step(1/60.); if (w.stop()!=Tractor) fail("another goal",w.stop()); }
    lifts(kDown);
    std::mt19937 r(7); std::uniform_real_distribution<double> u(-1,1);
    for (int i=Hangar;i<kStops;++i) if (const Stop s=Stop(i);nodeOf(s)>=0) {
        w.enter({-90,11,0},0,0,kDown); w.set(s); within("at the stop",w.room(w.eye()),.4,1e3);
        for (int k=0;k<80;++k) { w.stroke(u(r),u(r),u(r)*.6,k%5==0); w.look(u(r)*900,u(r)*300); for (int i=0;i<60;++i) { w.step(1/60.); const double d=w.room(w.eye()); if (d<.05) fail("in the wall",d,w.level()*1000+w.eye().x); if (w.opening().wide && w.eye().x<-70) break; } }
        w.stroke(0,0,0,false); w.to(Mouth); double t=0; for (;t<300 && !w.out();t+=1/30.) { w.step(1/30.); } if (!w.out()) fail("no way home from",w.eye().y,w.eye().x);
    }
    // The wheel leads to the wall under the pointer, which stays under it, and back again.
    for (const Stop s:{Hangar,GreatHangar,Prison,Meeting}) for (const genesis::planet::Vec by:{genesis::planet::Vec{0,0,1},{.3,-.1,1},{-.35,.12,1},{.1,-.25,1}}) {
        w.enter({-90,11,0},0,0,kDown); w.set(s); const auto n=genesis::planet::normalize(by); const auto room=[&](genesis::planet::Vec p) { return w.room(p); }; const auto t=w.axes(); const auto d=t.right*n.x+t.up*n.y+t.back*-n.z, from=w.eye(); const double far=genesis::world::Reach::sight(from,d,Way::kBody,room); const auto goal=from+d*far;
        for (int k=0;k<600;++k) { if (k<400 && k%6==0) w.wheel(-.16,by); w.step(1/60.); const auto to=goal-w.eye(); if (far<139 && genesis::planet::length(to)>1.5 && genesis::planet::dot(genesis::planet::normalize(to),d)<.9998 && w.room(w.eye())>.6) { fail("the wall under the pointer moved",k,s); break; } }
        const double left=genesis::planet::length(goal-w.eye()); if (far<139 && left>.5) fail("not come to the wall",left,s); if (far>=139) continue; for (int k=0;k<200;++k) { if (k<120 && k%6==0) w.wheel(.16,by); w.step(1/60.); } if (genesis::planet::length(goal-w.eye())<left+.5) fail("not back from the wall",left,s);
    }
    std::printf(bad ? "%d errors\n" : "ok\n",bad); return bad ? 1 : 0;
}
