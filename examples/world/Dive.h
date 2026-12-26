#pragma once
// The camera that goes where it looks: over land and sea, under water, through the surface both ways. Only numbers, no renderer.
//
//   Dive dive;  dive.start(body, direction, height, heading, look, sea, bed);     // from any camera: nothing turns, nothing moves
//   dive.stroke(ahead,aside,up,fast);                                      // -1..1, holds until the next call
//   dive.look(dx,dy);  dive.wheel(-.16);                                   // a step along the gaze, through the surface too
//   dive.lift(3); dive.lift(-40);   if (dive.arrived()) ...                 // by itself to a height: to the surface, down to a depth
//   dive.sink(.5);                                                         // 0 the surface, 1 the bed
//   each frame:  if (dive.on()) dive.step(dt, radius, ground, solid);  dive.eye(radius), dive.axes()       in the body's axes
//
// ground(direction) is the height of the land or the bed over the radius of the body; solid(place) moves a place from the planet's
// centre out of what floats there, as ice (default: nothing floats). The way of a frame is walked in short steps, so no
// speed goes through a wall. Only a hand turns the head.
#include "../planet/Tile.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace genesis::world {

class Dive {
    using Vec=planet::Vec;
public:
    static constexpr double kShallow=-.7;                   // no way under water over a bed higher than this, m
    static constexpr double kThin=-.3;                      // the same in a sea that is knee-deep all over, thin()
    static constexpr double kClear=.4;                      // over the ground, m
    static constexpr double kLies=.15;                      // over the bed under water: one lies on it and looks along the sand
    static constexpr double kScrape=.1;                     // under water for a moment, while the eye rises to kLies softly: held to that in one frame, it was knocked by every stone
    static constexpr double kDoubt=1.5;                     // seconds for which a bed that jumps to the surface with another tile is not believed
    struct Turn { Vec right, up, back; };

    bool on() const { return on_; }
    int body() const { return body_; }
    /// Height over the radius, on a body with a sea over the still water; heading from north eastwards, look up from the level, radians.
    void start(int body, Vec direction, double height, double heading, double look, bool sea=true, double bed=0) {
        *this={}; on_=true; body_=body; to_=planet::normalize(direction); height_=height; heading_=heading; look_=std::clamp(look,-kUp,kUp); sea_=sea; bed_=bed;
    }
    bool air() const { return !sea_ || height_>=0; }
    /// A body without a sea: below the zero of its heights there is land, not water.
    bool dry() const { return !sea_; }
    /// Sunken land has no sea over it. Never while the eye is under water.
    void wet(bool sea) { if (air()) sea_=sea; }
    /// A sea that is knee-deep all over (Surge.h): one lies down in it, the eye goes as near to the bed as there is room.
    void thin(bool is) { shallow_=is ? kThin : kShallow; lies_=is ? .14 : kLies; clear_=is ? .14 : kClear; }
    void leave() { on_=false; }
    /// Heights are told from another level from now on, `by` metres lower: over a river from that of the river. Nothing moves.
    void rebase(double by) { height_+=by; bed_+=by; stay_+=by; goal_+=by; glide_.height0+=by; glide_.height1+=by; }
    /// What the camera stands on near a shore: the bed, and where that is too shallow to swim a rise to the still water, so nobody is thrown out of it.
    static double shore(double bed, double limit=kShallow) { return bed<=limit || bed>=0 ? bed : bed*(1-soft(limit,limit*(5./12),bed)); }
    /// On to another place in the same water: back from what one looked at, along the bed, over what stands between the two, and up to the
    /// next thing with the eyes on it. A touch of the controls ends it. `floor`: of a direction, metres over the still water that have to stay below.
    template<class Floor> void glide(double radius, Vec direction, double height, double heading, double look, const Floor& floor) {
        const Vec to=planet::normalize(direction), over=(to-to_)*radius; const double flat=planet::length(over), way=std::hypot(flat,height-height_), from=heading_;
        const auto [east,north]=axesAt(); const auto ahead=[&,e=east,n=north](double h) { return n*std::cos(h)+e*std::sin(h); };
        Glide& g=glide_; g={}; g.time=std::clamp(1.6+.46*std::sqrt(way),1.8,14.); g.radius=radius; g.start=to_; g.over=over;
        const double back=flat>25 ? std::clamp(flat*.3,8.,60.) : flat*.25; g.out=ahead(from)*-back; g.in=ahead(heading)*-back;
        g.height0=height_; g.height1=height; g.look0=look_; g.look1=look; g.heading0=from; g.heading1=from+std::remainder(heading-from,2*planet::kPi); g.far=flat>60;
        if (g.far) { const Vec t=over*(1/flat); g.course=from+std::remainder(std::atan2(planet::dot(t,east),planet::dot(t,north))-from,2*planet::kPi); g.heading1=g.course+std::remainder(heading-g.course,2*planet::kPi); }
        // Nobody turns round faster than sixty degrees a second.
        g.time=std::clamp(std::max(g.time,g.far ? 3.7*std::max(std::fabs(g.course-from),std::fabs(g.heading1-g.course)) : 1.7*std::max(std::fabs(g.heading1-from),std::fabs(look-look_))),1.8,16.);
        // How high it has to be: 48 looks down along the way, each holds for its neighbours too, then a smooth line over them.
        std::array<double,kLooks> need; for (int i=0;i<kLooks;++i) { const double k=double(i)/(kLooks-1); need[std::size_t(i)]=i==0 || i==kLooks-1 ? -1e9 : floor(planet::normalize(g.at(k)))+(g.far ? 6. : 2.); }
        std::array<double,kLooks> rise; for (int i=0;i<kLooks;++i) {
            const double k=double(i)/(kLooks-1); double most=0; for (int j=std::max(0,i-4);j<=std::min(kLooks-1,i+4);++j) most=std::max(most,need[std::size_t(j)]-g.line(k)); rise[std::size_t(i)]=std::min(most,std::max(0.,-1.-g.line(k))); }
        for (int i=0;i<kLooks;++i) { double sum=0, weight=0; for (int j=-4;j<=4;++j) if (i+j>=0 && i+j<kLooks) { const double w=5-std::abs(j); sum+=rise[std::size_t(i+j)]*w; weight+=w; } const double k=double(i)/(kLooks-1); g.rise[std::size_t(i)]=i<2 || i>kLooks-3 ? 0 : sum/weight*soft(0,.16,k)*soft(1,.84,k); }
        lead(height); lifting_=level_=false; reach_=0; way_={}; ahead_=aside_=up_=0;
    }
    bool gliding() const { return glide_.time>0; }
    /// Until a hand moves it, it stays at this height, whatever the bed below does while finer ground comes.
    void lead(double height) { owed_=0; led_=true; stay_=height; }
    /// After lead(), at a named depth whose bed is not here yet: for some seconds no first guess of the bed lifts the eye, as it did by a hundred
    /// metres over deep holes. settled(): the measured bed is here, from now on it counts.
    void await() { waits_=kWaits; }
    void settled() { if (waits_>0) known_=false; waits_=0; }
    bool awaiting() const { return waits_>0 && !air(); }
    /// Where it is now is where glide() took it; false once a hand has moved it.
    bool led() const { return led_; }
    /// Logarithm of a distance as the wheel over the ground gives it, positive outwards.
    /// `by`: along which look, right, up and ahead of the eyes; what is under the pointer stays there.
    void wheel(double f, Vec by={0,0,1}) {
        free(); lifting_=false; by_=by; lean_=0; const double room=std::max(.5,this->room()), up=std::sin(look_)*by.z+std::cos(look_)*by.y;
        if (!open()) { reach_-=f*(air() ? std::max(5.,3*std::min(room/std::max(-up,.1),room*4)) : 5+.6*room); return; }
        // Through the surface. Close to it inwards is also down and outwards also up, or a level look would never get to the other side;
        // the eyes stay as they are. Whoever looks up at the sky or at the surface goes where he looks.
        if (f<0) lean_=std::min(0.,-.3-up)*soft(.35,.1,up)*soft(-3,-.5,height_)*soft(60,30,height_); else lean_=-std::max(0.,.5+up);
        reach_-=f*(air() ? std::max(5.,room/std::max(f<0 ? -(up+lean_) : .5,.25)) : 5+.6*room);
        reach_=std::clamp(reach_,-hurry(),hurry());
    }
    void look(double dx, double dy) { free(); heading_-=dx*.0032; look_=std::clamp(look_+dy*.0032,-kUp,kUp); level_=false; }
    void stroke(double ahead, double aside, double up, bool fast) {
        const double l=std::max(1.,std::sqrt(ahead*ahead+aside*aside+up*up)); ahead_=ahead/l; aside_=aside/l; up_=up/l; fast_=fast;
        if (ahead!=0 || aside!=0 || up!=0) { free(); lifting_=level_=false; reach_=0; }
    }
    /// A place that somebody else knows better: a camera led along a way, or feet on a floor. The wish of the hand stays.
    void place(Vec direction, double height) { keep(planet::normalize(direction)); height_=height; known_=false; }
    void face(Vec to) { const auto [east,north]=axesAt(); heading_=std::atan2(planet::dot(to,east),planet::dot(to,north)); look_=std::clamp(std::asin(std::clamp(planet::dot(to,to_),-1.,1.)),-kUp,kUp); }
    /// Metres to the nearest thing, also one that is no ground: the keys and the wheel go slower there.
    void beside(double room) { side_=room; }
    double rises() const { return up_; }
    bool pushed() const { return ahead_!=0 || aside_!=0 || up_!=0; }
    /// To a height by itself, straight up or down, gently at both ends; `level`: the eyes come to the horizon on the way. A hand on the keys or the wheel ends it.
    void lift(double height, bool level) { free(); lifting_=true; arrived_=false; goal_=height; ramp_=0; reach_=0; level_=level; }
    bool lifting() const { return lifting_; }
    /// Once, when lift() has come to its end.
    bool arrived() { const bool a=arrived_; arrived_=false; return a; }
    /// The page's own slider of depth: a share of the way to the bed, finer near the surface.
    void sink(double to) {
        const double now=std::asinh(-height_/5), want=std::clamp(to,0.,1.)*std::asinh(std::max(-bed_-lies_,.5)/5);
        free(); lifting_=false; reach_=0; height_=-std::sinh(now+std::clamp(want-now,-.25,.25)*.5)*5;
    }
    double level() const { return std::clamp(std::asinh(-height_/5)/std::asinh(std::max(-bed_-lies_,.5)/5),0.,1.); }
    /// The ground has jumped up to the swimmer with a tile that may be a draft: for a moment the bed counts as it was.
    bool doubting() const { return doubt_; }
    /// The water carries it: metres a second in the body's axes, until the next call. The hand goes on top of that; the head stays as it is.
    void carry(Vec v) { carry_=v; }
    template<class Ground> void step(double dt, double radius, const Ground& ground) { step(dt,radius,ground,[](Vec p) { return p; }); }
    template<class Ground, class Solid> void step(double dt, double radius, const Ground& given, const Solid& solid) {
        if (waits_>0) { waits_-=dt; if (waits_<=0 || air()) settled(); }
        doubts(dt,given);
        const auto ground=[&](Vec d) { const double g=given(d); return awaiting() ? std::min(g,stay_-kUnder) : doubt_ ? std::min(g,held_) : g; };
        const auto clear=[&] { const Vec p=eye(radius), q=solid(p), d=q-p; if (planet::dot(d,d)>1e-12) { const double r=planet::length(q); keep(q*(1/r)); height_=r-radius; known_=false; } };
        if (gliding()) {
            Glide& g=glide_; g.gone=std::min(1.,g.gone+dt/g.time); const double u=g.gone, k=u*u*u*(10+u*(6*u-15));
            to_=planet::normalize(g.at(k)); bed_=ground(to_); known_=false;
            if (g.far) { heading_=g.heading0+(g.course-g.heading0)*soft(.05,.42,u)+(g.heading1-g.course)*soft(.60,.96,u); look_=g.look0+(-.2-g.look0)*soft(.05,.4,u)+(g.look1+.2)*soft(.62,.98,u); }
            else { heading_=g.heading0+(g.heading1-g.heading0)*k; look_=g.look0+(g.look1-g.look0)*k; }
            height_=std::max(g.line(k)+g.up(k),bed_+gap(bed_)); clear();
            if (u>=1) g.time=0;
            return;
        }
        // Finer ground has come and the bed here lies elsewhere now, in the ocean by hundreds of metres: who swam over it goes with it
        // and is not left in open water with nothing in sight.
        const double was=bed_, above=height_-was; bed_=ground(to_);
        if (led_ && !air()) { const double to=std::max(stay_,bed_+gap(bed_)); height_=height_<to || height_-to<.01 ? to : height_+(to-height_)*(1-std::exp(-dt*2)); }      // a coarse bed had lifted it: down without a jump
        else if (known_ && !air() && !lifting_ && !awaiting() && bed_!=was) {      // by a little, as with every finer tile, it goes softly: in one frame that was a knock
            const double by=(bed_-was)*std::clamp((60-above)/45,0.,1.); if (std::fabs(by)<3) owed_+=by; else height_=std::min(height_+by,std::max(-.6,height_));
        }
        if (owed_!=0) { const double part=std::fabs(owed_)<1e-3 || air() ? owed_ : owed_*(1-std::exp(-dt*4)); if (!air()) height_=std::min(height_+part,std::max(-.6,height_)); owed_-=part; if (const double low=bed_+gap(bed_)-height_; low>0) owed_=std::max(0.,owed_-low); }
        known_=true; const bool wet=!air();
        // The keys. Near the ground, the bed and the surface it is a walker's speed, far from them it grows with the room there is.
        const double room=std::max(.5,this->room()), full=wet ? fast_ ? std::clamp(room*1.2,8.,120.) : std::clamp(room*.35,2.4,40.) : std::clamp(room*(fast_ ? 2.4 : .8),fast_ ? 9. : 3.,2e4);
        const double k=1-std::exp(-dt*5);
        way_=way_+(Vec{ahead_*full,aside_*full,up_*full}-way_)*k; if (!pushed() && planet::length(way_)<1e-3) way_={};
        // The wheel: what is left of its step.
        double part=reach_*std::min(1.,dt*7); if (open()) part=std::clamp(part,-hurry()*dt,hurry()*dt); reach_-=part; if (std::fabs(reach_)<1e-3) reach_=0;
        const double ahead=way_.x*dt+part*by_.z, aside=way_.y*dt+part*by_.x, up=way_.z*dt+part*(by_.y*std::cos(look_)+lean_), level=part*-by_.y*std::sin(look_), metres=std::sqrt(ahead*ahead+aside*aside+up*up);
        if (metres>1e-6) {
            const int n=std::clamp(int(std::ceil(metres/.5)),1,48);
            // A slope is seen before it is there: the eye rises over it in the time that is left, so hills do not knock the camera about.
            const auto [east0,north0]=axesAt(); const Vec along=north0*std::cos(heading_)+east0*std::sin(heading_), side=planet::cross(along,to_);
            const double c=std::cos(look_), q=std::sin(look_); double climb=0;
            for (const double t:{.08,.16,.26,.38,.52}) {
                const double left=reach_*(1-std::exp(-7*t)), a=(way_.x*t+left*by_.z), flat=a*c-left*by_.y*q, across=way_.y*t+left*by_.x, rise=a*q+way_.z*t+left*(by_.y*c+lean_);
                const double there=ground(planet::normalize(to_+along*(flat/(radius+height_))+side*(across/(radius+height_)))); climb=std::max(climb,(there+gap(there)-height_-rise)/t);
            }
            climb_+=(climb-climb_)*(1-std::exp(-dt*14)); if (climb_>1e-3) height_+=climb_*dt;
            for (int i=0;i<n;++i) {
                height_+=(ahead*std::sin(look_)+up)/n;
                const auto [east,north]=axesAt(); const Vec a=north*std::cos(heading_)+east*std::sin(heading_), b=planet::cross(a,to_);
                const Vec next=planet::normalize(to_+a*((ahead*std::cos(look_)+level)/n/(radius+height_))+b*(aside/n/(radius+height_)));
                keep(next); const double floor=ground(to_); height_=std::max(height_,floor+(wet && floor<shallow_ ? kScrape : gap(floor))); clear();
            }
            bed_=ground(to_);
        } else climb_=0;
        if (const double fast=planet::length(carry_); fast>1e-4 && dt>0) {
            const int n=std::clamp(int(std::ceil(fast*dt/.5)),1,24); const Vec part=carry_*(dt/n);
            for (int i=0;i<n;++i) {
                const double rise=planet::dot(part,to_), from=ground(to_), least=from+gap(from), was=height_; keep(planet::normalize(to_+(part-to_*rise)*(1/(radius+height_))));
                const double floor=ground(to_); height_=std::max(was+rise,std::max(std::min(was,least),floor+gap(floor))); if (led_) stay_+=height_-was; clear();
            }
            bed_=ground(to_);
        }
        if (lifting_) {
            ramp_=std::min(1.,ramp_+dt/.8); const double to=std::max(goal_,bed_+gap(bed_)), left=to-height_, most=(std::fabs(left)*2.2+.7)*ramp_*dt;
            height_+=std::clamp(left,-most,most); if (std::fabs(to-height_)<1e-3) { lifting_=false; arrived_=true; }
        }
        if (level_) { const double to=std::clamp(look_,-.2,.1); look_+=(to-look_)*(1-std::exp(-dt*1.8)); if (std::fabs(look_-to)<.002) level_=false; }
        if (wet && !air() && bed_<shallow_) { height_=std::max(height_,bed_+kScrape); if (const double low=bed_+lies_-height_; low>0) height_+=low*(1-std::exp(-dt*5)); } else height_=std::max(height_,bed_+gap(bed_));
        clear();
    }
    /// Metres a second.
    double speed() const { return planet::length(way_); }
    bool sinking() const { return led_ && !air() && height_>std::max(stay_,bed_+gap(bed_))+.01; }
    bool swimming() const { return owed_!=0 || doubt_ || gliding() || sinking() || lifting_ || level_ || reach_!=0 || speed()>1e-3 || planet::length(carry_)>1e-3; }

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
    static constexpr double kUp=1.5707, kWaits=20, kLift=1.8, kUnder=1.5;     // seconds; m/s; m under a named depth, where the bed is taken to be until it is here
    static constexpr int kLooks=48;
    static double soft(double a, double b, double x) { const double t=std::clamp((x-a)/(b-a),0.,1.); return t*t*(3-2*t); }
    struct Glide {
        double gone=0, time=0, radius=1; Vec start{}, over{}, out{}, in{}; bool far=false;      // over: to the goal, out and in: where one backs off to and comes from, metres
        double height0=0, height1=0, heading0=0, course=0, heading1=0, look0=0, look1=0; std::array<double,kLooks> rise{};
        Vec at(double k) const { const double q=1-k; return start*radius+out*(3*q*q*k)+(over+in)*(3*q*k*k)+over*(k*k*k); }
        double line(double k) const { return height0+(height1-height0)*k; }
        double up(double k) const {      // a cubic spline over the looks: no kink the eye could feel
            const double x=std::clamp(k,0.,1.)*(kLooks-1), t=x-std::floor(x); const int i=int(x); const auto q=[&](int j) { return rise[std::size_t(std::clamp(j,0,kLooks-1))]; };
            return (q(i-1)*(1-t)*(1-t)*(1-t)+q(i)*(3*t*t*t-6*t*t+4)+q(i+1)*(1+3*t*(1+t-t*t))+q(i+2)*t*t*t)/6;
        }
    } glide_;
    void free() { glide_.time=0; led_=false; }
    /// Metres the eye keeps over ground of that height: close to a bed, and by and by more where it comes out of the water.
    double gap(double ground) const { return sea_ ? lies_+(clear_-lies_)*soft(-.5,.1,ground) : clear_; }
    /// While tiles come and go, one of them may take the sea for land for some frames: a swimmer was thrown into the air by it, metres high in one frame. Only a bed that stays there
    /// lifts him, and then not faster than kLift.
    template<class Ground> void doubts(double dt, const Ground& given) {
        if ((air() && !doubt_) || !known_ || awaiting() || gliding()) { doubt_=false; return; }
        const double now=given(to_);
        if (!doubt_) { if (now-bed_<.3 || now+gap(now)<std::max(-.6,height_)) return; doubt_=true; held_=bed_; since_=0; }
        since_+=dt; if (since_>kDoubt) held_+=kLift*dt;
        if (now<=held_+.05) doubt_=false;
    }
    bool on_=false, led_=false, sea_=true, level_=false, fast_=false, lifting_=false, arrived_=false, known_=false;
    int body_=-1;
    Vec to_{0,0,1}, by_{0,0,1}, way_{0,0,0}, carry_{0,0,0}; double climb_=0, lean_=0, waits_=0;   // way_: ahead, aside, up, metres a second; lean_: how much more up a metre of the wheel goes than its look
    bool doubt_=false; double held_=0, since_=0;      // held_: the bed as it counts meanwhile
    double shallow_=kShallow, clear_=kClear, lies_=kLies, side_=1e30, height_=0, owed_=0, heading_=0, look_=0, goal_=0, stay_=0, ramp_=0, reach_=0, bed_=0, ahead_=0, aside_=0, up_=0;
    /// Water to swim in is under the camera, or it is in it.
    bool open() const { return sea_ && (height_<0 || bed_<shallow_); }
    /// The most a stroke of the wheel is good for, metres a second and metres: a flick of a trackpad is no fall through the surface.
    double hurry() const { return 9+4*std::max(0.,room()); }
    double room() const { const double over=height_-bed_; return !sea_ ? std::min(over,side_) : height_>=0 ? std::min(height_,over) : std::min(-height_,over); }
    struct Flat { Vec east, north; };
    Flat axesAt() const { const Vec e=std::fabs(to_.y)>.999999 ? Vec{0,0,1} : planet::normalize(planet::cross(Vec{0,1,0},to_)); return {e,planet::cross(to_,e)}; }
    /// To the next place with the same view: near a pole the north itself turns, the eyes must not.
    void keep(Vec next) {
        const auto [east,north]=axesAt(); Vec a=north*std::cos(heading_)+east*std::sin(heading_); to_=next; a=planet::normalize(a-to_*planet::dot(a,to_));
        const auto [e,n]=axesAt(); heading_+=std::remainder(std::atan2(planet::dot(a,e),planet::dot(a,n))-heading_,2*planet::kPi);
    }
};

} // namespace genesis::world
