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
// The far clock is the one seen through a telescope: light that comes straight down brings its hands, rate e^n/(1+b).
// It is 1/sqrt(1-2/r) for one who hangs still and has no break at the horizon for one who falls.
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
/// To the centre with the engine off, falling already.
inline double left(double r, double e) {
    const double top=std::sqrt(r), k=e*e-1; constexpr int N=400; double sum=0;
    for(int i=0;i<N;++i) { const double q=(i+.5)/N, x=top*(1-q*q); sum+=2*x*x/std::sqrt(std::max(k*x*x+2,1e-12))*2*q*top/N; }
    return sum;
}
} // namespace fall

class Fall {
public:
    static constexpr double kClosest=2.001, kEnd=.01;   // where it still can hang; where the picture ends if nothing broke before
    static constexpr double kPower=16, kInside=2;       // of the engine outside and inside, c2/M
    static constexpr double kShow=28;                   // s: how long the way from the horizon to the centre lasts for a hole that is too quick or too slow

    bool on() const { return on_; }
    int body() const { return body_; }

    void start(int body, double radius, Vec eye, Axes axes, const double lens[2], bool hang) {
        *this=Fall{}; on_=true; body_=body; unit_=radius/2/fall::kLight; up_=course::unit(eye);
        r_=std::max(length(eye)/metres(),kClosest); n_=fall::still(r_); hang_=true; q_=course::quat(axes); lens_[0]=lens[0]; lens_[1]=lens[1];
        tempo_=want(); if(!hang) release();
    }
    void leave() { on_=false; }
    /// The engine is off; from afar it first brings the camera to the speed of a fall from infinity.
    void release() { if(!hang_) return; hang_=false; join_=r_>6; }
    /// The engine brakes until the camera hangs. False: too late.
    bool hang() { if(r_<=kClosest) return false; if(!hang_) brake_=true; return true; }
    /// -1..1, a key or a stick held this frame: down or up. Hanging it moves, falling it brakes, inside it only changes how long is left, up to pi GM/c3 from the horizon.
    void push(double ahead) { push_=course::clamp(push_+ahead,-1,1); }
    void look(double dx, double dy) { hand_=true; turn({0,1,0},-dx*.0032); turn({1,0,0},dy*.0032); }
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
    View view() const {
        View o; o.body=body_; o.eye=up_*(r_*metres()); o.axes=course::axes(q_); o.lens[0]=lens_[0]; o.lens[1]=lens_[1]; o.altitude=(r_-2)*metres(); o.focus=std::max(std::fabs(o.altitude),metres()*.01); return o;
    }
    /// 0..1: the sky inside is wider than the lens over the ground.
    double wide() const { return course::smooth(6,1.6,r_); }
    double dark() const { return dark_; }

    // ---- what the page shows
    bool hanging() const { return hang_; }
    bool braking() const { return brake_ || (!hang_ && stroke_<0); }
    bool inside() const { return r_<=2; }
    double own() const { return own_*unit_; }                                   // s since the start by the traveller's clock
    double far() const { return far_*unit_; }                                   // and by the far one, as it is seen
    double rate() const { return std::exp(n_)/(1+fall::river(r_)); }
    double tempo() const { return tempo_; }                                     // seconds of the traveller in one of the page
    double felt() const { return (hang_ ? fall::weight(r_) : std::fabs(felt_))*fall::kLight/unit_; }   // m/s2
    double tide() const { return fall::tide(r_,unit_); }                        // 1/s2
    double left() const { return hang_ || fall::energy(r_,n_)<-1e9 || down()>=0 ? -1 : fall::left(r_,fall::energy(r_,n_))*unit_; }     // s, engine off; -1: not falling
    double metres() const { return unit_*fall::kLight; }                        // of one M
    /// Where a person and a craft are torn, in M; above 2 it happens before the horizon.
    double person() const { return fall::breaks(fall::kPerson,unit_); }
    double craft() const { return fall::breaks(fall::kCraft,unit_); }

private:
    bool on_=false, hang_=false, brake_=false, join_=false, hand_=false;
    int body_=-1;
    double unit_=1, r_=10, n_=0, own_=0, far_=0, tempo_=1, push_=0, stroke_=0, felt_=0, dark_=0, rest_=0, spin_=0, lens_[2]{0,0};
    Vec up_{0,0,1};
    course::Quat q_;

    double down() const { return std::sinh(n_)-fall::river(r_)*std::cosh(n_); }
    double end() const { return std::max(kEnd,std::min(craft(),.05)); }
    /// Near the hole the clock is true where a person can wait for it, 28 s for Sagittarius A*; another hole is brought to the same pace.
    double base() const { const double t=4/3.*unit_; return t>10 && t<90 ? 1 : t/kShow; }
    double want() const {
        const double out=std::max(r_/3,1.);
        return base()*(hang_ ? out*(1+12*std::fabs(stroke_)) : out*std::sqrt(out)*(1+9*course::smooth(3,8,r_)));
    }
    bool part(double dt, double hand) {
        using namespace fall;
        for(double& l:lens_) l*=std::exp(-2*dt);
        if(dark_>=1) { rest_+=dt; return rest_<2 || (on_=false); }
        if(brake_ && r_<=kClosest) brake_=false;
        stroke_+=(hand-stroke_)*(1-std::exp(-5*dt)); if(std::fabs(stroke_)<1e-3) stroke_=0;
        tempo_*=std::exp(course::clamp(std::log(want()/tempo_),-3*dt,3*dt));
        double rest=dt*tempo_/unit_; felt_=0;
        if(hang_) hover(rest);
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
        if(r_<end()*5) dark_=r_<=end()*1.0001 ? 1 : std::max(dark_,1-(r_/end()-1)/4);
        steer(dt); return true;
    }
    void roll(double h, double a) {
        struct S { double r, n, w; }; const auto f=[a](S s) { const double b=fall::river(s.r); return S{std::sinh(s.n)-b*std::cosh(s.n),a-std::sinh(s.n)*b/(2*s.r),std::exp(s.n)/(1+b)}; };
        const auto at=[](S s, S d, double k) { return S{std::max(s.r+d.r*k,1e-4),s.n+d.n*k,0}; };
        const S s{r_,n_,0}, k1=f(s), k2=f(at(s,k1,h/2)), k3=f(at(s,k2,h/2)), k4=f(at(s,k3,h));
        r_=std::max(r_+(k1.r+2*k2.r+2*k3.r+k4.r)*h/6,end()); n_+=(k1.n+2*k2.n+2*k3.n+k4.n)*h/6; far_+=(k1.w+2*k2.w+2*k3.w+k4.w)*h/6; own_+=h;
    }
    /// The engine holds it; the hand moves it no faster than .35 c past those who stand there.
    void hover(double t) {
        while(t>0) {
            const double f=std::sqrt(1-2/r_), h=std::min(t,.02*r_), out=r_-kClosest;
            const double s=stroke_>0 ? -std::min(.35*stroke_,1.5*std::sqrt(std::max(out,0.))) : r_<400 ? -.35*stroke_ : 0, m=std::atanh(s);
            r_=std::max(r_+f*std::sinh(m)*h,kClosest); n_=fall::still(r_)+m; far_+=rate()*h; own_+=h; t-=h;
        }
    }
    /// Square again every time: rounding would grow frame by frame.
    void pose(const Axes& x) { const Vec z=course::unit(x.z), r=course::unit(cross(x.y,z)); q_=course::quat({r,cross(z,r),z}); }
    void turn(Vec axis, double a) {
        const Axes x=course::axes(q_); const Vec k=x.out(axis); pose({course::rotate(x.x,k,a),course::rotate(x.y,k,a),course::rotate(x.z,k,a)});
    }
    void steer(double dt) {
        if(hand_) { spin_=0; return; }
        // Degrees from the hole up: its middle while it is small, then its rim low in the picture, the sky's own light last.
        const double edge=hole::Eye(r_,v()).edge(), to=std::min(edge+.14,3.07)*course::smooth(.4,.9,edge);
        Axes x=course::axes(q_); const Vec ahead=x.z*-1; const double a=std::acos(course::clamp(-dot(ahead,up_),-1,1));
        Vec axis=cross(ahead,up_); axis=std::sin(a)>.05 ? course::unit(axis) : x.x;
        const double go=course::clamp((to-a)*1.5,-.6,.6); spin_+=(go-spin_)*(1-std::exp(-3*dt));
        const double lean=std::sin(a)>.3 ? std::atan2(-dot(up_,x.x),dot(up_,x.y)) : 0, roll=course::clamp(lean,-.5,.5)*dt;       // the hole is below, not aside
        for(Vec* k:{&x.x,&x.y,&x.z}) *k=course::rotate(course::rotate(*k,axis,spin_*dt),ahead,-roll);
        pose(x);
    }
};

} // namespace genesis::world
