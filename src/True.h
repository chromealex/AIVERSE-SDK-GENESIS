#pragma once
// GENESIS, a found house made true: src/Cells.h finds what pays, out of cells and by luck, and nothing there asks whether a wall is even. Here is what unevenness costs:
// every plane has to be set out, every edge has to be made, and rain stands in what is hollow and works at what sticks out. Whoever builds it again leaves that out. Then
// matter is taken from walls and roofs that are thicker than strength and warmth ask for. Everything is weighed by cells::judge(), so what comes out stands, is entered
// and serves as well as before. Nothing says what a wall is, or that straight is beautiful.
//
//   auto k=cells::opened(site,cells::tidy(site,cells::live(...)),seed);
//   const auto t=truing::made(site,k);           // t.house, t.site: the stuffs, some of them thinner now; t.rough before and after
//   cells::mass(t.site,t.house.block,seed)       // for a scene
#include "Cells.h"
#include "Taut.h"
#include <unordered_set>

namespace aiverse::genesis::truing {
using cells::Block; using cells::Kept; using cells::Site; using cells::Stuff; using cells::Verdict;

// GIVEN(even): half an hour to set out a plane, forty minutes for a metre of edge, as much again for a metre a year where a metre of rain runs over what cracks. Estimates; by the tools and joints of the people itself.
inline constexpr double kPlane=.5, kEdge=.65, kWorn=.7;
// GIVEN(alike): houses that differ by less than three parts in a hundred of their worth are the same to those who live there, and to this model too; by what they can tell apart.
inline constexpr double kAlike=.03;

struct Rough { int planes=0; double edges=0, wet=0, pools=0, hours=0; };       // edges: metres of them; wet: of those, metres in the rain; pools: m2 where water stands; hours: a year
/// One even piece of the skin: cells with the same side free, in one plane, of one stuff. in: the cells behind it; out: those before it.
struct Patch { int axis=0, to=1, stuff=0; std::vector<int> in; };

namespace detail {
inline bool hangs(const Stuff& m) { return m.moves && !m.in; }
/// The stuff without its gap: a wall with a hole in it is still one wall.
inline int whole(const Site& s, int k) { return k && s.have[std::size_t(k-1)].from && !hangs(s.have[std::size_t(k-1)]) ? s.have[std::size_t(k-1)].from : k; }
}
/// The skin of all that was laid or dug, in even pieces.
inline std::vector<Patch> skin(const Site& s, const Block& b) {
    const int sheet=b.nx*b.ny, step[3]{1,b.nx,sheet}; std::vector<Patch> all; std::vector<std::uint8_t> had(std::size_t(b.size()),0); const auto air=[&](int i) { const int k=b.s[std::size_t(i)]; return !k || detail::hangs(s.have[std::size_t(k-1)]); };
    const auto shown=[&](int i, int a, int to) { const int g[3]{i%b.nx,i/b.nx%b.ny,i/sheet}, far[3]{b.nx,b.ny,b.nz}; if (air(i) || g[a]+to<0 || g[a]+to>=far[a]) return false; const int j=i+to*step[a]; if (!air(j)) return false; return g[2]>=b.ground || j/sheet<b.ground || int(b.s[std::size_t(i)])!=b.born(g[2]); };      // open ground is nobody's work
    for (int i=0;i<b.size();++i) for (int d=0;d<6;++d) { const int a=d/2, to=d%2 ? 1 : -1; if ((had[std::size_t(i)]>>d&1) || !shown(i,a,to)) continue; Patch p{a,to,detail::whole(s,b.s[std::size_t(i)]),{i}}; had[std::size_t(i)]|=std::uint8_t(1<<d);
        for (std::size_t q=0;q<p.in.size();++q) { const int j=p.in[q], g[3]{j%b.nx,j/b.nx%b.ny,j/sheet}, far[3]{b.nx,b.ny,b.nz}; for (int e=0;e<4;++e) { const int c=(a+1+e/2)%3, by=e%2 ? 1 : -1; if (g[c]+by<0 || g[c]+by>=far[c]) continue; const int n=j+by*step[c]; if ((had[std::size_t(n)]>>d&1) || !shown(n,a,to) || detail::whole(s,b.s[std::size_t(n)])!=p.stuff) continue; had[std::size_t(n)]|=std::uint8_t(1<<d); p.in.push_back(n); } } all.push_back(std::move(p)); }
    return all;
}
/// A piece of a block, as a block of its own.
inline Block part(const Block& b, int x, int y, int z, int X, int Y, int Z) { Block o; o.c=b.c; o.fine=b.fine; o.nx=X-x+1; o.ny=Y-y+1; o.nz=Z-z+1; o.ground=b.ground-z; o.soil=b.soil; o.s.resize(std::size_t(o.size())); for (int k=0;k<o.nz;++k) for (int j=0;j<o.ny;++j) std::copy_n(b.s.begin()+b.at(x,y+j,z+k),o.nx,o.s.begin()+o.at(0,j,k)); return o; }
/// What its unevenness costs them a year. The skin is pulled taut first (src/Taut.h): a stair of cells is the slope or the bow it was meant for, and even.
inline Rough rough(const Site& s, const Block& b) {
    { int lo[3]{b.nx,b.ny,b.nz}, hi[3]{-1,-1,-1}; for (int i=0;i<b.size();++i) { const int g[3]{i%b.nx,i/b.nx%b.ny,i/(b.nx*b.ny)}; if (int(b.s[std::size_t(i)])!=b.born(g[2])) for (int k=0;k<3;++k) { lo[k]=std::min(lo[k],g[k]); hi[k]=std::max(hi[k],g[k]); } } if (hi[0]<0) return {};
      const int far[3]{b.nx,b.ny,b.nz}; int all=1; for (int k=0;k<3;++k) { lo[k]=std::max(0,lo[k]-2); hi[k]=std::min(far[k]-1,hi[k]+2); all*=hi[k]-lo[k]+1; } if (all<b.size()*9/10) return rough(s,part(b,lo[0],lo[1],lo[2],hi[0],hi[1],hi[2])); }      // the rest is ground and air
    namespace taut=::genesis::world::taut; Rough o; const int sheet=b.nx*b.ny; const double c=b.c; const auto air=[&](int x, int y, int z) { if (x<0 || y<0 || z<0 || x>=b.nx || y>=b.ny || z>=b.nz) return z>=b.ground; const int k=b.s[std::size_t(b.at(x,y,z))]; return !k || detail::hangs(s.have[std::size_t(k-1)]); };
    static thread_local std::vector<char> full; full.resize(std::size_t(b.size())); for (int i=0;i<b.size();++i) full[std::size_t(i)]=!air(i%b.nx,i/b.nx%b.ny,i/sheet); const auto t_=taut::skin(b.nx,b.ny,b.nz,full,1,[&](const taut::Side& f) { const int z=f.at[2]+(f.axis==2 ? f.to : 0); return f.at[2]>=b.ground || z<b.ground || int(b.s[std::size_t(b.at(f.at[0],f.at[1],f.at[2]))])!=b.born(f.at[2]); },40);      // open ground is nobody's work
    const std::size_t n=t_.side.size(); static thread_local std::vector<taut::P> way; way.resize(n); for (std::size_t i=0;i<n;++i) { const auto& f=t_.side[i]; const auto &A=t_.p[f.v[0]], &B=t_.p[f.v[1]], &C=t_.p[f.v[2]], &D=t_.p[f.v[3]]; const double x=C.x-A.x, y=C.y-A.y, z=C.z-A.z, u=D.x-B.x, v=D.y-B.y, w=D.z-B.z; taut::P q{(y*w-z*v)*f.to,(z*u-x*w)*f.to,(x*v-y*u)*f.to}; const double l=std::max(std::sqrt(q.x*q.x+q.y*q.y+q.z*q.z),1e-9); way[i]={q.x/l,q.y/l,q.z/l}; }
    // Every line where two faces meet: how sharply, how long, whether the rain gets there. Pieces that go over into one another without an edge are one piece of work.
    static thread_local std::vector<int> top; top.assign(std::size_t(sheet),b.nz); for (int k=0;k<sheet;++k) { int z=b.nz; while (z>0 && air(k%b.nx,k/b.nx,z-1)) --z; top[std::size_t(k)]=z; } std::vector<std::uint32_t> piece(n); for (std::size_t i=0;i<n;++i) piece[i]=std::uint32_t(i); const auto root=[&](std::uint32_t i) { while (piece[i]!=i) i=piece[i]=piece[piece[i]]; return i; }; const auto of=[&](const taut::Side& f) { return detail::whole(s,b.s[std::size_t(b.at(f.at[0],f.at[1],f.at[2]))]); };
    static thread_local std::vector<std::array<std::uint32_t,3>> line; line.clear(); for (std::size_t i=0;i<n;++i) for (int e=0;e<4;++e) { const auto u=t_.side[i].v[e], v=t_.side[i].v[(e+1)%4]; line.push_back({std::min(u,v),std::max(u,v),std::uint32_t(i)}); } std::sort(line.begin(),line.end());
    for (std::size_t q=0,e;q<line.size();q=e) { for (e=q+1;e<line.size() && line[e][0]==line[q][0] && line[e][1]==line[q][1];) ++e; if (e-q<2) continue; const auto &A=t_.p[line[q][0]], &B=t_.p[line[q][1]]; const double l=c*std::sqrt((A.x-B.x)*(A.x-B.x)+(A.y-B.y)*(A.y-B.y)+(A.z-B.z)*(A.z-B.z)); const auto& g=t_.where[line[q][0]]; const auto &F=t_.side[line[q][2]], &G=t_.side[line[q+1][2]]; double sharp=2; if (e-q==2) { const auto &x=way[line[q][2]], &y=way[line[q+1][2]]; sharp=1-cells::ramp(.45,.94,x.x*y.x+x.y*y.y+x.z*y.z); }
        if (sharp<.5 && of(F)==of(G)) piece[root(line[q][2])]=root(line[q+1][2]); if (e-q==2 && of(F)!=of(G)) sharp=std::max(sharp,1.); /* where two stuffs meet there is a joint, however even it is */ if (sharp<=0) continue; o.edges+=l*sharp; const int x=std::min(g[0],b.nx-1), y=std::min(g[1],b.ny-1); int high=0; for (int k=0;k<4;++k) high=std::max(high,top[std::size_t(std::max(0,y-(k>>1))*b.nx+std::max(0,x-(k&1)))]); if (g[2]>=b.ground && g[2]>=high) o.wet+=l*sharp; }
    for (std::uint32_t i=0;i<n;++i) o.planes+=root(i)==i;
    // Water stands where a hollow under the sky has a rim all round it.
    { std::vector<char> had(std::size_t(sheet),0); std::vector<int> line; for (int k=0;k<sheet;++k) { if (had[std::size_t(k)] || top[std::size_t(k)]<=b.ground) continue; had[std::size_t(k)]=1; line.assign(1,k); bool runs=false; for (std::size_t q=0;q<line.size();++q) { const int x=line[q]%b.nx, y=line[q]/b.nx; for (int e=0;e<4;++e) { const int X=x+(e==0)-(e==1), Y=y+(e==2)-(e==3); if (X<0 || Y<0 || X>=b.nx || Y>=b.ny) { runs=true; continue; } const int n=Y*b.nx+X; if (top[std::size_t(n)]<top[std::size_t(k)]) runs=true; else if (top[std::size_t(n)]==top[std::size_t(k)] && !had[std::size_t(n)]) { had[std::size_t(n)]=1; line.push_back(n); } } } if (!runs) o.pools+=double(line.size())*c*c; } }
    const auto& t=s.time; const double hand=t.byHand(.7), year=1/std::max(.05,std::min(t.stay,30.))+1/std::max(t.patience,.1); o.hours=hand*((o.planes*kPlane+o.edges*kEdge)*year+(o.wet+4*o.pools)*kWorn*s.place.rainMm/1000*std::min(1.,t.stay)); return o;
}

/// A change from a to b, looked at only where it is, five cells round it: how many hours a year less, about. The skin farther off hardly moves.
inline double nearly(const Site& s, const Block& a, const Block& b) {
    int lo[3]{a.nx,a.ny,a.nz}, hi[3]{-1,-1,-1}, high=a.ground; const int sheet=a.nx*a.ny; for (int i=0;i<a.size();++i) { if (i/sheet>=a.ground && (a.s[std::size_t(i)] || b.s[std::size_t(i)])) high=std::max(high,i/sheet); if (a.s[std::size_t(i)]==b.s[std::size_t(i)]) continue; const int g[3]{i%a.nx,i/a.nx%a.ny,i/sheet}; for (int k=0;k<3;++k) { lo[k]=std::min(lo[k],g[k]); hi[k]=std::max(hi[k],g[k]); } } if (hi[0]<0) return 0;
    const int x=std::max(0,lo[0]-5), y=std::max(0,lo[1]-5), z=std::max(0,lo[2]-5), X=std::min(a.nx-1,hi[0]+5), Y=std::min(a.ny-1,hi[1]+5), Z=std::min(a.nz-1,high+1); return rough(s,part(a,x,y,z,X,Y,Z)).hours-rough(s,part(b,x,y,z,X,Y,Z)).hours;
}

struct Made { Site site; Kept house; Rough before, after; double was=0; int asked=0; };       // was: what it saved before, hours a year
namespace detail {
/// Looks at a change as cheaply as can be: what has been asked is not asked again; warmth begins from that of the house as it is, and only what is worth it is asked
/// whether it stands, from the shifts of the house as it is. Such an answer is nearly right; Truer::sure() asks again.
struct Asker { std::unordered_set<std::uint64_t> had, never; cells::Fields fields, next;
    static std::uint64_t name(const Block& b) { std::uint64_t h=1469598103934665603ull; for (auto k:b.s) h=(h^k)*1099511628211ull; return h; }
    bool fresh(const Block& b) { const auto h=name(b); return !never.count(h) && had.insert(h).second; }
    /// It did not stand after all: not this one again, but what was asked beside it may be asked anew.
    void refuse(const Block& b) { never.insert(name(b)); had.clear(); }
    /// The house as it is, from nothing; or for now, from what is known of it. Then its warmth is worked at until it is still: else every trial that begins from it seems better for that alone.
    Verdict begin(const Site& s, const Block& b, Verdict& still, bool whole=true) { if (whole) fields={}; else { fields.u={}; fields.w={}; } auto v=cells::judge(s,b,fields,whole ? 400 : 150,whole); if (!whole) v.over=cells::detail::stands(s,b,fields,400,v.worst); /* strength is always from nothing: what is kept to fall back on must stand */ still=cells::judge(s,b,fields,whole ? 1600 : 400,false); still.over=v.over; still.worst=v.worst; return v; }
    /// After few steps warmth is still that of the old house in part: what is far too little then is given up, the rest is worked at until it is still.
    static constexpr double slack=.004;
    /// least: net it must have. false: no. What its fields are is in `next` then.
    bool ask(const Site& s, const Block& b, double least, Verdict& v, int& asked) { static thread_local cells::Fields f; f.mean=fields.mean; f.warm=fields.warm; f.sun=fields.sun; f.re=fields.re; f.im=fields.im; ++asked; v=cells::judge(s,b,f,20,false); if (!(v.loose<=0 && v.net>=least-slack*std::fabs(least))) return false; v=cells::judge(s,b,f,50,false); if (!(v.net>=least)) return false;
        f.u=fields.u; f.w=fields.w; v.over=cells::detail::stands(s,b,f,60,v.worst,0); if (!(v.over<=0)) return false; std::swap(next,f); return true; }
};
/// Puts it there: into the ground goes the ground.
inline void put(const Site& s, Block& b, int i, int stuff) { const int z=i/(b.nx*b.ny), x=i%b.nx, y=i/b.nx%b.ny; if (x<1 || y<1 || z<1 || x>b.nx-2 || y>b.ny-2 || z>b.nz-2 || !cells::owns(s,b,x,y)) return; b.s[std::size_t(i)]=std::uint8_t(stuff && z<b.ground ? b.born(z) : stuff==1 || stuff==2 ? 3 : stuff); }
}
/// The same stuff laid thinner, a half and a quarter of a cell. What is thin buckles sooner (as in cells::stuffs()), and a sheet bends as a sheet.
inline int thinner(Site& s, int stuff, double share) {
    const auto m=s.have[std::size_t(stuff-1)]; if (m.own || !m.tight || m.moves || m.from || m.clear || m.fill<.2 || s.have.size()>=250) return 0; if (m.piece[1]>0 && m.piece[1]>m.thick*share*1.05) return 0;       // not thinner than one piece
    auto q=m; const double weak=m.fill>=.6 && m.fill*share<.6 ? share*.5 : share; q.fill*=share; q.thick*=share; q.dense*=share; q.press*=weak; q.pull*=weak; q.stiff*=share; q.cracks*=share; for (std::size_t i=0;i<s.have.size();++i) if (s.have[i].kind==q.kind && s.have[i].tight && !s.have[i].from && std::fabs(s.have[i].thick-q.thick)<1e-6 && std::fabs(s.have[i].dense-q.dense)<1e-6) return int(i)+1; s.have.push_back(q); return int(s.have.size());
}
/// Both, a few questions at a time (a worker of a page can rest between them); what comes out does not depend on how many.
///   truing::Truer t(site,kept); while (!t.step(5)) {}  t.made();
/// Even: every piece of the skin is moved out or in by a cell, or becomes what is about it, the small ones first; strips, tops and layers are made like their neighbours.
/// Each stays so if that is cheaper with the unevenness counted. Round after round, until two running leave the house as uneven as it was but for what nobody would notice. Thin: every wall and roof that is one cell through, as a whole, as long as it stands and saves more labour than it loses warmth.
class Truer {
public:
    Truer(const Site& s, const Kept& k, int budget=2500) : budget_(budget) { auto& m=m_; m.site=s; m.house=k; m.was=k.verdict.net; m.before=m.after=now_=rough(s,k.block); if (k.verdict.net<=0) { stage_=3; return; } least_=k.verdict.net*(1-kAlike); { const auto& t=s.time; plane_=t.byHand(.7)*kPlane*(1/std::max(.05,std::min(t.stay,30.))+1/std::max(t.patience,.1)); } worth_=kAlike*k.verdict.net/std::max(now_.hours,1.); /* all that is uneven together is worth what nobody would miss */ plain_=k.verdict; asker_.begin(s,k.block,m.house.verdict); taken_.push_back({k.block,m.house.verdict,now_}); last_=now_.hours; sort(); }
    /// n questions more; true when all is done.
    bool step(int n) { const int until=m_.asked+std::max(n,1); while (stage_<3 && m_.asked<until) stage_ ? thin() : even(); return stage_>=3; }
    bool done() const { return stage_>=3; }
    const Made& made() const { return m_; }
private:
    Made m_; Rough now_; detail::Asker asker_; std::vector<Patch> all_; std::vector<char> had_; std::size_t at_=0; int budget_, stage_=0, round_=0, quiet_=0; bool any_=false; Verdict plain_; double last_=0, least_=0, worth_=0, plane_=0; struct { double score=-1e18; Block block; Verdict verdict; Rough rough; cells::Fields fields; } best_;
    struct Stage { Block block; Verdict verdict; Rough rough; }; std::vector<Stage> taken_;      // the last one that was looked at from nothing, and what was taken since
    static bool hangs(const Site& s, int k) { return k && detail::hangs(s.have[std::size_t(k-1)]); }
    void sort() { all_=skin(m_.site,m_.house.block); { // A small lot of one stuff that lies by itself is asked for as a whole.
            const Block& b=m_.house.block; const int sheet=b.nx*b.ny, step[3]{1,b.nx,sheet}; std::vector<char> had(std::size_t(b.size()),0); for (int i=0;i<b.size();++i) { const int stuff=detail::whole(m_.site,b.s[std::size_t(i)]); if (stuff<3 || had[std::size_t(i)]) continue; Patch p{-1,1,stuff,{i}}; had[std::size_t(i)]=1; for (std::size_t q=0;q<p.in.size();++q) { const int j=p.in[q], g[3]{j%b.nx,j/b.nx%b.ny,j/sheet}, far[3]{b.nx,b.ny,b.nz}; for (int e=0;e<6;++e) { const int by=e%2 ? 1 : -1; if (g[e/2]+by<0 || g[e/2]+by>=far[e/2]) continue; const int n=j+by*step[e/2]; if (!had[std::size_t(n)] && detail::whole(m_.site,b.s[std::size_t(n)])==stuff) { had[std::size_t(n)]=1; p.in.push_back(n); } } } if (p.in.size()<=24) all_.push_back(std::move(p)); } } std::stable_sort(all_.begin(),all_.end(),[](const Patch& a, const Patch& b) { return a.in.size()<b.in.size(); });
        // Then what no single plane tells: an upright strip at the rim as the one beside it, the top of a piece of the house as high as it is round about, a whole layer as the next one.
        const Block& b=m_.house.block; const auto top=heights(b); for (int y=1;y<b.ny-1;++y) for (int x=1;x<b.nx-1;++x) for (int e=0;e<4;++e) { const int i=y*b.nx+x, j=i+(e<2 ? 1 : b.nx)*(e%2 ? 1 : -1); bool rim=false; for (int q:{i-1,i+1,i-b.nx,i+b.nx}) rim|=top[std::size_t(q)]<=b.ground; if ((rim || top[std::size_t(i)]<=b.ground) && top[std::size_t(j)]>b.ground) all_.push_back({-2,1,0,{i,j}}); else if (rim && top[std::size_t(i)]>b.ground) all_.push_back({-2,1,0,{i,j}}); }
        std::vector<Patch> large; for (int wide:{b.nx,b.cells(8),b.cells(4)}) for (int y=0;y<std::max(1,b.ny-wide+3);y+=b.cells(3)) for (int x=0;x<std::max(1,b.nx-wide+3);x+=b.cells(3)) large.push_back({-3,1,0,{x,y,wide}}); for (int z=b.ground;z<b.nz-2;++z) for (int to:{1,-1}) if (z+to>=b.ground) large.push_back({-4,to,0,{z}}); all_.insert(all_.end(),large.begin(),large.end()); at_=0; any_=false; }
    static std::vector<int> heights(const Block& b) { const int sheet=b.nx*b.ny; std::vector<int> top(std::size_t(sheet),b.ground); for (int k=0;k<sheet;++k) for (int z=b.nz-1;z>=b.ground;--z) if (b.s[std::size_t(z*sheet+k)]) { top[std::size_t(k)]=z+1; break; } return top; }
    void reshape(const Patch& p) {
        const auto& s=m_.site; const Block& was=m_.house.block; const int sheet=was.nx*was.ny; Block b=was;
        if (p.axis==-2) { for (int z=b.ground;z<b.nz;++z) detail::put(s,b,z*sheet+p.in[0],was.s[std::size_t(z*sheet+p.in[1])]); }
        else if (p.axis==-4) { const int z=p.in[0]; for (int k=0;k<sheet;++k) detail::put(s,b,(z+p.to)*sheet+k,was.s[std::size_t(z*sheet+k)]); }
        else { const auto top=heights(was); for (int y=std::max(1,p.in[1]);y<std::min(b.ny-1,p.in[1]+p.in[2]);++y) for (int x=std::max(1,p.in[0]);x<std::min(b.nx-1,p.in[0]+p.in[2]);++x) { const int k=y*b.nx+x, h=top[std::size_t(k)]; if (h<=b.ground) continue; std::array<int,9> n{}; int c=0; for (int e=0;e<9;++e) if (const int q=top[std::size_t(k+(e%3-1)+(e/3-1)*b.nx)];q>b.ground) n[std::size_t(c++)]=q; std::sort(n.begin(),n.begin()+c); const int to=n[std::size_t(c/2)], stuff=was.s[std::size_t((h-1)*sheet+k)]; if (to>h) for (int z=h;z<to;++z) detail::put(s,b,z*sheet+k,stuff); else if (to<h) { for (int z=to;z<h;++z) detail::put(s,b,z*sheet+k,0); if (!b.s[std::size_t((to-1)*sheet+k)]) detail::put(s,b,(to-1)*sheet+k,stuff); } } }
        tries(std::move(b)); pick();
    }
    /// Asks from nothing about what was taken; what does not stand after all, or pays less, is given back. Every sixteen from what is known of it, and at the end from nothing.
    void took() { taken_.push_back({m_.house.block,m_.house.verdict,now_}); if (taken_.size()>16) sure(false); }
    /// false: something was given back.
    bool sure(bool whole) {
        bool all=true; auto& k=m_.house; while (true) { auto& last=taken_.back(); k.block=last.block; now_=last.rough; const auto v=asker_.begin(m_.site,k.block,k.verdict,whole); if (taken_.size()==1 || (v.over<=0 && v.loose<=0 && v.net>=least_)) { plain_=v; break; } asker_.refuse(last.block); taken_.pop_back(); any_=true; quiet_=-1; all=false; } Stage kept{k.block,k.verdict,now_}; taken_.clear(); taken_.push_back(std::move(kept)); return all;
    }
    void finish() { sure(true); m_.house.verdict=plain_; m_.after=rough(m_.site,m_.house.block); m_.house.tried+=m_.asked; stage_=3; }
    /// Whether it would do, and how much better it is; the best of what was tried for one piece is taken by pick(). Nothing may get less even.
    void tries(Block&& b) { const auto& k=m_.house; if (b.s==k.block.s || !asker_.fresh(b)) return; if (nearly(m_.site,k.block,b)<-plane_) return; const Rough r=rough(m_.site,b); const double less=now_.hours-r.hours; if (less<0) return; Verdict v; if (!asker_.ask(m_.site,b,std::max(least_,std::max(k.verdict.net,best_.score)-less*(1+worth_)+1e-6),v,m_.asked)) return; best_.score=v.net+less*(1+worth_); best_.block=std::move(b); best_.verdict=v; best_.rough=r; std::swap(best_.fields,asker_.next); }
    void pick() { if (best_.block.s.empty()) return; m_.house.block=std::move(best_.block); m_.house.verdict=best_.verdict; now_=best_.rough; std::swap(asker_.fields,best_.fields); best_.score=-1e18; best_.block.s.clear(); any_=true; took(); }
    void even() {
        if (at_>=all_.size() || m_.asked>=budget_) { const bool on=any_ && (quiet_=last_-now_.hours>kAlike*last_ ? 0 : quiet_+1)<2; if (++round_<12 && m_.asked<budget_ && (on || !sure(false))) { last_=now_.hours; sort(); } else { sure(false); stage_=1; at_=0; had_.assign(std::size_t(m_.house.block.size()),0); } return; }
        const auto& s=m_.site; auto& k=m_.house; const Patch p=all_[at_++];
        if (p.axis<-1) { reshape(p); return; }
        if (p.axis<0) { Block b=k.block; for (int i:p.in) if (detail::whole(s,b.s[std::size_t(i)])==p.stuff) detail::put(s,b,i,0); tries(std::move(b)); pick(); return; } const int step[3]{1,k.block.nx,k.block.nx*k.block.ny}, d=p.to*step[p.axis]; for (int i:p.in) if (!k.block.s[std::size_t(i)] || (k.block.s[std::size_t(i+d)] && !hangs(s,k.block.s[std::size_t(i+d)]))) return;      // it is no longer there
        { Block b=k.block; for (int i:p.in) detail::put(s,b,i,0); tries(std::move(b)); } { Block b=k.block; for (int i:p.in) detail::put(s,b,i+d,p.stuff); tries(std::move(b)); }
        int about=0, most=0; std::array<int,256> n{}; for (int i:p.in) for (int e=0;e<4;++e) { const int q=detail::whole(s,k.block.s[std::size_t(i+(e%2 ? 1 : -1)*step[(p.axis+1+e/2)%3])]); if (q>2 && q!=p.stuff && ++n[std::size_t(q)]>most) { most=n[std::size_t(q)]; about=q; } } if (about) { Block b=k.block; for (int i:p.in) detail::put(s,b,i,about); tries(std::move(b)); } pick();
    }
    void thin() {
        auto& k=m_.house; const Block& b=k.block; if (at_>=std::size_t(b.size())) { if (stage_==1) { stage_=2; at_=0; had_.assign(std::size_t(b.size()),0); } else finish(); return; }
        const int i=int(at_++), sheet=b.nx*b.ny, step[3]{1,b.nx,sheet}, stuff=b.s[std::size_t(i)]; if (had_[std::size_t(i)] || stuff<3 || i/sheet<b.ground) return;
        const auto across=[&](int j) { const int g[3]{j%b.nx,j/b.nx%b.ny,j/sheet}, far[3]{b.nx,b.ny,b.nz}; for (int a=0;a<3;++a) if (g[a]>0 && g[a]+1<far[a] && !b.s[std::size_t(j-step[a])] && !b.s[std::size_t(j+step[a])]) return a; return -1; }; const int a=across(i); if (a<0) return;
        std::vector<int> line{i}; had_[std::size_t(i)]=1; for (std::size_t q=0;q<line.size();++q) { const int j=line[q], g[3]{j%b.nx,j/b.nx%b.ny,j/sheet}, far[3]{b.nx,b.ny,b.nz}; for (int e=0;e<4;++e) { const int c=(a+1+e/2)%3, by=e%2 ? 1 : -1; if (g[c]+by<0 || g[c]+by>=far[c]) continue; const int n=j+by*step[c]; if (!had_[std::size_t(n)] && b.s[std::size_t(n)]==stuff && across(n)==a) { had_[std::size_t(n)]=1; line.push_back(n); } } }
        if (line.size()<4) return; const int to=thinner(m_.site,stuff,.5); if (!to) return; Block t=b; for (int j:line) t.s[std::size_t(j)]=std::uint8_t(to); Verdict v; if (asker_.ask(m_.site,t,k.verdict.net+1e-6,v,m_.asked)) { k.block=std::move(t); k.verdict=v; std::swap(asker_.fields,asker_.next); now_=rough(m_.site,k.block); took(); }
    }
};
inline Made made(const Site& s, const Kept& k, int budget=2500) { Truer t(s,k,budget); while (!t.step(1000)) {} return t.made(); }
} // namespace aiverse::genesis::truing
