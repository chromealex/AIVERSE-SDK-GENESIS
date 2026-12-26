#pragma once
// A ship between planets that nobody draws: every drive, source of power, hull, way of giving weight, shield, garden, landing craft and pace of the way is
// tried with every other, the mass of each is counted from what the planet of its builders gives, and the one that costs its people least stays, with what
// each of the others would have cost or why it cannot be. What engines there are is not said here: Yard::engines holds those a people has come to (src/Fit.h
// takes them from src/Thrust.h). No engine, no renderer, no chance: the same numbers give the same ship. docs/spaceflight.md.
//
//   shipwright::Yard y;  y.home, y.up, y.folk, y.stuffs           // who builds, out of what, and how things get to orbit there
//   const auto s=shipwright::design(y, errand);                   // s.can, s.parts (masses, sizes, places), s.bill, s.rivals
//
// Units: kg, m, s, W, J. Work is in person-years; one is as many joules as a head of that people spends in a year, so all costs add up.
// Assumptions stand beside the numbers. The way is straight and the pull of the star is left out: a third of the time it speeds up, a third it coasts.
#include "Ascent.h"
#include <array>
#include <limits>
#include <string>
#include <vector>

namespace aiverse::genesis::shipwright {
using rocketry::World;
inline constexpr double kPi=rocketry::kPi, kYear=3.15576e7, kDay=86400, kAU=1.495978707e11, kLight=299792458, kWarm=ascent::kWarm, kMu0=1.25663706e-6;

enum class Drive { Steam, Hydrogen, Ions, Grains, Sail, Wind, Fire, Flash };      // how an engine looks and what it needs about it: water or hydrogen boiled; charged gas; stone or iron thrown by coils; a skin in the light; a coil in the wind of the star; two stuffs that burn; flashes of nuclei, or their shards, in a magnetic throat
enum class Source { None, Light, Own };                                 // none: a sail or a coil; light gathered by mirrors or leaves; what the engine carries: nuclei or a fuel that burns
enum class Hull { Steel, Fibre, Living };
enum class Weight { None, Pair, Ring };                                 // floating; home and load turn about each other on a cable; a ring that turns
enum class Home { None, Thread, Beam };                                 // who helps it away from home and catches it again
enum class Down { Burn, Beam, Thread };                                 // landing craft: on fire; on steam that light from the ship heats; along a thread let down
inline constexpr std::array<const char*,8> kDrives{"steam","hydrogen","ions","grains","sail","wind","fire","flash"};
inline constexpr std::array<const char*,3> kSources{"none","light","own"}, kHulls{"steel","fibre","living"}, kWeights{"none","pair","ring"}, kHomes{"none","thread","beam"}, kDowns{"burn","beam","thread"};

struct Folk { double kg=65, tall=1.7, weight=9.81, airPa=1e5, watts=3000; };      // weight: m/s2 at home; watts: all that their people spends, over its heads
struct Stuffs {
    ascent::Fibre fibre{3.2e9,1560,1.5}; bool steel=true, living=false, fuel=false;      // steel: iron by the thousand tonnes; fuel: something to burn with something
    double film=.012, hot=2800, radiatorK=600;                      // kg/m2 of the thinnest skin; the hottest a boiler stands; the hottest a radiator works
    double beamW=3e10;                                              // W that home can send up from one place
};
/// An engine they have. from: what it throws has to be brought, lies in ice, or in any rock; id: that of src/Thrust.h; nuclear: it needs a wall between it and the folk; exhaust: m/s; watts: jet that a kilogram of it gives, its own works told if `own`; pull: N a kilogram gives at most;
/// eff: share of the force that ends in the jet; tank: kg for a kg; work: person-years a kilogram of what it throws costs; sheet: kg/m2 of a skin in the light.
struct Engine { enum From { Brought, Ice, Rock } from=Ice; int id=0; Drive drive=Drive::Steam; bool own=false, nuclear=false; double exhaust=3200, watts=5e4, pull=30, eff=.7, tank=.03, work=0, sheet=0; };
/// What the Earth of today has flown or has on paper, for whoever knows no history of the people that builds.
inline std::vector<Engine> today(double hot=2800, double film=.0075, bool fusion=false) {
    std::vector<Engine> o{{Engine::Ice,0,Drive::Steam,false,false,.93*std::sqrt(2*1.24/.24*rocketry::kGas/.0168*hot*.87),3.5e4,30,.7,.03,0,0},{Engine::Ice,0,Drive::Hydrogen,false,false,8300*std::sqrt(hot/2700),3.5e4,30,.7,.16,1.6e-4,0},{Engine::Brought,0,Drive::Sail,false,false,0,0,0,.85,0,0,film+.0015},{Engine::Brought,0,Drive::Wind,false,false,0,0,0,1,0,0,0}};
    for (int own=0;own<(fusion ? 2 : 1);++own) { for (double v:{15e3,30e3,60e3,120e3}) o.push_back({Engine::Brought,0,Drive::Ions,own>0,own>0,v,own ? 280. : 430.,1e3,.65,.03,3e-4,0}); for (double v:{4e3,7e3,12e3}) o.push_back({Engine::Rock,0,Drive::Grains,own>0,own>0,v,own ? 370. : 850.,1e3,.85,.03,0,0}); } return o;
}
/// What holds a great sheet out and feeds it, kg/m2 for every metre of the side of a square as large: found by src/Shipform.h, where a frame grew for sheets of a square kilometre and more. Sap has a long way in what lives.
inline double held(const Stuffs& t) { return t.living ? 4.6e-4 : 1.1e-4; }
struct Yard { World home; ascent::Ascent up; Folk folk; Stuffs stuffs; std::vector<Engine> engines=today(); };
struct Errand { int folk=60; double cargo=2e5, way=.58*kAU, flux=1000, stay=60*kDay; World there{3.5,2.612e6,192,212,.0434,9e4}; bool ice=true; };      // folk go there and back, the cargo stays; way: m; ice: water to be had there

/// What a stuff costs: J and person-years for a kilogram in the ship, years it serves. Assumed, against the best aircraft and satellites of today made by the hundred.
struct Price { double joules, work, years; };
inline constexpr Price kSteel{6e7,4e-4,40}, kWoven{1.5e8,6e-4,30}, kAlive{3e7,1.5e-4,60}, kSkin{3e8,1e-3,12}, kMachine{3e8,3e-3,25}, kBulk{1e6,1e-6,40};

/// Of what the form is made. at: metres from its middle along the ship, across: from its axis; long, wide: metres, wide is a diameter.
struct Part { enum Kind { Home, Shield, Cable, Tank, Engine, Mirror, Sail, Coil, Reactor, Radiator, Barrel, Hold, Lander, Truss, Brake } kind=Home; double mass=0, along=0, wide=0, area=0; int count=1; };
inline constexpr std::array<const char*,15> kParts{"home","shield","cable","tank","engine","mirror","sail","coil","reactor","radiator","barrel","hold","lander","truss","brake"};

struct Bill { double joules=0, work=0, lift=0, voyage=0, crew=0, trip=0; };      // to build it once: J and person-years; to bring it to orbit, J; then for one voyage: J of what is used up, J of the time of those aboard, J of all together with its share of the ship
struct Choice { Drive drive=Drive::Steam; Source source=Source::Light; Hull hull=Hull::Steel; Weight weight=Weight::None; Home home=Home::None; Down down=Down::Burn; bool brake=false; double ve=0, days=0, closed=0, shield=0, lot=0; int engine=0; };      // days: one way; closed: share of air, water and food that goes round; shield: kg/m2, worked out; lot: kg a landing craft takes down; engine: place in Yard::engines
struct Ship {
    bool can=false; const char* why=""; int blame=-1; Choice is; Bill bill; std::vector<Part> parts;
    double dry=0, wet=0, propellant=0, speed=0, power=0, dose=0, spin=0, rate=0;      // rate: rad/s if not three rounds a minute; blame: which choice made it impossible, in the order of Choice, -1: all of it together; kg empty; kg as it leaves; m/s; W of the drive; Sv there and back; m: from the middle of the turn to the floor
    double part(Part::Kind k) const { double m=0; for (const auto& p:parts) if (p.kind==k) m+=p.mass; return m; }
    const Part* find(Part::Kind k) const { for (const auto& p:parts) if (p.kind==k) return &p; return nullptr; }
};
struct Rival { bool can=false; double times=0; const char* why=""; Choice is; };      // times: what a voyage costs against the chosen one
struct Design : Ship { std::array<Rival,8> drives; std::array<Rival,3> sources, hulls, weights, homes, downs; long tried=0; };

/// J that a kilogram takes to orbit: what a craft of the way uses for it, its own weight told.
inline double lift(const Yard& y) {
    const auto& a=y.up; const double mu=ascent::weight(y.home), climb=mu*(1/y.home.radius-1/(y.home.radius+std::max(a.orbit,2e5)));
    switch (a.way) { case ascent::Way::Thread: return climb/.6*2; case ascent::Way::River: return (climb+.5*a.orbital*a.orbital)/.5*2; case ascent::Way::Beam: return a.power*(a.parts.size()>1 ? std::max(a.parts[1]-a.parts[0],1.) : 300)/std::max(a.load,1.)*2; default: return (climb+.5*mu/y.home.radius)*14; }
}
/// How fast a thread throws what is let go from its end, far from the planet, m/s, and how heavy that may be, kg.
inline std::pair<double,double> thrown(const Yard& y) {
    if (y.up.way!=ascent::Way::Thread || !y.up.can) return {0,0}; const double o=ascent::turn(y.home), r=y.home.radius+y.up.top, mu=ascent::weight(y.home), v2=o*o*r*r-2*mu/r; if (v2<=0) return {0,0};
    const double foot=y.up.load*y.home.gravity, u=mu*(1/y.home.radius-1/r)-.5*o*o*(r*r-y.home.radius*y.home.radius); return {std::sqrt(v2),.5*foot*std::exp(std::min(u/y.stuffs.fibre.worth(),200.))/std::max(o*o*r-mu/(r*r),1e-3)};
}
inline double joules(const Folk& f, double personYears) { return personYears*f.watts*kYear; }

namespace detail {
/// The craft that go down, for everything that has to: cargo down, folk down and up again. Its propellant for the way up is made of the ice there.
struct Landing { bool can=false; const char* why=""; double mass=0, light=0, lot=0, used=0; int count=0; double tall=0; };      // light: W of a mirror on the ship; used: kg of propellant from home; tall: m
inline Landing landing(const Yard& y, const Errand& e, Down how, double lot) {
    Landing l; l.lot=lot; const World& w=e.there; const double vo=std::sqrt(w.gravity*w.radius), down=w.pressure>100 ? 900 : vo*1.12, up=vo*1.42+200, folk=e.folk*(y.folk.kg*4);      // from a high orbit, where the ship waits
    if (how==Down::Thread) { const auto t=ascent::thread(w,y.stuffs.fibre,lot); l.can=t.can && t.mass<4e6; l.why=l.can ? "" : t.can ? "the thread is heavier than the ship" : t.why; l.mass=t.mass+lot; l.count=1; l.tall=std::cbrt(lot/150); return l; }
    if (how==Down::Burn && !y.stuffs.fuel) { l.why="they have nothing to burn"; return l; }
    const double ve=how==Down::Burn ? 4200 : .93*std::sqrt(2*1.24/.24*rocketry::kGas/.0168*y.stuffs.hot*.87), own=.30*lot, ratioUp=std::exp(up/ve), ratioDown=std::exp(down/ve); if (ratioUp>8) { l.why="it could not come up again"; return l; }
    const double back=std::min(folk,lot*.4), tank=(own+back)*(ratioUp-1), dry=own+.06*tank, fall=(dry+lot)*(ratioDown-1); const int trips=int(std::ceil(e.cargo/lot)+std::ceil(folk/std::max(back,1.))); l.count=std::max(1,int(std::ceil(trips*2*kDay/e.stay)));
    l.mass=dry*l.count; l.used=fall*trips*(e.ice ? .15 : 1)+(e.ice ? 0 : tank*trips); l.tall=std::cbrt((lot+dry+tank)/120*6/kPi*1.6)*1.3; l.can=true; if (how==Down::Beam) l.light=(dry+lot+fall)*w.gravity*1.6*ve/2/.7; return l;
}
} // namespace detail

/// One ship put together as `c` says and weighed. Its parts are told only if asked.
inline Ship weigh(const Yard& y, const Errand& e, const Choice& c, const detail::Landing& l, bool tell=false) {
    Ship s; s.is=c; const auto no=[&](const char* why, int blame=-1) { s.why=why; s.blame=blame; return s; }; const auto& f=y.folk; const auto& t=y.stuffs; const auto& q=y.engines[std::size_t(c.engine)]; const double T=c.days*kDay, small=f.kg/65, all=2*T+e.stay; const int n=e.folk;
    if (c.hull==Hull::Steel && !t.steel) return no("no metal",2); if (c.hull==Hull::Living && !t.living) return no("they grow nothing that large",2); if (!l.can) return no(l.why,5);
    // Where they live. Half the air of home; the hull holds it with a safety of three and has at least the skin that dust in space asks for.
    const double air=std::max(.5*f.airPa,3e4), room=n*55*small, strong=c.hull==Hull::Steel ? 9e8/7850 : c.hull==Hull::Fibre ? t.fibre.strong*.5/t.fibre.dense : 1.2e8/1150, skin=c.hull==Hull::Steel ? 14 : c.hull==Hull::Fibre ? 7+t.film*40 : 10;
    // A turn of three rounds a minute is as much as heads bear; under it, 0.4 of the weight of home.
    const double o=.314, want=.4*f.weight, radius=want/(o*o); double area, shape; if (c.weight==Weight::None && T>150*kDay) return no("too long without weight",3); double wide;
    if (c.weight==Weight::Ring) { wide=2*std::sqrt(room/(2*kPi*kPi*radius)); area=2*kPi*radius*kPi*wide; shape=2.2; if (wide>1.3*radius) return no("the ring would close over its middle",3); } else { wide=std::cbrt(room*6/kPi/1.6); area=kPi*wide*wide*1.45; shape=1.7; }
    // Rays of the galaxy, 0.6 Sv a year in the open, halved by some two tonnes a square metre: as much water or stone round them as keeps the way there and
    // back under 0.45 Sv. Bursts of the star are sat out in a closet of water.
    const double shell=shape*air*room*3/strong+skin*area, fit=n*900*small, open=.6*all/kYear, column=std::max(2900*std::log(open/.45),shell/area); if (column>12000) return no("too many rays"); s.is.shield=column-shell/area; s.spin=c.weight==Weight::None ? 0 : radius;
    s.dose=open*std::exp(-column/2900); const double closet=n*450*std::pow(small,.67), shield=s.is.shield*area+closet;
    const double eats=5*std::pow(small,.75), garden=c.closed>.9 ? (t.living ? 1100 : 2200) : c.closed>.5 ? 420 : 90, stores=n*eats*(1-c.closed)*all/kDay*1.1, life=n*garden*small, lamps=n*(c.closed>.9 ? 4e3 : 1.6e3)*small;      // W
    const double homeMass=shell+fit+life+shield, turning=c.weight==Weight::Pair ? homeMass*want*2*radius*6/(t.fibre.strong/t.fibre.dense)+.02*homeMass+2e3 : c.weight==Weight::Ring ? .05*homeMass+2e3 : 0;
    // The pace. 500 m/s more at each end, out of a high orbit and into one.
    const double v=1.5*e.way/T, end=500; s.speed=v; double burn[4]{v+end,v+end,v+end,v+end}; const bool spread=c.source==Source::Light || c.drive==Drive::Sail || c.drive==Drive::Wind;
    if (c.brake) { if (e.there.pressure<100) return no("no air to brake in"); if (spread) return no("what is spread wide would burn in the air"); if (v>1.1e4) return no("too fast for a shield"); burn[1]=200; }
    double beamed=0; if (c.home==Home::Thread) { const auto [vt,most]=thrown(y); (void)most; if (vt<=0) return no("no thread stands at home",4); burn[0]=std::max(burn[0]-end-vt,0.); burn[3]=std::max(burn[3]-end-vt,0.); } else if (c.home==Home::Beam) { if (y.up.way!=ascent::Way::Beam) return no("no beam stands at home",4); beamed=burn[0]; burn[0]=burn[3]=0; }
    const double steam=.93*std::sqrt(2*1.24/.24*rocketry::kGas/.0168*t.hot*.87), ve=q.exhaust, eff=q.eff, tank=q.tank;
    const bool pushed=c.drive!=Drive::Sail && c.drive!=Drive::Wind, refill=q.from==Engine::Rock || (q.from==Engine::Ice && e.ice); const double soft=T/3;
    double dry=homeMass+turning+e.cargo*.06+l.mass+5e3, source=0, engine=0, spreadArea=0, coilR=0, coilM=0, cool=0, tanks=0, brake=0, start=0, load1=0, load2=0, beamWater=0, P=0, M=0, mirrors=0; const double fixed=dry; bool settled=false;
    // Light that heats needs only a bright skin; light that has to become current needs leaves or cells.
    const bool heat=c.drive==Drive::Steam || c.drive==Drive::Hydrogen; const double prop=held(t), areal=heat ? t.film*2+.02 : t.film*4+(t.living ? .18 : .30), perM2=e.flux*(heat ? .8 : t.living ? .16 : .25);
    if (l.light>0) mirrors=l.light/(e.flux*.7);
    for (int i=0;i<60;++i) {
        // Backwards from the return: dry, then what the last burns took.
        const double home2=dry+stores*.1, x=pushed ? std::exp(burn[3]/ve) : 1, w=pushed ? std::exp(burn[2]/ve) : 1, leave=home2*x*w; load2=pushed ? leave-home2 : 0;
        const double there=dry+stores*.55+e.cargo+l.used+(refill ? 0 : load2), b=pushed ? std::exp(burn[1]/ve) : 1, a=pushed ? std::exp(burn[0]/ve) : 1; start=there*b*a; load1=start-there; const double heavy=std::max(start,leave);
        if (c.home==Home::Beam) { beamWater=(start*(std::exp(beamed/steam)-1)+home2*(std::exp(beamed/steam)-1)); }
        const double pull=std::max({burn[0]*start,burn[1]*there*b,burn[2]*leave,burn[3]*home2*x})/soft;      // N, the hardest of the burns
        double next=fixed+mirrors*(t.film*2+.02)+.02*start*.2; tanks=pushed ? tank*std::max(load1,load2) : 0; tanks+=.03*(c.home==Home::Beam ? start*(std::exp(beamed/steam)-1) : 0); next+=tanks;
        if (pushed) { P=pull*ve/2/eff; engine=std::max(P*eff/q.watts,pull/q.pull)+500+(c.drive==Drive::Grains ? ve*ve/2/1.5e6*350 : 0)+(q.nuclear ? 3e3*std::sqrt(P/1e7) : 0); const double need=q.own ? lamps : P+lamps;      // the wall before nuclei throws a shade, so it grows slower than their force; assumed
            if (c.source==Source::Light) { spreadArea=need/perM2; source=spreadArea*(areal+prop*std::sqrt(spreadArea)); } else source=(q.nuclear ? 5e4 : 0)+need/1e3;      // the least heap of nuclei that burns, assumed, and what lights the garden
            // Two sides of a radiator; what is hot sends off much more.
            const double waste=heat || q.own ? 0 : P*(1-eff), k=t.radiatorK; cool=waste/(2*.9*kWarm*k*k*k*k)+lamps/(2*.9*kWarm*std::pow(285,4.)); next+=source+engine+cool*4;
        } else {
            P=0; cool=lamps/(2*.9*kWarm*std::pow(285,4.)); next+=cool*4+lamps/(e.flux*.2)*.5;
            if (c.drive==Drive::Sail) { const double press=2*.85*.5*e.flux/kLight; spreadArea=pull/press; source=spreadArea*(q.sheet+prop*std::sqrt(spreadArea)); next+=source; }      // slanted half the time, to steer
            else { const double wind=1.3e-9*e.flux/1361, reach=std::sqrt(pull/.5/(kPi*wind)), moment=4*kPi*reach*reach*reach/(2*kMu0)*std::sqrt(2*kMu0*wind); coilR=std::min(reach/3,3e4); coilM=2*moment*8000/(coilR*5e9); source=coilM; next+=source*1.3; }      // cold wire that carries 5e9 A/m2, stays and all
        }
        brake=c.brake ? .15*there : 0; next+=brake; if (!(next<1e10)) return no(c.drive==Drive::Sail ? "the skin is too heavy for the light that falls on it" : c.drive==Drive::Wind ? "the wind of a star is too weak for its coil" : heat ? "it would be nearly all water" : "its power weighs more than it can move",0); settled=std::fabs(next-dry)<1e-4*dry; dry=next; M=heavy; if (settled) break;
    }
    if (!settled) return no("its power weighs more than it can move",0); if (c.home==Home::Thread && start>thrown(y).second) return no("too heavy for the end of the thread",4); (void)M;
    s.can=true; s.dry=dry; s.wet=start+(c.home==Home::Beam ? beamWater : 0); s.propellant=load1+load2+beamWater; s.power=P;
    // The bill.
    const double up=lift(y), years=(all+45*kDay)/kYear; Bill b; double perTrip=0; const auto buy=[&](double kg, const Price& p) { b.joules+=kg*p.joules; b.work+=kg*p.work; b.lift+=kg*up; perTrip+=kg*(p.joules+joules(f,p.work)+up)*std::max(years/p.years,1/60.); };
    const Price of=c.hull==Hull::Steel ? kSteel : c.hull==Hull::Fibre ? kWoven : kAlive, green=t.living ? kAlive : kMachine; const double thin=c.drive==Drive::Sail || c.source==Source::Light ? source : 0, wire=c.drive==Drive::Wind ? source*1.3 : 0;
    buy(shell+tanks+e.cargo*.06+brake+.02*start*.2,of); buy(fit+life,green); buy(shield,kBulk); buy(turning,kWoven); buy(l.mass+engine+5e3+cool*4,kMachine); buy(thin+mirrors*(t.film*2+.02),!heat && c.source==Source::Light && t.living ? kAlive : kSkin); buy(wire+(c.source==Source::Own ? source : 0),kMachine);
    b.voyage=(load1+(c.home==Home::Beam ? beamWater : 0)+stores+l.used)*(up+2e6)+(refill ? load2 : 0)*5e6+joules(f,q.work)*(load1+(refill ? 0 : load2))+(c.home==Home::Beam ? beamWater*steam*steam/2/.35 : 0); b.crew=n*f.watts*all; b.trip=perTrip+b.voyage+b.crew; s.bill=b; if (!tell) return s;
    // What it is made of, for whoever draws it.
    const auto add=[&](Part::Kind k, double mass, double along, double across, double plane, int count=1) { if (mass>0 || plane>0) s.parts.push_back({k,mass,along,across,plane,count}); };
    const double dense=c.drive==Drive::Hydrogen ? 70 : c.drive==Drive::Grains ? 1800 : 950, tankful=std::max({load1,load2,c.home==Home::Beam ? start*(std::exp(beamed/steam)-1) : 0.}); const int tanksN=tankful/dense>400 ? 6 : tankful/dense>60 ? 4 : 2; const double tankWide=std::cbrt(tankful/dense/tanksN*6/kPi/1.8);
    add(Part::Home,shell+fit+life+stores,c.weight==Weight::Ring ? 2*radius : wide*1.6,wide,area); add(Part::Shield,shield,0,0,area); if (c.weight==Weight::Pair) add(Part::Cable,turning,2*radius,.05,0); if (tankful>0) add(Part::Tank,tanks,tankWide*1.8,tankWide,0,tanksN);
    if (pushed || c.home==Home::Beam) add(Part::Engine,engine+500,2+std::cbrt(P)*.004,1+std::sqrt(std::max(P,1e6))*2.2e-4,0,heat ? 1 : 3); if (c.source==Source::Light && pushed) add(Part::Mirror,source,0,0,spreadArea,2); if (mirrors>0) add(Part::Mirror,mirrors*(t.film*2+.02),0,0,mirrors,1);
    if (c.drive==Drive::Sail) add(Part::Sail,source,0,2*std::sqrt(spreadArea/kPi),spreadArea); if (c.drive==Drive::Wind) add(Part::Coil,source,0,2*coilR,0); if (c.source==Source::Own && pushed) add(Part::Reactor,source,std::cbrt(source/900)*1.6,std::cbrt(source/900)*1.1,0);
    if (c.drive==Drive::Grains) add(Part::Barrel,engine,ve*ve/2/1.5e6,1.6,0); add(Part::Radiator,cool*4,0,0,cool,4); add(Part::Hold,e.cargo,std::cbrt(e.cargo/300*3),std::cbrt(e.cargo/300/3)*1.13,0); if (l.can && c.down!=Down::Thread) add(Part::Lander,l.mass,l.tall,l.tall*.62,0,l.count); else if (l.can) add(Part::Lander,l.mass,l.tall*1.4,l.tall,0,1); if (brake>0) add(Part::Brake,brake,0,std::sqrt(start/250/kPi)*2,0); return s;
}

inline constexpr std::array<double,21> kPaces{5,8,13,20,30,40,50,60,75,90,110,130,150,180,220,270,330,400,500,650,850};      // days one way

inline Design design(const Yard& y, const Errand& e) {
    Design d; double best=std::numeric_limits<double>::infinity(); std::array<double,8> drives; drives.fill(best); std::array<std::array<double,3>,5> rest; for (auto& r:rest) r.fill(best); const auto pick=[](Rival& r, double& least, const Ship& s, const Choice& c, int which) { if (s.can && s.bill.trip<least) { least=s.bill.trip; r.can=true; r.why=""; r.is=c; } else if (!s.can && !r.can && (!*r.why || s.blame==which)) r.why=s.why; };
    detail::Landing land[3][4]; const double lots[4]{5e3,1.5e4,4e4,1e5}; for (int i=0;i<3;++i) for (int j=0;j<4;++j) land[i][j]=detail::landing(y,e,Down(i),lots[j]);
    // Of the sizes of a landing craft the one that weighs least on the way, with its propellant and the mirror behind it.
    int lot[3]; for (int i=0;i<3;++i) { double least=1e300; lot[i]=0; for (int j=0;j<4;++j) if (const auto& l=land[i][j]; l.can) { const double m=l.mass*2+l.used+l.light/(e.flux*.7)*(y.stuffs.film*2+.02)*2; if (m<least) { least=m; lot[i]=j; } } }
    Choice won; int wonLand=0; for (std::size_t i=0;i<y.engines.size();++i) { const auto& p=y.engines[i]; const int src=p.own ? 2 : p.drive==Drive::Sail || p.drive==Drive::Wind ? 0 : 1;
        for (double days:kPaces) for (int hull=0;hull<3;++hull) for (int w=0;w<3;++w) for (int home=0;home<3;++home) for (int down=0;down<3;++down) for (int brake=0;brake<2;++brake) for (double closed:{0.,.8,.95}) {
            Choice c{p.drive,Source(src),Hull(hull),Weight(w),Home(home),Down(down),brake!=0,p.exhaust,days,closed,0,lots[lot[down]],int(i)}; const Ship s=weigh(y,e,c,land[down][lot[down]]); ++d.tried;
            pick(d.drives[std::size_t(p.drive)],drives[std::size_t(p.drive)],s,c,0); pick(d.sources[std::size_t(src)],rest[0][std::size_t(src)],s,c,1); pick(d.hulls[std::size_t(hull)],rest[1][std::size_t(hull)],s,c,2); pick(d.weights[std::size_t(w)],rest[2][std::size_t(w)],s,c,3); pick(d.homes[std::size_t(home)],rest[3][std::size_t(home)],s,c,4); pick(d.downs[std::size_t(down)],rest[4][std::size_t(down)],s,c,5);
            if (s.can && s.bill.trip<best) { best=s.bill.trip; won=c; wonLand=down; }
        } }
    if (!(best<1e300)) { d.why="no ship of theirs can do it"; return d; } static_cast<Ship&>(d)=weigh(y,e,won,land[wonLand][lot[wonLand]],true);
    for (std::size_t i=0;i<8;++i) d.drives[i].times=drives[i]/best; const std::array<std::array<Rival,3>*,5> sets{&d.sources,&d.hulls,&d.weights,&d.homes,&d.downs}; for (std::size_t j=0;j<5;++j) for (std::size_t i=0;i<3;++i) (*sets[j])[i].times=rest[j][i]/best; return d;
}
/// A ship as a row of numbers and back, to be kept with the planet of its builders.
inline std::vector<double> pack(const Ship& s) {
    const auto& c=s.is; std::vector<double> v{double(c.drive),double(c.source),double(c.hull),double(c.weight),double(c.home),double(c.down),double(c.brake),c.ve,c.days,c.closed,c.shield,c.lot,s.dry,s.wet,s.propellant,s.speed,s.power,s.spin};
    for (const auto& p:s.parts) v.insert(v.end(),{double(p.kind),p.mass,p.along,p.wide,p.area,double(p.count)}); return v;
}
inline Ship unpack(const std::vector<double>& v) {
    Ship s; constexpr std::size_t head=18; if (v.size()<=head || (v.size()-head)%6) return s; s.can=true; s.is={Drive(int(v[0])),Source(int(v[1])),Hull(int(v[2])),Weight(int(v[3])),Home(int(v[4])),Down(int(v[5])),v[6]!=0,v[7],v[8],v[9],v[10],v[11]};
    s.dry=v[12]; s.wet=v[13]; s.propellant=v[14]; s.speed=v[15]; s.power=v[16]; s.spin=v[17]; for (std::size_t i=head;i<v.size();i+=6) s.parts.push_back({Part::Kind(int(v[i])),v[i+1],v[i+2],v[i+3],v[i+4],int(v[i+5])}); return s;
}
/// For whoever decides whether a people wants such a ship at all: what it does in a year against what it takes. Tonne-kilometres of cargo, J with work counted in.
struct Service { double tonneKmYear=0, joulesYear=0, voyagesYear=0, buildJoules=0, buildWork=0, mass=0; };
inline Service service(const Yard& y, const Errand& e, const Ship& s) { Service o; if (!s.can) return o; o.voyagesYear=kYear/(2*s.is.days*kDay+e.stay+45*kDay); o.tonneKmYear=e.cargo/1000*e.way/1000*o.voyagesYear; o.joulesYear=s.bill.trip*o.voyagesYear; o.buildJoules=s.bill.joules+s.bill.lift; o.buildWork=s.bill.work; o.mass=s.dry; (void)y; return o; }
} // namespace aiverse::genesis::shipwright
