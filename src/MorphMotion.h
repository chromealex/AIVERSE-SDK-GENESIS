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
// With MotionOptions::manoeuvres, after the clip of each mode:
//   Flap   -> Soar, Hover, Dive, BankLeft, BankRight
//   Swim   -> SwimFast, SwimLeft, SwimRight (undulating bodies), Jet (tentacles)
//   Glide  -> GlideLeft, GlideRight
// Banks and turns roll or bend towards the named side (+X is the creature's left).
//
// Clips are chosen by the organs a plan has (part roles), never by a name.
// Rest joints have identity rotation, so a key is the joint's rotation about
// its own pivot; a wave is one rotation shifted in phase along a part's chain.
// The axis of a joint is the "lift" axis cross(direction, up): a positive
// angle raises the part, so paired organs mirror without a sign.
#include "MorphGlb.h"
#include "MorphRig.h"
#include <algorithm>
#include <iterator>
#include <map>

namespace aiverse::genesis::morph {

struct MotionOptions {
    double cycle = 1.2;  // seconds per loop
    int frames = 24;     // keys per loop (the last repeats the first)
    // Also the manoeuvres of each mode (see manoeuvreClips): flyers soar, hover,
    // dive and bank; undulating swimmers burst and turn; tentacled bodies jet;
    // gliders bank.
    bool manoeuvres = false;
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
    int root() const {
        for (int j = 0; j < (int)skin.bones.size(); ++j)
            if (skin.bones[j].parent < 0) return j;
        return 0;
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

    // Undulating swim at amplitude `amp`, the body curving `bend` radians in all towards +X
    // (left), cycle scaled by `pace`.
    auto swim = [&](double amp, double bend, double pace) {
        Builder b{skin, opt, {}};
        b.opt.cycle = opt.cycle*pace;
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
                    return amp*.09*(1. - .8*k/std::max(n - 1, 1))*std::sin(TAU_*t + .45*k) + bend/std::max(n, 1);
                }, true);
            });
            // The tail chain runs backwards: the same side is the opposite angle.
            each({"tail"}, [&](int i) { b.wave(i, [&](int k, int n, double t) { return amp*.16*std::sin(TAU_*t - .45*k) - .6*bend/std::max(n, 1); }, true); });
        }
        return b;
    };
    if (animal && (fins || arms)) {
        Builder b = swim(1., 0., 1.);
        if (!b.keys.empty()) clips.push_back(b.clip("Swim"));
        if (opt.manoeuvres && !limbs && fins) {
            // Burst: bigger, faster beats. Turns: the body bends into a C towards the side.
            clips.push_back(swim(1.6, 0., 1/1.8).clip("SwimFast"));
            clips.push_back(swim(.8, .6, 1.).clip("SwimLeft"));
            clips.push_back(swim(.8, -.6, 1.).clip("SwimRight"));
        }
        if (opt.manoeuvres && arms) {
            // Jet: every tentacle closes towards the body axis in a quarter of the
            // loop, then opens slowly (medusae, squid).
            Builder j{skin, opt, {}};
            Vec3 centre{0., 0., 0.};
            int n = 0;
            each({"body"}, [&](int i) {
                for (int bone : skin.partBones[i]) centre = add(centre, skin.bones[bone].pivot), ++n;
            });
            if (n) centre = {centre[0]/n, centre[1]/n, centre[2]/n};
            each({"tentacle"}, [&](int i) {
                auto c = j.chain(i);
                if (c.empty()) return;
                Vec3 out = sub(skin.bones[c.front().first].pivot, centre);
                for (size_t k = 0; k < c.size(); ++k) {
                    Vec3 d = c[k].second;
                    Vec3 radial = sub(out, {d[0]*dot(out, d), d[1]*dot(out, d), d[2]*dot(out, d)});
                    Vec3 axis = motion::unit(motion::cross3(d, radial));
                    if (motion::norm(axis) == 0) axis = motion::lift(d);
                    j.rotate(c[k].first, axis, [&](double t) {
                        double shut = t < .25 ? std::sin(PI/2*t/.25) : std::cos(PI/2*(t - .25)/.75);
                        return -(k ? .10 : .35)*shut;
                    });
                }
            });
            if (!j.keys.empty()) clips.push_back(j.clip("Jet"));
        }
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
        if (opt.manoeuvres) {
            // Side of a wing: +1 left (tip at larger X), -1 right.
            auto side = [&](int i) {
                auto& pts = plan.parts[i].points;
                return pts.back()[0] >= pts.front()[0] ? 1. : -1.;
            };
            const Vec3 up{0., 1., 0.}, across{1., 0., 0.}, forward{0., 0., 1.};
            {
                // Soar: wings held out a little above level, tips tremble, tail steers.
                Builder s{skin, opt, {}};
                each({"wing"}, [&](int i) {
                    s.wave(i, [&](int k, int, double t) { return k ? .03*std::sin(2*TAU_*t - .5*k) : .08 + .02*std::sin(TAU_*t); });
                });
                each({"tail"}, [&](int i) { s.wave(i, [&](int, int, double t) { return .04*std::sin(TAU_*t); }, true); });
                clips.push_back(s.clip("Soar"));
            }
            {
                // Hover: body pitched up, fast shallow strokes that sweep fore and aft.
                Builder h{skin, opt, {}};
                h.opt.cycle = opt.cycle/5;
                h.rotate(h.root(), across, [](double) { return -.55; });
                each({"wing"}, [&](int i) {
                    double sd = side(i);
                    auto c = h.chain(i);
                    for (size_t k = 0; k < c.size(); ++k) {
                        Vec3 l = motion::lift(c[k].second);
                        if (k == 0) {
                            // Lift and sweep: a figure-of-eight stroke in the wing root.
                            Vec3 a = motion::unit(add(l, {up[0]*sd*.8, up[1]*sd*.8, up[2]*sd*.8}));
                            h.rotate(c[k].first, a, [&](double t) { return .45*std::sin(TAU_*t); });
                        } else {
                            h.rotate(c[k].first, l, [&](double t) { return .10*std::sin(TAU_*t - .35*(double)k); });
                        }
                    }
                });
                clips.push_back(h.clip("Hover"));
            }
            {
                // Dive: nose down, wings swept back along the body, only the tips flutter.
                Builder d{skin, opt, {}};
                d.rotate(d.root(), across, [](double) { return .45; });
                each({"wing"}, [&](int i) {
                    double sd = side(i);
                    auto c = d.chain(i);
                    for (size_t k = 0; k < c.size(); ++k) {
                        if (k == 0) d.rotate(c[k].first, up, [&](double t) { return sd*(.85 + .03*std::sin(TAU_*t)); });
                        else d.rotate(c[k].first, motion::lift(c[k].second), [&](double t) { return .04*std::sin(2*TAU_*t - .6*(double)k); });
                    }
                });
                clips.push_back(d.clip("Dive"));
            }
            for (double turn : {1., -1.}) {
                // Bank: roll into the turn, the outer wing beats harder, the tail twists.
                Builder k2{skin, opt, {}};
                k2.opt.cycle = opt.cycle/3;
                k2.rotate(k2.root(), forward, [&](double) { return -.35*turn; });
                each({"wing"}, [&](int i) {
                    double outer = side(i) != turn ? 1. : .55;
                    k2.wave(i, [&](int k, int, double t) { return outer*(k ? .12 : .65)*std::sin(TAU_*t - .35*k); });
                });
                each({"tail"}, [&](int i) { k2.wave(i, [&](int, int, double) { return .12*turn; }, true); });
                clips.push_back(k2.clip(turn > 0 ? "BankLeft" : "BankRight"));
            }
        }
    }
    if (has({"membrane"})) {
        Builder b{skin, opt, {}};
        each({"membrane"}, [&](int i) {
            b.wave(i, [&](int k, int n, double t) { return .05*(k + 1.)/n*std::sin(2*TAU_*t - .8*k); });
        });
        each({"tail"}, [&](int i) { b.wave(i, [&](int, int, double t) { return .05*std::sin(TAU_*t); }, true); });
        clips.push_back(b.clip("Glide"));
        for (double turn : {1., -1.}) {
            if (!opt.manoeuvres) break;
            // Glide bank: roll into the turn, the tail steers the other way.
            Builder g{skin, opt, {}};
            g.rotate(g.root(), {0., 0., 1.}, [&](double t) { return -turn*(.25 + .02*std::sin(TAU_*t)); });
            each({"membrane"}, [&](int i) {
                g.wave(i, [&](int k, int n, double t) { return .05*(k + 1.)/n*std::sin(2*TAU_*t - .8*k); });
            });
            each({"tail"}, [&](int i) { g.wave(i, [&](int, int, double) { return .10*turn; }, true); });
            clips.push_back(g.clip(turn > 0 ? "GlideLeft" : "GlideRight"));
        }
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


// Legs tucked in flight (flyers): every walking leg swings back along the body, toes trailing,
// held for the whole of each flight clip (Flap, Soar, Dive, Bank*, Glide*); Hover lets them hang
// halfway, as a hovering bird does. Rotations are about the leg's own hip in its parent's rest frame,
// so the body's own flight motion carries the folded legs along. `legs`: walking leg parts (bindGait).
inline void tuckLegs(const Plan& plan, const Skin& skin, std::vector<AnimClip>& clips, const std::vector<int>& legs) {
    using motion::cross3; using motion::norm; using motion::unit;
    auto between = [](const Vec3& a, const Vec3& b, double k) {   // k of the rotation taking unit a to unit b
        const Vec3 axis = cross3(a, b);
        const double s = norm(axis), c = a[0]*b[0] + a[1]*b[1] + a[2]*b[2];
        if (s < 1e-9) return Vec4{0, 0, 0, 1};
        return motion::rotation({axis[0]/s, axis[1]/s, axis[2]/s}, k*std::atan2(s, c));
    };
    auto apply = [](const Vec4& q, const Vec3& v) {   // rotate v by unit quaternion q
        const Vec3 u{q[0], q[1], q[2]};
        const Vec3 t = cross3(u, v);
        const Vec3 t2{2*t[0], 2*t[1], 2*t[2]};
        const Vec3 w = cross3(u, t2);
        return Vec3{v[0] + q[3]*t2[0] + w[0], v[1] + q[3]*t2[1] + w[1], v[2] + q[3]*t2[2] + w[2]};
    };
    const Vec3 back = unit({0, -.3, -1}), toes = unit({0, -.55, -1});   // morphospace: +Z forward
    for (auto& c : clips) {
        static const char* const flight[] = {"Flap", "Soar", "Dive", "BankLeft", "BankRight", "Glide", "GlideLeft", "GlideRight", "Hover"};
        if (std::find(std::begin(flight), std::end(flight), c.name) == std::end(flight) || c.times.empty()) continue;
        const double k = c.name == "Hover" ? .45 : 1.;
        auto hold = [&](int bone, const Vec4& q) {
            std::vector<Vec4> keys(c.times.size(), q);
            for (auto& [b, ks] : c.rotations) if (b == bone) { ks = keys; return; }
            c.rotations.push_back({bone, keys});
        };
        for (int leg : legs) {
            const Part& p = plan.parts[size_t(leg)];
            if (skin.partBones[size_t(leg)].empty()) continue;
            const Vec3 dir = unit(sub(p.points.back(), p.points.front()));
            const Vec4 q = between(dir, back, k);
            hold(skin.partBones[size_t(leg)][0], q);
            // Toes: their rest direction after the leg's turn, onto the trailing direction.
            const Vec4 inv{-q[0], -q[1], -q[2], q[3]};
            for (size_t d = 0; d < plan.parts.size(); ++d) {
                const Part& toe = plan.parts[d];
                if (toe.parent != leg || toe.role != "digit" || skin.partBones[d].empty()) continue;
                const Vec3 td = unit(sub(toe.points.back(), toe.points.front()));
                hold(skin.partBones[d][0], between(td, apply(inv, toes), k));
            }
        }
    }
}
}  // namespace aiverse::genesis::morph
