#pragma once
// Morphospace tile maps (port of morphospace/textures.py): 64x64 RGB8 PNGs per
// cover and seed, integer arithmetic only, SHAKE256 grain, stored deflate.
#include "MorphTraits.h"
#include <map>
#include <string_view>

namespace aiverse::genesis::morph {

namespace tex {

// FIPS 202 SHAKE256.
inline std::vector<std::uint8_t> shake256(std::string_view input, size_t outLen) {
    static const std::uint64_t RC[24] = {
        0x0000000000000001ULL, 0x0000000000008082ULL, 0x800000000000808AULL, 0x8000000080008000ULL,
        0x000000000000808BULL, 0x0000000080000001ULL, 0x8000000080008081ULL, 0x8000000000008009ULL,
        0x000000000000008AULL, 0x0000000000000088ULL, 0x0000000080008009ULL, 0x000000008000000AULL,
        0x000000008000808BULL, 0x800000000000008BULL, 0x8000000000008089ULL, 0x8000000000008003ULL,
        0x8000000000008002ULL, 0x8000000000000080ULL, 0x000000000000800AULL, 0x800000008000000AULL,
        0x8000000080008081ULL, 0x8000000000008080ULL, 0x0000000080000001ULL, 0x8000000080008008ULL};
    static const int ROT[25] = {0, 1, 62, 28, 27, 36, 44, 6, 55, 20, 3, 10, 43, 25, 39, 41, 45, 15, 21, 8, 18, 2, 61, 56, 14};
    std::uint64_t s[25] = {};
    auto rotl = [](std::uint64_t x, int n) { return n ? (x << n) | (x >> (64 - n)) : x; };
    auto permute = [&] {
        for (int round = 0; round < 24; ++round) {
            std::uint64_t c[5], d[5], b[25];
            for (int x = 0; x < 5; ++x) c[x] = s[x] ^ s[x+5] ^ s[x+10] ^ s[x+15] ^ s[x+20];
            for (int x = 0; x < 5; ++x) d[x] = c[(x+4) % 5] ^ rotl(c[(x+1) % 5], 1);
            for (int i = 0; i < 25; ++i) s[i] ^= d[i % 5];
            for (int x = 0; x < 5; ++x)
                for (int y = 0; y < 5; ++y) b[y + 5*((2*x + 3*y) % 5)] = rotl(s[x + 5*y], ROT[x + 5*y]);
            for (int x = 0; x < 5; ++x)
                for (int y = 0; y < 5; ++y) s[x + 5*y] = b[x + 5*y] ^ (~b[(x+1) % 5 + 5*y] & b[(x+2) % 5 + 5*y]);
            s[0] ^= RC[round];
        }
    };
    const size_t rate = 136;
    std::vector<std::uint8_t> block(input.begin(), input.end());
    block.push_back(0x1F);
    while (block.size() % rate) block.push_back(0);
    block.back() |= 0x80;
    for (size_t off = 0; off < block.size(); off += rate) {
        for (size_t i = 0; i < rate; ++i) s[i/8] ^= (std::uint64_t)block[off + i] << (8*(i % 8));
        permute();
    }
    std::vector<std::uint8_t> out;
    while (true) {
        for (size_t i = 0; i < rate && out.size() < outLen; ++i) out.push_back((std::uint8_t)(s[i/8] >> (8*(i % 8))));
        if (out.size() == outLen) return out;
        permute();
    }
}

inline std::uint32_t crc32(const std::uint8_t* p, size_t n, std::uint32_t crc = 0) {
    crc = ~crc;
    for (size_t i = 0; i < n; ++i) {
        crc ^= p[i];
        for (int k = 0; k < 8; ++k) crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1)));
    }
    return ~crc;
}
inline std::uint32_t adler32(const std::vector<std::uint8_t>& d) {
    std::uint32_t a = 1, b = 0;
    for (auto x : d) {
        a = (a + x) % 65521;
        b = (b + a) % 65521;
    }
    return (b << 16) | a;
}

inline long long pdiv(long long a, long long b) {
    long long q = a/b;
    return (a % b != 0 && ((a < 0) != (b < 0))) ? q - 1 : q;
}
inline long long pmod(long long a, long long b) { return a - pdiv(a, b)*b; }

inline long long wave(long long x, long long period) {
    long long v = 2*pmod(x, period) - period;
    return pdiv((v < 0 ? -v : v)*32, period);
}

inline long long pattern(const std::string& cover, long long x, long long y, long long grain) {
    using std::max;
    auto ab = [](long long v) { return v < 0 ? -v : v; };
    if (cover == "bark") {
        long long ridge = x + pdiv(wave(y, 32), 9) + pdiv(wave(y + x*2, 64), 12);
        return wave(ridge, 8) + pdiv(wave(x*2 + pdiv(y, 4), 16), 3) + grain;
    }
    if (cover == "leaf") {
        long long d = ab(x - 32);
        long long vein = max(0LL, 3 - d)*9 + max(0LL, wave(y + pdiv(d, 2), 8) - 22);
        return vein + pdiv(32 - d, 3) + pdiv(grain, 3);
    }
    if (cover == "scales") {
        auto rim = [&](long long shift) {
            long long u = pmod(x + shift, 16) - 8;
            return pmod(y + shift - pdiv(u*u, 9), 16);
        };
        return max(rim(0), rim(8))*3 + pdiv(grain, 2);
    }
    if (cover == "fur")
        return pdiv(wave(x + pdiv(y, 4) + pdiv(wave(y, 32), 12), 4), 2) + pdiv(wave(3*x + y, 16), 3) + grain;
    if (cover == "feathers") {
        long long d = ab(pmod(x, 32) - 16);
        return max(0LL, 2 - d)*13 + pdiv(wave(y + d, 8), 2) + pdiv(grain, 2);
    }
    if (cover == "cloth") {
        long long warp = wave(x, 8), weft = wave(y, 8);
        return pdiv(pmod(pdiv(x, 4) + pdiv(y, 4), 2) ? (warp*2 + weft) : (weft*2 + warp), 3) + pdiv(grain, 3);
    }
    if (cover == "ribs") return wave(x, 16) + pdiv(grain, 4);
    if (cover == "chitin") {
        long long u = ab(pmod(x + 8*pdiv(y, 16), 16) - 8);
        long long v = ab(pmod(y, 16) - 8);
        return max(0LL, 24 - max(3*u, u + 3*v)) + pdiv(grain, 3);
    }
    if (cover == "shell") return pdiv(wave(y + pdiv(wave(x, 32), 4), 16), 2) + pdiv(wave(y, 4), 6) + pdiv(grain, 4);
    if (cover == "skin") return grain + pdiv(wave(2*x + y, 16), 6) + pdiv(wave(x - 2*y, 16), 6);
    if (cover == "mucous") return pdiv(wave(x + pdiv(wave(y, 64), 2), 32), 3) + pdiv(wave(x + y, 64), 4) + pdiv(grain, 6);
    if (cover == "smooth") return pdiv(wave(x + y, 32), 8) + pdiv(grain, 5);
    fail("unimplemented cover");
}

inline long long isqrt(long long n) {
    long long r = (long long)std::sqrt((double)n);
    while (r*r > n) --r;
    while ((r+1)*(r+1) <= n) ++r;
    return r;
}

inline std::array<std::uint8_t, 3> normal(long long dx, long long dy) {
    const long long z = 64;
    long long length = isqrt((dx*dx + dy*dy + z*z) << 32);
    std::array<std::uint8_t, 3> out;
    long long v[3] = {dx, dy, z};
    for (int k = 0; k < 3; ++k) out[k] = (std::uint8_t)pdiv((length + v[k]*65536)*255 + length, 2*length);
    return out;
}

// textures._SRGB: sRGB code of linear v/255 for v = 128..255 (exact half-code thresholds).
inline constexpr std::uint8_t SRGB[128] = {
    188, 189, 189, 190, 190, 191, 192, 192, 193, 194, 194, 195, 196, 196, 197, 197, 198, 199, 199, 200, 200, 201,
    202, 202, 203, 203, 204, 205, 205, 206, 206, 207, 208, 208, 209, 209, 210, 210, 211, 212, 212, 213, 213, 214,
    214, 215, 215, 216, 216, 217, 218, 218, 219, 219, 220, 220, 221, 221, 222, 222, 223, 223, 224, 224, 225, 226,
    226, 227, 227, 228, 228, 229, 229, 230, 230, 231, 231, 232, 232, 233, 233, 234, 234, 235, 235, 236, 236, 237,
    237, 238, 238, 238, 239, 239, 240, 240, 241, 241, 242, 242, 243, 243, 244, 244, 245, 245, 246, 246, 246, 247,
    247, 248, 248, 249, 249, 250, 250, 251, 251, 251, 252, 252, 253, 253, 254, 254, 255, 255};

constexpr int SIZE = 64;

inline void be32(std::string& out, std::uint32_t v) {
    for (int k = 3; k >= 0; --k) out.push_back((char)(v >> (8*k)));
}
inline void chunk(std::string& out, const char* tag, const std::string& data) {
    be32(out, (std::uint32_t)data.size());
    std::string body = std::string(tag, 4) + data;
    out += body;
    be32(out, crc32((const std::uint8_t*)body.data(), body.size()));
}

inline std::string png(const std::vector<std::uint8_t>& pixels) {
    const size_t stride = 3*SIZE;
    std::vector<std::uint8_t> scan;
    for (size_t i = 0; i < pixels.size(); i += stride) {
        scan.push_back(0);
        scan.insert(scan.end(), pixels.begin() + i, pixels.begin() + i + stride);
    }
    std::uint16_t n = (std::uint16_t)scan.size();
    std::string stream = "\x78\x01\x01";
    stream.push_back((char)(n & 255));
    stream.push_back((char)(n >> 8));
    stream.push_back((char)((n ^ 65535) & 255));
    stream.push_back((char)((n ^ 65535) >> 8));
    stream.append(scan.begin(), scan.end());
    be32(stream, adler32(scan));
    std::string header;
    be32(header, SIZE);
    be32(header, SIZE);
    header += std::string("\x08\x02\x00\x00\x00", 5);
    std::string out = "\x89PNG\r\n\x1a\n";
    chunk(out, "IHDR", header);
    chunk(out, "IDAT", stream);
    chunk(out, "IEND", "");
    return out;
}

}  // namespace tex

struct TileMaps {
    std::string baseColor, metallicRoughness, normal;  // PNG bytes
};

// textures.build(cover, seed).
inline TileMaps tileMaps(const std::string& cover, std::uint32_t seed) {
    using namespace tex;
    require(std::find(COVERS.begin(), COVERS.end(), cover) != COVERS.end(), "unknown cover");
    std::string input = std::string("ms10q/1\0", 8) + cover;
    for (int k = 3; k >= 0; --k) input.push_back((char)(seed >> (8*k)));
    auto stream = shake256(input, SIZE*SIZE + 2);
    long long x0 = stream[0], y0 = stream[1];
    std::vector<std::array<long long, SIZE>> h(SIZE);
    for (int y = 0; y < SIZE; ++y)
        for (int x = 0; x < SIZE; ++x)
            h[y][x] = pattern(cover, (x + x0) & (SIZE-1), (y + y0) & (SIZE-1), stream[2 + y*SIZE + x] >> 4);
    std::vector<std::uint8_t> color, mr, nm;
    for (int y = 0; y < SIZE; ++y)
        for (int x = 0; x < SIZE; ++x) {
            long long height = h[y][x];
            long long linear = 136 + height*2;
            require(linear >= 128 && linear <= 255 && height <= 254, "tile height");
            std::uint8_t c = SRGB[linear - 128];
            color.insert(color.end(), {c, c, c});
            mr.insert(mr.end(), {255, (std::uint8_t)(254 - height), 0});
            auto n = normal(h[y][(x + SIZE - 1) % SIZE] - h[y][(x + 1) & (SIZE-1)],
                            h[(y + SIZE - 1) % SIZE][x] - h[(y + 1) & (SIZE-1)][x]);
            nm.insert(nm.end(), n.begin(), n.end());
        }
    return {png(color), png(mr), png(nm)};
}

}  // namespace aiverse::genesis::morph
