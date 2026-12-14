#pragma once
// Morphospace export surface: an indexed, welded triangle solid with a part
// label per face, the hand-off between a mesher and the export stages
// (MorphUv.h, MorphRig.h, MorphMaterials.h, MorphGlb.h).
// Arithmetic mirrors morphospace/mesh.py (angle_normals) operation by operation.
#include "MorphPlan.h"
#include <cfloat>
#include <map>

namespace aiverse::genesis::morph {

using Vec4 = std::array<double, 4>;

// Python float -> struct "<f" -> float. Rejects values that overflow float32.
inline double f32(double x) {
    require(std::isfinite(x) && std::fabs(x) <= 3.4028234663852886e38, "float32 overflow");
    return (double)(float)x;
}
inline Vec3 f32(const Vec3& p) { return {f32(p[0]), f32(p[1]), f32(p[2])}; }

namespace detail {
// CPython math.hypot (vector_norm, 3.10+): lossless scaling and compensated sum.
struct DL {
    double hi, lo;
};
inline DL dlFastSum(double a, double b) {
    double x = a + b;
    return {x, (a - x) + b};
}
inline DL dlMul(double x, double y) {
    double z = x*y;
    return {z, std::fma(x, y, -z)};
}
}  // namespace detail

template <size_t N>
inline double pyHypot(const std::array<double, N>& in) {
    std::array<double, N> vec{};
    double max = 0;
    bool nan = false;
    for (size_t i = 0; i < N; ++i) {
        vec[i] = std::fabs(in[i]);
        nan |= std::isnan(vec[i]);
        if (vec[i] > max) max = vec[i];
    }
    if (std::isinf(max)) return max;
    if (nan) return NAN;
    if (max == 0. || N <= 1) return max;
    int e;
    std::frexp(max, &e);
    if (e < -1023) {
        for (auto& x : vec) x /= DBL_MIN;
        return DBL_MIN*pyHypot(vec);
    }
    double scale = std::ldexp(1., -e), csum = 1., frac1 = 0., frac2 = 0.;
    for (double x : vec) {
        x *= scale;
        auto pr = detail::dlMul(x, x);
        auto sm = detail::dlFastSum(csum, pr.hi);
        csum = sm.hi;
        frac1 += pr.lo;
        frac2 += sm.lo;
    }
    double h = std::sqrt(csum - 1. + (frac1 + frac2));
    auto pr = detail::dlMul(-h, h);
    auto sm = detail::dlFastSum(csum, pr.hi);
    csum = sm.hi;
    frac1 += pr.lo;
    frac2 += sm.lo;
    double x = csum - 1. + (frac1 + frac2);
    h += x/(2.*h);
    return h/scale;
}
inline double pyHypot(double a, double b) { return pyHypot(std::array<double, 2>{a, b}); }
inline double pyHypot(const Vec3& a) { return pyHypot<3>(a); }

// Python `_unit` of mesh.py and uv.py: hypot, then divide each component.
inline Vec3 pyUnit(const Vec3& a, const char* message = "degenerate direction") {
    double s = pyHypot(a);
    require(s != 0. && std::isfinite(s), message);
    return {a[0]/s, a[1]/s, a[2]/s};
}

struct Surface {
    std::vector<Vec3> positions;  // float32 values
    std::vector<Vec3> normals;    // unit, one per vertex
    std::vector<Vec4> colors;     // linear RGBA, alpha 1
    std::vector<int> indices;     // 3 per face, counter-clockwise outside
    std::vector<int> faceParts;   // plan part index per face
    // Filled by uv(): one entry per (possibly duplicated) vertex.
    std::vector<Vec2> uvs;
    std::vector<Vec4> tangents;
    std::vector<int> sources;  // original welded vertex of each vertex
    size_t faces() const { return faceParts.size(); }
};

// mesh.angle_normals: angle-weighted face normals per welded vertex.
inline std::vector<Vec3> angleNormals(const std::vector<Vec3>& positions, const std::vector<int>& indices) {
    require(!indices.empty() && indices.size() % 3 == 0, "triangle indices");
    std::vector<Vec3> acc(positions.size(), Vec3{0., 0., 0.});
    for (size_t i = 0; i < indices.size(); i += 3) {
        int a = indices[i], b = indices[i+1], c = indices[i+2];
        require(std::min({a, b, c}) >= 0 && std::max({a, b, c}) < (int)positions.size(), "vertex index");
        const Vec3 &x = positions[a], &y = positions[b], &z = positions[c];
        Vec3 ab = sub(y, x), ac = sub(z, x), bc = sub(z, y);
        Vec3 n = cross(ab, ac);
        double area = pyHypot(n);
        if (area == 0. || !std::isfinite(area)) fail("degenerate triangle=" + std::to_string(i/3));
        const std::pair<int, double> corners[3] = {{a, dot(ab, ac)}, {b, -dot(ab, bc)}, {c, dot(ac, bc)}};
        for (auto [vertex, d] : corners) {
            double s = std::atan2(area, d)/area;
            Vec3& v = acc[vertex];
            v[0] += n[0]*s;
            v[1] += n[1]*s;
            v[2] += n[2]*s;
        }
    }
    std::vector<Vec3> out;
    out.reserve(acc.size());
    for (auto& v : acc) out.push_back(pyUnit(v));
    return out;
}

// A labelled triangle mesh (any mesher) -> export surface. Positions are
// rounded to float32 (Q1 also wants them unique, mesh.finish checks that;
// coincident vertices still share one skin binding); a vertex takes the colour of the
// lowest plan part among its faces (the parent side of a join loop).
inline Surface makeSurface(const Plan& plan, const std::vector<Vec3>& positions,
                           const std::vector<std::array<int, 3>>& faces, const std::vector<int>& owners) {
    require(!faces.empty() && faces.size() == owners.size(), "face labels");
    Surface s;
    s.positions.reserve(positions.size());
    for (auto& p : positions) s.positions.push_back(f32(p));
    std::vector<int> lowest(positions.size(), INT32_MAX);
    for (size_t f = 0; f < faces.size(); ++f) {
        require(owners[f] >= 0 && owners[f] < (int)plan.parts.size(), "unknown face owner");
        for (int v : faces[f]) {
            require(v >= 0 && v < (int)positions.size(), "vertex index");
            s.indices.push_back(v);
            lowest[v] = std::min(lowest[v], owners[f]);
        }
        s.faceParts.push_back(owners[f]);
    }
    for (int part : lowest) {
        require(part != INT32_MAX, "unused vertex");
        s.colors.push_back(plan.parts[part].color);
    }
    s.normals = angleNormals(s.positions, s.indices);
    return s;
}

}  // namespace aiverse::genesis::morph
