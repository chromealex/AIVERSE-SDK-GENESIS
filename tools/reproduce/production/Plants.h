#pragma once
// GPU-TWIN: exempt — offline per-patch photon and carbon reference.
// Parameter sources and limitations: docs/production-plants.md.
#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <limits>
#include <stdexcept>

namespace production::plants {
// One square metre of a prescribed algal layer. All times are local.
inline constexpr double avogadro = 6.02214076e23, secondsPerDay = 86400;
inline constexpr double standingGCm2 = 1, replacementDays = 10;
inline constexpr double maxPerHour = .08, respirationPerHour = .005;
inline constexpr double interception = .25, weakLightPhotonsPerC = 10;
inline constexpr double minimumPhotonsPerC = 8, carbonGramsPerMol = 12;

struct Result {
    double grossGCm2Day, respirationGCm2Day, netGCm2Day;
    double biomassGCm2;       // imposed standing stock, never added to production
    double oxygenGO2m2Day;    // signed net exchange, 1 mol O2 per mol C
    double availableGCm2Day;  // surplus after the replacement requirement
    double photonLimitGCm2Day;
    double sustainableGCm2;   // replacement equivalent if all positive net is reinvested
    double reserveGCm2Day;    // required replacement, whether or not it is met
};

// Call separately at each depth and each S6 endpoint. The input is the
// mean PAR photon flux over a full model day, already through air and water.
inline Result evaluate(double parPhotonsM2S,double nutrientScale=1.,double lightFraction=1.) {
    if (!(std::isfinite(parPhotonsM2S) && parPhotonsM2S>=0
          && nutrientScale>=0 && nutrientScale<=1 && lightFraction>0 && lightFraction<=1))
        throw std::invalid_argument("invalid PAR flux, capacity scale or light fraction");

    const double photonMoles = parPhotonsM2S*(secondsPerDay/avogadro);
    const double photonLimit = photonMoles*carbonGramsPerMol/minimumPhotonsPerC;
    const double linear = photonMoles*interception*carbonGramsPerMol/weakLightPhotonsPerC;
    // Jassby–Platt integrated over 24 f light hours with irradiance I/f.
    // The total photons are unchanged. Only the time at capacity shrinks.
    const double capacity = standingGCm2*maxPerHour*24*nutrientScale*lightFraction;
    const double gross = capacity>0 ? capacity*std::tanh(linear/capacity) : 0;
    const double respiration = standingGCm2*respirationPerHour*24;
    const double net = gross-respiration;
    const double replacement = standingGCm2/replacementDays;
    return {gross,respiration,net,standingGCm2,net*(32./12.),
            std::max(0.,net-replacement),photonLimit,std::max(0.,net)*replacementDays,replacement};
}

inline void verify() {
    auto check = [](bool ok,const char* why) {
        if (!ok) throw std::runtime_error(why);
    };
    auto near = [](double x,double y) { return std::abs(x-y)<=1e-12; };
    const auto dark = evaluate(0);
    check(dark.grossGCm2Day==0 && near(dark.netGCm2Day,-.12) && near(dark.oxygenGO2m2Day,-.32)
          && dark.sustainableGCm2==0 && dark.availableGCm2Day==0,"dark respiration");
    // 1 mol PAR per local day: at most 1.5 g C and 0.3 g C in the linear response.
    const double oneMol = 6.02214076e23/86400;
    const auto one = evaluate(oneMol);
    check(near(one.photonLimitGCm2Day,1.5) && near(one.grossGCm2Day,1.92*std::tanh(.3/1.92))
          && near(one.reserveGCm2Day,.1),"PAR units or imposed turnover");
    const auto deficit = evaluate(.5*oneMol);
    check(deficit.netGCm2Day>0 && deficit.availableGCm2Day==0
          && deficit.sustainableGCm2<deficit.biomassGCm2,"replacement shortfall");
    const auto saturated = evaluate(1000*oneMol);
    check(near(saturated.grossGCm2Day,1.92) && near(saturated.availableGCm2Day,1.7)
          && near(saturated.oxygenGO2m2Day,4.8) && near(saturated.sustainableGCm2,18),
          "plant saturation or double counted stock");

    for (double n:{0.,.25,1.}) for (double f:{.5,1.}) {
        double previous = 0;
        for (double flux:{0.,1e10,1e16,1e17,1e18,1e19,1e20,1e21,1e22,1e25}) {
            const auto v = evaluate(flux,n,f);
            const auto constant = evaluate(flux,n,1);
            const auto fed = evaluate(flux,1,f);
            check(v.photonLimitGCm2Day==constant.photonLimitGCm2Day
                  && v.grossGCm2Day<=interception*v.photonLimitGCm2Day
                  && v.grossGCm2Day<=1.92*n*f && v.grossGCm2Day>=previous
                  && v.grossGCm2Day<=constant.grossGCm2Day+1e-12
                  && v.grossGCm2Day<=fed.grossGCm2Day+1e-12,"plant supply or saturation");
            check(near(v.grossGCm2Day,v.respirationGCm2Day+v.netGCm2Day)
                  && near(v.netGCm2Day,v.oxygenGO2m2Day*12/32)
                  && near(v.sustainableGCm2/10,std::max(0.,v.netGCm2Day))
                  && near(v.availableGCm2Day+std::min(v.reserveGCm2Day,std::max(0.,v.netGCm2Day)),
                          std::max(0.,v.netGCm2Day)),"plant C and O2 budgets");
            previous = v.grossGCm2Day;
        }
    }
    auto invalid = [&](double flux,double n,double f) {
        bool rejected = false;
        try { (void)evaluate(flux,n,f); }
        catch (const std::invalid_argument&) { rejected = true; }
        check(rejected,"invalid plant input accepted");
    };
    invalid(-1,1,1);
    invalid(std::numeric_limits<double>::quiet_NaN(),1,1);
    invalid(std::numeric_limits<double>::infinity(),1,1);
    invalid(1,1,0);
    invalid(1,1,1.01);
    invalid(1,-.01,1);
    invalid(1,1.01,1);
}
} // namespace production::plants
