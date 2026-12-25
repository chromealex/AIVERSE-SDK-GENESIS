#pragma once
// The fronts of the surf over a wide shoal, as the engine's shader makes them (seaFront of NereidSeaWaves.h), for an eye that floats among them. The engine adds them to the
// mesh of the water only; what it tells of the height of the sea knows nothing of them, and over a flat bed half a metre down one goes a hand and a half over the still water.
#include "../planet/Tile.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace genesis::world {

/// Mean wind over an open sea, m/s. The light a planet gets drives its winds and friction on the surface stops them, density * wind^3, so with the share of the light that becomes
/// wind held as it is over our seas (7 m/s), a dim star and thick air leave them calm: for Titan it gives 0.8 m/s, where no more than 1 is thought likely. light: of what the Earth gets.
inline double seaWind(double light, double pressurePa, double celsius) {
    const double dense=pressurePa/101325*288.15/std::max(celsius+273.15,40.); return dense>0 ? std::clamp(7*std::cbrt(std::max(light,0.)/dense),.4,14.) : 0;
}

class Surf {
    using Vec=planet::Vec;
public:
    static constexpr double kPeriod=8.98246, kBeach=.035, kLoop=1024;
    void reset() { at_={}; }
    /// Once a frame, with the eye and the seconds of the sea: where its waves are counted from, SeaWaves::settle().
    void settle(Vec eye, double seconds) {
        now_=std::fmod(seconds,kLoop); const Vec up=planet::normalize(eye); if (planet::length(at_)>.5 && planet::dot(up,at_)>.985) return;
        at_=up; east_=planet::normalize(std::fabs(up.y)>.9999 ? Vec{0,0,1} : planet::cross({0,1,0},up)); north_=planet::cross(up,east_);
    }
    /// Metres a front stands over the waves at a place; depth: of the water there. For a level bed; open: share of the waves of an open sea.
    double height(Vec place, double depth, double open, double gravity) const {
        const double in=soft(8,3,depth)*soft(-.35,.05,depth); if (in<=0 || planet::length(at_)<.5) return 0;
        const double e=planet::dot(place,east_), n=planet::dot(place,north_), low=std::max(depth,0.);
        const auto noise=[&](double wide, double t, std::uint32_t seed) { return noisy(e/wide,n/wide,t,seed); };
        const double ph=(now_+2*std::sqrt(low/gravity)/kBeach)/kPeriod+(noise(137,.5,411)+.4*noise(41,.5,413))*.55, u=ph-std::floor(ph);
        const double set=std::clamp(.80+1.15*noise(71,ph*.61,412)+.6*noise(19,ph*.83,414),.06,1.4);
        return std::min(.42*low+.10,.80)*set*in*(soft(.88,1,u)+std::exp(-u*4.6)-.22)*soft(.35,.8,open)*soft(-.7,.5,0);
    }
private:
    Vec at_{}, east_{1,0,0}, north_{0,1,0}; double now_=0;
    static double soft(double a, double b, double x) { const double t=std::clamp((x-a)/(b-a),0.,1.); return t*t*(3-2*t); }
    static std::uint32_t hash(std::int32_t x, std::int32_t y, std::int32_t z, std::uint32_t s) {
        std::uint32_t h=s*0x9E3779B1u; h=(h^std::uint32_t(x))*0x85EBCA77u; h^=h>>15; h=(h^std::uint32_t(y))*0xC2B2AE3Du; h^=h>>13; h=(h^std::uint32_t(z))*0x27D4EB2Fu; h^=h>>16; return h*0x165667B1u^(h>>11); }
    static double noisy(double x, double y, double z, std::uint32_t s) {
        const double p[3]={x,y,z}; double w[3], u[3]; std::int32_t i[3];
        for (int k=0;k<3;++k) { const double f=std::floor(p[k]); i[k]=std::int32_t(f); w[k]=p[k]-f; u[k]=w[k]*w[k]*w[k]*(w[k]*(w[k]*6-15)+10); }
        double v=0;
        for (int k=0;k<8;++k) {
            const int c[3]={k&1,k>>1&1,k>>2}; const std::uint32_t h=hash(i[0]+c[0],i[1]+c[1],i[2]+c[2],s); double m=1, d=0;
            for (int a=0;a<3;++a) { m*=c[a] ? u[a] : 1-u[a]; d+=((h>>(10*a)&1023u)/1023.*2-1)*(w[a]-c[a]); }
            v+=m*d;
        }
        return v*1.5;
    }
};

} // namespace genesis::world
