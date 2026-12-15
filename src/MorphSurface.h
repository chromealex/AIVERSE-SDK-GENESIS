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

// pyHypot (CPython math.hypot) is in MorphPlan.h.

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
// tolerant: a vertex whose face normals cancel takes the normal of its first face
// (export repair, MorphRepair.h) instead of failing.
inline std::vector<Vec3> angleNormals(const std::vector<Vec3>& positions, const std::vector<int>& indices, bool tolerant = false) {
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
    if (tolerant) {
        std::vector<Vec3> first(positions.size(), Vec3{0., 0., 0.});
        for (size_t i = indices.size(); i >= 3; i -= 3) {
            const Vec3& x = positions[indices[i-3]];
            Vec3 n = cross(sub(positions[indices[i-2]], x), sub(positions[indices[i-1]], x));
            for (size_t k = i - 3; k < i; ++k) first[indices[k]] = n;
        }
        for (size_t v = 0; v < acc.size(); ++v) {
            double s = pyHypot(acc[v]);
            out.push_back(s != 0. && std::isfinite(s) && s > 1e-9 ? pyUnit(acc[v]) : pyUnit(first[v]));
        }
        return out;
    }
    for (auto& v : acc) out.push_back(pyUnit(v));
    return out;
}

// A labelled triangle mesh (any mesher) -> export surface. Positions are
// rounded to float32 (Q1 also wants them unique, mesh.finish checks that;
// coincident vertices still share one skin binding); a vertex takes the colour of the
// lowest plan part among its faces (the parent side of a join loop).
inline Surface makeSurface(const Plan& plan, const std::vector<Vec3>& positions,
                           const std::vector<std::array<int, 3>>& faces, const std::vector<int>& owners,
                           bool tolerant = false) {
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
    s.normals = angleNormals(s.positions, s.indices, tolerant);
    return s;
}

}  // namespace aiverse::genesis::morph
