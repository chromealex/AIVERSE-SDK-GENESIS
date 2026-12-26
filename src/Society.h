#pragma once
// GENESIS, how many live together and how: alone, in families, in packs, in herds, in houses with one mother. No way of life is named here and none is looked up.
//
// A way of life is four numbers: how many keep together, whether one mother bears for all of them or every pair for itself, whether they come back to one place or walk on, and
// how much of their food they take from others. For each of them the sums below say how much food has to stand on the land before births make up for deaths. While there is more than that they
// become more and eat it down; so that way stays which can still live on what is left when all others starve (Tilman 1982, his R*). That is the whole of the choice.
//
//   finding     whoever looks sweeps a strip as wide as he sees. A find larger than one can eat before it rots is worth more to many; those who walk abreast and must hear one another get in each other's way.
//   luck        a pair that finds something once in five years starves meanwhile, a hundred who share find something every two weeks (Jarvis et al. 1994: why mole-rats of dry lands live in houses with one mother).
//   the way     food for many lies far from one home, and the way there and back is lost. Who walks on loses none of it, but lays nothing by and carries the young.
//   the lean    season is lived through on stores, on fat or somewhere else.
//   danger      many see it sooner, share it out and can stand up to it.
//   kin         of all that is shared somebody would rather have more; the less so the nearer of kin they are (Hamilton 1964) and the better they know one another. One mother makes all of them sisters, but she cannot
//               bear more than her body makes: large young, fed long, never make a large house.
//
//   taking      is looked at last, for it needs others who have something: raids() below.
//
// GIVEN marks what is set by hand. Physics and the numbers of the body and the land come from outside. Rough sums: right to a factor of some, so ask which way wins, not by how much.
// The same on every machine: DetMath only, no dice, no engine, no files.
#include "Senses.h"
#include "Strife.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace aiverse::genesis::society {
using barter::pow; using barter::ln;
inline double ebb(double x) { return x>700 ? 0 : dmath::exp(-x); }

/// What there is to eat, as those find it who eat it.
struct Food {
    double dayMJ=100;            // comes new to a square kilometre in a day, in the good season
    double findMJ=5;             // in one find: a berry bush, a root, a deer, a field
    double stays=30;             // days a find is there to be found
    double lasts=2;              // days it can be eaten from once it is found, before it rots or others have it
    double seenM=10;             // from how far it is found
    double gets=1;               // share of the finds one gets hold of: what runs mostly gets away
    double strength=0;           // kg of those who are needed to get it: a large beast fights back
    double shy=0;                // 1: taken by stealth, and one more pair of feet spoils it for all
    double leanDays=0, keeps=30; // days of the year with nothing, days that a store of it keeps
    double elsewhereKm=1e9;      // how far away there is food in the lean season
};
/// Who eats it.
struct Body {
    double kg=65, needMJ=9, loadMJ=100, kmDay=15;      // loadMJ: food that one carries; kmDay: how far one gets in a day and still lives
    double goes=0;               // how far one gets where the way is made already, 0: no further: who digs finds slowly and runs home fast
    double feeds=-1;             // years that the grown find the food of the young, below 0: till they are grown; grass is bitten by everyone for himself
    double fatDays=30;           // without food
    double lives=60, grown=15;   // years
    double bornKg=10, pace=1;    // weight of the young when others can begin to feed it: an egg, a weaned child; how fast a mother makes flesh against most beasts: a large brain grows slowly
    double kin=.5;               // of brothers and sisters: 1/2 with one father, 1/4 with many, 1 where the young bud off
    double knows=5;              // how many others one can tell apart and remember what they did
    double hearsM=100;           // how far a call is heard
    double shuts=0;              // share of danger that a home keeps out: a hole in the ground, a wall
    bool still=false;            // does not walk
    bool roots=false;            // what they eat stands in one place: who sows cannot walk on
    bool follows=false;          // the young walk with the grown from the first days on
    double worth=1;              // work of one hand against bare ones: so much more was put into one who falls
    double scouts=0;             // km a day that pasture is looked for from the saddle, 0: on foot
    double rides=0;              // km a day for one who leaves his household and herd behind
};
/// lost: share of lone grown ones taken in a year; foeKg: weight of who takes them.
struct Danger { double lost=.1, foeKg=100; };
struct Land { Food food; Danger danger; };

struct Way { double n=2; bool one=false, home=true; };      // n: grown ones; one: one mother; home: they come back to a place
struct Sum { double births=0, deaths=0, eats=0, starve=0, hunted=0, quarrel=0, walked=0; double grows() const { return births-deaths; } };

// GIVEN(together): of what is shared so much is lost in quarrels among strangers for every e-fold of their number; those who know one another lose a sixth of it; where everyone has a find to himself there is little to quarrel about. After how crowded apes and towns without law fare.
inline constexpr double kQuarrel=.055, kKnown=.17;
// GIVEN(rivals): who stays and helps instead of bearing loses a third of his work to envy when what he helps to raise is no kin to him, nothing when it is as near to him as a child of his own.
inline constexpr double kRival=.33;
// GIVEN(crowds): share of those living at one place who die of what goes round, for each e-fold of their number: camps against villages.
inline constexpr double kIll=.0025;
// GIVEN(eaten): of what grows in reach half can be had; nobody eats more than three times his need; flesh costs 7 MJ a kilogram and as much again to make.
inline constexpr double kReach=.5, kMost=3, kFlesh=14;
// GIVEN(bearing): a mother makes a kilogram of young a year to the 3/4 of her weight (Charnov 1993); fed and guarded by all the others four times that.
inline constexpr double kFed=4;

/// A year of one of them where the share `left` of all food is still there.
inline Sum year(const Land& land, const Body& b, const Way& w, double left) {
    Sum o; const auto& f=land.food; const double n=w.n, need=b.needMJ, good=std::max(1.,365-f.leanDays);
    // How much of the day is lost on the way: food for n lies in a circle, two thirds of its radius away on the average.
    const double days=std::max(1.,std::min(f.lasts,b.loadMJ/need)), strip=2*f.seenM/1000;      // a find that lasts is camped at, a load feeds for days
    const double area=n*need/std::max(f.dayMJ*kReach,1e-12), far=std::sqrt(area/3.14159265358979)*2/3;
    // Abreast, everyone within call of the next, and together again to share: the wider they go, the more of the day that takes. From a home everyone goes his own way.
    const double wide=std::min((n-1)*std::min(strip,2*b.hearsM/1000),b.kmDay*.5);
    o.walked=b.still ? 0 : w.home ? std::min(1.,2*far/std::max({b.kmDay,b.goes,1e-9})/days) : wide/2/std::max({b.kmDay,b.goes,1e-9})/days;
    const double sweep=b.still ? 3.14159265358979*strip*strip/4 : (w.home ? strip : (strip+wide)/n)*std::max(b.kmDay,b.scouts)*(1-o.walked);
    const double able=(f.strength>0 ? 1-ebb(n*b.kg/f.strength) : 1)/(1+f.shy*(n>2 ? n-2 : 0)), finds=left*f.dayMJ/f.findMJ*f.stays*sweep*able*f.gets;
    const double hands=n*need*kMost*std::max(f.lasts,1.), of=hands/f.findMJ, worth=f.findMJ*(of>50 ? 1 : of/(1+of)); const double got=finds*worth; o.eats=got/(1+got/(kMost*need));
    // What is lost among them.
    const double r=std::clamp(w.one ? b.kin : n<=2 ? .5 : .5*2/n,0.,1.), known=std::min(1.,b.knows/n), shared=f.findMJ/(f.findMJ+need*std::max(1.,f.lasts)); o.quarrel=n<=2 ? 0 : (1-r)*shared*kQuarrel*ln(n/2)*(1-known*(1-kKnown)); o.eats*=std::max(0.,1-o.quarrel);
    // Luck: no find in as many days as they can wait. Stores of a home make the wait longer.
    const double waits=b.fatDays+(w.home ? std::min(f.keeps,30.) : 0)+std::min(f.lasts,f.findMJ/(n*need)), misses=ebb(n*finds*waits); o.starve=std::min(5.,good/std::max(waits,1.)*misses);
    // The lean season: laid by, or on their own fat, or walked away from.
    double spare=o.eats; if (f.leanDays>b.fatDays) { const double days=f.leanDays-b.fatDays, walk=f.elsewhereKm/std::max(std::max(b.kmDay,b.goes)*.7,1e-9); if (w.home) { if (f.keeps<days) o.starve+=5*(1-f.keeps/days); else spare=o.eats*good/(good+days); } else if (walk<days && !b.still) spare=o.eats*(1-2*walk/365); else o.starve+=5*(1-b.fatDays/f.leanDays); }
    // Danger, shared out and stood up to.
    const double seen=1/std::sqrt(std::max(1.,n/2)), stand=1/(1+n*b.kg/(2*std::max(land.danger.foeKg,1e-9))); o.hunted=land.danger.lost*seen*stand*(w.home ? 1-b.shuts : 1);
    o.deaths=1/b.lives+o.starve+o.hunted+kIll*(w.home ? ln(std::max(1.,n/2)) : 0);
    // One mother: those who stay raise their sisters only as long as she lives; after her the young of a sister, half as near. She sits safe at home, so where the others die early they never see her end.
    double envy=0; if (w.one) { const double hers=1/b.lives+o.hunted*(w.home ? .1 : 1), sees=ebb(hers*b.grown)*o.deaths/(o.deaths+hers), near=b.kin*sees+b.kin*.5*(1-sees); envy=kRival*std::max(0.,1-near/.5); spare*=1-envy; o.quarrel=1-(1-o.quarrel)*(1-envy); }
    // Young out of what is left over, no more than mothers can bear. Who walks on carries them; what one mother does not find she is given.
    const double raise=b.kg*kFlesh+need*365*(b.feeds<0 ? b.grown : b.feeds)*.45, lift=w.home || b.follows ? 1 : 1/(1+.25*b.kg*7/std::max(b.loadMJ,1e-9)); const double spareMJ=(spare/need-1)*need*365*lift, most=pow(b.kg,.75)*b.pace/std::max(b.bornKg,1e-12);
    const double dies=1-ebb(o.deaths*b.grown*.6+.35); o.births=spareMJ<=0 ? spareMJ/(need*365) : std::min(spareMJ/raise,(w.one ? kFed*most/n : most/2))*(1-dies); return o;
}

/// All of them for one grown: with the young that live and half of those who will not.
inline double heads(const Sum& y, const Body& b) { return 1+std::max(0.,y.births)*b.grown*1.4; }

/// The least share of the food that they can live on, over 1: they cannot live there.
inline double least(const Land& land, const Body& b, const Way& w) {
    if (year(land,b,w,1).grows()<0) return 2;
    double a=0, c=1; for (int i=0;i<40;++i) { const double m=(a+c)/2; (year(land,b,w,m).grows()<0 ? a : c)=m; } return c;
}
struct Found { Way way; double left=2; bool lives=false; Sum year; double perKm2=0; std::vector<std::pair<Way,double>> tried; };      // perKm2: grown ones; tried: the best of each kind, for whoever wants to know why not another
inline constexpr int kSizes=33;
inline double size(int i) { return i==0 ? 1 : i==1 ? 2 : std::floor(2*pow(2,(i-1)*.5)+.5); }
inline Found best(const Land& land, const Body& b) {
    Found o; for (int kind=0;kind<4;++kind) { Way at; double low=2; for (int i=0;i<kSizes;++i) { const Way w{size(i),(kind&1)!=0,(kind&2)==0}; if (w.one && w.n<4) continue; if ((b.still || b.roots) && !w.home) continue; const double l=least(land,b,w); if (l<low*(1-1e-6)) { low=l; at=w; } } o.tried.push_back({at,low}); if (low<o.left*(1-1e-6)) { o.left=low; o.way=at; } }
    o.lives=o.left<=1; if (o.lives) { o.year=year(land,b,o.way,o.left); o.perKm2=land.food.dayMJ*kReach*(1-o.left)/std::max(b.needMJ,1e-12); } return o;
}

// ---- where the numbers come from for one who thinks: the land he awoke on and his own body

/// The land: what grows in a year, dry grams on a square metre; how long nothing grows; whether cold does it or drought; how far it is to where it grows meanwhile.
struct Ground { double nppGm2=800, rainMm=800, meanC=15, leanDays=0, yearDays=365; bool cold=false; double elsewhereKm=300;
    // What the planet itself says of its food and beasts (Larder.h); below 0: nobody has said, then shares of what grows as on the Earth. MJ on a square kilometre in a day; km a day.
    double handMJ=-1, gameMJ=-1, leafMJ=-1, herdMJ=-1, fieldMJ=-1, preyKg=-1, foeKg=-1, foes=1, rideKm=-1, packKg=-1, led=0, ledMJ=0, ledLean=0; bool ledCold=false; double ridden=0; double airKg=1.2, airPa=1.013e5; bool water=false; };      // ridden: how many times its wild weight a tame beast has to be before it bears one of them, 0: nobody has said; hand: what one kind that eats seeds and fruit finds; herd, field: what tame beasts and sown ground give; foes: hunters against those of the Earth; ride, pack: how far a tame beast carries one of them, and what besides, 0: none can; led: share of the land to which water is led, ledMJ: what sown ground gives there, ledLean, ledCold: its season without growth, which is the cold one only; airKg, airPa: of a cubic metre and of the air, for whoever calls in it; water: they call in water
enum class Eats { mixed, meat, leaves, herds, fields };      // the last two are learnt: the milk and flesh of beasts that eat what they cannot, and what they sow
/// Of a grown one. eggKg: a new-born; care 0..1: how long it is looked after (Lives.h).
struct Who { double kg=65, eggKg=3.3, care=1, grown=16, lives=60, kin=.5; Eats eats=Eats::mixed; bool warm=true, wings=false, digs=false, still=false; double headM=0; bool shows=false; };      // headM: height of the head, 0: such a one as the body can feed; shows: speaks by light, colour or gesture
inline double ramp(double a, double b, double v) { const double t=std::clamp((v-a)/(b-a),0.,1.); return t*t*(3-2*t); }

// GIVEN(larder): of what grows a hundredth of a hundredth is roots, fruit and seeds that a clever hand finds, twice that is game, two hundredths are leaves fit to eat. In dry lands plants keep their food in few large roots that wait for years,
// in wet ones in many small fruits that rot (Jarvis 1994; Hadza, San and Ache as counted). Roots and nuts last three months of the lean season, game half a year.
// GIVEN(tamed): herds give fifteen, fields three hundred times what the wild land gives to hand (counts of herders and first farmers); who has herds rides at sixty kilometres a day, five times the load goes with him, and one on a beast fights as two on foot.
// GIVEN(bred): who keeps beasts makes them heavier, e times in two thousand years: 500 darwins, less than pigs and dogs under breeders of our time (700 to 7000 over a century), for nobody then chose with a scale; eight times the wild weight is the end of it.
inline constexpr double kBred=2000, kGrown=8; inline constexpr double kRide=60, kPack=5, kMounted=2, kHoofDays=1500;
/// The tame beasts of who has kept them for so many years: none is ridden before it has grown to bear a rider.
inline void bred(Ground& g, double years) { if (g.ridden<=0) return; const double x=years>=1e5 ? kGrown : std::min(kGrown,dmath::exp(std::max(years,0.)/kBred)); if (x<g.ridden) g.rideKm=0; g.packKg*=pow(x/kGrown,.75); }
inline Food larder(const Ground& g, const Who& w) {
    Food f; const double MJ=g.nppGm2*1e6*.017/std::max(g.yearDays,1.), dry=ramp(700,120,g.rainMm), open=ramp(1300,300,g.nppGm2), size=w.kg/65; f.elsewhereKm=g.elsewhereKm; f.keeps=g.cold ? 1000 : 15+185*dry;
    if (w.eats==Eats::meat) { const double prey=g.preyKg>0 ? g.preyKg : 100*size; f.dayMJ=g.gameMJ>=0 ? g.gameMJ : MJ*2e-4; f.findMJ=7*prey; f.stays=3000; f.lasts=g.cold ? 30 : 4; f.seenM=50+1000*open; f.gets=.004+.03*(1-open); f.strength=2.5*prey; f.shy=1-open; f.leanDays=std::max(0.,g.leanDays-180); }
    else if (w.eats==Eats::leaves) { f.dayMJ=g.leafMJ>=0 ? g.leafMJ : MJ*.02; f.findMJ=30+3e5*dry*open; f.stays=20; f.lasts=2+6*dry; f.seenM=60+6000*open*dry; f.leanDays=std::max(0.,g.leanDays-30); f.keeps=g.cold ? 200 : 60; }
    else if (w.eats==Eats::herds) { f.dayMJ=g.herdMJ>=0 ? g.herdMJ : MJ*1.5e-3; f.findMJ=3000+1e5*dry*open; f.stays=30; f.lasts=10; f.seenM=300+5000*open; f.leanDays=std::max(0.,g.leanDays-60); f.keeps=60; f.elsewhereKm=300; }      // nobody carries hay for a herd: where nothing grows for long it has to go
    else if (w.eats==Eats::fields) { const double grows=ramp(150,600,g.rainMm)*ramp(-2,8,g.meanC); f.dayMJ=g.fieldMJ>=0 ? g.fieldMJ : MJ*.03*grows; f.findMJ=5000; f.stays=60; f.lasts=30; f.seenM=1000; f.leanDays=std::max(120.,g.leanDays); f.keeps=g.cold ? 1000 : 400; }
    else { f.dayMJ=g.handMJ>=0 ? g.handMJ : MJ*1e-4; f.findMJ=20+600*dry*dry; f.stays=15+3000*dry*dry; f.lasts=3+60*dry; f.seenM=40+20*open; f.leanDays=std::max(0.,g.leanDays-90); }
    return f;
}
// GIVEN(threat): of lone ones of our weight one in ten is taken in a year in rich lands, of smaller ones more, by beasts of twice their weight.
inline Danger threat(const Ground& g, const Who& w) { return {.10*pow(65/std::max(w.kg,1e-9),.25)*(.3+.7*ramp(100,1200,g.nppGm2))*g.foes,g.foeKg>0 ? g.foeKg : 2*w.kg}; }
/// The brain a head can hold and a body can feed, kg.
// GIVEN(brain): a head of 23 cm holds 1.4 kg; 17 % of the food of those who think goes into it; a brain of m kg takes 15.5 m^0.86 W (Karbowski 2007).
inline constexpr double kWords=6;      // dB over the noise at which half of the words are told apart, as in Senses.h
inline double brainKg(double headM, double needMJ) { const double fed=pow(.17*needMJ/.0864/15.5,1/.86); return headM>0 ? std::min(fed,115*headM*headM*headM) : fed; }
/// How many others one tells apart: neurons of the bark grow as the 0.92 of its weight (Herculano-Houzel 2014), those one knows as the 3/4 of them.
// GIVEN(kept-in-mind): a hundred and fifty for 1.25 kg (Dunbar 1992; Lindenfors 2021 finds anything from 4 to 520 in the same apes); the 3/4 is the way from macaque over chimpanzee to us.
inline double acquainted(double brain) { return std::max(2.,150*pow(brain/1.25,.69)); }
/// How far a call is understood, m: loudness, pitch, the noise of the wind and what the air swallows are those of Senses.h, at the pitch that carries furthest; leaves swallow the rest.
// GIVEN(leaves): in a hundred metres a wood takes 7 dB of a deep call, open ground 1.
inline double called(double kg, double airKg, double airPa, double open, bool water) {
    if (!water && airKg<=1e-4) return 1; using namespace senses; Site s; s.water=water; s.air=water ? 1025 : airKg; s.bar=std::max(airPa,1.)/101325; s.sound=water ? 1500 : std::sqrt(1.4*std::max(airPa,1.)/airKg); const double size=std::max(kg,1e-9), low=water ? 300*power(size,-.2) : 600*power(size,-.4)*power(airKg/1.2,-.125), dB=(water ? 110 : 72)+7*lg(size)+detail::loudness(s)-kWords; double far=1;
    for (int k=0;k<=12;++k) { const double hz=low*power(1.35,k); if (hz>25000) break; far=std::max(far,detail::reaches(dB-1.6*k,detail::noise(s,hz),detail::swallows(s,hz)+(water ? 0 : (.07-.06*open)*power(hz/500,.3)))); } return far; }
/// How far a sign is seen that one gives with his body: a patch a quarter as long as he is, a two-hundredth of its distance wide; among trees no further than forty metres.
// GIVEN(sign): these three numbers.
inline double shown(double kg, double open) { return std::min(.25*1.6*pow(std::max(kg,1e-9)/65,1./3)*200*(1+4*open),40+1e4*open*open); }
// GIVEN(slow-young): his large brain makes his young grow at three tenths of the pace of other beasts.
inline Body body(const Who& w, const Ground& g={}) {
    Body b; const double size=w.kg/65; b.kg=w.kg; b.needMJ=9.5*pow(size,.75)*(w.warm ? 1 : .5); b.loadMJ=150*pow(size,.67)*(w.wings ? .3 : 1); b.kmDay=14*pow(size,.2)*(w.wings ? 4 : 1); b.fatDays=30*pow(size,.25)*(w.warm ? 1 : 2); b.lives=w.lives; b.grown=w.grown; b.kin=w.kin;
    b.feeds=w.grown*std::clamp(w.care,.1,1.)*(w.eats==Eats::leaves ? .4 : 1); b.bornKg=w.eggKg*(1+2*pow(w.care,4)); b.pace=.3; b.knows=acquainted(brainKg(w.headM,b.needMJ)); { const double open=ramp(1300,300,g.nppGm2); b.hearsM=w.shows ? shown(w.kg,open) : called(w.kg,g.airKg,g.airPa,open,g.water); } b.shuts=w.digs ? .8 : .4; b.still=w.still; b.roots=w.eats==Eats::fields; b.follows=w.wings; if (w.eats==Eats::herds && !w.wings) { b.follows=true; if (g.rideKm<0) { b.rides=kRide; b.loadMJ*=kPack; } else { b.rides=b.scouts=g.rideKm; b.loadMJ+=std::max(g.packKg,0.)*7; } } return b;      // whom a mother gives milk she feeds till it weighs three times as much
}
/// A land of the middle of a planet, for whoever has no map of it: what grows by warmth and rain (Lieth 1975, the Miami sum), how long the lean season is by the tilt and the rain. Lives.h, which has the map, reads its own cell instead.
// GIVEN(mean-land): at forty degrees the year swings by half a degree for each degree of tilt either way; under seven hundred millimetres up to eight months are dry.
inline void lean(Ground& g, double swingC) {
    if (swingC<=0) { g.leanDays=0; g.cold=g.meanC<4; return; } const double x=std::clamp((4-g.meanC)/std::max(swingC,.1),-1.,1.), cold=.5+.5*x*(1.2-.2*x*x), dry=.66*ramp(900,150,g.rainMm);      // close to the arc cosine, and the same on every machine
    g.cold=cold>=dry; g.leanDays=std::max(cold,dry)*g.yearDays; g.elsewhereKm=g.cold ? 2500 : 300;
}
inline Ground mean(double meanC, double rainMm, double tiltDeg, double yearDays) {
    Ground g; g.rainMm=rainMm; g.meanC=meanC; g.yearDays=yearDays; g.nppGm2=std::max(20.,3000*std::min(1/(1+dmath::exp(1.315-.119*meanC)),1-ebb(.000664*rainMm))); lean(g,.5*std::min(tiltDeg,180-tiltDeg)); return g;
}
inline Land land(const Ground& g, const Who& w) { return {larder(g,w),threat(g,w)}; }

// ---- others who have something

/// Those who could be robbed, and what one of them has: laid by for the lean season, or on the hoof.
struct Prey { Found way; double kg=65, needMJ=9.5, storeMJ=0, hoofMJ=0, spare=0, force=1, open=0, fast=0, goodsMJ=0, goodsLoad=0, handMJ=0; };      // spare: share of what he eats that he can lose every year and still leave two children; force: of one against one on foot; open: the same for those out in the fields and with the beasts, whom no wall helps, 0: as at home; fast: km a day at which they leave with all they have, 0: they have a home to stay by; goodsMJ: things of each of them worth carrying off, goodsLoad: as much of them as one robber carries, handMJ: a captive, all as food the robber would have found in the time they save him
inline double forceOf(const Who& w, const Ground& g={}) { return w.kg*(w.eats==Eats::herds && g.rideKm!=0 ? kMounted : 1); }
inline Prey prey(const Land& l, const Body& b, const Found& f, const Who& w, const Ground& g={}) {
    Prey p; p.way=f; p.kg=b.kg; p.needMJ=b.needMJ; p.force=forceOf(w,g); p.fast=f.way.home ? 0 : b.kmDay*1.6+b.rides*.5; if (!f.lives) return p; if (w.eats==Eats::herds) p.hoofMJ=b.needMJ*kHoofDays; else p.storeMJ=f.way.home ? b.needMJ*std::min(l.food.leanDays,l.food.keeps) : 0;
    p.spare=std::clamp(1-b.needMJ/std::max(year(l,b,f.way,1).eats,1e-9),0.,.25); return p;
}
/// goods: MJ of things, folk: captives, for one of them from one raid; each: MJ a day while they are out, the dead reckoned in; loot: MJ of food one of them brings home from one raid; days: there and back; many: how many go; share: of their food that is taken; ends: whether the others give, fight or are left alone.
struct Taking { bool pays=false; double each=0, own=0, loot=0, goods=0, folk=0, share=0, days=0, many=0, wins=0; strife::Ends ends=strife::Ends::Peace; double gives=0; };
// GIVEN(robbers): those who know one another go out together, or those who obey one word; of a hundred who rob their like one falls (Mathew and Boyd 2011, the Turkana), twice as many where the robbed know their home and come after them; one drives off three beasts, two lead one captive, and of a village one in four is caught.
inline constexpr double kFalls=.011, kDrives=4000;
/// Whether it feeds one of `a` better to rob those of `b`, who live km away, than to find his own. dealing: MJ a day that honest exchange with them brings him, for it ends then. perOne: how many of b there are for one of a.
inline Taking raids(const Who& who, const Body& a, const Found& own, const Prey& b, double km, double dealing=0, double perOne=1, double arms=0, double obey=0, bool hidden=false) {      // arms: worth of one of a in a fight, 0: as his body has it; obey: how many go where one word sends them; hidden: nobody can come after them, for the sea lies between
    Taking t; if (!own.lives || !b.way.lives || a.still || b.storeMJ+b.hoofMJ+b.goodsMJ+b.handMJ<=0) return t; const double theirs=b.way.way.n; t.days=2*km/std::max(a.kmDay*1.6,a.rides)+1; t.own=own.year.eats+dealing;
    const double child=(a.kg*kFlesh+a.needMJ*365*a.grown*.45)*std::max(a.worth,1.), back=own.way.home && !hidden ? 2 : 1;
    // Those with no home to stay by go away from whoever is slower: he sweeps less land in the days he has.
    const double pace=std::max(a.kmDay*1.6,a.rides), met=b.fast>pace ? pace*pace/(b.fast*b.fast) : 1;
    // Into the village, for what lies there; or no farther than the fields and the herds outside it.
    for (int out=0;out<(b.open>0 ? 2 : 1);++out) for (double m=4;m<=std::max({4.,a.knows,obey});m*=1.5) {
        const double p=strife::wins(m*(arms>0 ? arms : forceOf(who)),theirs*(out ? b.open : b.force)), goods=out ? 0. : std::min(b.goodsLoad,theirs*b.goodsMJ/m), folk=b.handMJ>0 ? std::min(.5,theirs*.25/m)*p*met : 0, food=((out ? 0. : std::min(m*a.loadMJ*(b.goodsLoad>0 ? 1-goods/b.goodsLoad : 1),theirs*b.storeMJ))+std::min(m*kDrives,theirs*b.hoofMJ))*p*met/m, each=(food+goods*p*met+folk*b.handMJ-kFalls*back*2*(1-p)*child)/t.days;
        if (each>t.each) { t.each=each; t.loot=food; t.goods=goods*p*met; t.folk=folk; t.many=m; t.wins=p; } }
    t.pays=t.each>t.own; if (!t.pays) return t; const double fed=perOne*b.spare*b.needMJ/std::max(a.needMJ,1e-9); t.share=fed/(1+fed);      // so much there is to take for each of them, against what he would find himself
    // Both know who is stronger the better the more openly they live: whoever walks on is seldom counted.
    const double blind=strife::kBlind*(own.way.home ? .25 : .5); strife::Quarrel q; q.prize=t.each*t.days; q.costA=t.own*t.days+kFalls*back*2*(1-t.wins)*child; q.costB=kFalls*2*t.wins*child*theirs/std::max(t.many,1.); q.thinksA=t.wins*(1+blind*(1-t.wins)); q.thinksB=t.wins*(1-blind*(1-t.wins)); const auto v=strife::judge(q); t.ends=v.ends==strife::Ends::Peace ? strife::Ends::War : v.ends; t.gives=v.gives; return t;
}
/// What an honest exchange is worth to one of a, MJ a day: what lies on one side cheap and on the other dear, less the way. Goods of one kind are not worth the walk.
// GIVEN(exchange): a fifth of what one eats could just as well be of the other kind.
inline double dealing(const Who& who, const Who& other, const Body& a, const Found& own, const Found& theirs, double km) {
    if (who.eats==other.eats || !own.lives || !theirs.lives) return 0; const double cheaper=std::fabs(ln(own.left/std::max(theirs.left,1e-9))), way=2*km/std::max(a.kmDay,a.rides)*a.needMJ/std::max(a.loadMJ,1e-9); return std::max(0.,.2*a.needMJ*(std::min(cheaper,1.)-way)*.5);
}
/// The learnt way that feeds most on this land; who feeds more to the square kilometre crowds out the others.
struct Living { Eats eats=Eats::mixed; Found found; double on=1; };      // on: share of the land they live on, less than 1: along the water that is led to the fields
inline Living living(const Ground& g, Who w, bool tames=true) {
    Living o{w.eats,best(land(g,w),body(w,g))}; if (tames) for (Eats e:{Eats::herds,Eats::fields}) { w.eats=e; if (larder(g,w).dayMJ<=0) continue; const auto f=best(land(g,w),body(w,g)); if (f.lives && (!o.found.lives || f.perKm2>o.found.perKm2)) o={e,f}; }
    // Where a river brings water into a dry land the fields lie along it, and all who live off them.
    if (tames && g.led>0 && g.ledMJ>std::max(g.fieldMJ,0.)) { auto wet=g; wet.fieldMJ=g.ledMJ; wet.leanDays=g.ledLean; wet.cold=g.ledCold; w.eats=Eats::fields; const auto f=best(land(wet,w),body(w,wet)); if (f.lives && (!o.found.lives || f.perKm2*g.led>o.found.perKm2*o.on)) o={Eats::fields,f,g.led}; }
    return o;
}
/// Those who are known to live in this one way, whatever else their land could feed.
inline Living lived(Ground g, Who w, Eats e) { const bool wet=e==Eats::fields && g.led>0 && g.ledMJ>std::max(g.fieldMJ,0.); if (wet) { g.fieldMJ=g.ledMJ; g.leanDays=g.ledLean; g.cold=g.ledCold; } w.eats=e; return {e,best(land(g,w),body(w,g)),wet ? g.led : 1}; }
} // namespace aiverse::genesis::society
