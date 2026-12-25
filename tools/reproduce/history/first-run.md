# First runs and subsequent sensitivity calculations

The [comparison protocol](protocol.json) was frozen in `76150ffe5becfa5e9178cc072cdf57742e08c8d5` before the first runs. Its UTF-8 SHA-256 with LF endings is `05077ba3905dd3967216471b00e3287df5bdb50b058c7fc24c7f5b8b0a618b8c`.

The first solar run had 9,408 rows across Earth, Venus and Mars. Both modes gave SHA-256 `06e0c26d3112e7ad60cc970a84eee94b2d010c99e8e7f8e5a9d721a393f441d8` including the header. Each planet ran dry in `slow`, `median`, `fast`, `steam` and `poor`. Only `sealed` and `rich` retained water. These two scenarios place strong restrictions on the loss process or start with a large reservoir. Neither establishes that the planet followed such a path.

Four additional cases were chosen **after** this result. `trace` limits the hydrogen supply to a small positive fraction. `slow_norm`, `median_norm` and `fast_norm` put the tracks on a common present-day X-ray and EUV scale. Keep them separate from the initial seven even if agreement improves. They are sensitivity checks, with no change to the original comparisons.

The three original orbital prescriptions (`maintained`, `damped`, `no_tides`) miss the respective present-day comparison intervals on all three moons. The extra columns for stronger heat transport and a change of tidal factor probe assumptions. They do not replace the nominal value used in each comparison.
