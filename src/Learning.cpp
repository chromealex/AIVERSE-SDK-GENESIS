#include "Intelligence.h"
#include "libraries/include/aiverselib/BehaviorPlanning.h"
#include <algorithm>
#include <bit>
#include <stdexcept>

namespace aiverse::genesis {
namespace {
using namespace lib;
constexpr AiFacts fiber=1, basket=2, fruit=4, nuts=8;

// Each cohort can try one new technique. The combined task is held out
// from the innovation score and denies both slow fallback actions.
AiPlan forage(int techniques,AiFacts goal) {
    std::vector<AiAction> actions{
        {1,6,{},fiber,0}, {2,5,{basket},fruit,0}, {3,6,{basket},nuts,0}
    };
    if (goal!=(fruit|nuts)) {
        actions.push_back({4,20,{},fruit,0});
        actions.push_back({5,20,{},nuts,0});
    }
    if (techniques&1) actions.push_back({6,4,{fiber},basket,0});
    if (techniques&2) actions.push_back({7,2,{},fiber,0});
    if (techniques&4) actions.push_back({8,2,{basket},fruit,0});
    if (techniques&8) actions.push_back({9,2,{basket},nuts,0});
    auto plan=planActions(0,{goal},actions,32,512);
    if (plan.status!=AiPlanStatus::Found && plan.status!=AiPlanStatus::Unreachable)
        throw std::logic_error("Invalid foraging problem");
    return plan;
}

int score(int techniques) {
    return int(forage(techniques,fruit).cost+forage(techniques,nuts).cost);
}
} // namespace

// GPU-TWIN: exempt — bounded single-cohort probe of the engine GOAP policy.
void assessCulture(Culture& culture,int plannerShare,int socialShare,int transmission) {
    const auto previous=culture;
    culture={};
    if (plannerShare<200000) return;
    // Fidelity is an ordered retention capacity. Simpler techniques survive first.
    const int slots=int(std::int64_t(socialShare)*transmission/100000000);
    int inherited=previous.repertoire;
    while (std::popcount(unsigned(inherited))>slots && inherited)
        inherited^=int(std::bit_floor(unsigned(inherited)));
    culture.inherited=inherited;
    culture.repertoire=inherited;
    const int baseline=score(inherited);
    culture.cost=baseline;
    for (int bit=1;bit<=8;bit*=2) {
        const auto candidate=inherited|bit;
        const int cost=score(candidate);
        if (cost<culture.cost) {
            culture.cost=cost;
            culture.repertoire=candidate;
        }
    }
    culture.improvement=baseline-culture.cost;
    const auto plan=forage(culture.repertoire,fruit|nuts);
    if (plan.status!=AiPlanStatus::Found) return;
    culture.steps=int(plan.actions.size());
    std::copy(plan.actions.begin(),plan.actions.end(),culture.plan.begin());
    culture.transferCost=int(plan.cost);
    // Three retained improvements, including the first basket, and a novel
    // joint solution at least as efficient as half the naive single-task pair.
    if (std::popcount(unsigned(inherited))>=3 && score(inherited)<=20 &&
        culture.steps>=3 && culture.transferCost<=20)
        culture.streak=previous.streak+1;
}
} // namespace aiverse::genesis
