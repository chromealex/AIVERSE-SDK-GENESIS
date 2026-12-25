// Ensembles and evidence labels (src/Ensemble.h, src/Evidence.h, docs/evidence.md):
//   * without a price error the runs give the planet's own cheapest bodies;
//   * dealt prices know no planet: no body of a niche wins often there;
//   * Earth's bodies beat chance, and size, blood and wings answer to the planet;
//   * a label `pattern` needs rows of BodyValidation.h that agree, and Earth's range;
//   * every trait of every atlas species has a label, and with `ensemble` a share.
// Writes what it saw to a file for mode parity.
#include "Ensemble.h"
#include "Evidence.h"
#include "engine/platform/PluginJson.h"
#include "engine/platform/Plugins.h"
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace aiverse;
using namespace aiverse::genesis;
using V=plugins::json::Value;
using bodyplan::Niche;
#define CHECK(test) do { if (!(test)) throw std::runtime_error(#test); } while(false)

namespace {
std::string dumped;
int permille(const std::vector<ensemble::Sample>& v,const std::string& topology) {
    return int(ensemble::count(v,[&](const ensemble::Sample& s){ return evolution::topology(s.form)==topology; }).permille());
}
void note(const char* what,const ensemble::Runs& r) {
    for (auto n:bodyplan::niches) for (const auto& x:ensemble::variants(r.held[std::size_t(n)]))
        dumped+=std::string(what)+" "+bodyplan::name(n)+" "+evolution::topology(x.form)+" "+std::to_string(x.runs)+" "+std::to_string(x.massMg)+"\n";
}

void runs() {
    const bodyplan::Environment earth;
    ensemble::Settings s;
    s.runs=192;
    // Exact prices: the winner is the cheapest body or a near tie.
    auto exact=s;
    exact.spreadPercent=100;
    const auto sure=ensemble::here(earth,exact,1);
    note("exact",sure);
    for (auto n:{Niche::grazer,Niche::predator,Niche::flyer,Niche::crawler,Niche::swimmer}) {
        const auto& held=sure.held[std::size_t(n)];
        CHECK(sure.runs==192 && held.size()>=96);
        const auto best=bodyplan::design(n,earth);
        CHECK(ensemble::count(held,[&](const ensemble::Sample& x){ return x.massMg==best.massMg; }).permille()>=900);
        CHECK(evolution::topology(ensemble::variants(held).front().form)==evolution::topology(best.options.front()));
    }
    const auto earthRuns=ensemble::here(earth,s,1), again=ensemble::here(earth,s,1);
    const auto chance=ensemble::chance(s), away=ensemble::elsewhere(s);
    note("earth",earthRuns); note("chance",chance); note("elsewhere",away);
    for (std::size_t n=0;n<5;++n) {
        CHECK(earthRuns.held[n].size()==again.held[n].size());
        for (std::size_t k=0;k<again.held[n].size();++k) CHECK(earthRuns.held[n][k].massMg==again.held[n][k].massMg);
        // No single body is favoured when nothing speaks for it.
        CHECK(permille(chance.held[n],evolution::topology(ensemble::variants(chance.held[n]).front().form))<350);
    }
    const auto& grazers=earthRuns.held[0];
    CHECK(permille(grazers,"endo/endotherm/fur/2/0")>=250 && permille(chance.held[0],"endo/endotherm/fur/2/0")<100);
    // Gravity adds legs: the share of six-legged grazers grows from 1 g to 3 g.
    auto heavy=earth;
    heavy.gravity_mg=3000;
    const auto heavyRuns=ensemble::here(heavy,s,1);
    note("3 g",heavyRuns);
    const auto six=[](const ensemble::Sample& x){ return x.form.legPairs>=3; };
    CHECK(ensemble::above(ensemble::count(heavyRuns.held[0],six),ensemble::count(grazers,six)));
    // Verdicts.
    CHECK(std::string(ensemble::verdict({90,100},{10,100},{20,100}))=="planet");
    CHECK(std::string(ensemble::verdict({90,100},{10,100},{88,100}))=="general");
    CHECK(std::string(ensemble::verdict({30,100},{28,100},{5,100}))=="chance");
    CHECK(std::string(ensemble::verdict({100,100},{99,100},{100,100}))=="rule");
}

void labels() {
    using evidence::Level;
    const bodyplan::Environment earth;
    // Every row a trait names exists.
    for (auto n:bodyplan::niches) {
        const auto p=bodyplan::design(n,earth);
        for (const char* t:{"size","form","skeleton","blood","cover","legs","wings","proportions","eyes"})
            for (const auto& r:evidence::rowsOf(t,p)) CHECK(evidence::row(r)>=0);
    }
    const auto deer=bodyplan::design(Niche::grazer,earth);
    for (const char* r:evidence::repaired) CHECK(evidence::row(r)==1);
    CHECK(evidence::animal("legs",bodyplan::design(Niche::swimmer,earth),earth).level==Level::pattern);
    CHECK(evidence::animal("proportions",deer,earth).level==Level::pattern);
    CHECK(evidence::animal("legs",deer,earth).level==Level::hypothesis);     // agrees only since the repair
    CHECK(evidence::animal("size",deer,earth).level==Level::hypothesis);     // tundra and cold blood disagree
    CHECK(evidence::animal("cover",deer,earth).level==Level::hypothesis);    // no row compares covers
    CHECK(evidence::animal("colour",deer,earth).level==Level::drawn);
    CHECK(evidence::animal("place",deer,earth).level==Level::physics);
    auto heavy=earth;
    heavy.gravity_mg=2000;
    const auto l=evidence::animal("legs",bodyplan::design(Niche::grazer,heavy),heavy);
    CHECK(l.level==Level::hypothesis && l.outside);
}

V atlas(const std::string& args) {
    plugins::Result result;
    plugins::call("genesis","atlas",args,[&](const plugins::Result& r) { result=r; });
    plugins::pump();
    CHECK(result.ok);
    dumped+=args+"\n"+result.data+"\n";
    return plugins::json::parseOr(result.data);
}
void inAtlas() {
    for (const char* args:{R"({"planet":"earth","epochs":256,"ensemble":64})",R"({"planet":"proxima-b","ensemble":64})"}) {
        const auto a=atlas(args);
        CHECK(a["evidence"]["levels"]["pattern"].type==V::Type::String && a["evidence"]["ensemble"]["runs"].i64()==64);
        int judged=0;
        // A body only the ensemble gives is meshed and judged on its planet: it needs its plan and its biomes.
        for (const auto& v:a["variantForms"].arr) if (v.find("vector")) {
            CHECK(v["plan"].isObject() && v["biomes"].type==V::Type::Array);
            for (const auto& b:v["biomes"].arr) CHECK(b.i64()>=0 && b.i64()<std::int64_t(a["biomes"].arr.size()));
        }
        for (const auto& s:a["species"].arr) {
            const bool microbe=s["kingdom"].str()=="microbe";
            for (const auto& r:s["reasons"].arr) {
                const auto& e=r["evidence"];
                CHECK(!e["level"].str().empty());
                if (microbe || e["level"].str()=="drawn") { CHECK(!e.find("share")); continue; }
                const auto p=e["share"].i64();
                CHECK(p>=0 && p<=1000 && e["runs"].i64()<=128);
                ++judged;
                CHECK(e["level"].str()!="pattern" || e["verdict"].str()!="chance");
                if (e["level"].str()=="pattern") for (const auto& x:e["rows"].arr) CHECK(x["agrees"].b && !x.find("repaired"));
            }
            if (microbe) continue;
            int shown=0;
            for (const auto& v:s["variants"].arr) shown+=v["shown"].b;
            CHECK(shown==1 && s["drawn"].arr.size()>=3);
            for (const char* k:{"gravityMilliG","pressurePa","oxygenPermille","lightPermille","rainMm","temperatureC"})
                CHECK(s["sliders"][k]["values"].arr.size()==7 && s["sliders"][k]["body"].arr.size()==7);
        }
        CHECK(judged>0);
    }
    // Off by default: labels stay, runs do not.
    const auto plain=atlas(R"({"planet":"earth","epochs":256})");
    for (const auto& s:plain["species"].arr) {
        CHECK(!s.find("variants") && !s.find("sliders"));
        for (const auto& r:s["reasons"].arr) CHECK(!r["evidence"]["level"].str().empty() && !r["evidence"].find("share"));
    }
}
} // namespace

int main(int argc,char** argv) {
    try {
        runs();
        labels();
        inAtlas();
        if (argc>1) std::ofstream(argv[1],std::ios::binary)<<dumped;
        std::cout<<"ensemble: shares, nulls and labels hold\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr<<"FAILED: "<<e.what()<<"\n";
        return 1;
    }
}
