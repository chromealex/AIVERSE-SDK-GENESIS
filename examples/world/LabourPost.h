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
/// Flips: another set of points at each of kFlips moments, `count` each, one behind the other. axis: 0 x, 1 y, 2 z.
struct Piece {
    enum How : std::int32_t { Still, Turns, Shifts, Flips }; static constexpr int kFrames=12, kFlips=6, kLevels=3;
    std::int32_t how=Still, axis=1, way=0; float at[3]{}, rate=0; std::uint32_t from[kLevels]{}, count[kLevels]{}; float shift[kFrames][3]{};      // way: 1 where it goes with the way and not with the work
};
struct Model { std::vector<hamlet::Point> points; std::vector<std::uint32_t> index; std::vector<Piece> pieces; double reach=0, stride=0; };      // stride: metres of way until a step is over, 0: only wheels

/// Who tends one: ahead of its middle, to its left and up from the ground, metres; turn: where they look against the way it looks.
struct Hand { enum Does : std::int32_t { Tends, Sits, Walks, Draws }; std::int32_t does=Tends; float ahead=0, left=0, up=0, turn=0; };      // Draws: a beast in front of it
struct Post {
    std::int32_t model=0, job=0, plot=-1, hands=0, lanes=0, goes=0; double x=0, z=0, turn=0;                  // turn: radians from north towards east. In a field x and z are its middle; goes: on feet of its own, so it lies as the ground does
    double run=0, wide=0, pace=0, rate=0, back=0, front=0, side=0, tall=0; std::array<Hand,6> hand{};    // run: half of a lane; wide: from lane to lane; pace: m/s; rate: radians of work a second; back, front, side: how far it reaches
};
struct Works { std::vector<Model> models; std::vector<Post> posts; };
struct Pose { double x=0, z=0, turn=0, work=0, rolled=0; bool cuts=true; };      // cuts: false on its way round to the next lane

/// To and fro over the field lane by lane, and at the end back over all of them; what stands only works. seconds: that it has worked.
inline Pose pose(const Post& p, double seconds) {
    Pose o; o.x=p.x; o.z=p.z; o.turn=p.turn; o.work=std::fmod(p.rate*seconds,2*kPi*1000); if (p.lanes<1 || !(p.pace>0)) return o;
    // Round in half a circle to the next lane; at the last one, and in a field of one lane, in a whole one on the spot.
    const double lane=2*p.run, bow=kPi*std::max(p.wide,.5)/2, spin=kPi*std::max(p.side,1.); const int n=p.lanes; const double all=2*n*lane+2*(n-1)*bow+2*spin, way=seconds*p.pace; double s=std::fmod(way,all); o.rolled=way;
    const auto put=[&](double across, double along, double turn) { const double a=std::sin(p.turn), b=std::cos(p.turn); o.x=p.x+a*along+b*across; o.z=p.z+b*along-a*across; o.turn=p.turn+turn; };      // across: to the right
    for (int k=0;k<2*n;++k) { const bool home=k>=n; const int i=home ? 2*n-1-k : k; const double x=(i-(n-1)*.5)*p.wide, dir=k%2 ? -1 : 1;
        if (s<lane) { put(x,dir*(s-p.run),dir>0 ? 0 : kPi); return o; } s-=lane; o.cuts=false; const bool last=k==n-1 || k==2*n-1;
        if (last) { if (s<spin) { put(x,dir*p.run,(dir>0 ? 0 : kPi)+kPi*s/spin); return o; } s-=spin; }
        else { if (s<bow) { const double a=kPi*s/bow, to=home ? -1 : 1, q=p.wide/2; put(x+to*q*(1-std::cos(a)),dir*(p.run+q*std::sin(a)),(dir>0 ? 0 : kPi)+dir*to*a); return o; } s-=bow; } o.cuts=true; }
    return o;
}
} // namespace genesis::world::works
