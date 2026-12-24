#pragma once
// A long lens: the eyes hold a far body in the middle of the picture while it draws near. The camera stays where it stands, only
// its axes and the angle of the picture change, as with a zoom on a tripod. A sun of half a degree is a dot in a wide picture; so
// is its eclipse. Any hand on the camera lets the lens go.
#include "Space.h"
#include <algorithm>
#include <cmath>

namespace genesis::world {

class Tele {
public:
    static constexpr double kWide=.62;          // radians of the height of the usual picture
    /// To `body` (its number in the space), with a picture `fov` radians high, in about `seconds`.
    void hold(int body, double fov, double seconds) { if (body<0) return free(); body_=body; goal_=std::clamp(fov,.01,kWide); pace_=std::max(seconds,.1); }
    void free() { if (body_>=0) { goal_=kWide; pace_=1.2; } }
    void drop() { body_=-1; now_=goal_=kWide; speed_=0; }
    bool on() const { return body_>=0; }
    int body() const { return body_; }
    double fov() const { return now_; }
    /// 0: the usual picture, 1: the eyes are wholly on the body.
    double share() const { const double k=std::clamp(std::log(kWide/now_)/std::log(3.),0.,1.); return k*k*(3-2*k); }
    /// True while the picture changes.
    bool step(double dt) {
        if (body_<0) return false;
        // A spring without a swing: it starts and stops softly.
        const double w=4.6/pace_, x=std::log(now_/goal_); const double a=-w*w*x-2*w*speed_; dt=std::min(dt,.1);
        speed_+=a*dt; now_=goal_*std::exp(x+speed_*dt);
        if (std::fabs(std::log(now_/goal_))<2e-4 && std::fabs(speed_)<2e-4) { const bool wide=goal_>=kWide; now_=goal_; speed_=0; if (wide) drop(); return wide; }
        return true;
    }
    /// The axes of the eyes `from`, turned to the way `to`; `up`: away from the ground.
    Axes turn(const Axes& from, Vec to, Vec up) const {
        const double k=share(); if (k<=0) return from;
        const Vec back=normalize(from.z*(1-k)+to*-k), over=normalize(from.y*(1-k)+up*k), right=normalize(cross(over,back)); return {right,cross(back,right),back};
    }
private:
    int body_=-1; double now_=kWide, goal_=kWide, pace_=1, speed_=0;
};
}
