#pragma once
// Places where a herd or a grove may stand: the rules of the fauna (examples/world/Fauna.h) and the wood, which can leave them open, share them.
#include "Tile.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace genesis::planet {

/// The planet is divided into tiles of about 1.3 km; one herd, and one flock over it, may live in each.
inline int faunaLevel(double radius) { return std::max(2,int(std::lround(std::log2(radius*kPi/2/1250)))); }

/// A number that hangs on the tile alone, the same in the workers and on the page.
inline std::uint32_t faunaDice(const Tile& t) {
    std::uint32_t h=std::uint32_t(t.x)*73856093u^std::uint32_t(t.y)*19349663u^std::uint32_t(t.face+1)*83492791u;
    h^=h>>16; h*=0x7feb352du; h^=h>>15; h*=0x846ca68bu; return h^h>>16;
}
/// Where in its tile a herd stands.
inline Vec faunaSpot(const Tile& t) { const auto h=faunaDice(t); return t.at(.2+.6*double(h&0xffff)/65535,.2+.6*double(h>>16)/65535); }
/// Metres from a point to the spot of its own tile. Spots keep a fifth of a tile, some 250 m, away from its edges.
inline double faunaFar(Vec d, double radius) {
    const int level=faunaLevel(radius); double a, b; const int f=faceOf(d,a,b); const double m=std::ldexp(1.0,level);
    const auto at=[&](double v) { return std::int32_t(std::clamp((v+1)/2*m,0.0,m-1)); };
    return length(faunaSpot({f,level,at(a),at(b)})-d)*radius;
}

} // namespace genesis::planet
