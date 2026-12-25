#pragma once
// The ground of a planet as the history of its people asks for it (src/Nation.h): heights, water and what grows, from planet/Tile.h. No renderer.
#include "../planet/Imagine.h"
#include "../planet/Json.h"
#include "../planet/Tile.h"
#include "../../src/Nation.h"
#include "../../src/Rocketry.h"
#include "Made.h"
#include <cstdio>
#include <memory>
#include <string_view>

namespace genesis::world {
namespace nation=aiverse::genesis::nation;

inline planet::Vec vec(nation::V v) { return {v.x,v.y,v.z}; }

/// `s` has to outlive what this returns. mats: plants.ground.cover of a planet whose plants.ground.habit is "mat", else 0.
inline nation::Land nationLand(const planet::Surface& s, const made::B::Input& in, double ageGyr, double mats=0, int moons=0) {
    nation::Land l; const auto& e=in.planet.env; l.seed=in.seed; l.radius=s.radius(); l.gravityG=double(e.gravity_mg)/1000; l.oxygenPermille=double(e.oxygen_permille); l.rainMm=double(e.rain_mm); l.ageGyr=ageGyr; l.airPa=double(e.pressure_Pa); l.moons=moons; l.dayHours=double(in.planet.dayHours); l.mats=mats; l.sea=s.sea();
    namespace r=aiverse::genesis::rocketry; l.rocket=int(r::launch({l.gravityG*9.80665,l.radius,double(e.pressure_Pa),double(e.temperature_C)+273.15,double(e.molar_mg)*1e-6,double(in.planet.dayHours)*3600},7).reach);
    l.high=[&s](nation::V d, double step) { return s.height(vec(d),step); }; l.water=[&s](nation::V d, double step) { return s.water(vec(d),step); };
    l.cover=[&s](nation::V v, double step) { const auto d=vec(v); double a, b; const int face=planet::faceOf(d,a,b), level=std::clamp(int(std::floor(std::log2(s.radius()*planet::kPi/2/(step*8)))),1,24); const double m=std::ldexp(1.,level); const auto at=[&](double q) { return std::int32_t(std::clamp((q+1)/2*m,0.,m-1)); };
        constexpr int n=8, W=n+3;      // fill() works in eights and leaves a smaller mesh empty
         double h[W*W]; planet::Cover c[W*W]; s.fill({face,level,at(a),at(b)},n,h,c); nation::Cover o; o.warm=s.warmth(d); for (const auto& p:c) { o.soil+=p.soil; o.grass+=p.grass; o.trees+=p.trees; o.rock+=p.rock; o.sand+=p.sand; o.ice+=std::max(p.ice,p.snow); } for (double* p:{&o.soil,&o.grass,&o.trees,&o.rock,&o.sand,&o.ice}) *p/=255.*W*W; return o; };
    return l;
}
/// The people of a planet by its numbers (systems.json, worlds.json), with their whole history: some seconds, so in a worker. moons: how many it has.
/// No people: history.any is false. The history is made on a map of its own, kWide round, whatever the device draws: so a telephone, a computer and our
/// programs tell of the same towns. Its ground is the generator's, whole numbers up to the maps, the same on every machine.
struct Peopled { std::shared_ptr<const planet::Surface> ground; nation::Land land; nation::History history; };      // ground: the map of the history, if land asks it
inline constexpr int kWide=1024;
inline Peopled peopled(std::string_view text, int moons=0) {
    Peopled o; const planet::Json numbers(text); made::B::Input in; if (!made::read(numbers,in)) return o; const double age=numbers.number("make.ageGyr",4.57); const auto folk=aiverse::genesis::kindred::look(in.planet,in.seed,in.starK,age,in.folk || in.small); if (!folk.present) return o;
    { const auto m=planet::imagine(text,kWide); if (m.globe.empty()) return o; const int w=m.width; o.ground=planet::open({m.globe,w,w/2,m.relief.data(),{w/2,w/4,nullptr,m.life},{w/2,w/4,nullptr,m.ground},{},{}}); if (!o.ground) return o; }
    o.land=nationLand(*o.ground,in,age,numbers.word("plants.ground.habit")=="mat" ? numbers.number("plants.ground.cover") : 0,moons); o.history=nation::history(o.land,folk); return o;
}
/// The same with the towns on the ground `drawn`, which plans then ask and which has to outlive this. A town that would stand in the water there moves a little.
inline Peopled peopled(const planet::Surface& drawn, std::string_view text, int moons=0) {
    Peopled o=peopled(text,moons); if (!o.history.any) return o; auto land=nationLand(drawn,[&] { made::B::Input in; made::read(planet::Json(text),in); return in; }(),o.land.ageGyr,o.land.mats,moons); o.land=std::move(land); o.ground.reset(); nation::seat(o.history,o.land); return o;
}
/// What the page asks, for the slider of time: {"from":-9165,"to":3000,"stalled":"none","ways":{"craft":"grown", ...},"steps":[{"year":-9165,"name":"wander",
/// "ru":"...","en":"...","life":{"ru":"...","en":"..."},"people":2100,"watts":2.1e5,"towns":48,"largest":67,"work":{"gather":0.4, ...}}, ...]}, "ended" if they died out, "remakes": the year from which
/// they can remake another world.
/// The numbers of a step are those of its last years (of the last step: of the last year counted). The step "whole" also has "city": the shares, heat and
/// density of nation::Whole. "mark" of every step: footprint::Mark, their planet under them; "body": what warmth, weight and air they bear; "power": [[year, people, watts], ...] every fifty years from the first gardens on. The words tell the step as this people went it. Empty: nobody.
inline std::string nationTold(const nation::History& h) {
    if (!h.any) return {}; const auto num=[](double v) { char b[32]; std::snprintf(b,sizeof b,"%.0f",v); return std::string(b); }; const auto part=[](double v) { char b[32]; std::snprintf(b,sizeof b,"%.3f",v); return std::string(b); };
    const auto& w=h.ways; const auto at=[](const auto& names, auto v) { return std::string("\"")+names[std::size_t(v)]+"\""; }; const auto said=[](const nation::Said& s) { return std::string("\"ru\":\"")+s.ru+"\",\"en\":\""+s.en+"\""; };
    std::string o="{\"from\":"+num(h.from)+",\"to\":"+num(h.to)+(h.ended<nation::kNever ? ",\"ended\":"+num(h.ended) : "")+",\"stalled\":"+at(nation::kStallNames,h.stalled)
        +(h.remakes<nation::kNever ? ",\"remakes\":"+num(h.remakes) : "")+",\"ways\":{\"craft\":"+at(nation::kCraftNames,w.craft)+",\"force\":"+at(nation::kForceNames,w.force)+",\"carry\":"+at(nation::kCarryNames,w.carry)+",\"talk\":"+at(nation::kTalkNames,w.talk)+",\"glow\":"+at(nation::kGlowNames,w.glow)+",\"shape\":"+at(nation::kShapeNames,w.shape)+"},\"steps\":["; bool first=true;
    for (std::size_t e=0;e<std::size_t(nation::kEras);++e) if (h.since[e]<nation::kNever) {
        double end=h.to; for (std::size_t i=e+1;i<std::size_t(nation::kEras);++i) if (h.since[i]<nation::kNever) { end=h.since[i]; break; }
        const auto n=nation::at(h,std::max(h.since[e],end-1)); const nation::Town* big=nullptr; for (const auto& t:n.towns) if (t.capital) big=&t; const nation::Jobs j=big ? big->jobs : nation::Jobs{}; const auto c=std::size_t(w.craft);
        o+=std::string(first ? "" : ",")+"{\"year\":"+num(h.since[e])+",\"name\":"+at(nation::kEraNames,e)+","+said(nation::kSteps[c][e])+",\"life\":{"+said(nation::kLife[c][e])+"},\"people\":"+num(n.population)+",\"watts\":"+num(n.remaking.allW)+",\"towns\":"+std::to_string(n.towns.size())+",\"largest\":"+std::to_string(big ? big->population : 0)
            +",\"work\":{\"gather\":"+part(j.gather)+",\"hunt\":"+part(j.hunt)+",\"farm\":"+part(j.farm)+",\"craft\":"+part(j.craft)+",\"build\":"+part(j.build)+",\"trade\":"+part(j.trade)+",\"study\":"+part(j.study)+"}";
        if (nation::Era(e)==nation::Era::Whole) { const auto& q=n.whole; o+=",\"city\":{\"most\":"+num(q.most)+",\"built\":"+part(q.built)+",\"sea\":"+part(q.sea)+",\"perKm2\":"+num(q.perKm2)+",\"wattsEach\":"+num(q.wattsEach)+",\"heatW\":"+num(q.heatW)+",\"shade\":"+part(q.shade)+",\"fields\":"+part(q.fields)+",\"flying\":"+num(q.flying)+",\"orbitsPerDay\":"+num(q.orbitsPerDay)+"}"; }
        const auto& m=n.mark; o+=",\"mark\":{\"cleared\":"+part(m.cleared)+",\"woods\":"+part(m.woods)+",\"soil\":"+part(m.soil)+",\"kinds\":"+part(m.kinds)+",\"co2Pa\":"+part(m.co2Pa)+",\"warmK\":"+part(m.warmK)+",\"heatWm2\":"+part(m.heatWm2)+",\"ice\":"+part(m.ice)+",\"seaM\":"+part(m.seaM)+",\"tamed\":"+part(m.tamed)+",\"lit\":"+part(m.lit)+",\"mend\":"+part(m.mend)+"}}"; first=false; }
    // Every fifty years from the first gardens on: [year, people, watts], for what they do to their planet and to others.
    const auto body=nation::remaking(h,h.to,0); const auto one=[&](const char* name, double v) { return std::string(",\"")+name+"\":"+part(v); };
    o+="],\"body\":{\"coldC\":"+part(body.coldC)+one("bestC",body.bestC)+one("hotC",body.hotC)+one("leastG",body.leastG)+one("mostG",body.mostG)+one("leastPa",body.leastPa)+one("bestPa",body.bestPa)+one("mostPa",body.mostPa)+one("leastO2Pa",body.leastO2Pa)+one("bestO2Pa",body.bestO2Pa)+one("mostO2Pa",body.mostO2Pa)+"},\"power\":["; first=true; for (double y=h.since[1];y<h.to;y+=50) { const auto n=nation::at(h,y); o+=std::string(first ? "" : ",")+"["+num(y)+","+num(n.population)+","+num(n.remaking.allW)+"]"; first=false; }
    return o+"]}";
}
} // namespace genesis::world
