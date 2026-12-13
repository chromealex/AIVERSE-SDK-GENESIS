#include "engine/platform/Plugins.h"
#include <iostream>

// Print a generation recipe for the offline GLB baker using the game bridge.
int main(int argc, char** argv) {
    const bool regional=argc==3 && std::string(argv[2])=="--anatomy";
    const bool grow=argc==3 && std::string(argv[2])=="--grow";
    const bool system=argc==3 && std::string(argv[2])=="--biosphere";
    const bool animal=argc==3 && std::string(argv[2])=="--fauna";
    const bool origins=argc==3 && std::string(argv[2])=="--origins";
    if (!origins && !animal && !system && !grow && !regional && argc!=2) return 2;
    namespace plugins=aiverse::plugins;
    plugins::configureGame(R"({"plugins":{"genesis":{}}})");
    int status=2;
    plugins::call("genesis",origins?"origins":animal?"fauna":system?"biosphere":grow?"grow":regional?"anatomy":"generate",argv[1],[&](const plugins::Result& r) {
        if (r.ok) {std::cout << r.data << '\n'; status=0;}
        else {std::cerr << r.error << '\n'; status=1;}
    });
    plugins::pump();
    return status;
}
