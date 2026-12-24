#pragma once
// The camera falls into a black hole, or hangs over its edge on an engine. Only numbers, no renderer and no page.
//
//   Fall fall;  fall.spin(a, cos);  fall.start(body, radius, eye, axes, lens, false);     // spin first: 0..1, cosine between the hole's axis and the way
//   fall.push(ahead); fall.look(dx,dy); fall.release(); fall.hang();                      // radius 2GM/c2 whatever the spin, m; eye and axes as in View; true: hang here instead
//   each frame:  if (fall.on() && !fall.step(dt)) ...over, back to the overview;   fall.view() -> View;  fall.seenR(), fall.seenV() -> Holes.h
//
// Lengths in M = GM/c2, times in GM/c3, speeds in c. The hole turns, all formulas are those of Kerr.h: the way is straight down as far as
// that can be, with angular momentum 0, so space itself carries the traveller round. "Hangs" means a fixed height; nobody can stand
// still against the stars near a hole that turns. v is the speed outwards against free fall from rest far away, the "river" b; n=atanh(v),
// a the push of the engine that the traveller feels. Everything is regular at the horizon r=1+sqrt(1-spin2), which y_ is counted from.
// Two readings of the Earth's clock. earth() is the time that passes there, by the time t of an observer who rests far away:
// dt = E/lapse2 of the traveller's, 1/lapse for one who hangs, without bound at the horizon, and inside there is no such time.
// far() is the picture in a telescope: light that comes straight down brings the hands, rate e^n/(1+b). For one who hangs both
// go alike; for one who falls the light is late, half pace at the horizon. What light brings is v=t+r*, Kerr::late().
//
// Holes.h draws a hole that turns by KerrLight.h, from trueR(). For one without spin it takes seenR(), and so does the camera here for a measure
// of nearness: the r where a hole without spin has the same river, 2/b2, so that the edge is at 2 for every hole.
//
// Both clocks run from the first moment and count what the way into this very hole takes: milliseconds, minutes or weeks. The picture shows
// it tempo() times quicker, and the traveller's clock with it; standing, and at Sagittarius A* below 3.1 M, a second is a second of the page.
// Beside the horizon a wall of the Earth's years stands: at the height h over it, measured by a ruler, the Earth goes 1/(kh) times faster,
// k=Kerr::surface(), 4M/h without spin. The place is kept there as x_, the logarithm of that number.
// What is inside nobody has seen. By default the picture there is a drawing: the sky closes into a circle and the circle into a point,
// as for one who speeds up without end at the horizon. known(true) shows what the formulas give instead, down to the inner horizon.
#include "Course.h"
#include "Hole.h"
#include "Kerr.h"
#include "KerrLight.h"

namespace genesis::world {

namespace fall {
inline constexpr double kLight=299792458, kSun=1.98841e30, kGravity=6.6743e-11, kG=9.80665;
/// What breaks where the stretch, 1/s2, passes this: a person at ten g between head and feet two metres apart; a bar of
/// aluminium ten metres long at 300 MPa, 8 s/(density length2).
inline constexpr double kPerson=10*kG/2, kCraft=8*3e8/(2700*100.);
inline double seconds(double kilograms) { return kGravity*kilograms/(kLight*kLight*kLight); }     // GM/c3
} // namespace fall

class Fall {
public:
    static constexpr double kFast=600;                  // so many times faster goes the Earth where the picture stops coming nearer: Hole.h ends there
    static constexpr double kNear=200;                  // from here down the place is kept as the logarithm
    static constexpr double kYear=31557600, kRest=10*kYear, kDeepest=100*kYear;     // where the button lets it down to and where the hand may
    static constexpr double kHold=17;                   // s of the page it stands there before it falls by itself
    static constexpr double kShut=13;                   // s of the page for the sky to close inside
    static constexpr double kClosest=2/(1-1/(kFast*kFast)), kEnd=.01;   // seenR() there; where the picture ends if nothing broke before
    static constexpr double kPower=16, kInside=2;       // of the engine outside and inside, c2/M
    static constexpr double kShow=28;                   // s: how long the way from the horizon to the centre lasts for a hole that is too quick or too slow

    bool on() const { return on_; }
    int body() const { return body_; }

    /// Of the next fall: 0..1 of the greatest, and the cosine of the angle between the hole's axis and the line from it to the eye.
    void spin(double a, double cos) { spun_=a; lean_=cos; }
    void start(int body, double radius, Vec eye, Axes axes, const double lens[2], bool hang) {
        const bool known=known_; const double a=spun_, c=lean_; *this=Fall{}; known_=known; spin(a,c); on_=true; body_=body; unit_=radius/2/fall::kLight; up_=course::unit(eye);
        k_=Kerr(a,c); closest_=k_.at(1/kFast); person_=k_.breaks(fall::kPerson*unit_*unit_); craft_=k_.breaks(fall::kCraft*unit_*unit_);
        end_=std::max(k_.rim-k_.d,0.); end_=std::min(std::max(kEnd,end_+.02*k_.d),k_.rim-k_.d/4); end_=std::max(end_,std::min(craft_,.05));
        y_=std::max(length(eye)/metres()-k_.rim,closest_); n_=k_.still(y_); hang_=true; sink_=hang; q_=course::quat(axes); lens_[0]=lens[0]; lens_[1]=lens[1]; sight_=n_*(known_ ? 1 : course::smooth(2.4,9,flat()));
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
    void release() { if(!hang_) return; hang_=sink_=tour_=false; join_=r()>6;
        // Lower than the picture shows the horizon is passed at once, and from rest E=0: as far inside as it was outside, but not to the inner one.
        if(x_>std::log(kFast)) { y_=-std::min(closest_,k_.d/8); n_=std::atanh(1/k_.river(y_)); own_+=2*std::sqrt(k_.S(0))*std::asin(std::sqrt(-y_/k_.d)); if(!known_) close(); } else n_=k_.still(y_);
        x_=0;
    }
    /// The engine brakes until the camera hangs, then lets it down to the edge, where the clocks part most; a push stops that. False: too late.
    bool hang() { if(!hang_ && y_<=closest_) return false; if(!hang_) brake_=true; sink_=true; hand_=tour_=false; return true; }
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
    double r() const { return k_.rim+y_; }
    double rim() const { return k_.rim; }                                       // of the horizon
    double spin() const { return k_.a; }
    double v() const { return std::tanh(n_); }
    /// The same for the eye of the picture: inside it stays at the horizon while the sky closes.
    /// For one who hangs the sky shrinks to a spot before the horizon, and nothing would be left to close. So the picture is that of one who
    /// falls past the same place, open sky over the black; known(true) shows the hanging one's own, through a lens.
    double seenR() const { return shut() ? rim_ : flat(); }
    double seenV() const { return shut() ? std::tanh(from_+std::max(0.,last_-from_)*shutting()) : std::tanh(sight_); }
    /// The same place in Kerr's r; closing, the eye stays where the Earth goes kFast times faster.
    double trueR() const { return k_.rim+(shut() ? closest_ : y_); }
    /// Half the angle of the black circle, its mean all round for a hole that turns.
    double shadow() const { return shadow(seenV()); }
    double shadow(double v) const {
        if(k_.a<1e-4) return hole::Eye(seenR(),v).edge();
        const double a=std::min(k_.a,kerr::kMost); kerr::Eye e(a,trueR()+kerr::horizon(a)-k_.rim,lean_,v); e.edge(); return e.half();
    }
    bool shut() const { return shut_>0; }
    /// Seconds of the gas in one of the page. At the edge it would be a blur of years, so there it goes no faster than at kFast.
    double gas() const { return std::min(tempo_*rate(),kFast*base()); }
    View view() const {
        View o; o.body=body_; o.eye=up_*(seenR()*metres()); o.axes=course::axes(q_); o.lens[0]=lens_[0]; o.lens[1]=lens_[1]; o.altitude=y_*metres(); o.focus=std::max(std::fabs(o.altitude),metres()*.01); return o;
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
    bool inside() const { return y_<=0; }
    double own() const { return own_*unit_; }                                   // s since the start by the traveller's clock
    bool running() const { return run_; }                                       // false: the way in, shown quicker
    double earth() const { return earth_*unit_; }                               // what has passed on the Earth; stands still inside
    double pace() const { if(x_>0) return std::exp(x_)*std::cosh(n_-still_); const double l=k_.lapse(y_); return y_>0 ? k_.energy(y_,n_)/(l*l) : 0; }     // and in one second of the traveller; 0: no common time
    double far() const { return far_*unit_; }                                   // the Earth's clock as it is seen
    double rate() const { return x_>0 ? std::exp(x_+n_-still_) : std::exp(n_)/(1+k_.river(y_)); }
    double tempo() const { return tempo_; }                                     // seconds of the traveller in one of the page
    double felt() const { return (hang_ ? k_.weight(place()) : std::fabs(felt_))*fall::kLight/unit_; }   // m/s2
    double tide() const { return k_.tide(place(),x_>0 ? 0 : k_.energy(y_,n_))/(unit_*unit_); }          // 1/s2
    /// Of the turn of space round the hole, radians in a second of the Earth: whoever hangs goes with it.
    double drag() const { return y_>0 ? k_.drag(y_)/unit_ : 0; }
    double left() const { return hang_ || down()>=0 ? -1 : k_.left(y_,k_.energy(y_,n_),k_.rim-k_.d)*unit_; }     // s, engine off, to the centre or to the inner horizon; -1: not falling
    double metres() const { return unit_*fall::kLight; }                        // of one M
    /// m down to the horizon by a ruler of those who stand along the way.
    double height() const { return k_.height(place())*metres(); }
    /// Where a person and a craft are torn, in M; above rim() it happens before the horizon. 0: not outside the inner horizon.
    double person() const { return person_; }
    double craft() const { return craft_; }

private:
    bool on_=false, hang_=false, brake_=false, sink_=false, join_=false, hand_=false, known_=false, run_=false, tour_=false;
    int body_=-1;
    double unit_=1, y_=8, n_=0, still_=0, closest_=0, end_=0, person_=0, craft_=0, spun_=0, lean_=0, own_=0, far_=0, earth_=0, tempo_=1, push_=0, stroke_=0, felt_=0, dark_=0, rest_=0, spin_=0, zoom_=1, x_=0, held_=0, sight_=0, shut_=0, rim_=2, from_=0, last_=7.25, lens_[2]{0,0};
    Kerr k_;
    Vec up_{0,0,1};
    course::Quat q_;

    double down() const { return std::sinh(n_)-k_.river(y_)*std::cosh(n_); }
    double end() const { return end_-k_.rim; }
    /// y, also where only its logarithm is kept.
    double place() const { return x_>0 ? k_.at(std::exp(-x_)) : y_; }
    /// The r of a hole without spin that has the same river; inside a hole that turns the river slows again towards the inner horizon, the picture does not go back.
    double flat() const { const double b=k_.river(std::max(y_,end())); return y_>0 ? 2/(b*b) : k_.a<1e-6 ? k_.rim+y_ : 2*std::max((y_+k_.d)/k_.d,.005); }
    /// Near the hole the clock is true where a person can wait for it, 28 s for Sagittarius A*; another hole is brought to the same pace.
    double base() const { const double t=4/3.*unit_; return t>10 && t<90 ? 1 : t/kShow; }
    double want() const {
        if(hang_ && (stroke_==0 || (x_>0 && std::fabs(stroke_)<.02))) return 1;
        if(hang_ && x_>0) return std::max(1.,1.9*reach()*unit_*soft());       // no hand is faster than light there, so a heavy hole takes its time
        const double r=y_+2, out=std::max(r/3.1,1.);
        return base()*(hang_ ? out*(1+(sink_ ? 45 : 12)*std::fabs(stroke_)) : out*std::sqrt(out)*(1+29*course::smooth(3.1,4.6,r)));
    }
    double goal() const { return std::log(sink_ ? kRest : kDeepest); }
    /// It comes to rest where it is let down to.
    double soft() const { return stroke_>0 ? std::min(1.,std::max(goal()-x_,0.)+.05) : 1; }
    /// How far one has to go beside the horizon for the Earth's pace to grow e times: the height itself, or M over a hole that turns as fast as can be.
    double reach() const { return 1/k_.pull(place()); }
    /// The drawn end begins, from the sky as it is seen now.
    void close() { shut_=1e-9; rim_=kClosest; from_=sight_; hand_=false;
        last_=7.25; if(k_.a>=1e-4) last_=std::min(11.,last_+std::max(0.,std::log((planet::kPi-shadow(std::tanh(last_)))/.004)));      // a hole that turns leaves more of the sky open on the side that comes along
    }
    double shutting() const { return std::pow(std::min(shut_/(kShut*.92),1.),1.5); }
    /// Of the lens, so that the whole sky, that far from its middle to its rim, is one and a half pictures high.
    double lens(double sky) const { return std::max(1.,(.62+.30*wide())*.75/std::max(sky,1e-4)); }
    bool part(double dt, double hand) {
        using namespace fall;
        for(double& l:lens_) l*=std::exp(-2*dt);
        if(dark_>=1) { rest_+=dt; return rest_<2 || (on_=false); }
        if(brake_ && y_<=closest_) brake_=false;
        if(hand!=0) sink_=tour_=false;
        if(tour_ && !sink_ && (held_+=dt)>=kHold) release();
        if(sink_ && std::exp(x_)>=kRest*.999) { sink_=false; stroke_=0; }
        if(sink_ && hang_) hand=1;
        stroke_+=(hand-stroke_)*(1-std::exp(-5*dt)); if(std::fabs(stroke_)<1e-3) stroke_=0;
        tempo_*=std::exp(course::clamp(std::log(want()/tempo_),-3*dt,3*dt));
        if(!hang_ || (x_==0 && stroke_!=0)) tempo_=std::min(tempo_,want());     // a light hole at a pace too quick would be over at once
        double rest=dt*tempo_/unit_; felt_=0;
        if(hang_ && x_>0) edge(dt);
        else if(hang_) hover(rest);
        else {
            if(join_) {        // by the watch of the page: the river is slow there
                const double was=n_; n_*=std::exp(-1.5*dt); if(n_<1e-4 || r()<4) join_=false;
                if(rest>0) felt_=(n_-was)/rest;
            }
            const double a=join_ ? 0 : y_>0 ? (brake_ || stroke_<0 ? kPower*(brake_ ? 1 : -stroke_) : 0) : std::fabs(n_)<3 || n_*stroke_>0 ? -kInside*stroke_ : 0;
            if(!join_) felt_=a;
            while(rest>0 && y_>end()) {
                const double h=std::min({rest,.02*r()*std::sqrt(r()),a!=0 ? .02/std::fabs(a) : 1e9}); roll(h,a); rest-=h;
                if(a>0 && y_>closest_ && n_>=k_.still(y_)) { hang_=true; brake_=false; n_=k_.still(y_); hover(rest); break; }
            }
        }
        if(y_<=0) {
            if(!run_) run_=true;
            if(!known_) { if(!shut()) close(); shut_+=dt; dark_=std::max(dark_,course::smooth(kShut*.9,kShut,shut_)); }
        } else {
            run_=std::fabs(tempo_/(hang_ ? 1 : base())-1)<.02 && !(hang_ && x_==0 && stroke_!=0) && !join_;
        }
        const double over=y_-end(), soft=std::min(4*end_,-end()/3); if(known_ && over<soft) dark_=over<=1e-4*end_ ? 1 : std::max(dark_,1-over/soft);
        const double seen=known_ || !hang_ ? n_ : n_*course::smooth(2.4,9,flat()); sight_=known_ ? n_ : sight_+(seen-sight_)*(1-std::exp(-4*dt));
        steer(dt); return true;
    }
    void roll(double h, double a) {
        struct S { double y, n, w; }; const auto f=[a,this](S s) { const double b=k_.river(s.y), k=k_.gain(s.y); return S{k*(std::sinh(s.n)-b*std::cosh(s.n)),a+k*k_.slope(s.y)*std::sinh(s.n),std::exp(s.n)/(1+b)}; };
        const double low=std::max(end(),1e-4-k_.rim); const auto at=[low](S s, S d, double k) { return S{std::max(s.y+d.y*k,low),s.n+d.n*k,0}; };
        const S s{y_,n_,0}, k1=f(s), k2=f(at(s,k1,h/2)), k3=f(at(s,k2,h/2)), k4=f(at(s,k3,h));
        const double seen=(k1.w+2*k2.w+2*k3.w+k4.w)*h/6;
        y_=std::max(y_+(k1.y+2*k2.y+2*k3.y+k4.y)*h/6,end()); if(y_>0) earth_+=seen-k_.late(s.y,y_); n_+=(k1.n+2*k2.n+2*k3.n+k4.n)*h/6; far_+=seen; own_+=h;
    }
    /// The engine holds it; the hand moves it no faster than .35 c past those who stand there.
    void hover(double t) {
        if(stroke_==0) { n_=k_.still(y_); const double k=1/k_.lapse(y_); far_+=k*t; earth_+=k*t; own_+=t; return; }
        while(t>0) {
            const double l=k_.lapse(y_), f=std::sqrt(k_.D(y_)/k_.S(y_)), s=stroke_>0 ? -std::min(.35*stroke_,.5/k_.pull(y_)) : r()<400 ? -.35*stroke_ : 0, m=std::atanh(s);
            const double h=std::min(t,s==0 ? t : .04*std::min(y_,r())/(f*std::fabs(s)));
            y_=std::max(y_+f*std::sinh(m)*h,closest_); n_=k_.still(y_)+m; far_+=std::exp(m)/l*h; earth_+=std::cosh(m)/l*h; own_+=h; t-=h;
            if(k_.lapse(y_)<=1/kNear) { x_=-std::log(k_.lapse(y_)); still_=k_.still(y_); return; }
        }
    }
    /// Beside the horizon, dt of the page: the Earth's pace grows e times in two thirds of a second.
    void edge(double dt) {
        const double t=dt*tempo_/unit_, h=reach(), goal=this->goal();
        const double s=course::clamp(1.5*stroke_*soft()*h*unit_/tempo_,-.8,.8), m=std::atanh(-s), x=std::min(x_+s*t/h,std::max(goal,x_)), d=x-x_, was=std::exp(x_);
        const double gone=std::cosh(m)*t*(std::fabs(d)>1e-9 ? was*std::expm1(d)/d : was);
        earth_+=gone; far_+=std::max(gone-h*was*d,0.); own_+=t; x_=x; y_=std::max(k_.at(std::exp(-x)),closest_); still_=k_.still(y_); n_=still_+m;
        if(x<std::log(kNear*.98)) x_=0;
    }
    /// Square again every time: rounding would grow frame by frame.
    void pose(const Axes& x) { const Vec z=course::unit(x.z), r=course::unit(cross(x.y,z)); q_=course::quat({r,cross(z,r),z}); }
    void turn(Vec axis, double a) {
        const Axes x=course::axes(q_); const Vec k=x.out(axis); pose({course::rotate(x.x,k,a),course::rotate(x.y,k,a),course::rotate(x.z,k,a)});
    }
    void steer(double dt) {
        const double edge=shadow(), nearer=known_ && hang_ && !hand_ ? lens(planet::kPi-edge) : 1;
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
