#pragma once
// A humanoid figure as a morphospace plan (docs/morph-runtime.md, "Lofted bodies"): the player of
// the demo scenes. Planet bodies come from trait vectors (MorphPlan.h), whose upright biped puts
// the shoulders on the back of a creature torso; a person needs arms at the sides, a pelvis and a
// face, so this builds the plan directly from human proportions (fractions of the height, after
// the usual eight-head canon). Same frame as every plan: metres, +Y up, +Z forward, +X left.
// Mesh it with meshLoft (MorphLoft.h); the legs end in one foot "digit" each, so bindGait finds
// two walking legs and gait::solve gives Walk / Run / Idle; the arms hang above the ground and
// stay out of the gait (armSwing adds their swing to the walking clips).
#include "MorphGlb.h"
#include "MorphPlan.h"
#include "MorphRig.h"
#include <cmath>

namespace aiverse::genesis::morph {

struct HumanoidLook {
    double height = 1.75;   // metres
    double build = 1;       // girth multiplier (0.8 slim .. 1.25 heavy)
    std::array<double, 4> skin{.72, .53, .41, 1};
    std::array<double, 4> shirt{.62, .27, .16, 1};
    std::array<double, 4> trousers{.20, .22, .27, 1};
    std::array<double, 4> boots{.17, .12, .08, 1};
    std::array<double, 4> hair{.16, .10, .06, 1};
};

inline Plan humanoidPlan(const HumanoidLook& look = {}) {
    const double H = look.height, g = look.build;
    Plan plan;
    auto part = [&](const char* role, int parent, std::vector<Vec3> pts, std::vector<Vec2> radii,
                    const std::array<double, 4>& colour, const char* cover) {
        Part p;
        p.id = "a" + std::to_string(plan.parts.size());
        p.parent = parent;
        p.points = std::move(pts);
        p.radii = std::move(radii);
        p.color = colour;
        p.cover = cover;
        p.role = role;
        plan.parts.push_back(std::move(p));
        return int(plan.parts.size()) - 1;
    };
    auto y = [&](double f) { return f*H; };
    // Pelvis (trousers) and chest (shirt): one chained tube, the seam is the belt line.
    const int hips = part("body", -1,
        {{0, y(.455), -.005*H}, {0, y(.50), -.008*H}, {0, y(.55), -.006*H}, {0, y(.585), -.003*H}},
        {{.070*H*g, .050*H*g}, {.098*H*g, .062*H*g}, {.094*H*g, .058*H*g}, {.084*H*g, .052*H*g}}, look.trousers, "cloth");
    const int chest = part("body", hips,
        {{0, y(.585), -.003*H}, {0, y(.64), 0}, {0, y(.70), .004*H}, {0, y(.76), .002*H}, {0, y(.80), -.004*H}, {0, y(.835), -.006*H}},
        {{.084*H*g, .052*H*g}, {.088*H*g, .056*H*g}, {.098*H*g, .062*H*g}, {.106*H*g, .060*H*g}, {.094*H*g, .052*H*g}, {.050*H, .040*H}},
        look.shirt, "cloth");
    const int neck = part("neck", chest, {{0, y(.835), -.006*H}, {0, y(.855), -.004*H}, {0, y(.875), 0}},
        {{.034*H, .036*H}, {.031*H, .033*H}, {.032*H, .034*H}}, look.skin, "cloth");
    const int head = part("head", neck,
        {{0, y(.875), 0}, {0, y(.895), .006*H}, {0, y(.925), .008*H}, {0, y(.955), .004*H}, {0, y(.978), 0}, {0, y(.992), -.003*H}},
        {{.034*H, .040*H}, {.044*H, .052*H}, {.048*H, .058*H}, {.049*H, .058*H}, {.045*H, .052*H}, {.034*H, .038*H}},
        look.skin, "cloth");
    // Hair: a cap over the crown and the back of the head.
    part("head", head, {{0, y(.912), -.010*H}, {0, y(.945), -.006*H}, {0, y(.975), .001*H}, {0, y(.997), .002*H}},
        {{.051*H, .058*H}, {.054*H, .063*H}, {.051*H, .060*H}, {.041*H, .047*H}}, look.hair, "fur");
    for (double side : {1., -1.}) {   // eyes on the face: they show where the figure looks
        const double x = side*.018*H;
        part("sensor", head, {{x, y(.935), .046*H}, {x, y(.935), .056*H}}, {{.0062*H, .0062*H}, {.0055*H, .0055*H}},
             {.03, .03, .04, 1}, "cloth");
    }
    for (double side : {1., -1.}) {
        const double x = side*.053*H;
        const int leg = part("limb", hips,
            {{x, y(.50), 0}, {x, y(.40), .002*H}, {x*1.03, y(.29), .008*H}, {x*1.05, y(.20), .003*H}, {x*1.06, y(.12), -.004*H}, {x*1.07, y(.045), -.006*H}},
            {{.052*H*g, .054*H*g}, {.047*H*g, .049*H*g}, {.034*H*g, .036*H*g}, {.034*H*g, .037*H*g}, {.026*H*g, .028*H*g}, {.022*H, .024*H}},
            look.trousers, "cloth");
        part("digit", leg, {{x*1.07, y(.045), -.006*H}, {x*1.09, y(.022), .040*H}, {x*1.10, y(.016), .080*H}},
             {{.027*H, .024*H}, {.030*H, .018*H}, {.025*H, .014*H}}, look.boots, "smooth");
        const double ax = side*.112*H*std::max(g, .9);
        const int arm = part("limb", chest,
            {{side*.094*H*g, y(.805), -.004*H}, {ax, y(.765), -.006*H}, {ax*1.04, y(.68), -.008*H}, {ax*1.05, y(.62), -.004*H}, {ax*1.05, y(.55), .006*H}, {ax*1.04, y(.48), .012*H}},
            {{.030*H*g, .032*H*g}, {.029*H*g, .030*H*g}, {.025*H*g, .026*H*g}, {.023*H*g, .023*H*g}, {.020*H*g, .019*H*g}, {.017*H, .015*H}},
            look.shirt, "cloth");
        part("digit", arm, {{ax*1.04, y(.48), .012*H}, {ax*1.03, y(.45), .016*H}, {ax*1.02, y(.42), .018*H}},
             {{.014*H, .020*H}, {.013*H, .022*H}, {.009*H, .014*H}}, look.skin, "cloth");
    }
    return plan;
}

// Arm swing for the walking clips of a humanoid: each arm root swings about the shoulder's left-right
// axis, opposite to the leg on its side, `degrees` at full stride (Walk), more for faster gaits. The
// leg phase comes from the clip's own hip rotations, so the swing stays in step with any gait.
inline void armSwing(const Plan& plan, const Skin& skin, std::vector<AnimClip>& clips, double degrees = 18) {
    std::vector<std::pair<int, int>> arms;   // (arm root bone, same-side hip bone)
    std::vector<int> hips;
    for (size_t i = 0; i < plan.parts.size(); ++i) {
        const auto& p = plan.parts[i];
        if (p.role != "limb" || skin.partBones[i].size() < 2) continue;
        const bool arm = p.points.back()[1] > .3*p.points.front()[1] && plan.parts[size_t(p.parent)].parent >= 0;
        if (!arm) hips.push_back(int(i));
    }
    for (size_t i = 0; i < plan.parts.size(); ++i) {
        const auto& p = plan.parts[i];
        if (p.role != "limb" || skin.partBones[i].size() < 2 || std::find(hips.begin(), hips.end(), int(i)) != hips.end()) continue;
        for (int h : hips)
            if ((plan.parts[size_t(h)].points[0][0] > 0) == (p.points[0][0] > 0))
                arms.push_back({skin.partBones[i][0], skin.partBones[size_t(h)][0]});
    }
    const double pi = 3.14159265358979323846;
    for (auto& c : clips) {
        if (c.name.rfind("Walk", 0) && c.name.rfind("Run", 0) && c.name.rfind("Hop", 0)) continue;
        const double amp = degrees*pi/180*(c.name.rfind("Run", 0) == 0 ? 1.8 : 1.);
        for (auto [arm, hip] : arms) {
            // The hip's swing about X over the clip: its sign at each key drives the arm the other way.
            const std::vector<Vec4>* hipKeys = nullptr;
            for (const auto& [bone, keys] : c.rotations) if (bone == hip) hipKeys = &keys;
            if (!hipKeys || hipKeys->size() != c.times.size()) continue;
            double peak = 1e-9;
            std::vector<double> swing;
            for (const auto& q : *hipKeys) {
                const double a = 2*std::atan2(q[0], q[3]);   // rotation about +X (thigh forward = negative)
                swing.push_back(a);
                peak = std::max(peak, std::fabs(a));
            }
            double mean = 0;
            for (double a : swing) mean += a;
            mean /= double(swing.size());
            std::vector<Vec4> keys;
            for (double a : swing) {
                const double t = -amp*(a - mean)/std::max(peak - mean, 1e-6);
                keys.push_back({std::sin(t/2), 0, 0, std::cos(t/2)});
            }
            bool replaced = false;
            for (auto& [bone, k] : c.rotations) if (bone == arm) k = keys, replaced = true;
            if (!replaced) c.rotations.push_back({arm, keys});
        }
    }
}

}  // namespace aiverse::genesis::morph
