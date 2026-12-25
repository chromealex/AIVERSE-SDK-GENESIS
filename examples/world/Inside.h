#pragma once
// The way into an icy moon and the camera in there: down the crack of a geyser or an invented bored shaft, through the ice, across the ocean to its bed. Only numbers,
// no renderer; what the walls look like is InsideLayer.h, their shape InsideField.h.
//
//   inside::Way way;  way.enter(*inside::moon("enceladus"), 30, heading, look);     // from 30 m over the mouth
//   way.to(inside::Bed);                                          // by itself, one movement; a hand on the keys or the wheel takes over
//   way.stroke(ahead,aside,up,fast);  way.look(dx,dy);  way.wheel(-.16);      each frame: way.step(dt)
//   way.eye(), way.axes(), way.reading();  way.out(): the camera has come out of the mouth
//
// Another moon is another row of kMoons. How sure its numbers are, says docs/inside.md.
#include "InsideField.h"
#include "Reach.h"
#include "../planet/Tile.h"
#include <array>
#include <string_view>

namespace genesis::world::inside {
using planet::Vec;

struct Moon {
    const char* id;
    double lat, lon, azimuth;           // of the mouth, degrees east; the way of the crack there from north to east
    double ice, ocean, core;            // thickness of the ice here, depth of the water below it, radius of the rock, m
    double gravity, gravityBed;         // m/s2, at the surface and at the bed
    double iceDensity, seaDensity;      // kg/m3
    double warm, cold;                  // C: the sea, the ice walls at the surface
    int jet;                            // its geyser in planet/Plumes.h, -1: none; where that file is there, it says the place better
    double halfWide;                    // of the way down, m, as drawn
    bool open;                          // a crack that is known to let water out; else a shaft bored by nobody yet: the page must call it invented
    bool bored() const { return !open; }
    /// Water stands in an open crack or shaft as high as it lifts the ice.
    double table() const { return -ice*(1-iceDensity/seaDensity); }
    double bed() const { return -ice-ocean; }
};
inline constexpr Moon kMoons[]={
    // Mouth: jet 32 of Porco et al. 2014 on Baghdad Sulcus. Ice, core: Park et al. 2024, Hemingway and Mittal 2019, Čadek et al. 2016.
    {"enceladus",-82.83,-25.54,8,5000,47000,200e3,.113,.129,920,1030,0,-73,32,1.7,true},
    // No crack of Europa is known to be open, so the way is a shaft, 3 km beside the crack that the page draws its unconfirmed plumes at.
    // Ice: Levin et al. 2025 (Juno) 29 +- 10 km, 5 less with salt; the bed is quiet, as Byrne et al. 2026 expect.
    {"europa",-4.91,114.96,336,24800,96000,1440e3,1.314,1.43,920,1040,-3,-160,-1,1.7,false},
};
inline const Moon* moon(std::string_view id) { for (const auto& m:kMoons) if (id==m.id) return &m; return nullptr; }

enum Stop { Mouth, Table, Ceiling, Bed };

class Way {
public:
    struct Turn { Vec right, up, back; };
    static constexpr double kBody=.34;          // no wall comes nearer to the eye, m
    static constexpr double kFar=3000;          // one may stray so far from the mouth

    bool on() const { return on_; }
    const Moon& at() const { return *moon_; }
    /// heading: radians from the way of the crack towards +z; look: up from the level.
    void enter(const Moon& m, double height, double heading, double look) { enter(m,Vec{0,std::max(height,0.),0},heading,look); }
    void enter(const Moon& m, Vec eye, double heading, double look) {
        *this={}; on_=true; moon_=&m; field_=fieldOf(m); eye_=eye; heading_=heading; look_=look; to(Table);
    }
    static Field fieldOf(const Moon& m, int hall=0) { const double low=hall==2 ? -m.ice : 0; Field f; f.iCave={float(m.table()-low),float(-m.ice-low),float(m.bored() ? -m.halfWide : m.halfWide),float(-low)}; return f; }
    void leave() { on_=false; }
    /// At a place, for stills and links.
    void put(Vec eye, double heading, double look) { eye_=eye; heading_=heading; look_=look; going_=false; }
    /// Once, when the camera has come out over the mouth.
    bool out() const { return on_ && leaving_ && eye_.y>=kOver-.6; }
    void to(Stop s) { goal_=s; going_=true; gone_=0; from_=eye_; pace_=0; leaving_=s==Mouth; push_={}; }
    bool going() const { return going_; }
    bool leaving() const { return leaving_; }
    /// It comes up no higher than this for now: the ground outside is not ready to be seen.
    void lid(double y) { lid_=y; }
    /// From here on by hand alone: whoever flew into a crack by themselves goes on flying.
    void free() { going_=leaving_=false; gone_=0; own_=true; }
    Stop goal() const { return goal_; }
    /// Where the eye is: the last stop passed on the way down.
    Stop stop() const { return eye_.y>moon_->table()+60 && eye_.y>-40 ? Mouth : eye_.y>-moon_->ice ? Table : eye_.y>moon_->bed()+400 ? Ceiling : Bed; }

    void look(double dx, double dy) { heading_+=dx*.0032; look_=std::clamp(look_+dy*.0032,-kUp,kUp); own_=true; }
    void stroke(double ahead, double aside, double up, bool fast) {
        const double l=std::max(1.,std::sqrt(ahead*ahead+aside*aside+up*up)); push_={aside/l,up/l,ahead/l}; fast_=fast; if (pushed()) { going_=leaving_=false; reach_.left=0; }
    }
    bool pushed() const { return push_.x!=0 || push_.y!=0 || push_.z!=0; }
    /// `by`: along which look, right, up and ahead of the eyes: to what is seen there.
    void wheel(double f, Vec by={0,0,1}) { going_=leaving_=false; const Turn t=axes(); reach_.wheel(f,eye_,planet::normalize(t.right*by.x+t.up*by.y+t.back*-by.z),kBody,[this](Vec p) { return room(p); }); }
    bool moving() const { return on_ && (going_ || reach_.left!=0 || planet::length(way_)>1e-3); }

    void step(double dt) {
        if (!on_) return;
        const Vec was=eye_;
        if (going_) travel(dt); else swim(dt);
        const double v=dt>0 ? planet::length(eye_-was)/dt : 0, want=std::clamp((v-35)/160,0.,1.); rush_+=(want-rush_)*(1-std::exp(-dt*(want>rush_ ? 5 : 3))); if (rush_<1e-3 && want<=0) rush_=0;
        speed_=dt>0 ? (eye_.y-was.y)/dt : 0;
    }

    Vec eye() const { return eye_; }
    double heading() const { return heading_; }
    double pitch() const { return look_; }
    Turn axes() const {
        const Vec a{std::cos(heading_),0,std::sin(heading_)}, up{0,1,0}, right=planet::normalize(planet::cross(a,up)), back=(a*std::cos(look_)+up*std::sin(look_))*-1.;
        return {right,planet::cross(back,right),back};
    }
    /// 0..1: so fast that a wall is a streak; its detail is not drawn then and nothing flickers.
    double rush() const { return rush_; }
    double climb() const { return speed_; }         // m/s upwards
    bool wet() const { return eye_.y<moon_->table(); }
    /// Which room is drawn, and the height its floats count from.
    int hall() const { return hallAt(*moon_,eye_.y); }
    static int hallAt(const Moon& m, double y) { return y<-m.ice-m.ocean*.5 ? 1 : m.bored() && y<-m.ice+2000 ? 2 : 0; }
    static double floorOf(const Moon& m, int hall) { return hall==1 ? m.bed() : hall==2 ? -m.ice : 0; }
    double floorOf(int hall) const { return floorOf(*moon_,hall); }
    double room(Vec p) const { return room(*moon_,p); }
    static double room(const Moon& m, Vec p) {
        const int hall=hallAt(m,p.y); Field g=fieldOf(m,hall); const bool deep=hall==1; const vec3 q(float(p.x),float(p.y-floorOf(m,hall)),float(p.z));
        if (p.y>2) return 1e3;
        return deep ? g.roomBed(q) : g.roomTop(q);
    }
    /// The way of the camera between the stops: free of walls, held by a test.
    Vec track(double y) const {
        Field f=field_; const auto& m=*moon_; const double k=ease01((-m.ice+9-y)/14), b=ease01((-m.ice-60-y)/(m.ocean-120));
        const Vec c=ceiling(), d=floor(); const double z=f.midst(0,float(std::max(y,-m.ice)));
        return {(c.x+(d.x-c.x)*b)*k,y,z+(c.z+(d.z-c.z)*b-z)*k};
    }
    Vec ceiling() const { return {0,-moon_->ice-5,Field(field_).midst(0,float(-moon_->ice))+16.5}; }
    Vec floor() const { return moon_->bored() ? Vec{-9,moon_->bed()+1.5,-8} : Vec{-20,moon_->bed()+15,14}; }

    struct Reading { double depth=0, pressure=0, temperature=0, ice=0, water=0, bed=0; bool wet=false; Stop stop=Mouth; };
    /// depth: under the surface of the ice, m; pressure, Pa; ice: left below or gone above; water: over the eye; bed: metres down to it.
    Reading reading() const {
        const auto& m=*moon_; Reading r; r.depth=std::max(-eye_.y,0.); r.wet=wet(); r.stop=stop(); r.bed=eye_.y-m.bed(); r.ice=std::max(m.ice+eye_.y,0.);
        r.water=r.wet ? m.table()-eye_.y : 0; const double k=std::clamp(r.depth/-m.bed(),0.,1.), g=m.gravity+(m.gravityBed-m.gravity)*k*.5;
        r.pressure=r.wet ? 611+m.seaDensity*g*r.water : 611*std::clamp(r.depth/-m.table(),0.,1.);      // over the water: from the triple point to nothing
        r.temperature=r.wet ? m.warm : m.cold+(m.warm-m.cold)*std::pow(std::clamp(r.depth/-m.table(),0.,1.),.35); return r;
    }

private:
    static constexpr double kUp=1.5607, kOver=45;
    const Moon* moon_=&kMoons[0]; Field field_{};
    bool on_=false, going_=false, fast_=false, leaving_=false, own_=false; Stop goal_=Table;
    Vec eye_{}, from_{}, way_{}, push_{};
    Reach reach_; double heading_=0, look_=0, gone_=0, rush_=0, speed_=0, pace_=0, held_=0, lid_=1e9;

    static double ease01(double t) { t=std::clamp(t,0.,1.); return t*t*(3-2*t); }
    static double turnTo(double from, double to) { return std::remainder(to-from,2*planet::kPi); }
    // Speed grows with the way gone and falls with the way left, so forty-seven kilometres take little longer than five.
    void travel(double dt) {
        const auto& m=*moon_; const double high[]={std::min(kOver,lid_),m.table()+9,ceiling().y,floor().y}, y1=high[goal_]; if (!gone_ && !pace_) own_=false;
        dt=std::min(dt,.1); const double side=y1>eye_.y ? 1 : -1;
        // From somewhere else in the crack or the sea first back to the way.
        const Vec on=track(eye_.y); Vec off=eye_-on; const bool tight=eye_.y>-m.ice-3 && eye_.y<(side<0 ? 6 : 2);
        if (tight && std::fabs(off.x)>.5) { const double pull=eye_.y>2 ? 60 : 14; eye_.x-=std::clamp(off.x,-pull*dt,pull*dt); Field f=field_; eye_.z+=(f.midst(float(eye_.x),float(eye_.y))-eye_.z)*(1-std::exp(-dt*3)); keep(); return; }
        off=off*std::exp(-dt*1.1);
        const bool over=side<0 && eye_.y>0; if (over) gone_=std::min(gone_,4.);      // slowly through the mouth, from however high
        const double left=std::fabs(y1-eye_.y), want=std::min(over ? 5+eye_.y*1.3 : (gone_+2.2)*1.05,left*.85+.25), v=pace_=std::min(want,pace_+(want+4)*dt*2), go=std::min(v*dt,eye_.y>5 && side<0 ? std::min(left,eye_.y-4) : left);
        gone_+=go; const double y=eye_.y+side*go; eye_=track(y)+Vec{off.x,0,off.z};
        // The eyes: down the shaft on the way, at each stop towards what is there. A hand that turns the head keeps it.
        if (!own_) {
            const double near=std::exp(-left/(goal_==Bed ? 60 : 22)); double h=heading_, p=side<0 ? -1.12 : .95;
            const Vec at=goal_==Bed && m.bored() ? Vec{2.5,m.bed()+1.2,3} : goal_==Bed ? Vec{1,m.bed()+14,0} : goal_==Ceiling ? eye_+Vec{5,2.7,8.7} : goal_==Table && m.bored() ? Vec{1.6,m.table()-3,0} : goal_==Table ? Vec{14,m.table()-3,field_.midst(14,float(m.table()))} : Vec{};
            if (goal_==Mouth) p=side>0 ? .95-near*1.2 : p;
            if (goal_==Mouth) h+=turnTo(h,planet::kPi)*near;      // along the crack, to where the geysers stand
            if (goal_!=Mouth) { const Vec d=at-eye_; const double h1=std::atan2(d.z,d.x), p1=std::atan2(d.y,std::hypot(d.x,d.z)); h+=turnTo(h,h1)*near; if (eye_.y>-m.ice) { Field f=field_; h+=turnTo(h,std::atan2(f.midst(8,float(eye_.y))-eye_.z,8.))*(1-near); } p+=(p1-p)*near; }
            const double k=1-std::exp(-dt*1.1); heading_+=turnTo(heading_,h)*k; look_=std::clamp(look_+(p-look_)*k,-kUp,kUp);
        }
        if (left-go<.02 && goal_!=Mouth) { going_=false; way_={}; pace_=0; }
    }
    void swim(double dt) {
        const double free=std::max(room(eye_),.4), full=fast_ ? std::clamp(free*2.6,5.,600.) : std::clamp(free*.7,1.4,40.); const Turn t=axes(); const Vec up{0,1,0};
        // Between walls metres apart the way down is long: who holds the key for up or down goes faster and faster, to forty metres a second.
        held_=hall()!=1 && free<4 && std::fabs(push_.y)>.5 ? held_+dt : 0; const double sink=std::max(full,std::min(40.,full*(1+std::max(held_-1.2,0.)*5)));
        const Vec want=t.right*(push_.x*full)+up*(push_.y*sink)+t.back*(-push_.z*full); way_=way_+(want-way_)*(1-std::exp(-dt*4)); if (!pushed() && planet::length(way_)<1e-3) way_={};
        const Vec go=way_*dt+reach_.step(dt); const double l=planet::length(go); if (l<1e-7) return;
        const int n=std::clamp(int(std::ceil(l/.25)),1,64);
        for (int i=0;i<n;++i) { eye_=eye_+go*(1./n); keep(); }
        if (eye_.y>1) { to(Mouth); own_=true; }
    }
    // Out of the wall along its normal: one slides, nobody sticks.
    void keep() {
        eye_.x=std::clamp(eye_.x,-kFar,kFar); eye_.z=std::clamp(eye_.z,-kFar,kFar);
        for (int i=0;i<4;++i) {
            const double d=room(eye_); if (d>=kBody) return; const double e=.12;
            const Vec n{room(eye_+Vec{e,0,0})-room(eye_-Vec{e,0,0}),room(eye_+Vec{0,e,0})-room(eye_-Vec{0,e,0}),room(eye_+Vec{0,0,e})-room(eye_-Vec{0,0,e})}; const double l=planet::length(n); if (l<1e-9) return;
            eye_=eye_+n*((kBody-d+.01)/l);
        }
    }
};
} // namespace genesis::world::inside
