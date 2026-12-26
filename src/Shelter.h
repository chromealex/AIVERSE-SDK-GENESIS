#pragma once
// GENESIS, how a people comes to its houses by itself. There is no list of houses here: there are parts (a hollow, a wall, a cover, posts, a floor more, a
// hole for light), stuffs, the weight and weather of the planet and the body that has to live in it. A people starts with nothing and changes one or two
// parts of what it has at a time; a change stays if it gives back more work than it costs. So the first shelter, the vault where no beam is to be had, the
// storeys and the streets come out of the numbers, and a people that needs no house builds none and is told why.
//
//   const auto place=shelter::place(ground);                       // weather out of nation::Ground; better numbers may be put in by hand
//   const auto time=shelter::time(craftwork,folk,era,watts,town);   // what they can make then, what their time is worth
//   const auto found=shelter::seek(place,body,time,shelter::Parts{});    // from nothing, or from the house of their parents
//   const auto town=shelter::town(place,body,time,found.parts);     // storeys and the width of streets from the edge to the middle
//   const auto b=shelter::building(place,body,time,found.parts,seed);    // shells, posts, floors and holes with sizes, for a scene
//
// Inside, everything is counted in hours of bare hands a year for one head; option() turns that into the work of Weigh.h (kHours to one). The marks for ease
// and charm come from outside (Judge): Fit asks Ease.h, Looks asks Taste.h. Without a judge only room, height and light are asked for and looks count nothing.
//
// Laws of strength and heat are the simple ones of a handbook with safety factors; wind, beasts, hauling and hours are estimates. Not a tool for building.
// No engine, no files, no chance: the same numbers give the same houses. What is held in Parts is whole numbers only.
#include "Building.h"
#include "Ease.h"
#include "Kindred.h"
#include "LithosStuff.h"
#include "Taste.h"
#include "Weigh.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

namespace aiverse::genesis::shelter {
using nation::Craftwork; using nation::Era; using nation::Ground; using nation::Said; using weigh::No;

inline constexpr double kPi=3.14159265358979, kHours=3000, kYear=3.156e7, kNone=1e12;       // kHours: in one `work` of Weigh.h; kNone: cannot be had

// ---- What there is to build with ----------------------------------------------------------------------------------------------------------------------

enum class Fabric : std::uint8_t { Brush, Hide, Pole, Earth, Stone, Ice, Cast, Grown, Woven, Iron, Carbon, Glass, Film }; inline constexpr int kFabrics=13;
/// press, pull: Pa where it breaks; leads: W/(m K); hours, joule: for a kilogram in the wall, with bare hands, without the hauling; wet, dry: years it stands
/// in rain and out of it; least: m, thinner it cannot be made; sheet: hangs but does not stand; rod: for posts and beams; clear: lets light through; burns: in a fire;
/// machine: how much of its work a machine can do. What only a hand can do grows dear as time does: so thatch and earth go when a people grows rich.
struct Matter { Said name; double dense, press, pull, leads, hours, joule, wet, dry, least; weigh::Stuff kin; bool sheet, rod, clear, burns; double machine; const char* tech; };
inline constexpr Matter kFabric[kFabrics]{
    {{"вязанки сухой корки","bundles of dry mat"},180,5e4,1e4,.07,.06,0,5,14,.08,weigh::Stuff::Living,false,false,false,true,.3,""},
    {{"шкуры","hides"},900,0,1.5e7,.20,6,0,4,9,.002,weigh::Stuff::Living,true,false,false,true,.2,""},
    {{"жерди","poles"},550,1.5e7,2.5e7,.15,.5,0,12,40,.04,weigh::Stuff::Living,false,true,false,true,.5,""},
    {{"битая земля","rammed earth"},1800,1.5e6,3e4,.80,.006,0,30,150,.22,weigh::Stuff::Earth,false,false,false,false,.5,""},
    {{"камень","stone"},2300,8e6,5e4,1.7,.025,0,300,700,.28,weigh::Stuff::Earth,false,false,false,false,.5,""},
    {{"лёд","ice"},917,2e6,6e5,2.2,.004,0,1,60,.15,weigh::Stuff::Earth,false,false,false,false,.7,"ice"},
    {{"литой грунт","poured ground"},2600,6e7,5e6,1.4,.006,1.6e6,250,600,.05,weigh::Stuff::Earth,false,true,false,false,.92,"cast"},
    {{"живая ткань","living tissue"},750,1e7,1.2e7,.14,.03,0,90,60,.06,weigh::Stuff::Living,false,true,false,false,.92,"living"},
    {{"тканая нить","woven thread"},1300,0,4e8,.20,14,3e6,14,30,.0005,weigh::Stuff::Thread,true,false,false,true,.85,"thread"},
    {{"железо","iron"},7800,2.5e8,2.5e8,50,.9,2.5e7,45,90,.004,weigh::Stuff::Iron,false,true,false,false,.95,"iron"},
    {{"угольная нить","carbon thread"},1550,5e8,1.5e9,6,5,1.2e8,60,90,.004,weigh::Stuff::Carbon,false,true,false,false,.95,"carbon"},
    {{"стекло","glass"},2500,3e8,1.5e7,1,.5,1.2e7,100,200,.004,weigh::Stuff::Glass,false,false,true,false,.92,"glass"},
    {{"прозрачная плёнка","clear film"},1200,0,8e7,.2,9,5e6,8,14,.0003,weigh::Stuff::Thread,true,false,true,true,.92,"film"}};
inline const Matter& matter(int f) { return kFabric[std::size_t(f)]; }

// ---- Where, who and when ------------------------------------------------------------------------------------------------------------------------------

/// The weather and the ground of a place. seasonC, dayC: half of the swing over the year and over the day.
struct Place {
    lithos::Walls walls{};      // what its own rock and soil give to build of, against the Earth's; place() fills it, by itself it is the Earth's
    fabric::Physics of(fabric::Kind k) const { return lithos::of(walls,k); }
    double gravity=9.81, airDense=1.22, airPa=101325, warmC=15, seasonC=9, dayC=5, windMps=3.5, stormMps=28, rainMm=900, clear=.5, sunK=8, dayHours=24;
    double soilM=3, rock=.3, quake=.06, beasts=.5, column=1033, magnet=1, trees=0, grow=.6, oxygen=.21, groundC=-1e3, waterM=-1, treeM=-1, footM=0, waterKm=-1, wettest=-1, rainVaries=-1, hollow=0, latDeg=45, tiltDeg=23; bool ribs=false, timber=false, still=false;      // latDeg: from the middle of the planet, half way to the pole where nobody has said; tiltDeg: how far its axis leans; still: its sun stands where it is; wettest: rain of the wettest month over that of the mean one, rainVaries: of one year against another, -1: nobody has said; soilM: loose ground over the rock; quake: of the weight, sideways; beasts: 0..1; column: g/cm2 of air overhead; groundC: deep in the ground, where it is not warmC, as under a winter camp; waterM: how deep under the ground water stands, -1: nobody has said, the rain tells; treeM, footM: how tall the tallest plants of the place grow and how thick at the foot, -1: nobody has said; ribs: they are flesh that holds itself by water, with nothing in it but thin ribs of wood; waterKm: to the nearest stream or lake, -1: nobody has said, the rain tells
};
/// The planet of that ground, for the climate of src/Biome.h. yearDays: of 24 hours.
inline biome::Planet planetOf(const Ground& g, double tiltDeg, double yearDays) {
    biome::Planet p; auto& e=p.env; const auto whole=[](double v) { return bodyplan::I(std::llround(v)); }; e.gravity_mg=whole(1000*g.gravityG); e.pressure_Pa=whole(g.airPa); e.oxygen_permille=whole(g.oxygenPermille); e.temperature_C=whole(g.warmC); e.light_permille=whole(1000*g.flux); e.ocean_permille=whole(1000*g.sea); e.rain_mm=whole(g.rainMm); e.molar_mg=whole(1e6*g.molar);
    p.dayHours=std::max<bodyplan::I>(whole(g.dayHours),1); e.day_hours=p.dayHours; p.tiltTenths=whole(10*tiltDeg); p.orbitMilliAU=std::max<bodyplan::I>(whole(1000*dmath::exp(2./3*dmath::log(std::max(yearDays,.1)/365.25))),1); return p;
}
/// What the planet is made of: from its weight, size and light, and where nobody has measured its star, by the lot of its seed.
inline lithos::Planet rockOf(const Ground& g) {
    lithos::Body b; b.radiusEarth=g.radius/6.371e6; b.massEarth=g.gravityG*b.radiusEarth*b.radiusEarth; b.flux=g.flux; b.heat=g.heat>0 ? g.heat : 1; b.ageGyr=g.ageGyr; b.warmC=g.warmC; b.rainMm=g.rainMm; b.seaShare=g.sea; b.airPa=g.airPa; b.oxygenPa=g.airPa*g.oxygenPermille/1000; b.carbonPa=g.carbonPa; b.liquidWater=g.water; return g.born ? lithos::planet(lithos::starOf(g.born),lithos::born(b,g.born)) : lithos::planet({},b); }
/// How the wood of a planet stands to that of fabric::kPhysics, 550 kg/m3: 10.8 GPa and 49 MPa in bending by the law of Verdure.h. Boughs and what is woven of them, and wood that is still alive, are of the same. Heat goes through the walls of its cells, so heavy wood lets more by (Wood Handbook, from memory).
// GIVEN(lumber): a kilogram asks the same work whatever its density, for a blade meets a force that goes with it; that heavy wood rots slower is left out.
inline lithos::Walls wallsOf(const Ground& g) {
    auto w=lithos::walls(rockOf(g)); if (g.woodDense>0) for (auto k:{fabric::Kind::Timber,fabric::Kind::Woven,fabric::Kind::Living}) { auto& q=w[std::size_t(k)]; q.dense=g.woodDense/550; q.stiff=g.woodStiffPa/1.078e10; q.press=q.pull=g.woodStrongPa/4.90e7; q.leads=(.0186+.2429*g.woodDense/1000)/.1522; q.why="wood that grew there"; } return w; }
inline Place place(const Ground& g0, double tiltDeg=23, double yearDays=365, double latDeg=45) {
    Ground g=g0; g.of(); Place p; p.walls=wallsOf(g); p.hollow=g.woodHollow; p.timber=g.woodDense>0; const auto ramp=&Ground::ramp; p.gravity=9.81*g.gravityG; p.airDense=g.air; p.airPa=g.airPa; p.warmC=g.warmC; p.rainMm=g.rainMm; p.clear=1-g.cloud; p.dayHours=g.dayHours; 
    // The year and the day as the planet gives them (Biome.h, Daily.h), at the latitude they live at, or half way to the pole where nobody has said.
    const auto y=biome::placeYear(planetOf(g,tiltDeg,yearDays),latDeg,g.warmC,g.rainMm); const bool still=g.dayHours>=.99*24*yearDays; p.latDeg=latDeg; p.tiltDeg=tiltDeg; p.still=still; p.dayC=still ? 0 : std::clamp(y.dayK/2,0.,60.); p.seasonC=still ? 0 : std::clamp(y.seasonK,0.,45.); p.wettest=y.wettest; p.rainVaries=y.years.varies;
    // The same push of warm against cold drives thick air slower; the pressure of a storm changes much less than its speed.
    p.windMps=std::clamp(3.6/std::sqrt(std::max(.02,g.air/1.22)),.8,14.); p.stormMps=8*p.windMps; p.sunK=8*g.flux*p.clear*1.6; p.rock=g.rock; p.soilM=.6+4*(1-g.rock)*ramp(100,900,g.rainMm); p.quake=.10*std::min(2.,g.heat)+.02;
    p.beasts=.25+.75*g.grow; p.column=g.airPa/p.gravity/10; p.magnet=g.magnet; p.oxygen=g.oxygenPermille/1000; p.trees=g.trees; p.treeM=g.treeM; p.footM=g.footM; p.ribs=g.ribs; p.grow=std::max({g.mats,g.trees,g.grass})*ramp(120,600,g.rainMm); return p;
}

struct Body {
    double kg=65, heightM=1.7, wideM=.45, watts=100, skinM2=1.8, fur=0, walkMps=1.3, loadKg=20, lifeYears=70, kin=4; int band=30; bool fire=true, climbs=false, flies=false;      // flies: on wings, in the air or in water: gets in wherever it is open, and a height costs it little
    double lie() const { return heightM*1.1*wideM*1.35; }       // m2 to lie down on
};
inline Body body(const kindred::Traits& f) { Body b; b.kg=f.massKg; b.heightM=f.heightM; b.wideM=.26*f.heightM*f.girth; b.watts=100*f.foodKgDay/1.7; b.skinM2=.2025*dmath::pow(f.massKg,.425)*dmath::pow(f.heightM,.725); b.fur=f.fur; b.walkMps=f.walkMps; b.loadKg=f.loadKg; b.lifeYears=f.lifeYears; b.band=f.band; b.fire=f.fire; return b; }

/// What they can do in a year. hours, joules of a stuff: price[] together, hours a kilogram; kNone: they do not have it.
struct Time {
    double year=0; Era era=Era::Wander; std::array<double,kFabrics> price{}; double hand=1, patience=23, stay=.5, watts=100, speed=1, farm=.7, indoor=.1; int people=40;      // stay: years in one place; speed: against walking; farm, indoor: shares of their work
    double spare=.1, ease=.25, charm=0;     // as in weigh::Purse
    double fuelHours=0, foodHours=0;        // for a megajoule of heat: burnt or led into a room; eaten
    double digs=0, carryHours=0, lumen=0, cools=kNone;            // for Cells.h: how many times faster than with a stick they dig, hours of their own for a ton a kilometre, 0 not told: as their force lets them; light out of a watt, 0 as lamps say; hours for a megajoule carried out of a hot room
    double carryKg=0;      // what one grown head takes along at once, on the back, on beasts or on wheels; 0: as the back bears
    double woodKm=-1, stalkKm=-1, woodMore=0, stalkMore=0;      // how far the next wood and the next stalks stand, and how many km farther for each kg more that a head builds with in a year (Woods.h); -1: nobody has looked
    bool lifts=false, lamps=false; double haulKm=1; double digSoil=2.2, digRock=45;       // hours a m3
    double byHand(double machine) const { return dmath::pow(hand,1-machine); }       // an hour of one's own is worth `hand` hours of bare hands
};
/// A guess at the year out of the discoveries alone. Purse numbers of Choice.h, where there are any, go over it: take().
inline Time time(const Craftwork& w, const Body& b, Era era, double watts, int people) {
    Time t; const auto& g=w.ground; const int e=int(era); t.era=era; t.people=people; t.watts=watts; t.hand=1+.12*std::max(0.,watts-b.watts)/25; t.spare=.1*dmath::pow(t.hand,1.4); t.stay=era==Era::Wander ? .15 : era<Era::Driven ? 60 : 150;
    static constexpr double farm[]{.7,.58,.52,.4,.2,.13,.10,.08,.06,.15}, indoor[]{.08,.16,.25,.42,.58,.64,.68,.70,.72,.70}, speed[]{1,1,1.2,2.5,5,7,8,9,10,14}; t.farm=farm[e]; t.indoor=indoor[e]; t.speed=speed[e];
    const double year=b.watts*kYear/1e6; t.foodHours=.9*kHours*std::min(1.,.35+t.farm)/year;                       // nearly all work of a forager goes into food
    const bool flame=g.tame && b.fire && g.fuel>.05, power=e>=int(Era::Driven); t.fuelHours=std::min(flame ? .05/g.fuel : kNone,power ? .1*kHours*t.hand/(watts*kYear/1e6)+.01 : kNone);
    t.lifts=e>=int(Era::Driven); t.lamps=e>=int(Era::Woven); t.haulKm=era==Era::Wander ? .4 : .8;
    for (int i=0;i<kFabrics;++i) { const auto& m=kFabric[std::size_t(i)]; const auto* tech=*m.tech ? w.find(m.tech) : nullptr; double h=m.hours+(m.joule>0 ? m.joule/1e6*std::min(1.,t.fuelHours<kNone ? t.fuelHours : .05) : 0);
        const int late=tech ? e-int(tech->era) : 0; if (tech ? tech->state<=nation::State::Spare || late<0 : *m.tech!=0) h=kNone; else if (tech) { h*=1+3*dmath::exp(-.9*late); if (tech->state==nation::State::Late) h*=6; }        // new things are dear
        if (h<kNone && i==int(Fabric::Brush)) h=g.grow+g.mats+g.trees+g.grass>.1 ? h/std::max(.25,std::min(1.,g.grow+.2)) : kNone;
        if (h<kNone && i==int(Fabric::Pole)) h=g.trees>.05 ? .12/std::min(1.,g.trees*3) : g.mats+g.grass>.1 ? h/std::max(.25,std::min(1.,g.grow+.2)) : kNone;      // without trees poles are bundled of stalks and roots
        if (i==int(Fabric::Stone) && g.rock<.02) h=kNone; if (i==int(Fabric::Ice)) h=g.warmC<-9 ? m.hours : kNone; t.price[std::size_t(i)]=h<kNone ? h*t.byHand(m.machine) : h; }
    return t;
}
/// The prices and the purse of Choice.h over the guess. Earth and what grows are dug and cut on the spot and keep the prices of here.
inline void take(Time& t, const weigh::Purse& p) {
    t.year=p.year; t.hand=p.hand; t.spare=p.spare; t.patience=p.patience; t.ease=p.ease; t.charm=p.charm; t.watts=p.watts;
    for (int i=0;i<kFabrics;++i) { const auto k=kFabric[std::size_t(i)].kin; if (k!=weigh::Stuff::Earth && k!=weigh::Stuff::Living) t.price[std::size_t(i)]=p.has(k) ? std::min(t.price[std::size_t(i)],p.kg[std::size_t(k)]*kHours) : kNone; }
}

// ---- The parts ----------------------------------------------------------------------------------------------------------------------------------------

enum class Cover : std::uint8_t { None, Flat, Vault, Hung };
/// A house as whole numbers, each a place in a row of sizes below. Every one can be changed alone; nothing at all is Parts{}.
struct Parts {
    std::int8_t wall=-1, cover=-1, frame=-1, pane=-1;      // Fabric, -1: none. frame: posts and beams; pane: in the holes
    std::int8_t top=0, sides=0, round=1, span=2, cells=0, storeys=0, below=0, raised=0, tall=2, thick=0, holes=0, door=0, room=1, gap=0, joined=0;
    bool operator==(const Parts&) const=default;
    bool nothing() const { return wall<0 && cover<0 && below==0 && raised==0; }
    std::array<std::int8_t,19> row() const { return {wall,cover,frame,pane,top,sides,round,span,cells,storeys,below,raised,tall,thick,holes,door,room,gap,joined}; }
};
inline constexpr double kSpan[]{1.3,1.7,2.3,3,4,5.2,6.8,9,12,16,22,30}, kStoreys[]{1,2,3,4,5,7,10,14,20,28,40,60,90,140}, kBelow[]{0,.4,1,2,4,8,16}, kRaised[]{0,.8,2,4,8},
    kTall[]{0,.5,1.1,1.4,1.9,2.6}, kThick[]{1,1.5,2.4,4,7}, kHoles[]{0,.03,.08,.16,.3,.5}, kDoor[]{.55,.85,1.12,1.4}, kRoom[]{1,1.5,2.3,3.5,5,8,12,18,28,42}, kGap[]{20,10,6,4,2.6,1.7}, kCells[]{1,2,3,4,6,9,14,20,30,45};
struct Gene { const char* id; std::int8_t Parts::*at; int low, high; bool any; Said name; };        // any: every value may follow every other, not only the next one
inline constexpr Gene kGenes[]{
    {"wall",&Parts::wall,-1,kFabrics-1,true,{"стена","wall"}},{"cover",&Parts::cover,-1,kFabrics-1,true,{"кровля","cover"}},{"frame",&Parts::frame,-1,kFabrics-1,true,{"опоры","posts"}},{"pane",&Parts::pane,-1,kFabrics-1,true,{"заслон в проёме","pane"}},
    {"top",&Parts::top,0,3,true,{"вид кровли","kind of cover"}},{"sides",&Parts::sides,0,4,true,{"сколько сторон закрыто","sides closed"}},{"round",&Parts::round,0,1,true,{"план","plan"}},{"span",&Parts::span,0,11,false,{"пролёт","span"}},{"cells",&Parts::cells,0,9,false,{"комнат на этаже","rooms on a floor"}},
    {"storeys",&Parts::storeys,0,13,false,{"этажи","storeys"}},{"below",&Parts::below,0,6,false,{"глубина","depth"}},{"raised",&Parts::raised,0,4,false,{"подъём над землёй","raised"}},{"tall",&Parts::tall,0,5,false,{"высота стены","height of a wall"}},{"thick",&Parts::thick,0,4,false,{"толщина","thickness"}},
    {"holes",&Parts::holes,0,5,false,{"проёмы","holes"}},{"door",&Parts::door,0,3,false,{"вход","door"}},{"room",&Parts::room,0,9,false,{"место на жителя","room for one"}},{"gap",&Parts::gap,0,5,false,{"проход между домами","way between houses"}},{"joined",&Parts::joined,0,2,false,{"общие стены","shared walls"}}};
inline constexpr int kGeneCount=int(sizeof kGenes/sizeof kGenes[0]);

// ---- What it does and what it takes -------------------------------------------------------------------------------------------------------------------

enum class Gain : std::uint8_t { Warm, Cool, Rain, Beasts, Rays, Store, Work, Yard }; inline constexpr int kGains=8;
inline constexpr std::array<Said,kGains> kGainSaid{{{"тепло","warmth"},{"тень и прохлада","shade and cool"},{"сухо в дождь","dry in rain"},{"защита от зверей","safe from beasts"},{"защита от излучения","safe from rays"},{"запасы","stores"},{"место для работы","room to work"},{"простор вокруг","room about it"}}};
struct View;
/// Marks 0..1 of whoever judges ease (Ease.h) or charm (Taste.h). Called thousands of times: no memory, no words.
struct Judge { double (*mark)(const View&, const void*)=nullptr; const void* self=nullptr; };

/// A house measured. Everything a judge or a page may ask. Lengths m, areas m2, hours for one head.
struct View {
    Parts parts; No no=No::None; double span=0, wideM=0, deepM=0, storeyM=0, highM=0, belowM=0, raisedM=0, wallM=0, coverM=0, baseM=0, doorHigh=0, doorWide=0, holesM2=0, gapM=0; int storeys=1, below=0, rooms=1, joined=0;     // wideM, deepM: outside; wallM: mean thickness; baseM: at the ground; holesM2: of all storeys
    double floorM2=0, footM2=0, landM2=0, heads=1, perHead=0, light=0, slender=0, eaten=0;       // floorM2: to live on; perHead: of it; landM2: for one head, with the way; light: 0..1, how well its floors are lit by day; eaten: share of the ground floor taken by what bears
    double winterC=0, summerC=0;            // inside, in a night of winter and at a noon of summer
    std::array<double,kFabrics> kg{}; double hours=0, dig=0, keep=0, lasts=1, stairs=0, land=0, jam=0; std::array<double,kGains> gain{}; double ease=0, charm=0;      // for one head; hours: once; keep, stairs, land, jam, gain: a year; jam: lost in the crowd on its street; ease, charm: marks
    double use() const { double s=-stairs-land-jam; for (double g:gain) s+=g; return s; }
    const Matter* wallOf() const { return parts.wall<0 ? nullptr : &matter(parts.wall); } const Matter* coverOf() const { return parts.cover<0 ? nullptr : &matter(parts.cover); }
};

struct Asked { double landHours=0; Judge ease, charm; };         // landHours: what a m2 costs a year there, in hours; town() finds it

namespace detail {
inline double soft(double x) { return 1-dmath::exp(-std::max(0.,x)); }
/// How far a swing outside comes through: tau hours of holding against a period in hours.
inline double damp(double tau, double period) { const double w=2*kPi*tau/period; return 1/std::sqrt(1+w*w); }
/// Room without a judge: to lie, to sit, to stand, some light. A stand-in for Ease.h.
inline double plain(const View& v, const Body& b) { const double head=v.parts.nothing() ? 0 : Ground::ramp(.6,1.25,v.storeyM/b.heightM); return v.parts.nothing() ? 0 : .5*soft(v.perHead/(b.lie()*9))+.2*head+.15*Ground::ramp(.5,1.1,v.doorHigh/b.heightM)+.15*v.light; }
}

/// Everything about one house, in about a microsecond. no: why it cannot be; the rest is then unfinished.
inline View measure(const Place& p, const Body& b, const Time& t, const Parts& q, const Asked& ask={}) {
    using detail::soft; const auto ramp=&Ground::ramp; View v; v.parts=q; const double g=p.gravity, G=g/9.81, h=b.heightM; const auto fail=[&](No n) { v.no=n; return v; }; const auto top=Cover(q.top); const auto bad=[&](int f) { return f>=0 && t.price[std::size_t(f)]>=kNone; };
    if (bad(q.wall) || bad(q.cover) || bad(q.frame) || bad(q.pane)) return fail(No::Learn);
    if ((top==Cover::None)!=(q.cover<0) || (q.sides>0)!=(q.wall>=0) || (q.pane>=0 && (!matter(q.pane).clear || q.holes==0)) || (q.frame>=0 && !matter(q.frame).rod)) return fail(No::Senseless);
    if (q.round && (q.cells>0 || q.joined>0)) return fail(No::Senseless);
    const Matter *W=v.wallOf(), *C=v.coverOf(), *F=q.frame<0 ? nullptr : &matter(q.frame); const bool roofed=C!=nullptr, closed=q.sides==4; const int n=int(kStoreys[q.storeys]);
    if ((W && W->clear) || (C && C->clear && top!=Cover::Hung)) return fail(No::Weak); if (W && W->sheet && !F) return fail(No::Weak); if (q.holes>0 && !closed) return fail(No::Senseless);
    if (n>1 && (!roofed || !closed || q.tall<2 || top==Cover::Hung)) return fail(No::Senseless); if (q.below>1 && !roofed) return fail(No::Senseless); if (q.raised>0 && (!F || q.below>0)) return fail(No::Weak); if (q.nothing() && (q.holes || q.storeys || q.cells || q.frame>=0)) return fail(No::Senseless);

    // Sizes. A row of rooms two deep once there are more than three; a round one is one room to a floor.
    const double L=v.span=kSpan[q.span]*h/1.7, wallHigh=q.sides>0 || roofed ? kTall[q.tall]*h : 0, rise=top==Cover::Vault ? L*.5 : top==Cover::Hung ? L*.32 : 0; const int rooms=v.rooms=int(kCells[q.cells]), deep=rooms>3 ? 2 : 1, along=(rooms+deep-1)/deep;
    const double inside=q.round ? kPi/4*L*L : L*L*along*deep, rim=q.round ? kPi*L : 2*L*(along+deep), inner=q.round ? 0 : L*(along*(deep-1)+deep*(along-1)); v.storeys=n; v.storeyM=roofed || q.sides>0 ? (n>1 ? wallHigh : wallHigh+.6*rise+kBelow[std::min<int>(q.below,1)]*(q.below==1 ? h : 0)) : 0;
    if (roofed && v.storeyM<.6*h) return fail(No::Senseless); if ((rooms>1 || n>1) && L<1.3*h) return fail(No::Senseless); if (!roofed && W && wallHigh<.5*h-1e-9) return fail(No::Senseless); if (n>1 && wallHigh<1.05*h) return fail(No::Senseless); if (wallHigh==0 && W) return fail(No::Senseless);
    v.below=q.below>1 ? int(kBelow[q.below]) : 0; v.belowM=q.below==1 ? .4*h : v.below*1.25*h; v.raisedM=kRaised[q.raised]; v.highM=v.raisedM+(n>1 ? n*(wallHigh+.25) : wallHigh)+rise; const double floors=(n>1 || roofed || q.sides>0 || q.raised>0 ? n : 0)+v.below+(q.nothing() ? 1 : 0); if (floors<=0) { if (q.below!=1) return fail(No::Senseless); }
    const double all=std::max(1.,floors)*inside;

    // Strength. Loads: people and goods on a floor, a storm on a cover, the weight of everything above.
    const double q0=.5*p.airDense*p.stormMps*p.stormMps, live=(b.kg/65*900+500)*G, snow=p.warmC-p.seasonC<-2 ? 900*G : 0; std::array<double,kFabrics> kg{}; const auto put=[&](int f, double m) { kg[std::size_t(f)]+=m; };
    const bool tough=W && W->pull>1e6; double coverKg=0, floorKg=0; const double reach=F ? (q.frame==int(Fabric::Pole) ? (p.trees>.05 ? 11 : 6.5) : 60) : 0;
    // A flat cover or a floor between two walls: a slab of its own stuff if that bears pull, else beams with something over them.
    const auto lay=[&](double load, int over, double overM, double& beamKg, double& skinM) -> bool {
        const Matter& o=matter(over); beamKg=0; if (F) { if (L>reach) return false; const double w=load+o.dense*g*overM, gap=q.frame==int(Fabric::Pole) ? .5 : 1.5, s=F->pull/3; double d=dmath::pow(32*w*gap*L*L/8/(kPi*s),1/3.); d=std::max({d,L/28,F->least}); const double hollow=q.frame==int(Fabric::Iron) || q.frame==int(Fabric::Carbon) ? .16 : 1; beamKg=F->dense*kPi/4*d*d*hollow/gap; skinM=overM; return o.sheet || overM>=.0005; }
        const double s=o.pull/3; if (s<3e5) return false; const double a=.375*L*L*o.dense*g/s, d=a+std::sqrt(a*a+.75*L*L*load/s); if (d>L/4) return false; skinM=std::max({d,o.least,L/40}); return true; };
    if (roofed) {
        const double least=C->least*(C->sheet ? 1 : kThick[q.thick]); double beam=0, m=least;
        if (top==Cover::Flat) { if (!lay(std::max(live*.5+snow,q0*.6),q.cover,least,beam,m)) return fail(No::Weak); if (C->sheet && p.rainMm>150) m*=1.5; coverKg=C->dense*m; v.coverM=m; if (F) put(q.frame,beam*inside); }
        else if (top==Cover::Vault) { if (C->sheet) return fail(No::Weak); const double R=L/2; const bool ribs=F && C->pull<1e6; if (C->pull<1e6 && !ribs) m=std::max({m,L/25,L*L*std::sqrt(G)/70}); if (!ribs) { const double s=C->press/6-C->dense*g*R*1.5; if (s<=0) return fail(No::Weak); m=std::max(m,(snow+live*.3+q0*.5)*R/s); if (C->pull<1e6 && C->dense*g*m<q0*.45) return fail(No::Weak); }
            if (ribs) { const double w=C->dense*g*m+snow+q0*.7, d=std::max(dmath::pow(32*w*.6*R*R*.12/(kPi*F->pull/3),1/3.),std::max(F->least*.6,L/90)); put(q.frame,F->dense*kPi/4*d*d/.6*inside*1.7); } coverKg=C->dense*m*1.8; v.coverM=m; }
        else { if (!C->sheet || !F) return fail(No::Weak); const double pull=(q0*.7+snow)*L/(8*.32); m=std::max(C->least,pull*4/C->pull); coverKg=C->dense*m*1.25; v.coverM=m; const double tallest=wallHigh+rise, d=std::max(tallest/45,F->least); put(q.frame,F->dense*kPi/4*d*d*tallest*(1+inside/9)); }
        put(q.cover,coverKg*inside);
    }
    double floorFrame=0; if (n>1 || q.raised>0) { const int over=W && !W->sheet && W->pull>1e6 ? q.wall : F ? (q.cover>=0 && !C->sheet && C->pull<1e6 ? q.cover : q.frame) : q.wall; if (over<0) return fail(No::Weak); double beam=0, m=std::max(.02,matter(over).least*.6); if (!lay(live,over,m,beam,m)) return fail(No::Weak); floorKg=matter(over).dense*m; const double many=n-1+(q.raised>0); put(over,floorKg*inside*many); if (F) { put(q.frame,beam*inside*many); floorFrame=beam; } }
    // Walls bear, or posts bear and the wall is a skin. What bears grows towards the ground and eats the floor: that, not a rule, ends the height.
    const double perim=(rim+inner)*q.sides/4., area=inside, up=(coverKg*g+snow+live*.3)*area+(n-1)*((floorKg+floorFrame)*g+live)*area; double skin=0, base=0, mean=0; const double side=q0*1.3*v.highM*v.highM/2*std::sqrt(area);
    if (W) {
        skin=W->least*(W->sheet ? 1 : kThick[q.thick]); const bool bears=!F || (q.raised==0 && n==1 && !W->sheet); double t0=skin;
        if (!W->sheet) t0=std::max(t0,wallHigh/(tough ? 30 : F ? 22 : 9)); if (bears) { if (!tough && top==Cover::Vault && wallHigh>.3*h) t0=std::max(t0,L/(F ? 14 : 7)); if (!tough) t0=std::max(t0,wallHigh*p.quake*1.2); if (!roofed && !tough) t0=std::max(t0,std::sqrt(q0*1.2*wallHigh*wallHigh/2*6/(W->dense*g*wallHigh*3+1)));
            const double s=W->press/6, own=W->dense*g*wallHigh*n; if (own>=s) return fail(No::Weak); base=std::max(t0,(up/std::max(perim,.1)+0.)/(s-own)); const double sway=side/(tough ? W->press/6 : 1)/(perim*std::sqrt(area)/4); if (tough) base+=sway; mean=std::max(t0,(t0+base)/2); if (!tough && n>1 && (n*wallHigh*p.quake*2>std::sqrt(area) || base<n*wallHigh*p.quake*.28)) base=std::max(base,n*wallHigh*p.quake*.28), mean=(t0+base)/2; }
        else base=mean=t0;
        v.wallM=mean; put(q.wall,W->dense*mean*perim*(wallHigh*n)*(1-(closed ? kHoles[q.holes] : 0)));
    }
    double posts=0; if (F && (n>1 || q.raised>0 || !W || W->sheet) && (roofed || q.raised>0) && top!=Cover::Hung) {
        const double load=up+(W ? W->dense*mean*g*perim*wallHigh*n : 0)+(q.raised>0 ? (floorKg*g+live)*area : 0), s=F->press/5, H=v.raisedM+wallHigh*n, own=F->dense*g*H; if (own>=s) return fail(No::Weak); posts=load/(s-own)+side/(s*std::sqrt(area)*.35); const double thin=std::max(F->least,(wallHigh+v.raisedM)/30); posts=std::max(posts,kPi/4*thin*thin*(4+area/9)*(q.frame==int(Fabric::Pole) ? 1 : .3)); put(q.frame,F->dense*posts*(v.raisedM+wallHigh*n*.6)); }
    v.eaten=((W ? base*perim*(F && n>1 ? .8 : 1) : 0)*(n>1 ? 1 : 0)+posts)/std::max(area,.01); if (v.eaten>.34) return fail(No::Weak);
    const double out=2*(W ? base : 0); v.wideM=q.round ? L+out : L*along+out; v.deepM=q.round ? L+out : L*deep+out; v.baseM=base; v.footM2=q.round ? kPi/4*v.wideM*v.wideM : v.wideM*v.deepM; v.slender=v.highM/std::min(v.wideM,v.deepM);
    double mass=0; for (double k:kg) mass+=k; if (v.slender>(tough || F ? 9 : 3.5) || (n>1 && !tough && !F)) return fail(No::Weak);

    // Who lives in it. Stairs and passages take their part.
    const double passage=n+v.below>1 || rooms>1 ? .14+.10*ramp(3,30,n) : 0; v.floorM2=all*(1-passage)*(1-.5*std::min(.3,v.eaten)); v.perHead=kRoom[q.room]*b.lie(); v.heads=v.floorM2/v.perHead; if (v.heads<1 || (q.nothing() && q.room!=1)) { if (!q.nothing()) return fail(No::Senseless); } if (q.nothing()) { v.heads=1; v.floorM2=v.perHead; } if (v.heads>t.people) return fail(No::Full); if (!q.nothing() && v.heads<std::min<double>(b.kin,t.people)) return fail(No::Senseless); if (q.joined>0 && t.stay<1) return fail(No::Senseless);
    const double N=v.heads, rock=std::max(0.,v.belowM-p.soilM), soil=v.belowM-rock; v.gapM=q.nothing() ? 0 : kGap[q.gap]*std::sqrt(h/1.7);
    { const double freeWide=v.wideM+(q.joined ? (q.joined==2 ? 0 : v.gapM/2) : v.gapM), freeDeep=v.deepM+v.gapM; v.landM2=q.nothing() ? b.lie()*3 : freeWide*freeDeep/N; }

    // Work once. Hauling, lifting, digging, putting together; many hands on one house lose time agreeing.
    double hours=0; for (int i=0;i<kFabrics;++i) if (kg[std::size_t(i)]>0) hours+=kg[std::size_t(i)]*(t.price[std::size_t(i)]+2*t.haulKm*1000/(b.walkMps*3600*b.loadKg)*(i==int(Fabric::Earth) ? .15 : i==int(Fabric::Cast) ? .3 : i==int(Fabric::Grown) ? .1 : 1)/std::sqrt(t.speed));
    v.dig=inside*(soil*t.digSoil+rock*t.digRock)*t.byHand(.8)*std::sqrt(std::max(.15,G))*(1+.12*v.belowM)*(q.below>1 ? 1.15 : 1); hours+=v.dig; if (q.below>1 && top==Cover::None) return fail(No::Weak); if (q.below>1 && p.rainMm>1400) hours*=1.2;
    hours+=mass*g*v.highM*.5/(75*.35*3600)+t.byHand(.7)*((roofed ? inside*.5 : 0)+perim*wallHigh*n*.25+all*.3*(n>1))+t.byHand(.6)*(closed ? 3+.8*std::sqrt(kHoles[q.holes]*rim*wallHigh*n)*(q.holes>0) : 0); if (n>3) hours*=1+.012*n; const double agree=1+.10*std::max(0.,dmath::log(N/std::max(4.,b.band/6.)))/std::sqrt(1+.15*(t.hand-1)); hours*=agree;
    // Holes and the door.
    v.doorHigh=closed ? kDoor[q.door]*h : roofed ? wallHigh+rise*.5 : 0; v.doorWide=b.wideM*(q.door>1 ? 1.7 : 1.25); if (closed && v.doorHigh>std::max(wallHigh+rise*.55,.55*h)+1e-9) return fail(No::Senseless); const double face=rim*(1-.36*q.joined*(q.round ? 0 : 1))*wallHigh; v.joined=q.joined; v.holesM2=closed ? kHoles[q.holes]*face*n : 0; if (q.joined && (top==Cover::Hung || !W || W->sheet)) return fail(No::Senseless);
    if (closed && !tough && !(F) && q.holes>3) return fail(No::Weak); if (q.pane>=0) { const double add=v.holesM2*matter(q.pane).dense*matter(q.pane).least*1.2; kg[std::size_t(q.pane)]+=add; hours+=add*t.price[std::size_t(q.pane)]+v.holesM2*.4*t.byHand(.7); }
    if (n>4 && t.lifts) hours+=n*wallHigh*(.6+N/90)*3; v.hours=hours/N; for (int i=0;i<kFabrics;++i) v.kg[std::size_t(i)]=kg[std::size_t(i)]/N;
    // How long it stands: the weakest part under rain; a cover that sheds water saves the wall.
    { double worst=600; const double damp=ramp(100,900,p.rainMm); const auto stand=[&](const Matter& m, bool under) { const double wet=under ? damp*.35 : damp; return m.wet*wet+m.dry*(1-wet); }; double patch=0; const auto part=[&](int f, bool under, double share) { const double y=stand(matter(f),under); patch+=share/y; worst=std::min(worst,std::max(y*2.5,20.)); };
      double sum=1e-9; for (int i=0;i<kFabrics;++i) sum+=kg[std::size_t(i)]*std::min(t.price[std::size_t(i)]+.02,50.); for (int i=0;i<kFabrics;++i) if (kg[std::size_t(i)]>0) part(i,roofed && i!=q.cover,kg[std::size_t(i)]*std::min(t.price[std::size_t(i)]+.02,50.)/sum);
      if (q.nothing()) { v.lasts=1; v.keep=0; } else { v.lasts=std::min({worst,t.stay,p.quake>.15 && !tough && !F ? 60. : 600.}); v.keep=t.stay<2 ? 0 : v.hours*.45*patch+.05*all/N*t.byHand(.4);
        // Fire takes what burns, more where the air is rich, where houses stand close and storeys lie over each other; with it some who sleep there.
        double fed=0; for (int i=0;i<kFabrics;++i) if (kFabric[std::size_t(i)].burns) fed+=kg[std::size_t(i)]; if (fed>0) { const double chance=.0015*soft(fed/inside/12)*(p.oxygen<.16 ? 0 : 1+25*ramp(.21,.36,p.oxygen))*(b.fire ? 1 : .4)*(1+6*soft(5/std::max(v.gapM,.5)-.4)*soft(t.people/400.))*(1+.6*(n-1))*(t.stay<1 ? .3 : 1); v.keep+=std::min(.3,chance)*(v.hours+.02*b.lifeYears*.4*kHours*t.hand); } } }

    // Heat. Four hours of the year stand for all: night and noon in winter and in summer.
    const double air=dmath::pow(p.airDense/1.22,.6), shielded=(q.sides/4.)*(wallHigh>0 ? 1 : 0), wind=p.windMps*(1-.92*shielded)*(q.below ? .5 : 1), filmOut=4.5+7*air*dmath::pow(p.windMps,.6), filmIn=4.5+3.2*air; const double wallU=W ? 1/(1/filmIn+mean/W->leads+1/filmOut) : filmIn, coverU=C ? 1/(1/filmIn+v.coverM/C->leads+(F && !C->sheet ? .1 : 0)+1/filmOut) : filmIn;
    const double wallA=face*n, paneU=q.pane>=0 ? 1/(1/filmIn+1/filmOut) : 11*air, doorA=v.doorHigh*v.doorWide*(1+N/40)*.3; const double UA=wallA*(1-(closed ? kHoles[q.holes] : 0))*wallU+v.holesM2*paneU+doorA*8*air+inside*coverU*(top==Cover::Vault ? 1.8 : 1)+.25*N*p.airDense*1.0*(1.2*b.watts/100)*10, groundUA=inside*(.9+(q.below>1 ? 2.2*v.below : q.below==1 ? .5 : 0))+(q.below>1 ? rim*v.belowM*.8 : 0);
    double hold=0; if (W) hold+=std::min(mean,.14)*W->dense*900*perim*wallHigh*n; if (C) hold+=std::min(v.coverM,.14)*C->dense*900*inside*1.3; hold+=n>1 ? floorKg*inside*(n-1)*700 : 0; hold+=inside*.05*1500*900*(q.raised ? 0 : .6); const double tau=hold/(UA+groundUA)/3600, dayIn=detail::damp(tau,p.dayHours), under=groundUA/(UA+groundUA), deepSeason=q.below>1 ? .35 : .75;
    const bool inHouse=roofed && closed; const double R0=.155*(1.1+2.2*b.fur), skinC=33.5, rest=.75*b.watts/b.skinM2; const auto needs=[&](double T, double v0) { const double R=R0+1/(4.5+7*air*dmath::pow(std::max(v0,.05),.6)); return std::max(0.,(skinC-T)/R-rest)*b.skinM2*.75; };      // W that a sleeper lacks; .75: curled up
    const double nightHours=8*365., sun=p.sunK; double cold0=0, cold1=0, hot0=0, hot1=0; const double hotAt=29, fireOpen=t.fuelHours*20; const double gainW=N*b.watts*.8;
    for (int s=-1;s<=1;s+=2) {
        const double T=p.warmC+s*.7*p.seasonC, night=T-p.dayC, noon=T+p.dayC; const double lack0=needs(night,p.windMps); cold0+=lack0*nightHours/2*3600/1e6*std::min(t.foodHours,fireOpen);
        const double lifted=inHouse ? gainW/(UA+groundUA) : 0, mid=(1-under)*T+under*(p.warmC+s*.7*p.seasonC*deepSeason); double tn=inHouse ? mid-p.dayC*dayIn+lifted : night+(roofed ? 1.5 : 0)+(q.below==1 ? 1 : 0), td=inHouse ? mid+p.dayC*dayIn+lifted*.5+sun*(.15*kHoles[q.holes]*8+(C ? .5*coverU/filmIn : 0)) : noon+(roofed ? sun*.25 : sun)-(W ? 0 : 0);
        const double lack=needs(tn,inHouse ? .1 : wind); double costs=lack*nightHours/2*3600/1e6*std::min(t.foodHours,inHouse ? kNone : fireOpen*(1-.6*shielded)); if (inHouse) { double need=tn; for (int k=0;k<3 && lack>0;++k) need+=needs(need,.1)/(b.skinM2*.75)*.3; const double heat=(UA+groundUA*.4)*(need-tn)/N; costs=std::min(costs,heat*nightHours/2*3600/1e6*t.fuelHours/.5); } cold1+=costs;
        const auto idle=[&](double x) { return 900*ramp(hotAt,hotAt+17,x)*t.hand; }; hot0+=idle(noon+sun); hot1+=std::min(idle(td),inHouse && t.lamps ? std::max(0.,td-hotAt)*UA/N*4*365*3600/1e6*t.fuelHours*.4 : kNone); if (s<0) v.winterC=tn; else v.summerC=td; }
    v.gain[int(Gain::Warm)]=cold0-cold1; v.gain[int(Gain::Cool)]=hot0-hot1;
    // Rain: hours in which nothing dry is to be had.
    { const double wetHours=std::min(2500.,p.rainMm/2.2), keepOff=roofed ? .55+.45*shielded : 0; v.gain[int(Gain::Rain)]=wetHours*.30*keepOff*std::min(t.hand,3.); }
    // Beasts: a watch by night and lives lost. A wall, a cover, a height no beast climbs.
    { const double open=p.beasts*(b.fire ? .6 : 1), firm=W ? (W->sheet || q.wall==int(Fabric::Brush) ? .55 : 1) : 0, wallStop=firm*shielded*(roofed ? 1 : ramp(.8,2.4,wallHigh*G)*.6), highStop=ramp(1.2,4.5,v.raisedM*G)*.85, stop=std::max(wallStop,highStop), tamed=t.people>400 ? .35 : 1; const double watch=nightHours/std::max(6,std::min(b.band,60)), lost=.004*b.lifeYears*.5*kHours*.35; v.gain[int(Gain::Beasts)]=open*tamed*(watch+lost)*stop; }
    // Rays: what the air does not stop, a roof does by its weight.
    { const double dose=(1.2+350*dmath::exp(-p.column/150))*(p.magnet ? 1 : 1.6)*1e-3, roof=roofed ? 1-dmath::exp(-(coverKg*.1+v.belowM*160)/90) : 0; v.gain[int(Gain::Rays)]=dose*.05*b.lifeYears*.4*kHours*.6*roof*t.hand; }
    // Stores: what is laid by for the lean part of the year rots or is eaten by others under the open sky.
    { const double lean=t.stay<2 ? 0 : std::min(.55,.15+p.seasonC/30+ramp(700,250,p.rainMm)*.2), dry=(roofed ? .5 : 0)*(1+shielded)*(1-.3*(q.below>1)*ramp(500,1300,p.rainMm)), space=soft((v.perHead-b.lie())/(.55*b.lie())); v.gain[int(Gain::Store)]=lean*.35*b.watts*kYear/1e6*t.foodHours*dry*space*(t.era>=Era::Driven ? .4 : 1); }
    // Work under a cover, by daylight as far as it reaches from a hole, later by lamps.
    { const double depth=std::max(1.,(q.round ? L/2 : L*(deep==2 ? 1 : .5))/(2.2*std::max(wallHigh,.5))), open=closed ? kHoles[q.holes]*(wallA/n)/std::max(inside,.1)*(q.pane>=0 ? 1 : .8) : roofed ? .25 : 0, sky=std::min(1.,2.2*v.gapM/std::max(v.highM,.1)+.1); v.light=roofed || q.sides>0 ? soft(open/.05)/depth*sky : 1; if (q.below>1) v.light*=(n>=1 && (roofed && closed) ? double(n)/(n+v.below) : .2); const double see=t.lamps ? .75+.25*v.light : v.light, space=soft((v.perHead-1.3*b.lie())/(3.5*b.lie())); const double lostOut=.12+.35*ramp(200,1500,p.rainMm)+.3*ramp(12,-8,p.warmC)+(t.era>=Era::Driven ? .2 : 0); v.gain[int(Gain::Work)]=roofed ? t.indoor*1700*std::min(.75,lostOut)*space*see*(inHouse ? 1 : .55)*t.hand : 0; }
    v.gain[int(Gain::Yard)]=q.nothing() ? 0 : -22*(1-soft(v.gapM/(6*std::sqrt(h/1.7))))*std::min(2.,t.hand)/std::sqrt(std::max(1.,N/8));
    // Up and down four times a day, on foot or drawn up.
    if (n+v.below>1 || q.raised>0) { const double mid=v.raisedM+.5*(n-1)*(wallHigh+.25)+(v.below>0 ? .3*v.belowM : 0), foot=mid/(.22/std::sqrt(std::max(G,.2)))/3600+b.kg*g*mid/.22/1e6*t.foodHours/t.hand, lift=mid>8 && t.lifts ? 45./3600+mid/1.5/3600 : kNone; v.stairs=4*365*std::min(foot,lift)*t.hand*(b.climbs ? .6 : 1); }
    // One in twenty is on the way at any time, and what drives wants more room than what walks. A higher house leaves more street for each.
    if (!q.nothing() && t.people>150) { const double street=std::max(.05,v.landM2-v.footM2/N), asks=.05*(t.era>=Era::Driven ? 9 : 2.5)*h*h/2.9; v.jam=120*t.hand*std::min(3.,asks/street); }
    v.land=v.landM2*ask.landHours; v.ease=ask.ease.mark ? ask.ease.mark(v,ask.ease.self) : detail::plain(v,b); v.charm=ask.charm.mark ? ask.charm.mark(v,ask.charm.self) : 0; return v;
}

/// Hours a year left for one head when everything is paid: what the choice goes by. The same sum as weigh::worth().
struct Sum { double use=0, ease=0, charm=0, cost=0, net=-kNone; };
inline Sum sum(const View& v, const Time& t) { Sum s; if (v.no!=No::None) return s; s.use=v.use(); s.ease=t.ease*t.spare*kHours*v.ease; s.charm=t.charm*t.spare*kHours*v.charm; s.cost=v.hours*(1/std::max(v.lasts,.1)+1/std::max(t.patience,.1))+v.keep; s.net=s.use+s.ease+s.charm-s.cost; return s; }

// ---- The search ---------------------------------------------------------------------------------------------------------------------------------------

/// One change on the way from the house of the parents to a better one. won: hours a year for one head it brought; by: what of Gain spoke loudest for it, -1 ease,
/// -2 charm, -3 that it is cheaper, -4 less way or stairs.
struct Step { Parts parts; double won=0; int by=-3; std::array<std::int8_t,2> genes{-1,-1}; };
struct Found { Parts parts; View view; Sum sum; std::vector<Step> steps; double nothing=0; int tried=0; };      // nothing: Sum::net without any house
namespace detail {
/// Why b is better than a.
inline int because(const View& a, const Sum& sa, const View& b, const Sum& sb) {
    double best=sa.cost-sb.cost; int by=-3; for (int i=0;i<kGains;++i) if (const double d=b.gain[std::size_t(i)]-a.gain[std::size_t(i)]; d>best) { best=d; by=i; }
    if (sb.ease-sa.ease>best) { best=sb.ease-sa.ease; by=-1; } if (sb.charm-sa.charm>best) { best=sb.charm-sa.charm; by=-2; } if (const double d=a.stairs+a.land+a.jam-b.stairs-b.land-b.jam; d>best) by=-4; return by;
}
/// Some parts only make sense together: a wall wants a number of sides, a cover a kind. What a change leaves without sense is put right in the plainest way.
inline Parts settle(Parts q) {
    if (q.wall<0) { q.sides=0; q.holes=0; q.joined=0; } else if (q.sides==0) q.sides=4; if (q.cover<0) q.top=0; else if (q.top==0) q.top=matter(q.cover).sheet ? 3 : 2; if (q.sides<4) q.holes=0; if (q.holes==0) q.pane=-1; if (q.round) { q.cells=0; q.joined=0; } return q;
}
}
/// The best house there could be when none is wanted: to say what it would cost and give.
inline Found cheapest(const Place& p, const Body& b, const Time& t, const Asked& ask={}) {
    Found o; for (int w=-1;w<kFabrics;++w) for (int c=-1;c<kFabrics;++c) for (int f=-1;f<kFabrics;++f) for (int top=1;top<4;++top) for (int span=1;span<8;++span) { if (w<0 && c<0) continue; Parts q; q.wall=std::int8_t(w); q.cover=std::int8_t(c); q.frame=std::int8_t(f); q.top=std::int8_t(c<0 ? 0 : top); q.span=std::int8_t(span); q=detail::settle(q); const View v=measure(p,b,t,q,ask); if (v.no!=No::None) continue; const Sum s=sum(v,t); if (s.net>o.sum.net) { o.sum=s; o.view=v; o.parts=q; } } return o;
}
/// From `from` on, one or two parts at a time, always the change that is worth most, until none is. `most`: how many changes at the most; a people changes its
/// ways slowly. keep: what must be won at least, a share of what they have: nobody rebuilds for an hour a year.
inline Found seek(const Place& p, const Body& b, const Time& t, const Parts& from={}, const Asked& ask={}, int most=40, double keep=.002) {
    Found o; { const View v=measure(p,b,t,Parts{},ask); o.nothing=sum(v,t).net; o.view=v; o.sum=sum(v,t); }
    if (!(from==Parts{})) { const View v=measure(p,b,t,from,ask); if (v.no==No::None) { o.parts=from; o.view=v; o.sum=sum(v,t); } }
    struct Move { int gene, to; }; std::vector<Move> moves;
    for (int k=0;k<most;++k) {
        moves.clear(); for (int i=0;i<kGeneCount;++i) { const auto& e=kGenes[i]; const int now=o.parts.*e.at; for (int v=e.any ? e.low : std::max(e.low,now-2);v<=(e.any ? e.high : std::min(e.high,now+2));++v) { if (v==now) continue; if (i<4 && v>=0 && t.price[std::size_t(v)]>=kNone) continue; if ((i==3 && v>=0 && !matter(v).clear) || (i==2 && v>=0 && !matter(v).rod)) continue; moves.push_back({i,v}); } }
        View bestView; Sum best=o.sum; Parts bestParts=o.parts; std::array<std::int8_t,2> genes{-1,-1}; const double wants=o.sum.net+std::max(.5,std::fabs(o.sum.net-o.nothing)*keep); bool any=false;
        const auto attempt=[&](Parts q, int a, int c) { q=detail::settle(q); if (q==o.parts) return; ++o.tried; const View v=measure(p,b,t,q,ask); if (v.no!=No::None) return; const Sum s=sum(v,t); if (s.net>wants && s.net>best.net) { best=s; bestView=v; bestParts=q; genes={std::int8_t(a),std::int8_t(c)}; any=true; } };
        for (const auto& m:moves) { Parts q=o.parts; q.*kGenes[m.gene].at=std::int8_t(m.to); attempt(q,m.gene,-1); }
        // Two parts at once: a wall is of no use without a cover, a floor more not without posts that bear it.
        for (std::size_t i=0;i<moves.size();++i) for (std::size_t j=i+1;j<moves.size();++j) { if (moves[i].gene==moves[j].gene) continue; Parts q=o.parts; q.*kGenes[moves[i].gene].at=std::int8_t(moves[i].to); q.*kGenes[moves[j].gene].at=std::int8_t(moves[j].to); attempt(q,moves[i].gene,moves[j].gene); }
        if (!any) break;
        o.steps.push_back({bestParts,best.net-o.sum.net,detail::because(o.view,o.sum,bestView,best),genes}); o.parts=bestParts; o.view=bestView; o.sum=best;
    }
    // What the parents had may be worth nothing in another place: then they begin anew from the open sky.
    if (o.sum.net<o.nothing && !(from==Parts{})) { const int tried=o.tried; o=seek(p,b,t,Parts{},ask,most,keep); if (o.parts.nothing()) { const auto plain=cheapest(p,b,t,ask); if (plain.sum.net>o.sum.net) o=seek(p,b,t,plain.parts,ask,most,keep); } o.tried+=tried; }
    return o;
}

/// The nearest things that were not taken: for every part its best other value, and what that would cost them. why: the first reason if it cannot be at all.
struct Rival { Parts parts; int gene=0; double loses=0; No no=No::None; int by=-3; };
inline std::vector<Rival> rivals(const Place& p, const Body& b, const Time& t, const Found& f, const Asked& ask={}) {
    std::vector<Rival> o; for (int i=0;i<kGeneCount;++i) { const auto& e=kGenes[i]; Rival r; r.gene=i; r.loses=kNone; for (int v=e.low;v<=e.high;++v) { if (v==f.parts.*e.at) continue; Parts q=f.parts; q.*e.at=std::int8_t(v); q=detail::settle(q); if (q==f.parts) continue; const View w=measure(p,b,t,q,ask);
            if (w.no!=No::None) { if (r.loses>=kNone) { r.no=w.no; r.parts=q; } continue; } const Sum s=sum(w,t); if (f.sum.net-s.net<r.loses) { r.loses=f.sum.net-s.net; r.parts=q; r.no=No::None; r.by=detail::because(w,s,f.view,f.sum); } } if (r.loses<kNone || r.no!=No::None) o.push_back(r); }
    std::stable_sort(o.begin(),o.end(),[](const Rival& a, const Rival& c) { return a.loses<c.loses; }); return o;
}

// ---- Neighbours ---------------------------------------------------------------------------------------------------------------------------------------

/// A town from its middle to its edge. Nobody sets storeys or streets: everybody goes to the middle and back, so near it land is dear, and who builds there
/// builds closer and higher as long as stairs and strength allow. ring[0] is the middle.
struct Ring { double fromM=0, toM=0, landHours=0, perKm2=0, built=0; View view; Sum sum; };       // built: share of the ground under houses
struct Town { double radiusM=0; int people=0; std::vector<Ring> rings; double streetM=0, mainM=0; bool streets=false; };        // streets: houses take more than a fifth of the ground about the middle, so that what is left between them is a way; streetM: between houses about the middle, mainM: the way that carries most
inline Town town(const Place& p, const Body& b, const Time& t, const Parts& from, const Asked& ask={}) {
    Town o; o.people=t.people; const double way=2*365*2/(b.walkMps*3600*std::max(1.,t.speed))*t.hand*(t.people>30000 ? .55 : 1);       // hours a year for a metre from the middle; a large town has more middles than one
    const double edge=.02*std::min(t.hand,4.); constexpr int kSteps=9; struct At { double price, land; View view; Sum sum; }; std::vector<At> all; Parts parts=from; const auto need=[&](const View& v) { return v.landM2*1.25; };      // squares, water, great roads
    // What is built at every price of land, from the edge up, each from the last: so a town grows.
    for (int i=0;i<kSteps;++i) { Asked a=ask; a.landHours=edge*dmath::pow(4.,double(i)); const auto f=seek(p,b,t,parts,a,12); parts=f.parts; all.push_back({a.landHours,need(f.view),f.view,f.sum}); if (i>0 && all.back().land>all[std::size_t(i-1)].land) all.back().land=all[std::size_t(i-1)].land; }
    const auto land=[&](double price) { if (price<=all.front().price) return all.front().land; for (std::size_t i=1;i<all.size();++i) if (price<=all[i].price) { const double k=dmath::log(price/all[i-1].price)/dmath::log(all[i].price/all[i-1].price); return all[i-1].land+(all[i].land-all[i-1].land)*k; } return all.back().land; };
    // The price rises towards the middle by what one saves who lives a metre nearer.
    const auto fill=[&](double R, std::vector<Ring>* rings) { constexpr int n=48; double price=edge, people=0; for (int i=n;i-->0;) { const double r0=R*i/n, r1=R*(i+1)/n, a=land(price), ring=kPi*(r1*r1-r0*r0); people+=ring/a; if (rings && i%6==0) { Ring g; g.fromM=r0; g.toM=R*(i+6)/n; g.landHours=price; g.perKm2=1e6/a; std::size_t k=0; while (k+1<all.size() && all[k+1].price<=price*2) ++k; g.view=all[k].view; g.sum=all[k].sum; g.built=std::min(1.,g.view.footM2/std::max(1.,g.view.heads)/a); rings->push_back(g); } price+=way*(R/n)/a; } return people; };
    double low=1, high=2e5; for (int i=0;i<44;++i) { const double mid=std::sqrt(low*high); (fill(mid,nullptr)<t.people ? low : high)=mid; } o.radiusM=high; fill(high,&o.rings); std::reverse(o.rings.begin(),o.rings.end());
    // The middle once more, at the price it came to: the steps above are coarse.
    { auto& r=o.rings.front(); Asked a=ask; a.landHours=r.landHours; const auto f=seek(p,b,t,r.view.parts,a,12); r.view=f.view; r.sum=f.sum; r.perKm2=1e6/need(r.view); r.built=std::min(1.,r.view.footM2/std::max(1.,r.view.heads)/need(r.view)); }
    const auto& m=o.rings.front().view; o.streetM=m.gapM; o.streets=!m.parts.nothing() && t.people>150 && m.footM2>.22*m.landM2*m.heads; o.mainM=o.streets ? std::clamp(m.gapM+b.wideM*std::sqrt(double(t.people))/28*(t.era>=Era::Driven ? 2.2 : 1),m.gapM,70.) : 0; return o;
}

/// In the units of Weigh.h, for one house. Stuffs are already in cost, at the prices of Time, so kg stays empty: else they would be paid for twice.
inline weigh::Option option(const View& v) {
    weigh::Option o; std::uint32_t id=2166136261u; for (const auto x:v.parts.row()) id=(id^std::uint8_t(x))*16777619u; o.id=v.parts.nothing() ? 0 : id; o.no=v.no; if (v.no!=No::None) return o; o.heads=v.heads; o.cost=v.hours*v.heads/kHours; o.keep=v.keep*v.heads/kHours; o.lasts=v.lasts; o.use=v.use()*v.heads/kHours; o.ease=v.ease; o.charm=v.charm; return o;
}

// ---- Ease ---------------------------------------------------------------------------------------------------------------------------------------------

/// Ease.h as a Judge: Fit fit=fitted(...); Asked ask; ask.ease=fit.judge();   (fit has to outlive ask)
struct Fit { ease::Wants wants; double sky=0; Judge judge() const { return {&Fit::mark,this}; }
    static ease::Thing thing(const View& v) { ease::Thing t; t.floorEach=v.perHead; t.ceiling=v.storeyM; if (v.parts.sides==4) { t.doorHigh=v.doorHigh; t.doorWide=v.doorWide; t.panes=v.holesM2/std::max(v.floorM2,.1)*std::min(1.,.3+v.light); t.shutters=1; } if (const auto* w=v.wallOf()) t.wallKg=w->dense*v.wallM; if (v.belowM>v.storeyM) t.wallKg=3000; if (v.storeys+v.below>1 || v.raisedM>0) { t.climb=std::max(v.raisedM+(v.storeys-1)*v.storeyM*.5,v.belowM*.5); t.lift=v.storeys>4; } if (v.gapM>0) t.street=v.gapM; return t; }
    static double mark(const View& v, const void* self) { const auto& f=*static_cast<const Fit*>(self); if (v.parts.nothing()) return f.sky; return ease::judge(f.wants,thing(v)).ease; } };
inline Fit fitted(const kindred::Traits& who, const Place& p, double light=1) { Fit f; f.wants=ease::wants(ease::body(who,p.rainMm),light,p.dayHours); f.sky=ease::judge(f.wants,ease::sky(p.rainMm,p.windMps)).ease; return f; }

// ---- Charm --------------------------------------------------------------------------------------------------------------------------------------------

/// Taste.h as a Judge of the bare form of a house: Looks l{style}; ask.charm=l.judge(); time.charm=folk.weight;   (l has to outlive ask). Ornament is not in it.
/// sky: the mark for no house at all, that of a middling one (assumed): else every house would be built for its looks alone.
struct Looks { taste::Style style; double sky=.45; Judge judge() const { return {&Looks::mark,this}; }
    static taste::Form form(const View& v) { const auto& q=v.parts; taste::Form f; f.round=q.round ? 1 : 0; f.curve=q.top>1 ? 1 : 0; f.slender=std::max(.1,v.highM)/std::max(.5,std::min(v.wideM,v.deepM)); f.storeys=v.storeys; f.joined=q.joined/2.; f.even=q.sides==1 || q.sides==3 ? .5 : 1; const double wall=std::max(1.,2*(v.wideM+v.deepM)*v.highM); f.open=std::min(1.,v.holesM2/wall);
        f.stuffs=(q.wall>=0)+(q.cover>=0 && q.cover!=q.wall)+(q.pane>=0)+(q.frame>=0 && q.sides<4 && q.frame!=q.cover && q.frame!=q.wall); f.stuffs=std::max(1,f.stuffs); const auto shine=[](int k) { return k<0 ? 0. : Fabric(k)==Fabric::Glass ? .7 : Fabric(k)==Fabric::Iron || Fabric(k)==Fabric::Film || Fabric(k)==Fabric::Ice ? .5 : 0.; }; f.gloss=shine(q.wall)*(1-f.open)+shine(q.pane)*f.open; return f; }
    static double mark(const View& v, const void* self) { const auto& l=*static_cast<const Looks*>(self); return v.parts.nothing() ? l.sky : taste::form(form(v),l.style); } };

// ---- For a scene --------------------------------------------------------------------------------------------------------------------------------------

/// The same stuffs in the numbers of fabric::Kind (Fabric.h).
inline constexpr std::array<int,kFabrics> kKind{12,0,10,3,5,9,8,13,19,17,23,18,22};
/// The house in parts: walls and domes as shells, posts, floors, covers, a ramp, holes for the way in, for light and for smoke. The same house, the same parts.
inline ::genesis::world::building::Building building(const View& v, std::uint32_t seed=1, bool smoke=false) {
    using namespace ::genesis::world::building; ::genesis::world::building::Building o; o.seed=seed; const auto& q=v.parts; o.size=std::max(v.wideM,v.deepM); if (q.nothing() || v.no!=No::None) return o;
    const auto how=[](int f) { switch (Fabric(f)) { case Fabric::Earth: case Fabric::Cast: case Fabric::Ice: return How::Moulded; case Fabric::Stone: return How::Laid; case Fabric::Woven: case Fabric::Film: return How::Woven; case Fabric::Grown: return How::Grown; case Fabric::Iron: case Fabric::Carbon: case Fabric::Glass: return How::Fixed; default: return How::Tied; } };
    const auto add=[&](Part p, int f) { p.how=how(f); p.fabric=kKind[std::size_t(f)]; o.parts.push_back(std::move(p)); return int(o.parts.size())-1; }; const double X=v.deepM/2, Y=v.wideM/2, corner=q.round ? 0 : 1, rise=q.top==2 ? v.span*.5 : q.top==3 ? v.span*.32 : 0, wall=std::max(0.,v.highM-v.raisedM-rise), foot=v.raisedM>0 ? v.raisedM : -v.belowM; int shell=-1;
    const auto post=[&](double x, double y, double z0, double z1, double r, int f) { Part p; p.kind=Kind::Post; p.x=p.x1=x; p.y=p.y1=y; p.z=z0; p.z1=z1; p.profile={{0,r},{1,r*.85}}; add(p,f); };
    const int across=q.round ? 1 : std::max(1,int(std::lround(v.wideM/v.span))), deep=q.round ? 1 : std::max(1,int(std::lround(v.deepM/v.span)));
    if (q.wall>=0 && q.sides==4 && wall-foot+v.raisedM>0) { Part p; p.kind=Kind::Shell; p.z=foot; p.long_=X; p.wide=Y; p.square=corner; p.thick=v.wallM; const double h=v.raisedM+wall-foot; p.profile={{0,1},{h,1}}; shell=add(p,q.wall); }
    else if (q.wall>=0) for (int i=0;i<q.sides;++i) { Part p; p.kind=Kind::Shell; const bool side=i>0 && i<3; p.x=side ? 0 : i==0 ? -X : X; p.y=side ? (i==1 ? -Y : Y) : 0; p.z=foot; p.long_=side ? X : v.wallM/2+.02; p.wide=side ? v.wallM/2+.02 : Y; p.square=1; p.thick=v.wallM; p.profile={{0,1},{v.raisedM+wall-foot,1}}; add(p,q.wall); }
    if (q.frame>=0 && (q.wall<0 || matter(q.wall).sheet || v.storeys>1 || v.raisedM>0) && q.top!=3) for (int i=0;i<=deep;++i) for (int j=0;j<=across;++j) { const double r=std::max(.04,std::sqrt(v.eaten*v.footM2/kPi/((deep+1)*(across+1)))); post(-X*.94+1.88*X*i/deep,-Y*.94+1.88*Y*j/across,std::min(0.,foot),v.raisedM+wall,std::min(r,.9),q.frame); }
    const int slab=q.wall>=0 && !matter(q.wall).sheet && matter(q.wall).pull>1e6 ? q.wall : q.frame>=0 ? q.frame : q.wall; const double step=v.storeys>1 ? wall/v.storeys : 0; if (slab>=0) { if (v.raisedM>0) { Part p; p.kind=Kind::Slab; p.z=v.raisedM; p.long_=X; p.wide=Y; p.square=corner; p.thick=.15; add(p,slab); } for (int i=1;i<v.storeys;++i) { Part p; p.kind=Kind::Slab; p.of=shell; p.z=v.raisedM+i*step; p.long_=X; p.wide=Y; p.square=corner; p.thick=.25; add(p,slab); } }
    int cover=-1; if (q.cover>=0 && q.top==2 && v.rooms>1) {        // a vault over every room
        for (int i=0;i<deep;++i) for (int j=0;j<across;++j) { Part p; p.kind=Kind::Cover; p.of=shell; p.x=-X+(2*i+1)*X/deep; p.y=-Y+(2*j+1)*Y/across; p.z=v.raisedM+wall; p.long_=X/deep; p.wide=Y/across; p.square=1; p.thick=v.coverM; for (int k=0;k<=8;++k) { const double a=kPi/2*k/8; p.profile.push_back({rise*dmath::sin(a),k==8 ? 0. : dmath::cos(a)}); } const int c=add(p,q.cover); if (cover<0) cover=c; } }
    else if (q.cover>=0) { Part p; p.kind=wall-foot+v.raisedM>0 || shell>=0 ? Kind::Cover : Kind::Shell; p.of=shell; p.z=v.raisedM+wall; p.long_=X; p.wide=Y; p.square=corner; p.thick=v.coverM;
        if (q.top==1) { p.kind=Kind::Slab; p.thick=std::max(v.coverM,.05); } else if (q.top==2) for (int i=0;i<=8;++i) { const double a=kPi/2*i/8; p.profile.push_back({rise*dmath::sin(a),i==8 ? 0. : dmath::cos(a)}); } else p.profile={{0,1},{rise*.22,.62},{rise*.5,.32},{rise,.0}};
        cover=add(p,q.cover); if (q.top==3) post(0,0,std::min(0.,foot),v.raisedM+wall+rise,.06+.01*v.span,q.frame); }
    const int cut=shell>=0 ? shell : cover; if (q.sides==4 && cut>=0) { const auto hole=[&](int of, double a, double up, double r, Use u, int f) { Part p; p.kind=Kind::Hole; p.of=of; p.angle=a; p.up=up; p.radius=r; p.use=u; p.how=how(f); p.fabric=q.pane>=0 && u==Use::Light ? kKind[std::size_t(q.pane)] : -1; o.parts.push_back(p); };
        const double floor=v.raisedM>0 ? 0 : v.belowM, r=v.doorHigh/2; hole(cut,0,floor+r,r,Use::Way,q.wall);
        // The holes of every storey: each wall gets its share, evenly and clear of the corners; on the ground none where the door is. No more than a scene can bear, then larger ones.
        if (v.holesM2>0) { const int storeys=std::min(v.storeys,20); const double each=v.holesM2/storeys, most=std::min({.42*(v.storeys>1 ? step : std::max(wall,.6)),1.6,.4*X,.4*Y}); const int n=std::clamp(int(std::ceil(each/(kPi*most*most))),2,40);
            std::vector<std::pair<double,double>> at; if (q.round) for (int i=0;i<n;++i) at.push_back({2*kPi*(i+.5)/n,2*kPi*X/n}); else for (int k=0;k<4;++k) { const double half=k%2 ? X : Y; const int m=std::max(1,int(std::lround(n*half/(2*(X+Y))))); for (int i=0;i<m;++i) { const double along=-half+2*half*(i+.5)/m; at.push_back({k==0 ? dmath::atan2(along,X) : k==1 ? dmath::atan2(Y,-along) : k==2 ? dmath::atan2(-along,-X) : dmath::atan2(-Y,along),2*half/m}); } }
            const double rr=std::min(most,std::sqrt(each/double(at.size())/kPi)); for (int k=0;k<storeys;++k) { const double up=floor+(v.storeys>1 ? (double(k)*v.storeys/storeys+.56)*step : wall*.58); for (const auto& [a,room]:at) { const double off=std::fabs(dmath::atan2(dmath::sin(a),dmath::cos(a))), aside=off<kPi/2 ? X*dmath::sin(off)/std::max(.01,dmath::cos(off)) : kNone; if (up-rr<floor+2*r && aside<r+rr) continue; hole(cut,a,up,std::min(rr,.45*room),Use::Light,q.wall); } } }
        if (smoke && cover>=0 && v.storeys==1) hole(cover,kPi,rise>0 ? rise*.85 : 0,std::min(.3,v.span*.06),Use::Smoke,q.cover); }
    if (v.raisedM>0) { Part p; p.kind=Kind::Span; p.x=X+v.raisedM*2.2; p.x1=X; p.z1=v.raisedM; p.wide=v.doorWide*.7+.25; p.thick=.12; add(p,q.frame); o.size=std::max(o.size,2*p.x); } return o;
}

// ---- In words -----------------------------------------------------------------------------------------------------------------------------------------

struct Words { std::string ru, en; void add(const std::string& r, const std::string& e) { ru+=r; en+=e; } };
namespace detail {
inline std::string number(double v, int digits, bool comma) { return nation::making::number(v,digits,comma); }
inline Words metres(double v) { const int d=v<10 ? 1 : 0; return {number(v,d,true)+" м",number(v,d,false)+" m"}; }
}
/// What stuffs are called after "of": "walls of rammed earth".
inline constexpr std::array<Said,kFabrics> kOf{{{"вязанок сухой корки","bundles of dry mat"},{"шкур","hides"},{"жердей","poles"},{"битой земли","rammed earth"},{"камня","stone"},{"льда","ice"},{"литого грунта","poured ground"},{"живой ткани","living tissue"},{"тканой нити","woven thread"},{"железа","iron"},{"угольной нити","carbon thread"},{"стекла","glass"},{"прозрачной плёнки","clear film"}}};
inline Words describe(const View& v) {
    Words o; const auto& q=v.parts; if (q.nothing()) { o.add("Дома нет, живут под открытым небом","No house, they live under the open sky"); return o; } const auto of=[](int f) { return kOf[std::size_t(f)]; }; const auto across=detail::metres(q.round ? v.wideM : v.span), high=detail::metres(v.highM), thick=detail::metres(std::max(v.wallM,.1));
    if (q.round) o.add("Круглый, "+across.ru+" в поперечнике",std::string("Round, ")+across.en+" across"); else o.add(std::string("Прямоугольный, ")+(v.rooms>1 ? "комнат на этаже "+std::to_string(v.rooms)+", каждая " : "")+across.ru,std::string("Square-cornered, ")+(v.rooms>1 ? std::to_string(v.rooms)+" rooms to a floor, each " : "")+across.en);
    if (v.storeys>1) o.add(", этажей "+std::to_string(v.storeys)+", высота "+high.ru,", "+std::to_string(v.storeys)+" storeys, "+high.en+" high"); if (v.raisedM>0) { const auto r=detail::metres(v.raisedM); o.add(", поднят на "+r.ru,", raised by "+r.en); } if (v.belowM>0) { const auto r=detail::metres(v.belowM); o.add(", пол ниже земли на "+r.ru,", floor "+r.en+" under the ground"); }
    if (q.wall>=0) o.add(std::string("; ")+(q.sides<4 ? "закрыто сторон: "+std::to_string(q.sides)+", " : "")+"стена из "+of(q.wall).ru+(v.wallM>=.1 ? ", "+thick.ru : ""),std::string("; ")+(q.sides<4 ? std::to_string(q.sides)+" sides closed, " : "")+"walls of "+of(q.wall).en+(v.wallM>=.1 ? ", "+thick.en : ""));
    static constexpr Said top[]{{"",""},{"плоская кровля","flat roof"},{"свод","vault"},{"полог","hung roof"}}; if (q.cover>=0) o.add(std::string("; ")+top[q.top].ru+" из "+of(q.cover).ru,std::string("; ")+top[q.top].en+" of "+of(q.cover).en); if (q.frame>=0) o.add(std::string("; опоры из ")+of(q.frame).ru,std::string("; posts of ")+of(q.frame).en);
    if (q.holes>0) o.add(q.pane>=0 ? std::string("; окна из ")+of(q.pane).ru : "; проёмы для света",q.pane>=0 ? std::string("; windows of ")+of(q.pane).en : "; holes for light"); return o;
}
/// Why a change was made or a rival was not taken: the word for Step::by.
inline Said because(int by) { static constexpr Said other[]{{"удобство","ease"},{"красота","charm"},{"меньше труда","less work"},{"меньше ходить","less walking"}}; return by>=0 ? kGainSaid[std::size_t(by)] : other[std::size_t(-by-1)]; }
} // namespace aiverse::genesis::shelter
