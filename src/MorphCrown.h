#pragma once
// Foliage clumps for plants seen from a game camera (docs/morph-runtime.md, "Crowns").
//
// Plant plans keep their leaves true to size: a 24 m Earth tree carries a few hundred leaves of
// 10-20 cm, which is right up close and reads as bare twigs from 30 m. A real crown looks full
// because thousands of leaves overlap into clumps. This adds that mass: the plant's leaves are
// grouped by where they sit (a grid of about a fifth of the crown), and each group gets a lumpy,
// closed leaf clump around it, owned by one of its leaves so it takes the leaf material and sways
// with that leaf's bone. The real leaves stay and stick out of the clumps, so the silhouette breaks
// up near the camera. Plants without branches (grass, fronds, rosettes, palms, cacti) and crowns their leaves
// already cover get nothing. Pure geometry on the plan, deterministic, milliseconds.
#include "MorphTubes.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <map>
#include <tuple>

namespace aiverse::genesis::morph {

struct CrownOptions {
    int across = 5;            // clump grid cells across the crown's larger horizontal extent
    double sparse = .5;        // crowns whose leaves cover less than this share of their footprint get clumps
    double size = .7;          // clump radius in grid cells
    int detail = 2;            // icosphere subdivisions (2: 320 faces a clump)
    double lumps = .45;        // depth of the bumps on a clump, share of its radius
};

struct CrownInfo {
    int clumps = 0;
    double cover = 0;          // leaf area / crown footprint before clumps
};

namespace crown {

inline bool leafy(const Part& p) { return p.role == "leaf" || p.role == "leaflet"; }

// Unit icosphere with `detail` subdivisions.
inline void icosphere(int detail, std::vector<Vec3>& v, std::vector<std::array<int, 3>>& f) {
    const double t = (1 + std::sqrt(5.))/2;
    v = {{-1, t, 0}, {1, t, 0}, {-1, -t, 0}, {1, -t, 0}, {0, -1, t}, {0, 1, t}, {0, -1, -t}, {0, 1, -t},
         {t, 0, -1}, {t, 0, 1}, {-t, 0, -1}, {-t, 0, 1}};
    f = {{0, 11, 5}, {0, 5, 1}, {0, 1, 7}, {0, 7, 10}, {0, 10, 11}, {1, 5, 9}, {5, 11, 4}, {11, 10, 2}, {10, 7, 6}, {7, 1, 8},
         {3, 9, 4}, {3, 4, 2}, {3, 2, 6}, {3, 6, 8}, {3, 8, 9}, {4, 9, 5}, {2, 4, 11}, {6, 2, 10}, {8, 6, 7}, {9, 8, 1}};
    for (auto& p : v) p = scale(p, 1/norm(p));
    for (int s = 0; s < detail; ++s) {
        std::map<std::pair<int, int>, int> mid;
        auto half = [&](int a, int b) {
            const auto key = std::minmax(a, b);
            auto it = mid.find(key);
            if (it != mid.end()) return it->second;
            Vec3 m = add(v[size_t(a)], v[size_t(b)]);
            v.push_back(scale(m, 1/norm(m)));
            return mid[key] = int(v.size()) - 1;
        };
        std::vector<std::array<int, 3>> g;
        for (const auto& t3 : f) {
            const int a = half(t3[0], t3[1]), b = half(t3[1], t3[2]), c = half(t3[2], t3[0]);
            g.push_back({t3[0], a, c});
            g.push_back({t3[1], b, a});
            g.push_back({t3[2], c, b});
            g.push_back({a, b, c});
        }
        f.swap(g);
    }
}

inline std::uint64_t mix(std::uint64_t h) {
    h ^= h >> 33; h *= 0xff51afd7ed558ccdULL; h ^= h >> 33; h *= 0xc4ceb9fe1a85ec53ULL; h ^= h >> 33;
    return h;
}
inline double unit(std::uint64_t& h) { h = mix(h + 0x9e3779b97f4a7c15ULL); return double(h >> 11)*(1./9007199254740992.); }

}  // namespace crown

// Clumps for `plan` (a plant), appended to `m` (labelled with leaf parts). Returns what was added.
inline CrownInfo addCrown(const Plan& plan, TubeMesh& m, std::uint32_t seed, const CrownOptions& o = {}) {
    using crown::leafy;
    CrownInfo info;
    // Leaves: area, extent and mid points.
    std::vector<int> leaves;
    double area = 0;
    Vec3 lo{INFINITY, INFINITY, INFINITY}, hi{-INFINITY, -INFINITY, -INFINITY};
    for (size_t i = 0; i < plan.parts.size(); ++i) {
        const Part& p = plan.parts[i];
        if (!leafy(p) || p.points.size() < 2) continue;
        leaves.push_back(int(i));
        for (size_t k = 0; k + 1 < p.points.size(); ++k)
            area += norm(sub(p.points[k + 1], p.points[k]))*2*std::max(p.radii[k][0], p.radii[k][1]);
        for (const auto& q : p.points)
            for (int c = 0; c < 3; ++c) lo[c] = std::min(lo[c], q[c]), hi[c] = std::max(hi[c], q[c]);
    }
    // Woody plants only: blades, fronds and rosettes are their leaves already.
    int branches = 0;
    for (const auto& p : plan.parts) branches += p.role == "branch";
    if (leaves.size() < 8 || branches < 3) return info;
    const double wide = std::max(hi[0] - lo[0], hi[2] - lo[2]);
    if (!(wide > 0)) return info;
    info.cover = area/(wide*wide*.785);
    if (info.cover >= o.sparse) return info;
    const double cell = wide/o.across;
    // Group the leaves by grid cell of their middle.
    std::map<std::tuple<long, long, long>, std::vector<int>> groups;
    for (int l : leaves) {
        const Part& p = plan.parts[size_t(l)];
        const Vec3 mid = p.points[p.points.size()/2];
        groups[{long(std::floor((mid[0] - lo[0])/cell)), long(std::floor((mid[1] - lo[1])/cell)), long(std::floor((mid[2] - lo[2])/cell))}].push_back(l);
    }
    std::vector<Vec3> sv;
    std::vector<std::array<int, 3>> sf;
    crown::icosphere(o.detail, sv, sf);
    // Crown centre: clumps lean outward from it (rounder from afar, flatter underneath).
    Vec3 centre{0, 0, 0};
    for (int l : leaves) centre = add(centre, plan.parts[size_t(l)].points[0], 1./double(leaves.size()));
    for (const auto& [key, list] : groups) {
        if (list.size() < 2) continue;   // a stray leaf stays a leaf
        Vec3 c{0, 0, 0};
        double spread = 0;
        for (int l : list) {
            const Part& p = plan.parts[size_t(l)];
            c = add(c, p.points[p.points.size()/2], 1./double(list.size()));
        }
        for (int l : list) {
            const Part& p = plan.parts[size_t(l)];
            spread = std::max(spread, norm(sub(p.points[p.points.size()/2], c)));
        }
        const double r = std::clamp(.6*spread + .25*cell, .5*o.size*cell, o.size*cell);
        std::uint64_t h = crown::mix((std::uint64_t(seed) << 32) ^ std::uint64_t(list.front()));
        // Bumps: a few random directions pushing the surface out.
        constexpr int kBumps = 10;
        Vec3 bump[kBumps];
        double weight[kBumps];
        for (int b = 0; b < kBumps; ++b) {
            Vec3 d{crown::unit(h)*2 - 1, crown::unit(h)*2 - 1, crown::unit(h)*2 - 1};
            const double n = norm(d);
            bump[b] = n > 1e-6 ? scale(d, 1/n) : Vec3{0, 1, 0};
            weight[b] = .5 + crown::unit(h);
        }
        // Lean the clump away from the crown's centre so the crown's outer face is full.
        Vec3 out = sub(c, centre);
        out[1] *= .5;
        const double on = norm(out);
        out = on > 1e-9 ? scale(out, 1/on) : Vec3{0, 1, 0};
        const int base = int(m.positions.size());
        for (const auto& d : sv) {
            double k = 1;
            for (int b = 0; b < kBumps; ++b) k += o.lumps*weight[b]*std::pow(std::max(0., dot(d, bump[b])), 4.);
            k += .15*std::max(0., dot(d, out));
            Vec3 p = scale(d, r*k/(1 + .5*o.lumps));
            if (p[1] < 0) p[1] *= .75;   // flatter underside
            m.positions.push_back(add(c, p));
        }
        const int owner = list.front();
        for (const auto& t : sf) {
            m.faces.push_back({base + t[0], base + t[1], base + t[2]});
            m.owners.push_back(owner);
        }
        ++info.clumps;
    }
    return info;
}

}  // namespace aiverse::genesis::morph
