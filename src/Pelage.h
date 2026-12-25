// The colour of fur, worked out and not drawn by lot. A hair is a white fibre with two pigments in it, and all a beast can be is what their amounts leave of the white.
//   dark pigment     takes all colours nearly alike, as eumelanin does: the same everywhere
//   second pigment   on the Earth phaeomelanin, rust: it takes the short waves that hurt. A hotter star sends more of them and the pigment goes to gold; under a cool red star nothing
//                    of the kind is needed, and what takes the red, the light that warms there, is slate blue. Its shade leans to the iron of the soil and to what the plants are dyed with.
//                    This is a hypothesis: no fur of another star has been seen.
// The amounts follow from where a kind lives and who looks at it:
//   ground           it hides against what stands behind it: snow, dry ground, leaves and shade (Caro 2005). Whoever weighs tons hides from nobody and goes by its heat instead
//   eyes             where light is dim or hunters see few colours only the lightness has to match, the hue is free: a tiger is orange for a deer that sees it green
//   warm and wet     darker (Gloger's rule), cold with snow pale, a giant of the cold dark to take the sun
//   light from above the belly is paler than the back in the open, hardly under trees (Allen et al. 2012)
//   role             quills are shown, not hidden: dark against white, as of a skunk or a porcupine
// Within a kind each beast has a little more or less of both pigments; the scene reads how from the material "dye" (Herd.h).
#pragma once
#include "Creature.h"

namespace aiverse::genesis::pelage {
using creature::V;

struct World { double starK=5772, light=1; V soil, sand, leaves; };
struct Home { double massKg=100, warmC=15, npp=600; bool dry=false, woods=false, snow=false, night=false, shown=false; };
struct Coat { V back, belly, mark; double contrast=1; V dye; double bleach=0, winter=0; };      // dye: what one measure of the second pigment leaves of the white; bleach: how far the sun fades the tips; winter: turns white on snow

inline double grey(V c) { return .3*c.x+.6*c.y+.1*c.z; }
inline V each(V a, V b) { return {a.x*b.x,a.y*b.y,a.z*b.z}; }
inline V left(V take, double n) { return {std::exp(-take.x*n),std::exp(-take.y*n),std::exp(-take.z*n)}; }

inline V second(const World& w) {
    static constexpr struct { double K; V c; } row[]{{3000,{.090,.110,.230}},{3900,{.150,.125,.190}},{4700,{.260,.150,.105}},{5400,{.370,.150,.060}},{5900,{.420,.175,.048}},{6800,{.500,.270,.060}},{8200,{.560,.370,.110}}};
    V c=row[0].c; for (int i=0;i<6;++i) if (w.starK>=row[i].K) c=creature::mix(row[i].c,row[i+1].c,std::clamp((w.starK-row[i].K)/(row[i+1].K-row[i].K),0.,1.));
    const double g=grey(c); const auto as=[&](V q) { const double p=std::max(grey(q),1e-4); return q*(g/p); }; c=creature::mix(creature::mix(c,as(w.soil),.22),as(w.leaves),.12);
    return {std::clamp(c.x,.02,.8),std::clamp(c.y,.02,.8),std::clamp(c.z,.02,.8)};
}

/// The hair that comes nearest to `want` in lightness, and in hue as far as `sight` asks for it; own: share of the second pigment where nobody asks.
inline V hair(V want, V dye, double sight, double own) {
    const V fibre{.78,.755,.70}, dark{1,1.08,1.18}, red{-std::log(dye.x/.8),-std::log(dye.y/.8),-std::log(dye.z/.8)}; const double light=std::clamp(grey(want),.012,.70); const V hue=want*(1/std::max(grey(want),1e-4));
    const auto made=[&](double part) { const V take=dark*(1-part)+red*part; double lo=0, hi=14; for (int i=0;i<30;++i) { const double m=(lo+hi)/2; (grey(each(fibre,left(take,m)))>light ? lo : hi)=m; } return each(fibre,left(take,(lo+hi)/2)); };
    V best; double least=1e9; for (int i=0;i<=20;++i) { const double part=i/20.; const V c=made(part), d=c*(1/light)-hue; const double off=sight*(d.x*d.x+d.y*d.y+d.z*d.z)+(1.2-sight)*1.6*(part-own)*(part-own); if (off<least) { least=off; best=c; } } return best;
}

inline Coat of(const World& w, const Home& h, std::uint64_t seed) {
    using creature::mix; creature::Dice d(seed^0xc0a7d1e5ull); Coat o; o.dye=second(w); const auto part=[](double a, double b, double x) { x=std::clamp((x-a)/(b-a),0.,1.); return x*x*(3-2*x); };
    const double giant=part(1200,4500,h.massKg), wet=h.dry ? 0 : part(300,1400,h.npp), cold=part(6,-14,h.warmC), hot=part(14,32,h.warmC), sun=std::clamp(std::pow(w.light,.5),.4,1.3);
    V behind=h.woods ? mix(w.soil,w.leaves,.45)*.62 : h.dry ? mix(w.sand,w.soil,.25) : mix(mix(w.sand,w.soil,.5),w.leaves,.35); if (h.snow && giant<.5) behind=mix(behind,V{.62,.62,.60},cold*(h.massKg<400 ? .85 : .45));
    double light=grey(behind)*(1-.42*wet*part(8,24,h.warmC)); light=light*(1-giant)+giant*(cold>0 ? .050+.035*(1-cold) : .10+.13*hot*sun); light*=.78*std::exp(d.in(-.55,.40)); if (!h.snow && giant<.5 && d.luck(.10)) light=.022;      // hair shades its own roots, and some kinds go black, which holds best against wear and damp
    const bool turns=h.snow && !h.shown && giant<.1 && h.massKg<150 && d.luck(.55);      // the small of the snow hide in it: white all the year where it never melts, or brown in summer and white in winter as a stoat and a hare
    if (h.snow && giant<.5 && !turns) light=std::max(light,.50*cold); else if (turns) light=std::min(light,.20);
    behind=behind*(light/std::max(grey(behind),1e-4));
    double sight=std::clamp(.75*std::pow(w.light,.4)*part(3000,5200,w.starK)+.15,.15,.85)*(1-.75*giant); sight*=h.night ? .15 : .5; const double lot=d.in(-1,1), own=std::clamp((h.dry ? .72 : .58)+(h.snow ? -.25 : 0)+.62*lot*std::sqrt(std::abs(lot)),.0,1.);      // eyes forgive a hue, so kin settle for their own: rust, fawn, grey
    o.back=hair(behind,o.dye,sight,own); const double pale=mix(h.woods ? 1.25 : 1.6+.7*sun,1.15,giant); o.belly=hair(mix(o.back*pale,V{.5,.47,.42},giant>.5 ? .04 : .22),o.dye,.3,own*.7); o.mark=hair(o.back*(grey(o.back)>.10 ? .26 : 2.6),o.dye,.2,own*(grey(o.back)>.10 ? .4 : 1.));
    o.contrast=(h.snow && cold>.5 ? .45 : h.dry ? .6 : h.woods ? 1.15 : .95)*mix(1,.5,giant);
    if (h.shown) { o.back=hair(V{1,.95,.88}*(.016*std::exp(d.in(0,2.5))),o.dye,.05,d.roll()); o.mark=hair(V{1,.97,.90}*d.in(.38,.66),o.dye,.1,own*.5); o.belly=hair(mix(o.back,o.mark,d.in(.05,.8)),o.dye,.2,own*.6); o.contrast=d.in(.8,1.3); }      // dark and pale far apart, each kind in its own way
    o.bleach=std::clamp(.16*sun*(1-wet*.5)*(h.woods ? .4 : 1)*part(3400,6200,w.starK)+.10*part(.02,.0,grey(o.back)),0.,.3); o.winter=turns ? .88 : 0;
    return o;
}
}
