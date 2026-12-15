#pragma once
// Adaptive octree dual contouring of a Body. One vertex per surface leaf,
// quads on minimal edges, crack-free across levels, then smoothed on the
// implicit surface.
#include "MorphSdf.h"
#include <climits>
#include <map>
#include <set>
#include <unordered_set>
#include <string>

namespace aiverse::genesis::morph {

struct MeshOptions {
    double resolution = .35;  // leaf size relative to local feature size
    int maxDepth = 20;
    int smoothing = 4;
    int rounds = 8;  // refinement rounds at most (a closed body needs no further round)
    // Smallest feature the cells follow, as a fraction of the body's largest extent
    // (0 = none): finer fillets and thin sections are contoured at this size.
    // Defect boxes still refine below it (the tree depth follows the real parts).
    double minFeature = std::getenv("MORPH_MIN_FEATURE") ? std::atof(std::getenv("MORPH_MIN_FEATURE")) : 0;
};

struct Mesh {
    std::vector<Vec3> positions;
    std::vector<std::array<int, 3>> faces;
    std::vector<int> owners;  // part per face
};

class Mesher {
public:
    Mesher(const Body& body, MeshOptions opt = {}) : body(body), opt(opt) {}

    size_t lastFaces = 0;
    long lastReport = -1;
    Mesh run() {
        setup();
        for (int round = 0;; ++round) {
            mesh = Mesh{};
            // Later rounds keep the balanced tree and refine only where the new forced
            // boxes reach (MORPH_DC_REBUILD=1: rebuild from the root, the older order).
            // The tree is the same (balance is a closure, refinement monotone); the
            // node order, and so the mesh order, differs.
            size_t from = 0;
            if (round == 0 || rebuild) {
                nodes.clear();
                build();
            } else {
                from = nodes.size();
                refineForced();
            }
            morphTime("  dc build nodes", (long)nodes.size());
            if (std::getenv("MORPH_LEAVES")) leafStats();
            balance(from);
            morphTime("  dc balance nodes", (long)nodes.size());
            contour();
            morphTime("  dc contour", (long)mesh.faces.size());
            std::vector<int> bad;
            auto report = checkMesh(bad);
            morphTime("dc round faces", (long)mesh.faces.size());
            morphTime("dc round defects", (long)report);
            if (std::getenv("MORPH_CHECK")) std::fprintf(stderr, "  dc round %d faces %zu defects %d\n", round, mesh.faces.size(), (int)report);
            if (std::getenv("MORPH_CHECK") && round == opt.rounds - 1) {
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
            if (report == 0) break;
            // Refine every leaf that holds a vertex of a defective face, and its neighbours.
            std::vector<int> owner(mesh.positions.size(), -1);
            for (int n = 0; n < (int)nodes.size(); ++n)
                if (nodes[n].vertex >= 0) owner[nodes[n].vertex] = n;
            size_t before = forced.size();
            if (round < opt.rounds - 1)
                for (int f : bad)
                    for (int v : mesh.faces[f]) {
                        const Node& c = nodes[owner[v]];
                        if (c.size <= 1) continue;
                        forced.push_back({c.x - c.size, c.y - c.size, c.z - c.size, 3*c.size, c.size/2});
                    }
            // A round that changed nothing (same faces, same defects) will not change
            // either: the forced boxes only cover cells that are already split.
            bool stalled = round > 0 && mesh.faces.size() == lastFaces && report == lastReport;
            lastFaces = mesh.faces.size(), lastReport = report;
            if (forced.size() == before || stalled) {
                // Defects at the finest cells (a field singularity, e.g. where three
                // fillets meet): cut the few faces out and close the holes on the surface.
                if (patch()) morphTime("dc patched defects", report);
                break;
            }
        }
        return mesh;
    }
    // Remove defective faces (and a growing ring around them) and fan-fill the holes
    // with a vertex projected on the body. Keeps the mesh if that does not close it.
    bool patch() {
        Mesh saved = mesh;
        for (int attempt = 0; attempt < 5; ++attempt) {
            std::vector<int> bad;
            if (checkMesh(bad) == 0) return true;
            if (bad.size() > std::max<size_t>(64, mesh.faces.size()/2000)) break;
            std::vector<char> drop(mesh.faces.size(), 0);
            std::vector<char> hot(mesh.positions.size(), 0);
            for (int f : bad) drop[f] = 1;
            for (int ring = 0; ring <= attempt; ++ring) {
                for (size_t f = 0; f < drop.size(); ++f)
                    if (drop[f])
                        for (int v : mesh.faces[f]) hot[v] = 1;
                for (size_t f = 0; f < drop.size(); ++f)
                    for (int v : mesh.faces[f])
                        if (hot[v]) drop[f] = 1;
            }
            std::vector<std::array<int, 3>> kept;
            for (size_t f = 0; f < drop.size(); ++f)
                if (!drop[f]) kept.push_back(mesh.faces[f]);
            mesh.faces.swap(kept);
            // Boundary: directed edges without a reverse.
            std::set<std::pair<int, int>> dir;
            for (auto& t : mesh.faces)
                for (int k = 0; k < 3; ++k) dir.insert({t[k], t[(k+1)%3]});
            std::map<int, std::vector<int>> next;  // boundary loops run opposite to the faces
            for (auto [a, b] : dir)
                if (!dir.count({b, a})) next[b].push_back(a);
            bool simple = true;
            for (auto& [v, n] : next) simple = simple && n.size() == 1;
            if (!simple) continue;  // pinched hole: drop a wider ring
            std::set<int> done;
            for (auto& [start, n] : next) {
                if (done.count(start)) continue;
                std::vector<int> loop;
                int v = start;
                while (!done.count(v)) {
                    done.insert(v);
                    loop.push_back(v);
                    v = next[v][0];
                }
                if (v != start || loop.size() < 3) {
                    simple = false;
                    break;
                }
                Vec3 c{0, 0, 0};
                double len = 0;
                for (size_t i = 0; i < loop.size(); ++i) {
                    c = add(c, mesh.positions[loop[i]]);
                    len += norm(sub(mesh.positions[loop[i]], mesh.positions[loop[(i+1)%loop.size()]]));
                }
                c = project(scale(c, 1./loop.size()), len/loop.size());
                int m = (int)mesh.positions.size();
                mesh.positions.push_back(c);
                for (size_t i = 0; i < loop.size(); ++i) mesh.faces.push_back({loop[i], loop[(i+1)%loop.size()], m});
            }
            if (!simple) continue;
        }
        std::vector<int> bad;
        if (checkMesh(bad) == 0) return true;
        mesh = std::move(saved);
        return false;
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

    // Caches kept across refinement rounds (values depend only on the cell):
    // node probes and leaf vertices by doubled centre, corner distances by corner.
    struct NodeProbe {
        double d, feature;
        int owner;
        bool touches;
    };
    std::unordered_map<std::uint64_t, NodeProbe> nodeProbes;
    std::unordered_map<std::uint64_t, Vec3> leafPoints;
    static std::uint64_t centerKey(const Node& c) { return key(2L*c.x + c.size, 2L*c.y + c.size, 2L*c.z + c.size); }
    NodeProbe evalNode(const Node& c) const {
        double half = c.size*unit*.5;
        Vec3 center = point(c.x + c.size*.5, c.y + c.size*.5, c.z + c.size*.5);
        double diag = half*std::sqrt(3.);
        auto p = body.probe(center, diag);
        bool big = diag >= body.margin;
        return {p.d, p.feature, p.owner, big && body.touches(center, diag)};
    }
    // Evaluate the uncached nodes in parallel.
    void prefetchNodes(const std::vector<Node>& list) {
        std::vector<Node> todo;
        for (const auto& c : list)
            if (!nodeProbes.count(centerKey(c))) todo.push_back(c);
        std::vector<NodeProbe> out(todo.size());
        parallelFor(todo.size(), [&](size_t i) { out[i] = evalNode(todo[i]); });
        for (size_t i = 0; i < todo.size(); ++i) nodeProbes.emplace(centerKey(todo[i]), out[i]);
    }
    const NodeProbe& nodeProbe(const Node& c) {
        auto k = centerKey(c);
        auto it = nodeProbes.find(k);
        if (it != nodeProbes.end()) return it->second;
        return nodeProbes.emplace(k, evalNode(c)).first->second;
    }
    // Whether a node is subdivided (build rule), given its probe.
    // Every tree node a forced box overlaps and must split (size above the box limit),
    // by doubled centre: same rule as testing each box, without the scan.
    std::unordered_set<std::uint64_t> forcedNodes;
    size_t forcedIndexed = 0;
    void indexForced() {
        auto floorDiv = [](long a, long b) { return a >= 0 ? a/b : -((-a + b - 1)/b); };
        for (; forcedIndexed < forced.size(); ++forcedIndexed) {
            const Box& b = forced[forcedIndexed];
            for (long S = span; S > b.limit && S >= 1; S /= 2) {
                long n = span/S;
                long lo[3] = {floorDiv(b.x, S), floorDiv(b.y, S), floorDiv(b.z, S)};
                long hi[3] = {floorDiv(b.x + b.size - 1, S), floorDiv(b.y + b.size - 1, S), floorDiv(b.z + b.size - 1, S)};
                for (int k = 0; k < 3; ++k) lo[k] = std::max(lo[k], 0L), hi[k] = std::min(hi[k], n - 1);
                for (long i = lo[0]; i <= hi[0]; ++i)
                    for (long j = lo[1]; j <= hi[1]; ++j)
                        for (long k = lo[2]; k <= hi[2]; ++k)
                            forcedNodes.insert(key(2*i*S + S, 2*j*S + S, 2*k*S + S));
            }
        }
    }
    bool forcedAt(const Node& c) const {
        return !forcedNodes.empty() && forcedNodes.count(centerKey(c));
    }
    // 0 = pruned, 1 = leaf, 2 = split.
    int decide(const Node& c, const NodeProbe& p) const {
        double diag = c.size*unit*.5*std::sqrt(3.);
        bool big = diag >= body.margin;
        if (big ? !p.touches : std::fabs(p.d) > 1.5*diag) return 0;
        if (c.size > 1 && (forcedAt(c) || c.size*unit > opt.resolution*std::max(p.feature, featureFloor) || (big && p.owner < 0))) return 2;
        return 1;
    }
    void corners8(const Node& c, std::vector<std::uint64_t>& keys) const {
        for (int i = 0; i < 8; ++i)
            keys.push_back(key(c.x + (i & 1)*c.size, c.y + ((i >> 1) & 1)*c.size, c.z + ((i >> 2) & 1)*c.size));
    }
    void prefetchCorners(std::vector<std::uint64_t> keys) {
        std::sort(keys.begin(), keys.end());
        keys.erase(std::unique(keys.begin(), keys.end()), keys.end());
        std::vector<std::uint64_t> todo;
        for (auto k : keys)
            if (!corners.count(k)) todo.push_back(k);
        std::vector<double> out(todo.size());
        parallelFor(todo.size(), [&](size_t i) {
            auto k = todo[i];
            long x = (long)(k >> 42), y = (long)((k >> 21) & 0x1fffff), z = (long)(k & 0x1fffff);
            double d = body(point(x, y, z));
            out[i] = d == 0 ? 1e-300 : d;
        });
        for (size_t i = 0; i < todo.size(); ++i) corners.emplace(todo[i], out[i]);
    }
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

    double featureFloor = 0;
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
        featureFloor = opt.minFeature*extent/1.1;
        double h = opt.resolution*fmin*.5;
        int depth = std::min(opt.maxDepth, (int)std::ceil(std::log2(extent/h)));
        span = 1 << depth;
        unit = extent/span;
        for (int k = 0; k < 3; ++k) origin[k] = (body.lo[k] + body.hi[k])/2 - extent/2;
    }

    void build() {
        indexForced();
        // Probes level by level in parallel, then the serial walk below (same node order).
        {
            std::vector<Node> level{{0, 0, 0, span}};
            while (!level.empty()) {
                prefetchNodes(level);
                std::vector<Node> next;
                for (const auto& c : level)
                    if (decide(c, nodeProbes.at(centerKey(c))) == 2) {
                        int s = c.size/2;
                        for (int i = 0; i < 8; ++i)
                            next.push_back({c.x + (i & 1)*s, c.y + ((i >> 1) & 1)*s, c.z + ((i >> 2) & 1)*s, s});
                    }
                level.swap(next);
            }
        }
        morphTime("  dc probes", (long)nodeProbes.size());
        nodes.push_back({0, 0, 0, span});
        std::vector<int> todo{0};
        while (!todo.empty()) {
            int n = todo.back();
            todo.pop_back();
            Node c = nodes[n];
            // Probes see segments only within one grid cell: a larger cell is pruned by bounds.
            int what = decide(c, nodeProbe(c));
            if (what == 0) continue;
            if (what == 2) {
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

    void leafStats() {
        std::map<std::string, long> hist;
        for (auto& c : nodes) {
            if (c.child >= 0 || !c.surface) continue;
            Vec3 center = point(c.x + c.size*.5, c.y + c.size*.5, c.z + c.size*.5);
            auto p = body.probe(center, c.size*unit*.5*std::sqrt(3.));
            std::string src = p.why == -2 ? "blend" : p.why < 0 ? "-" : "part " + std::to_string(body.segments[p.why].part) +
                (body.segments[p.why].cap0 > 0 || body.segments[p.why].cap1 > 0 ? " end" : "");
            hist["size " + std::to_string(c.size) + " " + src]++;
        }
        std::vector<std::pair<long, std::string>> v;
        for (auto& [k, n] : hist) v.push_back({n, k});
        std::sort(v.rbegin(), v.rend());
        for (size_t i = 0; i < v.size() && i < 25; ++i) std::fprintf(stderr, "    leaves %8ld %s\n", v[i].first, v[i].second.c_str());
    }
    void split(int n) {
        Node c = nodes[n];
        int first = (int)nodes.size();
        nodes[n].child = first;
        nodes[n].surface = false;
        int s = c.size/2;
        for (int i = 0; i < 8; ++i) {
            Node k{c.x + (i & 1)*s, c.y + ((i >> 1) & 1)*s, c.z + ((i >> 2) & 1)*s, s};
            double diag = s*unit*.5*std::sqrt(3.);
            k.surface = std::fabs(nodeProbe(k).d) <= 1.5*diag;
            nodes.push_back(k);
        }
    }
    // 2:1 balance: a leaf next to a surface leaf is at most twice its size.
    bool rebuild = std::getenv("MORPH_DC_REBUILD") != nullptr;
    // Split every leaf a forced box reaches, deciding its new subtree as build() does.
    void refineForced() {
        indexForced();
        for (auto& c : nodes) c.vertex = -1;
        std::vector<int> todo;
        for (int n = 0; n < (int)nodes.size(); ++n)
            if (nodes[n].child < 0 && nodes[n].surface && forcedAt(nodes[n])) todo.push_back(n);
        while (!todo.empty()) {
            std::vector<Node> level;
            for (int n : todo) level.push_back(nodes[n]);
            prefetchNodes(level);
            std::vector<int> next;
            for (int n : todo) {
                Node c = nodes[n];
                int what = decide(c, nodeProbe(c));
                if (what == 2) {
                    int first = (int)nodes.size();
                    nodes[n].child = first;
                    nodes[n].surface = false;
                    int s = c.size/2;
                    for (int i = 0; i < 8; ++i)
                        nodes.push_back({c.x + (i & 1)*s, c.y + ((i >> 1) & 1)*s, c.z + ((i >> 2) & 1)*s, s});
                    for (int i = 0; i < 8; ++i) next.push_back(first + i);
                } else {
                    nodes[n].surface = what == 1;
                }
            }
            todo.swap(next);
        }
    }
    void balance(size_t from = 0) {
        // Pass 1 scans every surface leaf; later passes only the leaves that found a
        // too-large neighbour (it may still be too large after one split) and the new
        // children (the only leaves whose neighbourhood got finer). Same splits as
        // rescanning everything.
        std::vector<int> scan;
        for (size_t n = from; n < nodes.size(); ++n) scan.push_back((int)n);
        for (int pass = 0; pass < 12; ++pass) {
            const size_t chunkSize = 4096;
            std::vector<std::vector<int>> found((scan.size() + chunkSize - 1)/chunkSize);
            std::vector<std::vector<int>> asked(found.size());
            parallelFor(found.size(), [&](size_t chunk) {
                size_t end = std::min(scan.size(), (chunk + 1)*chunkSize);
                for (size_t i = chunk*chunkSize; i < end; ++i) {
                    int n = scan[i];
                    const Node& c = nodes[n];
                    if (c.child >= 0 || !c.surface) continue;
                    long s = c.size;
                    bool any = false;
                    for (int dx = -1; dx <= 1; ++dx)
                        for (int dy = -1; dy <= 1; ++dy)
                            for (int dz = -1; dz <= 1; ++dz) {
                                if (!dx && !dy && !dz) continue;
                                long x2 = 2L*c.x + s + dx*(s + 1), y2 = 2L*c.y + s + dy*(s + 1), z2 = 2L*c.z + s + dz*(s + 1);
                                int o = locate(x2, y2, z2);
                                if (o >= 0 && nodes[o].size > 2*c.size) found[chunk].push_back(o), any = true;
                            }
                    if (any) asked[chunk].push_back(n);
                }
            }, 1);
            std::vector<int> grow;
            for (auto& f : found) grow.insert(grow.end(), f.begin(), f.end());
            if (grow.empty()) break;
            std::sort(grow.begin(), grow.end());
            grow.erase(std::unique(grow.begin(), grow.end()), grow.end());
            {
                std::vector<Node> kids;
                for (int o : grow) {
                    const Node& c = nodes[o];
                    int s = c.size/2;
                    for (int i = 0; i < 8; ++i)
                        kids.push_back({c.x + (i & 1)*s, c.y + ((i >> 1) & 1)*s, c.z + ((i >> 2) & 1)*s, s});
                }
                prefetchNodes(kids);
            }
            scan.clear();
            for (auto& a : asked) scan.insert(scan.end(), a.begin(), a.end());
            for (int o : grow)
                if (nodes[o].child < 0) {
                    int first = (int)nodes.size();
                    split(o);
                    for (int k = 0; k < 8; ++k) scan.push_back(first + k);
                }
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

    // Read-only corner lookup (safe from worker threads once prefetched).
    double cornerAt(int x, int y, int z) const {
        auto it = corners.find(key(x, y, z));
        if (it != corners.end()) return it->second;
        double d = body(point(x, y, z));
        return d == 0 ? 1e-300 : d;
    }
    int vertexOf(int n) {
        Node& c = nodes[n];
        if (c.vertex >= 0) return c.vertex;
        auto k = centerKey(c);
        auto it = leafPoints.find(k);
        Vec3 p = it != leafPoints.end() ? it->second : leafPoint(c);
        c.vertex = (int)mesh.positions.size();
        mesh.positions.push_back(p);
        return c.vertex;
    }
    Vec3 leafPoint(const Node& c) const {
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
                double va = cornerAt(a[0], a[1], a[2]), vb = cornerAt(b[0], b[1], b[2]);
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
        return p;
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
        size_t nf = mesh.faces.size();
        std::vector<char> flag(nf, 0);
        // Directed edges sorted by (from, to): repeated or unpaired ones are defects.
        std::vector<std::pair<std::uint64_t, int>> directed(3*nf);
        auto key2 = [](int a, int b) { return (std::uint64_t)(std::uint32_t)a << 32 | (std::uint32_t)b; };
        for (size_t f = 0; f < nf; ++f) {
            auto t = mesh.faces[f];
            for (int k = 0; k < 3; ++k) directed[3*f + k] = {key2(t[k], t[(k+1)%3]), (int)f};
        }
        std::sort(directed.begin(), directed.end());
        auto count = [&](std::uint64_t k) {
            auto lo = std::lower_bound(directed.begin(), directed.end(), std::make_pair(k, INT_MIN));
            size_t n = 0;
            while (lo != directed.end() && lo->first == k) ++lo, ++n;
            return n;
        };
        for (size_t i = 0; i < directed.size();) {
            size_t j = i;
            while (j < directed.size() && directed[j].first == directed[i].first) ++j;
            std::uint64_t k = directed[i].first;
            int a = (int)(k >> 32), b = (int)(k & 0xffffffff);
            if (j - i > 1 || count(key2(b, a)) != 1)
                for (size_t x = i; x < j; ++x) flag[directed[x].second] = 1;
            i = j;
        }
        // Pinched fans: the faces around a vertex must form one cycle.
        std::vector<std::vector<std::pair<int, int>>> fan(mesh.positions.size());  // (face, corner)
        for (size_t f = 0; f < nf; ++f)
            for (int k = 0; k < 3; ++k) fan[mesh.faces[f][k]].push_back({(int)f, k});
        std::vector<char> pinched(fan.size(), 0);
        parallelFor(fan.size(), [&](size_t v) {
            auto& e = fan[v];
            if (e.empty()) return;
            std::unordered_map<int, int> next;
            int start = -1;
            for (auto [f, k0] : e) {
                auto t = mesh.faces[f];
                int k = t[0] == (int)v ? 0 : t[1] == (int)v ? 1 : 2;  // as before: first corner of v
                next[t[(k+1)%3]] = t[(k+2)%3];
                (void)k0;
                if (start < 0) start = t[(k0+1)%3];
            }
            int cur = start;
            size_t steps = 0;
            do {
                auto it = next.find(cur);
                if (it == next.end()) break;
                cur = it->second;
                ++steps;
            } while (cur != start && steps <= e.size());
            if (steps != e.size()) pinched[v] = 1;
        }, 1024);
        for (size_t v = 0; v < fan.size(); ++v)
            if (pinched[v])
                for (auto [f, k] : fan[v]) flag[f] = 1;
        bad.clear();
        for (size_t f = 0; f < nf; ++f)
            if (flag[f]) bad.push_back((int)f);
        return (int)bad.size();
    }

    void contour() {
        // Corner distances of every leaf, then the quads (leaf quadruples), then the
        // leaf vertices in parallel; vertices are numbered in first-use order.
        {
            std::vector<std::uint64_t> keys;
            for (const auto& c : nodes)
                if (c.child < 0) corners8(c, keys);
            prefetchCorners(std::move(keys));
        }
        morphTime("  dc corners", (long)corners.size());
        quads.clear();
        collectQuads();
        morphTime("  dc quads", (long)quads.size());
        std::vector<int> order;
        std::vector<char> seen(nodes.size(), 0);
        for (const auto& q : quads)
            for (int k = 0; k < 4; ++k)
                if (!seen[q[k]]) {
                    seen[q[k]] = 1;
                    if (!leafPoints.count(centerKey(nodes[q[k]]))) order.push_back(q[k]);
                }
        std::vector<Vec3> pts(order.size());
        parallelFor(order.size(), [&](size_t i) { pts[i] = leafPoint(nodes[order[i]]); }, 16);
        for (size_t i = 0; i < order.size(); ++i) leafPoints.emplace(centerKey(nodes[order[i]]), pts[i]);
        for (const auto& q : quads) {
            int v[4];
            for (int k = 0; k < 4; ++k) v[k] = vertexOf(q[k]);
            if (q[4]) std::swap(v[1], v[3]);
            emitQuad(v);
        }
    }
    std::vector<std::array<int, 5>> quads;  // four leaves and a flip flag
    void collectQuads() {
        // Chunks of leaves in parallel, concatenated in leaf order.
        const int grain = 8192;
        std::vector<std::vector<std::array<int, 5>>> parts((nodes.size() + grain - 1)/grain);
        parallelFor(parts.size(), [&](size_t chunk) {
            int end = (int)std::min(nodes.size(), (chunk + 1)*(size_t)grain);
            collectQuads((int)chunk*grain, end, parts[chunk]);
        }, 1);
        for (auto& p : parts) quads.insert(quads.end(), p.begin(), p.end());
    }
    void collectQuads(int begin, int end, std::vector<std::array<int, 5>>& quads) const {
        for (int n = begin; n < end; ++n) {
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
                    double va = cornerAt(a[0], a[1], a[2]), vb = cornerAt(b[0], b[1], b[2]);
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
                    quads.push_back({around[0], around[1], around[2], around[3], !(va < 0)});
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
