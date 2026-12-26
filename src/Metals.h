#pragma once
// GENESIS, the metals of a body: how much of each lies in rock one can reach, how rich the ore is, and how much work a kilogram costs there. The one table for
// builders (Fabric.h), makers (Craftwork.h) and those who fetch metal from space (docs/building-stuffs.md).
//
//   metals::World w; w.iron=.32; ...                 // numbers of the planet, those of Craftwork.h's Ground among them
//   const auto all=metals::lode(w);                  // for every metal: grade, tonnes, depth, work; lies=false: there is none to be had
//   all[int(Metal::Copper)].work                     // years of one who works with bare hands, for a kilogram: the unit of Weigh.h
//   metals::fragment(Rubble::Core,Metal::Platinum)   // kg in a kg of an asteroid, for the same metals
//
// How it goes: 1) while a young planet is molten, iron sinks and takes nickel, cobalt, gold and platinum with it; a bigger core leaves less above. 2) What is left is
// spread thin, a few grams in a tonne. An ore is where something gathered it: melts of the depths, hot water in cracks, rain that washes all else away, a sea that takes up
// oxygen. Where none of these ever worked there is no ore, however much metal there is. 3) Work is rock to break, depth to go down, and heat to smelt.
//
// Shares in the crust and in meteorites are reference values for the Earth and the Solar System, rounded. Ore grades, heat and work by hand are estimates, good to a factor of
// two or three. Luck of a planet and what a hot birth boiled away are drawn from its seed: `drawn` tells by how much. No engine, no files.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace aiverse::genesis::metals {

enum class Metal : std::uint8_t { Iron, Aluminium, Magnesium, Titanium, Manganese, Chromium, Nickel, Cobalt, Copper, Zinc, Tin, Lead, Lithium, Neodymium, Tungsten, Uranium, Silver, Gold, Platinum, count };
inline constexpr int kMetals=int(Metal::count);
struct Named { const char *id, *ru, *en; };
inline constexpr std::array<Named,kMetals> kNames{{{"iron","железо","iron"},{"aluminium","алюминий","aluminium"},{"magnesium","магний","magnesium"},{"titanium","титан","titanium"},{"manganese","марганец","manganese"},{"chromium","хром","chromium"},{"nickel","никель","nickel"},{"cobalt","кобальт","cobalt"},{"copper","медь","copper"},{"zinc","цинк","zinc"},
    {"tin","олово","tin"},{"lead","свинец","lead"},{"lithium","литий","lithium"},{"neodymium","неодим","neodymium"},{"tungsten","вольфрам","tungsten"},{"uranium","уран","uranium"},{"silver","серебро","silver"},{"gold","золото","gold"},{"platinum","платина","platinum"}}};

/// What gathers it into ore: melts of the depths; hot water in cracks; rain that washes the rest away; a sea with oxygen.
struct Gather { double melt, hot, rain, sea; };
/// crust: ppm in the crust of the Earth; chondrite, core: ppm in rubble never molten and in the iron heart of a broken small body; sinks: 0..1, how far it follows iron down;
/// boils: 0..1, how much of it a hot birth drives off; ore: share of the metal in ore worked by hand on the Earth; heatK: to win it; smelt: MJ for a kilogram, at best;
/// current: only electricity wins it; strong: MPa in pull, 0: nothing is built of it; dense: kg/m3.
struct Known { double crust, chondrite, core, sinks, boils, ore; Gather by; double heatK, smelt; bool current; double strong, dense; };
inline constexpr std::array<Known,kMetals> kKnown{{
    /*Iron*/      {52000,185000,900000,.35,0,.50,{.2,.1,.3,.7},1450,20,false,400,7870},   /*Aluminium*/ {84000,8500,0,0,0,.25,{0,0,1,0},1230,130,true,300,2700},
    /*Magnesium*/ {28000,96000,0,0,0,.13,{.3,.3,0,.4},1000,150,true,220,1740},             /*Titanium*/  {4300,450,0,0,0,.20,{.6,0,.4,0},1300,350,true,900,4500},
    /*Manganese*/ {770,1900,10,.1,.1,.35,{0,.2,.3,.6},1550,25,false,0,7300},               /*Chromium*/  {135,2650,50,.15,0,.25,{1,0,0,0},1900,40,false,0,7150},
    /*Nickel*/    {59,10800,80000,1,0,.015,{.7,0,.4,0},1730,60,false,500,8900},            /*Cobalt*/    {27,505,5000,.9,0,.003,{.5,.4,.2,0},1770,80,false,0,8900},
    /*Copper*/    {27,130,150,.4,.2,.015,{.2,.9,0,0},1360,15,false,220,8960},              /*Zinc*/      {72,320,1,0,.8,.08,{0,1,0,.1},1300,40,false,0,7130},
    /*Tin*/       {1.7,1.7,1,.4,.7,.01,{.4,.7,0,0},1300,15,false,0,7300},                  /*Lead*/      {11,2.6,.1,.2,.9,.06,{0,1,0,0},1100,10,false,0,11340},
    /*Lithium*/   {16,1.5,0,0,.2,.006,{.6,.3,.1,0},900,100,true,0,534},                    /*Neodymium*/ {20,.47,0,0,0,.03,{.7,.2,.1,0},1300,200,true,0,7000},
    /*Tungsten*/  {1,.1,1,.8,0,.005,{.4,.8,0,0},2000,80,false,0,19300},                    /*Uranium*/   {1.3,.008,0,0,0,.002,{.2,.8,0,0},1500,60,false,0,19050},
    /*Silver*/    {.056,.2,.1,.5,.7,.0005,{0,1,0,0},1230,20,false,0,10490},                /*Gold*/      {.0013,.15,1.5,1,.2,.000008,{0,1,0,0},1340,5,false,0,19300},
    /*Platinum*/  {.0015,.93,10,1,0,.000005,{1,0,0,0},2040,100,false,0,21450}}};

/// rich: how much of each its crust holds against the Earth's, where the make-up of the planet is known (LithosStuff.h, rich()); 0: not told, then reckoned here from `iron`, `rust` and `flux`.
/// iron: share of the planet's mass, 0..1 (the Earth .32); rust: 0..1, how red its ground is; heat: what comes up from the depths against the Earth; seaShare: of its face; flux: light of its star, the Earth 1; fuel: 0..1, how easy great heat is to come by, 1: woods or coal at hand, or a clear sky over a mirror.
struct World { std::uint64_t seed=1; double gravityG=1, radiusM=6.371e6, ageGyr=4.6, iron=.32, rust=.4, heat=1, rainMm=900, warmC=15, seaShare=.6, oxygenPa=21000, flux=1, fuel=1; std::array<double,kMetals> rich{}; };
/// crust: kg in a kg of plain rock; grade: in its ore; tonnes: that can be reached; depthM: where it mostly lies; work: years by hand for a kilogram; lies: there is ore of it.
struct Lode { bool lies=false; double crust=0, grade=0, tonnes=0, depthM=0, work=0, drawn=1; };

namespace detail {
inline double chance(std::uint64_t a, std::uint64_t b) { std::uint64_t h=(a+0x9E3779B97F4A7C15ull)^(b*0xC2B2AE3D27D4EB4Full); h^=h>>30; h*=0xBF58476D1CE4E5B9ull; h^=h>>27; h*=0x94D049BB133111EBull; h^=h>>31; return double(h>>11)/9007199254740992.; }
inline double ramp(double a, double b, double x) { const double t=std::clamp((x-a)/(b-a),0.,1.); return t*t*(3-2*t); }
}
/// Hours of one pair of hands: to break, lift and crush a tonne of rock at the face; to feed a furnace of clay and charcoal, which wastes fourteen parts of fifteen, with a MJ. A year of work is 2000 hours.
inline constexpr double kRockHours=25, kHeatHours=.45, kYear=2000;
/// Work by hand for a kilogram out of rock of that grade at that depth. With a depth of 0 and no rock to break (a net round an asteroid) only the heat is left.
inline double work(Metal m, double grade, double depthM, double gravityG=1, double fuel=1) { const auto& k=kKnown[std::size_t(m)]; return (kRockHours*(1+depthM/60*(.5+.5*gravityG))/(1000*std::max(grade,1e-9)*.7)+kHeatHours*k.smelt/std::clamp(fuel,.08,1.))/kYear; }

inline std::array<Lode,kMetals> lode(const World& w) {
    using namespace detail; std::array<Lode,kMetals> o{}; const double R=w.radiusM/6.371e6, land=std::max(1-w.seaShare,.02)/.29*R*R;
    // Hot water wants heat below and water above; rain wants warmth and many a million years; a sea gathers iron and manganese when oxygen first comes into it.
    const bool water=w.rainMm>0; const double age=ramp(0,2.5,w.ageGyr), melt=ramp(.05,.9,w.heat)*age, hot=(water ? 1 : .08)*ramp(.1,1,w.heat)*age, rain=ramp(150,1400,w.rainMm)*ramp(-5,20,w.warmC)*age, sea=water ? ramp(0,.3,w.seaShare)*ramp(20,3000,w.oxygenPa)*ramp(1,3,w.ageGyr) : 0;
    const double birth=std::clamp(.35*std::log2(std::max(w.flux,.1))+1.6*(chance(w.seed,9100)-.5),-1.,1.);      // how hot the dust was that it came from, against the Earth's
    const double late=std::pow(10,1.2*(chance(w.seed,9101)-.5));                                                  // how much fell on it after its core had closed
    // A planet lighter than bare rock did not lose its iron to a core: it was made of dust that had hardly any, and what goes with iron is as rare there.
    const double poor=std::min(1.,.12+w.iron/.12);
    for (int i=0;i<kMetals;++i) {
        const auto& k=kKnown[std::size_t(i)]; auto& q=o[std::size_t(i)]; double c=k.crust*1e-6; const double told=w.rich[std::size_t(i)]; if (told>0) c*=told*(k.sinks>.75 ? late : 1); else if (i==0) c=.052*(.45+1.4*w.rust)*poor*ramp(0,.06,w.iron); else c*=std::pow(.32/std::max(w.iron,.1)*poor,k.sinks)*(k.sinks>.75 ? late : 1);
        if (!(told>0)) c*=std::pow(10,-1.5*k.boils*birth); q.crust=std::min(c,.5);
        const double all=k.by.melt+k.by.hot+k.by.rain+k.by.sea, gathers=std::clamp((k.by.melt*melt+k.by.hot*hot+k.by.rain*rain+k.by.sea*sea)/std::max(all,1.),0.,1.); q.drawn=std::pow(10,.8*(chance(w.seed,9200u+unsigned(i))-.5));
        // Ore is plain rock made richer, on the Earth by k.ore/crust; where little worked on it, by a small part of that.
        const double richer=std::pow(k.ore/(k.crust*1e-6),std::min(1.,.25+.75*std::sqrt(gathers))*(gathers>.03 ? 1 : 0)); q.grade=std::min(q.crust*richer*q.drawn,k.ore>.1 ? .65 : .12);
        q.tonnes=gathers>.03 ? q.crust*1e6*1e10*land*gathers*q.drawn : 0;      // on the Earth about 1e10 tonnes for every ppm of the crust, for every metal
        q.depthM=(k.by.rain+k.by.sea>.5*(k.by.melt+k.by.hot) ? 10 : 60)*(1.6-gathers); q.work=work(Metal(i),q.grade,q.depthM,w.gravityG,w.fuel);
        q.lies=q.tonnes>0 && q.grade>k.ore/12; if (!q.lies) { q.tonnes=0; q.grade=q.crust; q.depthM=0; q.work=work(Metal(i),q.crust,0,w.gravityG,w.fuel); }      // no ore: what it would cost out of any rock
    }
    return o;
}
/// Asteroids: rubble that never melted, stone that lost its iron, the iron heart of a broken one.
enum class Rubble : std::uint8_t { Raw, Stone, Core };
inline double fragment(Rubble r, Metal m) { const auto& k=kKnown[std::size_t(m)]; return 1e-6*(r==Rubble::Core ? k.core : r==Rubble::Raw ? k.chondrite : k.chondrite*(1-.95*k.sinks)*(1-.8*k.boils)); }

/// The metal a people builds of: strong for its price, with what heat and current they have. count: none within their means. most: years by hand for a kilogram they would still pay.
inline Metal frame(const std::array<Lode,kMetals>& all, double hottestK, bool current, double most=.05) {
    double top=0; Metal o=Metal::count; for (int i=0;i<kMetals;++i) { const auto& k=kKnown[std::size_t(i)]; const auto& q=all[std::size_t(i)]; if (!q.lies || k.strong<=0 || k.heatK>hottestK || (k.current && !current) || q.work>most) continue; const double v=k.strong/k.dense/(q.work+.002); if (v>top) { top=v; o=Metal(i); } } return o;
}
} // namespace aiverse::genesis::metals
