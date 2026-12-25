#pragma once
// Herbaria of invented planets by name: what src/Herbarium.h makes of their numbers.
#include "../../src/Herbarium.h"
#include <string>
namespace genesis::florist {
/// Numbers of a planet in the order of `make.env` of systems.json: gravity (1/1000), Pa, oxygen (1/1000), degrees, light, red share, ocean (1/1000), rain mm,
/// CO2 ppm, locked, tilt (tenths), day (hours), orbit (1/1000 AU), eccentricity (1/1000); then the star, the air at the ground and the colours of its land.
struct WorldNumbers { const char* name; aiverse::genesis::biome::I env[14]; std::uint64_t seed; double starK, airKg; aiverse::genesis::creature::V soil, sand, cover; };
inline const std::vector<WorldNumbers>& worldNumbers() {
    static const std::vector<WorldNumbers> all{
        // A hot wet moon of a giant: 5100 km, half the mass of the Earth. The colour of its land is the one it has from afar.
        {"jungle-moon",{780,125000,200,27,1000,540,620,2400,700,0,60,30,750,20},4005,5200,1.45,{.17,.105,.065},{.30,.23,.15},{.05,.09,.04}},
        // Of the site, examples/site/alien/systems.json (life-*).
        {"life-aera",{579,220000,220,23,857,565,450,769,1500,0,180,31,630,0},1753362629165262000ull,4900,2.53,{.18,.114,.09},{.276,.204,.15},{.115,.05,.105}},
        {"life-nox",{1115,130000,180,25,993,772,500,951,2000,1,0,283,55,0},8560174265010694139ull,3100,1.49,{.162,.078,.051},{.252,.15,.096},{.017,.011,.02}},
        {"life-grava",{2657,300000,120,13,898,525,600,739,700,0,260,15,870,0},8544212816370646547ull,5400,3.58,{.138,.096,.078},{.24,.18,.126},{.17,.095,.02}},
        {"life-lethe",{333,90000,350,16,859,540,500,693,1000,0,120,40,800,0},4450912626212366000ull,5200,1.06,{.198,.174,.15},{.33,.3,.252},{.02,.12,.105}},
        {"life-vihor",{744,80000,200,17,1004,511,80,361,400,0,310,19,920,0},11341461096369591362ull,5600,.94,{.216,.102,.051},{.372,.222,.114},{.2,.055,.03}},
        {"life-quartz",{864,90000,350,20,1020,440,480,860,500,0,80,22,2100,0},12618040203273705617ull,6900,1.05,{.3,.27,.252},{.444,.42,.384},{.25,.075,.035}},
        {"life-krona",{555,170000,230,20,833,569,430,2300,2500,0,90,34,600,0},2530042977086002153ull,4850,1.98,{.268,.2,.128},{.421,.316,.171},{.03,.062,.018}},
        // Cold, a little lighter than the Earth, with long winters.
        {"cold",{900,110000,210,1,700,560,500,600,600,0,240,26,1200,20},77001,5500,1.4,{.12,.09,.065},{.24,.21,.17},{.06,.08,.035}}};
    return all;
}
/// False: no planet of that name.
inline bool worldInput(const std::string& name, aiverse::genesis::herbarium::Input& in) {
    for (const auto& w:worldNumbers()) if (name==w.name) { auto& P=in.planet; auto& e=P.env; int k=0; for (auto* x:{&e.gravity_mg,&e.pressure_Pa,&e.oxygen_permille,&e.temperature_C,&e.light_permille,&e.red_permille,&e.ocean_permille,&e.rain_mm,&e.carbon_ppm,&e.locked,&P.tiltTenths,&P.dayHours,&P.orbitMilliAU,&P.eccentricityPermille}) *x=w.env[k++]; in.seed=w.seed; in.starK=w.starK; in.airKg=w.airKg; in.soil=w.soil; in.sand=w.sand; in.cover=w.cover; return true; }
    return false;
}
/// The herbarium of a planet by name (Herbarium.h).
inline std::vector<aiverse::genesis::flora::Genome> samplesWorld(const std::string& name) { aiverse::genesis::herbarium::Input in; std::vector<aiverse::genesis::flora::Genome> all; if (name=="blooming") { worldInput("jungle-moon",in); for (auto& s:aiverse::genesis::herbarium::blooming(in)) all.push_back(s.genome); return all; } if (worldInput(name=="world" ? "jungle-moon" : name,in)) for (auto& s:aiverse::genesis::herbarium::make(in,20)) all.push_back(s.genome); return all; }
}
