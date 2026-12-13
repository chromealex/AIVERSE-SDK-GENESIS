#pragma once
#include "Core20Types.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <stdexcept>
#include <string_view>

namespace aiverse::genesis::core20::forcing {

// GPU-TWIN: exempt — bounded external input lookup, no bulk simulation or state update.
enum class Profile { pulse, flat, off };
struct Synthetic { I absorbed_J; };

namespace detail {
inline I scheduled(Profile profile, I index, I phase) {
    switch (profile) {
        case Profile::flat: return 40;
        case Profile::off: return 0;
        case Profile::pulse: return (index % 16 + phase) % 16 < 8 ? 80 : 0;
    }
    throw std::invalid_argument("C15 profile");
}
} // namespace detail

// Only this operation feeds the Core ledger. The owner supplies and debits the reserve.
[[nodiscard]] inline I light(const State& s) {
    if (s.index < 0 || s.index >= s.config.windows ||
        (s.config.step_s != 900 && s.config.step_s != 450) ||
        s.solar_J < 0 || s.solar_J > s.config.solar_J)
        throw std::invalid_argument("C15 opening");
    const auto profile = s.config.variant == "flat" ? Profile::flat : Profile::pulse;
    return std::min(s.solar_J, detail::scheduled(profile, s.index, 0));
}

// Diagnostic slice of one offer. Never settle a second payment at the half-window.
[[nodiscard]] inline I part(const State& s, I begin_s, I end_s) {
    if (begin_s < 0 || begin_s >= end_s || end_s > 900)
        throw std::invalid_argument("C15 subinterval");
    const I total = light(s);
    return total * end_s / 900 - total * begin_s / 900;
}

[[nodiscard]] inline Synthetic synthetic(Profile profile, I index, I step_s, I phase) {
    if (index < 0 || index >= 256 || phase < 0 || phase >= 16 ||
        (step_s != 450 && step_s != 900))
        throw std::invalid_argument("C15 M19 interval");
    return {detail::scheduled(profile, index, phase) * step_s / 900};
}

enum class Site { EQ, N60 };
inline constexpr std::string_view epoch = "JD2451544.5 TDB";
inline constexpr I day_s = 86400, end_s = 2 * day_s;
inline constexpr double area_m2 = 16.;
struct Dated {
    Site site;
    I begin_s, end_s;
    double incident_J, mean_W_m2;
    static constexpr auto epochId = epoch;
};
struct Shifted {
    Site site;
    I begin_s, end_s, phase_s;
    double shifted_incident_J;
};

namespace detail {
// NASA/JPL Horizons DE441, Earth (399) heliocentric ecliptic J2000, km.
// C15 230d9a8, ve11-forcing/de441.csv.gz, six-hour knots from JD2451544.5 TDB.
struct Position { double x, y, z; };
inline constexpr std::array<Position, 9> earth{{
        {-2.521092855899356E+07, 1.449279195838006E+08, -6.164165719002485E+02},
        {-2.585522721340033E+07, 1.448140211613381E+08, -6.144316620305181E+02},
        {-2.649903367743050E+07, 1.446972967925493E+08, -6.111494259536266E+02},
        {-2.714233489463980E+07, 1.445777482125917E+08, -6.065837300196290E+02},
        {-2.778511779921547E+07, 1.444553772423031E+08, -6.007514169216156E+02},
        {-2.842736931736291E+07, 1.443301857884217E+08, -5.936722367480397E+02},
        {-2.906907636865401E+07, 1.442021758438202E+08, -5.853687813654542E+02},
        {-2.971022586734805E+07, 1.440713494877597E+08, -5.758664220422506E+02},
        {-3.035080472369544E+07, 1.439377088861630E+08, -5.651932490244508E+02},
}};

inline double projection(Site site, I t) {
    constexpr double tilt = 0.40910517666747087, spin = 7.292106590880652e-05;
    const auto k = static_cast<std::size_t>(t / 21600);
    const auto a = earth.at(k), b = earth.at(std::min(k + 1, earth.size() - 1));
    const double u = (t % 21600) / 21600.;
    const double x = a.x + u*(b.x-a.x), y = a.y + u*(b.y-a.y), z = a.z + u*(b.z-a.z);
    const double r = std::hypot(x, y, z), m = r * 1000.;
    const double q = -3.828e26 / (4 * std::numbers::pi * m * m * r);
    const double angle = (t - 43200) * spin;
    const double local = q * (x * std::cos(angle) +
        (y * std::cos(tilt) - z * std::sin(tilt)) * std::sin(angle));
    if (site == Site::EQ) return local;
    const double pole = q * (y * std::sin(tilt) + z * std::cos(tilt));
    return local * 0.5 + pole * std::sqrt(0.75);
}

// Integrate only the positive part of each signed 300 s segment.
inline double integral(Site site, I begin, I end) {
    if ((site != Site::EQ && site != Site::N60) || begin < 0 || begin >= end || end > end_s)
        throw std::invalid_argument("C15 TDB interval");
    double sum = 0;
    I t = begin - begin % 300;
    double p = projection(site, t);
    for (; t < end; t += 300) {
        const double next = projection(site, t + 300);
        const I lo = std::max(begin, t), hi = std::min(end, t + 300);
        const double x = p + (lo - t) / 300. * (next - p);
        const double y = p + (hi - t) / 300. * (next - p);
        const double top = std::max(x, y);
        if (top > 0) {
            const double mean = std::min(x, y) >= 0 ? (x+y)/2 : top*top/(2*std::abs(y-x));
            sum += area_m2 * (hi-lo) * mean;
        }
        p = next;
    }
    return sum;
}
} // namespace detail

[[nodiscard]] inline Dated dated(Site site, std::string_view epochId, I begin, I end) {
    if (epochId != epoch) throw std::invalid_argument("C15 epoch");
    const double j = detail::integral(site, begin, end);
    return {site, begin, end, j, j / (area_m2 * (end-begin))};
}

// Numerical phase control only. Split both the model day and the source wrap.
[[nodiscard]] inline Shifted shifted(Site site, I begin, I end, I phase_s) {
    if (phase_s < 0 || phase_s >= day_s || begin < 0 || begin >= end || end > end_s)
        throw std::invalid_argument("C15 phase interval");
    double sum = 0;
    for (I a = begin; a < end;) {
        const I day = a - a % day_s;
        const I src = day + (a - day + phase_s) % day_s;
        const I dt = std::min({end-a, day+day_s-a, day+day_s-src});
        sum += detail::integral(site, src, src+dt);
        a += dt;
    }
    return {site, begin, end, phase_s, sum};
}
} // namespace aiverse::genesis::core20::forcing
