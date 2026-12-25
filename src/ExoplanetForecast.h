#pragma once
// Living planet against its lifeless twin as a telescope would see them: transit
// spectra of every run of ExoplanetLifeless.h, clear and with clouds, and the
// number of JWST transits that would show an atmosphere, each gas, and the
// difference between life and no life (docs/spectrum.md).
#include "ExoplanetLifeless.h"
#include "ExoplanetTelescope.h"
#include <string>
#include <vector>

namespace aiverse::genesis::exoplanet::forecast {
namespace chem=photochem;
namespace tel=telescope;
using spectrum::Spectrum;
using spectrum::bands;

inline constexpr double cloudShare=0.1;                    // top of the deck over the ground pressure: 0.1 bar on an Earth, where its high clouds end
inline constexpr double outOfTransit=9000;                 // s; 4-hour visits with a 1-hour transit
inline constexpr int column[spectrum::gases]={chem::H2O,chem::CO2,chem::O3,chem::N2O,chem::CO,chem::CH4,chem::O2};

inline spectrum::Air air(const chem::Input& in,const chem::Result& r,double radiusM,double starRadiusM,double orbitM) {
    spectrum::Air a;
    a.gravity=in.gravity/100; a.radiusM=radiusM; a.starRadiusM=starRadiusM; a.orbitM=orbitM;
    a.pressurePa.assign(r.pressurePa.begin(),r.pressurePa.end());
    a.temperatureK.assign(in.temperatureK.begin(),in.temperatureK.end());
    for (int q=0;q<spectrum::gases;++q) for (int i=0;i<chem::layers;++i) a.mix[q].push_back(r.mix[i][column[q]]);
    return a;
}

struct Seen { int gas; double ppm, um, transits, transitsSpots; };   // what one gas adds: largest band, transits for 3 sigma
struct View {
    int run; bool cloudy;
    Spectrum spectrum;
    tel::Curve tenthMonoxide{};                            // depth with a tenth of the CO
    double air=0, airSpots=0;                              // transits for 5 sigma against bare rock
    std::vector<Seen> gases;
};
struct Contest {                                           // living against one lifeless run, 3 sigma
    int run; bool cloudy;
    double transits, transitsSpots;
    double tenthMonoxide, tenthMonoxideSpots;              // had the lifeless air ten times less CO: chemistry knows it no better (docs/lifeless.md)
    double largestPpm, um;
};
struct Forecast {
    std::string reason;                                    // why there is none
    bool cloudDeck=false;                                  // a sea feeds clouds: cloudy views too
    double transitMinutes=0, distancePc=0, depthPpm=0, scaleHeightKm=0, ppmPerScaleHeight=0;
    double brightness=0;                                   // starlight at Earth against TRAPPIST-1: PRISM saturates above ~1.5
    tel::Curve noise{};                                    // one transit
    std::vector<View> views;
    std::vector<Contest> contests;
    double tells=0, tellsSpots=0, tellsTenthMonoxide=0;    // transits that tell life from every lifeless run (the worst of clear and cloudy)
};

inline Forecast forecast(const lifeless::Twin& t,const Input& in,double distancePc) {
    Forecast f;
    if (t.method!="photochemistry") { f.reason=t.reason.empty() ? "Hot rock: the air above its clouds is not solved." : t.reason; return f; }
    if (t.dead.moon) { f.reason="A moon crosses the star together with its planet: that spectrum is not modelled."; return f; }
    const double teff=value(t.dead,"starTemperatureK"), lum=value(t.dead,"starLuminositySun");
    const double R=6.371e6*value(t.dead,"radiusEarth"), Rs=6.957e8*(known(in.radiusSun) ? in.radiusSun : std::sqrt(lum)*(5772/teff)*(5772/teff));
    const double au=std::sqrt(lum/value(t.dead,"fluxEarth")), orbit=1.495978707e11*au;
    // Without a period: Kepler, with the star's mass from its luminosity's rough inverse if need be.
    const double days=known(in.periodDays) ? in.periodDays : 365.25*std::sqrt(au*au*au/(known(in.massSun) ? in.massSun : dmath::pow(lum,0.25)));
    f.distancePc=distancePc;
    f.transitMinutes=tel::transitSeconds(days,Rs,orbit,R)/60;
    f.depthPpm=1e6*R*R/(Rs*Rs);
    f.cloudDeck=t.dead.liquidWater;
    if (known(distancePc)) {
        f.noise=tel::noise({teff,Rs,distancePc},60*f.transitMinutes,outOfTransit);
        const tel::Star reference;
        const auto far=[](const tel::Star& s) { const double x=s.radiusM/s.distancePc; return x*x*tel::starlight(45,s.teffK); };   // 1.3 um, where PRISM is brightest
        f.brightness=far({teff,Rs,distancePc})/far(reference);
    }
    const auto& c0=t.column[lifeless::nominal];
    const double mean=44.01*c0.surface[chem::CO2]+28.01*(1-c0.surface[chem::CO2]);
    f.scaleHeightKm=8.314462618*t.input[lifeless::nominal].temperatureK[24]/(mean*1e-3*t.input[lifeless::nominal].gravity/100)/1000;
    f.ppmPerScaleHeight=1e6*2*R*f.scaleHeightKm*1000/(Rs*Rs);
    const tel::Curve rock{};
    const bool count=known(distancePc);
    for (int cloudy=0;cloudy<(f.cloudDeck ? 2 : 1);++cloudy) for (int r=0;r<lifeless::runs;++r) {
        if (!t.solved[r]) continue;
        auto a=air(t.input[r],t.column[r],R,Rs,orbit);
        if (cloudy) a.cloudPa=cloudShare*t.input[r].surfacePa;
        View v{r,cloudy!=0,spectrum::transit(a)};
        if (r!=lifeless::living) { auto low=a; for (auto& x : low.mix[spectrum::table::CO]) x/=10; v.tenthMonoxide=spectrum::transit(low).depth; }
        if (count) { v.air=tel::transits(v.spectrum.depth,rock,f.noise,5,false); v.airSpots=tel::transits(v.spectrum.depth,rock,f.noise,5,true); }
        for (int q=0;q<spectrum::gases;++q) {
            const auto less=spectrum::transit(a,q).depth;
            Seen s{q,0,0,0,0};
            for (int b=0;b<tel::prism;++b) if (const double d=1e6*(v.spectrum.depth[b]-less[b]); d>s.ppm) { s.ppm=d; s.um=spectrum::middleUm(b); }
            if (count) { s.transits=tel::transits(v.spectrum.depth,less,f.noise,3,false); s.transitsSpots=tel::transits(v.spectrum.depth,less,f.noise,3,true); }
            v.gases.push_back(s);
        }
        f.views.push_back(std::move(v));
    }
    for (const auto& live : f.views) if (live.run==lifeless::living) for (const auto& dead : f.views) {
        if (dead.run==lifeless::living || dead.cloudy!=live.cloudy) continue;
        Contest c{dead.run,live.cloudy,0,0,0,0,0,0};
        if (count) {
            c.tenthMonoxide=tel::transits(live.spectrum.depth,dead.tenthMonoxide,f.noise,3,false); c.tenthMonoxideSpots=tel::transits(live.spectrum.depth,dead.tenthMonoxide,f.noise,3,true);
            c.transits=tel::transits(live.spectrum.depth,dead.spectrum.depth,f.noise,3,false); c.transitsSpots=tel::transits(live.spectrum.depth,dead.spectrum.depth,f.noise,3,true);
        }
        for (int b=0;b<tel::prism;++b) if (const double d=1e6*(live.spectrum.depth[b]-dead.spectrum.depth[b]); std::abs(d)>std::abs(c.largestPpm)) { c.largestPpm=d; c.um=spectrum::middleUm(b); }
        f.tells=std::max(f.tells,c.transits); f.tellsSpots=std::max(f.tellsSpots,c.transitsSpots); f.tellsTenthMonoxide=std::max(f.tellsTenthMonoxide,c.tenthMonoxideSpots);
        f.contests.push_back(c);
    }
    return f;
}
} // namespace aiverse::genesis::exoplanet::forecast
