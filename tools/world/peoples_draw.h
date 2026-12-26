#pragma once
// One house of peoples_table.h with one who lives there beside it, in one scale: FILE.p.ppm whole, FILE.q.ppm cut at the height of a head.
#include "peoples_table.h"
#include "home_view.h"
#include "../../src/Mineral.h"
#include "../../src/Pigment.h"
namespace peoples {
/// The earth and the leaves of a planet out of its air, water and star (Mineral.h, Pigment.h); 1.5: how bright the picture is taken, for all alike.
struct Tones { view::V ground, earth, leaf; };
inline Tones tones(const Row& r) { const auto place=made(r).site.place; mineral::Input in; in.temperatureC=std::int64_t(r.warmC); in.pressurePa=std::int64_t(101325*r.atm); in.oxygenPermille=std::int64_t(1000*r.oxygen); in.oceanPermille=std::int64_t(1000*r.sea); in.rainMm=std::int64_t(place.rainMm); in.liquidWater=true; in.plants=true; const auto top=mineral::ground(in); in.plants=false; const auto deep=mineral::ground(in); pigment::Light l; l.starK=r.starK; l.pressurePa=101325*r.atm; l.gravityG=r.g; l.oxygen=r.oxygen; l.temperatureC=r.warmC; l.ocean=r.sea; const auto leaf=pigment::of(l);
    const auto v=[](const std::array<std::int64_t,3>& c) { return view::V{c[0]*.0015,c[1]*.0015,c[2]*.0015}; }; Tones t; t.earth=v(deep.soilR); t.leaf=v(leaf.leaf); const double green=.75*nation::Ground::ramp(150,1500,place.rainMm); t.ground=v(top.soilR)*(1-green)+t.leaf*green; return t; }
template<class Scene> void paint(Scene& s, const Row& r) { const auto t=tones(r); s.known=true; s.ground=t.ground; s.earth=t.earth; s.leaf=t.leaf; }
using namespace aiverse::genesis;
inline void draw(const Home_& h, const Row& r, std::uint64_t soil, const std::string& f, const std::string& bodies) {
    const auto& s=h.site; const auto& p=h.kept.plan; hollows::Solid q(s,p); { const double X=(q.box[0]+q.box[3])/2, Y=(q.box[1]+q.box[4])/2; std::erase_if(q.stems,[&](const auto& e) { return e.top>100 && (e.x-X)*.57-(e.y-Y)*.82>-2; }); }      /* trunks before the house are left out: one wants to see it */ view::Scene scene(q,190); scene.sea=s.who.moves==hollows::Moves::Swims; scene.tall=r.heightM; paint(scene,r);
    const auto& b=q.box; const double X=b[3]-b[0], Y=b[4]-b[1]; scene.px=(b[0]+b[3])/2+.12*X; scene.py=b[1]-.35*r.heightM-.3*r.longM; double up=0; if (q.raftM>0) { scene.lake=true; up=q.loft; double best=-1e9; for (const auto& e:q.doors) for (const auto& o:q.holes) if (o.x==e.x && o.y==e.y && !o.light && o.c*.57-o.s*.82>best) { best=o.c*.57-o.s*.82; scene.px=e.x+o.c*.55; scene.py=e.y+o.s*.55; } }      /* on the raft, before the door one sees best */ if (*r.body) scene.body.load(bodies+"/"+r.body+".ply",{scene.px,scene.py,up},-.75); const double wide=std::max((X+Y)*.70,(b[5]-1.2)*1.7)+.8*r.heightM+1; view::save((f+".p.ppm").c_str(),view::draw(scene,440,300,-55,24,wide,8),440,300); scene.cz=std::max(.8,r.heightM)+q.loft; view::save((f+".q.ppm").c_str(),view::draw(scene,440,300,-62,50,wide,8),440,300);
}
} // namespace peoples
