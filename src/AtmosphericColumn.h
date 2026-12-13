#pragma once
#include "Radiation.h"

namespace aiverse::genesis {

// All amounts refer to the SAME footprint, in gaseous form. Other dry
// includes N2O and all dry constituents except CO2. Only water is excluded
// from dry mole fractions. modernEarth is a caller attestation, never inferred.
struct ColumnInputs {
    double areaM2{}, gravityMS2{}, co2Mmol{}, otherDryMmol{}, otherDryMolarG{};
    double waterMmol{}, referencePpm{}, meanN2OPpb{};
    bool modernEarth{};
};

struct AtmosphericColumn {
    double massKg{}, pressurePa{}, dryPressurePa{}, co2Pa{}, waterPa{}, otherDryPa{}, co2Ppm{};
    std::optional<double> forcingWm2;
    const char* status="profile_unspecified";
};

// GPU-TWIN: exempt — algebraic diagnostic of one user-supplied gas column.
// Constant g and composition, hydrostatic support, negligible top pressure.
// No simulation state, gas exchange, atmospheric lapse rate or heat update.
inline AtmosphericColumn atmosphericColumn(const ColumnInputs& x) {
    auto nonnegative=[](double n) { return std::isfinite(n) && n>=0; };
    if (!nonnegative(x.areaM2) || !x.areaM2 ||
        !nonnegative(x.gravityMS2) || !x.gravityMS2 ||
        !nonnegative(x.co2Mmol) || !nonnegative(x.otherDryMmol) ||
        !nonnegative(x.waterMmol) || !nonnegative(x.otherDryMolarG) ||
        (x.otherDryMmol>0 && !x.otherDryMolarG) ||
        !nonnegative(x.referencePpm) || !nonnegative(x.meanN2OPpb))
        throw std::invalid_argument("Invalid atmospheric column inputs");
    const double dry=x.co2Mmol+x.otherDryMmol;
    const double total=dry+x.waterMmol;
    if (!dry || !std::isfinite(total))
        throw std::invalid_argument("Expected a finite column with dry gas");

    AtmosphericColumn r;
    // mmol times g/mol gives mg. Hydrostatic weight fixes total pressure.
    // Dalton's law uses mole fractions, not mass fractions.
    r.massKg=1e-6*(44.0095*x.co2Mmol+x.otherDryMolarG*x.otherDryMmol+18.0153*x.waterMmol);
    r.pressurePa=r.massKg*x.gravityMS2/x.areaM2;
    r.dryPressurePa=r.pressurePa*(dry/total);
    if (!std::isfinite(r.massKg) || !std::isfinite(r.pressurePa) || !(r.dryPressurePa>0))
        throw std::invalid_argument("Atmospheric column outside numerical range");
    r.waterPa=r.pressurePa*(x.waterMmol/total);
    r.co2Pa=r.dryPressurePa*(x.co2Mmol/dry);
    r.otherDryPa=r.dryPressurePa*(x.otherDryMmol/dry);
    r.co2Ppm=x.otherDryMmol>0 ? forcing::co2Ppm(x.co2Mmol,x.otherDryMmol) : 1e6;
    if (!x.modernEarth) return r;

    // Let the owner's domain check exclude both concentrations and N2O.
    // A valid mass budget remains available even when no RF can be estimated.
    try {
        r.forcingWm2=forcing::earthCO2Wm2(x.referencePpm,r.co2Ppm,x.meanN2OPpb);
        r.status="ok";
    } catch (const std::invalid_argument&) {
        r.status="outside_fit";
    }
    return r;
}
} // namespace aiverse::genesis
