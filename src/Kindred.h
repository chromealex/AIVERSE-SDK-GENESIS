#pragma once
// GENESIS, whether a planet has a people like us, why, and what they are: height, weight, fingers, food, years, load. No engine and no pictures here.
//
// Late in the history of life (Evolution.h) one line may come to think (Sapience.h). Of those lines only one kind is taken: beasts that ran on four legs,
// freed the fore ones and stand upright on the other two. A mind also needs time: under four billion years there has been too little, as far as the one
// example known tells. So most planets have nobody, and the answer always says why. Bodies: Hominid.h; places to live in are not decided here.
//
// Plausible for a game, not science. The mind itself is decided in whole numbers; the measures below are plain doubles.
#include "Felt.h"
#include "Sapience.h"
#include "Senses.h"
#include <cmath>

namespace aiverse::genesis::kindred {

enum class Food { meat, mixed, plants };
enum class No { none, young, never, limbs, taken };        // why there is nobody: too early, no line came to think, a thinker with other limbs, another folk lives there

/// The share of minds lost when a share `died` of all bodies die: a mind lives in `bodies` of them and is whole while `keeps` are left. One body, one mind: the same share.
inline double lost(int bodies, int keeps, double died) {
    if (bodies<=1) return died; const double d=std::clamp(died,0.,1.); double all=0, ways=1; for (int k=0;k<keeps && k<=bodies;++k) { double p=ways; for (int i=0;i<bodies;++i) p*=i<k ? 1-d : d; all+=p; ways*=double(bodies-k)/(k+1); } return std::min(all,1.);      // k: how many are left alive
}

struct Traits {
    bool present=false; No no=No::never; std::uint64_t seed=0;
    double gravity=1, warmC=15, heightM=1.7, headM=.23, massKg=65;       // of a grown one; warmC: mean of the planet
    int fingers=5;
    double girth=1, limbs=1, fur=0, snout=0, dark=.5, bigEyes=1, longEars=0, wideNose=1;       // girth: thickness against ours; limbs: length of arms and legs against ours; fur 0..1: how much of the forebear's coat is left; snout 0..1; dark 0..1: the skin
    bool warmBlooded=true, day=true, fire=false, settled=false; Food food=Food::mixed; sapience::Stage stage=sapience::Stage::wild; int band=12;
    double lifeYears=70, grownYears=16, foodKgDay=1.6, loadKg=20, walkMps=1.35, coldC=-20, hotC=42;       // coldC, hotC: what they bear in the clothes they wear
    int awakened=-1, epochs=1024; std::string forebear;       // the epoch of awakening out of all
    int bodies=1, keeps=1; double mateKg=0; bool rooted=false;       // of one mind (Wits.h): how many bodies that can die apart, and how many of them it needs; mateKg: the second of two kinds, not in massKg; rooted: the grown ones never leave their place
    felt::Senses senses;      // the least they feel
    bool sensed=false; senses::Share sense;       // what they notice the world with, for bodies out of Upright.h and Minds.h; see 0: who has no eyes
    bool both() const { return sensed && sense.dark>1/3. && sense.dark<2/3.; }       // they live in both halves of the day
    bool hive=false;      // many bodies that decide as one (docs/hive.md)
    bool oneMother=false, roams=false, shows=false;      // how they kept together before they had fields and herds (Society.h, docs/society.md): one bore for all; they had no home to come back to; shows: they speak to the eye
};

inline constexpr double kOldEnough=4;       // billions of years

/// The people of a planet. taken: another folk already lives there. The same numbers always give the same people.
inline Traits look(const biome::Planet& planet, std::uint64_t seed, double starK=5772, double ageGyr=4.6, bool taken=false, bool hive=false, bool limbs=false) {      // limbs: somebody lives there, whatever their body is and whether or not this life would have come to it: told of as if they walked on two legs, for what they build, never for how they look
    Traits o; o.seed=seed^0x6b1dull; const auto& env=planet.env; o.gravity=double(env.gravity_mg)/1000; o.warmC=double(env.temperature_C);
    if (taken) { o.no=No::taken; return o; } if (ageGyr<kOldEnough) { o.no=No::young; return o; }
    evolution::Settings s; s.seed=seed; s.epochs=o.epochs; const auto life=evolution::run(env,s); const auto plans=evolution::fauna(env,life); auto mind=sapience::think(env,life,plans).mind;
    if (limbs && !mind.present) { mind.present=true; mind.awakened=s.epochs; mind.heightMm=1700; mind.culture.stage=sapience::Stage::settler; mind.culture.fire=mind.culture.settled=mind.culture.diurnal=true; mind.culture.band=30; }
    if (hive) {      // no single beast awoke here but a swarm did, on a planet that has nobody else: an invention, told as one
        o.hive=true; mind.present=mind.upright=true; mind.body.legPairs=1; mind.body.skeleton=bodyplan::Skeleton::endo; mind.awakened=s.epochs*97/100; mind.age=s.epochs-mind.awakened; mind.heightMm=std::clamp(int(1950*std::pow(std::max(.1,o.gravity),-.25)),1300,2600); mind.culture.stage=sapience::Stage::toolMaker; mind.culture.fire=mind.culture.settled=true; mind.culture.band=400; }
    if (!mind.present) return o; if (!limbs && (!mind.upright || mind.body.legPairs!=1 || mind.body.skeleton!=bodyplan::Skeleton::endo)) { o.no=No::limbs; return o; }
    o.present=true; o.no=No::none; o.awakened=mind.awakened; o.stage=mind.culture.stage; o.fire=mind.culture.fire; o.settled=mind.culture.settled; o.band=std::max(4,mind.culture.band); o.day=mind.culture.diurnal; o.warmBlooded=mind.body.thermo==bodyplan::Thermo::endotherm; o.forebear=bodyplan::name(mind.ancestor.niche);
    std::uint64_t x=o.seed; const auto roll=[&](double a, double b) { x+=0x9e3779b97f4a7c15ull; std::uint64_t z=x; z=(z^z>>30)*0xbf58476d1ce4e5b9ull; z=(z^z>>27)*0x94d049bb133111ebull; return a+(b-a)*double((z^z>>31)>>11)*0x1p-53; };
    const auto rise=[](double a, double b, double v) { const double t=std::clamp((v-a)/(b-a),0.,1.); return t*t*(3-2*t); };
    const double G=std::max(.1,o.gravity), cold=rise(14,-4,o.warmC), hot=rise(16,30,o.warmC), dry=rise(700,150,double(env.rain_mm));
    o.heightM=std::clamp(double(mind.heightMm)/1000,1.15,2.75); o.girth=std::pow(G,.33)*(1+.16*cold-.07*hot)*roll(.95,1.06); o.limbs=std::pow(G,-.10)*(1-.07*cold+.05*hot)*roll(.98,1.03); o.headM=.230*std::pow(o.heightM/1.72,.45)*roll(.98,1.05);
    o.massKg=66*std::pow(o.heightM/1.72,3)*o.girth*o.girth; { const double r=roll(0,1); o.fingers=G>1.4 ? (r<.5 ? 3 : 4) : r<.10 ? 3 : r<.48 ? 4 : r<.88 ? 5 : 6; }
    o.fur=std::clamp(.55*cold+roll(-.15,.25),0.,1.); o.snout=std::clamp(roll(.05,.75)*(1-.4*rise(0,1024,double(mind.age)*2)),0.,1.); o.wideNose=1+.28*hot-.16*cold-.12*dry; o.bigEyes=(starK<3900 ? 1.28 : starK>6400 ? .94 : 1.04)*(o.day ? 1 : 1.18)*roll(.98,1.10); o.longEars=std::clamp(roll(-.2,.8)+.25*hot-.45*cold,0.,1.);
    o.dark=std::clamp(.15+.60*rise(4,28,o.warmC)+.25*rise(5200,6800,starK)-.12*rise(4200,3000,starK)+roll(-.10,.10),.05,1.);
    o.food=mind.ancestor.niche==bodyplan::Niche::predator && cold>.4 ? Food::meat : mind.ancestor.niche==bodyplan::Niche::grazer ? Food::plants : Food::mixed;
    const double m=o.massKg/66; o.lifeYears=68*std::pow(m,.18)*(o.warmBlooded ? 1 : 1.3)*roll(.92,1.12); o.grownYears=o.lifeYears*.235; o.foodKgDay=1.7*std::pow(m,.75)*(o.warmBlooded ? 1+.25*cold : .5)*(o.food==Food::meat ? .8 : o.food==Food::plants ? 1.35 : 1); o.loadKg=22*std::pow(m,.67)/G; o.walkMps=.45*std::sqrt(9.80665*G*.52*o.heightM*o.limbs); o.coldC=std::min(o.warmC-14,-12-30*cold); o.hotC=std::max(o.warmC+12,40.);
    return o;
}

} // namespace aiverse::genesis::kindred
