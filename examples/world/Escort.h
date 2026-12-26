#pragma once
// A camera that stays with something that flies: from the ground beside the pad, or along with it. No renderer; the axes are those of the body it is told from.
//
//   escort.watch(body, Escort::Rocket);  escort.turn(dx,dy); escort.wheel(f);
//   each frame:  escort.step(dt, target);   escort.eye(), escort.right(), up(), back(), escort.lens()
#include "../planet/Tile.h"
#include <algorithm>
#include <cmath>

namespace genesis::world {
using planet::Vec;

class Escort {
public:
    enum What { Nothing, Rocket, Station, Ship, Satellite, Mine, Yard, Far, Ferry };
    /// at: its middle; size: half its length, m; stand: a place on the ground from which it is watched, used while ground() is on.
    struct Target { Vec at, up, along; double size=30; Vec stand; bool there=true; };

    void watch(int body, What what, bool ground, double yaw=.9, int which=0) { body_=body; what_=what; which_=which; ground_=ground; yaw_=yaw; pitch_=what==Rocket ? .10 : .30; reach_=want_=what==Rocket ? 4.2 : 3.4; fresh_=true; zoom_=1; }
    /// From where the camera is now, instead of a cut: its eye and the way back from its gaze, in the axes of the body.
    void join(Vec eye, Vec back, Vec up) { from_=eye; fromBack_=back; fromUp_=up; join_=0; }
    /// From the side the light falls on, a little to one side of it. sun: towards it, in the axes of the body.
    void lit(Vec sun) { sun_=sun; bright_=true; }
    /// From exactly this side, in the axes of the body.
    void from(Vec way) { sun_=way; bright_=exact_=true; }
    /// From so many of its sizes away at first.
    void away(double reach) { reach_=want_=std::clamp(reach,1.35,4000.); }
    void leave() { what_=Nothing; join_=1; }
    /// It has passed to the neighbourhood of another body.
    void move(int body) { body_=body; }
    bool on() const { return what_!=Nothing; }
    int body() const { return body_; }
    int which() const { return which_; }
    What what() const { return what_; }
    bool ground() const { return ground_; }
    void ground(bool on) { if (ground_==on) return; ground_=on; pass_=0; }
    void turn(double dx, double dy) { yaw_-=dx*.005; pitch_=std::clamp(pitch_+dy*.004,-1.35,1.45); }
    void wheel(double f) { if (ground_) near_=std::clamp(near_*std::exp(-f),.3,12.); else want_=std::clamp(want_*std::exp(f),1.35,4000.); }
    bool moving() const { return pass_<1 || join_<1 || std::fabs(want_-reach_)>.002*want_; }

    void step(double dt, const Target& t) {
        body_up_=t.up; reach_*=std::pow(want_/reach_,1-std::exp(-dt*6)); pass_=fresh_ ? 1 : std::min(pass_+dt/2.2,1.);
        const Vec side=planet::normalize(planet::cross(t.along,t.up)), ahead=planet::cross(t.up,side); if (bright_ && exact_) { bright_=exact_=false; yaw_=std::atan2(planet::dot(side,sun_),planet::dot(ahead,sun_)); pitch_=std::asin(std::clamp(planet::dot(t.up,sun_),-1.,1.)); } else if (bright_) { bright_=false; yaw_=std::atan2(planet::dot(side,sun_),planet::dot(ahead,sun_))+.75; pitch_=std::clamp(std::asin(std::clamp(planet::dot(t.up,sun_),-1.,1.))*.5+.12,-.6,.7); } const Vec out=(ahead*std::cos(yaw_)+side*std::sin(yaw_))*std::cos(pitch_)+t.up*std::sin(pitch_);
        // From the one to the other over the hills between them, not through them.
        gap_=t.size*reach_; const Vec with=t.at+out*(t.size*reach_); const double far=planet::length(t.at-t.stand), k=pass_*pass_*(3-2*pass_), g=ground_ ? k : 1-k;
        eye_=with+(t.stand-with)*g+t.up*(std::min(far*.18,400.)*4*k*(1-k)); const Vec to=planet::normalize(t.at-eye_); back_=to*-1.; const Vec up=std::fabs(planet::dot(back_,t.up))>.9995 ? ahead : planet::normalize(eye_)*g+t.up*(1-g); right_=planet::normalize(planet::cross(up,back_)); up_=planet::cross(back_,right_);
        // From the ground a glass brings it nearer the farther it is, so that it keeps a share of the picture.
        zoom_=1+(std::clamp(far*.30*std::pow(1+far/3000,-.35)/(t.size*2)*near_,1.,60.)-1)*g; fresh_=false;
        if (join_<1) { join_=std::min(join_+dt/2.6,1.); const double q=join_*join_*(3-2*join_); eye_=from_+(eye_-from_)*q; back_=planet::normalize(fromBack_*(1-q)+back_*q); const Vec u=planet::normalize(fromUp_*(1-q)+up_*q); right_=planet::normalize(planet::cross(u,back_)); up_=planet::cross(back_,right_); zoom_=1+(zoom_-1)*q; }
    }
    Vec eye() const { return eye_; }
    Vec right() const { return right_; }
    Vec up() const { return up_; }
    Vec back() const { return back_; }
    double zoom() const { return zoom_; }
    /// Metres from the eye to what it stays with. The layers tell how near a thing is by where it stood a frame ago; one that flies a kilometre a second was elsewhere then.
    double gap() const { return ground_ ? 1e300 : gap_; }

private:
    int body_=-1, which_=0; What what_=Nothing; bool ground_=true, fresh_=true, bright_=false, exact_=false; Vec sun_; double gap_=1e300, yaw_=.9, pitch_=.1, reach_=4.2, want_=4.2, near_=1, pass_=1, zoom_=1, join_=1; Vec from_, fromBack_{0,0,1}, fromUp_{0,1,0}; Vec eye_, right_{1,0,0}, up_{0,1,0}, back_{0,0,1}, body_up_;
};
} // namespace genesis::world
