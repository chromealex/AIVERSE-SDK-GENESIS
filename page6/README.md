Page 833bab6d (gh-pages 779e9b2c + bench/delta.tgz of e54395df) on a Mac, 1920x1080, headless.
frame.jsonl: the frame in three ways, taken in turn: plain (no ?pages=1), pages(0), pages(1) standing, 10 s after it is switched on. Six rounds of 40 frames each.
whole: a whole frame with a forced wait for the GPU, ms, median; cpu: the script time. The lines with "standing": medians and maxima of the page counters over the 240 frames of pages(1).
beside.jsonl: how many of the 5-second samples of a run saw another bench on the same Mac.
