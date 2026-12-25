#pragma once
// What src/Spire.h has reckoned, as poles and flat sheets for a scene (src/Raised.h): stems level by level with their walls, feet that spread, ways as chords with struts and planks between them, ropes.
// Nothing is made nicer: every measure is one the reckoning gave. What hangs on the stems is not drawn here; whoever knows the dwellings puts them at the same heights.
//
//   auto r=spire::shape(stand,spots); r.write(bytes);      // or spire::shape(group,hangs): four of a stand of alike ones
#include "Raised.h"
#include "Spire.h"

namespace aiverse::genesis::spire {
namespace detail {
using Raised=::genesis::world::mass::Raised; using Point=::genesis::world::mass::Point;
inline std::uint8_t made(Fabric f) { return std::uint8_t(shelter::kKind[std::size_t(f)]+1); }
/// One height of a round wall, of flat staves: radii outside and wall below and above.
inline void staves(Raised& r, double x, double y, double z0, double z1, double r0, double w0, double r1, double w1, int sides, Fabric f, int laid) {
    if (z1-z0<1e-4) return; const double full=std::sqrt(2*kPi/sides/dmath::sin(2*kPi/sides)); r0*=full; r1*=full;      // as much matter in it as in a round one
    w0=std::min(w0,r0*.995); w1=std::min(w1,r1*.995); const auto at=[&](double R, int i, double z) { const double a=2*kPi*i/sides; return Point{float(x+R*dmath::cos(a)),float(y+R*dmath::sin(a)),float(z)}; };
    for (int i=0;i<sides;++i) { ::genesis::world::mass::Leaf l; l.rim={at(r0-w0,i,z0),at(r0-w0,i+1,z0),at(r1-w1,i+1,z1),at(r1-w1,i,z1)}; l.cap={at(r0,i,z0),at(r0,i+1,z0),at(r1,i+1,z1),at(r1,i,z1)}; const double a=2*kPi*(i+.5)/sides, c=dmath::cos(kPi/sides), run=(r0-r1)*c, rise=z1-z0, L=std::sqrt(run*run+rise*rise); l.out={float(dmath::cos(a)*rise/L),float(dmath::sin(a)*rise/L),float(run/L)}; l.up={float(-dmath::cos(a)*run/L),float(-dmath::sin(a)*run/L),float(rise/L)}; l.thick=float(std::max(.5*(w0+w1),1e-3)); l.stuff=made(f); l.laid=std::uint16_t(laid); r.leaves.push_back(std::move(l)); }
}
inline void stick(Raised& r, Vec a, Vec b, double R, Fabric f, int laid) { r.poles.push_back({{float(a.x),float(a.y),float(a.z)},{float(b.x),float(b.y),float(b.z)},float(std::max(R,.004)),0,made(f),std::uint16_t(laid)}); }
inline void stem(Raised& r, double x, double y, const Spire& o, int sides) { if (!o.stands()) return; if (o.foot>0) { const double low=o.at[0].r, in=std::max(low-o.at[0].wall,.0); staves(r,x,y,-o.deep,0,o.foot,o.foot-in,o.foot,o.foot-in,sides,o.footed,0); if (o.foot>low*1.02) staves(r,x,y,0,std::min(o.flare,o.high*.2),o.foot,o.foot-low*.995,low*1.01,low*.015,sides,o.footed,0); } for (int l=0;l<kLevels;++l) { const auto &a=o.at[std::size_t(l)], &b=o.at[std::size_t(l+1)]; staves(r,x,y,a.z,b.z,a.r,a.wall,b.r,b.wall,sides,o.stuff,l+1); } }
/// A way: people walk on planks between two pairs of chords, struts to and fro between those above and below.
inline void across(Raised& r, const Bond& b, Vec a, Vec c, double dense) { const double L=std::sqrt(dot({c.x-a.x,c.y-a.y,c.z-a.z},{c.x-a.x,c.y-a.y,c.z-a.z})); if (L<.1) return; const Vec e{(c.x-a.x)/L,(c.y-a.y)/L,(c.z-a.z)/L}; const double h=std::sqrt(e.x*e.x+e.y*e.y); const Vec side{-e.y/h,e.x/h,0}; const int bays=std::max(1,int(L/std::max(b.deep,.5)+.5)); const double w=b.wide*.5; const auto at=[&](double t, double s, double down) { return Vec{a.x+e.x*L*t+side.x*s,a.y+e.y*L*t+side.y*s,a.z+e.z*L*t-down}; };
    // What it weighs: half in the chords, a quarter in struts, a quarter in the planks.
    const double chord=std::sqrt(b.kg*.5/dense/(4*L)/kPi), span=std::sqrt(L/bays*L/bays+b.deep*b.deep), strut=std::sqrt(b.kg*.25/dense/(2*bays*span)/kPi), plank=b.kg*.25/dense/(L*b.wide);
    for (double s:{-w,w}) { stick(r,at(0,s,0),at(1,s,0),chord,b.stuff,kLevels+1); stick(r,at(0,s,b.deep),at(1,s,b.deep),chord,b.stuff,kLevels+1); for (int i=0;i<bays;++i) stick(r,at(double(i)/bays,s,i%2 ? b.deep : 0),at(double(i+1)/bays,s,i%2 ? 0 : b.deep),strut,b.stuff,kLevels+1); }
    ::genesis::world::mass::Leaf l; for (const auto& [t,s]:{std::pair{0.,-w},std::pair{1.,-w},std::pair{1.,w},std::pair{0.,w}}) { const Vec v=at(t,s,-chord); l.rim.push_back({float(v.x),float(v.y),float(v.z)}); } const Vec up=cross(e,side); l.out={float(up.x),float(up.y),float(up.z)}; l.up={float(side.x),float(side.y),0}; l.thick=float(std::max(plank,.005)); l.stuff=made(b.stuff); l.laid=kLevels+2; r.leaves.push_back(std::move(l)); }
inline Raised drawn(const std::vector<Spire>& all, const std::vector<Bond>& bonds, const std::vector<Spot>& spots, int sides) {
    Raised r; for (std::size_t i=0;i<all.size();++i) stem(r,spots[i].x,spots[i].y,all[i],sides);
    for (const auto& b:bonds) { const auto &p=spots[std::size_t(b.a)], &q=spots[std::size_t(b.b)]; const double x=q.x-p.x, y=q.y-p.y, d=std::sqrt(x*x+y*y); if (b.how==Tie::Grown || d<=0) continue; const double ra=all[std::size_t(b.a)].r(b.z), rb=b.how==Tie::Rope ? 0 : all[std::size_t(b.b)].r(b.low); if (d<=ra+rb) continue; const Vec a{p.x+x/d*ra,p.y+y/d*ra,b.z}, c{q.x-x/d*rb,q.y-y/d*rb,b.low}; const double dense=shelter::matter(int(b.stuff)).dense;
        if (b.how==Tie::Rope) stick(r,a,c,b.deep*.5,b.stuff,kLevels+3); else if (b.how==Tie::Way) across(r,b,a,c,dense); else { const double half=std::sqrt(b.kg/dense/d/kPi); stick(r,{a.x,a.y,-half},{c.x,c.y,-half},half,b.stuff,0); } }
    return r; }
}
/// sides: staves around; far off fewer do.
inline ::genesis::world::mass::Raised shape(const Stand& a, const std::vector<Spot>& spots, int sides=16) { return a.all.size()==spots.size() ? detail::drawn(a.all,a.bonds,spots,sides) : ::genesis::world::mass::Raised{}; }
inline ::genesis::world::mass::Raised shape(const Group& g, const std::vector<Load>& hangs, int sides=16) { const double d=g.ties.apartM; const std::vector<Spot> at{{0,0,g.one.high,hangs},{d,0,g.one.high,hangs},{0,d,g.one.high,hangs},{d,d,g.one.high,hangs}}; return detail::drawn(std::vector<Spire>(4,g.one),g.bonds,at,sides); }
} // namespace aiverse::genesis::spire
