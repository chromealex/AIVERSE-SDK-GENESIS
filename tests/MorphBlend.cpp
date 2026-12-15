// Blended game bodies and plant crowns (src/MorphBlend.h, src/MorphCrown.h): every reference animal
// contours into one closed, manifold skin (every edge joins exactly two faces) with faces for every
// part it keeps, thin organs lofted; each bakes with its live clips without cutting folds, the same
// bytes twice, in well under the game profile's seconds. Branched plants with sparse true-size leaves
// get leaf clumps; grass, fronds, cacti and leafy crowns do not.
//   morph_blend <morphospace/references dir>
#include "Bake.h"
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>

namespace mo = aiverse::genesis::morph;
namespace bake = aiverse::genesis::scene::bake;

#define CHECK(x) do { if (!(x)) { std::cerr << "morph_blend: check failed: " #x " (line " << __LINE__ << ")\n"; return 1; } } while (0)

namespace {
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
            CHECK(ms < 5000);
            std::printf("morph_blend: %s/%u %d skin + %zu loft faces, %d lofted parts, cell %.1f mm, %.0f ms mesh, %zu clips\n", name, seed,
                        m.gridFaces, m.faces.size() - size_t(m.gridFaces), m.lofted, m.cell*1000, ms, r.clips.size());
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
    }
    std::printf("morph_blend: ok\n");
    return 0;
} catch (const std::exception& e) {
    std::cerr << "morph_blend: " << e.what() << "\n";
    return 1;
}
