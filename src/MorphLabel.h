#pragma once
// Mesher output contract: labelled triangle mesh with join loops.
//
//   Plan --buildPlan--> Plan
//   Plan --Body--> implicit body (MorphSdf.h)
//   Body --meshBody--> PartMesh (this file): welded triangles, one part label per
//        face, one join loop per child part.
//   PartMesh --rig/uv/materials/glb--> GLB (to be ported, see docs/morph-runtime.md)
//
// Every stage after meshing reads only PartMesh and Plan.
#include "MorphRemesh.h"

namespace aiverse::genesis::morph {

struct PartJoin {
    int child = -1, parent = -1;  // indices into Plan::parts
    std::vector<int> loop;        // closed vertex loop between the two patches, in order
};

struct PartMesh {
    std::vector<Vec3> positions;              // welded, unique
    std::vector<std::array<int, 3>> faces;    // counter-clockwise seen from outside
    std::vector<int> faceParts;               // Plan::parts index per face
    std::vector<PartJoin> joins;                  // one per child part with a patch
    std::vector<std::string> issues;          // contract violations found while labelling
    bool preserveSections = false;           // swept axes: keep station positions during export
};

struct PartMeshOptions {
    SdfOptions sdf;
    MeshOptions mesh{.3};    // Q1 settings (earth predator: ~64k faces, ~40 s); demos may pass coarser
    RemeshOptions remesh{.35};
    int remeshStages = 30;  // collapse, flip, relax, dihedral flips (no split)
    // Sheet cut leaks retried with only the leaked parts contoured; after that,
    // every thin organ is contoured with the body (each retry contours it again).
    int sheetRetries = 1;
    // Cut thin organs on the contoured mesh, then remesh with the cut loops frozen
    // (the remesh budget can coarsen a stub until its cut leaks).
    bool cutBeforeRemesh = false;
    // In-game profile: creatures meshed at run time in seconds (docs/morph-runtime.md):
    // contouring cells 2.3x coarser, 30 000 triangles. Not tuned for the Q1 validators.
    // Thinnest round section the mesher draws, as a fraction of the plan's largest
    // extent (0 = as planned): thinner round parts (trap teeth, claws, toes) are
    // thickened to it, see coarsenPlan. Flat sections (blades, leaves) keep their
    // thickness: they are swept or floored as rims.
    double minRadius = 0;
    static PartMeshOptions game() {
        PartMeshOptions o;
        o.mesh.resolution = .7;
        o.remesh.budget = 30000;
        o.sheetRetries = 0;
        o.cutBeforeRemesh = true;
        o.minRadius = std::getenv("MORPH_MIN_RADIUS") ? std::atof(std::getenv("MORPH_MIN_RADIUS")) : .0025;
        if (!std::getenv("MORPH_MIN_FEATURE")) o.mesh.minFeature = .01;
        return o;
    }
};

// The plan as the mesher draws it under `opt`: round sections (major < 2 minor)
// thinner than opt.minRadius times the largest extent are scaled up to it.
// Part order, points and labels are unchanged.
inline Plan coarsenPlan(const Plan& plan, const PartMeshOptions& opt) {
    if (!(opt.minRadius > 0)) return plan;
    Vec3 lo{INFINITY, INFINITY, INFINITY}, hi{-INFINITY, -INFINITY, -INFINITY};
    for (auto& part : plan.parts)
        for (auto& p : part.points)
            for (int k = 0; k < 3; ++k) lo[k] = std::min(lo[k], p[k]), hi[k] = std::max(hi[k], p[k]);
    double extent = 0;
    for (int k = 0; k < 3; ++k) extent = std::max(extent, hi[k] - lo[k]);
    const double floor = opt.minRadius*extent;
    Plan out = plan;
    for (auto& part : out.parts)
        for (auto& r : part.radii) {
            double minor = std::min(r[0], r[1]), major = std::max(r[0], r[1]);
            if (major >= 2*minor || !(minor > 0) || minor >= floor) continue;
            double k = floor/minor;
            r = {r[0]*k, r[1]*k};
        }
    return out;
}

namespace detail {
inline std::vector<std::array<int, 3>> faceNeighbours(const Mesh& m) {
    std::unordered_map<std::uint64_t, std::pair<int, int>> edges;
    std::vector<std::array<int, 3>> nb(m.faces.size(), {-1, -1, -1});
    for (int f = 0; f < (int)m.faces.size(); ++f)
        for (int k = 0; k < 3; ++k) {
            int a = m.faces[f][k], b = m.faces[f][(k+1)%3];
            auto key = edgeKey(std::min(a, b), std::max(a, b));
            auto it = edges.find(key);
            if (it == edges.end()) edges[key] = {f, k};
            else {
                nb[f][k] = it->second.first;
                nb[it->second.first][it->second.second] = f;
            }
        }
    return nb;
}
} // namespace detail

namespace detail {
// Cut the mesh along the zero set of `field` (child minus parent distance) near
// a join, so that the child/parent label border is a smooth curve on the
// surface (the mitre plane on end-to-end joins), not a staircase of faces.
template <class Field, class Near>
inline void cutField(PartMesh& s, Field&& field, Near&& near, std::vector<int>* attr = nullptr) {
    std::vector<double> sd(s.positions.size(), INFINITY);
    for (size_t v = 0; v < s.positions.size(); ++v)
        if (near(s.positions[v])) sd[v] = field(s.positions[v]);
    // Snap a vertex onto a crossing that lies within 15 % of an edge from it.
    for (auto f : s.faces)
        for (int k = 0; k < 3; ++k) {
            int a = f[k], b = f[(k+1)%3];
            if (!std::isfinite(sd[a]) || !std::isfinite(sd[b])) continue;
            if (!((sd[a] > 0 && sd[b] < 0) || (sd[a] < 0 && sd[b] > 0))) continue;
            double t = sd[a]/(sd[a] - sd[b]);
            if (t < .15) s.positions[a] = add(s.positions[a], sub(s.positions[b], s.positions[a]), t), sd[a] = 0;
            else if (t > .85) s.positions[b] = add(s.positions[b], sub(s.positions[a], s.positions[b]), 1 - t), sd[b] = 0;
        }
    std::unordered_map<std::uint64_t, int> made;
    auto ekey = [](int a, int b) { return edgeKey(std::min(a, b), std::max(a, b)); };
    for (auto f : s.faces) {
        bool ok = true;
        for (int v : f) ok &= std::isfinite(sd[v]);
        if (!ok) continue;
        for (int k = 0; k < 3; ++k) {
            int a = f[k], b = f[(k+1)%3];
            if (!((sd[a] > 0 && sd[b] < 0) || (sd[a] < 0 && sd[b] > 0))) continue;
            auto key = ekey(a, b);
            if (made.count(key)) continue;
            double t = sd[a]/(sd[a] - sd[b]);
            s.positions.push_back(add(s.positions[a], sub(s.positions[b], s.positions[a]), t));
            sd.push_back(0);
            made[key] = (int)s.positions.size() - 1;
        }
    }
    std::vector<std::array<int, 3>> out;
    std::vector<int> outAttr;
    out.reserve(s.faces.size() + 2*made.size());
    for (size_t fi = 0; fi < s.faces.size(); ++fi) {
        auto f = s.faces[fi];
        size_t start = out.size();
        int mid[3], count = 0;
        for (int k = 0; k < 3; ++k) {
            auto it = made.find(ekey(f[k], f[(k+1)%3]));
            mid[k] = it == made.end() ? -1 : it->second;
            count += mid[k] >= 0;
        }
        if (!count) {
            out.push_back(f);
        } else if (count == 1) {
            int k = mid[0] >= 0 ? 0 : mid[1] >= 0 ? 1 : 2;  // edge f[k]-f[k+1]
            int a = f[k], b = f[(k+1)%3], c = f[(k+2)%3], m = mid[k];
            out.push_back({a, m, c});
            out.push_back({m, b, c});
        } else if (count == 2) {
            int k = mid[0] < 0 ? 0 : mid[1] < 0 ? 1 : 2;   // uncut edge f[k]-f[k+1]
            int a = f[k], b = f[(k+1)%3], c = f[(k+2)%3];
            int mbc = mid[(k+1)%3], mca = mid[(k+2)%3];
            out.push_back({c, mca, mbc});
            out.push_back({a, b, mbc});
            out.push_back({a, mbc, mca});
        } else {
            out.push_back({f[0], mid[0], mid[2]});
            out.push_back({mid[0], f[1], mid[1]});
            out.push_back({mid[2], mid[1], f[2]});
            out.push_back({mid[0], mid[1], mid[2]});
        }
        if (attr) outAttr.insert(outAttr.end(), out.size() - start, (*attr)[fi]);
    }
    if (attr) attr->swap(outAttr);
    s.faces.swap(out);
}
// Split edges whose faces meet at more than `degrees` (smooth-min fillets are
// tighter than the contouring cells), projecting each new vertex on the body.
inline void refineSharp(const Body& body, std::vector<Vec3>& pos, std::vector<std::array<int, 3>>& faces,
                        double degrees = 24, int rounds = 4) {
    double limit = std::cos(degrees*PI/180);
    auto normal = [&](const std::array<int, 3>& f) {
        return unit(cross(sub(pos[f[1]], pos[f[0]]), sub(pos[f[2]], pos[f[0]])));
    };
    for (int round = 0; round < rounds; ++round) {
        std::unordered_map<std::uint64_t, std::pair<int, int>> edges;  // directed edge -> face, corner
        for (int f = 0; f < (int)faces.size(); ++f)
            for (int k = 0; k < 3; ++k) edges[edgeKey(faces[f][k], faces[f][(k+1)%3])] = {f, k};
        std::vector<char> used(faces.size(), 0), touched(pos.size() + faces.size(), 0);
        size_t before = faces.size();
        for (int f = 0; f < (int)before; ++f) {
            if (used[f]) continue;
            // Longest sharp edge of f whose other face is also untouched.
            int best = -1;
            double bestLen = 0;
            int other = -1;
            Vec3 nf = normal(faces[f]);
            for (int k = 0; k < 3; ++k) {
                int a = faces[f][k], b = faces[f][(k+1)%3];
                auto it = edges.find(edgeKey(b, a));
                if (it == edges.end() || used[it->second.first]) continue;
                if (dot(nf, normal(faces[it->second.first])) >= limit) continue;
                double l = norm(sub(pos[a], pos[b]));
                if (l > bestLen) bestLen = l, best = k, other = it->second.first;
            }
            if (best < 0) continue;
            int a = faces[f][best], b = faces[f][(best+1)%3], c = faces[f][(best+2)%3];
            int g = other, kg = edges[edgeKey(b, a)].second;
            int d = faces[g][(kg+2)%3];
            // One split per vertex and round: repeated splits at a vertex make needle fans.
            if (touched[a] || touched[b] || touched[c] || touched[d]) continue;
            // Split only edges that are the longest of both faces (keeps shapes).
            auto longest = [&](const std::array<int, 3>& t) {
                double l = 0;
                for (int k = 0; k < 3; ++k) l = std::max(l, norm(sub(pos[t[k]], pos[t[(k+1)%3]])));
                return l;
            };
            if (bestLen < .99*longest(faces[f]) || bestLen < .99*longest(faces[g])) continue;
            Vec3 m = scale(add(pos[a], pos[b]), .5);
            // Bounded Newton projection onto the body.
            double size = bestLen;
            Vec3 q = m;
            for (int it = 0; it < 8; ++it) {
                double dist = body(q);
                if (std::fabs(dist) < size*1e-5) break;
                Vec3 gr = body.gradient(q, std::max(size*.01, 1e-10));
                double g2 = dot(gr, gr);
                if (g2 < 1e-6) break;
                Vec3 step = scale(gr, -dist/g2);
                double sl = norm(step);
                if (sl > .3*size) step = scale(step, .3*size/sl);
                q = add(q, step);
            }
            if (norm(sub(q, m)) > .5*size) q = m;
            int v = (int)pos.size();
            pos.push_back(q);
            std::array<int, 3> f1{a, v, c}, f2{v, b, c}, g1{b, v, d}, g2{v, a, d};
            // Keep orientation: reject if any new face turns against the old ones.
            Vec3 ng = normal(faces[g]);
            if (dot(normal(f1), nf) < .5 || dot(normal(f2), nf) < .5 || dot(normal(g1), ng) < .5 || dot(normal(g2), ng) < .5) {
                pos.pop_back();
                continue;
            }
            faces[f] = f1;
            faces[g] = g1;
            faces.push_back(f2);
            faces.push_back(g2);
            used[f] = used[g] = 1;
            touched[a] = touched[b] = touched[c] = touched[d] = 1;
        }
        if (faces.size() == before) break;
    }
}

// Folds (a corner whose face turns against its vertex normal) break the
// UV/tangent stage. Relax such vertices to their ring centroid and project.
inline int repairFolds(const Body& body, std::vector<Vec3>& pos, const std::vector<std::array<int, 3>>& faces, int rounds = 6) {
    std::vector<std::vector<int>> ring(pos.size()), incident(pos.size());
    for (int f = 0; f < (int)faces.size(); ++f)
        for (int k = 0; k < 3; ++k) {
            ring[faces[f][k]].push_back(faces[f][(k+1)%3]);
            incident[faces[f][k]].push_back(f);
        }
    // Judge corners at export precision (float32): a near-collinear sliver left
    // by the join cut can flip orientation when its vertices are rounded.
    auto r32 = [&](int v) { return Vec3{(double)(float)pos[v][0], (double)(float)pos[v][1], (double)(float)pos[v][2]}; };
    auto fn = [&](int f) { auto& t = faces[f]; Vec3 a = r32(t[0]); return cross(sub(r32(t[1]), a), sub(r32(t[2]), a)); };
    auto sliver = [&](int f) {
        auto& t = faces[f];
        double e = 0;
        for (int k = 0; k < 3; ++k) e = std::max(e, dot(sub(pos[t[k]], pos[t[(k+1)%3]]), sub(pos[t[k]], pos[t[(k+1)%3]])));
        return norm(fn(f)) <= 1e-4*e;
    };
    int fixedCount = 0;
    for (int round = 0; round < rounds; ++round) {
        // Angle-weighted vertex normals, as the UV/tangent stage computes them
        // (mesh.angle_normals): an area-weighted test passes corners UV rejects.
        std::vector<Vec3> vn(pos.size(), Vec3{0, 0, 0});
        for (int f = 0; f < (int)faces.size(); ++f) {
            Vec3 n = fn(f);
            double area = norm(n);
            if (!(area > 0)) continue;
            for (int k = 0; k < 3; ++k) {
                Vec3 o = r32(faces[f][k]), e1 = sub(r32(faces[f][(k+1)%3]), o), e2 = sub(r32(faces[f][(k+2)%3]), o);
                vn[faces[f][k]] = add(vn[faces[f][k]], scale(n, std::atan2(area, dot(e1, e2))/area));
            }
        }
        std::vector<int> bad;
        for (size_t v = 0; v < pos.size(); ++v)
            for (int f : incident[v])
                if (dot(fn(f), vn[v]) <= .05*norm(fn(f))*norm(vn[v]) || sliver(f)) { bad.push_back((int)v); break; }
        if (bad.empty()) break;
        std::vector<char> mark(pos.size(), 0);
        for (int v : bad) {
            mark[v] = 1;
            for (int u : ring[v]) mark[u] = 1;
        }
        for (size_t v = 0; v < pos.size(); ++v) {
            if (!mark[v] || ring[v].empty()) continue;
            Vec3 c{0, 0, 0};
            double len = 0;
            for (int u : ring[v]) c = add(c, pos[u]), len += norm(sub(pos[u], pos[v]));
            c = scale(c, 1./ring[v].size());
            len /= ring[v].size();
            for (int it = 0; it < 6; ++it) {
                double d = body(c);
                Vec3 g = body.gradient(c, std::max(len*.01, 1e-10));
                double g2 = dot(g, g);
                if (g2 < 1e-9 || std::fabs(d) < len*1e-5) break;
                Vec3 step = scale(g, -d/g2);
                double sl = norm(step);
                if (sl > .3*len) step = scale(step, .3*len/sl);
                c = add(c, step);
            }
            pos[v] = c;
            ++fixedCount;
        }
    }
    return fixedCount;
}

// A triangle that faces into the body (remesher fold) is flipped with the
// neighbour across one of its edges when both new triangles face outwards.
inline int untangle(const Body& body, const std::vector<Vec3>& pos, std::vector<std::array<int, 3>>& faces) {
    auto normal = [&](const std::array<int, 3>& t) { return cross(sub(pos[t[1]], pos[t[0]]), sub(pos[t[2]], pos[t[0]])); };
    auto outward = [&](const std::array<int, 3>& t) {
        Vec3 c = scale(add(add(pos[t[0]], pos[t[1]]), pos[t[2]]), 1./3);
        Vec3 n = normal(t);
        double l = std::sqrt(norm(n));
        return dot(n, body.gradient(c, std::max(l*.05, 1e-9))) > 0;
    };
    int count = 0;
    std::vector<char> out;
    std::vector<int> rewritten;
    for (int round = 0; round < 3; ++round) {
        std::unordered_map<std::uint64_t, std::pair<int, int>> edges;
        for (int f = 0; f < (int)faces.size(); ++f)
            for (int k = 0; k < 3; ++k) edges[edgeKey(faces[f][k], faces[f][(k+1)%3])] = {f, k};
        auto hasEdge = [&](int u, int v) { return edges.count(edgeKey(u, v)) || edges.count(edgeKey(v, u)); };
        // Corner folds: a face that turns against one of its vertex normals.
        std::vector<Vec3> vn(pos.size(), Vec3{0, 0, 0});
        for (auto& t : faces) {
            Vec3 n = normal(t);
            for (int v : t) vn[v] = add(vn[v], n);
        }
        auto folded = [&](const std::array<int, 3>& t) {
            Vec3 n = normal(t);
            for (int v : t)
                if (dot(n, vn[v]) <= .05*norm(n)*norm(vn[v])) return true;
            return false;
        };
        auto minAngle = [&](const std::array<int, 3>& t) {
            double m = PI;
            for (int k = 0; k < 3; ++k) {
                Vec3 a = sub(pos[t[(k+1)%3]], pos[t[k]]), b = sub(pos[t[(k+2)%3]], pos[t[k]]);
                double la = norm(a), lb = norm(b);
                if (la <= 0 || lb <= 0) return 0.;
                m = std::min(m, std::acos(std::clamp(dot(a, b)/(la*lb), -1., 1.)));
            }
            return m;
        };
        int changed = 0;
        std::vector<char> used(faces.size(), 0);
        // Orientation of every face, in parallel (a face is only rewritten once used;
        // later rounds recompute only the faces the previous round rewrote).
        if (round == 0) {
            out.assign(faces.size(), 0);
            parallelFor(faces.size(), [&](size_t f) { out[f] = outward(faces[f]); }, 256);
        } else {
            parallelFor(rewritten.size(), [&](size_t i) { out[rewritten[i]] = outward(faces[rewritten[i]]); }, 64);
        }
        rewritten.clear();
        // Orientation of each candidate flip of a bad face, also in parallel: it reads
        // the faces as they are now, and the loop below only takes a flip whose two
        // faces are still unchanged (so the answer is the one it would compute).
        std::vector<int> bad;
        for (int f = 0; f < (int)faces.size(); ++f)
            if (!out[f] || folded(faces[f])) bad.push_back(f);
        std::vector<int> slot(faces.size(), -1);
        for (size_t i = 0; i < bad.size(); ++i) slot[bad[i]] = (int)i;
        std::vector<std::array<char, 3>> flipOut(bad.size(), {0, 0, 0});
        parallelFor(bad.size(), [&](size_t i) {
            int f = bad[i];
            for (int k = 0; k < 3; ++k) {
                int a = faces[f][k], b = faces[f][(k+1)%3], c = faces[f][(k+2)%3];
                auto it = edges.find(edgeKey(b, a));
                if (it == edges.end()) continue;
                int g = it->second.first, d = faces[g][(it->second.second + 2)%3];
                if (c == d) continue;
                flipOut[i][k] = outward({c, a, d}) && outward({d, b, c});
            }
        }, 16);
        for (int f = 0; f < (int)faces.size(); ++f) {
            if (used[f]) continue;
            bool inward = !out[f];
            if (slot[f] < 0) continue;
            for (int k = 0; k < 3; ++k) {
                int a = faces[f][k], b = faces[f][(k+1)%3], c = faces[f][(k+2)%3];
                auto it = edges.find(edgeKey(b, a));
                if (it == edges.end() || used[it->second.first]) continue;
                int g = it->second.first, d = faces[g][(it->second.second + 2)%3];
                if (c == d || hasEdge(c, d)) continue;
                std::array<int, 3> f1{c, a, d}, g1{d, b, c};
                if (!flipOut[slot[f]][k]) continue;
                if (!inward && std::min(minAngle(f1), minAngle(g1)) <= std::min(minAngle(faces[f]), minAngle(faces[g]))) continue;
                if (dot(unit(normal(f1)), unit(normal(g1))) < .5) continue;
                faces[f] = f1;
                faces[g] = g1;
                used[f] = used[g] = 1;
                rewritten.push_back(f), rewritten.push_back(g);
                ++changed;
                break;
            }
        }
        count += changed;
        if (!changed) break;
    }
    return count;
}

// GPU-TWIN: exempt — bounded offline cleanup of an individual export.
// Reduce the signed angle between adjacent triangles without splitting
// edges, changing the face owners or manufacturing a hard normal seam.
// Only commit the result if the entire mesh satisfies the crease bound.
inline void smoothCreases(const Plan& plan, PartMesh& mesh, std::vector<Vec3>& p,
                          const std::vector<std::array<int, 3>>& nb) {
    constexpr double target = 29*PI/180;  // leave room for float32 rounding
    const auto& faces = mesh.faces;
    const auto& base = mesh.positions;
    std::vector<Vec3> delta(p.size()), normal(faces.size());
    std::vector<double> area(faces.size()), radius(p.size(), INFINITY);
    // Check the original mesh before shifting any join. A join adjustment
    // alone may fix the only crease, and a smooth mesh must stay untouched.
    bool needsCorrection = false;
    for (int f = 0; f < (int)faces.size(); ++f) {
        auto t = faces[f];
        if (!needsCorrection) {
            Vec3 n = cross(sub(base[t[1]], base[t[0]]), sub(base[t[2]], base[t[0]]));
            double len = norm(n);
            if (!(len > 0)) return;
            normal[f] = scale(n, 1/len);
            for (int g : nb[f])
                if (g >= 0 && g < f && dot(normal[f], normal[g]) < std::cos(30*PI/180))
                    needsCorrection = true;
        }
        for (int k = 0; k < 3; ++k) {
            int a = t[k], b = t[(k+1)%3];
            double bound = .25*norm(sub(base[b], base[a]));
            radius[a] = std::min(radius[a], bound);
            radius[b] = std::min(radius[b], bound);
        }
    }
    if (!needsCorrection) return;

    // A continuous sweep uses the arithmetic mean at a shared end.
    // Balance relative radius errors at the actual join: the harmonic
    // mean differs by ((a-b)/(a+b))^2 of that mean. Use one scale for
    // the ring so a correction cannot change its aspect ratio.
    for (const auto& join : mesh.joins) {
        const auto& child = plan.parts[join.child];
        const auto& parent = plan.parts[join.parent];
        auto root = child.points.front();
        bool end = root == parent.points.back();
        if ((!end && root != parent.points.front()) || !Body::continues(parent, child, end)) continue;
        auto a = end ? parent.radii.back() : parent.radii.front();
        auto b = child.radii.front();
        double change = 0;
        for (int k = 0; k < 2; ++k) {
            double ratio = (a[k]-b[k])/(a[k]+b[k]);
            change += .5*ratio*ratio;
        }
        for (int v : join.loop) {
            Vec3 offset = sub(root, base[v]);
            if (change*norm(offset) > radius[v]) return;
            p[v] = add(base[v], offset, change);
        }
    }

    constexpr int passes = 40;
    for (int pass = 0; pass <= passes; ++pass) {
        for (size_t f = 0; f < faces.size(); ++f) {
            auto [a,b,c] = faces[f];
            Vec3 n = cross(sub(p[b], p[a]), sub(p[c], p[a]));
            double len = norm(n);
            if (!(len > 0)) return;
            Vec3 initial = cross(sub(base[b], base[a]), sub(base[c], base[a]));
            // Guard against flipping or collapsing a triangle in a narrow fan.
            if (dot(n, initial) < .75*len*norm(initial) || len < .5*norm(initial)) return;
            normal[f] = scale(n, 1/len);
            area[f] = len;
        }
        std::fill(delta.begin(), delta.end(), Vec3{});
        double worst = 1;
        for (int f = 0; f < (int)faces.size(); ++f)
            for (int k = 0; k < 3; ++k) {
                int g = nb[f][k];
                if (g < f) continue;
                double cosine = dot(normal[f], normal[g]);
                worst = std::min(worst, cosine);
                if (cosine >= std::cos(target)) continue;

                // a--b is the hinge, c and d the opposite vertices. The angle
                // gradient at c and d is the face normal divided by altitude.
                // Distribute the opposite reaction along the hinge by projection.
                int a = faces[f][k], b = faces[f][(k+1)%3], c = faces[f][(k+2)%3];
                int d = -1;
                for (int v : faces[g]) if (v != a && v != b) d = v;
                if (d < 0) return;
                Vec3 e = sub(p[b], p[a]);
                double l2 = dot(e, e);
                Vec3 gc = scale(normal[f], std::sqrt(l2)/area[f]);
                Vec3 gd = scale(normal[g], std::sqrt(l2)/area[g]);
                Vec3 gb = add(scale(gc, -dot(sub(p[c], p[a]), e)/l2),
                              gd, -dot(sub(p[d], p[a]), e)/l2);
                Vec3 ga = scale(add(gb, add(gc, gd)), -1);
                double excess = std::acos(std::max(-1., cosine)) - target;
                double step = .65*std::copysign(excess, dot(cross(normal[f], normal[g]), e)) /
                              (dot(ga,ga) + dot(gb,gb) + dot(gc,gc) + dot(gd,gd));
                delta[a] = add(delta[a], ga, step);
                delta[b] = add(delta[b], gb, step);
                delta[c] = add(delta[c], gc, step);
                delta[d] = add(delta[d], gd, step);
            }
        if (worst >= std::cos(29.95*PI/180)) {
            mesh.positions.swap(p);
            return;
        }
        if (pass == passes) return;
        // Simultaneous corrections in stable face order. Limit total travel
        // from the original mesh to a quarter of the shortest incident edge.
        for (size_t v = 0; v < p.size(); ++v) {
            Vec3 move = add(sub(p[v], base[v]), delta[v]);
            double len = norm(move);
            p[v] = add(base[v], move, len > radius[v] ? radius[v]/len : 1.);
        }
    }
}

struct JoinRegion {
    int child, parent;
    Vec3 center;
    double reach;
    Vec3 plane{};
};
// Where each child meets its parent: around the child's root station.
inline std::vector<JoinRegion> joinRegions(const Plan& plan, const Body& body) {
    std::vector<JoinRegion> out;
    const bool axial = axialAnimal(plan);
    for (int c = 0; c < (int)plan.parts.size(); ++c) {
        const Part& child = plan.parts[c];
        if (child.parent < 0) continue;
        double r = std::max(child.radii[0][0], child.radii[0][1]);
        double length = 0;
        for (size_t i = 0; i + 1 < child.points.size(); ++i) length += norm(sub(child.points[i+1], child.points[i]));
        double reach = std::min(3*r, r + length);  // short children (necks) must not reach the grandchild
        for (auto& j : body.joints)
            if (j.child == c) reach = std::max(reach, j.reach);
        JoinRegion region{c, child.parent, child.points[0], reach};
        const Part& parent = plan.parts[child.parent];
        if (axial && child.points.size() > 1 && parent.points.size() > 1 &&
            child.points.front() == parent.points.back()) {
            // At a bend a shared ring projects to different widths in the
            // two station frames. Choose a plane normal n in their span with
            // dot(n,a)/dot(n,b) = ra/rb, using the first semiaxis of each section.
            Vec3 a = unit(sub(parent.points.back(), parent.points[parent.points.size()-2]));
            Vec3 b = unit(sub(child.points[1], child.points.front()));
            double d = dot(a,b);
            double ra = parent.radii.back()[0], rb = child.radii.front()[0];
            if (d > 0 && d < std::cos(PI/6) && ra > rb*d && rb > ra*d)
                region.plane = unit(add(scale(a,ra-rb*d), b,rb-ra*d));
        }
        out.push_back(region);
    }
    return out;
}
}  // namespace detail

// Label faces by the part with the least unblended distance, then make every
// part one edge-connected patch and extract the child/parent join loops.
inline void labelSurface(const Plan& plan, const Body& body, PartMesh& s, std::vector<int>* attr = nullptr) {
    const auto joins = detail::joinRegions(plan, body);
    for (const auto& j : joins)
        if (j.plane != Vec3{})
            detail::cutField(s, [&](const Vec3& p) { return dot(sub(p, j.center), j.plane); },
                             [&](const Vec3& p) { return norm(sub(p, j.center)) < j.reach; }, attr);
    Mesh m{s.positions, s.faces, {}};
    auto nb = detail::faceNeighbours(m);
    size_t nf = s.faces.size();
    s.faceParts.assign(nf, -1);
    parallelFor(nf, [&](size_t f) {
        auto t = s.faces[f];
        Vec3 c = scale(add(add(s.positions[t[0]], s.positions[t[1]]), s.positions[t[2]]), 1./3);
        s.faceParts[f] = body.probe(c).owner;
    });
    // Faces of a join region take the side of the cut field (fixed below).
    std::vector<char> fixed(nf, 0);
    for (const auto& j : joins)
        parallelFor(nf, [&](size_t f) {
            int p = s.faceParts[f];
            if (p != j.child && p != j.parent) return;
            auto t = s.faces[f];
            Vec3 c = scale(add(add(s.positions[t[0]], s.positions[t[1]]), s.positions[t[2]]), 1./3);
            if (norm(sub(c, j.center)) >= j.reach) return;
            double dc = body.partDistance(j.child, c), dp = body.partDistance(j.parent, c);
            if (std::min(dc, dp) > .5*j.reach) return;  // the face belongs to a third part's surface
            bool child = j.plane == Vec3{} ? dc < dp : dot(sub(c, j.center), j.plane) > 0;
            s.faceParts[f] = child ? j.child : j.parent;
            fixed[f] = 1;
        }, 1024);
    int parts = (int)plan.parts.size();
    auto allowed = [&](int a, int b) {
        if (a == b) return true;
        return plan.parts[a].parent == b || plan.parts[b].parent == a ||
               (plan.parts[a].parent < 0 && plan.parts[b].parent < 0);
    };
    // Repeat: keep the largest component of each part; give stray components and
    // faces on forbidden borders to the neighbouring label they touch most.
    for (int round = 0; round < 8; ++round) {
        std::vector<int> comp(nf, -1);
        std::vector<int> size;
        std::vector<int> compPart;
        for (size_t f = 0; f < nf; ++f) {
            if (comp[f] >= 0) continue;
            int id = (int)size.size();
            size.push_back(0);
            compPart.push_back(s.faceParts[f]);
            std::vector<int> stack{(int)f};
            comp[f] = id;
            while (!stack.empty()) {
                int g = stack.back();
                stack.pop_back();
                ++size[id];
                for (int h : nb[g])
                    if (h >= 0 && comp[h] < 0 && s.faceParts[h] == s.faceParts[g]) comp[h] = id, stack.push_back(h);
            }
        }
        std::vector<int> best(parts, -1);
        for (int c = 0; c < (int)size.size(); ++c) {
            int p = compPart[c];
            if (p >= 0 && (best[p] < 0 || size[c] > size[best[p]])) best[p] = c;
        }
        int changed = 0;
        std::vector<int> next = s.faceParts;
        for (size_t f = 0; f < nf; ++f) {
            int p = s.faceParts[f];
            bool stray = p < 0 || best[p] != comp[f];
            bool forbidden = false;
            for (int h : nb[f])
                if (h >= 0 && !allowed(p, s.faceParts[h])) forbidden = true;
            if (!stray && !forbidden) continue;
            // Siblings that touch (shared roots, crossing fins): the parent takes
            // the border strip, so each child keeps one loop to its parent.
            if (forbidden && !stray && p >= 0 && plan.parts[p].parent >= 0) {
                next[f] = plan.parts[p].parent;
                ++changed;
                continue;
            }
            // Prefer the parent of p, then the most frequent allowed neighbour.
            std::map<int, int> votes;
            for (int h : nb[f]) votes[s.faceParts[h]]++;
            int pick = -1, score = -1;
            for (auto [q, n] : votes) {
                if (q == p) continue;
                int sc = n + (p >= 0 && plan.parts[p].parent == q ? 4 : 0);
                if (sc > score) score = sc, pick = q;
            }
            if (pick >= 0 && pick != p) {
                next[f] = pick;
                ++changed;
            }
        }
        s.faceParts.swap(next);
        if (!changed) break;
    }
    // Straighten child/parent borders: a face whose neighbours mostly carry one
    // other allowed label takes it (removes teeth that fold join loops).
    for (int round = 0; round < 6; ++round) {
        int changed = 0;
        std::vector<int> next = s.faceParts;
        for (size_t f = 0; f < nf; ++f) {
            int p = s.faceParts[f];
            int a = s.faceParts[nb[f][0]], b = s.faceParts[nb[f][1]], c = s.faceParts[nb[f][2]];
            int q = a == b || a == c ? a : b == c ? b : -1;
            if (fixed[f] || q < 0 || q == p || !allowed(p, q)) continue;
            bool ok = true;
            for (int h : nb[f])
                if (!allowed(q, s.faceParts[h])) ok = false;
            if (ok) next[f] = q, ++changed;
        }
        s.faceParts.swap(next);
        if (!changed) break;
    }
    // PartJoin loops: border edges between a child and its parent, chained in order.
    s.joins.clear();
    std::vector<char> present(parts, 0);
    for (int p : s.faceParts)
        if (p >= 0) present[p] = 1;
    for (int c = 0; c < parts; ++c) {
        if (!present[c]) {
            s.issues.push_back("part " + plan.parts[c].id + " has no patch");
            continue;
        }
        int parent = plan.parts[c].parent;
        if (parent < 0) continue;
        std::unordered_map<int, int> nextVertex;  // directed along the child's boundary
        int edges = 0;
        for (size_t f = 0; f < nf; ++f) {
            if (s.faceParts[f] != c) continue;
            for (int k = 0; k < 3; ++k) {
                int h = nb[f][k];
                if (h < 0 || s.faceParts[h] == c) continue;
                if (s.faceParts[h] != parent) continue;
                int a = s.faces[f][k], b = s.faces[f][(k+1)%3];
                if (nextVertex.count(a)) s.issues.push_back("join " + plan.parts[c].id + " pinched");
                nextVertex[a] = b;
                ++edges;
            }
        }
        if (!edges) {
            s.issues.push_back("join " + plan.parts[c].id + " missing");
            continue;
        }
        PartJoin j{c, parent, {}};
        int start = nextVertex.begin()->first, v = start;
        do {
            j.loop.push_back(v);
            auto it = nextVertex.find(v);
            if (it == nextVertex.end()) break;
            v = it->second;
        } while (v != start && (int)j.loop.size() <= edges);
        if ((int)j.loop.size() != edges) s.issues.push_back("join " + plan.parts[c].id + " is not one loop");
        s.joins.push_back(std::move(j));
    }
    for (size_t f = 0; f < nf; ++f)
        for (int h : nb[f])
            if (h >= 0 && !allowed(s.faceParts[f], s.faceParts[h])) {
                s.issues.push_back("forbidden border " + plan.parts[s.faceParts[f]].id + "/" + plan.parts[s.faceParts[h]].id);
                f = nf;
                break;
            }
    // Keep plant sheet construction unchanged. Reuse the adjacency
    // scratch mesh as a candidate, so a failed solve leaves the input intact.
    if (!plan.parts.empty() && !plan.parts.front().plant && s.issues.empty())
        detail::smoothCreases(plan, s, m.positions, nb);
}

// Shared tail of every mesher (contoured, swept sheets): cut join borders,
// repair folds, label faces and extract join loops.
// `attr` (optional) is a per-face value carried through the cuts.
inline void finishSurface(const Plan& plan, const Body& body, PartMesh& s, std::vector<int>* attr = nullptr) {
    for (auto& j : detail::joinRegions(plan, body)) {
        if (j.plane != Vec3{}) continue;  // cut in labelSurface with the projected join plane
        detail::cutField(s, [&](const Vec3& q) { return body.partDistance(j.child, q) - body.partDistance(j.parent, q); },
                         [&](const Vec3& q) { return norm(sub(q, j.center)) < j.reach; }, attr);
    }
    morphTime("finish: join cuts");
    for (int pass = 0; pass < 3; ++pass) {
        int flips = detail::untangle(body, s.positions, s.faces);
        morphTime("finish: untangle", flips);
        int moves = detail::repairFolds(body, s.positions, s.faces);
        morphTime("finish: repair folds", moves);
        if (!flips && !moves) break;
    }
    labelSurface(plan, body, s, attr);
}

inline PartMesh meshBody(const Plan& plan, const Body& body, const PartMeshOptions& opt = {}) {
    Mesher mesher(body, opt.mesh);
    Mesh mesh = mesher.run();
    PartMesh s;
    auto topo = checkTopology(mesh);
    if (topo.text().find("nonmanifold=0") != std::string::npos && topo.text().find("open=0") != std::string::npos) {
        Remesher rm(body, mesh, opt.remesh);
        rm.stages = opt.remeshStages;
        if (rm.validate().empty()) mesh = rm.run();
        else s.issues.push_back("contouring left defects: " + rm.validate() + "; not remeshed");
    } else s.issues.push_back("contouring left defects: " + topo.text() + "; not remeshed");
    s.positions = std::move(mesh.positions);
    s.faces = std::move(mesh.faces);
    finishSurface(plan, body, s);
    return s;
}

inline PartMesh meshPlan(const Plan& plan, const PartMeshOptions& opt = {}) {
    Body body(plan, opt.sdf);
    return meshBody(plan, body, opt);
}

} // namespace aiverse::genesis::morph
