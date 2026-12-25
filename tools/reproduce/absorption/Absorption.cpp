// GPU-TWIN: exempt — optional offline reference calculation.
#include "Atmosphere.h"
#include "Spectrum.h"
#include "Water.h"
#include <array>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <locale>
#include <numbers>
#include <sstream>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace {
using namespace absorption;
struct Column {
    const char* name;
    double oxygen, ozoneDU;
};
constexpr Column columns[] = {
    {"bare", 0, 0}, {"ozone30", 0, 30}, {"ozone300", 0, 300},
    {"oxygen", 4.5e28, 0}, {"mixed", 4.5e28, 300}
};
constexpr double depths[] = {0, .1, 1, 10, 100};
constexpr const char* bands[] = {"short", "uvc", "uvb", "uva", "par", "long"};
constexpr double boundaries[] = {100, 280, 315, 400, 700};
constexpr double dobson = 2.687e20;

void check(bool valid, const char* why) {
    if (!valid) throw std::runtime_error(why);
}

// Global mean of parallel illumination on a sphere: projected fraction
// 2 mu dmu. For uniform columns this weighting applies to each incoming ray.
struct Direction { double mu, weight; };
std::vector<Direction> directions(int n) {
    std::vector<Direction> result;
    for (int i = 0; i < n; ++i) {
        double x = std::cos(std::numbers::pi * (i + .75) / (n + .5));
        for (int iteration = 0; ; ++iteration) {
            check(iteration < 30, "angular quadrature failed");
            double p = 1, previous = 0;
            for (int j = 1; j <= n; ++j) {
                const double next = ((2*j - 1)*x*p - (j - 1)*previous) / j;
                previous = p;
                p = next;
            }
            const double derivative = n*(previous - x*p) / (1 - x*x);
            if (std::abs(p / derivative) < 1e-15) {
                result.push_back({.5*(1+x), (1+x) / ((1-x*x)*derivative*derivative)});
                break;
            }
            x -= p / derivative;
        }
    }
    return result;
}

struct Budget {
    double incoming{}, gas{}, unresolvedAir{}, reflected{}, liquid{}, unresolvedWater{}, passed{};
    double surface{}, surfaceUpper{}, passedUpper{};

    void add(double in, const atmosphere::Result& air, const water::Result& w) {
        incoming += in;
        const double afterGas = in * air.transmittance;
        gas += in - afterGas;
        surfaceUpper += afterGas;
        const double entering = afterGas * (1 - w.reflectance);
        passedUpper += entering * (w.supported ? w.transmittance : 1.);
        if (!air.supported) {
            // With incomplete opacity only known absorption is a lower bound.
            unresolvedAir += afterGas;
            return;
        }
        surface += afterGas;
        reflected += afterGas * w.reflectance;
        if (!w.supported) {
            unresolvedWater += entering;
            return;
        }
        const double through = entering * w.transmittance;
        liquid += entering - through;
        passed += through;
    }

    void write(std::ostream& out) const {
        for (double q : {incoming, gas, unresolvedAir, reflected, liquid, unresolvedWater, passed, surface, surfaceUpper, passedUpper})
            out << ',' << q;
    }
};
struct Totals { Budget power, photons; };

void sample(std::ostream& out, const char* source, const std::vector<spectrum::Band>& spectrum,
            double step, int order) {
    const auto angles = directions(order);
    Totals sums[std::size(columns)][std::size(depths)][std::size(bands)]{};
    double previous = 0;
    for (const auto& bin : spectrum) {
        check(bin.loNm == previous && bin.hiNm > previous && bin.fluxWm2 >= 0
              && bin.photonsM2S >= 0, "spectral gap or invalid bin");
        previous = bin.hiNm;
        size_t b = 0;
        while (b < std::size(boundaries) && bin.loNm >= boundaries[b]) ++b;
        check(b == std::size(boundaries) || bin.hiNm <= boundaries[b], "bin crosses a boundary");
        if (b == 0 || b == 5) {
            for (auto& column : sums) for (auto& depth : column) {
                depth[b].power.incoming += bin.fluxWm2;
                depth[b].power.unresolvedAir += bin.fluxWm2;
                depth[b].power.surfaceUpper += bin.fluxWm2;
                depth[b].power.passedUpper += bin.fluxWm2;
            }
            continue;
        }
        const double nm = .5 * (bin.loNm + bin.hiNm);
        for (const auto [mu, weight] : angles) {
            std::array<water::Result, std::size(depths)> layers;
            for (size_t z = 0; z < layers.size(); ++z)
                layers[z] = water::evaluate(nm, depths[z], mu);
            for (size_t c = 0; c < std::size(columns); ++c) {
                const auto& col = columns[c];
                const auto air = atmosphere::evaluate(nm, col.oxygen, col.ozoneDU * dobson, mu);
                for (size_t z = 0; z < layers.size(); ++z) {
                    auto& s = sums[c][z][b];
                    s.power.add(weight * bin.fluxWm2, air, layers[z]);
                    if (b == 4) s.photons.add(weight * bin.photonsM2S, air, layers[z]);
                }
            }
        }
    }
    check(std::isinf(previous), "missing spectral tail");
    for (size_t c = 0; c < std::size(columns); ++c)
        for (size_t z = 0; z < std::size(depths); ++z)
            for (size_t b = 0; b < std::size(bands); ++b) {
                out << source << ',' << columns[c].name << ',' << columns[c].oxygen << ','
                    << columns[c].ozoneDU << ',' << depths[z] << ',' << bands[b] << ',' << step << ',' << order;
                sums[c][z][b].power.write(out);
                if (b == 4) sums[c][z][b].photons.write(out);
                else out << ",,,,,,,,,,";
                out << '\n';
            }
}

void scan(std::ostream& out) {
    out << "source,column,oxygen_m2,ozone_du,depth_m,band,step_nm,angles";
    for (const char* unit : {"w_m2", "photons_m2_s"})
        for (const char* part : {"incoming", "gas", "unresolved_air", "reflected",
                                 "water", "unresolved_water", "passed",
                                 "surface", "surface_upper", "passed_upper"})
            out << ',' << part << '_' << unit;
    out << '\n';
    for (double step : {1., .5, .25}) {
        const auto sun = spectrum::solar(step);
        const auto near = spectrum::evaluate(1.3e-14, 1.00057, step);
        const auto miller = spectrum::evaluate(1.3e-14, 1.0000379, step);
        for (int order : {16, 32}) {
            if (step != .25 && order == 16) continue;
            sample(out, "solar", sun, step, order);
            sample(out, "near", near, step, order);
            sample(out, "miller", miller, step, order);
        }
    }
}

void verify() {
    atmosphere::verify();
    water::verify();
    spectrum::verify();
    for (int n : {16, 32}) {
        double norm = 0, moment = 0, beam = 0;
        for (const auto [mu, weight] : directions(n)) {
            norm += weight;
            moment += weight * mu;
            beam += weight * std::exp(-1/mu);
        }
        // Integral of exp(-1/mu) over the illuminated disk is 2 E_3(1).
        check(std::abs(norm - 1) < 1e-12 && std::abs(moment - 2./3) < 1e-12
              && std::abs(beam - .21938393439552027) < 1e-7, "projected atmosphere weighting");
    }
}
} // namespace

int main(int argc, char** argv) {
    const std::string_view mode = argc == 2 ? argv[1] : "";
    try {
        if (mode == "--verify") verify();
        else if (mode == "--scan") {
            std::ostringstream data;
            data.imbue(std::locale::classic());
            data << std::setprecision(17);
            scan(data);
            std::cout << data.str();
        } else {
            std::cerr << "usage: genesis_absorption[01] --verify | --scan\n";
            return 2;
        }
        return !std::cout;
    } catch (const std::exception& e) {
        std::cerr << "Absorption calculation failed: " << e.what() << '\n';
        return 1;
    }
}
