#pragma once
// Curvature-adaptive isotropic remeshing on the implicit body
// (split / collapse / flip / tangential relaxation with projection).
#include "MorphTopology.h"
#include <chrono>

namespace aiverse::genesis::morph {

struct RemeshOptions {
    double alpha = .6;       // target edge length times the local radius of curvature
    double gradation = .3;   // max growth of the target per unit distance
    int iterations = 6;
    // Triangle budget: when the curvature targets would give more faces than this,
    // every target grows by the same factor. This is a soft target, not a
    // hard bound on the final export. 0 disables budget scaling.
    static constexpr double defaultBudget = 105000;
    double budget = std::getenv("MORPH_BUDGET") ? std::atof(std::getenv("MORPH_BUDGET")) : defaultBudget;

    double bodyBudget(const Plan& plan) const {
        // Axial animals without appendages have the smaller Q1 serpent budget.
        // Leave game, explicit overrides and plans with other organs alone.
        if (budget != defaultBudget || std::getenv("MORPH_BUDGET") ||
            plan.parts.empty() || plan.parts.front().role != "body") return budget;
        for (const Part& part : plan.parts) {
            const auto& role = part.role;
            if (part.plant || (role != "body" && role != "neck" && role != "head" &&
                               role != "tail" && role != "sensor")) return budget;
        }
        return 80000;
    }
};

class Remesher {
public:
    Remesher(const Body& body, Mesh m, RemeshOptions opt = {}) : body(body), opt(opt) {
        this->opt.budget = opt.bodyBudget(body.plan);
        pos = std::move(m.positions);
        int nf = (int)m.faces.size();
        to.resize(3*nf);
        twin.assign(3*nf, -1);
        faceAlive.assign(nf, 1);
        out.assign(pos.size(), -1);
        vertAlive.assign(pos.size(), 1);
        // Twins by sorting undirected edge keys (a closed manifold pairs every edge once).
        std::vector<std::pair<std::uint64_t, int>> half(3*(size_t)nf);
        for (int f = 0; f < nf; ++f) {
            for (int k = 0; k < 3; ++k) {
                int a = m.faces[f][k], b = m.faces[f][(k+1)%3];
                to[3*f + k] = b;
                out[a] = 3*f + k;
                half[3*f + k] = {edgeKey(std::min(a, b), std::max(a, b)), 3*f + k};
            }
        }
        std::sort(half.begin(), half.end());
        for (size_t i = 0; i < half.size();) {
            size_t j = i;
            while (j < half.size() && half[j].first == half[i].first) ++j;
            require(j - i == 2, "remesh requires a closed manifold");
            int h0 = half[i].second, h1 = half[i + 1].second;
            require(to[h0] != to[h1], "remesh requires a closed manifold");
            twin[h0] = h1;
            twin[h1] = h0;
            i = j;
        }
        for (size_t v = 0; v < pos.size(); ++v)
            if (out[v] < 0) vertAlive[v] = 0;
        target.assign(pos.size(), 0);
    }

    Mesh run() {
        auto t0 = std::chrono::steady_clock::now();
        auto log = [&](const char* stage) {
            morphTime(stage);
            if (!verbose) return;
            int faces = 0;
            for (char f : faceAlive) faces += f;
            double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
            std::fprintf(stderr, "  remesh %-8s faces %d  %.0f ms folds %d\n", stage, faces, ms, countFolds());
        };
        if (checkEach) {
            std::string e = validate();
            if (!e.empty()) { std::fprintf(stderr, "remesh input broken: %s\n", e.c_str()); std::abort(); }
        }
        for (int it = 0; it < opt.iterations; ++it) {
            computeTargets();
            if (verbose) {
                std::vector<double> t;
                for (size_t v = 0; v < target.size(); ++v)
                    if (vertAlive[v]) t.push_back(target[v]);
                std::sort(t.begin(), t.end());
                double expect = 0, area = 0;
                for (size_t f = 0; f < faceAlive.size(); ++f)
                    if (faceAlive[f]) {
                        int a = to[3*f + 2], b = to[3*f], c = to[3*f + 1];
                        double A = .5*norm(faceNormal(a, b, c));
                        double L = (target[a] + target[b] + target[c])/3;
                        area += A;
                        expect += A/(.433*L*L);
                    }
                std::fprintf(stderr, "  targets min %g p10 %g p50 %g max %g area %g expected faces %.0f\n", t[0], t[t.size()/10],
                             t[t.size()/2], t.back(), area, expect);
            }
            log("targets");
            if (stages & 1) splitLong();
            log("split");
            if (verbose) {
                std::map<Vec3, int> seenPos;
                int dups = 0;
                for (size_t v = 0; v < pos.size(); ++v)
                    if (vertAlive[v] && !seenPos.emplace(pos[v], (int)v).second) ++dups;
                double maxRatio = 0;
                for (size_t f = 0; f < faceAlive.size(); ++f)
                    if (faceAlive[f])
                        for (int k = 0; k < 3; ++k) maxRatio = std::max(maxRatio, edgeLength(3*(int)f + k)/edgeTarget(3*(int)f + k));
                std::fprintf(stderr, "  after split dups %d max len/target %g\n", dups, maxRatio);
            }
            if (stages & 2) collapseShort();
            log("collapse");
            if (stages & 4) flipValence();
            log("flip");
            if (stages & 8) relax(it + 1 == opt.iterations ? 3 : 1);
            log("relax");
            // Collapses only: faces never grow back, so a target can only coarsen later.
            // After the second iteration the count is within ~10 % of the final one;
            // if it is over the budget, the next targets grow by the measured ratio.
            if (opt.budget > 0 && lastExpect > 0 && it >= 1) {
                double faces = 0;
                for (char f : faceAlive) faces += f;
                if (faces > opt.budget) faceRatio = std::max(faceRatio, faces/lastExpect);
            }
        }
        if (stages & 16) flipDihedral();
        if (stages & 8) relax(2);
        return compact();
    }

    // Vertices kept where they are (no collapse, relaxation or flip touching them):
    // sheet cut loops and their temporary caps (SheetMesher cuts before the remesh).
    std::vector<char> frozen;
    mutable std::vector<int> remap;  // input vertex -> output vertex (-1: collapsed), after run()
    bool isFrozen(int v) const { return v < (int)frozen.size() && frozen[v]; }
    double alphaScale = 1;
    double faceRatio = .8, lastExpect = 0;  // remeshed faces / expected faces (estimate, then measured)
    bool verbose = std::getenv("MORPH_REMESH_LOG") != nullptr;
    bool checkEach = std::getenv("MORPH_CHECK") != nullptr;
    int stages = 30;  // split (1) is unstable on graded DC input; see docs/morph-runtime.md

private:
    const Body& body;
    RemeshOptions opt;
    std::vector<Vec3> pos;
    std::vector<int> to, twin, out;
    std::vector<char> faceAlive, vertAlive;
    std::vector<double> target;

    static int next(int h) { return h % 3 == 2 ? h - 2 : h + 1; }
    static int prev(int h) { return h % 3 == 0 ? h + 2 : h - 1; }
    int from(int h) const { return to[prev(h)]; }
    void link(int a, int b) {
        twin[a] = b;
        twin[b] = a;
    }
    void setFace(int f, int x, int y, int z) {
        to[3*f] = y;
        to[3*f + 1] = z;
        to[3*f + 2] = x;
    }
    int newFace() {
        faceAlive.push_back(1);
        to.resize(to.size() + 3);
        twin.resize(twin.size() + 3, -1);
        return (int)faceAlive.size() - 1;
    }
    template <class F>
    void ring(int v, F&& f) const {  // outgoing halfedges of v
        int start = out[v], h = start;
        int guard = 0;
        do {
            f(h);
            h = twin[prev(h)];
        } while (h != start && ++guard < 1000);
    }
    int valence(int v) const {
        int n = 0;
        ring(v, [&](int) { ++n; });
        return n;
    }
    double edgeLength(int h) const { return norm(sub(pos[to[h]], pos[from(h)])); }
    double edgeTarget(int h) const { return std::min(target[to[h]], target[from(h)]); }
    // Faces with a corner whose angle-weighted vertex normal faces away (UV export test).
    int countFolds() const {
        std::vector<Vec3> vn(pos.size(), Vec3{0, 0, 0});
        for (size_t f = 0; f < faceAlive.size(); ++f) {
            if (!faceAlive[f]) continue;
            int t[3] = {to[3*f + 2], to[3*f], to[3*f + 1]};
            Vec3 n = faceNormal(t[0], t[1], t[2]);
            double A = norm(n);
            if (!(A > 0)) continue;
            for (int k = 0; k < 3; ++k) {
                Vec3 e1 = sub(pos[t[(k+1)%3]], pos[t[k]]), e2 = sub(pos[t[(k+2)%3]], pos[t[k]]);
                vn[t[k]] = add(vn[t[k]], scale(n, std::atan2(A, dot(e1, e2))/A));
            }
        }
        int bad = 0;
        for (size_t f = 0; f < faceAlive.size(); ++f) {
            if (!faceAlive[f]) continue;
            int t[3] = {to[3*f + 2], to[3*f], to[3*f + 1]};
            Vec3 n = faceNormal(t[0], t[1], t[2]);
            for (int k = 0; k < 3; ++k) if (dot(vn[t[k]], n) <= 0) { ++bad; break; }
        }
        return bad;
    }
    Vec3 faceNormal(int a, int b, int c) const {
        return cross(sub(pos[b], pos[a]), sub(pos[c], pos[a]));
    }

    Vec3 normalAt(const Vec3& p, double h) const {
        Vec3 g = body.gradient(p, h);
        double n = norm(g);
        return n > 0 ? scale(g, 1/n) : Vec3{0, 0, 1};
    }
    double curvature(const Vec3& p, double h) const {
        Vec3 n = normalAt(p, h*.25);
        Vec3 a = std::fabs(n[0]) < .9 ? Vec3{1, 0, 0} : Vec3{0, 1, 0};
        Vec3 t1 = unit(add(a, n, -dot(a, n)));
        Vec3 t2 = cross(n, t1);
        Vec3 d1 = scale(sub(normalAt(add(p, t1, h), h*.25), normalAt(add(p, t1, -h), h*.25)), 1/(2*h));
        Vec3 d2 = scale(sub(normalAt(add(p, t2, h), h*.25), normalAt(add(p, t2, -h), h*.25)), 1/(2*h));
        double s11 = dot(d1, t1), s22 = dot(d2, t2), s12 = .5*(dot(d1, t2) + dot(d2, t1));
        double mean = .5*(s11 + s22), diff = std::sqrt(.25*(s11 - s22)*(s11 - s22) + s12*s12);
        return std::max(std::fabs(mean + diff), std::fabs(mean - diff));
    }
    // Damped Newton projection, bounded by `size`; keeps p when it does not converge.
    Vec3 project(Vec3 start, double size) const {
        Vec3 p = start;
        for (int it = 0; it < 8; ++it) {
            double d = body(p);
            if (std::fabs(d) < size*1e-5) return p;
            Vec3 g = body.gradient(p, std::max(size*.01, 1e-10));
            double g2 = dot(g, g);
            if (g2 < 1e-6) return start;
            Vec3 step = scale(g, -d/g2);
            double s = norm(step);
            if (s > .15*size) step = scale(step, .15*size/s);
            p = add(p, step);
            if (norm(sub(p, start)) > .3*size) return start;
        }
        return std::fabs(body(p)) < std::fabs(body(start)) ? p : start;
    }

    void computeTargets() {
        target.resize(pos.size());
        std::vector<double> local(pos.size(), INFINITY);
        for (size_t f = 0; f < faceAlive.size(); ++f) {
            if (!faceAlive[f]) continue;
            for (int k = 0; k < 3; ++k) {
                int h = 3*(int)f + k;
                double l = edgeLength(h);
                local[to[h]] = std::min(local[to[h]], l);
            }
        }
        parallelFor(pos.size(), [&](size_t v) {
            if (!vertAlive[v]) return;
            auto p = body.probe(pos[v]);
            target[v] = opt.alpha*alphaScale*std::max(p.local, 1e-9);
        });
        // Gradation: neighbouring targets differ by at most gradation * distance.
        auto grade = [&] {
            for (int pass = 0; pass < 6; ++pass) {
                for (size_t f = 0; f < faceAlive.size(); ++f) {
                    if (!faceAlive[f]) continue;
                    for (int k = 0; k < 3; ++k) {
                        int h = 3*(int)f + k;
                        int a = from(h), b = to[h];
                        double l = edgeLength(h)*opt.gradation;
                        target[b] = std::min(target[b], target[a] + l);
                        target[a] = std::min(target[a], target[b] + l);
                    }
                }
            }
        };
        // Budget: expected equilateral faces over the current surface, counted after
        // the gradation (which shrinks targets next to small features); the curvature
        // targets grow until the graded ones fit.
        auto expected = [&] {
            double expect = 0;
            for (size_t f = 0; f < faceAlive.size(); ++f)
                if (faceAlive[f]) {
                    int a = to[3*f + 2], b = to[3*f], c = to[3*f + 1];
                    double A = .5*norm(faceNormal(a, b, c));
                    double L = (target[a] + target[b] + target[c])/3;
                    expect += A/(.433*L*L);
                }
            return expect;
        };
        std::vector<double> raw = target;
        grade();
        if (opt.budget > 0) {
            double k = 1;
            for (int it = 0; it < 4; ++it) {
                // The remesher lands off the estimate: .7-.8 of it on most bodies (the
                // collapses run to .8 of the target), more where the gradation holds
                // small cells (bird feathers); see faceRatio.
                double expect = expected()*faceRatio;
                if (expect <= opt.budget) break;
                k *= std::sqrt(expect/opt.budget)*1.02;
                for (size_t v = 0; v < target.size(); ++v) target[v] = raw[v]*k;
                grade();
            }
            lastExpect = expected();
        }
    }

    void splitLong() {
        for (int round = 0; round < 6; ++round) {
            int count = 0;
            size_t nf = faceAlive.size();
            for (size_t f = 0; f < nf; ++f) {
                for (int k = 0; k < 3; ++k) {
                    if (!faceAlive[f]) break;
                    int h = 3*(int)f + k;
                    int t = twin[h];
                    if (t < h) continue;  // each edge once
                    if (edgeLength(h) > 4./3*edgeTarget(h)) {
                        split(h);
                        ++count;
                    }
                }
            }
            if (verbose) {
                int badTwin = 0, badTo = 0;
                for (size_t f = 0; f < faceAlive.size(); ++f)
                    if (faceAlive[f])
                        for (int k = 0; k < 3; ++k) {
                            int h = 3*(int)f + k, t = twin[h];
                            if (t < 0 || twin[t] != h || !faceAlive[t/3]) ++badTwin;
                            else if (to[t] != from(h) || to[h] != from(t)) ++badTo;
                        }
                std::fprintf(stderr, "    split round %d: %d  badTwin %d badTo %d\n", round, count, badTwin, badTo);
            }
            if (!count) break;
        }
    }
    long statHit = 0, statMiss = 0;
    void split(int h) {
        int t = twin[h];
        int a = from(h), b = to[h], c = to[next(h)], d = to[next(t)];
        int f0 = h/3, f1 = t/3;
        int t_bc = twin[next(h)], t_ca = twin[prev(h)], t_ad = twin[next(t)], t_db = twin[prev(t)];
        Vec3 mid = scale(add(pos[a], pos[b]), .5);
        double size = edgeLength(h);
        int m = (int)pos.size();
        pos.push_back(project(mid, size));
        out.push_back(-1);
        vertAlive.push_back(1);
        target.push_back(.5*(target[a] + target[b]));
        int fA = newFace(), fB = newFace();
        setFace(f0, a, m, c);
        setFace(fA, m, b, c);
        setFace(f1, b, m, d);
        setFace(fB, m, a, d);
        link(3*f0, 3*fB);
        link(3*f0 + 1, 3*fA + 2);
        link(3*f0 + 2, t_ca);
        link(3*fA, 3*f1);
        link(3*fA + 1, t_bc);
        link(3*f1 + 1, 3*fB + 2);
        link(3*f1 + 2, t_db);
        link(3*fB + 1, t_ad);
        out[a] = 3*f0;
        out[m] = 3*f0 + 1;
        out[c] = 3*f0 + 2;
        out[b] = 3*fA + 1;
        out[d] = 3*f1 + 2;
    }

    bool collapseOk(int h, const Vec3& p) const {
        int t = twin[h];
        int a = from(h), b = to[h], c = to[next(h)], d = to[next(t)];
        if (c == d || isFrozen(a) || isFrozen(b)) return false;
        // Link condition: common neighbours of a and b are exactly c and d.
        std::vector<int> na, nb;
        ring(a, [&](int e) { na.push_back(to[e]); });
        ring(b, [&](int e) { nb.push_back(to[e]); });
        int common = 0;
        for (int x : na)
            if (std::find(nb.begin(), nb.end(), x) != nb.end()) {
                if (x != c && x != d) return false;
                ++common;
            }
        if (common != 2) return false;
        if (valence(c) <= 3 || valence(d) <= 3 || valence(a) <= 3 || valence(b) <= 3) return false;
        if (na.size() + nb.size() - 4 > 12 || na.size() + nb.size() - 4 < 3) return false;
        // No flipped, sliver or overlong faces after moving a and b to p.
        double limit = 4./3*std::min(target[a], target[b]);
        bool ok = true;
        for (int v : {a, b}) {
            ring(v, [&](int e) {
                if (!ok) return;
                int f = e/3;
                if (f == h/3 || f == t/3) return;
                int x = to[e], y = to[next(e)];
                Vec3 before = faceNormal(v, x, y);
                Vec3 q[3] = {p, pos[x], pos[y]};
                Vec3 after = cross(sub(q[1], q[0]), sub(q[2], q[0]));
                double na = norm(after), nb = norm(before);
                if (na <= 0 || nb <= 0 || dot(after, before) < .7*na*nb) ok = false;
                if (norm(sub(pos[x], p)) > limit) ok = false;
                // Shape: reject needles.
                double e0 = norm(sub(q[1], q[0])), e1 = norm(sub(q[2], q[1])), e2 = norm(sub(q[0], q[2]));
                double longest = std::max({e0, e1, e2});
                if (na < .1*longest*longest) ok = false;
            });
        }
        return ok;
    }
    void collapse(int h, const Vec3& p) {
        int t = twin[h];
        int a = from(h), b = to[h], c = to[next(h)], d = to[next(t)];
        int f0 = h/3, f1 = t/3;
        int t1 = twin[next(h)], t2 = twin[prev(h)];
        int s1 = twin[next(t)], s2 = twin[prev(t)];
        std::vector<int> incoming;
        ring(a, [&](int e) { incoming.push_back(prev(e)); });
        for (int e : incoming) to[e] = b;
        link(t1, t2);
        link(s1, s2);
        faceAlive[f0] = faceAlive[f1] = 0;
        vertAlive[a] = 0;
        out[c] = t1;
        out[d] = s1;
        out[b] = s2;
        pos[b] = p;
        target[b] = std::min(target[a], target[b]);
    }
public:
    // Debug: halfedge invariants (alive faces only). Returns the first problem or "".
    std::string validate() const {
        for (size_t f = 0; f < faceAlive.size(); ++f) {
            if (!faceAlive[f]) continue;
            for (int k = 0; k < 3; ++k) {
                int h = 3*(int)f + k, t = twin[h];
                if (t < 0 || t >= (int)twin.size()) return "bad twin at " + std::to_string(h);
                if (!faceAlive[t/3]) return "twin in dead face at " + std::to_string(h);
                if (twin[t] != h) return "twin not symmetric at " + std::to_string(h);
                if (to[t] != from(h) || from(t) != to[h]) return "twin endpoints at " + std::to_string(h);
                if (!vertAlive[to[h]]) return "dead vertex at " + std::to_string(h);
            }
        }
        for (size_t v = 0; v < pos.size(); ++v) {
            if (!vertAlive[v]) continue;
            int o = out[v];
            if (o < 0 || !faceAlive[o/3] || from(o) != (int)v) return "bad out at vertex " + std::to_string(v);
        }
        return "";
    }
private:
    // Collapses in waves of edges whose closed vertex 1-rings are disjoint: their
    // checks and surface projections read and write nothing another edge of the wave
    // touches, so they run in parallel; collapses then apply in scan order. The
    // result does not depend on the thread count. Each short edge is tried once a
    // round, as in the serial scan (MORPH_SERIAL_COLLAPSE=1, the older order).
    void collapseShort() {
        if (serialCollapse) return collapseSerial();
        std::vector<int> claim(pos.size(), -1);
        std::vector<char> tried(to.size(), 0);
        int wave = 0;
        for (int round = 0; round < 4; ++round) {
            std::fill(tried.begin(), tried.end(), 0);
            std::vector<int> pending;
            for (size_t f = 0; f < faceAlive.size(); ++f)
                if (faceAlive[f])
                    for (int k = 0; k < 3; ++k) {
                        int h = 3*(int)f + k;
                        if (edgeLength(h) < .8*edgeTarget(h)) pending.push_back(h);
                    }
            int count = 0;
            while (!pending.empty()) {
                std::vector<int> picked, later;
                for (int h : pending) {
                    if (!faceAlive[h/3] || tried[h]) continue;
                    if (edgeLength(h) >= .8*edgeTarget(h)) continue;
                    int a = from(h), b = to[h];
                    bool free = claim[a] != wave && claim[b] != wave;
                    if (free) ring(a, [&](int e) { free = free && claim[to[e]] != wave; });
                    if (free) ring(b, [&](int e) { free = free && claim[to[e]] != wave; });
                    if (!free) {
                        later.push_back(h);
                        continue;
                    }
                    claim[a] = claim[b] = wave;
                    ring(a, [&](int e) { claim[to[e]] = wave; });
                    ring(b, [&](int e) { claim[to[e]] = wave; });
                    picked.push_back(h);
                }
                ++wave;
                std::vector<Vec3> at(picked.size());
                std::vector<char> ok(picked.size(), 0);
                parallelFor(picked.size(), [&](size_t i) {
                    int h = picked[i];
                    Vec3 p = scale(add(pos[from(h)], pos[to[h]]), .5);
                    if (!collapseOk(h, p)) return;
                    ok[i] = 1;
                    at[i] = project(p, edgeLength(h));
                }, 16);
                for (size_t i = 0; i < picked.size(); ++i) {
                    int h = picked[i];
                    tried[h] = tried[twin[h]] = 1;
                    if (!ok[i]) continue;
                    collapse(h, at[i]);
                    ++count;
                    if (checkEach) {
                        std::string e = validate();
                        if (!e.empty()) { std::fprintf(stderr, "collapse broke mesh: %s (edge %d)\n", e.c_str(), h); std::abort(); }
                    }
                }
                pending.swap(later);
            }
            if (!count) break;
        }
    }
    bool serialCollapse = std::getenv("MORPH_SERIAL_COLLAPSE") != nullptr;

    void collapseSerial() {
        for (int round = 0; round < 4; ++round) {
            int count = 0;
            // Speculative projections of the short edges' midpoints, in parallel. A
            // projection depends only on the two end positions, so it is reused
            // when both ends are still where they were (else computed again).
            struct Guess {
                Vec3 a, b, p;
            };
            std::vector<int> slot(to.size(), -1);
            std::vector<int> shortEdges;
            for (size_t f = 0; f < faceAlive.size(); ++f)
                if (faceAlive[f])
                    for (int k = 0; k < 3; ++k) {
                        int h = 3*(int)f + k;
                        if (edgeLength(h) < .8*edgeTarget(h)) slot[h] = (int)shortEdges.size(), shortEdges.push_back(h);
                    }
            std::vector<Guess> guess(shortEdges.size());
            parallelFor(shortEdges.size(), [&](size_t i) {
                int h = shortEdges[i];
                Guess& g = guess[i];
                g.a = pos[from(h)], g.b = pos[to[h]];
                g.p = project(scale(add(g.a, g.b), .5), norm(sub(g.b, g.a)));
            }, 16);
            for (size_t f = 0; f < faceAlive.size(); ++f) {
                for (int k = 0; k < 3; ++k) {
                    if (!faceAlive[f]) break;
                    int h = 3*(int)f + k;
                    if (edgeLength(h) >= .8*edgeTarget(h)) continue;
                    Vec3 p = scale(add(pos[from(h)], pos[to[h]]), .5);
                    if (!collapseOk(h, p)) continue;
                    const Guess* g = slot[h] >= 0 ? &guess[slot[h]] : nullptr;
                    bool hit = g && g->a == pos[from(h)] && g->b == pos[to[h]];
                    statHit += hit, statMiss += !hit;
                    collapse(h, hit ? g->p : project(p, edgeLength(h)));
                    ++count;
                    if (checkEach) {
                        std::string e = validate();
                        if (!e.empty()) { std::fprintf(stderr, "collapse broke mesh: %s (edge %d)\n", e.c_str(), h); std::abort(); }
                    }
                }
            }
            if (!count) break;
        }
        if (std::getenv("MORPH_TIME")) std::fprintf(stderr, "  collapse guesses hit %ld miss %ld\n", statHit, statMiss);
        statHit = statMiss = 0;
    }

    bool hasEdge(int u, int v) const {
        bool found = false;
        ring(u, [&](int e) { found |= to[e] == v; });
        return found;
    }
    bool flipOk(int h) const {
        int t = twin[h];
        int a = from(h), b = to[h], c = to[next(h)], d = to[next(t)];
        if (c == d || hasEdge(c, d)) return false;
        if (isFrozen(a) || isFrozen(b) || isFrozen(c) || isFrozen(d)) return false;
        if (valence(a) <= 3 || valence(b) <= 3) return false;
        Vec3 n0 = faceNormal(d, c, a), n1 = faceNormal(c, d, b);
        Vec3 o0 = faceNormal(a, b, c), o1 = faceNormal(b, a, d);
        Vec3 ref = add(o0, o1);
        return dot(n0, ref) > 0 && dot(n1, ref) > 0 && dot(n0, n1) > .5*norm(n0)*norm(n1);
    }
    void flip(int h) {
        int t = twin[h];
        int a = from(h), b = to[h], c = to[next(h)], d = to[next(t)];
        int f0 = h/3, f1 = t/3;
        int tw1 = twin[next(h)], tw2 = twin[prev(h)], tw3 = twin[next(t)], tw4 = twin[prev(t)];
        setFace(f0, d, c, a);
        setFace(f1, c, d, b);
        link(3*f0, 3*f1);
        link(3*f0 + 1, tw2);
        link(3*f0 + 2, tw3);
        link(3*f1 + 1, tw4);
        link(3*f1 + 2, tw1);
        out[d] = 3*f0;
        out[c] = 3*f0 + 1;
        out[a] = 3*f0 + 2;
        out[b] = 3*f1 + 2;
    }
    void flipValence() {
        for (int round = 0; round < 3; ++round) {
            int count = 0;
            for (size_t f = 0; f < faceAlive.size(); ++f) {
                for (int k = 0; k < 3; ++k) {
                    if (!faceAlive[f]) break;
                    int h = 3*(int)f + k;
                    int t = twin[h];
                    if (t < h) continue;
                    int a = from(h), b = to[h], c = to[next(h)], d = to[next(t)];
                    int va = valence(a), vb = valence(b), vc = valence(c), vd = valence(d);
                    int before = std::abs(va - 6) + std::abs(vb - 6) + std::abs(vc - 6) + std::abs(vd - 6);
                    int after = std::abs(va - 7) + std::abs(vb - 7) + std::abs(vc - 5) + std::abs(vd - 5);
                    if (after >= before || !flipOk(h)) continue;
                    flip(h);
                    ++count;
                }
            }
            if (!count) break;
        }
    }
    // Flip edges whose dihedral angle drops after the flip (keeps the surface smooth).
    void flipDihedral() {
        for (int round = 0; round < 4; ++round) {
            int count = 0;
            for (size_t f = 0; f < faceAlive.size(); ++f) {
                for (int k = 0; k < 3; ++k) {
                    if (!faceAlive[f]) break;
                    int h = 3*(int)f + k;
                    int t = twin[h];
                    if (t < h) continue;
                    int a = from(h), b = to[h], c = to[next(h)], d = to[next(t)];
                    Vec3 o0 = unit(faceNormal(a, b, c)), o1 = unit(faceNormal(b, a, d));
                    if (dot(o0, o1) > std::cos(20*PI/180)) continue;
                    if (!flipOk(h)) continue;
                    Vec3 n0 = unit(faceNormal(d, c, a)), n1 = unit(faceNormal(c, d, b));
                    if (dot(n0, n1) <= dot(o0, o1) + 1e-6) continue;
                    flip(h);
                    ++count;
                }
            }
            if (!count) break;
        }
    }
    void relax(int passes) {
        for (int pass = 0; pass < passes; ++pass) {
            std::vector<Vec3> moved(pos);
            // Jacobi sweep: every vertex reads the old positions only.
            parallelFor(pos.size(), [&](size_t v) {
                if (!vertAlive[v] || isFrozen((int)v)) return;
                Vec3 c{0, 0, 0};
                double w = 0;
                ring((int)v, [&](int e) {
                    c = add(c, pos[to[e]]);
                    w += 1;
                });
                c = scale(c, 1/w);
                Vec3 n = normalAt(pos[v], std::max(target[v]*.05, 1e-10));
                Vec3 delta = sub(c, pos[v]);
                delta = add(delta, n, -dot(delta, n));
                double len = norm(delta);
                double cap = .25*target[v];
                Vec3 move = scale(delta, .5*(len > 2*cap ? 2*cap/len : 1.));
                Vec3 q = project(add(pos[v], move), target[v]);
                // Keep the move only if no incident face turns by more than 30 degrees.
                bool ok = true;
                ring((int)v, [&](int e) {
                    int x = to[e], y = to[next(e)];
                    Vec3 before = faceNormal((int)v, x, y);
                    Vec3 after = cross(sub(pos[x], q), sub(pos[y], q));
                    if (dot(before, after) <= .866*norm(before)*norm(after)) ok = false;
                });
                moved[v] = ok ? q : pos[v];
            });
            pos.swap(moved);
        }
    }

    Mesh compact() const {
        Mesh m;
        remap.assign(pos.size(), -1);
        for (size_t v = 0; v < pos.size(); ++v)
            if (vertAlive[v]) {
                remap[v] = (int)m.positions.size();
                m.positions.push_back(pos[v]);
            }
        for (size_t f = 0; f < faceAlive.size(); ++f)
            if (faceAlive[f]) m.faces.push_back({remap[to[3*f + 2]], remap[to[3*f]], remap[to[3*f + 1]]});
        return m;
    }
};

} // namespace aiverse::genesis::morph
