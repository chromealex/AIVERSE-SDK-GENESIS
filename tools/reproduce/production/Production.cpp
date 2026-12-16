// GPU-TWIN: exempt — optional offline reference calculation.
#include "Animals.h"
#include "Plants.h"
#include <cmath>
#include <iomanip>
#include <iostream>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>

namespace {
constexpr const char* sources[] = {"solar", "near", "miller"};
constexpr const char* columns[] = {"bare", "ozone30", "ozone300", "oxygen", "mixed"};
constexpr double depths[] = {0, .1, 1, 10, 100};

void sample(std::ostream& out, const char* source, const char* column, double depth,
            const char* endpoint, double photons) {
    for (double nutrient : {1., .25}) for (double light : {1., .5}) {
        const auto p = production::plants::evaluate(photons, nutrient, light);
        for (double mass : {10., 100.}) for (double sink : {0., .37}) {
            const auto a = production::animals::evaluate(p.availableGCm2Day, p.sustainableGCm2,
                                                         p.oxygenGO2m2Day, mass, sink);
            out << source << ',' << column << ',' << depth << ',' << endpoint << ',' << nutrient
                << ',' << light << ',' << mass << ',' << a.backgroundGO2m2Day << ',' << photons
                << ',' << p.photonLimitGCm2Day << ',' << p.biomassGCm2 << ',' << p.grossGCm2Day
                << ',' << p.respirationGCm2Day << ',' << p.netGCm2Day << ',' << p.oxygenGO2m2Day
                << ',' << p.reserveGCm2Day << ',' << p.sustainableGCm2 << ',' << p.availableGCm2Day
                << ',' << a.foodGCm2 << ',' << a.rationGCday << ',' << a.respirationGO2day
                << ',' << a.foodLimitM2 << ',' << a.oxygenLimitM2 << ',' << a.densityM2
                << ',' << a.consumedGCm2Day << ',' << a.oxygenUsedGO2m2Day << ',' << a.balanceGO2m2Day
                << ',' << a.endGO2m2 << ',' << a.deficitGO2m2 << ',' << a.ventedGO2m2 << '\n';
        }
    }
}

// report.py verifies the S6 archive and extracts one bounded PAR interval
// per independent patch. Buffer the scan so a malformed final row emits no data.
void scan(std::istream& in, std::ostream& out) {
    out << "source,column,depth_m,endpoint,nutrient_scale,light_fraction,mass_g,background_go2_m2_day,"
           "photons_m2_s,photon_limit_gc_m2_day,standing_gc_m2,gross_gc_m2_day,respiration_gc_m2_day,"
           "net_gc_m2_day,plant_go2_m2_day,reserve_gc_m2_day,sustainable_gc_m2,available_gc_m2_day,"
           "food_gc_m2,ration_gc_day,animal_go2_day,food_limit_m2,oxygen_limit_m2,density_m2,"
           "eaten_gc_m2_day,used_go2_m2_day,balance_go2_m2_day,end_go2_m2,deficit_go2_m2,vented_go2_m2\n";
    for (const char* source : sources) for (const char* column : columns) for (double z : depths) {
        std::string s, c;
        double depth, low, high;
        if (!(in >> s >> c >> depth >> low >> high) || s != source || c != column || depth != z
            || !(0 <= low && low <= high && std::isfinite(high)))
            throw std::invalid_argument("invalid patch or photon interval");
        sample(out, source, column, z, "resolved", low);
        sample(out, source, column, z, "upper", high);
    }
    in >> std::ws;
    if (!in.eof()) throw std::invalid_argument("extra patch data");
}
} // namespace

int main(int argc, char** argv) {
    const std::string_view mode = argc == 2 ? argv[1] : "";
    try {
        if (mode == "--verify") {
            production::plants::verify();
            production::animals::verify();
        } else if (mode == "--scan") {
            std::ostringstream data;
            data.imbue(std::locale::classic());
            data << std::setprecision(17);
            scan(std::cin, data);
            std::cout << data.str();
        } else {
            std::cerr << "usage: genesis_production[01] --verify | --scan\n";
            return 2;
        }
        return !std::cout;
    } catch (const std::exception& e) {
        std::cerr << "Production calculation failed: " << e.what() << '\n';
        return 1;
    }
}
