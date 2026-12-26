#pragma once
// What the workers tell the rules of the fauna (Fauna.h) about places where a herd could stand. No renderer.
#include "../planet/Melt.h"
#include "../planet/Spot.h"
#include <algorithm>
#include <cstring>
#include <vector>

namespace genesis::world {

using planet::faunaDice, planet::faunaLevel, planet::faunaSpot;

/// What is at the spot of one tile of faunaLevel().
struct Site {
    std::int32_t x=0, y=0;
    float height=0, rise=0;                 // metres over the radius; how uneven it is within 70 m
    float warm=0;                           // mean of the year, degrees
    std::uint8_t trees=0, grass=0, ice=0, sand=0;   // shares, 0..255
    std::uint8_t dry=0, whole=0;                 // whole: looked at with care, not one of many
    std::uint8_t soil[3]{}, shore=0, spare[2]{};    // the bare ground, as Cover has its colours; share of it that lies wet by a water: what they get dirty with
};
static_assert(sizeof(Site)==32);

/// Between the herds stand smaller groups, one in each of sixteen squares of a tile.
inline constexpr int kFewer=2;
/// Answers for the layer "fauna". A tile of faunaLevel(), or of a small group, gives its own site; a larger one up to 256 of those in it, roughly.
inline void growFauna(const planet::Surface& s, const planet::Tile& t, std::vector<std::uint8_t>& out) {
    using planet::Vec;
    const double R=s.radius(), sea=s.sea(); const int own=faunaLevel(R), level=std::max(own,t.level), down=level-t.level;
    if (t.level>own+kFewer) return;
    const bool one=down==0; const std::int64_t side=std::int64_t(1)<<down, all=side*side; const int many=int(std::min<std::int64_t>(all,256));
    out.reserve(std::size_t(many)*sizeof(Site));
    // A herd keeps this far off rivers of molten rock, metres: it wanders as far.
    const planet::Melt* melt=planet::meltOf(&s); constexpr double kOffMelt=110;
    const auto burns=[&](const Vec& d) { return melt && melt->at(d,8).shore>-kOffMelt; };
    for (int i=0;i<many;++i) {
        std::int64_t k=i; if (all>256) { std::uint32_t h=std::uint32_t(i)*2654435761u^faunaDice(t); h^=h>>13; h*=0x5bd1e995u; h^=h>>15; k=(all*i+std::int64_t(h)%all)/256%all; }
        const planet::Tile c{t.face,level,std::int32_t((std::int64_t(t.x)<<down)+k%side),std::int32_t((std::int64_t(t.y)<<down)+k/side)};
        const Vec dir=faunaSpot(c); Site q; q.x=c.x; q.y=c.y; q.whole=one; q.warm=float(s.warmth(dir));
        const double h=s.height(dir,one ? 2 : 60); q.height=float(h);
        if (one) {
            const Vec e=planet::normalize(planet::cross(std::fabs(dir.y)<.9999 ? Vec{0,1,0} : Vec{1,0,0},dir)), n=planet::cross(dir,e); double low=h, high=h;
            for (int a=0;a<8;++a) { const double g=a*planet::kPi/4, z=s.height(planet::normalize(dir+(e*std::sin(g)+n*std::cos(g))*(70/R)),2); low=std::min(low,z); high=std::max(high,z); }
            q.rise=float(high-low); q.dry=low>sea+1.5;
        } else q.dry=h>sea+4;
        if (q.dry && burns(dir)) q.dry=0;
        if (q.dry) {    // what covers it: the mean of a patch of some eighty metres
            constexpr int n=8, W=n+3; double heights[W*W]; planet::Cover cover[W*W]; double a, b; const int face=planet::faceOf(dir,a,b), fine=std::min(level+4,24); const double m=std::ldexp(1.0,fine);
            const auto at=[&](double v) { return std::int32_t(std::clamp((v+1)/2*m,0.0,m-1)); };
            s.fill({face,fine,at(a),at(b)},n,heights,cover); unsigned sum[4]{}, soil[3]{}, shore=0;
            for (const auto& p:cover) { sum[0]+=p.trees; sum[1]+=p.grass; sum[2]+=std::max(p.ice,p.snow); sum[3]+=p.sand; const auto* c=p.stone[0]+p.stone[1]+p.stone[2] ? p.stone : p.color; for (int k=0;k<3;++k) soil[k]+=c[k]; shore+=p.wet; }
            q.trees=std::uint8_t(sum[0]/(W*W)); q.grass=std::uint8_t(sum[1]/(W*W)); q.ice=std::uint8_t(sum[2]/(W*W)); q.sand=std::uint8_t(sum[3]/(W*W)); for (int k=0;k<3;++k) q.soil[k]=std::uint8_t(soil[k]/(W*W)); q.shore=std::uint8_t(shore/(W*W));
        }
        const auto from=out.size(); out.resize(from+sizeof q); std::memcpy(out.data()+from,&q,sizeof q);
    }
}

} // namespace genesis::world
