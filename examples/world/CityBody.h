#pragma once
// A body for src/City.h out of a line of text: home=air,high=1.13,kg=16.4,g=.579,... as city_told and spires_view take it.
#include "City.h"
#include <cstdlib>
#include <sstream>
#include <string>
namespace genesis::world {
inline bool cityBody(const std::string& text, aiverse::genesis::city::Body& b) { namespace city=aiverse::genesis::city; std::stringstream in(text); std::string a; while (std::getline(in,a,',')) { const auto k=a.find('='); if (k==std::string::npos) return false; const std::string n=a.substr(0,k), v=a.substr(k+1); const double x=std::atof(v.c_str()); if (n=="home") b.home=v=="seabed" ? city::Body::seabed : v=="air" ? city::Body::air : v=="shore" ? city::Body::shore : city::Body::land; else if (n=="high") b.heightM=x; else if (n=="kg") b.kg=x; else if (n=="g") b.gravityG=x; else if (n=="warm") b.warmC=x; else if (n=="pa") b.airPa=x; else if (n=="o2") b.oxygen=x; else if (n=="light") b.light=x; else if (n=="lift") b.lift=x; else if (n=="rock") b.rock=x; else if (n=="legs") b.legs=int(x); else if (n=="swarm") b.swarm=int(x); else if (n=="still") b.still=x>0; else if (n=="hive") b.hive=x>0; else if (n=="rain") b.rainMm=x; else if (n=="seed") b.seed=std::strtoull(v.c_str(),nullptr,10); else return false; } return true; }
} // namespace genesis::world
