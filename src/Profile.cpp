#include "Biosphere.h"
#include <algorithm>
#include <cmath>

namespace aiverse::genesis {
// GPU-TWIN: exempt — six scalar art controls for a single specimen export.
Growth growth(const Population& p, const Planet& planet) {
    return growthFromSupply(p,budget(p,planet).energy);
}

Growth growthFromSupply(const Population& p, Real energy) {
    if (p.lineage!=Lineage::Tree) throw std::invalid_argument("Tree population required");
    auto vigor=energy/(energy+Real::fromRatio(4,5));
    auto reach=p.reach.mean(), support=p.support.mean(), allocation=p.allocation.mean();
    auto rounded=[](Real x){return static_cast<int>((x+Real::fromRatio(1,2)).toInt());};
    return {
        rounded(Real::fromInt(1100)+reach*2000+vigor*1900),
        rounded(Real::fromInt(18)+support*32+vigor*55),
        5+rounded(vigor*23+allocation*3),
        rounded(Real::fromInt(320)+allocation*520+vigor*680),
        2+rounded(vigor*6),
        rounded(Real::fromInt(34)+vigor*48+p.membrane.mean()*12),
        rounded(p.spreadingShare*1000)
    };
}

Morphs morphs(const Population& p) {
    auto signedAmount=[](const Distribution& d) {
        return std::clamp(int(std::lround((d.mean().toDouble()-1.0)*1000.0/.6)),-1000,1000);
    };
    int r=signedAmount(p.reach), s=signedAmount(p.support);
    return {std::max(0,-r),std::max(0,r),std::max(0,-s),std::max(0,s)};
}

Profile profile(const Population& p) {
    auto m=morphs(p);
    float r=(m.longReach-m.shortReach)/1000.f;
    float s=(m.heavySupport-m.lightSupport)/1000.f;
    switch(p.lineage) {
        case Lineage::Tree: return {1+.45f*r,1+.28f*s,.15f*(r-s)};
        case Lineage::Deer: return {.96f+.22f*r,1+.10f*s,.06f*(r-s)};
        case Lineage::Human: return {.98f+.14f*r,1+.16f*s,.04f*(r-s)};
    }
    throw std::invalid_argument("Unknown lineage");
}
// Sample the longitudinal scale and the two transverse radii at five
// anatomical landmarks. The baker integrates the first column, so a rigid
// head translates with the neck without stretching. These are art controls.
Anatomy anatomy(const Population& p) {
    auto m=morphs(p);
    const float r=(m.longReach-m.shortReach)/1000.f;
    const float s=(m.heavySupport-m.lightSupport)/1000.f;
    const float a=std::clamp(float(p.allocation.mean().toDouble()-1)/.6f,-1.f,1.f);
    auto h=profile(p).height-1.f;
    using S=Station;
    switch(p.lineage) {
        case Lineage::Human:
            return {S{"sole",0,1,1+.04f*s,1},
                    S{"knee",.28f,1+1.68f*h+.11f*a,1+.12f*s,1+.10f*s},
                    S{"pelvis",.54f,1+1.28f*h-.06f*a,1+.14f*s,1+.10f*s},
                    S{"shoulders",.79f,1+.84f*h-.045f*a,1+.17f*s,1+.12f*s},
                    S{"head",.865f,1,1,1}};
        case Lineage::Deer:
            return {S{"hoof",0,1,1+.06f*s,1},
                    S{"lowerLeg",.19f,1+1.43f*h+.10f*a,1+.14f*s,1+.026f*r},
                    S{"chest",.42f,1+1.06f*h-.07f*a,1+.22f*s,1+.065f*r},
                    S{"withers",.61f,1+.48f*h-.045f*a,1+.10f*s,1+.035f*r},
                    S{"headAndAntlers",.675f,1,1,1}};
        case Lineage::Tree:
            return {S{"root",0,1+.7f*h,1+.40f*s,1+.40f*s},
                    S{"trunk",.20f,1+1.1f*h+.14f*a,1+.35f*s,1+.35f*s},
                    S{"fork",.36f,1+1.1f*h+.10f*a,1+.16f*s,1+.16f*s},
                    S{"crown",.70f,1+.9f*h-.09f*a,1+.18f*s-.10f*a,1+.18f*s-.10f*a},
                    S{"tips",1,1+.6f*h,1+.075f*s,1+.075f*s}};
    }
    throw std::invalid_argument("Unknown lineage");
}
} // namespace aiverse::genesis
