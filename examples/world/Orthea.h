#pragma once
// The way of the camera over the living ocean of Orthea: from the station to the eddy, the crown, the loops and the columns, by itself or by hand.
// Only numbers, no renderer; what stands there is OrtheaField.h, the picture OrtheaLayer.h.
//
//   orthea::Way way;  way.enter(2600,0,-.4);  way.to(orthea::Columns);      one movement; a hand on the keys or the wheel takes over
//   way.stroke(ahead,aside,up,fast);  way.look(dx,dy);  way.wheel(-.16);     each frame: way.step(dt)
//   way.eye(), way.heading(), way.pitch(), way.grown(), way.seconds();  way.out(): the camera has gone up out of the haze
#include "OrtheaField.h"
#include "../planet/Tile.h"
#include <array>

namespace genesis::world::orthea {
using planet::Vec;
enum Stop { Away, Station, Eddy, Crown, Loops, Columns };
inline constexpr int kStops=6;

class Way {
public:
    static constexpr double kTop=3000, kBody=4, kSide=9000;      // over that the planet takes over again; nothing comes nearer to a wall; how far from the station one may fly
    /// Where the camera stands at a stop, metres, and where it looks, degrees.
    struct Seat { Vec at; double heading, look; };
    static Seat seat(Stop s) { static constexpr Seat k[]={{{0,kTop,900},-90,-20},{{250,690,330},-128,-4},{{1500,620,-300},-90,-24},{{-1500,90,-1500},-118,6},{{1500,160,-3700},-165,6},{{2700,120,-4300},-37,20}}; return k[std::clamp(int(s),0,kStops-1)]; }

    bool on() const { return on_; }
    /// high: metres over the ocean; radians, heading from +x towards +z.
    void enter(double high, double heading, double look) { const double t=t_; *this={}; t_=t; on_=true; eye_={250,std::clamp(high,40.,kTop-40),1500}; heading_=heading; look_=std::clamp(look,-1.5,1.5); keep(); }
    void leave() { on_=false; going_=false; }
    void set(Stop s) { const Seat q=seat(s); on_=true; eye_=q.at; heading_=q.heading*kTurn; look_=q.look*kTurn; goal_=s; going_=false; way_={}; reach_=0; keep(); }
    /// One movement: up, across and down again, so that it leads over what stands between.
    void to(Stop s) {
        if (s==Columns && (goal_!=Columns || !going_)) born_=t_-8;      // they rise while one comes
        const Seat q=seat(s); goal_=s; going_=true; gone_=0; from_=eye_; there_=s==Away ? Vec{eye_.x,kTop+20,eye_.z} : q.at; own_=false; push_={}; reach_=0; way_={};
        const double l=planet::length(there_-from_); high_=s==Away ? 0 : std::clamp(l*.16,0.,620.); takes_=std::clamp(2.5+std::sqrt(l)*.17,3.,15.); h0_=heading_; p0_=look_;
    }
    bool going() const { return going_; }
    Stop goal() const { return goal_; }
    bool out() const { return on_ && eye_.y>=kTop; }
    /// The stop nearest to the eye, Away where none is near.
    Stop stop() const { int best=0; double least=1300; for (int i=1;i<kStops;++i) if (const double d=planet::length(eye_-seat(Stop(i)).at); d<least) { least=d; best=i; } return Stop(best); }

    void look(double dx, double dy) { heading_+=dx*.0032; look_=std::clamp(look_+dy*.0032,-1.5607,1.5607); own_=true; }
    void stroke(double ahead, double aside, double up, bool fast) { const double l=std::max(1.,std::sqrt(ahead*ahead+aside*aside+up*up)); push_={aside/l,up/l,ahead/l}; fast_=fast; if (pushed()) { going_=false; reach_=0; } }
    bool pushed() const { return push_.x!=0 || push_.y!=0 || push_.z!=0; }
    /// `by`: along which look, right, up and ahead of the eyes: to what is seen there (World::aim). The steps are those of an open sea, tens of times wider than in the rooms of Reach.h.
    void wheel(double f, Vec by={0,0,1}) {
        going_=false; const Vec a{std::cos(heading_),0,std::sin(heading_)}, ahead=a*std::cos(look_)+Vec{0,std::sin(look_),0}, right{-std::sin(heading_),0,std::cos(heading_)};
        by_=planet::normalize(right*by.x+planet::cross(right,ahead)*by.y+ahead*by.z); reach_-=f*(6+std::min(room(eye_)*2.5,500.));
    }
    bool moving() const { return on_ && (going_ || reach_!=0 || planet::length(way_)>1e-3); }
    void step(double dt) {
        dt=std::clamp(dt,0.,.1); t_=std::fmod(t_+dt,36000.); if (!on_) return; const Vec was=eye_;
        if (going_) travel(dt); else fly(dt); keep(); speed_=dt>0 ? planet::length(eye_-was)/dt : 0;
    }

    Vec eye() const { return eye_; }
    double heading() const { return heading_; }
    double pitch() const { return look_; }
    double speed() const { return speed_; }
    double seconds() const { return t_; }
    /// The columns rise for 50 s, stand for two minutes, sink back for 50 s and leave the ocean plain for 20: from 0 to 1.
    double grown() const { const double u=std::fmod(t_-born_+36000,240.); return u<50 ? ease(u/50) : u<170 ? 1 : u<220 ? 1-ease((u-170)/50) : 0; }
    /// Metres to the nearest thing.
    double room(Vec p) const { orthea::Field f; f.pWhen={float(t_),float(grown()),1,0}; return f.room(vec3(float(p.x),float(p.y),float(p.z))); }

private:
    static constexpr double kTurn=planet::kPi/180;
    bool on_=false, going_=false, fast_=false, own_=false; Stop goal_=Away; double t_=40, born_=0;
    Vec eye_{}, way_{}, push_{}, by_{0,0,1}, from_{}, there_{}; double heading_=0, look_=0, h0_=0, p0_=0, gone_=0, takes_=1, high_=0, reach_=0, speed_=0;

    static double ease(double t) { t=std::clamp(t,0.,1.); return t*t*(3-2*t); }
    static double turnTo(double from, double to) { return std::remainder(to-from,2*planet::kPi); }
    void travel(double dt) {
        gone_=std::min(gone_+dt/takes_,1.); const double k=ease(gone_); eye_=from_+(there_-from_)*k+Vec{0,high_*4*k*(1-k),0};
        if (!own_ && goal_!=Away) { const Seat q=seat(goal_); const double w=ease((gone_-.05)/.9); heading_=h0_+turnTo(h0_,q.heading*kTurn)*w; look_=p0_+(q.look*kTurn-p0_)*w; }
        if (gone_>=1) going_=false;
    }
    void fly(double dt) {
        const double free=std::max(room(eye_),4.), full=fast_ ? std::clamp(free*3,60.,900.) : std::clamp(free,14.,260.); const Vec a{std::cos(heading_),0,std::sin(heading_)}, ahead=a*std::cos(look_)+Vec{0,std::sin(look_),0}, right{-std::sin(heading_),0,std::cos(heading_)};
        const Vec want=right*(push_.x*full)+Vec{0,push_.y*full,0}+ahead*(push_.z*full); way_=way_+(want-way_)*(1-std::exp(-dt*4)); if (!pushed() && planet::length(way_)<1e-3) way_={};
        const double part=reach_*std::min(1.,dt*7); reach_-=part; if (std::fabs(reach_)<1e-3) reach_=0;
        const Vec go=way_*dt+by_*part; const double l=planet::length(go); if (l<1e-7) return;
        for (double left=l;left>1e-6;) { const double s=std::min(left,std::max(room(eye_)*.7,1.)); eye_=eye_+go*(s/l); keep(); left-=s; }      // never farther at once than there is room
        const double r=std::hypot(eye_.x,eye_.z); if (r>kSide) { eye_.x*=kSide/r; eye_.z*=kSide/r; }
    }
    // Out along the normal of whatever is too near; what grows pushes the camera aside.
    void keep() {
        for (int i=0;i<24;++i) {
            const double d=room(eye_); if (d>=kBody*.98) return; const double e=.6;
            Vec n{room(eye_+Vec{e,0,0})-room(eye_-Vec{e,0,0}),room(eye_+Vec{0,e,0})-room(eye_-Vec{0,e,0}),room(eye_+Vec{0,0,e})-room(eye_-Vec{0,0,e})}; const double l=planet::length(n); n=l<1e-9 ? Vec{0,1,0} : n*(1/l);
            eye_=eye_+n*(kBody-d+.05);
        }
        eye_.y+=2;
    }
};
} // namespace genesis::world::orthea
