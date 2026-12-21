#pragma once
// Checks of the transit spectra and the telescope (docs/spectrum.md): Earth as
// seen from afar, and published forecasts for TRAPPIST-1 e with the airs their
// authors assumed.
#include "ExoplanetForecast.h"
#include "ExoplanetLifelessCheck.h"
#include <cstdio>
#include <string>
#include <vector>

namespace aiverse::genesis::exoplanet::spectrum::check {
namespace chem=photochem;
namespace tel=telescope;
inline constexpr double eRadiusM=0.920*6.371e6, eGravity=9.80665*0.692/(0.920*0.920), eOrbitM=0.02925*1.495978707e11;
inline constexpr double outSeconds=9000;

inline const chem::Input& modernEarth() {
    static const auto in=[] { for (const auto& c : lifeless::check::cases()) if (std::string(c.id)=="earth") return c.input; return chem::Input{}; }();
    return in;
}
inline Air earth() {
    static const auto r=chem::solve(modernEarth());
    return forecast::air(modernEarth(),r,6.371e6,6.957e8,1.495978707e11);
}
// Modern Earth's air with other CO2 and CH4 (well mixed) on TRAPPIST-1 e: 1 bar, ground 285 K, stratosphere 180 K.
inline Air earthOnE(double co2,double ch4,double cloudPa=0) {
    auto in=modernEarth();
    const auto like=lifeless::check::columnAir(1e5,100*eGravity,285,180,co2,0.77,4e-6);
    in.surfacePa=like.surfacePa; in.gravity=like.gravity; in.co2=co2; in.temperatureK=like.temperatureK; in.vapour=like.vapour; in.trap=like.trap;
    in.ground[chem::CO2]={0,0,co2}; in.ground[chem::CH4]={0,0,ch4}; in.ground[chem::N2O]={0,0,3.3e-7};
    in.photons=chem::starlight(2566,0.646); in.visible=0.05;
    auto a=forecast::air(in,chem::solve(in),eRadiusM,tel::Star{}.radiusM,eOrbitM);
    a.cloudPa=cloudPa;
    return a;
}
inline tel::Curve noise(bool ideal,double out=outSeconds) {
    tel::Star s; s.ideal=ideal;
    return tel::noise(s,tel::transitSeconds(6.101013,s.radiusM,eOrbitM,eRadiusM),out);
}
// Error of the depth in bins twice as wide (R = 30) from 0.6 to 5 um: mean, and median over the bins.
struct Errors { double meanPpm, medianPpm; };
inline Errors errors(const tel::Curve& e,double transits) {
    std::vector<double> v;
    for (int b=0;b+1<tel::prism && middleUm(b)<5;b+=2) v.push_back(1e6/std::sqrt((1/(e[b]*e[b])+1/(e[b+1]*e[b+1]))*transits));
    double s=0;
    for (double x : v) s+=x;
    std::sort(v.begin(),v.end());
    return {s/double(v.size()),v[v.size()/2]};
}
// CO2 at 4.2-4.4 um against 3.7-4.1 um, as Allen et al. 2025 test it; `ratio`: the depth is
// divided by that of TRAPPIST-1 b (0.71 %, 36 minutes), whose noise comes on top.
inline tel::Curve pairNoise() {
    auto e=noise(false);
    const double in=tel::transitSeconds(6.101013,tel::Star{}.radiusM,eOrbitM,eRadiusM), more=(1/2160.0+1/outSeconds)/(1/in+1/outSeconds), k=0.00500/0.0071;
    for (auto& x : e) x*=std::sqrt(1+k*k*more);
    return e;
}
inline double carbonBand(const Air& a,double transits,bool ratio) {
    const auto e=ratio ? pairNoise() : noise(false);
    const auto d=transit(a).depth;
    const auto in=tel::mean(d,e,4.2,4.4), off=tel::mean(d,e,3.7,4.1);
    return (in.value-off.value)/std::sqrt((in.error*in.error+off.error*off.error)/transits);
}
struct Row { std::string what; double ours, low, high; const char* unit; const char* source; bool known=false; bool ok() const { return ours>=low && ours<=high; } };
inline std::vector<Row> rows() {
    std::vector<Row> v;
    const auto e=earth();
    const auto s=transit(e);
    v.push_back({"Earth: lowest ray that is not bent past the Sun",s.edgeM/1000,11.5,14,"km","12.6, Macdonald & Cowan 2019"});
    const auto real=noise(false), ideal=noise(true,2*0.954*3600);
    v.push_back({"error of one visit to e, R = 30, mean of 0.6-5 um",errors(real,1).meanPpm,210,250,"ppm","221-244, Glidden et al. 2025 (sets the excess noise)"});
    v.push_back({"error of four visits, R = 30, median",errors(real,4).medianPpm,35,65,"ppm","about 50, Espinoza et al. 2025"});
    const auto allen=earthOnE(0.042,1.8e-6);
    v.push_back({"15 transits, CO2 at 4.3 um, 1 bar, 100 times Earth's CO2",carbonBand(allen,15,false),3.9,5.6,"sigma","4.3-5.3: found at 3 sigma in 90 % and at 5 sigma in 60 % of trials, Allen et al. 2025"});
    v.push_back({"the same with the noise of planet b's transit added",carbonBand(allen,15,true),3.9,5.6,"sigma","the same; unclear how much of it their test holds",true});
    const auto evans=earthOnE(0.036,2.38e-5);
    const auto full=transit(evans).depth;
    auto without=[&](int gas,double n) { return tel::significance(full,transit(evans,gas).depth,ideal,n,false); };
    v.push_back({"photon noise, 10 transits: CO2 of a 1 bar Earth",without(table::CO2,10),5,30,"sigma","above 5, Mikal-Evans 2022"});
    v.push_back({"photon noise, 20 transits: CH4 at 24 ppm",without(table::CH4,20),2.6,7.4,"sigma","3.7, Mikal-Evans 2022 (a retrieval)"});
    // They take as long outside the transit as inside.
    const auto equal=noise(true,tel::transitSeconds(6.101013,tel::Star{}.radiusM,eOrbitM,eRadiusM));
    v.push_back({"photon noise: transits for 5 sigma, wet 1 bar air, clear",tel::transits(transit(earthOnE(4e-4,1.8e-6)).depth,tel::Curve{},equal,5,false),6.5,26,"","13, Lustig-Yaeger et al. 2019 (own air)"});
    v.push_back({"the same with clouds from 0.1 bar",tel::transits(transit(earthOnE(4e-4,1.8e-6,1e4)).depth,tel::Curve{},equal,5,false),11.5,46,"","23, Lustig-Yaeger et al. 2019 (own clouds)"});
    v.push_back({"photon noise, 10 transits: H2O",without(table::H2O,10),0.9,3.6,"sigma","1.8, Mikal-Evans 2022 (a retrieval)"});
    return v;
}
// The dated forecast of docs/forecast-trappist-1e.md: what `transits` pairs of e and b
// (GO 6456 and 9256) should show for each air the model allows, in sigma.
inline std::string program(const Input& planet,double transits) {
    const auto e=pairNoise();
    const tel::Curve rock{};
    std::string o="| air | clouds | against bare rock | CO2 | CO | CH4 | H2O |\n|---|---|---|---|---|---|---|\n", life="| living air against lifeless | clouds | sigma | with a tenth of the CO | chance of 3 sigma |\n|---|---|---|---|---|\n";
    char b[256];
    auto normal=[](double x) { return 0.5*std::erfc(-x/std::sqrt(2.0)); };
    for (bool kept : {false,true}) {
        auto in=planet;
        in.retained=kept;
        const auto t=lifeless::twin(in);
        const auto f=forecast::forecast(t,in,in.distancePc);
        for (const auto& v : f.views) {
            auto a=forecast::air(t.input[v.run],t.column[v.run],eRadiusM,tel::Star{}.radiusM,eOrbitM);
            if (v.cloudy) a.cloudPa=forecast::cloudShare*t.input[v.run].surfacePa;
            auto gas=[&](int q) { return tel::significance(v.spectrum.depth,transit(a,q).depth,e,transits,true); };
            std::snprintf(b,sizeof b,"| %s, %s | %s | %.1f | %.1f | %.1f | %.1f | %.1f |\n",kept ? "0.7 bar, sea" : "17 mbar, dry",v.run==lifeless::living ? "living" : (std::string("lifeless ")+lifeless::runNames[v.run]).c_str(),
                          v.cloudy ? "yes" : "no",tel::significance(v.spectrum.depth,rock,e,transits,true),gas(table::CO2),gas(table::CO),gas(table::CH4),gas(table::H2O));
            o+=b;
            if (!kept || v.run==lifeless::living) continue;
            for (const auto& l : f.views) if (l.run==lifeless::living && l.cloudy==v.cloudy) {
                const double s=tel::significance(l.spectrum.depth,v.spectrum.depth,e,transits,true), less=tel::significance(l.spectrum.depth,v.tenthMonoxide,e,transits,true);
                std::snprintf(b,sizeof b,"| %s | %s | %.1f | %.1f | %.0f %% (%.0f %%) |\n",lifeless::runNames[v.run],v.cloudy ? "yes" : "no",s,less,100*normal(s-3),100*normal(less-3));
                life+=b;
            }
        }
    }
    return o+"\n"+life;
}
// An air and our heights as text for tools/validation/spectrum_lbl.py.
inline std::string dump(const Air& a) {
    std::string o;
    char b[64];
    auto put=[&](double v) { std::snprintf(b,sizeof b,"%.8g ",v); o+=b; };
    put(a.gravity); put(a.radiusM); put(a.starRadiusM); put(a.orbitM); o+="\n";
    for (std::size_t i=0;i<a.pressurePa.size();++i) { put(a.pressurePa[i]); put(a.temperatureK[i]); for (const auto& q : a.mix) put(q[i]); o+="\n"; }
    o+="bands\n";
    const auto s=transit(a);
    for (double h : s.heightM) put(h/1000);
    return o+"\n";
}
} // namespace aiverse::genesis::exoplanet::spectrum::check
