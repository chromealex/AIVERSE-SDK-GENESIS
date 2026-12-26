#pragma once
// A form of Abodes.h ready for the video card: its corners and triangles in every weight it is drawn in, and what the scene has to know of it. Finding the surface of a mass
// (AbodeMass.h) takes a third of a second to a second, too long for a frame, so a worker does it and the scene gets bytes. No renderer.
//   Seedling s{mass, raised, land, folk, material, era, own, lean};  auto bytes=s.packed();        all a worker needs, on whichever thread
//   Seedling t; if (t.unpack(bytes, size)) auto grown=t.grow().packed();                           Grown g; g.unpack(...); Abodes::give(own, std::move(g))
#include "AbodeFabric.h"
#include "AbodeMass.h"
#include <cstring>
#include <map>
#include <string>
#include <type_traits>
#include <unordered_map>

namespace genesis::world::abode {

inline constexpr int kWeights=5;      // from close by, far, very far, 3 between the first two, and 4 for a house of some pixels
struct Weight { std::vector<hamlet::Point> points; std::vector<std::uint32_t> index; std::uint32_t casts=0, sheer=0, inside=0; };      // casts: so many of the first indices throw a shadow; sheer: so many are clear glass; inside: so many of the last ones stand in the rooms

namespace grown {
/// Writes what is plain memory as it lies, or reads it back.
struct Pen {
    std::vector<std::uint8_t>* out=nullptr; const std::uint8_t *at=nullptr, *end=nullptr; bool good=true;
    void bytes(void* v, std::size_t n) { if (out) { const auto* p=static_cast<const std::uint8_t*>(v); out->insert(out->end(),p,p+n); } else if (!good || std::size_t(end-at)<n) good=false; else if (n) { std::memcpy(v,at,n); at+=n; } }
    template<class T> requires std::is_trivially_copyable_v<T> void operator()(T& v) { bytes(&v,sizeof v); }
    template<class T> requires std::is_trivially_copyable_v<T> void operator()(std::vector<T>& v) { auto n=std::uint32_t(v.size()); (*this)(n); if (!out) { if (!good || n>std::size_t(end-at)/sizeof(T)) { good=false; return; } v.resize(n); } bytes(v.data(),n*sizeof(T)); }
};
/// A house far off, where it is some dozen pixels wide: corners nearer to each other than a pixel or two become one. The order of the triangles stays; back: how many of the first `sheer` indices are left.
inline std::uint32_t clumped(std::vector<hamlet::Point>& points, std::vector<std::uint32_t>& index, double cell, std::size_t sheer) {
    struct Hash { std::size_t operator()(const std::array<int,5>& a) const { std::size_t h=1469598103u; for (int v:a) h=(h^std::size_t(unsigned(v)))*1099511628211ull; return h^h>>29; } }; std::unordered_map<std::array<int,5>,std::uint32_t,Hash> known; known.reserve(points.size()/2); std::vector<std::uint32_t> to(points.size()), of; std::vector<std::array<double,4>> sum; const auto at=[&](float v) { return int(std::floor(v/cell+.5)); };
    for (std::size_t i=0;i<points.size();++i) { const auto& p=points[i].p; int face=0; for (int a=1;a<3;++a) if (std::abs(p.n[a]-127)>std::abs(p.n[face]-127)) face=a; const auto [e,fresh]=known.try_emplace({at(p.x),at(p.y),at(p.z),p.n[3],face*2+(p.n[face]>127)},std::uint32_t(of.size())); if (fresh) { of.push_back(std::uint32_t(i)); sum.push_back({}); } to[i]=e->second; auto& q=sum[e->second]; q[0]+=p.x; q[1]+=p.y; q[2]+=p.z; ++q[3]; }
    std::vector<hamlet::Point> few; few.reserve(of.size()); for (std::size_t i=0;i<of.size();++i) { auto p=points[of[i]]; const auto& q=sum[i]; p.p.x=float(q[0]/q[3]); p.p.y=float(q[1]/q[3]); p.p.z=float(q[2]/q[3]); few.push_back(p); }
    // Corners of one place that look different ways are still one place, or gaps would open along the edges.
    std::map<std::array<int,3>,std::array<double,4>> places; for (std::size_t i=0;i<of.size();++i) { const auto& p=points[of[i]].p; auto& q=places[{at(p.x),at(p.y),at(p.z)}]; for (std::size_t a=0;a<4;++a) q[a]+=sum[i][a]; } for (std::size_t i=0;i<of.size();++i) { const auto& p=points[of[i]].p; const auto& q=places[{at(p.x),at(p.y),at(p.z)}]; few[i].p.x=float(q[0]/q[3]); few[i].p.y=float(q[1]/q[3]); few[i].p.z=float(q[2]/q[3]); }
    const auto same=[&](std::uint32_t a, std::uint32_t b) { return few[a].p.x==few[b].p.x && few[a].p.y==few[b].p.y && few[a].p.z==few[b].p.z; }; std::vector<std::uint32_t> left; std::map<std::array<std::uint32_t,3>,char> had; std::uint32_t clear=0; for (std::size_t i=0;i+2<index.size();i+=3) { const std::uint32_t a=to[index[i]], b=to[index[i+1]], c=to[index[i+2]]; if (same(a,b) || same(b,c) || same(a,c)) continue; std::array<std::uint32_t,3> k{a,b,c}; std::sort(k.begin(),k.end()); if (!had.try_emplace(k,char(1)).second) continue; left.insert(left.end(),{a,b,c}); if (i<sheer) clear+=3; }
    points=std::move(few); index=std::move(left); return clear;
}
} // namespace grown

struct Grown {
    Weight weight[kWeights]; V mid; double size=1, until=130, high=3, clump=1e9, middling=1e9, dim=1e9, ring[3]{}; bool cut=false, bent=false, shaped=false;      // clump, middling, dim: how near to each other corners of the weights 2, 3 and 4 have become one; ring: middle and radius of walls that go round, 0 for others; cut: it goes into the ground; bent, shaped: Form::bent, Form::shaped; the second is not written, no worker makes such a form
    std::vector<hamlet::Wall> walls; std::vector<Laid> laid; std::vector<std::pair<V,V>> doors; std::vector<V> smoke;
    std::size_t bytes() const { std::size_t n=0; for (const auto& w:weight) n+=w.points.size()*sizeof(hamlet::Point)+w.index.size()*4; return n; }
    std::vector<std::uint8_t> packed() { std::vector<std::uint8_t> o; o.reserve(bytes()+4096); grown::Pen p{&o}; auto m=kMark; p(m); each(p); return o; }
    bool unpack(const std::uint8_t* from, std::size_t n) { grown::Pen p{nullptr,from,from+n}; std::uint32_t m=0; p(m); if (m!=kMark) return false; each(p); if (!p.good || p.at!=p.end) return false; for (const auto& w:weight) { if (w.casts>w.index.size() || w.sheer>w.casts || w.inside>w.index.size()-w.casts) return false; for (auto i:w.index) if (i>=w.points.size()) return false; } return true; }
    static constexpr std::uint32_t kMark=0x37575247u;      // "GRW7": another one with every change of what is written or how it is counted
private:
    template<class P> void each(P& p) { for (auto& w:weight) { p(w.points); p(w.index); p(w.casts); p(w.sheer); p(w.inside); } p(mid); p(size); p(until); p(high); p(clump); p(middling); p(dim); p(ring); p(cut); p(bent); p(walls); p(laid); p(smoke); std::vector<V> d; for (const auto& [a,b]:doors) { d.push_back(a); d.push_back(b); } p(d); doors.clear(); for (std::size_t i=0;i+1<d.size();i+=2) doors.push_back({d[i],d[i+1]}); }
};

/// The weights of a form, or of what there is of it: one that is made in two goes has only its far mesh at first. unit: Style::unit; flat: it lies on the ground and is never seen from afar.
/// Triangles of a far mesh that thinning could not bring down, as in a skin full of holes: a phone changes sooner to the one whose corners are put together, which is finer for it.
inline constexpr int kLacy=6000;
inline Grown cook(Form& f, double unit, bool flat=false, bool lean=false) {
    Grown o; const auto& n=f.near.index.empty() ? f.far : f.near; o.mid=(n.low+n.high)*.5; const auto h=(n.high-n.low)*.5; o.size=std::sqrt(camp::dot(h,h)); o.until=f.until; o.high=f.high; o.walls=f.walls; o.laid=f.laid; o.doors=f.doors; o.smoke=f.smoke; o.cut=bool(f.pit); o.bent=f.bent; o.shaped=f.shaped;
    if (f.shaped) { int l=0; for (auto* q:{&f.near,&f.far,&f.remote,&f.middle}) { auto& w=o.weight[l++]; w.points=q->packed(); w.index=q->index; w.casts=std::uint32_t(w.index.size()); } o.clump=4; o.middling=.4; return o; }      // its corners are no places: nothing to measure, nothing to put together
    {   // walls that look away from one middle go round it
        const auto& q=f.near; double sum[4]{}, ok=0; const auto wall=[&](auto&& each) { for (std::size_t i=0;i+2<q.index.size();i+=3) { const auto &a=q.points[q.index[i]], &b=q.points[q.index[i+1]], &c=q.points[q.index[i+2]]; const double ux=b.x-a.x, uy=b.y-a.y, uz=b.z-a.z, vx=c.x-a.x, vy=c.y-a.y, vz=c.z-a.z, nx=uy*vz-uz*vy, ny=uz*vx-ux*vz, nz=ux*vy-uy*vx, n=std::sqrt(nx*nx+ny*ny+nz*nz); if (n<1e-9 || std::fabs(nz)>.6*n || std::min({a.z,b.z,c.z})<-.1) continue; each((a.x+b.x+c.x)/3.,(a.y+b.y+c.y)/3.,nx/n,ny/n,n); } };
        wall([&](double x, double y, double, double, double n) { sum[0]+=x*n; sum[1]+=y*n; sum[2]+=n; }); if (sum[2]>0) { const double x0=sum[0]/sum[2], y0=sum[1]/sum[2]; wall([&](double x, double y, double nx, double ny, double n) { const double r=std::hypot(x-x0,y-y0); sum[3]+=r*n; if (std::fabs((x-x0)*nx+(y-y0)*ny)>.90*r*std::hypot(nx,ny)) ok+=n; }); if (ok>.72*sum[2]) { o.ring[0]=x0; o.ring[1]=y0; o.ring[2]=sum[3]/sum[2]; } } }
    const auto lay=[&](int l, std::vector<hamlet::Point> p, std::vector<std::uint32_t> i) { auto& w=o.weight[l]; w.points=std::move(p); w.index=std::move(i); w.casts=std::uint32_t(w.index.size()); };
    for (int l=0;l<2;++l) { auto& q=l ? f.far : f.near; if (q.index.empty()) continue; const auto p=q.packed(); lay(l,p,q.index); auto& w=o.weight[l]; if (!l) w.inside=std::uint32_t(f.inside); w.casts-=std::uint32_t(std::min(f.quiet[l]+w.inside,q.index.size())); w.sheer=std::uint32_t(std::min<std::size_t>(f.sheer[l],w.casts)); if (flat) continue;
        if (!l && !f.middle.index.empty()) { auto& t=f.middle; o.middling=o.size/90; lay(3,t.packed(),t.index); auto& v=o.weight[3]; v.casts-=std::uint32_t(std::min(f.quiet[3],t.index.size())); v.sheer=std::uint32_t(std::min<std::size_t>(f.sheer[3],v.casts)); }
        else if (!l && q.index.size()>15000) { auto r=p; auto i=q.index; i.resize(i.size()-w.inside); o.middling=std::max(.10*unit,o.size/45); const auto clear=grown::clumped(r,i,o.middling,w.sheer); if (i.size()*5<q.index.size()*3) { lay(3,std::move(r),std::move(i)); o.weight[3].sheer=clear; } }
        if (l && f.rough>0) { lay(2,f.remote.packed(),f.remote.index); o.clump=f.rough; }
        else if (l) for (const bool dim:{false,true}) {      // thinned by hand it keeps its shape with fewer triangles than corners put together
            const bool holed=lean && !dim && q.index.size()>std::size_t(kLacy)*3, own=!f.remote.index.empty() && !holed; auto r=own ? f.remote.packed() : p; auto i=own ? f.remote.index : q.index; if (!own) i.resize(w.casts); double& cell=dim ? o.dim : o.clump; cell=o.size/(dim ? 4.5 : holed ? 40 : own ? 18 : 8); auto clear=grown::clumped(r,i,cell,own ? std::uint32_t(f.sheer[2]) : w.sheer); for (int more=0;holed && more<3 && i.size()*3>q.index.size();++more) { r=p; i=q.index; i.resize(w.casts); cell*=1.35; clear=grown::clumped(r,i,cell,w.sheer); } if (!i.empty() && i.size()*2<(dim && !o.weight[2].index.empty() ? o.weight[2].index.size() : q.index.size())) { const int to=dim ? 4 : 2; lay(to,std::move(r),std::move(i)); o.weight[to].sheer=clear; } } }
    return o;
}

/// A mass with all its surface depends on. own: its number in the town.
struct Seedling {
    mass::Mass mass; mass::Raised raised; Land land; Folk folk; Material material=Material::Wood; Era era=Era::Farm; int own=0; bool lean=false;
    /// On a phone a house has fewer triangles from close by.
    Grown grow() const {
        const Style s=clad(style(land,folk,material,era),land,folk); auto f=settle(mass,land,s,folk,lean ? 12000 : 30000,raised.empty() ? nullptr : &raised); dress(f,s,manner(land,folk)); if (!f.pit) root(f,s.unit,unsigned(std::size_t(own)*7919+std::size_t(folk.seed)*31),land.rock); furnished(f); return cook(f,s.unit,false,lean);
    }
    std::vector<std::uint8_t> packed() { std::vector<std::uint8_t> o; mass.write(o); if (!raised.empty()) raised.write(o); grown::Pen p{&o}; auto m=kMark; p(m); each(p); return o; }
    bool unpack(const std::uint8_t* from, std::size_t n) { std::size_t at=0; if (!mass.read(from,n,at) || !mass.good()) return false; std::uint32_t m=0; if (n-at<4) return false; std::memcpy(&m,from+at,4); if (m!=kMark && !raised.read(from,n,at)) return false; grown::Pen p{nullptr,from+at,from+n}; p(m); if (m!=kMark) return false; each(p); return p.good && p.at==p.end; }
    static constexpr std::uint32_t kMark=0x31444553u;      // "SED1"
private:
    template<class P> void each(P& p) { p(land); p(folk); p(material); p(era); p(own); p(lean); }
};
} // namespace genesis::world::abode
