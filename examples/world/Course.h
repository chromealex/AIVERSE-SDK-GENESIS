#pragma once
// The camera of the common scene: over the ground of a body, up to its overview without a jump, and from any body or craft
// to any other, by way of the Galaxy when it belongs to another star. No renderer and no page here, only numbers.
//
//   Course course;  course.start(worlds, body);
//   course.wheel(.3); course.pan(dx,dy,height); course.turn(dx,dy); course.cruise(ahead,aside); course.rise(); course.fly(worlds, other); course.layout(.6,.5,.37);
//   each frame:  course.step(worlds, dt);  const View& v=course.view();
//   course.take(worlds, body, eye, axes);     // on from another camera (Dive.h, Foot.h) without a jump
//   v.eyeFrom(worlds, i), v.turnFor(worlds, i, turn)   ->   Frame::eye and Frame::turn of body i
//
// Metres and doubles, axes of space as in Space.h (ICRF). The eye is kept as a step from the nearest body, never from the Sun.
// The same way as examples/site/course.js, but in true sizes: two planets in one picture are two dots, labels show them.
#include "Space.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <utility>

namespace genesis::world {

/// What the camera must know of a body. A craft is a body too: `radius` is half its size, `host` the planet it flies around.
struct Anchor {
    Axes axes;                  // its own +X, +Y (north), +Z in space
    double radius=1;
    bool landed=false;          // a craft that stands on the ground
    double fit=1;               // how much wider than the body its overview is: 2.3 with the rings of Saturn
    double closest=.012;        // from the ground, m
    Vec star;                   // from the body to the star that lights it; zero for a star
    int host=-1;                // planet of a moon or a craft, not the star
    bool craft=false;
    Vec side;                   // where to meet it from, its own axes; zero: over the lit side
    double rings[2]{0,0};       // m: a flat ring in the plane of the equator, the pointer may take hold of it too
    double gas=0;               // m: a black hole, how far from it there is something to see
    double span=0;              // m: a star, how far around it its planets and belts are; from afar the pointer takes hold of their plane
    double reach=0;             // m: of stars that go round one another, how far the wheel leads out until the widest of their orbits is in the picture
    int system=-1;              // the body in the middle of everything that goes round together: inside it no flight leads by way of the Galaxy
    bool bare=false;            // a star with nothing but its planets around it: no belts to come to, the wheel always leads to the star
    double level=0;             // m: from six times this distance to it the wheel lifts the eyes to the horizon; a giant has nothing to look at below
};

/// The scene answers for the date it shows.
class Worlds {
public:
    virtual ~Worlds()=default;
    virtual Anchor anchor(int) const=0;
    virtual Vec apart(int a, int b) const=0;    // b seen from a, exact near by
    virtual Vec place(int) const=0;             // from the Sun, light years as well: only the Galaxy needs it
    /// What the camera stands on, above the radius: ground, or the sea where it is higher. `step`: details smaller than this do not matter.
    virtual double ground(int, Vec, double) const { return 0; }
    /// Open water is there: no slope can come up under the eye.
    virtual bool water(int, Vec) const { return false; }
    /// The surface that is seen, above the radius: what the pointer takes hold of. Not where the camera's foot is.
    virtual double skin(int body, Vec dir, double step) const { return ground(body,dir,step); }
    /// The same under a point, its own axes: on a body that hangs over itself one direction has more than one ground.
    virtual double beneath(int body, Vec at, double step) const { return ground(body,at*(1/length(at)),step); }
    /// How far a look goes to the ground of such a body; below zero: past it. NaN: the ground is a height over every direction, to be searched by skin().
    virtual double see(int, Vec, Vec) const { return NAN; }
    /// How far away a craft is touched by a look from `eye` along `dir`, its own axes; below zero: missed, NaN: not known.
    virtual double touch(int, Vec, Vec) const { return NAN; }
    /// Metres along `dir` to the first stone that lies on the ground, both in the axes of the body; below zero: none within `far`.
    virtual double stone(int, Vec, Vec, double /*far*/) const { return -1; }
    /// A body with walls: what stands there is met from the side as well. Metres of room round a point, its own axes; below zero: no such body.
    virtual double room(int, Vec) const { return -1; }
    /// The way out from the nearest wall.
    virtual Vec away(int, Vec at) const { return at*(1/length(at)); }
    /// The way from one point to another round what stands there; where it ends.
    virtual Vec pass(int, Vec, Vec to) const { return to; }
    /// Where Anchor::level is not zero, the camera's foot sinks as it comes closer. The eye's height over the air's own level at this
    /// distance and tilt, and the distance that brings it to a height.
    virtual double height(int, double distance, double tilt) const { return distance*std::cos(tilt); }
    virtual double reach(int, double height, double tilt) const { return height/std::max(std::cos(tilt),.02); }
};

namespace course {
inline constexpr double kRho=2.05, kLy=9.4607e15, kKpc=3.0857e19, kHub=8.15, kTop=4.2e21;     // kTop: from here the whole Galaxy is in the picture

inline double clamp(double x, double a, double b) { return std::max(a,std::min(b,x)); }
inline double mix(double a, double b, double t) { return a+(b-a)*t; }
inline double smooth(double a, double b, double x) { const double t=clamp((x-a)/(b-a),0,1); return t*t*(3-2*t); }
inline double wrap(double a) { return std::atan2(std::sin(a),std::cos(a)); }
inline Vec unit(Vec a) { const double l=length(a); return l>0 ? a*(1/l) : a; }
inline Vec mix(Vec a, Vec b, double t) { return a+(b-a)*t; }
inline Vec rotate(Vec v, Vec k, double a) { const double c=std::cos(a); return v*c+cross(k,v)*std::sin(a)+k*(dot(k,v)*(1-c)); }

struct Quat {
    double x=0, y=0, z=0, w=1;
    double dot(const Quat& b) const { return x*b.x+y*b.y+z*b.z+w*b.w; }
};
inline Quat quat(const Axes& a) {
    const double t=a.x.x+a.y.y+a.z.z; Quat q; double s;
    if(t>0) { s=2*std::sqrt(t+1); q={(a.y.z-a.z.y)/s,(a.z.x-a.x.z)/s,(a.x.y-a.y.x)/s,s/4}; }
    else if(a.x.x>a.y.y && a.x.x>a.z.z) { s=2*std::sqrt(1+a.x.x-a.y.y-a.z.z); q={s/4,(a.y.x+a.x.y)/s,(a.z.x+a.x.z)/s,(a.y.z-a.z.y)/s}; }
    else if(a.y.y>a.z.z) { s=2*std::sqrt(1+a.y.y-a.x.x-a.z.z); q={(a.y.x+a.x.y)/s,s/4,(a.z.y+a.y.z)/s,(a.z.x-a.x.z)/s}; }
    else { s=2*std::sqrt(1+a.z.z-a.x.x-a.y.y); q={(a.z.x+a.x.z)/s,(a.z.y+a.y.z)/s,s/4,(a.x.y-a.y.x)/s}; }
    return q;
}
inline Axes axes(const Quat& q) {
    const auto [x,y,z,w]=q;
    return {{1-2*(y*y+z*z),2*(x*y+z*w),2*(x*z-y*w)},{2*(x*y-z*w),1-2*(x*x+z*z),2*(y*z+x*w)},{2*(x*z+y*w),2*(y*z-x*w),1-2*(x*x+y*y)}};
}
inline Quat slerp(const Quat& a, Quat b, double t) {
    double d=a.dot(b), p=1-t, q=t;
    if(d<0) { b={-b.x,-b.y,-b.z,-b.w}; d=-d; }
    if(d<.9995) { const double o=std::acos(d), s=std::sin(o); p=std::sin(p*o)/s; q=std::sin(q*o)/s; }
    Quat r{a.x*p+b.x*q,a.y*p+b.y*q,a.z*p+b.z*q,a.w*p+b.w*q};
    const double l=std::sqrt(r.dot(r));
    return {r.x/l,r.y/l,r.z/l,r.w/l};
}
inline Quat looking(Vec back, Vec up) {
    const Vec z=unit(back); Vec x=cross(up,z);
    if(dot(x,x)<1e-12) x=cross({1,0,0},z);
    x=unit(x);
    return quat({x,cross(z,x),z});
}

/// Right ascension and declination, degrees.
inline Vec sky(double ra, double dec) { ra*=kPi/180; dec*=kPi/180; return {std::cos(dec)*std::cos(ra),std::cos(dec)*std::sin(ra),std::sin(dec)}; }
inline const Vec kNorth=sky(286.13,63.87);              // of the Sun: up on every way
inline const Vec kGalaxyPole=sky(192.8595,27.1284), kGalaxyCentre=sky(266.405,-28.9362);

/// Out until both ends are in the picture, across, and in, at an even pace for the eye (van Wijk, Nuij 2003); far away
/// straight out of the Galaxy and straight in. `done` counts from the start and `rest` from the end, each exact at its own end.
struct Path {
    struct At { double done, rest, distance; };
    double w0=1, w1=1, across=0, length=0, top=0;
    bool galaxy=false, straight=false;

    Path()=default;
    Path(double from, double to, double u, bool abroad) : w0(from), w1(to), across(u), galaxy(abroad) {
        if(galaxy) {
            // Another galaxy: a near one shares the picture with ours; to a far one the way goes among the others, or they would all be dots.
            const double t=std::max({kTop,w0*3,w1*3,u*mix(1.1,.35,smooth(std::log(1.5e3*kKpc),std::log(1.2e4*kKpc),std::log(std::max(u,1.))))});
            a=std::log(t/w0); b=std::log(t/w1); length=(a+b)/kRho; top=a/kRho;
        } else if(u<1e-6*std::max(w0,w1)) { straight=true; length=std::fabs(std::log(w1/w0))/kRho; top=w1>w0 ? length : 0; }
        else { r0=lean(w0,w1); r1=lean(w1,w0); length=-(r0+r1)/kRho; top=-r0/kRho; }
    }
    At at(double s) const {
        if(galaxy) {
            const double x=kRho*s, down=a+b-x+std::log(w1/w0), k=length>0 ? clamp(s/length,0,1) : 1;
            const double y=std::min(x,down)-std::log1p(std::exp(-std::fabs(x-down)))+std::log1p(std::exp(-2*a))*(1-k)+std::log1p(std::exp(-2*b))*k;
            const double over=smooth(-1.6,1.6,x-a);
            return {across*over,across*(1-over),w0*std::exp(y)};
        }
        if(straight) return {across*(length>0 ? s/length : 1),across*(length>0 ? 1-s/length : 0),w0*std::exp((w1>w0 ? 1 : -1)*kRho*s)};
        const bool first=s<length/2;
        const double d=way(w0,r0,s), e=way(w1,r1,length-s);
        return {first ? d : across-e,first ? across-d : e,first ? w0*std::cosh(r0)/std::cosh(kRho*s+r0) : w1*std::cosh(r1)/std::cosh(kRho*(length-s)+r1)};
    }
private:
    double a=0, b=0, r0=0, r1=0;
    double lean(double w, double other) const { const double r2=kRho*kRho; return std::asinh(-(other*other-w*w+r2*r2*across*across)/(2*w*r2*across)); }
    static double way(double w, double r, double s) {       // w/rho^2 (cosh r tanh(rho s+r) - sinh r), without the difference of two large numbers
        return w/(kRho*kRho)*std::sinh(kRho*s)/std::cosh(kRho*s+r);
    }
};
} // namespace course

/// What one frame is drawn from.
struct View {
    int body=0;                 // the eye counts from the centre of this one
    Vec eye;
    Axes axes;          // right, up, back, in space
    double lens[2]{0,0};         // where the point it looks at stands in the picture, -1..1, up positive: Camera::lensShift, not a turn
    double altitude=0;          // above what the camera stands on, m
    double focus=0;             // to the point it looks at, m
    double galaxy=0;            // 0..1: how much of the picture is the Galaxy seen from outside
    double between=0;           // 0..1: on the way, far from both ends: labels and lines of orbits belong here

    /// The eye from the centre of any body, in space.
    Vec from(const Worlds& w, int i) const { return i==body ? eye : eye-w.apart(body,i); }
    Vec eyeFrom(const Worlds& w, int i) const { return w.anchor(i).axes.in(from(w,i)); }
    void turnFor(const Worlds& w, int i, Vec turn[3]) const { const Axes a=w.anchor(i).axes; turn[0]=a.in(axes.x); turn[1]=a.in(axes.y); turn[2]=a.in(axes.z); }
};

/// Where the camera stands over a body; radians, metres.
struct Spot {
    Vec direction{0,0,1};       // the ground it looks at, in the body's axes
    double distance=0;          // from that ground; 0: the overview
    double heading=0, tilt=0;   // from north, eastwards; from straight down
    bool whole=false;           // the overview from this side: as far as the free part of the picture asks, also when that part changes on the way
};
/// The spot from which the eye stands just there and looks just so, whatever the shape of the ground: the foot lies where the gaze meets it.
/// over(foot, distance): metres of a point over the ground as it is for a camera so far away. Not longer than `most`.
template<class Over> Spot spotOf(Vec eye, Vec look, double least, double most, const Over& over) {
    look=normalize(look);
    double a=std::log(least), b=std::log(most); for (int i=0;i<60;++i) { const double m=(a+b)/2, d=std::exp(m); (over(eye+look*d,d)>0 ? a : b)=m; }
    const double far=std::exp((a+b)/2); const Vec foot=normalize(eye+look*far), east=normalize(cross(Vec{0,1,0},foot)), north=cross(foot,east);
    return {foot,far,std::atan2(dot(look,east),dot(look,north)),std::acos(std::max(-1.,std::min(1.,-dot(look,foot))))};
}

/// How long a place that is on its way will still take, told by how it has come so far. share: how much of it is here, 0..1.
class Arrival {
public:
    static constexpr double kEnough=.92;    // the last tiles are small and far: for them nobody waits
    static constexpr double kStall=2.5;     // s without anything new: the net is gone, or there is nothing to come
    void begin(double now) {
        if(from_>=0 && !over_) usual_=course::clamp(std::max(usual_,at_-start_),1,6);      // the last place had not come whole when the camera did
        from_=best_=-1; over_=false; start_=moved_=at_=now;
    }
    double usual() const { return usual_; }
    /// Seconds left, 0: go on at full speed. Once nobody has to wait it stays so until the next flight.
    double left(double share, double now) {
        if(over_) return 0;
        if(from_<0) { from_=best_=share; start_=moved_=now; } at_=now;
        if(share>best_+.004) { best_=share; moved_=now; }
        if(share>=kEnough) { if(from_<.5) usual_=course::clamp(course::mix(usual_,now-start_,.4),1,6); over_=true; return 0; }
        if(now-moved_>kStall) { over_=true; return 0; }
        // At first by the last flights, then by the pace of this one.
        const double t=now-start_, gone=best_-from_, need=kEnough-share, guess=std::max(usual_*need/kEnough,.3); if(gone<=0) return guess;
        return course::mix(guess,std::max(t*need/gone,.1),course::smooth(.03,.4,gone)*course::smooth(.2,.8,t));
    }
private:
    double usual_=2.5, from_=-1, best_=-1, start_=0, moved_=0, at_=0; bool over_=false;
};

class Course {
public:
    static constexpr double kReach=1.2e13;  // the wheel goes on past the overview, until the whole Solar System is in the picture
    static constexpr double kCloud=2.6e16;  // and from the Sun itself until its cloud of comets is
    static constexpr double kLinger=5;      // seconds a glide may take for the sake of a place that is still loading; after that it goes on at its own speed
    static constexpr double kLens=.3202;    // tangent of half the height of the picture (fov .62)

    // ---- what the page and the hand ask for
    /// Stand over a body at once, for the first frame and for links.
    /// exact: the spot is one of a way that somebody else leads, frame by frame: it is taken as it is told. Otherwise a place about as far off as the whole body is seen from becomes just that view, looked at straight down.
    void start(const Worlds& w, int body, std::optional<Spot> at={}, bool exact=false) { among_=-1;
        on_=body; trip_={}; led_={}; glide_={}; stop(); free_=near_=by_=false; aside_={}; gaze_=0; gap_=margin_=1; keep_=1e30; shift_=-1; ground_=sink_=0; fresh_=true;
        const Anchor b=w.anchor(body); far_=overview(b);
        if(at && at->distance>0) { spot_=*at; spot_.distance=std::max(at->distance,b.closest); overview_=at->whole || (!exact && atOverview()); if(overview_) spot_.distance=far_; spot_.whole=false; placed_=true; }
        else { spot_=meeting(w,body,b); overview_=true; }
        if(overview_) { spot_.tilt=0; spot_.heading=0; }
    }
    /// The camera of a film between two bodies: where it is when the share `k` of the way from one spot to the other is behind. The same k gives the same picture, so the film can be wound, and both spots may move
    /// meanwhile: at the ends it is just the camera that stands there. Straight across, never by way of the whole Galaxy, unless one of the spots is that far out itself.
    void between(const Worlds& w, int from, const Spot& a, int to, const Spot& b, double k) {
        k=course::clamp(k,0,1); start(w,k<.5 ? from : to,k<.5 ? a : b,true); if(k<=0 || k>=1 || from==to) return;
        led_={true,from,to,a,b,k}; trip_.on=true; trip_.from=from; trip_.to=to; trip_.path.length=1; trip_.s=k; lead(w);
    }
    /// Another camera hands over: the eye from the centre of the body and its axes, both in the axes of the body. The picture goes on from there;
    /// eyes that looked over the horizon come down to the ground in their own time.
    void take(const Worlds& w, int body, Vec eye, const Axes& look) {
        if(among_!=body || length(eye-stood_)>1) among_=-1;
        using namespace course;
        const double shift=shift_; on_=body; trip_={}; led_={}; glide_={}; stop(); free_=near_=false; aside_={}; gaze_=sink_=0; fresh_=false; overview_=false; margin_=0;
        const Anchor b=w.anchor(body); radius_=b.radius; far_=overview(b); level_=b.level; hand_=false; shift_=shift;
        const double r=length(eye); const Vec up=eye*(1/r), to=look.z*-1; Vec flat=to-up*dot(to,up);
        // Straight down a hair of a lean to the side is no heading: there the upper side of the picture says where ahead is, or the picture would turn at every new hold.
        flat=flat+(look.y-up*dot(look.y,up))*.05; if(length(flat)<1e-6) flat=look.y-up*dot(look.y,up);
        flat=unit(flat); const double down=std::max(std::atan2(dot(to,flat),-dot(to,up)),0.); double g=w.beneath(body,eye,.01), a=down, t=1; Vec n=up;
        g=std::min(g,r-b.radius-.005);
        for(int k=0;k<24;++k) {         // where the gaze meets the ground, which is not level
            const double R=b.radius+g; a=std::min(down,std::asin(std::min(1.,std::sin(kLow)*R/r))); const double c=std::cos(a), s=std::sin(a);
            t=(r*r-R*R)/(r*c+std::sqrt(std::max(0.,R*R-r*r*s*s))); n=unit(eye+(flat*s-up*c)*t);
            const double next=std::min(w.ground(body,n,clamp(t*.002,.01,3000)),r-b.radius-.005); if(std::fabs(next-g)<1e-4) break; g+=(next-g)*(k<8 ? 1 : .5);
        }
        // Over hills that search may end behind a ridge or beside the ground; the first ground that is seen is the right one.
        if(b.level<=0 && !b.craft && r-b.radius<b.radius*kNear) {
            // A look over the horizon comes down to the first ground there is: a foot beside the ground would carry the eye metres away a moment after the wheel stops.
            for(double low=std::min(down,kLow);low>.05;low=low>1.3 ? low-.03 : low*.85) { const Vec d=down<kLow && low==down ? to : flat*std::sin(low)-up*std::cos(low);
                if(const double seen=meet(w,b,eye,d);seen>0) { t=seen; const Vec p=eye+d*t; const double l=length(p); n=p*(1/l); g=l-b.radius; a=low; break; } }
        }
        by_=true; ground_=g; spot_.direction=n; spot_.distance=std::max(t,b.closest); const Vec z=up*std::cos(a)-flat*std::sin(a);
        Vec f=n*dot(n,z)-z+flat*.05; if(length(f)<1e-7) f=flat; f=unit(f-n*dot(f,n)); const Vec e=east(n);
        spot_.heading=std::atan2(dot(f,e),dot(f,cross(n,e))); spot_.tilt=std::acos(clamp(dot(n,z),-1,1));
        // What is left between the two cameras goes away smoothly.
        const auto [base,own]=stand(b,spot_,ground_); const Axes was{b.axes.out(look.x),b.axes.out(look.y),b.axes.out(look.z)};
        gapTurn_=quat({own.in(was.x),own.in(was.y),own.in(was.z)}); gapWay_=b.axes.in(b.axes.out(eye)-base-own.z*spot_.distance);
        const double turn=2*std::acos(std::min(1.,std::fabs(gapTurn_.w))); gap_=0; gapTime_=std::max(.6,turn/.6); compose(w,b,0);
    }
    /// The same camera over a body that takes the place of another: a wheel that still turns goes on, and so does a flight to a place. A camera that hung
    /// on the floor of the old body, higher than it had been sent, goes down to its place by itself; one the hand had pressed to that floor goes on along its look.
    /// Where the new ground stands higher, the camera rises with it: it keeps its height and is never left inside a hill.
    void pass(const Worlds& w, int body, Vec eye, const Axes& look, bool turned=false) { among_=-1;
        // Sent to a place: it stays the same place and the same look, only the foot comes down from the old floor to the new ground (settling()). Two balls of one size and
        // one turn; what is between them is height alone. turned: the new ball has other poles (become()), and there the place has another name.
        if(!turned && (placed_ || glide_.on) && !free_ && !overview_ && !near_ && !trip_.on) {
            const double was=ground_+sink_; on_=body; by_=false; const Anchor b=w.anchor(body); radius_=b.radius; keep_=1e30;
            ground_=w.ground(body,spot_.direction,fine())*footed(b); sink_=std::max(was-ground_,0.); sunk_=0; compose(w,b,0);
            if(const double off=length(eye)-length(view_.eye);off>0) { sink_+=off; compose(w,b,0); }
            return;
        }
        const bool way=glide_.on, placed=way || placed_, foot=!free_ && !overview_; const double v=speed_, s=still_, r=length(eye); Spot to=way ? glide_.to : spot_; const Vec up=eye*(1/r);
        const double floor=w.anchor(body).radius+w.ground(body,up,.01), high=r-floor, asked=to.distance*std::cos(to.tilt), kept=std::max(foot || way ? asked : r-w.anchor(on_).radius-w.ground(on_,up,.01),.5);
        const bool under=high<kept*.5; if(under) eye=up*(floor+kept);
        take(w,body,eye,look); speed_=v; still_=s;
        if(way || (foot && asked<high*(placed ? .5 : .1))) { if(!placed) { const double d=std::max(to.distance,spot_.distance*.05); to=spot_; to.distance=d; } glide(w,to); }
    }
    /// Farther is a place of its own: whole belts are looked at from there.
    bool atOverview() const { return std::fabs(spot_.distance/far_-1)<.02; }
    /// To another body, or to a place on it. The way starts from wherever the camera is, also in the middle of another flight.
    void fly(const Worlds& w, int body, std::optional<Spot> at={}) {
        if(near_) land(w);
        then_=at && at->distance>0 ? at : std::nullopt; if(then_ && then_->whole) then_->distance=overview(w.anchor(body));
        if(trip_.on) { if(body!=trip_.to || trip_.wide || wide(w,body)) depart(w,body); return; }
        if(body!=on_ && nearby(w,body)) { depart(w,body); return; }
        if(body!=on_) { goal_=body; if(!overview_ && !open_ && (spot_.distance<far_*.3 || spot_.tilt>=.35)) rise(true); return; }
        goal_=-1;
        if(then_) { if(free_) { const Spot at=*then_; back(w); then_=at; } glide(w,*then_); } else rise();
        if(then_) then_.reset();
    }
    /// Asked for a world that is not in the scene yet: the camera draws back at once, the flight goes on from there when it has come.
    /// Asked again and again until then it goes on, more slowly: `more`.
    void lift(bool more=false) { if(busy() || climb_.on) return; if(overview_ || open_ || spot_.distance>far_*.6) wheel(more ? .1 : .9); else rise(true); }
    /// Another number for the same body: what it looks like has come, and the page has put it in anew in the same place. Whatever the camera is doing goes on.
    void become(const Worlds& w, int from, int to) { among_=-1;
        if(from==to) return; const Anchor a=w.anchor(from), b=w.anchor(to); const bool stood=on_==from && !trip_.on;
        if(goal_==from) goal_=to;
        if(trip_.on && trip_.from==from) { if(trip_.low) trip_.off=b.axes.in(a.axes.out(trip_.off)); trip_.from=to; }
        if(trip_.on && trip_.to==from) {        // its poles may be others now: the end of the turn is changed little by little
            trip_.was=course::quat(stand(a,spot_).second); trip_.merge=0; trip_.to=to;
            if(!trip_.wide) spot_=meeting(w,to,b);
        }
        if(view_.body==from) view_.body=to;
        if(on_==from) on_=to;
        if(stood) {
            const bool over=overview_; const int next=goal_; const auto place=then_; const double v=speed_; const bool turned=dot(a.axes.x,b.axes.x)<1-1e-12 || dot(a.axes.y,b.axes.y)<1-1e-12; const Axes look{b.axes.in(view_.axes.x),b.axes.in(view_.axes.y),b.axes.in(view_.axes.z)};
            pass(w,to,b.axes.in(view_.eye),look,turned); speed_=v; goal_=next; then_=place; if(over && next<0) rise();
        }
    }
    /// A craft, an airliner or a train near the eye: the way there is short and stays low, it does not go round by the overview.
    bool nearby(const Worlds& w, int body) const {
        const Anchor b=w.anchor(body); if(!b.craft || b.host<0 || view_.galaxy>.01) return false;
        const Anchor a=w.anchor(on_); if(on_!=b.host && !(a.craft && a.host==b.host)) return false;
        const double R=w.anchor(b.host).radius; return length(view_.from(w,b.host))<R*1.2 && length(view_.from(w,body))<R*.15;
    }
    /// A belt or a cloud of comets has no ground: it is looked at from much farther than its star would be, and the way there never goes by the star.
    bool wide(const Worlds& w, int body) const { return then_ && then_->distance>overview(w.anchor(body))*1.5; }
    /// The body is about to shrink: the camera stays where it is instead of keeping the disc as wide as it was. rise() leads to it later. False: it was not in the overview.
    bool still() { if(!overview_ || busy() || climb_.on) return false; overview_=false; slack_=0; return true; }
    /// The body has grown `k` times: a camera that would be too near goes back with it, as far as the overview at most.
    void grown(const Worlds& w, double k) { if(k<=1 || overview_ || free_ || near_ || trip_.on || glide_.on) return; const double far=overview(w.anchor(on_)); if(spot_.distance<far) spot_.distance=std::min(far,spot_.distance*k); }
    /// Back to the overview, over the lit side. quick: on the way to another body.
    void rise(bool quick=false) {
        if(trip_.on || (overview_ && !slack_)) return;
        speed_=0; aimed_=false; glide_={}; climb_={true,quick,0,course::clamp(std::fabs(std::log(far_/spot_.distance))/(quick ? .45 : 2.2),1.2,quick ? 12. : 6.)}; toDay_=!quick;
    }
    /// The wheel: logarithm of the distance, positive outwards. Spent smoothly.
    void wheel(double f) { if(!busy()) { speed_=course::clamp(speed_+f,-2.4,2.4); aimed_=near_ && middle_; still_=.8; } }
    /// Where the pointer is: -1..1 from the middle of the picture, to the right and up; tangents of half its width and height.
    struct Aim { double x=0, y=0, wide=1, tall=1; };
    /// The same to the point under the pointer: what is there stays there, on the way in and out. Beside the body the wheel goes to the body.
    void wheel(double f, const Aim& at) { if(busy()) return; const bool same=hold(at); wheel(f); aimed_=true; middle_=false; if(!same) grip_=None; }
    void zoom(const Worlds& w, double f, const Aim& at) { if(busy() && !climb_.on) return; follow(w); if(!hold(at)) grip_=None; aimed_=true; middle_=false; grab(w); zoom(w,f); }
    /// What the pointer holds, in the axes of the body; false: nothing.
    bool held(Vec& at) const { at=point_; return aimed_ && (grip_==Ground || grip_==Loose); }
    /// The camera looks at a point of its own, not at the ground under it: at a part of a craft, at a ring, near a black hole.
    bool free() const { return free_; }
    /// What the wheel has still to give.
    double spinning() const { return speed_; }
    /// Another distance at once, without the smoothing of wheel(): fingers on a screen.
    void zoom(const Worlds& w, double f) {
        if(busy() && !climb_.on) return;
        const Anchor b=w.anchor(on_);
        // Without a pointer (the buttons, the slider) low over the ground it is the middle of the picture that is held: a foot that slides over ridges would throw the eye about.
        if(!near_ && !aimed_ && !climb_.on && low(b)) { aim_={view_.lens[0],view_.lens[1],1,1}; aimed_=middle_=true; still_=.8; grip_=None; grab(w); }
        if(near_) { placed_=false; close(w,f); return; }
        if(open_ && f<1) {
            if(b.bare && grip_!=Beside) beside(b);      // without a pointer too: the buttons and the slider
            if(grip_==Beside) {
                spot_.distance*=f; aside_=aside_*std::pow(f,1.35); overview_=false; slack_=0;
                if(spot_.distance<overview(b)) { const double v=speed_; const bool a=aimed_; back(w); speed_=v; aimed_=a; grip_=None; }
                return;
            }
        }
        const double was=spot_.distance; placed_=false; if(!climb_.on) hold_=.25;
        overview_=false; slack_=0; spot_.distance=course::clamp(was*f,std::min(was,free_ ? b.craft ? b.closest : b.gas>0 ? b.radius*1.5 : open_ ? kVoid : 20. : b.closest),std::max({far_*1.8,b.span>0 && !b.bare ? kCloud : kReach,b.reach,was}));
        if(free_ && f<1 && aimed_ && grip_==Beside) aside_=aside_*f;       // the pointer is beside the craft: on to its middle
        // Out again without a point to hold: the body comes back to the middle as it gets small.
        if(open_) { if(f>1 && spot_.distance>1e12) aside_=aside_*std::min(1.,spot_.distance*.5/std::max(length(aside_),1.)); }
        else if(free_ && f>1 && !(aimed_ && grip_==Loose)) { const auto left=[&](double d) { return 1-course::smooth(std::log(far_*.05),std::log(far_*.7),std::log(d)); }; const double a=left(was); aside_=aside_*(a>1e-3 ? std::min(1.,left(spot_.distance)/a) : 0); }
        if(f<1) { turning_=false; lift(b,1.42); return; }
        outward(was);
        if(spot_.distance>far_*.68 && was<far_ && !(aimed_ && grip_==Loose)) { overview_=true; slack_=std::log(spot_.distance/far_); }
    }
    /// How far a pixel of the hand turns the body, radians: with the ground close by, and never faster than kTurn for half the height of the picture.
    /// So a system of planets, a belt, a craft and a black hole turn alike from any distance, whatever the radius of the body in their middle.
    static constexpr double kTurn=1.05;
    /// Along a flat look the middle of the picture may be kilometres away and the ground a few metres: there the hand goes by the height, or a stroke would throw the eye over the hills.
    static constexpr double kFlat=3;
    double grasp(double height) const { return (free_ ? kTurn : std::min((footless() ? std::min(spot_.distance,kFlat*std::max(view_.altitude,.012)) : spot_.distance)/radius_*kLens,kTurn))/(height/2); }
    /// The ground follows the hand; pixels of a picture `height` tall.
    void pan(double dx, double dy, double height) {
        if(busy()) return;
        climb_={}; turning_=toDay_=aimed_=false;
        // In the overview the body turns as a globe on its axis does: the hand may bring a pole to the middle, not beyond. Over it north would jump to the other side.
        if((overview_ || ((free_ || spot_.distance>far_) && spot_.tilt<.05)) && std::fabs(course::wrap(spot_.heading))<.2) {
            Vec& d=spot_.direction; const double k=grasp(height), lat=std::asin(course::clamp(d.y,-1,1)), top=std::max(kPole,std::fabs(lat));
            const double away=free_ ? 1 : course::smooth(std::log(far_),std::log(far_*2),std::log(std::max(spot_.distance,1e-9)));     // from afar no ground follows the hand: the same angle at any latitude
            const double to=course::clamp(lat+course::clamp(dy*k,-.5,.5),-top,top), lon=std::atan2(-d.z,d.x)-course::clamp(dx*k*course::mix(1/std::max(std::cos(lat),.6),1.,away),-.5,.5);
            d={std::cos(to)*std::cos(lon),std::sin(to),-std::cos(to)*std::sin(lon)}; return;
        }
        const Vec up=spot_.direction, f=forward(), side=cross(f,up);
        const double k=grasp(height), s=1/std::max(std::cos(spot_.tilt),.35);
        const Vec t=side*(-dx*k)+f*(dy*k*s); const double l=length(t);
        if(!(l>0)) return;
        const double a=std::min(l,.5); const Vec axis=cross(up,t*(1/l)), n=course::unit(course::rotate(up,axis,a)), g=course::rotate(f,axis,a);
        spot_.direction=n; const Vec e=east(n); spot_.heading=std::atan2(dot(g,e),dot(g,cross(n,e)));
    }
    /// The same between two pictures of a pinch: close to the ground the turn is made about the foot where the eye is now, or land() would take it back.
    void turn(const Worlds& w, double dx, double dy) { follow(w); const bool near=near_ && !busy(); if(near) land(w);
        // What the camera would go round is far beyond the ground at hand: the head turns and the eye stays, or half a degree would carry it into the next valley.
        if(!busy() && footless() && spot_.distance>kFlat*std::max(view_.altitude,.012)) {
            const Axes b=w.anchor(on_).axes; const Vec eye=b.in(view_.eye), up=course::unit(eye); Axes a{b.in(view_.axes.x),b.in(view_.axes.y),b.in(view_.axes.z)};
            const double was=std::acos(course::clamp(dot(a.z,up),-1,1)), to=course::clamp(was-dy*.005,0,std::max(was,kLow)), high=std::max(view_.altitude,.005);
            for(Vec* v:{&a.x,&a.y,&a.z}) *v=course::rotate(*v,up,-dx*.005);
            const Vec side=a.x; for(Vec* v:{&a.y,&a.z}) *v=course::rotate(*v,side,to-was);
            climb_={}; turning_=toDay_=aimed_=false; take(w,on_,eye,a); keep_=high; margin_=1; return;
        }
        turn(dx,dy); if(near) compose(w,w.anchor(on_),0); }
    void turn(double dx, double dy) {
        if(busy()) return;
        climb_={}; turning_=toDay_=aimed_=false; overview_=false;
        if(level_>0 && spot_.distance<level_*6) hand_=true;
        if(level_>0 && air_<level_) {     // in the air only the eyes turn, the camera stays where it is
            const Vec f=forward(); spot_.heading+=dx*.005; move((forward()-f)*(spot_.distance*std::sin(spot_.tilt)/radius_));
            gaze_=course::clamp(gaze_-dy*.005,-spot_.tilt,2.75-spot_.tilt); return;
        }
        spot_.heading+=dx*.005;
        spot_.tilt=course::clamp(spot_.tilt-dy*.005,0,limit(spot_.distance));
    }
    /// The two sticks of atlas/touch.js, shares of a full stroke -1..1. drive: to the right and ahead, by the height above the ground, not by the way to the point looked at.
    void drive(double x, double y, double dt) {
        const double usual=520*spot_.distance*kLens*2/900/std::max(std::cos(spot_.tilt),.35), k=520*std::min(2.2,(std::max(view_.altitude,.5)*2+1.5)/std::max(usual,1e-9))*dt;
        pan(-x*k,y*k,900);
    }
    /// The head turns, to the right and up; near the ground the eye stays where it is and the point it looks at moves.
    void gaze(double x, double y, double dt) {
        if(busy()) return;
        if(overview_) { turn(x*260*dt,-y*180*dt); return; }
        climb_={}; turning_=toDay_=aimed_=false;
        // The body is round: from a height the point looked at runs away to the horizon much faster than over a plain.
        const double R=radius_+ground_+sink_, d=spot_.distance, t=spot_.tilt, high=d*(d+2*R*std::cos(t))/(std::sqrt(R*R+d*d+2*R*d*std::cos(t))+R), r=R+high;
        const double behind=std::atan2(d*std::sin(t),R+d*std::cos(t)), far=std::asin(std::min(1.,std::sin(std::max(t,1.45))*R/r));
        const double down=course::clamp(t-behind+y*.9*dt,0,std::max(far,t-behind)), c=std::cos(down), s=std::sin(down);
        spot_.distance=high*(r+R)/(r*c+std::sqrt(std::max(0.,R*R*c*c-high*(R+r)*s*s)));
        const double ahead=std::atan2(spot_.distance*s,r-spot_.distance*c); spot_.tilt=down+ahead;
        // Back to the place under the eye, a turn there, and ahead to the new point.
        const Vec f=forward(), up=course::unit(spot_.direction*std::cos(behind)-f*std::sin(behind)), on=course::unit(f*std::cos(behind)+spot_.direction*std::sin(behind));
        const Vec to=course::rotate(on,up,-x*1.3*dt), n=course::unit(up*std::cos(ahead)+to*std::sin(ahead)), g=to*std::cos(ahead)-up*std::sin(ahead), e=east(n);
        spot_.direction=n; spot_.heading=std::atan2(dot(g,e),dot(g,cross(n,e)));
    }
    /// Flight where there is no ground: ahead goes where the eyes look, into the clouds and through them, back the same way out.
    /// Seconds of flight this frame, below zero backwards; aside: to the right. Spent smoothly by step().
    void cruise(double ahead, double aside) { if(!busy()) { aimed_=false; push_[0]+=ahead; push_[1]+=aside; } }
    /// It goes somewhere by itself: a flight, a glide, or one it is about to begin.
    bool travels() const { return busy(); }
    /// The body has turned by `angle` about its axis `up` (in space) since the last picture, and time runs so fast that it is seen. keep 1: the camera hangs over it
    /// among the stars and the ground runs away under it; 0: it goes round with the ground, as whoever stands there does.
    void carry(Vec up, double angle, double keep) {
        const auto back=[&](Vec& v) { v=course::rotate(v,{0,1,0},-angle*keep); };
        for(Vec* v:{&spot_.direction,&aside_,&gapWay_,&point_,&eye_,&ray_,&own_.x,&own_.y,&own_.z,&stood_,&asked_}) back(*v);
        for(Vec* v:{&view_.eye,&view_.axes.x,&view_.axes.y,&view_.axes.z}) *v=course::rotate(*v,up,angle*(1-keep));
        for(Vec* v:{&seen_.x,&seen_.y,&seen_.z}) *v=course::rotate(*v,up,angle);      // told here, go() does not count it again
    }
    /// Where the body stands in its overview: shares of the picture, radius a share of its height. A panel opens: the body slides aside.
    void layout(double x, double y, double radius) { want_={x,y,radius}; if(fresh_) have_=want_; }
    /// Somebody is led in the picture near the ground: the middle moves to the free part of the page, as a whole body does, and comes back slowly.
    void lead(bool yes) { if(yes) slow_=true; leads_=yes; }
    /// The destination may be shown: until then the flight waits far from it. The scene clears it while the body loads.
    void ready(bool yes) { ready_=yes; }
    /// Seconds until the place a glide ends at has come, as far as anybody can tell; 0: it is there, or nobody has to be waited for. The whole way is flown
    /// so much more slowly, from its beginning on, that the camera and the place come together: never for longer than kLinger, and it never stops.
    void expect(double seconds) { due_=std::isfinite(seconds) ? std::max(seconds,0.) : kLinger; }

    // ---- each frame
    void step(const Worlds& w, double dt) {
        // A flight waits for an eye that is still climbing out of a trench.
        const double real=course::clamp(dt,0,.05); if(among_>=0 && (trip_.on || glide_.on)) { const double q=std::max(length(asked_-stood_)-flown_*1.05,0.)/std::max(view_.focus*.25,12.); dt/=1+q*q; }
        go(w,dt); if(led_.on) return; guard(w,real); climb(w,real); }
private:
    void go(const Worlds& w, double dt) {
        using namespace course;
        dt=clamp(dt,0,.05);
        for(int i=0;i<3;++i) have_[i]+=(want_[i]-have_[i])*(1-std::exp(-5*dt));
        if(led_.on) { if(trip_.on) lead(w); else led_={}; } if(led_.on) { fresh_=false; return; }
        if(trip_.on) { travel(w,dt); fresh_=false; return; }
        const Anchor b=w.anchor(on_);
        // The ground has turned since the last picture, 8 m in one of sixty a second and half a kilometre when the page hung for a second. The eye that stands over it went along:
        // whatever takes the picture as it is now for its beginning would else set the camera down beside its place.
        if(view_.body==on_ && seenOn_==on_) { const Axes& a=seen_; for(Vec* v:{&view_.eye,&view_.axes.x,&view_.axes.y,&view_.axes.z}) *v=b.axes.out(a.in(*v)); seen_=b.axes; }
        follow(w);
        radius_=b.radius; solid_=!b.craft && b.gas<=0 && b.level<=0 && b.span<=0; open_=open_ && free_; far_=open_ && !climb_.on ? b.span : overview(b)+(free_ && !b.craft ? b.radius : 0); level_=free_ ? 0 : b.level; if(spot_.distance>level_*6) hand_=false;
        if(near_ && (!aimed_ || climb_.on)) land(w);
        if(glide_.on) slide(dt);
        else {
            // A click of a mouse's wheel is a step: its way is gone with a speed that grows and fades, or the picture would be knocked at every click.
            if(!speed_) pull_=0;
            if(std::fabs(speed_)>1e-3 || std::fabs(pull_)>2e-3) {
                constexpr double c=12; const double was=speed_, e=std::exp(-c*dt), q=(c*was-pull_)*dt; double left=(was+q)*e; pull_=clamp((pull_+c*q)*e,-6,6);
                if(left*was<0) left=pull_=0;      // turned back half way: it stops there and does not swing
                const double s=clamp(was-left,-6*dt,6*dt); speed_=was-s; if(aimed_) grab(w); zoom(w,std::exp(s)); still_=.8;
            } else { speed_=pull_=0; if(aimed_ && (still_-=dt)<0) aimed_=false; }
            sail(w,b,dt); settle(w,b,dt);
        }
        // Far out the pointer lets go of a point that was not the ground, and the body comes back to the middle.
        if(free_ && !open_ && !aimed_ && !overview_ && spot_.distance>far_*.68 && spot_.distance<far_) { overview_=true; slack_=std::log(spot_.distance/far_); }
        if(overview_) spot_.distance=far_*std::exp(slack_);
        if(homing()) {
            aside_=aside_*std::exp(-dt*3.5);
            if(!(length(aside_)>far_*1e-5)) { free_=false; grip_=None; aside_={}; level_=b.level; far_=overview(b); if(!b.craft) spot_.distance-=b.radius; if(overview_) slack_=std::log(spot_.distance/far_); }
        }
        if(goal_>=0 && (overview_ || open_ || spot_.distance>far_*.3) && spot_.tilt<.35) { const double v=climb_.on ? climb_.top*.6/kRho : 0; compose(w,b,dt); depart(w,std::exchange(goal_,-1)); trip_.v=v; return; }
        if(near_) hover(w,b,dt); else { compose(w,b,dt); if(aimed_) pin(w,b); }
        fresh_=false;
    }
public:
    const View& view() const { return view_; }

    // ---- what the page shows
    int body() const { return trip_.on ? trip_.to : on_; }
    /// The body whose detail is worth loading now: the destination as soon as it is chosen.
    int wanted() const { return trip_.on ? trip_.to : goal_>=0 ? goal_ : on_; }
    bool flying() const { return trip_.on || goal_>=0; }
    bool inOverview() const { return overview_ && !trip_.on; }
    /// The place on its body a flight ends at; null: none was named, or the camera is there.
    const Spot* bound() const { return glide_.on ? &glide_.to : then_ && (trip_.on || goal_>=0) ? &*then_ : nullptr; }
    /// Where the camera will stand over a place of a body whose ground is `ground` metres above the radius, and its axes, both in the axes of the body.
    std::pair<Vec,Axes> over(Anchor b, const Spot& s, double ground) const { b.axes={}; auto [base,look]=stand(b,s,ground); return {base+look.z*s.distance,look}; }
    double progress() const { return trip_.on && trip_.path.length>0 ? trip_.s/trip_.path.length : goal_>=0 ? 0 : 1; }
    const Spot& spot() const { return spot_; }
    /// Still moving by itself: frames are needed.
    bool moving() const { return flying() || slow_ || glide_.on || climb_.on || sink_>0 || turning_ || toDay_ || slack_ || speed_ || pull_ || aimed_ || homing() || gap_<1 || margin_<1 || late_ || steep_ || sail_[0] || sail_[1] || std::fabs(want_[0]-have_[0])+std::fabs(want_[1]-have_[1])+std::fabs(want_[2]-have_[2])>1e-4; }

private:
    struct Climb { bool on=false, quick=false; double t=0, top=0; };
    struct Glide { bool on=false; Spot from, to; course::Path path; double arc=0, s=0, v=0, seconds=1, t=0, slow=0; Vec axis; };       // t: since it began; slow: the speed it is held to while its place loads, 0: not yet known
    struct Trip {
        Vec lean;                    // the turn towards the destination, in the camera's axes
        bool on=false, abroad=false, wide=false, low=false;    // wide: to a belt, `end` metres from its star; low: near a ground, see nearby()
        double end=0;
        int from=0, to=0; bool shoved=false;        // shoved: the straight way led through a body
        course::Quat q, mid;            // at the start and on the top
        course::Quat was; double merge=1;       // the look at the end as it was before become(), and how much of the new one there is
        double free=0;                  // 1: the destination is ready and nothing holds the flight back
        Vec off;                        // the point looked at when it all began, from the centre of `from`
        double distance=1, s=0, v=0, seconds=5, aside=0, brisk=1;      // brisk: how much shorter than an easy flight of this length
        course::Path path;
    };
    int on_=0, goal_=-1;
    Spot spot_;
    std::optional<Spot> then_;
    bool overview_=true, turning_=false, turnQuick_=false, toDay_=false, ready_=true, fresh_=true; double due_=0;
    bool placed_=false;         // it stands where it was sent, the wheel has not moved it since
    double hold_=0;             // seconds until the overview draws the body to its own distance: the hand is still on the wheel
    bool leads_=false, slow_=false;
    double slack_=0, shift_=-1, speed_=0, pull_=0, far_=1, radius_=1, ground_=0, head_=0, tilt_=0;
    double sink_=0, sunk_=0;    // how high the foot still is over the ground after the body changed under it, m, and for how long it has been coming down
    static constexpr double kAir=1.42, kPole=1.48;   // kPole: the overview may be dragged so near a pole
    // What the pointer holds while the wheel turns. Ground: a point of the body, which turns under the camera until the point is under the pointer again.
    // Loose: a point of something else; then the camera looks at `aside_`, from the centre of the body, and moves without turning.
    enum Grip { None, Nothing, Beside, Ground, Loose } grip_=None;
    Aim aim_; bool near_=false; Vec eye_, ray_; Axes own_; double lift_=0, rise_=0, nod_=0, keep_=1e30, from_=1, floor_=0;     // from_: how far the held point was when it was taken; keep_: whoever came lower over the ground than the foot would let it is not pushed up
        // the straight way close to the ground
    // What the ground was in the last picture, axes of the body: under the eye and at the foot, and where the foot put the camera. by_: the eye was set where it is and the foot found from it.
    struct Mark { bool on=false; Vec eye, foot, base; Axes look; double under=0, ground=0, fine=1, step=1; } mark_; bool by_=false;
    Axes seen_; int seenOn_=-1; // the axes the body had when the picture was made
    bool solid_=false;          // the body has ground to stand on
    bool middle_=false;         // no pointer: the middle of the picture is held
    bool aimed_=false, free_=false, open_=false;       // open_: free among the planets and belts of a star
    double still_=0; Vec point_, aside_;
    double level_=0, gaze_=0, push_[2]{}, sail_[2]{};    // gaze_: how far above the point the camera hangs on the eyes look
    double air_=1e30;           // height of the eye where level_ is not zero
    bool out_=false;            // the flight leads away from the planet
    bool hand_=false;           // the hand chose where to look, the way down leaves it so
    static constexpr double kLow=1.42;      // the flattest look the ground is held by when another camera hands over
    double gap_=1, gapTime_=1, margin_=1; course::Quat gapTurn_; Vec gapWay_;
    std::array<double,3> rate_{}, want_{.5,.5,.37}, have_{.5,.5,.37};
    struct Led { bool on=false; int from=0, to=0; Spot a, b; double k=0; } led_;      // between()
    Climb climb_; Glide glide_; Trip trip_; View view_;
    // The eye beside walls, axes of the body: where it is, where the course wanted it the picture before; late_: it still has a way to go round something.
    int among_=-1; Vec stood_, asked_; double rose_=0, stuck_=0, flown_=0, flew_=0; bool late_=false;

    /// Over a body with walls the eye goes where the course leads, but round what is in the way and never through it. Where the ground under the course leaps
    /// up a wall, the eye climbs that wall in some tenths of a second.
    void guard(const Worlds& w, double dt) {
        using namespace course;
        const int body=view_.body; if(body<0 || w.room(body,{0,1,0})==-1) { among_=-1; late_=false; return; }
        const Anchor b=w.anchor(body); const Vec to=b.axes.in(view_.eye); if(among_!=body) { among_=body; stood_=w.pass(body,to,to); asked_=to; rose_=0; late_=false; }
        const double high=length(to)-length(asked_), leap=std::max({.22*std::max(w.room(body,stood_),.02),2.5*std::fabs(rose_),.02}); const bool leapt=std::fabs(high)>leap;
        const Vec was=stood_, up=unit(to), by=to-asked_; Vec next=to;
        if(trip_.on || glide_.on) {      // a flight passes over what is on its way: it sees that half a second before
            const double v=length(by)/std::max(dt,1e-3), k=clamp_(spot_.distance); double need=0; const Vec along=by-up*dot(by,up); const double l=length(along);
            if(length(to)-b.radius<b.radius*.1) for(int i=0;i<=8;++i) { const Vec n=l>1e-9 ? unit(to+along*(v*.06*i/l)) : up; need=std::max(need,(b.radius+w.ground(body,n,k)+std::min(v*.05,40.)-length(to))*(1-.05*i)); }
            const double c=10, x=flown_-need, e=std::exp(-c*dt), q=(flew_+c*x)*dt; flown_=std::max(need+(x+q)*e,0.); flew_=(flew_-c*q)*e; next=to+up*flown_; rose_=high;
        } else {
            flown_=flew_=0; Vec off=stood_-asked_; if(leapt) off=off-up*high; else rose_=high;
            next=to+off*std::exp(-7*dt); const Vec go=next-stood_; const double l=length(go), most=(leapt ? 0 : length(by))+std::max({.3*w.room(body,stood_),.12*spot_.distance,.05})*dt*60; if(l>most) next=stood_+go*(most/l);
        }
        const double far=length(asked_-stood_)-flown_, most=length(by)+std::min(length(to-stood_)*(1-std::exp(-9*dt)),std::max(view_.focus*24*dt,20*dt)); if((trip_.on || glide_.on) && far>std::max(view_.focus*.5,20.) && length(next-stood_)>most) next=stood_+unit(next-stood_)*most;      // held back, it does not rush
        stood_=w.pass(body,stood_,next); asked_=to;
        // Before a wall with the goal behind it: up along it.
        const double left=length(to-stood_), gone=length(stood_-was), all=length(next-was), fine=std::max(view_.focus*4e-4,.002);
        stuck_=left>.01 && all>1e-4 && gone<all*.25 ? stuck_+dt : std::max(stuck_-dt*2,0.);
        if(stuck_>.15) stood_=w.pass(body,stood_,stood_+(unit(stood_)+w.away(body,stood_)*.5)*(clamp(left,2,std::max(view_.focus,trip_.on || glide_.on ? 1500. : 20.))*3*dt));
        late_=left>fine && (gone>1e-5 || stuck_>0);
        if(left<=fine && w.room(body,to)>0) stood_=to;
        const double r=length(to); view_.altitude=std::max(view_.altitude+length(stood_)-r,.005); view_.eye=b.axes.out(stood_);
    }

    // The eye before a steep slope, axes of the body: where the last picture left it and how high the ground was there; steep_: it is still on its way up one.
    int before_=-1; Vec left_; double low_=0; bool steep_=false;
    /// Over ground that is one height in every direction the course keeps the eye above it, and where the foot of a wall is followed by its top that was a leap up the whole
    /// of it from one picture to the next. The eye stays before the wall instead, slides along it and is up in some tenths of a second; into the rock it never comes.
    void climb(const Worlds& w, double dt) {
        using namespace course;
        const int body=view_.body; const auto rest=[&] { before_=-1; steep_=false; };
        if(body<0 || !footless() || trip_.on || glide_.on || goal_>=0) return rest();
        const Anchor b=w.anchor(body); const Vec to=b.axes.in(view_.eye); if(!std::isnan(w.see(body,to,unit(to)*-1))) return rest();
        const double fine=clamp_(spot_.distance); const auto floor=[&](Vec p) { return b.radius+w.beneath(body,p,fine); };
        const auto stay=[&](Vec p, bool on) { before_=body; left_=p; low_=floor(p); steep_=on; };
        if(before_!=body) return stay(to,false);
        left_=left_+unit(left_)*(floor(left_)-low_);        // other ground came under it: with that it goes at once, as the course does (follow())
        const double r=length(to), high=std::max(view_.altitude,.005); const Vec up=unit(to), way=to-left_; const double rise=dot(way,up), along=length(way-up*rise);
        // A slope one walks up, and a step no higher than the eye is over the ground, are taken as they are.
        if(!steep_ && (rise<=std::max(1.6*along,.3*high)+.02 || !(dt>0))) return stay(to,false);
        // How much air there is about a place: at the place and a little to each side. The rock is only asked for where it stands higher than the eye.
        const Vec e=east(up), n=cross(up,e); const double wide=std::min(high*.25,.5);
        const auto free=[&](Vec p, double by) { const double h=length(p)-std::min(high*.5,.3); if(floor(p)>h) return false; if(by>0) for(const Vec& s:{e,n,e*-1,n*-1}) if(floor(p+s*by)>h) return false; return true; };
        Vec at=left_; if(const double low=floor(at)+std::min(high*.5,.3)-length(at);low>0) at=at+unit(at)*low;       // the ground came higher under it meanwhile
        const double by=free(at,wide) ? wide : 0;
        at=at+unit(at)*((r-length(at))*(1-std::exp(-7*dt)));
        if(const double low=floor(at)+std::min(high*.5,.3)-length(at);low>0) at=at+unit(at)*low;
        const auto toward=[&](Vec go) { const Vec level=go-unit(at)*dot(go,unit(at)); if(length(level)<1e-9) return; if(free(at+level,by)) { at=at+level; return; } double a=0, z=1; for(int i=0;i<7;++i) { const double m=(a+z)/2; (free(at+level*m,by) ? a : z)=m; } at=at+level*a; };
        const Vec was=at; toward(to-at);
        if(const Vec rest_=to-at;length(rest_-up*dot(rest_,up))>fine) {        // along the wall: what is left of the way without the part that leads into it
            const double q=std::max(wide,.05); Vec in=e*(floor(at+e*q)-floor(at-e*q))+n*(floor(at+n*q)-floor(at-n*q)); if(length(in)>1e-9) { in=unit(in); if(const double k=dot(rest_,in);k>0) toward(rest_-in*k); }
        }
        const double l=length(to-at); if(l<=std::max(high*.004,.002) || (length(at-was)<1e-9 && r-length(at)<=high*.004 && free(to,0))) return stay(to,false);
        stay(at,true); view_.eye=b.axes.out(at); view_.altitude=std::max(length(at)-floor(at),.005);
    }

    bool busy() const { return trip_.on || glide_.on || goal_>=0; }
    void stop() { aimed_=false; slack_=speed_=0; push_[0]=push_[1]=sail_[0]=sail_[1]=0; turning_=toDay_=false; climb_={}; rate_={}; goal_=-1; then_.reset(); }
    double overview(const Anchor& b) const { return b.radius*b.fit/std::sin(std::atan(std::max(2*have_[2]*kLens,.02)))-b.radius; }
    static double limit(double) { return 1.56; }
    static Vec east(Vec up) { return std::hypot(up.x,up.z)<1e-9 ? Vec{0,0,1} : course::unit(cross({0,1,0},up)); }
    Vec forward() const { const Vec e=east(spot_.direction); return course::unit(cross(spot_.direction,e)*std::cos(spot_.heading)+e*std::sin(spot_.heading)); }
    /// The side a body is met from: lit, a little aside of the noon and above the equator. A craft also from outside of its planet.
    Spot meeting(const Worlds& w, int body, const Anchor& b) const {
        using namespace course;
        const Vec sun=length(b.star)>0 ? unit(b.star) : unit(Vec{.5,.2,.8});
        Spot s; s.distance=overview(b);
        if(b.craft && b.host>=0) {
            const Vec up=unit(w.apart(b.host,body)); Vec d=cross(up,sun);
            d=unit(dot(d,d)>1e-6 ? d : cross(up,kNorth));
            const Vec lit=sun-up*std::min(0.,dot(sun,up));        // never from under its own horizon
            if(b.landed) {      // as a photographer would: from the lit side, a little above, the horizon behind it
                const Vec flat=lit-up*dot(lit,up), side=dot(flat,flat)>.01 ? unit(flat) : d; s.direction=b.axes.in(unit(side*.8+d*.45+up*.42)); return s;
            }
            s.direction=b.axes.in(unit(unit(dot(lit,lit)>1e-4 ? lit : d)*.9+up*.3+d*.35)); return s;
        }
        if(length(b.side)>0) { s.direction=unit(b.side); return s; }
        s.direction=unit(rotate(b.axes.in(sun),{0,1,0},.85)+Vec{0,.22,0});
        if(b.fit>1.5 && b.fit<10) {                                            // rings: opened, from the side the star lights
            const double lat=22*kPi/180, flat=std::hypot(s.direction.x,s.direction.z), k=std::cos(lat)/std::max(flat,1e-9);
            s.direction=unit(Vec{s.direction.x*k,std::copysign(std::sin(lat),b.axes.in(sun).y),s.direction.z*k});
        }
        return s;
    }

    /// From over a pole every side is as good as another: the wheel there does not turn the picture back to the north, or it would turn at every stroke.
    bool polar() const { return std::fabs(spot_.direction.y)>.966; }

    // ---- the way out of one body: heading and tilt leave together with the distance, no faster than the eye follows
    void outward(double was) {
        using namespace course;
        const auto left=[&](double d) { return 1-smooth(std::log(far_*.02),std::log(far_*.6),std::log(d)); };
        const double a=left(was), k=a>1e-3 ? clamp(left(spot_.distance)/a,0,1) : 0;
        if(k>=1 && !turning_) return;
        head_=polar() ? spot_.heading : wrap(turning_ ? head_ : spot_.heading)*k; tilt_=(turning_ ? tilt_ : spot_.tilt)*k; turning_=true; turnQuick_=climb_.on && climb_.quick;
    }
    double go(int n, double left, double top, double dt) {
        const double v=course::clamp(left*4,-top,top); rate_[n]+=(v-rate_[n])*std::min(1.,dt*7);
        const double s=rate_[n]*dt; return std::fabs(s)>std::fabs(left) && s*left>0 ? left : s;
    }
    void settle(const Worlds& w, const Anchor& b, double dt) {
        using namespace course;
        if(climb_.on) {
            climb_.t+=dt; const double left=std::log(far_/spot_.distance);
            if(overview_ && !(climb_.quick && goal_>=0)) climb_.on=false;
            else { Climb c=climb_; const double ease=smooth(0,c.quick ? .35 : .6,c.t)*mix(1.,c.quick ? .8 : .45,smooth(std::log(far_*.01),std::log(far_*.1),std::log(spot_.distance))); zoom(w,std::exp(clamp(left*3,-c.top*ease,c.top*ease)*dt)); climb_=c; if(!overview_ && std::fabs(left)<.05) { overview_=true; slack_=std::log(spot_.distance/far_); } if(overview_) climb_.on=false; }
        }
        if(overview_) {
            // Not under the hand: what the overview drew out by itself came on top of the wheel's way, and the same way in and out again ended a tenth farther off.
            if(slack_ && (hold_-=dt)<0) { slack_*=std::exp(-3*dt); if(std::fabs(slack_)<2e-4) slack_=0; }
            if(spot_.tilt || (wrap(spot_.heading) && !polar())) { turning_=true; head_=polar() ? spot_.heading : 0; tilt_=0; }
        }
        if(turning_) {
            const double h=wrap(head_-spot_.heading), l=tilt_-spot_.tilt;
            if(std::fabs(h)<2e-4 && std::fabs(l)<2e-4) { spot_.heading=head_; spot_.tilt=tilt_; turning_=false; rate_[0]=rate_[1]=0; }
            else { spot_.heading+=go(0,h,turnQuick_ ? 3.2 : 1.3,dt); spot_.tilt+=go(1,l,turnQuick_ ? 2.4 : 1.,dt); }
        }
        if(length(b.side)>0) toDay_=false;
        if(toDay_ && (overview_ || spot_.distance>far_*.2)) {
            const Vec s=b.axes.in(b.star); const auto lon=[](Vec v) { return std::atan2(-v.z,v.x); };
            const double x=wrap(lon(spot_.direction)-lon(s)), l=clamp(x,-.9,.9)-x;
            if(std::fabs(l)<1e-3 || b.craft) { rate_[2]=0; if(overview_ || b.craft) toDay_=false; }
            else spot_.direction=unit(rotate(spot_.direction,{0,1,0},go(2,l,1,dt)));
        }
    }

    // ---- in the air of a body without a ground
    void lift(const Anchor& b, double to) {
        if(b.level>0 && !hand_ && !free_) spot_.tilt=std::max(spot_.tilt,to*(1-course::smooth(std::log(b.level),std::log(b.level*6),std::log(spot_.distance))));
    }
    void sail(const Worlds& w, const Anchor& b, double dt) {
        using namespace course;
        if(free_) { push_[0]=push_[1]=sail_[0]=sail_[1]=0; return; }
        const bool asked=push_[0] || push_[1]; if(!asked) out_=false;
        for(int i=0;i<2;++i) { const double to=dt>0 && b.level>0 ? clamp(push_[i]/dt,-4,4) : 0; push_[i]=0; sail_[i]+=(to-sail_[i])*(1-std::exp(-4*dt)); if(std::fabs(sail_[i])<1e-3) sail_[i]=0; }
        if(!sail_[0] && !sail_[1]) return;
        if(asked) { climb_={}; turning_=toDay_=false; speed_=0; } else if(climb_.on) { sail_[0]=sail_[1]=0; return; }
        const double was=spot_.distance, h=w.height(on_,was,spot_.tilt), v=std::fabs(h)*.32+7e3, look=spot_.tilt+gaze_; if(asked && was<b.level*6) out_=look>kPi/2;
        if(out_ && overview_) { sail_[0]=sail_[1]=0; return; }         // out again: the key that brought it here does not turn it back
        double ahead=std::sin(look)*sail_[0]*v*dt;
        if(was>b.level*6) { if(sail_[0]) zoom(w,std::exp(clamp((out_ ? .6 : -.6)*sail_[0]*dt,-.3,.3))); ahead=was<b.radius*.2 ? (spot_.distance-was)*std::sin(spot_.tilt) : 0; }
        else {
            const double to=w.reach(on_,h-std::cos(look)*sail_[0]*v*dt,spot_.tilt);
            if(to>b.level*6) zoom(w,to/was); else { overview_=false; slack_=0; spot_.distance=std::max(to,b.closest); if(to<was && sail_[0]>0) lift(b,1.2); }
            ahead+=(spot_.distance-was)*std::sin(spot_.tilt);        // the eye hangs behind its foot
        }
        const Vec f=forward(); move((f*ahead+cross(f,spot_.direction)*(sail_[1]*v*dt))*(1/b.radius));
    }
    // ---- the point under the pointer
    bool homing() const { return free_ && (overview_ || (open_ ? climb_.on : !aimed_ && spot_.distance>=far_)); }
    bool hold(const Aim& a) { const bool same=aimed_ && a.x==aim_.x && a.y==aim_.y; aim_=a; return same; }
    /// The look through the pointer as the picture is now, in the axes of the body.
    Vec look(const Anchor& b) const { const Axes& a=view_.axes; return b.axes.in(course::unit(a.x*((aim_.x-view_.lens[0])*aim_.wide)+a.y*((aim_.y-view_.lens[1])*aim_.tall)-a.z)); }
    /// The way along d to a ball around the centre; below zero: past it.
    static double ball(Vec eye, Vec d, double R) { const double m=dot(eye,d), q=m*m-(dot(eye,eye)-R*R); return q<0 ? -1 : -m-std::sqrt(q); }
    /// Back from a point of its own to the ground, eye and look as they are.
    void back(const Worlds& w) { const Axes a=w.anchor(on_).axes; take(w,on_,a.in(view_.eye),{a.in(view_.axes.x),a.in(view_.axes.y),a.in(view_.axes.z)}); }
    void grab(const Worlds& w) {
        if(view_.body!=on_) return;
        const Anchor b=w.anchor(on_);
        // Taken hold of from high above, the point stays held all the way down; close to the ground the eye goes straight to it from here on.
        if(grip_==Ground && !near_ && low(b)) { const Vec eye=b.axes.in(view_.eye), d=point_-eye; const double t=length(d); if(t>0 && dot(d,b.axes.in(view_.axes.z))<0) approach(w,b,eye,d*(1/t),t); }
        if(grip_!=None && grip_!=Nothing) return;
        // What was beside the pointer may have grown under it. Stars, giants and craft are come to by their middle.
        if(grip_==Nothing && (speed_>=0 || free_ || b.craft || b.gas>0 || b.span>0 || b.level>0 || b.rings[1]>0)) return;
        const Vec eye=b.axes.in(view_.eye); Vec d=look(b); const Vec ahead=b.axes.in(view_.axes.z)*-1; grip_=Nothing;
        double solid=-1, other=-1; const bool afar=b.span>0 && spot_.distance>overview(b)*10;
        if(b.craft || b.gas>0) {
            other=b.craft ? w.touch(on_,eye,d) : NAN; const double t=-dot(eye,ahead)/dot(d,ahead);      // unknown: the plane through its middle
            if(std::isnan(other)) other=length(eye+d*t)<(b.craft ? b.radius : b.gas) ? t : -1;
        } else if(near_ || low(b)) {      // whoever is close to the ground stays so until land()
            solid=meet(w,b,eye,d);
            // Over the horizon: ahead on that side, to ground that is not far for the height, or a few clicks would lead beyond the mountains.
            if(solid<=0 && speed_<=0) if(const Vec up=course::unit(eye), side=cross(d,up);length(side)>1e-3) {
                const Vec axis=course::unit(side); const double most=std::max(view_.altitude,.5)*60; const auto down=[&](double a) { return course::rotate(d,axis,-a); }; const auto lands=[&](double a) { const double t=meet(w,b,eye,down(a)); return t>0 && t<most; };
                double sky=0, land=0; for(double a=.02;a<1.5 && !land;a=a*1.3+.01) (lands(a) ? land : sky)=a;
                if(land) { for(int k=0;k<7;++k) { const double a=(sky+land)/2; (lands(a) ? land : sky)=a; } d=down(land); solid=meet(w,b,eye,d); }
            }
            if(solid<=0) { if(near_) { land(w); grip_=Nothing; } return; }      // over the horizon: to the ground in the middle
            point_=eye+d*solid; approach(w,b,eye,d,solid); return;
        } else {
            double R=b.radius+w.skin(on_,course::unit(eye),clamp_(spot_.distance));
            if(const double seen=w.see(on_,eye,d);!std::isnan(seen)) solid=seen;
            else for(int k=0;k<12;++k) { solid=ball(eye,d,R); if(solid<=0) break; const double next=b.radius+w.skin(on_,course::unit(eye+d*solid),clamp_(solid)); if(std::fabs(next-R)<1e-3) break; R+=(next-R)*(k<6 ? 1 : .5); }
            // The disc of a star is far smaller than its light: whoever points at the light means the star. Close to it there is nothing else to come to.
            const bool star=(afar || open_) && solid<=0 && (b.bare || dot(d,course::unit(eye)*-1)>.9987 || length(eye)<std::max(3*kVoid,2*overview(b)));
            if(star) { if(open_) beside(b); return; }
            if(afar && solid<=0 && std::fabs(d.y)>1e-6) { const double t=-eye.y/d.y; if(t>0 && length(eye+d*t)<b.span) other=t; }
            if(b.rings[1]>0 && std::fabs(d.y)>1e-6) { const double t=-eye.y/d.y, r=length(eye+d*t); if(t>0 && r>b.rings[0] && r<b.rings[1] && !(solid>0 && solid<t)) other=t; }
        }
        if(other>0) {
            point_=eye+d*other; const double deep=dot(point_-eye,ahead); grip_=Loose;
            // The camera goes on from where it is, only it looks at the depth of that point now.
            free_=true; level_=0; spot_.distance=deep; aside_=eye+ahead*deep; climb_={}; if(overview_) { overview_=false; slack_=0; } far_=overview(b)+(b.craft ? 0 : b.radius); open_=b.span>0 && !b.rings[1]; if(open_) far_=b.span; return;
        }
        else if(free_ && (b.craft || b.gas>0)) grip_=Beside;
        if(solid>0) { if(free_) { const double v=speed_; back(w); speed_=v; aimed_=true; } point_=eye+d*solid; grip_=Ground; }
    }
    // ---- close to the ground the wheel leaves the foot alone: hills under it would shake the camera. The eye goes along the straight line to the held point,
    // the axes stay, and only where a slope is in the way it rises over it, early and gently, and looks down at the point by as much.
    static constexpr double kNear=.03;
    static constexpr double kStep=10;       // no step of the wheel is longer than that many heights over the ground
    /// The wheel is that of the straight way.
    bool low(const Anchor& b) const { return !b.craft && b.gas<=0 && b.level<=0 && b.span<=0 && !free_ && !gaze_ && !overview_ && (spot_.distance<b.radius*kNear || (spot_.tilt>.9 && view_.body==on_ && length(view_.eye)<b.radius*(1+kNear*.8))); }
    /// Over the ground of a solid body, by hand or by the wheel alike; giants, craft and walls have ways of their own.
    bool footless() const { return !free_ && !overview_ && !gaze_ && level_<=0 && among_<0 && view_.body==on_ && solid_ && length(view_.eye)<radius_*(1+kNear); }
    /// Onto the straight way to point_, t metres along d.
    void approach(const Worlds& w, const Anchor& b, Vec eye, Vec d, double t) {
        grip_=Ground; sink_=0; climb_={}; turning_=false; eye_=eye; ray_=d; lift_=nod_=0; if(!near_) rise_=0; keep_=std::max(view_.altitude,.012); from_=t; floor_=under(w); near_=true; own_={b.axes.in(view_.axes.x),b.axes.in(view_.axes.y),b.axes.in(view_.axes.z)};
    }
    /// The way along d to the first ground that is seen; below zero: none.
    double meet(const Worlds& w, const Anchor& b, Vec eye, Vec d) const {
        if(const double seen=w.see(on_,eye,d);!std::isnan(seen)) return seen;
        const auto over=[&](double t) { const Vec p=eye+d*t; const double r=length(p); return r-b.radius-w.skin(on_,p*(1/r),clamp_(t)); };
        double t=0, was=0, h=over(0); const double r=length(eye), far=std::sqrt(2*r*(std::fabs(r-b.radius)+2e4))*2; if(h<=0) return -1;
        for(int k=0;k<600 && t<far;++k) {
            was=t; t+=std::max({h*.4,t*.012,.01}); h=over(t); if(h>0) continue;
            for(int i=0;i<40;++i) { const double m=(was+t)/2; (over(m)>0 ? was : t)=m; } return (was+t)/2;
        }
        return -1;
    }
    /// What the wheel takes its share of: the way to the held point, but no more than fits the height over the ground. On the way in that is the height
    /// it had where it took hold: over a hollow the steps must not grow, or three clicks beside a hare lead hundreds of metres away.
    double stride(const Worlds& w, bool in) const {
        const double s=length(point_-eye_), over=std::max(length(eye_)-w.anchor(on_).radius-w.beneath(on_,eye_,clamp_(s)),.05); return std::min(s,(in ? std::min(over,std::max(keep_,.05)) : over)*kStep);
    }
    /// Along the line. From low over the ground a far point is come to in steps that fit the height, or a click would be a leap of half a kilometre.
    void close(const Worlds& w, double f) {
        // A stone on the way is what the eye comes to: it holds that point of it now, on the same line of sight. It may have come only when the eye got near.
        if(f<1) { const Anchor b=w.anchor(on_); const Vec eye=b.axes.in(view_.eye), d=course::unit(point_-eye); const double t=w.stone(on_,eye,d,length(point_-eye)-.001);
            if(t>0) { point_=eye+d*t; eye_=eye; ray_=d; lift_=nod_=0; keep_=std::max(view_.altitude,.012); from_=t; floor_=under(w); own_={b.axes.in(view_.axes.x),b.axes.in(view_.axes.y),b.axes.in(view_.axes.z)}; } }
        const double s=length(point_-eye_), r=length(eye_), to=std::max(s+(f-1)*stride(w,f<1),std::min(s,w.anchor(on_).closest)); eye_=point_-ray_*to;
        // Fingers move several times a picture: whoever takes hold anew before the next one, or lets go, goes on from here and not from the last picture.
        view_.eye=view_.eye+w.anchor(on_).axes.out(ray_*(s-to)); view_.altitude=std::max(view_.altitude+length(eye_)-r,.005);
    }
    /// What stays free under the eye t metres from the held point; never more than it had where it took hold, or the first click at a far slope would throw it up and it would not come back to its height.
    double room(double t) const { return std::max(std::min(course::clamp(t*.1,.012,40.),keep_*std::max(1.,t/from_))*margin_,.005); }
    void mark(const Worlds& w, const Anchor& b) {
        mark_.on=false; if(!solid_ || free_ || overview_ || among_>=0 || trip_.on || glide_.on || !(low(b) || near_)) return;
        Mark m; m.on=true; m.eye=b.axes.in(view_.eye); if(!std::isnan(w.see(on_,m.eye,course::unit(m.eye)*-1))) return;
        m.step=near_ ? clamp_(length(point_-eye_)) : course::clamp(spot_.distance*.01,.02,3000); m.under=w.beneath(on_,m.eye,m.step);
        if(!near_) { Anchor own=b; own.axes={}; const auto [base,look]=stand(own,spot_,ground_+sink_); m.base=base+look.z*spot_.distance; m.look=look; m.foot=spot_.direction; m.fine=fine(); m.ground=w.beneath(on_,m.foot*(b.radius+ground_),m.fine); }
        mark_=m;
    }
    /// Other ground came in place of what was there in the last picture, higher or lower, at once or little by little. The camera goes with it before anybody reads where it is:
    /// a turn that took the eye out of the hill it was buried in for a moment, or from a kilometre over the new plain, kept that height for good.
    void follow(const Worlds& w) {
        if(!mark_.on || view_.body!=on_ || free_ || overview_ || trip_.on || glide_.on) return;
        const Anchor b=w.anchor(on_); const double by=w.beneath(on_,mark_.eye,mark_.step)-mark_.under; const Vec eye=b.axes.in(view_.eye), up=course::unit(eye);
        if(near_) {        // both ends of the way go by what they have in common, the picture stays as it is; the rest hover() takes
            const double left=under(w)-floor_, both=by*left>0 ? std::copysign(std::min(std::fabs(by),std::fabs(left)),by) : 0; if(std::fabs(left)<=length(point_-eye_)*.03 || !both) return;
            const Vec on=course::unit(point_); point_=point_+on*both; eye_=eye_+on*both; floor_+=both; view_.eye=view_.eye+b.axes.out(on*both); mark_.on=false; return;
        }
        const double foot=w.beneath(on_,mark_.foot*(b.radius+ground_),mark_.fine)-mark_.ground; if(std::fabs(by)<1e-4 && std::fabs(foot)<1e-4) return;
        mark_.on=false;
        if(!by_) { ground_+=foot*footed(b); compose(w,b,0); return; }       // sent to a place: it stands by its foot
        // Set by its eye: that keeps its height, and the foot is looked for anew. What the hand did since the last picture stays.
        Anchor own=b; own.axes={}; const auto [base,look]=stand(own,spot_,ground_+sink_); const Vec to=eye+(base+look.z*spot_.distance-mark_.base)+up*by; Axes a{b.axes.in(view_.axes.x),b.axes.in(view_.axes.y),b.axes.in(view_.axes.z)};
        for(Vec* v:{&a.x,&a.y,&a.z}) *v=look.out(mark_.look.in(*v)); const double high=std::max(view_.altitude,.005); again(w,to,a); keep_=high; margin_=1;
    }
    /// The eye there and that look, on its foot; whatever had been asked for goes on.
    void again(const Worlds& w, Vec eye, const Axes& look) {
        const Climb c=climb_; const auto then=then_; const double v=speed_, pull=pull_, p0=push_[0], p1=push_[1], head=head_, tilt=tilt_; const int goal=goal_; const bool aimed=aimed_, day=toDay_, turning=turning_, placed=placed_; const Grip g=grip_; const auto rate=rate_;
        take(w,on_,eye,look); climb_=c; then_=then; speed_=v; pull_=pull; push_[0]=p0; push_[1]=p1; goal_=goal; aimed_=aimed; toDay_=day; grip_=g; turning_=turning; head_=head; tilt_=tilt; rate_=rate; placed_=placed;
    }
    /// How high the ground lies under the held point.
    double under(const Worlds& w) const { return w.ground(on_,course::unit(point_),clamp_(.012)); }
    void hover(const Worlds& w, const Anchor& b, double dt) {
        // The true ground came in place of a rough one: close to it the eye goes with it, or it would hang over a hollow or sit in a hill.
        if(const double seen=w.see(on_,eye_,ray_);!std::isnan(seen)) { if(const double by=seen-length(point_-eye_);seen>0 && std::fabs(by)<length(point_-eye_)*.25) point_=point_+ray_*by; }
        // It may come little by little: what is not taken yet adds up. And it may come at once, tens of metres off: where it is lower the eye goes down in some tenths of a second.
        else if(const double left=under(w)-floor_;std::fabs(left)>length(point_-eye_)*.03) { const double by=left>0 ? left : left*(1-std::exp(-6*dt)); floor_+=by; const Vec up=course::unit(point_); point_=point_+up*by; eye_=eye_+up*by; }
        const double s=length(point_-eye_), k=clamp_(s), v=speed_*9; const auto need=[&](double t) { const Vec p=point_-ray_*t; const double r=length(p); const Vec n=p*(1/r); return b.radius+w.beneath(on_,p,k)+(w.water(on_,n) ? .012 : room(t))-r; };
        margin_=std::min(1.,margin_+dt*.6);
        // What the way of the next moments asks for, the nearer the more: the eye is up before the slope is there.
        const double part=stride(w,v<=0); double to=0; for(int i=0;i<=10;++i) { const double a=i*.1, q=need(s+part*(std::exp(course::clamp(v*.12,-.9,.9)*a)-1)); if(q>0) to=std::max(to,q*(1-.35*a)); }
        for(int i=1;i<=3;++i) { const double q=need(s+part*.05*i); if(q>0) to=std::max(to,q*(1-.2*i)); }
        if(dt>0) { constexpr double c=9; const double x=lift_-to, e=std::exp(-c*dt), q=(rise_+c*x)*dt; lift_=to+(x+q)*e; rise_=(rise_-c*q)*e; }
        const double least=need(s)-room(s)*.6; if(lift_<least) { lift_=least; rise_=std::max(rise_,0.); }
        const Vec up=course::unit(eye_), eye=eye_+up*lift_; Axes a=own_;
        if(lift_>0) {        // the point stays at its height in the picture: the eyes turn down about the camera's own right
            const auto slope=[&](Vec q) { return std::atan2(dot(q,a.y),-dot(q,a.z)); }; nod_=slope(point_-eye)-slope(ray_); a.y=course::rotate(own_.y,own_.x,nod_); a.z=course::rotate(own_.z,own_.x,nod_);
        }
        View n=view_; n.body=on_; n.eye=b.axes.out(eye); n.axes={b.axes.out(a.x),b.axes.out(a.y),b.axes.out(a.z)}; const double r=length(eye), deep=std::max(dot(point_-eye,a.z)*-1,.01); seen_=b.axes; seenOn_=on_;
        n.altitude=r-b.radius-w.beneath(on_,eye,k); n.focus=deep; n.galaxy=0; n.between=0; shift_+=(0-shift_)*(1-std::exp(-7.5*dt)); lens(n); view_=n; mark(w,b);
        // Where that is, for the page and for the detail that is loaded.
        const Vec q=eye-a.z*deep, z=a.z; const Vec on=course::unit(q), e=east(on); Vec f=on*dot(on,z)-z; if(length(f)<1e-7) f=a.y-on*dot(a.y,on); f=course::unit(f);
        spot_.direction=on; spot_.distance=deep; spot_.tilt=std::acos(course::clamp(dot(on,z),-1,1)); spot_.heading=std::atan2(dot(f,e),dot(f,cross(on,e)));
        // By the height too: along a flat look the point is far while the ground is near, and there the whole camera must not go round the body after it.
        if(s>b.radius*kNear*2 && r-b.radius>b.radius*kNear) land(w);
    }
    /// Back to the foot on the ground: the same picture, and whatever had been asked for goes on.
    void land(const Worlds& w) {
        const Climb c=climb_; const auto then=then_; const double v=speed_, p0=push_[0], p1=push_[1]; const int goal=goal_; const bool aimed=aimed_, day=toDay_; const Grip g=grip_; near_=false;
        // On the way down to ground that has come lower the camera does not stop: its foot is there already, and the rest of the height goes as settling() takes it.
        const double low=std::isnan(w.see(on_,eye_,ray_)) ? std::max(under(w)-floor_,-(view_.altitude-std::min(view_.altitude,.012))) : 0, left=low<-.03*length(point_-eye_) ? low : 0, high=std::max(view_.altitude+left,.005);
        if(left) { const Axes a=w.anchor(on_).axes; const Vec eye=a.in(view_.eye); take(w,on_,eye+course::unit(eye)*left,{a.in(view_.axes.x),a.in(view_.axes.y),a.in(view_.axes.z)}); sink_=-left; sunk_=.5; compose(w,w.anchor(on_),0); } else back(w);
        climb_=c; then_=then; speed_=v; push_[0]=p0; push_[1]=p1; goal_=goal; aimed_=aimed; toDay_=day; grip_=g; margin_=1; keep_=high;
    }
    /// Among the planets of a star no point is held closer than this, metres.
    static constexpr double kVoid=1e9;
    /// On to the body from among its planets: the eye and the look stay, only the depth is that of the body now; then everything shrinks around its middle.
    void beside(const Anchor& b) {
        const Vec eye=b.axes.in(view_.eye), ahead=b.axes.in(view_.axes.z)*-1; const double deep=-dot(eye,ahead); if(!(deep>0)) return;
        spot_.distance=deep; aside_=eye+ahead*deep; climb_={}; if(overview_) { overview_=false; slack_=0; } grip_=Beside;
    }
    static double clamp_(double d) { return course::clamp(d*.002,.01,3000); }
    /// The camera moves so that the held point is under the pointer again.
    void pin(const Worlds& w, const Anchor& b) {
        if(view_.body!=on_) return;
        if(grip_==Loose && free_) {
            if(overview_) return;
            const Vec eye=b.axes.in(view_.eye), d=look(b), ahead=b.axes.in(view_.axes.z)*-1, to=point_-d*(dot(point_-eye,ahead)/dot(d,ahead)); aside_=aside_+to-eye; compose(w,b,0); return;
        }
        if(grip_!=Ground) return;
        const double R=length(point_); const Vec to=point_*(1/R);
        for(int k=0;k<4;++k) {
            const Vec eye=b.axes.in(view_.eye), d=look(b); const double t=ball(eye,d,R); if(t<=0) { grip_=Nothing; return; }      // the disc has become smaller than the way to the pointer
            const Vec from=course::unit(eye+d*t), c=cross(from,to); const double sn=length(c), a=std::atan2(sn,dot(from,to)); if(a*R<1e-5*t || sn<1e-15) return;
            // The whole camera goes round the middle of the body: heading and all, or beside a pole north would turn it.
            const Vec axis=c*(1/sn); const double by=std::min(a,.2); const Vec n=course::unit(course::rotate(spot_.direction,axis,by)), g=course::rotate(forward(),axis,by), e=east(n);
            spot_.direction=n; spot_.heading=std::atan2(dot(g,e),dot(g,cross(n,e))); compose(w,b,0);
        }
    }
    /// The foot goes over the body, t in radii; the eyes keep their side.
    void move(Vec t) {
        const double l=length(t); if(!(l>0)) return;
        const Vec up=spot_.direction, axis=cross(up,t*(1/l)), n=course::unit(course::rotate(up,axis,std::min(l,.1))), g=course::rotate(forward(),axis,std::min(l,.1)), e=east(n);
        spot_.direction=n; spot_.heading=std::atan2(dot(g,e),dot(g,cross(n,e)));
    }
    double airy(double height) const { return level_>0 ? 1-course::smooth(level_,level_*5,height) : 0; }        // from high above the planet comes back into the picture

    // ---- from place to place on one body
    void glide(const Worlds& w, Spot to) {
        using namespace course;
        const Anchor b=w.anchor(on_); radius_=b.radius; far_=overview(b); climb_={}; turning_=toDay_=aimed_=near_=by_=false; grip_=None; speed_=pull_=0;      // what the pointer held is let go, or the picture would hang on it for a second and then leap
        to.distance=to.whole ? far_ : std::max(to.distance,b.closest); to.direction=unit(to.direction);
        Glide g; g.on=true; g.from=spot_; g.to=to; const Vec c=cross(spot_.direction,to.direction); const double sn=length(c);
        g.arc=std::atan2(sn,dot(spot_.direction,to.direction)); g.axis=sn>1e-12 ? c*(1/sn) : east(spot_.direction);
        g.path=Path(spot_.distance,to.distance,g.arc*radius_,false); g.seconds=clamp(.9+g.path.length*kRho*.13,1.2,1.9);      // two seconds after the choice the place fills the picture; its ground is asked for meanwhile (Ground::scout)
        glide_=g; placed_=true; overview_=false; slack_=0;
    }
    void slide(double dt) {
        using namespace course;
        Glide& g=glide_; const double S=g.path.length; const double h=S*1e-3, swing=g.path.across>0 && h>0 ? g.arc*(g.path.at(std::min(g.s+h,S)).done-g.path.at(std::max(g.s-h,0.)).done)/(g.path.across*2*h) : 0;
        // What is left of the way is spread over the time the place still needs. The speed changes little by little, whatever the guess does, and is full again once it is there.
        g.t+=dt; const double fast=S/g.seconds*1.2, wait=g.to.whole ? 0 : std::min(due_,kLinger-g.t), held=wait>0 ? std::min(fast,(S-g.s)/(wait+g.seconds*.25)) : fast;
        g.slow=g.slow>0 ? g.slow+(held-g.slow)*(1-std::exp(-dt*(held>g.slow ? 3 : 5))) : held;
        pace(g.s,g.v,S,std::min(g.slow,2.4/std::max(swing,1e-9)),g.seconds,dt);       // from high above the body itself must not spin past
        const double k=S>1e-9 ? clamp(g.s/S,0,1) : (g.s=S,1.); const auto p=g.path.at(g.s);
        spot_.direction=unit(rotate(g.from.direction,g.axis,g.arc*(g.path.across>0 ? clamp(p.done/g.path.across,0,1) : k)));
        spot_.distance=p.distance; const double e=smooth(0,1,k), flat=1-smooth(std::log(far_*.02),std::log(far_*.6),std::log(spot_.distance));
        const double floor=mix(1-smooth(std::log(far_*.02),std::log(far_*.6),std::log(g.from.distance)),1-smooth(std::log(far_*.02),std::log(far_*.6),std::log(g.to.distance)),e);
        spot_.tilt=mix(g.from.tilt,g.to.tilt,e)*(floor>1e-3 ? std::min(1.,flat/floor) : 1); // The view goes along the great circle and turns by what is left at its end: counted from the north it would spin near a pole.
        const auto bearing=[](Vec up, double h) { const Vec q=east(up); return cross(up,q)*std::cos(h)+q*std::sin(h); };
        const Vec end=rotate(bearing(g.from.direction,g.from.heading),g.axis,g.arc), want=bearing(g.to.direction,g.to.heading); const double turn=std::atan2(dot(cross(want,end),g.to.direction),dot(want,end));
        const Vec on=spot_.direction, f=rotate(bearing(g.from.direction,g.from.heading),g.axis,g.arc*(g.path.across>0 ? clamp(p.done/g.path.across,0,1) : k)), way=rotate(f,on,-turn*e), q=east(on);
        spot_.heading=std::atan2(dot(way,q),dot(way,cross(on,q)));
        if(S-g.s<1e-6) { const Spot to=g.to; glide_={}; spot_=to; spot_.whole=false; overview_=to.whole || atOverview(); if(to.whole) slack_=std::log(spot_.distance/far_); }
    }
    /// Speeds up gently, brakes in time, and creeps in at the end.
    static void pace(double& s, double& v, double end, double fast, double seconds, double dt) {
        const double left=std::max(0.,end-s), want=std::max({std::min({fast,std::sqrt(2*left*fast/(seconds*.3)),left*7}),end>s ? .02 : 0.});
        v+=(want-v)*std::min(1.,dt*(want>v ? 4.5 : 14)); s=std::min(std::max(end,s),s+v*dt); if(end-s<.004) s=end;
    }

    // ---- from body to body
    static constexpr double kVoyage=3;      // seconds from world to world inside one system, whatever lies between them; one whose ground is not ready is waited for on the way (ready())
    void depart(const Worlds& w, int to) {
        using namespace course;
        // The eye as it is now, whatever it was doing: the point it looks at goes on from the same place.
        Trip t; t.on=true; t.from=view_.body; t.to=to; t.v=trip_.on ? trip_.v : 0; t.aside=std::max(shift_,0.);
        const Axes look=view_.axes; t.q=quat(look); t.distance=view_.focus; t.off=view_.eye-look.z*t.distance;
        const Anchor a=w.anchor(t.from), b=w.anchor(to); const Vec u=w.apart(t.from,to); const double far=length(u);
        const auto of=[&](int i, const Anchor& q) { return q.host>=0 ? q.host : i; };
        const bool high=view_.galaxy>.01; t.abroad=far>.05*kLy && !high && of(t.from,a)!=of(to,b) && (a.system<0 || a.system!=b.system);     // from star to star of one cluster: straight
        if(high) t.mid=t.q;             // already above the Galaxy: only down
        else if(t.abroad) t.mid=looking(kGalaxyPole-kGalaxyCentre*.62,kGalaxyCentre);
        else {
            const auto level=[](Vec v) { return unit(v-kNorth*dot(v,kNorth)); };
            const Vec along=level(u), half=u*.5-a.star; const int ha=a.host>=0 ? a.host : t.from, hb=b.host>=0 ? b.host : to;     // half: from the star
            const Vec out=length(half)<6e13 && length(a.star)>0 && length(b.star)>0 ? level(half) : cross(kNorth,along);
            Vec back=unit(along*-.35+out)+kNorth*.36;           // behind the flight and outside of it: the star stays in sight
            if(ha==hb) { const Vec o=u*.5+w.apart(ha,t.from); if(length(o)>far*.05) back=unit(o)+kNorth*.3; }      // among the moons the planet stays behind them
            t.mid=far>0 ? looking(back,kNorth) : t.q;
        }
        if(nearby(w,to)) {       // no turn to the poles of the sky on the way, and the ground it starts from turns with its body
            t.low=true; t.off=a.axes.in(t.off); t.mid=slerp(t.q,quat(stand(b,meeting(w,to,b)).second),.5);
        }
        t.wide=wide(w,to); t.end=t.wide ? then_->distance : 0; trip_=t; route(w); const double way=trip_.path.length*kRho, easy=clamp(1.6+way*.17,2.2,7.5);
        // Never so fast that the picture jumps: a craft far away takes longer.
        trip_.seconds=t.abroad ? (trip_.path.top>std::log(3*kTop/t.distance)/kRho ? 14 : 8) : std::min(easy,std::max(kVoyage,way/7)); trip_.brisk=t.abroad ? 1 : easy/trip_.seconds;
        // Between two galaxies the eye is far out from the start: nearly all of the way is the slow middle of travel(), as long as 9.4 steps of the scale more. No longer than from a world.
        if(t.abroad && trip_.seconds>8) trip_.seconds*=std::min(1.,way/(way+9.4)*(1+9.4/60));
        spot_=meeting(w,to,b); overview_=!t.wide; if(t.wide) { spot_=*then_; spot_.direction=course::unit(spot_.direction); then_.reset(); } slack_=0; climb_={}; glide_={}; turning_=toDay_=aimed_=free_=near_=false; aside_={}; speed_=0;
    }
    Vec line_;                  // from the point looked at when it began to the destination
    Vec origin(const Worlds& w) const { return trip_.low ? w.anchor(trip_.from).axes.out(trip_.off) : trip_.off; }
    void route(const Worlds& w) {       // bodies move while the camera flies: the way is laid anew each frame, the same share of it is behind
        line_=w.apart(trip_.from,trip_.to)-origin(w); const Anchor b=w.anchor(trip_.to);
        const double k=trip_.path.length>0 ? trip_.s/trip_.path.length : 0; trip_.path=course::Path(trip_.distance,(trip_.wide ? trip_.end : overview(b))+b.radius,length(line_),trip_.abroad); trip_.s=k*trip_.path.length;
    }
    /// A flat picture draws a ball at its edge out into an egg: the larger the disc, the closer to the axis the camera keeps it.
    void upright(const Worlds& w, View& v, double k, double dt) {
        using namespace course;
        const Vec d=v.from(w,trip_.to)*-1; const double l=length(d); Vec aim; if(l<=0) return;
        const Vec to{dot(d,v.axes.x)/l,dot(d,v.axes.y)/l,dot(d,v.axes.z)/l}, side=cross({0,0,-1},to); const double s=length(side), a=std::atan2(s,-to.z);
        const double large=smooth(std::log(.001),std::log(.008),std::log(w.anchor(trip_.to).radius/l));
        if(s>1e-9) aim=side*(std::max(0.,a-.28)*(1-smooth(1.1,2.,a))*large/s);      // one that is passed by is left alone
        Vec go=(aim-trip_.lean)*std::min(1.,dt*9); const double fast=length(go), most=1.3*trip_.brisk*dt; if(fast>most) go=go*(most/fast);
        trip_.lean=trip_.lean+go; const Vec by=trip_.lean*(1-smooth(.93,1,k)); const double turn=length(by); if(turn<1e-9) return;
        const Vec axis=(v.axes.x*by.x+v.axes.y*by.y+v.axes.z*by.z)*(1/turn);
        for(Vec* x:{&v.axes.x,&v.axes.y,&v.axes.z}) *x=*x*std::cos(turn)+cross(axis,*x)*std::sin(turn)+axis*(dot(axis,*x)*(1-std::cos(turn)));
    }
    void lead(const Worlds& w) {
        using namespace course;
        const Anchor A=w.anchor(led_.from), B=w.anchor(led_.to); const auto [fa,la]=stand(A,led_.a); const auto [fb,lb]=stand(B,led_.b);
        const Vec line=w.apart(led_.from,led_.to)+fb-fa, d=unit(line); const Path path(led_.a.distance,led_.b.distance,length(line),false); const auto p=path.at(led_.k*path.length);
        const bool near=p.done<p.rest; const Axes look=axes(slerp(quat(la),quat(lb),smooth(.12,.88,led_.k)));
        View v; v.body=near ? led_.from : led_.to; v.focus=p.distance; v.eye=(near ? fa+d*p.done : fb-d*p.rest)+look.z*p.distance; v.axes=look;
        v.altitude=length(v.eye)-(near ? A : B).radius; v.galaxy=smooth(-4.6,-1.4,std::log(p.distance/kTop)); shift_=1; lens(v); view_=v; seenOn_=-1;
    }
    void travel(const Worlds& w, double dt) {
        using namespace course;
        route(w); Trip& t=trip_; const double S=t.path.length;
        const double slow=t.abroad ? 1-.86*std::exp(-std::pow((t.s-t.path.top)*kRho/1.7,2)) : 1, fast=S/t.seconds*1.2*slow;
        // A world that is not ready is flown to more slowly: ever slower up to four and a half times its overview, where it is a small ball, and creeping from there. It never
        // stops, and goes on at full speed as soon as the world is there.
        t.free+=((ready_ ? 1 : 0)-t.free)*std::min(1.,dt*(ready_ ? 5 : 3));
        const double held=std::min(fast,std::max((std::max(S*.5,S-1.5/kRho)-t.s)/(t.seconds*.8),.12/kRho));
        pace(t.s,t.v,S,held+(fast-held)*t.free,t.seconds,dt);
        const double k=S>0 ? clamp(t.s/S,0,1) : 1, g=smooth(.06,.94,k); const auto p=t.path.at(t.s); const Anchor b=w.anchor(t.to);
        // The destination turns under the camera: its side is taken anew, so the landing is exactly the overview.
        Quat e=quat(stand(b,spot_).second); if(t.merge<1) { t.merge=std::min(1.,t.merge+dt); e=slerp(t.was,e,smooth(0,1,t.merge)); }
        const Quat q=t.abroad ? slerp(slerp(t.q,t.mid,smooth(0,.4,k)),e,smooth(.6,1,k)) : slerp(slerp(slerp(t.q,t.mid,g),t.mid,g),slerp(t.mid,slerp(t.mid,e,g),g),g);
        const Axes look=axes(q); double out=t.abroad ? smooth(-4.5,-.7,std::log(p.distance/kTop)) : 0;
        if(t.abroad) {      // only the end that belongs to the Galaxy goes by way of its middle
            const double share=t.path.across>0 ? p.done/t.path.across : 1; const auto ours=[&](int i) { return length(w.place(i))<1.5*kTop ? 1. : 0.; };
            out*=ours(t.from)*(1-share)+ours(t.to)*share;
        }
        const bool near=p.done<p.rest; const Vec d=unit(line_); Vec f=near ? origin(w)+d*p.done : d*-p.rest;
        const int base=near ? t.from : t.to;
        if(out>0) f=mix(f,kGalaxyCentre*(kHub*kKpc*.92)-w.place(base),out);
        View v; v.body=base; v.focus=p.distance; v.eye=f+look.z*p.distance;
        for(const int i:{t.to,b.host,t.from,w.anchor(t.from).host}) if(i>=0) {       // never through a body
            const Anchor o=w.anchor(i);
            const Vec c=w.apart(base,i), r=v.eye-c; const double l=length(r), min=t.low && !o.craft ? o.radius+w.ground(i,o.axes.in(l>0 ? r*(1/l) : Vec{0,1,0}),30)+4 : o.radius*1.02;
            if(l<min && !(i==t.to && k>=1)) { v.eye=c+(l>0 ? r*(min/l) : Vec{0,min,0}); t.shoved=!t.low; }
        }
        if(t.shoved && !t.abroad) {     // the straight way leads through a body, and past its middle the nearest side is all at once the other one: the eye goes round and catches up
            const Vec was=view_.eye+w.apart(base,view_.body), by=v.eye-was; const double most=.2*p.distance*std::min(2.,dt*60), l=length(by);
            if(l<=most) { if(length(v.eye-(f+look.z*p.distance))<=0) t.shoved=false; }
            else {
                v.eye=was+by*(most/l);
                for(const int i:{t.to,b.host,t.from,w.anchor(t.from).host}) if(i>=0) { const Vec c=w.apart(base,i), r=v.eye-c; const double d=length(r), min=w.anchor(i).radius*1.02; if(d<min && d>0) v.eye=c+r*(min/d); }
            }
        }
        v.altitude=length(v.eye)-w.anchor(base).radius; v.galaxy=smooth(-4.6,-1.4,std::log(p.distance/kTop));
        v.between=smooth(.03,.12,k)*(1-smooth(.88,.97,k)); t.aside+=(1-t.aside)*std::min(1.,dt*4); shift_=t.aside; v.axes=look; upright(w,v,k,dt); lens(v); view_=v; seenOn_=-1;
        if(t.s>=S) {
            const bool stays=t.wide; on_=t.to; trip_={}; led_={}; by_=false; radius_=b.radius; far_=overview(b); ground_=sink_=0; overview_=!stays; if(!stays) spot_.distance=far_;
            if(then_) { const Spot at=*then_; then_.reset(); glide(w,at); }
        }
    }

    // ---- the picture
    /// Over a body: the point it stands on and the camera, in space.
    std::pair<Vec,Axes> stand(const Anchor& b, const Spot& s, double ground=0) const {
        const Vec up=s.direction, e=east(up), f=course::unit(cross(up,e)*std::cos(s.heading)+e*std::sin(s.heading));
        const Vec z=course::unit(up*std::cos(s.tilt)-f*std::sin(s.tilt)), x=course::unit(cross(f,up));
        return {b.axes.out(up*(b.radius+ground)),{b.axes.out(x),b.axes.out(cross(z,x)),b.axes.out(z)}};
    }
    /// How much of the ground's height the foot takes part in, 0..1: from afar the camera goes by the ball.
    double footed(const Anchor& b) const { return free_ ? 0 : 1-course::smooth(std::log(b.radius*.02),std::log(b.radius*.5),std::log(spot_.distance)); }
    double fine() const { return course::clamp(spot_.distance*.002,.01,3000); }
    /// The foot comes down by the same share a second, as a wheel would bring it: from 190 km to the ground in some four seconds.
    void settling(double dt) { if(!(sink_>0)) return; sunk_+=dt; sink_*=std::exp(-2.6*course::smooth(0,.5,sunk_)*dt); if(sink_<.01) sink_=0; }
    void compose(const Worlds& w, const Anchor& b, double dt) {
        using namespace course;
        gap_=std::min(1.,gap_+dt/gapTime_); margin_=std::min(1.,margin_+dt*.6); const double left=1-smooth(0,1,gap_);
        const double near=footed(b), fine=this->fine(), g=near>0 ? (fresh_ ? w.ground(on_,spot_.direction,fine) : w.beneath(on_,spot_.direction*(b.radius+ground_+std::max(spot_.distance*.5,2.)),fine))*near : 0;
        ground_=fresh_ ? g : ground_+(g-ground_)*(1-std::exp(-dt*(spot_.distance<100 ? 14 : 8)));
        settling(dt);
        const auto [base,look]=stand(b,spot_,ground_+sink_); View v; v.body=on_; v.focus=spot_.distance+(near>0 ? 0 : b.radius); v.eye=base+look.z*spot_.distance; if(left>0) v.eye=v.eye+b.axes.out(gapWay_)*left;
        if(free_) { v.eye=b.axes.out(aside_)+look.z*spot_.distance; if(left>0) v.eye=v.eye+b.axes.out(gapWay_)*left; }
        // A craft is looked at in its middle, not at the top of the ball around it; close up the camera goes over its skin.
        else if(b.craft) v.eye=v.eye-b.axes.out(spot_.direction)*(b.radius*smooth(std::log(b.radius*.6),std::log(b.radius*3),std::log(spot_.distance)));
        double r=length(v.eye); v.altitude=r-b.radius;
        if(near>0 && !b.craft) {           // the slope behind the camera may be higher than the ground it looks at
            const Vec d=v.eye*(1/r); const double e=w.beneath(on_,b.axes.in(v.eye),clamp(spot_.distance*.01,.02,3000)), m=std::max(std::min(clamp(spot_.distance*.12,.012,60),keep_)*margin_,.005);
            if(v.altitude<e+m) { v.eye=d*(b.radius+e+m); v.altitude=e+m; }
            v.altitude-=e; keep_=std::max(keep_,v.altitude);
        }
        v.focus=near>0 || free_ ? spot_.distance : spot_.distance+b.radius;
        const double to=overview_ || leads_ ? 1 : smooth(std::log(far_*.12),std::log(far_*.6),std::log(spot_.distance));
        shift_=shift_<0 ? to : shift_+(to-shift_)*(1-std::exp((slow_ ? -2.5 : -7.5)*dt)); if(slow_ && !leads_ && std::fabs(to-shift_)<1e-3) slow_=false; v.axes=look;
        air_=level_>0 ? w.height(on_,spot_.distance,spot_.tilt) : 1e30;
        if(const double a=gaze_*airy(air_);a!=0) { v.axes.y=rotate(look.y,look.x,a); v.axes.z=rotate(look.z,look.x,a); } else if(!sail_[0] || overview_) gaze_=0;
        if(left>0) { const Axes g=axes(slerp(Quat{},gapTurn_,left)), l=v.axes; v.axes={l.out(g.x),l.out(g.y),l.out(g.z)}; }
        lens(v); view_=v; seen_=b.axes; seenOn_=on_; mark(w,b);
    }
    void lens(View& v) const { v.lens[0]=(have_[0]-.5)*2*shift_; v.lens[1]=(.5-have_[1])*2*shift_; }
};

/// Space.h as the camera sees it: set the date and the ground, add the craft where they are known.
class SpaceWorlds : public Worlds {
public:
    explicit SpaceWorlds(const Space& s) : space(s) {}
    Anchor anchor(int i) const override {
        const world::Body& b=space.bodies[std::size_t(i)]; Anchor a;
        a.axes=space.axes(i,date); a.radius=b.radius; a.system=space.root(i); a.craft=b.look==world::Body::Point;
        a.rings[0]=b.rings[0]; a.rings[1]=b.rings[1]; a.fit=b.fit>0 ? b.fit : b.stands ? 24 : std::max(1.,b.rings[1]/b.radius);     // a block is come to over the field of its neighbours
        a.closest=a.craft ? b.radius*.02 : .012; if(world::Space::shines(b)) { a.span=1.2e13; a.bare=b.id!="sun"; if(a.bare) a.reach=2.4*space.breadth(i); }
        if(b.parent>=0 && !world::Space::shines(space.bodies[std::size_t(b.parent)])) a.host=b.parent;
        if(b.look==world::Body::Hole) {
            // The hole is met low over its gas, a quiet one with the brightest part of the Milky Way behind it to bend.
            a.closest=b.radius*.5; a.gas=b.radius*a.fit; a.side=b.fit<5 ? course::rotate(a.axes.in(course::kGalaxyCentre)*-1,{0,1,0},.1) : course::unit(Vec{.55,.2,.8});
        }
        // A cluster or a nebula is met as it is known from here, and the wheel leads to whatever in it the pointer is at.
        if(b.look==world::Body::Place) { a.closest=b.radius*.5; a.gas=b.radius*a.fit; a.side=course::unit(a.axes.in(space.place(i,date)*-1)); }
        if(b.look==world::Body::Neutron) { a.closest=3; a.side=course::unit(Vec{.8,.42,.45}); }      // a little above the equator: both beams and the arches of the field are in the picture
        if(b.look==world::Body::Star && b.fit>1.5) a.side=course::unit(Vec{.60,.40,.69});      // a close pair whole, a little from above: the stream and the disc are open
        int star=i; while(star>=0 && !world::Space::shines(space.bodies[std::size_t(star)])) star=space.bodies[std::size_t(star)].parent;
        if(star>=0 && star!=i) a.star=space.from(i,star,date);
        return a;
    }
    Vec apart(int a, int b) const override { return space.from(a,b,date); }
    Vec place(int i) const override { return space.place(i,date); }
    const Space& space;
    double date=2451545;
};

} // namespace genesis::world
