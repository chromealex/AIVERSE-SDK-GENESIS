# C4 · Forms, complexes and mechanism-specific access

[Protocol](PROTOCOL.md) · [SDK registry](registry.csv) · [13 priorities](evidence.csv) · [Conditional ligand experiment](ligands.csv)

## Scope of evidence

The 118 rows come from [ElementData.h](../../../src/ElementData.h).
Their equilibrium counts use the element tags of all 946 indexed entries
in [SpeciationData.h](../../../src/SpeciationData.h), which includes
MINTEQ and LLNL source hashes. Each multielement reaction contributes
to several element counts. Counts describe database coverage. They do
not determine applicable temperature, salinity, kinetics or the active
reaction set. No database constant was used for the ligand experiment.

The dynamicScope column refers to this stage, including the independent
[carbon control](../carbon/README.md). Al is a boundary assumption and
the H and O labels represent equivalents, not full solvent budgets. The
evidenceStatus column assigns the 13 priority elements to the external
evidence table, even when a separate model already uses the element
(e.g. Ca). Nine other elements have explicit process controls or
boundaries. For 46 others only SDK thermodynamic coverage is recorded.
The remaining 50 lack sufficient reviewed evidence here. No claim is
made that they lack data in the literature. Most elements are outside
the dynamic scenario. The previous ten-element accounting fixture and
its [source register](../../ocean-nutrients/TRACE.md) remain unchanged.

Each priority entry distinguishes dissolved species, potential hosts,
ligand or surface interaction, redox sensitivity, and an unresolved
source of uncertainty. Geological release and particle retention are
separate terms. These are hypotheses informed by experiments and marine
observations. The accessible fraction is unknown without a specified
consumer and local composition. Mg and Ca are major ions in standard
seawater. Borate alkalinity already belongs to the SDK solver. No second
boron term is applied. A correlation with an oxidation proxy alone
cannot specify these inventories. For instance, oxidizing a reduced
V-bearing solid can preserve a solid-associated fraction, whereas
reductive oxide loss can release previously scavenged metals.

### Sources

RIVER, REDOX, CLAY, PERU, LIGAND, COBALT, ZINC, PARTICLE, MG and MAJOR
denote the [earlier C4 source keys](../../ocean-nutrients/TRACE.md).
Additional references below are qualitative, with no imported raw data,
equilibrium constants or assigned quotas.

* IONS — sulfate pairs in the SDK database and
  [boric acid in synthetic seawater](https://www.sciencedirect.com/science/article/pii/0304420373900121).
* PYR — [abiotic Ni incorporation in pyrite experiments](https://www.sciencedirect.com/science/article/pii/S0031018225006510).
* SE — [selenium observations and cycle model](https://doi.org/10.1029/2018GB006029).
* VAN — [V accumulation in carbonaceous deposits](https://doi.org/10.1016/0009-2541(91)90083-4).
  RUST — [synthetic seawater exposure of V-bearing green rust](https://www.sciencedirect.com/science/article/pii/S0016703723003873).
* BORON — [clay adsorption, weathering and marine boron budget](https://doi.org/10.1029/2024GC011911).
* IODINE — [Indian and Southern Ocean iodine measurements](https://doi.org/10.3389/fmars.2020.00621).
  ISED — [early diagenetic iodine release](https://doi.org/10.1029/2023GB007919).

## Conditional ligand experiment

One hypothetical dissolved X competes for two finite ligand classes
through X + Lᵢ ⇌ XLᵢ. Conditional association
Kᵢ = [XLᵢ] / ([X][Lᵢ]) in kg solution/mol assumes a fixed medium and
a single binding site per ligand. For discussion of variable effective
constants see the [seawater complexation review](https://www.sciencedirect.com/science/article/pii/0003267094850674).
Let M be liquid kg, f free mol X and Lᵢ total mol of sites. Then

    boundᵢ = Lᵢ Kᵢ f / (M + Kᵢ f)
    f + Σ boundᵢ = total dissolved X

The left side increases strictly with f. Bisection brackets the solution
between zero and dissolved X. Free sites equal Lᵢ − boundᵢ. For a single
ligand, the smaller physical root of the binding quadratic verifies the
solver. Missing inputs or zero liquid give an undefined result. The
experiment uses 1 µmol X per 1000 kg, 0, 0.5 or 2 µmol each of organic
and inorganic sites, Korg = 10⁹ and Kinorg = 10⁸ kg/mol, independently
scaled by 0.1 and 10. Values deliberately span weak to substantial
binding near the selected concentration. All are synthetic assumptions,
with unknown uncertainty, for these controls only. No ion, epoch, planet
or uptake mechanism is assigned these values.

A group can ask for free X alone or for free plus labile inorganic X.
The general assay ceiling is the sum of each form times its supplied
accessible fraction in [0,1]. Missing access gives unknown. No uptake
is executed. Forms partition a single dissolved stock. Multiple groups
must share each form by one transaction before re-equilibration. A
kinetic availability calculation would additionally require rates,
carrier specificity and a time interval.

At the central constants with 2 µmol organic sites, adding 2 µmol
inorganic sites reduced free X from 41.42% to 37.82% but raised
free-plus-inorganic access from 41.42% to 45.11%. The two definitions
therefore give opposing availability changes for identical total X.
With no organic sites the second ceiling remains 100%. The largest
absolute residual across all 45 combinations was 2.12e−22 mol.
This demonstrates a structural ambiguity. Real sign and magnitude
remain undetermined without site inventories, speciation and uptake data.

From the SDK root run

```sh
python3 -B research/planetary-biogeochemistry/trace/binding.py
python3 -B research/planetary-biogeochemistry/trace/test_trace.py
```

Append `--write` to the first command only to regenerate the two tables.
