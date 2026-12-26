#pragma once
// The two pictures of an ornament for the shader of Abodes.h: red, green, blue how much of the first, second and third paint lies there, alpha how far it stands out.
#include <cstdint>
#include <vector>
#include "../../src/Taste.h"
#include "AbodePlan.h"

namespace genesis::world::abode {
inline constexpr int kOrnament=256;      // the side of both
/// The width of the strip, metres: that of taste::pattern().
inline double rim(const Ornament& o) { return std::clamp(.5*double(o.unit),.16,.4); }
/// field: two repeats across and up. border: two repeats along, the strip itself in the middle half of its height.
inline void ornamentTiles(const Ornament& o, std::vector<std::uint8_t>& field, std::vector<std::uint8_t>& border) {
    namespace T=aiverse::genesis::taste; T::Dress d; d.look.motif=o.motif; d.look.border=o.border; d.mirror=false; d.cover=o.cover; d.unit=o.unit; d.layers=o.layers; d.colours=o.colours; d.relief=1; const double strip=rim(o);
    for (int k=0;k<2;++k) { auto& to=k ? border : field; to.assign(std::size_t(kOrnament)*kOrnament*4,0); d.whole=!k; for (int y=0;y<kOrnament;++y) for (int x=0;x<kOrnament;++x) { double sum[4]{}; for (int q=0;q<4;++q) {
        const double u=(x+.25+.5*(q&1))/kOrnament*2, v=(y+.25+.5*(q>>1))/kOrnament*2, in=v-.5; if (k && (in<0 || in>1)) continue; const auto s=k ? T::pattern(d,u*strip,in*strip,in*strip) : T::pattern(d,u*d.unit,v*d.unit,9); if (s.paint>=0) ++sum[std::min(s.paint,2)]; sum[3]+=std::clamp(s.high,0.,1.); }
        for (std::size_t c=0;c<4;++c) to[std::size_t(y*kOrnament+x)*4+c]=std::uint8_t(std::lround(sum[c]*63.75)); } }
}
} // namespace genesis::world::abode
