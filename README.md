# Virtual against nested sun shadows, present scene, Mac

Page: `world/` of gh-pages de6c86d4 with bench/delta.tgz of fe8d4089 over it. 1920x1080, headless Chrome (ANGLE Metal) and headless Playwright WebKit. The pictures are scaled to 1280x720.

- `shots/BROWSER-PLACE-nested|virtual.jpg`: standing, the virtual one 3 s after the switch.
- `shots/BROWSER-PLACE-turnN-nested`: the camera turned by N degrees. `turnN-virtual-at-once`: about 60 ms after the turn (plus the time of the screenshot). `turnN-virtual`: 3 s later.
- `not-loaded/`: Chrome, the ground had not loaded yet. Do not compare these.
- `bench-paired.jsonl`: `whole` is the time from the frame callback until the picture is ready (a one pixel read back), median over interleaved bursts; `diffs` are virtual minus nested of each pair; `gpu` is the timer query (Chrome only, it also counts waiting for other work on the video card); `lap` is 4 s of plain running with the numbers of the pages.
- `bench-first-run-chrome-60hz.jsonl`: the unchanged script of the branch, capped at 60 Hz, so `mid` says nothing there. It has `moving` too.

The video card and the processor were busy with other work all the time: compare pairs only, not absolute times. In the `not-loaded` places the standing rows of Chrome were measured before the ground had loaded (`share` near 0).
