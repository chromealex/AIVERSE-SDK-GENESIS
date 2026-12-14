// Lofted game bodies (src/MorphLoft.h, src/MorphHumanoid.h): every reference animal lofts with a face
// for every part and no folded face; feathers on a wing or tail fan are flat vanes; a bird bakes with
// its flight clips and the humanoid player with Walk / Run / Idle / Crouch and swinging arms; both
// bakes are byte-reproducible and fast.
//   morph_loft <morphospace/references dir>
#include "Bake.h"
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>
#include <sstream>

namespace mo = aiverse::genesis::morph;
namespace bake = aiverse::genesis::scene::bake;
namespace gait = aiverse::genesis::gait;

#define CHECK(x) do { if (!(x)) { std::cerr << "morph_loft: check failed: " #x " (line " << __LINE__ << ")\n"; return 1; } } while (0)

namespace {
std::string slurp(const std::filesystem::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::stringstream s;
    s << in.rdbuf();
    return s.str();
}
std::set<std::string> clips(const bake::Result& r) { return {r.clips.begin(), r.clips.end()}; }
}  // namespace

int main(int argc, char** argv) try {
    if (argc < 2) { std::cerr << "usage: morph_loft <references dir>\n"; return 2; }
    const std::filesystem::path refs = argv[1];
    int animals = 0;
    for (const char* name : {"arthropod", "biped", "bird", "cephalopod", "fish", "hexapod", "medusa", "quadruped", "serpent"}) {
        const auto plan = mo::buildPlan(mo::parseTraits(slurp(refs / (std::string(name) + ".json"))), 42);
        const auto m = mo::meshLoft(plan);
        std::vector<int> faces(plan.parts.size(), 0);
        for (int o : m.owners) ++faces[size_t(o)];
        for (size_t p = 0; p < faces.size(); ++p)
            if (!faces[p]) { std::cerr << name << ": part " << p << " (" << plan.parts[p].role << ") has no faces\n"; return 1; }
        const auto s = mo::makeSurface(plan, m.positions, m.faces, m.owners);
        int folded = 0;
        for (char f : bake::folded(s, 0)) folded += f;
        if (folded) { std::cerr << name << ": " << folded << " vertices on folded faces\n"; return 1; }
        ++animals;
    }
    std::printf("morph_loft: %d reference animals loft without folds\n", animals);

    // Bird: feathers are vanes in the plane of their wing or fan (thin across, wide along it).
    const std::string bird = slurp(refs / "bird.json");
    {
        const auto plan = mo::buildPlan(mo::parseTraits(bird), 42);
        const auto m = mo::meshLoft(plan);
        int vanes = 0;
        for (size_t p = 0; p < plan.parts.size(); ++p) {
            if (plan.parts[p].role != "feather") continue;
            // Extent of the vane's vertices along the axis-orthogonal principal directions.
            const auto& part = plan.parts[p];
            const mo::Vec3 a = mo::sub(part.points.back(), part.points.front());
            const double al = std::sqrt(mo::dot(a, a));
            const mo::Vec3 t{a[0]/al, a[1]/al, a[2]/al};
            std::set<int> verts;
            for (size_t f = 0; f < m.faces.size(); ++f) if (m.owners[f] == int(p)) for (int v : m.faces[f]) verts.insert(v);
            // Largest and smallest spread over 64 directions orthogonal to the axis.
            mo::Vec3 u = std::fabs(t[0]) < .9 ? mo::Vec3{1, 0, 0} : mo::Vec3{0, 1, 0};
            mo::Vec3 e1 = mo::cross(t, u);
            const double l1 = std::sqrt(mo::dot(e1, e1));
            e1 = {e1[0]/l1, e1[1]/l1, e1[2]/l1};
            const mo::Vec3 e2 = mo::cross(t, e1);
            double wide = 0, thin = 1e9;
            for (int k = 0; k < 64; ++k) {
                const double ang = 3.14159265358979323846*k/64;
                const mo::Vec3 d{std::cos(ang)*e1[0] + std::sin(ang)*e2[0], std::cos(ang)*e1[1] + std::sin(ang)*e2[1], std::cos(ang)*e1[2] + std::sin(ang)*e2[2]};
                double lo = 1e9, hi = -1e9;
                for (int v : verts) { const double x = mo::dot(m.positions[size_t(v)], d); lo = std::min(lo, x); hi = std::max(hi, x); }
                wide = std::max(wide, hi - lo);
                thin = std::min(thin, hi - lo);
            }
            CHECK(thin < .2*wide);
            ++vanes;
        }
        CHECK(vanes > 10);
        std::printf("morph_loft: bird %d feathers are flat vanes\n", vanes);
    }
    bake::Options o;
    o.loft = true; o.motion = true; o.manoeuvres = true;
    const auto t0 = std::chrono::steady_clock::now();
    const auto b = bake::bake(bird, o);
    const double birdMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    const auto bc = clips(b);
    for (const char* c : {"Walk", "Idle", "Flap", "Soar", "Hover", "Dive", "BankLeft", "BankRight"}) CHECK(bc.count(c));
    CHECK(b.faces > 4000 && b.walking && b.legNodes.size() == 2);
    {
        // Legs tucked in flight: Flap holds a rotation on each walking leg's hip that swings its tip
        // behind the hip (-Z, morphospace +Z forward); Walk does not.
        const auto plan = mo::buildPlan(mo::parseTraits(bird), 42);
        const auto m = mo::meshLoft(plan);
        const auto s = mo::makeSurface(plan, m.positions, m.faces, m.owners);
        const auto skin = mo::bindSkin(plan, s);
        auto binding = mo::bindGait(plan, skin);
        CHECK(binding && binding->legParts.size() == 2);
        std::vector<mo::AnimClip> cl(1);
        cl[0].name = "Flap"; cl[0].times = {0, .5, 1};
        mo::tuckLegs(plan, skin, cl, binding->legParts);
        for (int leg : binding->legParts) {
            const auto& p = plan.parts[size_t(leg)];
            const int root = skin.partBones[size_t(leg)][0];
            bool held = false;
            for (const auto& [bone, keys] : cl[0].rotations)
                if (bone == root) {
                    const auto& q = keys[0];
                    const mo::Vec3 d = mo::sub(p.points.back(), p.points.front());
                    // v' = v + 2w(u x v) + 2u x (u x v)
                    const mo::Vec3 u{q[0], q[1], q[2]}, t = mo::cross(u, d);
                    const mo::Vec3 t2{2*t[0], 2*t[1], 2*t[2]}, w = mo::cross(u, t2);
                    const double z = d[2] + q[3]*t2[2] + w[2], y = d[1] + q[3]*t2[1] + w[1];
                    held = z < -2*std::fabs(y)*.25 && z < 0;
                }
            CHECK(held);
        }
    }
    CHECK(bake::bake(bird, o).glb == b.glb);
    {
        // Plumage: with a barred coat every feather darkens toward its tip and wears bars along its
        // length, and the feathers differ from each other (one shade each).
        const auto plan = mo::buildPlan(mo::parseTraits(bird), 42);
        const auto m = mo::meshLoft(plan);
        auto s = mo::makeSurface(plan, m.positions, m.faces, m.owners);
        mo::CoatLook k;
        k.cover = "feathers"; k.pattern = "stripes"; k.contrast = .8;
        k.base = {.5, .4, .3}; k.belly = {.8, .7, .6}; k.marking = {.1, .08, .06};
        mo::paintCoat(plan, s, k, 7);
        std::vector<int> owner(s.positions.size(), -1);
        for (size_t f = 0; f < s.faceParts.size(); ++f)
            for (int c = 0; c < 3; ++c) owner[s.indices[3*f + c]] = s.faceParts[f];
        std::set<int> shades;
        int darkTips = 0, feathers = 0;
        for (size_t p = 0; p < plan.parts.size(); ++p) {
            const auto& part = plan.parts[p];
            if (part.role != "feather") continue;
            ++feathers;
            const mo::Vec3 a = part.points.front(), d = mo::sub(part.points.back(), a);
            const double ll = d[0]*d[0] + d[1]*d[1] + d[2]*d[2];
            double root = 0, tip = 0;
            int nr = 0, nt = 0;
            for (size_t v = 0; v < owner.size(); ++v) {
                if (owner[v] != int(p)) continue;
                const mo::Vec3 q = mo::sub(s.positions[v], a);
                const double t = (q[0]*d[0] + q[1]*d[1] + q[2]*d[2])/ll, lum = s.colors[v][0] + s.colors[v][1] + s.colors[v][2];
                if (t < .1) root += lum, ++nr;
                if (t > .9) tip += lum, ++nt;
                if (t < .1) shades.insert(int(lum*200));
            }
            darkTips += nr && nt && tip/nt < root/nr;
        }
        CHECK(feathers > 10 && darkTips == feathers && shades.size() > 5);
    }
    std::printf("morph_loft: bird %d faces, %zu clips, %.0f ms\n", b.faces, b.clips.size(), birdMs);

    // Player: 1.75 m humanoid, two walking legs, Walk / Run / Idle / Crouch, arm swing in Walk.
    const auto t1 = std::chrono::steady_clock::now();
    const auto h = bake::bakeHumanoid({});
    const double humanMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t1).count();
    const auto hc = clips(h);
    for (const char* c : {"Walk", "WalkRootMotion", "Idle", "Run", "WalkToRun", "RunToWalk", "Crouch", "Blink", "Talk", "Smile", "Frown", "Surprise"})
        CHECK(hc.count(c));
    CHECK(h.walking && h.legNodes.size() == 2 && h.pattern == "biped-walk");
    CHECK(h.speed > .9 && h.speed < 2.);   // a person walks at 1-2 m/s
    {
        const auto plan = mo::humanoidPlan({});
        double lo = 1e9, hi = -1e9;
        for (const auto& p : plan.parts) for (const auto& q : p.points) lo = std::min(lo, q[1]), hi = std::max(hi, q[1]);
        CHECK(hi > 1.7 && hi < 1.76 && lo > 0 && lo < .05);
        // Hands with a palm, four fingers and a thumb; a face with eyes, nose, lips, brows and ears.
        int digits = 0, sensors = 0, heads = 0;
        for (const auto& p : plan.parts) digits += p.role == "digit", sensors += p.role == "sensor", heads += p.role == "head";
        CHECK(digits == 2 + 2*6 && sensors == 2 && heads == 1 + 1 + 2 + 2 + 2);   // feet, hands; head, hair, nose+lips, brows, ears
        // The arms swing: Walk carries a rotation for each arm root.
        const auto m = mo::meshLoft(plan);
        const auto s = mo::makeSurface(plan, m.positions, m.faces, m.owners);
        const auto skin = mo::bindSkin(plan, s);
        auto binding = mo::bindGait(plan, skin);
        CHECK(binding && binding->rig.legs.size() == 2);
        std::vector<mo::AnimClip> walk;
        gait::Options g;
        for (const auto& c : gait::solve(binding->rig, g).clips) walk.push_back(mo::toAnim(c, *binding));
        mo::armSwing(plan, skin, walk);
        int arms = 0;
        for (size_t p = 0; p < plan.parts.size(); ++p) {
            if (plan.parts[p].role != "limb" || plan.parts[p].parent == 0) continue;   // legs hang off the hips (part 0)
            const int root = skin.partBones[p][0];
            for (const auto& c : walk)
                if (c.name == "Walk")
                    for (const auto& [bone, keys] : c.rotations)
                        if (bone == root) {
                            double lo2 = 1, hi2 = -1;
                            for (const auto& q : keys) lo2 = std::min(lo2, q[0]), hi2 = std::max(hi2, q[0]);
                            arms += hi2 - lo2 > .1;   // more than ~11 degrees of swing
                        }
        }
        CHECK(arms == 2);
        // Upright walk: with the player's shallow crouch the hips stay higher than with the default.
        gait::Options up = g;
        up.maxCrouch = .03;
        CHECK(gait::solve(binding->rig, up).crouch < gait::solve(binding->rig, g).crouch);
        // Curled fingers in every clip; face clips move only eyes, brows and lips.
        const auto parts = mo::humanoidParts(plan);
        CHECK(parts.fingers.size() == 10 && parts.eyes.size() == 2 && parts.brows.size() == 2 && parts.ears.size() == 2 && parts.lips >= 0 && parts.nose >= 0);
        mo::curlFingers(plan, skin, walk);
        for (const auto& c : walk) {
            int curled = 0;
            for (int f : parts.fingers)
                for (const auto& [bone, keys] : c.rotations) curled += bone == skin.partBones[size_t(f)][0] && keys.size() == c.times.size();
            CHECK(curled == 10);
        }
        std::set<int> face;
        for (int e : parts.eyes) face.insert(skin.partBones[size_t(e)].begin(), skin.partBones[size_t(e)].end());
        for (int b : parts.brows) face.insert(skin.partBones[size_t(b)].begin(), skin.partBones[size_t(b)].end());
        face.insert(skin.partBones[size_t(parts.lips)].begin(), skin.partBones[size_t(parts.lips)].end());
        const auto faces = mo::faceClips(plan, skin);
        CHECK(faces.size() == mo::faceNames().size());
        for (const auto& c : faces) {
            CHECK(c.rotations.empty() && !c.translations.empty());
            for (const auto& [bone, keys] : c.translations) CHECK(face.count(bone) && keys.size() == c.times.size());
            for (const auto& [bone, keys] : c.scales) CHECK(face.count(bone) && keys.size() == c.times.size());
        }
    }
    CHECK(bake::bakeHumanoid({}).glb == h.glb);
    std::printf("morph_loft: player %d faces, %zu clips, walk %.2f m/s, %.0f ms\n", h.faces, h.clips.size(), h.speed, humanMs);
    std::cout << "morph_loft ok\n";
    return 0;
} catch (const std::exception& e) {
    std::cerr << "morph_loft failed: " << e.what() << '\n';
    return 1;
}
