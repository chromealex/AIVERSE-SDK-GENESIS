#pragma once
// For checks: the models of animals (.glb or .glb.gz) without a renderer: bones, clips, the skin of the finest mesh; and hills to walk them on.
#include "../planet/Json.h"
#include "Tread.h"
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#include "third_party/stb/stb_image.h"
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>

namespace genesis::world::bodyfile {
using namespace aiverse::render; using planet::Vec;

inline std::string slurp(const std::string& path) { std::ifstream in(path,std::ios::binary); std::stringstream s; s<<in.rdbuf(); return s.str(); }
inline std::string body(const std::string& path) {
    std::string z=slurp(path); if (z.size()<18 || std::uint8_t(z[0])!=0x1f) return z;
    std::size_t at=10; const int flags=z[3]; if (flags&4) at+=2+std::uint8_t(z[at])+256*std::uint8_t(z[at+1]); for (int f:{8,16}) if (flags&f) { while (z[at]) ++at; ++at; } if (flags&2) at+=2;
    int n=0; char* p=stbi_zlib_decode_noheader_malloc(z.data()+at,int(z.size()-at-8),&n); std::string out(p ? p : "",p ? std::size_t(n) : 0); std::free(p); return out;
}
/// Bones, clips and the skin of the finest mesh: what the engine's loader gives, without pictures.
struct Read { Model m; /* worn: cloth and gear on the body, not the body itself (src/Tailor.h) */ struct Point { float3 at; int joint[4]; float weight[4]; bool worn=false; }; std::vector<Point> points; std::vector<float3> normals; std::vector<int> faces; };
/// copy: 0 the finest, 1 and more those for a distance; false when the file has no such copy.
inline bool read(const std::string& glb, Read& r, int copy=0) {
    if (glb.size()<28 || glb.compare(0,4,"glTF")) return false;
    std::uint32_t n; std::memcpy(&n,glb.data()+12,4); const planet::Json j(std::string_view(glb).substr(20,n)); const char* bin=glb.data()+28+n;
    const auto id=[](int i) { return std::to_string(i); };
    const auto numbers=[&](int a) { const auto p="accessors."+id(a)+"."; const auto v="bufferViews."+id(int(j.number(p+"bufferView")))+"."; const std::string type=j.word(p+"type"); const int kind=int(j.number(p+"componentType")), wide=type=="SCALAR" ? 1 : type=="VEC2" ? 2 : type=="VEC3" ? 3 : type=="VEC4" ? 4 : 16, size=kind==5126 || kind==5125 ? 4 : kind==5123 ? 2 : 1, count=int(j.number(p+"count")), step=int(j.number(v+"byteStride",size*wide));
        const char* from=bin+std::size_t(j.number(v+"byteOffset")+j.number(p+"byteOffset")); const bool share=j.yes(p+"normalized"); std::vector<float> out; out.reserve(std::size_t(count)*wide);
        for (int i=0;i<count;++i) for (int c=0;c<wide;++c) { const char* q=from+std::size_t(i)*step+c*size; if (kind==5126) { float f; std::memcpy(&f,q,4); out.push_back(f); } else if (kind==5125) { std::uint32_t u; std::memcpy(&u,q,4); out.push_back(float(u)); } else if (kind==5123) { std::uint16_t u; std::memcpy(&u,q,2); out.push_back(share ? u/65535.f : u); } else out.push_back(share ? std::uint8_t(*q)/255.f : std::uint8_t(*q)); }
        return out; };
    auto& m=r.m; int nodes=0; while (j.has("nodes."+id(nodes)+".name")) ++nodes; m.nodes.resize(std::size_t(nodes)); int skinned=-1, met=0;
    for (int i=0;i<nodes;++i) { const auto p="nodes."+id(i)+"."; auto& q=m.nodes[std::size_t(i)]; q.name=j.word(p+"name"); const auto f=[&](const char* k, int c, float other) { return float(j.number(p+k+"."+id(c),other)); };
        q.t={f("translation",0,0),f("translation",1,0),f("translation",2,0)}; q.r={f("rotation",0,0),f("rotation",1,0),f("rotation",2,0),f("rotation",3,1)}; q.s={f("scale",0,1),f("scale",1,1),f("scale",2,1)};
        for (int c=0;j.has(p+"children."+id(c));++c) { const int k=int(j.number(p+"children."+id(c))); q.children.push_back(k); m.nodes[std::size_t(k)].parent=i; } if (j.has(p+"mesh") && skinned<0 && met++==copy) skinned=int(j.number(p+"mesh")); }
    if (skinned<0) return false;
    for (int i=0;i<nodes;++i) if (m.nodes[std::size_t(i)].parent<0) m.order.push_back(i);
    for (std::size_t i=0;i<m.order.size();++i) for (int c:m.nodes[std::size_t(m.order[i])].children) m.order.push_back(c);
    Skin s; for (int i=0;j.has("skins.0.joints."+id(i));++i) s.joints.push_back(int(j.number("skins.0.joints."+id(i))));
    const auto back=numbers(int(j.number("skins.0.inverseBindMatrices"))); for (std::size_t i=0;i<s.joints.size();++i) { mat4 b; for (int c=0;c<4;++c) for (int k=0;k<4;++k) b.at(k,c)=back[i*16+std::size_t(c*4+k)]; s.inverseBind.push_back(b); } m.skins.push_back(s);
    for (int a=0;j.has("animations."+id(a)+".name");++a) { const auto p="animations."+id(a)+"."; AnimClip clip; clip.name=j.word(p+"name");
        for (int c=0;j.has(p+"channels."+id(c)+".sampler");++c) { const auto q=p+"channels."+id(c)+"."; const auto w=p+"samplers."+j.word(q+"sampler")+"."; AnimChannel ch; ch.node=int(j.number(q+"target.node")); const auto path=j.word(q+"target.path"); ch.path=path=="translation" ? AnimChannel::Translation : path=="scale" ? AnimChannel::Scale : AnimChannel::Rotation; ch.comps=path=="rotation" ? 4 : 3;
            ch.times=numbers(int(j.number(w+"input"))); ch.values=numbers(int(j.number(w+"output"))); if (!ch.times.empty()) clip.duration=std::max(clip.duration,ch.times.back()); clip.channels.push_back(std::move(ch)); }
        m.clips.push_back(std::move(clip)); }
    for (int k=0;j.has("meshes."+id(skinned)+".primitives."+id(k)+".indices");++k) { const auto p="meshes."+id(skinned)+".primitives."+id(k)+".attributes."; if (!j.has(p+"JOINTS_0")) continue; const auto at=numbers(int(j.number(p+"POSITION"))), jo=numbers(int(j.number(p+"JOINTS_0"))), we=numbers(int(j.number(p+"WEIGHTS_0"))), n=numbers(int(j.number(p+"NORMAL"))), tint=j.has(p+"COLOR_0") ? numbers(int(j.number(p+"COLOR_0"))) : std::vector<float>{}; const int base=int(r.points.size());
        for (float f:numbers(int(j.number("meshes."+id(skinned)+".primitives."+id(k)+".indices")))) r.faces.push_back(base+int(f));
        for (std::size_t i=0;i*3<n.size();++i) r.normals.push_back({n[i*3],n[i*3+1],n[i*3+2]});
        for (std::size_t i=0;i*3<at.size();++i) { Read::Point q; q.at={at[i*3],at[i*3+1],at[i*3+2]}; for (std::size_t c=0;c<4;++c) { q.joint[c]=int(jo[i*4+c]); q.weight[c]=we[i*4+c]; } q.worn=i*4+3<tint.size() && tint[i*4+3]<.999f; r.points.push_back(q); } }
    return !m.nodes.empty() && !s.joints.empty();
}

inline constexpr double R=6371000;
/// Hills of a few metres with bumps of a hand underfoot; the size of the bumps goes with the size of the body.
struct Hills { double leg=1; double at(Vec d) const { const double x=d.x*R, y=d.y*R; return 100+.16*x+.05*y+leg*(.22*std::sin(x*.35/leg)*std::cos(y*.29/leg)+.04*std::sin(x*2.3/leg+1)*std::sin(y*2.7/leg)); }
    Vec point(Vec d) const { d=planet::normalize(d); return d*(R+at(d)); }
    bool operator()(Vec d, double& h, Vec* up) const { h=at(d); if (up) { const double e=.01*leg; const Vec a=point(d+Vec{e/R,0,0})-point(d-Vec{e/R,0,0}), b=point(d+Vec{0,e/R,0})-point(d-Vec{0,e/R,0}); *up=planet::normalize(planet::cross(a,b)); if (planet::dot(*up,d)<0) *up=*up*-1.; } return true; } };
} // namespace genesis::world::bodyfile
