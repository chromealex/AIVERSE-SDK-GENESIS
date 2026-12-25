#pragma once
// Whose houses they are: the thinking people of a planet as one visitor meets it (src/Own.h), its weight, height, limbs and wings out of src/Upright.h or src/Minds.h,
// put into the numbers a settlement is reckoned with. Nobody is told to fly: wings are what the planet and its beasts lead to.
#include "DwellSite.h"
#include "Minds.h"
#include "Own.h"

namespace genesis::world {
struct DwellBody { bool present=false, like=false, sea=false; double kg=66, heightM=1.7; aiverse::genesis::grove::Mover mover; aiverse::genesis::minds::Shape mind; aiverse::genesis::upright::Shape form; };      // like: built as we are; sea: lives on the sea floor, where no wood grows
/// What the beasts of the planet say of the build of its thinkers: as bestiary::forebears() where src/Bestiary.h has it.
inline std::vector<aiverse::genesis::minds::Forebear> dwellForebears(const std::vector<aiverse::genesis::bestiary::Species>& all) {
    using namespace aiverse::genesis; using K=minds::Forebear; using P=creature::Plan; std::vector<K> o; for (const auto& s:all) { const auto& g=s.genome; if (s.kin!=bestiary::Kin::none || s.way==bestiary::Way::folk || s.way==bestiary::Way::home) continue; K k; k.kind=g.plan==P::radial ? K::radial : g.plan==P::serpent ? K::serpent : g.plan==P::flyer ? K::flyer : g.plan==P::floater ? K::floater : K::walker; k.legs=g.legs; k.eyes=g.eyes; k.hard=g.cover==creature::Cover::chitin; k.shield=g.shield>0; k.stalk=g.stalk>0; o.push_back(k); } return o; }
/// who: the visitor; one in three meets a people built as we are, the others one that is not.
inline DwellBody dwellWho(const ShelterSite& s, std::string_view who) {
    using namespace aiverse::genesis; DwellBody o; const auto& in=s.life; const auto seed=own::seed(in.seed,who); creature::Dice d(seed^0x71d5ull); o.like=d.luck(.36); o.form=upright::look(in.planet,seed,in.starK,in.ageGyr,in.airKg); auto place=s.place; auto body=s.body;
    if (!o.like) { o.mind=minds::look(in.planet,seed,in.starK,in.ageGyr,in.airKg,dwellForebears(bestiary::make(in))); if (!o.mind.present) return o; o.kg=o.mind.massKg/std::max(1,o.mind.swarm); o.heightM=o.mind.heightM; o.sea=o.mind.home==minds::Home::seabed; body.kg=o.kg; body.heightM=o.heightM; o.mover=grove::ofMinds(o.mind,body,place); o.present=true; return o; }
    if (!o.form.present) return o; o.kg=o.form.massKg; o.heightM=o.form.heightM; body.kg=o.kg; body.heightM=o.heightM; o.mover=grove::ofUpright(o.form,body,place); o.present=true; return o; }
} // namespace genesis::world
