#pragma once
// GENESIS, ways off a planet that a people finds by itself. There is no list of ways. A road is put together of parts: what holds the load while it gathers height and speed
// (Hold), what drives it there (Run), at what height and speed that part lets go, and what gives the rest (a gas thrown back, by one of the fuels of Fuels.h or heated from
// elsewhere, or nothing when nothing is lacking). All that fit together are gone through. Pace, losses, taper and masses come out of the planet; work comes out of mass and fineness.
//
//   auto ways=upways::ways(home,seed);       // ask it with a weigh::Purse: every road there could be on that planet, with what each asks to know
//   const auto all=upways::roads(home,seed,purse);      // the same with height, pace, loads: for a page
//
// What physics forbids comes with its reason and is not dropped. option.cost, .joule and .kg are for the whole road: what is built once, and what it lifts within half their patience.
// Weights of machines are estimates, good to a factor of some (docs/upways.md). No engine, no files, no chance; the same on every machine.
#include "Choice.h"
#include "Fuels.h"
#include "Reach.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace aiverse::genesis::upways {
using nation::Said; using weigh::Skill; using weigh::Stuff; using weigh::No; using weigh::kSkills; using weigh::kStuffs; using weigh::kMatter;

using choice::Way; using Ways=choice::Ways;

// GIVEN(upways-parts): seven ways to hold a load and five to drive it; to come out of the phenomena they have met.
/// What holds a load that is not yet in orbit: nothing but its own push; the ground of a mountain; air, lighter or faster than it; a column that is pressed; a stream that is bent; a weight beyond the height at which it stands over one place.
enum class Hold : std::uint8_t { Nothing, Slope, Float, Wing, Column, Stream, Weight }; inline constexpr int kHolds=7;
/// What drives it while it is held: nothing, a field along a road, gas shut in behind it, a climb by grip, air that is met on the way, heated and thrown back.
enum class Run : std::uint8_t { Nothing, Field, Tube, Climb, Breath }; inline constexpr int kRuns=5;
/// What gives the rest: 0 nothing, then the six unions of Fuels.h, then water and hydrogen heated by a beam from the ground, then both heated by splitting nuclei.
inline constexpr int kRests=11;

/// One road worked out. handM, handV: where the first part lets go; rest: pace still to be given, m/s; exhaust: m/s; stages; share: of what leaves the ground or the first part, that arrives; lengthM: of the road; stuff: what most of it is made of.
struct Road {
    Way way; Hold hold=Hold::Nothing; Run run=Run::Nothing; int gives=0; Stuff stuff=Stuff::Iron; double handM=0, handV=0, rest=0, exhaust=0, share=0, lengthM=0, taper=0, startKg=0; int stages=0;
};

namespace detail {
using choice::detail::pow; using choice::detail::kG; using choice::detail::kYearS; constexpr double kPi=starswarm::kPi;
// What a thing asks to know is found on the scales of Reach.h from what the thing is: a hot wall, the truth of a shape, steps of reckoning, hours without a hand near.
// GIVEN(upways-work): years of bare hands for a kilogram: of a machine that flies, of one that stands and is fine, of plain heavy works; what goes up in one of the first years, kg: a hundred tonnes, as from the Earth. Whoever has nobody up there yet does not count on more, and a road that is dear to begin has to bear that.
constexpr double kFly=.25, kFineWork=.05, kPlain=.01, kYearKg=choice::detail::kFreightKg;

struct World {
    double g=9.8, R=6.4e6, mu=4e14, rho=1.2, P=1e5, H=8400, top=2e5, clear=1.1e5, vo=7800, turn=460, day=86400, bear=30, load=5000, hill=1.5e9, peak=5000, oxygen=210; bool uranium=false, coal=false; double grow=0; std::array<bool,kStuffs> lies{};
};
inline World worldOf(const choice::Home& h, std::uint64_t seed) {
    World w; const auto& q=h.ground; w.g=q.gravityG*kG; w.R=q.radius; w.mu=w.g*w.R*w.R; w.rho=std::max(q.air,1e-9); w.P=std::max(q.airPa,1e-3); w.H=w.P/(w.rho*w.g); w.oxygen=q.oxygenPermille;
    w.top=std::clamp(w.H*dmath::log(std::max(w.rho/1e-11,1.1)),2e4,.4*w.R); w.vo=std::sqrt(w.mu/(w.R+w.top)); const double thin=1e-6*std::min(1.,pow(8e3/w.vo,6)); w.clear=std::clamp(w.H*dmath::log(std::max(w.rho/thin,1.1)),1e4,w.top); /* so thin that a ship at the pace of the orbit is warmed no more than ours would be */ w.day=q.dayHours*3600; w.turn=2*kPi*w.R/w.day;
    // What a body bears when it is pressed down for minutes: a small one more, as an ant more than a horse. Five tonnes hold three of us with air and a way back.
    w.bear=30*pow(65/std::max(q.bodyKg,1.),1/3.); w.load=5000*std::max(q.bodyKg/65,.3); w.hill=h.au*starswarm::kAu*pow(w.mu/(3*h.sun.gm),1/3.); w.peak=5000*kG/w.g; w.coal=q.coal; w.grow=q.grow;      // rock flows under a mountain that is too high for its weight
    const auto lodes=nation::lode([&] { auto g=q; g.seed=seed; return g; }()); w.uranium=lodes[std::size_t(metals::Metal::Uranium)].lies;
    const bool iron=h.ironWork>=0 ? h.ironWork>0 : q.iron>.05, light=h.lightWork!=0; w.lies={true,q.grow>.05,q.grow>.0025,iron,true,light,q.grow>.0025}; return w;
}

/// A cost sheet that is filled part by part.
struct Bill { double work=0, joule=0, joules=0; std::array<double,kStuffs> kg{}; std::array<std::int8_t,kSkills> asks{}; No no=No::None;      // joule: once; joules: for a kilogram brought up
    void ask(Skill s, int l) { auto& a=asks[std::size_t(s)]; a=std::int8_t(std::max<int>(a,l)); }
    void deny(No n) { if (no==No::None) no=n; }
    void of(const World& w, Stuff s, double much, double workKg) { const auto& m=kMatter[int(s)]; if (!w.lies[std::size_t(s)]) deny(No::Absent); ask(m.skill,m.level); kg[std::size_t(s)]+=much; work+=much*workKg; }
};

/// The thrown gas: what of the starting mass arrives.
struct Rest { double exhaust=0, share=0, dry=0, thrown=0, joules=0, work=0, shipJ=0; int stages=0; int fine=0; };
/// tank: walls for a kilogram of what is thrown; engine: engine for a kilogram that starts. Stages that are let go one after another, at most four.
inline void split(Rest& r, double pace, double tank, double engine) {
    r.share=0; for (int n=1;n<=4;++n) { const double left=choice::detail::exp(-pace/n/r.exhaust), dry=tank*(1-left)+engine, pay=left-dry; if (pay<=.02) continue; const double share=pow(pay,n); if (share>r.share*1.15) { r.share=share; r.stages=n; r.dry=dry*(1-share)/(1-pay); r.thrown=(1-left)*(1-share)/(1-pay); } }
}
inline double lies(const weigh::Purse& p, Stuff s) { const double k=p.kg[std::size_t(s)]; return k>0 ? k : kMatter[int(s)].work*2; }

/// Which can go together at all: a road wants something to lie on, a grip wants a line that hangs, breath wants air to be held by.
inline bool fits(Hold h, Run r) {
    switch (r) { case Run::Nothing: return h==Hold::Nothing || h==Hold::Float || h==Hold::Column || h==Hold::Stream; case Run::Field: return h==Hold::Slope || h==Hold::Stream; case Run::Tube: return h==Hold::Slope; case Run::Climb: return h==Hold::Weight; case Run::Breath: return h==Hold::Wing; } return false;
}
/// Where the first part may let go: heights and paces to try.
struct Hand { double m=0, v=0; };
inline std::vector<Hand> hands(const World& w, Hold h, Run r) {
    switch (h) {
        case Hold::Nothing: return {{0,0}};
        case Hold::Slope: { std::vector<Hand> o; for (double k:{.06,.12,.2,.3,.45,1.}) o.push_back({w.peak,k*w.vo}); return o; }
        case Hold::Float: return {{w.H,0},{2*w.H,0},{3.5*w.H,0}};
        case Hold::Wing: { const double sound=std::sqrt(1.4*w.P/w.rho); return {{1.2*w.H,.75*sound},{2.5*w.H,2.5*sound}}; }
        case Hold::Column: return {{.6*w.H,0},{1.5*w.H,0},{3*w.H,0}};
        case Hold::Stream: if (r==Run::Nothing) return {{w.clear,0}}; return {{w.clear,.35*w.vo},{w.clear,.65*w.vo},{w.clear,w.vo}};
        case Hold::Weight: return {{w.top,w.vo}};
    } return {};
}
/// The pace a thrown gas has to give from there to orbit: energy, less the turning of the planet, and what weight and air take on the way.
inline double lacks(const World& w, Hand a) {
    const double all=std::sqrt(2*(w.mu/(w.R+a.m)-w.mu/(2*(w.R+w.top)))), still=std::max(1-a.v/w.vo,0.); if (still<.01) return 0;
    const double weight=.16*w.vo*still*still*std::sqrt(1-.6*std::min(a.m/w.top,1.)), air=130*(w.P/w.g/1.033e4)*choice::detail::exp(-a.m/w.H)*std::min(1.,9e3/w.vo+.0); return std::max(all-a.v-w.turn,0.)+weight+air;
}
/// What the rest of the pace takes. `skill`: theirs; the least fineness that brings up one part in a hundred is asked.
inline Rest restOf(const World& w, Hand a, int gives, Stuff s, double strain, const weigh::Purse& p, Bill& b) {
    Rest r; const double pace=lacks(w,a); if (gives==0) { r.share=.7; r.dry=.3; if (pace>150) b.deny(No::Senseless); return r; } if (pace<=150) { b.deny(No::Senseless); return r; }
    const auto& m=kMatter[int(s)]; if (m.hotK<440) b.deny(No::Melts); if (m.strong<1e8) b.deny(No::Weak); const auto& usual=kMatter[int(Stuff::Light)]; const double wall=std::clamp(std::sqrt(m.dense/m.strong/(usual.dense/usual.strong)),.6,2.)*strain, out=w.P*choice::detail::exp(-a.m/w.H), aside=1-.1*std::min(std::sqrt(out/1e5),3.), pull=(a.v>.3*w.vo ? .8 : 1.3)*w.g; double tank=0, engine=0;
    // It finds its way by a spinning wheel that keeps its place: three centimetres, four hundred turns a second. If its weight is off the middle by so much it leans over, and at the end the pace is ten metres a second wrong.
    int base=reach::fine(15/(w.vo*w.vo)*.03*.03*2500); const double heat=p.skill[std::size_t(Skill::Heat)], T=std::clamp(1050+130*heat,1700.,2700.);
    if (gives<=6) {
        const auto& f=thrust::kBond[std::size_t(gives-1)]; base=std::max(base,f.fine); r.exhaust=std::sqrt(2*f.joule*f.share)*aside; tank=f.tank; engine=pull/700; b.ask(Skill::Heat,reach::heat(2/3.*std::min(f.joule/2950,3500.))); r.joules=f.joule*2.5; r.work=f.work;      // a gas hotter than 3500 K falls apart; the wall is cooled to two thirds of it
        if (f.living && w.grow<.05) b.deny(No::Absent); if (gives==3 && !w.coal && w.grow<.3) b.deny(No::Absent); if (f.metal && !w.lies[std::size_t(Stuff::Light)]) b.deny(No::Absent);
    } else {
        const bool beam=gives<9; const int what=(gives-7)&1; const auto& t=thrust::kThrown[std::size_t(what)]; const double hot=what==0 ? 1700 : T; r.exhaust=thrust::throat(t.cp,hot)*aside; tank=t.tank+.02; engine=pull/(beam ? 250 : 60); b.ask(Skill::Heat,reach::heat(1700)); r.work=t.work;
        if (beam) { base=std::max(base,reach::fine(1e-7)); b.ask(Skill::Reckon,reach::reckon(1e5)); r.joules=r.exhaust*r.exhaust/2/.25; }      // light held together as far as it flies: the mirrors are true to a fifth of a wave, a hundred of them told a thousand times a second where to look
        else { if (!w.uranium) b.deny(No::Absent); base=std::max(base,10); b.ask(Skill::Heat,8); b.ask(Skill::Reckon,9); r.joules=r.exhaust*r.exhaust/2/.8*3; }
    }
    const double has=p.skill[std::size_t(Skill::Fine)]; for (double f=std::max<double>(base,has);;f+=1) { split(r,pace,tank*wall*(1+pow(.75,f-7)),engine*(1+pow(.75,f-7))/1.4); r.fine=int(std::floor(f)); if (r.share>=.01) break; if (f>=13) { b.deny(No::Weak); break; } }
    b.ask(Skill::Fine,r.fine); b.ask(Skill::Reckon,reach::reckon(6000)); return r;      // sixty numbers looked at a hundred times a second, or it falls over
}

inline Road road(const World& w, const weigh::Purse& p, Hold h, Run run, Hand a, int gives, Stuff s) {
    Road o; o.hold=h; o.run=run; o.gives=gives; o.stuff=s; o.handM=a.m; o.handV=a.v; o.way.option.id=std::uint32_t(1+(int(h)*kRuns+int(run))*kRests+gives); Bill b; const auto& m=kMatter[int(s)]; const double years=p.patience*.5, fine=p.skill[std::size_t(Skill::Fine)]; b.ask(Skill::Sky,reach::sky(2*kPi*w.R/w.vo));      // once round without a hand near it
   
    double v=a.v; Hand from=a; if (h==Hold::Slope) {      // out of the mouth of the road into the air: what the air takes back, and whether the nose bears it
        const double column=w.P/w.g*choice::detail::exp(-a.m/w.H), air=w.rho*choice::detail::exp(-a.m/w.H); if (1.4e-4*std::sqrt(air)*v*v*v>1e7) b.deny(No::Air); 
        // The road may bend upward no quicker than they bear, and no higher than the mountain: the faster, the flatter it throws, and the longer the way through the air. A small ship is stopped sooner than a big one. What of the pace goes along is kept, what goes up carries it a little higher.
        const double up=std::min(.7,std::sqrt(2*a.m*w.bear/std::max(v*v,1.))), start=w.load*10, front=.35*pow(start/800,2/3.); v*=choice::detail::exp(-column/up*.2*front/start); from.v=v*std::sqrt(1-up*up); from.m=std::min(a.m+v*v*up*up/2/w.g,w.top); v=a.v; }
    const double strain=h==Hold::Wing ? 1.2 : h==Hold::Slope ? 1+.05*w.bear/kG : 1; const auto r=restOf(w,from,gives,s,strain,p,b); o.rest=lacks(w,from); o.exhaust=r.exhaust; o.share=r.share; o.stages=r.stages; if (r.share<=0) { b.deny(No::Weak); o.way.option.no=b.no; o.way.option.asks=b.asks; return o; }
    const double M=w.load/r.share, flights=kYearKg/w.load, again=std::clamp(pow(3,fine-10),1.,50.), all=kYearKg*years, skilled=pow(.8,std::max(fine-9,0.)), burns=1+1.5*nation::Ground::ramp(280,350,w.oxygen)*(s==Stuff::Carbon ? 0 : 1); o.startKg=M;      // where even metal burns, all that is done with fire is done slowly
    // What flies: flown once, by finer hands many times. A nuclear one is dear for what it leaves behind.
    b.of(w,s,all*r.dry/r.share/(gives ? again : 200),kFly*skilled*burns*(gives>=9 ? 3 : 1)); b.work+=all*r.thrown/r.share*r.work*std::max(pow(.7,std::max(fine-7,0.)),.05); b.joules+=r.thrown/r.share*r.joules;
    if (gives==7 || gives==8) { const double W=M*1.3*w.g*r.exhaust/2/.25; b.work+=W*.002*kFineWork; b.kg[std::size_t(Stuff::Iron)]+=W*.002; }
    const auto speed=[&](double eff) { b.joules+=.5*v*v/r.share/eff; };
    switch (h) {
        case Hold::Nothing: b.work+=M*200*kPlain; break;
        case Hold::Slope: { /* half of the road is for the sledge, which has to stop again */ o.lengthM=v*v/w.bear; if (o.lengthM>.08*w.R) b.deny(No::Senseless); const double F=1.3*M*w.bear; if (run==Run::Field) { if (!m.leads || !m.shines) b.deny(No::Dull); b.of(w,s,o.lengthM*(1000+F/50/100)+.5*M*v*v/1e5,kFineWork); b.ask(Skill::Fine,reach::fine(5/pow(2*kPi*v/10,2))); b.ask(Skill::Reckon,reach::reckon(v)); speed(.6); }      // a ship fifty metres long; a hundred newtons a kilogram of coils, as the launchers of aircraft carriers have it; a bump in ten metres of rail must not shake it by half its weight
            else { const double sound=std::sqrt(1.3*8.314/.018*2200); if (v>1.6*sound) b.deny(No::Weak); if (m.strong<1e8 || m.hotK<440) b.deny(No::Weak); b.of(w,s,o.lengthM*(3000+F*m.dense/m.strong*6),kFineWork/2); b.ask(Skill::Fine,reach::fine(1e-4)); b.ask(Skill::Heat,5); speed(.25); } break; }      // steam cannot push faster than it runs itself
        case Hold::Float: { if (s==Stuff::Earth) b.deny(No::Weak); const double air=w.rho*choice::detail::exp(-a.m/w.H), V=M*1.15/(air*.9), size=pow(V*3/(4*kPi),1/3.); const auto& film=kMatter[int(Stuff::Thread)]; const double skin=std::max(.03,air*w.g*size*size*film.dense/film.strong), kg=4*kPi*size*size*skin; if (kg>.5*M) b.deny(No::Air); o.lengthM=2*size; if (size>1000) b.deny(No::Air); b.of(w,Stuff::Thread,kg*flights*years/20,kFineWork); b.ask(Skill::Spin,reach::spin(film.strong/film.dense)); b.ask(Skill::Fine,reach::fine(skin/film.dense/10)); b.work+=kPi*size*size*40*kPlain+M*200*kPlain; break; }
        case Hold::Wing: { const double most=2.5e5*(w.rho/1.225)*kG/w.g*pow(kG/w.g,.5)*pow(1.25,std::max(fine-9,0.)); if (w.rho<.1) b.deny(No::Air); if (M>most) b.deny(No::Weak); const bool fast=v>400; const double plane=M*(fast ? 2 : 1), n=std::max(2.,flights/200)*std::max(1.,years/15); b.of(w,s,plane*n,kFly*2); b.ask(Skill::Fine,int(std::ceil(8+dmath::log(std::max(M/2e4,1.))/.693147))); if (fast) { b.ask(Skill::Heat,8); b.ask(Skill::Fine,11); } if (w.oxygen<100) b.deny(No::Air); b.joules+=(w.g*a.m*8+v*v)/r.share/.3; break; }      // the bigger a wing, the more of it bears only itself: forty tonnes carried where ours stood in 1950, twice as much a level later
        case Hold::Column: { const double sigma=m.strong*(s==Stuff::Iron || s==Stuff::Light ? .4 : s==Stuff::Earth || s==Stuff::Glass ? .3 : .1); o.taper=m.dense*w.g*a.m/sigma; const double storm=.5*w.rho*1600; if (o.taper>6 || s==Stuff::Living) b.deny(No::Weak); b.of(w,s,M*2.5*(choice::detail::exp(std::min(o.taper,6.))-1)*5+M*50+storm*.2*a.m*a.m*a.m*m.dense/sigma,kPlain); b.ask(Skill::Fine,reach::fine(1e-3)); o.lengthM=a.m; b.joules+=w.g*a.m/r.share/.5; break; }      // five times what bears, against bending; and what a storm of forty metres a second asks of a lattice, which soon is more than the load
        case Hold::Stream: { if (s!=Stuff::Iron) b.deny(No::Dull); 
            // The stream has to outrun the load, to reach the height, and to fall less than half of it over the length of the road.
            const double run_=run==Run::Field ? v*v/(2*w.bear) : 0, L=run_+2*a.m*(run==Run::Field ? 3 : 1), sag=run_>0 ? std::sqrt(w.g/(1/w.R+4*a.m/(run_*run_))) : 0, u=1.3*std::max({v,std::sqrt(2*w.g*a.m),sag});
            // The load is pushed by the iron and warms it: no more than 300 K at a pass. The magnets warm it as well, the more the faster, and it shines that away below 900 K, before it forgets its magnetism.
            const double push=run==Run::Field ? M*w.bear : 0, each=std::max(8+M*w.g/(u*u)*4,push/(450*300)), heats=200*(u/1.4e4)*(u/1.4e4), round=std::sqrt(4*kPi*each/7800); if (heats>.5*round*5.67e-8*6.56e11) b.deny(No::Melts); if (L>1.5*w.R) b.deny(No::Senseless); o.lengthM=L; const double bend=each*u*u/1e5; b.of(w,Stuff::Iron,L*2*each+M*20+2*kPi*bend*300,kFineWork); b.joule+=(L+kPi*bend)*each*u*u; b.joule+=L*2*heats*kYearS*years;      // at both ends magnets turn it round, ten tonnes of pull on a metre
            b.ask(Skill::Fine,reach::fine(1000/pow(2*kPi*u/10,2))); b.ask(Skill::Reckon,reach::reckon(run==Run::Field ? 3e5 : 1e5)); b.ask(Skill::Heat,8); speed(.6); break; }      // a millimetre of gap, looked at a thousand times a second in every piece that a blow runs through before it dies away
        case Hold::Weight: {
            const double turn=2*kPi/w.day, far=pow(w.mu/(turn*turn),1/3.), hang=w.mu*(1/w.R-1/far)-.5*turn*turn*(far*far-w.R*w.R); if (far>.4*w.hill) b.deny(No::Senseless); if (s!=Stuff::Thread && s!=Stuff::Carbon && s!=Stuff::Iron && s!=Stuff::Living) b.deny(No::Weak);      // further out the star pulls it away
            // As thick as what hangs below asks for: e to the taper times from end to end, and nobody spins a thousandfold. Threads of living stuff end at four million joules a kilogram, those of carbon at what its bonds bear.
            const bool spun=m.skill==Skill::Spin; const double top=!spun ? m.strong/m.dense : s==Stuff::Thread ? 4e6 : 4.6e7, wants=hang*1.5/9; if (wants>top) b.deny(No::Weak); if (spun) b.ask(Skill::Spin,reach::spin(std::min(wants,top)));
            const double x=hang*1.5/std::min(top,spun ? std::max(wants,reach::spinOf(p.skill[std::size_t(Skill::Spin)])) : top); o.taper=x;
            const double on=std::max(2*M,kYearKg*w.R/100/kYearS); b.of(w,s,on*2*(x+1)*choice::detail::exp(std::min(x,12.)),kFineWork); o.lengthM=2*(far-w.R); b.joules+=hang/r.share/.4; break; }
    }
    auto& q=o.way.option; q.no=b.no; q.asks=b.asks; q.cost=b.work; q.joule=b.joule+b.joules*all; q.kg=b.kg; q.lasts=1e9; q.heads=1; o.way.waste=b.joules/(.5*w.vo*w.vo); return o;
}
inline double priceOf(const Road& r, const weigh::Purse& p) { const auto& q=r.way.option; double c=q.cost+q.joule*p.jouleWork; for (int i=0;i<kStuffs;++i) if (q.kg[std::size_t(i)]>0) c+=q.kg[std::size_t(i)]*lies(p,Stuff(i)); return c; }
/// What still lies between them and it, in levels; what they are told can never be comes last.
inline double farOf(const Road& r, const weigh::Purse& p) { double d=r.way.option.no!=No::None ? 1e3 : 0; for (int i=0;i<kSkills;++i) d+=std::max(r.way.option.asks[std::size_t(i)]-std::floor(p.skill[std::size_t(i)]+1e-9),0.); return d; }

inline constexpr std::array<Said,kRests> kGives{{{"",""},{"порох","powder"},{"спирт с кислородом","spirit and oxygen"},{"масло с кислородом","oil and oxygen"},{"болотный газ с кислородом","marsh gas and oxygen"},{"водород с кислородом","hydrogen and oxygen"},{"лёгкий металл с кислородом","light metal and oxygen"},{"вода, нагретая лучом с земли","water heated by a beam from the ground"},{"водород, нагретый лучом с земли","hydrogen heated by a beam from the ground"},{"вода, нагретая распадом ядер","water heated by splitting nuclei"},{"водород, нагретый распадом ядер","hydrogen heated by splitting nuclei"}}};
/// Said out of the parts.
inline std::string told(const Road& r, bool ru) {
    std::string a; const auto say=[&](const char* x, const char* y) { return std::string(ru ? x : y); };
    switch (r.hold) { case Hold::Nothing: break; case Hold::Slope: a=r.run==Run::Field ? say("поле разгоняет по склону горы","a field drives it up the slope of a mountain") : say("пар толкает по трубе на склоне горы","steam drives it up a tube on the slope of a mountain"); break; case Hold::Float: a=say("подъём на пузыре лёгкого газа","up on a bladder of light gas"); break; case Hold::Wing: a=say("разгон на крыльях","a run on wings"); break; case Hold::Column: a=say("старт с высокой опоры","a start from a high column"); break;
        case Hold::Stream: a=r.run==Run::Field ? say("поле разгоняет по дороге, которую держит поток железа","a field drives it along a road that a stream of iron holds up") : say("старт с опоры, которую держит поток железа","a start from the top of a stream of iron"); break; case Hold::Weight: a=say("подъём по нити, которую натягивает груз за стоячей орбитой","a climb up a thread kept taut by a weight beyond the standing orbit"); break; }
    if (r.gives) { const auto& g=kGives[std::size_t(r.gives)]; a+=(a.empty() ? "" : say(", дальше ",", then "))+say("отдача газа: ","the kick of a gas: ")+(ru ? g.ru : g.en); } return a;
}
} // namespace detail

/// Every road that can be put together, one for each kind, by the stuff and the place of letting go that are nearest to them and then cheapest.
inline std::vector<Road> roads(const detail::World& w, const weigh::Purse& p) {
    using namespace detail; std::vector<Road> out; const Road* lifts=nullptr; double near=1e30, cheap=1e30; const auto one=[&](Hold h, Run r, int g) {
        Road best; double bestFar=1e30, bestPrice=1e30; bool any=false; for (const auto a:hands(w,h,r)) for (int s=0;s<kStuffs;++s) { if (Stuff(s)==Stuff::Earth || Stuff(s)==Stuff::Living || Stuff(s)==Stuff::Glass) if (h!=Hold::Weight || Stuff(s)!=Stuff::Living) continue;      // no ground, flesh or glass bears a fire and a blow: Weigh.h has their strength
            auto q=road(w,p,h,r,a,g,Stuff(s)); const double f=farOf(q,p), c=priceOf(q,p); if (!any || f<bestFar-1e-9 || (f<bestFar+1e-9 && c<bestPrice)) { any=true; bestFar=f; bestPrice=c; best=std::move(q); } }
        if (any) out.push_back(std::move(best)); };
    for (int h=0;h<int(Hold::Weight);++h) for (int r=0;r<kRuns;++r) if (fits(Hold(h),Run(r))) for (int g=h || r ? 0 : 1;g<kRests;++g) one(Hold(h),Run(r),g);
    for (const auto& q:out) { const double f=farOf(q,p), c=priceOf(q,p); if (q.way.option.no==No::None && (f<near-1e-9 || (f<near+1e-9 && c<cheap))) { near=f; cheap=c; lifts=&q; } }
    // A thread cannot be let down from an orbit nobody has reached: its first strand goes up another way, a few loads of it, and the thread then lifts the rest of itself.
    const bool seed=lifts; const auto asks=seed ? lifts->way.option.asks : std::array<std::int8_t,kSkills>{}; const double first=seed ? .03*(lifts->way.option.cost) : 0, firstJ=seed ? .03*lifts->way.option.joule : 0;
    one(Hold::Weight,Run::Climb,0); auto& t=out.back().way; t.option.cost+=first; t.option.joule+=firstJ; for (std::size_t i=0;i<asks.size();++i) t.option.asks[i]=std::max(t.option.asks[i],asks[i]); if (!seed && t.option.no==No::None) t.option.no=No::Way;
    for (auto& q:out) { auto& o=q.way.option; o.ru=told(q,true); o.en=told(q,false); o.why={{{"передача на высоте","lets go at a height of"},q.handM/1000,"km"},{{"передача на скорости","lets go at a pace of"},q.handV,"m/s"},{{"осталось набрать","still to be gained"},q.rest,"m/s"},{{"доходит до орбиты","of the start arrives"},q.share*100,"%"},{{"длина","length"},q.lengthM/1000,"km"}}; }
    return out;
}
inline std::vector<Road> roads(const choice::Home& home, std::uint64_t seed, const weigh::Purse& p) { return roads(detail::worldOf(home,seed),p); }

/// For Choice.h. Asked anew only when they know or have something new: whoever is far from it is not kept waiting.
inline Ways ways(const choice::Home& home, std::uint64_t seed) {
    struct Memory { detail::World w; std::vector<Way> had; std::array<int,kSkills> knew{}; int n=0; }; Memory m; m.w=detail::worldOf(home,seed);
    return [m](const weigh::Purse& p) mutable { double top=0; std::array<int,kSkills> k{}; for (int i=0;i<kSkills;++i) { top=std::max(top,p.skill[std::size_t(i)]); k[std::size_t(i)]=int(p.skill[std::size_t(i)]*2); } if (top<4) return std::vector<Way>{};
        if (m.had.empty() || k!=m.knew || ++m.n>=8) { m.n=0; m.knew=k; m.had.clear(); for (auto& r:roads(m.w,p)) m.had.push_back(std::move(r.way)); } return m.had; };
}
} // namespace aiverse::genesis::upways
