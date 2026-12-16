# Reproducing the papers

For the optional [Solar System histories](system-history.md), run
`tools/reproduce/history/report.py` separately. The paper commands below
use their original data paths.

GENESIS is an SDK of the AIVERSE engine, and its science is reproduced the same
way it is used: by building the plugin against the engine. There is no separate
build without AIVERSE. One script does everything, from an empty machine to the
figures of paper A (the exoplanet model and its validation, ROADMAP 2e,
[docs/validation.md](validation.md)) and paper B (probabilistic biosphere
timelines, `src/ExoplanetBiosphere.h`, [paper/B](../paper/B/README.md)).

```sh
pip install -r tools/reproduce/requirements.txt
tools/reproduce/reproduce.sh                  # whole CTest, both numeric modes, then figures
tools/reproduce/reproduce.sh --tests science  # only the exoplanet tests (faster)
tools/reproduce/reproduce.sh --tests none     # figures only
tools/reproduce/reproduce.sh --paper B        # only paper B (A, B or all; default all)
```

What it does:

1. fetches AIVERSE at the revision pinned in [AGENTS.md](../AGENTS.md) into
   `REPRODUCE_ROOT` (default `~/.cache/genesis-reproduce`), or checks that an
   existing `AIVERSE_ROOT` is at that revision and stops if it is not;
2. builds GENESIS in both numeric modes (`*_0` deterministic fixed point, `*_1` float);
3. runs CTest: every `*_0`/`*_1` test and the `*_parity` checks that compare the two
   modes byte for byte, including `exoplanet_validation_0/1` (every row of
   docs/validation.md is asserted there);
4. writes the data of every figure with `genesis_paper0` and `genesis_paper1`
   (`tools/reproduce/PaperData.cpp`, the same headers the plugin ships) and stops if
   the two modes differ by a byte;
5. draws the figures with `tools/reproduce/figures.py` (matplotlib, pinned).

Output, in the checkout:

| Path | What |
|---|---|
| `paper/A/data/figN-*.csv` | the numbers behind each figure |
| `paper/A/figures/figN-*.pdf`, `.png` | the figures (PDF without a creation date: same data, same bytes) |
| `paper/A/data/provenance.txt` | GENESIS and AIVERSE commits, compiler, CTest summary |

| Figure | Data | From |
|---|---|---|
| fig2-validation | every validation row with its band | `validation::rows` |
| fig3-lbl-olr | column OLR vs PyRADS line by line, 85 airs | `reference::cases`, `column::olr` |
| fig4-shortwave-teff | Bond albedo at 288 K vs stellar Teff: clear, Earth's clouds, locked deck; derived twin | `column::reflect`, `derive` |
| fig5-locked-clouds | albedo of a locked aqua planet vs flux, SAM/CAM3/ExoCAM points | `validation::detail::sweepSam` |
| fig6-hz-edges | Kopparapu et al. 2014 edges vs the column's own, flux where the twin freezes | `validation::detail::columnInner/columnOuter/modelOuter` |
| fig7-shoreline | calibration bodies, escape velocity vs cumulative XUV, fitted line, leave-one-out | `shoreline::bodies`, `shoreline::best` |
| fig8-verdicts | climate and stage shares within the catalogue errors, 15 planets | `uncertainty::run` (skipped where the checkout has no `ExoplanetUncertainty.h`) |
| fig9-timelines | stage of life of each catalogue planet from 0.5 to 20 Gyr, measured age | `derive` with `atAgeGyr` |

fig1 (the pipeline diagram) is drawn by hand for the manuscript.

Paper B (`genesis_paperb0/1`, `tools/reproduce/PaperB.cpp`, drawn by
`tools/reproduce/figures_b.py`) writes `paper/B/data` and `paper/B/figures`
the same way, also checked byte for byte between the modes (~2 min per mode):

| Figure | Data | From |
|---|---|---|
| fig1-waits | posterior expected waits per chance step, gated vs hard | `biosphere::defaultPosterior` |
| fig2-earth | Earth: P(step by age), with the record and the window | `biosphere::predict` on `earthTrack()` |
| fig3-holdout | each chance step predicted from the other four | `biosphere::leaveOneOut` |
| fig4-planets | catalogue planets at their measured age | `biosphere::track`, `predict` |
| fig5-stars | Earth twin around 0.1-1.2 M_sun stars | `biosphere::track` of a twin |
| tab1-prior | Earth vs the prior's slowest wait | `biosphere::posterior` with `slowestGyr` |

## In a container

```sh
docker build -f tools/reproduce/Dockerfile -t genesis-reproduce .
docker run --rm -v "$PWD/paper:/genesis/paper" genesis-reproduce --tests science
```

The image (Ubuntu 24.04, the CI toolchain) fetches the pinned engine when it is
built, so a saved image reruns everything offline.

## Citing

[CITATION.cff](../CITATION.cff) cites GENESIS and, as a reference, the AIVERSE
engine at the pinned revision. [.zenodo.json](../.zenodo.json) holds the metadata
for a Zenodo archive; a DOI is minted only when a release is published, which has
not been done yet.
