#pragma once
// One house of peoples_table.h with one who lives there beside it, in one scale: FILE.p.ppm whole, FILE.q.ppm cut at the height of a head.
#include "peoples_table.h"
#include "home_view.h"
#include "../../src/HollowsCast.h"
#include "../../src/ThingsCast.h"
namespace peoples {
using namespace aiverse::genesis;
inline things::People people(const Home_& h, const Row& r) { things::Limbs l; l.legs=r.legs; l.crust=r.crust; return things::people(h.site,l); }
/// Triangles of what stands there; nothing over `top`. By its stuff, a little lighter than the wall of the same.
inline void lay(view::Mesh& to, const hollows::Solid& q, const std::vector<things::Thing>& all, const things::People& p, double top) { const auto mid=hollows::middle(q); const auto m=::genesis::world::mass::mesh(things::held(all,p,mid,7),8); for (std::size_t i=0;i+2<m.size();i+=3) { const auto at=[&](std::size_t k) { return view::V{m[k].at[0]+mid[0],m[k].at[1]+mid[1],std::min(top,double(m[k].at[2]))}; }; const auto a=at(i), b=at(i+1), c=at(i+2); if (std::min({a.z,b.z,c.z})>=top) continue; const auto k=fabric::Kind(m[i].stuff-1); auto col=view::colour(k)*(k==fabric::Kind::Woven || k==fabric::Kind::Thatch ? 1.5 : 1.25); to.t.push_back({a,b,c,col,col,col}); } to.tree.clear(); if (!to.t.empty()) to.build(0,int(to.t.size())); }
inline void draw(const Home_& h, const Row& r, std::uint64_t soil, const std::string& f, const std::string& bodies) {
    const auto& s=h.site; const auto& p=h.kept.plan; hollows::Solid q(s,p); { const double X=(q.box[0]+q.box[3])/2, Y=(q.box[1]+q.box[4])/2; std::erase_if(q.stems,[&](const auto& e) { return e.top>100 && (e.x-X)*.57-(e.y-Y)*.82>-2; }); }      /* trunks before the house are left out: one wants to see it */ view::Scene scene(q,190); scene.sea=s.who.moves==hollows::Moves::Swims; scene.tall=r.heightM; { const double dry=nation::Ground::ramp(1100,250,s.base.from.place.rainMm); auto d=seek::dice(soil+5); const double red=d.roll(); scene.tint={.75+.35*dry+.25*red,.80+.25*dry-.12*red,.85+.25*dry-.35*red}; }      // the colour of the soil: a guess
    const auto& b=q.box; const double X=b[3]-b[0], Y=b[4]-b[1]; scene.px=(b[0]+b[3])/2+.12*X; scene.py=b[1]-.35*r.heightM-.3*r.longM; double up=0; if (q.raftM>0) { scene.lake=true; up=q.loft; double best=-1e9; for (const auto& e:q.doors) for (const auto& o:q.holes) if (o.x==e.x && o.y==e.y && !o.light && o.c*.57-o.s*.82>best) { best=o.c*.57-o.s*.82; scene.px=e.x+o.c*.55; scene.py=e.y+o.s*.55; } }      /* on the raft, before the door one sees best */ if (*r.body) scene.body.load(bodies+"/"+r.body+".ply",{scene.px,scene.py,up},-.75); const double wide=std::max((X+Y)*.70,(b[5]-1.2)*1.7)+.8*r.heightM+1; view::save((f+".p.ppm").c_str(),view::draw(scene,440,300,-55,24,wide,8),440,300); scene.cz=std::max(.8,r.heightM)+q.loft; const auto who_=people(h,r); lay(scene.things,q,things::furnish(q,who_,7),who_,scene.cz); view::save((f+".q.ppm").c_str(),view::draw(scene,440,300,-62,50,wide,8),440,300);
}
} // namespace peoples
