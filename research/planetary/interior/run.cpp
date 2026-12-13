#include "Interior.h"
#include "Stellar.h"
#include "VolcanicFlux.h"
#include "planetary/interior/HeatBudget.h"
#include "planetary/interior/SilicateBudget.h"
#include <fstream>
#include <iomanip>
#include <limits>
#include <string>
#include <utility>

using namespace aiverse::genesis;
using namespace aiverse::genesis::planetary::interior;

static void require(bool ok) {
    if (!ok) throw std::logic_error("Planetary budget check failed");
}
template<typename F> static void rejects(F f) {
    try { f(); } catch (const std::invalid_argument&) { return; }
    throw std::logic_error("Invalid input accepted");
}
static std::ofstream output(const std::string& path) {
    std::ofstream f;
    f.exceptions(std::ios::failbit | std::ios::badbit);
    f.open(path);
    f << std::setprecision(11);
    return f;
}

static std::int64_t sensible(const Interior& s) {
    return 6000LL*s.coreK + s.coreCarry +
           1LL*s.mantleCapacity*s.mantleK + s.mantleCarry +
           1LL*s.crustCapacity*s.crustK + s.crustCarry;
}

static void history(const std::string& dir) {
    auto out = output(dir + "/epochs.csv");
    out << "tick,lookback_Ga,core_K,mantle_K,crust_K,crust_Zg,surface_TW,model_decay_TW,"
           "six_nuclides_TW,interval_decay_J,heat_error_GW_tick,pressure_Pa,lost_Pa,"
           "background_CO2_mmol,volcanic_CO2_mmol,magnetic_index,stress_index,unshielded_index\n";
    // Default schema 21 physical subsystem. No atmospheric feedback to the interior.
    auto s = startInterior(600,1000,1000,1500,3000,1,350,1000,600);
    auto a = startStellar(101400,1000,1000,134,s.magneticPermille);
    auto bare = startStellar(101400,1000,1000,134,0);
    auto g = startOutgassing(4000,5000,1000,500);
    auto bareGas = g;
    auto v = startVolcanicFlux(50000,30000,700,100);
    double totalJ = 0;
    bool changed = false;
    for (int tick = 0; tick <= 512; ++tick) {
        auto expected = sensible(s);
        if (tick) {
            expected += s.radiogenicGW - s.surfaceHeatGW;
            advanceInterior(s,tick);
            advanceStellar(a,tick,s.magneticPermille,g,s.volcanismPermille);
            advanceStellar(bare,tick,0,bareGas,s.volcanismPermille);
            advanceVolcanicFlux(v,tick,s.volcanismPermille,50000,30000,700,100);
        }
        changed |= a.stressPermille != bare.stressPermille;
        require(sensible(s) == expected && s.mantleMassZg + s.crustMassZg == 4027300);
        require(s.mantleRadiogenicGW + s.crustRadiogenicGW == s.radiogenicGW);
        require(a.pressurePa == bare.pressurePa && a.lostPa == bare.lostPa);
        require(a.pressurePa + a.lostPa + g.nitrogenPa == 105400);
        require(g.totalCO2Mmol + g.co2Mmol == 5000 && g.totalH2Mmol + g.h2Mmol == 1000);
        require(v.totalCO2Mmol + v.remainingCO2Mmol == 50000 &&
                v.totalH2Mmol + v.remainingH2Mmol == 30000);
        const double age = (512-tick)*4.54/512;
        const auto h = radiogenic(tick ? (513-tick)*4.54/512 : age, age);
        totalJ += h.joules;
        if (tick % 32 == 0 || tick == 54 || tick == 55 || (age >= 2.5 && age <= 3.0))
            out << tick << ',' << age << ',' << s.coreK << ',' << s.mantleK << ','
                << s.crustK << ',' << s.crustMassZg << ',' << s.surfaceHeatGW/1000. << ','
                << s.radiogenicGW/1000. << ',' << h.youngerTW << ',' << h.joules << ','
                << sensible(s)-expected << ',' << a.pressurePa << ',' << a.lostPa << ','
                << g.releasedCO2Mmol << ',' << v.co2Mmol << ',' << s.magneticPermille << ','
                << a.stressPermille << ',' << bare.stressPermille << '\n';
    }
    out.close();
    require(changed);
    require(std::abs(totalJ / radiogenic(4.54,0).joules - 1) < 1e-13);
    require(std::abs(radiogenic(0,0).youngerTW - 19.8583) < 1e-12);
    require(radiogenic(0,0).joules == 0);
    require(std::abs(radiogenic(1e-9,0).joules / (19.8583e12 * 31557600) - 1) < 1e-9);
    rejects([] { radiogenic(1,2); });
    rejects([] { radiogenic(4.6,0); });
    rejects([] { radiogenic(1,-0.01); });
}

static void carbon(const std::string& dir) {
    auto out = output(dir + "/carbon.csv");
    out << "liquid,interval,deep_CO2_mmol,mobile_CO2_mmol,buried_silicate_mmol,exposed_silicate_mmol,"
           "water_mmol,pairs_mmol,carbonate_mmol,silica_mmol,degas_mmol,expose_mmol,weather_mmol,"
           "precipitation_mmol,metamorphism_mmol\n";
    for (int wet : {0,1}) {
        SilicateBox b{8,0,4,0,4*wet,0,0,0};
        auto initial = b;
        for (int i=1; i<=8; ++i) {
            auto [next,q] = react(b,{2,1,2,2,1});
            require(next.atoms() == initial.atoms());
            if (!wet || i==1) require(q.weather==0);
            b=next;
            out << wet << ',' << i << ',' << b.mantleCO2 << ',' << b.mobileCO2 << ','
                << b.buriedSilicate << ',' << b.exposedSilicate << ',' << b.water << ','
                << b.dissolvedPairs << ',' << b.carbonate << ',' << b.silica << ','
                << q.degas << ',' << q.expose << ',' << q.weather << ','
                << q.precipitate << ',' << q.metamorphose << '\n';
        }
        if (!wet) require(b.mobileCO2==8 && b.mantleCO2==0);
    }
    out.close();
    SilicateBox start{2,0,1,0,1,0,0,0};
    auto a = react(start,{2,1,0,0,0}).next;
    auto b = react(a,{0,0,2,0,0}).next;
    auto c = react(b,{0,0,0,1,0}).next;
    require(c.mobileCO2==1 && c.carbonate==1 && c.water==1);
    require(react(c,{0,0,0,0,1}).next == SilicateBox{1,1,1,0,1,0,0,0});
    rejects([&] { react(start,{0,0,-1,0,0}); });
    rejects([] { SilicateBox{std::numeric_limits<Mmol>::max(),0,0,0,0,0,0,0}.atoms(); });
}

static void impacts(const std::string& dir) {
    auto out = output(dir + "/impact.csv");
    out << "target,escape_m_s,mass_kg,speed_m_s,kinetic_J,available_kg,loss_ceiling_kg\n";
    for (auto [name,speed] : {std::pair{"Venus",10400}, {"Earth",11200}, {"Mars",5000}}) {
        double mass = impactEscapeCeilingKg(1e6,20000,speed,1e9);
        const double kineticJ = 0.5 * 1e6 * 20000 * 20000;
        require(std::abs(0.5 * mass * speed * speed / kineticJ - 1) < 1e-14);
        out << name << ',' << speed << ",1000000,20000,2e14,1e9," << mass << '\n';
    }
    out.close();
    require(impactEscapeCeilingKg(1,4,2,3) == 3);
    require(impactEscapeCeilingKg(1,0,2,3) == 0);
    rejects([] { impactEscapeCeilingKg(1,2,0,3); });
    rejects([] { impactEscapeCeilingKg(1,2,3,NAN); });
}

int main(int argc, char** argv) {
    if (argc != 2) throw std::invalid_argument("Provide output directory");
    history(argv[1]);
    carbon(argv[1]);
    impacts(argv[1]);
}
