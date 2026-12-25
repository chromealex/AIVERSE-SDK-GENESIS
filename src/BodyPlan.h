#pragma once
// GENESIS body plans: the planet decides what its animals look like.
//
// Every planet parameter enters a small physical cost model, and the body plan
// of each ecological niche is the cheapest one on that planet. Nothing is
// keyed by a preset name: Earth-like animals appear because Earth's numbers
// make them the cheapest, and every other planet gets the plans its own
// numbers make cheapest.
//
//   gravity      square-cube load on legs and on an exoskeleton, flight power
//   air          density (pressure, temperature, mean molar mass of the gas)
//                for flight, O2 partial pressure for tracheal size limits and
//                aerobic body size
//   wind         surface wind from the convective velocity scale (flux /
//                density)^1/3, stronger on fast rotators (day length), and
//                the day-night flow of a locked planet
//   temperature  endotherm vs ectotherm, insulation, overheating, stockiness
//   winter       the coldest month (mean minus the annual swing): frozen
//                months cost heat and food, ectotherms go dormant, endotherms
//                store fat, small bodies hibernate, burrows shelter
//   depth        water pressure above a swimmer: gas bladders and shells cost
//                more at depth, soft and gelatinous bodies do not
//   light        eye size, productivity (body size, antlers), red spectrum
//   radiation    dose behind the magnetic field: protective covers, pigment
//   CO2          plant growth, so productivity
//   ocean, rain  land area (island dwarfism), productivity, swimmer size
//   locked       life in the day-side ring the planet allows (lockedSite),
//                strong day-night winds against flight
//   shore        land to haul out on, for air-breathing flippered swimmers
//
// Continuous traits (sizes, proportions, eyes, colour) move smoothly with
// each parameter. Discrete traits (skeleton, leg and wing pairs, warm blood,
// cover) switch where the costs of two alternatives cross, so they change
// only when a parameter moves far enough to make another plan cheaper.
// Every alternative and its cost is reported in `options`.
//
// Integer arithmetic only (permille ratios, millimetres, milligrams), so a
// plan is identical in both numeric modes. The plan renders as a
// `morphospace/1` trait vector; an individual's ecosystem genome varies it
// (Genome.h genes, value 128 is the plan itself).
#include "Pigment.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <stdexcept>
#include <string>
#include <vector>

namespace aiverse::genesis::bodyplan {
using I=std::int64_t;

// Planet parameters, in the units of the `world` request.
struct Environment {
    I gravity_mg=1000;          // 1/1000 g
    I pressure_Pa=101325;
    I oxygen_permille=210;      // dry O2 fraction
    I temperature_C=15;
    I light_permille=1000;      // stellar flux, Earth 1000
    I red_permille=500;         // red share of the spectrum, Sun 500
    I radiation_permille=1000;  // surface dose before shielding, Earth 1000
    I magnetic_permille=1000;   // field strength, Earth 1000
    I ocean_permille=710;
    I rain_mm=900;
    I locked=0;                 // 1: tidally locked, life in the best day-side ring
    I carbon_ppm=420;           // CO2 feeds the plants that feed the grazers
    I nitrogen_permille=780;    // dry N2 fraction: what soil microbes can fix (PlantPlan.h)
    I edge_nm=750;              // longest wavelength photosynthesis uses (Pigment.h): 750 oxygenic, up to 1100
    I molar_mg=28968;           // mean molar mass of the dry air, mg/mol (Earth 28 968, CO2 44 010, H2 2 016)
    I day_hours=24;             // solar day; sets the rotation part of the surface wind
    I swing_C=0;                // half the annual range of monthly means: winter = temperature - swing
    I wind_permille=0;          // surface wind speed, Earth 1000; 0 derives it from flux, density, day and lock
    I depth_kPa=0;              // water pressure above a swimmer (Depths.h zones); 0 at the surface
};

enum class Niche { grazer, predator, flyer, crawler, swimmer };
inline constexpr std::array<Niche,5> niches{Niche::grazer,Niche::predator,Niche::flyer,
                                            Niche::crawler,Niche::swimmer};
// hydro: a soft body held by water pressure (arms, bells), only in the sea.
enum class Skeleton { endo, exo, hydro };
enum class Thermo { endotherm, ectotherm };
// plates: overlapping armour bands, flexible where a shell is rigid.
enum class Cover { fur, feathers, scales, skin, chitin, shell, plates };
// Body form. legged: walks or flies on legs and wings, or swims with fins;
// limbless: crawls by waves of the body; radial: a drifting bell with a ring
// of tentacles; tentacled: a soft mantle with a ring of arms; gliding: climbs
// on four legs and glides on skin membranes along the flanks; burrowing: a
// legged walker with short digging forelimbs that shelters underground;
// flippered: an air-breathing swimmer whose limbs are paddles and that hauls
// out on shore. New forms are appended, so older indices keep their meaning.
enum class Form { legged, limbless, radial, tentacled, gliding, burrowing, flippered };
inline constexpr int formCount=7;

inline const char* name(Niche n) {
    switch (n) {
        case Niche::grazer: return "grazer";
        case Niche::predator: return "predator";
        case Niche::flyer: return "flyer";
        case Niche::crawler: return "crawler";
        case Niche::swimmer: return "swimmer";
    }
    return "grazer";
}
inline Niche niche(const std::string& s) {
    for (auto n:niches) if (s==name(n)) return n;
    throw std::invalid_argument("Expected niche grazer, predator, flyer, crawler or swimmer");
}
inline const char* name(Skeleton s) { return s==Skeleton::endo ? "endo" : s==Skeleton::exo ? "exo" : "hydro"; }
inline const char* name(Form f) {
    switch (f) {
        case Form::legged: return "legged";
        case Form::limbless: return "limbless";
        case Form::radial: return "radial";
        case Form::tentacled: return "tentacled";
        case Form::gliding: return "gliding";
        case Form::burrowing: return "burrowing";
        case Form::flippered: return "flippered";
    }
    return "legged";
}
inline const char* name(Thermo t) { return t==Thermo::endotherm ? "endotherm" : "ectotherm"; }
inline const char* name(Cover c) {
    switch (c) {
        case Cover::fur: return "fur";
        case Cover::feathers: return "feathers";
        case Cover::scales: return "scales";
        case Cover::skin: return "skin";
        case Cover::chitin: return "chitin";
        case Cover::shell: return "shell";
        case Cover::plates: return "plates";
    }
    return "skin";
}

// ---- integer helpers (permille: 1000 is 1) ---------------------------------
inline I isqrt(I x) {
    if (x<=0) return 0;
    I r=x, y=(r+1)/2;
    while (y<r) { r=y; y=(r+x/r)/2; }
    return r;
}
inline I icbrt(I x) {
    if (x<=0) return 0;
    I lo=0, hi=2000000;
    while (lo<hi) {
        const I m=(lo+hi+1)/2;
        if (m*m*m<=x) lo=m; else hi=m-1;
    }
    return lo;
}
inline I sqrtP(I p) { return isqrt(std::clamp<I>(p,0,1000000000)*1000); }
inline I cbrtP(I p) { return icbrt(std::clamp<I>(p,0,1000000000)*1000000); }
inline I pow15(I p) { return p*sqrtP(p)/1000; }
inline I mul(I a,I p) { return a*p/1000; }       // a times a permille ratio
inline I divp(I a,I p) { return a*1000/std::max<I>(p,1); }

// Tidally locked day side: the ring where life settles, as its mean light in
// permille of an Earth day. Sites run from the terminator (grazing light and
// twilight scatter, 280) to the substellar point (star overhead all the time,
// four Earth-day means, 4000). Life takes the ring where producers fix the
// most: enough light, little heat stress around 15 C, and water that the
// warmth does not evaporate. A hot or bright world pushes it towards the
// terminator, a cold or dim one towards the substellar point, a dry one to
// the cooler, wetter side. Habitat.cpp uses the same ring for the biosphere.
inline I lockedSite(I light_permille,I temperature_C,I ocean_permille,I rain_mm) {
    const I light=std::clamp<I>(light_permille,0,100000);
    const I ocean=std::clamp<I>(ocean_permille,0,1000);
    const I o2=ocean*ocean/1000, o4=o2*o2/1000, o8=o4*o4/1000;
    const I runoff=45+ocean*25/1000+o8*350/1000;
    I best=280, score=0;
    for (I k=0;k<=124;++k) {
        const I site=280+k*30;
        const I irr=light*site/1000;
        const I warmth=irr*1000/(irr+500);
        const I heat=temperature_C*1000+(warmth-667)*36;               // milli C
        const I evaporation=55+warmth*90/1000+std::clamp<I>(heat/30,0,1000)*50/1000;
        const I water=std::min<I>(std::clamp<I>(rain_mm,0,6000)*1000/(6*(runoff+evaporation)),1000);
        const I stress=heat>15000 ? heat-15000 : 15000-heat;
        // Net fixation of a producer cell (Habitat.cpp cellBudget, membrane 1),
        // in millionths: gross yield falls with heat stress, upkeep rises with it.
        const I value=1720*warmth*water/1000*std::max<I>(60000-stress,0)/60000-stress*1000/180;
        if (k==0 || value>score) { score=value; best=site; }
    }
    return best;
}

// Derived planet factors, permille of Earth unless noted.
struct Factors {
    I gravity=1000, density=1000, oxygen=1000, sight=1000, dose=1000;
    I productivity=1000, land=1000, ocean=1000, wind=1000;   // wind: surface wind speed
    I temperature=15;           // degrees C, clamped to -60..60
    I winter=15;                // mean of the coldest month, degrees C
    I depth=0;                  // water pressure above a swimmer, tenths of a MPa (1 km of Earth sea: 100)
};

// Mean molar mass of the air of Earth (mg/mol), the reference of `density`.
inline constexpr I earthMolarMg=28968;
// Surface wind speed, Earth 1000. Convective turbulence carries the absorbed
// flux: its velocity scale is (flux / density)^1/3 (Deardorff), so thin air
// blows harder and thick air barely moves (Venus, Titan: ~1 m/s). Fast
// rotators drive stronger eddies, slow ones weaker, gently, as (24 h /
// day)^1/6. A locked planet's day-night flow runs 1.8 times the convective
// scale instead (1.6 at the 0.7 Earth flux of a typical locked world).
inline I surfaceWind(const Environment& e,I density) {
    if (e.wind_permille>0) return std::clamp<I>(e.wind_permille,100,6000);
    const I flux=std::clamp<I>(e.light_permille,1,5000);
    I w=cbrtP(divp(flux,std::clamp<I>(density,5,100000)));
    if (e.locked) w=mul(w,1800);
    else {
        const I day=std::clamp<I>(e.day_hours<=0 ? 24 : e.day_hours,1,10000);
        w=mul(w,std::clamp<I>(isqrt(cbrtP(24000/day)*1000),700,1400));   // (24/day)^1/6
    }
    return std::clamp<I>(w,100,6000);
}

inline Factors factors(const Environment& e) {
    Factors f;
    f.gravity=std::clamp<I>(e.gravity_mg,100,5000);
    const I T=std::clamp<I>(e.temperature_C,-60,60);
    const I P=std::clamp<I>(e.pressure_Pa,1000,2000000);
    f.temperature=T;
    // Ideal gas: Earth air at 15 C is 1000. A CO2 air is half again as dense at
    // the same pressure, a hydrogen one fourteen times thinner.
    const I molar=std::clamp<I>(e.molar_mg,2000,100000);
    f.density=P*288*1000/(101325*(273+T))*molar/earthMolarMg;
    f.oxygen=P*std::clamp<I>(e.oxygen_permille,0,1000)*1000/(101325*210);
    // A locked world's animals live in the light of its inhabited ring.
    const I flux=std::clamp<I>(e.light_permille,0,5000);
    const I light=e.locked ? mul(flux,lockedSite(flux,T,e.ocean_permille,e.rain_mm)) : flux;
    const I red=std::clamp<I>(e.red_permille,0,1000);
    // Eyes catch less of a red star's light.
    f.sight=std::max<I>(mul(light,1000-std::max<I>(red-500,0)*6/10),10);
    f.dose=mul(std::clamp<I>(e.radiation_permille,0,10000),2000-std::clamp<I>(e.magnetic_permille,0,2000));
    const I water=std::min<I>(isqrt(std::clamp<I>(e.rain_mm,0,10000)*1000000/900),1500);
    const I d=T-20, warm=std::max<I>(1000-d*d*10/36,0)*1000/994;   // zero at -40 and 80 C
    // CO2 fertilisation, about +23 % at 1000 ppm, saturating.
    const I co2=std::clamp<I>(e.carbon_ppm,50,20000);
    const I fert=1000+(std::min<I>(cbrtP(co2*1000/420),1600)-1000)*7/10;
    f.productivity=std::max<I>(mul(mul(mul(light,water),warm),fert),1);
    f.ocean=std::clamp<I>(e.ocean_permille,0,1000);
    f.land=(1000-f.ocean)*1000/290;
    f.wind=surfaceWind(e,f.density);
    f.winter=std::clamp<I>(T-std::clamp<I>(e.swing_C,0,60),-80,60);
    f.depth=std::clamp<I>(e.depth_kPa,0,2000000)/100;
    return f;
}

// ---- the plan ----------------------------------------------------------------
struct Option {
    Skeleton skeleton=Skeleton::endo;
    Thermo thermo=Thermo::endotherm;
    Cover cover=Cover::fur;
    int legPairs=2, wingPairs=0;
    I cost=0;
    Form form=Form::legged;
};

struct Plan {
    Niche niche=Niche::grazer;
    bool viable=true;           // false: the niche cannot exist (flight impossible, no water)
    Skeleton skeleton=Skeleton::endo;
    Thermo thermo=Thermo::endotherm;
    Cover cover=Cover::fur;
    Form form=Form::legged;
    int legPairs=2, wingPairs=0, finPairs=0, eyes=2;
    int arms=0;                 // tentacles or arms of a radial or tentacled body
    int plates=0;               // armour bands across the back (cover plates)
    bool sprawl=false, antennae=false, beak=false, forwardEyes=false;
    I massMg=0, lengthMm=0, widthMm=0, depthMm=0;
    I legMm=0, legWidthMm=0, neckMm=0, headMm=0, tailMm=0, wingMm=0, hornMm=0, antennaMm=0;
    I armMm=0;                  // tentacle or arm length; a glider's membrane span is wingMm
    I eyePermille=1000;         // eye size relative to the Earth plan of the niche
    I earPermille=500;          // ear size for furred or naked endotherms
    I flightPermille=0;         // power index of flight, Earth bird 1000
    I fatPermille=0;            // winter fat reserve, share of the lean body width
    bool hibernates=false;      // dormant through the frozen months
    std::array<I,3> color{}, accent{};   // linear RGB, thousandths
    std::vector<Option> options;          // every alternative, cheapest first
};

// Body mass of the niche on this planet (mg). Earth: deer 70 kg, wolf 31 kg,
// crow 400 g, beetle 80 mg, fish 2 kg.
inline I mass(Niche n,const Factors& f) {
    const I G=f.gravity;
    const I g3=mul(mul(G,G),G);
    I m=0;
    switch (n) {
        case Niche::grazer: case Niche::predator: {
            // Food, the square-cube load of the bones, the land area and aerobic power.
            // Food on hand is production times area, so both enter with the exponent
            // measured for area on islands, 0.5 (Burness et al. 2001).
            m=mul(mul(mul(70000000,sqrtP(std::min<I>(f.productivity,3000))),divp(1000,pow15(G))),
                  sqrtP(std::clamp<I>(f.land,10,1500)));
            m=mul(m,sqrtP(std::clamp<I>(f.oxygen,50,3000)));
            if (n==Niche::predator) m=m*45/100;
            break;
        }
        case Niche::flyer:
            // Flight power: denser air carries more, gravity and wind cost more.
            m=mul(mul(mul(400000,pow15(std::min<I>(f.density,5000))),divp(1000,g3)),std::clamp<I>(f.oxygen,50,3000));
            m=mul(m,divp(1000,pow15(f.wind)));
            break;
        case Niche::crawler: {
            // Tracheae: body length follows the O2 partial pressure.
            const I o=std::clamp<I>(f.oxygen,50,2500);
            m=mul(mul(mul(mul(80,o),o),o),divp(1000,G));
            break;
        }
        case Niche::swimmer:
            m=mul(mul(mul(2000000,std::min<I>(f.productivity,3000)),f.ocean*1000/710),
                  sqrtP(std::clamp<I>(f.oxygen,50,3000)));
            break;
    }
    return std::clamp<I>(m,1,2000000000000);
}

// How much heavier a cold-blooded walker grows on the food of a warm-blooded one.
// Field metabolic rates (Nagy 2005, kJ/day, g): mammals 4.82 M^0.734, reptiles
// 0.196 M^0.889, so equal food feeds a reptile 36.7 M^-0.174 times the mass; here
// 33.6 M^-1/6, within 4 % from 1 kg to 1 t. 5.2 at 70 kg, 6.0 at 31.5 kg.
inline I coldBloodedMass(I massMg) {
    const I g=std::max<I>(massMg/1000,1);
    return mul(massMg,std::clamp<I>(33600000/std::max<I>(icbrt(isqrt(g*1000000)*1000000),1),1000,12000));
}

// Trunk length (mm) of a body of this mass.
inline I length(Niche n,I massMg) {
    const I shape=n==Niche::swimmer ? 3300 : 2900;
    return std::max<I>(icbrt(massMg)*shape/1000,1);
}

// Trunk length (mm) of a grown walker. length() is the size topologies are priced
// at; a trunk of that length and the walker's depth and width would weigh 2-3 times
// its mass. Here the trunk holds 70 % of the mass at the density of water, and head,
// neck and legs the rest: 0.93 m and about 0.95 m at the shoulder for 70 kg, a deer.
// `stocky` widens the body both ways, so the same mass is shorter.
inline I trunkLength(I massMg,I stocky) {
    return std::max<I>(icbrt(massMg)*2250/1000*1000/std::max<I>(cbrtP(stocky*stocky/1000),1),1);
}

struct Costs {
    I skeleton=0, legs=0, load=0, wings=0, warmth=0, cover=0, life=0;   // load: weight on each leg; life: breathing, sight and food of the form
    I total() const { return skeleton+legs+load+wings+warmth+cover+life; }
};

// Flight power index, Earth crow 1000: gravity^1.5, thin air, wind, size^0.5.
inline I flight(const Factors& f,I lengthMm) {
    return mul(mul(divp(pow15(f.gravity),sqrtP(f.density)),f.wind),sqrtP(lengthMm*1000/214));
}

namespace detail {
inline I skeletonCost(Skeleton s,Niche n,I L,const Factors& f) {
    if (s==Skeleton::endo) return 100;
    // Swimmers are carried by water, so their shells bear half the load.
    const I G=n==Niche::swimmer ? f.gravity/2 : f.gravity;
    I c=100*L*G/60000;
    if (n!=Niche::swimmer) {
        // Tracheae: past 150 mm at Earth's O2 an insect suffocates.
        const I limit=std::max<I>(150*f.oxygen/1000,1);
        const I over=std::max<I>(L*1000/limit-1000,0);
        c+=over*over/1000;
    }
    return c;
}
// The weight the legs share, length x gravity.
inline I loadCost(int pairs,I L,const Factors& f) { return pairs<=0 ? 0 : L*f.gravity/1000*35/100/pairs; }
inline I legsCost(int pairs,Niche n,Skeleton s,I L) {
    if (pairs<=0) return 0;
    const I overhead=n==Niche::flyer ? 200 : 100;   // every leg is weight in flight
    // Dynamic balance needs a big brain; small or simple bodies stand on tripods.
    const I neural=s==Skeleton::endo ? L : L/8;
    const I b1=300*100/(100+neural), b2=150*100/(100+neural);
    return overhead*pairs+(pairs==1 ? b1 : pairs==2 ? b2 : 0);
}
struct CoverInfo { I insulation, protection, mass; };   // tenths, permille, cost per g
inline CoverInfo info(Cover c) {
    switch (c) {
        case Cover::fur: return {30,300,5};
        case Cover::feathers: return {30,300,3};
        case Cover::scales: return {12,600,8};
        case Cover::skin: return {10,100,0};
        case Cover::chitin: return {10,600,0};
        case Cover::shell: return {14,900,45};
        case Cover::plates: return {14,800,25};
    }
    return {10,100,0};
}
// The climate a body lives in. A burrow keeps out the midday heat and the
// frost: underground it is the annual mean all year, never above 25 C. The
// sea never freezes the swimmers, so their winter is the mean.
inline I shelteredTemperature(Niche n,Form form,const Factors& f) {
    (void)n;
    return form==Form::burrowing ? std::min<I>(f.temperature,25) : f.temperature;
}
inline I frozenMonths(Niche n,Form form,const Factors& f) {
    if (n==Niche::swimmer) return 0;
    const I winter=form==Form::burrowing ? std::min<I>(f.temperature,25) : f.winter;
    return std::max<I>(-winter,0);   // degrees below freezing in the coldest month
}
// Warm blood and its cover, together: they trade heat loss against food and protection.
inline void warmthCost(Thermo t,Cover c,Niche n,I L,const Factors& f,Costs& out,Form form=Form::legged) {
    const I T=shelteredTemperature(n,form,f);
    const I frost=frozenMonths(n,form,f);
    const auto k=info(c);
    I insulation=k.insulation;
    if (n==Niche::swimmer && c==Cover::fur) insulation=12;   // wet fur
    if (form==Form::flippered) insulation=45;                // blubber under any cover
    if (t==Thermo::ectotherm) {
        out.warmth=12*std::max<I>(34-T,0);   // sluggish in the cold
        out.warmth+=6*frost;                 // dormant through the frozen months
    } else {
        // Metabolism costs food; heat leaks through the surface (water 8x faster).
        // Food on hand enters as in mass(), with the exponent 0.5.
        const I food=60*1000/std::max<I>(sqrtP(f.productivity),50);
        const I water=n==Niche::swimmer ? 8 : 1;
        // Surface over volume: a 1.2 m body at 15 C leaks 20, a shrew-sized one 600.
        const I leak=std::max<I>(37-T,0)*water*1100/std::max<I>(L,1);
        const I overheat=std::max<I>(T-28,0)*(insulation-10)*5/10;
        out.warmth=food+leak*10/insulation+overheat;
        // Frozen months: more heat lost, food dug from under the snow.
        out.warmth+=frost*1100/std::max<I>(L,1)*10/insulation/2+2*frost;
    }
    // Radiation behind the magnetic field, minus what the cover blocks; soil
    // over a burrow blocks three quarters of it.
    const I need=std::max<I>(f.dose-1000,0)/8/(form==Form::burrowing ? 4 : 1);
    I massCost=k.mass*(n==Niche::swimmer ? f.gravity/10 : f.gravity)/1000;   // water carries swimmers
    if (n==Niche::flyer) massCost*=4;
    if (n==Niche::predator && c==Cover::shell) massCost*=2;   // plates slow the chase
    out.cover=need*(1000-k.protection)/1000+massCost;
    if (n==Niche::flyer && c==Cover::feathers) out.cover-=20;    // feathers are the airfoil
    if (n==Niche::swimmer && c==Cover::fur) out.cover+=20;       // drag
    if (n==Niche::swimmer && c==Cover::scales) out.cover-=20;    // smooth, overlapping armour in water
    if (n!=Niche::swimmer && c==Cover::skin) out.cover+=12+std::max<I>(T-10,0)/2;   // bare skin dries out
}
inline std::vector<Cover> covers(Skeleton s,Thermo t,Niche n,Form form=Form::legged) {
    if (s==Skeleton::hydro) return {Cover::skin};
    if (form==Form::flippered) return {Cover::fur,Cover::feathers,Cover::skin};
    if (s==Skeleton::exo) return {Cover::chitin,Cover::shell};
    // Armour bands need room to flex: walkers and limbless bodies, not flyers or fish.
    const bool banded=n!=Niche::flyer && n!=Niche::swimmer;
    if (t==Thermo::ectotherm) {
        if (banded) return {Cover::scales,Cover::skin,Cover::shell,Cover::plates};
        if (form==Form::gliding) return {Cover::scales,Cover::skin};
        return {Cover::scales,Cover::skin,Cover::shell};
    }
    if (n==Niche::flyer) return form==Form::gliding ? std::vector<Cover>{Cover::fur,Cover::skin}
                                                     : std::vector<Cover>{Cover::feathers,Cover::fur,Cover::skin};
    if (banded) return {Cover::fur,Cover::skin,Cover::scales,Cover::shell,Cover::plates};
    return {Cover::fur,Cover::skin,Cover::scales,Cover::shell};
}

// Crawling by body waves instead of legs: slow on open ground (a hunter must
// close in, a forager need not), with no limbs to carry the square-cube load.
inline I slitherCost(Niche n,I L,const Factors& f) {
    const I base=n==Niche::predator ? 400 : 330;
    return base+20*L/1000*f.gravity/1000;
}
// Digging a burrow: soil moved for a body of this size, heavier on heavy worlds.
inline I digCost(I L,const Factors& f) {
    return 90+40*L/1000*f.gravity/1000;
}
// Paddling limbs that still carry the body ashore, heavier on heavy worlds.
inline I flipperCost(const Factors& f) {
    return 60+40*f.gravity/1000;
}
// Gliding from the trees instead of flapping: no flight muscles, so it pays
// less as flight gets harder, but it needs a forest to climb and covers less ground.
inline I glideCost(const Factors& f,I index) {
    return 200+60*index/1000+150*1000/(std::max<I>(f.productivity,1)+150);
}
// Breathing, sight and food that differ between swimmer forms. Fins and shells
// swim actively by sight; soft arms feel their way; bells drift on the plankton.
// Water holds less oxygen as it warms (about a quarter less from 15 to 30 C),
// so gills work harder in a warm sea; lungs breathe the air itself.
// Depth: a gas-filled swim bladder must be pumped against the water above
// it, and a shell of carbonate dissolves below the compensation depth
// (~4 km on Earth); soft arms and water-filled bells feel neither, and an
// air-breather must come back up for every breath.
inline I swimLife(Form form,Skeleton s,const Factors& f) {
    const I oxygen=std::clamp<I>(f.oxygen,50,3000);
    const I dissolved=std::max<I>(mul(oxygen,std::clamp<I>(1000-(f.temperature-15)*16,400,1300)),20);
    const I dark=std::max<I>(1000-std::min<I>(f.sight,1000),0);
    const I deep=f.depth;
    switch (form) {
        case Form::legged:                                                // gills, eyes
            return 80*1000/dissolved+150*dark/1000+
                   (s==Skeleton::exo ? 15*std::max<I>(deep-400,0)/100 : 25*deep/100);
        case Form::tentacled: return 70+130*1000/dissolved+8*deep/100;     // jet and arms, blue blood
        case Form::radial: return 30+280*1000/std::max<I>(std::min<I>(f.productivity,3000),50);   // pulsing bell, plankton
        case Form::flippered:                                             // lungs, a shore to haul out on
            return 40+20*1000/oxygen+100*dark/1000+60*1000/std::max<I>(f.land,50)+60*deep/100;
        default: return 0;
    }
}
} // namespace detail

// Colour of a body on this planet: base by cover, darker under radiation
// (pigment), shifted toward the planet's foliage colour (camouflage).
inline std::array<I,3> tint(Cover c,const Factors& f,const Environment& e) {
    std::array<I,3> rgb{};
    switch (c) {
        case Cover::fur: rgb={410,240,120}; break;
        case Cover::feathers: rgb={260,240,210}; break;
        case Cover::scales: rgb={230,300,150}; break;
        case Cover::skin: rgb={400,330,300}; break;
        case Cover::chitin: rgb={150,110,60}; break;
        case Cover::shell: rgb={330,270,190}; break;
        case Cover::plates: rgb={360,300,230}; break;
    }
    const I dark=divp(1000,sqrtP(std::max<I>(f.dose,250)));
    // Camouflage: each channel follows the planet's foliage against Earth's, as
    // the cube root of the ratio (Pigment.h places the foliage colour by the
    // star, the air and the photosynthesis edge; Earth keeps its colours).
    {
        static const auto earth=pigment::of(pigment::light(500,101325,1000,210,15,710,1000,750)).leaf;
        const auto here=pigment::of(pigment::light(e.red_permille,e.pressure_Pa,e.gravity_mg,e.oxygen_permille,e.temperature_C,
                                                   e.ocean_permille,e.light_permille,e.edge_nm)).leaf;
        for (std::size_t k=0;k<3;++k)
            rgb[k]=mul(rgb[k],cbrtP(std::clamp<I>(std::max<I>(here[k],5)*1000/std::max<I>(earth[k],5),100,8000)));
    }
    const I sun=divp(1000,sqrtP(std::clamp<I>(e.light_permille,100,5000)));   // dim star: darker coats
    const I dim=std::max<I>(1500-sun/2,300);
    for (auto& x:rgb) x=std::clamp<I>(mul(mul(x,dark),dim),5,1000);
    return rgb;
}

// The topologies a niche allows. Wings: an endoskeleton turns its front legs
// into one pair, an exoskeleton grows two pairs from the back. Other forms:
// limbless hunters and crawlers (endoskeleton, no limbs), gliding flyers (four
// climbing legs, no wings), soft swimmers (hydrostatic, cold-blooded). Evolution.h
// uses the same rules as the developmental constraints of a mutation.
inline bool allowed(Niche n,Skeleton s,Thermo t,Cover cover,int legs,int wings,Form form=Form::legged) {
    if (s==Skeleton::exo && t==Thermo::endotherm) return false;
    if (legs<0 || legs>4 || wings<0 || wings>2) return false;
    switch (form) {
        case Form::legged:
            if (s==Skeleton::hydro) return false;
            if (wings && wings!=(s==Skeleton::endo ? 1 : 2)) return false;
            if (n==Niche::swimmer && (wings || legs!=(s==Skeleton::endo ? 0 : 4))) return false;
            if (n!=Niche::swimmer && legs<1) return false;
            if ((n==Niche::grazer || n==Niche::predator) && wings) return false;
            if (n==Niche::flyer && !wings) return false;
            if (n==Niche::crawler && wings && s==Skeleton::endo) return false;
            break;
        case Form::limbless:
            if ((n!=Niche::predator && n!=Niche::crawler) || s!=Skeleton::endo || legs || wings) return false;
            break;
        case Form::gliding:
            if (n!=Niche::flyer || s!=Skeleton::endo || legs!=2 || wings) return false;
            break;
        case Form::tentacled: case Form::radial:
            if (n!=Niche::swimmer || s!=Skeleton::hydro || t!=Thermo::ectotherm || legs || wings) return false;
            break;
        case Form::burrowing:
            // Small foragers and grazers dig; a hunter must run its prey down.
            // Winged insects still dig (they overwinter in the soil and fly in summer).
            if ((n!=Niche::grazer && n!=Niche::crawler) || (wings && !(s==Skeleton::exo && wings==2))) return false;
            if (legs!=(s==Skeleton::endo ? 2 : s==Skeleton::exo ? 3 : -1)) return false;
            break;
        case Form::flippered:
            if (n!=Niche::swimmer || s!=Skeleton::endo || t!=Thermo::endotherm || legs!=2 || wings) return false;
            break;
    }
    for (auto c:detail::covers(s,t,n,form)) if (c==cover) return true;
    return false;
}
inline bool allowed(Niche n,const Option& o) {
    return allowed(n,o.skeleton,o.thermo,o.cover,o.legPairs,o.wingPairs,o.form);
}

// What a niche's body has to work with on this planet: its size, flight power
// and whether the niche exists at all.
struct Setting {
    Niche niche=Niche::grazer;
    Factors f;
    I massMg=0, lengthMm=0, flightPermille=0;
    bool viable=true;
    bool forest=true;           // trees to climb and glide from
};
inline Setting setting(Niche n,const Environment& e) {
    Setting c;
    c.niche=n;
    c.f=factors(e);
    c.massMg=mass(n,c.f);
    c.lengthMm=length(n,c.massMg);
    c.flightPermille=flight(c.f,c.lengthMm);
    if (n==Niche::swimmer && c.f.ocean<20) c.viable=false;
    // Flapping fails past a power index of 4, and so does a glide (it falls too
    // steeply to reach the next tree).
    if (n==Niche::flyer && c.flightPermille>4000) c.viable=false;
    c.forest=c.f.productivity>=150;
    return c;
}

// Price of one topology in a niche (it must be allowed there), item by item.
inline Costs costs(const Setting& c,Skeleton s,Thermo t,Cover cover,int legs,int wings,Form form=Form::legged) {
    using namespace detail;
    const Niche n=c.niche;
    const I L=c.lengthMm;
    Costs k;
    k.skeleton=skeletonCost(s,n,L,c.f);
    k.legs=legsCost(legs,n,s,L);
    k.load=loadCost(legs,L,c.f);
    if (wings) {
        k.wings=250*c.flightPermille/1000;
        if (n==Niche::crawler) k.wings-=130;   // flight spreads a small crawler
    }
    I size=L;
    switch (form) {
        case Form::legged: if (n==Niche::swimmer) k.life=swimLife(form,s,c.f); break;
        case Form::limbless:
            k.legs=slitherCost(n,L,c.f);
            size=std::max<I>(L*40/100,1);      // drawn out thin: loses heat like a smaller body
            break;
        case Form::gliding: k.wings=glideCost(c.f,c.flightPermille); break;
        case Form::tentacled: case Form::radial:
            k.skeleton=form==Form::tentacled ? 40 : 10;
            k.life=swimLife(form,s,c.f);
            break;
        case Form::burrowing: k.legs+=digCost(L,c.f); break;
        case Form::flippered:
            k.legs=flipperCost(c.f);
            k.load=0;
            k.life=swimLife(form,s,c.f);
            break;
    }
    warmthCost(t,cover,n,size,c.f,k,form);
    return k;
}
inline Costs costs(const Setting& c,const Option& o) {
    return costs(c,o.skeleton,o.thermo,o.cover,o.legPairs,o.wingPairs,o.form);
}
inline I cost(const Setting& c,Skeleton s,Thermo t,Cover cover,int legs,int wings,Form form=Form::legged) {
    return costs(c,s,t,cover,legs,wings,form).total();
}
inline I cost(const Setting& c,const Option& o) {
    return cost(c,o.skeleton,o.thermo,o.cover,o.legPairs,o.wingPairs,o.form);
}

// Skin, thickness and coat of the finished bodies, permille of the cube root of the mass in mg
// (a cube of water with that mass has an edge of so many mm): measured on the meshes of all forms.
struct Shape { I skin=0, thick=0, coat=0; };   // skin: per edge squared
inline Shape shapeOf(Niche n,const Option& o,I gravity=1000) {
    const bool walker=n==Niche::grazer || n==Niche::predator;
    Shape s;
    switch (o.form) {
        case Form::limbless: s=walker ? Shape{11400,335,100} : Shape{8000,400,80}; break;
        case Form::burrowing: s=walker ? Shape{7600,500,40} : Shape{8000,550,70}; break;
        case Form::gliding: s={7050,535,68}; break;
        case Form::flippered: s=o.cover==Cover::feathers ? Shape{9650,580,50} : Shape{7700,505,46}; break;
        default:
            s=walker ? Shape{9300,450,55} : n==Niche::swimmer ? Shape{9250,420,58} : n==Niche::crawler ? Shape{11200,385,70} :
              o.cover==Cover::feathers ? Shape{6550,880,87} : Shape{5500,755,80};
    }
    // A shell stands off the body, bands lie close and thicken it.
    if (o.cover==Cover::shell) {
        if (walker && o.form==Form::burrowing) s={11700,325,0};
        else { s.skin=s.skin*128/100; s.thick=s.thick*68/100; }
    }
    if (o.cover==Cover::plates) {
        if (walker && o.form==Form::limbless) s={5250,800,0};         // rings close over the whole body
        else { s.skin=s.skin*82/100; s.thick=s.thick*130/100; }
    }
    // Light worlds stretch a flyer's legs and wings and leave less of it in the trunk.
    if (n==Niche::flyer) s.thick=mul(s.thick,std::min<I>(sqrtP(gravity),1000));
    if (o.cover!=Cover::fur && o.cover!=Cover::feathers) s.coat=0;
    return s;
}
// Warm blood has to make the heat its body loses. Permille of the heat lost at rest in the
// coldest month that seven times the basal metabolism covers, the most an animal keeps up for
// weeks (Peterson et al. 1990): the balance src/Mechanics.h strikes on the finished mesh, with
// the same tissue, coat and layer of air or water. Below 1000 the body cools. Loss goes with the
// mass as about M^1/3 to M^1/2 and heat as M^3/4, so small bodies fail first: no warm-blooded
// animal is lighter than 1.8 g, and none lives in the sea without fur, feathers or thick fat.
inline I warmthReserve(const Setting& c,const Option& o) {
    constexpr I most=1000000;
    if (o.thermo!=Thermo::endotherm) return most;
    const bool wet=c.niche==Niche::swimmer;
    const I colder=38-(wet ? std::max<I>(c.f.winter,-2) : c.f.winter);
    if (colder<=0) return most;
    const auto s=shapeOf(c.niche,o,c.f.gravity);
    const I edge=std::max<I>(icbrt(c.massMg*1000),1);                 // tenths of a mm
    const I skin=std::max<I>(s.skin*edge/100*edge/1000,1);            // mm2
    const I thick=std::max<I>(edge*s.thick/10,1);                     // um
    const I coat=s.coat ? std::min<I>(std::clamp<I>(edge*s.coat/10,3000,50000),thick*3/10) : 0;
    // Resistances in 1e-6 m2 K/W: a coat conducts 0.04 W/m/K, fat 0.2.
    I r=coat*25;
    if (wet) r+=thick*15/100*5+2000;
    else {
        const I d=std::max<I>(thick*3/2,1);                           // um
        // Mean wind at the height of the body, the 1/7 power law taken as 0.4 of that at 10 m.
        const I wind=std::max<I>(3300*c.f.wind/1000*4/10,200);        // mm/s
        const I re=std::clamp<I>(1225*c.f.density/1000*wind/1000*d/18000,1,1000000);
        I lo=1, hi=4000;                                              // re^0.6, the fifth root of its cube
        while (lo<hi) { const I m=(lo+hi+1)/2; if (m*m*m*m*m<=re*re*re) lo=m; else hi=m-1; }
        const I h=6000*lo*1000/d+5000;                                // mW/m2/K: forced air and radiation
        r+=std::min<I>(50000,d/2)+1000000000/h;
    }
    I lost=std::max<I>(skin*colder*1000000/std::max<I>(r,1),1);       // uW
    const I g2=std::max<I>(isqrt(c.massMg*1000),1), g4=sqrtP(g2), g8=sqrtP(g4);   // roots of the mass in grams, permille
    // A coat holds at least what living ones of that mass do, out of the wind: 5.1 g^0.56 mW/K
    // under fur and 4.6 g^0.51 under feathers (Fristoe et al. 2015).
    if (coat && !wet) lost=std::max<I>(std::min(lost,colder*(o.cover==Cover::fur ? mul(5100*g2/1000,sqrtP(g8)) : 4640*g2/1000)),1);
    I made=134*mul(g2,g4);                                            // uW: 7 x 3.4 M^3/4
    if (o.cover==Cover::feathers) made=std::max(made,279*mul(g2,g8)); // small birds in the cold (Swanson & Garland 2009)
    return std::min(made*1000/lost,most);
}
// A fifth over the balance: the measured skins of one form differ by up to that much.
inline bool staysWarm(const Setting& c,const Option& o) { return warmthReserve(c,o)>=1200; }

// Every topology the niche allows and the planet lets live, with its price, cheapest first.
inline std::vector<Option> options(const Setting& c) {
    std::vector<Option> out;
    for (auto form:{Form::legged,Form::limbless,Form::gliding,Form::tentacled,Form::radial,Form::burrowing,Form::flippered}) {
        if (form==Form::gliding && !c.forest) continue;
        for (auto s:{Skeleton::endo,Skeleton::exo,Skeleton::hydro})
            for (auto t:{Thermo::endotherm,Thermo::ectotherm})
                for (int legs=0;legs<=4;++legs)
                    for (int wings=0;wings<=2;++wings)
                        for (auto cover:detail::covers(s,t,c.niche,form))
                            if (allowed(c.niche,s,t,cover,legs,wings,form) && staysWarm(c,{s,t,cover,legs,wings,0,form}))
                                out.push_back({s,t,cover,legs,wings,cost(c,s,t,cover,legs,wings,form),form});
    }
    std::stable_sort(out.begin(),out.end(),[](const Option& a,const Option& b){ return a.cost<b.cost; });
    return out;
}

// The body of a niche grown on the given topology: every continuous trait
// (size, proportions, eyes, horns, colour) follows from the topology and the
// planet. `form` must be allowed in the niche.
inline Plan develop(Niche n,const Environment& e,const Option& form);

// The cheapest body plan of a niche on this planet: the reference that
// evolution (Evolution.h) is measured against.
inline Plan design(Niche n,const Environment& e) {
    const auto c=setting(n,e);
    const auto opts=options(c);
    Plan p=develop(n,e,opts.front());
    p.options=opts;
    return p;
}

// Share of the priced length and girth that the trunk of a body keeps so that the finished
// mesh weighs what the plan says (docs/mechanics.md, `mass`): measured on the meshes of all
// forms, flesh at the density of water and a feathered outline at 0.7 of it.
struct Trunk { I length=1000, girth=1000; };
inline Trunk trunkOf(Niche n,const Option& o) {
    const bool exo=o.skeleton==Skeleton::exo;
    const bool walker=n==Niche::grazer || n==Niche::predator, winged=o.wingPairs>0;
    switch (o.form) {
        case Form::tentacled: return {425,1000};
        case Form::radial: return {455,1000};
        case Form::flippered: return {o.cover==Cover::feathers ? 860 : 780,1000};
        case Form::gliding: return {590,1000};
        case Form::limbless: return {1000,!walker ? 2300 : o.cover==Cover::plates ? 690 : 1000};   // bands stand proud of the skin
        case Form::burrowing:
            return {!walker || winged ? 1000 : exo ? 1190 : 1040,1000};
        case Form::legged: break;
    }
    if (walker) return {exo ? 1200 : 1000,1000};
    if (n==Niche::flyer) return {exo ? 580 : o.cover==Cover::feathers ? 690 : 630,1000};
    if (n==Niche::crawler) return {1000,!exo ? 810 : winged ? 870 : 950};
    return {1000,820};
}

inline Plan develop(Niche n,const Environment& e,const Option& best) {
    const auto c=setting(n,e);
    const auto& f=c.f;
    Plan p;
    p.niche=n;
    p.massMg=c.massMg;
    // Colder bodies are stockier (Bergmann). A winter more than 10 C below the
    // mean counts as the cold.
    const I stocky=std::clamp<I>(1000+(15-std::min<I>(f.temperature,f.winter+10))*6,800,1300);
    const bool walker=n==Niche::grazer || n==Niche::predator;
    I L=c.lengthMm;
    if (walker) {
        // Topologies are priced at the niche's own size; a cold-blooded body then
        // grows on the food it saves.
        if (best.skeleton==Skeleton::endo && best.thermo==Thermo::ectotherm) p.massMg=coldBloodedMass(c.massMg);
        L=trunkLength(p.massMg,stocky);
    }
    // Wings, legs and tails keep the reach the niche is priced at; the trunk is cut to
    // the length and the girth that hold the mass.
    const I reach=L;
    const Trunk trunk=trunkOf(n,best);
    L=std::max<I>(mul(L,trunk.length),1);
    // Stocky bodies are wider both ways; bells, mantles and paddlers take their girth from the length.
    if (!walker && best.form!=Form::tentacled && best.form!=Form::radial && best.form!=Form::flippered) L=std::max<I>((L*1000+500)/cbrtP(stocky*stocky/1000),1);
    p.lengthMm=L;
    p.flightPermille=c.flightPermille;
    p.viable=c.viable;
    p.skeleton=best.skeleton; p.thermo=best.thermo; p.cover=best.cover;
    p.legPairs=best.legPairs; p.wingPairs=best.wingPairs; p.form=best.form;
    p.finPairs=n==Niche::swimmer && p.skeleton==Skeleton::endo ? 2 : 0;
    // Legs out to the side need muscle as mass^4/3 and have it as mass^3/4: past about
    // 300 kg none is strong enough (src/Mechanics.h on the finished mesh), so bodies
    // over 100 kg, about the heaviest living lizard, stand upright (Biewener 1989).
    p.sprawl=p.massMg<=100000000 && p.thermo==Thermo::ectotherm && n!=Niche::swimmer && n!=Niche::flyer && p.form!=Form::limbless;
    p.antennae=p.skeleton==Skeleton::exo;
    p.beak=n==Niche::flyer && p.skeleton==Skeleton::endo && p.form==Form::legged;
    p.forwardEyes=n==Niche::predator;

    // Continuous proportions.
    const I G=f.gravity, T=f.temperature;
    const I lowG=divp(1000,sqrtP(G));                      // G^-0.5
    I legRatio=0;
    switch (n) {
        case Niche::grazer: legRatio=680; break;
        case Niche::predator: legRatio=600; break;
        case Niche::flyer: legRatio=450; break;
        case Niche::crawler: legRatio=650; break;
        case Niche::swimmer: legRatio=p.skeleton==Skeleton::exo ? 500 : 0; break;
    }
    if (n!=Niche::crawler && n!=Niche::swimmer) legRatio=mul(legRatio,lowG);
    if (p.sprawl && p.skeleton==Skeleton::endo) legRatio=legRatio*75/100;
    p.legMm=mul(reach,legRatio);
    // Bones carry mass*g over the legs in stance without buckling: elastic
    // similarity, diameter as mass^3/8, so length^9/8 (McMahon 1973), from the
    // leg of the niche's Earth body (a bird's is slender, a fin carries nothing).
    const I slender=n==Niche::flyer ? 26 : n==Niche::swimmer ? 41 : 70;
    const I own=n==Niche::flyer ? 211 : n==Niche::swimmer ? 412 : 927;
    p.legWidthMm=std::max<I>(mul(mul(mul(reach,slender),sqrtP(G*2/std::max(p.legPairs,1))),sqrtP(sqrtP(sqrtP(reach*1000/own)))),reach*20/1000);
    if (p.skeleton==Skeleton::exo) {
        p.legWidthMm=std::max<I>(reach*30/1000,1);
        // A flyer lands on one to four pairs. The bending stress of a tube goes as load x length
        // over the cube of its width, so the width follows the cube root of what each leg carries.
        if (n==Niche::flyer) p.legWidthMm=std::max<I>(mul(mul(reach,34),cbrtP(mul(reach*1000/own,std::max<I>(sqrtP(G),1000))*3/std::max(p.legPairs,1))),p.legWidthMm);
    }
    // Heavier worlds make bodies lower and wider.
    p.depthMm=mul(mul(mul(L,n==Niche::swimmer ? 340 : n==Niche::crawler ? 300 : walker ? 300 : 380),mul(stocky,trunk.girth)),divp(1000,cbrtP(G)));
    p.widthMm=mul(mul(mul(L,n==Niche::swimmer ? 200 : n==Niche::crawler ? 450 : walker ? 260 : 320),mul(stocky,trunk.girth)),cbrtP(G));
    p.headMm=mul(L,n==Niche::predator ? 270 : n==Niche::flyer ? 280 : 235);
    switch (n) {
        case Niche::grazer: p.neckMm=mul(p.legMm,700); p.tailMm=mul(L,180); break;
        case Niche::predator: p.neckMm=mul(p.legMm,400); p.tailMm=mul(L,500); break;
        case Niche::flyer: p.neckMm=mul(L,170); p.tailMm=mul(reach,500); break;
        case Niche::crawler: p.neckMm=0; p.tailMm=0; break;
        case Niche::swimmer: p.neckMm=0; p.tailMm=0; break;
    }
    if (p.skeleton==Skeleton::exo) { p.neckMm=0; p.tailMm=0; }
    if (p.wingPairs) {
        // Longer wings when flight is harder.
        p.wingMm=mul(mul(reach,p.skeleton==Skeleton::endo ? 1200 : 1100),
                     std::clamp<I>(sqrtP(p.flightPermille),600,2200));
    }
    // Antlers for grazers: fed by productivity, a burden on heavy worlds.
    if (n==Niche::grazer && p.skeleton==Skeleton::endo && f.productivity>300)
        p.hornMm=mul(mul(p.headMm*16/10,std::min<I>(f.productivity,2000)),divp(1000,G));
    // The pull of a horned head on its neck grows faster than the neck's muscle, so
    // grazers longer than Earth's carry shorter necks and smaller heads for their size.
    if (n==Niche::grazer && L>927) {
        const I grown=927000/L;
        p.neckMm=mul(p.neckMm,grown); p.headMm=mul(p.headMm,sqrtP(grown)); p.hornMm=mul(mul(p.hornMm,grown),sqrtP(grown));
    }
    p.eyePermille=std::clamp<I>(divp(1000,sqrtP(f.sight)),300,4000);
    p.eyes=f.sight<60 ? 0 : 2;
    if (p.antennae) p.antennaMm=mul(mul(L,450),std::clamp<I>(p.eyePermille,500,2500));
    // Allen's rule: warm worlds grow big ears; dark worlds listen more.
    p.earPermille=p.thermo==Thermo::endotherm && p.cover!=Cover::feathers
        ? std::clamp<I>(mul(500*(T+40)/55,std::clamp<I>(p.eyePermille,800,2000)),100,1000) : 0;
    switch (p.form) {
        case Form::legged: break;
        case Form::limbless:
            // The same mass drawn out: about twice as long and a third as thick.
            p.lengthMm=L*19/10; p.widthMm=std::max<I>(p.widthMm*35/100,1); p.depthMm=std::max<I>(p.depthMm*40/100,1);
            if (walker) {
                // No legs, head or neck to share the mass with: 11 kg makes a snake of 2 m.
                p.lengthMm=L*4; p.widthMm=std::max<I>(mul(mul(L,260*72/100),trunk.girth),1); p.depthMm=std::max<I>(mul(mul(L,300*72/100),trunk.girth),1);
            }
            p.legMm=0; p.neckMm=mul(L,90); p.headMm=mul(L,130); p.tailMm=mul(L,500);
            break;
        case Form::gliding:
            // Climbing legs; the membrane spans more where gliding is harder.
            p.legMm=mul(reach,500);
            p.wingMm=mul(mul(reach,900),std::clamp<I>(sqrtP(p.flightPermille),700,2000));
            p.tailMm=mul(reach,900);
            break;
        case Form::tentacled:
            p.legMm=0; p.neckMm=mul(L,60); p.headMm=mul(L,420); p.tailMm=0;
            p.widthMm=mul(L,640); p.depthMm=mul(L,600);
            // Arms feel the way: a dark sea grows ten instead of eight.
            p.arms=f.sight<500 ? 10 : 8;
            p.armMm=mul(L,1500);
            break;
        case Form::radial:
            // A bell as wide as the body is long, a ring of tentacles for each 125 of food.
            p.legMm=0; p.neckMm=0; p.headMm=0; p.tailMm=0;
            p.widthMm=L; p.depthMm=L; p.lengthMm=std::max<I>(L*34/100,1);
            p.arms=static_cast<int>(std::clamp<I>((4+std::min<I>(f.productivity,3000)/125)/4*4,4,24));
            p.armMm=mul(L,2600);
            p.eyes=0;
            break;
        case Form::burrowing: {
            // Short, thick digging legs, small eyes and ears, a short tail, a round body.
            p.legMm=mul(p.legMm,450); p.legWidthMm=mul(p.legWidthMm,1600);
            p.neckMm=mul(p.neckMm,300); p.tailMm=mul(p.tailMm,350); p.hornMm=0;
            p.eyePermille=std::max<I>(mul(p.eyePermille,450),150); p.earPermille=mul(p.earPermille,300);
            if (p.antennae) p.antennaMm=mul(p.antennaMm,700);
            const I round=(p.widthMm+p.depthMm)/2;
            p.widthMm=round; p.depthMm=round;
            break;
        }
        case Form::flippered:
            // Limbs turned into paddles on a streamlined, blubbered body that hauls out on shore.
            p.finPairs=0; p.legMm=mul(L,420); p.legWidthMm=std::max<I>(mul(L,90),1);
            p.neckMm=mul(L,120); p.headMm=mul(L,200); p.tailMm=mul(L,80);
            p.widthMm=mul(L,300); p.depthMm=mul(L,300);
            break;
    }
    // Frozen months: warm-blooded bodies store fat; cold-blooded walkers and
    // small warm-blooded ones (flyers migrate instead) sleep through them.
    if (const I frost=detail::frozenMonths(n,p.form,f); frost>0) {
        if (p.thermo==Thermo::endotherm) {
            p.fatPermille=std::clamp<I>(frost*12,0,350);
            p.widthMm=mul(p.widthMm,1000+p.fatPermille/2);
            p.depthMm=mul(p.depthMm,1000+p.fatPermille/4);
        }
        p.hibernates=p.thermo==Thermo::ectotherm || (frost>=5 && L<600 && n!=Niche::flyer);
    }
    if (p.cover==Cover::plates) p.plates=static_cast<int>(std::clamp<I>(5+isqrt(p.lengthMm)/10,5,12));
    p.color=tint(p.cover,f,e);
    for (int k=0;k<3;++k) p.accent[k]=std::min<I>(p.color[k]*18/10+60,1000);
    return p;
}

inline std::vector<Plan> fauna(const Environment& e) {
    std::vector<Plan> out;
    for (auto n:niches) out.push_back(design(n,e));
    return out;
}

// A short description built from the features, never from a reference label.
inline std::string describe(const Plan& p) {
    std::string s=name(p.cover);
    const int legs=2*p.legPairs;
    if (p.form==Form::limbless) s+=" limbless crawler";
    else if (p.form==Form::radial) s+=" radial drifter with "+std::to_string(p.arms)+" tentacles";
    else if (p.form==Form::tentacled) s+=" soft swimmer with "+std::to_string(p.arms)+" arms";
    else if (p.form==Form::gliding) s+=" quadruped gliding on flank membranes";
    else if (p.form==Form::flippered) s+=" air-breathing swimmer with four flippers";
    else if (p.form==Form::burrowing) {
        s+=std::string(legs==4 ? " quadruped" : legs==6 ? " hexapod" : " walker")+" burrowing on short digging legs";
        if (p.wingPairs) s+=", two pairs of wings";
    }
    else if (p.niche==Niche::swimmer) s+=p.skeleton==Skeleton::exo ? " ten-legged swimmer" : " finned swimmer";
    else {
        s+=legs==2 ? " biped" : legs==4 ? " quadruped" : legs==6 ? " hexapod" : legs==8 ? " octopod" : " walker";
        if (p.wingPairs) s+=p.wingPairs==1 ? " with one pair of wings" : " with two pairs of wings";
    }
    s+=std::string(", ")+name(p.thermo)+(p.skeleton==Skeleton::exo ? ", exoskeleton" :
                                         p.skeleton==Skeleton::hydro ? ", hydrostatic body" : ", endoskeleton");
    if (p.plates) s+=", "+std::to_string(p.plates)+" armour bands";
    if (p.hornMm) s+=p.thermo==Thermo::endotherm ? ", antlers" : ", horns";
    if (p.sprawl) s+=", sprawling";
    if (p.fatPermille) s+=", winter fat";
    if (p.hibernates) s+=", dormant in winter";
    return s;
}

// ---- JSON -------------------------------------------------------------------
inline std::string milli(I v) {
    char buf[32];
    const char* sign=v<0 ? "-" : "";
    const I a=v<0 ? -v : v;
    std::snprintf(buf,sizeof buf,"%s%lld.%03lld",sign,(long long)(a/1000),(long long)(a%1000));
    return buf;
}
inline std::string num(I v) { return std::to_string(v); }
inline std::string rgbText(const std::array<I,3>& c) {
    return "["+milli(c[0])+","+milli(c[1])+","+milli(c[2])+"]";
}

inline std::string json(const Plan& p) {
    std::string o="{\"niche\":\""+std::string(name(p.niche))+"\",\"viable\":"+(p.viable ? "true" : "false")+
        ",\"description\":\""+describe(p)+"\""+
        ",\"skeleton\":\""+name(p.skeleton)+"\",\"thermo\":\""+name(p.thermo)+"\",\"cover\":\""+name(p.cover)+"\""+
        ",\"form\":\""+name(p.form)+"\",\"arms\":"+num(p.arms)+",\"armMm\":"+num(p.armMm)+",\"plates\":"+num(p.plates)+
        ",\"legPairs\":"+num(p.legPairs)+",\"wingPairs\":"+num(p.wingPairs)+",\"finPairs\":"+num(p.finPairs)+
        ",\"eyes\":"+num(p.eyes)+",\"sprawl\":"+(p.sprawl ? "true" : "false")+
        ",\"antennae\":"+(p.antennae ? "true" : "false")+",\"beak\":"+(p.beak ? "true" : "false")+
        ",\"forwardEyes\":"+(p.forwardEyes ? "true" : "false")+
        ",\"massMg\":"+num(p.massMg)+",\"lengthMm\":"+num(p.lengthMm)+",\"widthMm\":"+num(p.widthMm)+
        ",\"depthMm\":"+num(p.depthMm)+",\"legMm\":"+num(p.legMm)+",\"legWidthMm\":"+num(p.legWidthMm)+
        ",\"neckMm\":"+num(p.neckMm)+",\"headMm\":"+num(p.headMm)+",\"tailMm\":"+num(p.tailMm)+
        ",\"wingMm\":"+num(p.wingMm)+",\"hornMm\":"+num(p.hornMm)+",\"antennaMm\":"+num(p.antennaMm)+
        ",\"eyePermille\":"+num(p.eyePermille)+",\"earPermille\":"+num(p.earPermille)+
        ",\"flightPermille\":"+num(p.flightPermille)+
        ",\"fatPermille\":"+num(p.fatPermille)+",\"hibernates\":"+(p.hibernates ? "true" : "false")+
        ",\"color\":"+rgbText(p.color)+",\"accent\":"+rgbText(p.accent)+",\"options\":[";
    const std::size_t shown=std::min<std::size_t>(p.options.size(),6);
    for (std::size_t i=0;i<shown;++i) {
        const auto& x=p.options[i];
        if (i) o+=",";
        o+="{\"skeleton\":\""+std::string(name(x.skeleton))+"\",\"thermo\":\""+name(x.thermo)+
           "\",\"cover\":\""+name(x.cover)+"\",\"form\":\""+name(x.form)+"\""+
           ",\"legPairs\":"+num(x.legPairs)+",\"wingPairs\":"+num(x.wingPairs)+
           ",\"cost\":"+num(x.cost)+"}";
    }
    return o+"]}";
}

// ---- morphospace/1 ----------------------------------------------------------
// Gene g (0..255) scales a value between lo and hi permille; 128 keeps the plan.
inline I around(int g,I lo,I hi) { return g<=128 ? lo+(1000-lo)*g/128 : 1000+(hi-1000)*(g-128)/127; }

struct Variation { int size=128, armor=128, limbs=128, sensors=128, collector=128, hue=128, pattern=128; };

inline std::string vector(const Plan& p,const Variation& v={}) {
    const I L=mul(p.lengthMm,around(v.size,750,1300));
    const I scale=p.lengthMm>0 ? L*1000/p.lengthMm : 1000;
    const I width=mul(mul(p.widthMm,scale),around(v.collector,880,1150));
    const I depth=mul(mul(p.depthMm,scale),around(v.armor,900,1120));
    const I leg=mul(mul(p.legMm,scale),around(v.limbs,800,1200));
    const I legW=mul(p.legWidthMm,scale);
    I eye=0;
    switch (p.niche) {
        case Niche::grazer: eye=75; break;
        case Niche::predator: eye=70; break;
        case Niche::flyer: eye=52; break;
        case Niche::crawler: eye=120; break;
        case Niche::swimmer: eye=83; break;
    }
    eye=std::clamp<I>(mul(mul(eye,p.eyePermille),around(v.sensors,700,1300)),0,400);
    // Individual colour: brightness from pattern, a slight hue drift.
    std::array<I,3> col=p.color, acc=p.accent;
    const I bright=around(v.pattern,800,1200), drift=(v.hue-128)/4;
    col[0]=std::clamp<I>(mul(col[0],bright)+drift,5,1000);
    col[2]=std::clamp<I>(mul(col[2],bright)-drift,5,1000);
    col[1]=std::clamp<I>(mul(col[1],bright),5,1000);
    std::array<I,3> limbCol{col[0]*8/10,col[1]*8/10,col[2]*8/10};
    const auto ratio=[&](I mm){ return milli(L>0 ? mm*scale/L : 0); };   // part / body length
    std::vector<std::string> a;
    auto add=[&](const std::string& kind,const std::string& layout,int count,I position,I spacing,I len,
                 I w,I d,int segments,const char* yaw,const char* pitch,const char* bend,const char* taper,
                 int digits,const std::array<I,3>& c) {
        std::string s="{\"kind\":\""+kind+"\",\"layout\":\""+layout+"\",\"count\":"+num(count)+
            ",\"position\":"+milli(position)+",\"spacing\":"+milli(spacing)+
            ",\"length\":"+milli(std::max<I>(len,1)/1)+",\"width\":"+milli(std::max<I>(w,1))+
            ",\"depth\":"+milli(std::max<I>(d,1))+",\"segments\":"+num(segments)+",\"yaw\":"+yaw+
            ",\"pitch\":"+pitch+",\"bend\":"+bend+",\"taper\":"+taper+",\"digits\":"+num(digits)+
            ",\"color\":"+rgbText(c)+"}";
        a.push_back(s);
    };
    // Lengths below are in mm; milli() prints metres. Clamp to 0.1 mm.
    const auto mm=[](I x){ return std::max<I>(x,1); };
    (void)mm;
    const int pairs=p.form==Form::flippered ? 0 : p.legPairs;
    if (p.form==Form::flippered) {
        // Long, broad fore flippers; hind flippers trail backwards past the body.
        add("fin","paired",1,715,0,leg,mul(L,110),mul(L,25),4,"2.430","-0.290","0.090","0.280",0,limbCol);
        add("fin","paired",1,60,0,leg*6/10,mul(L,100),mul(L,22),4,"2.900","-0.100","0.060","0.300",0,limbCol);
    }
    for (int k=0;k<pairs;++k) {
        // Hind legs at 0.19, front legs at 0.81 (posterior 0 .. anterior 1).
        I position=pairs==1 ? (p.niche==Niche::flyer ? 380 : 420) : 190+620*k/(pairs-1);
        if (p.skeleton==Skeleton::exo) position=pairs==1 ? 500 : 280+440*k/(pairs-1);
        const bool front=position>500;
        const char* bend=p.skeleton==Skeleton::exo ? "1.100" : pairs==1 ? "0.500" : front ? "-0.520" : position<500 ? "0.520" : "0.000";
        const char* pitch=p.sprawl || p.skeleton==Skeleton::exo ? "-0.700" : "-1.430";
        add("limb","paired",1,position,0,leg,legW,legW*115/100,p.skeleton==Skeleton::exo ? 3 : 4,
            p.niche==Niche::flyer ? "2.750" : "1.571",pitch,bend,p.skeleton==Skeleton::exo ? "0.300" : "0.480",
            p.niche==Niche::flyer || (p.form==Form::burrowing && front) ? 3 : 0,limbCol);   // claws: perch or dig
    }
    if (p.wingPairs) {
        const I wing=mul(p.wingMm,scale);
        if (p.skeleton==Skeleton::endo)
            add("wing","paired",1,650,0,wing,wing*37/100,L*10/100,7,"1.770","0.190","-0.230","0.210",0,limbCol);
        else
            add("wing","paired",2,560,180,wing,wing*45/100,std::max<I>(L*8/1000,1),3,"1.900","0.150","0.000","0.400",0,
                {std::min<I>(acc[0],900),std::min<I>(acc[1],900),std::min<I>(acc[2],900)});
    }
    if (p.form==Form::gliding) {
        // Flank membranes from behind the fore legs to before the hind legs.
        const I span=mul(p.wingMm,scale);
        add("membrane","paired",1,500,240,span,span*40/100,std::max<I>(L*25/1000,1),6,"1.571","0.080","0.000","0.500",0,
            {std::min<I>(acc[0],900),std::min<I>(acc[1],900),std::min<I>(acc[2],900)});
    }
    if (p.form==Form::tentacled) {
        const I arm=mul(mul(p.armMm,scale),around(v.limbs,800,1200));
        add("tentacle","ring",p.arms,1000,0,arm,mul(L,140),mul(L,120),14,"0.393","-0.740","0.590","0.075",0,limbCol);
    }
    if (p.form==Form::radial) {
        // The bell is as wide as `width`; tentacles hang from its rim.
        const I arm=mul(mul(p.armMm,scale),around(v.limbs,800,1200));
        add("tentacle","ring",p.arms,120,0,arm,std::max<I>(width*58/1000,1),std::max<I>(width*58/1000,1),8,
            "0.000","-1.450","-0.210","0.320",0,acc);
    }
    if (p.plates) {
        // Overlapping bands across the back, a fifth longer than their spacing.
        const I spacing=620/p.plates;
        add("plate","single",p.plates,500,spacing,mul(L,100),std::max<I>(mul(L,spacing)*12/10,1),std::max<I>(L*35/1000,1),8,
            "1.250","0.000","0.000","1.000",0,{acc[0]*7/10,acc[1]*7/10,acc[2]*7/10});
    }
    if (p.finPairs) {
        add("fin","paired",1,715,0,mul(L,219),mul(L,88),mul(L,26),4,"2.430","-0.290","0.090","0.280",0,acc);
        add("fin","paired",1,467,0,mul(L,174),mul(L,65),mul(L,23),4,"2.570","-0.940","0.060","0.210",0,acc);
        add("fin","single",1,540,0,mul(L,235),mul(L,33),mul(L,169),5,"3.141","1.010","-0.120","0.160",0,limbCol);
    }
    if (p.niche==Niche::swimmer && p.form==Form::legged) {
        // Caudal fin, or a tail fan for a shelled swimmer.
        add("fin","single",1,18,0,mul(L,279),mul(L,40),mul(L,94),5,"3.141","0.575","0.130","0.420",0,acc);
        add("fin","single",1,18,0,mul(L,279),mul(L,40),mul(L,94),5,"3.141","-0.575","-0.130","0.420",0,acc);
    }
    if (p.niche==Niche::flyer && p.tailMm)
        add("tail","single",1,0,0,mul(p.tailMm,scale)*47/100,mul(L,315),mul(L,70),5,"3.141","-0.120","0.080","1.650",0,limbCol);
    if (p.beak) add("beak","single",1,1000,0,mul(L,230),mul(L,125),mul(L,100),3,"0.000","-0.060","-0.120","0.060",0,{840,600,200});
    if (p.antennae)
        add("antenna","paired",1,1000,0,mul(p.antennaMm,scale),std::max<I>(L*15/1000,1),std::max<I>(L*15/1000,1),6,
            "0.470","0.190","0.280","0.320",0,limbCol);
    if (p.hornMm)
        // Antlers grow from the head; an antenna-like branch of horn.
        add("antenna","paired",1,1000,0,mul(p.hornMm,scale),mul(p.headMm,scale)*12/100,mul(p.headMm,scale)*12/100,5,
            "0.600","1.000","0.500","0.300",0,{560,480,360});
    std::string apps="[";
    for (std::size_t i=0;i<a.size();++i) apps+=(i ? "," : "")+a[i];
    apps+="]";
    const I head=p.headMm, neck=p.neckMm, tail=p.niche==Niche::flyer && p.form!=Form::gliding ? 0 : p.tailMm;
    const char* tilt=p.niche==Niche::flyer && p.form==Form::legged ? "0.240" : "0";
    I taper=p.niche==Niche::swimmer ? 190 : p.skeleton==Skeleton::exo ? 440 : p.niche==Niche::flyer ? 280 : 780;
    int segments=p.niche==Niche::swimmer ? 16 : p.skeleton==Skeleton::exo ? 8 : 14;
    const char* bend="0";
    const char* symmetry="bilateral";
    const char* sensorAt=p.skeleton==Skeleton::exo ? "0.680" : "0.910";
    std::string rays;
    switch (p.form) {
        case Form::legged: break;
        case Form::limbless: segments=32; bend="1.000"; taper=80; break;
        case Form::gliding: taper=500; break;
        case Form::tentacled: tilt="-1.571"; segments=16; taper=480; sensorAt="0.880"; break;
        case Form::radial: tilt="1.571"; segments=10; taper=120; symmetry="radial"; rays=",\"rays\":"+num(p.arms); break;
        case Form::burrowing: taper=std::min<I>(taper,600); break;
        case Form::flippered: taper=300; break;
    }
    // Morphospace covers: armour bands sit on bare skin, soft bodies are wet.
    const char* cover=p.cover==Cover::plates ? "skin" : p.skeleton==Skeleton::hydro ? "smooth" : name(p.cover);
    return std::string("{\"version\":\"morphospace/1\",\"plant\":0,\"symmetry\":\"")+symmetry+"\","+
        "\"segments\":"+num(segments)+rays+
        ",\"length\":"+milli(L)+",\"width\":"+milli(std::max<I>(width,1))+",\"depth\":"+milli(std::max<I>(depth,1))+
        ",\"tilt\":"+tilt+",\"bend\":"+bend+",\"taper\":"+milli(taper)+
        ",\"head\":"+ratio(head)+",\"neck\":"+ratio(neck)+",\"tail\":"+ratio(tail)+
        ",\"cover\":\""+cover+"\""+(p.cover==Cover::shell || p.skeleton==Skeleton::exo ? ",\"ribs\":8" : "")+
        ",\"color\":"+rgbText(col)+",\"accent\":"+rgbText(acc)+
        ",\"sensors\":"+num(p.eyes)+",\"sensorSize\":"+milli(eye)+
        ",\"sensorPosition\":"+sensorAt+
        ",\"variation\":0.050,\"appendages\":"+apps+"}";
}
} // namespace aiverse::genesis::bodyplan
