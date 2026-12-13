# C4 ligand sensitivity · 2026-12-13

Before numerical comparison. This is a dimensioned capacity experiment.
Do not infer missing binding constants, ligands or uptake requirements
from abundance, geological age or modern biological composition.

1. Extract atomic number and symbol directly from the SDK table. Require
   118 unique ordered identities, a status for each, and 13 distinct
   evidence rows (Mo Ni Co Zn Cu Mn Mg Ca Se W V B I). Separate process
   implementation, observation or thermodynamic evidence, and unknowns.
2. Solve equilibrium binding of one hypothetical metal X with independent
   1:1 organic and inorganic ligand pools. Trace stock 1 µmol per 1000 kg
   liquid. Organic and inorganic totals each 0, 0.5 or 2 µmol. Conditional
   association inputs 1e9 and 1e8 kg/mol, with each separately scaled
   by 0.1 and 10. Only these synthetic parameters are used. Compare free
   only and free plus labile inorganic uptake ceilings. No uptake by
   default. Unknown access must remain undefined. Include every combination.
3. Hypothesis: more ligand lowers free X. Increasing inorganic ligand can
   increase availability for a consumer using that complex while reducing
   free-only access. Require nonnegative amounts, closure to 1e-18 mol
   per species and agreement with analytic single-ligand controls.
   Check absent water, total exhaustion, missing parameters and invalid
   inputs. Report both signs and failure cases. No causal redox response
   asserted without actual ligand and phase constraints.
