#pragma once
// GENESIS, calls: with what a body makes its sound, how high, how long and to whom. Numbers only; examples/site/cries.js lets the air run through them.
//
//   const auto v=call::voice(site,life,body,seed);      // v.how, v.tube, v.calls[Why::kin].hz ...
//
// No sound is chosen by a name. What a body has makes it:
//   folds    two folds of skin in the windpipe, a string of flesh: f = 1/2L sqrt(pull/density). They are 3.28 M^.4 mm long at rest and stiffen as they are drawn out
//            (Titze, Riede & Mau 2016, sixteen beasts from a bat to an elephant). Drawn out by a twentieth they grumble, by a half they scream
//   syrinx   a windpipe forked at the chest with folds in both branches: two notes at once if it likes, and a beak that opens with the pitch and leaves one clean tone
//   file     hard skin: a row of teeth drawn over an edge, and a plate that rings after every tooth. Large plates ring low
//   breath   no folds, or none that swing: air through a slit whistles and hisses at .2 u/d (Strouhal)
//   lips     two lips in the nose of a toothed whale, driven by air pressed up in the skull, slap together and every slap rings in the fat before them, c/2d (Madsen, Siebert & Elemans 2023)
//   drum     a bag of gas beaten by a muscle; in water it rings as a bubble does, 3.26/r Hz under one bar (Minnaert 1933)
// Pitch of a call to its own kind: the one that carries to the next of them for the least pressure in the lungs, over the wind and through this air (Senses.h). A threat makes the body sound large: the folds
// slack, the throat long, the voice rough (Morton 1977). An alarm is tight, short and sudden; the small ones, whom a hunter could find by it, let it begin and end softly on one high note, for
// which no ear can tell the place (Marler 1955). A child has small folds and a short throat.
// How long: as the breath of a body of that weight and warmth lasts; how often: with its pace of life (Ophir, Schrader & Gillooly 2010, 432 kinds).
#include "Senses.h"
#include <cstdint>
#include <cstdio>
#include <string>

namespace aiverse::genesis::call {
using senses::kPi; using senses::power; using senses::lg; using senses::tens;

enum class How { none, folds, syrinx, file, breath, drum, lips };
enum Why : int { kin, alarm, threat, child, whys };
/// What of a body matters to its voice. metres and kilograms. skull, neck: their length; nose: how much longer the way through the nose is than the head, a trunk or a hollow crest; sac: volume of a bag of gas or of a
/// pouch at the throat, m3; quills: length of hollow or hard spines it can shake; bodyC: warmth of its flesh; bare: no folds in its throat; nosed: lips in the nose, over a cushion of fat.
struct Body { double kg=1, skull=.1, neck=.1, nose=0, sac=0, quills=0, bodyC=37; bool lungs=true, hard=false, feathers=false, dumb=false, bare=false, nosed=false; };

/// One call. hz: at its beginning, in the middle and at its end; seconds of one note, how many notes, seconds from the start of one to that of the next; soft: share of a note in which it swells and dies;
/// rough: 0..1, every second beat of the folds weaker and breath in it; trill: beats a second by which the note trembles, and how deep; two: the second voice of a syrinx over the first; db: at a metre; open: of the mouth, 0..1; way: 0 the whole fold, 1 its thin edge, 2 a whistle.
struct Call { double hz[3]{}, seconds=0, gap=0, soft=.1, rough=0, trill=0, deep=0, two=0, db=0, open=1; int notes=1, way=0; };
/// tube: from the source to the lips, metres; mouth: radius of the opening; wide: that of the windpipe; ring: Hz a plate, a bag or a spine rings at; teeth: a second, under the edge of a file; sound: m/s in what fills it.
/// within: under water, where the breath stays inside and the wall of the chest gives the sound away.
struct Voice { How how=How::none; double tube=0, mouth=0, wide=0, ring=0, teeth=0, rattle=0, sound=340; bool within=false; Call calls[whys]; };

namespace detail {
inline double chance(std::uint64_t& z) { z+=0x9e3779b97f4a7c15ull; std::uint64_t x=z; x=(x^x>>30)*0xbf58476d1ce4e5b9ull; x=(x^x>>27)*0x94d049bb133111ebull; return double((x^x>>31)>>11)*0x1p-53; }
/// 1/kT with k in eV: how much slower the cold are.
inline double chill(double C) { return .65/(8.62e-5*(std::clamp(C,-2.,45.)+273.15)); }
}
/// Hz of folds of a body of so many kilograms, drawn out by the share `out`. Pull at rest: 2.5 kPa, the middle of ten larynges; a dense gas has to be shaken along. Nobody larger than an elephant was measured, so folds longer than its own stiffen no faster.
inline double folds(double kg, double out, double air=1.2) { const double L0=3.28e-3*power(kg,.4), B=6.285+46.8*std::min(L0,.095), pull=2500*dmath::exp(B*out); return std::sqrt(pull/1040)/(2*L0*(1+out))*power(std::max(air,1e-4)/1.2,-.125); }
/// Those of a syrinx sit in a branch half as wide as the windpipe and are thin: GIVEN(syrinx): .55 of the length they would have in a larynx; by the windpipe of the body itself.
inline double syrinx(double kg, double out, double air=1.2) { return folds(kg,out,air)/.55; }
/// A plate of cuticle on a body of that weight: as thick against its width at every size, so its tone falls as its width grows. GIVEN(plate): 4.6 kHz at a gram, the wing of a cricket; by the wing itself.
inline double plate(double kg) { return 4600*power(kg/1e-3,-1./3); }
/// A bubble of gas in water under so many bar.
inline double bubble(double m3, double bar) { return 3.26*std::sqrt(bar)/std::cbrt(std::max(m3,1e-12)*3/(4*kPi)); }

inline constexpr double kEdge=2.236;
inline Voice voice(const senses::Site& s, const senses::Life& w, const Body& b, std::uint64_t seed) {
    using namespace senses::detail; Voice v; if (b.dumb || b.kg<=0 || (!s.water && s.air<=.002)) return v;
    v.how=s.water && !b.lungs ? (b.hard ? How::file : How::drum) : b.hard ? How::file : !b.lungs ? (b.sac>0 ? How::drum : How::none) : b.feathers ? How::syrinx : How::folds; if (v.how==How::none) return v;
    // Folds of the cold swing too (frogs, geckos, crocodiles), those of who creeps on its belly are gone: `lungs` without a neck to speak of and cold is a hiss.
    if ((v.how==How::folds && !s.water && b.bodyC<30 && b.sac<=0 && w.walked) || (b.bare && (v.how==How::folds || v.how==How::syrinx))) v.how=How::breath;
    if (b.nosed && s.water) v.how=How::lips;
    const bool sings=v.how==How::folds || v.how==How::syrinx; std::uint64_t z=seed^0x9d5cull; const auto lot=[&] { return detail::chance(z); }; const double a=std::max(b.skull,.002);
    v.within=s.water && sings; v.sound=v.within ? 350 : s.sound; v.tube=std::max(.003,a*.7+b.neck*(b.feathers ? 1.1 : .55)+b.nose); v.mouth=a*.16; v.wide=std::min(v.mouth*.8,.0045*power(b.kg,.39));      // a windpipe is .9 cm wide at a kilogram (Tenney & Bartlett 1967)
    if (b.quills>0) v.rattle=std::clamp(180/b.quills,300.,9000.);      // GIVEN(quill): a hollow spine of 10 cm rattles near 1.8 kHz; by its wall
    if (v.how==How::file) { v.ring=std::clamp(plate(b.kg)*(s.water ? .5 : 1),40.,16000.); v.teeth=v.ring; }
    if (v.how==How::drum) v.ring=s.water ? bubble(b.sac>0 ? b.sac : .05*b.kg/1025,1+s.depth*s.g/10) : std::clamp(.28*s.sound/std::cbrt(std::max(b.sac,1e-9)),12.,4000.);      // in air the skin of the bag is the drum: a wave some three and a half times as long as it is wide
    // GIVEN(lips): the cushion is .02 of the skull long, a centimetre in a dolphin, and the lips .05; by the skull of the body itself.
    if (v.how==How::lips) { v.ring=std::clamp(s.sound/(2*.02*a),200.,2e5); v.teeth=std::sqrt(2500/1040.)/(2*.05*a); }
    const double slit=.12*v.wide, rush=std::sqrt(2*1500/std::max(s.air,.02)); if (v.how==How::breath) v.ring=std::clamp(.2*std::min(rush,s.sound)/slit,200.,9000.);
    // ---- what carries to the next of its kind
    const double loud=(s.water ? 110 : 72)+7*lg(b.kg)+loudness(s), small=power(b.kg/.05,-.1); const auto at=[&](double out) { return v.how==How::syrinx ? syrinx(b.kg,out,s.air) : folds(b.kg,out,s.air); };
    // The pitch that reaches the next of them with the least pressure in the lungs. Little of a wave longer than the way round the opening gets out; tight folds ask for more pressure to swing at all, .14+.06 q^2 kPa,
    // q against the pitch one speaks at (Titze 1992), which is that of folds drawn out by a third. The way out is the mouth, or with the mouth shut a throat blown up as doves and owls do: a skin on a cushion of air. Skin and air
    // together ring at .5/2pi sqrt(3 gamma p/(radius x skin)), and there the skin is no hindrance (Fletcher, Riede, Beckers & Suthers 2004: a ring dove, 17 mm and .36 kg/m2, near 600 Hz; Q 10).
    // In water flesh is no wall: the whole chest sounds. GIVEN(throat): blown up it is as wide as the head is long by .35 to a side, its skin that of the dove and as M^.3 thicker; by the skin of the body itself.
    // Three ways to make the tone. The whole fold swings. Or its thin edge alone, a fifth of its depth as in monkeys (Nishimura 2022 and after: jumps of 1.2 to over 3), so sqrt(5) higher; it moves half as much air. Whales have a cushion of fat there and no such edge (Elemans et al. 2024). Or no fold at all: a jet through
    // the narrow glottis that breaks on an edge, f = .2 u/d, as in mice, rats and horses. GIVEN(jet): the slit is no narrower than .24 of the windpipe, from the 48 kHz of a mouse of 25 g, nor wider than .8; it wastes 15 dB against the folds; by the larynx itself.
    const bool sung=sings; bool shut=false; double out=.35, jet=0; int way_=0; const double fast=std::min(std::sqrt(2*2000/std::max(s.water ? 1.2 : s.air,.02)),.8*v.sound); const auto blown=[&](double share) { return .2*fast/(share*2*v.wide); };
    if (sung) { const double apart=std::max(w.apart,1.), usual=at(.35), skin=.36*power(b.kg/.17,.3), chest=.3*std::cbrt(b.kg/1000), sac=.35*a, own=.5/(2*kPi)*std::sqrt(4.2e5*s.bar/(sac*skin)); double best=-1e300; const double dear=senses::keen(s,a);
        // Whoever listens is of its own kind, and its ear has a pitch it hears best. GIVEN(ear): 10 dB an octave are lost under it, as from its best pitch down to its lowest in rat, cat, dog, man and elephant (Heffner & Heffner 2007); by the bones of the ear.
        const auto hears=[&](double f) { const double deaf=6+10*std::max(0.,lg(dear/f)/lg(2)); return 10*lg(tens(noise(s,f))+tens(deaf)); }; const auto wide=[&](double f, double r) { const double ka=2*kPi*f*r/s.sound; return 10*lg(ka*ka/(ka*ka+.05)); };
        const auto tries=[&](int way, double e, double f, double cost) { const double stiff=1-own*own/(f*f), heavy=kPi*f*skin/(s.air*s.sound)*std::sqrt(stiff*stiff+.01), lips=wide(f,s.water ? chest : v.mouth), throat=s.water ? -1e9 : wide(f,sac)-10*lg(1+heavy*heavy), good=std::max(lips,throat)-cost-hears(f)-swallows(s,f)*apart; if (good>best) { best=good; out=e; shut=throat>lips; way_=way; jet=f; } };
        for (int i=-4;i<=24;++i) { const double e=.025*i, f=at(e), q=f/usual, push=20*lg((.14+.06*q*q)/.2); tries(0,e,f,push); if (v.how==How::folds && !s.water) tries(1,e,f*kEdge,push+6); }
        if (v.how==How::folds && !s.water) for (int i=0;i<=10;++i) tries(2,.35,blown(.24*power(.8/.24,i/10.)),15); }
    const auto tone=[&](double e) { return way_==2 ? jet*(1+.6*(e-out)) : at(e)*(way_==1 ? kEdge : 1); };
    const double cold=detail::chill(w.warm ? std::max(b.bodyC,34.) : b.bodyC), grams=b.kg*1000, breath=std::clamp(power(grams,.23)*dmath::exp(cold-26.8),.03,7.), pace=std::clamp(power(grams,-.23)*dmath::exp(25.6-cold),.02,12.);
    // ---- to its own. Who lives beside others has a shape of its own: by lot, within what breath allows.
    { auto& c=v.calls[kin]; const double way=lot()*2-1, arch=lot()*2-1; c.notes=1+int(lot()*lot()*(b.kg<5 ? 7 : 4)); c.seconds=breath*(c.notes>1 ? std::max(.28,1.3/c.notes) : 1); c.gap=c.seconds*(1.25+.8*lot()); if (v.how==How::syrinx) { c.two=lot()<.4 ? 1.12+.4*lot() : 0; c.trill=lot()<.5 ? 9+22*lot()*small : 0; c.deep=.05+.1*lot(); } else if (v.how==How::folds && lot()<.45) { c.trill=std::clamp(6*small,2.,14.)*(.7+.6*lot()); c.deep=.04+.05*lot(); }
      const double f=sung ? tone(out) : v.ring, wide=sung ? (v.how==How::syrinx ? .55 : .32) : .06; c.hz[0]=f*(1-wide*.5*way-wide*.3*std::max(arch,0.)); c.hz[1]=f*(1+wide*.45*arch); c.hz[2]=f*(1+wide*.5*way-wide*.3*std::max(arch,0.)); c.soft=.12+.2*lot(); c.rough=v.how==How::folds ? std::clamp(.06*lg(b.kg)+.1*lot(),.02,.35) : .02; c.db=loud; c.open=.45+.4*lot(); if (shut) c.open=.06; }
    { auto& c=v.calls[alarm]; const double e=std::min(out+.25,.7), f=sung ? tone(e) : v.ring*1.12; const bool hides=b.kg<1 && w.foeKg>b.kg*3; c.notes=hides ? 1+int(lot()*2) : 2+int(lot()*3); c.seconds=hides ? std::max(.18,breath*.8) : std::max(.05,breath*.28); c.gap=c.seconds*(hides ? 1.8 : 1.5+lot()); c.soft=hides ? .45 : .04; for (double& h:c.hz) h=f; if (!hides) { c.hz[0]*=.85; c.hz[1]*=1.12; c.hz[2]*=.8; } c.rough=v.how==How::folds && !hides ? .25 : .02; c.db=loud+(hides ? -8 : 6); c.open=hides ? .3 : 1; }
    { auto& c=v.calls[threat]; const double f=sung ? at(.05)*.9 : v.ring*.85; c.notes=1+(v.how==How::file || v.how==How::drum ? 3+int(lot()*4) : 0); c.seconds=breath*(c.notes>1 ? .3 : 1.6); c.gap=c.seconds*1.3; c.soft=.2; c.hz[0]=f*1.02; c.hz[1]=f*1.2; c.hz[2]=f*.85; c.rough=sung ? std::clamp(.55+.12*lg(b.kg),.35,1.) : .5; c.db=loud+3; c.open=.8; if (v.how==How::syrinx) c.trill=26*small, c.deep=.12; }
    // GIVEN(child): a tenth of the grown one by weight; by how the young of the kind grow.
    { auto& c=v.calls[child]=v.calls[kin]; const double up=way_==2 ? power(10,.39) : sung ? folds(b.kg*.1,.35,s.air)/folds(b.kg,.35,s.air) : power(10,1./3); for (double& h:c.hz) h*=up; c.seconds*=power(.1,.23); c.gap=1/std::max(pace*power(.1,-.23),1/(c.seconds*3)); c.gap=std::clamp(c.gap,c.seconds*1.3,c.seconds*2); c.notes=2+int(lot()*2); c.hz[0]*=.9; c.hz[1]*=1.15; c.hz[2]*=.95; c.rough=.05; c.db=loud-7; c.open=.7; c.two=0; }
    // No sound begins at once: a muscle takes time to pull, longer in a large body. GIVEN(twitch): 25 ms at a kilogram; by the muscle of the body itself.
    { const double rise=.025*power(b.kg,.12)*(w.warm ? 1 : 1.5); for (auto& c:v.calls) c.soft=std::clamp(std::max(c.soft,rise/c.seconds),.03,.45); }
    if (v.how==How::lips) for (int i=0;i<whys;++i) { auto& c=v.calls[i]; const double k=v.teeth*(i==alarm ? 2 : i==threat ? 4 : i==child ? 1.8 : 1)/v.ring; for (double& h:c.hz) h*=k; }      // of a call by lips the pitch is that of the slaps
    if (way_) for (int i:{kin,alarm,child}) v.calls[i].way=way_;
    for (auto& c:v.calls) { while (c.notes>1 && (c.notes-1)*c.gap+c.seconds>6) --c.notes; c.seconds=std::min(c.seconds,6.); }      // nobody listens longer
    return v; }

/// The numbers for examples/site/cries.js, as JSON.
inline std::string text(const Voice& v) { if (v.how==How::none) return {}; char t[48]; std::string o="["; const auto put=[&](double x) { if (o.back()!='[') o+=','; std::snprintf(t,sizeof t,"%.3g",x); o+=t; }; for (double x:{double(int(v.how)),v.tube,v.mouth,v.wide,v.ring,v.rattle,v.sound}) put(x); o+=",["; for (const auto& c:v.calls) { if (o.back()!='[') o+=','; o+='['; for (double x:{c.hz[0],c.hz[1],c.hz[2],c.seconds,c.gap,c.soft,c.rough,c.trill,c.deep,c.two,c.db,c.open,double(c.notes),double(c.way)}) put(x); o+=']'; } return o+(v.within ? "],1]" : "]]"); }

inline const char* name(How h) { constexpr const char* n[]{"none","folds","syrinx","file","breath","drum","lips"}; return n[int(h)]; }
}
