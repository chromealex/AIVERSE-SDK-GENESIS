#pragma once
// The camera under water: it swims instead of circling a point on the ground. Only numbers, no renderer.
//
//   Dive dive;  dive.start(body, direction, -.35, heading, look, true);          // through the surface; or at a depth at once
//   dive.wheel(.3); dive.look(dx,dy); dive.swim(ahead,aside,dt); dive.sink(.5);  // 0 the surface, 1 the bed
//   each frame:  if (dive.on()) dive.step(dt, bed); ...  dive.eye(radius), dive.axes()       in the body's axes
//
// step() says when the diver has come up again, and why: on() is false from then on.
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
        level_=splash; goal_=-.22; rise_=0; wide_=splash ? 0 : 1; bed_=0;
    }
    void leave() { on_=false; }
    /// Logarithm of a distance as the wheel over the ground gives it, positive outwards. Deep water is passed faster.
    void wheel(double f) { rise_+=f*(1.1+.85*std::fabs(height_)); }
    void look(double dx, double dy) { heading_-=dx*.0032; look_=std::clamp(look_+dy*.0032,-1.5,1.5); level_=false; }
    /// Metres a second at full stroke are the caller's: ahead and aside, -1..1.
    void swim(double ahead, double aside, double metres, double radius) {
        height_+=ahead*metres*std::sin(look_);
        const auto [east,north]=ground(); const Vec a=north*std::cos(heading_)+east*std::sin(heading_), b=planet::cross(a,to_);
        to_=planet::normalize(to_+a*(ahead*metres*std::cos(look_)/radius)+b*(aside*metres/radius));
    }
    /// The page's own slider of depth: a share of the way to the bed, finer near the surface.
    void sink(double to) {
        const double now=std::asinh(-height_/5), want=std::clamp(to,0.,1.)*std::asinh(std::max(-bed_-.4,1.)/5);
        rise_=0; height_=-std::sinh(now+std::clamp(want-now,-.25,.25)*.5)*5;
    }
    double level() const { return std::clamp(std::asinh(-height_/5)/std::asinh(std::max(-bed_-.4,1.)/5),0.,1.); }
    /// bed: height of the bed under the diver. False when the diver has come out of the water.
    bool step(double dt, double bed) {
        bed_=bed; wide_+=(1-wide_)*(1-std::exp(-dt*3));
        if (level_) { look_+=(goal_-look_)*(1-std::exp(-dt*1.6)); if (std::fabs(look_-goal_)<.01) level_=false; }
        const double way=rise_*std::min(1.,dt*5); rise_-=way;
        height_+=way<0 ? -std::min(-way,std::max(0.,(height_-bed-.45)*.5)) : way;
        if (bed>-.75 || (height_>-.12 && (rise_>.02 || bed>-.8))) return on_=false;
        height_=std::max(std::min(height_,-.12),bed+.4);
        return true;
    }
    bool swimming() const { return std::fabs(rise_)>1e-3 || level_ || wide_<.999; }

    Vec direction() const { return to_; }
    double height() const { return height_; }
    double bed() const { return bed_; }
    double heading() const { return heading_; }
    double pitch() const { return look_; }
    /// 0..1: a mask shows more to the sides than the lens over the ground.
    double wide() const { return wide_; }
    Vec eye(double radius) const { return to_*(radius+height_); }
    Turn axes() const {
        const auto [east,north]=ground();
        const Vec a=north*std::cos(heading_)+east*std::sin(heading_), right=planet::normalize(planet::cross(a,to_)), back=(a*std::cos(look_)+to_*std::sin(look_))*-1.;
        return {right,planet::cross(back,right),back};
    }

private:
    bool on_=false, level_=false;
    int body_=-1;
    Vec to_{0,0,1};
    double height_=0, heading_=0, look_=0, goal_=0, rise_=0, bed_=0, wide_=1;
    struct Ground { Vec east, north; };
    Ground ground() const { const Vec e=std::fabs(to_.y)>.9999 ? Vec{0,0,1} : planet::normalize(planet::cross(Vec{0,1,0},to_)); return {e,planet::cross(to_,e)}; }
};

} // namespace genesis::world
