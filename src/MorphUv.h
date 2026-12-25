#pragma once
// Morphospace UVs: signed box charts for repeating tiles (port of morphospace/uv.py).
// Each face picks the axis-aligned projection with the largest area whose
// derivatives agree with all three smooth corner normals, or a local planar
// chart. Vertices are duplicated per chart; original vertices come first.
#include "MorphSurface.h"

namespace aiverse::genesis::morph {

namespace uvd {

inline double area(const Vec2& a, const Vec2& b, const Vec2& c) {
    return (b[0]-a[0])*(c[1]-a[1]) - (c[0]-a[0])*(b[1]-a[1]);
}

struct Chart {
    std::pair<int, long long> key;  // (axis, sign) or (3, face)
    std::array<Vec2, 3> coords;
    Vec3 v;
};

// comb: the body axis (0, 1, 2) the hair of this face lies along, -1 for the plain charts of uv.py. The
// chart is then turned so that v follows that axis: hair runs along the back and down the legs.
inline Chart chart(const std::array<Vec3, 3>& points, const std::array<Vec3, 3>& ns, double scale, long long face, int comb = -1) {
    const Vec3 &a = points[0], &b = points[1], &c = points[2];
    Vec3 d = sub(b, a), e = sub(c, a);
    Vec3 normal = pyUnit(cross(d, e), "degenerate frame");
    for (auto& n : ns)
        if (dot(n, normal) <= 0) fail("face " + std::to_string(face) + " has back-facing corner normal");
    std::array<int, 3> order{0, 1, 2};
    std::stable_sort(order.begin(), order.end(),
                     [&](int x, int y) { return -std::fabs(normal[x]) < -std::fabs(normal[y]); });
    for (int k : order) {
        double sign = normal[k] > 0 ? 1. : -1.;
        bool skip = normal[k] == 0.;
        for (auto& n : ns) skip |= sign*n[k] <= 0;
        if (skip) continue;
        int i = (k + 1) % 3, j = (k + 2) % 3;
        double us = sign;
        if (comb == i) std::swap(i, j), us = -sign;   // a mirrored pair of axes keeps its handedness by the sign of u
        std::array<Vec2, 3> coords;
        for (int m = 0; m < 3; ++m) coords[m] = {f32(us*points[m][i]*scale), f32(points[m][j]*scale)};
        if (area(coords[0], coords[1], coords[2]) <= 0) continue;
        Vec3 v{j == 0 ? 1. : 0., j == 1 ? 1. : 0., j == 2 ? 1. : 0.};
        Vec3 u{i == 0 ? us : 0., i == 1 ? us : 0., i == 2 ? us : 0.};
        Vec3 du = cross(v, normal), dv = cross(normal, u);
        bool ok = true;
        for (auto& n : ns) {
            Vec3 t = f32(pyUnit(cross(v, n), "degenerate frame"));
            if (dot(t, du) <= 1e-7 || dot(cross(n, t), dv) <= 1e-7) {
                ok = false;
                break;
            }
        }
        if (ok) return {{comb == (k + 1) % 3 ? k + 4 : k, (long long)sign}, coords, v};
    }
    Vec3 u = pyUnit(d, "degenerate frame");
    Vec3 v = cross(normal, u);
    std::array<Vec2, 3> coords{Vec2{0., 0.}, Vec2{f32(pyHypot(d)*scale), 0.},
                               Vec2{f32(dot(e, u)*scale), f32(dot(e, v)*scale)}};
    if (area(coords[0], coords[1], coords[2]) <= 0) fail("face " + std::to_string(face) + " has collapsed UV");
    return {{3, face}, coords, v};
}

}  // namespace uvd

// uv.build: fills uvs, tangents and sources; duplicates seam vertices.
// comb: per part, the axis its hair lies along (chart()); empty = the plain charts.
inline Surface unwrap(const Surface& in, const std::vector<int>& comb = {}) {
    size_t size = in.positions.size();
    const auto& ids = in.indices;
    require(!ids.empty() && ids.size() % 3 == 0 && in.normals.size() == size && in.colors.size() == size,
            "surface cardinality");
    require(in.faceParts.size() == ids.size()/3, "face ownership cardinality");
    std::vector<Vec3> pos(size), ns(size);
    for (size_t i = 0; i < size; ++i) {
        pos[i] = f32(in.positions[i]);
        ns[i] = f32(in.normals[i]);
        require(std::fabs(pyHypot(ns[i]) - 1) <= 1e-4, "normal length");
    }
    double span = 0;
    for (int k = 0; k < 3; ++k) {
        double lo = INFINITY, hi = -INFINITY;
        for (auto& p : pos) lo = std::min(lo, p[k]), hi = std::max(hi, p[k]);
        span = std::max(span, hi - lo);
    }
    require(span != 0., "zero extent");
    int e;
    std::frexp(span, &e);
    double scale = std::ldexp(1., 4 - e);
    std::vector<int> sources(size);
    for (size_t i = 0; i < size; ++i) sources[i] = (int)i;
    std::vector<Vec2> uv(size);
    std::vector<Vec4> tangents(size);
    std::vector<char> set(size, 0);
    std::vector<int> indices;
    indices.reserve(ids.size());
    std::map<std::pair<int, std::pair<int, long long>>, int> copies;
    for (size_t start = 0; start < ids.size(); start += 3) {
        std::array<int, 3> tri{ids[start], ids[start+1], ids[start+2]};
        for (int i : tri) require(i >= 0 && i < (int)size, "invalid index");
        auto c = uvd::chart({pos[tri[0]], pos[tri[1]], pos[tri[2]]}, {ns[tri[0]], ns[tri[1]], ns[tri[2]]}, scale,
                            (long long)(start/3), comb.empty() ? -1 : comb[(size_t)in.faceParts[start/3]]);
        for (int m = 0; m < 3; ++m) {
            int i = tri[m];
            auto key = std::make_pair(i, c.key);
            auto it = copies.find(key);
            if (it == copies.end()) {
                int k = i;
                if (set[i]) {
                    k = (int)sources.size();
                    sources.push_back(i);
                    uv.push_back({});
                    tangents.push_back({});
                    set.push_back(0);
                }
                it = copies.emplace(key, k).first;
                set[k] = 1;
                uv[k] = c.coords[m];
                Vec3 t = f32(pyUnit(cross(c.v, ns[i]), "degenerate frame"));
                tangents[k] = {t[0], t[1], t[2], 1.};
            }
            indices.push_back(it->second);
        }
    }
    for (char s : set) require(s, "unused vertex");
    Surface out;
    out.indices = std::move(indices);
    out.faceParts = in.faceParts;
    out.uvs = std::move(uv);
    out.tangents = std::move(tangents);
    for (int s : sources) {
        out.positions.push_back(in.positions[s]);
        out.normals.push_back(in.normals[s]);
        out.colors.push_back(in.colors[s]);
    }
    out.sources = std::move(sources);
    return out;
}

}  // namespace aiverse::genesis::morph
