# Paper B (draft): probabilistic biosphere timelines

When would life reach each stage on a planet, as probabilities instead of
Earth's dates: a chain of transitions learnt from Earth's record (with and
without observer selection) running on clocks computed for each planet and
star. Target: Astrobiology / International Journal of Astrobiology, after
paper A (science plan: late 2027).

- `main.tex` — manuscript (English, AASTeX layout as paper A). Red
  `[TODO: ...]` marks open items. See the figure map for the catalogue and technology inputs.
- `refs.bib` — `% net` entries checked online, `% A` copied from paper A,
  `% unchecked` from memory: check against ADS/Crossref before submission.
- `figures.md` — what each figure shows and which file holds its data.
- The main run writes the figures and their source tables. The sensitivity table has a separate replay described in [figures.md](figures.md).

Build: `cd paper/B && latexmk -pdf main.tex` (or tectonic). GENESIS is an SDK
of the AIVERSE engine; the paper reproduces through the pinned engine commit.

## Licence

Text, figures and data: [CC BY 4.0](../../LICENSE-CC-BY.txt), the AIVERSE GENESIS SDK authors. Scripts: [Apache-2.0](../../LICENSE-APACHE.txt).
Values taken from other works belong to the sources named in `refs.bib`.
