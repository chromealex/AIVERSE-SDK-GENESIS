#pragma once
// GENESIS, descent: which bodies stay. A planet gives places, food and physics; the first animal is a drop of flesh without limbs, bones or eyes; children differ a
// little from their parents (Embryo.h); who leaves more grown children than die takes the place. Every kind but the first has a forebear, so all of a planet are kin.
//
//   const auto world=descent::world(environment);          // bodyplan::Environment, the planet as the rest of the model knows it
//   auto d=descent::Descent(world,seed); d.run(700000);      // tries that many children; half a minute or so on one core
//   const auto tree=descent::tree(d); const auto body=descent::body(d,number);      // Flesh.h
//
// What a body can do is reckoned from its rods and never from a name:
//   stands   the feet are the ends of whatever reaches lower than the trunk; the middle of the mass must lie over them; the moments at every joint against the
//            muscle beside it, the stress in the hard parts against their strength
//   walks    the harder the muscles can push, the shorter a foot may stay down (Weyand et al. 2000), but no shorter than a muscle needs to pull and let go, 12 ms when warm; the heavy run out of breath before they are at full speed (Hirt et al. 2017); the cost is the force over the time it is needed (Kram & Taylor 1990)
//   swims    drag of the skin and of the form against what pushes water, body or sheets of skin
//   flies    induced, parasite and profile power (Pennycuick 2008) against the muscle at the roots of the sheets
//   eats     what it reaches and finds, no more than its gut works through (Demment & Van Soest 1985)
//   breathes through the skin as far as that goes, then with gills in water or lungs in air
//   leaves   grown children in a lifetime: food above need, over the flesh of a child, times those who live to grow up. Deaths: McCoy & Gillooly 2008, those eaten,
//            those broken, those dried out
// Kinds share the food of a place and eat one another; a child that lives from something else than its parent founds a kind of its own (adaptive dynamics: Geritz et al. 1998).
#include "BodyPlan.h"
#include "Climb.h"
#include "Embryo.h"
#include "Salts.h"
#include "Skeleton.h"
#include <cstring>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <memory>

namespace aiverse::genesis::descent {
using embryo::Bit; using embryo::Genome; using embryo::Small; using embryo::Whole; using embryo::power; using embryo::kPi; using soma::Realm; using soma::V;

// ---- The planet ---------------------------------------------------------------------------------------------------------------------------------------
// GIVEN(foods): seven sorts of food with what they hold, how much of it a gut that suits them keeps and how long it takes; by the plants of the planet (PlantPlan.h).
enum Food : int { motes, film, soil, grass, leaves, seeds, flesh, roots, foods };      // motes: what floats; film: slime and weed on rock; soil: what is dead in the ground; roots: starch that plants keep there, bulbs and tubers
struct Fare { double joule, kept, days, stock, suits, tough; };                    // J/kg wet; share kept; days in the gut at 37 degrees; J/m2 when nobody eats (motes: J/m3); which gut suits it, -1 meat .. 1 leaves; how much it asks of hard mouths
// GIVEN(nuts): half of the food in seeds is in ones above .3 g where trees stand and above 3 mg in the open; by the plants of the planet, who choose their seed (Verdure.h).
/// The heaviest seed a body opens: no heavier than itself, and its teeth have to break the shell, 480 N for a hazelnut of 3.4 g in its shell (Valentini et al. 2006) and by its section for others: 32 N for a sunflower's of .06 g, measured 35 to 65.
inline double nuts(double kg, double bite) { return std::min(kg,3.4e-3*power(std::max(bite,0.)/480,1.5)); }
/// Share of the food in seeds that lies in ones of up to `kg`: masses in one place spread by ten times to either side of the middle.
inline double opens(double kg, double middle) { const double x=power(std::max(kg,1e-30)/middle,.79); return x/(1+x); }
inline constexpr Fare kFare[foods]{{3e6,.70,.3,3e3,-.4,0},{2e6,.50,.6,1.5e5,.3,.2},{8e5,.09,.05,3e5,.35,0},{4e6,.50,2.2,2e6,.9,.8},{5e6,.45,2.2,2e6,.75,.6},{1.2e7,.80,.7,3e4,.1,.5},{6e6,.85,.5,0,-.8,.4},{4e6,.80,1,1e5,.2,.3}};
// GIVEN(stores): 25 g of bulbs and tubers a m2 where rain fails for a part of the year, and half of them grow back in one. Measured, in the wet: 5 to 16 g of edible ones on average in the Cape, 5 cm deep and 19 g each, up to 500 in the best spots (Singels et al. 2015); 55 to 118 in the sand of the Kalahari, some of them a metre deep
// (Lovegrove 1987). In woods and where it never rains a quarter; by the plants of the planet (fodder::Belt::storeKg).
// GIVEN(digging): dry ground gives way at half a megapascal, and a claw or nail brings the force of the foot to a tenth of its section; it must be hard to do so. A snout does half as well. What the work costs is left out: 20 kg of ground at 1 kJ each for a kilogram that holds four thousand (Vleck 1979 for the kilojoule, from memory).
inline constexpr double kGround=5e5, kClaw=.1;
inline constexpr double kStores=1e5*.5/3.156e7;

// Of the seven only soil is swallowed with everything it lies in: worms take 1 to 2.5 times their weight of it a day where it is mild and 7 to 10 in the tropics (Lavelle), a twenty-fifth of it once alive, and keep 2 to 18 in a hundred of that. So a gut full of soil holds the less, the more others have been there before.
inline double thins(int food, double stock) { return food==soil ? stock : 1; }

struct Place { Realm realm=Realm::open; const char* name=""; double share=0, C=15, light=1, depth=0, dry=0, tall=0, current=0; std::array<double,foods> gives{}; int belt=0, land=0; double day=0, year=0, nut=0; };      // nut: kg, of the seeds and fruit here half of the food is in heavier ones; land: which of the lands, 0 in water and on its edge; day, year: how much warmer noon and summer are than the mean, C; share of the planet; light: of an Earth noon; depth: m of water; dry 0..1; tall: m, of what grows; gives: W/m2 that grow back and can be eaten
struct World { double g=9.81, air=1.2, airMu=1.8e-5, oxygen=.21, light=1; std::vector<Place> places; double lime[2]{1,1}, phosphate[2]{1,1}; };       // oxygen: atm; lime, phosphate: how easily a body comes by them on land and in the sea, 1 as on Earth (Salts.h)
/// Lands apart from each other, each with the same belts. The maps that Globe.h draws for a planet like the Earth have three pieces of more than a hundredth of the globe, for seas from .7 to .9 of it, and less than one where hardly any land is left.
// GIVEN(lands): where more is dry all land hangs together, but there distance keeps kinds apart as the sea does (the Earth has eight such realms, Udvardy 1975), so three as well; by the map of the planet, `apart` in world(). More of them give more kinds and take longer.
inline int lands(double sea) { return sea>.95 ? 1 : 3; }
inline bool wet(Realm r) { return r==Realm::open || r==Realm::bed; }

/// The places of a planet. Growth on land after Lieth's Miami model, in the sea 140 g of carbon a m2 and year at our light (Field et al. 1998); a tenth to a half of it is eaten.
inline World belt(const bodyplan::Environment& e, double warmer, double part, int number, int many);
/// Three belts of the planet: hot, mild and cold; a tidally locked or airless one has the same three round its day side.
/// `apart`: how many lands it has, if somebody has its map; otherwise as many as such planets have.
inline World world(const bodyplan::Environment& e, double ageGyr=4.5, int apart=0) {
    const int many=apart>0 ? apart : lands(double(e.ocean_permille)/1000); World w=belt(e,8,.50,0,many); for (bool sea:{false,true}) { const auto s=salts::look(e,ageGyr,sea); w.lime[sea]=s.lime; w.phosphate[sea]=s.phosphate; } for (const auto& p:belt(e,-3,.35,1,many).places) w.places.push_back(p); for (const auto& p:belt(e,-22,.15,2,many).places) w.places.push_back(p); return w; }
inline World belt(const bodyplan::Environment& e, double warmer, double part, int number, int many) {
    World w; const double T=double(e.temperature_C)+warmer, K=T+273.15, sea=double(e.ocean_permille)/1000, rain=double(e.rain_mm); w.g=9.80665*double(e.gravity_mg)/1000; w.air=double(e.pressure_Pa)*double(e.molar_mg)*1e-6/(8.314*K); w.airMu=1.8e-5*std::sqrt(K/288); w.oxygen=double(e.pressure_Pa)/101325*double(e.oxygen_permille)/1000; w.light=double(e.light_permille)/1000;
    const double lit=w.light/(w.light+.3)*1.3, warm=3000/(1+dmath::exp(1.315-.119*T)), wetness=3000*(1-dmath::exp(-.000664*rain)), land=std::min(warm,wetness)*lit*1.8e4/3.156e7, water=.17*lit*std::clamp((T+4)/12,.15,1.2);      // W/m2
    const double open=1-sea, dry=std::clamp(1-rain/1500,0.,1.), woods=std::clamp((rain-500)/1200,0.,.75)*std::clamp((T+2)/8,0.,1.), sterile=std::clamp((350-rain)/350,.05,.9);
    // GIVEN(swings): noon is 3 to 8 degrees above the mean, half of that under trees; summer 2, 10 and 16 in the three belts, or by the planet's own swing; by its axis, air and seas.
    const double seasons=e.locked ? 0 : (e.swing_C>0 ? double(e.swing_C)/10 : 1)*(number==0 ? 2 : number==1 ? 10 : 16);
    const auto put=[&](Realm r, const char* n, double share, double C, double light, double depth, double dryness, double tall, double current, std::array<double,foods> gives) { const bool ground=r==Realm::ground || r==Realm::crowns; if (share>.001) for (int l=ground ? 1 : 0;l<=(ground ? many : 0);++l) { Place q{r,n,share*part/(ground ? many : 1),C,light,depth,dryness,tall,current,gives,number,l}; if (ground || r==Realm::shore) { const double k=ground ? 1 : .5, shade=tall>5 ? .5 : 1; q.day=e.locked ? 0 : k*shade*(3+5*dryness)*std::sqrt(std::clamp(double(e.day_hours)/24,.1,20.)); q.year=k*seasons; } q.nut=tall>5 ? 3e-4 : 3e-6; w.places.push_back(q); } };
    const double cool=std::max(T,-1.);
    if (sea>.02) {
        put(Realm::open,"open water",sea*.92,cool,w.light*.5,30,0,0,.05,{water*.5,0,0,0,0,0,0});
        put(Realm::bed,"shallow bed",sea*.08,cool,w.light*.3,8,0,.3,.10,{water*1.0,water*1.2,water*.8,water*.3,0,0,0});
        put(Realm::bed,"deep bed",sea*.6,std::min(cool,4.),1e-9,3000,0,0,.03,{water*.012,0,water*.03,0,0,0,0});
        put(Realm::shore,"shore",std::min(.03,sea*open*.2+.004),T,w.light,.3,.1,.5,.15,{water*.6,water*1.0+land*.1,land*.2,land*.15,0,0,0}); }
    if (open>.005) {
        put(Realm::ground,"woods",open*woods*(1-sterile),T,w.light*.05,0,dry*.5,25*std::sqrt(9.81/std::max(w.g,1.)),0,{0,land*.02,land*.12,land*.03,land*.014,land*.008,0,kStores*.25*std::min(1.,land/.2)});
        // GIVEN(storeys): a sixth of the leaves of a wood and a quarter of its fruit are within reach of the ground or lie on it, the rest is up in the crowns, a place of its own over the same land; by the trees of the planet.
        put(Realm::crowns,"crowns",open*woods*(1-sterile),T,w.light*.5,0,dry*.7,25*std::sqrt(9.81/std::max(w.g,1.)),0,{0,land*.01,0,0,land*.066,land*.022,0});
        put(Realm::ground,"open land",open*(1-woods)*(1-sterile),T,w.light,0,dry,.5,0,{0,land*.005,land*.10,land*.22,land*.02,land*.03,0,kStores*(.25+.75*std::min(1.,2*dry))*std::min(1.,land/.2)});
        put(Realm::ground,"barrens",open*sterile,T,w.light,0,std::max(dry,.8),.2,0,{0,land*.004,land*.03,land*.05,land*.01,land*.02,0,kStores*std::min(1.,land/.2)}); }
    return w; }

// ---- What a body can do in a place ---------------------------------------------------------------------------------------------------------------------
inline constexpr double kPull=3e5;          // Pa, muscle
inline constexpr double kWork=.22;          // share of food energy that muscle turns into work
/// Speed of life against 20 degrees: .65 eV (Gillooly et al. 2001); above some 43 degrees flesh comes apart.
inline double pace(double C) { if (C<-1) return 1e-3; const double K=C+273.15; return dmath::exp(7543.*(1/293.15-1/K))/(1+dmath::exp((C-43)*.7)); }
/// Hard stuff by its mineral: antler 9 GPa, femur 20 GPa (Currey et al.); cuticle 9 GPa, 70 to 100 MPa.
inline double strong(double mineral, bool chitin) { return chitin ? 9e7+2e7*mineral : 3e7+3.2e8*mineral*(1-.45*mineral); }
inline double stiff(double mineral, bool chitin) { return chitin ? 9e9*(.6+.8*mineral) : 5e8+2.9e10*power(mineral,2.2)*1.6; }
/// Steps of growth between leaving the parents and being grown, even in the logarithm of the mass.
inline constexpr int kAges=3;

struct Trait {
    double kg=0, C=15, pace=1, frail=0, quick=.25, awake=1, restW=0, fedW=0, needW=0, oxygenW=0, area=0, gutKg=0, brainKg=0, inside=1;
    double height=0, walk=0, run=0, swim=0, fly=0, glide=0, go=0, best=0, cost=0, load=1, stress=0, break_=0; int feet=0; bool stands=false; std::uint64_t steps=0;      // height: from the ground to the roots of its legs; go: speed of its days; best: its fastest; cost: J/kg/m; load: share of the muscle that standing takes; stress: standing, share of the strength; steps: a bit for every limb of Small that reaches the ground; pace: mean speed of its life; quick: of its muscles when it is warmest, 1 at 37 degrees; awake: share of the time that is warm enough for it
    double crop=0, maw=0, holds=0, legs=0, digs=0, sight=0, near=0, bite=0, tough=0, mouth=0, hardMouth=0, reach=0, filter=0, length=0, climbs=0, roost=0, fedY=0, growsY=0, atOnce=1, costs=1, dries=0, sheds=0, cool=1, turn=1, lifts=0, hearth=0, perch=0, twig=0, loads=0, drop=0, flees=0, eye=0, veil=0, clear=0, aims=1, fore=0;       // eye: how high it can hold its eyes over the ground, m; veil, clear: how high stands what grows round it and how far one sees through that, m; aims: 0..1, how well its mouth or its hands come to what is ahead; fore: how much of its length lies along the ground, m; digs: 0..1, how well it breaks dry ground; sight: radius of the pupil, m; near: m it notices without eyes; bite: N; tough: N to get through; filter: m2 that catches motes; lifts: power of its wings over what level flight takes; perch, twig: in the crowns, how near the tips of branches it can stay and how near it can reach, m; loads: weight over the ground it covers without wings, Pa; drop: from how high it can leap, m; flees: share of its leaps that end on another stem; fedY, growsY: years its parents raise a child, and until it is grown; atOnce: children it raises at a time; costs: what a child takes over what it is made of; dries: water, a year; sheds, cool: see leaves()
    double deaths=0, young=0, youngLeast=0, tissue=7e6, roam=0; std::array<double,foods> finds{}, gut{}, keeps{}; struct Age { double kg=0, eats=0, finds=0, long_=0, dies=0, dries=0; }; std::array<Age,kAges> ages{}; double steps_=0;       // ages: what growing up asks for, reckoned once: mass, hunger, search and length over those of the grown, deaths a year that come of being small and of drying the faster for it; steps_: of the logarithm of the mass in each; deaths: a year, without hunters; finds: W it comes upon at full stock; gut: W its gut takes; keeps: share kept
};

namespace detail {
inline std::array<Bit,Small::kBits>& stance() { static thread_local std::array<Bit,Small::kBits> b; return b; }
struct Foot { V at; int limb=0; double clear=0; };
inline double radius(const Bit& b) { return std::sqrt(b.w*b.h); }
/// How far a point lies, seen from above, outside of the ground between the feet that are left when one is lifted. Of more than six the others always stand round it.
inline double outside(const Foot* feet, int n, int up, V c) {
    if (n>6) return 0; const auto x=[&](int i) { return feet[i].at.x-c.x; }; const auto z=[&](int i) { return feet[i].at.z-c.z; }; bool out=false; double best=1e18;
    for (int i=0;i<n;++i) if (i!=up) { bool left=true, right=true; best=std::min(best,x(i)*x(i)+z(i)*z(i)); for (int k=0;k<n;++k) if (k!=up && k!=i) { const double side=x(i)*z(k)-z(i)*x(k), dx=x(k)-x(i), dz=z(k)-z(i), at=std::clamp(-(x(i)*dx+z(i)*dz)/std::max(dx*dx+dz*dz,1e-30),0.,1.), px=x(i)+at*dx, pz=z(i)+at*dz; left&=side>=0; right&=side<=0; best=std::min(best,px*px+pz*pz); } out|=left || right; }
    return out ? std::sqrt(best) : 0; }
/// 0..1, how far the crust of a part of the trunk lets it bend.
inline double gives(const Bit& b, const Small& o) { return 1-std::min(1.,b.q*5)*b.shell*(1-std::min(1.,o.trunk*skeleton::slab(radius(b),1/o.L+skeleton::calmBend(radius(b)))/o.L)); }
/// Turns bits [i,e) about a point so that the unit vector u comes to lie along the unit vector v.
inline void swings(Small& o, int i, int e, V at, V u, V v) { const V k=soma::cross(u,v); const double c=soma::dot(u,v); if (c<-.9999) return; const double q=1/(1+c); const auto turn=[&](V x) { return x*c+soma::cross(k,x)+k*(soma::dot(k,x)*q); };
    for (;i<e;++i) { auto& b=o.bits[std::size_t(i)]; b.a=at+turn(b.a-at); b.b=at+turn(b.b-at); b.way=turn(b.way); b.side=turn(b.side); b.up=turn(b.up); } }
/// Puts the end of a leg at a place: bends or stretches it at its knee, the joint nearest to its middle, then turns it at its root. A leg without a knee goes out sideways instead.
inline void steps(Small& o, const embryo::Limb& l, V to, V ahead) {
    const int end=l.first+l.links+l.ends; const V root=o.bits[std::size_t(l.first)].a; const auto tip=[&] { return o.bits[std::size_t(l.first+l.links-1)].b; }; V want=to-root; double far=soma::len(want);
    if (l.links>1) { int knee=1; double best=1e30; for (int j=1;j<l.links;++j) { const V k=o.bits[std::size_t(l.first+j)].a; const double d=std::fabs(soma::len(k-root)-soma::len(tip()-k)); if (d<best) { best=d; knee=j; } }
        const V k=o.bits[std::size_t(l.first+knee)].a, u=k-root, v=tip()-k; const double a=soma::len(u), b=soma::len(v), c1=std::clamp((far*far-a*a-b*b)/(2*a*b),-.8,1.), c0=soma::dot(u,v)/(a*b); const V x=u*(1/a); V n=v-x*soma::dot(v,x); if (soma::len(n)<.05*b) { n=ahead*-1-x*soma::dot(ahead*-1,x); if (soma::len(n)<.05) n=V{0,1,0}-x*x.y; } n=soma::unit(n);
        if (std::fabs(c1-c0)>1e-6) swings(o,l.first+knee,end,k,v*(1/b),x*c1+n*std::sqrt(std::max(0.,1-c1*c1))); }
    const V now=tip()-root; const double R=soma::len(now); if (std::fabs(R-far)>1e-6*R) { const double down=std::clamp(-want.y,-R,R); V out=want; out.y=0; if (soma::len(out)<1e-6*R) { out=now; out.y=0; } if (soma::len(out)<1e-6*R) out=ahead; out.y=0; if (soma::len(out)<1e-9) out={0,0,1}; want=soma::unit(out)*std::sqrt(std::max(0.,R*R-down*down))+V{0,-down,0}; far=R; }
    swings(o,l.first,end,root,now*(1/R),want*(1/soma::len(want))); }
/// Lets a leg down at its root as far as its joint goes, if that brings its end below the floor of the trunk, and not through the trunk it sits on. GIVEN(hips): a radian from where it grew; by the hips and shoulders of mammals and lizards.
inline bool lets(Small& o, const embryo::Limb& l, double floor) {
    const V root=o.bits[std::size_t(l.first)].a; const auto& e=o.bits[std::size_t(l.first+l.links-1)]; const auto& seat=o.bits[std::size_t(l.row)]; const double far=soma::len(e.b-root), one=.5403, side=.8415; if (far<=0) return false;
    const V u=(e.b-root)*(1/far), out=root-(seat.a+seat.b)*.5; V n=out-seat.way*soma::dot(out,seat.way); if (soma::len(n)<1e-12) return false; n=soma::unit(n);
    V v{0,-1,0}; if (const double c=-u.y; c<one) v=soma::unit(u*one+(V{0,-1,0}-u*c)*(side/std::sqrt(std::max(1e-12,1-c*c))));
    if (const double in=soma::dot(v,n); in<0) { v=v-n*in; if (soma::len(v)<.2) return false; v=soma::unit(v); }
    if (v.y>=u.y-1e-9 || root.y+v.y*far-radius(e)*.5>=floor) return false;
    swings(o,l.first,l.first+l.links+l.ends,root,u,v); return true; }
/// How far the fore end of a trunk that stands on its legs can go: it bends as far as flesh stretches and crust lets it, thin far and thick little. GIVEN(necks): .4 of its length over its half height each way, .37 in the backs and .45 in the necks of people; 1.2 at the hips of who stands on one row of legs.
struct Fore { double low=0, high=0, turn=0; int row=0; };       // row: the segment it bends from
inline Fore fore(const Small& o, const Trait& t) {
    const V axis=soma::unit(o.bits[0].a-o.bits[std::size_t(o.trunk-1)].b); double z0=1e18, z1=-1e18; int row=o.trunk-1; for (int i=0;i<o.limbCount;++i) if (t.steps>>i&1) { const auto& l=o.limbs[std::size_t(i)]; const double z=soma::dot(o.bits[std::size_t(l.first)].a,axis); z0=std::min(z0,z); z1=std::max(z1,z); row=std::min(row,l.row); }
    Fore f; f.row=row; const auto& base=o.bits[std::size_t(row)]; f.low=f.high=(base.a.y+base.b.y)*.5; double tips=0;
    // Who stands on one pair of legs tips over them, as far as the middle of its weight stays above its feet: hips go back by a third of the leg. A long tail or a light neck lets it down to the ground, a barrel would fall on its face.
    if (t.stands && z1-z0<.15*o.L) { const double ahead=soma::dot(o.centre-(base.a+base.b)*.5,axis), up=std::clamp(axis.y,-1.,1.), pitch=dmath::atan2(up,std::sqrt(std::max(0.,1-up*up))), room=.35*t.height+.02*o.L; double low=0, high=1.2; for (int k=0;k<8;++k) { const double mid=.5*(low+high); if (std::fabs(ahead)*std::fabs(dmath::cos(pitch-mid)-dmath::cos(pitch))<=room) low=mid; else high=mid; } tips=low; }
    for (int i=row;i>=0;--i) { const auto& b=o.bits[std::size_t(i)]; const double part=(i==row ? .5 : 1)*b.L, r=std::max(radius(b),1e-9), up=std::clamp(-b.way.y,-1.,1.), pitch=dmath::atan2(up,std::sqrt(std::max(0.,1-up*up)));
        f.turn+=std::min(1.2,.4*part/r)*gives(b,o); f.low+=part*dmath::sin(std::max(pitch-tips-f.turn,-kPi/2)); f.high+=part*dmath::sin(std::min(pitch+tips+f.turn,kPi/2)); }
    return f; }
/// How well a limb takes hold of a thing: with two fingers or more, or by winding round it, which only a limb with nothing hard in it does, as a trunk or an arm of an octopus: half a turn of it, by the bend of the necks above. A stump with a bone in it holds nothing.
inline double grips(const Small& o, const embryo::Limb& l) {
    if (l.ends>=2) return 1; const auto& b=o.bits[std::size_t(l.first)]; return b.q>.01 ? 0 : std::min(1.,.4*l.length/std::max(radius(b),1e-9)/kPi); }
/// Of the muscle at a joint two thirds hold the body up, a third brings the limb back.
inline constexpr double kBearing=.65;
/// Muscle a limb finds in the trunk at its root, m2 across.
// GIVEN(roots): how much muscle a limb finds at its root is up to its own genes for muscle, legs and wings alike: at most twelve sections of its bone and flesh, or what the trunk has room for; by where on the trunk muscles take hold.
inline double rootArea(const Bit& b, const Bit& seat) { return b.muscle*std::min(12*kPi*b.w*b.h,.7*power(seat.muscleKg*3/1060,2./3)); }
/// How many segments of the trunk give their muscle to one limb: it takes from its neighbours too.
inline int seats(const Bit&, int trunk) { return std::min(3,trunk); }
/// What each limb gets of it, kg: every one wants as much as its area takes, and where the segments it draws on have less, all that draw on them are cut by the same part. A tenth stays with the trunk.
inline std::array<double,Small::kLimbs> rootKg(const Small& o) {
    std::array<double,Small::kLimbs> kg{}; std::array<double,Small::kBits> asked{};
    const auto over=[&](int k, const auto& take) { const int row=o.limbs[std::size_t(k)].row, n=seats(o.bits[std::size_t(row)],o.trunk), from=std::clamp(row-n/2,0,o.trunk-n); double has=1e-30; for (int q=from;q<from+n;++q) has+=o.bits[std::size_t(q)].muscleKg; for (int q=from;q<from+n;++q) take(std::size_t(q),o.bits[std::size_t(q)].muscleKg/has); };
    for (int k=0;k<o.limbCount;++k) { const auto& l=o.limbs[std::size_t(k)]; const auto& seat=o.bits[std::size_t(l.row)]; const double want=kg[std::size_t(k)]=rootArea(o.bits[std::size_t(l.first)],seat)*1.2*radius(seat)*embryo::kMuscleKg; over(k,[&](std::size_t q, double part) { asked[q]+=want*part; }); }
    for (int k=0;k<o.limbCount;++k) { double gets=1; over(k,[&](std::size_t q, double part) { if (part>0) gets=std::min(gets,.9*o.bits[q].muscleKg/std::max(asked[q],1e-30)); }); kg[std::size_t(k)]*=gets; }
    return kg; }
/// The same as area, m2: limbs that sit side by side share the muscle under them, so eight round one ring have no more of it than two.
inline std::array<double,Small::kLimbs> rootsArea(const Small& o, std::array<double,Small::kLimbs> a) { for (int k=0;k<o.limbCount;++k) a[std::size_t(k)]/=1.2*radius(o.bits[std::size_t(o.limbs[std::size_t(k)].row)])*embryo::kMuscleKg; return a; }
/// How far from the joint the muscle pulls: under a shell it has less room, without anything hard still less.
inline double lever(const Bit& b) { return radius(b)*(b.q>.01 ? .8*(b.shell>.5 ? .8 : 1) : .4); }
/// How far out along a toe the weight can lie: a foot rolls over its last toe, so each must hold the leg and half as much again. Beyond that it only touches.
inline double presses(const Bit& toe, const Bit& last, int toes, double weight) { const double holds=kPull*kBearing*last.muscle*kPi*last.w*last.h/toes*lever(toe); return std::min(.5*toe.L,holds/std::max(1.5*weight,1e-30)); }
/// Half as much water goes through a crust this thick as leaves bare wet skin, m. A woodlouse, whose crust has no wax, loses 10 ug/mm2 an hour in dry air through some 50 um of it [Lindqvist, Salminen & Winston 1972], still air over water at 20 degrees takes 78 times that from 2 mm.
// GIVEN(crust): 50 um for the thickness of that crust; it hardly matters, for any crust that carries is many times thicker than this.
inline constexpr double kCrustLeak=6.4e-7;
/// Share of its strength that a thin tube keeps: before it breaks it dents (Skeleton.h).
inline double undented(const Bit& b, bool chitin) { const double r=b.ro*radius(b), t=r-b.ri*radius(b); const skeleton::Stuff s{stiff(b.mineral,chitin),strong(b.mineral,chitin),0,0}; return r>0 ? skeleton::dents(s,r,t)/s.strong : 1; }
/// Section modulus of the hard tube, m3.
inline double bends(const Bit& b) { const double r=radius(b), a=b.ro*r, i=b.ri*r; return a>0 ? kPi*(a*a*a*a-i*i*i*i)/(4*a) : 0; }
/// A trunk on legs is a beam: what lies between two pairs of them hangs like a bridge, a neck and a tail are held at one end. It holds as a bridge does: muscle pulls on one side, and the bone at .7 of the half height from it is pressed and hardly bent, or a crust round it all bears the bending by itself. Muscle must be able to pull that much, three times over when the
/// body moves, as for a limb. How often it breaks a year: bone that is loaded by half lasts many times as long, so with the fourth power, as for standing legs.
inline double spans(const Small& o, std::uint64_t feet, double g, bool chitin) {
    const int T=o.trunk; double kg[20], up[20]{}, at[20]; int rows[20], n=0; for (int i=0;i<T;++i) { const auto& b=o.bits[std::size_t(i)]; kg[i]=b.kg; } bool stood[20]{}; for (int i=0;i<o.limbCount;++i) { const auto& l=o.limbs[std::size_t(i)]; if (feet>>i&1) stood[l.row]=true; else for (int j=0;j<l.links+l.ends;++j) kg[l.row]+=o.bits[std::size_t(l.first+j)].kg; }
    V axis=o.bits[0].a-o.bits[std::size_t(T-1)].b; axis.y=0; if (soma::len(axis)<1e-9) return 0; axis=soma::unit(axis); double W=0, X=0; for (int i=0;i<T;++i) { const auto& b=o.bits[std::size_t(i)]; at[i]=soma::dot((b.a+b.b)*.5,axis); W+=kg[i]; X+=kg[i]*at[i]; if (stood[i]) rows[n++]=i; } if (!n) return 0;
    if (n==2 && std::fabs(at[rows[0]]-at[rows[1]])>1e-9) { const double f=std::clamp((X/W-at[rows[1]])/(at[rows[0]]-at[rows[1]]),0.,1.); up[rows[0]]=W*f; up[rows[1]]=W*(1-f); } else for (int i=0;i<T;++i) { int k=rows[0]; for (int q=1;q<n;++q) if (std::abs(rows[q]-i)<std::abs(k-i)) k=rows[q]; up[k]+=kg[i]; }
    // A leg pushes at its root. Bone in the trunk takes that up; flesh alone gives way when it is pressed harder than it can press back, 6 kPa in the strongest worms [Quillin 1998].
    double worst=0; int all=0; for (int i=0;i<o.limbCount;++i) all+=int(feet>>i&1); for (int i=0;i<o.limbCount;++i) if (feet>>i&1) { const auto& l=o.limbs[std::size_t(i)]; const auto& b=o.bits[std::size_t(l.first)]; if (o.bits[std::size_t(l.row)].q<=.01) worst=std::max(worst,3*W*g/all/(kPi*b.w*b.h)/6e3); }
    for (int j=0;j<T;++j) { const auto& b=o.bits[std::size_t(j)]; double ahead=.25*kg[j]*b.L*std::fabs(soma::dot(b.way,axis)), behind=ahead; for (int k=0;k<T;++k) if (k!=j) (k<j ? ahead : behind)+=(kg[k]-up[k])*std::fabs(at[k]-at[j]); const double M=3*g*std::max(std::fabs(ahead),std::fabs(behind));
        const double holds=b.q>.01 ? std::max(bends(b)*undented(b,chitin),b.q*kPi*b.w*b.h*.7*b.h)*strong(b.mineral,chitin) : .2*kPull*radius(b)*b.w*b.h, pulls=.5*kPull*b.muscle*kPi*b.w*b.h*.7*b.h; worst=std::max(worst,M/std::max(std::min(holds,pulls),1e-30)); }
    return std::min(5.,worst*worst*worst*worst); }
}

/// Everything about a body in a place that does not depend on who else lives there.
/// `leave`: the body stays as it stands, otherwise as it grew.
// ---- Growing up
using Ages=std::array<double,kAges>;
inline double left(const Trait& t) { return std::min(t.young,.5*t.kg); }      // what a child weighs when its parents stop paying for it
inline double aged(const Trait& t, int age) { return left(t)*power(t.kg/left(t),(age+.5)/kAges); }
// What a body burns at rest goes with the power .75 of its mass, what its cells need to live with the mass itself. The rest is what it can grow by, and that ends at the size of the grown (West, Brown & Enquist 2001). x: share of the grown mass.
/// The most that goes into new flesh, over what the grown burns at rest.
inline double grows(double x) { return power(x,.75)-x; }
/// From nothing to x, in times of tissue * mass / rest.
inline double grown(double x) { return -4*dmath::log(1-power(x,.25)); }
/// All that is burnt and built on the way there, over what is built.
inline double upkeep(double x) { const double u=power(x,.25); double sum=1, w=1; if (u<.2) { for (int k=5;k<14;++k) { w*=u; sum+=4*w/k; } return sum; } return 4*(-dmath::log(1-u)-u-u*u/2-u*u*u/3)/(u*u*u*u); }

/// Share of leaps from `drop` m that reach another stem. Way for each metre of fall: that of its wings or, without, .2 to .6 for spiders of 2 to 556 mg that weigh 7.4 Pa on the ground they cover, the less the heavier.
// GIVEN(trunks): two metres to the next stem or bough; by the plants of the planet.
inline double leaps(double loads, double far, double drop) { return 1-dmath::exp(-std::max(far,.8/(1+loads/7.4))*drop/2); }

/// A muscle turns a joint with its bulk over the angle it goes through, whatever its lever: the same flesh as few long fibres or as many short ones with a long tendon. The elbow has muscles that shorten by .4 to .8 of their fibres over its whole turn (Murray et al. 2000), the knee about by all (Ward et al. 2009). Fibres are never longer than .9 of the bone they lie along.
// GIVEN(turns): a leg's joints go through two radians, and a muscle shortens by .8 of its fibres; by what force and speed the work of each joint asks for.
inline constexpr double kTurns=2, kShortens=.8;
/// Share of its length that a limb held out can reach with: the muscle at its root has to carry it, with its middle half its length away, and so must what is hard in it or, where nothing is, its own flesh as in a trunk.
inline double lifts(const Small& o, const embryo::Limb& l, double g, bool chitin) { using namespace detail; const auto& b=o.bits[std::size_t(l.first)]; const auto& seat=o.bits[std::size_t(l.row)]; double own=0; for (int j=0;j<l.links+l.ends;++j) own+=o.bits[std::size_t(l.first+j)].kg;
    const double pulls=kPull*kBearing*rootArea(b,seat)*std::max(lever(b),.9*std::min(seat.L,l.length)*kShortens/kTurns), holds=b.q>.01 ? bends(b)*strong(b.mineral,chitin)*undented(b,chitin) : .2*kPull*radius(b)*b.w*b.h; return std::min(1.,std::min(pulls,holds)/std::max(own*g*.5*l.length,1e-30)); }

inline Trait judge(const World& w, const Place& p, Small& o, const Whole& G, bool leave=false) {
    using namespace detail; Trait t; t.kg=o.kg; t.area=o.area; t.roam=G.roam; const bool under=wet(p.realm), shore=p.realm==Realm::shore; const double M=o.kg;
    double hold=0, built=0, hard=0, outside=0, salt=0, plate=0, cover=0, sides=0, gaps=0; const double R=std::sqrt(std::max(o.area-2*o.sheets,.05*o.area)/(4*kPi)), meat=4*1.1e7*.009*.009*R*R; for (int i=0;i<o.n;++i) { const auto& b=o.bits[std::size_t(i)]; hard+=b.hardKg; built+=b.hardKg*(G.chitin || b.q<=0 ? 1 : b.ro*b.ro/b.q); salt+=b.hardKg*b.mineral; outside+=b.hardKg*b.shell; plate+=b.hardKg*b.shell*(b.ro-b.ri)*radius(b); double wall=meat; if (b.q>0 && b.shell>.5) { const double th=(b.ro-b.ri)*radius(b); cover+=2*kPi*embryo::detail::mean(b.w,b.h)*b.L/o.area*(2*b.shell-1)*th/(th+kCrustLeak); wall+=(2*b.shell-1)*th*th*strong(b.mineral,G.chitin)*2; } const double side=embryo::detail::mean(b.w,b.h)*b.L; sides+=side; gaps+=side/wall; if (i<o.trunk) { hold+=std::max(0.,b.kg-b.hardKg-b.muscleKg-b.fatKg); } }
    cover=std::min(1.,cover); t.length=std::max({o.L,o.high-o.low,o.wide}); t.tough=sides/gaps;       // teeth look for the thin place: bone deep in the flesh stops none, and a mailed trunk on bare legs is as tender as its legs are broad
    // ---- warmth
    t.C=p.C; const double skin=1e-5+.004*R+2e-4*G.seal; double fat=0; for (int i=0;i<o.n;++i) fat+=o.bits[std::size_t(i)].fatKg; fat/=920*o.area; // Plates leave no room for hair: heat goes out beside each other through the furred skin and the mailed.
    const double fur=G.coat*std::min(.05,.4*R), bald=.10+fat/.2+skin/.4, hair=.04*(1/((1-cover)/(bald+fur/.04)+cover/bald)-bald);
    // Four times of its life: noon and night, summer and winter. Its heat is what it burns; how far that lifts it above the air is up to its size, its hair and its fat. A coat keeps the sun out as well (Cowles 1958).
    // Sun on a small body: 300 W/m2 of its skin at noon on the open Earth against wind of half a metre a second and its own glow (after Porter & Gates 1969).
    // At rest a cold blooded kilogram lives on .11 W at 20 degrees (squamates: .013 ml of oxygen an hour and g^.8, Andrews & Pough 1985, quoted by Chappell & Ellis 1987; insects of a gram .4 to 1 mW, Niven & Scharlemann 2005), a warm blooded one on 3.4 W at 37.
    // GIVEN(hearth): 37 degrees are held where the heat is enough for it, and whoever has cells that burn for warmth can burn six times as much for a while; by what its enzymes suit and by its shivering.
    const double M75=power(M-salt,.75), shut=(under || shore ? .004 : .10+hair/.04)+fat/.2+skin/.4, able=.11*M75*(1+6.5*G.warm), flares=1+5*std::min(1.,G.warm*4), sun=under ? 0 : 300*std::min(p.light,1.5)/(6+4*std::sqrt(.5/std::max(o.L,1e-4))+6)*(shore ? 1 : .10/(.10+hair/.04)), slow=2*kPi/86400*M*3500/(10*o.area+1e-30), keeps=1/std::sqrt(1+slow*slow); struct Warmth { double mean=0,      // a big body is late: it is never as warm as noon nor as cold as night
         warmest=0, hottest=-99, up=0, C=0, chill=0, room=0, ice=0, sheds=0, hearth=0; };
    // Burning for warmth is done where what a fed body gains by living faster is more than the heat costs, so a little of it is of use before there is hair (tegus, 10 degrees over the air: Tattersall et al. 2016).
    const auto lives=[&](double flare) { Warmth q; auto& [mean,warmest,hottest,up,C,chill,room,ice,sheds,hearth]=q;
    for (int k=0;k<4;++k) { const bool noon=k&1; const double air=p.C+(noon ? p.day : -p.day)*keeps+(k&2 ? p.year : -p.year), takes=std::max(air,std::min(36.,air+sun*.5*(noon ? 1+keeps : 1-keeps))), top=std::max(takes,37.); double here=top;      // from above: whoever is warm stays warm if it can
        for (int i=0;i<6;++i) here=std::min(top,takes+able*pace(here)*flare*shut/o.area);
        const double v=pace(here); mean+=v/4; C+=here/4; chill+=std::max(0.,(here-takes)*o.area/shut-able*v)/4; room+=(top-takes)/shut/4; sheds+=6.5*G.warm/(1+6.5*G.warm)*(here-takes)*o.area/shut/4; hearth+=top>takes+.01 ? .25*(here-takes)/(top-takes) : 0; warmest=std::max(warmest,v); hottest=std::max(hottest,here); if (!under && !shore) ice+=.25*std::clamp((-1-here)/2,0.,1.); up+=under ? .25 : .25*std::clamp((here-4)/8,0.,1.); }
        return q; };
    const auto calm=lives(1), burns=lives(flares); const auto [mean,warmest,hottest,up,C,chill,room,ice,sheds,hearth]=.22*M75*(burns.mean-calm.mean)>burns.chill-calm.chill ? burns : calm; t.sheds=sheds; t.hearth=hearth;
    // Whoever eats its fill and grows burns more than at rest: digestion alone adds a quarter in people, 1.4 times in fish and 6.9 times in snakes (Secor 2009). Cod, salmon, guppy and shrimp grow as if they burnt five to eight times
    // what they do at rest, cattle and rats 1.2 times (table of West, Brown & Enquist 2001); reptiles grow ten times slower than mammals of their weight (Werner & Griebeler 2014), which asks for two to three.
    // GIVEN(fed): twice the rest of a cold body on top of anybody's own; by what the gut and the making of protein cost.
    t.C=C; t.awake=up; t.quick=std::min(1.2,warmest/4.1); t.pace=mean; t.restW=able*mean; t.fedW=t.restW+2*.11*M75*mean;
    t.cool=std::min(1.,pace(p.C)/std::max(mean,1e-9));
    // Brain and eyes lie in the fore end, and what they take the muscle of the jaws has not. GIVEN(skulls): half of the head at most; by birds and mice, who have the most brain for their heads.
    double inHead=0; for (int i=0;i<o.eyeCount;++i) if (const auto& e=o.eyes[std::size_t(i)]; e.row==0 && e.stalk<0) inHead+=4.2*e.radius*e.radius*e.radius*1050; const double headKg=std::max(1e-30,kPi*o.bits[0].w*o.bits[0].h*o.bits[0].L*1060), wit=std::min(G.brain,std::max(0.,.5*headKg-inHead)/(.06*M75)); inHead=std::min(.9,(inHead+.06*M75*wit)/headKg);
    // A brain is worth what its nerves do in a second. They work by their heat, and a gram of brain of a cold body has 2.5 times fewer of them (Kverkova et al. 2022). They steer the mouth, the feet and the eyes, and a body that lives faster has more to steer in a second.
    // GIVEN(nerves): a beast that has a thirteenth of its brain steers half as well as one can, and every body has the few nerves of a worm; by the brains of beasts and lizards, eight to one, and by what they must steer. What goes by memory and skill, `mind`, comes with more.
    const double heat=std::min(1.,mean/4.1), nerves=std::max(wit,.002)*heat*(.4+.6*std::min(1.,G.warm*hearth)), steer=nerves/(nerves+.0156*heat*(1+6.5*G.warm)/7.5+1e-12), mind=nerves/(nerves+.03);
    t.brainKg=.06*M75*wit; double eyes=0; for (int i=0;i<o.eyeCount;++i) { const double r=o.eyes[std::size_t(i)].radius; eyes+=4.2*r*r*r*1050; t.sight=std::max(t.sight,r*.5*steer); }
    // ---- what it carries inside (Viscera.h): as much of it as there is room for
    const double inside=std::min(1.,hold/std::max((G.inside.all()+viscera::kLining)*M,1e-30)); t.inside=inside; t.brainKg*=inside; double chestAt=0, chestY=0, mixed=0; double along=0; for (int i=0;i<o.trunk;++i) { const double c=o.breathes[std::size_t(i)], half=.5*o.bits[std::size_t(i)].L/o.L; chestAt+=c*(along+half); along+=2*half; chestY+=c*(o.bits[std::size_t(i)].a.y+o.bits[std::size_t(i)].b.y)*.5; mixed+=std::sqrt(c*o.digests[std::size_t(i)]); }
    // A long windpipe is filled with used air at every breath: a third of it in people, over some .3 of the trunk. A full gut between the lungs has to be pushed aside each time.
    // GIVEN(midriff): that costs a third where both lie in the same place; by how animals breathe as they run.
    const double airs=(1-(under ? 0 : .35*G.lung*chestAt))*(1-.33*mixed*std::min(1.,3*G.gut)), headUp=under ? 0 : (o.bits[0].a.y+o.bits[0].b.y)*.5-chestY;
    // ---- breath
    const double through=8.3e-4*w.oxygen/skin*(1-.9*G.seal)*(under ? .5 : 1)*(o.area-1.6*o.sheets)*(1-.8*cover), organ=G.breath*M*inside; const bool top=!under || p.depth<100;
    // Stiff cuticle keeps holes and tubes open, and air carries oxygen by itself ten thousand times as fast as flesh does: through one hundredth of the crust, as deep as the body is thick, half of the oxygen used up on the way.
    // GIVEN(spiracles): one hundredth of the crust; by the holes of insects.
    const double tubes=G.chitin && !under ? .01*cover*o.area*2e-5*1.87e6*(w.oxygen/.21)/R : 0;
    t.oxygenW=through+tubes+organ*airs*viscera::lifts(headUp,w.g,G.warm)*w.oxygen/.21*(viscera::lungW(M)*G.lung*(under ? (top ? .7 : 0) : 1)+500*(1-G.lung)*(under ? 1 : shore ? .5 : .03));
    // A newton held for a step costs .183 J (Kram & Taylor 1990), and in one step the body goes .80 L^.84 v^.13 m (Hoyt, Wickler & Cogger 2000), at a trot .95 L^.905. Animals of that measure hold a twentieth of what their legs can as they stand.
    // GIVEN(waist): a trunk that bends adds .15 of its length to a step; by the wave that runs along it. A trunk in a crust bends as far as its rings are as short as the bend asks for (Skeleton.h: slab), at one radian along the whole. Cost follows weight and hardly the number or length of legs (Full & Tu 1991).
    double flex=0; for (int i=0;i<o.trunk;++i) { const auto& b=o.bits[std::size_t(i)]; flex+=(1.25-1./o.trunk)*gives(b,o)/o.trunk; } double lies=0; for (int i=0;i<o.trunk;++i) { const auto& b=o.bits[std::size_t(i)]; lies+=std::sqrt(std::max(0.,1-b.way.y*b.way.y))/o.trunk; } const double waist=.15*flex*lies*o.L;
    // ---- standing: whose ends reach below the trunk
    double floor=1e18; for (int i=0;i<o.trunk;++i) { const auto& b=o.bits[std::size_t(i)]; floor=std::min(floor,std::min(b.a.y,b.b.y)-std::fabs(b.up.y)*b.h); }
    const double dense=M/std::max(1e-30,[&] { double v=0; for (int i=0;i<o.n;++i) { const auto& b=o.bits[std::size_t(i)]; v+=kPi*b.w*b.h*b.L; } return v; }()), g=w.g*(under ? std::max(.02,1-1025/dense) : shore ? .7 : 1); Foot feet[Small::kLimbs]; bool steps[Small::kLimbs]{}; int n=0; double most=0, bears=0, rootAt=0, farAt=0, oars=0;       // bears: share of the weight taken off the belly by legs that cannot hold it all; oars: what pushes at the sides, of the force it takes to slide
   
    // A leg grows out to the side and the joint at its root lets it down, as in lizards and insects. What cannot come below the trunk that way stays as it grew, an arm or a horn.
    std::array<Bit,Small::kBits>& kept=stance(); for (int i=o.trunk;i<o.n;++i) kept[std::size_t(i)]=o.bits[std::size_t(i)]; bool lowered[Small::kLimbs]{}; for (int i=0;i<o.limbCount;++i) lowered[i]=lets(o,o.limbs[std::size_t(i)],floor);
    for (int i=0;i<o.limbCount;++i) { const auto& l=o.limbs[std::size_t(i)]; const auto& e=o.bits[std::size_t(l.first+l.links-1)]; const double c=floor-(e.b.y-radius(e)*.5); if (c>0) { feet[n++]={e.b,i,c}; most=std::max(most,c); } if (e.b.y<o.centre.y) { const auto& b=o.bits[std::size_t(l.first)]; oars+=kPull*b.muscle*kPi*b.w*b.h*radius(b)*.6/l.length/(.35*M*g); }
        const auto& b=o.bits[std::size_t(l.first)]; double own=0; for (int j=0;j<l.links+l.ends;++j) own+=o.bits[std::size_t(l.first+j)].kg; const double bent=own*(under ? .1*w.g+2 : w.g*3)*l.length*.5, holds=b.q>.01 ? bends(b)*strong(b.mineral,G.chitin)*undented(b,G.chitin) : .2*kPull*radius(b)*b.w*b.h; const double slack=bent/std::max(holds,1e-30); if (b.q>.01) t.break_+=std::min(5.,slack*slack)*own/(own+.03*M); }      // each carries itself, and three times that when it moves. What has nothing hard in it hangs and does not break. GIVEN(wounds): a break kills every second time if the limb is three hundredths of the body, and hardly ever if it is a stump; by blood and healing
    int m=0; for (int i=0;i<n;++i) if (feet[i].clear>.6*most) feet[m++]=feet[i]; n=m; for (int i=0;i<n;++i) t.steps|=std::uint64_t(1)<<feet[i].limb; for (int i=0;i<o.limbCount;++i) if (lowered[i] && !(t.steps>>i&1)) { const auto& l=o.limbs[std::size_t(i)]; for (int j=l.first;j<l.first+l.links+l.ends;++j) o.bits[std::size_t(j)]=kept[std::size_t(j)]; }
    if (n>0) {
        // It stands up: all feet on one level, that of the shortest leg, round the middle of its weight as far as legs can lean.
        const V middle=o.centre;
        { const V ahead=o.bits[0].way*-1; V mean; double level=-1e18; for (int i=0;i<n;++i) { const auto& l=o.limbs[std::size_t(feet[i].limb)]; const auto& e=o.bits[std::size_t(l.first+l.links-1)]; mean=mean+e.b*(1./n); level=std::max(level,e.b.y-.8*radius(e)); }
            V off=o.centre-mean; off.y=0; for (int i=0;i<n;++i) { const auto& l=o.limbs[std::size_t(feet[i].limb)]; const auto& e=o.bits[std::size_t(l.first+l.links-1)]; const V root=o.bits[std::size_t(l.first)].a; const double y=level+.8*radius(e), far=soma::len(off), most_=.6*std::max(root.y-y,0.); V to=e.b+off*(far>most_ ? most_/far : 1); to.y=y; detail::steps(o,l,to,ahead); feet[i].at=o.bits[std::size_t(l.first+l.links-1)].b; feet[i].clear=floor-(feet[i].at.y-.5*radius(e)); }
            V c; for (int i=0;i<o.n;++i) { const auto& b=o.bits[std::size_t(i)]; c=c+(b.a+b.b)*(.5*b.kg/M); } o.centre=c; }
        double height=1e18, root=0, z0=1e18, z1=-1e18, x0=1e18, x1=-1e18, sole=0; for (int i=0;i<n;++i) { const auto& l=o.limbs[std::size_t(feet[i].limb)]; const auto& e=o.bits[std::size_t(l.first+l.links-1)]; height=std::min(height,feet[i].clear); root+=(o.bits[std::size_t(l.first)].a.y-feet[i].at.y)/n; z0=std::min(z0,feet[i].at.z); z1=std::max(z1,feet[i].at.z); x0=std::min(x0,feet[i].at.x); x1=std::max(x1,feet[i].at.x); sole=std::max(sole,radius(e)+(l.ends ? presses(o.bits[std::size_t(l.first+l.links)],e,l.ends,M*g/n) : 0)+(std::fabs(e.way.y)<.3 ? std::fabs(e.way.z)*e.L*.5 : 0)); }
        const bool over=o.centre.z>z0-sole && o.centre.z<z1+sole && o.centre.x>x0-sole && o.centre.x<x1+sole; const double each=M*g/n; double load=0, stress=0, longest=0, hips=0; const auto bulk=rootKg(o), roots=rootsArea(o,bulk); double firm[Small::kLimbs]{};
        for (int i=0;i<n;++i) { const auto& l=o.limbs[std::size_t(feet[i].limb)]; longest+=l.length/n; const auto& seat=o.bits[std::size_t(l.row)];
            for (int j=0;j<l.links;++j) { const auto& b=o.bits[std::size_t(l.first+j)]; const auto& up=j ? o.bits[std::size_t(l.first+j-1)] : seat; const double dx=feet[i].at.x-b.a.x, dz=feet[i].at.z-b.a.z, arm=std::max(std::sqrt(dx*dx+dz*dz),.12*root);
                const std::size_t k=std::size_t(feet[i].limb); const double room=kBearing*(j ? up.muscle*kPi*up.w*up.h : roots[k]); const double has=kPull*(j ? room*std::max(lever(b),.9*std::min(up.L,l.length)*kShortens/kTurns) : std::max(room*lever(b),kBearing*bulk[k]/embryo::kMuscleKg*kShortens/kTurns)); if (!j && seat.q>.01) hips=std::max(hips,3*each*arm/std::max(bends(seat)*strong(seat.mineral,G.chitin)*undented(seat,G.chitin),1e-30)); if (!j) firm[i]=has; load=std::max(load,each*arm/std::max(has,1e-30));
                const double r=radius(b), across=std::sqrt(b.way.x*b.way.x+b.way.z*b.way.z), pull=each*arm/std::max(r,1e-9); if (b.q>.01) stress=std::max(stress,((each+pull)/(b.q*kPi*b.w*b.h)+each*across*b.L*.5/std::max(bends(b),1e-30))/(strong(b.mineral,G.chitin)*undented(b,G.chitin))); else stress=std::max(stress,(each/(kPi*b.w*b.h)+each*across*b.L*.5/(kPi*r*r*r*.25))/(.5*kPull*b.muscle)); } }
        // At every step one foot is off the ground, and the muscle at the roots of the others keeps the body from tipping to its side: the weight times how far its middle lies outside of the feet that are down. Two legs side by side are near to it, two in one line, one before and one behind, are half a trunk away.
        double tilt=0; for (int i=0;i<n;++i) { double holds=0; for (int k=0;k<n;++k) if (k!=i) holds+=firm[k]; tilt=std::max(tilt,M*g*std::max(0.,detail::outside(feet,n,i,o.centre)-sole)/std::max(holds,1e-30)); } if (n>1) load=std::max(load,.5*tilt);       // each foot is up for some half of the time at most
        t.load=load; t.stress=stress; t.feet=n; t.stands=n>1 && over && load<.45 && stress<.3; bears=std::min({1.,.45/std::max(load,1e-9),.3/std::max(stress,1e-9)})*(over ? .9 : .5); rootAt=std::max(root,0.); farAt=longest;
        // A hind foot comes down no further than where the fore foot of its side has just stood: feet that follow one another closer than a leg is long shorten the step. At a run all leave the ground and half of that is made good.
        double apart=root; for (int i=0;i<n;++i) for (int k=0;k<i;++k) if ((feet[i].at.x-o.centre.x)*(feet[k].at.x-o.centre.x)>0) { const V d=feet[i].at-feet[k].at; apart=std::min(apart,std::sqrt(d.x*d.x*4+d.z*d.z)); } const double clear=std::max(.1,apart/std::max(root,1e-12));
        if (t.stands) { t.height=std::max(height,1e-6); const double swing=.3*std::sqrt(root)*std::sqrt(std::clamp(9.81/w.g,.5,2.)), quick=std::sqrt(std::min(1.,.35+.65*std::min(t.quick,1.))); const double duty=std::clamp(std::max(kPi/2*load/quick,kPi/2*stress*2),.18,.95);
            const double down=std::max(duty*swing/(1-duty),.012/quick), by=root/down, snap=6*quick*1.5*std::min(kTurns/kShortens,.4*longest/o.limbs[std::size_t(feet[0].limb)].links/std::max(radius(o.bits[std::size_t(o.limbs[std::size_t(feet[0].limb)].first)])*.8,1e-9))*root; t.run=std::min(by,snap*4)*(1-dmath::exp(-22*power(M,-.6)))*(.5+.5*clear); t.walk=std::min(.5*std::sqrt(w.g*root)*clear,.5*t.run); t.cost=.183*g/(.95*power(root,.905)*clear+waist)*(.9+1.5*load); double swung=0; for (int i=0;i<n;++i) { const auto& l=o.limbs[std::size_t(feet[i].limb)]; const V hip=o.bits[std::size_t(l.first)].a; for (int j=l.first;j<l.first+l.links+l.ends;++j) { const auto& b=o.bits[std::size_t(j)]; const V d=(b.a+b.b)*.5-hip; swung+=b.kg*soma::dot(d,d); } } t.cost*=.74+.26*std::min(20.,swung/(.067*M*root*root)); for (int i=0;i<n;++i) steps[feet[i].limb]=true; const double lean=std::min(std::min(o.centre.x-x0,x1-o.centre.x)+sole*.5,std::min(o.centre.z-z0,z1-o.centre.z)+sole)/std::max(o.centre.y-(floor-t.height),1e-9); if (!under && lean<.18) t.break_+=(1-std::max(0.,lean)/.18)*(1-.8*steer)*.8*std::min(1.,(o.centre.y-(floor-t.height))*w.g/9.81); }       // a narrow stance falls unless nerves hold it; a fall from a metre breaks bones, from a hand nothing (Haldane 1926)
        // A trunk that lies hangs between its feet as far as they take its weight off the ground: else whoever nearly stands would have legs and pay for no back.
        if (t.stands) t.break_+=std::min(5.,hips*hips*hips*hips);      // what turns the leg turns the trunk the other way: bone of shoulders and hips has to bear it, three times over as elsewhere
        t.break_+=(t.stands ? 1 : bears)*spans(o,t.steps,g,G.chitin);
        if (!leave || !t.stands) { for (int i=o.trunk;i<o.n;++i) o.bits[std::size_t(i)]=kept[std::size_t(i)]; o.centre=middle; } }
    double girth=0; for (int i=0;i<o.trunk;++i) girth+=o.bits[std::size_t(i)].w/o.trunk;
    const double trunkMuscle=[&] { double k=0; for (int i=0;i<o.trunk;++i) k+=o.bits[std::size_t(i)].muscleKg; return k; }(), quick=t.quick;
    if (p.realm!=Realm::open) { // on its belly; who has legs too moves the way that takes it further for the same food, so the first short legs cost nothing while they are of no use
        const double stout=16*girth/o.L, slim=1/(1+stout*stout), c=.35*g/kWork/std::max(flex,.05)*(1+.5/std::sqrt(o.L))*(5-4*slim);       // a snake of 100 g 23 J/kg/m, and 170 where it must climb in folds (Walton et al. 1990); a caterpillar four and a half times a walker of its weight (Casey 1991); a slug pays 904, most of it for slime (Denny 1980), which is not counted here
        const double onFeetRun=t.run, onFeetWalk=t.walk, onFeetCost=t.cost, onFeetStress=t.stress; t.run=(.15+.85*slim)*std::min(.18*std::sqrt(w.g*o.L),std::min(150.,60/std::sqrt(o.L))*quick*trunkMuscle/M*flex/(.35*g)); t.walk=.4*t.run; t.cost=c; t.stress=0; const double pushed=1+std::min(1.5,oars); t.run*=pushed; t.walk*=pushed; if (bears>0) { const double run=t.run+bears*1.2*std::sqrt(w.g*rootAt*std::max(.1,quick)), walk=t.walk+bears*.4*std::sqrt(w.g*rootAt), cost=c*(1-bears)+bears*1.6*.183*g/(.5*(rootAt+farAt)+waist); t.run=run; if (walk/cost>t.walk/t.cost) { t.walk=walk; t.cost=cost; } }
        if (t.stands) { t.run=std::max(t.run,onFeetRun); if (onFeetWalk/onFeetCost>t.walk/t.cost) { t.walk=onFeetWalk; t.cost=onFeetCost; } t.stress=onFeetStress; }
        else { double thick=0; for (int i=0;i<o.n;++i) { const auto& b=o.bits[std::size_t(i)]; thick+=b.kg*2*radius(b)/M; } double core=0; for (int i=0;i<o.trunk;++i) core+=o.bits[std::size_t(i)].q/o.trunk; const double heavy=1050*g*thick/(core>.01 ? 1e4 : 6e3); t.break_+=heavy*heavy*heavy; const double tall=(o.high-o.low)/std::max(1e-9,std::min(2*girth,o.L*std::fabs(o.bits[std::size_t(o.trunk/2)].way.z)+(o.high-o.low)*.2)); if (tall>1.3) { t.walk*=.3; t.break_+=.3*(tall-1.3)*std::min(1.,(o.high-o.low)*w.g/9.81); } } }       // its own weight on its lungs and vessels
    // ---- swimming; beats of a tail a second: Wardle 1975, who saw .6 to .8 of a length go by with every beat, 25 lengths a second at .1 m and 4 at 1 m, in water of some 14 degrees; muscle doubles its speed in ten degrees, less than life as a whole does
    if (under || shore) { const double rho=1025, mu=1.2e-3, front=kPi*[&] { double a=0; for (int i=0;i<o.trunk;++i) a=std::max(a,o.bits[std::size_t(i)].w*o.bits[std::size_t(i)].h); return a; }(), d=2*std::sqrt(front/kPi), len=std::max(o.L,d); double push=flex*o.L*[&] { double a=0; for (int i=0;i<o.trunk;++i) a+=o.bits[std::size_t(i)].h*2/o.trunk; return a; }()*.3, drags=0, arms=0;
        for (int i=o.trunk;i<o.n;++i) { const auto& b=o.bits[std::size_t(i)]; const double flat=b.sheet*b.L+b.L*b.w; push+=flat*std::min(1.,b.muscle*3); drags+=b.L*2*std::min(b.w,b.h)*.15; arms+=b.muscleKg; }
        const double f=d/len, form=1+1.5*power(f,1.5)+7*f*f*f; double v=.3*len; const double brisk=power(quick,.7), beat=6*power(len,-.7)*std::min(2.,brisk/.25), burst=std::min(250*brisk,57*beat)*(trunkMuscle*flex+arms); const auto cda=[&](double s) { const double Re=std::max(1e-6,rho*s*len/mu); return (Re<5e5 ? 1.33/std::sqrt(Re)+8/Re : .074*power(Re,-.2))*form*o.area+drags; }; double eta=.5; 
        for (int k=0;k<6;++k) { const double a=cda(v); eta=1.2/(1+std::sqrt(1+a/std::max(push,1e-30))); v=.5*v+.5*power(burst*eta/(.5*rho*a),1./3); } v=std::min(v,.8*len*beat); t.swim=v*(shore ? .5 : 1);
        double cruise=std::min(.5*v,power(t.restW*kWork*eta/(.5*rho*cda(.3*v)),1./3)); cruise=std::max(cruise,.05*v); const double c=.5*rho*cda(cruise)*cruise*cruise/(eta*kWork*M)+(p.realm==Realm::open ? .3*std::fabs(1-1025/dense)*9.8/std::max(kWork,1e-9)*.02/std::max(cruise,1e-3) : 0);
        double side=0; for (int i=0;i<o.n;++i) { const auto& b=o.bits[std::size_t(i)]; side+=b.L*(b.h*2+b.sheet); } t.turn=std::min(1.,.4+.3*side*.25/std::max(front,1e-30)*.5);
        if (p.realm==Realm::open || t.swim*.5>t.walk) { if (p.realm==Realm::open || cruise/c>t.walk/std::max(t.cost,1e-9)) { t.go=cruise; t.cost=c; } } if (under) { const double grip=std::sqrt(.8*g*M/(.5*rho*cda(.5*v))); t.run=std::min(t.run,grip); t.walk=std::min(t.walk,.5*grip); if (t.walk>0) t.cost+=.5*rho*cda(t.walk)*t.walk*t.walk/(.8*kWork*M); } t.best=std::max(t.swim,t.run); if (p.realm==Realm::open) { t.run=0; t.walk=0; t.best=t.swim; } }
    if (t.go==0) t.go=t.walk; t.best=std::max(t.best,t.run);
    // ---- climbing
    const bool aloft=p.realm==Realm::crowns; if (!under && !shore) {
        double held=0, arm=0; bool closes=false; for (int i=0;i<o.limbCount;++i) { const auto& l=o.limbs[std::size_t(i)]; const auto& e=o.bits[std::size_t(l.first+l.links-1)]; const bool soft=e.q<=.01 && o.bits[std::size_t(l.first)].q<=.01 && l.length>12*radius(e); const double f=climb::holds(kPull*e.muscle*kPi*e.w*e.h*.3,l.ends,soft,e.w,e.q); held+=f; arm=std::max(arm,l.length); t.digs=std::max(t.digs,std::min(1.,kPull*e.muscle*.3/(kGround*kClaw))*std::min(1.,e.q*10)); closes|=(l.ends>=2 || soft) && f>.1*M*w.g; }
        // A body without legs that is long enough winds itself round.
        if (!t.stands) { const auto& b=o.bits[std::size_t(o.trunk/2)]; double girth=0; for (int i=0;i<o.trunk;++i) girth+=radius(o.bits[std::size_t(i)])/o.trunk; const double stout=16*girth/o.L; held+=2*2*climb::kRub*kPull*b.muscle*kPi*b.w*b.h*.3*flex/(1+stout*stout); closes|=flex>.5 && stout<1; }
        t.climbs=std::min(1.,.5*held/(1.5*M*w.g)); if (aloft && t.climbs<.05) t.climbs=0;      // half of the limbs hold while the others step, and a step takes half as much again
        const double arms=arm+.3*o.L*flex, high=t.height*.7+(o.high-o.low)*.25, bough=climb::bears(M*w.g/(closes && o.limbCount>=4 ? 2 : 1)); const double perch=closes ? bough : std::max(bough,climb::broad(high)), twig=std::max(0.,perch-arms); if (aloft) { t.perch=perch; t.twig=twig; }
        if (aloft) { const double slow=.5*t.climbs; t.walk*=slow; t.run*=slow; t.go=t.walk; t.best=t.run; t.cost=.8*t.cost+.2*climb::cost(M,w.g);       // GIVEN(boughs): among branches half as fast as on the ground, a fifth of the way up or down
            const double legs=t.height+.2*o.L, floats=2*M*w.g/(w.air*std::max(o.area*.3+.5*o.sheets,1e-9)); t.break_+=climb::kFalls/std::max(t.climbs*t.climbs,1e-3)*climb::kills(t.stands ? t.stress : .1*power(M/45,1./3),climb::lands(p.tall/3,w.g,legs,floats)); } }
    // Who sits up high can let go. Even spiders and ants without any wings steer their fall back to a trunk, nine times in ten, and leap when they are attacked (Yanoviak, Munk & Dudley 2015).
    if (!under && !shore && p.tall>3) { t.drop=p.tall/3*std::min(1.,t.climbs/.3); const double lies=.3*(o.area-2*o.sheets); t.loads=M*w.g/std::max(lies,1e-12); t.flees=leaps(M*w.g/std::max(lies+o.sheets,1e-12),0,t.drop); }
    // ---- flight: sheets on both sides
    if (!under) { double S=0, span=0, z=0, power_=0, root=1e30, turns=0; std::array<double,Small::kLimbs> roots; bool shared=false; for (int i=0;i<o.limbCount;++i) { const auto& l=o.limbs[std::size_t(i)]; if (l.twin<0) continue; double s=0, out=0; for (int j=0;j<l.links;++j) { const auto& b=o.bits[std::size_t(l.first+j)]; s+=b.sheet*b.L*std::fabs(b.way.x); out=std::max(out,std::fabs(b.b.x)); } if (s<=0) continue; const auto& b=o.bits[std::size_t(l.first)]; S+=s; for (int j=0;j<l.links+l.ends;++j) { const auto& q=o.bits[std::size_t(l.first+j)]; const double x0=q.a.x-b.a.x, x1=q.b.x-b.a.x, y0=q.a.y-b.a.y, y1=q.b.y-b.a.y; turns+=q.kg*((x0*x0+x0*x1+x1*x1+y0*y0+y0*y1+y1*y1)/3+.25*(q.w*q.w+q.h*q.h)); } span=std::max(span,2*out); z+=b.a.z*s; if (!shared) { roots=rootKg(o); shared=true; } power_+=roots[std::size_t(i)]; root=std::min(root,bends(b)*strong(b.mineral,G.chitin)); }
        if (S>0) { z/=S; const double W=M*w.g, rho=w.air; double front=0; for (int i=0;i<o.trunk;++i) front=std::max(front,kPi*o.bits[std::size_t(i)].w*o.bits[std::size_t(i)].h); front+=.1*S*0; const double A=1.1*W*W/(2*rho*kPi*span*span/4), B=.5*rho*front*.15, vmp=power(A/(3*B),.25), stall=std::sqrt(2*W/(rho*S*(M<.001 ? 3 : 1.8))), still=2*W/(rho*S*1.6); const auto ideal=[&](double s) { return A/s+B*s*s*s; };
            // The muscle throws the wing up and down as well, twice a beat; on its way down the wing gives that back to the air, up to half of the work of the air [van den Berg & Rayner 1995]. Its tips go up and down by a fifth of the way flown in a beat at least [Taylor et al. 2003].
            double v=0, P=1e30, needs=0; for (double k=stall;k<=2.2*std::max(vmp,stall);k*=1.08) { const double cd=.014+2.6/std::sqrt(std::max(1.,rho*k*S/span/w.airMu)), airs=1.2*ideal(k)+.5*rho*S*cd*3*k*k*k, often=std::max(.2*k/(.89*span),std::sqrt(std::max(0.,still-k*k))/(1.32*span)), quick_=2*kPi*1.1*often, toss=often*turns*quick_*quick_*(G.chitin ? .6 : .75), all=std::max(airs+.5*toss,.5*airs+toss); if (all<P) { P=all; v=k; needs=often; } }
            const double cd=.014+2.6/std::sqrt(std::max(1.,rho*v*S/span/w.airMu)), beat=power(M,3./8)*std::sqrt(w.g)*power(span,-23./24)*power(S,-1./3)*power(rho,-3./8), most=std::min(105.,57*beat);      // flight muscle gives 87 W/kg in level flight and 105 in a climb
            // Four fifths of what flight muscle burns is heat. Moths, bees and dragonflies shiver before they start until it is warm (Heinrich 1974); a small bare body loses that heat to the wind of its flight at once.
            const double thick=2*std::sqrt(front/kPi), coat=thick*.0255/((2+.6*std::sqrt(rho*v*thick/w.airMu))*.0255*.0255)+hair/.04+fat/.2+skin/.4, bare=std::max(1e-30,o.area-1.6*o.sheets); double at=hottest, brisk=1; for (int k=0;k<4;++k) { brisk=power(std::min(1.,pace(at)/4.1),.7); at=std::min(std::max(39.,hottest),hottest+(1/kWork-1)*std::min(P,power_*most*brisk)*coat/bare); } const double gives=power_*most*brisk;
           
            const double lifts=gives/P; t.lifts=lifts; const bool holds=std::fabs(z-o.centre.z)<.25*o.L+.3*S/std::max(span,1e-9) && W*.5*span*.25*2*std::min(1.,lifts)<root;
            if (holds && lifts>.05 && lifts<=1.15) { t.best*=1+.5*lifts; t.climbs=std::max(t.climbs,.5*lifts); }       // too weak to fly, wings still lengthen a leap and help up a slope (Dial 2003)
            // Who climbs and has sheets glides from one height to the next: it pays for the climb and gets the way for nothing. What its wings already give makes the way longer, so a glider becomes a flyer little by little; the height lost is paid for all the same, by the climb or by the wings.
            const bool heights=t.climbs>.3 && p.tall>3; if (holds && heights) { const double drags=B+.5*rho*S*cd, soars=std::max(stall,power(A/drags,.25)), sinks=(A/(soars*soars)+drags*soars*soars)/W, far=1/std::max(sinks*(1-.9*std::min(1.,lifts)),.02);
                if (soars*soars<w.g*p.tall && far>1) { const double c=w.g*std::max(sinks,.02)/kWork+.1*t.cost, rises=.3*std::max(t.walk,.05*t.run), goes=far/(1/std::max(rises,1e-6)+far/soars); t.glide=soars; t.best=std::max(t.best,soars); t.flees=std::max(t.flees,leaps(1e9,far,t.drop)); if (goes/c>t.go/std::max(t.cost,1e-9)) { t.go=goes; t.cost=c; } } }
            const double start=std::max(t.run,.5*t.run+1+(t.climbs>.3 ? std::sqrt(w.g*p.tall) : 0));      // it must first get as fast as its wings need: by a run, a leap, or a fall from what it climbs, half of it turned into speed; or have the power to hang in the air, as insects do. Nerves can call a warm muscle a hundred times a second; what lets flies and bees beat faster is not in here
            if (holds && lifts>1.15 && needs<100*power(1.85,(std::min(at,42.)-37)/10) && (stall<=start || gives>1.6*W*std::sqrt(W/(2*rho*kPi*span*span/4)))) { t.climbs=1; t.glide=0; t.fly=v*std::min(2.,power(gives/P,1./3)); const double c=P/(kWork*M*v); t.go=.5*v; t.cost=c*1.3; t.best=std::max(t.best,t.fly); } } }
    // ---- its day
    // At the moment breath sets the limit; over days no animal keeps up more than seven times what it burns at rest (Peterson et al. 1990).
    // A shell of chitin does not grow with the body: it is cast, and till the new one is hard the body hides and eats nothing (Skeleton.h).
    double soft=0; if (G.chitin && outside>.5*hard && hard>.01*M) { skeleton::Place here; here.g=w.g; here.fluid=under ? 1025 : w.air; const auto c=skeleton::cast(std::max((t.stands ? t.height : 0)+o.high-o.low,power(M/1060,1./3)),plate/outside,here); const double years=4*power(M,.2); soft=std::min(3.,skeleton::kCasts*c.danger*c.days/365/years); t.break_+=skeleton::kCasts/years*c.sinks; }
    // And it cracks where flesh over bone only bruises, if the body falls from its own height: once in some years anybody does.
    if (outside>.5*hard && hard>.01*M) { const double tall=std::max((t.stands ? t.height : 0)+o.high-o.low,power(M/1060,1./3)), R=.62*power(M/1060,1./3), mineral=salt/hard, need=.7*skeleton::blowWall({stiff(mineral,G.chitin),strong(mineral,G.chitin),0,0},R,.5*M*w.g*(under ? .03 : 1)*tall), q=need*outside/std::max(plate,1e-30), q2=q*q; t.break_+=.3*q2*q2/(1+q2*q2); }      // GIVEN(falls): three falls in ten years, from the height of its middle, and seven tenths of a solid wall do when it has struts
    const double tissueW=t.restW*(1+soft+viscera::digesting(G.gut*inside))+(t.brainKg*11+(G.inside.pump*viscera::kPumpW+G.inside.breath*viscera::kBreathW)*inside*M)*std::min(1.,t.pace/4.1)+eyes*8*std::min(1.,t.pace/4.1)+outside*2e7*1.5/3.156e7; double spare=std::max(0.,t.oxygenW-tissueW); const double wants=t.cost*M*t.go; if (wants>.7*spare) t.go*=.7*spare/std::max(wants,1e-30); const double busy_=std::max(1e-9,G.roam*.5*t.awake); t.go=std::min(t.go,6*t.restW/(t.cost*M*busy_)); const double moves=t.cost*M*t.go*G.roam*.5*t.awake; t.needW=tissueW+std::max(moves,chill)+1e-30; if (t.oxygenW<tissueW) t.break_+=20*(tissueW/std::max(t.oxygenW,1e-30)-1);
    // GIVEN(frost): blood freezes a degree below nought, and one winter of it kills. The small lie it out in the ground below the frost; a body of three kilograms finds such a hole every second time, a heavy one never; by digging.
    t.break_+=6*ice*M/(M+3);
    if (t.stress>0) { const double k=t.stress*3; t.break_+=2*k*k*k*k; } if (!under && !shore) { t.dries=(.02+p.dry)*(1-.95*(1-(1-G.seal)*(1-cover)))*2*(o.area-(G.chitin ? 1.6*o.sheets : 0))/std::max(M,1e-30); t.break_+=t.dries; if (!G.chitin) t.dries*=1-1.6*o.sheets/std::max(o.area,1e-30); const double storm=.5*w.air*400*o.sheets*.02/(M*w.g*(t.climbs>.3 ? 4 : 1)); const double off=storm*storm/(1+storm*storm); t.break_+=5*off*climb::kills(t.stands ? t.stress : .1*power(M/45,1./3),climb::lands(std::max(p.tall/3,1.),w.g,t.height+.2*o.L,2*M*w.g/(w.air*std::max(o.area*.3+.5*o.sheets,1e-9)))); }       // a tenth of its water a day through a bare square metre a kilogram; a fiftieth of a folded sheet still catches the wind; claws that carry a climber up a stem hold it four times as well. Who is blown off dies of the fall, so the small only find themselves elsewhere. GIVEN(gales): five a year; by the weather of the planet
    if (!under && !shore) { const double sheds=o.area*(40+room); if (t.needW>sheds) t.break_+=2*(t.needW/sheds-1); }
    // Table 1 of McCoy & Gillooly 2008, wet weight four times the dry: a cold kilogram at 20 degrees loses .68 of its number a year, a mammal .31 at its 37, a ninth of what a cold one that warm would. That counts all who die, eaten or not.
    // GIVEN(frail): half of it is for storms, hunger, sickness and hunters too small to be reckoned; the hunters here take about as much again. How far warm cells spare a body goes evenly with them; by what they spare it.
    t.frail=.34*t.pace/(1+8*G.warm*std::min(1.,t.hearth)); t.deaths=.04+t.frail*power(M,-.25)+t.break_;        // droughts, storms and floods ask nobody for its size
    // ---- its food
    const auto& head=o.bits[0]; const double r=G.mouth*radius(head); t.mouth=r; t.hardMouth=std::min(1.,head.q*8*(.3+.7*head.mineral/.72)); t.digs=std::max(t.digs,.5*t.hardMouth); double claws=0, hands=0, comb=0, longest=0, broad=0; for (int i=0;i<o.limbCount;++i) { const auto& l=o.limbs[std::size_t(i)]; const auto& b=o.bits[std::size_t(l.first)]; const double from=soma::len(b.a-o.bits[0].a); const double idle=!steps[i] ? 1 : std::max(0.,n-3+mind)/n, holds=detail::grips(o,l); if (from<l.length && idle>0) { hands+=idle*kPull*b.muscle*kPi*b.w*b.h*.15; if (!steps[i]) longest=std::max(longest,holds*lifts(o,l,g,G.chitin)*(l.length-from)); broad=std::max(broad,holds*idle*(under ? 1 : std::min(1.,2*lifts(o,l,g,G.chitin)))*(l.length-from)*std::min(1.,12*radius(b)/l.length)); claws=std::max(claws,std::min(1.,8*b.q)); } for (int j=0;j<l.links+l.ends;++j) { const auto& q=o.bits[std::size_t(l.first+j)]; comb+=(q.L*2*q.w*.01/(.01+q.w)+.5*q.sheet*q.L)*(from<l.length ? 1 : .2); } }
    t.bite=(kPull*head.muscle*kPi*head.w*head.h*.3*(1-inHead))*(.1+.9*t.hardMouth)+hands*claws; t.maw=std::min(1060*2.1*r*r*r,t.bite/(3*w.g)); t.holds=hands/(3*w.g); t.legs=t.stands ? M*std::clamp(.45/std::max(t.load,1e-3)-1,0.,1.) : .5*M; t.near=.7*t.length+longest+.7*power(M,.25)*mind*(under ? .3 : 1); t.filter=kPi*r*r+comb*.3; t.reach=longest;
    // GIVEN(crops): what stands on the ground is cropped by lips and teeth, and they do not grow with the girth behind them: a hippopotamus has the widest, .22 of the cube root of its volume to each side, cattle and sheep .05. Before, a body as round as a barrel ate the most.
    const double crop=.22*power(M/1060,1./3);
    const double wall=1+6.5*G.warm; t.gutKg=G.gut*M*inside; t.crop=.5*t.gutKg; const double pipe=o.L/(2*girth), flows=.4+.6*pipe/(.6+pipe);       // a long gut keeps food in order, a round one stirs new into old: Penry & Jumars 1987
    const Fore fore=detail::fore(o,t); const double ground=floor-t.height;
    // The mouth has to come to the prey, or hands that bring it: what runs with its mouth to the ground bites what lies under it. GIVEN(aims): a tenth is caught all the same.
    t.fore=t.stands && !under ? t.length*lies : t.length; if (t.stands && !under) { const double up=std::clamp(-o.bits[0].way.y,-1.,1.), off=std::max(0.,std::fabs(dmath::atan2(up,std::sqrt(std::max(0.,1-up*up))))-fore.turn); double grabs=0; for (int i=0;i<o.limbCount;++i) if (!steps[i]) { const auto& l=o.limbs[std::size_t(i)]; if (soma::len(o.bits[std::size_t(l.first)].a-o.bits[0].a)<l.length) grabs=std::max(grabs,detail::grips(o,l)*(.3+.7*mind)); } t.aims=std::max({.1,grabs,off<kPi/2 ? dmath::cos(off) : 0.}); } t.aims*=steer;
    // One sees over what grows or through it: of a line of sight through leaves a seventh is left after 2/(.6*their m2 in a m3) m, and no more is counted. GIVEN(veils): 2 m2 of leaves over a m2 of open land, 1 under trees and in barrens (deserts 1.3, Asner et al. 2003), and half a metre of undergrowth in woods; twice as thick at the ground as in the mean and thinning evenly to nought at the tips, so every bit of height opens the view. In mixed prairies the lowest 10 cm hold 59 to 77 % of the grass, in a tall one 34 (Lane et al. 2000).
    // How high its eyes come, with the trunk bent up as far as it goes, and how much of the world is before them. An eye in the skin sees the half that its own body does not hide, one on a stalk sees over the body.
    // GIVEN(views): two eyes that look away from each other see everything, and what grows out of the same segment as wide as the body itself hides half of it; by the shape of the body round each eye.
    // Before its mouth an eye on the first segment sees at once. One further back looks along the flank, and the front hides what lies before it as far as the line from the eye over the widest place in front of it comes down to the axis.
    double views=0, ahead=0; { const double nose=(o.bits[0].a.y+o.bits[0].b.y)*.5, rise=std::max(0.,fore.high-nose); t.eye=nose+rise; double top=-1e18; for (int i=0;i<o.eyeCount;++i) { const auto& e=o.eyes[std::size_t(i)]; const auto& b=o.bits[std::size_t(e.row)]; double up=(b.a.y+b.b.y)*.5+(fore.row>0 ? rise*std::max(0.,1-double(e.row)/fore.row) : rise), long_=0; const double thick=radius(b);
            if (e.stalk>=0) { const auto& q=o.bits[std::size_t(e.stalk)]; const double ball=4.2*e.radius*e.radius*e.radius*1050, bent=(ball+.5*q.kg)*(under ? .1*w.g+2 : w.g*3)*q.L, holds=q.q>.01 ? bends(q)*strong(q.mineral,G.chitin)*undented(q,G.chitin) : .2*kPull*radius(q)*q.w*q.h, stiffly=std::min(1.,holds/std::max(bent,1e-30)); long_=q.L*stiffly; up+=q.way.y*long_; }
            double hidden=0; for (int k=0;k<o.limbCount;++k) if (o.limbs[std::size_t(k)].row==e.row) hidden+=2*radius(o.bits[std::size_t(o.limbs[std::size_t(k)].first)]); const double over=thick/(thick+long_); views+=.5*(1+std::sqrt(std::max(0.,1-over*over)))*(1-.5*std::min(1.,hidden/(4*thick))*over); top=std::max(top,up);
            double wide=0, way=.5*b.L; for (int k=0;k<e.row;++k) { const auto& q=o.bits[std::size_t(k)]; wide=std::max(wide,radius(q)); way+=q.L; } const double rises=thick+long_-wide; ahead=std::max(ahead,e.row==0 ? 1. : rises>0 ? 1/(1+way*wide/(rises*o.L)) : 0.); }
        if (o.eyeCount) t.eye=top; t.eye-=ground; views=std::min(1.,views); }
    t.veil=under || shore || aloft ? 0 : p.tall>5 ? .5 : p.tall; t.clear=t.veil/(.6*(p.tall>.3 && p.tall<5 ? 2 : 1));
    const double top_=fore.high-ground+longest, busy=G.roam*.5*t.awake;
    const double mouthAt=o.bits[0].a.y-(floor-t.height), down=t.stands ? o.bits[0].a.y-fore.low+.35*std::max(rootAt,0.)+longest+2*radius(o.bits[0]) : .7*o.L*flex*(1-1./o.trunk)+longest+2*radius(o.bits[0]), stoops=mouthAt<=down ? 1 : 1/(1+4*(mouthAt/down-1)*(mouthAt/down-1));       // GIVEN(kneels): knees give a third of the leg.       // a mouth that does not reach the ground must lie down for every bite
    const double sees=std::min(std::min(under ? 15. : 300.,.02*t.sight/6e-7*.1)*std::min(1.,p.light*20),200.)*views, spots=t.veil>0 ? std::min(sees,2*t.clear*(t.eye<t.veil ? 1/(2-std::max(0.,t.eye)/t.veil) : t.eye/t.veil)) : sees;
    // Nobody runs faster than it can stop before what it sees or feels in its way, with six tenths of its weight for a brake.
    if (!under && t.fly<=0) { t.best=std::min(t.best,std::sqrt(1.2*w.g*(t.near+spots*ahead))); t.run=std::min(t.run,t.best); }
    for (int k=0;k<foods;++k) { const auto& f=kFare[k]; if (k==flesh || p.gives[std::size_t(k)]<=0) continue; const double apart=(G.tune-f.suits)/.45, suits=1/(1+apart*apart); t.keeps[std::size_t(k)]=f.kept*flows*(.15+.85*suits); double finds; const double chews=k==seeds ? 1 : 1-f.tough*(1-t.hardMouth);
        if (k==motes) finds=t.filter*(under || shore ? std::max(p.current,t.go*G.roam) : 0)*f.stock*.6; else { double wide=2*(under ? r : std::min(r,crop))+.4*broad, access=1; if (k==leaves) access=std::max(t.climbs,std::clamp(top_/std::clamp(p.tall,1e-3,5.),.02,1.)); if (k==seeds) { wide+=.15*spots+.1*t.near; access=(.6*stoops+.4*t.climbs)*opens(nuts(M,t.bite),p.nut); } if (k==roots) { access=t.digs; wide+=.1*t.near; } if (aloft && k!=film) access=t.climbs*dmath::exp(-t.twig/climb::kFood); if (!aloft && (k==film || k==soil || k==grass)) access=stoops; if (p.realm==Realm::open) access=0; finds=wide*t.go*busy*f.stock*access*chews*(k>=grass ? steer : 1); }
        const double gut=t.gutKg*(k==soil ? 1 : wall)*f.joule/(f.days*86400*4.1/std::max(t.pace,1e-6)); t.finds[std::size_t(k)]=finds; t.gut[std::size_t(k)]=gut; }       // what is dead in soil is taken apart by the germs in the gut, not by its wall, and they work as fast in a cold body of 37 degrees as in a warm one
    { const auto& f=kFare[flesh]; const double apart=(G.tune-f.suits)/.45; t.keeps[flesh]=f.kept*flows*(.15+.85/(1+apart*apart)); t.gut[flesh]=t.gutKg*wall*f.joule/(f.days*86400*4.1/std::max(t.pace,1e-6)); t.near+=sees*(.1+.9*ahead); }       // flesh: here only what the gut takes; what it finds depends on the others
    t.roost=t.climbs*std::min(1.,p.tall/3);
    // Living bone grows by being laid on outside and taken away inside: all that ever lay within the outer edge was made once. That costs a bone among muscles nothing much, a pipe round them its whole section over its wall. Chitin is cast instead (Skeleton.h).
    t.young=std::max(G.young*M,1e-9); t.youngLeast=2e-9; t.tissue=7e6+(1.2e7*built+skeleton::kSalt*salt*(1/(G.chitin ? w.lime : w.phosphate)[under]-1))/M;
    // Until then it grows as fast as a body can, on what its parents bring or have laid down, and shares their fate. A mother with less to give than one child takes raises it slower; more, and she raises several at once.
    { const double x=left(t)/M, unit=t.tissue*M/(t.fedW*3.156e7); t.costs=1.3*upkeep(x); t.fedY=unit*grown(x); const double one=t.costs*unit*x/3*t.fedW/t.restW; t.atOnce=std::max(1.,t.fedY/one); t.fedY=std::max(t.fedY,one); t.growsY=t.fedY; const double step=dmath::log(1/x)/kAges; t.steps_=dmath::log(t.kg/left(t))/kAges; for (int a=0;a<kAges;++a) { const double m=aged(t,a), y=m/M; t.growsY+=step*unit*y/grows(y); const double q=power(y,1./3); t.ages[std::size_t(a)]={m,power(y,.75),std::sqrt(y),q,t.frail*(power(m,-.25)-power(t.kg,-.25)),t.dries*(1/q-1)}; } }
    return t; }

/// What it takes to rear a brood too big for the body, W for a metre of way to it: `P` W of food go to the young, `joule` a kilogram of it, `away` m from the camp to the food, `solid`: it comes in lumps that a mouth or a hand can hold.
/// GIVEN(loads): half of what the gut holds can be brought up again, a hand holds for long a third of its force, and who only lies can drag half its own weight. The young on a back hold on by themselves.
/// Way: 0 laid down or borne within, 1 carried about in the arms, 2 on the back, 3 fetched for with the gut, 4 with the mouth, 5 with the hands.
struct Rears { double W=0; int way=0; };
inline Rears rears(const Trait& t, double P, double joule, double away, double busy, bool solid) {
    const double brood=t.atOnce*left(t), within=.12*t.kg; const double path=t.go*busy, mean=.4*brood; if (brood<=within) return {t.cost*mean*path,0};       // GIVEN(womb): an eighth of the body is borne within
    Rears best{1e300,3}; const auto tries=[&](double W, int way) { if (W<best.W) best={W,way}; };
    if (mean<std::min(t.holds,t.legs)) tries(t.cost*mean*path,1); if (mean<t.legs*(t.stands ? 1 : 0)) tries(t.cost*mean*path,2);
    const double kg=P/joule; const auto fetch=[&](double load, int way) { load=std::min(load,t.legs); if (load<=0) return; const double n=kg/load; tries(t.cost*(load*n*away+t.kg*std::max(0.,2*n*away-path)),way); };
    fetch(t.crop,3); if (solid) { fetch(t.crop+t.maw,4); if (t.holds>0) fetch(t.crop+t.maw+t.holds,5); } return best; }

/// What goes down of a food at a stock of 0..1, W.
inline double eats(const Trait& t, int food, double stock) { const double f=t.finds[std::size_t(food)]*stock, g=t.gut[std::size_t(food)]*thins(food,stock); return f>0 ? f*g/(f+g) : 0; }

// GIVEN(hides): nine in ten that a hunter comes near are not noticed or get away before the chase; by colours, burrows and nights.
struct Prey { double kg=0, best=0, turn=1, tough=0, length=0, go=0, roam=0, awake=1, roost=0, fly=0, near=0, perch=0, loads=0, drop=0, flees=0, eye=0; Prey()=default; explicit Prey(const Trait& t) : kg(t.kg), best(t.best), turn(t.turn), tough(t.tough), length(t.length), go(t.go), roam(t.roam), awake(t.awake), roost(t.roost), fly(t.fly), near(t.near), perch(t.perch), loads(t.loads), drop(t.drop), flees(t.flees), eye(t.eye) {} };
/// From how far one can be seen from another over and through what grows: the line between them runs through leaves as far as it lies below their tops.
inline double shows(const Trait& w, double from, double to) { const double high=std::max(from,to), low=std::min(from,to); if (low>=w.veil) return 1e9; const double x=high/w.veil, y=low/w.veil; return 2*w.clear/(x<=1 ? std::max(2-x-y,1e-9) : (1-y)*(1-y)/(x-y)); }
// GIVEN(stalks): prey runs when the hunter is at .15 of the way from which it can be seen, and has to be caught within 3 kg^.25 s, ten for a lion. So whoever sees far has a start.
/// How well one hunts another, m2 a second. Who is up while the other lies cold finds it a fifth as fast, but seven in ten times hidden, and not at all if it sleeps where the hunter cannot climb.
inline double hunts(const Trait& a, const Prey& b) {
    const double size=b.kg/a.kg; if (size>6 || size<1e-6) return 0; const double open=shows(a,a.eye,b.eye), spots=std::min(a.near,.7*a.length+a.reach+open), warned=std::min(b.near,.7*b.length+open); const double s=size*size*size, v=b.best*b.turn/std::max(a.best*a.turn,1e-9)+.15*warned/std::max(3*a.best*std::sqrt(std::sqrt(a.kg)),1e-9), v2=v*v, k=b.tough/std::max(a.bite,1e-12);
    // Who takes wing or leaps from its bough is out of reach of whoever cannot fly: it must be had in the third of a second before it is off the ground, out of all the way from where it noticed.
    const double pounce=.3*a.best+.5*a.fore+a.reach, away=a.fly>0 ? 1 : 1-(b.fly>0 ? 1 : b.flees)*warned/(pounce+warned+1e-30);
    // Up in the crowns the light sit where the heavy cannot follow.
    const double thin=climb::follows(a.twig,b.perch);
    const double meets=thin*.2*(std::min(spots,40*b.length)+.5*b.length)*(a.go*a.roam*.5+b.go*b.roam*.5+1e-3*a.reach); const double idle=std::max(0.,a.awake-b.awake)*.3*(1-std::max(0.,b.roost-a.climbs)), slow2=v2*.04; return a.aims*meets*away*size/(size+.01)*(1/(1+s))*(1/(1+v2*v2)+idle/(1+slow2*slow2))*(1/(1+k*k)); }

// ---- Descent ------------------------------------------------------------------------------------------------------------------------------------------
/// The same animal while it is small: of the same build, so its speed goes with the root of its length (Hill 1950 gives the same speed to all; the small have less wind), its skin with the square.
struct Brood { std::array<Prey,kAges> at; Brood()=default;
    explicit Brood(const Trait& t) { for (int a=0;a<kAges;++a) { Prey y(t); y.kg=t.ages[std::size_t(a)].kg; const double q=power(y.kg/t.kg,1./3), root=std::sqrt(q); y.length*=q; y.eye*=q; y.near*=q; y.best*=root; y.go*=root; y.tough*=q*q; y.fly=0; y.flees=leaps(y.loads*q,0,y.drop); y.perch*=power(y.kg/t.kg,1/3.5); at[std::size_t(a)]=y; } } };

/// What a grown hunter that meets `b` at the rate `meets` is worth as a teacher: its child of `kg` goes for less, holds less and bites with the square of its length, so what is left for it is the small and the soft. How far and how fast it looks is reckoned in leaves().
inline double takes(const Trait& a, double kg, const Prey& b, double meets) {
    if (meets<=0) return 0; const double big=b.kg/a.kg, own=b.kg/kg, x=kg/a.kg, q4=power(x,4./3), k=b.tough/std::max(a.bite,1e-12); if (own>6) return 0;
    return meets*(big+.01)/(big+.01*x)*(1+big*big*big)/(1+own*own*own)*(1+k*k)/(1+k*k/q4); }

struct Kin { int number=0, parent=-1, place=0; double born=0, gone=-1; Genome genome; Trait trait; double many=0; double worth=0; long since=0; std::array<double,foods> diet{}; double hunted=0, full=0, hunt=0, bears=0, feasts=0, feasts2=0; Ages lost{}, young{}; std::array<double,foods> brood{}; Brood small; Prey grown; int slot=0; double stride=.3; Rears care; };       // care: how it feeds and carries its young; many: a m2 of its place; worth: ln of grown children each leaves; since: the try it was founded at; feasts: W of flesh it comes upon, all prey together; feasts2: sum of the same to the power 1.5, see wants()

/// GIVEN(pace): children that try their luck in one line in a million years. Bodies drift apart by themselves here, and so they did on Earth: the ln of the mass of two lines spreads by .0047 a try and line
/// (twelve planets, lines apart for 80 to 5000 tries), by .088 a million years and line among carnivores (Harmon, Phylogenetic Comparative Methods, ch. 4), .04 in the mean of 42 groups of beasts (Harmon et al. 2010).
/// So 8 to 19; the largest on land went from 10 kg to 10 t in some 36 million years (Smith et al. 2010) and here in 930 tries, which gives 26. Taken is what warm beasts give.
inline constexpr double kPace=19;

/// The first animals.
// GIVEN(plans): history begins in the sea with five kinds of a gram or less, each with a mouth and a gut, laid out as great groups of animals were before any of them came to land: a worm; a swimmer with a rod of gristle, two eyes at the front end
// and two girdles a third of the trunk apart; a crawler in a crust with a pair of legs on every fourth segment; a soft one with arms round its mouth and eyes behind them; one that is alike all round, with five arms and no eyes. Neck and chest are only stretches of the trunk where nothing buds.
// Everything in them is genes and goes on changing: how many segments, where the girdles, legs and eyes are and how many, how long, how hard. By an older history, from cells that stay together.
inline constexpr int kPlans=5;
inline Genome founder(int plan) {
    using namespace embryo; struct Set { int gene, value; }; Genome o; const auto lay=[&](std::initializer_list<Set> all) { for (const auto& s:all) o.g[std::size_t(s.gene)]=std::int8_t(s.value); }; const auto at=[](Reads read, Does act) { return direct(read,act); };
    lay({{gMass,-49},{gRoam,40},{gYoung,-40},{gTune,-20},{gGut,20}});
    if (plan==1) lay({{gMass,-40},{gRoam,50},{gClock,95},{gAspect,80},{gBelly,64},{gBrain,12},{gEye,45},{gReach,67},{gZone2,-25},{at(rZone1,dBud),42},{at(rZone2,dBud),-60},{at(rZone3,dBud),60},{at(rFlank,dBud),25},{at(rBack,dBud),-15},
        {at(rFront,dSee),110},{at(rFlank,dSee),40},{at(rBack,dSee),20},{at(rOne,dHard),16},{at(rOne,dShell),-60},{at(rOne,dMineral),20},{at(rTrunk,dMuscle),50}});
    if (plan==2) lay({{gRoam,50},{gClock,110},{gAspect,105},{gChitin,40},{gBelly,64},{gBrain,10},{gEye,45},{gReach,35},{gZone1,-25},{at(rZone1,dBud),42},{at(rFlank,dBud),25},{at(rBack,dBud),-15},{at(rFront,dSee),110},{at(rFlank,dSee),40},{at(rBack,dSee),20},
        {at(rOne,dHard),16},{at(rOne,dShell),110},{at(rTrunk,dMuscle),20}});
    if (plan==3) lay({{gMass,-40},{gRoam,45},{gClock,40},{gBelly,40},{gBrain,14},{gEye,45},{gReach,-35},{gZone1,-35},{at(rFront,dBud),80},{at(rZone1,dSee),1},{at(rZone2,dSee),-90},{at(rFlank,dSee),44},{at(rOne,dMuscle),40},{at(rOne,dLength),20},{at(rOne,dJoints),60}});
    if (plan==4) lay({{gReach,127},{at(rOne,dBud),30},{at(rZone2,dBud),-40},{at(rOne,dJoints),50},{at(rTrunk,dMuscle),20}});
    return o; }

class Descent {
public:
    static constexpr int kMost=240;
    World world; std::vector<Kin> living, gone; std::vector<std::array<double,foods>> stock; std::vector<double> strained; embryo::Dice dice; long tries=0; double ageMy=0; int numbers=0;      // strained: share of its water that all sieves of a place clear, a second
    explicit Descent(World w, std::uint64_t seed) : world(std::move(w)), dice(seed) {
        strained.assign(world.places.size(),0); stock.resize(world.places.size()); for (auto& s:stock) s.fill(1); at_.resize(world.places.size());
        if (world.places.empty()) return;
        for (int p=0;p<kPlans;++p) { Kin k; k.genome=founder(p); k.number=numbers++; int best=-1; double top=-1e9;
            for (int i=0;i<int(world.places.size());++i) if (wet(world.places[std::size_t(i)].realm)) { k.place=i; k.trait=reckon(k.genome,i); k.many=1; if (const double v=leaves(k.trait,i,k.diet,nullptr); v>top) { top=v; best=i; } }
            if (best<0) best=0;
            if (p && top<=0) continue;
            k.place=best; k.trait=reckon(k.genome,best); k.many=1e-3; add(k); } }

    /// The history so far as text: who lives and in what numbers, and of those before them the last common ones of any two. A planet's long history is reckoned once and kept; `Descent(world, kept, seed)` goes on from there, by other luck for every seed.
    std::string kept() const {
        std::map<int,const Kin*> all; for (const auto& k:gone) all[k.number]=&k; for (const auto& k:living) all[k.number]=&k; std::map<int,int> lines; const auto up=[&](int n) { const auto i=all.find(n); return i==all.end() ? -1 : i->second->parent; };
        for (const auto& k:living) for (int n=k.number;;) { const int p=up(n); if (p<0 || lines[p]++) break; n=p; }
        std::set<int> stay; for (const auto& k:living) stay.insert(k.number); for (const auto& [n,many]:lines) if (all.count(n) && (many>1 || up(n)<0)) stay.insert(n);
        std::ostringstream o; const auto bits=[](double x) { std::uint64_t u; std::memcpy(&u,&x,8); return u; }; o<<"descent "<<embryo::kGenes<<' '<<world.places.size()<<' '<<stay.size()<<' '<<std::hex<<bits(ageMy)<<std::dec<<'\n';
        for (const int n:stay) { const Kin& k=*all[n]; int p=k.parent; while (p>=0 && !stay.count(p)) p=up(p); o<<n<<' '<<p<<' '<<k.place<<' '<<std::hex<<bits(k.born)<<' '<<bits(k.gone)<<' '<<bits(k.many)<<std::dec<<' '<<embryo::text(k.genome)<<'\n'; }
        return o.str(); }
    /// Goes on from a history that was kept, on the same planet. Throws std::invalid_argument when the text is not one of this planet or of other genes.
    Descent(World w, const std::string& kept, std::uint64_t seed) : world(std::move(w)), dice(seed) {
        strained.assign(world.places.size(),0); stock.resize(world.places.size()); for (auto& s:stock) s.fill(1); at_.resize(world.places.size());
        std::istringstream in(kept); std::string word; std::size_t genes=0, places=0, many=0; std::uint64_t age=0; const auto real=[](std::uint64_t u) { double x; std::memcpy(&x,&u,8); return x; };
        if (!(in>>word>>genes>>places>>many>>std::hex>>age>>std::dec) || word!="descent" || genes!=std::size_t(embryo::kGenes) || places!=world.places.size() || many>100000) throw std::invalid_argument("not a history of this planet"); ageMy=real(age);
        for (std::size_t i=0;i<many;++i) { Kin k; std::uint64_t born=0, went=0, count=0; if (!(in>>k.number>>k.parent>>k.place>>std::hex>>born>>went>>count>>std::dec>>word) || !embryo::read(word,k.genome) || k.number<0 || k.parent>=k.number || k.place<0 || std::size_t(k.place)>=places) throw std::invalid_argument("a kind that cannot be read");
            k.born=real(born); k.gone=real(went); k.many=real(count); if (!std::isfinite(k.many) || !std::isfinite(k.born) || !std::isfinite(ageMy)) throw std::invalid_argument("a kind without a number"); k.trait=reckon(k.genome,k.place); numbers=std::max(numbers,k.number+1); if (k.gone>=0) { gone.push_back(k); continue; } if (int(living.size())>=kMost) throw std::invalid_argument("too many kinds"); k.since=-1500; add(k); }
        for (int i=0;i<200;++i) settle(); }

    Trait reckon(const Genome& g, int place) { const Whole w(g); embryo::grow(g,w,*small_); return judge(world,world.places[std::size_t(place)],*small_,w); }

    /// ln of the grown children one leaves among those who live there now; what it lives from goes into `diet`.
    /// `self`: the kind it is born to. The grown of a kind leave each other alone, as in settle(), but nobody's child is safe from them.
    double leaves(const Trait& t, int place, std::array<double,foods>& diet, double* eaten, int self=-1, double* full=nullptr) const {
        double prey=0, killed=0; Ages lost{}, less{}; const Brood kids(t); const auto finds=[&](const Prey& b, double meets, double joules) { prey+=meets*joules; if (meets>0) for (int a=0;a<kAges;++a) less[std::size_t(a)]+=takes(t,kids.at[std::size_t(a)].kg,b,meets)*joules; }; const Prey self_(t); const Kin* of=nullptr;      // hunters know a child by its parents' looks; who comes from elsewhere is met like anyone
        for (const int i:at_[std::size_t(place)]) if (living[std::size_t(i)].number==self) of=&living[std::size_t(i)]; for (const int i:at_[std::size_t(place)]) { const auto& k=living[std::size_t(i)]; const double sought=k.hunt>0 && of ? wants(k,*of) : 1; if (const double by=k.many*k.hunt*sought; by>1e-12) for (int a=0;a<kAges;++a) lost[std::size_t(a)]+=hunts(k.trait,kids.at[std::size_t(a)])*by; for (int a=0;a<kAges;++a) if (k.young[std::size_t(a)]>0) finds(k.small.at[std::size_t(a)],hunts(t,k.small.at[std::size_t(a)]),k.many*k.young[std::size_t(a)]*kFare[flesh].joule); if (k.number==self) continue; finds(k.grown,hunts(t,k.grown),k.many*k.trait.kg*kFare[flesh].joule); const double h=hunts(k.trait,self_); if (h>0) killed+=h*k.many*k.hunt*sought; }
        return leaves(t,place,prey,less,killed,lost,diet,eaten,full); }
    /// `brood`: what its growing children take of every food, W for each grown one and a full stock, and of flesh the share of what it could find; `young`: what they weigh at every age, kg for each grown one.
    double leaves(const Trait& t, int place, double prey, const Ages& less, double killed, const Ages& lost, std::array<double,foods>& diet, double* eaten, double* full, std::array<double,foods>* brood=nullptr, Ages* young=nullptr, double* bears=nullptr, Rears* care=nullptr) const {
        const auto& s=stock[std::size_t(place)]; double take[foods]{}, sum=0;
        for (int k=0;k<foods;++k) if (k!=flesh) take[k]=eats(t,k,s[std::size_t(k)])*t.keeps[std::size_t(k)]; const double gut=t.gut[flesh]; if (full) *full=gut/(prey+gut+1e-30); take[flesh]=gut>0 ? prey*gut/(prey+gut)*t.keeps[flesh] : 0;
        double all=0; for (double v:take) all=std::max(all,v); if (all<=0) { diet.fill(0); return -20; } for (int k=0;k<foods;++k) { const double q=take[k]/all; diet[std::size_t(k)]=q*q*q; sum+=diet[std::size_t(k)]; } double gains=0; for (int k=0;k<foods;++k) { diet[std::size_t(k)]/=sum; gains+=diet[std::size_t(k)]*take[k]; }
        const double yearly=killed*3.156e7; if (eaten) *eaten=yearly; const double spare=gains-t.needW, dies=t.deaths+yearly; if (spare<=0) return std::max(-20.,-3+2*spare/t.needW); 
        constexpr double year=3.156e7; double gives_=0, kgJ=0; bool solid=false; { double plants=0; for (int k=0;k<foods;++k) if (k!=flesh) plants+=world.places[std::size_t(place)].gives[std::size_t(k)]; for (int k=0;k<foods;++k) { const double q=diet[std::size_t(k)]; gives_+=q*(k==flesh ? .02*plants : world.places[std::size_t(place)].gives[std::size_t(k)])*t.keeps[std::size_t(k)]; kgJ+=q*kFare[k].joule*t.keeps[std::size_t(k)]; if (q>.5) solid=k==flesh || k==seeds || k==roots || k==int(Food::leaves); } }
        const double fed=std::min(spare,3*t.restW), away=.376*std::sqrt(std::max(gains/std::max(gives_,1e-9),(2.71e4*(1-diet[flesh])+1.7e6*diet[flesh])*t.kg));      // GIVEN(ranges): beasts range far wider than what grows back would ask, 2.7 ha a kilogram who eats plants and 170 who hunts (Lindstedt, Miller & Buskirk 1986); a camp in the middle is .376 of the root of that from a meal
        const Rears rear=rears(t,fed,std::max(kgJ,1.),away,std::max(1e-9,t.roam*.5*t.awake),solid); if (care) *care=rear; if (rear.W>=spare) return std::max(-20.,-3+2*(spare-rear.W)/t.needW);
        const double S=std::min(spare-rear.W,3*t.restW)*year, child=left(t), born=S/(t.costs*t.tissue*child)*(child/(child+t.youngLeast)); if (bears) *bears=born; double worth=dmath::log(std::max(1e-30,.5*born/dies))-dies*t.fedY;
        // Then it lives on its own. What must ferment goes with the room in the gut, that is with the mass, what is soaked up at once with the power of three quarters, like hunger (Demment & Van Soest 1985): so a small child cannot live on grass. It walks slower past less food. Heat leaves through the skin and hair as short as the child, so it goes with the length only: a small one cannot pay for it alone and grows up cold and slowly, as chicks and blind pups are cold without their mother: nobody burns more than seven times what it does at rest for long (Peterson et al. 1990). Water goes with the skin, and wings come last; hunters come for it by its size.
        double alive=dmath::exp(-std::min(60.,dies*t.fedY)); if (brood) brood->fill(0); const double step=t.steps_; for (int a=0;a<kAges;++a) { const auto& age=t.ages[std::size_t(a)]; const double m=age.kg, x=m/t.kg, eats34=age.eats, finds=age.finds; double best=0; int from=0; for (int k=0;k<foods;++k) { const double f=(k==flesh ? less[std::size_t(a)] : t.finds[std::size_t(k)]*s[std::size_t(k)])*finds, g=t.gut[std::size_t(k)]*thins(k,s[std::size_t(k)])*(k==grass || k==int(Food::leaves) ? x : eats34); if (const double v=f>0 && g>0 ? f*g/(f+g)*t.keeps[std::size_t(k)] : 0; v>best) { best=v; from=k; } }
            const double q=age.long_, room=t.fedW*(eats34-x), lives=t.needW*eats34-t.restW*(eats34-x), needs=std::max(lives,t.sheds*q), hot=t.sheds*q>7*t.restW*eats34 ? -needs : std::min(best-needs,room), cold=std::min(best-lives,room)*t.cool, most=std::max(hot,cold); if (most<=0) return std::max(-20.,-3+2*most/needs); const double grows=most*year/(t.tissue*m); if (young) (*young)[std::size_t(a)]=.5*born*alive*step/grows*m; if (brood) (*brood)[std::size_t(from)]+=.5*born*alive*step/grows*((hot<cold ? lives*t.cool : needs)+most)/t.keeps[std::size_t(from)]/(from==flesh ? prey+1e-300 : s[std::size_t(from)]); const double was=worth; worth-=step/grows*(t.deaths+age.dies+age.dries+(lost[std::size_t(a)]+strained[std::size_t(place)]/(1+m/1e-7))*year); alive*=dmath::exp(std::max(-60.,worth-was)); }
        return std::max(-20.,worth); }

    /// Numbers follow food: a step for everybody, shorter whenever it went too far, so that they come to rest instead of swinging. All steps last the same while, so numbers move as fast as generations follow one another:
    /// a mite's by a third in one, those of a beast that takes eight years by a hundredth. When all moved alike, hunters and hunted drove each other to and fro until one of them was gone.
    void settle(double rate=8) {      // rate: generations that pass in a step
        fed_.clear();
        for (auto& k:living) { const double before=k.worth; double e=0, prey=0, killed=0, squares=0; Ages lost{}, less{}; for (const int i:at_[std::size_t(k.place)]) { const auto& o=living[std::size_t(i)]; const double sought=o.hunt>0 ? wants(o,k) : 1, had=prey; { const auto& y=kids_[std::size_t(k.slot*kMost+o.slot)]; const auto& z=less_[std::size_t(k.slot*kMost+o.slot)]; for (std::size_t a=0;a<y.size();++a) if (y[a]>0) { const double joules=o.many*o.young[a]*kFare[flesh].joule; prey+=y[a]*joules; for (std::size_t c=0;c<less.size();++c) less[c]+=z[a][c]*joules; } if (meets(k,o)>0) for (std::size_t c=0;c<less.size();++c) less[c]+=z[kAges][c]*o.many*o.trait.kg*kFare[flesh].joule; } if (const double by=o.many*o.hunt*sought; by>1e-12) { const auto& y=kids_[std::size_t(o.slot*kMost+k.slot)]; for (std::size_t a=0;a<y.size();++a) lost[a]+=y[a]*by; } prey+=meets(k,o)*o.many*o.trait.kg*kFare[flesh].joule; killed+=meets(o,k)*o.many*o.hunt*sought; squares+=(prey-had)*std::sqrt(prey-had); } fed_.push_back({prey,squares}); const auto used=k.diet; std::array<double,foods> bred{}; Ages born{}; k.worth=leaves(k.trait,k.place,prey,less,killed,lost,k.diet,&e,&k.full,&bred,&born,&k.bears,&k.care); for (std::size_t a=0;a<born.size();++a) k.young[a]=.85*k.young[a]+.15*born[a]; for (std::size_t f=0;f<bred.size();++f) k.brood[f]=.85*k.brood[f]+.15*bred[f]; k.hunt=k.diet[flesh]*k.full+k.brood[flesh]; for (std::size_t f=0;f<used.size();++f) k.diet[f]=.85*used[f]+.15*k.diet[f]; k.hunted=e; k.stride=(before>0)!=(k.worth>0) ? std::max(.001,k.stride*.5) : std::min(.3*std::min(1.,.3/(k.trait.growsY+1/k.trait.deaths)),k.stride*1.15); }
        for (std::size_t i=0;i<living.size();++i) { living[i].feasts=fed_[i][0]; living[i].feasts2=fed_[i][1]; }
        for (auto& k:living) k.many=std::min(100/k.trait.kg,k.many*dmath::exp(std::clamp(k.worth*rate,-k.stride,k.stride)));       // a mussel bank holds some 50 kg a m2
        for (std::size_t p=0;p<world.places.size();++p) for (int f=0;f<foods;++f) { const double gives=f==flesh ? 0 : world.places[p].gives[std::size_t(f)]; if (gives<=0) continue; auto& s=stock[p][std::size_t(f)];
            // GIVEN(motes): what is lighter than a tenth of a milligram is one of the motes and goes down with them; by the mesh of every sieve. The tide mixes the water of a shore with that of the shallows. Larvae in the sea lose a tenth to a quarter of their number a day (Rumrill 1990).
            if (f==motes) { double clears=0; for (const int i:at_[p]) if (const auto& k=living[std::size_t(i)]; k.diet[motes]>1e-6) { const double x=k.trait.finds[motes], g=k.trait.gut[motes]; clears+=k.many*k.diet[motes]*x*g/(x*s+g+1e-300); } strained[p]=clears/(kFare[motes].stock*std::max(world.places[p].depth,8.)); }
            for (int turn=0;turn<3;++turn) { double taken=0, steep=gives; for (const int i:at_[p]) { const auto& k=living[std::size_t(i)]; taken+=k.many*k.brood[std::size_t(f)]*s; steep+=k.many*k.brood[std::size_t(f)]; } for (const int i:at_[p]) if (const auto& k=living[std::size_t(i)]; k.diet[std::size_t(f)]>1e-6) { const double x=k.trait.finds[std::size_t(f)], g=k.trait.gut[std::size_t(f)], m=k.many*k.diet[std::size_t(f)], q=f==soil ? g/(x+g+1e-300) : g/(x*s+g+1e-300); taken+=m*x*s*q; steep+=m*x*q*(f==soil ? 1 : q); }
                s=std::clamp(s+(gives*(1-s)-taken)/steep,s*.1,1.); } }       // what stands where growth and mouths are even: Newton
        for (std::size_t i=0;i<living.size();) { auto& k=living[i]; if (k.many*k.trait.kg<1e-9 || k.many*world.places[std::size_t(k.place)].share*5e14<500) { remove(i); if (living.empty()) return; } else ++i; } }

    void run(long children) { for (long i=0;i<children && !living.empty();++i) { step(); if (i%4==0) settle(); } }

    /// So many million years of life, all its lines trying at once; 540 is what animals have had on Earth. A million tries and more: a minute on one core.
    void until(double my) { for (long i=0;ageMy<my && !living.empty();++i) { step(); if (i%4==0) settle(); } }

    /// One child tries its luck.
    void step() {
        ++tries; ageMy+=1/(kPace*double(living.size())); const int from=dice.pick(int(living.size())); const Kin& of=living[std::size_t(from)]; const auto genome=embryo::child(of.genome,dice); if (genome==of.genome) return; int place=of.place; if (dice.roll()<.12) place=dice.pick(int(world.places.size())); if (!near(of.place,place)) place=of.place;
        Kin k; k.genome=genome; k.place=place; k.trait=reckon(genome,place); double e=0; k.worth=leaves(k.trait,place,k.diet,&e,of.number,&k.full); if (k.worth<=-19) return; const bool same=place==of.place; double like=0, a=0, b=0; std::array<double,foods> diet{}; const double was=of.worth; diet=of.diet; for (int f=0;f<foods;++f) { like+=k.diet[std::size_t(f)]*diet[std::size_t(f)]; a+=k.diet[std::size_t(f)]*k.diet[std::size_t(f)]; b+=diet[std::size_t(f)]*diet[std::size_t(f)]; }
        like/=std::sqrt(a*b)+1e-30; const double size=std::fabs(dmath::log(k.trait.kg/of.trait.kg)); const bool own=!same || like<.7 || size>1.6;
        if (own && k.worth>.05) { k.number=numbers++; k.parent=of.number; k.born=ageMy; k.since=tries; k.many=std::min(of.many*.02,1e-3/k.trait.kg); if (int(living.size())>=kMost) drop(); add(k); return; }
        if (same && k.worth>was-.002*dice.roll()) { auto& o=living[std::size_t(from)]; k.number=of.number; k.parent=of.parent; k.born=of.born; k.since=of.since; k.many=of.many*of.trait.kg/k.trait.kg; k.slot=o.slot; k.small=Brood(k.trait); k.grown=Prey(k.trait); k.young=o.young; k.brood=o.brood; k.hunt=k.diet[flesh]*k.full+k.brood[flesh]; o=k; know(o); } }

private:
    std::shared_ptr<Small> small_=std::make_shared<Small>();
    /// The rarest goes, but who came lately gets its chance. It goes from where most live side by side, so that a crowd in the sea leaves room to the land.
    void drop() { std::size_t w=0, crowd=0; for (const auto& l:at_) crowd=std::max(crowd,l.size()); double least=1e300; for (std::size_t i=0;i<living.size();++i) { const auto& k=living[i]; if (at_[std::size_t(k.place)].size()<crowd) continue; const double v=k.many*k.trait.needW*world.places[std::size_t(k.place)].share*(tries-k.since<1500 ? 1e6 : 1); if (v<least) { least=v; w=i; } }
         remove(w); }
    // Who hunts whom is reckoned once for a pair and kept until one of them changes.
    std::vector<std::vector<int>> at_; std::vector<double> meets_=std::vector<double>(std::size_t(kMost*kMost)); std::vector<Ages> kids_=std::vector<Ages>(std::size_t(kMost*kMost)); std::vector<std::array<Ages,kAges+1>> less_=std::vector<std::array<Ages,kAges+1>>(std::size_t(kMost*kMost)); std::array<bool,kMost> used_{};      // less_: what is left of a prey for the children of its hunter, by the age of both; last the grown prey
    std::vector<std::array<double,2>> fed_;
    /// How much more than its share of time hunter `a` gives to `b`.
    // GIVEN(switches): a hunter looks for what is common more than for what is rare (Murdoch 1969): the time it gives to a prey goes with the root of what that prey yields, half way between taking all alike and going for the commonest only; by its eyes and wits. The root is a middle, not a measured number. All it eats stays the same.
    double wants(const Kin& a, const Kin& b) const { if (a.feasts2<=0) return 1; const std::size_t n=std::size_t(a.slot*kMost+b.slot); double y=meets_[n]*b.trait.kg; for (int c=0;c<kAges;++c) y+=kids_[n][std::size_t(c)]*b.young[std::size_t(c)]; return std::sqrt(y*b.many*kFare[flesh].joule)*a.feasts/a.feasts2; }
    double& meets(const Kin& a, const Kin& b) { return meets_[std::size_t(a.slot*kMost+b.slot)]; }
    void know(const Kin& k) { for (const int i:at_[std::size_t(k.place)]) { const auto& o=living[std::size_t(i)]; if (o.slot==k.slot) { meets(k,k)=0; pair(k,k); } else { meets(k,o)=hunts(k.trait,o.grown); meets(o,k)=hunts(o.trait,k.grown); pair(k,o); pair(o,k); } } }
    void pair(const Kin& a, const Kin& b) { const std::size_t n=std::size_t(a.slot*kMost+b.slot); for (std::size_t y=0;y<=kAges;++y) { const Prey& p=y<kAges ? b.small.at[y] : b.grown; const double m=y<kAges ? kids_[n][y]=hunts(a.trait,p) : meets(a,b); for (std::size_t c=0;c<kAges;++c) less_[n][y][c]=takes(a.trait,a.small.at[c].kg,p,m); } }
    void sort() { at_.resize(world.places.size()); for (auto& a:at_) a.clear(); for (std::size_t i=0;i<living.size();++i) at_[std::size_t(living[i].place)].push_back(int(i)); }
    void add(Kin k) { k.hunt=k.diet[flesh]*k.full; k.small=Brood(k.trait); k.grown=Prey(k.trait); k.slot=0; while (used_[std::size_t(k.slot)]) ++k.slot; used_[std::size_t(k.slot)]=true; living.push_back(k); sort(); know(living.back()); }
    void remove(std::size_t i) { living[i].gone=ageMy; used_[std::size_t(living[i].slot)]=false; gone.push_back(living[i]); living.erase(living.begin()+long(i)); sort(); }
    bool near(int a, int b) { if (a==b) return true; const auto x=world.places[std::size_t(a)].realm, y=world.places[std::size_t(b)].realm; const int far=std::abs(world.places[std::size_t(a)].belt-world.places[std::size_t(b)].belt); if (far>1) return false; const int l=world.places[std::size_t(a)].land, m=world.places[std::size_t(b)].land; if (l && m && l!=m) return dice.roll()<.02; if (x==y) return true; if (far) return false; const auto step=[](Realm r) { return r==Realm::open ? 0 : r==Realm::bed ? 1 : r==Realm::shore ? 2 : r==Realm::crowns ? 4 : 3; }; return std::abs(step(x)-step(y))==1; }
};

} // namespace aiverse::genesis::descent
