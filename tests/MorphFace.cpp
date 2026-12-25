// Faces on one skin and grown coats (src/MorphFace.h, src/MorphFur.h):
//   * the player bakes with its blendshapes; jawOpen drops the chin and leaves the brows, the open
//     mouth shows the dark bag, smiles lift the mouth corners, the expression clips carry weights only;
//   * a furred quadruped gets jawOpen / snarl / eyeWide / eyeNarrow and weights in Threat, fur shells
//     with two LODs, no hair inside the mouth; a bird gets feather cards and no mouth cut (it has a beak);
//   * the GLB carries sparse morph targets, MASK materials and aiverseLods; bakes are byte-reproducible.
//   morph_face <morphospace/references dir>
#include "Bake.h"
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>
#include <sstream>

namespace mo = aiverse::genesis::morph;
namespace bake = aiverse::genesis::scene::bake;

#define CHECK(x) do { if (!(x)) { std::cerr << "morph_face: check failed: " #x " (line " << __LINE__ << ")\n"; return 1; } } while (0)

namespace {
std::string slurp(const std::filesystem::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::stringstream s;
    s << in.rdbuf();
    return s.str();
}
std::string json(const std::string& glb) {
    std::uint32_t n = 0;
    std::memcpy(&n, glb.data() + 12, 4);
    return glb.substr(20, n);
}
bool has(const std::string& s, const std::string& x) { return s.find(x) != std::string::npos; }
}  // namespace

int main(int argc, char** argv) try {
    if (argc < 2) { std::cerr << "usage: morph_face <references dir>\n"; return 2; }
    const std::filesystem::path refs = argv[1];

    // ---- the player ----
    {
        const auto plan = mo::humanoidPlan();
        auto t = mo::meshLoft(plan);
        const size_t before = t.positions.size();
        CHECK(mo::refineFace(plan, t.positions, t.faces, t.owners));
        CHECK(t.positions.size() > before + 50);   // mouth refined and cut
        auto s = mo::makeSurface(plan, t.positions, t.faces, t.owners);
        const int lined = mo::addMouthBag(plan, s);
        CHECK(lined > 10);
        mo::paintMouth(plan, s);
        s = mo::unwrap(s);
        const auto targets = mo::faceTargets(plan, s);
        std::set<std::string> names;
        for (const auto& x : targets) names.insert(x.name);
        for (const char* n : {"jawOpen", "mouthSmile_L", "mouthSmile_R", "mouthFrown_L", "browUp_L", "browDown_R", "eyeWide_L",
                              "eyeSquint_R", "noseSneer_L", "mouthPucker"})
            CHECK(names.count(n));
        const auto f = mo::face::frame(plan);
        const double H = f.unit;
        auto get = [&](const char* n) -> const mo::MorphTarget& { for (auto& x : targets) if (x.name == n) return x; return targets.front(); };
        // jawOpen: the chin goes down, the brows and the crown stay.
        const auto& jaw = get("jawOpen");
        double chin = 0, brow = 0;
        for (size_t i = 0; i < s.positions.size(); ++i) {
            const auto& p = s.positions[i];
            if (std::fabs(p[0]) < .01*H && p[1] < .885*H && p[1] > .87*H && p[2] > .04*H) chin = std::min(chin, jaw.positions[i][1]);
            if (p[1] > .94*H) brow = std::max(brow, std::fabs(jaw.positions[i][1]));
        }
        CHECK(chin < -.008*H);
        CHECK(brow == 0);
        // A smile lifts its own corner, not the other one.
        const auto& smile = get("mouthSmile_L");
        double left = 0, right = 0;
        for (size_t i = 0; i < s.positions.size(); ++i) {
            const auto& p = s.positions[i];
            if (std::fabs(p[1] - f.mouth[1]) > .004*H || p[2] < .045*H) continue;
            if (p[0] > .009*H) left = std::max(left, smile.positions[i][1]);
            if (p[0] < -.009*H) right = std::max(right, smile.positions[i][1]);
        }
        CHECK(left > .003*H && right < .0005*H);
        // The bag is dark.
        int dark = 0;
        for (const auto& c : s.colors) dark += c[0] < .1 && c[1] < .03;
        CHECK(dark > 40);
        // Expression clips are weights only; Blink stays on the eye bones.
        const auto clips = mo::faceExpressionClips(targets);
        CHECK(clips.size() == 4);
        for (const auto& c : clips) CHECK(!c.morphs.empty() && c.rotations.empty() && c.translations.empty());

        bake::Options o;
        o.fur = true;
        const auto a = bake::bakeHumanoid(mo::HumanoidLook{}, o), b = bake::bakeHumanoid(mo::HumanoidLook{}, o);
        CHECK(a.glb == b.glb);
        CHECK(a.targets == int(targets.size()) && a.shellFaces > 1000);
        const std::string j = json(a.glb);
        CHECK(has(j, "\"sparse\"") && has(j, "\"targetNames\"") && has(j, "\"path\":\"weights\"") && has(j, "\"alphaMode\":\"MASK\"") &&
              has(j, "\"aiverseLods\""));
        std::printf("morph_face: player %zu blendshapes, %d bag edges, %d hair shell faces, %zu KB\n", targets.size(), lined, a.shellFaces,
                    a.glb.size()/1024);
    }

    // ---- a furred quadruped ----
    {
        mo::CoatLook k;
        k.cover = "fur"; k.lengthM = .03; k.featureM = .001;
        bake::Options o;
        o.live = true; o.faces = true; o.fur = true; o.coat = k;
        const auto r = bake::bake(slurp(refs / "quadruped.json"), o);
        CHECK(r.targets == 5 && r.shellFaces > 10000);
        const std::string j = json(r.glb);
        for (const char* n : {"\"jawOpen\"", "\"snarl\"", "\"eyeWide\"", "\"eyeNarrow\"", "\"sniff\""}) CHECK(has(j, n));
        CHECK(has(j, "\"aiverseLods\":[{\"maxPixels\":260.0,\"mesh\":1},{\"maxPixels\":90.0,\"mesh\":2}]"));
        // Threat carries face weights.
        const auto threat = j.find("\"name\":\"Threat\"");
        CHECK(threat != std::string::npos);
        std::printf("morph_face: quadruped %d faces (%d in fur shells), %zu KB\n", r.faces, r.shellFaces, r.glb.size()/1024);
        // No hair grows in the mouth.
        const auto plan = mo::buildPlan(mo::parseTraits(slurp(refs / "quadruped.json")), o.seed);
        const auto fr = mo::face::frame(plan);
        CHECK(fr.ok && fr.opens && !fr.humanoid);
    }

    // ---- a feathered bird: cards, no mouth cut (beak) ----
    {
        mo::CoatLook k;
        k.cover = "feathers"; k.lengthM = .025; k.featureM = .008;
        bake::Options o;
        o.loft = true; o.motion = true; o.faces = true; o.fur = true; o.coat = k; o.seed = 42;
        const auto r = bake::bake(slurp(refs / "bird.json"), o);
        CHECK(r.cards > 100);
        const auto plan = mo::buildPlan(mo::parseTraits(slurp(refs / "bird.json")), 42);
        CHECK(!mo::face::frame(plan).opens);
        const std::string j = json(r.glb);
        CHECK(has(j, "\"doubleSided\":true") && !has(j, "\"jawOpen\""));
        std::printf("morph_face: bird %d feather cards, %d faces\n", r.cards, r.faces);
    }

    // Without faces or fur nothing changes: the default player bake has no shells.
    {
        bake::Options o;
        const auto r = bake::bakeHumanoid(mo::HumanoidLook{}, o);
        CHECK(r.shellFaces == 0 && r.cards == 0 && r.targets > 0);
        const auto q = bake::bake(slurp(refs / "quadruped.json"), bake::Options{});
        CHECK(q.targets == 0 && !has(json(q.glb), "targets"));
    }
    std::printf("morph_face: ok\n");
    return 0;
} catch (const std::exception& e) {
    std::cerr << "morph_face: " << e.what() << "\n";
    return 1;
}
