#pragma once
// A home that stays in orbit, and the small things that fly about it with nobody aboard, worked out as src/Shipwright.h works out a ship: every hull, way of
// giving weight, garden and length of stay is tried with every other, and what costs the people least in a year stays. The form comes from src/Shipform.h.
// No engine, no renderer, no chance. docs/spaceflight.md.
//
//   outpost::Duty d; d.yearly=...                                   // kg that come up in a year to be put together there
//   const auto s=outpost::design(yard, d);                          // s.can, s.folk, s.stay, s.is, s.parts, s.rivals
//   const auto e=outpost::craft(yard, outpost::Task::Relay, 1361);  // one without folk: e.wide, e.watts, e.mass
//   const auto f=outpost::grow(yard, e, matter, seed);              // its form, metres
//
// Units and prices are those of Shipwright.h; what is assumed stands beside the numbers.
#include "Shipform.h"

namespace aiverse::genesis::outpost {
using namespace shipwright;
/// yearly: kg brought up in a year; lot: kg of one start; flux: W/m2 of the star; dark: share of the time in the shade of the planet.
struct Duty { double yearly=2e5, lot=2.6e3, flux=1361, dark=.38; };
struct Station : Ship { int folk=0; double stay=0, yearly=0; std::array<Rival,3> weights, hulls; std::array<double,3> gardens{}; long tried=0; };      // stay: days until a head goes home; yearly: J of a year, work told; gardens: what 0, .8 and .95 of a round cost against the chosen

/// Hands: one joins twenty-five tonnes a year out there, as much as those who built the first stations did ten times over; six keep the place. Both assumed.
inline int hands(const Duty& d) { return 6+int(std::ceil(d.yearly/2.5e4)); }

inline Station weigh(const Yard& y, const Duty& d, const Choice& c, bool tell=false) {
    Station s; s.is=c; const auto no=[&](const char* why, int blame=-1) { s.why=why; s.blame=blame; return s; }; const auto& f=y.folk; const auto& t=y.stuffs; const int n=s.folk=hands(d); const double small=f.kg/65, stay=s.stay=c.days;
    if (c.hull==Hull::Steel && !t.steel) return no("no metal",2); if (c.hull==Hull::Living && !t.living) return no("they grow nothing that large",2);
    if (c.weight==Weight::None && stay>180) return no("too long without weight",3);
    const double air=std::max(.5*f.airPa,3e4), room=n*(90+.15*stay/10)*small, strong=c.hull==Hull::Steel ? 9e8/7850 : c.hull==Hull::Fibre ? t.fibre.strong*.5/t.fibre.dense : 1.2e8/1150, skin=c.hull==Hull::Steel ? 14 : c.hull==Hull::Fibre ? 7+t.film*40 : 10;      // who stays long asks for more room
    const double o=.314, radius=.4*f.weight/(o*o); double area, shape, wide; if (c.weight==Weight::Ring) { wide=2*std::sqrt(room/(2*kPi*kPi*radius)); area=2*kPi*radius*kPi*wide; shape=2.2; if (wide>1.3*radius) return no("the ring would close over its middle",3); if (wide<f.tall*1.6) return no("the ring would be too narrow to stand in",3); } else { wide=std::cbrt(room*6/kPi/1.6); area=kPi*wide*wide*1.45; shape=1.7; }
    // Low over the planet its field and its body keep off half of the rays; assumed for every planet.
    const double shell=shape*air*room*3/strong+skin*area, open=.3*stay/365.25, column=std::max({open>.45 ? 2900*std::log(open/.45) : 0.,shell/area}); s.dose=open*std::exp(-(column-shell/area)/2900); s.is.shield=column-shell/area; s.spin=c.weight==Weight::None ? 0 : radius;
    const double eats=5*std::pow(small,.75), garden=c.closed>.9 ? (t.living ? 1100 : 2200) : c.closed>.5 ? 420 : 90, fit=n*900*small, life=n*garden*small, food=n*eats*(1-c.closed), stores=food*60, lamps=n*(c.closed>.9 ? 4e3 : 1.6e3)*small+d.yearly*.05;      // W; what works on the ships takes some too
    const double shield=s.is.shield*area+n*200*std::pow(small,.67), homeMass=shell+fit+life+shield, turning=c.weight==Weight::Pair ? homeMass*.4*f.weight*2*radius*6/(t.fibre.strong/t.fibre.dense)+.02*homeMass+2e3 : c.weight==Weight::Ring ? .05*homeMass+2e3 : 0;
    const double perM2=d.flux*(t.living ? .16 : .25), sheet=lamps/(1-d.dark)*1.25/perM2, areal=t.film*4+(t.living ? .18 : .30), light=sheet*(areal+held(t)*std::sqrt(sheet)), night=lamps*2400/4e5, cool=lamps/(2*.9*kWarm*std::pow(285,4.)), stock=std::max(d.lot*4,d.yearly/12), rack=stock*.06+2e3;      // night: kg of what keeps force for the dark side; a month of parts lies ready
    s.dry=homeMass+turning+light+night+cool*4+rack; s.wet=s.dry+stores+stock; s.power=lamps;
    const double up=lift(y), swap=365.25/stay; Bill b; double year=0; const auto buy=[&](double kg, const Price& p) { b.joules+=kg*p.joules; b.work+=kg*p.work; b.lift+=kg*up; year+=kg*(p.joules+joules(f,p.work)+up)/p.years; };
    const Price of=c.hull==Hull::Steel ? kSteel : c.hull==Hull::Fibre ? kWoven : kAlive, green=t.living ? kAlive : kMachine; buy(shell+rack,of); buy(fit+life,green); buy(shield,kBulk); buy(turning,kWoven); buy(light,t.living ? kAlive : kSkin); buy(night+cool*4,kMachine);
    // Supplies, and new hands: each comes up in a craft that weighs three times as much as he, and has learned for a year.
    b.voyage=food*365.25*(up+2e6); b.crew=n*swap*(f.kg*4*up+joules(f,1)); year+=b.voyage+b.crew; b.trip=s.yearly=year; s.bill=b; s.can=true; if (!tell) return s;
    const auto add=[&](Part::Kind k, double mass, double along, double across, double plane, int count=1) { if (mass>0 || plane>0) s.parts.push_back({k,mass,along,across,plane,count}); };
    add(Part::Home,shell+fit+life+stores,c.weight==Weight::Ring ? 2*radius : wide*1.6,wide,area); add(Part::Shield,shield,0,0,area); if (c.weight==Weight::Pair) add(Part::Cable,turning,2*radius,.05,0);
    add(Part::Reactor,night+500,std::cbrt((night+500)/900)*1.6,std::cbrt((night+500)/900)*1.1,0); add(Part::Mirror,light,0,0,sheet,2); add(Part::Radiator,cool*4,0,0,cool,4); add(Part::Hold,stock+rack,std::cbrt(stock/300*3),std::cbrt(stock/300/3)*1.13,0); return s;
}
inline constexpr std::array<double,9> kStays{45,90,130,180,270,400,700,1100,1800};      // days
inline Station design(const Yard& y, const Duty& d) {
    Station won; double best=1e300; std::array<double,3> w, h, g; w.fill(1e300); h.fill(1e300); g.fill(1e300); std::array<const char*,3> whyW{"","",""}, whyH{"","",""}; Choice pick; long tried=0; static constexpr double closed[]{0,.8,.95};
    for (int hull=0;hull<3;++hull) for (int turn=0;turn<3;++turn) for (int k=0;k<3;++k) for (double days:kStays) { Choice c; c.hull=Hull(hull); c.weight=Weight(turn); c.closed=closed[k]; c.days=days; const auto s=weigh(y,d,c); ++tried; const auto a=std::size_t(turn), b=std::size_t(hull);
        if (!s.can) { if (s.blame==3) whyW[a]=s.why; if (s.blame==2) whyH[b]=s.why; won.why=s.why; continue; } w[a]=std::min(w[a],s.yearly); h[b]=std::min(h[b],s.yearly); g[std::size_t(k)]=std::min(g[std::size_t(k)],s.yearly); if (s.yearly<best) { best=s.yearly; pick=c; } }
    if (best<1e299) won=weigh(y,d,pick,true); won.tried=tried; for (std::size_t i=0;i<3;++i) { won.weights[i]={w[i]<1e299,w[i]<1e299 ? w[i]/best : 0,w[i]<1e299 ? "" : whyW[i],pick}; won.hulls[i]={h[i]<1e299,h[i]<1e299 ? h[i]/best : 0,h[i]<1e299 ? "" : whyH[i],pick}; won.gardens[i]=g[i]/best; } return won;
}

/// What flies with nobody aboard. Watch: looks down and sees what is half a metre large; Relay: passes words on.
enum class Task { Watch, Relay };
struct Craft { Task task=Task::Watch; double mass=0, wide=0, deep=0, watts=0, sheet=0, cool=0, glass=0, works=0, light=0, night=0; };      // kg; m, of its eye or ear; W; m2 of cells; m2 that send warmth away; kg of the eye, of what thinks and steers, of the cells, of what keeps force
/// low: m, how high the lowest orbit is. An eye is as wide as the waves of light ask; an ear is as wide as costs least together with the force behind it, for a word takes the product of both.
inline Craft craft(const Yard& y, Task task, double flux=1361, double low=5e5) {
    Craft c; c.task=task; const auto& t=y.stuffs; const double perM2=flux*(t.living ? .16 : .25), kgWatt=1.25/.62*(t.film*4+(t.living ? .18 : .30)+2)/perM2+2400/4e5;      // kg of cells, their stays and what lasts through the dark, for a watt
    if (task==Task::Watch) { c.wide=1.22*5.5e-7*low/.5; c.deep=c.wide*2.6; c.watts=600; c.glass=380*c.wide*c.wide+20; c.works=160; }
    else { constexpr double word=2500, skin=12*kPi/4; c.wide=std::clamp(std::pow(word*kgWatt/skin,.25),.6,6.); c.deep=c.wide*.3; c.watts=word/(c.wide*c.wide)+150; c.glass=skin*c.wide*c.wide+8; c.works=110; }      // W m2 for a word heard by small ears; kg/m2 of a dish: assumed
    c.sheet=c.watts/.62*1.25/perM2; c.light=c.sheet*(t.film*4+(t.living ? .18 : .30)+2); c.night=c.watts*2400/4e5+4; c.cool=c.watts/(2*.9*kWarm*std::pow(285,4.)); c.mass=c.glass+c.works+c.light+c.night+c.cool*4; return c;
}
/// Its form, by the search that shapes ships. That one knows folk, who need room to walk, so it shapes one ten times as large and brings the whole down after:
/// a thousandth of the load on a tenth of the length lets a pressed bar be 17.8 times thinner and a pulled one 31.6.
inline shipform::Form grow(const Yard& y, const Craft& c, const shipform::Matter& of, std::uint64_t seed=1, int tries=6000) {
    constexpr double k=10, k2=k*k, k3=k2*k; shipform::Need n; auto& s=n.ship; s.can=true; s.dry=s.wet=c.mass*k3; s.is.weight=Weight::None; n.of=of; n.prop=held(y.stuffs)*k2; n.tall=.8; n.air=0; n.eyeR=c.wide/2*k; n.eyeHalf=c.task==Task::Watch ? std::max(c.deep/2-c.wide/2,0.)*k : 0;
    const double box=std::cbrt(c.works/300*6/kPi/1.6)*k; s.parts={{Part::Home,c.works*k3,box*1.6,box,box*box*4.5,1},{Part::Engine,c.glass*k3,c.deep*k,c.wide*k,0,1},{Part::Reactor,c.night*k3,1,1,0,1},{Part::Mirror,c.light*k3,0,0,c.sheet*k2,2},{Part::Radiator,c.cool*4*k3,0,0,c.cool*k2,2}};
    auto f=shipform::grow(n,seed,tries); const auto less=[&](shipform::V& v) { v=v*(1/k); }; for (auto& b:f.bodies) { less(b.at); b.r/=k; b.half/=k; b.skin/=k; b.mass/=k3; if (b.kind==Part::Engine) b.kind=c.task==Task::Watch ? Part::Barrel : Part::Coil; } for (auto* l:{&f.sheets,&f.fins}) for (auto& q:*l) for (auto& p:q.rim) less(p); for (auto& b:f.bars) { less(b.a); less(b.b); b.r=std::max(b.r/(b.pressed ? 17.8 : 31.6),.0015); } f.boom/=k; f.start/=k; return f;
}
} // namespace aiverse::genesis::outpost
