#pragma once
// GENESIS flora: a plant as the bytes examples/world/Forest.h reads, the format of tools/plants/pack.py after inflate. No renderer.
//
//   uint32 meshes; for each: variant, level, vertices, indices, height in mm, crown radius in mm (uint32)
//   its vertices as 28 planes of bytes, each a running difference, and its indices as two such planes of differences (uint16)
//     int16 place x 3 of twice the crown, the height, the crown; phase; int16 what is left of the place x 3, 1/8192 m; 0 rind, 1 atlas;
//     uint16 u, v (atlas / 65535, rind / 2048); int8 normal x 3, inner light; int8 where the picture's top points x 3, freedom in the wind
//   "OWN1", four floats: metres of a tile of the rind, depth of its relief in metres, living light of the leaves and of the rind, 0..1
//     only here: the pictures hold colours of their own (Skin of Flora.h) and nothing of the planet's green is laid over them
//   "WOO2", two floats: metres of a step of a place and of a radius; then as "WOOD" of tools/plants/wood.cpp: the shoots
//
// Four pictures go with it: Model::leaves and Model::rind, each colour and relief.
#include "Flora.h"
#include <cstring>
#include <string>

namespace aiverse::genesis::flora {
/// How deep the relief of a rind is, metres from its lowest to its highest place.
inline double depthOf(const Rind& r) {
    const auto by=[&]() -> double { switch (r.kind) { case Bark::fissured: return .030; case Bark::plates: return .022; case Bark::smooth: return .004; case Bark::peeling: return .008; case Bark::rings: return .016; case Bark::scales: return .010; case Bark::thorny: return .018; case Bark::corky: return .036; case Bark::plaited: return .040; case Bark::fleshy: return .005; case Bark::fibrous: return .016; } return .01; };
    return by()*(.4+1.2*std::clamp(r.rough,0.,1.))*std::clamp(r.tile/1.2,.02,1.5);
}

namespace detail {
struct Packed { std::int16_t p[4], o[4]; std::uint16_t t[2]; std::int8_t n[4], d[4]; };
static_assert(sizeof(Packed)==28);
/// Bytes by their place in the record, as differences.
inline void planes(std::string& out, const void* from, std::size_t count, std::size_t width) {
    const auto* b=static_cast<const std::uint8_t*>(from); for (std::size_t p=0;p<width;++p) { std::uint8_t last=0; for (std::size_t i=0;i<count;++i) { const std::uint8_t now=b[i*width+p]; out.push_back(char(std::uint8_t(now-last))); last=now; } }
}
/// One level of an individual: rind first, then what wears the atlas. H, W: its height and the radius of its crown.
inline void level(const Level& l, double H, double W, std::vector<Packed>& v, std::vector<std::uint16_t>& index) {
    const auto i16=[](double x) { return std::int16_t(std::clamp(std::lround(x),-32767l,32767l)); }; const auto i8=[](double x) { return std::int8_t(std::clamp(std::lround(x*127),-127l,127l)); };
    const double calm=std::min(1.,H/2);        // the wind of the shader moves a leaf by centimetres: less for a plant that is not much taller
    constexpr std::size_t most=65500;
    const auto put=[&](const Vertex& q, bool leaf, double down) {
        Packed r{}; const double at[3]={q.p.x,q.p.y,q.p.z}, part[3]={W,H,W}; for (int a=0;a<3;++a) { r.p[a]=i16(at[a]/(2*part[a])*32767); r.o[a]=i16((at[a]-double(r.p[a])/32767*2*part[a])*8192); }
        r.p[3]=i16((q.phase-std::floor(q.phase))*32749); r.o[3]=leaf; const double k=leaf ? 65535 : 2048; r.t[0]=std::uint16_t(std::clamp(std::lround(q.u*k),0l,65535l)); r.t[1]=std::uint16_t(std::clamp(std::lround((q.v+down)*k),0l,65535l));
        const V n=unit(q.n), t=unit(q.top-n*dot(q.top,n)); r.n[0]=i8(n.x); r.n[1]=i8(n.y); r.n[2]=i8(n.z); r.n[3]=i8(std::clamp(q.open,0.,1.)); r.d[0]=i8(t.x); r.d[1]=i8(t.y); r.d[2]=i8(t.z); r.d[3]=i8(leaf ? std::clamp(q.sway,0.,1.)*calm : 0); v.push_back(r);
    };
    for (const bool leaf:{false,true}) {
        const Mesh& m=leaf ? l.leaf : l.rind; std::vector<std::vector<std::pair<int,std::uint16_t>>> as(m.vertices.size());
        for (std::size_t i=0;i+2<m.index.size();i+=3) {
            // The picture of the rind repeats, and a trunk has more of it than fits a number: every triangle is moved to the first sixteen tiles, by whole ones.
            int by[2]{}; if (!leaf) { double lo[2]={1e9,1e9}; for (int k=0;k<3;++k) { const auto& q=m.vertices[m.index[i+std::size_t(k)]]; lo[0]=std::min(lo[0],q.u); lo[1]=std::min(lo[1],q.v); } for (int a=0;a<2;++a) by[a]=int(std::floor(lo[a]/8+1e-6))*8; }
            std::uint16_t o[3]; const int code=by[0]*65536+by[1]; if (v.size()+3>most) break;
            for (int k=0;k<3;++k) { const auto n=m.index[i+std::size_t(k)]; auto& had=as[n]; auto f=std::find_if(had.begin(),had.end(),[&](const auto& p) { return p.first==code; });
                if (f==had.end()) { Vertex q=m.vertices[n]; q.u-=by[0]; put(q,leaf,-by[1]); had.push_back({code,std::uint16_t(v.size()-1)}); f=had.end()-1; } o[k]=f->second; }
            if (o[0]!=o[1] && o[1]!=o[2] && o[0]!=o[2]) index.insert(index.end(),o,o+3);
        }
    }
    if (index.empty()) { Vertex q; q.n={0,1,0}; q.top={0,0,1}; for (int k=0;k<3;++k) { put(q,false,0); index.push_back(std::uint16_t(k)); } }      // Forest.h wants every level to be there
}
/// Strands thinner than the finest level draws. The thicker of them stand in the mesh of that level, the others are drawn near the eye.
inline void shoots(std::string& out, const Model& m) {
    double far=.01, thick=1e-4; for (const auto& v:m.variants) for (const auto& s:v.shoots) for (const auto& n:s.nodes) { far=std::max({far,std::fabs(n.at.x),std::fabs(n.at.y),std::fabs(n.at.z)}); thick=std::max(thick,n.r); }
    const float step=float(far/32700), fine=float(thick/254); const auto word=[&](std::uint32_t w) { out.append(reinterpret_cast<const char*>(&w),4); };
    out+="WOO2"; out.append(reinterpret_cast<const char*>(&step),4); out.append(reinterpret_cast<const char*>(&fine),4); word(std::uint32_t(m.variants.size()));
    for (const auto& v:m.variants) {
        std::string counts; std::vector<std::array<std::int16_t,4>> points; std::uint32_t strands[2]{}; const double limb=std::min(.004,v.height*.0015); std::size_t meshed=0;
        for (const bool thin:{false,true}) for (const auto& s:v.shoots) {
            double r=0; for (const auto& n:s.nodes) r=std::max(r,n.r); const bool own=r<limb; if (own!=thin || s.nodes.size()<2) continue; if (!thin && (meshed+=s.nodes.size()*5)>12000) continue;
            for (std::size_t from=0;from+1<s.nodes.size();from+=199) { const std::size_t to=std::min(from+200,s.nodes.size()); counts.push_back(char(std::uint8_t(to-from))); ++strands[thin];
                for (std::size_t i=from;i<to;++i) { const auto& n=s.nodes[i]; const auto c=[&](double x) { return std::int16_t(std::lround(x/step)); }; points.push_back({c(n.at.x),c(n.at.y),c(n.at.z),std::int16_t(std::clamp(std::lround(n.r/fine),1l,255l))}); } }
        }
        word(strands[0]); word(strands[1]); word(std::uint32_t(points.size())); out+=counts;
        for (int p=0;p<7;++p) { std::uint8_t last=0; for (const auto& q:points) { const std::uint8_t now=std::uint8_t(p<6 ? std::uint16_t(q[std::size_t(p/2)])>>(p%2*8) : std::uint16_t(q[3])); out.push_back(char(std::uint8_t(now-last))); last=now; } }
    }
}
}
/// The plant without its pictures.
inline std::string file(const Model& m) {
    std::string head, body; const auto word=[](std::string& to, std::uint32_t w) { to.append(reinterpret_cast<const char*>(&w),4); }; word(head,std::uint32_t(m.variants.size()*kLevels));
    for (std::size_t n=0;n<m.variants.size();++n) {
        const auto& v=m.variants[n]; std::vector<double> far; for (const auto* x:{&v.level[0].rind,&v.level[0].leaf}) for (const auto& q:x->vertices) far.push_back(std::hypot(q.p.x,q.p.z));
        // The crown is where nearly all of it ends: one long spray must not make the others narrow (pack.py does the same).
        double W=.001, top=.001; if (!far.empty()) { const auto i=far.begin()+std::ptrdiff_t(far.size()*98/100); std::nth_element(far.begin(),i,far.end()); W=std::max({W,*i,*std::max_element(far.begin(),far.end())/1.9}); }
        for (const auto& l:v.level) for (const auto* x:{&l.rind,&l.leaf}) for (const auto& q:x->vertices) { top=std::max(top,q.p.y/(&l==&v.level[0] ? 1 : 1.9)); W=std::max(W,std::hypot(q.p.x,q.p.z)/1.9); }
        const auto H=std::uint32_t(std::max(1l,std::lround(top*1000))), C=std::uint32_t(std::max(1l,std::lround(W*1000)));
        for (int l=0;l<kLevels;++l) {
            std::vector<detail::Packed> a; std::vector<std::uint16_t> ix; detail::level(v.level[l],H/1000.,C/1000.,a,ix); for (const auto w:{std::uint32_t(n),std::uint32_t(l),std::uint32_t(a.size()),std::uint32_t(ix.size()),H,C}) word(head,w);
            detail::planes(body,a.data(),a.size(),sizeof(detail::Packed)); std::uint16_t last=0; for (auto& i:ix) { const auto now=i; i=std::uint16_t(i-last); last=now; } detail::planes(body,ix.data(),ix.size(),2);
        }
    }
    head+=body; head+="OWN1"; const auto& g=m.genome; for (const double x:{g.rind.tile,depthOf(g.rind),std::max(g.leaf.present ? g.leaf.glow : 0.,g.flesh.form!=Form::none ? g.flesh.glow : 0.),std::max(g.rind.glow,g.flesh.form!=Form::none ? g.flesh.glow : 0.)}) { const float f=float(x); head.append(reinterpret_cast<const char*>(&f),4); }
    detail::shoots(head,m); return head;
}
} // namespace aiverse::genesis::flora
