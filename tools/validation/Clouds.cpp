// Fits the day-side cloud cover of tidally locked water planets (Exoplanet.h,
// lockedCover) on the cloud-permitting simulations of Yang et al. (2023, Nature
// Astronomy 7, 1070): TRAPPIST-1e and K2-72e as aqua planets under N2 with
// 355 ppm CO2. Then compares with what it was not fitted to: the GCMs with
// parameterised clouds (CAM3, ExoCAM, THAI) and the locked inner edge of
// Yang et al. (2014a): 1.626 S_earth around a 3400 K star.
//
//   genesis_clouds
#include "ExoplanetValidation.h"
#include <cstdio>

using namespace aiverse::genesis::exoplanet;

namespace {
struct Case { const char* name; double teff, wm2, radius, gravity, days, albedo; };
// Yang et al. 2023: SAM 4 km; surface N2 1e4 kg/m2, 355 ppm CO2, ocean.
constexpr Case cases[]={{"TRAPPIST-1e (SAM)",2566,900,0.91,0.93,6.1,0.18},{"K2-72e (SAM)",3400,1510,1.29,1.29,24.2,0.37}};

Input aqua(const Case& c,double cover) {
    Input p=validation::detail::aqua(c.teff,c.wm2,c.radius,c.gravity,c.days);
    p.name=c.name; p.cloudCover=cover;
    return p;
}
double albedo(const Case& c,double cover) { return value(derive(aqua(c,cover)),"bondAlbedo"); }
double fit(const Case& c,double target) {
    double lo=0, hi=1;
    for (int i=0;i<30;++i) { const double m=(lo+hi)/2; (albedo(c,m)<target ? lo : hi)=m; }
    return (lo+hi)/2;
}
}

int main() {
    const double c0=fit(cases[0],cases[0].albedo), c1=fit(cases[1],cases[1].albedo);
    std::printf("cover fitted: %s %.4f, %s %.4f (Earth %.4f)\n",cases[0].name,c0,cases[1].name,c1,detail::earthShortwave().cover);
    std::printf("lockedCoverAt900=%.4f lockedCoverPerKw=%.4f\n",c0,(c1-c0)/((cases[1].wm2-cases[0].wm2)/1000));
    std::printf("\nwith the defaults in Exoplanet.h:\n");
    for (const auto& c : cases) {
        const auto p=derive(aqua(c,unknown));
        std::printf("%-20s albedo %.3f (SAM %.2f) surface %.1f K, area mean %.1f K, %s\n",c.name,value(p,"bondAlbedo"),c.albedo,value(p,"surfaceK"),value(p,"areaMeanK"),p.climate);
    }
    std::printf("\nflux sweep, 3300 K star, Earth size (Yang et al. 2023 fig. 4: SAM rises ~0.08 per 400 W/m2):\n");
    const double days[]={28.47,24.83,22.12,20.01,18.32,16.93};
    for (int i=0;i<6;++i) {
        Case c{"sweep",3300,1000.0+200*i,1,1,days[i],0};
        const auto p=derive(validation::detail::sweepSam(c.wm2,c.days));
        std::printf("  %4.0f W/m2: albedo %.3f, surface %.1f K, %s\n",c.wm2,value(p,"bondAlbedo"),value(p,"surfaceK"),p.climate);
    }
    // Locked inner edge around a 3400 K star (Yang et al. 2014a, CAM3: 1.626 S_earth),
    // with the cover fitted here and with one fitted the same way on CAM3's own
    // albedos for the two planets (0.29, 0.47; Yang et al. 2023 table).
    const Input e=validation::detail::yang14(1);
    const auto p=derive(e);
    std::printf("\nlocked inner edge, 3400 K star: %.3f S_earth (1D edge %.3f; Yang et al. 2014a with CAM3 1.626)\n",value(p,"lockedRunawayFluxEarth"),value(p,"runawayFluxEarth"));
    const double k0=fit(cases[0],0.29), k1=fit(cases[1],0.47), slope=(k1-k0)/0.61;
    double s=0.9;
    for (;s<3;s*=1.01) {
        Input x=validation::detail::yang14(s);
        x.cloudCover=std::min(std::max(k0+slope*(s*1361-900)/1000,0.0),1.0);
        if (derive(x).climate==std::string("runaway")) break;
    }
    std::printf("same, cover fitted on CAM3 (%.3f + %.3f per kW/m2): %.3f S_earth\n",k0,slope,s);
}
