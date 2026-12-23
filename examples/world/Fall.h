#pragma once
// The camera falls into a black hole that does not turn, or hangs over its edge on an engine. Only numbers, no renderer and no page.
//
//   Fall fall;  fall.start(body, radius, eye, axes, lens, false);     // radius of the horizon, m; eye and axes as in View; true: hang here instead
//   fall.push(ahead); fall.look(dx,dy); fall.release(); fall.hang();
//   each frame:  if (fall.on() && !fall.step(dt)) ...over, back to the overview;   fall.view() -> View;  fall.r(), fall.v() -> Holes.h
//
// Lengths in M = GM/c2, times in GM/c3, speeds in c: the horizon is at r=2. The way is radial. v is the speed outwards against
// free fall from rest far away, the "river" of Painleve and Gullstrand: it means the same outside and inside. b=sqrt(2/r) is the
// speed of the river, n=atanh(v), a the push of the engine that the traveller feels:
//   dr/dt = sinh n - b cosh n      dn/dt = a - sinh n b/(2r)      E = cosh n - b sinh n, kept while a=0
// Two readings of the Earth's clock. earth() is the time that passes there, by the time t of an observer who rests far away:
// dt = E/(1-2/r) of the traveller's, 1/sqrt(1-2/r) for one who hangs, without bound at the horizon, and inside there is no such time.
// far() is the picture in a telescope: light that comes straight down brings the hands, rate e^n/(1+b). For one who hangs both
// go alike; for one who falls the light is late, half pace at the horizon. What light brings is v=t+r*, r*=r+2 ln(r/2-1).
//
// The clocks are for reading: from the first moment a second of the traveller is a second of the page, and the Earth's goes pace()
// times that, true for the place he is at. Only the way is shortened: hours of it are shown quicker, tempo() times, below 3.1 M and
// standing at the true pace. The fall into a hole much heavier or lighter than Sagittarius A* keeps a tempo of its own.
// Beside the horizon a wall of the Earth's years stands: at the height h over it, measured by a ruler, the Earth goes 4M/h times
// faster. There r-2 drowns in rounding, so the place is kept as x_, the logarithm of that number.
// What is inside nobody has seen. By default the picture there is a drawing: the sky closes into a circle and the circle into a point,
// as for one who speeds up without end at the horizon. known(true) shows what the formulas of a hole at rest give instead.
#include "Course.h"
#include "Hole.h"

namespace genesis::world {

namespace fall {
inline constexpr double kLight=299792458, kSun=1.98841e30, kGravity=6.6743e-11, kG=9.80665;
/// What breaks where the stretch, 1/s2, passes this: a person at ten g between head and feet two metres apart; a bar of
/// aluminium ten metres long at 300 MPa, 8 s/(density length2).
inline constexpr double kPerson=10*kG/2, kCraft=8*3e8/(2700*100.);
inline double river(double r) { return std::sqrt(2/r); }
inline double seconds(double kilograms) { return kGravity*kilograms/(kLight*kLight*kLight); }     // GM/c3
/// The stretch along the way and its place, for GM/c3 of that many seconds.
inline double tide(double r, double unit) { return 2/(r*r*r*unit*unit); }
inline double breaks(double stretch, double unit) { return std::cbrt(2/(stretch*unit*unit)); }
/// What the engine gives to one who hangs still, c2/M.
inline double weight(double r) { return 1/(r*r*std::sqrt(1-2/r)); }
inline double still(double r) { return std::atanh(river(r)); }
inline double energy(double r, double n) { return std::cosh(n)-river(r)*std::sinh(n); }
/// r*: how much the light from far away is late here.
inline double late(double r) { return r+2*std::log(r/2-1); }
/// To the centre with the engine off, falling already.
inline double left(double r, double e) {
    const double top=std::sqrt(r), k=e*e-1; constexpr int N=400; double sum=0;
    for(int i=0;i<N;++i) { const double q=(i+.5)/N, x=top*(1-q*q); sum+=2*x*x/std::sqrt(std::max(k*x*x+2,1e-12))*2*q*top/N; }
    return sum;
}
} // namespace fall

class Fall {
public:
    static constexpr double kFast=600;                  // so many times faster goes the Earth where the picture stops coming nearer: Hole.h ends there
    static constexpr double kNear=200;                  // from here down the place is kept as the logarithm
    static constexpr double kYear=31557600, kRest=10*kYear, kDeepest=100*kYear;     // where the button lets it down to and where the hand may
    static constexpr double kHold=17;                   // s of the page it stands there before it falls by itself
    static constexpr double kShut=13;                   // s of the page for the sky to close inside
    static constexpr double kClosest=2/(1-1/(kFast*kFast)), kEnd=.01;   // where it still can hang; where the picture ends if nothing broke before
    static constexpr double kPower=16, kInside=2;       // of the engine outside and inside, c2/M
    static constexpr double kShow=28;                   // s: how long the way from the horizon to the centre lasts for a hole that is too quick or too slow

    bool on() const { return on_; }
    int body() const { return body_; }

    void start(int body, double radius, Vec eye, Axes axes, const double lens[2], bool hang) {
        const bool known=known_; *this=Fall{}; known_=known; on_=true; body_=body; unit_=radius/2/fall::kLight; up_=course::unit(eye);
        r_=std::max(length(eye)/metres(),kClosest); n_=fall::still(r_); hang_=true; sink_=hang; q_=course::quat(axes); lens_[0]=lens[0]; lens_[1]=lens[1]; sight_=n_*(known_ ? 1 : course::smooth(2.4,9,r_));
        tempo_=want(); if(!hang) release();
    }
    /// The whole way: down to the edge, there kHold seconds while centuries pass on the Earth, then in. hang() stays for good, a push too.
    void tour(int body, double radius, Vec eye, Axes axes, const double lens[2]) { start(body,radius,eye,axes,lens,true); tour_=true; }
    bool touring() const { return tour_; }
    /// s until it falls by itself; -1: it will not, or is still on the way.
    double wait() const { return tour_ && hang_ && !sink_ ? std::max(kHold-held_,0.) : -1; }
    void leave() { on_=false; }
    /// True: the calculated view inside the horizon in place of the drawn one.
    void known(bool yes) { known_=yes; }
    /// The engine is off; from afar it first brings the camera to the speed of a fall from infinity.
    void release() { if(!hang_) return; hang_=sink_=tour_=false; join_=r_>6;
        // Lower than the picture shows the horizon is passed at once, and from rest E=0: as far inside as it was outside.
        if(x_>std::log(kFast)) { r_=4-kClosest; n_=std::atanh(std::sqrt(r_/2)); if(!known_) close(); } else n_=fall::still(r_);
        x_=0;
    }
    /// The engine brakes until the camera hangs, then lets it down to the edge, where the clocks part most; a push stops that. False: too late.
    bool hang() { if(!hang_ && r_<=kClosest) return false; if(!hang_) brake_=true; sink_=true; hand_=tour_=false; return true; }
    /// -1..1, a key or a stick held this frame: down or up. Hanging it moves, falling it brakes, inside it only changes how long is left, up to pi GM/c3 from the horizon.
    void push(double ahead) { push_=course::clamp(push_+ahead,-1,1); }
    void look(double dx, double dy) { if(shut()) return; hand_=true; turn({0,1,0},-dx*.0032); turn({1,0,0},dy*.0032); }
    /// The head goes by itself again: down to the hole, to the ring around the waist inside, up to the sky over the edge.
    void gaze() { hand_=false; }

    /// False when it is over and dark: back to the overview.
    bool step(double dt) {
        // A phone may draw two frames a second: the clock on the panel says true time, so nothing of it is dropped but a pause.
        const double all=course::clamp(dt,0,1), hand=std::exchange(push_,0); const int n=std::max(1,int(std::ceil(all/.05-1e-9)));
        for(int i=0;i<n;++i) if(!part(all/n,hand)) return false;
        return true;
    }

    // ---- where and how fast: what the sky is drawn from
    double r() const { return r_; }
    double v() const { return std::tanh(n_); }
    /// The same for the eye of the picture: inside it stays at the horizon while the sky closes.
    /// For one who hangs the sky shrinks to a spot before the horizon, and nothing would be left to close. So the picture is that of one who
    /// falls past the same place, open sky over the black; known(true) shows the hanging one's own, through a lens.
    double seenR() const { return shut() ? rim_ : r_; }
    double seenV() const { return shut() ? std::tanh(from_+std::max(0.,7.25-from_)*shutting()) : std::tanh(sight_); }
    bool shut() const { return shut_>0; }
    /// Seconds of the gas in one of the page. At the edge it would be a blur of years, so there it goes no faster than at kFast.
    double gas() const { return std::min(tempo_*rate(),kFast*base()); }
    View view() const {
        View o; o.body=body_; o.eye=up_*(seenR()*metres()); o.axes=course::axes(q_); o.lens[0]=lens_[0]; o.lens[1]=lens_[1]; o.altitude=(r_-2)*metres(); o.focus=std::max(std::fabs(o.altitude),metres()*.01); return o;
    }
    /// 0..1: the sky inside is wider than the lens over the ground.
    double wide() const { return course::smooth(6,1.6,seenR()); }
    double fov() const { return (.62+.30*wide())/zoom_; }                       // rad, the height of the picture
    /// With known(true) the whole sky at the edge is a spot of half a degree: the lens draws it nearer, to fill the picture. A drag puts it back.
    /// Nearer to the edge the spot looks the same and only gets smaller, by as much as the Earth goes faster.
    double zoom() const { return zoom_*(zoom_>1.5 ? std::max(1.,std::exp(x_)/kFast) : 1); }
    double dark() const { return dark_; }

    // ---- what the page shows
    bool hanging() const { return hang_; }
    bool sinking() const { return hang_ && sink_; }
    bool braking() const { return brake_ || (!hang_ && stroke_<0); }
    bool inside() const { return r_<=2; }
    double own() const { return own_*unit_; }                                   // s since the start by the traveller's clock
    bool running() const { return run_; }                                       // false: the way in, shown quicker
    double earth() const { return earth_*unit_; }                               // what has passed on the Earth; stands still inside
    double pace() const { return x_>0 ? std::exp(x_)*std::cosh(n_-fall::still(r_)) : r_>2 ? fall::energy(r_,n_)/(1-2/r_) : 0; }     // and in one second of the traveller; 0: no common time
    double far() const { return far_*unit_; }                                   // the Earth's clock as it is seen
    double rate() const { return x_>0 ? std::exp(x_+n_-fall::still(r_)) : std::exp(n_)/(1+fall::river(r_)); }
    double tempo() const { return tempo_; }                                     // seconds of the traveller in one of the page
    double felt() const { return (hang_ ? x_>0 ? std::exp(x_)/4 : fall::weight(r_) : std::fabs(felt_))*fall::kLight/unit_; }   // m/s2
    double tide() const { return fall::tide(r_,unit_); }                        // 1/s2
    double left() const { return hang_ || fall::energy(r_,n_)<-1e9 || down()>=0 ? -1 : fall::left(r_,fall::energy(r_,n_))*unit_; }     // s, engine off; -1: not falling
    double metres() const { return unit_*fall::kLight; }                        // of one M
    /// m down to the horizon by a ruler of those who stand along the way.
    double height() const { return r_<=2 ? 0 : (x_>0 ? 4*std::exp(-x_) : std::sqrt(r_*(r_-2))+2*std::log((std::sqrt(r_)+std::sqrt(r_-2))/std::sqrt(2.)))*metres(); }
    /// Where a person and a craft are torn, in M; above 2 it happens before the horizon.
    double person() const { return fall::breaks(fall::kPerson,unit_); }
    double craft() const { return fall::breaks(fall::kCraft,unit_); }

private:
    bool on_=false, hang_=false, brake_=false, sink_=false, join_=false, hand_=false, known_=false, run_=false, tour_=false;
    int body_=-1;
    double unit_=1, r_=10, n_=0, own_=0, far_=0, earth_=0, tempo_=1, push_=0, stroke_=0, felt_=0, dark_=0, rest_=0, spin_=0, zoom_=1, x_=0, held_=0, sight_=0, shut_=0, rim_=2, from_=0, lens_[2]{0,0};
    Vec up_{0,0,1};
    course::Quat q_;

    double down() const { return std::sinh(n_)-fall::river(r_)*std::cosh(n_); }
    double end() const { return std::max(kEnd,std::min(craft(),.05)); }
    /// Near the hole the clock is true where a person can wait for it, 28 s for Sagittarius A*; another hole is brought to the same pace.
    double base() const { const double t=4/3.*unit_; return t>10 && t<90 ? 1 : t/kShow; }
    double want() const {
        if(hang_ && x_>0) return std::max(1.,1.9*4*std::exp(-x_)*unit_);       // no hand is faster than light there, so a heavy hole takes its time
        if(hang_ && stroke_==0) return 1;
        const double out=std::max(r_/3.1,1.);
        return base()*(hang_ ? out*(1+(sink_ ? 45 : 12)*std::fabs(stroke_)) : out*std::sqrt(out)*(1+29*course::smooth(3.1,4.6,r_)));
    }
    /// The drawn end begins, from the sky as it is seen now.
    void close() { shut_=1e-9; rim_=kClosest; from_=sight_; hand_=false; }
    double shutting() const { return std::pow(std::min(shut_/(kShut*.92),1.),1.5); }
    /// Of the lens, so that the whole sky, that far from its middle to its rim, is one and a half pictures high.
    double lens(double sky) const { return std::max(1.,(.62+.30*wide())*.75/std::max(sky,1e-4)); }
    bool part(double dt, double hand) {
        using namespace fall;
        for(double& l:lens_) l*=std::exp(-2*dt);
        if(dark_>=1) { rest_+=dt; return rest_<2 || (on_=false); }
        if(brake_ && r_<=kClosest) brake_=false;
        if(hand!=0) sink_=tour_=false;
        if(tour_ && !sink_ && (held_+=dt)>=kHold) release();
        if(sink_ && std::exp(x_)>=kRest*.999) { sink_=false; stroke_=0; }
        if(sink_ && hang_) hand=1;
        stroke_+=(hand-stroke_)*(1-std::exp(-5*dt)); if(std::fabs(stroke_)<1e-3) stroke_=0;
        tempo_*=std::exp(course::clamp(std::log(want()/tempo_),-3*dt,3*dt));
        if(!hang_ || (x_==0 && stroke_!=0)) tempo_=std::min(tempo_,want());     // a light hole at a pace too quick would be over at once
        double rest=dt*tempo_/unit_; felt_=0; const double own=own_, far=far_, earth=earth_, quick=tempo_;
        if(hang_ && x_>0) edge(dt);
        else if(hang_) hover(rest);
        else {
            if(join_) {        // by the watch of the page: the river is slow there
                const double was=n_; n_*=std::exp(-1.5*dt); if(n_<1e-4 || r_<4) join_=false;
                if(rest>0) felt_=(n_-was)/rest;
            }
            const double a=join_ ? 0 : r_>2 ? (brake_ || stroke_<0 ? kPower*(brake_ ? 1 : -stroke_) : 0) : std::fabs(n_)<3 || n_*stroke_>0 ? -kInside*stroke_ : 0;
            if(!join_) felt_=a;
            while(rest>0 && r_>end()) {
                const double h=std::min({rest,.02*r_*std::sqrt(r_),a!=0 ? .02/std::fabs(a) : 1e9}); roll(h,a); rest-=h;
                if(a>0 && r_>kClosest && n_>=still(r_)) { hang_=true; brake_=false; n_=still(r_); hover(rest); break; }
            }
        }
        if(r_<=2) {
            if(!run_) run_=true;
            if(!known_) { if(!shut()) close(); shut_+=dt; dark_=std::max(dark_,course::smooth(kShut*.9,kShut,shut_)); }
        } else {
            run_=std::fabs(tempo_/(hang_ ? 1 : base())-1)<.02 && !(hang_ && x_==0 && stroke_!=0) && !join_;
        }
        if(own_>own) { own_=own+dt/unit_; far_=far+(far_-far)/quick; earth_=earth+(earth_-earth)/quick; }
        if(known_ && r_<end()*5) dark_=r_<=end()*1.0001 ? 1 : std::max(dark_,1-(r_/end()-1)/4);
        const double seen=known_ || !hang_ ? n_ : n_*course::smooth(2.4,9,r_); sight_=known_ ? n_ : sight_+(seen-sight_)*(1-std::exp(-4*dt));
        steer(dt); return true;
    }
    void roll(double h, double a) {
        struct S { double r, n, w; }; const auto f=[a](S s) { const double b=fall::river(s.r); return S{std::sinh(s.n)-b*std::cosh(s.n),a-std::sinh(s.n)*b/(2*s.r),std::exp(s.n)/(1+b)}; };
        const auto at=[](S s, S d, double k) { return S{std::max(s.r+d.r*k,1e-4),s.n+d.n*k,0}; };
        const S s{r_,n_,0}, k1=f(s), k2=f(at(s,k1,h/2)), k3=f(at(s,k2,h/2)), k4=f(at(s,k3,h));
        const double seen=(k1.w+2*k2.w+2*k3.w+k4.w)*h/6;
        r_=std::max(r_+(k1.r+2*k2.r+2*k3.r+k4.r)*h/6,end()); if(r_>2) earth_+=seen-fall::late(r_)+fall::late(s.r); n_+=(k1.n+2*k2.n+2*k3.n+k4.n)*h/6; far_+=seen; own_+=h;
    }
    /// The engine holds it; the hand moves it no faster than .35 c past those who stand there.
    void hover(double t) {
        if(stroke_==0) { n_=fall::still(r_); const double k=1/std::sqrt(1-2/r_); far_+=k*t; earth_+=k*t; own_+=t; return; }
        while(t>0) {
            const double f=std::sqrt(1-2/r_), h=std::min(t,.02*r_);
            const double s=stroke_>0 ? -std::min(.35*stroke_,1.5*std::sqrt(r_-2)) : r_<400 ? -.35*stroke_ : 0, m=std::atanh(s);
            r_=std::max(r_+f*std::sinh(m)*h,kClosest); n_=fall::still(r_)+m; far_+=std::exp(m)/f*h; earth_+=std::cosh(m)/f*h; own_+=h; t-=h;
            if(1/std::sqrt(1-2/r_)>=kNear) { x_=-.5*std::log(1-2/r_); return; }
        }
    }
    /// Beside the horizon, dt of the page: the Earth's pace grows e times in two thirds of a second.
    void edge(double dt) {
        const double t=dt*tempo_/unit_, h=4*std::exp(-x_), goal=std::log(sink_ ? kRest : kDeepest), soft=stroke_>0 ? std::min(1.,std::max(goal-x_,0.)+.05) : 1;
        const double s=course::clamp(1.5*stroke_*soft*h*unit_/tempo_,-.8,.8), m=std::atanh(-s), x=std::min(x_+s*t/h,std::max(goal,x_)), d=x-x_, was=std::exp(x_);
        const double gone=std::cosh(m)*t*(std::fabs(d)>1e-9 ? was*std::expm1(d)/d : was);
        earth_+=gone; far_+=std::max(gone-4*d,0.); own_+=t; x_=x; r_=2/(1-std::exp(-2*x)); if(x>std::log(kFast)) r_=kClosest; n_=fall::still(r_)+m;
        if(x<std::log(kNear*.98)) x_=0;
    }
    /// Square again every time: rounding would grow frame by frame.
    void pose(const Axes& x) { const Vec z=course::unit(x.z), r=course::unit(cross(x.y,z)); q_=course::quat({r,cross(z,r),z}); }
    void turn(Vec axis, double a) {
        const Axes x=course::axes(q_); const Vec k=x.out(axis); pose({course::rotate(x.x,k,a),course::rotate(x.y,k,a),course::rotate(x.z,k,a)});
    }
    void steer(double dt) {
        const double edge=hole::Eye(seenR(),seenV()).edge(), nearer=known_ && hang_ && !hand_ ? lens(planet::kPi-edge) : 1;
        zoom_*=std::exp(std::log(nearer/zoom_)*(1-std::exp(-3*dt)));
        if(hand_) { spin_=0; return; }
        // Degrees from the hole up: its middle while it is small, then its rim low in the picture, the sky's own light last.
        const double rim=std::min(edge+.14,planet::kPi)*course::smooth(.4,.9,edge), to=rim+(planet::kPi-rim)*course::smooth(0,.3*kShut,shut_);
        Axes x=course::axes(q_); const Vec ahead=x.z*-1; const double a=std::acos(course::clamp(-dot(ahead,up_),-1,1));
        Vec axis=cross(ahead,up_); axis=length(axis)>(a>2 ? 1e-7 : .05) ? course::unit(axis) : x.x;
        const double most=shut() ? 1 : .6, go=course::clamp((to-a)*1.5,-most,most); spin_+=(go-spin_)*(1-std::exp(-3*dt));
        const double lean=std::sin(a)>.3 ? std::atan2(-dot(up_,x.x),dot(up_,x.y)) : 0, roll=course::clamp(lean,-.5,.5)*dt;       // the hole is below, not aside
        for(Vec* k:{&x.x,&x.y,&x.z}) *k=course::rotate(course::rotate(*k,axis,spin_*dt),ahead,-roll);
        pose(x);
    }
};

} // namespace genesis::world
