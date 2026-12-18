#pragma once
// GENESIS voices: what the planet's animals sound like.
//
// A sound kit comes from the body plan (BodyPlan.h) and the medium it calls in.
// Nothing is keyed by a preset: every number follows from body size, anatomy
// and the gas or water around the animal.
//
//   organ        larynx (endotherm walkers), syrinx (feathered flyers),
//                stridulation (exoskeletons), swim bladder (finned swimmers),
//                hiss (limbless and cold-blooded bodies), none (soft bodies)
//   pitch        fundamental falls with body mass (about M^-0.4), and a dense
//                gas loads the vocal folds and lowers it further ((rho/rho0)^-1/8)
//   timbre       formants of the vocal tract (neck and head) at (2n-1)c/4L:
//                a slow gas (CO2, cold) lowers them
//   loudness     source level grows with mass; the same vibration radiates
//                10 log10(Z/Z0) dB more into a medium of impedance Z = rho c,
//                so dense air is louder, thin air quieter (Mars about -20 dB)
//   range        spherical spreading plus absorption, which grows with f^1.6
//                and as 1/pressure: thin air keeps only the lows
//   steps        footfalls from mass times gravity, stride from sqrt(g/leg)
//   wings        wingbeat frequency after Pennycuick (m^3/8 g^1/2 b^-23/24
//                S^-1/3 rho^-3/8): a whoosh per beat, or a buzz above 40 Hz
//   vacuum       no gas, no sound: land kits are empty below 100 Pa; sea
//                animals still call in the water
//
// Integer arithmetic only (fixed-point log2/exp2, an integer synthesiser),
// so a kit and its rendered PCM are identical in both numeric modes and on
// every platform. Sounds are layers of the AIVERSE synth (audio/Synth.h):
// `bank` writes an `audio.json` fragment the engine plays as it is, and
// `render` produces the same layers as 16-bit PCM for WAV export or for
// `PlayParams::clip`.
#include "BodyPlan.h"
#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

namespace aiverse::genesis::voice {
using I=std::int64_t;
using bodyplan::Plan;
using bodyplan::Niche;
using bodyplan::Form;
using bodyplan::Skeleton;
using bodyplan::Cover;

// ---- fixed point (Q16) -------------------------------------------------------
inline constexpr I one=65536;

// log2 of a positive Q16 value, in Q16. Exact bit-by-bit squaring.
inline I log2q(I x) {
    if (x<=0) return -64*one;
    int msb=63;
    while (!((std::uint64_t(x)>>msb)&1u)) --msb;
    std::uint64_t y=msb>=30 ? std::uint64_t(x)>>(msb-30) : std::uint64_t(x)<<(30-msb);   // [2^30,2^31)
    I r=I(msb-16)*one;
    for (int i=1;i<=16;++i) {
        y=(y*y)>>30;
        if (y>=(std::uint64_t(2)<<30)) { y>>=1; r+=I(1)<<(16-i); }
    }
    return r;
}
// 2 to a Q16 power, in Q16 (saturates far outside the useful range).
inline I exp2q(I y) {
    static constexpr std::uint64_t root[16]={1518500250,1276901417,1170923762,1121280436,1097253708,
        1085434106,1079572136,1076653033,1075196443,1074468888,1074105294,1073923544,1073832680,
        1073787251,1073764537,1073753181};   // 2^(2^-i) in Q30
    if (y<-40*one) return 0;
    if (y>40*one) y=40*one;
    I ip=y>=0 ? y/one : -((-y+one-1)/one);
    const I frac=y-ip*one;
    std::uint64_t v=std::uint64_t(1)<<30;
    for (int i=1;i<=16;++i) if (frac&(I(1)<<(16-i))) v=(v*root[i-1])>>30;
    const int shift=int(ip)-14;   // Q30 to Q16, times 2^ip
    return shift>=0 ? I(v<<shift) : I(v>>(-shift));
}
inline I lg(I v) { return log2q(std::max<I>(v,1)*one); }          // log2 of an integer
inline I ratio(I a,I b) { return lg(a)-lg(b); }                    // log2(a/b)
inline I scaleq(I a,I e) { return a*e/one; }                       // Q16 exponent times a log
inline I fromLog(I l) { return exp2q(l); }                         // Q16 value
// Tenths of a decibel of a power ratio given as log2: 10 log10(2^l).
inline I tenthsDb(I l) { return l*30103/(one*1000); }

// ---- the medium ----------------------------------------------------------------
// Gas of the planet: total pressure, temperature and dry composition (ppm).
struct Atmosphere {
    I pressure_Pa=101325;
    I temperature_C=15;
    I nitrogen_ppm=780840, oxygen_ppm=209460, argon_ppm=9340, carbon_ppm=420;
    I ocean_permille=710;
};

enum class Kind { none, air, water };
inline const char* name(Kind k) { return k==Kind::air ? "air" : k==Kind::water ? "water" : "none"; }

struct Medium {
    Kind kind=Kind::none;
    I soundMmps=0;          // speed of sound, mm/s
    I densityGm3=0;         // g/m^3
    I molarMilli=0;         // mean molar mass of the gas, mg/mol
    I gammaPermille=0;      // heat capacity ratio of the gas
    I impedance=0;          // rho c, kg/(m^2 s)
    I levelTenths=0;        // 10 log10(Z/Z0) against Earth air, tenths of a dB
    I absorptionPermille=0; // high-frequency absorption against Earth air (water: almost none)
    I densityLog=0;         // Q16 log2(rho/rho0) against Earth air
};

inline constexpr I earthDensity=1225, earthImpedance=417;   // g/m^3, kg/(m^2 s)
inline constexpr I vacuumPa=100;                             // below this no animal is heard in the gas

inline Medium air(const Atmosphere& a) {
    Medium m;
    if (a.pressure_Pa<vacuumPa) return m;
    m.kind=Kind::air;
    const I TK=std::clamp<I>(a.temperature_C,-250,1500)+273;
    const I n2=std::max<I>(a.nitrogen_ppm,0), o2=std::max<I>(a.oxygen_ppm,0);
    const I ar=std::max<I>(a.argon_ppm,0), co2=std::max<I>(a.carbon_ppm,0);
    const I known=n2+o2+ar+co2;
    const I rest=std::max<I>(1000000-known,0);       // unlisted gas counted as nitrogen
    const I total=std::max<I>(known+rest,1);
    // Molar mass and heat capacity of the mix (Cv/R: diatomic 2.5, argon 1.5, CO2 3.5).
    m.molarMilli=((n2+rest)*28013+o2*31999+ar*39948+co2*44010)/total;
    const I cv=((n2+o2+rest)*2500+ar*1500+co2*3500)/total;
    m.gammaPermille=(cv+1000)*1000/std::max<I>(cv,1);
    // c^2 = gamma R T / M, rho = P M / (R T).
    const I c2=m.gammaPermille*8314*TK/std::max<I>(m.molarMilli,1);   // m^2/s^2
    m.soundMmps=bodyplan::isqrt(c2*1000000);
    m.densityGm3=std::max<I>(std::clamp<I>(a.pressure_Pa,0,1000000000)*m.molarMilli/(8314*TK),1);
    m.impedance=std::max<I>(m.densityGm3*m.soundMmps/1000000,1);
    m.levelTenths=tenthsDb(ratio(m.impedance,earthImpedance));
    m.absorptionPermille=std::clamp<I>(101325*1000/std::max<I>(a.pressure_Pa,1),0,1000000);
    m.densityLog=ratio(m.densityGm3,earthDensity);
    return m;
}

inline Medium water(const Atmosphere& a) {
    Medium m;
    if (a.ocean_permille<=0) return m;
    m.kind=Kind::water;
    const I T=std::clamp<I>(a.temperature_C,0,30);
    m.soundMmps=(1449000+T*4600);
    m.densityGm3=1025000;
    m.impedance=m.densityGm3*m.soundMmps/1000000;
    m.levelTenths=tenthsDb(ratio(m.impedance,earthImpedance));
    m.absorptionPermille=0;
    m.densityLog=ratio(m.densityGm3,earthDensity);
    return m;
}

// Absorption in micro-decibels per metre at f Hz: 5000 at 1 kHz in Earth air,
// growing as f^1.6 and as 1/pressure; water about 60 at 1 kHz, as f^2.
inline I absorption(const Medium& m,I fHz) {
    fHz=std::clamp<I>(fHz,10,40000);
    if (m.kind==Kind::water) return fHz*fHz*60/1000000;
    const I f16=fromLog(scaleq(ratio(fHz,1000),104858));       // (f/1k)^1.6, Q16
    return std::min<I>(f16*5000/one*m.absorptionPermille/1000,2000000000);
}
// Highest frequency that keeps more than 6 dB over 100 m: the engine's air low-pass.
inline I airCutoff(const Medium& m) {
    if (m.kind!=Kind::air) return 0;
    // (f/1k)^1.6 = 12000 / absorption permille.
    const I l=scaleq(ratio(12000,std::max<I>(m.absorptionPermille,1)),40960);   // ^0.625
    return std::clamp<I>(fromLog(l)*1000/one,200,20000);
}

// ---- kits ------------------------------------------------------------------------
enum class Wave { sine, square, saw, triangle, noise };
inline const char* name(Wave w) {
    switch (w) {
        case Wave::sine: return "sine";
        case Wave::square: return "square";
        case Wave::saw: return "saw";
        case Wave::triangle: return "triangle";
        case Wave::noise: return "noise";
    }
    return "sine";
}

// One layer of the AIVERSE synth, in integer units.
struct Layer {
    Wave wave=Wave::sine;
    I startMilliHz=440000, endMilliHz=440000;
    I durationUs=200000, attackUs=5000, releaseUs=100000;
    I volumePermille=1000, dutyPermille=500;
    I vibratoMilliHz=0, vibratoPermille=0;
    I lowpassHz=0;
    I delayUs=0;
};

enum class Organ { none, larynx, syrinx, stridulation, swimbladder, hiss };
inline const char* name(Organ o) {
    switch (o) {
        case Organ::none: return "none";
        case Organ::larynx: return "larynx";
        case Organ::syrinx: return "syrinx";
        case Organ::stridulation: return "stridulation";
        case Organ::swimbladder: return "swimbladder";
        case Organ::hiss: return "hiss";
    }
    return "none";
}

struct Sound {
    std::string name;         // call, alarm, threat, step, wing
    std::vector<Layer> layers;
    I levelTenths=0;          // dB SPL at 1 m (Earth-air scale), tenths
    I rangeMm=0;              // distance where it sinks to the hearing floor
    I minDistanceMm=1000;     // full volume closer than this (about the body)
    I airPermille=1000;       // engine air-absorption multiplier
    I repeatMilliHz=0;        // how often a game plays it while the motion lasts (0: on events)
    bool loop=false;
    I pitchLo=950, pitchHi=1050;   // per-play pitch spread, permille
};

struct Kit {
    Niche niche=Niche::grazer;
    Organ organ=Organ::none;
    Medium medium;
    bool silent=false;
    std::string reason;
    I fundamentalMilliHz=0;
    std::vector<I> formantsMilliHz;
    I stepMilliHz=0, flapMilliHz=0;
    I footfalls=0;            // footfalls per stride (2 per leg pair); 0: no steps
    std::vector<Sound> sounds;
};

inline bool aquatic(const Plan& p) {
    return p.niche==Niche::swimmer || p.form==Form::radial || p.form==Form::tentacled;
}

inline Organ organ(const Plan& p) {
    if (p.skeleton==Skeleton::hydro || p.form==Form::radial || p.form==Form::tentacled) return Organ::none;
    if (p.skeleton==Skeleton::exo) return Organ::stridulation;
    if (aquatic(p)) return Organ::swimbladder;
    if (p.form==Form::limbless || p.thermo==bodyplan::Thermo::ectotherm) return Organ::hiss;
    if (p.cover==Cover::feathers || (p.niche==Niche::flyer && p.wingPairs)) return Organ::syrinx;
    return Organ::larynx;
}

namespace detail {
inline I hz(I lq) { return fromLog(lq)*1000/one; }                   // milliHz from Q16 log2(Hz)
inline I clampHz(I mHz) { return std::clamp<I>(mHz,8000,16000000); }
inline I lgMassKg(const Plan& p) { return ratio(std::max<I>(p.massMg,1),1000000); }
inline I lgMassG(const Plan& p) { return ratio(std::max<I>(p.massMg,1),1000); }
// Source level from mass: base + k log10(M/unit), tenths of a dB.
inline I level(I base,I perDecade,I lgMass) { return base+perDecade*lgMass*30103/(one*100000); }
inline I sweep(I f,I permille) { return clampHz(f*permille/1000); }

inline Layer tone(Wave w,I f,I startP,I endP,I durUs,I vol) {
    Layer l;
    l.wave=w; l.startMilliHz=sweep(f,startP); l.endMilliHz=sweep(f,endP);
    l.durationUs=std::max<I>(durUs,5000); l.volumePermille=vol;
    l.attackUs=std::min<I>(std::max<I>(durUs/10,3000),40000);
    l.releaseUs=std::max<I>(durUs*4/10,3000);
    return l;
}

// Resonance of a formant at frequency f (all milliHz): 1000 at its centre.
inline I resonance(I f,I F) {
    const I B=F/5+60000, d=(f-F)/1000, b=B/1000;
    return 1000*b*b/std::max<I>(b*b+d*d,1);
}

// Harmonic stack of a voiced call shaped by the formants.
inline void voiced(std::vector<Layer>& out,const Kit& k,I f0,I startP,I endP,I durUs,I delayUs,
                   I vibMilliHz,I vibPermille,int maxHarmonics,I total,bool pure) {
    std::vector<I> amp;
    const I ceiling=16000000;
    for (int h=1;h<=maxHarmonics && f0*h<ceiling;++h) {
        I a=1000/h;
        if (pure) a=h==1 ? 1000 : h==2 ? 220 : 80;
        I w=250;
        for (I F:k.formantsMilliHz) w+=resonance(f0*h,F)*3/4;
        amp.push_back(std::max<I>(a*w/1000,1));
    }
    I sum=0;
    for (I a:amp) sum+=a;
    for (std::size_t h=0;h<amp.size();++h) {
        Layer l=tone(Wave::sine,f0*I(h+1),startP,endP,durUs,amp[h]*total/std::max<I>(sum,1));
        if (l.volumePermille<4) continue;
        l.vibratoMilliHz=vibMilliHz; l.vibratoPermille=vibPermille; l.delayUs=delayUs;
        out.push_back(l);
    }
}

inline Layer noise(I grainHz,I lowpassHz,I durUs,I vol,I delayUs=0) {
    Layer l;
    l.wave=Wave::noise; l.startMilliHz=l.endMilliHz=std::clamp<I>(grainHz,50,40000)*1000;
    l.lowpassHz=std::clamp<I>(lowpassHz,40,20000); l.durationUs=std::max<I>(durUs,3000);
    l.attackUs=std::min<I>(std::max<I>(durUs/8,1000),60000); l.releaseUs=std::max<I>(durUs/2,2000);
    l.volumePermille=vol; l.delayUs=delayUs;
    return l;
}

// Distance where a sound of `level` tenths at 1 m sinks to `floor` tenths.
inline I range(const Medium& m,I level,I fHz,I floor) {
    if (level<=floor) return 0;
    const I alpha=absorption(m,fHz);   // micro-dB per metre
    auto at=[&](I mm) {   // level at mm, tenths
        const I spread=tenthsDb(2*lg(std::max<I>(mm,1)))-tenthsDb(2*lg(1000));
        return level-spread-alpha*mm/100000000;
    };
    I lo=1000, hi=50000000;   // 1 m .. 50 km
    if (at(lo)<=floor) {
        lo=1;
        hi=1000;
    }
    if (at(hi)>floor) return hi;
    while (hi-lo>1) {
        const I mid=(lo+hi)/2;
        if (at(mid)>floor) lo=mid; else hi=mid;
    }
    return lo;
}
} // namespace detail

// The voice of one animal (calls only; `kit` adds steps and wings).
// One animal's pitch against its species' voice, in permille: the fundamental follows body
// mass with the organ's exponent (larynx M^-0.4, syrinx M^-0.33, swim bladder and
// stridulation M^-0.2, hiss M^-0.15, as in voices()), and mass goes with length cubed, so an
// animal `scalePermille` long against the plan sounds at scale^(-3 q). 500..2000.
inline I pitchPermille(Organ o,I scalePermille) {
    using namespace detail;
    I q=0;   // Q16 mass exponent
    switch (o) {
        case Organ::larynx: q=26214; break;
        case Organ::syrinx: q=21627; break;
        case Organ::swimbladder: case Organ::stridulation: q=13107; break;
        case Organ::hiss: q=9830; break;
        case Organ::none: return 1000;
    }
    const I l=-3*scaleq(ratio(std::max<I>(scalePermille,1),1000),q);
    return std::clamp<I>(fromLog(l)*1000/one,500,2000);
}

inline Kit voices(const Plan& p,const Atmosphere& a) {
    using namespace detail;
    Kit k;
    k.niche=p.niche;
    k.organ=organ(p);
    const bool wet=aquatic(p);
    k.medium=wet ? water(a) : air(a);
    if (!p.viable) { k.silent=true; k.reason="the niche is empty on this planet"; return k; }
    if (k.medium.kind==Kind::none) {
        k.silent=true;
        k.reason=wet ? "no open water to call in" : "no atmosphere to carry sound";
        return k;
    }
    const Medium& m=k.medium;
    const I lM=lgMassKg(p);
    const I floor=wet ? 600 : 300;   // ambient noise floor, tenths of a dB
    const I fold=-m.densityLog/8;            // (rho/rho0)^-1/8 on the vocal source
    const I minMm=std::clamp<I>(p.lengthMm*2,500,20000);
    auto finish=[&](Sound s,I fHz) {
        s.levelTenths+=m.levelTenths;
        s.rangeMm=range(m,s.levelTenths,fHz,floor);
        s.minDistanceMm=std::min(minMm,std::max<I>(s.rangeMm/4,100));
        s.airPermille=m.kind==Kind::air ? std::clamp<I>(m.absorptionPermille,0,4000) : 0;
        if (!s.layers.empty()) k.sounds.push_back(std::move(s));
    };

    // ---- voice ---------------------------------------------------------------
    const I tract=std::max<I>(p.headMm*9/10+p.neckMm*6/10,5);    // vocal tract, mm
    const I durCall=std::clamp<I>(fromLog(lgMassKg(p)*15/100)*350000/one,120000,2500000);
    I f0=0;
    switch (k.organ) {
        case Organ::larynx: f0=hz(lg(600)-scaleq(lM,26214)+fold); break;           // 600 M^-0.4
        case Organ::syrinx: f0=hz(lg(1500)-scaleq(lM,21627)+fold); break;          // 1500 M^-0.33
        case Organ::swimbladder: f0=hz(lg(300)-scaleq(lM,13107)); break;           // 300 M^-0.2
        case Organ::stridulation: f0=hz(lg(4000)-scaleq(lgMassG(p),13107)); break; // 4000 (M/g)^-0.2
        case Organ::hiss: f0=hz(lg(6000)-scaleq(lM,9830)); break;                  // 6000 M^-0.15
        case Organ::none: break;
    }
    f0=f0 ? clampHz(f0) : 0;
    k.fundamentalMilliHz=f0;
    if (m.kind==Kind::air && (k.organ==Organ::larynx || k.organ==Organ::syrinx)) {
        const I L=k.organ==Organ::syrinx ? std::max<I>(p.neckMm+p.headMm/2,5) : tract;
        for (int n=1;n<=3;++n) k.formantsMilliHz.push_back((2*n-1)*m.soundMmps*1000/(4*L));
    }
    if (k.organ==Organ::larynx || k.organ==Organ::syrinx) {
        const bool bird=k.organ==Organ::syrinx;
        const I base=level(bird ? 880 : 900,60,lM);
        // Contour of the contact call by niche: a falling bleat, a rising howl, a trill.
        I s0=1100, s1=880, vr=5000, vd=25;
        if (p.niche==Niche::predator) { s0=900; s1=1150; vr=4500; vd=15; }
        if (bird) { s0=1250; s1=900; vr=24000; vd=50; }
        Sound call; call.name="call"; call.levelTenths=base;
        if (bird) {
            // Three notes of a song, each its own sweep.
            const I note=std::max<I>(durCall*4/10,60000);
            const I contour[3][2]={{1000,1300},{1300,1050},{1150,800}};
            for (int i=0;i<3;++i)
                voiced(call.layers,k,f0,contour[i][0],contour[i][1],note,I(i)*note*11/10,vr,vd,3,270,true);
        } else voiced(call.layers,k,f0,s0,s1,durCall,0,vr,vd,7,820,false);
        finish(call,f0/1000);
        Sound alarm; alarm.name="alarm"; alarm.levelTenths=base+60;
        voiced(alarm.layers,k,f0,1550,1350,std::max<I>(durCall*35/100,60000),0,0,0,bird ? 3 : 6,850,bird);
        alarm.pitchLo=970; alarm.pitchHi=1030;
        finish(alarm,f0*15/10000);
        Sound threat; threat.name="threat"; threat.levelTenths=base+30;
        const I growl=sweep(f0,bird ? 800 : 550);
        const I F1=k.formantsMilliHz.empty() ? f0*2 : k.formantsMilliHz[0];
        const I dur=durCall*8/10;
        Layer rasp=tone(Wave::saw,growl,1000,900,dur,450);
        rasp.lowpassHz=std::clamp<I>(F1*2/1000,80,8000);
        rasp.vibratoMilliHz=std::clamp<I>(growl/12,6000,40000); rasp.vibratoPermille=80;
        threat.layers.push_back(rasp);
        threat.layers.push_back(noise(std::clamp<I>(growl/1000*8,200,12000),std::clamp<I>(F1*3/1000,150,9000),dur,300));
        finish(threat,growl/1000);
    } else if (k.organ==Organ::stridulation) {
        // Clicks of a file and scraper: rate and carrier from size.
        const I rate=std::clamp<I>(fromLog(-scaleq(lgMassG(p),6554))*30/one,8,120);   // 30 (M/g)^-0.1 Hz
        const I base=level(850,60,lM);
        auto chirp=[&](const char* nm,I count,I gapUs,I lvl) {
            Sound s; s.name=nm; s.levelTenths=lvl; s.pitchLo=920; s.pitchHi=1080;
            const I click=std::clamp<I>(gapUs/3,4000,25000);
            for (I i=0;i<count;++i) {
                s.layers.push_back(noise(f0*2/1000,f0/1000,click,420,i*gapUs));
                Layer t=tone(Wave::triangle,f0,1000,980,click,160);
                t.delayUs=i*gapUs; t.attackUs=1000;
                s.layers.push_back(t);
            }
            finish(s,f0/1000);
        };
        const I gap=1000000/rate;
        chirp("call",std::clamp<I>(durCall/gap,3,6),gap,base);
        chirp("alarm",3,gap/2,base+40);
        Sound hiss; hiss.name="threat"; hiss.levelTenths=base-40;
        hiss.layers.push_back(noise(f0*3/1000,f0*12/10000,durCall/2,700));
        finish(hiss,f0/1000);
    } else if (k.organ==Organ::swimbladder) {
        // Drumming muscles on the swim bladder: a train of short tonal pulses.
        const I rate=std::clamp<I>(fromLog(-scaleq(lM,6554))*25/one,6,80);
        const I base=level(750,60,lM);
        auto grunt=[&](const char* nm,I count,I gapUs,I lvl,I p0,I p1) {
            Sound s; s.name=nm; s.levelTenths=lvl;
            const I pulse=std::clamp<I>(3000000000LL/std::max<I>(f0,1),3000,80000);   // 3 cycles
            for (I i=0;i<count;++i) {
                Layer l=tone(Wave::sine,f0,p0,p1,pulse,900);
                l.delayUs=i*gapUs; l.attackUs=std::max<I>(pulse/6,500); l.releaseUs=pulse/2;
                s.layers.push_back(l);
            }
            finish(s,f0/1000);
        };
        const I gap=1000000/rate;
        grunt("call",std::clamp<I>(durCall/gap,3,8),gap,base,1000,950);
        grunt("alarm",4,gap/2,base+40,1200,1100);
        grunt("threat",6,gap*3/4,base+20,800,700);
    } else if (k.organ==Organ::hiss) {
        const I base=level(780,60,lM);
        Sound s; s.name="call"; s.levelTenths=base;
        s.layers.push_back(noise(12000,f0/1000,durCall,800));
        finish(s,f0/1000);
        Sound alarm; alarm.name="alarm"; alarm.levelTenths=base+40;
        alarm.layers.push_back(noise(14000,f0*12/10000,durCall/3,900));
        finish(alarm,f0/1000);
        Sound threat; threat.name="threat"; threat.levelTenths=base+60;
        Layer t=noise(12000,f0*8/10000,durCall*15/10,850); t.attackUs=durCall/4;
        threat.layers.push_back(t);
        finish(threat,f0/1000);
    }
    return k;
}

// The sound kit of one animal: calls, steps and wings on a planet of gravity_mg.
inline Kit kit(const Plan& p,const Atmosphere& a,I gravity_mg) {
    using namespace detail;
    Kit k=voices(p,a);
    if (k.silent) return k;
    const Medium& m=k.medium;
    const bool wet=aquatic(p);
    const I g=std::clamp<I>(gravity_mg,50,10000);
    const I floor=wet ? 600 : 300;   // ambient noise floor, tenths of a dB
    const I minMm=std::clamp<I>(p.lengthMm*2,500,20000);
    const I lM=lgMassKg(p);
    const I lW=lM+ratio(g,1000);                 // log2 of weight in Earth kilograms
    auto finish=[&](Sound s,I fHz) {
        s.levelTenths+=m.levelTenths;
        s.rangeMm=range(m,s.levelTenths,fHz,floor);
        s.minDistanceMm=std::min(minMm,std::max<I>(s.rangeMm/4,100));
        s.airPermille=m.kind==Kind::air ? std::clamp<I>(m.absorptionPermille,0,4000) : 0;
        k.sounds.push_back(std::move(s));
    };
    // ---- steps -----------------------------------------------------------------
    if (!wet && p.legPairs>0 && p.legMm>0 && p.form!=Form::limbless) {
        // Stride frequency of a pendulum leg, sqrt(g/l)/2pi times 1.8; footfalls per stride = legs.
        const I gq=fromLog(scaleq(ratio(g*9807,std::max<I>(p.legMm,1)*1000),32768));   // sqrt(g/l) in Q16 (1/s)
        const I stride=gq*1800000/(one*6283);                                    // milliHz
        k.stepMilliHz=std::max<I>(stride*2*p.legPairs,1);
        k.footfalls=2*p.legPairs;
        const bool hard=p.skeleton==Skeleton::exo;
        const I foot=std::max<I>(p.legWidthMm,1);
        Sound s; s.name="step"; s.repeatMilliHz=k.stepMilliHz; s.pitchLo=880; s.pitchHi=1120;
        s.levelTenths=hard ? 350+tenthsDb(lW) : 400+tenthsDb(lW);
        const I thud=std::clamp<I>(15000/foot,30,2000);
        const I fc=std::clamp<I>((hard ? 400000 : 120000)/foot,150,9000);
        const I dur=std::clamp<I>(fromLog(scaleq(lM,6554))*40000/one+20000,15000,250000);
        s.layers.push_back(noise(std::min<I>(fc*3,16000),fc,hard ? dur/3 : dur,hard ? 800 : 450));
        if (!hard) {
            Layer l=tone(Wave::sine,thud*1000,1000,600,dur*3/2,500);
            l.attackUs=1500;
            s.layers.push_back(l);
        }
        finish(s,hard ? fc : thud);
    } else if (!wet && p.form==Form::limbless) {
        Sound s; s.name="step"; s.loop=true; s.levelTenths=300+tenthsDb(lW);
        const I fc=std::clamp<I>(fromLog(-scaleq(lM,6554))*1500/one,200,6000);
        Layer l=noise(fc*3,fc,600000,600); l.attackUs=200000; l.releaseUs=250000;
        s.layers.push_back(l);
        finish(s,fc);
    }
    // ---- wings -----------------------------------------------------------------
    if (!wet && m.kind==Kind::air && (p.wingPairs>0 || p.form==Form::gliding) && p.wingMm>0) {
        const I span=std::max<I>(2*p.wingMm+p.widthMm,1);            // mm
        if (p.form==Form::gliding) {
            Sound s; s.name="wing"; s.loop=true; s.levelTenths=350+tenthsDb(lM);
            Layer l=noise(3000,std::clamp<I>(400000/std::max<I>(p.wingMm,1),150,2000),800000,700);
            l.attackUs=250000; l.releaseUs=300000;
            s.layers.push_back(l);
            finish(s,400);
        } else {
            // Pennycuick: f = m^3/8 g^1/2 b^-23/24 S^-1/3 rho^-3/8, S = b^2/AR.
            const I aspect=p.skeleton==Skeleton::exo ? 4 : 7;
            const I lb=ratio(span,1000);                                     // log2 b (m)
            const I lS=2*lb-lg(aspect);
            const I lg_=ratio(g*9807,1000000);                                 // log2 g (m/s^2)
            const I lrho=ratio(m.densityGm3,1000);                           // log2 rho (kg/m^3)
            const I lf=scaleq(lM,24576)+lg_/2-scaleq(lb,62805)-lS/3-scaleq(lrho,24576);
            k.flapMilliHz=std::clamp<I>(hz(lf),500,1000000);
            const I flap=k.flapMilliHz;
            Sound s; s.name="wing";
            if (flap>=40000) {
                // A buzz: the wingbeat itself is the tone.
                s.loop=true; s.levelTenths=550+60*lM*30103/(one*100000);
                Layer b=tone(Wave::saw,flap,1000,1000,500000,550);
                b.lowpassHz=std::clamp<I>(flap*6/1000,100,12000); b.attackUs=20000; b.releaseUs=40000;
                b.vibratoMilliHz=7000; b.vibratoPermille=20;
                s.layers.push_back(b);
                Layer h=tone(Wave::sine,flap*2,1000,1000,500000,250);
                h.attackUs=20000; h.releaseUs=40000;
                s.layers.push_back(h);
                finish(s,flap/1000);
            } else {
                // A whoosh per downstroke.
                s.repeatMilliHz=flap; s.pitchLo=900; s.pitchHi=1100;
                s.levelTenths=480+tenthsDb(lM)+tenthsDb(ratio(flap,5000));
                const I fc=std::clamp<I>(fromLog(-scaleq(lb,45875))*600/one,150,4000);   // 600 b^-0.7
                const I dur=std::clamp<I>(450000000LL/std::max<I>(flap,1),50000,500000);
                Layer l=noise(std::min<I>(fc*4,16000),fc,dur,800);
                l.attackUs=dur*3/10; l.releaseUs=dur/2;
                s.layers.push_back(l);
                finish(s,fc);
            }
        }
    }
    return k;
}

// ---- rendering -------------------------------------------------------------------
namespace detail {
// sin(2 pi phase) for a 32-bit phase, Q15. Quarter wave by a Taylor series in Q30.
inline I sinq(std::uint32_t ph) {
    const std::uint32_t quad=ph>>30;
    I f=I(ph&0x3fffffffu);
    if (quad&1u) f=(I(1)<<30)-f;
    const I x=f*1686629713/(I(1)<<30);   // radians, Q30
    const I x2=x*x>>30;
    I t=(I(1)<<30)-x2/72;
    t=(I(1)<<30)-(x2*t>>30)/42;
    t=(I(1)<<30)-(x2*t>>30)/20;
    t=(I(1)<<30)-(x2*t>>30)/6;
    I s=(x*t>>30)>>15;
    s=std::min<I>(s,32767);
    return quad&2u ? -s : s;
}
} // namespace detail

// The layers as mono 16-bit PCM, sample for sample like the engine's
// renderSynth (audio/Synth.cpp) but in integers. `seed` seeds the noise.
inline std::vector<std::int16_t> render(const std::vector<Layer>& layers,int sampleRate,std::uint32_t seed) {
    using namespace detail;
    const I sr=std::clamp(sampleRate,8000,192000);
    I total=0;
    for (const auto& l:layers) total=std::max(total,l.delayUs+l.durationUs);
    const I n=(total*sr+999999)/1000000;
    std::vector<I> mix(std::size_t(std::max<I>(n,0)),0);
    std::uint32_t rng=seed ? seed : 0x9E3779B9u;
    for (const auto& l:layers) {
        const I start=l.delayUs*sr/1000000;
        const I len=std::min(n-std::min(n,start),l.durationUs*sr/1000000);
        const I lf0=log2q(std::max<I>(l.startMilliHz,1)*one/1000);
        const I lratio=log2q(std::max<I>(l.endMilliHz,1)*one/1000)-lf0;
        // One-pole low-pass coefficient 1 - exp(-2 pi fc / sr), Q16.
        I lp=one;
        if (l.lowpassHz>0) {
            const I y=l.lowpassHz*411775/sr;              // 2 pi fc / sr, Q16
            lp=one-exp2q(-(y*94548/one));
        }
        const I attack=l.attackUs*sr/1000000, release=l.releaseUs*sr/1000000;
        std::uint32_t phase=0, vib=0;
        I filt=0, hold=0;
        std::uint64_t noisePhase=std::uint64_t(1)<<32;   // starts full: first sample draws
        const std::uint64_t vibStep=std::uint64_t(l.vibratoMilliHz)*(std::uint64_t(1)<<32)/std::uint64_t(sr*1000);
        for (I i=0;i<len;++i) {
            const I u=len>1 ? i*one/(len-1) : 0;
            I f=exp2q(lf0+lratio*u/one);                 // Hz, Q16
            if (l.vibratoMilliHz>0) {
                f+=f*l.vibratoPermille/1000*sinq(vib)/32768;
                vib+=std::uint32_t(vibStep);
            }
            const std::uint64_t step=std::uint64_t(std::max<I>(f,0))*65536/std::uint64_t(sr);   // Q32 cycles
            phase+=std::uint32_t(step);
            I s=0;
            const I p15=I(phase>>17);                    // phase in Q15
            switch (l.wave) {
                case Wave::sine: s=sinq(phase); break;
                case Wave::square: s=p15*1000<l.dutyPermille*32768 ? 32767 : -32768; break;
                case Wave::saw: s=2*p15-32768; break;
                case Wave::triangle: s=4*std::abs(p15-16384)-32768; break;
                case Wave::noise:
                    noisePhase+=step;
                    if (noisePhase>=(std::uint64_t(1)<<32)) {
                        noisePhase&=0xffffffffu;
                        rng^=rng<<13; rng^=rng>>17; rng^=rng<<5;
                        hold=(I(rng>>8)-(I(1)<<23))>>8;
                    }
                    s=hold;
                    break;
            }
            filt+=lp*(s-filt)/one;
            s=filt;
            I env=one;
            if (attack>0 && i<attack) env=i*one/attack;
            const I tail=len-i;
            if (release>0 && tail<release) {
                const I x=tail*one/release;
                env=env*(x>0 ? exp2q(log2q(x)*8/5) : 0)/one;
            }
            mix[std::size_t(start+i)]+=s*env/one*l.volumePermille/1000;
        }
    }
    std::vector<std::int16_t> pcm(mix.size());
    for (std::size_t i=0;i<mix.size();++i) pcm[i]=std::int16_t(std::clamp<I>(mix[i],-32767,32767));
    return pcm;
}

// A 16-bit mono RIFF/WAVE file.
inline std::string wav(const std::vector<std::int16_t>& pcm,int sampleRate) {
    std::string o;
    auto u32=[&](std::uint32_t v){ for (int i=0;i<4;++i) o+=char((v>>(8*i))&0xffu); };
    auto u16=[&](std::uint32_t v){ o+=char(v&0xffu); o+=char((v>>8)&0xffu); };
    const std::uint32_t bytes=std::uint32_t(pcm.size()*2);
    o+="RIFF"; u32(36+bytes); o+="WAVE";
    o+="fmt "; u32(16); u16(1); u16(1); u32(std::uint32_t(sampleRate)); u32(std::uint32_t(sampleRate)*2); u16(2); u16(16);
    o+="data"; u32(bytes);
    for (auto s:pcm) u16(std::uint16_t(s));
    return o;
}

// Deterministic noise seed of one sound of one animal.
inline std::uint32_t seedOf(const Kit& k,const std::string& sound,std::uint32_t salt=0) {
    std::uint32_t h=2166136261u^salt;
    auto mixIn=[&](unsigned char c){ h^=c; h*=16777619u; };
    for (const char* c=bodyplan::name(k.niche);*c;++c) mixIn((unsigned char)*c);
    mixIn('.');
    for (char c:sound) mixIn((unsigned char)c);
    return h ? h : 1u;
}

// ---- JSON ----------------------------------------------------------------------
namespace detail {
inline std::string fixed(I v,int places) {
    I scale=1;
    for (int i=0;i<places;++i) scale*=10;
    const char* sign=v<0 ? "-" : "";
    const I a=v<0 ? -v : v;
    std::string frac=std::to_string(a%scale);
    while (int(frac.size())<places) frac="0"+frac;
    return sign+std::to_string(a/scale)+(places ? "."+frac : "");
}
inline std::string n(I v) { return std::to_string(v); }
} // namespace detail

// Layers in the engine's `synth` format (seconds, Hz, 0..1).
inline std::string synth(const std::vector<Layer>& layers) {
    using detail::fixed;
    std::string o="[";
    for (std::size_t i=0;i<layers.size();++i) {
        const auto& l=layers[i];
        if (i) o+=",";
        o+="{\"wave\":\""+std::string(name(l.wave))+"\",\"freq\":["+fixed(l.startMilliHz,3)+","+fixed(l.endMilliHz,3)+"]"+
           ",\"duration\":"+fixed(l.durationUs,6)+",\"attack\":"+fixed(l.attackUs,6)+",\"release\":"+fixed(l.releaseUs,6)+
           ",\"volume\":"+fixed(l.volumePermille,3);
        if (l.wave==Wave::square) o+=",\"duty\":"+fixed(l.dutyPermille,3);
        if (l.vibratoMilliHz>0) o+=",\"vibrato\":["+fixed(l.vibratoMilliHz,3)+","+fixed(l.vibratoPermille,3)+"]";
        if (l.lowpassHz>0) o+=",\"lowpass\":"+detail::n(l.lowpassHz);
        if (l.delayUs>0) o+=",\"delay\":"+fixed(l.delayUs,6);
        o+="}";
    }
    return o+"]";
}

inline std::string json(const Medium& m) {
    using detail::n;
    return "{\"kind\":\""+std::string(name(m.kind))+"\",\"soundMmps\":"+n(m.soundMmps)+",\"densityGm3\":"+n(m.densityGm3)+
           ",\"molarMilli\":"+n(m.molarMilli)+",\"gammaPermille\":"+n(m.gammaPermille)+",\"impedance\":"+n(m.impedance)+
           ",\"levelTenthsDb\":"+n(m.levelTenths)+",\"absorptionPermille\":"+n(m.absorptionPermille)+
           ",\"airCutoffHz\":"+n(airCutoff(m))+"}";
}

inline std::string json(const Kit& k) {
    using detail::n;
    std::string o="{\"niche\":\""+std::string(bodyplan::name(k.niche))+"\",\"organ\":\""+name(k.organ)+"\""+
        ",\"medium\":\""+name(k.medium.kind)+"\",\"silent\":"+(k.silent ? "true" : "false");
    if (k.silent) o+=",\"reason\":\""+k.reason+"\"";
    o+=",\"fundamentalMilliHz\":"+n(k.fundamentalMilliHz)+",\"formantsMilliHz\":[";
    for (std::size_t i=0;i<k.formantsMilliHz.size();++i) o+=(i ? "," : "")+n(k.formantsMilliHz[i]);
    o+="],\"stepMilliHz\":"+n(k.stepMilliHz)+",\"flapMilliHz\":"+n(k.flapMilliHz)+",\"sounds\":[";
    for (std::size_t i=0;i<k.sounds.size();++i) {
        const auto& s=k.sounds[i];
        if (i) o+=",";
        o+="{\"name\":\""+s.name+"\",\"levelTenthsDb\":"+n(s.levelTenths)+",\"rangeMm\":"+n(s.rangeMm)+
           ",\"minDistanceMm\":"+n(s.minDistanceMm)+",\"repeatMilliHz\":"+n(s.repeatMilliHz)+
           ",\"loop\":"+(s.loop ? "true" : "false")+",\"pitch\":["+n(s.pitchLo)+","+n(s.pitchHi)+"]"+
           ",\"synth\":"+synth(s.layers)+"}";
    }
    return o+"]}";
}

// An `audio.json` fragment for AIVERSE: a "spatial" section for the medium the
// listener stands in (the planet's air, else its sea) and one sound per animal
// and sound, named "genesis.<niche>.<sound>". World units are metres.
inline std::string bank(const std::vector<Kit>& kits,const Atmosphere& a) {
    using detail::fixed;
    Medium ear=air(a);
    if (ear.kind==Kind::none) ear=water(a);
    std::string o="{\"spatial\":{";
    if (ear.kind!=Kind::none)
        o+="\"speedOfSound\":"+fixed(ear.soundMmps,3)+",\"doppler\":1,\"airAbsorption\":"+
           (ear.kind==Kind::air ? detail::n(airCutoff(ear)) : std::string("false"));
    o+="},\"sounds\":{";
    bool first=true;
    for (const auto& k:kits) for (const auto& s:k.sounds) {
        if (!first) o+=",";
        first=false;
        // The listener hears sea animals only if it is in the sea too: keep them but say so by the range.
        const bool heard=k.medium.kind==ear.kind;
        const I maxMm=heard ? std::max<I>(s.rangeMm,s.minDistanceMm+100) : s.minDistanceMm+100;
        o+="\"genesis."+std::string(bodyplan::name(k.niche))+"."+s.name+"\":{\"synth\":"+synth(s.layers)+
           ",\"bus\":\"sfx\",\"pitch\":["+fixed(s.pitchLo,3)+","+fixed(s.pitchHi,3)+"]"+
           ",\"minDistance\":"+fixed(s.minDistanceMm,3)+",\"maxDistance\":"+fixed(maxMm,3)+
           ",\"air\":"+fixed(s.airPermille,3)+",\"maxInstances\":"+(s.repeatMilliHz||s.loop ? "8" : "4")+
           (s.loop ? ",\"loop\":true" : "")+"}";
    }
    return o+"}}";
}

} // namespace aiverse::genesis::voice
