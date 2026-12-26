#pragma once
// GENESIS mineral ground: what the bare surface of a planet is made of and what colour that makes
// it, computed from the planet (its air, water, heat, age and life) instead of picked from photos.
//
// The ground is a mixture of mineral end members, each with a measured reflectance in three bands
// (650, 550 and 450 nm, sRGB red, green and blue). Which minerals form, and how much of each:
//
//   crust       basalt everywhere (a rocky planet's first crust); granite-like felsic crust only
//               where liquid water has worked for a billion years ("no water, no granites",
//               Campbell & Taylor 1983): 60 % of the land on such a planet
//   weathering  liquid water turns basalt and feldspar into clay, faster the wetter and warmer
//               (West et al. 2005): rain R gives R / (R + 400 mm), scaled by temperature
//   iron        with free oxygen (O2 above 200 Pa, ~1 % of Earth's: the red beds after the Great
//               Oxidation, Holland 2006) the iron of the weathered rock becomes ferric oxides: hematite where warm and
//               dry, goethite where cool and wet (Schwertmann 1985); without oxygen it stays in
//               greenish ferrous clays (Archean soils); on a dry planet that once had water and
//               still has thin air (Mars) water photolysis and hydrogen escape oxidise the dust over
//               billions of years into nanophase ferric oxide (Bibring et al. 2006: the anhydrous
//               ferric era), with sulfate salts of its dried waters (Clark et al. 1982, ~7 % SO3)
//   heat        under a hot CO2 / SO2 greenhouse (400 C and more) basalt grows a thin hematite rind
//               (Pieters et al. 1986, Venera 13/14 spectra; Fegley et al. 1997); above 1100 C the
//               ground is molten and glows
//   no air      an airless surface is darkened and reddened by the star's wind and micrometeorites
//               (nanophase iron, space weathering): soils mature over a few hundred million years
//               (Hapke 2001; Pieters & Noble 2016)
//   ice         a frozen water planet: snow and ice over a little dust; a cold air with methane
//               rains organics (tholins) over water ice (Titan: Lorenz et al. 2008)
//   make-up     iron, floated feldspar and black carbon of the crust come from the star, weight and light of the
//               planet (Lithos.h); less iron makes paler basalt and less rust
//   life        plants make humus; a few percent of organic matter darkens topsoil (Earth soils)
//
// The mixture is intimate (grains mixed together), so reflectances do not average: dark grains
// dominate. Mixing uses the Kubelka-Munk remission F(R) = (1 - R)^2 / 2R, which adds by mass
// (Kubelka & Munk 1931; for soil iron oxides: Barron & Torrent 1986), then R = 1 + F - sqrt(F^2+2F).
//
// Three grounds come out: the soil (the fine mantle: weathering products, dust, humus), the rock
// (bedrock under a thin coat of the fines) and the sand (grains that resist weathering: quartz on
// a granite planet, dark basalt dunes on Mars).
//
// Integer arithmetic only, so both numeric modes agree.
#include <algorithm>
#include <array>
#include <cstdint>
#include <string>

namespace aiverse::genesis::mineral {
using I=std::int64_t;

enum class M { basalt, felsic, clay, ferrousClay, goethite, hematite, ferricDust, sulfate, humus, weathered,
               waterIce, co2Ice, tholin, glass, feldspar, graphite, count };
inline constexpr int kinds=int(M::count);

struct Endmember {
    const char* name;
    std::array<I,3> reflect;    // permille at 650, 550, 450 nm
    const char* source;
};
// Reflectance of fine powders in the visible (rounded from laboratory and lander spectra).
inline const std::array<Endmember,kinds>& endmembers() {
    static const std::array<Endmember,kinds> e{{
        {"basalt",      {90,85,80},    "fresh basalt fines; Mars dark regions (Mustard & Bell 1994)"},
        {"felsic",      {560,520,470}, "granite / quartz-feldspar sand (USGS spectral library, Kokaly et al. 2017)"},
        {"clay",        {550,520,450}, "Al/Mg smectite and kaolinite (Clark et al. 1990)"},
        {"ferrousClay", {300,330,290}, "ferrous smectite / chlorite, anoxic weathering (Clark et al. 1990)"},
        {"goethite",    {450,280,50},  "goethite (Sherman & Waite 1985)"},
        {"hematite",    {300,100,50},  "fine red hematite (Morris et al. 1985)"},
        {"ferricDust",  {320,150,80},  "martian bright dust, nanophase ferric oxide (Bell et al. 2000)"},
        {"sulfate",     {750,730,700}, "sulfate and chloride salts (Cloutis et al. 2006)"},
        {"humus",       {60,35,20},    "soil organic matter (Ben-Dor et al. 1999)"},
        {"weathered",   {75,62,50},    "mature space-weathered basaltic regolith, lunar mare (Pieters & Noble 2016)"},
        {"waterIce",    {900,920,940}, "snow and frost (Warren 1982)"},
        {"co2Ice",      {720,710,690}, "martian seasonal CO2 frost (Kieffer et al. 2000)"},
        {"tholin",      {130,85,50},   "organic haze sediment, Titan (Lorenz et al. 2008)"},
        {"glass",       {40,40,40},    "quenched basaltic glass, fresh lava"},
        {"feldspar",    {600,590,570}, "plagioclase, rock without iron: lunar anorthosite powder (Cheek et al. 2013), rounded"},
        {"graphite",    {20,20,20},    "fine black carbon, an estimate (Murchie et al. 2015: what darkens Mercury)"},
    }};
    return e;
}
inline const char* name(M m) { return endmembers()[std::size_t(m)].name; }

using Mix=std::array<I,kinds>;   // permille by mass

// What the ground depends on. ageMyr: how long the surface has been weathering.
struct Input {
    I temperatureC=15, pressurePa=101325, oxygenPermille=210, carbonPpm=420, methanePpm=2;
    I oceanPermille=710, rainMm=900, ageMyr=4570, waterMilliOceans=1000;
    bool liquidWater=true;
    bool frozenWater=false;       // a frozen water planet (snow and ice at the surface)
    bool envelope=false;          // no solid surface under the gas
    bool plants=true;             // land plants: humus
    bool magma=false;             // a magma ocean (Exoplanet.h `magmaOcean`)
    // What the planet is made of (Lithos.h, tint()), permille; the defaults are the Earth's.
    I iron=1000;                  // iron oxide of its basalt against the Earth's: it is what makes basalt dark and what rusts
    I feldspar=0;                 // share of the crust that floated up as feldspar (the highlands of the Moon)
    I graphite=0;                 // black carbon where no oxygen took it (Mercury)
};

enum class Kind { soil, rust, regolith, basalt, ice, notional, lava, organics };

struct Ground {
    Kind kind=Kind::soil;
    Mix soil{}, rock{}, sand{};
    std::array<I,3> soilR{}, rockR{}, sandR{};      // reflectance, permille, 650/550/450 nm
    I albedoPermille=0;                             // the soil's mean visible reflectance
    I iron=1000;                                    // of its basalt, permille of the Earth's (Input)
    I glowK=0;                                      // a molten surface's temperature (0: none)
    std::string why;                                // the rules that applied, for people
};

namespace detail {
inline I isqrt(I v) {
    if (v<=0) return 0;
    I r=I(1)<<31;
    I lo=0, hi=std::min<I>(v,I(3037000499));
    while (lo<hi) { r=(lo+hi+1)/2; if (r<=v/r) lo=r; else hi=r-1; }
    return lo;
}
// Kubelka-Munk remission, millionths, of a reflectance in permille.
inline I remission(I r) {
    r=std::clamp<I>(r,5,995);
    const I d=1000-r;
    return d*d*1000/(2*r);          // (1-R)^2/(2R) * 1e6 with R=r/1000
}
// Reflectance (permille) back from a remission in millionths.
inline I reflectance(I f) {
    // R = 1 + F - sqrt(F^2 + 2F), in millionths.
    const I u=1000000;
    const I r=u+f-isqrt(f*f+2*f*u);
    return std::clamp<I>((r+500)/1000,0,1000);
}
} // namespace detail

/// Humus in the soil, permille: what grows in a year (Lieth 1975, the lesser of what warmth and rain allow) against how fast it rots, twice as fast for ten
/// degrees more (Raich & Schlesinger 1992). 55 at 15 C and 900 mm: black earth in cool grassland, next to none in a desert, thin and red in the wet tropics.
inline I humus(I t, I rainMm) {
    static constexpr I warmth[]{45,146,445,1165,2123,2656,2878,2958}, wet[]{0,371,696,981,1231,1450,1642,1810,1958,2087,2201,2300,2387,2464,2531};      // every 10 C from -20, every 200 mm; g/m2 a year
    const auto read=[](const I* a, I n, I x, I step) { x=std::clamp<I>(x,0,(n-1)*step); const I i=std::min<I>(x/step,n-2); return a[i]+(a[i+1]-a[i])*(x-i*step)/step; };
    const auto grows=[&](I c, I mm) { return std::min(read(warmth,8,c+20,10),read(wet,15,mm,200)); };
    static constexpr I rots[]{11314,8000,5657,4000,2828,2000,1414,1000,707,500,354,250,177}; const I k=read(rots,13,t+20,5);      // from -20 C
    return std::clamp<I>(55*grows(t,rainMm)*k/std::max<I>(grows(15,900)*1000,1),2,160);
}

// Reflectance of an intimate mixture, per band.
inline std::array<I,3> reflect(const Mix& m) {
    I total=0;
    for (I w:m) total+=std::max<I>(w,0);
    std::array<I,3> out{};
    if (total<=0) return {420,420,430};
    for (int b=0;b<3;++b) {
        I f=0;
        for (int k=0;k<kinds;++k) if (m[std::size_t(k)]>0)
            f+=detail::remission(endmembers()[std::size_t(k)].reflect[std::size_t(b)])*m[std::size_t(k)]/total;
        out[std::size_t(b)]=detail::reflectance(f);
    }
    return out;
}

// Linear reflectance (permille) to a display value (gamma 2.2, permille), as the scenes show colours.
inline I display(I r) {
    static constexpr I t[65]={0,23,43,62,80,99,116,134,151,168,185,202,218,235,251,267,284,300,316,332,347,363,379,394,410,425,441,456,
        472,487,502,517,533,548,563,578,593,608,623,637,652,667,682,697,711,726,741,755,770,784,799,813,828,842,857,871,886,900,914,929,
        943,957,972,986,1000};
    r=std::clamp<I>(r,0,1000);
    const I q=detail::isqrt(r*4096000);            // 64 sqrt(r/1000) * 1000
    const I k=std::min<I>(q/1000,63), f=q-k*1000;
    return t[k]+(t[k+1]-t[k])*f/1000;
}
inline std::array<I,3> display(const std::array<I,3>& r) { return {display(r[0]),display(r[1]),display(r[2])}; }

namespace detail {
inline void normalise(Mix& m) {
    I total=0;
    for (I& w:m) { w=std::max<I>(w,0); total+=w; }
    if (total<=0) return;
    I sum=0; int big=0;
    for (int k=0;k<kinds;++k) { m[std::size_t(k)]=m[std::size_t(k)]*1000/total; sum+=m[std::size_t(k)]; if (m[std::size_t(k)]>m[std::size_t(big)]) big=k; }
    m[std::size_t(big)]+=1000-sum;
}
inline I& at(Mix& m,M k) { return m[std::size_t(k)]; }
inline I get(const Mix& m,M k) { return m[std::size_t(k)]; }
} // namespace detail

inline Ground ground(const Input& in) {
    using detail::at;
    using detail::get;
    Ground g; g.iron=in.iron;
    const I t=in.temperatureC, p=in.pressurePa, age=std::max<I>(in.ageMyr,0);
    if (in.envelope) {
        // No solid surface within reach of a walker: the scenes draw a neutral stand-in.
        g.kind=Kind::notional;
        g.soilR=g.rockR=g.sandR={170,170,180};
        g.albedoPermille=173;
        g.why="no solid surface under the envelope";
        return g;
    }
    if (in.magma || t>=1100) {
        g.kind=Kind::lava;
        at(g.soil,M::glass)=1000; g.rock=g.soil; g.sand=g.soil;
        g.glowK=std::max<I>(t+273,1400);
        g.why="molten surface: fresh glass crusts over glowing lava";
    } else if (in.frozenWater) {
        g.kind=Kind::ice;
        at(g.soil,M::waterIce)=990; at(g.soil,M::basalt)=10;
        at(g.rock,M::waterIce)=600; at(g.rock,M::basalt)=400;
        at(g.sand,M::waterIce)=900; at(g.sand,M::basalt)=100;
        g.why="frozen water planet: snow and ice over a little dust";
    } else if (in.methanePpm>=1000 && p>=10000 && t< -100) {
        g.kind=Kind::organics;
        at(g.soil,M::tholin)=700; at(g.soil,M::waterIce)=300;
        at(g.rock,M::waterIce)=700; at(g.rock,M::tholin)=300;
        at(g.sand,M::tholin)=900; at(g.sand,M::waterIce)=100;
        g.why="cold methane air: organic sediment over a water-ice crust (Titan)";
    } else {
        std::string why;
        // The crust: granite-like only where water has long worked (and plates recycled it).
        const I felsic=in.liquidWater && age>=1000 ? 600 : 0;
        const I floats=(1000-felsic)*std::clamp<I>(in.feldspar,0,1000)/1000, basalt=1000-felsic-floats;
        // Basalt is dark by its iron: with less of it than the Earth's it is that much paler.
        const I iron=std::clamp<I>(in.iron,0,3000), pale=basalt*(1000-std::min<I>(iron,1000))/1000;
        Mix fines{};
        at(fines,M::basalt)=basalt-pale; at(fines,M::felsic)=felsic; at(fines,M::feldspar)=floats+pale; at(fines,M::graphite)=std::max<I>(in.graphite,0);
        why=felsic>0 ? "granite continents and basalt" : floats>0 ? "feldspar highlands and basalt" : "basaltic crust";
        if (iron<700) why+=", poor in iron and pale"; else if (iron>1400) why+=", rich in iron";
        if (in.graphite>0) why+=", blackened by graphite";
        const bool airless=p<100;
        // Water at the surface now (ice caps count), not only in the planet's past inventory.
        const bool water=in.waterMilliOceans>=10 && in.oceanPermille>0;
        // Free oxygen of a living planet: above about 1 % of Earth's partial pressure (200 Pa). The
        // photochemical trace of a CO2 planet (Mars: 0.8 Pa) does not rust soils.
        const bool oxic=in.pressurePa*in.oxygenPermille/1000>=200;
        I alteredBasalt=0, alteredFelsic=0;
        if (in.liquidWater) {
            // Chemical weathering: wetter and warmer is faster.
            const I rain=std::max<I>(in.rainMm,0);
            const I a=std::clamp<I>(rain*1000/(rain+400)*std::clamp<I>(t+10,0,40)/30,0,850);
            alteredBasalt=basalt*a/1000; alteredFelsic=felsic*a/2000;   // quartz survives
            why+=", clays from rain";
        } else if (water && age>=500 && !airless && t<200) {
            alteredBasalt=basalt/10;                                     // clays of an old wet age
            why+=", clays of an old wet age";
        }
        { const I p=basalt>0 ? alteredBasalt*pale/basalt : 0; at(fines,M::basalt)-=alteredBasalt-p; at(fines,M::feldspar)-=p; at(fines,M::felsic)-=alteredFelsic; }
        const I clay=alteredBasalt+alteredFelsic;
        if (oxic && clay>0) {
            // Iron of the weathered rock as ferric oxides: hematite warm and dry, goethite cool and wet.
            const I rust=(alteredBasalt*15/100+alteredFelsic*5/100)*iron/1000;
            const I hem=std::clamp<I>(300+(t-15)*30-(in.rainMm-800)/3,50,900);
            at(fines,M::hematite)+=rust*hem/1000; at(fines,M::goethite)+=rust-rust*hem/1000;
            at(fines,M::clay)+=clay-rust;
            why+=", iron rusted by free oxygen";
        } else if (in.liquidWater) {
            at(fines,M::ferrousClay)+=alteredBasalt; at(fines,M::clay)+=alteredFelsic;
            why+=", iron kept ferrous without oxygen";
        } else at(fines,M::clay)+=clay;
        if (!in.liquidWater && water && !airless) {
            // Water photolysis and hydrogen escape oxidise the dust over billions of years (Mars).
            const I dust=900*age/(age+500)*std::min<I>(iron,1000)/1000;
            const I left=get(fines,M::basalt)+get(fines,M::felsic)+get(fines,M::feldspar);
            at(fines,M::basalt)-=get(fines,M::basalt)*dust/1000;
            at(fines,M::felsic)-=get(fines,M::felsic)*dust/1000;
            at(fines,M::feldspar)-=get(fines,M::feldspar)*dust/1000;
            at(fines,M::ferricDust)+=left*dust/1000;
            at(fines,M::sulfate)+=70;
            why+=", dust oxidised by sunlight split water, salts of dried water";
        }
        if (!in.liquidWater && oxic && !airless) { at(fines,M::hematite)+=20; why+=", oxidised desert varnish"; }
        if (t>=400 && p>=1000000) {
            at(fines,M::hematite)+=30;
            why+=", hematite rind from the hot air";
        }
        if (airless) {
            const I mature=850*age/(age+300);
            const I b=get(fines,M::basalt);
            at(fines,M::basalt)-=b*mature/1000; at(fines,M::weathered)+=b*mature/1000;
            why+=", darkened by the star's wind (space weathering)";
        }
        if (in.plants && in.liquidWater) { at(fines,M::humus)+=humus(t,in.rainMm); why+=", humus of plants"; }
        g.soil=fines;
        // Rock: fresh crust under a thin coat of the fines (no humus).
        Mix fresh{}; at(fresh,M::basalt)=basalt-pale; at(fresh,M::felsic)=felsic; at(fresh,M::feldspar)=floats+pale; at(fresh,M::graphite)=std::max<I>(in.graphite,0);
        Mix coat=fines; at(coat,M::humus)=0; detail::normalise(coat);
        for (int k=0;k<kinds;++k) g.rock[std::size_t(k)]=fresh[std::size_t(k)]*750/1000+coat[std::size_t(k)]*250/1000;
        // Sand: the grains weathering leaves (quartz, or basalt where it never rained) with half
        // the coat of oxides; no clay, little humus.
        Mix sand{};
        at(sand,M::felsic)=felsic; { const I p=basalt>0 ? alteredBasalt*pale/basalt : 0; at(sand,M::basalt)=basalt-pale-alteredBasalt+p; at(sand,M::feldspar)=floats+pale-p; } at(sand,M::graphite)=std::max<I>(in.graphite,0);
        if (airless) { const I b=get(sand,M::basalt)*(850*age/(age+300))/1000; at(sand,M::basalt)-=b; at(sand,M::weathered)+=b; }
        for (M k:{M::goethite,M::hematite,M::ferricDust,M::sulfate}) at(sand,k)+=get(fines,k)/(k==M::ferricDust ? 8 : 2);
        at(sand,M::humus)=get(fines,M::humus)/20;
        g.sand=sand;
        // What the ground looks like as a whole.
        const I dustShare=get(fines,M::ferricDust), mature=get(fines,M::weathered);
        if (get(fines,M::humus)>0) g.kind=Kind::soil;
        else if (dustShare>=400) g.kind=Kind::rust;
        else if (mature>=400) g.kind=Kind::regolith;
        else if (get(fines,M::clay)+get(fines,M::ferrousClay)>=300) g.kind=Kind::soil;
        else g.kind=Kind::basalt;
        g.why=why;
    }
    detail::normalise(g.soil); detail::normalise(g.rock); detail::normalise(g.sand);
    g.soilR=reflect(g.soil); g.rockR=reflect(g.rock); g.sandR=reflect(g.sand);
    g.albedoPermille=(g.soilR[0]+g.soilR[1]+g.soilR[2])/3;
    return g;
}

/// Oxygen and water rust the iron on every grain: sand and dry soil of a living planet are ochre, not grey. The more rock has rotted the thicker the coat, and
/// it is yellow where it is cool and wet (goethite), red where it is warm and dry (hematite): Schwertmann 1993. The Earth's mean gives {450,330,165} on 85 parts of a hundred of its sand.
inline void rust(Ground& g) {
    const I red=detail::get(g.soil,M::hematite), oxide=red+detail::get(g.soil,M::goethite); if (oxide<=0) return; const I hem=red*1000/oxide, much=std::min<I>(oxide*1000/45,3000);      // 45 permille: of the Earth's soil
    static constexpr I coats[]{0,378,613,759,850,907,942,964,978,986,991,995,997}, thin[]{0,139,259,362,451,528,593,650,699,741,777,808,835}; const auto read=[&](const I* a) { const I i=std::min<I>(much/250,11); return a[i]+(a[i+1]-a[i])*(much-i*250)/250; };      // 1-exp(-1.9 x) and 1-exp(-.6 x)
    const auto to=[&](std::array<I,3>& c, std::array<I,3> yellow, std::array<I,3> ruddy, I share) { for (std::size_t k=0;k<3;++k) { const I o=yellow[k]+(ruddy[k]-yellow[k])*hem/1000; c[k]+=(o-c[k])*share/1000; } };
    to(g.sandR,{470,368,186},{395,226,107},read(coats)); to(g.soilR,{322,236,124},{240,120,72},read(thin));
}

// Frost on the ground (Weather.h `frost`): its colour, as reflectance.
inline std::array<I,3> frostReflect(bool carbonDioxide) {
    return endmembers()[std::size_t(carbonDioxide ? M::co2Ice : M::waterIce)].reflect;
}

inline std::string json(const Mix& m) {
    std::string s="{";
    bool first=true;
    for (int k=0;k<kinds;++k) if (m[std::size_t(k)]>0) {
        s+=std::string(first ? "" : ",")+"\""+name(M(k))+"\":"+std::to_string(m[std::size_t(k)]);
        first=false;
    }
    return s+"}";
}
} // namespace aiverse::genesis::mineral
