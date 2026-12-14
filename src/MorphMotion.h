#pragma once
// Morphospace skeleton -> procedural clips for bodies and organs that do not
// walk (walking legs get theirs from MorphGait.h):
//
//   Swim     tentacles and fins wave, a finned body undulates from head to tail
//   Slither  a limbless body throws one and a half lateral waves along itself
//   Flap     wings beat about the body axis
//   Glide    flank membranes held out, flutter at the trailing edge, tail steers
//   Snap     snap-trap lobes shut fast and reopen slowly
//   Sway     plant stems, leaves and pitchers bend in the wind
//
// Clips are chosen by the organs a plan has (part roles), never by a name.
// Rest joints have identity rotation, so a key is the joint's rotation about
// its own pivot; a wave is one rotation shifted in phase along a part's chain.
// The axis of a joint is the "lift" axis cross(direction, up): a positive
// angle raises the part, so paired organs mirror without a sign.
#include "MorphGlb.h"
#include "MorphRig.h"
#include <map>

namespace aiverse::genesis::morph {

struct MotionOptions {
    double cycle = 1.2;  // seconds per loop
    int frames = 24;     // keys per loop (the last repeats the first)
};

namespace motion {
inline double norm(const Vec3& a) { return std::sqrt(a[0]*a[0] + a[1]*a[1] + a[2]*a[2]); }
inline Vec3 cross3(const Vec3& a, const Vec3& b) {
    return {a[1]*b[2] - a[2]*b[1], a[2]*b[0] - a[0]*b[2], a[0]*b[1] - a[1]*b[0]};
}
inline Vec3 unit(const Vec3& a) {
    double n = norm(a);
    return n > 1e-12 ? Vec3{a[0]/n, a[1]/n, a[2]/n} : Vec3{0., 0., 0.};
}
inline Vec4 rotation(const Vec3& axis, double angle) {
    double s = std::sin(angle/2);
    return {axis[0]*s, axis[1]*s, axis[2]*s, std::cos(angle/2)};
}
// Rotation that raises a joint pointing along `dir`; horizontal for vertical parts.
inline Vec3 lift(const Vec3& dir) {
    Vec3 a = cross3(dir, {0., 1., 0.});
    if (norm(a) < 1e-6*std::max(norm(dir), 1e-300)) a = cross3(dir, {1., 0., 0.});
    return unit(a);
}

// Keys of one clip, at most one channel per joint (the first organ that claims it).
struct Builder {
    const Skin& skin;
    MotionOptions opt;
    std::map<int, std::vector<Vec4>> keys;

    double time(int k) const { return opt.cycle*k/opt.frames; }
    // Joints of a part in axis order and the direction of each (towards the next joint).
    std::vector<std::pair<int, Vec3>> chain(int part) const {
        const auto& bones = skin.partBones[part];
        std::vector<std::pair<int, Vec3>> out;
        for (size_t k = 0; k + 1 < bones.size(); ++k) {
            Vec3 d = sub(skin.bones[bones[k+1]].pivot, skin.bones[bones[k]].pivot);
            if (norm(d) > 0) out.push_back({bones[k], unit(d)});
        }
        return out;
    }
    // angle(joint index along the chain, chain length, phase 0..1) -> radians.
    template <class F>
    void rotate(int bone, const Vec3& axis, F angle) {
        if (keys.count(bone) || norm(axis) == 0) return;
        std::vector<Vec4> v;
        for (int k = 0; k <= opt.frames; ++k) v.push_back(rotation(axis, angle((double)k/opt.frames)));
        keys[bone] = std::move(v);
    }
    template <class F>
    void wave(int part, F angle, bool lateral = false) {
        auto c = chain(part);
        for (size_t k = 0; k < c.size(); ++k) {
            Vec3 axis = lateral ? Vec3{0., 1., 0.} : lift(c[k].second);
            if (lateral && std::fabs(c[k].second[1]) > .95) axis = lift(c[k].second);
            rotate(c[k].first, axis, [&](double t) { return angle((int)k, (int)c.size(), t); });
        }
    }
    AnimClip clip(const std::string& name) const {
        AnimClip out;
        out.name = name;
        for (int k = 0; k <= opt.frames; ++k) out.times.push_back(time(k));
        for (auto& [bone, v] : keys) out.rotations.push_back({bone, v});
        return out;
    }
};
}  // namespace motion

// Clips for every non-walking organ group the plan has. `walking` lists parts
// already animated by the gait (they are left alone).
inline std::vector<AnimClip> motionClips(const Plan& plan, const Skin& skin, const MotionOptions& opt = {},
                                         const std::vector<int>& walking = {}) {
    using motion::Builder;
    const double TAU_ = 2*PI;
    auto has = [&](std::initializer_list<const char*> roles) {
        for (auto& p : plan.parts)
            for (auto* r : roles)
                if (p.role == r) return true;
        return false;
    };
    auto each = [&](std::initializer_list<const char*> roles, auto fn) {
        for (int i = 0; i < (int)plan.parts.size(); ++i) {
            if (std::find(walking.begin(), walking.end(), i) != walking.end()) continue;
            for (auto* r : roles)
                if (plan.parts[i].role == r) { fn(i); break; }
        }
    };
    std::vector<AnimClip> clips;
    const bool animal = has({"body"});
    const bool limbs = has({"limb"}), fins = has({"fin"}), arms = has({"tentacle"});

    if (animal && (fins || arms)) {
        Builder b{skin, opt, {}};
        // Tentacles: a travelling wave, stronger towards the tip.
        each({"tentacle"}, [&](int i) {
            b.wave(i, [&](int k, int n, double t) { return .32*(.35 + .65*k/std::max(n - 1, 1))*std::sin(TAU_*t - .7*k); });
        });
        // Fins flutter; an unlegged finned body and its tail undulate sideways.
        each({"fin"}, [&](int i) {
            b.wave(i, [&](int k, int, double t) { return .25*std::sin(TAU_*t - .5*k); });
        });
        if (!limbs && fins) {
            each({"body"}, [&](int i) {
                // Body stations run tail (0) to head: bigger swings at the back.
                b.wave(i, [&](int k, int n, double t) {
                    return .09*(1. - .8*k/std::max(n - 1, 1))*std::sin(TAU_*t + .45*k);
                }, true);
            });
            each({"tail"}, [&](int i) { b.wave(i, [&](int k, int, double t) { return .16*std::sin(TAU_*t - .45*k); }, true); });
        }
        if (!b.keys.empty()) clips.push_back(b.clip("Swim"));
    }
    if (animal && !limbs && !fins && !arms) {
        Builder b{skin, opt, {}};
        // Limbless: 1.5 lateral waves along neck, body and tail, travelling backwards.
        int total = 0;
        each({"body", "neck", "tail"}, [&](int i) { total += (int)b.chain(i).size(); });
        double wave = TAU_*1.5/std::max(total, 1);
        // Joint angle of a sine path a sin(kx) with a = 0.12 wavelength: a k^2 ds.
        double amp = std::min(.25, 4.7*1.5/std::max(total, 1));
        each({"neck", "body", "tail"}, [&](int i) {
            bool head = plan.parts[i].role == "neck";
            bool tail = plan.parts[i].role == "tail";
            b.wave(i, [&](int k, int, double t) {
                double s = tail ? -1. : 1.;  // the tail chain runs backwards from the body's first station
                return amp*std::sin(TAU_*t + s*wave*k + (head ? PI : 0.));
            }, true);
        });
        if (!b.keys.empty()) clips.push_back(b.clip("Slither"));
    }
    if (has({"wing"})) {
        Builder b{skin, opt, {}};
        MotionOptions fast = opt;
        fast.cycle = opt.cycle/3;
        b.opt = fast;
        each({"wing"}, [&](int i) {
            b.wave(i, [&](int k, int, double t) { return (k ? .12 : .65)*std::sin(TAU_*t - .35*k); });
        });
        clips.push_back(b.clip("Flap"));
    }
    if (has({"membrane"})) {
        Builder b{skin, opt, {}};
        each({"membrane"}, [&](int i) {
            b.wave(i, [&](int k, int n, double t) { return .05*(k + 1.)/n*std::sin(2*TAU_*t - .8*k); });
        });
        each({"tail"}, [&](int i) { b.wave(i, [&](int, int, double t) { return .05*std::sin(TAU_*t); }, true); });
        clips.push_back(b.clip("Glide"));
    }
    if (has({"trap"})) {
        Builder b{skin, opt, {}};
        // Lobes of one trap share a parent leaf: they shut towards their mean direction.
        std::map<int, std::vector<int>> pairs;
        each({"trap"}, [&](int i) { pairs[plan.parts[i].parent].push_back(i); });
        for (auto& [leaf, lobes] : pairs) {
            Vec3 face{0., 0., 0.};
            for (int i : lobes) face = add(face, b.chain(i).front().second);
            face = motion::unit(face);
            for (int i : lobes) {
                auto c = b.chain(i);
                if (c.empty()) continue;
                Vec3 axis = motion::unit(motion::cross3(c.front().second, face));
                // Shut in a tenth of the loop, hold, reopen over the rest.
                b.rotate(c.front().first, axis, [](double t) {
                    double shut = t < .1 ? t/.1 : t < .45 ? 1. : std::max(0., 1. - (t - .45)/.5);
                    return .45*shut;
                });
            }
        }
        clips.push_back(b.clip("Snap"));
    }
    if (has({"stem"})) {
        Builder b{skin, opt, {}};
        MotionOptions slow = opt;
        slow.cycle = opt.cycle*2.5;
        b.opt = slow;
        // Wind from +X: every part leans the same way, the outer ones more.
        each({"stem", "branch", "leaf", "leaflet", "pitcher"}, [&](int i) {
            bool outer = plan.parts[i].role != "stem" && plan.parts[i].role != "branch";
            auto c = b.chain(i);
            for (size_t k = 0; k < c.size(); ++k) {
                Vec3 axis = motion::unit(motion::cross3({1., 0., 0.}, c[k].second));
                if (motion::norm(axis) == 0) axis = {0., 0., 1.};
                b.rotate(c[k].first, axis, [&](double t) {
                    return (outer ? .04 : .02)*std::sin(TAU_*t - .4*(double)k);
                });
            }
        });
        if (!b.keys.empty()) clips.push_back(b.clip("Sway"));
    }
    return clips;
}

}  // namespace aiverse::genesis::morph
