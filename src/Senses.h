#pragma once
// GENESIS, senses: what one that lives notices the world with, and what its voice is like, from the light, the medium, its food, who hunts it and how large it is.
//
//   const auto s=senses::grown(site,life);      // eye, ears, nose, feelers, echo, voice: lengths in metres
//
// No organ is chosen by a name. Each gives a distance at which one is noticed; each costs food; the sizes that stay are those that leave the most over:
//
//   sight    an eye tells a body from what is behind it as far as enough light of it comes through the pupil (Nilsson, Warrant, Johnsen, Hanlon & Shashar 2012) and as far as
//            its grain and the bending of light at the pupil let it; air and water dim what is far, trees and grass hide it. An eye of facets sees as sharp as a facet is wide (Barlow 1952)
//   hearing  what a body gives off by moving, thinner with distance and with the air, over the noise of the wind; an ear that stands out gathers more, but not in water, where the head
//            itself lets sound through; in the cold it gives heat away, in the heat it is a help (Allen 1877)
//   smell    a plume behind its source thins as the distance to the power 1.8 (Sutton 1932); warmth lifts more of it; a wider nose catches more. It comes from up the wind only
//   touch    as far as hairs or feelers reach; in water the push of what swims, about a body length off
//   echo     there and back: 40 lg r and twice what the medium swallows. The call must be short against what it is to find; costs food on the ground, hardly any on the wing (Speakman & Racey 1991)
//   voice    as low as the body makes it or higher, whichever is heard best where the next of its kind is; low ones go farther through thin air, high ones stand out of the wind
//
// An organ that does not pay is lost, one its forebears never had does not come: how many eyes the first of a line had is history and is handed in.
#include "DetMath.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace aiverse::genesis::senses {
inline constexpr double kPi=3.14159265358979323846;
inline double power(double a, double b) { return a>0 ? dmath::exp(b*dmath::log(a)) : 0; }
inline double tens(double dB) { return dmath::exp(dB*.23025850929940457); }      // 10^(dB/10)
inline double lg(double x) { return dmath::log(std::max(x,1e-300))*.43429448190325182; }

/// Where it lives. light: of an Earth noon; dark: share of the time without a star over it; air: kg/m3 of what it breathes and hears in; sound: m/s; bar: pressure; trees: 0..1 of the ground under crowns; g: pull, of ours.
struct Site { double light=1, dark=.5, C=15, air=1.2, sound=340, bar=1, wind=3, trees=.2, g=1; bool water=false; double depth=0; };
/// Who lives there. foe: the weight and speed of who hunts it, 0: nobody; food: the weight of what it looks for and how much the search is worth, 0..1; apart: metres to the next of its kind; night: share of its waking life in the dark; coat: may ears stand out at all; clear: its food hangs free in air or water, so that an echo of it is not lost in that of the ground behind it.
struct Life { double kg=1, head=.1, speed=1, foeKg=0, foeSpeed=0, foodKg=.001, search=.3, apart=100, night=0; int eyes=2; bool warm=true, clear=false, facets=false, flies=false, coat=true, round=false, sky=false, burrow=false; };

enum class Speech { voice, sight, scent, hum };      // hum: through ground or water, too deep to be heard with the ear of a man
struct Senses {
    double eye=0, ear=0, nose=0, feeler=0; int eyes=0; double aside=0;      // eye: radius; ear: length of one that stands out; nose: share of the head, 0..1; feeler: length; aside: 0 both look ahead, 1 each to its side
    double sees=0, seesDark=0, hears=0, smells=0, echo=0;                  // metres: a body like the one that matters to it, in its own day, in the dark
    double callHz=0, clickHz=0, callDb=0, called=0; Speech speech=Speech::voice;      // pitch of its voice and of its echo calls; loudness at a metre; how far it is heard
    double finest=0, lowHz=0, highHz=0, night=0, worth=0;                                    // the smallest angle it tells apart, radians; what it hears
};

// GIVEN(prices): what one square metre of an eye's back costs with the part of the brain behind it, of a nose, of a head; the shares of a living that noticing a hunter and finding food are worth. One set for everybody, set by beasts of the Earth (tests/Senses.cpp).
struct Prices { double eye=60, nose=.06, watch=.30, food=.35, echo=1; };
// GIVEN(moon): a night is as light as ours on the mean of a month; by the moons of the planet. Photons a second, m2 and steradian of green light.
inline constexpr double kNoon=1e20, kDusk=1e16, kNight=3e13;

namespace detail {
/// How far an eye of this radius tells a thing of `size` metres by that light. thick: what the medium takes, a metre.
inline double sight(double r, double size, double light, double thick, bool facets) {
    if (r<=0 || light<=0) return 0;
    constexpr double wave=5.5e-7; const double pupil=facets ? std::sqrt(r*wave)*1.3 : r*.9, finest=facets ? .75*std::sqrt(wave/r) : std::max(1.22*wave/pupil,2.5e-6/(1.4*r)), grain=size/(2*finest);
    const double catches=.617*size*size*pupil*pupil*light*.3*.08*.09/8; if (catches<=0) return 0; const double k=std::sqrt(catches);      // contrast .3, a glance of .08 s, three in ten counted, twice the noise
    double m=std::min(grain,k); if (thick*m<.01) return m; if (k*dmath::exp(-thick*m)>=m) return m; m=std::min(m,3/thick); for (int i=0;i<4;++i) { const double q=k*dmath::exp(-thick*m); m=std::max(m*.05,m-(m-q)/(1+thick*q)); } return m; }
inline double fine(double r, bool facets) { constexpr double wave=5.5e-7; return facets ? .75*std::sqrt(wave/std::max(r,1e-6)) : std::max(1.22*wave/(r*.9),2.5e-6/(1.4*r)); }
/// What a medium takes of a sound, dB a metre: as the voices of the model have it (Voice.h), some 1 dB at 30 kHz in our air; sea water some hundred times less.
inline double swallows(const Site& s, double hz) { return s.water ? 1e-5*power(hz/1000,1.5) : .0045*power(hz/1000,1.6)/std::max(s.bar,1e-3); }
inline double loudness(const Site& s) { return s.water ? 0 : 10*lg(std::max(s.air*s.sound,1e-6)/413); }      // the same shaking gives a dense air more
/// Noise in the band of an ear at that pitch: the wind roars low, and the ear itself is never quieter than 6 dB.
inline double noise(const Site& s, double hz) { const double air=24+14*lg(std::max(s.wind,.3)/3)-8*std::clamp(lg(hz/1000),-2.,1.2)+(s.water ? 0 : 10*lg(std::max(s.air,1e-6)/1.2)); return 10*lg(tens(air)+tens(6)); }
/// How far a sound of so many dB at a metre stays over a level, back and forth `ways` times.
inline double reaches(double dB, double level, double swallow, int ways=1) { const double k=20.*ways, a=dB-level, open=std::min(2e5,tens(a*10/k)); if (a<=0) return open; double x=dmath::log(open), w=ways*swallow, c=k*.43429448190325182; if (w*open<.05) return open; x=std::min(x,dmath::log(1+a/w)); for (int i=0;i<5;++i) { const double m=dmath::exp(x); x=std::max(0.,x-(c*x+w*m-a)/(c+w*m)); } return dmath::exp(x); }
}

/// The pitch an ear of this head is best at: the wave that is just as long as the way round the head, by which it tells where from (Heffner & Heffner 1992).
inline double keen(const Site& s, double head) { return std::clamp(s.sound/(3*std::max(head,.004)),200.,60000.); }

inline Senses grown(const Site& s, const Life& w, const Prices& cost={}) {
    using namespace detail; Senses o; const double rest=power(w.kg,.75)*(w.warm ? 3.4 : .5)*(w.facets && w.flies ? 8 : 1), body=std::cbrt(w.kg/1000), foe=std::cbrt(std::max(w.foeKg,1e-9)/1000), prey=std::cbrt(std::max(w.foodKg,1e-9)/1000);
    // ---- what matters: to see a hunter in time, to find food
    const double steer=w.flies ? .12 : .05; const double times=w.foeKg>0 ? w.foeKg/w.kg : 0, watch=cost.watch*times/(times+.12)*(1-.7*w.night*(s.dark>0)), food=cost.food*w.search, soon=6*w.foeSpeed+body, near=1.5*w.speed+body, stop=.5*w.speed+body*.5;
    // GIVEN(cover): between trees one sees some 25 m, over open ground as far as it lies flat, but whoever is low looks into the grass; by the plants of the place.
    const double high=w.flies ? 20 : body*.9, open=s.water ? 1e4 : 1/(s.trees*s.trees/25+(1-s.trees)/(20+900*high)), thick=s.water ? .06 : 4e-5*s.air/1.2;
    const double sky=s.water ? dmath::exp(-.05*s.depth) : 1, under=w.burrow ? 1e-12 : 1-.95*s.trees; const std::array<double,3> lights{kNoon*s.light*sky*under,kDusk*std::max(s.light,1e-3)*sky*under,kNight*sky*under}; const double dark=std::clamp(w.night,0.,1.)*(s.dark>0), dusk=s.dark>0 ? .12 : 0; const std::array<double,3> when{(1-dark)*(1-dusk),dusk,dark*(1-dusk)};
    const double hz=keen(s,w.head), swallow=swallows(s,hz), quiet=noise(s,hz); const auto stirs=[&](double kg) { return 46+7*lg(std::max(kg,1e-9))+loudness(s); }; const double hearing=s.water || s.air>.01 ? 1 : 0;
    const auto hears=[&](double kg, double ear) { const double x=s.water ? 0 : ear/w.head, gather=1+2.6*x/(1+.35*x); return hearing*reaches(stirs(kg)+20*lg(gather),quiet,swallow)*(s.water ? 4 : 1); };
    const auto smells=[&](double kg, double nose) { return s.water || s.air>.01 ? 900*power(nose*w.head*w.head*power(std::max(kg,1e-9)/60,.7)/.0225,.55)*power(2,(s.C-15)/20)*(s.water ? .15 : 1)/std::sqrt(std::max(s.wind,.5)/3) : 0; };
    // the echo: the pitch whose wave is as long as what it looks for, no lower than its throat makes with ease
    const double click=std::clamp(s.sound/std::max(prey*.35,.003),2000.,150000.), shout=(s.water ? 175 : 112+loudness(s))+6*lg(std::max(w.kg,1e-6)/.01), strength=-20+20*lg(std::max(prey,1e-4)/.01), sounding=hearing*reaches(shout+strength+(s.water ? 0 : -14),s.water ? 60 : 20,swallows(s,click),2);
    const double fromOver=s.water ? .05 : w.flies ? .15 : .6;      // share of a living that calling costs one that must breathe for it alone
    const double dear=cost.eye*4*kPi/rest*(w.warm ? 1 : .15)*(w.facets ? .06 : 1);      // the back of an eye lives as fast as the rest of the body
    struct Way { double eye, ear, nose; bool echo; };
    const auto worth=[&](const Way& k) {
        double gives=0; const double h=hears(w.foeKg,k.ear), hf=hears(w.foodKg,k.ear), m=smells(w.foeKg,k.nose), mf=smells(w.foodKg,k.nose);
        for (int i=0;i<3;++i) { if (when[std::size_t(i)]<=0) continue; const auto far=[&](double size) { const double a=sight(k.eye,size,lights[std::size_t(i)],thick,w.facets); return a*open/(a+open); }; const auto part=[](double a, double b) { return a/(a+b); }; const auto clear=[](double a, double b) { const double q=a/b; return q*std::sqrt(q)/(1+q*std::sqrt(q)); };
            const double e=watch>0 ? far(foe) : 0, ef=far(prey), touch=part(s.water ? body : body*.3,near), back=k.echo ? sounding : 0;
            gives+=when[std::size_t(i)]*(watch*(1-(1-.95*clear(e,soon))*(1-.75*part(h,soon))*(1-.30*part(m,soon)))+food*(1-(1-.95*clear(ef,near))*(1-.45*part(hf,near))*(1-.55*part(mf,near))*(1-.9*(w.clear ? 1 : .1)*part(back,near))*(1-touch*.5))+steer*clear(sight(k.eye,.1*stop,lights[std::size_t(i)],thick,w.facets),stop)); }
        const double A=1.4*k.ear*k.ear, cools=w.warm ? 2.2*A*(34-s.C)/rest*.30 : 0, hot=std::clamp((s.C-16)/12,0.,1.), lets=w.warm ? .16*hot*std::clamp(power(w.kg,.25)/8,.2,1.)*(1-dmath::exp(-3*16*A*8/rest)) : 0;      // W of heat it loses, or is glad to lose
        return gives+lets-std::max(0.,cools)-dear*k.eye*k.eye-cost.nose*k.nose*k.nose-.008*k.ear*k.ear/(w.head*w.head)-.03*s.g*k.ear*k.ear-(k.echo ? cost.echo*fromOver*.25 : 0); };
    Way best{w.head*.08,0,.3,false}; double most=-1e9; const bool stands=!s.water && !w.burrow && w.warm && w.coat && !w.facets;
    for (int e=0;e<2;++e) { Way k{w.head*.08,stands ? w.head*.4 : 0,.3,e>0}; double top=worth(k);
        for (int round=0;round<2;++round) {
            const auto tries=[&](double Way::*f, double v) { Way t=k; t.*f=v; const double g=worth(t); if (g>top) { top=g; k=t; } };
            { double q=round ? k.eye*1.44 : w.head*.34; for (int i=0;i<(round ? 9 : 15);++i,q*=round ? .92 : .74) tries(&Way::eye,q); } tries(&Way::eye,0);
            if (stands) for (int i=0;i<=13;++i) tries(&Way::ear,w.head*.15*i);
            for (int i=0;i<=8;++i) tries(&Way::nose,i/8.); }
        if (top>most) { most=top; best=k; } }
    o.night=w.night; o.worth=most-watch;      // who is hunted less at night loses less there
    o.eye=best.eye; o.ear=best.ear; o.nose=best.nose; o.finest=o.eye>0 ? fine(o.eye,w.facets) : 0; const double mark=w.foeKg>0 && watch>food ? foe : prey, markKg=w.foeKg>0 && watch>food ? w.foeKg : w.foodKg; o.sees=std::min(open,sight(o.eye,mark,lights[0],thick,w.facets)); o.seesDark=std::min(open,sight(o.eye,mark,lights[2],thick,w.facets)); o.hears=hears(markKg,o.ear); o.smells=smells(markKg,o.nose);
    if (best.echo) { o.echo=sounding; o.clickHz=click; }
    // ---- how many eyes. One looks over four tenths of what is round it; the others are small. A pair pays by the share of the sky and the ground that nobody watches yet.
    if (o.eye>0) { const double each=dear*o.eye*o.eye*.38, looks=.95*o.sees/(o.sees+soon)*watch*(w.sky ? 1.3 : 1)*(1-dark*.6), blind=.18; int n=std::min(2,w.eyes); double left=blind; while (n+2<=w.eyes && looks*left*(1-blind)>each+.0012) { n+=2; left*=blind; } if (w.round) { n=std::max(3,w.eyes); } o.eyes=n; }
    // ---- both ahead to measure a leap, or one to each side to see who comes
    { const double leap=food*(w.foodKg>w.kg*.02 || w.flies ? 1 : .25)*(1+dark); o.aside=std::clamp(watch/std::max(watch+leap,1e-9),0.,1.); }
    // ---- feelers: where eyes tell little, as long as pays for a body that must not run into things
    { double lit=0; for (int i=0;i<3;++i) { const double a=sight(o.eye,prey,lights[std::size_t(i)],thick,w.facets); lit+=when[std::size_t(i)]*a/(a+near); } o.feeler=body*std::clamp(.55*(1-lit),.04,.6)*(w.facets ? 1.6 : 1); }
    // ---- its voice
    { const double low=600*power(w.kg,-.4)*power(std::max(s.air,1e-4)/1.2,-.125), lowest=s.water ? 300*power(w.kg,-.2) : low, dB=(s.water ? 110 : 72)+7*lg(w.kg)+loudness(s); double far=0; for (int i=0;i<=12;++i) { const double f=lowest*power(1.35,i); if (f>25000) break; const double at=dB-1.6*i, level=noise(s,f), r=hearing*reaches(at,level,swallows(s,f)); const double enough=r>=w.apart*2 ? 1e6-i : r; if (enough>far) { far=enough; o.callHz=f; o.callDb=at; o.called=r; } }
      o.speech=o.called>=w.apart*.5 && hearing>0 ? (o.callHz<20 ? Speech::hum : Speech::voice) : o.sees>w.apart*.5 && o.eye>0 ? Speech::sight : Speech::scent; if (o.speech==Speech::sight || o.speech==Speech::scent) if (hearing<=0) o.callHz=o.callDb=o.called=0;
      o.highHz=std::min(80000.,hz*3); o.lowHz=std::max(16.,lowest*.25); }
    return o;
}

/// The same for one whose hours are not known: it is up by day or by night, whichever leaves it the most. In the heat a night saves water, in the cold a day saves food.
// GIVEN(hours): a hunter comes upon a third as many by night; heat over 26 degrees and cold under 8 are worth a tenth of a living at most.
inline Senses wakes(const Site& s, Life w, const Prices& cost={}) {
    if (s.dark<=0) { w.night=0; return grown(s,w,cost); } Senses best; double most=-1e9; const double hot=std::clamp((s.C-22)/14,0.,1.)*.10, cold=std::clamp((12-s.C)/20,0.,1.)*.10;
    for (double n:{.05,.95}) { w.night=n; const auto o=grown(s,w,cost); const double g=o.worth+n*(hot-cold); if (g>most) { most=g; best=o; } } return best; }

/// What each sense tells, 0..1, for whoever builds, paints or speaks for a people; need: how much light its eye asks for the same work, ours 1; 0 without eyes.
struct Share { double see=0, hear=0, smell=0, touch=0, field=0, need=1; };
// GIVEN(room): what is half told at 8 m counts as half: the size of a room and a street; a smell tells one part in thirty of what a sight of the same reach does; a man's eye has a radius of 12 mm.
inline Share shares(const Senses& s) { const auto half=[](double m) { return m/(m+8); }; Share o; o.see=s.eye>0 ? half(s.sees) : 0; o.hear=std::max(half(s.hears),half(s.echo)); o.smell=half(s.smells*.03); o.touch=std::clamp(.25+s.feeler,0.,1.); o.need=s.eye>0 ? std::clamp(.012*.012/(s.eye*s.eye),.02,20.) : 0; return o; }
}
