#include "Geochemistry.h"
#include "Genesis.h"
#include <algorithm>
#include <stdexcept>

namespace aiverse::genesis {
namespace {
constexpr int scale=1000000000;
constexpr int maxP=10000000;
enum Flow { WeatherP, Uptake, Recycle, BuryP, Uplift, WeatherC, ReturnCO2, BuryC, ReturnC };

// Rates use three factors of at most 1000. Carry only the unspent fractional
// request, never a material stock. A drained source cannot accumulate debt.
int transfer(int stock,int rate,int& carry) {
    const auto request=std::int64_t(stock)*rate+carry;
    const int amount=int(request/scale);
    carry=amount<stock ? int(request%scale) : 0;
    return amount;
}
} // namespace

Geochemistry startGeochemistry(int phosphorusMmol) {
    if (phosphorusMmol<0 || phosphorusMmol>maxP)
        throw std::invalid_argument("Invalid accessible phosphorus inventory");
    Geochemistry g{};
    g.totalPMmol=phosphorusMmol;
    g.rockPMmol=phosphorusMmol/4;
    g.dissolvedPMmol=phosphorusMmol-g.rockPMmol;
    g.phosphorusPermille=std::min(1000,g.dissolvedPMmol);
    return g;
}

bool phosphorusConserved(const Geochemistry& g) {
    return g.totalPMmol>=0 && g.totalPMmol<=maxP && g.rockPMmol>=0 && g.dissolvedPMmol>=0 &&
           g.organicPMmol>=0 && g.sedimentPMmol>=0 &&
           std::int64_t(g.rockPMmol)+g.dissolvedPMmol+g.organicPMmol+g.sedimentPMmol==g.totalPMmol;
}

// GPU-TWIN: exempt — nine bounded scalar transfers in one offline reference box.
void advanceGeochemistry(Geochemistry& g,Redox& box,int water,int heat,int activity,
                         int weathering,int burial,int recycling,int wetLand,int remainingDetritusMmol,int organicBurialPermille) {
    if (organicBurialPermille==-1) organicBurialPermille=burial;
    if (wetLand==-1) wetLand=water;
    for (int v:{water,heat,activity,weathering,burial,recycling,wetLand,organicBurialPermille})
        if (v<0 || v>1000) throw std::invalid_argument("Geochemical index outside 0..1000");
    if (g.tick<0 || g.tick>=maxGenerations || box.tick!=g.tick+1 ||
        box.fixed<0 || box.fixed>10000 || !phosphorusConserved(g))
        throw std::invalid_argument("Expected the next redox snapshot and closed phosphorus inventory");
    for (int v:g.carry)
        if (v<0 || v>=scale) throw std::invalid_argument("Invalid geochemical fractional carry");
    const auto atoms=redoxElements(box);
    const auto energy=redoxPotentialJ(box);
    auto next=g;
    auto r=box;
    auto& carry=next.carry;
    next.tick=box.tick;

    // All draws use the opening pools. Recycling has priority if rounding
    // attempts to spend the final organic P unit twice.
    next.weatheredPMmol=transfer(g.rockPMmol,30*wetLand*weathering,carry[WeatherP]);
    next.uptakePMmol=transfer(g.dissolvedPMmol,15*water*activity,carry[Uptake]);
    next.recycledPMmol=transfer(g.organicPMmol,150*water*recycling,carry[Recycle]);
    next.buriedPMmol=std::min(g.organicPMmol-next.recycledPMmol,
        transfer(g.organicPMmol,10*water*burial,carry[BuryP]));
    next.upliftPMmol=transfer(g.sedimentPMmol,12000*heat,carry[Uplift]);
    if (next.recycledPMmol+next.buriedPMmol==g.organicPMmol)
        carry[Recycle]=carry[BuryP]=0;

    next.rockPMmol+=next.upliftPMmol-next.weatheredPMmol;
    next.dissolvedPMmol+=next.weatheredPMmol+next.recycledPMmol-next.uptakePMmol;
    next.organicPMmol+=next.uptakePMmol-next.recycledPMmol-next.buriedPMmol;
    next.sedimentPMmol+=next.buriedPMmol-next.upliftPMmol;
    next.phosphorusPermille=std::min(1000,next.dissolvedPMmol);

    // Reservoir changes preserve the chemical state. Returned reduced carbon
    // must pass through Redox on a later tick to consume any atmospheric O2.
    next.weatheredCO2Mmol=transfer(box.carbonDioxide,wetLand*weathering,carry[WeatherC]);
    next.returnedCO2Mmol=transfer(box.rockCO2Mmol,5000*heat,carry[ReturnCO2]);
    // With resolved biomass, export at most 1% of the unoxidized opening
    // detritus per step. Fresh products and living tissue are unavailable.
    if (remainingDetritusMmol< -1 || (remainingDetritusMmol>=0 && remainingDetritusMmol>box.carbon-box.fixed))
        throw std::invalid_argument("Invalid detritus after respiration");
    if (remainingDetritusMmol>=0)
        next.buriedCMmol=transfer(remainingDetritusMmol,water*activity*organicBurialPermille/100,carry[BuryC]);
    else
        next.buriedCMmol=transfer(std::min(box.fixed,box.carbon),water*activity*burial,carry[BuryC]);
    next.returnedCMmol=transfer(box.buriedCMmol,2000*heat,carry[ReturnC]);
    r.carbonDioxide+=next.returnedCO2Mmol-next.weatheredCO2Mmol;
    r.rockCO2Mmol+=next.weatheredCO2Mmol-next.returnedCO2Mmol;
    r.carbon+=next.returnedCMmol-next.buriedCMmol;
    r.buriedCMmol+=next.buriedCMmol-next.returnedCMmol;

    if (!phosphorusConserved(next) || redoxElements(r)!=atoms || redoxPotentialJ(r)!=energy)
        throw std::logic_error("Geochemical transfer did not close");
    box=r;
    g=next;
}
} // namespace aiverse::genesis
