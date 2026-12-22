# genesis_wild on a phone: Galaxy A05s

Frame reports (src/FrameReport.h) of `genesis_wild` on a Samsung Galaxy A05s (SM-A057F, Android 15,
Snapdragon 680: 4x A73 2.4 GHz + 4x A53 1.9 GHz, 4 GB). GPU string from the report:
`GLES3 Adreno (TM) 610 / OpenGL ES 3.2 V@0615.97`. Screen 2400x1080, the engine renders 1200x540.

Engine 7d8b7b3c (the pin), GENESIS main 80f3aec5 plus this branch. Every run: `GENESIS_WILD_SCRIPT=walk`,
`GENESIS_WILD_QUIT_AFTER=900` (60 warm-up frames are not measured), real bodies from a creature cache
baked on a Mac (7 breeds; Android reads the cache and cannot bake). Phone on USB power (charging,
71-74 %), battery 32-33 °C, thermal status 0 (none) before and after every run; the report's
`thermalMax` is 0 everywhere. The four tiers and mobile with the governor off were run twice with the
same results within a few per cent; the files here are the second round.

## Tiers

| tier | CPU ms p50/p95/max | interval ms p50/p95 | hitches | triangles mean / cap | draw calls | sim / collect / submit us | bodies (GPU) | body read / upload ms max | RSS MiB | governor max |
|---|---|---|---|---|---|---|---|---|---|---|
| mobile | 9.8 / 24.2 / 47 | 88.9 / 135.9 | 840 | 83k / 350k | 459 | 143 / 53 / 30 | 0 (0.0 MB) | 300 / 29.5 | 213 | 4 |
| mobile (governor off) | 10.3 / 46.8 / 58 | 127.8 / 195.4 | 840 | 119k / 350k | 483 | 148 / 76 / 72 | 1 (5.8 MB) | 304 / 28.7 | 212 | 0 |
| low | 16.9 / 44.1 / 63 | 181.0 / 250.0 | 840 | 191k / 700k | 797 | 438 / 164 / 40 | 0 (0.0 MB) | 312 / 38.5 | 237 | 4 |
| medium | 8.0 / 8.7 / 47 | 8.1 / 8.8 | 7 | 392k / 1500k | 1080 | 75 / 198 / 226 | 1 (5.8 MB) | 310 / 29.2 | 265 | 1 |
| high | 12.9 / 14.2 / 50 | 13.0 / 14.3 | 13 | 503k / 3000k | 1259 | 228 / 332 / 520 | 2 (10.3 MB) | 294 / 39.9 | 283 | 1 |
| high (governor off) | 13.1 / 14.4 / 59 | 13.2 / 14.8 | 18 | 555k / 3000k | 1263 | 235 / 334 / 578 | 2 (10.3 MB) | 310 / 42.0 | 285 | 0 |

**The medium and high rows are not frame rates a player sees.** With post-processing (PRISMA) on, the
phone's screen does not update: SurfaceFlinger's frame statistics (`dumpsys SurfaceFlinger --timestats`)
count 5 presented frames for a medium run of 900 and of 3000 rendered frames, and screenshots 2 s
apart are byte-identical. `eglSwapBuffers` returns true with the window surface and context current
(checked with a local logging patch of the engine). Without PRISMA (mobile, low) SurfaceFlinger counts
598 presented frames of 600 at 8.2 fps, the same as the report. The fault is in the engine's GLES path
(AIVERSE), not measured further here.

So the real numbers on this phone are the mobile and low rows: **9-11 fps on mobile, 5-6 fps on low**,
GPU-bound (CPU 10-17 ms of a 90-180 ms frame). The governor reaches its last level (4) on both and
helps mobile by about a third (128 -> 89 ms).

## Post-processing A/B (`GENESIS_WILD_POST`)

| run | CPU ms p50/p95/max | interval ms p50/p95 | hitches | triangles mean / cap | draw calls | RSS MiB | governor max |
|---|---|---|---|---|---|---|---|
| mobile, PRISMA on (`ab-mobile-post1`) | 2.5 / 2.7 / 21 | 2.5 / 2.7 | 0 | 122k / 350k | 516 | 234 | 1 |
| mobile, PRISMA on, governor off (`ab-mobile-post1-gov0`) | 2.5 / 2.8 / 19 | 2.5 / 2.8 | 0 | 125k / 350k | 516 | 229 | 0 |
| medium, PRISMA off (`ab-medium-post0`) | 26.1 / 54.9 / 80 | 250.0 / 250.0 | 840 | 259k / 1500k | 905 | 255 | 4 |

Turning PRISMA on makes any tier "fast" (nothing is presented: 29 frames reached the screen in the
governor-off run); turning it off makes medium a 4 fps tier. These runs predate the engine fix below;
without it a report's interval on Android is only valid with post-processing off.

## PRISMA frames with the engine fix (AIVERSE PR 616)

Root cause of the frozen medium/high screens: the PRISMA physical sky pass with god rays took 1.8 s per
frame at Medium on the Adreno 610 (0.9 s at Low). A frame that long trips the GPU fault timer (logcat:
`Adreno-GSL: IOCTL_KGSL_GPU_COMMAND failed: errno 35`); the driver drops the GL context, every later
draw and `eglSwapBuffers` does nothing, and the frame timer measures only the CPU. The fix
(chromealex/AIVERSE#616, not in the pin yet) draws the sky on mobile GPUs without god rays and with at
most the Low budget. Built locally: engine pin 7d8b7b3c plus that change, GENESIS 627daa45 (PR 131).
Same runs as above (walk, 900 frames), the phone on USB power at 100 %, 32-33 °C, thermal status 0.

| run | presented / rendered (SurfaceFlinger) | GPU faults | mean frame ms (frames 150-900) | CPU ms p50/p95 | triangles mean | draw calls | RSS MiB | governor max |
|---|---|---|---|---|---|---|---|---|
| medium (`prisma-medium`) | 898 / 900 | 0 | 573 (1.7 fps) | 26.3 / 55.8 | 258k | 905 | 269 | 4 |
| high (`prisma-high`) | 898 / 900 | 0 | 639 (1.6 fps) | 37.3 / 70.0 | 339k | 1029 | 297 | 4 |
| high, governor off (`prisma-high-gov0`) | 898 / 900 | 0 | 1127 (0.9 fps) | 45.0 / 99.1 | 567k | 1222 | 309 | 0 |
| mobile, PRISMA on (`prisma-mobile-post1`) | 898 / 900 | 0 | 169 (5.9 fps) | 11.1 / 30.7 | 85k | 482 | 229 | 4 |

Every frame now reaches the screen and logcat has no GPU faults. The report's `intervalMs` histogram
stops at 250 ms, so its p50/p95 read 250.0 for medium and high; the mean frame time here is from the
logcat timestamps of the `frame N` lines (150 frames apart). Medium and high are about 0.5-0.6 s per
frame on this GPU: in diagnostic runs (glFinish per pass) the PRISMA HDR scene pass into RGBA16F took
up to about 1 s, a separate cost the fix does not touch. Before the fix, without PRISMA, medium
ran at 250 ms per frame (`ab-medium-post0`). With PRISMA on, mobile goes from an 89 ms p50 (table above) to a 169 ms mean.

## Where medium and high spend the frame: the meadow

Engine 5c337ff1 (the pin, PRISMA fix included), GENESIS main 11cced7b (PR 221: forests through
PlantLife) and this change. Walk script; A/B runs of 300 frames, mean frame ms over frames 150-300
from the logcat `frame N` lines; all 298 of 300 presented, no GPU faults, no other app in front.

| medium, one change (300 frames) | ms per frame |
|---|---|
| as is | 483 |
| PRISMA HDR off (`AIVERSE_HDR=off`) | 483 |
| post-processing off (`GENESIS_WILD_POST=0`) | 485 |
| governor off | 755 |
| grass off (`GENESIS_WILD_GRASS=0`) | 285 |
| trees off (`GENESIS_WILD_TREES=0`) | 418 |
| grass rings 5 -> 3 | 470 |
| grass blades per patch 3072 -> 1024 | 362 |
| render scale 0.5 -> 0.375 / 0.25 (`AIVERSE_RENDER_SCALE`) | 311 / 197 |
| tier low / low at scale 0.375 / mobile / mobile with PRISMA | 160 / 116 / 104 / 137 |

The PRISMA HDR pass is not the cost (the note above that it took up to 1 s came from per-pass
`glFinish` runs and does not survive this A/B): with HDR, without it and without post-processing the
frame is the same. The frame is fill-bound (a quarter of the pixels: 40 % of the time), and the
largest single item is the meadow: about 200 ms of 480. Every tier built it with TerraWeave's Medium
budget, 3072 blades per 5 m patch with three bends, also on phones; fewer rings barely help, fewer
blades near the camera do.

The fix: `quality::Look` carries the meadow's blades and bends (high/ultra/medium 3072 and 3, low
1536 and 2, mobile 1024 and 2), and `quality::profile(tier, device)` gives any phone GPU at most the
mobile meadow (TerraWeave `GrassTier::Mobile`: 1024 blades, 2 bends). Desktops keep their tier's
meadow. `GENESIS_WILD_GRASS_BLADES` / `GENESIS_WILD_GRASS_SEGMENTS` still override it.

900-frame walks, mean frame ms over frames 150-900 (and 150-300 for the A/B window), SurfaceFlinger
presented / rendered, the phone on USB power at 100 %, thermal status 0:

| run | before | after | presented | CPU ms p50/p95 | triangles mean | draw calls | RSS MiB |
|---|---|---|---|---|---|---|---|
| medium (`grass-base-medium`, `grass-fx-medium`) | 573 (485) | 392 (341) | 898 / 900 | 25.3 / 38.4 | 223k | 889 | 240 |
| high (`grass-base-high`, `grass-fx-high`) | 647 (519) | 428 (343) | 898 / 900 | 32.9 / 47.3 | 288k | 994 | 262 |
| high, governor off (`grass-fx-high-gov0`) | 1127 (before PR 221) | 664 | 898 / 900 | 38.5 / 59.4 | 316k | 1168 | 258 |
| low (`grass-fx-low`) | (170) | 161 | 898 / 900 | 19.0 / 29.9 | 176k | 804 | 210 |
| mobile (`grass-fx-mobile`) | (103) | 92 | 898 / 900 | 11.9 / 20.8 | 69k | 460 | 205 |
| mobile, PRISMA on (`grass-fx-mobile-post1`) | 169 (before PR 221) | 164 | 898 / 900 | 13.2 / 23.3 | 73k | 482 | 220 |

Triangles, draw calls, CPU and RSS are the "after" reports'; "before" values in brackets are the
300-frame A/B window. No creature cache was on the phone for these runs (no real bodies). The meadow
on medium before and after, the same spot ~75 s after the start (the walk script off):

![medium before](grass-before-medium.jpg)
![medium after](grass-after-medium.jpg)

Medium and high are a third faster, still 2-3 fps: without any grass the scene is 285 ms on this
GPU. A weak phone should stay on what `quality::pick()` gives it (mobile, ~11 fps here; low ~6 fps):
medium is not affordable on an Adreno 610, and the next costs are fill rate (render scale) and the
lit forest, not post-processing. The first launch after installing an APK compiles shaders for up to
150 s in the first frame; once, that tripped an Android "not responding" dialog during the world
build and the run was discarded.

## Mobile toward 30 fps: the phone pays for every pixel

Galaxy A05s, `mobile`, walk script, 900 frames, mean of frames 300-900 from logcat timestamps.
898 of 900 frames reached the screen in every run, with no GPU faults.

The GPU is the limit. Mid-run it sits at its top clock (1115 MHz) and reports 99 % busy, while the CPU
takes 9-14 ms. The cost is per pixel, not per object:

| A/B (300 frames, governor on) | ms/frame | draw calls |
|---|---|---|
| mobile as before ([ab-fill-m-base](ab-fill-m-base.json)) | 97 | 470 |
| village off (`GENESIS_WILD_REALM=0`) | 97 | 130 |
| forest off ([ab-fill-m-trees0](ab-fill-m-trees0.json)) | 73 | 436 |
| render scale 0.25 ([ab-fill-m-s25](ab-fill-m-s25.json)) | 45 | 487 |
| forest, ground, grass, village, small life off ([ab-fill-m-alloff](ab-fill-m-alloff.json)) | 44 | 18 |
| the same and the sea off ([ab-fill-m-alloff-sea0](ab-fill-m-alloff-sea0.json)) | 17 | 12 |

With 18 draw calls the frame still takes 44 ms: one full-screen layer of the engine's lit shading
(the ground, or the sea's transparent water over it) costs about 27 ms at 1200x540 on an Adreno 610.
Cutting draw calls changes nothing; cutting pixels does.

The change:

- `quality::Look::renderScale` starts entry-level phone GPUs (`gfx::isWeakMobileGpu`) at ¾ of the
  device's resolution.
- On phone GPUs `genesis_wild` lets the engine's `render::QualityGovernor` take resolution steps
  (×0.8, ×⅔) once shadows and lights are already down. The result goes to
  `platform::setRenderScaleFactor`, so with the ¾ start the floor is half: 270 lines on this phone.

| 900 frames | ms/frame | fps | |
|---|---|---|---|
| before ([fps-mobile-before](fps-mobile-before.json)) | 89 | 10.7 | 540 lines |
| governor resolution steps only | 50 | 20 | 360 lines at the end |
| ¾ start + steps ([fps-mobile-after](fps-mobile-after.json)) | 35 | 28.6 | 270 lines at the end |

A longer 2000-frame run of the same build ended at 37.9 fps. The picture is coarser but the same:

![mobile before](fps-mobile-before.jpg)
![mobile after](fps-mobile-after.jpg)

Two possible next steps, both in the engine:

- a cheaper lit path for weak GPUs (terrain, sea);
- dropping NEREID optics on the sea.

The sea alone is ~27 ms of the frame.

## First launch: shader compiles and "not responding"

The first frames compile the programs the scene needs, on the render thread:

| tier | world build | programs | first frame |
|---|---|---|---|
| mobile | ~11 s | 25 in 16.5 s | — |
| medium, fresh install | ~12 s | 50 in 42 s | 46-47 s |
| medium, second launch | ~12 s | 50 in 34 s | 32 s |

At the engine pin the platform reads Android's input queue only between frames. A key pressed during
such a frame stays unanswered, and Android shows "not responding". This was reproduced with a key
every second while medium loaded after a fresh install: 1 ANR.

Engine PR chromealex/AIVERSE#659 (in the pin since `9cca2a4c`) fixes both:

- a watchdog thread finishes input that waits longer than 2 s. The same test gives 0 ANR, and 51
  events were finished during long frames;
- programs are kept as GLES program binaries in the app's files. On later launches, medium loads
  its 50 programs from the cache in 0.5 s (first frame 0.55 s instead of 32-46 s), and mobile its 25
  in 0.4 s instead of 16.5 s.

The very first launch after an install still compiles everything.

On the pin `9cca2a4c` the same phone gives:
- the key test after a fresh install: 0 ANR, with 60 events finished during frames over 2 s;
- a medium relaunch: 57 programs loaded from the cache in 0.8 s;
- mobile, 900 frames: 34 ms per frame (29.1 fps).

### The very first launch: programs built in the background

`genesis_wild` now asks the engine for deferred shader builds and async model pipelines on GLES
(`GENESIS_WILD_ASYNC_SHADERS=0` turns it off). With engine PR chromealex/AIVERSE#660 (in the pin since `339f4f49`) the engine
links programs on a background thread with its own EGL context, while frames keep coming; the
Adreno 610 has no `KHR_parallel_shader_compile`. Without that PR the change only moves the same
compiles to the first draw of each program.

Empty program cache (`AIVERSE_GL_PROGRAM_CACHE` pointed at a new folder, as after an install),
seconds from the app's first log line, 300 frames:

| run | world ready | frame 20 | all programs | longest frame |
|---|---|---|---|---|
| medium, before | 11.7 | 69.9 | 107.7 | 41.1 s |
| medium, 3 build threads¹ | 12.2 | 44.9 | 99.9 | 10.5 s |
| medium, 2 build threads | 11.7 | 39.1 | 95.2 | 7.1 s |
| medium, 1 build thread (default) | 12.0 | 20.9 | 76.5 | 2.7 s |
| medium, relaunch | 11.7 | 22.6 | 58.6 | 2.2 s |
| mobile, before | 12.8 | 37.7 | 37.3 | < 2 s |
| mobile, 1 build thread | 11.4 | 12.5 | 35.1 | < 2 s |
| mobile, relaunch | 11.4 | 14.8 | 26.7 | < 2 s |

"Before" is the same APK with `GENESIS_WILD_ASYNC_SHADERS=0 AIVERSE_GL_BUILD_THREADS=0`. More
threads were slower: a program took 3.2 s on three threads and 1.3-1.5 s on one, and the game thread
stalled for seconds, so the driver serialises them. Programs of animals that come close later are
built when they first appear. The world build (~12 s) still runs before the first frame. Logs and a
summary: [first-launch/](first-launch/).

¹ An earlier build of the same branch with three threads by default; its log was replaced by the one-thread run.

On the pin `339f4f49`, after `adb uninstall` and a new install (the creature cache pushed back, the
default program cache empty), 300 frames, no key test:

| run | world ready | frame 20 | all programs | longest frame | ANR |
|---|---|---|---|---|---|
| medium, first launch | 12.7 | 15.5 | 79.7 | 2.6 s | 0 |
| medium, second launch | 12.3 | 27.5 | 79.4 | 2.8 s | 0 |
| mobile, first launch | 12.2 | 13.9 | 40.9 | < 2 s | 0 |
| mobile, second launch | 12.0 | 14.7 | 26.9 | < 2 s | 0 |

The second medium launch loaded the 27 programs of the first one from the cache in 1.3 s and built 29
more for animals the first run never met, hence its later frame 20. Logs: `first-launch/pin660-*`.

## Other notes

- Body loading: reading a creature GLB from the phone's storage takes about 300 ms on the background
  thread and the upload 25-40 ms on the render thread (one hitch each). Only 1-2 breeds become
  resident on the walk at these tiers.
- RSS stays at 210-285 MiB.
- First frames: the first 60-150 frames take 120-460 ms each (shader compilation on Adreno; see
  [First launch](#first-launch-shader-compiles-and-not-responding)).

## Reproduce

```
AIVERSE_ROOT=<pinned engine> tools/android/wild_apk.sh <build dir>
adb install -r <build dir>/genesis_wild.apk
adb push <creature cache>/. /sdcard/Android/data/com.aiverse.genesis.wild/files/creatures/
tools/android/wild_run.sh <out> mobile GENESIS_QUALITY=mobile GENESIS_WILD_SCRIPT=walk GENESIS_WILD_QUIT_AFTER=900
python3 tools/bench/table.py <out>/*.json
```

The creature cache comes from one desktop run: `GENESIS_SCENE_CACHE=<dir> genesis_wild` with
`GENESIS_WILD_SCRIPT=walk` until the `bake done` lines stop. To check that frames reach the screen,
clear SurfaceFlinger's statistics before a run (`adb shell dumpsys SurfaceFlinger --timestats -enable -clear`)
and compare `totalFrames` of the app's layer after it (`--timestats -dump`) with the frames rendered.
