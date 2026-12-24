#pragma once
// GENESIS flora: a plant as the bytes examples/world/Forest.h reads, the format of tools/plants/pack.py after inflate. No renderer.
//
//   uint32 meshes; for each: variant, level, vertices, indices, height in mm, crown radius in mm (uint32)
//   its vertices as 28 planes of bytes, each a running difference, and its indices as two such planes of differences (uint16)
//     int16 place x 3 of twice the crown, the height, the crown; phase; int16 what is left of the place x 3, 1/8192 m; 0 rind, 1 atlas;
//     uint16 u, v (atlas / 65535, rind / 2048); int8 normal x 3, inner light; int8 where the picture's top points x 3, freedom in the wind
//     of rind the last number says how far the picture is stretched round the stem there: 1 + 126/4 for each doubling (span() below)
//   "OWN2", ten floats: metres of a tile of the rind, depth of its relief in metres, living light of the leaves and of the rind, 0..1, moss and
//     lichen, 0..1, colour of the moss, 1 for one with leaves. Only here: the pictures hold colours of their own (Skin of Flora.h) and nothing of the planet's green is laid over them
//   "WOO2", two floats: metres of a step of a place and of a radius; then as "WOOD" of tools/plants/wood.cpp: the shoots
//
// Four pictures go with it: Model::leaves and Model::rind, each colour and relief.
#include "Flora.h"
#include <cstring>
#include <string>

namespace aiverse::genesis::flora {
/// How many tiles of bark stand where the genome says one. A tile of its size would show ridges as wide as a hand on every large tree and a few millimetres
/// to a texel; real bark keeps its measure as a trunk grows and only has more of it. A whole number, so that a picture still closes round the stem.
inline int fold(const Genome& g) {
    if (!g.wood.present) return 1;
    const double own=[&] { switch (g.rind.kind) { case Bark::fissured: return .98; case Bark::plates: return .70; case Bark::smooth: return .85; case Bark::peeling: return .80; case Bark::rings: return .75; case Bark::scales: return .60; case Bark::thorny: return .70; case Bark::corky: return .62; case Bark::plaited: return .95; case Bark::fleshy: return .80; case Bark::fibrous: return .75; } return .8; }();
    return std::clamp(int(std::lround(g.rind.tile/own)),1,8);
}
/// How deep the relief of a rind is, metres from its lowest to its highest place. r.tile: metres of the tile it has in the end.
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
/// How the picture of the rind lies on a triangle: how many times wider and higher than it should be, whether as in a mirror.
struct Lie { double wide=1, tall=1; bool mirrored=false, lost=false; };
inline Lie lie(const Vertex* const (&q)[3], double tile) {
    const V a=q[1]->p-q[0]->p, b=q[2]->p-q[0]->p, n=cross(a,b); Lie o; const double twice=len(n); if (twice<1e-12) return o;
    const V up=[&] { const V m=n*(1/twice), t=q[0]->top+q[1]->top+q[2]->top, s=t-m*dot(t,m); return len(s)>1e-6 ? unit(s) : aside(m); }(), out=dot(n,q[0]->n+q[1]->n+q[2]->n)<0 ? n*(-1/twice) : n*(1/twice), side=cross(up,out);
    const double ax=dot(a,side), ay=dot(a,up), bx=dot(b,side), by=dot(b,up), d=ax*by-ay*bx, u1=q[1]->u-q[0]->u, u2=q[2]->u-q[0]->u, v1=q[1]->v-q[0]->v, v2=q[2]->v-q[0]->v;
    const double ux=(u1*by-u2*ay)/d, uy=(u2*ax-u1*bx)/d, vx=(v1*by-v2*ay)/d, vy=(v2*ax-v1*bx)/d, u=std::hypot(ux,uy)*tile, v=std::hypot(vx,vy)*tile, area=(ux*vy-uy*vx)*tile*tile;
    o.wide=1/std::max(u,1e-3); o.tall=1/std::max(v,1e-3); o.mirrored=area>0; o.lost=o.wide>9 || o.tall>2.6 || std::fabs(area)<.30*u*v; return o;
}
/// One level of an individual: rind first, then what wears the atlas. H, W: its height and the radius of its crown; tile, folds: of the rind, as it is in the file.
inline void level(const Level& l, double H, double W, double tile, int folds, std::vector<Packed>& v, std::vector<std::uint16_t>& index) {
    const auto i16=[](double x) { return std::int16_t(std::clamp(std::lround(x),-32767l,32767l)); }; const auto i8=[](double x) { return std::int8_t(std::clamp(std::lround(x*127),-127l,127l)); };
    const double calm=std::min(1.,H/2);        // the wind of the shader moves a leaf by centimetres: less for a plant that is not much taller
    constexpr std::size_t most=65500;
    const auto put=[&](const Vertex& q, bool leaf, double span) {
        Packed r{}; const double at[3]={q.p.x,q.p.y,q.p.z}, part[3]={W,H,W}; for (int a=0;a<3;++a) { r.p[a]=i16(at[a]/(2*part[a])*32767); r.o[a]=i16((at[a]-double(r.p[a])/32767*2*part[a])*8192); }
        r.p[3]=i16((q.phase-std::floor(q.phase))*32749); r.o[3]=leaf; const double k=leaf ? 65535 : 2048; r.t[0]=std::uint16_t(std::clamp(std::lround(q.u*k),0l,65535l)); r.t[1]=std::uint16_t(std::clamp(std::lround(q.v*k),0l,65535l));
        const V n=unit(q.n), t=unit(q.top-n*dot(q.top,n)); r.n[0]=i8(n.x); r.n[1]=i8(n.y); r.n[2]=i8(n.z); r.n[3]=i8(std::clamp(q.open,0.,1.)); r.d[0]=i8(t.x); r.d[1]=i8(t.y); r.d[2]=i8(t.z);
        r.d[3]=leaf ? i8(std::clamp(q.sway,0.,1.)*calm) : std::int8_t(1+std::lround(std::clamp(std::log2(std::max(span,1e-3)),0.,4.)*31.5)); v.push_back(r);
    };
    for (const bool leaf:{false,true}) {
        Mesh own; if (!leaf) { own=l.rind; for (auto& q:own.vertices) { q.u*=folds; q.v*=folds; } }
        const Mesh& m=leaf ? l.leaf : own; struct As { int key; std::uint16_t to; }; std::vector<std::vector<As>> as(m.vertices.size());
        std::vector<Lie> lies; std::vector<double> span(m.vertices.size(),0), much(m.vertices.size(),0);
        if (!leaf) for (std::size_t i=0;i+2<m.index.size();i+=3) { const Vertex* q[3]; for (int k=0;k<3;++k) q[k]=&m.vertices[m.index[i+std::size_t(k)]]; const auto o=lie(q,tile); lies.push_back(o); if (o.lost) continue; const double w=len(cross(q[1]->p-q[0]->p,q[2]->p-q[0]->p)); for (int k=0;k<3;++k) { const auto n=m.index[i+std::size_t(k)]; span[n]+=w*std::log2(std::max(o.wide,1.)); much[n]+=w; } }
        for (std::size_t i=0;i+2<m.index.size();i+=3) {
            Vertex q[3]; std::uint16_t o[3]; int key=0; if (v.size()+3>most) break; for (int k=0;k<3;++k) q[k]=m.vertices[m.index[i+std::size_t(k)]];
            if (!leaf) {
                const auto& how=lies[i/3];
                // The rim of a buttress and other places the picture runs along: it is laid on them from the side they face. Where it runs backwards it is turned round.
                if (how.lost) { const V n=q[0].n+q[1].n+q[2].n; const double x=std::fabs(n.x), y=std::fabs(n.y), z=std::fabs(n.z); const int face=y>1.2*std::max(x,z) ? 1 : x>z ? 0 : 2; key=1+face; const V t=q[0].top+q[1].top+q[2].top; const bool along=std::fabs(t.x)>std::fabs(t.z);
                    for (auto& e:q) { e.u=(face==0 ? e.p.z : face==2 ? e.p.x : along ? e.p.z : e.p.x)/tile; e.v=-(face==1 ? along ? e.p.x : e.p.z : e.p.y)/tile; } if (face==1 && along) key=4; }
                else if (how.mirrored) { key=5; for (auto& e:q) e.u=-e.u; }
                // It repeats, and a trunk has more of it than fits a number: every triangle is moved to the first sixteen tiles, by whole ones.
                double lo[2]={1e9,1e9}; for (const auto& e:q) { lo[0]=std::min(lo[0],e.u); lo[1]=std::min(lo[1],e.v); } for (int a=0;a<2;++a) { const int by=int(std::floor(lo[a]/8+1e-6)); for (auto& e:q) (a ? e.v : e.u)-=by*8; key=key*4001+by; }
            }
            for (int k=0;k<3;++k) { const auto n=m.index[i+std::size_t(k)]; auto& had=as[n]; const auto f=std::find_if(had.begin(),had.end(),[&](const As& p) { return p.key==key; });
                if (f==had.end()) { put(q[k],leaf,leaf || lies[i/3].lost || much[n]<=0 ? 1 : std::exp2(span[n]/much[n])); had.push_back({key,std::uint16_t(v.size()-1)}); o[k]=had.back().to; } else o[k]=f->to; }
            if (o[0]!=o[1] && o[1]!=o[2] && o[0]!=o[2]) index.insert(index.end(),o,o+3);
        }
    }
    if (index.empty()) { Vertex q; q.n={0,1,0}; q.top={0,0,1}; for (int k=0;k<3;++k) { put(q,false,1); index.push_back(std::uint16_t(k)); } }      // Forest.h wants every level to be there
}
/// Strands thinner than the finest level draws. The thicker of them stand in the mesh of that level, the others are drawn near the eye.
inline void shoots(std::string& out, const Model& m) {
    double far=.01, thick=1e-4; for (const auto& v:m.variants) for (const auto& s:v.shoots) for (const auto& n:s.nodes) { far=std::max({far,std::fabs(n.at.x),std::fabs(n.at.y),std::fabs(n.at.z)}); thick=std::max(thick,n.r); }
    const float step=float(far/32700), fine=float(thick/254); const auto word=[&](std::uint32_t w) { out.append(reinterpret_cast<const char*>(&w),4); };
    out+="WOO2"; out.append(reinterpret_cast<const char*>(&step),4); out.append(reinterpret_cast<const char*>(&fine),4); word(std::uint32_t(m.variants.size()));
    for (const auto& v:m.variants) {
        std::string counts; std::vector<std::array<std::int16_t,4>> points; std::uint32_t strands[2]{}; const double limb=std::min(.004,v.height*.0015); std::size_t meshed=0;
        // The limbs a mesh has no room for are drawn with the shoots: left out, their leaves would hang in the air.
        std::vector<char> own(v.shoots.size()); for (std::size_t i=0;i<own.size();++i) { const auto& s=v.shoots[i]; double r=0; for (const auto& n:s.nodes) r=std::max(r,n.r); own[i]=r<limb || (meshed+=s.nodes.size()*5)>12000; }
        for (const bool thin:{false,true}) for (std::size_t w=0;w<own.size();++w) {
            const auto& s=v.shoots[w]; if (bool(own[w])!=thin || s.nodes.size()<2) continue;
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
    std::string head, body; const auto& g=m.genome; const int folds=fold(g); auto rind=g.rind; rind.tile=std::max(rind.tile/folds,1e-3); const auto word=[](std::string& to, std::uint32_t w) { to.append(reinterpret_cast<const char*>(&w),4); }; word(head,std::uint32_t(m.variants.size()*kLevels));
    for (std::size_t n=0;n<m.variants.size();++n) {
        const auto& v=m.variants[n]; std::vector<double> far; for (const auto* x:{&v.level[0].rind,&v.level[0].leaf}) for (const auto& q:x->vertices) far.push_back(std::hypot(q.p.x,q.p.z));
        // The crown is where nearly all of it ends: one long spray must not make the others narrow (pack.py does the same).
        double W=.001, top=.001; if (!far.empty()) { const auto i=far.begin()+std::ptrdiff_t(far.size()*98/100); std::nth_element(far.begin(),i,far.end()); W=std::max({W,*i,*std::max_element(far.begin(),far.end())/1.9}); }
        for (const auto& l:v.level) for (const auto* x:{&l.rind,&l.leaf}) for (const auto& q:x->vertices) { top=std::max(top,q.p.y/(&l==&v.level[0] ? 1 : 1.9)); W=std::max(W,std::hypot(q.p.x,q.p.z)/1.9); }
        const auto H=std::uint32_t(std::max(1l,std::lround(top*1000))), C=std::uint32_t(std::max(1l,std::lround(W*1000)));
        for (int l=0;l<kLevels;++l) {
            std::vector<detail::Packed> a; std::vector<std::uint16_t> ix; detail::level(v.level[l],H/1000.,C/1000.,rind.tile,folds,a,ix); for (const auto w:{std::uint32_t(n),std::uint32_t(l),std::uint32_t(a.size()),std::uint32_t(ix.size()),H,C}) word(head,w);
            detail::planes(body,a.data(),a.size(),sizeof(detail::Packed)); std::uint16_t last=0; for (auto& i:ix) { const auto now=i; i=std::uint16_t(i-last); last=now; } detail::planes(body,ix.data(),ix.size(),2);
        }
    }
    head+=body; head+="OWN2"; const bool flesh=g.flesh.form!=Form::none; const auto& moss=rind.mossColour;
    for (const double x:{rind.tile,depthOf(rind),std::max(g.leaf.present ? g.leaf.glow : 0.,flesh ? g.flesh.glow : 0.),std::max(rind.glow,flesh ? g.flesh.glow : 0.),rind.moss,rind.lichen,moss.x,moss.y,moss.z,g.leaf.present ? 1. : 0.}) { const float f=float(x); head.append(reinterpret_cast<const char*>(&f),4); }
    detail::shoots(head,m); return head;
}
} // namespace aiverse::genesis::flora
