"""The address of the site as a link to a place (examples/site/address.js): what is written is read back, broken links do no harm."""
import pathlib
import shutil
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
JS = r"""
global.window = global; require(process.argv[1]); const A = window.GenesisAddress, ok = (x, t) => { if (!x) { console.error('FAIL ' + t); process.exitCode = 1; } }, near = (a, b, e) => Math.abs(a - b) <= e;
const R = 6.371e6, p = { lat: 48.85837009, lon: 2.29448104, distance: 1.7, tilt: 92.34, heading: -12.34, way: 'w', radius: R, sun: { lat: -23.42, lon: 14.26, real: true }, year: 90, age: 3.25 };
const t = A.write('earth', p), q = A.read(t); ok(q.id === 'earth' && q.place, t); const b = q.place;
ok(near(b.lat, p.lat, 1e-8) && near(b.lon, p.lon, 1e-8), 'a step on the ground is told'); ok(near(b.tilt, 92.3, .01) && near(b.heading, -12.3, .01) && b.way === 'w' && b.distance === 1.7, 'look');
ok(near(b.sun.lat, -23.4, .01) && near(b.sun.lon, 14.3, .01) && b.year === 90 && b.age === 3.25, 'light, year, age'); ok(t.length < 90 && !/[^\w@~.,-]/.test(t), 'short, and nothing a messenger would cut: ' + t);
for (const d of [.01, 3, 812.5, 4e4, 2.1e7, 1.5e12, 9e19]) { const w = A.write('mars', { ...p, way: '', distance: d, lat: 1e-9, lon: -179.9999999 }), r = A.read(w).place; ok(r && near(r.distance / d, 1, 1e-3) && !/e/.test(w.slice(5)), w); ok(Math.abs(Math.abs(r.lon) - 180) * 1.1e5 <= Math.max(d * 1e-3, .02), 'place ' + w); }
ok(A.read('mars@18.65,226.2,3500,60,120').place.heading === 120, 'links of before'); ok(A.read('mars@1,2,3').place.tilt === 0, 'the shortest');
for (const bad of ['mars@', 'mars@x', 'mars@99,0,5', 'mars@1,2,0', 'mars@1,2,-4', 'mars@1,2', 'mars@1,2,3,4,5,6', 'mars@1,2,3,999,0', 'mars@NaN,1,2', 'mars@1e5,1,2']) ok(A.read(bad).id === 'mars' && A.read(bad).place === null, bad);
const odd = A.read('mars@1,2,3,4,5~7~zz~~s1~s999,1~fff~i~p1~y~a-3~u').place; ok(odd && odd.way === 'u' && !odd.sun && odd.year === undefined && odd.age === undefined && !odd.own, 'unknown letters are passed over'); ok(A.read('mars').place === null, 'no place');
ok(A.same(p, { ...p, sun: { ...p.sun, lon: 14.9 } }) && !A.same(p, { ...p, sun: { ...p.sun, lon: 40 } }) && !A.same(p, { ...p, lat: 49 }) && !A.same(p, { ...p, heading: 5 }) && !A.same(null, null), 'same');
ok(A.write('x', { ...p, own: [2, 91000000.1234, -3.21] }).includes('~p2,91000000,-3.21') && A.read(A.write('x', { ...p, own: [1, -3, 4.5] })).place.own.join() === '1,-3,4.5', 'numbers of the viewer');
const o = A.own('mine=zAb-_9/' + A.write('p2', p)); ok(o.code === 'zAb-_9' && o.id === 'my-p2' && o.place.way === 'w' && o.place.age === 3.25 && near(o.place.lat, p.lat, 1e-8), 'a place in a system of somebody');
for (const [t, code, id, place] of [['mine=zAb', 'zAb', 'my-star', 0], ['mine=zAb/', 'zAb', 'my-star', 0], ['mine=zAb/m12', 'zAb', 'my-m12', 0], ['mine=zAb/p2@99,0,5', 'zAb', 'my-p2', 0], ['mine=zAb/x"><b>@1,2,3', 'zAb', 'my-star', 0], ['my-p3', '', 'my-p3', 0], ['my-star', '', 'my-star', 0], ['my-p3@1,2,3', '', 'my-p3', 1]]) { const q = A.own(t); ok(q.code === code && q.id === id && !!q.place === !!place, t + ': ' + JSON.stringify(q)); }
// A made world in its past: the age, then low over it, where its ground is made and the plates carry the camera, and only then the place. Far away or over molten ground there is nothing to wait for.
const past = async (end, distance) => { const log = [], v = { aged: null, barred: null, year: null, state: () => ({ body: 'my-p2', radius: 6e6, tilt: 0, heading: 0 }), go: q => { log.push('go ' + q.distance); if (v.barred === 'soon' && q.distance <= 6e6) setTimeout(() => { log.push('plates'); v.barred = null; }, 300); } };
  window.GenesisEpochs = { world: null, set: a => { log.push('age ' + a); v.barred = 'load'; setTimeout(() => { v.aged = 'my-p2'; v.barred = end; }, 200); } }; setTimeout(() => { window.GenesisEpochs.world = { id: 'my-p2' }; }, 60);
  await A.dress({ view: v }, { lat: 1, lon: 2, distance, tilt: 3, heading: 0, way: '', age: 1.5 }); return log.join(); };
(async () => { for (const [end, distance, must] of [['soon', 500, 'age 1.5,go 6000000,plates,go 500'], ['soon', 5e7, 'age 1.5,go 50000000'], ['melt', 500, 'age 1.5,go 500']]) { const l = await past(end, distance); ok(l === must, 'the past of a made world: ' + l); } })();
"""
node = shutil.which("node")
if not node:
    print("node is missing: skipped")
    sys.exit(77)
sys.exit(subprocess.run([node, "-e", JS, str(ROOT / "examples/site/address.js")]).returncode)
