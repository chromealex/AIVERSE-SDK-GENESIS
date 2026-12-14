// genesis_exoplanet: one `exoplanet` request from the command line, the reply on stdout.
//   genesis_exoplanet '{"planet":"trappist-1e","atmosphere":"retained"}'
//   genesis_exoplanet --list
#include "ExoplanetCatalog.h"
#include "engine/platform/Plugins.h"
#include <iostream>
#include <string>

int main(int argc,char** argv) {
    using namespace aiverse;
    if (argc!=2) { std::cerr<<"usage: genesis_exoplanet '<json request>' | --list\n"; return 2; }
    if (std::string(argv[1])=="--list") {
        for (const auto& e : genesis::exoplanet::entries) std::cout<<e.id<<"\t"<<e.name<<"\t"<<e.reference<<"\n";
        return 0;
    }
    plugins::configureGame(R"({"plugins":{"genesis":{}}})");
    plugins::Result result;
    plugins::call("genesis","exoplanet",argv[1],[&](const plugins::Result& r) { result=r; });
    plugins::pump();
    if (!result.ok) { std::cerr<<result.error<<"\n"; return 1; }
    std::cout<<result.data<<"\n";
    return 0;
}
