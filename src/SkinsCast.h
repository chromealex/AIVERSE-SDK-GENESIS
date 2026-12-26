#pragma once
// Houses of one skin (src/Shells.h) and those that grow, freeze or are spun (src/Bred.h) for a scene: the same closed skin as that of src/HollowsCast.h.
//   auto r=skins::raised(shells::Form(a.fine.site,a.fine.kept.plan)); auto r=skins::raised(bred::Found); auto m=skins::ground(box,seed);       // m.write(o); r.write(o): a file world_found reads
// A skin thinner than what a net of `cell` can show is drawn as thick as that; nothing else of it is changed.
#include "Bred.h"
#include "Raised.h"
#include "Shells.h"

namespace aiverse::genesis::skins {
namespace gm=::genesis::world::mass;
/// at: the distance and the stuff there; room: below 0 in the free space; thin: metres of the thinnest wall.
template <class At, class Room> inline gm::Raised raised(At&& at, Room&& room, std::array<double,6> box, double thin, double cell) {
    const double X=(box[0]+box[3])/2, Y=(box[1]+box[4])/2, more=std::max(0.,(1.5*cell-thin)/2); for (int i=0;i<3;++i) { box[std::size_t(i)]-=more+.02; box[std::size_t(i+3)]+=more+.02; } box[2]=std::min(box[2],-.9);      // deep enough for land that falls away under it
    gm::Raised o; o.skin=gm::cast([&](double x, double y, double z, std::uint8_t& s) { return at(x,y,z,s)-more; },[&](double x, double y, double z) { return room(x,y,z); },box,cell); for (auto& p:o.skin.p) { p[0]-=float(X); p[1]-=float(Y); } return o;
}
/// The same with nothing in its gaps: what closes them is hung there by the scene (examples/world/AbodeGaps.h), and `ways` say what it is.
inline shells::Form open(const shells::Form& f) { auto o=f; for (auto& g:o.plan.gaps) g.in=0; return o; }
/// The same skin without tears. Where the line of a shoot bends or widens sharply its outside jumps from one place to the next and the hollow behind it, laid out by itself, can come through the wall.
/// So the hollow keeps off everything that is outside: `deep` is how far a place lies under the outside, never growing faster than one goes in; where that is less than most of a wall, there is wall. Mouths and gaps stay open.
struct Sealed {
    shells::Form f; double step=.1, more=0, thin=1; int n[3]{}; std::vector<float> deep;
    Sealed(const shells::Form& of, double cell) : f(open(of)), step(1.5*cell) {
        for (const auto& q:f.plan.shoots) thin=std::min({thin,q.thick,q.thin}); more=std::max(0.,(1.5*cell-thin)/2); for (int a=0;a<3;++a) n[a]=int((f.box[std::size_t(a+3)]-f.box[std::size_t(a)]+.8)/step)+2; deep.assign(std::size_t(n[0])*std::size_t(n[1])*std::size_t(n[2]),1e3f);
        for (int k=0;k<n[2];++k) for (int j=0;j<n[1];++j) for (int i=0;i<n[0];++i) { double out=1e9, in=1e9, least=1e9, u=0; for (int l=0;l<int(f.line.size());++l) { const auto q=f.near(l,f.box[0]-.4+i*step,f.box[1]-.4+j*step,f.box[2]-.4+k*step); out=shells::Form::join(out,q.out,f.soft); in=shells::Form::join(in,q.in,f.soft); if (const double d=std::max(q.out,-q.in);d<least) { least=d; u=q.u; } } if (!(out>0 && in<0 && u>.9)) deep[id(i,j,k)]=float(-out); }
        for (int turn=0;turn<2;++turn) for (int way=0;way<2;++way) for (int c=0;c<n[2];++c) for (int b=0;b<n[1];++b) for (int a=0;a<n[0];++a) { const int i=way ? n[0]-1-a : a, j=way ? n[1]-1-b : b, k=way ? n[2]-1-c : c, go=way ? 1 : -1; float& at=deep[id(i,j,k)]; for (int e=1;e<27;++e) { const int x=e%3-1, y=e/3%3-1, z=e/9-1; if (z>0 || (!z && (y>0 || (!y && x>=0)))) continue; const int I=i-x*go, J=j-y*go, K=k-z*go; if (I<0 || J<0 || K<0 || I>=n[0] || J>=n[1] || K>=n[2]) continue; at=std::min(at,deep[id(I,J,K)]+float(step*std::sqrt(double(x*x+y*y+z*z)))); } }
    }
    std::size_t id(int i, int j, int k) const { return (std::size_t(k)*std::size_t(n[1])+std::size_t(j))*std::size_t(n[0])+std::size_t(i); }
    double under(double x, double y, double z) const { const double p[3]{(x-f.box[0]+.4)/step,(y-f.box[1]+.4)/step,(z-f.box[2]+.4)/step}; int g[3]; double t[3]; for (int a=0;a<3;++a) { if (p[a]<0 || p[a]>=n[a]-1) return 1e3; g[a]=int(p[a]); t[a]=p[a]-g[a]; } double o=0; for (int e=0;e<8;++e) o+=((e&1) ? t[0] : 1-t[0])*((e&2) ? t[1] : 1-t[1])*((e&4) ? t[2] : 1-t[2])*deep[id(g[0]+(e&1),g[1]+(e>>1&1),g[2]+(e>>2))]; return o; }
    double at(double x, double y, double z, cells::Kind& k) const { const double d=f.at(x,y,z,k); if (d<=0) return d; double wall=under(x,y,z); if (wall<0) return d; wall-=.6*thin; if (wall>=d || f.room(x,y,z)>=0) return d; for (std::size_t g=0;g<f.plan.gaps.size();++g) wall=std::max(wall,-f.cut(g,x,y,z)); return std::min(d,wall); }
};
inline gm::Raised raised(const shells::Form& f_, const Sealed& whole, double cell) {
    const auto& f=whole.f; auto o=raised([&](double x, double y, double z, std::uint8_t& s) { cells::Kind k; const double d=whole.at(x,y,z,k); s=std::uint8_t(int(k)+1); return d; },[&](double x, double y, double z) { return f.room(x,y,z); },f.box,whole.thin,cell);
    const double X=(f.box[0]+f.box[3])/2, Y=(f.box[1]+f.box[4])/2, more=whole.more; for (std::size_t g=0;g<f.plan.gaps.size();++g) { const auto& a=f.plan.gaps[g]; const int hung=f_.plan.gaps[g].in; const auto& c=f.cuts[g]; const auto s=f.skin(a.of,a.yaw,f.gapZ[g]); if (s.found) o.skin.ways.push_back({{float(s.x-X),float(s.y-Y),float(a.up<0 ? s.z-.9*a.high : s.z)},{float(dmath::cos(a.yaw)),float(dmath::sin(a.yaw)),0},float(2*std::max(.03,a.r-more)),std::uint8_t(int(a.up>=0)|(hung>0 ? (int(f.site->have[std::size_t(hung-1)].kind)+1)<<1 : 0)),{float(c.x-X),float(c.y-Y),float(c.z)},{float(c.nx),float(c.ny),float(c.nz)},float(std::max(.03,a.high-more))}); }
    return o;
}
inline gm::Raised raised(const shells::Form& f, double cell=.07) { return raised(f,Sealed(f,cell),cell); }
/// The share of the skin where the net lies off what it was cast from: there the distance jumps, at rims like those of plates, and the skin looks torn; the edges of its gaps are not asked, a lip lies on them. Before slim().
inline double torn(const Sealed& whole, const gm::Raised& r, double cell=.07) {
    const auto& f=whole.f; const double more=whole.more, X=(f.box[0]+f.box[3])/2, Y=(f.box[1]+f.box[4])/2; std::size_t bad=0, all=0; for (std::size_t i=0;i<r.skin.p.size();i+=5) { const auto& p=r.skin.p[i]; if (p[2]<0) continue; bool edge=false; for (std::size_t g=0;g<f.plan.gaps.size();++g) edge=edge || std::fabs(f.cut(g,p[0]+X,p[1]+Y,p[2]))<2*cell; if (edge) continue; cells::Kind k; ++all; bad+=std::fabs(whole.at(p[0]+X,p[1]+Y,p[2],k)-more)>.6*cell; } return all ? double(bad)/double(all) : 1;
}
inline double torn(const shells::Form& f, const gm::Raised& r, double cell=.07) { return torn(Sealed(f,cell),r,cell); }
inline std::array<double,6> box(const bred::House& h) {
    double r=h.s.brim.r, high=h.s.brim.z; for (const auto& l:h.s.lobes) { double w=0; for (double q:l.r) w=std::max(w,q); const double t=l.high+l.deep; r=std::max(r,std::hypot(l.x,l.y)+std::hypot(l.leanX,l.leanY)*t+w); high=std::max(high,l.high); } if (h.s.coil.mouth>0) { const auto& c=h.s.coil; r=std::max(r,(c.far+1)*c.mouth); high=std::max(high,2*c.mouth+c.climb*c.mouth); } r+=.4; return {-r,-r,-.35,r,r,high+.5};
}
inline gm::Raised raised(const bred::Found& f, double cell=.07) {
    const auto& h=f.house; const auto stuff=std::uint8_t(int(f.way.kind)+1); auto o=raised([&](double x, double y, double z, std::uint8_t& s) { s=stuff; return h.at(x,y,std::max(z,0.)); },[&](double x, double y, double z) { return h.hull(x,y,z)+h.s.thick; },box(h),h.s.thick,cell);
    for (const auto& q:h.s.holes) { const double r=h.reach(q.way); o.skin.ways.push_back({{float(r*dmath::cos(q.way)),float(r*dmath::sin(q.way)),float(q.foot ? 0 : q.z)},{float(dmath::cos(q.way)),float(dmath::sin(q.way)),0},float(q.wide),std::uint8_t(!q.foot),{float(r*dmath::cos(q.way)),float(r*dmath::sin(q.way)),float(q.z)},{float(dmath::cos(q.way)),float(dmath::sin(q.way)),0},float(q.high*.5)}); } return o;
}
/// What its walls are laid of, for a scene to draw: of every kind the first piece the plan has.
inline void laid(gm::Mass& m, const shells::Form& f) { for (const auto& q:f.plan.shoots) for (int k:{q.stuff,q.upper}) if (k>0 && k<=int(f.site->have.size())) { const auto& s=f.site->have[std::size_t(k-1)]; const auto of=std::uint8_t(int(s.kind)+1); if (!(s.piece[0]>0) || m.of(of).along>0) continue; m.pieces.push_back({of,s.piece[0],s.piece[1],s.piece[2],s.piece[3],s.piece[4],std::uint8_t(s.shaped[0]),s.shaped[1],s.shaped[2],s.shaped[3]}); } }
/// Nothing is dug for them.
inline gm::Mass ground(const std::array<double,6>& b, std::uint32_t seed) { gm::Mass m; m.seed=seed; const double e=.5, x=(b[3]-b[0])/2, y=(b[4]-b[1])/2; m.make(e,-x,-y,-e,int(2*x/e)+1,int(2*y/e)+1,int(b[5]/e)+3); return m; }
} // namespace aiverse::genesis::skins
