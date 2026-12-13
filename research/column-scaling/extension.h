// Additional scalar checks for main. Uses the SDK orbit and gas-transfer operators.
#include "Solvents.h"
#include <optional>

void uniform(I a,int cMicro,I dMicro,int wMicro) {
    // At 0.1x / 16 preserve fractional mmol. Round only AFTER normalization.
    auto x=atmosphericColumn({a/1e9,10.,cMicro/1000.,dMicro/1000.,28.,wMicro/1000.});
    int eq=equivalentMmol(cMicro,a,1000000/1000);  // 10^6 area quanta / 1000 µmol per mmol
    auto b=climate(eq,int(std::lround(x.pressurePa)));
    std::cout << x.massKg << ' ' << x.pressurePa << ' ' << x.co2Ppm << ' ' << x.co2Pa
              << ' ' << eq << ' ' << b.climateMilliK << '\n';
}

void mesh(double lum, double axis, double e, int n) {
    using namespace forcing;
    const Orbit orbit{lum,axis,e};
    // r=a when cos(true anomaly)=-e. Rotate substellar longitude to zero.
    const double v=std::acos(-e);
    long double sum=0, average=0, weights=0, shifted=0;
    for(int i=0;i<n;++i) {
        const double lower=pi*(double(i)/n-.5), upper=pi*(double(i+1)/n-.5);
        const double weight=(std::sin(upper)-std::sin(lower))/(4*n);
        for(int j=0;j<2*n;++j) {
            double q=orbit.patchWm2((lower+upper)/2, pi*((j+.5)/n-1),0,-v,v);
            shifted+=weight*orbit.patchWm2((lower+upper)/2,pi*((j+1.)/n-1),0,-v,v);
            weights+=weight;
            sum+=weight*q;
            average+=q;
        }
    }
    std::cout << orbit.fluxAtAxisWm2() << ' ' << double(weights) << ' '
              << double(sum) << ' ' << double(average/(2*n*n)) << ' ' << double(shifted) << '\n';
}

// Equilibrium eligibility at the cold boundary only. No kinetics or mixtures.
// IAPWS R14-08(2011), eq. 1. Stable near Tt. Absolute pressure in Pa.
double ihPressure(double t) {
    if(!(t>=251.165 && t<=273.16)) throw std::domain_error("Ih range");
    double x=std::log1p((t-273.16)/273.16);
    return 611.657*(1-1195393.37*std::expm1(3*x)-80818.3159*std::expm1(25.75*x)
                     -3338.26860*std::expm1(103.75*x));
}

std::optional<bool> pureLiquid(int mk,int pa,bool pure=true) {
    if(!pure || pa>10000000 || pa<0 || mk<1 || mk>584191) return std::nullopt;
    if(pa<612 || mk<251165) return false;
    if(mk<273160) return pa>=ihPressure(mk/1000.);
    return liquidInventory(mk,pa,{1,0,0})[0]!=0;
}

void freezePoint(int pa) {
    auto threshold=[&](bool corrected) {
        auto liquid=[&](int t) {
            return corrected ? pureLiquid(t,pa).value() : liquidInventory(t,pa,{1,0,0})[0]!=0;
        };
        // At tiny superpressures the liquid interval may be only one mK.
        int lo=251164, hi=273160;
        ensure(!liquid(lo) && liquid(hi));
        while(hi-lo>1) {
            int m=(lo+hi)/2;
            if(liquid(m)) hi=m;
            else lo=m;
        }
        ensure(!liquid(hi-1) && liquid(hi));
        return hi;
    };
    int t=threshold(true);
    std::cout << threshold(false) << ' ' << t << ' ' << pureLiquid(t+1,pa).value() << ' '
              << liquidInventory(272800,pa,{1,0,0})[0] << ' ' << pureLiquid(272800,pa).value() << '\n';
}

void phaseGuards() {
    ensure(!pureLiquid(273160,611).value() && !pureLiquid(272800,10000001).has_value() &&
           !pureLiquid(272800,10000000,false).has_value() &&
           !pureLiquid(380000,101325).value() && pureLiquid(300000,101325).value());
    int rejected=0;
    for(auto [sp,p]:{std::pair{0,0}, {40,100}, {35,501}}) {
        try { (void)planetary::ocean::freezingK(sp,p); }
        catch(const std::domain_error&) { ++rejected; }
    }
    ensure(rejected==3 && !openWaterCO2(-1.1,7,100).valid && !openWaterCO2(-1,16,100).valid);
    std::cout << ihPressure(260) << '\n';
}

void wind(double fugacity) {
    auto f=openWaterCO2(-1,7,fugacity);
    ensure(f.valid);
    std::cout << f.kCmHour << ' ' << f.k0MolLAtm << ' ' << f.fluxMmolM2Day << '\n';
}

void finiteExchange(int litres,int air,int water,int bg) {
    try {
        auto r=airSeaCarbon(290000,29601,35000,litres,air,water,1000,bg);
        ensure(r.valid);
        std::cout << r.pCO2Pa << ' ' << r.fluxMmol << '\n';
    } catch (const std::invalid_argument&) {
        std::cout << "outside\n";
    }
}
