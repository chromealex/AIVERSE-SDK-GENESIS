#pragma once
// The way of the camera through «Капель», the settlement in the rock of Arrakis (CisternForm.h: the form, CisternLayer.h: the picture). Only numbers, no renderer.
//
//   cistern::Way way;  way.enter();  way.to(cistern::Shore);     // by itself, one movement; a hand on the keys or the wheel takes over
//   way.stroke(ahead,aside,up,fast);  way.look(dx,dy);  way.wheel(-.16);      each frame: way.step(dt)
//   way.eye(), way.axes();  way.out(): the camera is at the mouth again and leaves
//
// Metres; x east, y north, z up, as in CisternForm.h. Headings from the north by the east, radians.
#include "CisternForm.h"
#include "Reach.h"

namespace genesis::world::cistern {
using planet::Vec;
enum Stop { Away, Shore, Water, Ring };

class Way {
public:
    struct Turn { Vec right, up, back; };
    static constexpr double kBody=.5;       // nearer to a wall nothing comes
    static constexpr int kNodes=13;
    bool on() const { return on_; }
    void enter() { *this=Way{}; on_=true; since_=0; eye_=track(0); const auto [h,p]=toward(track(5)-eye_); heading_=h; look_=p; }
    void leave() { on_=false; }
    void set(Stop s) { on_=true; at_=stopAt(s); eye_=track(at_); const auto [h,p]=gazeAt(s); heading_=h; look_=p; going_=false; goal_=s; since_=9; }
    void put(Vec eye, double heading, double look) { *this=Way{}; on_=true; since_=9; eye_=eye; heading_=heading; look_=look; keep(); }
    void to(Stop s) { goal_=s; going_=true; gone_=pace_=0; own_=false; at_=nearest(eye_); off_=eye_-track(at_); push_={}; reach_.left=0; }
    bool going() const { return going_; }
    Stop goal() const { return goal_; }
    Stop stop() const { return eye_.z>7.4 && eye_.x>-24 ? Ring : std::hypot(eye_.x,eye_.y)<14 && eye_.z<4 ? Water : Shore; }
    bool out() const { return on_ && since_>1 && ((going_ && goal_==Away && at_<.6) || (!going_ && eye_.x<-75.3)); }
    /// How dark it is while one comes in out of the daylight, 0..1.
    double dark() const { return 1-ease(float(since_/1.1)); }

    void look(double dx, double dy) { heading_+=dx*.0032; look_=std::clamp(look_+dy*.0032,-1.55,1.55); own_=true; }
    void stroke(double ahead, double aside, double up, bool fast) { const double l=std::max(1.,std::sqrt(ahead*ahead+aside*aside+up*up)); push_={aside/l,ahead/l,up/l}; fast_=fast; if (pushed()) { going_=false; reach_.left=0; } }
    bool pushed() const { return push_.x!=0 || push_.y!=0 || push_.z!=0; }
    /// by: the look through the pointer, right, up and ahead.
    void wheel(double f, Vec by={0,0,1}) { going_=false; const Turn t=axes(); reach_.wheel(f,eye_,planet::normalize(t.right*by.x+t.up*by.y+t.back*-by.z),kBody,[this](Vec p) { return room(p); }); }
    bool moving() const { return on_ && (going_ || reach_.left!=0 || planet::length(way_)>1e-3); }
    void step(double dt) { if (!on_) return; dt=std::min(dt,.1); since_+=dt; const Vec was=eye_; if (going_) travel(dt); else { fly(dt); at_=nearest(eye_); } speed_=dt>0 ? planet::length(eye_-was)/dt : 0; }

    Vec eye() const { return eye_; }
    double heading() const { return heading_; }
    double pitch() const { return look_; }
    double speed() const { return speed_; }
    Turn axes() const { const Vec a{std::sin(heading_)*std::cos(look_),std::cos(heading_)*std::cos(look_),std::sin(look_)}, right{std::cos(heading_),-std::sin(heading_),0}, back=a*-1.; return {right,planet::cross(back,right),back}; }
    double room(Vec p) const { return field_.room({float(p.x),float(p.y),float(p.z)}); }
    Vec track(double s) const { Vec sum{}; const double w=std::min({2.2,std::max(s,0.)+.2,std::max(length()-s,0.)+.2}); for (int i=-3;i<=3;++i) sum=sum+corner(s+w*i/3); return sum*(1./7); }
    double stopAt(Stop s) const { static constexpr int k[]={0,5,8,12}; double l=0; for (int i=0;i<k[s];++i) l+=planet::length(node(i+1)-node(i)); return l; }
    double length() const { return stopAt(Ring); }

private:
    bool on_=false, going_=false, fast_=false, own_=false; Stop goal_=Shore; double since_=9; Reach reach_; Field field_; Vec eye_{}, way_{}, push_{}, off_{}; double heading_=0, look_=0, gone_=0, speed_=0, pace_=0, at_=0;
    static Vec node(int i) {
        static constexpr std::array<Vec,kNodes> n{Vec{-76,-21,8.6},{-62,-24.5,7},{-48,-18.5,5.2},{-37,-17.5,3.6},{-27.5,-13,3.2},{-20.5,-8.5,3.4},{-16,-3,2.6},{-9,-4,1.5},{-1.5,-3.5,1.15},{9,-2,3.4},{18,4,8},{23,14,11.6},{25,20,13.1}}; return n[std::size_t(std::clamp(i,0,kNodes-1))];
    }
    static Vec corner(double s) { for (int i=0;i+1<kNodes;++i) { const Vec a=node(i), d=node(i+1)-a; const double l=planet::length(d); if (s<=l || i+2==kNodes) return a+d*std::clamp(s/l,0.,1.); s-=l; } return {}; }
    static double nearest(Vec p) { double best=0, far=1e18, l=0; for (int i=0;i+1<kNodes;++i) { const Vec a=node(i), d=node(i+1)-a; const double n=planet::length(d), t=std::clamp(planet::dot(p-a,d)/(n*n),0.,1.), q=planet::length(p-a-d*t); if (q<far) { far=q; best=l+t*n; } l+=n; } return best; }
    static std::pair<double,double> toward(Vec d) { return {std::atan2(d.x,d.y),std::atan2(d.z,std::hypot(d.x,d.y))}; }
    std::pair<double,double> gazeAt(Stop s) const { static constexpr Vec at[]={{-90,-20,9},{6,15,8.2},{16,22,7},{-12,-4,5}}; return toward(at[s]-eye_); }
    static double turnTo(double from, double to) { return std::remainder(to-from,2*planet::kPi); }
    void travel(double dt) {
        const double goal=stopAt(goal_), side=goal>at_ ? 1 : -1, left=std::fabs(goal-at_), want=std::min({(gone_+2)*.8,left*.5+.15,eye_.x<-34 ? 6. : 3.8});
        const double v=pace_=pace_<want ? std::min(want,pace_+(want*.7+1)*dt) : std::max(want,pace_-(pace_*.9+1)*dt), go=std::min(v*dt,left); gone_+=go; at_+=side*go; off_=off_*std::exp(-dt*1.1); eye_=track(at_)+off_; if (planet::length(off_)>.05) keep();
        if (!own_) {
            const double near=std::exp(-left/8); Vec d=track(at_+side*std::clamp(v*.9,2.5,7.))-track(at_); if (planet::length(d)<1e-6) d={0,side,0}; const auto [h0,p0]=toward(d); const auto [h1,p1]=gazeAt(goal_);
            const double h=heading_+turnTo(heading_,h0)*(1-near)+turnTo(heading_,h1)*near, p=p0*(1-near)*.6+p1*near, k=1-std::exp(-dt*1.6); heading_+=std::clamp(turnTo(heading_,h)*k,-.9*dt,.9*dt); look_=std::clamp(look_+std::clamp((p-look_)*k,-.7*dt,.7*dt),-1.55,1.55);
        }
        if (left-go<.02 && goal_!=Away) { going_=false; way_={}; pace_=0; }
    }
    void fly(double dt) {
        const double full=std::clamp(std::max(room(eye_),.6)*(fast_ ? 3.2 : 1.3),fast_ ? 4. : 1.6,fast_ ? 16. : 6.); const Turn t=axes(); const Vec want=t.right*(push_.x*full)+t.back*(-push_.y*full)+Vec{0,0,1}*(push_.z*full); way_=way_+(want-way_)*(1-std::exp(-dt*4)); if (!pushed() && planet::length(way_)<1e-3) way_={};
        const Vec go=way_*dt+reach_.step(dt); const double l=planet::length(go); if (l<1e-7) return; const int n=std::clamp(int(std::ceil(l/.3)),1,60); for (int i=0;i<n;++i) { eye_=eye_+go*(1./n); keep(); } eye_.z=std::min(eye_.z,27.);
    }
    // Out of the wall along its normal: one slides, nobody sticks.
    void keep() {
        for (int i=0;i<8;++i) { const double d=room(eye_), e=.15; if (d>=kBody) return; const Vec n{room(eye_+Vec{e,0,0})-room(eye_-Vec{e,0,0}),room(eye_+Vec{0,e,0})-room(eye_-Vec{0,e,0}),room(eye_+Vec{0,0,e})-room(eye_-Vec{0,0,e})}; const double l=planet::length(n); if (l<1e-9) { eye_=track(nearest(eye_)); return; } eye_=eye_+n*((kBody-d+.01)/l); }
    }
};
} // namespace genesis::world::cistern
