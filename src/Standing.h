#pragma once
// GENESIS: who stands is not still. It breathes, and it puts its weight now on these legs and now on those, so that the muscles that carried get their blood back.
// How often follows from the weight of the body, how far and how quickly from the height of its hips and the pull of its planet.
//   standing::Sway s=standing::sway(kg, hip, pull, seconds, id);      metres: sideways, up, forward; the feet stay where they are
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace aiverse::genesis::standing {

struct Sway { double side=0, up=0, fore=0; };

/// Seconds from breath to breath at rest: .89 M^-.26 a second in mammals [Stahl 1967: J Appl Physiol 22, 453].
inline double breath(double kg) { return std::pow(std::max(kg,1e-4),.26)/.89; }
/// Seconds between two shifts of the weight. A man who may stand as he likes makes one of 35 mm every 59 seconds [Duarte & Zatsiorsky 2000: Neurosci Lett 283, 173].
// GIVEN(shift-time): in other bodies it goes with the fourth root of the weight, as breath, heart and digestion do; by the endurance of the muscles that carry.
inline double shifts(double kg) { return 59*std::pow(std::max(kg,1e-4)/70,.25); }
/// How much slower than in a man everything goes that a body does over and over: looking up, chewing, scratching.
inline double tempo(double kg) { return std::clamp(std::pow(std::max(kg,1e-4)/70,.25),.25,2.5); }

// GIVEN(shift-way): a shift is .04 of the hip height, as in that man, and the trunk rises by .004 of it with a breath; by the width of the stance and the ribs.
inline Sway sway(double kg, double hip, double pull, double seconds, std::uint32_t id) {
    const auto luck=[&](std::int64_t n, std::uint32_t salt) { std::uint64_t x=std::uint64_t(n)*0x9e3779b97f4a7c15ull^(std::uint64_t(id)<<21)^salt*0xbf58476d1ce4e5b9ull; x^=x>>31; x*=0x94d049bb133111ebull; x^=x>>29; return double(x>>11)*0x1p-53; };
    const double every=shifts(kg), at=seconds/every+luck(0,7), n=std::floor(at), fall=std::sqrt(hip/std::max(pull,.1)), takes=std::clamp(3*fall/every,.02,.6);      // it lets itself over as a pendulum on its legs would go
    const auto rest=[&](std::int64_t k) { const double much=.5+.8*luck(k,1); return Sway{(k&1 ? 1 : -1)*much*.04*hip,-.006*hip*much,(luck(k,2)-.5)*.05*hip}; };
    const std::int64_t k=std::int64_t(n); const double late=.4*luck(k,3), x=std::clamp((at-n-late)/takes,0.,1.), e=x*x*x*(10+x*(6*x-15)); const Sway a=rest(k-1), b=rest(k);
    const double air=seconds/breath(kg)+luck(0,5), in=air-std::floor(air), chest=in<.4 ? .5-.5*std::cos(in/.4*3.14159265) : .5+.5*std::cos((in-.4)/.6*3.14159265);      // in quicker than out
    return {a.side+(b.side-a.side)*e,a.up+(b.up-a.up)*e+.004*hip*chest,a.fore+(b.fore-a.fore)*e};
}

} // namespace aiverse::genesis::standing
