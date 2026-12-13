#include "planetary/ZonalHeat.h"
#include <algorithm>
#include <iomanip>
#include <iostream>
#include <numeric>

using aiverse::genesis::planetary::diffuseHeat;
void check(bool ok) {
    if (!ok) throw std::logic_error("transport test failed");
}

// Primitive of P4. Compare analytical cell means, not node values.
double integral(double x) { return x*(3+x*x*(-10+7*x*x))/8; }

template<std::size_t N>
double run() {
    constexpr double dx=2.0/N;
    constexpr int steps=N*N/4;
    constexpr double dt=0.1/steps;
    std::array<double,N> input{};
    for (std::size_t i=0;i<N;++i)
        input[i]=280+10*(integral(-1+(i+1)*dx)-integral(-1+i*dx))/dx;
    auto state=input;
    check(diffuseHeat(state,1,0,dt)==state);
    bool rejected=false;
    try { (void)diffuseHeat(state,1,1,dx*dx); }
    catch (const std::invalid_argument&) { rejected=true; }
    check(rejected);
    double maxResidual=0, error=0;
    for (int k=0;k<steps;++k) {
        auto next=diffuseHeat(state,1,1,dt);
        auto [lo,hi]=std::minmax_element(state.begin(),state.end());
        for (auto v:next) check(v>=*lo-1e-12 && v<=*hi+1e-12);
        state=next;
        double mean=std::accumulate(state.begin(),state.end(),0.)/N;
        maxResidual=std::max(maxResidual,std::abs(mean-280));
    }
    for (std::size_t i=0;i<N;++i)
        error=std::max(error,std::abs(state[i]-280-(input[i]-280)*std::exp(-2.)));
    check(maxResidual<1e-10);
    std::cout << N << ',' << steps << ',' << dt << ',' << error << ",1e-10\n";
    return error;
}

int main() {
    std::cout << "bands,steps,dtSeconds,maxErrorK,energyToleranceJm2\n" << std::setprecision(8);
    double previous=1.0;
    for (auto error:{run<16>(),run<32>(),run<64>(),run<128>(),run<256>()}) {
        check(error < previous/3);
        previous=error;
    }
}
