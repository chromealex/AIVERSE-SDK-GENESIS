#include "src/biosphere/Traits.h"
#include <cassert>
#include <cmath>
#include <iostream>

using aiverse::Random;
using namespace aiverse::genesis::traits;

static void check() {
    const Niche rich{800,4100}, restricted{800,1800};
    assert(evaluate(0,rich).surplus()==1400);
    assert(evaluate(3,rich).surplus()==2720);
    assert(evaluate(7,rich).surplus()==3550);
    assert(evaluate(7,restricted).surplus()==1350);
    assert(evaluate(3,restricted).surplus()==2720);
    assert(evaluate(2,rich).surplus()==0);
    Random choice(42,1), mutation(42,2);
    Labels parents{16};
    assert(inherit(parents,16,rich,0,choice,mutation)==parents);
    assert(inherit({},16,rich,0,choice,mutation)==Labels{});
    assert(inherit(parents,0,rich,0,choice,mutation)==Labels{});
    assert(inherit(parents,16,{0,0},1000,choice,mutation)==Labels{});
    auto variants=inherit(parents,16,rich,1000,choice,mutation);
    assert(variants[1]+variants[2]+variants[4]==16);
    const auto swap=exchange({parents,variants},16,choice);
    assert(swap[0]==variants && swap[1]==parents);
    const auto partial=exchange({parents,variants},7,choice);
    for (int i=0;i<8;++i) assert(partial[0][i]+partial[1][i]==parents[i]+variants[i]);
    auto invalid=[](auto operation) {
        try { operation(); } catch (const std::invalid_argument&) { return true; }
        return false;
    };
    assert(invalid([&]{ exchange({parents,variants},17,choice); }));
    assert(invalid([&]{ inherit(parents,16,rich,-1,choice,mutation); }));
    assert(invalid([&]{ evaluate(8,rich); }));
    assert(invalid([&]{ sampleSize({65535,1}); }));
    assert(invalid([&]{ sampleSize({-1}); }));
    // A neutral binary marker has E[p']=p and Var[p']=p(1-p)/N.
    for (int n : {16,64}) {
        double mean=0, variance=0;
        for (int seed=1;seed<=4096;++seed) {
            Random rng(seed,17);
            Labels half{n/2,0,0,0,n/2};
            auto child=inherit(half,n,rich,0,rng,mutation);
            const double p=double(child[4])/n;
            mean+=p;
            variance+=(p-.5)*(p-.5);
        }
        assert(std::abs(mean/4096-.5)<.01);
        assert(std::abs(variance/4096*n-.25)<.025);
    }
}

struct Trial {
    const char* name;
    int n, exchangeCount, mutation, secondTransfer;
    bool ancestral;
};

int main() {
    check();
    std::cout<<"trial,seed,N,flow,mutationPermille,transferB,ancestral,step,side,";
    std::cout<<"g0,g1,g2,g3,g4,g5,g6,g7,gross,upkeep,surplus\n";
    constexpr Trial trials[]={
        {"split",64,0,0,1800,false}, {"contact",64,16,0,1800,false},
        {"uniform",64,0,0,4100,false}, {"poorB",64,0,0,0,false},
        {"small",16,0,0,1800,false}, {"variation",64,0,30,1800,false},
        {"single",64,0,0,1800,true}, {"novelty",64,0,30,1800,true}
    };
    for (auto t : trials) for (int seed=1;seed<=128;++seed) {
        std::array<Labels,2> patches{};
        const Niche sites[]={{800,4100},{800,t.secondTransfer}};
        for (auto& p : patches) {
            if (t.ancestral) p[0]=t.n;
            else for (int i : {0,3,4,7}) p[i]=t.n/4;
        }
        for (int tick=1;tick<=32;++tick) {
            for (int k=0;k<2;++k) {
                Random choice(seed,100*tick+k), variation(seed,100*tick+2+k);
                patches[k]=inherit(patches[k],t.n,sites[k],t.mutation,choice,variation);
                assert(sampleSize(patches[k])==t.n);
            }
            Random migrants(seed,100*tick+4);
            patches=exchange(patches,t.exchangeCount,migrants);
        }
        for (int k=0;k<2;++k) {
            std::cout<<t.name<<','<<seed<<','<<t.n<<','<<t.exchangeCount<<','<<t.mutation
                     <<','<<t.secondTransfer<<','<<t.ancestral<<",32,"<<k;
            int gross=0,upkeep=0,surplus=0;
            for (int i=0;i<8;++i) {
                const int count=patches[k][i];
                std::cout<<','<<count;
                auto b=evaluate(i,sites[k]);
                gross+=count*b.gross;
                upkeep+=count*b.upkeep;
                surplus+=count*b.surplus();
            }
            std::cout<<','<<gross<<','<<upkeep<<','<<surplus<<'\n';
        }
    }
}
