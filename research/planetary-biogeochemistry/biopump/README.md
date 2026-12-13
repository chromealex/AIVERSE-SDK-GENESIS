# Biological export · C2 and C4

[Original E registration](PROTOCOL.md) · [Extension](SUPPLEMENT.md)
Run from the root of this study. Append --write to each command to
regenerate tables. Python 3.10+ standard library, no network or private paths.

```sh
python3 -B biopump/check.py
python3 -B biopump/supplement.py
```

## Two separate experiments

1. [B and E2](pump.py) assume external particle production explicitly.
   C2's allocator grants two independent tracer requests. Each request is
   n × min(1,50 m / top thickness) × (1 − exp(−rate × dt_years)).
   Repeated calls on coarse layers re-expose a mixed fraction every step.
   Automatically setting this rate from dissolved stocks is prohibited.
   This is a prescribed tracer redistribution. No oxygen, carbon, energy
   or living mass transaction follows from it. Without this forcing, call
   with zero rate or omit. At z ≥ 50 m the surviving fraction is
   exp(−(z−50)/L) when return is enabled, otherwise unity. Each cell
   receives the difference between successive fluxes, with bottom residue
   deposited if capture is active, otherwise dissolved if return is enabled,
   or held as suspended particles. Existing particles remain untouched.
   [E2](conditional.csv) has maximum absolute analytic error below 2e−18 mol
   over 18 rows. Bottom P changes from approximately 9e−30 mol at L=100 m
   to 3.23e−5 mol at L=2000 m. The very small tail loses relative precision.
   [Exponential attenuation](https://doi.org/10.1073/pnas.1415311112)
   motivates this functional form. Its application to P is hypothetical.
   [Opal and organic material differ](https://doi.org/10.1002/2013JC009356).
   The separate assigned lengths are sensitivities. Instantaneous transfer
   neglects transit time, especially problematic in short windows.
2. [Dynamic E](exchange.py) imports the actual C2 solver and its allocator
   copied byte-for-byte from research/living-matter in
   `9868114325e3ab725cc2e2fa2580a069744da47c`.
   [Checksums and tests](check.py) cover both files. C2's stoichiometry
   contract motivates the staged transaction, including exclusive ownership
   of internal reserves. [Living](c2_snapshot/living.py) supplies the
   actual accepted takes, internal storage, mortality and releases. It
   implements no biological Si request. Its C/H/O/N/P subset uses formal
   CO₂, H₂O, O₂, NH₃, H₃PO₄, H₂ and CH₂O equivalents, mmol, with separate
   N and P tags. Prespeciate an accessible allotment before supply. One
   mol corresponds to 1000 mmol. C2 work in J is integrated once per
   interval. Carbon, O₂ or energy must not also be spent by the SDK.
   Every pre-existing layer owns one snapshot. The proposal carries
   case, region and layer, opening time in seconds, duration, body and
   store, chemical stocks and the C2 journal. Confirmation verifies the
   exact opening and recomputes the private proposal, then installs only
   its closing snapshot. No second application of journal deltas.
   Inaccessible or chemically incompatible forms must be held separately.

E clocks use synthetic C2 windows and 31557600 s/yr. The rate 50 m/day
is an assumed [fast-particle scale](https://doi.org/10.1002/lno.12723).
Measured speeds can be [much lower](https://doi.org/10.1016/0198-0149(87)90117-8).
Formation of particles and gravitational transport are distinct.
The E operator sends old particulate matter one layer down with
probability 1−exp(−w dt/dz). In E7/E10, explicit decomposer activity
oxidizes CH₂O + O₂ → CO₂ + H₂O at k=w/L subject to available O₂,
releasing proportional N and P. This gate parameterizes decomposer
activity without population dynamics. Producers and their energy input
are absent in E7. C2 turnover occurs after the opening particle budget.
No dissolved circulation occurs within E. All numerical coefficients
and their domains are the synthetic values from the protocol and C2's
defaults. Physical uncertainties are unknown.

## Findings and limitations

[Dynamic table](dynamic.csv) uses mmol for elemental stocks, integrated
flows and errors, J for work, heat, unused intake and energy errors,
s for time. Fresh is transfer to detritus, sunk tracks passage across
the first interface, returned is remineralized P. These quantities
overlap along the chain and cannot be summed as separate stocks.
Peak absolute atom error 1.82e−12 mmol, energy 7.96e−13 J.
E1 has no uptake. E4 shares 0.02 mmol P as 0.006667 and 0.013333.
After work withdrawal E5 loses the last carrier at 33529950 s.
Restoration does not repopulate the cell. E8 isolates nearly all
0.08 mmol particulate P. Subnormal traces can differ across platforms.
E9 has no new growth, though living matter remains after four years.

[Resolution](resolution.csv) exposes a severe splitting bias. At 1/16 yr
almost the entire E7 pulse exits the surface compartment before
oxidation. With 1, ¼ and 1/16 day over 32 days the maximum surface
P error declines from 0.003075 to 0.000875 and 0.000225 mmol.
The total returned stays near 0.076739 mmol despite this spatial error.
All 0.08 mmol remains particulate with oxygen removed. P0…P4 report
the dissolved increments from top to bottom. [Matched E10](return.csv)
shows negligible uptake response to recycling on the coarse grid.
Both lack of upwelling and unresolved residence time limit interpretation.
Do not infer persistence, origin of organisms or real ocean rates.
