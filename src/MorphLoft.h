#pragma once
// Lofted game bodies (docs/morph-runtime.md, "Lofted bodies"): a fast mesher for bodies the SDF
// mesher cannot finish in a game's time budget (birds: dozens of thin feathers; the player figure).
//
// Like MorphTubes.h every face is labelled with its plan part and parts may overlap, so this is not
// a Q1 surface, but three things make it read as one animal instead of a bundle of tubes:
//   * chains: a child that continues its parent end to end (neck after body, head after neck,
//     beak after head) is lofted in the same tube, with no seam or dome between them;
//   * vanes: a feather (or fin ray) on a flat parent (wing, tail fan, fin) is a thin lanceolate
//     blade lying in the parent's plane, not a round spike; the vanes of one parent overlap their
//     neighbours like shingles and are stacked a little apart so they never z-fight;
//   * flat parts (wings, fans) keep enough vertices around for a smooth leading edge.
// Pure geometry on the plan: milliseconds, never fails on thin parts, plan-generic (any planet).
#include "MorphTubes.h"
#include <algorithm>
#include <cmath>

namespace aiverse::genesis::morph {

struct LoftOptions {
    int around = 14;       // vertices per ring of a round part
    int flatAround = 16;   // vertices per ring of a flat part (radii >= flatRatio : 1)
    int between = 3;       // rings per station interval
    int cap = 3;           // dome rings at a free end
    double flatRatio = 2.5;
    int vaneAround = 8;    // vertices per ring of a vane
    int vaneRings = 8;     // rings along a vane
    double vaneWidth = 1.5;    // vane half width / the feather's larger root radius (overlap with neighbours)
    double vaneThickness = .08;   // vane half thickness / its half width
    double continueDegrees = 50;
    double minSpacing = .35;      // chain stations closer than this x the section radius are merged
    // Parts to loft (1 per plan part); empty = all. A chain stops at a part left out and starts again
    // with a dome after it (MorphBlend.h lofts only the parts too thin for its grid).
    std::vector<char> only;
};

namespace loft {

inline double len(const Vec3& a) { return std::sqrt(dot(a, a)); }
inline Vec3 mul(const Vec3& a, double k) { return {a[0]*k, a[1]*k, a[2]*k}; }
inline Vec3 unitOr0(const Vec3& a) { const double l = len(a); return l > 0 ? mul(a, 1/l) : Vec3{0, 0, 0}; }
inline double big(const Vec2& r) { return std::max(r[0], r[1]); }
inline double small(const Vec2& r) { return std::min(r[0], r[1]); }

inline bool flat(const Part& p, double ratio) {
    for (const auto& r : p.radii) if (big(r) >= ratio*std::max(small(r), 1e-12)) return true;
    return false;
}

// The station of `parent` nearest to point q, with its frame.
inline size_t nearestStation(const Part& parent, const Vec3& q) {
    size_t best = 0;
    double bd = INFINITY;
    for (size_t i = 0; i < parent.points.size(); ++i) {
        const double d = len(sub(parent.points[i], q));
        if (d < bd) bd = d, best = i;
    }
    return best;
}

// Child `c` continues parent `p` end to end: starts at p's last station, bends at most `degrees`,
// and its first section is within 2x of p's last one.
inline bool continues(const Part& p, const Part& c, double degrees) {
    if (p.points.size() < 2 || c.points.size() < 2) return false;
    if (c.role == "feather" || c.role == "sensor" || c.role == "digit") return false;
    const Vec3 end = p.points.back();
    if (len(sub(c.points.front(), end)) > .25*small(p.radii.back())) return false;
    const Vec3 a = unitOr0(sub(p.points.back(), p.points[p.points.size() - 2]));
    const Vec3 b = unitOr0(sub(c.points[1], c.points[0]));
    if (dot(a, b) < std::cos(degrees*3.14159265358979323846/180)) return false;
    const double r0 = big(p.radii.back()), r1 = big(c.radii.front());
    return r1 <= 2*r0 && r0 <= 2*r1;
}

struct Builder {
    TubeMesh& m;
    void face(int a, int b, int c, int owner) {
        m.faces.push_back({a, b, c});
        m.owners.push_back(owner);
    }
    // Close consecutive rings (n vertices each) and the two poles into a tube.
    void tube(const std::vector<int>& loops, const std::vector<int>& owners, int n, int startPole, int endPole) {
        for (size_t r = 0; r + 1 < loops.size(); ++r)
            for (int j = 0; j < n; ++j) {
                const int a = loops[r] + j, b = loops[r] + (j + 1)%n, c = loops[r+1] + (j + 1)%n, d = loops[r+1] + j;
                face(a, b, c, owners[r]);
                face(a, c, d, owners[r]);
            }
        for (int j = 0; j < n; ++j) {
            face(startPole, loops.front() + (j + 1)%n, loops.front() + j, owners.front());
            face(loops.back() + j, loops.back() + (j + 1)%n, endPole, owners.back());
        }
    }
};

}  // namespace loft

inline TubeMesh meshLoft(const Plan& plan, const LoftOptions& o = {}) {
    require(o.around >= 3 && o.flatAround >= 3 && o.vaneAround >= 4 && o.between >= 1 && o.cap >= 0 && o.vaneRings >= 2,
            "loft options");
    using loft::len; using loft::mul; using loft::unitOr0; using loft::big; using loft::small; using loft::flat; using loft::continues; using loft::nearestStation; using loft::Builder;
    const double pi = 3.14159265358979323846;
    const size_t n = plan.parts.size();
    TubeMesh m;
    Builder out{m};

    // Chains: next[p] = the child that continues p (at most one, the straightest).
    std::vector<int> next(n, -1), prev(n, -1);
    for (size_t c = 0; c < n; ++c) {
        const int p = plan.parts[c].parent;
        if (p < 0 || !continues(plan.parts[size_t(p)], plan.parts[c], o.continueDegrees)) continue;
        if (next[size_t(p)] >= 0) {
            const auto& P = plan.parts[size_t(p)];
            const Vec3 a = unitOr0(sub(P.points.back(), P.points[P.points.size() - 2]));
            auto turn = [&](int k) { const auto& K = plan.parts[size_t(k)]; return dot(a, unitOr0(sub(K.points[1], K.points[0]))); };
            if (turn(int(c)) <= turn(next[size_t(p)])) continue;
            prev[size_t(next[size_t(p)])] = -1;
        }
        next[size_t(p)] = int(c);
        prev[c] = p;
    }

    // Vanes: feathers and fin rays on a flat parent.
    std::vector<char> vane(n, 0);
    for (size_t c = 0; c < n; ++c) {
        const auto& part = plan.parts[c];
        if (part.parent < 0 || (part.role != "feather" && part.role != "ray")) continue;
        vane[c] = flat(plan.parts[size_t(part.parent)], o.flatRatio);
    }

    // ---- tubes along chains
    for (size_t start = 0; start < n; ++start) {
        auto kept = [&](int k) { return o.only.empty() || o.only[size_t(k)]; };
        if ((prev[start] >= 0 && kept(prev[start])) || vane[start] || !kept(int(start))) continue;
        Part chain;
        chain.up = plan.parts[start].up;
        std::vector<int> segOwner;   // owner of the interval ending at each station
        std::vector<char> keep;      // station is a part's last one
        bool isFlat = false;
        for (int k = int(start); k >= 0 && kept(k); k = next[size_t(k)]) {
            const auto& part = plan.parts[size_t(k)];
            isFlat |= flat(part, o.flatRatio);
            for (size_t i = chain.points.empty() ? 0 : 1; i < part.points.size(); ++i) {
                // Stations closer than a third of the section to the last kept one fold the rings of a
                // sharp turn (a short arched neck on an upright body): skip them, but keep every end.
                // A part's own last station always stays (every part keeps faces): it replaces a close
                // interior station before it instead.
                const bool end = i + 1 == part.points.size();
                if (!chain.points.empty()) {
                    const double d = len(sub(part.points[i], chain.points.back()));
                    if (d <= 1e-9) continue;
                    if (d <= o.minSpacing*big(chain.radii.back())) {
                        if (!end) continue;
                        if (chain.points.size() > 1 && !keep.back()) {
                            chain.points.pop_back();
                            chain.radii.pop_back();
                            segOwner.pop_back();
                            keep.pop_back();
                        }
                    }
                }
                keep.push_back(end);
                chain.points.push_back(part.points[i]);
                chain.radii.push_back(part.radii[i]);
                segOwner.push_back(k);
            }
        }
        if (chain.points.size() < 2) continue;
        const auto basis = frames(chain);
        const int around = isFlat ? o.flatAround : o.around;
        double length = 0;
        for (size_t i = 0; i + 1 < chain.points.size(); ++i) length += len(sub(chain.points[i+1], chain.points[i]));
        std::vector<Sample> rings;
        std::vector<int> ringOwner;
        for (size_t i = 0; i + 1 < chain.points.size(); ++i)
            for (int k = 0; k < o.between; ++k) {
                rings.push_back(sample(chain, i, double(k)/o.between, basis));
                ringOwner.push_back(segOwner[i + 1]);
            }
        rings.push_back(sample(chain, chain.points.size() - 2, 1., basis));
        ringOwner.push_back(segOwner.back());
        auto ring = [&](const Sample& s, double along, double k) {
            const int first = int(m.positions.size());
            for (int j = 0; j < around; ++j) {
                const double a = 2*pi*j/around;
                const double x = std::cos(a)*s.radii[0]*k, y = std::sin(a)*s.radii[1]*k;
                Vec3 p;
                for (int c = 0; c < 3; ++c) p[c] = s.center[c] + s.frame.u[c]*x + s.frame.v[c]*y + s.frame.t[c]*along;
                m.positions.push_back(p);
            }
            return first;
        };
        auto dome = [&](const Sample& s) { return std::min(.6*small(s.radii) + .2*big(s.radii), .25*length); };
        const Sample& first = rings.front();
        const Sample& last = rings.back();
        const double h0 = dome(first), h1 = dome(last);
        std::vector<int> loops, owners;
        for (int c = o.cap; c >= 1; --c) {
            const double phi = .5*pi*c/(o.cap + 1);
            loops.push_back(ring(first, -h0*std::sin(phi), std::cos(phi)));
            owners.push_back(ringOwner.front());
        }
        for (size_t r = 0; r < rings.size(); ++r) {
            loops.push_back(ring(rings[r], 0, 1));
            owners.push_back(ringOwner[r]);
        }
        for (int c = 1; c <= o.cap; ++c) {
            const double phi = .5*pi*c/(o.cap + 1);
            loops.push_back(ring(last, h1*std::sin(phi), std::cos(phi)));
            owners.push_back(ringOwner.back());
        }
        // owners[r] labels the band between loop r and r+1: the part of the farther ring.
        std::vector<int> band(loops.size(), owners.back());
        for (size_t r = 0; r + 1 < loops.size(); ++r) band[r] = owners[r + 1];
        const int startPole = int(m.positions.size());
        m.positions.push_back(add(first.center, mul(first.frame.t, -h0)));
        const int endPole = int(m.positions.size());
        m.positions.push_back(add(last.center, mul(last.frame.t, h1)));
        band.front() = owners.front();
        out.tube(loops, band, around, startPole, endPole);
    }

    // ---- vanes, stacked per parent in the order they sit along it
    std::vector<std::vector<int>> byParent(n);
    for (size_t c = 0; c < n; ++c) if (vane[c] && (o.only.empty() || o.only[c])) byParent[size_t(plan.parts[c].parent)].push_back(int(c));
    for (size_t p = 0; p < n; ++p) {
        auto& list = byParent[p];
        if (list.empty()) continue;
        const Part& parent = plan.parts[p];
        const auto pf = frames(parent);
        std::stable_sort(list.begin(), list.end(), [&](int a, int b) {
            return nearestStation(parent, plan.parts[size_t(a)].points[0]) < nearestStation(parent, plan.parts[size_t(b)].points[0]);
        });
        // One normal for the whole fan (the parent's thin direction at the middle vane), so the
        // stacking offsets of neighbours never cross.
        double stackStep = 0;
        for (int c : list) stackStep = std::max(stackStep, 2.4*o.vaneThickness*o.vaneWidth*big(plan.parts[size_t(c)].radii.front()));
        for (size_t idx = 0; idx < list.size(); ++idx) {
            const int c = list[idx];
            const Part& f = plan.parts[size_t(c)];
            const size_t s = nearestStation(parent, f.points[0]);
            const Frame& fr = pf[s];
            const Vec3 thin = parent.radii[s][0] >= parent.radii[s][1] ? fr.v : fr.u;
            // The vane's own axis: root -> tip polyline; frame from its first direction.
            const Vec3 axis = unitOr0(sub(f.points.back(), f.points.front()));
            Vec3 nrm = unitOr0(sub(thin, mul(axis, dot(thin, axis))));
            if (len(nrm) == 0) nrm = fr.u;
            const Vec3 wide = unitOr0(cross(nrm, axis));
            const double offset = (double(idx) - .5*double(list.size() - 1))*stackStep;
            double total = 0;
            for (size_t i = 0; i + 1 < f.points.size(); ++i) total += len(sub(f.points[i+1], f.points[i]));
            auto at = [&](double s01, Vec3& centre, double& r) {   // centre and larger radius at arc fraction
                double want = s01*total, run = 0;
                for (size_t i = 0; i + 1 < f.points.size(); ++i) {
                    const double l = len(sub(f.points[i+1], f.points[i]));
                    if (run + l >= want || i + 2 == f.points.size()) {
                        const double k = l > 0 ? std::clamp((want - run)/l, 0., 1.) : 0;
                        for (int q = 0; q < 3; ++q) centre[q] = f.points[i][q] + (f.points[i+1][q] - f.points[i][q])*k;
                        r = big(f.radii[i]) + (big(f.radii[i+1]) - big(f.radii[i]))*k;
                        return;
                    }
                    run += l;
                }
            };
            // Lanceolate outline: narrow quill at the root, widest at a third, rounded to the tip.
            auto outline = [](double s01) {
                const double rise = .45 + .55*std::sin(.5*3.14159265358979323846*std::min(s01/.3, 1.));
                const double fall = s01 < .45 ? 1. : std::pow(std::max(0., std::cos(.5*3.14159265358979323846*(s01 - .45)/.55)), .8);
                return rise*fall;
            };
            const double rootR = big(f.radii.front());
            std::vector<int> loops, owners;
            const int R = o.vaneRings;
            const int A = o.vaneAround;
            for (int r = 0; r < R; ++r) {   // rings at s in [0, 1): the tip is the end pole
                const double s01 = double(r)/R;
                Vec3 centre{};
                double rad = 0;
                at(s01, centre, rad);
                const double hw = std::max(o.vaneWidth*rootR*outline(s01), 1e-5);
                const double ht = std::max(o.vaneThickness*hw, 4e-6);
                centre = add(centre, mul(nrm, offset));
                loops.push_back(int(m.positions.size()));
                owners.push_back(c);
                for (int j = 0; j < A; ++j) {
                    const double a = 2*pi*j/A;
                    m.positions.push_back(add(centre, add(mul(wide, std::cos(a)*hw), mul(nrm, std::sin(a)*ht))));
                }
            }
            Vec3 root{}, tip{};
            double rr = 0;
            at(0, root, rr);
            at(1, tip, rr);
            const double rootHw = std::max(o.vaneWidth*big(f.radii.front())*outline(0), 1e-5);
            const int startPole = int(m.positions.size());
            m.positions.push_back(add(add(root, mul(axis, -.5*rootHw)), mul(nrm, offset)));
            const int endPole = int(m.positions.size());
            m.positions.push_back(add(tip, mul(nrm, offset)));
            out.tube(loops, owners, A, startPole, endPole);
        }
    }
    return m;
}

}  // namespace aiverse::genesis::morph
