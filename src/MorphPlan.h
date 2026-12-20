#pragma once
// Morphospace plan: swept axes for animals and plants (morphospace/animals.py,
// morphospace/plants.py). Pure function of a validated trait vector and seed.
#include "MorphTraits.h"
#include "engine/data/Sha256.h"
#include <cfloat>
#include <optional>

namespace aiverse::genesis::morph {

namespace detail {
// CPython math.hypot (vector_norm, 3.10+): lossless scaling and compensated sum.
struct DL {
    double hi, lo;
};
inline DL dlFastSum(double a, double b) {
    double x = a + b;
    return {x, (a - x) + b};
}
inline DL dlMul(double x, double y) {
    double z = x*y;
    return {z, std::fma(x, y, -z)};
}
}  // namespace detail

template <size_t N>
inline double pyHypot(const std::array<double, N>& in) {
    std::array<double, N> vec{};
    double max = 0;
    bool nan = false;
    for (size_t i = 0; i < N; ++i) {
        vec[i] = std::fabs(in[i]);
        nan |= std::isnan(vec[i]);
        if (vec[i] > max) max = vec[i];
    }
    if (std::isinf(max)) return max;
    if (nan) return NAN;
    if (max == 0. || N <= 1) return max;
    int e;
    std::frexp(max, &e);
    if (e < -1023) {
        for (auto& x : vec) x /= DBL_MIN;
        return DBL_MIN*pyHypot(vec);
    }
    double scale = std::ldexp(1., -e), csum = 1., frac1 = 0., frac2 = 0.;
    for (double x : vec) {
        x *= scale;
        auto pr = detail::dlMul(x, x);
        auto sm = detail::dlFastSum(csum, pr.hi);
        csum = sm.hi;
        frac1 += pr.lo;
        frac2 += sm.lo;
    }
    double h = std::sqrt(csum - 1. + (frac1 + frac2));
    auto pr = detail::dlMul(-h, h);
    auto sm = detail::dlFastSum(csum, pr.hi);
    csum = sm.hi;
    frac1 += pr.lo;
    frac2 += sm.lo;
    double x = csum - 1. + (frac1 + frac2);
    h += x/(2.*h);
    return h/scale;
}
inline double pyHypot(double a, double b) { return pyHypot(std::array<double, 2>{a, b}); }
inline double pyHypot(const Vec3& a) { return pyHypot<3>(a); }

struct Part;
struct Frame {
    Vec3 u, v, t;
};
// Rotation-minimising station frames (MorphSections.h, included at the end).
inline std::vector<Frame> frames(const Part& part);

struct Part {
    std::string id;
    int parent = -1;  // index into Plan::parts, -1 for a root
    std::vector<Vec3> points;
    std::vector<Vec2> radii;
    std::array<double, 4> color{};
    std::string cover, role;
    std::optional<Vec3> up;
    bool plant = false;  // plant parts carry a "margins" field
    std::vector<double> margins;
};

struct Plan {
    std::vector<Part> parts;
};

namespace detail {
// Python min(a, b) / max(a, b): the first argument wins ties.
inline double pymin(double a, double b) { return b < a ? b : a; }
inline double pymax(double a, double b) { return b > a ? b : a; }
inline Vec3 direction(double yaw, double pitch) {
    return {std::sin(yaw)*std::cos(pitch), std::sin(pitch), std::cos(yaw)*std::cos(pitch)};
}
inline Vec3 move(const Vec3& p, const Vec3& d, double length) {
    return {p[0] + d[0]*length, p[1] + d[1]*length, p[2] + d[2]*length};
}
inline std::pair<Vec3, Vec2> sampleAxis(const Part& part, double fraction) {
    const auto& pts = part.points;
    double f = fraction * (double)(pts.size() - 1);
    long i = std::min((long)f, (long)pts.size() - 2);
    double k = f - (double)i;
    Vec3 p;
    Vec2 r;
    for (int c = 0; c < 3; ++c) p[c] = pts[i][c] + (pts[i+1][c] - pts[i][c])*k;
    for (int c = 0; c < 2; ++c) r[c] = part.radii[i][c] + (part.radii[i+1][c] - part.radii[i][c])*k;
    return {p, r};
}
// Section radius of the ellipse (w across X, h along up) in one direction.
inline double reachOf(double w, double h, double angle) {
    double c = h*std::cos(angle), s = w*std::sin(angle);
    return w*h/std::sqrt(c*c + s*s);
}
// Distance from the parent axis at which a child root rim lies on the parent surface.
// Whether x lies inside the part's tube (largest section radius, no domes).
inline bool buried(const Part& part, const Vec3& x) {
    const auto& pts = part.points;
    const auto& radii = part.radii;
    for (size_t i = 0; i + 1 < pts.size(); ++i) {
        const Vec3& a = pts[i];
        const Vec3& b = pts[i+1];
        double d[3] = {b[0] - a[0], b[1] - a[1], b[2] - a[2]};
        double n = d[0]*d[0] + d[1]*d[1] + d[2]*d[2];
        double t = ((x[0] - a[0])*d[0] + (x[1] - a[1])*d[1] + (x[2] - a[2])*d[2])/n;
        t = pymin(pymax(t, 0.), 1.);
        double e[3] = {x[0] - (a[0] + d[0]*t), x[1] - (a[1] + d[1]*t), x[2] - (a[2] + d[2]*t)};
        double r = pymax(radii[i][0] + (radii[i+1][0] - radii[i][0])*t, radii[i][1] + (radii[i+1][1] - radii[i][1])*t);
        if (e[0]*e[0] + e[1]*e[1] + e[2]*e[2] < r*r) return true;
    }
    return false;
}

inline double inset(double reach, double child) { return std::sqrt(pymax(reach*reach - child*child, 0.)); }
// Outward unit normal of a section ellipse (w across X, h along up) at direction (cx, sy).
inline Vec3 sectionNormal(double w, double h, double cx, double sy, const Vec3& up) {
    double x = cx/(w*w), y = sy/(h*h);
    double k = std::sqrt(x*x + y*y);
    return move({x/k, 0., 0.}, up, y/k);
}
// Keep child roots off the parent's own section rays (+-X, +-up) sampled by Q1 detail.
inline double clearRays(double angle, double child, double reach) {
    // At most halfway to the next ray (pi/4): a wider margin lands next to it (animals.py).
    double margin = pymin(PI/4, 2.2*child/reach);
    double k = std::nearbyint(angle/(PI/2));
    double off = angle - k*(PI/2);
    if (std::fabs(off) >= margin) return angle;
    // atan2 can land one ULP below the axis on a different libm.
    // Give that tie the same side as an exact hit (animals.py).
    const double axis = k*(PI/2);
    return axis + (angle >= std::nextafter(axis, -DBL_MAX) ? margin : -margin);
}
inline double unitHash(std::uint32_t seed) {
    std::uint64_t x = seed;
    x = ((x ^ (x >> 16)) * 0x45d9f3bULL) & 0xffffffffULL;
    x = ((x ^ (x >> 16)) * 0x45d9f3bULL) & 0xffffffffULL;
    return (double)(x ^ (x >> 16)) / (double)0xffffffffULL;
}
inline double pyFsumUnitLength(const Vec3& a) {
    PySum s;
    for (double x : a) s.add(x*x);
    return std::sqrt(s.value());
}
inline double pyDot(const Vec3& a, const Vec3& b) {
    PySum s;
    for (int i = 0; i < 3; ++i) s.add(a[i]*b[i]);
    return s.value();
}

class Animal {
public:
    Animal(const Traits& v, std::uint32_t seed) : v(v) {
        length = v.length;
        half = {v.width/2, v.depth/2};
        forward = direction(0, v.tilt);
        up = direction(0, v.tilt + PI/2);
        phase = TAU * unitHash(seed);
    }
    std::vector<Part> parts;

    int add(int parent, std::vector<Vec3> pts, std::vector<Vec2> radii, const Vec3& color,
            std::optional<Vec3> dir, const std::string& role) {
        Part p;
        p.id = "a" + std::to_string(parts.size());
        p.parent = parent;
        p.points = std::move(pts);
        p.radii = std::move(radii);
        p.color = {color[0], color[1], color[2], 1.0};
        p.cover = v.cover;
        p.role = role;
        p.up = dir;
        parts.push_back(std::move(p));
        return (int)parts.size() - 1;
    }

    int trunk() {
        bool radial = v.symmetry == "radial";
        bool shell = v.cover == "shell";
        int n = v.segments * (shell ? 2 : 1);
        std::vector<Vec3> pts;
        std::vector<Vec2> radii;
        double relief = 0;
        if (v.cover == "shell") relief = .24;
        else if (v.cover == "cloth") relief = .055;
        else if (v.cover == "ribs") relief = .1;
        else if (v.cover == "fur") relief = .04;
        else if (v.cover == "feathers") relief = .055;
        else if (v.cover == "scales") relief = .02;
        for (int i = 0; i <= n; ++i) {
            double t = (double)i / n;
            Vec3 p = move({0., 0., 0.}, forward, length*(t - .5));
            p[0] += length*v.bend*std::sin(TAU*t)/TAU;
            double s;
            if (radial) {
                s = std::sqrt(1 - t*t) + v.taper*std::pow(t, 6.0);
                s *= 1 + .025*std::cos(TAU*t)*std::sin(PI/v.rays);
            } else {
                s = .43*t + v.taper*(1 - t) + .71*std::pow(std::sin(PI*t), 1.35);
                s += .18*(std::exp(-75*std::pow(t - .2, 2.0)) + std::exp(-75*std::pow(t - .8, 2.0)));
                s -= .15*std::exp(-48*std::pow(t - .45, 2.0));
            }
            s *= 1 + relief*((shell && !(i % 2)) ? -1 : 1);
            s *= 1 + .04*v.variation*std::cos(phase + TAU*t);
            if (v.ribs) s *= 1 - .06*std::cos(TAU*v.ribs*t);
            pts.push_back(p);
            radii.push_back({half[0]*s, half[1]*s});
        }
        return add(-1, pts, radii, v.color, std::nullopt, "body");
    }

    int axial(int body) {
        int parent = body;
        for (const char* key : {"neck", "head"}) {
            bool neck = std::string(key) == "neck";
            double len = (neck ? v.neck : v.head)*length;
            if (!len) continue;
            Vec3 root = parts[parent].points.back();
            std::vector<Vec3> pts;
            if (neck) {
                // Arched neck (animals.py): tangential at the body and at the head.
                double lift = .63*std::cos(v.tilt);
                pts.push_back(root);
                for (int k = 0; k < 4; ++k) {
                    double t = k/3.;
                    // Leaves along the body axis (tilt) and enters the head along it.
                    double pitch = v.tilt + .8*lift*std::sin(PI*t);
                    pts.push_back(move(pts.back(), direction(0, pitch), len/4));
                }
            } else {
                Vec3 axis = direction(0, v.tilt);
                for (int i = 0; i < 5; ++i) pts.push_back(move(root, axis, len*i/4));
            }
            static const double neckProfile[] = {.51, .42, .36, .34, .39};
            static const double headProfile[] = {.46, .71, .76, .64, .31};
            std::vector<Vec2> radii;
            for (int i = 0; i < 5; ++i) {
                double s = neck ? neckProfile[i] : headProfile[i];
                radii.push_back({half[0]*s, half[1]*s});
            }
            parent = add(parent, pts, radii, v.color, std::nullopt, key);
        }
        if (v.tail) {
            double len = v.tail*length;
            std::vector<Vec3> pts;
            std::vector<Vec2> radii;
            Vec3 start = parts[body].points[0];
            Vec2 r0 = parts[body].radii[0];
            for (int i = 0; i < 9; ++i) {
                double t = i/8.;
                Vec3 p = move(start, forward, -len*t);
                p[0] -= len*v.bend*std::sin(PI*t)/PI;
                pts.push_back(move(p, up, -.16*len*t*t));
                radii.push_back({r0[0]*(1 - .95*t)*.78, r0[1]*(1 - .95*t)*.78});
            }
            add(body, pts, radii, v.color, std::nullopt, "tail");
        }
        return v.head ? parent : body;
    }

    void sensors(int head) {
        double size = pymin(half[0], half[1])*2*v.sensorSize;
        if (!size) return;
        auto [center, wh] = sampleAxis(parts[head], v.sensorPosition);
        double w = wh[0], h = wh[1];
        for (int i = 0; i < v.sensors; ++i) {
            double angle = v.sensors != 2 ? TAU*i/v.sensors : PI*i;
            angle = clearRays(angle, size, reachOf(w, h, angle));
            double reach = reachOf(w, h, angle);
            Vec3 dir = move({std::cos(angle), 0., 0.}, up, std::sin(angle));
            // Stand on the head surface normal, taper included (animals.py _slope).
            const Part& hp = parts[head];
            double f = v.sensorPosition * (double)(hp.points.size() - 1);
            long si = std::min((long)f, (long)hp.points.size() - 2);
            Vec3 a;
            for (int c = 0; c < 3; ++c) a[c] = hp.points[si+1][c] - hp.points[si][c];
            double n = std::sqrt(a[0]*a[0] + a[1]*a[1] + a[2]*a[2]);
            double slope = (reachOf(hp.radii[si+1][0], hp.radii[si+1][1], angle) - reachOf(hp.radii[si][0], hp.radii[si][1], angle))/n;
            Vec3 axis{a[0]/n, a[1]/n, a[2]/n};
            Vec3 normal = move(dir, axis, -slope);
            double k = std::sqrt(normal[0]*normal[0] + normal[1]*normal[1] + normal[2]*normal[2]);
            normal = {normal[0]/k, normal[1]/k, normal[2]/k};
            Vec3 surface = move(center, dir, reach);
            // Root .2 size deeper (animals.py): Q1 measures root loop to dome tip.
            // Root .1 size deeper (animals.py): Q1 measures root loop to dome tip.
            std::vector<Vec3> pts{move(surface, normal, inset(reach, size) - reach - .1*size), move(surface, normal, 1.5*size)};
            add(head, pts, {{size, size}, {size*.88, size*.88}}, {.01, .012, .018}, std::nullopt, "sensor");
        }
    }

    void appendages(int body, int head, const Appendage& a) {
        if (a.kind == "trap" || a.kind == "pitcher") return;  // plant organs
        if (a.kind == "membrane") return membrane(body, a);
        if (a.kind == "plate") return plates(body, a);
        bool paired = a.layout == "paired", ring = a.layout == "ring";
        int count = a.count;
        for (int i = 0; i < count; ++i) {
            double u = a.position;
            if (!ring) u = pymax(0., pymin(1., u + (i - (count - 1)/2.)*a.spacing));
            int parent = (a.kind == "beak" || a.kind == "antenna") ? head : body;
            u = clearEnds(parent, u, pymax(a.width, a.depth)/2);
            // Upright bodies (animals.py): legs from the lower half, arms from the upper.
            bool upright = a.kind == "limb" && parent == body && std::fabs(forward[1]) > .7;
            bool hip = upright && u < .5;
            if (hip) {
                const auto& pts = parts[parent].points;
                double length = 0.;
                for (size_t k = 0; k + 1 < pts.size(); ++k) {
                    double dx = pts[k+1][0] - pts[k][0], dy = pts[k+1][1] - pts[k][1], dz = pts[k+1][2] - pts[k][2];
                    length += std::sqrt(dx*dx + dy*dy + dz*dz);
                }
                u = pymax(u, pymin(.5, 1.5*pymax(a.width, a.depth)/2/length));
            }
            auto [center, wh] = sampleAxis(parts[parent], u);
            double w = wh[0], h = wh[1];
            double yaw = ring ? a.yaw + TAU*i/count : a.yaw + 0;
            double child = pymax(a.width, a.depth)/2;
            std::vector<int> signs = paired ? std::vector<int>{-1, 1} : std::vector<int>{1};
            for (int sign : signs) {
                Vec3 root = center;
                std::optional<Vec3> normal;
                auto place = [&](double angle, double scaleX) {
                    double reach = reachOf(w, h, angle);
                    double out = inset(reach, child);
                    root[0] += scaleX*std::cos(angle)*out;
                    root = move(root, up, std::sin(angle)*out);
                };
                if (paired) {
                    bool above = a.kind == "wing" || a.kind == "antenna" || a.kind == "horn" || a.kind == "flap";
                    double angle = above ? PI/4 : -PI/4;
                    double reach = reachOf(w, h, angle);
                    double out = inset(reach, child);
                    root[0] += sign*std::cos(angle)*out;
                    root = move(root, up, std::sin(angle)*out);
                    normal = sectionNormal(w, h, sign*std::cos(angle), std::sin(angle), up);
                } else if (ring) {
                    double angle = clearRays(std::atan2(-std::cos(yaw), std::sin(yaw)), child, pymin(w, h));
                    place(angle, 1);
                    // Tentacles leave along the surface normal for two segments (animals.py).
                    if (a.kind == "tentacle") normal = sectionNormal(w, h, std::cos(angle), std::sin(angle), up);
                }
                double cap = NAN;  // none
                if (paired && hip) {
                    // Leg root narrows to half the room between side and front rays (animals.py).
                    double angle = -PI/4;
                    double reach = reachOf(w, h, angle);
                    double room = .5*reach*std::sin(PI/4);
                    if (child > room) {
                        cap = room;
                        root = center;
                        double out = inset(reach, cap);
                        root[0] += sign*std::cos(angle)*out;
                        root = move(root, up, std::sin(angle)*out);
                    }
                }
                if (ring && count > 1) {
                    // Neighbours in a ring must not touch at the root (animals.py).
                    double gap = PI*pymin(w, h)/count/1.1;
                    if (child > gap) cap = gap;
                }
                if (!paired && !ring && a.kind == "fin") {
                    int side = std::sin(a.pitch) >= 0 ? 1 : -1;
                    double angle = clearRays(side*PI/2, child, h);
                    double reach = reachOf(w, h, angle);
                    // Thin parent (tail tip): the root narrows to a stalk (animals.py).
                    if (reach < 2*child) cap = .45*reach;
                    double out = inset(reach, !std::isnan(cap) ? cap : child);
                    root[0] += std::cos(angle)*out;
                    root = move(root, up, std::sin(angle)*out);
                }
                double heading = sign*yaw;
                // A ring of tentacles heads outwards from its roots (animals.py).
                if (ring && a.kind == "tentacle" && std::abs((*normal)[0]) + std::abs((*normal)[2]) > 1e-9)
                    heading = std::atan2((*normal)[0], (*normal)[2]);
                chain(parent, root, heading, a, cap, normal, paired && hip ? 1 : paired && upright ? 2 : 0);
            }
        }
    }

    // Keep a root clear of the parent's end-to-end children (animals.py clear_ends).
    double clearEnds(int parent, double u, double child) const {
        const auto& pts = parts[parent].points;
        double length = 0.;
        for (size_t i = 0; i + 1 < pts.size(); ++i) {
            double dx = pts[i+1][0] - pts[i][0], dy = pts[i+1][1] - pts[i][1], dz = pts[i+1][2] - pts[i][2];
            length += std::sqrt(dx*dx + dy*dy + dz*dz);
        }
        for (const auto& part : parts) {
            if (part.parent != parent) continue;
            double r = pymax(part.radii[0][0], part.radii[0][1]);
            if (part.points[0] == pts.back()) u = pymin(u, 1 - (child + r)/length);
            else if (part.points[0] == pts.front()) u = pymax(u, (child + r)/length);
        }
        return pymax(0., pymin(1., u));
    }

    // Digits around the end station, inside one quadrant between its Q1 section
    // rays, in the order of their fan (animals.py digits).
    void digitsAt(int part, const Vec3& end, double radius, double length, const Appendage& a) {
        int n = a.digits;
        Frame f = frames(parts[part]).back();
        std::vector<Vec3> outs;
        std::vector<double> cu, cv;
        for (int i = 0; i < n; ++i) {
            outs.push_back(direction(1.7*((i - (n - 1)/2.)/std::max(1, n - 1)), -.1));
            const Vec3& o = outs.back();
            cu.push_back(o[0]*f.u[0] + o[1]*f.u[1] + o[2]*f.u[2]);
            cv.push_back(o[0]*f.v[0] + o[1]*f.v[1] + o[2]*f.v[2]);
        }
        double su = 0., sv = 0.;
        for (int i = 0; i < n; ++i) su = su + cu[i], sv = sv + cv[i];
        double mid = std::atan2(sv, su);
        double low = std::floor(mid/(PI/2))*(PI/2);
        double ring = .8*radius;
        double r = pymin(.45*radius, .4*ring*(PI/2)/n);
        double half = std::asin(pymin(1., 1.3*r/ring));
        double span = pymax(0., PI/2 - 2*half);
        std::vector<double> rel(n);
        for (int i = 0; i < n; ++i) {
            double az = std::atan2(cv[i], cu[i]);
            rel[i] = std::atan2(std::sin(az - mid), std::cos(az - mid));
        }
        std::vector<int> order(n), slot(n);
        for (int i = 0; i < n; ++i) order[i] = i;
        std::stable_sort(order.begin(), order.end(), [&](int x, int y) { return rel[x] < rel[y]; });
        for (int j = 0; j < n; ++j) slot[order[j]] = j;
        for (int i = 0; i < n; ++i) {
            double angle = span != 0 ? low + half + span*(slot[i] + .5)/n : low + PI/4;
            Vec3 root = move(move(end, f.u, ring*std::cos(angle)), f.v, ring*std::sin(angle));
            Vec3 tip = move(root, outs[i], length*.17);
            add(part, {root, tip}, {{r, r}, {r*.6, r*.6}}, a.color, std::nullopt, "digit");
        }
    }

    // Gliding membrane out of each flank (animals.py membrane): straight axis, chord along the body.
    void membrane(int body, const Appendage& a) {
        int n = a.segments;
        double reach = pymax(a.spacing, .05);
        double lo = pymax(0., a.position - reach), hi = pymin(1., a.position + reach);
        auto [center, wh] = sampleAxis(parts[body], (lo + hi)/2);
        double angle = a.pitch;
        double chord = length*(hi - lo)/2;
        double root = .8*reachOf(wh[0], wh[1], angle);
        for (int sign : {-1, 1}) {
            Vec3 across = move({sign*std::cos(angle), 0., 0.}, up, std::sin(angle));
            std::vector<Vec3> pts;
            std::vector<Vec2> radii;
            for (int i = 0; i <= n; ++i) {
                double t = (double)i/n;
                pts.push_back(move(center, across, root + a.length*t));
                radii.push_back({chord*(1 - .35*t), a.depth*(1 - .5*t)/2});
            }
            add(body, pts, radii, a.color, forward, "membrane");
        }
    }

    // Segmented armour bands across the back (animals.py plates).
    void plates(int body, const Appendage& a) {
        int count = a.count, n = a.segments;
        double wrap = pymax(std::fabs(a.yaw), .2);
        for (int i = 0; i < count; ++i) {
            double u = pymax(0., pymin(1., a.position + (i - (count - 1)/2.)*a.spacing));
            auto [center, wh] = sampleAxis(parts[body], u);
            std::vector<Vec3> pts;
            std::vector<Vec2> radii;
            for (int k = 0; k <= n; ++k) {
                double s = 2.*k/n - 1;
                double angle = PI/2 + wrap*s;
                double out = reachOf(wh[0], wh[1], angle) + .25*a.depth;
                Vec3 p = center;
                p[0] += std::cos(angle)*out;
                pts.push_back(move(p, up, std::sin(angle)*out));
                radii.push_back({a.width/2, a.depth*(1 - .4*std::fabs(s))/2});
            }
            add(body, pts, radii, a.color, forward, "plate");
        }
    }

    // uprightRole: 1 hip (leg of an upright body), 2 shoulder (arm), 0 other.
    void chain(int parent, const Vec3& root, double yaw, const Appendage& a, double cap = NAN, std::optional<Vec3> normal = std::nullopt, int uprightRole = 0) {
        bool limb = a.kind == "limb";
        double len = a.length;
        int n = a.segments;
        std::vector<Vec3> pts{root};
        std::vector<Vec2> radii;
        for (int i = 0; i <= n; ++i) {
            double t = (double)i/n;
            double s = 1 + (a.taper - 1)*t;
            if (limb && i == n) s *= 1.24;
            radii.push_back({a.width*s/2, a.depth*s/2});
            if (!i) continue;
            double pitch = a.pitch;
            if (uprightRole == 2) pitch += .3;  // arms held off the torso (animals.py)
            Vec3 d;
            if (limb) {
                double angle = a.bend*std::cos(TAU*(i - .5)/n);
                d = direction(yaw, pitch);
                double y = d[1], z = d[2];
                d[1] = y*std::cos(angle) + z*std::sin(angle);
                d[2] = z*std::cos(angle) - y*std::sin(angle);
            } else {
                pitch += a.bend*(2*(i - .5)/n - 1);
                d = direction(yaw, pitch);
            }
            // Hip segment along the parent surface normal (animals.py chain): the
            // first half-station section stands clear of the body on every ray.
            if (i == 1 && limb && normal) {
                if (uprightRole == 1) {
                    // Upright torso: halfway between the level normal and the leg's course.
                    Vec3 h{(*normal)[0] + d[0], (*normal)[1] + d[1], (*normal)[2] + d[2]};
                    double k = std::sqrt(h[0]*h[0] + h[1]*h[1] + h[2]*h[2]);
                    d = {h[0]/k, h[1]/k, h[2]/k};
                } else d = *normal;
            }
            // A tentacle leaves halfway between the normal and its course (animals.py).
            else if (i == 1 && a.kind == "tentacle" && normal) {
                Vec3 h{(*normal)[0] + d[0], (*normal)[1] + d[1], (*normal)[2] + d[2]};
                double k = std::sqrt(h[0]*h[0] + h[1]*h[1] + h[2]*h[2]);
                d = {h[0]/k, h[1]/k, h[2]/k};
            }
            pts.push_back(move(pts.back(), d, len/n));
        }
        if (!std::isnan(cap) && pymax(radii[0][0], radii[0][1]) > cap) {
            double k = cap/pymax(radii[0][0], radii[0][1]);
            radii[0] = {radii[0][0]*k, radii[0][1]*k};
        }
        Vec3 across{std::cos(yaw), 0., -std::sin(yaw)};
        int part = add(parent, pts, radii, a.color, limb ? std::nullopt : std::optional<Vec3>(across), a.kind);
        if (a.digits) digitsAt(part, pts.back(), pymin(radii.back()[0], radii.back()[1]), len, a);
        if (v.cover == "feathers" && (a.kind == "wing" || a.kind == "tail")) {
            for (int i = 1; i <= n; ++i) {
                auto [p, wd] = sampleAxis(parts[part], (double)i/n);
                double width = wd[0], depth = wd[1];
                double r = len*.40/n;  // feathers 0.8 of their spacing: neighbours do not overlap
                double fan;
                if (a.kind == "tail") {
                    // A fan from the tail's end section (rooted along the flat tail they
                    // lay inside it and over each other's roots: hidden, no patch).
                    auto [e, ewd] = sampleAxis(parts[part], 1.);
                    width = ewd[0], depth = ewd[1];
                    double s = n > 1 ? 2.*(i - 1)/(n - 1) - 1 : 0.;
                    p = move(e, across, .8*width*s);
                    fan = s*.52;
                    if (n > 1) r = pymin(r, .64*width/(n - 1));
                } else {
                    if (buried(parts[parent], p)) continue;  // inside the body: labels would interleave
                    fan = -.3*std::sin(yaw);
                }
                Vec3 tip = move(p, direction(PI + fan, 0), width + len*.18);
                add(part, {p, tip}, {{r, depth}, {r*.32, depth*.4}}, v.accent, std::nullopt, "feather");
            }
        }
    }

    void finish() {
        double weight = 1 - v.plant;
        for (auto& part : parts) {
            for (auto& p : part.points)
                for (auto& x : p) x = x*weight;
            for (auto& r : part.radii)
                for (auto& x : r) x = x*weight;
        }
    }

private:
    const Traits& v;
    double length;
    Vec2 half;
    Vec3 forward, up;
    double phase;
};

inline const double GOLDEN = PI*(3 - std::sqrt(5.0));

inline Vec3 plantUnit(const Vec3& a) {
    double length = pyFsumUnitLength(a);
    require(!(length < 1e-12), "degenerate plant direction");
    return {a[0]/length, a[1]/length, a[2]/length};
}
inline Vec3 radialDir(double angle) { return {std::cos(angle), 0., std::sin(angle)}; }
inline Vec3 plantNormal(const Vec3& axis, Vec3 hint) {
    double d = pyDot(axis, hint);
    if (std::fabs(d) > .9999) {
        const Vec3 options[3] = {{1., 0., 0.}, {0., 1., 0.}, {0., 0., 1.}};
        int best = 0;
        double key = std::fabs(pyDot(options[0], axis));
        for (int i = 1; i < 3; ++i) {
            double k = std::fabs(pyDot(options[i], axis));
            if (k < key) key = k, best = i;
        }
        hint = options[best];
        d = pyDot(axis, hint);
    }
    return plantUnit(add(hint, axis, -d));
}
inline std::vector<Vec3> arc(const Vec3& base, const Vec3& fwd, const Vec3& side, double length, double angle,
                             double bend, int steps) {
    std::vector<Vec3> pts{base};
    for (int j = 0; j < steps; ++j) {
        double theta = angle + bend*(j + .5)/steps;
        Vec3 d;
        for (int c = 0; c < 3; ++c) d[c] = std::cos(theta)*fwd[c] + std::sin(theta)*side[c];
        pts.push_back(add(pts.back(), d, length/steps));
    }
    return pts;
}
inline std::pair<Vec3, Vec3> attach(const Part& part, double fraction) {
    const auto& path = part.points;
    double f = fraction*(double)(path.size() - 1);
    long i = std::min((long)f, (long)path.size() - 2);
    Vec3 delta = add(path[i+1], path[i], -1);
    return {add(path[i], delta, f - (double)i), plantUnit(delta)};
}
inline std::vector<Vec2> taper(size_t n, double width, double depth, double end) {
    std::vector<Vec2> out;
    for (size_t i = 0; i < n; ++i) {
        double r = 1 + (end - 1)*(double)i/(double)(n - 1);
        out.push_back({width*.5*r, depth*.5*r});
    }
    return out;
}

inline Vec3 cross(const Vec3& a, const Vec3& b) {
    return {a[1]*b[2] - a[2]*b[1], a[2]*b[0] - a[0]*b[2], a[0]*b[1] - a[1]*b[0]};
}

inline std::vector<Part> plants(const Traits& v, std::uint32_t seed) {
    std::vector<Part> parts;
    double weight = v.plant;
    if (!weight) return parts;
    auto noise = [&](const std::string& addr) {
        std::string text = std::to_string(seed) + "/" + addr;
        auto raw = data::sha256(text.data(), text.size());
        std::uint32_t x = (std::uint32_t)raw[0] << 24 | (std::uint32_t)raw[1] << 16 | (std::uint32_t)raw[2] << 8 | raw[3];
        return v.variation*((double)x/2147483648. - 1);
    };
    auto emit = [&](const std::string& role, int parent, std::vector<Vec3> pts, std::vector<Vec2> radii,
                    const Vec3& color, std::optional<Vec3> dir = std::nullopt) {
        Part p;
        p.id = "p" + std::to_string(parts.size());
        p.parent = parent;
        p.points = std::move(pts);
        p.radii = std::move(radii);
        p.color = {color[0], color[1], color[2], 1.};
        p.role = role;
        p.cover = v.cover;
        p.plant = true;
        if (role == "leaf" || role == "leaflet") p.margins = {0., PI};
        p.up = dir;
        parts.push_back(std::move(p));
        return (int)parts.size() - 1;
    };
    struct Bud {
        std::string addr;
        int part;
        double size, phi;
    };
    int roots = v.axes;
    // Give independent leafy tillers room at soil level. Keep the
    // footprint bounded for thick or unusually short stems.
    const bool tuft = weight == 1 && roots > 1 && !v.orders && !v.ribs && v.leaves && !v.leafDivisions;
    const double radius = tuft ? std::min(.2*v.length, roots*std::max(v.width, v.depth)) : 0.;
    double phase = .2 + PI*noise("phase");
    std::vector<Bud> level;
    const Vec3 vertical{0., 1., 0.};
    for (int i = 0; i < roots; ++i) {
        std::string addr = std::to_string(i);
        double phi = phase + i*GOLDEN + .38*noise(addr + "/phi");
        double incline = v.tilt + v.spread*(.63 + .37*std::sqrt((i + .5)/roots))*(double)(roots > 1);
        double size = v.length*weight*(1 + .59*noise(addr + "/length"));
        const Vec3 base = radius ? scale(radialDir(phi), radius) : Vec3{};
        auto pts = arc(base, vertical, radialDir(phi), size, incline + .24*noise(addr + "/tilt"), v.bend,
                       v.segments);
        double w = v.width*weight, d = v.depth*weight;
        auto radii = taper(pts.size(), w, d, v.taper);
        int stem = emit("stem", -1, pts, radii, v.color);
        level.push_back({addr, stem, size, phi});
    }
    std::vector<Bud> stems = level;
    for (int order = 0; order < v.orders; ++order) {
        if (!v.branches) break;
        std::vector<Bud> buds;
        int fan = std::min(v.branches, std::max(1, 96/(int)level.size()));
        for (const auto& [addr, parent, length, phi] : level) {
            for (int j = 0; j < fan; ++j) {
                std::string tag = addr + "/" + std::to_string(j);
                double f = (j + .13 + .08*noise(tag + "/level"))/fan;
                double start = v.branchStart;
                auto [base, tangent] = attach(parts[parent], start + .94*(1 - start)*f);
                double angle = phi + j*GOLDEN + .25*noise(tag + "/angle");
                if (order) angle = phi + (j % 2 ? 1 : -1)*(.57 + .41*j) + .25*noise(tag + "/angle");
                double size = length*v.branchScale*(1 - .32*f)*(1 + .45*noise(tag + "/length"));
                int steps = std::max(3, std::min(12, v.segments/(order + 1)));
                double theta = v.branchAngle;
                double turn = -theta*pymin(1., .38 + .81*v.taper);
                auto path = arc(base, tangent, plantNormal(tangent, radialDir(angle)), size, theta, turn, steps);
                double ratio = .34 + .45*pymin(v.taper, 1.);
                Vec2 r0 = parts[parent].radii[0];
                auto radii = taper(path.size(), 2*r0[0]*ratio, 2*r0[1]*ratio, v.taper);
                int child = emit("branch", parent, path, radii, v.color);
                buds.push_back({tag, child, size, angle});
            }
        }
        level = buds;
        stems.insert(stems.end(), buds.begin(), buds.end());
    }
    if (v.ribs) {
        for (const auto& bud : stems) {
            int n = std::min(v.ribs, std::max(1, 256/(int)stems.size()));
            for (int j = 0; j < n; ++j) {
                Vec3 ray = radialDir(bud.phi + TAU*j/n);
                const Part stem = parts[bud.part];
                std::vector<Vec3> pts{stem.points[0]};
                std::vector<Vec2> radii{{.2*stem.radii[0][0], .2*stem.radii[0][1]}};
                for (size_t k = 1; k < stem.points.size(); ++k) {
                    auto axis = attach(stem, (k - .5)/(double)(stem.points.size() - 1)).second;
                    Vec3 side = plantNormal(axis, ray);
                    double radius = pymin(stem.radii[k][0], stem.radii[k][1]);
                    pts.push_back(add(stem.points[k], side, .94*radius));
                    radii.push_back({.21*radius, .21*radius});
                }
                emit("rib", bud.part, pts, radii, v.accent);
            }
        }
    }
    if (!v.leaves) return parts;
    int count = std::min(v.leaves, std::max(1, 256/(int)level.size()));
    int divisions = std::min(v.leafDivisions, std::max(1, 448/(count*(int)level.size())));
    for (const auto& [addr, stem, unused, phi] : level) {
        (void)unused;
        for (int j = 0; j < count; ++j) {
            std::string tag = addr + "/blade/" + std::to_string(j);
            double f = (j + .45 + .19*noise(tag))/count;
            double start = v.branchStart;
            auto [pos, tangent] = attach(parts[stem], start + (1 - start)*f);
            double angle, shortening;
            if (divisions) {
                angle = phi + (j % 2 ? 1 : -1)*PI/2;
                shortening = 1 - .65*f*f;
            } else {
                // Grass blades alternate between two ranks in the radial
                // plane of the tiller. Preserve the existing azimuth noise.
                angle = phi + (tuft ? (j % 2)*PI : j*GOLDEN) + .4*noise(tag + "/phi");
                shortening = 1.;
            }
            Vec3 out = plantNormal(tangent, radialDir(angle));
            double length = weight*v.leafLength*shortening*(1 + .35*noise(tag + "/size"));
            double width = weight*v.leafWidth*shortening;
            auto path = arc(pos, tangent, out, length, v.leafAngle, v.leafBend, 5);
            Vec3 wide = plantNormal(out, divisions ? tangent : radialDir(angle + PI/2));
            if (divisions) width *= .34;
            std::vector<Vec2> radii;
            for (double r : {.19, .69, 1., .86, .50, .055}) radii.push_back({width*.5*r, width*.105*r});
            int blade = emit("leaf", stem, path, radii, v.leafColor, wide);
            for (int k = 0; k < divisions; ++k) {
                double g = (k + .55)/divisions;
                auto [base, axis] = attach(parts[blade], .08 + .83*g);
                for (int sign : {-1, 1}) {
                    Vec3 side = plantNormal(axis, {sign*tangent[0], sign*tangent[1], sign*tangent[2]});
                    double span = weight*v.leafWidth*(.94 - .46*g);
                    auto leaflet = arc(base, axis, side, span, 1.02, .16, 2);
                    double w = pymin(.38*span, .60*length/divisions);
                    std::vector<Vec2> lr;
                    for (double r : {.15, .5, .055}) lr.push_back({w*r, .25*w*r});
                    emit("leaflet", blade, leaflet, lr, v.leafColor, plantNormal(axis, side));
                }
            }
        }
    }
    // Carnivorous organs at the tips of the first `count` leaves (plants.py _trap, _pitcher).
    std::vector<int> blades;
    for (int i = 0; i < (int)parts.size(); ++i)
        if (parts[i].role == "leaf") blades.push_back(i);
    for (const auto& a : v.appendages) {
        if (a.kind != "trap" && a.kind != "pitcher") continue;
        int n = a.segments;
        double length = a.length*weight, width = a.width*weight, depth = a.depth*weight;
        std::vector<Vec3> hinges;
        for (int b = 0; b < (int)blades.size() && b < a.count; ++b) {
            int leaf = blades[b];
            Vec3 tip = parts[leaf].points.back();
            Vec3 d = plantUnit(add(tip, parts[leaf].points[parts[leaf].points.size() - 2], -1));
            if (a.kind == "trap") {
                // Only where the open lobes and teeth (1.38 trap lengths to each side)
                // clear every trap already placed (crossing teeth: sub-mm fillets).
                Vec3 at = add(tip, d, .5*width);
                double reach = 2.76*length;
                bool crowded = false;
                for (const auto& h : hinges)
                    crowded = crowded || (at[0] - h[0])*(at[0] - h[0]) + (at[1] - h[1])*(at[1] - h[1]) + (at[2] - h[2])*(at[2] - h[2]) < reach*reach;
                if (crowded) continue;
                hinges.push_back(at);
                Vec3 side = plantNormal(d, *parts[leaf].up);
                Vec3 face = cross(d, side);
                if (face[1] < 0) face = {-face[0], -face[1], -face[2]};  // the trap opens towards the sky
                Vec3 hinge = add(tip, d, .5*width);
                for (int sign : {-1, 1}) {
                    double c = std::cos(a.pitch), s = std::sin(a.pitch);
                    Vec3 o;
                    for (int k = 0; k < 3; ++k) o[k] = sign*c*side[k] + s*face[k];
                    Vec3 out = plantUnit(o);
                    auto path = arc(hinge, out, face, length, 0., a.bend, n);
                    std::vector<Vec2> radii;
                    for (int i = 0; i <= n; ++i) {
                        double r = std::sin(PI*(.25 + .6*i/n));
                        radii.push_back({width*.5*r, depth*.5*r});
                    }
                    int lobe = emit("trap", leaf, path, radii, a.color, d);
                    Vec3 end = plantUnit(add(path.back(), path[path.size() - 2], -1));
                    for (int j = 0; j < a.digits; ++j) {
                        double f = (j + .5)/a.digits;
                        Vec3 root = add(path.back(), d, .84*(2*f - 1)*radii.back()[0]);
                        Vec3 spike = plantUnit(add(end, face, .5));
                        // Apart by 0.8 of their spacing: overlapping teeth blend along
                        // their whole length (millions of contouring cells).
                        double r = pymin(depth*.45, .4*(1.68*radii.back()[0]/a.digits));
                        emit("tooth", lobe, {root, add(root, spike, length*.38)}, {{r, r}, {r*.2, r*.2}}, a.color);
                    }
                }
            } else {
                Vec3 side = plantNormal(vertical, d);
                auto path = arc(tip, vertical, side, length, a.pitch, a.bend, n);
                std::vector<Vec2> radii;
                for (int i = 0; i <= n; ++i) {
                    double r = .4 + .6*std::sin(PI*(.1 + .75*i/n));
                    radii.push_back({width*.5*r, width*.46*r});
                }
                int tube = emit("pitcher", leaf, path, radii, a.color, side);
                Vec3 axis = plantUnit(add(path.back(), path[path.size() - 2], -1));
                Vec3 rim = add(path.back(), side, -radii.back()[0]);
                Vec3 lid = plantUnit(add(side, axis, .5));
                emit("lid", tube, {rim, add(rim, lid, width*.95)}, {{width*.42, depth*.5}, {width*.3, depth*.4}},
                     a.color, plantNormal(lid, cross(axis, side)));
            }
        }
    }
    return parts;
}
} // namespace detail

inline Plan buildPlan(const Traits& v, std::uint32_t seed) {
    Plan plan;
    if (v.plant < 1) {
        detail::Animal a(v, seed);
        int body = a.trunk();
        int head = a.axial(body);
        a.sensors(head);
        for (const auto& g : v.appendages) a.appendages(body, head, g);
        a.finish();
        plan.parts = std::move(a.parts);
    }
    if (v.plant > 0) {
        auto p = detail::plants(v, seed);
        int offset = (int)plan.parts.size();
        for (auto& part : p) {
            if (part.parent >= 0) part.parent += offset;
            plan.parts.push_back(std::move(part));
        }
    }
    require(!plan.parts.empty(), "empty plan");
    return plan;
}

// json.dumps(plan, sort_keys=True, separators=(",", ":")) of the Python plan.
inline std::string canonicalJson(const Plan& plan) {
    auto vec = [](auto const& row) {
        std::string s = "[";
        for (size_t i = 0; i < row.size(); ++i) s += (i ? "," : "") + pyFloat(row[i]);
        return s + "]";
    };
    auto rows = [&](auto const& list) {
        std::string s = "[";
        for (size_t i = 0; i < list.size(); ++i) s += (i ? "," : "") + vec(list[i]);
        return s + "]";
    };
    std::string out = "{\"parts\":[";
    for (size_t i = 0; i < plan.parts.size(); ++i) {
        const auto& p = plan.parts[i];
        if (i) out += ",";
        out += "{\"color\":" + vec(p.color) + ",\"cover\":\"" + p.cover + "\",\"id\":\"" + p.id + "\"";
        if (p.plant) out += ",\"margins\":" + vec(p.margins);
        out += ",\"parent\":" + (p.parent < 0 ? std::string("null") : "\"" + plan.parts[p.parent].id + "\"");
        out += ",\"points\":" + rows(p.points) + ",\"radii\":" + rows(p.radii);
        out += ",\"role\":\"" + p.role + "\",\"sharpEdges\":[]";
        if (p.up) out += ",\"up\":" + vec(*p.up);
        out += "}";
    }
    return out + "]}";
}

inline std::string planDigest(const Plan& plan) {
    auto text = canonicalJson(plan);
    return hex(data::sha256(text.data(), text.size()));
}

} // namespace aiverse::genesis::morph

#include "MorphSections.h"
