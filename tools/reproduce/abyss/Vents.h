#pragma once

// GPU-TWIN: exempt — offline interval balances for the S19 reproduction experiment.
#include <algorithm>
#include <cmath>
#include <numbers>
#include <stdexcept>

namespace abyss::vent {
struct Environment {
    int id;  // Io, Europa, Ganymede, Callisto, Enceladus
    double radiusM,coreW,mantleW,radioW,liquidM,iceM,deepIceM,floorMPa,waterK,salinity;
};
struct Config {
    bool volcanism=true,hydrothermal=true,exchange=true,radiolysis=true;
    double turnoverScale=1,donorScale=1,surfaceScale=1;
};
struct State {
    bool wet{},contact{},habitable{};
    double volcanicW{},hydroW{},chemicalW{},usableW{};
    double producedO2{},transportO2{},demandO2{}; // kg O2 per Julian year
    double iceO2{},oceanO2{},donorJ{};           // end inventories (kg O2, kg O2, J)
    double fixedKgYear{},consecutiveYears{},longestYears{},error{},donorError{};
    double ventKgS{},lostO2{},lostW{};
    Config cfg{};
    int id{};
};

namespace detail {
constexpr double yearS=31557600, joulesPerMol=237000, joulesPerKgO2=joulesPerMol/.016;
inline void check(bool valid) {
    if (!valid) throw std::runtime_error("S19 vents: invalid inputs or budget");
}
inline double area(double r) { return 4*std::numbers::pi*r*r; }
inline double rockW(const Environment& e) { return e.coreW+e.mantleW+e.radioW; }
inline void forcing(State& s,const Environment& e) {
    const auto& c=s.cfg;
    for(double x:{e.radiusM,e.coreW,e.mantleW,e.radioW,e.liquidM,e.iceM,e.deepIceM,
                  e.floorMPa,e.waterK,e.salinity,c.turnoverScale,c.donorScale,c.surfaceScale})
        check(std::isfinite(x) && x>=0);
    const double rockRadius=e.radiusM-(e.liquidM+e.iceM+e.deepIceM);
    check(e.id==s.id && s.id>=0 && s.id<5 && rockRadius>0 && e.floorMPa<=5000);
    s.wet=e.liquidM>0;
    s.contact=s.wet && e.deepIceM==0;
    // Partition a previously booked heat flow. Disabling magmatism leaves its
    // potential share in the residual, without changing total energy.
    const double p=.001*e.floorMPa;
    const double onsetK=273.15+1085.7+p*(132.9-5.1*p);
    const double boundary=s.wet ? e.waterK : 110.;
    check(boundary>0 && boundary<onsetK);
    const double watts=rockW(e), threshold=area(rockRadius)*3*(onsetK-boundary)/30000;
    const double excess=c.volcanism ? std::max(0.,watts-threshold) : 0.;
    s.volcanicW=.8*excess;
    s.hydroW=c.hydrothermal && s.contact ? .1*std::min(watts,threshold)+.2*excess : 0.;
    s.ventKgS=s.hydroW/(4200*100);
    s.chemicalW=s.ventKgS*.001*c.donorScale*joulesPerMol;
    // Only Europa uses the measured production estimate. The other icy
    // satellites receive a hypothetical tenth of its reference areal rate.
    const double relative=e.id==1 ? 1. : .1*area(e.radiusM)/area(1560000.);
    s.producedO2=c.radiolysis && e.iceM>0 && e.id!=0 ? 12*relative*c.surfaceScale*yearS : 0.;
    check(std::isfinite(watts+s.chemicalW+s.producedO2) && s.volcanicW+s.hydroW<=watts*(1+1e-14));
}
// For constant production into an initially empty shell, the fraction
// exiting during a step is 1-(1-exp(-z))/z. Avoid cancellation near zero.
inline double exited(double z) {
    return z<1e-4 ? z*(.5-z*(1./6-z/24)) : 1+std::expm1(-z)/z;
}
inline double residual(double initialAndIn,double finalAndOut) {
    return std::abs(initialAndIn-finalAndOut)/std::max(1.,initialAndIn);
}
} // namespace detail

inline State setup(const Environment& e,Config cfg={}) {
    State s;
    s.id=e.id;
    s.cfg=cfg;
    detail::forcing(s,e);
    return s;
}

// Secondary sensitivity. Only the transfer timescale uses pathM.
// Preserve the actual shell geometry, heat partition and chemistry.
inline void pathProbe(State& s,const Environment& e,double years,double pathM) {
    using namespace detail;
    check(std::isfinite(years) && years>0 && years<=1e8 && std::isfinite(pathM) && pathM>=0);
    forcing(s,e);
    const int n=static_cast<int>(std::ceil(years/5000));
    const double dt=years/n, decay=1.e-6;
    const double transfer=s.wet && s.cfg.exchange ?
        s.cfg.turnoverScale/std::max(10000.,pathM/.001) : 0.;
    const double z=(transfer+decay)*dt, transportShare=transfer/(transfer+decay);
    const double exitOld=-std::expm1(-z), exitNew=exited(z);
    const double halfLoss=-std::expm1(-.5*dt*decay);
    const double reaction=s.hydroW>0 ? -std::expm1(-dt/100000) : 0.;
    const double entering=s.producedO2*dt, generated=s.chemicalW*yearS*dt;
    const double supplyO=s.iceO2+s.oceanO2+entering*n, supplyJ=s.donorJ+generated*n;
    double lostO=0,lostJ=0,delivered=0,spentJ=0;
    if (!s.wet) {
        lostO=s.oceanO2;
        lostJ=s.donorJ;
        s.oceanO2=s.donorJ=0;
    }
    const auto background=[&] {
        lostO+=s.oceanO2*halfLoss;
        lostJ+=s.donorJ*halfLoss;
        s.oceanO2*=1-halfLoss;
        s.donorJ*=1-halfLoss;
    };
    for(int i=0;i<n;++i) {
        const double out=s.iceO2*exitOld+entering*exitNew;
        s.iceO2=s.iceO2*(1-exitOld)+entering*(1-exitNew);
        const double through=out*transportShare;
        delivered+=through;
        lostO+=out-through;
        s.oceanO2+=through;
        s.donorJ+=generated;
        background();
        const double use=std::min(s.donorJ,s.oceanO2*joulesPerKgO2)*reaction;
        s.oceanO2-=use/joulesPerKgO2;
        s.donorJ-=use;
        spentJ+=use;
        background();
    }
    s.transportO2=delivered/years;
    s.demandO2=spentJ/joulesPerKgO2/years;
    s.usableW=spentJ/(yearS*years);
    s.lostO2=lostO/years;
    s.lostW=lostJ/(yearS*years);
    s.error=std::max(s.error,residual(supplyO,s.iceO2+s.oceanO2+lostO+spentJ/joulesPerKgO2));
    s.donorError=std::max(s.donorError,residual(supplyJ,s.donorJ+lostJ+spentJ));
    check(std::isfinite(s.iceO2+s.oceanO2+s.donorJ+spentJ+lostO+lostJ) &&
          s.iceO2>=0 && s.oceanO2>=0 && s.donorJ>=0 && s.error<=1e-8 && s.donorError<=1e-8);
    // Hypothetical throughput ceilings, no biomass credited or returned.
    s.fixedKgYear=yearS*std::min(.15*s.usableW/40e6,s.ventKgS*.001*.012);
    s.habitable=s.contact && s.hydroW>0 && s.transportO2>0 && s.chemicalW>0 &&
        s.usableW>=1e-10*area(e.radiusM) && e.waterK>=240 && e.waterK<=320 && e.salinity<=150;
    s.consecutiveYears=s.habitable ? s.consecutiveYears+years : 0.;
    s.longestYears=std::max(s.longestYears,s.consecutiveYears);
}

inline void step(State& s,const Environment& e,double years) {
    pathProbe(s,e,years,e.iceM);
}

inline void verify() {
    using namespace detail;
    // Synthetic high-power contact case. No observed test quantities used.
    const Environment e{1,1.56e6,1.e12,9.e12,2.e11,8.e4,2.e4,0.,150.,270.,10.};
    const auto near=[](double a,double b) { check(residual(a,b)<1e-10); };
    const auto trial=[&](Config c) {
        State v=setup(e,c);
        step(v,e,50000);
        return v;
    };
    State s=trial({});
    check(s.contact && s.volcanicW>0 && s.hydroW>0 && s.chemicalW>0 && s.usableW>0);
    near(s.producedO2,12*yearS);
    near(s.usableW*yearS,s.demandO2*joulesPerKgO2);
    near(s.chemicalW*yearS*50000,s.donorJ+(s.usableW+s.lostW)*yearS*50000);
    near(s.producedO2*50000,s.iceO2+s.oceanO2+(s.demandO2+s.lostO2)*50000);
    check(s.fixedKgYear>0 && s.fixedKgYear*40e6<=.150001*s.usableW*yearS &&
          s.fixedKgYear<=yearS*s.ventKgS*.001*.012*(1+1e-12));
    // Closed-form solution for the shell alone, with both removal routes.
    const double k=1e-6+.001/e.iceM;
    near(s.iceO2,s.producedO2*(-std::expm1(-50000*k))/k);
    near(s.transportO2,(s.producedO2-s.iceO2/50000)*(.001/e.iceM)/k);
    State longer=setup(e);
    pathProbe(longer,e,50000,2*e.iceM);
    check(longer.hydroW==s.hydroW && longer.volcanicW==s.volcanicW &&
          longer.chemicalW==s.chemicalW && longer.producedO2==s.producedO2 &&
          longer.transportO2<s.transportO2 && longer.usableW<s.usableW);
    for(int i=1;i<2000;++i) pathProbe(longer,e,50000,2*e.iceM);
    near(longer.transportO2,longer.producedO2/(1+2*e.iceM/1000));
    const auto cold=trial({false}), off=trial({true,false});
    check(cold.volcanicW==0 && cold.hydroW>0 && cold.hydroW<s.hydroW);
    check(!off.habitable && off.hydroW==0 && off.chemicalW==0 && off.oceanO2>0 && off.usableW==0);
    const auto sealed=trial({true,true,false}), inert=trial({true,true,true,false});
    check(sealed.iceO2>0 && sealed.transportO2==0 && sealed.oceanO2==0 && sealed.donorJ>0 &&
          sealed.usableW==0 && !sealed.habitable);
    check(inert.iceO2==0 && inert.transportO2==0 && inert.fixedKgYear==0 && !inert.habitable);
    Config c;
    c.turnoverScale=.1;
    check(trial(c).transportO2<s.transportO2);
    c.turnoverScale=10;
    check(trial(c).transportO2>s.transportO2);
    c={};
    c.surfaceScale=.5;
    c.donorScale=10;
    near(s.transportO2,2*trial(c).transportO2);
    near(s.chemicalW*10,trial(c).chemicalW);

    Environment blocked=e;
    blocked.deepIceM=1;
    step(s,blocked,50000);
    check(s.wet && !s.contact && s.transportO2>0 && s.hydroW==0 && s.demandO2==0 &&
          s.usableW==0 && s.consecutiveYears==0 && s.longestYears==50000);
    blocked.iceM+=blocked.liquidM;
    blocked.liquidM=0;
    blocked.waterK=0;
    blocked.salinity=0;
    step(s,blocked,50000);
    check(!s.wet && !s.contact && s.iceO2>0 && s.oceanO2==0 && s.donorJ==0 &&
          s.transportO2==0 && s.lostO2>0 && s.lostW>0 && !s.habitable);
    step(s,e,50000);
    check(s.habitable && s.consecutiveYears==50000 && s.longestYears==50000);
    const Environment io{0,1.82e6,0.,1.e14,1.e11,0.,0.,0.,0.,0.,0.};
    auto dry=setup(io);
    step(dry,io,50000);
    check(!dry.wet && dry.volcanicW>0 && dry.hydroW==0 && dry.producedO2==0 && dry.usableW==0);
    bool rejected=false;
    try { step(s,e,-1); } catch(const std::runtime_error&) { rejected=true; }
    check(rejected);
    // Compare matched histories by integral, not by unequal final averaging windows.
    const auto history=[&](int dt) {
        State v=setup(e);
        double total=0;
        for(int yr=0;yr<100000000;yr+=dt) {
            step(v,e,dt);
            total+=dt*v.usableW;
        }
        check(v.habitable && v.longestYears>=99990000 && v.error<1e-10 && v.donorError<1e-10);
        return total;
    };
    const double base=history(50000);
    near(base,history(25000));
    check(residual(base,history(2500))<1e-4);
}
} // namespace abyss::vent
