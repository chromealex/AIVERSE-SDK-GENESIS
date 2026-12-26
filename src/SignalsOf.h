#pragma once
// The bodies of those who think, as Signals.h asks for them: who stands as we do and looks like nobody else (Upright.h), who is nothing like us (Minds.h), the kin of furred, plumed and crested ones (Kindred.h).
//   genome.manner=signals::manner(signals::bodyOf(shape,site));
#include "Kindred.h"
#include "Minds.h"
#include "Signals.h"
#include "Upright.h"

namespace aiverse::genesis::signals {
// GIVEN(band): so many of an unlike people know each other; that of the kin is reckoned (Kindred.h).
inline constexpr double kBand=30;
/// Metres a second of one who runs on legs of that length: a Froude number of 2.6, ours at a fast run.
inline double runs(double hip, double g) { return std::sqrt(2.6*std::max(hip,.05)*std::max(g,.02)*9.80665); }

inline Body bodyOf(const upright::Shape& u, senses::Site at, double band=kBand) {
    Body b; const double H=u.heightM, s=u.head*H; at.trees=std::clamp(.6*u.wet,.02,.5); b.site=at; b.tall=H; b.kg=u.massKg; b.head=s; b.speed=runs(u.hip*H,at.g); b.band=band; b.foe=60/std::max(u.massKg,1.);      // GIVEN(foe): sixty kilograms hunted their forebears, as Upright.h has it
    b.warm=u.wild.frog<=0 && u.gills<=0 && u.plates<.6; b.soft=u.plates<.6; b.ears=(u.ear==2 ? .3 : 1)*u.ears*s*(u.ear>0); b.crest=std::max(u.mane,u.bristle*.3)*s; b.ruff=.5*u.gills*s; b.tail=u.tail*H; b.wings=u.wings ? u.span*H : 0; b.feelers=u.trunk*s; b.arms=u.arms ? u.arm*H : 0; b.teeth=std::max(u.fangs*.12,u.tusk*.5)*s; b.horns=u.horns*s; b.grips=true;
    b.eyes=u.eyes; b.off=std::atan(u.aside); b.sense=u.sense; b.sense.dark=u.late; b.share=senses::shares(b.sense); return b;
}
inline Body bodyOf(const minds::Shape& m, senses::Site at, double band=kBand) {
    using minds::Home; using minds::Speech; Body b; const double H=m.heightM, s=2*m.dome*H; const bool wet=m.home==Home::seabed || m.home==Home::ice || m.home==Home::shore; at.trees=wet || m.home==Home::clouds ? 0 : .1; if (wet) { at.water=m.home!=Home::shore; at.sound=1500; at.air=1025; at.depth=m.home==Home::seabed ? 60 : 1; if (m.home==Home::ice) at.dark=1; }
    b.site=at; b.tall=std::max(H,m.length*H*(m.axis ? 1 : 0)); b.kg=m.massKg; b.head=s; b.speed=m.legs ? runs(m.clear*H,at.g)*(m.legKind==2 ? .5 : 1) : std::max(m.speed*2,.05); b.band=band*(m.swarm>1 ? 3 : 1); b.foe=60/std::max(m.massKg,1.);
    const bool hard=m.legKind==3 || m.armKind==3 || m.rock>0 || m.plates>.5; b.soft=!hard && m.mouth>0; b.warm=!hard && !(m.gloss>0) && !m.ring && m.legKind<2 && m.armKind!=4 && m.mantle<=0 && !m.still && m.leaves<=0 && m.swims<=0;      // muscles under the skin of a face are of those with bones and warm blood
    b.crest=m.crests ? m.crest*H : 0; b.ruff=m.ruff*s*.5; b.tail=m.tail*H; b.wings=m.vanes ? m.vane*H : 0; b.arms=m.arms ? m.arm*H : 0; b.feelers=std::max(m.armKind==2 && m.arms ? m.arm*H : 0,m.beards ? m.beard*H : 0); b.grips=m.armKind==2 || m.beards>0; b.claws=m.armKind==3 && m.arms ? .16*m.arm*H : 0; b.shell=m.shell*H;
    b.paint=std::max(m.speech==Speech::colour ? .8 : 0,m.pattern); b.glow=m.glow; b.field=m.electric && at.water ? H : 0; b.voice=m.speech==Speech::voice || m.speech==Speech::chord || m.speech==Speech::clicks;
    b.eyes=m.eyes; b.ring=m.ring; b.stalks=m.stalk>.05; b.off=m.eyes==1 ? 0 : m.eyeOut; b.sense=m.sense; const double r=m.eye*s; if (m.eyes) { b.sense.eye=r; b.sense.finest=senses::detail::fine(r,false); } else b.sense.eye=0; b.share=minds::feels(m); return b;
}
/// fur: a coat, ears that turn; bird: a beak and a crest of quills; neither: a bare skin with a crest.
inline Body bodyOf(const kindred::Traits& t, bool fur, bool bird, senses::Site at) {
    Body b; const double H=t.heightM, s=(fur ? .178 : bird ? .150 : .142)*H; at.trees=.15; b.site=at; b.tall=H; b.kg=t.massKg; b.head=s; b.speed=runs(.48*H*t.limbs,at.g); b.band=std::max(2,t.band); b.foe=60/std::max(t.massKg,1.); b.warm=t.warmBlooded; b.soft=!bird; b.ears=fur ? s*(.95+.4*t.longEars) : 0; b.crest=fur ? 0 : (bird ? .42 : .92)*s; b.tail=(fur ? .46 : bird ? .17 : .57)*H; b.arms=.41*H; b.teeth=t.food==kindred::Food::meat ? .08*s : 0; b.grips=true;
    senses::Life l; l.kg=t.massKg; l.head=s; l.speed=b.speed; l.foeKg=60; l.foeSpeed=14; l.foodKg=.2; l.search=.6; l.night=t.day ? 0 : 1; l.warm=t.warmBlooded; l.coat=fur; b.sense=senses::grown(at,l); b.sense.dark=t.day ? 0 : 1; b.share=senses::shares(b.sense); b.off=.2+.3*t.snout; return b;
}
} // namespace aiverse::genesis::signals
