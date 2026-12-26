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
#include <map>
#include <sstream>
#include <string>
#include <utility>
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
struct Sown { aiverse::genesis::herbarium::Species as; green::Trait trait; shoot::Tint tint; std::uint64_t seed=1; int place=0; double green=0, grown=0, area=0, radius=0; int many=1;      // area: share of the planet that is such a place; many: so many of them share one place of the wood, `radius` metres around it
   
    aiverse::genesis::flora::Model model(int size, int variants) const { return shoot::Body(trait,tint,seed).model(size,variants,many,radius); } };

/// How high the green stands: a metre of height counts by all that hangs there.
inline double roofOf(const std::vector<Sown>& all) { double sum=0, high=0; for (const auto& s:all) { const double m=s.green*s.area*s.as.tallM; sum+=m; high+=m*s.as.tallM; } return sum>0 ? high/sum : 0; }
/// They, for a planet with its star's light, in the order of their lines.
inline std::vector<Sown> sown(const aiverse::genesis::biome::Planet& p, const std::string& lines) {
    namespace g_=aiverse::genesis; std::vector<Sown> all; if (lines.empty()) return all; const auto w=green::world(p); const auto lands=g_::herbarium::detail::lands(p); std::istringstream in(lines); std::string line; int number=0;
    const auto tint=shoot::tint(g_::plantplan::light(g_::plantplan::Leaf::broad,g_::plantplan::Layer::canopy,p.env));
    while (std::getline(in,line,';')) {
        std::istringstream l(line); int place=-1; std::string genes; g_::sprout::Genome g; Sown s; if (!(l>>place>>s.green>>s.grown>>genes) || place<0 || place>=int(w.places.size()) || !g_::sprout::read(genes,g)) continue; const auto& at=w.places[std::size_t(place)]; if (at.land<0 || at.land>=int(lands.size())) continue;
        s.place=place; s.area=at.share; s.trait=green::judge(w,at,g); s.tint=tint; std::uint64_t h=1469598103934665603ull; for (const char c:genes) { h^=std::uint8_t(c); h*=1099511628211ull; } s.seed=h;
        const auto [high,wide]=shoot::Body(s.trait,tint,s.seed).extent(); auto& o=s.as; o.genome=shoot::words(s.trait,tint,s.seed); o.tallM=high; o.wideM=wide; o.land=at.land; o.kin=number++;
        o.bush=s.trait.plan.stem.length<.3*high;
        g_::herbarium::reaches(lands,o); o.open=0;
        o.name="Росток "+std::to_string(o.kin+1); o.line="Выведен отбором этой планеты: гены, свет, вода, тяжесть и соседи, без образца с Земли."; all.push_back(std::move(s)); }
    // What stands under a third of the roof lives under it or between. Every land gives each storey as much as there is of that land, and of the kinds of one storey each has its part by how many of it stand there: a wood does not know wet from dry
    // where it is equally warm, and thick low growth would crowd the trees of the next land out.
    using S=g_::herbarium::Storey; const double roof=roofOf(all); std::map<std::pair<int,int>,double> stems; for (auto& s:all) { s.as.storey=s.as.tallM>=.33*roof ? S::roof : s.as.tallM>=.1*roof ? S::shrub : S::floor; }
    // The scene has fewer places than such growth has stems: one to two metres of roof at the closest, one to three and a half between. The highest stand as thick there as they do in truth, and those below them share the places that are left.
    std::vector<Sown*> by; for (auto& s:all) by.push_back(&s); std::stable_sort(by.begin(),by.end(),[](auto* a, auto* b) { return a->as.tallM>b->as.tallM; });
    std::map<std::pair<int,int>,double> room; for (auto* s:by) { const auto key=std::pair{s->as.land,int(s->as.storey)}; const double land=lands[std::size_t(s->as.land)].area, most=(s->as.storey==S::roof ? .25 : s->as.storey==S::shrub ? .08 : 1.)*land; auto [at,fresh]=room.try_emplace(key,most); (void)fresh; const double n=std::min(s->grown*s->area,std::max(at->second,.02*most)); at->second-=n; s->as.share=n; stems[key]+=n;
        s->many=std::clamp(int(std::lround(s->grown*s->area/n)),1,s->as.storey==S::roof ? 6 : s->as.storey==S::shrub ? 12 : 48); s->radius=.5/std::sqrt(most/land); }
    for (auto& s:all) s.as.share*=lands[std::size_t(s.as.land)].area/stems[{s.as.land,int(s.as.storey)}];
    return all;
}
/// Metres between the stems of the roof on the land that has most of it, as the reckoning has them; 0: no roof.
inline double apart(const std::vector<Sown>& all) {
    std::map<int,double> stems, green; std::map<int,std::map<int,double>> area; for (const auto& s:all) { area[s.as.land][s.place]=s.area; if (s.as.storey==aiverse::genesis::herbarium::Storey::roof) { stems[s.as.land]+=s.grown*s.area; green[s.as.land]+=s.green*s.area; } }
    double best=0, most=0; for (const auto& [land,g]:green) if (g>most) { most=g; double a=0; for (const auto& [p,x]:area[land]) a+=x; best=1/std::sqrt(std::max(stems[land]/a,1e-9)); } return best;
}
} // namespace genesis::planet
