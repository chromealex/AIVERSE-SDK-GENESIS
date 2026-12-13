#include "Minerals.h"
#include <algorithm>
#include <stdexcept>

namespace aiverse::genesis {
namespace {
constexpr int H=0,C=5,N=6,O=7,P=14,S=15;
static_assert(periodicTable[H].symbol=="H" && periodicTable[C].symbol=="C" &&
              periodicTable[N].symbol=="N" && periodicTable[O].symbol=="O" &&
              periodicTable[P].symbol=="P" && periodicTable[S].symbol=="S");
}

Inventory::Inventory() {
    access.fill(1000);
    // Finite teaching box, not measured global abundances.
    mmol[H]=2080000;
    mmol[C]=400000;
    mmol[N]=100000;
    mmol[O]=1800000;
    mmol[elementIndex("Mg")]=mmol[elementIndex("Fe")]=1000;
    mmol[P]=mmol[S]=1000;
}

int elementIndex(std::string_view symbol) {
    for (const auto& e:periodicTable)
        if (e.symbol==symbol) return e.number-1;
    throw std::invalid_argument("Unknown or incorrectly cased element symbol");
}
bool modeled(int i) {
    return i==H || i==C || i==N || i==O || i==P || i==S || i==11 || i==12 || i==13 || i==19 || i==25;
}

// GPU-TWIN: exempt — bounded initialization of one reference box.
Partition allocate(const Inventory& inventory,Triplet solvent,int oxygen,int co2,int hydrogen,Redox& box) {
    Partition a{};
    for (size_t i=0;i<periodicTable.size();++i) {
        const int n=inventory.mmol[i], access=inventory.access[i];
        if (n<0 || n>10000000 || access<0 || access>1000)
            throw std::invalid_argument("Invalid elemental stock or accessibility");
        a.available[i]=int(std::int64_t(n)*access/1000);
    }
    for (int v:solvent) if (v<0 || v>1000) throw std::invalid_argument("Invalid solvent index");
    for (int v:{oxygen,co2,hydrogen}) if (v<0 || v>1000000) throw std::invalid_argument("Invalid stock");
    a.mineral=mineralBound(a.available,inventory.rockPermille);
    auto& left=a.residual;
    for (size_t i=0;i<left.size();++i) left[i]=a.available[i]-a.mineral[i];
    // Reserve FeO and geological H2 from unbound atoms, separately from
    // mineral equivalents and mobile cofactors. No implicit supply.
    for (int n:{inventory.ferrousMmol,inventory.reducedHydrogenMmol})
        if (n<0 || n>1000000) throw std::invalid_argument("Invalid sink inventory");
    const int iron=elementIndex("Fe");
    a.ferrousMmol=inventory.ferrousMmol;
    a.reducedHydrogenMmol=inventory.reducedHydrogenMmol;
    if (a.ferrousMmol>left[iron] || a.ferrousMmol>left[O] || 2*a.reducedHydrogenMmol>left[H])
        throw std::invalid_argument("Not enough accessible atoms for requested FeO or H2");
    left[iron]-=a.ferrousMmol;
    left[O]-=a.ferrousMmol;
    left[H]-=2*a.reducedHydrogenMmol;
    if (2*oxygen>left[O]) throw std::invalid_argument("O2 exceeds accessible oxygen atoms");
    left[O]-=2*oxygen;
    // Explicit priority, not an equilibrium solver. Bound atoms are never reused.
    auto& m=a.solventMmol;
    m[0]=std::min({solvent[0]*1000,left[H]/2,left[O]});
    left[H]-=2*m[0];
    left[O]-=m[0];
    m[1]=std::min({solvent[1]*1000,left[H]/3,left[N]});
    left[H]-=3*m[1];
    left[N]-=m[1];
    m[2]=std::min({solvent[2]*1000,left[H]/4,left[C]});
    left[H]-=4*m[2];
    left[C]-=m[2];
    co2=std::min({co2,left[C],left[O]/2});
    hydrogen=std::min(hydrogen,left[H]/2);
    left[O]-=2*co2;
    left[C]-=co2;
    left[H]-=2*hydrogen;
    a.nitrogen=std::min(1000,left[N]/100);
    a.phosphorus=std::min(1000,left[P]);
    a.sulfur=std::min(1000,left[S]);
    box=startRedox(oxygen,co2,hydrogen);
    return a;
}

// GPU-TWIN: exempt — diagnostic sum of inventories in one box.
bool conserved(const Partition& a,const Redox& box) {
    auto actual=a.residual;
    for (size_t i=0;i<actual.size();++i) actual[i]+=a.mineral[i];
    const auto b=redoxElements(box);
    const auto& m=a.solventMmol;
    actual[elementIndex("Fe")]+=a.ferrousMmol;
    actual[O]+=a.ferrousMmol;
    actual[H]+=2*a.reducedHydrogenMmol;
    actual[H]+=2*m[0]+3*m[1]+4*m[2]+b.h;
    actual[C]+=m[2]+b.c;
    actual[N]+=m[1];
    actual[O]+=m[0]+b.o;
    auto supplied=a.available;
    supplied[C]+=box.externalCO2Mmol;
    supplied[O]+=2*box.externalCO2Mmol;
    return actual==supplied;
}
} // namespace aiverse::genesis
