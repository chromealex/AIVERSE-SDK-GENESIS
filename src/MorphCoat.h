#pragma once
// Coats on the exported body: the `coat` method's reply (src/Coat.h) painted
// onto the surface and turned into cover textures.
//
//   paintCoat      vertex colours in the body frame (+Z forward, +X left, +Y up):
//                  countershading by the surface normal, stripes, spots,
//                  rosettes, bands, mottle and eyespots with the reply's period;
//                  feathers along their own length (shade per feather, dark
//                  flight-feather tips, bars or tip spots from the pattern),
//                  fawn spots, the breeding colour on its display parts
//   coatTiles      256x256 tiling height maps per cover: fur in combed clumps of
//                  strands, feather vanes with rachis and barbs, overlapping
//                  scales, chitin cells, armour plates with tubercles, shell
//                  growth lines, skin furrows and down; the feature size is the reply's
//                  featureMm against the UV tile (MorphUv.h: 2^(e-4) m), gloss
//                  and relief set roughness and normal depth
//   buildCoatMaterials  covered parts get the coat tiles, organs (eyes, horns,
//                  beaks, fins) keep the Morphospace tiles of MorphMaterials.h
//
// Without a coat nothing here runs and the export stays byte-identical to the
// Python Morphospace path. Base colour tiles stay grey: glTF multiplies them
// with COLOR_0, which carries the palette and the pattern.
#include "MorphMaterials.h"
#include <set>

namespace aiverse::genesis::morph {

struct CoatLook {
    std::string strategy = "camouflage", cover = "fur", pattern = "plain";
    double featureM = .002, lengthM = .01, gloss = .1, relief = .5, periodM = .1, contrast = 0, countershade = .5;
    bool down = false, juvenileSpots = false;
    Vec3 base{.4, .3, .2}, belly{.6, .5, .4}, marking{.2, .15, .1}, display{.4, .3, .2};
    std::set<std::string> displayParts;
};

// Accepts the whole `coat` reply or its "coat" object.
inline CoatLook parseCoat(const Json& reply) {
    const Json& c = reply.find("coat") ? reply["coat"] : reply;
    auto num = [](const Json& v) { return detail::number(v); };
    auto rgb = [&](const Json& v) {
        require(v.isArray() && v.arr.size() == 3, "coat colour");
        return Vec3{num(v.arr[0]), num(v.arr[1]), num(v.arr[2])};
    };
    CoatLook k;
    k.strategy = c["strategy"].str();
    const Json& t = c["texture"];
    k.cover = t["cover"].str();
    k.featureM = std::max(num(t["featureMm"]), .2)/1000;
    k.lengthM = std::max(num(t["lengthMm"]), .2)/1000;
    k.gloss = num(t["glossPermille"])/1000;
    k.relief = num(t["reliefPermille"])/1000;
    k.down = t["down"].boolean();
    const Json& p = c["palette"];
    k.base = rgb(p["base"]);
    k.belly = rgb(p["belly"]);
    k.marking = rgb(p["marking"]);
    k.display = rgb(p["display"]);
    const Json& m = c["markings"];
    k.pattern = m["pattern"].str();
    k.periodM = std::max(num(m["periodMm"]), 1.)/1000;
    k.contrast = num(m["contrastPermille"])/1000;
    k.countershade = num(m["countershadePermille"])/1000;
    k.juvenileSpots = m["juvenileSpots"].boolean();
    if (auto* d = c.find("displayParts"))
        for (auto& x : d->arr) k.displayParts.insert(x.str());
    static const std::set<std::string> covers = {"fur", "feathers", "scales", "chitin", "plates", "skin", "shell"};
    require(covers.count(k.cover) > 0, "coat cover");
    return k;
}

namespace coatd {

inline std::uint64_t mix64(std::uint64_t x) {
    x += 0x9E3779B97F4A7C15ULL;
    x = (x ^ (x >> 30))*0xBF58476D1CE4E5B9ULL;
    x = (x ^ (x >> 27))*0x94D049BB133111EBULL;
    return x ^ (x >> 31);
}
inline double hash(long long a, long long b, long long c, std::uint32_t seed) {
    std::uint64_t h = mix64(seed);
    h = mix64(h ^ (std::uint64_t)a);
    h = mix64(h ^ (std::uint64_t)b);
    h = mix64(h ^ (std::uint64_t)c);
    return (double)(h >> 11)*(1./9007199254740992.);
}
inline double smooth(double e0, double e1, double x) {
    double t = std::clamp((x - e0)/(e1 - e0), 0., 1.);
    return t*t*(3 - 2*t);
}
inline Vec3 lerp(const Vec3& a, const Vec3& b, double t) {
    return {a[0] + (b[0]-a[0])*t, a[1] + (b[1]-a[1])*t, a[2] + (b[2]-a[2])*t};
}
// Distances to the nearest and second nearest jittered feature point (cells of 1).
inline std::pair<double, double> cells(const Vec3& p, std::uint32_t seed) {
    long long cx = (long long)std::floor(p[0]), cy = (long long)std::floor(p[1]), cz = (long long)std::floor(p[2]);
    double f1 = 9, f2 = 9;
    for (long long i = cx - 1; i <= cx + 1; ++i)
        for (long long j = cy - 1; j <= cy + 1; ++j)
            for (long long k = cz - 1; k <= cz + 1; ++k) {
                Vec3 q{i + hash(i, j, k, seed), j + hash(i, j, k, seed + 1), k + hash(i, j, k, seed + 2)};
                double d = std::sqrt((p[0]-q[0])*(p[0]-q[0]) + (p[1]-q[1])*(p[1]-q[1]) + (p[2]-q[2])*(p[2]-q[2]));
                if (d < f1) f2 = f1, f1 = d;
                else if (d < f2) f2 = d;
            }
    return {f1, f2};
}
// Smooth value noise, 0..1.
inline double noise(const Vec3& p, std::uint32_t seed) {
    long long x = (long long)std::floor(p[0]), y = (long long)std::floor(p[1]), z = (long long)std::floor(p[2]);
    double fx = smooth(0, 1, p[0] - x), fy = smooth(0, 1, p[1] - y), fz = smooth(0, 1, p[2] - z);
    double v[2][2][2];
    for (int i = 0; i < 2; ++i)
        for (int j = 0; j < 2; ++j)
            for (int k = 0; k < 2; ++k) v[i][j][k] = hash(x + i, y + j, z + k, seed);
    auto l = [](double a, double b, double t) { return a + (b - a)*t; };
    return l(l(l(v[0][0][0], v[1][0][0], fx), l(v[0][1][0], v[1][1][0], fx), fy),
             l(l(v[0][0][1], v[1][0][1], fx), l(v[0][1][1], v[1][1][1], fx), fy), fz);
}

}  // namespace coatd

// The parts that wear the coat: whatever Morphospace would texture with the
// plan's own cover (not eyes, horns, beaks, fins or plant organs), plus
// feathers and armour plates.
inline bool coated(const Part& part) {
    if (part.plant) return false;
    if (part.role == "feather" || part.role == "plate") return true;
    const std::string r = resolveCover(part.cover, part.role);
    // Smooth-skinned trunks (Morphospace "mucous"): medusae, soft swimmers.
    if (part.cover == "smooth" && r == "mucous" && part.role != "sensor" && part.role != "tentacle" && part.role != "fin")
        return true;
    return r == part.cover;
}

// An eye: a dark round pupil in an iris of the coat's own warmth, a dark rim where the lids meet it.
inline void paintEye(const Part& eye, const Vec3& p, const CoatLook& k, Vec4& colour) {
    using namespace coatd;
    const Vec3 a = eye.points.front(), b = eye.points.back();
    const double r = std::max(std::max(eye.radii.back()[0], eye.radii.back()[1]), 1e-6);
    Vec3 axis{b[0] - a[0], b[1] - a[1], b[2] - a[2]}, d{p[0] - b[0], p[1] - b[1], p[2] - b[2]};
    const double la = std::sqrt(axis[0]*axis[0] + axis[1]*axis[1] + axis[2]*axis[2]);
    if (la < 1e-9) return;
    double along = 0, across = 0;
    for (int j = 0; j < 3; ++j) along += d[j]*axis[j]/la;
    for (int j = 0; j < 3; ++j) across += std::pow(d[j] - along*axis[j]/la, 2);
    across = std::sqrt(across)/r;   // 0 on the axis, 1 at the rim
    const Vec3 warm{.30, .13, .035}, iris = lerp(warm, k.base, .3);
    Vec3 c = lerp({.004, .004, .005}, iris, smooth(.38, .50, across));
    c = lerp(c, {.012, .009, .007}, smooth(.66, .85, across));
    if (along < -.2*r) c = {.012, .009, .007};
    for (int j = 0; j < 3; ++j) colour[j] = c[j];
    colour[3] = 1;
}

// What every real coat has besides its pattern: uneven growth, a darker line along the spine, legs
// darkening to the feet, a dark nose with a paler muzzle behind it, and dark skin around the eyes.
inline void wearCoat(const Part& pt, const Vec3& p, const Vec3& nm, const CoatLook& k, double floorY, double topY, double span,
                     const std::vector<std::pair<Vec3, double>>& eyes, std::uint32_t seed, Vec3& c) {
    using namespace coatd;
    const double hair = k.cover == "fur" ? 1 : .6;
    // Patches a hand wide, then streaks lying along the body.
    const double big = noise({p[0]/(span*.09), p[1]/(span*.09), p[2]/(span*.16)}, seed + 51) - .5;
    const double streak = noise({p[0]/(span*.022), p[1]/(span*.022), p[2]/(span*.07)}, seed + 52) - .5;
    const double shade = 1 + hair*(.30*big + .26*streak);
    for (int j = 0; j < 3; ++j) c[j] *= shade;
    c = lerp(c, k.marking, std::max(0., big)*.25*hair);
    const bool trunk = pt.role == "body" || pt.role == "neck" || pt.role == "tail";
    if (trunk) c = lerp(c, {c[0]*.5, c[1]*.47, c[2]*.45}, smooth(.90, .985, nm[1])*.8*hair);
    if (pt.role == "limb" || pt.role == "digit") {
        const double h = (p[1] - floorY)/std::max(topY - floorY, 1e-9);
        if (h > -1e-6) {
            c = lerp(c, {c[0]*.38, c[1]*.35, c[2]*.33}, (1 - smooth(.08, .34, h))*.85);
            c = lerp(c, {.030, .026, .022}, 1 - smooth(.018, .034, h));   // hooves, claws, soles
        }
    }
    if (pt.role == "head" && pt.points.size() > 1) {
        const Vec3 a = pt.points.front(), b = pt.points.back();
        double ll = 0, t = 0;
        for (int j = 0; j < 3; ++j) ll += (b[j] - a[j])*(b[j] - a[j]), t += (p[j] - a[j])*(b[j] - a[j]);
        t /= std::max(ll, 1e-12);
        const double muzzle = smooth(.55, .85, t);
        c = lerp(c, {c[0]*.6 + .10, c[1]*.6 + .085, c[2]*.6 + .07}, muzzle*.45);
        c = lerp(c, {.022, .018, .017}, smooth(.98, 1.06, t)*smooth(-.5, .1, nm[1]));
        for (auto& [e, r] : eyes) {
            const double d = std::sqrt(std::pow(p[0]-e[0], 2) + std::pow(p[1]-e[1], 2) + std::pow(p[2]-e[2], 2))/std::max(r, 1e-6);
            c = lerp(c, {c[0]*.22, c[1]*.2, c[2]*.19}, 1 - smooth(1.15, 2.1, d));
        }
    }
}

// Vertex colours from the coat. Positions in metres, body frame.
inline void paintCoat(const Plan& plan, Surface& s, const CoatLook& k, std::uint32_t seed) {
    using namespace coatd;
    const size_t n = s.positions.size();
    require(s.normals.size() == n && s.colors.size() == n, "coat: surface");
    std::vector<int> part(n, INT32_MAX);
    for (size_t f = 0; f < s.faceParts.size(); ++f)
        for (int c = 0; c < 3; ++c) {
            int& v = part[s.indices[3*f + c]];
            v = std::min(v, s.faceParts[f]);
        }
    const double P = k.periodM;
    // Landmarks of the body for the marks every coat has: its size, the ground line and the eyes.
    double floorY = INFINITY, topY = -INFINITY, span = 0;
    for (int a = 0; a < 3; ++a) {
        double lo = INFINITY, hi = -INFINITY;
        for (auto& p : s.positions) lo = std::min(lo, p[a]), hi = std::max(hi, p[a]);
        span = std::max(span, hi - lo);
        if (a == 1) floorY = lo, topY = hi;
    }
    std::vector<std::pair<Vec3, double>> eyes;
    for (auto& q : plan.parts)
        if (q.role == "sensor" && !q.points.empty())
            eyes.push_back({q.points.back(), std::max(q.radii.front()[0], q.radii.front()[1])});
    for (size_t i = 0; i < n; ++i) {
        const Part& pt = plan.parts.at(part[i]);
        if (pt.role == "sensor" && !pt.plant && pt.points.size() > 1) {
            paintEye(pt, s.positions[i], k, s.colors[i]);
            continue;
        }
        if (!coated(pt)) continue;
        const Vec3& p = s.positions[i];
        const Vec3& nm = s.normals[i];
        // Countershading: belly colour under the body, the back above.
        // The flanks keep the back colour; the light belly starts where the side turns under.
        double up = smooth(-.65, -.1, nm[1]);
        Vec3 c = lerp(k.belly, k.base, 1 - (1 - up)*std::min(k.countershade*1.4, 1.));
        const bool limb = pt.role == "limb" || pt.role == "digit";
        if (limb) c = lerp(c, k.marking, .18);   // darker legs
        double mark = 0;
        const Vec3 q{p[0]/P, p[1]/P, p[2]/P};
        if (pt.role == "feather") {
            // Plumage: patterns run along each feather, not across the body. Every feather is a
            // shade of its own (seeded), flight feathers (on wings and tails) darken to the tip, and
            // the pattern gene's markings become bars across the vane (stripes, bands), a pale spot
            // at the tip (spots, rosettes) or feathers of mixed shades (mottle).
            const int index = part[i];
            const std::string& host = pt.parent >= 0 ? plan.parts[size_t(pt.parent)].role : pt.role;
            const bool flight = host == "wing" || host == "tail" || host == "fin";
            const Vec3 a = pt.points.front(), b = pt.points.back();
            const Vec3 ab{b[0] - a[0], b[1] - a[1], b[2] - a[2]};
            const double ll = std::max(ab[0]*ab[0] + ab[1]*ab[1] + ab[2]*ab[2], 1e-12);
            const double t = std::clamp(((p[0] - a[0])*ab[0] + (p[1] - a[1])*ab[1] + (p[2] - a[2])*ab[2])/ll, 0., 1.);
            const double own = hash(index, 17, 3, seed);   // 0..1
            const double mottle = k.pattern == "mottle" ? .30 : .10;
            c = lerp(c, own < .5 ? k.marking : k.belly, std::fabs(own - .5)*2*mottle);
            if (k.pattern == "stripes" || k.pattern == "bands") {
                const double bars = 3 + std::floor(hash(index, 5, 11, seed)*2), v = t*bars + .5*own;
                const double f = v - std::floor(v);
                mark = smooth(.30, .42, f)*(1 - smooth(.58, .70, f))*smooth(.08, .2, t);
            } else if (k.pattern == "spots" || k.pattern == "rosettes") {
                c = lerp(c, k.belly, (1 - smooth(.06, .11, std::fabs(t - .84)))*.8*k.contrast);
            }
            c = lerp(c, k.marking, smooth(.45, .95, t)*(flight ? .8 : .3));
            c = lerp(c, k.marking, mark*k.contrast);
            if (k.strategy == "display" && (k.displayParts.count(host) || k.displayParts.count("feather")))
                c = lerp(c, k.display, .85*(1 - smooth(.55, .9, t)));
            for (int j = 0; j < 3; ++j) s.colors[i][j] = std::clamp(c[j], 0., 1.);
            s.colors[i][3] = 1;
            continue;
        }
        const double back = smooth(-.35, .15, nm[1]);   // patterns fade on the belly
        if (k.pattern == "stripes") {
            // Transverse stripes with a little wobble, like a tiger's or a zebra fish's.
            double v = q[2] + .25*std::sin(q[1]*2.1 + q[0]*.7) + .15*(noise({q[0]*1.5, q[1]*1.5, q[2]*1.5}, seed) - .5);
            double f = v - std::floor(v);
            mark = smooth(.35, .55, 1 - std::fabs(f - .25)*2.6)*back;
        } else if (k.pattern == "spots") {
            auto [f1, f2] = cells(q, seed);
            mark = (1 - smooth(.46, .54, f1))*back;
        } else if (k.pattern == "rosettes") {
            auto [f1, f2] = cells(q, seed);
            const double ring = 1 - smooth(.07, .13, std::fabs(f1 - .44));
            mark = std::max(ring, .3*(1 - smooth(.22, .30, f1)))*back;
        } else if (k.pattern == "bands") {
            const double v = (pt.role == "body" || pt.role == "neck" || pt.role == "tail" || pt.role == "head") ? q[2] : q[1];
            const double f = v - std::floor(v);
            mark = 1 - smooth(.42, .50, f) + smooth(.92, 1., f);
            mark = std::clamp(mark, 0., 1.)*std::max(back, .6);
        } else if (k.pattern == "mottle") {
            double m = .55*noise(q, seed) + .3*noise({q[0]*2.3, q[1]*2.3, q[2]*2.3}, seed + 7) +
                       .15*noise({q[0]*5.1, q[1]*5.1, q[2]*5.1}, seed + 9);
            mark = smooth(.42, .62, m)*back;
        } else if (k.pattern == "eyespots" && pt.role == "wing") {
            auto [f1, f2] = cells({q[0]*.5, q[1]*.5, q[2]*.5}, seed);
            if (f1 < .12) c = k.display;
            mark = 1 - smooth(.02, .05, std::fabs(f1 - .17));
        }
        if (k.juvenileSpots) {
            // Two rows of white spots along the back and flanks of a fawn or cub.
            auto [f1, f2] = cells({q[0]*1.3, q[1]*1.3, q[2]*1.3}, seed + 31);
            const double flank = smooth(-.1, .3, nm[1])*(1 - smooth(.85, .98, nm[1]));
            mark = std::max(mark, (1 - smooth(.38, .45, f1))*flank);
        }
        c = lerp(c, k.marking, mark*k.contrast);
        // The breeding colour on its parts: the upper head, the tail, wings, fins.
        if (k.strategy == "display" && k.displayParts.count(pt.role)) {
            double w = pt.role == "head" ? smooth(-.2, .4, nm[1]) : 1.;
            c = lerp(c, k.display, w*.9);
        }
        if (k.cover == "fur" || k.cover == "skin" || k.cover == "scales") wearCoat(pt, p, nm, k, floorY, topY, span, eyes, seed, c);
        for (int j = 0; j < 3; ++j) s.colors[i][j] = std::clamp(c[j], 0., 1.);
        s.colors[i][3] = 1;
    }
}

// ---- cover tiles ------------------------------------------------------------------
namespace coatd {

constexpr int TILE = 256;

inline std::string png(const std::vector<std::uint8_t>& pixels, int size) {
    using namespace tex;
    const size_t stride = 3*(size_t)size;
    std::vector<std::uint8_t> scan;
    for (size_t i = 0; i < pixels.size(); i += stride) {
        scan.push_back(0);
        scan.insert(scan.end(), pixels.begin() + i, pixels.begin() + i + stride);
    }
    std::string stream = "\x78\x01";
    for (size_t at = 0; at < scan.size(); at += 65535) {   // stored deflate blocks of at most 65535 bytes
        const size_t n = std::min<size_t>(65535, scan.size() - at);
        const std::uint16_t len = (std::uint16_t)n;
        stream.push_back((char)(at + n == scan.size()));
        stream.push_back((char)(len & 255));
        stream.push_back((char)(len >> 8));
        stream.push_back((char)((len ^ 65535) & 255));
        stream.push_back((char)((len ^ 65535) >> 8));
        stream.append(scan.begin() + (std::ptrdiff_t)at, scan.begin() + (std::ptrdiff_t)(at + n));
    }
    be32(stream, adler32(scan));
    std::string header;
    be32(header, size);
    be32(header, size);
    header += std::string("\x08\x02\x00\x00\x00", 5);
    std::string out = "\x89PNG\r\n\x1a\n";
    chunk(out, "IHDR", header);
    chunk(out, "IDAT", stream);
    chunk(out, "IEND", "");
    return out;
}

// Periodic cell hash: cells wrap at `period` so the tile repeats seamlessly.
inline double wrapHash(long long i, long long j, long long period, std::uint32_t seed, int salt) {
    i = ((i % period) + period) % period;
    j = ((j % period) + period) % period;
    return hash(i, j, salt, seed);
}
// Periodic 2D Worley: f1, f2 and the nearest cell's id.
inline std::array<double, 3> worley(double x, double y, long long period, std::uint32_t seed) {
    long long cx = (long long)std::floor(x), cy = (long long)std::floor(y);
    double f1 = 9, f2 = 9, id = 0;
    for (long long i = cx - 1; i <= cx + 1; ++i)
        for (long long j = cy - 1; j <= cy + 1; ++j) {
            double px = i + .15 + .7*wrapHash(i, j, period, seed, 1), py = j + .15 + .7*wrapHash(i, j, period, seed, 2);
            double d = std::hypot(x - px, y - py);
            if (d < f1) f2 = f1, f1 = d, id = wrapHash(i, j, period, seed, 3);
            else if (d < f2) f2 = d;
        }
    return {f1, f2, id};
}
inline double frac(double x) { return x - std::floor(x); }
// Periodic value noise 0..1 with its own number of cells along each axis, so it can be stretched.
inline double wrapNoise(double u, double v, long long nu, long long nv, std::uint32_t seed) {
    const double x = u*(double)nu, y = v*(double)nv;
    const long long i = (long long)std::floor(x), j = (long long)std::floor(y);
    auto at = [&](long long a, long long b) { return hash(((a % nu) + nu) % nu, ((b % nv) + nv) % nv, 91, seed); };
    const double tx = smooth(0, 1, x - (double)i), ty = smooth(0, 1, y - (double)j);
    const double a = at(i, j) + (at(i + 1, j) - at(i, j))*tx, b = at(i, j + 1) + (at(i + 1, j + 1) - at(i, j + 1))*tx;
    return a + (b - a)*ty;
}

// Height 0..1 at tile pixel (x, y); r = features across the tile.
inline double height(const std::string& cover, bool down, int x, int y, int r, double lengthRatio, std::uint32_t seed) {
    const double u = (x + .5)/TILE, v = (y + .5)/TILE;
    const double grain = hash(x, y, 77, seed);
    if (down) {
        // Fluff: soft overlapping tufts, no strand direction.
        auto w = worley(u*r, v*r, r, seed);
        return .55 + .3*(1 - std::min(w[0]*1.6, 1.)) + .15*grain;
    }
    if (cover == "fur") {
        // A combed coat: strands run along v, bend together in locks and lie over each other, so the
        // tile reads as hair from a hand's length and as soft streaks further away.
        const int hairs = std::clamp(r*3, 40, TILE*3/8);
        const double lr = std::clamp(lengthRatio, .12, 1.);
        const long long rows = std::max(2L, std::lround(1.5/lr));
        const double bend = (wrapNoise(u, v, 5, 3, seed + 21) - .5)*.10 + (wrapNoise(u, v, 13, 7, seed + 22) - .5)*.035;
        const double su = u + bend;
        const double lock = wrapNoise(su, v, std::max(hairs/7, 5), rows, seed + 23);
        const double lock2 = wrapNoise(su + .37, v, std::max(hairs/3, 9), rows*2, seed + 24);
        const double hair = wrapNoise(su, v, hairs, rows*2, seed + 25);
        const double fine = wrapNoise(su, v, hairs*2, rows*3, seed + 26);
        const double gapped = smooth(.12, .5, lock2);   // dark partings between locks
        return std::clamp((.10 + .34*lock + .22*lock2 + .28*hair + .14*fine)*(.6 + .4*gapped) + .03*grain, 0., 1.);
    }
    if (cover == "feathers") {
        // Rows of vanes, offset by half; each with a rachis and slanted barbs,
        // the lower row covering the upper one's base.
        const double gy = v*r, row = std::floor(gy);
        const double gx = u*r + (((long long)row) & 1 ? .5 : 0);
        const double lx = frac(gx)*2 - 1, ly = frac(gy);
        const double edge = 1 - smooth(.75, 1., std::fabs(lx)/(.35 + .65*ly + 1e-9));
        const double rachis = 1 - smooth(.0, .08, std::fabs(lx));
        const double barbs = .5 + .5*std::sin((ly*14 + std::fabs(lx)*9)*PI);
        return std::clamp(.12 + edge*(.45 + .25*barbs*ly) + .25*rachis*edge + .08*grain, 0., 1.);
    }
    if (cover == "scales") {
        // Overlapping round scales: each row shifted by half, its top rim proud.
        double best = 0;
        for (int k = 0; k < 2; ++k) {
            const double gy = v*r + k*.5, row = std::floor(gy);
            const double gx = u*r + (((long long)row + k) & 1 ? .5 : 0);
            const double lx = frac(gx) - .5, ly = frac(gy) - .5;
            const double d = std::sqrt(lx*lx*1.1 + ly*ly)*2;
            const double dome = std::max(0., 1 - d*d)*(.6 + .4*(ly + .5));
            best = std::max(best, dome);
        }
        return std::clamp(.1 + .82*best + .08*grain, 0., 1.);
    }
    if (cover == "chitin") {
        // Polygonal cuticle cells with grooves and fine pits.
        auto w = worley(u*r, v*r, r, seed);
        const double groove = smooth(.0, .12, w[1] - w[0]);
        const double pit = 1 - smooth(.0, .05, std::fabs(w[0] - .25))*.15;
        return std::clamp(.15 + .7*groove*pit + .1*w[2] + .05*grain, 0., 1.);
    }
    if (cover == "plates") {
        // Rectangular osteoderms in bands with gaps, a domed top and tubercles.
        const int bands = std::max(r/2, 1);
        const double gy = v*bands, row = std::floor(gy);
        const double gx = u*r + (((long long)row) & 1 ? .5 : 0);
        const double lx = frac(gx) - .5, ly = frac(gy) - .5;
        const double gap = smooth(.40, .46, std::max(std::fabs(lx), std::fabs(ly)));
        const double dome = 1 - (lx*lx + ly*ly)*1.6;
        auto w = worley(u*r*4, v*r*4, r*4, seed + 11);
        const double tubercle = 1 - smooth(.1, .3, w[0]);
        return std::clamp((.25 + .55*dome + .15*tubercle)*(1 - gap) + .05*grain, 0., 1.);
    }
    if (cover == "shell") {
        const double ring = .5 + .5*std::sin(v*r*2*PI + .6*std::sin(u*2*PI));
        return std::clamp(.2 + .6*ring + .2*grain, 0., 1.);
    }
    // skin: a net of furrows around uneven pads, a finer net inside them, folds and pores.
    const int n1 = std::max(r/2, 4), n2 = n1*3;
    const double wu = u + (wrapNoise(u, v, 6, 6, seed + 31) - .5)*.06, wv = v + (wrapNoise(u, v, 6, 6, seed + 32) - .5)*.06;
    const auto pad = worley(wu*n1, wv*n1, n1, seed + 33), small = worley(wu*n2, wv*n2, n2, seed + 34);
    const double fold = wrapNoise(u, v, 4, 9, seed + 35);
    return std::clamp(.12 + .42*smooth(.0, .22, pad[1] - pad[0]) + .24*smooth(.0, .3, small[1] - small[0]) + .14*fold + .08*grain, 0., 1.);
}

}  // namespace coatd

// The cover's three maps. tileM: metres one UV unit spans on this surface.
inline TileMaps coatTiles(const CoatLook& k, double tileM, std::uint32_t seed) {
    using namespace coatd;
    const int r = (int)std::clamp(std::lround(tileM/k.featureM), 1L, 32L);
    const double lengthRatio = k.lengthM/(tileM/r)/6;
    std::vector<double> h((size_t)TILE*TILE);
    for (int y = 0; y < TILE; ++y)
        for (int x = 0; x < TILE; ++x) h[(size_t)y*TILE + x] = height(k.cover, k.down, x, y, r, lengthRatio, seed);
    std::vector<std::uint8_t> color, mr, nm;
    const double rough = std::clamp(1 - k.gloss, .08, 1.);
    const bool hairy = k.cover == "fur" || k.down;
    const double depth = (.3 + 1.2*k.relief)*(hairy ? 2.2 : 1.6);   // slope per unit of height between neighbouring texels
    auto at = [&](int x, int y) { return h[(size_t)((y + TILE) % TILE)*TILE + (x + TILE) % TILE]; };
    for (int y = 0; y < TILE; ++y)
        for (int x = 0; x < TILE; ++x) {
            const double v = at(x, y);
            // Grey albedo, darker in the crevices; COLOR_0 brings the hue.
            const double lin = hairy ? .30 + .95*v : .48 + .62*v;
            const double srgb = lin <= .0031308 ? lin*12.92 : 1.055*std::pow(lin, 1/2.4) - .055;
            const auto c = (std::uint8_t)std::lround(std::clamp(srgb, 0., 1.)*255);
            color.insert(color.end(), {c, c, c});
            const double rg = std::clamp(rough*(.8 + .4*(1 - v)), .05, 1.);
            mr.insert(mr.end(), {255, (std::uint8_t)std::lround(rg*255), 0});
            const double dx = (at(x - 1, y) - at(x + 1, y))*depth, dy = (at(x, y - 1) - at(x, y + 1))*depth;
            const double len = std::sqrt(dx*dx + dy*dy + 1);
            nm.insert(nm.end(), {(std::uint8_t)std::lround((dx/len*.5 + .5)*255), (std::uint8_t)std::lround((dy/len*.5 + .5)*255),
                                 (std::uint8_t)std::lround((1/len*.5 + .5)*255)});
        }
    return {png(color, TILE), png(mr, TILE), png(nm, TILE)};
}

// A wet, smooth eyeball: white under the painted iris, no relief.
inline TileMaps eyeTiles() {
    const int size = 8;
    std::vector<std::uint8_t> white((size_t)size*size*3, 255), mr, nm;
    for (int i = 0; i < size*size; ++i) {
        mr.insert(mr.end(), {255, 15, 0});
        nm.insert(nm.end(), {128, 128, 255});
    }
    return {coatd::png(white, size), coatd::png(mr, size), coatd::png(nm, size)};
}

// Metres per UV unit, as MorphUv.h unwrap() chooses it (scale 2^(4-e)).
inline double uvTileMetres(const Surface& s) {
    double span = 0;
    for (int k = 0; k < 3; ++k) {
        double lo = INFINITY, hi = -INFINITY;
        for (auto& p : s.positions) lo = std::min(lo, p[k]), hi = std::max(hi, p[k]);
        span = std::max(span, hi - lo);
    }
    int e;
    std::frexp(span, &e);
    return std::ldexp(1., e - 4);
}

// buildMaterials with the coat: covered parts share one coat material
// (feathers and plates their own), the rest keep the Morphospace tiles.
inline Materials buildCoatMaterials(const Plan& plan, const Surface& surface, std::uint32_t seed, const CoatLook& k) {
    Materials base = buildMaterials(plan, surface, seed);   // validates UVs and tangents
    const bool normal = !surface.tangents.empty();
    const double tileM = uvTileMetres(surface);
    std::vector<std::string> tokens(plan.parts.size());
    for (size_t i = 0; i < plan.parts.size(); ++i) {
        const Part& p = plan.parts[i];
        if (p.role == "sensor" && !p.plant) tokens[i] = "coat-eye";
        if (!coated(p)) continue;
        if (p.role == "feather") tokens[i] = "coat-feathers";
        else if (p.role == "plate") tokens[i] = "coat-plates";
        else tokens[i] = "coat-" + std::string(k.down ? "down" : k.cover);
    }
    Materials out;
    std::map<std::string, int> index;
    std::vector<int> faces;
    for (size_t f = 0; f < surface.faceParts.size(); ++f) {
        const int part = surface.faceParts[f];
        std::string token = tokens[part];
        if (token.empty()) {
            const Material& m = base.materials[base.faceMaterials[f]];
            token = m.token;
            if (!index.count(token)) {
                index[token] = (int)out.materials.size();
                out.materials.push_back(m);
            }
        } else if (token == "coat-eye") {
            if (!index.count(token)) {
                index[token] = (int)out.materials.size();
                out.materials.push_back({token, .06, eyeTiles(), normal});
            }
        } else if (!index.count(token)) {
            CoatLook look = k;
            if (token == "coat-feathers") look.cover = "feathers", look.down = false;
            if (token == "coat-plates") look.cover = "plates", look.down = false, look.relief = std::max(k.relief, .8);
            if (look.cover == "plates" && k.cover != "plates") look.featureM = std::max(k.featureM, tileM/6);
            index[token] = (int)out.materials.size();
            // The name tells a renderer with finer maps of its own what this is and how many hairs, scales or
            // cells lie across one UV unit (examples/scene/Craft.h Covers).
            out.materials.push_back({token, std::clamp(1 - look.gloss, .08, 1.), coatTiles(look, tileM, seed), normal});
            out.materials.back().name = token + "*" + std::to_string(std::lround(std::max(tileM/look.featureM, 1.)));
        }
        faces.push_back(index.at(token));
    }
    out.faceMaterials = std::move(faces);
    return out;
}

}  // namespace aiverse::genesis::morph
