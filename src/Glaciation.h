#pragma once
#include "Genesis.h"
#include <algorithm>
#include <stdexcept>

namespace aiverse::genesis {
struct Glaciation {
    int icePermille=0, albedoPermille=290, glaciations=0, deglaciations=0;
    bool glaciated=false, changed=false;
    int tick=0;
    bool operator==(const Glaciation&) const = default;
};

// Both the global and latitude-resolved routes use the same thresholds.
inline void observeIce(Glaciation& state,int icePermille,int iceFeedbackPermille,int tick) {
    if (icePermille<0 || icePermille>1000 || iceFeedbackPermille<0 || iceFeedbackPermille>1000 ||
        tick<0 || tick>maxGenerations || (tick ? state.tick!=tick-1 : state.tick!=0))
        throw std::invalid_argument("Invalid ice observation");
    state.tick=tick;
    state.icePermille=icePermille;
    state.albedoPermille=290+260*state.icePermille*iceFeedbackPermille/1000000;
    const bool previous=state.glaciated;
    state.glaciated=previous ? state.icePermille>350 : state.icePermille>=700;
    state.changed=previous!=state.glaciated;
    if (state.changed) {
        if (state.glaciated) ++state.glaciations;
        else ++state.deglaciations;
    }
}

// GPU-TWIN: exempt — bounded scalar update of one offline planetary box.
// Supply the initial water reservoir here, even when no liquid is available.
inline void advanceIce(Glaciation& state,int temperatureMilliK,int waterPermille,
                       int iceFeedbackPermille,int tick) {
    if (tick<1 || tick>maxGenerations || tick!=state.tick+1 ||
        temperatureMilliK<1 || temperatureMilliK>1200000 ||
        waterPermille<0 || waterPermille>1000 || iceFeedbackPermille<0 || iceFeedbackPermille>1000)
        throw std::invalid_argument("Invalid ice forcing or tick");
    const int cold=std::clamp((283150-temperatureMilliK)/20,0,1000);
    const int target=cold*waterPermille/1000;
    const int change=std::clamp(target-state.icePermille,-130,90);
    observeIce(state,std::min(waterPermille,state.icePermille+change),iceFeedbackPermille,tick);
}
} // namespace aiverse::genesis
