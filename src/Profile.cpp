#include "Genesis.h"
#include <algorithm>
#include <cmath>

namespace aiverse::genesis {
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
} // namespace aiverse::genesis
