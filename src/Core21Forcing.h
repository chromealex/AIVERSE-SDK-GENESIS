#pragma once
#include "Core21Types.h"
#include <algorithm>
#include <limits>
#include <stdexcept>

namespace aiverse::genesis::core21::forcing {
// GPU-TWIN: exempt — scalar read-only external schedule at one decision boundary.
enum class Profile { flat, pulse, season, combined };
inline constexpr I period = 256;
inline constexpr I window_s = 900;

[[nodiscard]] inline I quote(Profile profile, I index, I phase, I reserve_J) {
    if (index < 0 || index >= std::numeric_limits<I>::max()/window_s ||
        phase < 0 || phase >= period || reserve_J < 0)
        throw std::invalid_argument("C15 schedule");
    const I i = (index % period + phase) % period;
    constexpr I quarters[] = {40,60,40,20};
    const I level = quarters[i/64];
    const bool lit = i%16 < 8;
    I dose;
    switch (profile) {
        case Profile::flat: dose=40; break;
        case Profile::pulse: dose=lit ? 80 : 0; break;
        case Profile::season: dose=level; break;
        case Profile::combined: dose=lit ? 2*level : 0; break;
        default: throw std::invalid_argument("C15 profile");
    }
    return std::min(reserve_J,dose);
}

// Relative offsets in one window. Split only the already limited offer.
[[nodiscard]] inline I slice(I total_J, I begin_s, I end_s) {
    if (total_J<0 || total_J>120 || begin_s<0 || begin_s>=end_s || end_s>window_s)
        throw std::invalid_argument("C15 interval");
    return total_J*end_s/window_s - total_J*begin_s/window_s;
}

inline void applyProfile(const State& s, Step& t, Profile profile, I phase) {
    if (s.index>=s.config.windows || (s.config.step_s!=450 && s.config.step_s!=900) ||
        s.solar_J>s.config.solar_J || s.chemical_J<0 || s.chemical_J>s.config.chemical_J)
        throw std::invalid_argument("C15 opening");
    t.light_J=quote(profile,s.index,phase,s.solar_J);
    t.chemical_J=std::min<I>(s.chemical_J,20);
}

// core21/1 §1 specifies a fixed temporal input for all seven variants.
inline void apply(const State& s, Step& t) {
    if (s.config.windows>16384 || s.config.solar_J>655360 || s.config.chemical_J>960 ||
        s.config.solar_J%10 || s.config.chemical_J%10 || s.solar_J%10 || s.chemical_J%10)
        throw std::invalid_argument("C15 core21 budget");
    applyProfile(s,t,Profile::pulse,0);
}
} // namespace aiverse::genesis::core21::forcing
