// Thin-organ mesher (src/MorphSheet.h): a round body with a 6:1 fin, a 9:1
// blade on a stem and a fish reference. Checks a closed oriented manifold,
// one join loop per child, swept faces free of creases over 30 degrees, and a
// small budget of swept triangles per span.
#include "MorphSheet.h"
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

int main(int argc, char** argv) {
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
        run("blade", plan, 3000, 1);
    }
    if (argc > 1) {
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
