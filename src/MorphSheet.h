#pragma once
#include <climits>
#include <set>
// Thin organs (wing membranes, leaves, fins, flat tails) as anisotropic swept
// sheets. A sheet part is meshed parametrically wherever it is clear of every
// other part ("free span"); wherever it touches another part (its root on the
// parent, children, overlapping siblings) a stub of it stays in the implicit
// body and is meshed by dual contouring together with the body. Each free span
// is cut out of the DC mesh at a plane through a segment middle and the DC
// boundary loop is zipped to the first swept ring, so the join is the smooth
// blended surface of the implicit body and no crease is created.
//
// Section rings are uniform in the normal angle of the elliptic section, so a
// 9:1 blade gets as many vertices on its rim as needed for the same dihedral
// angle as its flat sides, and edges along the organ stay long.
#include "MorphLabel.h"

namespace aiverse::genesis::morph {

struct SheetOptions {
    double aspect = 2.5;     // a part with a station at least this flat is a sheet
    int ring = 24;           // vertices per section ring (15 degree normal steps)
    double clearance = 1.0;  // other parts stay this many local minor radii (plus the blend) off the sheet
};

struct SheetReport {
    int sheets = 0, spans = 0, swept = 0, dcFaces = 0;
    std::vector<std::string> notes;
    std::vector<int> kinds;  // per face: 0 implicit body, 1 zipper strip, 2 swept ring, 3 tip
};

inline bool isSheet(const Part& part, double aspect) {
    if (part.parent < 0) return false;
    for (const auto& r : part.radii) {
        double minor = std::min(r[0], r[1]), major = std::max(r[0], r[1]);
        if (minor > 0 && major >= aspect*minor) return true;
    }
    return false;
}

struct DihedralStats {
    int edges = 0, above30 = 0;
    double maxDeg = 0;
};

inline DihedralStats dihedral(const Mesh& m) {
    DihedralStats st;
    std::unordered_map<std::uint64_t, int> first;
    auto nrm = [&](int f) {
        auto t = m.faces[f];
        return unit(cross(sub(m.positions[t[1]], m.positions[t[0]]), sub(m.positions[t[2]], m.positions[t[0]])));
    };
    for (int f = 0; f < (int)m.faces.size(); ++f)
        for (int k = 0; k < 3; ++k) {
            int a = m.faces[f][k], b = m.faces[f][(k+1)%3];
            auto key = edgeKey(std::min(a, b), std::max(a, b));
            auto it = first.find(key);
            if (it == first.end()) {
                first[key] = f;
                continue;
            }
            double ang = std::acos(std::clamp(dot(nrm(f), nrm(it->second)), -1., 1.))*180/PI;
            ++st.edges;
            st.above30 += ang > 30;
            st.maxDeg = std::max(st.maxDeg, ang);
        }
    return st;
}

// A sheet cut whose plane does not separate the stub or leaves no single boundary loop (SheetMesher::cutAll;
// meshSheets then contours that part with the body instead).
struct SheetLeak {
    int part;
    std::set<int> parts = {};
};

class SheetMesher {
public:
    std::set<int> skip;  // parts contoured with the body (a cut leaked)
    SheetMesher(const Body& body, PartMeshOptions mesh = {}, SheetOptions opt = {}) : full(body), meshOpt(mesh), opt(opt) {
        require(opt.ring >= 8 && opt.ring % 4 == 0, "sheet ring must be a multiple of 4");
    }

    SheetReport report;
    bool verbose = false;
    bool planOnly = false;  // stop after choosing the spans (diagnostics)
    std::vector<int> kinds;  // per output face: 0 implicit body, 1 zipper strip, 2 swept ring

    Mesh run() {
        const Plan& plan = full.plan;
        // Segments of each part in axial order.
        std::vector<std::vector<int>> bySeg(plan.parts.size());
        for (int i = 0; i < (int)full.segments.size(); ++i) bySeg[full.segments[i].part].push_back(i);
        std::vector<char> keep(full.segments.size(), 1);
        bounds.clear();
        bounds.reserve(full.segments.size());
        for (auto& s : full.segments) bounds.emplace_back(s);
        trim.assign(full.segments.size(), Vec2{0, 1});
        for (int p = 0; p < (int)plan.parts.size(); ++p) {
            if (!isSheet(plan.parts[p], opt.aspect) || bySeg[p].empty() || skip.count(p)) continue;
            if (endRooted(p)) {  // its stub merges into the parent's end dome: no plane separates it
                skip.insert(p);
                continue;
            }
            ++report.sheets;
            planSpans(p, bySeg[p], keep);
        }
        if (planOnly) return {};
        Body stub(full, keep, trim);
        if (std::getenv("MORPH_STUB"))
            for (auto& g : stub.segments)
                if (isSheet(plan.parts[g.part], opt.aspect))
                    std::fprintf(stderr, "  stub %s len %.5f r0 %.5f %.5f r1 %.5f %.5f caps %.5f %.5f\n", plan.parts[g.part].id.c_str(),
                                 g.length, g.r0[0], g.r0[1], g.r1[0], g.r1[1], g.cap0, g.cap1);
        morphTime("sheet: stub body");
        Mesh mesh = Mesher(stub, meshOpt.mesh).run();  // release octree before topology
        morphTime("sheet: contoured");
        std::vector<int> bad;
        auto dcTopo = checkTopology(mesh, &bad);
        if (!dcTopo.ok()) report.notes.push_back("contoured body not a closed manifold (" + dcTopo.text() + "), remesh skipped");
        if (meshOpt.cutBeforeRemesh && meshOpt.remeshStages && dcTopo.ok() && !spans.empty()) {
            // Cut on the contoured mesh (a budget-coarsened stub leaks the cut), close
            // each loop with a temporary fan, remesh with loops and fans frozen, drop the fans.
            pos = std::move(mesh.positions);
            faces = std::move(mesh.faces);
            owners.assign(faces.size(), -1);
            cutAll();
            compactFaces();
            morphTime("sheet: cut");
            std::set<std::pair<int, int>> directed;
            for (const auto& t : faces)
                for (int k = 0; k < 3; ++k) directed.insert({t[k], t[(k+1)%3]});
            std::vector<char> frozen(pos.size(), 0);
            size_t firstCap = pos.size();
            for (auto& span : spans)
                for (auto* c : {span.start ? &*span.start : nullptr, span.end ? &*span.end : nullptr}) {
                    if (!c) continue;
                    Vec3 centre{0, 0, 0};
                    for (int v : c->loop) centre = add(centre, pos[v]), frozen[v] = 1;
                    int cap = (int)pos.size();
                    pos.push_back(scale(centre, 1./c->loop.size()));
                    frozen.push_back(1);
                    for (size_t i = 0; i < c->loop.size(); ++i) {
                        int u = c->loop[i], v = c->loop[(i + 1) % c->loop.size()];
                        faces.push_back(directed.count({u, v}) ? std::array<int, 3>{v, u, cap} : std::array<int, 3>{u, v, cap});
                    }
                }
            RemeshOptions ro = meshOpt.remesh;
            if (ro.budget > 0) {
                double swept = 0;
                for (auto& span : spans) swept += 2.*opt.ring*(span.rings.size() + (span.tip ? opt.ring/4 : 0));
                ro.budget = std::max(.5*ro.budget, ro.budget - swept);
            }
            Remesher rm(stub, Mesh{std::move(pos), std::move(faces), {}}, ro);
            rm.stages = meshOpt.remeshStages;
            rm.frozen = std::move(frozen);
            Mesh m = rm.run();
            morphTime("sheet: remeshed");
            for (auto& span : spans)
                for (auto* c : {span.start ? &*span.start : nullptr, span.end ? &*span.end : nullptr})
                    if (c)
                        for (int& v : c->loop) {
                            v = rm.remap[v];
                            require(v >= 0, "sheet cut: a loop vertex was collapsed");
                        }
            std::vector<char> isCap(m.positions.size(), 0);
            for (size_t v = firstCap; v < rm.remap.size(); ++v)
                if (rm.remap[v] >= 0) isCap[rm.remap[v]] = 1;
            pos = std::move(m.positions);
            faces.clear();
            for (const auto& t : m.faces)
                if (!isCap[t[0]] && !isCap[t[1]] && !isCap[t[2]]) faces.push_back(t);
            owners.assign(faces.size(), -1);
            compactFaces();
            report.dcFaces = (int)faces.size();
            return finish();
        }
        if (meshOpt.remeshStages && dcTopo.ok()) {
            // The triangle budget covers the swept spans too (ring x rings x 2 each).
            RemeshOptions ro = meshOpt.remesh;
            if (ro.budget > 0) {
                double swept = 0;
                for (auto& span : spans) swept += 2.*opt.ring*(span.rings.size() + (span.tip ? opt.ring/4 : 0));
                ro.budget = std::max(.5*ro.budget, ro.budget - swept);
            }
            Remesher rm(stub, mesh, ro);
            rm.stages = meshOpt.remeshStages;
            mesh = rm.run();
        }
        morphTime("sheet: remeshed");
        report.dcFaces = (int)mesh.faces.size();
        if (verbose) std::fprintf(stderr, "  dc %zu faces, %s\n", mesh.faces.size(), checkTopology(mesh).text().c_str());
        if (!dcTopo.ok()) {
            std::map<std::string, int> where;
            for (int f : bad) {
                auto t = mesh.faces[f];
                Vec3 c = scale(add(add(mesh.positions[t[0]], mesh.positions[t[1]]), mesh.positions[t[2]]), 1./3);
                int o = stub.probe(c).owner;
                where[o >= 0 ? full.plan.parts[o].id : "-"]++;
            }
            std::string text;
            for (auto& [k, n] : where) text += " " + k + " x" + std::to_string(n);
            fail("sheet: contoured body is not a closed manifold (" + dcTopo.text() + "), defects at" + text);
        }
        pos = std::move(mesh.positions);
        faces = std::move(mesh.faces);
        owners.assign(faces.size(), -1);
        cutAll();
        compactFaces();
        morphTime("sheet: cut");
        return finish();
    }

    Mesh finish() {
        for (auto& span : spans) sweep(span);
        morphTime("sheet: swept");
        kinds.resize(faces.size(), 0);
        Mesh out;
        out.positions = std::move(pos);
        out.faces = std::move(faces);
        out.owners = std::move(owners);
        parallelFor(out.faces.size(), [&](size_t f) {
            if (out.owners[f] < 0) {
                auto t = out.faces[f];
                Vec3 c = scale(add(add(out.positions[t[0]], out.positions[t[1]]), out.positions[t[2]]), 1./3);
                out.owners[f] = full.probe(c).owner;
            }
        }, 256);
        return out;
    }

    // Cut every span; a cut that leaks is undone and every leaking part is reported at once.
    void cutAll() {
        std::set<int> leaked;
        for (auto& span : spans) {
            auto savedPos = pos;
            auto savedFaces = faces;
            auto savedOwners = owners;
            try {
                if (span.start) cut(*span.start);
                if (span.end) cut(*span.end);
            } catch (const SheetLeak& leak) {
                leaked.insert(leak.part);
                pos.swap(savedPos), faces.swap(savedFaces), owners.swap(savedOwners);
            } catch (const std::invalid_argument& e) {  // the cut's boundary is not one loop
                if (std::getenv("MORPH_VERBOSE")) std::fprintf(stderr, "  cut %s: %s\n", full.plan.parts[span.part].id.c_str(), e.what());
                leaked.insert(span.part);
                pos.swap(savedPos), faces.swap(savedFaces), owners.swap(savedOwners);
            }
        }
        if (!leaked.empty()) throw SheetLeak{*leaked.begin(), leaked};
    }

private:
    // A part rooted at its parent's first or last station without continuing the
    // parent's sweep (bird wing-tip feathers): the stub sits inside the parent's end
    // dome, every cut leaks and the retry would contour the whole body twice.
    bool endRooted(int p) const {
        const Part& child = full.plan.parts[p];
        if (child.parent < 0 || child.points.size() < 2) return false;
        const Part& parent = full.plan.parts[child.parent];
        bool atEnd = child.points[0] == parent.points.back(), atStart = !atEnd && child.points[0] == parent.points.front();
        return (atEnd || atStart) && !Body::continues(parent, child, atEnd);
    }

    const Body& full;
    std::vector<Body::ClearanceBound> bounds;
    PartMeshOptions meshOpt;
    SheetOptions opt;

    struct Section {
        Vec3 c, u, v, t;
        double a, b;
        Vec3 at(double phi) const {
            double ca = std::cos(phi), sb = std::sin(phi);
            double d = std::sqrt(a*a*ca*ca + b*b*sb*sb);
            return add(add(c, u, a*a*ca/d), v, b*b*sb/d);
        }
        // Radial projection onto the section ellipse, in its plane.
        Vec3 project(const Vec3& x) const {
            Vec3 w = sub(x, c);
            double X = dot(w, u), Y = dot(w, v);
            double r = std::sqrt(X*X/(a*a) + Y*Y/(b*b));
            if (r < 1e-300) return add(c, u, a);
            return add(add(c, u, X/r), v, Y/r);
        }
        double normalAngle(const Vec3& x) const {
            Vec3 w = sub(x, c);
            double phi = std::atan2(dot(w, v)/(b*b), dot(w, u)/(a*a));
            return phi < 0 ? phi + TAU : phi;
        }
    };
    struct Cut {
        int part;
        Section sec;
        bool ahead;     // the swept span lies on +t of the plane (start of a span)
        double reach;   // stub extent past the plane, along +-t
        std::vector<int> loop;  // DC boundary, ascending normal angle
    };
    struct Span {
        int part;
        std::optional<Cut> start, end;
        std::vector<Section> rings;  // joint rings strictly between the cuts
        bool tip = false;
        double tipCap = 0;
    };
    std::vector<Span> spans;
    std::vector<Vec2> trim;  // kept fraction of each segment in the junction stubs
    std::vector<Vec3> pos;
    std::vector<std::array<int, 3>> faces;
    std::vector<int> owners;

    Section sectionAt(const Segment& s, double f) const {
        Section q;
        q.t = s.dir;
        q.c = add(s.p0, s.dir, f*s.length);
        Vec3 u = add(scale(s.u0, 1 - f), s.u1, f);
        u = unit(add(u, s.dir, -dot(u, s.dir)));
        q.u = u;
        q.v = cross(s.dir, u);
        q.a = s.r0[0] + (s.r1[0] - s.r0[0])*f;
        q.b = s.r0[1] + (s.r1[1] - s.r0[1])*f;
        return q;
    }
    Section jointAt(const Segment& prev, const Segment& next) const {
        Section q;
        q.t = unit(add(prev.dir, next.dir));
        q.c = next.p0;
        Vec3 u = add(prev.u1, next.u0);
        q.u = unit(add(u, q.t, -dot(u, q.t)));
        q.v = cross(q.t, q.u);
        q.a = next.r0[0];
        q.b = next.r0[1];
        return q;
    }

    bool clear(int part, const Section& q) const {
        double minor = std::min(q.a, q.b);
        double need = opt.clearance*minor + full.opt.outerBlend*minor;
        std::array<Vec3, 16> samples;
        for (int k = 0; k < 16; ++k) samples[k] = q.at(TAU*k/16);
        return full.sheetClear(part, q.c, samples, need, bounds);
    }

    void planSpans(int p, const std::vector<int>& segs, std::vector<char>& keep) {
        // Clearance samples at quarter segments; index 4*j+2 is the middle of segment j.
        int n = (int)segs.size();
        std::vector<char> ok(4*n + 1);
        for (int j = 0; j < n; ++j)
            for (int q = 0; q < 4; ++q) ok[4*j + q] = clear(p, sectionAt(full.segments[segs[j]], q*.25));
        ok[4*n] = clear(p, sectionAt(full.segments[segs[n-1]], 1));
        if (verbose) {
            std::string line;
            for (char x : ok) line += x ? '-' : '#';
            std::fprintf(stderr, "  sheet %s clearance %s\n", full.plan.parts[p].id.c_str(), line.c_str());
        }
        // Dilate the contact zones by one sample.
        std::vector<char> free(ok.size());
        for (size_t i = 0; i < ok.size(); ++i)
            free[i] = ok[i] && (i == 0 || ok[i-1]) && (i + 1 == ok.size() || ok[i+1]);
        free[0] = 0;  // the root is always in the parent
        for (int i = 0; i < (int)free.size();) {
            if (!free[i]) {
                ++i;
                continue;
            }
            int e = i;
            while (e + 1 < (int)free.size() && free[e+1]) ++e;
            // Cuts at quarter samples inside the run, never on a joint.
            bool tip = e == (int)free.size() - 1;
            int ia = i;
            while (ia <= e && (ia % 4 == 0 || ia == 4*n)) ++ia;
            int ib = e;
            while (!tip && ib >= i && ib % 4 == 0) --ib;
            int ja = ia/4, jb = ib/4;
            if (ia > e || ja >= n || (!tip && (ib <= ia || jb <= ja))) {
                i = e + 1;
                continue;
            }
            Span span;
            span.part = p;
            const auto& sa = full.segments[segs[ja]];
            double fa = (ia % 4)*.25, minorA = std::min(sa.r0[0] + (sa.r1[0] - sa.r0[0])*fa, sa.r0[1] + (sa.r1[1] - sa.r0[1])*fa);
            double ea = std::min(1., fa + 1.5*minorA/sa.length);
            span.start = Cut{p, sectionAt(sa, fa), true, (ea - fa)*sa.length + minorA*1.1, {}};
            trim[segs[ja]][1] = ea;
            int last = tip ? n - 1 : jb;
            for (int j = ja + 1; j <= last; ++j)
                span.rings.push_back(jointAt(full.segments[segs[j-1]], full.segments[segs[j]]));
            if (tip) {
                const auto& s = full.segments[segs[n-1]];
                span.rings.push_back(sectionAt(s, 1));
                span.tip = true;
                span.tipCap = s.cap1;
                for (int j = ja + 1; j < n; ++j) keep[segs[j]] = 0;
            } else {
                const auto& sb = full.segments[segs[jb]];
                double fb = (ib % 4)*.25, minorB = std::min(sb.r0[0] + (sb.r1[0] - sb.r0[0])*fb, sb.r0[1] + (sb.r1[1] - sb.r0[1])*fb);
                double eb = std::max(0., fb - 1.5*minorB/sb.length);
                trim[segs[jb]][0] = eb;
                span.end = Cut{p, sectionAt(sb, fb), false, (fb - eb)*sb.length + minorB*1.1, {}};
                for (int j = ja + 1; j < jb; ++j) keep[segs[j]] = 0;
            }
            spans.push_back(span);
            ++report.spans;
            i = e + 1;
        }
    }

    // Remove the stub beyond the plane and leave one boundary loop on the section ellipse.
    void cut(Cut& c) {
        const Section& q = c.sec;
        double minor = std::min(q.a, q.b), major = std::max(q.a, q.b);
        double sign = c.ahead ? 1 : -1;
        double radius = c.reach + 2*major;
        // Only faces near the cut take part (a face away from it is kept as it is; a
        // flood that reaches one leaves the radius and is reported as a leak below).
        double broad = 3*radius;
        std::vector<char> near(faces.size(), 0);
        auto within = [&](int v, double r) { return norm(sub(pos[v], q.c)) < r; };
        parallelFor(faces.size(), [&](size_t f) {
            const auto& t = faces[f];
            near[f] = within(t[0], broad) || within(t[1], broad) || within(t[2], broad);
        }, 4096);
        std::vector<double> sigma(pos.size(), NAN);  // signed offset towards the removed side
        std::vector<double> shortest(pos.size(), INFINITY);
        for (size_t f = 0; f < faces.size(); ++f) {
            if (!near[f]) continue;
            const auto& t = faces[f];
            for (int k = 0; k < 3; ++k) {
                int a = t[k], b = t[(k+1)%3];
                double l = norm(sub(pos[a], pos[b]));
                shortest[a] = std::min(shortest[a], l);
                shortest[b] = std::min(shortest[b], l);
            }
        }
        // Long remeshed edges on the flat sides may cross the plane from far away.
        double longest = 0;
        for (size_t f = 0; f < faces.size(); ++f) {
            if (!near[f]) continue;
            const auto& t = faces[f];
            for (int k = 0; k < 3; ++k)
                if (norm(sub(pos[t[k]], q.c)) < radius) longest = std::max(longest, shortest[t[k]] < INFINITY ? norm(sub(pos[t[k]], pos[t[(k+1)%3]])) : 0.);
        }
        radius += 2*longest;
        if (radius >= broad) std::fill(near.begin(), near.end(), 1);
        // Each vertex reads and writes only itself: in parallel.
        parallelFor(pos.size(), [&](size_t i) {
            if (norm(sub(pos[i], q.c)) > radius) return;
            double s = sign*dot(sub(pos[i], q.c), q.t);
            if (s < -2*major - 2*longest || s > c.reach + minor + longest) return;
            if (std::fabs(full.partDistance(c.part, pos[i])) > .3*minor) return;
            if (full.otherDistance(c.part, pos[i]) < opt.clearance*minor) return;
            if (std::fabs(s) < .3*shortest[i]) {
                pos[i] = q.project(add(pos[i], q.t, -dot(sub(pos[i], q.c), q.t)));
                s = 0;
            }
            sigma[i] = s;
        }, 1024);
        std::unordered_map<std::uint64_t, int> split;
        auto crossing = [&](int a, int b) {
            auto key = edgeKey(std::min(a, b), std::max(a, b));
            auto it = split.find(key);
            if (it != split.end()) return it->second;
            double f = sigma[a]/(sigma[a] - sigma[b]);
            Vec3 x = q.project(add(pos[a], sub(pos[b], pos[a]), f));
            int v = (int)pos.size();
            pos.push_back(x);
            sigma.push_back(0);
            split.emplace(key, v);
            return v;
        };
        // Split faces that straddle the plane into pieces on either side.
        std::vector<std::array<int, 3>> out;
        std::vector<int> outOwners;
        std::vector<char> seed;  // piece lies on the removed side
        std::vector<char> outNear;
        auto emit = [&](const std::vector<int>& poly, int owner, bool beyond) {
            if (poly.size() < 3) return;
            if (poly.size() == 3) {
                out.push_back({poly[0], poly[1], poly[2]});
            } else {
                double d02 = norm(sub(pos[poly[0]], pos[poly[2]])), d13 = norm(sub(pos[poly[1]], pos[poly[3]]));
                if (d02 <= d13) {
                    out.push_back({poly[0], poly[1], poly[2]});
                    out.push_back({poly[0], poly[2], poly[3]});
                } else {
                    out.push_back({poly[0], poly[1], poly[3]});
                    out.push_back({poly[1], poly[2], poly[3]});
                }
                outOwners.push_back(owner);
                seed.push_back(beyond);
            }
            outOwners.push_back(owner);
            seed.push_back(beyond);
        };
        for (size_t f = 0; f < faces.size(); ++f) {
            outNear.resize(out.size(), 1);
            if (!near[f]) {
                out.push_back(faces[f]);
                outOwners.push_back(owners[f]);
                seed.push_back(0);
                outNear.push_back(0);
                continue;
            }
            auto t = faces[f];
            bool cand = !std::isnan(sigma[t[0]]) && !std::isnan(sigma[t[1]]) && !std::isnan(sigma[t[2]]);
            int plus = 0, minus = 0;
            if (cand)
                for (int v : t) plus += sigma[v] > 0, minus += sigma[v] < 0;
            if (!cand || !plus || !minus) {
                out.push_back(t);
                outOwners.push_back(owners[f]);
                // Seed only next to the plane: the far side is reached by flooding.
                bool touches = cand && (sigma[t[0]] == 0 || sigma[t[1]] == 0 || sigma[t[2]] == 0);
                seed.push_back(cand && plus > 0 && touches);
                continue;
            }
            std::vector<int> neg, posSide;
            for (int k = 0; k < 3; ++k) {
                int a = t[k], b = t[(k+1)%3];
                if (sigma[a] <= 0) neg.push_back(a);
                if (sigma[a] >= 0) posSide.push_back(a);
                if ((sigma[a] < 0 && sigma[b] > 0) || (sigma[a] > 0 && sigma[b] < 0)) {
                    int x = crossing(a, b);
                    neg.push_back(x);
                    posSide.push_back(x);
                }
            }
            emit(neg, c.part, false);
            emit(posSide, c.part, true);
        }
        // Remove everything reachable from the far side without crossing the plane.
        auto onPlane = [&](int v) { return v < (int)sigma.size() && sigma[v] == 0; };
        outNear.resize(out.size(), 1);
        // Faces by undirected edge: sorted (key, face) pairs (a hash map of vectors
        // spent most of the cut in malloc on large contoured meshes).
        std::vector<std::pair<std::uint64_t, int>> byEdge;
        for (int f = 0; f < (int)out.size(); ++f)
            if (outNear[f])
                for (int k = 0; k < 3; ++k) {
                    int a = out[f][k], b = out[f][(k+1)%3];
                    byEdge.push_back({edgeKey(std::min(a, b), std::max(a, b)), f});
                }
        std::sort(byEdge.begin(), byEdge.end());
        std::vector<char> gone(out.size(), 0);
        std::vector<int> stack;
        for (int f = 0; f < (int)out.size(); ++f)
            if (seed[f]) gone[f] = 1, stack.push_back(f);
        while (!stack.empty()) {
            int f = stack.back();
            stack.pop_back();
            for (int k = 0; k < 3; ++k) {
                int a = out[f][k], b = out[f][(k+1)%3];
                if (onPlane(a) && onPlane(b)) continue;
                auto key = edgeKey(std::min(a, b), std::max(a, b));
                for (auto it = std::lower_bound(byEdge.begin(), byEdge.end(), std::make_pair(key, INT_MIN));
                     it != byEdge.end() && it->first == key; ++it)
                    if (!gone[it->second]) gone[it->second] = 1, stack.push_back(it->second);
            }
        }
        size_t removed = 0;
        faces.clear();
        owners.clear();
        std::vector<char> keptNear;
        for (size_t f = 0; f < out.size(); ++f)
            if (gone[f]) ++removed;
            else faces.push_back(out[f]), owners.push_back(outOwners[f]), keptNear.push_back(outNear[f]);
        bool sealed = true;
        for (size_t f = 0; f < out.size(); ++f)
            if (gone[f])
                for (int v : out[f]) sealed = sealed && norm(sub(pos[v], q.c)) <= radius;
        if (verbose || !sealed)
            std::fprintf(stderr, "  cut %s: removed %zu kept %zu split %zu\n", full.plan.parts[c.part].id.c_str(), removed,
                         faces.size(), split.size());
        if (!sealed) throw SheetLeak{c.part};
        // Boundary half-edges on the plane.
        std::vector<std::uint64_t> directedKeys;
        for (size_t f = 0; f < faces.size(); ++f)
            if (keptNear[f])
                for (int k = 0; k < 3; ++k) directedKeys.push_back(edgeKey(faces[f][k], faces[f][(k+1)%3]));
        std::sort(directedKeys.begin(), directedKeys.end());
        struct {
            const std::vector<std::uint64_t>& keys;
            size_t count(std::uint64_t k) const { return std::binary_search(keys.begin(), keys.end(), k); }
        } directed{directedKeys};
        std::unordered_map<int, int> nextOf;  // DC boundary a -> b
        for (size_t f = 0; f < faces.size(); ++f)
            if (keptNear[f])
            for (int k = 0; k < 3; ++k) {
                const auto& t = faces[f];
                int a = t[k], b = t[(k+1)%3];
                if (directed.count(edgeKey(b, a))) continue;
                if (sigma.size() <= (size_t)std::max(a, b) || sigma[a] != 0 || sigma[b] != 0) continue;
                require(!nextOf.count(a), "sheet cut: branching boundary");
                nextOf[a] = b;
            }
        require(!nextOf.empty(), "sheet cut: no boundary");
        std::vector<int> loop{nextOf.begin()->first};
        while (true) {
            auto it = nextOf.find(loop.back());
            require(it != nextOf.end(), "sheet cut: open boundary");
            if (it->second == loop.front()) break;
            loop.push_back(it->second);
            require(loop.size() <= nextOf.size(), "sheet cut: boundary cycle");
        }
        require(loop.size() == nextOf.size(), "sheet cut: several boundary loops");
        // Stitch faces run against the DC boundary; spans need ascending normal angle.
        std::reverse(loop.begin(), loop.end());
        if (!c.ahead) std::reverse(loop.begin(), loop.end());
        // Now loop is in DC boundary direction for end cuts, reversed for start cuts.
        rotateAscending(loop, q, c.ahead ? "start" : "end");
        c.loop = loop;
        if (verbose)
            std::fprintf(stderr, "  cut %s %s: loop %zu, reach %g, minor %g\n", full.plan.parts[c.part].id.c_str(),
                         c.ahead ? "start" : "end", loop.size(), c.reach, minor);
    }

    void rotateAscending(std::vector<int>& loop, const Section& q, const char* what) {
        int n = (int)loop.size();
        int start = 0;
        for (int i = 1; i < n; ++i)
            if (q.normalAngle(pos[loop[i]]) < q.normalAngle(pos[loop[start]])) start = i;
        std::rotate(loop.begin(), loop.begin() + start, loop.end());
        double prev = -1;
        for (int v : loop) {
            double phi = q.normalAngle(pos[v]);
            if (phi <= prev) fail(std::string("sheet cut: ") + what + " loop is not monotone in normal angle");
            prev = phi;
        }
    }

    void compactFaces() {
        std::vector<int> remap(pos.size(), -1);
        std::vector<Vec3> p2;
        for (auto& t : faces)
            for (int& v : t) {
                if (remap[v] < 0) {
                    remap[v] = (int)p2.size();
                    p2.push_back(pos[v]);
                }
                v = remap[v];
            }
        for (auto& span : spans)
            for (auto* c : {span.start ? &*span.start : nullptr, span.end ? &*span.end : nullptr})
                if (c)
                    for (int& v : c->loop) v = remap[v];
        pos = std::move(p2);
    }

    std::vector<int> ringVertices(const Section& q) {
        std::vector<int> r;
        for (int k = 0; k < opt.ring; ++k) {
            r.push_back((int)pos.size());
            pos.push_back(q.at(TAU*k/opt.ring));
        }
        return r;
    }
    int faceKind = 2;
    void face(int a, int b, int c, int part) {
        kinds.resize(faces.size(), 0);
        kinds.push_back(faceKind);
        faces.push_back({a, b, c});
        owners.push_back(part);
        ++report.swept;
    }
    // Zip two rings sorted by ascending normal angle; `behind` precedes `ahead` along +t.
    void zip(const std::vector<int>& behind, const std::vector<double>& pb, const std::vector<int>& ahead,
             const std::vector<double>& pa, int part) {
        int nb = (int)behind.size(), na = (int)ahead.size();
        auto at = [](const std::vector<double>& p, int i) { return i < (int)p.size() ? p[i] : p[i - p.size()] + TAU; };
        int l = 0, r = 0;
        while (l < nb || r < na) {
            bool stepB = r == na || (l < nb && at(pb, l + 1) <= at(pa, r + 1));
            if (stepB) {
                face(behind[l % nb], behind[(l + 1) % nb], ahead[r % na], part);
                ++l;
            } else {
                face(behind[l % nb], ahead[(r + 1) % na], ahead[r % na], part);
                ++r;
            }
        }
    }
    std::vector<double> angles(const std::vector<int>& ring, const Section& q) const {
        std::vector<double> a;
        for (int v : ring) a.push_back(q.normalAngle(pos[v]));
        return a;
    }

    void sweep(const Span& s) {
        std::vector<double> uniform;
        for (int k = 0; k < opt.ring; ++k) uniform.push_back(TAU*k/opt.ring);
        std::vector<int> prev = s.start->loop;
        std::vector<double> prevA = angles(prev, s.start->sec);
        bool first = true;
        for (const auto& q : s.rings) {
            auto r = ringVertices(q);
            faceKind = first ? 1 : 2;
            first = false;
            zip(prev, prevA, r, uniform, s.part);
            prev = r;
            prevA = uniform;
        }
        if (s.end) {
            faceKind = 1;
            zip(prev, prevA, s.end->loop, angles(s.end->loop, s.end->sec), s.part);
            return;
        }
        faceKind = 3;
        tip(s, prev);
    }

    // Free tip: half ellipsoid over the last ring, meshed as arcs across the
    // short axis so the only poles sit at the two rim corners, where the two
    // curvatures are alike. The dome is never flatter than the short radius.
    void tip(const Span& s, const std::vector<int>& ring) {
        const Section& e = s.rings.back();
        int n = opt.ring, m = std::max(4, opt.ring/2);
        int k0 = e.a >= e.b ? 0 : n/4;
        double shortR = std::min(e.a, e.b);
        double c = std::max(s.tipCap, shortR);
        std::vector<std::vector<int>> arcs;
        for (int i = 1; i < n/2; ++i) {
            int p = ring[(k0 + i) % n], q = ring[(k0 - i + n) % n];
            Vec3 mid = scale(add(pos[p], pos[q]), .5), h = scale(sub(pos[p], pos[q]), .5);
            double Y = norm(h), Z = c*Y/shortR;
            Vec3 dir = scale(h, 1/Y);
            std::vector<int> arc{p};
            for (int j = 1; j < m; ++j) {
                double ps = PI*j/m, cs = std::cos(ps), sn = std::sin(ps);
                double d = std::sqrt(Y*Y*cs*cs + Z*Z*sn*sn);
                arc.push_back((int)pos.size());
                pos.push_back(add(add(mid, dir, Y*Y*cs/d), e.t, Z*Z*sn/d));
            }
            arc.push_back(q);
            arcs.push_back(arc);
        }
        auto oriented = [&](int a, int b, int d) {
            Vec3 nrm = cross(sub(pos[b], pos[a]), sub(pos[d], pos[a]));
            Vec3 cen = scale(add(add(pos[a], pos[b]), pos[d]), 1./3);
            if (dot(nrm, sub(cen, e.c)) >= 0) face(a, b, d, s.part);
            else face(a, d, b, s.part);
        };
        for (size_t k = 0; k + 1 < arcs.size(); ++k) {
            const auto &A = arcs[k], &B = arcs[k+1];
            for (int j = 0; j < m; ++j) {
                int q0 = A[j], q1 = B[j], q2 = B[j+1], q3 = A[j+1];
                if (norm(sub(pos[q0], pos[q2])) <= norm(sub(pos[q1], pos[q3]))) {
                    oriented(q0, q1, q2);
                    oriented(q0, q2, q3);
                } else {
                    oriented(q0, q1, q3);
                    oriented(q1, q2, q3);
                }
            }
        }
        for (auto [corner, k] : {std::pair<int, size_t>{ring[k0], 0}, {ring[(k0 + n/2) % n], arcs.size() - 1}})
            for (int j = 0; j < m; ++j) oriented(corner, arcs[k][j], arcs[k][j+1]);
    }

    // Project the socket edges along the emerging stem. Each edge
    // connects to the point of support on the child's ellipse with
    // the same outward normal. The intervening triangles fan around a
    // corner; matching by vertex index would twist the narrow side.
    void collar(const std::vector<int>& loop, const Section& q,
                const std::vector<int>& ring, int p) {
        const int n = opt.ring;
        Vec3 centre{};
        for (int v : loop) centre = add(centre, pos[v], .25);
        const auto axis = q.c == centre ? q.t : unit(sub(q.c, centre));
        int support[5];
        for (int i = 0; i < 4; ++i) {
            auto edge = sub(pos[loop[(i+1)%4]], pos[loop[i]]);
            auto normal = cross(edge, axis);
            const double angle = std::atan2(dot(normal, q.v), dot(normal, q.u));
            int k = (n + int(std::round(n*angle/TAU)))%n;
            if (i) {
                if (k < support[0]) k += n;
                k = std::clamp(k, support[i-1]+1, support[0]+n-4+i);
            }
            support[i] = k;
        }
        support[4] = support[0]+n;
        for (int i = 0; i < 4; ++i) {
            const int a = loop[i], b = loop[(i+1)%4];
            face(a, b, ring[support[i]%n], p);
            for (int j = support[i]; j < support[i+1]; ++j)
                face(b, ring[(j+1)%n], ring[j%n], p);
        }
    }

    // Round the mouth of a narrow socket before flaring to a blade.
    bool fillet(const std::vector<int>& loop, const Section& q,
                const std::vector<int>& ring, int p) {
        const int n = opt.ring;
        Vec3 c{};
        for (int v : loop) c = add(c, pos[v], .25);
        const auto across = sub(pos[loop[1]],pos[loop[0]]);
        const auto along = sub(pos[loop[3]],pos[loop[0]]);
        const auto normal = unit(cross(across,along));
        const double w = std::min(norm(across), norm(along));
        const auto delta = sub(q.c,c);
        const double depth = dot(delta,normal);
        if (depth < 5*w || dot(q.t,normal)<.2) return false;
        const double r = .22*w;
        // Transport the blade frame onto the socket without twisting the seam.
        const auto bisector = unit(add(q.t, normal));
        const auto u = add(q.u, bisector, -2*dot(q.u,bisector));
        const auto v = cross(normal,u);
        std::vector<int> last;
        auto stitch = [&](const std::vector<int>& next) {
            for(int j=0;j<n;++j) {
                int k=(j+1)%n;
                face(last[j],last[k],next[k],p);
                face(last[j],next[k],next[j],p);
            }
        };
        for (int i=0;i<=6;++i) {
            const double a = PI*i/12;
            const double radius = r+r*(1-std::sin(a));
            Section s{add(c,normal,r*(1-std::cos(a))),u,v,normal,radius,radius};
            auto current = ringVertices(s);
            if (!i) collar(loop,s,current,p);
            else stitch(current);
            last = std::move(current);
        }
        // The centreline is a cubic Hermite curve. Its endpoints follow
        // the rounded lip normal and the blade axis respectively.
        const auto start = add(c,normal,r);
        const double L = .7*norm(delta);
        for (int i=1;i<=16;++i) {
            const double t = double(i)/16;
            const double b = t*t*(3-2*t);
            auto centre = add(scale(start,1-b),q.c,b);
            centre = add(centre,normal,L*t*(1-t)*(1-t));
            centre = add(centre,q.t,-L*t*t*(1-t));
            // Widen early to avoid squeezing the inside of the bend. The
            // 3/4 power still has zero end slopes when applied to smoothstep.
            const double flare = std::sqrt(b*std::sqrt(b));
            std::vector<int> current;
            for (int j=0;j<n;++j) {
                const double a = TAU*j/n;
                const auto offset = add(scale(u,r*std::cos(a)),v,r*std::sin(a));
                const auto x = add(add(centre,offset,1-flare), sub(pos[ring[j]],q.c),flare);
                current.push_back(i==16 ? ring[j] : (int)pos.size());
                if (i<16) pos.push_back(x);
            }
            stitch(current);
            last = std::move(current);
        }
        return true;
    }

public:
    // A leafy axis is a sequence of sections with a known parent for
    // every organ. Preserve that incidence even when thin blades cross:
    // nearby leaves must not create new junctions in a sampled union.
    // The attachment is a hole in the parent wall, stitched once to the
    // first child section. Independent stems keep independent root caps.
    static bool leafyPlant(const Plan& plan, double aspect) {
        bool blade = false;
        for (const Part& p : plan.parts) {
            if (!p.plant || p.points.size() < 2) return false;
            if (p.role == "leaf" || p.role == "leaflet") {
                if (!isSheet(p, aspect)) return false;
                blade = true;
            } else if (p.role != "stem" && p.role != "branch") return false;
        }
        return blade;
    }

    PartMesh plantSkin() {
        const auto& parts = full.plan.parts;
        std::vector<std::vector<int>> children(parts.size()), sockets(parts.size());
        for (int p = 0; p < (int)parts.size(); ++p) {
            int parent = parts[p].parent;
            require(parent < p, "plant: parent must precede child");
            if (parent >= 0) children[parent].push_back(p);
        }
        PartMesh out;
        // Unbranched tufts have enough budget for a rounded leaf base.
        const bool tuft = std::all_of(parts.begin(), parts.end(), [&](const Part& a) {
            return a.parent < 0 ? a.role == "stem" : a.role == "leaf" && parts[a.parent].parent < 0;
        });
        if (meshOpt.mesh.resolution >= .6) opt.ring = std::min(opt.ring, 12);
        const int n = opt.ring;
        for (int p = 0; p < (int)parts.size(); ++p) {
            const auto& axis = parts[p];
            const auto basis = frames(axis);
            if (isSheet(axis, opt.aspect)) ++report.sheets;
            const int steps = children[p].empty() ? 1 : 4;
            std::vector<Section> sections;
            std::vector<std::vector<int>> rings;
            auto append = [&](const Sample& s) {
                sections.push_back({s.center, s.frame.u, s.frame.v, s.frame.t, s.radii[0], s.radii[1]});
                rings.push_back(ringVertices(sections.back()));
            };
            for (size_t i = 0; i + 1 < axis.points.size(); ++i)
                for (int j = 0; j < steps; ++j) {
                    // The initial axis point lies inside the parent. Replace
                    // this interval with the collar, leaving all later stations.
                    const double f = !i && !j && axis.parent >= 0 ? .55/steps : double(j)/steps;
                    append(sample(axis, i, f, basis));
                }
            append(sample(axis, axis.points.size()-2, 1, basis));

            std::vector<bool> cut((rings.size()-1)*n);
            std::set<int> used;
            for (int child : children[p]) {
                // Pick the nearest outward-facing panel to the child's
                // projected root. Reserve its corners too: even two openings
                // touching at just one vertex would pinch the parent patch.
                const auto& branch = parts[child].points;
                const Vec3 direction = unit(sub(branch[1], branch[0]));
                int row = -1, col = -1;
                double best = INFINITY;
                for (int i = 0; i+1 < (int)rings.size(); ++i) {
                    const auto& a = sections[i];
                    const Vec3 mid = scale(add(a.c, sections[i+1].c), .5);
                    const Vec3 radial = add(direction, a.t, -dot(direction,a.t));
                    if (norm(radial) < 1e-10) continue;
                    // A shallow branch exits further along the parent
                    // than the axis point at which it was generated.
                    const Vec3 offset = sub(a.project(add(a.c, radial)), a.c);
                    const Vec3 target = add(branch[0], direction, norm(offset)/norm(radial));
                    for (int j = 0; j < n; ++j) {
                        const int k = (j+1)%n;
                        const int v = rings[i][j], w = rings[i][k], x = rings[i+1][k], y = rings[i+1][j];
                        const Vec3 centre = scale(add(add(pos[v],pos[w]),add(pos[x],pos[y])),.25);
                        const Vec3 delta = sub(centre,target);
                        double cost = dot(delta,delta);
                        if (cost >= best || dot(sub(centre,mid),radial) <= 0 ||
                            used.count(v) || used.count(w) || used.count(x) || used.count(y)) continue;
                        best = cost; row = i; col = j;
                    }
                }
                if (row < 0) fail("plant: no disjoint socket on " + axis.id);
                const int next = (col+1)%n;
                auto& loop = sockets[child];
                loop = {rings[row][col], rings[row][next], rings[row+1][next], rings[row+1][col]};
                used.insert(loop.begin(),loop.end());
                cut[row*n+col] = true;
            }
            faceKind = 2;
            for (int i = 0; i+1 < (int)rings.size(); ++i)
                for (int j = 0; j < n; ++j) if (!cut[i*n+j]) {
                    const int k = (j+1)%n;
                    face(rings[i][j], rings[i][k], rings[i+1][k], p);
                    face(rings[i][j], rings[i+1][k], rings[i+1][j], p);
                }

            Span end{};
            end.part = p;
            end.rings = {sections.back()};
            faceKind = 3;
            tip(end, rings.back());
            if (axis.parent < 0) {
                end.rings = {sections.front()};
                end.rings.front().t = scale(end.rings.front().t,-1);
                tip(end, rings.front());
            } else {
                auto& loop = sockets[p];
                faceKind = 1;
                if (!tuft || !fillet(loop, sections.front(), rings.front(), p))
                    collar(loop, sections.front(), rings.front(), p);
                out.joins.push_back({p, axis.parent, loop});
            }
        }
        report.spans = report.sheets;
        Mesh mesh{std::move(pos), std::move(faces), std::move(owners)};
        const auto topology = checkTopology(mesh);
        if (!topology.ok()) fail("plant: " + topology.text());
        out.preserveSections = true;
        out.positions = std::move(mesh.positions);
        out.faces = std::move(mesh.faces);
        out.faceParts = std::move(mesh.owners);
        return out;
    }
};

// PartMesh contract (MorphLabel.h) with thin organs swept instead of contoured.
inline PartMesh meshSheets(const Plan& plan, const Body& body, const PartMeshOptions& opt = {},
                           const SheetOptions& sheet = {}, SheetReport* report = nullptr) {
    if (SheetMesher::leafyPlant(plan,sheet.aspect)) {
        SheetMesher sm(body,opt,sheet);
        auto mesh = sm.plantSkin();
        if (report) {
            *report = sm.report;
            report->kinds = std::move(sm.kinds);
        }
        return mesh;
    }
    std::set<int> skip;
    int leaks = 0;
    for (;;) {
        SheetMesher sm(body, opt, sheet);
        sm.skip = skip;
        Mesh mesh;
        try {
            mesh = sm.run();
        } catch (const SheetLeak& leak) {
            bool grew = false;
            for (int p : leak.parts.empty() ? std::set<int>{leak.part} : leak.parts) grew |= skip.insert(p).second;
            require(grew, "sheet cut: the plane does not separate the stub");
            morphTime("sheet: cuts leaked, contouring these parts with the body", (long)leak.parts.size());
            // Past the retries (each one contours the whole body again): contour all
            // thin organs with the body.
            if (++leaks > opt.sheetRetries)
                for (int p = 0; p < (int)plan.parts.size(); ++p)
                    if (isSheet(plan.parts[p], sheet.aspect)) skip.insert(p);
            continue;
        }
        PartMesh s;
        s.positions = std::move(mesh.positions);
        s.faces = std::move(mesh.faces);
        std::vector<int> kinds(sm.kinds.begin(), sm.kinds.end());
        kinds.resize(s.faces.size(), 0);
        if (!sm.report.sheets || (opt.cutBeforeRemesh && !sm.report.spans)) {
            // Without thin organs this is the plain contoured body: relax its folded
            // corners only. The join cut and the edge flips of finishSurface add
            // creases the smoothness check counts (serpent 0 -> 2, quadruped 37 -> 51,
            // medusa 444 -> 783 edges > 30 deg), so they run only with sheets.
            detail::repairFolds(body, s.positions, s.faces);
            labelSurface(plan, body, s, &kinds);
        } else {
            // Join cuts split faces: kinds follow them (face-aligned with s.faces).
            finishSurface(plan, body, s, &kinds);
        }
        if (report) {
            *report = sm.report;
            report->kinds.assign(kinds.begin(), kinds.end());
            if (!skip.empty()) report->notes.push_back(std::to_string(skip.size()) + " sheet(s) contoured with the body");
        }
        morphTime("labelled");
        return s;
    }
}
} // namespace aiverse::genesis::morph
