#pragma once
// Fast per-part tube mesher for engine export (docs/export.md).
//
// Every plan part becomes its own closed elliptic tube along its stations with domed ends,
// labelled with the part. Tubes overlap where parts join instead of being fused into one
// surface, so this is not a Q1 mesh (that is the SDF mesher's job, MorphMesher.h), but it is
// milliseconds instead of seconds to minutes and never fails on thin or crowded parts. The
// exporter uses it for plants (hundreds of leaflets a fraction of a millimetre thick, where
// dual contouring is far too slow) and as a fallback when the SDF mesher rejects a creature.
#include "MorphSections.h"
#include <cmath>

namespace aiverse::genesis::morph {

struct TubeOptions {
    int around = 12;     // vertices per ring
    int between = 2;     // rings per station interval (1 = stations only)
    int cap = 2;         // dome rings at each end (pole excluded)
    int flat = 6;        // vertices per ring of a flat part (radii more than 3:1: leaves, fins)
};

// Plants have hundreds of leaves: fewer rings, flat leaves as thin six-sided blades.
inline TubeOptions plantTubes() { return TubeOptions{8, 1, 1, 6}; }

struct TubeMesh {
    std::vector<Vec3> positions;
    std::vector<std::array<int, 3>> faces;
    std::vector<int> owners;  // plan part per face
};

inline TubeMesh meshTubes(const Plan& plan, const TubeOptions& o = {}) {
    require(o.around >= 3 && o.flat >= 3 && o.between >= 1 && o.cap >= 0, "tube options");
    TubeMesh m;
    const double pi = 3.14159265358979323846;
    for (size_t pi_ = 0; pi_ < plan.parts.size(); ++pi_) {
        const Part& part = plan.parts[pi_];
        const auto basis = frames(part);
        std::vector<Sample> rings;
        for (size_t i = 0; i + 1 < part.points.size(); ++i)
            for (int k = 0; k < o.between; ++k) rings.push_back(sample(part, i, double(k)/o.between, basis));
        rings.push_back(sample(part, part.points.size() - 2, 1., basis));
        double length = 0;
        for (size_t i = 0; i + 1 < part.points.size(); ++i) length += std::sqrt(dot(sub(part.points[i+1], part.points[i]), sub(part.points[i+1], part.points[i])));
        double ratio = 1;
        for (auto& r : part.radii) ratio = std::max(ratio, std::max(r[0], r[1])/std::max(std::min(r[0], r[1]), 1e-12));
        const int around = ratio > 3 ? std::min(o.flat, o.around) : o.around;
        auto ring = [&](const Sample& s, double along, double scale) {
            for (int j = 0; j < around; ++j) {
                const double a = 2*pi*j/around;
                const double x = std::cos(a)*s.radii[0]*scale, y = std::sin(a)*s.radii[1]*scale;
                Vec3 p;
                for (int c = 0; c < 3; ++c) p[c] = s.center[c] + s.frame.u[c]*x + s.frame.v[c]*y + s.frame.t[c]*along;
                m.positions.push_back(p);
            }
        };
        // Dome height: half the larger radius, at most a quarter of the part, so a flat blade
        // gets a rounded tip in its own plane instead of a long spike.
        auto dome = [&](const Sample& s) { return std::min(.5*std::max(s.radii[0], s.radii[1]), .25*length); };
        std::vector<int> loops;  // first vertex of each ring, start pole side to end pole side
        const Sample& first = rings.front();
        const Sample& last = rings.back();
        const double h0 = dome(first), h1 = dome(last);
        for (int c = o.cap; c >= 1; --c) {
            const double phi = .5*pi*c/(o.cap + 1);
            loops.push_back((int)m.positions.size());
            ring(first, -h0*std::sin(phi), std::cos(phi));
        }
        for (auto& s : rings) {
            loops.push_back((int)m.positions.size());
            ring(s, 0, 1);
        }
        for (int c = 1; c <= o.cap; ++c) {
            const double phi = .5*pi*c/(o.cap + 1);
            loops.push_back((int)m.positions.size());
            ring(last, h1*std::sin(phi), std::cos(phi));
        }
        const int startPole = (int)m.positions.size();
        m.positions.push_back(add(first.center, Vec3{-first.frame.t[0]*h0, -first.frame.t[1]*h0, -first.frame.t[2]*h0}));
        const int endPole = (int)m.positions.size();
        m.positions.push_back(add(last.center, Vec3{last.frame.t[0]*h1, last.frame.t[1]*h1, last.frame.t[2]*h1}));
        const int n = around;
        auto face = [&](int a, int b, int c) {
            m.faces.push_back({a, b, c});
            m.owners.push_back((int)pi_);
        };
        for (size_t r = 0; r + 1 < loops.size(); ++r)
            for (int j = 0; j < n; ++j) {
                const int a = loops[r] + j, b = loops[r] + (j + 1)%n, c = loops[r+1] + (j + 1)%n, d = loops[r+1] + j;
                face(a, b, c);
                face(a, c, d);
            }
        for (int j = 0; j < n; ++j) {
            face(startPole, loops.front() + (j + 1)%n, loops.front() + j);
            face(loops.back() + j, loops.back() + (j + 1)%n, endPole);
        }
    }
    return m;
}

}  // namespace aiverse::genesis::morph
