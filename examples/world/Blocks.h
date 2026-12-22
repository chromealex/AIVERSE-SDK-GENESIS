#pragma once
// Broken stones: noise, the shape of a block and balls of triangles to draw it on. Shared by the rings and the belts.
#include "../planet/Tile.h"
#include <cstdint>
#include <map>
#include <utility>
#include <vector>

namespace genesis::world::blocks {

struct Range { std::uint32_t first=0, count=0; };
struct Balls { std::vector<float> dirs; std::vector<std::uint32_t> index; std::vector<Range> ranges; };

/// As hash() of kNoise.
inline std::uint32_t hash(std::uint32_t x, std::uint32_t y, std::uint32_t z, std::uint32_t s) {
    std::uint32_t h=s*0x9E3779B1u; h=(h^x)*0x85EBCA77u; h^=h>>15; h=(h^y)*0xC2B2AE3Du; h^=h>>13; h=(h^z)*0x27D4EB2Fu; h^=h>>16; return (h*0x165667B1u)^(h>>11);
}

/// Balls of triangles, one for every number of halvings; the shader makes a block of a direction.
inline Balls balls(const std::vector<int>& halvings) {
    using planet::Vec;
    Balls b;
    for (const int halve:halvings) {
        const double g=(1+std::sqrt(5.0))/2; std::vector<Vec> v; for (const Vec& p:{Vec{-1,g,0},{1,g,0},{-1,-g,0},{1,-g,0},{0,-1,g},{0,1,g},{0,-1,-g},{0,1,-g},{g,0,-1},{g,0,1},{-g,0,-1},{-g,0,1}}) v.push_back(planet::normalize(p));
        std::vector<std::uint32_t> t={0,11,5,0,5,1,0,1,7,0,7,10,0,10,11,1,5,9,5,11,4,11,10,2,10,7,6,7,1,8,3,9,4,3,4,2,3,2,6,3,6,8,3,8,9,4,9,5,2,4,11,6,2,10,8,6,7,9,8,1};
        for (int s=0;s<halve;++s) {
            std::map<std::pair<std::uint32_t,std::uint32_t>,std::uint32_t> mid; std::vector<std::uint32_t> n;
            const auto half=[&](std::uint32_t a,std::uint32_t c) { const auto [i,fresh]=mid.try_emplace({std::min(a,c),std::max(a,c)},std::uint32_t(v.size())); if (fresh) v.push_back(planet::normalize(v[a]+v[c])); return i->second; };
            for (std::size_t i=0;i<t.size();i+=3) { const auto a=t[i], c=t[i+1], e=t[i+2], d=half(a,c), f=half(c,e), h=half(e,a); n.insert(n.end(),{a,d,h,c,f,d,e,h,f,d,f,h}); }
            t=std::move(n);
        }
        b.ranges.push_back({std::uint32_t(b.index.size()),std::uint32_t(t.size())}); const auto first=std::uint32_t(b.dirs.size()/3);
        for (const auto i:t) b.index.push_back(first+i);
        for (const Vec& p:v) b.dirs.insert(b.dirs.end(),{float(p.x),float(p.y),float(p.z)});
    }
    return b;
}

inline constexpr const char* kNoise=R"(
uint hash(ivec3 p,uint s){ uint h=s*0x9E3779B1u; h=(h^uint(p.x))*0x85EBCA77u; h^=h>>15; h=(h^uint(p.y))*0xC2B2AE3Du; h^=h>>13; h=(h^uint(p.z))*0x27D4EB2Fu; h^=h>>16; return h*0x165667B1u^h>>11; }
float r01(uint h){ return float(h&0xffffffu)/16777215.; }
vec3 grad(uint h){ float z=float(h&0xffffu)/32767.5-1., a=float(h>>16)*9.58738e-5, r=sqrt(max(0.,1.-z*z)); return vec3(r*cos(a),r*sin(a),z); }
vec4 noisedAt(ivec3 b,vec3 x,uint s){                      // gradient noise and its slope; the cell may be named in whole numbers
  ivec3 i=ivec3(floor(x)); vec3 f=x-vec3(i), u=f*f*f*(f*(f*6.-15.)+10.), du=30.*f*f*(f*(f-2.)+1.); i+=b;
  vec3 ga=grad(hash(i,s)),gb=grad(hash(i+ivec3(1,0,0),s)),gc=grad(hash(i+ivec3(0,1,0),s)),gd=grad(hash(i+ivec3(1,1,0),s)),ge=grad(hash(i+ivec3(0,0,1),s)),gf=grad(hash(i+ivec3(1,0,1),s)),gg=grad(hash(i+ivec3(0,1,1),s)),gh=grad(hash(i+ivec3(1,1,1),s));
  float va=dot(ga,f),vb=dot(gb,f-vec3(1,0,0)),vc=dot(gc,f-vec3(0,1,0)),vd=dot(gd,f-vec3(1,1,0)),ve=dot(ge,f-vec3(0,0,1)),vf=dot(gf,f-vec3(1,0,1)),vg=dot(gg,f-vec3(0,1,1)),vh=dot(gh,f-vec3(1,1,1));
  return vec4(va+u.x*(vb-va)+u.y*(vc-va)+u.z*(ve-va)+u.x*u.y*(va-vb-vc+vd)+u.y*u.z*(va-vc-ve+vg)+u.z*u.x*(va-vb-ve+vf)+(-va+vb+vc-vd+ve-vf-vg+vh)*u.x*u.y*u.z,
ga+u.x*(gb-ga)+u.y*(gc-ga)+u.z*(ge-ga)+u.x*u.y*(ga-gb-gc+gd)+u.y*u.z*(ga-gc-ge+gg)+u.z*u.x*(ga-gb-ge+gf)+(-ga+gb+gc-gd+ge-gf-gg+gh)*u.x*u.y*u.z
+du*(vec3(vb,vc,ve)-va+u.yzx*vec3(va-vb-vc+vd,va-vc-ve+vg,va-vb-ve+vf)+u.zxy*vec3(va-vb-ve+vf,va-vb-vc+vd,va-vc-ve+vg)+u.yzx*u.zxy*(-va+vb+vc-vd+ve-vf-vg+vh))); }
vec4 noised(vec3 x,uint s){ return noisedAt(ivec3(0),x,s); }
)";
// A block: a ball cut by planes, as things break, with ever finer relief. d: direction, finest: metres.
inline constexpr const char* kShape=R"(
vec4 hull(vec3 d,uint id){                                // slope and size of a rounded polyhedron along d
  float s=1.; vec3 g=d; for(int i=0;i<7;i++){ uint h=hash(ivec3(i,int(id&0xffffu),int(id>>16)),31u); vec3 n=grad(h); float k=1./(.60+.40*r01(h*7919u)), x=max(dot(d,n)*k,0.), y=x*x*x; y*=y*y*x; s+=y; g+=n*(k*y/max(x,1e-4)); }
  float G=pow(s,.1); return vec4(normalize(g),1./G); }
vec4 relief(vec3 d,uint id,float a,float finest,out vec3 slope){ // displacement, its slope, and hollows for the colour
  slope=vec3(0.); float h=0., f=1.25, amp=.20, low=0., mid=0.; vec3 off=vec3(id&63u,id>>6&63u,id>>12&63u);
  for(int j=0;j<12;j++){ float l=a/f, w=smoothstep(finest*1.5,finest*4.,l); if(w<=0.||l<.0022) break; vec4 n=noised(d*f+off,uint(3+j)); float r=j<3?1.:1.-.45*abs(n.x)*2.; h+=n.x*amp*w; slope+=n.yzw*(amp*f*w*r); if(j<3) low+=n.x*amp; else mid+=n.x*amp*w; f*=2.13; amp*=j<4?.44:.455; }
  return vec4(h,low,mid,0.); }
)";

} // namespace genesis::world::blocks
