#include "Redox.h"
#include "Genesis.h"
#include <algorithm>
#include <stdexcept>

namespace aiverse::genesis {
namespace {
constexpr int reference=1000000;
// Rounded standard Gibbs formation energies, J/mmol, 298.15 K and 1 bar.
// H2, O2 and graphite are elemental references. See docs/redox.md.
constexpr int co2=-394, ch4=-51, h2o=-237;
constexpr int reductionWork=co2-ch4-2*h2o;
bool bounded(int value,int upper) { return value>=0 && value<=upper; }

void check(const Redox& b) {
    // At most six initial stocks of 10^6 mmol each. Bound each pool before
    // calculating the element sums, even if a caller supplied a corrupt box.
    if (!bounded(b.dissolvedOxygenMmol,reference) || !bounded(b.fixationCarry,999) ||
        !bounded(b.externalCO2Mmol,reference) || !bounded(b.geologicalOxygenMmol,reference) || !bounded(b.rockCO2Mmol,3*reference) ||
        !bounded(b.buriedCMmol,3*reference) || !bounded(b.oxygenPpm,reference) || !bounded(b.carbonDioxide,3*reference) ||
        !bounded(b.hydrogen,reference) || !bounded(b.carbon,3*reference) ||
        !bounded(b.methane,3*reference) || !bounded(b.water,5*reference))
        throw std::invalid_argument("Invalid redox inventory");
}
} // namespace

ElementStock redoxElements(const Redox& b) {
    check(b);
    return {b.carbonDioxide+b.rockCO2Mmol+b.carbon+b.buriedCMmol+b.methane,
            2*b.hydrogen+4*b.methane+2*b.water,
            2*(b.oxygenPpm+b.dissolvedOxygenMmol+b.geologicalOxygenMmol+b.carbonDioxide+b.rockCO2Mmol)+b.water};
}

std::int64_t redoxPotentialJ(const Redox& b) {
    check(b);
    return std::int64_t(co2)*(b.carbonDioxide+b.rockCO2Mmol)+std::int64_t(ch4)*b.methane+std::int64_t(h2o)*b.water;
}

std::int64_t externalPotentialJ(const Redox& b) {
    return std::int64_t(co2)*b.externalCO2Mmol;
}

Redox startRedox(int initialOxygenPpm,int carbonDioxide,int hydrogen,int carbon,int methane,int water) {
    for (int stock:{initialOxygenPpm,carbonDioxide,hydrogen,carbon,methane,water})
        if (!bounded(stock,reference)) throw std::invalid_argument("Expected initial stocks in 0..1000000");
    Redox b{};
    b.oxygenPpm=initialOxygenPpm;
    b.carbonDioxide=carbonDioxide;
    b.hydrogen=hydrogen;
    b.carbon=carbon;
    b.methane=methane;
    b.water=water;
    b.initialElements=redoxElements(b);
    b.initialPotentialJ=redoxPotentialJ(b);
    return b;
}

// GPU-TWIN: exempt — three scalar transactions in one offline reference box.
void advanceRedox(Redox& box,int lightPermille,int photoPermille,int aerobicPermille,
                  int tick,int photoCapacity,int chemicalCapacity,int accessibleCarbon,
                  int reservedHydrogen,int fixationPermille,bool dissolvedRespiration,const DarkAllocation* allocated) {
    if (tick<1 || tick>maxGenerations || box.tick!=tick-1 ||
        !bounded(lightPermille,1000) || !bounded(photoPermille,1000) ||
        !bounded(aerobicPermille,1000) || !bounded(photoCapacity,10000) || !bounded(chemicalCapacity,10000))
        throw std::invalid_argument("Invalid redox tick, input fraction or capacity");
    check(box);
    if (accessibleCarbon==-1) accessibleCarbon=box.carbon;
    if (accessibleCarbon<0 || accessibleCarbon>box.carbon)
        throw std::invalid_argument("Invalid accessible carbon");
    constexpr std::int64_t maxInput=std::int64_t(maxGenerations)*10000*1000;
    for (auto total:{box.lightTotalJ,box.dissipatedTotalJ,box.workTotalJ})
        if (total<0 || total>maxInput) throw std::invalid_argument("Invalid cumulative energy");
    auto next=box;
    // Simultaneous withdrawals from opening stocks. The products are only
    // available on the following tick. Split scarce CO2 in proportion to demand.
    const int photo=std::min(reference-box.oxygenPpm,
        int(std::int64_t(photoCapacity)*lightPermille*photoPermille/1000000));
    if (!bounded(reservedHydrogen,box.hydrogen) || !bounded(fixationPermille,1000))
        throw std::invalid_argument("Invalid hydrogen reserve or dark fixation");
    const int hydrogen=box.hydrogen-reservedHydrogen;
    // The two products compete for one CO2 and H2 supply. The cost in H2
    // increases monotonically even with the fractional product carry.
    if (allocated) {
        const auto& a=*allocated;
        if (!bounded(a.fixed,chemicalCapacity) || !bounded(a.reduced,chemicalCapacity-a.fixed) ||
            !bounded(a.carry,999) || 2*a.fixed+4*a.reduced>hydrogen || !bounded(a.reservedAir,box.carbonDioxide-a.fixed-a.reduced))
            throw std::invalid_argument("Invalid dark allocation");
        next.chemoFixed=a.fixed;
        next.reduced=a.reduced;
        next.fixationCarry=a.carry;
        next.fixed=std::min(photo,box.carbonDioxide-a.reservedAir-a.fixed-a.reduced);
    } else {
        auto fixed=[&](int n) { return (n*fixationPermille+box.fixationCarry)/1000; };
        int chemical=std::min(chemicalCapacity,hydrogen/4);
        int upper=std::min(chemicalCapacity,hydrogen/2);
        while (chemical<upper) {
            const int n=(chemical+upper+1)/2;
            if (4*n-2*fixed(n)<=hydrogen) chemical=n;
            else upper=n-1;
        }
        const int total=photo+chemical;
        const int available=std::min(total,box.carbonDioxide);
        next.fixed=total ? (available*photo+total/2)/total : 0;
        const int used=available-next.fixed;
        next.chemoFixed=fixed(used);
        next.fixationCarry=(used*fixationPermille+box.fixationCarry)%1000;
        next.reduced=used-next.chemoFixed;
    }
    const int used=next.chemoFixed+next.reduced;
    const int available=next.fixed+used;
    int& acceptor=dissolvedRespiration ? next.dissolvedOxygenMmol : next.oxygenPpm;
    next.oxidized=std::min({accessibleCarbon,acceptor,250*aerobicPermille/1000});
    acceptor-=next.oxidized;
    next.oxygenPpm+=next.fixed;
    next.carbon+=next.fixed+next.chemoFixed-next.oxidized;
    next.carbonDioxide+=next.oxidized-available;
    next.hydrogen-=4*next.reduced+2*next.chemoFixed;
    next.methane+=next.reduced;
    next.water+=2*used;

    next.lightJ=1000*next.fixed;
    next.storedJ=-co2*next.fixed;
    next.dissipatedJ=next.lightJ-next.storedJ;
    // Reduced carbon is represented by the same C reference used by
    // photosynthesis. CO2 + 2 H2 -> C + 2 H2O releases 80 J/mmol here.
    next.anaerobicJ=reductionWork*next.reduced+(co2-2*h2o)*next.chemoFixed;
    next.aerobicJ=-co2*next.oxidized;
    next.lightTotalJ+=next.lightJ;
    next.dissipatedTotalJ+=next.dissipatedJ;
    next.workTotalJ+=next.anaerobicJ+next.aerobicJ;
    next.tick=tick;
    auto supplied=next.initialElements;
    supplied.c+=next.externalCO2Mmol;
    supplied.o+=2*next.externalCO2Mmol;
    if (redoxElements(next)!=supplied ||
        redoxPotentialJ(next)+next.dissipatedTotalJ+next.workTotalJ-next.lightTotalJ!=next.initialPotentialJ+externalPotentialJ(next))
        throw std::logic_error("Unbalanced redox ledger");
    box=next;
}
} // namespace aiverse::genesis
