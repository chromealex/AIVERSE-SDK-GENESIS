#pragma once
// Rotation-minimising station frames of a part axis (morphospace/sections.py).
#include "MorphPlan.h"

namespace aiverse::genesis::morph {

// struct Frame is in MorphPlan.h (plan digits use the frames).

namespace detail {
inline double len3(const Vec3& a) { return pyHypot(a); }  // CPython hypot(*a), bit for bit
inline Vec3 unit3(const Vec3& a) {
    double d = len3(a);
    require(d > 0 && std::isfinite(d), "undefined axis");
    return {a[0]/d, a[1]/d, a[2]/d};
}
inline Frame basis(const Vec3& t, const Vec3& hint) {
    Vec3 v = cross(t, hint);
    if (len3(v) <= 1e-12) {
        const Vec3 axes[3] = {{1., 0., 0.}, {0., 1., 0.}, {0., 0., 1.}};
        int best = 0;
        for (int i = 1; i < 3; ++i)
            if (std::fabs(dot(axes[i], t)) < std::fabs(dot(axes[best], t))) best = i;
        v = cross(t, axes[best]);
    }
    v = unit3(v);
    return {unit3(cross(v, t)), v, t};
}
inline Frame transport(const Frame& f, const Vec3& target) {
    Vec3 axis = cross(f.t, target);
    double sine = len3(axis), cosine = dot(f.t, target);
    if (sine <= 1e-14) {
        require(cosine >= 0, "antiparallel tangents");
        return basis(target, f.u);
    }
    Vec3 k = unit3(axis);
    Vec3 w = cross(k, f.u);
    double s = dot(k, f.u)*(1 - cosine);
    Vec3 hint;
    for (int i = 0; i < 3; ++i) hint[i] = cosine*f.u[i] + sine*w[i] + s*k[i];
    return basis(target, hint);
}
inline Vec3 bisect(const Vec3& a, const Vec3& b) {
    Vec3 mid = add(a, b);
    require(len3(mid) > 1e-12, "axis reversal");
    return unit3(mid);
}
} // namespace detail

inline std::vector<Vec3> tangents(const Part& part) {
    const auto& p = part.points;
    require(p.size() >= 2 && p.size() == part.radii.size(), "invalid stations");
    std::vector<Vec3> steps;
    std::vector<double> lengths;
    double scale = 0;
    for (size_t i = 0; i + 1 < p.size(); ++i) {
        steps.push_back(sub(p[i+1], p[i]));
        lengths.push_back(detail::len3(steps.back()));
        scale = std::max(scale, lengths.back());
    }
    for (auto& q : p)
        for (double x : q) scale = std::max(scale, std::fabs(x));
    require(*std::min_element(lengths.begin(), lengths.end()) > 0, "undefined axis");
    double noise = 64*(std::nextafter(scale, INFINITY) - scale);
    std::vector<size_t> resolved;
    for (size_t i = 0; i < lengths.size(); ++i)
        if (lengths[i] > noise) resolved.push_back(i);
    if (resolved.empty())
        for (size_t i = 0; i < steps.size(); ++i) resolved.push_back(i);
    size_t first = resolved[0];
    Vec3 prev = detail::unit3(steps[first]);
    std::vector<Vec3> result(first + 1, prev);
    for (size_t k = 1; k < resolved.size(); ++k) {
        size_t i = resolved[k];
        Vec3 d = detail::unit3(steps[i]);
        Vec3 b = detail::bisect(prev, d);
        for (size_t n = 0; n < i - first; ++n) result.push_back(b);
        first = i;
        prev = d;
    }
    for (size_t n = 0; n < steps.size() - first; ++n) result.push_back(prev);
    return result;
}

inline std::vector<Frame> frames(const Part& part) {
    auto dirs = tangents(part);
    Vec3 hint = detail::unit3(part.up ? *part.up : Vec3{1., 0., 0.});
    std::vector<Frame> out{detail::basis(dirs[0], hint)};
    for (size_t i = 1; i < dirs.size(); ++i) out.push_back(detail::transport(out.back(), dirs[i]));
    return out;
}

struct Sample {
    Vec3 center;
    Vec2 radii;
    Frame frame;
};

inline Sample sample(const Part& part, size_t i, double f, const std::vector<Frame>& basis) {
    const auto& p = part.points;
    const auto& r = part.radii;
    if (f == 0 || f == 1) {
        size_t j = i + (size_t)f;
        return {p[j], r[j], basis[j]};
    }
    Vec3 a = basis[i].t, b = basis[i+1].t;
    double angle = std::atan2(detail::len3(cross(a, b)), dot(a, b));
    Vec3 tangent = a;
    if (angle > 1e-14) {
        Vec3 m;
        for (int k = 0; k < 3; ++k) m[k] = std::sin((1 - f)*angle)*a[k] + std::sin(f*angle)*b[k];
        tangent = detail::unit3(m);
    }
    Vec3 c;
    Vec2 rr;
    for (int k = 0; k < 3; ++k) c[k] = (1 - f)*p[i][k] + f*p[i+1][k];
    for (int k = 0; k < 2; ++k) rr[k] = (1 - f)*r[i][k] + f*r[i+1][k];
    return {c, rr, detail::transport(basis[i], tangent)};
}

} // namespace aiverse::genesis::morph
