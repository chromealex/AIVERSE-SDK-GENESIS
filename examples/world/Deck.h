#pragma once
// The way of the camera inside the Death Star. Its places stand on levels that know nothing of each other, one file each: Hangar.h, Command.h, Core.h, Gun.h and those of
// Levels.h. A lift goes from any level to any other; the shaft of the exhaust port goes over into that of the reactor by itself. Only numbers, no renderer.
//
//   deck::Way way;  way.enter(eye, heading, look, radius);  way.to(deck::Reactor);     // by itself, one movement; a hand on the keys or the wheel takes over
//   way.stroke(ahead,aside,up,fast);  way.look(dx,dy);  way.wheel(-.16);      each frame: way.wait(theLevelToComeIsNotReady); way.step(dt)
//   way.eye(), way.axes(), way.level();  way.out(): the camera has come out of an opening
//
// To add a place: a stop at the end of Stop, its node with that stop in kNodes, where one looks there in kGaze, its name in DECKS (world.js), `go` and `inner` in films.js.
#include "Levels.h"
#include "../planet/Tile.h"
#include <array>
#include <vector>

namespace genesis::world::deck {
using planet::Vec;
enum Stop { Mouth, Hangar, Duel, Booth, Reactor, Prison, Rubbish, Abyss, Tractor, GreatHangar, SmallHangar, Meeting, Port, Bridge, Gunnery, Barrel, Towers, Blades, Cabin, kStops, kNoStop=kStops };
/// Hangar 327; the cells and the press; the chasm, the lifts and the column of the tractor beam; the great hangar; the small one; the bridge and the council; the shaft of the port; the reactor; the great gun; the hall of the seven blades.
enum Level { kFront, kWard, kWell, kDock, kBay, kCommand, kDuct, kCore, kGun, kSeven, kLevels };
/// An opening in the floor of the great trench, the last one in that of the narrow trench: its longitude and latitude, degrees, its height and half its width, metres; how far in the room behind it ends. wide 0: the level has none.
struct Gate { double lon, high, wide, deep, lat=0; };
inline constexpr Gate kGates[kLevels]={{20,13,21,75},{20,0,0,0},{20,0,0,0},{24,40,46,248},{22,9,10,42},{20,0,0,0},{90,2,1,24,72},{20,0,0,0},{20,0,0,0},{20,0,0,0}};
/// Middle of the lift's floor on a level, and where its door looks, a turn from +x towards +z. On the level of the reactor x counts from the middle of the station. No lift: the shaft of the port.
struct Lift { double x, z, yaw; };
inline constexpr Lift kLifts[kLevels]={{115,3.95,-planet::kPi/2},{0,0,0},{0,0,0},{266,0,planet::kPi},{56,0,planet::kPi},{0,0,0},{-1e6,0,0},{20,10.95,-planet::kPi/2},{0,0,0},{0,0,0}};

// The ways are one tree. Of a level the first node is where one comes in: in its lift, the hub of level 0 being over all others; the port hangs on the shaft of the reactor. up: the number,
// within the level, of the node nearer to that one. round: how wide the way turns there, metres. mid: x counts from the middle of the station.
struct Node { int level, up; double x, y, z, round=3; Stop stop=kNoStop; bool mid=false; int parent=-1; };
inline constexpr int kHub=5;            // the lift on level 0
namespace tree {
inline constexpr Node kPlan[]={
    // hangar 327
    {kFront,-1,-90,8.5,0,3,Mouth},{kFront,0,4,10.4,3},{kFront,1,64.8,15.4,12.9,3,Hangar},{kFront,2,68,5,6,2},{kFront,3,69,1.75,0,2},{kFront,7,115,1.65,3.95,.3},{kFront,4,84,1.7,0,3,Duel},{kFront,6,115,1.7,0,1},
    {kFront,6,79.3,1.7,4.6,1},{kFront,8,79.3,1.7,8.6,1},{kFront,9,79.3,14.7,28.9,1},{kFront,10,77,14.7,29.4,.8},{kFront,11,77,14.7,13.5,1},{kFront,12,74.4,14.75,1.2,.8},{kFront,13,70.75,14.75,.6,.8,Booth},
    // the cells and the press
    {kWard,-1,0,1.65,0,.3},{kWard,0,2.9,1.7,-.5,.8},{kWard,1,4,1.75,-3.2,1.2},{kWard,2,8.9,1.8,-3.2,1.5},{kWard,3,11.2,2.3,-.3,1},{kWard,4,38.2,2.45,.35,3,Prison},{kWard,5,66.9,2.4,0,.5},{kWard,6,67.2,1.95,1.05,.35},{kWard,7,67.2,-11.2,15,.35},{kWard,8,63.6,-12.9,15,.4,Rubbish},
    // the chasm and the column
    {kWell,-1,0,1.65,0,.3},{kWell,0,4.1,1.65,0,1.2},{kWell,1,5.37,1.65,9.65,3},{kWell,2,9.10,1.65,18.65,3,Towers},{kWell,3,15.02,1.65,26.38,3},{kWell,4,22.75,1.65,32.30,3},{kWell,5,31.75,1.65,36.03,3},{kWell,6,42,1.65,37.1,2},{kWell,7,64.2,1.7,37,3,Abyss},{kWell,8,104,1.65,37},{kWell,9,119.6,1.75,37,.6,Tractor},
    // the great hangar
    {kDock,-1,266,1.65,0,.3},{kDock,0,244,1.8,0,1},{kDock,1,226,7,20},{kDock,2,197,9,25,3,GreatHangar},{kDock,3,130,11,17},{kDock,4,6,14,0},{kDock,5,-90,14,0,3,Mouth},
    // the small one
    {kBay,-1,56,1.65,0,.3},{kBay,0,41,1.8,0,.8},{kBay,1,38.5,3.4,-7.5,2,SmallHangar},{kBay,2,12,5,-6.5},{kBay,3,3,4.6,0},{kBay,4,-90,6,0,3,Mouth},
    // the bridge and the council
    {kCommand,-1,0,1.65,0,.3},{kCommand,0,9,1.75,0,.5},{kCommand,1,13,1.8,-.3,.8},{kCommand,2,14,1.9,-2.6,1,Meeting},{kCommand,3,16.6,1.8,-5.6,1.5},{kCommand,4,23.4,1.8,-5.6,1.5},{kCommand,5,26.9,1.75,-.4,1},{kCommand,6,33,1.8,0,1},{kCommand,7,36.4,2,-1.2,1,Bridge},
    // the reactor, and the shaft that comes from the port
    {kCore,-1,20,1.65,10.95,.3,kNoStop,true},{kCore,0,20,1.75,2,1,kNoStop,true},{kCore,1,29,3.4,0,3,kNoStop,true},{kCore,2,44,3.2,0,3,Reactor,true},{kCore,2,300,4.2,0},
    // the port
    {kDuct,-1,300-kJoin,4.2,0},{kDuct,0,92,3.6,0,2},{kDuct,1,55,2.6,0,2},{kDuct,2,22,1.1,0,1,Port},{kDuct,3,0,1,0,.5},{kDuct,4,-90,1,0,3,Mouth},
    // the great gun
    {kGun,-1,0,1.65,0,.3},{kGun,0,4,1.75,0,.5},{kGun,1,5.4,1.8,-.7,.5,Gunnery},{kGun,2,8,1.7,0,.6},{kGun,3,16,1.7,0,.5},{kGun,4,21,1.8,-1.6,1,Barrel},
    // the hall of the seven blades
    {kSeven,-1,0,1.65,0,.3},{kSeven,0,7,1.7,0,.8},{kSeven,1,13,1.8,0,1},{kSeven,2,23.5,1.9,0,2,Blades}};
inline constexpr int kCount=int(sizeof kPlan/sizeof *kPlan);
struct All { Node at[kCount]; int first[kLevels]; };
constexpr All grow() {
    All a{}; for (int l=0;l<kLevels;++l) a.first[l]=-1; for (int i=0;i<kCount;++i) { a.at[i]=kPlan[i]; if (a.first[kPlan[i].level]<0) a.first[kPlan[i].level]=i; }
    int join=-1; for (int i=0;i<kCount;++i) if (kPlan[i].level==kCore && !kPlan[i].mid) join=i;      // the end of the shaft in Core.h that the port goes over into
    for (int i=0;i<kCount;++i) { const Node& n=kPlan[i]; a.at[i].parent=n.up>=0 ? a.first[n.level]+n.up : n.level==kFront ? -1 : n.level==kDuct ? join : kHub; } return a;
}
inline constexpr All kAll=grow();
} // namespace tree
inline constexpr int kCount=tree::kCount, kCabin=kHub; inline constexpr const auto& kNodes=tree::kAll.at;
/// The node in the cabin on each level, -1: it has no lift.
constexpr std::array<int,kLevels> doorsOf() { std::array<int,kLevels> d{}; for (int l=0;l<kLevels;++l) d[l]=l==kFront ? kHub : kLifts[l].x<-1e5 ? -1 : tree::kAll.first[l]; return d; }
inline constexpr std::array<int,kLevels> kDoors=doorsOf();
/// Which way one looks at a stop: to this place. On the level of the reactor x counts from the middle of the station.
constexpr Vec gazeOf(Stop s) {
    switch (s) {
        case Hangar: return {37.4,5.67,5.4}; case Duel: return {115,1.6,0}; case Booth: return {32,1,1};
        case Prison: return {60,1.9,-.5}; case Rubbish: return {73.4,-14.1,15};
        case Abyss: return {88,-8,35}; case Tractor: return {126,1.35,37}; case Towers: return {34,4.4,34};
        case GreatHangar: return {120,9,-8}; case SmallHangar: return {22,4.6,1.2};
        case Meeting: return {21,1.35,.6}; case Bridge: return {57,2.1,0};
        case Reactor: return {0,0,0}; case Port: return {200,4,0};
        case Gunnery: return {9.4,1.1,3}; case Barrel: return {40,3,34}; case Blades: return {40,3.2,0};
        default: return {-400,0,0};
    }
}
/// The first node with this stop; Mouth belongs to three levels, Cabin to all with a lift. -1: not built yet.
constexpr int nodeOf(Stop s, int level=0) { if (s==Cabin) return kDoors[level]>=0 ? kDoors[level] : kDoors[kCore]; int any=-1; for (int i=0;i<kCount;++i) if (kNodes[i].stop==s) { if (kNodes[i].level==level) return i; if (any<0) any=i; } return any; }
/// The level whose opening one goes in by to reach a stop.
constexpr int entryOf(Stop s) { const int n=nodeOf(s), l=n<0 ? 0 : kNodes[n].level; return l==kDock || l==kBay || l==kDuct ? l : 0; }
/// The buttons of the lift from the top, levels 1 to 7 of the station: the place each leads to and its stop. Several places may lie on one level: the small hangar is on that of the great one, the hall of the seven blades on that of the bridge. What is there says LEVELS in films.js.
struct Button { int level; Stop stop; };
inline constexpr Button kButtons[]={{kCommand,Bridge},{kDock,GreatHangar},{kFront,Hangar},{kWell,Towers},{kWard,Prison},{kGun,Gunnery},{kCore,Reactor}};
inline constexpr int kButtonCount=int(sizeof kButtons/sizeof *kButtons);
inline int buttonOf(int level) { if (level==kBay) level=kDock; if (level==kSeven) level=kCommand; for (int i=0;i<kButtonCount;++i) if (kButtons[i].level==level) return i; return -1; }

class Way {
public:
    struct Turn { Vec right, up, back; };
    static constexpr double kHall=8000, kFrames=264, kStep=24, kBody=.34;     // radius of the hall of the reactor; where the frames of the tunnel begin and how far apart they stand

    bool on() const { return on_; }
    int level() const { return level_; }
    const Gate& opening() const { return kGates[std::size_t(level_)]; }
    /// radius: metres from the opening to the middle of the station. level: whose opening it is.
    void enter(Vec eye, double heading, double look, double radius, int level=0) { *this={}; on_=true; level_=level; eye_=eye; heading_=heading; look_=look; middle_=kFrames+kStep*std::round((radius-kHall-kFrames)/kStep)+kHall; }
    void leave() { on_=false; }
    /// At a stop at once, for stills.
    void set(Stop s) { going_=false; trip_={}; out_=0; way_=push_={}; reach_=0; goal_=s; const int k=nodeOf(s,level_); level_=kNodes[k].level; eye_=at(k); const auto [h,p]=gazeAt(s,eye_); heading_=h; look_=p; door_=s==Cabin; trip_.at(buttonOf(level_)); }
    void to(Stop s) { if (nodeOf(s,level_)<0) return; goal_=s; going_=true; own_=false; push_={}; reach_=0; out_=0; if (!trip_.on()) plan(); else again_=true; }
    bool going() const { return going_; }
    Stop goal() const { return goal_; }
    /// The level the lift goes to, or will on this way; its walls and lamps are made while the doors are still shut.
    int next() const { if (trip_.on()) return to_; for (std::size_t i=leg_+1;going_ && i<legs_.size();++i) return legs_[i].level; return level_; }
    void wait(bool yes) { wait_=yes; }
    bool leaving() const { return going_ && goal_==Mouth; }
    bool out() const { return on_ && opening().wide>0 && eye_.x<-70 && (leaving() || !going_); }
    /// The opening may be in the picture: what is seen through it is the scene outside.
    bool gate() const {
        const Gate& g=opening(); if (!on_ || g.wide<=0 || eye_.x>g.deep+92) return false;
        if (eye_.x<8) return true;
        const Vec to=axes().back*-1; for (double y=0;y<=g.high;y+=g.high/4) for (double z=-g.wide;z<=g.wide;z+=g.wide/4) { const Vec d=Vec{0,y,z}-eye_; if (planet::dot(d,to)>.50*planet::length(d)) return true; }
        return false;
    }
    double middle() const { return middle_; }
    /// Metres of the station over the eye. The cells lie 400 m under hangar 327 (Wookieepedia), the bridge and the council near the surface over the dish; for the rest no source has a number.
    double depth() const { static constexpr double k[kLevels]={0,400,2600,0,0,60,0,0,9000,40}; return eye_.x+k[level_]; }
    /// The last stop passed on the way in.
    Stop stop() const {
        const double x=eye_.x; if (aboard()) return Cabin; if (opening().wide>0 && x<0) return Mouth;
        switch (level_) {
            case kFront: return x<78.5 && eye_.y>11 && x>68 ? Booth : x<76 ? Hangar : Duel;
            case kWard: return eye_.y<-9 ? Rubbish : Prison;
            case kWell: return x<48 ? Towers : x<106 ? Abyss : Tractor;
            case kDock: return GreatHangar;
            case kBay: return SmallHangar;
            case kCommand: return x<29 ? Meeting : Bridge;
            case kDuct: return Port;
            case kGun: return x<14 ? Gunnery : Barrel;
            case kSeven: return Blades;
        }
        return Reactor;
    }

    void look(double dx, double dy) { heading_+=dx*.0032; look_=std::clamp(look_+dy*.0032,-1.5607,1.5607); own_=true; }
    void stroke(double ahead, double aside, double up, bool fast) { const double l=std::max(1.,std::sqrt(ahead*ahead+aside*aside+up*up)); push_={aside/l,up/l,ahead/l}; fast_=fast; if (pushed()) { going_=false; reach_=0; out_=0; } }
    bool pushed() const { return push_.x!=0 || push_.y!=0 || push_.z!=0; }
    void wheel(double f) { going_=false; out_=0; reach_-=f*(2+std::min(room(eye_)*2.5,60.)); }
    bool moving() const { return on_ && (going_ || trip_.on() || out_>0 || trip_.held()>=0 || door_!=(near() ? 1 : 0) || (level_==kWard && eye_.y<-6) || (bridge_>0 && bridge_<1) || reach_!=0 || planet::length(way_)>1e-3); }
    void step(double dt) {
        if (!on_) return;
        press_=.5-.5*std::cos((clock_=std::fmod(clock_+dt,40.))*planet::kPi/20); doors(dt); span(dt);
        const Vec was=eye_; const int before=level_; if (trip_.on()) ride(dt); else { trip_.step(dt,false); trip_.at(buttonOf(level_)); if (out_>0) leaveCabin(dt); else if (going_) travel(dt); else { fly(dt); if (level_==kDuct && eye_.x>300-kJoin+4) join(kCore); else if (level_==kCore && eye_.x<290) join(kDuct); } }
        const double v=dt>0 && level_==before ? planet::length(eye_-was)/dt : 0, want=std::clamp((v-60)/300,0.,1.); rush_+=(want-rush_)*(1-std::exp(-dt*(want>rush_ ? 5 : 3))); if (rush_<1e-3 && want<=0) rush_=0;
        speed_=v;
    }

    /// Where one can go from here: a stop and the farthest place on the way to it that is in sight. One that is reached has none. lift: the way there is a ride.
    struct Sign { Stop stop; Vec at; bool lift=false; };
    std::vector<Sign> signs() const {
        std::vector<Sign> out; if (!on_ || trip_.on() || (eye_.x<0 && opening().wide>0)) return out;
        const auto add=[&](Stop s, int goal, bool lift) { Vec from; int child; if (planet::length(at(goal)-eye_)<(lift ? 1.2 : 7)) return; const auto way=route(goal,from,child);
            for (std::size_t i=way.size();i-->0;) if (const Vec p=at(way[i]);kNodes[way[i]].level==level_ && planet::length(p-eye_)>2.5 && seen(p)) { out.push_back({s,p,lift}); return; } };
        const int first=tree::kAll.first[level_]; for (int s=Hangar;s<Cabin;++s) if (const int n=nodeOf(Stop(s));n>=0 && kNodes[n].level==level_ && Stop(s)!=stop() && hall()!=1) add(Stop(s),n,false);
        if (level_==kDuct) add(Reactor,first+1,false);
        else if (hall()!=1) add(Cabin,kDoors[level_],true);
        if (opening().wide>0 && eye_.x<3000) add(Mouth,nodeOf(Mouth,level_),false);
        return out;
    }
    Vec eye() const { return eye_+Vec{0,trip_.jolt(),0}; }

    // ---- the lift (Lift.h)
    /// A place, or a direction when far is false, in the axes of the cabin of this level: x out of its door.
    Vec inCabin(Vec p, bool far=true) const { const Lift l=liftOf(level_); if (far) p=p-Vec{l.x,0,l.z}; const double c=std::cos(l.yaw), s=std::sin(l.yaw); return {p.x*c+p.z*s,p.y,-p.x*s+p.z*c}; }
    /// The eye stands in the cabin.
    bool aboard() const { if (kDoors[level_]<0) return false; const Vec e=inCabin(eye_); return e.x<1.25 && e.x>-1.6 && std::fabs(e.z)<1.5 && e.y>0 && e.y<2.6; }
    /// The button in the direction to (of the rooms), -1: none is there, or the lift goes already.
    int buttonAt(Vec to) const { if (!on_ || kDoors[level_]<0 || trip_.on()) return -1; const Vec e=inCabin(eye_), d=inCabin(to,false); return lift::board({e.x,e.y,e.z},{d.x,d.y,d.z},kButtonCount,door_); }
    void hover(int button) { hover_=button; }
    int hovered() const { return hover_; }
    /// A hand presses a button: the doors shut and the lift goes; that of this level lets one out. False: it goes already, or nobody is there to press.
    bool press(int button) {
        if (!on_ || button<0 || button>=kButtonCount || trip_.on() || kDoors[level_]<0 || inCabin(eye_).x>3.4) return false;
        trip_.push(button); going_=false; own_=false; push_=way_={}; reach_=0; legs_.clear(); leg_=0; if (button==buttonOf(level_)) { out_=1e-6; return true; }
        to_=kButtons[button].level; trip_.go(buttonOf(level_),button); const Vec e=inCabin(eye_); if (e.x>.6) drawn_=true; return true;
    }
    const lift::Trip& trip() const { return trip_; }
    double door() const { return door_; }
    vec4 panel() const { return {float(kButtonCount),float(lift::pitch(kButtonCount)),float(trip_.held()),float(trip_.down())}; }
    vec4 lamps() const { return {float(trip_.where()),float(trip_.on() ? trip_.to() : -1),float(hover_),float(trip_.run())}; }
    double heading() const { return heading_; }
    double pitch() const { return look_; }
    double speed() const { return speed_; }
    /// 0..1: so fast that frames of the tunnel are a streak; they are not drawn one by one then and nothing flickers.
    double rush() const { return rush_; }
    Turn axes() const { const Vec a{std::cos(heading_),0,std::sin(heading_)}, up{0,1,0}, right{-std::sin(heading_),0,std::cos(heading_)}, back=(a*std::cos(look_)+up*std::sin(look_))*-1.; return {right,planet::cross(back,right),back}; }
    /// The room that is drawn and where its x counts from.
    int hall() const { return hallAt(eye_.x); }
    int hallAt(double x) const { return level_!=kCore ? 0 : x<kFrames+936 ? 0 : x>middle_-kHall-1200 ? 2 : 1; }
    double from(int hall, double x) const { return hall==0 ? 0 : hall==2 ? middle_-kHall : kFrames+kStep*std::floor((x-kFrames)/kStep); }
    double from() const { return from(hall(),eye_.x); }
    /// How far the doors of the lift stand open, how near the walls of the press are, 0..1; how fast the lift goes, 0..1, and what of its way is left over whole lamps.
    vec4 state() const { return {float(door_),float(level_==kWell ? bridge_ : press_),float(trip_.speed()),0}; }
    double room(Vec p) const {
        if (opening().wide>0 && p.x<-10) return std::max(-10-p.x,.5); const auto ask=[&](auto f) { f.dRoom=state(); f.dPanel=panel(); return double(f.room(vec3(float(p.x),float(p.y),float(p.z)))); };
        switch (level_) { case kFront: return ask(Front{}); case kWard: return ask(Ward{}); case kWell: return ask(Well{}); case kDock: return ask(Dock{}); case kBay: return ask(Bay{}); case kCommand: return ask(Command{}); case kDuct: return ask(Duct{}); case kGun: return ask(Gun{}); case kSeven: return ask(Seven{}); }
        const int h=hallAt(p.x); Core f; f.dPlan={float(h),0,0,0}; f.dRoom=state(); f.dPanel=panel(); return f.room(vec3(float(p.x-from(h,p.x)),float(p.y),float(p.z)));
    }

private:
    Vec at(int i) const { const Node& n=kNodes[i]; return {n.mid ? middle_-kHall+n.x : n.x,n.y,n.z}; }
    struct Leg {
        int level=0; bool last=false; std::vector<Vec> at; std::vector<double> round, far;      // far: metres of way up to each point
        double length() const { return far.empty() ? 0 : far.back(); }
        Vec corner(double s) const {
            std::size_t i=0; while (i+2<at.size() && s>far[i+1]) ++i; if (at.size()<2) return at[0]; const double l=std::max(far[i+1]-far[i],1e-9), t=std::clamp((s-far[i])/l,0.,1.); return at[i]+(at[i+1]-at[i])*t;
        }
        /// Rounded at its corners: free of walls, held by a test.
        Vec track(double s) const {
            std::size_t i=0; while (i+2<at.size() && s>far[i+1]) ++i; double w=3; if (at.size()>1) w=round[i]+(round[i+1]-round[i])*std::clamp((s-far[i])/std::max(far[i+1]-far[i],1e-9),0.,1.);
            w=std::min(w,std::min(std::max(s,0.),std::max(length()-s,0.)+w)+.25); Vec sum{}; for (int k=-3;k<=3;++k) sum=sum+corner(std::clamp(s+w*k/3,0.,length())); return sum*(1./7);
        }
        void add(Vec p, double r) { far.push_back(at.empty() ? 0 : far.back()+planet::length(p-at.back())); at.push_back(p); round.push_back(r); }
    };
    // From where the eye is to the goal: to the nearest way of this level, along it, by the lift if need be.
    void plan() {
        Vec from; int child; const std::vector<int> way=route(nodeOf(goal_,level_),from,child);
        legs_.clear(); leg_=0; Leg l; l.level=level_; l.add(from,.5);
        for (const int k:way) { const Node& n=kNodes[k]; if (n.level!=l.level) { legs_.push_back(l); l={}; l.level=n.level; } l.add(at(k),n.round); } l.last=true; legs_.push_back(l); start();
    }
    /// The nodes between the eye and one of them; from: where the eye comes on the way, child: the farther end of that piece.
    std::vector<int> route(int goal, Vec& from, int& child) const {
        double best=1e18; child=goal; from=eye_;
        for (int i=0;i<kCount;++i) { const Node& n=kNodes[i]; if (n.level!=level_ || n.parent<0 || kNodes[n.parent].level!=level_) continue; const Vec a=at(n.parent), b=at(i);
            const Vec d=b-a; const double t=std::clamp(planet::dot(eye_-a,d)/planet::dot(d,d),0.,1.), q=planet::length(eye_-a-d*t); if (q<best) { best=q; child=i; from=a+d*t; } }
        std::vector<int> down, way; for (int i=goal;i>=0;i=kNodes[i].parent) down.push_back(i);
        const auto among=[&](int i) { return std::find(down.begin(),down.end(),i); }; auto it=among(child); int i=child; if (it==down.end()) { while ((it=among(i=kNodes[i].parent))==down.end()) way.push_back(i); }
        for (;;) { way.push_back(*it); if (it==down.begin()) break; --it; }
        for (std::size_t k=1;k+1<way.size();++k) if (way[k]==kCabin && kNodes[way[k-1]].level && kNodes[way[k+1]].level) way.erase(way.begin()+std::ptrdiff_t(k));      // the lift does not stop at the hub
        return way;
    }
    /// Nothing stands between the eye and a place.
    bool seen(Vec p) const {
        const Vec d=p-eye_; const double l=planet::length(d); double t=.05; for (int i=0;i<90 && t<l-.4;++i) { const double r=room(eye_+d*(t/l)); if (r<.02) return false; t+=std::max(r,.04); } return t>=l-.4 || t>150;
    }
    void start() { gone_=pace_=at_=0; off_=eye_-legs_[leg_].track(0); }
    /// Where the lift stands on a level.
    Lift liftOf(int level) const { Lift l=kLifts[level]; if (level==kCore) l.x+=middle_-kHall; return l; }
    // The bridge over the chasm slides out while the way leads over it or somebody is above the void, and in again behind them.
    void span(double dt) {
        const double x=eye_.x; bool on=x>64.6 && x<85.4 && std::fabs(eye_.z-37)<6 && std::fabs(eye_.y)<9; if (level_==kWell && going_ && !trip_.on() && x>52 && x<98) { const double to=legs_[leg_].at.back().x; on|=(to-75)*(x-75)<0 && std::fabs(to-x)>4; }
        bridge_=std::clamp(bridge_+(level_==kWell && on ? dt : -dt)/1.6,0.,1.); }
    Vec cabin() const { const Lift l=liftOf(level_); return {l.x,1.65,l.z}; }
    Vec outOf(double x, double y=1.65) const { const Lift l=liftOf(level_); return {l.x+x*std::cos(l.yaw),y,l.z+x*std::sin(l.yaw)}; }
    bool near() const { return planet::length(eye_-cabin())<12; }
    // Shut behind one who rides, never on somebody in the doorway.
    void doors(double dt) { const double v=dt/.32; const bool open=trip_.on() ? trip_.open() || drawn_ : near(); door_=std::clamp(door_+(open ? v : -v),0.,1.); }
    void ride(double dt) {
        if (drawn_) { const Vec to=outOf(.2)-eye_; const double l=planet::length(to); eye_=eye_+to*std::min(1.,dt*3.2/std::max(l,1e-6)); if (inCabin(eye_).x>.75) return; drawn_=false; }
        if (trip_.step(dt,wait_)) {
            const Lift a=liftOf(level_), b=liftOf(to_); const auto turned=[&](Vec v) { const double c=std::cos(b.yaw-a.yaw), s=std::sin(b.yaw-a.yaw); return Vec{v.x*c-v.z*s,v.y,v.x*s+v.z*c}; };
            eye_=turned(eye_-Vec{a.x,0,a.z})+Vec{b.x,0,b.z}; heading_=turnTo(0,heading_+b.yaw-a.yaw); level_=to_;
        }
        { const Vec to=outOf(-.25)-eye_; eye_=eye_+to*(1-std::exp(-dt*1.2)); }      // to the middle, a little off the doors
        if (!own_ && trip_.seconds()>.55) face(kLifts[level_].yaw,.16*trip_.speed(),dt,2.4);
        if (!trip_.done()) return; if (again_) { again_=false; plan(); } else if (going_ && leg_+1<legs_.size()) { ++leg_; start(); } else { going_=false; out_=1e-6; }
    }
    // Two steps out of the door, to see where one has come. Any hand on the keys or the wheel stops it.
    void leaveCabin(double dt) {
        const double was=ease(out_/2.6); out_+=dt; const double k=ease(out_/2.6), part=was<1 ? (k-was)/(1-was) : 1; eye_=eye_+(outOf(2.7)-eye_)*std::clamp(part,0.,1.); keep(); if (!own_) face(kLifts[level_].yaw,0,dt,2.4); if (out_>=2.6) out_=0;
    }
    // The shaft of the port and the tunnel are one tube there: the way changes its level at full speed.
    bool joined(int to) const { return (level_==kDuct && to==kCore) || (level_==kCore && to==kDuct); }
    void join(int to) { if (wait_) return; eye_.x+=to==kDuct ? -kJoin : kJoin; level_=to; if (!going_) return; const double v=pace_, g=gone_; ++leg_; start(); pace_=v; gone_=g; }
    void face(double h, double p, double dt, double quick=1.5) { const double k=1-std::exp(-dt*quick); heading_+=std::clamp(turnTo(heading_,h)*k,-1.4*dt,1.4*dt); look_=std::clamp(look_+(p-look_)*k,-1.56,1.56); }

    bool on_=false, going_=false, fast_=false, own_=false, wait_=false, again_=false, drawn_=false; int hover_=-1; lift::Trip trip_; Stop goal_=Hangar; int level_=0, to_=0; std::vector<Leg> legs_; std::size_t leg_=0;
    Vec eye_{}, way_{}, push_{}, off_{}; double heading_=0, look_=0, gone_=0, reach_=0, rush_=0, speed_=0, pace_=0, middle_=79000, at_=0, out_=0, door_=0, press_=0, clock_=0, bridge_=0;

    std::pair<double,double> gazeAt(Stop s, Vec e) const {
        if (s==Cabin) return {turnTo(0,kLifts[level_].yaw+planet::kPi),std::atan2(1.54-e.y,1.4)};      // the board
        Vec a=gazeOf(s); if (s==Mouth) a.y=e.y; if (s==Reactor) a.x+=middle_; const Vec d=a-e; return {std::atan2(d.z,d.x),std::atan2(d.y,std::hypot(d.x,d.z))};
    }
    static double ease(double t) { t=std::clamp(t,0.,1.); return t*t*(3-2*t); }
    static double turnTo(double from, double to) { return std::remainder(to-from,2*planet::kPi); }
    void travel(double dt) {
        dt=std::min(dt,.1); const Leg& l=legs_[leg_]; const double goal=l.length(), left=goal-at_, x=eye_.x, side=l.at.back().x>x ? 1 : -1, free=room(eye_);
        const bool shaft=level_==kCore && x<middle_-kHall-10; const double most=opening().wide>0 && x<-2 ? 6+std::fabs(x)*.5 : shaft ? 1e9 : level_==kCore ? std::clamp(2.5+free*2.4,3.2,30.) : level_==kFront ? 11 : std::clamp(2.5+free*2.4,3.2,24.);
        const double want=std::min({(gone_+2.2)*1.05,l.last || !joined(legs_[leg_+1].level) ? left*.85+.2 : 1e9,most,5+std::max(shaft ? side<0 ? x-kFrames : middle_-kHall-x : 1e9,0.)*.8}), v=pace_=std::min(want,pace_+(want*1.2+4)*dt); const double go=std::min(v*dt,left);
        gone_+=go; at_+=go; off_=off_*std::exp(-dt*1.1); eye_=l.track(at_)+off_; if (planet::length(off_)>.05) keep();
        if (!own_) {      // the head goes ahead of the way, and at a stop to what is there
            const double near=std::exp(-left/(l.last ? level_==kFront || level_==kCore ? 9. : 4. : .8)); Vec d=l.track(std::min(at_+std::clamp(v*.9,level_==kFront || level_==kCore ? 5. : 1.6,60.),goal))-l.track(at_); if (planet::length(d)<1e-3) d=axes().back*-1; double h=heading_;
            const auto [h1,p1]=l.last ? gazeAt(goal_,eye_) : joined(legs_[leg_+1].level) ? std::pair{level_==kDuct ? 0. : planet::kPi,0.} : std::pair{kLifts[level_].yaw,0.}; h+=turnTo(h,std::atan2(d.z,d.x))*(1-near); h+=turnTo(h,h1)*near; face(h,std::atan2(d.y,std::hypot(d.x,d.z))*(1-near)+p1*near,dt);
        }
        if (left-go<.02) { if (!l.last && joined(legs_[leg_+1].level)) join(legs_[leg_+1].level); else if (!l.last) { to_=legs_[leg_+1].level; trip_.go(buttonOf(level_),buttonOf(to_)); drawn_=false; } else if (goal_!=Mouth) { going_=false; way_={}; pace_=0; } }
    }
    void fly(double dt) {
        const double free=std::max(room(eye_),.4), full=fast_ ? std::clamp(free*2.6,6.,level_==kCore ? 2400. : 900.) : std::clamp(free*.7,1.6,level_==kCore ? 160. : 40.); const Turn t=axes();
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
