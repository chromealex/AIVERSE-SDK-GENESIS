#include "Core21Bridge.h"
#include <iostream>
#include <iterator>
using namespace aiverse;
using namespace aiverse::genesis::core21;

// GPU-TWIN: exempt — test host exercising the native checkpoint boundary.
int main(int argc,char** argv) try {
    ensure(argc==2 || argc==3,"arguments");
    Config c;
    c.pairId=argv[1];
    World world;
    auto entity=world.create();
    const auto at=c.windows/2;
    if (argc==2) {
        world.add<State>(entity,opening(c));
    } else {
        std::string hex=argv[2];
        ensure(hex.size()==64,"digest");
        checkpoint::Digest trusted{};
        for (std::size_t i=0;i<32;++i) {
            unsigned int x=0;
            const auto p=hex.data()+2*i;
            auto [last,error]=std::from_chars(p,p+2,x,16);
            ensure(error==std::errc{} && last==p+2,"hex");
            trusted[i]=static_cast<unsigned char>(x);
        }
        std::string bytes;
        char ch;
        while (std::cin.get(ch)) {
            ensure(bytes.size()<8192,"size");
            bytes.push_back(ch);
        }
        world.add<State>(entity,checkpoint::restoreChecked(bytes,c,at,trusted));
    }
    const auto end=argc==2?at:c.windows;
    for (I i=world.get<State>(entity).index;i<end;++i) {
        auto line=commit(world,entity,i,[](const State& before,const Step& t,const State& after) {
            return plugins::json::dump(bridge::row(before,t,after));
        });
        if (argc==3) std::cout<<line<<'\n';
    }
    if (argc==2) std::cout<<checkpoint::save(world.get<State>(entity));
    return std::cout?0:1;
} catch (const std::exception&) {
    return 2;
}
