#pragma once
// GENESIS: what a planet gives all the cloaks (Cloak.h) on it: the light of its star at the ground, its air, its soil and the light its plants are dyed for.
#include "BodyPlan.h"
#include "Cloak.h"

namespace aiverse::genesis::cloak {
/// What a planet gives every place on it.
struct Sky { double starK=5772, pressurePa=101325, uv=1, wind=2; RGB soil{.17,.12,.08}, sand{.45,.36,.24}; pigment::Light leaf; };
inline Sky sky(const bodyplan::Environment& e) {
    Sky s; s.leaf=pigment::light(e.red_permille,e.pressure_Pa,e.gravity_mg,e.oxygen_permille,e.temperature_C,e.ocean_permille,e.light_permille,e.edge_nm); s.starK=s.leaf.starK; s.pressurePa=double(e.pressure_Pa);
    // Ultraviolet at the ground: what the star sends between 280 and 320 nm against the Sun, through its ozone.
    const auto near=[](double T) { double a=0; for (int l=290;l<=320;l+=5) a+=pigment::detail::planck(l,T,true); return a/(T*T*T*T); }; const double ozone=pigment::detail::ozone(s.leaf.oxygen,s.starK); s.uv=std::clamp(near(s.starK)/near(5772)*e_(-(ozone-300)/300),0.,6.); if (e.wind_permille>0) s.wind=std::clamp(2*double(e.wind_permille)/1000,.2,8.); return s; }
} // namespace aiverse::genesis::cloak
