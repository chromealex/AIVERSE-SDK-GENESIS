#pragma once
// Adaptive octree dual contouring of a Body. One vertex per surface leaf,
// quads on minimal edges, crack-free across levels, then smoothed on the
// implicit surface.
#include "MorphSdf.h"
#include <map>

namespace aiverse::genesis::morph {

struct MeshOptions {
    double resolution = .35;  // leaf size relative to local feature size
    int maxDepth = 20;
    int smoothing = 4;
};

struct Mesh {
    std::vector<Vec3> positions;
    std::vector<std::array<int, 3>> faces;
    std::vector<int> owners;  // part per face
};

class Mesher {
public:
    Mesher(const Body& body, MeshOptions opt = {}) : body(body), opt(opt) {}

    Mesh run() {
        setup();
        for (int round = 0;; ++round) {
            nodes.clear();
            corners.clear();
            mesh = Mesh{};
            build();
            balance();
            contour();
            std::vector<int> bad;
            auto report = checkMesh(bad);
            if (std::getenv("MORPH_CHECK")) std::fprintf(stderr, "  dc round %d faces %zu defects %d\n", round, mesh.faces.size(), (int)report);
            if (std::getenv("MORPH_CHECK") && round == 4) {
                std::map<std::pair<int,int>, int> where;
                for (int f : bad) {
                    auto t = mesh.faces[f];
                    Vec3 c = scale(add(add(mesh.positions[t[0]], mesh.positions[t[1]]), mesh.positions[t[2]]), 1./3);
                    Probe pr = body.probe(c);
                    where[{pr.owner, (int)std::round(std::log2(pr.feature))}]++;
                    if (std::getenv("MORPH_WHERE")) std::fprintf(stderr, "    at %.4f %.4f %.4f d %.5f\n", c[0], c[1], c[2], pr.d);
                }
                for (auto& [k, n] : where) std::fprintf(stderr, "    defects owner %d log2(feature) %d: %d\n", k.first, k.second, n);
            }
            if (report == 0 || round == 4) break;
            // Refine every leaf that holds a vertex of a defective face, and its neighbours.
            std::vector<int> owner(mesh.positions.size(), -1);
            for (int n = 0; n < (int)nodes.size(); ++n)
                if (nodes[n].vertex >= 0) owner[nodes[n].vertex] = n;
            for (int f : bad)
                for (int v : mesh.faces[f]) {
                    const Node& c = nodes[owner[v]];
                    if (c.size <= 1) continue;
                    forced.push_back({c.x - c.size, c.y - c.size, c.z - c.size, 3*c.size, c.size/2});
                }
        }
        return mesh;
    }
    struct Box {
        int x, y, z, size, limit;
    };
    std::vector<Box> forced;

    struct Node {
        int x, y, z, size;
        int child = -1;
        bool surface = false;
        int vertex = -1;
    };
    std::vector<Node> nodes;
    double unit = 0;
    Vec3 origin;
    int span = 0;

private:
    const Body& body;
    MeshOptions opt;
    Mesh mesh;
    std::unordered_map<std::uint64_t, double> corners;

    static std::uint64_t key(long x, long y, long z) {
        return ((std::uint64_t)x << 42) | ((std::uint64_t)y << 21) | (std::uint64_t)z;
    }
    Vec3 point(double x, double y, double z) const {
        return {origin[0] + x*unit, origin[1] + y*unit, origin[2] + z*unit};
    }
    double corner(int x, int y, int z) {
        auto k = key(x, y, z);
        auto it = corners.find(k);
        if (it != corners.end()) return it->second;
        double d = body(point(x, y, z));
        if (d == 0) d = 1e-300;  // never exactly on the surface
        corners.emplace(k, d);
        return d;
    }

    void setup() {
        double extent = 0;
        for (int k = 0; k < 3; ++k) extent = std::max(extent, body.hi[k] - body.lo[k]);
        extent *= 1.1;
        double fmin = INFINITY;
        for (auto& s : body.segments)
            for (auto r : {s.r0, s.r1}) {
                double minor = std::min(r[0], r[1]), major = std::max(r[0], r[1]);
                fmin = std::min(fmin, minor*minor/major);
            }
        double h = opt.resolution*fmin*.5;
        int depth = std::min(opt.maxDepth, (int)std::ceil(std::log2(extent/h)));
        span = 1 << depth;
        unit = extent/span;
        for (int k = 0; k < 3; ++k) origin[k] = (body.lo[k] + body.hi[k])/2 - extent/2;
    }

    void build() {
        nodes.push_back({0, 0, 0, span});
        std::vector<int> todo{0};
        while (!todo.empty()) {
            int n = todo.back();
            todo.pop_back();
            Node c = nodes[n];
            double half = c.size*unit*.5;
            Vec3 center = point(c.x + c.size*.5, c.y + c.size*.5, c.z + c.size*.5);
            double diag = half*std::sqrt(3.);
            auto p = body.probe(center, diag);
            // Probes see segments only within one grid cell: prune a larger cell by bounds.
            bool big = diag >= body.margin;
            if (big ? !body.touches(center, diag) : std::fabs(p.d) > 1.5*diag) continue;
            bool force = false;
            for (const auto& b : forced)
                if (c.size > b.limit && c.x < b.x + b.size && c.x + c.size > b.x && c.y < b.y + b.size &&
                    c.y + c.size > b.y && c.z < b.z + b.size && c.z + c.size > b.z) {
                    force = true;
                    break;
                }
            if (c.size > 1 && (force || c.size*unit > opt.resolution*p.feature || (big && p.owner < 0))) {
                int first = (int)nodes.size();
                nodes[n].child = first;
                int s = c.size/2;
                for (int i = 0; i < 8; ++i)
                    nodes.push_back({c.x + (i & 1)*s, c.y + ((i >> 1) & 1)*s, c.z + ((i >> 2) & 1)*s, s});
                for (int i = 0; i < 8; ++i) todo.push_back(first + i);
            } else {
                nodes[n].surface = true;
            }
        }
    }

    void split(int n) {
        Node c = nodes[n];
        int first = (int)nodes.size();
        nodes[n].child = first;
        nodes[n].surface = false;
        int s = c.size/2;
        for (int i = 0; i < 8; ++i) {
            Node k{c.x + (i & 1)*s, c.y + ((i >> 1) & 1)*s, c.z + ((i >> 2) & 1)*s, s};
            Vec3 center = point(k.x + s*.5, k.y + s*.5, k.z + s*.5);
            double diag = s*unit*.5*std::sqrt(3.);
            k.surface = std::fabs(body.probe(center, diag).d) <= 1.5*diag;
            nodes.push_back(k);
        }
    }
    // 2:1 balance: a leaf next to a surface leaf is at most twice its size.
    void balance() {
        for (int pass = 0; pass < 12; ++pass) {
            std::vector<int> grow;
            for (int n = 0; n < (int)nodes.size(); ++n) {
                const Node& c = nodes[n];
                if (c.child >= 0 || !c.surface) continue;
                long s = c.size;
                for (int dx = -1; dx <= 1; ++dx)
                    for (int dy = -1; dy <= 1; ++dy)
                        for (int dz = -1; dz <= 1; ++dz) {
                            if (!dx && !dy && !dz) continue;
                            long x2 = 2L*c.x + s + dx*(s + 1), y2 = 2L*c.y + s + dy*(s + 1), z2 = 2L*c.z + s + dz*(s + 1);
                            int o = locate(x2, y2, z2);
                            if (o >= 0 && nodes[o].size > 2*c.size) grow.push_back(o);
                        }
            }
            if (grow.empty()) break;
            std::sort(grow.begin(), grow.end());
            grow.erase(std::unique(grow.begin(), grow.end()), grow.end());
            for (int o : grow)
                if (nodes[o].child < 0) split(o);
        }
    }

    // Leaf containing the doubled-coordinate point, or -1 outside the root.
    int locate(long x2, long y2, long z2) const {
        if (x2 <= 0 || y2 <= 0 || z2 <= 0 || x2 >= 2L*span || y2 >= 2L*span || z2 >= 2L*span) return -1;
        int n = 0;
        while (nodes[n].child >= 0) {
            const Node& c = nodes[n];
            long h = (long)c.size;  // doubled half size
            int i = (x2 >= 2L*c.x + h) | ((y2 >= 2L*c.y + h) << 1) | ((z2 >= 2L*c.z + h) << 2);
            n = c.child + i;
        }
        return n;
    }

    int vertexOf(int n) {
        Node& c = nodes[n];
        if (c.vertex >= 0) return c.vertex;
        // Mass point of the leaf's own edge crossings.
        Vec3 sum{0, 0, 0};
        int count = 0;
        int s = c.size;
        for (int k = 0; k < 3; ++k) {
            int i = (k + 1)%3, j = (k + 2)%3;
            for (int e = 0; e < 4; ++e) {
                int a[3] = {c.x, c.y, c.z};
                a[i] += (e & 1)*s;
                a[j] += (e >> 1)*s;
                int b[3] = {a[0], a[1], a[2]};
                b[k] += s;
                double va = corner(a[0], a[1], a[2]), vb = corner(b[0], b[1], b[2]);
                if ((va < 0) == (vb < 0)) continue;
                double f = va/(va - vb);
                Vec3 pa = point(a[0], a[1], a[2]), pb = point(b[0], b[1], b[2]);
                sum = add(sum, add(pa, sub(pb, pa), f));
                ++count;
            }
        }
        Vec3 p = count ? scale(sum, 1./count) : point(c.x + s*.5, c.y + s*.5, c.z + s*.5);
        p = project(p, s*unit);
        // Clamp into the cell, inset so that vertices of different cells never coincide.
        Vec3 lo = point(c.x + .05*s, c.y + .05*s, c.z + .05*s), hi = point(c.x + .95*s, c.y + .95*s, c.z + .95*s);
        for (int k = 0; k < 3; ++k) p[k] = std::clamp(p[k], lo[k], hi[k]);
        c.vertex = (int)mesh.positions.size();
        mesh.positions.push_back(p);
        return c.vertex;
    }

public:
    Vec3 project(Vec3 p, double size) const {
        for (int it = 0; it < 6; ++it) {
            double d = body(p);
            Vec3 g = body.gradient(p, std::max(size*.02, 1e-9));
            double g2 = dot(g, g);
            if (g2 < 1e-12) break;
            p = add(p, g, -d/g2);
            if (std::fabs(d) < size*1e-4) break;
        }
        return p;
    }

private:
    // Count defective faces: non-manifold edges, repeated directed edges and pinched fans.
    int checkMesh(std::vector<int>& bad) const {
        std::unordered_map<std::uint64_t, std::vector<int>> directed;
        auto key2 = [](int a, int b) { return (std::uint64_t)(std::uint32_t)a << 32 | (std::uint32_t)b; };
        for (int f = 0; f < (int)mesh.faces.size(); ++f) {
            auto t = mesh.faces[f];
            for (int k = 0; k < 3; ++k) directed[key2(t[k], t[(k+1)%3])].push_back(f);
        }
        for (auto& [k, fs] : directed) {
            int a = (int)(k >> 32), b = (int)(k & 0xffffffff);
            auto it = directed.find(key2(b, a));
            if (fs.size() > 1 || it == directed.end() || it->second.size() != 1) bad.insert(bad.end(), fs.begin(), fs.end());
        }
        std::vector<std::vector<std::pair<int, int>>> fan(mesh.positions.size());
        for (int f = 0; f < (int)mesh.faces.size(); ++f) {
            auto t = mesh.faces[f];
            for (int k = 0; k < 3; ++k) fan[t[k]].push_back({t[(k+1)%3], f});
        }
        for (size_t v = 0; v < fan.size(); ++v) {
            auto& e = fan[v];
            if (e.empty()) continue;
            std::unordered_map<int, int> next;
            for (auto [a, f] : e) {
                auto t = mesh.faces[f];
                int k = t[0] == (int)v ? 0 : t[1] == (int)v ? 1 : 2;
                next[t[(k+1)%3]] = t[(k+2)%3];
            }
            int start = e[0].first, cur = start;
            size_t steps = 0;
            do {
                auto it = next.find(cur);
                if (it == next.end()) break;
                cur = it->second;
                ++steps;
            } while (cur != start && steps <= e.size());
            if (steps != e.size())
                for (auto [a, f] : e) bad.push_back(f);
        }
        std::sort(bad.begin(), bad.end());
        bad.erase(std::unique(bad.begin(), bad.end()), bad.end());
        return (int)bad.size();
    }

    void contour() {
        for (int n = 0; n < (int)nodes.size(); ++n) {
            const Node c = nodes[n];
            if (c.child >= 0) continue;
            int s = c.size;
            for (int k = 0; k < 3; ++k) {
                int i = (k + 1)%3, j = (k + 2)%3;
                for (int e = 0; e < 4; ++e) {
                    int a[3] = {c.x, c.y, c.z};
                    a[i] += (e & 1)*s;
                    a[j] += (e >> 1)*s;
                    int b[3] = {a[0], a[1], a[2]};
                    b[k] += s;
                    double va = corner(a[0], a[1], a[2]), vb = corner(b[0], b[1], b[2]);
                    if ((va < 0) == (vb < 0)) continue;
                    long m[3] = {2L*a[0], 2L*a[1], 2L*a[2]};
                    m[k] += s;
                    int around[4];
                    const int di[4] = {-1, 1, 1, -1}, dj[4] = {-1, -1, 1, 1};
                    bool skip = false;
                    for (int q = 0; q < 4 && !skip; ++q) {
                        long p[3] = {m[0], m[1], m[2]};
                        p[i] += di[q];
                        p[j] += dj[q];
                        int leaf = locate(p[0], p[1], p[2]);
                        if (leaf < 0) {
                            skip = true;
                            break;
                        }
                        const Node& o = nodes[leaf];
                        if (o.size < s) skip = true;
                        else if (o.size == s && leaf < n) skip = true;  // emitted by the first equal leaf
                        around[q] = leaf;
                    }
                    if (skip) continue;
                    int v[4];
                    for (int q = 0; q < 4; ++q) v[q] = vertexOf(around[q]);
                    if (!(va < 0)) std::swap(v[1], v[3]);
                    emitQuad(v);
                }
            }
        }
    }

    void emitQuad(const int v[4]) {
        // Collapse repeated leaves, then split along the shorter diagonal.
        std::vector<int> loop;
        for (int q = 0; q < 4; ++q)
            if (loop.empty() || (v[q] != loop.back() && !(q == 3 && v[q] == loop.front()))) loop.push_back(v[q]);
        if (loop.size() < 3) return;
        if (loop.size() == 3) {
            mesh.faces.push_back({loop[0], loop[1], loop[2]});
            return;
        }
        auto& P = mesh.positions;
        double d02 = norm(sub(P[loop[0]], P[loop[2]])), d13 = norm(sub(P[loop[1]], P[loop[3]]));
        if (d02 <= d13) {
            mesh.faces.push_back({loop[0], loop[1], loop[2]});
            mesh.faces.push_back({loop[0], loop[2], loop[3]});
        } else {
            mesh.faces.push_back({loop[0], loop[1], loop[3]});
            mesh.faces.push_back({loop[1], loop[2], loop[3]});
        }
    }
};

} // namespace aiverse::genesis::morph
