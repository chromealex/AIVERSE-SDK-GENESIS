#pragma once
// One-dimensional photochemistry of a rocky planet's air: H, C, O and N species
// from the ground to ~0.01 microbar, solved to a steady state. It answers what
// ultraviolet light, volcanoes, lightning and escape to space do to CO2, H2O and
// N2 on their own, so that a planet can be compared with its lifeless twin
// (ExoplanetLifeless.h). Written from the published equations and rate
// constants; docs/lifeless.md has the sources, checks and limits.
//
//   grid        64 layers equal in ln p; hydrostatic; temperature and vapour given
//   transport   eddy + molecular diffusion of every species in the background air
//   light       two-stream actinic flux (Toon et al. 1989), 108 bins 110-850 nm,
//               absorption by nine gases, Rayleigh scattering
//   chemistry   reaction list below, JPL 19-5 unless noted
//   solver      backward Euler with growing steps (block tridiagonal), to 1e17 s
//
// Doubles and DetMath.h only: the same result on every platform.
#include "DetMath.h"
#include "ExoplanetUltraviolet.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace aiverse::genesis::exoplanet::photochem {
using dmath::exp;
using dmath::log;
using dmath::pow;

inline constexpr int layers=64;
enum Species : int { O, O1D, O2, O3, H, H2, OH, HO2, H2O2, H2O, CO, CO2, HCO, H2CO, CH4, CH3, CH3O2, CH3O, CH3OOH, C2H6,
                     N, NO, NO2, NO3, N2O5, HNO2, HNO3, HO2NO2, HNO, N2O, species,
                     M=-1, none=-2, light=-3 };
inline constexpr const char* names[species]={"O","O1D","O2","O3","H","H2","OH","HO2","H2O2","H2O","CO","CO2","HCO","H2CO","CH4","CH3","CH3O2","CH3O","CH3OOH","C2H6",
                                             "N","NO","NO2","NO3","N2O5","HNO2","HNO3","HO2NO2","HNO","N2O"};
inline constexpr double molar[species]={16,16,32,48,1.008,2.016,17.008,33.008,34.016,18.015,28.01,44.01,29.02,30.03,16.04,15.03,47.03,31.03,48.04,30.07,
                                        14.007,30.006,46.005,62.005,108.01,47.01,63.01,79.01,31.01,44.013};
// Atoms H, C, O, N: every reaction is checked against them (tests/ExoplanetLifeless.cpp).
inline constexpr int atoms[species][4]={{0,0,1,0},{0,0,1,0},{0,0,2,0},{0,0,3,0},{1,0,0,0},{2,0,0,0},{1,0,1,0},{1,0,2,0},{2,0,2,0},{2,0,1,0},{0,1,1,0},{0,1,2,0},
    {1,1,1,0},{2,1,1,0},{4,1,0,0},{3,1,0,0},{3,1,2,0},{3,1,1,0},{4,1,2,0},{6,2,0,0},
    {0,0,0,1},{0,0,1,1},{0,0,2,1},{0,0,3,1},{0,0,5,2},{1,0,2,1},{1,0,3,1},{1,0,4,1},{1,0,1,1},{0,0,1,2}};

// ---- reactions --------------------------------------------------------------
// k = a (T/298)^n exp(e/T); with `inf` a fall-off between k0 [M] and
// kinf = inf (T/298)^m (JPL form, F_c = 0.6). `extra`: a third body of CO2 counts 1 + extra.
struct Reaction {
    int r1, r2;
    std::array<int,4> out;
    double a=0, n=0, e=0, inf=0, m=0;
    enum Kind { two, three, falloff, special } kind=two;
    double extra=0;
};
inline constexpr int N2=-4;   // the background gas, not solved
enum Special { ho2ho2, coOh, hno3Oh, n2o5Break, ho2no2Break, n2o5Wet };

inline const std::vector<Reaction>& reactions() {
    using R=Reaction;
    constexpr int _=none;
    static const std::vector<Reaction> list={
        // oxygen
        {O,O2,{O3,_,_,_},6.1e-34,-2.4,0,0,0,R::three,1.5},
        {O,O3,{O2,O2,_,_},8.0e-12,0,-2060},
        {O,O,{O2,_,_,_},5.21e-35,0,900,0,0,R::three,1.5},                 // Tsang & Hampson 1986
        {O1D,N2,{O,_,_,_},2.15e-11,0,110},
        {O1D,O2,{O,O2,_,_},3.3e-11,0,55},
        {O1D,CO2,{O,CO2,_,_},7.5e-11,0,115},
        // hydrogen
        {O1D,H2O,{OH,OH,_,_},1.63e-10,0,60},
        {O1D,H2,{OH,H,_,_},1.2e-10},
        {H,O2,{HO2,_,_,_},5.3e-32,-1.8,0,9.5e-11,0.4,R::falloff,1.5},
        {H,O3,{OH,O2,_,_},1.4e-10,0,-470},
        {H,HO2,{OH,OH,_,_},7.2e-11},
        {H,HO2,{H2,O2,_,_},6.9e-12},
        {H,HO2,{H2O,O,_,_},1.6e-12},
        {H,H,{H2,_,_,_},8.85e-33,-0.6,0,0,0,R::three,1.0},                // Baulch et al. 2005
        {H,OH,{H2O,_,_,_},6.9e-31,-2,0,0,0,R::three,1.0},                 // Baulch et al. 1992
        {O,OH,{H,O2,_,_},1.8e-11,0,180},
        {O,HO2,{OH,O2,_,_},3.0e-11,0,200},
        {O,H2O2,{OH,HO2,_,_},1.4e-12,0,-2000},
        {O,H2,{OH,H,_,_},9.0e-12,0,-4570},                                // Baulch et al. 1992, two-exponential fit near 300 K
        {OH,O3,{HO2,O2,_,_},1.7e-12,0,-940},
        {OH,H2,{H2O,H,_,_},2.8e-12,0,-1800},
        {OH,OH,{H2O,O,_,_},1.8e-12},
        {OH,OH,{H2O2,_,_,_},6.9e-31,-1,0,2.6e-11,0,R::falloff,1.0},
        {OH,HO2,{H2O,O2,_,_},4.8e-11,0,250},
        {OH,H2O2,{H2O,HO2,_,_},1.8e-12},
        {HO2,O3,{OH,O2,O2,_},1.0e-14,0,-490},
        {HO2,HO2,{H2O2,O2,_,_},ho2ho2,0,0,0,0,R::special,1.5},
        // carbon monoxide and formyl
        {CO,OH,{CO2,H,_,_},coOh,0,0,0,0,R::special},
        {CO,O,{CO2,_,_,_},2.2e-33,0,-1780,0,0,R::three,1.0},              // Inn 1974
        {CO,H,{HCO,_,_,_},5.29e-34,0,-370,0,0,R::three,1.0},              // Baulch et al. 1994
        {HCO,O2,{HO2,CO,_,_},5.2e-12},
        {HCO,H,{H2,CO,_,_},1.5e-10},
        {HCO,OH,{H2O,CO,_,_},1.0e-10},
        {HCO,O,{H,CO2,_,_},5.0e-11},
        {HCO,O,{OH,CO,_,_},5.0e-11},
        {HCO,HCO,{H2CO,CO,_,_},4.5e-11},
        {H2CO,H,{H2,HCO,_,_},2.14e-12,1.62,-1090},                        // Baulch et al. 1994
        {H2CO,OH,{H2O,HCO,_,_},5.5e-12,0,125},
        {H2CO,O,{OH,HCO,_,_},3.4e-11,0,-1600},
        // methane
        {CH4,OH,{CH3,H2O,_,_},2.45e-12,0,-1775},
        {CH4,O,{CH3,OH,_,_},5.8e-11,0,-4450},
        {CH4,O1D,{CH3,OH,_,_},1.31e-10},
        {CH4,O1D,{CH3O,H,_,_},0.35e-10},
        {CH4,O1D,{H2CO,H2,_,_},0.09e-10},
        {CH3,O2,{CH3O2,_,_,_},4.0e-31,-3.6,0,1.2e-12,1.1,R::falloff},
        {CH3,O,{H2CO,H,_,_},1.1e-10},
        {CH3,O3,{CH3O,O2,_,_},5.4e-12,0,-220},
        {CH3,H,{CH4,_,_,_},1.0e-28,-1.8,0,2.0e-10,-0.4,R::falloff},       // Baulch et al. 1994
        {CH3,CH3,{C2H6,_,_,_},1.17e-25,-3.75,-500,3.0e-11,-1,R::falloff}, // Wagner & Wardlaw 1988
        {CH3,HCO,{CH4,CO,_,_},5.0e-11},
        {CH3O2,NO,{CH3O,NO2,_,_},2.8e-12,0,300},
        {CH3O2,HO2,{CH3OOH,O2,_,_},4.1e-13,0,750},
        {CH3O2,CH3O2,{CH3O,CH3O,O2,_},9.5e-14,0,390},
        {CH3O2,H,{CH3O,OH,_,_},1.6e-10},
        {CH3O2,O,{CH3O,O2,_,_},4.3e-11},
        {CH3O,O2,{H2CO,HO2,_,_},3.9e-14,0,-900},
        {CH3O,H,{H2CO,H2,_,_},3.0e-11},
        {CH3O,O,{H2CO,OH,_,_},1.0e-11},
        {CH3O,CO,{CH3,CO2,_,_},2.6e-11,0,-5940},
        {CH3OOH,OH,{CH3O2,H2O,_,_},2.66e-12,0,200},
        {CH3OOH,OH,{H2CO,OH,H2O,_},1.14e-12,0,200},
        {C2H6,OH,{CH3,H2CO,H2,_},7.66e-12,0,-1020},                       // net of the C2H5 chain
        // nitrogen
        {N,O2,{NO,O,_,_},1.5e-11,0,-3600},
        {N,OH,{NO,H,_,_},3.8e-11,0,85},
        {N,NO,{N2,O,_,_},2.1e-11,0,100},
        {N,NO2,{N2O,O,_,_},5.8e-12,0,220},
        {NO,O3,{NO2,O2,_,_},3.0e-12,0,-1500},
        {NO,HO2,{NO2,OH,_,_},3.44e-12,0,260},
        {NO,O,{NO2,_,_,_},9.1e-32,-1.5,0,3.0e-11,0,R::falloff,1.0},
        {NO,OH,{HNO2,_,_,_},7.1e-31,-2.6,0,3.6e-11,-0.1,R::falloff},
        {NO,H,{HNO,_,_,_},2.1e-32,0,300,0,0,R::three},                    // Hampson & Garvin 1977
        {NO,NO3,{NO2,NO2,_,_},1.7e-11,0,125},
        {NO2,O,{NO,O2,_,_},5.3e-12,0,200},
        {NO2,H,{NO,OH,_,_},1.35e-10},
        {NO2,O3,{NO3,O2,_,_},1.2e-13,0,-2450},
        {NO2,OH,{HNO3,_,_,_},1.8e-30,-3,0,2.8e-11,0,R::falloff},
        {NO2,NO3,{N2O5,_,_,_},2.4e-30,-3,0,1.6e-12,0.1,R::falloff},
        {NO2,HO2,{HO2NO2,_,_,_},1.9e-31,-3.4,0,4.0e-12,-0.3,R::falloff},
        {NO3,O,{NO2,O2,_,_},1.3e-11},
        {NO3,OH,{HO2,NO2,_,_},2.0e-11},
        {NO3,HO2,{OH,NO2,O2,_},3.5e-12},
        {N2O5,M,{NO2,NO3,_,_},n2o5Break,0,0,0,0,R::special},
        {N2O5,H2O,{HNO3,HNO3,_,_},n2o5Wet,0,0,0,0,R::special},
        {HO2NO2,M,{HO2,NO2,_,_},ho2no2Break,0,0,0,0,R::special},
        {HO2NO2,OH,{H2O,NO2,O2,_},4.5e-13,0,610},
        {HNO3,OH,{H2O,NO3,_,_},hno3Oh,0,0,0,0,R::special},
        {HNO2,OH,{H2O,NO2,_,_},3.0e-12,0,250},
        {HNO,H,{H2,NO,_,_},3.0e-11,0,-500},
        {HNO,OH,{H2O,NO,_,_},5.0e-11},
        {HNO,O,{OH,NO,_,_},3.8e-11},
        {HNO,O2,{HO2,NO,_,_},3.65e-14,0,-4600},                           // Bryukov et al. 1993
        {O1D,N2O,{N2,O2,_,_},4.64e-11,0,20},
        {O1D,N2O,{NO,NO,_,_},7.26e-11,0,20},
        {O1D,N2,{N2O,_,_,_},2.8e-36,-0.9,0,0,0,R::three},
    };
    return list;
}
// Photolysis channels: parent, products; the rates come from Light below.
struct Channel { int parent; std::array<int,3> out; };
inline constexpr int channels=22;
inline constexpr Channel photo[channels]={
    {O2,{O,O,none}},{O2,{O,O1D,none}},{O3,{O2,O,none}},{O3,{O2,O1D,none}},{H2O,{H,OH,none}},{H2O,{H2,O1D,none}},
    {CO2,{CO,O,none}},{CO2,{CO,O1D,none}},{H2O2,{OH,OH,none}},{HO2,{OH,O,none}},{H2CO,{H,HCO,none}},{H2CO,{H2,CO,none}},
    {CH4,{CH3,H,none}},{CH3OOH,{CH3O,OH,none}},{HNO3,{OH,NO2,none}},{NO2,{NO,O,none}},{N2O,{N2,O1D,none}},{N2O5,{NO3,NO2,none}},
    {HNO2,{OH,NO,none}},{HO2NO2,{HO2,NO2,none}},{NO,{N,O,none}},{C2H6,{CH3,CH3,none}}};

// ---- the problem --------------------------------------------------------------
// What the ground does to a gas: a deposition velocity (cm/s), a flux up
// (molecules/cm2/s), or a held mixing ratio.
struct Ground { double deposition=0, flux=0, held=-1; };
struct Input {
    double surfacePa=101325, gravity=980.665, co2=420e-6;            // share of the air
    double o2=0;                                                      // held O2 share for the mean molar mass and a first guess
    std::array<double,layers> temperatureK{}, vapour{};               // per layer, bottom to top; vapour as mixing ratio
    int trap=0;                                                       // first layer above the cold trap: water is solved from here
    std::array<double,uv::bins> photons{};                            // at the planet, photons/cm2/s per bin
    double visible=1;                                                 // starlight vs Earth's (NO3, HCO, HNO)
    double albedo=0.25;
    double rain=1;                                                    // vs Earth's, for the washout of soluble gases
    double eddyScale=1;
    double oxygenEscape=0;                                            // O atoms lost at the top by other means than diffusion, /cm2/s
    bool hydrogenEscape=true;                                         // at the diffusion limit
    // CO2 is not refilled as it turns to CO: together they keep the held CO2 share at the ground.
    bool carbonClosed=false;
    std::array<Ground,species> ground{};
};
struct Result {
    bool steady=false;
    int steps=0;
    double seconds=0;
    std::array<double,layers> pressurePa{}, density{}, heightKm{};
    std::vector<std::array<double,species>> mix;                      // per layer
    std::array<double,species> surface{}, column{};                   // mixing ratio at the ground; molecules/cm2
    std::array<double,species> escape{}, deposited{}, washed{}, supplied{};   // molecules/cm2/s
    std::array<double,species> made{};                                // by the air's own chemistry, net, molecules/cm2/s
    double co2Photolysis=0, h2oPhotolysis=0;                          // molecules/cm2/s
};
// Pressure of layer i's centre for a surface pressure: equal steps in ln p to 1e-3 Pa.
inline constexpr double topPa=1e-3;
inline double layerPa(double surfacePa,int i) { return surfacePa*exp(-log(surfacePa/topPa)*(i+0.5)/layers); }

// Photons at the planet from a star of `teffK`: the templates of
// ExoplanetUltraviolet.h, log-interpolated in effective temperature. `far`
// scales everything below 200 nm, `near` 200-320 nm (activity varies ~10x at a given
// temperature).
inline std::array<double,uv::bins> starlight(double teffK,double fluxEarth,double far=1,double near=1) {
    int k=0;
    while (k<uv::stars-2 && teffK<uv::star[k+1].teffK) ++k;
    const double w=std::clamp((uv::star[k].teffK-teffK)/(uv::star[k].teffK-uv::star[k+1].teffK),0.0,1.0);
    std::array<double,uv::bins> f{};
    for (int b=0;b<uv::bins;++b) {
        const double x=std::max(uv::photons[k][b],1e7), y=std::max(uv::photons[k+1][b],1e7);
        f[b]=exp(log(x)*(1-w)+log(y)*w)*fluxEarth*(uv::edgeNm[b+1]<=200 ? far : uv::edgeNm[b+1]<=320 ? near : 1);
    }
    return f;
}

namespace detail {
// Yield of O(1D) from ozone, JPL 19-5 near 250 K.
inline double singlet(double nm) {
    constexpr double x[]={306,308,310,312,314,316,318,320,322,324,326,328,330}, y[]={0.88,0.75,0.52,0.32,0.20,0.16,0.15,0.13,0.10,0.09,0.08,0.08,0.08};
    if (nm<=306) return 0.9;
    if (nm>=340) return 0;
    if (nm>=330) return 0.08;
    int i=0;
    while (x[i+1]<nm) ++i;
    return y[i]+(y[i+1]-y[i])*(nm-x[i])/2;
}
// Rayleigh cross section of N2 (cm2); O2 is within 10 %, CO2 2.5 times it.
inline double rayleigh(double nm) { const double u=1e-3*nm, i=1/(u*u); return 3.93e-28*i*i*(1+0.0113*i+0.00013*i*i); }

using Rates=std::array<std::array<double,layers>,channels>;
// Mean intensity of each layer (as an actinic flux) from the two-stream
// solution for a direct beam at mu0 = 0.5 and half a day: the sphere's mean.
struct Stream {
    std::array<double,2*layers> a, b, c, d;
    std::array<double,layers> gam, e1, e2, e3, e4, up0, up1, dn0, dn1, lam;
    void solve(const std::array<double,layers>& dtau,const std::array<double,layers>& w0,double ground,std::array<double,layers>& out) {   // index 0 = top
        const double s3=std::sqrt(3.0), mu0=0.5;
        double tau=0;
        for (int i=0;i<layers;++i) {
            const double w=std::min(w0[i],0.99999), g1=s3*(2-w)/2, g2=s3*w/2;
            lam[i]=std::sqrt(g1*g1-g2*g2);
            gam[i]=g2/(g1+lam[i]);
            const double x=exp(-std::min(lam[i]*dtau[i],60.0));
            e1[i]=1+gam[i]*x; e2[i]=1-gam[i]*x; e3[i]=gam[i]+x; e4[i]=gam[i]-x;
            double den=lam[i]*lam[i]-1/(mu0*mu0);
            if (std::fabs(den)<1e-4) den=den<0 ? -1e-4 : 1e-4;
            const double t0=exp(-std::min(tau/mu0,700.0)), t1=exp(-std::min((tau+dtau[i])/mu0,700.0));
            const double p=w*((g1-1/mu0)*0.5+0.5*g2)/den, q=w*((g1+1/mu0)*0.5+0.5*g2)/den;
            up0[i]=p*t0; up1[i]=p*t1; dn0[i]=q*t0; dn1[i]=q*t1;
            tau+=dtau[i];
        }
        const int n=2*layers;
        a[0]=0; b[0]=e1[0]; c[0]=-e2[0]; d[0]=-dn0[0];
        for (int i=0;i<layers-1;++i) {
            const int j=2*i+1, k=j+1;                                     // Toon et al. 1989, eqs 41-42
            a[j]=e2[i+1]*e1[i]-e3[i]*e4[i+1];
            b[j]=e2[i]*e2[i+1]-e4[i]*e4[i+1];
            c[j]=e1[i+1]*e4[i+1]-e2[i+1]*e3[i+1];
            d[j]=(up0[i+1]-up1[i])*e2[i+1]-(dn0[i+1]-dn1[i])*e4[i+1];
            a[k]=e2[i]*e3[i]-e4[i]*e1[i];
            b[k]=e1[i]*e1[i+1]-e3[i]*e3[i+1];
            c[k]=e3[i]*e4[i+1]-e1[i]*e2[i+1];
            d[k]=e3[i]*(up0[i+1]-up1[i])+e1[i]*(dn1[i]-dn0[i+1]);
        }
        const int l=layers-1;
        a[n-1]=e1[l]-ground*e3[l]; b[n-1]=e2[l]-ground*e4[l]; c[n-1]=0;
        d[n-1]=ground*mu0*exp(-std::min(tau/mu0,700.0))-up1[l]+ground*dn1[l];
        for (int i=1;i<n;++i) { const double m=a[i]/b[i-1]; b[i]-=m*c[i-1]; d[i]-=m*d[i-1]; }
        d[n-1]/=b[n-1];
        for (int i=n-2;i>=0;--i) d[i]=(d[i]-c[i]*d[i+1])/b[i];
        tau=0;
        for (int i=0;i<layers;++i) {
            const double y1=d[2*i], y2=d[2*i+1];
            const double top=y1*(e3[i]+e1[i])-y2*(e4[i]+e2[i])+up0[i]+dn0[i], bottom=y1*(e1[i]+e3[i])+y2*(e2[i]+e4[i])+up1[i]+dn1[i];
            // The beam's mean over the layer, not its middle: thick layers stay right.
            const double x=dtau[i]/mu0, beam=exp(-std::min(tau/mu0,700.0))*(x>1e-6 ? (1-exp(-std::min(x,700.0)))/x : 1);
            out[i]=std::max(0.5*(beam+s3*0.5*(top+bottom)),0.0);           // half: day and night
            tau+=dtau[i];
        }
    }
};
inline void photolysis(const Input& in,const Result& s,const std::array<double,layers>& dz,Rates& J) {
    for (auto& j : J) j.fill(0);
    Stream stream;
    std::array<double,layers> dtau, w0, act;
    for (int b=0;b<uv::bins;++b) {
        const double nm=0.5*(uv::edgeNm[b]+uv::edgeNm[b+1]), ray=rayleigh(nm);
        const bool bands=uv::o2[b][0]!=uv::o2[b][uv::sub-1];
        const int subs=bands ? uv::sub : 1;
        for (int g=0;g<subs;++g) {
            const double o2=uv::o2[b][g];
            for (int i=0;i<layers;++i) {
                const auto& f=s.mix[i];
                const double n=s.density[i]*dz[i];
                const double abs=o2*f[O2]+uv::co2[b]*f[CO2]+uv::h2o[b]*f[H2O]+uv::o3[b]*f[O3]+uv::ch4[b]*f[CH4]+uv::h2o2[b]*f[H2O2]
                                 +uv::no2[b]*f[NO2]+uv::hno3[b]*f[HNO3]+uv::n2o[b]*f[N2O]+(uv::h2coRadical[b]+uv::h2coMolecular[b])*f[H2CO];
                const double sca=ray*(1+1.5*f[CO2]);
                dtau[layers-1-i]=std::max(n*(abs+sca),1e-12);
                w0[layers-1-i]=sca/(abs+sca);
            }
            stream.solve(dtau,w0,in.albedo,act);
            const double ph=in.photons[b]/subs, one=singlet(nm);
            for (int i=0;i<layers;++i) {
                const double F=ph*act[layers-1-i];
                if (F<=0) continue;
                if (nm<242) J[nm<175 ? 1 : 0][i]+=F*o2;
                J[2][i]+=F*uv::o3[b]*(1-one); J[3][i]+=F*uv::o3[b]*one;
                J[4][i]+=F*uv::h2o[b]*(nm<145 ? 0.9 : 1); if (nm<145) J[5][i]+=F*uv::h2o[b]*0.1;
                J[nm<167 ? 7 : 6][i]+=F*uv::co2[b];
                J[8][i]+=F*uv::h2o2[b]; J[9][i]+=F*uv::ho2[b];
                J[10][i]+=F*uv::h2coRadical[b]; J[11][i]+=F*uv::h2coMolecular[b];
                J[12][i]+=F*uv::ch4[b]; J[13][i]+=F*uv::ch3ooh[b]; J[14][i]+=F*uv::hno3[b]; J[15][i]+=F*uv::no2[b];
                J[16][i]+=F*uv::n2o[b]; J[17][i]+=F*uv::n2o5[b]; J[18][i]+=F*uv::hno2[b]; J[19][i]+=F*uv::ho2no2[b];
                // NO's delta bands (183 and 191 nm): 4.5e-6 /s at the top of Earth's air (Minschwaner & Siskind 1993).
                if ((nm>182 && nm<184) || (nm>190 && nm<192)) J[20][i]+=F*7e-18;
                if (nm<160) J[21][i]+=F*uv::ch4[b];
            }
        }
    }
}
// In-place Gauss-Jordan inverse with partial pivoting.
using Block=std::array<std::array<double,species>,species>;
inline void invert(Block& a) {
    constexpr int n=species;
    std::array<int,n> piv{};
    for (int k=0;k<n;++k) {
        int p=k;
        for (int i=k+1;i<n;++i) if (std::fabs(a[i][k])>std::fabs(a[p][k])) p=i;
        piv[k]=p;
        if (p!=k) std::swap(a[p],a[k]);
        const double inv=1/a[k][k];
        a[k][k]=1;
        for (int j=0;j<n;++j) a[k][j]*=inv;
        for (int i=0;i<n;++i) {
            if (i==k) continue;
            const double m=a[i][k];
            if (m==0) continue;
            a[i][k]=0;
            for (int j=0;j<n;++j) a[i][j]-=m*a[k][j];
        }
    }
    for (int k=n-1;k>=0;--k) if (piv[k]!=k) for (int i=0;i<n;++i) std::swap(a[i][k],a[i][piv[k]]);
}
inline double fall(double k0,double kinf) {
    const double r=k0/kinf, l=log(r)/2.302585092994046;
    return k0/(1+r)*pow(0.6,1/(1+l*l));
}
} // namespace detail

inline Result solve(const Input& in,double untilSeconds=1e17,int maxSteps=2000) {
    using namespace detail;
    constexpr double kB=1.380649e-16, amu=1.66053907e-24;                // cgs
    Result s;
    s.mix.resize(layers);
    const double step=log(in.surfacePa/topPa)/layers;
    const double mean=44.01*in.co2+32*in.o2+28.013*(1-in.co2-in.o2);
    std::array<double,layers> dz{}, z{}, wash{};
    double height=0;
    for (int i=0;i<layers;++i) {
        s.pressurePa[i]=layerPa(in.surfacePa,i);
        s.density[i]=s.pressurePa[i]*10/(kB*in.temperatureK[i]);
        dz[i]=kB*in.temperatureK[i]/(mean*amu*in.gravity)*step;
        z[i]=height+dz[i]/2;
        height+=dz[i];
        s.heightKm[i]=z[i]*1e-5;
    }
    // Rain washes the soluble gases out below the cold trap: ~5 days on Earth (Giorgi & Chameides 1985).
    for (int i=0;i<in.trap;++i) wash[i]=in.rain*2.3e-6*(1-double(i)/in.trap);
    std::array<double,species> soluble{};
    soluble[HNO3]=soluble[H2O2]=soluble[HO2NO2]=1; soluble[HNO2]=soluble[H2CO]=0.3; soluble[CH3OOH]=0.2; soluble[HO2]=1; soluble[N2O5]=1;

    for (int i=0;i<layers;++i) {
        auto& f=s.mix[i];
        f.fill(1e-30);
        f[CO2]=in.co2; f[H2O]=in.vapour[i];
        for (int q=0;q<species;++q) if (in.ground[q].held>=0) f[q]=std::max(in.ground[q].held,1e-30);
        f[H2]=std::max(f[H2],1e-7); f[CO]=std::max(f[CO],1e-7);
        if (in.ground[CH4].flux>0) f[CH4]=std::max(f[CH4],1e-7);
    }
    // ---- rate constants per layer --------------------------------------------------
    const auto& list=reactions();
    std::vector<std::array<double,layers>> k(list.size());                // as cm3/s (two solved partners) or 1/s
    for (std::size_t r=0;r<list.size();++r) for (int i=0;i<layers;++i) {
        const auto& x=list[r];
        const double T=in.temperatureK[i], t=T/298, n=s.density[i], m=n*(1+x.extra*in.co2);
        double v=0;
        if (x.kind==Reaction::special) {
            switch (int(x.a)) {
                case ho2ho2: v=(3.0e-13*exp(460/T)+2.1e-33*m*exp(920/T))*(1+1.4e-21*n*in.vapour[i]*exp(2200/T)); break;
                case coOh: {                                               // JPL 15: association plus the activated channel
                    const double k0=1.5e-13*pow(t,0.6), kinf=2.1e9*pow(t,6.1), y=k0*1/(kinf/n), l=log(y)/2.302585092994046;
                    v=fall(5.9e-33*pow(t,-1.0)*n,1.1e-12*pow(t,1.3))+k0/(1+y)*pow(0.6,1/(1+l*l));
                } break;
                case hno3Oh: {
                    const double k0=2.4e-14*exp(460/T), k2=2.7e-17*exp(2199/T), k3=6.5e-34*exp(1335/T)*n;
                    v=k0+k3/(1+k3/k2);
                } break;
                case n2o5Break: v=fall(2.4e-30*pow(t,-3.0)*n,1.6e-12*pow(t,0.1))/(5.8e-27*exp(10840/T)); break;
                case ho2no2Break: v=fall(1.9e-31*pow(t,-3.4)*n,4.0e-12*pow(t,-0.3))/(2.1e-27*exp(10900/T)); break;
                case n2o5Wet: v=(s.pressurePa[i]>3000 ? 1e-5 : 1e-7)/std::max(n*in.vapour[i],1.0); break;   // on droplets and sulfate
                default: break;
            }
        } else {
            v=x.a*(x.n!=0 ? pow(t,x.n) : 1)*(x.e!=0 ? exp(x.e/T) : 1);
            if (x.kind==Reaction::three) v*=m;
            if (x.kind==Reaction::falloff) v=fall(v*m,x.inf*(x.m!=0 ? pow(t,x.m) : 1));
        }
        k[r][i]=v;
    }
    // ---- transport ------------------------------------------------------------------
    // Eddy mixing: 1e5 cm2/s in the weather layer, 1.1e13 / sqrt(n) above, which is
    // both Earth's middle air (Massie & Hunten 1981) and Mars's (Krasnopolsky 1993).
    // up[q][i], dn[q][i]: flux through the top of layer i = up f_i - dn f_{i+1}.
    std::vector<std::array<double,layers>> up(species), dn(species);
    for (int q=0;q<species;++q) for (int i=0;i<layers;++i) {
        up[q][i]=dn[q][i]=0;
        const int j=std::min(i+1,layers-1);
        const double T=0.5*(in.temperatureK[i]+in.temperatureK[j]), n=std::sqrt(s.density[i]*s.density[j]);
        const double eddy=in.eddyScale*std::max(i<in.trap ? 1e5 : 0.0,std::min(1.1e13/std::sqrt(n),1e8));
        const double b=1.52e18*std::sqrt((1/molar[q]+1/mean)*T);         // Banks & Kockarts 1973
        const double drift=b*(mean-molar[q])*amu*in.gravity/(kB*T);       // > 0: light gases rise
        if (i==layers-1) { if ((q==H || q==H2) && in.hydrogenEscape) up[q][i]=drift; continue; }   // diffusion-limited escape
        const double d=(eddy*n+b)/(0.5*(dz[i]+dz[j]));
        up[q][i]=d+drift/2; dn[q][i]=d-drift/2;
    }
    // ---- integration ------------------------------------------------------------------
    Rates J;
    std::vector<Block> X(layers);
    std::vector<std::array<double,species>> F(layers), y(layers);
    auto fixed=[&](int i,int q) { return (q==H2O && i<in.trap) || (i==0 && in.ground[q].held>=0); };
    double dt=1e-3;
    int rejected=0;
    for (s.steps=0;s.steps<maxSteps && s.seconds<untilSeconds;++s.steps) {
        if (rejected==0) photolysis(in,s,dz,J);
        double worst=0;
        for (int i=0;i<layers;++i) {
            Block A{};
            auto& f=s.mix[i];
            auto& R=F[i];
            R.fill(0);
            const double n=s.density[i], nz=n*dz[i];
            auto react=[&](double rate,double da,double db,int ra,int rb,const int* out,int count) {
                auto put=[&](int q,double sign) {
                    if (q<0) return;
                    R[q]+=sign*rate;
                    if (ra>=0) A[q][ra]-=sign*da;
                    if (rb>=0) A[q][rb]-=sign*db;
                };
                put(ra,-1); put(rb,-1);
                for (int c=0;c<count;++c) put(out[c],1);
            };
            for (std::size_t r=0;r<list.size();++r) {
                const auto& x=list[r];
                const double v=k[r][i];
                if (x.r2==M) react(v*f[x.r1],v,0,x.r1,none,x.out.data(),4);
                else if (x.r2==N2) { const double fn=std::max(1-f[CO2]-f[O2],0.0); react(v*n*fn*f[x.r1],v*n*fn,0,x.r1,none,x.out.data(),4); }
                else react(v*n*f[x.r1]*f[x.r2],v*n*f[x.r2],v*n*f[x.r1],x.r1,x.r2,x.out.data(),4);
            }
            for (int c=0;c<channels;++c) react(J[c][i]*f[photo[c].parent],J[c][i],0,photo[c].parent,none,photo[c].out.data(),3);
            // Broad visible photolysis, not in the table: NO3 (JPL), HCO (Pinto et al. 1980), HNO (Cox 1974).
            const double day=0.5*in.visible;
            constexpr int no3a[]={NO2,O}, no3b[]={NO,O2}, hco[]={H,CO}, hno[]={NO,H};
            react(0.16*day*f[NO3],0.16*day,0,NO3,none,no3a,2); react(0.02*day*f[NO3],0.02*day,0,NO3,none,no3b,2);
            react(1e-2*f[HCO],1e-2,0,HCO,none,hco,2); react(1.7e-3*day*f[HNO],1.7e-3*day,0,HNO,none,hno,2);
            for (int q=0;q<species;++q) {
                const double w=wash[i]*soluble[q];
                R[q]-=w*f[q]; A[q][q]+=w;
                const double u=up[q][i]/nz;
                R[q]-=u*f[q]; A[q][q]+=u;
                if (i<layers-1) R[q]+=dn[q][i]/nz*s.mix[i+1][q];
                if (i>0) { const double d=dn[q][i-1]/nz; R[q]-=d*f[q]; A[q][q]+=d; R[q]+=up[q][i-1]/nz*s.mix[i-1][q]; }
                if (q==O && i==layers-1 && in.oxygenEscape>0) { const double e=in.oxygenEscape/std::max(f[O],1e-6)/nz; R[O]-=e*f[O]; A[O][O]+=e; }
                if (i==0) { const double v=in.ground[q].deposition/dz[0]; R[q]+=in.ground[q].flux/nz-v*f[q]; A[q][q]+=v; }
            }
            for (int q=0;q<species;++q) {
                A[q][q]+=1/dt;
                if (fixed(i,q)) {
                    A[q].fill(0); A[q][q]=1; R[q]=0;
                    if (q==CO2 && in.carbonClosed) { A[q][CO]=1; R[q]=in.ground[CO2].held-f[CO2]-f[CO]; }
                }
            }
            // Forward elimination of the block tridiagonal system.
            if (i>0) for (int q=0;q<species;++q) {
                if (fixed(i,q)) continue;
                const double lower=up[q][i-1]/nz;                          // -lower is the sub-diagonal
                R[q]+=lower*y[i-1][q];
                for (int c=0;c<species;++c) A[q][c]-=lower*X[i-1][q][c];
            }
            invert(A);
            for (int q=0;q<species;++q) {
                double v=0;
                for (int c=0;c<species;++c) v+=A[q][c]*R[c];
                y[i][q]=v;
            }
            if (i<layers-1) for (int q=0;q<species;++q) for (int c=0;c<species;++c) X[i][q][c]=fixed(i,c) ? 0.0 : A[q][c]*dn[c][i]/nz;
        }
        for (int i=layers-2;i>=0;--i) for (int q=0;q<species;++q) {
            double v=0;
            for (int c=0;c<species;++c) v+=X[i][q][c]*y[i+1][c];
            y[i][q]+=v;
        }
        for (int i=0;i<layers;++i) for (int q=0;q<species;++q) if (s.mix[i][q]>1e-12) worst=std::max(worst,std::fabs(y[i][q])/s.mix[i][q]);
        if (worst>1.5 && dt>1e-6) { dt*=0.25; ++rejected; continue; }
        rejected=0;
        for (int i=0;i<layers;++i) for (int q=0;q<species;++q) s.mix[i][q]=std::max(s.mix[i][q]+y[i][q],1e-40);
        s.seconds+=dt;
        if (worst<1e-5 && dt>1e14) { s.steady=true; break; }
        dt*=std::clamp(0.35/std::max(worst,1e-9),0.3,3.0);
        dt=std::min(dt,untilSeconds);
    }
    s.steady=s.steady || s.seconds>=untilSeconds;
    // ---- budgets ------------------------------------------------------------------------
    photolysis(in,s,dz,J);
    for (int q=0;q<species;++q) {
        s.surface[q]=s.mix[0][q];
        s.escape[q]=up[q][layers-1]*s.mix[layers-1][q];
        if (q==O) s.escape[q]+=in.oxygenEscape;
        s.deposited[q]=in.ground[q].deposition*s.density[0]*s.mix[0][q];
        s.supplied[q]=in.ground[q].flux;
        for (int i=0;i<layers;++i) {
            const double nz=s.density[i]*dz[i];
            s.column[q]+=nz*s.mix[i][q];
            s.washed[q]+=nz*wash[i]*soluble[q]*s.mix[i][q];
        }
    }
    // What holding a gas at the ground costs: everything the air destroys, loses
    // to space, to the ground and to rain, minus what it makes itself.
    for (int i=0;i<layers;++i) {
        const auto& f=s.mix[i];
        const double n=s.density[i], nz=n*dz[i];
        auto add=[&](double rate,int ra,int rb,const int* out,int count) {
            if (ra>=0) s.made[ra]-=rate;
            if (rb>=0) s.made[rb]-=rate;
            for (int c=0;c<count;++c) if (out[c]>=0) s.made[out[c]]+=rate;
        };
        for (std::size_t r=0;r<list.size();++r) {
            const auto& x=list[r];
            const double other=x.r2==M ? 1 : x.r2==N2 ? n*std::max(1-f[CO2]-f[O2],0.0) : n*f[x.r2];
            add(nz*k[r][i]*f[x.r1]*other,x.r1,x.r2,x.out.data(),4);
        }
        for (int c=0;c<channels;++c) add(nz*J[c][i]*f[photo[c].parent],photo[c].parent,none,photo[c].out.data(),3);
        const double day=0.5*in.visible;
        constexpr int no3a[]={NO2,O}, no3b[]={NO,O2}, hco[]={H,CO}, hno[]={NO,H};
        add(nz*0.16*day*f[NO3],NO3,none,no3a,2); add(nz*0.02*day*f[NO3],NO3,none,no3b,2);
        add(nz*1e-2*f[HCO],HCO,none,hco,2); add(nz*1.7e-3*day*f[HNO],HNO,none,hno,2);
    }
    for (int q=0;q<species;++q) if (in.ground[q].held>=0) s.supplied[q]=s.escape[q]+s.deposited[q]+s.washed[q]-s.made[q];
    for (int i=0;i<layers;++i) {
        const double nz=s.density[i]*dz[i];
        s.co2Photolysis+=nz*(J[6][i]+J[7][i])*s.mix[i][CO2];
        s.h2oPhotolysis+=nz*(J[4][i]+J[5][i])*s.mix[i][H2O];
    }
    return s;
}
} // namespace aiverse::genesis::exoplanet::photochem
