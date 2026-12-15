#pragma once
// Morphospace skeleton -> procedural gait (src/Gait.h) -> GLB clips.
// Morphospace axes: +Z forward, +Y up, +X left. Gait: +X forward, +Y up,
// +Z right. The map gait = (z, y, -x) is a rotation, so quaternion and
// translation keys convert exactly: plan = (-gz, gy, gx).
#include "Gait.h"
#include "MorphGlb.h"
#include <optional>

namespace aiverse::genesis::morph {

struct GaitBinding {
    gait::Rig rig;
    std::vector<int> bones;  // gait bone -> skeleton bone
    std::vector<int> legParts;
};

inline gait::double3 toGait(const Vec3& p) { return {p[2], p[1], -p[0]}; }

// Walking legs: limb parts that point down and whose tip reaches the ground
// (within 35 % of the hip height above the lowest tip). A single digit at the
// end of a limb (a foot) extends the chain, so the toe is the contact point
// and the gait rolls heel to toe. Chains longer than 7 joints keep 7 evenly
// spaced joints; skipped joints stay at rest in the GLB.
inline std::optional<GaitBinding> bindGait(const Plan& plan, const Skin& skin) {
    struct Limb {
        int part;
        std::vector<int> bones;
        double hip, tip;
    };
    std::vector<Limb> limbs;
    double ground = INFINITY;
    for (int i = 0; i < (int)plan.parts.size(); ++i) {
        auto& p = plan.parts[i];
        if (p.role != "limb") continue;
        Limb limb{i, skin.partBones[i], p.points.front()[1], p.points.back()[1]};
        std::vector<int> feet;
        for (int c = 0; c < (int)plan.parts.size(); ++c)
            if (plan.parts[c].parent == i && plan.parts[c].role == "digit" && plan.parts[c].points.front() == p.points.back())
                feet.push_back(c);
        if (feet.size() == 1) {
            for (int j : skin.partBones[feet[0]])
                if (skin.bones[j].pivot != skin.bones[limb.bones.back()].pivot) limb.bones.push_back(j);
            limb.tip = plan.parts[feet[0]].points.back()[1];
        }
        if (limb.bones.size() < 3 || limb.tip >= limb.hip) continue;
        ground = std::min(ground, limb.tip);
        limbs.push_back(limb);
    }
    GaitBinding b;
    std::vector<char> dropped(skin.bones.size(), 0);
    std::vector<std::vector<int>> chains;
    for (auto& limb : limbs) {
        if (limb.tip - ground > .35*(limb.hip - ground)) continue;
        // A leg must not hang from another leg (gait rule).
        bool nested = false;
        for (int q = plan.parts[limb.part].parent; q >= 0; q = plan.parts[q].parent)
            nested |= std::find(b.legParts.begin(), b.legParts.end(), q) != b.legParts.end();
        if (nested) continue;
        std::vector<int> all;
        // Two joints at one point (a foot digit rooted on a tiny last leg segment, red-star flyers)
        // would give the gait solver a zero-length segment: keep the first, the other stays at rest.
        for (int j : limb.bones)
            if (all.empty() || norm(sub(skin.bones[j].pivot, skin.bones[all.back()].pivot)) > 2e-6) all.push_back(j);
        if (all.size() < 3) continue;
        // A hip segment out of the leg's bend plane (the plan sends it along the
        // body normal, off the detail rays) is a rigid coxa: the IK chain starts
        // at the next joint, so its bend plane is the leg's own.
        if (all.size() >= 4) {
            auto at = [&](size_t k) { return skin.bones[all[k]].pivot; };
            Vec3 hip = sub(at(1), at(0)), bend = cross(sub(at(2), at(1)), sub(at(all.size() - 1), at(1)));
            double hn = norm(hip), bn = norm(bend);
            if (hn > 0 && bn > 1e-12*hn*hn && std::fabs(dot(hip, bend)) > .5*hn*bn) all.erase(all.begin());
        }
        std::vector<int> chain;
        size_t n = all.size(), keep = std::min<size_t>(n, 7);
        for (size_t k = 0; k < keep; ++k) chain.push_back(all[(k*(n - 1) + (keep - 1)/2)/(keep - 1)]);
        // Every joint between the chain's hip and tip that the chain skips stays at rest.
        for (int j = chain.back(); j != chain.front(); j = skin.bones[j].parent)
            if (std::find(chain.begin(), chain.end(), j) == chain.end()) dropped[j] = 1;
        b.legParts.push_back(limb.part);
        chains.push_back(chain);
    }
    if (chains.size() < 2 || chains.size() > 16) return std::nullopt;
    std::vector<int> index(skin.bones.size(), -1);
    for (int j = 0; j < (int)skin.bones.size(); ++j) {
        if (dropped[j]) continue;
        int parent = skin.bones[j].parent;
        while (parent >= 0 && dropped[parent]) parent = skin.bones[parent].parent;
        gait::Bone bone;
        bone.name = "j" + std::to_string(j);
        bone.parent = parent >= 0 ? index[parent] : -1;
        bone.rest = toGait(skin.bones[j].pivot);
        index[j] = (int)b.rig.bones.size();
        b.rig.bones.push_back(bone);
        b.bones.push_back(j);
    }
    for (auto& chain : chains) {
        std::vector<int> leg;
        for (int j : chain) leg.push_back(index[j]);
        b.rig.legs.push_back(leg);
    }
    b.rig.body = 0;
    auto first = [&](const char* role) {
        for (int i = 0; i < (int)plan.parts.size(); ++i)
            if (plan.parts[i].role == role && !skin.partBones[i].empty()) {
                int g = index[skin.partBones[i].front()];
                if (g > 0) return g;
            }
        return -1;
    };
    b.rig.head = first("head");
    b.rig.tail = first("tail");
    if (b.rig.tail == b.rig.head) b.rig.tail = -1;
    return b;
}

// gait::Clip (integer keys, gait frame) -> GLB clip on skeleton bones.
inline AnimClip toAnim(const gait::Clip& clip, const GaitBinding& b) {
    AnimClip out;
    out.name = clip.name;
    for (auto t : clip.timesUs) out.times.push_back((double)t*1e-6);
    for (auto& [bone, keys] : clip.translations) {
        std::vector<Vec3> v;
        for (auto& k : keys) v.push_back({-(double)k[2]*1e-6, (double)k[1]*1e-6, (double)k[0]*1e-6});
        out.translations.push_back({b.bones[bone], v});
    }
    for (auto& [bone, keys] : clip.rotations) {
        std::vector<Vec4> v;
        for (auto& k : keys) {
            double q[4] = {-(double)k[2], (double)k[1], (double)k[0], (double)k[3]};
            double n = std::sqrt(q[0]*q[0] + q[1]*q[1] + q[2]*q[2] + q[3]*q[3]);
            require(std::fabs(n*1e-6 - 1) < .01, "rotation keys are not unit quaternions");
            v.push_back({q[0]/n, q[1]/n, q[2]/n, q[3]/n});
        }
        out.rotations.push_back({b.bones[bone], v});
    }
    return out;
}

}  // namespace aiverse::genesis::morph
