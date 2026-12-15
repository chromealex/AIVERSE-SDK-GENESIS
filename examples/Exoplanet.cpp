// genesis_exoplanet: one `exoplanet` request from the command line, the reply on stdout.
//   genesis_exoplanet '{"planet":"trappist-1e","atmosphere":"retained"}'
//   genesis_exoplanet --list
//   genesis_exoplanet --validate     (the checks of docs/validation.md as a Markdown table)
//   genesis_exoplanet --method world '{"planet":"trappist-1f"}'   (any method; "planet" works in all of them)
#include "ExoplanetCatalog.h"
#include "ExoplanetValidation.h"
#include "engine/platform/Plugins.h"
#include <iostream>
#include <string>

int main(int argc,char** argv) {
    using namespace aiverse;
    std::string method="exoplanet";
    if (argc==4 && std::string(argv[1])=="--method") { method=argv[2]; argv+=2; argc-=2; }
    if (argc!=2) { std::cerr<<"usage: genesis_exoplanet [--method <name>] '<json request>' | --list | --validate\n"; return 2; }
    if (std::string(argv[1])=="--validate") {
        std::cout<<genesis::exoplanet::validation::markdown(genesis::exoplanet::validation::rows());
        return 0;
    }
    if (std::string(argv[1])=="--list") {
        for (const auto& e : genesis::exoplanet::entries) std::cout<<e.id<<"\t"<<e.name<<"\t"<<e.reference<<"\n";
        return 0;
    }
    plugins::configureGame(R"({"plugins":{"genesis":{}}})");
    plugins::Result result;
    plugins::call("genesis",method,argv[1],[&](const plugins::Result& r) { result=r; });
    plugins::pump();
    if (!result.ok) { std::cerr<<result.error<<"\n"; return 1; }
    std::cout<<result.data<<"\n";
    return 0;
}
