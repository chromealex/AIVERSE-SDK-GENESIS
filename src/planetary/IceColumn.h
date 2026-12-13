#pragma once
#include "PlanetHistory.h"

// Offline, open-loop diagnostic. No writes to the ECS or to scenario defaults.
namespace aiverse::genesis::planetary {
struct Boundary {
    Continents map{};
    int fluxPermille{}, pressurePa{}, openingAirMmol{}, residualMilliK{};
};

struct IceColumn {
    PlanetHistory planet{};

    // Replay the schema-21 regional owners using a prescribed forcing record.
    // GPU-TWIN: exempt — bounded single-column verification of existing SDK owners.
    void step(const Boundary& b, int feedback, int referenceC=15) {
        auto& h=planet;
        const int t=h.regional.tick+1;
        if (b.map.albedoOffsetPermille< -40 || b.map.albedoOffsetPermille>40 ||
            b.fluxPermille<1 || b.fluxPermille>4000 || b.pressurePa<1 ||
            b.pressurePa>10000000 || b.openingAirMmol<0 || b.openingAirMmol>10000000 ||
            b.residualMilliK<0 || b.residualMilliK>300000 ||
            feedback<0 || feedback>1000 || referenceC<0 || referenceC>100)
            throw std::invalid_argument("Invalid column boundary");
        h.geographic=true;
        h.continents=b.map;
        h.continents.tick=h.star.tick=t;
        h.star.pressurePa=b.pressurePa;
        h.star.fluxPermille=b.fluxPermille;
        const int mean=history_detail::climate(h,referenceC,b.openingAirMmol,0,0,0,b.residualMilliK,0);
        if (h.clipped) throw std::logic_error("Clipped diagnostic");
        auto& r=h.regional;
        advanceRegional(r,h.continents,t,mean,b.pressurePa,1000,600);
        advanceAtmosphere(h.air,r,h.continents,800,1000);
        advanceOcean(h.ocean,r,h.continents,h.air.windPermille,600);
        for (int i=0;i<32;++i) {
            const int sea=64-std::popcount(b.map.rows[i]);
            const int air=h.air.deltaMilliK[i], ocean=h.ocean.deltaMilliK[i];
            r.landMilliK[i]+=air;
            r.oceanMilliK[i]+=air+ocean;
            r.zonalMilliK[i]+=air+ocean*sea/64;
        }
        measureRegional(r,h.continents,&h.air.moisturePermille);
        if (r.meanMilliK!=mean) throw std::logic_error("Unbalanced transport");
        observeIce(h.ice,r.icePermille,feedback,t);
    }

    // Repeat a fixed boundary on a fresh diagnostic clock, preserving climate memory.
    void restartClock() {
        planet.ice.tick=planet.air.tick=planet.regional.tick=planet.ocean.tick=0;
    }
};
}
