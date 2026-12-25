#pragma once
// The way of the camera through the halls under the icefall of Iven (HoarField.h: the walls, HoarLayer.h: the picture). Only numbers, no renderer.
//
//   hoar::Way way;  way.enter();  way.to(hoar::Lake);     // by itself, one movement; a hand on the keys or the wheel takes over
//   way.stroke(ahead,aside,up,fast);  way.look(dx,dy);  way.wheel(-.16);      each frame: way.step(dt)
//   way.eye(), way.axes();  way.out(): the camera is at the mouth again and leaves
#include "HoarField.h"
#include "Reach.h"
#include "../planet/Tile.h"
#include <array>

namespace genesis::world::hoar {
using planet::Vec;
enum Stop { Away, Tunnel, Hall, Lake, Blue };

class Way {
public:
    struct Turn { Vec right, up, back; };
    static constexpr double kBody=.55, kDry=.45;       // nearer to a wall, and lower over the lake, nothing comes
    static constexpr int kNodes=16;
    bool on() const { return on_; }
    void enter() { *this={}; on_=true; since_=0; eye_=track(0); const Vec d=track(6)-eye_; heading_=std::atan2(d.x,d.z); }
    void leave() { on_=false; }
    void set(Stop s) { at_=stopAt(s); eye_=track(at_); const auto [h,p]=gazeAt(s); heading_=h; look_=p; going_=false; goal_=s; since_=9; }
    void put(Vec eye, double heading, double look) { *this={}; on_=true; since_=9; eye_=eye; heading_=heading; look_=look; keep(); }
    void to(Stop s) { goal_=s; going_=true; gone_=pace_=0; own_=false; at_=nearest(eye_); off_=eye_-track(at_); push_={}; reach_.left=0; }
    bool going() const { return going_; }
    Stop goal() const { return goal_; }
    Stop stop() const { return eye_.z<78 ? Tunnel : eye_.x>44 ? Blue : eye_.z<104 ? Hall : Lake; }
    bool out() const { return on_ && since_>1 && ((going_ && goal_==Away && at_<.6) || eye_.z<-28.5); }

    void look(double dx, double dy) { heading_-=dx*.0032; look_=std::clamp(look_+dy*.0032,-1.55,1.55); own_=true; }
    void stroke(double ahead, double aside, double up, bool fast) { const double l=std::max(1.,std::sqrt(ahead*ahead+aside*aside+up*up)); push_={aside/l,up/l,ahead/l}; fast_=fast; if (pushed()) { going_=false; reach_.left=0; } }
    bool pushed() const { return push_.x!=0 || push_.y!=0 || push_.z!=0; }
    /// by: the look through the pointer, right, up and ahead.
    void wheel(double f, Vec by={0,0,1}) { going_=false; const Turn t=axes(); reach_.wheel(f,eye_,planet::normalize(t.right*by.x+t.up*by.y+t.back*-by.z),kBody,[this](Vec p) { return room(p); }); }
    bool moving() const { return on_ && (going_ || reach_.left!=0 || planet::length(way_)>1e-3); }
    void step(double dt) { if (!on_) return; dt=std::min(dt,.1); since_+=dt; const Vec was=eye_; if (going_) travel(dt); else { fly(dt); at_=nearest(eye_); } speed_=dt>0 ? planet::length(eye_-was)/dt : 0; }

    Vec eye() const { return eye_; }
    double heading() const { return heading_; }
    double pitch() const { return look_; }
    double speed() const { return speed_; }
    /// heading 0 looks into the glacier (z), a quarter turn to the left along x
    Turn axes() const { const Vec a{std::sin(heading_)*std::cos(look_),std::sin(look_),std::cos(heading_)*std::cos(look_)}, right{-std::cos(heading_),0,std::sin(heading_)}, back=a*-1.; return {right,planet::cross(back,right),back}; }
    static double room(Vec p) { Field f; return std::min(double(f.hoar(vec3(float(p.x),float(p.y),float(p.z)))),p.y+kBody-kDry); }
    Vec track(double s) const { Vec sum{}; const double w=std::min({2.5,std::max(s,0.)+.2,std::max(length()-s,0.)+.2}); for (int i=-3;i<=3;++i) sum=sum+corner(s+w*i/3); return sum*(1./7); }
    double stopAt(Stop s) const { static constexpr int k[]={0,3,9,11,15}; double l=0; for (int i=0;i<k[s];++i) l+=planet::length(node(i+1)-node(i)); return l; }
    double length() const { return stopAt(Blue); }

private:
    bool on_=false, going_=false, fast_=false, own_=false; Stop goal_=Hall; double since_=9; Reach reach_; Vec eye_{}, way_{}, push_{}, off_{}; double heading_=0, look_=0, gone_=0, speed_=0, pace_=0, at_=0;
    static Vec node(int i) {
        if (i<=8) { Field f; const double z=-26+13.5*i; return {f.axis(float(z)),f.base(float(z))+1.1,z}; }      // the tunnel
        static constexpr std::array<Vec,7> n{Vec{1,3.6,93},{7,2.0,108},{11,1.5,123},{17,2.6,138},{32,3.6,152},{49,3.9,169},{61,4.6,181}}; return n[std::size_t(std::min(i,kNodes-1)-9)];
    }
    static Vec corner(double s) { for (int i=0;i+1<kNodes;++i) { const Vec a=node(i), d=node(i+1)-a; const double l=planet::length(d); if (s<=l || i+2==kNodes) return a+d*std::clamp(s/l,0.,1.); s-=l; } return {}; }
    static double nearest(Vec p) { double best=0, far=1e18, l=0; for (int i=0;i+1<kNodes;++i) { const Vec a=node(i), d=node(i+1)-a; const double n=planet::length(d), t=std::clamp(planet::dot(p-a,d)/(n*n),0.,1.), q=planet::length(p-a-d*t); if (q<far) { far=q; best=l+t*n; } l+=n; } return best; }
    static std::pair<double,double> toward(Vec d) { return {std::atan2(d.x,d.z),std::atan2(d.y,std::hypot(d.x,d.z))}; }
    std::pair<double,double> gazeAt(Stop s) const { static constexpr Vec at[]={{0,5,-60},{3,4.6,30},{-2,6.2,118},{-12,5.5,112},{76,6.5,197}}; return toward(at[s]-eye_); }
    static double turnTo(double from, double to) { return std::remainder(to-from,2*planet::kPi); }
    void travel(double dt) {
        const double goal=stopAt(goal_), side=goal>at_ ? 1 : -1, left=std::fabs(goal-at_), want=std::min({(gone_+2)*.8,left*.5+.15,eye_.z<80 ? 7.5 : 4.2});
        const double v=pace_=pace_<want ? std::min(want,pace_+(want*.7+1)*dt) : std::max(want,pace_-(pace_*.9+1)*dt), go=std::min(v*dt,left); gone_+=go; at_+=side*go; off_=off_*std::exp(-dt*1.1); eye_=track(at_)+off_; if (planet::length(off_)>.05) keep();
        if (!own_) {
            const double near=std::exp(-left/7); Vec d=track(at_+side*std::clamp(v*.9,2.5,7.))-track(at_); if (planet::length(d)<1e-6) d={0,0,side}; const auto [h0,p0]=toward(d); const auto [h1,p1]=gazeAt(goal_);
            const double h=heading_+turnTo(heading_,h0)*(1-near)+turnTo(heading_,h1)*near, p=p0*(1-near)+p1*near, k=1-std::exp(-dt*1.6); heading_+=std::clamp(turnTo(heading_,h)*k,-.9*dt,.9*dt); look_=std::clamp(look_+std::clamp((p-look_)*k,-.7*dt,.7*dt),-1.55,1.55);
        }
        if (left-go<.02 && goal_!=Away) { going_=false; way_={}; pace_=0; }
    }
    void fly(double dt) {
        const double full=std::clamp(std::max(room(eye_),.6)*(fast_ ? 3.2 : 1.3),fast_ ? 4. : 1.6,fast_ ? 16. : 6.); const Turn t=axes(); const Vec want=t.right*(push_.x*full)+Vec{0,1,0}*(push_.y*full)+t.back*(-push_.z*full); way_=way_+(want-way_)*(1-std::exp(-dt*4)); if (!pushed() && planet::length(way_)<1e-3) way_={};
        const Vec go=way_*dt+reach_.step(dt); const double l=planet::length(go); if (l<1e-7) return; const int n=std::clamp(int(std::ceil(l/.25)),1,80); for (int i=0;i<n;++i) { eye_=eye_+go*(1./n); keep(); } eye_.y=std::min(eye_.y,24.);
    }
    // Out of the wall along its normal: one slides, nobody sticks.
    void keep() {
        for (int i=0;i<8;++i) { const double d=room(eye_); if (d>=kBody) return; const double e=.12; const Vec n{room(eye_+Vec{e,0,0})-room(eye_-Vec{e,0,0}),room(eye_+Vec{0,e,0})-room(eye_-Vec{0,e,0}),room(eye_+Vec{0,0,e})-room(eye_-Vec{0,0,e})}; const double l=planet::length(n); if (l<1e-9) return; eye_=eye_+n*((kBody-d)*1.05/l); }
    }
};
} // namespace genesis::world::hoar
