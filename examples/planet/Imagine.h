#pragma once
// A rocky planet nobody has mapped, made on the page from its numbers: the maps of src/Globe.h in the shape of the files that
// genesis_globe writes, so that the viewer opens them as if they had come from the server.
//
// The numbers are a globe.json without what the maps decide, plus `make`: the input of the generator (`genesis_globe --numbers`,
// examples/world/worlds.json). Same numbers, same planet, on every machine. No renderer, no files, no threads of its own.
#include "Globe.h"        // -I src
#include "Json.h"
#include <charconv>
#include <cstdio>

namespace genesis::planet {
namespace globe=aiverse::genesis::globe;

inline std::string brief(double v, int digits=4) { char b[64]; std::snprintf(b,sizeof b,"%.*g",digits,v); return b; }
inline std::uint8_t share(double v) { return std::uint8_t(std::clamp(v,0.,1.)*255+.5); }

/// The planet's own files as bytes: relief as height.bin unpacked, RGB pictures; `clouds` is empty without separate clouds.
struct Imagined { std::string globe; int width=0; std::vector<std::uint8_t> relief, life, ground, clouds; };

/// Relief as height.bin keeps it: metres / 2 above sea level, metres / 8 below, each row as differences, low and high bytes apart.
inline std::vector<std::uint8_t> packRelief(const globe::Maps& m) {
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
inline Imagined packed(const globe::Maps& m, bool cratered) {
    Imagined o; o.width=m.w; o.relief=packRelief(m);
    const auto trees=halved(m.trees,m.w,m.h), grass=halved(m.grass,m.w,m.h), ice=halved(m.ice,m.w,m.h), sand=halved(m.sand,m.w,m.h), warm=halved(m.warm,m.w,m.h), tone=halved(m.tone,m.w,m.h);
    const double cold=double(*std::min_element(warm.begin(),warm.end())), hot=std::max(double(*std::max_element(warm.begin(),warm.end())),cold+1);
    o.life.resize(trees.size()*3); o.ground.resize(trees.size()*3);
    for (std::size_t i=0;i<trees.size();++i) {
        o.life[3*i]=share(double(trees[i])); o.life[3*i+1]=share(double(grass[i])); o.life[3*i+2]=share(double(ice[i]));
        o.ground[3*i]=share(double(sand[i])); o.ground[3*i+1]=share((double(warm[i])-cold)/(hot-cold)); o.ground[3*i+2]=share(double(tone[i]));
    }
    const bool bodies=!m.cloudAmount.empty(); o.clouds.resize(m.cloudAmount.size()*3);
    for (std::size_t i=0;i<m.cloudAmount.size();++i) { o.clouds[3*i]=share(double(m.cloudAmount[i])); o.clouds[3*i+1]=share(double(m.cloudVeil[i])); o.clouds[3*i+2]=share(double(m.cloudTop[i])); }
    o.globe="\"width\":"+std::to_string(m.w)+",\"heightM\":["+brief(double(m.low),6)+","+brief(double(m.high),6)+"],\"warmC\":["+brief(cold)+","+brief(hot)+"],\"plates\":"+(m.plates ? "true" : "false")+
        ",\"cratered\":"+(cratered || m.craters>0 ? "true" : "false")+",\"shares\":{\"ocean\":"+brief(m.oceanShare)+",\"ice\":"+brief(m.iceShare)+",\"cloud\":"+brief(m.cloudShare)+",\"trees\":"+brief(m.treeShare)+"}"+
        (bodies ? ",\"clouds\":{\"baseM\":"+brief(m.cloudBaseM)+",\"topM\":"+brief(m.cloudTopM)+",\"windMS\":"+brief(m.cloudWindMS)+",\"cells\":"+std::to_string(m.cloudCells)+"}" : std::string());
    return o;
}

/// The generator's input as the entry `make`, and back. What the light of the star does to the ground is in the numbers already.
inline std::string recipe(const globe::Input& in) {
    const auto& e=in.planet.env; std::string s="{\"env\":[";
    for (const auto v:{e.gravity_mg,e.pressure_Pa,e.oxygen_permille,e.temperature_C,e.light_permille,e.red_permille,e.ocean_permille,e.rain_mm,e.carbon_ppm,e.locked,in.planet.tiltTenths,in.planet.dayHours,in.planet.orbitMilliAU,in.planet.eccentricityPermille}) s+=(s.back()=='[' ? "" : ",")+std::to_string(v);
    s+="],\"is\":["; for (const bool b:{in.rocky,in.plants,in.landPlants,in.liquidWater,in.overcast}) s+=(s.back()=='[' ? "" : ",")+std::string(b ? "1" : "0");
    return s+"],\"ageGyr\":"+brief(in.ageGyr,6)+",\"oceans\":"+brief(in.waterOceans,6)+",\"cloud\":"+brief(in.cloudCover,6)+"}";
}

/// The planet of `numbers`, `width` pixels round. An empty `globe`: these are not such numbers.
inline Imagined imagine(std::string_view numbers, int width) {
    const Json j(numbers); const auto end=numbers.rfind('}');
    if (!j.has("make.env.13") || !j.has("make.is.4") || !(j.number("radiusKm")>0) || end==std::string_view::npos) return {};
    globe::Input in; auto& e=in.planet.env; int k=0;
    for (auto* p:{&e.gravity_mg,&e.pressure_Pa,&e.oxygen_permille,&e.temperature_C,&e.light_permille,&e.red_permille,&e.ocean_permille,&e.rain_mm,&e.carbon_ppm,&e.locked,&in.planet.tiltTenths,&in.planet.dayHours,&in.planet.orbitMilliAU,&in.planet.eccentricityPermille}) *p=std::llround(j.number("make.env."+std::to_string(k++)));
    k=0; for (bool* p:{&in.rocky,&in.plants,&in.landPlants,&in.liquidWater,&in.overcast}) *p=j.number("make.is."+std::to_string(k++))>0;
    in.ageGyr=j.number("make.ageGyr",4.57); in.waterOceans=j.number("make.oceans"); in.cloudCover=j.number("make.cloud",-1); in.radiusKm=j.number("radiusKm");
    const auto seed=j.word("seed"); std::from_chars(seed.data(),seed.data()+seed.size(),in.seed);
    in.width=std::clamp(width/4*4,64,8192);
    auto o=packed(globe::make(in),false);
    o.globe=std::string(numbers.substr(0,end))+","+o.globe+"}";
    return o;
}
} // namespace genesis::planet
