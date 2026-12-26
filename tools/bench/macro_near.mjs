// Does the ground keep its grain a centimetre from the eye, whatever the card can do? A computer that is behind comes to view.thrift(2) by itself (Tempo.h), and once that took the
// single grains away there too: the last centimetres were a smear (docs/world-viewer.md, "Слабая видеокарта"). Three pictures of one place, one for each step, and how much finest detail each has.
//   node tools/bench/macro_near.mjs SCENE REST [--shots DIR] [--limit 280] [--at LAT,LON]
// SCENE: what examples/world/build.sh made, or a checkout of gh-pages; REST: a checkout of gh-pages for what it lacks. Needs playwright; SwiftShader draws.
// Ends with 0: the grain is there at every step, 1: it is lost, 2: not measured.
import fs from 'node:fs'; import path from 'node:path'; import { createRequire } from 'node:module'; import { open, layers } from './world_release.mjs';
const args = process.argv.slice(2), opt = (k, d) => { const i = args.indexOf(k); return i < 0 ? d : args.splice(i, 2)[1]; };
const shots = opt('--shots'), limit = +opt('--limit', 280) * 1000, [lat, lon] = opt('--at', '-19.426459,47.263598').split(',').map(Number), [scene, rest] = args;
if (!scene || !rest) { console.error('SCENE REST'); process.exit(2); } if (shots) fs.mkdirSync(shots, { recursive: true });
const KEEPS = .7;      // of the detail of the full picture. In the meadow of the default place 44 % is left without grains: the edges of the blades in the sheet are detail too
let side; try {
  const { chromium } = createRequire(process.cwd() + '/')('playwright'); side = await open(chromium, layers(scene, layers(rest, [])), { card: false, phone: false, W: 640, H: 360 });
  // The meadow under the eye, not all of the view: a far hill may still be on its way.
  const waits = await side.do(async ([lat, lon, limit]) => {
    const v = window.view, B = window.__bench, wait = ms => new Promise(r => setTimeout(r, ms)), end = Date.now() + limit, go = distance => v.go({ body: 'earth', lat, lon, distance, tilt: 45, heading: 0, fly: false }); B.free = true; v.sharp(1); v.sunOver(lat - 4, lon - 27); go(3);
    const near = () => v.state().share >= .1 && !/materials|pack|grass 0\.[0-8]/.test(v.waits()); let calm = 0; for (let i = 0; calm < 8 && Date.now() < end; i++) { v.sunOver(lat - 4, lon - 27 + i % 2 * .001); await wait(500); calm = near() ? calm + 1 : 0; } go(.02);
    for (let i = 0; i < 40; i++) { v.sunOver(lat - 4, lon - 27 + i % 2 * .001); await wait(500); } if (calm < 8) throw new Error('the place has not loaded: ' + v.waits()); return v.waits(); }, [lat, lon, limit]);
  const fine = []; for (const step of [0, 1, 2]) {
    fine[step] = await side.do(async step => { const v = window.view, B = window.__bench; v.thrift(step); B.free = false; await B.frames(6, () => v.turn(.01, 0)); const ms = (await B.frames(24, () => v.turn(.01, 0))).map(f => f[0]).sort((a, b) => a - b)[8]; B.look = true; await B.frames(1, () => v.turn(.01, 0));
      const i = new Image(); i.src = B.seen; await i.decode(); const c = document.createElement('canvas'), k = c.getContext('2d'); c.width = i.width; c.height = i.height; k.drawImage(i, 0, 0); const d = k.getImageData(0, 0, c.width, c.height).data, l = (x, y) => { const o = (y * c.width + x) * 4; return d[o] * .3 + d[o + 1] * .59 + d[o + 2] * .11; };
      // The middle band, which the lens keeps sharp: what a point differs by from its neighbours two points away.
      let sum = 0, n = 0; for (let y = c.height * .4 | 0; y < c.height * .6; y++) for (let x = 4; x < c.width - 4; x++) { sum += Math.abs(l(x, y) * 4 - l(x - 2, y) - l(x + 2, y) - l(x, y - 2) - l(x, y + 2)); n++; } return [sum / n, B.seen, ms]; }, step);
    if (shots) fs.writeFileSync(path.join(shots, `step-${step}.jpg`), Buffer.from(fine[step][1].split(',')[1], 'base64'));
  }
  const share = fine.map(f => f[0] / fine[0][0]); console.log(`1 cm over ${lat}, ${lon}: finest detail ${fine.map(f => f[0].toFixed(1)).join(', ')} at steps 0, 1, 2 (${share.map(x => Math.round(x * 100) + ' %').join(', ')}), a picture ${fine.map(f => f[2].toFixed(0)).join(', ')} ms${waits ? '; still on its way: ' + waits : ''}`);
  const lost = share.findIndex(x => x < KEEPS); console.log(lost < 0 ? 'the grain is there at every step' : `the grain is lost at step ${lost}`); process.exitCode = lost < 0 ? 0 : 1;
} catch (e) { console.error(e.message); process.exitCode = 2; } finally { if (side) await side.close(); } process.exit();
