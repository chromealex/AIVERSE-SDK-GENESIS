#pragma once
// Engine-ready finishing of an exported body (docs/export.md): readable names, origin on the
// ground, metadata. Blender, Unity (glTFast) and Unreal (Interchange) all read glTF as metres,
// +Y up and +Z forward, which is exactly the Morphospace frame, so nothing is rotated or scaled;
// what an engine user needs on top of glb.py is names they can bind to and a pivot under the feet.
#include "MorphGlb.h"
#include <map>
#include <set>

namespace aiverse::genesis::morph {

// Readable part names: role, then a running number when the role repeats on that side, then
// _L / _R for parts off the midline (+X is the body's left): body, neck, head, limb0_L, limb0_R, ...
inline std::vector<std::string> partNames(const Plan& plan) {
    std::vector<std::string> out;
    std::map<std::string, int> total, seen;
    auto key = [&](const Part& p) {
        const double x = p.points.empty() ? 0 : p.points[0][0];
        const char* side = x > 1e-6 ? "_L" : x < -1e-6 ? "_R" : "";
        return std::make_pair(p.role.empty() ? std::string("part") : p.role, std::string(side));
    };
    for (const auto& p : plan.parts) { auto [r, s] = key(p); ++total[r + "|" + s]; }
    std::set<std::string> used;
    for (const auto& p : plan.parts) {
        auto [r, s] = key(p);
        const std::string k = r + "|" + s;
        std::string name = r + (total[k] > 1 ? std::to_string(seen[k]++) : "") + s;
        for (std::string base = name; !used.insert(name).second;) name = base + "_" + p.id;
        out.push_back(name);
    }
    return out;
}

// One unique name per bone: <part name>_<joint index along the part>; the skeleton root is "root".
inline std::vector<std::string> boneNames(const Plan& plan, const Skin& skin) {
    const auto parts = partNames(plan);
    std::vector<std::string> out(skin.bones.size());
    std::vector<int> along(plan.parts.size(), 0);
    std::set<std::string> used;
    for (size_t i = 0; i < skin.bones.size(); ++i) {
        const auto& b = skin.bones[i];
        const bool known = b.part >= 0 && b.part < (int)plan.parts.size();
        std::string name = i == 0 ? "root" : known ? parts[b.part] + "_" + std::to_string(along[b.part]) : "joint" + std::to_string(i);
        if (known && i) ++along[b.part];
        for (std::string base = name; !used.insert(name).second;) name = base + "_" + std::to_string(i);
        out[i] = name;
    }
    return out;
}

// Move the body up by -lowest vertex height, so the rest pose stands on y = 0 with the origin
// between the feet (on the axis of the plan). Bones, inverse binds (pivots) and root translation
// keys move with it. Returns the offset applied (metres).
inline double groundOrigin(Surface& surface, Skin& skin, std::vector<AnimClip>& clips) {
    double lowest = INFINITY;
    for (const auto& p : surface.positions) lowest = std::min(lowest, p[1]);
    require(std::isfinite(lowest), "empty surface");
    const double dy = -lowest;
    for (auto& p : surface.positions) p[1] = f32(p[1] + dy);
    std::vector<char> root(skin.bones.size(), 0);
    for (size_t i = 0; i < skin.bones.size(); ++i) {
        auto& b = skin.bones[i];
        b.pivot[1] = f32(b.pivot[1] + dy);
        if (b.parent < 0) b.translation[1] += dy, root[i] = 1;
    }
    for (auto& c : clips)
        for (auto& [bone, keys] : c.translations)
            if (bone >= 0 && bone < (int)root.size() && root[bone])
                for (auto& k : keys) k[1] += dy;
    return dy;
}

}  // namespace aiverse::genesis::morph
