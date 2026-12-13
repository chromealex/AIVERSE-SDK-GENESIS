#include "ElementCycle.h"
#include "Genesis.h"
#include <limits>
#include <stdexcept>

namespace aiverse::genesis {
namespace {
constexpr int maxStock=10000000;
static_assert(periodicTable.size()<=std::numeric_limits<int>::max()/maxStock);

bool validStock(int value) { return value>=0 && value<=maxStock; }
bool permille(int value) { return value>=0 && value<=1000; }
bool validCarry(int value) { return value>=0 && value<1000; }

int transfer(int stock,int fraction,int& carry) {
    const auto request=std::int64_t(stock)*fraction+carry;
    const int amount=int(request/1000);
    // Retain sub-mmol demand on the source side only while stock remains.
    carry=amount==stock ? 0 : int(request%1000);
    return amount;
}
} // namespace

// GPU-TWIN: exempt — initialize a single fixed-size offline reference box.
ElementCycle startElementCycle(const ElementAmounts& residual) {
    ElementCycle cycle{};
    for (int n:residual) {
        if (!validStock(n)) throw std::invalid_argument("Invalid unreserved elemental inventory");
        cycle.mobileMmol+=n;
    }
    cycle.mobile=residual;
    return cycle;
}

// GPU-TWIN: exempt — bookkeeping audit for one box, no spatial field.
bool cycleConserved(const ElementCycle& cycle,const ElementAmounts& residual) {
    int mobile=0, deposited=0, settled=0, released=0;
    for (std::size_t i=0;i<residual.size();++i) {
        const int m=cycle.mobile[i], d=cycle.deposited[i];
        const int s=cycle.settled[i], r=cycle.released[i];
        if (!validStock(residual[i]) || !validStock(m) || !validStock(d) ||
            m+d!=residual[i] || s<0 || s>d || r<0 || r>m) return false;
        mobile+=m;
        deposited+=d;
        settled+=s;
        released+=r;
    }
    return mobile==cycle.mobileMmol && deposited==cycle.depositedMmol &&
           settled==cycle.settledMmol && released==cycle.releasedMmol;
}

// GPU-TWIN: exempt — one bounded inventory for an offline scenario.
void advanceElementCycle(ElementCycle& cycle,const ElementAmounts& settling,
                         const ElementAmounts& release,const ElementAmounts& solute,
                         int waterMmol,int tick) {
    if (tick<1 || tick>maxGenerations || cycle.tick!=tick-1 || waterMmol<0)
        throw std::invalid_argument("Expected the next tick and nonnegative liquid water");
    auto next=cycle;
    next.mobileMmol=next.depositedMmol=next.settledMmol=next.releasedMmol=0;
    next.soluteMicromol=0;
    for (std::size_t i=0;i<periodicTable.size();++i) {
        const int m=cycle.mobile[i], d=cycle.deposited[i];
        if (!validStock(m) || !validStock(d) || m+d>maxStock ||
            !permille(settling[i]) || !permille(release[i]) || !permille(solute[i]) ||
            !validCarry(cycle.settlingCarry[i]) || !validCarry(cycle.releaseCarry[i]))
            throw std::invalid_argument("Invalid element exchange parameters or stocks");
        // Both directions use the same opening stocks. A newly deposited
        // atom cannot be released again within this step.
        const int s=waterMmol ? transfer(m,settling[i],next.settlingCarry[i]) : 0;
        const int r=waterMmol ? transfer(d,release[i],next.releaseCarry[i]) : 0;
        next.settled[i]=s;
        next.released[i]=r;
        next.mobile[i]=m-s+r;
        next.deposited[i]=d-r+s;
        next.settledMmol+=s;
        next.releasedMmol+=r;
        next.mobileMmol+=next.mobile[i];
        next.depositedMmol+=next.deposited[i];
        if (waterMmol) next.soluteMicromol+=std::int64_t(next.mobile[i])*solute[i];
    }
    const auto water=std::int64_t(waterMmol)*1000;
    const auto total=water+next.soluteMicromol;
    next.waterActivityPermille=water ? int((water*1000+total/2)/total) : 0;
    next.tick=tick;
    cycle=next;
}
} // namespace aiverse::genesis
