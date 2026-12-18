#pragma once
// Blended game bodies (docs/morph-runtime.md, "Blended bodies"): one smooth skin for a game in a
// fraction of a second.
//
// The lofted mesher (MorphLoft.h) is milliseconds, but every part is its own tube: legs, horns, ears
// and tails stick into the body and the seams show as creases and intersecting shells. The SDF mesher
// (MorphMesher.h) fuses the parts with fillets, but adaptive dual contouring plus the remesher costs
// seconds per body even in its game profile. This mesher keeps the SDF body (MorphSdf.h: the same
// sweeps and round fillets) and contours it on a uniform grid with surface nets, evaluating only the
// blocks of cells near the surface, then pulls every vertex onto the zero set:
//   * parts thick enough for the grid (body, neck, head, legs, tail, horns, wings) become one closed
//     skin with filleted joins; sections thinner than the floor are thickened to it, as the game
//     profile does (coarsenPlan);
//   * parts the grid cannot hold (feathers and fin rays on a flat parent, whiskers, thin digits) are
//     lofted (MorphLoft.h) and stay separate thin shells, which is how such organs read anyway.
// Faces are labelled with the part nearest to them, so skinning, UVs and materials work as for the
// other meshers. Not a Q1 surface (no remesher, no detail cuts): a game body.
#include "MorphLoft.h"
#include "MorphSdf.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <limits>
#include <unordered_map>

namespace aiverse::genesis::morph {

struct BlendOptions {
    int cells = 84;            // grid cells along the body's largest extent
    int girth = 5;             // at least this many cells across the root part's largest radius (long thin bodies)
    double floor = 1.0;        // thinnest section half thickness, in cells (thinner ones are thickened)
    double thin = 1.2;         // parts whose largest radius is below this many cells are lofted instead
    int project = 3;           // Newton steps pulling each vertex onto the surface
    int relax = 4;             // rounds of smoothing toward the neighbours' mean, each pulled back onto the surface
    LoftOptions loft{};        // for the thin parts
    size_t maxGridNodes = 32u*1024u*1024u; // dense SDF node budget; zero disables cap
};

struct BlendMesh : TubeMesh {
    int lofted = 0;            // parts left to the loft
    int gridFaces = 0;         // faces[0, gridFaces) are the contoured skin (closed, manifold); the rest lofted
    double cell = 0;           // grid spacing (metres)
    long evaluations = 0;      // distance queries on the grid
};

namespace blend {

// Thin parts: feathers / rays on a flat parent (vanes) and parts that never reach `thin` x cell.
inline std::vector<char> thinParts(const Plan& plan, double cell, const BlendOptions& o) {
    std::vector<char> thin(plan.parts.size(), 0);
    for (size_t i = 0; i < plan.parts.size(); ++i) {
        const Part& p = plan.parts[i];
        double big = 0;
        for (const auto& r : p.radii) big = std::max({big, r[0], r[1]});
        bool vane = false;
        if (p.parent >= 0 && (p.role == "feather" || p.role == "ray"))
            vane = loft::flat(plan.parts[size_t(p.parent)], o.loft.flatRatio);
        // A wide but very flat organ is just as under-resolved as a narrow tube.
        // Preserve its original section rather than inflating it to the SDF floor.
        double thick = 0;
        for (const auto& r : p.radii) thick = std::max(thick, std::min(r[0], r[1]));
        const bool flatThin = thick < o.floor*cell && big > 2*thick;
        thin[i] = vane || flatThin || big < o.thin*cell || p.points.size() < 2;
    }
    // Propagate the loft choice through descendants, even when the input
    // order is not parent-first. Each pass marks at least one new part.
    for (size_t pass = 0; pass < plan.parts.size(); ++pass) {
        bool changed = false;
        for (size_t i = 0; i < plan.parts.size(); ++i) {
            const int parent = plan.parts[i].parent;
            if (!thin[i] && parent >= 0 && thin[size_t(parent)]) {
                thin[i] = 1;
                changed = true;
            }
        }
        if (!changed) break;
    }
    return thin;
}

}  // namespace blend

inline BlendMesh meshBlend(const Plan& plan, const BlendOptions& o = {}) {
    require(o.cells >= 8 && o.girth > 0 && o.floor > 0 && o.project >= 0 && o.relax >= 0, "blend options");
    BlendMesh m;
    const size_t n = plan.parts.size();
    require(n > 0, "empty blend plan");
    for (size_t i = 0; i < n; ++i) {
        const auto& p = plan.parts[i];
        require(p.points.size() == p.radii.size(), "blend section count");
        require(p.parent >= -1 && (p.parent < 0 || size_t(p.parent) < i),
                "blend plan requires parent-first parts");
        for (size_t j = 0; j < p.points.size(); ++j) {
            for (int k = 0; k < 3; ++k)
                require(std::isfinite(p.points[j][k]), "blend nonfinite point");
            for (int k = 0; k < 2; ++k)
                require(std::isfinite(p.radii[j][k]) && p.radii[j][k] >= 0,
                        "blend invalid radius");
        }
    }
    Vec3 lo{INFINITY, INFINITY, INFINITY}, hi{-INFINITY, -INFINITY, -INFINITY};
    for (const auto& part : plan.parts)
        for (size_t i = 0; i < part.points.size(); ++i) {
            const double r = std::max(part.radii[i][0], part.radii[i][1]);
            for (int k = 0; k < 3; ++k) lo[k] = std::min(lo[k], part.points[i][k] - r), hi[k] = std::max(hi[k], part.points[i][k] + r);
        }
    double extent = 0;
    for (int k = 0; k < 3; ++k) extent = std::max(extent, hi[k] - lo[k]);
    require(extent > 0, "empty plan");
    double girth = 0;
    for (const auto& r : plan.parts.front().radii) girth = std::max({girth, r[0], r[1]});
    double h = girth > 0 ? std::min(extent/o.cells, girth/o.girth) : extent/o.cells;
    // Coarsen before classifying thin organs, so the loft fallback uses
    // the actual grid spacing. Include a conservative margin for flooring.
    if (o.maxGridNodes > 0) {
        const double margin = 2*std::max(2*o.floor, 1.0) + 7;
        auto estimate = [&](double spacing) {
            double count = 1;
            for (int k = 0; k < 3; ++k)
                count *= std::ceil((hi[k]-lo[k])/spacing) + margin;
            return count;
        };
        require(double(o.maxGridNodes) > margin*margin*margin,
                "blend grid budget too small for padding");
        for (int attempt = 0; attempt < 64 &&
             estimate(h) > double(o.maxGridNodes); ++attempt)
            h *= 1.25;
    }
    require(std::isfinite(h) && h > 0, "blend invalid grid spacing");
    m.cell = h;

    // Grid plan: thick parts, parents remapped, thin sections floored.
    const auto thin = blend::thinParts(plan, h, o);
    Plan solid;
    std::vector<int> toSolid(n, -1), fromSolid;
    for (size_t i = 0; i < n; ++i) {
        if (thin[i]) { ++m.lofted; continue; }
        Part p = plan.parts[i];
        p.parent = p.parent >= 0 ? toSolid[size_t(p.parent)] : -1;
        const double f = o.floor*h;
        for (auto& r : p.radii) {
            const double minor = std::min(r[0], r[1]), major = std::max(r[0], r[1]);
            if (minor >= f) continue;
            if (major < 2*minor && minor > 0) { const double k = f/minor; r = {r[0]*k, r[1]*k}; }
            else r = {r[0] < r[1] ? f : std::max(r[0], f), r[0] < r[1] ? std::max(r[1], f) : f};
        }
        toSolid[i] = int(solid.parts.size());
        fromSolid.push_back(int(i));
        solid.parts.push_back(std::move(p));
    }

    if (!solid.parts.empty()) {
        // Recompute bounds after flooring sections: the original plan bounds
        // can underestimate the actual solid, especially with a custom floor.
        for (const auto& part : solid.parts)
            for (size_t i = 0; i < part.points.size(); ++i) {
                const double r = std::max(part.radii[i][0], part.radii[i][1]);
                for (int k = 0; k < 3; ++k) {
                    lo[k] = std::min(lo[k], part.points[i][k] - r);
                    hi[k] = std::max(hi[k], part.points[i][k] + r);
                }
            }
        const Body body(solid);
        // Gradient from four queries on a tetrahedron (Body::gradient takes six).
        auto gradient = [&](const Vec3& p, double k) {
            static const Vec3 e[4] = {{1, -1, -1}, {-1, -1, 1}, {-1, 1, -1}, {1, 1, 1}};
            Vec3 g{0, 0, 0};
            for (const auto& d : e) g = add(g, d, body.distance(add(p, d, k)));
            return scale(g, 1/(4*k));
        };
        // Grid with two cells of padding; nodes indexed (x, y, z).
        const int pad = 2;
        int dim[3];
        Vec3 origin;
        for (int k = 0; k < 3; ++k) {
            origin[k] = lo[k] - pad*h;
            const double cells = std::ceil((hi[k] - lo[k])/h);
            require(std::isfinite(cells) && cells >= 0 &&
                    cells <= double(std::numeric_limits<int>::max() - 2*pad - 1),
                    "blend grid dimension overflow");
            dim[k] = int(cells) + 2*pad;   // cells
        }
        const long nx = dim[0] + 1, ny = dim[1] + 1, nz = dim[2] + 1;
        // Check products before allocating or computing linear node indices.
        const long maxIndex = std::numeric_limits<long>::max();
        require(nx <= maxIndex/ny && nx*ny <= maxIndex/nz,
                "blend grid index overflow");
        require(static_cast<unsigned long long>(nx*ny*nz) <=
                std::vector<float>().max_size(), "blend grid allocation overflow");
        auto node = [&](long x, long y, long z) { return (z*ny + y)*nx + x; };
        auto at = [&](long x, long y, long z) { return Vec3{origin[0] + x*h, origin[1] + y*h, origin[2] + z*h}; };
        const size_t nodeCount = size_t(nx*ny*nz);
        require(o.maxGridNodes == 0 || nodeCount <= o.maxGridNodes,
                "blend grid node budget exceeded");
        std::vector<float> value(nodeCount, 1.f);
        // Blocks of B^3 cells: one query at the centre decides whether the block can hold surface
        // (the field is at most 1-Lipschitz; 1.5x margin for the elliptic sections' approximation).
        const int B = 4;
        const long bx = (dim[0] + B - 1)/B, by = (dim[1] + B - 1)/B, bz = (dim[2] + B - 1)/B;
        const double reach = 1.5*.8660254*B*h;
        std::atomic<long> evaluations{0};
        std::vector<char> active(size_t(bx*by*bz), 0);
        parallelFor(size_t(bx*by*bz), [&](size_t b) {
            const long X = long(b)%bx, Y = (long(b)/bx)%by, Z = long(b)/(bx*by);
            const Vec3 c = at(X*B, Y*B, Z*B);
            const double d = body.distance(add(c, Vec3{.5*B*h, .5*B*h, .5*B*h}));
            evaluations.fetch_add(1, std::memory_order_relaxed);
            active[b] = std::fabs(d) < reach ? 1 : (d < 0 ? 2 : 0);
        }, 16);
        // Each node belongs to exactly one block. Inspect all incident blocks
        // before writing it: exact samples take precedence over interior signs.
        // This avoids concurrent writes to shared boundary nodes (a C++ data race).
        parallelFor(size_t(bx*by*bz), [&](size_t b) {
            const long X = long(b)%bx, Y = (long(b)/bx)%by, Z = long(b)/(bx*by);
            const long ex = X == bx-1 ? dim[0] : (X+1)*B-1;
            const long ey = Y == by-1 ? dim[1] : (Y+1)*B-1;
            const long ez = Z == bz-1 ? dim[2] : (Z+1)*B-1;
            long count = 0;
            for (long z = Z*B; z <= ez; ++z)
                for (long y = Y*B; y <= ey; ++y)
                    for (long x = X*B; x <= ex; ++x) {
                        bool exact = false, interior = false, exterior = false;
                        for (long zz = Z - (Z > 0 && z == Z*B); zz <= Z; ++zz)
                            for (long yy = Y - (Y > 0 && y == Y*B); yy <= Y; ++yy)
                                for (long xx = X - (X > 0 && x == X*B); xx <= X; ++xx) {
                                    const char state = active[size_t((zz*by + yy)*bx + xx)];
                                    exact |= state == 1;
                                    interior |= state == 2;
                                    exterior |= state == 0;
                                }
                        if (exact || (interior && exterior)) {
                            value[size_t(node(x, y, z))] = float(body.distance(at(x, y, z))/h);
                            ++count;
                        } else if (interior) value[size_t(node(x, y, z))] = -1.f;
                    }
            evaluations.fetch_add(count, std::memory_order_relaxed);
        }, 1);
        m.evaluations = evaluations;

        // Surface nets: a vertex per surface patch of each cell with a sign change, at the mean of the
        // patch's edge crossings. A cell crossed by two sheets (two parts a cell apart, a saddle) gets
        // two vertices: patches are told apart on each cube face as marching cubes does (two crossed
        // edges belong together; four: the face centre's sign decides, the same in both cells that share
        // the face), so every edge of the mesh joins exactly two faces.
        static const int corner[8][3] = {{0,0,0},{1,0,0},{0,1,0},{1,1,0},{0,0,1},{1,0,1},{0,1,1},{1,1,1}};
        static const int edge[12][2] = {{0,1},{2,3},{4,5},{6,7},{0,2},{1,3},{4,6},{5,7},{0,4},{1,5},{2,6},{3,7}};
        static const int square[6][4] = {{0,1,3,2},{4,5,7,6},{0,1,5,4},{2,3,7,6},{0,2,6,4},{1,3,7,5}};
        auto edgeOf = [](int p, int q) {
            for (int e = 0; e < 12; ++e) if ((edge[e][0] == p && edge[e][1] == q) || (edge[e][0] == q && edge[e][1] == p)) return e;
            return -1;
        };
        struct Patches { int vertex[12]; };
        std::unordered_map<long, Patches> cellVertex;
        auto cellKey = [&](long x, long y, long z) { return (z*dim[1] + y)*long(dim[0]) + x; };
        for (long z = 0; z < dim[2]; ++z)
            for (long y = 0; y < dim[1]; ++y)
                for (long x = 0; x < dim[0]; ++x) {
                    float v[8];
                    int inside = 0;
                    for (int c = 0; c < 8; ++c) {
                        v[c] = value[size_t(node(x + corner[c][0], y + corner[c][1], z + corner[c][2]))];
                        inside += v[c] < 0;
                    }
                    if (inside == 0 || inside == 8) continue;
                    int root[12];
                    for (int e = 0; e < 12; ++e) root[e] = e;
                    auto find = [&](int e) { while (root[e] != e) e = root[e] = root[root[e]]; return e; };
                    auto join = [&](int p, int q) { root[find(p)] = find(q); };
                    auto crossed = [&](int e) { return (v[edge[e][0]] < 0) != (v[edge[e][1]] < 0); };
                    for (const auto& sq : square) {
                        int es[4], cut[4], n = 0;
                        for (int i = 0; i < 4; ++i) {
                            es[i] = edgeOf(sq[i], sq[(i + 1)%4]);
                            if (crossed(es[i])) cut[n++] = es[i];
                        }
                        if (n == 2) join(cut[0], cut[1]);
                        else if (n == 4) {
                            const bool centre = v[sq[0]] + v[sq[1]] + v[sq[2]] + v[sq[3]] < 0;
                            // A corner of the other sign than the centre is cut off on its own.
                            for (int i = 0; i < 4; ++i)
                                if ((v[sq[i]] < 0) != centre) join(es[(i + 3)%4], es[i]);
                        }
                    }
                    Patches cell;
                    Vec3 sum[12];
                    int count[12] = {0}, slot[12];
                    for (int e = 0; e < 12; ++e) { cell.vertex[e] = -1; slot[e] = -1; sum[e] = {0, 0, 0}; }
                    for (int e = 0; e < 12; ++e) {
                        if (!crossed(e)) continue;
                        const int r = find(e);
                        const float a = v[edge[e][0]], b = v[edge[e][1]];
                        const double t = a/(double(a) - b);
                        for (int q = 0; q < 3; ++q) sum[r][q] += corner[edge[e][0]][q] + t*(corner[edge[e][1]][q] - corner[edge[e][0]][q]);
                        ++count[r];
                    }
                    for (int e = 0; e < 12; ++e) {
                        if (!crossed(e)) continue;
                        const int r = find(e);
                        if (slot[r] < 0) {
                            slot[r] = int(m.positions.size());
                            Vec3 p = at(x, y, z);
                            for (int q = 0; q < 3; ++q) p[q] += sum[r][q]/count[r]*h;
                            m.positions.push_back(p);
                        }
                        cell.vertex[e] = slot[r];
                    }
                    cellVertex[cellKey(x, y, z)] = cell;
                }
        // Onto the zero set: Newton steps along the gradient, at most half a cell each.
        auto pull = [&](Vec3& p, int steps) {
            for (int s = 0; s < steps; ++s) {
                const double d = body.distance(p);
                const Vec3 g = gradient(p, .25*h);
                const double gg = dot(g, g);
                if (!(gg > 1e-12)) break;
                double step = d/gg;
                const double len = std::fabs(step)*std::sqrt(gg);
                if (len > .5*h) step *= .5*h/len;
                p = add(p, g, -step);
                if (std::fabs(d) < 1e-4*h) break;
            }
        };

        // Faces: every grid edge with a sign change joins the four cells around it.
        auto quad = [&](int a, int b, int c, int d, bool flip) {
            if (flip) std::swap(b, d);
            // Maximize the worst triangle's scale-independent shape quality.
            // A short diagonal alone can produce a nearly collinear triangle.
            auto quality = [&](int i, int j, int k) {
                const Vec3 u = sub(m.positions[size_t(j)], m.positions[size_t(i)]);
                const Vec3 v = sub(m.positions[size_t(k)], m.positions[size_t(i)]);
                const Vec3 w = sub(v, u);
                const Vec3 n{u[1]*v[2]-u[2]*v[1], u[2]*v[0]-u[0]*v[2],
                             u[0]*v[1]-u[1]*v[0]};
                const double sum = dot(u,u)+dot(v,v)+dot(w,w);
                return sum > 0 ? dot(n,n)/(sum*sum) : 0.;
            };
            const double ac = std::min(quality(a,b,c), quality(a,c,d));
            const double bd = std::min(quality(a,b,d), quality(b,c,d));
            if (ac >= bd) { m.faces.push_back({a, b, c}); m.faces.push_back({a, c, d}); }
            else { m.faces.push_back({a, b, d}); m.faces.push_back({b, c, d}); }
        };
        auto vertex = [&](long x, long y, long z, int e) {
            auto it = cellVertex.find(cellKey(x, y, z));
            return it == cellVertex.end() ? -1 : it->second.vertex[e];
        };
        for (long z = 1; z < dim[2]; ++z)
            for (long y = 1; y < dim[1]; ++y)
                for (long x = 1; x < dim[0]; ++x) {
                    const bool in0 = value[size_t(node(x, y, z))] < 0;
                    {   // +x edge from this node: the four cells around it, local edges 3, 2, 0, 1
                        const bool in1 = value[size_t(node(x + 1, y, z))] < 0;
                        if (in0 != in1) {
                            const int a = vertex(x, y - 1, z - 1, 3), b = vertex(x, y, z - 1, 2), c = vertex(x, y, z, 0), d = vertex(x, y - 1, z, 1);
                            if (a >= 0 && b >= 0 && c >= 0 && d >= 0) quad(a, b, c, d, in1);
                        }
                    }
                    {   // +y edge: local edges 7, 5, 4, 6
                        const bool in1 = value[size_t(node(x, y + 1, z))] < 0;
                        if (in0 != in1) {
                            const int a = vertex(x - 1, y, z - 1, 7), b = vertex(x - 1, y, z, 5), c = vertex(x, y, z, 4), d = vertex(x, y, z - 1, 6);
                            if (a >= 0 && b >= 0 && c >= 0 && d >= 0) quad(a, b, c, d, in1);
                        }
                    }
                    {   // +z edge: local edges 11, 10, 8, 9
                        const bool in1 = value[size_t(node(x, y, z + 1))] < 0;
                        if (in0 != in1) {
                            const int a = vertex(x - 1, y - 1, z, 11), b = vertex(x, y - 1, z, 10), c = vertex(x, y, z, 8), d = vertex(x - 1, y, z, 9);
                            if (a >= 0 && b >= 0 && c >= 0 && d >= 0) quad(a, b, c, d, in1);
                        }
                    }
                }
        // Use the unprojected surface nets as the reference for both projection
        // and relaxation. Faces must exist before testing a displacement.
        auto acceptDisplacement = [&](std::vector<Vec3>& next) {
            // Validate the simultaneous displacement, not individual vertices:
            // neighbouring vertices can jointly collapse or reverse a triangle.
            auto normal = [](const Vec3& a, const Vec3& b, const Vec3& c) {
                const Vec3 u = sub(b, a), v = sub(c, a);
                return Vec3{u[1]*v[2]-u[2]*v[1],
                            u[2]*v[0]-u[0]*v[2],
                            u[0]*v[1]-u[1]*v[0]};
            };
            const double areaFloor2 = 1e-16*h*h*h*h;
            bool accepted = false;
            for (int attempt = 0; attempt < 8; ++attempt) {
                bool valid = true;
                for (const auto& f : m.faces) {
                    const size_t a = size_t(f[0]), b = size_t(f[1]), c = size_t(f[2]);
                    const Vec3 before = normal(m.positions[a], m.positions[b], m.positions[c]);
                    const Vec3 after = normal(next[a], next[b], next[c]);
                    const double old2 = dot(before, before), new2 = dot(after, after);
                    if (!std::isfinite(new2) ||
                        (old2 > areaFloor2 &&
                         (new2 < std::max(areaFloor2, .01*old2) || dot(before, after) <= 0)) ||
                        (old2 <= areaFloor2 && new2 < old2)) {
                        valid = false;
                        break;
                    }
                }
                if (valid) { accepted = true; break; }
                for (size_t i = 0; i < next.size(); ++i)
                    next[i] = add(m.positions[i], sub(next[i], m.positions[i]), .5);
            }
            return accepted;
        };
        if (o.project > 0) {
            std::vector<Vec3> next = m.positions;
            parallelFor(next.size(), [&](size_t i) { pull(next[i], o.project); }, 32);
            if (acceptDisplacement(next)) m.positions.swap(next);
        }
        // Surface nets leave uneven, sometimes folded triangles where the surface cuts a cell corner:
        // smooth toward the ring mean and pull back onto the surface, a few rounds.
        if (o.relax > 0) {
            std::vector<std::vector<int>> ring(m.positions.size());
            for (const auto& f : m.faces)
                for (int k = 0; k < 3; ++k) ring[size_t(f[k])].push_back(f[(k + 1)%3]), ring[size_t(f[(k + 1)%3])].push_back(f[k]);
            for (auto& r : ring) { std::sort(r.begin(), r.end()); r.erase(std::unique(r.begin(), r.end()), r.end()); }
            for (int round = 0; round < o.relax; ++round) {
                std::vector<Vec3> next = m.positions;
                parallelFor(m.positions.size(), [&](size_t i) {
                    if (ring[i].empty()) return;
                    Vec3 mean{0, 0, 0};
                    for (int j : ring[i]) mean = add(mean, m.positions[size_t(j)]);
                    mean = scale(mean, 1./double(ring[i].size()));
                    // Tangential only: the step slides along the surface and never across a crease.
                    Vec3 step = sub(mean, m.positions[i]);
                    const Vec3 g = gradient(m.positions[i], .25*h);
                    const double gg = dot(g, g);
                    if (!(gg > 1e-12)) return;
                    step = add(step, g, -dot(step, g)/gg);
                    Vec3 p = add(m.positions[i], step, .5);
                    // Back onto the surface along the same gradient (one query).
                    double back = body.distance(p)/gg;
                    const double len = std::fabs(back)*std::sqrt(gg);
                    if (len > .5*h) back *= .5*h/len;
                    next[i] = add(p, g, -back);
                }, 32);
                if (!acceptDisplacement(next)) break;
                m.positions.swap(next);
            }
        }
        // Labels: the part nearest to each face's centre.
        m.owners.assign(m.faces.size(), 0);
        parallelFor(m.faces.size(), [&](size_t f) {
            Vec3 c{0, 0, 0};
            for (int k = 0; k < 3; ++k) c = add(c, m.positions[size_t(m.faces[f][k])], 1./3);
            const int owner = body.probe(c).owner;
            m.owners[f] = owner >= 0 ? fromSolid[size_t(owner)] : fromSolid.front();
        }, 64);
    }

    m.gridFaces = int(m.faces.size());
    if (m.lofted > 0) {
        LoftOptions lo2 = o.loft;
        lo2.only = thin;
        const TubeMesh t = meshLoft(plan, lo2);
        const int base = int(m.positions.size());
        m.positions.insert(m.positions.end(), t.positions.begin(), t.positions.end());
        for (size_t f = 0; f < t.faces.size(); ++f) {
            m.faces.push_back({t.faces[f][0] + base, t.faces[f][1] + base, t.faces[f][2] + base});
            m.owners.push_back(t.owners[f]);
        }
    }
    return m;
}

}  // namespace aiverse::genesis::morph
