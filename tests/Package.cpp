#include "tools/aiversebuild/Plugins.h"
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc, char** argv) {
    if (argc!=4) return 2;
    namespace fs=std::filesystem;
    using namespace aiverse::build;
    fs::path project=argv[2], out=argv[3];
    for (const char* os : {"linux","windows","android","ios","web","macos"}) {
        auto none=loadPlugins(argv[1],project,"{}",os,"");
        if (!none.names.empty()) return 3;
        auto file=writePluginsCMake(none,out/os/"empty");
        std::ifstream in(file);
        std::string cmake((std::istreambuf_iterator<char>(in)),{});
        if (!in || cmake.find("genesis")!=std::string::npos) return 4;
        auto selected=loadPlugins(argv[1],project,R"({"plugins":{"genesis":{}}})",os,"");
        if (selected.names!=std::vector<std::string>{"genesis"}) return 5;
        auto stage=out/os;
        file=writePluginsCMake(selected,stage);
        writePluginNotices(selected,stage);
        std::ifstream packaged(file);
        std::string list((std::istreambuf_iterator<char>(packaged)),{});
        for (auto part : {"Genesis.cpp","Profile.cpp","Plugin.cpp","Genesis.h","Habitat.cpp","Habitat.h","Community.cpp","Community.h","Biosphere.cpp","Biosphere.h","Fauna.cpp","Fauna.h","Origins.cpp","Origins.h",
                          "Physiology.h","Organs.h","Organs.cpp","Movement.h","Movement.cpp",
                          "Epoch.h","Coevolution.cpp","Coevolution.h","PlanetCycle.cpp","PlanetCycle.h","Alternatives.cpp","Alternatives.h","Emergence.cpp","Emergence.h",
                          "Solvents.cpp","Solvents.h","Redox.cpp","Redox.h","Biochemistry.cpp","Biochemistry.h","Intelligence.cpp","Intelligence.h","Learning.cpp","EarthReply.cpp","Elements.cpp","Elements.h","ElementData.h","ElementProperties.h",
                          "Minerals.cpp","Minerals.h","Cofactors.cpp","Cofactors.h","Chemistry.cpp","Ionization.h","Equilibrium.h","SpeciationData.h",
                          "OxygenSinks.cpp","OxygenSinks.h","Geochemistry.cpp","Geochemistry.h","ElementCycle.cpp","ElementCycle.h",
                          "Interior.h","Stellar.h","Glaciation.h","Disturbances.h","Crises.h","PlanetHistory.h","Continents.h","EventClock.h","RegionalClimate.h","Atmosphere.h","Ocean.h",
                          "Isolation.h","SpatialChemistry.h","Oxygenation.h","Multicellularity.h",
                          "Inheritance.h","Organization.h","FoodWeb.h",
                          "Biomass.h","Respiration.h","VolcanicFlux.h",
                          "Hydrothermal.h","Membranes.h","OceanOxygen.h","NutrientCycles.h","Replicators.h",
                          "EarthProcesses.h","ProcessClock.h","Carbonate.h","ChemicalWork.h",
                          "MarineLedger.h","MarineCarbonate.h","AirSeaCarbon.h","SourceBank.h",
                          "ScienceReply.h","AtmosphericColumn.h","MarineAlkalinity.h","SeasonalClimate.h","Radiation.h","Seawater.h","ZonalHeat.h","Refugia.h"}) {
            auto rel=fs::path("plugins/genesis/src")/part;
            if (!fs::is_regular_file(stage/rel) || fs::file_size(stage/rel)!=fs::file_size(project/rel)) return 6;
            if (rel.extension()==".cpp" && list.find(rel.generic_string())==std::string::npos) return 7;
        }
        std::cout << os << " selection and isolation OK\n";
    }
}
