// A found house made true (src/True.h, docs/cells.md): a hut of earth with a pit, a bump and a lump of another stuff in it comes out even, stands and serves as well.
//   c++ -std=c++20 -O2 -Isrc tests/True.cpp -o truing && ./truing
#include "True.h"
#include <cstdio>

using namespace aiverse::genesis; using namespace aiverse::genesis::cells;
namespace {
int bad=0; void check(bool ok, const char* what, double a=0, double b=0) { if (!ok) { ++bad; std::printf("FAIL %s: %g, %g\n",what,a,b); } }
int find(const Site& s, Kind k) { for (std::size_t i=0;i<s.have.size();++i) if (s.have[i].kind==k && !s.have[i].own && s.have[i].tight) return int(i)+1; return 0; }
void box(Block& b, int x0, int x1, int y0, int y1, int z0, int z1, int k) { for (int z=z0;z<=z1;++z) for (int y=y0;y<=y1;++y) for (int x=x0;x<=x1;++x) b.s[std::size_t(b.at(x,y,z))]=std::uint8_t(k); }
}
int main() {
    // Evenness by itself: where air is reckoned a hole is left for the smoke, and that is no flaw (the last check).
    Site s; s.airs=false; auto& p=s.place; p.gravity=9.81; p.warmC=10; p.seasonC=8; p.dayC=6; p.quake=0; p.stormMps=0; p.rainMm=700; auto& t=s.time; t.stay=20; t.foodHours=.9*3000/(100*3.156e7/1e6); t.fuelHours=.1; t.spare=1; t.haulKm=.4; s.people=8; Hands h; h.plants=h.fire=true; s.have=stuffs(h,s.body.heightM/4.5,t.fuelHours);
    const int cob=find(s,Kind::Cob), thatch=find(s,Kind::Thatch); const Block bare=ground(s,14,9,4); const int g=bare.ground;
    auto flat=bare; box(flat,3,10,3,10,g,g+4,cob); box(flat,4,9,4,9,g,g+3,0); box(flat,3,3,6,7,g,g+2,0);
    check(truing::rough(s,bare).hours==0 && truing::rough(s,bare).planes==0,"open ground is uneven",truing::rough(s,bare).hours); const auto even=truing::rough(s,flat);
    auto worn=flat; box(worn,6,7,6,7,g+5,g+5,cob); box(worn,10,10,5,5,g+2,g+2,thatch); box(worn,11,11,8,8,g,g+1,cob); box(worn,8,8,3,3,g+4,g+4,0);
    const auto rough=truing::rough(s,worn); check(rough.planes>even.planes && rough.edges>even.edges && rough.hours>even.hours,"bumps cost nothing",rough.hours,even.hours);
    { auto dish=flat; box(dish,3,10,3,10,g+5,g+5,cob); box(dish,5,8,5,8,g+5,g+5,0); check(truing::rough(s,dish).pools>0 && even.pools==0,"no water stands in a dish",truing::rough(s,dish).pools,even.pools); }
    Kept k; k.block=worn; k.verdict=judge(s,worn); check(k.verdict.net>0 && k.verdict.over==0,"the hut of this test does not stand",k.verdict.net,k.verdict.over); const auto m=truing::made(s,k); const auto again=judge(m.site,m.house.block);
    check(m.after.planes<m.before.planes && m.after.hours<m.before.hours*.8,"it is as uneven as before",m.after.hours,m.before.hours); check(again.over==0 && again.loose==0 && again.net==m.house.verdict.net,"what comes out does not stand",again.over,again.loose); check(again.net>=k.verdict.net*(1-truing::kAlike),"it serves worse",again.net,k.verdict.net); check(again.sleepers>=k.verdict.sleepers*.9,"nobody gets in any more",again.sleepers);
    truing::Truer part(s,k); while (!part.step(3)) {} check(part.made().house.block.s==m.house.block.s,"in small steps another house");
    { auto thin=s; const int half=truing::thinner(thin,cob,.5); check(half && std::fabs(thin.have[std::size_t(half-1)].thick-s.have[std::size_t(cob-1)].thick*.5)<1e-9 && truing::thinner(thin,cob,.5)==half,"a thinner wall",half); auto brick=s; brick.have[std::size_t(cob-1)].piece={.4f,float(brick.have[std::size_t(cob-1)].thick),.1f,.01f,.01f}; check(truing::thinner(brick,cob,.5)==0,"half a brick"); }
    // A cone of single steps is even: pulled taut it is a slope. The same with a lump on it is not.
    { auto cone=bare; for (int z=0;z<5;++z) box(cone,2+z,11-z,2+z,11-z,g+z,g+z,cob); auto lump=cone; box(lump,3,4,6,7,g+2,g+3,cob); const auto a=truing::rough(s,cone), b=truing::rough(s,lump); check(a.edges<.6*40*bare.c+30*bare.c && a.edges<b.edges && a.planes<=6,"a slope is taken for a stair",a.edges,a.planes); }
    { auto airy=s; airy.airs=true; Kept h=k; h.verdict=judge(airy,worn); const auto a=truing::made(airy,h); const auto v=judge(a.site,a.house.block); check(v.over==0 && v.net>=h.verdict.net && v.mouthM>=h.verdict.mouthM && a.after.hours<a.before.hours*.8,"made even it chokes",v.mouthM,h.verdict.mouthM); }
    Kept none; none.block=bare; none.verdict=judge(s,bare); check(truing::made(s,none).house.block.s==bare.s,"open ground is changed");
    std::printf("%d planes and %.0f m of edges, then %d and %.0f; %.0f h a year, then %.0f; %d asked\n",m.before.planes,m.before.edges,m.after.planes,m.after.edges,k.verdict.net,again.net,m.asked); return bad ? 1 : 0;
}
