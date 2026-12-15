# Paper B (draft): probabilistic biosphere timelines

When would life reach each stage on a planet, as probabilities instead of
Earth's dates: a chain of transitions learnt from Earth's record (with and
without observer selection) running on clocks computed for each planet and
star. Target: Astrobiology / International Journal of Astrobiology, after
paper A (science plan: late 2027).

- `main.tex` — manuscript (English, AASTeX layout as paper A). Red
  `[TODO: ...]` marks open items. Every number is read from `data/`.
- `refs.bib` — `% net` entries checked online, `% A` copied from paper A,
  `% unchecked` from memory: check against ADS/Crossref before submission.
- `figures.md` — what each figure shows and which file holds its data.
- `figures/`, `data/` — written by `tools/reproduce/reproduce.sh --paper B`.

Build: `cd paper/B && latexmk -pdf main.tex` (or tectonic). GENESIS is an SDK
of the AIVERSE engine; the paper reproduces through the pinned engine commit.
