// GPU-TWIN: exempt — scalar offline conservation and restart experiment only.
#include "AirSeaCarbon.h"
#include "AtmosphericColumn.h"
#include "MarineAlkalinity.h"
#include <limits>

using namespace aiverse::genesis;

extern "C" int mode_id() { return AIVERSE_NUMERIC_FLOAT; }

// Surface enthalpy per kg of original mixture, relative to liquid at 0 C.
// The SDK already returns the latent contribution for a 1 kg closed parcel.
extern "C" int phase(double sp, double h, double* out) {
    auto state = [=](double t) { return planetary::ocean::seaIceBrine(sp,t); };
    auto energy = [&](double t) {
        auto b = state(t);
        return (4000*b.brineKg + 2100*b.iceKg)*t - b.latentJ;
    };
    double lo = std::nextafter(-4.9,0.), hi = 0;
    if (!std::isfinite(h) || !state(lo).valid || h>40000) return -1;
    // The last representable t above -4.9 and the excluded endpoint may
    // map to the same rounded h. Reject the ambiguity on the safe side.
    const double limit = energy(lo);
    if (h <= limit + 16*std::numeric_limits<double>::epsilon()*std::abs(limit)) return -2;
    if (h >= 0 || (h/4000 > lo && state(h/4000).iceKg == 0)) {
        out[0] = h/4000;
        out[1] = 0;
        return 0;
    }
    for (int i=0; i<56; ++i) {
        double t=(lo+hi)/2;
        if (energy(t)<h) lo=t;
        else hi=t;
    }
    out[0]=(lo+hi)/2;
    out[1]=state(out[0]).iceKg;
    return 0;
}

extern "C" double pressure(double area, double g, double air, double other,
                           double molar, double vapour) {
    try {
        return atmosphericColumn({area,g,air,other,molar,vapour/18.0153e-6}).pressurePa;
    } catch (...) { return std::numeric_limits<double>::quiet_NaN(); }
}

extern "C" int wind(double t, double rms, double ta, double dic, double rhoKgL,
                     double airUatm, double* out) {
    const auto c=marineAlkalinity(ta,dic,35,t,true);
    const auto unit=openWaterCO2(t,rms,1);
    if (!unit.valid || !c.valid ||
        std::abs(c.co2UmolKg+c.bicarbonateUmolKg+c.carbonateUmolKg-dic)>1.e-8)
        return -1;
    out[0]=airUatm-c.co2UmolKg*rhoKgL/unit.k0MolLAtm;
    const auto f=openWaterCO2(t,rms,out[0]);
    if (!f.valid) return -1;
    out[1]=f.fluxMmolM2Day;
    return 0;
}
