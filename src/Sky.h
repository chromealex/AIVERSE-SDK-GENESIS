#pragma once
// GENESIS sky: the planet's air as the engine's PRISMA atmosphere sees it.
//
// The planet decides what the sky and the haze look like; the engine draws them
// (render::PhysicalSky in PRISMA: Rayleigh + Mie single scattering, clouds, the sun disk,
// volumetric light shafts through the sun shadow map). This header turns the planet into the
// optical numbers that pass needs, and into nothing else:
//
//   star      effective temperature from the red share of the spectrum (Sun 500 -> 5772 K) and
//             the star's colour in linear sRGB relative to the Sun (luminance 1000), from a
//             Planck spectrum through the CIE 1931 observer
//   rayleigh  scattering of the air at the surface relative to Earth: number density
//             (pressure / temperature) times the gases' cross sections (CO2 2.5x N2, O2 and Ar
//             a little less); scale height RT/(Mg) from temperature, mean molar mass and gravity;
//             their product is the optical depth of the whole column (Earth 1000)
//   aerosols  water haze from evaporation (ocean, rain, warmth: vapour doubles every 10 K) and
//             mineral dust from dry land that thin gravity keeps aloft; dust tints the haze
//             orange and mixes high into the column; both thin out in air too rare to carry them
//   ground    light reaching the ground through thick air and cloud decks (Venus): no star disk,
//             a few percent of its light as a reddened glow
//   haze      extinction per metre near the ground (light shafts and aerial perspective)
//   planet    radius from gravity at Earth's density
//
// Integer arithmetic only (Kelvin, metres, permille), so both numeric modes agree. Presentation
// only: nothing here feeds the simulation.
#include "BodyPlan.h"
#include <algorithm>
#include <array>
#include <string>

namespace aiverse::genesis::sky {
using I=bodyplan::I;
using bodyplan::Environment;
using bodyplan::isqrt;
using bodyplan::mul;
using bodyplan::divp;

struct Air {
    I starK=5772;
    std::array<I,3> star{1000,1000,1000};   // linear sRGB relative to the Sun, luminance 1000
    I densityPermille=1000;      // number density at the surface vs Earth sea level
    I crossPermille=1000;        // mean Rayleigh cross section of the gas mix vs Earth air
    I molarMg=28960;             // mean molar mass, mg/mol
    I rayleighPermille=1000;     // surface Rayleigh scattering vs Earth = density x cross section
    I rayleighHeightM=8000;      // scale height of the gas
    I mieHeightM=1200;           // scale height of the aerosols
    I columnPermille=1000;       // Rayleigh optical depth of the whole column vs Earth
    I vapourPermille=1000;       // water vapour vs Earth's mean
    I dustPermille=0;            // mineral dust, 0 clean .. 1000 a dust-storm planet
    I miePermille=1000;          // aerosol scattering at the surface vs Earth
    std::array<I,3> mieTint{1000,1000,1000};   // aerosol albedo per channel: grey water haze, orange dust
    I hazeMicroPerM=120;         // ground extinction (Rayleigh + aerosols), 1e-6 per metre
    I planetRadiusKm=6360;
    // Thick air and cloud decks (Venus): light reaching the ground at a high star, permille of the
    // light at the top, per channel. direct: the star's disk (Rayleigh e^-tau, a deck hides it);
    // ground: direct plus diffuse after many scatterings (conservative two-stream,
    // T = 1 / (1 + 3/4 tau (1-g)), Rayleigh g = 0, a sulfuric-acid deck tau ~30, g ~0.75).
    I deckPermille=0;            // 1000: a deck over the whole sky
    std::array<I,3> direct{955,897,767}, ground{966,925,834};
};

namespace detail {
// Planck spectrum through the CIE 1931 observer (Wyman 2013 fit), linear sRGB relative to the
// Sun's 5772 K, luminance 1000; and the red share of 380-780 nm above 565 nm (Sun 501).
struct StarRow { I kelvin, red; std::array<I,3> rgb; };
inline constexpr std::array<StarRow,17> stars{{
    {1800,951,{2562,637,0}},   {2000,929,{2326,705,22}},   {2400,876,{1965,801,128}},
    {2800,818,{1712,865,244}}, {3200,760,{1527,908,363}},  {3600,706,{1387,937,479}},
    {4000,657,{1279,959,590}}, {4500,603,{1174,977,719}},  {5000,558,{1093,989,838}},
    {5772,500,{1000,1000,1000}},{6500,460,{936,1006,1131}}, {7500,417,{873,1009,1283}},
    {9000,372,{809,1010,1461}}, {11000,334,{757,1009,1633}},{14000,301,{711,1005,1804}},
    {20000,269,{667,999,1994}}, {30000,247,{638,993,2138}}}};
inline I lerp(I a,I b,I t,I n) { return a+(b-a)*t/std::max<I>(n,1); }
// 1000 * 2^(tenths/10), linear between powers of two.
inline I pow2Tenths(I x) {
    x=std::clamp<I>(x,-100,100);
    const I whole=x>=0 ? x/10 : -((-x+9)/10);
    const I frac=x-whole*10;
    I base=1000;
    if (whole>=0) base<<=whole; else base=std::max<I>(base>>(-whole),1);
    return base+base*frac/10;
}
inline I clampP(I v) { return std::clamp<I>(v,0,1000); }
} // namespace detail

// Effective temperature for a red share; colour for a temperature (both by the table above).
inline I starKelvin(I redPermille) {
    const auto& t=detail::stars;
    const I r=std::clamp<I>(redPermille,t.back().red,t.front().red);
    for (std::size_t i=0;i+1<t.size();++i)
        if (r<=t[i].red && r>=t[i+1].red)
            return detail::lerp(t[i].kelvin,t[i+1].kelvin,t[i].red-r,t[i].red-t[i+1].red);
    return 5772;
}
inline std::array<I,3> starColor(I kelvin) {
    const auto& t=detail::stars;
    const I k=std::clamp<I>(kelvin,t.front().kelvin,t.back().kelvin);
    for (std::size_t i=0;i+1<t.size();++i)
        if (k>=t[i].kelvin && k<=t[i+1].kelvin) {
            std::array<I,3> c{};
            for (int ch=0;ch<3;++ch) c[ch]=detail::lerp(t[i].rgb[ch],t[i+1].rgb[ch],k-t[i].kelvin,t[i+1].kelvin-t[i].kelvin);
            return c;
        }
    return {1000,1000,1000};
}

// deckPa: pressure level of a planet-wide cloud deck (exoplanet `cloudDeckPa`), 0 for none.
inline Air air(const Environment& e,I deckPa=0) {
    using namespace detail;
    Air a;
    a.starK=starKelvin(e.red_permille);
    a.star=starColor(a.starK);
    const I kelvin=std::max<I>(e.temperature_C+273,40);
    const I gravity=std::clamp<I>(e.gravity_mg,50,5000);
    // Gas mix, dry permille: oxygen and CO2 as given, ~9 argon, nitrogen the rest.
    const I o2=clampP(e.oxygen_permille), co2=std::clamp<I>(e.carbon_ppm/1000,0,1000-o2);
    const I ar=std::min<I>(9,1000-o2-co2), n2=std::max<I>(1000-o2-co2-ar,0);
    a.crossPermille=(1040*n2+860*o2+830*ar+2480*co2)/1000;
    a.molarMg=(28014*n2+31998*o2+39948*ar+44010*co2)/1000;
    a.densityPermille=std::clamp<I>(e.pressure_Pa*1000/101325*288/kelvin,0,200000);
    a.rayleighPermille=mul(a.densityPermille,a.crossPermille);
    // H = R T / (M g): Earth 8.0 km at 288 K, 28.96 g/mol, 1 g.
    a.rayleighHeightM=std::clamp<I>(8000*kelvin/288*28960/std::max<I>(a.molarMg,1)*1000/gravity,500,200000);
    a.mieHeightM=std::clamp<I>(a.rayleighHeightM*3/20,100,30000);
    a.columnPermille=std::clamp<I>(a.rayleighPermille*a.rayleighHeightM/8000,0,1000000);
    // Water haze: evaporation from the sea and wet land, vapour doubles every 10 K (Earth 15 C).
    const I wet=clampP(e.ocean_permille*4/10+std::min<I>(e.rain_mm,1500)*6/10*1000/1500);
    a.vapourPermille=e.temperature_C>=-60 ? divp(mul(wet,pow2Tenths(e.temperature_C-15)),clampP(710*4/10+900*6/10*1000/1500)) : 0;
    // Dust: dry, bare land; low gravity keeps it aloft longer.
    const I dry=clampP((600-std::min<I>(e.rain_mm,600))*1000/600);
    const I land=clampP(1000-e.ocean_permille);
    a.dustPermille=clampP(mul(mul(dry,land),std::clamp<I>(divp(1000,isqrt(gravity*1000)),300,2500)));
    // No air to lift it below ~100 Pa: an airless planet's sky stays black (Mineral.h, Weather.h use the same line).
    if (e.pressure_Pa<100) a.dustPermille=0;
    // Water haze needs air to carry it: thin as sqrt(density) below Earth, not below 30 %. Fine dust
    // does not: Mars keeps an optical depth of ~0.5 aloft in 6 mbar (Lemmon et al. 2015).
    const I carry=std::clamp<I>(isqrt(std::min<I>(a.densityPermille,1000)*1000),300,1000);
    const I water=400+mul(600,std::min<I>(a.vapourPermille,4000));
    const I dust=mul(1500,a.dustPermille);
    a.miePermille=mul(water,carry)+dust;
    // Dust absorbs blue: the haze turns orange with the dust share.
    const I share=divp(dust,std::max<I>(water+dust,1));
    a.mieTint={1000,1000-mul(300,share),1000-mul(560,share)};
    // Water haze stays in the lowest air; wind-lifted dust mixes through most of the gas column
    // (Mars: dust scale height ~11 km, close to the gas's; optical depth ~0.5 on a clear day).
    a.mieHeightM=std::clamp<I>(a.rayleighHeightM*(150+mul(700,share))/1000,100,30000);
    // Ground extinction: Rayleigh ~13 per Mm at 550 nm on Earth plus aerosols; scaled up for a
    // game's visible depth (Earth 120 per Mm: visibility ~25 km, shafts visible near the trees).
    a.hazeMicroPerM=std::clamp<I>(mul(30,a.rayleighPermille)+mul(90,a.miePermille),2,2000);
    a.planetRadiusKm=std::clamp<I>(mul(6360,gravity),1500,30000);
    // Rayleigh optical depth of the column at the R, G, B of the sky model (Earth 46, 108, 265
    // thousandths: betaR x 8 km), then what reaches the ground.
    static constexpr std::array<I,3> earthTau{46,108,265};
    a.deckPermille=deckPa>=10000 ? 1000 : 0;
    for (int c=0;c<3;++c) {
        const I tau=earthTau[std::size_t(c)]*a.columnPermille/1000;   // thousandths
        // e^-tau by halving: e^-x = 2^(-x / ln 2), x in thousandths -> tenths of a halving.
        const I direct=tau>20000 ? 0 : pow2Tenths(-(tau*10/693));
        a.direct[std::size_t(c)]=a.deckPermille>0 ? 0 : std::min<I>(direct,1000);
        // Diffuse plus direct (two-stream, conservative); the deck in series: tau 30, 1-g = 0.25.
        I ground=1000*1000/(1000+tau*3/4);
        if (a.deckPermille>0) ground=ground*1000/(1000+30*1000*3/4/4);
        a.ground[std::size_t(c)]=std::clamp<I>(ground,0,1000);
    }
    return a;
}

inline std::string json(const Air& a) {
    auto rgb=[](const std::array<I,3>& c) {
        return "["+std::to_string(c[0])+","+std::to_string(c[1])+","+std::to_string(c[2])+"]";
    };
    return "{\"starK\":"+std::to_string(a.starK)+",\"star\":"+rgb(a.star)+
        ",\"densityPermille\":"+std::to_string(a.densityPermille)+",\"crossPermille\":"+std::to_string(a.crossPermille)+
        ",\"molarMg\":"+std::to_string(a.molarMg)+",\"rayleighPermille\":"+std::to_string(a.rayleighPermille)+
        ",\"rayleighHeightM\":"+std::to_string(a.rayleighHeightM)+",\"mieHeightM\":"+std::to_string(a.mieHeightM)+
        ",\"columnPermille\":"+std::to_string(a.columnPermille)+",\"vapourPermille\":"+std::to_string(a.vapourPermille)+
        ",\"dustPermille\":"+std::to_string(a.dustPermille)+",\"miePermille\":"+std::to_string(a.miePermille)+
        ",\"mieTint\":"+rgb(a.mieTint)+",\"hazeMicroPerM\":"+std::to_string(a.hazeMicroPerM)+
        ",\"planetRadiusKm\":"+std::to_string(a.planetRadiusKm)+",\"deckPermille\":"+std::to_string(a.deckPermille)+
        ",\"direct\":"+rgb(a.direct)+",\"ground\":"+rgb(a.ground)+"}";
}
} // namespace aiverse::genesis::sky
