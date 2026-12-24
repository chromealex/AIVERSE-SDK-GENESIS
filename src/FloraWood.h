#pragma once
// GENESIS flora, wood: trunks, boughs, roots, lianas (Skeleton), and the rind over them (Mesh).
#include "Flora.h"

namespace aiverse::genesis::flora {
/// The wood of one individual. Empty where the genome has none.
inline Skeleton growWood(const Genome& g, int copy) {
    Skeleton s; if (!g.wood.present) return s; const double H=g.wood.height; s.height=H; s.crown=H*.3;
    s.strands.push_back({{{{0,0,0},g.wood.radius},{{0,H,0},g.wood.radius*.3}},Kind::trunk,0,0}); Dice d=dice(g,1,copy);
    for (int i=0;i<200;++i) { const double a=d.in(0,2*kPi), q=d.in(.4,1); const V o{std::cos(a),.3,std::sin(a)}; s.anchors.push_back({V{0,H*q,0}+o*(H*.3*d.roll()),unit(o),{0,1,0},1,.8,d.roll(),Anchor::sprig,1}); } return s;
}
/// Its rind at a distance of kLevels. `shoots`: wood too thin for level 0 goes there.
inline void coverWood(const Genome& g, const Skeleton& s, int level, Mesh& out, std::vector<Strand>* shoots) {
    (void)shoots; const int sides=level==0 ? 12 : level==1 ? 7 : 4;
    for (const auto& w:s.strands) { const auto base=std::uint32_t(out.vertices.size()); double along=0; for (std::size_t i=0;i<w.nodes.size();++i) { const V d=unit(w.nodes[std::min(i+1,w.nodes.size()-1)].at-w.nodes[i ? i-1 : 0].at), x=detail::aside(d), z=cross(d,x); if (i) along+=len(w.nodes[i].at-w.nodes[i-1].at); for (int k=0;k<=sides;++k) { const double a=2*kPi*k/sides; const V o=x*std::cos(a)+z*std::sin(a); out.vertices.push_back({w.nodes[i].at+o*w.nodes[i].r,o,d,double(k)/sides,-along/g.rind.tile,1,0,w.phase}); } }
        for (std::size_t i=0;i+1<w.nodes.size();++i) for (int k=0;k<sides;++k) { const auto q=base+std::uint32_t(int(i)*(sides+1)+k), up=q+std::uint32_t(sides+1); out.index.insert(out.index.end(),{q,up,q+1,q+1,up,up+1}); } }
}
} // namespace aiverse::genesis::flora
