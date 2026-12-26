#pragma once
// What drips off the edge of a roof while it rains and a little after, from the pull of the planet and the water alone (docs/wear.md). SI. No renderer.
//   const auto d=drip::edge({gravity, mmh, wet, runM});      runM: metres of roof the rain runs down to the edge
//   d.apartM, d.often, d.dropM                               how far from drop to drop along the edge, how many a second at each place, how wide one is
#include <algorithm>
#include <cmath>

namespace aiverse::genesis::drip {

struct Rain { double gravity=1, mmh=0, wet=0, runM=2; };      // gravity: of Earth's; mmh: what falls now; wet: 0..1 how wet everything is
struct Edge { double apartM=.03, often=0, dropM=.0045; };
struct Liquid { double tension=.0728, density=998; };

/// GIVEN(drain): a soaked roof of thatch, turf or earth goes on giving about 2.5 mm an hour when the rain stops, less and less as it dries.
inline double leaves(const Rain& r) { return std::max(r.mmh,0.)*std::clamp(r.wet*1.6,0.,1.)+2.5*r.wet*r.wet; }

/// A film under an edge gathers into drops as far apart as its own waves grow fastest (Rayleigh and Taylor): 2 pi sqrt(3 tension / density / g). A drop falls when it weighs more than the ring of water that holds it (Tate, 1864);
/// GIVEN(neck): that ring is 4 mm wide on straw, wood or earth, and six tenths of what hangs there come off (Harkins and Brown, 1919).
inline Edge edge(const Rain& r, const Liquid& q={}) {
    Edge o; const double g=std::max(r.gravity,.02)*9.80665, pi=3.14159265358979; o.apartM=2*pi*std::sqrt(3*q.tension/(q.density*g)); const double m3=.6*pi*.004*q.tension/(q.density*g); o.dropM=std::cbrt(6*m3/pi);
    o.often=leaves(r)/3.6e6*std::max(r.runM,0.)*o.apartM/m3; return o;
}
/// How full the hollows of trodden ground stand, 0..1, when it has rained for long: packed by feet it swallows little. runOn: how many times its own rain comes to it, as under an eave.
/// GIVEN(packed): 4 mm an hour go into a path that is walked every day; a meadow takes ten times as much and has no puddles.
inline double stands(double mmh, double runOn=1) { const double all=std::max(mmh,0.)*runOn; return all/(all+4); }
} // namespace aiverse::genesis::drip
