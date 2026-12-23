#pragma once
// The camera that goes where it looks: over land and sea, under water, through the surface both ways. Only numbers, no renderer.
//
//   Dive dive;  dive.start(body, direction, height, heading, look, sea, bed);     // from any camera: nothing turns, nothing moves
//   dive.stroke(ahead,aside,up,fast);                                      // -1..1, holds until the next call
//   dive.look(dx,dy);  dive.wheel(-.16);                                   // a step along the gaze; from below it never leaves the water
//   dive.lift(3); dive.lift(-40);  if (dive.arrived()) ...                 // by itself to a height: to the surface, down to a depth
//   dive.sink(.5);                                                         // 0 the surface, 1 the bed
//   each frame:  if (dive.on()) dive.step(dt, radius, ground, solid);  dive.eye(radius), dive.axes()       in the body's axes
//
// ground(direction) is the height of the land or the bed over the radius of the body; solid(place) moves a place from the planet's
// centre out of what floats there, as ice (default: nothing floats). The way of a frame is walked in short steps, so no
// speed goes through a wall. Only a hand turns the head; the one exception is the way to the surface, where the eyes come to the horizon.
#include "../planet/Tile.h"
#include <algorithm>
#include <cmath>

namespace genesis::world {

class Dive {
    using Vec=planet::Vec;
public:
    static constexpr double kShallow=-1.2, kTouch=1.6;      // no way under water over a bed higher than this; the wheel goes through the surface from here, m
    static constexpr double kClear=.4, kLid=-.6;            // over the ground; the wheel stops here on its way up, m
    struct Turn { Vec right, up, back; };

    bool on() const { return on_; }
    int body() const { return body_; }
    /// Height over the radius, on a body with a sea over the still water; heading from north eastwards, look up from the level, radians.
    void start(int body, Vec direction, double height, double heading, double look, bool sea=true, double bed=0) {
        *this={}; on_=true; body_=body; to_=planet::normalize(direction); height_=height; heading_=heading; look_=std::clamp(look,-kUp,kUp); sea_=sea; bed_=bed;
    }
    bool air() const { return !sea_ || height_>=0; }
    /// The height it was sent to, when a coarse bed did not let it start there.
    void sent(double height) { meant_=std::min(height,0.); }
    /// On to another place in the same water, over what stands between the two; a touch of the controls ends it.
    void glide(double radius, Vec direction, double height, double heading, double look) {
        const Vec to=planet::normalize(direction); const double way=std::hypot(planet::length(to-to_)*radius,height-height_);
        glide_={0,std::clamp(1.2+.45*std::sqrt(way),1.4,12.),to_,to,height_,height,heading_,heading_+std::remainder(heading-heading_,2*planet::kPi),look_,look,std::min(way*.28,45.)};
        meant_=std::min(height,0.); led_=true; lifting_=level_=false; reach_=0; way_={}; ahead_=aside_=up_=0;
    }
    bool gliding() const { return glide_.time>0; }
    /// Where it is now is where glide() took it; false once a hand has moved it.
    bool led() const { return led_; }
    void leave() { on_=false; }
    /// Logarithm of a distance as the wheel over the ground gives it, positive outwards.
    /// `by`: along which look, right, up and ahead of the eyes; what is under the pointer stays there.
    void wheel(double f, Vec by={0,0,1}) {
        free(); meant_=0; lifting_=false; by_=by; const double room=std::max(.5,this->room());
        reach_-=f*(air() ? std::max(5.,3*std::min(room/std::max(-(std::sin(look_)*by.z+std::cos(look_)*by.y),.1),room*4)) : 5+.6*room);
    }
    void look(double dx, double dy) { free(); heading_-=dx*.0032; look_=std::clamp(look_+dy*.0032,-kUp,kUp); level_=false; }
    void stroke(double ahead, double aside, double up, bool fast) {
        const double l=std::max(1.,std::sqrt(ahead*ahead+aside*aside+up*up)); ahead_=ahead/l; aside_=aside/l; up_=up/l; fast_=fast;
        if (ahead!=0 || aside!=0 || up!=0) { free(); meant_=0; lifting_=level_=false; reach_=0; }
    }
    bool pushed() const { return ahead_!=0 || aside_!=0 || up_!=0; }
    /// To a height by itself, straight up or down, gently at both ends; `level`: the eyes come to the horizon on the way. A hand on the keys or the wheel ends it.
    void lift(double height, bool level) { free(); meant_=0; lifting_=true; arrived_=false; goal_=height; ramp_=0; reach_=0; level_=level; }
    bool lifting() const { return lifting_; }
    /// Once, when lift() has come to its end.
    bool arrived() { const bool a=arrived_; arrived_=false; return a; }
    /// The page's own slider of depth: a share of the way to the bed, finer near the surface.
    void sink(double to) {
        const double now=std::asinh(-height_/5), want=std::clamp(to,0.,1.)*std::asinh(std::max(-bed_-.4,1.)/5);
        free(); meant_=0; lifting_=false; reach_=0; height_=-std::sinh(now+std::clamp(want-now,-.25,.25)*.5)*5;
    }
    double level() const { return std::clamp(std::asinh(-height_/5)/std::asinh(std::max(-bed_-.4,1.)/5),0.,1.); }
    template<class Ground> void step(double dt, double radius, const Ground& ground) { step(dt,radius,ground,[](Vec p) { return p; }); }
    template<class Ground, class Solid> void step(double dt, double radius, const Ground& ground, const Solid& solid) {
        const auto clear=[&] { const Vec p=eye(radius), q=solid(p), d=q-p; if (planet::dot(d,d)>1e-12) { const double r=planet::length(q); keep(q*(1/r)); height_=r-radius; known_=false; } };
        if (gliding()) {
            Glide& g=glide_; g.gone=std::min(1.,g.gone+dt/g.time); const double k=g.gone*g.gone*(3-2*g.gone);
            to_=planet::normalize(g.from*(1-k)+g.to*k); bed_=ground(to_); heading_=g.heading0+(g.heading1-g.heading0)*k; look_=g.look0+(g.look1-g.look0)*k;
            height_=std::max(std::min(g.height0+(g.height1-g.height0)*k+g.arc*4*k*(1-k),std::max({g.height0,g.height1,-2.})),bed_+kClear); known_=false;
            if (g.gone>=1) g.time=0; return;
        }
        // Finer ground has come and the bed here lies elsewhere now, in the ocean by hundreds of metres: who swam over it goes with it
        // and is not left in open water with nothing in sight.
        const double was=bed_, above=height_-was; bed_=ground(to_);
        if (known_ && !air() && !lifting_ && meant_==0 && bed_!=was) height_=std::min(height_+(bed_-was)*std::clamp((60-above)/45,0.,1.),std::max(kLid,height_));
        known_=true; const bool wet=!air();
        // The keys. Near the ground, the bed and the surface it is a walker's speed, far from them it grows with the room there is.
        const double room=std::max(.5,this->room()), full=wet ? fast_ ? std::clamp(room*1.2,8.,120.) : std::clamp(room*.35,2.4,40.) : std::clamp(room*(fast_ ? 2.4 : .8),fast_ ? 9. : 3.,2e4);
        const double k=1-std::exp(-dt*5);
        way_=way_+(Vec{ahead_*full,aside_*full,up_*full}-way_)*k; if (!pushed() && planet::length(way_)<1e-3) way_={};
        // The wheel: what is left of its step.
        const double part=reach_*std::min(1.,dt*7); reach_-=part; if (std::fabs(reach_)<1e-3) reach_=0;
        const double ahead=way_.x*dt+part*by_.z, aside=way_.y*dt+part*by_.x, up=way_.z*dt+part*by_.y*std::cos(look_), level=part*-by_.y*std::sin(look_), metres=std::sqrt(ahead*ahead+aside*aside+up*up);
        if (metres>1e-6) {
            const int n=std::clamp(int(std::ceil(metres/.5)),1,48); const double lid=std::max(kLid,height_);
            for (int i=0;i<n;++i) {
                height_+=(ahead*std::sin(look_)+up)/n;
                if (wet && part!=0 && !pushed()) height_=std::min(height_,lid);
                const auto [east,north]=axesAt(); const Vec a=north*std::cos(heading_)+east*std::sin(heading_), b=planet::cross(a,to_);
                const Vec next=planet::normalize(to_+a*((ahead*std::cos(look_)+level)/n/(radius+height_))+b*(aside/n/(radius+height_)));
                keep(next); height_=std::max(height_,ground(to_)+kClear); clear();
            }
            bed_=ground(to_);
        }
        if (lifting_) {
            ramp_=std::min(1.,ramp_+dt/.8); const double to=std::max(goal_,bed_+kClear), left=to-height_, most=(std::fabs(left)*2.2+.7)*ramp_*dt;
            height_+=std::clamp(left,-most,most); if (std::fabs(to-height_)<1e-3) { lifting_=false; arrived_=true; }
        }
        if (level_) { const double to=std::clamp(look_,-.2,.1); look_+=(to-look_)*(1-std::exp(-dt*1.8)); if (std::fabs(look_-to)<.002) level_=false; }
        if (sinking()) height_+=(meant_-height_)*(1-std::exp(-dt*2));      // a coarse bed had lifted it
        height_=std::max(height_,bed_+kClear); clear();
    }
    /// Metres a second.
    double speed() const { return planet::length(way_); }
    bool swimming() const { return gliding() || sinking() || lifting_ || level_ || reach_!=0 || speed()>1e-3; }

    Vec direction() const { return to_; }
    double height() const { return height_; }
    double bed() const { return bed_; }
    double heading() const { return heading_; }
    double pitch() const { return look_; }
    Vec eye(double radius) const { return to_*(radius+height_); }
    Turn axes() const {
        const auto [east,north]=axesAt();
        const Vec a=north*std::cos(heading_)+east*std::sin(heading_), right=planet::normalize(planet::cross(a,to_)), back=(a*std::cos(look_)+to_*std::sin(look_))*-1.;
        return {right,planet::cross(back,right),back};
    }

private:
    static constexpr double kUp=1.5707;
    bool on_=false, sea_=true, level_=false, fast_=false, lifting_=false, arrived_=false, known_=false, led_=false;
    int body_=-1;
    Vec to_{0,0,1}, by_{0,0,1}, way_{0,0,0};            // way_: ahead, aside, up, metres a second
    double meant_=0, height_=0, heading_=0, look_=0, goal_=0, ramp_=0, reach_=0, bed_=0, ahead_=0, aside_=0, up_=0;
    struct Glide { double gone=0, time=0; Vec from{}, to{}; double height0=0, height1=0, heading0=0, heading1=0, look0=0, look1=0, arc=0; } glide_;
    /// Above the height it was sent to, though the bed leaves room now.
    bool sinking() const { return meant_<0 && height_>std::max(meant_,bed_+kClear)+.01; }
    void free() { if (gliding()) meant_=0; glide_.time=0; led_=false; }
    double room() const { const double over=height_-bed_; return !sea_ ? over : height_>=0 ? std::min(height_,over) : std::min(-height_,over); }
    struct Flat { Vec east, north; };
    Flat axesAt() const { const Vec e=std::fabs(to_.y)>.999999 ? Vec{0,0,1} : planet::normalize(planet::cross(Vec{0,1,0},to_)); return {e,planet::cross(to_,e)}; }
    /// To the next place with the same view: near a pole the north itself turns, the eyes must not.
    void keep(Vec next) {
        const auto [east,north]=axesAt(); Vec a=north*std::cos(heading_)+east*std::sin(heading_); to_=next; a=planet::normalize(a-to_*planet::dot(a,to_));
        const auto [e,n]=axesAt(); heading_+=std::remainder(std::atan2(planet::dot(a,e),planet::dot(a,n))-heading_,2*planet::kPi);
    }
};

} // namespace genesis::world
