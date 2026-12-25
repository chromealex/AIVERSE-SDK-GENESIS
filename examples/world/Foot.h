#pragma once
// The camera on foot: a walker on the ground of any solid body. Only numbers, no renderer.
//
//   Foot foot;  foot.start(body, direction, heading, look, gravity, airless);
//   foot.look(dx,dy);  foot.push(ahead,aside,fast);  foot.jump();
//   each frame:  if (foot.on()) foot.step(dt, R, height, free); ...  foot.eye(R), foot.axes()      in the body's axes
//   foot.trail(): where the soles went since the last call, for Tracks::tread(); the ground there is asked again.
//
// height(direction) is the ground of the finest step, free(direction) false where a craft or a stone stands in the way.
// The pace follows the body's gravity: a walk has the Froude number .5, a lope 1.6. On the Moon that is 0.9 and 1.5 m/s, as
// the crews of Apollo went; the jump of a suited astronaut there is the 0.42 m of John Young's salute.
#include "../planet/Tile.h"
#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

namespace genesis::world {

class Foot {
    using Vec=planet::Vec;
public:
    static constexpr double kEye=1.7, kLeg=.92, kSteep=.75, kKnee=.35;     // metres; slope no sole holds on; a ledge one steps over
    struct Turn { Vec right, up, back; };

    bool on() const { return on_; }
    bool airless() const { return suit_; }
    int body() const { return body_; }
    /// Heading from north eastwards, look up from the level, radians. gravity in m/s^2. suit: no air to breathe. ground: its height there, so that
    /// height() is right before the first step.
    void start(int body, Vec direction, double heading, double look, double gravity, bool suit, double ground=NAN) {
        *this={}; if (std::isfinite(ground)) { ground_=eye_=ground; known_=true; } on_=true; body_=body; to_=planet::normalize(direction); heading_=heading; look_=std::clamp(look,-1.5,1.5);
        g_=std::max(gravity,.02); suit_=suit; leap_=suit ? 1.17 : 2.6; walk_=std::sqrt(.5*g_*kLeg); lope_=std::sqrt(1.6*g_*kLeg);
        // Next to no weight: a push would throw the walker off, so nobody moves faster than the ground can hold.
        lope_=std::max(lope_,.12); walk_=std::max(walk_,.06);
    }
    void leave() { on_=false; }
    void look(double dx, double dy) { heading_-=dx*.0032; look_=std::clamp(look_+dy*.0032,-1.5,1.5); }
    /// Where the walker wants to go: ahead and aside, -1..1. Holds until the next call.
    void push(double ahead, double aside, bool fast) { const double l=std::max(1.,std::hypot(ahead,aside)); ahead_=ahead/l; aside_=aside/l; fast_=fast; }
    double pushed() const { return ahead_; }
    void jump() { if (on_ && lift_<=0 && rise_<=0) rise_=leap_; }

    template<class Height, class Free> void step(double dt, double radius, const Height& height, const Free& free) {
        if (!on_ || !(dt>0)) return;
        dt=std::min(dt,.25);
        const auto [east,north]=ground(); const Vec a=north*std::cos(heading_)+east*std::sin(heading_), b=planet::cross(a,to_);
        const double pace=fast_ ? lope_ : walk_;
        if (lift_<=0) {                                                     // in flight there is nothing to push against
            const Vec want=(a*ahead_+b*aside_)*pace, off=want-speed_; const double most=std::max(.6*g_,.25)*dt, l=planet::length(off);
            speed_=l<=most ? want : speed_+off*(most/l);
        }
        if (!known_) { ground_=height(to_); known_=true; }
        double left=planet::length(speed_)*dt;
        while (left>1e-7) {                                                 // short steps: no way through a wall in one frame
            const double part=std::min(left,.12); left-=part;
            const Vec along=planet::normalize(speed_); double way=0;
            for (const double turn:{0.,.6,-.6,1.2,-1.2,1.65,-1.65}) {                  // round an obstacle
                const double slow=std::max(std::cos(turn),.35); const Vec d=along*std::cos(turn)+planet::cross(to_,along)*std::sin(turn), next=planet::normalize(to_+d*(part*slow/radius));
                const double h=height(next); if ((h-ground_>std::max(kSteep*part,.0) && height(planet::normalize(to_+d*(.5/radius)))-ground_>kKnee && h>ground_+lift_) || !free(next)) continue;
                way=part*slow; mark(next,way,radius); if (lift_>0) lift_=std::max(0.,lift_+ground_-h); to_=next; ground_=h; break;
            }
            if (way==0) { speed_={}; break; }
        }
        const double base=height(to_); if (lift_>0) lift_=std::max(0.,lift_+ground_-base); ground_=base;
        if (rise_>0 || lift_>0) { lift_+=rise_*dt-.5*g_*dt*dt; rise_-=g_*dt; if (lift_<=0) { lift_=0; rise_=0; fresh_=true; } }
        const Vec keep=speed_-to_*planet::dot(speed_,to_); speed_=keep;     // level with the ground under the walker
        const double v=planet::length(speed_); swing_+=(std::min(1.,v/std::max(walk_,1e-6))*(lift_>0 ? 0 : 1)-swing_)*(1-std::exp(-dt*6));
        // The eye follows the ground softly, so a stone underfoot is no jolt.
        eye_=std::isfinite(eye_) ? eye_+(ground_-eye_)*(1-std::exp(-dt*9)) : ground_; eye_=std::clamp(eye_,ground_-.5,ground_+.5);
    }
    bool moving() const { return lift_>0 || rise_>0 || planet::length(speed_)>1e-4 || ahead_!=0 || aside_!=0 || swing_>1e-3 || std::fabs(eye_-ground_)>1e-3; }

    Vec direction() const { return to_; }
    double heading() const { return heading_; }
    double pitch() const { return look_; }
    double lift() const { return lift_; }
    double speed() const { return planet::length(speed_); }
    double gone() const { return gone_; }                                   // metres walked
    /// Height of the eye above the radius.
    double height() const { return (std::isfinite(eye_) ? eye_ : ground_)+kEye+lift_+.022*swing_*std::cos(gone_/kStride*2*planet::kPi); }
    Vec eye(double radius) const { return to_*(radius+height()); }
    Turn axes() const {
        const auto [east,north]=ground(); const Vec a=north*std::cos(heading_)+east*std::sin(heading_), right=planet::normalize(planet::cross(a,to_)), back=(a*std::cos(look_)+to_*std::sin(look_))*-1.;
        return {right,planet::cross(back,right),back};
    }
    /// Places of the route since the last call; `true`: the walker was in the air before it, so the route begins anew.
    std::vector<std::pair<Vec,bool>> trail() { return std::exchange(trail_,{}); }

private:
    static constexpr double kStride=.62;                                    // as Tracks lays the soles
    bool on_=false, suit_=false, fast_=false, known_=false, fresh_=true;
    int body_=-1;
    Vec to_{0,0,1}, speed_{};
    double heading_=0, look_=0, g_=9.81, leap_=2.6, walk_=2.1, lope_=3.8, ahead_=0, aside_=0, ground_=0, lift_=0, rise_=0, swing_=0, eye_=NAN, gone_=0, since_=0;
    std::vector<std::pair<Vec,bool>> trail_;

    void mark(Vec next, double way, double radius) {
        gone_+=way; if (lift_>0) { fresh_=true; since_=0; return; }
        if (fresh_) { trail_.push_back({to_,true}); fresh_=false; since_=0; }
        since_=planet::length(next-trail_from(next))*radius; if (since_>=kStride/2) { trail_.push_back({next,false}); last_=next; }
    }
    Vec last_{};
    Vec trail_from(Vec now) { if (!trail_.empty()) last_=trail_.back().first; return planet::length(last_)>0 ? last_ : now; }
    struct Ground { Vec east, north; };
    Ground ground() const { const Vec e=std::fabs(to_.y)>.9999 ? Vec{0,0,1} : planet::normalize(planet::cross(Vec{0,1,0},to_)); return {e,planet::cross(to_,e)}; }
};

} // namespace genesis::world
