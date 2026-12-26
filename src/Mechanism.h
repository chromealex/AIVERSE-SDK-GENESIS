#pragma once
// GENESIS, what a people can put into a machine this year, and how far each such part goes. A machine may use only what its people have come to: a cylinder that holds
// oil wants a bore, a seal, a tube that does not burst and knowledge of what pressure does; until one of the four is missing, it is not there.
//
// Nothing here has a year. Every part is asked for by physics: how truly shapes repeat (Reach.h), what the stuffs of the planet bear (Goods.h), what phenomena
// they have met (Phenomena.h), and, when it is given, which joints they have come to use because they needed them (Devise.h).
//
//   const auto c=mechanism::can(years.at(1900),body);                 // goods::Then, goods::Frame; no story is needed
//   const auto c=mechanism::can(years.at(1900),body,&found);          // found: devise::Can of that year: then only joints they do use count
//   if (c.has(mechanism::Part::Fluid)) push=c.of(mechanism::Part::Fluid).pa*area;
//   const auto finds=mechanism::unfold(years,body,&life);             // when each came
//
// All in SI. 0: they cannot. Estimates: docs/mechanism.md. No engine, no files, no chance.
#include "Devise.h"

namespace aiverse::genesis::mechanism {
using goods::Make; using goods::Then; using goods::Frame; using nation::Said; using weigh::No; namespace ph=phenomena;

// GIVEN(parts): which thirteen parts are looked at; whether and when a people has them follows, but a part that nobody thought of here is not found. To come out of the joints of Devise.h.
enum class Part : std::uint8_t { Arm, Block, Gear, Bearing, Screw, Seal, Fluid, Gas, Steam, Burn, Motor, Muscle, Rule }; inline constexpr int kParts=13;
inline constexpr std::array<Said,kParts> kPartSaid{{{"рычаг","an arm"},{"нить через колесо","a line over a wheel"},{"зубцы","teeth"},{"подшипник","a bearing"},{"винт","a screw"},{"плотный поршень","a tight piston"},{"жидкость под давлением","a liquid under pressure"},{"сжатый газ","squeezed gas"},{"пар","steam"},{"сгорание внутри","burning inside"},{"ток и магнит","current and magnet"},{"выращенная мышца","grown muscle"},{"машина держит себя сама","a machine that minds itself"}}};
/// How far a part goes. pa: pressure or pull it stands; keep: share of work that comes through; wattKg: W a kilogram of it gives or passes on; turns: a second; hotK: how hot it works.
struct Limit { No no=No::Learn; double pa=0, keep=0, wattKg=0, turns=0, hotK=0; Make of=Make::Timber; };
struct Can {
    double year=0, craft=0, fineM=1e-2, gapM=1e-2;      // fineM: how truly they repeat a shape; gapM: between a piston of 10 cm and its bore
    double sealPa=0, hosePa=0, tubePa=0, gasPa=0;       // what a seal, a bending hose, a stiff tube hold; what they can squeeze a gas to
    double pushN=0, holdM=0, stepS=0; int rule=0;       // pushN: by a screw 5 cm thick; holdM: how truly a machine keeps its place by itself; stepS: how soon it answers; rule: 0 none, 1 one number kept, 2 goes where it is told, 3 reckons what to do
    std::array<Limit,kParts> parts{};
    const Limit& of(Part p) const { return parts[std::size_t(p)]; } bool has(Part p) const { return of(p).no==No::None; }
};

namespace detail {
using goods::detail::pow; inline constexpr double kPi=3.14159265358979, kSafe=5;      // kSafe: working stress is a fifth of what breaks, as everywhere here
// GIVEN(engines): how quick machines go at a level of craft and how much lighter an engine gets with every level, by those of the Earth; to come out of balance, heat and wear.
inline double lighter(double craft) { return pow(1.45,std::max(craft-5,0.)); }
/// What is pushed to and fro shakes: a wheel that is out of true by e throws itself aside, and ten times its own weight is what a frame bears.
inline double turns(double fine, double craft) { return std::min(std::sqrt(10*9.807/fine)/(2*kPi),2*pow(1.5,craft-4)); }
/// Pressure at which a twentieth of what a piston moves leaks past it: flow through a narrow round gap goes with its cube. thick: Pa s.
inline double leaks(double gap, double thick) { const double d=.1, l=.1, v=.3; return .05*v*d/4*12*thick*l/(gap*gap*gap); }
} // namespace detail

/// What they can in that year. found: what joints they have come to, from devise::unfold; without it whatever they could make counts.
inline Can can(const Then& t, const Frame& f, const devise::Can* found=nullptr) {
    using namespace detail; using devise::Pair; using devise::Tie; Can o; o.year=t.year; o.craft=t.craft(); const double c=o.craft; const auto& g=t.state.ground; const auto knows=[&](ph::Turn x) { return t.knows(x); }; const auto has=[&](Make m) { return t.of(m).price>0; };
    const auto uses=[&](Pair p, Tie i) { return !found || found->has(p,i); };
    // How truly: by what they are used to, and not truer than their own devices make it.
    o.fineM=reach::fineOf(c); if (found) o.fineM=std::max(o.fineM,found->fineM); const double fine=o.fineM;
    // What a frame and a tube are of: what is tight and bears most for its price; metal, where they have it.
    Make body=Make::Timber; double bears=0; for (const Make m:{Make::Timber,Make::Bone,Make::Earth,Make::Copper,Make::Light,Make::Iron}) if (has(m)) { const double pa=t.of(m).pa*(m==Make::Timber ? .05 : m==Make::Earth ? .3 : m==Make::Bone ? .3 : 1); if (pa>bears) { bears=pa; body=m; } }      // wood splits along itself: across it bears a twentieth
    const bool metal=body==Make::Copper || body==Make::Light || body==Make::Iron; const auto& stuff=t.of(body); const double swells=metal ? 0 : body==Make::Timber ? 6e-4 : 2e-4;
    const auto put=[&](Part p, No no, Limit l={}) { l.no=no; if (no!=No::None) l=Limit{no}; else if (l.of==Make::Timber) l.of=body; o.parts[std::size_t(p)]=l; }; if (bears<=0) { for (auto& p:o.parts) p.no=No::Absent; return o; }
    // Rolling wants balls all alike to a few thousandths of a millimetre, and hard: they bear on a point. Before that one greased face slides on another.
    double hard=0; for (const Make m:{Make::Iron,Make::Copper,Make::Light,Make::Earth}) if (has(m)) hard=std::max(hard,t.of(m).hard*(m==Make::Earth ? .1 : 1)); const bool rolls=fine<=3e-6 && hard>=2e9, slides=fine<=5e-3 && uses(Pair::Turn,Tie::Shape); const double rub=rolls ? .002 : metal && fine<=3e-4 ? .03 : .15, spin=turns(fine,c);
    { Limit l; l.pa=rolls ? hard*.3 : bears/kSafe*.1; l.keep=1-rub; l.turns=rolls ? spin : std::min(spin,metal ? 15. : 3.); l.of=body; put(Part::Bearing,slides ? No::None : No::Learn,l); }
    { Limit l; l.pa=bears/kSafe; l.keep=1-rub*.2; put(Part::Arm,No::None,l); }
    { double line=0; Make of=Make::Reed; for (const Make m:{Make::Reed,Make::Hide,Make::Thread,Make::Iron,Make::Carbon}) if (has(m) && t.of(m).pa>line) { line=t.of(m).pa; of=m; } Limit l; l.pa=line/kSafe; l.keep=(1-rub*.3)*.97; l.of=of; put(Part::Block,line<=0 ? No::Absent : !uses(Pair::Turn,Tie::Line) || !slides ? No::Learn : No::None,l); }
    { Limit l; l.pa=bears/kSafe; l.keep=1/(1.02+rub*.3+fine*20); l.turns=o.of(Part::Bearing).turns; l.wattKg=bears/kSafe/std::max(stuff.dense,1.)/800*2*kPi*l.turns; /* teeth a centimetre wide must stand evenly, or one bears for all */ put(Part::Gear,fine>3e-4 || !slides || !uses(Pair::Turn,Tie::Roll) ? No::Learn : No::None,l); }
    { Limit l; l.pa=bears/kSafe; l.keep=rolls ? .9 : 1/(1+12*std::max(rub,.1)); put(Part::Screw,fine>1.5e-3 || !(uses(Pair::Screw,Tie::Shape) || uses(Pair::Screw,Tie::Roll)) ? No::Learn : No::None,l); if (o.has(Part::Screw)) o.pushN=l.pa*kPi/4*.05*.05*.5; }
    // A bore and what closes it. A soft ring is pressed into the gap by what it holds and shuts it the tighter, but one must know that pressure goes all ways to lay it so; packed by hand it holds ten airs.
    o.gapM=2*fine+swells; const bool press=(knows(ph::Turn::Push) || knows(ph::Turn::Squeeze)) && (!found || found->knows(Tie::Fluid) || c>=6), flows=uses(Pair::Shift,Tie::Fluid) || uses(Pair::Turn,Tie::Fluid) || uses(Pair::Screw,Tie::Fluid); const bool oil=g.grow>.03 || g.trees>.03 || g.coal;
    double soft=0, softK=0; for (const Make m:{Make::Hide,Make::Film}) if (has(m)) { const double pa=std::min(t.of(m).pa/2,t.of(m).pa*.5*5e-3/o.gapM)*(o.gapM<4e-3 ? 1 : .1); const double q=press ? pa : std::min(pa,1e6); if (q>soft) { soft=q; softK=t.of(m).hotK; } }
    o.tubePa=metal ? bears/kSafe*.25 : body==Make::Timber ? bears/kSafe*.5 : bears/kSafe*.25; const double water=std::max(soft,leaks(o.gapM,oil && !f.wet ? .03 : 1e-3)), gas=std::max(soft,leaks(o.gapM,2e-5)); const bool bored=flows && o.gapM<6e-3; if (bored) o.sealPa=std::min(water,o.tubePa);
    { Limit l; l.pa=o.sealPa; l.keep=.97-std::min(.4,rub); l.hotK=soft>=leaks(o.gapM,1e-3) ? softK : stuff.hotK; put(Part::Seal,!bored ? No::Learn : o.sealPa<3e4 ? No::Weak : No::None,l); }
    // A hose: thread wound over what does not leak. A hide sewn up gives way at the seam.
    { double pull=0; for (const Make m:{Make::Thread,Make::Iron}) if (has(m) && (m==Make::Thread || c>=6)) pull=std::max(pull,t.of(m).pa); if (has(Make::Film) && pull>0) o.hosePa=pull/kSafe*.08; else if (has(Make::Hide)) o.hosePa=t.of(Make::Hide).pa/kSafe*.03; }
    // A liquid passes on force anywhere a tube goes. A kilogram of pump and cylinder gives what the stuff bears for its weight, once a turn.
    { Limit l; l.pa=o.sealPa; l.turns=std::min(spin,50.); l.keep=.85*(1-std::min(.4,rub)); l.wattKg=l.pa/std::max(stuff.dense,1.)/50*l.turns; l.hotK=o.of(Part::Seal).hotK; put(Part::Fluid,!o.has(Part::Seal) || !press ? No::Learn : o.sealPa<2e5 ? No::Weak : No::None,l); }
    // A gas grows hot as it is squeezed: five times at a step, then it has to cool. It gives half of the work back.
    { const int stages=c<6 ? 1 : c<7.5 ? 2 : c<9 ? 3 : c<10 ? 4 : 5; o.gasPa=bored && g.air>.05 && !f.wet ? std::min({gas,o.tubePa*2,1e5*pow(5.,stages)}) : 0; Limit l; l.pa=o.gasPa; l.keep=.45; l.turns=spin; l.wattKg=l.pa/std::max(stuff.dense,1.)/25*std::min(l.turns,50.)*.5; put(Part::Gas,f.wet || g.air<=.05 ? No::Air : !bored || !press ? No::Learn : o.gasPa<2e5 ? No::Weak : No::None,l); }
    // Steam: how thick against its width a boiler can be; what is held swells as hot as the pressure lets water boil, and somewhat more.
    { Limit l; const double wall=std::min(.15,.01*pow(1.6,std::max(c-5,0.))); l.pa=std::min(bears/kSafe*wall,gas); l.hotK=std::min(373*pow(std::max(l.pa,1e5)/1e5,.09)+40*std::max(c-5,0.),stuff.hotK*.95); l.keep=std::max(0.,.55*(1-320/std::max(l.hotK,321.))); l.turns=std::min(spin,50.); const auto& law=ph::kLaw[std::size_t(ph::Turn::SwellHot)]; l.wattKg=lighter(c)/law.kgW*std::clamp(l.pa/4e5,.1,3.); put(Part::Steam,f.wet ? No::Air : !metal ? No::Absent : !bored || !press || !(knows(ph::Turn::Swell) || knows(ph::Turn::SwellHot)) || c<ph::kLaw[std::size_t(ph::Turn::Swell)].level ? No::Learn : l.pa<1e5 ? No::Weak : No::None,l); }
    // What burns inside, a store of charge, muscle: the same engines that go aboard (Carriage.h).
    { const auto q=carriage::detail::aboard(t,f,carriage::Fuel::Burn); Limit l; l.pa=std::min(5e6,o.tubePa*.3); l.hotK=stuff.hotK; l.wattKg=q.watt; l.turns=std::min(spin,100.); l.keep=std::min(.4,.06*pow(1.9,c-7)); put(Part::Burn,q.no!=No::None ? q.no : !bored || !metal ? No::Learn : No::None,l); }
    { const auto& law=ph::kLaw[std::size_t(ph::Turn::Drive)]; const bool wire=has(Make::Copper) || has(Make::Light); Limit l; l.pa=4e4; l.keep=std::min(.97,law.eff*(1-rub)+.02*std::max(c-6,0.)); l.wattKg=std::min(1e4,lighter(c)/law.kgW); l.turns=std::min(spin*2,300.); l.hotK=420; l.of=has(Make::Copper) ? Make::Copper : Make::Light; put(Part::Motor,!wire ? No::Absent : f.wet ? No::Way : !knows(ph::Turn::Drive) || c<law.level || !slides ? No::Learn : No::None,l); }      // pa: what a field pulls with on a square metre of its gap; under water the charge runs off
    { const double art=t.state.art(ph::Art::Life); Limit l; l.pa=3e5; l.keep=std::min(.3,.15+.04*std::max(art-9,0.)); l.wattKg=std::min(200.,60*pow(1.3,art-8)); l.turns=5; l.hotK=315; l.of=Make::Living; put(Part::Muscle,g.grow<.05 ? No::Absent : !knows(ph::Turn::Muscle) || art<9.5 ? No::Learn : No::None,l); }
    // Minding itself. One number: weights that fly out, what floats, a strip that bends. Going where it is told wants a valve or a current that answers a hundredth of the force. Reckoning wants gates quicker than the machine.
    { const double steps=reach::reckonOf(c); const bool one=fine<=2e-4 && o.has(Part::Seal), valve=o.has(Part::Fluid) && fine<=3e-5, current=o.has(Part::Motor) && c>=6, told=one && (valve || current), thinks=told && steps>=3e4 && (knows(ph::Turn::Rub) || knows(ph::Turn::Induce));
      o.rule=thinks ? 3 : told ? 2 : one ? 1 : 0; if (o.rule>=2) { o.holdM=std::max(3*fine,1e-9); o.stepS=thinks ? std::max(1e3/steps,1e-4) : .1; } Limit l; l.keep=1; put(Part::Rule,o.rule ? No::None : No::Learn,l); }
    return o;
}

/// When each part came, and what it could at first.
struct Find { double year=0; Part part=Part::Arm; Limit first; };
inline std::vector<Find> unfold(const goods::Years& y, const Frame& f, const devise::Life* life=nullptr, double from=-10000, double to=3000, double step=25) {
    std::vector<Find> o; std::array<bool,kParts> had{}; for (double year=from;year<=to;year+=step) { devise::Can d; if (life) d=life->at(year); const auto c=can(y.at(year),f,life ? &d : nullptr); for (int i=0;i<kParts;++i) if (!had[std::size_t(i)] && c.has(Part(i))) { had[std::size_t(i)]=true; o.push_back({year,Part(i),c.of(Part(i))}); } } return o;
}
} // namespace aiverse::genesis::mechanism
