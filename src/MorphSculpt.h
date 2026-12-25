#pragma once
// Sculpted vertebrates (docs/morph-runtime.md, "Game anatomy"): posture, skull and muscle for a game
// body, on top of the plan's skeleton.
//
// A plan gives how many legs, how long, how thick, what cover; it does not say how the animal stands
// or where its flesh sits. Drawn literally it is a sausage on bent tubes with a ball for a head. This
// file reads the plan as a vertebrate (game bakes only, on a copy of the plan):
//   * pose(): what the plan leaves open. A furred quadruped (or hexapod) stands with its legs under
//     the trunk, the hind ones folded knee forward and hock back, the fore ones straight; its back
//     line is level and the chest deep; the neck rises and the head hangs from it; a skull tapers
//     into a muzzle; the eyes sit on both sides of the skull, horns behind them, a furred head gets
//     ears. Segment counts, leg, neck, head and tail lengths stay the plan's.
//   * muscles(): round cones of flesh the mesher (MorphBlend.h) fuses with the body: shoulder blade,
//     triceps and forearm, haunch and calf, the heel bone, wrist and fetlock, hooves or paws with a
//     flat sole, breast, jaw, cheeks and brows.
// Everything is measured in the plan's own sizes, so it holds for any planet and any body size.
// Pure geometry, deterministic.
#include "MorphPlan.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace aiverse::genesis::morph {

// One lump of flesh: a cone with round ends from `a` (radius ra) to `b` (radius rb), fused with a
// fillet of size `blend`. `sole`: instead cuts the body flat below a.y, within ra of `a`.
struct Flesh {
    Vec3 a, b;
    double ra = 0, rb = 0, blend = 0;
    bool sole = false;
};

namespace sculpt {

inline Vec3 go(const Vec3& p, const Vec3& d, double k) { return {p[0] + d[0]*k, p[1] + d[1]*k, p[2] + d[2]*k}; }
inline Vec3 blend3(const Vec3& a, const Vec3& b, double t) { return {a[0] + (b[0] - a[0])*t, a[1] + (b[1] - a[1])*t, a[2] + (b[2] - a[2])*t}; }
inline double norm3d(const Vec3& a) { return std::sqrt(a[0]*a[0] + a[1]*a[1] + a[2]*a[2]); }
inline Vec3 unitOf(const Vec3& a) { const double l = norm3d(a); return l > 0 ? Vec3{a[0]/l, a[1]/l, a[2]/l} : Vec3{0, 0, 1}; }
inline Vec3 crossed(const Vec3& a, const Vec3& b) { return {a[1]*b[2] - a[2]*b[1], a[2]*b[0] - a[0]*b[2], a[0]*b[1] - a[1]*b[0]}; }
inline double axisLength(const Part& p) {
    double l = 0;
    for (size_t i = 0; i + 1 < p.points.size(); ++i) l += norm3d({p.points[i+1][0] - p.points[i][0], p.points[i+1][1] - p.points[i][1], p.points[i+1][2] - p.points[i][2]});
    return l;
}
// Piecewise linear curve through (x, y) knots, x rising.
template <size_t N>
double curve(const double (&k)[N][2], double x) {
    for (size_t i = 1; i < N; ++i)
        if (x <= k[i][0]) {
            const double t = std::clamp((x - k[i-1][0])/(k[i][0] - k[i-1][0]), 0., 1.), s = t*t*(3 - 2*t);
            return k[i-1][1] + (k[i][1] - k[i-1][1])*s;
        }
    return k[N-1][1];
}
// Direction in the plane of travel: pitch above the horizon, +z forward.
inline Vec3 heading(double degrees) { const double r = degrees*PI/180; return {0, std::sin(r), std::cos(r)}; }

// What the plan is, read once.
struct Build {
    bool vertebrate = false;   // bones inside: skull, sockets and muscle make sense
    bool upright = false;      // stands on legs under the trunk (level trunk, four legs or more, or two)
    bool biped = false;        // upright on one pair of legs, the trunk balanced over them
    bool sprawled = false;     // legs out to the sides, belly low: lizards, newts
    bool scaly = false;        // a reptile's skull, tail and feet; no ears
    bool winged = false;
    bool hoofed = false;       // long neck or horns: a plant eater on hooves; else paws
    int neck = -1, head = -1, tail = -1;
    std::vector<int> legs, eyes, horns;
    double W = 0, R = 0;       // the trunk's largest half width and half depth
};

inline Build read(const Plan& plan) {
    Build b;
    if (plan.parts.empty() || plan.parts.front().plant || plan.parts.front().role != "body" || plan.parts.front().points.size() < 4) return b;
    const Part& body = plan.parts.front();
    for (const auto& r : body.radii) b.W = std::max(b.W, r[0]), b.R = std::max(b.R, r[1]);
    const Vec3 f = unitOf({body.points.back()[0] - body.points.front()[0], body.points.back()[1] - body.points.front()[1], body.points.back()[2] - body.points.front()[2]});
    bool wings = false, organs = false;
    for (size_t i = 1; i < plan.parts.size(); ++i) {
        const Part& p = plan.parts[i];
        wings |= p.role == "wing";
        organs |= p.role == "plate" || p.role == "membrane" || p.role == "tentacle";
        if (p.role == "neck" && p.parent == 0) b.neck = int(i);
        if (p.role == "head" && b.head < 0) b.head = int(i);
        if (p.role == "tail" && p.parent == 0 && p.points.size() > 2 && p.points.front() == body.points.front()) b.tail = int(i);
        if (p.role == "limb" && p.parent == 0 && p.points.size() == 5) b.legs.push_back(int(i));
        if (p.role == "sensor" && b.head >= 0 && p.parent == b.head && p.points.size() == 2) b.eyes.push_back(int(i));
        if ((p.role == "antenna" || p.role == "horn") && b.head >= 0 && p.parent == b.head) b.horns.push_back(int(i));
    }
    const auto& c = body.cover;
    b.vertebrate = c == "fur" || c == "scales" || c == "feathers" || c == "skin";
    b.winged = wings;
    b.scaly = c == "scales";
    const bool walks = b.vertebrate && !wings && !organs && !b.legs.empty() && b.legs.size()%2 == 0 && f[2] > .85 && b.head >= 0;
    if (walks) {
        const auto& q = plan.parts[size_t(b.legs.front())].points;   // a sprawled leg reaches out as much as down
        const double out = std::fabs(q.back()[0] - q.front()[0]), down = q.front()[1] - q.back()[1];
        b.sprawled = b.legs.size() >= 4 && out > .55*down;
    }
    b.upright = walks && !b.sprawled;
    b.biped = b.upright && b.legs.size() == 2;
    const double trunk = axisLength(body);
    b.hoofed = !b.scaly && !b.sprawled && (!b.horns.empty() || (b.neck >= 0 && axisLength(plan.parts[size_t(b.neck)]) > .3*trunk));
    return b;
}

// Frame and section of the head at fraction s of its axis.
struct Skull {
    Vec3 base, fwd, up, lat;
    double L = 0;
    const Part* part = nullptr;
    explicit Skull(const Part& head) : part(&head) {
        base = head.points.front();
        L = norm3d({head.points.back()[0] - base[0], head.points.back()[1] - base[1], head.points.back()[2] - base[2]});
        fwd = unitOf({head.points.back()[0] - base[0], head.points.back()[1] - base[1], head.points.back()[2] - base[2]});
        lat = {1, 0, 0};
        up = unitOf(crossed(fwd, lat));
    }
    Vec2 section(double s) const {
        const double x = std::clamp(s, 0., 1.)*double(part->points.size() - 1);
        const size_t i = std::min(size_t(x), part->points.size() - 2);
        const double t = x - double(i);
        return {part->radii[i][0] + (part->radii[i+1][0] - part->radii[i][0])*t, part->radii[i][1] + (part->radii[i+1][1] - part->radii[i][1])*t};
    }
    // The point (x half widths to the side, y half depths up) of the section at s.
    Vec3 at(double s, double x, double y) const {
        const Vec2 r = section(s);
        return go(go(go(base, fwd, s*L), lat, x*r[0]), up, y*r[1]);
    }
};

}  // namespace sculpt

// Distance to the body fused with its flesh, given the bare body's distance d at p.
inline double fuse(const std::vector<Flesh>& flesh, const Vec3& p, double d) {
    for (const auto& f : flesh) {
        if (f.sole) continue;
        const Vec3 ab{f.b[0] - f.a[0], f.b[1] - f.a[1], f.b[2] - f.a[2]}, ap{p[0] - f.a[0], p[1] - f.a[1], p[2] - f.a[2]};
        const double l2 = ab[0]*ab[0] + ab[1]*ab[1] + ab[2]*ab[2];
        const double t = l2 > 0 ? std::clamp((ap[0]*ab[0] + ap[1]*ab[1] + ap[2]*ab[2])/l2, 0., 1.) : 0.;
        const Vec3 e{ap[0] - ab[0]*t, ap[1] - ab[1]*t, ap[2] - ab[2]*t};
        const double c = std::sqrt(e[0]*e[0] + e[1]*e[1] + e[2]*e[2]) - (f.ra + (f.rb - f.ra)*t);
        const double k = f.blend, h = std::max(k - std::fabs(d - c), 0.);
        d = std::min(d, c) - (k > 0 ? h*h/(4*k) : 0);
    }
    for (const auto& f : flesh) {
        if (!f.sole) continue;
        const double x = p[0] - f.a[0], z = p[2] - f.a[2];
        if (x*x + z*z < f.ra*f.ra && p[1] < f.a[1] + f.ra) d = std::max(d, f.a[1] - p[1]);
    }
    return d;
}

// Jaw, cheeks, brows, nose and brain case of a head pose() has shaped.
inline std::vector<Flesh> skullFlesh(const Plan& plan, const sculpt::Build& b) {
    using namespace sculpt;
    std::vector<Flesh> out;
    auto add = [&](const Vec3& a, const Vec3& c, double ra, double rb, double blend) { out.push_back({a, c, ra, rb, blend, false}); };
    const Part& head = plan.parts[size_t(b.head)];
    if (head.points.size() == 7) {
        const Skull sk(head);
        const double w = head.radii[2][0], h = head.radii[2][1], L = sk.L;
        auto at = [&](double s, double x, double y) { return go(go(go(sk.base, sk.fwd, s*L), sk.lat, x), sk.up, y); };
        for (int e : {-1, 1}) {
            add(at(.20, e*.42*w, -.42*h), at(.80, e*.16*w, -.22*h), .46*h, .22*h, .25*h);   // jaw
            add(at(.24, e*.52*w, -.12*h), at(.40, e*.45*w, -.10*h), .50*w, .40*w, .25*w);    // cheek
            add(at(.30, e*.56*w, .56*h), at(.42, e*.50*w, .46*h), .26*w, .20*w, .20*w);      // brow
        }
        add(at(.96, 0, .10*h), at(1.02, 0, .04*h), .36*w, .32*w, .15*w);                      // nose pad
        if (b.upright && !b.scaly) add(at(.06, 0, .30*h), at(.30, 0, .32*h), .62*h, .60*h, .3*h);         // cranium
    }
    return out;
}

// Swimmers and flyers: one spindle from snout to tail root instead of a ball on a stalk; fins on the
// midline stand on the midline and feathers close into a sheet.
inline void streamline(Plan& plan, const sculpt::Build& b) {
    using namespace sculpt;
    Part& body = plan.parts.front();
    Part& head = plan.parts[size_t(b.head)];
    const size_t n = body.points.size(), hn = head.points.size();
    const bool fish = b.legs.empty() && !b.winged;
    double hw = 0, hh = 0;
    for (const auto& r : head.radii) hw = std::max(hw, r[0]), hh = std::max(hh, r[1]);
    // Where the trunk meets the neck, or the head itself.
    const Vec2 shoulder = fish ? Vec2{.90*b.W, .88*b.R} : Vec2{.62*b.W, .60*b.R};
    for (size_t i = 0; i < n; ++i) {
        const double t = double(i)/double(n - 1);
        if (t <= .6) continue;
        const double u = (t - .6)/.4, k = 1 - u*u;
        for (int a = 0; a < 2; ++a) {
            const double big = a ? b.R : b.W;
            body.radii[i][size_t(a)] = shoulder[size_t(a)] + (big - shoulder[size_t(a)])*k;
        }
    }
    if (fish && b.neck < 0) {
        for (size_t i = 0; i < hn; ++i) {
            const double t = double(i)/double(hn - 1), k = std::sqrt(std::max(0., 1 - .93*std::pow(t, 1.7)));
            head.radii[i] = {shoulder[0]*k, shoulder[1]*(.10 + .90*k)*.98};
        }
    } else if (b.neck >= 0) {
        Part& neck = plan.parts[size_t(b.neck)];
        const size_t m = neck.points.size();
        const Vec2 join{.86*hw, .86*hh};
        for (size_t k = 0; k < m; ++k) {
            const double t = double(k)/double(m - 1), w = t*t*(3 - 2*t);
            neck.radii[k] = {shoulder[0] + (join[0] - shoulder[0])*w, shoulder[1] + (join[1] - shoulder[1])*w};
        }
        if (hn == 5) {
            static const double p[5] = {.88, 1.0, .98, .82, .48};
            for (size_t i = 0; i < hn; ++i) head.radii[i] = {hw*p[i], hh*p[i]};
        }
    }
    for (auto& p : plan.parts) {
        if (p.role == "feather" && p.parent >= 0 && plan.parts[size_t(p.parent)].role == "wing") {
            // Primaries: as wide as their spacing asks, blunt at the tip.
            p.radii.front()[0] *= 1.5;
            p.radii.back()[0] = .75*p.radii.front()[0];
        }
        if (p.role != "fin" || p.parent != 0 || p.points.size() < 2) continue;
        const Vec3 root = p.points.front(), tip = p.points.back();
        const bool paired = std::any_of(plan.parts.begin(), plan.parts.end(), [&](const Part& q) {
            return &q != &p && q.role == "fin" && q.points.size() == p.points.size() &&
                   std::fabs(q.points.back()[0] + tip[0]) < 1e-9 && std::fabs(q.points.back()[1] - tip[1]) < 1e-9 && std::fabs(tip[0]) > 1e-9;
        });
        if (paired || !fish) continue;
        // A median fin: planned a little off the axis (the plan keeps clear of its section rays).
        const double side = root[1] >= 0 ? 1 : -1;
        size_t near = 0;
        for (size_t i = 1; i < n; ++i) if (std::fabs(body.points[i][2] - root[2]) < std::fabs(body.points[near][2] - root[2])) near = i;
        const double top = body.points[near][1] + side*.80*body.radii[near][1];
        const bool caudal = root[2] < body.points[n/6][2];
        for (size_t k = 0; k < p.points.size(); ++k) {
            p.points[k][0] = 0;
            if (!caudal) p.points[k][1] += top - root[1];
        }
        p.radii.front()[1] = std::max(p.radii.front()[1], (caudal ? .7 : 1.)*p.radii[1][1]);
    }
}

// Claws and toes the plan hung on a leg follow its new foot, fanned about `ahead`.
inline void claws(Plan& plan, int leg, const Vec3& ahead, double foot) {
    using namespace sculpt;
    const Vec3 toe = plan.parts[size_t(leg)].points.back(), f = unitOf(ahead), across = unitOf(crossed({0, 1, 0}, f));
    std::vector<Part*> digits;
    for (auto& p : plan.parts) if (p.role == "digit" && p.parent == leg && p.points.size() >= 2) digits.push_back(&p);
    for (size_t i = 0; i < digits.size(); ++i) {
        Part& p = *digits[i];
        const double a = digits.size() > 1 ? 2*double(i)/double(digits.size() - 1) - 1 : 0, l = std::max(axisLength(p), 2.4*foot);
        const Vec3 d = unitOf(go(f, across, .6*a));
        for (size_t k = 0; k < p.points.size(); ++k) p.points[k] = go(toe, d, l*double(k)/double(p.points.size() - 1));
    }
}

// Legs of a lizard: thigh and upper arm out to the sides, shank and forearm down, a flat foot with
// its toes ahead and out. The thigh drops as far as the belly needs to clear the ground.
inline void sprawl(Plan& plan, const sculpt::Build& b) {
    using namespace sculpt;
    const Part& body = plan.parts.front();
    const double trunk = axisLength(body);
    static const double share[4] = {.36, .36, .14, .14};
    for (int i : b.legs) {
        Part& p = plan.parts[size_t(i)];
        const bool hind = p.points[2][2] < p.points[0][2];
        const int side = p.points.back()[0] < 0 ? -1 : 1;
        const double L = axisLength(p), t = std::clamp((p.points[0][2] - body.points.front()[2])/std::max(trunk, 1e-9), 0., 1.);
        const size_t k = std::min(size_t(t*double(body.points.size() - 1) + .5), body.points.size() - 1);
        const double foot = std::min(p.radii[3][0], .13*L);   // a digger's stout short legs stay legs
        const Vec3 root{side*.55*body.radii[k][0], body.points[k][1] - .30*b.R, p.points[0][2]};
        // Reach below the hip for a thigh `drop` degrees under the horizon, foot sloping 14 degrees.
        auto reach = [&](double drop) { return L*(share[0]*std::sin(drop*PI/180) + share[1]*.95 + share[2]*.24) + foot; };
        const double want = .82*b.R;   // hip to belly .70 R, and a little air
        double lo = 6, hi = 46;   // steeper, and the gait (MorphGait.h) would take the thigh into the plane of the foot
        for (int it = 0; it < 24; ++it) { const double m = (lo + hi)/2; (reach(m) < want ? lo : hi) = m; }
        const double a = hi*PI/180, z = hind ? .42 : -.38;
        p.points[0] = root;
        p.points[1] = go(root, unitOf({side*std::cos(a), -std::sin(a)*std::sqrt(1 + z*z), z*std::cos(a)}), L*share[0]);
        p.points[2] = go(p.points[1], unitOf({side*.16, -.95, hind ? -.27 : .27}), L*share[1]);
        p.points[3] = go(p.points[2], unitOf({side*.42, -.24, .88}), L*share[2]);
        p.points[4] = go(p.points[3], unitOf({side*.42, 0, .90}), L*share[3]);
        const double r = std::min(.42*b.R, .30*L);
        p.radii = {{std::max(r, 1.5*foot), std::max(r, 1.5*foot)}, {std::max(.40*r, 1.25*foot), std::max(.40*r, 1.25*foot)}, {1.05*foot, 1.05*foot}, {1.05*foot, .85*foot}, {.95*foot, .65*foot}};
        claws(plan, i, {side*.42, -.10, .90}, foot);
    }
}

// Posture and skull: see the header. Leaves plants, hard shells' legs, flyers' and swimmers' trunks alone.
inline void pose(Plan& plan) {
    using namespace sculpt;
    const Build b = read(plan);
    if (b.head < 0) return;
    Part& body = plan.parts.front();
    const Vec3 oldTip = plan.parts[size_t(b.head)].points.back();
    const Vec3 oldAxis = unitOf({oldTip[0] - plan.parts[size_t(b.head)].points.front()[0], oldTip[1] - plan.parts[size_t(b.head)].points.front()[1], oldTip[2] - plan.parts[size_t(b.head)].points.front()[2]});
    if (std::fabs(oldAxis[1]) > .75) return;   // a periscope or a bell has no face
    if (b.upright) {
        // Trunk: level back with withers, deep chest, tucked loin, rounded rump.
        static const double wide[][2] = {{0, .46}, {.1, .74}, {.22, .90}, {.36, .86}, {.55, .98}, {.7, .96}, {.84, .82}, {.93, .66}, {1, .48}};
        static const double hoofDeep[][2] = {{0, .50}, {.1, .78}, {.22, .90}, {.36, .92}, {.55, 1.04}, {.7, 1.08}, {.84, 1.0}, {.93, .82}, {1, .60}};
        static const double pawDeep[][2] = {{0, .48}, {.1, .74}, {.22, .84}, {.36, .80}, {.55, .92}, {.7, 1.06}, {.84, .98}, {.93, .80}, {1, .58}};
        // Two legs: heaviest over the hips, light in front, running out into the tail behind.
        static const double pairWide[][2] = {{0, .40}, {.2, .70}, {.42, 1.0}, {.62, .92}, {.8, .80}, {.93, .60}, {1, .46}};
        static const double pairDeep[][2] = {{0, .42}, {.2, .72}, {.42, 1.0}, {.62, 1.02}, {.8, .90}, {.93, .68}, {1, .52}};
        static const double back[][2] = {{0, .72}, {.1, .90}, {.22, .98}, {.45, .92}, {.65, .95}, {.8, 1.04}, {.9, 1.02}, {1, .92}};
        const size_t n = body.points.size();
        for (size_t i = 0; i < n; ++i) {
            const double t = double(i)/double(n - 1), deep = b.biped ? curve(pairDeep, t) : b.hoofed ? curve(hoofDeep, t) : curve(pawDeep, t);
            body.radii[i] = {b.W*(b.biped ? curve(pairWide, t) : curve(wide, t)), b.R*deep};
            body.points[i][1] += b.R*(b.biped ? .5*(1 - deep) : curve(back, t) - deep);
        }
    }
    // Neck: rises from the chest and bows over to the head.
    Vec3 root = body.points.back();
    if (b.neck >= 0) {
        Part& neck = plan.parts[size_t(b.neck)];
        const double L = axisLength(neck), share = L/std::max(axisLength(body), 1e-9);
        if (b.upright && neck.points.size() == 5) {
            const double lift = std::clamp(18 + 75*share, 18., 58.);
            static const double bow[4] = {.75, 1.05, .95, .4};
            neck.points[0] = root;
            for (size_t k = 0; k < 4; ++k) neck.points[k+1] = go(neck.points[k], heading(lift*bow[k]), L/4);
        }
        root = neck.points.back();
    }
    // Skull.
    Part& head = plan.parts[size_t(b.head)];
    if (b.vertebrate && (b.upright || b.sprawled || (b.scaly && !b.winged && b.legs.size() >= 4))) {
        const double L = axisLength(head), pitch = b.upright ? (b.hoofed ? -28. : -10.) : 0.;
        double w0 = 0, h0 = 0;
        for (const auto& r : head.radii) w0 = std::max(w0, r[0]), h0 = std::max(h0, r[1]);
        static const double at[7] = {0, .14, .30, .46, .64, .83, 1};
        static const double hoofW[7] = {.80, 1.0, 1.0, .80, .58, .52, .46}, hoofH[7] = {.84, 1.0, .98, .82, .63, .52, .42};
        static const double pawW[7] = {.82, 1.02, 1.0, .74, .55, .50, .42}, pawH[7] = {.86, 1.0, .96, .74, .56, .50, .40};
        static const double lizW[7] = {.80, 1.0, 1.04, .92, .74, .58, .42}, lizH[7] = {.90, 1.0, .98, .82, .64, .50, .36};
        const bool lizard = !b.upright || b.scaly;   // the skull; a scaly walker on straight legs has it too
        w0 = std::min(w0, (lizard ? .44 : b.hoofed ? .28 : .38)*L);
        h0 = std::min(h0, (lizard ? .33 : b.hoofed ? .34 : .39)*L);
        const Vec3 d = !b.upright ? oldAxis : heading(pitch);
        head.points.clear();
        head.radii.clear();
        for (int i = 0; i < 7; ++i) {
            head.points.push_back(i == 0 ? root : go(root, d, L*at[i]));
            head.radii.push_back({w0*(lizard ? lizW : b.hoofed ? hoofW : pawW)[i], h0*(lizard ? lizH : b.hoofed ? hoofH : pawH)[i]});
        }
        if (!b.upright) {   // trunk, neck and tail in one line
            const size_t n = body.radii.size();
            for (size_t i = 0; i < n; ++i) {
                const double t = double(i)/double(n - 1), u = std::max(t > .6 ? (t - .6)/.4 : (.35 - t)/.35, 0.), end = t > .6 ? .56 : .50;
                body.radii[i] = {b.W*(1 - (1 - end)*u*u*(3 - 2*u)), b.R*(1 - (1 - end)*u*u*(3 - 2*u))};
            }
            if (b.neck >= 0) plan.parts[size_t(b.neck)].radii.front() = body.radii.back();
            if (b.tail >= 0) {
                auto& tail = plan.parts[size_t(b.tail)].radii;
                for (size_t i = 0; i < tail.size(); ++i) {
                    const double k = std::pow(1 - .97*double(i)/double(tail.size() - 1), 1.15);
                    tail[i] = {body.radii[0][0]*k, body.radii[0][1]*k};
                }
            }
        }
        // The neck ends in the skull's own section.
        if (b.neck >= 0) {
            Part& neck = plan.parts[size_t(b.neck)];
            const size_t n = neck.points.size();
            const Vec2 r0 = b.upright ? body.radii.back() : neck.radii.front(), r1 = head.radii.front();
            for (size_t k = 0; k < n; ++k) {
                const double t = std::pow(double(k)/double(n - 1), .75);
                neck.radii[k] = {r0[0] + (r1[0]*1.02 - r0[0])*t, r0[1] + (r1[1]*1.05 - r0[1])*t};
            }
        }
    }
    else if (b.vertebrate) streamline(plan, b);
    // Eyes on both sides of the skull (a plan only says how many and how big), horns behind them.
    // The stations above are not evenly spaced: sections are read by index, so place by index too.
    const Skull sk(head);
    const bool face = head.points.size() == 7;
    const double cs = face ? .40 : .50;   // eye station along the axis
    auto section = [&](double s) {   // radii at a true axis fraction
        for (size_t i = 1; i < head.points.size(); ++i) {
            const Vec3 e{head.points[i][0] - sk.base[0], head.points[i][1] - sk.base[1], head.points[i][2] - sk.base[2]};
            const double x1 = norm3d(e)/sk.L;
            if (s <= x1 || i + 1 == head.points.size()) {
                const double x0 = norm3d({head.points[i-1][0] - sk.base[0], head.points[i-1][1] - sk.base[1], head.points[i-1][2] - sk.base[2]})/sk.L;
                const double t = std::clamp((s - x0)/std::max(x1 - x0, 1e-9), 0., 1.);
                return Vec2{head.radii[i-1][0] + (head.radii[i][0] - head.radii[i-1][0])*t, head.radii[i-1][1] + (head.radii[i][1] - head.radii[i-1][1])*t};
            }
        }
        return head.radii.back();
    };
    auto onSkull = [&](double s, double angle, int side) {   // surface point and its outward direction
        const Vec2 r = section(s);
        const double c = std::cos(angle), z = std::sin(angle);
        const Vec3 p = go(go(go(sk.base, sk.fwd, s*sk.L), sk.lat, side*c*r[0]), sk.up, z*r[1]);
        const Vec3 nrm = unitOf(go(go({0, 0, 0}, sk.lat, side*c/std::max(r[0], 1e-9)), sk.up, z/std::max(r[1], 1e-9)));
        return std::pair<Vec3, Vec3>{p, nrm};
    };
    const auto flesh = b.vertebrate ? skullFlesh(plan, b) : std::vector<Flesh>{};
    const size_t eyes = b.eyes.size();
    if (eyes >= 1 && eyes <= 8) {
        for (size_t i = 0; i < eyes; ++i) {
            Part& e = plan.parts[size_t(b.eyes[i])];
            const bool middle = eyes%2 == 1 && i + 1 == eyes;
            const int side = i%2 ? -1 : 1;
            const double s = std::max(.12, cs - .13*double(i/2));
            const double angle = middle ? PI/2 : face ? (b.hoofed ? .42 : .60) : .30;
            auto [p, d] = onSkull(s, angle, side);
            if (!middle && face && !b.hoofed) d = unitOf(go(d, sk.fwd, .55));   // hunters look ahead
            for (int step = 0; step < 3; ++step)   // out of the cheek and brow
                if (const double under = fuse(flesh, p, 1e9); under < 0) p = go(p, d, -under);
            double r = std::max(e.radii.front()[0], e.radii.front()[1]);
            if (face) r = std::min(r, (b.hoofed ? .070 : .062)*sk.L);
            e.points = {go(p, d, -.70*r), go(p, d, .25*r)};
            e.radii = {{r, r}, {r*.9, r*.9}};
        }
    }
    for (size_t i = 0; i < b.horns.size() && face; ++i) {
        Part& h = plan.parts[size_t(b.horns[i])];
        const int side = h.points.front()[0] > 1e-9 ? 1 : h.points.front()[0] < -1e-9 ? -1 : 0;
        const auto [p, d] = onSkull(b.horns.size() > 2 ? .10 + .12*double(i/2) : .20, side ? 1.05 : PI/2, side ? side : 1);
        const double r = std::max(h.radii.front()[0], h.radii.front()[1]);
        const Vec3 from = h.points.front(), to = go(p, d, -.6*r);
        // Turn with the head: out and up as planned, but swept back over the neck.
        for (auto& q : h.points) {
            const Vec3 v{q[0] - from[0], q[1] - from[1], q[2] - from[2]};
            q = {to[0] + v[0], to[1] + v[1], to[2] - v[2]*.9};
        }
        for (auto& q : h.radii) q = {q[0]*1.35, q[1]*1.35};
    }
    if (!b.upright && !b.sprawled) return;
    // Ears (added last: the references above point into the part list).
    std::vector<Part> added;
    bool ears = false;
    for (const auto& p : plan.parts) ears |= p.role == "flap" && p.parent == b.head;
    if (!ears && !b.scaly && !b.sprawled)
        for (int side : {-1, 1}) {
            const auto [p, d] = onSkull(.07, b.hoofed ? .62 : .95, side);
            const double l = (b.hoofed ? .46 : .34)*sk.L;
            const Vec3 dir = unitOf(b.hoofed ? Vec3{side*.80, .52, -.28} : Vec3{side*.42, .88, -.10});
            const Vec3 look = unitOf(Vec3{side*.45, .05, .9});   // the open side
            const Vec3 across = unitOf(crossed(dir, look));
            Part ear;
            ear.id = "a" + std::to_string(plan.parts.size() + added.size());
            ear.parent = b.head;
            ear.color = head.color;
            ear.cover = head.cover;
            ear.role = "flap";
            ear.up = across;
            static const double w[6] = {.16, .25, .28, .24, .15, .05};
            for (int k = 0; k < 6; ++k) {
                const double t = k/5.;
                Vec3 q = go(go(p, d, -.03*sk.L), dir, l*t);
                q = go(q, look, .10*l*t*t);
                ear.points.push_back(q);
                ear.radii.push_back({l*w[k]*(b.hoofed ? .9 : 1.15), l*(.085 - .05*t)});
            }
            added.push_back(std::move(ear));
        }
    if (b.sprawled) { sprawl(plan, b); return; }
    // Legs: under the trunk, hind ones folded, fore ones straight. Lengths of whole legs stay.
    // All soles on one level: the leg pair that would hang lower folds a little more.
    static const double share[4] = {.27, .30, .28, .15};
    std::vector<double> drop;
    struct Set { Part* p; bool hind; int side; double L; Vec3 root; };
    std::vector<Set> set;
    for (int i : b.legs) {
        Part& p = plan.parts[size_t(i)];
        Set s{&p, p.points[2][2] < p.points[0][2], p.points.back()[0] < 0 ? -1 : 1, axisLength(p), {}};
        const double L = axisLength(body), t = std::clamp((p.points[0][2] - body.points.front()[2])/std::max(L, 1e-9), 0., 1.);
        const size_t k = std::min(size_t(t*double(body.points.size() - 1) + .5), body.points.size() - 1);
        s.root = {s.side*.56*body.radii[k][0], body.points[k][1] - (s.hind ? .22 : .30)*b.R, p.points[0][2] + (s.hind ? -.02 : .04)*L};
        set.push_back(s);
    }
    auto pitches = [&](bool hind, double fold, double out[4]) {   // from straight down, + forward (degrees)
        static const double h[4] = {24, -40, -4, 30}, f[4] = {-24, 5, 1, 28};
        for (int k = 0; k < 4; ++k) out[k] = (hind ? h : f)[k]*fold;
    };
    auto reach = [&](const Set& s, double fold) {
        double a[4], y = 0;
        pitches(s.hind, fold, a);
        for (int k = 0; k < 4; ++k) y += s.L*share[k]*std::cos(a[k]*PI/180);
        return s.root[1] - y;
    };
    double floor = -INFINITY;
    for (const auto& s : set) floor = std::max(floor, reach(s, 1));
    for (const auto& s : set) {
        double lo = 1, hi = 1.6;
        for (int it = 0; it < 24; ++it) { const double m = (lo + hi)/2; (reach(s, m) < floor ? lo : hi) = m; }
        double a[4];
        pitches(s.hind, lo, a);
        Part& p = *s.p;
        const double foot = p.radii[3][0], footZ = p.radii[3][1];   // the plan's shank
        p.points[0] = s.root;
        p.points[0][1] += std::max(floor - reach(s, lo), 0.);   // what folding cannot take up, the hip does
        for (int k = 0; k < 4; ++k) {
            const double r = a[k]*PI/180, in = k == 0 ? .04 : -.03;   // knees a touch out, feet a touch in
            p.points[size_t(k) + 1] = go(p.points[size_t(k)], unitOf({s.side*in, -std::cos(r), std::sin(r)}), s.L*share[k]);
        }
        p.radii = {{.30*b.R, .40*b.R}, {std::max(.15*b.R, 1.2*foot), std::max(.19*b.R, 1.2*footZ)}, {1.12*foot, 1.25*footZ}, {foot, 1.08*footZ}, {1.1*foot, 1.15*footZ}};
        claws(plan, int(&p - plan.parts.data()), {0, -.25, 1}, foot);
    }
    if (b.tail >= 0) {
        Part& t = plan.parts[size_t(b.tail)];
        const bool thick = b.scaly || b.biped;   // the trunk runs out into it: a counterweight
        const double L = axisLength(t), r0 = thick ? std::min(body.radii.front()[1], .45*L) : std::min(.20*b.R, .22*L);
        const size_t n = t.points.size();
        t.points[0] = body.points.front();
        for (size_t k = 0; k < n; ++k) {
            const double u = double(k)/double(n - 1);
            const double r = r0*(thick ? 1 - .95*std::pow(u, .8) : 1 - .72*u);
            t.radii[k] = {r, r};
            if (k == 0) continue;
            const double pitch = thick ? -14 + 10*u : b.hoofed ? -30 - 45*u : -48 + 40*u;   // below the horizon, to the rear
            const double a = pitch*PI/180;
            t.points[k] = go(t.points[k-1], {0, std::sin(a), -std::cos(a)}, L/double(n - 1));
        }
    }
    for (auto& e : added) plan.parts.push_back(std::move(e));
}

// Flesh for a posed plan (fleshOut in MorphAnatomy.h). Empty for bodies without bones.
inline std::vector<Flesh> muscles(const Plan& plan) {
    using namespace sculpt;
    std::vector<Flesh> out;
    const Build b = read(plan);
    if (!b.vertebrate || b.head < 0) return out;
    out = skullFlesh(plan, b);
    auto add = [&](const Vec3& a, const Vec3& c, double ra, double rb, double blend) { out.push_back({a, c, ra, rb, blend, false}); };
    if (b.sprawled) {
        double from = INFINITY, to = -INFINITY;   // the grid of BlendOptions::cells over the body's length
        for (const auto& p : plan.parts) for (const auto& q : p.points) from = std::min(from, q[2]), to = std::max(to, q[2]);
        const double cell = (to - from)/120;
        for (int i : b.legs) {
            const Part& p = plan.parts[size_t(i)];
            const auto& q = p.points;
            const double thin = p.radii[2][0], r = p.radii[0][0], x = q[0][0];
            const double L = axisLength(p);
            add({.55*x, q[0][1] + .25*b.R, q[0][2]}, blend3(q[0], q[1], .75), 1.05*r, .62*r, .35*r);               // thigh, upper arm
            add(blend3(q[1], q[2], .08), blend3(q[1], q[2], .60), std::max(.46*r, 1.25*thin), 1.05*thin, .6*thin);   // calf, forearm
            add(q[2], go(q[2], {0, -1, -.2}, .3*thin), 1.15*thin, 1.05*thin, .5*thin);                                // ankle
            const Vec3 ahead = unitOf({q[4][0] - q[3][0], 0, q[4][2] - q[3][2]}), across = unitOf(crossed({0, 1, 0}, ahead));
            // Long toes, the middle ones longest: five, or three where five would run together on the
            // mesher's grid (a toe needs a little more than a cell of radius).
            const double tip = std::max(.28*thin, 1.35*cell), base = std::max(.46*thin, 1.45*cell);
            const int toes = .30*L*.42 > 3.0*tip ? 5 : 3;
            for (int e = 0; e < toes; ++e) {
                const double a = 2.*e/(toes - 1) - 1;
                const Vec3 from = go(go(q[3], across, .6*a*thin), {0, -1, 0}, .25*thin);
                const Vec3 to = go(from, unitOf(go(ahead, across, .85*a)), L*(.30 - .07*a*a));
                add(from, {to[0], to[1] - .15*thin, to[2]}, base, tip, .15*thin);
            }
        }
        return out;
    }
    if (!b.upright) return out;
    const Part& body = plan.parts.front();
    const double R = b.R, W = b.W;
    // Breast: from between the fore legs up to the throat.
    if (b.neck >= 0) {
        const Part& neck = plan.parts[size_t(b.neck)];
        const Vec3 e = body.points.back();
        add({0, e[1] - .42*R, e[2] - .50*R}, go(neck.points[1], {0, -1, 0}, .25*neck.radii[1][1]), .36*R, .62*neck.radii[1][0], .40*R);
        add({0, body.points[body.points.size()*4/5][1] + .45*R, body.points[body.points.size()*4/5][2]}, go(neck.points[2], {0, 1, 0}, .3*neck.radii[2][1]), .38*R, .60*neck.radii[2][0], .45*R);   // crest
    }
    for (int i : b.legs) {
        const Part& p = plan.parts[size_t(i)];
        const auto& q = p.points;
        const bool hind = q[1][2] > q[0][2];
        const int side = q[0][0] < 0 ? -1 : 1;
        const double thin = p.radii[3][0], x = q[0][0];
        const Vec3 rear{0, .15, -1};
        if (hind) {
            add({x*.72, q[0][1] + .52*R, q[0][2] + .10*R}, {x*1.02, q[0][1] - .05*R, q[0][2] - .12*R}, .40*R, .40*R, .22*R);   // croup and buttock
            add({x*.98, q[0][1] - .05*R, q[0][2] + .06*R}, go(q[1], {0, 0, 1}, .02*R), .40*R, .17*R, .18*R);                 // thigh
            add(go(q[0], {0, -.4, -1}, .22*R), go(blend3(q[1], q[2], .35), rear, .06*R), .30*R, .11*R, .16*R);                // hamstrings
            add(go(blend3(q[1], q[2], .10), rear, .05*R), go(blend3(q[1], q[2], .62), rear, .03*R), .15*R, .065*R, .08*R);       // calf
            add(go(q[2], {0, .8, -1}, 1.1*thin), go(q[2], {0, -.6, -.2}, .8*thin), .80*thin, .85*thin, .6*thin);           // heel bone
        } else {
            add({x*.62, q[0][1] + .80*R, q[0][2] - .20*R}, {x*1.05, q[0][1] - .02*R, q[0][2] + .10*R}, .26*R, .30*R, .42*R);    // shoulder blade
            add({x*1.02, q[0][1] + .30*R, q[0][2] - .34*R}, go(q[1], {0, 0, -1}, .05*R), .26*R, .12*R, .16*R);                // triceps
            add(go(q[1], {0, 0, 1}, .02*R), blend3(q[1], q[2], .55), .145*R, .072*R, .08*R);                                     // forearm
            add(go(q[2], {0, 1, .15}, .5*thin), go(q[2], {0, -1, .1}, .5*thin), 1.12*thin, 1.05*thin, .5*thin);            // wrist
        }
        add(q[3], go(q[3], rear, .35*thin), 1.10*thin, .95*thin, .5*thin);                                                    // fetlock
        const Vec3 toe = unitOf({q[4][0] - q[3][0], q[4][1] - q[3][1], q[4][2] - q[3][2]});
        const double sole = q[4][1] - 1.1*thin;
        (void)side; (void)W;
        if (b.hoofed && !b.biped) {
            const Vec3 bottom{q[4][0], sole + .2*thin, q[4][2] + .55*thin};
            for (int e : {-1, 1}) add(go(go(q[4], toe, -1.4*thin), {1, 0, 0}, e*.35*thin), go(bottom, {1, 0, 0}, e*.52*thin), .75*thin, 1.05*thin, .25*thin);
        } else {
            const Vec3 pad{q[4][0], sole + .85*thin, q[4][2]};
            add(go(pad, {0, 0, 1}, -.5*thin), go(pad, {0, 0, 1}, 1.1*thin), 1.15*thin, 1.15*thin, .6*thin);
            for (int e = 0; e < 4; ++e) {
                const double a = (e - 1.5)/1.5;
                add(go(pad, unitOf({a*.7, 0, 1}), 1.3*thin), {pad[0] + a*1.35*thin, pad[1] - .15*thin, pad[2] + (2.75 - .5*a*a)*thin}, .62*thin, .60*thin, .15*thin);
            }
        }
        out.push_back({{q[4][0], sole, q[4][2]}, {0, 0, 0}, 5*thin, 0, 0, true});
    }
    return out;
}

}  // namespace aiverse::genesis::morph
