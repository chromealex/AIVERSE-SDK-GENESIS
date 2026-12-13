#pragma once
#include "ElementData.h"
#include "Solvents.h"
#include "Redox.h"

namespace aiverse::genesis {
using ElementAmounts=std::array<int,periodicTable.size()>;
struct Inventory {
    ElementAmounts mmol{}, access{};
    int rockPermille=0, ferrousMmol=0, reducedHydrogenMmol=0;
    Inventory();
};
struct Partition {
    ElementAmounts available{}, residual{}, mineral{};
    Triplet solventMmol{};
    int nitrogen=0, phosphorus=0, sulfur=0;
    int ferrousMmol=0, reducedHydrogenMmol=0;
};
int elementIndex(std::string_view symbol);
bool modeled(int index);
Partition allocate(const Inventory& inventory,Triplet solvent,int oxygen,int co2,int hydrogen,Redox& box);
bool conserved(const Partition& partition,const Redox& box);
} // namespace aiverse::genesis
