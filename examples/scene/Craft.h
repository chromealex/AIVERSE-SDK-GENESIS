// What a people of genesis_wild builds, as shapes and surfaces: stone, thatch, timber, planks, daub,
// cloth and trodden earth instead of flat-coloured boxes and cones.
//
// The models and the maps of their surfaces are made in Blender (tools/blender: surfaces.py, kit.py) and
// lie in examples/scene/kit; GENESIS_KIT_DIR names another place. Without those files everything here is
// drawn from the simpler shapes below: every surface is a height field turned into colour and a tangent
// normal map, so a village never needs a package. A shape is made of patches: a patch is a function from the unit square to
// space, with the normals taken from its own differences, so a rough stone, a sagging awning and a
// thatched roof are one line each. Shapes have the size a village uses (Settlement.h, Culture.h) and are
// scaled a little per building; equal ones share a model and are drawn instanced.
//
// Presentation only and deterministic: a shape depends on its arguments and nothing else.
#pragma once
#include "engine/render/Model.h"
#include "engine/render/Renderer3D.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <deque>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace aiverse::genesis::scene::craft {
using render::float2;
using render::float3;
using render::float4;
using render::mat4;

inline constexpr float kPi=3.14159265f;

// ---- noise: a hash of a lattice point and its smooth interpolation, 0..1; wrap > 0 repeats the lattice
inline float hash(int x,int y,int salt=0) {
    std::uint32_t h=std::uint32_t(x)*374761393u+std::uint32_t(y)*668265263u+std::uint32_t(salt)*2246822519u;
    h=(h^(h>>13))*1274126177u;
    return float((h^(h>>16))&0xffffffu)/16777215.f;
}
inline float noise(float x,float y,int salt=0,int wrapX=0,int wrapY=0) {
    const float fx=std::floor(x), fy=std::floor(y);
    const auto at=[&](int i,int j) {
        if (wrapX>0) i=((i%wrapX)+wrapX)%wrapX;
        if (wrapY>0) j=((j%wrapY)+wrapY)%wrapY;
        return hash(i,j,salt);
    };
    float u=x-fx, v=y-fy;
    u=u*u*(3-2*u); v=v*v*(3-2*v);
    const int i=int(fx), j=int(fy);
    return (at(i,j)*(1-u)+at(i+1,j)*u)*(1-v)+(at(i,j+1)*(1-u)+at(i+1,j+1)*u)*v;
}
inline float smooth(float a,float b,float v) { const float t=std::clamp((v-a)/(b-a),0.f,1.f); return t*t*(3-2*t); }

// ---- surfaces
enum class Surface : std::uint8_t { masonry, rock, thatch, timber, planks, daub, cloth, earth, coral, cobble };
inline constexpr int surfaces=10;
inline constexpr const char* surfaceName[surfaces]={"masonry","rock","thatch","timber","planks","daub","cloth","earth","coral","cobble"};

// One texel: height 0..1 and colour (display values).
struct Texel { float height=.5f; float3 colour{1,1,1}; };

// u and v in 0..1; every surface repeats.
inline Texel texel(Surface s,float u,float v) {
    const auto fbm=[&](int fx,int fy,int salt) {
        return noise(u*float(fx),v*float(fy),salt,fx,fy)*.55f+noise(u*float(fx*2),v*float(fy*2),salt+1,fx*2,fy*2)*.29f+noise(u*float(fx*4),v*float(fy*4),salt+2,fx*4,fy*4)*.16f;
    };
    Texel t;
    switch (s) {
        case Surface::cobble:
        case Surface::masonry: {   // rubble courses of uneven stones in earth mortar
            constexpr int rows=7;
            const float wu=u+(fbm(6,6,3)-.5f)*.05f, wv=v+(fbm(6,6,9)-.5f)*.045f;
            const float y=wv*rows;
            const int row=int(std::floor(y)), r=((row%rows)+rows)%rows;
            const float fy=y-float(row);
            const int n=4+int(hash(r,0,21)*3.f);
            const float x=(wu+hash(r,1,22))*float(n);
            const int col=int(std::floor(x));
            const auto cut=[&](int k) { return float(k)+(hash(((k%n)+n)%n,r,23)-.5f)*.55f; };   // where stone k begins
            int k=col;
            if (x<cut(k)) --k; else if (x>=cut(k+1)) ++k;
            const float a=cut(k), b=cut(k+1);
            const int id=((k%n)+n)%n;
            const float edge=std::min(std::min(x-a,b-x)/float(n)*float(rows),std::min(fy,1-fy));
            const float face=smooth(.03f,.16f,edge);
            const float rough=fbm(24,24,31);
            t.height=face*(.62f+.2f*hash(id,r,25)+.18f*rough)+(1-face)*.18f*rough;
            const float tone=.58f+.3f*hash(id,r,26)+.24f*(rough-.5f), warm=(hash(id,r,27)-.5f)*.09f;
            const float3 stone{tone+warm,tone,tone-warm*1.1f}, mortar{.40f,.36f,.30f};
            const float lichen=smooth(.6f,.75f,fbm(9,9,41))*.35f;
            const float3 c=stone*(1-lichen)+float3{.52f,.54f,.40f}*lichen;
            t.colour=c*face+mortar*(1-face)*(.7f+.5f*rough);
            break;
        }
        case Surface::rock: {
            const float a=fbm(4,4,51), b=fbm(16,16,54), crack=std::fabs(fbm(6,6,58)-.5f);
            const float c=smooth(0,.035f,crack);
            t.height=a*.55f+b*.35f+c*.1f;
            const float tone=.5f+.3f*a+.34f*(b-.5f);
            const float lichen=smooth(.56f,.72f,fbm(7,7,61))*.45f;
            t.colour=(float3{tone,tone*.985f,tone*.95f}*(1-lichen)+float3{.55f,.56f,.42f}*lichen)*(.6f+.4f*c);
            break;
        }
        case Surface::thatch: {    // bundles of straw laid in courses, each over the next
            constexpr int courses=3;
            const float ragged=noise(u*48,0,71,48,1)*.16f+noise(u*17,0,72,17,1)*.14f;
            const float y=v*courses+ragged;
            const float in=y-std::floor(y);          // 0 at a course's top, 1 at its cut ends
            const float straw=noise(u*150+noise(u*9,v*5,73,9,5)*2.5f,v*7,74,0,7)*.6f+noise(u*70+noise(u*9,v*5,73,9,5)*2.f,v*4,75,0,4)*.4f;
            const float wrap=smooth(0,.03f,std::min(u,1-u));   // the warp does not repeat exactly: fade it at the seam
            const float str=straw*wrap+.5f*(1-wrap);
            t.height=.25f+.4f*in+.35f*str;
            const float shade=in>.93f ? .55f : .72f+.28f*smooth(0,.35f,in);
            const float tone=(.55f+.55f*str)*shade, old=fbm(5,5,77);
            t.colour=(float3{.80f,.70f,.50f}*(1-old*.55f)+float3{.52f,.50f,.45f}*old*.55f)*tone;
            break;
        }
        case Surface::timber: {    // bark and weathered grain along v
            const float w=noise(u*5,v*3,81,5,3)*.08f;
            const float g=noise((u+w)*34,v*3,82,34,3)*.55f+noise((u+w)*88,v*6,83,88,6)*.45f;
            const float crack=smooth(.62f,.7f,noise((u+w)*20,v*2.f,84,20,2));
            t.height=g*.8f*(1-crack*.8f)+.1f;
            const float tone=(.5f+.5f*g)*(1-crack*.5f);
            const float grey=fbm(4,4,86);
            t.colour=(float3{.62f,.50f,.38f}*(1-grey*.6f)+float3{.56f,.53f,.48f}*grey*.6f)*tone;
            break;
        }
        case Surface::planks: {
            constexpr int n=6;
            const float x=u*n; const int k=int(x)%n; const float in=x-std::floor(x);
            const float gap=smooth(.0f,.05f,std::min(in,1-in));
            const float g=noise(u*90,v*3+hash(k,0,91)*7,92,90,0)*.6f+noise(u*200,v*7,93,200,7)*.4f;
            t.height=gap*(.6f+.15f*hash(k,1,94)+.2f*g);
            const float tone=(.55f+.25f*hash(k,2,95)+.3f*(g-.5f))*(.25f+.75f*gap);
            t.colour=float3{1.f,.84f,.66f}*tone;
            break;
        }
        case Surface::daub: {      // clay smoothed by hand, straw in it, dry cracks
            const float a=fbm(5,5,101), b=fbm(22,22,104);
            const float crack=smooth(0,.022f,std::fabs(fbm(5,5,107)-.5f)+.012f*b);
            const float straw=smooth(.86f,.93f,noise(u*60,v*14,110,60,14))*.5f+smooth(.86f,.93f,noise(u*14,v*60,111,14,60))*.5f;
            t.height=a*.6f+b*.2f+crack*.12f+straw*.08f;
            const float tone=(.62f+.36f*(a-.5f)+.2f*(b-.5f)+.1f*straw)*(.62f+.38f*crack);
            t.colour=float3{1.f,.86f,.70f}*tone;
            break;
        }
        case Surface::cloth: {
            const float a=std::sin(u*2*kPi*64)*.5f+.5f, b=std::sin(v*2*kPi*64)*.5f+.5f;
            const float f=fbm(5,5,121);
            t.height=.4f+.3f*(a*.5f+b*.5f)+.3f*f;
            const float tone=.7f+.12f*(a+b)*.5f+.3f*(f-.5f);
            t.colour={tone,tone*.98f,tone*.94f};
            break;
        }
        case Surface::earth: {     // trodden soil: dust, crumbs and small stones
            const float a=fbm(4,4,131), b=fbm(26,26,134);
            float stone=0, tint=0;
            constexpr int n=22;
            const float x=u*n, y=v*n;
            for (int dj=-1;dj<=1;++dj) for (int di=-1;di<=1;++di) {
                const int i=int(std::floor(x))+di, j=int(std::floor(y))+dj, wi=((i%n)+n)%n, wj=((j%n)+n)%n;
                if (hash(wi,wj,137)<.62f) continue;
                const float cx=float(i)+.2f+.6f*hash(wi,wj,138), cy=float(j)+.2f+.6f*hash(wi,wj,139), r=.1f+.28f*hash(wi,wj,140)*hash(wi,wj,141);
                const float d=std::hypot(x-cx,(y-cy)*(.8f+.5f*hash(wi,wj,142)))/r;
                if (d<1) { stone=std::max(stone,std::sqrt(1-d*d)); tint=hash(wi,wj,143); }
            }
            t.height=a*.4f+b*.3f+stone*.3f;
            const float tone=.62f+.3f*(a-.5f)+.3f*(b-.5f);
            t.colour=float3{1.f,.88f,.72f}*tone*(1-smooth(0,.4f,stone))+float3{.78f,.75f,.70f}*(.6f+.5f*tint)*smooth(0,.4f,stone);
            break;
        }
        case Surface::coral: {     // cups of polyps, each with a dark mouth
            constexpr int n=18;
            const float x=u*n, y=v*n;
            float best=9, id=0;
            for (int dj=-1;dj<=1;++dj) for (int di=-1;di<=1;++di) {
                const int i=int(std::floor(x))+di, j=int(std::floor(y))+dj, wi=((i%n)+n)%n, wj=((j%n)+n)%n;
                const float d=std::hypot(x-float(i)-.2f-.6f*hash(wi,wj,151),y-float(j)-.2f-.6f*hash(wi,wj,152));
                if (d<best) { best=d; id=hash(wi,wj,153); }
            }
            const float cup=smooth(.62f,.3f,best), mouth=smooth(.2f,.08f,best), a=fbm(6,6,154);
            t.height=.2f+.6f*cup-.35f*mouth+.2f*a;
            const float tone=.62f+.3f*cup-.34f*mouth+.16f*(id-.5f)+.3f*(a-.5f);
            t.colour={tone,tone*.97f,tone*.93f};
            break;
        }
    }
    return t;
}
// The height map's range over its width: how deep the surface looks.
inline float depth(Surface s) {
    switch (s) {
        case Surface::cobble: case Surface::masonry: return .045f;
        case Surface::rock: return .06f;
        case Surface::thatch: return .05f;
        case Surface::timber: return .03f;
        case Surface::planks: return .02f;
        case Surface::daub: return .025f;
        case Surface::cloth: return .006f;
        case Surface::earth: return .025f;
        case Surface::coral: return .05f;
    }
    return .03f;
}
inline float roughness(Surface s) { return s==Surface::rock || s==Surface::planks ? .82f : .95f; }

inline std::array<render::Image,2> maps(Surface s,int size=384) {
    const std::size_t n=std::size_t(size)*std::size_t(size);
    std::vector<float> h(n);
    std::array<render::Image,2> out;
    for (auto& i:out) { i.width=i.height=size; i.repeat=true; i.rgba.assign(n*4,255); }
    out[0].name="craft/colour-"+std::to_string(int(s)); out[1].name="craft/normal-"+std::to_string(int(s));
    const auto byte=[](float v) { return std::uint8_t(std::lround(std::clamp(v,0.f,1.f)*255.f)); };
    for (int y=0;y<size;++y) for (int x=0;x<size;++x) {
        const auto t=texel(s,(float(x)+.5f)/float(size),(float(y)+.5f)/float(size));
        const std::size_t i=std::size_t(y)*std::size_t(size)+std::size_t(x);
        h[i]=t.height;
        out[0].rgba[i*4]=byte(t.colour.x); out[0].rgba[i*4+1]=byte(t.colour.y); out[0].rgba[i*4+2]=byte(t.colour.z);
    }
    const auto H=[&](int x,int y) { return h[std::size_t((y+size)%size)*std::size_t(size)+std::size_t((x+size)%size)]; };
    const float k=depth(s)*float(size)*.5f;
    for (int y=0;y<size;++y) for (int x=0;x<size;++x) {
        const float3 v=render::normalize(float3{-(H(x+1,y)-H(x-1,y))*k,-(H(x,y+1)-H(x,y-1))*k,1});
        const std::size_t i=(std::size_t(y)*std::size_t(size)+std::size_t(x))*4;
        out[1].rgba[i]=byte(v.x*.5f+.5f); out[1].rgba[i+1]=byte(v.y*.5f+.5f); out[1].rgba[i+2]=byte(v.z*.5f+.5f);
    }
    return out;
}

// ---- shapes
// Triangles of one surface in one colour, with texture coordinates in metres / the surface's tile.
struct Part {
    Surface surface=Surface::rock;
    float3 tint{1,1,1};                 // linear colour over the texture
    bool twoSided=false, blend=false;
    render::MeshBuilder mesh;
    std::vector<float2> uv;
};

struct Shape {
    std::deque<Part> parts;   // part() hands out references that later parts must not move
    Part& part(Surface s,float3 tint={1,1,1},bool twoSided=false) {
        for (auto& p:parts) if (p.surface==s && p.twoSided==twoSided && !p.blend && p.tint.x==tint.x && p.tint.y==tint.y && p.tint.z==tint.z) return p;
        parts.push_back({});
        auto& p=parts.back();
        p.surface=s; p.tint=tint; p.twoSided=twoSided;
        return p;
    }
};

// The unit square through f; `out` tells which side is the front (a point the surface faces away from).
// shade: brightness of a vertex (hollows, soot), 0..1.
inline void patch(Part& p,int nu,int nv,const std::function<float3(float,float)>& f,float2 tiles,const float3& inside,
                  const std::function<float(float,float)>& shade={}) {
    const float eu=.25f/float(nu), ev=.25f/float(nv);
    const auto base=std::uint32_t(p.mesh.vertexCount());
    bool flip=false;
    {   // which way round: the middle of the patch faces away from `inside`
        const auto c=f(.5f,.5f);
        flip=render::dot(render::cross(f(.5f+eu,.5f)-c,f(.5f,.5f+ev)-c),c-inside)<0;
    }
    for (int j=0;j<=nv;++j) for (int i=0;i<=nu;++i) {
        const float u=float(i)/float(nu), v=float(j)/float(nv);
        const float3 du=f(u+eu,v)-f(u-eu,v), dv=f(u,std::min(v+ev,1.f))-f(u,std::max(v-ev,0.f));
        float3 n=render::cross(du,dv);
        const float l=render::length(n);
        n=l>1e-9f ? n*(flip ? -1.f/l : 1.f/l) : render::normalize(f(u,v)-inside);
        const auto k=std::uint32_t(std::lround(std::clamp(shade ? shade(u,v) : 1.f,0.f,1.f)*255.f));
        p.mesh.addVertex(f(u,v),n,render::rgba(int(k),int(k),int(k)));
        p.uv.push_back({u*tiles.x,v*tiles.y});
    }
    const auto row=std::uint32_t(nu+1);
    for (std::uint32_t j=0;j<std::uint32_t(nv);++j) for (std::uint32_t i=0;i<std::uint32_t(nu);++i) {
        const std::uint32_t a=base+j*row+i, b=a+1, c=a+row, d=c+1;
        if (flip) { p.mesh.addTriangle(a,c,b); p.mesh.addTriangle(b,c,d); }
        else { p.mesh.addTriangle(a,b,c); p.mesh.addTriangle(b,d,c); }
    }
}

// A pole from a to b, a little crooked; the grain runs along it.
inline void pole(Part& p,float3 a,float3 b,float r0,float r1,int salt=0,int sides=7,bool cap=true) {
    const float3 d=b-a; const float len=std::max(render::length(d),1e-3f);
    const float3 w=d*(1/len), s=render::normalize(render::cross(w,std::fabs(w.y)<.9f ? float3{0,1,0} : float3{1,0,0})), t=render::cross(w,s);
    const float bow=len*.018f*(hash(salt,1,201)-.5f)*2, bow2=len*.018f*(hash(salt,2,201)-.5f)*2;
    const auto at=[=](float u,float v) {
        const float an=u*2*kPi, r=(r0*(1-v)+r1*v)*(1+.13f*std::sin(an*3+v*5+float(salt)));
        const float c=std::sin(v*kPi);
        return a+w*(len*v)+s*(std::cos(an)*r+c*bow)+t*(std::sin(an)*r+c*bow2);
    };
    patch(p,sides,std::max(1,std::min(int(len/.6f),5)),at,{1.f,len/1.2f},a+w*(len*.5f)+(s*bow+t*bow2));
    if (cap) patch(p,sides,1,[=](float u,float v) { return at(u,1)*(1-v)+(b+w*(r1*.25f))*v; },{1,.1f},a);
}

// A rough block: a rounded box pushed in and out by noise. size: full extents, centre at c.
inline void block(Part& p,float3 c,float3 size,float roughM,int salt,float tileM=1.6f,int cells=5,float taper=1.f,float rounding=.16f) {
    const float3 h=size*.5f;
    const auto skin=[=](float3 q) {      // q on the unit cube's surface
        const float3 n=render::normalize(q);
        const float3 e=q*(1-rounding)+n*(rounding*1.25f);
        const float k=1+(taper-1)*(e.y*.5f+.5f);
        float3 o{c.x+e.x*h.x*k,c.y+e.y*h.y,c.z+e.z*h.z*k};
        const float a=noise(o.x*2.1f+o.y*1.3f+float(salt)*7.7f,o.z*2.1f-o.y*1.7f+31.f,salt)-.5f, b=noise(o.x*5.3f-o.y*4.1f,o.z*5.3f+o.y*4.7f+17.f,salt+5)-.5f;
        return o+n*(roughM*(a*1.5f+b*.7f));
    };
    for (int s=0;s<6;++s) {
        const int axis=s/2; const float sg=s%2 ? 1.f : -1.f;
        const auto on=[=](float u,float v) {
            const float x=u*2-1, y=v*2-1;
            return skin(axis==0 ? float3{sg,y,x} : axis==1 ? float3{x,sg,y} : float3{x,y,sg});
        };
        const float2 tiles=axis==0 ? float2{size.z/tileM,size.y/tileM} : axis==1 ? float2{size.x/tileM,size.z/tileM} : float2{size.x/tileM,size.y/tileM};
        patch(p,cells,cells,on,tiles,c,[=](float u,float v) { return axis==1 ? 1.f : .72f+.28f*smooth(0,.3f,axis==0 || axis==2 ? v : u); });
    }
}

// A plank or beam with sharp edges.
inline void beam(Part& p,float3 c,float3 size,float tileM=1.2f) {
    const float3 h=size*.5f;
    for (int s=0;s<6;++s) {
        const int axis=s/2; const float sg=s%2 ? 1.f : -1.f;
        patch(p,1,1,[=](float u,float v) {
            const float x=u*2-1, y=v*2-1;
            const float3 q=axis==0 ? float3{sg,y,x} : axis==1 ? float3{x,sg,y} : float3{x,y,sg};
            return float3{c.x+q.x*h.x,c.y+q.y*h.y,c.z+q.z*h.z};
        },axis==0 ? float2{size.z/tileM,size.y/tileM} : axis==1 ? float2{size.x/tileM,size.z/tileM} : float2{size.x/tileM,size.y/tileM},c);
    }
}

// Colours of what things are made of (linear, over the surface's own).
inline constexpr float3 kStraw{.74f,.66f,.50f}, kStone{.74f,.66f,.55f}, kWood{.62f,.52f,.42f}, kClay{.68f,.46f,.32f}, kIce{1.25f,1.38f,1.5f},
                        kBone{1.2f,1.12f,.95f}, kPlank{.5f,.4f,.3f}, kSoot{.05f,.045f,.04f};

// A cone roof of straw: three overlapping skirts with ragged ends, a dark underside and a tied tip.
inline void thatchRoof(Shape& s,float y,float radius,float height,int salt,float3 tint=kStraw) {
    auto& p=s.part(Surface::thatch,tint,true);
    constexpr int seg=36;
    for (int k=0;k<3;++k) {
        const float v0=float(k)/3.f, v1=k==2 ? 1.f : (float(k)+1.16f)/3.f;   // from the eaves up, under the next skirt
        patch(p,seg,5,[=](float u,float v) {
            const float a=u*2*kPi;
            const int cell=int(std::lround(u*float(seg)*4))%(seg*4);
            const float rag=v<.02f ? (hash(cell,k,salt)-.5f)*.13f : 0;
            const float up=v0+(v1-v0)*v+rag/3.f*.6f;
            const float lift=(1-v)*.075f;    // a skirt stands off the one below
            const float r=radius*(1-up)*(1+.10f*std::sin(up*kPi))+lift+.03f*radius*(noise(u*9,up*4,salt+3,9,0)-.5f)*2;
            return float3{std::cos(a)*r,y+height*up+lift*.35f-.05f*radius*(1-up)*(1-up)*noise(u*7,1,salt+4,7,0),std::sin(a)*r};
        },{std::round(radius*2.2f),std::hypot(radius,height)/1.5f/3.f*1.16f},{0,y+height*.3f,0},[](float,float v) { return .62f+.38f*smooth(0,.25f,v); });
    }
    patch(p,seg,2,[=](float u,float v) {   // the underside, dark
        const float a=u*2*kPi, r=radius*(1-v*.55f)*.97f;
        return float3{std::cos(a)*r,y+height*v*.5f-.03f,std::sin(a)*r};
    },{std::round(radius*2.2f),.6f},{0,y+height*2,0},[](float,float v) { return .34f-.24f*v; });
    auto& w=s.part(Surface::timber,kWood*.8f);
    for (int k=0;k<4;++k) {
        const float a=float(k)*1.57f+.4f;
        pole(w,{std::cos(a)*.1f,y+height*.93f,std::sin(a)*.1f},{-std::cos(a)*.14f,y+height+.28f+.1f*hash(k,3,salt),-std::sin(a)*.14f},.03f,.02f,k+salt,5);
    }
}

// A wall round the origin with a doorway toward +z; profile: radius over height share.
inline void ringWall(Part& p,float radius,float height,float doorHalfRad,int salt,float rough,const std::function<float(float)>& profile={},float tileM=2.2f) {
    const float a0=kPi*.5f+doorHalfRad, span=2*kPi-2*doorHalfRad;
    const float around=std::round(radius*span/tileM*2)*.5f;
    const auto wall=[=](float r0,float push) {
        return [=](float u,float v) {
            const float a=a0+u*span, k=profile ? profile(v) : 1.f;
            const float r=r0*k+push*(noise(u*14,v*4,salt)-.5f)*2;
            return float3{std::cos(a)*r,v*height-.25f*(1-v),std::sin(a)*r};
        };
    };
    patch(p,40,6,wall(radius,rough),{around,height/tileM},{0,height*.4f,0},[](float,float v) { return .55f+.45f*smooth(0,.35f,v)-.25f*smooth(.85f,1.f,v); });
    // The inner face, dark, and the two jambs.
    patch(p,28,2,wall(radius-.28f,0),{around,height/tileM},{0,height*.4f,radius*30},[](float,float) { return .12f; });
    for (float side:{0.f,1.f}) {
        const auto outer=wall(radius,0), inner=wall(radius-.28f,0);
        const float s=side;
        patch(p,1,3,[=](float u,float v) { return outer(s,v)*(1-u)+inner(s,v)*u; },{.2f,height/tileM},outer(s,.5f)+(outer(s,.5f)-outer(s<.5f ? 0.02f : .98f,.5f))*-3.f,
              [](float,float) { return .6f; });
    }
}

// Two posts and a lintel at the doorway of ringWall.
inline void doorFrame(Shape& s,float radius,float doorHalfRad,float height,int salt) {
    auto& w=s.part(Surface::timber,kWood);
    const float x=std::sin(doorHalfRad)*radius, z=std::cos(doorHalfRad)*radius+.03f;
    pole(w,{-x,-.2f,z},{-x,height,z},.075f,.065f,salt+1);
    pole(w,{x,-.2f,z},{x,height,z},.075f,.065f,salt+2);
    pole(w,{-x-.18f,height,z},{x+.18f,height,z},.075f,.07f,salt+3);
    auto& h=s.part(Surface::cloth,{.34f,.24f,.16f},true);   // a hide drawn half across
    patch(h,6,5,[=](float u,float v) { return float3{-x+u*x*1.15f,height*(1-v*.93f),z-.05f+.05f*std::sin(u*17)*(.3f+v)}; },{.5f,.8f},{0,height*.5f,-10});
    auto& floor=s.part(Surface::earth,kSoot);               // darkness inside
    patch(floor,2,2,[=](float u,float v) { return float3{(u*2-1)*radius*.62f,.05f+v*height,radius*.1f}; },{1,1},{0,0,-10},[](float,float) { return .25f; });
}

// ---- what a village builds (metres; +z is the front)
inline Shape stoneHut() {          // 5 x 3.4
    Shape s;
    ringWall(s.part(Surface::masonry,kStone),2.3f,1.9f,.24f,11,.05f);
    doorFrame(s,2.3f,.24f,1.7f,12);
    thatchRoof(s,1.72f,2.95f,1.9f,13);
    return s;
}
inline Shape daubHut(float3 clay=kClay) {   // walls of wattle and daub under straw
    Shape s;
    ringWall(s.part(Surface::daub,clay),2.25f,1.8f,.25f,21,.06f,[](float v) { return 1.04f-.06f*v; },2.6f);
    doorFrame(s,2.25f,.25f,1.65f,22);
    thatchRoof(s,1.62f,2.9f,1.8f,23);
    return s;
}
inline Shape domeHut(bool snow) {  // a clay dome, or one of cut snow
    Shape s;
    auto& p=s.part(snow ? Surface::masonry : Surface::daub,snow ? kIce : kClay);
    ringWall(p,2.5f,2.6f,.26f,31,snow ? .015f : .07f,[](float v) { return std::sqrt(std::max(1-v*v*.985f,0.f)); },snow ? 3.2f : 2.6f);
    patch(p,12,4,[](float u,float v) {        // the porch
        const float a=kPi*u, r=.82f+(v>.98f ? .06f : 0);
        return float3{std::cos(a)*r,std::sin(a)*1.45f-.05f,1.9f+v*1.1f};
    },{1.5f,.5f},{0,.2f,2.4f});
    patch(p,12,2,[](float u,float v) { const float a=kPi*u, r=.7f; return float3{std::cos(a)*r,std::sin(a)*1.3f-.05f,1.5f+v*1.5f}; },{1.5f,.5f},{0,10,2.4f},[](float,float) { return .2f; });
    patch(p,12,1,[](float u,float v) { const float a=kPi*u, r=.82f-.12f*v; return float3{std::cos(a)*r,std::sin(a)*(1.45f-.15f*v)-.05f,3.f}; },{1.5f,.1f},{0,.5f,0});
    patch(s.part(Surface::earth,kSoot),2,2,[](float u,float v) { return float3{(u*2-1)*.8f,v*1.45f,1.7f}; },{1,1},{0,0,-10},[](float,float) { return .25f; });
    return s;
}
inline Shape branchHut(float3 cover=kStraw) {   // leaning poles over a coat of straw and bark
    Shape s;
    auto& t=s.part(Surface::thatch,cover*.8f,true);
    constexpr float R=2.3f, H=3.1f;
    for (int k=0;k<4;++k) patch(t,36,3,[=](float u,float v) {
        const float door=.27f, a=kPi*.5f+door*(1-.25f*float(k))*(k<2 ? 1.f : 0.f)+u*(2*kPi-2*door*(1-.25f*float(k))*(k<2 ? 1.f : 0.f));
        const float up=(float(k)+v*1.2f)/4.f+(v<.02f ? (hash(int(u*144),k,41)-.5f)*.05f : 0);
        const float r=R*(1-up)*(1+.12f*std::sin(up*kPi))+(1-v)*.08f+.07f*(noise(u*12,up*5,42,12,0)-.5f);
        return float3{std::cos(a)*r,std::max(up,-.02f)*H,std::sin(a)*r};
    },{7,.55f},{0,H*.3f,0},[](float,float v) { return .55f+.45f*smooth(0,.3f,v); });
    auto& w=s.part(Surface::timber,kWood);
    for (int k=0;k<22;++k) {
        const float a=(float(k)+.35f*hash(k,1,43))/22.f*2*kPi;
        if (std::fabs(std::remainder(a-kPi*.5f,2*kPi))<.24f) continue;
        const float top=1.02f+.12f*hash(k,2,43), lean=(hash(k,3,43)-.5f)*.3f;
        pole(w,{std::cos(a)*(R+.12f),-.1f,std::sin(a)*(R+.12f)},{-std::cos(a+lean)*R*(top-1)*1.2f,H*top,-std::sin(a+lean)*R*(top-1)*1.2f},.055f,.03f,k,5);
    }
    patch(s.part(Surface::earth,kSoot),2,2,[](float u,float v) { return float3{(u*2-1)*(1-v)*1.3f,v*1.5f,1.25f}; },{1,1},{0,0,-10},[](float,float) { return .25f; });
    return s;
}
inline Shape windbreak() {         // 4 x 1.8, a woven screen on stakes
    Shape s;
    auto& w=s.part(Surface::timber,kWood);
    for (int k=0;k<9;++k) { const float x=-2.f+float(k)*.5f; pole(w,{x,-.2f,.25f*std::cos(x)},{x+.05f,1.7f+.3f*hash(k,1,51),.25f*std::cos(x)-.35f},.045f,.03f,k,6); }
    auto& t=s.part(Surface::thatch,kStraw*.85f,true);
    patch(t,16,5,[](float u,float v) { const float x=-2.1f+4.2f*u; return float3{x,v*1.65f+.1f*(noise(u*12,0,52)-.5f)*v*2,.25f*std::cos(x)-.33f*v+.06f}; },{4,1},{0,.8f,-10});
    return s;
}
inline Shape workshop() {          // 6 x 2.6: posts, a pitched roof of straw, a bench, wood and pots
    Shape s;
    auto& w=s.part(Surface::timber,kWood);
    constexpr float X=2.7f, Z=1.8f, H=2.3f;
    for (int k=0;k<6;++k) { const float x=(float(k%3)-1)*X, z=k<3 ? Z : -Z; pole(w,{x,-.25f,z},{x,H,z},.1f,.08f,60+k); }
    for (float z:{Z,-Z}) pole(w,{-X-.4f,H,z},{X+.4f,H,z},.08f,.08f,70+int(z));
    pole(w,{-X-.4f,H+1.1f,0},{X+.4f,H+1.1f,0},.08f,.08f,73);
    for (int k=0;k<7;++k) for (float z:{Z,-Z}) { const float x=-X-.2f+float(k)*(2*X+.4f)/6; pole(w,{x,H-.18f,z*1.25f},{x,H+1.14f,0},.045f,.04f,80+k,5); }
    auto& t=s.part(Surface::thatch,kStraw,true);
    for (float side:{1.f,-1.f}) for (int k=0;k<2;++k) patch(t,24,4,[=](float u,float v) {
        const float up=(float(k)+v*(k ? 1.f : 1.15f))/2.f-(v<.02f ? .05f*hash(int(u*96),k,64) : 0);
        const float x=(u*2-1)*(X+.55f);
        return float3{x,H+.06f+1.22f*up+(1-v)*.09f-.08f*(1-up)*noise(u*8,side,65),side*(Z*1.35f)*(1-up)+side*.02f};
    },{5,.7f},{0,H-1,0},[](float,float v) { return .62f+.38f*smooth(0,.25f,v); });
    auto& p=s.part(Surface::planks,kPlank);
    beam(p,{-.6f,.82f,.1f},{2.6f,.09f,.95f});
    for (int k=0;k<4;++k) pole(w,{-.6f+(k%2 ? 1.1f : -1.1f),0,.1f+(k/2 ? .32f : -.32f)},{-.6f+(k%2 ? 1.1f : -1.1f),.8f,.1f+(k/2 ? .32f : -.32f)},.055f,.05f,90+k,6);
    block(s.part(Surface::rock,kStone),{1.6f,.25f,.2f},{.9f,.6f,.7f},.07f,61);
    for (int k=0;k<9;++k) { const float x=1.9f+.17f*float(k%5)-(k>4 ? -.08f : 0); pole(w,{x,.09f+(k>4 ? .16f : 0),-1.5f},{x+.03f,.1f+(k>4 ? .16f : 0),-.45f},.08f,.075f,100+k,6); }
    auto& c=s.part(Surface::daub,kClay);
    for (int k=0;k<4;++k) {
        const float r=.13f+.05f*hash(k,1,66), h=.34f+.14f*hash(k,2,66), x=-1.6f+.5f*float(k), z=.1f+.2f*(hash(k,3,66)-.5f);
        patch(c,12,8,[=](float u,float v) { const float a=u*2*kPi, q=r*(.62f+.6f*std::sin(std::min(v*1.15f,1.f)*kPi*.86f)); return float3{x+std::cos(a)*q,.87f+v*h,z+std::sin(a)*q}; },{1,.5f},{x,.87f+h*.5f,z});
    }
    return s;
}
inline Shape kiln() {              // 2.5 x 2
    Shape s;
    auto& p=s.part(Surface::daub,kClay);
    ringWall(p,1.2f,1.7f,.3f,111,.06f,[](float v) { return std::sqrt(std::max(1-v*v*.93f,0.f)); },2.f);
    patch(p,12,3,[](float u,float v) { const float a=u*2*kPi, r=.36f-.07f*v; return float3{std::cos(a)*r,1.55f+v*.55f,std::sin(a)*r}; },{1,.4f},{0,1.8f,0},[](float,float v) { return .9f-.6f*v; });
    auto& r=s.part(Surface::rock,kStone);
    for (int k=0;k<12;++k) { const float a=kPi*.5f+.45f+float(k)/11.f*(2*kPi-.9f); block(r,{std::cos(a)*1.25f,.08f,std::sin(a)*1.25f},{.45f,.35f,.4f},.05f,120+k,1.6f,3); }
    patch(s.part(Surface::earth,kSoot),2,2,[](float u,float v) { return float3{(u*2-1)*.7f,v*1.1f,.2f}; },{1,1},{0,0,-10},[](float,float) { return .3f; });
    return s;
}
inline Shape forge() {             // 5 x 3: stone walls open to the front, a chimney, a plank roof
    Shape s;
    auto& m=s.part(Surface::masonry,kStone);
    const auto wall=[&](float3 a,float3 b,float h,int salt) {
        const float3 d=b-a; const float len=render::length(d);
        const float3 n=render::normalize(float3{-d.z,0,d.x});
        for (float side:{1.f,-1.f}) patch(m,10,4,[=](float u,float v) { return a+d*u+float3{0,v*(h+.2f)-.2f,0}+n*(side*(.2f+.04f*(noise(u*len*2,v*4,salt)-.5f))); },{std::round(len/2.2f*2)*.5f,h/2.2f},a+d*.5f+float3{0,h*.5f,0},
            [](float,float v) { return .6f+.4f*smooth(0,.3f,v); });
        patch(m,10,1,[=](float u,float v) { return a+d*u+float3{0,h,0}+n*((v-.5f)*.42f); },{len/2.2f,.2f},a+d*.5f);
        for (float e:{0.f,1.f}) patch(m,1,3,[=](float u,float v) { return a+d*e+float3{0,v*(h+.2f)-.2f,0}+n*((u-.5f)*.42f); },{.2f,h/2.2f},a+d*.5f);
    };
    wall({-2.3f,0,-1.8f},{2.3f,0,-1.8f},2.1f,131); wall({-2.3f,0,-1.6f},{-2.3f,0,1.6f},2.1f,132); wall({2.3f,0,-1.6f},{2.3f,0,1.6f},2.1f,133);
    block(m,{1.2f,1.7f,-1.1f},{1.05f,3.9f,1.05f},.05f,134,2.2f,6,.72f,.06f);
    block(s.part(Surface::rock,kStone),{-.3f,.3f,.2f},{1.4f,.75f,1.1f},.06f,135);
    auto& w=s.part(Surface::timber,kWood);
    for (float x:{-2.3f,0.f,2.3f}) pole(w,{x,-.2f,1.75f},{x,2.4f,1.75f},.1f,.09f,136+int(x));
    auto& p=s.part(Surface::planks,kPlank,true);
    for (float side:{1.f,-1.f}) patch(p,1,1,[=](float u,float v) { return float3{(u*2-1)*2.75f,3.f-v*.95f,side*v*2.25f}; },{2.4f,1.f},{0,1,0});
    pole(w,{-2.8f,3.02f,0},{2.8f,3.02f,0},.09f,.09f,139);
    return s;
}
inline Shape stall(float3 cloth) { // 2.4 x 2.3: a counter, an awning that sags, baskets of goods
    Shape s;
    auto& w=s.part(Surface::timber,kWood);
    auto& p=s.part(Surface::planks,kPlank);
    beam(p,{0,.82f,0},{2.1f,.07f,1.f}); beam(p,{0,.45f,.46f},{2.0f,.62f,.05f});
    for (float x:{-1.f,1.f}) { pole(w,{x,-.2f,.55f},{x,1.84f,.55f},.05f,.045f,150); pole(w,{x,-.2f,-.55f},{x,2.2f,-.55f},.05f,.045f,151); pole(w,{x,1.82f,.55f},{x,2.18f,-.55f},.035f,.035f,152,5); }
    for (int k=0;k<6;++k) {        // stripes: every other one undyed
        auto& c=s.part(Surface::cloth,k%2 ? float3{.82f,.76f,.64f} : cloth,true);
        patch(c,2,8,[=](float u,float v) {
            const float x=-1.2f+(float(k)+u)*.4f, hang=v>.86f ? (v-.86f)*1.7f : 0, z=.62f*1.25f-(1-std::min(v,.86f)/.86f)*1.6f;
            return float3{x,2.36f-.42f*std::min(v,.86f)/.86f-hang-.1f*std::sin(std::min(v/.86f,1.f)*kPi)*(1-.5f*x*x/1.44f),z+.02f*std::sin(x*9)*(hang>0 ? 1.f : 0.f)};
        },{.5f,2},{0,1,0});
    }
    const float3 goods[4]={{.75f,.42f,.12f},{.5f,.12f,.08f},{.35f,.42f,.14f},{.72f,.62f,.4f}};
    for (int k=0;k<4;++k) {
        const float x=-.78f+.52f*float(k), z=.05f+.14f*(hash(k,1,153)-.5f);
        patch(s.part(Surface::thatch,kStraw*.8f),12,3,[=](float u,float v) { const float a=u*2*kPi, r=.17f+.05f*v; return float3{x+std::cos(a)*r,.855f+v*.15f,z+std::sin(a)*r}; },{3,.4f},{x,.9f,z});
        auto& g=s.part(Surface::daub,goods[k]);
        for (int q=0;q<9;++q) { const float a=float(q)*2.4f, r=.055f*std::sqrt(float(q)); block(g,{x+std::cos(a)*r,1.02f+.05f*(1-float(q)/9.f),z+std::sin(a)*r},{.1f,.1f,.1f},.005f,154+q,.5f,2,1,.9f); }
    }
    return s;
}
inline Shape watchtower() {        // 3 x 7
    Shape s;
    auto& w=s.part(Surface::timber,kWood);
    constexpr float H=5.8f;
    const auto leg=[](int k,float y) { const float r=1.65f-.32f*y/H; return float3{k%2 ? r : -r,y,k/2 ? r : -r}; };
    for (int k=0;k<4;++k) pole(w,leg(k,-.3f),leg(k,H+1.5f),.15f,.1f,160+k,8);
    const int around[5]={0,1,3,2,0};
    for (int e=0;e<4;++e) for (int f=0;f<3;++f) {
        const float y0=.4f+float(f)*1.75f, y1=y0+1.65f;
        pole(w,leg(around[e],y0),leg(around[e+1],y1),.06f,.05f,170+e*4+f,6); pole(w,leg(around[e],y1),leg(around[e+1],y1),.07f,.06f,190+e*4+f,6);
    }
    beam(s.part(Surface::planks,kPlank),{0,H,0},{3.5f,.12f,3.5f});
    for (int e=0;e<4;++e) for (float y:{H+.55f,H+1.f}) pole(w,leg(around[e],y),leg(around[e+1],y),.05f,.05f,210+e,6);
    for (float x:{-.28f,.28f}) pole(w,{x,-.1f,2.2f},{x,H+.3f,1.55f},.05f,.045f,220,6);
    for (int k=0;k<14;++k) { const float y=.3f+float(k)*.4f, z=2.2f-.65f*(y+.1f)/(H+.4f); pole(w,{-.33f,y,z},{.33f,y,z},.03f,.03f,221+k,5); }
    thatchRoof(s,H+1.42f,2.35f,1.5f,161);
    return s;
}
inline Shape granary() {           // 2.5 x 3: a woven bin on stone feet
    Shape s;
    auto& r=s.part(Surface::rock,kStone);
    for (int k=0;k<6;++k) { const float a=float(k)*kPi/3; block(r,{std::cos(a)*.85f,.15f,std::sin(a)*.85f},{.36f,.7f,.36f},.03f,230+k,1.6f,3); }
    beam(s.part(Surface::planks,kPlank),{0,.53f,0},{2.05f,.08f,2.05f});
    patch(s.part(Surface::daub,kClay*1.1f),32,8,[](float u,float v) { const float a=u*2*kPi, q=1.02f+.14f*std::sin(v*kPi*.9f)+.02f*(noise(u*12,v*6,231,12,0)-.5f); return float3{std::cos(a)*q,.56f+v*1.6f,std::sin(a)*q}; },{3,.7f},{0,1.3f,0},
        [](float,float v) { return .7f+.3f*smooth(0,.3f,v)-.3f*smooth(.85f,1.f,v); });
    thatchRoof(s,2.02f,1.5f,1.05f,232);
    return s;
}
inline Shape hearth(bool lit) {    // 1.6: a ring of stones, ash, crossed logs
    Shape s;
    auto& r=s.part(Surface::rock,kStone*.8f);
    for (int k=0;k<13;++k) { const float a=float(k)/13.f*2*kPi; block(r,{std::cos(a)*.7f,.07f,std::sin(a)*.7f},{.32f+.1f*hash(k,1,240),.26f+.12f*hash(k,2,240),.28f},.05f,241+k,1.2f,3); }
    patch(s.part(Surface::earth,{.12f,.115f,.11f}),16,3,[](float u,float v) { const float a=u*2*kPi, q=.68f*(1-v); return float3{std::cos(a)*q,.05f+.07f*v,std::sin(a)*q}; },{1,1},{0,-5,0});
    auto& w=s.part(Surface::timber,lit ? float3{.12f,.09f,.07f} : kWood*.6f);
    for (int k=0;k<6;++k) { const float a=float(k)*1.05f; pole(w,{std::cos(a)*.55f,.1f,std::sin(a)*.55f},{-std::cos(a)*.08f,.42f+.05f*hash(k,1,250),-std::sin(a)*.08f},.065f,.05f,251+k,6); }
    return s;
}
inline Shape totem(float3 paint) { // .5 x 4: a trunk cut into stacked faces, with painted bands
    Shape s;
    constexpr float H=4.f;
    const auto body=[](float u,float v) {
        const float a=u*2*kPi, y=v*H, f=y-std::floor(y);         // a face a metre
        const float front=std::max(std::sin(a),0.f), side=std::cos(a);
        float r=.25f*(1-.06f*std::cos(f*2*kPi));
        r-=.05f*smooth(.06f,0.f,std::min(f,1-f));                                       // the cuts between
        r+=.10f*std::pow(front,14.f)*smooth(.3f,.42f,f)*smooth(.62f,.5f,f);              // a nose
        r+=.035f*front*smooth(.6f,.68f,f)*smooth(.82f,.74f,f);                           // the brow
        for (float e:{-.42f,.42f}) r-=.035f*front*smooth(.16f,.08f,std::hypot(side-e,(f-.56f)*2.2f));   // eyes
        r-=.04f*front*smooth(.5f,.36f,std::fabs(side))*smooth(.05f,.02f,std::fabs(f-.22f));              // a mouth
        return float3{std::cos(a)*r,y-.2f*(1-v),std::sin(a)*r};
    };
    patch(s.part(Surface::timber,kWood*.9f),36,72,body,{2,3.4f},{0,H*.5f,0});
    for (int k=0;k<4;++k) patch(s.part(Surface::timber,k%2 ? float3{.72f,.68f,.6f} : paint),30,3,[=](float u,float v) {
        const float vv=(float(k)+.88f+v*.09f)/H; const float3 q=body(u,vv); return float3{q.x*1.035f,q.y,q.z*1.035f};
    },{2,.2f},{0,(float(k)+.9f),0});
    for (float side:{-1.f,1.f}) patch(s.part(Surface::planks,paint),6,3,[=](float u,float v) {   // wings
        return float3{side*(.15f+u*.95f),H*.86f+v*(.42f-.2f*u)+.16f*u,.04f*std::sin(u*3)};
    },{.6f,.6f},{0,H*.8f,-5});
    for (float side:{-1.f,1.f}) patch(s.part(Surface::planks,paint),6,3,[=](float u,float v) { return float3{side*(.15f+u*.95f),H*.86f+v*(.42f-.2f*u)+.16f*u,-.05f}; },{.6f,.6f},{0,H*.8f,5});
    patch(s.part(Surface::timber,paint),16,8,[](float u,float v) { const float a=u*2*kPi, b=(v-.5f)*kPi; return float3{std::cos(a)*std::cos(b)*.24f,H+.12f+.2f*std::sin(b),std::sin(a)*std::cos(b)*.24f}; },{1,1},{0,H+.12f,0});
    return s;
}
inline Shape stakes(bool wall) {   // 2 m of fence: a palisade of sharpened trunks, or two rails on posts
    Shape s;
    auto& w=s.part(Surface::timber,kWood);
    if (wall) for (int k=0;k<9;++k) {
        const float x=-1.f+(float(k)+.5f)*2/9.f, h=.93f+.12f*hash(k,1,260), r=.105f+.02f*hash(k,2,260);
        pole(w,{x,-.3f,.03f*(hash(k,3,260)-.5f)},{x+.03f*(hash(k,4,260)-.5f),h-.12f,.0f},r,r*.95f,261+k,7,false);
        pole(w,{x,h-.13f,0},{x,h+.05f,0},r*.93f,.012f,270+k,7,false);
    } else {
        for (float x:{-1.f,0.f}) pole(w,{x,-.3f,0},{x,1.05f,0},.07f,.06f,280+int(x),7);
        for (float y:{.4f,.8f}) pole(w,{-1.05f,y,.07f},{1.05f,y+.03f,.07f},.045f,.04f,283+int(y*10),6);
    }
    return s;
}
inline Shape wallBlock() {            // 2.2 m of a ring wall, 1 m high (scaled), .9 thick
    Shape s;
    block(s.part(Surface::masonry,kStone),{0,.4f,0},{.95f,1.3f,2.35f},.05f,290,2.2f,7,.86f,.05f);
    auto& r=s.part(Surface::rock,kStone);
    for (int k=0;k<4;++k) block(r,{.1f*(hash(k,1,291)-.5f),1.03f,-.85f+.57f*float(k)},{.75f,.17f+.06f*hash(k,2,291),.52f},.035f,292+k,1.6f,3);
    return s;
}
inline Shape menhir(int salt) {    // 1.1 x 1 (scaled) x .6
    Shape s;
    block(s.part(Surface::rock,kStone),{0,.44f,0},{.62f,1.2f,1.15f},.07f,salt,1.9f,9,.8f,.14f);
    return s;
}
inline Shape lintel() {            // 1 (scaled) x .4 x .7, resting at its lower face
    Shape s;
    block(s.part(Surface::rock,kStone),{0,.2f,0},{1.f,.45f,.75f},.05f,311,1.9f,8,.94f,.12f);
    return s;
}
inline Shape cart() {              // 1.2 x 1.9: a bed of planks on two spoked wheels, shafts to -z..+z
    Shape s;
    auto& p=s.part(Surface::planks,kPlank);
    auto& w=s.part(Surface::timber,kWood);
    beam(p,{0,.62f,0},{1.05f,.06f,1.6f});
    for (float x:{-.52f,.52f}) beam(p,{x,.82f,0},{.04f,.36f,1.6f});
    for (float z:{-.79f,.79f}) beam(p,{0,.82f,z},{1.05f,.36f,.04f});
    for (float x:{-.42f,.42f}) pole(w,{x,.6f,.7f},{x*.8f,.85f,2.1f},.035f,.03f,320,6);
    pole(w,{-.75f,.48f,0},{.75f,.48f,0},.05f,.05f,321,6);
    for (float x:{-.66f,.66f}) {
        patch(w,24,6,[=](float u,float v) { const float a=u*2*kPi, b=v*2*kPi, r=.45f+.045f*std::cos(b); return float3{x+.04f*std::sin(b),.48f+std::sin(a)*r,std::cos(a)*r}; },{6,.3f},{x,.48f,.45f});
        for (int k=0;k<8;++k) { const float a=float(k)*kPi/4; pole(w,{x,.48f,0},{x,.48f+std::sin(a)*.44f,std::cos(a)*.44f},.028f,.022f,322+k,5,false); }
    }
    return s;
}
inline Shape bundle() {            // a load tied up in hide, 1 m
    Shape s;
    block(s.part(Surface::cloth,{1,1,1}),{0,.5f,0},{1,1,1},.08f,331,.6f,8,.85f,.6f);
    return s;
}

// ---- the sea bed: a branching colony and a boulder of brain coral, 1 m tall
inline Shape branchingCoral() {
    Shape s;
    auto& p=s.part(Surface::coral);
    const std::function<void(float3,float3,float,float,int,int)> grow=[&](float3 at,float3 dir,float len,float r,int depth,int salt) {
        const float3 to=at+dir*len, side=render::normalize(render::cross(dir,std::fabs(dir.y)<.9f ? float3{0,1,0} : float3{1,0,0})), up=render::cross(dir,side);
        const float bow=len*.16f*(hash(salt,8,340)-.5f), end=r*(depth ? .8f : .62f), pale=1-.13f*float(depth);
        // A knobbly branch with a round tip.
        const auto skin=[=](float u,float v) {
            const float a=u*2*kPi, along=std::min(v/.86f,1.f), tip=v>.86f ? (v-.86f)/.14f*kPi*.5f : 0;
            const float q=(r+(end-r)*along)*std::cos(tip)*(1+.22f*(noise(u*5,v*len*26,salt,5,0)-.5f)), h=len*along+std::sin(tip)*end;
            return at+dir*h+side*(std::cos(a)*q+bow*std::sin(along*kPi))+up*(std::sin(a)*q);
        };
        patch(p,7,6,skin,{std::max(std::round(r*2*kPi/.22f),1.f),len/.24f},at+dir*(len*.5f),[=](float,float v) { return pale*(depth ? .82f+.1f*v : .85f+.15f*v); });
        if (depth==0) return;
        const int forks=depth==4 ? 5 : 2+int(hash(salt,7,340)*1.7f);
        for (int k=0;k<forks;++k) {
            const float a=(float(k)+.7f*hash(salt,k,341))/float(forks)*2*kPi, open=(depth==4 ? .95f : .5f)+.3f*hash(salt,k,342);
            const float3 d=render::normalize(dir*std::cos(open)+(side*std::cos(a)+up*std::sin(a))*std::sin(open)+float3{0,.3f,0});
            grow(at+dir*(len*(depth==4 ? .6f : .95f)),d,len*(depth==4 ? 2.6f : .8f)*(.75f+.5f*hash(salt,k,343)),r*(depth==4 ? .66f : .78f),depth-1,salt*5+k+1);
        }
    };
    grow({0,-.05f,0},{0,1,0},.13f,.062f,4,1);
    return s;
}
inline Shape massiveCoral() {
    Shape s;
    const auto skin=[](float u,float v) {
        const float a=u*2*kPi, b=(v*.62f-.12f)*kPi;
        const float3 n{std::cos(a)*std::cos(b),std::sin(b),std::sin(a)*std::cos(b)};
        const float warp=noise(n.x*2.2f+9,n.z*2.2f+n.y*2+9,350)*7;
        const float ridge=std::fabs(std::sin(n.x*13+warp*1.4f)*.6f+std::sin(n.z*12+n.y*9+warp)*.6f);
        const float r=.62f*(1+.22f*(noise(n.x*1.7f+5,n.z*1.7f+n.y*1.3f+5,351)-.5f))+.028f*std::min(ridge,.8f);
        return float3{n.x*r,n.y*r*1.35f,n.z*r};
    };
    patch(s.part(Surface::coral),72,36,skin,{6,3},{0,.2f,0},[](float,float v) { return .5f+.5f*smooth(.1f,.5f,v); });
    return s;
}

// ---- what Blender made: kit.glb (mesh "<thing>.<variant>.<level>") and <surface>_colour/_normal/_orm.jpg
class Library {
public:
    static const Library& get() { static const Library one; return one; }
    static constexpr int levels=3;
    bool ready() const { return glb_!=nullptr; }

    // Colour, normal, occlusion + roughness of a surface ("rock") or an animal's cover ("cover-fur"), read anew.
    std::array<render::Image,3> maps(const std::string& name) const {
        std::array<render::Image,3> out;
        static constexpr const char* kind[3]={"_colour.jpg","_normal.jpg","_orm.jpg"};
        for (std::size_t k=0;k<3;++k) {
            std::string bytes;
            if (!read(name+kind[k],bytes) || !render::decodeImage(bytes,out[k])) {
                std::fprintf(stderr,"craft: no %s%s in %s\n",name.c_str(),kind[k],dir_.string().c_str());
                out[k].width=out[k].height=1; out[k].rgba=k==1 ? std::vector<std::uint8_t>{128,128,255,255} : std::vector<std::uint8_t>{200,200,0,255};
            }
            out[k].name="craft/"+name+kind[k]; out[k].repeat=true;
        }
        return out;
    }
    std::array<render::Image,3> maps(Surface s) const { return maps(std::string(surfaceName[int(s)])); }
    int variants(const std::string& thing) const {
        int n=0;
        while (meshes_.count(name(thing,n,0))) ++n;
        return n;
    }
    // paint: colour of the painted or dyed parts. Empty when there is no such thing.
    Shape shape(const std::string& thing,int variant,int level,float3 paint) const {
        Shape out;
        const auto it=meshes_.find(name(thing,variant,level));
        if (it==meshes_.end()) return out;
        for (const auto& p:glb_->meshes[std::size_t(it->second)].primitives) {
            const auto& m=glb_->materials[std::size_t(p.material)];
            out.parts.push_back({});
            auto& part=out.parts.back();
            const auto star=m.name.find('*');
            for (int s=0;s<surfaces;++s) if (m.name.compare(0,star,surfaceName[s])==0) part.surface=Surface(s);
            const float gain=star==std::string::npos ? 1.f : std::strtof(m.name.c_str()+star+1,nullptr);
            part.tint=float3{m.baseColor.x,m.baseColor.y,m.baseColor.z}*gain;
            if (m.name.find("+paint")!=std::string::npos) part.tint={part.tint.x*paint.x,part.tint.y*paint.y,part.tint.z*paint.z};
            part.twoSided=m.doubleSided;
            for (std::uint32_t v=p.firstVertex;v<p.firstVertex+p.vertexCount;++v) {
                const auto& q=glb_->vertices[v];
                const int k=int(std::lround(std::pow(float(q.color&255)/255.f,1/2.2f)*255.f));   // builders take display colours
                part.mesh.addVertex(q.pos,q.nrm,render::rgba(k,k,k));
                part.uv.push_back(q.uv);
            }
            for (std::uint32_t i=p.firstIndex;i+2<p.firstIndex+p.indexCount;i+=3)
                part.mesh.addTriangle(glb_->indices[i]-p.firstVertex,glb_->indices[i+1]-p.firstVertex,glb_->indices[i+2]-p.firstVertex);
        }
        return out;
    }

private:
    static std::string name(const std::string& thing,int variant,int level) { return thing+"."+std::to_string(variant)+"."+std::to_string(level); }
    bool read(const std::string& file,std::string& bytes) const {
        std::ifstream f(dir_/file,std::ios::binary);
        bytes.assign(std::istreambuf_iterator<char>(f),{});
        return !bytes.empty();
    }
    Library() {
#ifdef GENESIS_KIT_PATH
        dir_=GENESIS_KIT_PATH;
#endif
        if (const char* e=std::getenv("GENESIS_KIT_DIR")) dir_=e;
        std::string glb;
        if (dir_.empty() || !read("kit.glb",glb)) { std::fprintf(stderr,"craft: no kit.glb, drawing the simple shapes\n"); return; }
        try { glb_=render::loadModel("kit.glb",[this](const std::string& file,std::string& bytes) { return read(file,bytes); }); }
        catch (const std::exception& e) { std::fprintf(stderr,"craft: kit.glb: %s\n",e.what()); return; }
        for (std::size_t i=0;i<glb_->meshes.size();++i) meshes_[glb_->meshes[i].name]=int(i);
    }
    std::filesystem::path dir_;
    std::unique_ptr<render::Model> glb_;
    std::map<std::string,int> meshes_;
};

// The material of a part whose maps begin at image `at` (two of them, or three with occlusion).
inline render::Material material(const Part& p,int at,bool occlusion) {
    render::Material m;
    m.baseColor={p.tint.x,p.tint.y,p.tint.z,1};
    m.roughness=roughness(p.surface);
    m.doubleSided=p.twoSided;
    if (p.blend) { m.alpha=render::AlphaMode::Blend; m.castShadow=false; }
    m.baseTex=at; m.normalTex=at+1;
    if (occlusion) { m.occlusionTex=m.mrTex=at+2; m.roughness=1; m.metallic=1; }   // the map's blue is 0: no metal
    return m;
}

// A shape as a model that owns its maps (shapes of one village share theirs: Workshop).
inline std::unique_ptr<render::Model> finish(const std::string& name,const Shape& s,const std::vector<render::ModelPart>& parts,std::vector<render::Image> images) {
    auto out=render::modelFromParts("craft-"+name,parts);
    if (!out) return out;
    out->images=std::move(images);
    std::size_t at=0;
    for (const auto& p:s.parts) for (const auto& t:p.uv) out->vertices[at++].uv=t;
    for (const auto& mesh:out->meshes) for (const auto& p:mesh.primitives) render::generateTangents(out->vertices,out->indices,p.firstIndex,p.indexCount);
    return out;
}
inline std::unique_ptr<render::Model> standalone(gfx::Device& dev,const std::string& name,const Shape& s) {
    const auto& lib=Library::get();
    std::vector<render::ModelPart> parts;
    std::vector<render::Image> images;
    for (const auto& p:s.parts) {
        parts.push_back({"p"+std::to_string(parts.size()),&p.mesh,material(p,int(images.size()),lib.ready()),{}});
        if (lib.ready()) for (auto& i:lib.maps(p.surface)) images.push_back(std::move(i));
        else for (auto& i:maps(p.surface,256)) images.push_back(std::move(i));
    }
    auto out=finish(name,s,parts,std::move(images));
    if (out) render::uploadModel(dev,*out);
    return out;
}

// ---- the models: each surface's maps are uploaded once and borrowed by every shape
struct Look { int variant=0, paintId=0; float3 paint{1,1,1}; float4 tint{1,1,1,1}; };

class Workshop {
public:
    enum class Thing : std::uint8_t { stoneHut, daubHut, clayDome, snowDome, branchHut, windbreak, workshop, kiln, forge, stall, watchtower,
                                      granary, hearth, coldHearth, totem, palisade, fence, wall, menhir, lintel, cart, bundle, boulder, cobbles, count };

    void build(gfx::Device& dev) { release(dev); dev_=&dev; }
    void release(gfx::Device& dev) {
        for (auto& [key,m]:models_) if (m) render::releaseModel(dev,*m);
        models_.clear();
        for (auto& p:palette_) if (p) { render::releaseModel(dev,*p); p.reset(); }
        dev_=nullptr;
    }
    bool ready() const { return dev_!=nullptr; }

    std::unique_ptr<render::Model> model(const std::string& name,const Shape& s) {
        std::vector<render::ModelPart> parts;
        std::vector<render::Image> images;
        for (const auto& p:s.parts) {
            parts.push_back({"p"+std::to_string(parts.size()),&p.mesh,material(p,int(images.size()),each()==3),{}});
            for (int k=0;k<each();++k) {
                render::Image i;
                const auto& from=palette(p.surface).images[std::size_t(k)];
                i.name=from.name; i.width=from.width; i.height=from.height; i.repeat=true;
                i.tex=from.tex; i.borrowedTexture=true;
                images.push_back(std::move(i));
            }
        }
        auto out=finish(name,s,parts,std::move(images));
        if (out) render::uploadModel(*dev_,*out);
        return out;
    }

    // Ground works: the colour over a surface's maps, which are paler when made here than in Blender.
    static float3 ground(Surface s) {
        const bool kit=Library::get().ready();
        switch (s) {
            case Surface::earth: return kit ? float3{.56f,.54f,.52f} : float3{.44f,.35f,.25f};
            case Surface::cobble: return kit ? float3{.50f,.47f,.42f} : float3{.62f,.58f,.5f};
            default: return {1,1,1};
        }
    }

    // How many shapes a thing comes in.
    static int variants(Thing t) { return std::max(Library::get().variants(thingName(t)),1); }
    // Level of detail by the size on a 1080-line screen, for things `size` metres large.
    static int level(float size,float away) { const float px=size/std::max(away,.1f)*1100.f; return px>230 ? 0 : px>70 ? 1 : 2; }

    // paint: the colour of the painted or dyed parts, for things that have them; paintId 0..7 names it.
    const render::Model* get(Thing t,int variant=0,int paintId=0,float3 paint={1,1,1},int lod=0) {
        const auto& lib=Library::get();
        variant%=variants(t);
        if (!lib.ready()) lod=0;
        auto& m=models_[((int(t)*16+variant)*8+paintId)*Library::levels+lod];
        if (!m) {
            Shape s=lib.shape(thingName(t),variant,lod,paint);
            m=model(std::string(thingName(t))+"-"+std::to_string(variant)+"-"+std::to_string(paintId)+"-"+std::to_string(lod),s.parts.empty() ? shape(t,variant,paint) : s);
        }
        return m.get();
    }
    void draw(render::Renderer3D& r,Thing t,const mat4& at,const Look& look=Look()) {
        if (!ready()) return;
        const float away=render::length(float3{at.at(0,3),at.at(1,3),at.at(2,3)}-eye);
        const float grown=std::max({std::hypot(at.at(0,0),at.at(1,0),at.at(2,0)),std::hypot(at.at(0,1),at.at(1,1),at.at(2,1)),std::hypot(at.at(0,2),at.at(1,2),at.at(2,2))});
        render::ModelDraw d;
        d.model=get(t,look.variant,look.paintId,look.paint,level(extent(t)*grown,away)); d.world=at; d.tint=look.tint;
        if (d.model) r.drawModel(d);
    }
    float3 eye{};      // set once a frame: details fade with distance from here

private:
    // A surface's maps, uploaded when the first shape needs them.
    const render::Model& palette(Surface s) {
        auto& out=palette_[std::size_t(s)];
        if (out) return *out;
        render::MeshBuilder dot;
        dot.addTriangle(dot.addVertex({0,0,0},{0,1,0},0xffffffffu),dot.addVertex({.01f,0,0},{0,1,0},0xffffffffu),dot.addVertex({0,0,.01f},{0,1,0},0xffffffffu));
        Part p; p.surface=s;      // the maps are named by a material so that the upload keeps them
        out=render::modelFromParts(std::string("craft-surface-")+surfaceName[int(s)],{{"dot",&dot,material(p,0,each()==3),{}}});
        if (each()==3) for (auto& i:Library::get().maps(s)) out->images.push_back(std::move(i));
        else for (auto& i:maps(s)) out->images.push_back(std::move(i));
        render::uploadModel(*dev_,*out);
        return *out;
    }
    static int each() { return Library::get().ready() ? 3 : 2; }
    static const char* thingName(Thing t) {
        static constexpr const char* n[int(Thing::count)]={"stoneHut","daubHut","clayDome","snowDome","branchHut","windbreak","workshop","kiln","forge","stall","watchtower",
            "granary","hearth","coldHearth","totem","palisade","fence","wall","menhir","lintel","cart","bundle","boulder","cobbles"};
        return n[int(t)];
    }
    static float extent(Thing t) {   // metres across
        switch (t) {
            case Thing::watchtower: return 7;
            case Thing::stoneHut: case Thing::daubHut: case Thing::clayDome: case Thing::snowDome: case Thing::branchHut: case Thing::workshop: case Thing::forge: return 6;
            case Thing::windbreak: case Thing::totem: case Thing::granary: case Thing::stall: case Thing::kiln: case Thing::cart: return 3.5f;
            case Thing::palisade: case Thing::fence: case Thing::wall: case Thing::cobbles: case Thing::hearth: case Thing::coldHearth: return 2;
            default: return 1.2f;
        }
    }
    static Shape shape(Thing t,int variant,float3 paint) {
        switch (t) {
            case Thing::stoneHut: return stoneHut();
            case Thing::daubHut: return daubHut();
            case Thing::clayDome: return domeHut(false);
            case Thing::snowDome: return domeHut(true);
            case Thing::branchHut: return branchHut();
            case Thing::windbreak: return windbreak();
            case Thing::workshop: return workshop();
            case Thing::kiln: return kiln();
            case Thing::forge: return forge();
            case Thing::stall: return stall(paint);
            case Thing::watchtower: return watchtower();
            case Thing::granary: return granary();
            case Thing::hearth: return hearth(true);
            case Thing::coldHearth: return hearth(false);
            case Thing::totem: return totem(paint);
            case Thing::palisade: return stakes(true);
            case Thing::fence: return stakes(false);
            case Thing::wall: return wallBlock();
            case Thing::menhir: return menhir(300+variant*7);
            case Thing::lintel: return lintel();
            case Thing::cart: return cart();
            case Thing::boulder: return menhir(400+variant*7);
            case Thing::cobbles: case Thing::bundle: case Thing::count: break;
        }
        return bundle();
    }
    gfx::Device* dev_=nullptr;
    std::array<std::unique_ptr<render::Model>,surfaces> palette_;
    std::map<int,std::unique_ptr<render::Model>> models_;
};

// ---- the covers of animals: hair, feathers, scales, skin photographed in Blender in place of the small
// tiles of a baked body (MorphCoat.h). The maps are grey: the plan's colours and pattern multiply them.
class Covers {
public:
    // On any thread, before upload: the coat materials of a body take the Blender maps by name.
    static void dress(render::Model& m) {
        if (!Library::get().ready()) return;
        for (auto& mat:m.materials) {
            const auto star=mat.name.find('*');
            if (mat.name.compare(0,5,"coat-")!=0 || star==std::string::npos || mat.baseTex<0 || mat.normalTex<0 || mat.mrTex<0) continue;
            const std::string cover="cover-"+mat.name.substr(5,star-5);
            const auto* known=find(cover);
            if (!known) continue;
            int k=0;
            for (int image:{mat.baseTex,mat.normalTex,mat.mrTex}) {
                render::Image i;
                i.name="craft/"+cover+"/"+std::to_string(k++); i.width=i.height=768; i.repeat=true; i.borrowedTexture=true;
                m.images[std::size_t(image)]=std::move(i);
            }
            const float across=std::strtof(mat.name.c_str()+star+1,nullptr);     // hairs or scales in one UV unit
            const float turns=std::clamp(std::round(across/known->features),1.f,8.f);
            mat.uvScale={turns,turns};
            mat.roughness=std::clamp(mat.roughness/known->rough,.05f,1.f); mat.metallic=1;      // the map's blue is 0
            mat.occlusionTex=mat.mrTex;
        }
    }
    // On the render thread, just before upload: the shared textures behind those names.
    void lend(gfx::Device& dev,render::Model& m) {
        for (auto& i:m.images) {
            if (i.name.compare(0,12,"craft/cover-")!=0) continue;
            const auto slash=i.name.rfind('/');
            const std::string cover=i.name.substr(6,slash-6);
            auto& from=maps_[cover];
            if (!from) {
                render::MeshBuilder dot;
                dot.addTriangle(dot.addVertex({0,0,0},{0,1,0},0xffffffffu),dot.addVertex({.01f,0,0},{0,1,0},0xffffffffu),dot.addVertex({0,0,.01f},{0,1,0},0xffffffffu));
                from=render::modelFromParts("craft-"+cover,{{"dot",&dot,material(Part{},0,true),{}}});
                for (auto& map:Library::get().maps(cover)) from->images.push_back(std::move(map));
                render::uploadModel(dev,*from);
            }
            i.tex=from->images[std::size_t(i.name[slash+1]-'0')].tex;
        }
    }
    void release(gfx::Device& dev) {
        for (auto& [name,m]:maps_) if (m) render::releaseModel(dev,*m);
        maps_.clear();
    }
private:
    struct Known { const char* name; float features, rough; };   // hairs (of a lock), vanes, scales across the map; its mean roughness
    static const Known* find(const std::string& cover) {
        static constexpr Known k[]={{"cover-fur",60,.8f},{"cover-down",50,.95f},{"cover-feathers",7,.7f},{"cover-scales",10,.55f},{"cover-skin",9,.75f},
                                    {"cover-chitin",9,.35f},{"cover-plates",7,.8f},{"cover-shell",9,.4f}};
        for (const auto& one:k) if (cover==one.name) return &one;
        return nullptr;
    }
    std::map<std::string,std::unique_ptr<render::Model>> maps_;
};

// ---- the stones of the land: boulders and scatters of cobbles round the eye, more of them on steep,
// high and bare ground. A stone's place, size and turn come from its cell alone, so it never moves.
class Stones {
public:
    using Height=std::function<float(float,float)>;
    // clear: true where nothing may lie (water, a village). bare: 0 meadow .. 1 rock and sand.
    int draw(render::Renderer3D& r,Workshop& w,const Height& height,const std::function<bool(float,float)>& clear,float3 eye,float bare,float4 tint) {
        constexpr float cell=9, reach=170;
        const int cx=int(std::floor(eye.x/cell)), cz=int(std::floor(eye.z/cell)), n=int(reach/cell);
        if (cx!=cx_ || cz!=cz_ || bare!=bare_) {      // the list changes only when the eye enters another cell
            cx_=cx; cz_=cz; bare_=bare; list_.clear();
            for (int j=cz-n;j<=cz+n;++j) for (int i=cx-n;i<=cx+n;++i) {
                if ((i-cx)*(i-cx)+(j-cz)*(j-cz)>n*n) continue;
                const float x=(float(i)+hash(i,j,401))*cell, z=(float(j)+hash(i,j,402))*cell, e=1.2f;
                const float gx=(height(x+e,z)-height(x-e,z))/(2*e), gz=(height(x,z+e)-height(x,z-e))/(2*e), slope=std::hypot(gx,gz);
                // Stones lie in families: a slow noise decides where the rock is near the surface.
                const float family=smooth(.52f,.78f,noise(x*.021f,z*.021f,403)*.65f+noise(x*.07f,z*.07f,404)*.35f);
                const float chance=std::min(.03f+.55f*family+.45f*smooth(.25f,.8f,slope)+.45f*bare,.9f);
                if (hash(i,j,405)>chance || clear(x,z)) continue;
                const float big=hash(i,j,406), size=.22f+.5f*hash(i,j,407)+(big>.86f ? 1.5f*hash(i,j,408)*(.35f+family) : 0);
                const bool scatter=hash(i,j,409)<.3f;
                const float3 up=render::normalize(float3{-gx*(scatter ? 1.f : .6f),1,-gz*(scatter ? 1.f : .6f)});
                const float3 side=render::normalize(render::cross(up,float3{0,0,1})), fore=render::cross(side,up);
                mat4 lie=mat4::translate({x,height(x,z)-(scatter ? .02f : size*.08f),z});
                for (const auto& [col,v]:{std::pair<int,float3>{0,side},{1,up},{2,fore}}) { lie.at(0,col)=v.x; lie.at(1,col)=v.y; lie.at(2,col)=v.z; }
                const float k=scatter ? 1.1f+.8f*hash(i,j,410) : size;
                list_.push_back({lie*mat4::rotateY(hash(i,j,411)*2*kPi)*mat4::scale({k*(.85f+.3f*hash(i,j,412)),k*(.8f+.4f*hash(i,j,413)),k}),scatter,int(hash(i,j,414)*12.f),.86f+.22f*hash(i,j,415),k*(scatter ? 1.f : 1.2f)});
            }
        }
        int shown=0;
        for (const auto& s:list_) {
            const float away=render::length(float3{s.at.at(0,3),s.at.at(1,3),s.at.at(2,3)}-eye);
            if (s.size*900<away*(s.scatter ? 14.f : 5.f)) continue;      // a few pixels: gone in the grass
            w.draw(r,s.scatter ? Workshop::Thing::cobbles : Workshop::Thing::boulder,s.at,{.variant=s.variant,.tint={tint.x*s.shade,tint.y*s.shade,tint.z*s.shade,1}});
            ++shown;
        }
        return shown;
    }
private:
    struct Stone { mat4 at; bool scatter; int variant; float shade, size; };
    std::vector<Stone> list_;
    int cx_=1<<30, cz_=0;
    float bare_=-1;
};

// ---- ground works: a road, a tilled field, a trodden yard. They lie on the drawn ground, fade out at
// the edges and cast no shadow.
using Height=std::function<float(float,float)>;

inline void groundPart(Shape& s,Surface surface,float3 tint) {
    s.parts.push_back({});
    s.parts.back().surface=surface; s.parts.back().tint=tint; s.parts.back().blend=true;
}
// A grid nu x nv over `at` (plan position in metres), alpha and lift per vertex.
struct GroundPoint { float x=0, z=0, lift=0, alpha=1, shade=1; float2 uv{}; };
inline void groundGrid(Part& p,int nu,int nv,const Height& height,const std::function<GroundPoint(int,int)>& at) {
    const auto base=std::uint32_t(p.mesh.vertexCount());
    std::vector<float> alpha;
    for (int j=0;j<=nv;++j) for (int i=0;i<=nu;++i) {
        const auto g=at(i,j);
        const float e=.35f;
        const float3 n=render::normalize(float3{height(g.x-e,g.z)-height(g.x+e,g.z),2*e,height(g.x,g.z-e)-height(g.x,g.z+e)});
        const int k=int(std::lround(std::clamp(g.shade,0.f,1.f)*255));
        const int a=int(std::lround(std::clamp(g.alpha,0.f,1.f)*255));
        p.mesh.addVertex({g.x,height(g.x,g.z)+g.lift,g.z},n,render::rgba(k,k,k,a));
        p.uv.push_back(g.uv);
        alpha.push_back(g.alpha);
    }
    const int row=nu+1;
    for (int j=0;j<nv;++j) for (int i=0;i<nu;++i) {
        const int a=j*row+i, b=a+1, c=a+row, d=c+1;
        if (std::max({alpha[std::size_t(a)],alpha[std::size_t(b)],alpha[std::size_t(c)],alpha[std::size_t(d)]})<.01f) continue;
        const auto tri=[&](int x,int y,int z) {
            const auto& v=p.mesh.vertices();
            const auto X=v[base+std::uint32_t(x)].pos, Y=v[base+std::uint32_t(y)].pos, Z=v[base+std::uint32_t(z)].pos;
            if (render::cross(Y-X,Z-X).y>=0) p.mesh.addTriangle(base+std::uint32_t(x),base+std::uint32_t(y),base+std::uint32_t(z));
            else p.mesh.addTriangle(base+std::uint32_t(x),base+std::uint32_t(z),base+std::uint32_t(y));
        };
        tri(a,b,c); tri(b,d,c);
    }
}

// Rows of a crop: blades with ears, green at the root and gold at the tip.
inline void crop(Shape& s,const Height& height,float cx,float cz,float yaw,float w,float d,int salt) {
    s.parts.push_back({});
    auto& p=s.parts.back();
    p.surface=Surface::cloth; p.tint={1.25f,1.2f,.9f};
    const float c=std::cos(yaw), sn=std::sin(yaw);
    const int rows=int(d/.55f), each=int(w/.2f);
    for (int j=0;j<rows;++j) for (int i=0;i<each;++i) {
        const int id=j*977+i;
        const float lx=((float(i)+.5f+.7f*(hash(id,1,salt)-.5f))/float(each)-.5f)*w, lz=((float(j)+.5f+.3f*(hash(id,2,salt)-.5f))/float(rows)-.5f)*d;
        if (hash(id,3,salt)<.12f || noise(lx*.5f+50,lz*.5f+50,salt)<.2f) continue;
        const float x=cx+lx*c+lz*sn, z=cz-lx*sn+lz*c, y=height(x,z);
        const float tall=.62f+.3f*hash(id,4,salt)+.15f*(noise(x*.3f,z*.3f,salt)-.5f);
        for (int k=0;k<3;++k) {
            const float a=hash(id,5+k,salt)*2*kPi, ln=.10f+.12f*hash(id,9+k,salt), wd=.016f;
            const float3 side{std::sin(a)*wd,0,-std::cos(a)*wd}, out{std::cos(a)*ln,0,std::sin(a)*ln}, root{x,y,z};
            const float3 n=render::normalize(float3{std::cos(a)*.35f,1.f,std::sin(a)*.35f});
            const float3 q[4]={root,root+out*.35f+float3{0,tall*.62f,0},root+out*.75f+float3{0,tall*.92f,0},root+out*1.25f+float3{0,tall*1.02f,0}};
            const float wide[4]={.8f,.8f,1.9f,.25f};
            const std::uint32_t col[4]={render::rgba(70,96,40),render::rgba(140,146,66),render::rgba(222,190,104),render::rgba(238,206,120)};
            const auto b=std::uint32_t(p.mesh.vertexCount());
            for (int m=0;m<4;++m) for (float e:{-1.f,1.f}) { p.mesh.addVertex(q[m]+side*(e*wide[m]),n,col[m]); p.uv.push_back({.3f+e*.01f+.4f*hash(id,k,salt),float(m)*.08f}); }
            // Both windings under one upward normal: a two-sided material would turn it down on the back.
            for (std::uint32_t m=0;m<3;++m) {
                const std::uint32_t e=b+m*2;
                p.mesh.addTriangle(e,e+1,e+2); p.mesh.addTriangle(e+1,e+3,e+2);
                p.mesh.addTriangle(e,e+2,e+1); p.mesh.addTriangle(e+1,e+2,e+3);
            }
        }
    }
}

} // namespace aiverse::genesis::scene::craft
