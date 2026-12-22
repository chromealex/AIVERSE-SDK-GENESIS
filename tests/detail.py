"""The line about details still loading (examples/atlas/detail.js): its words in every language and what it tells.

    python3 tests/detail.py
"""
import json
import re
import shutil
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
PAGE = ROOT / "examples/atlas/detail.js"
LOGIC = """
globalThis.window = globalThis;
const D = require(process.argv[1]), is = (a, b, what) => { if (JSON.stringify(a) !== JSON.stringify(b)) { console.error(what, a, b); process.exit(1); } };
const globe = (o, s = {}) => ({ frames: 1, pending: 0, sharpness: 1, ...o, state: () => ({ lat: 1, lon: 2, distance: 300, orbit: false, ...s }) });
is(D.read(null, {}), null, "no view"); is(D.read(globe({}), {}), null, "a finished picture");
is(D.read({ stage: globe({}), state: globe({}).state }, {}), null, "a finished planet of the Solar System");
// The first look after the camera moved still has the numbers of the old place; from the next frame a camera at rest only gains.
const m = {}, v = globe({ pending: 5, sharpness: .9 }), share = () => D.read(v, m).share;
is(share(), 0, "old numbers"); v.frames = 2; v.sharpness = .4; is(share(), .4, "sharpness"); v.sharpness = .3; is(share(), .4, "never back"); v.sharpness = 1; is(share(), .99, "not whole while tiles are missing"); v.pending = 0; is(D.read(v, m), null, "done");
is(D.read({ loading: { share: .5, lost: true } }, {}), { share: .5, lost: true }, "a view that answers itself"); is(D.read({ loading: null }, {}), null, "and has finished");
// Files: counted from fetch() to the last byte, only pictures and models, each group from zero.
let told; const win = { document: { baseURI: "http://x/" }, setTimeout: f => f(), fetch: () => Promise.resolve(1), PerformanceObserver: class { constructor(f) { told = f; } observe() {} } }, came = u => told({ getEntries: () => [{ name: "http://x/" + u }] });
D.watch(win); D.watch(win); is(D.arriving(win), null, "nothing asked"); win.fetch("a.json"); is(D.arriving(win), null, "tables do not count");
win.fetch("a.webp?v=1"); win.fetch("b.bin"); is(D.arriving(win), { share: 0 }, "two asked"); came("b.bin"); is(D.arriving(win), { share: .5 }, "one came"); came("a.webp?v=1"); is(D.arriving(win), null, "both came");
win.fetch("c.glb"); is(D.arriving(win), { share: 0 }, "a new group");
"""


def main():
    keys = set(re.findall(r"'([А-Яа-яё][^'\n]*)'", PAGE.read_text(encoding="utf-8")))
    assert len(keys) == 3, keys
    for lang in sorted((ROOT / "examples/atlas/lang").glob("*.js")):
        have = {json.loads(k) for k in re.findall(r'^("(?:[^"\\]|\\.)*"):"', lang.read_text(encoding="utf-8"), re.M)}
        assert not keys - have, (lang.name, sorted(keys - have))
    node = shutil.which("node")
    if not node:
        print("words checked; the rest needs node")
        return 77
    subprocess.run([node, "-e", LOGIC, str(PAGE)], check=True)
    print("words in every language, the line tells the truth")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
