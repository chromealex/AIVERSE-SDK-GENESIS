#pragma once
// The taste of a people (src/Taste.h) fed from its history (src/Nation.h) and from what lies about it (src/Fabric.h). No renderer.
#include "../../src/Taste.h"
#include "NationLand.h"
#include "AbodeFabric.h"

namespace genesis::world {
namespace taste=aiverse::genesis::taste; namespace fabric=aiverse::genesis::fabric;

inline taste::World tasteWorld(const planet::Json& j, double haze=1.2e-4) {
    taste::World w; w.starK=j.number("star.temperatureK",5772); w.haze=j.number("air.hazeMicroPerM",haze*1e6)*1e-6; w.rainMm=j.number("rainMm",900); w.cloud=j.number("make.cloud",.5); for (int i=0;i<3;++i) { const auto n="."+std::to_string(i); w.soil[std::size_t(i)]=j.number("ground.soil"+n,w.soil[std::size_t(i)]); w.leaf[std::size_t(i)]=j.number("plants.ground.leafColor"+n,w.leaf[std::size_t(i)]); } return w;
}
/// Its towns: each was founded from the nearest that stood before it.
inline std::vector<taste::Seat> tasteSeats(const nation::History& h) {
    std::vector<std::size_t> order(h.lives.size()); for (std::size_t i=0;i<order.size();++i) order[i]=i; std::stable_sort(order.begin(),order.end(),[&](auto a, auto b) { return h.lives[a].founded<h.lives[b].founded; }); std::vector<taste::Seat> o;
    for (const auto i:order) { const auto& l=h.lives[i]; const auto d=h.sites[std::size_t(l.site)].dir; taste::Seat s; s.id=l.id; s.founded=l.founded; s.ended=std::min(l.ended,1e9); s.x=d.x; s.y=d.y; s.z=d.z; s.people=l.people.empty() ? 1 : double(*std::max_element(l.people.begin(),l.people.end())); double least=9; for (std::size_t k=0;k<o.size();++k) if (o[k].founded<s.founded && o[k].ended>s.founded) if (const double q=(o[k].x-s.x)*(o[k].x-s.x)+(o[k].y-s.y)*(o[k].y-s.y)+(o[k].z-s.z)*(o[k].z-s.z); q<least) { least=q; s.mother=int(k); } o.push_back(s); } return o;
}
/// How far word goes, km: on foot, by their own carrying, by speech over any distance.
inline double tasteReach(nation::Era e) { static constexpr double km[]{30,40,70,200,900,3000,6000,8000,9000,10000}; return km[std::size_t(e)]; }
inline taste::Palette tastePaints(const fabric::Place& p, const fabric::People& who) {
    static constexpr taste::Name said[]{{"гематит","hematite"},{"охра","ochre"},{"мел","chalk"},{"сажа","soot"},{"зелёная земля","green earth"},{"малахит","malachite"},{"азурит","azurite"},{"кобальт","cobalt"},{"марганец","manganese"},{"краска из листьев","leaf dye"},{"краска из цветов","flower dye"}}; taste::Palette o; const auto all=fabric::paints(p,who); for (std::size_t i=0;i<all.size();++i) o[i]={fabric::kPaints[i],said[i],all[i].colour,all[i].there,0}; return o;
}
/// A wall of that stuff to one who adorns it.
inline taste::Wall tasteWall(const fabric::Stuff& s, double area) {
    using K=fabric::Kind; taste::Wall w; w.area=area; w.colour=s.colour; w.gloss=std::clamp(.7-s.rough,0.,.7); w.lasts=std::clamp(s.years,2.,40.); w.carve=250; w.polish=3; switch (s.kind) { case K::Rubble: case K::Ashlar: case K::Hewn: w.carve=1500; w.polish=6; break; case K::Cast: case K::Fired: case K::Concrete: w.carve=600; w.polish=2; break; case K::Metal: case K::Grown: case K::Carbon: w.carve=2500; w.polish=1; break; case K::Lime: w.carve=500; break; default: break; } return w;
}
} // namespace genesis::world
