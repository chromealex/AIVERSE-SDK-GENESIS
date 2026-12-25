#pragma once
// GENESIS, living among trees and up in them: what a wood round a house gives and takes, and whether a floor pays that lies above the ground. Nothing here is a
// tree house. A floor has a height, and 0 is a height like any other; it hangs on what costs least, trunks that live or posts of their own. What speaks for height:
// beasts and strangers that do not get there, water, damp ground. What speaks against it: the way up, falls, the floor itself, trunks that sway and grow thicker.
// The way up is another one for every body. Who flies glides down for nothing, starts from a height without a leap and never treads a path; who creeps under a
// heavy pull stays on the ground. So the same reasons send one people into the crowns and let another fell the wood, and most live on the ground.
//
//   const auto stand=grove::stand(34,19,.58,true);                      // the trees of the planet: height, from trunk to trunk, pull of the planet
//   const auto p=grove::perch({place,body,time,stand,mover,beasts},{40,2.6,8,900},6,true);   // a floor of 40 m2 for eight, 6 m up on living trunks
//   p.once, p.year                                                      // hours for the house; p.no: why it cannot be
//
// Hours of bare hands as in Shelter.h. Physical: bending and buckling of trunks and beams, work against the pull, flight. Estimates are marked GIVEN and stand in
// docs/given.md. src/Dwell.h asks this for every spot and every house. No engine, no files, no chance.
#include "DetMath.h"
#include "Shelter.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace aiverse::genesis::grove {
using shelter::Body; using shelter::Place; using shelter::Time; using shelter::kPi; using shelter::kHours; using shelter::kNone;
inline double soft(double x) { return 1-dmath::exp(-std::max(0.,x)); }
inline double power(double x, double y) { return x>0 ? dmath::exp(y*dmath::log(x)) : 0; }

// ---- What grows ------------------------------------------------------------------------------------------------------------------------------------------

/// Grown trees of a planet. apartM: from trunk to trunk in a full wood; girthM: across the foot of a trunk; dense: kg/m3 alive; stiff, bend: Pa; years: that a trunk takes to become so.
struct Stand { double tallM=0, apartM=8, girthM=.5, dense=900, stiff=1e10, bend=4e7, years=80; bool any() const { return tallM>2; }
    double across(double h) const { return girthM*std::max(.03,1-h/std::max(tallM,.1)); }       // a trunk is a cone
    double wood() const { return dense*.55*kPi/12*girthM*girthM*tallM/(apartM*apartM); } };      // dry kg on a square metre
// GIVEN(girth): a trunk is so thick that it could be 2.3 times as high before it bent under its own weight, as in woods of the Earth; strength of green wood and of a juicy stem; by the plants of the planet.
inline Stand stand(double tallM, double apartM, double gravityG, bool woody=true) {
    Stand s; s.tallM=tallM; s.apartM=std::max(1.,apartM); if (!woody) { s.dense=950; s.stiff=2e8; s.bend=3e6; s.years=60; }
    s.girthM=std::max(.05,dmath::exp(1.5*dmath::log(std::max(tallM,.1)*2.3/.792))*std::sqrt(s.dense*9.81*gravityG/s.stiff)); return s; }
/// Metres a trunk gives at that height in a storm: its crown catches the wind and folds, so that a quarter of it is left.
inline double sways(const Stand& s, const Place& p, double h) { const double r=s.girthM/2, I=kPi/4*r*r*r*r, push=.5*p.airDense*p.stormMps*p.stormMps*.25*.2*s.apartM*s.tallM; h=std::min(h,s.tallM); return 2*push*h*h*(3*s.tallM-h)/(6*s.stiff*I); }
/// Kilograms one trunk bears at that height beside its own crown, of a thing that shows the wind so many m2 and lies so far to one side.
inline double bears(const Stand& s, const Place& p, double h, double faceM2, double asideM) {
    if (!s.any() || h>=s.tallM*.8) return 0; const double r=s.girthM/2, I=kPi/4*r*r*r*r, thin=s.across(h)/s.girthM, most=.3*s.bend*kPi/4*r*r*r, wind=.5*p.airDense*p.stormMps*p.stormMps*1.2*faceM2;
    const double foot=(most-wind*h)/(sways(s,p,h)+asideM+.1), there=.3*s.bend*kPi/4*r*r*r*thin*thin*thin/(asideM+.1), tall=.25*kPi*kPi*s.stiff*I/(4*std::max(h,1.)*std::max(h,1.)); return std::max(0.,std::min({foot,there,tall})/p.gravity); }

// ---- Who lives there --------------------------------------------------------------------------------------------------------------------------------------

/// How a body gets about. grip: 0..1, how surely it holds to a trunk; hangs: W/kg it takes to stay in the air; glides: metres forward for one down; still: hardly leaves its place.
struct Mover { double grip=.3, flyMps=0, hangs=0, glides=6; bool still=false; bool flies() const { return flyMps>0; } };
/// What it takes to stay in the air (Upright.h) and how fast wings carry best: where the wing just bears, and a third more.
inline Mover flyer(const Body& b, const Place& p, double grip=.5) { const double area=2*power(b.kg/12,2./3), W=b.kg*p.gravity; Mover m; m.grip=grip; m.hangs=p.gravity*std::sqrt(W/(2*p.airDense*area))/.55; m.flyMps=1.33*std::sqrt(2*W/(p.airDense*area)); return m; }
// GIVEN(grip): how well each kind of limb holds to a trunk; by the limbs themselves, their pads and claws.
/// Out of a body of src/Minds.h, whatever its fields are called there now: arms 1 hands, 2 feelers, 3 pincers, 4 twigs.
template<class S> Mover ofMinds(const S& s, const Body& b, const Place& p) {
    constexpr double holds[]{0,.45,.75,.35,.3}; double g=holds[std::clamp(int(s.armKind),0,4)]+(s.legKind==3 ? .15 : 0)+(s.legs==0 ? .1 : 0); if (s.rock>0) g=0; g*=std::clamp(power(60/std::max(b.kg,1.)*9.81/p.gravity,1./3),.2,1.3);
    if (s.lift>0) { auto m=flyer(b,p,std::min(1.,g)); if (s.legs==0 && s.vanes==0) { m.hangs=0; m.flyMps=2; } return m; }       // a bag of gas bears it for nothing and drifts
    Mover m; m.grip=std::clamp(g,0.,1.); m.still=s.still; return m; }
/// Out of a body of src/Upright.h: wings, or how far its forebears lived in the crowns.
template<class S> Mover ofUpright(const S& s, const Body& b, const Place& p) { const double g=std::clamp((.25+.7*s.life.climb)*std::clamp(power(60/std::max(b.kg,1.)*9.81/p.gravity,1./3),.2,1.3),0.,1.); if (s.wings>0) return flyer(b,p,g); Mover m; m.grip=g; return m; }

/// A hunter of the planet. share: how many of all that would eat them are of this kind.
struct Beast { double kg=80; bool climbs=false, flies=false; double share=1; };
// GIVEN(claws): who climbs: what has no legs, and hunters under sixty kilograms that keep among trees; by the bodies of the beasts.
/// Hunters out of a list of src/Bestiary.h that are heavy enough to be a danger to a body of that weight.
template<class All> std::vector<Beast> hunters(const All& all, double bodyKg) {
    std::vector<Beast> o; double sum=0; for (const auto& s:all) { const int plan=int(s.genome.plan); const bool flies=plan==int(decltype(s.genome.plan)::flyer), creeps=plan==int(decltype(s.genome.plan)::serpent); if (!s.hunts || s.massKg<bodyKg*(flies ? .4 : .2)) continue; Beast b; b.kg=s.massKg; b.flies=flies; b.climbs=!flies && s.massKg<(creeps ? 150 : 60); b.share=std::max(1e-6,s.density); sum+=b.share; o.push_back(b); }
    for (auto& b:o) b.share/=sum; return o; }
/// Share of the danger from beasts that is left at that height, 1 on the ground. A walker reaches as high as it stands and leaps; a climber comes, but not by surprise and not up a trunk that is too thin for it.
inline double reached(const std::vector<Beast>& all, const Place& p, const Stand& s, double h) {
    if (h<=0) return 1; const auto walker=[&](double kg) { const double up=.38*power(kg,1./3)+1.5*std::min(3.,9.81/p.gravity), x=h/up; return dmath::exp(-x*x); }; if (all.empty()) return walker(80);
    double o=0; for (const auto& b:all) o+=b.share*(b.flies ? 1 : b.climbs && (!s.any() || s.across(h)>.02*power(b.kg,1./3)) ? std::max(.5,walker(b.kg)) : walker(b.kg)); return o; }
/// The same for others of their kind who come to rob: whoever flies is there at once, whoever climbs comes one by one and is seen.
inline double robbed(const Mover& m, double h) { return m.flies() ? 1 : .3+.7*dmath::exp(-std::max(0.,h)/3); }        // GIVEN(siege): three tenths stay, for a trunk can be cut or burnt

// ---- The way up and the floor ------------------------------------------------------------------------------------------------------------------------------

struct Where { const Place& place; const Body& body; const Time& time; const Stand& stand; const Mover& mover; const std::vector<Beast>& beasts; };
/// What is to stand up there: m2 of its floor, its height, heads, its weight without the floor.
struct Load { double m2=20, highM=2.5, heads=5, kg=600; };
enum class No : std::uint8_t { None, Poles, Trunks, Weak, Still };
/// A floor above the ground. once: hours to put it up; year: hours a year for the house, for the way up, falls, mending, less what danger and damp it is spared; on: living trunks, posts: their own.
struct Perch { No no=No::None; double h=0, once=0, year=0, climb=0, falls=0, mends=0, spared=0, kg=0; int on=0, posts=0; double pays(double each) const { return no==No::None ? once*each+year : 1e18; } };

/// Hours a year for a head to live so high: eight ways down and up a day, an estimate, and all they eat, drink and burn.
inline double climbs(const Where& w, double h) {
    const auto& b=w.body; const auto& m=w.mover; const double g=w.place.gravity, trips=8*365, goods=365*.31*b.kg+1200; if (h<=0) return 0;
    if (m.flies()) {      // height is paid for with wings and got back in the glide; a start from above needs no leap: two seconds of it at twice the force
        const double up=b.kg*g*h/.55*(1-.55*std::min(1.,m.glides/8)), start=b.kg*m.hangs*2*2*soft(h/2), J=trips*(up-start)+goods*g*h/.55; return J/.25/1e6*std::min(w.time.foodHours,6.); }
    const double each=1.3*b.kg*g*h/(.75*b.watts*3600), slow=1+1.5*(1-m.grip); return (trips*each*slow+goods*g*h/(.75*b.watts*3600))*w.time.hand; }      // as Cells.h reckons a pit
/// Hours a year a head loses by falls. How hard one falls goes by the weight over the skin that takes it; small bodies walk away.
// GIVEN(falls): one fall in two hundred thousand ways up for whoever holds badly, half of them dead after 12 m here, a tenth of falls for those who fly: their young.
inline double fallen(const Where& w, double h) { const auto& b=w.body; const double hard=h*w.place.gravity*power(b.kg,1./3)/(12*9.81*4.02), dies=1-dmath::exp(-.7*hard*hard); return 8*365*2*5e-6*(w.mover.flies() ? .1 : 1.05-w.mover.grip)*dies*b.lifeYears*.5*kHours*.35*w.time.hand; }

namespace detail {
/// kg of a beam of poles for that bending, for a metre; three times as high as wide.
inline double beam(double moment) { const auto& m=shelter::matter(int(shelter::Fabric::Pole)); const double d=std::max(.05,power(18*moment*3/m.pull,1./3)); return m.dense*d*d/3; }
}
/// Hours a year for those who live that high: the way up, falls, mending, less what they are spared.
inline void dwells(const Where& w, const Load& l, double h, Perch& o) {
    const auto& t=w.time; const auto& p=w.place; const auto& b=w.body; const auto& s=w.stand;
    // What is got for it. Danger on the ground about the house, for those who sit, play and work there; damp and the small things that live in it.
    const double danger=p.beasts*(b.fire ? .6 : 1)*.004*b.lifeYears*.5*kHours*.35*.3*t.hand*(t.people>400 ? .35 : 1), damp=26*nation::Ground::ramp(300,1800,p.rainMm)*std::min(t.hand,4.);       // GIVEN(prowl): three tenths of the danger waits about the house; twenty-six hours of fever a year from wet ground
    o.climb=climbs(w,h)*l.heads; o.falls=fallen(w,h)*l.heads; o.spared=(danger*(1-reached(w.beasts,p,s,h))+damp*soft(h/2.5))*l.heads; o.year=o.climb+o.falls+o.mends-o.spared;
}
/// h: metres from the ground to the floor; living: on trunks that stand there, else on posts of their own.
// GIVEN(props): four ways to bear a floor: about one trunk with braces, on beams between two, between as many as stand under it, on posts of their own; by the frames that grow out of loads.
inline Perch perch(const Where& w, const Load& l, double h, bool living) {
    using shelter::Fabric; Perch o; o.h=h; if (h<=0) return o; const auto& t=w.time; const auto& p=w.place; const auto& b=w.body; const auto& s=w.stand; if (w.mover.still) { o.no=No::Still; return o; } const double price=t.price[std::size_t(Fabric::Pole)]; if (!(price<kNone)) { o.no=No::Poles; return o; } if (living && !s.any()) { o.no=No::Trunks; return o; }
    const double g=p.gravity, land=w.mover.flies() ? std::min(6.,b.heightM*b.heightM*2) : .6*b.heightM, A=l.m2+land, a=std::sqrt(A), each=150+l.kg/std::max(l.m2,1.), q=each*g, face=a*(l.highM+.4);       // land: where one alights, or steps off the way up; each: kg on a m2 with all who are on it
    const double joists=detail::beam(q*.5*(a/2)*(a/2)/8)/.5+12; double best=1e18;
    const auto take=[&](double kg, double joints, double lasts, int on, int posts, double mends) {
        const double all=joists*A+kg, lift=all*g*h/(75*.3*3600)*t.hand, rail=w.mover.flies() ? 0 : 4*a*1.5*price, way=w.mover.flies() ? 0 : h*(1.4-w.mover.grip)*2.5*std::max(1.,b.kg*g/640)*price*4, once=(all*price*1.4+joints*t.byHand(.4)+lift+rail+way), worn=once*.5/lasts+mends*t.byHand(.4), v=once*.15+worn;
        if (v<best) { best=v; o.once=once; o.mends=worn; o.kg=all; o.on=on; o.posts=posts; } };
    if (living) {
        const double S=s.apartM, sway=sways(s,p,h), grows=s.girthM/s.years, mends=.5+200*grows, weigh=each*A; bool weak=false;       // every joint has to give way to a trunk that grows
        if (a<=S) { if (bears(s,p,h,face,a*.15)>=weigh*1.2 && a>s.across(h)*2) { const double m=q*A/8*a/4; take(8*detail::beam(m)*a/2*1.7,16,20,1,0,mends); } else weak=true;
            if (bears(s,p,h,face/2,S*.1)>=weigh*.6) { const double m=q*A/2*std::max(S/4-a/8,a/8); take(2*detail::beam(m)*(S+.5),12+8*sway,20,2,0,2*(mends+2*sway)); weak=false; } }
        else { const int n=int((a/S+1)*(a/S+1)); if (bears(s,p,h,face/n,S*.1)*n>=weigh*1.5) take(detail::beam(q*S*S*S/8)/S*A,n*(6+4*sway),20,n,0,n*(mends+2*sway)); else weak=true; }
        if (best>1e17) { o.no=weak ? No::Weak : No::Trunks; return o; }
    } else {
        const auto& m=shelter::matter(int(Fabric::Pole)); const int side=std::max(2,int(std::ceil(a/2.5))+1), n=side*side; const double P=q*A/n, sideways=.5*p.airDense*p.stormMps*p.stormMps*1.2*face*h/n, bends=power(32*sideways*.35*3/(kPi*m.pull),1./3), d=std::max({.08,power(64*P*3*h*h/(kPi*kPi*kPi*1e10),.25),bends}), span=a/(side-1);
        take(n*m.dense*kPi/4*d*d*(h*1.5+1)+detail::beam(q*span*span*span/8)/span*A,n*3,std::max(3.,m.wet),0,n,0); }
    dwells(w,l,h,o); return o;
}

/// The same floor round a stem that was built (Spire.h), r metres thick there from its middle: it does not grow, nor sway to speak of. once: without the stem.
inline Perch hang(const Where& w, const Load& l, double h, double r) {
    Perch o; o.h=h; const auto& t=w.time; const auto& b=w.body; const double price=t.price[std::size_t(shelter::Fabric::Pole)], g=w.place.gravity; if (w.mover.still) { o.no=No::Still; return o; } if (!(price<kNone)) { o.no=No::Poles; return o; }
    const double land=w.mover.flies() ? std::min(6.,b.heightM*b.heightM*2) : .6*b.heightM, A=l.m2+land, q=(150+l.kg/std::max(l.m2,1.))*g, out=std::sqrt(A/kPi+r*r)-r, each=std::max(.8,2*kPi*(r+out*.5)/8);
    const double joists=detail::beam(q*.5*each*each/8)/.5+12, kg=joists*A+8*detail::beam(q*A/8*out*.5)*out*1.7, rail=w.mover.flies() ? 0 : 2*kPi*(r+out)*1.5*price, way=w.mover.flies() ? 0 : 3*2.5*std::max(1.,b.kg*g/640)*price*4;       // the way up goes round the stem, from floor to floor
    o.once=kg*price*1.4+16*t.byHand(.4)+kg*g*h/(75*.3*3600)*t.hand+rail+way; o.mends=o.once*.5/20+.5*t.byHand(.4); o.kg=kg; dwells(w,l,h,o);
    if (t.lifts && h>3) {      // GIVEN(ride): a car in the stem, if machines bear them: half a minute of waiting, a metre and a half in a second, and what it burns
        const double both=8*365*2*(30+h/1.5)/3600*t.hand+(8*365*b.kg*1.5+365*.31*b.kg+1200)*g*h/.5/1e6*std::min(t.fuelHours,1.), ride=both*l.heads; if (ride<o.climb) { o.year-=o.climb-ride; o.climb=ride; o.once+=h*3; } }
    return o;
}

// ---- The wood about them -----------------------------------------------------------------------------------------------------------------------------------

/// Hours to clear a square metre of a full wood, stumps and all; what falls is wood they need anyway.
// GIVEN(fells): twenty hours of bare hands and stone for a m2 of trunk cut through, as much again for the stump; by the edge they have.
inline double clears(const Stand& s, const Time& t) { return s.any() ? kPi/4*s.girthM*s.girthM/(s.apartM*s.apartM)*40*t.hand/std::max(1.,1+4*soft((t.hand-1)/4)) : 0; }
/// Hours a year for a head to live under crowns, against open ground: trees that fall in a storm, damp that stays, fewer beasts seen in time.
// GIVEN(under): one tree in three hundred falls in a year; half the damp of wet ground more; a third more danger where one cannot see.
inline double under(const Stand& s, const Place& p, const Body& b, const Time& t, double houseHours) { if (!s.any()) return 0; return houseHours*.0033*std::min(1.,s.tallM/10)+13*nation::Ground::ramp(300,1800,p.rainMm)*std::min(t.hand,4.)+p.beasts*(b.fire ? .6 : 1)*.004*b.lifeYears*.5*kHours*.35*.1*t.hand; }
/// Share of the wind that comes through at that height: under crowns it is nearly still, over them it blows as ever.
inline double wind(const Stand& s, double full, double h) { return s.any() ? 1-.75*full*(1-std::clamp((h/s.tallM-.5)/.5,0.,1.)) : 1; }
} // namespace aiverse::genesis::grove
