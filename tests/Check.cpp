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
        for (const Distribution* d : {&p.reach,&p.support,&p.allocation}) {
            Real sum{};
            for (auto f : d->share) {
                CHECK(f>=Real{} && f<=Real::fromInt(1));
                sum+=f;
            }
            CHECK(std::abs(sum.toDouble()-1)<1e-10);
        }
        if (tick==192) {
            auto repeat=simulate(line,{},tick);
            CHECK(repeat.allocation.share==p.allocation.share);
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
        CHECK(!doc.find("mesh") && !doc.find("stations") && doc["schema"].i64()==1);
        auto zone=plugins::json::parseOr(invoke("anatomy",args).data);
        CHECK(zone["schema"].i64()==2 && zone["stations"].arr.size()==5);
        CHECK(zone["allocationMilli"].i64()>0);
        for (auto g : {250,1000,3000}) for (auto tick : {0,32,192,512}) {
            float previous=-1;
            for (const auto& point : anatomy(simulate(line,Planet{g},tick))) {
                CHECK(point.level>previous && point.level<=1);
                CHECK(point.stretch>.1f && point.width>.1f && point.depth>.1f);
                previous=point.level;
            }
        }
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
    Planet reference;
    reference.diet=Diet::Predator;
    auto run=[](Planet env){return simulate(Lineage::Deer,env,192);};
    auto base=run(reference);
    auto b=budget(base,reference);
    CHECK(b.nearAU<b.farAU && b.food==b.herbivores && b.food<b.plants);
    for (auto field : {&Planet::orbitMilliAU,&Planet::dayHours,&Planet::tiltTenths,
                       &Planet::eccentricityPermille,&Planet::membranePermille,
                       &Planet::digestionPermille,&Planet::transferPermille}) {
        auto other=reference;
        other.*field+=100;
        auto q=run(other);
        CHECK(q.reach.share!=base.reach.share);
        CHECK(budget(q,other).energy!=b.energy);
        CHECK(run(other).membrane.share==q.membrane.share);
        CHECK(run(other).digestion.share==q.digestion.share);
    }
    auto distant=reference;
    distant.orbitMilliAU=1600;
    CHECK(run(distant).reach.mean()<base.reach.mean());
    CHECK(base.membrane.share!=run(distant).membrane.share);
    CHECK(base.digestion.share!=run(distant).digestion.share);
    auto circle=reference;
    circle.eccentricityPermille=0;
    CHECK(budget(base,circle).flux==Real::fromInt(1));
    circle.diet=Diet::Grazer;
    auto grazer=run(circle);
    circle.transferPermille=100;
    CHECK(run(circle).reach.share==grazer.reach.share);
    auto orbit=plugins::json::parseOr(invoke("anatomy",R"({"lineage":"human","dayHours":24})").data);
    CHECK(orbit["ecology"]["perihelionMilliAU"].i64()==983);
    CHECK(orbit["ecology"]["aphelionMilliAU"].i64()==1017);
    CHECK(orbit["ecology"]["diet"].str()=="omnivore");
    for (auto bad : {R"({"diet":"predator"})",R"({"lineage":"deer","diet":"producer"})",
                     R"({"eccentricityPermille":1000})",R"({"orbitMilliAU":0})",
                     R"({"dayHours":0})",R"({"membranePermille":-1})",R"({"tiltTenths":901})",
                     R"({"digestionPermille":1001})",R"({"transferPermille":0})"})
        invoke("anatomy",bad,false);
    Planet nearStar;
    nearStar.orbitMilliAU=800;
    auto farStar=nearStar;
    farStar.orbitMilliAU=1400;
    auto tree=[](Planet env, int ticks){
        env.useEcology=true;
        return growth(simulate(Lineage::Tree,env,ticks),env);
    };
    auto inner=tree(nearStar,192), middle=tree({},192), outer=tree(farStar,192);
    CHECK(inner.branchCount>middle.branchCount && middle.branchCount>outer.branchCount);
    CHECK(inner.leaderMm>middle.leaderMm && middle.leaderMm>outer.leaderMm);
    CHECK(inner.leafMm>outer.leafMm && inner.shootsPerTwig>outer.shootsPerTwig);
    CHECK(tree({},0).leaderMm<middle.leaderMm);
    auto grown=plugins::json::parseOr(invoke("grow","{}").data);
    CHECK(grown["schema"].i64()==3 && grown["growth"]["leaderMm"].i64()==middle.leaderMm);
    CHECK(grown["ecology"]["diet"].str()=="producer");
    invoke("grow",R"({"lineage":"human"})",false);
    invoke("grow",R"({"diet":"grazer"})",false);
    std::cout << "GENESIS bridge, selection and geometry OK\n";
} catch (const std::exception& e) {
    std::cerr << "Failed: " << e.what() << '\n';
    return 1;
}
