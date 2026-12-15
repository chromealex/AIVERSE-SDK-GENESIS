#include "Habitat.h"
#include "BodyPlan.h"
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
           (locked==0 || locked==1) && edgeNm>=600 && edgeNm<=1100;
}

namespace {
// Light and warmth of one site, before water. `incidence` is the site's mean
// irradiance relative to an Earth day.
struct Site { Real irradiance, warmth, heat, light; };
Site site(const Planet& planet, Real incidence, Real season, Real tilt, Real ocean) {
    const Real angle=one+season*(tilt/2+permille(planet.eccentricityPermille)/3);
    const Real irradiance=orbitalFlux(planet)*permille(planet.lightPermille)*angle*incidence;
    const Real warmth=irradiance/(irradiance+permille(500));
    // A supplied wide-range temperature is already the mean at the
    // selected level. Do not apply a second mean greenhouse or solar offset.
    auto heat=Real::fromInt(planet.temperatureC)+season*tilt*24*(one-ocean*permille(650));
    if (!planet.wide) heat+=(warmth-Real::fromRatio(2,3))*36;
    heat=std::max(Real::fromRatio(-27315,100),heat);
    const Real usable=irradiance*atmosphere(planet).productivity;
    return {irradiance,warmth,heat,usable/(usable+permille(500))};
}

Real evaporation(const Site& s) {
    return permille(55)+s.warmth*permille(90)+fraction(s.heat/30)*permille(50);
}

Real runoff(Real ocean) {
    const Real ocean2=ocean*ocean, ocean4=ocean2*ocean2;
    return permille(45)+ocean*permille(25)+ocean4*ocean4*permille(350);
}
} // namespace

// GPU-TWIN: exempt — 125 integer candidate sites, evaluated once per habitat step.
Real lockedIncidence(const Planet& planet, const Climate& climate) {
    if (!planet.valid() || !climate.valid()) throw std::invalid_argument("Invalid habitat input");
    // The same ring as the body plans (BodyPlan.h lockedSite), with the
    // orbit's flux folded into the star's light. Each ring keeps its own heat.
    const auto flux=orbitalFlux(planet)*permille(planet.lightPermille)*1000+Real::fromRatio(1,2);
    const auto site=bodyplan::lockedSite(flux.toInt(),planet.temperatureC,climate.oceanPermille,climate.rainMm);
    return permille(static_cast<int>(site));
}

// GPU-TWIN: exempt — scalar budget for one habitat in a bounded scenario query.
Habitat advanceHabitat(const Planet& planet, const Climate& climate, Real previousWater, int tick) {
    if (!planet.valid() || !climate.valid() || !validFraction(previousWater) || tick<0)
        throw std::invalid_argument("Invalid habitat input");

    const Real ocean=permille(climate.oceanPermille);
    const Real tilt=Real::fromRatio(planet.seasonalTilt(),900);
    // Triangle wave, with opposite seasons six ticks apart. A locked planet
    // has no seasons; its habitat is the most productive ring of the day side.
    const int phase=tick%12;
    const Real season=climate.locked ? Real{} : Real::fromRatio(phase<=6 ? phase-3 : 9-phase,3);
    const Real incidence=climate.locked ? lockedIncidence(planet,climate) : Real::fromRatio(264,240+planet.dayHours);
    const Site here=site(planet,incidence,season,tilt,ocean);
    const Real heat=here.heat, light=here.light;

    // Rain fills a 500 mm fresh store. Saline ocean area buffers the seasons
    // but increases runoff when little land is left. Excess water spills out.
    const Real rain=Real::fromRatio(climate.rainMm,6000)*(one-season/4);
    auto water=fraction(previousWater*(one-runoff(ocean)-evaporation(here))+rain);
    if (planet.wide) {
        // Fraction of the store usable by this water-dependent lineage.
        // This is a stress response, not an equation of state.
        const auto retention=fraction(Real::fromRatio(planet.pressurePa,20000));
        const auto thermal=fraction((heat+Real::fromInt(20))/20)*fraction((Real::fromInt(100)-heat)/40);
        water=water*retention*thermal;
    }
    const Real incident=orbitalFlux(planet)*permille(climate.radiationPermille);
    const Real exposure=incident/(incident+one+permille(climate.magneticPermille)*3);
    return {water,light,heat,exposure};
}

// GPU-TWIN: exempt — two scalar payoff estimates per query, no per-cell simulation.
Cell cellBudget(const Habitat& h, const Climate& climate, Real membrane) {
    if (!climate.valid() || !validFraction(h.water) || !validFraction(h.light) ||
        !validFraction(h.exposure) || !(h.heat>=Real::fromInt(-274) && h.heat<=Real::fromInt(625)) ||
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
