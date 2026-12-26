#pragma once
// GENESIS, whose world it is. Two people who look at the same planet do not meet the same people there: the planet, its air, sea and beasts are one for all, and
// whoever thinks on it, their history, houses and towns are each visitor's own. The same visitor finds the same ones at every visit.
//
// who: a word the page made up once for this visitor and keeps (examples/site/own.js); it says nothing of them. Empty: nobody in particular, the seed of the planet itself.
#include <cstdint>
#include <string>
#include <string_view>

namespace aiverse::genesis::own {

/// What is reckoned of it; each has its own throw of the dice, so that a change in one leaves the others as they are.
enum class Of : std::uint64_t { people, history, houses, towns, goods, sounds };

/// The visitor every test and every comparison speaks of.
inline constexpr std::string_view kTest="test";
/// The number of the rules: raise it whenever the same planet and visitor would come out otherwise, so that what a page has kept is reckoned anew.
<<<<<<< HEAD
inline constexpr int kRules=11;
||||||| merged common ancestors
inline constexpr int kRules=9;
=======
inline constexpr int kRules=10;
>>>>>>> 63edd7c5066a34c3c71fef1008ea43e09f8a7327

inline std::uint64_t seed(std::uint64_t planet, std::string_view who, Of what=Of::people) {
    if (who.empty() && what==Of::people) return planet;
    const auto stir=[](std::uint64_t z) { z+=0x9e3779b97f4a7c15ull; z=(z^z>>30)*0xbf58476d1ce4e5b9ull; z=(z^z>>27)*0x94d049bb133111ebull; return z^z>>31; };
    std::uint64_t h=0xcbf29ce484222325ull; for (const char c:who) h=(h^std::uint8_t(c))*0x100000001b3ull;
    return stir(stir(planet^stir(h))+std::uint64_t(what));
}

/// Under what name a page keeps what was reckoned: planet, visitor, rules.
inline std::string key(std::uint64_t planet, std::string_view who) { return std::to_string(planet)+"."+std::string(who)+"."+std::to_string(kRules); }

} // namespace aiverse::genesis::own
