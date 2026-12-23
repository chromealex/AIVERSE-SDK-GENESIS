Page 57d3d92b (gh-pages 738b49a7 + bench/delta.tgz) on a Mac, 1920x1080, headless.
frame.jsonl: the frame in three ways, taken in turn: plain (no ?pages=1), pages(0), pages(1) standing, 5 s after it is switched on. Six rounds of 40 frames each.
whole: a whole frame with a forced wait for the GPU, ms, median (whole10: the 10th percentile); cpu: the script time; gpu: a timer query, Chrome only.
beside.jsonl: how many of the 5-second samples of a run saw another bench at work on the same Mac. All frame runs were beside one: read the differences between the ways, not the absolute times.
