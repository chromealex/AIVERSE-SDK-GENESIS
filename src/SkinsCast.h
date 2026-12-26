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
inline gm::Raised raised(const shells::Form& f_, double cell=.07) {
    const auto f=open(f_); double thin=1; for (const auto& q:f.plan.shoots) thin=std::min({thin,q.thick,q.thin}); auto o=raised([&](double x, double y, double z, std::uint8_t& s) { cells::Kind k; const double d=f.at(x,y,z,k); s=std::uint8_t(int(k)+1); return d; },[&](double x, double y, double z) { return f.room(x,y,z); },f.box,thin,cell);
    const double X=(f.box[0]+f.box[3])/2, Y=(f.box[1]+f.box[4])/2, more=std::max(0.,(1.5*cell-thin)/2); for (std::size_t g=0;g<f.plan.gaps.size();++g) { const auto& a=f.plan.gaps[g]; const int hung=f_.plan.gaps[g].in; const auto& c=f.cuts[g]; const auto s=f.skin(a.of,a.yaw,f.gapZ[g]); if (s.found) o.skin.ways.push_back({{float(s.x-X),float(s.y-Y),float(a.up<0 ? s.z-.9*a.high : s.z)},{float(dmath::cos(a.yaw)),float(dmath::sin(a.yaw)),0},float(2*std::max(.03,a.r-more)),std::uint8_t(int(a.up>=0)|(hung>0 ? (int(f.site->have[std::size_t(hung-1)].kind)+1)<<1 : 0)),{float(c.x-X),float(c.y-Y),float(c.z)},{float(c.nx),float(c.ny),float(c.nz)},float(std::max(.03,a.high-more))}); }
    return o;
}
/// The share of the skin where the net lies off what it was cast from: there the distance jumps, at rims like those of plates, and the skin looks torn; the edges of its gaps are not asked, a lip lies on them. Before slim().
inline double torn(const shells::Form& f_, const gm::Raised& r, double cell=.07) {
    const auto f=open(f_); double thin=1; for (const auto& q:f.plan.shoots) thin=std::min({thin,q.thick,q.thin}); const double more=std::max(0.,(1.5*cell-thin)/2), X=(f.box[0]+f.box[3])/2, Y=(f.box[1]+f.box[4])/2; std::size_t bad=0, all=0; for (std::size_t i=0;i<r.skin.p.size();i+=5) { const auto& p=r.skin.p[i]; if (p[2]<0) continue; bool edge=false; for (std::size_t g=0;g<f.plan.gaps.size();++g) edge=edge || std::fabs(f.cut(g,p[0]+X,p[1]+Y,p[2]))<2*cell; if (edge) continue; cells::Kind k; ++all; bad+=std::fabs(f.at(p[0]+X,p[1]+Y,p[2],k)-more)>.6*cell; } return all ? double(bad)/double(all) : 1;
}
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
