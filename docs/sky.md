# Sky and light from the planet

The planet decides what its sky, haze and sunlight look like; the engine draws them.
`src/Sky.h` turns the planet into the optical numbers of the air (integer, presentation
only), `examples/scene/Atmosphere.h` hands them to PRISMA's physical sky
(`render::PhysicalSky`: Rayleigh + Mie single scattering, clouds, the sun disk and
volumetric light shafts through the sun shadow map) and matches the forward renderer's
light to it. Both scenes (`genesis_scene`, `genesis_wild`) use it.

## The air (`genesis::sky::air(environment)`)

| Field | From | Earth |
|---|---|---|
| `starK`, `star` | effective temperature from the red share of the spectrum (`red_permille`, Sun 500); colour from a Planck spectrum through the CIE 1931 observer, linear sRGB relative to the Sun, luminance 1000 | 5772 K, 1000/1000/1000 |
| `densityPermille` | pressure / temperature | 1000 |
| `crossPermille`, `molarMg` | gas mix (O2, CO2 as given, ~0.9 % Ar, N2 the rest): Rayleigh cross sections (CO2 2.48, N2 1.04, O2 0.86, Ar 0.83 x air) and mean molar mass | 1000, 28 958 |
| `rayleighPermille` | density x cross section: surface Rayleigh scattering | 1000 |
| `rayleighHeightM`, `mieHeightM` | scale height RT/(Mg); aerosols at 15 % of it | 8000, 1200 |
| `columnPermille` | Rayleigh optical depth of the whole column | 1000 |
| `vapourPermille` | evaporation from sea and rain, doubling every 10 K | 1000 |
| `dustPermille` | dry bare land, kept aloft by low gravity | 0 |
| `miePermille`, `mieTint` | water haze + dust, thinned in air too rare to carry them; dust's albedo turns the haze orange | 1000, grey |
| `hazeMicroPerM` | ground extinction per metre (shafts, aerial perspective; tuned for a game's visible depth) | 120 |
| `planetRadiusKm` | radius from gravity at Earth's density | 6360 |

Examples (tests/Sky.cpp): a red dwarf (`red_permille` 880) is a 2370 K star whose light
is orange-red; 5 bar of air has a 5x column and twice the haze; 0.3 bar a third of the
column and a dark sky; a CO2 atmosphere scatters 2.4x per molecule and is 1.5x heavier,
so it lies lower; 0.4 g gives a 20 km scale height; a dry 0.38 g world fills its haze with
orange dust; a warm ocean world has four times the vapour.

## In the scene (`Atmosphere.h`)

- **PRISMA physical sky.** `settings(air, environment, latitude)`: Rayleigh and Mie from
  the air, haze for the light shafts (god rays) that the trees' shadows cut, clouds only
  where there is water (coverage from rain and vapour, base lower in humid air), stars and
  moon about the biome's latitude. With an engine that has AIVERSE PR 591 (planet radius,
  scale heights, aerosol albedo in `PhysicalSkySettings`; CMake sets `GENESIS_SKY_PLANET`
  by looking at the header) the planet's own geometry and dust colour go to the pass; on
  older engines the same optical depth goes through Earth's column shape.
- **Forward light.** `light(lighting, air, sunDir)`: the sun's colour is the star's (pulled
  55 % to white in log space, as an adapted eye sees it) times what the air lets through
  at that sun height, so a low sun reddens by the planet's own air; sky ambient follows the
  zenith colour, fog the air light of 30 km of air along the ground, ground bounce the
  sunlight. All are ratios to Earth at a high sun, so Earth keeps the engine's default
  palette. The model is the CPU twin of the pass's clear sky (the engine's
  `render::physicalSkyRadiance` after PR 591).
- **Soft shading.** PRISMA `ambientOcclusion` (medium quality and up) darkens the inside
  of crowns, grass roots and contacts. On by default from the `high` quality profile
  (`GENESIS_WILD_AO=0/1` overrides); it costs about 0.5 ms of GPU on an M3 Ultra at 720p.
  The bands it drew on the ground in cloud captures were a GL ES bug, not the terrain:
  samplers defaulted to `lowp`, so depth came back terraced (AIVERSE PR 593 declares
  `highp`); without that engine fix AO stays off by default on GL backends.
- **PRISMA tier.** `genesis_wild` runs PRISMA at Medium up to the `high` profile and at
  High on `ultra`; `AIVERSE_POSTFX` overrides. Measured on Metal, all post passes together
  take about 1.1 ms of a 4-5 ms GPU frame (bloom 0.4 ms); the frame is bound by
  `main.opaque` (trees and grass, about 85 %). Leaf translucency comes from the engine's
  `foliage` subsurface preset on Terra (Arbor) trees built with organic branches.

Environment: `GENESIS_WILD_SKY=0` keeps the plain background in `genesis_wild`; `GENESIS_SCENE_SKY=1/0`
turns the sky on/off in `genesis_scene` (default on only with PR 591's ground albedo, since its small
arena is seen from above and most of its background lies below the horizon);
`GENESIS_WILD_SUN=x,y,z` sets the sun direction in `genesis_wild`.

## Limits

Single scattering: thick atmospheres (several bar) look darker and redder at the horizon
than multiple scattering would make them; the fog colour therefore uses a 30 km air path.
The Rayleigh spectral shape is the lambda^-4 of any gas; absorbing gases (methane, ozone
bands) and coloured clouds are not modelled. Cloud type does not follow the climate beyond
coverage and height. The physical sky runs on PRISMA's medium/high tiers with HDR; the low
tier keeps the fog-coloured background.
