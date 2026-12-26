#pragma once
// The year, the day and the rain of one place of a planet, out of its numbers (globe.json, systems.json) by the climate of src/Biome.h and src/Daily.h.
#include "../planet/Json.h"
#include "../../src/Biome.h"
#include <cmath>
#include <string>

namespace genesis::world {
inline aiverse::genesis::biome::Planet planetIn(const planet::Json& j) {
    aiverse::genesis::biome::Planet p; auto& e=p.env; int k=0;
    if (j.has("make.env.13")) { for (auto* x:{&e.gravity_mg,&e.pressure_Pa,&e.oxygen_permille,&e.temperature_C,&e.light_permille,&e.red_permille,&e.ocean_permille,&e.rain_mm,&e.carbon_ppm,&e.locked,&p.tiltTenths,&p.dayHours,&p.orbitMilliAU,&p.eccentricityPermille}) *x=std::llround(j.number("make.env."+std::to_string(k++))); }
    else { e.gravity_mg=std::llround(1000*j.number("gravityG",1)); e.pressure_Pa=std::llround(j.number("pressurePa",101325)); e.temperature_C=std::llround(j.number("surfaceC",15)); e.light_permille=std::llround(1000*j.number("star.fluxEarth",1)); e.rain_mm=std::llround(j.number("rainMm",900)); e.locked=j.yes("locked"); p.tiltTenths=std::llround(10*j.number("tiltDeg",23.4)); p.dayHours=std::max(1ll,std::llround(j.number("dayHours",24))); }
    e.molar_mg=std::llround(j.number("air.molarMg",28968)); e.day_hours=p.dayHours; return p;
}
/// latitude in radians; warm: mean of the year there; rainMm: of a year there; seaKm: how far the open sea is (src/Coast.h), below 0: not known; highM: over the sea.
inline aiverse::genesis::biome::PlaceYear placeOf(const planet::Json& j, double latitude, double warm, double rainMm, double seaKm=-1, double highM=0) { return aiverse::genesis::biome::placeYear(planetIn(j),latitude*57.29577951308232,warm,rainMm,-1,seaKm,highM); }
} // namespace genesis::world
