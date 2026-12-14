#pragma once
// Smooth implicit body of a plan: elliptic swept segments with domed ends,
// blended inside a part and across parts with a polynomial smooth minimum.
#include "MorphSections.h"
#include <limits>
#include <unordered_map>

namespace aiverse::genesis::morph {

struct SdfOptions {
    double innerBlend = .30;  // segment joints of one part, times local minor radius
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
};

struct Probe {
    double d;        // blended signed distance
    int owner;       // part with the least unblended distance
    double feature;  // smallest radius of curvature among nearby parts (conservative)
    double local;    // radius of curvature of the surface near q (owner section, active blends)
};

class Body {
public:
    Body(const Plan& plan, SdfOptions opt = {}) : plan(plan), opt(opt) {
        lo = {INFINITY, INFINITY, INFINITY};
        hi = {-INFINITY, -INFINITY, -INFINITY};
        for (size_t pi = 0; pi < plan.parts.size(); ++pi) {
            const auto& part = plan.parts[pi];
            auto fr = frames(part);
            double total = 0;
            size_t n = part.points.size();
            for (size_t i = 0; i + 1 < n; ++i) total += norm(sub(part.points[i+1], part.points[i]));
            // Smooth sweep: centripetal Catmull-Rom axis and monotone cubic radii
            // through the stations, so ridges and bends are rounded, not creased.
            std::vector<Vec3> pts;
            std::vector<Vec2> rad;
            std::vector<Vec3> ups;
            for (size_t i = 0; i + 1 < n; ++i) {
                double bend = std::acos(std::clamp(dot(fr[i].t, fr[i+1].t), -1., 1.));
                double change = 0;
                for (int k = 0; k < 2; ++k)
                    change = std::max(change, std::fabs(std::log(part.radii[i+1][k]/part.radii[i][k])));
                int steps = std::clamp((int)std::ceil(std::max(bend/(8*PI/180), change/.08)), 1, 12);
                for (int j = 0; j < steps; ++j) {
                    double f = (double)j/steps;
                    pts.push_back(spline(part.points, i, f));
                    rad.push_back({pchip(part.radii, i, f, 0), pchip(part.radii, i, f, 1)});
                    ups.push_back(add(scale(fr[i].u, 1 - f), fr[i+1].u, f));
                }
            }
            pts.push_back(part.points.back());
            rad.push_back(part.radii.back());
            ups.push_back(fr.back().u);
            size_t m = pts.size();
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
                bool rootStart = i == 0 && part.parent < 0;
                bool freeEnd = i + 2 == m;
                double m0 = std::min(s.r0[0], s.r0[1]), m1 = std::min(s.r1[0], s.r1[1]);
                // Free ends: a dome short against the axis, never flatter than .35 of the minor radius.
                s.cap0 = rootStart ? std::min(m0, std::max(opt.capLength*total, .35*m0)) : m0;
                s.cap1 = freeEnd ? std::min(m1, std::max(opt.capLength*total, .35*m1)) : m1;
                s.part = (int)pi;
                segments.push_back(s);
                double reach = std::max({s.r0[0], s.r0[1], s.r1[0], s.r1[1], s.cap0, s.cap1});
                for (int k = 0; k < 3; ++k) {
                    double a = s.p0[k], b = pts[i+1][k];
                    lo[k] = std::min(lo[k], std::min(a, b) - reach);
                    hi[k] = std::max(hi[k], std::max(a, b) + reach);
                }
            }
        }
        buildGrid();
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
        forCandidates(q, radius, [&](int si) {
            const auto& s = segments[si];
            double r, f, ring;
            double d = segmentDistance(s, q, r, f, ring);
            if (d - radius < 4*f + .25*r) {
                if (debug && f < feature) std::fprintf(stderr, "seg %d part %d d %g f %g r %g\n", si, s.part, d, f, r);
                feature = std::min(feature, f);
            }
            for (auto& a : acc)
                if (a.part == s.part) {
                    double k = opt.innerBlend*std::min(a.r, r);
                    if (std::fabs(a.d - d) < k) a.ring = std::min({a.ring, ring, k});
                    double m = smin(a.d, d, k);
                    if (d < a.d) a.r = r, a.ring = std::fabs(a.d - d) < k ? std::min(a.ring, ring) : ring;
                    a.d = m;
                    return;
                }
            acc.push_back({s.part, d, r, ring});
        });
        if (acc.empty()) return {margin, -1, INFINITY, INFINITY};
        // Parents precede children in the plan, so blend in plan order.
        std::sort(acc.begin(), acc.end(), [](const Acc& a, const Acc& b) { return a.part < b.part; });
        double raw = INFINITY, cur = INFINITY, curR = 0, local = INFINITY;
        for (auto& a : acc) {
            if (a.d < raw) raw = a.d, owner = a.part;
            if (cur == INFINITY) {
                cur = a.d;
                curR = a.r;
                local = a.ring;
                continue;
            }
            double k = opt.outerBlend*std::min(curR, a.r);
            bool active = std::fabs(cur - a.d) < k;
            feature = std::min(feature, std::fabs(cur - a.d) < 2*k ? k : feature);
            if (active) local = std::min({local, a.ring, k});
            else if (a.d < cur) local = a.ring;
            double m = smin(cur, a.d, k);
            if (a.d < cur) curR = a.r;
            cur = m;
        }
        best = std::min(cur, margin);
        return {best, owner, feature, local};
    }
    double operator()(const Vec3& q) const { return probe(q).d; }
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
        for (size_t i = 0; i < segments.size(); ++i)
            if (segments[i].part == part) {
                double r, f;
                best = std::min(best, segmentDistance(segments[i], q, r, f));
            }
        return best;
    }
    double margin = 0;
    bool debug = false;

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
    static double smin(double a, double b, double k) {
        if (k <= 0) return std::min(a, b);
        double h = std::max(k - std::fabs(a - b), 0.)/k;
        return std::min(a, b) - h*h*k*.25;
    }
    // Approximate signed distance to an elliptic swept segment with domed ends.
    static double segmentDistance(const Segment& s, const Vec3& q, double& minor, double& feature) {
        double ring;
        return segmentDistance(s, q, minor, feature, ring);
    }
    static double segmentDistance(const Segment& s, const Vec3& q, double& minor, double& feature, double& ring) {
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
        double k2 = std::sqrt(x*x/(a*a) + y*y/(b*b));
        double ct = k2 > 1e-12 ? x/a/k2 : 1, st = k2 > 1e-12 ? y/b/k2 : 0;
        ring = std::pow(a*a*st*st + b*b*ct*ct, 1.5)/(a*b);
        if (z > 0) ring = std::min(ring, c*c/major);
        return k0*(k0 - 1)/k1;
    }

    // Uniform hash grid of segment bounds.
    double cell = 1;
    std::unordered_map<std::uint64_t, std::vector<int>> grid;
    static std::uint64_t key(long x, long y, long z) {
        return ((std::uint64_t)(x & 0x1fffff) << 42) | ((std::uint64_t)(y & 0x1fffff) << 21) | (std::uint64_t)(z & 0x1fffff);
    }
    void buildGrid() {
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
