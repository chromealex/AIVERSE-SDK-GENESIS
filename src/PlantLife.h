#pragma once
// GENESIS plant life: wind, growth and seasons of the planet's plant plans, for games.
//
// PlantPlan.h decides what the vegetation looks like; this header makes it move and change
// with time, cheaply enough for every instanced tree and tuft of a game world:
//
//   air       wind near the ground from the planet: speed, gusts, direction, and the load
//             density x speed^2 that bends plants (thin air bends them less at the same speed);
//             sea plants follow the swell instead
//   sway      per plan: natural frequency (tall trunks slow, grass fast, stiff succulents
//             barely move), steady lean downwind, swing and gust amplitude, leaf flutter.
//             bend() gives a rotation for one instance at one moment: travelling gust fronts
//             reach neighbours one after another, so a stand moves as a field, not in unison
//   growth    days to maturity from the plan's height and the planet's productivity and
//             growing season, a life span, and the size of an instance at an age; a stand
//             renews itself (a dead tree becomes a seedling on the same spot)
//   seasons   per biome month (Biome.h): leaf-out, autumn colour and leaf fall of deciduous
//             trees (winter cold or dry season), straw of dormant grass, blossom at the start of
//             the growing season, snow on the ground and on crowns from a monthly snow pack
//
// Everything is integer arithmetic (angles in milliradians, times in milliseconds or days),
// so both numeric modes give the same numbers. A renderer turns them into node rotations,
// instance scale and tint: no per-vertex work is needed.
#include "Biome.h"
#include "PlantPlan.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <string>

namespace aiverse::genesis::plantlife {
using I=bodyplan::I;
using bodyplan::Environment;
using bodyplan::isqrt;
using bodyplan::sqrtP;
using bodyplan::mul;
using bodyplan::divp;
using plantplan::Plan;
using plantplan::Layer;
using plantplan::Habit;
using plantplan::Stem;
using plantplan::Leaf;
inline constexpr int months=biome::months;

// ---- air ---------------------------------------------------------------------
struct Air {
    I speedMms=3500;            // mean wind near the canopy
    I gustPermille=400;         // gusts above the mean
    I gustPeriodMs=7000;        // time between gust fronts at one place
    I loadPermille=1000;        // density x speed^2, Earth 1000
    I densityPermille=1000;     // air density, Earth sea level 1000
    I directionTenths=900;      // azimuth the wind blows toward, from north clockwise
    I swellMms=300;             // orbital speed of the swell near a kelp bed
    I swellPeriodMs=9000;
};

// Earth's surface wind: about 3.5 m/s at canopy height, gusts of +40 %. The load is the one
// the plant plans were priced for (PlantPlan.h factors: density x wind^2), so the trees of a
// windy planet are as stocky as that load asks and bend by it; the speed is what moves a gust
// front across a stand: speed = 3.5 m/s x sqrt(load / density).
inline Air air(const Environment& e) {
    const auto f=bodyplan::factors(e);
    Air a;
    a.densityPermille=std::clamp<I>(f.density,1,50000);
    a.loadPermille=plantplan::factors(e).wind;
    a.speedMms=std::clamp<I>(mul(3500,sqrtP(divp(a.loadPermille,a.densityPermille))),300,40000);
    // A locked planet blows steadily (fewer gusts). The day length already sets the mean
    // wind (bodyplan::surfaceWind); gusts depend on the flow alone.
    a.gustPermille=e.locked ? 200 : 400;
    a.gustPeriodMs=std::clamp<I>(7000*3500/std::max<I>(a.speedMms,1),2500,20000);
    // Prevailing westerlies on Earth-like spinners blow toward the east (azimuth 90 deg);
    // locked planets blow from the day side outward, which the scene places to the south.
    a.directionTenths=e.locked ? 0 : 900;
    // The swell grows with the wind over the open sea, gently.
    a.swellMms=std::clamp<I>(mul(300,sqrtP(std::clamp<I>(a.loadPermille,10,20000))),60,1500);
    return a;
}

// The planet's air while the weather blows: speed (mm/s) and the direction the wind comes FROM
// (tenths of a degree from north, Weather.h Now). The load follows density x speed^2.
inline Air blowing(Air a,I speedMms,I fromTenths) {
    a.speedMms=std::clamp<I>(speedMms,100,60000);
    a.loadPermille=std::clamp<I>(mul(a.densityPermille,a.speedMms*a.speedMms/(3500*3500/1000)),0,60000);
    a.gustPeriodMs=std::clamp<I>(7000*3500/a.speedMms,2500,20000);
    a.directionTenths=((fromTenths+1800)%3600+3600)%3600;
    return a;
}

// ---- sway --------------------------------------------------------------------
struct Sway {
    I frequencyMilliHz=300;     // natural frequency of the whole plant
    I leanMrad=0;               // steady bend downwind at the mean wind
    I swingMrad=0;              // oscillation around the lean
    I gustMrad=0;               // extra bend at the peak of a gust
    I flutterMrad=0;            // leaves or blades on top of the bend (crown node)
    I flutterMilliHz=0;
    bool water=false;           // moved by the swell, not the air
};

namespace detail {
// Base swing at Earth's wind for each growth form (mrad): grass and fronds move most,
// trunks a little, swollen succulent columns hardly at all.
inline I baseSwing(const Plan& p) {
    switch (p.habit) {
        case Habit::branched: return p.stem==Stem::woody ? 22 : 60;
        case Habit::columnar: return p.stem==Stem::succulent ? 4 : 55;   // cactus / palm-like frond tree
        case Habit::rosette: return p.stem==Stem::succulent ? 3 : 45;
        case Habit::tuft: return 200;
        case Habit::cushion: return 6;
        case Habit::frond: return 300;
    }
    return 20;
}
inline I baseFrequency(const Plan& p) {
    const I H=std::max<I>(p.heightMm,10);
    switch (p.stem) {
        case Stem::woody: return std::clamp<I>(mul(350,sqrtP(20000*1000/H)),120,2500);
        case Stem::succulent: return std::clamp<I>(mul(650,sqrtP(10000*1000/H)),300,4000);
        case Stem::herbaceous: return std::clamp<I>(mul(1800,sqrtP(300*1000/H)),700,4000);
        case Stem::flexible: return 0;   // follows the swell
    }
    return 300;
}
}

inline Sway sway(const Plan& p,const Air& a) {
    Sway s;
    if (!p.viable) return s;
    s.water=p.layer==Layer::aquatic;
    I swing=detail::baseSwing(p);
    if (p.stem==Stem::woody) {
        // Slender trunks bend more: height over diameter against a typical tree's 45.
        const I slender=p.heightMm*1000/std::max<I>(p.stemMm,1);
        swing=mul(swing,std::clamp<I>(sqrtP(slender*1000/45000),500,2000));
    }
    if (s.water) {
        // Fronds lean with the orbit of the swell; the load is water's, steady in kind.
        swing=mul(swing,std::clamp<I>(a.swellMms*1000/300,300,3000));
        s.frequencyMilliHz=std::clamp<I>(1000000/std::max<I>(a.swellPeriodMs,1),40,1000);
        s.swingMrad=std::clamp<I>(swing,0,900);
        s.leanMrad=s.swingMrad/5;
        s.gustMrad=s.swingMrad/3;
        return s;
    }
    // Bending under a drag load: angle grows as the load (small angles), damped by the
    // plant shedding load as it streamlines (Vogel exponent), so here as load^0.6.
    const I load=std::clamp<I>(a.loadPermille,0,60000);
    const I response=load<=0 ? 0 : mul(sqrtP(load),std::clamp<I>(sqrtP(sqrtP(sqrtP(load))),100,4000));   // load^0.5 * load^0.125
    swing=mul(swing,response);
    s.frequencyMilliHz=detail::baseFrequency(p);
    s.swingMrad=std::clamp<I>(swing,0,700);
    s.leanMrad=std::clamp<I>(s.swingMrad*6/10,0,600);
    s.gustMrad=std::clamp<I>(mul(s.swingMrad,1000+a.gustPermille*2),0,900);
    // Leaf flutter: broad leaves and blades tremble; needles, spines and scales hardly.
    I flutter=0;
    switch (p.leaf) {
        case Leaf::broad: flutter=35; break;
        case Leaf::frond: flutter=40; break;
        case Leaf::blade: flutter=60; break;
        case Leaf::needle: flutter=8; break;
        case Leaf::fleshy: case Leaf::trap: case Leaf::pitcher: flutter=6; break;
        case Leaf::spine: case Leaf::scale: flutter=0; break;
    }
    s.flutterMrad=std::clamp<I>(mul(flutter,response),0,300);
    s.flutterMilliHz=flutter>0 ? std::clamp<I>(s.frequencyMilliHz*6,1500,6000) : 0;
    return s;
}

// A bend now: rotation of the plant about its base, split into downwind (about the axis
// across the wind) and crosswind parts, plus the crown's flutter on top.
struct Bend { I downMrad=0, crossMrad=0, flutterMrad=0; };

namespace detail {
// sin of a phase given in millionths of a turn, x 1e6.
inline I sinTurn(I microTurns) {
    const I m=((microTurns%1000000)+1000000)%1000000;
    return biome::sinT(m*3600/1000000);
}
inline std::uint64_t mixBits(std::uint64_t x) {
    x^=x>>33; x*=0xff51afd7ed558ccdULL; x^=x>>33; x*=0xc4ceb9fe1a85ec53ULL; x^=x>>33;
    return x;
}
}

// timeMs: world clock; xMm, zMm: the plant's place (x east, z south, as the scenes use);
// seed: per instance. A gust front sweeps downwind at the wind speed; between fronts the
// plant swings at its own frequency with a phase of its own.
inline Bend bend(const Sway& s,const Air& a,I timeMs,I xMm,I zMm,std::uint64_t seed) {
    Bend b;
    if (s.swingMrad==0 && s.leanMrad==0) return b;
    // Downwind distance of the plant (direction azimuth: 0 north = -z, 900 east = +x).
    const I dirS=biome::sinT(a.directionTenths), dirC=biome::cosT(a.directionTenths);
    const I along=(xMm*dirS-zMm*dirC)/biome::unit;
    const I speed=s.water ? std::max<I>(a.swellMms,1) : std::max<I>(a.speedMms,1);
    const I period=s.water ? std::max<I>(a.swellPeriodMs,1) : std::max<I>(a.gustPeriodMs,1);
    // Phase of the gust train here: fronts arrive later further downwind.
    const I arrive=timeMs-along*1000/speed;
    const I gustTurn=(arrive%period+period)%period*1000000/period;
    // A front is a short, sharp rise and a slower fall: sin^2 over the first third of the cycle.
    I gust=0;
    if (gustTurn<333333) { const I v=detail::sinTurn(gustTurn*3/2); gust=v*v/biome::unit; }
    const I own=I(detail::mixBits(seed)%1000000);
    const I f=std::max<I>(s.frequencyMilliHz,1);
    const I swingTurn=(timeMs%1000000)*f+own;   // ms * mHz = millionths of a turn
    const I swing=detail::sinTurn(swingTurn);
    const I cross=detail::sinTurn(swingTurn*7/10+own/3+250000);
    b.downMrad=s.leanMrad+s.swingMrad*swing/biome::unit+s.gustMrad*gust/biome::unit;
    b.crossMrad=s.swingMrad*cross/biome::unit*4/10;
    if (s.flutterMrad>0) {
        const I ft=(timeMs%1000000)*std::max<I>(s.flutterMilliHz,1)+own*3;
        // Leaves tremble harder in a gust.
        b.flutterMrad=s.flutterMrad*detail::sinTurn(ft)/biome::unit*(1000+gust*1000/biome::unit)/1000;
    }
    return b;
}

// ---- growth ------------------------------------------------------------------
struct Growth {
    I matureDays=365;           // seedling to full plan size
    I lifeDays=3650;            // then it dies and a seedling takes the spot
    I seedlingPermille=60;      // size of a new plant against the plan
};

// Height growth per good year on Earth: a tree half a metre, a bush a quarter, grass a few
// decimetres in one season, kelp tens of metres. Productivity and the growing season of the
// planet scale it; gravity is already in the plan heights.
inline Growth growth(const Plan& p,const Environment& e) {
    Growth g;
    const auto f=plantplan::factors(e);
    I rate=0;   // mm per year at Earth's productivity, full season
    switch (p.layer) {
        case Layer::canopy: rate=p.stem==Stem::succulent ? 120 : 500; break;   // saguaro: ~1 m in 8 years
        case Layer::shrub: rate=p.stem==Stem::succulent ? 60 : 250; break;
        case Layer::ground: rate=p.stem==Stem::succulent ? 40 : p.habit==Habit::cushion ? 5 : 600; break;
        case Layer::aquatic: rate=30000; break;
    }
    const I pace=std::clamp<I>(mul(sqrtP(std::clamp<I>(f.productivity,1,4000)),std::max<I>(f.season,50)),20,3000);
    rate=std::max<I>(mul(rate,pace),1);
    g.matureDays=std::clamp<I>(std::max<I>(p.heightMm,1)*365/rate,20,365*400);
    // Herbs live a few seasons, woody plants several times their growth period, kelp a year or two.
    const I k=p.layer==Layer::aquatic ? 2 : p.stem==Stem::woody ? 4 : p.stem==Stem::succulent ? 5 : 3;
    g.lifeDays=std::max<I>(g.matureDays*k,p.layer==Layer::ground || p.layer==Layer::aquatic ? 365 : 3*365);
    g.seedlingPermille=p.layer==Layer::canopy || p.layer==Layer::shrub ? 40 : 150;
    return g;
}

// Size against the plan at an age: fast early, slowing to the full size (ease-out),
// then a slow last decline of the crown is not modelled.
inline I sizePermille(const Growth& g,I ageDays) {
    const I t=std::clamp<I>(ageDays*1000/std::max<I>(g.matureDays,1),0,1000);
    const I left=1000-t;
    return g.seedlingPermille+(1000-g.seedlingPermille)*(1000-left*left/1000)/1000;
}

// Age of an instance at a world day: stands are uneven-aged, each plant at its own offset,
// and a plant past its life span starts over as a seedling at the same spot.
inline I ageDays(const Growth& g,std::uint64_t seed,I worldDays) {
    const I life=std::max<I>(g.lifeDays,1);
    const I offset=I(detail::mixBits(seed^0x67726f77ULL)%std::uint64_t(life));
    return ((worldDays+offset)%life+life)%life;
}
// Generation number of the plant on a spot (changes when it is replaced).
inline I generation(const Growth& g,std::uint64_t seed,I worldDays) {
    const I life=std::max<I>(g.lifeDays,1);
    const I offset=I(detail::mixBits(seed^0x67726f77ULL)%std::uint64_t(life));
    const I t=worldDays+offset;
    return t>=0 ? t/life : -((-t+life-1)/life);
}

// ---- biomass -----------------------------------------------------------------
// A stand from its ecosystem's plant biomass (Ecology.h: a cell's vegetation against its balance,
// permille). The volume that stands is count x size^3, so the drawn plants add up to the biomass:
// grazing or fire takes half of the loss (in ratio) as missing plants and half as smaller ones; above the
// balance no more plants fit and the same ones grow larger, up to the plants' own capacity.
struct Stand {
    I countPermille=1000;       // share of the planted places still taken
    I sizePermille=1000;        // plant size against the plan
};
inline constexpr I standMaxBiomass=1667;   // the full capacity: 1 / the balanced share (Ecology.h kV0)
inline constexpr I standMaxSize=1186;      // its cube root: the largest size a stand reaches
inline Stand stand(I biomassPermille) {
    const I b=std::clamp<I>(biomassPermille,0,standMaxBiomass);
    Stand s;
    s.countPermille=std::min<I>(sqrtP(b),1000);
    s.sizePermille=b<=0 ? 0 : std::min<I>(bodyplan::cbrtP(b*1000/std::max<I>(s.countPermille,1)),standMaxSize);
    return s;
}

// ---- seasons -----------------------------------------------------------------
// A biome's year for plants, month by month.
struct Calendar {
    std::array<I,months> snowMm{};      // snow pack, water equivalent, at mid month
    std::array<I,months> snowPermille{};// ground snow cover
    std::array<I,months> fallingSnow{}; // snowfall this month (permille, drives snow on crowns)
    std::array<I,months> iceMm{};       // ice on still fresh water, at mid month
    std::array<I,months> favour{};      // 0..1000: warm and wet enough to grow
    bool winter=false;                  // a cold season stops growth
    bool dry=false;                     // a dry season stops growth
    bool aseasonal=true;                // growth all year
    int onset=0;                        // month the growing season starts
    int peak=0;                         // month of the most growth
};

inline Calendar calendar(const biome::Biome& b) {
    Calendar c;
    I best=-1, coldest=b.tempMilliC[0];
    for (int m=0;m<months;++m) {
        const I T=b.tempMilliC[std::size_t(m)], G=b.growth[std::size_t(m)];
        coldest=std::min(coldest,T);
        // Warm: no growth below 2 C, full by 8 C. Wet: the month's growth against the mean.
        const I warm=std::clamp<I>((T-2000)*1000/6000,0,1000);
        const I wet=std::clamp<I>((G-150)*1000/450,0,1000);
        c.favour[std::size_t(m)]=warm*wet/1000;
        if (G>best) { best=G; c.peak=m; }
    }
    // Snow pack over two years so that December's pack carries into January.
    I pack=0;
    for (int pass=0;pass<2;++pass) for (int m=0;m<months;++m) {
        const I T=b.tempMilliC[std::size_t(m)], rain=b.rainMm[std::size_t(m)];
        I fall=0;
        if (T<1000) fall=rain*std::clamp<I>((1000-T)*1000/3000,0,1000)/1000;   // all snow below -2 C
        pack+=fall;
        // Degree-day melt: about 4 mm per degree-day above 0 C, 120 mm per degree-month.
        if (T>0) pack=std::max<I>(pack-T*120/1000,0);
        pack=std::min<I>(pack,3000);
        if (pass==1) {
            c.snowMm[std::size_t(m)]=pack;
            c.snowPermille[std::size_t(m)]=std::clamp<I>(pack*1000/40,0,1000);    // 40 mm water covers the ground
            c.fallingSnow[std::size_t(m)]=std::clamp<I>(fall*1000/25,0,1000);
        }
    }
    // Ice on still water, two years in the same way. It thickens with the root of the frost it has
    // seen (Stefan): 20 mm per root degree-day, between clear ice (~27) and ice under deep snow (~14);
    // it melts about 6 mm per degree-day. Months of 30 days, as the snow above.
    I sheet=0;
    for (int pass=0;pass<2;++pass) for (int m=0;m<months;++m) {
        const I T=b.tempMilliC[std::size_t(m)];
        if (T<0) sheet=std::min<I>(bodyplan::isqrt(sheet*sheet+std::min<I>(-T,100000)*12),3000);
        else sheet=std::max<I>(sheet-T*180/1000,0);
        if (pass==1) c.iceMm[std::size_t(m)]=sheet;
    }
    I lo=1000, hi=0;
    for (I v:c.favour) { lo=std::min(lo,v); hi=std::max(hi,v); }
    c.aseasonal=lo>=700;
    c.winter=!c.aseasonal && coldest<2000 && hi>=300;
    c.dry=!c.aseasonal && !c.winter && hi>=300 && lo<400;   // a real dry season, not a dip
    // Onset: the month the favour rises across half its range after the longest poor stretch.
    const I mid=(lo+hi)/2;
    c.onset=c.peak;
    for (int m=0;m<months;++m) {
        const I a=c.favour[std::size_t((m+months-1)%months)], v=c.favour[std::size_t(m)];
        if (a<mid && v>=mid) { c.onset=m; break; }
    }
    return c;
}

// Does this plan drop its leaves for the poor season?
inline bool deciduous(const Plan& p,const Calendar& c) {
    if (!p.viable || c.aseasonal) return false;
    if (p.layer!=Layer::canopy && p.layer!=Layer::shrub) return false;
    if (p.leaf!=Leaf::broad) return false;   // needles, spines, fleshy and scale leaves stay
    return c.winter || c.dry;
}
// Do its leaves turn to straw (herbs and grass) when growth stops?
inline bool dies_back(const Plan& p,const Calendar& c) {
    if (!p.viable || c.aseasonal) return false;
    return p.layer==Layer::ground && p.stem==Stem::herbaceous && p.habit!=Habit::cushion;
}
// Does it show flowers? Wind-pollinated grass, needles, fronds and scales do not.
inline bool flowers(const Plan& p) {
    if (!p.viable) return false;
    switch (p.leaf) {
        case Leaf::broad: case Leaf::fleshy: case Leaf::trap: case Leaf::pitcher: case Leaf::spine: return true;
        default: return false;
    }
}

// The look of one plan at a moment of the year.
struct Phase {
    I leafPermille=1000;        // foliage carried, against full (crown scale or density)
    I greenPermille=1000;       // 1000: summer colour; 0: full autumn colour (deciduous) or straw (herbs)
    I bloomPermille=0;          // flowers open
    I snowPermille=0;           // snow cover on the ground
    I iceMm=0;                  // ice on still fresh water
    I crownSnowPermille=0;      // snow held on the crown
    std::array<I,3> color{};    // foliage colour now (linear, thousandths), before bloom and snow
    std::array<I,3> bloomColor{};
    bool deciduous=false, diesBack=false;
};

namespace detail {
inline I lerpMonth(const std::array<I,months>& v,int m0,int m1,I frac) {
    return v[std::size_t(m0)]+(v[std::size_t(m1)]-v[std::size_t(m0)])*frac/1000;
}
inline std::array<I,3> mixRgb(const std::array<I,3>& a,const std::array<I,3>& b,I t) {
    t=std::clamp<I>(t,0,1000);
    return {a[0]+(b[0]-a[0])*t/1000,a[1]+(b[1]-a[1])*t/1000,a[2]+(b[2]-a[2])*t/1000};
}
// Months between two month positions (thousandths), wrapped to -6000..6000.
inline I monthDelta(I a,I b) {
    I d=((a-b)%(months*1000)+months*1000)%(months*1000);
    if (d>months*500) d-=months*1000;
    return d;
}
}

// yearPermille as in biome::moment: 0 = northern spring equinox.
inline Phase phase(const Plan& p,const Calendar& c,I yearPermille) {
    Phase ph;
    ph.deciduous=deciduous(p,c);
    ph.diesBack=dies_back(p,c);
    ph.color=p.leafColor;
    ph.bloomColor=p.accent;
    const I y=((yearPermille%1000)+1000)%1000;
    const I pos=y*months-500;   // thousandths of a month from the first month centre
    const int m0=int(((pos<0 ? pos-999 : pos)/1000+months)%months);
    const I frac=((pos%1000)+1000)%1000;
    const int m1=(m0+1)%months;
    const I fav=detail::lerpMonth(c.favour,m0,m1,frac);
    // Rising (spring) or falling (autumn) favour decides fresh green or autumn colour.
    const I next=c.favour[std::size_t(m1)], prev=c.favour[std::size_t(m0)];
    ph.snowPermille=detail::lerpMonth(c.snowPermille,m0,m1,frac);
    ph.iceMm=detail::lerpMonth(c.iceMm,m0,m1,frac);
    if (ph.deciduous) {
        // Leaves follow the favour with a lag: on above 0.25, full above 0.6.
        ph.leafPermille=std::clamp<I>((fav-250)*1000/350,0,1000);
        if (next<prev) {
            // Autumn: colour turns before the leaves go.
            ph.greenPermille=std::clamp<I>((fav-400)*1000/400,0,1000);
        } else ph.greenPermille=1000;
        // The antenna and core pigments break down first; the accessory pigment stays
        // (carotenoid yellow under the Sun) and cold nights add a screening pigment
        // (anthocyanin red). Both come from the star's light (Pigment.h), so autumn
        // differs between planets as the green does.
        const I chill=c.winter ? 850 : 300;
        const std::array<I,3> autumn=detail::mixRgb(p.autumnColor,p.chillColor,chill);
        ph.color=detail::mixRgb(p.leafColor,autumn,1000-ph.greenPermille);
    } else if (ph.diesBack) {
        ph.greenPermille=std::clamp<I>((fav-150)*1000/400,0,1000);
        ph.color=detail::mixRgb(p.leafColor,{560,500,300},1000-ph.greenPermille);
    } else if (!c.aseasonal && p.layer!=Layer::aquatic) {
        // Evergreens darken a little in the cold season.
        ph.greenPermille=std::clamp<I>(700+fav*300/1000,700,1000);
        ph.color=detail::mixRgb({p.leafColor[0]*75/100,p.leafColor[1]*75/100,p.leafColor[2]*75/100},p.leafColor,
                                (ph.greenPermille-700)*1000/300);
    }
    if (flowers(p)) {
        // Trees open with the season, herbs a month later; the aseasonal tropics flower
        // at the growth peak, more sparsely.
        I centre=(c.aseasonal ? c.peak : c.onset)*1000+500;
        if (p.layer==Layer::ground) centre+=1000;
        if (ph.deciduous) centre+=300;   // after leaf-out starts
        const I d=std::llabs(detail::monthDelta(y*months,centre));
        const I width=900;
        const I peak=c.aseasonal ? 500 : 1000;
        ph.bloomPermille=d>=width ? 0 : peak*(width-d)/width;
    }
    // Snow on crowns: needles and evergreen broad crowns hold it, bare twigs little.
    if (p.layer==Layer::canopy || p.layer==Layer::shrub) {
        const I hold=p.leaf==Leaf::needle ? 900 : ph.deciduous ? 250 : p.leaf==Leaf::spine ? 150 : 550;
        const I falling=detail::lerpMonth(c.fallingSnow,m0,m1,frac);
        I crown=std::min(ph.snowPermille,std::max<I>(falling,ph.snowPermille*6/10))*hold/1000;
        // Fresh leaves come out after the last snow: a leafing deciduous crown sheds it.
        if (ph.deciduous) crown=crown*(1000-ph.leafPermille)/1000;
        ph.crownSnowPermille=std::clamp<I>(crown,0,1000);
    } else if (p.layer==Layer::ground) {
        // Low plants are buried as the pack deepens.
        ph.crownSnowPermille=ph.snowPermille;
    }
    return ph;
}

// Phase for a moment in a biome of an atlas.
inline Phase phase(const Plan& p,const biome::Biome& b,I yearPermille) { return phase(p,calendar(b),yearPermille); }

// ---- report ------------------------------------------------------------------
inline std::string json(const Plan& p,const Air& a,const Calendar& c,const Environment& e) {
    const auto s=sway(p,a);
    const auto g=growth(p,e);
    auto n=[](I v){ return std::to_string(v); };
    std::string out="{\"layer\":\""+std::string(plantplan::name(p.layer))+"\",\"viable\":"+(p.viable ? "true" : "false")+
        ",\"sway\":{\"frequencyMilliHz\":"+n(s.frequencyMilliHz)+",\"leanMrad\":"+n(s.leanMrad)+",\"swingMrad\":"+n(s.swingMrad)+
        ",\"gustMrad\":"+n(s.gustMrad)+",\"flutterMrad\":"+n(s.flutterMrad)+",\"flutterMilliHz\":"+n(s.flutterMilliHz)+
        ",\"water\":"+(s.water ? "true" : "false")+"},\"growth\":{\"matureDays\":"+n(g.matureDays)+",\"lifeDays\":"+n(g.lifeDays)+
        ",\"seedlingPermille\":"+n(g.seedlingPermille)+"},\"deciduous\":"+(deciduous(p,c) ? "true" : "false")+
        ",\"diesBack\":"+(dies_back(p,c) ? "true" : "false")+",\"flowers\":"+(flowers(p) ? "true" : "false")+",\"months\":[";
    for (int m=0;m<months;++m) {
        const auto ph=phase(p,c,(I(m)*1000+500)/months);
        if (m) out+=",";
        out+="{\"leaf\":"+n(ph.leafPermille)+",\"green\":"+n(ph.greenPermille)+",\"bloom\":"+n(ph.bloomPermille)+
             ",\"snow\":"+n(ph.snowPermille)+",\"crownSnow\":"+n(ph.crownSnowPermille)+"}";
    }
    return out+"]}";
}

} // namespace aiverse::genesis::plantlife
