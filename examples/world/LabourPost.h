#pragma once
// The machines a town has at work, as the worker hands them to the scene (docs/labour.md): their bodies taken into pieces that move (LabourSplit.h) and where each works
// (LabourAt.h). Plain memory, no renderer. The scene knows nothing of what they are; pose() says where one is.
//   const Pose p=pose(w.posts[i], seconds that it has worked);
#include "HamletKit.h"
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace genesis::world::works {
constexpr double kPi=planet::kPi;

/// A piece: points of `index` that move alike, in three levels, the finest first. Turns: rate radians for each radian of work or metre of way, about an axle through `at`. Shifts: by shift[frame].
/// Swings: with each of kSwings moments of a round of work a place and a way it lies, in Model::film from `axis` on: its three axes, then where its nought is.
/// Flips: another set of points at each of kFlips moments, `count` each, one behind the other. axis: 0 x, 1 y, 2 z.
struct Piece {
    enum How : std::int32_t { Still, Turns, Shifts, Flips, Swings }; static constexpr int kFrames=12, kFlips=6, kLevels=3, kSwings=48;
    std::int32_t how=Still, axis=1, way=0; float at[3]{}, rate=0; std::uint32_t from[kLevels]{}, count[kLevels]{}; float shift[kFrames][3]{};      // way: 1 where it goes with the way and not with the work
};
struct Model { std::vector<hamlet::Point> points; std::vector<std::uint32_t> index; std::vector<Piece> pieces; std::vector<std::array<float,12>> film; double reach=0, stride=0, fine=1; };      // stride: metres of way until a step is over, 0: only wheels; fine: how much larger it has to be seen than others for its first level

/// Who tends one: ahead of its middle, to its left and up from the ground, metres; turn: where they look against the way it looks.
struct Hand { enum Does : std::int32_t { Tends, Sits, Walks, Draws }; std::int32_t does=Tends; float ahead=0, left=0, up=0, turn=0; };      // Draws: a beast in front of it
struct Post {
    std::int32_t model=0, job=0, plot=-1, hands=0, lanes=0, goes=0, finds=-1, leaves=-1; double x=0, z=0, turn=0;                  // turn: radians from north towards east. In a field x and z are its middle; goes: on feet of its own, so it lies as the ground does; finds, leaves: models of a metre of its lane before and behind it (LabourField.h), -1: nothing
    double run=0, wide=0, pace=0, rate=0, edge=0, back=0, front=0, side=0, tall=0, fore=0, aft=0; std::array<Hand,6> hand{};    // run: half of a lane; wide: from lane to lane; pace: m/s; rate: radians of work a second; edge: where its edge is, ahead of its middle; back, front, side: how far it reaches; fore, aft: where its feet or wheels stand, ahead of its middle, both 0: at its ends
};
struct Works { std::vector<Model> models; std::vector<Post> posts; std::array<double,3> soil{.3,.22,.15}; };      // soil: colour of the ground there, linear, which is the dust on them
struct Pose { double x=0, z=0, turn=0, work=0, rolled=0, along=0; int lane=0; bool cuts=true; };      // cuts: false on its way round to the next lane; lane: which one it is on, the n-th after the last on its way back; along: metres of it that it has gone

/// To and fro over the field lane by lane, and at the end back over all of them; what stands only works. seconds: that it has worked.
inline Pose pose(const Post& p, double seconds) {
    Pose o; o.x=p.x; o.z=p.z; o.turn=p.turn; o.work=std::fmod(p.rate*seconds,2*kPi*1000); if (p.lanes<1 || !(p.pace>0)) return o;
    // Round in half a circle to the next lane; at the last one, and in a field of one lane, in a whole one on the spot.
    const double lane=2*p.run, bow=kPi*std::max(p.wide,.5)/2, spin=kPi*std::max(p.side,1.); const int n=p.lanes; const double all=2*n*lane+2*(n-1)*bow+2*spin, way=seconds*p.pace; double s=std::fmod(way,all); o.rolled=way;
    const auto put=[&](double across, double along, double turn) { const double a=std::sin(p.turn), b=std::cos(p.turn); o.x=p.x+a*along+b*across; o.z=p.z+b*along-a*across; o.turn=p.turn+turn; };      // across: to the right
    for (int k=0;k<2*n;++k) { const bool home=k>=n; const int i=home ? 2*n-1-k : k; const double x=(i-(n-1)*.5)*p.wide, dir=k%2 ? -1 : 1;
        o.lane=k; if (s<lane) { o.along=s; put(x,dir*(s-p.run),dir>0 ? 0 : kPi); return o; } s-=lane; o.cuts=false; o.along=lane; const bool last=k==n-1 || k==2*n-1;
        if (last) { if (s<spin) { put(x,dir*p.run,(dir>0 ? 0 : kPi)+kPi*s/spin); return o; } s-=spin; }
        else { if (s<bow) { const double a=kPi*s/bow, to=home ? -1 : 1, q=p.wide/2; put(x+to*q*(1-std::cos(a)),dir*(p.run+q*std::sin(a)),(dir>0 ? 0 : kPi)+dir*to*a); return o; } s-=bow; } o.cuts=true; }
    return o;
}
/// A metre of a lane: lane i, j metres from the end where it begins; has the edge been over it?
struct Metre { double x=0, z=0, turn=0; bool done=false; };
inline Metre metre(const Post& p, const Pose& now, int i, int j) { const double dir=i%2 ? -1 : 1, across=(i-(p.lanes-1)*.5)*p.wide, along=dir*(j+.5-p.run), a=std::sin(p.turn), b=std::cos(p.turn); return {p.x+a*along+b*across,p.z+b*along-a*across,p.turn+(dir>0 ? 0 : kPi),now.lane>i || (now.lane==i && now.along+p.edge>j+.5)}; }
/// How it lies on the ground: what goes on feet goes with the slope, what stands has been set level. climb: its front up, lean: its left side up, radians.
struct Lie { double height=0, climb=0, lean=0; };
template<class Ground> Lie lie(const Post& p, const Pose& now, const Ground& ground) {      // ground(x, z): height, NaN while nobody knows
    Lie o; const double s=std::sin(now.turn), c=std::cos(now.turn); if (!p.goes) { o.height=ground(now.x,now.z); return o; } const double w=std::clamp(p.side*.8,.4,2.), from=p.fore>p.aft ? p.aft : std::min(p.back,-.5), to=p.fore>p.aft ? p.fore : std::max(p.front,.5); const auto at=[&](double a, double l) { return ground(now.x+s*a-c*l,now.z+c*a+s*l); };
    const double a=at(to,0), b=at(from,0), e=at((from+to)/2,w), g=at((from+to)/2,-w); o.climb=std::atan2(a-b,to-from); o.lean=std::atan2(e-g,2*w); o.height=(a*-from+b*to)/(to-from); return o;
}
/// Where a place of it is then: ahead, left and up from its middle.
inline std::array<double,3> placed(const Pose& now, const Lie& l, double ahead, double left, double up) { const double cl=std::cos(l.lean), sl=std::sin(l.lean), cc=std::cos(l.climb), sc=std::sin(l.climb), y=left*cl-up*sl, z0=left*sl+up*cl, x=ahead*cc-z0*sc, z=ahead*sc+z0*cc, s=std::sin(now.turn), c=std::cos(now.turn); return {now.x+s*x-c*y,now.z+c*x+s*y,l.height+z}; }
} // namespace genesis::world::works
