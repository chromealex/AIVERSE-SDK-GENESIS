#pragma once
// GENESIS, what a history has to know of those who live on a planet. Bestiary.h finds their bodies, each visitor's own (Own.h); Nation.h and Choice.h ask for a Kindred.h Traits: weight, height,
// what they eat, how long they live and grow, what weather they bear, how many stand by one another. The bodies are of three kinds (Kindred.h, Upright.h, Minds.h); here they are read alike.
//
//   const auto k=kinfolk::of(in,beasts);      // in: bestiary::Input; beasts: bestiary::make(in), wanted only where wantsBeasts(in)
//   if (k.traits.present) nation::history(land,k.traits);      // the land of those not ashore(): floorOf(), roofOf(), cloudsOf() of examples/world/NationLand.h
#include "Bestiary.h"
#include "Larder.h"
#include "Own.h"

namespace aiverse::genesis::kinfolk {

struct Kin {
    kindred::Traits traits; minds::Home home=minds::Home::land;
    bool like=true, under=false, afloat=false; double iceKm=0;      // iceKm: of the ice over them, 0: none; like: they stand as we do; under: they live on the floor of the sea or on the lower side of its ice, where their towns are not on land; afloat: they hang in the air and hardly tread the ground
    /// Whether towns on land can be theirs at all: not under water, not under ice, not in the clouds of a giant that has no ground.
    bool ashore() const { return !under && home!=minds::Home::clouds; }
};

namespace detail {
/// Kindred.h has these laws for its own bodies: life, growth, food and load out of weight, warmth of the blood and gravity. roll: .92 to 1.12, how this kind differs from the mean.
inline void lives(kindred::Traits& t, double cold, double roll, double step) {
    const double m=t.massKg/66, G=std::max(.1,t.gravity); t.lifeYears=68*std::pow(m,.18)*(t.warmBlooded ? 1 : 1.3)*roll; t.grownYears=t.lifeYears*.235;
    t.foodKgDay=1.7*std::pow(m,.75)*(t.warmBlooded ? 1+.25*cold : .5)*(t.food==kindred::Food::meat ? .8 : t.food==kindred::Food::plants ? 1.35 : 1); t.loadKg=22*std::pow(m,.67)/G; t.walkMps=step; t.coldC=std::min(t.warmC-14,-12-30*cold); t.hotC=std::max(t.warmC+12,40.);
}
inline double ramp(double a, double b, double v) { const double t=std::clamp((v-a)/(b-a),0.,1.); return t*t*(3-2*t); }
inline kindred::Traits begun(const bestiary::Input& in, std::uint64_t seed) {
    kindred::Traits t; t.present=true; t.no=kindred::No::none; t.seed=seed; t.gravity=double(in.planet.env.gravity_mg)/1000; t.warmC=double(in.planet.env.temperature_C); t.settled=true; t.stage=sapience::Stage::settler; t.awakened=t.epochs-1; return t;
}
/// The same throw at every visit, apart from those the body was made of.
inline double roll(std::uint64_t seed, double a, double b) { creature::Dice d(seed^0x11fe5ull); return d.in(a,b); }
/// How many keep together, one mother or many, a home or none: out of the food of their planet (Larder.h) and their own bodies (Society.h), as they lived before they sowed.
// GIVEN(first-land): the young weigh a twentieth of the grown and are cared for till they are grown; Lives.h reckons both, but wants a map of the planet for it.
// GIVEN(grove): forty of those who never leave their place stand by one another; to come out of how far their seeds and roots go.
inline void together(kindred::Traits& t, const bestiary::Input& in, bool digs, bool wings) {
    if (t.rooted) { t.band=40; return; } society::Who w; w.kg=t.massKg; w.eggKg=.05*t.massKg; w.care=1; w.grown=t.grownYears; w.lives=t.lifeYears; w.warm=t.warmBlooded; w.wings=wings; w.digs=digs; w.headM=t.headM*std::cbrt(double(std::max(1,t.bodies))); w.shows=t.shows; w.eats=t.food==kindred::Food::meat ? society::Eats::meat : t.food==kindred::Food::plants ? society::Eats::leaves : society::Eats::mixed;
    // The food is that of their own planet, in the place where most of them can live.
    const auto h=larder::home(larder::places(in.planet.env,lives::yearDays(in.planet,in.starK),w.kg),w); const auto& f=h.living.found; if (!f.lives) { t.band=4; return; }      // where hands alone could not feed them they began as a few in the best place there was
    t.band=std::clamp(int(std::lround(f.way.n*society::heads(f.year,society::body(w,h.spot.ground)))),4,400); t.oneMother=f.way.one; t.roams=!f.way.home;
}
}

/// Those that stand as we do. A hunter of big prey lives on meat where it is cold, who lives by leaves on plants; who runs over open land has many about him, who hides by night or in holes has few.
inline kindred::Traits traits(const bestiary::Input& in, const upright::Shape& u) {
    using namespace detail; auto t=begun(in,u.seed); if (!u.present) { t.present=false; t.no=u.no==upright::No::young ? kindred::No::young : kindred::No::never; return t; } const auto& l=u.life;
    t.heightM=u.heightM; t.massKg=u.massKg; t.girth=u.girth; t.limbs=u.arm/.44; t.headM=u.head*u.heightM; t.fingers=u.fingers; t.day=l.night<.5; t.fur=u.coat; t.dark=u.dark; t.snout=u.muzzle; t.sensed=true; t.sense=senses::shares(u.sense); t.forebear=l.fly>.99 ? "flyer" : l.swim>.5 ? "swimmer" : l.climb>.55 ? "climber" : l.dig>.55 ? "digger" : "walker";
    t.food=l.hunt>.5 ? (u.cold>.4 ? kindred::Food::meat : kindred::Food::mixed) : l.browse>.6 ? kindred::Food::plants : kindred::Food::mixed; t.fire=minds::craft(in.planet,minds::Home::land,in.starK).heat==minds::Heat::fire;
    lives(t,u.cold,roll(u.seed,.92,1.12),.45*std::sqrt(9.80665*std::max(.1,t.gravity)*u.hip*u.heightM)); together(t,in,l.dig>.5,l.fly>.99); return t;
}
namespace detail {
/// One mind may have many bodies (Wits.h, docs/other-minds.md). Food and load are those of all its bodies, growth that of one: a young body joins a mind that knows already.
inline void minded(kindred::Traits& t, const minds::Shape& m, double cold, double roll) {
    if (m.wits==minds::Wits::pack) { const double whole=t.massKg; const int n=std::max(m.swarm,1); t.massKg=m.unitKg; lives(t,cold,roll,m.speed); t.massKg=whole; t.foodKgDay*=n; t.loadKg*=n; t.lifeYears*=1.5; t.bodies=n; t.keeps=std::max(m.keeps,1); return; }      // every memory lies in two heads, and of two lives that end by chance the longer lasts half as long again
    lives(t,cold,roll,m.speed); if (m.wits==minds::Wits::colony) { const double years=t.grownYears; auto one=t; one.massKg=m.unitKg; lives(one,cold,roll,m.speed); t.grownYears=std::min(years,one.grownYears); return; }      // its bodies grow side by side on the parent, and a lost one grows again: to an illness it is one body all the same
    if (m.wits==minds::Wits::pair && !m.mate.empty()) { auto other=t; other.massKg=t.mateKg=m.mate[0].massKg; lives(other,cold,roll,m.speed); t.foodKgDay+=other.foodKgDay; t.lifeYears=std::min(t.lifeYears,other.lifeYears); t.grownYears=std::min(std::max(t.grownYears,other.grownYears),t.lifeYears*.5); t.bodies=t.keeps=2; }      // neither outlives the other; the strong one carries for both
}
}
/// Those nothing like us: what they come of says how warm their blood is and how many keep together.
inline kindred::Traits traits(const bestiary::Input& in, const minds::Shape& m) {
    using namespace detail; auto t=begun(in,m.seed); if (m.iceKm>0) t.warmC=2; else if (m.home==minds::Home::clouds) t.warmC=15; /* the water under ice, and the level of the clouds where water is liquid */ if (!m.present) { t.present=false; t.no=m.no==upright::No::young ? kindred::No::young : kindred::No::never; return t; } const auto& w=m.ways; const double cold=ramp(14,-4,t.warmC);
    t.heightM=m.heightM; t.massKg=m.massKg; t.limbs=m.arm/.44; t.headM=2*m.dome*m.heightM; t.fingers=m.tips; t.shows=lives::shows(m); t.warmBlooded=std::max(w.herd,w.wing)>.99; t.forebear=w.sea>.99 ? "swimmer" : w.ring>.99 ? "radial" : w.herd>.99 ? "grazer" : w.hard>.99 ? "crawler" : w.crawl>.99 ? "serpent" : w.wing>.99 ? "flyer" : w.root>.99 ? "rooted" : w.bag>.99 ? "floater" : w.mat>.99 ? "mat" : "swarm";
    t.food=std::max(w.herd,w.root)>.99 ? kindred::Food::plants : kindred::Food::mixed; t.fire=m.craft.heat==minds::Heat::fire;
    // GIVEN(least): a skin that feels a current feels a ten-thousandth of a volt, as the fishes that find their food by it; grains of iron tell a hundredth of the Earth's field. Lights of their own help nobody who has no eyes.
    if (!m.eyes) t.senses.light=0; if (m.electric) t.senses.volt=1e-4; if (m.magnetic) t.senses.tesla=5e-7;
    t.rooted=m.still; t.sensed=true; t.sense=minds::feels(m); if (m.home==minds::Home::land || m.home==minds::Home::air) t.day=t.sense.dark<=.5; const double real=t.gravity; if (m.home==minds::Home::seabed || m.home==minds::Home::ice) t.gravity=std::max(.1,.25*real); minded(t,m,cold,roll(m.seed,.92,1.12)); t.gravity=real; together(t,in,w.crawl>.99,w.wing>.99 || w.bag>.99); return t;      // water bears three quarters of a body and of its load
}

/// A house with one mother and castes of its own (Lives.h, which knows the lands of the planet): such a people builds one house for all, and the city it grows is one body (docs/hive.md). Nobody is made one by hand.
inline void housed(kindred::Traits& t, const bestiary::Input& in, const lives::Grown& body, std::uint64_t seed) {
    if (!in.lives || !t.present) return; const auto l=lives::look(in.planet,seed^0x11febull,in.starK,in.airKg,body); if (l.castes) { t.hive=t.oneMother=true; society::Body b; b.grown=t.grownYears; t.band=std::max(4,int(std::lround(std::min(l.folk.way.n*society::heads(l.folk.year,b),1e5)))); }
}
/// Whether of() needs the beasts of the planet: those nothing like us descend from them.
inline bool wantsBeasts(const bestiary::Input& in) { return in.strange && !(in.upright && bestiary::standsLikeUs(in)); }
/// Who lives there: the same ones as bestiary::kindredFor() gives bodies to, found in the same order.
inline Kin of(const bestiary::Input& in, const std::vector<bestiary::Species>& beasts={}) {
    Kin k; const auto seed=own::seed(in.seed,in.who);
    if (const auto t=bestiary::risen(in);t.present) { k.traits=t; return k; }
    if (wantsBeasts(in)) { const auto m=minds::look(in.planet,seed,in.starK,in.ageGyr,in.airKg,bestiary::forebears(beasts),in.world); k.traits=traits(in,m); if (m.present) housed(k.traits,in,lives::grown(m),seed); k.iceKm=m.iceKm; k.like=false; k.home=m.home; k.under=m.home==minds::Home::seabed || m.home==minds::Home::ice; k.afloat=m.home==minds::Home::air || m.home==minds::Home::clouds; return k; }
    if (in.upright) { const auto u=upright::look(in.planet,seed,in.starK,in.ageGyr,in.airKg); k.traits=traits(in,u); if (u.present) housed(k.traits,in,lives::grown(u),seed); return k; }
    k.traits=kindred::look(in.planet,in.seed,in.starK,in.ageGyr,in.folk || in.small || !in.cast.empty(),in.hive); return k;
}
/// The seed of what happens to them: of the planet alone where no visitor is named, so that what was reckoned for all stays as it is.
inline std::uint64_t fate(const bestiary::Input& in, own::Of what=own::Of::history) { return in.who.empty() ? in.seed : own::seed(in.seed,in.who,what); }

} // namespace aiverse::genesis::kinfolk
