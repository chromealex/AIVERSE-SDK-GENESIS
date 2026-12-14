#include "engine/platform/Plugins.h"
#include <fstream>
#include <iostream>
#include <sstream>

// Print a generation recipe for the offline GLB baker using the game bridge.
int main(int argc, char** argv) {
    if (argc!=2 && argc!=3) return 2;
    std::string method="generate";
    if (argc==3) {
        const std::string flag=argv[2];
        if (flag!="--anatomy" && flag!="--grow" && flag!="--biosphere" &&
            flag!="--fauna" && flag!="--world" && flag!="--origins" && flag!="--physiology" && flag!="--coevolution" &&
            flag!="--intelligence" && flag!="--elements" && flag!="--chemistry" && flag!="--geochemistry" && flag!="--planet-history" && flag!="--earth-history" && flag!="--earth-system" && flag!="--earth-circulation" && flag!="--earth-transitions" && flag!="--earth-complexity" && flag!="--earth-carbon" && flag!="--earth-origins" && flag!="--earth-prebiotic" && flag!="--earth-processes" && flag!="--earth-ocean" && flag!="--earth-coupled" &&
            flag!="--ocean-alkalinity" && flag!="--earth-ocean-balance" &&
            flag!="--sea-ice-brine" && flag!="--open-water-co2" && flag!="--cold-alkalinity" && flag!="--earth-cold-ocean" &&
            flag!="--atmospheric-column" && flag!="--marine-alkalinity" && flag!="--earth-season" && flag!="--gait") return 2;
        method=flag=="--earth-ocean-balance" ? "earthOceanBalance" :
               flag=="--ocean-alkalinity" ? "oceanAlkalinity" :
               flag=="--earth-cold-ocean" ? "earthColdOcean" :
               flag=="--cold-alkalinity" ? "coldAlkalinity" :
               flag=="--sea-ice-brine" ? "seaIceBrine" :
               flag=="--open-water-co2" ? "openWaterCO2" :
               flag=="--earth-season" ? "earthSeason" :
               flag=="--atmospheric-column" ? "atmosphericColumn" :
               flag=="--marine-alkalinity" ? "marineAlkalinity" :
               flag=="--earth-coupled" ? "earthCoupled" :
               flag=="--earth-ocean" ? "earthOcean" :
               flag=="--earth-processes" ? "earthProcesses" :
               flag=="--earth-prebiotic" ? "earthPrebiotic" :
               flag=="--earth-origins" ? "earthOrigins" :
               flag=="--earth-carbon" ? "earthCarbon" :
               flag=="--earth-complexity" ? "earthComplexity" :
               flag=="--earth-transitions" ? "earthTransitions" :
               flag=="--earth-circulation" ? "earthCirculation" : flag=="--earth-system" ? "earthSystem" :
               flag=="--earth-history" ? "earthHistory" : flag=="--planet-history" ? "planetHistory" : flag.substr(2);
    }
    namespace plugins=aiverse::plugins;
    plugins::configureGame(R"({"plugins":{"genesis":{}}})");
    // "@path" reads the request from a file; rig requests exceed command-line limits.
    std::string args=argv[1];
    if (!args.empty() && args[0]=='@') {
        std::ifstream file(args.substr(1),std::ios::binary);
        if (!file) {std::cerr << "Cannot read " << args.substr(1) << '\n'; return 2;}
        std::ostringstream text;
        text << file.rdbuf();
        args=text.str();
    }
    int status=2;
    plugins::call("genesis",method,args,[&](const plugins::Result& r) {
        if (r.ok) {std::cout << r.data << '\n'; status=0;}
        else {std::cerr << r.error << '\n'; status=1;}
    });
    plugins::pump();
    return status;
}
