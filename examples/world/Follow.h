#pragma once
// The camera that goes along with one animal: the hand turns round it, the wheel brings it nearer. Only numbers, no renderer.
//
//   Follow f;  f.start(body, id, target, eye, look, tan(half the picture), flies);      // from where the eye is: the first picture is the last one of the camera before
//   f.look(dx,dy);  f.wheel(-.16);
//   each frame:  if (f.on()) f.step(dt, &target or nullptr, height);   f.eye(), f.axes()
//   if (f.lost()) ...                 // nobody has seen it for a second: the camera has come to rest, let it go
//
// Metres, the axes of the body. A target is the middle of the animal, the radius of a ball round it and the way out of the body there; its place comes a
// picture late and a little uneven, so the camera keeps a place and a speed of its own that follow it: no lag behind a steady walk and no tremble.
// height(direction, metres) is the ground there over the middle of the body; false where none is loaded.
#include "Course.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace genesis::world {

class Follow {
public:
    struct Target { Vec middle; double radius=1; };
    static constexpr double kFar=60, kLeast=300, kClear=.35, kPatience=1;       // how many radii away at most, but so many metres anywhere; metres over the ground; seconds without the animal

    bool on() const { return on_; }
    int body() const { return body_; }
    std::uint32_t id() const { return id_; }
    /// Nobody has seen the animal for a while.
    bool lost() const { return on_ && gone_>kPatience; }
    /// The camera still comes nearer or turns: not yet where it is going to stay.
    bool settling() const { return on_ && (ease_<1 || std::fabs(far_.v)>.02 || std::fabs(high_.v)>.02); }
    /// Metres from the eye to the ball round the animal.
    double gap() const { return length(eye_-at_)-radius_*1.1; }
    double distance() const { return std::exp(far_.x); }
    /// Height of the eye over the level of the animal, radians; the way from it to the eye, level.
    double pitch() const { return high_.x; }
    Vec back() const { return back_; }
    Vec middle() const { return at_; }
    double speed() const { return length(speed_); }
    Vec eye() const { return eye_; }
    Axes axes() const { return look_; }

    void start(int body, std::uint32_t id, const Target& t, Vec eye, const Axes& look, double half, bool flies) {
        *this={}; on_=true; body_=body; id_=id; flies_=flies; radius_=t.radius; at_=t.middle; half_=std::max(half,.05);
        const Vec up=course::unit(at_), way=eye-at_; const double far=std::max(length(way),radius_*.5), rise=std::asin(course::clamp(dot(way,up)/far,-1,1));
        // Right over it the top of the picture says where ahead is.
        Vec flat=way-up*dot(way,up); if (length(flat)<far*.02) flat=(look.y-up*dot(look.y,up))*-1; if (length(flat)<1e-6) flat=cross(up,look.x); back_=course::unit(flat);
        far_.x=std::log(far); high_.x=rise;
        // Whoever is near enough already stays there; from afar the camera comes until the animal fills a third of the picture, and low enough to see it from the side.
        const double good=std::log(std::max(radius_/half_*2.6,1.2)); farGoal_=course::clamp(far_.x,std::log(nearest()),good+.5); if (far_.x>good+.5) farGoal_=good;
        rest_=highGoal_=course::clamp(rise,flies ? -.5 : .1,flies ? .6 : .5);
        pace_=course::clamp(1.8/(1+.25*std::fabs(farGoal_-far_.x)),.8,1.6);
        place(); was_=course::quat({mine(look.x),mine(look.y),mine(look.z)});
        const double turn=2*std::acos(std::min(1.,std::fabs(was_.w))); ease_=0; easeTime_=course::clamp(turn/.8,.6,2.5); eye_=eye; look_=look;
    }
    void leave() { on_=false; }
    /// Pixels of a hand: round the animal, over it and down.
    void look(double dx, double dy) { hands(); turn_-=dx*.0052; highGoal_=course::clamp(highGoal_+dy*.0042,lowest(),1.5); }
    /// Logarithm of the distance, positive outwards.
    void wheel(double f) { hands(); farGoal_=course::clamp(farGoal_+f,std::log(nearest()),std::log(farthest())); }

    /// `now` null: the animal was not there in this frame. `hidden`: something stands between, and as long as nobody has touched the camera it looks over that.
    template<class Height> void step(double dt, const Target* now, const Height& height, bool hidden=false) {
        if (!on_ || !(dt>0)) return;
        dt=std::min(dt,.25);
        if (now) {
            radius_+=(now->radius-radius_)*(1-std::exp(-dt*4)); const Vec next=at_+speed_*dt, off=now->middle-next;
            if (length(off)>std::max(60.,radius_*20)) { at_=now->middle; speed_={}; }       // another place altogether
            else { const double a=1-std::exp(-dt*7), b=a*a/(2-a); at_=next+off*a; speed_=speed_+off*(b/dt); }
            gone_=0;
        } else { gone_+=dt; at_=at_+speed_*dt; speed_=speed_*std::exp(-dt*5); }
        const Vec up=course::unit(at_); back_=course::unit(back_-up*dot(back_,up));      // carried along over the round ground
        const double go=turn_*(1-std::exp(-dt*12)); turn_-=go; back_=course::rotate(back_,up,go);
        // What hid the animal is behind it, or the ground has come in finer: the camera sinks back to where it was. Hidden again on the way down, it waits longer before the next try.
        if (touched_) rest_=highGoal_;
        else if (hidden) { if (clear_>0 && highGoal_>rest_) wait_=std::min(wait_*2,40.); clear_=0; highGoal_=std::min(highGoal_+dt*.45,std::max(1.,rest_)); }
        else if ((clear_+=dt)>wait_ && highGoal_>rest_) highGoal_=std::max(highGoal_-dt*.15,rest_);
        if (clear_>60) wait_=2;
        far_.to(farGoal_,pace_,dt); high_.to(highGoal_,pace_,dt);
        place();
        // Never into the ground nor under it. The eye sees a crest half a second ahead, rises in time and sinks slowly.
        const double r=length(eye_); const Vec pace=run_ ? (eye_-bare_)*(1/dt) : Vec{}; bare_=eye_; run_=true; double need=0, now_=0;
        for (const double ahead:{0.,.2,.45,.7}) { const Vec p=eye_+pace*ahead; double ground=0; if (!height(course::unit(p),ground)) continue; const double up_=std::max(0.,ground+clear()-length(p)); need=std::max(need,up_*(1-ahead*.5)); if (ahead==0) now_=up_; }
        lift_=std::max(lift_+(need-lift_)*(1-std::exp(-dt*(lift_<need ? 5 : 1.6))),now_-clear()*.6);
        if (lift_>1e-4) { eye_=eye_*((r+lift_)/r); face(); }
        if (ease_<1) { ease_=std::min(1.,ease_+dt/easeTime_); const Axes gap=course::axes(course::slerp(was_,{},course::smooth(0,1,ease_))), a=look_; const auto out=[&](Vec v) { return a.x*v.x+a.y*v.y+a.z*v.z; }; look_={out(gap.x),out(gap.y),out(gap.z)}; }
    }
private:
    using Quat=course::Quat;
    /// Comes to its goal without a jerk and without going past it.
    struct Soft { double x=0, v=0; void to(double goal, double pace, double dt) { const double w=pace*2, e=std::exp(-w*dt), d=x-goal, k=v+w*d; x=goal+(d+k*dt)*e; v=(v-w*k*dt)*e; } };
    double nearest() const { return std::max(radius_*1.45,.25); }
    double farthest() const { return std::max(radius_*kFar,kLeast); }
    double clear() const { return std::min(kClear,radius_*.5); }
    double lowest() const { return flies_ ? -1.3 : -.35; }
    void hands() { touched_=true; pace_=6; }
    Vec mine(Vec v) const { return {dot(look_.x,v),dot(look_.y,v),dot(look_.z,v)}; }
    void place() { const Vec up=course::unit(at_); const double d=distance(); eye_=at_+(back_*std::cos(high_.x)+up*std::sin(high_.x))*d; face(); }
    void face() { const Vec up=course::unit(at_), z=course::unit(eye_-at_), x=course::unit(cross(up,back_)); look_={x,cross(z,x),z}; }

    bool on_=false, flies_=false, touched_=false; int body_=-1; std::uint32_t id_=0; double radius_=1, half_=.3, gone_=0, lift_=0;
    bool run_=false; Vec at_, speed_, back_{1,0,0}, eye_, bare_; Axes look_; Soft far_, high_; double farGoal_=0, highGoal_=0, turn_=0, pace_=2, rest_=0, clear_=0, wait_=2;
    Quat was_; double ease_=1, easeTime_=1;
};

} // namespace genesis::world
