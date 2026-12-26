#pragma once
// GENESIS, clocks, reckoning and things that mind themselves, out of physics. None of them is named here and there is no list of them. There is what three things ask for:
//
//   time      something whose course goes evenly by itself: a shade, a flow, a fire, a mass shoved to and fro, one that weight, stiffness or an atom pulls back (Pull). How far it
//             strays in a day follows from how long a swing lives, how much warmth changes what pulls it and how truly it is made.
//   reckoning something that holds one of a few states and lets one of them shut the way of another (Gate). How small it can be made gives how quick it is, what it burns and what
//             it costs; how long it lives, how many can work together.
//   minding   something that feels what it does and changes it: by one number (Sense), by a row of motions set down in a shape, or by looking and reckoning. How much of a work is
//             of which kind says how much of it hands are still needed for.
//
// Finding is as in Devise.h: trials, dearer the more there is in a thing that nobody has used; the seed says when. What they have comes from there and from the phenomena they met.
//
//   const auto minds=automat::unfold(years,devices,body);      // goods::Years, devise::Life, goods::Frame
//   const auto m=minds.at(1900);       // m.strayDay, m.placeKm, m.stepsAboard, m.stepsTown, m.trueM, m.left[need], m.makers
//
// No engine, no pictures, no files; chance only from the seed. Estimates: docs/automat.md.
#include "Devise.h"
#include "Mind.h"
#include "Reach.h"

namespace aiverse::genesis::automat {
using devise::Need; using devise::kNeeds; using devise::From; using devise::Pair; using devise::Tie; using goods::Make; using goods::Then; using goods::Frame; using nation::Said; namespace ph=phenomena;

/// What goes evenly, or comes back by itself.
enum class Pull : std::uint8_t { Shade, Flow, Fire, Shove, Weight, Bend, Ring, Atom }; inline constexpr int kPulls=8;
inline constexpr std::array<Said,kPulls> kPullSaid{{{"тень идёт за солнцем","a shade follows the sun"},{"вода течёт из сосуда","water runs out of a vessel"},{"ровно горит","something burns evenly"},{"груз толкают туда и обратно","a mass is shoved to and fro"},{"груз качает его вес","a mass swings by its weight"},{"груз качает упругая полоса","a mass swings on a strip that springs back"},{"тело звенит само","a body rings by itself"},{"качается заряд в атоме","a charge swings in an atom"}}};
/// What shuts the way of another of its kind.
enum class Gate : std::uint8_t { Lever, Jet, Void, Grain, Shine, Tremor, Nerve }; inline constexpr int kGates=7;
inline constexpr std::array<Said,kGates> kGateSaid{{{"рычаги и зубцы запирают друг друга","levers and teeth lock one another"},{"струя отклоняет струю","a jet turns a jet"},{"заряд запирает поток в пустоте","a charge shuts a stream in a void"},{"заряд запирает поток в кристалле","a charge shuts a stream in a crystal"},{"свет запирает свет в кристалле","light shuts light in a crystal"},{"звук запирает звук","sound shuts sound"},{"живая ткань решает сама","living tissue decides"}}};
/// What feels one number and answers it by its own motion.
enum class Sense : std::uint8_t { Level, Turning, Warmth, Pressing }; inline constexpr int kSenses=4;
inline constexpr std::array<Said,kSenses> kSenseSaid{{{"то, что плавает, закрывает воду","what floats shuts the water"},{"грузы расходятся от вращения и убавляют силу","weights fly out as it spins and take force away"},{"полоса гнётся от тепла и убавляет жар","a strip bends with warmth and takes heat away"},{"давление само открывает себе выход","pressure opens its own way out"}}};

/// A thing that keeps time. stray: share of the time it is wrong by; carried: it goes on when it is tilted and moved.
struct Clock { bool there=false, carried=false; Pull pull=Pull::Shade; ph::Body of=ph::Body::Iron; double stray=1, swingS=0, lives=0, cost=0; };      // swingS: one swing; lives: swings until it has died away
/// One gate. size: m; second: to shut; joule: for that; hours: it lasts; cost: work.
struct Cell { bool there=false; Gate gate=Gate::Lever; double size=0, second=0, joule=0, hours=0, cost=0; };
/// What a machine of such cells does. steps: reckonings a second; cells: how many.
struct Reckoner { double steps=0, cells=0, watts=0, cost=0; };

using mind::Mind; using mind::kMind; using mind::enough; static_assert(mind::kMind.size()==std::size_t(kNeeds));      // what a work asks of whoever minds it

/// What they have of it in a year.
struct Year {
    double year=0, strayDay=0, strayCarried=0, placeKm=0;      // seconds in a day the best clock is wrong by, 0 without one; the best that is carried; how far off that puts a ship after thirty days, 0: none
    double stepsAboard=0, stepsTown=0, stepJ=0, headSteps=.1, trueM=0, measureM=0;            // reckonings a second by what one thing carries with it; by the greatest machine of a town; J for one; measureM: the smallest length they tell apart; trueM: how truly they work with that
    std::array<double,kNeeds> left{}; double makers=1, all=1;  // share of the hands each work still needs; of those who make machines; of all works by their hours
    Clock clock, carried; Cell cell; std::array<bool,kSenses> feels{}; bool pattern=false, ruled=false;      // pattern: motions set down in a shape; ruled: a machine that holds its own rule and can be given another
};
/// kind: 0 a clock (what: Pull), 1 a gate, 2 a sense, 3 motions set down in a shape, 4 small patterns drawn by light, 5 a length told by waves of light.
struct Find { double year=0; int kind=0, what=0; };
struct Life { std::vector<Year> years; std::vector<Find> finds; Year at(double year) const { Year o; if (!years.empty()) o=years.front(); for (const auto& y:years) if (y.year<=year) o=y; return o; } };
inline std::string told(const Find& f, bool ru) {
    static constexpr std::array<Said,3> rest{{{"движения записаны в форме и повторяются сами","motions are set down in a shape and repeat by themselves"},{"свет рисует мелкий узор с большого","light draws a small pattern after a big one"},{"длину меряют волнами света","length is told by waves of light"}}};
    const auto& s=f.kind==0 ? kPullSaid[std::size_t(f.what)] : f.kind==1 ? kGateSaid[std::size_t(f.what)] : f.kind==2 ? kSenseSaid[std::size_t(f.what)] : rest[std::size_t(f.kind-3)]; return ru ? s.ru : s.en;
}

namespace detail {
using goods::detail::pow; constexpr double kPi=3.14159265358979;
// GIVEN(minds): what nobody has used takes so many bits of luck, by the clocks and reckoners of the Earth; the paces of wear, of drawing by light and of changing old things for new.
/// What is there to work with in a year.
struct Scene {
    const Then& t; const devise::Can& c; const Frame& f; double fine, G, craft; double pitch=0, kept=10;      // pitch: m, the smallest pattern light draws, 0: they do not draw so; kept: K the warmth about a clock swings by
    bool has(Make m) const { return t.of(m).price>0; } bool uses(Pair p, Tie i) const { return c.has(p,i); }
    bool current() const { return (t.knows(ph::Turn::Rub) || t.knows(ph::Turn::Induce) || t.knows(ph::Turn::Eel)) && (has(Make::Copper) || has(Make::Light) || has(Make::Iron) || has(Make::Carbon)); }
    bool pump() const { return fine<=3e-5 && (uses(Pair::Shift,Tie::Fluid) || uses(Pair::Turn,Tie::Fluid)); }      // good enough to leave a void
    double part() const { return .002*pow(.82,craft); }                                            // work for one small part made by hand
    double least() const { return pitch>0 ? pitch : 1e9; }
};
inline bool springs(ph::Body b) { const auto& k=ph::kBody[std::size_t(b)]; return k.pa>=4e8 && k.rings>=100; }
inline bool own(const Scene& s, ph::Body b) { static constexpr std::array<Make,ph::kBodies> as{Make::Earth,Make::Living,Make::Thread,Make::Film,Make::Iron,Make::Copper,Make::Light,Make::Glass,Make::Carbon,Make::Crystal}; return s.has(as[std::size_t(b)]); }

/// The best clock of a kind they could make. gate: the quickest that they have, for what swings too quickly for teeth.
inline Clock clock(const Scene& s, Pull p, const Cell& gate) {
    Clock o; o.pull=p; const auto& g=s.t.state.ground; const bool teeth=s.uses(Pair::Turn,Tie::Shape) || s.uses(Pair::Turn,Tie::Roll); const double loose=s.fine/1e-4; o.cost=20*s.part();
    switch (p) {
        case Pull::Shade: if (g.clear<.05) return o; o.there=true; o.stray=.0093/(2*kPi)/std::max(g.clear,.1); o.cost=.01; break;      // the sun is half a degree wide and blurs its own shade; under clouds there is none
        case Pull::Flow: if (s.t.state.ground.sea<.01 && g.rainMm<50) return o; if (!s.has(Make::Earth) && !s.has(Make::Hide) && !s.has(Make::Timber)) return o; o.there=true; o.stray=.03+5*s.fine; break;      // it runs slower as the vessel empties, and in the cold
        case Pull::Fire: if (!s.t.knows(ph::Turn::Burn) || !g.tame || s.f.wet) return o; o.there=true; o.stray=.05; break;
        case Pull::Shove: if (!teeth || s.fine>4e-4) return o; o.there=o.carried=true; o.swingS=1; o.lives=1; o.stray=.006*(1+loose); break;      // nothing brings it back, so every unevenness of the push is in it
        case Pull::Weight: case Pull::Bend: case Pull::Ring: { double best=1; if (p!=Pull::Ring && (!teeth || s.fine>(p==Pull::Weight ? 2.5e-4 : 8e-5))) return o;
            for (int i=0;i<ph::kBodies;++i) { const auto b=ph::Body(i); const auto& k=ph::kBody[std::size_t(i)]; if (!own(s,b) || k.alive || k.heatK<=0) continue; double stray=0, swing=0, lives=0, warm=0;
                // All stuffs widen by about a fiftieth until they melt, and lose half of their stiffness on the way.
                if (p==Pull::Weight) { swing=2*kPi*std::sqrt(1/(9.807*s.G)); lives=3000*k.dense/7800/std::max(g.air/1.2,.05); warm=.018/k.heatK/2; if (k.pa<1e8 && !k.tight) continue; stray=.02*loose/lives*10+2e-5*loose; }
                else if (p==Pull::Bend) { if (!springs(b)) continue; swing=.4; lives=200; warm=.5/k.heatK/2; stray=.05*loose/lives; }
                else { if (k.rings<500 || !gate.there || gate.gate==Gate::Lever || gate.gate==Gate::Jet) continue; if (!(s.current() && s.t.knows(ph::Turn::Pull)) && !(s.t.knows(ph::Turn::Pluck) && s.t.knows(ph::Turn::Rock))) continue; swing=2*.01/k.sound; if (gate.second*5>swing) continue; lives=k.rings; warm=.5/k.heatK/2*(i==int(ph::Body::Crystal) ? .003 : 1); stray=.01/lives; }      // in a crystal the stiffness goes up along one line and down along another: cut between them it hardly changes
                stray+=warm*s.kept; if (stray<best) { best=stray; o.of=b; o.swingS=swing; o.lives=lives; } }
            if (best>=1) return o; o.there=true; o.carried=p!=Pull::Weight; o.stray=best; o.cost=(p==Pull::Bend ? 120 : 60)*s.part(); break; }
        case Pull::Atom: if (!gate.there || gate.second>2e-7 || !s.t.knows(ph::Turn::Free) || !s.pump()) return o; o.there=o.carried=true; o.swingS=1e-10; o.lives=1e8; o.stray=1e-12; o.cost=3000*s.part(); break; }
    return o;
}
/// One gate of a kind, as small as they can make it.
inline Cell cell(const Scene& s, Gate g) {
    Cell o; o.gate=g; const auto& t=s.t; const double hand=100*s.fine, small=std::min(hand,s.least()); const auto area=[&](double d) { return std::min(s.part(),900*d*d*40); };      // drawn by light: so much work for a square metre, however much is on it
    switch (g) {
        case Gate::Lever: if (!s.uses(Pair::Turn,Tie::Shape) && !s.uses(Pair::Turn,Tie::Roll)) return o; o.size=std::max(hand,1e-3); o.second=o.size/.1; o.joule=2000*pow(o.size,3); o.hours=1e7*o.second*30/3600; o.cost=s.part(); break;      // a palm's breadth a second, or they wear and bounce; ten million strokes, one in thirty at work
        case Gate::Jet: if (!t.knows(ph::Turn::Push) || !(s.uses(Pair::Shift,Tie::Fluid) || s.uses(Pair::Turn,Tie::Fluid) || s.uses(Pair::Screw,Tie::Fluid)) || s.fine>1.5e-4) return o; o.size=std::max(std::min(hand,s.least()*20),1e-5); o.second=10*o.size/30; o.joule=1e5*pow(o.size,3); o.hours=1e5; o.cost=s.pitch>0 ? area(o.size) : s.part(); break;
        case Gate::Void: if (!s.current() || !t.knows(ph::Turn::Alight) || !s.pump() || !s.has(Make::Glass)) return o; o.size=std::max(50*s.fine,1e-4); o.second=o.size/6e6*1e4; o.joule=o.second; o.hours=5e4; o.cost=3*s.part(); break;      // a hot thread of one watt sheds charge
        case Gate::Grain: if (!s.current() || !s.has(Make::Crystal) || !(t.knows(ph::Turn::Free) || t.knows(ph::Turn::Seam))) return o; o.size=std::max(small,5e-9); o.second=100*o.size/1e5; o.joule=2.5e-8*o.size; o.hours=1e10; o.cost=area(o.size); break;
        case Gate::Shine: if (!s.has(Make::Crystal) || !(t.knows(ph::Turn::Mirror) || t.knows(ph::Turn::Drop)) || !t.knows(ph::Turn::Free)) return o; o.size=std::max(small,2e-6); o.second=o.size/2e8*300; o.joule=5e-8*o.size; o.hours=1e9; o.cost=area(o.size); break;      // light hardly feels light: it takes a long way together
        case Gate::Tremor: { if (!t.knows(ph::Turn::Pluck) || !t.knows(ph::Turn::Rock) || !(s.has(Make::Crystal) || s.has(Make::Glass))) return o; o.size=std::max(small,1e-7); o.second=20*o.size/6000; o.joule=1e-3*pow(o.size,3)*1e3+1e-18; o.hours=1e8; o.cost=area(o.size); break; }
        case Gate::Nerve: if (t.state.art(ph::Art::Life)<8 || !t.knows(ph::Turn::Eel) || t.state.ground.grow<.05) return o; o.size=1e-5; o.second=2e-3; o.joule=1e-14; o.hours=1e12; o.cost=1e-10; break; }      // it grows by itself and mends itself
    o.there=true; return o;
}
/// A step is one reckoning with two numbers of ten places: a thousand gates, thirty of them one after another. Few gates do it piece by piece; many do several at once, the more the less evenly.
inline Reckoner reckoner(const Cell& c, double work, double watts) {
    Reckoner r; if (!c.there) return r; r.cells=std::min({work/std::max(c.cost,1e-30),c.hours,1e15}); if (r.cells<30) return Reckoner{}; const double many=r.cells/1000; r.steps=(many<1 ? many : pow(many,.9))/(30*c.second); const double each=3e3*c.joule; if (r.steps*each>watts) r.steps=watts/each; r.watts=r.steps*each; r.cost=r.cells*c.cost; return r;      // one that fails stops them all: no more of them than hours they last
}
/// Whether they could come upon it with what they have: kind and what as in Find. gate: for a clock, the quickest they have; flow: water that runs out tells them the hours.
inline bool can(const Scene& s, int kind, int what, const Cell& gate, bool flow) {
    const auto& c=s.c; const auto& t=s.t; const auto driven=[&](Need n) { return c.by[std::size_t(n)].from>=From::Town; }; const bool force=driven(Need::Crush) || driven(Need::Raise) || driven(Need::Water), eye=(t.knows(ph::Turn::Mirror) || t.knows(ph::Turn::Drop)) && s.has(Make::Glass);
    switch (kind) {
        case 0: return clock(s,Pull(what),gate).there;
        case 1: return cell(s,Gate(what)).there;
        // What minds one number: there has to be something it happens to.
        case 2: switch (Sense(what)) { case Sense::Level: return c.of(Need::Water)<c.bare[std::size_t(Need::Water)]*.7 || flow; case Sense::Turning: return force && (c.has(Pair::Turn,Tie::Mass) || c.has(Pair::Turn,Tie::Roll)); case Sense::Warmth: return t.knows(ph::Turn::Curl) || ((s.has(Make::Copper) || s.has(Make::Light)) && s.has(Make::Iron)); case Sense::Pressing: return force && t.knows(ph::Turn::Push); } return false;
        case 3: return s.fine<=5e-4 && c.has(Pair::Turn,Tie::Shape);      // what turns pushes by the way it is made
        case 4: return eye && s.fine<=3e-5 && s.craft>=8;
        default: return eye && s.fine<=3e-5; }
}
/// Share of what is looked at that so many steps a second are enough for: works of a kind lie a hundredfold apart.
} // namespace detail

/// Lives through the same years as the devices did.
inline Life unfold(const goods::Years& y, const devise::Life& devices, const Frame& f) {
    using namespace detail; Life o; std::map<int,double> tried; std::array<bool,kPulls> pulls{}; std::array<bool,kGates> gates{}; std::array<bool,kSenses> feels{}; bool release=false, pattern=false, waves=false; double last=-1e9, trueM=1, pitch=0; std::array<double,kNeeds> left; left.fill(1);
    for (const auto& c:devices.years) {
        const Then t=y.at(c.year); const double dt=last<-1e8 ? 25 : c.year-last; last=c.year; Scene s{t,c,f,c.fineM,t.state.ground.gravityG,t.craft()}; s.pitch=pitch; if (feels[int(Sense::Warmth)]) s.kept=.1; else if (t.net) s.kept=4;
        const double trials=std::sqrt(t.state.people)*std::min(t.spare,3.)*t.asks*dt/devise::detail::kTrials;
        // bits: as in Devise.h, what is new in it. True once enough has been tried.
        const auto finds=[&](int kind, int what, double bits) { auto& h=tried[kind*16+what]; h+=trials*pow(2.,-bits); const double luck=-dmath::log(std::max(metals::detail::chance(y.seed,std::uint64_t(kind*16+what)+91000),1e-6)); if (h<luck) return false; o.finds.push_back({c.year,kind,what}); return true; };
        const bool law=c.knows(Tie::Shape) || c.knows(Tie::Mass);
        int loops=0; for (bool q:feels) loops+=q; for (int i=0;i<kSenses;++i) if (!feels[std::size_t(i)] && can(s,2,i,{},pulls[int(Pull::Flow)]) && finds(2,i,(i==int(Sense::Level) ? 9. : 11.5)-(loops ? 1 : 0)-(law ? 1 : 0))) feels[std::size_t(i)]=true;
        if (!pattern && can(s,3,0,{},false) && finds(3,0,9.5-(release ? 2 : 0))) pattern=true;
        if (pitch<=0 && can(s,4,0,{},false) && finds(4,0,10.5)) pitch=s.pitch=5*c.fineM;
        // What draws small helps to make what draws smaller: twice as small in five years where billions have their hands free, as on the Earth after 1960. No smaller than a dozen atoms.
        else if (pitch>0 && (gates[int(Gate::Grain)] || gates[int(Gate::Shine)] || gates[int(Gate::Tremor)])) pitch=s.pitch=std::max(5e-9,pitch*dmath::exp(-.13*dt*std::min(1.,std::sqrt(t.state.people/4e9)*std::min(t.spare,10.)/10)));
        if (!waves && can(s,5,0,{},false) && finds(5,0,10.5)) waves=true;
        // Gates. What leads their force is about them every day, and is thought of first.
        int had=0; for (bool q:gates) had+=q; static constexpr std::array<int,kGates> led{int(ph::Form::Motion),int(ph::Form::Pressure),int(ph::Form::Current),int(ph::Form::Current),int(ph::Form::Light),int(ph::Form::Sound),int(ph::Form::Sap)}; Year q; q.year=c.year;
        for (int i=0;i<kGates;++i) { const auto k=cell(s,Gate(i)); if (!k.there) continue; if (!gates[std::size_t(i)]) { const bool near=t.net && (int(t.led.carrier)==led[std::size_t(i)] || (Gate(i)==Gate::Jet && t.led.carrier==ph::Form::Gas)); if (!finds(1,i,(had ? 9.8 : 11.5)+(i==int(Gate::Void) || i==int(Gate::Grain) ? 1 : 0)+(near || i==0 ? 0 : 1.5)-(law ? 1 : 0)-(release && i==0 ? 1.5 : 0))) continue; gates[std::size_t(i)]=true; }
            // Of those they have the one that does most for a watt and a day of work in a thing that carries it along.
            const auto r=reckoner(k,.3*t.hand,10); if (!q.cell.there || r.steps>q.stepsAboard) { q.cell=k; q.stepsAboard=r.steps; } }
        // The quickest gate, for clocks; and the machine of a town: a five-thousandth of what it can spare, a two-thousandth of its force.
        Cell quick; for (int i=0;i<kGates;++i) if (gates[std::size_t(i)]) { const auto k=cell(s,Gate(i)); if (!k.there) continue; if (!quick.there || k.second<quick.second) quick=k; const auto r=reckoner(k,2e-4*t.state.heads*t.spare*t.patience,5e-4*t.state.heads*t.state.watts); if (r.steps>q.stepsTown) { q.stepsTown=r.steps; q.stepJ=r.watts/r.steps; q.ruled=r.cells>=5000; } }
        for (int i=0;i<kPulls;++i) { const auto k=clock(s,Pull(i),quick); if (!k.there) continue; if (!pulls[std::size_t(i)]) { static constexpr std::array<double,kPulls> bits{1,5,4.5,10,12.5,12.5,10,9.5}; const bool teeth=i>=int(Pull::Shove) && i<=int(Pull::Bend); if (!finds(0,i,bits[std::size_t(i)]+(teeth && release ? -3 : 0)-(c.knows(Tie::Mass) && i>=int(Pull::Weight) ? 1 : 0))) continue; pulls[std::size_t(i)]=true; if (teeth) release=true; }      // a tooth let go at every swing: found once, it serves them all
            Clock a=k; if (Pull(i)==Pull::Flow && feels[int(Sense::Level)]) a.stray=.008+3*s.fine; if (!q.clock.there || a.stray<q.clock.stray) q.clock=a; if (a.carried && (!q.carried.there || a.stray<q.carried.stray)) q.carried=a; }
        const double day=t.state.ground.dayHours*3600; q.strayDay=q.clock.there ? q.clock.stray*day : 0; q.strayCarried=q.carried.there ? q.carried.stray*day*(q.carried.pull==Pull::Atom ? 1 : 2) : 0; if (q.carried.there) q.placeKm=std::min(q.strayCarried*30/day*2*kPi*t.state.ground.radius/1000,kPi*t.state.ground.radius/1000);      // a ship rolls and grows warm and cold
        // To see how far off a thing is and to move it by that: then a tool is as true as what it is measured with, and not as its guides.
        q.measureM=waves ? 2.5e-8 : c.fineM*.3; trueM=std::min(trueM,c.fineM); if (waves && q.stepsAboard>=100) trueM=std::min(trueM,std::max({3*q.measureM,reach::fineOf(t.craft())*.3,trueM*dmath::exp(-dt/20)})); q.trueM=trueM; q.feels=feels; q.pattern=pattern;
        // What is left for hands, as fast as old things wear out and new ones take their place: forty years. Only what is not driven by their own body can mind itself; and a mind must cost less than the hands it saves.
        const auto mind=[&](double watts) { double best=0; for (int i=0;i<kGates;++i) if (gates[std::size_t(i)]) best=std::max(best,reckoner(cell(s,Gate(i)),.3*t.hand*t.patience,watts).steps); return best; }; const double wit=mind(100); double sum=0, hours=0, makers=0, wm=0;
        for (int n=0;n<kNeeds;++n) { const auto k=std::size_t(n); const auto& m=kMind[k]; const std::size_t by=n==int(Need::True) ? std::size_t(Need::Shape) : k; const bool driven=c.by[k].row[0]>=0 && c.by[by].row[0]>=0 && c.by[by].from>=From::Town;      // what guides a tool has no force of its own: it is moved by what drives the shaping
            double takes=0; if (driven) { bool felt=wit>=100; for (int i=0;i<kSenses;++i) felt=felt || (feels[std::size_t(i)] && (m.feels>>i&1)); takes=(felt ? .9*m.hold : 0)+(wit>=100 ? .95 : pattern ? .7 : 0)*m.repeat+.97*m.look*enough(wit,m.places*m.often*m.cases); }
            left[k]+=(1-takes-left[k])*(1-dmath::exp(-dt/40)); q.left[k]=left[k]; const double w=std::max(devise::kWant[k].want*c.hours[k],0.); if (n!=int(Need::True) && n!=int(Need::Press) && std::isfinite(w)) { sum+=w*q.left[k]; hours+=w; } if (n==int(Need::Shape) || n==int(Need::Pierce) || n==int(Need::True) || n==int(Need::Raise) || n==int(Need::Press)) { makers+=q.left[k]; ++wm; } }
        q.all=hours>0 ? sum/hours : 1; q.makers=makers/std::max(wm,1.); o.years.push_back(q); }
    return o;
}
/// For Choice.h: the level of reckoning on the scale of Reach.h that what they carry aboard stands for, and never less than a head with a board.
inline double level(const Year& y) { return dmath::log(std::max(y.stepsAboard,y.headSteps)/.1)/1.386294361; }
} // namespace aiverse::genesis::automat
