#pragma once
// The ground a house leaves its mark on (docs/wear.md): the way from its door to where others walk, and the line where rain falls off its eave. Metres on the plane of the settlement. No renderer.
//   for (const auto& e:entries(town,year,unit)) ...      a trodden line from every door
//   const auto r=rim(town,mass);                          how far out and how high the water falls, by direction; 0: it runs down the wall
#include "AbodePlan.h"
#include "../../src/Wear.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace genesis::world::abode {

struct Entry { std::vector<std::array<double,2>> line; double half=.4, worn=1; };      // half: of its width; worn: 0..1, how bare it is

/// The edge out of which water falls, by direction in the axes of the house: where the wall under it stands back by more than a hand; and the ways in that lead to the ground.
inline Rim rim(const mass::Raised& r) {
    Rim o; const auto& s=r.skin; std::array<float,kEaves> foot{}; const auto way=[](const auto& p) { return std::size_t(int((std::atan2(p[1],p[0])/6.283185307179586+1)*kEaves)%kEaves); };
    for (const auto& p:s.p) { const auto i=way(p); const float far=float(std::hypot(p[0],p[1])); if (p[2]>.9) o.out[i]=std::max(o.out[i],far); else if (p[2]>-.1 && p[2]<.5) foot[i]=std::max(foot[i],far); }
    o.up.fill(1e9f); for (const auto& p:s.p) { const auto i=way(p); if (p[2]>.9 && std::hypot(p[0],p[1])>o.out[i]-.12) o.up[i]=std::min(o.up[i],float(p[2])); }
    int n=0; for (std::size_t i=0;i<kEaves;++i) { if (!(foot[i]>0 && o.out[i]>foot[i]+.2f)) o.out[i]=o.up[i]=0; else { o.run+=o.out[i]; ++n; } } if (n) o.run/=float(n);
    for (const auto& q:s.ways) if (const double l=std::hypot(q.out[0],q.out[1]);!(q.what&1) && l>.2 && o.known<int(o.doors.size())) o.doors[std::size_t(o.known++)]={float(q.at[0]),float(q.at[1]),float(q.out[0]/l),float(q.out[1]/l),float(q.at[2]-q.high*.5)};
    return o;
}
inline Rim rim(const Town& t, std::size_t mass) { return mass<t.rims.size() ? t.rims[mass] : mass<t.raised.size() && !t.raised[mass].empty() ? rim(t.raised[mass]) : Rim{}; }

/// From every door that somebody goes in by to the nearest way, or, where none is near, to the door of the nearest neighbour. It leaves the door straight, for nobody turns in it, and then bends.
/// GIVEN(doorway): grass gives way in three years; nobody treads a way of his own for more than 45 m.
inline std::vector<Entry> entries(const Town& t, double year, double unit) {
    struct Door { double x, y, dx, dy, r, from; std::size_t work; }; std::vector<Door> doors; std::vector<const Work*> by; std::vector<Entry> o; std::vector<Rim> rims; for (std::size_t i=0;i<t.masses.size();++i) rims.push_back(rim(t,i));
    for (std::size_t i=0;i<t.works.size();++i) { const auto& w=t.works[i]; if (year<w.from || year>=w.to || std::size_t(w.mass)>=t.masses.size()) continue; by.push_back(&w); const auto& m=t.masses[std::size_t(w.mass)]; const double c=std::cos(w.turn), s=std::sin(w.turn), across=w.wide;
        const auto& g=rims[std::size_t(w.mass)]; for (int k=0;k<g.known;++k) { const auto& q=g.doors[std::size_t(k)]; if (q.high>.8*unit) continue; const double ox=q.outX*c-q.outY*s, oy=q.outX*s+q.outY*c; doors.push_back({w.x+(q.x*c-q.y*across*s)*w.scale,w.y+(q.x*s+q.y*across*c)*w.scale,ox,oy,.5*std::max(m.nx,m.ny)*m.cell*w.scale,w.from,i}); } }
    std::sort(by.begin(),by.end(),[](auto* a, auto* b) { return a->x<b->x; }); const auto blocked=[&](double x, double y, std::size_t own, std::size_t other) { for (auto i=std::lower_bound(by.begin(),by.end(),x-14,[](auto* a, double v) { return a->x<v; });i!=by.end() && (*i)->x<x+14;++i) { const auto k=std::size_t(*i-t.works.data()); if (k==own || k==other) continue; const auto& m=t.masses[std::size_t((*i)->mass)]; if (std::hypot((*i)->x-x,(*i)->y-y)<.36*std::max(m.nx,m.ny)*m.cell*(*i)->scale) return true; } return false; };
    for (const auto& d:doors) { struct Goal { double far, x, y; std::size_t work; }; std::vector<Goal> goals; for (const auto& w:t.ways) if (year>=w.built && year<w.gone) { Goal best{45,0,0,~std::size_t(0)}; for (std::size_t i=0;i+1<w.line.size();++i) { const auto a=w.line[i], b=w.line[i+1]; const double ux=b[0]-a[0], uy=b[1]-a[1], k=std::clamp(((d.x-a[0])*ux+(d.y-a[1])*uy)/std::max(ux*ux+uy*uy,1e-9),0.,1.), x=a[0]+ux*k, y=a[1]+uy*k, far=std::hypot(x-d.x,y-d.y); if (far<best.far) best={far,x,y,~std::size_t(0)}; } if (best.far<45) goals.push_back(best); }
        if (goals.empty()) for (const auto& e:doors) if (e.work!=d.work) if (const double far=std::hypot(e.x-d.x,e.y-d.y); far<45) goals.push_back({far,e.x+e.dx*1.2*unit,e.y+e.dy*1.2*unit,e.work});
        std::sort(goals.begin(),goals.end(),[](const Goal& a, const Goal& b) { return a.far<b.far; }); const double worn=aiverse::genesis::wear::done(.35,year-d.from); Entry step{{{d.x,d.y},{d.x+d.dx*1.3*unit,d.y+d.dy*1.3*unit}},.85*unit,worn};
        for (std::size_t g=0;g<std::min<std::size_t>(goals.size(),4);++g) { const auto& q=goals[g]; const double pull=std::min(.6*q.far,d.r*1.1+1.5*unit); Entry e; e.half=.55*unit; e.worn=worn; bool free=true; for (int i=0;i<=12 && free;++i) { const double k=i/12., a=(1-k)*(1-k), b=2*k*(1-k), x=a*d.x+b*(d.x+d.dx*pull)+k*k*q.x, y=a*d.y+b*(d.y+d.dy*pull)+k*k*q.y; free=!blocked(x,y,d.work,q.work); e.line.push_back({x,y}); } if (free) { o.push_back(std::move(e)); break; } }
        o.push_back(std::move(step)); }
    return o;
}

} // namespace genesis::world::abode
