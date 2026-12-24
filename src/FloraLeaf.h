#pragma once
// GENESIS flora, foliage: what a leaf, a flower and a fruit look like, sprigs of them painted into the atlas, and the cards that wear it.
#include "Flora.h"

namespace aiverse::genesis::flora {
/// The places foliage wants in the atlas: true sizes and shares of the picture (`w` x `h` as wishes, FloraGrow.h packs them).
inline std::vector<Cell> leafCells(const Genome& g) { if (!g.leaf.present) return {}; return {{Cell::sprig,0,0,0,.5,.5,g.leaf.length*4,g.leaf.length*4,.5,1}}; }
/// Paints one of them into a rectangle of pixels; the rest of the picture is not touched. The colour goes on under the edge of the cover, so that smaller copies have no seam.
inline void paintLeaf(const Genome& g, const Cell&, Skin& s, int x, int y, int w, int h) {
    for (int j=0;j<h;++j) for (int i=0;i<w;++i) { auto* c=s.colour.at(x+i,y+j); auto* r=s.relief.at(x+i,y+j); const double u=(i+.5)/w*2-1, v=(j+.5)/h*2-1; c[0]=detail::srgb(g.leaf.top.x); c[1]=detail::srgb(g.leaf.top.y); c[2]=detail::srgb(g.leaf.top.z); c[3]=std::hypot(u*2,v)<1 ? 255 : 0; r[0]=r[1]=128; r[2]=110; r[3]=130; }
}
/// Cards on the anchors of a skeleton. `most`: triangles there is room for; fewer and larger cards at a distance keep the crown as full and as bright.
inline void dressLeaf(const Genome& g, const Skeleton& s, const Atlas& a, int level, int copy, int most, Mesh& out) {
    (void)level; (void)copy; if (a.cells.empty() || !g.leaf.present) return; const Cell& c=a.cells[0]; int n=0;
    for (const auto& q:s.anchors) { if (++n*2>most) break; const V side=unit(cross(q.along,q.up)), nn=unit(cross(side,q.along)); const auto base=std::uint32_t(out.vertices.size()); for (int k=0;k<4;++k) { const double u=k&1, v=k>>1; out.vertices.push_back({q.at+side*((u-c.holdU)*c.wide*q.size)+q.along*((c.holdV-v)*c.tall*q.size),nn,q.along,c.u+u*c.w,c.v+v*c.h,q.open,.5,q.phase}); } out.index.insert(out.index.end(),{base,base+2,base+1,base+1,base+2,base+3}); }
}
} // namespace aiverse::genesis::flora
