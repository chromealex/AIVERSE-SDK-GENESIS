// A people comes to its houses by itself (src/Shelter.h, docs/shelter.md): the same numbers give the same house, no house where none is wanted, and what is known
// of building on the Earth comes out unasked: no high house of mere earth, thicker walls in the cold, less height where weight is great, storeys where land is dear.
//   c++ -std=c++20 -O2 -Isrc tests/Shelter.cpp -o shelter && ./shelter       --tell prints the houses
#include "Shelter.h"
#include <chrono>
#include <cstdio>
#include <cstring>

using namespace aiverse::genesis; using namespace aiverse::genesis::shelter;

namespace {
int bad=0;
void check(bool ok, const std::string& what) { if (!ok) { ++bad; std::printf("FAIL %s\n",what.c_str()); } }
struct World { std::string name; Ground ground; double tilt=23, year=365; kindred::Traits folk; };
Ground ground(double G, double radius, double age, double pa, double oxygen, double warm, double rain, double cloud, double flux, double day, double red) { Ground g; g.gravityG=G; g.radius=radius*1e3; g.ageGyr=age; g.airPa=pa; g.molar=.029; g.oxygenPermille=oxygen; g.warmC=warm; g.rainMm=rain; g.cloud=cloud; g.flux=flux; g.dayHours=day; g.red=red; g.mats=1; g.rock=.15; return g; }
kindred::Traits folk(const Ground& g, double tall, double kg, double girth, bool fire, double food, double load, double walk) { kindred::Traits f; f.present=true; f.gravity=g.gravityG; f.warmC=g.warmC; f.heightM=tall; f.massKg=kg; f.girth=girth; f.fire=fire; f.band=40; f.foodKgDay=food; f.loadKg=load; f.walkMps=walk; return f; }
World world(std::string name, Ground g, double tilt, double year, kindred::Traits f) { return {std::move(name),g,tilt,year,f}; }
struct Set { Craftwork work; Place place; Body body; Fit fit; Asked ask; explicit Set(const World& w) : work(nation::craftwork(w.ground)), place(shelter::place(work.ground,w.tilt,w.year)), body(shelter::body(w.folk)), fit(fitted(w.folk,place,w.ground.flux)) { ask.ease=fit.judge(); } Set(const Set&)=delete;
    Time time(Era e, double watts, int people) const { return shelter::time(work,body,e,watts,people); } };
}

int main(int argc, char** argv) {
    const bool tell=argc>1 && !std::strcmp(argv[1],"--tell");
    std::vector<World> all; { auto g=ground(.744,5224,5,80000,200,17,361,.31,1.004,19,3); all.push_back(world("Vihor",g,31,280,folk(g,1.44,33,.92,true,1.02,18.7,1.07))); g=ground(.579,4587,6,220000,220,23,769,.45,.857,31,1.6); all.push_back(world("Aera",g,18,207,folk(g,2.33,117,.85,false,2.61,55.8,1.24))); g=ground(.333,3823,4,90000,350,16,693,.43,.859,40,.3); all.push_back(world("Lethe",g,12,293,folk(g,2.75,121,.67,false,2.68,99,1.02))); }
    static constexpr double watts[]{100,160,460,1700,2900,3400,3700,4000,4700}; static constexpr int people[]{41,700,15000,180000,1100000,1600000,2200000,3000000,4000000};
    // The history of three peoples, each step from the house of the parents.
    double longest=0; int rose=0; for (const auto& w:all) { const Set s(w); Parts at, again; int first=0, last=0; for (int e=0;e<9;++e) {
            const auto t=s.time(Era(e),watts[e],people[e]); const auto from=std::chrono::steady_clock::now(); const auto f=seek(s.place,s.body,t,at,s.ask); longest=std::max(longest,std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-from).count()); const auto g=seek(s.place,s.body,t,again,s.ask);
            const std::string where=w.name+", step "+std::to_string(e); check(f.parts==g.parts && f.sum.net==g.sum.net,where+": the same numbers, another house"); at=f.parts; again=g.parts; check(!f.parts.nothing() && f.sum.net>f.nothing,where+": a house that is worth nothing"); check(f.view.no==No::None && f.view.storeyM>=.6*s.body.heightM && f.view.perHead>=s.body.lie()*.99 && f.view.heads>=s.body.kin,where+": they do not fit in");
            double before=f.nothing; for (const auto& k:f.steps) check(k.won>0,where+": a step that loses"); (void)before; for (int i=0;i<kFabrics;++i) check(f.view.kg[std::size_t(i)]==0 || t.price[std::size_t(i)]<kNone,where+": built of what they do not have");
            for (const auto& r:rivals(s.place,s.body,t,f,s.ask)) if (r.no==No::None) check(r.loses>-std::max(1.,(f.sum.net-f.nothing)*.004),where+": a better neighbour was left: "+kGenes[r.gene].id);
            // The parts for a scene: finite, holes in something that is there, the way in first, all under the height told.
            const auto b=building(f.view,7,w.folk.fire); int ways=0; for (std::size_t i=0;i<b.parts.size();++i) { const auto& p=b.parts[i]; check(p.of<int(i),where+": a part stands on a later one"); check(p.long_>0 && p.wide>0 && p.thick>0 && p.radius>0,where+": a part without size"); if (p.kind==::genesis::world::building::Kind::Hole) { check(p.of>=0,where+": a hole in nothing"); ways+=p.use==::genesis::world::building::Use::Way; } } check(ways==1,where+": "+std::to_string(ways)+" ways in"); check(b.parts.size()<900,where+": too many parts");
            const auto o=option(f.view); weigh::Purse purse; purse.spare=t.spare; purse.patience=t.patience; purse.ease=t.ease; purse.charm=t.charm; const auto worth=weigh::worth(o,purse); check(std::fabs(worth.net*kHours/o.heads-f.sum.net)<1e-6*std::max(1.,std::fabs(f.sum.net)),where+": Weigh.h counts it differently"); check(option(f.view).id!=0,where+": no number");
            if (tell) { std::printf("%s: %s\n",where.c_str(),describe(f.view).en.c_str()); for (const auto& k:f.steps) std::printf("    +%.0f h, %s\n",k.won,because(k.by).en); }
            if (e==2 || e==4 || e==8) { const auto c=town(s.place,s.body,t,at,s.ask); check(c.rings.size()==8 && c.radiusM>50 && c.radiusM<3e4,where+": a town of an odd size"); check(c.streets,where+": a town without streets"); const auto &in=c.rings.front(), &out=c.rings.back(); check(in.perKm2>2*out.perKm2,where+": as dense at the edge as in the middle"); check(in.view.storeys>=out.view.storeys,where+": higher at the edge"); (e==2 ? first : last)=in.view.storeys; if (tell) std::printf("  town of %d, radius %.0f m, middle %d storeys, %.0f on a km2, street %.1f m\n",people[e],c.radiusM,in.view.storeys,in.perKm2,c.streetM); }
        } check(last>=first && last>=3,w.name+": the town never grew up"); rose+=last>first; }
    check(rose>=2,"towns of the machine age are no higher than the first ones");       // light Lethe with its living tissue builds high from the first town on
    std::printf("longest search %.1f ms\n",longest); check(longest<400,"too slow for a phone");

    // Looks: they sway the choice, never past what they are worth; where nobody cares, nothing changes. A house stays a house and does not cost more than it gives.
    int swayed=0; for (const auto& w:all) { const Set s(w); taste::World seen; seen.rainMm=w.ground.rainMm; seen.cloud=w.ground.cloud; const auto likes=taste::folk(w.folk,taste::kinOf(w.folk,w.ground.rainMm),seen); const Looks looks{likes.innate}; auto ask=s.ask; ask.charm=looks.judge(); for (int e:{0,1,4,8}) {
            auto t=s.time(Era(e),watts[e],people[e]); const auto bare=seek(s.place,s.body,t,{},s.ask), cold=seek(s.place,s.body,t,{},ask); check(bare.parts==cold.parts,w.name+": looks change a house of those who care for none"); t.charm=likes.weight; const auto f=seek(s.place,s.body,t,{},ask), g=seek(s.place,s.body,t,{},ask); check(f.parts==g.parts && f.sum.net==g.sum.net,w.name+": the same taste, another house"); check(!f.parts.nothing() && f.view.charm>=0 && f.view.charm<=1,w.name+": a mark out of its range"); swayed+=!(f.parts==bare.parts);
            const double most=t.charm*t.spare*kHours; check(bare.sum.net-(f.sum.net-f.sum.charm)<=most+bare.sum.net*.05,w.name+": more given up for looks than they are worth"); if (tell) std::printf("%s, step %d, looks worth up to %.0f h, mark %.2f from %.2f, use given up %.0f h: %s\n",w.name.c_str(),e,most,f.view.charm,taste::form(Looks::form(bare.view),likes.innate),bare.sum.net-(f.sum.net-f.sum.charm),describe(f.view).en.c_str()); } }
    check(swayed>0,"looks never sway a choice");

    // A search that takes one or two parts at a time might stop short of the best: begin it at many other houses and compare.
    { const Set s(all[0]); const auto t=s.time(Era::Shaped,460,15000); const auto f=seek(s.place,s.body,t,Parts{},s.ask); double best=f.sum.net; std::uint64_t x=88172645463325252ull; const auto roll=[&](int n) { x^=x<<13; x^=x>>7; x^=x<<17; return int(x%std::uint64_t(n)); }; int begun=0;
      for (int k=0;k<200000 && begun<40;++k) { Parts q; for (const auto& g:kGenes) q.*g.at=std::int8_t(g.low+roll(g.high-g.low+1)); q=detail::settle(q); if (measure(s.place,s.body,t,q,s.ask).no!=No::None) continue; ++begun; best=std::max(best,seek(s.place,s.body,t,q,s.ask).sum.net); } std::printf("from nothing %.0f, best of %d other beginnings %.0f\n",f.sum.net,begun,best); check(begun==40 && f.sum.net-f.nothing>.93*(best-f.nothing),"the search stops far from the best"); }

    // Who needs no house builds none.
    { auto w=all[1]; const Set s(w); Place mild=s.place; mild.warmC=27; mild.seasonC=0; mild.dayC=.5; mild.sunK=0; mild.rainMm=0; mild.beasts=0; mild.windMps=1; const auto t=s.time(Era::Wander,150,40); Asked ask; const auto f=seek(mild,s.body,t,Parts{},ask); check(f.parts.nothing(),"a house where nothing asks for one: "+describe(f.view).en); const auto c=cheapest(mild,s.body,t,ask); check(c.sum.net<f.sum.net && c.view.hours>0,"what it would have cost is not told"); }
    // Cold, weight and rain, one at a time.
    { const Set s(all[0]); const auto t=s.time(Era::Rooted,160,700); const auto loss=[&](double warm) { Place p=s.place; p.warmC=warm; return seek(p,s.body,t,Parts{},s.ask).view.gain[int(Gain::Warm)]; }; check(loss(2)>loss(17),"a house warms no more in the cold"); }
    // By strength alone, whatever it is worth: how high can each stuff go?
    { const Set s(all[0]); const auto most=[&](Fabric f, double gravity) { auto t=s.time(Era::Ships,4700,4000000); Place p=s.place; p.gravity=gravity; int best=0; for (int n=0;n<14;++n) for (int k=0;k<5;++k) for (int c=0;c<10;++c) for (int span=3;span<8;++span) for (int frame:{-1,int(f)}) { Parts q; q.wall=std::int8_t(f); q.cover=std::int8_t(f); q.frame=std::int8_t(frame<0 || !matter(frame).rod ? -1 : frame); q.top=matter(int(f)).pull>1e6 ? 1 : 2; q.sides=4; q.round=0; q.span=std::int8_t(span); q.cells=std::int8_t(c); q.storeys=std::int8_t(n); q.thick=std::int8_t(k); q.tall=2; q.room=3; if (measure(p,s.body,t,q).no==No::None) best=std::max(best,int(kStoreys[n])); } return best; };
      const int earth=most(Fabric::Earth,9.81), light=most(Fabric::Cast,3.3), home=most(Fabric::Cast,9.81), heavy=most(Fabric::Cast,29.4); std::printf("storeys that stand: earth %d, poured %d at a third of our weight, %d at ours, %d at three times\n",earth,light,home,heavy); check(earth<=2,"a tower of earth"); check(light>=home && home>=heavy && light>heavy && home>=10,"weight does not lower towers"); }
    // Dear land drives up, and rich air keeps dry stems from towns.
    { const Set s(all[0]); const auto t=s.time(Era::Ships,4700,4000000); int before=0; Parts at; for (double land:{0.,30.,200.,1500.}) { Asked a=s.ask; a.landHours=land; const auto f=seek(s.place,s.body,t,at,a); at=f.parts; check(f.view.storeys>=before,"dear land, lower houses"); before=f.view.storeys; } check(before>=7,"land without price at the middle");
      Parts q; q.wall=std::int8_t(Fabric::Earth); q.sides=4; q.cover=std::int8_t(Fabric::Brush); q.frame=std::int8_t(Fabric::Pole); q.top=2; q.span=6; q.gap=3; q.room=2; Place p=s.place; const auto u=s.time(Era::Shaped,460,15000); const auto usual=measure(p,s.body,u,q); p.oxygen=.35; const auto rich=measure(p,s.body,u,q); check(usual.no==No::None && rich.keep>usual.keep*2,"rich air does not burn: "+std::to_string(int(usual.no))+", "+std::to_string(usual.keep)+" and "+std::to_string(rich.keep)); }
    std::printf("%s\n",bad ? "FAILED" : "ok"); return bad!=0;
}
