#include "Genesis.h"
#include "engine/platform/Plugins.h"
#include "engine/platform/PluginJson.h"
#include <cmath>
#include <iostream>
#include <stdexcept>

using namespace aiverse;
using namespace genesis;
#define CHECK(test) do { if (!(test)) throw std::runtime_error(#test); } while(false)

void checkScenario(Lineage line) {
    auto first=profile(simulate(line,{},0));
    auto low=profile(simulate(line,Planet{500},192));
    auto earth=profile(simulate(line,{},192));
    auto high=profile(simulate(line,Planet{2000},192));
    CHECK(low.height>earth.height && earth.height>high.height);
    CHECK(low.width<earth.width && earth.width<high.width);
    CHECK(earth.height>first.height && earth.width<first.width);
    CHECK(std::abs(earth.height-1)<.06f && std::abs(earth.width-1)<.06f);
    World w;
    auto id=found(w,line);
    CHECK(!step(w,id,Planet{0}));
    CHECK(w.get<Population>(id).generation==0);
    for (int tick=1;tick<=maxGenerations;++tick) {
        CHECK(step(w,id,{}));
        const auto& p=w.get<Population>(id);
        CHECK(p.generation==tick);
        for (const Distribution* d : {&p.reach,&p.support}) {
            Real sum{};
            for (auto f : d->share) {
                CHECK(f>=Real{} && f<=Real::fromInt(1));
                sum+=f;
            }
            CHECK(std::abs(sum.toDouble()-1)<1e-10);
        }
        if (tick==192) {
            auto repeat=simulate(line,{},tick);
            CHECK(repeat.reach.share==p.reach.share && repeat.support.share==p.support.share);
        }
    }
    CHECK(!step(w,id,{}));
    w.destroy(id);
    auto replacement=found(w,line);
    CHECK(!step(w,id,{}));
    CHECK(w.get<Population>(replacement).generation==0);
}

plugins::Result invoke(std::string method, std::string args, bool expected=true) {
    int calls=0;
    plugins::Result result;
    plugins::call("genesis",method,args,[&](const auto& r){++calls;result=r;});
    CHECK(calls==0);
    plugins::pump();
    plugins::pump();
    CHECK(calls==1 && result.ok==expected);
    if (!expected) CHECK(!result.error.empty());
    return result;
}

int main() try {
    plugins::configureGame(R"({"plugins":{"genesis":{}}})");
    CHECK(plugins::available("genesis"));
    for (auto line : {Lineage::Tree,Lineage::Deer,Lineage::Human}) {
        checkScenario(line);
        auto args=std::string("{\"lineage\":\"")+name(line)+"\"}";
        auto msg=invoke("generate",args).data;
        CHECK(invoke("generate",args).data==msg);
        auto doc=plugins::json::parseOr(msg);
        CHECK(doc["lineage"].str()==name(line) && doc["generation"].i64()==192);
        CHECK(doc["morphPermille"].obj.size()==4);
        CHECK(doc["morphPermille"]["GenesisTall"].i64()==morphs(simulate(line,{},192)).longReach);
        CHECK(!doc.find("mesh"));
    }
    CHECK(plugins::json::parseOr(invoke("simulate","{}").data)["morphPermille"].isNull());
    for (auto bad : {"[]","{",R"({"lineage":"wolf"})",R"({"pressurePa":0})",
                     R"({"generations":-1})",R"({"generations":513})",R"({"generations":1.5})",
                     R"({"generations":"32"})",R"({"gravityMilliG":800,"gravityMilliG":900})",
                     R"({"gravityMilliG":100000000000})",R"({"oops":1})"})
        invoke("generate",bad,false);
    invoke("generate",std::string(1025,' '),false);
    invoke("other","{}",false);
    CHECK(simulate(Lineage::Tree,{1000,210,101325,15,600},192).reach.mean()
          <simulate(Lineage::Tree,{},192).reach.mean());
    CHECK(simulate(Lineage::Deer,{1000,160},192).reach.mean()<simulate(Lineage::Deer,{},192).reach.mean());
    CHECK(simulate(Lineage::Human,{1000,210,101325,-5},192).support.mean()
          >simulate(Lineage::Human,{},192).support.mean());
    CHECK(simulate(Lineage::Human,{1000,210,80000},192).reach.mean()<simulate(Lineage::Human,{},192).reach.mean());
    std::cout << "GENESIS bridge, selection and geometry OK\n";
} catch (const std::exception& e) {
    std::cerr << "Failed: " << e.what() << '\n';
    return 1;
}
