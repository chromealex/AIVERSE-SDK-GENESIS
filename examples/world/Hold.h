#pragma once
// The skin of one animal as numbers, posed as it was drawn last: what a camera beside it looks at and must not run into.
//
//   Flesh f;  f.add(vertices, indices, solid);            // the fine copy of a model, once; solid: skin that has an inside, else hair and strips of cloth that are seen from both sides
//   std::vector<float3> skin;  f.pose(rows, skin);        // rows: three rows of four numbers a bone, as they go to the picture
//   Grip g;  f.cast(skin, from, dir, g)  ->  g.way        // the first of it on a ray, below zero: past it
//   f.at(skin, g), f.out(skin, g)                          // that spot in any later pose, and the way out of the skin there
//   const Near n=f.nearest(skin, from);                    // the closest spot; n.metres below zero: `from` is inside
//
// Lengths are those of the rows. Only numbers, no renderer (hold_check.cpp).
#include "engine/spatial/FloatVector.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace genesis::world {

class Flesh {
public:
    using float3=aiverse::render::float3;
    struct Point { float3 at; std::uint8_t joints[4], weights[4]; };
    struct Grip { std::array<std::uint32_t,3> of{}; std::array<float,3> share{}; float way=-1; };
    struct Near { float3 at, out; float metres=1e30f; };

    bool any() const { return !faces_.empty(); }
    std::size_t points() const { return points_.size(); }
    void clear() { std::vector<Point>().swap(points_); std::vector<Face>().swap(faces_); }
    template<class Vertex> void add(const Vertex* v, std::size_t count, const std::uint32_t* index, std::size_t indices, bool solid) {
        const auto base=std::uint32_t(points_.size()); points_.reserve(points_.size()+count); faces_.reserve(faces_.size()+indices/3);
        for (std::size_t i=0;i<count;++i) { Point p; p.at=v[i].pos; for (int k=0;k<4;++k) { p.joints[k]=v[i].joints[k]; p.weights[k]=v[i].weights[k]; } points_.push_back(p); }
        for (std::size_t i=0;i+2<indices;i+=3) faces_.push_back({{base+index[i],base+index[i+1],base+index[i+2]},solid});
    }
    void pose(const float* rows, std::vector<float3>& out) const {
        out.resize(points_.size());
        for (std::size_t i=0;i<points_.size();++i) { const Point& p=points_[i]; float r[12]{}, sum=0;
            for (int k=0;k<4;++k) if (p.weights[k]) { const float w=p.weights[k]; const float* m=rows+std::size_t(p.joints[k])*12; sum+=w; for (int c=0;c<12;++c) r[c]+=m[c]*w; }
            const float s=1/std::max(sum,1e-4f); const auto& a=p.at; out[i]={(r[0]*a.x+r[1]*a.y+r[2]*a.z+r[3])*s,(r[4]*a.x+r[5]*a.y+r[6]*a.z+r[7])*s,(r[8]*a.x+r[9]*a.y+r[10]*a.z+r[11])*s}; }
    }
    bool cast(const std::vector<float3>& skin, float3 from, float3 dir, Grip& g) const {
        g.way=-1; for (const Face& f:faces_) {
            const float3 a=skin[f.of[0]], u=skin[f.of[1]]-a, v=skin[f.of[2]]-a, p=cross(dir,v); const float d=dot(u,p); if (std::fabs(d)<1e-14f) continue;
            const float3 o=from-a, q=cross(o,u); const float s=dot(o,p)/d, t=dot(dir,q)/d, way=dot(v,q)/d; if (s<0 || t<0 || s+t>1 || way<=0 || (g.way>=0 && way>=g.way)) continue;
            g={{f.of[0],f.of[1],f.of[2]},{1-s-t,s,t},way}; }
        return g.way>=0;
    }
    float3 at(const std::vector<float3>& skin, const Grip& g) const { return skin[g.of[0]]*g.share[0]+skin[g.of[1]]*g.share[1]+skin[g.of[2]]*g.share[2]; }
    float3 out(const std::vector<float3>& skin, const Grip& g) const { return unit(cross(skin[g.of[1]]-skin[g.of[0]],skin[g.of[2]]-skin[g.of[0]])); }
    /// `g`, if asked for, holds that spot from then on.
    Near nearest(const std::vector<float3>& skin, float3 from, Grip* g=nullptr) const {
        Near o; float best=1e30f, square=1e30f, lean=0; for (const Face& f:faces_) {
            const float3 a=skin[f.of[0]]-from, u=skin[f.of[1]]-skin[f.of[0]], v=skin[f.of[2]]-skin[f.of[0]]; const float far=dot(a,a), wide=std::max(dot(u,u),dot(v,v)); if (far>square*1.01f+wide+2*std::sqrt(square*wide)) continue;
            float s, t; foot(a,u,v,s,t); const float3 p=a+u*s+v*t; const float d=dot(p,p); if (d>square*1.0001f) continue;
            // At an edge several faces are as near: the one that looks at the eye most squarely says whether that is inside.
            const float3 n=unit(cross(u,v)); const float way=std::sqrt(d), k=way>1e-9f ? -dot(p,n)/way : 1; if (d>square*.9999f && std::fabs(k)<=std::fabs(lean)) { square=std::min(square,d); continue; }
            square=std::min(square,d); best=way; lean=k; const bool in=f.solid && k<0; o={from+p,way>1e-9f ? p*((in ? 1.f : -1.f)/way) : n,in ? -best : best}; if (g) *g={{f.of[0],f.of[1],f.of[2]},{1-s-t,s,t},best}; }
        return o;
    }
private:
    struct Face { std::array<std::uint32_t,3> of; bool solid; };
    static float3 unit(float3 v) { const float l=aiverse::render::length(v); return l>1e-20f ? v*(1/l) : float3{0,1,0}; }
    static float dot(float3 a, float3 b) { return aiverse::render::dot(a,b); }
    static float3 cross(float3 a, float3 b) { return aiverse::render::cross(a,b); }
    /// The point a+u*s+v*t of a triangle that is nearest to the origin.
    static void foot(float3 a, float3 u, float3 v, float& s, float& t) {
        const float uu=dot(u,u), uv=dot(u,v), vv=dot(v,v), au=dot(a,u), av=dot(a,v), D=uu*vv-uv*uv; s=t=0;
        if (D>1e-30f) { s=(uv*av-vv*au)/D; t=(uv*au-uu*av)/D; if (s>=0 && t>=0 && s+t<=1) return; }
        float best=1e30f; const auto tries=[&](float p, float q) { const float3 x=a+u*p+v*q; if (const float d=dot(x,x);d<best) { best=d; s=p; t=q; } }; const auto share=[](float n, float d) { return d>0 ? std::clamp(n/d,0.f,1.f) : 0.f; };
        tries(share(-au,uu),0); tries(0,share(-av,vv)); const float3 w=v-u; const float k=share(-dot(a+u,w),dot(w,w)); tries(1-k,k);
    }
    std::vector<Point> points_; std::vector<Face> faces_;
};

} // namespace genesis::world
