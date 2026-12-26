#pragma once
// GENESIS, how a machine moves its limbs: what brings force from where it is made to the place that has to go to and fro, a bucket, a brake, a body that is tipped, a flap.
//
// Nothing here has a date. A people has stuffs, a gap that it can keep between two parts that slide, a ring that seals, a bendable pipe, a liquid that does not freeze
// (Mechanism.h, Can). From these follows what each way of moving can do: a line only pulls, over a drum ten times as thick as itself; a rack and a screw bear on the faces of their
// teeth; gas pushes a piston, but gives way under it; a liquid does not, at the pressure at which a tenth of it would leak through the gap, its pipe would burst or its
// hose; a grown muscle pulls a quarter of its length. best() takes what costs least in a year: its making, the force it loses, and its weight where weight is a burden.
//
//   const auto can=actuate::can(then,body,&found);                 // found: devise::Can of that year, the joints they have come to; what they are able to in that year
//   actuate::Ask a; a.newton=9e4; a.way=.8; a.pace=.3; a.push=true;
//   const auto d=actuate::best(can,a);                             // d.kind, d.r, d.wall, d.rod, d.pa, d.line, d.kgAt, d.kgFrom, d.keeps
//
// For machines at work (Labour.h) and for what travels. No engine, no pictures, no files, no chance. docs/labour.md
#include "Mechanism.h"

namespace aiverse::genesis::actuate {
using goods::Make; using goods::Then; using goods::Frame; using nation::Said; namespace ph=phenomena; using goods::detail::pow; inline constexpr double kPi=3.14159265358979323846;

enum class Kind : std::uint8_t { Rope, Rack, Screw, Gas, Liquid, Motor, Flesh }; inline constexpr int kKinds=7;
inline constexpr std::array<Said,kKinds> kKindSaid{{{"канат через блоки","a line over blocks"},{"зубчатая рейка","a toothed rack"},{"винт","a screw"},{"пар или газ в цилиндре","steam or gas in a cylinder"},{"жидкость в цилиндре","a liquid in a cylinder"},{"электромотор с винтом у самого места","an electric motor with a screw on the spot"},{"выращенная мышца","a grown muscle"}}};
/// Why a way is closed to them.
enum class Lack : std::uint8_t { None, Stuff, True, Craft, Life, Force, Pulls, Yields }; inline constexpr int kLacks=8;
inline constexpr std::array<Said,kLacks> kLackSaid{{{"",""},{"нет вещества","no stuff for it"},{"не умеют так точно","not made truly enough"},{"не хватает ремесла","craft falls short"},{"не выращивают такого","nobody grows it"},{"нечем двигать","nothing that drives it"},{"только тянет, а надо толкать","only pulls, and it has to push"},{"не держит на месте","does not hold still"}}};

/// What a people can do in one year, as far as machines ask for it.
struct Can {
    double craft=0, fit=3e-3;                                  // fit: m, the gap they keep between a piston as wide as a hand and its pipe
    double sealPa=0, hosePa=0, gasPa=0;                        // what a ring holds, what a pipe that bends bears, to what they press gas or steam; 0: they have none
    double thick=1e-3, dense=1000; bool liquid=false;          // Pa s and kg/m3 of the liquid that stays liquid there
    bool teeth=false, thread=false, turns=false, balls=false, current=false;      // toothed wheels, screws, engines that turn, rolling bodies in a screw, motors
    double pumpWkg=0, motorWkg=0, fleshPa=0, fleshWkg=0;
    double wallPa=0, wallDense=1, wallPrice=1, ropePa=0, ropeDense=1, ropePrice=1, bodyPa=0, bodyHard=1e8, bodyDense=1, bodyPrice=1, fleshPrice=0; Make wall=Make::Iron, rope=Make::Thread, body=Make::Timber;      // the cheapest stuff for each at its strength
};
// What they can at all comes from their discoveries (Mechanism.h); what they make in such numbers that it goes into every machine falls behind it, and the lesser of the two counts.
// GIVEN(actuate-can): the gap by craft, 0.3 mm where the first steam engines were bored, five times less at every further level of craft; the craft for a bendable pipe under pressure, for teeth, threads and balls; to come out of what truing, rejects and wear cost.
inline Can can(const Then& t, const Frame& f, const devise::Can* found=nullptr) {
    using mechanism::Part; const auto finds=mechanism::can(t,f,found); const auto met=[&](Part p) { return finds.has(p); }; Can o; const auto& g=t.state.ground; const double c=o.craft=t.craft(), life=t.state.art(ph::Art::Life); o.fit=std::clamp(3e-4*pow(10.,-.7*(c-8.2)),1e-6,3e-3);
    const auto has=[&](Make m) { return t.of(m).price>0; }; double wall=1e30, rope=1e30, body=1e30; const bool lined=c>=9 && (has(Make::Film) || life>=6);      // a wound pipe is tight only with a skin inside
    for (int i=0;i<goods::kMakes;++i) { const auto& m=t.stuff[std::size_t(i)]; const Make k=Make(i); if (m.price<=0) continue; const double pays=m.price*m.dense/m.pa; const bool wound=k==Make::Thread || k==Make::Carbon;
        if (((m.tight && !m.clear && m.pa>=1e8 && m.hard>=2e8) || (wound && lined)) && pays*(wound ? 2 : 1)<wall) { wall=pays*(wound ? 2 : 1); o.wall=k; o.wallPa=m.pa*(wound ? .5 : 1); o.wallDense=m.dense; o.wallPrice=m.price; }
        if ((wound || (k==Make::Iron && c>=6.5) || k==Make::Hide) && pays<rope) { rope=pays; o.rope=k; o.ropePa=m.pa; o.ropeDense=m.dense; o.ropePrice=m.price; }
        if (m.pa>=3e7 && m.hard>=2.5e7 && k!=Make::Flint && k!=Make::Glass && k!=Make::Crystal && !wound && k!=Make::Hide && k!=Make::Film && k!=Make::Reed && (k!=Make::Living || life>=4) && pays*pow(3e8/m.pa,.3)<body) { body=pays*pow(3e8/m.pa,.3); o.body=k; o.bodyPa=m.pa; o.bodyHard=m.hard; o.bodyDense=m.dense; o.bodyPrice=m.price; } }
    // Seeds, fat and mineral oil are thirty times as thick as water, so a gap five times as wide holds them; in deep cold only what is thin still runs.
    const bool oil=g.homeC>-40 && (g.grow>.03 || g.coal); o.liquid=oil || g.homeC>0 || c>=9; o.thick=oil ? .03 : g.homeC>0 ? 1e-3 : 5e-4; o.dense=oil ? 880 : g.homeC>0 ? 1000 : 600;
    const double ring=has(Make::Film) ? t.of(Make::Film).pa : has(Make::Hide) ? t.of(Make::Hide).pa : life>=4 && has(Make::Living) ? t.of(Make::Living).pa : 0; if (ring>0 && o.wallPa>0) o.sealPa=std::min(.3*ring*.004/o.fit,6e7);      // it is pressed into the gap until it shears
    if (c>=9.6 && (has(Make::Film) || life>=9) && (has(Make::Thread) || has(Make::Iron))) o.hosePa=std::min(.0375*std::max(has(Make::Thread) ? t.of(Make::Thread).pa : 0,has(Make::Iron) && c>=10 ? 1.6e9 : 0),3.5e7);      // braided, three tenths as thick as it is wide, a quarter of what tears it
    if (t.knows(ph::Turn::Push) && t.knows(ph::Turn::Squeeze) && o.wallPa>0) o.gasPa=std::min({o.wallPa*.012,2e5*pow(2.,c-7.5),2.5e6});
    o.teeth=c>=3 && o.bodyPa>0; o.thread=c>=3.5 && o.bodyPa>0; o.balls=o.fit<1.5e-5 && o.bodyPa>2e8; o.turns=c>=7.7; o.current=t.net && c>=8 && t.knows(ph::Turn::Drive) && !f.wet;
    if (o.wallPa>0 && t.knows(ph::Turn::Push)) o.pumpWkg=40*pow(3.,std::clamp(c-8,0.,3.5)); if (o.current) o.motorWkg=60*pow(1.45,std::clamp(c-8,0.,5.)); if (life>=9.5 && t.knows(ph::Turn::Muscle) && g.grow>=.05) { o.fleshPa=3e5*std::min(2.,1+.2*(life-9.5)); o.fleshWkg=150; o.fleshPrice=std::max(t.of(Make::Living).price,1e-6)*4; }
    o.fit=std::max(o.fit,finds.gapM); if (!met(Part::Seal)) o.sealPa=0; o.sealPa=std::min(o.sealPa,std::max(finds.sealPa,0.)); o.hosePa=std::min(o.hosePa,4*finds.hosePa); o.gasPa=met(Part::Steam) || met(Part::Gas) ? std::min(o.gasPa,std::max(finds.gasPa,finds.of(Part::Steam).pa)) : 0;      // a hose of four windings, one over the other
    o.teeth&=met(Part::Gear); o.thread&=met(Part::Screw); o.balls&=o.fit<4e-5 && finds.of(Part::Screw).keep>.85; o.current&=met(Part::Motor); o.pumpWkg=met(Part::Fluid) ? std::min(o.pumpWkg,finds.of(Part::Fluid).wattKg) : 0; if (o.current) o.motorWkg=std::min(o.motorWkg,finds.of(Part::Motor).wattKg); if (!met(Part::Muscle)) o.fleshPa=0; if (!met(Part::Block)) o.ropePa=0;
    return o;
}

enum class Source : std::uint8_t { Limb, Turn, Gas, Current, Flesh };      // what gives the force: limbs and beasts, what turns, pressed gas or steam, a wire or a charge, grown muscle
/// What has to be moved: force, way and pace; push: also away from what drives it; still: it must stay where it is though the load changes; far: m from the source; hinges: how many joints lie between the two; dirty: it works in grit; shock: 1 where the load may strike a stone: teeth and screws feel all of it, a line gives a little, a liquid opens its valve; hours: of work in a year; duty: the share of them in which it moves under its load, a quarter where three limbs and a turn follow each other;
/// shared: the pump and its tank are there already, for another limb that is not moved at the same time;
/// carry: work of a year that a kilogram on the moving part costs, watt: that a watt costs which is lost.
struct Ask { double newton=1e4, way=.5, pace=.2, far=2, hinges=0, dirty=0, shock=0, hours=1500, duty=.25, years=10, carry=0, watt=0; bool push=true, still=true, shared=false; Source from=Source::Turn; };
/// common: what of the cost is the pump and its tank, which several limbs may share; spent: how often in a year what wears has to be made new.
/// r: of the piston, the drum or the screw; wall, rod: of the pipe and its rod; line: radius of the line or the hose; falls: how many times the line goes to and fro, or how many muscles there are; kgAt: on the moving part, kgFrom: at the source.
struct Drive { Kind kind=Kind::Rope; Lack lack=Lack::Stuff; Make stuff=Make::Iron; double r=0, wall=0, rod=0, way=0, pa=0, line=0, wide=0, tankM3=0, pumpKg=0, kgAt=0, kgFrom=0, keeps=1, cost=1e30, common=0, spent=0, newton=0; int falls=1; bool hose=false; bool can() const { return lack==Lack::None; } };

namespace detail {
/// A pressed rod of that length: as thick as it must be not to yield and not to bend out.
inline double rod(double F, double l, double pa) { return std::max(std::sqrt(F/(kPi*pa*.3)),std::sqrt(std::sqrt(4*F*3*l*l/(kPi*kPi*kPi*pa*500)))); }
}
/// One way of moving it, or why it cannot be.
// GIVEN(actuate-parts): safety of three to six, a drum ten times as thick as its line, friction of a tenth in a screw, what valves and bends lose, a tank for half a minute, the work on each kind of joint; to come out of friction, fatigue and Devise.h.
// GIVEN(actuate-wear): what slides loses matter by force, way and hardness (Archard), two millionths of it with grease and fifty times as much in grit, and teeth are done when a third of the module is gone; a line over a drum ten times as thick bears thirty thousand bends; a ring slides two thousand kilometres, a quarter of that in grit; to come out of friction and fatigue of the stuffs.
inline Drive drive(const Can& c, const Ask& a, Kind k) {
    Drive d; d.kind=k; d.way=a.way; d.newton=a.newton; const double F=std::max(a.newton,1.), W=F*std::max(a.pace,1e-3); const auto no=[&](Lack l) { d.lack=l; return d; }; double price=0, joints=1; const double strokes=a.hours*a.duty*3600*a.pace/std::max(a.way,1e-3), press=a.push ? a.way : .01, make=.012*pow(.8,c.craft);
    // What turns fast has to be slowed: wheels as heavy as the moment they give, in good iron a kilogram for a hundred newton metres.
    const auto wheels=[&](double moment) { return 640*moment*c.bodyDense/std::max(c.bodyPa,1e6); }; // One engine that turns gives several limbs their force only over a clutch, a brake and a wheel that turns it back, for each of them.
    const double hard=1+1.25*a.shock, soft=1+.5*a.shock; const auto clutch=[&](double moment) { return wheels(moment)*.08; };
    const bool turning=a.from==Source::Turn || a.from==Source::Current || a.from==Source::Limb || (a.from==Source::Gas && c.turns);      // steam and pressed gas turn a shaft where they have such engines
    switch (k) {
        case Kind::Rope: { if (a.push) return no(Lack::Pulls); if (c.ropePa<=0 || c.bodyPa<=0) return no(Lack::Stuff); if (c.craft<1.5) return no(Lack::Craft); double least=1e30; Drive best; for (int n:{1,2,3,4,6}) { Drive q=d; q.falls=n; const double keep=.95*pow(.965,n), pull=F/n/pow(.965,n); q.line=std::max(std::sqrt(pull*5*soft/(kPi*c.ropePa)),.003); q.r=q.line*10; q.wide=std::max(a.way*n/(2*kPi*q.r)*2*q.line*1.05,4*q.line); const double rope=kPi*q.line*q.line*c.ropeDense*(a.way*n+a.far*1.5), drum=c.bodyDense*(2*kPi*q.r*q.wide*std::max(q.line*.7,.004)+kPi*q.r*q.r*.01*2)+wheels(pull*soft*q.r)+clutch(pull*soft*q.r);
                q.kgAt=c.bodyDense*kPi*q.r*q.r*2.5*q.line*n*.5*.4; q.kgFrom=drum+rope; q.keeps=keep*pow(.965,a.hinges); q.stuff=c.rope; q.spent=strokes*(2*n-1)/3e4; const double cost=q.spent*(rope*c.ropePrice*4+make)+(rope*c.ropePrice*4+(drum+q.kgAt)*c.bodyPrice*2+make*(4+.5*n))/a.years+a.carry*(q.kgAt+.25*q.kgFrom); if (cost<least) { least=cost; best=q; } } d=best; price=least; break; }
        case Kind::Rack: { if (!c.teeth) return no(Lack::Craft); if (!turning) return no(Lack::Force); const double shaft=c.bodyDense*kPi*.02*.02*a.far*pow(W/3000,.6), least=std::max({std::sqrt(F*hard*3/(3*c.bodyPa)),std::pow(F*3*press*press/(kPi*kPi*c.bodyPa*500*11.7),.25),.003}), eats=2e-6*pow(50.,a.dirty); double low=1e30; Drive best; joints=7+3*a.hinges; d.stuff=c.body; d.keeps=.88*pow(.94,a.hinges);
            // Every stroke draws the wheel twice over the teeth, which slide a module on each other over a flank of two and a quarter; coarser teeth last longer and weigh more. A turn that goes round a hinge takes wheels there.
            for (double m=least;m<4*least;m*=1.15) { Drive q=d; q.r=8*m; q.wide=8*m; q.line=m; q.rod=2.6*m; q.wall=2.6*m; const double teeth=c.bodyDense*(q.rod*q.wide*(a.way+4*m)+kPi*q.r*q.r*q.wide); q.kgAt=teeth+wheels(F*hard*q.r)*(1+.3*a.hinges)+shaft; q.kgFrom=clutch(F*hard*q.r); q.spent=2*strokes*eats*F/(18*m*c.bodyHard)/(.33*m);
                const double cost=((q.kgAt+q.kgFrom)*c.bodyPrice*2.5+make*joints)/a.years+std::max(0.,q.spent-1/a.years)*(teeth*c.bodyPrice*2.5+make*3)+a.carry*(q.kgAt+.25*q.kgFrom); if (cost<low) { low=cost; best=q; } } d=best; price=low; break; }
        case Kind::Screw: case Kind::Motor: { const bool on=k==Kind::Motor; if (!c.thread) return no(Lack::Craft); if (on ? !c.current || a.from!=Source::Current : !turning) return no(Lack::Force); d.r=std::max({detail::rod(F*hard,press,c.bodyPa),std::sqrt(F*hard/(kPi*(c.balls ? 9e6 : 1.5e7))),.008}); d.rod=d.r*.8; d.wide=2.5*d.r; d.stuff=c.body; d.keeps=c.balls ? .85 : .33; const double motor=on ? W/d.keeps/c.motorWkg : c.bodyDense*kPi*.015*.015*a.far*pow(W/3000,.6);
            d.kgAt=c.bodyDense*(kPi*d.r*d.r*a.way+kPi*3*d.r*d.r*3*d.r)+wheels(F*hard*d.r*.15)*(on ? 1 : 1+.3*a.hinges)+motor; joints=on ? 2 : 7+3*a.hinges; if (!on) d.keeps*=pow(.94,a.hinges); price=(d.kgAt*c.bodyPrice*3*(1+a.dirty)+(on ? motor*c.bodyPrice*6 : 0)+make*(joints+(c.balls ? 3 : 1)))/a.years+a.carry*d.kgAt; break; }
        case Kind::Gas: { if (c.gasPa<=0) return no(Lack::Craft); if (c.sealPa<=0) return no(Lack::Stuff); if (a.from!=Source::Gas && a.from!=Source::Turn) return no(Lack::Force); if (a.still && c.craft<9) return no(Lack::Yields); d.pa=std::min(c.gasPa,c.sealPa); const double need=F*(a.still ? 1.8 : 1.15); d.r=std::sqrt(need/(kPi*d.pa)); d.rod=std::max(detail::rod(F,a.way,c.wallPa),.12*d.r); d.wall=std::max(d.pa*d.r*5/c.wallPa,.004); d.stuff=c.wall; d.line=std::max(std::sqrt(W/d.pa/25/kPi),.006); d.hose=c.hosePa>=d.pa;
            d.kgAt=c.wallDense*(2*kPi*d.r*d.wall*a.way*1.15+2*kPi*d.r*d.r*2*d.wall+kPi*d.rod*d.rod*a.way*1.2); d.kgFrom=c.wallDense*2*kPi*d.line*.004*a.far+(a.from==Source::Turn ? W*2/std::max(c.pumpWkg,1.) : 0); d.keeps=a.from==Source::Turn ? .3 : .45; joints=3; d.spent=strokes*4*a.way/2e6*(1+3*a.dirty); price=(d.kgAt*c.wallPrice*2.5+d.kgFrom*c.wallPrice*2.5+make*joints)/a.years+d.spent*make*1.5+a.carry*d.kgAt; break; }
        case Kind::Liquid: { if (!c.liquid || c.wallPa<=0 || c.sealPa<=0) return no(Lack::Stuff); if (c.pumpWkg<=0) return no(Lack::Craft); double least=1e30; Drive best; const double most=std::min({c.sealPa,c.wallPa*.12,c.hosePa>0 ? c.hosePa : 1e30,4e7}); for (double p=2e5;p<=most;p*=1.25) { Drive q=d; q.pa=p; q.r=std::sqrt(F/(kPi*p)); q.rod=std::max(detail::rod(F,press,c.wallPa),.35*q.r); if (q.rod>.8*q.r) { q.r=q.rod/.8; } q.wall=std::max(p*q.r*4/c.wallPa,.003);
                // The pump and its valves are the narrowest gap: a plunger as long as it is wide, two dozen of its kind on the way.
                const double flow=W/p, plunger=std::cbrt(flow/8/kPi), leak=8*kPi*2*plunger*c.fit*c.fit*c.fit*p/(12*c.thick*2*plunger); if (leak>.25*flow) break; q.line=std::max(std::sqrt(flow/4/kPi),.004); const double rubs=8*c.thick*4*a.far/(q.line*q.line)/p*1.5; if (rubs>.4) continue; q.hose=c.hosePa>=p; q.keeps=.86*.9*(1-leak/flow)*(1-rubs)*(q.hose ? 1 : pow(.95,1+a.hinges)); if (!q.hose && p>6e6) continue;      // a stiff pipe goes round a hinge over a joint that slides, and that has a gap of its own
               
                q.tankM3=30*flow+1.3*kPi*q.r*q.r*a.way; q.pumpKg=W/q.keeps/c.pumpWkg; const double pipe=c.wallDense*2*kPi*q.line*std::max(p*q.line*4/c.wallPa,.0015)*a.far*2; q.kgAt=c.wallDense*(2*kPi*q.r*q.wall*a.way*1.2+2*kPi*q.r*q.r*q.r*.5+kPi*q.rod*q.rod*a.way*1.15)+c.dense*kPi*q.r*q.r*a.way; const double stored=q.pumpKg+q.tankM3*c.dense*1.25; q.common=q.pumpKg*c.wallPrice*8/a.years+a.carry*.25*stored; if (a.shared) q.common=q.pumpKg=q.tankM3=0; q.kgFrom=pipe+(a.shared ? 0 : stored); q.stuff=c.wall; q.spent=strokes*4*a.way/2e6*(1+3*a.dirty);
                const double cost=q.common+((q.kgAt+pipe)*c.wallPrice*3+make*(q.hose ? 5 : 8+6*a.hinges))/a.years+q.spent*make*1.5+a.carry*(q.kgAt+.25*pipe)+W*(1/q.keeps-1)*a.watt*a.hours*a.duty/8766; if (cost<least) { least=cost; best=q; } }
            if (least>1e29) return no(Lack::True); d=best; price=least-W*(1/d.keeps-1)*a.watt*a.hours*a.duty/8766; break; }
        case Kind::Flesh: { if (c.fleshPa<=0) return no(Lack::Life); if (a.from!=Source::Flesh) return no(Lack::Force); const double A=F/c.fleshPa*1.3; d.r=std::sqrt(A/kPi); d.wide=a.way/.25; d.line=d.r*.18; d.stuff=Make::Living; d.falls=a.push ? 2 : 1; d.kgAt=std::max(1060*A*d.wide,W/c.fleshWkg)*d.falls;      // what has to push has one on either side of its hinge
            d.keeps=.95; joints=1; price=(d.kgAt*c.fleshPrice+make)/std::min(a.years,8.)+a.carry*d.kgAt; break; } }
    if (!std::isfinite(price)) return no(Lack::Stuff); d.lack=Lack::None; d.cost=price+W*(1/d.keeps-1)*a.watt*a.hours*a.duty/8766; return d;
}
/// All ways, the cheapest first; what cannot be comes last with its reason.
inline std::array<Drive,kKinds> ways(const Can& c, const Ask& a) { std::array<Drive,kKinds> o; for (int i=0;i<kKinds;++i) o[std::size_t(i)]=drive(c,a,Kind(i)); std::stable_sort(o.begin(),o.end(),[](const Drive& x, const Drive& y) { return x.can()!=y.can() ? x.can() : x.cost<y.cost; }); return o; }
inline Drive best(const Can& c, const Ask& a) { Drive o; o.lack=Lack::Stuff; for (int i=0;i<kKinds;++i) if (auto d=drive(c,a,Kind(i)); d.can() && (!o.can() || d.cost<o.cost)) o=d; return o; }
/// The cheapest one that is moved by a liquid, or that is not.
inline Drive best(const Can& c, const Ask& a, bool liquid) { Drive o; o.lack=Lack::Stuff; for (int i=0;i<kKinds;++i) if ((Kind(i)==Kind::Liquid)==liquid) if (auto d=drive(c,a,Kind(i)); d.can() && (!o.can() || d.cost<o.cost)) o=d; return o; }
inline std::string told(const Drive& d, bool ru) { const auto say=[&](Said s) { return std::string(ru ? s.ru : s.en); }; return d.can() ? say(kKindSaid[std::size_t(d.kind)]) : say(kLackSaid[std::size_t(d.lack)]); }
} // namespace aiverse::genesis::actuate
