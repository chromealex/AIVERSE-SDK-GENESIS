#pragma once
// Morphospace skeleton and linear skin (port of morphospace/rig.py).
// One joint per float32 station of every part axis, attachment stations are
// inserted into the parent chain, joints carry translations only (identity
// rest rotation). Skin weights: nearest axis segment of the face's own parts,
// smooth blend with the second nearest, dyadic quantisation to sum 1.
#include "MorphSurface.h"
#include <algorithm>
#include <unordered_map>

namespace aiverse::genesis::morph {

struct Bone {
    int parent = -1;
    Vec3 translation{};  // local, metres
    Vec3 pivot{};        // absolute rest position (float32)
    int part = -1;       // plan part that owns the joint
    double loc = 0;      // station index along the part, fractional for attachments
};

struct Skin {
    std::vector<Bone> bones;
    std::vector<std::array<int, 4>> joints;
    std::vector<Vec4> weights;
    std::vector<std::vector<int>> partBones;  // joints of each part in axis order
};

namespace rig {

struct Seg {
    Vec3 a, d;
    double length2;
    int j0 = -1, j1 = -1;  // parent and child joints
    double r0 = 0, r1 = 0;
};

inline Seg segment(const Vec3& a, const Vec3& b) {
    double dx = b[0]-a[0], dy = b[1]-a[1], dz = b[2]-a[2];
    double length2 = dx*dx + dy*dy + dz*dz;
    require(length2 != 0., "coincident consecutive stations");
    return {a, {dx, dy, dz}, length2};
}

inline std::pair<double, double> distance(const Vec3& point, const Seg& s) {
    double x = point[0]-s.a[0], y = point[1]-s.a[1], z = point[2]-s.a[2];
    double t = (x*s.d[0] + y*s.d[1] + z*s.d[2])/s.length2;
    t = t <= 0 ? 0. : t >= 1 ? 1. : t;
    x = x - t*s.d[0];
    y = y - t*s.d[1];
    z = z - t*s.d[2];
    return {x*x + y*y + z*z, t};
}

struct Node {
    Vec3 lo, hi;
    std::vector<Seg> segs;  // leaf only
    int left = -1, right = -1;
};

struct Tree {
    std::vector<Node> nodes;
    int build(std::vector<Seg> s) {
        Node n;
        for (int k = 0; k < 3; ++k) {
            n.lo[k] = INFINITY;
            n.hi[k] = -INFINITY;
            for (auto& g : s) {
                n.lo[k] = std::min(n.lo[k], std::min(g.a[k], g.a[k] + g.d[k]));
                n.hi[k] = std::max(n.hi[k], std::max(g.a[k], g.a[k] + g.d[k]));
            }
        }
        int id = (int)nodes.size();
        if (s.size() <= 6) {
            n.segs = std::move(s);
            nodes.push_back(std::move(n));
            return id;
        }
        int k = 0;
        for (int i = 1; i < 3; ++i)
            if (n.hi[i]-n.lo[i] > n.hi[k]-n.lo[k]) k = i;
        std::stable_sort(s.begin(), s.end(), [k](const Seg& x, const Seg& y) {
            return x.a[k] + x.d[k]*.5 < y.a[k] + y.d[k]*.5;
        });
        size_t mid = s.size()/2;
        nodes.push_back(n);
        int l = build(std::vector<Seg>(s.begin(), s.begin() + mid));
        int r = build(std::vector<Seg>(s.begin() + mid, s.end()));
        nodes[id].left = l;
        nodes[id].right = r;
        return id;
    }
};

inline double lower(const Vec3& p, const Node& n) {
    double x = p[0] < n.lo[0] ? n.lo[0]-p[0] : p[0] > n.hi[0] ? p[0]-n.hi[0] : 0.;
    double y = p[1] < n.lo[1] ? n.lo[1]-p[1] : p[1] > n.hi[1] ? p[1]-n.hi[1] : 0.;
    double z = p[2] < n.lo[2] ? n.lo[2]-p[2] : p[2] > n.hi[2] ? p[2]-n.hi[2] : 0.;
    return x*x + y*y + z*z;
}

// Python tuple (d, child joint, t, segment) ordering; `valid=false` is (inf,).
struct Hit {
    bool valid = false;
    double d = INFINITY, t = 0;
    const Seg* s = nullptr;
};
inline bool less(const Hit& x, const Hit& y) {
    if (!y.valid) return x.valid && x.d < INFINITY;
    if (!x.valid) return false;
    if (x.d != y.d) return x.d < y.d;
    if (x.s->j1 != y.s->j1) return x.s->j1 < y.s->j1;
    if (x.t != y.t) return x.t < y.t;
    auto key = [](const Seg* s) {
        return std::array<double, 11>{s->a[0], s->a[1], s->a[2], s->d[0], s->d[1], s->d[2], s->length2,
                                      (double)s->j0, (double)s->j1, s->r0, s->r1};
    };
    return key(x.s) < key(y.s);
}

inline std::pair<Hit, Hit> nearest(const Vec3& p, const Tree& tree) {
    Hit first, second;
    std::vector<std::pair<double, int>> stack{{0., 0}};
    auto bound2 = [&] { return second.valid ? second.d : INFINITY; };
    while (!stack.empty()) {
        auto [bound, id] = stack.back();
        stack.pop_back();
        if (bound > bound2()) continue;
        const Node& n = tree.nodes[id];
        if (n.left < 0) {
            for (auto& s : n.segs) {
                auto [d, t] = distance(p, s);
                Hit item{true, d, t, &s};
                if (less(item, first)) {
                    second = first;
                    first = item;
                } else if (less(item, second)) second = item;
            }
        } else {
            int left = n.left, right = n.right;
            double dl = lower(p, tree.nodes[left]), dr = lower(p, tree.nodes[right]);
            if (dl > dr) {
                std::swap(dl, dr);
                std::swap(left, right);
            }
            if (dr <= bound2()) stack.push_back({dr, right});
            if (dl <= bound2()) stack.push_back({dl, left});
        }
    }
    return {first, second};
}

// Python round(): half to even, the default IEEE rounding mode.
inline long long pyRound(double x) { return (long long)std::nearbyint(x); }

inline void skin(const Vec3& p, const Tree& tree, std::array<int, 4>& joints, Vec4& weights) {
    auto [first, second] = nearest(p, tree);
    const Seg& s = *first.s;
    double t = first.t, blend = 0., u = 0;
    if (second.valid) {
        const Seg& q = *second.s;
        u = second.t;
        double a = (1-t)*s.r0 + t*s.r1, b = (1-u)*q.r0 + u*q.r1;
        double radius = b < a ? b : a;
        double gap = (std::sqrt(second.d) - std::sqrt(first.d))/radius;
        if (gap < 1.) blend = .5*(1. - gap*gap*(3. - 2.*gap));
    }
    std::vector<std::pair<int, double>> inf{{s.j0, (1.-blend)*(1.-t)}, {s.j1, (1.-blend)*t}};
    if (blend != 0.) {
        const Seg& q = *second.s;
        for (auto [i, x] : {std::pair<int, double>{q.j0, 1.-u}, {q.j1, u}}) {
            auto it = std::find_if(inf.begin(), inf.end(), [i = i](auto& e) { return e.first == i; });
            if (it == inf.end()) inf.push_back({i, 0. + blend*x});
            else it->second = it->second + blend*x;
        }
    }
    std::stable_sort(inf.begin(), inf.end(), [](auto& x, auto& y) {
        return -x.second != -y.second ? -x.second < -y.second : x.first < y.first;
    });
    const long long scale = 1LL << 23;
    std::vector<long long> values(inf.size());
    long long tail = 0;
    for (size_t k = 1; k < inf.size(); ++k) tail += values[k] = pyRound(inf[k].second*(double)scale);
    values[0] = scale - tail;
    joints = {0, 0, 0, 0};
    weights = {0., 0., 0., 0.};
    for (size_t k = 0; k < inf.size() && k < 4; ++k)
        if (values[k]) {
            joints[k] = inf[k].first;
            weights[k] = (double)values[k]/(double)scale;
        }
}

}  // namespace rig

// rig._skeleton: joints and the axis segments of every part.
inline Skin skeleton(const Plan& plan, std::vector<std::vector<rig::Seg>>& byPart) {
    struct Axis {
        std::vector<rig::Seg> links;
        std::map<double, std::pair<Vec3, double>> stations;
        int parent = -1;
        double loc = 0;
    };
    std::vector<Axis> axes;
    int roots = 0;
    for (auto& part : plan.parts) {
        require(part.points.size() >= 2 && part.points.size() == part.radii.size(), "invalid sweep");
        std::vector<Vec3> points;
        std::vector<double> sizes;
        for (size_t i = 0; i < part.points.size(); ++i) {
            require(std::min(part.radii[i][0], part.radii[i][1]) > 0, "invalid sweep");
            double a = f32(part.radii[i][0]), b = f32(part.radii[i][1]);
            require(std::min(a, b) > 0, "unrepresentable radius");
            if (i) require(part.points[i] != part.points[i-1], "coincident consecutive stations");
            Vec3 pivot = f32(part.points[i]);
            if (points.empty() || pivot != points.back()) {
                points.push_back(pivot);
                sizes.push_back(b < a ? b : a);
            }
        }
        require(points.size() >= 2, "axis collapsed at export precision");
        Axis axis;
        for (size_t i = 0; i + 1 < points.size(); ++i) axis.links.push_back(rig::segment(points[i], points[i+1]));
        for (size_t i = 0; i < points.size(); ++i) axis.stations[(double)i] = {points[i], sizes[i]};
        if (part.parent < 0) ++roots;
        else {
            Axis& parent = axes[part.parent];
            int best = -1;
            double bd = INFINITY, bt = 0;
            for (int j = 0; j < (int)parent.links.size(); ++j) {
                auto [d, t] = rig::distance(points[0], parent.links[j]);
                if (best < 0 || d < bd) best = j, bd = d, bt = t;  // min((d, j, t))
            }
            const auto& seg = parent.links[best];
            double t = bt;
            Vec3 p = f32(Vec3{seg.a[0] + t*seg.d[0], seg.a[1] + t*seg.d[1], seg.a[2] + t*seg.d[2]});
            auto& anchors = parent.stations;
            if (p == anchors.at((double)best).first) t = 0.;
            else if (p == anchors.at((double)best + 1).first) t = 1.;
            double loc = best + t;
            if (!anchors.count(loc)) {
                double size = (1-t)*anchors.at((double)best).second + t*anchors.at((double)best + 1).second;
                anchors[loc] = {p, size};
            }
            axis.parent = part.parent;
            axis.loc = loc;
        }
        axes.push_back(std::move(axis));
    }

    Skin skin;
    std::map<std::pair<int, double>, int> ids;
    std::vector<rig::Seg> segments;
    auto add = [&](const Vec3& q, int parent, int part, double loc) {
        require(skin.bones.size() < 65536, "joint index limit");
        Vec3 p = f32(q);
        Vec3 origin = parent >= 0 ? skin.bones[parent].pivot : Vec3{0., 0., 0.};
        Vec3 local = sub(p, origin);
        f32(local);
        skin.bones.push_back({parent, local, p, part, loc});
        return (int)skin.bones.size() - 1;
    };
    int common = roots > 1 ? add({0., 0., 0.}, -1, -1, 0.) : -1;
    byPart.assign(axes.size(), {});
    skin.partBones.assign(axes.size(), {});
    for (int name = 0; name < (int)axes.size(); ++name) {
        auto& axis = axes[name];
        size_t start = segments.size();
        int parent = axis.parent < 0 ? common : ids.at({axis.parent, axis.loc});
        Vec3 a{};
        double r0 = 0;
        for (auto& [loc, station] : axis.stations) {
            auto& [p, r] = station;
            if (loc != 0. && p == a) {
                ids[{name, loc}] = parent;
                continue;
            }
            int j = add(p, parent, name, loc);
            ids[{name, loc}] = j;
            skin.partBones[name].push_back(j);
            if (loc != 0.) {
                auto s = rig::segment(a, p);
                s.j0 = parent;
                s.j1 = j;
                s.r0 = r0;
                s.r1 = r;
                segments.push_back(s);
            }
            a = p;
            r0 = r;
            parent = j;
        }
        byPart[name].assign(segments.begin() + start, segments.end());
    }
    return skin;
}

// rig.build with faceParts (rig._mapped): bind the final indexed surface.
inline Skin bindSkin(const Plan& plan, const Surface& surface) {
    require(!plan.parts.empty() && !surface.positions.empty(), "empty plan or surface");
    std::vector<std::vector<rig::Seg>> byPart;
    Skin skin = skeleton(plan, byPart);
    const auto& indices = surface.indices;
    require(!surface.faceParts.empty() && indices.size() == 3*surface.faceParts.size(), "invalid face ownership length");
    size_t n = surface.positions.size();
    std::map<Vec3, int> points;
    std::vector<int> canonical(n);
    std::vector<Vec3> rounded(n);
    for (size_t i = 0; i < n; ++i) {
        rounded[i] = f32(surface.positions[i]);
        canonical[i] = points.emplace(rounded[i], (int)i).first->second;
    }
    std::vector<std::vector<int>> groups(n);
    for (size_t k = 0; k < surface.faceParts.size(); ++k) {
        int name = surface.faceParts[k];
        require(name >= 0 && name < (int)plan.parts.size(), "unknown face owner");
        for (int j = 0; j < 3; ++j) {
            int idx = indices[3*k + j];
            require(idx >= 0 && idx < (int)n, "invalid face index");
            auto& g = groups[canonical[idx]];
            if (std::find(g.begin(), g.end(), name) == g.end()) g.push_back(name);
        }
    }
    std::map<std::vector<int>, rig::Tree> trees;
    skin.joints.assign(n, {});
    skin.weights.assign(n, {});
    for (auto& [p, i] : points) {
        auto key = groups[i];
        require(!key.empty(), "unbound vertex");
        std::sort(key.begin(), key.end());
        auto it = trees.find(key);
        if (it == trees.end()) {
            std::vector<rig::Seg> segs;
            for (int name : key) segs.insert(segs.end(), byPart[name].begin(), byPart[name].end());
            rig::Tree tree;
            tree.build(std::move(segs));
            it = trees.emplace(key, std::move(tree)).first;
        }
        rig::skin(p, it->second, skin.joints[i], skin.weights[i]);
    }
    for (size_t i = 0; i < n; ++i)
        if ((int)i != canonical[i]) {
            skin.joints[i] = skin.joints[canonical[i]];
            skin.weights[i] = skin.weights[canonical[i]];
        }
    return skin;
}

}  // namespace aiverse::genesis::morph
