#pragma once
// Whose houses they are: the thinking people of a planet as one visitor meets it (src/Own.h), its weight, height, limbs and wings out of src/Upright.h or src/Minds.h,
// put into the numbers a settlement is reckoned with. Nobody is told to fly: wings are what the planet and its beasts lead to.
#include "DwellSite.h"
#include "Minds.h"
#include "Own.h"

namespace genesis::world {
struct DwellBody { bool present=false, like=false, sea=false; double kg=66, heightM=1.7; aiverse::genesis::grove::Mover mover; aiverse::genesis::minds::Shape mind; aiverse::genesis::upright::Shape form; };      // like: built as we are; sea: lives on the sea floor, where no wood grows
/// who: the visitor; one in three meets a people built as we are, the others one that is not.
inline DwellBody dwellWho(const ShelterSite& s, std::string_view who) {
    using namespace aiverse::genesis; DwellBody o; const auto& in=s.life; const auto seed=own::seed(in.seed,who); creature::Dice d(seed^0x71d5ull); o.like=d.luck(.36); o.form=upright::look(in.planet,seed,in.starK,in.ageGyr,in.airKg); auto place=s.place; auto body=s.body;
    
    auto own=in; own.who=who; if (!who.empty()) own.upright=own.strange=true; if (const auto t=bestiary::risen(own);t.present) {      // one in five are what the beasts of the planet lead to on two legs, as in Kinfolk.h; before the other throws
        o.like=true; auto& u=o.form={}; u.present=true; u.seed=t.seed; u.massKg=o.kg=t.massKg; u.heightM=o.heightM=t.heightM; u.girth=t.girth; u.life.climb=t.forebear=="climber" ? 1 : 0; body.kg=o.kg; body.heightM=o.heightM; o.mover=grove::ofUpright(u,body,place); o.present=true; return o; }
    if (!o.like) { auto wild=in; wild.upright=wild.strange=false; o.mind=minds::look(in.planet,seed,in.starK,in.ageGyr,in.airKg,bestiary::forebears(made::kinds(wild)),in.world);      /* the beasts and the light the scene has them from (NationLand.h, whoLives) */  if (!o.mind.present) return o; o.kg=o.mind.massKg/std::max(1,o.mind.swarm); o.heightM=o.mind.heightM; o.sea=o.mind.home==minds::Home::seabed; body.kg=o.kg; body.heightM=o.heightM; o.mover=grove::ofMinds(o.mind,body,place); o.present=true; return o; }
    if (!o.form.present) return o; o.kg=o.form.massKg; o.heightM=o.form.heightM; body.kg=o.kg; body.heightM=o.heightM; o.mover=grove::ofUpright(o.form,body,place); o.present=true; return o; }
} // namespace genesis::world
