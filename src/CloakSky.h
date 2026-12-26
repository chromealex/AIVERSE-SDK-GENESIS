#pragma once
// GENESIS: what a planet gives all the cloaks (Cloak.h) on it: the light of its star at the ground, its air, its soil and the light its plants are dyed for.
#include "BodyPlan.h"
#include "Cloak.h"
#include "Lithos.h"
#include "Mineral.h"

namespace aiverse::genesis::cloak {
/// What a planet gives every place on it.
struct Sky { double starK=5772, pressurePa=101325, uv=1, wind=2, moon=1, iron=1; bool copper=false; RGB soil{.17,.12,.08}, sand{.45,.36,.24}; pigment::Light leaf; mineral::Input rock; };      // rock: what its ground weathers out of, and the mean warmth and rain its soil and sand are told for
/// Which metal carries the breath in the blood of a planet, and what spoke for it most. Copper wins above 1.
struct Blood { double score=0; bool copper=false; enum Why { air, cold, rock } why=air; };
// GIVEN(copper): thin air (.13 bar of oxygen), a mean 13.5 degrees below ours or ground with e times as much copper to its iron would each turn the scale alone; by how tightly the two bloods hold oxygen and what they cost.
inline Blood blood(const bodyplan::Environment& e, double iron, double copper, bool breathes=true) {
    Blood o; const double o2=double(e.pressure_Pa)/101325*double(e.oxygen_permille)/1000, part[]{breathes ? dmath::log(.21/std::max(o2,1e-4))/.48 : 0.,(15-double(e.temperature_C))/13.5,dmath::log(copper/iron)}; for (int i=0;i<3;++i) { o.score+=part[i]; if (part[i]>part[o.why]) o.why=Blood::Why(i); } o.copper=o.score>1; return o; }
/// Iron and copper in the ground of a planet against ours (Lithos.h). Its size is read off its pull, as for a ball of rock.
struct Metals { double iron=1, copper=1; mineral::Input rock; };
inline Metals metals(const bodyplan::Environment& e) {
    lithos::Body b; const double G=std::max(.03,double(e.gravity_mg)/1000); b.radiusEarth=pow_(G,.588); b.massEarth=G*b.radiusEarth*b.radiusEarth; b.flux=double(e.light_permille)/1000; b.warmC=double(e.temperature_C); b.rainMm=double(e.rain_mm); b.seaShare=double(e.ocean_permille)/1000; b.airPa=double(e.pressure_Pa); b.oxygenPa=b.airPa*double(e.oxygen_permille)/1000;
    const auto p=lithos::planet({},b); Metals o; o.iron=std::clamp(lithos::have(p,lithos::Fe),.1,10.); o.copper=std::clamp(lithos::have(p,lithos::Cu),.1,10.); lithos::tint(p,o.rock); o.rock.temperatureC=e.temperature_C; o.rock.pressurePa=e.pressure_Pa; o.rock.oxygenPermille=e.oxygen_permille; o.rock.oceanPermille=std::max<std::int64_t>(e.ocean_permille,1); o.rock.rainMm=e.rain_mm; return o; }
/// The soil and the sand of one place of a planet: the same rock, weathered in the warmth and the rain of that place (Mineral.h). Black earth under cool grass, red earth in warm land, pale sand where it hardly rains.
inline void ground(const Sky& s, double C, double rainMm, RGB& soil, RGB& sand) {
    auto here=s.rock; here.temperatureC=std::llround(C); here.rainMm=std::llround(std::max(rainMm,0.)); auto a=mineral::ground(s.rock), b=mineral::ground(here); mineral::rust(a); mineral::rust(b);
    for (std::size_t k=0;k<3;++k) { soil[k]=std::clamp(s.soil[k]*double(b.soilR[k])/double(std::max<std::int64_t>(a.soilR[k],1)),.01,.8); sand[k]=std::clamp(s.sand[k]*double(b.sandR[k])/double(std::max<std::int64_t>(a.sandR[k],1)),.01,.85); } }
inline Sky sky(const bodyplan::Environment& e) {
    Sky s; s.leaf=pigment::light(e.red_permille,e.pressure_Pa,e.gravity_mg,e.oxygen_permille,e.temperature_C,e.ocean_permille,e.light_permille,e.edge_nm); s.starK=s.leaf.starK; s.pressurePa=double(e.pressure_Pa);
    const auto m=metals(e); s.rock=m.rock; s.iron=std::clamp(m.iron,.2,3.); s.copper=blood(e,m.iron,m.copper).copper;
    // Ultraviolet at the ground: what the star sends between 280 and 320 nm against the Sun, through its ozone.
    const auto near=[](double T) { double a=0; for (int l=290;l<=320;l+=5) a+=pigment::detail::planck(l,T,true); return a/(T*T*T*T); }; const double ozone=pigment::detail::ozone(s.leaf.oxygen,s.starK); s.uv=std::clamp(near(s.starK)/near(5772)*e_(-(ozone-300)/300),0.,6.); if (e.wind_permille>0) s.wind=std::clamp(2*double(e.wind_permille)/1000,.2,8.); return s; }
} // namespace aiverse::genesis::cloak
