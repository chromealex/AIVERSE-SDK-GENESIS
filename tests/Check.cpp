#include "Fauna.h"
#include "Physiology.h"
#include "Coevolution.h"
#include "Intelligence.h"
#include "OxygenSinks.h"
#include "Geochemistry.h"
#include "ElementCycle.h"
#include "Minerals.h"
#include "Equilibrium.h"
#include "Ionization.h"
#include "ElementProperties.h"
#include "Cofactors.h"
#include <utility>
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
    Planet mixture;
    mixture.useAtmosphere=true;
    auto referenceAir=atmosphere(mixture);
    CHECK(referenceAir.carbonMilliPa==42131 && referenceAir.oxygenMilliPa==21065468);
    CHECK(referenceAir.nitrogenPpm==780240 && referenceAir.productivity==Real::fromInt(1));
    Planet scarce=mixture, abundant=mixture;
    scarce.carbonDioxidePpm=180;
    abundant.carbonDioxidePpm=1000;
    for (auto line : {Lineage::Tree,Lineage::Deer,Lineage::Human}) {
        auto left=simulate(line,scarce,192), right=simulate(line,abundant,192);
        CHECK(left.reach.mean()<right.reach.mean());
        CHECK(budget(left,scarce).food<budget(right,abundant).food);
    }
    World experiment;
    auto treeId=found(experiment,Lineage::Tree);
    const auto half=Real::fromRatio(1,2);
    auto share=[&](){return experiment.get<Population>(treeId).spreadingShare;};
    CHECK(share()==half);
    for (int i=0;i<80;++i) CHECK(step(experiment,treeId,scarce));
    CHECK(share()<half);
    CHECK(step(experiment,treeId,abundant) && share()<half);
    for (int i=0;i<180;++i) CHECK(step(experiment,treeId,abundant));
    CHECK(share()>half && share()<Real::fromInt(1));
    Planet dry=mixture;
    dry.waterVaporPpm=0;
    CHECK(atmosphere(dry).oxygenMilliPa>referenceAir.oxygenMilliPa);
    CHECK(atmosphere(dry).productivity<referenceAir.productivity);
    Planet thin=mixture;
    thin.pressurePa=75000;
    CHECK(atmosphere(thin).carbonMilliPa<referenceAir.carbonMilliPa);
    Planet inert=mixture;
    inert.argonPpm=40000;
    CHECK(atmosphere(inert).productivity==referenceAir.productivity);
    CHECK(!plugins::json::parseOr(invoke("grow","{}").data).find("atmosphere"));
    auto gas=plugins::json::parseOr(invoke("grow",R"({"carbonDioxidePpm":420})").data);
    CHECK(gas["atmosphere"]["spreadingPermille"].i64()==500);
    CHECK(gas["atmosphere"]["nitrogenPpm"].i64()==780240);
    auto diet=plugins::json::parseOr(invoke("simulate",R"({"lineage":"human","waterVaporPpm":0})").data);
    CHECK(!diet["atmosphere"].find("compactPermille"));
    for (auto bad : {R"({"carbonDioxidePpm":0})",R"({"waterVaporPpm":40001})",
                     R"({"argonPpm":999999})",R"({"nitrogenPpm":-1})",
                     R"({"nitrogenPpm":780241})",R"({"argonPpm":2147483647})"})
        invoke("grow",bad,false);
    #include "Habitat.inc"
    #include "Community.inc"
    #include "Biosphere.inc"
    #include "Fauna.inc"
    #include "Origins.inc"
    #include "Organs.inc"
    #include "Movement.inc"
    #include "Feedback.inc"
    #include "PlanetCycle.inc"
    #include "Alternatives.inc"
    #include "Emergence.inc"
    #include "Coevolution.inc"
    #include "Solvents.inc"
    #include "Redox.inc"
    #include "Biochemistry.inc"
    #include "ElementProperties.inc"
    #include "Minerals.inc"
    #include "Ionization.inc"
    #include "Equilibrium.inc"
    #include "Cofactors.inc"
    #include "Intelligence.inc"
    #include "OxygenSinks.inc"
    #include "Geochemistry.inc"
    #include "ElementCycle.inc"
    #include "EarthCycles.inc"
    #include "Interior.inc"
    #include "Stellar.inc"
    #include "Glaciation.inc"
    #include "Disturbances.inc"
    #include "Crises.inc"
    #include "PlanetHistory.inc"
    #include "Continents.inc"
    #include "EventClock.inc"
    #include "EarthHistory.inc"
    #include "RegionalClimate.inc"
    #include "EarthSystem.inc"
    #include "CrustEvolution.inc"
    #include "Atmosphere.inc"
    #include "Ocean.inc"
    #include "RegionalLife.inc"
    #include "Circulation.inc"
    #include "SpatialChemistry.inc"
    #include "Isolation.inc"
    #include "Multicellularity.inc"
    #include "Transitions.inc"
    #include "Inheritance.inc"
    #include "Organization.inc"
    #include "FoodWeb.inc"
    #include "Complexity.inc"
    #include "Biomass.inc"
    #include "Respiration.inc"
    #include "VolcanicFlux.inc"
    #include "Carbon.inc"
    #include "Hydrothermal.inc"
    #include "Membranes.inc"
    #include "OceanOxygen.inc"
    #include "NutrientCycles.inc"
    #include "OriginsCycle.inc"
    #include "Replicators.inc"
    #include "Prebiotic.inc"
    #include "Carbonate.inc"
    #include "ChemicalWork.inc"
    #include "ProcessClock.inc"
    #include "EarthProcesses.inc"
    #include "MarineCarbonate.inc"
    #include "AirSeaCarbon.inc"
    #include "EarthOcean.inc"
    #include "Science.inc"
    #include "CoupledOcean.inc"
    #include "ColdOcean.inc"
    #include "OceanBalance.inc"
    {
        auto runWorld=[&](const std::string& args) {
            return plugins::json::parseOr(invoke("physiology",args).data);
        };
        auto venus=runWorld(R"({"pressurePa":9200000,"temperatureC":464,"dayHours":5833,"tiltTenths":1774,"oxygenPpm":0,"carbonDioxidePpm":965000,"waterVaporPpm":0})");
        CHECK(venus["forcing"]["carbonDioxideMilliPa"].i64()==8878000000LL);
        CHECK(venus["status"].str()=="extinct" && venus["history"].arr.back()["generation"].i64()==192);
        CHECK(venus["emptyAt"].i64()>=venus["extinctAt"].i64());
        auto interim=runWorld(R"({"pressurePa":9200000,"temperatureC":464,"dayHours":5833,"tiltTenths":1774,"oxygenPpm":0,"carbonDioxidePpm":965000,"waterVaporPpm":0,"generations":17})");
        CHECK(interim["status"].str()=="extinct" && interim["emptyAt"].i64()==-1);
        auto vacuum=runWorld(R"({"pressurePa":0,"pressurePicoPa":500,"generations":1})");
        CHECK(vacuum["forcing"]["oxygenMilliPa"].i64()==0 && vacuum["step"]["speedMmPerSecond"].i64()==0);
        auto distant=runWorld(R"({"orbitMilliAU":30070,"temperatureC":-201})");
        CHECK(distant["forcing"]["meanFluxMicroEarth"].i64()>1000);
        CHECK(distant["forcing"]["meanFluxMicroEarth"].i64()<1200);
        auto red=runWorld(R"({"orbitMilliAU":29,"fluxMicroEarth":646000,"eccentricityPermille":0})");
        CHECK(std::abs(red["forcing"]["meanFluxMicroEarth"].i64()-646000)<20);
        for (auto bad:{R"({"pressurePa":-1})",R"({"temperatureC":-274})",R"({"wide":0,"temperatureC":464})",
                       R"({"oxygenPpm":999999,"carbonDioxidePpm":2})",R"({"oxygenPpm":123,"oxygenPermille":210})",
                       R"({"pressurePa":10000001})",R"({"wide":1,"pressurePa":80,"pressurePicoPa":5})"})
            invoke("physiology",bad,false);
        invoke("origins",R"({"wide":1})",false);
    }
    {
        auto run=[&](const std::string& args) {
            return plugins::json::parseOr(invoke("physiology",args).data);
        };
        auto founder=run(R"({"generations":0})");
        CHECK(!founder.find("step") && founder["organs"]["digestionMilli"].i64()==0);
        auto earth=run("{}");
        CHECK(earth["schema"].i64()==7 && earth["step"]["movementMilli"].i64()>0);
        CHECK(earth["step"]["reserved"]["taken"].i64()>0);
        CHECK(earth["organs"]["digestionMilli"].i64()>0);
        CHECK(run(R"({"feedback":0})")["step"]["reserved"]["taken"].i64()==0);
        CHECK(run(R"({"movement":0})")["step"]["movementMilli"].i64()==0);
        CHECK(run(R"({"organs":0})")["step"]["gainMilli"].i64()==0);
        for (auto bad:{R"({"organs":2})",R"({"feedback":-1})",R"({"movement":true})",
                       R"({"lineage":"tree"})",R"({"diet":"producer"})"})
            invoke("physiology",bad,false);
        invoke("origins",R"({"movement":1})",false);
    }
    {
        auto runOrigins=[&](const std::string& args) {
            return plugins::json::parseOr(invoke("origins",args).data);
        };
        auto founder=runOrigins(R"({"generations":0})");
        CHECK(founder["schema"].i64()==6 && founder["count"].i64()==500);
        CHECK(founder["anatomy"]["appendages"].i64()==0 && founder["anatomy"]["feeding"].str()=="absorb");
        auto sea=runOrigins(R"({"preset":"ocean"})");
        CHECK(sea["generation"].i64()==192 && sea["status"].str()=="living");
        CHECK(sea["history"].arr.size()==17 && sea["anatomy"]["feeding"].str()=="filter");
        auto dry=runOrigins(R"({"rainMm":0})");
        CHECK(dry["status"].str()=="extinct" && dry["count"].i64()==0);
        CHECK(dry["extinctAt"].i64()>0 && !dry.find("anatomy"));
        CHECK(!dry["history"].arr.back().find("anatomy"));
        for (auto bad : {R"({"lineage":"deer"})",R"({"diet":"grazer"})",R"({"preset":"invalid"})",
                         R"({"generations":-1})",R"({"generations":513})"})
            invoke("origins",bad,false);
    }
    {
        auto runFauna=[&](const std::string& args) {
            return plugins::json::parseOr(invoke("fauna",args).data);
        };
        for (auto key : {"earth","superEarth","ocean","redStar","locked","alteredAir"}) {
            auto result=runFauna(std::string("{\"preset\":\"")+key+"\"}");
            bool archived=std::string(key)=="locked";
            CHECK(result["bodyPlan"].str()=="deer" && result["experiment"].str()=="shared-ancestor");
            CHECK(result["schema"].i64()==5 && result["requestedGeneration"].i64()==192);
            CHECK(result["status"].str()==(archived?"last-survivor":"living"));
            CHECK(result["generation"].i64()==(archived?139:192));
            CHECK(result["habitat"]["generation"].i64()==result["generation"].i64());
            CHECK(result["habitat"]["grazerCount"].i64()>0);
            CHECK(result["extinctAt"].i64()==(archived?140:-1));
            CHECK(result["history"].arr.back()["generation"].i64()==192);
        }
        auto survivor=runFauna(R"({"preset":"locked","generations":139})");
        auto extinct=runFauna(R"({"preset":"locked","generations":140})");
        CHECK(survivor["status"].str()=="living" && extinct["status"].str()=="last-survivor");
        CHECK(survivor["anatomy"]["legMm"].i64()==extinct["anatomy"]["legMm"].i64());
        CHECK(extinct["history"].arr.back()["grazerCount"].i64()==0);
        CHECK(runFauna(R"({"generations":0})")["generation"].i64()==0);
        for (auto bad : {R"({"lineage":"tree"})",R"({"diet":"producer"})",R"({"preset":"invalid"})",
                         R"({"generations":-1})",R"({"generations":513})"})
            invoke("fauna",bad,false);
    }
    {
        auto runWorld=[&](const std::string& args) {
            return plugins::json::parseOr(invoke("world",args).data);
        };
        for (auto key : {"earth","superEarth","ocean","redStar","locked","alteredAir"}) {
            const auto args=std::string("{\"preset\":\"")+key+"\"}";
            auto world=runWorld(args);
            auto flora=plugins::json::parseOr(invoke("biosphere",args).data);
            auto fauna=plugins::json::parseOr(invoke("fauna",args).data);
            const bool archived=std::string(key)=="locked";
            CHECK(world["schema"].i64()==27 && world["experiment"].str()=="world");
            CHECK(world["preset"].str()==key && world["requestedGeneration"].i64()==192);
            CHECK(world["status"].str()==(archived?"plants-only":"living"));
            CHECK(world["community"]["alive"].i64()==flora["biosphere"]["alive"].i64());
            const auto& set=world["creatures"].arr;
            CHECK(set.size()==2 && set[0]["role"].str()=="producer" && set[1]["role"].str()=="grazer");
            CHECK(plugins::json::dump(set[0]["recipe"])==plugins::json::dump(flora));
            CHECK(plugins::json::dump(set[1]["recipe"])==plugins::json::dump(fauna));
            CHECK(set[1]["status"].str()==fauna["status"].str());
            CHECK(set[1]["count"].i64()==fauna["habitat"]["grazerCount"].i64());
        }
        auto custom=runWorld(R"({"preset":"ocean","gravityMilliG":1400,"generations":96})");
        CHECK(custom["planet"]["gravityMilliG"].i64()==1400 && custom["requestedGeneration"].i64()==96);
        CHECK(custom["creatures"].arr.back()["recipe"]["habitat"]["gravityMilliG"].i64()==1400);
        auto barren=runWorld(R"({"rainMm":0})");
        CHECK(barren["status"].str()!="living");
        CHECK(barren["creatures"].arr.size()==(barren["community"]["alive"].i64()>0 ? 2u : 1u));
        for (auto bad : {R"({"lineage":"tree"})",R"({"diet":"grazer"})",R"({"preset":"invalid"})",
                         R"({"generations":-1})",R"({"generations":513})",R"({"organs":1})"})
            invoke("world",bad,false);
        // Designer brief: defaults keep the simulated creatures unchanged.
        auto plain=runWorld(R"({"preset":"earth"})");
        CHECK(!plain["design"]["seeded"].boolean() && plain["design"]["style"].str()=="natural");
        CHECK(plugins::json::dump(plain["creatures"].arr[1]["traits"])==
              plugins::json::dump(plain["creatures"].arr[1]["recipe"]["anatomy"]));
        CHECK(plain["creatures"].arr[1]["bakeSeed"].i64()==17);
        const auto seeded=R"({"preset":"earth","seed":7,"gravityMilliG":1400})";
        CHECK(invoke("world",seeded).data==invoke("world",seeded).data);
        auto a=runWorld(seeded);
        auto b=runWorld(R"({"preset":"earth","seed":8})");
        CHECK(a["planet"]["gravityMilliG"].i64()==1400);
        CHECK(plugins::json::dump(a["planet"])!=plugins::json::dump(b["planet"]));
        auto brief=runWorld(R"({"seed":3,"style":"cute","creatures":[{"role":"predator","legs":4,"scary":"low","maxSizeMm":1500,"count":2},{"role":"grazer","count":3},{"role":"producer"}]})");
        const auto& q=brief["design"]["requests"].arr;
        CHECK(q.size()==3 && q[0]["satisfied"].boolean() && q[1]["made"].i64()==3);
        CHECK(brief["creatures"].arr.size()==6);
        for (const auto& c : brief["creatures"].arr) {
            if (c["role"].str()!="predator") continue;
            CHECK(c["scaryPermille"].i64()<=300 && c["sizeMm"].i64()<=1500);
            CHECK(c["traits"]["hornPermille"].i64()==0 && c["derived"].str()=="grazer");
        }
        CHECK(brief["creatures"].arr[0]["name"].str()!=brief["creatures"].arr[1]["name"].str());
        auto legs=runWorld(R"({"creatures":[{"role":"predator","legs":6}]})");
        CHECK(!legs["design"]["requests"].arr[0]["satisfied"].boolean());
        auto budget=runWorld(R"({"budgetMs":1300,"creatures":[{"role":"grazer","count":4}]})");
        CHECK(budget["design"]["budget"]["clipped"].boolean() && budget["creatures"].arr.size()==1u);
        CHECK(budget["design"]["budget"]["estimatedMs"].i64()<=1300);
        for (auto bad : {R"({"style":"gothic"})",R"({"seed":-1})",R"({"seed":4294967296})",R"({"creatures":[]})",
                         R"({"creatures":[{"role":"grazer","count":7}]})",R"({"creatures":[{"count":1}]})",
                         R"({"creatures":[{"role":"grazer","wings":2}]})",R"({"creatures":[{"role":"grazer","scary":"very"}]})",
                         R"({"creatures":[{"role":"grazer","count":6},{"role":"predator","count":6},{"role":"producer"}]})",
                         R"({"budgetMs":5})",R"({"creatures":[{"role":"grazer","minSizeMm":900,"maxSizeMm":800}]})"})
            invoke("world",bad,false);
    }
    std::cout << "GENESIS bridge, selection and geometry OK\n";
} catch (const std::exception& e) {
    std::cerr << "Failed: " << e.what() << '\n';
    return 1;
}
