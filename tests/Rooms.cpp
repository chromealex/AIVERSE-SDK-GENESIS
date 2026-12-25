// A house of many places upon one another (src/Rooms.h, docs/rooms.md). Nobody tells it what rooms there are, so here is asked only whether what comes out stands, can be
// walked through and pays, and whether each cause pushes the way it should.
//   c++ -std=c++20 -O2 -Isrc tests/Rooms.cpp -o rooms && ./rooms
#include "Rooms.h"
#include <cstdio>

using namespace aiverse::genesis; using namespace aiverse::genesis::rooms;
namespace {
int bad=0; void check(bool ok, const char* what, double a=0, double b=0) { if (!ok) { ++bad; std::printf("FAIL %s: %g, %g\n",what,a,b); } }
cells::Site people(double land) {
    cells::Site s; auto& p=s.place; p.gravity=9.81; p.warmC=9; p.seasonC=9; p.dayC=6; p.quake=.05; p.stormMps=25; p.rainMm=700;
    auto& t=s.time; t.stay=1; t.foodHours=.9*3000/(100*3.156e7/1e6); t.fuelHours=.1; t.spare=1; t.haulKm=.4; s.people=8; s.landHours=land;
    cells::Hands h; h.plants=true; h.fire=true; s.have=cells::stuffs(h,s.body.heightM/4.5,t.fuelHours,s.soil,p.rainMm); return s;
}
/// One storey of so many squares, everything done everywhere, a way in from below.
Plan box(const Site& s, int wide, int deep, int storeys=1) {
    Plan p; p.make(s.wide,s.deep,s.levels); for (int z=0;z<storeys;++z) for (int y=0;y<deep;++y) for (int x=0;x<wide;++x) { const int i=p.at(2+x,2+y,z); Trials::raise(p,i); p.use[std::size_t(i)]=(1u<<s.parts.size())-1; }
    p.between(p.at(2,2,0),3,Edge::Leaf); for (int z=1;z<storeys;++z) p.rises.push_back({std::int8_t(3+(z&1)),3,std::int8_t(z-1),0,0}); return p;
}
}
int main() {
    const auto s=site(people(0)); check(!s.skins.empty() && !s.roofs.empty() && !s.floors.empty(),"nothing to build of"); if (bad) return 1;
    { Plan none; none.make(s.wide,s.deep,s.levels); const auto v=judge(s,none); check(v.net<=0 && v.over>0,"an empty plan is a house",v.net,v.over); }
    const auto one=box(s,4,4); const auto v=judge(s,one); check(v.rooms==1 && v.floors==1 && v.unreached==0,"one hollow",v.rooms,v.unreached); check(v.net<1e12 && v.net>-1e12,"a number",v.net);
    { auto shut=one; shut.between(shut.at(2,2,0),3,Edge::Wall); check(judge(s,shut).unreached>0 || judge(s,shut).gives<v.gives*.5,"a house without a way in",judge(s,shut).gives,v.gives); }
    { auto two=one; for (int y=0;y<4;++y) two.between(two.at(3,2+y,0),0,Edge::Wall); two.between(two.at(3,3,0),0,Edge::Leaf); const auto w=judge(s,two); check(w.rooms==2 && w.unreached==0,"a wall makes two of one",w.rooms,w.unreached); }
    { auto fence=one; fence.between(fence.at(8,8,0),0,Edge::Wall); check(judge(s,fence).net<v.net,"a wall in the open for nothing",judge(s,fence).net,v.net); }
    { const auto a=asks(s); check(a.roomM2>3 && a.roomM2<80 && a.dark>=0 && a.dark<=1 && a.highM>s.from.body.heightM && a.stairs>0 && a.stairs<.4,"what a floor is asked for",a.roomM2,a.dark); std::printf("%.1f m2 for one, %.2f in the dark, %.2f m high, %.2f stairs\n",a.roomM2,a.dark,a.highM,a.stairs); }
    // Land is paid for by the foot, so the same floor in two storeys is the better the dearer the land.
    { const auto dear=site(people(100)); const auto flat=box(s,6,4), high=box(s,4,3,2); const double was=judge(s,high).net-judge(s,flat).net, now=judge(dear,high).net-judge(dear,flat).net; check(now>was,"dear land does not push up",now,was); }
    // The elastic body: twice the pull is a heavier house; nothing at all does not break.
    { const double light=stands(s,one); auto from=people(0); from.place.gravity*=2.5; const auto h=site(from); auto same=h; same.skins=s.skins; same.floors=s.floors; same.roofs=s.roofs; const double more=stands(same,one); check(light>0 && more>light,"weight does not matter",more,light); }
    // The search: what comes out stands, pays, can be reached, and the size of the steps changes nothing.
    { const auto a=live(s,3,4000); check(a.sum.net>0,"nothing found",a.sum.net); if (a.sum.net>0) { check(a.sum.over<=0 && a.sum.unreached==0,"not whole",a.sum.over,a.sum.unreached); check(stands(s,a.plan)<=1,"it falls",stands(s,a.plan)); check(judge(s,a.plan).net==a.sum.net,"another worth",a.sum.net); const auto m=mass(s,a.plan,1); check(m.good(),"cells for a scene");
          Life b(s,3,4000); while (!b.step(170)) {} check(b.kept().plan.same(a.plan) && b.kept().sum.net==a.sum.net,"steps of another size, another house",b.kept().sum.net,a.sum.net);
          std::printf("%d rooms, %d storeys, %.0f m2 of floor, %.0f h a year\n",a.sum.rooms,a.sum.floors,a.sum.floorM2,a.sum.net); } }
    std::puts(bad ? "rooms: FAILED" : "rooms: ok"); return bad!=0;
}
