#include "Core20Integration.h"
#include <iostream>
using namespace aiverse;
using namespace aiverse::genesis::core20;
int main() try {
    World w;
    auto e=w.create();
    w.add<State>(e,opening({}));
    for (I i=0;i<96;++i)
        commit(w,e,i,[](const State&,const Step&){return std::string{};});
    const auto& s=w.get<State>(e);
    std::cout << s.nodes.size() << " " << s.maxDepth << "\n";
} catch(const std::exception& e){ std::cerr<<e.what()<<"\n";return 1; }
