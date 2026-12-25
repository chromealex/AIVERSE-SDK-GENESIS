#pragma once
// Game anatomy (docs/morph-runtime.md, "Game anatomy"): flesh on the plan's skeleton before a game
// bake.
//
// Morphospace plans size every limb, neck and tail as a tube around its bone axis with a gentle
// linear taper: right for the cost model and the Q1 checks, but a vertebrate built that way reads as
// stick legs and a hose neck, because a real animal carries its muscle near the body. This pass
// adds it, on a copy of the plan, for game bakes only (Q1, the Python parity and the planet model
// are untouched). First pose() of MorphSculpt.h settles stance, skull and eyes; furred bodies on legs
// then take their muscles from there. The others:
//   * legs: the upper segment swells into a thigh or shoulder, up to about two fifths of the body's
//     own radius where the leg roots, easing back to the plan's shin by mid leg;
//   * neck: at least a taper from three fifths of the body's girth to the head, so it flows out of
//     the chest instead of a thin hose; the chest stations in front of the fore legs keep up with it.
// Exoskeletons, shells and soft bodies keep their plan (thin jointed legs are what they look like),
// and so do the legs of winged bodies.
#include "MorphPlan.h"
#include "MorphSculpt.h"
#include <algorithm>
#include <cmath>

namespace aiverse::genesis::morph {

struct AnatomyOptions {
    double thigh = .42;       // thigh radius / body radius where the leg roots
    double thighReach = .45;  // share of the leg's length the swelling covers
    double maxSwell = 3;      // at most this many times the plan's root radius
    double neckBase = .6;     // neck root radius / the body's largest radius
};

namespace anatomy {

inline bool fleshy(const Plan& plan) {
    if (plan.parts.empty() || plan.parts.front().plant) return false;
    const auto& c = plan.parts.front().cover;
    return c != "chitin" && c != "shell" && c != "smooth";
}

// Radius pair of `part` at the station nearest to q.
inline Vec2 radiiNear(const Part& part, const Vec3& q) {
    size_t best = 0;
    double bd = INFINITY;
    for (size_t i = 0; i < part.points.size(); ++i) {
        const double d = norm(sub(part.points[i], q));
        if (d < bd) bd = d, best = i;
    }
    return part.radii[best];
}

}  // namespace anatomy

inline Plan fleshOut(const Plan& plan, const AnatomyOptions& o = {}) {
    Plan out = plan;
    if (plan.parts.empty() || plan.parts.front().plant) return out;
    pose(out);
    if (const auto b = sculpt::read(plan); !anatomy::fleshy(plan) || b.upright || b.sprawled) return out;
    const Part& body = plan.parts.front();
    double bodyMax = 0;
    Vec2 bodyBig{0, 0};
    for (const auto& r : body.radii)
        if (std::max(r[0], r[1]) > bodyMax) bodyMax = std::max(r[0], r[1]), bodyBig = r;
    if (!(bodyMax > 0)) return plan;
    // Flyers keep their legs: a bird's thigh sits inside the body, the shank is all you see.
    bool wings = false;
    for (const auto& p : plan.parts) wings |= p.role == "wing";
    double frontLegs = -1;   // station fraction of the foremost leg root along the body
    for (size_t i = 1; i < out.parts.size(); ++i) {
        Part& p = out.parts[i];
        if (wings || p.role != "limb" || p.parent != 0 || p.points.size() < 4) continue;
        // The body's radius where the leg roots, its smaller half axis (the flank, not the back).
        const Vec2 at = anatomy::radiiNear(body, p.points.front());
        const double root = std::max(p.radii.front()[0], p.radii.front()[1]);
        if (!(root > 0)) continue;
        const double swell = std::clamp(o.thigh*std::min(at[0], at[1])/root, 1., o.maxSwell);
        double total = 0;
        std::vector<double> run{0};
        for (size_t k = 0; k + 1 < p.points.size(); ++k) run.push_back(total += norm(sub(p.points[k + 1], p.points[k])));
        for (size_t k = 0; k < p.points.size(); ++k) {
            const double t = total > 0 ? run[k]/total : 0;
            const double f = 1 + (swell - 1)*std::pow(std::max(0., 1 - t/o.thighReach), 1.5);
            p.radii[k] = {p.radii[k][0]*f, p.radii[k][1]*f};
        }
        // Where along the body this leg roots (0 = first station).
        size_t near = 0;
        double bd = INFINITY;
        for (size_t s = 0; s < body.points.size(); ++s) {
            const double d = norm(sub(body.points[s], p.points.front()));
            if (d < bd) bd = d, near = s;
        }
        frontLegs = std::max(frontLegs, double(near)/double(std::max<size_t>(body.points.size() - 1, 1)));
    }
    for (size_t i = 1; i < out.parts.size(); ++i) {
        Part& neck = out.parts[i];
        if (neck.role != "neck" || neck.parent != 0 || neck.points.size() < 2) continue;
        // The head it carries: the neck's child that continues it.
        Vec2 head = neck.radii.back();
        for (const auto& h : out.parts)
            if (h.role == "head" && h.parent == int(i) && !h.radii.empty()) head = h.radii.front();
        const Vec2 base{bodyBig[0]*o.neckBase, bodyBig[1]*o.neckBase};
        const size_t n = neck.points.size();
        for (size_t k = 0; k < n; ++k) {
            const double s = std::pow(double(k)/double(n - 1), .8);
            for (int a = 0; a < 2; ++a) neck.radii[k][size_t(a)] = std::max(neck.radii[k][size_t(a)], base[size_t(a)] + (head[size_t(a)] - base[size_t(a)])*s);
        }
        // The chest in front of the fore legs keeps up with the neck's root (no waist at the join).
        if (neck.points.front() == body.points.back() && frontLegs >= 0) {
            Part& b = out.parts.front();
            const size_t m = b.points.size();
            for (size_t s = 0; s < m; ++s) {
                const double t = double(s)/double(m - 1);
                if (t <= frontLegs) continue;
                const double w = (t - frontLegs)/std::max(1 - frontLegs, 1e-9);   // 0 at the legs, 1 at the neck
                for (int a = 0; a < 2; ++a) {
                    const double want = b.radii[s][size_t(a)]*(1 - w) + neck.radii.front()[size_t(a)]*w;
                    b.radii[s][size_t(a)] = std::max(b.radii[s][size_t(a)], want);
                }
            }
        }
    }
    return out;
}

}  // namespace aiverse::genesis::morph
