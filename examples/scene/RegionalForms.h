#pragma once
// A compact visual palette for wild populations. The catalogue and all
// geometric comparisons are built once, outside the per-animal draw loop.
#include "Lineage.h"
#include "Backdrop.h"
#include "Biome.h"
#include "History.h"
#include <algorithm>
#include <array>
#include <limits>
#include <vector>

namespace aiverse::genesis::scene {

// The atlas with every biome's animals wearing the bodies that evolved there (History.h, the lines
// `biomes` gives with "evolve": true). Drawing only: which animals live in a biome, their numbers and
// the food web stay those of `at`, so the simulation and a network session do not depend on it. A
// niche whose line died out, and ice and barren land where nothing evolves, keep the biome's own plan.
struct EvolvedForms { biome::Atlas atlas; int lines=0, differ=0; };
inline EvolvedForms evolvedForms(const biome::Atlas& at,const history::Settings& settings={}) {
    EvolvedForms out{at};
    const auto h=history::run(at.planet,at,settings);
    for (auto& b:out.atlas.biomes) {
        if (std::size_t(b.id)>=h.arena.size() || !h.arena[std::size_t(b.id)]) continue;
        const auto env=history::environment(at.planet,b);
        for (auto n:bodyplan::niches) {
            auto& a=b.animals[std::size_t(n)];
            if (!a.present) continue;
            bodyplan::Plan plan;
            int line=-1;
            if (!history::plan(h,b,n,env,plan,line) || !plan.viable) continue;
            ++out.lines;
            out.differ+=bodyplan::vector(plan)!=bodyplan::vector(a.plan);
            a.plan=std::move(plan);
            a.line=line;
        }
    }
    return out;
}

struct RegionalForms {
    using Niche=bodyplan::Niche;
    using Plan=bodyplan::Plan;
    static constexpr int perNiche=3;
    static constexpr int seaForms=6;   // bodies of the deep zones over all seas of the map
    std::vector<std::array<int,bodyplan::niches.size()>> slots;

    int slot(Niche n,int biome) const {
        return std::size_t(biome)<slots.size() ? slots[biome][std::size_t(n)] : -1;
    }

    // Swimmers of the deep zones (Backdrop.h) hang on biome ids past the atlas's own, one per sea
    // and layer: an Instance with that id is drawn with the zone's body.
    // Whether an id is a body of the deep zones rather than of a biome.
    bool deep(int id) const { return id>=0 && std::find(seaIds.begin(),seaIds.end(),id)!=seaIds.end(); }
    std::vector<int> seaIds;           // biome * 4 + layer -> id, -1 none
    int seaBiome(int biome,int layer) const {
        const auto k=std::size_t(biome)*4+std::size_t(layer);
        return biome>=0 && layer>=0 && layer<4 && k<seaIds.size() ? seaIds[k] : -1;
    }

    // Pick the most widespread plan, then the most different remaining
    // plans. Never substitute a different limb layout when the palette fills.
    // A different covering or metabolism, which evolution changes, outweighs any size.
    static I distance(const Plan& a,const Plan& b) {
        if (a.skeleton!=b.skeleton || a.form!=b.form || a.legPairs!=b.legPairs ||
            a.wingPairs!=b.wingPairs || a.finPairs!=b.finPairs || a.arms!=b.arms)
            return std::numeric_limits<I>::max();
        const I skin=a.cover!=b.cover || a.thermo!=b.thermo ? 1000000 : 0;
        return skin+std::abs(a.lengthMm-b.lengthMm)+std::abs(a.widthMm-b.widthMm)+
               std::abs(a.depthMm-b.depthMm)+std::abs(a.legMm-b.legMm)+
               std::abs(a.wingMm-b.wingMm)+std::abs(a.tailMm-b.tailMm);
    }

    void append(std::vector<Breed>& visual,const Spec& s,const biome::Atlas& at) {
        slots.resize(at.biomes.size());
        for (auto& row:slots) row.fill(-1);
        for (auto n:bodyplan::niches) {
            const auto idx=std::size_t(n);
            const auto base=std::find_if(visual.begin(),visual.end(),[&](const Breed& b){ return b.niche==n; });
            // An explicit world file or an authored atlas species owns its shape.
            if (base==visual.end() || !base->worldGlb.empty() || !s.atlasVector[idx].empty()) continue;
            std::vector<const biome::Biome*> sites;
            for (const auto& b:at.biomes) {
                const auto& a=b.animals[idx];
                if (a.present && a.plan.viable && biome::marine(b.kind)==(n==Niche::swimmer))
                    sites.push_back(&b);
            }
            if (sites.size()<2) continue;
            std::vector<I> nearest(sites.size(),std::numeric_limits<I>::max());
            for (int k=0;k<perNiche;++k) {
                std::size_t best=0;
                for (std::size_t i=1;i<sites.size();++i)
                    if (nearest[i]>nearest[best] || (nearest[i]==nearest[best] && sites[i]->areaPpm>sites[best]->areaPpm))
                        best=i;
                if (nearest[best]==0) break;
                const auto& plan=sites[best]->animals[idx].plan;
                auto form=makeBreed(n,0,planGenes(),bodyplan::vector(plan),s.gravityMilliG);
                form.regionalLengthMm=plan.lengthMm;
                if (form.loft && plan.cover==bodyplan::Cover::feathers) {
                    form.coat=plumage(s,plan,form.genes);
                    form.key=bakeKey(form.vector,form.seed,form.gravityMilliG,form.walk,form.loft,form.coat);
                }
                const auto match=std::find_if(visual.begin(),visual.end(),[&](const Breed& b){ return b.key==form.key; });
                const auto slot=int(match-visual.begin());
                if (match==visual.end()) visual.push_back(std::move(form));
                for (std::size_t i=0;i<sites.size();++i) {
                    const I d=distance(sites[i]->animals[idx].plan,plan);
                    if (d>=nearest[i]) continue;
                    nearest[i]=d;
                    slots[std::size_t(sites[i]->id)][idx]=slot;
                }
            }
        }
    }

    // The bodies of the zones below the sunlit one, for the seas on the map (`seas`, largest first).
    // Seas whose zones grow much the same body share it. Call after append().
    void appendSea(std::vector<Breed>& visual,const Spec& s,const biome::Atlas& at,const backdrop::Backdrop& drop,const std::vector<int>& seas) {
        seaIds.assign(at.biomes.size()*4,-1);
        slots.resize(at.biomes.size());
        struct Form { Plan plan; int slot; std::array<I,3> color; };
        std::vector<Form> forms;
        for (int b:seas) {
            const auto* c=drop.column(b);
            if (!c) continue;
            for (std::size_t k=1;k<c->layers.size() && k<4;++k) {
                auto plan=c->layers[k].plan;
                if (!plan.viable) continue;
                plan.color=c->layers[k].color;
                int slot=-1;
                for (const auto& f:forms)
                    if (f.color==plan.color && distance(f.plan,plan)<plan.lengthMm/2) { slot=f.slot; break; }
                if (slot<0 && int(forms.size())<seaForms) {
                    auto form=makeBreed(Niche::swimmer,0,planGenes(),bodyplan::vector(plan),s.gravityMilliG);
                    const auto match=std::find_if(visual.begin(),visual.end(),[&](const Breed& v){ return v.key==form.key; });
                    slot=int(match-visual.begin());
                    if (match==visual.end()) visual.push_back(std::move(form));
                    forms.push_back({plan,slot,plan.color});
                }
                if (slot<0) continue;
                std::array<int,bodyplan::niches.size()> row;
                row.fill(-1);
                row[std::size_t(Niche::swimmer)]=slot;
                seaIds[std::size_t(b)*4+k]=int(slots.size());
                slots.push_back(row);
            }
        }
    }
};

} // namespace aiverse::genesis::scene
