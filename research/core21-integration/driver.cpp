#include "Core21Bridge.h"
#include "engine/platform/Plugins.h"
#include <fstream>
#include <iostream>
#include <sstream>
using namespace aiverse;
using namespace aiverse::genesis::core21;
static void require(bool ok) {
    if (!ok) throw std::runtime_error("Core21 assertion");
}
static plugins::Result invoke(const std::string& args) {
    int calls=0;
    plugins::Result result;
    plugins::call("genesis","core21",args,[&](const auto& r){++calls; result=r;});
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
    require(plugins::json::parseOr(result.data)["type"].str()=="summary");
    if (!(std::cout<<result.data<<'\n')) throw std::runtime_error("Core21 output");
}
static void test() {
    std::string one=R"({"windows":16})";
    auto reply=invoke(one);
    require(reply.ok && invoke(one).data==reply.data);
    for (auto bad:{R"({"windows":0})",R"({"windows":1,"windows":2})",
                   R"({"step_s":451})",R"({"capacity":1})",R"({"capacity":17})",
                   R"({"variant":"other"})",R"({"windows":16385})",
                   R"({"solar_J":-1})",R"({"solar_J":655370})",R"({"chemical_J":11})",
                   R"({"chemical_J":970})",R"({"pairId":"bad"})",R"({"unknown":1})"})
        require(!invoke(bad).ok);
    auto encode=[](const State& s,const Step& t,const State& n){return plugins::json::dump(bridge::row(s,t,n));};
    for (auto arm:{"baseline","metabolism","competition","reproduction","lifecycle","environment","joint"}) {
        Config c;
        c.windows=96;
        c.variant=arm;
        World w;
        auto id=w.create();
        w.add<State>(id,opening(c));
        auto reject=[&](auto attempt){
            const auto before=checkpoint::save(w.get<State>(id));
            try {attempt();} catch (const std::invalid_argument&) {
                require(before==checkpoint::save(w.get<State>(id)));
                return;
            }
            throw std::runtime_error("Core21 missing rejection");
        };
        for (I i=0;i<8;++i) commit(w,id,i,encode);
        auto bytes=checkpoint::save(w.get<State>(id));
        const auto trusted=genesis::core20::hash(bytes);
        reject([&]{ checkpoint::restoreChecked(bytes,c,9,trusted); });
        reject([&]{ checkpoint::restoreChecked(bytes,c,8,genesis::core20::hash("wrong")); });
        auto damaged=bytes;
        damaged[damaged.size()/2]^=1;
        reject([&]{checkpoint::restore(damaged,c,8);});
        reject([&]{commit(w,id,7,encode);});
        reject([&]{commit(w,id,8,[](const State&,const Step&,const State&)->std::string {
            throw std::invalid_argument("receipt fault after payment");
        });});
        World fresh;
        auto restored=fresh.create();
        fresh.add<State>(restored,checkpoint::restoreChecked(bytes,c,8,trusted));
        for (I i=8;i<c.windows;++i)
            require(commit(w,id,i,encode)==commit(fresh,restored,i,encode));
        require(checkpoint::save(w.get<State>(id))==checkpoint::save(fresh.get<State>(restored)));
        reject([&]{commit(w,id,c.windows,encode);});
    }
    std::cout << "Core21 plugin, duplicate, rollback, restore 7/7 OK\n";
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
        if (!input) throw std::invalid_argument("Core21 input");
        std::ostringstream data;
        data << input.rdbuf();
        run(data.str());
    } else return 2;
    return 0;
} catch (const std::exception& e) {
    std::cerr << "Core21 failed: " << e.what() << '\n';
    return 1;
}
