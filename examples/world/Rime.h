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
#include "Reach.h"
#include "../planet/Tile.h"
#include <array>

namespace genesis::world::rime {
using planet::Vec;
enum Stop { Away, Glacier, Cloud, Pit, Hollow, Brine, Deep };

class Way {
public:
    struct Turn { Vec right, up, back; };
    static constexpr double kTable=-1150, kBody=1.2, kSide=2600;       // the brine; nearer to a wall than kBody nothing comes; how far to the sides one may fly
    static constexpr double kIn=300;                                    // metres along the way where one comes in: from higher up the ice is pale in the haze
    static constexpr double kLat=31, kLon=0;                            // of the place on the planet; the longitude is counted from the Sun

    bool on() const { return on_; }
    void enter() { *this={}; on_=true; from_=eye_=track(kIn); const auto [h,p]=gaze(kIn); heading_=h; look_=p; }
    /// Anywhere on the planet: by hand, metres over the ground there, looking as before (heading from the east, southwards). The glacier goes on for ever; every piece
    /// of kCell metres of the planet has its own stretch of it, the same each time.
    void enter(double lat, double lon, double R, double high, double heading, double look) {
        *this={}; on_=free_=own_=true; const Vec p=place(lat,lon,R); eye_={p.x,std::clamp(high,3.,kTop-260)+std::max(0.,ground(p)),p.z}; heading_=heading; look_=std::clamp(look,-1.55,1.55);
        for (int i=0;i<200 && room(eye_)<2*kBody;++i) { eye_.y+=6; if (eye_.y>kTop-120) { eye_.y=30; eye_.z*=.7; eye_.x+=90; } }      // not into a cloud: under it or beside it
        from_=eye_;
    }
    static constexpr double kCell=3000, kFar=6000, kTop=900;
    /// Where in the field a place of the planet lies: x eastwards along the glacier, z southwards across it, not far from its middle. Small numbers, for the card counts in floats.
    static Vec place(double lat, double lon, double R) {
        const double north=lat*planet::kPi/180*R, row=std::floor(north/kCell+.5), wide=std::max(std::cos(row*kCell/R),.02)*R, east=lon*planet::kPi/180*wide, column=std::floor(east/kCell+.5);
        Field f; const auto part=[&](int s) { return double(f.luck(int(column),s,int(row))); }; const double x=(part(211)*2-1)*kFar;
        return {x+(x<0 ? -700 : 700)+(east-column*kCell)*.5,0,(part(212)*2-1)*260-(north-row*kCell)*.12};
    }
    static double ground(Vec p) { Field f; return f.swell(float(p.x),float(p.z)); }
    /// By hand anywhere, not on the way through the great hole; and how far one has gone from where one came in, metres to the east and to the south.
    bool free() const { return free_; }
    std::pair<double,double> gone() const { return {eye_.x-from_.x,eye_.z-from_.z}; }
    void leave() { on_=false; }
    /// Stands somewhere else on the glacier, `eye.y` metres over the ice, and looks where it is told, radians.
    void put(Vec eye, double heading, double look) { *this={}; on_=free_=own_=true; since_=9; eye_={eye.x,eye.y+std::max(0.,ground(eye)),eye.z}; heading_=heading; look_=look; keep(); }
    void set(Stop s) { at_=stopAt(s); eye_=track(at_); const auto [h,p]=gazeAt(s,eye_); heading_=h; look_=p; going_=false; goal_=s; way_={}; }
    void to(Stop s) { if (free_ && s!=Away) { hop_=1e-3; next_=s; return; } aside_={}; goal_=s; going_=true; gone_=pace_=0; own_=false; at_=nearest(eye_); off_=eye_-track(at_); push_={}; reach_.left=0; }
    bool going() const { return going_; }
    Stop goal() const { return goal_; }
    bool out() const { return on_ && ((going_ && goal_==Away && !free_ && leaves_>.99) || eye_.y>=kTop-1); }
    /// 1 in the mist one leaves by, and between two places too far apart to fly; 0 when one sees clearly. One comes in without it: the planet turns into the place (World::glaciers).
    double mist() const { const double top=ease((eye_.y-kTop+190)/180); return std::max({free_ || own_ ? top : ease(leaves_),1-ease(since_/1.6),ease(hop_/.9)}); }
    Stop stop() const { return eye_.y>520 ? Away : eye_.y>-20 ? (at_>stopAt(Cloud)-60 ? Cloud : Glacier) : eye_.y>-380 ? Pit : eye_.y>kTable+60 ? Hollow : eye_.y>kTable-12 ? Brine : Deep; }

    void look(double dx, double dy) { heading_+=dx*.0032; look_=std::clamp(look_+dy*.0032,-1.5607,1.5607); own_=true; }
    void stroke(double ahead, double aside, double up, bool fast) { const double l=std::max(1.,std::sqrt(ahead*ahead+aside*aside+up*up)); push_={aside/l,up/l,ahead/l}; fast_=fast; if (pushed()) { going_=false; reach_.left=0; } }
    bool pushed() const { return push_.x!=0 || push_.y!=0 || push_.z!=0; }
    /// `by`: along which look, right, up and ahead of the eyes: to what is seen there.
    void wheel(double f, Vec by={0,0,1}) { going_=false; const Turn t=axes(); reach_.wheel(f,eye_,planet::normalize(t.right*by.x+t.up*by.y+t.back*-by.z),kBody,[this](Vec p) { return room(p); }); }
    bool moving() const { return on_ && (going_ || reach_.left!=0 || planet::length(way_)>1e-3); }
    void step(double dt) {
        if (!on_) return; const Vec was=eye_; since_+=std::min(dt,.1);
        if (hop_>0 && (hop_+=std::min(dt,.1))>=.95) { const Stop s=next_; const Vec there=from_-eye_; enter(); from_=eye_+there; since_=0; to(s); }      // too far to fly: through the mist to the way's beginning
        const double shut=going_ && goal_==Away && !free_ ? std::clamp(1.6-nearest(eye_)/260,0.,1.) : 0; leaves_+=std::clamp(shut-leaves_,-dt*1.2,dt*1.2);
        if (going_ && free_) { pace_=std::min(pace_+60*dt,170.); const double l=pace_*std::min(dt,.1); if (room(eye_+Vec{0,14+l,0})<4*kBody) { if (planet::length(aside_)<.5) aside_=around(eye_); eye_=eye_+aside_*l; } else eye_.y=std::min(eye_.y+l,kTop); keep(); }
        else if (going_) travel(dt); else { fly(dt); at_=nearest(eye_); } speed_=dt>0 ? planet::length(eye_-was)/dt : 0; }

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
    bool on_=false, going_=false, fast_=false, own_=false, free_=false; Stop goal_=Glacier, next_=Glacier; double since_=9, hop_=0, leaves_=0; Vec from_{};
    Vec eye_{}, way_{}, push_{}, off_{}, aside_{}; Reach reach_; double heading_=0, look_=0, gone_=0, speed_=0, pace_=0, at_=0;

    static constexpr int kNodes=16;
    static Vec node(int i) {
        static constexpr std::array<Vec,kNodes> n{Vec{-1500,700,140},{-1050,420,130},{-620,205,30},{-420,70,120},{-250,52,200},{-90,60,60},{-4,18,2},{0,-150,0},{0,-330,0},{-60,-470,10},{-230,-640,20},{-265,-1000,10},{-170,-1128,40},{-87,-1159,80},{-90,-1187,83},{-68,-1206,103}};
        return n[std::size_t(std::clamp(i,0,kNodes-1))];
    }
    static Vec corner(double s) { for (int i=0;i+1<kNodes;++i) { const Vec a=node(i), d=node(i+1)-a; const double l=planet::length(d); if (s<=l || i+2==kNodes) return a+d*std::clamp(s/l,0.,1.); s-=l; } return {}; }
    static double nearest(Vec p) { double best=0, far=1e18, l=0; for (int i=0;i+1<kNodes;++i) { const Vec a=node(i), d=node(i+1)-a; const double n=planet::length(d), t=std::clamp(planet::dot(p-a,d)/(n*n),0.,1.), q=planet::length(p-a-d*t); if (q<far) { far=q; best=l+t*n; } l+=n; } return best; }
    std::pair<double,double> gazeAt(Stop s, Vec e) const { static constexpr Vec at[]={{0,40,0},{420,-20,-40},{-40,215,-270},{-14,-330,8},{400,-690,-70},{420,-1010,-260},{-20,-1212,150}}; const Vec d=at[s]-e; return {std::atan2(d.z,d.x),std::atan2(d.y,std::hypot(d.x,d.z))}; }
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
    // Under a frozen cloud there is no way up: the side where its edge is nearest.
    static Vec around(Vec p) {
        Vec best{1,0,0}; double least=1e9; for (int i=0;i<16;++i) { const double a=i*planet::kPi/8; const Vec d{std::cos(a),0,std::sin(a)}; for (double l=25;l<std::min(least,1300.);l+=25) { bool open=true; for (double y=20;open && p.y+y<kTop;y+=45) open=room(p+d*l+Vec{0,y,0})>12; if (open) { least=l; best=d; } } }
        return best;
    }
    void fly(double dt) {
        const double free=std::max(room(eye_),1.), full=(fast_ ? std::clamp(free*2.6,20.,400.) : std::clamp(free*.8,4.,120.))*thin(eye_.y); const Turn t=axes();
        const Vec want=t.right*(push_.x*full)+Vec{0,1,0}*(push_.y*full)+t.back*(-push_.z*full); way_=way_+(want-way_)*(1-std::exp(-dt*4)); if (!pushed() && planet::length(way_)<1e-3) way_={};
        const Vec go=way_*dt+reach_.step(dt); const double l=planet::length(go); if (l<1e-7) return;
        const int n=std::clamp(int(std::ceil(l/.8)),1,80); for (int i=0;i<n;++i) { eye_=eye_+go*(1./n); keep(); }
        eye_.x=std::clamp(eye_.x,std::min(from_.x,0.)-kSide,std::max(from_.x,0.)+kSide); eye_.z=std::clamp(eye_.z,-kSide,kSide); eye_.y=std::min(eye_.y,kTop);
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
