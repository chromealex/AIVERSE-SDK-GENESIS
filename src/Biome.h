#pragma once
// GENESIS biomes: one planet, many habitats, each with its own life.
//
// The planet is cut into 18 latitude bands (on a tidally locked planet: rings
// around the substellar point), and every band into eight land elevation
// classes on a windward and a leeward side, a continental shelf and the open
// ocean. Every cell gets its climate from the planet's own numbers:
//
//   insolation   daily-mean sunlight of every band and month from the axial
//                tilt, the orbit's eccentricity and the latitude (polar day
//                and night included); a locked planet's light falls with the
//                angle from the substellar point and never changes
//   temperature  global mean plus the insolation contrast, flattened by heat
//                transport (thick air, slow rotation, more ocean carry more
//                heat to the poles), lapse rate g/cp over the relief, seasons
//                damped and delayed by the heat capacity of air and sea
//   relief       mountains scale as 1/g (rock strength), the lapse rate as g,
//                so a heavy world has low mountains with the same cooling
//   rain         circulation cells per hemisphere follow rotation (Earth's
//                three: wet equator, dry subtropics, wet mid-latitudes); warm
//                air carries more water; the rain belt follows the sun; the
//                leeward interiors of big continents are dry
//
// The cell's vegetation is the plant plan (PlantPlan.h) of its own climate,
// and the biome is named from that vegetation's structure: canopy cover and
// leaf type, ground cover, the warmest and coldest month. Nothing is keyed by
// a preset name. Cells of one kind on one hemisphere form a biome, which gets
// its own plant and animal plans (BodyPlan.h) from its own climate.
//
// Food webs: net primary production of each layer, what each niche can eat
// (herbivory by layer, prey by the hunter-to-prey mass ratio), Lindeman
// transfer with endotherm and ectotherm production efficiencies, and the
// population density each flow supports (Kleiber field metabolism). Biomes
// are linked: grazers, flyers and swimmers migrate away from lean seasons
// to the nearest biome with food then, if their cruise speed covers the
// distance in time; hunters follow their main prey or hunt over the edge of
// a neighbouring biome. Day and night: daylight hours of every month, the
// diurnal temperature swing and the hours each niche is active.
//
// Integer arithmetic, and for the swing of a day Daily.h, whose doubles use only exact operations: an atlas is identical in both numeric modes.
#include "Behavior.h"
#include "Daily.h"
#include "BodyPlan.h"
#include "PlantPlan.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <functional>
#include <stdexcept>
#include <string>
#include <vector>

namespace aiverse::genesis::biome {
using I=std::int64_t;
using bodyplan::Niche;
using bodyplan::Environment;

inline constexpr int bands=18, months=12, landClasses=8;
inline constexpr I unit=1000000;            // fixed-point one for trigonometry

// Planet parameters: the body-plan environment plus the orbit and rotation.
struct Planet {
    Environment env;
    I tiltTenths=234;            // axial tilt, tenths of a degree
    I dayHours=24;               // solar day
    I orbitMilliAU=1000;
    I eccentricityPermille=17;
    I nightPermille=1000;        // light of its nights on the mean of a month, Earth 1000: its moons and the stars (Senses.h)
};

// ---- integer trigonometry (angles in tenths of a degree, values x 1e6) -------
inline I sinT(I tenths) {
    tenths%=3600;
    if (tenths<0) tenths+=3600;
    I sign=1;
    if (tenths>=1800) { tenths-=1800; sign=-1; }
    if (tenths>900) tenths=1800-tenths;
    // x in 1e9 fixed point, Taylor series to x^13 (error below 1e-9 on [0, pi/2]).
    const I x=tenths*3141592654/1800;
    const I x2=x*x/1000000000;
    I term=x, sum=x;
    for (I k=1;k<=6;++k) {
        term=-term*x2/1000000000/((2*k)*(2*k+1));
        sum+=term;
    }
    return sign*((sum+500)/1000);
}
inline I cosT(I tenths) { return sinT(tenths+900); }
// The angle in [lo, hi] (tenths) whose sine is s, for a sine rising on [lo, hi].
inline I asinT(I s) {
    I lo=-900, hi=900;
    while (lo<hi) {
        const I m=lo+(hi-lo+1)/2;
        if (sinT(m)<=s) lo=m; else hi=m-1;
    }
    return lo;
}
inline I acosT(I c) { return 900-asinT(c); }

// Daily-mean insolation at a latitude for a solar declination, in permille of
// the planet's global annual mean (S/4), and the daylight share (permille).
struct Sun { I flux=0, daylight=0; };
inline Sun daily(I latTenths,I declTenths) {
    const I sp=sinT(latTenths), cp=cosT(latTenths), sd=sinT(declTenths), cd=cosT(declTenths);
    const I ss=sp*sd/unit, cc=cp*cd/unit;
    I h0;                                    // half-day hour angle, tenths
    if (cc<=0) h0=ss>0 ? 1800 : 0;
    else {
        const I c=std::clamp<I>(-ss*unit/cc,-unit,unit);
        h0=c<=-unit ? 1800 : c>=unit ? 0 : acosT(c);
    }
    const I h0rad=h0*3141593/1800;           // x 1e6
    const I q=(h0rad*ss/unit+cc*sinT(h0)/unit)*unit/3141593;   // Q/S, x 1e6
    return {std::max<I>(q*4000/unit,0),h0*1000/1800};
}

// ---- kinds ---------------------------------------------------------------------
enum class Kind { ice, tundra, needleForest, broadleafForest, rainforest, succulentForest,
                  woodland, savanna, grassland, shrubland, desert, barren,
                  seaIce, reef, coast, ocean };
inline const char* name(Kind k) {
    switch (k) {
        case Kind::ice: return "ice";
        case Kind::tundra: return "tundra";
        case Kind::needleForest: return "needleleaf-forest";
        case Kind::broadleafForest: return "broadleaf-forest";
        case Kind::rainforest: return "rainforest";
        case Kind::succulentForest: return "succulent-forest";
        case Kind::woodland: return "woodland";
        case Kind::savanna: return "savanna";
        case Kind::grassland: return "grassland";
        case Kind::shrubland: return "shrubland";
        case Kind::desert: return "desert";
        case Kind::barren: return "barren";
        case Kind::seaIce: return "sea-ice";
        case Kind::reef: return "reef";
        case Kind::coast: return "coastal-sea";
        case Kind::ocean: return "open-ocean";
    }
    return "barren";
}
inline bool marine(Kind k) { return k==Kind::seaIce || k==Kind::reef || k==Kind::coast || k==Kind::ocean; }

// ---- cells ---------------------------------------------------------------------
enum class Ground { windward, leeward, shelf, deep };

struct Cell {
    int band=0;
    Ground ground=Ground::windward;
    int landClass=-1;            // 0..7 for land
    I latTenths=0;               // band centre (locked: angle from the substellar point - 90)
    I areaPpm=0;                 // share of the surface, millionths
    I elevationM=0;              // above sea level; negative: depth
    std::array<I,months> tempMilliC{}, rainMm{}, flux{}, daylight{};
    I meanMilliC=0, rainYearMm=0, fluxMean=0;
    I coldMilliC=0, warmMilliC=0;
    I nppGm2=0;                  // net primary production, g dry matter / m2 / year
    std::array<I,months> growth{};   // relative monthly production, any scale
    Kind kind=Kind::barren;
};

struct Climate {
    I nCells=3;                  // circulation cells per hemisphere
    I transportMilliC=62000;     // equator-to-pole contrast per unit of insolation
    I yearDays=365;              // local solar days per year
    I yearEarthDays=365;
    I radiusKm=6371;
    I diurnalMilliC=10000;       // day against night on open land, coldest to warmest: the planet's mean place (Daily.h)
    bool seasons=true, locked=false;
};

namespace detail {
inline I clampI(I v,I lo,I hi) { return std::clamp<I>(v,lo,hi); }
// Solar declination of month m (equal solar-longitude months, 0 = northern spring).
inline I declination(I tiltTenths,int m) {
    const I lambda=300*m+150;
    return asinT(sinT(tiltTenths)*sinT(lambda)/unit);
}
// Distance factor of the orbit at month m: (1 + e cos(lambda - perihelion))^2.
inline I distance(I e,int m) {
    const I lambda=300*m+150;
    const I d=1000+e*cosT(lambda-2830)/unit;
    return d*d/1000;
}
// Water carried by warm air: doubles every 12 C (Clausius-Clapeyron), 15 C is 1000.
inline I vapour(I milliC) { return plantplan::exp2Twelfths(clampI(milliC,-60000,60000)/1000-15); }
// Monthly growth of producers: warmth, light, water.
inline I growth(I milliC,I flux,I fluxMean,I rainMonth) {
    const I T=milliC/100;    // tenths C
    const I warm=clampI((T+20)*1000/140,0,1000)*clampI(1000-(T-350)*1000/150,0,1000)/1000;
    const I light=clampI(flux*1000/std::max<I>(fluxMean,1),0,2500);
    const I need=20+4*std::max<I>(T/10,0);
    const I wet=std::min<I>(rainMonth*1000/need,1000);
    return warm*light/1000*wet/1000;
}
// Field metabolism (kJ/day) of a body of mass m (mg): 4.8 M^0.734 for endotherms
// (M in g), a twelfth of it for ectotherms. Integer M^0.75 (sqrt * fourth root).
inline I fieldKJ(I massMg,bool endotherm) {
    const I g=std::max<I>(massMg/1000,1);
    const I root2=bodyplan::isqrt(g*1000000);              // sqrt(g) x 1000
    const I root4=bodyplan::isqrt(root2*1000);             // g^0.25 x 1000
    const I m075=root2*root4/1000;                         // g^0.75 x 1000
    I kj=48*m075/10;                                       // x 1000
    if (massMg<1000) kj=std::max<I>(kj*massMg/1000,1);     // below a gram, linear
    return std::max<I>(endotherm ? kj : kj/12,1);         // kJ/day x 1000
}
} // namespace detail

// Day against night at a latitude, coldest to warmest hour (Daily.h). The clouds are those that so much rain brings: a sixth of the sky over a
// desert, two thirds where all that the sun could dry up falls again.
inline daily::Place dayAt(const Planet& p,double latDeg,double meanC,double rainMm,bool sea=false,double leanDeg=0,double slopeK=0) {
    const auto& e=p.env; auto air=e; if (air.day_hours<=0) air.day_hours=p.dayHours;
    daily::Place d; d.latDeg=latDeg; d.leanDeg=leanDeg; d.slopeK=slopeK; d.meanC=meanC; d.rainMm=rainMm; d.flux=double(e.light_permille)/1000; d.gravityG=double(detail::clampI(e.gravity_mg,100,5000))/1000;
    d.airPa=double(e.pressure_Pa); d.molar=double(detail::clampI(e.molar_mg,2000,100000))*1e-6; d.dayHours=double(detail::clampI(p.dayHours,1,100000)); d.radiusM=6.371e6*d.gravityG; d.sea=sea; d.locked=e.locked!=0;
    d.windMps=3.3*double(bodyplan::surfaceWind(air,bodyplan::factors(air).density))/1000; d.cloud=.5; d.cloud=rainMm>0 ? .15+.5*daily::wetness(d) : 0; return d;
}
inline I diurnal(const Planet& p,double latDeg,double meanC,double rainMm,bool sea=false,double slopeK=0) { return I(std::llround(1000*daily::swing(dayAt(p,latDeg,meanC,rainMm,sea,0,slopeK)).air)); }

inline Climate climate(const Planet& p) {
    using bodyplan::sqrtP;
    Climate c;
    const auto& e=p.env;
    c.locked=e.locked!=0;
    const I tilt=p.tiltTenths>900 ? 1800-p.tiltTenths : p.tiltTenths;
    c.seasons=!c.locked && (tilt>0 || p.eccentricityPermille>0);
    const I g=detail::clampI(e.gravity_mg,100,5000);
    const I column=detail::clampI(e.pressure_Pa,1000,10000000)*1000/101325*1000/g;   // air mass, Earth 1000
    const I air=2000*1000/(1000+sqrtP(column));                  // heat transport: thick air flattens
    const I day=detail::clampI(p.dayHours,1,100000);
    const I spin=2000*1000/(1000+sqrtP(day*1000/24));             // fast spin keeps the contrast
    const I sea=1000+(710-detail::clampI(e.ocean_permille,0,1000))*3/10;
    c.transportMilliC=62000*air/1000*spin/1000*sea/1000;
    if (c.locked) c.transportMilliC=c.transportMilliC*6/10;   // day-night contrast (bright side compressed below)
    c.nCells=detail::clampI((3*sqrtP(24000/day)+500)/1000,1,7);
    // Kepler: years scale as a^1.5 around a Sun-like star.
    const I a=detail::clampI(p.orbitMilliAU,1,100000);
    c.yearEarthDays=std::max<I>(36525*a/1000*sqrtP(a)/1000/100,1);
    c.yearDays=std::max<I>(c.yearEarthDays*24/day,1);
    // Constant mean density: radius grows with surface gravity.
    c.radiusKm=6371*g/1000;
    // Long days and thin air swing harder between day and night: at 30 degrees, between which and the equator half of a planet lies.
    c.diurnalMilliC=diurnal(p,30,double(e.temperature_C),double(e.rain_mm));
    return c;
}

// ---- the atlas -----------------------------------------------------------------
struct Animal {
    Niche niche=Niche::grazer;
    bodyplan::Plan plan;
    behavior::Params moves;
    bool present=false;
    I intakeMgM2=0;              // food eaten, mg dry / m2 / year
    I productionMgM2=0;          // new body mass, mg dry / m2 / year
    I densityMilli=0;            // individuals per km2, thousandths
    const char* activity="diurnal";
    I activeStartTenths=0, activeHoursTenths=0;   // local clock, tenths of an hour from midnight
    int line=-1;                 // the evolved line (History.h) whose body this is, -1 for the cheapest plan
};

struct Link {
    int from=0, to=0;            // food web node indices
    I sharePermille=0;           // share of the eater's diet
    I flowMgM2=0;                // mg dry / m2 / year
};

struct Biome {
    int id=0;
    Kind kind=Kind::barren;
    int hemisphere=0;            // 1 north, -1 south, 0 locked day side ring
    const char* zone="temperate";  // tropical, temperate, continental, polar (Koppen's thermal groups)
    I areaPpm=0;
    I latMinTenths=0, latMaxTenths=0, latMeanTenths=0;
    I elevationM=0;
    std::array<I,months> tempMilliC{}, rainMm{}, daylight{}, growth{};
    I meanMilliC=0, coldMilliC=0, warmMilliC=0, rainYearMm=0, fluxMean=0, nppGm2=0;
    I diurnalMilliC=0;
    std::vector<plantplan::Plan> plants;
    std::array<Animal,5> animals;
    std::vector<std::string> nodes;  // food web: producers, animals, detritus
    std::vector<Link> web;
    std::vector<int> cells;
};

struct Migration {
    Niche niche=Niche::grazer;
    int from=0, to=0;            // biome ids
    int leave=0, back=0;         // months (0..11)
    I distanceKm=0, travelDays=0;
    const char* why="lean season";
};

struct Atlas {
    Planet planet;
    Climate climate;
    std::vector<Cell> cells;
    std::vector<Biome> biomes;
    std::vector<Migration> migrations;
    struct Edge { Niche niche; int hunter, prey; I flowMgM2; };   // cross-biome hunting
    std::vector<Edge> edges;
};

namespace detail {
// swingMilliC: half the annual range of the place's monthly means (its winter).
inline Environment local(const Planet& p,I milliC,I rainMm,I fluxMean,I swingMilliC=0) {
    Environment e=p.env;
    e.temperature_C=(milliC>=0 ? milliC+500 : milliC-500)/1000;
    e.rain_mm=rainMm;
    e.swing_C=std::max<I>(swingMilliC+500,0)/1000;
    e.day_hours=p.dayHours;
    // The planet's own wind: a locked planet keeps its day-night flow although
    // the cell below is no longer treated as the inhabited ring.
    if (p.env.locked && e.wind_permille<=0) e.wind_permille=bodyplan::surfaceWind(p.env,bodyplan::factors(p.env).density);
    // The cell's own light; the locked planet's ring choice is already the geometry here.
    e.light_permille=std::max<I>(p.env.light_permille*fluxMean/1000,1);
    e.locked=0;
    return e;
}

inline I cover(const std::vector<plantplan::Plan>& f,plantplan::Layer l) {
    const auto& p=f[std::size_t(l)];
    return p.viable ? p.coverPermille : 0;
}

// The biome of a cell from its vegetation and its water balance. Aridity is the
// plant model's evaporative demand over rain (PlantPlan.h; Earth 15 C, 900 mm is
// 1000), so CO2, pressure and heat move the desert edge too. Its thresholds are
// Koppen's dry climates in those units: semi-arid above 1500, arid above 3000.
inline Kind classify(const Cell& c,const std::vector<plantplan::Plan>& f,I aridity=1000) {
    using plantplan::Layer;
    const I cold=c.coldMilliC, warm=c.warmMilliC;
    if (c.ground==Ground::shelf || c.ground==Ground::deep) {
        if (warm< -1800) return Kind::seaIce;
        if (c.ground==Ground::shelf) return cold>=18000 ? Kind::reef : Kind::coast;
        return Kind::ocean;
    }
    if (warm<0) return Kind::ice;
    const I canopy=cover(f,Layer::canopy), shrub=cover(f,Layer::shrub), ground=cover(f,Layer::ground);
    if (canopy+shrub+ground==0) return c.meanMilliC<0 ? Kind::ice : Kind::barren;
    if (warm<10000 && canopy<150) return Kind::tundra;
    const auto& top=f[std::size_t(Layer::canopy)];
    const bool succulent=top.stem==plantplan::Stem::succulent;
    // A dry season: at least three months under a third of the wettest month.
    I wettest=0;
    for (auto r:c.rainMm) wettest=std::max(wettest,r);
    int dry=0;
    for (auto r:c.rainMm) dry+=r*3<wettest;
    const bool tropical=cold>=15000;
    // Needle trees close their canopy at a lower cover than broad crowns.
    const bool closed=canopy>=350 || (canopy>=150 && top.leaf==plantplan::Leaf::needle && !succulent);
    if (closed && aridity<1500) {
        if (succulent) return Kind::succulentForest;
        if (top.leaf==plantplan::Leaf::needle) return Kind::needleForest;
        if (cold>=18000 && c.rainYearMm>=1500 && dry<3) return Kind::rainforest;
        return Kind::broadleafForest;
    }
    if (aridity>=3000) return succulent && canopy>=150 ? Kind::succulentForest : Kind::desert;
    if (aridity>=1500) {
        if (succulent && canopy>=150) return Kind::succulentForest;
        if (shrub*2>ground*3) return Kind::shrubland;
        return tropical && dry>=3 ? Kind::savanna : Kind::grassland;
    }
    if (canopy>=150) return succulent ? Kind::succulentForest : tropical && dry>=3 ? Kind::savanna : Kind::woodland;
    if (ground>=200) return Kind::grassland;
    if (shrub>=60) return Kind::shrubland;
    return Kind::desert;
}

// Net primary production of a land cell (g/m2/yr): Earth rainforest about
// 2200, temperate forest 1100, grassland 600, tundra 100, desert 70.
inline I landNpp(const Environment& e,const std::vector<plantplan::Plan>& f) {
    using plantplan::Layer;
    const I prod=bodyplan::factors(e).productivity;
    const I canopy=cover(f,Layer::canopy);
    const I under=std::max(cover(f,Layer::shrub),cover(f,Layer::ground));
    const I total=std::min<I>(canopy+(1000-std::min<I>(canopy,1000))*under/1000,1000);
    return 1400*std::min<I>(prod,3000)/1000*total/1000;
}
// Marine production: sunlight, and cold water mixes up nutrients.
inline I seaNpp(Kind k,I milliC,I fluxMean) {
    const I nutrients=clampI(1000+(15000-milliC)*40/1000,500,2000);
    const I light=clampI(fluxMean,0,4000);
    switch (k) {
        case Kind::seaIce: return 20*light/1000;
        case Kind::reef: return 2000*light/1000;
        case Kind::coast: return 400*light/1000*nutrients/1000;
        default: return 125*light/1000*nutrients/1000;
    }
}
} // namespace detail

// Producer layers each niche eats (permille of the layer's production).
inline I herbivory(Niche n,plantplan::Layer l) {
    using plantplan::Layer;
    switch (n) {
        case Niche::grazer: return l==Layer::canopy ? 10 : l==Layer::shrub ? 40 : l==Layer::ground ? 80 : 0;
        case Niche::crawler: return l==Layer::canopy ? 50 : l==Layer::shrub ? 80 : l==Layer::ground ? 100 : 0;
        case Niche::flyer: return l==Layer::canopy ? 10 : l==Layer::shrub ? 15 : l==Layer::ground ? 15 : 0;  // seeds, fruit, nectar
        case Niche::swimmer: return l==Layer::aquatic ? 400 : 0;
        default: return 0;
    }
}
// Can a hunter take this prey? The prey's mass against the hunter's.
inline bool canEat(const bodyplan::Plan& hunter,const bodyplan::Plan& prey) {
    if (!hunter.viable || !prey.viable || hunter.niche==prey.niche) return false;
    if (hunter.niche==Niche::grazer || hunter.niche==Niche::crawler) return false;
    if (hunter.niche==Niche::swimmer) return false;    // filter and plankton feeder here
    // Pack hunters take prey several times their size, lone ambushers about their own;
    // flyers take the young and the small. Too small is not worth the chase.
    const I up=hunter.niche==Niche::flyer ? 5 :
               hunter.thermo==bodyplan::Thermo::endotherm ? 4 : 2;
    return prey.massMg<=hunter.massMg*up && prey.massMg*20000>=hunter.massMg;
}
inline I exploitation(Niche prey) {
    switch (prey) {
        case Niche::grazer: return 300;
        case Niche::crawler: return 300;
        case Niche::flyer: return 100;
        case Niche::swimmer: return 200;
        default: return 0;
    }
}

namespace detail {
// Which niches can live in a biome at all.
inline bool lives(Kind k,Niche n) {
    if (k==Kind::ice || k==Kind::barren) return n==Niche::predator || n==Niche::flyer;   // only if fed from outside
    if (marine(k)) return n==Niche::swimmer || n==Niche::flyer;
    return n!=Niche::swimmer;
}

inline void web(Biome& b,const Planet& p) {
    using plantplan::Layer;
    b.nodes.clear(); b.web.clear();
    // Producer production by layer, mg/m2/yr.
    std::array<I,4> npp{};
    if (marine(b.kind)) npp[std::size_t(Layer::aquatic)]=b.nppGm2*1000;
    else {
        I sum=0;
        for (auto l:plantplan::layers) if (l!=Layer::aquatic) sum+=cover(b.plants,l);
        for (auto l:plantplan::layers)
            if (l!=Layer::aquatic && sum>0) npp[std::size_t(l)]=b.nppGm2*1000*cover(b.plants,l)/sum;
    }
    for (auto l:plantplan::layers) b.nodes.push_back(std::string("plants:")+plantplan::name(l));
    for (auto n:bodyplan::niches) b.nodes.push_back(bodyplan::name(n));
    b.nodes.push_back("detritus");
    const int detritus=int(b.nodes.size())-1;
    auto node=[](Niche n){ return 4+int(n); };
    std::array<I,5> intake{};
    std::array<std::vector<Link>,5> diet;
    // Herbivory.
    for (auto n:bodyplan::niches) {
        auto& a=b.animals[std::size_t(n)];
        if (!a.present) continue;
        for (auto l:plantplan::layers) {
            const I flow=npp[std::size_t(l)]*herbivory(n,l)/1000;
            if (flow<=0) continue;
            // Flyers that hunt insects eat few plants.
            diet[std::size_t(n)].push_back({int(l),node(n),0,flow});
            intake[std::size_t(n)]+=flow;
        }
    }
    // Production of the herbivores, then predation level by level (prey first).
    auto produce=[&](Niche n) {
        auto& a=b.animals[std::size_t(n)];
        const bool warm=a.plan.thermo==bodyplan::Thermo::endotherm;
        const I assimilation=n==Niche::predator ? 800 : 500;
        a.intakeMgM2=intake[std::size_t(n)];
        a.productionMgM2=a.intakeMgM2*assimilation/1000*(warm ? 25 : 200)/1000;
    };
    for (auto n:{Niche::grazer,Niche::crawler,Niche::swimmer}) produce(n);
    for (auto hunter:{Niche::flyer,Niche::predator}) {
        auto& h=b.animals[std::size_t(hunter)];
        if (!h.present) continue;
        for (auto prey:bodyplan::niches) {
            const auto& q=b.animals[std::size_t(prey)];
            if (!q.present || !canEat(h.plan,q.plan)) continue;
            // Shared prey is split between the hunters that can take it.
            int hunters=0;
            for (auto other:{Niche::flyer,Niche::predator})
                if (b.animals[std::size_t(other)].present && canEat(b.animals[std::size_t(other)].plan,q.plan)) ++hunters;
            const I flow=q.productionMgM2*exploitation(prey)/1000/std::max(hunters,1);
            if (flow<=0) continue;
            diet[std::size_t(hunter)].push_back({node(prey),node(hunter),0,flow});
            intake[std::size_t(hunter)]+=flow;
        }
        produce(hunter);
    }
    // Densities, and niches the food cannot carry (fewer than one per 100 km2).
    for (auto n:bodyplan::niches) {
        auto& a=b.animals[std::size_t(n)];
        if (!a.present) continue;
        const bool warm=a.plan.thermo==bodyplan::Thermo::endotherm;
        const I assimilation=n==Niche::predator ? 800 : 500;
        // Food a body needs per year, mg dry (20 kJ per g).
        const I needMg=fieldKJ(a.plan.massMg,warm)*365/20*1000/assimilation;
        a.densityMilli=a.intakeMgM2*1000000000/std::max<I>(needMg,1);
        if (a.densityMilli<10) { a.present=false; a.densityMilli=0; a.intakeMgM2=0; a.productionMgM2=0; diet[std::size_t(n)].clear(); }
    }
    // Prey too scarce to persist feeds no one.
    for (auto n:bodyplan::niches) {
        auto& d=diet[std::size_t(n)];
        d.erase(std::remove_if(d.begin(),d.end(),[&](const Link& l){
            return l.from>=4 && !b.animals[std::size_t(l.from-4)].present; }),d.end());
    }
    for (auto n:bodyplan::niches) {
        auto& d=diet[std::size_t(n)];
        I total=0;
        for (const auto& l:d) total+=l.flowMgM2;
        for (auto& l:d) { l.sharePermille=l.flowMgM2*1000/std::max<I>(total,1); b.web.push_back(l); }
    }
    // Everything not eaten or burnt ends as detritus.
    for (auto l:plantplan::layers) {
        I eaten=0;
        for (const auto& k:b.web) if (k.from==int(l)) eaten+=k.flowMgM2;
        if (npp[std::size_t(l)]>eaten) b.web.push_back({int(l),detritus,0,npp[std::size_t(l)]-eaten});
    }
    for (auto n:bodyplan::niches) {
        const auto& a=b.animals[std::size_t(n)];
        if (a.present && a.productionMgM2/2>0) b.web.push_back({node(n),detritus,0,a.productionMgM2/2});
    }
    (void)p;
}

// When an animal of the niche is about: warmth, light and its eyes.
inline void activity(Animal& a,const Biome& b,const Climate& c,I dayHours) {
    (void)c;
    const auto& p=a.plan;
    I lit=0;
    for (auto d:b.daylight) lit+=d;
    lit/=months;
    const I dayTenths=dayHours*10;
    const I litTenths=dayTenths*lit/1000;
    const bool hot=b.warmMilliC>=30000;
    const bool cold=p.thermo==bodyplan::Thermo::ectotherm && b.warmMilliC<20000;
    const I noon=dayTenths/2;
    const char* kind="diurnal";
    if (lit>=990 || lit<=10) kind="cathemeral";        // permanent day or night
    else if (p.niche==Niche::swimmer) kind="cathemeral";
    else if (p.niche==Niche::predator && p.eyePermille>=1100) kind="nocturnal";
    else if (p.niche==Niche::predator) kind="crepuscular";
    else if (hot && !cold) kind="crepuscular";
    else if (p.niche==Niche::crawler && p.thermo==bodyplan::Thermo::ectotherm) kind="diurnal";
    a.activity=kind;
    const std::string k=kind;
    if (k=="cathemeral") { a.activeStartTenths=0; a.activeHoursTenths=dayTenths; }
    else if (k=="diurnal") {
        const I span=cold ? litTenths/2 : litTenths;
        a.activeStartTenths=noon-span/2; a.activeHoursTenths=span;
    } else if (k=="nocturnal") {
        const I night=dayTenths-litTenths;
        a.activeStartTenths=(noon+litTenths/2)%std::max<I>(dayTenths,1); a.activeHoursTenths=night;
    } else {
        // Dawn and dusk: an eighth of the day around each, reported from dusk.
        const I span=std::max<I>(dayTenths/4,10);
        a.activeStartTenths=(noon+litTenths/2-span/4+dayTenths)%std::max<I>(dayTenths,1); a.activeHoursTenths=span;
    }
}
} // namespace detail

namespace detail {
inline I bandWeight(int b) {   // sin(upper) - sin(lower), x 1e6 (all bands sum to 2e6)
    return sinT(-800+100*I(b))-sinT(-900+100*I(b));
}
// The longest run of months under a threshold, cyclic: first month and length.
inline std::pair<int,int> leanRun(const std::array<I,months>& g,I threshold) {
    int bestStart=0, bestLen=0;
    for (int s=0;s<months;++s) {
        if (g[std::size_t(s)]>=threshold || g[std::size_t((s+months-1)%months)]<threshold) continue;
        int n=0;
        while (n<months && g[std::size_t((s+n)%months)]<threshold) ++n;
        if (n>bestLen) { bestLen=n; bestStart=s; }
    }
    if (bestLen==0) {
        int all=0;
        for (auto v:g) all+=v<threshold;
        if (all==months) return {0,months};
    }
    return {bestStart,bestLen};
}
inline bool adjacent(const Cell& a,const Cell& b) {
    const bool land=a.landClass>=0, otherLand=b.landClass>=0;
    if (a.band==b.band) {
        if (land && otherLand)
            return (a.ground==b.ground && std::abs(a.landClass-b.landClass)==1) ||
                   (a.ground!=b.ground && a.landClass==b.landClass);
        if (land!=otherLand) {
            const Cell& l=land ? a : b;
            const Cell& s=land ? b : a;
            return l.landClass==0 && s.ground==Ground::shelf;
        }
        return a.ground!=b.ground;   // shelf and deep
    }
    if (std::abs(a.band-b.band)!=1) return false;
    return a.ground==b.ground && a.landClass==b.landClass;
}
} // namespace detail

// Who lives in a biome's niche instead of the cheapest plan of its climate:
// fills the animal's plan (and line) and returns true, or false for the
// cheapest plan. History.h passes the evolved lines of each biome here.
using Species=std::function<bool(const Biome&,Niche,const Environment&,Animal&)>;

// The planet's cells, biomes, food webs and the links between biomes.
/// Sunlight and temperature at the level of the sea, by latitude band and month: months are equal steps of solar longitude, the first begins with the
/// northern spring. Milli C. Besides the atlas it serves whoever needs the climate of a place alone (examples/planet/Bands.h).
struct Year {
    std::array<std::array<I,months>,bands> flux{}, lit{}, land{}, sea{};       // sunlight, 1000: the mean of planet and year; daylight, permille of the day
    std::array<I,bands> w{};            // area of a band
    I weight=0;
};
inline Year year(const Planet& p,const Climate& c) {
    using namespace detail;
    Year yr; auto &flux=yr.flux, &lit=yr.lit, &landT=yr.land, &seaT=yr.sea; auto& w=yr.w; I& weight=yr.weight;
    const auto& e=p.env;
    const I tilt=p.tiltTenths>900 ? 1800-p.tiltTenths : std::clamp<I>(p.tiltTenths,0,900);
    const I ecc=clampI(p.eccentricityPermille,0,800);
    const I g=clampI(e.gravity_mg,100,5000);

    // Sunlight of every band and month, normalised to a global annual mean of 1000.
    I total=0;
    for (int b=0;b<bands;++b) {
        w[std::size_t(b)]=bandWeight(b);
        const I lat=-850+100*I(b);
        for (int m=0;m<months;++m) {
            Sun s;
            if (c.locked) {
                const I angle=lat+900;          // from the substellar point
                s.flux=std::max<I>(cosT(angle),0)*4000/unit;
                s.daylight=angle<900 ? 1000 : 0;
            } else {
                s=daily(lat,declination(tilt,m));
                s.flux=s.flux*distance(ecc,m)/1000;
            }
            flux[std::size_t(b)][std::size_t(m)]=s.flux;
            lit[std::size_t(b)][std::size_t(m)]=s.daylight;
            total+=s.flux*w[std::size_t(b)]/1000;
        }
        weight+=w[std::size_t(b)]*months/1000;
    }
    for (auto& row:flux) for (auto& q:row) q=q*1000*weight/std::max<I>(total,1);

    // Temperatures: annual contrast, seasons damped by heat capacity, delayed a month on
    // land and two at sea.
    const I column=clampI(e.pressure_Pa,1000,10000000)*1000/101325*1000/g;
    const I inertia=2000*1000/(1000+bodyplan::sqrtP(column));
    const I yf=std::min<I>(c.yearEarthDays*1000/(c.yearEarthDays+60)*425/365,1150);
    const I landAmp=24*inertia/1000*yf, seaAmp=8*inertia/1000*yf;   // milli C per permille of flux
    std::array<I,bands> qMean{}, bandMilliC{};
    for (int b=0;b<bands;++b) {
        I s=0;
        for (auto q:flux[std::size_t(b)]) s+=q;
        qMean[std::size_t(b)]=s/months;
        // A locked day side radiates its heat away fast: above the mean, warming grows
        // with the square root of the light.
        const I excess=c.locked && qMean[std::size_t(b)]>1000 ? bodyplan::sqrtP(qMean[std::size_t(b)])-1000 : qMean[std::size_t(b)]-1000;
        bandMilliC[std::size_t(b)]=e.temperature_C*1000+c.transportMilliC*excess/1000;
        for (int m=0;m<months;++m) {
            const I ql=flux[std::size_t(b)][std::size_t((m+months-1)%months)]-qMean[std::size_t(b)];
            const I qs=flux[std::size_t(b)][std::size_t((m+months-2)%months)]-qMean[std::size_t(b)];
            // Snow reflects the summer sun where the year is cold (ice-albedo).
            const I snow=clampI((bandMilliC[std::size_t(b)]+30000)*1000/30000,400,1000);
            const I up=landAmp*ql/1000;
            landT[std::size_t(b)][std::size_t(m)]=bandMilliC[std::size_t(b)]+(c.seasons ? (up>0 ? up*snow/1000 : up) : 0);
            seaT[std::size_t(b)][std::size_t(m)]=bandMilliC[std::size_t(b)]+(c.seasons ? seaAmp*qs/1000 : 0);
        }
    }
    return yr;
}

/// Rain of every band and month, mm: circulation cells, warm air, the rain belt following the sun.
inline std::array<std::array<I,months>,bands> rains(const Planet& p,const Climate& c,const Year& yr) {
    using namespace detail;
    const auto& e=p.env; const auto &seaT=yr.sea; const auto& w=yr.w; const I weight=yr.weight;
    const I tilt=p.tiltTenths>900 ? 1800-p.tiltTenths : std::clamp<I>(p.tiltTenths,0,900);
    std::array<std::array<I,months>,bands> rain{};
    I rainTotal=0;
    for (int b=0;b<bands;++b) {
        const I lat=-850+100*I(b);
        for (int m=0;m<months;++m) {
            I pattern;
            if (c.locked) pattern=300+1700*std::max<I>(cosT(lat+900),0)/unit;
            else {
                const I shift=c.seasons ? declination(tilt,m)*5/10 : 0;
                const I phi=std::min<I>(std::abs(lat-shift),900);
                pattern=1000+800*cosT(c.nCells*2*phi)/unit;
            }
            const I r=pattern*vapour(seaT[std::size_t(b)][std::size_t(m)])/1000;
            rain[std::size_t(b)][std::size_t(m)]=r;
            rainTotal+=r*w[std::size_t(b)]/1000;
        }
    }
    const I rainScale=clampI(e.rain_mm,0,10000)*weight*1000/std::max<I>(rainTotal,1);   // x 1000
    for (auto& row:rain) for (auto& r:row) r=r*rainScale/1000/months;
    return rain;
}

/// K a degree of latitude that it gets colder towards the nearer pole, on land; m: the month, -1: the whole year.
inline double slope(const Year& yr,double latDeg,int m=-1) {
    const double at=std::clamp((latDeg+85)/10,1.,double(bands-2)); const int i=int(std::lround(at)), way=latDeg<0 ? -1 : 1; double k=0;
    for (int n=0;n<months;++n) if (m<0 || n==m) k+=double(yr.land[std::size_t(i-way)][std::size_t(n)]-yr.land[std::size_t(i+way)][std::size_t(n)])/20000/(m<0 ? months : 1);
    return std::max(k,0.);
}
/// The year of one place at the level of the sea, for whoever needs no atlas: houses, fields, stores. Months as in Year.
struct PlaceYear {
    std::array<double,months> tempC{}, rainMm{}, light{};     // light: 1 the mean of planet and year
    double meanC=0, seasonK=0;       // half of the way from the coldest month to the warmest
    double dayK=0;                   // the whole way from the coldest hour to the warmest, mean of the year
    std::array<double,months> dayMonthK{};      // and of every month
    double rainMmYear=0, wettest=1;  // of the mean month
    int dryMonths=0;                 // with less than a third of the wettest
    daily::Rains years;              // how one year differs from another
    std::array<double,months> white{}, snowKg{};      // share of the ground under snow and how much lies on a square metre of it, middle of the month
    std::array<daily::Place,months> days{};           // for src/Hours.h: the weather by the hour
};
/// Share of the air over a place that still has the warmth of the sea. At the shore nearly all winds of the west come from there; inland the ground takes it over in the time that
/// its glow and stirring need to warm a mile of air, five days with us, and so far does the wind carry it.
// GIVEN(sea-reach): nine tenths at the shore, the wind as at the ground, and a land far from all seas that sways a quarter more than the mean of its band: fitted to the seasons of
// 46 stations of the Earth, missed by 24 % on the mean; shores under a wind from the land, as Boston's and Beijing's, sway twice as much; replaced by the winds of the planet.
inline double seaAir(const daily::Place& p, double seaKm) {
    if (seaKm<0 || p.airPa<600) return 0;
    const double T=std::max(30.,p.meanC+273.15), takes=4*5.670374e-8*T*T*T+10*p.airPa/101325, holds=1500*p.airPa*p.molar/(8.314*T)*3.5*8.314/p.molar;
    return .9*dmath::exp(-seaKm*1000/std::max(1.07*p.windMps*holds/takes,1e4));
}
/// The snow of a year: what falls on days of frost lies, what warm days melt goes, first where little lies. Wind and trees heap it unevenly, so half of it melted leaves the ground in patches (Liston 2004).
// GIVEN(snow-patches): depths stray by half from place to place, as on plains with some trees; replaced by the relief and the wind of the place.
inline void snows(PlaceYear& o, double yearDays) {
    constexpr int parts=10; constexpr double zeta=.4724; double fell=0, gone=0, lies=0;      // zeta: of a lognormal law with a spread of one half
    const auto below=[](double x) { const double t=1/(1+.2316419*std::fabs(x)), q=.3989423*dmath::exp(-x*x/2)*t*(.3193815+t*(-.3565638+t*(1.781478+t*(-1.821256+t*1.330274)))); return x>0 ? 1-q : q; };
    /// Millimetres of water that still lie on the mean, and the share of the ground under them.
    const auto lay=[&](double fell_, double gone_, double& white) { const double d=gone_<=0 ? -9 : (dmath::log(gone_/fell_)+zeta*zeta/2)/zeta; white=1-below(d); return std::max(0.,(1-below(d-zeta))*fell_-gone_*white); };
    const double span=yearDays/months/parts; for (int round=0;round<2;++round) for (int i=0;i<months*parts;++i) {
        const double at=(i+.5)/parts-.5; const int m=(int(std::floor(at))+months)%months, n=(m+1)%months; const double k=at-std::floor(at);
        const auto mix=[&](const auto& a) { return a[std::size_t(m)]*(1-k)+a[std::size_t(n)]*k; };
        const auto& p=o.days[std::size_t(i/parts)]; const double C=mix(o.tempC), rain=mix(o.rainMm)/parts, off=std::max(daily::strays(p),1.), z=C/off;
        const double frost=1-below((C-1)/off), warm=C*below(z)+off*.3989423*dmath::exp(-z*z/2);      // days on which it snows; degrees over zero, mean of all days
        const double T=273.15, stirs=3.5*8.314/p.molar*p.airPa*p.molar/(8.314*T)*p.windMps*.0015, takes=4*5.670374e-8*T*T*T+stirs, melts=takes*86400/3.34e5;      // mm a day for a degree: what a wet snow gets by glow and wind, which warm air over ice hardly stirs
        const double cold=warm-C, back=86400/3.34e5/(1/takes+std::max(lies,5.)/250/.2);      // days under zero freeze again what the warm ones have melted, through the snow over it
        const double net=rain*frost-std::max(warm*melts-cold*back,0.)*span; double left=0, white=0;
        if (net<0) gone-=net;
        else if (gone>0) {      // fresh snow lies over the bare patches as well: some millimetres of it, and the ground is white and even again
            const double deep=lay(fell,gone,white)+net; gone*=dmath::exp(-net/3); if (gone<.05) gone=0; double low=deep, top=deep+gone; if (gone>0) for (int n=0;n<10;++n) { const double mid=(low+top)/2; (lay(mid,gone,white)<deep ? low : top)=mid; } fell=low;
        } else fell+=net;
        if (fell>.01) left=lay(fell,gone,white);
        if (white<.02 || left<.05) { fell=gone=0; left=white=0; }
        lies=white>0 ? left/white : 0;
        white*=1-dmath::exp(-left/3);      // a few millimetres of water do not hide the grass
        if (round==1 && i%parts==parts/2) { o.white[std::size_t(i/parts)]=white; o.snowKg[std::size_t(i/parts)]=white>0 ? left/std::max(white,.05) : 0; }
        if (round==0 && i==months*parts-1 && left>0 && *std::max_element(o.tempC.begin(),o.tempC.end())<0) { fell=std::min(fell,2000.); gone=std::min(gone,fell); }      // it never goes: a glacier, whose depth does not matter here
    }
}
/// rainMm, meanC: what is known of the place itself; the months keep the shape that the planet gives them. inland: how much more the seasons swing than in the mean of the band; below 0: as seaKm says. highM: over the sea, for its thinner air; its cold is already in meanC. seaKm: how far the open sea is, -1: too far or unknown; its air blurs day and night (Daily.h).
/// The climate of a whole planet by bands and months, for whoever asks for many of its places.
struct Yearly { Climate climate; Year year; std::array<std::array<I,months>,bands> rain{}; };
inline Yearly yearly(const Planet& p) { Yearly o; o.climate=climate(p); o.year=year(p,o.climate); o.rain=rains(p,o.climate,o.year); return o; }
/// This one leaves out dayK and dayMonthK, which are dear: a scene asks for them month by month (days, daily::swing).
inline PlaceYear placeMonths(const Planet& p,const Yearly& all,double latDeg,double meanC,double rainMm,double inland=-1,double seaKm=-1,double highM=0) {
    const auto& c=all.climate; const auto& yr=all.year; const auto& wet=all.rain; PlaceYear o; const double salt=inland<0 ? seaAir(dayAt(p,latDeg,meanC,rainMm),seaKm) : 0; if (inland<0) inland=seaKm<0 ? 1 : 1.25;      // the bands are means of coast and inland (src/Globe.h)
    const double at=std::clamp((latDeg+85)/10,0.,double(bands-1)); const int i=std::min(int(at),bands-2); const double k=at-i; const auto mix=[&](const auto& a,int m) { return double(a[std::size_t(i)][std::size_t(m)])*(1-k)+double(a[std::size_t(i+1)][std::size_t(m)])*k; };
    double t=0, r=0; for (int m=0;m<months;++m) { const auto n=std::size_t(m); o.tempC[n]=(mix(yr.land,m)*(1-salt)*inland+mix(yr.sea,m)*salt)/1000; o.rainMm[n]=mix(wet,m); o.light[n]=mix(yr.flux,m)/1000; t+=o.tempC[n]/months; r+=o.rainMm[n]; }
    double cold=1e9, warm=-1e9, most=0; for (int m=0;m<months;++m) { const auto n=std::size_t(m); o.tempC[n]=meanC+o.tempC[n]-t; o.rainMm[n]=r>0 ? o.rainMm[n]*rainMm/r : rainMm/months; cold=std::min(cold,o.tempC[n]); warm=std::max(warm,o.tempC[n]); most=std::max(most,o.rainMm[n]); }
    o.meanC=meanC; o.seasonK=(warm-cold)/2; o.rainMmYear=rainMm; o.wettest=rainMm>0 ? most*months/rainMm : 1; for (const double x:o.rainMm) o.dryMonths+=x*3<most;
    const auto d=dayAt(p,latDeg,meanC,rainMm); const I tilt=p.tiltTenths>900 ? 1800-p.tiltTenths : std::clamp<I>(p.tiltTenths,0,900);
    for (int m=0;m<months;++m) { const auto n=std::size_t(m); auto here=dayAt(p,latDeg,o.tempC[n],rainMm,false,double(detail::declination(tilt,m))/10,slope(yr,latDeg,m)); here.seaC=mix(yr.sea,m)/1000; here.seaKm=here.seaC>-2 ? seaKm : -1; if (highM>0) here.airPa*=dmath::exp(-highM*here.gravityG*9.80665*here.molar/(8.314*std::max(meanC+273.15,30.))); o.days[n]=here; }
    if (rainMm>0 && double(p.env.pressure_Pa)>=600) snows(o,double(c.yearDays)*double(std::max<I>(p.dayHours,1))/24);
    for (int m=0;m<months;++m) { const auto n=std::size_t(m); auto& here=o.days[n]; here.white=o.white[n]; if (o.white[n]>0) here.snowKg=o.snowKg[n]; }
    o.years=daily::rains(d,double(c.yearDays)*double(std::max<I>(p.dayHours,1))); return o;
}
inline PlaceYear placeYear(const Planet& p,double latDeg,double meanC,double rainMm,double inland=-1,double seaKm=-1,double highM=0) {
    auto o=placeMonths(p,yearly(p),latDeg,meanC,rainMm,inland,seaKm,highM);
    for (int m=0;m<months;++m) { const auto n=std::size_t(m); const auto& here=o.days[n]; o.dayMonthK[n]=daily::swing(here).air; o.dayK+=o.dayMonthK[n]/months; }
    return o;
}

inline Atlas atlas(const Planet& p,const Species& species={}) {
    using namespace detail;
    Atlas at;
    at.planet=p;
    const auto c=climate(p);
    at.climate=c;
    const auto& e=p.env;
    const I ocean=clampI(e.ocean_permille,0,1000);
    const I g=clampI(e.gravity_mg,100,5000);

    // Sunlight and temperatures of every band and month.
    const Year yr=year(p,c); const auto &flux=yr.flux, &lit=yr.lit, &landT=yr.land, &seaT=yr.sea; const auto& w=yr.w;

    const auto rain=rains(p,c,yr);

    // Cells.
    const I lee=150+ocean*ocean*700/1000000;      // interior share of rain
    const I windward=2000-lee;
    const I peak=4800*1000/g;                     // relief: mountains scale as 1/g
    for (int b=0;b<bands;++b) {
        const I area=w[std::size_t(b)]/2;          // ppm of the surface
        auto add=[&](Ground gr,int k,I share) {
            if (share<=0) return;
            Cell cell;
            cell.band=b; cell.ground=gr; cell.landClass=k;
            cell.latTenths=-850+100*I(b);
            cell.areaPpm=share;
            const bool land=k>=0;
            if (land) cell.elevationM=peak*(2*k+1)*(2*k+1)*(2*k+1)/4096;
            else cell.elevationM=gr==Ground::shelf ? -100 : -4000*1000/g;
            const I lapse=land ? 65*cell.elevationM/10*g/1000 : 0;   // 6.5 C/km at 1 g
            const I wet=gr==Ground::windward ? windward : gr==Ground::leeward ? lee : 1000;
            for (int m=0;m<months;++m) {
                cell.tempMilliC[std::size_t(m)]=(land ? landT : seaT)[std::size_t(b)][std::size_t(m)]-lapse;
                cell.rainMm[std::size_t(m)]=rain[std::size_t(b)][std::size_t(m)]*wet/1000;
                cell.flux[std::size_t(m)]=flux[std::size_t(b)][std::size_t(m)];
                cell.daylight[std::size_t(m)]=lit[std::size_t(b)][std::size_t(m)];
            }
            I sum=0, r=0, q=0;
            cell.coldMilliC=cell.warmMilliC=cell.tempMilliC[0];
            for (int m=0;m<months;++m) {
                sum+=cell.tempMilliC[std::size_t(m)]; r+=cell.rainMm[std::size_t(m)]; q+=cell.flux[std::size_t(m)];
                cell.coldMilliC=std::min(cell.coldMilliC,cell.tempMilliC[std::size_t(m)]);
                cell.warmMilliC=std::max(cell.warmMilliC,cell.tempMilliC[std::size_t(m)]);
            }
            cell.meanMilliC=sum/months; cell.rainYearMm=r; cell.fluxMean=q/months;
            if (land) {
                const auto env=local(p,cell.meanMilliC,cell.rainYearMm,cell.fluxMean,(cell.warmMilliC-cell.coldMilliC)/2);
                const auto f=plantplan::flora(env);
                cell.kind=classify(cell,f,plantplan::factors(env).aridity);
                cell.nppGm2=cell.kind==Kind::ice ? 0 : landNpp(env,f);
            } else {
                cell.kind=classify(cell,{});
                cell.nppGm2=seaNpp(cell.kind,cell.meanMilliC,cell.fluxMean);
            }
            for (int m=0;m<months;++m)
                cell.growth[std::size_t(m)]=growth(cell.tempMilliC[std::size_t(m)],cell.flux[std::size_t(m)],
                    cell.fluxMean,land ? cell.rainMm[std::size_t(m)] : 100000);
            at.cells.push_back(cell);
        };
        add(Ground::shelf,-1,area*ocean/1000*8/100);
        add(Ground::deep,-1,area*ocean/1000-area*ocean/1000*8/100);
        const I landArea=area*(1000-ocean)/1000;
        for (int k=0;k<landClasses;++k) {
            add(Ground::windward,k,landArea/(2*landClasses));
            add(Ground::leeward,k,landArea/(2*landClasses));
        }
    }

    // Biomes: one kind in one unbroken run of latitude bands on one hemisphere, so a
    // tropical and a temperate forest of the same structure stay two biomes.
    struct Key { Kind kind; int hemisphere; int lo, hi; I area; };
    std::vector<Key> keys;
    auto hemi=[&](const Cell& cell){ return c.locked ? 0 : cell.latTenths>0 ? 1 : -1; };
    for (int k=0;k<=int(Kind::ocean);++k)
        for (int h:{1,-1,0}) {
            std::array<I,bands> area{};
            for (const auto& cell:at.cells)
                if (int(cell.kind)==k && hemi(cell)==h) area[std::size_t(cell.band)]+=cell.areaPpm;
            for (int b=0;b<bands;) {
                if (!area[std::size_t(b)]) { ++b; continue; }
                Key key{Kind(k),h,b,b,0};
                while (b<bands && area[std::size_t(b)]) { key.area+=area[std::size_t(b)]; key.hi=b; ++b; }
                keys.push_back(key);
            }
        }
    std::stable_sort(keys.begin(),keys.end(),[](const Key& a,const Key& b){ return a.area>b.area; });
    std::vector<int> owner(at.cells.size(),-1);
    for (const auto& k:keys) {
        Biome bm;
        bm.id=int(at.biomes.size());
        bm.kind=k.kind; bm.hemisphere=k.hemisphere; bm.areaPpm=k.area;
        bm.latMinTenths=900; bm.latMaxTenths=-900;
        I lat=0, elev=0, mean=0, rainY=0, q=0, npp=0;
        for (std::size_t i=0;i<at.cells.size();++i) {
            const auto& cell=at.cells[i];
            if (cell.kind!=k.kind || hemi(cell)!=k.hemisphere || cell.band<k.lo || cell.band>k.hi) continue;
            owner[i]=bm.id;
            bm.cells.push_back(int(i));
            const I a=cell.areaPpm;
            bm.latMinTenths=std::min(bm.latMinTenths,cell.latTenths-50);
            bm.latMaxTenths=std::max(bm.latMaxTenths,cell.latTenths+50);
            lat+=cell.latTenths*a; elev+=cell.elevationM*a; mean+=cell.meanMilliC*a;
            rainY+=cell.rainYearMm*a; q+=cell.fluxMean*a; npp+=cell.nppGm2*a;
            for (int m=0;m<months;++m) {
                bm.tempMilliC[std::size_t(m)]+=cell.tempMilliC[std::size_t(m)]*a;
                bm.rainMm[std::size_t(m)]+=cell.rainMm[std::size_t(m)]*a;
                bm.daylight[std::size_t(m)]+=cell.daylight[std::size_t(m)]*a;
                bm.growth[std::size_t(m)]+=cell.growth[std::size_t(m)]*std::max<I>(cell.nppGm2,1)/100*a/1000;
            }
        }
        const I A=std::max<I>(k.area,1);
        bm.latMeanTenths=lat/A; bm.elevationM=elev/A; bm.meanMilliC=mean/A;
        bm.rainYearMm=rainY/A; bm.fluxMean=q/A; bm.nppGm2=npp/A;
        for (int m=0;m<months;++m) {
            bm.tempMilliC[std::size_t(m)]/=A; bm.rainMm[std::size_t(m)]/=A; bm.daylight[std::size_t(m)]/=A;
        }
        bm.coldMilliC=*std::min_element(bm.tempMilliC.begin(),bm.tempMilliC.end());
        bm.warmMilliC=*std::max_element(bm.tempMilliC.begin(),bm.tempMilliC.end());
        bm.zone=bm.coldMilliC>=18000 ? "tropical" : bm.warmMilliC<10000 ? "polar" :
                bm.coldMilliC< -3000 ? "continental" : "temperate";
        // Relative monthly production, permille of the year's mean month.
        I gs=0;
        for (auto v:bm.growth) gs+=v;
        for (auto& v:bm.growth) v=gs>0 ? v*months*1000/gs : 1000;
        bm.diurnalMilliC=diurnal(p,double(bm.latMeanTenths)/10,double(bm.meanMilliC)/1000,double(bm.rainYearMm),marine(bm.kind),slope(yr,double(bm.latMeanTenths)/10));
        const auto env=local(p,bm.meanMilliC,bm.rainYearMm,bm.fluxMean,(bm.warmMilliC-bm.coldMilliC)/2);
        bm.plants=plantplan::flora(env);
        if (marine(bm.kind)) for (auto& pl:bm.plants) if (pl.layer!=plantplan::Layer::aquatic) { pl.viable=false; pl.coverPermille=0; }
        if (!marine(bm.kind)) { auto& aq=bm.plants[std::size_t(plantplan::Layer::aquatic)]; aq.viable=false; aq.coverPermille=0; }
        if (bm.kind==Kind::ice || bm.kind==Kind::barren) for (auto& pl:bm.plants) { pl.viable=false; pl.coverPermille=0; }
        const auto fauna=bodyplan::fauna(env);
        for (auto n:bodyplan::niches) {
            auto& a=bm.animals[std::size_t(n)];
            a.niche=n;
            if (!species || !species(bm,n,env,a)) a.plan=fauna[std::size_t(n)];
            a.present=a.plan.viable && lives(bm.kind,n);
            a.moves=behavior::derive(a.plan,env);
        }
        at.biomes.push_back(std::move(bm));
    }
    for (auto& bm:at.biomes) web(bm,p);

    // Hunting over the shore: land hunters take swimmers from a neighbouring sea.
    for (auto& bm:at.biomes) {
        if (marine(bm.kind)) continue;
        I shore=0;
        for (int i:bm.cells) if (at.cells[std::size_t(i)].landClass==0) shore+=at.cells[std::size_t(i)].areaPpm;
        if (shore==0) continue;
        bool changed=false;
        for (const auto& sea:at.biomes) {
            if (!marine(sea.kind) || sea.hemisphere!=bm.hemisphere) continue;
            const auto& fish=sea.animals[std::size_t(Niche::swimmer)];
            if (!fish.present) continue;
            bool touch=false;
            for (int i:bm.cells) for (int j:sea.cells)
                if (!touch && adjacent(at.cells[std::size_t(i)],at.cells[std::size_t(j)])) touch=true;
            if (!touch) continue;
            for (auto hunter:{Niche::predator,Niche::flyer}) {
                auto& h=bm.animals[std::size_t(hunter)];
                if (!h.plan.viable || !lives(bm.kind,hunter) || !canEat(h.plan,fish.plan)) continue;
                // Per m2 of the hunter's biome: the shore's share of it reaches the sea.
                const I flow=fish.productionMgM2*exploitation(Niche::swimmer)/1000/4*shore/std::max<I>(bm.areaPpm,1)*
                             std::min<I>(sea.areaPpm,bm.areaPpm)/std::max<I>(bm.areaPpm,1);
                if (flow<=0) continue;
                at.edges.push_back({hunter,bm.id,sea.id,flow});
                changed=true;
            }
        }
        if (!changed) continue;
        // Add the outside food and recompute this biome's web.
        for (auto n:bodyplan::niches) {
            auto& a=bm.animals[std::size_t(n)];
            a.present=a.plan.viable && lives(bm.kind,n);
        }
        web(bm,p);
        for (const auto& edge:at.edges) {
            if (edge.hunter!=bm.id) continue;
            auto& h=bm.animals[std::size_t(edge.niche)];
            const bool warm=h.plan.thermo==bodyplan::Thermo::endotherm;
            const I assimilation=edge.niche==Niche::predator ? 800 : 500;
            const I needMg=fieldKJ(h.plan.massMg,warm)*365/20*1000/assimilation;
            const std::string label="swimmer@"+std::to_string(edge.prey);
            bm.nodes.push_back(label);
            bm.web.push_back({int(bm.nodes.size())-1,4+int(edge.niche),0,edge.flowMgM2});
            h.intakeMgM2+=edge.flowMgM2;
            h.productionMgM2=h.intakeMgM2*assimilation/1000*(warm ? 25 : 200)/1000;
            h.densityMilli=h.intakeMgM2*1000000000/std::max<I>(needMg,1);
            h.present=h.densityMilli>=10;
        }
        // Diet shares again, with the outside food.
        for (auto n:bodyplan::niches) {
            I sum=0;
            for (const auto& l:bm.web) if (l.to==4+int(n)) sum+=l.flowMgM2;
            for (auto& l:bm.web) if (l.to==4+int(n)) l.sharePermille=l.flowMgM2*1000/std::max<I>(sum,1);
        }
    }

    // Seasonal migrations away from lean months.
    const I kmPerTenth=3141593*c.radiusKm/1800/1000;  // metres per tenth of a degree (pi R / 1800)
    for (const auto& bm:at.biomes) {
        if (!c.seasons) break;
        const auto [leave,len]=leanRun(bm.growth,300);
        if (len<3 || len>=months) continue;
        for (auto n:{Niche::grazer,Niche::flyer,Niche::swimmer}) {
            const auto& a=bm.animals[std::size_t(n)];
            if (!a.present) continue;
            int best=-1;
            I bestKm=0;
            for (const auto& to:at.biomes) {
                // Where the niche lives and finds food, on the same kind of ground.
                if (to.id==bm.id || !to.animals[std::size_t(n)].present || marine(to.kind)!=marine(bm.kind)) continue;
                I food=0;
                for (int k=0;k<len;++k) food+=to.growth[std::size_t((leave+k)%months)];
                food/=len;
                if (food<700 || to.nppGm2*food<bm.nppGm2*1000) continue;
                const I km=std::max<I>(std::abs(to.latMeanTenths-bm.latMeanTenths)*kmPerTenth/1000,50);
                if (best<0 || km<bestKm) { best=to.id; bestKm=km; }
            }
            if (best<0) continue;
            const I perDay=std::max<I>(a.moves.cruiseMmS*36*std::max<I>(p.dayHours*4/10,1)/10000,1);   // km per day
            const I days=(bestKm+perDay-1)/perDay;
            if (days>60) continue;
            at.migrations.push_back({n,bm.id,best,leave,(leave+len)%months,bestKm,days,"lean season"});
            if (n==Niche::grazer) {
                // Hunters that live mostly on these grazers follow them.
                const auto& hunter=bm.animals[std::size_t(Niche::predator)];
                I share=0;
                for (const auto& l:bm.web) if (l.from==4+int(Niche::grazer) && l.to==4+int(Niche::predator)) share=l.sharePermille;
                const I hp=std::max<I>(hunter.moves.cruiseMmS*36*std::max<I>(p.dayHours*4/10,1)/10000,1);
                if (hunter.present && share>=500 && (bestKm+hp-1)/hp<=60)
                    at.migrations.push_back({Niche::predator,bm.id,best,leave,(leave+len)%months,bestKm,(bestKm+hp-1)/hp,"follows prey"});
            }
        }
    }
    for (auto& bm:at.biomes) for (auto& a:bm.animals) activity(a,bm,c,p.dayHours);
    return at;
}

// ---- the clock: seasons, day and night for a game ----------------------------
// Where the sun stands at a latitude, a time of year and a time of day, and
// what the weather does there. A scene drives its sun, sky and animals with it.
struct Moment {
    I sunElevationTenths=0;      // above the horizon (negative: below)
    I sunAzimuthTenths=0;        // from north, clockwise
    I daylightPermille=0;        // today's share of daylight
    I lightPermille=0;           // direct light now, 1000 = sun at the zenith
    I temperatureMilliC=0;
    I growthPermille=1000;       // producers' growth this month, permille of the mean month
    int month=0;
};

// yearPermille: 0 = northern spring equinox; dayPermille: 0 = midnight, 500 = noon.
inline Moment moment(const Atlas& at,int biomeId,I yearPermille,I dayPermille) {
    const auto& p=at.planet;
    const auto& b=at.biomes.at(std::size_t(biomeId));
    Moment m;
    const I y=((yearPermille%1000)+1000)%1000;
    const I d=((dayPermille%1000)+1000)%1000;
    // Months as solar-longitude twelfths; interpolate between month centres.
    const I pos=y*months-500;               // thousandths of a month from the first centre
    const int m0=int(((pos<0 ? pos-999 : pos)/1000+months)%months);
    const I frac=((pos%1000)+1000)%1000;
    const int m1=(m0+1)%months;
    m.month=int((y*months/1000)%months);
    auto lerp=[&](const std::array<I,months>& v){ return v[std::size_t(m0)]+(v[std::size_t(m1)]-v[std::size_t(m0)])*frac/1000; };
    m.daylightPermille=lerp(b.daylight);
    m.growthPermille=b.growth[std::size_t(m.month)];
    const I lat=b.latMeanTenths;
    if (at.climate.locked) {
        // The star stands still: its height is 90 degrees minus the angle from the substellar point.
        m.sunElevationTenths=900-(lat+900);
        m.sunAzimuthTenths=1800;
        m.temperatureMilliC=lerp(b.tempMilliC);
    } else {
        const I tilt=p.tiltTenths>900 ? 1800-p.tiltTenths : std::clamp<I>(p.tiltTenths,0,900);
        const I decl=asinT(sinT(tilt)*sinT(y*3600/1000)/unit);
        const I hour=(d*3600/1000)-1800;     // hour angle, tenths of a degree, 0 at noon
        const I sp=sinT(lat), cp=cosT(lat), sd=sinT(decl), cd=cosT(decl);
        const I sinAlt=sp*sd/unit+cp*cd/unit*cosT(hour)/unit;
        m.sunElevationTenths=asinT(std::clamp<I>(sinAlt,-unit,unit));
        // Azimuth from north: cos A = (sin d - sin a sin phi) / (cos a cos phi).
        const I ca=cosT(m.sunElevationTenths);
        I az=1800;
        if (ca*cp/unit>0) az=acosT(std::clamp<I>((sd-sinAlt*sp/unit)*unit/(ca*cp/unit),-unit,unit));
        m.sunAzimuthTenths=hour>0 ? 3600-az : az;
        // The day's swing: warmest two hours after noon, coolest in the small hours.
        const I swing=cosT((d*3600/1000)-2100)*b.diurnalMilliC/2/unit;
        m.temperatureMilliC=lerp(b.tempMilliC)+swing;
    }
    m.lightPermille=std::max<I>(sinT(m.sunElevationTenths),0)*1000/unit;
    return m;
}

// The biome found at a latitude, elevation and side of a land mass (scene placement).
inline int biomeAt(const Atlas& at,I latTenths,I elevationM,bool leeward=false) {
    int best=-1;
    I bestScore=0;
    for (std::size_t i=0;i<at.cells.size();++i) {
        const auto& c=at.cells[i];
        const bool land=c.landClass>=0;
        if (land!=(elevationM>=0)) continue;
        if (land && (c.ground==Ground::leeward)!=leeward) continue;
        const I score=std::abs(c.latTenths-latTenths)*20+std::abs(c.elevationM-elevationM);
        if (best<0 || score<bestScore) { best=int(i); bestScore=score; }
    }
    if (best<0) return -1;
    for (const auto& b:at.biomes)
        for (int i:b.cells) if (i==best) return b.id;
    return -1;
}

// ---- JSON ----------------------------------------------------------------------
inline std::string num(I v) { return std::to_string(v); }
inline std::string tenths(I milliC) { return num((milliC>=0 ? milliC+50 : milliC-50)/100); }
inline std::string months12(const std::array<I,months>& v,bool milliToTenths=false) {
    std::string s="[";
    for (int m=0;m<months;++m) s+=(m ? "," : "")+(milliToTenths ? tenths(v[std::size_t(m)]) : num(v[std::size_t(m)]));
    return s+"]";
}
// Season names of a biome's months: by temperature where winters are cold, by rain
// in the tropics, "constant" without seasons.
inline std::string seasonNames(const Biome& b,bool seasons) {
    std::string s="[";
    I wettest=0, driest=1<<30;
    for (auto r:b.rainMm) { wettest=std::max(wettest,r); driest=std::min(driest,r); }
    const bool thermal=b.warmMilliC-b.coldMilliC>=8000;
    for (int m=0;m<months;++m) {
        const char* n="constant";
        if (seasons && thermal) {
            const I T=b.tempMilliC[std::size_t(m)];
            const I mid=(b.warmMilliC+b.coldMilliC)/2;
            const I span=b.warmMilliC-b.coldMilliC;
            const I next=b.tempMilliC[std::size_t((m+1)%months)];
            if (T>=mid+span/4) n="summer";
            else if (T<=mid-span/4) n="winter";
            else n=next>T ? "spring" : "autumn";
        } else if (seasons && wettest>2*std::max<I>(driest,1)) n=b.rainMm[std::size_t(m)]*2>=wettest ? "wet" : "dry";
        s+=std::string(m ? "," : "")+"\""+n+"\"";
    }
    return s+"]";
}

inline std::string animalJson(const Animal& a,bool full) {
    std::string o="{\"niche\":\""+std::string(bodyplan::name(a.niche))+"\",\"present\":"+(a.present ? "true" : "false");
    if (a.line>=0) o+=",\"line\":"+num(a.line);
    if (a.present) {
        o+=",\"densityPerKm2Milli\":"+num(a.densityMilli)+",\"intakeMgM2\":"+num(a.intakeMgM2)+
           ",\"productionMgM2\":"+num(a.productionMgM2)+",\"activity\":\""+a.activity+"\""+
           ",\"activeFromTenthsH\":"+num(a.activeStartTenths)+",\"activeTenthsH\":"+num(a.activeHoursTenths)+
           ",\"cruiseMmS\":"+num(a.moves.cruiseMmS);
    }
    const auto& p=a.plan;
    o+=",\"description\":\""+bodyplan::describe(p)+"\",\"massMg\":"+num(p.massMg)+",\"lengthMm\":"+num(p.lengthMm)+
       ",\"skeleton\":\""+bodyplan::name(p.skeleton)+"\",\"thermo\":\""+bodyplan::name(p.thermo)+
       "\",\"cover\":\""+bodyplan::name(p.cover)+"\",\"legPairs\":"+num(p.legPairs)+",\"wingPairs\":"+num(p.wingPairs);
    if (full) o+=",\"plan\":"+bodyplan::json(p)+",\"vector\":"+bodyplan::vector(p);
    return o+"}";
}

inline std::string plantJson(const plantplan::Plan& p,bool full) {
    std::string o="{\"layer\":\""+std::string(plantplan::name(p.layer))+"\",\"viable\":"+(p.viable ? "true" : "false")+
        ",\"description\":\""+plantplan::describe(p)+"\",\"heightMm\":"+num(p.heightMm)+
        ",\"coverPermille\":"+num(p.viable ? p.coverPermille : 0);
    if (full) o+=",\"plan\":"+plantplan::json(p)+",\"vector\":"+plantplan::vector(p);
    return o+"}";
}

inline std::string json(const Atlas& at,bool full=false) {
    const auto& c=at.climate;
    std::string o="{\"climate\":{\"locked\":"+std::string(c.locked ? "true" : "false")+
        ",\"seasons\":"+(c.seasons ? "true" : "false")+",\"dayHours\":"+num(at.planet.dayHours)+
        ",\"yearDays\":"+num(c.yearDays)+",\"yearEarthDays\":"+num(c.yearEarthDays)+
        ",\"radiusKm\":"+num(c.radiusKm)+",\"circulationCells\":"+num(c.nCells)+
        ",\"poleContrastTenthsC\":"+tenths(c.transportMilliC)+",\"diurnalTenthsC\":"+tenths(c.diurnalMilliC)+"}";
    // Bands: latitude (locked: angle from the substellar point), land temperature and rain.
    o+=",\"bands\":[";
    for (int b=0;b<bands;++b) {
        I area=0, T=0, R=0, ice=0;
        for (const auto& cell:at.cells) if (cell.band==b) {
            area+=cell.areaPpm; T+=cell.meanMilliC*cell.areaPpm; R+=cell.rainYearMm*cell.areaPpm;
            if (cell.kind==Kind::ice || cell.kind==Kind::seaIce) ice+=cell.areaPpm;
        }
        const I A=std::max<I>(area,1);
        o+=std::string(b ? "," : "")+"{\""+(c.locked ? "starAngleTenths" : "latitudeTenths")+"\":"+
           num(c.locked ? 950+100*I(b)-900 : -850+100*I(b))+",\"areaPpm\":"+num(area)+
           ",\"temperatureTenthsC\":"+tenths(T/A)+",\"rainMm\":"+num(R/A)+",\"icePermille\":"+num(ice*1000/A)+"}";
    }
    o+="],\"biomes\":[";
    for (std::size_t i=0;i<at.biomes.size();++i) {
        const auto& b=at.biomes[i];
        o+=std::string(i ? "," : "")+"{\"id\":"+num(b.id)+",\"kind\":\""+name(b.kind)+"\",\"zone\":\""+b.zone+"\",\"marine\":"+
           (marine(b.kind) ? "true" : "false")+",\"hemisphere\":"+num(b.hemisphere)+",\"areaPpm\":"+num(b.areaPpm)+
           ",\""+(c.locked ? "starAngleTenths" : "latitudeTenths")+"\":{\"min\":"+
           num(c.locked ? b.latMinTenths+900 : b.latMinTenths)+",\"max\":"+num(c.locked ? b.latMaxTenths+900 : b.latMaxTenths)+
           ",\"mean\":"+num(c.locked ? b.latMeanTenths+900 : b.latMeanTenths)+"}"+
           ",\"elevationM\":"+num(b.elevationM)+",\"temperatureTenthsC\":{\"mean\":"+tenths(b.meanMilliC)+
           ",\"coldest\":"+tenths(b.coldMilliC)+",\"warmest\":"+tenths(b.warmMilliC)+",\"diurnal\":"+tenths(b.diurnalMilliC)+"}"+
           ",\"rainMm\":"+num(b.rainYearMm)+",\"lightPermille\":"+num(b.fluxMean)+",\"nppGm2\":"+num(b.nppGm2)+
           ",\"months\":{\"temperatureTenthsC\":"+months12(b.tempMilliC,true)+",\"rainMm\":"+months12(b.rainMm)+
           ",\"daylightPermille\":"+months12(b.daylight)+",\"growthPermille\":"+months12(b.growth)+
           ",\"season\":"+seasonNames(b,c.seasons)+"}";
        o+=",\"plants\":[";
        for (std::size_t k=0;k<b.plants.size();++k) o+=(k ? "," : "")+plantJson(b.plants[k],full);
        o+="],\"animals\":[";
        for (std::size_t k=0;k<b.animals.size();++k) o+=(k ? "," : "")+animalJson(b.animals[k],full);
        o+="],\"foodWeb\":{\"nodes\":[";
        for (std::size_t k=0;k<b.nodes.size();++k) o+=std::string(k ? "," : "")+"\""+b.nodes[k]+"\"";
        o+="],\"links\":[";
        for (std::size_t k=0;k<b.web.size();++k) {
            const auto& l=b.web[k];
            o+=std::string(k ? "," : "")+"{\"from\":"+num(l.from)+",\"to\":"+num(l.to)+
               ",\"flowMgM2\":"+num(l.flowMgM2)+",\"sharePermille\":"+num(l.sharePermille)+"}";
        }
        o+="]}}";
    }
    o+="],\"links\":[";
    bool first=true;
    for (const auto& m:at.migrations) {
        o+=std::string(first ? "" : ",")+"{\"type\":\"migration\",\"niche\":\""+bodyplan::name(m.niche)+
           "\",\"from\":"+num(m.from)+",\"to\":"+num(m.to)+",\"leaveMonth\":"+num(m.leave)+",\"returnMonth\":"+num(m.back)+
           ",\"distanceKm\":"+num(m.distanceKm)+",\"travelDays\":"+num(m.travelDays)+",\"why\":\""+m.why+"\"}";
        first=false;
    }
    for (const auto& e:at.edges) {
        o+=std::string(first ? "" : ",")+"{\"type\":\"hunts\",\"niche\":\""+bodyplan::name(e.niche)+
           "\",\"from\":"+num(e.hunter)+",\"to\":"+num(e.prey)+",\"prey\":\"swimmer\",\"flowMgM2\":"+num(e.flowMgM2)+"}";
        first=false;
    }
    return o+"]}";
}
} // namespace aiverse::genesis::biome
