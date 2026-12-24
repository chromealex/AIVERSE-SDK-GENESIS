#pragma once
// A globe as files (docs/globe.md): the maps of Globe.h packed the way genesis_globe writes them and the viewers read them, and the
// generator's input as an entry of globe.json, from which a page makes the same maps again.
#include "Globe.h"
#include <cstdio>

namespace aiverse::genesis::globe {
inline std::string brief(double v, int digits=4) { char b[64]; std::snprintf(b,sizeof b,"%.*g",digits,v); return b; }
inline std::uint8_t share(double v) { return std::uint8_t(std::clamp(v,0.,1.)*255+.5); }

/// The planet's own files as bytes: relief as height.bin unpacked, RGB pictures; `clouds` is empty without separate clouds.
struct Files { std::string globe; int width=0; std::vector<std::uint8_t> relief, life, ground, clouds; };

/// Relief as height.bin keeps it: metres / 2 above sea level, metres / 8 below, each row as differences, low and high bytes apart.
inline std::vector<std::uint8_t> packRelief(const Maps& m) {
    const auto n=m.height.size(); std::vector<std::uint8_t> raw(n*2);
    for (int y=0;y<m.h;++y) {
        std::uint16_t last=0;
        for (int x=0;x<m.w;++x) {
            const auto i=std::size_t(y)*std::size_t(m.w)+std::size_t(x);
            const float z=m.height[i];
            const int v=std::clamp(int(std::lround(z>0 ? std::max(z/2,1.f) : z/8)),-32768,32767);
            const auto u=std::uint16_t(std::int16_t(v)), d=std::uint16_t(u-last);
            const auto zig=std::uint16_t((d<<1)^std::uint16_t(-(d>>15)));      // small differences, small bytes
            last=u; raw[i]=std::uint8_t(zig&255); raw[n+i]=std::uint8_t(zig>>8);
        }
    }
    return raw;
}

/// Half the resolution: slow fields do not need more.
inline std::vector<float> halved(const std::vector<float>& f, int w, int h) {
    std::vector<float> o(std::size_t(w/2)*std::size_t(h/2));
    for (int y=0;y<h/2;++y) for (int x=0;x<w/2;++x) {
        const auto a=std::size_t(2*y)*std::size_t(w)+std::size_t(2*x), b=a+std::size_t(w);
        o[std::size_t(y)*std::size_t(w/2)+std::size_t(x)]=(f[a]+f[a+1]+f[b]+f[b+1])/4;
    }
    return o;
}

/// The maps as files, and in `globe` the entries of globe.json that they decide, without braces.
inline Files packed(const Maps& m, bool cratered) {
    Files o; o.width=m.w; o.relief=packRelief(m);
    const auto trees=halved(m.trees,m.w,m.h), grass=halved(m.grass,m.w,m.h), ice=halved(m.ice,m.w,m.h), sand=halved(m.sand,m.w,m.h), warm=halved(m.warm,m.w,m.h), tone=halved(m.tone,m.w,m.h);
    const double cold=double(*std::min_element(warm.begin(),warm.end())), hot=std::max(double(*std::max_element(warm.begin(),warm.end())),cold+1);
    o.life.resize(trees.size()*3); o.ground.resize(trees.size()*3);
    for (std::size_t i=0;i<trees.size();++i) {
        o.life[3*i]=share(double(trees[i])); o.life[3*i+1]=share(double(grass[i])); o.life[3*i+2]=share(double(ice[i]));
        o.ground[3*i]=share(double(sand[i])); o.ground[3*i+1]=share((double(warm[i])-cold)/(hot-cold)); o.ground[3*i+2]=share(double(tone[i]));
    }
    const bool bodies=!m.cloudAmount.empty(); o.clouds.resize(m.cloudAmount.size()*3);
    for (std::size_t i=0;i<m.cloudAmount.size();++i) { o.clouds[3*i]=share(double(m.cloudAmount[i])); o.clouds[3*i+1]=share(double(m.cloudVeil[i])); o.clouds[3*i+2]=share(double(m.cloudTop[i])); }
    o.globe=(m.sandLine>0 ? "\"sandSea\":"+brief(m.sandLine,5)+"," : std::string())+"\"width\":"+std::to_string(m.w)+",\"heightM\":["+brief(double(m.low),6)+","+brief(double(m.high),6)+"],\"warmC\":["+brief(cold)+","+brief(hot)+"],\"plates\":"+(m.plates ? "true" : "false")+
        ",\"cratered\":"+(cratered || m.craters>0 ? "true" : "false")+(m.shell ? ",\"shell\":true" : "")+",\"shares\":{\"ocean\":"+brief(m.oceanShare)+",\"ice\":"+brief(m.iceShare)+",\"cloud\":"+brief(m.cloudShare)+",\"trees\":"+brief(m.treeShare)+"}"+
        (bodies ? ",\"clouds\":{\"baseM\":"+brief(m.cloudBaseM)+",\"topM\":"+brief(m.cloudTopM)+",\"windMS\":"+brief(m.cloudWindMS)+",\"cells\":"+std::to_string(m.cloudCells)+(m.sandStorms ? ",\"sand\":true}" : "}") : std::string());
    return o;
}

/// The generator's input as the entry `make`, and back. What the light of the star does to the ground is in the numbers already.
inline std::string recipe(const Input& in) {
    const auto& e=in.planet.env; std::string s="{\"env\":[";
    for (const auto v:{e.gravity_mg,e.pressure_Pa,e.oxygen_permille,e.temperature_C,e.light_permille,e.red_permille,e.ocean_permille,e.rain_mm,e.carbon_ppm,e.locked,in.planet.tiltTenths,in.planet.dayHours,in.planet.orbitMilliAU,in.planet.eccentricityPermille}) s+=(s.back()=='[' ? "" : ",")+std::to_string(v);
    s+="],\"is\":["; for (const bool b:{in.rocky,in.plants,in.landPlants,in.liquidWater,in.overcast}) s+=(s.back()=='[' ? "" : ",")+std::string(b ? "1" : "0");
    return s+"],\"ageGyr\":"+brief(in.ageGyr,6)+",\"oceans\":"+brief(in.waterOceans,6)+",\"cloud\":"+brief(in.cloudCover,6)+(in.sandSea>0 ? ",\"sandSea\":"+brief(in.sandSea) : std::string())+(in.storms>0 ? ",\"storms\":"+brief(in.storms) : std::string())+
        (in.rise!=1 ? ",\"rise\":"+brief(in.rise) : std::string())+(in.cratering!=1 ? ",\"cratering\":"+brief(in.cratering) : std::string())+(in.volcanoes!=1 ? ",\"volcanoes\":"+brief(in.volcanoes) : std::string())+"}";
}
} // namespace aiverse::genesis::globe
