#include "../../../src/biosphere/Refugia.h"
#include <bit>
#include <iostream>
using namespace aiverse::genesis::biosphere;

int main() {
    OceanFrame test{};
    test.columns.fill(1);
    test.liquid=~std::uint32_t{0};
    test.supplied=1;
    const auto high=std::uint32_t{1}<<31;
    if (reachable(high,test,true)!=1 || reachable(1,test,false)!=test.liquid) return 1;
    test.columns[1]=2;
    if (reachable(1,test,false)!=1 || reachable(high,test,true)!=0) return 1;
    test.columns[1]=0;
    if (reachable(2,test,false)!=0) return 1;
    test.columns[1]=1;
    test.liquid=5;
    if (reachable(1,test,false)!=1 || reachable(2,test,false)!=0) return 1;

    std::uint32_t wet=1u<<14, supplied=wet; // region 47 at first recruitment
    OceanFrame frame;
    while (std::cin>>frame.liquid) {
        if (!(std::cin>>frame.supplied)) return 2;
        for (auto& mask:frame.columns) if (!(std::cin>>mask)) return 2;
        wet=reachable(wet,frame,false);
        supplied=reachable(supplied,frame,true);
        if ((supplied & ~wet)!=0) return 3;
        std::cout<<std::popcount(wet)<<' '<<std::popcount(supplied)<<'\n';
    }
    return std::cin.eof()?0:2;
}
