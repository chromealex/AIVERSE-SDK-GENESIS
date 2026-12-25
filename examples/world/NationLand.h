#pragma once
// The ground of a planet as the history of its people asks for it (src/Nation.h): heights, water and what grows, from planet/Tile.h. No renderer.
#include "../planet/Json.h"
#include "../planet/Tile.h"
#include "../../src/Nation.h"
#include "../../src/Rocketry.h"
#include "Made.h"

namespace genesis::world {
namespace nation=aiverse::genesis::nation;

inline planet::Vec vec(nation::V v) { return {v.x,v.y,v.z}; }

/// `s` has to outlive what this returns. mats: plants.ground.cover of a planet whose plants.ground.habit is "mat", else 0.
inline nation::Land nationLand(const planet::Surface& s, const made::B::Input& in, double ageGyr, double mats=0, int moons=0) {
    nation::Land l; const auto& e=in.planet.env; l.seed=in.seed; l.radius=s.radius(); l.gravityG=double(e.gravity_mg)/1000; l.oxygenPermille=double(e.oxygen_permille); l.rainMm=double(e.rain_mm); l.ageGyr=ageGyr; l.airPa=double(e.pressure_Pa); l.moons=moons; l.mats=mats; l.sea=s.sea();
    namespace r=aiverse::genesis::rocketry; l.rocket=int(r::launch({l.gravityG*9.80665,l.radius,double(e.pressure_Pa),double(e.temperature_C)+273.15,double(e.molar_mg)*1e-6,double(in.planet.dayHours)*3600},7).reach);
    l.high=[&s](nation::V d, double step) { return s.height(vec(d),step); }; l.water=[&s](nation::V d, double step) { return s.water(vec(d),step); };
    l.cover=[&s](nation::V v, double step) { const auto d=vec(v); double a, b; const int face=planet::faceOf(d,a,b), level=std::clamp(int(std::floor(std::log2(s.radius()*planet::kPi/2/(step*4)))),1,24); const double m=std::ldexp(1.,level); const auto at=[&](double q) { return std::int32_t(std::clamp((q+1)/2*m,0.,m-1)); };
        constexpr int n=4, W=n+3; double h[W*W]; planet::Cover c[W*W]; s.fill({face,level,at(a),at(b)},n,h,c); nation::Cover o; o.warm=s.warmth(d); for (const auto& p:c) { o.soil+=p.soil; o.grass+=p.grass; o.trees+=p.trees; o.rock+=p.rock; o.sand+=p.sand; o.ice+=std::max(p.ice,p.snow); } for (double* p:{&o.soil,&o.grass,&o.trees,&o.rock,&o.sand,&o.ice}) *p/=255.*W*W; return o; };
    return l;
}
/// The people of a planet by its numbers (systems.json, worlds.json) on its ground, with their whole history: seconds, so in a worker. moons: how many
/// it has. No people: history.any is false. `s` has to outlive it: plans ask the ground.
struct Peopled { nation::Land land; nation::History history; };
inline Peopled peopled(const planet::Surface& s, const planet::Json& numbers, int moons=0) {
    Peopled o; made::B::Input in; if (!made::read(numbers,in)) return o; const double age=numbers.number("make.ageGyr",4.57); const auto folk=aiverse::genesis::kindred::look(in.planet,in.seed,in.starK,age,in.folk || in.small); if (!folk.present) return o;
    o.land=nationLand(s,in,age,numbers.word("plants.ground.habit")=="mat" ? numbers.number("plants.ground.cover") : 0,moons); o.history=nation::history(o.land,folk); return o;
}
/// What the page asks, for the slider of time: {"from":-10635,"to":3000,"stalled":"none","ways":{"craft":"grown", ...},"steps":[{"year":-10635,"name":"wander",
/// "ru":"...","en":"..."}, ...]}, "ended" if they died out. The words tell the step as this people went it. Empty: nobody.
inline std::string nationTold(const nation::History& h) {
    if (!h.any) return {}; const auto num=[](double v) { return std::to_string(std::lround(v)); }; const auto& w=h.ways; const auto at=[](const auto& names, auto v) { return std::string("\"")+names[std::size_t(v)]+"\""; };
    std::string o="{\"from\":"+num(h.from)+",\"to\":"+num(h.to)+(h.ended<nation::kNever ? ",\"ended\":"+num(h.ended) : "")+",\"stalled\":"+at(nation::kStallNames,h.stalled)
        +",\"ways\":{\"craft\":"+at(nation::kCraftNames,w.craft)+",\"force\":"+at(nation::kForceNames,w.force)+",\"carry\":"+at(nation::kCarryNames,w.carry)+",\"talk\":"+at(nation::kTalkNames,w.talk)+",\"glow\":"+at(nation::kGlowNames,w.glow)+",\"shape\":"+at(nation::kShapeNames,w.shape)+"},\"steps\":["; bool first=true;
    for (std::size_t e=0;e<std::size_t(nation::kEras);++e) if (h.since[e]<nation::kNever) { const auto& s=nation::kSteps[std::size_t(w.craft)][e]; o+=std::string(first ? "" : ",")+"{\"year\":"+num(h.since[e])+",\"name\":"+at(nation::kEraNames,e)+",\"ru\":\""+s.ru+"\",\"en\":\""+s.en+"\"}"; first=false; } return o+"]}";
}
} // namespace genesis::world
