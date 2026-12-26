#pragma once
// GENESIS, pasture: the planet of Descent.h with the plants that came out of selection on it (Verdure.h, Fodder.h) in place of the woods and meadows that Descent.h sets by hand. Numbers only.
//
//   verdure::Verdure plants(verdure::world(planet),seed); plants.run(600000);                  // a minute and a half
//   descent::Descent d(descent::pasture(planet.env,plants.world,verdure::fodder_of(plants)),seed); d.until(540);
//
// Water and its edge stay as they are in Descent.h: Verdure.h knows one depth of the sea and no plankton. Seeds have no hardness yet and stores in the ground are no food yet: Descent.h has none to give them to.
#include "Descent.h"
#include "Verdure.h"
#include <algorithm>
#include <vector>

namespace aiverse::genesis::descent {
/// GIVEN(cropped): of what grows in a year, half of the leaves and eight tenths of seeds and fruit can be eaten and it still comes back; of all the rest that falls an eighth of the growth is there for those who live on dead matter, a fiftieth is slime and moss; by the eaters themselves (verdure::Place::eaters).
inline constexpr double kCropLeaf=.5, kCropSeed=.8, kCropDead=.12, kCropSlime=.02;

inline World pasture(const bodyplan::Environment& e, const verdure::World& w, const std::vector<fodder::Belt>& belts, double ageGyr=4.5, int apart=0) {
    World o=world(e,ageGyr,apart); std::erase_if(o.places,[](const Place& p) { return p.realm==Realm::ground || p.realm==Realm::crowns; }); const int many=apart>0 ? apart : lands(double(e.ocean_permille)/1000); const double mean=double(e.temperature_C), year=3.156e7; double of=0; for (const auto& b:belts) if (b.ground==0) of+=b.share; const double whole=of>0 ? (1-double(e.ocean_permille)/1000)/of : 0;      // both cut the same land, not all of it alike
    for (std::size_t i=0;i<belts.size() && i<w.places.size();++i) { const auto& b=belts[i]; const auto& p=w.places[i]; if (b.ground!=0 || b.share<=0) continue;
        double leaf=0, seed=0, fruit=0; for (const auto& r:b.at) { leaf+=r.leafYear; seed+=r.seedYear; fruit+=r.fruitYear; } const double grown=(leaf+seed+fruit+b.woodYear)*fodder::kLeafJ/year, wood=b.forest>.02 ? std::min(1.,b.forest) : 0;
        const auto leaves_=[&](int r) { return b.at[std::size_t(r)].leafYear*fodder::kLeafJ/year*kCropLeaf; }; const auto seeds_=[&](int r) { return (b.at[std::size_t(r)].seedYear*fodder::kSeedJ+b.at[std::size_t(r)].fruitYear*fodder::kFruitJ)/year*kCropSeed; };
        const int belt=p.C>mean+2.5 ? 0 : p.C>mean-12.5 ? 1 : 2; const double dry=std::clamp(1-p.rain/1500,0.,1.);
        const auto put=[&](Realm r, const char* n, double part, double light, double dryness, double tall, std::array<double,foods> gives) { const double share=b.share*part*whole; if (share<=.001) return; for (int l=1;l<=many;++l) { Place q{r,n,share/many,p.C,light,0,dryness,tall,0,gives,belt,l}; q.day=e.locked ? 0 : p.day*(wood>0 && part==wood ? .5 : 1); q.year=p.swing; if (r==Realm::crowns) { q.boughM=b.boughM; q.footM=b.boughFootM; q.boughPa=b.trunkStrongPa; q.out=std::max(.2,std::max(b.crownM/2,b.boughM)); } o.places.push_back(q); } };
        // What hangs above four metres hangs in the wood; a quarter of the seeds up there come down.
        if (wood>0) { const double high=1/wood; put(Realm::ground,"woods",wood,o.light*.05,dry*.5,b.tallM,{0,grown*kCropSlime,grown*kCropDead,leaves_(0)+leaves_(1),leaves_(2),seeds_(0)+seeds_(1)+seeds_(2)+.25*seeds_(3)*high,0});
            put(Realm::crowns,"crowns",wood,o.light*.5,dry*.7,b.tallM,{0,grown*kCropSlime*.5,0,0,leaves_(3)*high,.75*seeds_(3)*high,0}); }
        put(Realm::ground,"open land",1-wood,o.light,dry,std::max(.05,wood>0 ? std::min(b.tallM,4.) : b.tallM),{0,grown*kCropSlime,grown*kCropDead,leaves_(0)+leaves_(1),leaves_(2)+(wood>0 ? 0 : leaves_(3)),seeds_(0)+seeds_(1)+seeds_(2)+(wood>0 ? 0 : seeds_(3)),0}); }
    return o; }
} // namespace aiverse::genesis::descent
