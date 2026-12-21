#pragma once
// When open fire burns and when a charcoal fire smelts metal: one rule for the
// whole SDK (ExoplanetMinds.h ladder, Sapience.h fire keepers, Culture.h
// pottery and metal).
//
// Flammability follows the oxygen share of the air, not its partial pressure:
// above ~41 kPa total pressure the thresholds depend on the O2 concentration
// with little relation to total pressure; below it they start to depend on
// pressure too (Harper et al. 2016, NASA White Sands tests, 2.8-119 kPa). The
// share itself comes from burn experiments and the charcoal record: no
// self-sustaining burning below 16 % O2, fire greatly suppressed below 18.5 %
// (Belcher et al. 2010); open-air fire and the charcoal fires of metallurgy
// from about 18 % (Balbi & Frank 2024). So a thick air with little oxygen does
// not burn however much O2 it holds per square metre, and a thin air burns if
// its share is high enough, down to the lowest pressure tested (2.8 kPa).
//
// Integer permille, so every numeric mode and platform agrees.
#include <cstdint>

namespace aiverse::genesis::fire {
using I=std::int64_t;

inline constexpr I burnPermille=160;     // O2 share of the air: smouldering and flames go out below
inline constexpr I surePermille=180;     // fire lights readily and spreads
inline constexpr I metalPermille=180;    // a charcoal fire reaches copper's 1083 C
inline constexpr I floorPa=2800;         // lowest total pressure tested; below it nothing is known to burn
inline constexpr I measuredPa=41000;     // above it the share alone decides; below it pressure matters too

enum class Level { none, hard, sure };

// How open fire burns in an air with this O2 share (permille of the molecules) and total pressure.
inline Level burns(I oxygenPermille,I pressurePa) {
    if (pressurePa<floorPa || oxygenPermille<burnPermille) return Level::none;
    return oxygenPermille>=surePermille ? Level::sure : Level::hard;
}
inline bool lights(I oxygenPermille,I pressurePa) { return burns(oxygenPermille,pressurePa)!=Level::none; }
// A charcoal fire hot enough to smelt copper and iron.
inline bool smelts(I oxygenPermille,I pressurePa) { return lights(oxygenPermille,pressurePa) && oxygenPermille>=metalPermille; }

inline constexpr const char* harper16="Harper, Juarez, Perez, Hirsch & Beeson 2016, ASTM STP 1596, 413 (doi:10.1520/STP159620150081): flammability follows O2 concentration, not partial pressure, above 41 kPa";
inline constexpr const char* belcher10="Belcher et al. 2010, PNAS 107, 22448: no burning below 16 % O2, fire greatly suppressed below 18.5 %";
} // namespace aiverse::genesis::fire
