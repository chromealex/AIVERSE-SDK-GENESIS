// GPU-TWIN: exempt — optional offline reference calculation, no simulation state.
#include "Orbit.h"
#include "Radiation.h"
#include <cmath>
#include <iomanip>
#include <iostream>
#include <locale>
#include <sstream>
#include <string_view>

namespace {
constexpr double masses[] = {1e6, 1e8, 1.63e8, 1e9};
constexpr double deficits[] = {1., .1, .002, 1e-6, 1.64e-10, 4.5e-11, 1.75e-11, 1e-12, 1.3e-14};

// The same dimensionless geometry gives the same sky at every mass.
void sample(std::ostream& out, double d, double r, const char* kind) {
    const bool defined = r >= kerr::orbit::isco(d);
    kerr::radiation::Result sky{};
    if (defined) sky = kerr::radiation::evaluate(d, r);
    for (double mass : masses) {
        const auto o = kerr::orbit::evaluate(mass, d, r);
        out << d << ',' << r << ',' << kind << ',' << mass << ',' << o.horizon << ',' << o.isco
            << ',' << o.rocheRadius << ',' << o.surfaceGravity << ',' << o.stable << ',' << o.tideSafe;
        if (!defined) {
            out << ",,,,,,,,,,,,,,\n";
            continue;
        }
        out << ',' << o.dilation << ',' << o.orbitalPeriodS << ',' << o.tidalAcceleration
            << ',' << o.dilation / (365.25 * 24.) << ',' << 1e9 / o.dilation
            << ',' << sky.fluxWm2 << ',' << 4 * sky.fluxWm2
            << ',' << sky.temperatureK << ',' << sky.temperatureK * std::pow(.7, .25)
            << ',' << sky.uvWm2 << ',' << sky.parPhotonsM2S << ',' << sky.hotK
            << ',' << sky.visibleFraction << ',' << sky.shortWm2 << '\n';
    }
}

void scan(std::ostream& out) {
    out << "spin_deficit,r,kind,mass_solar,horizon,isco,roche_radius,gravity_m_s2,stable,tide_safe,"
           "dt_dtau,period_far_s,tides_m_s2,far_years_per_local_hour,local_years_per_far_gyr,"
           "mean_w_m2,incident_w_m2,black_k,albedo30_k,uv_w_m2,par_photons_m2_s,hot_k,sky_fraction,short_w_m2\n";
    for (double d : deficits) {
        for (int i = 0; i <= 96; ++i) sample(out, d, 1. + 9. * std::pow(10., -i / 16.), "log");
        for (int j = 40; j <= 95; ++j) sample(out, d, 1. + j * 1e-5, "near");
        sample(out, d, kerr::orbit::isco(d), "isco");
        sample(out, d, 1.0000379, "inner");
        sample(out, d, 5., "ship");
    }
}
} // namespace

int main(int argc, char** argv) {
    const std::string_view mode = argc == 2 ? argv[1] : "";
    try {
        if (mode == "--verify") {
            kerr::orbit::verify();
            kerr::radiation::verify();
        } else if (mode == "--scan") {
            std::ostringstream data;
            data.imbue(std::locale::classic());
            data << std::setprecision(17);
            scan(data);
            std::cout << data.str();
        } else {
            std::cerr << "usage: genesis_kerr[01] --verify | --scan\n";
            return 2;
        }
        return !std::cout;
    } catch (const std::exception& e) {
        std::cerr << "Kerr calculation failed: " << e.what() << '\n';
        return 1;
    }
}
