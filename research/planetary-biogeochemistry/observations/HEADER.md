# Header-only amendment before any row evaluation

The archived Exchange headers for 40994 and 42947 omit CTDPRS_FLAG_W.
Under the initial protocol this would yield zero eligible rows on both
new sections. Before parsing a single data row, replace the pressure-flag
requirement **only for these two files** with the existing numeric pressure
domain check. Do not invent a pressure quality code. Record absent pressure
flags as blank. For 44969 keep the flag-2 pressure check. The bottle and
both chemical flags must still equal 2 on every section. Retain the same
source files, tests, thresholds, bands and common support for all models.
Pressure QC differences limit inter-section comparisons.

Original files, in order 40994, 42947 and 44969, SHA-256

    ad7b4ca0e19523a0859b04730b1445a059aca89043939fbad5d9aa905211b4bf
    38e0394ad012dd1b6469c406048479a6f75894451ab2c7867f697aa66f4f08a2
    c2de6bf24581f6991b68fd64cb551f7f30cbb0d595e55073b5803ca0e547b0ea
