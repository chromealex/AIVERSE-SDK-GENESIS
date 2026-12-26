#pragma once
// What src/Fabric.h finds on a planet, put on the forms of AbodeForm.h, AbodeKinds.h and AbodeHomes.h (docs/building-stuffs.md). No renderer.
//   land.place=place(numbers, stock, far, ...); land.known=true;      the numbers of worlds.json and systems.json
//   const Style s=clad(style(land,folk,material,era),land,folk);      its fabric, and paints of what is found there
//   dress(form,s,way)                                                 a form keeps its shape; its walls, trims and cords become what they are made of
#include "../planet/Json.h"
#include "../../src/Building.h"
#include "AbodeNation.h"
#include "AbodeForm.h"
#include "Matter.h"

namespace genesis::world::abode {
namespace fabric=aiverse::genesis::fabric;

/// The ground, the plants and the air of a planet as a builder meets them. Heat and cold of the place itself, not of the planet.
inline fabric::Place place(const planet::Json& j, const fabric::Stock& here, const fabric::Stock& far, double warm, double cold, std::uint64_t site) {
    fabric::Place p; namespace M=aiverse::genesis::mineral; const auto env=[&](int i) { return M::I(std::llround(j.number("make.env."+std::to_string(i)))); }; const auto colour=[&](const std::string& at, fabric::Rgb& o) { if (j.has(at+".2")) for (int i=0;i<3;++i) o[std::size_t(i)]=j.number(at+"."+std::to_string(i)); };
    const bool plants=j.has("plants.ground.leafColor.0") || j.has("plants.canopy.leafColor.0"); M::Input in; in.pressurePa=env(1); in.oxygenPermille=env(2); in.temperatureC=env(3); in.oceanPermille=env(6); in.rainMm=env(7); in.carbonPpm=env(8); in.ageMyr=M::I(j.number("make.ageGyr",4.6)*1000); in.waterMilliOceans=M::I(j.number("make.oceans",1)*1000); in.liquidWater=in.rainMm>0; in.frozenWater=j.word("ground.kind")=="ice"; in.plants=plants; in.magma=j.word("ground.kind")=="lava";
    const auto g=M::ground(in); p.soilMix=g.soil; p.rockMix=g.rock; colour("ground.soil",p.soil); colour("ground.rock",p.rock); colour("ground.sand",p.sand); p.trees=j.has("plants.canopy.leafColor.0") && j.word("plants.canopy.stem")=="woody"; p.mats=!p.trees && plants; p.grass=plants && j.word("plants.ground.habit")!="mat" && in.rainMm>200; colour(p.trees ? "plants.canopy.leafColor" : "plants.ground.leafColor",p.leaf); if (p.trees) colour("plants.canopy.stemColor",p.bark);
    p.here=here; p.far=far; p.sea=in.oceanPermille>0 && in.rainMm>0; p.lifeless=!plants && j.word("stage")!="animals"; p.gravity=j.number("gravityG",1); p.warm=warm; p.cold=cold; p.rain=j.number("rainMm",800); p.oxygenPa=double(in.pressurePa)*double(in.oxygenPermille)/1000; p.light=double(env(4))/1000; p.airKgM3=j.number("pressurePa",double(in.pressurePa))*j.number("air.molarMg",28970)*1e-6/(8.314*std::max((warm+cold)/2+273.15,60.)); p.planet=std::strtoull(std::string(j.word("seed")).c_str(),nullptr,10); if (!p.planet) p.planet=std::uint64_t(j.number("seed",1)); p.site=site; return p;
}
/// The same for a town of a nation: what lies around it, and what its other towns have, for that comes by road and by ship.
inline fabric::Place place(const planet::Json& j, const nation::History& h, std::size_t life, double year) {
    const auto stock=[&](const auto& q) { const auto& k=h.sites[std::size_t(q.site)].stock; return fabric::Stock{k.wood,k.stone,k.clay,k.ore,k.fuel,k.ice}; }; const auto& own=h.lives[life]; const auto here=stock(own); auto far=here; for (const auto& q:h.lives) if (q.founded<=year) { const auto k=stock(q); far={std::max(far.wood,k.wood),std::max(far.stone,k.stone),std::max(far.clay,k.clay),std::max(far.ore,k.ore),std::max(far.fuel,k.fuel),std::max(far.ice,k.ice)}; }
    const double t=h.sites[std::size_t(own.site)].warm; return place(j,here,far,t+8,t-10,own.id);
}
/// What the hands of that people can do in every age: heats and stuffs from Craftwork.h, metals from what lies there, how deep and how thin.
inline void hands(Land& l, const nation::History& h) {
    using aiverse::genesis::metals::Metal; const auto& all=h.work.metal; for (int e=0;e<10;++e) {
        const auto age=nation::Era(e); const double hot=nation::means(h.work,age).smeltK; const auto have=[&](Metal m) { return all[std::size_t(m)].lies && hot>=aiverse::genesis::metals::kKnown[std::size_t(m)].heatK; }; auto& c=l.can[e];
        c.told=true; c.heat=hot>=1200; c.melt=h.work.has("cast",age) || hot>=1600; c.glass=h.work.has("glass",age); c.film=h.work.has("film",age); c.carbon=h.work.has("carbon",age); c.alight=h.work.has("alight",age); c.copper=e>=2 && have(Metal::Copper); c.tin=e>=2 && have(Metal::Tin); c.cobalt=e>=3 && have(Metal::Cobalt); c.manganese=all[std::size_t(Metal::Manganese)].lies;
        c.frame=aiverse::genesis::metals::frame(all,hot,e>=4); c.metal=c.frame!=Metal::count; if (c.metal) c.price=all[std::size_t(c.frame)].work; }
}
/// A style in the stuffs of its place. Unknown ground: as it was.
inline Style clad(Style s, const Land& l, const Folk& f) {
    if (!l.known) return s; fabric::People who; who.way=fabric::Way(int(manner(l,f))); who.age=int(s.era); who.can=l.can[std::size_t(who.age)]; who.fire=f.fire; who.taste=f.seed; who.tallM=f.tall; s.fabric=fabric::weave(l.place,who); s.known=true; const auto& a=s.fabric; s.paint=a.paintColour; s.second=a.secondColour; s.walls=a.wall.colour; s.roofs=a.roof.colour; s.timber=a.frame.colour; s.thick=std::max(s.thick*.6,a.wall.thickM*s.unit); return s;
}
/// The number a mesh carries for a stuff; what this file does not know stays as the form made it.
inline Stuff worn(const fabric::Stuff& s, Stuff as) {
    using K=fabric::Kind; using W=Matter::What; const auto n=[](int what) { return Stuff(kFound+what-W::kCob); }; static constexpr int looks[]{0,0,1,2,3,0,3,2,3}; const int r=looks[std::min(int(s.rock),8)]; switch (s.kind) {      // four pictures of rock: slate is dark as basalt, marble and salt are pale as limestone, tuff is rough as sandstone
        case K::Cob: return n(W::kCob); case K::Rammed: return n(W::kCast); case K::Reed: return n(W::kThatch); case K::Bone: return kShell; case K::Gypsum: case K::Bitumen: return n(W::kPlaster); case K::Reinforced: case K::Sulfur: case K::Foam: return n(W::kConcrete); case K::Plastic: return n(W::kGrown); case K::Adobe: case K::Ceramic: case K::Fired: return n(W::kBrick); case K::Rubble: return n(W::kRubble+r); case K::Ashlar: return n(W::kAshlar+r); case K::Hewn: return n(W::kHewn+r); case K::Cast: return n(W::kCast); case K::Thatch: return n(W::kThatch); case K::Felt: return n(W::kFelt); case K::Turf: return n(W::kTurf); case K::Plaster: return n(W::kPlaster); case K::Concrete: return n(W::kConcrete); case K::Metal: return n(W::kMetal); case K::Grown: return n(W::kGrown); case K::Thread: case K::Carbon: return n(W::kThread); case K::Hide: return n(W::kHide);
        case K::Glaze: return kGlaze; case K::Living: return kRind; case K::Lime: return kCoral; case K::Ice: return kIce; case K::Woven: return kWeave; case K::Timber: return n(W::kFrame); default: return as; }
}
inline constexpr int kHoled=128;      // added to the number of a wall in the shader: one lives behind it, so it has the openings of kPores
/// Every point keeps its place and colour (hues() has given it that of the fabric); only what it is made of changes. The bank at its foot stays ground.
inline void dress(Form& f, const Style& s, Manner way) {
    if (!s.known) return; const auto& a=s.fabric; const Stuff wall=worn(a.wall,kClay), trim=worn(a.trim,kGlaze), own=way==Manner::Mound ? kClay : way==Manner::Needle ? kShell : way==Manner::Frozen ? kIce : way==Manner::Carved ? kHewn : way==Manner::Reef ? kCoral : way==Manner::Grown ? kRind : kStuffs;
    std::array<std::uint8_t,256> to{}; for (int i=0;i<256;++i) to[std::size_t(i)]=std::uint8_t(i); to[kGlaze]=trim; if (own!=kStuffs) to[own]=wall; to[kClay]=wall; if (way==Manner::Canopy) { const Stuff light=worn(a.woven,kWeave); to[kPores]=std::uint8_t(light>=kFound ? kHoled+light : kPores); }      // what hangs in a tree is woven, however good the stone is
    else if (wall>=kFound) to[kPores]=std::uint8_t(kHoled+wall); for (Mesh* m:{&f.near,&f.far,&f.remote,&f.middle}) for (auto& p:m->points) p.n[3]=to[p.n[3]];
}
/// For assemble() of AbodeParts.h: every part in its own stuff. A part tells it as part(kind,rock).
inline constexpr int part(fabric::Kind k, fabric::Rock r=fabric::Rock::None) { return int(k)+64*int(r); }
inline auto parts(const Land& l, const Style& s) {
    return [l,s](const building::Part& p, Colour& c, Stuff& k) { const int kind=p.fabric%64; if (p.fabric<0 || !s.known || kind>=int(fabric::Kind::count)) return false; fabric::People who; who.age=int(s.era); who.can=l.can[std::size_t(who.age)]; const auto q=fabric::stuff(l.place,who,fabric::Kind(kind),fabric::Rock(std::min(p.fabric/64,int(fabric::Rock::count)-1))); k=worn(q,k); c=tone(q.colour,1-q.rough); return true; };
}
} // namespace genesis::world::abode
