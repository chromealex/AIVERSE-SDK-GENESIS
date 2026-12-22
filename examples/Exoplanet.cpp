// genesis_exoplanet: one `exoplanet` request from the command line, the reply on stdout.
//   genesis_exoplanet '{"planet":"trappist-1e","atmosphere":"retained"}'
//   genesis_exoplanet --list
//   genesis_exoplanet --validate     (the checks of docs/validation.md as a Markdown table)
//   genesis_exoplanet --organisms    (the tables of docs/organisms.md: limits of Earth's organisms, Apai et al. 2025)
//   genesis_exoplanet --uncertainty [samples]   (every catalogue planet's spread from its catalogue errors, Markdown)
//   genesis_exoplanet --odds [samples]   (conditions for life and the chance of life given them, as ranges, Markdown)
//   genesis_exoplanet --photochem-case co2-sun|co2-trappist-1|earth|mars [seconds]   (a column for tools/validation/photochem_reference.py)
//   genesis_exoplanet --spectrum-checks          (the checks of docs/spectrum.md as a Markdown table)
//   genesis_exoplanet --spectrum-program [transits]   (the forecast of docs/forecast-trappist-1e.md)
//   genesis_exoplanet --spectrum-case earth|trappist-1e   (an air and its spectrum for tools/validation/spectrum_lbl.py)
//   genesis_exoplanet --method world '{"planet":"trappist-1f"}'   (any method; "planet" works in all of them)
#include "ExoplanetCatalog.h"
#include "ExoplanetLifelessCheck.h"
#include "ExoplanetOdds.h"
#include "ExoplanetSpectrumCheck.h"
#include "ExoplanetOrganismsCheck.h"
#include "ExoplanetUncertainty.h"
#include "ExoplanetValidation.h"
#include <cstdio>
#include "engine/platform/Plugins.h"
#include <iostream>
#include <string>

int main(int argc,char** argv) {
    using namespace aiverse;
    std::string method="exoplanet";
    if (argc==4 && std::string(argv[1])=="--method") { method=argv[2]; argv+=2; argc-=2; }
    if (argc>=2 && argc<=3 && std::string(argv[1])=="--uncertainty") {
        using namespace genesis::exoplanet;
        const int samples=argc==3 ? std::stoi(argv[2]) : 256;
        auto range=[](const uncertainty::Result& r,const char* key,const char* f,double add=0) {
            for (const auto& [k,s] : r.quantities) if (k==key) {
                char b[160];
                const std::string fmt=std::string(f)+" ("+f+"-"+f+")";
                std::snprintf(b,sizeof b,fmt.c_str(),s.median+add,s.low+add,s.high+add);
                return std::string(b);
            }
            return std::string("-");
        };
        auto shares=[&](const std::vector<std::pair<std::string,int>>& v) {
            std::string out;
            for (const auto& [k,n] : v) {
                char b[64];
                std::snprintf(b,sizeof b,"%s%s %.0f%%",out.empty() ? "" : ", ",k.c_str(),100.0*n/samples);
                out+=b;
            }
            return out;
        };
        std::cout<<"| planet | flux S_earth | surface C | pressure Pa | O2 permille | climate | conditions allow |\n|---|---|---|---|---|---|---|\n";
        for (const auto& e : entries) {
            const auto r=uncertainty::run(e.make(),samples,0x9E3779B97F4A7C15ull);
            std::cout<<"| "<<e.name<<" | "<<range(r,"fluxEarth","%.3g")<<" | "<<range(r,"surfaceK","%.0f",-273.15)<<" | "
                     <<range(r,"pressurePa","%.3g")<<" | "<<range(r,"oxygenPermille","%.3g")<<" | "<<shares(r.climate)<<" | "
                     <<shares(r.stage)<<" |\n";
        }
        std::cout<<"\nMedian (16th-84th percentile) of "<<samples<<" samples of the catalogue errors; shares of the samples.\n";
        return 0;
    }
    if (argc>=2 && argc<=3 && std::string(argv[1])=="--odds") {
        using namespace genesis::exoplanet;
        const int samples=argc==3 ? std::stoi(argv[2]) : odds::defaultSamples;
        std::cout<<"| planet | surface water | life, given water | light for photosynthesis | photosynthesis, given light | air for animals | animals, given that air | water under ice or rock |\n|---|---|---|---|---|---|---|---|\n";
        for (const auto& e : entries) {
            const auto r=odds::assess(e.make(),samples);
            std::cout<<"| "<<e.name;
            for (const auto& l : r.levels)
                std::cout<<" | "<<odds::share(l.conditionsLow,l.conditions)<<" | "<<(l.estimated() ? odds::span(l.low(),l.high()) : std::string("-"));
            std::cout<<" | "<<odds::share(r.hidden,r.hidden)<<" |"<<std::endl;
        }
        std::cout<<"\nConditions: share of "<<samples<<" samples of the catalogue errors, the low end with the water lost under the young star counted. "
                 <<odds::assumption<<"\n";
        return 0;
    }
    if ((argc==3 || argc==4) && std::string(argv[1])=="--photochem-case") {
        namespace check=genesis::exoplanet::lifeless::check;
        for (const auto& c : check::cases()) if (std::string(argv[2])==c.id) { std::cout<<check::dump(c,check::solve(c.input,argc==4 ? std::stod(argv[3]) : 1e17)); return 0; }
        std::cerr<<"cases: co2-sun, co2-trappist-1, earth, mars\n";
        return 2;
    }
    if (argc==3 && std::string(argv[1])=="--spectrum-case") {
        namespace check=genesis::exoplanet::spectrum::check;
        std::cout<<check::dump(std::string(argv[2])=="earth" ? check::earth() : check::earthOnE(0.042,2.4e-5));
        return 0;
    }
    if ((argc==2 || argc==3) && std::string(argv[1])=="--spectrum-program") {
        std::cout<<genesis::exoplanet::spectrum::check::program(genesis::exoplanet::find("trappist-1e")->make(),argc==3 ? std::stod(argv[2]) : 15);
        return 0;
    }
    if (argc==2 && std::string(argv[1])=="--spectrum-checks") {
        std::cout<<"| check | model | published | |\n|---|---|---|---|\n";
        for (const auto& r : genesis::exoplanet::spectrum::check::rows()) {
            char b[400];
            std::snprintf(b,sizeof b,"| %s | %.3g %s | %s | %s |\n",r.what.c_str(),r.ours,r.unit,r.source,r.ok() ? "pass" : r.known ? "known" : "FAIL");
            std::cout<<b;
        }
        return 0;
    }
    if (argc!=2) { std::cerr<<"usage: genesis_exoplanet [--method <name>] '<json request>' | --list | --validate | --organisms | --uncertainty [samples] | --odds [samples] | --photochem-case <case> [seconds] | --spectrum-checks | --spectrum-program [transits] | --spectrum-case earth|trappist-1e\n"; return 2; }
    if (std::string(argv[1])=="--validate") {
        std::cout<<genesis::exoplanet::validation::markdown(genesis::exoplanet::validation::rows());
        return 0;
    }
    if (std::string(argv[1])=="--organisms") {
        namespace c=genesis::exoplanet::organisms::check;
        std::cout<<c::markdown(c::compare());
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
