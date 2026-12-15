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
//             absorption (Karman et al. 2019); CO2 self broadening p + 0.3 p_CO2;
//             CH4 (scaled to its AR6 forcing) as a grey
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
#include "ExoplanetShortwave.h"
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

inline double es(double T) {        // saturation vapour pressure over liquid, Pa
    return 611*dmath::exp(latent/rv*(1/273.16-1/std::min(T,647.0)));
}
inline double tsat(double p) {      // its inverse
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
}

// The air of one column. Pressures in Pa; wet = 0..1 scales the humidity
// (1 = an ocean planet, 0 = dry).
struct Air {
    double surfaceK=288, backgroundPa=101325, co2Pa=28, ch4Pa=0, g=9.81, wet=1;
    double acidDeck=0;    // sulfuric-acid cloud deck, 1 = Venus's (ExoplanetCloud.h)
    double vapourPpm=0;   // water vapour of a dry air (wet = 0), well mixed (Venus ~30)
};

struct Result {
    double olr=0;         // W/m2
    double tau=0;         // broadband optical depth sigma Ts^4 / OLR - 1, for heat transport
};

// The column's temperature and vapour profile: levels from the surface up,
// and per layer its mean pressure and temperature, vapour pressure and the
// masses of vapour, CO2 and CH4 above a square metre (kg/m2).
struct Layer { double pm=0, tm=0, ev=0, dm=0, uv=0, uc=0, um=0, xc=0; };
struct Profile {
    std::array<double,detail::layers+1> lev{}, T{};
    std::array<Layer,detail::layers> layer{};
    double md=28.96;
};
inline Profile profile(const Air& a,double skinK) {
    using namespace detail;
    Profile out;
    auto& lev=out.lev;
    auto& T=out.T;
    const double ts=a.surfaceK, dry=std::max(a.backgroundPa+a.co2Pa+a.ch4Pa,1e-3);
    const double xc=a.co2Pa/dry, xm=a.ch4Pa/dry;
    const double md=28.96*(1-xc-xm)+44.01*xc+16.04*xm;
    out.md=md;
    // Heat capacity per mole: N2-like 29.1; CO2 1000 (T/460)^0.35 J/kg/K
    // (Lebonnois et al. 2010, within 1 % of Venus's VIRA above 200 K), so that
    // a hot, deep CO2 adiabat is not too steep.
    auto cpAt=[&](double t) { return 1000*(29.1*(1-xc)+44.01*dmath::pow(std::max(t,100.0)/460,0.35)*xc)/md; };
    const double rd=rgas*1000/md;
    const double rh0=0.77*a.wet;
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
        const double xv=L.ev/L.pm, mv=xv*18.015/(xv*18.015+(1-xv)*md);
        L.uv=L.dm*mv; L.uc=L.dm*(1-mv)*xc*44.01/md; L.um=L.dm*(1-mv)*xm*16.04/md;
        L.xc=(1-xv)*xc;
    }
    return out;
}

inline Result olr(const Air& a,double skinK) {
    using namespace detail;
    const Profile pr=profile(a,skinK);
    const double ts=a.surfaceK;
    std::array<std::array<double,gpts>,bands> up{};
    for (int b=0;b<bands;++b) up[b].fill(planckBand(ts,b));
    for (int i=0;i<layers;++i) {
        const Layer& L=pr.layer[i];
        const double pco2=L.pm*L.xc;
        const Cell wet=cell(L.pm+selfBroadening*L.ev,L.tm), dry=cell(L.pm,L.tm), carbon=cell(L.pm+co2SelfBroadening*pco2,L.tm);
        const double fc=296/L.tm/1.013e5;
        // CO2 pairs per cm2 of column: n^2 dz with n in cm^-3 and dz in cm.
        const double nco2=pco2/(kB*L.tm)*1e-6, dz=L.dm*rgas*1000/pr.md*L.tm/L.pm*100, pairs=nco2*nco2*dz;
        const double fm=L.um>0 ? L.um*dmath::pow(L.pm/1e5,nCh4) : 0;
        for (int b=0;b<bands;++b) {
            double grey=pairs>0 ? inT(opacity::co2cia,dry,b)*pairs : 0;
            if (a.acidDeck>0) grey+=a.acidDeck*cloud::layerTau(dmath::log(pr.lev[i]),dmath::log(pr.lev[i+1]),b);
            if (L.uv>0) grey+=L.uv*fc*(inT(opacity::self,dry,b)*L.ev+inT(opacity::foreign,dry,b)*(L.pm-L.ev));
            if (fm>0 && kCh4[b]>0) {
                double t=0;
                for (double s : sub) t+=0.25*dmath::exp(-1.66*s*kCh4[b]*fm);
                grey-=dmath::log(t)/1.66;
            }
            const double source=planckBand(L.tm,b);
            for (int g=0;g<gpts;++g) {
                double tau=grey;
                if (L.uv>0) tau+=look(opacity::h2o,wet,b,g)*L.uv;
                if (L.uc>0) tau+=look(opacity::co2,carbon,b,g)*L.uc;
                const double t=dmath::exp(-1.66*tau);
                up[b][g]=up[b][g]*t+source*(1-t);
            }
        }
    }
    Result out;
    for (int b=0;b<bands;++b)
        for (int g=0;g<gpts;++g) out.olr+=opacity::weight[g]*up[b][g];
    const double t2=ts*ts;
    out.tau=std::max(sigma*t2*t2/out.olr-1,0.0);
    return out;
}

// Rayleigh reflection of the air over a surface of albedo `ground`, averaged
// over the star's spectrum (Planck at its temperature, 300-2500 nm). Optical
// depth 0.0088 lambda^-4.05 (um) per Earth column (Hansen & Travis 1974), CO2
// scatters 2.45 times more per molecule than air (Sneep & Ubachs 2005).
// Conservative two-stream layer R = 3/4 tau / (1 + 3/4 tau), stacked on the
// ground: A = R + (1-R)^2 ground / (1 - R ground).
inline double rayleigh(double columnEarth,double co2Share,double teffK) {
    double s=0, w=0;
    for (int i=0;i<23;++i) {
        const double um=0.3+0.1*i, l=um*1e-6;
        const double planck=1/(l*l*l*l*l)/(dmath::exp(0.014387769/(l*teffK))-1);
        const double tau=0.0088*dmath::pow(um,-4.05)*columnEarth*(1+1.45*co2Share);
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
    StarBands out;
    double t=0;
    for (int b=0;b<bands;++b) { out.w[b]=sun[b]*band(teffK,b)/band(5772,b); t+=out.w[b]; }
    for (auto& v : out.w) v/=t;
    return out;
}
struct Shortwave { double clear=0, overcast=0, thick=0; };
// Planetary albedo of this air over a ground of albedo `ground`, clear, under
// a full liquid cloud deck and under a thick one (a locked planet's day side), for this star: the table interpolated in
// surface temperature, wetness, CO2 share, dry column and oxygen (0..1, Earth's
// O2 and ozone), each band as R0 + T a / (1 - Rs a). Columns past the table
// (3 Earth columns) and CO2's stronger scattering add a Rayleigh layer on top;
// columns below 0.3 fade linearly to the bare ground.
inline Shortwave reflect(const Air& a,double ox,double ground,double teffK,const StarBands& star) {
    using namespace shortwave;
    constexpr double ln10=2.302585092994046;
    const double dry=std::max(a.backgroundPa+a.co2Pa+a.ch4Pa,0.0);
    const double col=dry/(a.g/9.80665)/101325, share=dry>0 ? a.co2Pa/dry : 0;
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
    double v[bands][9]={};
    for (int k=0;k<32;++k) {
        const int dt=k&1, dw=(k>>1)&1, dc=(k>>2)&1, dl=(k>>3)&1, dox=(k>>4)&1;
        const double wgt=(dt?ft:1-ft)*(dw?fw:1-fw)*(dc?fc:1-fc)*(dl?fl:1-fl)*(dox?fo:1-fo);
        if (wgt==0) continue;
        const auto& t=table[it+dt][iw+dw][ic+dc][il+dl][io+dox];
        for (int b=0;b<bands;++b) for (int j=0;j<9;++j) v[b][j]+=wgt*t[b][j]*1e-4;
    }
    // Thinner than the table (RRTMG needs a troposphere): optically thin, so
    // reflection and absorption scale with the column towards the bare ground.
    const double thin=std::clamp(col/0.3,0.0,1.0);
    for (int b=0;b<bands;++b) {
        for (int j=0;j<9;j+=3) { v[b][j]*=thin; v[b][j+2]*=thin; v[b][j+1]=1-thin*(1-v[b][j+1]); }
    }
    Shortwave out;
    for (int b=0;b<bands;++b) {
        out.clear+=star.w[b]*(v[b][0]+ground*v[b][1]/(1-ground*v[b][2]));
        out.overcast+=star.w[b]*(v[b][3]+ground*v[b][4]/(1-ground*v[b][5]));
        out.thick+=star.w[b]*(v[b][6]+ground*v[b][7]/(1-ground*v[b][8]));
    }
    const double top=3;    // the table's last column
    const double extra=std::max(0.0,rayleigh(col,share,teffK)-rayleigh(std::min(col,top),0,teffK));
    if (extra>0) { out.clear=stack(extra,out.clear); out.overcast=stack(extra,out.overcast); out.thick=stack(extra,out.thick); }
    return out;
}
}
