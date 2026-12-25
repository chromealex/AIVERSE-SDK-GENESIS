// Matter put where life gets easier (src/Cells.h, docs/cells.md): the reckoning against what a handbook says of a column and a beam, and the search on a small
// block. Nobody tells it what a roof is, so here is asked only whether what comes out stands, can be entered and pays.
//   c++ -std=c++20 -O2 -Isrc tests/Cells.cpp -o cells && ./cells
#include "Cells.h"
#include <chrono>
#include <cstdio>
#include <limits>

using namespace aiverse::genesis; using namespace aiverse::genesis::cells;
namespace {
int bad=0; void check(bool ok, const char* what, double a=0, double b=0) { if (!ok) { ++bad; std::printf("FAIL %s: %g, %g\n",what,a,b); } }
Site site(double G, double warm, double season, double day) {
    Site s; auto& p=s.place; p.gravity=9.81*G; p.warmC=warm; p.seasonC=season; p.dayC=day; p.quake=0; p.stormMps=0; p.rainMm=700; auto& t=s.time; t.stay=.3; t.foodHours=.9*3000/(100*3.156e7/1e6); t.fuelHours=.1; t.spare=1; t.haulKm=.4; s.people=8; Hands h; h.plants=true; h.fire=true; s.have=stuffs(h,s.body.heightM/4.5,t.fuelHours); return s; }
int find(const Site& s, Kind k) { for (std::size_t i=0;i<s.have.size();++i) if (s.have[i].kind==k && !s.have[i].own && s.have[i].tight) return int(i)+1; return 0; }
void box(Block& b, int x0, int x1, int y0, int y1, int z0, int z1, int k) { for (int z=z0;z<=z1;++z) for (int y=y0;y<=y1;++y) for (int x=x0;x<=x1;++x) b.s[std::size_t(b.at(x,y,z))]=std::uint8_t(k); }
}
int main() {
    const auto s=site(1,10,8,6); const int cob=find(s,Kind::Cob), thatch=find(s,Kind::Thatch); const Block bare=ground(s,16,10,5); const int g=bare.ground; const auto& m=s.have[std::size_t(cob-1)]; const double c=bare.c;
    { const auto v=judge(s,bare); check(v.net==0 && v.over==0 && v.sleepers==0,"untouched ground is worth something",v.net); }
    // A column: its foot carries its weight. The stress in the lowest brick is that of its middle.
    { auto b=bare; const int high=7; box(b,6,9,6,9,g,g+high-1,cob); Fields f; double worst=0; detail::stands(s,b,f,2000,worst); const double load=f.load[std::size_t(b.at(7,7,g+1))], want=1.5*(m.dense*9.81*(high-1)*c+600)/m.press; check(load>want*.8 && load<want*1.35,"weight on the foot of a column",load,want); }
    // A slab laid over a gap: pull on its under side as in a beam held at both ends, w L2/24 in the middle. One brick through its depth shows a quarter too little of it.
    { auto b=bare; box(b,2,4,3,12,g,g+2,cob); box(b,11,13,3,12,g,g+2,cob); box(b,2,13,3,12,g+3,g+3,cob); Fields f; double worst=0; const double over=detail::stands(s,b,f,2000,worst); const double w=m.dense*9.81*c+600, L=6*c, pull=w*L*L/24*6/(c*c)*1.5/m.pull; check(worst>pull*.5 && worst<pull*2,"pull in a slab",worst,pull); (void)over;
      auto heavy=site(3,10,8,6); double more=0; Fields q; detail::stands(heavy,b,q,2000,more); check(more>worst*2,"weight does not matter",more,worst); auto cut=b; box(cut,6,9,3,12,g+3,g+3,0); double less=0; Fields r; detail::stands(s,cut,r,2000,less); check(less<worst*1.6,"a shorter reach is not easier",less,worst); }
    { auto b=bare; box(b,6,8,6,8,g+4,g+4,cob); const auto v=judge(s,b); check(v.loose==9,"what hangs on nothing",v.loose); }
    // A closed room: nobody gets in, so it is worth nothing. With a way in it is warmer than the night, darker than the day; a hole over it lets in light and lets out smoke.
    auto shut=bare; box(shut,4,11,4,11,g,g+4,cob); box(shut,5,10,5,10,g,g+3,0); check(judge(s,shut).sleepers<=0 || judge(s,shut).net<0,"a room without a way in",judge(s,shut).net);
    auto room=shut; box(room,4,4,7,8,g,g+2,0); const auto in=judge(s,room); check(in.sleepers>=3,"nobody gets in",in.sleepers); check(in.nightC>s.place.warmC-.7*s.place.seasonC-s.place.dayC+4,"not warmer than the night",in.nightC); check(in.noonC<s.place.warmC+.7*s.place.seasonC+s.place.dayC+s.place.sunK,"no shade",in.noonC);
    { auto lit=room; box(lit,7,8,7,8,g+4,g+4,0); const auto w=judge(s,lit); check(w.lux>in.lux*1.5,"a hole lets in no light",w.lux,in.lux); check(w.need[int(Need::Smoke)]>=in.need[int(Need::Smoke)],"smoke stays under a hole",w.need[int(Need::Smoke)],in.need[int(Need::Smoke)]); check(w.need[int(Need::Rain)]<in.need[int(Need::Rain)],"it does not rain in",w.need[int(Need::Rain)]); check(w.need[int(Need::Warm)]<in.need[int(Need::Warm)]+1e-6 || w.nightC<=in.nightC,"a hole keeps warm",w.nightC,in.nightC); }
    { auto straw=room; for (auto& k:straw.s) if (k==cob) k=std::uint8_t(thatch); const auto w=judge(s,straw); check(w.nightC>in.nightC-2 && w.kg<in.kg*.2,"straw against earth",w.nightC,in.nightC); }
    // The search: the same seed, the same thing; what is given back stands, pays and is entered.
    { const auto from=std::chrono::steady_clock::now(); const auto small=ground(s,14,9,5); const auto a=live(s,small,3,2500,300); const double sec=std::chrono::duration<double>(std::chrono::steady_clock::now()-from).count(); const auto b=live(s,small,3,2500,300); check(a.block.s==b.block.s && a.verdict.net==b.verdict.net,"the same seed, another thing"); check(a.verdict.net>0 && a.verdict.over==0 && a.verdict.loose==0 && a.verdict.sleepers>1,"nothing that pays was found",a.verdict.net,a.verdict.sleepers);
      const auto o=mass(s,a.block,1); check(o.good(),"cells for a scene"); std::printf("2500 trials %.1f s; net %.0f h a year for %.0f sleepers, %d acts, %.1f m3 dug, %.1f m3 laid\n",sec,a.verdict.net,a.verdict.sleepers,int(a.recipe.size()),a.verdict.dug,a.verdict.laid); }
    // The same people with little time: in a week no house gets done, so they dig and lay less.
    { auto roam=s; roam.time.stay=.02; roam.time.spare=.1; const auto small=ground(s,14,9,5); const auto a=live(roam,small,3,1200,150,0); check(a.verdict.build<=roam.people*.1*3000*.02,"a house for a week",a.verdict.build); check(judge(s,room).waits>0,"built in no time"); }
    // Goods and no sleepers: a covered pit keeps more than an open one, and nothing is kept in the open.
    { auto keep=s; keep.sleeps=0; keep.store={6,4000}; auto pit=bare; box(pit,5,9,5,9,g-4,g-1,0); box(pit,10,11,6,8,g-2,g-1,0); auto lid=pit; box(lid,4,9,4,10,g,g,cob); const auto a=judge(keep,pit), d=judge(keep,lid); const auto K=std::size_t(Need::Keep); check(d.sleepers==0 && d.need[K]>a.need[K]*1.5 && d.need[K]<4000,"a lid keeps nothing",d.need[K],a.need[K]); check(judge(s,lid).need[K]==0,"goods that are not there"); }
    // No oven, no glass, whatever they know; a spade that is ten times faster digs for less.
    { Hands h; h.fire=true; h.heat=9; const auto has=[&](Kind k) { for (const auto& q:stuffs(h,.3)) if (q.kind==k) return true; return false; }; check(has(Kind::Glass),"glass by what they know"); h.hotK=1200; check(has(Kind::Fired) && !has(Kind::Glass) && !has(Kind::Concrete),"glass out of a cold oven"); h.hotK=1500; h.sheetM=0; check(!has(Kind::Glass),"a sheet nobody can make");
      auto quick=s; quick.time.digs=10; auto pit=bare; box(pit,5,9,5,9,g-3,g-1,0); check(judge(quick,pit).build<judge(s,pit).build*.2,"a good spade"); auto dear=s; dear.landHours=5; check(judge(dear,room).cost>judge(s,room).cost+5*50*c*c,"land for nothing"); }
    // Glass: it bends as a sheet, wants a frame within half a pane, lets the sun in and keeps its heat, lets the night in and all eyes. A small pane in a wall holds.
    { auto g_=site(1,16,6,8); Hands h; h.fire=h.plants=h.trees=true; h.heat=4; g_.have=stuffs(h,g_.body.heightM/4.5); g_.time.people=500; const int glass=find(g_,Kind::Glass), earth=find(g_,Kind::Cob), cane=find(g_,Kind::Woven); const auto hut=[&](int wall, int roof) { auto b=bare; box(b,4,11,4,11,g,g+3,wall); box(b,4,11,4,11,g+4,g+4,roof); box(b,5,10,5,10,g,g+3,0); box(b,4,4,7,8,g,g+2,0); return b; };
      const auto clear=judge(g_,hut(glass,glass)), dark=judge(g_,hut(earth,cane)); check(clear.over>50,"a house of bare glass stands",clear.over); check(clear.noonC>dark.noonC+8,"no heat under glass",clear.noonC,dark.noonC); check(clear.noonC-clear.nightC>dark.noonC-dark.nightC+8,"glass keeps the day even",clear.noonC-clear.nightC,dark.noonC-dark.nightC); check(clear.need[std::size_t(Need::Seen)]<.5*dark.need[std::size_t(Need::Seen)],"nobody sees in",clear.need[std::size_t(Need::Seen)],dark.need[std::size_t(Need::Seen)]);
      auto pane=hut(earth,earth), wide=pane; box(pane,11,11,7,7,g+1,g+1,glass); box(wide,11,11,5,10,g,g+3,glass); const auto worst=[&](const Block& b) { Fields f; double w=0, most=0; detail::stands(g_,b,f,2000,w); for (int i=0;i<b.size();++i) if (b.s[std::size_t(i)]==glass) most=std::max(most,double(f.load[std::size_t(i)])); return most; }; check(worst(wide)>worst(pane)*2,"a wall of glass holds like a pane",worst(wide),worst(pane)); }
    // Wet ground: a pit under water has to be bailed for ever, and earth full of rain bears less.
    { auto wet=s; wet.place.waterM=.3; auto dry=s; dry.place.waterM=50; auto pit=bare; box(pit,5,9,5,9,g-4,g-1,0); check(judge(wet,pit).cost>judge(dry,pit).cost+3,"a pit under water costs nothing",judge(wet,pit).cost,judge(dry,pit).cost); Hands h; check(stuffs(h,c,.1,dig::Kind::Loam,2300)[0].press<stuffs(h,c)[0].press*.7,"wet earth as strong as dry"); }
    // What fell apart before must not make the next one stand: a wide hollow under half a metre of earth comes down, whatever was reckoned before it.
    { auto cave=bare; box(cave,2,13,2,13,g-4,g-2,0); box(cave,2,3,7,8,g-1,g-1,0); const double first=judge(s,cave).over; auto bits=bare; box(bits,5,9,5,9,g+4,g+4,cob); Fields f; f.u.assign(1,0); double w=0; for (int k=0;k<3;++k) detail::stands(s,bits,f,4000,w); for (auto& q:f.u) q=std::numeric_limits<float>::infinity(); detail::stands(s,bits,f,50,w); f.w=f.u; const double again=judge(s,cave).over; Fields bad_; judge(s,cave,bad_,20); for (auto& q:bad_.u) q=std::numeric_limits<float>::quiet_NaN(); const double third=judge(s,cave,bad_,400).over; check(first>10 && again==first && third>10,"a hollow that ought to fall",first,again); }
    // Where nothing hurts, hands stay idle: warm nights, no sun, no rain, no beasts, thick air.
    { auto mild=site(1,26,0,.5); mild.place.rainMm=0; mild.place.sunK=0; mild.place.beasts=0; mild.place.column=5000; mild.place.windMps=.5; mild.time.indoor=0; mild.time.ease=0; mild.time.people=8; const auto k=live(mild,ground(mild,12,8,4),5,300,50); check(k.verdict.net<30,"built where nothing is wanted",k.verdict.net); }
    std::puts(bad ? "FAILED" : "ok"); return bad!=0;
}
