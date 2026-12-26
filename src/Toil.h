#pragma once
// GENESIS, what a year of a people is spent on, and so what its hands come to know.
//
//   const auto t=toil::year({ground,foodW,hand,tended,urban});      // share of all their working time that goes into each thing one can grow better at
//
// Nobody hands a people its skills. Weigh.h only has six measures: how hot, how true, how much a plant gives, how strong a thread, how many steps of reckoning, how long alone in the void.
// How far a people comes on each of them follows from what its days are full of. Whoever lives where it is cold spins and burns more; under water nobody burns anything, and in the warm hardly
// anybody spins; who lives by herds and fields picks seed and beasts all year; a town that is fed by others has to count. Hours are counted from joules, the same as in Devise.h.
// No engine, no files, no chance.
#include "Weigh.h"
#include <algorithm>
#include <array>

namespace aiverse::genesis::toil {
using weigh::Skill; using weigh::kSkills;
using Shares=std::array<double,kSkills>;
/// hand: what one does in a year against bare hands; tended: share of what they eat that is sown or herded; urban: share of them that others feed.
struct Days { const nation::Ground& ground; double foodW=110, hand=1, tended=0, urban=0; };

inline constexpr double kHours=3000;      // of work in a year, as in Devise.h
/// Hours a year of bare hands for one of them.
/// Fuel: food and water for a day are brought to the boil over an open fire that wastes nine tenths of it, and a hut in the cold loses fifteen watts a kelvin a head, with a hearth that wastes two thirds. Wood gives 15 MJ a kilogram; six are cut and carried home in an hour where it stands thick.
// GIVEN(hearth): those five numbers.
inline double burning(const Days& d) { const auto& g=d.ground; if (!g.lights || !g.tame || g.fuel<=.1) return 0; const double watts=200*d.foodW/110+15*3*std::max(16-g.homeC,0.); return watts*3.156e7/1.5e7/(6*std::min(g.fuel,1.)); }
/// Thread: a kilogram takes eleven hundred hours to twist by hand (Devise.h). Cords and nets for everybody, cloth as far as a bare body is colder than it likes; water leaves no air in a cloth, so nobody is warmed by one there.
// GIVEN(cloth): fifty grams of cord a year, a quarter of a kilogram of cloth more on the Earth.
inline double twisting(const Days& d) { const auto& g=d.ground; return 1100*(.05+(g.under ? 0 : .25*std::clamp((29-g.homeC)/14,0.,2.))); }
/// Shaping and piercing: four hundred grams of what is hard and one hole a year, at the watts of a body and what of them reaches the edge (kWant of Devise.h).
inline double shaping(const Days&) { return (1e6*.4/(75*.05)+1e5/(75*.03))/3600; }

/// First comes food; what is left goes into the three crafts in the proportion in which their needs ask for it, less of each where the year is too short, more of each where others or a force have taken work off them: that is what they buy with it.
inline Shares year(const Days& d) {
    Shares o{}; const double heat=burning(d)/kHours, thread=twisting(d)/kHours, fine=shaping(d)/kHours, all=heat+thread+fine, food=.9/std::max(d.hand,.9), left=1-food, part=left/std::max(all,1e-9); const auto at=[&](Skill s) -> double& { return o[std::size_t(s)]; };
    at(Skill::Heat)=heat*part; at(Skill::Spin)=thread*part; at(Skill::Fine)=fine*part; at(Skill::Living)=food*d.tended;
    at(Skill::Reckon)=d.urban/300;      // clerks, as in Lore.h: ten hours a year for each who eats from a common store
    return o;
}
} // namespace aiverse::genesis::toil
