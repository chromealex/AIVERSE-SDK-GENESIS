#pragma once
// Which way the picture of the relief lies on a skin. The pictures of the animals come apart from their models, so a model is read as one without relief and has no
// tangents: every body was lit as if its picture lay along x, and where the skin turned over that axis each fold changed its lit side for its dark one.
#include "engine/render/Model.h"
#include <cmath>
#include <cstdint>
#include <vector>

namespace genesis::world {
/// Tangents for the triangles first..first+count: along the picture to the right, and with cross(normal,tangent)*w up the picture, where green points in glTF.
/// A model that brought its own keeps them.
inline void grain(std::vector<aiverse::render::ModelVertex>& v, const std::vector<std::uint32_t>& index, std::uint32_t first, std::uint32_t count) {
    using namespace aiverse::render; if (count<3) return; std::uint32_t lo=~0u, hi=0;
    for (std::uint32_t i=first;i<first+count;++i) { const auto& t=v[index[i]].tangent; if (t.x!=1 || t.y!=0 || t.z!=0 || t.w!=1) return; lo=std::min(lo,index[i]); hi=std::max(hi,index[i]); }
    std::vector<float3> right(hi-lo+1), up(hi-lo+1);
    for (std::uint32_t i=first;i+2<first+count;i+=3) { const auto &a=v[index[i]], &b=v[index[i+1]], &c=v[index[i+2]]; const float3 p=b.pos-a.pos, q=c.pos-a.pos; const float x1=b.uv.x-a.uv.x, y1=b.uv.y-a.uv.y, x2=c.uv.x-a.uv.x, y2=c.uv.y-a.uv.y, d=x1*y2-x2*y1; if (std::fabs(d)<1e-12f) continue;
        for (int k=0;k<3;++k) { const auto at=index[i+std::uint32_t(k)]-lo; right[at]=right[at]+(p*y2-q*y1)*(1/d); up[at]=up[at]+(p*x2-q*x1)*(1/d); } }
    for (std::uint32_t at=lo;at<=hi;++at) { const float3 r=right[at-lo]; if (!(dot(r,r)>0)) continue; const float3 n=v[at].nrm; float3 t=r-n*dot(n,r); if (dot(t,t)<1e-12f) t=std::fabs(n.x)<.9f ? cross(n,float3{1,0,0}) : cross(n,float3{0,1,0}); t=normalize(t); v[at].tangent={t.x,t.y,t.z,dot(cross(n,t),up[at-lo])<0 ? -1.f : 1.f}; }
}
} // namespace genesis::world
