#pragma once
// The gases a transmission spectrum sees above a hydrogen air: CH4, CO, CO2,
// H2O and NH3 from the planet's mass, its light and its interior heat, never
// from the spectrum itself (docs/validation.md compares them with JWST).
//
//   metals     the envelope's metal enrichment from the mass of the planet:
//              Z_p / Z_star = 9.7 (M / M_jup)^-0.45 (Thorngren et al. 2016,
//              interiors of transiting giants), the star taken as solar;
//              C, N, O in the Sun's ratios (Asplund et al. 2009)
//   profile    grey Milne-Eddington air T^4 = 3/4 T_eff^4 (tau + 2/3),
//              T_eff^4 = T_eq^4 + T_int^4, collision-induced opacity tau =
//              (P / P_1)^2 with P_1 = 0.1 bar; below the depth where that
//              gradient passes the H2 adiabat (R / c_p = 2/7), the adiabat
//   quench     mixing (K_zz = 1e8 cm2/s, an assumption) against the chemical
//              lifetimes of CO -> CH4 and N2 -> NH3 (Zahnle & Marley 2014): the
//              deep, hot equilibrium where chemistry stops keeping up is what
//              rises to the upper air
//   equilibrium  CO + 3 H2 = CH4 + H2O, CO + H2O = CO2 + H2, N2 + 3 H2 = 2 NH3
//              with JANAF free energies of formation, ideal gas
//   cold trap  water above its coldest saturated level (ice or liquid)
//   ocean      under a hycean layer the gases meet a liquid ocean as deep as
//              water stays liquid (ice VI/VII below): Henry's law takes the
//              soluble ones (NH3, CO2) out of the air (Sander 2015); at the
//              ocean's temperature, without a hot interior, the gases sit in
//              equilibrium at the surface
//
// Doubles with +, -, *, /, sqrt and the portable exp/log of DetMath.h.
#include "DetMath.h"
#include <algorithm>
#include <cmath>

namespace aiverse::genesis::exoplanet::envelope {
using dmath::exp;
using dmath::log;
inline double powd(double x,double y) { return exp(y*log(x)); }

namespace ref {
inline constexpr const char* thorngren16="Thorngren et al. 2016, ApJ 831, 64: the mass-metallicity relation of giant planets, Z_p/Z_* = 9.7 M^-0.45";
inline constexpr const char* asplund09="Asplund et al. 2009, ARA&A 47, 481: the Sun's C, N and O";
inline constexpr const char* zahnle14="Zahnle & Marley 2014, ApJ 797, 41: CO-CH4 and N2-NH3 quenching in cool hydrogen atmospheres";
inline constexpr const char* janaf98="Chase 1998, NIST-JANAF Thermochemical Tables (4th ed.): free energies of formation";
inline constexpr const char* guillot10="Guillot 2010, A&A 520, A27: grey irradiated atmospheres";
inline constexpr const char* sander15="Sander 2015, ACP 15, 4399: Henry's law constants of gases in water";
inline constexpr const char* wagner11="Wagner et al. 2011, J. Phys. Chem. Ref. Data 40, 043103: melting of ice VI and VII";
}

// Free energies of formation, kJ/mol, NIST-JANAF, at the temperatures below;
// linear between them (they are close to linear in T), held outside.
inline constexpr double gridK[]={298.15,400,500,600,700,800,900,1000,1200,1500,2000};
inline constexpr double gCH4[]={-50.768,-42.054,-32.741,-22.887,-12.643,-2.115,8.616,19.492,41.524,74.918,130.802};
inline constexpr double gCO[]={-137.163,-146.338,-155.414,-164.486,-173.518,-182.497,-191.416,-200.275,-217.819,-243.740,-286.034};
inline constexpr double gCO2[]={-394.389,-394.675,-394.939,-395.182,-395.398,-395.586,-395.748,-395.886,-396.098,-396.288,-396.333};
inline constexpr double gH2O[]={-228.582,-223.901,-219.051,-214.007,-208.812,-203.496,-198.083,-192.590,-181.425,-164.376,-135.528};
inline constexpr double gNH3[]={-16.367,-5.941,4.800,15.879,27.190,38.662,50.247,61.910,85.373,120.696,179.447};
inline double gibbs(const double* g,double T) {
    constexpr int n=11;
    if (T<=gridK[0]) return g[0]+(T-gridK[0])*(g[1]-g[0])/(gridK[1]-gridK[0]);
    for (int i=1;i<n;++i) if (T<=gridK[i]) return g[i-1]+(T-gridK[i-1])*(g[i]-g[i-1])/(gridK[i]-gridK[i-1]);
    return g[n-1]+(T-gridK[n-1])*(g[n-1]-g[n-2])/(gridK[n-1]-gridK[n-2]);
}
inline constexpr double R=8.314462618e-3;   // kJ/mol/K
// CO + 3 H2 = CH4 + H2O (bar^-2); CO + H2O = CO2 + H2; N2 + 3 H2 = 2 NH3 (bar^-2).
inline double kMethane(double T) { return exp(-(gibbs(gCH4,T)+gibbs(gH2O,T)-gibbs(gCO,T))/(R*T)); }
inline double kShift(double T) { return exp(-(gibbs(gCO2,T)-gibbs(gCO,T)-gibbs(gH2O,T))/(R*T)); }
inline double kAmmonia(double T) { return exp(-2*gibbs(gNH3,T)/(R*T)); }

// The Sun's atoms per hydrogen atom (Asplund et al. 2009) and helium per H2.
inline constexpr double solarC=2.69e-4, solarO=4.90e-4, solarN=6.76e-5, heliumPerH2=0.17;

// Mole fractions of the whole gas (H2, He and the rest).
struct Gas { double h2=1, ch4=0, co=0, co2=0, h2o=0, nh3=0, n2=0; };

// Equilibrium of C, O and N in hydrogen at T (K) and P (bar). c, o, n: atoms
// per H2 molecule; water: if >= 0, the H2O mole fraction is held there (an
// ocean below) instead of following the oxygen.
inline Gas equilibrium(double T,double P,double c,double o,double n,double water=-1) {
    Gas g;
    const double k1=kMethane(T), k2=kShift(T), k3=kAmmonia(T);
    double sum=1+heliumPerH2+c+o+n;   // moles per mole of H2, refined below
    double yH2O=0, yCO=0, yCO2=0, yCH4=0, yNH3=0, yN2=0;
    for (int pass=0;pass<6;++pass) {
        const double xh2=1/sum;
        // y: moles per mole of H2. CH4 H2O / CO = K1 P^2 xH2^3 sum.
        const double a=k1*P*P*xh2*xh2*xh2*sum;
        if (water>=0) {
            yH2O=water*sum;
            // Carbon only: CH4 = A CO / H2O, CO2 = K2 CO H2O.
            yCO=c/(1+a/std::max(yH2O,1e-30)+k2*yH2O);
            yCH4=a*yCO/std::max(yH2O,1e-30);
            yCO2=k2*yCO*yH2O;
        } else {
            // Bisection on CO: H2O from oxygen, CO2 from the shift, CH4 the rest.
            double lo=0, hi=std::min(c,o);
            for (int i=0;i<80;++i) {
                const double co=(lo+hi)/2;
                const double h2o=(o-co)/(1+2*k2*co), co2=k2*co*h2o, ch4=c-co-co2;
                if (ch4<0 || ch4*h2o<a*co) hi=co; else lo=co;
            }
            yCO=(lo+hi)/2;
            yH2O=(o-yCO)/(1+2*k2*yCO);
            yCO2=k2*yCO*yH2O;
            yCH4=std::max(c-yCO-yCO2,0.0);
        }
        // NH3^2 / N2 = K3 P^2 / sum^2, NH3 + 2 N2 = n.
        const double b=k3*P*P/(sum*sum);
        yNH3=(-b/2+std::sqrt(b*b/4+2*b*n))/2;
        yNH3=std::min(yNH3,n);
        yN2=(n-yNH3)/2;
        sum=1+heliumPerH2+yH2O+yCO+yCO2+yCH4+yNH3+yN2;
    }
    g.h2=1/sum; g.ch4=yCH4/sum; g.co=yCO/sum; g.co2=yCO2/sum; g.h2o=yH2O/sum; g.nh3=yNH3/sum; g.n2=yN2/sum;
    return g;
}

// Water's saturation pressure (Pa) over ice below 273.16 K, over liquid above.
inline double saturationPa(double T) {
    const double L=T<273.16 ? 2.834e6 : 2.501e6;
    return 611.657*exp(L/461.5*(1/273.16-1/T));
}

struct Input {
    double massEarth=1, gravityG=1, equilibriumK=255, internalK=40;
    bool hycean=false;
    double surfaceK=288, surfacePa=1e5;   // the ocean's top under a hycean layer
    double kzz=1e8;                         // cm2/s
};
struct Result {
    double metallicity=1;                   // x solar
    double quenchCarbonK=0, quenchCarbonBar=0, quenchNitrogenK=0, quenchNitrogenBar=0;
    double coldTrapK=0, coldTrapBar=0;
    double oceanKm=0;                       // liquid ocean under a hycean layer
    Gas upper;                              // above the cold trap, as a spectrum sees it
};

inline Result chemistry(const Input& in) {
    Result r;
    const double mj=in.massEarth/317.83;
    r.metallicity=std::clamp(9.7*powd(mj,-0.45),1.0,1000.0);
    const double c=2*solarC*r.metallicity, o=2*solarO*r.metallicity, n=2*solarN*r.metallicity;   // per H2
    const double g=9.80665*in.gravityG;
    // The grey profile: T^4 = 3/4 Teff^4 (tau + 2/3), tau = (P / 0.1 bar)^2.
    const double teff4=powd(in.equilibriumK,4)+powd(std::max(in.internalK,1.0),4);
    const double kappa=2.0/7;
    // Radiative gradient d ln T / d ln P = 1/2 tau / (tau + 2/3) passes 2/7 at tau = 8/9.
    const double tauRcb=8.0/9, pRcb=0.1*std::sqrt(tauRcb);
    auto temperature=[&](double P) {
        if (P<=pRcb) return std::sqrt(std::sqrt(0.75*teff4*((P/0.1)*(P/0.1)+2.0/3)));
        const double tr=std::sqrt(std::sqrt(0.75*teff4*(tauRcb+2.0/3)));
        return tr*powd(P/pRcb,kappa);
    };
    const double mu=2.3, kB=1.380649e-23, mH=1.6605e-27;
    auto mixing=[&](double T) { const double H=kB*T/(mu*mH*g)*100; return H*H/in.kzz; };   // s
    Gas deep;
    if (!in.hycean) {
        // Down the profile from 0.01 bar until chemistry outpaces mixing.
        auto quench=[&](bool carbon,double& qT,double& qP) {
            for (int i=0;i<=120;++i) {
                const double P=0.01*powd(10.0,i/12.0), T=temperature(P);
                const double chem=carbon ? 1.5e-6/P*powd(r.metallicity,-0.7)*exp(42000/T) : 1.0e-7/P*exp(52000/T);
                qT=T; qP=P;
                if (chem<mixing(T)) return;
            }
        };
        quench(true,r.quenchCarbonK,r.quenchCarbonBar);
        quench(false,r.quenchNitrogenK,r.quenchNitrogenBar);
        const Gas atC=equilibrium(r.quenchCarbonK,r.quenchCarbonBar,c,o,n);
        const Gas atN=equilibrium(r.quenchNitrogenK,r.quenchNitrogenBar,c,o,n);
        deep=atC; deep.nh3=atN.nh3; deep.n2=atN.n2;
        // Cold trap: the lowest saturated share of water above the quench.
        double best=1, bestP=0, bestT=0;
        for (int i=0;i<=96;++i) {
            const double P=1e-4*powd(10.0,i/12.0);
            if (P>r.quenchCarbonBar) break;
            const double T=temperature(P), x=saturationPa(T)/(P*1e5);
            if (x<best) { best=x; bestP=P; bestT=T; }
        }
        if (deep.h2o>best) { deep.h2o=best; r.coldTrapBar=bestP; r.coldTrapK=bestT; }
    } else {
        // Ocean below: water vapour at saturation, carbon in equilibrium at the
        // surface, then the soluble gases dissolved.
        const double P=in.surfacePa/1e5, T=in.surfaceK;
        const double water=std::min(saturationPa(T)/in.surfacePa,0.95);
        deep=equilibrium(T,P,c,o,n,water);
        // Liquid down to ice VI / VII: melting 0.632 GPa at 273 K, 2.216 GPa at
        // 355 K (Wagner et al. 2011), linear between and beyond.
        const double melt=(0.632+(T-273.31)*(2.216-0.632)/(355-273.31))*1e9;
        r.oceanKm=std::max(melt,0.0)/(1000*g)/1000;
        const double waterKg=std::max(melt,0.0)/g;               // per m2
        const double airMol=in.surfacePa/(g*mu*1e-3);               // per m2
        // Henry's law at 298 K, mol/kg/bar (Sander 2015), and van 't Hoff with d ln H / d(1/T).
        // Dissolved over airborne moles of a gas: H waterKg p_i / (x_i airMol) = H waterKg P / airMol.
        auto dissolved=[&](double h298,double slope) { return h298*exp(slope*(1/T-1/298.15))*waterKg*P/airMol; };
        deep.nh3/=1+dissolved(59,4200);
        deep.co2/=1+dissolved(0.034,2400);
        deep.ch4/=1+dissolved(0.0014,1600);
        // Above the clouds the vapour freezes out at the skin temperature.
        const double skin=in.equilibriumK*powd(2.0,-0.25);
        const double topP=0.01;
        r.coldTrapK=skin; r.coldTrapBar=topP;
        deep.h2o=std::min(deep.h2o,saturationPa(skin)/(topP*1e5));
    }
    // Renormalise what the spectrum sees (water frozen out below).
    const double rest=deep.h2+deep.ch4+deep.co+deep.co2+deep.h2o+deep.nh3+deep.n2;
    const double he=heliumPerH2*deep.h2;
    const double total=rest+he;
    Gas u=deep;
    u.h2=deep.h2/total; u.ch4=deep.ch4/total; u.co=deep.co/total; u.co2=deep.co2/total; u.h2o=deep.h2o/total; u.nh3=deep.nh3/total; u.n2=deep.n2/total;
    r.upper=u;
    return r;
}
} // namespace aiverse::genesis::exoplanet::envelope
