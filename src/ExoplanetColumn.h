#pragma once
// A one-dimensional radiative-convective column for Exoplanet.h: the outgoing
// longwave radiation (OLR) of a planet with a given surface temperature, air
// and water, and the shortwave albedo of its air (14 RRTMG-SW bands) under its own star.
//
//   profile   dry adiabat with the water-vapour (moist) lapse rate where the
//             air is wet; where vapour would be half the air or more the
//             temperature follows the saturation curve (steam atmosphere,
//             Kasting 1988; Goldblatt et al. 2013); stratosphere isothermal
//             at the skin temperature (ASR / sigma / 2)^1/4
//   humidity  relative humidity 0.77 (p/ps)^0.25 (Manabe & Wetherald 1967)
//   gases     H2O and CO2 lines as correlated-k tables made from HITRAN 2016
//             line by line (ExoplanetOpacity.h, tools/validation/ck_tables.py):
//             19 bands (8 across the 15 um CO2 band) x 7 g-points on a grid
//             of pressure and temperature;
//             H2O self broadening as an effective pressure p + 4 e; MT_CKD 3.2
//             water self and foreign continuum; HITRAN CO2-CO2 collision-induced
//             absorption (Karman et al. 2019); CO2 lines broadened by N2 (Lorentz
//             cut at 25 cm-1, as PyRADS) and by CO2 itself (HITRAN gamma_self,
//             sub-Lorentzian far wings to 500 cm-1, Perrin & Hartmann 1989)
//             mixed in proportion to the CO2 share;
//             N2-N2, N2-H2, H2-H2, CO2-H2, CO2-CH4 and N2-CH4 collision-induced
//             absorption from HITRAN (ExoplanetPairs.h) in sub-bands at most
//             50 cm-1 wide with their own Planck source, the lines' g-points
//             the same in each (random overlap); the background gas is N2;
//             CH4 condensing where the air is cold (cold trap at the surface's
//             relative humidity); CH4 lines (scaled to its AR6 forcing) as a grey
//             equivalent extinction in its 7.7 and 3.3 um bands
//   clouds    optionally Venus's sulfuric-acid deck (ExoplanetCloud.h) as a
//             grey absorber per band, with a radiative-equilibrium temperature
//             floor inside it (profile() below); water vapour of a dry air
//   transfer  two-stream, no scattering, diffusivity 1.66
//
// Nothing here is tuned to Earth's climate. The tables come from the lines;
// the column is checked against the line-by-line emission of the same profiles
// (tests/ExoplanetValidation.cpp, docs/validation.md): clear-sky Earth ~276 W/m2
// at 288 K (CERES clear-sky 268 for the real, uneven planet), ~2.2 W/m2 per K
// near 290 K (Koll & Cronin 2018). Clouds are added in Exoplanet.h from CERES.
// The runaway greenhouse is not taken from this column (its emission plateau
// needs a saturated column and 3D subsaturation): Exoplanet.h uses the
// Kopparapu et al. (2013) flux edge.
//
// Doubles with dmath exp/log/pow only, so every platform gives the same bits.
#include "DetMath.h"
#include "ExoplanetCloud.h"
#include "ExoplanetOpacity.h"
#include "ExoplanetPairs.h"
#include "ExoplanetShortwave.h"
#include "ExoplanetStar.h"
#include <algorithm>
#include <array>

namespace aiverse::genesis::exoplanet::column {
namespace detail {
inline constexpr double sigma=5.670374419e-8, h=6.62607015e-34, c=2.99792458e8, kB=1.380649e-23;
inline constexpr double latent=2.5e6, rv=461.5, eps=18.015/28.96, rgas=8.314462618;
inline constexpr int layers=40, quad=16;
inline constexpr int bands=opacity::bands, gpts=opacity::gpts;
inline const double* lo=opacity::edges;
inline const double* hi=opacity::edges+1;
// CH4 (no line tables here): per band, a 4-term distribution, scaled so that
// 0.72 -> 1.87 ppm gives the AR6 forcing of 0.54 W/m2 (the one gas calibrated).
inline constexpr double kCh4[bands]={0,0,0,0,0,0,0,0,0,0,0,0,0,0,35.2,0,0,0,8.8};
inline constexpr double sub[4]={0.01,0.1,1,10};
inline constexpr double nCh4=0.8, selfBroadening=4, co2SelfBroadening=0.3;

// Bilinear interpolation of a log table in log p and T (clamped to the grid).
struct Cell { int i=0, j=0; double fx=0, fy=0; };
inline Cell cell(double p,double T) {
    using namespace opacity;
    Cell c;
    const double x=std::clamp(dmath::log(std::max(p,1e-6)),logP[0],logP[np-1]);
    while (c.i<np-2 && x>logP[c.i+1]) ++c.i;
    c.fx=(x-logP[c.i])/(logP[c.i+1]-logP[c.i]);
    const double y=std::clamp(T,temps[0],temps[nt-1]);
    while (c.j<nt-2 && y>temps[c.j+1]) ++c.j;
    c.fy=(y-temps[c.j])/(temps[c.j+1]-temps[c.j]);
    return c;
}
inline double look(const double (&t)[opacity::np][opacity::nt][opacity::bands][opacity::gpts],const Cell& c,int b,int g) {
    return dmath::exp((1-c.fx)*(1-c.fy)*t[c.i][c.j][b][g]+c.fx*(1-c.fy)*t[c.i+1][c.j][b][g]+
                      (1-c.fx)*c.fy*t[c.i][c.j+1][b][g]+c.fx*c.fy*t[c.i+1][c.j+1][b][g]);
}
inline double inT(const double (&t)[opacity::nt][opacity::bands],const Cell& c,int b) {
    return (1-c.fy)*t[c.j][b]+c.fy*t[c.j+1][b];
}

// Linear interpolation of the pair tables in temperature (clamped to 40-700 K).
struct PairCell { int j=0; double f=0; };
inline PairCell pairCell(double T) {
    PairCell c;
    const double y=std::clamp(T,pairs::temps[0],pairs::temps[pairs::nt-1]);
    while (c.j<pairs::nt-2 && y>pairs::temps[c.j+1]) ++c.j;
    c.f=(y-pairs::temps[c.j])/(pairs::temps[c.j+1]-pairs::temps[c.j]);
    return c;
}
inline double pairK(int pair,const PairCell& c,int s) {
    return (1-c.f)*pairs::k[pair][c.j][s]+c.f*pairs::k[pair][c.j+1][s];
}

inline double es(double T) {        // saturation vapour pressure over liquid, Pa
    return 611*dmath::exp(latent/rv*(1/273.16-1/std::min(T,647.0)));
}
// Methane: over its liquid above the triple point (90.69 K, 11.696 kPa) and over
// its ice below, Clausius-Clapeyron with 8.19 and 9.13 kJ/mol (CRC Handbook).
inline double esMethane(double T) {
    const double x=1/90.69-1/std::max(T,20.0);
    return 11696*dmath::exp((T>=90.69 ? 8190 : 9130)/8.314462618*x);
}
// Frost point of CO2 at partial pressure p: Clausius-Clapeyron from the triple
// point (216.58 K, 518 kPa) with 26.1 kJ/mol (sublimation; 194.7 K at 1 atm).
inline double frostCo2(double p) {
    return 1/(1/216.58-dmath::log(std::max(p,1e-6)/5.18e5)*8.314462618/26100);
}
inline double frostCo2Pa(double T) {      // the most CO2 the air holds over a ground at T
    return 5.18e5*dmath::exp(std::min(26100/8.314462618*(1/216.58-1/std::max(T,20.0)),50.0));
}
inline double tsat(double p) {      // the inverse of es
    return 1/(1/273.16-dmath::log(std::max(std::min(p,2.2e7),1e-3)/611)*rv/latent);
}
// pi * integral of the Planck radiance over a band in wavenumber (cm^-1), W/m2.
inline double planckBand(double T,int b) {
    const double dk=(hi[b]-lo[b])/quad;
    double s=0;
    for (int i=0;i<quad;++i) {
        const double k=(lo[b]+(i+0.5)*dk)*100, x=h*c*k/(kB*T);
        if (x>700) continue;
        s+=2*h*c*c*k*k*k/(dmath::exp(x)-1);
    }
    return 3.14159265358979323846*s*dk*100;
}
// The same over a pair sub-band (8 points).
inline double planckSub(double T,int sub) {
    const double a=pairs::lo[sub], dk=(pairs::hi[sub]-a)/8;
    double s=0;
    for (int i=0;i<8;++i) {
        const double k=(a+(i+0.5)*dk)*100, x=h*c*k/(kB*T);
        if (x>700) continue;
        s+=2*h*c*c*k*k*k/(dmath::exp(x)-1);
    }
    return 3.14159265358979323846*s*dk*100;
}
}

// The air of one column. Pressures in Pa; wet = 0..1 scales the humidity
// (1 = an ocean planet, 0 = dry).
struct Air {
    double surfaceK=288, backgroundPa=101325, co2Pa=28, ch4Pa=0, g=9.81, wet=1;
    double h2Pa=0;        // hydrogen; backgroundPa is the rest of the air, taken as N2
    bool pairs=true;      // collision-induced absorption of N2/H2/CO2-H2/CO2-CH4 (off: the PyRADS reference)
    bool co2Self=true;    // CO2 lines broadened by CO2 with far wings in proportion to its share (off: the PyRADS reference)
    double acidDeck=0;    // sulfuric-acid cloud deck, 1 = Venus's (ExoplanetCloud.h)
    double vapourPpm=0;   // water vapour of a dry air (wet = 0), well mixed (Venus ~30)
};

struct Result {
    double olr=0;         // W/m2
    double tau=0;         // broadband optical depth sigma Ts^4 / OLR - 1, for heat transport
    std::array<double,detail::bands> band{};   // the OLR per opacity band, W/m2 (ExoplanetWater.h: an eclipse filter)
};

// The column's temperature and vapour profile: levels from the surface up,
// and per layer its mean pressure and temperature, vapour pressure and the
// masses of vapour, CO2 and CH4 above a square metre (kg/m2).
// xc, xm, xh, xn: CO2, CH4, H2 and N2 shares of the layer's air with its vapour.
struct Layer { double pm=0, tm=0, ev=0, dm=0, uv=0, uc=0, um=0, xc=0, xm=0, xh=0, xn=0; };
struct Profile {
    std::array<double,detail::layers+1> lev{}, T{};
    std::array<Layer,detail::layers> layer{};
    double md=28.96;
};
// Relative humidity at the surface under a sea (Manabe & Wetherald 1967).
inline constexpr double seaHumidity=0.77;
// The vapour is half the air or more from the ground up: profile() then follows
// the saturation curve all the way, and the OLR falls to the steam limit.
inline bool steam(const Air& a) {
    if (a.wet<=0) return false;
    const double e=detail::es(a.surfaceK), dry=std::max(a.backgroundPa+a.co2Pa+a.ch4Pa+a.h2Pa,1e-3);
    return e>=0.5*(dry+std::min(seaHumidity*a.wet*e,2.2e7));
}
inline Profile profile(const Air& a,double skinK) {
    using namespace detail;
    Profile out;
    auto& lev=out.lev;
    auto& T=out.T;
    const double ts=a.surfaceK, dry=std::max(a.backgroundPa+a.co2Pa+a.ch4Pa+a.h2Pa,1e-3);
    const double xc=a.co2Pa/dry, xm=a.ch4Pa/dry, xh=a.h2Pa/dry;
    const double md=28.96*(1-xc-xm-xh)+44.01*xc+16.04*xm+2.016*xh;
    out.md=md;
    // Heat capacity per mole: N2-like 29.1; CO2 1000 (T/460)^0.35 J/kg/K
    // (Lebonnois et al. 2010, within 1 % of Venus's VIRA above 200 K), so that
    // a hot, deep CO2 adiabat is not too steep.
    auto cpAt=[&](double t) { return 1000*(29.1*(1-xc)+44.01*dmath::pow(std::max(t,100.0)/460,0.35)*xc)/md; };
    const double rd=rgas*1000/md;
    const double rh0=seaHumidity*a.wet;
    const double ps=dry+(a.wet>0 ? std::min(rh0*es(ts),2.2e7) : 0);
    const double top=std::min(ps*1e-4,10.0);
    const double step=dmath::log(top/ps)/layers;
    for (int i=0;i<=layers;++i) lev[i]=ps*dmath::exp(step*i);
    T[0]=ts;
    for (int i=0;i<layers;++i) {
        const double p=lev[i], t=T[i], xs=es(t)/p;
        if (a.wet>0 && xs>=0.5) T[i+1]=tsat(lev[i+1]);
        else {
            const double q=a.wet>0 ? eps*xs/(1-xs) : 0, cp=cpAt(t);
            const double lapse=(rd/cp)*(1+latent*q/(rd*t))/(1+latent*latent*q*eps/(cp*rd*t*t));
            T[i+1]=t*dmath::exp(lapse*step);
        }
        // In an air that is mostly CO2 (half or more, like the steam rule above),
        // CO2 condenses where the adiabat would cool below its frost point and the
        // air follows the saturation curve (Kasting 1991; Kopparapu et al. 2013).
        // A trace of CO2 would just snow out without warming the air.
        if (xc>=0.5) T[i+1]=std::max(T[i+1],frostCo2(lev[i+1]*xc));
    }
    // Above the convective air the temperature is at least the skin. Inside an
    // acid deck, which carries most of the longwave opacity there and absorbs
    // the sunlight, it is at least the grey radiative equilibrium with the
    // sunlight absorbed inside the air (Robinson & Catling 2012, eq. 18, one
    // shortwave channel): T^4 = skin^4 [1 + D/k + (k/D - D/k) exp(-k tau)],
    // tau the deck's Rosseland-mean longwave optical depth above the level,
    // D = 3/2. k puts half of the absorbed sunlight above 63 km (0.135 bar),
    // as on Venus (Haus et al. 2016).
    std::array<double,bands> dB{};
    auto deckTau=[&](double lnp) {
        double share[cloud::modes], inv=0;
        for (int m=0;m<cloud::modes;++m) share[m]=cloud::shareAbove(m,lnp);
        for (int b=0;b<bands;++b) {
            double t=0;
            for (int m=0;m<cloud::modes;++m) t+=cloud::tau[m][b]*share[m];
            inv+=dB[b]/std::max(a.acidDeck*t,1e-9);
        }
        return 1/inv;
    };
    double k=1;
    if (a.acidDeck>0) {
        const double te=skinK*dmath::pow(2.0,0.25);
        double all=0;
        for (int b=0;b<bands;++b) { dB[b]=planckBand(te*1.01,b)-planckBand(te*0.99,b); all+=dB[b]; }
        for (auto& w : dB) w/=all;
        k=0.69314718055994531/std::max(deckTau(dmath::log(cloud::halfSunPa)),1e-6);
    }
    constexpr double D=1.5;
    for (int i=0;i<=layers;++i) {
        double floor=skinK;
        if (a.acidDeck>0) {
            const double tau=deckTau(dmath::log(lev[i]));
            floor=skinK*dmath::pow(1+D/k+(k/D-D/k)*dmath::exp(-k*tau),0.25);
        }
        T[i]=std::max(T[i],floor);
    }
    const double rhMethane=xm>0 ? std::min(1.0,xm*ps/esMethane(ts)) : 0;
    double xmTrap=xm;
    for (int i=0;i<layers;++i) {
        auto& L=out.layer[i];
        const double p1=lev[i], p2=lev[i+1];
        L.pm=std::sqrt(p1*p2); L.tm=0.5*(T[i]+T[i+1]);
        L.dm=(p1-p2)/a.g;
        if (a.wet<=0 && a.vapourPpm>0) L.ev=a.vapourPpm*1e-6*L.pm;
        if (a.wet>0) {
            const double e=es(L.tm);
            const double rh=e/L.pm<0.5 ? rh0*std::min(1.0,std::sqrt(std::sqrt(L.pm/ps))) : 1.0;
            L.ev=std::min(rh*e,L.pm);
        }
        // Methane condenses where the air is cold (Titan): its share keeps the
        // surface's relative humidity up to the cold trap and stays there above
        // (Huygens: 5.7 % at the ground, 1.5 % above the tropopause; Niemann et al. 2010).
        const double xmL=std::min(xm,xmTrap=std::min(xmTrap,rhMethane*esMethane(L.tm)/L.pm));
        const double xv=L.ev/L.pm, mv=xv*18.015/(xv*18.015+(1-xv)*md);
        L.uv=L.dm*mv; L.uc=L.dm*(1-mv)*xc*44.01/md; L.um=L.dm*(1-mv)*xmL*16.04/md;
        L.xc=(1-xv)*xc; L.xm=(1-xv)*xmL; L.xh=(1-xv)*xh; L.xn=(1-xv)*(1-xc-xmL-xh);
    }
    return out;
}

inline Result olr(const Air& a,double skinK) {
    using namespace detail;
    const Profile pr=profile(a,skinK);
    const double ts=a.surfaceK;
    // Collision-induced absorption of the pairs per layer and sub-band. A band
    // whose pairs stay optically thin over the whole column takes their mean
    // as a grey term; otherwise each sub-band carries its own Planck source
    // and every line g-point meets every sub-band (random overlap).
    constexpr int subs=pairs::subs;
    std::array<std::array<double,subs>,layers> cia{};
    std::array<double,bands> column{};
    for (int i=0;i<layers && a.pairs;++i) {
        const Layer& L=pr.layer[i];
        const double n=L.pm/(kB*L.tm)*1e-6, dz=L.dm*rgas*1000/pr.md*L.tm/L.pm*100;
        const double nn=n*L.xn, nh=n*L.xh, nc=n*L.xc, nm=n*L.xm;
        const double w[pairs::count]={nn*nn*dz,nn*nh*dz,nh*nh*dz,nc*nh*dz,nc*nm*dz,nn*nm*dz};
        const PairCell c=pairCell(L.tm);
        for (int b=0;b<bands;++b)
            for (int s=pairs::first[b];s<pairs::first[b+1];++s) {
                double t=0;
                for (int q=0;q<pairs::count;++q) if (w[q]>0) t+=w[q]*pairK(q,c,s);
                cia[i][s]=t;
                column[b]+=t*(pairs::hi[s]-pairs::lo[s])/(hi[b]-lo[b]);
            }
    }
    std::array<bool,bands> split{};
    for (int b=0;b<bands;++b) split[b]=column[b]>1e-3 && pairs::first[b+1]-pairs::first[b]>1;
    // up[b][g] for unsplit bands, subUp[s][g] for the sub-bands of split ones.
    std::array<std::array<double,gpts>,bands> up{};
    std::array<std::array<double,gpts>,subs> subUp{};
    for (int b=0;b<bands;++b) {
        up[b].fill(planckBand(ts,b));
        if (split[b]) for (int s=pairs::first[b];s<pairs::first[b+1];++s) subUp[s].fill(planckSub(ts,s));
    }
    for (int i=0;i<layers;++i) {
        const Layer& L=pr.layer[i];
        const double pco2=L.pm*L.xc;
        const Cell wet=cell(L.pm+selfBroadening*L.ev,L.tm), dry=cell(L.pm,L.tm), carbon=cell(L.pm+co2SelfBroadening*pco2,L.tm);
        const double fc=296/L.tm/1.013e5;
        // CO2's own share of the air without vapour broadens its lines (the
        // broadening is linear in the partners' shares).
        const double shareC=L.xc+L.xm+L.xh+L.xn>0 ? L.xc/(L.xc+L.xm+L.xh+L.xn) : 0;
        // CO2 pairs per cm2 of column: n^2 dz with n in cm^-3 and dz in cm.
        const double nco2=pco2/(kB*L.tm)*1e-6, dz=L.dm*rgas*1000/pr.md*L.tm/L.pm*100, co2pairs=nco2*nco2*dz;
        const double fm=L.um>0 ? L.um*dmath::pow(L.pm/1e5,nCh4) : 0;
        for (int b=0;b<bands;++b) {
            double grey=co2pairs>0 ? inT(opacity::co2cia,dry,b)*co2pairs : 0;
            if (a.acidDeck>0) grey+=a.acidDeck*cloud::layerTau(dmath::log(pr.lev[i]),dmath::log(pr.lev[i+1]),b);
            if (L.uv>0) grey+=L.uv*fc*(inT(opacity::self,dry,b)*L.ev+inT(opacity::foreign,dry,b)*(L.pm-L.ev));
            if (fm>0 && kCh4[b]>0) {
                double t=0;
                for (double s : sub) t+=0.25*dmath::exp(-1.66*s*kCh4[b]*fm);
                grey-=dmath::log(t)/1.66;
            }
            if (!split[b] && a.pairs)
                for (int s=pairs::first[b];s<pairs::first[b+1];++s) grey+=cia[i][s]*(pairs::hi[s]-pairs::lo[s])/(hi[b]-lo[b]);
            double lines[gpts];
            for (int g=0;g<gpts;++g) {
                double tau=0;
                if (L.uv>0) tau+=look(opacity::h2o,wet,b,g)*L.uv;
                if (L.uc>0) tau+=(a.co2Self ? (1-shareC)*look(opacity::co2,dry,b,g)+shareC*look(opacity::co2self,dry,b,g)
                                            : look(opacity::co2,carbon,b,g))*L.uc;
                lines[g]=tau+grey;
            }
            if (!split[b]) {
                const double source=planckBand(L.tm,b);
                for (int g=0;g<gpts;++g) {
                    const double t=dmath::exp(-1.66*lines[g]);
                    up[b][g]=up[b][g]*t+source*(1-t);
                }
                continue;
            }
            for (int s=pairs::first[b];s<pairs::first[b+1];++s) {
                const double source=planckSub(L.tm,s);
                for (int g=0;g<gpts;++g) {
                    const double t=dmath::exp(-1.66*(lines[g]+cia[i][s]));
                    subUp[s][g]=subUp[s][g]*t+source*(1-t);
                }
            }
        }
    }
    Result out;
    for (int b=0;b<bands;++b)
        for (int g=0;g<gpts;++g) {
            if (!split[b]) { out.olr+=opacity::weight[g]*up[b][g]; out.band[b]+=opacity::weight[g]*up[b][g]; continue; }
            for (int s=pairs::first[b];s<pairs::first[b+1];++s) {
                out.olr+=opacity::weight[g]*subUp[s][g];
                out.band[b]+=opacity::weight[g]*subUp[s][g];
            }
        }
    const double t2=ts*ts;
    out.tau=std::max(sigma*t2*t2/out.olr-1,0.0);
    return out;
}

// Rayleigh reflection of the air over a surface of albedo `ground`, averaged
// over the star's spectrum (Planck at its temperature, 300-2500 nm). Optical
// depth 0.0088 lambda^-4.05 (um) per Earth column (Hansen & Travis 1974), CO2
// scatters 2.45 times more per molecule than air (Sneep & Ubachs 2005).
// H2 scatters 0.21 times as much per molecule as N2 ((n-1)^2: 1.39e-4 vs
// 2.98e-4) but a pascal of it holds 14 times the molecules: 2.9 times air.
// Conservative two-stream layer R = 3/4 tau / (1 + 3/4 tau), stacked on the
// ground: A = R + (1-R)^2 ground / (1 - R ground).
inline double rayleigh(double columnEarth,double co2Share,double teffK,double h2Share=0) {
    double s=0, w=0;
    for (int i=0;i<23;++i) {
        const double um=0.3+0.1*i, l=um*1e-6;
        const double planck=1/(l*l*l*l*l)/(dmath::exp(0.014387769/(l*teffK))-1);
        const double tau=0.0088*dmath::pow(um,-4.05)*columnEarth*(1+1.45*co2Share+1.9*h2Share);
        s+=planck*0.75*tau/(1+0.75*tau);
        w+=planck;
    }
    return s/w;
}
inline double stack(double r,double ground) { return r+(1-r)*(1-r)*ground/(1-r*ground); }
// ---- Shortwave -----------------------------------------------------------------
// The star's light in the 14 RRTMG-SW bands: the Kurucz solar spectrum reshaped
// by the ratio of Planck at the star's temperature to Planck at the Sun's, so
// that the Sun gets exactly the solar spectrum (ExoplanetShortwave.h).
struct StarBands { std::array<double,shortwave::bands> w{}; };
inline StarBands starBands(double teffK) {
    using namespace shortwave;
    auto band=[](double T,int b) {
        double s=0;
        for (int i=0;i<64;++i) {
            const double nu=lo[b]+(hi[b]-lo[b])*(i+0.5)/64, x=1.4387769*nu/T;
            s+=x<700 ? nu*nu*nu/(dmath::exp(x)-1) : 0;
        }
        return s;
    };
    // Cool stars: the BT-Settl model's own share per band (ExoplanetStar.h), the
    // ratio held below 2600 K and faded out between 4500 K and the Sun.
    double fix[bands]; for (auto& f : fix) f=1;
    if (teffK<5772) {
        const double tc=std::clamp(teffK,star::teff[0],star::teff[star::temps-1]);
        int i=0; while (i<star::temps-2 && tc>star::teff[i+1]) ++i;
        const double f=(tc-star::teff[i])/(star::teff[i+1]-star::teff[i]);
        const double fade=std::clamp((5772-teffK)/(5772-star::teff[star::temps-1]),0.0,1.0);
        for (int b=0;b<bands;++b) fix[b]=1+fade*((1-f)*star::ratio[i][b]+f*star::ratio[i+1][b]-1);
    }
    StarBands out;
    double t=0;
    for (int b=0;b<bands;++b) { out.w[b]=sun[b]*band(teffK,b)/band(5772,b)*fix[b]; t+=out.w[b]; }
    for (auto& v : out.w) v/=t;
    return out;
}
struct Shortwave { double clear=0, overcast=0, thick=0; };
// Planetary albedo of this air over a ground of albedo `ground`, clear, under
// a full liquid cloud deck and under a thick one (a locked planet's day side), for this star: the table interpolated in
// surface temperature, wetness, CO2 share, dry column and oxygen (0..1, Earth's
// O2 and ozone), each band as R0 + T a / (1 - Rs a). Columns past the table
// (3 Earth columns) and CO2's stronger scattering add a Rayleigh layer on top;
// columns below 0.3 fade linearly to the bare ground, but keep their clouds: a
// deck is water, not air, so it adds what it adds at 0.3 (a 3D model at 0.25 bar
// still reflects 0.40 against 0.44 at 1 bar; Zhang & Yang 2020). Hydrogen counts in the
// column as air, its stronger scattering per pascal in the Rayleigh layer.
inline Shortwave reflect(const Air& a,double ox,double ground,double teffK,const StarBands& star) {
    using namespace shortwave;
    constexpr double ln10=2.302585092994046;
    const double dry=std::max(a.backgroundPa+a.co2Pa+a.ch4Pa+a.h2Pa,0.0);
    const double col=dry/(a.g/9.80665)/101325, share=dry>0 ? a.co2Pa/dry : 0, h2=dry>0 ? a.h2Pa/dry : 0;
    auto at=[](const double* x,int n,double v,int& i,double& f) {
        v=std::clamp(v,x[0],x[n-1]);
        i=0; while (i<n-2 && v>x[i+1]) ++i;
        f=(v-x[i])/(x[i+1]-x[i]);
    };
    int it,iw,ic,il,io; double ft,fw,fc,fl,fo;
    at(temps,nt,a.surfaceK,it,ft); at(wets,nw,a.wet,iw,fw);
    at(co2,nc,dmath::log(share+1e-4)/ln10,ic,fc);
    at(shortwave::column,nl,dmath::log(std::max(col,1e-9))/ln10,il,fl);
    at(shortwave::oxygen,no,ox,io,fo);
    auto sample=[&](int c0,double fc0,double (&v)[bands][9]) {
        for (int b=0;b<bands;++b) for (int j=0;j<9;++j) v[b][j]=0;
        for (int k=0;k<32;++k) {
            const int dt=k&1, dw=(k>>1)&1, dc=(k>>2)&1, dl=(k>>3)&1, dox=(k>>4)&1;
            const double wgt=(dt?ft:1-ft)*(dw?fw:1-fw)*(dc?fc0:1-fc0)*(dl?fl:1-fl)*(dox?fo:1-fo);
            if (wgt==0) continue;
            const auto& t=table[it+dt][iw+dw][c0+dc][il+dl][io+dox];
            for (int b=0;b<bands;++b) for (int j=0;j<9;++j) v[b][j]+=wgt*t[b][j]*1e-4;
        }
    };
    double v[bands][9];
    sample(ic,fc,v);
    // Thicker CO2 airs than the table: the CO2 change (above 420 ppm, ExoRT
    // k-distributions, co2_shortwave.py) grows towards its value at 10 Earth
    // columns, in log column.
    const int ref=1;    // the table's 420 ppm
    if (col>3 && (ic>ref || (ic==ref && fc>0))) {
        double r[bands][9];
        sample(ref,0,r);
        const double grow=std::clamp(dmath::log(col/3)/dmath::log(10.0/3),0.0,1.0);
        // dryAt10 over the shares above 420 ppm, from 0 at 420 ppm
        const double x=(ic-ref)+fc;    // 0 at 420 ppm, 1 at the next share, ...
        const int j0=std::min(static_cast<int>(x),nc10);
        const double fx=x-j0;
        for (int b=0;b<bands;++b) for (int j=0;j<9;++j) {
            double d10=0;
            for (int q=0;q<2;++q) {
                const int s=j0+q-1;    // index into dryAt10's shares
                const double w=q ? fx : 1-fx;
                if (s<0 || s>=nc10 || w==0) continue;
                d10+=w*((1-ft)*dryAt10[it][s][b][j]+ft*dryAt10[it+1][s][b][j])*1e-5;
            }
            v[b][j]=std::clamp(v[b][j]+grow*(d10-(v[b][j]-r[b][j])),0.0,1.0);
        }
    }
    Shortwave out;
    auto mix=[&](int j) {
        double s=0;
        for (int b=0;b<bands;++b) s+=star.w[b]*(v[b][j]+ground*v[b][j+1]/(1-ground*v[b][j+2]));
        return s;
    };
    out.clear=mix(0); out.overcast=mix(3); out.thick=mix(6);
    // Thinner than the table (RRTMG needs a troposphere): optically thin, so
    // reflection and absorption scale with the column towards the bare ground.
    const double thin=std::clamp(col/0.3,0.0,1.0);
    if (thin<1) {
        const double deck=out.overcast-out.clear, thickDeck=out.thick-out.clear;
        for (int b=0;b<bands;++b) { v[b][0]*=thin; v[b][2]*=thin; v[b][1]=1-thin*(1-v[b][1]); }
        out.clear=mix(0);
        out.overcast=out.clear+deck; out.thick=out.clear+thickDeck;
    }
    const double top=3;    // the table's last column
    const double extra=std::max(0.0,rayleigh(col,share,teffK,h2)-rayleigh(std::min(col,top),0,teffK));
    if (extra>0) { out.clear=stack(extra,out.clear); out.overcast=stack(extra,out.overcast); out.thick=stack(extra,out.thick); }
    return out;
}
}
