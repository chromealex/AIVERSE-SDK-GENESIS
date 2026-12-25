// Houses anywhere in a section of the land (src/Deep.h, docs/deep.md). Nobody tells the search where to go, so here is asked whether each law pushes the way it should, and whether
// what comes out of a cold world, a wet one and a mild one lies where such laws would put it.
//   c++ -std=c++20 -O2 -Isrc tests/Deep.cpp -o deep && ./deep
#include "Deep.h"
#include <cstdio>

using namespace aiverse::genesis; using namespace aiverse::genesis::deep;
namespace {
int bad=0; void check(bool ok, const char* what, double a=0, double b=0) { if (!ok) { ++bad; std::printf("FAIL %s: %g, %g\n",what,a,b); } }
cells::Site people(double warm, double rain, bool fire=true) {
    cells::Site s; auto& p=s.place; p.warmC=warm; p.seasonC=warm<0 ? 18 : 9; p.dayC=6; p.rainMm=rain; p.soilM=2; auto& t=s.time; t.stay=30; t.foodHours=.9*3000/(100*3.156e7/1e6); t.fuelHours=fire ? .1 : shelter::kNone; t.spare=.4; t.haulKm=.8; t.indoor=.4; t.ease=.5; t.people=200; s.people=12; s.body.fire=fire;
    cells::Hands h; h.plants=warm>0; h.fire=fire; h.ice=warm<-9; s.have=cells::stuffs(h,s.body.heightM/4.5,t.fuelHours,s.soil,rain); return s;
}
Plan one(double x, double z, double a=2.5, double h=2.4) { Plan q; Hollow o; o.x=x; o.z=z; o.a=o.b=a; o.h=h; q.all.push_back(o); return q; }
Land sea(double deep) { Land l; l.rim={{0,2},{10,-deep},{400,-deep}}; l.waterZ=0; l.commons={{{0,2},1}}; return l; }
}
int main() {
    // Ice: nothing at ten metres, gone within some years at a few hundred, and much slower in the cold.
    check(closes(917*9.81*10,-10)<.01,"ice closes near the top",closes(917*9.81*10,-10)); check(closes(917*9.81*300,-10)>1,"ice bears any depth",closes(917*9.81*300,-10)); check(closes(9e5,-3)>5*closes(9e5,-25),"cold ice creeps as warm",closes(9e5,-3),closes(9e5,-25));
    // Depths: thirty degrees a kilometre here, the swing of the year gone ten metres down, a spring near by brings it up.
    { Land l; auto s=site(people(10,700),l); const double k=degrees(s,0,-1000)-degrees(s,0,-20); check(k>20 && k<45,"what comes up from the depths",k); check(detail::warmth(s,0,-15).season<.2,"summer goes down for ever",detail::warmth(s,0,-15).season); l.springM=40; l.springK=20; s=site(people(10,700),l); check(degrees(s,0,-30)>25 && degrees(s,400,-30)<13,"a spring",degrees(s,0,-30),degrees(s,400,-30)); }
    // Rock and soft stone bear a room, a wide hall in soil does not without a lining; a flat roof is weaker than a high one.
    { auto from=people(12,500); from.place.soilM=30; const auto s=site(from,Land{}); const auto small=judge(s,one(0,-6,1.5,2.2)), wide=judge(s,one(0,-6,8,2.2)), high=judge(s,one(0,-6,8,8)); check(small.over<=0,"a small room in soil falls",small.over,small.tight); check(wide.kg+1e6*wide.over>small.kg*4+1e6*high.over,"a wide flat hall is free",wide.kg,small.kg); }
    // The way up is paid for, and so is the air a long way in.
    { Land l; const auto s=site(people(12,300),l); const auto near=judge(s,one(0,-5)), deep=judge(s,one(0,-60)); check(deep.need[int(Need::Ways)]<near.need[int(Need::Ways)] && deep.build>near.build,"depth is free",deep.build,near.build); }
    // A face of a cliff is dug from the side: nothing to climb if it lies at the foot, and the way out is short.
    { Land l; l.rim={{0,0},{1,-30}}; l.commons={{{10,-30},1}}; l.stone=dig::Kind::Soft; const auto s=site(people(12,300),l); const auto foot=judge(s,one(-3,-29.5)), up=judge(s,one(-3.5,-15)); check(foot.over<=0,"a room in a cliff",foot.over,foot.tight); check(up.need[int(Need::Falls)]<foot.need[int(Need::Falls)] && up.need[int(Need::Beasts)]>foot.need[int(Need::Beasts)],"high up it is safe from beasts and one falls",up.need[int(Need::Falls)],up.need[int(Need::Beasts)]); }
    // Under water: who breathes air pays for every breath, more the deeper; past some depth it cannot be. Who breathes water needs none of it and cannot live on land.
    { const auto s5=site(people(18,900),sea(6)), s20=site(people(18,900),sea(20)), s90=site(people(18,900),sea(90)); const auto a=judge(s5,one(40,-5.8)), b=judge(s20,one(40,-19.8)), c=judge(s90,one(40,-89.8)); check(a.driven>1000 && b.driven>1.5*a.driven,"air under water is free",a.driven,b.driven); check(a.bar>1.3 && b.bar>2.5,"the water does not weigh",a.bar,b.bar); check(c.over>0,"one lives ninety metres down on a breath"); Who fish; fish.gills=true; fish.homeC=16; auto l=sea(20); l.commons={{{40,-20},1,true}}; const auto w=site(people(18,900,false),l,fish); const auto d=judge(w,one(40,-19.8)); check(d.over<=0 && d.driven==0,"who breathes water",d.over,d.driven); check(judge(w,one(-10,2.1)).over>0,"a fish on land"); }
    // Nothing hangs without something to hang from, and what hangs costs.
    { Land l; l.rim={{0,0},{0,-8},{-9,-9},{-9,-20},{2,-21}}; l.commons={{{0,-21},1}}; Who w; w.flies=true; const auto s=site(people(24,900),l,w); const auto hung=judge(s,one(-4.5,-13,1.2,2)), lies=judge(s,one(-4.5,-20.2,1.2,2)); check(hung.hangs>.5 && lies.hangs<.5,"what hangs",hung.hangs,lies.hangs); check(hung.build>lies.build,"it hangs for nothing",hung.build,lies.build); }
    // The search. A cold world without a fire goes down to the warmth and nobody told it; a mild one stays at the top; the same seed gives the same house.
    { nation::Ground g; g.warmC=-45; g.sea=0; g.of(); g.heat=1.5; const auto from=people(-45,80,false); std::vector<Land> l; for (auto& q:lands(g,from,{})) if (q.name=="open ground" || q.name=="hot spring") l.push_back(q); const auto all=finds(from,l,{},1,2500,4); check(all.size()==2 && l[std::size_t(all[0].land)].name=="hot spring","the cold world does not go to the spring"); if (!all.empty()) { check(all[0].kept.sum.downM>5,"it stays at the top",all[0].kept.sum.downM); check(all[0].mass.good(),"cells for a scene"); check(judge(all[0].site,all[0].kept.plan).net==all[0].net,"another worth"); const auto twice=live(all[0].site,1+std::uint64_t(all[0].land)*7919,2500,4); check(twice.sum.net==all[0].net,"the same seed, another house",twice.sum.net,all[0].net); std::printf("cold: %.0f m down at %s, %.0f C inside\n",all[0].kept.sum.downM,l[std::size_t(all[0].land)].name.c_str(),all[0].kept.sum.insideC); } }
    { const auto k=live(site(people(14,800),Land{}),1,2500,4); check(k.sum.net>0 && k.sum.over<=0 && k.sum.downM<4,"a mild world goes down",k.sum.downM); const auto w=ways::weigh(people(14,800),dug(people(14,800),1)); check(!w.empty(),"nothing for Ways.h"); if (!w.empty()) std::printf("in cells: %.0f h a year, stands %d, sleepers %.1f\n",w[0].verdict.net,int(w[0].stands),w[0].verdict.sleepers); }
    std::puts(bad ? "deep: FAILED" : "deep: ok"); return bad!=0;
}
