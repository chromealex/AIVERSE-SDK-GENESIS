// The lifeless twin (src/ExoplanetLifeless.h) and its photochemistry
// (src/ExoplanetPhotochem.h): atoms balance, published lifeless columns, the
// measured air of Earth, Mars and Venus, the Archean, the four routes to oxygen
// without life, and living against lifeless Earth. Writes the table for
// numeric-mode parity.
#include "ExoplanetCatalog.h"
#include "ExoplanetLifelessCheck.h"
#include "ExoplanetReply.h"
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

namespace ex=aiverse::genesis::exoplanet;
namespace l=aiverse::genesis::exoplanet::lifeless;
namespace chem=aiverse::genesis::exoplanet::photochem;

int main(int argc,char** argv) {
    std::ostringstream out;
    int failed=0;
    char b[512];
    auto check=[&](bool ok,const std::string& what) { if (!ok) { ++failed; std::cerr<<"FAIL "<<what<<"\n"; } };
    auto within=[&](const char* what,double v,double low,double high) {
        std::snprintf(b,sizeof b,"%-44s %.4g  accepted %.3g..%.3g\n",what,v,low,high); out<<b;
        check(v>=low && v<=high,b);
    };

    // Every reaction and photolysis keeps H, C, O and N.
    for (const auto& r : chem::reactions()) for (int a=0;a<4;++a) {
        int n=0;
        auto add=[&](int q,int sign) { if (q>=0) n+=sign*chem::atoms[q][a]; else if (q==chem::N2 && a==3) n+=2*sign; };
        add(r.r1,1); add(r.r2,1);
        for (int q : r.out) add(q,-1);
        // N2 as a product is the background gas and not written out.
        check(n==0 || (a==3 && n==2),std::string("atoms of ")+chem::names[r.r1]+" + "+(r.r2>=0 ? chem::names[r.r2] : "M"));
    }
    for (const auto& p : chem::photo) for (int a=0;a<4;++a) {
        int n=chem::atoms[p.parent][a];
        for (int q : p.out) if (q>=0) n-=chem::atoms[q][a];
        check(n==0 || (a==3 && n==2 && p.parent==chem::N2O),std::string("atoms of light on ")+chem::names[p.parent]);
    }

    // Columns with prescribed boundaries (docs/lifeless.md has Photochem's answers).
    for (const auto& c : l::check::cases()) {
        const auto r=chem::solve(c.input);
        const std::string id=c.id;
        check(r.steady,id+" steady");
        std::snprintf(b,sizeof b,"%s O2 %.4g O3 %.4g DU CO %.4g CH4 %.4g H2 %.4g\n",c.id,r.surface[chem::O2],r.column[chem::O3]/2.687e16,r.surface[chem::CO],r.surface[chem::CH4],r.surface[chem::H2]); out<<b;
        if (id=="co2-sun") {
            within("CO2 air of the Sun: CO (Ranjan 2020: 8.6 ppm)",1e6*r.surface[chem::CO],3,65);
            within("CO2 air of the Sun: O2 at the ground",r.surface[chem::O2],0,1e-12);
        } else if (id=="earth") {
            within("Earth O3, DU (measured ~300)",r.column[chem::O3]/2.687e16,200,400);
            within("Earth CH4, ppm (1.9)",1e6*r.surface[chem::CH4],1,5);
            within("Earth CO, ppb (~100)",1e9*r.surface[chem::CO],40,250);
            within("Earth N2O, ppb (~335)",1e9*r.surface[chem::N2O],200,500);
        } else if (id=="mars") {
            within("Mars O2, ppm (1610)",1e6*r.surface[chem::O2],800,3200);
            within("Mars CO, ppm (~750-1000)",1e6*r.surface[chem::CO],350,2000);
        }
        // Hydrogen in = hydrogen out where nothing holds it (the redox budget closes).
        if (id=="co2-sun") {
            const double left=r.escape[chem::H]/2+r.escape[chem::H2];
            within("hydrogen escape / supply, CO2 air of the Sun",left/3.06e10,0.2,1.05);
        }
    }

    auto planet=[](const char* id) { ex::Input in; for (const auto& e : ex::entries) if (std::string(e.id)==id) in=e.make(); return in; };
    auto show=[&](const char* name,const l::Twin& t) {
        std::snprintf(b,sizeof b,"%s [%s] living %.1f K, lifeless %.1f K: O2 %.3g | %.3g (%.3g..%.3g), CO %.3g | %.3g, CH4 %.3g | %.3g, needs %.3g of %.3g, tells apart %d\n",name,t.method.c_str(),
            ex::value(t.live,"surfaceK"),ex::value(t.dead,"surfaceK"),t.o2.live,t.o2.nominal,t.o2.low,t.o2.high,t.co.live,t.co.nominal,t.ch4.live,t.ch4.nominal,t.methaneNeeded,t.methaneLimit,int(t.distinguishable));
        out<<b;
        for (int r=0;r<l::runs;++r) check(!t.solved[r] || t.column[r].steady,std::string(name)+" "+l::runNames[r]+" steady");
    };
    auto active=[](const l::Twin& t,const char* id) { for (const auto& r : t.routes) if (std::string(r.id)==id) return r.active; return false; };

    {   // Living Earth and its twin.
        const auto t=l::twin(planet("earth"));
        show("Earth",t);
        within("vapour above Earth's cold trap, ppm (~4)",1e6*t.strato,2.5,6);
        within("living Earth O3, DU",t.o3.live,180,400);
        within("methane that keeps 1.8 ppm, Tmol/yr (~36)",t.methaneNeeded/l::tmol,15,60);
        check(t.o2.separates && t.o3.separates && t.n2o.separates && t.oxygenPair && t.distinguishable,"living and lifeless Earth differ in O2, O3, N2O and the O2-CH4 pair");
        check(!t.ch4.separates,"1.8 ppm of methane alone is no evidence");
        within("lifeless Earth O2 at most",t.o2.high,0,1e-9);
        within("lifeless Earth warmer by, K",ex::value(t.dead,"surfaceK")-ex::value(t.live,"surfaceK"),2,15);
    }
    {   // The Archean: no oxygen, methane beside CO2.
        auto in=planet("earth");
        in.atAgeGyr=1.5;
        const auto t=l::twin(in);
        show("Archean Earth",t);
        within("Archean O2 (< 2e-6, sulfur isotopes)",t.o2.live,0,2e-6);
        within("Archean CH4, ppm (100 to several 1000)",1e6*t.ch4.live,100,5000);
        check(t.carbonPair && !t.oxygenPair && t.distinguishable,"living Archean Earth: methane with little CO");
    }
    {   // Dead neighbours give their measured gases.
        const auto t=l::twin(planet("mars"));
        show("Mars",t);
        check(!t.alive && !t.distinguishable,"Mars has no living twin");
        within("Mars twin O2, ppm (1610)",1e6*t.o2.nominal,500,3200);
        within("Mars twin CO, ppm (~750-1000)",1e6*t.co.nominal,250,3500);
        const auto v=l::twin(planet("venus"));
        show("Venus",v);
        check(v.method=="hot-rock","Venus: gas and rock equilibrate");
        within("Venus CO at the ground, ppm (~20 at 12 km)",1e6*v.co.nominal,2,40);
        within("Venus O2 (< 0.3 ppm)",v.o2.nominal,0,3e-7);
    }
    {   // Four routes to oxygen without life.
        auto in=planet("earth");
        in.pressurePa=in.carbonDioxidePpm=in.oxygenPpm=ex::unknown;
        // A leaky cold trap needs very little nitrogen: with 1/20 of Earth's the sea
        // keeps its clouds and its temperature, and the vapour above still leaves.
        in.volatilesPermille=50;
        const auto thin=l::twin(in);
        show("Earth with a twentieth of its nitrogen",thin);
        check(ex::value(thin.dead,"surfaceK")<290,"its lifeless sea does not boil");
        within("  its lifeless O2 at most",thin.o2.high,0.02,1);
        check(!thin.o2.separates && thin.oxygenPair,"little nitrogen: oxygen alone is no evidence, with methane it is");
        const auto p=l::twin(planet("proxima-b"));
        show("Proxima b",p);
        check(active(p,"water-loss") && p.o2.high>0.5 && !p.o2.separates,"water loss could leave oxygen on Proxima b");
        check(active(p,"ultraviolet"),"CO2 of a red dwarf's planet keeps some O2");
        check(p.co.nominal>0.05 && p.monoxideGap,"a lifeless CO2 air of a red dwarf's planet holds much CO");
        const auto e=l::twin(planet("trappist-1e"));
        show("TRAPPIST-1 e",e);
        check(active(e,"dry") && e.column[l::most].surface[chem::O2]>0.01,"dry CO2 does not recombine");
        const auto k=l::twin(planet("k2-18b"));
        check(k.method=="none" && !k.reason.empty(),"no column under a deep envelope");
    }
    {   // The reply key.
        const auto v=aiverse::plugins::json::parseOr(ex::reply::reply(R"({"planet":"venus","lifeless":true})"));
        check(v["lifeless"]["method"].str()=="hot-rock" && v["lifeless"]["gases"]["co"].isObject() && !v["lifeless"].find("profiles"),"reply key");
        const auto m=aiverse::plugins::json::parseOr(ex::reply::reply(R"({"planet":"mars","lifeless":{"profiles":true}})"));
        check(m["lifeless"]["profiles"]["nominal"]["O2"].arr.size()==std::size_t(chem::layers),"profiles by height");
        bool threw=false;
        try { ex::reply::reply(R"({"planet":"mars","lifeless":3})"); } catch (const std::invalid_argument&) { threw=true; }
        check(threw,"bad lifeless value refused");
    }
    std::cout<<out.str();
    if (argc>1) std::ofstream(argv[1],std::ios::binary)<<out.str();
    std::cout<<(failed ? "FAILED " : "ok ")<<failed<<"\n";
    return failed ? 1 : 0;
}
