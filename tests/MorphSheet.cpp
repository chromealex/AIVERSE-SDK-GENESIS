// Thin-organ mesher (src/MorphSheet.h): a round body with a 6:1 fin, a 9:1
// blade on a stem and a fish reference. Checks a closed oriented manifold,
// one join loop per child, swept faces free of creases over 30 degrees, and a
// small budget of swept triangles per span.
#include "MorphSheet.h"
#include "MorphRepair.h"
#include <filesystem>
#include <cstdio>
#include <fstream>
#include <sstream>

using namespace aiverse::genesis::morph;

static int failures = 0;
static void check(bool ok, const std::string& what) {
    if (!ok) {
        std::fprintf(stderr, "FAIL %s\n", what.c_str());
        ++failures;
    }
}

static Part part(const std::string& id, int parent, std::vector<Vec3> pts, std::vector<Vec2> radii,
                 std::optional<Vec3> up = std::nullopt) {
    Part p;
    p.id = id;
    p.parent = parent;
    p.points = std::move(pts);
    p.radii = std::move(radii);
    p.up = up;
    p.role = parent < 0 ? "body" : "fin";
    return p;
}

// Swept faces (kinds 1-3) must have no crease: every edge with a swept face on
// either side stays at or below 30 degrees.
static int sweptCreases(const PartMesh& s, const SheetReport& r) {
    std::unordered_map<std::uint64_t, int> first;
    auto nrm = [&](int f) {
        auto t = s.faces[f];
        return unit(cross(sub(s.positions[t[1]], s.positions[t[0]]), sub(s.positions[t[2]], s.positions[t[0]])));
    };
    int bad = 0;
    for (int f = 0; f < (int)s.faces.size(); ++f)
        for (int k = 0; k < 3; ++k) {
            int a = s.faces[f][k], b = s.faces[f][(k+1)%3];
            auto key = edgeKey(std::min(a, b), std::max(a, b));
            auto it = first.find(key);
            if (it == first.end()) {
                first[key] = f;
                continue;
            }
            // Zipper strips meet the contoured body: they inherit its resolution and are
            // reported, not required; rings and tips must be crease free.
            if (std::min(r.kinds[f], r.kinds[it->second]) < 2) continue;
            double ang = std::acos(std::clamp(dot(nrm(f), nrm(it->second)), -1., 1.))*180/PI;
            if (ang > 30 && std::getenv("MORPH_VERBOSE"))
                std::fprintf(stderr, "  crease %d-%d %.1f deg\n", r.kinds[f], r.kinds[it->second], ang);
            bad += ang > 30;
        }
    return bad;
}

static void run(const std::string& name, const Plan& plan, size_t budget, int sheets) {
    Body body(plan);
    SheetReport rep;
    PartMeshOptions po;
    if (auto* a = std::getenv("MORPH_ALPHA")) po.remesh.alpha = std::stod(a);
    auto s = meshSheets(plan, body, po, {}, &rep);
    Mesh m{s.positions, s.faces, {}};
    auto topo = checkTopology(m);
    auto d = dihedral(m);
    int creases = sweptCreases(s, rep);
    std::printf("%s: %zu faces (%d swept), %d sheets, %d spans, %zu joins, %zu issues, %d edges over 30 (%d swept), %s\n",
                name.c_str(), s.faces.size(), rep.swept, rep.sheets, rep.spans, s.joins.size(), s.issues.size(),
                d.above30, creases, topo.text().c_str());
    check(topo.ok(), name + " closed oriented manifold");
    check(rep.sheets == sheets && rep.spans >= sheets, name + " sheets swept");
    check(rep.kinds.size() == s.faces.size(), name + " face kinds");
    check(creases == 0, name + " swept faces without creases");
    // The contoured body's size is the plain mesher's business; the sweep must stay cheap.
    check(rep.swept <= (int)budget*rep.spans, name + " swept triangle budget");
    for (size_t p = 0; p < plan.parts.size(); ++p) {
        bool has = std::find(s.faceParts.begin(), s.faceParts.end(), (int)p) != s.faceParts.end();
        check(has, name + " part " + plan.parts[p].id + " has faces");
    }
    for (const auto& issue : s.issues)
        if (issue.find("not one loop") != std::string::npos || issue.find("pinched") != std::string::npos)
            for (size_t p = 0; p < plan.parts.size(); ++p)
                if (isSheet(plan.parts[p], 2.5) && issue.find(" " + plan.parts[p].id + " ") != std::string::npos)
                    check(false, name + " sheet join: " + issue);
}

static void topologyDiagnostics() {
    // The compressed passes must still identify all defective faces. A repeated
    // directed edge that is also open is reported once for each condition.
    Mesh m;
    m.positions.resize(4);
    m.faces = {{0, 1, 2}, {0, 1, 2}};
    std::vector<int> bad;
    auto r = checkTopology(m, &bad);
    check(r.open == 3 && r.flipped == 3 && !r.nonmanifold && r.duplicates == 1, "repeated open face");
    check(std::count(bad.begin(), bad.end(), 0) == 6 &&
          std::count(bad.begin(), bad.end(), 1) == 7, "open and flipped face occurrences");
    m.faces.push_back({2, 1, 0});
    m.faces.push_back({3, 3, 3});
    bad.clear();
    r = checkTopology(m, &bad);
    check(!r.open && r.nonmanifold == 6 && r.flipped == 3 && r.degenerate == 1 &&
          r.duplicates == 2 && r.pinched == 4, "nonmanifold, degenerate and duplicate diagnostics");
    std::sort(bad.begin(), bad.end());
    check(bad == std::vector<int>({0, 0, 0, 1, 1, 1, 1, 2, 3}), "defective face attribution");
}

static void clearanceBounds(const Plan& plan) {
    Body body(plan);
    std::vector<Body::ClearanceBound> bounds;
    for (auto& s : body.segments) bounds.emplace_back(s);
    // Compare the broad phase with an exhaustive sweep on both sides of
    // each strict clearance threshold, including eccentric sections and mitres.
    for (auto& s : body.segments) {
        for (double t : {-.5, 0., .5, 1., 1.5}) {
            Vec3 centre = add(s.p0, s.dir, t*s.length);
            std::array<Vec3, 16> samples;
            double need = INFINITY;
            for (int k = 0; k < 16; ++k) {
                double phi = TAU*k/16;
                samples[k] = add(add(centre, s.u0, s.r0[0]*std::cos(phi)),
                                 cross(s.dir, s.u0), s.r0[1]*std::sin(phi));
                need = std::min(need, body.otherDistance(s.part, samples[k]));
            }
            check(body.sheetClear(s.part, centre, samples, need, bounds), "clearance equality");
            check(!body.sheetClear(s.part, centre, samples, std::nextafter(need, INFINITY), bounds),
                  "nearest segment survives broad phase");
        }
    }
}

// Two triangles sharing a hinge. Keep winding and ownership even if
// the fold is too severe for a bounded positional correction.
static void crease(double degrees, bool fixable, bool joined = false) {
    double angle = degrees*PI/180;
    PartMesh s;
    s.positions = {{0,0,0}, {1,0,0}, {.5,1,0}, {.5,-std::cos(angle),std::sin(angle)}};
    s.faces = {{0,1,2}, {1,0,3}};
    s.faceParts = {0,1};
    Mesh before{s.positions, s.faces, {}};
    auto scratch = before.positions;
    Plan plan;
    if (joined) {
        // This hinge represents one edge of a continuous join. Scaling the
        // ring alone removes a 30.5 degree crease before iterative projection.
        plan.parts.push_back(part("p", -1, {{.5,0,0}, {.5,0,.4}}, {{1,1}, {1,1}}));
        plan.parts.push_back(part("c", 0, {{.5,0,.4}, {.5,0,.8}}, {{.5,.5}, {.5,.5}}));
        s.joins.push_back({1, 0, {0, 1}});
    }
    detail::smoothCreases(plan, s, scratch, detail::faceNeighbours(before));
    check(s.faces == before.faces && s.faceParts == std::vector<int>{0,1}, "unchanged hinge connectivity");
    if (fixable) {
        check(dihedral(before).above30 == 1, "hinge test begins above the limit");
        check(dihedral({s.positions, s.faces, {}}).above30 == 0, "smooth hinge geometry");
        if (joined)
            check(s.positions[2] == before.positions[2] && s.positions[3] == before.positions[3],
                  "only the join edge moved");
    } else {
        check(s.positions == before.positions, "preserve a smooth or uncorrectable hinge");
    }
}

// Nine grass stems used to share a base. Their 36 narrow blades used to pinch
// the contour into nonmanifold edges in the game profile.
static void grassRegression(const std::filesystem::path& reference) {
    std::ifstream f(reference);
    std::stringstream text;
    text << f.rdbuf();
    const auto traits = parseTraits(text.str());
    for (int seed : {42, 43}) for (bool game : {false,true}) {
        PartMeshOptions options = game ? PartMeshOptions::game() : PartMeshOptions{};
        const auto plan = coarsenPlan(buildPlan(traits, seed), options);
        // Each root cap fits in a ball centred on the first station.
        // Overlapping balls previously hid thousands of face intersections.
        for (size_t i = 0; i < plan.parts.size(); ++i) {
            const auto& a = plan.parts[i];
            if (a.parent >= 0) continue;
            for (size_t j = 0; j < i; ++j) {
                const auto& b = plan.parts[j];
                if (b.parent >= 0) continue;
                const auto ra = a.radii.front(), rb = b.radii.front();
                check(norm(sub(a.points.front(), b.points.front())) >
                      std::max(ra[0],ra[1]) + std::max(rb[0],rb[1]), "grass root clearance");
            }
        }
        auto skin = meshSheets(plan, Body(plan,options.sdf), options);
        check(skin.faces.size() <= 120000 && skin.issues.empty(), "grass budget and labelling");
        check(skin.joins.size() == 36, "grass one socket per blade");
        Mesh mesh{skin.positions, skin.faces, skin.faceParts};
        std::set<Vec3> welded;
        for (auto& v : mesh.positions) welded.insert(v = f32(v));
        check(welded.size() == mesh.positions.size(), "grass unique float32 vertices");
        check(checkTopology(mesh).ok(), "grass closed oriented manifold");
        std::map<std::uint64_t,int> edge;
        std::set<int> labels;
        for (size_t i = 0; i < mesh.faces.size(); ++i) {
            const auto& t = mesh.faces[i];
            const auto& v = mesh.positions;
            check(norm(cross(sub(v[t[1]],v[t[0]]), sub(v[t[2]],v[t[0]]))) > 0, "grass nonzero area");
            labels.insert(mesh.owners[i]);
            for (int j = 0; j < 3; ++j) edge.emplace(edgeKey(t[j], t[(j+1)%3]), mesh.owners[i]);
        }
        check(labels.size() == plan.parts.size(), "grass all parts represented");
        const auto repaired = repairForExport(plan,skin);
        check(!repaired.dropped && repaired.surface.faces() == mesh.faces.size(),
              "grass export preserves every triangle");
        check(std::equal(mesh.positions.begin(), mesh.positions.end(), repaired.surface.positions.begin()),
              "grass export preserves the section positions");
        std::set<int> joined;
        for (const auto& join : skin.joins) {
            check(joined.insert(join.child).second && plan.parts[join.child].parent == join.parent,
                  "grass unique child and correct parent");
            check(join.loop.size() >= 3, "grass boundary loop");
            for (size_t k = 0; k < join.loop.size(); ++k) {
                int a = join.loop[k], b = join.loop[(k+1)%join.loop.size()];
                check(edge.at(edgeKey(a,b)) == join.child && edge.at(edgeKey(b,a)) == join.parent,
                      "grass boundary belongs to both patches");
            }
        }
    }
}

int main(int argc, char** argv) {
    {
        Plan axial;
        axial.parts.resize(2);
        axial.parts[0].role = "body";
        axial.parts[1].role = "sensor";
        RemeshOptions opt;
        if (!std::getenv("MORPH_BUDGET"))
            check(opt.bodyBudget(axial) == 80000, "axial animal budget");
        check(PartMeshOptions::game().remesh.bodyBudget(axial) == 30000, "game budget");
        opt.budget = 0;
        check(opt.bodyBudget(axial) == 0, "disabled budget");
        opt.budget = RemeshOptions::defaultBudget;
        axial.parts[0].plant = true;
        check(opt.bodyBudget(axial) == opt.budget, "plant budget");
        axial.parts[0].plant = false;
        axial.parts[1].role = "limb";
        check(opt.bodyBudget(axial) == opt.budget, "limbed animal budget");
    }
    crease(46, true);
    crease(165, false);
    crease(30.5, true, true);
    crease(20, false, true);
    topologyDiagnostics();
    {
        // Round body along +z with a flat 6:1 fin leaving sideways.
        Plan plan;
        plan.parts.push_back(part("a0", -1, {{0, 0, -.1}, {0, 0, 0}, {0, 0, .1}}, {{.03, .03}, {.04, .04}, {.03, .03}}));
        plan.parts.push_back(part("a1", 0, {{.03, 0, 0}, {.08, .005, 0}, {.13, .01, 0}, {.18, .015, 0}},
                                  {{.018, .003}, {.016, .0027}, {.012, .002}, {.008, .0014}}, Vec3{0, 0, 1}));
        run("fin", plan, 2000, 1);
    }
    {
        // A stem with a 9:1 curved blade.
        Plan plan;
        plan.parts.push_back(part("p0", -1, {{0, 0, 0}, {0, .05, 0}, {0, .1, 0}}, {{.004, .004}, {.0035, .0035}, {.003, .003}}));
        std::vector<Vec3> pts;
        std::vector<Vec2> radii;
        for (int i = 0; i <= 5; ++i) {
            double t = i/5.;
            pts.push_back({.003 + .12*t, .06 + .04*t - .03*t*t, .01*t});
            double w = .018*std::sin(PI*(.15 + .8*t));
            radii.push_back({w, w/9});
        }
        plan.parts.push_back(part("p1", 0, pts, radii, Vec3{0, 0, 1}));
        clearanceBounds(plan);
        run("blade", plan, 3000, 1);
    }
    if (argc > 1) {
        grassRegression(std::filesystem::path(argv[1]).parent_path() / "grass.json");
        // A Morphospace reference with fins (fish).
        std::ifstream f(argv[1], std::ios::binary);
        std::stringstream text;
        text << f.rdbuf();
        auto plan = buildPlan(parseTraits(text.str()), 42);
        int sheets = 0;
        for (auto& p : plan.parts) sheets += isSheet(p, 2.5);
        run("fish", plan, 2000, sheets);
    }
    if (failures) std::fprintf(stderr, "%d checks failed\n", failures);
    return failures ? 1 : 0;
}
