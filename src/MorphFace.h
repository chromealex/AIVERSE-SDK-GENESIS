#pragma once
// Faces on one shared skin (docs/morph-runtime.md, "Faces"): blendshapes (glTF morph targets) that
// move every vertex of the face by one smooth displacement field, so the skin around a mouth
// stretches when the jaw drops, cheeks bunch up in a smile and the brow skin lifts with the brows.
// The earlier face clips moved rigid parts (lips, brows) on their own bones; these move the whole
// face surface together, whatever part each vertex belongs to (eyes excepted: they stay on their
// bones, which keep the blink).
//
//   refineFace     before the surface is unwrapped: splits faces around the mouth (red-green,
//                  no T-junctions) until they are finer than the lip seam, cuts the mouth along
//                  the seam inside its corners (closed, the two lips touch) and lines the slit
//                  with a dark mouth bag (roof, floor and back wall, flat inside the head when
//                  closed), which the open slit shows.
//   faceTargets    blendshapes on the unwrapped vertex table, offsets for positions and normals:
//     humanoid (MorphHumanoid.h plans, found by their lips and brows)
//                  jawOpen, mouthSmile_L/R, mouthFrown_L/R, mouthPucker, browUp_L/R,
//                  browDown_L/R, eyeWide_L/R, eyeSquint_L/R, noseSneer_L/R
//     any animal head (plan-generic: the head part, its eyes, its axis)
//                  jawOpen (the lower jaw turns about a pivot behind the gape), snarl (the upper
//                  lip lifts off the front of the jaw), eyeWide, eyeNarrow, sniff (the nose tip
//                  twitches up)
//   faceClips      humanoid expressions as blendshape weights: Talk, Smile, Frown, Surprise
//   emotionFaces   weights added to the Fear / Threat / Curious clips of MorphEmotion.h
//
// Left of the frame: +X is the figure's left (_L), as everywhere in the plan frame. Pure geometry
// on the plan, deterministic, milliseconds; nothing changes unless a bake asks for faces.
#include "MorphGlb.h"
#include "MorphHumanoid.h"
#include "MorphPlan.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace aiverse::genesis::morph {

namespace face {

inline Vec3 add3(const Vec3& a, const Vec3& b) { return {a[0] + b[0], a[1] + b[1], a[2] + b[2]}; }
inline Vec3 scale3(const Vec3& a, double k) { return {a[0]*k, a[1]*k, a[2]*k}; }
inline double norm3(const Vec3& a) { return std::sqrt(dot(a, a)); }
inline Vec3 unit3(const Vec3& a) { const double l = norm3(a); return l > 0 ? scale3(a, 1/l) : Vec3{0, 0, 0}; }
inline double smooth(double e0, double e1, double x) {
    const double t = std::clamp((x - e0)/(e1 - e0), 0., 1.);
    return t*t*(3 - 2*t);
}
// A compact bump: 1 at c, 0 beyond 2r (smooth, no tail to clip).
inline double bump(const Vec3& v, const Vec3& c, double r) {
    const double d = norm3(sub(v, c))/(2*r);
    if (d >= 1) return 0;
    const double t = 1 - d*d;
    return t*t*t;
}
// Rotation of p about the axis through o along unit a by angle t (Rodrigues).
inline Vec3 rotate(const Vec3& p, const Vec3& o, const Vec3& a, double t) {
    const Vec3 v = sub(p, o);
    const double c = std::cos(t), s = std::sin(t);
    const Vec3 x = cross(a, v);
    const double d = dot(a, v);
    return add3(o, {v[0]*c + x[0]*s + a[0]*d*(1 - c), v[1]*c + x[1]*s + a[1]*d*(1 - c), v[2]*c + x[2]*s + a[2]*d*(1 - c)});
}

// Where the face is on this plan, in the plan frame.
struct FaceFrame {
    bool humanoid = false;
    int head = -1;
    std::vector<int> eyes;                 // sensor parts on the head
    Vec3 fwd{0, 0, 1}, up{0, 1, 0}, lat{1, 0, 0};
    Vec3 mouth;                            // centre of the mouth seam (humanoid) / front of the gape (animal)
    Vec3 pivot;                            // the jaw's hinge
    double unit = 1;                       // humanoid: figure height; animal: head vertical radius
    // Animal head axis.
    Vec3 base, tip;
    double length = 0, cornerS = .45;      // the gape runs from cornerS of the head axis to its tip
    double seam = 0;                       // half width of the lip seam ramp (metres)
    bool ok = false;
    bool opens = true;                     // false: the head carries a beak (it opens on its own bones)
};

inline std::array<double, 2> radiiAt(const Part& p, double s) {
    // Station radii interpolated at fraction s of the axis polyline length.
    double total = 0;
    std::vector<double> at{0};
    for (size_t i = 1; i < p.points.size(); ++i) at.push_back(total += norm3(sub(p.points[i], p.points[i - 1])));
    const double want = s*total;
    for (size_t i = 1; i < at.size(); ++i)
        if (want <= at[i] || i + 1 == at.size()) {
            const double t = at[i] > at[i - 1] ? std::clamp((want - at[i - 1])/(at[i] - at[i - 1]), 0., 1.) : 0;
            return {p.radii[i - 1][0] + (p.radii[i][0] - p.radii[i - 1][0])*t, p.radii[i - 1][1] + (p.radii[i][1] - p.radii[i - 1][1])*t};
        }
    return {p.radii.back()[0], p.radii.back()[1]};
}

inline FaceFrame frame(const Plan& plan) {
    FaceFrame f;
    const auto h = humanoidParts(plan);
    if (h.head >= 0 && h.lips >= 0 && h.brows.size() == 2 && h.eyes.size() == 2) {
        f.humanoid = true;
        f.head = h.head;
        f.eyes = h.eyes;
        const Part& lips = plan.parts[size_t(h.lips)];
        const Part& head = plan.parts[size_t(h.head)];
        double rv = 0;
        for (const auto& r : head.radii) rv = std::max(rv, r[1]);
        f.unit = rv/.058;   // MorphHumanoid.h: the head's largest half depth is .058 of the height
        f.mouth = lips.points[1];
        const double H = f.unit;
        f.pivot = {0, f.mouth[1] + .022*H, -.004*H};
        f.seam = .0012*H;
        f.ok = true;
        return f;
    }
    // Animal: the head with the most eyes, then the largest.
    double best = -1;
    for (size_t i = 0; i < plan.parts.size(); ++i) {
        const Part& p = plan.parts[i];
        if (p.plant || p.role != "head" || p.points.size() < 2) continue;
        int eyes = 0;
        for (const auto& q : plan.parts) eyes += q.parent == int(i) && q.role == "sensor";
        double r = 0;
        for (const auto& x : p.radii) r = std::max(r, std::max(x[0], x[1]));
        const double score = eyes*10 + r;
        if (score > best) best = score, f.head = int(i);
    }
    if (f.head < 0) return f;
    const Part& head = plan.parts[size_t(f.head)];
    for (size_t i = 0; i < plan.parts.size(); ++i) {
        if (plan.parts[i].parent == f.head && plan.parts[i].role == "sensor") f.eyes.push_back(int(i));
        if (plan.parts[i].parent == f.head && plan.parts[i].role == "beak") f.opens = false;
    }
    f.base = head.points.front();
    f.tip = head.points.back();
    f.length = norm3(sub(f.tip, f.base));
    if (!(f.length > 0)) return f;
    Vec3 axis = unit3(sub(f.tip, f.base));
    // A head pointing up or down (a periscope, a medusa bell) has no jaw to drop: face +Z.
    if (std::fabs(axis[1]) > .75) return f;
    f.fwd = axis;
    f.up = unit3(sub(Vec3{0, 1, 0}, scale3(axis, axis[1])));
    f.lat = cross(f.up, f.fwd);
    const auto r1 = radiiAt(head, 1.);
    const auto rc = radiiAt(head, f.cornerS);
    f.unit = std::max(rc[1], 1e-4);
    // The gape: a little below the axis; its front past the tip by most of the end dome.
    f.mouth = add3(add3(f.tip, scale3(f.fwd, .7*std::max(r1[0], r1[1]))), scale3(f.up, -.30*r1[1]));
    f.pivot = add3(add3(f.base, scale3(f.fwd, .25*f.length)), scale3(f.up, -.15*f.unit));
    f.seam = .07*f.unit;
    f.ok = true;
    return f;
}

// Signed height of v above the mouth plane (the plane through the gape, normal `up`).
inline double above(const FaceFrame& f, const Vec3& v) {
    if (f.humanoid) return v[1] - f.mouth[1];
    // The animal gape plane holds the lateral axis and the line from the corner to the front.
    return dot(sub(v, f.mouth), f.up);
}
// Along the head axis from the base (fraction of its length); humanoid: unused.
inline double along(const FaceFrame& f, const Vec3& v) { return dot(sub(v, f.base), f.fwd)/f.length; }

// How much of the mouth opening v lies in (0..1, before the seam ramp).
inline double opening(const FaceFrame& f, const Vec3& v) {
    if (f.humanoid) {
        const double H = f.unit;
        return (1 - smooth(.0085*H, .0125*H, std::fabs(v[0])))*smooth(.030*H, .045*H, v[2]);
    }
    return smooth(f.cornerS, f.cornerS + .1, along(f, v));
}
// Weight of the lower jaw at v (1 moves with the jaw, 0 stays).
// side: inside the cut opening, 1 for a vertex of the lower lip side, 0 for the upper, -1 unknown.
inline double lowerJaw(const FaceFrame& f, const Vec3& v, int lip = -1) {
    // Inside the opening the mouth is cut (refineFace): each side moves whole. Past its corners
    // the skin stretches over the seam ramp.
    const double open = opening(f, v);
    const double ramp = smooth(-f.seam, f.seam, -above(f, v));
    const double l = lip >= 0 ? double(lip) : open > .05 ? (above(f, v) < 0 ? 1. : 0.) : ramp;
    if (f.humanoid) {
        const double H = f.unit;
        // In front of the hinge, above the throat, inside the head's width.
        return l*smooth(-.03*H, .005*H, v[2])*smooth(.852*H, .884*H, v[1])*(1 - smooth(.045*H, .06*H, std::fabs(v[0])));
    }
    const double s = along(f, v);
    const double side = std::fabs(dot(sub(v, f.base), f.lat));
    return l*smooth(.05, .30, s)*(1 - smooth(2.2*f.unit, 3.*f.unit, side));
}

inline bool movable(const Plan& plan, const FaceFrame& f, int part) {
    if (part < 0) return false;
    const Part& p = plan.parts[size_t(part)];
    if (std::find(f.eyes.begin(), f.eyes.end(), part) != f.eyes.end()) return false;
    if (p.role == "sensor" || p.role == "horn" || p.role == "antenna") return false;
    return true;
}

// Whether v is in the mouth bag of refineFace: on the seam plane, inside the head, in front of the
// mouth corners.
inline bool inBag(const Plan& plan, const FaceFrame& f, const Vec3& v) {
    if (std::fabs(above(f, v)) > .35*f.seam) return false;
    if (f.humanoid) {
        const double H = f.unit;
        return std::fabs(v[0]) < .013*H && v[2] > .008*H && v[2] < .056*H;
    }
    const Part& head = plan.parts[size_t(f.head)];
    const double s = along(f, v);
    if (s < f.cornerS - .02) return false;
    const auto r = radiiAt(head, std::clamp(s, 0., 1.));
    const Vec3 d = sub(v, f.base);
    return std::fabs(dot(d, f.lat)) < .8*r[0];
}

}  // namespace face

// Refine the faces around the mouth and add the mouth cavity (part = the head). Positions, faces
// and parts as a mesher returns them; call before makeSurface. Returns false (nothing changed)
// when the plan has no face.
inline bool refineFace(const Plan& plan, std::vector<Vec3>& positions, std::vector<std::array<int, 3>>& faces,
                       std::vector<int>& parts, int rounds = 3) {
    using namespace face;
    const FaceFrame f = frame(plan);
    if (!f.ok || !f.opens) return false;
    const double target = 1.6*f.seam;
    auto inRegion = [&](const Vec3& v) {
        if (std::fabs(above(f, v)) > 4*f.seam + target) return false;
        return opening(f, v) > 0 || lowerJaw(f, v) > 0;
    };
    for (int round = 0; round < rounds; ++round) {
        std::map<std::pair<int, int>, int> split;   // edge -> midpoint vertex
        auto key = [](int a, int b) { return std::make_pair(std::min(a, b), std::max(a, b)); };
        for (size_t t = 0; t < faces.size(); ++t) {
            if (!movable(plan, f, parts[t])) continue;
            const auto& fc = faces[t];
            bool near = false;
            double longest = 0;
            for (int k = 0; k < 3; ++k) {
                near |= inRegion(positions[size_t(fc[size_t(k)])]);
                longest = std::max(longest, norm3(sub(positions[size_t(fc[size_t(k)])], positions[size_t(fc[size_t((k + 1) % 3)])])));
            }
            if (!near || longest <= target) continue;
            for (int k = 0; k < 3; ++k) split.emplace(key(fc[size_t(k)], fc[size_t((k + 1) % 3)]), -1);
        }
        if (split.empty()) break;
        for (auto& [e, m] : split) {
            m = int(positions.size());
            positions.push_back(scale3(add3(positions[size_t(e.first)], positions[size_t(e.second)]), .5));
        }
        std::vector<std::array<int, 3>> out;
        std::vector<int> outParts;
        for (size_t t = 0; t < faces.size(); ++t) {
            const auto fc = faces[t];
            int mid[3];
            int n = 0;
            for (int k = 0; k < 3; ++k) {
                auto it = split.find(key(fc[size_t(k)], fc[size_t((k + 1) % 3)]));
                mid[k] = it == split.end() ? -1 : it->second;
                n += mid[k] >= 0;
            }
            auto put = [&](int a, int b, int c) { out.push_back({a, b, c}); outParts.push_back(parts[t]); };
            const int a = fc[0], b = fc[1], c = fc[2];
            if (n == 0) put(a, b, c);
            else if (n == 3) {
                put(a, mid[0], mid[2]); put(mid[0], b, mid[1]); put(mid[2], mid[1], c); put(mid[0], mid[1], mid[2]);
            } else if (n == 1) {
                const int k = mid[0] >= 0 ? 0 : mid[1] >= 0 ? 1 : 2;
                const int p = fc[size_t(k)], q = fc[size_t((k + 1) % 3)], r = fc[size_t((k + 2) % 3)], m = mid[k];
                put(p, m, r); put(m, q, r);
            } else {
                // Two split edges: the unsplit one is k; fan from its opposite corner's midpoints.
                const int k = mid[0] < 0 ? 0 : mid[1] < 0 ? 1 : 2;
                const int p = fc[size_t(k)], q = fc[size_t((k + 1) % 3)], r = fc[size_t((k + 2) % 3)];
                const int mqr = mid[(k + 1) % 3], mrp = mid[(k + 2) % 3];
                put(mqr, r, mrp); put(p, q, mqr); put(p, mqr, mrp);
            }
        }
        faces = std::move(out);
        parts = std::move(outParts);
    }
    // Cut the mouth: inside the opening, vertices shared by faces above and below the seam are
    // split (the copies stay at one place: closed, the lips touch), so the jaw opens a slit instead
    // of stretching skin across it. The slit is lined with a mouth bag: from each lip edge a wall
    // runs inward along the seam plane (zero thickness when closed, inside the head) and the two
    // walls are joined at the back, so an open mouth always shows its dark lining.
    {
        std::map<int, int> lowerCopy;
        std::vector<signed char> side(faces.size(), 0);   // 1 above, -1 below, 0 not cut (signed: plain char is unsigned on arm64)
        std::vector<int> touchesUp(positions.size(), 0), touchesDown(positions.size(), 0);
        for (size_t t = 0; t < faces.size(); ++t) {
            if (!movable(plan, f, parts[t])) continue;
            Vec3 c{0, 0, 0};
            for (int k = 0; k < 3; ++k) c = add3(c, scale3(positions[size_t(faces[t][size_t(k)])], 1./3));
            if (opening(f, c) <= .05 || std::fabs(above(f, c)) > 6*f.seam) continue;
            side[t] = above(f, c) < 0 ? -1 : 1;
            for (int k = 0; k < 3; ++k) (side[t] > 0 ? touchesUp : touchesDown)[size_t(faces[t][size_t(k)])] = 1;
        }
        const size_t before = positions.size();
        for (size_t v = 0; v < before; ++v) {
            if (!touchesUp[v] || !touchesDown[v]) continue;
            lowerCopy[int(v)] = int(positions.size());
            positions.push_back(positions[v]);   // same place: closed, the lips touch
        }
        for (size_t t = 0; t < faces.size(); ++t)
            if (side[t] < 0)
                for (auto& x : faces[t]) if (auto it = lowerCopy.find(x); it != lowerCopy.end()) x = it->second;
    }
    return true;
}

// The mouth bag on the cut of refineFace, once the surface is final (after any relaxing of folds,
// before unwrap): from each lip edge a wall runs inward along the seam plane, just over (roof) and
// under (floor) it, and a back wall joins them. Flat inside the head when closed; an open mouth
// always shows its dark lining. Returns the number of lip edges lined.
inline int addMouthBag(const Plan& plan, Surface& s) {
    using namespace face;
    const FaceFrame f = frame(plan);
    if (!f.ok || !f.opens) return 0;
    auto& positions = s.positions;
    // Boundary edges of the cut: an edge with one face, both ends on the seam inside the opening.
    std::map<std::pair<int, int>, int> count;
    for (size_t t = 0; t < s.faceParts.size(); ++t)
        for (int k = 0; k < 3; ++k) {
            const int x = s.indices[3*t + k], y = s.indices[3*t + (k + 1) % 3];
            count[{std::min(x, y), std::max(x, y)}]++;
        }
    auto onSeam = [&](int v) { return opening(f, positions[size_t(v)]) > .05 && std::fabs(above(f, positions[size_t(v)])) < 2*f.seam; };
    std::vector<std::pair<int, int>> edges;   // upper lip edges, in their face's winding
    std::map<std::array<float, 3>, int> lowerAt;   // lower lip vertex by position
    for (size_t t = 0; t < s.faceParts.size(); ++t) {
        Vec3 c{0, 0, 0};
        for (int k = 0; k < 3; ++k) c = add3(c, scale3(positions[size_t(s.indices[3*t + k])], 1./3));
        for (int k = 0; k < 3; ++k) {
            const int x = s.indices[3*t + k], y = s.indices[3*t + (k + 1) % 3];
            if (count[{std::min(x, y), std::max(x, y)}] != 1 || !onSeam(x) || !onSeam(y)) continue;
            if (above(f, c) > 0) edges.push_back({x, y});
            else for (int v : {x, y}) lowerAt[{(float)positions[size_t(v)][0], (float)positions[size_t(v)][1], (float)positions[size_t(v)][2]}] = v;
        }
    }
    std::vector<std::array<int, 3>> faces;
    auto lowerOf = [&](int v) {
        auto it = lowerAt.find({(float)positions[size_t(v)][0], (float)positions[size_t(v)][1], (float)positions[size_t(v)][2]});
        return it == lowerAt.end() ? -1 : it->second;
    };
    const size_t before = positions.size();
    std::vector<int> parts;
        // The bag: two inner rows per lip vertex, just over and under the seam plane, drawn in.
    std::map<int, std::pair<int, int>> inner;   // upper lip vertex -> (inner upper, inner lower)
        auto innerOf = [&](int v) {
            auto it = inner.find(v);
            if (it != inner.end()) return it->second;
            const Vec3 p = positions[size_t(v)];
            Vec3 in;
            if (f.humanoid) in = {p[0]*.5, p[1], std::max(p[2] - .035*f.unit, .012*f.unit)};
            else {
                const Vec3 r = sub(p, f.base);
                const Vec3 axis = add3(f.base, scale3(f.fwd, dot(r, f.fwd)));
                const Vec3 toward = sub(axis, p);
                in = add3(p, scale3(sub(toward, scale3(f.up, dot(toward, f.up))), .75));
            }
            in = add3(in, scale3(f.up, -above(f, in)));   // on the seam plane
            const int a = int(positions.size());
            positions.push_back(add3(in, scale3(f.up, .3*f.seam)));
            positions.push_back(add3(in, scale3(f.up, -.3*f.seam)));
            return inner[v] = {a, a + 1};
        };
        auto quad = [&](int a, int b, int c, int d, const Vec3& want) {
            // a b c d around; flipped so the normal faces `want` (into the open mouth). Every
            // triangle gets its own corners: flat shaded, so no corner normal can face backward
            // however the thin bag folds.
            auto tri = [&](int x, int y, int z) {
                const Vec3 n = cross(sub(positions[size_t(y)], positions[size_t(x)]), sub(positions[size_t(z)], positions[size_t(x)]));
                if (!(dot(n, n) > 0)) return;
                if (dot(n, want) < 0) std::swap(y, z);
                const int k = int(positions.size());
                for (int v : {x, y, z}) positions.push_back(positions[size_t(v)]);
                faces.push_back({k, k + 1, k + 2});
                parts.push_back(f.head);
            };
            tri(a, b, c);
            tri(a, c, d);
        };
        // The bag has its own copies of the lip edge vertices: its walls fold flat against the lips
        // when closed, and shared vertices would average their normals into folds.
        std::map<int, int> own;
        auto dup = [&](int v) {
            auto it = own.find(v);
            if (it != own.end()) return it->second;
            positions.push_back(positions[size_t(v)]);
            return own[v] = int(positions.size()) - 1;
        };
        for (auto [x0, y0] : edges) {
            const int lx0 = lowerOf(x0), ly0 = lowerOf(y0);
            if (lx0 < 0 || ly0 < 0) continue;
            const auto ix = innerOf(x0), iy = innerOf(y0);
            const int x = dup(x0), y = dup(y0), lx = dup(lx0), ly = dup(ly0);
            const Vec3 mid = scale3(add3(positions[size_t(x)], positions[size_t(y)]), .5);
            const Vec3 back = sub(mid, positions[size_t(ix.first)]);   // from the bag's back toward the lips
            quad(x, y, iy.first, ix.first, scale3(f.up, -1));         // roof
            quad(ix.second, iy.second, ly, lx, f.up);                 // floor
            quad(ix.first, iy.first, iy.second, ix.second, back);     // back wall
        }
    // Drop the template vertices (inner rows, lip copies) no triangle uses: only the triangles' own
    // corners stay.
    {
        std::vector<int> remap(positions.size(), -1);
        for (size_t i = 0; i < before; ++i) remap[i] = int(i);
        std::vector<Vec3> kept(positions.begin(), positions.begin() + long(before));
        for (auto& fc : faces)
            for (auto& x : fc) {
                if (remap[size_t(x)] < 0) remap[size_t(x)] = int(kept.size()), kept.push_back(positions[size_t(x)]);
                x = remap[size_t(x)];
            }
        positions = std::move(kept);
    }
    for (auto& fc : faces) for (int k = 0; k < 3; ++k) s.indices.push_back(fc[size_t(k)]);
    s.faceParts.insert(s.faceParts.end(), parts.begin(), parts.end());
    for (size_t i = before; i < positions.size(); ++i) s.colors.push_back({.07, .018, .02, 1});
    for (size_t i = s.normals.size(); i < positions.size(); ++i) s.normals.push_back({0, 1, 0});
    s.normals = angleNormals(positions, s.indices);
    return int(edges.size());
}

// Dark mouth lining on the bag and a dark line between the lips (after paintCoat and addMouthBag).
inline void paintMouth(const Plan& plan, Surface& s) {
    using namespace face;
    const FaceFrame f = frame(plan);
    if (!f.ok || !f.opens) return;
    for (size_t i = 0; i < s.positions.size(); ++i) {
        if (s.colors[i] == Vec4{.07, .018, .02, 1}) continue;   // the bag (addMouthBag)
        if (inBag(plan, f, s.positions[i])) { s.colors[i] = {.07, .018, .02, 1}; continue; }
        const double band = (1 - smooth(.25*f.seam, (f.humanoid ? 1.2 : .6)*f.seam, std::fabs(above(f, s.positions[i]))))*smooth(.05, .5, opening(f, s.positions[i]));
        for (int c = 0; c < 3; ++c) s.colors[i][c] += (std::array<double, 3>{.22, .06, .06}[c] - s.colors[i][c])*band;
    }
}

// Vertices of the mouth (bag and lip seam) where no fur grows (MorphFur.h FurOptions::bare).
inline std::vector<char> mouthMask(const Plan& plan, const Surface& s) {
    using namespace face;
    std::vector<char> out(s.positions.size(), 0);
    const FaceFrame f = frame(plan);
    if (!f.ok || !f.opens) return out;
    for (size_t i = 0; i < s.positions.size(); ++i)
        out[i] = inBag(plan, f, s.positions[i]) || (opening(f, s.positions[i]) > .05 && std::fabs(above(f, s.positions[i])) < .8*f.seam);
    return out;
}

// Blendshapes on the unwrapped surface (sources from unwrap weld the seams for the normals).
inline std::vector<MorphTarget> faceTargets(const Plan& plan, const Surface& s) {
    using namespace face;
    std::vector<MorphTarget> out;
    const FaceFrame f = frame(plan);
    if (!f.ok) return out;
    const size_t n = s.positions.size();
    std::vector<int> part(n, -1);
    for (size_t t = 0; t < s.faceParts.size(); ++t)
        for (int k = 0; k < 3; ++k) {
            int& p = part[size_t(s.indices[3*t + k])];
            if (p < 0) p = s.faceParts[t];
        }
    std::vector<char> moves(n);
    for (size_t i = 0; i < n; ++i) moves[i] = movable(plan, f, part[i]);
    // Which lip each vertex of the cut belongs to: the side of the seam its faces lie on (the two
    // copies of a cut vertex sit at one place, their faces tell them apart).
    std::vector<int> lower(n, 0), upper(n, 0), side(n, -1);
    for (size_t t = 0; t < s.faceParts.size(); ++t) {
        Vec3 c{0, 0, 0};
        for (int k = 0; k < 3; ++k) c = add3(c, scale3(s.positions[size_t(s.indices[3*t + k])], 1./3));
        if (opening(f, c) <= .05 || std::fabs(above(f, c)) > 6*f.seam) continue;
        for (int k = 0; k < 3; ++k) (above(f, c) < 0 ? lower : upper)[size_t(s.indices[3*t + k])]++;
    }
    for (size_t i = 0; i < n; ++i)
        if (lower[i] && !upper[i]) side[i] = 1;
        else if (upper[i] && !lower[i]) side[i] = 0;
    for (size_t i = 0; i < n; ++i)
        if (inBag(plan, f, s.positions[i])) side[i] = above(f, s.positions[i]) < 0;
    if (std::getenv("GENESIS_FACE_LOG")) {
        int mixed = 0, lo = 0, up = 0;
        for (size_t i = 0; i < n; ++i) mixed += lower[i] && upper[i], lo += side[i] == 1, up += side[i] == 0;
        std::fprintf(stderr, "face: cut lower %d upper %d mixed %d\n", lo, up, mixed);
    }
    using Field = std::function<Vec3(const Vec3&)>;
    size_t current = 0;   // vertex being evaluated (for the jaw's lip side)
    auto target = [&](const std::string& name, const Field& fn) {
        MorphTarget t;
        t.name = name;
        t.positions.assign(n, Vec3{0, 0, 0});
        bool any = false;
        for (size_t i = 0; i < n; ++i) {
            if (!moves[i]) continue;
            current = i;
            t.positions[i] = f32(fn(s.positions[i]));
            any |= dot(t.positions[i], t.positions[i]) > 0;
        }
        if (!any) return;
        // Normal offsets: angle normals of the moved welded mesh minus the rest ones.
        const bool welded = s.sources.size() == n;
        std::vector<int> id(n);
        size_t m = 0;
        std::map<int, int> slot;
        for (size_t i = 0; i < n; ++i) {
            const int src = welded ? s.sources[i] : int(i);
            auto it = slot.emplace(src, int(m)).first;
            if (it->second == int(m)) ++m;
            id[i] = it->second;
        }
        std::vector<Vec3> rest(m), moved(m);
        for (size_t i = 0; i < n; ++i) rest[size_t(id[i])] = s.positions[i], moved[size_t(id[i])] = add3(s.positions[i], t.positions[i]);
        std::vector<int> idx(s.indices.size());
        for (size_t i = 0; i < idx.size(); ++i) idx[i] = id[size_t(s.indices[i])];
        try {
            const auto a = angleNormals(rest, idx), b = angleNormals(moved, idx);
            t.normals.assign(n, Vec3{0, 0, 0});
            for (size_t i = 0; i < n; ++i)
                if (moves[i]) {
                    t.normals[i] = f32(sub(b[size_t(id[i])], a[size_t(id[i])]));
                }
        } catch (const std::exception&) {
            t.normals.clear();   // a face collapsed at full weight: positions only
        }
        out.push_back(std::move(t));
    };
    // jawOpen: the lower jaw turns about its hinge; the seam skin inside the opening is drawn in,
    // so the cavity shows between the lips.
    const double jaw = f.humanoid ? .30 : .38;   // radians at weight 1
    const Vec3 hinge = f.humanoid ? Vec3{1, 0, 0} : f.lat;
    if (f.opens) target("jawOpen", [&](const Vec3& v) {
        const double w = lowerJaw(f, v, side[current]);
        Vec3 d = scale3(sub(rotate(v, f.pivot, hinge, jaw), v), w);
        return d;
    });
    if (f.humanoid) {
        const double H = f.unit;
        for (double side : {1., -1.}) {
            const std::string LR = side > 0 ? "_L" : "_R";
            const Vec3 corner{side*.0115*H, f.mouth[1] + .0005*H, .0565*H};
            const Vec3 cheek{side*.025*H, f.mouth[1] + .020*H, .050*H};
            const Vec3 lid{side*.018*H, .927*H, .054*H}, upperLid{side*.018*H, .944*H, .056*H};
            const Vec3 brow{side*.019*H, .950*H, .060*H}, innerBrow{side*.010*H, .948*H, .061*H};
            const Vec3 wing{side*.008*H, .912*H, .064*H};
            target("mouthSmile" + LR, [&, corner, cheek, lid, side](const Vec3& v) {
                Vec3 d = scale3(Vec3{side*.0030*H, .0045*H, -.0022*H}, bump(v, corner, .007*H));
                d = add3(d, scale3(Vec3{side*.0006*H, .0022*H, .0016*H}, bump(v, cheek, .010*H)));
                return add3(d, scale3(Vec3{0, .0010*H, 0}, bump(v, lid, .005*H)));
            });
            target("mouthFrown" + LR, [&, corner, side](const Vec3& v) {
                Vec3 d = scale3(Vec3{side*.0010*H, -.0040*H, -.0004*H}, bump(v, corner, .0065*H));
                return add3(d, scale3(Vec3{0, .0007*H, .0007*H}, bump(v, Vec3{side*.004*H, .880*H, .055*H}, .006*H)));
            });
            target("browUp" + LR, [&, brow](const Vec3& v) { return scale3(Vec3{0, .0045*H, .0004*H}, bump(v, brow, .009*H)); });
            target("browDown" + LR, [&, innerBrow, side](const Vec3& v) {
                return scale3(Vec3{-side*.0016*H, -.0034*H, .0009*H}, bump(v, innerBrow, .0075*H));
            });
            target("eyeWide" + LR, [&, upperLid](const Vec3& v) { return scale3(Vec3{0, .0016*H, .0002*H}, bump(v, upperLid, .0055*H)); });
            target("eyeSquint" + LR, [&, lid, upperLid](const Vec3& v) {
                return add3(scale3(Vec3{0, .0014*H, .0003*H}, bump(v, lid, .005*H)), scale3(Vec3{0, -.0010*H, 0}, bump(v, upperLid, .005*H)));
            });
            target("noseSneer" + LR, [&, wing](const Vec3& v) { return scale3(Vec3{0, .0020*H, -.0003*H}, bump(v, wing, .005*H)); });
        }
        target("mouthPucker", [&](const Vec3& v) {
            Vec3 d{0, 0, 0};
            for (double side : {1., -1.})
                d = add3(d, scale3(Vec3{-side*.0035*H, 0, .0018*H}, bump(v, Vec3{side*.0115*H, f.mouth[1], .0565*H}, .006*H)));
            return add3(d, scale3(Vec3{0, 0, .0022*H}, bump(v, Vec3{0, f.mouth[1], .059*H}, .007*H)));
        });
        return out;
    }
    // Animal head.
    const Part& head = plan.parts[size_t(f.head)];
    if (f.opens) target("snarl", [&](const Vec3& v) {
        const double h = above(f, v), sa = along(f, v);
        if (h < 0) return Vec3{0, 0, 0};
        const double lip = (1 - smooth(.0, .55*f.unit, h))*smooth(f.cornerS, f.cornerS + .2, sa);
        const double side = std::fabs(dot(sub(v, f.base), f.lat))/std::max(radiiAt(head, std::clamp(sa, 0., 1.))[0], 1e-6);
        const double wrinkle = smooth(.55, .8, sa)*(1 - smooth(.85, 1.05, sa))*smooth(.4*f.unit, .9*f.unit, h);
        return add3(scale3(f.up, .16*f.unit*lip*(.5 + .5*std::min(side, 1.))), scale3(f.fwd, -.06*f.unit*wrinkle));
    });
    if (f.opens) target("sniff", [&](const Vec3& v) {
        const double sa = along(f, v);
        const double w = smooth(.85, 1.1, sa)*smooth(-.2*f.unit, .2*f.unit, above(f, v));
        return add3(scale3(f.up, .06*f.unit*w), scale3(f.fwd, -.03*f.unit*w));
    });
    std::vector<std::pair<Vec3, double>> eyes;   // root on the head surface, eye radius
    for (int e : f.eyes) {
        const Part& p = plan.parts[size_t(e)];
        eyes.push_back({p.points.front(), std::max(p.radii.front()[0], p.radii.front()[1])});
    }
    auto lids = [&](double sign) {
        return [&, sign](const Vec3& v) {
            Vec3 d{0, 0, 0};
            for (auto [c, r] : eyes) {
                const double h = dot(sub(v, c), f.up);
                const double w = bump(v, c, 1.6*r);
                // Wide: the lid skin above the eye lifts; narrow: the lids close in from above and below.
                if (sign > 0) d = add3(d, scale3(f.up, .45*r*w*smooth(-.2*r, .6*r, h)));
                else d = add3(d, scale3(f.up, -.40*r*w*(smooth(-.2*r, .6*r, h) - (1 - smooth(-.8*r, .2*r, h)))));
            }
            return d;
        };
    };
    if (!eyes.empty()) {
        target("eyeWide", lids(1));
        target("eyeNarrow", lids(-1));
    }
    return out;
}

// Humanoid expressions as weights (layer them over any body clip; Blink stays on the eye bones):
//   Talk      1.6 s loop: the jaw opens and closes at a speech rhythm, lips round now and then
//   Smile     corners up and back, cheeks raised, a slight squint
//   Frown     corners down, brows drawn down and in
//   Surprise  brows high, eyes wide, the jaw dropped
inline std::vector<AnimClip> faceExpressionClips(const std::vector<MorphTarget>& targets) {
    std::vector<AnimClip> out;
    auto has = [&](const char* n) { for (auto& t : targets) if (t.name == n) return true; return false; };
    if (!has("mouthSmile_L") || !has("jawOpen")) return out;
    auto held = [&](const char* name, std::map<std::string, double> w) {
        AnimClip c;
        c.name = name;
        c.times = {0, 2};
        for (auto& [k, v] : w) c.morphs.push_back({k, {v, v}});
        out.push_back(std::move(c));
    };
    {
        AnimClip c;
        c.name = "Talk";
        std::vector<double> jaw, pucker;
        for (int k = 0; k <= 32; ++k) {
            const double s = 1.6*k/32;
            double open = std::clamp(.55*std::sin(2*PI*s*2.5) + .35*std::sin(2*PI*s*3.75 + 1) + .2, 0., 1.);
            double round = std::clamp(.6*std::sin(2*PI*s*1.25 + 2), 0., 1.);
            if (k == 0 || k == 32) open = round = 0;
            c.times.push_back(s);
            jaw.push_back(.55*open);
            pucker.push_back(.7*round);
        }
        c.morphs.push_back({"jawOpen", jaw});
        c.morphs.push_back({"mouthPucker", pucker});
        out.push_back(std::move(c));
    }
    held("Smile", {{"mouthSmile_L", 1}, {"mouthSmile_R", 1}, {"eyeSquint_L", .35}, {"eyeSquint_R", .35}, {"browUp_L", .2}, {"browUp_R", .2}});
    held("Frown", {{"mouthFrown_L", 1}, {"mouthFrown_R", 1}, {"browDown_L", 1}, {"browDown_R", 1}, {"noseSneer_L", .3}, {"noseSneer_R", .3}});
    held("Surprise", {{"browUp_L", 1}, {"browUp_R", 1}, {"eyeWide_L", 1}, {"eyeWide_R", 1}, {"jawOpen", .65}});
    return out;
}

// Face weights on the Fear / Threat / Curious clips (MorphEmotion.h), keyed on each clip's own times.
inline void emotionFaces(const std::vector<MorphTarget>& targets, std::vector<AnimClip>& clips) {
    std::set<std::string> names;
    for (auto& t : targets) names.insert(t.name);
    const bool human = names.count("mouthSmile_L") > 0;
    for (auto& c : clips) {
        if (c.times.size() < 2) continue;
        const double T = c.times.back();
        auto track = [&](const std::string& name, auto fn) {
            if (!names.count(name)) return;
            std::vector<double> k;
            for (double t : c.times) k.push_back(std::clamp(fn(t/T), 0., 1.));
            c.morphs.push_back({name, k});
        };
        if (c.name == "Threat") {
            if (human) {
                for (const char* n : {"browDown_L", "browDown_R"}) track(n, [](double) { return 1.; });
                for (const char* n : {"noseSneer_L", "noseSneer_R"}) track(n, [](double) { return 1.; });
                track("jawOpen", [](double u) { return .25 + .05*std::sin(2*PI*u); });
            } else {
                track("snarl", [](double u) { return .9 + .1*std::sin(2*PI*2*u); });
                track("jawOpen", [](double u) { return .45 + .1*std::sin(2*PI*u); });
                track("eyeNarrow", [](double) { return .7; });
            }
        } else if (c.name == "Fear") {
            if (human) {
                for (const char* n : {"browUp_L", "browUp_R", "eyeWide_L", "eyeWide_R"}) track(n, [](double) { return 1.; });
                for (const char* n : {"mouthFrown_L", "mouthFrown_R"}) track(n, [](double) { return .5; });
                track("jawOpen", [](double u) { return .2 + .1*std::sin(2*PI*2*u); });
            } else {
                track("eyeWide", [](double) { return 1.; });
                track("jawOpen", [](double u) { return .12 + .12*std::sin(2*PI*2*u); });   // panting
            }
        } else if (c.name == "Curious") {
            if (human) {
                track("browUp_L", [](double) { return .7; });
                track("browUp_R", [](double) { return .2; });
                track("eyeWide_L", [](double) { return .4; });
                track("eyeWide_R", [](double) { return .4; });
            } else {
                track("eyeWide", [](double) { return .45; });
                track("sniff", [](double u) { return std::max(0., std::sin(2*PI*4*u)); });
            }
        }
    }
}

}  // namespace aiverse::genesis::morph
