#pragma once
// GENESIS, the ways of building there are so far, as Ways.h asks for them. A new one is one function here or in a file of its own; nothing else has to know of it.
#include "Bred.h"
#include "Hollows.h"
#include "Shells.h"
#include "Ways.h"

namespace aiverse::genesis::ways {
/// Lumps, rooms and slopes of matter in cells (Cells.h).
inline Way lumps(int houses=2, int trials=1500) { return [=](const Site& s, std::uint64_t seed) { std::vector<Built> o; for (int i=0;i<houses;++i) { cells::Home h(s,cells::ground(s),seed+std::uint64_t(i),trials,100,2); while (!h.step(1000)) {} const auto& k=h.kept(); if (k.verdict.net>0) o.push_back({"lumps",cells::mass(h.site(),k.block,std::uint32_t(seed)+std::uint32_t(i)),{}}); } return o; }; }
/// Rooms and storeys out of squares (Rooms.h).
inline Way squares(int people, const cells::Hands& hands, int houses=2) { return [=](const Site& from, std::uint64_t seed) { std::vector<Built> o; const auto s=rooms::site(from,people,&hands); for (int i=0;i<houses;++i) { const auto k=rooms::live(s,seed+std::uint64_t(i)); if (k.sum.net>0) o.push_back({"squares",rooms::mass(s,k.plan,std::uint32_t(seed)+std::uint32_t(i),0,true),{}}); } return o; }; }
/// Hollows of any outline, pressed against one another (Hollows.h).
inline Way outlines(hollows::Who who, hollows::Life life, int houses=4, int trials=8000) { return [=](const Site& from, std::uint64_t seed) { std::vector<Built> o; const auto place=hollows::site(from,who,life); for (int i=0;i<houses;++i) { auto s=place; const auto k=hollows::firm(s,hollows::live(s,seed+std::uint64_t(i),trials),seed+std::uint64_t(i),trials); if (!k.plan.all.empty() && k.sum.net>0) o.push_back({"outlines",hollows::mass(s,k.plan,std::uint32_t(seed)+std::uint32_t(i)),{}}); } return o; }; }
/// Walls that grow, freeze, settle or are spun (Bred.h): a house of each way the planet and its people allow, none where none is.
inline Way bred(const bred::Nature& nature, int tries=260) { return [=](const Site& s, std::uint64_t seed) { return genesis::bred::grown(s,nature,seed,tries); }; }
/// Houses of one skin, where a wall goes over into what covers it (Shells.h).
inline Way skins(int houses=6, int trials=4000) { return [=](const Site& from, std::uint64_t seed) { std::vector<Built> o; for (auto& a:shells::offers(from,seed,trials,std::size_t(houses))) o.push_back({a.way,std::move(a.mass),std::move(a.more)}); return o; }; }
/// The same where walls may also grow, freeze or be spun.
inline Way skins(const bred::Nature& nature, int houses=6, int trials=4000) { return [=](const Site& from, std::uint64_t seed) { std::vector<Built> o; for (auto& a:shells::offers(from,nature,seed,trials,std::size_t(houses))) o.push_back({a.way,std::move(a.mass),std::move(a.more)}); return o; }; }
} // namespace aiverse::genesis::ways
