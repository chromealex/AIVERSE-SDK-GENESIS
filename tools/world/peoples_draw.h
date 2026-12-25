#pragma once
// One house of peoples_table.h with one who lives there beside it, in one scale: FILE.p.ppm whole, FILE.q.ppm cut at the height of a head.
#include "peoples_table.h"
#include "home_view.h"
namespace peoples {
using namespace aiverse::genesis;
inline void draw(const Home_& h, const Row& r, std::uint64_t soil, const std::string& f, const std::string& bodies) {
    const auto& s=h.site; const auto& p=h.kept.plan; hollows::Solid q(s,p); { const double X=(q.box[0]+q.box[3])/2, Y=(q.box[1]+q.box[4])/2; std::erase_if(q.stems,[&](const auto& e) { return e.top>100 && (e.x-X)*.57-(e.y-Y)*.82>-2; }); }      /* trunks before the house are left out: one wants to see it */ view::Scene scene(q,190); scene.sea=s.who.moves==hollows::Moves::Swims; scene.tall=r.heightM; { const double dry=nation::Ground::ramp(1100,250,s.base.from.place.rainMm); auto d=seek::dice(soil+5); const double red=d.roll(); scene.tint={.75+.35*dry+.25*red,.80+.25*dry-.12*red,.85+.25*dry-.35*red}; }      // the colour of the soil: a guess
    const auto& b=q.box; const double X=b[3]-b[0], Y=b[4]-b[1]; scene.px=(b[0]+b[3])/2+.12*X; scene.py=b[1]-.35*r.heightM-.3*r.longM; double up=0; if (q.raftM>0) { scene.lake=true; up=q.loft; double best=-1e9; for (const auto& e:q.doors) for (const auto& o:q.holes) if (o.x==e.x && o.y==e.y && !o.light && o.c*.57-o.s*.82>best) { best=o.c*.57-o.s*.82; scene.px=e.x+o.c*.55; scene.py=e.y+o.s*.55; } }      /* on the raft, before the door one sees best */ if (*r.body) scene.body.load(bodies+"/"+r.body+".ply",{scene.px,scene.py,up},-.75); const double wide=std::max((X+Y)*.70,(b[5]-1.2)*1.7)+.8*r.heightM+1; view::save((f+".p.ppm").c_str(),view::draw(scene,440,300,-55,24,wide,8),440,300); scene.cz=std::max(.8,r.heightM)+q.loft; view::save((f+".q.ppm").c_str(),view::draw(scene,440,300,-62,50,wide,8),440,300);
}
} // namespace peoples
