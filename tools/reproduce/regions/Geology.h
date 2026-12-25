// GPU-TWIN: exempt — optional offline reference calculation.
// Science S10. See docs/regions-geology.md and geology-protocol.json.
#pragma once
#include <array>
#include <cmath>
#include <stdexcept>

namespace regions::geology {
struct Event {
    const char* id;
    double ageMa,durationKyr,deltaK,lightFraction;
    double targetLoss; // report only, never used to force the model
};
inline constexpr std::array<Event,5> events{{
    {"ordovician",442.67,227.291714,-8.395416,1,.60},
    {"devonian",372.2,90.038781,-5.243779,1,.57},
    {"permian",251.9,87.401435,9.445458,1,.82},
    {"triassic",201.3,374.227215,7.402822,1,.53},
    {"kpg",66,121.026427,-5.233276,.01,.47}
}};

struct Environment {
    double ageMa,co2Ppm,o2Pct,tempC,oxygenMgL,pH;
};

namespace detail {
struct Knot { double age,co2,oxygen,tempK,altOxygen,altTempK; };
inline constexpr std::array<Knot,6> knots{{
    {0,280,20.95,288.15,20.95,288.15},
    {100,1000,20,288.3,30,288.6},
    {200,1000,15,287.9,20,288.1},
    {300,1000,30,288.6,30,288.6},
    {400,2000,15,291.6,10,291.1},
    {500,3000,15,292.7,5,292.8}
}};
inline constexpr double salinity=35,alkalinity=.0022;

// Garcia & Gordon (1992), ml STP/L, 1 atm. Scale by dry-air oxygen
// fraction relative to modern air at the same salinity and temperature.
inline double saturation(double t,double oxygenPct) {
    const double x=std::log((298.15-t)/(273.15+t));
    const double a=2.00907+x*(3.22014+x*(4.05010+x*(4.94457+x*(-.256847+x*3.88767))));
    const double b=-.00624523+x*(-.00737614+x*(-.0103410-x*.00817083));
    return 1.42903*std::exp(a+salinity*(b-.000000488682*salinity))*(oxygenPct/20.95);
}

struct Carbonate { double co2,k1,k2; };
inline Carbonate carbonate(double t,double ppm) {
    // Weiss (1974), mol/(kg atm), then Lueker et al. (2000), total scale.
    const double T=t+273.15, u=T/100, S=salinity;
    const double k0=std::exp(-60.2409+93.4517/u+23.3585*std::log(u)
                             +S*(.023517+u*(-.023656+.0047036*u)));
    const double p1=3633.86/T-61.2172+9.67770*std::log(T)-.011555*S+.0001152*S*S;
    const double p2=471.78/T+25.9290-3.16967*std::log(T)-.01781*S+.0001122*S*S;
    return {k0*ppm*1e-6,std::pow(10.,-p1),std::pow(10.,-p2)};
}
} // namespace detail

inline Environment atTemperature(const Environment& source,double tempC) {
    if (!(tempC>=0 && tempC<=40 && source.co2Ppm>0 && std::isfinite(source.co2Ppm) &&
          source.o2Pct>=0 && source.o2Pct<=100))
        throw std::invalid_argument("geology: invalid parcel");
    const auto c=detail::carbonate(tempC,source.co2Ppm);
    // Positive root of A H² = K1 CO2 (H + 2 K2) at fixed carbonate alkalinity.
    const double x=c.k1*c.co2/detail::alkalinity;
    const double h=.5*(x+std::sqrt(x*(x+8*c.k2)));
    return {source.ageMa,source.co2Ppm,source.o2Pct,tempC,
            detail::saturation(tempC,source.o2Pct),-std::log10(h)};
}

inline Environment evaluate(double ageMa,bool copse=false) {
    if (!(ageMa>=0 && ageMa<=500)) throw std::invalid_argument("geology: age outside 0-500 Ma");
    const auto i=ageMa==500 ? 4 : static_cast<int>(ageMa/100);
    const auto& a=detail::knots[i];
    const auto& b=detail::knots[i+1];
    const double w=(ageMa-a.age)/(b.age-a.age);
    const auto mix=[w](double l,double r) { return l+(r-l)*w; };
    const double oxygen=copse ? mix(a.altOxygen,b.altOxygen) : mix(a.oxygen,b.oxygen);
    const double tempK=copse ? mix(a.altTempK,b.altTempK) : mix(a.tempK,b.tempK);
    return atTemperature({ageMa,mix(a.co2,b.co2),oxygen,0,0,0},tempK-273.15);
}

inline void verify() {
    const auto check=[](bool pass) {
        if (!pass) throw std::runtime_error("geology: air-water equilibrium");
    };
    const auto now=evaluate(0);
    check(std::abs(atTemperature(now,10).oxygenMgL/1.42903-6.31)<.005);
    check(evaluate(500,true).o2Pct==5 && evaluate(300).o2Pct==30 &&
          evaluate(450).co2Ppm==2500 && now.co2Ppm==280);
    for (bool alt : {false,true}) for (int age=0;age<=500;age+=5) {
        const auto env=evaluate(age,alt);
        const auto c=detail::carbonate(env.tempC,env.co2Ppm);
        const double h=std::pow(10.,-env.pH);
        check(std::abs(c.co2*c.k1/h*(1+2*c.k2/h)/detail::alkalinity-1)<1e-12);
        auto high=env;
        high.co2Ppm*=2;
        check(atTemperature(high,env.tempC).pH<env.pH && env.oxygenMgL>0 &&
              atTemperature(env,0).oxygenMgL>atTemperature(env,40).oxygenMgL);
    }
    for (const auto& event:events) {
        const auto initial=evaluate(event.ageMa);
        const auto forced=atTemperature(initial,initial.tempC+event.deltaK);
        check((forced.oxygenMgL-initial.oxygenMgL)*event.deltaK<0 &&
              forced.co2Ppm==initial.co2Ppm && std::isfinite(forced.pH));
    }
}
} // namespace regions::geology
