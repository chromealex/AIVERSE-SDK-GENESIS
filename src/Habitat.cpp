#include "Habitat.h"
#include <algorithm>
#include <stdexcept>

namespace aiverse::genesis {
namespace {
constexpr Real one=Real::fromInt(1);
constexpr Real permille(int n) { return Real::fromRatio(n,1000); }
Real fraction(Real value) { return std::clamp(value,Real{},one); }
Real magnitude(Real value) { return value<Real{} ? -value : value; }
bool validFraction(Real value) { return value>=Real{} && value<=one; }
} // namespace

bool Climate::valid() const {
    return oceanPermille>=0 && oceanPermille<=1000 && rainMm>=0 && rainMm<=6000 &&
           redPermille>=0 && redPermille<=1000 && radiationPermille>=0 &&
           radiationPermille<=5000 && magneticPermille>=0 && magneticPermille<=5000 &&
           (locked==0 || locked==1);
}

// GPU-TWIN: exempt — scalar budget for one habitat in a bounded scenario query.
Habitat advanceHabitat(const Planet& planet, const Climate& climate, Real previousWater, int tick) {
    if (!planet.valid() || !climate.valid() || !validFraction(previousWater) || tick<0)
        throw std::invalid_argument("Invalid habitat input");

    const Real ocean=permille(climate.oceanPermille);
    const Real tilt=Real::fromRatio(planet.tiltTenths,900);
    // Triangle wave, with opposite seasons six ticks apart. A locked planet
    // represents a site near the terminator, with constant grazing light.
    const int phase=tick%12;
    const Real season=climate.locked ? Real{} : Real::fromRatio(phase<=6 ? phase-3 : 9-phase,3);
    const Real angle=one+season*(tilt/2+permille(planet.eccentricityPermille)/3);
    const Real incidence=climate.locked ? permille(280) : Real::fromRatio(264,240+planet.dayHours);
    const Real flux=orbitalFlux(planet);
    const Real irradiance=flux*permille(planet.lightPermille)*angle*incidence;
    const Real warmth=irradiance/(irradiance+permille(500));
    const Real heat=Real::fromInt(planet.temperatureC)+(warmth-Real::fromRatio(2,3))*36
                   +season*tilt*24*(one-ocean*permille(650));
    const Real usable=irradiance*atmosphere(planet).productivity;
    const Real light=usable/(usable+permille(500));

    // Rain fills a 500 mm fresh store. Saline ocean area buffers the seasons
    // but increases runoff when little land is left. Excess water spills out.
    const Real rain=Real::fromRatio(climate.rainMm,6000)*(one-season/4);
    const Real ocean2=ocean*ocean, ocean4=ocean2*ocean2;
    const Real runoff=permille(45)+ocean*permille(25)+ocean4*ocean4*permille(350);
    const Real evaporation=permille(55)+warmth*permille(90)+fraction(heat/30)*permille(50);
    const Real water=fraction(previousWater*(one-runoff-evaporation)+rain);
    const Real incident=flux*permille(climate.radiationPermille);
    const Real exposure=incident/(incident+one+permille(climate.magneticPermille)*3);
    return {water,light,heat,exposure};
}

// GPU-TWIN: exempt — two scalar payoff estimates per query, no per-cell simulation.
Cell cellBudget(const Habitat& h, const Climate& climate, Real membrane) {
    if (!climate.valid() || !validFraction(h.water) || !validFraction(h.light) ||
        !validFraction(h.exposure) || !(h.heat>=Real::fromInt(-100) && h.heat<=Real::fromInt(100)) ||
        !(membrane>Real{} && membrane<=Real::fromInt(3)))
        throw std::invalid_argument("Invalid cell budget input");

    const Real exchange=membrane/(membrane+permille(250));
    const Real stress=magnitude(h.heat-Real::fromInt(15));
    const Real upkeep=fraction(permille(38)+membrane*membrane*permille(70)
                               +h.exposure*permille(180)+stress/180);
    const Real match=one-magnitude(permille(climate.redPermille)-permille(500))*13/10;
    const Real photo=fraction(exchange*h.light*h.water*match*fraction(one-stress/60)
                              *permille(2150)-upkeep);
    // The alternate niche collects dissolved organic matter from an external
    // supply. Uptake saturates at low moisture and ceases in a dry reservoir.
    const Real matter=permille(500)+permille(climate.oceanPermille)*permille(320);
    const Real available=h.water/(h.water+permille(150));
    const Real reserve=fraction(exchange*matter*available*fraction(one-stress/90)
                                -upkeep*permille(700));
    return {exchange,upkeep,photo,reserve};
}
} // namespace aiverse::genesis
