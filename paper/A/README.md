# Paper A (draft): the GENESIS exoplanet pipeline and its validation

Target: The Planetary Science Journal (AASTeX 6.31), submission ~June 2027
(ROADMAP 2e). Plan and evidence: [docs/validation.md](../../docs/validation.md),
[docs/exoplanet.md](../../docs/exoplanet.md).

- `main.tex` — manuscript (English). Red `[TODO: ...]` marks open items; a blue
  R marks numbers that a pending change (measured XUV, outgassing) will move.
- `refs.bib` — bibliography; entries marked `VERIFY` need their DOI and
  details checked, every entry still needs its title.
- `figures.md` — what each figure shows and which command makes its data.
- `figures/`, `data/` — written by `tools/reproduce/reproduce.sh`; the
  manuscript compiles without them (placeholder boxes).

Build (any TeX Live with AASTeX, or tectonic):

```sh
cd paper/A && tectonic main.tex     # or: latexmk -pdf main.tex
```

GENESIS is an SDK of the AIVERSE engine and has no stand-alone build; the
paper cites AIVERSE and reproduces through the pinned engine commit.
