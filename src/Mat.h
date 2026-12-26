#pragma once
// GENESIS, a living cover on the ground round a settlement: a film of microbes and threads, fed by those who live on it. Who needs one, and what for, is not said anywhere: it is reckoned.
//
//   const auto v=mat::judge(folk,place);  v.any       // it gives them more hours than it asks; v.net: hours a year for each of them, v.hours[Gain], v.why: what it is for, or what is against it
//   const auto b=mat::grow(v,land,mouths,ways,years);  // where it lies: how thick, how wet, and the veins that carry its food, on a map of kSide x kSide
//
// What pulls where, all in hours of their own work a year for each head:
//   food       a film is eaten whole, a plant mostly is not; threads turn stems and droppings into something to eat
//   drag       who drags a belly over the ground spends most of its strength on rubbing: slime takes that away
//   drink      who never leaves its place gets water and salts only as far as its roots go, or as far as threads go
//   dust       trodden ground blows away in the wind, a film holds it
//   warmth     what is digested gives heat
//   against    work to bring its food and to clean it; footing; sickness; and others who eat what one has fed. A bed of one's own is a garden, not a cover: only who feeds and eats together has one ground
//
// How it lies: food spreads from where it is put down and is used up on the way, so the cover ends where hunger or drought ends it. Veins are not drawn: tubes that carry much widen, idle ones waste away (Tero and others,
// Science 327, 439, 2010), and a net is left. Physics: light, heat of water, rubbing. Estimates are marked GIVEN and kept in docs/given.md. No engine, no files, no chance but a seed.
#include "DetMath.h"
#include "Fare.h"
#include "Hive.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <vector>

namespace aiverse::genesis::mat {
using nation::Said;
enum class Moves : std::uint8_t { Walks, Crawls, Stays, Flies, Swims, Floats };
/// minds: bodies to one mind; whole: a house has one mother, all in it are her children, eat where the food lies and tend it as one; band: how many know each other as their own, of one mother her whole house, and to the next house they are strangers like any other; fire: it keeps them warm.
struct Folk { double kg=65, foodW=110, wideM=.45, loadKg=22, walkMps=1.3, band=30, people=1000; int minds=1, legs=2; Moves moves=Moves::Walks; bool whole=false, crust=false, basks=false, fire=true, meat=false; };
/// wind: of an ordinary day; waterKm: to the nearest stream; under: on the floor of the sea.
struct Place { nation::Ground ground; double starK=5772, windMps=3.6, waterKm=1; bool under=false; };

enum class Gain : std::uint8_t { Food, Drag, Drink, Dust, Warmth, Feeding, Footing, Sickness, Shared, count }; inline constexpr int kGains=int(Gain::count);      // from Feeding on: against it
enum class Why : std::uint8_t { Food, Drag, Drink, Dust, Warmth, Dry, Cold, Hot, NoAir, NoGround, Shared, Footing, Sickness, Work, count };
inline constexpr std::array<Said,int(Why::count)> kWhySaid{{{"кормит их","it feeds them"},{"по нему ползут почти без трения","they glide over it almost without rubbing"},{"приносит воду и соли тем, кто не сходит с места","it brings water and salts to those who never leave their place"},{"держит пыль","it holds the dust"},{"греет","it warms them"},
    {"слишком сухо: плёнка высыхает","too dry: a film dries out"},{"слишком холодно: он почти не растёт","too cold: it hardly grows"},{"слишком жарко: он сваривается","too hot: it cooks"},{"нечем дышать: он гниёт","no oxygen: it rots"},{"они не живут на земле","they do not live on the ground"},
    {"каждый кормит только своё: выходят грядки, а не покров","each feeds only what is theirs: that makes gardens, not a cover"},{"на мокром скользко, а дают поля больше","it is slippery, and fields give more"},{"на мокрой плёнке болеют","they fall ill on a wet film"},{"кормить его дороже, чем он даёт","it costs more to feed than it gives"}}};
struct Verdict {
    bool any=false, lit=false; Why why=Why::Work; double net=0; std::array<double,kGains> hours{};      // lit: it lives on light too, else only on what is brought
    double m2=0, bringW=0, foodW=0, share=0, wet=0, quick=0, thickM=0, frontM=0, warmK=0, byLight=0; double canW=0;      // for each head: ground under it, W of plants brought, W eaten; share: of their food; wet, quick: 0..1 against the best; frontM: metres a year at its edge; byLight: 0..1, how much of it light has made; canW: W/m2 it digests where food is plenty
};

namespace detail {
constexpr double kPi=3.14159265358979, kYearH=3000, kYearS=31557600;
inline double exp(double x) { return dmath::exp(std::clamp(x,-600.,600.)); }
inline double pow(double x, double y) { return x>0 ? exp(y*dmath::log(x)) : 0; }
inline double ramp(double a, double b, double v) { const double t=std::clamp((v-a)/(b-a),0.,1.); return t*t*(3-2*t); }
// GIVEN(mat-life): a thread turns a quarter of dry stems into itself, digests at most 8 W/m2 in our air, doubles its haste with ten degrees and creeps 12 m a year at its best; to come out of the microbes of the planet (Microfauna.h).
constexpr double kYield=.25, kDigestW=8, kCreepM=12;
// GIVEN(mat-slime): slime halves what dries off a film; dry skin rubs with half of the weight, slimed with a seventh, as snails and snakes were measured.
constexpr double kSlime=.5, kDry=.5, kSlid=.15;
// GIVEN(mat-germs): sixty hours a year ill for bare soft feet on a wet warm film among a thousand strangers; a house of one mother cleans it, as ants do with their fungus, and a third is left.
constexpr double kIll=60;
// GIVEN(mat-shared): what one feeds others eat too; for every e-fold of strangers over one's own band half a share is lost.
constexpr double kShared=.5;
/// How fast it lives at T, 0..1: twice as fast for ten degrees up to 32, frozen below zero, cooked above 48.
inline double haste(double T) { return pow(2,(std::min(T,32.)-32)/10)*ramp(-3,3,T)*(1-ramp(38,50,T)); }
/// Hours a year that a watt of food costs them without a cover: a field turned every year (Fare.h), and never more than they have.
inline double price(const Folk& f, const Place& p) {
    double h=.6*kYearH; const auto& g=p.ground; const auto q=fare::field(g,1e12,2e12,fare::Sown,false,2,f.foodW); if (!p.under && q.no==weigh::No::None && f.moves!=Moves::Stays) h=std::min(h,q.tilledM2*4*.15*2e5/fare::kYearHand*kYearH/std::max(f.foodW/110,.05)*std::clamp(std::sqrt(g.gravityG),.5,2.));
    const auto w=fare::field(g,1e12,2e12,0,p.under,2,f.foodW); if (w.no==weigh::No::None) h=std::min(h,kYearH*std::clamp(.22/std::sqrt(std::max(g.grow,.02)),.15,.6)); return std::max(h,.08*kYearH)/f.foodW;
}
} // namespace detail

inline Verdict judge(const Folk& f, const Place& p) {
    using namespace detail; Verdict best; best.net=-1e18; const auto& g=p.ground; const auto no=[&](Why w) { Verdict v; v.why=w; return v; };
    if (f.moves==Moves::Floats || (f.moves==Moves::Flies && g.gravityG*f.kg<1)) return no(Why::NoGround); const double o2=g.airPa*g.oxygenPermille/1000/21200; if (o2<.05) return no(Why::NoAir);
    const double light=1361*g.flux/4*(1-.6*g.cloud)*(p.under ? .2 : 1), use=std::min(1.3,hive::band(p.starK,4e-7,p.starK<4000 ? 9e-7 : 7e-7)/.37), quick=haste(g.warmC);
    // What dries off wet ground in a year: light that becomes vapour, more of it in warmth and wind.
    const double dries=p.under ? 0 : light*.5*12.9*std::clamp(.40+.0145*g.warmC,.2,.95)*1.1*(.7+.3*std::min(p.windMps/3.6,3.))*kSlime, rained=p.under ? 1 : std::min(1.,g.rainMm/std::max(dries,1.)), gap=5*std::clamp(900/std::max(g.rainMm,20.),.4,12.)*dries/365;      // gap: mm that dry off between two rains
    if (g.warmC<-1) return no(Why::Cold); if (g.warmC>49) return no(Why::Hot); if (rained<.12) return no(Why::Dry);
    const bool one=f.whole; const double strangers=std::max(1.,f.people/std::max(f.minds,1)/std::max(f.band,1.)), share=1/(1+kShared*dmath::log(strangers)), gut=f.meat ? .35 : f.crust ? .8 : .75, costly=price(f,p);
    const bool walks=f.moves==Moves::Walks, drags=f.moves==Moves::Crawls, rooted=f.moves==Moves::Stays; const double waste=.15*f.foodW, dense=17e6, fresh=1.7e6, leaf=light*fare::kLeaf*std::max(g.grow,.02)*use; const double soft=f.crust ? .3 : 1;
    for (int i=0;i<18;++i) for (int j=0;j<(rooted ? 1 : 7);++j) {
        Verdict v; double wet=rained; const double a=3*pow(1.45,i), x=j ? .25*pow(1.6,j-1)*f.foodW : 0; v.m2=a; v.bringW=x; v.quick=quick; double film=0, fed=0;
        // A thick film keeps the rain till the next one, a thin one is dry in a day; how thick it is hangs on how wet it is: a few rounds and it stands.
        for (int k=0;k<6;++k) { film=light*fare::kLeaf*.5*use*.6*wet*std::min(1.,quick*1.5)*(1-.5*g.trees); fed=std::min(waste+x,kDigestW*std::min(o2,2.)*quick*wet*a); v.thickM=std::clamp((film+kYield*fed/a)*1.2e7/std::max(quick,.15)/(fresh*1000),.0005,.25); if (!p.under) wet=.5*wet+.5*rained*(1-exp(-(900*v.thickM+2)/std::max(gap,.01))); } v.wet=wet;
        const double trod=walks ? std::min(.7,4*std::sqrt(f.kg*g.gravityG/65)/a) : 0, grown=(film*a*(1-trod)+kYield*fed)*(1-trod*.5); v.lit=film*a>kYield*fed; v.byLight=film*a/std::max(film*a+kYield*fed,1e-12); auto& h=v.hours; const auto at=[&](Gain k) -> double& { return h[std::size_t(k)]; };
        const double ate=std::min(rooted ? 0 : .85*f.foodW,grown*.6*gut); v.foodW=ate*share; v.share=v.foodW/f.foodW; at(Gain::Food)=ate*costly; at(Gain::Shared)=-ate*costly*(1-share);
        // Two kilometres of an errand a day on the belly; muscles give back a quarter of what they eat.
        const double cover=std::min(1.,a*(one ? 1 : .7)/std::max(6*f.wideM*f.wideM,8.)); if (drags) at(Gain::Drag)=f.kg*g.gravityG*9.81*(kDry-kSlid)*2000/.25/86400*costly*cover*std::min(1.,wet*1.3);
        if (rooted) at(Gain::Drink)=.3*kYearH*cover*(1-.6*ramp(400,1800,g.rainMm))*wet;
        const double storm=std::clamp(pow(p.windMps/3.6,3)*ramp(900,150,g.rainMm)*(1-g.trees),0.,3.); if (!p.under) at(Gain::Dust)=.02*kYearH*storm*cover*std::min(1.,wet*2.5)*soft;
        v.warmK=(1-kYield)*fed/a/6; if (g.warmC<16 && !p.under) at(Gain::Warmth)=.012*v.warmK*f.foodW*costly*(f.fire ? .3 : 1);
        // Its food is cut and carried in from all round, the farther the more of them there are; who carries food out brings a load of it back, for more they walk, and they scrape it off by hand, or lick it where it lies if they eat together.
        const double wide=std::sqrt(f.people*(x/std::max(leaf*.4,1e-3)+a)/kPi)*.67, kg=x*kYearS/dense/.9, trip=f.moves==Moves::Flies ? 2*wide/8 : 2*wide/std::max(f.walkMps,.05), handy=65/std::max(f.kg,8.), out=trip*std::sqrt(a/(x/std::max(leaf*.4,1e-3)+a));
        at(Gain::Feeding)=-(kg*.03*handy+kg/std::max(f.loadKg,.5)*trip/3600+(rooted ? 0 : std::max(0.,ate*kYearS/fresh-kg)/std::max(f.loadKg,.5)*out/3600)+(one || drags ? .25 : 1)*ate*kYearS/fresh/20*handy+a*(.01+.04*g.grow*(j ? exp(-x/a) : 1)));      // it is gone over three times a year, and what takes root in it is pulled out, unless it lies too thick for seeds
        at(Gain::Footing)=walks ? -.03*365*1.5*wet*(f.legs<4 ? 1 : .35)*cover*(1+std::max(0.,1/std::max(g.gravityG,.2)-1)*.3) : 0; at(Gain::Sickness)=-kIll*soft*wet*std::max(quick,.1)*std::min(2.,dmath::log(1+strangers*f.band)/6.9)*(one ? .33 : 1)*(f.moves==Moves::Flies ? .5 : 1)*cover;
        for (double q:h) v.net+=q; if (v.net>best.net) best=v;
    }
    auto& v=best; v.frontM=kCreepM*quick*v.wet; v.canW=kDigestW*std::min(o2,2.)*quick*std::max(rained,.05);
    // Nobody changes the ground they live on for a hundredth of their year.
    v.any=v.net>.02*kYearH && v.wet>=.15; int top=0, worst=int(Gain::Feeding); for (int i=0;i<int(Gain::Feeding);++i) if (v.hours[std::size_t(i)]>v.hours[std::size_t(top)]) top=i; for (int i=worst;i<kGains;++i) if (v.hours[std::size_t(i)]<v.hours[std::size_t(worst)]) worst=i;
    if (v.any) v.why=Why(top); else if (rained<.3 || v.wet<.15) v.why=Why::Dry; else if (quick<.13) v.why=g.warmC>38 ? Why::Hot : Why::Cold; else if (strangers>1.5) { Folk all=f; all.band=f.people; v.why=judge(all,p).any ? Why::Shared : worst==int(Gain::Footing) ? Why::Footing : worst==int(Gain::Sickness) ? Why::Sickness : Why::Work; } else v.why=worst==int(Gain::Footing) ? Why::Footing : worst==int(Gain::Sickness) ? Why::Sickness : Why::Work;
    return v;
}

// ---- where it lies

inline constexpr int kSide=1024, kCoarse=160;
struct Mouth { double x=0, y=0, heads=1; };      // where food is put down: a house, a hall; metres on the plane of the settlement
/// What the ground says. high: metres; NaN: nobody knows; dry: false under water; way: metres to the edge of trodden or paved ground, below zero on it.
struct Ground { std::function<double(double x, double y)> high; std::function<bool(double x, double y)> dry; std::function<double(double x, double y)> way; };
struct Bed {
    double half=0, reachM=0, deepM=0, veinM=0, coverM2=0; int veins=0;      // half: of the side of the map, metres; reachM: the farthest live ground; deepM, veinM: what 255 stands for in the first and third
    std::vector<std::uint8_t> map;                             // kSide x kSide x 4: how thick; 128+32*(metres into the nearest vein from its edge)/cell; how thick that vein is; how wet and alive, 0 dead crust
    bool empty() const { return map.empty(); }
    static const std::uint8_t* at(const std::vector<std::uint8_t>& m, double half, double x, double y) { const int i=int((x/half*.5+.5)*kSide), j=int((y/half*.5+.5)*kSide); return m.size()!=std::size_t(kSide)*kSide*4 || i<0 || j<0 || i>=kSide || j>=kSide ? nullptr : m.data()+(std::size_t(j)*kSide+std::size_t(i))*4; }
};

namespace detail {
inline std::uint32_t stir(std::uint32_t x) { x^=x>>16; x*=0x7feb352du; x^=x>>15; x*=0x846ca68bu; x^=x>>16; return x; }
inline double luck(int x, int y, std::uint32_t k) { return stir(k^stir(std::uint32_t(x)*0x9e3779b1u)^stir(std::uint32_t(y)*0xa942d51bu+7u))*0x1p-32; }
inline double noise(double x, double y, std::uint32_t k) { const double a=std::floor(x), b=std::floor(y); double u=x-a, v=y-b; u=u*u*(3-2*u); v=v*v*(3-2*v); const int i=int(a), j=int(b); return (luck(i,j,k)*(1-u)+luck(i+1,j,k)*u)*(1-v)+(luck(i,j+1,k)*(1-u)+luck(i+1,j+1,k)*u)*v; }
}

/// The cover of a settlement after so many years. It creeps out from the mouths, fast where it is wet and flat, slowly over ridges, and stops where all that is brought has been given out.
inline Bed grow(const Verdict& v, double foodW, const std::vector<Mouth>& mouths, const Ground& land, double years, double most, std::uint32_t seed) {
    using namespace detail; Bed o; double heads=0, far=0; for (const auto& m:mouths) { heads+=m.heads; far=std::max(far,std::hypot(m.x,m.y)); } if (!v.any || mouths.empty() || years<1 || heads<=0) return o;
    // They carry a sod to every new place, so it starts at all mouths at once; beyond that it goes at its own pace.
    const double feed=heads*(v.bringW+.15*foodW), wantM2=std::min(heads*v.m2,feed/std::max(v.canW*.45,1e-3)+(v.lit ? heads*v.m2*.5 : 0)), reach=std::min({std::sqrt(wantM2/kPi)*1.2+far*.35,v.frontM*years+6,most-far}); if (reach<3) return o;
    const int n=kCoarse; o.half=std::min(far+reach*1.45+4,most); const double c=2*o.half/n; const auto id=[&](int i, int j) { return std::size_t(j)*std::size_t(n)+std::size_t(i); }; const auto xy=[&](int i) { return ((i+.5)/n*2-1)*o.half; };
    std::vector<double> h(id(0,n)), pace(id(0,n)), wet(id(0,n)), when(id(0,n),1e18); std::vector<char> open(id(0,n),1);
    for (int j=0;j<n;++j) for (int i=0;i<n;++i) { h[id(i,j)]=land.high ? land.high(xy(i),xy(j)) : 0; if (!std::isfinite(h[id(i,j)]) || (land.dry && !land.dry(xy(i),xy(j)))) open[id(i,j)]=0; }
    // Water gathers in hollows: against the mean height some thirty metres round.
    const int w=std::clamp(int(30/c+.5),1,8); for (int j=0;j<n;++j) for (int i=0;i<n;++i) { const auto k=id(i,j); if (!open[k]) continue; double sum=0, many=0, top=0; for (int b=-w;b<=w;++b) for (int a=-w;a<=w;++a) { const int x=std::clamp(i+a,0,n-1), y=std::clamp(j+b,0,n-1); if (!open[id(x,y)]) { sum+=h[k]-1; ++many; continue; } sum+=h[id(x,y)]; ++many; } for (int d=0;d<4;++d) { const int x=std::clamp(i+(d==0)-(d==1),0,n-1), y=std::clamp(j+(d==2)-(d==3),0,n-1); if (open[id(x,y)]) top=std::max(top,std::fabs(h[id(x,y)]-h[k])/c); }
        const double hollow=std::clamp((sum/many-h[k])/2.5,-1.,1.), patch=noise(i*c/46,j*c/46,seed)*.6+noise(i*c/17,j*c/17,seed+1)*.4; wet[k]=std::clamp(v.wet*(1+.7*hollow)+.35*(patch-.5)+.12,.03,1.); pace[k]=wet[k]*exp(2.2*(patch-.5))*(1-ramp(.6,1.3,top))*(1-ramp(.86,.97,std::hypot(xy(i),xy(j))/o.half+.05*(patch-.5))); if (pace[k]<.02) open[k]=0; }
    // Whoever is reached first passes it on: Dijkstra over the squares, straight, aslant and by the knight's move.
    std::vector<std::pair<double,std::size_t>> heap; const auto more=[](const auto& a, const auto& b) { return a.first>b.first; }; const auto put=[&](std::size_t k, double t) { if (t<when[k]) { when[k]=t; heap.push_back({t,k}); std::push_heap(heap.begin(),heap.end(),more); } };
    for (const auto& m:mouths) { const int i=std::clamp(int((m.x/o.half*.5+.5)*n),0,n-1), j=std::clamp(int((m.y/o.half*.5+.5)*n),0,n-1); open[id(i,j)]=1; pace[id(i,j)]=std::max(pace[id(i,j)],.3); put(id(i,j),0); }
    std::vector<std::size_t> order; std::vector<char> done(id(0,n),0); constexpr int step[16][2]{{1,0},{-1,0},{0,1},{0,-1},{1,1},{1,-1},{-1,1},{-1,-1},{2,1},{1,2},{-2,1},{-1,2},{2,-1},{1,-2},{-2,-1},{-1,-2}};
    while (!heap.empty()) { std::pop_heap(heap.begin(),heap.end(),more); const auto [t,k]=heap.back(); heap.pop_back(); if (done[k]) continue; done[k]=1; order.push_back(k); const int i=int(k%std::size_t(n)), j=int(k/std::size_t(n)); for (const auto& s:step) { const int x=i+s[0], y=j+s[1]; if (x<0 || y<0 || x>=n || y>=n || !open[id(x,y)] || done[id(x,y)]) continue; put(id(x,y),t+std::hypot(s[0],s[1])*c/(.5*(pace[k]+pace[id(x,y)]))); } }
    // One after another they get their fill until nothing is left, or until time is up. In `when` are metres on good ground.
    double left=wantM2, last=0; const double mean=std::max(v.wet,.1); for (const auto k:order) { const double t=when[k]*mean; if (left<=0 || t>std::min(v.frontM*years+3*c,reach*2.2)) break; last=when[k]; left-=c*c; o.coverM2+=c*c; } if (last<=0) last=c/mean; const double rim=std::max(last,1e-6);
    const auto live=[&](std::size_t k) { return when[k]>=1e17 ? -.35 : std::clamp(1.0-when[k]/rim,-.35,1.); };      // 1 at a mouth, 0 at the rim, below 0 where it has dried out
    // The net: points thrown over it, tubes between neighbours, every point takes its share, all of it comes from the mouths.
    struct Node { double x, y, take; int fixed; }; struct Tube { int a, b; double l, d, q; }; std::vector<Node> nodes; std::vector<Tube> tubes; const int m=std::clamp(int(std::sqrt(o.coverM2>0 ? 4*o.half*o.half/std::max(o.coverM2/2600,30.) : 1)),8,80); std::vector<int> grid(std::size_t(m)*std::size_t(m),-1);
    const auto cellAt=[&](double x, double y) { return id(std::clamp(int((x/o.half*.5+.5)*n),0,n-1),std::clamp(int((y/o.half*.5+.5)*n),0,n-1)); };
    for (int j=0;j<m;++j) for (int i=0;i<m;++i) { const double x=((i+.12+.76*luck(i,j,seed+3))/m*2-1)*o.half, y=((j+.12+.76*luck(i,j,seed+4))/m*2-1)*o.half; if (live(cellAt(x,y))<=.02) continue; grid[std::size_t(j*m+i)]=int(nodes.size()); nodes.push_back({x,y,wet[cellAt(x,y)],0}); }
    double takes=0; for (const auto& q:nodes) takes+=q.take; const auto nearest=[&](double x, double y) { int best=-1; double d=1e18; const int i=int((x/o.half*.5+.5)*m), j=int((y/o.half*.5+.5)*m); for (int b=-2;b<=2;++b) for (int a=-2;a<=2;++a) if (i+a>=0 && j+b>=0 && i+a<m && j+b<m) if (const int k=grid[std::size_t((j+b)*m+i+a)];k>=0) { const double e=std::hypot(nodes[std::size_t(k)].x-x,nodes[std::size_t(k)].y-y); if (e<d) { d=e; best=k; } } return best; };
    for (int j=0;j<m;++j) for (int i=0;i<m;++i) if (const int k=grid[std::size_t(j*m+i)];k>=0) for (const auto& s:{std::pair{1,0},{0,1},{1,1},{-1,1}}) { const int x=i+s.first, y=j+s.second; if (x<0 || x>=m || y>=m) continue; if (const int e=grid[std::size_t(y*m+x)];e>=0) { const auto &p=nodes[std::size_t(k)], &q=nodes[std::size_t(e)]; const auto mid=cellAt((p.x+q.x)/2,(p.y+q.y)/2); if (live(mid)<=0) continue; tubes.push_back({k,e,std::hypot(p.x-q.x,p.y-q.y)/std::max(pace[mid],.1),1,0}); } }
    const auto N=nodes.size(); std::vector<double> flow(N,0); for (std::size_t i=0;i<N;++i) flow[i]=-nodes[i].take/std::max(takes,1e-9); for (const auto& q:mouths) if (const int k=nearest(q.x,q.y);k>=0) flow[std::size_t(k)]+=q.heads/heads;
    if (N>3 && !tubes.empty()) {
        std::vector<double> p(N,0), r_(N), z(N), d(N), Ad(N), diag(N);
        for (int round=0;round<26;++round) {      // pressures by conjugate gradients, then every tube by what went through it
            std::fill(diag.begin(),diag.end(),1e-7); for (const auto& t:tubes) { diag[std::size_t(t.a)]+=t.d/t.l; diag[std::size_t(t.b)]+=t.d/t.l; } const auto times=[&](const std::vector<double>& x, std::vector<double>& y) { for (std::size_t i=0;i<N;++i) y[i]=1e-7*x[i]; for (const auto& t:tubes) { const double g=t.d/t.l*(x[std::size_t(t.a)]-x[std::size_t(t.b)]); y[std::size_t(t.a)]+=g; y[std::size_t(t.b)]-=g; } };
            times(p,Ad); double rz=0; for (std::size_t i=0;i<N;++i) { r_[i]=flow[i]-Ad[i]; z[i]=r_[i]/diag[i]; d[i]=z[i]; rz+=r_[i]*z[i]; } for (int it=0;it<160 && rz>1e-16;++it) { times(d,Ad); double dq=0; for (std::size_t i=0;i<N;++i) dq+=d[i]*Ad[i]; if (!(dq>0)) break; const double al=rz/dq; double next=0; for (std::size_t i=0;i<N;++i) { p[i]+=al*d[i]; r_[i]-=al*Ad[i]; z[i]=r_[i]/diag[i]; next+=r_[i]*z[i]; } const double be=next/rz; rz=next; for (std::size_t i=0;i<N;++i) d[i]=z[i]+be*d[i]; }
            double top=0; for (auto& t:tubes) { t.q=std::fabs(t.d/t.l*(p[std::size_t(t.a)]-p[std::size_t(t.b)])); top=std::max(top,t.q); } if (top<=0) break; for (auto& t:tubes) { const double s=std::sqrt(t.q/top)*std::sqrt(std::sqrt(t.q/top)); t.d=std::max(.45*t.d+.55*s,1e-5); }
        }
    }
    // GIVEN(mat-broth): a broth of a tenth of sugar that creeps a fifth of a millimetre a second, between threads and slime moulds, carries 340 kW through a square metre.
    double widest=0; const auto thick=[&](const Tube& t) { return std::sqrt(t.q*feed/(3.4e5*kPi)); }; for (const auto& t:tubes) widest=std::max(widest,thick(t)); o.veinM=std::clamp(widest,.02,.6);
    const double film=v.thickM, bed=std::min(years,30.)*v.canW*.15*kYearS/17e6/150; o.deepM=std::clamp(std::max(film,.014)+bed,.01,.30); o.map.assign(std::size_t(kSide)*kSide*4,0); std::vector<float> in(std::size_t(kSide)*kSide,-1e9f); const double e=2*o.half/kSide;
    const auto line=[&](double ax, double ay, double bx, double by, double ra, double rb) { const double R=std::max(ra,rb)+4.2*e, dx=bx-ax, dy=by-ay, l2=std::max(dx*dx+dy*dy,1e-9); const auto lo=[&](double q) { return std::clamp(int((q/o.half*.5+.5)*kSide),0,kSide-1); }; for (int j=lo(std::min(ay,by)-R);j<=lo(std::max(ay,by)+R);++j) for (int i=lo(std::min(ax,bx)-R);i<=lo(std::max(ax,bx)+R);++i) { const double x=((i+.5)/kSide*2-1)*o.half, y=((j+.5)/kSide*2-1)*o.half, t=std::clamp(((x-ax)*dx+(y-ay)*dy)/l2,0.,1.), r=ra+(rb-ra)*t, s=r-std::hypot(x-ax-dx*t,y-ay-dy*t); const auto k=std::size_t(j)*kSide+std::size_t(i); if (s>in[k]) { in[k]=float(s); o.map[k*4+2]=std::uint8_t(std::clamp(r/o.veinM*255,1.,255.)); } } };
    std::vector<double> at(N,0); for (const auto& t:tubes) { const double r=thick(t); at[std::size_t(t.a)]=std::max(at[std::size_t(t.a)],r); at[std::size_t(t.b)]=std::max(at[std::size_t(t.b)],r); }
    int number=0; for (const auto& t:tubes) { const double r=std::min(thick(t),.6); ++number; if (r<std::max(.012,widest*.05)) continue; ++o.veins; const auto &a=nodes[std::size_t(t.a)], &b=nodes[std::size_t(t.b)]; const double dx=b.x-a.x, dy=b.y-a.y, s1=.22*(luck(number,1,seed+9)-.5), s2=.22*(luck(number,2,seed+9)-.5); double px=a.x, py=a.y; const double ra=std::min((r+at[std::size_t(t.a)])/2,r*1.5), rb=std::min((r+at[std::size_t(t.b)])/2,r*1.5); for (int q=1;q<=8;++q) { const double f=q/8., g=(q-1)/8., s=4*f*(1-f)*s1+std::sin(2*kPi*f)*s2, x=a.x+dx*f-dy*s, y=a.y+dy*f+dx*s; const auto wide=[&](double u) { return u<.5 ? ra+(r-ra)*std::min(u*3,1.) : rb+(r-rb)*std::min((1-u)*3,1.); }; line(px,py,x,y,wide(g),wide(f)); px=x; py=y; } }
    const auto smooth=[&](const auto& f, double x, double y) { const double u=(x/o.half*.5+.5)*n-.5, w_=(y/o.half*.5+.5)*n-.5; const int i=int(std::floor(u)), j=int(std::floor(w_)); const double a=u-i, b=w_-j; const auto g=[&](int p, int q) { return f(id(std::clamp(p,0,n-1),std::clamp(q,0,n-1))); }; return (g(i,j)*(1-a)+g(i+1,j)*a)*(1-b)+(g(i,j+1)*(1-a)+g(i+1,j+1)*a)*b; };
    const double age=v.frontM*years; for (int j=0;j<kSide;++j) for (int i=0;i<kSide;++i) {
        const double x=((i+.5)/kSide*2-1)*o.half, y=((j+.5)/kSide*2-1)*o.half; const auto k=std::size_t(j)*kSide+std::size_t(i); double l=smooth(live,x,y); l+=.10*(noise(x/9,y/9,seed+5)-.5)+.06*(noise(x/3.1,y/3.1,seed+6)-.5); const double off=land.way ? land.way(x,y) : 1e9;
        const double damp=smooth([&](std::size_t q) { return wet[q]; },x,y), old=std::clamp((1-l)*rim*mean/std::max(age,1e-6),0.,1.), trod=ramp(-.2,.9,off), body=l<=0 ? 0 : std::min(1.,ramp(0,.10,l)*.25+.75*pow(std::clamp(l,0.,1.),.45))*(1-.5*old)*(.65+.5*damp);
        o.map[k*4]=std::uint8_t(std::clamp(body*trod+(l<=0 ? ramp(-.22,0,l)*.05*trod : 0),0.,1.)*255+.5); o.map[k*4+1]=std::uint8_t(std::clamp(128+in[k]/e*32,0.,255.)); if (off<.1) o.map[k*4+1]=std::min<std::uint8_t>(o.map[k*4+1],std::uint8_t(std::clamp(128+off/e*32,0.,255.)));
        o.map[k*4+3]=std::uint8_t(std::clamp(ramp(-.04,.16,l)*(.25+.75*damp),0.,1.)*255+.5); if (l>0) o.reachM=std::max(o.reachM,std::hypot(x,y)); }
    return o;
}
} // namespace aiverse::genesis::mat
