// Blended game bodies and plant crowns (src/MorphBlend.h, src/MorphCrown.h): every reference animal
// contours into one closed, manifold skin (every edge joins exactly two faces) with faces for every
// part it keeps, thin organs lofted; each bakes with its live clips without cutting folds, the same
// bytes twice, in well under the game profile's seconds. Branched plants with sparse true-size leaves
// get leaf clumps; grass, fronds, cacti and leafy crowns do not. Game anatomy (src/MorphAnatomy.h)
// only thickens (thighs, necks), never moves a station, and leaves exoskeletons and winged legs as
// they are. Levels of detail (src/MorphLod.h) cut faces to about 30 % and 10 % with valid indices.
//   morph_blend <morphospace/references dir>
#include "Bake.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>

namespace mo = aiverse::genesis::morph;
namespace bake = aiverse::genesis::scene::bake;

#define CHECK(x) do { if (!(x)) { std::cerr << "morph_blend: check failed: " #x " (line " << __LINE__ << ")\n"; return 1; } } while (0)

namespace {
// Wall-clock budgets are game-profile targets on a free desktop core. Shared CI runners that run four
// tests at once (Windows MSVC is the slowest) scale them with GENESIS_TIME_SCALE (platforms.yml).
double timeScale() {
    const char* s = std::getenv("GENESIS_TIME_SCALE");
    const double k = s ? std::atof(s) : 1.0;
    return k > 0 ? k : 1.0;
}

std::string slurp(const std::filesystem::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::stringstream s;
    s << in.rdbuf();
    return s.str();
}
}  // namespace

int main(int argc, char** argv) try {
    if (argc < 2) { std::cerr << "usage: morph_blend <references dir>\n"; return 2; }
    const std::filesystem::path refs = argv[1];
    for (const char* name : {"arthropod", "biped", "bird", "cephalopod", "fish", "hexapod", "medusa", "quadruped", "serpent"})
        for (std::uint32_t seed : {7u, 42u}) {
            const std::string vector = slurp(refs/(std::string(name) + ".json"));
            const auto plan = mo::buildPlan(mo::parseTraits(vector), seed);
            const auto t0 = std::chrono::steady_clock::now();
            const auto m = mo::meshBlend(plan);
            const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
            CHECK(m.gridFaces > 1000);
            std::map<std::pair<int, int>, int> edges;
            for (int f = 0; f < m.gridFaces; ++f)
                for (int k = 0; k < 3; ++k) {
                    const int a = m.faces[size_t(f)][size_t(k)], b = m.faces[size_t(f)][size_t((k + 1)%3)];
                    ++edges[{std::min(a, b), std::max(a, b)}];
                }
            for (const auto& [e, n] : edges) CHECK(n == 2);
            // Every part kept on the grid has faces of its own, or sits inside its parent (a short root).
            std::vector<int> faces(plan.parts.size(), 0);
            for (int o : m.owners) ++faces[size_t(o)];
            int bare = 0;
            for (size_t p = 0; p < faces.size(); ++p) bare += faces[p] == 0;
            CHECK(bare*10 <= int(plan.parts.size()));
            bake::Options o;
            o.seed = seed;
            o.blend = true;
            o.live = true;
            const auto r = bake::bake(vector, o);
            const auto again = bake::bake(vector, o);
            CHECK(r.glb == again.glb);
            CHECK(r.stripped == 0 && r.repaired >= 0 && r.faces > 2000);
            if (ms >= 5000*timeScale())
                std::cerr << "morph_blend: " << name << " seed " << seed << " meshed in " << ms << " ms\n";
            CHECK(ms < 5000*timeScale());
            // Game anatomy: the plan's parts keep their order, legs their length and thickness of shank;
            // eyes face each other across the skull; a furred quadruped stands level and gets ears.
            const auto fleshed = mo::fleshOut(plan);
            const std::string kind = name;
            CHECK(fleshed.parts.size() >= plan.parts.size());
            auto axis = [](const mo::Part& p) {
                double l = 0;
                for (size_t k = 0; k + 1 < p.points.size(); ++k) l += mo::norm(mo::sub(p.points[k + 1], p.points[k]));
                return l;
            };
            std::vector<mo::Vec3> eyes;
            double low = INFINITY, high = -INFINITY;
            int ears = 0;
            for (size_t i = 0; i < fleshed.parts.size(); ++i) {
                const auto& b = fleshed.parts[i];
                CHECK(b.points.size() == b.radii.size());
                for (const auto& r : b.radii) CHECK(r[0] > 0 && r[1] > 0);
                if (b.role == "sensor") eyes.push_back(b.points.back());
                if (i >= plan.parts.size()) { CHECK(b.role == "flap" && fleshed.parts[size_t(b.parent)].role == "head"); ++ears; continue; }
                const auto& a = plan.parts[i];
                CHECK(a.role == b.role && a.parent == b.parent);
                if (a.role != "limb") continue;
                CHECK(std::fabs(axis(b) - axis(a)) < 1e-9*axis(a) + 1e-12);
                if (kind == "arthropod" || kind == "bird") CHECK(a.points == b.points && a.radii == b.radii);
                low = std::min(low, b.points.back()[1]), high = std::max(high, b.points.back()[1]);
            }
            if (eyes.size() == 2 && kind != "medusa" && kind != "cephalopod")
                CHECK(std::fabs(eyes[0][0] + eyes[1][0]) < 1e-9 && std::fabs(eyes[0][1] - eyes[1][1]) < 1e-9 && std::fabs(eyes[0][0]) > 0);
            CHECK(ears == (kind == "quadruped" || kind == "hexapod" ? 2 : 0));
            if (ears) CHECK(high - low < .02*axis(fleshed.parts.front()));
            // The muscles fuse into the same closed skin.
            mo::BlendOptions fo;
            fo.flesh = mo::muscles(fleshed);
            fo.sheets = true;
            fo.cells = 120;
            CHECK(fo.flesh.empty() == !(kind == "quadruped" || kind == "hexapod"));
            const auto fm = mo::meshBlend(fleshed, fo);
            std::map<std::pair<int, int>, int> fused;
            for (int f = 0; f < fm.gridFaces; ++f)
                for (int k = 0; k < 3; ++k) {
                    const int a = fm.faces[size_t(f)][size_t(k)], b = fm.faces[size_t(f)][size_t((k + 1)%3)];
                    ++fused[{std::min(a, b), std::max(a, b)}];
                }
            for (const auto& [e, n] : fused) CHECK(n == 2);
            // Levels of detail over the same vertex table.
            o.anatomy = true;
            o.lods = true;
            const auto lod = bake::bake(vector, o);
            CHECK(lod.glb == bake::bake(vector, o).glb);
            CHECK(lod.lodFaces.size() == 2);
            CHECK(lod.lodFaces[0] < lod.faces*2/5 && lod.lodFaces[1] < lod.lodFaces[0] && lod.lodFaces[1] > 50);
            CHECK(lod.glb.find("aiverseLods") != std::string::npos);
            std::printf("morph_blend: %s/%u %d skin + %zu loft faces, %d lofted parts, cell %.1f mm, %.0f ms mesh, %zu clips\n", name, seed,
                        m.gridFaces, m.faces.size() - size_t(m.gridFaces), m.lofted, m.cell*1000, ms, r.clips.size());
        }
    // Two more ways to stand, on bodies the planet model makes (BodyPlan.h): legs out to the sides,
    // and one pair of legs under a level trunk.
    {
        const auto body = [](const char* cover, double pitch, int pairs, int digits) {
            std::string limbs;
            for (int k = 0; k < pairs; ++k) {
                char line[400];
                const bool front = k > 0;
                std::snprintf(line, sizeof line, "%s{\"kind\":\"limb\",\"layout\":\"paired\",\"count\":1,\"position\":%s,\"spacing\":0,"
                    "\"length\":%s,\"width\":0.09,\"depth\":0.1,\"segments\":4,\"yaw\":1.571,\"pitch\":%.3f,\"bend\":%s,\"taper\":0.48,"
                    "\"digits\":%d,\"color\":[0.3,0.2,0.1]}", k ? "," : "", pairs == 1 ? "0.42" : front ? "0.81" : "0.19",
                    pairs == 1 ? "0.65" : "0.35", pitch, front ? "-0.52" : "0.52", front ? digits : 0);
                limbs += line;
            }
            return std::string("{\"version\":\"morphospace/1\",\"plant\":0,\"symmetry\":\"bilateral\",\"segments\":14,\"length\":0.96,\"width\":0.24,"
                "\"depth\":0.2,\"tilt\":0,\"bend\":0,\"taper\":0.78,\"head\":0.23,\"neck\":0.2,\"tail\":0.3,\"cover\":\"") + cover +
                "\",\"color\":[0.4,0.3,0.2],\"accent\":[0.7,0.5,0.3],\"sensors\":2,\"sensorSize\":0.069,\"sensorPosition\":0.91,"
                "\"variation\":0.05,\"appendages\":[" + limbs + "]}";
        };
        struct Case { const char* name; const char* cover; double pitch; int pairs, digits; bool sprawled; int ears; };
        for (const Case& c : {Case{"lizard", "scales", -.7, 2, 3, true, 0}, Case{"newt", "skin", -.7, 2, 0, true, 0},
                              Case{"dragon", "scales", -1.43, 2, 0, false, 0}, Case{"strider", "fur", -1.43, 1, 0, false, 2}}) {
            const auto vector = body(c.cover, c.pitch, c.pairs, c.digits);
            const auto plan = mo::buildPlan(mo::parseTraits(vector), 7), out = mo::fleshOut(plan);
            const auto b = mo::sculpt::read(out);   // the posed body reads as what it was
            CHECK(b.sprawled == c.sprawled && b.upright == !c.sprawled && b.biped == (c.pairs == 1));
            CHECK(!mo::muscles(out).empty());
            int ears = 0, left = 0;
            double low = INFINITY, high = -INFINITY, belly = INFINITY;
            for (size_t k = 0; k < out.parts.front().points.size(); ++k)
                belly = std::min(belly, out.parts.front().points[k][1] - out.parts.front().radii[k][1]);
            for (const auto& p : out.parts) {
                ears += p.role == "flap";
                if (p.role == "digit") CHECK(p.points.front() == out.parts[size_t(p.parent)].points.back());   // claws stay on the foot
                if (p.role != "limb") continue;
                left += p.points.front()[0] < 0;
                CHECK((p.points.front()[0] < 0) == (p.points.back()[0] < 0));
                low = std::min(low, p.points.back()[1]), high = std::max(high, p.points.back()[1]);
            }
            CHECK(ears == c.ears && left == c.pairs);
            CHECK(high - low < .02 && high < belly);   // soles level, the belly off the ground
            bake::Options o;
            o.seed = 7;
            o.blend = o.anatomy = true;
            const auto r = bake::bake(vector, o);
            CHECK(r.glb == bake::bake(vector, o).glb);
            if (r.stripped) std::cerr << "morph_blend: " << c.name << " lost " << r.stripped << " faces\n";
            CHECK(r.stripped == 0 && r.repaired >= 0 && !r.clips.empty());
            std::printf("morph_blend: %s %d faces, %zu clips\n", c.name, r.faces, r.clips.size());
        }
    }
    // Crowns: a branched shrub with small leaves gets clumps; blades, fronds, a cactus and a tree whose
    // leaves already fill its crown keep their own leaves only.
    for (const char* name : {"shrub", "tree", "grass", "fern", "cactus"}) {
        const auto plan = mo::buildPlan(mo::parseTraits(slurp(refs/(std::string(name) + ".json"))), 7);
        mo::TubeMesh t = mo::meshTubes(plan, mo::plantTubes());
        const size_t before = t.faces.size();
        const auto info = mo::addCrown(plan, t, 7);
        const bool want = std::string(name) == "shrub";
        CHECK((info.clumps > 0) == want);
        CHECK((t.faces.size() > before) == want);
        for (size_t f = before; f < t.faces.size(); ++f) CHECK(plan.parts[size_t(t.owners[f])].role == "leaf" || plan.parts[size_t(t.owners[f])].role == "leaflet");
        bake::Options o;
        o.tubes = true; o.crown = true; o.walk = false; o.motion = true;
        const auto r = bake::bake(slurp(refs/(std::string(name) + ".json")), o);
        CHECK(r.glb == bake::bake(slurp(refs/(std::string(name) + ".json")), o).glb);
        std::printf("morph_blend: %s cover %.2f, %d clumps, %d faces\n", name, info.cover, info.clumps, r.faces);
        // Clumps carry their own tint; far levels drop the single leaves.
        if (want) {
            CHECK(info.firstVertex >= 0 && info.tint.size() + size_t(info.firstVertex) == t.positions.size());
            o.lods = true;
            const auto l = bake::bake(slurp(refs/(std::string(name) + ".json")), o);
            CHECK(l.lodFaces.size() == 2 && l.lodFaces[1] < l.faces/5);
        }
    }
    std::printf("morph_blend: ok\n");
    return 0;
} catch (const std::exception& e) {
    std::cerr << "morph_blend: " << e.what() << "\n";
    return 1;
}
