#pragma once
// Smooth implicit body of a plan: elliptic swept segments with domed ends,
// blended inside a part and across parts with a polynomial smooth minimum.
#include "MorphSections.h"
#include <deque>
#include <limits>
#include <unordered_map>

namespace aiverse::genesis::morph {

inline bool axialAnimal(const Plan& plan) {
    if (plan.parts.empty() || plan.parts.front().role != "body") return false;
    for (const Part& part : plan.parts) {
        const auto& role = part.role;
        if (part.plant || (role != "body" && role != "neck" && role != "head" &&
                           role != "tail" && role != "sensor")) return false;
    }
    return true;
}

struct SdfOptions {
    double innerBlend = 0;    // spline sweeps meet tangentially: plain min (a smooth min would inflate them)
    // Joins between groups: circular fillet of radius roundScale*k (MORPH_ROUND
    // overrides the scale; 0 selects the polynomial smooth min).
    double roundScale = std::getenv("MORPH_ROUND") ? std::atof(std::getenv("MORPH_ROUND")) : .8;
    bool roundBlend = roundScale > 0;
    double outerBlend = .45;  // joins between parts, times the thinner local minor radius
    double capLength = .045;  // free end dome length cap, times part axis length
};

struct Segment {
    Vec3 p0, dir;
    double length;
    Vec3 u0, u1;
    Vec2 r0, r1;
    double cap0, cap1;  // dome semi-axis beyond each end
    int part;
    // Flat (cap 0) interior joints are mitred: the piece ends on the plane that
    // bisects the bend, so neighbouring pieces meet without notch or overlap crease.
    Vec3 n0{0, 0, 0}, n1{0, 0, 0};
    // Radius of curvature along the sweep at this piece's joints (axis bend and
    // radius slope change), for remesh targets.
    double side = INFINITY;
    bool flat = false;  // major >= 2 minor at both ends (wings, fins, feathers, blades)
    // Blend radius scale: 1 (the minor radius). Plates lying on their parent use
    // their width, so the fillet closes the wedge where the plate lifts off a
    // parent that is not round (armadillo bands).
    double blend = 1;
};

struct Probe {
    double d;        // blended signed distance
    int owner;       // part with the least unblended distance
    double feature;  // smallest radius of curvature among nearby parts (conservative)
    double local;    // radius of curvature of the surface near q (owner section, active blends)
    int why = -1;    // diagnostics: segment that set `feature`, -2 a blend
};

class Body {
public:
    Body(const Plan& plan, SdfOptions opt = {}) : plan(plan), opt(opt) {
        lo = {INFINITY, INFINITY, INFINITY};
        hi = {-INFINITY, -INFINITY, -INFINITY};
        size_t np = plan.parts.size();
        // Sweep groups: a child whose root is its parent's first or last station
        // continues the parent's sweep (one spline, mitred at the join), so an
        // end-to-end join has no domes, no blend bulge and its label border is
        // the common mitre plane, like the Python mesher's terminal joins.
        std::vector<int> endChild(np, -1), startChild(np, -1);
        for (size_t c = 0; c < np; ++c) {
            const Part& child = plan.parts[c];
            if (child.parent < 0 || child.points.size() < 2) continue;
            const Part& parent = plan.parts[child.parent];
            bool atEnd = child.points[0] == parent.points.back(), atStart = !atEnd && child.points[0] == parent.points.front();
            if ((atEnd || atStart) && !continues(parent, child, atEnd)) continue;  // lateral join, own sweep
            if (atEnd) endChild[child.parent] = endChild[child.parent] == -1 ? (int)c : -2;
            else if (atStart) startChild[child.parent] = startChild[child.parent] == -1 ? (int)c : -2;
        }
        if (std::getenv("MORPH_CHAINS"))
            for (size_t c = 0; c < np; ++c) {
                const Part& child = plan.parts[c];
                if (child.parent < 0 || child.points.size() < 2) continue;
                const Part& parent = plan.parts[child.parent];
                bool end = child.points[0] == parent.points.back(), start = child.points[0] == parent.points.front();
                if (!end && !start) continue;
                size_t n = parent.points.size();
                Vec3 pd = end ? sub(parent.points[n-1], parent.points[n-2]) : sub(parent.points[0], parent.points[1]);
                Vec3 cd = sub(child.points[1], child.points[0]);
                double ang = std::acos(std::clamp(dot(pd, cd)/(norm(pd)*norm(cd)), -1., 1.))*180/PI;
                auto rp = end ? parent.radii[n-1] : parent.radii[0];
                std::fprintf(stderr, "chain %s -> %s (%s) %s angle %.1f parent r %.4f %.4f child r %.4f %.4f lp %.4f lc %.4f\n",
                             parent.id.c_str(), child.id.c_str(), child.role.c_str(), end ? "end" : "start", ang, rp[0], rp[1],
                             child.radii[0][0], child.radii[0][1], norm(pd), norm(cd));
            }
        for (auto& c : endChild) if (c < 0) c = -1;
        for (auto& c : startChild) if (c < 0) c = -1;
        // A root part that is a parent's start child (reversed) is chained too.
        group.assign(np, -1);
        for (size_t pi = 0; pi < np; ++pi) {
            const Part& part = plan.parts[pi];
            bool isChain = part.parent >= 0 && (endChild[part.parent] == (int)pi || startChild[part.parent] == (int)pi);
            if (isChain) continue;
            // Elements (part, reversed) from front to back.
            std::deque<std::pair<int, bool>> chain{{(int)pi, false}};
            for (int e = endChild[pi]; e >= 0; e = endChild[e]) chain.push_back({e, false});
            if (part.parent < 0)
                for (int e = startChild[pi]; e >= 0; e = endChild[e]) chain.push_front({e, true});
            for (auto [q, rev] : chain) group[q] = (int)pi;
            sweep(chain);
        }
        for (size_t pi = 0; pi < np; ++pi)
            if (group[pi] < 0) {  // start child of a non-root part: own sweep
                group[pi] = (int)pi;
                sweep({{(int)pi, false}});
            }
        buildGrid();
    }

    // Whether a child rooted at its parent's end station continues the parent's
    // sweep. Axial parts (neck, head, tail) always do. Other organs (feathers at a
    // wing or tail tip, digits, pitchers, teeth) only when the joint can be swept:
    // a bend up to 45 degrees and each section radius within a factor 2. A sharper
    // bend or a jump in section folds the mitred sweep on its inner side (the SDF
    // then has holes no refinement closes: bird wing and tail tips, pitcher, flytrap).
    static bool continues(const Part& parent, const Part& child, bool atEnd) {
        if (child.role == "neck" || child.role == "head" || child.role == "tail") return true;
        size_t n = parent.points.size();
        if (n < 2) return true;
        Vec3 pd = atEnd ? sub(parent.points[n-1], parent.points[n-2]) : sub(parent.points[0], parent.points[1]);
        Vec3 cd = sub(child.points[1], child.points[0]);
        double lp = norm(pd), lc = norm(cd);
        if (lp <= 0 || lc <= 0) return true;
        if (dot(pd, cd) < std::cos(PI/4)*lp*lc) return false;
        const Vec2& rp = atEnd ? parent.radii[n-1] : parent.radii[0];
        const Vec2& rc = child.radii[0];
        for (int k = 0; k < 2; ++k)
            if (rc[k] > 2*rp[k] || rp[k] > 2*rc[k]) return false;
        return true;
    }

    std::vector<int> group;  // sweep group (first part of the chain) per part
    // End-to-end joints: mitre plane through `point`, `normal` pointing into the child.
    struct Joint {
        int child, parent;
        Vec3 point, normal;
        double reach;
    };
    std::vector<Joint> joints;

    // The same body restricted to a subset of its segments (sheet junction stubs).
    // `keep` flags segments; an end exposed by a dropped neighbour gets a full dome.
    // `trim` (optional) keeps the fraction [f0, f1] of a segment, with domes at cut ends.
    Body(const Body& full, const std::vector<char>& keep, const std::vector<Vec2>& trim = {})
        : plan(full.plan), opt(full.opt), group(full.group), joints(full.joints) {
        lo = {INFINITY, INFINITY, INFINITY};
        hi = {-INFINITY, -INFINITY, -INFINITY};
        size_t n = full.segments.size();
        for (size_t i = 0; i < n; ++i) {
            if (!keep[i]) continue;
            Segment s = full.segments[i];
            if (s.cap0 == 0 && i > 0 && !keep[i-1]) s.cap0 = std::min(s.r0[0], s.r0[1]), s.n0 = s.dir;
            if (s.cap1 == 0 && i + 1 < n && !keep[i+1]) s.cap1 = std::min(s.r1[0], s.r1[1]), s.n1 = s.dir;
            if (!trim.empty() && (trim[i][0] > 0 || trim[i][1] < 1)) {
                double f0 = trim[i][0], f1 = trim[i][1];
                auto lerp2 = [](const Vec2& a, const Vec2& b, double f) { return Vec2{a[0] + (b[0] - a[0])*f, a[1] + (b[1] - a[1])*f}; };
                auto lerpU = [&](double f) {
                    Vec3 u = add(scale(s.u0, 1 - f), s.u1, f);
                    return scale(u, 1/norm(u));
                };
                Vec2 r0 = lerp2(s.r0, s.r1, f0), r1 = lerp2(s.r0, s.r1, f1);
                Vec3 u0 = lerpU(f0), u1 = lerpU(f1);
                s.p0 = add(s.p0, s.dir, f0*s.length);
                s.length *= f1 - f0;
                s.r0 = r0, s.r1 = r1, s.u0 = u0, s.u1 = u1;
                if (f0 > 0) s.cap0 = std::min(r0[0], r0[1]), s.n0 = s.dir;
                if (f1 < 1) s.cap1 = std::min(r1[0], r1[1]), s.n1 = s.dir;
            }
            segments.push_back(s);
            double reach = std::max({s.r0[0], s.r0[1], s.r1[0], s.r1[1], s.cap0, s.cap1});
            Vec3 e = add(s.p0, s.dir, s.length);
            for (int k = 0; k < 3; ++k) {
                lo[k] = std::min(lo[k], std::min(s.p0[k], e[k]) - reach);
                hi[k] = std::max(hi[k], std::max(s.p0[k], e[k]) + reach);
            }
        }
        buildGrid();
    }

    void sweep(const std::deque<std::pair<int, bool>>& chain) {
        // Concatenate the stations of the chain; joint stations use the mean section.
        // Knots at every station and half-station: the Q1 detail audit measures
        // the plan's polyline radii at both, so the sweep passes through them.
        std::vector<Vec3> P, U;
        std::vector<Vec2> R;
        std::vector<int> owner;       // part of the knot interval [i, i+1]
        std::vector<double> totals;   // per interval: length of its part
        for (size_t e = 0; e < chain.size(); ++e) {
            auto [q, rev] = chain[e];
            const Part& part = plan.parts[q];
            auto fr = frames(part);
            size_t n = part.points.size();
            double total = 0;
            for (size_t i = 0; i + 1 < n; ++i) total += norm(sub(part.points[i+1], part.points[i]));
            for (size_t k = 0; k < n; ++k) {
                size_t i = rev ? n - 1 - k : k;
                if (k > 0) {
                    size_t j = rev ? i + 1 : i - 1;  // previous station of this part
                    P.push_back({NAN, NAN, NAN});    // half-knot: placed on the station spline below
                    R.push_back({(part.radii[i][0] + part.radii[j][0])/2, (part.radii[i][1] + part.radii[j][1])/2});
                    U.push_back(scale(add(fr[i].u, fr[j].u), .5));
                    owner.push_back(q), totals.push_back(total);
                    owner.push_back(q), totals.push_back(total);
                }
                if (k == 0 && e > 0) {
                    R.back() = {(R.back()[0] + part.radii[i][0])/2, (R.back()[1] + part.radii[i][1])/2};
                    continue;
                }
                P.push_back(part.points[i]);
                R.push_back(part.radii[i]);
                U.push_back(fr[i].u);
            }
        }
        // Half-knots sit on the centripetal spline through the stations only, so
        // the axis keeps the stations' curvature (no corner forced at a station).
        {
            std::vector<Vec3> stations;
            for (auto& q : P)
                if (!std::isnan(q[0])) stations.push_back(q);
            const bool axial = axialAnimal(plan);
            size_t h = 0;
            for (size_t i = 0; i < P.size(); ++i)
                if (std::isnan(P[i][0])) {
                    P[i] = spline(stations, h - 1, .5);
                    // Thin, curved animal axes can drift outside their own
                    // cross-section between stations. Keep the spline close
                    // to the planned chord while retaining a rounded turn.
                    if (axial) {
                        Vec3 mid = scale(add(stations[h-1], stations[h]), .5);
                        Vec3 delta = sub(P[i], mid);
                        double offset = norm(delta);
                        double limit = .25*std::min(R[i][0], R[i][1]);
                        if (offset > limit) P[i] = add(mid, delta, limit/offset);
                    }
                } else ++h;
        }
        // A tube swept along an axis that turns tighter than its radius folds on
        // the inner side. Relax knots where the three-point turning radius is
        // below 2 section radii (the spline turns tighter than its knots) (the detail audit measures radii from the plan
        // stations and the centre-line length, both insensitive to this shift).
        for (int it = 0; it < 40; ++it) {
            bool moved = false;
            std::vector<Vec3> next = P;
            for (size_t i = 1; i + 1 < P.size(); ++i) {
                Vec3 a = sub(P[i], P[i-1]), b = sub(P[i+1], P[i]);
                double la = norm(a), lb = norm(b);
                if (la <= 0 || lb <= 0) continue;
                double c = std::clamp(dot(a, b)/(la*lb), -1., 1.);
                double sn = std::sqrt(std::max(0., 1 - c*c));
                if (sn < 1e-9) continue;
                double turning = norm(sub(P[i+1], P[i-1]))/(2*sn);
                double need = 2.*std::max(R[i][0], R[i][1]);
                if (turning >= need) continue;
                Vec3 mid = scale(add(P[i-1], P[i+1]), .5);
                next[i] = add(P[i], sub(mid, P[i]), .3);
                moved = true;
            }
            P.swap(next);
            if (!moved) break;
        }
        owner.resize(P.size() - 1);
        totals.resize(P.size() - 1);
        size_t n = P.size();
        // Smooth sweep: centripetal Catmull-Rom axis and monotone cubic radii
        // through the stations, so ridges and bends are rounded, not creased.
        std::vector<Vec3> pts, ups;
        std::vector<Vec2> rad;
        std::vector<int> segPart;
        std::vector<char> stationStart;
        for (size_t i = 0; i + 1 < n; ++i) {
            Vec3 t0 = i > 0 ? unit(sub(P[i+1], P[i-1])) : unit(sub(P[1], P[0]));
            Vec3 t1 = i + 2 < n ? unit(sub(P[i+2], P[i])) : unit(sub(P[n-1], P[n-2]));
            double bend = std::acos(std::clamp(dot(t0, t1), -1., 1.));
            double change = 0;
            for (int k = 0; k < 2; ++k) change = std::max(change, std::fabs(std::log(R[i+1][k]/R[i][k])));
            int steps = std::clamp((int)std::ceil(std::max(bend/(8*PI/180), change/.08)), 1, 12);
            for (int j = 0; j < steps; ++j) {
                double f = (double)j/steps;
                pts.push_back(spline(P, i, f));
                rad.push_back({pchip(R, i, f, 0), pchip(R, i, f, 1)});
                ups.push_back(add(scale(U[i], 1 - f), U[i+1], f));
                segPart.push_back(owner[i]);
            }
        }
        pts.push_back(P.back());
        rad.push_back(R.back());
        ups.push_back(U.back());
        size_t m = pts.size();
        auto [frontPart, frontRev] = chain.front();
        bool rootStart = !frontRev && plan.parts[frontPart].parent < 0;
        bool childRoot = !frontRev && plan.parts[frontPart].parent >= 0;
        size_t first = segments.size();
        for (size_t i = 0; i + 1 < m; ++i) {
            Segment s;
            s.p0 = pts[i];
            Vec3 d = sub(pts[i+1], s.p0);
            s.length = norm(d);
            if (s.length <= 0) continue;
            s.dir = scale(d, 1/s.length);
            s.u0 = ortho(ups[i], s.dir);
            s.u1 = ortho(ups[i+1], s.dir);
            s.r0 = rad[i];
            s.r1 = rad[i+1];
            double total0 = totals.front(), total1 = totals.back();
            double m0 = std::min(s.r0[0], s.r0[1]), m1 = std::min(s.r1[0], s.r1[1]);
            // Free ends: a dome short against the axis, never flatter than .35 of the minor radius.
            // Interior joints are flat (0) and mitred. Lateral child roots keep a full dome.
            // A flat section (major >= 2 minor) ends in a full dome: a short dome on a wide
            // fan leaves a knife rim (radius cap^2/major) that fillets of crossing organs
            // cannot follow (bird tail fan).
            auto flatEnd = [](const Vec2& r) { return std::max(r[0], r[1]) >= 2*std::min(r[0], r[1]); };
            s.cap0 = i > 0 ? 0 : childRoot || flatEnd(s.r0) ? m0 : std::min(m0, std::max(opt.capLength*total0, .35*m0));
            s.cap1 = i + 2 < m ? 0 : flatEnd(s.r1) ? m1 : std::min(m1, std::max(opt.capLength*total1, .35*m1));
            (void)rootStart;
            s.part = segPart[i];
            if (plan.parts[s.part].role == "plate") {
                double mn = std::min({s.r0[0], s.r0[1], s.r1[0], s.r1[1]}), mx = std::max({s.r0[0], s.r0[1], s.r1[0], s.r1[1]});
                if (mn > 0) s.blend = mx/mn;
            }
            segments.push_back(s);
            double reach = std::max({s.r0[0], s.r0[1], s.r1[0], s.r1[1], s.cap0, s.cap1});
            for (int k = 0; k < 3; ++k) {
                double a = s.p0[k], b = pts[i+1][k];
                lo[k] = std::min(lo[k], std::min(a, b) - reach);
                hi[k] = std::max(hi[k], std::max(a, b) + reach);
            }
        }
        for (size_t i = first + 1; i < segments.size(); ++i) {
            Segment &a = segments[i-1], &b = segments[i];
            double bend = std::acos(std::clamp(dot(a.dir, b.dir), -1., 1.));
            double slope = 0;
            for (int k = 0; k < 2; ++k)
                slope = std::max(slope, std::fabs(std::atan((b.r1[k] - b.r0[k])/b.length) - std::atan((a.r1[k] - a.r0[k])/a.length)));
            double span = .5*(a.length + b.length);
            double r = INFINITY;
            if (slope > 1e-9) r = span/slope;
            if (bend > 1e-9) {
                // Inner side of a bend: axis radius minus the section radius.
                double big = std::max({a.r1[0], a.r1[1], b.r0[0], b.r0[1]});
                r = std::min(r, std::max(span/bend - big, .1*big));
            }
            a.side = std::min(a.side, r);
            b.side = std::min(b.side, r);
        }
        for (size_t i = first; i < segments.size(); ++i) {
            Segment& s = segments[i];
            s.n0 = s.n1 = s.dir;
            if (i > first && s.cap0 == 0) {
                Vec3 b = add(segments[i-1].dir, s.dir);
                if (norm(b) > 1e-9) s.n0 = unit(b);
                int a = segments[i-1].part, c = s.part;
                if (a != c) {
                    bool forward = plan.parts[c].parent == a;
                    double reach = 2*std::max({s.r0[0], s.r0[1], segments[i-1].r1[0], segments[i-1].r1[1]});
                    joints.push_back({forward ? c : a, forward ? a : c, s.p0, forward ? s.n0 : scale(s.n0, -1), reach});
                }
            }
            if (i + 1 < segments.size() && s.cap1 == 0) {
                Vec3 b = add(s.dir, segments[i+1].dir);
                if (norm(b) > 1e-9) s.n1 = unit(b);
            }
        }
    }

    const Plan& plan;
    SdfOptions opt;
    std::vector<Segment> segments;
    Vec3 lo, hi;

    // Evaluate at q. `radius` widens the candidate search for feature queries.
    Probe probe(const Vec3& q, double radius = 0) const {
        double best = margin;
        int owner = -1;
        double feature = INFINITY;
        // Per-part smooth union of segments, then smooth union across parts.
        struct Acc {
            int part;
            double d, r, ring;
        };
        thread_local std::vector<Acc> acc;
        acc.clear();
        double rawBest = INFINITY;
        int why = -1;
        forCandidates(q, radius, [&](int si) {
            const auto& s = segments[si];
            double r, f, ring;
            double d = segmentDistance(s, q, r, f, ring);
            ring = std::min(ring, s.side);
            if (d - radius < 4*f + .25*r) {
                if (flatFeatures && s.flat) f = flatFeature(s, q, radius, f) + .5*std::max(0., d - radius);
                if (debug && f < feature) std::fprintf(stderr, "seg %d part %d d %g f %g r %g\n", si, s.part, d, f, r);
                if (f < feature) feature = f, why = si;
            }
            if (d < rawBest) rawBest = d, owner = s.part;
            r *= s.blend;  // blend radius from here on
            int g = group[s.part];
            for (auto& a : acc)
                if (a.part == g) {
                    double k = opt.innerBlend*std::min(a.r, r);
                    if (std::fabs(a.d - d) < k) a.ring = std::min({a.ring, ring, k});
                    double m = smin(a.d, d, k);
                    if (d < a.d) a.r = r, a.ring = std::fabs(a.d - d) < k ? std::min(a.ring, ring) : ring;
                    a.d = m;
                    return;
                }
            acc.push_back({g, d, r, ring});
        });
        if (acc.empty()) return {margin, -1, INFINITY, INFINITY};
        // Parents precede children in the plan, so blend in plan order.
        std::sort(acc.begin(), acc.end(), [](const Acc& a, const Acc& b) { return a.part < b.part; });
        double cur = INFINITY, curR = 0, local = INFINITY;
        for (auto& a : acc) {
            if (debug) std::fprintf(stderr, "part %d raw %g ring %g\n", a.part, a.d, a.ring);
            if (cur == INFINITY) {
                cur = a.d;
                curR = a.r;
                local = a.ring;
                continue;
            }
            double k = opt.outerBlend*std::min(curR, a.r);
            bool active = std::fabs(cur - a.d) < k;
            if (std::fabs(cur - a.d) < 2*k && k < feature) feature = k, why = -2;
            // Inside the fillet itself the smooth min bends within about k/3.
            bool fillet = active && std::max(std::fabs(cur), std::fabs(a.d)) < .5*k;
            if (fillet && filletRefine && .35*k < feature) feature = .35*k, why = -2;
            if (active) local = std::min({local, a.ring, fillet ? .35*k : .5*k});
            else if (a.d < cur) local = a.ring;
            double m = opt.roundBlend ? roundUnion(cur, a.d, opt.roundScale*k) : smin(cur, a.d, k);
            if (a.d < cur) curR = a.r;
            cur = m;
        }
        best = std::min(cur, margin);
        return {best, owner, feature, local, why};
    }
    // probe(q).d without labels, features or curvature (identical value).
    double distance(const Vec3& q) const {
        struct Acc {
            int part;
            double d, r;
        };
        thread_local std::vector<Acc> acc;
        acc.clear();
        forCandidates(q, 0, [&](int si) {
            const auto& s = segments[si];
            double r, f, ring;
            double d = segmentDistanceT<false>(s, q, r, f, ring);
            r *= s.blend;
            int g = group[s.part];
            for (auto& a : acc)
                if (a.part == g) {
                    double k = opt.innerBlend*std::min(a.r, r);
                    double m = smin(a.d, d, k);
                    if (d < a.d) a.r = r;
                    a.d = m;
                    return;
                }
            acc.push_back({g, d, r});
        });
        if (acc.empty()) return margin;
        std::sort(acc.begin(), acc.end(), [](const Acc& a, const Acc& b) { return a.part < b.part; });
        double cur = INFINITY, curR = 0;
        for (auto& a : acc) {
            if (cur == INFINITY) {
                cur = a.d;
                curR = a.r;
                continue;
            }
            double k = opt.outerBlend*std::min(curR, a.r);
            double m = opt.roundBlend ? roundUnion(cur, a.d, opt.roundScale*k) : smin(cur, a.d, k);
            if (a.d < cur) curR = a.r;
            cur = m;
        }
        return std::min(cur, margin);
    }
    double operator()(const Vec3& q) const { return distance(q); }
    Vec3 gradient(const Vec3& q, double h) const {
        Vec3 g;
        for (int k = 0; k < 3; ++k) {
            Vec3 a = q, b = q;
            a[k] += h;
            b[k] -= h;
            g[k] = ((*this)(a) - (*this)(b))/(2*h);
        }
        return g;
    }
    // Unblended distance to one part only.
    double partDistance(int part, const Vec3& q) const {
        double best = INFINITY;
        if (part < 0 || part >= (int)byPart.size()) return best;
        for (int i : byPart[part]) {
            double r, f;
            best = std::min(best, segmentDistance(segments[i], q, r, f));
        }
        return best;
    }
    // Whether any segment's bounding sphere reaches within r of q (pruning large cells).
    bool touches(const Vec3& q, double r) const {
        for (const auto& s : segments) {
            double reach = std::max({s.r0[0], s.r0[1], s.r1[0], s.r1[1], s.cap0, s.cap1});
            if (norm(sub(q, add(s.p0, s.dir, s.length/2))) <= r + s.length/2 + reach) return true;
        }
        return false;
    }
    // Unblended distance to every part except one (clearance of a sheet).
    double otherDistance(int part, const Vec3& q) const {
        double best = INFINITY;
        for (size_t i = 0; i < segments.size(); ++i)
            if (segments[i].part != part) {
                double r, f;
                best = std::min(best, segmentDistance(segments[i], q, r, f));
            }
        return best;
    }
    // Batch the sheet clearance samples. Each bound encloses *all* points
    // with segmentDistance < need, including beyond a mitred flat end.
    struct ClearanceBound {
        Vec3 centre;
        double base, slope;
        explicit ClearanceBound(const Segment& s) : centre(add(s.p0, s.dir, .5*s.length)) {
            double lo = std::min({s.r0[0], s.r0[1], s.r1[0], s.r1[1]});
            double hi = std::max({s.r0[0], s.r0[1], s.r1[0], s.r1[1], s.cap0, s.cap1});
            double cosine = 1;
            if (s.cap0 > 0) lo = std::min(lo, s.cap0);
            else cosine = std::min(cosine, dot(s.dir, s.n0));
            if (s.cap1 > 0) lo = std::min(lo, s.cap1);
            else cosine = std::min(cosine, dot(s.dir, s.n1));
            if (!(lo > 0 && cosine > 0)) { base = INFINITY; slope = 0; return; }
            // In segmentDistanceT, k1 <= k0/lo, so a close sample has
            // k0 <= 1 + need/lo. The radial offset (or full dome offset)
            // is at most R = hi*(1 + need/lo). A flat end permits an
            // extra axial offset of at most (R + need)/cosine.
            base = .5*s.length + hi*(1 + 1/cosine);
            slope = (hi/lo)*(1 + 1/cosine) + 1/cosine;
        }
    };
    bool sheetClear(int part, const Vec3& centre, const std::array<Vec3, 16>& samples,
                    double need, const std::vector<ClearanceBound>& bounds) const {
        double radius = 0;
        for (auto& q : samples) radius = std::max(radius, norm(sub(q, centre)));
        for (size_t i = 0; i < segments.size(); ++i) {
            const auto& b = bounds[i];
            const Vec3 offset = sub(b.centre, centre);
            const double reach = (radius + b.base + b.slope*std::max(0., need))*(1 + 1e-10);
            if (dot(offset, offset) > reach*reach || segments[i].part == part) continue;
            for (auto& q : samples) {
                double r, f;
                if (segmentDistance(segments[i], q, r, f) < need) return false;
            }
        }
        return true;
    }
    // Refinement feature of a flat section (major >= 2 minor) near q: the
    // ellipse's own radius of curvature over the part of the rim a cell of
    // half-diagonal `radius` can reach, capped by the half thickness there.
    // The flat faces of wings, fins and feathers then contour at the scale of
    // their thickness instead of their rim.
    double flatFeature(const Segment& s, const Vec3& q, double radius, double rim) const {
        if (!s.flat) return rim;
        // The rim of a flat ellipse bends at minor^2/major (a 10:1 lid: 1/100 of its
        // width). Contouring it at that scale costs millions of cells and adds nothing
        // the remesher keeps; cells of rimScale x the thickness keep one sheet per cell
        // and round the rim by at most that much (MORPH_RIM sets the scale).
        double bmin = std::min({s.r0[0], s.r0[1], s.r1[0], s.r1[1]});
        double floor = rimScale*bmin;
        Vec3 w = sub(q, s.p0);
        double along = dot(w, s.dir);
        double t = along/s.length;
        if (t < 0 || t > 1) return std::max(rim, floor);  // domes
        Vec3 u = add(scale(s.u0, 1 - t), s.u1, t);
        u = add(u, s.dir, -dot(u, s.dir));
        u = scale(u, 1/norm(u));
        Vec3 v = cross(s.dir, u);
        double a = s.r0[0] + (s.r1[0] - s.r0[0])*t, b = s.r0[1] + (s.r1[1] - s.r0[1])*t;
        Vec3 r = add(w, s.dir, -t*s.length);
        double x = dot(r, u), y = dot(r, v);
        if (b > a) std::swap(a, b), std::swap(x, y);
        double X = std::min(a, std::fabs(x) + 1.25*radius + .1*b);
        double c2 = X*X/(a*a), s2 = 1 - c2;
        double rho = std::pow(a*a*s2 + b*b*c2, 1.5)/(a*b);
        double half = std::min(b*std::sqrt(std::max(s2, 0.)), bmin);
        return std::max({rim, std::min(rho, half), floor});
    }
    // Flat-section refinement (above) is on unless MORPH_FLAT=0.
    bool flatFeatures = !std::getenv("MORPH_FLAT") || std::atof(std::getenv("MORPH_FLAT")) != 0;
    double rimScale = std::getenv("MORPH_RIM") ? std::atof(std::getenv("MORPH_RIM")) : .5;
    double margin = 0;
    bool debug = false;
    bool filletRefine = std::getenv("MORPH_FILLET") != nullptr;

private:
    // Centripetal Catmull-Rom between stations i and i+1 (end tangents mirrored).
    static Vec3 spline(const std::vector<Vec3>& p, size_t i, double f) {
        if (f == 0) return p[i];
        Vec3 p1 = p[i], p2 = p[i+1];
        Vec3 p0 = i ? p[i-1] : add(p1, sub(p1, p2));
        Vec3 p3 = i + 2 < p.size() ? p[i+2] : add(p2, sub(p2, p1));
        auto knot = [](const Vec3& a, const Vec3& b) { return std::sqrt(std::max(norm(sub(b, a)), 1e-300)); };
        double t0 = 0, t1 = t0 + knot(p0, p1), t2 = t1 + knot(p1, p2), t3 = t2 + knot(p2, p3);
        double t = t1 + (t2 - t1)*f;
        auto lerp = [](const Vec3& a, const Vec3& b, double ta, double tb, double t) {
            return add(scale(a, (tb - t)/(tb - ta)), b, (t - ta)/(tb - ta));
        };
        Vec3 a1 = lerp(p0, p1, t0, t1, t), a2 = lerp(p1, p2, t1, t2, t), a3 = lerp(p2, p3, t2, t3, t);
        Vec3 b1 = lerp(a1, a2, t0, t2, t), b2 = lerp(a2, a3, t1, t3, t);
        return lerp(b1, b2, t1, t2, t);
    }
    // Monotone cubic (Fritsch-Carlson) radius between stations i and i+1.
    static double pchip(const std::vector<Vec2>& r, size_t i, double f, int k) {
        size_t n = r.size();
        auto delta = [&](size_t j) { return r[j+1][k] - r[j][k]; };
        auto slope = [&](size_t j) {
            if (j == 0) return delta(0);
            if (j + 1 == n) return delta(n - 2);
            double a = delta(j - 1), b = delta(j);
            if (a*b <= 0) return 0.;
            return 2/(1/a + 1/b);
        };
        double y0 = r[i][k], y1 = r[i+1][k], m0 = slope(i), m1 = slope(i + 1);
        double f2 = f*f, f3 = f2*f;
        return (2*f3 - 3*f2 + 1)*y0 + (f3 - 2*f2 + f)*m0 + (-2*f3 + 3*f2)*y1 + (f3 - f2)*m1;
    }
    static Vec3 ortho(const Vec3& u, const Vec3& d) {
        Vec3 w = add(u, d, -dot(u, d));
        double n = norm(w);
        if (n < 1e-9) {
            Vec3 a = std::fabs(d[0]) < .9 ? Vec3{1, 0, 0} : Vec3{0, 1, 0};
            w = add(a, d, -dot(a, d));
            n = norm(w);
        }
        return scale(w, 1/n);
    }
    // Union with a circular fillet of radius r (exact for orthogonal surfaces):
    // its curvature never exceeds 1/r, unlike the polynomial smooth min.
    static double roundUnion(double a, double b, double r) {
        double u = std::max(r - a, 0.), v = std::max(r - b, 0.);
        return std::max(r, std::min(a, b)) - std::sqrt(u*u + v*v);
    }
    static double smin(double a, double b, double k) {
        if (k <= 0) return std::min(a, b);
        double h = std::max(k - std::fabs(a - b), 0.)/k;
        return std::min(a, b) - h*h*k*.25;
    }
    // Approximate signed distance to an elliptic swept segment with domed ends.
    static double segmentDistance(const Segment& s, const Vec3& q, double& minor, double& feature) {
        double ring;
        return segmentDistanceT<false>(s, q, minor, feature, ring);
    }
    static double segmentDistance(const Segment& s, const Vec3& q, double& minor, double& feature, double& ring) {
        return segmentDistanceT<true>(s, q, minor, feature, ring);
    }
    // Ring = false skips the curvature terms (same distance and minor radius, bit for bit).
    template <bool Ring>
    static double segmentDistanceT(const Segment& s, const Vec3& q, double& minor, double& feature, double& ring) {
        Vec3 w = sub(q, s.p0);
        double along = dot(w, s.dir);
        double t = along/s.length;
        double tc = t < 0 ? 0 : t > 1 ? 1 : t;
        Vec3 u = add(scale(s.u0, 1 - tc), s.u1, tc);
        u = add(u, s.dir, -dot(u, s.dir));
        u = scale(u, 1/norm(u));
        Vec3 v = cross(s.dir, u);
        double a = s.r0[0] + (s.r1[0] - s.r0[0])*tc, b = s.r0[1] + (s.r1[1] - s.r0[1])*tc;
        Vec3 r = add(w, s.dir, -tc*s.length);
        double x = dot(r, u), y = dot(r, v);
        double z = t < 0 ? -along : t > 1 ? along - s.length : 0;
        double c = t < 0 ? s.cap0 : s.cap1;
        minor = std::min(a, b);
        double major = std::max(a, b);
        feature = minor*minor/major;
        if (!(z > 0 && c > 0)) {
            // Side of the piece, or beyond a flat end: elliptic cylinder cut by the mitre planes.
            double zm = -INFINITY;
            if (s.cap0 == 0) zm = std::max(zm, -dot(w, s.n0));
            if (s.cap1 == 0) zm = std::max(zm, dot(sub(w, scale(s.dir, s.length)), s.n1));
            double k0 = std::sqrt(x*x/(a*a) + y*y/(b*b)), k1 = std::sqrt(x*x/(a*a*a*a) + y*y/(b*b*b*b));
            double radial = k1 < 1e-300 ? -minor : k0*(k0 - 1)/k1;
            if constexpr (Ring) ring = k1 < 1e-300 ? minor : std::pow(a*a*(y/b/k0)*(y/b/k0) + b*b*(x/a/k0)*(x/a/k0), 1.5)/(a*b);
            if (zm <= 0) return std::max(radial, zm);
            return radial > 0 ? std::sqrt(radial*radial + zm*zm) : zm;
        }
        if (z > 0) feature = std::min(feature, c*c/major);
        double k0, k1;
        if (z > 0) {
            k0 = std::sqrt(x*x/(a*a) + y*y/(b*b) + z*z/(c*c));
            k1 = std::sqrt(x*x/(a*a*a*a) + y*y/(b*b*b*b) + z*z/(c*c*c*c));
        } else {
            k0 = std::sqrt(x*x/(a*a) + y*y/(b*b));
            k1 = std::sqrt(x*x/(a*a*a*a) + y*y/(b*b*b*b));
        }
        if (k1 < 1e-300) {
            ring = minor;
            return -std::min(minor, z > 0 ? c : minor);
        }
        if constexpr (Ring) {
            double k2 = std::sqrt(x*x/(a*a) + y*y/(b*b));
            double ct = k2 > 1e-12 ? x/a/k2 : 1, st = k2 > 1e-12 ? y/b/k2 : 0;
            ring = std::pow(a*a*st*st + b*b*ct*ct, 1.5)/(a*b);
            if (z > 0) ring = std::min(ring, c*c/major);
        }
        return k0*(k0 - 1)/k1;
    }

    // Uniform hash grid of segment bounds.
    double cell = 1;
    std::unordered_map<std::uint64_t, std::vector<int>> grid;
    static std::uint64_t key(long x, long y, long z) {
        return ((std::uint64_t)(x & 0x1fffff) << 42) | ((std::uint64_t)(y & 0x1fffff) << 21) | (std::uint64_t)(z & 0x1fffff);
    }
    std::vector<std::vector<int>> byPart;  // segments of each part
    void buildGrid() {
        for (auto& s : segments)
            s.flat = std::max(s.r0[0], s.r0[1]) >= 2*std::min(s.r0[0], s.r0[1]) &&
                     std::max(s.r1[0], s.r1[1]) >= 2*std::min(s.r1[0], s.r1[1]);
        byPart.assign(plan.parts.size(), {});
        for (size_t i = 0; i < segments.size(); ++i)
            if (segments[i].part >= 0 && segments[i].part < (int)byPart.size()) byPart[segments[i].part].push_back((int)i);
        double sum = 0;
        double extent = 0;
        for (auto& s : segments) sum += s.length + 2*std::max({s.r0[0], s.r0[1], s.r1[0], s.r1[1]});
        for (int k = 0; k < 3; ++k) extent = std::max(extent, hi[k] - lo[k]);
        cell = std::max(sum/segments.size(), extent/512);
        margin = cell;
        for (size_t i = 0; i < segments.size(); ++i) {
            const auto& s = segments[i];
            double reach = std::max({s.r0[0], s.r0[1], s.r1[0], s.r1[1], s.cap0, s.cap1}) + margin;
            Vec3 e = add(s.p0, s.dir, s.length);
            long a[3], b[3];
            for (int k = 0; k < 3; ++k) {
                a[k] = (long)std::floor((std::min(s.p0[k], e[k]) - reach - lo[k])/cell);
                b[k] = (long)std::floor((std::max(s.p0[k], e[k]) + reach - lo[k])/cell);
            }
            for (long x = a[0]; x <= b[0]; ++x)
                for (long y = a[1]; y <= b[1]; ++y)
                    for (long z = a[2]; z <= b[2]; ++z) grid[key(x, y, z)].push_back((int)i);
        }
    }
    template <class F>
    void forCandidates(const Vec3& q, double radius, F&& f) const {
        radius = std::min(radius, cell);
        long a[3], b[3];
        for (int k = 0; k < 3; ++k) {
            a[k] = (long)std::floor((q[k] - radius - lo[k])/cell);
            b[k] = (long)std::floor((q[k] + radius - lo[k])/cell);
        }
        if (radius == 0) {
            auto it = grid.find(key(a[0], a[1], a[2]));
            if (it != grid.end())
                for (int i : it->second) f(i);
            return;
        }
        thread_local std::vector<int> seen;
        seen.clear();
        for (long x = a[0]; x <= b[0]; ++x)
            for (long y = a[1]; y <= b[1]; ++y)
                for (long z = a[2]; z <= b[2]; ++z) {
                    auto it = grid.find(key(x, y, z));
                    if (it == grid.end()) continue;
                    for (int i : it->second) seen.push_back(i);
                }
        std::sort(seen.begin(), seen.end());
        seen.erase(std::unique(seen.begin(), seen.end()), seen.end());
        for (int i : seen) f(i);
    }
};

} // namespace aiverse::genesis::morph
