#pragma once
#include "Multicellularity.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <stdexcept>

namespace aiverse::genesis {

struct Organization {
    int tick=0, firstSpecialization=-1, firstTissue=-1, firstOrgan=-1;
    // Generalists, uptake, distribution, contraction, signalling.
    std::array<int,5> rolesPpm{};
    // Exchange, conduction, actuation. Nutrition, coordinated movement.
    std::array<int,3> tissuesPermille{};
    std::array<int,2> organsPermille{};
    int budgetPermille=0, spentPermille=0;
    int supportPermille=0, herbivorePermille=0, predatorPermille=0;
    bool operator==(const Organization&) const = default;
};

namespace organization_detail {
// Recruit gradually, release unused capacity faster. No rounding dead zone.
inline int adapt(int old,int target) {
    return target>old ? old+(target-old+3)/4 : old-(old-target+1)/2;
}

// Fund a whole layer proportionally rather than privileging array order.
// Payment is rounded up. Unfunded structures are lost.
template<std::size_t N>
inline int fund(std::array<int,N>& layer,int limit,int priceUnit,int& remaining) {
    int requested=0;
    for (int n:layer) requested+=n;
    const int available=std::min(limit,remaining*priceUnit);
    int allocated=0;
    for (int& n:layer) {
        if (requested>available) n=int(std::int64_t(n)*available/requested);
        allocated+=n;
    }
    remaining-=(allocated+priceUnit-1)/priceUnit;
    return allocated;
}
} // namespace organization_detail

// GPU-TWIN: exempt — ten scalar traits of a single offline population.
// The fitness budget is an index, not a second chemistry or population ledger.
inline void advanceOrganization(Organization& s,const Multicellularity& m,
                                int cooperationPermille,int specializationPermille,
                                int energyPermille,int waterPermille,int populationPermille,
                                int organizationPermille=1000) {
    if (m.tick<1 || m.tick>512 || s.tick!=m.tick-1 ||
        m.sharesPpm[2]<0 || m.sharesPpm[2]>1000000)
        throw std::invalid_argument("Invalid organization tick or differentiated share");
    for (int v:{cooperationPermille,specializationPermille,energyPermille,
                waterPermille,populationPermille,organizationPermille})
        if (v<0 || v>1000) throw std::invalid_argument("Invalid organization index");

    s.tick=m.tick;
    s.budgetPermille=std::min({populationPermille,waterPermille,energyPermille});
    int remaining=s.budgetPermille;
    const int coupling=cooperationPermille*organizationPermille/1000;
    const auto prior=s.rolesPpm;
    const auto tissue=s.tissuesPermille;
    // Demand responds to both environmental scarcity and complementary roles.
    const std::array<int,4> demand{
        300+(1000-energyPermille)/3+prior[2]/1000,
        300+(1000-waterPermille)/3+(prior[1]+prior[3])/2000,
        180+energyPermille/4+prior[4]/1000,
        180+prior[3]/1000+s.organsPermille[0]/5};
    int sum=0;
    for (int n:demand) sum+=n;
    const int pool=m.sharesPpm[2]*specializationPermille/1000*organizationPermille/1000;
    std::array<int,4> roles{};
    for (int i=0;i<4;++i) {
        const int target=int(std::int64_t(pool)*demand[i]/sum);
        roles[i]=organization_detail::adapt(prior[i+1],target);
    }
    const int count=organization_detail::fund(roles,organizationPermille?m.sharesPpm[2]:0,10000,remaining);
    s.rolesPpm[0]=populationPermille?1000000-count:0;
    for (int i=0;i<4;++i) s.rolesPpm[i+1]=roles[i];

    // Require both an inherited and a surviving partner before building.
    const auto pair=[&](int a,int b) {
        const int n=std::min({prior[a],prior[b],s.rolesPpm[a],s.rolesPpm[b]});
        return std::clamp((n-5000)/40,0,1000)*coupling/1000;
    };
    const std::array<int,3> partners{pair(1,2),pair(2,4),pair(3,4)};
    for (int i=0;i<3;++i)
        s.tissuesPermille[i]=organization_detail::adapt(tissue[i],partners[i]);
    organization_detail::fund(s.tissuesPermille,count && coupling?3000:0,40,remaining);
    for (int i=0;i<2;++i) {
        const int target=std::min({tissue[i],tissue[i+1],s.tissuesPermille[i],s.tissuesPermille[i+1]});
        s.organsPermille[i]=organization_detail::adapt(s.organsPermille[i],target);
    }
    organization_detail::fund(s.organsPermille,count && coupling?2000:0,20,remaining);
    s.spentPermille=s.budgetPermille-remaining;
    const int feeding=std::min({s.organsPermille[0],partners[0],partners[1],remaining});
    const int motion=std::min({s.organsPermille[1],partners[1],partners[2]});
    s.herbivorePermille=feeding;
    s.predatorPermille=feeding*motion/1000;
    s.supportPermille=std::min(feeding,(feeding+motion)/2);
    if (s.firstSpecialization<0 && count>=50000) s.firstSpecialization=s.tick;
    if (s.firstTissue<0 && *std::max_element(s.tissuesPermille.begin(),s.tissuesPermille.end())>=200)
        s.firstTissue=s.tick;
    if (s.firstOrgan<0 && *std::max_element(s.organsPermille.begin(),s.organsPermille.end())>=200)
        s.firstOrgan=s.tick;
}

} // namespace aiverse::genesis
