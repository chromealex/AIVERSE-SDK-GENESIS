// Houses of any outline (src/Hollows.h, docs/hollows.md): the geometry against what is known of a circle, and that bodies and places make the difference, not luck.
//   c++ -std=c++20 -O2 tests/Hollows.cpp -o hollows && ./hollows
#include "../tools/world/peoples_table.h"
#include <cstdio>
#include <string>
using namespace aiverse::genesis;
static int bad=0; static void check(bool ok, const char* what) { if (!ok) { ++bad; std::printf("FAIL %s\n",what); } }
static const peoples::Row& row(const char* id) { for (const auto& r:peoples::rows()) if (std::string(r.id)==id) return r; std::printf("no such people: %s\n",id); std::exit(2); }
int main() {
    using namespace hollows; const auto& earth=row("earth"); const auto m=peoples::made(earth); const auto w=peoples::who(earth); const auto s=site(m.site,w,Life{4,2,1});
    // One hollow: as big and as long round as a circle and a square are.
    { Plan p; Hollow q; q.a=q.b=3; q.r=1; p.all={q}; Desk d; detail::lay(s,p,d); check(std::fabs(d.area[0]/(shelter::kPi*9)-1)<.02,"area of a circle"); check(std::fabs(d.out[0]/(2*shelter::kPi*3)-1)<.02,"rim of a circle"); p.all[0].r=0; detail::lay(s,p,d); check(std::fabs(d.area[0]/36-1)<.03,"area of a square"); check(d.bentOut[0]<.1,"a square has no bends"); }
    // Two that touch share a wall, and it lies in the middle.
    { Plan p; Hollow q; q.a=q.b=3; q.r=1; p.all={q,q}; p.all[1].x=5; Desk d; detail::lay(s,p,d); check(d.inner[0]>2 && std::fabs(d.inner[0]-d.inner[1])<.3,"a wall between two belongs to both"); check(d.far[0][0]<2.7,"it lies between them"); }
    // The same numbers, the same house.
    const auto a=peoples::settle(earth,7,1500), b=peoples::settle(earth,7,1500); check(!a.kept.plan.all.empty() && a.kept.sum.net==b.kept.sum.net,"twice the same"); check(a.kept.sum.over<=1e-9 && !a.kept.sum.unreached,"it holds and every room is reached");
    const auto A=signature(a.site,a.kept.plan); check(alike(A,signature(b.site,b.kept.plan))>.999,"a house is like itself"); { auto turned=a.kept.plan; for (auto& q:turned.all) { const double x=q.x; q.x=-q.y; q.y=x; q.yaw+=shelter::kPi/2; } check(alike(A,signature(a.site,turned))>.95,"and turned it is the same house"); }
    // Where nothing grows there are no beams: only a shell covers a room there.
    { const auto h=peoples::settle(row("crown"),7,1500); bool shells=!h.kept.plan.all.empty(); for (const auto& q:h.kept.plan.all) shells=shells && q.top!=Top::Laid; check(h.site.base.roofs.empty() && shells,"no beams: shells"); check(alike(A,signature(h.site,h.kept.plan))<.8,"another people, another house"); }
    // What is found holds its weight, the storm and the shaking; and the check can say no: a wide shell of clay on high thin walls does not.
    { check(a.kept.holds && a.kept.bears<1.5,"the house holds"); auto t=a.site; int clay=-1, skin=-1; for (std::size_t i=0;i<t.shells.size();++i) if (t.base.from.have[std::size_t(t.shells[i].stuff)].kind==Kind::Cob) clay=int(i); for (std::size_t i=0;i<t.base.skins.size();++i) if (skin<0 && t.base.from.have[std::size_t(t.base.skins[i].stuff)].kind==Kind::Cob) skin=int(i);
      check(clay>=0 && skin>=0,"clay is at hand"); if (clay>=0 && skin>=0) { Plan p; Hollow q; q.a=q.b=6; q.r=1; q.h=3; q.top=Top::Shell; q.rise=5; q.doors=1; p.all={q}; p.pick.outer=p.pick.inner=std::int8_t(skin); p.pick.shell=std::int8_t(clay); const double wide=stands(t,p); p.all[0].a=p.all[0].b=1.2; p.all[0].h=.1; p.all[0].rise=1.3; p.all[0].light=0; const double small=stands(t,p); check(wide>1.5 && small<1,"a wide shell on high walls breaks, a small low one stands"); } }
    // In the matter for a scene one can tell a door from a window and from a flue.
    { const auto g=mass(a.site,a.kept.plan,1); std::array<std::size_t,5> n{}; for (const auto& c:g.cells) if (!c.stuff && c.fill<5) ++n[c.fill]; check(n[1]>100 && n[2]>10,"rooms and a way in"); bool windows=false; for (const auto& q:a.kept.plan.all) windows=windows || q.light; check(!windows || n[3]>0,"windows"); check(!a.kept.plan.pick.flue || n[4]>0,"a flue"); }
    // Who moves often takes a light house along, who stays does not; and a raft pushes aside what it weighs, lies clear of the bottom and does not lean.
    { const auto& v_=row("vihor"); const auto n=peoples::made(v_); const auto t=site(n.site,peoples::who(v_),Life{6,2,1}); const auto best=[&](const Site& q) { Kept k; for (int i=0;i<3;++i) { auto w_=live(q,std::uint64_t(7+13*i),2500); if (w_.sum.net>k.sum.net) k=w_; } return k; }; const auto go=best(roams(t,4,10,true)), leave=best(roams(t,4,10,false)); check(go.sum.net>leave.sum.net && go.sum.kg*4<leave.sum.kg,"four moves a year: a light house goes along"); check(best(roams(t,.3,10,true)).sum.net<best(roams(t,.3,10,false)).sum.net,"one in three years: it is built anew");
      const auto lake=on_water(t,1,4,1000,true); const auto k=best(lake); check(!k.plan.all.empty(),"a house on a raft"); if (!k.plan.all.empty()) { check(k.sum.raftM>k.sum.sinks && k.sum.sinks>0 && k.sum.sinks<4 && k.sum.heel<=.1+1e-9,"it floats and does not lean"); Kind w_; const Solid q(lake,k.plan); const auto& h=k.plan.all[0]; check(q.at(h.x,h.y,q.loft-.05,w_)<0 && q.at(h.x,h.y,-k.sum.sinks-.3,w_)>0,"there is a raft under it, and water under the raft"); } }
    // Who lives on light builds no cover; who has wings lives on the trunks sooner than who crawls.
    check(peoples::settle(row("standing"),7,1500).kept.plan.all.empty(),"the standing ones need no house"); { const auto f=peoples::settle(row("flock"),8,5000), c=peoples::settle(row("crawlers"),7,2500); check(f.stands[0]>0 && f.stands[1]>0 && f.stands[2]>0,"who flies may live in a clearing, among trunks and on them"); check(c.site.stand!=Stand::Aloft,"what crawls does not"); }
    // A plot is a limit; within it any shape will do.
    { auto place=m.site; place.plotWide=9; place.plotDeep=7; const auto h=peoples::settle(earth,7,2500,&place); check(!h.kept.plan.all.empty(),"a house on a plot"); if (!h.kept.plan.all.empty()) { const Solid q(h.site,h.kept.plan); check(q.box[3]-q.box[0]-2<9.2 && q.box[4]-q.box[1]-2<7.2,"within its plot"); const auto g=mass(h.site,h.kept.plan,1); std::size_t full=0, room=0; for (const auto& c:g.cells) { full+=c.stuff!=0; room+=!c.stuff && c.fill==std::uint8_t(::genesis::world::mass::Air::Room); } check(g.good() && full>1000 && room*std::size_t(1)>full/3,"as matter for a scene"); } }
    std::printf(bad ? "%d failed\n" : "hollows: ok\n",bad); return bad!=0;
}
