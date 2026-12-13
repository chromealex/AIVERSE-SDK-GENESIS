#pragma once
#include <array>
#include <cstdint>
#include <limits>
#include <stdexcept>

namespace aiverse::genesis {
struct Crises {
    int tick=-1, population=0, livingLines=0, lostLines=0, declinePermille=0;
    int collapses=0, extinctions=0;
    bool collapseNow=false, extinctionNow=false; // episode onsets
    bool inCollapse=false, inExtinction=false;
    std::array<std::array<int,6>,5> history{};
    bool operator==(const Crises&) const = default;
};

// GPU-TWIN: exempt — five observations of up to six groups in one offline scenario.
inline void observeCrises(Crises& c,std::array<int,4> basal,int tick,
                          int herbivores=0,int predators=0) {
    const std::array<int,6> populations{basal[0],basal[1],basal[2],basal[3],herbivores,predators};
    if (tick<0 || tick>512 || c.tick!=tick-1)
        throw std::invalid_argument("Expected the next crisis observation");
    std::int64_t total=0, previous=0;
    int living=0, initialLines=0, lost=0;
    auto& old=c.history[tick%5];
    for (std::size_t i=0;i<populations.size();++i) {
        if (populations[i]<0) throw std::invalid_argument("Negative population");
        total+=populations[i];
        living+=populations[i]>0;
        if (tick>=5 && old[i]>0) {
            previous+=old[i];
            ++initialLines;
            lost+=populations[i]==0;
        }
    }
    if (total>std::numeric_limits<int>::max())
        throw std::invalid_argument("Population total exceeds report range");
    // Decide from raw counts. Do not round a near miss into an episode.
    const bool collapse=previous>0 && 4*total<=previous;
    const bool extinction=initialLines>=2 && 4*lost>=3*initialLines;
    c.population=int(total);
    c.livingLines=living;
    c.lostLines=lost;
    c.declinePermille=previous>total ? int((previous-total)*1000/previous) : 0;
    c.collapseNow=collapse && !c.inCollapse;
    c.extinctionNow=extinction && !c.inExtinction;
    c.collapses+=c.collapseNow;
    c.extinctions+=c.extinctionNow;
    c.inCollapse=collapse;
    c.inExtinction=extinction;
    old=populations;
    c.tick=tick;
}
} // namespace aiverse::genesis
