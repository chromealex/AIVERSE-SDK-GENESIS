#pragma once
// Measured values of real planets for the `exoplanet` method (`"planet": "<id>"`).
// These are observations, not results: every planet still goes through the same
// physics in Exoplanet.h, and any key of a request overrides the catalogue value.
// Unmeasured values stay NaN and are derived or assumed (the reply says which).
// Exoplanets: NASA Exoplanet Archive parameter sets, cited per planet; Solar
// System: NASA planetary fact sheets. docs/exoplanet.md lists the sources.
// Each exoplanet carries the published one-sigma errors of the same parameter
// set (minus, plus; log L errors turned into L): the `uncertainty` option
// samples them. Solar System values are known far better than the model and
// carry none. A luminosity without a published error gets it from the radius
// and temperature errors (L = R^2 T^4) when sampled.
#include "Exoplanet.h"
#include <array>
#include <string_view>

namespace aiverse::genesis::exoplanet {
struct Entry {
    const char* id;
    const char* name;
    const char* reference;
    Input (*make)();
};

namespace catalog {
inline void err(Input& p,const char* key,double minus,double plus) { p.errors[key]={minus,plus}; }
inline void err(Input& p,const char* key,double sigma) { p.errors[key]={sigma,sigma}; }
// A measured X-ray luminosity and the paper it comes from: the reply cites it
// for today's XUV instead of the planet's reference.
inline void xray(Input& p,double logLx,const char* cite) {
    p.logXrayErgS=logLx;
    p.cites["xuvTodayPerBolPpm"]=cite; p.cites["xuvNowEarth"]=cite;
}
// Measured X-ray luminosities of the host stars (log10 erg/s, ~0.1-2.4 keV,
// quiescent where flares were separated): Input::logXrayErgS. The Sun's is the
// middle of its cycle (Judge et al. 2003).
inline Input sun(Input p) {
    p.teffK=5772; p.luminositySun=1; p.massSun=1; p.radiusSun=1; p.ageGyr=4.57;
    xray(p,detail::sunLogXray,"Judge, Solomon & Ayres 2003, ApJ 593, 534: the Sun's X-ray over its cycle");
    return p;
}
inline Input earth() {
    Input p=sun({});
    p.name="Earth";
    p.semiMajorAU=1.000; p.periodDays=365.256; p.eccentricity=0.0167;
    p.massEarth=1; p.radiusEarth=1; p.rotationHours=24; p.tiltDeg=23.44;
    p.pressurePa=101325; p.carbonDioxidePpm=420; p.oxygenPpm=209500; p.temperatureC=15;
    p.bondAlbedo=0.306; p.oceanPermille=710; p.magneticPermille=1000;
    return p;
}
inline Input mars() {
    Input p=sun({});
    p.name="Mars";
    p.semiMajorAU=1.5237; p.periodDays=686.98; p.eccentricity=0.0934;
    p.massEarth=0.1074; p.radiusEarth=0.532; p.rotationHours=24.62; p.tiltDeg=25.19;
    p.pressurePa=610; p.carbonDioxidePpm=951000; p.oxygenPpm=1600; p.temperatureC=-63;
    p.bondAlbedo=0.25; p.magneticPermille=0;
    return p;
}
inline Input venus() {
    Input p=sun({});
    p.name="Venus";
    p.semiMajorAU=0.7233; p.periodDays=224.70; p.eccentricity=0.0068;
    p.massEarth=0.815; p.radiusEarth=0.9499; p.rotationHours=2802; p.tiltDeg=177.4;
    p.pressurePa=9200000; p.carbonDioxidePpm=965000; p.oxygenPpm=0; p.temperatureC=464;
    p.bondAlbedo=0.76; p.oceanPermille=0; p.magneticPermille=0;
    p.waterVapourPpm=30; p.acidClouds=1;    // Bezard & de Bergh 2007; Haus et al. 2016
    return p;
}
// TRAPPIST-1: Agol et al. 2021 (PSJ 2, 1); age 7.6 +- 2.2 Gyr, Burgasser & Mamajek 2017.
inline Input trappist(const char* name,double a,double days,double m,double r) {
    Input p;
    p.name=name;
    p.distancePc=12.43;                      // Gaia DR3
    p.teffK=2566; p.luminositySun=5.50e-4; p.massSun=0.0898; p.radiusSun=0.1192; p.ageGyr=7.6;
    xray(p,26.80,"Wheatley et al. 2017, MNRAS 465, L74: XMM X-ray of TRAPPIST-1");    // L_X / L_bol 2-4e-4, the middle
    p.flareSlope=0.61; p.flareIntercept=18.1;   // Evryscope + K2, bolometric (Glazer et al. 2020)
    p.semiMajorAU=a; p.periodDays=days; p.massEarth=m; p.radiusEarth=r;
    // log L = -3.26 +0.01 -0.02.
    err(p,"starTemperatureK",26); err(p,"starLuminositySun",2.48e-5,1.27e-5); err(p,"starMassSun",0.0023);
    err(p,"starRadiusSun",0.0013); err(p,"ageGyr",2.2);
    return p;
}
inline Input trappist(const char* name,double a,double days,double m,double r,double sa,double sm,double rm,double rp) {
    Input p=trappist(name,a,days,m,r);
    err(p,"semiMajorAU",sa); err(p,"massEarth",sm); err(p,"radiusEarth",rm,rp);
    return p;
}
// The archive lists e's semi-major axis as +-0.00250, a typo for 0.00025 (the others are 0.85 %).
inline Input trappist1d() { return trappist("TRAPPIST-1 d",0.02227,4.049219,0.388,0.788,0.00019,0.012,0.010,0.011); }
inline Input trappist1e() { return trappist("TRAPPIST-1 e",0.02925,6.101013,0.692,0.920,0.00025,0.022,0.012,0.013); }
inline Input trappist1f() { return trappist("TRAPPIST-1 f",0.03849,9.207540,1.039,1.045,0.00033,0.031,0.012,0.013); }
inline Input trappist1g() { return trappist("TRAPPIST-1 g",0.04683,12.352446,1.321,1.129,0.00040,0.038,0.013,0.015); }
// Proxima Centauri b: Suarez Mascareno et al. 2025 (A&A); system age 4.85 Gyr (Thevenin et al. 2002).
inline Input proximab() {
    Input p;
    p.name="Proxima Centauri b"; p.distancePc=1.302;
    p.teffK=2900; p.luminositySun=1.51e-3; p.massSun=0.1221; p.radiusSun=0.141; p.ageGyr=4.85;
    xray(p,26.93,"Ribas et al. 2017, A&A 603, A58: Proxima's high-energy output");    // L_X / L_bol 10^-3.83, flares averaged in
    p.flareSlope=0.98; p.flareIntercept=30.6;   // Evryscope with the superflare, bolometric (Howard et al. 2018)
    p.semiMajorAU=0.04848; p.periodDays=11.18465; p.eccentricity=0; p.minimumMassEarth=1.055;
    err(p,"starTemperatureK",100); err(p,"starLuminositySun",0.068e-3,0.071e-3); err(p,"starMassSun",0.0022);
    err(p,"starRadiusSun",0.021); err(p,"ageGyr",0.5); err(p,"semiMajorAU",0.00029); err(p,"minimumMassEarth",0.055);
    return p;
}
// Kepler-442 b: Torres et al. 2015 (ApJ 800, 99). Radius only; age 2.9 (+8.1 -0.2) Gyr.
inline Input kepler442b() {
    Input p;
    p.name="Kepler-442 b"; p.distancePc=366;
    p.teffK=4402; p.luminositySun=0.117; p.massSun=0.609; p.radiusSun=0.598; p.ageGyr=2.9;
    p.semiMajorAU=0.409; p.periodDays=112.3053; p.radiusEarth=1.34;
    err(p,"starTemperatureK",100); err(p,"starLuminositySun",0.0161,0.0242); err(p,"starMassSun",0.026,0.030);
    err(p,"starRadiusSun",0.024,0.023); err(p,"ageGyr",0.2,8.1); err(p,"semiMajorAU",0.060,0.209); err(p,"radiusEarth",0.18,0.11);
    return p;
}
// Kepler-186 f: Torres et al. 2015 (radius), Souto et al. 2017 (star); age ~4 Gyr (Quintana et al. 2014).
inline Input kepler186f() {
    Input p;
    p.name="Kepler-186 f"; p.distancePc=177.6;
    p.teffK=3755; p.luminositySun=0.055; p.massSun=0.544; p.radiusSun=0.523; p.ageGyr=4.0;
    p.semiMajorAU=0.432; p.periodDays=129.9444; p.radiusEarth=1.17;
    // Star: Torres et al. 2015 (log L -1.260 +0.079 -0.050); orbit +0.171 -0.053 AU and radius +-0.08 (Quintana et al. 2014).
    err(p,"starTemperatureK",90); err(p,"starLuminositySun",0.0061,0.0110); err(p,"starMassSun",0.021,0.024);
    err(p,"starRadiusSun",0.021,0.023); err(p,"ageGyr",0.6); err(p,"semiMajorAU",0.053,0.171); err(p,"radiusEarth",0.08);
    return p;
}
// Kepler-452 b: Jenkins et al. 2015 (AJ 150, 56).
inline Input kepler452b() {
    Input p;
    p.name="Kepler-452 b"; p.distancePc=552;
    p.teffK=5757; p.luminositySun=1.2; p.massSun=1.037; p.radiusSun=1.11; p.ageGyr=6.0;
    p.semiMajorAU=1.046; p.periodDays=384.843; p.radiusEarth=1.63;
    err(p,"starTemperatureK",85); err(p,"starMassSun",0.047,0.054); err(p,"starRadiusSun",0.09,0.15); err(p,"ageGyr",2);
    err(p,"semiMajorAU",0.015,0.019); err(p,"radiusEarth",0.20,0.23);
    return p;
}
// TOI-700 d: Gilbert et al. 2023 (ApJL 944, L35); age > 1.5 Gyr (Gilbert et al. 2020), left unknown.
inline Input toi700d() {
    Input p;
    p.name="TOI-700 d"; p.distancePc=31.13;
    p.teffK=3459; p.luminositySun=0.0229; p.massSun=0.415; p.radiusSun=0.42;
    p.semiMajorAU=0.1633; p.periodDays=37.4260; p.eccentricity=0.042; p.radiusEarth=1.073;
    // log L -1.64 +-0.05.
    err(p,"starTemperatureK",65); err(p,"starLuminositySun",0.00251,0.00282); err(p,"starMassSun",0.020,0.021);
    err(p,"starRadiusSun",0.015,0.017); err(p,"semiMajorAU",0.0027); err(p,"eccentricity",0.030,0.045); err(p,"radiusEarth",0.054,0.059);
    return p;
}
// LHS 1140 b: Cadieux et al. 2024 (ApJL 960, L3); age > 5 Gyr.
inline Input lhs1140b() {
    Input p;
    p.name="LHS 1140 b"; p.distancePc=14.96;
    p.teffK=3096; p.luminositySun=0.00398; p.massSun=0.1844; p.radiusSun=0.2159; p.ageGyr=5;
    xray(p,26.13,"Foster et al. 2022: XMM X-ray of LHS 1140");    // 1.34e26 erg/s
    p.semiMajorAU=0.0946; p.periodDays=24.73723; p.eccentricity=0; p.massEarth=5.60; p.radiusEarth=1.730;
    // Age is a lower limit: held, not sampled.
    err(p,"starTemperatureK",48); err(p,"starMassSun",0.0045); err(p,"starRadiusSun",0.0030);
    err(p,"semiMajorAU",0.0017); err(p,"massEarth",0.19); err(p,"radiusEarth",0.025);
    return p;
}
// Teegarden's Star b: Dreizler et al. 2024 (A&A 684, A117); age ~8 Gyr.
inline Input teegardenb() {
    Input p;
    p.name="Teegarden's Star b"; p.distancePc=3.831;
    p.teffK=2904; p.luminositySun=7.3e-4; p.massSun=0.097; p.radiusSun=0.107; p.ageGyr=8;
    xray(p,25.62,"Fuhrmeister et al. 2024: Chandra and XMM X-ray of Teegarden's Star");    // quiescent 3.6-4.2e25 erg/s
    p.semiMajorAU=0.0259; p.periodDays=4.906; p.minimumMassEarth=1.16;
    // Dreizler et al. 2024 errors (their Teff 3034 +-45 K; the 2904 K kept here is Schweitzer et al. 2019).
    err(p,"starTemperatureK",45); err(p,"starMassSun",0.010); err(p,"starRadiusSun",0.012);
    err(p,"semiMajorAU",0.0009,0.0008); err(p,"minimumMassEarth",0.11,0.12);
    return p;
}
// K2-18 b: Benneke et al. 2019, Cloutier et al. 2019 (mass 8.63, radius 2.61).
inline Input k218b() {
    Input p;
    p.name="K2-18 b"; p.distancePc=38.03;
    p.teffK=3457; p.luminositySun=0.0253; p.massSun=0.4951; p.radiusSun=0.4445;
    // Age from the star's rotation and activity (Guinan & Engle 2019, 2.4 +- 0.6 Gyr);
    // Sairam & Madhusudhan 2025 give 2.9-3.1 Gyr, inside its error.
    p.ageGyr=2.4; p.cites["ageGyr"]="Guinan & Engle 2019, RNAAS 3, 189: age and X-UV of K2-18";
    xray(p,26.85,"Rukdee et al. 2026, A&A 707, A219: XMM X-ray of K2-18 (MOS1, 0.2-2 keV)");
    p.semiMajorAU=0.1591; p.periodDays=32.940; p.massEarth=8.63; p.radiusEarth=2.61;
    // HARPS + CARMENES radial velocities (Sarkis et al. 2018): 0.20 +- 0.08.
    p.eccentricity=0.20; p.cites["eccentricity"]="Sarkis et al. 2018, AJ 155, 257: CARMENES and HARPS orbit of K2-18 b";
    // Benneke et al. 2019 errors (log L -1.60 +0.03 -0.04).
    err(p,"starTemperatureK",39); err(p,"starLuminositySun",0.00222,0.00177); err(p,"starMassSun",0.0043);
    err(p,"starRadiusSun",0.0148); err(p,"semiMajorAU",0.00047,0.00046); err(p,"massEarth",1.35); err(p,"radiusEarth",0.087);
    err(p,"ageGyr",0.6); err(p,"eccentricity",0.08);
    return p;
}
} // namespace catalog

inline constexpr std::array<Entry,15> entries{{
    {"earth","Earth","NASA Earth fact sheet",catalog::earth},
    {"mars","Mars","NASA Mars fact sheet",catalog::mars},
    {"venus","Venus","NASA Venus fact sheet",catalog::venus},
    {"trappist-1d","TRAPPIST-1 d","Agol et al. 2021",catalog::trappist1d},
    {"trappist-1e","TRAPPIST-1 e","Agol et al. 2021",catalog::trappist1e},
    {"trappist-1f","TRAPPIST-1 f","Agol et al. 2021",catalog::trappist1f},
    {"trappist-1g","TRAPPIST-1 g","Agol et al. 2021",catalog::trappist1g},
    {"proxima-b","Proxima Centauri b","Suarez Mascareno et al. 2025",catalog::proximab},
    {"kepler-442b","Kepler-442 b","Torres et al. 2015",catalog::kepler442b},
    {"kepler-186f","Kepler-186 f","Torres et al. 2015; Souto et al. 2017",catalog::kepler186f},
    {"kepler-452b","Kepler-452 b","Jenkins et al. 2015",catalog::kepler452b},
    {"toi-700d","TOI-700 d","Gilbert et al. 2023",catalog::toi700d},
    {"lhs-1140b","LHS 1140 b","Cadieux et al. 2024",catalog::lhs1140b},
    {"teegarden-b","Teegarden's Star b","Dreizler et al. 2024",catalog::teegardenb},
    {"k2-18b","K2-18 b","Benneke et al. 2019; Cloutier et al. 2019",catalog::k218b},
}};

inline const Entry* find(std::string_view id) {
    for (const auto& e : entries) if (id==e.id) return &e;
    return nullptr;
}
} // namespace aiverse::genesis::exoplanet
