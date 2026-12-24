#pragma once
// The way of the camera through the place on Mann: over the glacier, under the frozen clouds, down the great hole, through the hollow to the brine.
// Only numbers, no renderer; the walls are RimeField.h, the picture RimeLayer.h.
//
//   rime::Way way;  way.enter();  way.to(rime::Hollow);     // by itself, one movement; a hand on the keys or the wheel takes over
//   way.stroke(ahead,aside,up,fast);  way.look(dx,dy);  way.wheel(-.16);      each frame: way.step(dt)
//   way.eye(), way.axes();  way.out(): the camera has gone back up into the mist
//
// Cold ice still flows. A hole at -64 C under .8 of the Earth's weight gets half as wide in 200 years at 300 m and in 5 years at 1000 m (Glen's law, n=3), so ice a
// kilometre thick would not stay open: here it is some 300 m thick and rests on rock, and the hollow goes on below it.
#include "RimeField.h"
#include "../planet/Tile.h"
#include <array>

namespace genesis::world::rime {
using planet::Vec;
enum Stop { Away, Glacier, Cloud, Pit, Hollow, Brine, Deep };

class Way {
public:
    struct Turn { Vec right, up, back; };
    static constexpr double kTable=-1150, kBody=1.2, kSide=2600;       // the brine; nearer to a wall than kBody nothing comes; how far to the sides one may fly
    static constexpr double kLat=31, kLon=0;                            // of the place on the planet; the longitude is counted from the Sun

    bool on() const { return on_; }
    void enter() { *this={}; on_=true; eye_=track(0); const auto [h,p]=gaze(0); heading_=h; look_=p; }
    void leave() { on_=false; }
    void set(Stop s) { at_=stopAt(s); eye_=track(at_); const auto [h,p]=gazeAt(s,eye_); heading_=h; look_=p; going_=false; goal_=s; way_={}; }
    void to(Stop s) { goal_=s; going_=true; gone_=pace_=0; own_=false; at_=nearest(eye_); off_=eye_-track(at_); push_={}; reach_=0; }
    bool going() const { return going_; }
    Stop goal() const { return goal_; }
    bool out() const { return on_ && going_ && goal_==Away && at_<4; }
    /// 1 in the mist at the beginning of the way, where the place takes over from the planet; 0 when one sees clearly.
    double mist() const { return 1-ease((nearest(eye_)-0)/260); }
    Stop stop() const { return eye_.y>520 ? Away : eye_.y>-20 ? (at_>stopAt(Cloud)-60 ? Cloud : Glacier) : eye_.y>-380 ? Pit : eye_.y>kTable+60 ? Hollow : eye_.y>kTable-12 ? Brine : Deep; }

    void look(double dx, double dy) { heading_+=dx*.0032; look_=std::clamp(look_+dy*.0032,-1.5607,1.5607); own_=true; }
    void stroke(double ahead, double aside, double up, bool fast) { const double l=std::max(1.,std::sqrt(ahead*ahead+aside*aside+up*up)); push_={aside/l,up/l,ahead/l}; fast_=fast; if (pushed()) { going_=false; reach_=0; } }
    bool pushed() const { return push_.x!=0 || push_.y!=0 || push_.z!=0; }
    void wheel(double f) { going_=false; reach_-=f*(3+std::min(room(eye_)*2.5,160.)); }
    bool moving() const { return on_ && (going_ || reach_!=0 || planet::length(way_)>1e-3); }
    void step(double dt) { if (!on_) return; const Vec was=eye_; if (going_) travel(dt); else { fly(dt); at_=nearest(eye_); } speed_=dt>0 ? planet::length(eye_-was)/dt : 0; }

    Vec eye() const { return eye_; }
    double heading() const { return heading_; }
    double pitch() const { return look_; }
    double speed() const { return speed_; }
    Turn axes() const { const Vec a{std::cos(heading_),0,std::sin(heading_)}, up{0,1,0}, right{-std::sin(heading_),0,std::cos(heading_)}, back=(a*std::cos(look_)+up*std::sin(look_))*-1.; return {right,planet::cross(back,right),back}; }
    /// Metres to the nearest wall.
    static double room(Vec p) { Field f; f.rPlan={}; return f.rime(vec3(float(p.x),float(p.y),float(p.z))); }
    /// How easily one moves: 1 in the open, less and less in the brine that thickens with the cold.
    static double thin(double y) { return y>kTable ? 1 : .5-.32*ease((kTable-y)/75); }
    /// Lamp of the camera: only where the day does not come.
    double lamp() const { return ease((-eye_.y-330)/160); }

    Vec track(double s) const {
        Vec sum{}; const double w=std::min({30.,std::max(s,0.)+.5,6+std::max(stopAt(Brine)-s,0.)});      // among the pores there is no room to cut corners
        for (int i=-3;i<=3;++i) sum=sum+corner(s+w*i/3); return sum*(1./7);
    }
    double stopAt(Stop s) const { static constexpr int k[]={0,2,4,7,10,12,15}; double l=0; for (int i=0;i<k[s];++i) l+=planet::length(node(i+1)-node(i)); return l; }
    double length() const { return stopAt(Deep); }

private:
    bool on_=false, going_=false, fast_=false, own_=false; Stop goal_=Glacier;
    Vec eye_{}, way_{}, push_{}, off_{}; double heading_=0, look_=0, gone_=0, reach_=0, speed_=0, pace_=0, at_=0;

    static constexpr int kNodes=16;
    static Vec node(int i) {
        static constexpr std::array<Vec,kNodes> n{Vec{-1500,700,-260},{-1050,420,-200},{-620,120,-80},{-420,70,120},{-250,90,210},{-90,60,60},{-4,18,2},{0,-150,0},{0,-330,0},{-60,-470,40},{-230,-640,170},{-250,-1000,120},{-170,-1128,40},{-87,-1159,80},{-90,-1187,83},{-68,-1206,103}};
        return n[std::size_t(std::clamp(i,0,kNodes-1))];
    }
    static Vec corner(double s) { for (int i=0;i+1<kNodes;++i) { const Vec a=node(i), d=node(i+1)-a; const double l=planet::length(d); if (s<=l || i+2==kNodes) return a+d*std::clamp(s/l,0.,1.); s-=l; } return {}; }
    static double nearest(Vec p) { double best=0, far=1e18, l=0; for (int i=0;i+1<kNodes;++i) { const Vec a=node(i), d=node(i+1)-a; const double n=planet::length(d), t=std::clamp(planet::dot(p-a,d)/(n*n),0.,1.), q=planet::length(p-a-d*t); if (q<far) { far=q; best=l+t*n; } l+=n; } return best; }
    std::pair<double,double> gazeAt(Stop s, Vec e) const { static constexpr Vec at[]={{0,40,0},{500,110,-60},{300,420,900},{-14,-330,8},{60,-640,-120},{420,-1010,-260},{-20,-1212,150}}; const Vec d=at[s]-e; return {std::atan2(d.z,d.x),std::atan2(d.y,std::hypot(d.x,d.z))}; }
    std::pair<double,double> gaze(double s) const { const Vec d=track(s+60)-track(s); return {std::atan2(d.z,d.x),std::atan2(d.y,std::hypot(d.x,d.z))}; }
    static double ease(double t) { t=std::clamp(t,0.,1.); return t*t*(3-2*t); }
    static double turnTo(double from, double to) { return std::remainder(to-from,2*planet::kPi); }
    void travel(double dt) {
        dt=std::min(dt,.1); const double goal=stopAt(goal_), side=goal>at_ ? 1 : -1, left=std::fabs(goal-at_), y=eye_.y;
        const double most=y>200 ? 130 : y>40 ? 62 : y>-60 ? 24 : y>-345 ? 34 : y>kTable+25 ? 60 : y>kTable-2 ? 14 : 7*thin(y)+1, want=std::min({(gone_+9)*.9,left*.62+.5,most}), v=pace_=pace_<want ? std::min(want,pace_+(want*.7+4)*dt) : std::max(want,pace_-(pace_*.9+6)*dt), go=std::min(v*dt,left);
        gone_+=go; at_+=side*go; off_=off_*std::exp(-dt*.9); eye_=track(at_)+off_; if (planet::length(off_)>.2) keep();
        if (!own_) {      // the head goes ahead of the way, and at a stop to what is there; down the hole it looks down, not at the wall
            const double near=std::exp(-left/70); Vec d=track(at_+side*std::clamp(v*1.4,20.,90.))-track(at_); if (planet::length(d)<1e-6) d={side,0,0}; const double flat=std::hypot(d.x,d.z); const auto [h1,p1]=gazeAt(goal_,eye_);
            double h=heading_; if (flat>.25*std::fabs(d.y)) h+=turnTo(h,std::atan2(d.z,d.x))*(1-near); h+=turnTo(h,h1)*near; const double p=std::max(std::atan2(d.y,flat),-1.25)*(1-near)+p1*near;
            const double k=1-std::exp(-dt*1.2); heading_+=std::clamp(turnTo(heading_,h)*k,-.9*dt,.9*dt); look_=std::clamp(look_+std::clamp((p-look_)*k,-.7*dt,.7*dt),-1.56,1.56);
        }
        if (left-go<.05 && goal_!=Away) { going_=false; way_={}; pace_=0; }
    }
    void fly(double dt) {
        const double free=std::max(room(eye_),1.), full=(fast_ ? std::clamp(free*2.6,20.,400.) : std::clamp(free*.8,4.,120.))*thin(eye_.y); const Turn t=axes();
        const Vec want=t.right*(push_.x*full)+Vec{0,1,0}*(push_.y*full)+t.back*(-push_.z*full); way_=way_+(want-way_)*(1-std::exp(-dt*4)); if (!pushed() && planet::length(way_)<1e-3) way_={};
        const double part=reach_*std::min(1.,dt*7); reach_-=part; if (std::fabs(reach_)<1e-3) reach_=0;
        const Vec go=way_*dt+t.back*-part; const double l=planet::length(go); if (l<1e-7) return;
        const int n=std::clamp(int(std::ceil(l/.8)),1,80); for (int i=0;i<n;++i) { eye_=eye_+go*(1./n); keep(); }
        eye_.x=std::clamp(eye_.x,-kSide,kSide); eye_.z=std::clamp(eye_.z,-kSide,kSide); eye_.y=std::min(eye_.y,900.);
    }
    // Out of the wall along its normal: one slides, nobody sticks.
    void keep() {
        for (int i=0;i<6;++i) {
            const double d=room(eye_); if (d>=kBody) return; const double e=.3;
            const Vec n{room(eye_+Vec{e,0,0})-room(eye_-Vec{e,0,0}),room(eye_+Vec{0,e,0})-room(eye_-Vec{0,e,0}),room(eye_+Vec{0,0,e})-room(eye_-Vec{0,0,e})}; const double l=planet::length(n); if (l<1e-9) { eye_.y+=.3; return; }
            eye_=eye_+n*((kBody-d+.02)/l);
        }
    }
};
} // namespace genesis::world::rime
