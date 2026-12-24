#pragma once
// The lifeless twin of a planet: the same star, orbit, body and water had life
// never started, and which gases tell the two apart (docs/lifeless.md).
//
//   climate   derive() without photosynthesis and biogenic methane, with rock
//             weathering a quarter of today's (no roots, soils or microbes): more CO2
//   air       photochemistry (ExoplanetPhotochem.h) from volcanoes, rock-water
//             methane, lightning, starlight, rain and escape. Four lifeless runs
//             span what is not known: `nominal`; `least` and `most` oxygen
//             (volcanoes, ocean sinks, lightning and the star's ultraviolet, which
//             varies tenfold between red dwarfs); `methane`, the largest flux
//             rocks could give
//   living    the planet of derive() through the same chemistry: its oxygen and
//             methane held, and the flux of methane that takes
//   O2 routes water lost while the star was young; a leaky cold trap (little
//             nitrogen); a dry planet whose CO2 does not recombine; CO2 split by
//             strong ultraviolet
//   hot rock  above 600 K gas and rock equilibrate (Venus): CO and O2 of the
//             hematite-magnetite buffer instead of the column
//
// A gas "separates" when the living planet has at least three times more of it
// than any lifeless run. It is evidence for life only as far as this list of
// lifeless sources is complete, never proof.
#include "Exoplanet.h"
#include "ExoplanetPhotochem.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <thread>
#include <vector>

namespace aiverse::genesis::exoplanet::lifeless {
using dmath::exp;
using dmath::log;
using dmath::pow;
using exoplanet::detail::clampd;
using exoplanet::detail::fmt;
namespace chem=photochem;

namespace ref {
inline constexpr const char* jpl="Burkholder et al. 2020, JPL Publication 19-5: rate constants and cross sections for atmospheric chemistry";
inline constexpr const char* kasting90="Kasting 1990, Origins of Life 20, 199: photochemistry of a lifeless CO2 air, rain and volcanic hydrogen";
inline constexpr const char* harman15="Harman et al. 2015, ApJ 812, 137: abiotic O2 around F-M stars; ocean uptake of O2 up to 1.4e-4 cm/s, of CO 1.2e-4 cm/s";
inline constexpr const char* harman18="Harman et al. 2018, ApJ 866, 56: lightning recombines CO and O2 on lifeless planets";
inline constexpr const char* kharecha05="Kharecha, Kasting & Siefert 2005, Geobiology 3, 53: a lifeless ocean takes up CO at 1e-9..1e-8 cm/s";
inline constexpr const char* ranjan23="Ranjan et al. 2023, ApJL 958, L15: abiotic CO and O2 on planets of late M dwarfs";
inline constexpr const char* luger15="Luger & Barnes 2015, Astrobiology 15, 119: oxygen left by water loss around young M dwarfs";
inline constexpr const char* wordsworth14="Wordsworth & Pierrehumbert 2014, ApJL 785, L20: abiotic oxygen where little N2 leaves a leaky cold trap";
inline constexpr const char* gao15="Gao et al. 2015, ApJ 806, 249: CO2 does not recombine on desiccated planets of M dwarfs";
inline constexpr const char* krissansen18="Krissansen-Totton, Olson & Catling 2018, Science Advances 4, eaao5747: CH4 with CO2 and little CO as a biosignature (CH4 > 0.1 %)";
inline constexpr const char* wogan20="Wogan, Krissansen-Totton & Catling 2020, PSJ 1, 58: volcanoes rarely give more than 10 Tmol CH4 a year, and then more CO than CH4";
inline constexpr const char* guzman13="Guzman-Marmolejo, Segura & Escobar-Briones 2013, Astrobiology 13, 550: abiotic methane of hydrothermal vents, up to 0.18 Tmol a year";
inline constexpr const char* berner01="Berner & Kothavala 2001, Am. J. Sci. 301, 182 (GEOCARB III): weathering before land plants a quarter of today's";
inline constexpr const char* schwartzman89="Schwartzman & Volk 1989, Nature 340, 457: biotic enhancement of weathering and the habitability of Earth";
inline constexpr const char* catling17="Catling & Kasting 2017, Atmospheric Evolution on Inhabited and Lifeless Worlds (CUP): volcanic hydrogen, redox balance";
inline constexpr const char* nair94="Nair et al. 1994, Icarus 111, 124: photochemistry of Mars, oxygen escape 1.2e8 atoms/cm2/s";
inline constexpr const char* frost91="Frost 1991, Rev. Mineral. 25, 1: oxygen fugacity buffers";
inline constexpr const char* fegley97="Fegley, Zolotov & Lodders 1997, Icarus 125, 416: oxidation state of Venus's lower atmosphere and surface";
inline constexpr const char* all[]={jpl,kasting90,harman15,harman18,kharecha05,ranjan23,luger15,wordsworth14,gao15,krissansen18,wogan20,guzman13,berner01,schwartzman89,catling17,nair94,frost91,fegley97};
}

inline constexpr double tmol=3.74e9;              // 1 Tmol a year on Earth in molecules/cm2/s
// The most methane rocks give: 10 Tmol with water to alter them (Krissansen-Totton
// et al. 2018), 1 Tmol from volcanoes alone (Wogan et al. 2020).
inline double methaneCeiling(const Planet& p) { return (value(p,"waterOceans")>1e-3 ? 10 : 1)*tmol; }
inline constexpr double kB=1.380649e-23;

enum Run { nominal, least, most, methane, living, runs };
inline constexpr const char* runNames[runs]={"nominal","least","most","methane","living"};

struct Gas { double live=0, nominal=0, low=0, high=0; bool separates=false; };   // mole fraction at the ground; O3 in Dobson units
struct Route { const char* id; bool active; std::string text; };
struct Twin {
    std::string method;                           // photochemistry, hot-rock, none
    std::string reason;                           // why there is no column
    Planet live, dead;
    double deadCoolK=0, deadWarmK=0;              // surface of the twin for bare weathering 0.5 and 0.1 of the rate with life
    bool alive=false;                             // derive() lets life change this air
    Gas co2, o2, o3, co, ch4, n2o, h2, h2o;
    double strato=0;                              // vapour above the cold trap of the lifeless planet, mole fraction
    double lostOceans=0, oxygenLeftBar=0, oxygenAfterSinksBar=0;   // route 1: before and after sinks
    double methaneNeeded=0;                       // flux that keeps the living air's methane, molecules/cm2/s
    double carbonPerMethane=0, deadCarbonPerMethane=0;   // CO/CH4: living, and the least of lifeless air with as much methane
    double methaneLimit=0;                        // the lifeless ceiling on this planet
    bool oxygenPair=false, carbonPair=false, monoxideGap=false, distinguishable=false;
    std::vector<Route> routes;
    std::vector<std::string> notes;
    std::array<chem::Result,runs> column;
    std::array<chem::Input,runs> input;
    std::array<bool,runs> solved{};
};

inline double overIce(double T) { return 611.15*exp(6143*(1/273.16-1/T)); }   // Pa (Marti & Mauersberger 1993)

// The cold trap sits where the coldest rising air is: colder than the mean
// tropopause at the skin temperature. 0.90 leaves 4 ppm of vapour above it on
// Earth, as measured; everywhere else it is a prediction.
inline constexpr double coldPoint=0.90;

// Temperature and vapour of a derived planet for the column. `dryPpm`: vapour of
// a planet that has lost its water.
inline chem::Input air(const Planet& p,const Input& in,double dryPpm) {
    chem::Input c;
    const double g=9.80665*value(p,"gravityG"), P=value(p,"pressurePa"), T=value(p,"surfaceK"), flux=value(p,"fluxEarth");
    // CO2 radiates its upper air colder than a grey skin: Mars ~140 K where the
    // skin is 177 K, 1-bar CO2 columns ~155-175 K (Kasting 1991), Earth's trace no less.
    const double share=clampd(value(p,"carbonDioxidePpm")*1e-6,0,1);
    const double skin=exoplanet::detail::skin(flux*1361/4*(1-value(p,"bondAlbedo")))*(1-0.2*share), water=value(p,"waterOceans");
    const double ocean=value(p,"oceanPermille")/1000;
    column::Air a;
    a.surfaceK=T; a.g=g;
    a.co2Pa=value(p,"carbonDioxidePpm")*1e-6*P; a.ch4Pa=value(p,"methanePpm")*1e-6*P;
    a.backgroundPa=std::max(P-a.co2Pa-a.ch4Pa,0.0);
    const bool sea=P>611 && ocean>0.002 && water>1e-3;
    a.wet=sea ? std::sqrt(clampd(ocean/0.71,0,1)) : 0;
    const auto prof=column::profile(a,skin);
    c.surfacePa=std::max(P,1.0); c.gravity=100*g; c.co2=value(p,"carbonDioxidePpm")*1e-6;
    constexpr int n=column::detail::layers;
    double tropopause=0;
    for (int i=0;i<chem::layers;++i) {
        const double lp=chem::layerPa(c.surfacePa,i);
        int j=0;
        while (j<n-1 && prof.lev[j+1]>lp) ++j;
        const double w=clampd(log(prof.lev[j]/lp)/log(prof.lev[j]/prof.lev[j+1]),0,1);
        c.temperatureK[i]=clampd(prof.T[j]+w*(prof.T[j+1]-prof.T[j]),100,900);
        if (tropopause==0 && c.temperatureK[i]<=skin*1.0001) tropopause=lp;
        // Vapour as on the climate's profile; ice-saturated on frozen worlds at the 20 % of Mars's air.
        const double e=std::max(c.temperatureK[i]<273.16 ? overIce(c.temperatureK[i]) : column::detail::es(c.temperatureK[i]),1e-30);
        double x;
        if (sea) x=0.77*a.wet*std::sqrt(std::sqrt(lp/c.surfacePa))*e/lp;
        else if (water>1e-3 && T<330) x=std::min(0.2*overIce(T)/c.surfacePa,e/lp);
        else x=known(in.waterVapourPpm) ? in.waterVapourPpm*1e-6 : dryPpm*1e-6;
        c.vapour[i]=std::min(i ? c.vapour[i-1] : 0.9,x);
    }
    c.trap=0;
    if (sea) {
        const double cold=coldPoint*skin, trapPa=tropopause*pow(coldPoint,3.5), x=clampd(overIce(cold)/std::max(trapPa,1.0),0,1);
        for (int i=0;i<chem::layers;++i) {
            const double lp=chem::layerPa(c.surfacePa,i);
            if (lp>trapPa) { c.trap=i+1; c.vapour[i]=std::max(c.vapour[i],std::min(x,c.vapour[0])); }
            else c.vapour[i]=std::min(x,c.vapour[i ? i-1 : 0]);
        }
    } else for (int i=0;i<chem::layers;++i) if (chem::layerPa(c.surfacePa,i)>0.05*c.surfacePa) c.trap=i+1;
    c.albedo=0.25;
    c.visible=flux;
    c.rain=clampd(double(p.env.rain_mm)/900,0,5);
    return c;
}

// What an uncertain star, ground and sky do in each run.
struct Knobs { double volcanoes, sink, lightning, spread; };
inline constexpr Knobs knobs[runs]={{1,1e-8,1,0},{3,1.4e-4,3,-1},{0.1,1e-8,0,1},{3,1e-8,1,0},{1,1.4e-4,1,0}};

inline void ground(chem::Input& c,Run run,const Planet& p,const Planet& live) {
    using namespace chem;
    const auto& k=knobs[run];
    auto set=[&](int q,double dep,double flux=0,double held=-1) { c.ground[q]={dep,flux,held}; };
    const double mass=value(p,"massEarth"), radius=value(p,"radiusEarth"), at=value(p,"atAgeGyr"), age=at>0 ? at : value(p,"ageGyr");
    // Outgassing per area, Earth = 1: heat fades as t^-1/2; Mars-size planets keep a stagnant lid (as in derive()).
    const double vent=mass/(radius*radius)*pow(std::max(age,0.05)/4.57,-0.5)*std::max(clampd((mass-0.3)/0.3,0,1),0.01)*
                      (run==most && value(p,"waterOceans")<=1e-3 ? 0 : 1);        // a planet dried to its mantle: no steam-driven volcanoes
    const bool wet=value(p,"oceanPermille")>2 && p.liquidWater;
    // no sea, no dissolved iron or sulfur to meet O2
    const double sink=wet ? k.sink : 1e-8;
    set(CO2,0,0,c.co2);
    // Weathering holds the CO2 of a planet with a sea; elsewhere CO2 and CO share one stock.
    c.carbonClosed=!wet;
    set(H2,0,1e10*vent*k.volcanoes);
    set(CO,1e-8,1e8*vent*k.volcanoes);
    set(CH4,0,run==methane ? methaneCeiling(p)*vent : 1.1e9*vent*k.volcanoes);  // 0.3 Tmol/yr
    set(O2,sink); set(O3,0.07);
    set(NO,0.016,(p.liquidWater ? 1e8 : 1e6)*k.lightning); set(NO2,0.1); set(HNO3,1); set(HNO2,0.5); set(HO2NO2,0.2); set(N2O5,1); set(NO3,1); set(HNO,1);
    set(H,1); set(O,1); set(OH,1); set(HO2,1); set(H2O2,0.5); set(HCO,0.1); set(H2CO,0.2); set(CH3OOH,0.2); set(N2O,0); set(C2H6,1e-5);
    // Dissociative recombination of O2+ throws O out at up to 6.5 km/s: it
    // leaves Mars, not larger bodies. Its ground takes nothing (Nair et al. 1994).
    if (11.19*std::sqrt(mass/radius)<6.5) {
        c.oxygenEscape=1.2e8;
        for (int q : {O2,O3,H2O2,HO2,H,O,OH,CO}) c.ground[q].deposition=0;
    }
    // Gao et al. 2015: on a dry planet nothing leaves the air's own balance.
    if (run==most && value(p,"waterOceans")<=1e-3) { for (auto& x : c.ground) x.deposition=0; c.hydrogenEscape=false; }
    if (run==living) {
        const double prod=live.photosynthesisPermille/1000, o2=value(live,"oxygenPermille")/1000, ch4=value(live,"methanePpm")*1e-6;
        if (o2>1e-5) { set(O2,0,0,o2); c.o2=o2; set(CO,0.03,1e8*vent+1e11*prod); set(H2,4.8e-4,1e10*vent+1e10*prod); }   // soils and sea
        else { set(CO,1.2e-4,1e8*vent); set(H2,2.4e-4,1e10*vent); }          // microbes eat both as fast as the sea takes them up
        if (ch4>1e-9) set(CH4,0,0,ch4);
        set(N2O,0,1.5e9*prod*(o2>1e-3 ? 1 : 0.1));
        set(NO,0.016,1e8+7e8*prod*(o2>1e-3 ? 1 : 0));
    }
    const double teff=value(p,"starTemperatureK");
    // Ultraviolet at a given temperature: ~10x between M dwarfs (France et al. 2016), little between old Suns.
    const double s=1+2*clampd((5200-teff)/1200,0,1), f=k.spread>0 ? s : k.spread<0 ? 1/s : 1;
    c.photons=starlight(teff,value(p,"fluxEarth"),f,1/f);
}

// CO and O2 of CO2 resting on hot rock that holds hematite and magnetite
// (Frost 1991: log fO2 = -25497.5/T + 14.330); CO + 1/2 O2 = CO2, JANAF.
struct Hot { double co=0, o2=0; };
inline Hot hotRock(double T,double P,double co2) {
    const double bar=P/1e5, f=pow(10.0,-25497.5/T+14.330+0.019*(bar-1)/T), K=exp((282400-86.8*T)/(8.314462618*T));
    return {co2/(K*std::sqrt(f)),f/bar};
}

inline Twin twin(const exoplanet::Input& in) {
    using chem::O2; using chem::CO2; using chem::O3; using chem::CO; using chem::CH4; using chem::N2O; using chem::H2; using chem::H2O; using chem::layers;
    Twin t;
    t.live=derive(in);
    t.alive=t.live.stage>=Stage::microbial;
    exoplanet::Input dead=in;
    dead.lifeless=true;
    // A living planet's measured air is life's work: its twin's is derived. A dead planet keeps its own.
    if (t.alive) dead.pressurePa=dead.carbonDioxidePpm=dead.oxygenPpm=dead.methanePpm=dead.temperatureC=dead.bondAlbedo=unknown;
    t.dead=derive(dead);
    if (t.alive) {
        auto at=[&](double w) { exoplanet::Input x=dead; x.bareWeathering=w; return value(derive(x),"surfaceK"); };
        t.deadCoolK=at(0.5); t.deadWarmK=at(0.1);
    }
    const double P=value(t.dead,"pressurePa"), T=value(t.dead,"surfaceK"), mass=value(t.dead,"massEarth"), radius=value(t.dead,"radiusEarth");
    const double g=mass/(radius*radius), at=value(t.dead,"atAgeGyr"), age=at>0 ? at : value(t.dead,"ageGyr");
    const std::string surface=t.dead.surface;
    if (surface=="envelope") { t.method="none"; t.reason="A deep hydrogen envelope: its gases are in the `spectrum` values."; return t; }
    if (T>=419 && T<=421 && value(t.dead,"waterOceans")>1e-3) { t.method="none"; t.reason="The climate finds no wet balance under this little air: the sea boils."; return t; }
    // Its sunlight is that of one star; a second one with a real share would need its own ultraviolet.
    if (t.dead.suns.size()>1 && value(t.dead,"otherStarsFluxEarth")>0.05*value(t.dead,"fluxEarth")) { t.method="none"; t.reason="Several stars light this planet: the photochemistry of their mixed ultraviolet is not modelled."; return t; }
    if (P<100) { t.method="none"; t.reason="No air worth the name."; return t; }

    // ---- route 1: oxygen left by the water lost around the young star ------------------------------
    const double water0=known(in.waterOceans) ? in.waterOceans : 1;
    t.lostOceans=std::min(value(t.dead,"youngWaterLossOceans"),water0);
    if (value(t.dead,"youngWaterLossOceans")>0) {
        // One ocean leaves 237 bar of O2 on Earth. While hydrogen drags oxygen along, part of it goes too.
        t.oxygenLeftBar=237*g/(radius*radius)*t.lostOceans*value(t.dead,"youngOxygenKept");
        // Volcanic gases and fresh crust: 5e9 O2/cm2/s on Earth today (half of the hydrogen flux), more before.
        const double vent=mass/(radius*radius)*std::max(clampd((mass-0.3)/0.3,0,1),0.01);
        t.oxygenAfterSinksBar=std::max(0.0,t.oxygenLeftBar-37*vent*g*2*std::sqrt(age/4.57));
    }
    t.co2={value(t.live,"carbonDioxidePpm")*1e-6,value(t.dead,"carbonDioxidePpm")*1e-6,0,0,false};
    t.co2.low=t.co2.high=t.co2.nominal;
    const double leftShare=t.oxygenAfterSinksBar>0 ? t.oxygenAfterSinksBar/(t.oxygenAfterSinksBar+P/1e5) : 0;

    if (T>600) {
        t.method="hot-rock";
        const auto h=hotRock(T,P,t.co2.nominal);
        t.co={h.co,h.co,h.co,h.co,false}; t.o2={h.o2,h.o2,h.o2,std::max(h.o2,leftShare),false};
        t.notes.push_back("The ground is "+fmt("%.0f",T-273.15)+" C: gas and rock react, and rust-bearing rock (hematite and magnetite) sets CO near "+
                          fmt("%.2g",1e6*h.co)+" ppm and leaves no free oxygen. Light-driven chemistry above the clouds (chlorine, sulfur) is not solved here.");
    } else {
        t.method="photochemistry";
        const bool dry=value(t.dead,"waterOceans")<=1e-3;
        const double dryPpm[runs]={1,30,0.1,1,1};
        std::vector<std::thread> pool;
        for (int r=0;r<runs;++r) {
            if (r==living && !t.alive) continue;
            const Planet& p=r==living ? t.live : t.dead;
            t.input[r]=air(p,in,dryPpm[r]);
            ground(t.input[r],Run(r),p,t.live);
            t.solved[r]=true;
        }
        for (int r=0;r<runs;++r) if (t.solved[r]) pool.emplace_back([&t,r] { t.column[r]=chem::solve(t.input[r]); });
        for (auto& x : pool) x.join();
        auto gas=[&](int q) {
            Gas x;
            // CO and O2 that pile up add to the air: shares of the sum.
            auto get=[&](int r) {
                const auto& s=t.column[r];
                const double all=std::max(1.0,s.surface[CO2]+s.surface[CO]+s.surface[O2]);
                return q==O3 ? s.column[O3]/2.687e16 : s.surface[q]/all;
            };
            x.nominal=x.low=x.high=get(nominal);
            for (int r : {least,most,methane}) { x.low=std::min(x.low,get(r)); x.high=std::max(x.high,get(r)); }
            if (t.solved[living]) x.live=get(living);
            return x;
        };
        t.o2=gas(O2); t.o3=gas(O3); t.co=gas(CO); t.ch4=gas(CH4); t.n2o=gas(N2O); t.h2=gas(H2); t.h2o=gas(H2O);
        t.o2.high=std::min(std::max(t.o2.high,leftShare),1.0);
        t.strato=t.input[nominal].vapour[std::min(t.input[nominal].trap,layers-1)];
        for (Gas* x : {&t.o2,&t.o3,&t.ch4,&t.n2o}) x->separates=t.alive && x->live>3*std::max(x->high,1e-12);
        const auto& photonic=t.column[most];
        t.routes.push_back({"dry",dry,dry ? "Its water is gone: with little hydrogen in the air CO and O recombine slowly."
                                          : "Not dry: water keeps the catalysts that turn CO and O2 back into CO2."});
        t.routes.push_back({"ultraviolet",t.co2.nominal>0.01 && photonic.surface[O2]>1e-4,
            "Starlight splits "+fmt("%.2g",t.column[nominal].co2Photolysis)+" CO2/cm2/s; up to "+fmt("%.2g",100*photonic.surface[O2])+" % O2 stays in the air at the ground."});
    }
    const double nitrogen=std::max(P-t.co2.nominal*P,0.0)/1e5;
    t.routes.insert(t.routes.begin(),{"cold-trap",t.strato>1e-3,
        "With "+fmt("%.2g",nitrogen)+" bar of nitrogen the cold trap lets "+fmt("%.2g",1e6*t.strato)+" ppm of vapour through"+
        (t.strato>1e-3 ? ": water splits high up, its hydrogen leaves and oxygen stays." : ", too little to lose water fast.")});
    t.routes.insert(t.routes.begin(),{"water-loss",t.oxygenAfterSinksBar>0.01,
        value(t.dead,"youngWaterLossOceans")>0 ? "The young star could take "+fmt("%.2g",t.lostOceans)+(fmt("%.2g",t.lostOceans)=="1" ? " ocean" : " oceans")+" of water, leaving up to "+fmt("%.3g",t.oxygenLeftBar)+
            " bar of O2; "+fmt("%.3g",t.oxygenAfterSinksBar)+" bar would outlast volcanic gases if no magma ocean took it."
        : "The young star never pushed it past the runaway edge."});

    // ---- pairs --------------------------------------------------------------------------------------
    const double vent=mass/(radius*radius)*pow(std::max(age,0.05)/4.57,-0.5);
    t.methaneLimit=methaneCeiling(t.dead)*vent*std::max(clampd((mass-0.3)/0.3,0,1),0.01);
    if (t.solved[living]) {
        const auto& l=t.column[living];
        t.methaneNeeded=t.input[living].ground[CH4].held>=0 ? std::max(l.supplied[CH4],0.0) : 0;
        t.oxygenPair=l.surface[O2]>1e-3 && t.methaneNeeded>t.methaneLimit;
        // A lifeless planet could reach the same methane with less loss, but not without CO beside it.
        t.carbonPerMethane=l.surface[CO]/std::max(l.surface[CH4],1e-30);
        t.deadCarbonPerMethane=1e30;
        for (int r : {nominal,least,most,methane}) if (3*t.column[r].surface[CH4]>l.surface[CH4])
            t.deadCarbonPerMethane=std::min(t.deadCarbonPerMethane,t.column[r].surface[CO]/t.column[r].surface[CH4]);
        t.carbonPair=l.surface[CH4]>1e-4 && t.co2.live>1e-4 && 3*t.carbonPerMethane<t.deadCarbonPerMethane && t.methaneNeeded>t.methaneLimit;
        t.distinguishable=t.oxygenPair || t.carbonPair || t.o2.separates;
        if (t.o2.live>1e-3 && !t.o2.separates) t.notes.push_back("Oxygen alone would not be evidence of life here: lifeless routes could give as much.");
        else if (t.o2.separates) t.notes.push_back("No lifeless route tried here gives a third of its oxygen.");
        if (t.oxygenPair) t.notes.push_back("Oxygen destroys methane: keeping both takes "+fmt("%.2g",t.methaneNeeded/tmol)+" Tmol of CH4 per Earth area a year, more than the "+
                                            fmt("%.2g",t.methaneLimit/tmol)+" rocks could give.");
        if (t.carbonPair) t.notes.push_back("Methane beside CO2 with little CO: it takes "+fmt("%.2g",t.methaneNeeded/tmol)+" Tmol of CH4 per Earth area a year, more than the "+
                                            fmt("%.2g",t.methaneLimit/tmol)+" rocks could give, and volcanoes that gave it would give more CO.");
        if (!t.distinguishable) t.notes.push_back("These gases do not tell the living planet from its lifeless twin.");
        // Weak alone: rocks, lightning or a wetter air could also keep CO low.
        t.monoxideGap=t.co2.live>0.01 && t.co.low>1e-3 && 3*l.surface[CO]<t.co.low;
        if (t.monoxideGap) t.notes.push_back("A lifeless air here would hold at least "+fmt("%.2g",100*t.co.low)+" % CO, the living one "+fmt("%.2g",100*l.surface[CO])+
                                             " %, for microbes eat it. Much CO would speak against life; little CO is only a hint for it.");
        t.notes.push_back(std::string("Rocks without roots, soils and microbes weather slower, so more CO2 stays in the air")+
                          (t.co2.nominal>1.02*t.co2.live ? "" : " (not on this planet)")+": the twin is at "+fmt("%.0f",value(t.dead,"surfaceK")-273.15)+" C ("+
                          fmt("%.0f",t.deadCoolK-273.15)+" to "+fmt("%.0f",t.deadWarmK-273.15)+" C for weathering at 0.5 to 0.1 of today's), the living planet at "+
                          fmt("%.0f",value(t.live,"surfaceK")-273.15)+" C."+
                          (value(t.dead,"surfaceK")<value(t.live,"surfaceK")-0.5 && value(t.live,"methanePpm")>0 ? " It is cooler all the same: it lacks the methane that warms the living planet." : ""));
    }
    return t;
}
} // namespace aiverse::genesis::exoplanet::lifeless
