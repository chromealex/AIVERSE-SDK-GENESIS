#pragma once
// A compact visual palette for wild populations. The catalogue and all
// geometric comparisons are built once, outside the per-animal draw loop.
#include "Lineage.h"
#include "Biome.h"
#include <algorithm>
#include <array>
#include <limits>
#include <vector>

namespace aiverse::genesis::scene {

struct RegionalForms {
    using Niche=bodyplan::Niche;
    using Plan=bodyplan::Plan;
    static constexpr int perNiche=3;
    std::vector<std::array<int,bodyplan::niches.size()>> slots;

    int slot(Niche n,int biome) const {
        return std::size_t(biome)<slots.size() ? slots[biome][std::size_t(n)] : -1;
    }

    // Pick the most widespread plan, then the most different remaining
    // plans. Never substitute a different limb layout when the palette fills.
    static I distance(const Plan& a,const Plan& b) {
        if (a.skeleton!=b.skeleton || a.form!=b.form || a.legPairs!=b.legPairs ||
            a.wingPairs!=b.wingPairs || a.finPairs!=b.finPairs || a.arms!=b.arms)
            return std::numeric_limits<I>::max();
        return std::abs(a.lengthMm-b.lengthMm)+std::abs(a.widthMm-b.widthMm)+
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
};

} // namespace aiverse::genesis::scene
