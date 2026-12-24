# Page 98913e31 on the Mac, WebKit, 1920x1080

gh-pages ee517e01 with the delta of b6fcd962. Almost all of it was taken beside another bench, so the GPU was busy.

- `shots/`: pages(0) and pages(1); pages(1) right after a turn of 90 degrees and 4 s later; back again, the same two; pages(0) turned. `foot` is a walker 1.7 m above the ground, `above` the orbital camera.
- `states.jsonl`: `_world_pages(-1)` read once at each shot.
- `beside.jsonl`: how much of each run another bench was working.
- `hole/`: the hole in the ground at ground2 (47, 8.5) on foot. `page` is 98913e31 without the flag, `live` is ee517e01 without the delta, `flag` is 98913e31 with `?pages=1`. The moves aside were 20 and 40 m (page), 17 and 32 m (live), not the 5 and 20 m that were asked for.

Seen:

- ground2: the ground at the feet is missing with and without the flag, and on the live page. It does not close in 30 s at share 1. It is not there on every load.
- forest55 from above: small black spots on the slope right after the turn in pages(1), gone 4 s later.
- slab: small stones at the top of the frame are missing in pages(1).
- high700: no false spots; the far forest is darker in pages(1) than in pages(0).

Frame times of this page were not measured: the run was stopped before its first numbers.

Correction (24 December): in the shots on foot the walker was not standing. The script left its last step on, and the walker crept forward at about 4 cm/s. So the `drawn` values above zero on foot in `states.jsonl` (ground2, forest55, slab) say nothing about a standing frame. With the walker really still on the next page, ab425b0c, forest55 on foot has drawn 0 in all 240 frames (`page8/frame.jsonl`); ground2 and slab have not been repeated.
