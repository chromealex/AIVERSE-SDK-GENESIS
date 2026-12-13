#pragma once
#include "Redox.h"
#include <array>

namespace aiverse::genesis {

// A partition of the accessible P allocation. Redox alone owns the carbon stocks.
struct Geochemistry {
    int tick=0, totalPMmol=0;
    int rockPMmol=0, dissolvedPMmol=0, organicPMmol=0, sedimentPMmol=0;
    int phosphorusPermille=0;
    // Transfers in the last step, never additional stocks.
    int weatheredPMmol=0, uptakePMmol=0, recycledPMmol=0, buriedPMmol=0, upliftPMmol=0;
    int weatheredCO2Mmol=0, returnedCO2Mmol=0, buriedCMmol=0, returnedCMmol=0;
    std::array<int,9> carry{}; // Fractional requests in billionths of one mmol.
    bool operator==(const Geochemistry&) const = default;
};

Geochemistry startGeochemistry(int phosphorusMmol);
bool phosphorusConserved(const Geochemistry& cycle);
// Apply once after the redox step. Activity is from the preceding community.
void advanceGeochemistry(Geochemistry& cycle,Redox& box,int waterPermille,int heatPermille,
                         int activityPermille,int weatheringPermille=600,
                         int burialPermille=300,int recyclingPermille=800,int wetLandPermille=-1,
                         int remainingDetritusMmol=-1,int organicBurialPermille=-1);
} // namespace aiverse::genesis
