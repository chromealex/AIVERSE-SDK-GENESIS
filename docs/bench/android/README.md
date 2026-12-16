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

## Other notes

- Body loading: reading a creature GLB from the phone's storage takes about 300 ms on the background
  thread and the upload 25-40 ms on the render thread (one hitch each). Only 1-2 breeds become
  resident on the walk at these tiers.
- RSS stays at 210-285 MiB.
- First frames: the first 60-150 frames take 120-460 ms each (shader compilation on Adreno).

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
