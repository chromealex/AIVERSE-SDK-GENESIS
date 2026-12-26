#pragma once
// The ground under what a people built of matter (src/Mass.h): opened where they took soil out, level round it (docs/digging.md). From a block of cells to a work of
// planet/Delve.h. For the worker, which has the whole ground. No renderer.
//   opening(mass)                        what it asks of the ground: how large, how deep, where; at, heading and level are the caller's
//   openings(surface, town, year)        all of them in a town that has any (abode::Town::works and masses)
#include "../../src/Mass.h"
#include "../planet/Delve.h"

namespace genesis::world {

/// A column is open where the cell right under the ground is empty and marked: a crust or unmarked air leaves the land as it is, and so does a hollow with whole ground over it,
/// which only its own surface can show. The hole is a little wider and half a cell deeper than that, so the land lies behind the walls and the floor that the building shows itself; wider than the thinnest wall, two cells, and one would see under the land.
inline planet::Work opening(const mass::Mass& m) {
    planet::Work w; w.kind=planet::Work::Found; w.seed=m.seed; w.way=0; w.deep=0; const double d=m.cell, L=m.nx*d, W=m.ny*d; w.along=std::max(std::fabs(m.x0),std::fabs(m.x0+L)); w.across=std::max(std::fabs(m.y0),std::fabs(m.y0+W)); w.grid=std::max(d,2.02*(std::max(w.along,w.across)+d)/planet::Work::kGrid); if (!(m.z0<-d*.5)) return w;
    const int top=int(std::floor((-.02-m.z0)/d)); std::vector<double> deep(std::size_t(m.nx)*std::size_t(m.ny),0); const auto air=[&](int i, int j, int k) { const auto c=m.get(i,j,k); return c.stuff==mass::kNothing && c.fill>0 && m.in(i,j,k); };
    for (int j=0;j<m.ny;++j) for (int i=0;i<m.nx;++i) { int k=top; while (air(i,j,k)) --k; if (k<top) { const double v=-(m.z0+(k+1)*d)+.5*d; deep[std::size_t(j*m.nx+i)]=v; w.deep=std::max(w.deep,v); } } if (w.deep<=0) return w;
    constexpr int n=planet::Work::kGrid; for (int b=0;b<n;++b) for (int a=0;a<n;++a) { const double x=(a+.5-n*.5)*w.grid, y=(b+.5-n*.5)*w.grid, r=.5*w.grid+d*.4; double most=0; const int i0=std::max(0,int(std::floor((x-r-m.x0)/d))), i1=std::min(m.nx-1,int(std::floor((x+r-m.x0)/d))), j0=std::max(0,int(std::floor((y-r-m.y0)/d))), j1=std::min(m.ny-1,int(std::floor((y+r-m.y0)/d))); for (int j=j0;j<=j1;++j) for (int i=i0;i<=i1;++i) most=std::max(most,deep[std::size_t(j*m.nx+i)]); w.dug[std::size_t(b*n+a)]=std::uint8_t(std::lround(255*most/w.deep)); }
    return w;
}
/// Whether another house stands on the place of this one; a town that does not know of such has none.
template<class Town> bool gone(const Town& town, std::size_t own, double year) { if constexpr (requires { buried(town,own,year); }) return buried(town,own,year); else return false; }
/// Whether the house of this mass hangs over the ground; a town that knows of no such has none.
template<class Town> bool hanging(const Town& town, std::size_t mass) { if constexpr (requires { hung(town,mass); }) return hung(town,mass).floor>0; else return false; }
/// surface: the land as it was before anybody dug. Those that are gone leave a hollow that fills with the years.
template<class Town> std::vector<planet::Work> openings(const planet::Surface& surface, const Town& town, double year) {
    std::vector<planet::Work> o; const double R=surface.radius(); const planet::Vec up=town.up, x=planet::normalize(planet::cross(std::fabs(up.y)<.9999 ? planet::Vec{0,1,0} : planet::Vec{1,0,0},up)), y=planet::cross(up,x);
    std::vector<planet::Work> kinds; for (std::size_t i=0;i<town.masses.size();++i) { const auto& m=town.masses[i]; kinds.push_back(m.good() && !hanging(town,i) ? opening(m) : planet::Work{}); }      // under a house that hangs the land stays as it was
    for (std::size_t own=0;own<town.works.size();++own) { const auto& q=town.works[own]; if (year<q.from || gone(town,own,year) || q.mass<0 || std::size_t(q.mass)>=kinds.size() || kinds[std::size_t(q.mass)].grid<=0) continue; auto w=kinds[std::size_t(q.mass)]; w.at=planet::normalize(up*R+x*q.x+y*q.y); w.heading=planet::kPi/2-q.turn; w.level=surface.height(w.at,.5); if (year>q.to) w.deep*=std::max(0.,1-(year-q.to)/120); o.push_back(w); }
    return o;
}
} // namespace genesis::world
