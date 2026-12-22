#pragma once
// Measures a finished body for Mechanics.h: the baked skin, its skeleton and its walk clip in,
// kilograms, square metres and joint positions out (docs/mechanics.md).
//
// Nothing here reads the body plan's lengths or widths, only the mesh. Of the morphospace plan it
// uses the role of each part (which faces are a leg, a wing, a neck) and, for the skeleton, the
// joints. So any mesher and any new anatomy can be measured, as long as parts keep their roles.
//
//   volume     columns along Y through the skin; inside is where the winding number is positive, so
//              overlapping shells count once
//   parts      each piece of a column belongs to the nearest part axis: mass of neck, head, tail
//   sections   the skin cut across a leg piece; the loop around the axis gives its area
//   posture    joints of the Walk clip at mid-stance of each leg; without a clip the rest pose
//   feet       the lowest skin of each leg; their convex hull is the support
#include "Mechanics.h"
#include "MorphGlb.h"
#include <algorithm>
#include <map>
#include <numeric>

namespace aiverse::genesis::morph {

struct MeasureOptions {
    double insulation = 0;     // fur or feather depth, m; 0 = as drawn without a coat (Bake.h): 1.2 % of the extent
    int columns = 260;         // along the longest horizontal extent
};

namespace measure {

inline double dist2(const Vec3& p, const Vec3& a, const Vec3& b, double& t) {
    const Vec3 d = sub(b, a), e = sub(p, a);
    const double n = dot(d, d);
    t = n > 0 ? std::clamp(dot(e, d)/n, 0., 1.) : 0;
    const Vec3 q = sub(e, scale(d, t));
    return dot(q, q);
}

// Welded triangles: the UV stage duplicates vertices along seams.
struct Mesh3 {
    std::vector<Vec3> p;
    std::vector<std::array<int, 3>> f;
    std::vector<int> part;
};
inline Mesh3 weld(const Surface& s) {
    Mesh3 m;
    std::map<Vec3, int> at;
    std::vector<int> index(s.positions.size());
    for (size_t i = 0; i < s.positions.size(); ++i) {
        auto [it, fresh] = at.try_emplace(s.positions[i], int(m.p.size()));
        if (fresh) m.p.push_back(s.positions[i]);
        index[i] = it->second;
    }
    for (size_t i = 0; i < s.faces(); ++i) {
        const std::array<int, 3> t{index[size_t(s.indices[3*i])], index[size_t(s.indices[3*i + 1])], index[size_t(s.indices[3*i + 2])]};
        if (t[0] == t[1] || t[1] == t[2] || t[0] == t[2]) continue;
        m.f.push_back(t);
        m.part.push_back(s.faceParts[i]);
    }
    return m;
}

// Every crossing of the grid lines along `axis` with the faces `keep` lets through.
struct Hit { double at; int sign, part; };
struct Columns {
    int nx = 0, ny = 0;
    double cell = 0, x0 = 0, y0 = 0;
    std::vector<std::vector<Hit>> hits;
    double cellArea() const { return cell*cell; }
};
template <class Keep>
inline Columns columns(const Mesh3& m, int axis, double cell, Keep keep) {
    const size_t a = size_t(axis), u = (a + 1)%3, v = (a + 2)%3;
    Columns c;
    c.cell = cell;
    double lo[2] = {INFINITY, INFINITY}, hi[2] = {-INFINITY, -INFINITY};
    for (const auto& p : m.p) {
        lo[0] = std::min(lo[0], p[u]); hi[0] = std::max(hi[0], p[u]);
        lo[1] = std::min(lo[1], p[v]); hi[1] = std::max(hi[1], p[v]);
    }
    // Off the round numbers symmetric bodies put their edges on.
    c.x0 = lo[0] - .3819660*cell; c.y0 = lo[1] - .2360680*cell;
    c.nx = int((hi[0] - c.x0)/cell) + 2; c.ny = int((hi[1] - c.y0)/cell) + 2;
    c.hits.resize(size_t(c.nx)*size_t(c.ny));
    for (size_t f = 0; f < m.f.size(); ++f) {
        if (!keep(m.part[f])) continue;
        const Vec3 &p = m.p[size_t(m.f[f][0])], &q = m.p[size_t(m.f[f][1])], &r = m.p[size_t(m.f[f][2])];
        const double area = (q[u] - p[u])*(r[v] - p[v]) - (q[v] - p[v])*(r[u] - p[u]);
        if (area == 0) continue;
        const int i0 = int(std::ceil((std::min({p[u], q[u], r[u]}) - c.x0)/cell)), i1 = int(std::floor((std::max({p[u], q[u], r[u]}) - c.x0)/cell));
        const int j0 = int(std::ceil((std::min({p[v], q[v], r[v]}) - c.y0)/cell)), j1 = int(std::floor((std::max({p[v], q[v], r[v]}) - c.y0)/cell));
        for (int j = j0; j <= j1; ++j)
            for (int i = i0; i <= i1; ++i) {
                const double x = c.x0 + i*cell, y = c.y0 + j*cell;
                const double b = ((x - p[u])*(r[v] - p[v]) - (y - p[v])*(r[u] - p[u]))/area;
                const double g = ((q[u] - p[u])*(y - p[v]) - (q[v] - p[v])*(x - p[u]))/area;
                if (b < 0 || g < 0 || b + g > 1) continue;
                c.hits[size_t(j)*size_t(c.nx) + size_t(i)].push_back({p[a] + b*(q[a] - p[a]) + g*(r[a] - p[a]), area < 0 ? 1 : -1, m.part[f]});
            }
    }
    for (auto& h : c.hits) std::sort(h.begin(), h.end(), [](const Hit& x, const Hit& y) { return x.at != y.at ? x.at < y.at : x.sign > y.sign; });
    return c;
}
template <class Keep>
inline double shadow(const Mesh3& m, int axis, double cell, Keep keep) {
    const auto c = columns(m, axis, cell, keep);
    return double(std::count_if(c.hits.begin(), c.hits.end(), [](const auto& h) { return !h.empty(); }))*c.cellArea();
}

// Area of the skin's cross-section at `at` across `dir`: the smallest loop that goes around the axis.
// `part`: prefer the loops with faces of that part. In a skin of overlapping pieces the smallest loop
// near a joint is often the closing tip of the neighbour (the end of the trunk inside the neck).
inline double section(const Mesh3& m, const Vec3& at, const Vec3& dir, int part = -1) {
    const double n = norm(dir);
    if (!(n > 0)) return 0;
    const Vec3 t = scale(dir, 1/n);
    const Vec3 hint = std::fabs(t[1]) < .9 ? Vec3{0, 1, 0} : Vec3{1, 0, 0};
    Vec3 u = cross(hint, t);
    u = scale(u, 1/norm(u));
    const Vec3 v = cross(t, u);
    std::vector<double> d(m.p.size());
    for (size_t i = 0; i < d.size(); ++i) {
        d[i] = dot(sub(m.p[i], at), t);
        if (d[i] == 0) d[i] = 1e-15;
    }
    // Each cut face joins two cut edges; the outline follows shared edges.
    struct Cut { std::pair<int, int> to; std::array<double, 4> line; bool own; };
    std::map<std::pair<int, int>, Cut> next;
    const auto point = [&](int a, int b) {
        const double k = d[size_t(a)]/(d[size_t(a)] - d[size_t(b)]);
        const Vec3 q = sub(add(m.p[size_t(a)], scale(sub(m.p[size_t(b)], m.p[size_t(a)]), k)), at);
        return std::array<double, 2>{dot(q, u), dot(q, v)};
    };
    for (size_t face = 0; face < m.f.size(); ++face) {
        const auto& f = m.f[face];
        std::pair<int, int> in{-1, -1}, outE{-1, -1};
        for (int k = 0; k < 3; ++k) {
            const int a = f[size_t(k)], b = f[size_t((k + 1)%3)];
            if (d[size_t(a)] < 0 && d[size_t(b)] > 0) in = {a, b};
            if (d[size_t(a)] > 0 && d[size_t(b)] < 0) outE = {b, a};   // both keyed (below, above)
        }
        if (in.first < 0 || outE.first < 0) continue;
        const auto p = point(in.first, in.second), q = point(outE.first, outE.second);
        next[in] = {outE, {p[0], p[1], q[0], q[1]}, part >= 0 && m.part[face] == part};
    }
    double best = 0;
    bool bestOwn = false;
    while (!next.empty()) {
        auto it = next.begin();
        const auto start = it->first;
        double area = 0, turn = 0;
        bool closed = false, own = false;
        while (it != next.end()) {
            const auto [to, s, mine] = it->second;
            own |= mine;
            const double c = s[0]*s[3] - s[1]*s[2];
            area += c/2;
            turn += std::atan2(c, s[0]*s[2] + s[1]*s[3]);
            next.erase(it);
            if (to == start) { closed = true; break; }
            it = next.find(to);
        }
        if (!closed || std::fabs(turn) < 3) continue;
        area = std::fabs(area);
        if (best == 0 || (own == bestOwn ? area < best : own)) best = area, bestOwn = own;
    }
    return best;
}

// Joints of a clip at one key, by the skeleton's own rules (identity rest rotations).
inline std::vector<Vec3> pose(const Skin& skin, const AnimClip* clip, size_t key) {
    const auto turn = [](const Vec4& q, const Vec3& p) {
        const Vec3 a{q[0], q[1], q[2]};
        const Vec3 c = scale(cross(a, p), 2);
        return add(add(p, scale(c, q[3])), cross(a, c));
    };
    const auto times = [](const Vec4& a, const Vec4& b) {
        return Vec4{a[3]*b[0] + a[0]*b[3] + a[1]*b[2] - a[2]*b[1], a[3]*b[1] - a[0]*b[2] + a[1]*b[3] + a[2]*b[0],
                    a[3]*b[2] + a[0]*b[1] - a[1]*b[0] + a[2]*b[3], a[3]*b[3] - a[0]*b[0] - a[1]*b[1] - a[2]*b[2]};
    };
    const size_t n = skin.bones.size();
    std::vector<Vec3> move(n), out(n);
    std::vector<Vec4> spin(n, Vec4{0, 0, 0, 1}), all(n);
    for (size_t j = 0; j < n; ++j) move[j] = skin.bones[j].translation;
    if (clip) {
        for (const auto& [b, k] : clip->translations) move[size_t(b)] = k[std::min(key, k.size() - 1)];
        for (const auto& [b, k] : clip->rotations) spin[size_t(b)] = k[std::min(key, k.size() - 1)];
    }
    for (size_t j = 0; j < n; ++j) {
        const int p = skin.bones[j].parent;
        out[j] = p < 0 ? move[j] : add(out[size_t(p)], turn(all[size_t(p)], move[j]));
        all[j] = p < 0 ? spin[j] : times(all[size_t(p)], spin[j]);
    }
    return out;
}

// Distance from the origin to the edge of the convex hull of the points; negative outside it.
inline double hullMargin(std::vector<std::array<double, 2>> p) {
    std::sort(p.begin(), p.end());
    p.erase(std::unique(p.begin(), p.end()), p.end());
    if (p.size() < 3) return -INFINITY;
    const auto turn = [](const auto& o, const auto& a, const auto& b) { return (a[0] - o[0])*(b[1] - o[1]) - (a[1] - o[1])*(b[0] - o[0]); };
    std::vector<std::array<double, 2>> h(2*p.size());
    size_t k = 0;
    for (size_t i = 0; i < p.size(); ++i) { while (k >= 2 && turn(h[k - 2], h[k - 1], p[i]) <= 0) --k; h[k++] = p[i]; }
    for (size_t i = p.size() - 1, t = k + 1; i > 0; --i) { while (k >= t && turn(h[k - 2], h[k - 1], p[i - 1]) <= 0) --k; h[k++] = p[i - 1]; }
    h.resize(k - 1);
    double inside = INFINITY, outside = INFINITY;
    bool in = true;
    for (size_t i = 0; i < h.size(); ++i) {
        const auto &a = h[i], &b = h[(i + 1)%h.size()];
        const double dx = b[0] - a[0], dy = b[1] - a[1], l = std::hypot(dx, dy);
        const double d = (a[0]*dy - a[1]*dx)/l;   // > 0 when the origin is on the inner side
        in &= d >= 0;
        inside = std::min(inside, d);
        const double t = std::clamp(-(a[0]*dx + a[1]*dy)/(l*l), 0., 1.);
        outside = std::min(outside, std::hypot(a[0] + t*dx, a[1] + t*dy));
    }
    return in ? inside : -outside;
}

}  // namespace measure

// `legParts`: the plan parts the gait walks on (GaitBinding::legParts); empty: every limb that reaches the ground.
inline mechanics::Body measureBody(const Plan& plan, const Surface& surface, const Skin& skin, const std::vector<AnimClip>& clips,
                                   std::vector<int> legParts = {}, const MeasureOptions& o = {}) {
    using namespace measure;
    mechanics::Body b;
    const size_t n = plan.parts.size();
    const Mesh3 m = weld(surface);
    require(!m.f.empty(), "nothing to measure");
    const auto under = [&](int part, auto&& test) {
        for (int p = part; p >= 0; p = plan.parts[size_t(p)].parent) if (test(plan.parts[size_t(p)].role)) return true;
        return false;
    };
    std::vector<char> wing(n), shed(n), front(n), tail(n);
    for (size_t i = 0; i < n; ++i) {
        wing[i] = under(int(i), [](const std::string& r) { return r == "wing" || r == "membrane"; });
        shed[i] = wing[i] || under(int(i), [](const std::string& r) { return r == "feather" || r == "antenna" || r == "horn" || r == "beak" || r == "plate"; });
        front[i] = under(int(i), [](const std::string& r) { return r == "neck" || r == "head"; });
        tail[i] = under(int(i), [](const std::string& r) { return r == "tail"; });
    }
    Vec3 lo{INFINITY, INFINITY, INFINITY}, hi{-INFINITY, -INFINITY, -INFINITY};
    for (const auto& p : m.p) for (size_t k = 0; k < 3; ++k) lo[k] = std::min(lo[k], p[k]), hi[k] = std::max(hi[k], p[k]);
    const double cell = std::max(hi[0] - lo[0], hi[2] - lo[2])/o.columns;

    // Volume, centre of mass and the overhanging parts.
    const auto nearest = [&](const Vec3& p) {
        size_t best = 0;
        double least = INFINITY;
        for (size_t i = 0; i < n; ++i) {
            const auto& q = plan.parts[i];
            for (size_t k = 0; k + 1 < q.points.size(); ++k) {
                double t;
                const double d2 = dist2(p, q.points[k], q.points[k + 1], t);
                const double r = (1 - t)*std::max(q.radii[k][0], q.radii[k][1]) + t*std::max(q.radii[k + 1][0], q.radii[k + 1][1]);
                const double d = std::sqrt(d2) - r;
                if (d < least) least = d, best = i;
            }
        }
        return best;
    };
    const auto col = columns(m, 1, cell, [](int) { return true; });
    double volume = 0;
    Vec3 com{0, 0, 0};
    std::vector<double> partVolume(n, 0);
    std::vector<Vec3> partCom(n, Vec3{0, 0, 0});
    size_t used = 0, open = 0;
    for (int j = 0; j < col.ny; ++j)
        for (int i = 0; i < col.nx; ++i) {
            const auto& h = col.hits[size_t(j)*size_t(col.nx) + size_t(i)];
            if (h.empty()) continue;
            ++used;
            int winding = 0;
            const double z = col.x0 + i*cell, x = col.y0 + j*cell;   // axes after Y: Z, X
            for (size_t k = 0; k < h.size(); ++k) {
                winding += h[k].sign;
                if (winding <= 0 || k + 1 == h.size()) continue;
                const double from = h[k].at, len = h[k + 1].at - from;
                if (len <= 0) continue;
                const int pieces = std::clamp(int(len/(4*cell)) + 1, 1, 64);
                for (int s = 0; s < pieces; ++s) {
                    const Vec3 p{x, from + len*(s + .5)/pieces, z};
                    const double v = len/pieces*col.cellArea();
                    const size_t part = nearest(p);
                    volume += v; com = add(com, scale(p, v));
                    partVolume[part] += v; partCom[part] = add(partCom[part], scale(p, v));
                }
            }
            open += winding != 0;
        }
    require(volume > 0, "the skin holds no volume");
    com = scale(com, 1/volume);
    b.volume = volume;
    b.openShare = double(open)/double(used);

    const std::string& cover = plan.parts.front().cover;
    // Flesh and bone weigh as water; a feathered outline holds air as well (0.7, our assumption).
    const double density = cover == "feathers" ? 700 : 1000;
    b.mass = density*volume;
    b.exoskeleton = cover == "chitin";
    b.feathered = cover == "feathers";
    for (size_t f = 0; f < m.f.size(); ++f) {
        if (shed[size_t(m.part[f])]) continue;
        const Vec3 &p = m.p[size_t(m.f[f][0])], &q = m.p[size_t(m.f[f][1])], &r = m.p[size_t(m.f[f][2])];
        b.skinArea += norm(cross(sub(q, p), sub(r, p)))/2;
    }
    const double extent = std::max({hi[0] - lo[0], hi[1] - lo[1], hi[2] - lo[2]});
    if (cover == "fur" || cover == "feathers") b.insulation = o.insulation > 0 ? o.insulation : std::clamp(.012*extent, .003, .05);
    const double thick = 4*volume/std::max(b.skinArea, 1e-12);   // of a cylinder with this volume and skin
    b.insulation = std::min(b.insulation, .3*thick);
    b.blubber = .15*thick;                                       // of the radius 30 %, as in seals

    const auto notWing = [&](int p) { return !wing[size_t(p)]; };
    b.sideArea = shadow(m, 0, cell, notWing);
    b.frontalArea = shadow(m, 2, cell, notWing);

    // Section of a part. A coarse contoured skin can draw a neck three times thinner than its plan: a flaw
    // of the mesh, not of the animal. Below kSkinKept of the plan the planned section is judged and
    // Body::thinnest tells it (check "skin").
    const auto cut = [&](size_t part, const Vec3& at, const Vec3& dir) {
        const double a = section(m, at, dir, int(part));
        const auto& p = plan.parts[part];
        if (a <= 0 || p.points.size() < 2) return a;
        size_t near = 0;
        double t = 0, least = INFINITY;
        for (size_t k = 0; k + 1 < p.points.size(); ++k) {
            double at01;
            const double d2 = dist2(at, p.points[k], p.points[k + 1], at01);
            if (d2 < least) least = d2, near = k, t = at01;
        }
        const auto r = [&](size_t axis) { return (1 - t)*p.radii[near][axis] + t*p.radii[near + 1][axis]; };
        const double planned = mechanics::kPi*r(0)*r(1);
        b.thinnest = std::min(b.thinnest, a/planned);
        return a < mechanics::kSkinKept*planned ? planned : a;
    };
    // Trunk section and what hangs from it.
    const auto& body = plan.parts.front();
    if (body.points.size() >= 2) {
        const auto [mid, r] = detail::sampleAxis(body, .5);
        (void)r;
        b.trunkArea = cut(0, mid, sub(body.points.back(), body.points.front()));
    }
    const auto hang = [&](const std::vector<char>& in, mechanics::Overhang& out) {
        size_t root = n;
        double v = 0;
        Vec3 c{0, 0, 0};
        for (size_t i = 0; i < n; ++i) {
            if (!in[i]) continue;
            if (root == n) root = i;
            v += partVolume[i]; c = add(c, partCom[i]);
        }
        if (root == n || v <= 0 || plan.parts[root].points.size() < 2) return;
        c = scale(c, 1/v);
        // The weakest place holds: neck sections near the root, with what is beyond them counted whole.
        const auto& p = plan.parts[root];
        for (double u : {.12, .25}) {
            const auto [at, r] = detail::sampleAxis(p, u);
            (void)r;
            const double a = cut(root, at, sub(p.points[1], p.points[0]));
            if (a > 0 && (out.area == 0 || a < out.area)) {
                out.area = a;
                out.arm = std::hypot(c[0] - at[0], c[2] - at[2]);
            }
        }
        if (out.area == 0) return;
        out.depth = 2*std::sqrt(out.area/mechanics::kPi);
        out.mass = density*v;
    };
    hang(front, b.neck);
    hang(tail, b.tail);

    // Legs: pieces between the skeleton's joints, sections in the rest pose, posture of the walk.
    if (legParts.empty()) {
        double ground = INFINITY;
        for (const auto& p : plan.parts) if (p.role == "limb") ground = std::min(ground, p.points.back()[1]);
        for (size_t i = 0; i < n; ++i) {
            const auto& p = plan.parts[i];
            if (p.role == "limb" && p.points.back()[1] < p.points.front()[1] && p.points.back()[1] - ground <= .35*(p.points.front()[1] - ground))
                legParts.push_back(int(i));
        }
        if (legParts.size() < 2) legParts.clear();
    }
    const AnimClip* walk = nullptr;
    for (const auto& c : clips) if (c.name == "Walk") walk = &c;
    std::vector<std::vector<Vec3>> frames;
    if (walk) for (size_t k = 0; k + 1 < walk->times.size(); ++k) frames.push_back(pose(skin, walk, k));
    if (frames.empty()) frames.push_back(pose(skin, nullptr, 0));
    std::vector<std::array<double, 2>> feet;
    std::vector<double> along;   // foot ahead of the centre of mass
    double floor = 0, half = 0;
    for (int part : legParts) {
        const auto& bones = skin.partBones[size_t(part)];
        std::vector<int> joints;
        for (int j : bones)
            if (joints.empty() || norm(sub(skin.bones[size_t(j)].pivot, skin.bones[size_t(joints.back())].pivot)) > 1e-6) joints.push_back(j);
        if (joints.size() < 2) continue;
        // Stance: the foot moves back over the ground at its lowest.
        const auto foot = [&](size_t k) { return frames[k][size_t(joints.back())]; };
        mechanics::Leg leg;
        size_t mid = 0;
        if (frames.size() > 1) {
            size_t down = 0;
            double nearHip = INFINITY;
            for (size_t k = 0; k < frames.size(); ++k) {
                if (foot((k + 1)%frames.size())[2] >= foot(k)[2]) continue;
                ++down;
                const double d = std::fabs(foot(k)[2] - frames[k][size_t(joints.front())][2]);
                if (d < nearHip) nearHip = d, mid = k;
            }
            leg.duty = std::clamp(double(down)/double(frames.size()), .3, .95);
        }
        const auto& now = frames[mid];
        const Vec3 toe = now[size_t(joints.back())];
        for (size_t k = 0; k + 1 < joints.size(); ++k) {
            const Vec3 ra = skin.bones[size_t(joints[k])].pivot, rb = skin.bones[size_t(joints[k + 1])].pivot;
            const Vec3 pa = now[size_t(joints[k])], pb = now[size_t(joints[k + 1])];
            const Vec3 d = sub(rb, ra);
            mechanics::Shaft s;
            s.length = norm(d);
            for (double u : {.3, .5, .7}) {
                const double a = cut(size_t(part), add(ra, scale(d, u)), d);
                if (a > 0 && (s.area == 0 || a < s.area)) s.area = a;
            }
            s.topArea = cut(size_t(part), add(ra, scale(d, .08)), d);
            if (s.topArea == 0) s.topArea = s.area;
            if (s.area == 0) continue;   // inside the trunk: no loop of its own
            s.outTop = std::hypot(pa[0] - toe[0], pa[2] - toe[2]);
            s.outBottom = std::hypot(pb[0] - toe[0], pb[2] - toe[2]);
            const Vec3 q = sub(pb, pa);
            s.tilt = std::acos(std::clamp(std::fabs(q[1])/std::max(norm(q), 1e-12), 0., 1.));
            leg.shafts.push_back(s);
        }
        if (leg.shafts.empty()) continue;
        // The foot: the lowest skin of this leg, digits included.
        std::vector<char> own(m.p.size(), 0);
        double low = INFINITY;
        for (size_t f = 0; f < m.f.size(); ++f) {
            bool mine = false;
            for (int p = m.part[f]; p >= 0 && !mine; p = plan.parts[size_t(p)].parent) mine = p == part;
            if (mine) for (int v : m.f[f]) own[size_t(v)] = 1, low = std::min(low, m.p[size_t(v)][1]);
        }
        if (!std::isfinite(low)) continue;
        const double hip = skin.bones[size_t(joints.front())].pivot[1];
        for (size_t v = 0; v < m.p.size(); ++v)
            if (own[v] && m.p[v][1] < low + .05*(hip - low)) {
                feet.push_back({m.p[v][0] - com[0], m.p[v][2] - com[2]});
                half = std::max(half, std::fabs(m.p[v][0] - com[0]));
            }
        floor += low;
        along.push_back(skin.bones[size_t(joints.back())].pivot[2] - com[2]);
        b.legs.push_back(leg);
    }
    if (!b.legs.empty()) {
        // Least-squares split of the weight that balances fore and aft; a leg cannot pull down.
        const double k = double(along.size());
        const double mean = std::accumulate(along.begin(), along.end(), 0.)/k;
        double spread = 0, total = 0;
        for (double z : along) spread += (z - mean)*(z - mean);
        for (size_t i = 0; i < along.size(); ++i) {
            const double s = spread > 1e-12 ? 1/k - mean*(along[i] - mean)/spread : 1/k;
            total += b.legs[i].share = std::max(s, 0.);
        }
        for (auto& l : b.legs) l.share /= total;
        floor /= k;
        b.comHeight = com[1] - floor;
        b.standMargin = hullMargin(feet);
        b.stanceHalfWidth = half;
    }

    // Wings from above, with the strip of body between them.
    if (std::find(wing.begin(), wing.end(), char(1)) != wing.end()) {
        const auto w = columns(m, 1, cell, [&](int p) { return bool(wing[size_t(p)]); });
        double in = INFINITY, out = 0, back = INFINITY, fore = -INFINITY;
        size_t cells = 0;
        const auto each = [&](auto&& fn) {
            for (int j = 0; j < w.ny; ++j) for (int i = 0; i < w.nx; ++i)
                if (!w.hits[size_t(j)*size_t(w.nx) + size_t(i)].empty()) fn(std::fabs(w.y0 + j*cell), w.x0 + i*cell);
        };
        each([&](double x, double) { ++cells; in = std::min(in, x); out = std::max(out, x); });
        each([&](double x, double z) { if (x < in + .1*(out - in)) back = std::min(back, z), fore = std::max(fore, z); });
        b.wings = mechanics::Wings::gliding;
        for (const auto& p : plan.parts) if (p.role == "wing") b.wings = mechanics::Wings::flapping;
        b.wingSpan = 2*out;
        b.wingArea = double(cells)*w.cellArea() + 2*in*(fore - back);
        for (size_t i = 0; i < n; ++i)
            if (const auto& p = plan.parts[i]; p.role == "wing" && p.points.size() > 2) {
                const auto [at, r] = detail::sampleAxis(p, .3);
                (void)r;
                b.wingRootArea = cut(i, at, sub(p.points[2], p.points[0]));
                break;
            }
        b.medium = mechanics::Medium::air;
    }
    return b;
}

}  // namespace aiverse::genesis::morph
