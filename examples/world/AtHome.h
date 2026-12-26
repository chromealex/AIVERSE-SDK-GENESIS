#pragma once
// The people of a town move into the houses that came to stand in it (Found.h): the plan of the history told only where houses might be. From then on each goes in and out by the door of a house that
// is there, nobody by one that is not, and what their feet wear into the ground (Dwellers::worn) is the way they really go: from the door to the well, the field, the fire, the store. No renderer.
//   settle(plan, homes, year);        true: somebody has moved, and the plan may be asked for their day
#include "AbodePlan.h"
#include "CityStreets.h"
#include "../../src/Nation.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace genesis::world::abode {

/// Where one goes in, on the plane of the settlement: metres east and north, and which way out is.
struct Sill { double x=0, y=0, outX=1, outY=0, wide=6, deep=6; };

/// The lowest way in that a body may use, in the box of the matter: of the skin where the model made one, else of the matter, else the front. The same for every house of that form.
struct Inlet { double x=0, y=0, outX=1, outY=0, box=6; };
inline Inlet inlet(const Town& t, int mass) {
    const auto& m=t.masses[std::size_t(mass)]; Inlet o{.5*m.nx*m.cell,0,1,0,std::max(m.nx,m.ny)*m.cell}; double low=1e9;
    if (std::size_t(mass)<t.raised.size()) for (const auto& q:t.raised[std::size_t(mass)].skin.ways) if (const double l=std::hypot(q.out[0],q.out[1]);!(q.what&1) && l>.2 && q.at[2]<low) { low=q.at[2]; o.x=q.at[0]; o.y=q.at[1]; o.outX=q.out[0]/l; o.outY=q.out[1]/l; }
    if (low>1e8) if (const auto d=urban::door(m);d.known) { o.x=d.x; o.y=d.y; o.outX=d.outX; o.outY=d.outY; }
    return o;
}
inline Sill sill(const Inlet& o, const Work& w) {
    const double c=std::cos(w.turn), s=std::sin(w.turn), k=w.scale, x=o.x, y=o.y*w.wide, box=o.box*k, wall=2*std::hypot(x,y)*k+.5, wide=wall>.35*box ? std::min(box,wall) : box; return {w.x+(x*c-y*s)*k,w.y+(x*s+y*c)*k,o.outX*c-o.outY*s,o.outX*s+o.outY*c,wide,wide};      // the matter lies in a box with room round it, the door in the wall
}
inline Sill sill(const Town& t, const Work& w) { return sill(inlet(t,w.mass),w); }

/// Who had a roof only on the plan moves in with those whose house stands; what else was to have a roof there is not built.
inline bool settle(nation::Town& plan, const Town& t, double year) {
    std::vector<nation::Plot*> of; std::size_t had=0; for (const auto& w:t.works) { nation::Plot* own=nullptr; if (w.plot && year>=w.from && year<w.to && std::size_t(w.mass)<t.masses.size()) for (auto& p:plan.plots) if (p.id==w.plot) { own=&p; break; } of.push_back(own); had+=own!=nullptr; } if (!had) return false;
    int beds=0; for (auto& p:plan.plots) { using K=nation::Kind; if (p.gone<=year || !(p.kind==K::Home || p.kind==K::Hall || p.kind==K::Store || p.kind==K::Workshop || p.kind==K::Smithy)) continue; if (std::find(of.begin(),of.end(),&p)!=of.end()) continue; beds+=p.sleepers; p.sleepers=p.workers=0; p.gone=std::min(p.gone,year); }
    std::size_t k=0; for (std::size_t i=0;i<of.size();++i) if (auto* p=of[i]) { const auto& w=t.works[i]; const auto s=sill(t,w); p->x=w.x; p->z=w.y; p->width=s.wide; p->depth=s.deep; p->heading=std::atan2(s.outX,s.outY); p->door={s.x,s.y}; p->round=true; p->sleepers+=beds/int(had)+(int(k)<beds%int(had)); ++k; }
    ++plan.version; return true;
}
} // namespace genesis::world::abode
