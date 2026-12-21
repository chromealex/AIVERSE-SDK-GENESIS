#pragma once
// Acidity (pH) of a planet's surface ocean from the CO2 above it.
//
// CO2 dissolves (Henry), splits into HCO3- and CO3-- and frees H+. What holds
// the pH up is rock: water on it gathers calcium until calcite falls out.
// Three equations then fix the pH at a given CO2 pressure and temperature:
//
//   [Ca++][CO3--] = saturation x K(calcite)        the ocean touches rock
//   carbonate equilibria with the CO2 of the air   Plummer & Busenberg 1982
//   H+ + 2 Ca++ + residual = HCO3- + 2 CO3-- + OH-  charge balance
//
// `residual` is every other ion together (Na+, Mg++, K+ minus Cl-, SO4--), and
// nobody knows it for another planet. So the answer is an estimate with the
// residual and saturation of Earth's ocean, and a range: from a calcium-rich
// ocean just at saturation to one with no residual, ten times supersaturated.
// Soda oceans (more Na+ than Cl-, pH above 9) lie above the range.
//
// Where the ocean is so deep that high-pressure ice covers its floor, rock may
// not reach the water at all. Then there is no estimate, and the range starts
// at plain water under that CO2 (pH below 4 under 1 bar).
//
// Not judged: water under ice (cut off from the air), hydrogen airs (their
// ammonia is a base), acids from volcanoes (SO2, HCl), air without CO2.
// Fugacity is taken as pressure: ~5 % off at 10 bar, 0.02 in pH.
#include "DetMath.h"
#include "Exoplanet.h"
#include <algorithm>
#include <cmath>
#include <string>

namespace aiverse::genesis::exoplanet::ocean {

namespace ref {
inline constexpr const char* plummer82="Plummer & Busenberg 1982, Geochim. Cosmochim. Acta 46, 1011: CO2 and calcite equilibria, 0-90 C, https://pubs.usgs.gov/publication/70011789";
inline constexpr const char* krissansen18="Krissansen-Totton et al. 2018, PNAS 115, 4105: climate and ocean pH of the early Earth, doi:10.1073/pnas.1721296115";
inline constexpr const char* jiang19="Jiang et al. 2019, Scientific Reports 9, 18624: surface ocean pH 8.07 in 2000, doi:10.1038/s41598-019-55039-4";
inline constexpr const char* kite18="Kite & Ford 2018, ApJ 864, 75: habitability of exoplanet waterworlds, arXiv:1801.00748";
}

// Equilibrium constants at T (activities, mol/kg, atm; valid 0-90 C).
struct Constants { double henry, k1, k2, calcite, water; };
inline double tenTo(double x) { return dmath::exp(x*2.302585092994045684); }
inline Constants constants(double T) {
    const double l=dmath::log(T)/2.302585092994045684;
    return {tenTo(108.3865+0.01985076*T-6919.53/T-40.45154*l+669365/(T*T)),
            tenTo(-356.3094-0.06091964*T+21834.37/T+126.8339*l-1684915/(T*T)),
            tenTo(-107.8871-0.03252849*T+5151.79/T+38.92561*l-563713.9/(T*T)),
            tenTo(-171.9065-0.077993*T+2839.319/T+71.595*l),
            tenTo(-4470.99/T+6.0875-0.01706*T)};       // Harned & Owen: 1e-14 at 25 C
}

struct Water {
    bool calcite=true;               // touches rock: calcite sets the calcium
    double saturation=1;             // [Ca][CO3] over calcite's solubility product
    double residual=0;               // mol charge/kg of all other ions, positive minus negative
    double ionic=0;                  // ionic strength, mol/kg; 0: from the carbonate system alone
};
// Earth's surface sea water: calcium 10.3 mmol/kg, alkalinity 2.3 meq/kg, five
// times supersaturated.
inline constexpr Water seaWater{true,5,0.0023-2*0.0103,0.7};
inline constexpr Water calciumRich{true,1,-0.2,0.7};       // ~100 mmol/kg of calcium
inline constexpr Water balanced{true,10,0,0.7};
inline constexpr Water plain{false,0,0,0};

struct State { double pH=unknown, calcium=0, alkalinity=0; };

// pH = -log10 of the H+ activity. co2Pa > 0; T is held inside 0-90 C.
inline State solve(double T,double co2Pa,const Water& w) {
    T=std::clamp(T,273.15,363.15);
    const auto k=constants(T);
    const double p=co2Pa/101325, t=T-273.15;
    const double dielectric=87.74-0.40008*t+9.398e-4*t*t-1.41e-6*t*t*t;    // Malmberg & Maryott 1956
    const double e=dielectric*T, debye=1.82e6/(e*std::sqrt(e));
    State s;
    double ionic=w.ionic>0 ? w.ionic : 1e-3;
    for (int round=0;round<(w.ionic>0 ? 1 : 40);++round) {
        // Davies activity coefficients.
        const double root=std::sqrt(ionic), f=root/(1+root)-0.3*ionic;
        const double g1=tenTo(-debye*f), g2=tenTo(-4*debye*f);
        double lo=0, hi=14, h=0, hco3=0, co3=0, ca=0;
        for (int i=0;i<60;++i) {
            const double m=(lo+hi)/2;
            const double a=tenTo(-m);
            h=a/g1; hco3=k.k1*k.henry*p/a/g1; co3=k.k2*k.k1*k.henry*p/(a*a)/g2;
            ca=w.calcite ? w.saturation*k.calcite/(co3*g2)/g2 : 0;
            (h+2*ca+w.residual>hco3+2*co3+k.water/a/g1 ? lo : hi)=m;
        }
        s={lo,ca,hco3+2*co3};
        if (w.ionic<=0) ionic=0.5*(h+hco3+4*co3+4*ca);
    }
    return s;
}

// Pressure at which water at T freezes into high-pressure ice (VI, above 355 K
// VII): IAPWS R14-08 (2011). Below 0 C the ice VI triple point.
inline double floorIcePa(double T) {
    T=std::max(T,273.31);
    if (T<355) return 632.4e6*(1-1.07476*(1-dmath::pow(T/273.31,4.6)));
    return 2.216e9;
}

struct Acidity {
    bool judged=false;
    bool rock=true;                  // the ocean floor is rock, not high-pressure ice
    double estimate=unknown;         // with Earth's other ions; none without rock
    double low=unknown, high=unknown;
    double floorPa=0;                // pressure of the water on its floor
    std::string why;                 // why it is not judged
};

inline Acidity acidity(const Planet& p) {
    Acidity a;
    if (!p.liquidWater) { a.why="no liquid water at the surface"; return a; }
    double hydrogen=0;
    for (const auto& q : p.quantities) if (std::string(q.key)=="hydrogenPpm") hydrogen=q.value;
    if (hydrogen>1e4) { a.why="a hydrogen air may carry ammonia, a base"; return a; }
    const double co2=value(p,"pressurePa")*value(p,"carbonDioxidePpm")*1e-6;
    if (!(co2>1e-2)) { a.why="no CO2 in the air"; return a; }
    const double T=value(p,"surfaceK"), g=value(p,"gravityG"), radius=value(p,"radiusEarth");
    // Earth's 1.4e21 kg of water spread evenly press with 27 MPa.
    a.floorPa=1.4e21*value(p,"waterOceans")/(4*detail::pi*6.371e6*6.371e6*radius*radius)*9.807*g;
    a.judged=true;
    a.rock=a.floorPa<floorIcePa(T);
    a.high=solve(T,co2,balanced).pH;
    if (a.rock) { a.estimate=solve(T,co2,seaWater).pH; a.low=solve(T,co2,calciumRich).pH; }
    else a.low=solve(T,co2,plain).pH;
    return a;
}
} // namespace aiverse::genesis::exoplanet::ocean
