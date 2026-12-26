#pragma once
// The ground of a planet as the history of its people asks for it (src/Nation.h): heights, water and what grows, from planet/Tile.h. No renderer.
#include "../planet/Imagine.h"
#include "../planet/Json.h"
#include "../planet/Tile.h"
#include "../../src/Kinfolk.h"
#include "../../src/Nation.h"
#include "../../src/Ascent.h"
#include "../../src/Megacity.h"
#include "../../src/Rocketry.h"
#include "Made.h"
#include <cstdio>
#include <memory>
#include <string_view>
#include <unordered_map>

namespace genesis::world {
namespace nation=aiverse::genesis::nation;

inline planet::Vec vec(nation::V v) { return {v.x,v.y,v.z}; }

/// `s` has to outlive what this returns. mats: plants.ground.cover of a planet whose plants.ground.habit is "mat", else 0.
inline nation::Land nationLand(const planet::Surface& s, const made::B::Input& in, double ageGyr, double mats=0, int moons=0) {
    nation::Land l; const auto& e=in.planet.env; l.seed=aiverse::genesis::kinfolk::fate(in); l.radius=s.radius(); l.gravityG=double(e.gravity_mg)/1000; l.oxygenPermille=double(e.oxygen_permille); l.rainMm=double(e.rain_mm); l.ageGyr=ageGyr; l.airPa=double(e.pressure_Pa); l.moons=moons; l.dayHours=double(in.planet.dayHours); l.mats=mats; l.sea=s.sea();
    { const auto& b=in.soil; l.ground.red=b.x>0 && b.z>0 ? b.x/b.z : 2; l.ground.flux=double(e.light_permille)/1000; l.ground.molar=double(e.molar_mg)*1e-6; }
    namespace r=aiverse::genesis::rocketry; const r::World world{l.gravityG*9.80665,l.radius,double(e.pressure_Pa),double(e.temperature_C)+273.15,double(e.molar_mg)*1e-6,double(in.planet.dayHours)*3600}; l.rocket=int(r::launch(world,7).reach);
    // The craft is chosen by the history and the way up goes with it: threads, a river of iron or a bladder and a beam.
    l.rises=[world](nation::Craft c) { namespace a=aiverse::genesis::ascent; return (c==nation::Craft::Spun ? a::thread(world) : c==nation::Craft::Cast || c==nation::Craft::Built || c==nation::Craft::Carved ? a::river(world) : a::beam(world)).can; };
    l.high=[&s](nation::V d, double step) { return s.height(vec(d),step); }; l.water=[&s](nation::V d, double step) { return s.water(vec(d),step); };
    l.cover=[&s](nation::V v, double step) { const auto d=vec(v); double a, b; const int face=planet::faceOf(d,a,b), level=std::clamp(int(std::floor(std::log2(s.radius()*planet::kPi/2/(step*8)))),1,24); const double m=std::ldexp(1.,level); const auto at=[&](double q) { return std::int32_t(std::clamp((q+1)/2*m,0.,m-1)); };
        constexpr int n=8, W=n+3;      // fill() works in eights and leaves a smaller mesh empty
         double h[W*W]; planet::Cover c[W*W]; s.fill({face,level,at(a),at(b)},n,h,c); nation::Cover o; o.warm=s.warmth(d); for (const auto& p:c) { o.soil+=p.soil; o.grass+=p.grass; o.trees+=p.trees; o.rock+=p.rock; o.sand+=p.sand; o.ice+=std::max(p.ice,p.snow); } for (double* p:{&o.soil,&o.grass,&o.trees,&o.rock,&o.sand,&o.ice}) *p/=255.*W*W; return o; };
    return l;
}
/// The floor of the sea as the land of those who live on it: turned over about the level of the sea, so that land bars the way as the sea does for others, and the shallows by the shore, where the most grows, lie
/// where their best ground is. The scene draws no towns there: this is for the telling alone.
// GIVEN(sea-light): light falls e times in 22 m of clear water, and what sinks from above is a twelfth of what grows in the light, e times less for every kilometre: the open seas of the Earth.
inline nation::Land floorOf(nation::Land l) {
    const auto high=l.high; const auto cover=l.cover; const double sea=l.sea; l.under=true; l.rainMm=900; l.mats=0; l.ground.grass=.6; l.ground.trees=0; const auto deep=[high,sea](nation::V d, double step) { return sea-high(d,step); };
    l.high=[deep,sea](nation::V d, double step) { return sea+deep(d,step); }; l.water=[sea](nation::V, double) { return sea; };
    l.cover=[deep,cover](nation::V d, double step) { const auto up=cover(d,step); const double z=std::max(0.,deep(d,step)); nation::Cover o; const double top=std::max(up.warm,-2.), cold=std::min(top,4.); o.warm=cold+(top-cold)*std::exp(-z/300); o.grass=std::min(1.,std::exp(-z/22)*1.6+.08*std::exp(-z/1000)); o.soil=.8; o.rock=.2; return o; };      // under some hundred metres water is at four degrees everywhere
    return l;
}
/// The people of a planet by its numbers (systems.json, worlds.json), with their whole history: some seconds, so in a worker. moons: how many it has.
/// No people: history.any is false. The history is made on a map of its own, kWide round, whatever the device draws: so a telephone, a computer and our
/// programs tell of the same towns. Its ground is the generator's, whole numbers up to the maps, the same on every machine.
struct Peopled { std::shared_ptr<const planet::Surface> ground; nation::Land land; nation::History history; aiverse::genesis::kindred::No no=aiverse::genesis::kindred::No::none; bool under=false; };      // ground: the map of the history, if land asks it; no: why nobody lives there; under: they do, on the floor of the sea: their history is told, but the scene has no towns of theirs
/// Those a visitor meets there (Made.h has their bodies), as a history asks for them. The beasts are looked through only where the people descends from them: a second or two.
inline aiverse::genesis::kinfolk::Kin whoLives(const made::B::Input& in) {
    namespace k=aiverse::genesis::kinfolk; if (!k::wantsBeasts(in)) return k::of(in); auto wild=in; wild.upright=wild.strange=false; return k::of(in,made::kinds(wild));
}
inline constexpr int kWide=1024;
inline Peopled peopled(std::string_view text, int moons=0, bool limbs=false) {      // limbs: a city of theirs is shown, so somebody lives there, whatever is told of the life (Kindred.h)
    Peopled o; const planet::Json numbers(text); made::B::Input in; if (!made::read(numbers,in)) return o; const double age=in.ageGyr=numbers.number("make.ageGyr",4.57); auto kin=whoLives(in); if (limbs && (!kin.traits.present || !kin.ashore())) { kin={}; kin.traits=aiverse::genesis::kindred::look(in.planet,in.seed,in.starK,age,in.folk || in.small || !in.cast.empty(),in.hive,true); } const auto& folk=kin.traits; o.no=folk.no; o.under=kin.under; if (!folk.present || (!kin.ashore() && kin.home!=aiverse::genesis::minds::Home::seabed)) return o;
    { const auto m=planet::imagine(text,kWide); if (m.globe.empty()) return o; const int w=m.width; o.ground=planet::open({m.globe,w,w/2,m.relief.data(),{w/2,w/4,nullptr,m.life},{w/2,w/4,nullptr,m.ground},{},{}}); if (!o.ground) return o; }
    o.land=nationLand(*o.ground,in,age,numbers.word("plants.ground.habit")=="mat" ? numbers.number("plants.ground.cover") : 0,moons);
    { auto& g=o.land.ground; g.cloud=numbers.number("make.cloud",g.cloud); if (g.cloud<0) g.cloud=.5; g.haze=numbers.number("air.hazeMicroPerM",120)*1e-6; if (numbers.has("plants.canopy.cover")) g.trees=numbers.number("plants.canopy.cover"); if (numbers.word("plants.ground.habit")!="mat") g.grass=numbers.number("plants.ground.cover",0); } if (o.under) o.land=floorOf(std::move(o.land)); o.history=nation::history(o.land,folk); return o;
}
/// The same with the towns on the ground `drawn`, which plans then ask and which has to outlive this. A town that would stand in the water there moves a little.
inline Peopled peopled(const planet::Surface& drawn, std::string_view text, int moons=0, bool limbs=false) {
    Peopled o=peopled(text,moons,limbs); if (o.under) o.history={}; if (!o.history.any) return o; auto land=nationLand(drawn,[&] { made::B::Input in; made::read(planet::Json(text),in); return in; }(),o.land.ageGyr,o.land.mats,moons); o.land=std::move(land); o.ground.reset(); nation::seat(o.history,o.land); return o;
}
/// What the page asks, for the slider of time: {"from":-9165,"to":3000,"stalled":"none","ways":{"craft":"grown", ...},"steps":[{"year":-9165,"name":"wander",
/// "ru":"...","en":"...","life":{"ru":"...","en":"..."},"people":2100,"watts":2.1e5,"towns":48,"largest":67,"work":{"gather":0.4, ...}}, ...]}, "ended" if they died out, "remakes": the year from which
/// they can remake another world.
/// The numbers of a step are those of its last years (of the last step: of the last year counted). The step "whole" also has "city": the shares, heat and
/// density of nation::Whole. "mark" of every step: footprint::Mark, their planet under them; "body": what warmth, weight and air they bear; "power": [[year, people, watts], ...] every fifty years from the first gardens on. The words tell the step as this people went it. Empty: nobody.
/// extra: what others have to say of every step, ready to stand in it: ",\"name\":..." (CarriedTold.h).
using Extras=std::array<std::string,std::size_t(nation::kEras)>;
inline std::string nationTold(const nation::History& h, const Extras& extra={}) {
    if (!h.any) return {}; const auto num=[](double v) { char b[32]; std::snprintf(b,sizeof b,"%.0f",v); return std::string(b); }; const auto part=[](double v) { char b[32]; std::snprintf(b,sizeof b,"%.3f",v); return std::string(b); };
    const auto& w=h.ways; const auto at=[](const auto& names, auto v) { return std::string("\"")+names[std::size_t(v)]+"\""; }; const auto said=[](const nation::Said& s) { return std::string("\"ru\":\"")+s.ru+"\",\"en\":\""+s.en+"\""; };
    std::string o="{\"from\":"+num(h.from)+",\"to\":"+num(h.to)+(h.ended<nation::kNever ? ",\"ended\":"+num(h.ended) : "")+",\"stalled\":"+at(nation::kStallNames,h.stalled)
        +(h.under ? ",\"under\":true" : "")+(h.remakes<nation::kNever && !h.under ? ",\"remakes\":"+num(h.remakes) : "")+",\"ways\":{\"craft\":"+at(nation::kCraftNames,w.craft)+",\"force\":"+at(nation::kForceNames,w.force)+",\"carry\":"+at(nation::kCarryNames,w.carry)+",\"talk\":"+at(nation::kTalkNames,w.talk)+",\"glow\":"+at(nation::kGlowNames,w.glow)+",\"shape\":"+at(nation::kShapeNames,w.shape)+"},\"steps\":["; bool first=true;
    for (std::size_t e=0;e<std::size_t(nation::kEras);++e) if (h.since[e]<nation::kNever) {
        double end=h.to; for (std::size_t i=e+1;i<std::size_t(nation::kEras);++i) if (h.since[i]<nation::kNever) { end=h.since[i]; break; }
        const auto n=nation::at(h,std::max(h.since[e],end-1)); const nation::Town* big=nullptr; for (const auto& t:n.towns) if (t.capital) big=&t; const nation::Jobs j=big ? big->jobs : nation::Jobs{}; const auto c=std::size_t(w.craft);
        o+=std::string(first ? "" : ",")+"{\"year\":"+num(h.since[e])+",\"name\":"+at(nation::kEraNames,e)+","+said(nation::stepSaid(w.craft,e,h.under))+",\"life\":{"+said(nation::lifeSaid(w.craft,e,h.under))+"},\"people\":"+num(n.population)+",\"watts\":"+num(n.remaking.allW)+",\"towns\":"+std::to_string(n.towns.size())+",\"largest\":"+std::to_string(big ? big->population : 0)
            +",\"work\":{\"gather\":"+part(j.gather)+",\"hunt\":"+part(j.hunt)+",\"farm\":"+part(j.farm)+",\"craft\":"+part(j.craft)+",\"build\":"+part(j.build)+",\"trade\":"+part(j.trade)+",\"study\":"+part(j.study)+"}"+extra[e];
        if (nation::Era(e)==nation::Era::Whole) { const auto& q=n.whole; o+=",\"city\":{\"most\":"+num(q.most)+",\"built\":"+part(q.built)+",\"sea\":"+part(q.sea)+",\"perKm2\":"+num(q.perKm2)+",\"wattsEach\":"+num(q.wattsEach)+",\"heatW\":"+num(q.heatW)+",\"shade\":"+part(q.shade)+",\"fields\":"+part(q.fields)+",\"flying\":"+num(q.flying)+",\"orbitsPerDay\":"+num(q.orbitsPerDay)+"}"; }
        auto m=n.mark; if (h.under) m.cleared=0, m.woods=m.soil=1; /* what they till is not seen from above */ o+=",\"mark\":{\"cleared\":"+part(m.cleared)+",\"woods\":"+part(m.woods)+",\"soil\":"+part(m.soil)+",\"kinds\":"+part(m.kinds)+",\"co2Pa\":"+part(m.co2Pa)+",\"warmK\":"+part(m.warmK)+",\"heatWm2\":"+part(m.heatWm2)+",\"ice\":"+part(m.ice)+",\"seaM\":"+part(m.seaM)+",\"tamed\":"+part(m.tamed)+",\"lit\":"+part(m.lit)+",\"mend\":"+part(m.mend)+"}}"; first=false; }
    // Every fifty years from the first gardens on: [year, people, watts], for what they do to their planet and to others.
    const auto body=nation::remaking(h,h.to,0); const auto one=[&](const char* name, double v) { return std::string(",\"")+name+"\":"+part(v); };
    o+="],\"body\":{\"coldC\":"+part(body.coldC)+one("bestC",body.bestC)+one("hotC",body.hotC)+one("leastG",body.leastG)+one("mostG",body.mostG)+one("leastPa",body.leastPa)+one("bestPa",body.bestPa)+one("mostPa",body.mostPa)+one("leastO2Pa",body.leastO2Pa)+one("bestO2Pa",body.bestO2Pa)+one("mostO2Pa",body.mostO2Pa)+"},\"power\":["; first=true; for (double y=h.since[1];y<h.to;y+=50) { const auto n=nation::at(h,y); o+=std::string(first ? "" : ",")+"["+num(y)+","+num(n.population)+","+num(n.remaking.allW)+"]"; first=false; }
    return o+"]}";
}
/// The discoveries of a people and why, Craftwork.h: {"facts":[["ru","en","ru of it","en of it"], ...],"all":[{"id":"mirror","branch":"heat","state":"main","year":-1950,
/// "ru":"...","en":"...","why":["ru","en"],"needs":["flame"],"instead":""}, ...],"branches":[["heat","ru","en"], ...]}. No year: never, not needed or not yet.
inline std::string craftTold(const nation::History& h) {
    if (!h.any) return {}; std::string o="{\"facts\":["; const auto q=[](const std::string& s) { return "\""+s+"\""; }; bool first=true;
    for (const auto& f:h.work.facts) { o+=std::string(first ? "" : ",")+"["+q(f.name.ru)+","+q(f.name.en)+","+q(f.ru)+","+q(f.en)+"]"; first=false; } o+="],\"all\":["; first=true;
    for (const auto& t:h.work.all) { o+=std::string(first ? "" : ",")+"{\"id\":"+q(t.id)+",\"branch\":"+q(nation::kBranchNames[std::size_t(t.branch)])+",\"state\":"+q(nation::kStateNames[std::size_t(t.state)]); first=false; const double year=h.since[std::size_t(t.era)];
        if (t.state>nation::State::Spare && year<nation::kNever && t.branch!=nation::Branch::Star) o+=",\"year\":"+std::to_string(std::lround(year)); o+=",\"ru\":"+q(t.name.ru)+",\"en\":"+q(t.name.en)+",\"why\":["+q(t.ru)+","+q(t.en)+"],\"needs\":["; bool one=true; for (const char* n:t.needs) { o+=(one ? "" : ",")+q(n); one=false; } o+="],\"instead\":"+q(t.instead)+"}"; }
    o+="],\"branches\":["; for (std::size_t i=0;i<std::size_t(nation::kBranches);++i) o+=std::string(i ? "," : "")+"["+q(nation::kBranchNames[i])+","+q(nation::kBranchSaid[i].ru)+","+q(nation::kBranchSaid[i].en)+"]"; return o+"]}";
}
/// What CityShell.h draws round the planet, small enough to lie beside the words: {"craft":"grown","towns":[[x,y,z,founded,ended,parent], ...],"hearts":[[x,y,z],
/// ...],"rings":[[since,overKm,wideKm,tilt,node,tethers,docks,turnHours], ...],"years":[[year,reachKm,built,sea,grown,corridors,night,clouds,veil,topM,deepM,
/// movers,shipsPerDay,ground,depths,sky], ...],"tiers":[[lowM,highM,share,shine,"ru","en"], ...]}. parent: number of the town a way leads to, -1: none; ended: 1e9 while
/// it stands; tiers: of the last year. Rings grow as nation::Megacity tells. Empty before Era::Woven and for nobody.
inline std::string shellTold(const nation::History& h, const nation::Land& land) {
    using nation::Era; const double from=h.any ? h.since[std::size_t(Era::Woven)] : nation::kNever; if (from>=nation::kNever) return {}; std::string o="{\"craft\":\""+std::string(nation::kCraftNames[std::size_t(h.ways.craft)])+"\""; bool first=true;
    const auto row=[&](std::initializer_list<double> v, const char* format="%.5g") { o+=first ? "[" : ",["; first=false; bool one=true; for (const double x:v) { char b[32]; std::snprintf(b,sizeof b,format,x); if (!one) o+=','; o+=b; one=false; } }; const auto list=[&](const char* name) { o+=std::string(",\"")+name+"\":["; first=true; };
    const auto end=nation::at(h,h.to); std::unordered_map<std::uint32_t,int> number; std::vector<const nation::detail::Life*> towns; for (const auto& l:h.lives) if (l.ended>from) { number[l.id]=int(towns.size()); towns.push_back(&l); } std::vector<int> parent(towns.size(),-1); for (const auto& k:end.links) if (number.count(k.a) && number.count(k.b)) parent[std::size_t(number[k.b])]=number[k.a];
    list("towns"); for (std::size_t i=0;i<towns.size();++i) { const auto& l=*towns[i]; const auto d=h.sites[std::size_t(l.site)].dir; row({d.x,d.y,d.z,std::round(l.founded),l.ended<nation::kNever ? std::round(l.ended) : 1e9,double(parent[i])}); o+=']'; } o+=']';
    list("hearts"); { std::size_t have=0; for (const auto& l:h.lives) have+=l.founded<=h.since[std::size_t(Era::Whole)] && l.ended>h.since[std::size_t(Era::Whole)]; const auto all=nation::hearts(h,land); for (std::size_t i=have;i<all.size();++i) { row({all[i].x,all[i].y,all[i].z}); o+=']'; } } o+=']';
    const auto last=nation::megacity(h,h.to); list("rings"); for (const auto& r:last.rings) { row({r.since,r.overKm,r.wideKm,r.tilt,r.node,double(r.tethers),double(r.docks),r.turnHours}); o+=']'; } o+=']';
    list("years"); for (double y=from;y<h.to;y+=y<h.since[std::size_t(Era::Ships)] ? 20 : 50) { const auto m=nation::megacity(h,y); const auto w=nation::whole(h,y); row({std::round(y),m.reachKm,w.built,w.sea,m.grown,m.corridors,m.nightWm2,m.clouds,m.veil,m.topM,m.deepM,m.movers,m.shipsPerDay,m.from.ground,m.from.depths,m.from.sky},"%.4g"); o+=']'; } o+=']';
    list("tiers"); for (const auto& t:last.tiers) { row({t.low,t.high,t.share,t.shine}); o+=std::string(",\"")+t.what.ru+"\",\""+t.what.en+"\"]"; } return o+"]}";
}
/// All of it for the page in one: nationTold with "shell" and "tree". Empty: nobody.
inline std::string allTold(const Peopled& p, const Extras& extra={}) {
    auto o=nationTold(p.history,extra); if (o.empty()) return o; const auto put=[&](const char* name, const std::string& v) { if (v.empty()) return; o.pop_back(); o+=std::string(",\"")+name+"\":"+v+"}"; }; if (!p.history.under) put("shell",shellTold(p.history,p.land)); put("tree",craftTold(p.history)); return o;
}
} // namespace genesis::world
