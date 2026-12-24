#!/usr/bin/env python3
"""Recordings of the teller of the history of the Universe (examples/site/universe-voice.js) out of long takes.

  voice.py --text ru                 the text to be read in one take, with a pause between the lines
  voice.py --cut ru take.mp3         the take cut at its pauses into 43 lines: even loudness, no silence at the ends, mp3
  voice.py --check                   every language has every line, and each is over before the next one begins

The words are ours: tools/site/voice/<language>.json, one line for each chapter of universe.js. Needs ffmpeg and node."""
import argparse, json, re, subprocess, sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
WORDS, OUT = Path(__file__).resolve().parent / "voice", ROOT / "examples/site/universe-voice"
LANGS = "ru en es pt fr de zh ja".split()
PAUSE, FAST = 1.5, 1.12                            # seconds between lines of a take; a line is never hurried more than this


def lines(lang):
    return json.loads((WORDS / f"{lang}.json").read_text(encoding="utf-8"))


def room():
    """Seconds from the cue of each line to the cue of the next; the last one may outlast the picture a little."""
    code = r"""
const fs = require('fs'), C = require('./examples/world/cosmos.js'), { cue } = require('./examples/site/universe-voice.js');
const page = fs.readFileSync('examples/site/universe.js', 'utf8'), at = [...page.matchAll(/^  \[([^',]+), '\w+'/gm)].map(m => { const y = Function('YEAR', 'C', 'return ' + m[1])(3.15576e7, C); return y ? C.second(y) : 0; });
console.log(JSON.stringify(at.map((_, i) => (i + 1 < at.length ? cue(at, i + 1) : C.END + 1.5) - cue(at, i))));"""
    return json.loads(subprocess.run(["node", "-e", code], cwd=ROOT, check=True, capture_output=True, text=True).stdout)


def length(path):
    return float(subprocess.run(["ffprobe", "-v", "error", "-show_entries", "format=duration", "-of", "csv=p=0", path], check=True, capture_output=True, text=True).stdout)


def spans(take, count):
    """The lines lie between the count - 1 longest silences of the take."""
    log = subprocess.run(["ffmpeg", "-hide_banner", "-nostats", "-i", take, "-af", "silencedetect=noise=-42dB:d=0.3", "-f", "null", "-"], check=True, capture_output=True, text=True).stderr
    a, b = [float(x) for x in re.findall(r"silence_start: (-?[\d.]+)", log)], [float(x) for x in re.findall(r"silence_end: ([\d.]+)", log)]
    end = length(take); holes = list(zip(a, b + [end])); first = holes.pop(0)[1] if holes and holes[0][0] < .05 else 0; last = holes.pop()[0] if holes and holes[-1][1] > end - .05 else end
    holes.sort(key=lambda h: h[0] - h[1]); cut, kept = sorted(holes[:count - 1]), holes[count - 1:]
    if len(cut) < count - 1: sys.exit(f"{take}: only {len(cut) + 1} lines are heard, {count} are wanted")
    print("shortest pause between lines %.2f s, longest inside one %.2f s" % (min(b - a for a, b in cut), max([b - a for a, b in kept] or [0])))
    return list(zip([first] + [h[1] for h in cut], [h[0] for h in cut] + [last]))


def cut(lang, take):
    words, have, out = lines(lang), room(), OUT / lang; out.mkdir(parents=True, exist_ok=True); sizes = []; parts = spans(take, len(words)); pace = sorted(len(w) / (b - a) for w, (a, b) in zip(words, parts))[len(words) // 2]
    for i, (a, b) in enumerate(parts):
        a, b = max(0, a - .04), b + .14; speed = max(1, (b - a) / (have[i] - .15)); odd = len(words[i]) / (b - a) / pace
        if speed > FAST: print(f"  line {i} is too long: {b - a:.1f} s for {have[i]:.1f}")
        if not .55 < odd < 1.7: print(f"  line {i} is read at {odd:.2f} of the usual pace, listen to it")
        target = out / f"{i:02}.mp3"; chain = f"atempo={min(speed, FAST):.4f}," if speed > 1 else ""
        subprocess.run(["ffmpeg", "-v", "error", "-y", "-ss", f"{a:.3f}", "-t", f"{b - a:.3f}", "-i", take, "-af", chain + "highpass=f=60,afade=t=in:d=0.02,areverse,afade=t=in:d=0.08,areverse", "-ac", "1", "-ar", "44100", "-c:a", "libmp3lame", "-b:a", "64k", "-map_metadata", "-1", target], check=True)
        sizes.append(round(length(target), 2))
    index = OUT / "index.json"; all_ = json.loads(index.read_text()) if index.exists() else {}; all_[lang] = sizes; index.write_text(json.dumps({l: all_[l] for l in LANGS if l in all_}) + "\n")
    print(f"{lang}: {sum(sizes):.0f} s of speech, {sum(p.stat().st_size for p in out.glob('*.mp3')) / 1e6:.1f} MB")


def check():
    bad, have = [], room(); index = json.loads((OUT / "index.json").read_text())
    for l in LANGS:
        if len(lines(l)) != len(have): bad.append(f"{l}: {len(lines(l))} lines of text for {len(have)} chapters")
        if len(index.get(l, [])) != len(have): bad.append(f"{l}: {len(index.get(l, []))} recordings for {len(have)} chapters"); continue
        for i, (d, r) in enumerate(zip(index[l], have)):
            if not (OUT / l / f"{i:02}.mp3").exists(): bad.append(f"{l}: no line {i}")
            if d > r: bad.append(f"{l}: line {i} lasts {d} s, the next one begins after {r:.1f}")
    if bad: sys.exit("\n".join(bad))
    print(f"{len(LANGS)} languages, {len(have)} lines each")


p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
p.add_argument("--text", choices=LANGS); p.add_argument("--cut", nargs=2, metavar=("LANG", "TAKE")); p.add_argument("--check", action="store_true"); a = p.parse_args()
if a.text: print(f' <break time="{PAUSE}s" />\n'.join(lines(a.text)))
if a.cut: cut(*a.cut)
if a.check: check()
