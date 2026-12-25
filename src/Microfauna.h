#pragma once
// GENESIS microfauna: the small life a scene shows as a cheap background.
//
// Every biome (Biome.h) gets the swarms its crawlers, flowers and water allow,
// each with what a renderer needs for particles and nothing more: size, wing
// beat, colour and glow, how high and how clustered it flies, how many per
// 100 m2, its months and its hours. All of it follows the planet:
//
//   size         the crawler plan of the biome (tracheae: more oxygen, bigger
//                insects); butterflies grow larger wings in dense air and low
//                gravity
//   flight       only where the biome's crawlers have wings: on a heavy world
//                there are no midge clouds and the glowing beetles stay on the
//                ground as glow-worms
//   wing beat    faster for small bodies, heavy gravity and thin air
//   glow         fireflies flash where nights are warm, wet and dark, at a
//                rate that rises with warmth; their light is tuned to the eyes
//                of the planet (yellow-green under the Sun, orange under a red
//                star); sea sparkle is blue, the colour water carries farthest
//   seasons      months above 5 C for small fliers and ants, 10 C for moths, the bloom months for
//                pollinators (Symbiosis.h), short mosquito summers on tundra
//   hours        day, night, dusk; scaled to the planet's day length
//   sea          glowing plankton at night and krill-like swarms by day
//                (Depths.h)
//
// `now` says which swarms are about at a month and hour and how strongly;
// `particles` places them in a square tile from a seed without storing
// anything: integer positions in millimetres, the same in both numeric modes.
#include "Depths.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace aiverse::genesis::micro {
using I=std::int64_t;
using bodyplan::Niche;

enum class Kind { midges, pollinators, butterflies, moths, fireflies, glowworms, ants, seaSparkle, krill };
inline const char* name(Kind k) {
    switch (k) {
        case Kind::midges: return "midges";
        case Kind::pollinators: return "pollinators";
        case Kind::butterflies: return "butterflies";
        case Kind::moths: return "moths";
        case Kind::fireflies: return "fireflies";
        case Kind::glowworms: return "glow-worms";
        case Kind::ants: return "ants";
        case Kind::seaSparkle: return "sea-sparkle";
        case Kind::krill: return "krill";
    }
    return "midges";
}
enum class Hours { day, night, dusk, always };
inline const char* name(Hours h) {
    switch (h) {
        case Hours::day: return "day";
        case Hours::night: return "night";
        case Hours::dusk: return "dusk";
        case Hours::always: return "always";
    }
    return "day";
}

struct Swarm {
    Kind kind=Kind::midges;
    I sizeMm=0;                     // body length (butterflies: wing span)
    I wingHz=0;                     // 0: does not fly
    std::array<I,3> color{};        // linear RGB, thousandths
    std::array<I,3> glow{};         // emitted light, zero if it does not glow
    I flashMs=0, flashPeriodMs=0;   // glowers: light on for flashMs every period
    I perHundredM2=0;               // particles over 100 m2 at full strength
    I clusterRadiusMm=0;            // 0: scattered; else particles gather in balls of this radius
    I clustersPerHectare=0;
    I lowMm=0, highMm=0;            // flight band above the ground (sea: below the surface, negative)
    I speedMmS=0;
    int fromMonth=0, months=12;
    Hours hours=Hours::day;
};

struct Field {
    int biome=0;
    std::vector<Swarm> swarms;
};

namespace detail {
inline I clampI(I v,I lo,I hi) { return std::clamp<I>(v,lo,hi); }
inline I divI(I a,I b) { return a/std::max<I>(b,1); }
template<class F> std::pair<int,int> run(F ok) { return symbiosis::detail::run(ok); }
} // namespace detail

inline Field field(const biome::Atlas& at,const biome::Biome& b) {
    using namespace detail;
    Field f;
    f.biome=b.id;
    const auto& e=at.planet.env;
    const auto env=biome::detail::local(at.planet,b.meanMilliC,b.rainYearMm,b.fluxMean,(b.warmMilliC-b.coldMilliC)/2);
    const auto bf=bodyplan::factors(env);
    const auto pf=plantplan::factors(env);
    const I g=bf.gravity;
    // Wing beat scale: heavier worlds and thinner air need faster strokes.
    const I beat=bodyplan::isqrt(divI(g*1000,std::max<I>(bf.density,50))*1000);    // Earth 1000
    // Strong wind keeps swarms low and tight.
    const I calm=clampI(1000*1000/std::max<I>(bodyplan::sqrtP(pf.wind),1),300,1500);
    const I lift=clampI(1000*1000/g,300,2000);
    auto hz=[&](I base,I sizeMm){ return clampI(base*bodyplan::isqrt(2000*1000/std::max<I>(sizeMm,1))/1000*beat/1000,2,2000); };
    auto band=[&](Swarm& s,I lo,I hi){ s.lowMm=lo*lift/1000; s.highMm=hi*lift/1000*calm/1000; };
    // Months whose afternoons (monthly mean plus half the day's swing) reach a temperature.
    auto warmRun=[&](I milliC){ return run([&](int m){ return b.tempMilliC[std::size_t(m)]+b.diurnalMilliC/2>=milliC; }); };
    // Light emitted for the planet's eyes: yellow-green under the Sun, orange under a red star.
    const I red=clampI(e.red_permille,0,1000);
    const std::array<I,3> landGlow{clampI(650+(red-500)*7/10,300,1000),clampI(1000-std::max<I>(red-500,0)*8/10,300,1000),
                                   clampI(150-(red-500)/5,20,300)};
    if (biome::marine(b.kind)) {
        const auto col=depths::column(at,b);
        const auto& p=col.plankton;
        if (p.glowPermille>=100) {
            Swarm s;
            s.kind=Kind::seaSparkle; s.sizeMm=1; s.glow={90,420,1000}; s.color={60,80,90};
            s.flashMs=400; s.flashPeriodMs=2500;
            s.perHundredM2=clampI(p.glowPermille*3,30,3000);
            s.lowMm=-1500; s.highMm=0; s.speedMmS=20;
            const auto w=warmRun(15000);
            s.fromMonth=w.first; s.months=w.second;
            s.hours=Hours::night;
            if (s.months>0) f.swarms.push_back(s);
        }
        if (p.swarms) {
            Swarm s;
            s.kind=Kind::krill; s.sizeMm=p.zooMm; s.color={820,300,240};
            s.perHundredM2=600; s.clusterRadiusMm=6000; s.clustersPerHectare=3;
            s.lowMm=-20000; s.highMm=-500; s.speedMmS=60;
            const auto bl=run([&](int m){ return b.daylight[std::size_t(m)]>=400; });
            s.fromMonth=bl.first; s.months=bl.second;
            s.hours=Hours::day;
            if (s.months>0) f.swarms.push_back(s);
        }
        return f;
    }
    const auto& crawler=b.animals[std::size_t(Niche::crawler)];
    if (!crawler.present) return f;
    const auto& cp=crawler.plan;
    const bool fly=cp.wingPairs>0;
    const I L=std::max<I>(cp.lengthMm,1);
    // Crawlers per m2 against Earth's temperate forest (about 100).
    const I many=clampI(crawler.densityMilli/100000000,30,2000);
    auto scaled=[&](I n){ return clampI(n*many/1000,1,5000); };
    const auto warm=warmRun(5000);    // small insects fly from about 5 C
    const I wet=clampI(bodyplan::sqrtP(b.rainYearMm*1000/900),300,2000);
    const I canopy=biome::detail::cover(b.plants,plantplan::Layer::canopy);
    std::array<I,3> dull{};
    for (int k=0;k<3;++k) dull[std::size_t(k)]=cp.color[std::size_t(k)]*6/10;
    // Ants: trails on the ground wherever crawlers are.
    {
        Swarm s;
        s.kind=Kind::ants; s.sizeMm=clampI(L/2,1,40); s.color=dull;
        s.perHundredM2=scaled(120); s.lowMm=0; s.highMm=0; s.speedMmS=clampI(30*1000/std::max<I>(bodyplan::sqrtP(g),1),5,100);
        s.fromMonth=warm.first; s.months=warm.second; s.hours=Hours::day;
        if (s.months>0) f.swarms.push_back(s);
    }
    if (fly) {
        // Midges and mosquitoes: dusk clouds where it is wet; dense in short cold summers.
        const bool tundra=b.kind==biome::Kind::tundra;
        Swarm s;
        s.kind=Kind::midges; s.sizeMm=clampI(L/4,1,20); s.wingHz=hz(700,s.sizeMm); s.color={120,110,100};
        s.perHundredM2=scaled(200*wet/1000*(tundra ? 4 : 1));
        s.clusterRadiusMm=clampI(900*calm/1000,200,2000); s.clustersPerHectare=clampI(6*wet/1000,1,40);
        band(s,800,2600); s.speedMmS=300;
        s.fromMonth=warm.first; s.months=warm.second; s.hours=tundra ? Hours::always : Hours::dusk;
        if (s.months>0 && b.rainYearMm>=250) f.swarms.push_back(s);
    }
    // Pollinators at the flowers in the bloom months.
    const auto ties=symbiosis::relations(at,b);
    int bloomFrom=0, bloomMonths=0;
    std::array<I,3> flower{800,700,300};
    for (const auto& p:ties.pollination)
        if (p.viable && p.animalPermille>=150 && p.bloomMonths>bloomMonths) { bloomFrom=p.bloomFrom; bloomMonths=p.bloomMonths; flower=p.flowerColor; }
    if (fly && ties.pollinatorDependencePermille>=100 && bloomMonths>0) {
        Swarm s;
        s.kind=Kind::pollinators; s.sizeMm=clampI(L*12/10,2,60); s.wingHz=hz(700,s.sizeMm);
        s.color=cp.accent;
        s.perHundredM2=scaled(ties.pollinatorDependencePermille*12/1000+2);
        band(s,150,1800); s.speedMmS=clampI(2500*beat/1000,300,8000);
        s.fromMonth=bloomFrom; s.months=bloomMonths; s.hours=Hours::day;
        f.swarms.push_back(s);
        // Butterflies: big wings where the air is dense and gravity light.
        Swarm u;
        u.kind=Kind::butterflies;
        u.sizeMm=clampI(L*5*bodyplan::sqrtP(clampI(bf.density,100,4000))/1000*1000/bodyplan::sqrtP(g),5,300);
        u.wingHz=clampI(10*beat/1000,2,60); u.color=flower;
        u.perHundredM2=scaled(ties.pollinatorDependencePermille*3/1000+1);
        band(u,300,3000); u.speedMmS=1500;
        u.fromMonth=bloomFrom; u.months=bloomMonths; u.hours=Hours::day;
        if (b.warmMilliC>=12000) f.swarms.push_back(u);
    }
    const bool night=[&]{ for (auto d:b.daylight) if (d<950) return true; return false; }();
    if (fly && night) {
        // Moths at night in the warm months.
        Swarm s;
        s.kind=Kind::moths; s.sizeMm=clampI(L*2,3,120); s.wingHz=hz(150,s.sizeMm); s.color=dull;
        s.perHundredM2=scaled(4); band(s,500,4000); s.speedMmS=1200;
        const auto w=warmRun(10000);
        s.fromMonth=w.first; s.months=w.second; s.hours=Hours::night;
        if (s.months>0) f.swarms.push_back(s);
    }
    // Glowing beetles: warm, wet, dark nights over grass and forest edges. They fly
    // where crawlers fly, otherwise they glow on the ground.
    const auto glowRun=warmRun(15000);
    if (night && glowRun.second>=2 && b.rainYearMm>=600 && b.kind!=biome::Kind::desert) {
        Swarm s;
        s.kind=fly ? Kind::fireflies : Kind::glowworms;
        s.sizeMm=clampI(L*13/10,2,60); s.wingHz=fly ? hz(120,s.sizeMm) : 0;
        s.color=dull; s.glow=landGlow;
        // Flashes come faster in warm nights: 5.5 s at 20 C, twice as fast every 10 C.
        s.flashMs=300;
        s.flashPeriodMs=clampI(5500*1000/std::max<I>(plantplan::exp2Twelfths((b.warmMilliC-20000)/1000*12/10),1),800,12000);
        s.perHundredM2=scaled(wet*25/1000*(canopy>=150 ? 1500 : 1000)/1000);
        if (fly) band(s,300,2500); else { s.lowMm=0; s.highMm=200; }
        s.speedMmS=fly ? 400 : 5;
        s.fromMonth=glowRun.first; s.months=glowRun.second; s.hours=Hours::dusk;
        f.swarms.push_back(s);
    }
    return f;
}

inline std::vector<Field> fields(const biome::Atlas& at) {
    std::vector<Field> out;
    for (const auto& b:at.biomes) out.push_back(field(at,b));
    return out;
}

// How strongly each swarm is about: month 0..11, hour in tenths from local midnight.
struct Active { int swarm=0; I strengthPermille=0; };
inline std::vector<Active> now(const biome::Atlas& at,const Field& f,int month,I hourTenths) {
    const auto& b=at.biomes.at(std::size_t(f.biome));
    const I day=std::max<I>(at.planet.dayHours*10,10);
    const I h=((hourTenths%day)+day)%day;
    const I lit=day*b.daylight[std::size_t(((month%12)+12)%12)]/1000;
    const I rise=day/2-lit/2, set=day/2+lit/2;
    const I ramp=std::max<I>(day/24,1);     // an hour on Earth
    auto inside=[&](I from,I to){           // smooth window [from, to) on the clock
        auto ahead=[&](I a,I x){ return ((x-a)%day+day)%day; };
        const I len=((to-from)%day+day)%day;
        if (len==0) return I(1000);
        const I t=ahead(from,h);
        if (t>=len) return I(0);
        return std::min<I>({I(1000),(t+1)*1000/ramp,(len-t)*1000/ramp});
    };
    std::vector<Active> out;
    for (std::size_t i=0;i<f.swarms.size();++i) {
        const auto& s=f.swarms[i];
        const int m=((month-s.fromMonth)%12+12)%12;
        if (m>=s.months) continue;
        I k=0;
        switch (s.hours) {
            case Hours::always: k=1000; break;
            case Hours::day: k=lit>=day ? 1000 : lit<=0 ? 0 : inside(rise,set); break;
            case Hours::night: k=lit<=0 ? 1000 : lit>=day ? 0 : inside(set,rise); break;
            case Hours::dusk:
                k=lit<=0 || lit>=day ? 300 : std::max(inside(set-ramp,set+3*ramp),inside(rise-2*ramp,rise+ramp)/2);
                break;
        }
        if (k>0) out.push_back({int(i),k});
    }
    return out;
}

// ---- particles ---------------------------------------------------------------
struct Particle {
    int swarm=0;
    I xMm=0, yMm=0, zMm=0;          // inside the tile, z above the ground (negative: under water)
    I glowPermille=0;               // light on now
};

namespace detail {
inline std::uint64_t mix(std::uint64_t x) {
    x+=0x9e3779b97f4a7c15ull;
    x=(x^(x>>30))*0xbf58476d1ce4e5b9ull;
    x=(x^(x>>27))*0x94d049bb133111ebull;
    return x^(x>>31);
}
inline I below(std::uint64_t& h,I n) { h=mix(h); return n>0 ? I(h%std::uint64_t(n)) : 0; }
// sin of an angle in 1/4096 turns, x 1000 (16-entry quarter table, linear in between).
inline I sin4096(I a) {
    static constexpr std::array<I,17> q{0,98,195,290,383,471,556,634,707,773,831,882,924,957,981,995,1000};
    a=((a%4096)+4096)%4096;
    const I quarter=a/1024, r=a%1024;
    const I idx=(quarter%2==0 ? r : 1024-r);
    const I i=idx/64, f=idx%64;
    const I v=q[std::size_t(i)]+(q[std::size_t(std::min<I>(i+1,16))]-q[std::size_t(i)])*f/64;
    return quarter<2 ? v : -v;
}
inline I cos4096(I a) { return sin4096(a+1024); }
} // namespace detail

// Particles of the active swarms in one square tile (side tileMm) at time timeMs.
// quality scales the counts (1000 = full), budget caps the total. wrap keeps every particle inside
// its tile; without it a loop may cross the border by its own radius instead of jumping to the far
// side, which is what a scene that draws neighbouring tiles wants (Backdrop.h).
inline void particles(const Field& f,const std::vector<Active>& active,std::uint64_t seed,I tileX,I tileY,
                      I tileMm,I timeMs,I quality,std::size_t budget,std::vector<Particle>& out,bool wrap=true) {
    using namespace detail;
    out.clear();
    const I area=tileMm/1000*(tileMm/1000);                  // m2
    for (const auto& a:active) {
        const auto& s=f.swarms[std::size_t(a.swarm)];
        std::uint64_t h=mix(seed^mix(std::uint64_t(tileX)*0x632be59bd9b4e019ull^std::uint64_t(tileY)*0x85157af5ull^
                                     std::uint64_t(a.swarm+1)*0x9e3779b9ull));
        I n=s.perHundredM2*area/100*a.strengthPermille/1000*quality/1000;
        // Fractional particle: decided by the tile's own dice, so sparse swarms still show up.
        if (n==0 && below(h,100)<s.perHundredM2*area*a.strengthPermille/1000*quality/1000) n=1;
        const I clusters=s.clusterRadiusMm>0 ? std::max<I>(s.clustersPerHectare*area/10000,n>0 ? 1 : 0) : 0;
        std::vector<std::array<I,3>> centres;
        for (I c=0;c<clusters;++c)
            centres.push_back({below(h,tileMm),below(h,tileMm),s.lowMm+below(h,std::max<I>(s.highMm-s.lowMm,1))});
        for (I i=0;i<n && out.size()<budget;++i) {
            Particle p;
            p.swarm=a.swarm;
            const I phase=below(h,4096);
            const I period=std::max<I>(1500+below(h,3000),1);       // ms per loop
            const I turn=(timeMs%period)*4096/period+phase;
            if (!centres.empty()) {
                const auto& c=centres[std::size_t(i%I(centres.size()))];
                const I r=below(h,std::max<I>(s.clusterRadiusMm,1));
                p.xMm=c[0]+r*cos4096(turn)/1000;
                p.yMm=c[1]+r*sin4096(turn)/1000;
                p.zMm=c[2]+r*sin4096(turn*2+phase)/2000;
            } else if (s.lowMm==s.highMm) {
                // On the ground: a trail across the tile.
                const I x0=below(h,tileMm), y0=below(h,tileMm), dir=below(h,4096);
                const I go=s.speedMmS*timeMs/1000%std::max<I>(tileMm/4,1);
                p.xMm=x0+go*cos4096(dir)/1000; p.yMm=y0+go*sin4096(dir)/1000; p.zMm=s.lowMm;
            } else {
                // Scattered: a slow loop around a home point.
                const I r=std::max<I>(s.speedMmS*period/1000/6,1);
                p.xMm=below(h,tileMm)+r*cos4096(turn)/1000;
                p.yMm=below(h,tileMm)+r*sin4096(turn)/1000;
                p.zMm=s.lowMm+below(h,std::max<I>(s.highMm-s.lowMm,1))+r*sin4096(turn+phase)/4000;
            }
            if (wrap) {
                p.xMm=((p.xMm%tileMm)+tileMm)%tileMm;
                p.yMm=((p.yMm%tileMm)+tileMm)%tileMm;
            }
            if (s.flashPeriodMs>0) {
                const I t=(timeMs+phase*s.flashPeriodMs/4096)%s.flashPeriodMs;
                p.glowPermille=t<s.flashMs ? 1000-t*1000/std::max<I>(s.flashMs,1)/2 : 0;
            }
            out.push_back(p);
        }
    }
}

// ---- JSON ----------------------------------------------------------------------
inline std::string json(const biome::Atlas& at,const std::vector<Field>& fs,int month=-1,I hourTenths=-1) {
    using biome::num;
    using depths::rgb;
    std::string o="{\"biomes\":[";
    for (std::size_t i=0;i<fs.size();++i) {
        const auto& f=fs[i];
        o+=std::string(i ? "," : "")+"{\"id\":"+num(f.biome)+",\"kind\":\""+biome::name(at.biomes[std::size_t(f.biome)].kind)+"\",\"swarms\":[";
        for (std::size_t k=0;k<f.swarms.size();++k) {
            const auto& s=f.swarms[k];
            o+=std::string(k ? "," : "")+"{\"kind\":\""+name(s.kind)+"\",\"sizeMm\":"+num(s.sizeMm)+",\"wingHz\":"+num(s.wingHz)+
               ",\"color\":"+rgb(s.color)+",\"glow\":"+rgb(s.glow)+",\"flashMs\":"+num(s.flashMs)+
               ",\"flashPeriodMs\":"+num(s.flashPeriodMs)+",\"perHundredM2\":"+num(s.perHundredM2)+
               ",\"clusterRadiusMm\":"+num(s.clusterRadiusMm)+",\"clustersPerHectare\":"+num(s.clustersPerHectare)+
               ",\"lowMm\":"+num(s.lowMm)+",\"highMm\":"+num(s.highMm)+",\"speedMmS\":"+num(s.speedMmS)+
               ",\"fromMonth\":"+num(s.fromMonth)+",\"months\":"+num(s.months)+",\"hours\":\""+name(s.hours)+"\"}";
        }
        o+="]";
        if (month>=0) {
            o+=",\"active\":[";
            const auto act=now(at,f,month,hourTenths);
            for (std::size_t k=0;k<act.size();++k)
                o+=std::string(k ? "," : "")+"{\"kind\":\""+name(f.swarms[std::size_t(act[k].swarm)].kind)+
                   "\",\"strengthPermille\":"+num(act[k].strengthPermille)+"}";
            o+="]";
        }
        o+="}";
    }
    return o+"]}";
}
} // namespace aiverse::genesis::micro
