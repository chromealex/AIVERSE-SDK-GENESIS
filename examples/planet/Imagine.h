#pragma once
// A rocky planet nobody has mapped, made on the page from its numbers: the maps of src/Globe.h in the shape of the files that
// genesis_globe writes, so that the viewer opens them as if they had come from the server.
//
// The numbers are a globe.json without what the maps decide, plus `make`: the input of the generator (`genesis_globe --numbers`,
// examples/world/worlds.json). Same numbers, same planet, on every machine. No renderer, no files, no threads of its own.
#include "GlobeFiles.h"        // -I src
#include "Json.h"
#include <charconv>

namespace genesis::planet {
namespace globe=aiverse::genesis::globe;

using Imagined=globe::Files;

/// The planet of `numbers`, `width` pixels round. An empty `globe`: these are not such numbers.
inline Imagined imagine(std::string_view numbers, int width) {
    const Json j(numbers); const auto end=numbers.rfind('}');
    if (!j.has("make.env.13") || !j.has("make.is.4") || !(j.number("radiusKm")>0) || end==std::string_view::npos) return {};
    globe::Input in; auto& e=in.planet.env; int k=0;
    for (auto* p:{&e.gravity_mg,&e.pressure_Pa,&e.oxygen_permille,&e.temperature_C,&e.light_permille,&e.red_permille,&e.ocean_permille,&e.rain_mm,&e.carbon_ppm,&e.locked,&in.planet.tiltTenths,&in.planet.dayHours,&in.planet.orbitMilliAU,&in.planet.eccentricityPermille}) *p=std::llround(j.number("make.env."+std::to_string(k++)));
    k=0; for (bool* p:{&in.rocky,&in.plants,&in.landPlants,&in.liquidWater,&in.overcast}) *p=j.number("make.is."+std::to_string(k++))>0;
    in.ageGyr=j.number("make.ageGyr",4.57); in.waterOceans=j.number("make.oceans"); in.cloudCover=j.number("make.cloud",-1); in.sandSea=j.number("make.sandSea",0); in.storms=j.number("make.storms",0);
    in.rise=j.number("make.rise",1); in.cratering=j.number("make.cratering",1); in.volcanoes=j.number("make.volcanoes",1); in.radiusKm=j.number("radiusKm");
    const auto seed=j.word("seed"); std::from_chars(seed.data(),seed.data()+seed.size(),in.seed);
    in.width=std::clamp(width/4*4,64,8192);
    auto o=globe::packed(globe::make(in),false);
    o.globe=std::string(numbers.substr(0,end))+","+o.globe+"}";
    return o;
}
} // namespace genesis::planet
