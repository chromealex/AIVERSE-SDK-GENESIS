#pragma once
// GENESIS, the bodies of one people whose lives differ (Lives.h): the young that live elsewhere, one fat before the long sleep and thin after it, a mother and a
// father of unlike weight, a breeder, a digger, a guard and a nurse. Nobody is drawn anew: every one is the grown body of its people, its shares changed by weight and work.
//
// By weight: a leg carries by its section, so of two alike bodies the heavier has the thicker legs for its height; brain and eyes grow slower than the body, so the smaller one
// has the larger head. The young of another place are built for it: a body along the water with fins, a grub without eyes in the earth, a small one with threads in thick air.
#include "Lives.h"
#include "Minds.h"

namespace aiverse::genesis::lives {

/// Height of the head that would hold all of one mind, m; whether it speaks to the eye.
inline double heads(const minds::Shape& m) { return 2*m.dome*m.heightM*std::cbrt(double(std::max(1,m.swarm))); }
inline bool shows(const minds::Shape& m) { using S=minds::Speech; return m.speech==S::crest || m.speech==S::colour || m.speech==S::light || m.speech==S::pattern; }
inline Grown grown(const minds::Shape& m) { Grown g; g.many=m.swarm>1; g.massKg=m.massKg/std::max(1,m.swarm); g.still=m.still; g.shore=m.home==minds::Home::shore; { const auto& w=m.ways; g.eats=std::max(w.herd,w.root)>.99 ? society::Eats::leaves : society::Eats::mixed; g.warm=std::max(w.herd,w.wing)>.99; g.digs=w.crawl>.99; } g.headM=heads(m); g.shows=shows(m); g.place=m.home==minds::Home::seabed || m.home==minds::Home::ice ? Place::seabed : m.lift>0 || m.home==minds::Home::air || m.home==minds::Home::clouds ? Place::air : Place::ground; return g; }
/// What they eat and whether they dig as Kinfolk.h reads it.
inline Grown grown(const upright::Shape& u) { Grown g; g.massKg=u.massKg; g.shore=u.gills>0; { const auto& l=u.life; g.eats=l.hunt>.5 && u.cold>.4 ? society::Eats::meat : l.browse>.6 ? society::Eats::leaves : society::Eats::mixed; g.digs=l.dig>.5; } g.headM=u.head*u.heightM; if (u.wings>0) g.place=Place::air; return g; }

/// One of that weight and that work.
inline minds::Shape sized(minds::Shape m, double massKg, Role role) {
    const double k=std::cbrt(massKg/m.massKg), big=std::max(0.,std::log(k)), small=std::max(0.,-std::log(k)); m.heightM*=k; m.massKg=massKg; m.leg*=std::pow(k,.35); m.armThick*=std::pow(k,.25); m.speed*=std::sqrt(k);
    const double brain=std::clamp(std::pow(k,-.45),.70,1.45); m.dome=std::min(m.dome*brain,m.axis ? .26 : .30); m.eye*=std::clamp(std::pow(k,-.30)/std::sqrt(brain),.75,1.15); m.clear*=std::clamp(1-.25*big,.6,1.);
    switch (role) {
    case Role::mother: m.wide*=1+.16*std::min(big,1.); m.deep*=1+.20*std::min(big,1.); break;
    case Role::breeder: { const double q=std::min(big,.6); m.wide*=1+.60*q; m.deep*=1+.70*q; if (m.axis) m.length*=1+.8*q; else m.waist=std::min(1.05,m.waist*1.05); m.arm*=.85; m.harness=false; m.pouches=0; m.cloak=0; m.speed*=.3; break; }
    case Role::father: if (big>0) { m.wide*=1+.10*big; m.armThick*=1+.55*big; m.arm*=1+.12*big; if (m.crests) m.crest*=1+1.1*big; if (m.sac>0) m.sac*=1+.7*big; if (m.shell>0) m.shell=std::min(1.2,m.shell*(1+.4*big)); if (!m.crests && !m.drums && m.leaves==0 && m.rock<=0) { m.crests=3; m.crest=.13*(1+.9*big); } } else { m.wide*=1-.10*std::min(1.,small); m.deep*=1-.12*std::min(1.,small); if (m.still) { m.still=false; m.legKind=2; m.speed=.35*std::sqrt(m.heightM); m.clear=std::max(m.clear,.12); } m.clear*=1+.18*std::min(1.,small); m.pouches=std::min(m.pouches,1); if (m.beards) m.beard*=1.25; } break;
    case Role::guard: m.armThick*=1.35; m.arm*=1.08; m.wide*=1.10; if (m.axis && m.shell<=0 && m.rock<=0) m.shell=.8; m.plates=std::max(m.plates,.6); m.harness=m.shell<=0; m.cloak=0; m.pouches=0; m.beads=false; break;
    case Role::nurse: m.wide*=.90; m.deep*=.90; m.cloak=0; m.harness=false; m.pouches=1; m.bands=true; m.crest*=.6; break;
    default: break; }
    return m; }

/// The same of one that stands as we do.
inline upright::Shape sized(upright::Shape u, double massKg, Role role) {
    const double k=std::cbrt(massKg/u.massKg), big=std::max(0.,std::log(k)), brain=std::clamp(std::pow(k,-.40),.74,1.40); u.heightM*=k; u.massKg=massKg; u.head=std::min(.27,u.head*brain); u.thick*=std::pow(k,.30); u.girth*=std::pow(k,.12); u.eye*=std::clamp(std::pow(k,-.25)/std::sqrt(brain),.8,1.15);
    switch (role) { case Role::mother: u.pelvis*=1+.10*std::min(big,1.); u.girth*=1+.10*std::min(big,1.); break; case Role::breeder: u.girth*=1+.35*std::min(big,.6); u.belly=std::min(1.,u.belly+.6); u.pelvis*=1.15; break; case Role::father: if (big>0) { u.shoulder*=1+.22*std::min(big,1.); u.brow=std::min(1.,u.brow+.3*big); u.jaw*=1+.10*std::min(big,1.); } else u.girth*=.92; break; case Role::guard: u.shoulder*=1.14; u.girth*=1.06; u.jaw*=1.08; break; case Role::nurse: u.girth*=.94; break; default: break; }
    return u; }
inline upright::Shape fattened(upright::Shape u, double fat) { u.massKg/=1-fat; u.girth*=std::pow(1/(1-std::clamp(fat,0.,.5)),.62); u.belly=std::min(1.,u.belly+1.3*fat); u.thick*=1+.4*fat; return u; }
inline upright::Shape starved(upright::Shape u) { u.massKg*=.72; u.girth*=.84; u.belly*=.4; u.thick*=.90; return u; }

/// Before the long sleep, or after it: fat is laid on round the body, not on the head and the limbs.
inline minds::Shape fattened(minds::Shape m, double fat) { const double k=std::pow(1/(1-std::clamp(fat,0.,.5)),.72); m.massKg/=1-fat; m.wide*=k; m.deep*=k; m.waist=std::min(1.12,m.waist*std::sqrt(k)); if (m.axis && !m.legs) m.tail*=.95; m.leg*=std::sqrt(k); m.clear*=1/std::sqrt(k); m.speed*=.8; return m; }
inline minds::Shape starved(minds::Shape m) { m.wide*=.84; m.deep*=.82; m.waist*=.90; m.leg*=.90; m.armThick*=.88; m.massKg*=.72; return m; }

/// The young in a place of its own, at the end of that part of its life.
inline minds::Shape young(const minds::Shape& m, const Stage& s, std::uint64_t seed) {
    detail::Dice d{seed^0x7a11ull^(std::uint64_t(s.place)<<8)}; minds::Shape o; o.present=true; o.seed=m.seed; o.home=s.place==Place::water || s.place==Place::seabed ? minds::Home::seabed : s.place==Place::air ? minds::Home::air : minds::Home::land; o.craft=m.craft; o.ways=m.ways;
    o.arms=2; o.armKind=m.armKind==3 ? 3 : 2; o.tips=3; o.arm=.20; o.armThick=.022; o.fan=1.1; o.armAt=.3; o.belts=0; o.pouches=0; o.beads=o.bands=o.harness=false; o.cloak=0; o.gloss=1; o.eyes=std::clamp(m.eyes,2,4); o.eye=.17; o.eyeOut=.85; o.eyeUp=.06; o.lid=.75; o.pupil=m.pupil; o.mouth=.11; o.low=-.20; o.smile=1.2; o.core=m.core; double fill=.5;
    switch (s.place) {
    case Place::water: { const double k=d.in(0,1), t=d.in(0,1); o.axis=1; o.legs=0; o.lift=.35; o.clear=0; o.waist=1; o.pitch=.50; o.arm=.42; o.armThick=.055; o.armAt=.2; o.speed=.8; o.high=d.in(.66,.84); o.gills=d.in(0,1)<.30 ? 0 : 2+int(d.in(0,2.99)); fill=3.;
        if (k<.34) { o.deep=d.in(.40,.46); o.wide=o.deep*d.in(1.0,1.25); o.dome=d.in(.42,.50); o.length=d.in(.55,.95); o.tail=d.in(1.8,3.2); o.snout=0; o.swims=d.in(.35,.65); o.arm=d.in(.18,.34); }                      // a ball with a tail: it filters what drifts by
        else if (k<.67) { o.deep=d.in(.34,.40); o.wide=o.deep*d.in(.70,.90); o.dome=d.in(.32,.40); o.length=d.in(2.2,3.4); o.tail=d.in(2.6,4.2); o.snout=d.in(.2,1.1); o.swims=d.in(.55,.95); }                                  // long and slim: it hunts
        else { o.deep=d.in(.28,.34); o.wide=o.deep*d.in(1.5,2.0); o.dome=d.in(.36,.44); o.high=d.in(.60,.70); o.length=d.in(1.2,1.8); o.tail=d.in(1.4,2.4); o.snout=d.in(0,.6); o.swims=d.in(1.3,2.0); }                     // broad fins: it glides over the bed
        if (t<.35) { o.beards=4; o.beard=d.in(.14,.26); } break; }
    case Place::soil: { const double k=d.in(0,1); o.axis=1; o.legKind=m.legKind==3 ? 3 : 1; o.toes=2; o.clear=.05; o.reach=.10; o.leg=.030; o.knee=.05; o.legs=k<.4 ? 6 : k<.7 ? 8 : 0; o.wide=d.in(.24,.34); o.deep=o.wide*d.in(.85,1.); o.waist=d.in(.80,.98); o.dome=d.in(.15,.21); o.high=d.in(.72,.92); o.length=o.legs==8 ? d.in(1.8,2.6) : d.in(1.,1.7); o.pitch=d.in(.6,.9); o.tail=o.legs ? d.in(.35,.75) : d.in(.9,1.4); o.eyes=2; o.eye=d.in(.055,.085); o.eyeOut=.9; o.arm=.30; o.armKind=m.armKind==2 ? 1 : m.armKind; o.armThick=.050; o.mouth=.13; o.plates=.35; o.gloss=.7; o.snout=d.in(0,1)<.4 ? d.in(.3,.9) : 0; if (o.legs==0) o.clear=0; fill=3.; o.speed=.1; break; }
    case Place::air: o.axis=0; o.legs=0; o.lift=.40; o.clear=.03; o.wide=o.deep=d.in(.20,.25); o.waist=.9; o.dome=o.wide*.95; o.high=.85; o.beards=7; o.beard=d.in(.36,.50); o.vanes=2; o.vane=.55; o.eyes=2; o.eyeOut=.5; o.arm=.26; fill=2.; o.speed=.6; break;
    case Place::seabed: { const double k=d.in(0,1); o.axis=0; o.legKind=2; o.suckers=d.in(0,1)<.5; o.eyes=2; o.eyeOut=d.in(.45,.70); o.armThick=.030; fill=2.2; o.speed=.2;
        if (k<.30) { o.legs=5+int(d.in(0,2.99)); o.clear=.08; o.reach=d.in(.50,.75); o.leg=.075; o.wide=o.deep=d.in(.30,.38); o.waist=.95; o.dome=d.in(.28,.34); o.high=d.in(.62,.78); o.arm=.45; o.eye=.13; }                          // low and broad, like a star of the sea
        else if (k<.62) { o.legs=3+int(d.in(0,2.99)); o.clear=.10; o.reach=d.in(.22,.32); o.leg=.055; o.wide=o.deep=d.in(.14,.18); o.waist=d.in(.8,1.1); o.dome=d.in(.19,.23); o.high=d.in(.85,1.); o.arm=.38; }                  // it stands and looks about
        else { o.legs=4+int(d.in(0,2.99)); o.legKind=4; o.clear=.08; o.reach=d.in(.16,.24); o.leg=.060; o.wide=o.deep=d.in(.20,.27); o.waist=d.in(.62,.80); o.dome=d.in(.17,.22); o.high=d.in(.70,.90); o.crown=6+int(d.in(0,2.99)); o.arm=.36; o.eye=.13; }      // it holds to a stone and catches what drifts by
        break; }
    default: o.axis=1; o.legKind=m.legKind==3 ? 3 : 1; o.legs=6; o.toes=2; o.clear=.20; o.reach=.12; o.leg=.040; o.knee=.06; o.wide=.17; o.deep=.16; o.waist=.85; o.dome=.17; o.high=.9; o.length=.62; o.pitch=1.; o.tail=.3; o.arm=.30; o.armThick=.028; fill=3.; o.speed=.6; break; }
    if (o.eyes>2 && s.place!=Place::water) o.eyes=2; if (m.eyes==0) { o.eyes=0; o.drums=6; o.mouth=0; }
    o.massKg=s.toKg; o.heightM=std::cbrt(s.toKg/1000/(o.axis ? o.wide*o.deep*(o.length+.5*o.tail+.5)*fill : o.wide*o.deep*fill)); return o; }

} // namespace aiverse::genesis::lives
