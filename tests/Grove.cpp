// Living in a wood and up in it (src/Grove.h, src/Dwell.h, docs/grove.md). Nobody is told to live in a tree, so here is asked what must hold for any reason to: trunks
// bear only so much, the way up costs who walks and not who flies, height keeps off who cannot climb, and the same people without a cause for it stay on the ground.
//   c++ -std=c++20 -O2 -Isrc tests/Grove.cpp -o grove && ./grove
#include "Dwell.h"
#include <chrono>
#include <cstdio>
#include <thread>

using namespace aiverse::genesis; using namespace aiverse::genesis::dwell;
namespace {
int bad=0; void check(bool ok, const char* what, double a=0, double b=0) { if (!ok) { ++bad; std::printf("FAIL %s: %g, %g\n",what,a,b); } }
People folk(double kg, double tall, double gravity) { People p; p.place.warmC=16; p.place.seasonC=6; p.place.rainMm=900; p.place.grow=.8; p.place.trees=.6; p.place.beasts=.5; p.place.gravity=gravity; p.body.kg=kg; p.body.heightM=tall; p.body.skinM2=1.8*std::pow(kg/66,2./3); p.body.watts=75*std::pow(kg/66,.75); p.mores.rival=.4; p.mores.bond=.7; p.births=.012; p.seed=5; p.stand=grove::stand(30,12,gravity/9.81); return p; }
Life year(double, double) { Life q; q.time.stay=25; q.time.foodHours=.3; q.time.fuelHours=.1; q.time.spare=.5; q.time.patience=8; q.house.wide=5; q.house.deep=5; q.house.high=2.5; q.house.heads=6; q.house.hours=500; q.house.lasts=15; q.house.kg=3000; q.fieldM2=3000; q.light=q.house; q.hangs=true; q.light.net=q.house.net=1000; return q; }
Land valley(double grove=1e9) { const auto wet=[](double, double y) { return std::fabs(y+120)<9 ? 1.6 : 0.; }; return land(100,5,[](double, double y) { return .012*std::fabs(y+120); },wet,[](double, double y) { return std::fabs(y+120)<9 ? 0. : .7; },[=](double x, double y) { return x*x+y*y<grove*grove ? .9 : 0.; }); }
struct Seen { int homes=0, up=0, over=0; double high=0; };
Seen seen(const Told& a) { Seen o; for (const auto& s:a.sites) if (s.home() && s.to>1e8) { ++o.homes; o.up+=s.floor>0; o.high=std::max(o.high,s.floor); for (const auto& t:a.sites) if (t.home() && t.to>1e8 && t.floor>s.floor+.1 && std::hypot(t.x-s.x,t.y-s.y)<2) ++o.over; } return o; }
}
int main() {
    const auto start=std::chrono::steady_clock::now();
    // Trunks: they bear less the higher, the more wind the house takes, the heavier everything pulls; a thick one gives less.
    { const auto p=folk(66,1.7,9.81).place; const auto s=grove::stand(30,12,1), low=grove::stand(8,5,1); check(s.girthM>.3 && s.girthM<1.2,"no trunk of the Earth",s.girthM); double last=1e18; for (double h=1;h<24;h+=2) { const double b=grove::bears(s,p,h,15,1); check(b<=last,"bears more higher up",h,b); last=b; } check(grove::bears(s,p,29,15,1)==0,"a house on the tip"); { const auto thin=grove::stand(15,8,1); check(grove::bears(thin,p,1,15,1)>grove::bears(thin,p,1,40,1),"wind weighs nothing"); } check(grove::bears(s,p,4,15,1)>grove::bears(low,p,4,15,1),"a bush bears as a tree"); check(grove::sways(s,p,20)>grove::sways(s,p,5),"does not sway more higher up"); }
    // The way up: free for wings, dear for legs, dearer under a heavier pull and for a heavier body; who holds well falls less.
    { const auto a=folk(66,1.7,9.81), b=folk(66,1.7,3), c=folk(12,.9,9.81); const auto q=year(0,0); const grove::Mover walks, climbs{.9}; const auto flies=grove::flyer(c.body,c.place); const auto cost=[&](const People& p, const grove::Mover& m, double h) { return grove::climbs({p.place,p.body,q.time,p.stand,m,p.beasts},h); }; const auto falls=[&](const People& p, const grove::Mover& m, double h) { return grove::fallen({p.place,p.body,q.time,p.stand,m,p.beasts},h); };
      check(cost(a,walks,8)>cost(a,walks,4) && cost(a,walks,8)>cost(a,climbs,8),"height or grip costs nothing"); check(cost(a,walks,8)>cost(b,walks,8),"pull costs nothing"); check(cost(c,flies,4)<cost(c,walks,4)*.3,"wings do not help",cost(c,flies,4),cost(c,walks,4)); check(falls(a,walks,10)>falls(a,climbs,10) && falls(a,walks,10)>falls(b,walks,10) && falls(a,walks,10)>falls(c,walks,10),"falls take no notice");
      People still=a; still.mover.still=true; check(grove::perch({a.place,a.body,q.time,a.stand,still.mover,a.beasts},{25,2.5,6,3000},5,true).no==grove::No::Still,"who cannot move climbs"); check(grove::perch({a.place,a.body,q.time,a.stand,walks,a.beasts},{25,2.5,6,3e6},5,true).no!=grove::No::None,"a trunk bears a mountain"); }
    // Beasts: height keeps off walkers, climbers less, flyers not at all.
    { const auto p=folk(66,1.7,9.81); const std::vector<grove::Beast> walk{{80}}, climb{{40,true}}, fly{{40,false,true}}; const double w=grove::reached(walk,p.place,p.stand,8), c=grove::reached(climb,p.place,p.stand,8), f=grove::reached(fly,p.place,p.stand,8); check(w<.05 && c>w && c<1 && f==1,"height keeps off the wrong ones",w,c); }
    // The same ground, the same year, five bodies.
    auto man=folk(66,1.7,9.81), bird=folk(12,.9,9.81), giant=folk(500,2.6,9.81), imp=folk(8,.8,2.5), root=folk(66,1.7,9.81); bird.mover=grove::flyer(bird.body,bird.place); giant.mover.grip=0; imp.mover.grip=.95; root.mover.still=true; const auto wide=valley(), clump=valley(45);
    Told a, b, c, d, e, f, g; { std::thread t1([&] { a=live(wide,man,year,0,60); }), t2([&] { b=live(wide,bird,year,0,60); }), t3([&] { c=live(wide,giant,year,0,60); }), t4([&] { d=live(wide,imp,year,0,60); }); t1.join(); t2.join(); t3.join(); t4.join(); }
    { std::thread t1([&] { e=live(wide,root,year,0,60); }), t2([&] { f=live(clump,bird,year,0,60); }), t3([&] { g=live(wide,bird,year,0,60); }); t1.join(); t2.join(); t3.join(); }
    const auto A=seen(a), B=seen(b), C=seen(c), D=seen(d), E=seen(e), F=seen(f); check(B.homes>0 && B.up*5>=B.homes*4,"who flies lives on the ground",B.up,B.homes); check(C.up==0 && E.up==0,"heavy and rooted ones up in trees",C.up,E.up); check(A.up*2<=A.homes,"legs live as high as wings",A.up,A.homes);
    check(b.ways.empty(),"feet of those who fly",double(b.ways.size())); check(b.rings.size()<=a.rings.size(),"a fence for who lives above it",double(b.rings.size()),double(a.rings.size()));
    { bool same=b.sites.size()==g.sites.size(); for (std::size_t i=0;same && i<b.sites.size();++i) same=b.sites[i].x==g.sites[i].x && b.sites[i].floor==g.sites[i].floor; check(same,"another place at the second time"); }
    for (const auto* t:{&a,&b,&d,&f}) for (const auto& s:t->sites) { check(s.floor>=0 && s.floor<24 && (s.floor==0)==(s.on+s.posts==0),"hangs on nothing",s.floor,s.on+s.posts); for (const auto& o:t->sites) if (o.id>s.id && std::min(s.to,o.to)-std::max(s.from,o.from)>1e-6 && std::hypot(s.x-o.x,s.y-o.y)<1) check(s.floor>=o.floor+o.high || o.floor>=s.floor+s.high,"two at one spot",s.id,o.id); }
    const auto say=[](const char* who, const Seen& s, const Told& t) { std::printf("  %-22s %3d houses, %3d up, highest %4.1f m, %2d over others, %3zu ways, %zu rings\n",who,s.homes,s.up,s.high,s.over,t.ways.size(),t.rings.size()); }; say("walks, 66 kg",A,a); say("flies, 12 kg",B,b); say("heavy, 500 kg",C,c); say("climbs, 8 kg, 0.25 g",D,d); say("stays put",E,e); say("flies, a small clump",F,f);
    std::printf("%.1f s\n",std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count()); if (bad) return 1; std::puts("ok"); return 0;
}
