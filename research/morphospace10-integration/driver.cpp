#include "Morphospace.h"
#include "engine/platform/Plugins.h"
#include <iostream>
using namespace aiverse;
static plugins::Result invoke(const std::string& args) {
    int calls=0;
    plugins::Result reply;
    plugins::call("genesis","morphospace",args,[&](const auto& r){++calls;reply=r;});
    genesis::morphospace::require(!calls);
    plugins::pump();
    plugins::pump();
    genesis::morphospace::require(calls==1);
    return reply;
}
int main(int argc,char** argv) try {
    plugins::configureGame(R"({"plugins":{"genesis":{}}})");
    if (argc==2 && std::string(argv[1])=="--test") {
        std::string ok=R"({"seed":4294967295,"vector":{"x":[1,2.4]}})";
        auto r=invoke(ok);
        if (!r.ok || invoke(ok).data!=r.data) return 1;
        for (auto bad:{"{}",R"({"seed":-1,"vector":{"x":1}})",R"({"seed":1.1,"vector":{"x":1}})",
                      R"({"seed":0,"vector":{"x":0,"x":1}})",R"({"seed":4294967296,"vector":{"x":1}})"})
            if (invoke(bad).ok) return 1;
        return 0;
    }
    if (argc!=1) return 2;
    std::string line;
    while (std::getline(std::cin,line)) {
        auto r=invoke(line);
        if (!r.ok) return 1;
        std::cout<<r.data<<std::endl;
    }
    return 0;
} catch (...) { return 1; }
