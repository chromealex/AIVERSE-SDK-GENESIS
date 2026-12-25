#pragma once
// How a body rolls: a beast closed to a ring, a ball in the wind, two nuts under a rider, or whoever else curls up. The turn follows from the way over the
// ground and from nothing else, so nothing slips: radius times angle is the way. The way follows from what pulls and what holds: the slope, the wind, a push,
// the give of the ground, brakes. No renderer; Habits.h asks when, Herd.h turns the bones by turn(), rolling_check.cpp holds it to its word.
#include <algorithm>
#include <cmath>

namespace genesis::world {

struct Rolling {
    enum class As : unsigned char { None, Hoop, Ball, Rider };       // as roll of src/CreatureRoll.h
    static constexpr double kTurn=2*3.14159265358979323846;

    /// The one both sides share: how far a body of this radius (metres) has turned about its own side when it has rolled so many metres; radians, positive forward, in one turn about zero.
    static double turn(double radius, double metres) { return radius>1e-6 ? std::remainder(metres/radius,kTurn) : 0; }
    static double round(double radius) { return kTurn*radius; }

    /// What a kind brings along. spin: moment of inertia over mass and radius squared (1/2 of a thick ring, 2/3 of an empty ball); soft: how much of its weight
    /// the ground holds back (hard earth .03, dry grass under a cage of rods .10); drag: m/s² for every (m/s)² of the air past it.
    struct Ways { As as=As::None; double radius=0, gravity=9.8, wind=0, drag=0; double spin() const { return as==As::Hoop ? .5 : as==As::Ball ? 2./3 : .12; } double soft() const { return as==As::Ball ? .10 : .035; } };
    struct Slope { double x=0, y=0; };        // metres up for a metre to the side and ahead on the plane of the herd
    /// Of one animal. under: the slope at x, y; sure: metres from fromX, fromY on the way sureWay where it may go: the ground costs dear and is asked every half metre. curl: 0 the straight body, 1 the closed one; of a rider how far its legs are drawn up. rolled: metres so far, v: metres a second.
    struct Ride { enum class At : unsigned char { Out, Closing, Rolling, Halting, Opening } at=At::Out; double curl=0, rolled=0, v=0, vx=0, vy=0, goal=0, span=1, slows=1, hold=0; Slope under; bool asked=false; double x=0, y=0, fromX=0, fromY=0, sure=0, sureWay=0; bool on() const { return at!=At::Out; } };

    static constexpr double kPush=2.6;      // metres a second: what the muscles of a small body can throw it at, the same for a flea and a cat
    /// Metres a second for every second: slope (rise over run along the way), ground and air, for one that already moves at v.
    static double pull(const Ways& w, double v, double rise) {
        const double cosine=1/std::sqrt(1+rise*rise), side=v<0 ? -1 : 1; return (-w.gravity*rise*cosine-side*w.soft()*w.gravity*cosine-w.drag*v*std::fabs(v))/(1+w.spin()); }

    /// A beast that closes, throws itself on, rolls and opens again, for dt seconds. aim: the way it wants to go, radians from y to x; far: metres it wants to go; may(x,y): whether it may be there.
    /// Before it opens it comes to rest on a whole turn: its feet are inside, and only so do they come out below.
    template<class Slopes, class May> static void hoop(Ride& r, double& x, double& y, double& yaw, double aim, double far, bool goes, double size, double dt, const Ways& w, const Slopes& slope, const May& may) {
        using At=Ride::At; const double R=w.radius*size, C=round(R), time=std::clamp(1.1*std::sqrt(R*kTurn/w.gravity),.35,1.4), brake=.32*w.gravity;
        const auto along=[&] { const Slope s=slope(x,y); return s.x*std::sin(yaw)+s.y*std::cos(yaw); };
        const auto step=[&](double way) { const double a=x+std::sin(yaw)*way, b=y+std::cos(yaw)*way; if (!may(a,b)) return false; x=a; y=b; r.rolled+=way; return true; };
        if (r.at==At::Out) { if (goes) { r.at=At::Closing; r.curl=0; r.rolled=0; r.v=0; } return; }
        if (r.at==At::Closing) { if ((r.curl+=dt/time)>=1) { r.curl=1; r.at=At::Rolling; r.v=kPush*std::sqrt(std::min(1.,far/6)); } return; }
        if (r.at==At::Opening) { if ((r.curl-=dt/time)<=0) { r.curl=r.rolled=r.v=0; r.at=At::Out; } return; }
        if (r.at==At::Rolling) {
            // It leans to one side to turn; across a slope it falls off towards the bottom by itself.
            const Slope s=slope(x,y); const double off=std::remainder(aim-yaw,kTurn), down=-(s.x*std::cos(yaw)-s.y*std::sin(yaw)); yaw+=std::clamp(off,-.8*dt,.8*dt)+std::clamp(w.gravity*down/(1+w.spin())/std::max(r.v,1.),-1.,1.)*dt;
            r.v+=pull(w,r.v,along())*dt; const double stop=r.v*r.v/(2*brake)+C; const bool shut=!may(x+std::sin(yaw)*stop,y+std::cos(yaw)*stop);
            if (goes && !shut && r.v>.9 && far>stop) { if (!step(r.v*dt)) r.v=0; else return; }
            // The next whole turn it can reach without more than its brakes: the body opens a little against the ground.
            const double need=std::max(0.,r.v)*std::max(0.,r.v)/(2*brake); r.goal=std::ceil((r.rolled+need)/C-1e-6)*C; r.slows=std::max(r.v,.6*std::sqrt(w.gravity*R)*.5); r.span=std::max(r.goal-r.rolled,1e-6); r.at=At::Halting; return; }
        // Halting: span metres to go from the speed `slows`. The speed falls with the root of what is left, which is a steady brake.
        const double left=r.goal-r.rolled, side=left<0 ? -1 : 1, pace=std::max(r.slows*std::sqrt(std::min(1.,std::fabs(left)/r.span)),.10*std::sqrt(w.gravity*R)); r.v=side*pace; bool shut=false;
        if (std::fabs(left)<=pace*dt) { if (step(left)) { r.rolled=r.goal; r.v=0; r.at=At::Opening; } else shut=true; }
        else shut=!step(side*pace*dt);
        // Something came in the way: it rocks back to the last whole turn, or waits there closed until there is room.
        if (shut) { const double back=side>0 ? std::floor(r.rolled/C+1e-6)*C : std::ceil(r.rolled/C-1e-6)*C; r.goal=back; r.slows=.25*std::sqrt(w.gravity*R); r.span=std::max(std::fabs(back-r.rolled),1e-6); }
    }

    /// The wind here and now, metres a second to x and y: it veers over minutes and comes in gusts that run over the land. The grass bends the same way (Grass.h).
    static Slope air(double wind, double t, double x, double y) {
        const double a=.9273+.7*std::sin(t/97)+.25*std::sin(t/31+1), k=t*.55-(x*.8+y*.6)*.035, v=wind*std::max(0.,.80+.45*std::sin(k)+.30*std::sin(k*2.3+1.7)+.16*std::sin(k*5.1+.6)); return {v*std::sin(a),v*std::cos(a)}; }
    /// A ball the wind blows, for dt seconds; t: seconds of the herd. It holds on to the ground while r.hold runs, and where the wind is too weak it lies.
    template<class Slopes, class May> static void ball(Ride& r, double& x, double& y, double& yaw, double t, double dt, const Ways& w, const Slopes& slope, const May& may) {
        r.hold=std::max(0.,r.hold-dt); const Slope s=slope(x,y), wind=air(w.wind,t,x,y); const double wx=wind.x-r.vx, wy=wind.y-r.vy, past=std::hypot(wx,wy), cosine=1/std::sqrt(1+s.x*s.x+s.y*s.y), k=1+w.spin(), holds=(w.soft()+(r.hold>0 ? .9 : 0))*w.gravity*cosine/k;
        double ax=(w.drag*past*wx-w.gravity*s.x*cosine)/k, ay=(w.drag*past*wy-w.gravity*s.y*cosine)/k; const double v=std::hypot(r.vx,r.vy);
        if (v<1e-3) { const double a=std::hypot(ax,ay); if (a<=holds) { r.v=r.vx=r.vy=0; return; } ax*=1-holds/a; ay*=1-holds/a; r.vx=ax*dt; r.vy=ay*dt; }
        else { r.vx+=ax*dt; r.vy+=ay*dt; const double u=std::hypot(r.vx,r.vy), left=std::max(0.,u-holds*dt); if (u>0) { r.vx*=left/u; r.vy*=left/u; } }
        r.v=std::hypot(r.vx,r.vy); if (r.v<1e-3) return;
        double nx=x+r.vx*dt, ny=y+r.vy*dt;
        if (!may(nx,ny)) {      // against something: it loses its speed and goes on round it, on the side that is free, or stays
            bool round=false; for (double a:{.7,-.7,1.3,-1.3}) { const double vx=(r.vx*std::cos(a)+r.vy*std::sin(a))*.35, vy=(r.vy*std::cos(a)-r.vx*std::sin(a))*.35; if (!may(x+vx*dt,y+vy*dt)) continue; r.vx=vx; r.vy=vy; round=true; break; }
            if (!round) { r.v=r.vx=r.vy=0; return; } r.v=std::hypot(r.vx,r.vy); nx=x+r.vx*dt; ny=y+r.vy*dt; }
        // It rolls just the way it goes. Blown back the way it came it rolls backwards instead of turning about at once.
        const double way=std::atan2(r.vx,r.vy); const bool back=std::cos(way-yaw)<0; yaw=std::remainder(back ? way+kTurn/2 : way,kTurn); r.rolled+=(back ? -1 : 1)*r.v*dt; x=nx; y=ny;
    }

    /// A rider for dt seconds: metres a second it goes at, when its legs would push it at `pushes`. Down a slope it draws them up and lets itself run, no faster than it dares.
    static double ride(Ride& r, double pushes, double rise, double dt, const Ways& w, double most) {
        const double free=pull(w,r.v,rise); if (r.v<pushes) r.v=std::min(pushes,r.v+std::max(free,0.)*dt+1.6*dt); else r.v=std::max(pushes>0 ? pushes : 0,r.v+(pushes>0 ? free : std::min(free,0.)-.30*w.gravity)*dt);
        r.v=std::clamp(r.v,0.,most); const double up=pushes>0 && r.v>pushes*1.15 ? 1 : 0; r.curl+=std::clamp(up-r.curl,-3*dt,3*dt); return r.v; }
};

} // namespace genesis::world
