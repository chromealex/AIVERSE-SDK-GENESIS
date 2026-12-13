# C3 surface tracer control

[Registration](../SPATIAL.md) · [Balances](balance.csv) · [Experiment](map.py)

![Conditional minus C3 initial forcing with equal water fluxes](map.svg)

Run `python3 -B horizontal/map.py` from the study directory with
both external C3 libraries already built. Add `--write` to regenerate
the table and figure. No new water transport or phase solver.

The grid, geology mask, varying nominal 100 m depth, temperature,
salinity, phase and initial tracers come from the C3 owners
[circulation](../owners/circulation.py) and [transport](../owners/transport.py).
The equal-area rows span uniform increments in sine of latitude.
Native mask cells represent an SDK scenario. No geographical alignment
to the observational sections is claimed.

The uniform control keeps C3's initial 2 and 10 µmol/kg of original
solution everywhere. Some polar cells have subsequently formed ice
during phase diagnosis. With ice excluded, concentrations per kg
liquid therefore range up to 2.00653 and 10.03266 already at opening.
The only added tracer is a passive label of initial liquid mass.
The conditional control adds one hour of the registered B10 magnitudes
to this same state before one hour of C3 advection. Northern wet
cells have a prescribed [tracer export](../biopump/README.md) at
1/yr applied to the upper 50 m. The resulting P and Si reside in a
separate finite particulate pool outside the horizontal flow. In the
south a finite stock of 1 and 100 mol/m² supplies 0.0001 and 0.02
mol/m²/yr of P and Si, respectively, scaled by the equal cell area
and 3600/31557600. This imposed asymmetry is a transport stress
test with unknown physical uncertainty. It does not model actual
northern or southern ecosystems.

Both modes use rotation ratio 1 and wind stress 0.05 Pa. Every face
withdraws a donor parcel through C3. C3's simultaneous commit rejects
overdrafts. The chosen hour passes in both modes. Concentrations
on transported liquid labels are bounded by the initial wet-cell
range within 1e−10 relative tolerance. C3 computes the actual closing
solution mass separately, permitting a phase correction. CSV min/max
values and maximum changes are in µmol/kg. Advective change uses
the passive liquid labels. Phase change compares that result with
actual closing liquid concentrations. The plot uses nmol/kg relative
to the unperturbed control at each time with separate scales for
each sign and element. Do not compare saturation across signs.

There are 1395 wet cells, including 107 with ice, and 1.31451×10¹⁵ kg
gross face throughput. Both numeric modes and reversed face traversal
agree. The largest relative whole-system residual, including finite
inputs and sinks, is 6.29×10⁻¹⁷, normalized to opening dissolved
inventory. The largest one-hour concentration changes from advection
are about 5.19×10⁻⁸ and 2.59×10⁻⁷ µmol/kg, respectively. Their
visual impact is below map resolution. The map mainly shows the
imposed forcing. A one-hour test does not identify a persistent pattern.
