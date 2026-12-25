#pragma once
// Morphospace runtime: shared math and canonical JSON helpers.
// Arithmetic mirrors the Python reference (morphospace/*.py) operation by
// operation so that plans match bit for bit. Build with -ffp-contract=off.
#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <exception>
#include <thread>
#include <stdexcept>
#include <string>
#include <vector>

namespace aiverse::genesis::morph {

using Vec3 = std::array<double, 3>;
using Vec2 = std::array<double, 2>;
constexpr double PI = 3.141592653589793;
constexpr double TAU = 6.283185307179586;

// Worker threads for mesher probes (MORPH_THREADS overrides; 1 = serial).
// Work is split by index and every result is written to its own slot, so the
// output does not depend on the number of threads.
inline int morphThreads() {
    static const int n = [] {
        if (const char* e = std::getenv("MORPH_THREADS")) return std::max(1, std::atoi(e));
        unsigned h = std::thread::hardware_concurrency();
        return h ? (int)h : 1;
    }();
    return n;
}
template <class F>
void parallelFor(size_t n, F&& f, size_t grain = 64) {
    size_t threads = std::min<size_t>((size_t)morphThreads(), (n + grain - 1)/grain);
    if (threads <= 1) {
        for (size_t i = 0; i < n; ++i) f(i);
        return;
    }
    std::atomic<size_t> next{0};
    std::exception_ptr error;
    std::atomic<bool> failed{false};
    auto work = [&] {
        try {
            for (;;) {
                size_t a = next.fetch_add(grain);
                if (a >= n || failed) return;
                size_t b = std::min(n, a + grain);
                for (size_t i = a; i < b; ++i) f(i);
            }
        } catch (...) {
            if (!failed.exchange(true)) error = std::current_exception();
        }
    };
    std::vector<std::thread> pool;
    for (size_t t = 1; t < threads; ++t) pool.emplace_back(work);
    work();
    for (auto& t : pool) t.join();
    if (error) std::rethrow_exception(error);
}

// Stage timing on stderr when MORPH_TIME is set (seconds since the first call).
inline void morphTime(const char* stage, long count = -1) {
    static const bool on = std::getenv("MORPH_TIME") != nullptr;
    if (!on) return;
    static const auto t0 = std::chrono::steady_clock::now();
    double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    if (count >= 0) std::fprintf(stderr, "  [%7.2f s] %s %ld\n", s, stage, count);
    else std::fprintf(stderr, "  [%7.2f s] %s\n", s, stage);
}

[[noreturn]] inline void fail(const std::string& message) { throw std::invalid_argument(message); }
inline void require(bool ok, const char* message) {
    if (!ok) fail(message);
}

inline Vec3 add(const Vec3& a, const Vec3& b, double k = 1.) { return {a[0]+k*b[0], a[1]+k*b[1], a[2]+k*b[2]}; }
inline Vec3 sub(const Vec3& a, const Vec3& b) { return {a[0]-b[0], a[1]-b[1], a[2]-b[2]}; }
inline Vec3 scale(const Vec3& a, double k) { return {a[0]*k, a[1]*k, a[2]*k}; }
inline double dot(const Vec3& a, const Vec3& b) { return a[0]*b[0]+a[1]*b[1]+a[2]*b[2]; }
inline Vec3 cross(const Vec3& a, const Vec3& b) {
    return {a[1]*b[2]-a[2]*b[1], a[2]*b[0]-a[0]*b[2], a[0]*b[1]-a[1]*b[0]};
}
inline double norm(const Vec3& a) { return std::sqrt(dot(a, a)); }
inline Vec3 unit(const Vec3& a) {
    double d = norm(a);
    require(d > 0 && std::isfinite(d), "undefined axis");
    return {a[0]/d, a[1]/d, a[2]/d};
}

// Python >= 3.12 sum() of floats: Neumaier compensated summation.
struct PySum {
    double s = 0., c = 0.;
    void add(double x) {
        double t = s + x;
        if (std::fabs(s) >= std::fabs(x)) c += (s - t) + x;
        else c += (x - t) + s;
        s = t;
    }
    double value() const { return c != 0. && std::isfinite(c) ? s + c : s; }
};

// Python float.__repr__.
inline std::string pyFloat(double x) {
    if (std::isnan(x) || std::isinf(x)) fail("nonfinite float");
    if (x == 0.) return std::signbit(x) ? "-0.0" : "0.0";
    char buf[64];
    auto res = std::to_chars(buf, buf + sizeof buf, x, std::chars_format::scientific);
    std::string text(buf, res.ptr);
    bool negative = text[0] == '-';
    if (negative) text.erase(0, 1);
    auto e = text.find('e');
    int exponent = std::stoi(text.substr(e + 1));
    std::string digits;
    for (char c : text.substr(0, e))
        if (c != '.') digits += c;
    int decpt = exponent + 1;
    std::string out;
    if (decpt <= -4 || decpt > 16) {
        out = digits.substr(0, 1);
        if (digits.size() > 1) out += "." + digits.substr(1);
        char exp[16];
        std::snprintf(exp, sizeof exp, "e%+03d", exponent);
        out += exp;
    } else if (decpt <= 0) {
        out = "0." + std::string(-decpt, '0') + digits;
    } else if ((int)digits.size() <= decpt) {
        out = digits + std::string(decpt - digits.size(), '0') + ".0";
    } else {
        out = digits.substr(0, decpt) + "." + digits.substr(decpt);
    }
    return negative ? "-" + out : out;
}

inline std::string hex(const std::array<std::uint8_t, 32>& digest) {
    static constexpr char digits[] = "0123456789abcdef";
    std::string out;
    for (auto b : digest) {
        out += digits[b >> 4];
        out += digits[b & 15];
    }
    return out;
}

} // namespace aiverse::genesis::morph
