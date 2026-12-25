#pragma once
// Levels of detail for game bodies and plants (docs/morph-runtime.md, "Levels of detail").
//
// A coarser level is a new index list over the same vertex table (skin weights, UVs, colours and
// blendshapes stay shared), so a skinned body keeps its skeleton and clips at every level and the
// GLB grows only by the indices. The faces come from quadric-error edge collapses (Garland and
// Heckbert 1997) on the welded mesh: each collapse moves one vertex onto a neighbour (no new
// positions), refuses to flip a face or to pinch the surface (the two ends must share exactly the
// two neighbours of their common faces), and the corners of a surviving face are mapped back to a
// copy of the kept vertex in the face's own part, so UV charts and materials hold. Deterministic:
// ties break by vertex index.
#include "MorphSurface.h"
#include <algorithm>
#include <cmath>
#include <queue>
#include <tuple>
#include <unordered_map>
#include <vector>

namespace aiverse::genesis::morph {

struct LodMesh {
    std::vector<int> indices;   // 3 per face, into the surface's vertex table
    std::vector<int> faces;     // the surface face each one comes from (material, part)
};

namespace lod {

using Quadric = std::array<double, 10>;   // symmetric 4x4: xx xy xz xw yy yz yw zz zw ww

inline Quadric plane(const Vec3& n, double d, double w) {
    const double a = n[0], b = n[1], c = n[2];
    return {w*a*a, w*a*b, w*a*c, w*a*d, w*b*b, w*b*c, w*b*d, w*c*c, w*c*d, w*d*d};
}
inline void accumulate(Quadric& q, const Quadric& r) { for (int i = 0; i < 10; ++i) q[size_t(i)] += r[size_t(i)]; }
inline double error(const Quadric& q, const Vec3& p) {
    const double x = p[0], y = p[1], z = p[2];
    return q[0]*x*x + 2*q[1]*x*y + 2*q[2]*x*z + 2*q[3]*x + q[4]*y*y + 2*q[5]*y*z + 2*q[6]*y + q[7]*z*z + 2*q[8]*z + q[9];
}

}  // namespace lod

// About `ratio` x the surface's faces (never below 4 per part that had faces at the start).
// Loose pieces (connected welded components) smaller than `dropSmaller` x the mesh's bounding
// diagonal are left out first: a far crown keeps its clumps and loses its single leaves, which
// would be under a pixel there and cannot collapse below a few faces each.
inline LodMesh simplify(const Surface& s, double ratio, double dropSmaller = 0) {
    using namespace lod;
    const size_t nf = s.faceParts.size();
    require(nf*3 == s.indices.size() && ratio > 0 && ratio <= 1, "lod: surface");
    // Welded vertices: the unwrap's sources, else the vertex itself.
    const size_t nv = s.positions.size();
    std::vector<int> weld(nv);
    int nw = 0;
    if (s.sources.size() == nv) {
        for (size_t i = 0; i < nv; ++i) weld[i] = s.sources[i], nw = std::max(nw, s.sources[i] + 1);
    } else {
        for (size_t i = 0; i < nv; ++i) weld[i] = int(i);
        nw = int(nv);
    }
    std::vector<Vec3> pos(static_cast<size_t>(nw), Vec3{0, 0, 0});
    for (size_t i = 0; i < nv; ++i) pos[size_t(weld[i])] = s.positions[i];
    std::vector<std::array<int, 3>> face(nf);
    std::vector<char> alive(nf, 1);
    std::vector<std::vector<int>> around(static_cast<size_t>(nw));   // faces at each welded vertex (may hold dead ones)
    std::vector<Quadric> quad(static_cast<size_t>(nw), Quadric{});
    size_t live = 0;
    for (size_t f = 0; f < nf; ++f) {
        for (int k = 0; k < 3; ++k) face[f][size_t(k)] = weld[size_t(s.indices[3*f + size_t(k)])];
        const auto& t = face[f];
        if (t[0] == t[1] || t[1] == t[2] || t[0] == t[2]) { alive[f] = 0; continue; }
        const Vec3 n = cross(sub(pos[size_t(t[1])], pos[size_t(t[0])]), sub(pos[size_t(t[2])], pos[size_t(t[0])]));
        const double a = norm(n);
        if (a > 0) {
            const Vec3 u = scale(n, 1/a);
            const Quadric q = plane(u, -dot(u, pos[size_t(t[0])]), .5*a);
            for (int v : t) accumulate(quad[size_t(v)], q);
        }
        for (int v : t) around[size_t(v)].push_back(int(f));
        ++live;
    }
    // Open edges (cut UV seams are welded; these are real borders) hold their place: a plane
    // through the edge, perpendicular to its face, weighted heavily.
    {
        std::unordered_map<std::uint64_t, std::pair<int, int>> edges;
        for (size_t f = 0; f < nf; ++f) {
            if (!alive[f]) continue;
            for (int k = 0; k < 3; ++k) {
                const int a = face[f][size_t(k)], b = face[f][size_t((k + 1)%3)];
                const std::uint64_t key = (std::uint64_t(std::min(a, b)) << 32) | std::uint64_t(std::max(a, b));
                auto it = edges.find(key);
                if (it == edges.end()) edges[key] = {int(f), 1};
                else ++it->second.second;
            }
        }
        for (const auto& [key, e] : edges) {
            if (e.second != 1) continue;
            const int a = int(key >> 32), b = int(key & 0xffffffffu);
            const auto& t = face[size_t(e.first)];
            const Vec3 n = cross(sub(pos[size_t(t[1])], pos[size_t(t[0])]), sub(pos[size_t(t[2])], pos[size_t(t[0])]));
            const Vec3 along = sub(pos[size_t(b)], pos[size_t(a)]);
            Vec3 side = cross(along, n);
            const double l = norm(side);
            if (!(l > 0)) continue;
            side = scale(side, 1/l);
            const Quadric q = plane(side, -dot(side, pos[size_t(a)]), 100*dot(along, along));
            accumulate(quad[size_t(a)], q);
            accumulate(quad[size_t(b)], q);
        }
    }
    // Loose pieces: welded components of the live faces, with their bounding diagonals.
    struct Piece { double size; int first; int faces; };
    auto pieces = [&](std::vector<int>& of, double& whole) {
        std::vector<int> root(static_cast<size_t>(nw));
        for (int i = 0; i < nw; ++i) root[size_t(i)] = i;
        auto find = [&](int x) {
            while (root[size_t(x)] != x) x = root[size_t(x)] = root[size_t(root[size_t(x)])];
            return x;
        };
        for (size_t f = 0; f < nf; ++f)
            if (alive[f])
                for (int k = 1; k < 3; ++k) {
                    const int a = find(face[f][0]), b = find(face[f][size_t(k)]);
                    if (a != b) root[size_t(std::max(a, b))] = std::min(a, b);
                }
        std::vector<Vec3> lo(static_cast<size_t>(nw), Vec3{1e300, 1e300, 1e300});
        std::vector<Vec3> hi(static_cast<size_t>(nw), Vec3{-1e300, -1e300, -1e300});
        std::vector<int> count(static_cast<size_t>(nw), 0), first(static_cast<size_t>(nw), -1);
        Vec3 all0{1e300, 1e300, 1e300}, all1{-1e300, -1e300, -1e300};
        of.assign(nf, -1);
        for (size_t f = 0; f < nf; ++f) {
            if (!alive[f]) continue;
            const int r = find(face[f][0]);
            of[f] = r;
            ++count[size_t(r)];
            if (first[size_t(r)] < 0) first[size_t(r)] = int(f);
            for (int v : face[f])
                for (size_t c = 0; c < 3; ++c) {
                    lo[size_t(r)][c] = std::min(lo[size_t(r)][c], pos[size_t(v)][c]);
                    hi[size_t(r)][c] = std::max(hi[size_t(r)][c], pos[size_t(v)][c]);
                    all0[c] = std::min(all0[c], pos[size_t(v)][c]);
                    all1[c] = std::max(all1[c], pos[size_t(v)][c]);
                }
        }
        whole = norm(sub(all1, all0));
        std::vector<Piece> out(static_cast<size_t>(nw), Piece{0, -1, 0});
        for (int r = 0; r < nw; ++r)
            if (count[size_t(r)] > 0) out[size_t(r)] = {norm(sub(hi[size_t(r)], lo[size_t(r)])), first[size_t(r)], count[size_t(r)]};
        return out;
    };
    auto dropPieces = [&](const std::vector<int>& of, const std::vector<char>& gone) {
        for (size_t f = 0; f < nf; ++f)
            if (alive[f] && gone[size_t(of[f])]) alive[f] = 0, --live;
    };
    const size_t start = live;
    if (dropSmaller > 0) {
        std::vector<int> of;
        double whole = 0;
        const auto ps = pieces(of, whole);
        size_t small = 0;
        for (const auto& p : ps) small += p.faces > 0 && p.size < dropSmaller*whole ? size_t(p.faces) : 0;
        if (small < live) {
            std::vector<char> gone(static_cast<size_t>(nw), 0);
            for (int r = 0; r < nw; ++r) gone[size_t(r)] = ps[size_t(r)].faces > 0 && ps[size_t(r)].size < dropSmaller*whole;
            dropPieces(of, gone);
        }
    }
    std::vector<int> into(static_cast<size_t>(nw));
    for (int i = 0; i < nw; ++i) into[size_t(i)] = i;
    std::vector<int> stamp(static_cast<size_t>(nw), 0);
    auto neighbours = [&](int v, std::vector<int>& out) {
        out.clear();
        for (int f : around[size_t(v)])
            if (alive[size_t(f)])
                for (int w : face[size_t(f)]) if (w != v) out.push_back(w);
        std::sort(out.begin(), out.end());
        out.erase(std::unique(out.begin(), out.end()), out.end());
    };
    using Item = std::tuple<double, int, int, int>;   // cost, from, to, stamp of from
    std::priority_queue<Item, std::vector<Item>, std::greater<Item>> heap;
    auto offer = [&](int a, int b) {
        Quadric q = quad[size_t(a)];
        accumulate(q, quad[size_t(b)]);
        const double ab = error(q, pos[size_t(b)]), ba = error(q, pos[size_t(a)]);
        if (ab <= ba) heap.push({ab, a, b, stamp[size_t(a)]});
        else heap.push({ba, b, a, stamp[size_t(b)]});
    };
    std::vector<int> nb, na;
    for (int v = 0; v < nw; ++v) {
        neighbours(v, nb);
        for (int w : nb) if (v < w) offer(v, w);
    }
    // Faces per part: a part never drops below 4 faces (eyes, claws stay).
    std::vector<int> partFaces;
    for (size_t f = 0; f < nf; ++f)
        if (alive[f]) {
            const int p = s.faceParts[f];
            if (p >= int(partFaces.size())) partFaces.resize(size_t(p) + 1, 0);
            ++partFaces[size_t(p)];
        }
    const size_t target = std::max<size_t>(size_t(double(start)*ratio), 4);
    while (live > target && !heap.empty()) {
        auto [cost, u, v, st] = heap.top();
        heap.pop();
        if (into[size_t(u)] != u || into[size_t(v)] != v || st != stamp[size_t(u)]) continue;
        // Link condition: u and v share exactly the vertices of their common faces.
        neighbours(u, na);
        neighbours(v, nb);
        if (!std::binary_search(na.begin(), na.end(), v)) continue;
        int shared = 0, common = 0;
        for (int w : na) shared += std::binary_search(nb.begin(), nb.end(), w);
        bool keepPart = true;
        for (int f : around[size_t(u)])
            if (alive[size_t(f)]) {
                const auto& t = face[size_t(f)];
                if (t[0] == v || t[1] == v || t[2] == v) {
                    ++common;
                    if (partFaces[size_t(s.faceParts[size_t(f)])] <= 4) keepPart = false;
                }
            }
        if (shared != common || !keepPart) continue;
        // No face around u may flip or collapse to a sliver.
        bool ok = true;
        for (int f : around[size_t(u)]) {
            if (!alive[size_t(f)]) continue;
            auto t = face[size_t(f)];
            if (t[0] == v || t[1] == v || t[2] == v) continue;
            const Vec3 before = cross(sub(pos[size_t(t[1])], pos[size_t(t[0])]), sub(pos[size_t(t[2])], pos[size_t(t[0])]));
            for (int& x : t) if (x == u) x = v;
            const Vec3 after = cross(sub(pos[size_t(t[1])], pos[size_t(t[0])]), sub(pos[size_t(t[2])], pos[size_t(t[0])]));
            const double nb0 = norm(before), na0 = norm(after);
            if (!(na0 > 1e-12*std::max(nb0, 1e-30)) || dot(before, after) < .3*nb0*na0) { ok = false; break; }
        }
        if (!ok) continue;
        (void)cost;
        for (int f : around[size_t(u)]) {
            if (!alive[size_t(f)]) continue;
            auto& t = face[size_t(f)];
            if (t[0] == v || t[1] == v || t[2] == v) {
                alive[size_t(f)] = 0;
                --live;
                --partFaces[size_t(s.faceParts[size_t(f)])];
                continue;
            }
            for (int& x : t) if (x == u) x = v;
            around[size_t(v)].push_back(f);
        }
        around[size_t(u)].clear();
        into[size_t(u)] = v;
        accumulate(quad[size_t(v)], quad[size_t(u)]);
        ++stamp[size_t(v)];
        neighbours(v, nb);
        for (int w : nb) offer(v, w);
    }
    // Still over budget: the smallest pieces that are down to a handful of faces (single leaves,
    // which cannot collapse below a closed tetrahedron) go next, smallest first.
    if (live > target + target/4) {
        std::vector<int> of;
        double whole = 0;
        const auto ps = pieces(of, whole);
        std::vector<int> order;
        size_t rest = 0;
        for (int r = 0; r < nw; ++r)
            if (ps[size_t(r)].faces > 0) {
                if (ps[size_t(r)].faces <= 8) order.push_back(r);
                else rest += size_t(ps[size_t(r)].faces);
            }
        std::sort(order.begin(), order.end(), [&](int a, int b) {
            return ps[size_t(a)].size != ps[size_t(b)].size ? ps[size_t(a)].size < ps[size_t(b)].size : a < b;
        });
        std::vector<char> gone(static_cast<size_t>(nw), 0);
        size_t left = live;
        for (int r : order) {
            if (left <= target || left - size_t(ps[size_t(r)].faces) < std::max<size_t>(rest, 4)) break;
            gone[size_t(r)] = 1;
            left -= size_t(ps[size_t(r)].faces);
        }
        dropPieces(of, gone);
    }
    // Corners back onto the vertex table: the kept vertex's copy in the face's own part.
    std::unordered_map<std::uint64_t, int> copyIn;   // (welded, part) -> vertex
    std::vector<int> anyCopy(static_cast<size_t>(nw), -1);
    for (size_t f = 0; f < nf; ++f)
        for (int k = 0; k < 3; ++k) {
            const int x = s.indices[3*f + size_t(k)], w = weld[size_t(x)];
            copyIn.emplace((std::uint64_t(unsigned(w)) << 32) | unsigned(s.faceParts[f]), x);
            if (anyCopy[size_t(w)] < 0) anyCopy[size_t(w)] = x;
        }
    LodMesh out;
    for (size_t f = 0; f < nf; ++f) {
        if (!alive[f]) continue;
        for (int k = 0; k < 3; ++k) {
            const int x = s.indices[3*f + size_t(k)], w = weld[size_t(x)], kept = face[f][size_t(k)];
            if (kept == w) { out.indices.push_back(x); continue; }
            auto it = copyIn.find((std::uint64_t(unsigned(kept)) << 32) | unsigned(s.faceParts[f]));
            out.indices.push_back(it != copyIn.end() ? it->second : anyCopy[size_t(kept)]);
        }
        out.faces.push_back(int(f));
    }
    return out;
}

}  // namespace aiverse::genesis::morph
