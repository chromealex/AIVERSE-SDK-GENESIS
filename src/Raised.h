#pragma once
// A thing that was raised out of long poles and flat sheets, as a list and nothing else; what was dug for it, or heaped, stays a Mass (src/Mass.h) and stands before it in the same
// file. Whoever thinks fills the list (src/Frames.h), whoever shows it takes mesh() and lays bark, straw or boards on it. Metres and axes as in Mass.h; a pole may go into the ground.
#include "Cast.h"
#include "Mass.h"
#include <array>

namespace genesis::world::mass {
using Point=std::array<float,3>;
/// stuff: aiverse::genesis::fabric::Kind + 1; laid: the how manieth step of the work put it there; wall: of a tube against its width, 0 for a full pole.
struct Pole { Point a{}, b{}; float r=.05f, wall=0; std::uint8_t stuff=0; std::uint16_t laid=0; };
/// Flat, with corners all outwards; rim: its side towards the room, counter-clockwise seen from outside; out: away from the room; up: along the fall, upwards. cap: the corners of its outer side where they are not straight over those of rim, as on a thick wall cut slanting under what lies on it; else empty. moves: hands put it aside by day.
struct Leaf { std::vector<Point> rim, cap; Point out{}, up{}; float thick=.05f; std::uint8_t stuff=0; std::uint16_t laid=0; bool moves=false; };
/// u, v: metres along the pole and round it; along the lay of a sheet (level) and up its fall. part: which pole or sheet. end: where a pole is cut, or the rim of a sheet.
struct Vertex { Point at{}, normal{}; float u=0, v=0; std::uint16_t part=0, laid=0; std::uint8_t stuff=0, end=0; };
struct Raised {
    std::vector<Pole> poles; std::vector<Leaf> leaves; Cast skin; static constexpr std::uint32_t kMark=0x44534152u, kMost=20000;       // "RASD"
    bool empty() const { return poles.empty() && leaves.empty() && skin.empty(); }      // skin: what is neither, of any outline (src/Cast.h)
    bool good() const { const auto fine=[](const Point& p) { return std::isfinite(p[0]+p[1]+p[2]); }; for (const auto& p:poles) if (!fine(p.a) || !fine(p.b) || !(p.r>0)) return false; for (const auto& l:leaves) { if (l.rim.size()<3 || !fine(l.out) || !fine(l.up) || !(l.thick>0)) return false; if (!l.cap.empty() && l.cap.size()!=l.rim.size()) return false; for (const auto* q:{&l.rim,&l.cap}) for (const auto& p:*q) if (!fine(p)) return false; } return true; }
    void write(std::vector<std::uint8_t>& o) const {
        const auto put=[&](const auto& v) { const auto* b=reinterpret_cast<const std::uint8_t*>(&v); o.insert(o.end(),b,b+sizeof v); }; put(kMark); put(std::uint32_t(poles.size())); put(std::uint32_t(leaves.size()));
        for (const auto& p:poles) { put(p.a); put(p.b); put(p.r); put(p.wall); put(p.stuff); put(p.laid); } for (const auto& l:leaves) { put(std::uint32_t(l.rim.size())); for (const auto& p:l.rim) put(p); put(std::uint8_t(!l.cap.empty())); for (const auto& p:l.cap) put(p); put(l.out); put(l.up); put(l.thick); put(l.stuff); put(l.laid); put(std::uint8_t(l.moves)); } if (!skin.empty()) skin.write(o); }
    /// Reads one from `at` on and moves `at` behind it; false: there is none, or it is damaged, and `at` stays.
    bool read(const std::uint8_t* from, std::size_t size, std::size_t& at) {
        std::size_t q=at; bool ok=true; const auto get=[&](auto& v) { if (!ok || size-q<sizeof v) { ok=false; return; } std::memcpy(&v,from+q,sizeof v); q+=sizeof v; }; std::uint32_t mark=0, n=0, m=0; get(mark); get(n); get(m); if (!ok || mark!=kMark || n>kMost || m>kMost) return false; Raised r;
        for (;ok && n>0;--n) { Pole p; get(p.a); get(p.b); get(p.r); get(p.wall); get(p.stuff); get(p.laid); r.poles.push_back(p); } for (;ok && m>0;--m) { Leaf l; std::uint32_t k=0; std::uint8_t moves=0; get(k); if (!ok || k>64) return false; l.rim.resize(k); for (auto& p:l.rim) get(p); std::uint8_t cap=0; get(cap); if (cap) { l.cap.resize(k); for (auto& p:l.cap) get(p); } get(l.out); get(l.up); get(l.thick); get(l.stuff); get(l.laid); get(moves); l.moves=moves!=0; r.leaves.push_back(std::move(l)); }
        if (!ok || !r.good()) return false; std::uint32_t next=0; if (size-q>=4) std::memcpy(&next,from+q,4); else if (size>q) return false; if ((next==Cast::kMark || next==Cast::kFull) && !r.skin.read(from,size,q)) return false; *this=std::move(r); at=q; return true; }
    /// Triangles, three vertices each, closed all round. sides: of a pole, 6 near by, 3 far off.
    std::vector<Vertex> mesh(int sides=6) const {
        std::vector<Vertex> o; std::uint16_t part=0; const auto cross=[](Point a, Point b) { return Point{a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]}; }; const auto dot=[](Point a, Point b) { return a[0]*b[0]+a[1]*b[1]+a[2]*b[2]; }; const auto go=[](Point a, Point d, float k) { return Point{a[0]+d[0]*k,a[1]+d[1]*k,a[2]+d[2]*k}; }; const auto unit=[&](Point a) { const float l=std::sqrt(std::max(dot(a,a),1e-20f)); return Point{a[0]/l,a[1]/l,a[2]/l}; };
        for (const auto& p:poles) { const Point d=go(p.b,p.a,-1), e=unit(d), x=unit(cross(e,std::fabs(e[2])<.9f ? Point{0,0,1} : Point{1,0,0})), y=cross(e,x); const float L=std::sqrt(dot(d,d)), turn=6.2831853f/float(sides); const auto side=[&](int i) { const float a=turn*float(i%sides); return go(go(Point{},x,std::cos(a)),y,std::sin(a)); };
            const auto put=[&](Point at, Point n, float u, float v, int end) { o.push_back({at,n,u,v,part,p.laid,p.stuff,std::uint8_t(end)}); }; for (int i=0;i<sides;++i) { const Point m=side(i), n=side(i+1); const float v0=turn*float(i)*p.r, v1=turn*float(i+1)*p.r; const auto at=[&](const Point& c, const Point& s) { return go(c,s,p.r); };
                put(at(p.a,m),m,0,v0,0); put(at(p.a,n),n,0,v1,0); put(at(p.b,n),n,L,v1,0); put(at(p.a,m),m,0,v0,0); put(at(p.b,n),n,L,v1,0); put(at(p.b,m),m,L,v0,0);
                const Point back=go(Point{},e,-1); const auto c=[&](const Point& s) { return std::array<float,2>{dot(s,x)*p.r,dot(s,y)*p.r}; }; const auto cm=c(m), cn=c(n); put(p.b,e,0,0,1); put(at(p.b,m),e,cm[0],cm[1],1); put(at(p.b,n),e,cn[0],cn[1],1); put(p.a,back,0,0,1); put(at(p.a,n),back,cn[0],cn[1],1); put(at(p.a,m),back,cm[0],cm[1],1); } ++part; }
        for (const auto& l:leaves) { const Point along=cross(l.up,l.out), in=go(Point{},l.out,-1); const std::size_t n=l.rim.size(); const auto over=[&](std::size_t i) { return l.cap.empty() ? go(l.rim[i],l.out,l.thick) : l.cap[i]; }; const auto put=[&](Point at, Point nor, int end) { o.push_back({at,nor,dot(at,along),dot(at,l.up),part,l.laid,l.stuff,std::uint8_t(end)}); };
            for (std::size_t i=1;i+1<n;++i) { for (std::size_t k:{std::size_t(0),i,i+1}) put(over(k),l.out,0); for (std::size_t k:{std::size_t(0),i+1,i}) put(l.rim[k],in,0); }
            for (std::size_t i=0;i<n;++i) { const Point a=l.rim[i], b=l.rim[(i+1)%n], A=over(i), B=over((i+1)%n), nor=unit(cross(go(b,a,-1),l.out)); for (const Point& q:{a,b,B,a,B,A}) put(q,nor,1); } ++part; }
        return o; }
};
} // namespace genesis::world::mass
