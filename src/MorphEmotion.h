#pragma once
// Morphospace skeleton -> emotion clips: Fear, Threat, Curious.
//
// Each clip is a held pose that breathes, on every organ the plan has, chosen by
// part role (never by species):
//
//            Fear                    Threat                    Curious
//   eyes     widened 1.3             narrowed (1.1, .7, 1.1)    a little wide, gaze sweeps
//   head     low, trembling          low and forward            high, tilting side to side
//   neck     bent down               stretched forward          raised
//   tail     tucked under            raised stiff, quivering    raised, waving
//   antennae laid back               lowered forward            waving in turn
//   wings    folded back             spread and raised          half open
//   fins     clamped                 erect                      fluttering
//   tentacles curled in              spread out                 a travelling ripple
//   plates   shut down               raised                     at rest
//
// Walking legs are left to the gait: gait::Pose (src/Gait.h) holds the body low
// (Fear), high (Threat) or nose-up (Curious) over planted feet; emotionPoses()
// gives those and mergeClips() lays these channels over them.
#include "Gait.h"
#include "MorphMotion.h"

namespace aiverse::genesis::morph {

struct EmotionOptions {
    double period = 2.;  // seconds per loop
    int frames = 96;     // keys per loop (the last repeats the first)
};

inline std::vector<std::string> emotionNames() { return {"Fear", "Threat", "Curious"}; }

// Body posture over the legs for each emotion (same names, period and frames).
inline std::vector<gait::Pose> emotionPoses(const EmotionOptions& opt = {}) {
    std::vector<gait::Pose> out(3);
    out[0].name = "Fear", out[0].drop = .14, out[0].pitch = .04, out[0].tremble = .004, out[0].trembleHz = 8;
    out[1].name = "Threat", out[1].drop = -.06, out[1].pitch = .03, out[1].sway = .01;
    out[2].name = "Curious", out[2].pitch = -.04;
    for (auto& p : out) p.period = opt.period, p.frames = opt.frames;
    return out;
}

inline std::vector<AnimClip> emotionClips(const Plan& plan, const Skin& skin, const std::vector<int>& walking = {},
                                          const EmotionOptions& eo = {}) {
    using motion::Builder;
    const double TAU_ = 2*PI;
    MotionOptions opt;
    opt.cycle = eo.period;
    opt.frames = eo.frames;
    auto each = [&](const char* role, auto fn) {
        for (int i = 0; i < (int)plan.parts.size(); ++i)
            if (plan.parts[i].role == role && std::find(walking.begin(), walking.end(), i) == walking.end()) fn(i);
    };
    auto side = [&](int i) {
        auto& pts = plan.parts[i].points;
        return pts.back()[0] >= pts.front()[0] ? 1. : -1.;
    };
    const Vec3 up{0., 1., 0.};
    // A whole part bends by `total` radians spread over its joints (positive
    // raises its free end), plus `wave`.
    auto bend = [&](Builder& b, int i, double total, auto wave, bool lateral = false) {
        b.wave(i, [&](int k, int n, double t) { return total/std::max(n, 1) + wave(k, n, t); }, lateral);
    };
    auto none = [](int, int, double) { return 0.; };
    auto eyes = [&](AnimClip& clip, Vec3 scale, double pulse) {
        each("sensor", [&](int i) {
            if (skin.partBones[i].empty()) return;
            std::vector<Vec3> keys;
            for (int k = 0; k <= opt.frames; ++k) {
                double s = 1 + pulse*std::sin(TAU_*k/opt.frames);
                keys.push_back({scale[0]*s, scale[1]*s, scale[2]*s});
            }
            clip.scales.push_back({skin.partBones[i].front(), keys});
        });
    };
    std::vector<AnimClip> out;
    const double hz = eo.period;  // cycles per loop for a 1 Hz motion

    {   // Fear
        Builder b{skin, opt, {}};
        double tremble = std::round(8*hz);
        each("head", [&](int i) { bend(b, i, -.15, [&](int k, int, double t) { return k ? 0. : .02*std::sin(TAU_*tremble*t); }); });
        each("neck", [&](int i) { bend(b, i, -.35, none); });
        each("tail", [&](int i) { bend(b, i, -.60, none); });
        each("antenna", [&](int i) { bend(b, i, -.40, none); });
        each("wing", [&](int i) {
            auto c = b.chain(i);
            if (!c.empty()) b.rotate(c.front().first, up, [&](double) { return .6*side(i); });
        });
        each("fin", [&](int i) { bend(b, i, -.25, none); });
        each("tentacle", [&](int i) { bend(b, i, -.45, [&](int k, int, double t) { return k ? 0. : .02*std::sin(TAU_*2*t); }); });
        each("plate", [&](int i) { bend(b, i, -.10, none); });
        AnimClip clip = b.clip("Fear");
        eyes(clip, {1.3, 1.3, 1.3}, .03);
        out.push_back(clip);
    }
    {   // Threat
        Builder b{skin, opt, {}};
        double quiver = std::round(6*hz);
        each("head", [&](int i) { bend(b, i, .10, none); });
        each("neck", [&](int i) { bend(b, i, -.20, none); });
        each("tail", [&](int i) { bend(b, i, .40, [&](int, int, double t) { return .03*std::sin(TAU_*quiver*t); }); });
        each("antenna", [&](int i) { bend(b, i, -.20, none); });
        each("wing", [&](int i) { bend(b, i, .35, [&](int k, int, double t) { return k ? 0. : .04*std::sin(TAU_*quiver*t); }); });
        each("fin", [&](int i) { bend(b, i, .30, none); });
        each("tentacle", [&](int i) { bend(b, i, .25, [&](int k, int, double t) { return .03*std::sin(TAU_*t - .5*k); }); });
        each("plate", [&](int i) { bend(b, i, .15, none); });
        AnimClip clip = b.clip("Threat");
        eyes(clip, {1.1, .7, 1.1}, .01);
        out.push_back(clip);
    }
    {   // Curious
        Builder b{skin, opt, {}};
        each("head", [&](int i) {
            // Tilt about the head's own axis, the face turning one way then the other.
            auto c = b.chain(i);
            if (!c.empty()) b.rotate(c.front().first, c.front().second, [&](double t) { return .30*std::sin(TAU_*t); });
        });
        each("neck", [&](int i) { bend(b, i, .25, none); });
        each("tail", [&](int i) { bend(b, i, .25, [&](int k, int, double t) { return .10*std::sin(TAU_*2*t - .4*k); }); });
        each("antenna", [&](int i) {
            double ph = side(i) > 0 ? 0. : PI;
            bend(b, i, 0., [&](int k, int, double t) { return .30*std::sin(TAU_*2*t + ph - .3*k); });
        });
        each("wing", [&](int i) { bend(b, i, .10, none); });
        each("fin", [&](int i) { bend(b, i, 0., [&](int k, int, double t) { return .10*std::sin(TAU_*3*t - .5*k); }); });
        each("tentacle", [&](int i) { bend(b, i, 0., [&](int k, int, double t) { return .12*std::sin(TAU_*t - .8*k); }); });
        each("sensor", [&](int i) {
            auto c = b.chain(i);
            if (!c.empty()) b.rotate(c.front().first, up, [&](double t) { return .25*std::sin(TAU_*2*t); });
        });
        AnimClip clip = b.clip("Curious");
        eyes(clip, {1.15, 1.15, 1.15}, .02);
        out.push_back(clip);
    }
    // A plan with nothing that moves (a plant) gets no emotion clips.
    std::vector<AnimClip> kept;
    for (auto& c : out)
        if (!c.rotations.empty() || !c.scales.empty()) kept.push_back(c);
    return kept;
}

// `over`'s channels on top of `under`'s (same key count; `over` wins per bone and path).
inline AnimClip mergeClips(const AnimClip& under, const AnimClip& over) {
    require(under.times.size() == over.times.size(), "merged clips need the same keys");
    AnimClip out = over;
    auto owns = [](const auto& list, int bone) {
        for (auto& [b, k] : list)
            if (b == bone) return true;
        return false;
    };
    for (auto& ch : under.rotations)
        if (!owns(over.rotations, ch.first)) out.rotations.push_back(ch);
    for (auto& ch : under.translations)
        if (!owns(over.translations, ch.first)) out.translations.push_back(ch);
    for (auto& ch : under.scales)
        if (!owns(over.scales, ch.first)) out.scales.push_back(ch);
    return out;
}

}  // namespace aiverse::genesis::morph
