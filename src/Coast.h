#pragma once
// GENESIS: how far the open sea is from every place of a planet, out of its own heights. Whoever needs the climate of a place takes it from here
// (biome::placeYear, seaKm) instead of a number by hand. A lake does not count: the sea must be wide enough to have an air of its own.
#include "DetMath.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <queue>
#include <vector>

namespace aiverse::genesis {
class Coast {
public:
    static constexpr double kFar=1e5;      // km: there is no sea
    int w=0, h=0; std::vector<float> km;      // below 0: out at sea, so far from land; rows from north, columns from longitude -180
    /// sea(latitude, longitude), degrees: is that place under open water. radiusKm: of the planet. leastKm: a water narrower than this is a lake.
    static Coast of(int w, double radiusKm, const std::function<bool(double,double)>& sea, double leastKm=150) {
        Coast c; c.w=w; c.h=w/2; const std::size_t n=std::size_t(w)*std::size_t(c.h); std::vector<std::uint8_t> wet(n);
        for (int y=0;y<c.h;++y) for (int x=0;x<w;++x) wet[c.at(x,y)]=sea(90-(y+.5)*180/c.h,(x+.5)*360/w-180);
        // Waters are told apart and the small ones filled.
        std::vector<std::uint8_t> seen(n); std::vector<std::size_t> pool; const double cell=radiusKm*kTurn/w;
        for (std::size_t s=0;s<n;++s) if (wet[s] && !seen[s]) {
            pool.assign(1,s); seen[s]=1; double area=0; for (std::size_t i=0;i<pool.size();++i) { const int x=int(pool[i]%std::size_t(w)), y=int(pool[i]/std::size_t(w)); area+=cell*cell*c.narrow(y); c.round(x,y,radiusKm,[&](std::size_t to, double) { if (wet[to] && !seen[to]) { seen[to]=1; pool.push_back(to); } }); }
            if (area<leastKm*leastKm) for (const auto i:pool) wet[i]=0;
        }
        const auto from=c.spread(wet,1,radiusKm), land=c.spread(wet,0,radiusKm); c.km.resize(n); for (std::size_t i=0;i<n;++i) c.km[i]=wet[i] ? -land[i] : from[i]; return c;
    }
    /// Kilometres from a place to the open sea, below 0: it lies in it.
    double from(double latDeg, double lonDeg) const {
        if (km.empty()) return kFar;
        const double u=(lonDeg/360+.5)*w-.5, v=(.5-latDeg/180)*h-.5, fu=std::floor(u), fv=std::floor(v); double o=0;
        for (int j=0;j<2;++j) for (int i=0;i<2;++i) o+=(i ? u-fu : 1-u+fu)*(j ? v-fv : 1-v+fv)*km[at(((int(fu)+i)%w+w)%w,std::clamp(int(fv)+j,0,h-1))];
        return o;
    }
private:
    static constexpr double kTurn=6.283185307179586;
    std::size_t at(int x, int y) const { return std::size_t(y)*std::size_t(w)+std::size_t(x); }
    double narrow(int y) const { return std::max(dmath::cos((.5-(y+.5)/h)*kTurn/2),.01); }
    template<class F> void round(int x, int y, double radiusKm, F f) const {
        const double cell=radiusKm*kTurn/w;
        for (int j=-1;j<2;++j) for (int i=-1;i<2;++i) if ((i || j) && y+j>=0 && y+j<h) { const double e=i*narrow(y)*cell, s=j*cell; f(at((x+i+w)%w,y+j),std::sqrt(e*e+s*s)); }
    }
    std::vector<float> spread(const std::vector<std::uint8_t>& wet, int source, double radiusKm) const {
        std::vector<float> o(wet.size(),float(kFar)); using Q=std::pair<float,std::size_t>; std::priority_queue<Q,std::vector<Q>,std::greater<Q>> next; const float half=float(radiusKm*kTurn/w/2);
        for (std::size_t i=0;i<wet.size();++i) if (wet[i]==source) { o[i]=0; next.push({0,i}); }
        while (!next.empty()) { const auto [d,i]=next.top(); next.pop(); if (d>o[i]) continue; round(int(i%std::size_t(w)),int(i/std::size_t(w)),radiusKm,[&](std::size_t to, double step) { const float x=d+float(step); if (x<o[to]) { o[to]=x; next.push({x,to}); } }); }
        for (auto& x:o) if (x>0 && x<float(kFar)) x=std::max(x-half,0.f);
        return o;
    }
};
} // namespace aiverse::genesis
