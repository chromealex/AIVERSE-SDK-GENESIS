#!/usr/bin/env python3
"""Recordings of the teller of the history of the Universe (examples/site/universe-voice.js), read by a synthetic voice of ElevenLabs.

  voice.py --record ru en --takes DIR   reads the lines aloud (paid by the letter; takes already in DIR are not read again) and lays them
  voice.py --lay ru --takes DIR         lays the takes again: longer rests between sentences, even loudness, no silence at the ends, mp3
  voice.py --record ru --only 33 34 ... reads and lays these lines alone, the other recordings stay as they are
  voice.py --check                      every language has every line, and each is over before the next one begins

The words are ours: tools/site/voice/<language>.json, one line for each chapter of universe.js, and titles.json, the two
screens before the film (darken() of explore.js), recorded as t0 and t1. Needs ffmpeg and node. The key is never given
here: the network of the machine adds the header xi-api-key to what goes to api.elevenlabs.io."""
import argparse, array, base64, json, math, re, subprocess, sys, urllib.error, urllib.request
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
WORDS, OUT = Path(__file__).resolve().parent / "voice", ROOT / "examples/site/universe-voice"
LANGS = "ru en es pt fr de zh ja".split()
VOICE, MODEL = "Vl27Cllkuw8BhyPqus2n", "eleven_v4"   # VASKO - Deep, Warm and Pleasant: the owner's choice
WHOLE, REST, FAST = 1.2, .9, 1.12                  # seconds of a rest between sentences and before the next line; a line is never hurried more than FAST
RATE, STEP, LOUD = 44100, 441, 3300                # samples in a second and in one step of 10 ms; loudness of the voiced steps, of 32768


def lines(lang):
    return json.loads((WORDS / f"{lang}.json").read_text(encoding="utf-8"))


def titles(lang):
    return json.loads((WORDS / "titles.json").read_text(encoding="utf-8"))[lang]


def name(i, count):
    """The file of a line: the chapters first, then the titles."""
    return f"{i:02}" if i < count else f"t{i - count}"


def room():
    """Seconds from the cue of each line to the cue of the next; the last one may outlast the picture a little."""
    code = r"""
const fs = require('fs'), C = require('./examples/world/cosmos.js'), { cue, told } = require('./examples/site/universe-voice.js');
const page = fs.readFileSync('examples/site/universe.js', 'utf8'), at = told([...page.matchAll(/^  \[([^',]+), '\w+'/gm)].map(m => { const y = Function('YEAR', 'C', 'return ' + m[1])(3.15576e7, C); return y ? C.second(y) : 0; }));
console.log(JSON.stringify(at.map((_, i) => (i + 1 < at.length ? cue(at, i + 1) : C.END + 1.5) - cue(at, i))));"""
    return json.loads(subprocess.run(["node", "-e", code], cwd=ROOT, check=True, capture_output=True, text=True).stdout)


def length(path):
    return float(subprocess.run(["ffprobe", "-v", "error", "-show_entries", "format=duration", "-of", "csv=p=0", path], check=True, capture_output=True, text=True).stdout)


def ask(lang, i, words, takes):
    """One line read aloud, with the time of every letter. A take that is there already is not paid for twice."""
    to = takes / lang / f"{name(i, len(lines(lang)))}.json"
    if to.exists() and json.loads(to.read_text(encoding="utf-8"))["words"] == words: return
    body = {"text": words, "model_id": MODEL, "language_code": lang, "seed": 43 + i, "voice_settings": {"stability": .5, "similarity_boost": .75}}
    ask = urllib.request.Request(f"https://api.elevenlabs.io/v1/text-to-speech/{VOICE}/with-timestamps?output_format=mp3_44100_128", json.dumps(body).encode(), {"Content-Type": "application/json"})
    try:
        with urllib.request.urlopen(ask, timeout=180) as r: got = json.load(r)
    except urllib.error.HTTPError as e:
        raise SystemExit(f"{lang} {i}: {e.code} {e.read()[:400].decode(errors='replace')}")
    to.parent.mkdir(parents=True, exist_ok=True); to.with_suffix(".mp3").write_bytes(base64.b64decode(got["audio_base64"]))
    to.write_text(json.dumps({"words": words, "letters": got["alignment"]}, ensure_ascii=False), encoding="utf-8")


def rests(words, letters):
    """Places between the sentences of a line: (seconds from, seconds to, share of a whole rest)."""
    text, a, b = "".join(letters["characters"]), letters["character_start_times_seconds"], letters["character_end_times_seconds"]
    if len(text) != len(a): raise SystemExit(f"letters without times: {words}")
    return [(b[m.start() - 1], a[m.end()], .5 if m[0][0] in ":：" else 1) for m in re.finditer(r"[.!?…。！？:：]+[\s»”]*(?=\S)", text) if m.start()]


def lay(lang, takes, only=()):
    """Trims the takes, widens the rests between sentences as far as the chapter allows, evens the loudness, writes mp3."""
    have, out = room() + [30, 30], OUT / lang; count = len(have) - 2; out.mkdir(parents=True, exist_ok=True); sizes, rested = [], []
    index = OUT / "index.json"; all_ = json.loads(index.read_text()) if index.exists() else {}; known_ = all_.get(lang, [])
    for i, words in enumerate(lines(lang) + titles(lang)):
        if only and i not in only:
            if i < count: sizes.append(known_[i])
            continue
        take = takes / lang / f"{name(i, count)}.mp3"; known = json.loads(take.with_suffix(".json").read_text(encoding="utf-8"))
        if known["words"] != words: raise SystemExit(f"{lang} {i}: the take reads other words, record it again")
        raw = array.array("h", subprocess.run(["ffmpeg", "-v", "error", "-i", take, "-ac", "1", "-ar", str(RATE), "-af", "highpass=f=60", "-f", "s16le", "-"], check=True, capture_output=True).stdout)
        loud = [math.sqrt(sum(x * x for x in raw[k:k + STEP]) / STEP) for k in range(0, len(raw) - STEP, STEP)]; quiet = max(loud) * .02
        heard = [k for k, x in enumerate(loud) if x > quiet]; first, last = max(0, heard[0] - 4), min(len(loud), heard[-1] + 14); holes = []
        for a, b, share in rests(words, known["letters"]):
            k = min(range(max(first, int(a * 100) - 8), min(last, int(b * 100) + 9)), key=lambda k: sum(loud[max(0, k - 2):k + 3])); p = q = k
            while p > first and loud[p - 1] <= quiet: p -= 1
            while q < last - 1 and loud[q + 1] <= quiet: q += 1
            holes.append((k, (q - p) / 100, share))
        spare = have[i] - REST - (last - first) / 100; want = [max(0, WHOLE * s - d) for _, d, s in holes]; part = min(1, max(0, spare) / sum(want)) if sum(want) else 0
        line, at = array.array("h"), first
        for (k, _, _), w in zip(holes, want): line += raw[at * STEP:k * STEP]; line.extend([0] * int(w * part * RATE)); at = k
        line += raw[at * STEP:last * STEP]; seconds = len(line) / RATE; hurry = max(1, seconds / (have[i] - .15)); rested += [d + w * part for (_, d, _), w in zip(holes, want)]
        if hurry > FAST: print(f"  {lang} {i} is too long: {seconds:.1f} s for {have[i]:.1f}")
        voiced = [x for x in loud if x > max(loud) * .1]; gain = min(LOUD / math.sqrt(sum(x * x for x in voiced) / len(voiced)), 4)
        chain = (f"atempo={min(hurry, FAST):.4f}," if hurry > 1 else "") + f"volume={gain:.3f},alimiter=limit=0.84:level=0,afade=t=in:d=0.02,areverse,afade=t=in:d=0.08,areverse"; target = out / f"{name(i, count)}.mp3"
        subprocess.run(["ffmpeg", "-v", "error", "-y", "-f", "s16le", "-ar", str(RATE), "-ac", "1", "-i", "-", "-af", chain, "-c:a", "libmp3lame", "-b:a", "64k", "-map_metadata", "-1", target], input=line.tobytes(), check=True)
        if i < count: sizes.append(round(length(target), 2))
    all_[lang] = sizes; index.write_text(json.dumps({l: all_[l] for l in LANGS if l in all_}) + "\n")
    print(f"{lang}: {sum(sizes):.0f} s, rests inside lines {min(rested):.2f} to {max(rested):.2f} s, {sum(p.stat().st_size for p in out.glob('*.mp3')) / 1e6:.1f} MB")


def check():
    bad, have = [], room(); index = json.loads((OUT / "index.json").read_text())
    for l in LANGS:
        if len(lines(l)) != len(have): bad.append(f"{l}: {len(lines(l))} lines of text for {len(have)} chapters")
        if len(index.get(l, [])) != len(have): bad.append(f"{l}: {len(index.get(l, []))} recordings for {len(have)} chapters"); continue
        bad += [f"{l}: no title {k}" for k in (0, 1) if not (OUT / l / f"t{k}.mp3").exists()]
        for i, (d, r) in enumerate(zip(index[l], have)):
            if not (OUT / l / f"{i:02}.mp3").exists(): bad.append(f"{l}: no line {i}")
            if d > r: bad.append(f"{l}: line {i} lasts {d} s, the next one begins after {r:.1f}")
    if bad: sys.exit("\n".join(bad))
    print(f"{len(LANGS)} languages, {len(have)} lines each")


p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
p.add_argument("--record", nargs="+", choices=LANGS, default=[]); p.add_argument("--lay", nargs="+", choices=LANGS, default=[]); p.add_argument("--takes", type=Path); p.add_argument("--only", nargs="+", type=int, default=[]); p.add_argument("--check", action="store_true"); a = p.parse_args()
if (a.record or a.lay) and not a.takes: p.error("--takes: a folder outside the repository for the takes as they came")
if a.record:
    with ThreadPoolExecutor(3) as pool: list(pool.map(lambda job: ask(*job, a.takes), [(l, i, w) for l in a.record for i, w in enumerate(lines(l) + titles(l)) if not a.only or i in a.only]))
for l in a.record + [l for l in a.lay if l not in a.record]: lay(l, a.takes, a.only)
if a.check: check()
