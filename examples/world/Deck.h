#pragma once
// The way of the camera inside the Death Star: through the opening of a hangar, along a corridor, over a bridge in a shaft, down a tunnel to the reactor in the middle.
// Only numbers, no renderer; the walls are DeckField.h, the picture DeckLayer.h.
//
//   deck::Way way;  way.enter(eye, heading, look, radius);  way.to(deck::Reactor);     // by itself, one movement; a hand on the keys or the wheel takes over
//   way.stroke(ahead,aside,up,fast);  way.look(dx,dy);  way.wheel(-.16);      each frame: way.step(dt)
//   way.eye(), way.axes();  way.out(): the camera has come out of the opening
//
// The film shows the hangar, corridors and the shaft; how they lie to each other, the tunnel and the reactor are made up, and the page says so.
#include "DeckField.h"
#include "../planet/Tile.h"
#include <array>

namespace genesis::world::deck {
using planet::Vec;
enum Stop { Mouth, Hangar, Corridor, Shaft, Reactor };

class Way {
public:
    struct Turn { Vec right, up, back; };
    static constexpr double kLat=0, kLon=20;            // of the opening, degrees: in the floor of the great trench, on the day side
    static constexpr double kHall=900, kFrames=264, kStep=24, kBody=.34;     // radius of the hall of the reactor; where the frames of the tunnel begin and how far apart they stand
    static constexpr double kHigh=22, kWide=30;         // of the opening: its height and half its width

    bool on() const { return on_; }
    /// radius: metres from the opening to the middle of the station.
    void enter(Vec eye, double heading, double look, double radius) { *this={}; on_=true; eye_=eye; heading_=heading; look_=look; middle_=kFrames+kStep*std::round((radius-kHall-kFrames)/kStep)+kHall; }
    void leave() { on_=false; }
    void put(Vec eye, double heading, double look) { eye_=eye; heading_=heading; look_=look; going_=false; way_={}; }
    /// At a stop at once, for stills.
    void set(Stop s) { const auto k=stopAt(s); eye_=track(k); const auto [h,p]=gazeAt(s,eye_); heading_=h; look_=p; going_=false; goal_=s; way_={}; }
    void to(Stop s) { goal_=s; going_=true; gone_=pace_=0; own_=false; at_=nearest(eye_); off_=eye_-track(at_); push_={}; reach_=0; }
    bool going() const { return going_; }
    Stop goal() const { return goal_; }
    bool leaving() const { return going_ && goal_==Mouth; }
    bool out() const { return on_ && eye_.x<-70 && (leaving() || !going_); }
    /// The opening may be in the picture: what is seen through it is the scene outside.
    bool gate() const {
        if (!on_ || eye_.x>202) return false;
        if (eye_.x<8) return true;
        const Vec to=axes().back*-1; for (double y=0;y<=kHigh;y+=kHigh/4) for (double z=-kWide;z<=kWide;z+=kWide/4) { const Vec d=Vec{0,y,z}-eye_; if (planet::dot(d,to)>.50*planet::length(d)) return true; }
        return false;
    }
    double middle() const { return middle_; }
    /// The last stop passed on the way in.
    Stop stop() const { return eye_.x<0 ? Mouth : eye_.x<108 ? Hangar : eye_.x<196 ? Corridor : eye_.x<middle_-kHall-60 ? Shaft : Reactor; }

    void look(double dx, double dy) { heading_+=dx*.0032; look_=std::clamp(look_+dy*.0032,-1.5607,1.5607); own_=true; }
    void stroke(double ahead, double aside, double up, bool fast) { const double l=std::max(1.,std::sqrt(ahead*ahead+aside*aside+up*up)); push_={aside/l,up/l,ahead/l}; fast_=fast; if (pushed()) { going_=false; reach_=0; } }
    bool pushed() const { return push_.x!=0 || push_.y!=0 || push_.z!=0; }
    void wheel(double f) { going_=false; reach_-=f*(2+std::min(room(eye_)*2.5,60.)); }
    bool moving() const { return on_ && (going_ || reach_!=0 || planet::length(way_)>1e-3); }
    void step(double dt) {
        if (!on_) return;
        const Vec was=eye_; if (going_) travel(dt); else fly(dt);
        const double v=dt>0 ? planet::length(eye_-was)/dt : 0, want=std::clamp((v-60)/300,0.,1.); rush_+=(want-rush_)*(1-std::exp(-dt*(want>rush_ ? 5 : 3))); if (rush_<1e-3 && want<=0) rush_=0;
        speed_=v;
    }

    Vec eye() const { return eye_; }
    double heading() const { return heading_; }
    double pitch() const { return look_; }
    double speed() const { return speed_; }
    /// 0..1: so fast that frames of the tunnel are a streak; they are not drawn one by one then and nothing flickers.
    double rush() const { return rush_; }
    Turn axes() const { const Vec a{std::cos(heading_),0,std::sin(heading_)}, up{0,1,0}, right{-std::sin(heading_),0,std::cos(heading_)}, back=(a*std::cos(look_)+up*std::sin(look_))*-1.; return {right,planet::cross(back,right),back}; }
    /// The room that is drawn and where its x counts from.
    int hall() const { return hallAt(eye_.x); }
    int hallAt(double x) const { return x<kFrames+936 ? 0 : x>middle_-kHall-1200 ? 2 : 1; }
    double from(int hall, double x) const { return hall==0 ? 0 : hall==2 ? middle_ : kFrames+kStep*std::floor((x-kFrames)/kStep); }
    double from() const { return from(hall(),eye_.x); }
    double room(Vec p) const { const int h=hallAt(p.x); if (p.x<-10) return std::max(-10-p.x,.5); Field f; f.dPlan={float(h),0,0,0}; return f.deck(vec3(float(p.x-from(h,p.x)),float(p.y),float(p.z))); }

    /// The way through all rooms by its length, rounded at its corners: free of walls, held by a test.
    Vec track(double s) const { Vec sum{}; const double w=std::min(3.,std::max(s,0.)+.5); for (int i=-3;i<=3;++i) sum=sum+corner(s+w*i/3); return sum*(1./7); }
    double stopAt(Stop s) const { static constexpr int k[]={0,2,5,8,14}; double l=0; for (int i=0;i<k[s];++i) l+=planet::length(node(i+1)-node(i)); return l; }

private:
    bool on_=false, going_=false, fast_=false, own_=false; Stop goal_=Hangar;
    Vec eye_{}, way_{}, push_{}, off_{}; double heading_=0, look_=0, gone_=0, reach_=0, rush_=0, speed_=0, pace_=0, middle_=79000, at_=0;

    static constexpr int kNodes=15;
    Vec node(int i) const {
        const std::array<Vec,kNodes> n{Vec{-90,11,0},{4,10,0},{16,6,15},{78,3,8},{100,1.75,0},{118,1.7,0},{196,1.7,0},{207,1.75,0},{216,1.75,1.2},{224,1.7,6.4},{230,1.75,7.9},{236,1.7,6.4},{245,1.8,0},{300,4.2,0},{middle_-kHall+110,34,0}};
        return n[std::size_t(std::clamp(i,0,kNodes-1))];
    }
    Vec corner(double s) const { for (int i=0;i+1<kNodes;++i) { const Vec a=node(i), d=node(i+1)-a; const double l=planet::length(d); if (s<=l || i+2==kNodes) return a+shift(d,i)*std::clamp(s/l,0.,1.)+lift(i,std::clamp(s,0.,l),l); s-=l; } return {}; }
    // In the tunnel the way keeps its height and rises only in the hall.
    Vec shift(Vec d, int i) const { return i==kNodes-2 ? Vec{d.x,0,0} : d; }
    Vec lift(int i, double s, double l) const { return i==kNodes-2 ? Vec{0,(34-4.2)*ease(1-(l-s)/75),0} : Vec{}; }
    double nearest(Vec p) const {
        double best=0, far=1e18, l=0; for (int i=0;i+1<kNodes;++i) { const Vec a=node(i), d=shift(node(i+1)-a,i); const double n=planet::length(d), t=std::clamp(planet::dot(p-a,d)/(n*n),0.,1.), q=planet::length(p-a-d*t); if (q<far) { far=q; best=l+t*planet::length(node(i+1)-a); } l+=planet::length(node(i+1)-a); } return best;
    }
    std::pair<double,double> gazeAt(Stop s, Vec e) const {
        const Vec at[]={{-400,11,0},{74,5.5,-9},{170,1.6,0},{240,-30,22},{middle_,0,0}}; const Vec d=at[s]-e; return {std::atan2(d.z,d.x),std::atan2(d.y,std::hypot(d.x,d.z))};
    }
    static double ease(double t) { t=std::clamp(t,0.,1.); return t*t*(3-2*t); }
    static double turnTo(double from, double to) { return std::remainder(to-from,2*planet::kPi); }
    void travel(double dt) {
        dt=std::min(dt,.1); const double goal=stopAt(goal_), side=goal>at_ ? 1 : -1, left=std::fabs(goal-at_), x=eye_.x;
        const double most=x<-2 ? 6+std::fabs(x)*.5 : x<kFrames+20 ? 11 : x>middle_-kHall-10 ? 30 : 1e9;
        const double want=std::min({(gone_+2.2)*1.05,left*.85+.2,most,5+std::max(kFrames+20<x ? side<0 ? x-kFrames : middle_-kHall-x : 1e9,0.)*.8}), v=pace_=std::min(want,pace_+(want*1.2+4)*dt); const double go=std::min(v*dt,left);
        gone_+=go; at_+=side*go; off_=off_*std::exp(-dt*1.1); eye_=track(at_)+off_; if (planet::length(off_)>.05) keep();
        if (!own_) {      // the head goes ahead of the way, and at a stop to what is there
            const double near=std::exp(-left/9); Vec d=track(at_+side*std::clamp(v*.9,5.,60.))-track(at_); if (planet::length(d)<1e-6) d={side,0,0}; double h=heading_, p=0;
            const auto [h1,p1]=gazeAt(goal_,eye_); h+=turnTo(h,std::atan2(d.z,d.x))*(1-near); h+=turnTo(h,h1)*near; p=std::atan2(d.y,std::hypot(d.x,d.z))*(1-near)+p1*near;
            const double k=1-std::exp(-dt*1.5), turn=std::clamp(turnTo(heading_,h)*k,-1.4*dt,1.4*dt); heading_+=turn; look_=std::clamp(look_+(p-look_)*k,-1.56,1.56);
        }
        if (left-go<.02 && goal_!=Mouth) { going_=false; way_={}; pace_=0; }
    }
    void fly(double dt) {
        const double free=std::max(room(eye_),.4), full=fast_ ? std::clamp(free*2.6,6.,900.) : std::clamp(free*.7,1.6,40.); const Turn t=axes();
        const Vec want=t.right*(push_.x*full)+Vec{0,1,0}*(push_.y*full)+t.back*(-push_.z*full); way_=way_+(want-way_)*(1-std::exp(-dt*4)); if (!pushed() && planet::length(way_)<1e-3) way_={};
        const double part=reach_*std::min(1.,dt*7); reach_-=part; if (std::fabs(reach_)<1e-3) reach_=0;
        const Vec go=way_*dt+t.back*-part; const double l=planet::length(go); if (l<1e-7) return;
        const int n=std::clamp(int(std::ceil(l/.25)),1,80); for (int i=0;i<n;++i) { eye_=eye_+go*(1./n); keep(); }
    }
    // Out of the wall along its normal: one slides, nobody sticks.
    void keep() {
        for (int i=0;i<4;++i) {
            const double d=room(eye_); if (d>=kBody) return; const double e=.08;
            const Vec n{room(eye_+Vec{e,0,0})-room(eye_-Vec{e,0,0}),room(eye_+Vec{0,e,0})-room(eye_-Vec{0,e,0}),room(eye_+Vec{0,0,e})-room(eye_-Vec{0,0,e})}; const double l=planet::length(n); if (l<1e-9) { eye_.y+=.05; return; }
            eye_=eye_+n*((kBody-d+.01)/l);
        }
    }
};
} // namespace genesis::world::deck
