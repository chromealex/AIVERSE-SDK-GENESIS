// Science S4d. Couple the heat deposited in Enceladus to its orbit integration.
#pragma once
#include "Interior.h"
#include "Orbit.h"

namespace coupled::ice {
namespace geo = ::coupled::interior;
namespace prior = ::history::ice;

struct Case {
    const char* name;
    geo::Options options;
    bool locked;
};

inline std::vector<Case> cases(bool enceladus) {
    std::vector<Case> list{{enceladus ? "locked" : "forced",{},true},
        {"salt",{.5,0},true}, {"ammonia",{0,1.5},true},
        {"stiff",{0,0,1e15},true}, {"conductive",{0,0,1e14,false},true}};
    if (enceladus) list.push_back({"free",{},false});
    return list;
}

constexpr std::array<int,5> checkpoints{{0,1,10,50,100}};
struct Snapshot {
    double tide, radio, coreFlux, surface, coreK, rockRadius, depth, pressure;
    double ice, deep, melt, mass, nu, eta, stored;
};
using Track = std::array<Snapshot,checkpoints.size()>;

inline double tides(const geo::Column& c, bool enceladus, bool locked, double age, double dt) {
    if (!enceladus) return prior::tidal(c.b,prior::scenarios[0],0);
    if (age<0) return orbit::meanPowerW(true,0,0);
    return orbit::meanPowerW(locked,age,dt);
}

inline Snapshot sample(const geo::Column& c, const geo::Field& t, double tide, double radio) {
    const auto flow=geo::transport(c,t);
    Snapshot s{tide,radio,geo::flux(c,t,0,flow.nu).watts,geo::flux(c,t,t.size()-1,flow.nu).watts,
        t[0],c.rc,c.b.waterDepth,c.basalPa,0,0,0,0,flow.nu,flow.eta,geo::energy(c,t,0)};
    double solidKg=0;
    for (std::size_t i=1; i<t.size(); ++i) {
        const auto& cell=c.cells[i];
        const double f=geo::melt(t[i],cell.tm);
        s.ice+=cell.ihDepth*(1-f);
        s.deep+=(cell.depth-cell.ihDepth)*(1-f);
        s.melt+=cell.depth*f;
        s.mass+=cell.mass*f;
        solidKg+=cell.mass*(1-f);
        s.stored+=geo::energy(c,t,i);
    }
    const auto inventory=prior::shellMass(c.b.moon.radius,c.rc);
    geo::check(std::abs(s.mass+solidKg-inventory)<1e-10*inventory,"ice: mass inventory");
    return s;
}

inline Track simulate(int body, Case test, int cells=0, int refinement=1) {
    geo::check(body>=0 && body<3 && cells>=0 && (refinement==1 || refinement==2),"ice: grid");
    if (!cells) cells=body==2 ? 128 : 64;
    const bool enceladus=body==1;
    geo::Column c(prior::moons[body],test.options,cells);
    auto t=geo::start(c);
    geo::Work work(c);
    Track track{};
    auto backup=t;
    double time=-4500;
    for (std::size_t j=0; j<track.size(); ++j) {
        while (time<checkpoints[j]) {
            double dt=std::min(checkpoints[j]-time,(time<0 ? 1. : .125)/refinement);
            // Retry a stiff phase crossing with shorter steps, recomputing
            // both source integrals from the saved pre-step state.
            backup=t;
            while (!geo::advance(c,t,work,dt*prior::secondsPerMyr,prior::radioactive(c.b,4500+time,dt),
                                 tides(c,enceladus,test.locked,time,dt))) {
                t=backup;
                dt*=.5;
                geo::check(dt>=1./65536,"ice: unresolved phase crossing");
            }
            time+=dt;
        }
        track[j]=sample(c,t,tides(c,enceladus,test.locked,time,0),prior::radioactive(c.b,4500+time));
    }
    return track;
}

inline void run(std::ostream& out) {
    std::ostringstream csv;
    csv.imbue(std::locale::classic());
    csv<<std::setprecision(12)
        <<"body,scenario,age_myr,tidal_gw,radio_gw,core_flux_gw,surface_gw,core_k,core_radius_km,"
          "water_km,base_mpa,ice_km,deep_ice_km,liquid_km,liquid_kg,nu,eta_pa_s,stored_j\n";
    for (int body=0; body<3; ++body) for (const auto& test : cases(body==1)) {
        const auto states=simulate(body,test);
        for (std::size_t j=0; j<states.size(); ++j) {
            const auto& s=states[j];
            csv<<prior::moons[body].name<<','<<test.name<<','<<checkpoints[j]<<','<<s.tide/1e9
               <<','<<s.radio/1e9<<','<<s.coreFlux/1e9<<','<<s.surface/1e9<<','<<s.coreK<<','<<s.rockRadius/1e3
               <<','<<s.depth/1e3<<','<<s.pressure/1e6<<','<<s.ice/1e3<<','<<s.deep/1e3<<','<<s.melt/1e3
               <<','<<s.mass<<','<<s.nu<<','<<s.eta<<','<<s.stored<<'\n';
        }
    }
    out<<csv.str();
}

inline void verify() {
    using geo::check;
    // R14-08(2011), table 3. Published pressures are rounded to the listed precision.
    for (const auto& test : std::array<std::array<double,2>,4>{{
             {{138.268,260}}, {{268.685,254}}, {{479.640,265}}, {{1356.76,320}} }})
        check(std::abs(geo::liquidus(test[0]*1e6)-test[1])<.001,"ice: IAPWS melting point");
    bool rejected=false;
    try { (void)geo::liquidus(2217e6); } catch (const std::runtime_error&) { rejected=true; }
    check(rejected,"ice: pressure extrapolation");
    check(geo::meltK(1e6,{0,1.5})<geo::meltK(1e6,{.5,0}) &&
          geo::meltK(1e6,{.5,0})<geo::meltK(1e6,{}) &&
          geo::viscosity(220,{})>geo::viscosity(260,{}),"ice: composition or viscosity");
    check(geo::iceFlow(1000,100,260,1,{}).nu==1 &&
          geo::iceFlow(150000,100,260,1,{}).nu>1 &&
          geo::iceFlow(150000,100,260,1,{0,0,1e14,false}).nu==1,"ice: convection onset");
    for (int body=0; body<3; ++body) {
        const auto col=geo::Column(prior::moons[body],{},64);
        check((col.basalPa>632.4e6)==(body==2),"ice: pressure regime");
        check(std::abs(col.pressure(col.b.moon.radius))<1e-6 &&
              std::abs(col.b.rockKg+prior::shellMass(col.b.moon.radius,col.rc)
                       -col.b.moon.gm/prior::G)<1e-11*col.b.rockKg,"ice: two-layer structure");
        for (auto test : cases(body==1)) {
            const auto nominal=simulate(body,test);
            const auto refined=simulate(body,test,0,2);
            const auto spatial=simulate(body,test,body==2 ? 256 : 128);
            for (std::size_t j=0; j<nominal.size(); ++j) {
                const auto& s=nominal[j];
                check(std::abs(s.ice-refined[j].ice)<150 &&
                      std::abs(s.melt-refined[j].melt)<150 &&
                      std::abs(s.coreK-refined[j].coreK)<.05 &&
                      std::abs(s.melt-spatial[j].melt)<.01*s.depth,
                      "ice: refinement changed the thermal state beyond tolerance");
                check(s.coreK>0 && s.surface>0 && std::isfinite(s.coreFlux) &&
                      s.stored>0 && std::isfinite(s.stored) && s.nu>=1 && s.eta>0 && std::isfinite(s.eta) && std::isfinite(s.nu) &&
                      s.ice>=0 && s.deep>=0 && s.melt>=0 && s.mass>=0 &&
                      std::abs(s.ice+s.deep+s.melt-s.depth)<1e-10*s.depth,
                      "ice: invalid thermal state");
                if (!test.options.convection) check(s.nu==1,"ice: conductive control");
            }
        }
    }
    const auto list=cases(true);
    const auto locked=simulate(1,list.front()), free=simulate(1,list.back());
    const auto repeat=simulate(1,list.front());
    check(locked[0].stored==free[0].stored && locked.back().tide>free.back().tide &&
          locked.back().stored>free.back().stored,"ice: orbital coupling");
    for (std::size_t j=0; j<locked.size(); ++j)
        check(locked[j].stored==repeat[j].stored && locked[j].mass==repeat[j].mass &&
              locked[j].tide==orbit::meanPowerW(true,checkpoints[j],0) &&
              free[j].tide==orbit::meanPowerW(false,checkpoints[j],0),"ice: replay");
}

} // namespace coupled::ice
