#pragma once
// Checks of the lifeless twin and its photochemistry (docs/lifeless.md): four
// columns with prescribed boundaries, solved also by an independent model
// (tools/validation/photochem_reference.py runs Photochem on them), and the
// measured air of Earth, Mars and Venus.
#include "ExoplanetCatalog.h"
#include "ExoplanetLifeless.h"
#include <cstdio>
#include <string>
#include <vector>

namespace aiverse::genesis::exoplanet::lifeless::check {
using namespace photochem;

struct Case { const char* id; const char* name; photochem::Input input; };

// A moist adiabat to an isothermal top, the usual set-up of the published columns.
// `strato` > 0: vapour above the cold trap.
inline photochem::Input columnAir(double surfacePa,double gravity,double surfaceK,double topK,double co2,double humidity,double strato) {
    photochem::Input in;
    in.surfacePa=surfacePa; in.gravity=gravity; in.co2=co2;
    const double rd=8314.0/(44*co2+28*(1-co2)), cp=1004-150*co2;
    double T=surfaceK, lp=log(surfacePa), x=1;
    for (int i=0;i<layers;++i) {
        const double p=layerPa(surfacePa,i), d=(log(p)-lp)/20;
        for (int s=0;s<20;++s) {
            const double e=column::detail::es(T)/exp(lp+s*d), q=0.622*e/(1-e);
            T=std::max(T*exp((rd/cp)*(1+2.5e6*q/(rd*T))/(1+2.5e6*2.5e6*q*0.622/(cp*rd*T*T))*d),topK*0.999);
        }
        lp=log(p);
        const double t=in.temperatureK[i]=std::max(T,topK);
        x=std::min(x,humidity*std::sqrt(std::sqrt(p/surfacePa))*(t<273 ? overIce(t) : column::detail::es(t))/p);
        if (t>topK) in.trap=i+1;
        else if (strato>0) x=strato;
        in.vapour[i]=x;
    }
    return in;
}
inline std::vector<Case> cases() {
    std::vector<Case> out;
    auto set=[](photochem::Input& in,int q,double dep,double flux=0,double held=-1) { in.ground[q]={dep,flux,held}; };
    // Lifeless 0.9 bar CO2, 0.1 bar N2, 288 K (Ranjan et al. 2020, 2023): Sun and TRAPPIST-1.
    for (int k=0;k<2;++k) {
        auto in=columnAir(1e5,980,288,175,0.9,0.6,0);
        set(in,CO2,0,0,0.9); set(in,H2,0,3e10); set(in,CO,1e-8,1e8); set(in,CH4,0,3e8); set(in,O2,1e-8); set(in,O3,0.4);
        for (int q : {H,O,OH,HO2,NO3}) set(in,q,1);
        set(in,H2O2,0.5); set(in,H2CO,0.1); set(in,HCO,0.1); set(in,HNO3,4); set(in,NO,0.02,1e8); set(in,NO2,0.02); set(in,CH3OOH,0.1);
        set(in,HNO2,0.5); set(in,HO2NO2,0.5); set(in,N2O5,4); set(in,C2H6,1e-5);
        in.photons=starlight(k ? 2566 : 5772,k ? 0.592 : 1); in.visible=k ? 0.05 : 1; in.albedo=0;
        out.push_back({k ? "co2-trappist-1" : "co2-sun",k ? "0.9 bar CO2, TRAPPIST-1" : "0.9 bar CO2, Sun",in});
    }
    {   // Modern Earth with today's sources.
        auto in=columnAir(101325,980,288,210,4e-4,0.77,4e-6);
        in.o2=0.21;
        set(in,O2,0,0,0.2095); set(in,CO2,0,0,4e-4); set(in,CO,0.03,3.7e11); set(in,CH4,0,1.2e11); set(in,H2,4.8e-4,2e10); set(in,N2O,0,1.5e9);
        set(in,NO,0.016,1.5e9); set(in,NO2,0.1); set(in,O3,0.07); set(in,H2O2,0.5); set(in,HNO3,1); set(in,H2CO,0.2); set(in,CH3OOH,0.2);
        set(in,HO2,1); set(in,HNO2,0.5); set(in,HO2NO2,0.2); set(in,OH,1);
        in.photons=starlight(5772,1);
        out.push_back({"earth","modern Earth",in});
    }
    {   // Mars: 300 ppm of vapour, oxygen lost to space, nothing to the ground (Nair et al. 1994).
        auto in=columnAir(610,373,214,140,0.955,0,0);
        for (int i=0;i<layers;++i) {
            const double p=layerPa(610,i);
            in.vapour[i]=std::min(i ? in.vapour[i-1] : 3e-4,overIce(in.temperatureK[i])/p);
            if (p>30) in.trap=i+1;
        }
        in.rain=0; in.oxygenEscape=1.2e8; in.photons=starlight(5772,0.43); in.visible=0.43;
        set(in,CO2,0,0,0.955);
        out.push_back({"mars","Mars",in});
    }
    return out;
}

// A case as JSON for tools/validation/photochem_reference.py: inputs and our answer.
inline std::string dump(const Case& c,const Result& r) {
    std::string o;
    char b[96];
    auto num=[&](double v) { std::snprintf(b,sizeof b,"%.8g",v); o+=b; };
    auto key=[&](const char* k) { o+="\""; o+=k; o+="\":"; };
    auto list=[&](const char* k,int n,auto f) { key(k); o+="["; for (int i=0;i<n;++i) { if (i) o+=","; num(f(i)); } o+="],\n"; };
    auto gases=[&](const char* k,auto f) { key(k); o+="{"; for (int q=0;q<species;++q) { if (q) o+=","; key(names[q]); num(f(q)); } o+="},\n"; };
    const auto& in=c.input;
    o="{";
    key("surfacePa"); num(in.surfacePa); o+=","; key("gravity"); num(in.gravity); o+=","; key("albedo"); num(in.albedo); o+=",";
    key("rain"); num(in.rain); o+=","; key("oxygenEscape"); num(in.oxygenEscape); o+=","; key("trapKm"); num(in.trap ? r.heightKm[in.trap-1] : 0); o+=",\n";
    list("edgeNm",uv::bins+1,[&](int i) { return uv::edgeNm[i]; });
    list("photons",uv::bins,[&](int i) { return in.photons[i]; });
    list("heightKm",layers,[&](int i) { return r.heightKm[i]; });
    list("pressurePa",layers,[&](int i) { return r.pressurePa[i]; });
    list("temperatureK",layers,[&](int i) { return in.temperatureK[i]; });
    list("vapour",layers,[&](int i) { return in.vapour[i]; });
    list("eddy",layers,[&](int i) { return std::max(i<in.trap ? 1e5 : 0.0,std::min(1.1e13/std::sqrt(r.density[i]),1e8)); });
    gases("surface",[&](int q) { return r.surface[q]; });
    gases("middle",[&](int q) { return r.mix[24][q]; });
    gases("column",[&](int q) { return r.column[q]; });
    key("ground"); o+="{";
    for (int q=0;q<species;++q) {
        if (q) o+=",";
        key(names[q]); o+="{"; key("deposition"); num(in.ground[q].deposition); o+=","; key("flux"); num(in.ground[q].flux); o+=","; key("held"); num(in.ground[q].held); o+="}";
    }
    return o+"}}\n";
}

// Our number against a measured one, with the factor we accept.
struct Row { std::string what; double ours, low, high; const char* unit; const char* source; bool ok() const { return ours>=low && ours<=high; } };
} // namespace aiverse::genesis::exoplanet::lifeless::check
