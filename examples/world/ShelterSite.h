#pragma once
// A planet's numbers (the JSON of examples/planet) as the place, the bodies and the crafts that src/Shelter.h and src/Cells.h ask for. No renderer.
#include "Choice.h"
#include "Phenomena.h"
#include "NationLand.h"
#include "Shelter.h"
#include <cmath>
#include <cstdlib>
#include <string>

namespace genesis::world {
struct ShelterSite { bool present=false; aiverse::genesis::kindred::Traits folk; aiverse::genesis::nation::Craftwork work; aiverse::genesis::shelter::Place place; aiverse::genesis::shelter::Body body; double starK=5772; std::uint64_t seed=0; made::B::Input life; double treeM=0, treeApartM=8; bool woody=true; };      // life: what the beasts are made of (Bestiary.h); treeM, treeApartM: height of a grown tree and from trunk to trunk, 0: none
inline ShelterSite shelterSite(const planet::Json& j) {
    namespace g_=aiverse::genesis; ShelterSite o; made::B::Input in; if (!made::read(j,in)) return o; o.starK=in.starK; o.seed=in.seed; o.life=in; o.treeM=j.number("plants.canopy.heightM",0); o.treeApartM=std::max(1.,j.number("plants.canopy.crownM",8)); o.woody=j.word("plants.canopy.stem")!="succulent"; if (in.who.empty()) o.folk=g_::kindred::look(in.planet,in.seed,in.starK,j.number("make.ageGyr",4.6),in.folk || in.small); else { o.life.ageGyr=in.ageGyr=j.number("make.ageGyr",4.57); const auto kin=whoLives(in); if (kin.ashore()) o.folk=kin.traits; } if (!o.folk.present) return o;      /* a visitor named in the numbers meets the people the scene shows them */  o.present=true; const auto& folk=o.folk;
    g_::nation::Ground g; g.gravityG=folk.gravity; g.radius=j.number("radiusKm",6371)*1e3; g.ageGyr=j.number("make.ageGyr",4.6); g.airPa=j.number("pressurePa",101325); g.molar=j.number("air.molarMg",28970)*1e-6; g.oxygenPermille=double(in.planet.env.oxygen_permille); g.warmC=j.number("surfaceC",15); g.rainMm=j.number("rainMm",900); g.cloud=j.number("make.cloud",.5); g.flux=j.number("star.fluxEarth",1); g.dayHours=j.number("dayHours",24); g.red=in.soil.x/std::max(.01,double(in.soil.z)); g.sea=double(in.planet.env.ocean_permille)/1000; g.rock=.15; g.bodyKg=folk.massKg; g.ember=folk.fire; g.carbonPa=g.airPa*double(in.planet.env.carbon_ppm)/1e6; g.water=j.number("make.is.3",1)>0; g.born=j.word("born").empty() ? in.seed : std::strtoull(j.word("born").c_str(),nullptr,10);      // the lot that gave the ground its colour (Surface.h); 0: measured
    if (j.word("plants.ground.habit")=="mat") g.mats=j.number("plants.ground.cover",0); else g.grass=j.number("plants.ground.cover",0); g.trees=j.number("plants.canopy.cover",0);
    // The poles they can have are the stems that grow there (src/Woods.h, src/Poles.h). A trunk is as thick as src/PlantPlan.h makes it for that height and weight.
    g.treeM=j.number("plants.canopy.heightM",0); g.ribs=j.word("plants.canopy.stem")!="woody"; { const double tall=g.treeM; g.footM=j.number("plants.canopy.stemM",g.ribs ? .11*tall : std::max(.012*tall,.45*std::pow(tall/24,1.5)*std::sqrt(g.gravityG)*(j.word("plants.canopy.habit")=="columnar" ? .45 : 1))); }
    // What the wood is, where somebody has let the plants of the planet come out of selection (src/Verdure.h, Lumber.h); else it is that of the Earth.
    g.woodDense=j.number("plants.canopy.wood.denseKgM3",0); g.woodStiffPa=j.number("plants.canopy.wood.stiffPa",1.078e10*g.woodDense/550); g.woodStrongPa=j.number("plants.canopy.wood.strongPa",4.90e7*g.woodDense/550); g.woodHollow=j.number("plants.canopy.wood.hollow",0);
    o.work=g_::nation::craftwork(g); o.place=g_::shelter::place(o.work.ground,j.number("tiltDeg",23),365.25*std::pow(j.number("make.env.12",1000)/1000,1.5)); o.body=g_::shelter::body(folk); return o;
}
/// The same out of the text of the numbers, kept for whoever asks for the last planet again: a worker is asked for the name, the houses and the late buildings of one people in a row, and where beasts have to be bred first it takes a second each time.
inline const ShelterSite& shelterSite(const std::string& numbers) { static std::string of; static ShelterSite kept; if (of!=numbers) { of.clear(); kept=shelterSite(planet::Json(numbers)); of=numbers; } return kept; }
/// The same planet and people for the story of src/Choice.h. No other bodies: they matter only to those who have left.
inline aiverse::genesis::choice::Home shelterHome(const ShelterSite& s) {
    aiverse::genesis::choice::Home h; h.ground=s.work.ground; h.sun=aiverse::genesis::starswarm::sunOf(s.starK,1,1); h.land=std::clamp(1-h.ground.sea,.05,1.); h.folk=aiverse::genesis::choice::folkOf(s.folk,h.ground.rainMm); aiverse::genesis::choice::ores(h,s.seed); return aiverse::genesis::phenomena::with(h,s.seed);
}
} // namespace genesis::world
