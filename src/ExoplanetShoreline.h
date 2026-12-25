#pragma once
// The bodies whose air we know, for calibrating and checking the cosmic
// shoreline of Exoplanet.h (r = scale (v_esc / v_earth)^exponent / XUV dose).
//
//   thin   bare or nearly bare rock: JWST / Spitzer dayside emission close to a
//          bare rock (Weiner Mansfield et al. 2026 compilation, "R" ~ 1), plus
//          Mercury, the Moon and Mars (6 mbar)
//   thick  a lasting atmosphere: Earth, Venus, and the two hot rocky planets
//          whose emission needs a volatile atmosphere, 55 Cnc e (Hu et al. 2024)
//          and TOI-561 b (Teske et al. 2025); both are magma-ocean worlds,
//          whose melt shelters their air from escape (`lava`; Exoplanet.h)
//
// Hosts with measured X-ray carry it (`xray`): TRAPPIST-1 Wheatley et al. 2017,
// LHS 3844 Diamond-Lowe et al. 2021 (upper limit), GJ 1132 Morales-Calderon et
// al. 2024, GJ 486 and LTT 1445 A Diamond-Lowe et al. 2024 (mean of two epochs
// in log), GJ 367 Poppenhaeger et al. 2024, LHS 1140 Foster et al. 2022,
// 55 Cnc Sanz-Forcada et al. 2011. It sets today's XUV, not the lifetime dose.
//
// A body counts as thick in the model when its derived surface pressure is at
// least 0.1 bar, about what the JWST eclipses rule out. Titan is left out: its
// nitrogen came from ices, not from an Earth-like inventory per mass.
#include "Exoplanet.h"
#include "ExoplanetCatalog.h"
#include <atomic>
#include <cmath>
#include <thread>
#include <string>
#include <vector>

namespace aiverse::genesis::exoplanet::shoreline {

inline constexpr double thickPa=1e4;

// What we know of each body's air: its surface pressure lies in lo..hi Pa.
struct Body {
    std::string name;
    Input input;
    double lo=0, hi=thickPa;
    bool lava=false;
    const char* ref="";
    bool thick() const { return lo>=thickPa; }
};
inline constexpr double bare=thickPa, open=1e12;

namespace detail {
// NASA Exoplanet Archive parameter sets (age NaN: unknown, the model assumes 4.57 Gyr).
inline Input rocky(const char* name,double teff,double logL,double mstar,double rstar,double age,
                   double a,double days,double mass,double radius) {
    Input p;
    p.name=name; p.teffK=teff; p.luminositySun=std::pow(10.0,logL); p.massSun=mstar; p.radiusSun=rstar;
    p.ageGyr=age; p.semiMajorAU=a; p.periodDays=days; p.massEarth=mass; p.radiusEarth=radius;
    return p;
}
inline Input solar(const char* name,double a,double mass,double radius,double hours) {
    Input p=catalog::sun({});
    p.name=name; p.semiMajorAU=a; p.massEarth=mass; p.radiusEarth=radius; p.rotationHours=hours;
    return p;
}
// The host's measured X-ray luminosity (log10 erg/s), or an upper limit.
inline Input xray(Input p,double logLx,bool limit=false) { p.logXrayErgS=logLx; p.xrayLimit=limit; return p; }
// Everything measured about the surface removed: the model derives the air.
inline Input derived(Input p) {
    p.pressurePa=p.carbonDioxidePpm=p.hydrogenPpm=p.oxygenPpm=p.temperatureC=p.bondAlbedo=p.oceanPermille=unknown;
    return p;
}
}

inline const std::vector<Body>& bodies() {
    using detail::rocky;
    using detail::xray;
    static const std::vector<Body> v={
        {"TRAPPIST-1 b",xray(rocky("TRAPPIST-1 b",2566,-3.26,0.0898,0.1192,7.6,0.01154,1.510826,1.374,1.116),26.80),0,bare,false,"Greene et al. 2023; Ducrot et al. 2025; Gillon et al. 2025"},
        {"TRAPPIST-1 c",xray(rocky("TRAPPIST-1 c",2566,-3.26,0.0898,0.1192,7.6,0.01580,2.421937,1.308,1.097),26.80),0,bare,false,"Zieba et al. 2023; Gillon et al. 2025"},
        {"LHS 3844 b",xray(rocky("LHS 3844 b",3080,-2.57,0.151,0.189,7.8,0.00624,0.4629297,2.37,1.286),26.46,true),0,bare,false,"Kreidberg et al. 2019"},
        {"GJ 1132 b",xray(rocky("GJ 1132 b",3270,-2.36,0.181,0.207,unknown,0.0153,1.62893,1.62,1.16),26.00),0,bare,false,"Xue et al. 2024"},
        {"GJ 486 b",xray(rocky("GJ 486 b",3317,-1.939,0.312,0.3243,unknown,0.01714,1.46712127,2.77,1.289),25.98),0,bare,false,"Weiner Mansfield et al. 2024"},
        {"LTT 1445 A b",xray(rocky("LTT 1445 A b",3340,-2.046,0.257,0.265,unknown,0.03813,5.3587657,2.87,1.305),26.02),0,bare,false,"Wachiraphan et al. 2025"},
        {"GJ 367 b",xray(rocky("GJ 367 b",3522,-1.54,0.455,0.458,unknown,0.00709,0.3219225,0.633,0.699),26.70),0,bare,false,"Zhang et al. 2024"},
        {"LHS 1140 c",xray(rocky("LHS 1140 c",3096,-2.4,0.1844,0.2159,unknown,0.0270,3.77794,1.91,1.272),26.13),0,bare,false,"Fortune et al. 2025"},
        {"GJ 1252 b",rocky("GJ 1252 b",3458,-1.71,0.381,0.391,3.9,0.00915,0.518235,1.54,1.19),0,bare,false,"Crossfield et al. 2022"},
        {"GJ 3929 b",rocky("GJ 3929 b",3384,-1.96,0.313,0.32,7.1,0.0252,2.616235,1.75,1.09),0,bare,false,"Xue et al. 2025"},
        {"LTT 3780 b",rocky("LTT 3780 b",3358,-1.78,0.363,0.375,3.1,0.01195,0.7683793,2.34,1.31),0,bare,false,"Allen et al. 2025"},
        {"TOI-1468 b",rocky("TOI-1468 b",3376,-1.792,0.3527,0.3714,unknown,0.02107,1.8805201,3.04,1.401),0,bare,false,"Meier Valdes et al. 2025"},
        {"TOI-1685 b",rocky("TOI-1685 b",3470,-1.515,0.466,0.462,1.4,0.01164,0.66913923,3.07,1.421),0,bare,false,"Luque et al. 2025"},
        {"Mercury",detail::solar("Mercury",0.3871,0.0553,0.383,1407.6),0,1e3,false,"NASA fact sheet"},
        {"Moon",detail::solar("Moon",1.0,0.0123,0.273,655.7),0,1e3,false,"NASA fact sheet"},
        {"Mars",detail::derived(catalog::mars()),1e2,1e4,false,"610 Pa (NASA fact sheet)"},
        {"Earth",detail::derived(catalog::earth()),3e4,3e5,false,"NASA fact sheet; 1 atm by construction (the kept share is normalised to Earth)"},
        {"Venus",detail::derived(catalog::venus()),1e6,1e8,false,"9.2 MPa (NASA fact sheet)"},
        // 55 Cnc e: star Moutou et al. 2026 (L from R and T), planet Bourrier et al. 2018 radius, Hu et al. 2024 mass.
        {"55 Cnc e",xray(rocky("55 Cnc e",5198,std::log10(0.98*0.98*std::pow(5198.0/5772,4)),1.015,0.98,10,0.0160,0.736546,8.8,1.875),26.65),thickPa,open,true,"Hu et al. 2024"},
        // TOI-561 b: Piotto et al. 2024 planet, MacDougall et al. 2023 star (age 16 Gyr, capped at 11).
        {"TOI-561 b",rocky("TOI-561 b",5342,-0.268,0.806,0.843,11,0.01064,0.4465697,2.02,1.397),thickPa,open,true,"Teske et al. 2025"}};
    return v;
}

inline double pressure(Input in,double scale,double exponent) {
    in.shorelineScale=scale; in.shorelineExponent=exponent;
    return value(derive(in),"pressurePa");
}
inline bool thickIn(double pa) { return pa>=thickPa; }
inline double keep(double r) { const double r4=r*r*r*r; return r4/(1+r4); }

// Each body's derived pressure as a function of the kept share alone (log grid
// 1e-10..1); the shoreline only sets that share, so any (scale, exponent) is
// then an interpolation instead of a new climate solve.
// Each body's derived pressure as a function of the kept share alone (log grid
// 1e-10..1), for each saturation exponent of the grid (it also sets the water
// lost, which shapes the climate); the shoreline only sets the share, so any
// (scale, exponent) is then an interpolation instead of a new climate solve.
// xuvAt: the XUV dose per saturation exponent; shield: 1 + meltShield on a
// global magma ocean.
struct Curve { double vesc=0, shield=1; std::vector<double> xuvAt, logKept; std::vector<std::vector<double>> logPa; };
inline constexpr int keptSteps=40;
inline void curveRow(Curve& c,const Input& in,size_t l,double sat) {
    Input x=in;
    x.saturationExponent=sat;
    c.xuvAt[l]=value(derive(x),"xuvTotalEarth");
    for (int i=0;i<=keptSteps;++i) {
        x.keptShare=std::pow(10.0,c.logKept[i]);
        c.logPa[l][i]=std::log10(std::max(value(derive(x),"pressurePa"),1e-12));
    }
}
inline Curve curve(const Input& in,const std::vector<double>& sats) {
    Curve c;
    const Planet p=derive(in);
    c.vesc=value(p,"escapeKmS");
    if (value(p,"magmaOcean")>0) c.shield=1+in.meltShield;
    for (int i=0;i<=keptSteps;++i) c.logKept.push_back(-10+0.25*i);
    c.xuvAt.assign(sats.size(),0);
    c.logPa.assign(sats.size(),std::vector<double>(keptSteps+1,0));
    return c;
}
inline double pressureAt(const Curve& c,double scale,double exponent,size_t l) {
    const double kept=keep(c.shield*scale*std::pow(c.vesc/11.186,exponent)/c.xuvAt[l])/keep(scale);
    const double lk=std::log10(std::max(kept,1e-300));
    const auto& pa=c.logPa[l];
    if (lk<=c.logKept.front()) return std::pow(10.0,pa.front());
    if (lk>=c.logKept.back()) return std::pow(10.0,pa.back());
    const size_t i=size_t((lk-c.logKept.front())/0.25);
    const double f=(lk-c.logKept[i])/0.25;
    return std::pow(10.0,pa[i]+f*(pa[std::min(i+1,pa.size()-1)]-pa[i]));
}

// The calibration grid: log-spaced scale x velocity exponent x saturation exponent.
struct Grid {
    std::vector<double> scales, exponents, sats;
    std::vector<Curve> curves;
    double pa(size_t i,size_t j,size_t l,size_t k) const { return pressureAt(curves[k],scales[i],exponents[j],l); }
};
// The climate solves run on all cores (each body and saturation exponent alone).
inline Grid evaluate(const std::vector<Body>& b,bool fitSaturation=true) {
    Grid g;
    for (int i=0;i<=80;++i) g.scales.push_back(0.1*std::pow(1e4,i/80.0));
    for (int j=0;j<=40;++j) g.exponents.push_back(1+0.25*j);
    if (fitSaturation) for (int l=0;l<=16;++l) g.sats.push_back(1+0.25*l);
    else g.sats.push_back(2);
    for (const auto& x : b) g.curves.push_back(curve(x.input,g.sats));
    const size_t jobs=b.size()*g.sats.size();
    std::atomic<size_t> next{0};
    auto work=[&] { for (size_t n; (n=next++)<jobs;) curveRow(g.curves[n/g.sats.size()],b[n/g.sats.size()].input,n%g.sats.size(),g.sats[n%g.sats.size()]); };
    std::vector<std::thread> pool;
    for (unsigned t=0;t<std::max(1u,std::thread::hardware_concurrency());++t) pool.emplace_back(work);
    for (auto& t : pool) t.join();
    return g;
}
// Bodies outside their band, then how many decades outside (smaller is
// better); `skip` is held out, lava worlds only if allowed.
// Among the fits with the fewest bodies outside, the one whose bodies inside
// sit farthest (in decades) from the edges of their bands: the most robust
// line, not one that grazes a planet (max-margin, as a support vector machine).
struct Fit { size_t i=0, j=0, l=0; int wrong=1<<30; double margin=0, room=-1e300; };
inline Fit score(const Grid& g,const std::vector<Body>& b,size_t i,size_t j,size_t l,int skip,bool withLava) {
    Fit f{i,j,l,0,0,1e300};
    for (size_t k=0;k<b.size();++k) {
        if (int(k)==skip || (b[k].lava && !withLava)) continue;
        const double pa=std::max(g.pa(i,j,l,k),1e-12), x=std::log10(pa);
        if (pa<b[k].lo) { ++f.wrong; f.margin+=std::log10(b[k].lo/pa); }
        else if (pa>b[k].hi) { ++f.wrong; f.margin+=std::log10(pa/b[k].hi); }
        else {
            double room=1e300;
            if (b[k].lo>0) room=std::min(room,x-std::log10(b[k].lo));
            if (b[k].hi<open) room=std::min(room,std::log10(b[k].hi)-x);
            f.room=std::min(f.room,room);
        }
    }
    return f;
}
inline bool better(const Fit& a,const Fit& b) {
    if (a.wrong!=b.wrong) return a.wrong<b.wrong;
    if (a.margin!=b.margin) return a.margin<b.margin;
    return a.room>b.room;
}
inline Fit best(const Grid& g,const std::vector<Body>& b,int skip,bool withLava) {
    Fit f;
    for (size_t i=0;i<g.scales.size();++i)
        for (size_t j=0;j<g.exponents.size();++j)
            for (size_t l=0;l<g.sats.size();++l) {
                const Fit x=score(g,b,i,j,l,skip,withLava);
                if (better(x,f)) f=x;
            }
    return f;
}
inline bool inside(const Body& b,double pa) { return pa>=b.lo && pa<=b.hi; }
}
