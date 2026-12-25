#pragma once
// A thing that was thought in cells is no pile of cubes: a stair of single cells is a slope or a bow drawn on squared paper. Here the skin between what is full and what
// is empty is pulled taut: nothing moves farther than about half a cell, corners stay, and an edge is drawn along itself. It knows nothing of what the cells are.
//   auto t=taut::skin(nx,ny,nz,full,1,[](const taut::Side&) { return true; });      // full: one char a cell; the faces that count
//   t.p[side.v[0]]                                                                  // in cells: the corner of cell (i,j,k) nearest to the origin is (i,j,k)
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace genesis::world::taut {
struct P { double x=0, y=0, z=0; };
/// One face of a cell. at: the full cell; axis, to: the side of it that is free; v: its corners.
struct Side { int at[3]; std::uint8_t axis; std::int8_t to; std::uint32_t v[4]; };
struct Skin {
    int nx=0, ny=0, nz=0; std::vector<Side> side; std::vector<std::array<int,3>> where; std::vector<P> p; std::vector<std::vector<std::uint32_t>> next;
    std::vector<std::uint8_t> keen;                                   // edges that are meant and meet here: 0 a skin, 2 along an edge, more: a corner
    std::vector<std::array<std::int32_t,6>> face;                     // of every cell: its side at axis*2+(to<0), or -1
    std::vector<std::array<std::uint32_t,4>> on;
};
/// step: how many cells of ours one cell of the thought is wide. counts: whether a face belongs to the skin at all.
template<class F> Skin skin(int nx, int ny, int nz, const std::vector<char>& full, int step, F&& counts, int turns=160) {
    Skin s; s.nx=nx; s.ny=ny; s.nz=nz; const auto id=[&](int i, int j, int k) { return (std::size_t(k)*std::size_t(ny)+std::size_t(j))*std::size_t(nx)+std::size_t(i); }; const auto in=[&](int i, int j, int k) { return i>=0 && j>=0 && k>=0 && i<nx && j<ny && k<nz && full[id(i,j,k)]; };
    const std::size_t wide=std::size_t(nx+1), sheet=wide*std::size_t(ny+1); std::vector<std::uint32_t> at(sheet*std::size_t(nz+1),~0u); s.face.assign(full.size(),{-1,-1,-1,-1,-1,-1}); const auto point=[&](int i, int j, int k) { auto& o=at[std::size_t(k)*sheet+std::size_t(j)*wide+std::size_t(i)]; if (o==~0u) { o=std::uint32_t(s.where.size()); s.where.push_back({i,j,k}); } return o; };
    for (int k=0;k<nz;++k) for (int j=0;j<ny;++j) for (int i=0;i<nx;++i) if (full[id(i,j,k)]) for (int a=0;a<3;++a) for (int to=1;to>=-1;to-=2) { int q[3]{i,j,k}; q[a]+=to; if (q[a]<0 || q[a]>=(a==0 ? nx : a==1 ? ny : nz) || in(q[0],q[1],q[2])) continue; Side f{{i,j,k},std::uint8_t(a),std::int8_t(to),{}}; if (!counts(f)) continue;
        const int b=(a+1)%3, c=(a+2)%3; for (int e=0;e<4;++e) { int g[3]{i,j,k}; g[a]+=to>0; g[b]+=e==1 || e==2; g[c]+=e>1; f.v[e]=point(g[0],g[1],g[2]); } s.face[id(i,j,k)][std::size_t(a*2+(to<0))]=std::int32_t(s.side.size()); s.side.push_back(f); }
    const std::size_t n=s.where.size(); s.keen.assign(n,0); s.next.resize(n); s.on.assign(n,{~0u,~0u,~0u,~0u}); s.p.resize(n); for (std::size_t i=0;i<n;++i) s.p[i]={double(s.where[i][0]),double(s.where[i][1]),double(s.where[i][2])};
    // Along a face from cell to cell: 0 it goes on, 1 it ends at an outer edge, 2 at an inner one.
    const auto along=[&](const Side& f, int axis, int by, int far) { int p[3]{f.at[0],f.at[1],f.at[2]}; p[axis]+=by*far; int q[3]{p[0],p[1],p[2]}; q[f.axis]+=f.to; return in(q[0],q[1],q[2]) ? 2 : in(p[0],p[1],p[2]) ? 0 : 1; };
    const auto end=[&](const Side& f, int axis, int by, int most) { for (int e=1;e<=most;++e) if (const int w=along(f,axis,by,e)) return std::array<int,2>{e,w}; return std::array<int,2>{most+1,0}; };
    const auto hold=[&](std::uint32_t a, std::uint32_t b) { for (auto [u,w]:{std::pair{a,b},std::pair{b,a}}) { bool had=false; for (int q=0;q<s.keen[u];++q) had|=s.on[u][std::size_t(q)]==w; if (!had) { if (s.keen[u]<4) s.on[u][s.keen[u]]=w; s.keen[u]=std::uint8_t(std::min(s.keen[u]+1,4)); } } };
    // Which edges are meant. One cell up and then on the other way is a step of a stair, if the next face is short too.
    for (const auto& f:s.side) for (int e=0;e<4;++e) { const std::uint32_t a=f.v[e], b=f.v[(e+1)%4]; s.next[a].push_back(b); s.next[b].push_back(a);
        const int axis=(f.axis+(e%2 ? 1 : 2))%3, by=e==1 || e==2 ? 1 : -1, kind=along(f,axis,by,1); if (!kind) continue;
        // The other face of this edge: beside our cell, or beside the one that stands before us.
        Side g=f; g.axis=std::uint8_t(axis); if (kind==1) g.to=std::int8_t(by); else { g.at[axis]+=by; g.at[f.axis]+=f.to; g.to=std::int8_t(-by); } const int back=kind==1 ? -f.to : f.to;
        const auto here=end(f,axis,-by,3*step), there=end(g,f.axis,back,3*step); const auto turns_=[&](const std::array<int,2>& w, int most) { return w[1] && w[1]!=kind && w[0]<=most; };
        bool stair=false; if (turns_(here,step) || turns_(there,step)) { const bool up=turns_(here,step); stair=turns_(up ? there : here,3*step); if (!stair) { Side far=up ? f : g; const int ax=up ? axis : int(f.axis), way=up ? -by : back; far.at[ax]+=way*((up ? here : there)[0]-1); const int last=(up ? here : there)[1]; Side h=far; h.axis=std::uint8_t(ax); if (last==1) h.to=std::int8_t(way); else { h.at[ax]+=way; h.at[far.axis]+=far.to; h.to=std::int8_t(-way); } const auto w=end(h,far.axis,last==1 ? -far.to : far.to,3*step); stair=w[1] && w[1]!=last; } } if (!stair) hold(a,b); }
    // Where the skin ends its rim is drawn along itself too.
    { std::vector<std::array<std::uint32_t,2>> rim; for (const auto& f:s.side) for (int e=0;e<4;++e) rim.push_back({std::min(f.v[e],f.v[(e+1)%4]),std::max(f.v[e],f.v[(e+1)%4])}); std::sort(rim.begin(),rim.end()); for (std::size_t q=0,e;q<rim.size();q=e) { for (e=q+1;e<rim.size() && rim[e]==rim[q];) ++e; if (e-q==1) hold(rim[q][0],rim[q][1]); } }
    for (auto& v:s.next) { std::sort(v.begin(),v.end()); v.erase(std::unique(v.begin(),v.end()),v.end()); }
    const double top=.55*step; for (int turn=0;turn<turns;++turn) for (std::size_t i=0;i<n;++i) { if (s.keen[i]>2) continue; P to{}; double w=0; const auto add=[&](std::uint32_t v) { to.x+=s.p[v].x; to.y+=s.p[v].y; to.z+=s.p[v].z; ++w; }; if (s.keen[i]==2) { add(s.on[i][0]); add(s.on[i][1]); } else for (auto v:s.next[i]) add(v); const auto& o=s.where[i]; const auto go=[&](double& is, double want, int first) { is=std::clamp(is+(want/w-is)*1.4,first-top,first+top); }; go(s.p[i].x,to.x,o[0]); go(s.p[i].y,to.y,o[1]); go(s.p[i].z,to.z,o[2]); }
    return s;
}
} // namespace genesis::world::taut
