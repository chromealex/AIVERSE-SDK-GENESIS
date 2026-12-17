// GPU-TWIN: exempt — optional offline ecological column reference.
// Science S14. See docs/refugia-ocean.md and protocol-ocean.json.
#pragma once
#include "../crises/Ocean.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>

namespace refugia::ocean {
using Grid=geologic::climate::Grid;
using Climate=geologic::climate::State;
struct Level {
    Grid tempC{},oxygenMgL{},sulfideMgL{},pH{},omega{},calcifierStress{},sulfideStress{},dicMolKg{};
};
struct State {
    std::array<Level,2> layers{};
    Grid sedimentGCm2{},buriedGCm2{};
    // Signed gas inputs, positive toward water. All fluxes integrated
    // over the last interval and averaged over the equal-area grid.
    double organicGCm2{},gasGCm2{},gasGO2m2{},buriedStepGCm2{},carbonResidual{},oxygenResidual{};
    double recycledGCm2{},depositedGCm2{};
};

namespace detail {
namespace geo=regions::geology::detail;
constexpr double upper=50,lower=450,unit=1025.*12,stoich=32./12;
constexpr double sedimentYears=10,burial=.1,alk=geo::alkalinity;
inline void check(bool valid) {
    if (!valid) throw std::invalid_argument("S14 ocean: forcing or stocks outside domain");
}

// Wanninkhof (2014), Schmidt numbers at salinity 35, RMS wind 5 m/s.
// Convert cm/h into m per Julian year.
struct Velocity { double oxygen,carbon; };
inline Velocity velocities(double t,double multiplier) {
    const double oxygen=1920.4+t*(-135.6+t*(5.2122+t*(-.10939+.00093777*t)));
    const double carbon=2116.8+t*(-136.25+t*(4.7353+t*(-.092307+.0007555*t)));
    const double k=.251*25*.01*24*365.25*multiplier;
    return {k*std::sqrt(660/oxygen),k*std::sqrt(660/carbon)};
}

inline double redox(const Level& a,int i) { return a.oxygenMgL[i]-2*a.sulfideMgL[i]; }
inline void oxygen(Level& a,int i,double r) {
    a.oxygenMgL[i]=std::max(0.,r);
    const double s=std::max(0.,-.5*r);
    a.sulfideMgL[i]=s;
    a.sulfideStress[i]=s/(s+.32);
}

// Solve volume*DIC(H) + exchange*CO2(H) = inventory. Carbonate-only
// alkalinity makes the implicit surface flux a single quadratic in H.
inline double carbonate(Level& a,int i,const geo::Carbonate& c,
                        double volume,double exchange,double inventory) {
    const double p=(volume+exchange)*alk/c.k1;
    const double b=volume*alk-inventory;
    const double d=c.k2*(2*inventory-volume*alk);
    check(d>0);
    const double root=std::sqrt(b*b+4*p*d);
    const double h=b>0 ? 2*d/(root+b) : (root-b)/(2*p);
    const double co3=alk*c.k2/(h+2*c.k2);
    const double co2=alk*h*h/(c.k1*(h+2*c.k2));
    a.dicMolKg[i]=alk-co3+co2;
    a.pH[i]=-std::log10(h);
    a.omega[i]=.01028*co3/crises::ocean::detail::ksp(std::clamp(a.tempC[i],5.,35.));
    a.calcifierStress[i]=std::max(0.,1-a.omega[i]);
    return co2;
}
inline geo::Carbonate constants(const Level& a,int i,double ppm) {
    return geo::carbonate(std::clamp(a.tempC[i],5.,35.),ppm);
}
inline void boundary(double ageMa,double ppm) {
    check(ageMa>=0 && ageMa<=500 && ppm>0 && std::isfinite(ppm));
}
} // namespace detail

inline State setup(const Climate& climate,double ageMa,double co2Ppm) {
    using namespace detail;
    boundary(ageMa,co2Ppm);
    State s;
    for (int i=0;i<geologic::climate::size;++i) {
        const double t=climate.waterC[i],o=climate.oxygenMgL[i];
        check(t>=0 && t<=40 && o>=0 && std::isfinite(o));
        s.layers[0].tempC[i]=t;
        s.layers[1].tempC[i]=std::max(0.,t-8);
        for (auto& level:s.layers) {
            oxygen(level,i,o);
            const auto c=constants(level,i,co2Ppm);
            carbonate(level,i,c,0,1,c.co2);
        }
    }
    return s;
}

inline void step(State& s,const Climate& climate,double ageMa,double co2Ppm,const Grid& organicGCm2Year,
                 double years,const Grid& ventilation={},double transfer=1,double mixing=1) {
    using namespace detail;
    boundary(ageMa,co2Ppm);
    check(transfer>=0 && std::isfinite(transfer) && mixing>=0 && std::isfinite(mixing)
          && years>0 && std::isfinite(years));
    constexpr double share=1./Grid{}.size();
    const double deposition=std::pow(5.,-.858);
    const double turnover=-std::expm1(-years/sedimentYears);
    s.organicGCm2=s.gasGCm2=s.gasGO2m2=s.buriedStepGCm2=s.recycledGCm2=s.depositedGCm2=0;
    s.carbonResidual=s.oxygenResidual=0;
    auto& a=s.layers[0];
    auto& b=s.layers[1];
    for (int i=0;i<geologic::climate::size;++i) {
        const double sat=climate.oxygenMgL[i], t=climate.waterC[i], rate=organicGCm2Year[i];
        check(sat>=0 && std::isfinite(sat) && t>=0 && t<=40 && rate>=0 && std::isfinite(rate)
              && ventilation[i]>=0 && ventilation[i]<=1);
        // F is net community export across the productive boundary.
        // Settle particles once. Only sediment turnover partitions into
        // permanent burial and recycled material.
        const double f=rate*years, deposit=deposition*f;
        const double old=s.sedimentGCm2[i];
        const double next=old+(deposition*rate*sedimentYears-old)*turnover;
        const double decayed=std::max(0.,deposit-(next-old));
        const double buried=burial*decayed;
        const double recycled=f-deposit+(1-burial)*decayed;
        s.sedimentGCm2[i]=next;
        s.buriedGCm2[i]+=buried;

        // Eliminate the implicit lower concentration. The upper equation
        // then contains an additional fraction r of lower inventory.
        const double m=years*25*mixing*(1+4*ventilation[i]);
        const double r=m/(lower+m), volume=upper+r*lower;
        const auto v=velocities(t,transfer);
        const double ko=v.oxygen*years,kc=v.carbon*years;
        a.tempC[i]=t;
        b.tempC[i]+=r*(std::max(0.,t-8)-b.tempC[i]);

        const double ro=redox(a,i),rb=redox(b,i);
        const double bottom=lower*rb-stoich*recycled;
        const double inventory=upper*ro+stoich*f+r*bottom+ko*sat;
        // Gas exchange sees dissolved O2, never a negative concentration.
        const double rs=inventory/(inventory>=0 ? volume+ko : volume);
        oxygen(a,i,rs);
        oxygen(b,i,(bottom+m*rs)/(lower+m));
        const double gasO=ko*(sat-a.oxygenMgL[i]);
        const double oxygenError=upper*(redox(a,i)-ro)+lower*(redox(b,i)-rb)
                                -gasO-stoich*(f-recycled);

        const double ca=a.dicMolKg[i],cb=b.dicMolKg[i];
        const auto c=constants(a,i,co2Ppm);
        const double deep=lower*cb+recycled/unit;
        const double co2=carbonate(a,i,c,volume,kc,upper*ca-f/unit+r*deep+kc*c.co2);
        carbonate(b,i,constants(b,i,co2Ppm),lower+m,0,deep+m*a.dicMolKg[i]);
        const double gasC=unit*kc*(c.co2-co2);
        const double carbonError=unit*(upper*(a.dicMolKg[i]-ca)+lower*(b.dicMolKg[i]-cb))
                               +(next-old)+buried-gasC;
        check(next>=0 && std::isfinite(carbonError) && std::isfinite(oxygenError));
        s.oxygenResidual=std::max(s.oxygenResidual,std::abs(oxygenError)
                                  /std::max(1.,std::abs(gasO)+stoich*(f+recycled)));
        s.carbonResidual=std::max(s.carbonResidual,std::abs(carbonError)
                                  /std::max(1.,std::abs(gasC)+f+recycled));
        s.organicGCm2+=share*f;
        s.depositedGCm2+=share*deposit;
        s.buriedStepGCm2+=share*buried;
        s.recycledGCm2+=share*recycled;
        s.gasGO2m2+=share*gasO;
        s.gasGCm2+=share*gasC;
    }
}

inline void verify() {
    using namespace detail;
    const auto require=[](bool pass) {
        if (!pass) throw std::runtime_error("S14 ocean budget or exchange invariant");
    };
    const auto mean=[](const Grid& g) {
        double result=0;
        for (double v:g) result+=v/Grid{}.size();
        return result;
    };
    const auto inventory=[&](const State& s) {
        const auto& a=s.layers[0];
        const auto& b=s.layers[1];
        return std::array<double,3>{
            unit*(upper*mean(a.dicMolKg)+lower*mean(b.dicMolKg)),
            upper*(mean(a.oxygenMgL)-2*mean(a.sulfideMgL))
                +lower*(mean(b.oxygenMgL)-2*mean(b.sulfideMgL)),
            mean(s.sedimentGCm2)+mean(s.buriedGCm2)};
    };
    const auto budget=[&](const State& before,const State& after) {
        const auto a=inventory(before),b=inventory(after);
        require(after.oxygenResidual<1e-8 && after.carbonResidual<1e-8);
        const double scale=std::max(1.,after.organicGCm2+after.recycledGCm2);
        require(std::abs(b[0]-a[0]+b[2]-a[2]-after.gasGCm2)<1e-8*scale);
        require(std::abs(b[2]-a[2]-after.organicGCm2+after.recycledGCm2)<1e-8*scale);
        require(std::abs(b[1]-a[1]-after.gasGO2m2
                         -stoich*(after.organicGCm2-after.recycledGCm2))<1e-8*scale);
    };

    Climate c;
    c.waterC.fill(20);
    c.oxygenMgL.fill(8);
    const auto base=setup(c,0,280);
    const auto k=velocities(20,1);
    require(k.oxygen>k.carbon && k.carbon>540 && k.carbon<560);
    auto closed=base;
    step(closed,c,0,280,{},1,{},0,0);
    budget(base,closed);
    for (int j=0;j<2;++j) {
        require(std::abs(base.layers[j].dicMolKg[0]-closed.layers[j].dicMolKg[0])<1e-12);
        require(base.layers[j].oxygenMgL==closed.layers[j].oxygenMgL);
    }
    auto air=base;
    step(air,c,0,1200,{},1,{},1,0);
    require(air.gasGCm2>0 && air.layers[0].pH[0]<base.layers[0].pH[0]);
    require(std::abs(air.layers[1].pH[0]-base.layers[1].pH[0])<1e-12);
    require(std::abs(air.gasGO2m2)<1e-10);
    budget(base,air);
    auto out=air;
    auto low=c;
    low.oxygenMgL.fill(5);
    step(out,low,0,280,{},1,{},1,0);
    require(out.gasGCm2<0 && out.gasGO2m2<0 && out.layers[1].oxygenMgL[0]==8);
    budget(air,out);

    Grid rate{},mask{};
    rate.fill(54);
    for (int i=0;i<geologic::climate::size;i+=4) mask[i]=1;
    auto pump=base;
    step(pump,c,0,280,rate,1./48,mask,0,0);
    require(pump.layers[0].oxygenMgL[0]>8 && pump.layers[1].oxygenMgL[0]<8);
    require(pump.gasGO2m2==0 && pump.gasGCm2==0);
    require(pump.depositedGCm2>pump.buriedStepGCm2 && pump.buriedStepGCm2>0);
    budget(base,pump);
    auto decay=pump;
    step(decay,c,0,280,{},20,{},0,1);
    require(decay.sedimentGCm2[0]<pump.sedimentGCm2[0] && decay.buriedGCm2[0]>pump.buriedGCm2[0]);
    budget(pump,decay);
    auto weak=base;
    step(weak,c,0,280,rate,10000,mask,1,.5);
    require(weak.layers[1].oxygenMgL[0]>0 && weak.layers[1].sulfideMgL[1]>0);
    budget(base,weak);
    auto recovered=weak;
    step(recovered,c,0,280,{},12500,mask,2,2);
    require(recovered.layers[1].oxygenMgL[1]>7 && recovered.layers[1].sulfideMgL[1]==0);
    budget(weak,recovered);

    const auto load=[&](int n) {
        auto z=base;
        for (int i=0;i<n;++i) step(z,c,0,280,rate,1./n);
        return std::array<double,2>{z.layers[1].oxygenMgL[0],z.layers[0].dicMolKg[0]};
    };
    const auto a=load(24),b=load(48),d=load(96),ref=load(192);
    require(a==load(24));
    for (int i=0;i<2;++i)
        require(std::abs(a[i]-ref[i])>std::abs(b[i]-ref[i])
                && std::abs(b[i]-ref[i])>std::abs(d[i]-ref[i]));
}
} // namespace refugia::ocean
