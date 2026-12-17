// GPU-TWIN: exempt — optional offline ecological exposure reference.
// Science S13. See docs/crises-ocean.md and protocol-ocean.json.
#pragma once
#include "../geologic/Climate.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>

namespace crises::ocean {
using Grid=geologic::climate::Grid;
using Climate=geologic::climate::State;
struct State {
    Grid pH{},omega{},oxygenMgL{},sulfideMgL{},calcifierStress{},hypoxia{},sulfideStress{};
    double oxygenResidual{},sulfurResidual{},carbonResidual{};
    Grid dicMolKg{},anoxicFraction{},h2sMicromolar{};
    double organicGCm2{},aerobicGCm2{},reducedGCm2{},oxidizedGS_m2{},exportedGS_m2{};
    double ventilatedGO2m2{},exportedDICGCm2{},boundedFraction{};
};

namespace detail {
namespace geo=regions::geology;
constexpr double tau=5, depth=50, kgM2=1025*depth, share=1./Grid{}.size();
constexpr double salinity=geo::detail::salinity, alk=geo::detail::alkalinity;
inline void check(bool valid) {
    if (!valid) throw std::invalid_argument("S13 ocean: forcing or parcel outside domain");
}

// Mucci (1983), aragonite at one atmosphere, (mol/kg)^2.
inline double ksp(double t) {
    const double T=t+273.15, S=salinity;
    return std::pow(10.,-171.945-.077993*T+2903.293/T+71.595*std::log10(T)
                    +(-.068393+.0017276*T+88.135/T)*std::sqrt(S)-.10018*S+.0059415*S*std::sqrt(S));
}

inline void carbonate(State& s,int i,double t,double ppm,double carbon,double years) {
    const auto c=geo::detail::carbonate(t,ppm);
    // Reuse the S10 carbonate-only equilibrium as the incoming water.
    const double x=c.k1*c.co2/alk;
    const double eqH=.5*(x+std::sqrt(x*(x+8*c.k2)));
    const double incoming=c.co2*(1+c.k1/eqH*(1+c.k2/eqH));
    const double initial=years>0 ? s.dicMolKg[i] : incoming;
    const double rate=carbon/(12*kgM2);
    const double target=incoming+tau*rate;
    const double moved=-std::expm1(-years/tau);
    const double dic=initial+(target-initial)*moved;
    // Integrated outward exchange across the open boundary. Use the
    // unrounded rate for the steady part to retain tiny export fluxes.
    const double exported=rate*years+(initial-target)*moved;
    check(dic>alk*.5 && std::isfinite(dic));
    s.dicMolKg[i]=dic;
    s.exportedDICGCm2+=share*exported*12*kgM2;
    const double balance=(dic-initial+exported-rate*years)*12*kgM2;
    s.carbonResidual=std::max(s.carbonResidual,std::abs(balance)/std::max(1.,carbon*years+std::abs(exported)*12*kgM2));

    // Fixed carbonate alkalinity and evolving DIC yield a quadratic in H.
    const double b=c.k1*(alk-dic), d=c.k1*c.k2*(2*dic-alk);
    const double root=std::sqrt(b*b+4*alk*d);
    const double h=b>0 ? 2*d/(root+b) : (root-b)/(2*alk);
    const double co3=alk*c.k2/(h+2*c.k2);
    s.pH[i]=-std::log10(h);
    s.omega[i]=.01028*co3/ksp(t);
}

inline double integral(double start,double target,double years) {
    return target*years+(start-target)*tau*(-std::expm1(-years/tau));
}

inline void redox(State& s,int i,double inflow,double carbon,double years) {
    const double o0=s.oxygenMgL[i], s0=s.sulfideMgL[i];
    // Signed oxygen equivalents in mg/L. Incoming water supplies oxygen and
    // no sulfide. Fast oxidation excludes coexistence within a parcel.
    const double r0=o0-2*s0, demand=carbon*(32./12)/depth, target=inflow-tau*demand;
    const double r=years<tau ? r0-(target-r0)*std::expm1(-years/tau)
                             : target+(r0-target)*std::exp(-years/tau);
    const double oxygen=std::max(0.,r), sulfide=std::max(0.,-.5*r);
    // This exponential crosses zero at most once per forcing interval.
    double anoxic=r0<0 ? years : 0.;
    if (r0==0 && target==0) anoxic=years;
    if ((r0<0 && target>0) || (r0>=0 && target<0)) {
        const double crossing=std::clamp(tau*std::log1p(-r0/target),0.,years);
        anoxic=r0<0 ? crossing : years-crossing;
    }
    const double oxic=years-anoxic;
    const double oxygenOut=integral(o0,target,oxic)/tau;
    const double sulfurOut=integral(s0,-.5*target,anoxic)/tau;
    const double supplied=inflow*years/tau-oxygenOut;
    const double reduced=.5*std::max(0.,demand-inflow/tau)*anoxic;
    const double oxidized=.5*std::max(0.,inflow/tau-demand)*anoxic;
    const double aerobic=demand*oxic+std::min(demand,inflow/tau)*anoxic;
    s.oxygenMgL[i]=oxygen;
    s.sulfideMgL[i]=sulfide;
    s.anoxicFraction[i]=years>0 ? anoxic/years : 0;
    s.organicGCm2+=share*carbon*years;
    s.aerobicGCm2+=share*aerobic*depth*(12./32);
    s.reducedGCm2+=share*reduced*depth*(24./32);
    s.oxidizedGS_m2+=share*oxidized*depth;
    s.exportedGS_m2+=share*sulfurOut*depth;
    s.ventilatedGO2m2+=share*supplied*depth;
    s.oxygenResidual=std::max(s.oxygenResidual,
        std::abs(oxygen-o0-supplied+aerobic+2*oxidized)/std::max(1.,inflow*years/tau+aerobic+2*oxidized));
    s.sulfurResidual=std::max(s.sulfurResidual,
        std::abs(sulfide-s0+oxidized+sulfurOut-reduced)/std::max(1.,oxidized+reduced+sulfurOut));
    s.carbonResidual=std::max(s.carbonResidual,
        std::abs(demand*years-aerobic-2*reduced)/std::max(1.,demand*years));
}

inline void advance(State& s,const Climate& climate,double ageMa,double co2Ppm,const Grid& organic,
                    double years,bool acid,bool sulfide,bool anoxia) {
    check(ageMa>=0 && ageMa<=500 && co2Ppm>0 && std::isfinite(co2Ppm));
    s.organicGCm2=s.aerobicGCm2=s.reducedGCm2=s.oxidizedGS_m2=s.exportedGS_m2=0;
    s.ventilatedGO2m2=s.exportedDICGCm2=s.boundedFraction=0;
    s.oxygenResidual=s.sulfurResidual=s.carbonResidual=0;
    for (int i=0;i<geologic::climate::size;++i) {
        const double water=climate.waterC[i], sat=climate.oxygenMgL[i], carbon=organic[i];
        check(water>=0 && water<=40 && sat>=0 && std::isfinite(sat) && carbon>=0 && carbon<=500);
        const double t=std::clamp(water,5.,35.);
        if (water!=t) s.boundedFraction+=share;
        carbonate(s,i,t,co2Ppm,carbon,years);
        redox(s,i,sat,carbon,years);
        // Millero et al. (1988), diagnostic first dissociation only.
        const double T=273.15+std::clamp(water,5.,25.);
        const double pk=-98.080+5765.4/T+15.0455*std::log(T)-.1570*std::sqrt(salinity)+.0135*salinity;
        s.h2sMicromolar[i]=(1000./32)*s.sulfideMgL[i]/(1+std::pow(10.,s.pH[i]-pk));
        s.calcifierStress[i]=acid ? std::max(0.,1-s.omega[i]) : 0;
        s.hypoxia[i]=anoxia ? std::max(0.,1-s.oxygenMgL[i]/2) : 0;
        s.sulfideStress[i]=sulfide ? s.sulfideMgL[i]/(s.sulfideMgL[i]+.32) : 0;
    }
}
} // namespace detail

inline State setup(const Climate& climate,double ageMa,double co2Ppm) {
    State s;
    s.oxygenMgL=climate.oxygenMgL;
    detail::advance(s,climate,ageMa,co2Ppm,{},0,true,true,true);
    return s;
}

inline void step(State& s,const Climate& climate,double ageMa,double co2Ppm,const Grid& organicGCm2Year,
                 double years,bool acid=true,bool sulfide=true,bool anoxia=true) {
    detail::check(years>0 && std::isfinite(years));
    detail::advance(s,climate,ageMa,co2Ppm,organicGCm2Year,years,acid,sulfide,anoxia);
}

inline void verify() {
    const auto require=[](bool pass) {
        if (!pass) throw std::runtime_error("S13 ocean budget or exposure invariant");
    };
    const auto budget=[&](const State& s) {
        require(s.oxygenResidual<1e-9 && s.sulfurResidual<1e-9 && s.carbonResidual<1e-9);
        require(std::abs(s.organicGCm2-s.aerobicGCm2-s.reducedGCm2)
                <1e-9*std::max(1.,s.organicGCm2));
        for (int i=0;i<geologic::climate::size;++i) {
            require(s.oxygenMgL[i]>=0 && s.sulfideMgL[i]>=0 && s.dicMolKg[i]>0);
            require(s.oxygenMgL[i]*s.sulfideMgL[i]==0 && s.h2sMicromolar[i]>=0);
            require(s.h2sMicromolar[i]<=s.sulfideMgL[i]*(1000./32));
            require(s.anoxicFraction[i]>=0 && s.anoxicFraction[i]<=1);
        }
    };
    const auto same=[&](const State& a,const State& b) {
        for (int i=0;i<geologic::climate::size;++i) {
            require(std::abs(a.oxygenMgL[i]-b.oxygenMgL[i])<1e-9);
            require(std::abs(a.sulfideMgL[i]-b.sulfideMgL[i])<1e-9);
            require(std::abs(a.dicMolKg[i]-b.dicMolKg[i])<1e-9);
            require(std::abs(a.pH[i]-b.pH[i])<1e-9 && std::abs(a.omega[i]-b.omega[i])<1e-9);
        }
    };

    Climate c;
    c.waterC.fill(25);
    c.oxygenMgL.fill(8);
    const auto start=setup(c,0,280);
    const auto equilibrium=regions::geology::atTemperature(regions::geology::evaluate(0),25);
    require(std::abs(detail::ksp(25)-6.48e-7)<.20e-7);
    require(std::abs(start.pH[0]-equilibrium.pH)<1e-10);
    auto high=start;
    step(high,c,0,15000,{},100);
    require(high.pH[0]<start.pH[0] && high.omega[0]<start.omega[0] && high.calcifierStress[0]>0);
    require(high.oxygenMgL==start.oxygenMgL);
    step(high,c,0,280,{},100);
    require(std::abs(high.pH[0]-start.pH[0])<1e-6);
    budget(high);

    Grid organic;
    organic.fill(54);
    auto pulse=start, split=start;
    step(pulse,c,0,280,organic,8);
    require(pulse.anoxicFraction[0]>0 && pulse.anoxicFraction[0]<1);
    require(pulse.h2sMicromolar[0]>0 && pulse.hypoxia[0]==1 && pulse.reducedGCm2>0);
    require(pulse.exportedGS_m2>0 && pulse.oxygenMgL[0]==0);
    // Directly integrate the known depletion time for uniform loading.
    const double crossing=5*std::log(14.4/6.4);
    require(std::abs((1-pulse.anoxicFraction[0])*8-crossing)<1e-10);
    budget(pulse);
    for (int i=0;i<2;++i) step(split,c,0,280,organic,4);
    same(pulse,split);
    for (int i=0;i<3;++i) {
        auto z=start;
        step(z,c,0,280,organic,8,i!=0,i!=1,i!=2);
        same(z,pulse);
        require((z.calcifierStress[0]==0)==(i==0));
        require((z.sulfideStress[0]==0)==(i==1));
        require((z.hypoxia[0]==0)==(i==2));
    }
    step(pulse,c,0,280,{},8);
    require(pulse.oxidizedGS_m2>0 && pulse.sulfideMgL[0]==0 && pulse.oxygenMgL[0]>0);
    budget(pulse);
    for (int i=0;i<2;++i) step(split,c,0,280,{},4);
    same(pulse,split);
    step(split,c,0,280,{},100);
    require(std::abs(split.oxygenMgL[0]-start.oxygenMgL[0])<1e-6);

    const auto ramp=[&](int n) {
        auto z=start;
        for (int j=0;j<n;++j) {
            Grid rate;
            rate.fill(54*(j+.5)/n);
            step(z,c,0,280,rate,1./n);
            budget(z);
        }
        return z.oxygenMgL[0];
    };
    const double reference=ramp(96);
    require(std::abs(ramp(48)-reference)<std::abs(ramp(24)-reference));
    for (int i=0;i<geologic::climate::size;++i) {
        c.waterC[i]=40.*i/255;
        c.oxygenMgL[i]=12.*i/255;
        organic[i]=500.*(255-i)/255;
    }
    step(split,c,300,15000,organic,30000);
    require(split.boundedFraction>0 && split.boundedFraction<1);
    budget(split);
}
} // namespace crises::ocean
