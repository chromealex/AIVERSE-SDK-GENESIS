#pragma once
// The camera that goes where it looks, under water and low over it, through the surface both ways. Only numbers, no renderer.
//
//   Dive dive;  dive.start(body, direction, -.35, heading, look, true);     // through the surface; or at a depth at once
//   dive.start(body, direction, 12, heading, look, false);                  // from the air
//   dive.stroke(ahead,aside,fast);                                          // -1..1, holds until the next call
//   dive.wheel(.3); dive.look(dx,dy); dive.sink(.5);                        // 0 the surface, 1 the bed
//   each frame:  if (dive.on()) dive.step(dt, radius, ground); ...  dive.eye(radius), dive.axes()       in the body's axes
//
// ground(direction) is the height of the land or the bed over the still sea. The way of a frame is walked in short steps, so no speed
// goes through a wall. step() is false when the camera that circles a point on the ground takes over again.
#include "../planet/Tile.h"
#include <algorithm>
#include <cmath>

namespace genesis::world {

class Dive {
    using Vec=planet::Vec;
public:
    static constexpr double kShallow=-1.2, kTouch=1.6;      // no way under water over a bed higher than this; the wheel goes through the surface from here, m
    struct Turn { Vec right, up, back; };

    bool on() const { return on_; }
    int body() const { return body_; }
    /// Height over the still sea, below zero; heading from north eastwards, look up from the level, radians.
    void start(int body, Vec direction, double height, double heading, double look, bool splash) {
        on_=true; body_=body; to_=planet::normalize(direction); height_=height; heading_=heading; look_=look;
        level_=splash; goal_=-.22; rise_=0; wide_=splash || height>0 ? 0 : 1; bed_=0; landing_=false; way_={}; ahead_=aside_=0; glide_.time=0; led_=false; meant_=splash ? 0 : std::min(height,0.);
    }
    /// The height it was sent to, when a coarse bed did not let it start there.
    void sent(double height) { meant_=std::min(height,0.); }
    /// On to another place in the same water, over what stands between the two; a touch of the controls ends it.
    void glide(double radius, Vec direction, double height, double heading, double look) {
        const Vec to=planet::normalize(direction); const double way=std::hypot(planet::length(to-to_)*radius,height-height_);
        glide_={0,std::clamp(1.2+.45*std::sqrt(way),1.4,12.),to_,to,height_,height,heading_,heading_+std::remainder(heading-heading_,2*planet::kPi),look_,look,std::min(way*.28,45.)};
        meant_=std::min(height,0.); led_=true; rise_=0; level_=landing_=false; way_={}; ahead_=aside_=0;
    }
    bool gliding() const { return glide_.time>0; }
    /// Where it is now is where glide() took it; false once a hand has moved it.
    bool led() const { return led_; }
    bool air() const { return height_>=0; }
    void leave() { on_=false; }
    /// Logarithm of a distance as the wheel over the ground gives it, positive outwards. Deep water is passed faster.
    void wheel(double f) { free(); meant_=0; if (air()) landing_=true; else rise_+=f*(1.1+.85*std::fabs(height_)); }
    void look(double dx, double dy) { free(); heading_-=dx*.0032; look_=std::clamp(look_+dy*.0032,-1.5,1.5); level_=landing_=false; }
    void stroke(double ahead, double aside, bool fast) { ahead_=ahead; aside_=aside; fast_=fast; if (ahead!=0 || aside!=0) free(), meant_=0, level_=landing_=false; }
    /// The page's own slider of depth: a share of the way to the bed, finer near the surface.
    void sink(double to) {
        free(); meant_=0; const double now=std::asinh(-height_/5), want=std::clamp(to,0.,1.)*std::asinh(std::max(-bed_-.4,1.)/5);
        rise_=0; height_=-std::sinh(now+std::clamp(want-now,-.25,.25)*.5)*5;
    }
    double level() const { return std::clamp(std::asinh(-height_/5)/std::asinh(std::max(-bed_-.4,1.)/5),0.,1.); }
    template<class Ground> bool step(double dt, double radius, const Ground& ground) {
        bed_=ground(to_); wide_+=((air() ? 0 : 1)-wide_)*(1-std::exp(-dt*3));
        if (gliding()) {
            Glide& g=glide_; g.gone=std::min(1.,g.gone+dt/g.time); const double k=g.gone*g.gone*(3-2*g.gone);
            to_=planet::normalize(g.from*(1-k)+g.to*k); bed_=ground(to_); heading_=g.heading0+(g.heading1-g.heading0)*k; look_=g.look0+(g.look1-g.look0)*k;
            height_=std::max(std::min(g.height0+(g.height1-g.height0)*k+g.arc*4*k*(1-k),std::max({g.height0,g.height1,-2.})),bed_+kClear);
            if (g.gone>=1) g.time=0; return true;
        }
        if (landing_) { level_=true; goal_=std::min(look_,-.2); }
        if (level_) { look_+=(goal_-look_)*(1-std::exp(-dt*(landing_ ? 5 : 1.6))); if (std::fabs(look_-goal_)<.01) level_=false; }
        if (landing_ && !level_) return on_=false;
        // The wheel: down to the bed or up and out.
        const double way=rise_*std::min(1.,dt*5); rise_-=way;
        height_+=way<0 ? -std::min(-way,std::max(0.,(height_-bed_-.45)*.5)) : way;
        const bool wheeled=std::fabs(rise_)>.02;
        if (wheeled && way>0 && height_>-.12) return on_=false;
        // The keys. Near the bed and near the surface it is a swimmer's speed, far from both it grows with the room there is.
        const double room=std::max(.5,air() ? std::min(height_,height_-bed_) : height_-bed_), full=air() ? std::clamp(room*(fast_ ? 2.4 : .8),fast_ ? 9. : 3.,2e4) : fast_ ? std::clamp(room*1.6,2.4,14.) : 2.4;
        const V2 want{ahead_*full,aside_*full}; const double k=1-std::exp(-dt*5);
        way_.ahead+=(want.ahead-way_.ahead)*k; way_.aside+=(want.aside-way_.aside)*k;
        const double metres=std::hypot(way_.ahead,way_.aside)*dt;
        if (metres>1e-6) {
            const int n=std::clamp(int(std::ceil(metres/.5)),1,24);
            for (int i=0;i<n;++i) {
                height_+=way_.ahead*dt/n*std::sin(look_);
                const auto [east,north]=axesAt(); const Vec a=north*std::cos(heading_)+east*std::sin(heading_), b=planet::cross(a,to_);
                to_=planet::normalize(to_+a*(way_.ahead*dt/n*std::cos(look_)/radius)+b*(way_.aside*dt/n/radius));
                height_=std::max(height_,ground(to_)+kClear);
            }
            bed_=ground(to_);
        }
        if (sinking()) height_+=(meant_-height_)*(1-std::exp(-dt*2));      // a coarse bed had lifted it
        height_=std::max(height_,bed_+kClear);
        return true;
    }
    /// Metres a second.
    double speed() const { return std::hypot(way_.ahead,way_.aside); }
    static constexpr double kClear=.4;
    bool swimming() const { return gliding() || sinking() || std::fabs(rise_)>1e-3 || level_ || speed()>1e-3; }

    Vec direction() const { return to_; }
    double height() const { return height_; }
    double bed() const { return bed_; }
    double heading() const { return heading_; }
    double pitch() const { return look_; }
    /// 0..1: a mask shows more to the sides than the lens over the ground.
    double wide() const { return wide_; }
    Vec eye(double radius) const { return to_*(radius+height_); }
    Turn axes() const {
        const auto [east,north]=axesAt();
        const Vec a=north*std::cos(heading_)+east*std::sin(heading_), right=planet::normalize(planet::cross(a,to_)), back=(a*std::cos(look_)+to_*std::sin(look_))*-1.;
        return {right,planet::cross(back,right),back};
    }

private:
    /// Above the height it was sent to, though the bed leaves room now.
    bool sinking() const { return meant_<0 && height_>std::max(meant_,bed_+kClear)+.01; }
    void free() { if (gliding()) meant_=0; glide_.time=0; led_=false; }
    bool on_=false, led_=false, level_=false, landing_=false, fast_=false;
    int body_=-1;
    Vec to_{0,0,1};
    double height_=0, heading_=0, look_=0, goal_=0, rise_=0, bed_=0, meant_=0, wide_=1, ahead_=0, aside_=0;
    struct Glide { double gone=0, time=0; Vec from{}, to{}; double height0=0, height1=0, heading0=0, heading1=0, look0=0, look1=0, arc=0; } glide_;
    struct V2 { double ahead=0, aside=0; } way_;
    struct Flat { Vec east, north; };
    Flat axesAt() const { const Vec e=std::fabs(to_.y)>.9999 ? Vec{0,0,1} : planet::normalize(planet::cross(Vec{0,1,0},to_)); return {e,planet::cross(to_,e)}; }
};

} // namespace genesis::world
