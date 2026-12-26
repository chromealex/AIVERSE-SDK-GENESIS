#pragma once
// The plants that a planet has chosen (src/Verdure.h) as a wood of Wood.h, in place of the kinds the herbarium invents. No renderer.
//
//   globe.json   plants.sown       who lives there: for each kind, up to a semicolon, its place (verdure::World::places), m2 of its green on a m2, grown ones on a m2, its genes. Written by sowing()
//
// To choose them takes minutes, so it is done beforehand or behind the page (Sowing.cpp); all else, height, crown, leaf and colour, follows from the genes here. Whoever
// has no such lines keeps the plants of Herbarium.h.
#include "../../src/Herbarium.h"
#include "../../src/Shoot.h"
#include "Json.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <sstream>
#include <string>
#include <vector>

namespace genesis::planet {
namespace green=aiverse::genesis::verdure;
namespace shoot=aiverse::genesis::shoot;
/// Kinds of a planet that are drawn at most: as many as of the herbarium.
inline constexpr int kSown=16;

/// Who is seen: of every land the foremost by the green they bear, land after land, till there are enough. The sea has a scene of its own.
inline std::string sowing(const green::Verdure& v, int most=kSown) {
    std::vector<std::vector<const green::Kin*>> of(v.world.places.size()); for (const auto& k:v.living) if (v.world.places[std::size_t(k.place)].ground!=green::Ground::sea && k.green>=.05 && k.grownM2>0) of[std::size_t(k.place)].push_back(&k);
    for (auto& l:of) std::sort(l.begin(),l.end(),[](auto* a, auto* b) { return a->green!=b->green ? a->green>b->green : a->number<b->number; });
    std::vector<const green::Kin*> all; for (std::size_t n=0;n<std::size_t(kSown);++n) for (const auto& l:of) if (n<l.size() && int(all.size())<most) { const auto* k=l[n]; if (std::none_of(all.begin(),all.end(),[&](auto* o) { return o->genome==k->genome; })) all.push_back(k); }
    std::string s; char line[80]; for (const auto* k:all) { std::snprintf(line,sizeof line,"%d %.4g %.4g ",k->place,k->green,k->grownM2); s+=line+aiverse::genesis::sprout::text(k->genome)+";"; } return s;
}

/// One of them: what the wood has to know, and what its body is grown from.
struct Sown { aiverse::genesis::herbarium::Species as; green::Trait trait; shoot::Tint tint; std::uint64_t seed=1; double green=0, grown=0;
    aiverse::genesis::flora::Model model(int size, int variants) const { return shoot::Body(trait,tint,seed).model(size,variants); } };

/// They, for a planet with its star's light, in the order of their lines.
inline std::vector<Sown> sown(const aiverse::genesis::biome::Planet& p, const std::string& lines) {
    namespace g_=aiverse::genesis; std::vector<Sown> all; if (lines.empty()) return all; const auto w=green::world(p); const auto lands=g_::herbarium::detail::lands(p); std::istringstream in(lines); std::string line; int number=0;
    const auto tint=shoot::tint(g_::plantplan::light(g_::plantplan::Leaf::broad,g_::plantplan::Layer::canopy,p.env));
    while (std::getline(in,line,';')) {
        std::istringstream l(line); int place=-1; std::string genes; g_::sprout::Genome g; Sown s; if (!(l>>place>>s.green>>s.grown>>genes) || place<0 || place>=int(w.places.size()) || !g_::sprout::read(genes,g)) continue; const auto& at=w.places[std::size_t(place)]; if (at.land<0 || at.land>=int(lands.size())) continue;
        s.trait=green::judge(w,at,g); s.tint=tint; std::uint64_t h=1469598103934665603ull; for (const char c:genes) { h^=std::uint8_t(c); h*=1099511628211ull; } s.seed=h;
        const auto [high,wide]=shoot::Body(s.trait,tint,s.seed).extent(); auto& o=s.as; o.genome=shoot::words(s.trait,tint,s.seed); o.tallM=high; o.wideM=wide; o.land=at.land; o.kin=number++;
        // Of the grown ones on its land, by how much there is of that land: the wood knows one row of places for all who bear the same warmth.
        o.share=s.grown*at.share; o.storey=at.ground==green::Ground::shore ? g_::herbarium::Storey::shore : g_::herbarium::Storey::roof; o.bush=s.trait.plan.stem.length<.3*high;
        g_::herbarium::reaches(lands,o); o.open=0;
        o.name="Росток "+std::to_string(o.kin+1); o.line="Выведен отбором этой планеты: гены, свет, вода, тяжесть и соседи, без образца с Земли."; all.push_back(std::move(s)); }
    return all;
}
} // namespace genesis::planet
