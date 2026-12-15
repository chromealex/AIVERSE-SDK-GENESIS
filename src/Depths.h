#pragma once
// GENESIS depths: the sea of every marine biome, layer by layer.
//
// A marine biome (Biome.h) is a column of water from the sunlit surface to its
// floor (the open ocean's floor is 4 km at 1 g and shallower on heavy worlds,
// the shelf's 100 m). The column is cut where its light runs out:
//
//   light        surface light from the star and the biome's latitude; water
//                takes it away exponentially, faster where plankton is thick
//                (more production) and faster under a red star (water drinks
//                red light first). The sunlit (epipelagic) zone ends at 1 % of
//                the surface light, the twilight (mesopelagic) zone where the
//                bluest light drops below what eyes can use, about 1e-10 of
//                Earth's noon sun, and the dark (bathypelagic) zone runs to the
//                floor. The floor itself is the benthos.
//   temperature  the mixed surface layer (deeper with stronger wind) has the
//                biome's surface temperature; below it the water cools towards
//                the deep water, which sinks from the coldest winter sea of the
//                planet and never freezes below -1.9 C.
//   pressure     the air on top plus the weight of the water (density times
//                gravity times depth): 400 bar at Earth's floor. The zone's
//                swimmer pays for it: a gas bladder and a carbonate shell
//                cost more with depth, soft arms and bells do not.
//   food         sunlit production; below the sunlit zone the sinking "marine
//                snow" (a share of production, larger in cold water) thins with
//                depth as z^-0.86 (Martin's curve); deep life lives on it, and
//                on hydrothermal vents where the planet's inner heat (more for
//                a larger planet) feeds chemosynthesis.
//
// Each zone gets its life: the swimmer plan (BodyPlan.h) of the zone's own
// light, temperature and food, so dark seas give soft tentacled and drifting
// forms; the share of animals that glow, eye size, the gelatinous share,
// colour (red turns black where red light never reaches), deep-sea size, and
// how many rise to the surface at night to feed. Plankton: phytoplankton cell
// size from the nutrients, its pigment from the aquatic plant plan, its bloom
// months; zooplankton size and swarms. Reefs: where they build, how fast (the
// carbonate the planet's CO2 leaves, Symbiosis.h) and in what shape.
//
// Integer arithmetic only: the same reply in both numeric modes.
#include "Symbiosis.h"
#include <algorithm>
#include <array>
#include <string>
#include <vector>

namespace aiverse::genesis::depths {
using I=std::int64_t;
using bodyplan::Niche;

enum class Zone { sunlit, twilight, dark, floor };
inline const char* name(Zone z) {
    switch (z) {
        case Zone::sunlit: return "sunlit";
        case Zone::twilight: return "twilight";
        case Zone::dark: return "dark";
        case Zone::floor: return "floor";
    }
    return "sunlit";
}

struct Layer {
    Zone zone=Zone::sunlit;
    I topM=0, bottomM=0;
    I temperatureMilliC=0;          // at the middle of the zone
    I pressureKPa=0;                // at the middle
    I lightLogTenths=0;             // log10 of the light at the middle, tenths (surface 0, -100 is 1e-10)
    I foodMgM2=0;                   // food reaching the zone's top, mg dry / m2 / year
    I oxygenPermille=1000;          // dissolved oxygen against the surface
    bodyplan::Plan plan;            // the zone's swimmer
    I glowPermille=0;               // animals that make light
    I eyePermille=1000;             // eye size against the sunlit swimmer
    I gelatinousPermille=0;         // soft, watery bodies
    I sizePermille=1000;            // body mass against the sunlit swimmer
    std::array<I,3> color{};        // linear RGB, thousandths
    I migratePermille=0;            // share that rises to the sunlit zone at night
};

struct Plankton {
    I phytoCellUm=0;
    std::array<I,3> phytoColor{};
    int bloomFrom=0, bloomMonths=0;
    I zooMm=0;                      // grazing zooplankton length
    bool swarms=false;              // dense swarms (krill-like) in cold rich seas
    I glowPermille=0;               // plankton that sparkles when stirred at night
};

struct Reef {
    bool present=false;
    I builderDepthM=0;              // reef builders grow down to here
    I growthMmYear=0;
    const char* shape="";           // branching in calm water, massive where storms break
    I bleachTenthsC=0;
};

struct Vents {
    I perThousandKm=0;              // vent fields along 1000 km of ridge
    I productionGm2=0;              // chemosynthesis around one field
};

struct Column {
    int biome=0;
    I floorM=0;
    I surfaceLightPermille=0;       // of Earth's mean sun
    I kPerKm=0;                     // light extinction of the water, per km
    I mixedM=0;
    I deepMilliC=0;
    std::vector<Layer> layers;
    Plankton plankton;
    Reef reef;
    Vents vents;
};

namespace detail {
inline I clampI(I v,I lo,I hi) { return std::clamp<I>(v,lo,hi); }
// log2(x) x 1000 for x >= 1, by squaring the mantissa (exact in integers).
inline I log2Milli(I x) {
    if (x<=1) return 0;
    int n=0;
    for (I t=x;t>1;t>>=1) ++n;
    I y=n<=30 ? x<<(30-n) : x>>(n-30);       // mantissa in [1,2), Q30
    I frac=0;
    for (int i=1;i<=20;++i) {
        y=(y*y)>>30;
        if (y>=(I(2)<<30)) { y>>=1; frac+=I(1)<<(20-i); }
    }
    return I(n)*1000+(frac*1000>>20);
}
// ln(x / 1000) x 1000 for a permille x (negative below 1000).
inline I lnPermille(I x) {
    x=std::max<I>(x,1);
    return (log2Milli(x*1024)-log2Milli(1024000))*693147/1000000;
}
// 2^(-x/1000) x 1000, for x >= 0.
inline I exp2Neg(I xMilli) {
    if (xMilli<=0) return 1000;
    const I whole=xMilli/1000;
    if (whole>40) return 0;
    const I frac=xMilli%1000;
    // 2^-f by its first terms in ln 2: good to a few permille on [0, 1).
    const I l=frac*693/1000;
    const I part=1000-l+l*l/2000-l*l/1000*l/6000;
    return (part>>whole);
}
// e^(-x/1000) x 1000.
inline I expNeg(I xMilli) { return exp2Neg(xMilli*1443/1000); }
// (a / b)^-0.86, x 1000, for a >= b (Martin's curve): x^0.875 by roots.
inline I martin(I a,I b) {
    if (a<=b) return 1000;
    const I r=a*1000/std::max<I>(b,1);                  // x 1000
    const I s2=bodyplan::isqrt(r*1000);                 // r^0.5 x 1000
    const I s4=bodyplan::isqrt(s2*1000);                // r^0.25
    const I s8=bodyplan::isqrt(s4*1000);                // r^0.125
    const I p=s2*s4/1000*s8/1000;                       // r^0.875 x 1000
    return 1000*1000/std::max<I>(p,1);
}
// Nutrients of the surface water (Biome.h's marine production): cold water mixes them up.
inline I nutrients(I milliC) { return clampI(1000+(15000-milliC)*40/1000,500,2000); }
} // namespace detail

// The water temperature at a depth of a column.
inline I temperatureAt(const Column& c,I surfaceMilliC,I depthM) {
    if (depthM<=c.mixedM) return std::max<I>(surfaceMilliC,-1900);   // sea water freezes at -1.9 C
    const I fall=detail::expNeg((depthM-c.mixedM)*1000/700);    // thermocline scale 700 m
    return std::max<I>(c.deepMilliC+(surfaceMilliC-c.deepMilliC)*fall/1000,-1900);
}

inline Column column(const biome::Atlas& at,const biome::Biome& b) {
    using namespace detail;
    Column c;
    c.biome=b.id;
    const auto& e=at.planet.env;
    const I g=clampI(e.gravity_mg,100,5000);
    c.floorM=std::max<I>(-b.elevationM,10);
    // Deep water sinks from the planet's coldest winter sea and cannot freeze.
    I coldest=b.coldMilliC;
    for (const auto& cell:at.cells)
        if (cell.landClass<0) coldest=std::min(coldest,cell.coldMilliC);
    c.deepMilliC=std::max<I>(std::min(std::max<I>(coldest,-1900)+3500,b.coldMilliC),-1900);
    // Light at the surface and how fast the water takes it.
    c.surfaceLightPermille=std::max<I>(clampI(e.light_permille,0,5000)*b.fluxMean/1000,1);
    const I red=clampI(e.red_permille,0,1000);
    c.kPerKm=(30+b.nppGm2*15/100)*(1000+std::max<I>(red-500,0)*3/2)/1000;
    if (b.kind==biome::Kind::reef) c.kPerKm=40+(c.kPerKm-30)/10;     // reef water is clear: production sits in the builders
    if (b.kind==biome::Kind::seaIce) c.kPerKm=c.kPerKm*3;            // ice cover darkens the water below
    const I kBlue=std::max<I>(c.kPerKm/2,10);
    const auto pf=plantplan::factors(biome::detail::local(at.planet,b.meanMilliC,b.rainYearMm,b.fluxMean,(b.warmMilliC-b.coldMilliC)/2));
    c.mixedM=clampI(50*bodyplan::sqrtP(pf.wind)/1000,10,300);
    const I z1=std::min<I>(4605/std::max<I>(c.kPerKm,1)*1000/1000,c.floorM);
    const I z2=std::min<I>(std::max<I>((23026+lnPermille(c.surfaceLightPermille))*1000/kBlue/1000,z1),c.floorM);
    // Food: sunlit production, then marine snow (export share larger in cold water).
    const I npp=b.nppGm2*1000;   // mg/m2/yr
    const I exportShare=clampI(100+(20000-b.meanMilliC)*12/1000,80,400);
    const I snow=npp*exportShare/1000;
    auto snowAt=[&](I z){ return z<=std::max<I>(z1,1) ? snow : snow*martin(z,std::max<I>(z1,1))/1000; };
    // The swimmer of the sunlit zone is the reference for eyes and size.
    const auto surfaceEnv=biome::detail::local(at.planet,b.meanMilliC,b.rainYearMm,b.fluxMean,(b.warmMilliC-b.coldMilliC)/2);
    const auto top=bodyplan::fauna(surfaceEnv)[std::size_t(Niche::swimmer)];
    const I seaLevelKPa=clampI(e.pressure_Pa,0,100000000)/1000;
    auto add=[&](Zone zone,I from,I to) {
        if (zone!=Zone::floor && to<=from) return;
        Layer l;
        l.zone=zone; l.topM=from; l.bottomM=to;
        const I mid=zone==Zone::floor ? to : (from+to)/2;
        l.temperatureMilliC=temperatureAt(c,b.meanMilliC,mid);
        l.pressureKPa=seaLevelKPa+1025*981*g/1000*mid/100/1000;
        // Light: PAR in the sunlit zone, the bluest light below it.
        const I lnLight=mid<=z1 ? -c.kPerKm*mid : -(c.kPerKm*z1+kBlue*(mid-z1));   // ln x 1000
        l.lightLogTenths=lnLight*10/2303;
        l.foodMgM2=zone==Zone::sunlit ? npp : snowAt(from);
        // Oxygen: rotting snow uses it up under a productive surface.
        if (zone==Zone::twilight && c.floorM>200) l.oxygenPermille=clampI(1000-snow/2*1000/std::max<I>(snow/2+60000,1),150,1000);
        // The zone's swimmer grows in its own cold and in the light its eyes can use:
        // eyes adapted to dim water lose a seventh of their sight per decade of light,
        // down to the glow of other animals.
        const I decades=std::min<I>(-l.lightLogTenths,200);              // tenths of decades below the surface
        auto env=surfaceEnv;
        env.temperature_C=clampI(l.temperatureMilliC/1000,-2,60);
        env.light_permille=std::max<I>(surfaceEnv.light_permille*clampI(1000-decades*7,150,1000)/1000,1);
        env.depth_kPa=std::max<I>(l.pressureKPa-seaLevelKPa,0);   // bladders and shells feel the water above
        l.plan=zone==Zone::sunlit ? top : bodyplan::fauna(env)[std::size_t(Niche::swimmer)];
        switch (zone) {
            case Zone::sunlit:
                l.glowPermille=60; l.eyePermille=1000; l.gelatinousPermille=150; break;
            case Zone::twilight:
                // Big eyes catch the last light; many glow to hide their shadow from below.
                l.glowPermille=clampI(300+decades*5,300,850);
                l.eyePermille=clampI(1000+decades*15,1000,2600);
                l.gelatinousPermille=350; break;
            case Zone::dark:
                // No sunlight: light comes only from animals; eyes shrink to see it.
                l.glowPermille=850; l.eyePermille=700; l.gelatinousPermille=600; break;
            case Zone::floor:
                l.glowPermille=c.floorM>z2 ? 400 : 100;
                l.eyePermille=c.floorM>z2 ? 350 : 900;
                l.gelatinousPermille=c.floorM>z2 ? 300 : 100; break;
        }
        // Scarce food leaves soft, watery bodies.
        if (zone!=Zone::sunlit) {
            const I scarce=1000-l.foodMgM2*1000/std::max<I>(l.foodMgM2+20000,1);
            l.gelatinousPermille=clampI(l.gelatinousPermille+scarce/4,0,950);
        }
        // Cold deep water grows larger bodies; little food keeps them small.
        const I cold=clampI(plantplan::exp2Twelfths(clampI((b.meanMilliC-l.temperatureMilliC)/1000,0,30)*12/10),1000,8000);
        const I fed=clampI(bodyplan::sqrtP(l.foodMgM2*1000/std::max<I>(npp,1)),30,1000);
        l.sizePermille=zone==Zone::sunlit ? 1000 : clampI(cold*fed/1000,20,4000);
        // Colour: countershaded at the top, red (black where red never reaches) or dark below.
        if (zone==Zone::sunlit) l.color=top.color;
        else if (zone==Zone::twilight) l.color={420,40,40};
        else if (zone==Zone::dark) l.color={40,30,40};
        else l.color={600,560,520};
        // Night migration: the twilight zone rises to eat when the sunlit zone is rich.
        if (zone==Zone::twilight)
            l.migratePermille=clampI(npp*1000/std::max<I>(npp+150000,1),50,700);
        c.layers.push_back(l);
    };
    add(Zone::sunlit,0,z1);
    add(Zone::twilight,z1,z2);
    add(Zone::dark,z2,c.floorM);
    add(Zone::floor,c.floorM,c.floorM);
    // Plankton.
    const I nutr=nutrients(b.meanMilliC);
    auto& p=c.plankton;
    p.phytoCellUm=clampI(1+60*(nutr-500)/1500,1,200);
    const auto& aquatic=b.plants[std::size_t(plantplan::Layer::aquatic)];
    p.phytoColor=aquatic.leafColor;
    // Bloom: the growing months; where production is too thin to have a season, the light ones.
    bool flat=true;
    for (auto v:b.growth) flat=flat && v==b.growth[0];
    const auto bloom=symbiosis::detail::run([&](int m){
        return flat ? b.daylight[std::size_t(m)]>=600 && b.daylight[std::size_t(m)]<1000 : b.growth[std::size_t(m)]>=1150; });
    p.bloomFrom=bloom.first; p.bloomMonths=bloom.second;
    const auto o2=bodyplan::factors(surfaceEnv).oxygen;
    p.zooMm=clampI(1+(nutr-500)*30/1500*bodyplan::sqrtP(clampI(o2,50,3000))/1000,1,80);
    p.swarms=nutr>=1500 && b.nppGm2>=8;
    // Glowing plankton: warm, rich, sheltered water; a reef's production is in its builders.
    const I pelagic=b.kind==biome::Kind::reef ? b.nppGm2/10 : b.nppGm2;
    p.glowPermille=b.meanMilliC>=15000 && b.kind!=biome::Kind::ocean ? clampI(pelagic*1000/600,100,900) :
                   clampI(pelagic*300/1000,0,400);
    // Reefs: builders down to a tenth of the surface light.
    if (b.kind==biome::Kind::reef) {
        const auto ties=symbiosis::mutualisms(at,b,{});
        for (const auto& m:ties) if (std::string(m.kind)=="photosymbiosis") {
            c.reef.present=m.calcificationPermille>0;
            c.reef.builderDepthM=std::min<I>(2303*1000/std::max<I>(c.kPerKm,1)/1000*m.strengthPermille/1000,c.floorM);
            c.reef.growthMmYear=10*m.calcificationPermille/1000;
            c.reef.shape=pf.wind>=1500 ? "massive" : "branching";
            c.reef.bleachTenthsC=m.bleachTenthsC;
        }
    }
    // Vents along the ridges of the open ocean: a larger planet keeps more inner heat.
    if (b.kind==biome::Kind::ocean || b.kind==biome::Kind::seaIce) {
        c.vents.perThousandKm=clampI(10*g/1000,1,60);
        c.vents.productionGm2=clampI(500*g/1000,50,3000);
    }
    return c;
}

inline std::vector<Column> columns(const biome::Atlas& at) {
    std::vector<Column> out;
    for (const auto& b:at.biomes) if (biome::marine(b.kind)) out.push_back(column(at,b));
    return out;
}

// The layer of a column at a depth (metres below the surface); the floor past it.
inline const Layer& layerAt(const Column& c,I depthM) {
    for (const auto& l:c.layers) if (l.zone!=Zone::floor && depthM<l.bottomM) return l;
    return c.layers.back();
}

// ---- JSON ----------------------------------------------------------------------
inline std::string rgb(const std::array<I,3>& c) {
    using biome::num;
    return "["+num(c[0])+","+num(c[1])+","+num(c[2])+"]";
}
inline std::string json(const biome::Atlas& at,const std::vector<Column>& cols,bool full=false) {
    using biome::num;
    using biome::tenths;
    std::string o="{\"columns\":[";
    for (std::size_t i=0;i<cols.size();++i) {
        const auto& c=cols[i];
        const auto& b=at.biomes[std::size_t(c.biome)];
        o+=std::string(i ? "," : "")+"{\"biome\":"+num(c.biome)+",\"kind\":\""+biome::name(b.kind)+"\",\"floorM\":"+num(c.floorM)+
           ",\"surfaceLightPermille\":"+num(c.surfaceLightPermille)+",\"extinctionPerKm\":"+num(c.kPerKm)+
           ",\"mixedLayerM\":"+num(c.mixedM)+",\"deepTenthsC\":"+tenths(c.deepMilliC)+",\"zones\":[";
        for (std::size_t k=0;k<c.layers.size();++k) {
            const auto& l=c.layers[k];
            o+=std::string(k ? "," : "")+"{\"zone\":\""+name(l.zone)+"\",\"topM\":"+num(l.topM)+",\"bottomM\":"+num(l.bottomM)+
               ",\"temperatureTenthsC\":"+tenths(l.temperatureMilliC)+",\"pressureKPa\":"+num(l.pressureKPa)+
               ",\"lightLog10Tenths\":"+num(l.lightLogTenths)+",\"foodMgM2\":"+num(l.foodMgM2)+
               ",\"oxygenPermille\":"+num(l.oxygenPermille)+",\"glowPermille\":"+num(l.glowPermille)+
               ",\"eyePermille\":"+num(l.eyePermille)+",\"gelatinousPermille\":"+num(l.gelatinousPermille)+
               ",\"sizePermille\":"+num(l.sizePermille)+",\"color\":"+rgb(l.color)+
               ",\"migratePermille\":"+num(l.migratePermille)+
               ",\"swimmer\":{\"description\":\""+bodyplan::describe(l.plan)+"\",\"form\":\""+bodyplan::name(l.plan.form)+
               "\",\"massMg\":"+num(l.plan.massMg)+",\"lengthMm\":"+num(l.plan.lengthMm);
            if (full) o+=",\"plan\":"+bodyplan::json(l.plan)+",\"vector\":"+bodyplan::vector(l.plan);
            o+="}}";
        }
        const auto& p=c.plankton;
        o+="],\"plankton\":{\"phytoCellUm\":"+num(p.phytoCellUm)+",\"phytoColor\":"+rgb(p.phytoColor)+
           ",\"bloomFrom\":"+num(p.bloomFrom)+",\"bloomMonths\":"+num(p.bloomMonths)+",\"zooMm\":"+num(p.zooMm)+
           ",\"swarms\":"+(p.swarms ? "true" : "false")+",\"glowPermille\":"+num(p.glowPermille)+"}";
        if (c.reef.present)
            o+=",\"reef\":{\"builderDepthM\":"+num(c.reef.builderDepthM)+",\"growthMmYear\":"+num(c.reef.growthMmYear)+
               ",\"shape\":\""+c.reef.shape+"\",\"bleachTenthsC\":"+num(c.reef.bleachTenthsC)+"}";
        if (c.vents.perThousandKm)
            o+=",\"vents\":{\"perThousandKm\":"+num(c.vents.perThousandKm)+",\"productionGm2\":"+num(c.vents.productionGm2)+"}";
        o+="}";
    }
    return o+"]}";
}
} // namespace aiverse::genesis::depths
