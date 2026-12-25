// GPU-TWIN: exempt — configuration for the native PRISMA physical sky.
#pragma once
#include "engine/render/PhysicalSky.h"

namespace lunar::flight {
inline aiverse::render::PhysicalSkySettings lunarSky(double latitudeRadians,double units,bool visible) {
    aiverse::render::PhysicalSkySettings s;
    s.enabled=visible;
    s.metersPerUnit=float(1./units);
    s.planetRadius=1737400;
    s.latitude=float(latitudeRadians*57.29577951308232);
    s.north=180; // east is +X and south is +Z in the landing frame
    // PRISMA retains a positive integration shell. Zero optical coefficients
    // keep the vacuum transparent. Actual lunar relief writes scene depth.
    s.atmosphereHeight=1000;
    s.rayleighHeight=100;
    s.mieHeight=10;
    s.rayleigh=s.mie=s.haze=s.extinction=s.coverage=0;
    s.clouds=s.godRays=s.moon=false;
    s.nightGlow=0;
    s.groundAlbedo={0,0,0};
    s.stars=true;
    s.twinkle=0;
    s.starBrightness=.045f;
    s.starDensity=.21f;
    s.milkyWay=.035f;
    return s;
}
}
