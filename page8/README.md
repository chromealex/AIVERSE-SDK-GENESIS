# Page ab425b0c on the Mac, WebKit, 1920x1080

gh-pages da094127 with the delta of f91c97de. **Preliminary: other programs were using the GPU. Both runs are to be repeated on a free one.**

On foot, standing still. Six alternating rounds of 40 frames for each mode, 10 s of waiting before pages(1). Medians in ms, CPU in brackets; the last column is the median of the differences by round.

| place | no flag | pages(0) | pages(1) | pages(1) - pages(0) |
|---|---|---|---|---|
| mara | 29 (23) | 31 (28) | 34 (31) | +2 (+2) |
| forest55 | 36 (28) | 41 (32) | 44 (35) | +6 (+3) |

- pages(1), all 240 frames in both places: missing 0, drawn 0, changed 0.
- forest55 ran beside other benches: the GPU was 77-99 % busy while this page was held, and the rounds differ from -1 to +8 ms. Its difference is not a finding yet.
- mara: 0-72 % busy between the rounds, source unknown; the rounds differ from +1 to +4 ms.

`frame.jsonl`: whole frame, CPU, 95th percentiles, differences by round, load of the GPU while the page was held (`foreignUtil`), counters of `_world_pages(-1)`. `beside.jsonl`: load average during each run.

Not done yet: the repeat of both, slab in both modes, walking, Chrome, the exact check of the hole at ground2.
