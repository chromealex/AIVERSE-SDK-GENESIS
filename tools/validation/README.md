# Validation tools

Scripts that made the generated headers `src/ExoplanetOpacity.h` (correlated-k and CIA
tables), `src/ExoplanetPairs.h` (N2/H2/CO2-H2/CO2-CH4 pairs, `cia_pairs.py`) and `src/ExoplanetReference.h` (line-by-line emission), and the profile dump
`genesis_column` (`ColumnDump.cpp`), the Venus acid-cloud tables `src/ExoplanetCloud.h` (`venus_clouds.py`), and the cosmic-shoreline fit with leave-one-out
`genesis_shoreline` (`Shoreline.cpp`, sample in `src/ExoplanetShoreline.h`). See [docs/validation.md](../../docs/validation.md)
for what they check and how to run them.
