#pragma once
// Fur and feathers as geometry (docs/morph-runtime.md, "Fur and feathers"): the coat of src/Coat.h
// (cover, hair length, feature size, pattern colours) grown out of the exported surface, not only
// painted on it. Everything goes into the same vertex table as the body, skinned to the same joints
// and carrying the same blendshape offsets, so it walks, breathes and makes faces with the skin.
//
//   fur shells     furred faces are copied `shells` times along their normal, each copy a cut-out
//                  (alpha MASK) of a tapered strand texture: shell t shows the strands taller than
//                  t, so strands thin toward their tips. The tip layers lean along the coat's flow
//                  (backward on the trunk and head, down the legs and tail) and sag under gravity.
//                  Length by region: full on the back and tail, shorter on the belly, the legs'
//                  lower ends and the face; never more than a quarter of the local body radius.
//                  Roots are darker (occlusion), tips lighter. Strand spacing from featureMm.
//   feather cards  feather-covered trunk, neck, head and tail faces get overlapping contour
//                  feathers: curved cut-out cards with a vane and a rachis, rooted in the skin and
//                  lying back along the flow like shingles; size from featureMm and lengthMm.
//   LOD            GlbLod levels: half the shells (cards kept) below lod1Pixels of screen height,
//                  the bare painted body below lod2Pixels (extras aiverseLods, AIVERSE Renderer3D).
//
// The body itself is unchanged, so a viewer without alpha masks still sees the painted coat.
// Plan-generic: any part whose cover is fur or feathers, any planet. Deterministic.
#include "MorphCoat.h"
#include "MorphGlb.h"
#include "MorphRig.h"
#include <algorithm>
#include <cmath>

namespace aiverse::genesis::morph {

struct FurOptions {
    int shells = 10;            // shell layers at LOD 0
    double lod1Pixels = 260;    // half the shells below this screen height
    double lod2Pixels = 90;     // body only below this
    double maxShare = .25;      // hair length cap: share of the local part radius
    double strandsPerRepeat = 24;   // strands across one texture repeat
    std::vector<char> bare;     // per vertex: no hair (the lips and mouth of MorphFace.h); empty = none
};

struct FurResult {
    int shellFaces = 0, cards = 0;
    std::vector<GlbLod> lods;   // for GlbAsset::lods (empty: nothing grown)
};

namespace fur {

inline double smooth(double e0, double e1, double x) {
    const double t = std::clamp((x - e0)/(e1 - e0), 0., 1.);
    return t*t*(3 - 2*t);
}

// RGBA PNG, stored deflate blocks of at most 65535 bytes.
inline std::string pngRgba(const std::vector<std::uint8_t>& pixels, int w, int h) {
    using namespace tex;
    const size_t stride = 4*(size_t)w;
    std::vector<std::uint8_t> scan;
    for (size_t y = 0; y < (size_t)h; ++y) {
        scan.push_back(0);
        scan.insert(scan.end(), pixels.begin() + y*stride, pixels.begin() + (y + 1)*stride);
    }
    std::string stream = "\x78\x01";
    for (size_t at = 0; at < scan.size() || at == 0;) {
        const size_t n = std::min<size_t>(65535, scan.size() - at);
        const bool last = at + n >= scan.size();
        stream.push_back(last ? '\x01' : '\x00');
        stream.push_back((char)(n & 255));
        stream.push_back((char)(n >> 8));
        stream.push_back((char)((n ^ 65535) & 255));
        stream.push_back((char)((n ^ 65535) >> 8));
        stream.append(scan.begin() + (long)at, scan.begin() + (long)(at + n));
        at += n;
        if (last) break;
    }
    be32(stream, adler32(scan));
    std::string header;
    be32(header, (std::uint32_t)w);
    be32(header, (std::uint32_t)h);
    header += std::string("\x08\x06\x00\x00\x00", 5);
    std::string out = "\x89PNG\r\n\x1a\n";
    chunk(out, "IHDR", header);
    chunk(out, "IDAT", stream);
    chunk(out, "IEND", "");
    return out;
}

inline std::string flatNormal(int size) {
    std::vector<std::uint8_t> p;
    for (int i = 0; i < size*size; ++i) p.insert(p.end(), {128, 128, 255});
    return coatd::png(p, size);
}
inline std::string roughness(int size, double r) {
    std::vector<std::uint8_t> p;
    for (int i = 0; i < size*size; ++i) p.insert(p.end(), {255, (std::uint8_t)std::lround(std::clamp(r, 0., 1.)*255), 0});
    return coatd::png(p, size);
}

constexpr int TILE = 128;

// Strand map: alpha = how high the strand at this texel reaches (0 between strands), a cone per
// strand so higher shells cut thinner strands; grey varies per strand and brightens to the tip.
inline std::string strands(int perRepeat, bool down, std::uint32_t seed) {
    std::vector<std::uint8_t> px;
    const double cell = double(TILE)/perRepeat;
    for (int y = 0; y < TILE; ++y)
        for (int x = 0; x < TILE; ++x) {
            const double gx = x/cell, gy = y/cell;
            const long long cx = (long long)std::floor(gx), cy = (long long)std::floor(gy);
            double reach = 0, grey = .85;
            for (long long j = -1; j <= 1; ++j)
                for (long long i = -1; i <= 1; ++i) {
                    const long long ix = ((cx + i) % perRepeat + perRepeat) % perRepeat, iy = ((cy + j) % perRepeat + perRepeat) % perRepeat;
                    for (int s = 0; s < 2; ++s) {   // two strands per cell
                        const double ox = coatd::hash(ix, iy, 1 + 4*s, seed), oy = coatd::hash(ix, iy, 2 + 4*s, seed);
                        const double px_ = cx + i + ox, py_ = cy + j + oy;
                        const double d = std::hypot(gx - px_, gy - py_);
                        const double r = (down ? .55 : .42) + .18*coatd::hash(ix, iy, 3 + 4*s, seed);
                        if (d >= r) continue;
                        const double h = (down ? .55 : .7) + .3*coatd::hash(ix, iy, 4 + 4*s, seed);
                        const double a = h*(1 - d/r);
                        if (a > reach) reach = a, grey = .78 + .22*coatd::hash(ix, iy, 9 + s, seed);
                    }
                }
            const double lin = std::clamp(grey*(.85 + .3*reach), 0., 1.);
            const double srgb = lin <= .0031308 ? lin*12.92 : 1.055*std::pow(lin, 1/2.4) - .055;
            const auto c = (std::uint8_t)std::lround(srgb*255);
            px.insert(px.end(), {c, c, c, (std::uint8_t)std::lround(std::clamp(reach, 0., 1.)*255)});
        }
    return pngRgba(px, TILE, TILE);
}

// A contour feather: rounded vane from the base (v = 0) to the tip (v = 1) across u, a darker
// rachis down the middle, barbs as fine oblique stripes, a ragged edge.
inline std::string featherCard(std::uint32_t seed) {
    std::vector<std::uint8_t> px;
    for (int y = 0; y < TILE; ++y)
        for (int x = 0; x < TILE; ++x) {
            const double u = (x + .5)/TILE*2 - 1, v = (y + .5)/TILE;
            const double half = .92*std::pow(std::sin(PI*std::min(v*1.05, 1.)), .55)*(1 - .25*v);
            const double barb = .5 + .5*std::sin((std::fabs(u)*2.2 - v*1.4)*TILE*.35);
            const double ragged = .06*coatd::hash(x/3, y/2, 17, seed);
            const bool in = std::fabs(u) < half - ragged && v > .02;
            const double rachis = 1 - smooth(.015, .05, std::fabs(u));
            const double lin = std::clamp(.86 - .25*rachis - .08*barb*(1 - rachis) + .08*v, 0., 1.);
            const double srgb = lin <= .0031308 ? lin*12.92 : 1.055*std::pow(lin, 1/2.4) - .055;
            const auto c = (std::uint8_t)std::lround(srgb*255);
            px.insert(px.end(), {c, c, c, (std::uint8_t)(in ? 255 : 0)});
        }
    return pngRgba(px, TILE, TILE);
}

// Coat flow at a vertex of a part: hair lies toward the tail on the trunk, neck and head, toward the
// free end on limbs, tails and digits, and sags under gravity.
inline Vec3 flow(const Part& p, const Vec3& n) {
    Vec3 axis = sub(p.points.back(), p.points.front());
    const bool trunk = p.role == "body" || p.role == "neck" || p.role == "head";
    if (trunk) axis = {-axis[0], -axis[1], -axis[2]};
    const double l = std::sqrt(dot(axis, axis));
    Vec3 f = l > 0 ? Vec3{axis[0]/l, axis[1]/l, axis[2]/l} : Vec3{0, 0, -1};
    f = {f[0], f[1] - .6, f[2]};
    const double d = dot(f, n);
    f = {f[0] - n[0]*d, f[1] - n[1]*d, f[2] - n[2]*d};
    const double m = std::sqrt(dot(f, f));
    return m > 1e-9 ? Vec3{f[0]/m, f[1]/m, f[2]/m} : Vec3{0, 0, 0};
}

// Nearest axis station of a part to v: (fraction along, radius there).
inline std::pair<double, double> station(const Part& p, const Vec3& v) {
    double best = INFINITY, at = 0, r = 0;
    for (size_t i = 0; i < p.points.size(); ++i) {
        const Vec3 d = sub(v, p.points[i]);
        const double dd = dot(d, d);
        if (dd < best) best = dd, at = p.points.size() > 1 ? double(i)/double(p.points.size() - 1) : 0,
                       r = std::max(p.radii[i][0], p.radii[i][1]);
    }
    return {at, r};
}

// Hair length share by region (1 on the back).
inline double region(const Part& p, double at, const Vec3& n) {
    if (p.role == "head") return .35;
    if (p.role == "limb" || p.role == "digit") return .75 - .45*at;
    if (p.role == "tail") return 1.1;
    if (p.role == "sensor" || p.role == "antenna") return .3;
    const double belly = smooth(-.2, -.7, n[1]);   // underside
    return 1 - .35*belly;
}

}  // namespace fur

// Whether this part grows hair (fur shells) or contour feathers (cards): its own cover.
inline bool furred(const Part& p) { return !p.plant && p.cover == "fur" && resolveCover(p.cover, p.role) == "fur"; }
inline bool feathered(const Part& p) {
    return !p.plant && p.cover == "feathers" && (p.role == "body" || p.role == "neck" || p.role == "head" || p.role == "tail");
}

// Grow the coat on an unwrapped, skinned surface. Appends vertices, faces, materials and the same
// offsets to every blendshape. k: the coat (cover, lengthM, featureM, down).
inline FurResult growCoat(const Plan& plan, Surface& s, Skin& skin, Materials& pbr, std::vector<MorphTarget>& targets,
                          const CoatLook& k, std::uint32_t seed, const FurOptions& o = {}) {
    FurResult out;
    const size_t n0 = s.positions.size(), f0 = s.faceParts.size(), m0 = pbr.materials.size();
    const bool tangents = !s.tangents.empty();
    const double tileM = uvTileMetres(s);
    std::vector<int> part(n0, -1);
    for (size_t t = 0; t < f0; ++t)
        for (int j = 0; j < 3; ++j) {
            int& p = part[size_t(s.indices[3*t + j])];
            if (p < 0) p = s.faceParts[t];
        }
    auto copyVertex = [&](size_t from, const Vec3& pos, const Vec2& uv, const Vec4& colour) {
        s.positions.push_back(f32(pos));
        s.normals.push_back(s.normals[from]);
        s.colors.push_back(colour);
        s.uvs.push_back(uv);
        if (tangents) s.tangents.push_back(s.tangents[from]);
        if (!s.sources.empty()) s.sources.push_back(int(s.positions.size()) - 1 + (1 << 28));
        skin.joints.push_back(skin.joints[from]);
        skin.weights.push_back(skin.weights[from]);
        for (auto& t : targets) {
            t.positions.push_back(t.positions[from]);
            if (!t.normals.empty()) t.normals.push_back(t.normals[from]);
        }
        return int(s.positions.size()) - 1;
    };
    auto material = [&](const std::string& token, const std::string& base, double cutoff, bool twoSided, double rough) {
        Material m;
        m.token = token;
        m.roughness = rough;
        m.maps.baseColor = base;
        m.maps.metallicRoughness = fur::roughness(16, rough);
        m.maps.normal = fur::flatNormal(16);
        m.normalMap = tangents;
        m.alphaMode = "MASK";
        m.alphaCutoff = cutoff;
        m.doubleSided = twoSided;
        pbr.materials.push_back(std::move(m));
        return int(pbr.materials.size()) - 1;
    };

    // ---- fur shells ----
    std::vector<int> furFaces;
    for (size_t t = 0; t < f0; ++t)
        if (furred(plan.parts[size_t(s.faceParts[t])])) furFaces.push_back(int(t));
    std::vector<int> shellMaterials;
    if (!furFaces.empty() && o.shells > 0) {
        const double L = std::max(k.lengthM, .001);
        const double spacing = std::clamp(std::max(3*k.featureM, .08*L), .0006, .008);
        const double repeatM = spacing*o.strandsPerRepeat;
        const double uvScale = tileM/repeatM;
        const std::string tex = fur::strands(int(o.strandsPerRepeat), k.down, seed);
        std::vector<int> used;
        std::vector<char> mark(n0, 0);
        for (int t : furFaces)
            for (int j = 0; j < 3; ++j) {
                const int v = s.indices[3*size_t(t) + j];
                if (!mark[size_t(v)]) mark[size_t(v)] = 1, used.push_back(v);
            }
        // Lofted bodies overlap their tubes: hair on a part buried inside another part's tube (the
        // forehead under the hair cap's front) does not grow.
        auto buried = [&](const Vec3& v, int own) {
            for (size_t q = 0; q < plan.parts.size(); ++q) {
                const Part& p = plan.parts[q];
                if (int(q) == own || p.plant || p.points.size() < 2) continue;
                for (size_t i = 0; i + 1 < p.points.size(); ++i) {
                    const Vec3 a = p.points[i], d = sub(p.points[i + 1], a);
                    const double dd = dot(d, d);
                    if (!(dd > 0)) continue;
                    const double t = std::clamp(dot(sub(v, a), d)/dd, 0., 1.);
                    const Vec3 ax{d[0]/std::sqrt(dd), d[1]/std::sqrt(dd), d[2]/std::sqrt(dd)};
                    const Vec3 c{a[0] + d[0]*t, a[1] + d[1]*t, a[2] + d[2]*t};
                    const Vec3 r = sub(v, c);
                    Vec3 lat = cross(ax, Vec3{0, 1, 0});
                    double ll = std::sqrt(dot(lat, lat));
                    lat = ll > 1e-6 ? Vec3{lat[0]/ll, lat[1]/ll, lat[2]/ll} : Vec3{1, 0, 0};
                    const Vec3 other = cross(lat, ax);
                    const double r0 = p.radii[i][0] + (p.radii[i + 1][0] - p.radii[i][0])*t;
                    const double r1 = p.radii[i][1] + (p.radii[i + 1][1] - p.radii[i][1])*t;
                    const double x = dot(r, lat)/std::max(r0, 1e-9), y = dot(r, other)/std::max(r1, 1e-9);
                    if (x*x + y*y < .94 && std::fabs(dot(r, ax)) < 1e-9 + std::sqrt(dd)) return true;
                }
            }
            return false;
        };
        {
            std::vector<char> deep(n0, 0);
            for (int v : used) deep[size_t(v)] = buried(s.positions[size_t(v)], part[size_t(v)]);
            std::vector<int> keep;
            for (int t : furFaces) {
                int d = 0;
                for (int j = 0; j < 3; ++j) {
                const size_t v = size_t(s.indices[3*size_t(t) + j]);
                d += deep[v] + (v < o.bare.size() && o.bare[v] ? 2 : 0);
            }
                if (d < 2) keep.push_back(t);
            }
            furFaces = std::move(keep);
            std::vector<int> stillUsed;
            std::fill(mark.begin(), mark.end(), 0);
            for (int t : furFaces)
                for (int j = 0; j < 3; ++j) {
                    const int v = s.indices[3*size_t(t) + j];
                    if (!mark[size_t(v)]) mark[size_t(v)] = 1, stillUsed.push_back(v);
                }
            used = std::move(stillUsed);
        }
        std::vector<double> length(n0, 0);
        std::vector<Vec3> comb(n0, Vec3{0, 0, 0});
        for (int v : used) {
            const Part& p = plan.parts[size_t(part[size_t(v)])];
            const auto [at, r] = fur::station(p, s.positions[size_t(v)]);
            length[size_t(v)] = std::min(L*fur::region(p, at, s.normals[size_t(v)]), o.maxShare*r);
            comb[size_t(v)] = fur::flow(p, s.normals[size_t(v)]);
        }
        for (int i = 1; i <= o.shells; ++i) {
            const double t = double(i)/o.shells;
            const int mat = material("fur_shell" + std::to_string(i), tex, std::clamp(t*.92, .04, .95), false, .9);
            shellMaterials.push_back(mat);
            std::vector<int> map(n0, -1);
            for (int v : used) {
                const double h = length[size_t(v)];
                const Vec3 nv = s.normals[size_t(v)];
                const Vec3 c = comb[size_t(v)];
                const double lean = .55*t*t;   // tips lean along the flow
                const Vec3 p{s.positions[size_t(v)][0] + (nv[0]*t*(1 - .3*t) + c[0]*lean)*h,
                             s.positions[size_t(v)][1] + (nv[1]*t*(1 - .3*t) + c[1]*lean)*h - .15*t*t*h,
                             s.positions[size_t(v)][2] + (nv[2]*t*(1 - .3*t) + c[2]*lean)*h};
                const Vec4 col = s.colors[size_t(v)];
                const double ao = .62 + .38*t;
                const Vec2 uv{s.uvs[size_t(v)][0]*uvScale, s.uvs[size_t(v)][1]*uvScale};
                map[size_t(v)] = copyVertex(size_t(v), p, uv, Vec4{std::min(col[0]*ao, 1.), std::min(col[1]*ao, 1.), std::min(col[2]*ao, 1.), 1});
            }
            for (int f : furFaces) {
                for (int j = 0; j < 3; ++j) s.indices.push_back(map[size_t(s.indices[3*size_t(f) + j])]);
                s.faceParts.push_back(s.faceParts[size_t(f)]);
                pbr.faceMaterials.push_back(mat);
                ++out.shellFaces;
            }
        }
    }

    // ---- feather cards ----
    int cardMaterial = -1;
    {
        std::vector<int> faces;
        for (size_t t = 0; t < f0; ++t)
            if (feathered(plan.parts[size_t(s.faceParts[t])])) {
                bool bare = false;
                for (int j = 0; j < 3; ++j) {
                    const size_t v = size_t(s.indices[3*t + j]);
                    bare |= v < o.bare.size() && o.bare[v];
                }
                if (!bare) faces.push_back(int(t));
            }
        const double len = std::clamp(std::max(k.lengthM, 2.5*k.featureM), .004, .08);
        const double spacing = .42*len;
        const std::string tex = faces.empty() ? std::string() : fur::featherCard(seed);
        for (int f : faces) {
            const int a = s.indices[3*size_t(f)], b = s.indices[3*size_t(f) + 1], c = s.indices[3*size_t(f) + 2];
            const Vec3 A = s.positions[size_t(a)], B = s.positions[size_t(b)], C = s.positions[size_t(c)];
            const Vec3 NA = s.normals[size_t(a)], NB = s.normals[size_t(b)], NC = s.normals[size_t(c)];
            const Vec3 cr = cross(sub(B, A), sub(C, A));
            const double area = .5*std::sqrt(dot(cr, cr));
            const double want = area/(spacing*spacing);
            int count = int(want);
            if (coatd::hash(f, 0, 41, seed) < want - count) ++count;
            const Part& p = plan.parts[size_t(s.faceParts[size_t(f)])];
            for (int q = 0; q < count; ++q) {
                double u = coatd::hash(f, q, 42, seed), v = coatd::hash(f, q, 43, seed);
                if (u + v > 1) u = 1 - u, v = 1 - v;
                const double w = 1 - u - v;
                const Vec3 at{A[0]*w + B[0]*u + C[0]*v, A[1]*w + B[1]*u + C[1]*v, A[2]*w + B[2]*u + C[2]*v};
                const Vec3 nr{NA[0]*w + NB[0]*u + NC[0]*v, NA[1]*w + NB[1]*u + NC[1]*v, NA[2]*w + NB[2]*u + NC[2]*v};
                const double nl = std::sqrt(dot(nr, nr));
                if (!(nl > 0)) continue;
                const Vec3 nv{nr[0]/nl, nr[1]/nl, nr[2]/nl};
                Vec3 fl = fur::flow(p, nv);
                if (dot(fl, fl) == 0) continue;
                const auto [st, rad] = fur::station(p, at);
                const double size = std::min(len*(p.role == "head" ? .55 : p.role == "tail" ? 1.3 : 1.)*(.85 + .3*coatd::hash(f, q, 44, seed)), .8*rad);
                const Vec3 side = cross(nv, fl);
                const size_t from = size_t(w >= u && w >= v ? a : u >= v ? b : c);
                const Vec4 col = s.colors[from];
                // Three rows (base, middle, tip) of two vertices: rooted a little under the skin,
                // lying back along the flow, the tip lifted off the body.
                int idx[3][2];
                for (int r = 0; r < 3; ++r) {
                    const double along = r/2.;
                    const double lift = (-.10 + .22*along*along)*size;
                    const double half = .30*size*(r == 1 ? 1. : r == 0 ? .7 : .75);
                    for (int e = 0; e < 2; ++e) {
                        const double sgn = e ? 1 : -1;
                        const Vec3 pt{at[0] + fl[0]*along*size + nv[0]*lift + side[0]*sgn*half,
                                      at[1] + fl[1]*along*size + nv[1]*lift + side[1]*sgn*half,
                                      at[2] + fl[2]*along*size + nv[2]*lift + side[2]*sgn*half};
                        idx[r][e] = copyVertex(from, pt, Vec2{e ? 1. : 0., along}, col);
                    }
                }
                if (cardMaterial < 0) cardMaterial = material("feather_cards", tex, .5, true, .7);
                for (int r = 0; r < 2; ++r) {
                    // Wound so the face normal is the skin's (side x flow = -normal, hence this order).
                    for (auto tri : {std::array<int, 3>{idx[r][0], idx[r + 1][1], idx[r][1]}, std::array<int, 3>{idx[r][0], idx[r + 1][0], idx[r + 1][1]}}) {
                        for (int x : tri) s.indices.push_back(x);
                        s.faceParts.push_back(s.faceParts[size_t(f)]);
                        pbr.faceMaterials.push_back(cardMaterial);
                    }
                }
                ++out.cards;
            }
        }
    }
    if (pbr.materials.size() == m0) return out;
    // LOD: every material up to m0 is the body; shells and cards come after.
    std::vector<int> body;
    for (size_t m = 0; m < m0; ++m) body.push_back(int(m));
    GlbLod half, bare;
    half.materials = body;
    for (size_t i = 0; i < shellMaterials.size(); ++i)
        if (i % 2 == 1) half.materials.push_back(shellMaterials[i]);
    if (cardMaterial >= 0) half.materials.push_back(cardMaterial);
    half.maxPixels = o.lod1Pixels;
    bare.materials = body;
    bare.maxPixels = o.lod2Pixels;
    out.lods = {half, bare};
    return out;
}

}  // namespace aiverse::genesis::morph
