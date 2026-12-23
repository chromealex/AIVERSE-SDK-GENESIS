# Paper A (draft): the GENESIS exoplanet pipeline and its validation

Target: The Planetary Science Journal (AASTeX 6.31), submission ~June 2027
(ROADMAP 2e). Plan and evidence: [docs/validation.md](../../docs/validation.md),
[docs/exoplanet.md](../../docs/exoplanet.md).

- `paperA-draft.pdf` — the compiled draft for reading (rebuilt from `main.tex`
  with the current `figures/`; may lag the source by a commit).
- `main.tex` — manuscript (English). Red `[TODO: ...]` marks open items
  (authors, DOIs, acknowledgments); every number was re-read from `data/`
  on 2026-12-22 (model 9ac275c).
- `refs.bib` — bibliography; `% net` entries were checked online (title,
  journal, DOI), `% src` DOIs are the ones the model cites; cross-check the
  `src` titles against an ADS/Crossref export before submission.
- `figures.md` — what each figure shows and which command makes its data.
- `figures/`, `data/` — written by `tools/reproduce/reproduce.sh`; the
  manuscript compiles without them (placeholder boxes).

Build (any TeX Live with AASTeX, or tectonic):

```sh
cd paper/A && tectonic main.tex     # or: latexmk -pdf main.tex
```

GENESIS is an SDK of the AIVERSE engine and has no stand-alone build; the
paper cites AIVERSE and reproduces through the pinned engine commit.

## Licence

Text, figures and data: [CC BY 4.0](../../LICENSE-CC-BY.txt), the AIVERSE GENESIS SDK authors. Scripts: [Apache-2.0](../../LICENSE-APACHE.txt).
Values taken from other works belong to the sources named in `refs.bib`.
