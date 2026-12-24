#pragma once
// GENESIS flora: a whole plant from its genome, at three distances, with its pictures.
#include "FloraFlesh.h"
#include "FloraLeaf.h"
#include "FloraRind.h"
#include "FloraWood.h"

namespace aiverse::genesis::flora {
namespace detail {
/// Finds every cell its place: `w` and `h` come as wishes and leave as they fit, all by one factor, with room between for smaller copies.
inline void pack(std::vector<Cell>& cells, int size) {
    std::vector<std::size_t> order(cells.size()); for (std::size_t i=0;i<order.size();++i) order[i]=i; std::stable_sort(order.begin(),order.end(),[&](auto a, auto b) { return cells[a].h>cells[b].h; });
    const std::vector<Cell> wish=cells; constexpr int gap=8; double lo=.01, hi=4;
    const auto lay=[&](double k) { int x=gap, y=gap, row=0; for (auto i:order) { const int w=std::max(8,int(wish[i].w*k*size)), h=std::max(8,int(wish[i].h*k*size)); if (w+2*gap>size) return false; if (x+w+gap>size) { x=gap; y+=row+gap; row=0; } if (y+h+gap>size) return false; cells[i].u=double(x)/size; cells[i].v=double(y)/size; cells[i].w=double(w)/size; cells[i].h=double(h)/size; x+=w+gap; row=std::max(row,h); } return true; };
    for (int i=0;i<30;++i) { const double k=std::sqrt(lo*hi); (lay(k) ? lo : hi)=k; } lay(lo);
}
}
/// The atlas alone. size: pixels of a side.
inline Atlas paintAtlas(const Genome& g, int size) {
    Atlas a; a.cells=leafCells(g); const std::size_t leaves=a.cells.size(); for (auto& c:fleshCells(g)) a.cells.push_back(c); if (a.cells.empty()) size=8;
    a.skin={Image(size,size),Image(size,size)}; for (std::size_t i=0;i<a.skin.relief.px.size();i+=4) { a.skin.relief.px[i]=a.skin.relief.px[i+1]=128; a.skin.relief.px[i+3]=200; } if (a.cells.empty()) return a; detail::pack(a.cells,size);
    for (std::size_t i=0;i<a.cells.size();++i) { const auto& c=a.cells[i]; const auto px=[&](double q) { return int(std::lround(q*size)); }; (i<leaves ? paintLeaf : paintFlesh)(g,c,a.skin,px(c.u),px(c.v),px(c.w),px(c.h)); } return a;
}
/// size: pixels of the atlas; the rind has half. variants: individuals that differ in their luck.
inline Model grow(const Genome& g, int size=1024, int variants=3) {
    Model m; m.genome=g; Atlas a=paintAtlas(g,size); m.rind=paintRind(g,size/2);
    for (int copy=0;copy<variants;++copy) { Variant v; const Skeleton wood=growWood(g,copy);
        for (int l=0;l<kLevels;++l) { Skeleton s=wood; auto& o=v.level[l]; coverWood(g,s,l,o.rind,l ? nullptr : &v.shoots); growFlesh(g,a,copy,l,kMost[l]-int(o.rind.index.size()/3),o,s); const int left=kMost[l]-int((o.rind.index.size()+o.leaf.index.size())/3); dressLeaf(g,s,a,l,copy,std::max(left,0),o.leaf);
            if (l==0) { double top=.01, wide=.01; for (const auto* x:{&o.rind,&o.leaf}) for (const auto& q:x->vertices) { top=std::max(top,q.p.y); wide=std::max(wide,std::hypot(q.p.x,q.p.z)); } v.height=top; v.crown=wide; } }
        m.variants.push_back(std::move(v)); }
    m.leaves=std::move(a.skin); return m;
}
} // namespace aiverse::genesis::flora
