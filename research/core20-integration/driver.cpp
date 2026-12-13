#include "Core20Bridge.h"
#include "engine/platform/Plugins.h"
#include <fstream>
#include <iostream>
#include <sstream>
using namespace aiverse;
using namespace aiverse::genesis::core20;

static void require(bool ok) {
    if (!ok) throw std::runtime_error("Core20 assertion");
}
static plugins::Result invoke(const std::string& args) {
    int calls=0;
    plugins::Result result;
    plugins::call("genesis","core20",args,[&](const auto& r){ ++calls; result=r; });
    require(!calls);
    plugins::pump();
    plugins::pump();
    require(calls==1);
    return result;
}
static void run(const std::string& args) {
    bridge::Stream stream(std::cout,args);
    auto result=invoke(args);
    if (!result.ok) throw std::invalid_argument(result.error);
    auto summary=plugins::json::parseOr(result.data);
    require(summary["type"].str()=="summary");
    if (summary.find("rows"))
        require(summary["rows"].arr.size()==std::size_t(summary["windows"].i64()));
    std::erase_if(summary.obj,[](const auto& m){return m.first=="rows";});
    std::cout << plugins::json::dump(summary) << '\n';
    if (!std::cout) throw std::runtime_error("Core20 output");
}

static void test() {
    const std::string one=R"({"windows":1,"trace":1})";
    auto reply=invoke(one);
    require(reply.ok && invoke(one).data==reply.data);
    const auto json=plugins::json::parseOr(reply.data);
    require(json["alive"].i64()==3 && json["maxDepth"].i64()==1 && json["rows"].arr.size()==1);
    const auto& row=json["rows"].arr.front();
    require(row["heat_J"].i64()==14 && row["spill_J"].i64()==80 &&
            row["births"].arr.front()["id"].i64()==2);
    for (auto bad:{R"({"windows":0})",R"({"windows":1,"windows":2})",
                   R"({"step_s":451})",R"({"capacity":1})",R"({"capacity":129})",
                   R"({"trace":true})",R"({"variant":"zero"})",R"({"windows":-1})",
                   R"({"solar_J":-1})",R"({"capacity":128,"windows":16384})",
                   R"({"trace":1,"windows":257})",R"({"pairId":"bad"})",R"({"unknown":1})"})
        require(!invoke(bad).ok);
    World w;
    const auto id=w.create();
    w.add<State>(id,opening({}));
    auto encode=[](const State& s,const Step& t){return plugins::json::dump(bridge::row(s,t));};
    auto reject=[&](auto attempt){
        const auto before=checkpoint::save(w.get<State>(id));
        try {attempt();} catch (const std::invalid_argument&) {
            require(before==checkpoint::save(w.get<State>(id)));
            return;
        }
        throw std::runtime_error("Core20 missing rejection");
    };
    for (I i=0;i<8;++i) commit(w,id,i,encode);
    auto bytes=checkpoint::save(w.get<State>(id));
    const auto trusted=hash(bytes);
    reject([&]{ checkpoint::restoreChecked(bytes,Config{},9,trusted); });
    reject([&]{ checkpoint::restoreChecked(bytes,Config{},8,hash("wrong")); });
    reject([&]{ Step pending; checkpoint::saveBarrier(w.get<State>(id),&pending); });
    auto damaged=bytes;
    damaged[damaged.size()/2]^=1;
    reject([&]{checkpoint::restore(damaged);});
    reject([&]{commit(w,id,7,encode);});
    reject([&]{commit(w,id,8,[](const State&,const Step&)->std::string {
        throw std::invalid_argument("receipt fault after payment");
    });});
    World fresh;
    auto restored=fresh.create();
    fresh.add<State>(restored,checkpoint::restoreChecked(bytes,Config{},8,trusted));
    for (I i=8;i<96;++i)
        require(commit(w,id,i,encode)==commit(fresh,restored,i,encode));
    require(checkpoint::save(w.get<State>(id))==checkpoint::save(fresh.get<State>(restored)));
    reject([&]{commit(w,id,96,encode);});
    std::cout << "Core20 packaged plugin, rollback and restart OK\n";
}
int main(int argc,char** argv) try {
    plugins::configureGame(R"({"plugins":{"genesis":{}}})");
    require(plugins::available("genesis"));
    if (argc==1) test();
    else if (argc==2 && std::string_view(argv[1])=="-") {
        std::string line;
        while (std::getline(std::cin,line)) run(line);
    } else if (argc==2) {
        std::ifstream input(argv[1]);
        if (!input) throw std::invalid_argument("Core20 input");
        std::ostringstream data;
        data << input.rdbuf();
        run(data.str());
    } else return 2;
    return 0;
} catch (const std::exception& e) {
    std::cerr << "Core20 failed: " << e.what() << '\n';
    return 1;
}
