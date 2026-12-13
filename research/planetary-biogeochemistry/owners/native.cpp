// GPU-TWIN: exempt — scalar probes of existing SDK APIs in offline validation.
#include "Continents.h"
#include "Seawater.h"
#include "MarineAlkalinity.h"
#include <cmath>

using namespace aiverse::genesis;

extern "C" unsigned long long row(int index) {
    Continents m;
    continent_detail::raster(m, Interior{});
    return m.rows.at(index);
}

extern "C" double rho(double sp, double t) {
    if (!(sp>=.5 && sp<=40 && t>=0 && t<=39.85)) return NAN;
    return planetary::ocean::potentialDensityKgM3(
        {int(std::lround(1000*sp)), int(std::lround(1000*t*1.00024))});
}

extern "C" double charge(double sp, double t, double ta, double dic, double p, double si) {
    auto c=marineAlkalinity(ta,dic,sp,t,true,{true,p,si});
    return c.valid ? c.residualUmolKg : NAN;
}
