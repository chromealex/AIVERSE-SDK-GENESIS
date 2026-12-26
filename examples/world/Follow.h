#pragma once
// The camera that goes along with one animal: the hand turns round it, the wheel brings it nearer. Only numbers, no renderer.
//
//   Follow f;  f.start(body, id, target, eye, look, tan(half the picture), flies);      // from where the eye is: the first picture is the last one of the camera before
//   f.look(dx,dy);  f.wheel(-.16);
//   each frame:  if (f.on()) f.step(dt, &target or nullptr, height);   f.eye(), f.axes()
//   if (f.lost()) ...                 // nobody has seen it for a second: the camera has come to rest, let it go
//
// Metres, the axes of the body. A target is the middle of the animal, the radius of a ball round it and the way out of the body there; its place is that
// of the last picture, so the camera keeps a place and a speed of its own and looks where it will be in the next one: no lag behind a steady walk and no tremble.
// Close by the camera holds on to a spot of the skin (Hold.h): the nearer it comes, the more it turns round that spot and goes with it, a turn of the body too,
// and it stops a hand's breadth or less from the hair, by the size of the animal. It never goes into the body.
//   f.hold(id of the spot);  target.held, target.grip: where that spot is now;  target.skin: the nearest skin to the eye, target.fur: how thick the coat on it is
// height(direction, metres) is the ground there over the middle of the body; false where none is loaded.
#include "Course.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace genesis::world {

class Follow {
public:
    struct Skin { bool any=false; Vec at, out; double metres=0; };      // the nearest spot of it, the way out of the body there, metres to the eye; below zero: the eye is inside
    struct Target { Vec middle; double radius=1; double heading=NAN; bool held=false; Vec grip; Skin skin; double fur=0, near=0, sight=0; };      // near: metres to its middle, where a ball round it would say too much; sight: how far one sees there       // heading: radians from north to east
    static constexpr double kFar=60, kLeast=300, kClear=.35, kPatience=1;       // how many radii away at most, but so many metres anywhere; metres over the ground; seconds without the animal

    bool on() const { return on_; }
    int body() const { return body_; }
    std::uint32_t id() const { return id_; }
    /// Nobody has seen the animal for a while.
    bool lost() const { return on_ && gone_>kPatience; }
    /// The camera still comes nearer or turns: not yet where it is going to stay.
    bool settling() const { return on_ && (ease_<1 || std::fabs(far_.v)>.02 || std::fabs(high_.v)>.02); }
    /// Metres from the eye to the ball round the animal.
    double gap() const { return skin_ ? std::max(gap_,.004) : length(eye_-at_)-radius_*1.1; }
    /// It has a spot to hold on to; how much of the camera holds it, 0..1: all of it beside the skin.
    bool holds() const { return held_; }
    double grasp() const { return held_ ? 1-course::smooth(std::log(radius_*.9),std::log(radius_*2.2),far_.x) : 0; }
    /// Near enough for the skin to count: target.skin is wanted.
    bool close() const { return on_ && far_.x<std::log(radius_*3); }
    /// Another spot is held from now on; the camera glides over to it.
    void hold() { const Vec was=focus(); fresh_=true; held_=true; shift_=was; slid_=0; }
    /// What is looked at.
    Vec focus() const { const double k=grasp(); const Vec f=at_+(grip_-at_)*k; return slid_<1 ? f+(shift_-f)*(1-course::smooth(0,1,slid_)) : f; }
    double distance() const { return std::exp(far_.x); }
    /// Height of the eye over the level of the animal, radians; the way from it to the eye, level.
    double pitch() const { return high_.x; }
    Vec back() const { return back_; }
    Vec middle() const { return at_; }
    double speed() const { return length(speed_); }
    Vec eye() const { return eye_; }
    Axes axes() const { return look_; }

    void start(int body, std::uint32_t id, const Target& t, Vec eye, const Axes& look, double half, bool flies) {
        *this={}; on_=true; body_=body; id_=id; flies_=flies; radius_=t.radius; at_=t.middle; half_=std::max(half,.05); near_=t.near; const double seen=t.sight>0 ? std::max(t.near,radius_*.2)+t.sight*.45 : 1e300;
        const Vec up=course::unit(at_), way=eye-at_; const double far=std::max(length(way),radius_*.5), rise=std::asin(course::clamp(dot(way,up)/far,-1,1));
        // Right over it the top of the picture says where ahead is.
        Vec flat=way-up*dot(way,up); if (length(flat)<far*.02) flat=(look.y-up*dot(look.y,up))*-1; if (length(flat)<1e-6) flat=cross(up,look.x); back_=course::unit(flat);
        far_.x=std::log(far); high_.x=rise;
        // Whoever is near enough already stays there; from afar the camera comes until the animal fills a third of the picture, and low enough to see it from the side.
        const double good=std::log(std::min(std::max(radius_/half_*2.6,1.2),std::max(seen,nearest()))); farGoal_=course::clamp(far_.x,std::log(nearest()),good+.5); if (far_.x>good+.5) farGoal_=good;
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
            radius_+=(now->radius-radius_)*(1-std::exp(-dt*4)); const Vec off=now->middle-at_;      // at_ was where it should be in the picture this place comes from
            if (length(off)>std::max(60.,radius_*20)) { at_=now->middle; speed_={}; }       // another place altogether
            else { const double a=1-std::exp(-dt*7), b=a*a/(2-a); at_=at_+off*a; speed_=speed_+off*(b/step_); at_=at_+speed_*dt; }
            gone_=0; fur_=now->fur; least_=std::clamp(radius_*.02,.005,.04)+fur_; const double k=grasp();
            if (std::isfinite(now->heading)) { if (std::isfinite(heading_)) { const double by=std::remainder(now->heading-heading_,2*kPi); if (std::fabs(by)<.5) back_=course::rotate(back_,course::unit(at_),-by*k); } heading_=now->heading; }
            if (now->held) {
                if (fresh_ || length(now->grip-grip_)>radius_*4) { grips_=speed_; grip_=now->grip+grips_*dt; fresh_=false; }
                else { const double a=1-std::exp(-dt*16), b=a*a/(2-a); const Vec o=now->grip-grip_; grips_=grips_+o*(b/step_); grip_=grip_+o*a+grips_*dt; }
            }
        } else { gone_+=dt; at_=at_+speed_*dt; speed_=speed_*std::exp(-dt*5); grip_=grip_+speed_*dt; grips_=speed_; }
        if (slid_<1) { shift_=shift_+speed_*dt; slid_=std::min(1.,slid_+dt/.7); }
        step_=dt; const Vec up=course::unit(at_); back_=course::unit(back_-up*dot(back_,up));      // carried along over the round ground
        const double go=turn_*(1-std::exp(-dt*12)); turn_-=go; back_=course::rotate(back_,up,go);
        // What hid the animal is behind it, or the ground has come in finer: the camera sinks back to where it was. Hidden again on the way down, it waits longer before the next try.
        if (touched_) rest_=highGoal_;
        else if (hidden) { if (clear_>0 && highGoal_>rest_) wait_=std::min(wait_*2,40.); clear_=0; highGoal_=std::min(highGoal_+dt*.45,std::max(1.,rest_)); }
        else if ((clear_+=dt)>wait_ && highGoal_>rest_) highGoal_=std::max(highGoal_-dt*.15,rest_);
        if (clear_>60) wait_=2;
        if (touched_) highGoal_=std::max(highGoal_,lowest());
        far_.to(farGoal_,pace_,dt); high_.to(highGoal_,pace_,dt);
        place();
        // Never into the ground nor under it. The eye sees a crest half a second ahead, rises in time and sinks slowly.
        const double r=length(eye_); const Vec pace=run_ ? (eye_-bare_)*(1/dt) : Vec{}; bare_=eye_; run_=true; double need=0, now_=0;
        for (const double ahead:{0.,.2,.45,.7}) { const Vec p=eye_+pace*ahead; double ground=0; if (!height(course::unit(p),ground)) continue; const double up_=std::max(0.,ground+clear()-length(p)); need=std::max(need,up_*(1-ahead*.5)); if (ahead==0) now_=up_; }
        lift_=std::max(lift_+(need-lift_)*(1-std::exp(-dt*(lift_<need ? 5 : 1.6))),now_-clear()*.6);
        if (lift_>1e-4) { eye_=eye_*((r+lift_)/r); face(); }
        // Nor into the animal: what comes too near pushes the eye off along the way out of the skin, and lets it back slowly.
        skin_=now && now->skin.any; push_=push_*std::exp(-dt*2); if (length(push_)<1e-5) push_={};
        if (skin_) { eye_=eye_+push_; const Vec at=now->skin.at+(held_ ? grips_ : speed_)*dt, out=now->skin.out; gap_=dot(eye_-at,out); if (gap_<least_) { const Vec by=out*(least_-gap_); push_=push_+by; eye_=eye_+by; gap_=least_; } gap_-=fur_; face(); }
        if (ease_<1) { ease_=std::min(1.,ease_+dt/easeTime_); const Axes gap=course::axes(course::slerp(was_,{},course::smooth(0,1,ease_))), a=look_; const auto out=[&](Vec v) { return a.x*v.x+a.y*v.y+a.z*v.z; }; look_={out(gap.x),out(gap.y),out(gap.z)}; }
    }
private:
    using Quat=course::Quat;
    /// Comes to its goal without a jerk and without going past it.
    struct Soft { double x=0, v=0; void to(double goal, double pace, double dt) { const double w=pace*2, e=std::exp(-w*dt), d=x-goal, k=v+w*d; x=goal+(d+k*dt)*e; v=(v-w*k*dt)*e; } };
    double nearest() const { return held_ ? least_ : near_>0 ? near_ : std::max(radius_*1.45,.25); }
    double farthest() const { return std::max(radius_*kFar,kLeast); }
    double clear() const { const double c=std::min(kClear,radius_*.5); return c+(std::min(c,.02)-c)*grasp(); }
    double lowest() const { return flies_ ? -1.3 : -.35-1.05*grasp(); }
    void hands() { touched_=true; pace_=6; }
    Vec mine(Vec v) const { return {dot(look_.x,v),dot(look_.y,v),dot(look_.z,v)}; }
    void place() { const Vec up=course::unit(at_); const double d=distance(); eye_=focus()+(back_*std::cos(high_.x)+up*std::sin(high_.x))*d; face(); }
    void face() { const Vec up=course::unit(at_), z=course::unit(eye_-focus()), x=course::unit(cross(up,back_)); look_={x,cross(z,x),z}; }

    bool on_=false, flies_=false, touched_=false; int body_=-1; std::uint32_t id_=0; double radius_=1, near_=0, half_=.3, gone_=0, lift_=0;
    bool run_=false; Vec at_, speed_, back_{1,0,0}, eye_, bare_; Axes look_; Soft far_, high_; double farGoal_=0, highGoal_=0, turn_=0, pace_=2, rest_=0, clear_=0, wait_=2;
    Quat was_; double ease_=1, easeTime_=1;
    bool held_=false, fresh_=false, skin_=false; Vec grip_, grips_, shift_, push_; double slid_=1, least_=.005, fur_=0, gap_=0, heading_=NAN, step_=1/60.;
};

} // namespace genesis::world
