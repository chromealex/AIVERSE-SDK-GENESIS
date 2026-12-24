#pragma once
// GENESIS flora, flesh: bodies without wood. Caps, columns, pads, barrels, bladders, cups, tubes, sails, coils, coral, brackets, cushions.
#include "Flora.h"

namespace aiverse::genesis::flora {
/// Opaque places in the atlas for what the rind cannot show: gills, the inside of a cup, a sail.
inline std::vector<Cell> fleshCells(const Genome& g) { if (g.flesh.form==Form::none) return {}; return {{Cell::flesh,0,0,0,.4,.4,g.flesh.height,g.flesh.height,.5,1}}; }
inline void paintFlesh(const Genome& g, const Cell&, Skin& s, int x, int y, int w, int h) {
    for (int j=0;j<h;++j) for (int i=0;i<w;++i) { auto* c=s.colour.at(x+i,y+j); auto* r=s.relief.at(x+i,y+j); c[0]=detail::srgb(g.flesh.skin.x); c[1]=detail::srgb(g.flesh.skin.y); c[2]=detail::srgb(g.flesh.skin.z); c[3]=255; r[0]=r[1]=128; r[2]=60; r[3]=100; }
}
/// The bodies of one individual at one distance. They may add anchors (flowers, leaves on a column) to the skeleton; the same ones at every level.
inline void growFlesh(const Genome& g, const Atlas& a, int copy, int level, int most, Level& out, Skeleton& s) {
    (void)a; (void)copy; (void)most; if (g.flesh.form==Form::none) return; const int n=level==0 ? 32 : level==1 ? 16 : 8; const double H=g.flesh.height, R=H*g.flesh.wide; s.height=std::max(s.height,H); s.crown=std::max(s.crown,R); auto& m=out.rind; const auto base=std::uint32_t(m.vertices.size());
    for (int i=0;i<=n/2;++i) for (int k=0;k<=n;++k) { const double q=double(i)/(n/2), t=2*kPi*k/n, r=R*std::sin(kPi*std::min(q*.98+.01,1.)); const V o{std::cos(t),0,-std::sin(t)}; m.vertices.push_back({o*r+V{0,H*q,0},unit(o+V{0,(q-.5)*1.5,0}),{0,1,0},double(k)/n*3,-H*q/g.rind.tile,1,0,0}); }
    for (int i=0;i<n/2;++i) for (int k=0;k<n;++k) { const auto q=base+std::uint32_t(i*(n+1)+k), up=q+std::uint32_t(n+1); m.index.insert(m.index.end(),{q,q+1,up,q+1,up+1,up}); }
}
} // namespace aiverse::genesis::flora
