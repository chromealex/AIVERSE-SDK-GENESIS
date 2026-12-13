// Read-only consumer checks. Independent fixtures, no shared planetary clock.
#include "SpatialChemistry.h"
#include "atmospheric/Column.h"
#include "planetary/ocean/WaterBudget.h"
#include <iostream>

using namespace aiverse::genesis;

static void check(bool valid) {
    if (!valid) throw std::logic_error("C5 environment contract violation");
}

int main() {
    // C1. A radiative boundary has units of W/m². It grants no usable work.
    const atm::Column air(atm::Settings{});
    const auto radiation = air.radiation(340, 0.5);
    check(air.air.front().temperatureK > 0 && air.surfacePa() > air.air.front().pPa);
    check(std::isfinite(radiation.net(0)) && radiation.sw.down.at(0) > 0);

    // C3. Reuse the water owner, including the sign of the latent transfer.
    using namespace planetary::ocean;
    WaterBudget water({1000}, 35);
    const auto latent = water.transfer(Pool::ocean, Pool::seaIce, 100);
    check(water.saltMg() == 35 && water.waterMg().front() == 900);
    check(water.waterMg().back() == 100 && latent == water.latentMicroJ() && latent < 0);
    check(water.transfer(Pool::seaIce, Pool::ocean, 100) == -latent);
    check(water.latentMicroJ() == 0 && water.waterMg().front() == 1000);

    // C4. Equal areas, fully marine. Frozen regional P remains in the ledger.
    Continents map{};
    const auto geochemistry = startGeochemistry(128);
    RegionalClimate climate{};
    advanceRegional(climate, map, 0, 288000, 101325, 1000, 1000);
    auto phosphorus = startSpatialChemistry(geochemistry, climate, map);
    constexpr int k = 46; // ocean strip 14, external region 47
    check(climate.oceanLiquidPermille[k-32] && phosphorus.dissolvedPMmol[k] == 3);
    check(phosphorus.phosphorusPermille[k] > 0);
    map.tick = 1;
    advanceRegional(climate, map, 1, 260000, 101325, 1000, 1000);
    advanceSpatialChemistry(phosphorus, geochemistry, climate, map, {}, 0);
    check(climate.oceanIcePermille[k-32] && !phosphorus.phosphorusPermille[k]);
    check(phosphorus.dissolvedPMmol[k] == 3 && phosphorus.totalMmol == 96);

    // The native pure solvent lookup returns availability indices only.
    check(liquidInventory(230000, 101325, {0, 500, 0}) == Triplet{0, 500, 0});
    check(liquidInventory(105000, 101325, {0, 0, 500}) == Triplet{0, 0, 500});
    check(liquidInventory(105000, 101325, {}) == Triplet{});
    std::cout << "C5 native: C1 flux, C3 ice, C4 frozen P, NH3 and CH4 OK\n";
}
