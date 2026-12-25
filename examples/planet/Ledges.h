#pragma once
// One size of the beds that a slope of layered rock falls in: each has a wall in its hard upper part and rubble below. For the measured walls of the Earth
// (Ground::ledges) and for canyons that are drawn (Canyons.h).
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace genesis::planet {
struct Ledge {
    double lift=0, face=0, foot=0;                   // metres to add; how far this is the wall of a bed; how far the ground right under one
    /// Something of a bed that differs from bed to bed, 0..1.
    static double part(double bed, int way) {
        std::uint32_t h=((1117u*0x9E3779B1u)^std::uint32_t(std::int32_t(bed)))*0x85EBCA77u; h^=h>>15; h=(h^17u)*0xC2B2AE3Du; h^=h>>13; h=(h^std::uint32_t(way))*0x27D4EB2Fu; h^=h>>16; return ((h*0x165667B1u)^(h>>11))/4294967296.;
    }
    /// y: height in the column, metres; thick: of a bed, metres; size: which of the sizes this is; hard: 0 shale, 1 wall; play: how unlike the beds are;
    /// lean: metres down for one across, before; step: of the mesh, which no wall may be thinner than. A bed ends at the height where the next begins, so nothing breaks off.
    static Ledge of(double y, double thick, int size, double hard, double play, double lean, double step) {
        const double a=y/thick, b=std::floor(a); const auto line=[&](double i) { return i+.66*(part(i,size)-.5); };      // each boundary is moved by up to a third of a bed
        double i=b; if (a<line(b)) i=b-1; else if (a>=line(b+1)) i=b+1; const double lo=line(i), tall=line(i+1)-lo, u=(a-lo)/tall, tan=std::max(lean,.05);
        const double firm=std::clamp((hard*1.15+(part(i,size+3)-.5)*play-.28)*2.2,0.,1.); if (firm<=0) return {};
        const double rest=std::min(.50/tan,.92), k=std::min(tan/3.4,.97), e=std::clamp(std::max(k*(1-rest)/(1-k*rest),3.2*step*tan/(tall*thick)),.02,1.);
        const double rise=rest*(1-e), up=u<1-e ? rise*u/std::max(1-e,1e-6) : rise+(1-rise)*(u-1+e)/e;
        const auto ramp=[](double p, double q, double x) { const double t=std::clamp((x-p)/(q-p),0.,1.); return t*t*(3-2*t); };
        return {(up-u)*tall*thick*firm,ramp(1-e*1.25,1-e*.8,u)*firm,ramp(1-e*3,1-e*1.1,u)*(1-ramp(1-e*1.1,1-e*.8,u))*firm};
    }
};
} // namespace genesis::planet
