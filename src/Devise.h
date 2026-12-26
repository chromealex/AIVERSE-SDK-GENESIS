#pragma once
// GENESIS, devices out of mechanics alone. Nothing here is a tool or a machine, and none is named: there are ways one body can move along another, and ways force
// goes from one to the next, and a people that tries.
//
// Geometry: two bodies can keep touching all over and still move only if the face between them slides on itself. That leaves a turn, a shift and a screw (Pair).
// Physics: force goes over because a body keeps its shape, a line its length, a contact does not slip, a liquid keeps its volume, a mass its motion (Tie).
// A device is a row of up to three such joints between who pushes and what is worked. How much each multiplies force, what it loses and how truly it must be made
// follows from that. All rows are weighed against every need; none is given beforehand.
//
// Finding: people try. A row takes as many trials as it has bits: what nobody has used yet is dear, what is in daily use is a word of their speech and cheap, and so one
// find opens those that are made of it. The laws hold from the first day; a people knows one when it has lived with it long enough and measures well enough, and then
// it reckons proportions in place of trying them. How truly they work comes out of the devices themselves: a guided edge makes truer guides.
//
//   goods::Years years(home,story,seed); const auto life=devise::unfold(years,body);      // home, story: lived with phenomena::with()
//   const auto can=life.at(500);                       // hours for a cubic metre of ground, a ton a metre up, ...; how true, how hard; by what
//
// No engine, no pictures, no files; chance only from the seed. Estimates: docs/devise.md.
#include "Carriage.h"

#include <map>

namespace aiverse::genesis::devise {
using goods::Frame; using goods::Make; using goods::Then; using nation::Said; namespace ph=phenomena;

enum class Pair : std::uint8_t { Turn, Shift, Screw }; inline constexpr int kPairs=3;
inline constexpr std::array<Said,kPairs> kPairSaid{{{"поворот","a turn"},{"сдвиг","a shift"},{"винт","a screw"}}};
enum class Tie : std::uint8_t { Shape, Line, Roll, Fluid, Mass }; inline constexpr int kTies=5;
inline constexpr std::array<Said,kTies> kTieSaid{{{"жёсткое тело","a stiff body"},{"нить","a line"},{"качение","rolling"},{"жидкость или газ","a liquid or a gas"},{"разгон","a mass set going"}}};
/// The law that holds for each tie, and how small an error of measure shows it.
inline constexpr std::array<Said,kTies> kLawSaid{{{"сила на плечо одинакова с двух сторон","force times arm is the same on both sides"},{"что выиграно в силе, проиграно в пути","what is won in force is lost in way"},{"путь по кругу пропорционален его ширине","the way round goes with the width"},{"давление одинаково во все стороны","pressure is the same all ways"},{"работа копится в движении","work is stored in motion"}}};
inline constexpr std::array<double,kTies> kLawTrue{2e-4,1.5e-4,1e-4,3e-5,1.5e-5};
/// How a thing moves: to and fro, on and on in a line, round and round, as a flow, in blows.
enum class Move : std::uint8_t { Stroke, Run, Spin, Flow, Blow }; inline constexpr int kMoves=5;
enum class From : std::uint8_t { Limb, Walk, Beast, Town, Aboard }; inline constexpr int kFroms=5;
inline constexpr std::array<Said,kFroms> kFromSaid{{{"свои руки","their own limbs"},{"свой шаг","their own walk"},{"животное","a beast"},{"сила города","the force of the town"},{"запас силы с собой","a store of force aboard"}}};

/// What a joint does to motion. most: how many times it can multiply force; keep: share of work that comes through; fine: m, how truly it has to be made.
struct Joint { Pair pair=Pair::Turn; Tie tie=Tie::Shape; Move in=Move::Stroke, out=Move::Stroke; double most=1, keep=1, fine=1e-2; };
/// All joints there can be, reasoned out: for every pair and tie the motions it can take and give.
inline const std::vector<Joint>& joints() {
    static const std::vector<Joint> all=[] { std::vector<Joint> o; const double rub=.2;       // greased wood on wood, about
        for (int p=0;p<kPairs;++p) for (int t=0;t<kTies;++t) for (int a=0;a<kMoves;++a) for (int b=0;b<kMoves;++b) { const Pair P=Pair(p); const Tie T=Tie(t); const Move A=Move(a), B=Move(b); if (A==Move::Blow) continue; Joint j{P,T,A,B};
            const bool line=A==Move::Stroke || A==Move::Run; bool can=false;
            switch (T) {
                case Tie::Shape: can=(P==Pair::Turn && (A==Move::Stroke || A==Move::Spin) && (B==Move::Stroke || B==Move::Spin) && !(A==Move::Spin && B==Move::Spin)) || (P==Pair::Shift && A==B && line) || (P==Pair::Screw && A==Move::Spin && B==Move::Stroke);
                    j.most=P==Pair::Turn ? (A==B ? 10 : 4) : P==Pair::Shift ? 6 : 60; j.keep=P==Pair::Turn ? 1-rub*.1 : P==Pair::Shift ? 1/(1+rub*3) : 1/(1+rub*12); j.fine=P==Pair::Turn ? (A==B ? 2e-2 : 2e-3) : P==Pair::Shift ? 6e-3 : 1e-3; break;       // an arm, a slope, a slope wound round
                case Tie::Line: can=P==Pair::Turn && ((line && B==Move::Run) || (line && B==Move::Spin) || (A==Move::Spin && B==Move::Run)); j.most=A==Move::Spin ? 12 : B==Move::Spin ? .2 : 5; j.keep=A==Move::Run && B==Move::Run ? .75 : .88; j.fine=6e-3; break;       // wound on what turns, or laid over it more than once
                case Tie::Roll: can=(P==Pair::Turn && ((A==Move::Spin && (B==Move::Spin || B==Move::Run)) || (A==Move::Run && (B==Move::Run || B==Move::Spin)))) || (P==Pair::Shift && A==B && line) || (P==Pair::Screw && A==Move::Spin && B==Move::Stroke); j.most=P==Pair::Turn ? (A==Move::Spin && B==Move::Spin ? 8 : 1) : P==Pair::Screw ? 80 : 1; j.keep=P==Pair::Turn ? .9 : P==Pair::Shift ? .97 : .85; j.fine=P==Pair::Turn ? (A==Move::Spin && B==Move::Spin ? 2e-3 : 5e-3) : P==Pair::Shift ? 1e-2 : 3e-5; break;
                case Tie::Fluid: can=(P==Pair::Shift && ((A==Move::Stroke && (B==Move::Flow || B==Move::Stroke)) || (A==Move::Flow && B==Move::Stroke))) || (P==Pair::Turn && ((A==Move::Spin && B==Move::Flow) || (A==Move::Flow && B==Move::Spin))) || (P==Pair::Screw && A==Move::Spin && B==Move::Flow); j.most=P==Pair::Shift ? 200 : 2; j.keep=P==Pair::Shift ? .85 : .6; j.fine=P==Pair::Shift ? (A==Move::Stroke && B==Move::Flow ? 1.5e-3 : 2e-4) : 4e-3; break;      // what leaks goes with the cube of the gap
                case Tie::Mass: can=(P==Pair::Turn && ((A==Move::Stroke && B==Move::Blow) || (A==Move::Spin && B==Move::Spin) || (A==Move::Stroke && B==Move::Spin))) || (P==Pair::Shift && line && B==Move::Blow); j.most=B==Move::Blow ? 25 : 1; j.keep=B==Move::Blow ? .6 : .93; j.fine=B==Move::Blow ? 1e-2 : 4e-3; break; }
            if (can) o.push_back(j); }
        return o; }(); return all;
}

/// What life asks for, in measures of physics. force: N it takes at least; joule: for a unit; bare: share of the work of bare hands that does any good; want: units a year for one of them; hard: Pa of what is worked.
enum class Need : std::uint8_t { Ground, Rock, Raise, Carry, Water, Shape, Crush, Twist, Pierce, Press, Air, True }; inline constexpr int kNeeds=12;
struct Want { Said name, unit; double force, joule, bare, want, hard; };
// GIVEN(needs): what life asks of a device, eleven works and one of making true, with how much of each a year holds; to come out of the needs of the houses, fields and roads themselves.
inline constexpr std::array<Want,kNeeds> kWant{{
    {{"рыть землю","to dig ground"},{"м³","m3"},350,2.8e5,.25,.6,1e6},{{"ломать скалу","to break rock"},{"м³","m3"},6000,2.5e7,.12,.03,1.5e8},{{"поднимать тяжёлое","to raise what is heavy"},{"т на 10 м","t by 10 m"},9807,9.8e4,.10,.15,0},{{"везти по земле","to carry over ground"},{"т·км","t km"},3900,3.9e6,.80,4,0},{{"поднимать воду","to raise water"},{"м³ на 3 м","m3 by 3 m"},100,2.94e4,.12,6,0},
    {{"тесать твёрдое","to shape what is hard"},{"кг","kg"},2500,1e6,.05,.4,2.5e9},{{"дробить и растирать","to crush and rub"},{"кг","kg"},300,1e5,.35,180,1e8},{{"скручивать волокно","to twist fibre"},{"кг","kg"},2,4e4,.0015,.3,0},{{"сверлить","to pierce"},{"отверстие","hole"},400,1e5,.03,1,2.5e9},{{"сжимать","to press"},{"кг","kg"},2e5,1e4,0,2,0},{{"гнать воздух","to drive air"},{"100 м³","100 m3"},40,1e5,.02,3,0},{{"делать ровно и точно","to make it true"},{"год","year"},300,0,0,0,2.5e9}}};

/// Whether a place asks for that work at all: where there is no ground nobody digs or drives over it, in water nobody raises water, and nothing burns that wants air.
inline bool asked(Need n, const nation::Ground& g) { const bool bare=g.abode==nation::Abode::Clouds, roof=g.abode==nation::Abode::Roof; if ((bare || roof) && (n==Need::Ground || n==Need::Carry)) return false; if (bare && n==Need::Rock) return false; return !(g.under && (n==Need::Water || n==Need::Air)); }

/// One device: the row of joints by number in joints(), who pushes, what the edge is of.
struct Device { Need need=Need::Ground; From from=From::Limb; std::array<std::int8_t,3> row{-1,-1,-1}; double hours=0, gain=1, keep=1, watts=0, kg=0, cost=0, net=0, crew=1, makes=0; Make edge=Make::Flint, frame=Make::Timber; double edgePa=0; int id() const { return int(need)+16*(int(from)+8*((row[0]+1)+64*((row[1]+1)+64*(row[2]+1)))); } };      // hours: of theirs for a unit; makes: m, how true what comes out of it is
inline std::string told(const Device& d, bool ru) {
    const auto say=[&](Said s) { return std::string(ru ? s.ru : s.en); }; std::string o=say(kFromSaid[std::size_t(d.from)]); static constexpr std::array<Said,kMoves> kGives{{{"толчки","strokes"},{"ход по прямой","a run"},{"вращение","spin"},{"поток","a flow"},{"удары","blows"}}};
    for (const int k:d.row) if (k>=0) { const auto& j=joints()[std::size_t(k)]; o+=(ru ? " → " : " > ")+say(kPairSaid[std::size_t(j.pair)])+", "+say(kTieSaid[std::size_t(j.tie)])+": "+say(kGives[std::size_t(j.out)]); } return o;
}

/// What they can do in a year, for whoever builds, digs, waters or carries. hours: of one of them for a unit of each need (kWant); by: with what.
struct Can {
    double year=0, fineM=3e-3, hardPa=0, hotK=0, liftKg=0, pushN=0, watts=0; std::array<double,kNeeds> hours{}, bare{}; std::array<Device,kNeeds> by{}; std::array<std::array<Device,kFroms>,kNeeds> each{}; std::array<bool,kTies> laws{}; std::array<bool,kPairs*kTies> uses{};      // fineM: how truly they repeat a shape; hardPa: the hardest edge; hotK: heat they reach; liftKg: heaviest single piece they can raise; pushN: greatest force; each: the best found for every one who can push, whether or not it leads; hours 0 where there is none
    double of(Need n) const { return hours[std::size_t(n)]; } bool has(Pair p, Tie t) const { return uses[std::size_t(p)*kTies+std::size_t(t)]; } bool knows(Tie t) const { return laws[std::size_t(t)]; }
};
struct Find { double year=0; Device by, old; int fresh=0; };      // fresh: joints nobody had used before
struct Life { std::vector<Can> years; std::vector<Find> finds; std::vector<std::pair<double,int>> laws; Can at(double year) const { Can o; if (!years.empty()) o=years.front(); for (const auto& c:years) if (c.year<=year) o=c; return o; } };

namespace detail {
using goods::detail::pow; // GIVEN(trials): kTrials is set on the Earth by when it spins, rolls and winds a screw; the bits of a row by estimate.
inline constexpr double kHours=3000, kTrials=6e4;      // kTrials: how many trials a find of no bits takes. People grow faster than what they hear of one another, so trials go with the root of their number
/// Every row of up to three joints whose motions fit one another, for a first motion.
inline const std::vector<std::array<std::int8_t,3>>& rows(Move in) {
    static const std::array<std::vector<std::array<std::int8_t,3>>,kMoves> all=[] { std::array<std::vector<std::array<std::int8_t,3>>,kMoves> o; const auto& J=joints(); const int n=int(J.size()); for (int m=0;m<kMoves;++m) { auto& r=o[std::size_t(m)]; r.push_back({-1,-1,-1}); for (int a=0;a<n;++a) { if (int(J[std::size_t(a)].in)!=m) continue; r.push_back({std::int8_t(a),-1,-1}); for (int b=0;b<n;++b) { if (J[std::size_t(b)].in!=J[std::size_t(a)].out) continue; r.push_back({std::int8_t(a),std::int8_t(b),-1}); for (int c=0;c<n;++c) if (J[std::size_t(c)].in==J[std::size_t(b)].out) r.push_back({std::int8_t(a),std::int8_t(b),std::int8_t(c)}); } } } return o; }(); return all[std::size_t(in)];
}
/// What is the same for all rows of one source and need in one year.
struct Scene {
    const Then& t; const Frame& f; bool pistons=false; double fine, G, hour, people; std::array<goods::Stuff,1> none{}; int edge[kNeeds]{}, frame=0; double frameWork=0, frameKg=0; carriage::detail::Aboard aboard; double pool=150, crowd=200, holds=1e-3; int firm=0; double body=75, art=0, limbs=1, grams=.006, swells=1, busy=1; std::array<bool,kNeeds> sought{}; std::array<double,64> keep{}, asks{};      // body: W; sought: works this place knows; art: what they know of living things; limbs: reach of their strength; grams: work of a joint; swells: how much more an engine gives; busy: how much more each has done; keep, asks: of every joint, as truly as they work now, 0: they cannot make it
    Scene(const Then& a, const Frame& b, double p, bool flows) : t(a), f(b), pistons(flows), fine(p), G(a.state.ground.gravityG), hour(a.hand/kHours), people(a.state.people) {
        for (int n=0;n<kNeeds;++n) sought[std::size_t(n)]=asked(Need(n),t.state.ground); body=75*pow(f.massKg/66,.75); art=t.state.art(ph::Art::Life); limbs=std::sqrt(f.massKg/66); grams=.006*pow(.82,t.craft()); swells=pow(1.3,std::max(t.craft()-7,0.)); busy=pow(t.hand,.6);
        { const auto& J=joints(); for (std::size_t k=0;k<J.size();++k) { const auto& j=J[k]; if (fine>j.fine*1.5) continue; const double loose=fine/j.fine; keep[k]=j.keep/(1+.3*(j.tie==Tie::Fluid ? loose*loose*loose : loose*loose)); asks[k]=1+std::sqrt(1e-3/std::max(j.fine,1e-5)); } }
        for (int n=0;n<kNeeds;++n) { edge[n]=-1; double w=1e30; for (int i=0;i<goods::kMakes;++i) { const auto& m=t.stuff[std::size_t(i)]; if (m.price<=0 || m.hard<kWant[std::size_t(n)].hard*1.3) continue; const double q=m.price*.5/pow(m.hard,.7)*(m.pa<6e7 ? 6 : 1); if (q<w) { w=q; edge[n]=i; } } }
        crowd=std::clamp(.5*7850*people/(a.state.landM2/1e6),12.,200.);      // hands that can come together for a day: half of those who live within two days of walking, fifty kilometres
        pool=std::clamp(std::sqrt(people)*.5,60.,2e4);      // who live near enough to share one
        // What a true thing is made of: how much a tenth of a metre of it swells, bends and creeps while it is worked.
        for (int i=0;i<goods::kMakes;++i) { const auto& m=t.stuff[std::size_t(i)]; if (m.price<=0 || m.hard<2.5e7 || m.price>.02) continue; const bool bends=!m.tight || i==int(Make::Timber) || m.alive; const double q=bends ? 6e-4 : i==int(Make::Bone) ? 2e-4 : i==int(Make::Earth) ? 1.5e-4 : 2e4/std::max(m.hard*2,1e8)*.1; if (q<holds) { holds=q; firm=i; } }
        double w=1e30; frame=-1; for (int i=0;i<goods::kMakes;++i) { const auto& m=t.stuff[std::size_t(i)]; const Make k=Make(i); if (m.price<=0 || m.pa<3e7 || m.hard<2.5e7 || k==Make::Flint || k==Make::Glass || k==Make::Earth || k==Make::Crystal || (k==Make::Living && t.state.art(ph::Art::Life)<4)) continue; const double kg=m.dense/m.pa, q=kg*m.price*(1/m.lasts+1/t.patience); if (q<w) { w=q; frame=i; frameKg=kg; frameWork=kg*m.price; } }
        aboard.no=weigh::No::Source; double best=1e30; if (pistons) for (const auto k:{carriage::Fuel::Burn,carriage::Fuel::Flesh,carriage::Fuel::HotStone,carriage::Fuel::Pressed,carriage::Fuel::Charge}) { const auto q=carriage::detail::aboard(t,f,k); if (q.no!=weigh::No::None) continue; const double c=q.price/8766*2000+q.kgWork/q.watt/12+.0001/q.joule*1e6; if (c<best) { best=c; aboard=q; } }
    }
};
/// Weighs one row. false: it cannot be, or does not pay.
inline bool weigh(const Scene& s, Device& d) {
    const auto n=std::size_t(d.need); const auto& w=kWant[n]; const auto& J=joints(); const auto& t=s.t; if (s.frame<0 || !s.sought[n]) return false; const double body=s.body;
    double f=0, W=0, crew=1, keep=0, srcKg=0, srcWork=0, pay=0; const bool far=d.need==Need::Ground || d.need==Need::Carry, crowd=d.need==Need::Raise || d.need==Need::Carry || d.need==Need::Press; Move m=Move::Stroke;
    switch (d.from) {
        case From::Limb: f=250*s.f.grip*s.limbs; W=body; break;
        case From::Walk: if (s.f.rooted) return false; f=300*s.limbs; W=body; m=Move::Run; break;
        case From::Beast: if (t.state.ground.grow<=.1 || s.f.wet || s.f.flies || s.art<2) return false; f=600/std::sqrt(s.G); W=450; crew=.5; keep=.03+.006*(t.hand-1); m=Move::Run; break;
        case From::Town: if (!t.net || !t.led.served[0] || far) return false; m=t.led.carrier==ph::Form::Pressure ? Move::Flow : Move::Spin; break;
        case From::Aboard: if (s.aboard.no!=weigh::No::None) return false; m=Move::Spin; break; }
    // Along the row: force won, work kept, how truly it is made, whether there are hands enough to make it.
    double gain=1, eff=1, joints_=0, trueM=1; bool guide=false, feed=false, round=false; Move at=m; Tie last=Tie::Shape; bool rolls=false; for (const int k:d.row) { if (k<0) break; const auto& j=J[std::size_t(k)]; if (j.in!=at) return false; if (s.keep[std::size_t(k)]<=0) return false; gain*=j.most; eff*=s.keep[std::size_t(k)]; joints_+=s.asks[std::size_t(k)]; at=j.out; last=j.tie; trueM=std::min(trueM,j.fine);
        guide|=j.pair!=Pair::Turn && j.tie!=Tie::Fluid && j.tie!=Tie::Mass; feed|=j.pair==Pair::Screw && j.tie!=Tie::Fluid; round|=j.pair==Pair::Turn && j.out==Move::Spin; rolls|=j.tie==Tie::Roll && j.out==Move::Run; }
    (void)last; double force=w.force, J1=w.joule, duty=at==Move::Stroke ? .45 : at==Move::Run ? .75 : at==Move::Spin ? .9 : at==Move::Flow ? .85 : .5; const bool none=d.row[0]<0;
    if (s.edge[n]<0 && w.hard>0) return false; if (w.hard>0) { d.edge=Make(s.edge[n]); d.edgePa=t.of(d.edge).hard; } d.frame=Make(s.frame);
    // What each need asks of the motion that arrives.
    switch (d.need) {
        case Need::Ground: if (at==Move::Flow) return false; if (at==Move::Spin || at==Move::Run) duty*=.7; J1*=std::sqrt(s.G); break;
        case Need::Rock: if (at==Move::Flow || at==Move::Run) return false; break;
        case Need::Raise: if (at!=Move::Run && at!=Move::Stroke) return false; if (at==Move::Stroke) duty*=.4; force*=s.G; J1*=s.G; break;      // to and fro lifts a little at a time and must be propped between
        case Need::Carry: { if (at!=Move::Run && at!=Move::Stroke) return false; const double mu=rolls ? .10 : .40; if (!rolls && at==Move::Stroke) return false; force=9807*s.G*mu*.5; J1=9.807e6*s.G*mu; break; }
        case Need::Water: force=60*s.G; J1*=s.G; if (at==Move::Blow) return false; break;
        case Need::Shape: if (at==Move::Flow) return false; break;
        case Need::Crush: if (at==Move::Flow) return false; if (at==Move::Blow) duty*=.8; break;
        case Need::Twist: if (at!=Move::Spin) return false; break;
        case Need::Pierce: if (at==Move::Flow || at==Move::Run) return false; if (at==Move::Stroke) duty*=.15; if (at==Move::Blow) duty*=.3; break;       // only what turns goes on into a hole
        case Need::Press: if (none || at==Move::Flow || at==Move::Run) return false; break;
        case Need::Air: if (!none && at!=Move::Flow) return false; break;
        case Need::True: if (none || (at!=Move::Spin && at!=Move::Stroke && at!=Move::Run)) return false; break; }
    if (d.need==Need::Twist) { double speed=2; for (const int k:d.row) if (k>=0) { const auto& j=J[std::size_t(k)]; speed*=j.tie==Tie::Mass ? 4 : j.tie==Tie::Line && j.out==Move::Spin ? 6 : j.tie==Tie::Roll && j.out==Move::Spin ? 5 : 1; } if (d.from!=From::Limb && d.from!=From::Walk) speed*=4; if (d.from==From::Walk) speed*=1.3; if (d.from==From::Beast) speed/=4; d.hours=8e6/(speed*3600)*(d.from==From::Limb || d.from==From::Walk ? 1 : .15); W=0; }
    double watts=0; if (d.from==From::Limb || d.from==From::Walk || d.from==From::Beast) { int c=1; const int most=crowd ? int(std::min(60.,s.crowd)) : 3; while (c<most && f*c*gain<force) ++c; if (f*c*gain<force) return false; crew*=c; watts=W*c; keep*=c; }
    else { const double needW=d.need==Need::Raise || d.need==Need::Carry || d.need==Need::Ground ? 4e4 : d.need==Need::Rock ? 2e4 : d.need==Need::Crush ? 5e3 : 1e3; watts=needW*s.swells; f=watts/2; if (f*gain<force) return false; crew=d.need==Need::True || d.need==Need::Shape ? .5 : 1; if (d.from==From::Aboard) { srcKg=watts*1.3/s.aboard.watt; srcWork=srcKg*s.aboard.kgWork; pay=s.aboard.price; } else pay=t.watt; }
    // Who presses must weigh enough, or the ground throws him off; a blow asks for no weight.
    const double pushed=std::min(f*(d.from==From::Limb || d.from==From::Walk ? crew : 1)*gain*eff,force*(d.from==From::Aboard ? 40 : 4)), hold=(d.need==Need::Ground || d.need==Need::Rock) && at!=Move::Blow ? pushed/(.5*9.807*s.G) : 0;
    double span=d.need==Need::Raise ? 8 : 1.5; const double kg=none ? 0 : 900*pushed*span*s.frameKg*.4+srcKg+3*joints_; d.kg=std::max(kg,d.from==From::Aboard ? hold : 0); if (d.need==Need::Ground && d.from!=From::Limb && !none && d.from==From::Aboard && !(rolls || d.kg<200)) { /* moved by its own weight on the ground: dear */ duty*=.6; }
    const double craft=s.grams; d.cost=none ? 0 : d.kg*t.of(d.frame).price*1.3+srcWork+joints_*craft*(1+d.kg/500)+(w.hard>0 ? 1.5*t.of(d.edge).price : 0); d.gain=gain; d.keep=eff; d.watts=watts; d.crew=crew;
    const double year=d.cost*(1/std::clamp(t.of(d.frame).lasts,2.,20.)+1/t.patience)+keep;
    if (d.need==Need::True) { const double free=.4*3e-3/(1+t.craft()), part=.6*s.fine, by=s.holds+(feed ? .03*s.fine+3e-7 : guide ? .25*free : .5*free); d.makes=part*(guide || round ? 1 : 3)+by; if (d.makes>=s.fine*.97) return false; d.hours=0; d.net=.03*t.hand*dmath::log(s.fine/d.makes)-year*.1; return d.net>0; }
    if (d.need!=Need::Twist) { const double use=none ? w.bare*(d.need==Need::Water || crowd ? 1 : 1) : eff*duty*(d.from==From::Aboard && d.need==Need::Ground ? .3 : d.need==Need::Raise ? .5 : .8); d.hours=J1/(watts*use)/3600*crew; if (none) d.hours=(d.need==Need::Carry ? 9.807e6*.4*s.G : J1)/(body*w.bare)/3600; }
    // A device serves all who live near it: a year has three thousand hours, and a town has so much to do.
    const double units=w.want*s.busy*s.pool, trips=std::min(units,kHours*crew/std::max(d.hours,1e-9)); d.net=0; d.cost=std::max(d.cost,0.); d.hours+=(year/s.hour+watts*pay/8766/s.hour*0)/std::max(trips,1.); if (pay>0) d.hours+=(d.need==Need::Twist ? 2000 : J1/std::max(eff,.05))/3.156e7*pay/s.hour; d.hours+=trips<units && d.from==From::Limb ? 0 : 0; return true;
}
} // namespace detail

/// Lives through the years of a story. body: whose hands. to: the last year.
inline Life unfold(const goods::Years& y, const Frame& f, double from=-10000, double to=3000, double step=25) {
    using namespace detail; Life o; std::array<bool,kPairs*kTies> used{}; std::array<bool,64> seen{}; std::array<bool,kPairs> pairKnown{}; std::array<bool,kTies> tieKnown{}; std::map<int,bool> pairs; std::array<bool,kFroms> pushed{true,true,false,false,false}; std::array<double,kTies> lived{}; std::array<bool,kTies> law{}; std::array<Device,kNeeds> now{}; std::array<std::array<Device,kFroms>,kNeeds> each{}; double fine=3e-3; const auto& J=joints();
    // For every row of every source: how much it was tried, and for every need when luck lets it be found; for every count of half bits the odds of a trial.
    struct Try { double had=0, least=0; std::array<double,kNeeds> luck{}; }; std::array<std::array<std::vector<Try>,kMoves>,kFroms> tried; std::array<double,80> odds{}; for (std::size_t i=0;i<odds.size();++i) odds[i]=pow(2.,-.5*double(i));
    const auto word=[&](int k) { const auto& j=J[std::size_t(k)]; return std::size_t(j.pair)*kTies+std::size_t(j.tie); };
    for (double year=from;year<=to;year+=step) { const Then t=y.at(year); fine=std::min(fine,3e-3/(1+t.craft()*.5)); const Scene s(t,f,fine,(used[std::size_t(Pair::Shift)*kTies+std::size_t(Tie::Fluid)] || used[std::size_t(Pair::Turn)*kTies+std::size_t(Tie::Fluid)]) && fine<=3e-4); Can c; c.year=year;      // what swells drives nothing unless it is held in something that moves and does not leak
        const double trials=std::sqrt(t.state.people)*std::min(t.spare,3.)*t.asks*step; std::array<Device,kNeeds> best=now; std::array<double,kNeeds> was{};
        for (int n=0;n<kNeeds;++n) { const auto k=std::size_t(n); Device bare; bare.need=Need(n); if (Need(n)!=Need::True) { if (Need(n)==Need::Press) bare.hours=1e9; else if (!detail::weigh(s,bare)) bare.hours=Need(n)==Need::Twist ? 8e6/(2*3600.) : kWant[k].joule/(75*kWant[k].bare*.3)/3600; c.bare[k]=bare.hours; Device held=now[k]; if (held.row[0]<0 || !detail::weigh(s,held)) held=bare; was[k]=held.hours; best[k]=held; } else { was[k]=fine; best[k]=now[k]; } }
        for (int src=0;src<kFroms;++src) { const Move m=src==0 ? Move::Stroke : src<=2 ? Move::Run : src==3 && t.led.carrier==ph::Form::Pressure ? Move::Flow : Move::Spin; const auto& all=rows(m); auto& tries=tried[std::size_t(src)][std::size_t(m)]; if (tries.empty()) tries.resize(all.size()); for (std::size_t at=0;at<all.size();++at) { const auto& r=all[at]; if (r[0]<0) continue;
                double bits=pushed[std::size_t(src)] ? 0 : 3; for (int i=0;i<3 && r[std::size_t(i)]>=0;++i) { const int k=r[std::size_t(i)]; if (i && pairs.count(r[std::size_t(i-1)]*64+k)) continue; const auto& j=J[std::size_t(k)]; bits+=(seen[std::size_t(k)] ? 1.5 : 3+(pairKnown[std::size_t(j.pair)] ? 0 : 2)+(tieKnown[std::size_t(j.tie)] ? 0 : 2))+(law[std::size_t(j.tie)] ? 0 : 2); }
                const double hazard=trials*odds[std::size_t(bits*2)]/kTrials; if (hazard<1e-4) continue;
                auto& had=tries[at]; if (had.had<=0) { had.least=1e300; for (int n=0;n<kNeeds;++n) { Device d; d.need=Need(n); d.from=From(src); d.row=r; const double luck=-dmath::log(std::max(metals::detail::chance(y.seed,std::uint64_t(d.id())+7000),1e-6)); had.luck[std::size_t(n)]=luck; had.least=std::min(had.least,luck); } } had.had+=hazard; if (had.had<had.least) continue;
                for (int n=0;n<kNeeds;++n) { if (had.had<had.luck[std::size_t(n)]) continue; Device d; d.need=Need(n); d.from=From(src); d.row=r; if (!detail::weigh(s,d)) continue; { auto& e=each[std::size_t(n)][std::size_t(src)]; if (Need(n)!=Need::True && (e.row[0]<0 || d.hours<e.hours*.9)) e=d; } auto& b=best[std::size_t(n)];
                    if (Need(n)==Need::True) { if (b.row[0]<0 || d.makes<b.makes*.9 || b.makes<=0) b=d; } else if (d.hours<was[std::size_t(n)]*.85 && (b.hours>d.hours)) b=d; } } }
        // What does no good is left out sooner or later: a joint fewer costs no trials.
        const auto plain=[&](Device& d) { for (bool less=true;less && d.row[1]>=0;) { less=false; for (int i=0;i<3 && d.row[std::size_t(i)]>=0 && !less;++i) { Device q=d; q.row={-1,-1,-1}; int m=0; for (int j=0;j<3;++j) if (j!=i && d.row[std::size_t(j)]>=0) q.row[std::size_t(m++)]=d.row[std::size_t(j)]; if (detail::weigh(s,q) && (d.need==Need::True ? q.makes<=d.makes*1.03 : q.hours<=d.hours*1.04)) { d=q; less=true; } } } };
        for (int n=0;n<kNeeds;++n) { const auto k=std::size_t(n); for (auto& e:each[k]) if (e.row[0]>=0) { if (detail::weigh(s,e)) plain(e); else e=Device{}; } auto& b=best[k]; if (b.row[0]>=0 && b.id()!=now[k].id()) plain(b); if (b.row[0]>=0 && b.id()!=now[k].id()) { Find q; q.year=year; q.by=b; q.old=now[k]; pushed[std::size_t(b.from)]=true; for (int i=0;i<3 && b.row[std::size_t(i)]>=0;++i) { const int j=b.row[std::size_t(i)]; if (!seen[std::size_t(j)]) { seen[std::size_t(j)]=true; ++q.fresh; } used[word(j)]=true; pairKnown[std::size_t(J[std::size_t(j)].pair)]=true; tieKnown[std::size_t(J[std::size_t(j)].tie)]=true; if (i) pairs[b.row[std::size_t(i-1)]*64+j]=true; } o.finds.push_back(q); } now[k]=b; for (const int j:b.row) if (j>=0) lived[std::size_t(J[std::size_t(j)].tie)]+=step/3; }
        // A law is seen by those who have lived with it for some centuries and measure finely enough.
        for (int i=0;i<kTies;++i) { const auto k=std::size_t(i); if (!law[k] && lived[k]>=1500 && fine<=kLawTrue[k]) { law[k]=true; o.laws.push_back({year,i}); } }
        { Device d=now[std::size_t(Need::True)]; if (d.row[0]>=0 && detail::weigh(s,d)) fine=std::max(d.makes,fine*pow(.95,step/25)); }
        c.fineM=fine; c.laws=law; c.uses=used; c.each=each; for (int n=0;n<kNeeds;++n) { const auto k=std::size_t(n); c.hours[k]=now[k].hours; c.by[k]=now[k]; if (now[k].row[0]>=0) { c.watts=std::max(c.watts,now[k].watts); c.pushN=std::max(c.pushN,std::min(now[k].gain*now[k].keep*(now[k].from==From::Limb ? 250*now[k].crew : now[k].watts/2),1e8)); } }
        for (const auto& m:t.stuff) if (m.price>0) c.hardPa=std::max(c.hardPa,m.hard); c.hotK=ph::detail::Shop(t.state).hotK;
        // The heaviest piece: all who can come together, two hundred at most, with what raises things, or up a slope of earth with their hands alone; an engine goes as slowly as it has to.
        { const auto& r=now[std::size_t(Need::Raise)]; const double hands=s.crowd*250*std::sqrt(f.massKg/66)*f.grip; c.liftKg=hands/(9.807*s.G*.5); if (r.row[0]>=0) c.liftKg=std::max(c.liftKg,r.from==From::Limb || r.from==From::Walk || r.from==From::Beast ? hands*r.gain*r.keep/(9.807*s.G)*.25 : r.watts*r.keep/(9.807*s.G*.05)); double pa=0; for (const auto& m:t.stuff) if (m.price>0) pa=std::max(pa,m.pa); c.liftKg=std::min(c.liftKg,pa/5*.05/(9.807*s.G)); }
        o.years.push_back(c); }
    return o;
}

/// The same in plain numbers for whoever builds, digs or waters; 0: they have nothing for it.
struct Numbers {
    double hotK=0, heatHoursMJ=0;                      // heat they can hold in a closed place; work for a megajoule of it
    double soil=1, rock=1;                             // how many times faster than with a stick they dig, a device paid for
    double cutPa=0, fineM=0, sheetM=0;                 // the hardest edge; how truly they repeat a shape; the widest clear flat sheet, m
    double liftKg=0, liftM=0, liftHoursJ=0, ropePa=0;  // the heaviest piece, how high, work for a joule of raising, what the best line bears
    double carryKg=0, carryHoursTkm=0, waterHoursJ=0;  // what one goes with at once, work for a ton a kilometre, for a joule of raising water
    double lumenW=0, coolHoursMJ=0;                    // light for a watt; work for a megajoule of heat driven out
};
inline Numbers numbers(const Can& c, const Then& t, const Frame& f) {
    using detail::pow; Numbers n; const auto& g=t.state.ground; const auto h=[&](Need k) { return c.of(k); }; const auto ratio=[&](Need k) { const auto i=std::size_t(k); return c.hours[i]>0 ? std::max(1.,c.bare[i]/c.hours[i]) : 1; }; const double hour=t.hand/detail::kHours; const auto& air=c.by[std::size_t(Need::Air)]; const bool sun=t.knows(ph::Turn::Mirror) || t.knows(ph::Turn::Drop);
    n.hotK=f.wet ? 0 : air.row[0]>=0 || sun ? c.hotK : std::min(c.hotK,1350.);      // a fire nobody blows into stays below the heat that melts copper
    if (n.hotK>0) { n.heatHoursMJ=g.fuel>.03 && g.lights ? .05/g.fuel/std::max(1.,std::sqrt(t.hand)) : 1e9; if (t.net) n.heatHoursMJ=std::min(n.heatHoursMJ,t.watt*1e6/3.156e7/hour); if (n.heatHoursMJ>1e8) n.hotK=0; }
    n.soil=ratio(Need::Ground); n.rock=ratio(Need::Rock); n.cutPa=c.hardPa; n.fineM=c.fineM; if (n.hotK>=1300 && t.of(Make::Glass).price>0) n.sheetM=std::min(6.,.15*pow(3e-3/c.fineM,.45));
    for (int i=0;i<goods::kMakes;++i) { const auto& m=t.stuff[std::size_t(i)]; const Make k=Make(i); if (m.price>0 && (k==Make::Reed || k==Make::Hide || k==Make::Thread || k==Make::Carbon || k==Make::Iron)) n.ropePa=std::max(n.ropePa,m.pa); }
    const auto& up=c.by[std::size_t(Need::Raise)]; const auto& m=t.of(up.frame); n.liftKg=c.liftKg; n.liftM=up.row[0]>=0 ? std::min(800.,.05*m.pa/5/(std::max(m.dense,1.)*9.807*g.gravityG)*pow(1e-3/std::min(c.fineM,1e-3),.3)) : 0; n.liftHoursJ=h(Need::Raise)/(9.807e4*g.gravityG); n.waterHoursJ=h(Need::Water)/(2.94e4*g.gravityG);
    const auto& go=c.by[std::size_t(Need::Carry)]; n.carryHoursTkm=h(Need::Carry); n.carryKg=go.row[0]<0 ? f.loadKg : go.watts*go.keep/(9.807*g.gravityG*.05*(go.from==From::Aboard ? 5 : 1));
    if (t.net) { n.lumenW=t.knows(ph::Turn::Seam) && t.craft()>=8.5 ? 100 : n.hotK>=2600 ? 14 : t.led.carrier==ph::Form::Light ? 80 : 0; const bool pump=(c.has(Pair::Shift,Tie::Fluid) || c.has(Pair::Turn,Tie::Fluid)) && c.fineM<=2e-5; if (pump) n.coolHoursMJ=t.watt*1e6/3.156e7/hour/3; }
    else if (g.lights && !f.wet && g.fuel>.03) n.lumenW=.3;
    return n;
}
} // namespace aiverse::genesis::devise
