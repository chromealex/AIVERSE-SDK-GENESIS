#pragma once
// What a town does to the small things of the ground, one answer for all of them: grass, stones and whatever else a layer scatters.
// Nothing grows or lies on asphalt, paving, roofs and water; lawns are mown; what stands in the light of a street lamp is lit by it.
#include "Layer.h"
#include <algorithm>
#include <cmath>
#include <functional>
#include <vector>

namespace genesis::world {

struct Paving {
    enum What { Wild, Hard, Lawn, Yard };                                            // Yard: unpaved ground among houses
    std::function<unsigned()> changes;                                               // grows when an answer below may have changed; 0: no town yet
    std::function<What(int body, Vec direction)> what;
    std::function<void(int body, Vec at, double reach, std::vector<Vec>&)> lamps;    // lamps within reach of a place, metres from the centre of the body
    std::function<void(float rgb[3])> glow;                                          // of the lamps at this moment, 0 by day
    std::function<bool(int body, Vec direction, double& height)> height;

    static constexpr double kReach=26;
    /// Light on a thing from above and from the sides; the same fall as townLamps() of TownLight.h; the least is what the sky over a town gives back.
    static float light(Vec at, const std::vector<Vec>& lamps) {
        const Vec up=planet::normalize(at); double s=.0008; for (const auto& p:lamps) { const Vec d=p-at; const double l2=planet::dot(d,d); if (l2>=kReach*kReach) continue; const double f=1-l2/(kReach*kReach), c=planet::dot(d,up)/std::sqrt(std::max(l2,1e-9)); s+=(.35+.65*std::max(c,0.))*f*f/(1+l2)*std::clamp((c+.05)/.3,0.,1.); }
        return float(s);
    }
    /// The same as a whole number to 255 and back: light()*kStep.
    static constexpr float kStep=5000; static int code(float light) { return std::clamp(int(std::lround(light*kStep)),0,255); }
};

} // namespace genesis::world
