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
#include "Reach.h"
#include "../planet/Tile.h"
#include <algorithm>
#include <array>
#include <vector>

namespace genesis::world::deck {
using planet::Vec;
enum Stop { Mouth, Hangar, Duel, Booth, Reactor, Prison, Rubbish, Abyss, Tractor, GreatHangar, SmallHangar, Meeting, Port, Bridge, Gunnery, Barrel, Towers, Blades, Passage, Cargo, Post, Pipes, Old, Feed, Service, Cabin, kStops, kNoStop=kStops };
/// Hangar 327; the cells and the press; the chasm, the lifts and the column of the tractor beam; the great hangar; the small one; the bridge and the council; the shaft of the port; the reactor; the great gun; the hall of the seven blades.
enum Level { kFront, kWard, kWell, kDock, kBay, kCommand, kDuct, kCore, kGun, kSeven, kWays, kLevels };
/// An opening in the floor of the great trench, the last one in that of the narrow trench: its longitude and latitude, degrees, its height and half its width, metres; how far in the room behind it ends. wide 0: the level has none.
struct Gate { double lon, high, wide, deep, lat=0; };
inline constexpr Gate kGates[kLevels]={{20,13,21,75},{20,0,0,0},{20,0,0,0},{24,40,46,248},{22,9,10,42},{20,0,0,0},{90,2,1,24,72},{20,0,0,0},{20,0,0,0},{20,0,0,0},{20,0,0,0}};
/// Middle of the lift's floor on a level, and where its door looks, a turn from +x towards +z. On the level of the reactor x counts from the middle of the station. No lift: the shaft of the port.
struct Lift { double x, z, yaw; };
inline constexpr Lift kLifts[kLevels]={{115,3.95,-planet::kPi/2},{0,0,0},{0,0,0},{266,0,planet::kPi},{56,0,planet::kPi},{0,0,0},{-1e6,0,0},{20,10.95,-planet::kPi/2},{0,0,0},{0,0,0},{-1e6,0,0}};

/// A lock (Lock.h) between a room and the passages of Ways.h: where the middle of its floor lies on the level of the room, and there; quarter turns from +x to where the passages lie;
/// up: the node of the room it is reached from; walk: that of the passages; number: of the level of the station, written on its doors; stop: what it leads to, for the mark there.
struct Lock { int level; double x, y, z; int turn, up; double wx, wy, wz; int wturn, walk, number; Stop stop; };
inline constexpr Lock kLocks[]={
    {kCommand,7.2,0,4.65,1,1,58.85,60,0,2,4,1,Meeting},{kSeven,5,0,4.45,1,1,32,60,-32.85,1,5,1,Blades},{kDock,257,0,4.4,1,1,88.85,30,10,2,14,2,GreatHangar},{kBay,48.5,0,4.4,1,1,26,30,-62.85,1,18,2,SmallHangar},
    {kFront,kLifts[kFront].x+18.85,0,0,0,7,64.85,0,0,2,28,3,Hangar},{kFront,84.2,0,-10.27,3,6,14.15,0,-28,0,29,3,Duel},{kWell,48.6,0,-37,0,1,72.85,-30,0,2,38,4,Towers},{kWell,97.5,0,41.35,1,9,59.2,-30,42.85,3,39,4,Tractor},
    {kWard,7,0,8.2,1,3,36.85,-60,0,2,44,5,Prison},{kWard,76.25,-15.8,15,0,9,48.9,-60,62.85,3,47,5,Rubbish},{kGun,14,0,3.9,1,3,19.5,-90,26.85,3,53,6,Gunnery},{kCore,20,0,-11,3,1,42.85,-120,0,2,60,7,Reactor}};
inline constexpr int kLockCount=int(sizeof kLocks/sizeof *kLocks);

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
/// The passages: level of the station, x, z, the node it hangs on: a number of this list, below zero the landing of the shaft on that level.
struct Walk { int number; double x, z; int to; Stop stop=kNoStop; double y=1.7, round=1.2; };
inline constexpr Walk kWalks[]={
    {1,24,0,-1},{1,28.5,-2.9,0},{1,32,-3.7,1},{1,37,-.4,2},{1,48,0,3},{1,32,-12,2},{1,28.7,2.9,1},{1,32,5,6},{1,32,18,7},{1,48,18,8},
    {2,17,0,-2},{2,26,0,10,kNoStop,1.7,2},{2,26,10,11,Cargo,1.9,2},{2,48,10,12,kNoStop,1.9,2},{2,78,10,21,kNoStop,1.8,2},{2,28.6,-6,11,kNoStop,1.8,2},{2,28.4,-28.8,15,kNoStop,1.8,2},{2,25,-40,16,kNoStop,1.8,2},{2,26,-52,17,kNoStop,1.8,2},{2,59.2,-28.8,16,kNoStop,1.45,.6},{2,59.2,7,19,kNoStop,1.45,.6},{2,59.2,10,13,kNoStop,1.8,1},{2,49,19,13},
    {3,12,0,-3,Passage},{3,19,0,23},{3,29,0,24},{3,44,0,25},{3,49.2,0,26},{3,57,0,27},{3,19,-28,24},{3,44,-28,29},{3,19,26.2,24,kNoStop,1.45,.8},{3,49.2,26.2,31,kNoStop,1.45,.6},{3,29,3.4,25,Post,1.75},
    {4,11.2,0,-4,kNoStop,1.45,.6},{4,28,0,34,Pipes,1.75},{4,51.5,0,35},{4,59.2,0,36,kNoStop,1.6,.8},{4,66,0,37},{4,59.2,19.2,37,kNoStop,1.45,.6},{4,72,19.2,39,kNoStop,1.45,.6},{4,11.2,-20,34,kNoStop,1.45,.6},{4,51.5,3,36},
    {5,15.9,0,-5},{5,25.2,0,43},{5,15.9,31.9,43},{5,24,31.9,45,Old},{5,48.9,31.9,48},{5,28.5,31.9,46},{5,28.5,35,48},{5,60,31.9,47},{5,25.2,-18,44,kNoStop,1.45,.6},
    {6,10,0,-6},{6,19.5,3.8,54},{6,19.5,0,52},{6,19.5,-28.8,54,Feed},{6,19.5,-40,55},{6,39.2,-28.8,55,kNoStop,1.45,.6},{6,39.2,3.8,57,kNoStop,1.45,.6},
    {7,19.2,0,61},{7,33.2,0,59},{7,13.5,0,-7},{7,19.2,28.8,59,kNoStop,1.45,.6},{7,33.2,28.8,62,kNoStop,1.45,.6},{7,13.5,-4,61}};
/// Where two of them meet again.
inline constexpr int kLoops[][2]={{9,4},{20,21},{30,26},{32,27},{58,53},{63,60}};
inline constexpr int kWalkCount=int(sizeof kWalks/sizeof *kWalks), kPlanned=int(sizeof kPlan/sizeof *kPlan), kShaft=kPlanned, kWalk=kShaft+21, kGateways=kWalk+kWalkCount;
inline constexpr int kCount=kGateways+4*kLockCount;
struct All { Node at[kCount]; int first[kLevels]; };
constexpr All grow() {
    All a{}; for (int l=0;l<kLevels;++l) a.first[l]=-1; for (int i=0;i<kPlanned;++i) { a.at[i]=kPlan[i]; if (a.first[kPlan[i].level]<0) a.first[kPlan[i].level]=i; }
    int join=-1; for (int i=0;i<kPlanned;++i) if (kPlan[i].level==kCore && !kPlan[i].mid) join=i;      // the end of the shaft in Core.h that the port goes over into
    for (int i=0;i<kPlanned;++i) { const Node& n=kPlan[i]; a.at[i].parent=n.up>=0 ? a.first[n.level]+n.up : n.level==kFront ? -1 : n.level==kDuct ? join : kHub; }
    // The shaft: on each level its landing, a point over the rail, one in the void; then the passages; then each lock with two nodes on either side: before its door, in its middle.
    for (int l=0;l<7;++l) { const double y=60-30*l; const int i=kShaft+3*l; a.at[i]={kWays,-1,3.7,y+1.8,0,1}; a.at[i+1]={kWays,-1,1.6,y+2,3.2,.8}; a.at[i+2]={kWays,-1,-2.4,y+2.3,2.4,1,l==2 ? Service : kNoStop}; a.at[i].parent=i+1; a.at[i+1].parent=i+2; a.at[i+2].parent=l<2 ? i+5 : l>2 ? i-1 : -1; }
    for (int i=0;i<kWalkCount;++i) { const Walk& w=kWalks[i]; Node& n=a.at[kWalk+i]; n={kWays,-1,w.x,90-30*w.number+w.y,w.z,w.round,w.stop}; n.parent=w.to<0 ? kShaft+3*(-w.to-1) : kWalk+w.to; }
    for (int i=0;i<kLockCount;++i) { const Lock& k=kLocks[i]; const int g=kGateways+4*i; const auto put=[&](int j, int level, double x, double y, double z, int turn, double far, int to) { const double c=turn==0 ? 1 : turn==2 ? -1 : 0, s=turn==1 ? 1 : turn==3 ? -1 : 0; Node& n=a.at[j]; n={level,-1,x+c*far,y+1.5,z+s*far,.6,kNoStop,level==kCore}; n.parent=to; };
        put(g,k.level,k.x,k.y,k.z,k.turn,-4.1,a.first[k.level]+k.up); put(g+1,k.level,k.x,k.y,k.z,k.turn,0,g); put(g+2,kWays,k.wx,k.wy,k.wz,k.wturn,4.1,kWalk+k.walk); put(g+3,kWays,k.wx,k.wy,k.wz,k.wturn,0,g+2); }
    return a;
}
inline constexpr All kAll=grow();
/// How one gets from node to node: on foot, by the lift, through the tube of the port, through a lock.
enum How { kFoot, kRide, kTube, kPass };
struct Edge { int a, b; How how; };
inline const std::vector<Edge>& edges() { static const std::vector<Edge> all=[] {
    std::vector<Edge> e; std::vector<int> doors; for (int l=0;l<kLevels;++l) if (kLifts[l].x>-1e5) doors.push_back(l==kFront ? kHub : kAll.first[l]);
    for (int i=0;i<kCount;++i) if (const int p=kAll.at[i].parent;p>=0) { if (kAll.at[i].level==kAll.at[p].level) e.push_back({i,p,kFoot}); else if (kAll.at[i].level==kDuct) e.push_back({i,p,kTube}); }
    for (const auto& l:kLoops) e.push_back({kWalk+l[0],kWalk+l[1],kFoot}); for (int i=0;i<kLockCount;++i) e.push_back({kGateways+4*i+1,kGateways+4*i+3,kPass});
    for (std::size_t i=0;i<doors.size();++i) for (std::size_t j=0;j<i;++j) e.push_back({doors[i],doors[j],kRide}); return e; }(); return all; }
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
        case Passage: return {40,1.6,0}; case Cargo: return {26,31.5,-40}; case Post: return {33.5,.9,5.2}; case Pipes: return {41,-33,-6}; case Old: return {48,-58.6,31.9}; case Feed: return {19.5,-87.4,10}; case Service: return {0,-40,-1};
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
    void set(Stop s) { going_=false; trip_={}; out_=0; way_=push_={}; reach_.left=0; goal_=s; const int k=nodeOf(s,level_); level_=kNodes[k].level; eye_=at(k); const auto [h,p]=gazeAt(s,eye_); heading_=h; look_=p; door_=s==Cabin; trip_.at(buttonOf(level_)); lock_=-1; pass(1); }
    /// Where a node hangs.
    Vec at(int i) const { const Node& n=kNodes[i]; return {n.mid ? middle_-kHall+n.x : n.x,n.y,n.z}; }
    /// A point seen from the middle of a lock: x towards the passages.
    Vec inLock(int i, Vec p) const { const Lift l=lockAt(i); p=p-Vec{l.x,lockFloor(i),l.z}; const double c=std::cos(l.yaw), s=std::sin(l.yaw); return {p.x*c+p.z*s,p.y,-p.x*s+p.z*c}; }
    /// Puts the camera on a level at a point; the doors of a lock there already stand as they should.
    void place(int level, Vec eye, double heading) { going_=false; trip_={}; out_=door_=0; way_=push_={}; reach_.left=look_=0; level_=level; eye_=eye; heading_=heading; close_=false; armed_=true; lock_=-1; pass(1); }
    void to(Stop s) { if (nodeOf(s,level_)<0) return; goal_=s; going_=true; own_=false; push_={}; reach_.left=0; out_=0; if (!trip_.on()) plan(); else again_=true; }
    bool going() const { return going_; }
    Stop goal() const { return goal_; }
    /// The level the lift goes to, or will on this way; its walls and lamps are made while the doors are still shut.
    int next() const { if (trip_.on()) return to_; if (close_ || (!going_ && lock_>=0 && lockFar_<16)) return beyond(); for (std::size_t i=leg_+1;going_ && i<legs_.size();++i) return legs_[i].level; return level_; }
    void wait(bool yes) { wait_=yes; }
    /// One stands before shut doors, or the ride goes on, because the next level is not there yet.
    bool held() const { return wait_ && (trip_.on() || (close_ && gateway_<=0) || (going_ && leg_+1<legs_.size() && joined(legs_[leg_+1].level) && at_>legs_[leg_].length()-1)); }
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
    double depth() const { static constexpr double k[kLevels]={0,400,2600,0,0,60,0,0,9000,40}, deep[]={60,100,170,2600,400,9000,72000};
        if (level_==kWays) { const double f=std::clamp((61.7-eye_.y)/30,0.,6.); const int i=std::min(int(f),5); return deep[i]+(deep[i+1]-deep[i])*(f-i); } return eye_.x+k[level_]; }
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
            case kWays: { const int n=number(); return std::hypot(eye_.x,eye_.z)<6 ? Service : n==2 ? Cargo : n==3 && eye_.x>26.5 && eye_.x<38.5 && eye_.z>2.6 && eye_.z<11.5 ? Post : n==4 ? Pipes : n==5 && eye_.z>3 ? Old : n==6 ? Feed : Passage; }
        }
        return Reactor;
    }

    /// The level of the station, 1 to 7 from the top, while one is in the passages.
    int number() const { return 3-int(std::clamp(std::floor((eye_.y+17)/30),-4.,2.)); }

    void look(double dx, double dy) { heading_+=dx*.0032; look_=std::clamp(look_+dy*.0032,-1.5607,1.5607); own_=true; }
    void stroke(double ahead, double aside, double up, bool fast) { const double l=std::max(1.,std::sqrt(ahead*ahead+aside*aside+up*up)); push_={aside/l,up/l,ahead/l}; fast_=fast; if (pushed()) { going_=false; reach_.left=0; out_=0; } }
    bool pushed() const { return push_.x!=0 || push_.y!=0 || push_.z!=0; }
    /// `by`: along which look, right, up and ahead of the eyes: to what is seen there.
    void wheel(double f, Vec by={0,0,1}) { going_=false; out_=0; const Turn t=axes(); reach_.wheel(f,eye_,planet::normalize(t.right*by.x+t.up*by.y+t.back*-by.z),kBody,[this](Vec p) { return room(p); }); }
    bool moving() const { return on_ && (going_ || close_ || gateMoves_ || trip_.on() || out_>0 || trip_.held()>=0 || door_!=(near() ? 1 : 0) || (level_==kWard && eye_.y<-6) || (bridge_>0 && bridge_<1) || reach_.left!=0 || planet::length(way_)>1e-3); }
    void step(double dt) {
        if (!on_) return;
        press_=.5-.5*std::cos((clock_=std::fmod(clock_+dt,40.))*planet::kPi/20); doors(dt); span(dt);
        const Vec was=eye_; const int before=level_; pass(dt); if (level_!=before) return; if (trip_.on()) ride(dt); else { trip_.step(dt,false); trip_.at(buttonOf(level_)); if (out_>0) leaveCabin(dt); else if (going_) travel(dt); else { fly(dt); if (level_==kDuct && eye_.x>300-kJoin+4) join(kCore); else if (level_==kCore && eye_.x<290) join(kDuct); } }
        const double v=dt>0 && level_==before ? planet::length(eye_-was)/dt : 0, want=std::clamp((v-60)/300,0.,1.); rush_+=(want-rush_)*(1-std::exp(-dt*(want>rush_ ? 5 : 3))); if (rush_<1e-3 && want<=0) rush_=0;
        speed_=v;
    }

    /// Where one can go from here: a stop and the farthest place on the way to it that is in sight. One that is reached has none. lift: the way there is a ride.
    struct Sign { Stop stop; Vec at; bool lift=false; };
    std::vector<Sign> signs() const {
        std::vector<Sign> out; if (!on_ || trip_.on() || (eye_.x<0 && opening().wide>0)) return out;
        const Reach r=reach(); std::vector<int> taken;
        const auto add=[&](Stop s, int goal, bool lift, bool far=false) { if (r.far[std::size_t(goal)]>1e17 || (!far && planet::length(at(goal)-eye_)<(lift ? 1.2 : 7))) return; const auto way=r.to(goal);
            for (std::size_t i=way.size();i-->0;) if (const Vec p=at(way[i]);kNodes[way[i]].level==level_ && planet::length(p-eye_)>2.5 && seen(p)) { if (std::find(taken.begin(),taken.end(),way[i])==taken.end()) { taken.push_back(way[i]); out.push_back({s,p,lift}); } return; } };
        std::vector<Stop> here; for (int s=Hangar;s<Cabin;++s) if (const int n=nodeOf(Stop(s));n>=0 && kNodes[n].level==level_ && Stop(s)!=stop() && hall()!=1) here.push_back(Stop(s));
        if (level_==kWays) {      // at a fork the nearest place of each way; those of other levels only from the shaft
            struct To { double far; Stop stop; int node; }; std::vector<To> all; const bool shaft=std::hypot(eye_.x,eye_.z)<6; const auto level=[&](int n) { return shaft || std::fabs(at(n).y-eye_.y)<14; };
            for (const Stop s:here) if (const int n=nodeOf(s);level(n)) all.push_back({r.far[std::size_t(n)],s,n});
            for (int i=0;i<kLockCount;++i) if (const int n=tree::kGateways+4*i+2;level(n)) all.push_back({r.far[std::size_t(n)],kLocks[i].stop,n});
            std::sort(all.begin(),all.end(),[](const To& a, const To& b) { return a.far<b.far; }); for (const To& t:all) add(t.stop,t.node,false,true);
        } else for (const Stop s:here) add(s,nodeOf(s),false);
        if (level_==kDuct) add(Reactor,tree::kAll.first[level_]+1,false); else if (hall()!=1 && kDoors[level_]>=0) add(Cabin,kDoors[level_],true);
        if (level_!=kWays && hall()!=1) for (int i=0;i<kLockCount;++i) if (kLocks[i].level==level_) add(Passage,tree::kGateways+4*i,false,true);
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
        trip_.push(button); going_=false; own_=false; push_=way_={}; reach_.left=0; legs_.clear(); leg_=0; if (button==buttonOf(level_)) { out_=1e-6; return true; }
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
    vec4 state() const { return {float(door_),float(level_==kWell ? bridge_ : press_),float(trip_.speed()),float(slot_+.99*gateway_)}; }
    /// The two locks nearest to the eye, for the walls and for the card: dLockA, dLockB of Lock.h.
    const std::array<vec4,2>& locks() const { return near_; }
    double room(Vec p) const {
        if (opening().wide>0 && p.x<-10) return std::max(-10-p.x,.5); const auto ask=[&](auto f) { f.dRoom=state(); f.dPanel=panel(); f.dLockA=near_[0]; f.dLockB=near_[1]; const vec3 q(float(p.x),float(p.y),float(p.z)); return double(f.locks(f.room(q),q)); };
        switch (level_) { case kFront: return ask(Front{}); case kWard: return ask(Ward{}); case kWell: return ask(Well{}); case kDock: return ask(Dock{}); case kBay: return ask(Bay{}); case kCommand: return ask(Command{}); case kDuct: return ask(Duct{}); case kGun: return ask(Gun{}); case kSeven: return ask(Seven{}); case kWays: return ask(Ways{}); }
        const int h=hallAt(p.x); Core f; f.dPlan={float(h),0,0,0}; f.dRoom=state(); f.dPanel=panel(); if (h==2) { f.dLockA=near_[0]; f.dLockB=near_[1]; } const vec3 q(float(p.x-from(h,p.x)),float(p.y),float(p.z)); return f.locks(f.room(q),q);
    }

private:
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
    // From where the eye is to the goal: to the nearest way of this level, along the ways, by the lift or a lock if need be.
    void plan() {
        close_=false; const Reach r=reach(); const std::vector<int> way=r.to(nodeOf(goal_,level_));
        legs_.clear(); leg_=0; Leg l; l.level=level_; l.add(r.from,.5);
        for (const int k:way) { const Node& n=kNodes[k]; if (n.level!=l.level) { legs_.push_back(l); l={}; l.level=n.level; } l.add(at(k),n.round); } l.last=true; legs_.push_back(l); start();
    }
    /// The shortest ways from the eye to all nodes; from: where it comes on them.
    struct Reach { Vec from; std::array<double,kCount> far; std::array<int,kCount> before;
        std::vector<int> to(int goal) const { std::vector<int> w; for (int i=goal;i>=0;i=before[std::size_t(i)]) w.push_back(i); std::reverse(w.begin(),w.end()); return w; } };
    Reach reach() const {
        Reach r; r.from=eye_; r.far.fill(1e18); r.before.fill(-1); const auto& all=tree::edges();
        // The nearest way, but in the passages one that is in sight goes before one behind a wall.
        std::array<std::pair<double,const tree::Edge*>,3> best; best.fill({1e18,nullptr}); const auto foot=[&](const tree::Edge& e) { const Vec a=at(e.a), d=at(e.b)-a; return a+d*std::clamp(planet::dot(eye_-a,d)/planet::dot(d,d),0.,1.); };
        for (const auto& e:all) if (e.how==tree::kFoot && kNodes[e.a].level==level_) { std::pair<double,const tree::Edge*> q{planet::length(eye_-foot(e)),&e}; for (auto& b:best) if (q.first<b.first) std::swap(q,b); }
        const tree::Edge* on=best[0].second; if (level_==kWays) for (const auto& b:best) if (b.second && (b.first<.5 || seen(foot(*b.second)))) { on=b.second; break; }
        if (on) { r.from=foot(*on); for (const int i:{on->a,on->b}) r.far[std::size_t(i)]=planet::length(at(i)-r.from); }
        static const std::vector<std::vector<std::pair<int,tree::How>>> beside=[] { std::vector<std::vector<std::pair<int,tree::How>>> b(kCount); for (const auto& e:tree::edges()) { b[std::size_t(e.a)].push_back({e.b,e.how}); b[std::size_t(e.b)].push_back({e.a,e.how}); } return b; }();
        std::array<bool,kCount> done{};
        for (;;) {
            int i=-1; for (int k=0;k<kCount;++k) if (!done[std::size_t(k)] && r.far[std::size_t(k)]<1e17 && (i<0 || r.far[std::size_t(k)]<r.far[std::size_t(i)])) i=k; if (i<0) return r; done[std::size_t(i)]=true;
            for (const auto& [k,how]:beside[std::size_t(i)]) { const double l=r.far[std::size_t(i)]+(how==tree::kFoot ? planet::length(at(k)-at(i)) : how==tree::kRide ? 90 : how==tree::kPass ? 12 : 1); if (l<r.far[std::size_t(k)]) { r.far[std::size_t(k)]=l; r.before[std::size_t(k)]=i; } }
        }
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
    // ---- the locks (Lock.h)
    /// Where a lock stands on the level one is on.
    Lift lockAt(int i) const { const Lock& k=kLocks[i]; return level_==kWays ? Lift{k.wx,k.wz,k.wturn*planet::kPi/2} : Lift{k.level==kCore ? k.x+middle_-kHall : k.x,k.z,k.turn*planet::kPi/2}; }
    double lockFloor(int i) const { return level_==kWays ? kLocks[i].wy : kLocks[i].y; }
    int beyond() const { return level_==kWays ? kLocks[lock_].level : int(kWays); }
    bool crosses() const { return going_ && leg_+1<legs_.size() && (legs_[leg_].level==kWays)!=(legs_[leg_+1].level==kWays); }
    // Which locks are near, and the door of the nearest: it opens to one who comes, shuts behind him, and when it is shut he is on the other level.
    void pass(double dt) {
        std::array<std::pair<double,int>,2> n; n.fill({1e18,-1});
        for (int i=0;i<kLockCount;++i) if (level_==kWays || kLocks[i].level==level_) { const Lift l=lockAt(i); const double y=lockFloor(i); std::pair<double,int> q{planet::length(eye_-Vec{l.x,y+1.4,l.z})+(level_==kWays && std::fabs(eye_.y-y)>14 ? 1e4 : 0),i}; for (auto& b:n) if (q.first<b.first) std::swap(q,b); }
        if (lock_<0 || (n[0].second!=lock_ && (gateway_<=0 || n[1].second!=lock_))) { gateway_=0; close_=false; armed_=true; lock_=n[0].second; }
        if (n[1].second>=0 && n[1].second<n[0].second) std::swap(n[0],n[1]);      // each keeps its place while both are near
        for (int k=0;k<2;++k) { const int i=n[k].second; if (i<0) { near_[k]={0,0,0,-1}; continue; } if (i==lock_) { slot_=k; lockFar_=n[k].first; } const Lock& l=kLocks[i]; const bool w=level_==kWays; near_[k]={float(w ? l.wx : l.x),float(w ? l.wy : l.y),float(w ? l.wz : l.z),float((w ? l.wturn+4 : l.turn)+8*l.number)}; }
        gateMoves_=false; if (lock_<0 || trip_.on()) { close_=false; gateway_=0; return; }
        const Vec e=inLock(lock_,eye_); const double side=level_==kWays ? 1 : -1, f=e.x*side, v=dt>0 ? (f-lastF_)/dt : 0; lastF_=f; const bool in_=std::fabs(e.z)<1.7 && e.y>-.1 && e.y<2.9 && std::fabs(f)<2.75;
        if (!in_) { close_=false; armed_=true; } else if (going_) close_=crosses() && f<1.3; else if (armed_ ? f<1 : f<-1.6 && v<-.05) { close_=true; armed_=false; }
        const bool door=std::fabs(f-2.8)<.75 && std::fabs(e.z)<1.7, open=door || (!close_ && (in_ || (f>0 && lockFar_<8.5 && std::fabs(e.z)<5))); const double g=std::clamp(gateway_+(open ? dt : -dt)/.65,0.,1.); gateMoves_=g!=gateway_; gateway_=g;
        if (!close_ || gateway_>0 || wait_ || (going_ && at_<legs_[leg_].length()-.05)) return;
        const Lift a=lockAt(lock_); const int to=beyond(); const double floor_=lockFloor(lock_); level_=to; const Lift b=lockAt(lock_); const auto turned=[&](Vec p) { const double c=std::cos(b.yaw-a.yaw), s=std::sin(b.yaw-a.yaw); return Vec{p.x*c-p.z*s,p.y,p.x*s+p.z*c}; };
        eye_=turned(eye_-Vec{a.x,floor_,a.z})+Vec{b.x,lockFloor(lock_),b.z}; way_=turned(way_); heading_=turnTo(0,heading_+b.yaw-a.yaw); lastF_=inLock(lock_,eye_).x*(level_==kWays ? 1 : -1); close_=armed_=false; const bool going=going_; going_=false; pass(0); if (going) { going_=true; ++leg_; start(); pace_=.6; }
    }
    // The shaft of the port and the tunnel are one tube there: the way changes its level at full speed.
    bool joined(int to) const { return (level_==kDuct && to==kCore) || (level_==kCore && to==kDuct); }
    void join(int to) { if (wait_) return; eye_.x+=to==kDuct ? -kJoin : kJoin; level_=to; if (!going_) return; const double v=pace_, g=gone_; ++leg_; start(); pace_=v; gone_=g; }
    void face(double h, double p, double dt, double quick=1.5) { const double k=1-std::exp(-dt*quick); heading_+=std::clamp(turnTo(heading_,h)*k,-1.4*dt,1.4*dt); look_=std::clamp(look_+std::clamp((p-look_)*k,-1.8*dt,1.8*dt),-1.56,1.56); }

    std::array<vec4,2> near_{{{0,0,0,-1},{0,0,0,-1}}}; int lock_=-1, slot_=0; bool close_=false, armed_=true, gateMoves_=false; double gateway_=0, lockFar_=1e9, lastF_=0;
    bool on_=false, going_=false, fast_=false, own_=false, wait_=false, again_=false, drawn_=false; int hover_=-1; lift::Trip trip_; Stop goal_=Hangar; int level_=0, to_=0; std::vector<Leg> legs_; std::size_t leg_=0;
    Vec eye_{}, way_{}, push_{}, off_{}; world::Reach reach_; double heading_=0, look_=0, gone_=0, rush_=0, speed_=0, pace_=0, middle_=79000, at_=0, out_=0, door_=0, press_=0, clock_=0, bridge_=0;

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
            const auto [h1,p1]=l.last ? gazeAt(goal_,eye_) : joined(legs_[leg_+1].level) ? std::pair{level_==kDuct ? 0. : planet::kPi,0.} : crosses() && lock_>=0 ? std::pair{lockAt(lock_).yaw+(level_==kWays ? planet::kPi : 0.),0.} : std::pair{kLifts[level_].yaw,0.}; const double flat=std::hypot(d.x,d.z), up=std::atan2(d.y,flat); if (level_!=kWays || flat>std::fabs(d.y)*.3) h+=turnTo(h,std::atan2(d.z,d.x))*(1-near); h+=turnTo(h,h1)*near;
            face(h,(level_==kWays ? std::clamp(up,-.95,.95) : up)*(1-near)+p1*near,dt);
        }
        if (left-go<.02) { if (!l.last && joined(legs_[leg_+1].level)) join(legs_[leg_+1].level); else if (crosses()) pace_=0; else if (!l.last) { to_=legs_[leg_+1].level; trip_.go(buttonOf(level_),buttonOf(to_)); drawn_=false; } else if (goal_!=Mouth) { going_=false; way_={}; pace_=0; } }
    }
    void fly(double dt) {
        const double free=std::max(room(eye_),.4), full=fast_ ? std::clamp(free*2.6,6.,level_==kCore ? 2400. : 900.) : std::clamp(free*.7,1.6,level_==kCore ? 160. : 40.); const Turn t=axes();
        const Vec want=t.right*(push_.x*full)+Vec{0,1,0}*(push_.y*full)+t.back*(-push_.z*full); way_=way_+(want-way_)*(1-std::exp(-dt*4)); if (!pushed() && planet::length(way_)<1e-3) way_={};
        const Vec go=way_*dt+reach_.step(dt); const double l=planet::length(go); if (l<1e-7) return;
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
