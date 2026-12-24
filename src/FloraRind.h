#pragma once
// GENESIS flora, rind: the picture of bark or skin, one tile of `rind.tile` metres that meets itself on all four sides. Up in the picture is up the stem.
#include "Flora.h"

namespace aiverse::genesis::flora {
inline Skin paintRind(const Genome& g, int size) {
    Skin s{Image(size,size),Image(size,size)}; for (int j=0;j<size;++j) for (int i=0;i<size;++i) { auto* c=s.colour.at(i,j); auto* r=s.relief.at(i,j); const double k=1+.3*detail::noise(float(i)*12/float(size),float(j)*12/float(size),std::uint32_t(g.seed),12,12); c[0]=detail::srgb(g.rind.base.x*k); c[1]=detail::srgb(g.rind.base.y*k); c[2]=detail::srgb(g.rind.base.z*k); c[3]=255; r[0]=r[1]=r[2]=128; r[3]=220; } return s;
}
} // namespace aiverse::genesis::flora
