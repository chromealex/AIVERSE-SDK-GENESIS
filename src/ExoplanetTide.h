#pragma once
// Tidal heating of a rocky planet on an eccentric orbit, in thermal equilibrium.
//
// A locked planet on an eccentric orbit is flexed once per orbit. How much of that work turns
// into heat depends on the mantle's temperature, and the temperature on how much heat convection
// removes. Following Barr, Dobos & Kiss 2018 (A&A 613, A37; Dobos et al. 2019 for the same model),
// the heat is the one where the two agree on the stable branch:
//
//   tide        E = -(21/2) Im(k2) R^5 w^5 e^2 / G, w = 2 pi / P (synchronous rotation, e << 1),
//               flux = E / (4 pi R^2)
//   Maxwell     -Im(k2) = 57 eta w / (4 rho g R [1 + (1 + 19 mu / (2 rho g R))^2 eta^2 w^2 / mu^2])
//   rock        below the solidus (1600 K): mu = 50 GPa, eta = 2.13e6 exp(333 kJ/mol / R T) Pa s;
//               to the breakdown (1800 K): mu = 10^(8.2e4 / T - 40.6), eta x exp(-B f),
//               B = 25 (the middle of their 10-40), f = melt share linear to the liquidus (2000 K);
//               above: mu = 1e-7 Pa, eta = 1e-7 exp(4e4 / T) (1.35 f - 0.35)^-2.5 (Einstein-Roscoe)
//   convection  F = 0.53 (Q / R T^2)^(-4/3) (rho g alpha k^3 / (kappa eta))^(1/3),
//               k = 3.2 W/m/K, alpha = 3e-5 /K, c_p = 1200 J/kg/K, kappa = k / (rho c_p)
//   equilibrium the hottest mantle temperature where tidal heat falls below convective loss
//               with rising temperature (stable: hotter -> softer -> less tide, more convection);
//               none (an unstable crossing only, or none) -> no tidal heating, as in their g and h.
//
// The rheology is the mantle's alone: the iron core is left out of the averages (Barr et al.
// average it in by volume). With the core in, Io has no stable state below the breakdown; without
// it, Io comes to 1673 K and 0.37 W/m^2 against their 1671 K and 0.38 W/m^2, and their TRAPPIST-1
// table (planets b-f) within 18 % (tests/Exoplanet.cpp). Both they and this model put Io below
// its observed ~2 W/m^2 (Lainey et al. 2009): a whole-mantle Maxwell average misses a soft
// asthenosphere, so the flux is a floor rather than a best estimate.
//
// Ice shell over an ocean (shellTide, shell): the same eccentricity tide flexes a floating shell,
// whose warm base dissipates it. As in the S21 study (docs/shell.md, tools/reproduce/shell):
//   ice         Maxwell, mu = 3.5 GPa, eta = eta260 exp[(60 kJ/mol / R)(1/T - 1/260)],
//               eta260 = 1e14 Pa s (the middle of S21's 1e13-1e16)
//   shell tide  thin-membrane limit over a uniform ocean and a rigid interior (Beuthe 2015,
//               eqs 28, 42-44): Lambda = (24/11) mean(mu*) d / (rho_w g R^2), xi = 3 rho_w / (5 rho),
//               k2 = xi / (1 - xi + Lambda); power 10.5 (nR)^5 e^2 (-Im k2) / G
//   profile     conductive ice with the shell's own k = 2.5 W/m/K (ExoplanetSolvent.h), linear in T
//               from the surface to 273.15 K at the base; 64 equal cells
//   thickness   the thinnest d where k (273.15 - T_s) / d = basal heat + shell heat(d), the shell
//               heat counted as if released at its base, where most of it is (S21 distributes it;
//               a watt higher up displaces less basal heat, so this thins the shell slightly)
// The temperature profile is S21's (k = 566.8/T: ln T linear in depth) for weighting the cells,
// the thickness keeps the shell's 2.5 W/m/K, so a planet without the tide keeps its shell. With
// eta260 = 1e14 Europa at 19 and 29 km dissipates 291 and 422 GW, Enceladus at 14, 20 and 26 km
// 1.20, 0.87 and 0.67 GW, inside S21's ranges over its viscosities and salts (Europa 8-320 and
// 10-632 GW, Enceladus 0.02-1.8, 0.01-1.2 and 0.01-0.94 GW); Europa at 39 km gives 539 GW, above
// S21's 169, whose valid runs there exclude the two softest ices. Europa's own shell comes to
// 23 km. On an Earth-sized planet the membrane is stiff against its gravity and the shell's
// tide is small. Convection in thick shells is not modelled.
#include "DetMath.h"
#include <algorithm>
#include <cmath>

namespace aiverse::genesis::tide {

namespace ref {
inline constexpr const char* barr18="Barr, Dobos & Kiss 2018, A&A 613, A37: interior structure and tidal heating in the TRAPPIST-1 planets";
inline constexpr const char* beuthe15="Beuthe 2015, Icarus 258, 239: tidal Love numbers of membrane worlds (thin shell over an ocean)";
inline constexpr const char* lainey09="Lainey et al. 2009, Nature 459, 957: Io's tidal heat from its orbit, ~1e14 W";
}

inline constexpr double G=6.674e-11, Rgas=8.314;
inline constexpr double solidusK=1600, breakdownK=1800, liquidusK=2000;
inline constexpr double meltB=25, activationJ=333e3, eta0=2.13e6;
inline constexpr double conductivity=3.2, expansion=3e-5, heatCapacity=1200;

inline double melt(double T) { return T<=solidusK ? 0 : T>=liquidusK ? 1 : (T-solidusK)/(liquidusK-solidusK); }
inline double viscosity(double T) {
    if (T<breakdownK) return eta0*dmath::exp(activationJ/(Rgas*T)-(T<solidusK ? 0 : meltB*melt(T)));
    return 1e-7*dmath::exp(4e4/T)*dmath::pow(1.35*melt(T)-0.35,-2.5);
}
inline double rigidity(double T) {
    if (T<solidusK) return 50e9;
    if (T<breakdownK) return dmath::pow(10.0,8.2e4/T-40.6);
    return 1e-7;
}

struct Body { double massKg=0, radiusM=0, periodS=0, eccentricity=0; };

// -Im(k2) of a homogeneous Maxwell body at mantle temperature T.
inline double lag(const Body& b,double T) {
    const double w=2*3.14159265358979323846/b.periodS;
    const double rho=b.massKg/(4.0/3.0*3.14159265358979323846*b.radiusM*b.radiusM*b.radiusM);
    const double g=G*b.massKg/(b.radiusM*b.radiusM);
    const double eta=viscosity(T), mu=rigidity(T), rgr=rho*g*b.radiusM;
    const double s=1+19*mu/(2*rgr), x=eta*w/mu;
    return 57*eta*w/(4*rgr*(1+s*s*x*x));
}
inline double tidalFlux(const Body& b,double T) {
    const double w=2*3.14159265358979323846/b.periodS, r=b.radiusM, e=b.eccentricity;
    const double power=10.5*lag(b,T)*r*r*r*r*r*w*w*w*w*w*e*e/G;
    return power/(4*3.14159265358979323846*r*r);
}
inline double convectiveFlux(const Body& b,double T) {
    const double rho=b.massKg/(4.0/3.0*3.14159265358979323846*b.radiusM*b.radiusM*b.radiusM);
    const double g=G*b.massKg/(b.radiusM*b.radiusM);
    const double kappa=conductivity/(rho*heatCapacity);
    const double theta=activationJ/(Rgas*T*T);
    return 0.53*dmath::pow(theta,-4.0/3.0)*dmath::pow(rho*g*expansion*conductivity*conductivity*conductivity/(kappa*viscosity(T)),1.0/3.0);
}

struct Result {
    bool stable=false;
    double fluxW=0;      // tidal heat per m^2 of surface at the equilibrium (0 without one)
    double mantleK=0;    // the mantle's equilibrium temperature
    double lagK2=0;      // -Im(k2) there
};

// The stable equilibrium: scan 1 K steps from 1000 K to just below the liquidus, take the
// hottest crossing where tide - convection goes from positive to negative, bisect it.
inline Result equilibrium(const Body& b) {
    Result r;
    if (!(b.eccentricity>0) || !(b.massKg>0) || !(b.radiusM>0) || !(b.periodS>0)) return r;
    auto gap=[&](double T) { return tidalFlux(b,T)-convectiveFlux(b,T); };
    double lo=-1, prev=gap(1000);
    for (double T=1001;T<liquidusK;T+=1) {
        const double d=gap(T);
        if (prev>0 && d<=0) lo=T-1;
        prev=d;
    }
    if (lo<0) return r;
    double a=lo, c=lo+1;
    for (int i=0;i<50;++i) { const double m=(a+c)/2; if (gap(m)>0) a=m; else c=m; }
    r.stable=true;
    r.mantleK=(a+c)/2;
    r.fluxW=tidalFlux(b,r.mantleK);
    r.lagK2=lag(b,r.mantleK);
    return r;
}

// ---- tides inside an ice shell ---------------------------------------------------------------
inline constexpr double iceShear=3.5e9, iceEta260=1e14, iceActivationJ=60000, iceK=2.5, oceanRho=1000, meltK=273.15;
inline double iceViscosity(double T) { return iceEta260*dmath::exp(iceActivationJ/Rgas*(1/T-1.0/260)); }

// Tidal heat generated in a shell of thickness d (m) over an ocean, per m^2 of surface (W).
inline double shellTide(const Body& b,double d,double surfaceK) {
    if (!(b.eccentricity>0) || !(d>0) || !(b.radiusM>d) || !(surfaceK<meltK)) return 0;
    const double pi=3.14159265358979323846, w=2*pi/b.periodS, r=b.radiusM, e=b.eccentricity;
    const double rho=b.massKg/(4.0/3.0*pi*r*r*r), g=G*b.massKg/(r*r);
    const int n=64;
    double re=0, im=0;   // mean complex rigidity, convention exp(i w t): mu* = mu i x / (1 + i x)
    for (int j=0;j<n;++j) {
        const double T=surfaceK*dmath::pow(meltK/surfaceK,(j+.5)/n);   // k = 566.8/T: ln T linear in depth
        const double x=w*iceViscosity(T)/iceShear;
        re+=iceShear*x*x/(1+x*x)/n;
        im+=iceShear*x/(1+x*x)/n;
    }
    const double xi=.6*oceanRho/rho, c=(24.0/11)*d/(oceanRho*g*r*r);
    const double ar=1-xi+c*re, ai=c*im;                 // k2 = xi / (ar + i ai)
    const double lossK2=xi*ai/(ar*ar+ai*ai);            // -Im k2
    const double power=10.5*lossK2*r*r*r*r*r*w*w*w*w*w*e*e/G;
    return power/(4*pi*r*r);
}

struct Shell {
    double thicknessM=0;   // 0: no shell (surface at or above melting)
    double tideW=0;        // heat generated in the ice, per m^2 of surface
};
// The ice shell's thickness with its own tidal heat: basalW per m^2 comes from below.
inline Shell shell(const Body& b,double basalW,double surfaceK) {
    Shell s;
    if (!(surfaceK<meltK)) return s;
    const double cond=iceK*(meltK-surfaceK);
    auto gap=[&](double d) { return cond/d-std::max(basalW,1e-7)-shellTide(b,d,surfaceK); };
    // Scan thin to thick (1 m .. 1000 km), take the first crossing, bisect in log d.
    double lo=1, hi=-1;
    for (double d=1;d<=1e6;d*=1.25) { if (gap(d)<=0) { hi=d; break; } lo=d; }
    if (hi<0) { s.thicknessM=1e6; s.tideW=shellTide(b,1e6,surfaceK); return s; }
    for (int i=0;i<60;++i) { const double m=std::sqrt(lo*hi); if (gap(m)>0) lo=m; else hi=m; }
    s.thicknessM=std::sqrt(lo*hi);
    s.tideW=shellTide(b,s.thicknessM,surfaceK);
    return s;
}

} // namespace aiverse::genesis::tide
