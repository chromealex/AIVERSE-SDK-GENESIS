#pragma once
// Bodies made of numbers, gathered into one model of the engine: thousands of cells or grains are then a single draw.
#include "engine/render/Model.h"
#include <cmath>
#include <cstdint>
#include <functional>
#include <memory>
#include <vector>

namespace genesis::stage {
using aiverse::render::ModelVertex;
using aiverse::render::Material;
using aiverse::render::quat;
using aiverse::render::float2;
using aiverse::render::float3;
using aiverse::render::float4;
using aiverse::render::cross;
using aiverse::render::dot;
using aiverse::render::length;
using aiverse::render::normalize;

/// The same numbers on every machine.
struct Dice { std::uint32_t a; float operator()() { a+=0x6D2B79F5u; std::uint32_t t=(a^a>>15)*(1|a); t=(t+(t^t>>7)*(61|t))^t; return float((t^t>>14)/4294967296.0); } };
/// Smooth noise, about -1..1.
class Noise {
    std::uint32_t seed_;
    float corner(int x, int y, int z) const { std::uint32_t n=std::uint32_t(x)*374761393u^std::uint32_t(y)*668265263u^std::uint32_t(z)*2147483647u^seed_*1274126177u; n=(n^n>>13)*1274126177u; return float((n^n>>16)/2147483648.0-1); }
    float one(float x, float y, float z) const {
        const int i=int(std::floor(x)), j=int(std::floor(y)), k=int(std::floor(z)); const auto s=[](float t) { return t*t*(3-2*t); }; const float u=s(x-float(i)), v=s(y-float(j)), w=s(z-float(k));
        const auto flat=[&](int c) { const float a=corner(i,j,c), b=corner(i+1,j,c), d=corner(i,j+1,c), e=corner(i+1,j+1,c); return (a+(b-a)*u)+((d+(e-d)*u)-(a+(b-a)*u))*v; };
        const float a=flat(k); return a+(flat(k+1)-a)*w;
    }
public:
    explicit Noise(std::uint32_t seed) : seed_(seed) {}
    float operator()(float x, float y=0, float z=0) const { float r=0, a=.55f; for (int i=0;i<4;++i) { r+=a*one(x,y,z); x*=2.03f; y*=2.03f; z*=2.03f; a*=.5f; } return r; }
};
inline float smooth(float a, float b, float x) { const float t=std::clamp((x-a)/(b-a),0.f,1.f); return t*t*(3-2*t); }

/// A colour as pages write it, in linear light.
inline float3 lit(std::uint32_t hex) { const auto f=[](std::uint32_t v) { const float c=float(v&255)/255; return c<=.04045f ? c/12.92f : std::pow((c+.055f)/1.055f,2.4f); }; return {f(hex>>16),f(hex>>8),f(hex)}; }
/// The same with hue, strength and lightness moved a little.
inline float3 vary(std::uint32_t hex, Dice& r, float k=.12f) {
    float c[3]{float(hex>>16&255)/255,float(hex>>8&255)/255,float(hex&255)/255}; const float hi=std::max({c[0],c[1],c[2]}), lo=std::min({c[0],c[1],c[2]}), l=(hi+lo)/2, d=hi-lo; float h=0, s=0;
    if (d>1e-6f) { s=d/(1-std::fabs(2*l-1)); h=hi==c[0] ? std::fmod((c[1]-c[2])/d+6,6.f) : hi==c[1] ? (c[2]-c[0])/d+2 : (c[0]-c[1])/d+4; h/=6; }
    h+=(r()-.5f)*k*.25f; s=std::clamp(s+(r()-.5f)*k,0.f,1.f); const float L=std::clamp(l+(r()-.5f)*k,0.f,1.f), a=s*std::min(L,1-L);
    const auto f=[&](float n) { const float q=std::fmod(n+h*12+24,12.f), v=L-a*std::max(-1.f,std::min({q-3,9-q,1.f})); return v<=.04045f ? v/12.92f : std::pow((v+.055f)/1.055f,2.4f); };
    return {f(0),f(8),f(4)};
}

/// A small mesh to be repeated.
struct Shape { std::vector<float3> pos, nrm; std::vector<float2> uv; std::vector<std::uint32_t> index;
    /// A grid of (across+1) x (along+1) points; `wind` turns its sides over.
    void grid(int across, int along, const std::function<void(float,float,float3&,float3&)>& f) {
        const auto base=std::uint32_t(pos.size());
        for (int j=0;j<=along;++j) for (int i=0;i<=across;++i) { float3 p, n; const float u=float(i)/float(across), v=float(j)/float(along); f(u,v,p,n); pos.push_back(p); nrm.push_back(n); uv.push_back({u,v}); }
        for (int j=0;j<along;++j) for (int i=0;i<across;++i) { const std::uint32_t a=base+std::uint32_t(j*(across+1)+i), b=a+1, c=a+std::uint32_t(across)+1, d=c+1; for (std::uint32_t q:{a,b,c,b,d,c}) index.push_back(q); }
    }
    void normals() {
        std::fill(nrm.begin(),nrm.end(),float3{0,0,0});
        for (std::size_t i=0;i<index.size();i+=3) { const float3 a=pos[index[i]], n=cross(pos[index[i+1]]-a,pos[index[i+2]]-a); for (int k=0;k<3;++k) nrm[index[i+std::size_t(k)]]=nrm[index[i+std::size_t(k)]]+n; }
        for (auto& n:nrm) { const float l=length(n); n=l>0 ? n*(1/l) : float3{0,1,0}; }
    }
    /// Triangles look where their normals look.
    Shape& face() { for (std::size_t i=0;i<index.size();i+=3) { const float3 a=pos[index[i]], n=cross(pos[index[i+1]]-a,pos[index[i+2]]-a); if (dot(n,nrm[index[i]]+nrm[index[i+1]]+nrm[index[i+2]])<0) std::swap(index[i+1],index[i+2]); } return *this; }
};
/// Turned round the axis Y: `line` gives radius and height for 0..1 from below.
inline Shape turned(int around, int along, const std::function<float2(float)>& line) {
    Shape s; s.grid(around,along,[&](float u, float v, float3& p, float3& n) {
        const float2 a=line(std::max(v-.004f,0.f)), b=line(std::min(v+.004f,1.f)), q=line(v); const float t=u*6.2831853f, c=std::cos(t), z=std::sin(t);
        p={q.x*c,q.y,q.x*z}; float2 d{b.x-a.x,b.y-a.y}; const float l=std::max(std::hypot(d.x,d.y),1e-9f); n={d.y/l*c,-d.x/l,d.y/l*z}; });
    return std::move(s.face());
}
inline Shape ball(int around, int along) { return turned(around,along,[](float v) { const float a=v*3.14159265f; return float2{std::sin(a),-std::cos(a)}; }); }
/// A rod with round ends: radius r, straight part h.
inline Shape capsule(float r, float h, int around, int along) {
    const float cap=r*1.5707963f, all=2*cap+h; return turned(around,along,[=](float v) { const float s=v*all; if (s<cap) { const float a=s/r; return float2{r*std::sin(a),-h/2-r*std::cos(a)}; } if (s<cap+h) return float2{r,s-cap-h/2}; const float a=(s-cap-h)/r; return float2{r*std::cos(a),h/2+r*std::sin(a)}; });
}
/// A smooth way through points, 0..1.
struct Way { std::vector<float3> p;
    float3 at(float t) const { const int n=int(p.size())-1; const float x=std::clamp(t,0.f,1.f)*float(n); const int i=std::min(int(x),n-1); const float u=x-float(i); const float3 b=p[std::size_t(i)], c=p[std::size_t(i+1)], a=i ? p[std::size_t(i-1)] : b*2.f-c, d=i+2<=n ? p[std::size_t(i+2)] : c*2.f-b;
        return (b*2.f+(c-a)*u+(a*2.f-b*5.f+c*4.f-d)*(u*u)+(b*3.f-a-c*3.f+d)*(u*u*u))*.5f; }
    float3 along(float t) const { return normalize(at(std::min(t+.002f,1.f))-at(std::max(t-.002f,0.f))); }
    float length(int n=200) const { float l=0; float3 a=at(0); for (int i=1;i<=n;++i) { const float3 b=at(float(i)/float(n)); l+=aiverse::render::length(b-a); a=b; } return l; }
};
inline Shape tube(const Way& w, int along, float radius, int around) {
    std::vector<float3> side; float3 s=normalize(cross(w.along(0),std::fabs(w.along(0).y)<.9f ? float3{0,1,0} : float3{1,0,0}));
    for (int j=0;j<=along;++j) { const float3 t=w.along(float(j)/float(along)); s=normalize(s-t*dot(s,t)); side.push_back(s); }
    Shape o; o.grid(around,along,[&](float u, float v, float3& p, float3& n) { const float3 t=w.along(v), a=side[std::size_t(std::lround(v*float(along)))], b=cross(t,a); const float q=u*6.2831853f; n=a*std::cos(q)+b*std::sin(q); p=w.at(v)+n*radius; });
    return std::move(o.face());
}
/// The turn that takes the axis Y to `d`.
inline quat upTo(float3 d) { const float c=d.y; if (c<-.9999f) return {1,0,0,0}; const float3 a=cross(float3{0,1,0},d); return aiverse::render::qnormalize({a.x,a.y,a.z,1+c}); }

inline aiverse::render::Image grain() {
    constexpr int N=128; const Noise n(77); std::vector<float> h(N*N); const auto t=[](int i) { return float(i)*6.2831853f/N; };
    for (int y=0;y<N;++y) for (int x=0;x<N;++x) { const float a=t(x), b=t(y); h[std::size_t(y*N+x)]=n(std::cos(a)*1.6f+std::sin(b)*1.3f,std::sin(a)*1.6f+7,std::cos(b)*1.6f); }
    aiverse::render::Image i; i.name="grain"; i.width=i.height=N; i.rgba.resize(N*N*4); const auto at=[&](int x, int y) { return h[std::size_t((y&(N-1))*N+(x&(N-1)))]; };
    for (int y=0;y<N;++y) for (int x=0;x<N;++x) { const float3 v=normalize({(at(x-1,y)-at(x+1,y))*6,(at(x,y-1)-at(x,y+1))*6,1}); auto* o=&i.rgba[std::size_t(y*N+x)*4]; o[0]=std::uint8_t(v.x*127+128); o[1]=std::uint8_t(v.y*127+128); o[2]=std::uint8_t(v.z*127+128); o[3]=255; }
    return i;
}

/// Gathers shapes by material into one model.
class Heap {
    struct Pile { Material material; std::vector<ModelVertex> v; std::vector<std::uint32_t> i; }; std::vector<Pile> piles_;
public:
    int pile(float rough, float4 colour={1,1,1,1}, float3 glow={0,0,0}) {
        Pile p; auto& m=p.material; m.name="made"+std::to_string(piles_.size()); m.roughness=rough; m.baseColor=colour; m.emissive=glow; if (colour.w<1) { m.alpha=aiverse::render::AlphaMode::Blend; m.castShadow=false; } piles_.push_back(std::move(p)); return int(piles_.size())-1; }
    /// Fine unevenness of a surface that light catches: one repeating picture, `tile` of a shape says how often.
    void rough(int k) { piles_[std::size_t(k)].material.normalTex=0; }
    void add(int k, const Shape& s, float3 at={0,0,0}, quat turn={0,0,0,1}, float3 size={1,1,1}, float3 colour={1,1,1}, const std::vector<float3>* each=nullptr, float2 tile={1,1}) {
        auto& p=piles_[std::size_t(k)]; const auto base=std::uint32_t(p.v.size());
        const auto byte=[](float c) { return std::uint32_t(std::clamp(c,0.f,1.f)*255+.5f); };
        for (std::size_t n=0;n<s.pos.size();++n) { ModelVertex v; const float3 q=s.pos[n], m=s.nrm[n]; v.pos=at+turn.rotate({q.x*size.x,q.y*size.y,q.z*size.z}); v.nrm=normalize(turn.rotate({m.x/size.x,m.y/size.y,m.z/size.z})); v.uv={s.uv[n].x*tile.x,s.uv[n].y*tile.y};
            const float3 c=each ? (*each)[n] : colour; v.color=byte(c.x)|byte(c.y)<<8|byte(c.z)<<16|255u<<24; p.v.push_back(v); }
        for (std::uint32_t q:s.index) p.i.push_back(base+q);
    }
    /// Sun and shade once for ever, in the colours: for a still scene on a weak phone. `sun` points at the sun, `soft` is the width of the edge.
    void shade(float3 sun, float soft, float deep) {
        constexpr int N=640; const float3 a=normalize(cross(std::fabs(sun.y)<.9f ? float3{0,1,0} : float3{1,0,0},sun)), b=cross(sun,a); float lo[2]{1e9f,1e9f}, hi[2]{-1e9f,-1e9f};
        for (auto& p:piles_) if (p.material.castShadow) for (auto& v:p.v) { const float q[2]{dot(v.pos,a),dot(v.pos,b)}; for (int i=0;i<2;++i) { lo[i]=std::min(lo[i],q[i]); hi[i]=std::max(hi[i],q[i]); } }
        const float k=float(N-1)/std::max({hi[0]-lo[0],hi[1]-lo[1],1e-6f}); std::vector<float> near(N*N,-1e9f); const auto at=[&](float3 p) { return float3{(dot(p,a)-lo[0])*k,(dot(p,b)-lo[1])*k,dot(p,sun)}; };
        for (auto& p:piles_) if (p.material.castShadow) for (std::size_t i=0;i<p.i.size();i+=3) { const float3 q=at(p.v[p.i[i]].pos), r=at(p.v[p.i[i+1]].pos), s=at(p.v[p.i[i+2]].pos); const float area=(r.x-q.x)*(s.y-q.y)-(r.y-q.y)*(s.x-q.x); if (std::fabs(area)<1e-6f) continue;
            const int x0=std::max(0,int(std::ceil(std::min({q.x,r.x,s.x})))), x1=std::min(N-1,int(std::max({q.x,r.x,s.x}))), y0=std::max(0,int(std::ceil(std::min({q.y,r.y,s.y})))), y1=std::min(N-1,int(std::max({q.y,r.y,s.y})));
            for (int y=y0;y<=y1;++y) for (int x=x0;x<=x1;++x) { const float X=float(x), Y=float(y), u=((X-q.x)*(s.y-q.y)-(Y-q.y)*(s.x-q.x))/area, v=((r.x-q.x)*(Y-q.y)-(r.y-q.y)*(X-q.x))/area; if (u<0 || v<0 || u+v>1) continue; auto& n=near[std::size_t(y*N+x)]; n=std::max(n,q.z+(r.z-q.z)*u+(s.z-q.z)*v); } }
        for (auto& p:piles_) if (p.material.alpha==aiverse::render::AlphaMode::Opaque) for (auto& v:p.v) { const float3 q=at(v.pos+v.nrm*soft); int lit=0; for (int i=0;i<9;++i) { const int x=int(q.x+(float(i%3)-1)*soft*k+.5f), y=int(q.y+(float(i/3)-1)*soft*k+.5f); lit+=x<0 || y<0 || x>=N || y>=N || near[std::size_t(y*N+x)]<q.z+soft*.7f; }
            const float g=deep+(1-deep)*float(lit)/9; std::uint32_t c=v.color&0xff000000u; for (int i=0;i<24;i+=8) c|=std::uint32_t(float(v.color>>i&255)*g+.5f)<<i; v.color=c; }
    }
    std::unique_ptr<aiverse::render::Model> model(const char* name) {
        using namespace aiverse::render; auto m=std::make_unique<Model>(); m->path=name; m->batching.autoLod=false; MeshDef mesh; mesh.name=name;
        for (auto& p:piles_) { if (p.i.empty()) continue; Primitive q; q.firstIndex=std::uint32_t(m->indices.size()); q.indexCount=std::uint32_t(p.i.size()); q.firstVertex=std::uint32_t(m->vertices.size()); q.vertexCount=std::uint32_t(p.v.size()); q.material=int(m->materials.size());
            for (std::uint32_t i:p.i) m->indices.push_back(i+q.firstVertex); m->vertices.insert(m->vertices.end(),p.v.begin(),p.v.end()); m->materials.push_back(p.material); mesh.primitives.push_back(q);
            if (p.material.normalTex==0) { generateTangents(m->vertices,m->indices,q.firstIndex,q.indexCount); if (m->images.empty()) m->images.push_back(grain()); } }
        m->meshes.push_back(std::move(mesh)); Node n; n.name=name; n.mesh=0; m->nodes.push_back(n); m->finalize(); piles_.clear(); return m;
    }
};
} // namespace genesis::stage
