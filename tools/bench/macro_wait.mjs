// How long after the landing do the single grains of the ground come (Macro.h)? A shader the driver has finished was held back up to twenty seconds while anything moved or loaded, and at the
// feet of somebody who has just come down something always does (docs/world-viewer.md, "Сколько ждать зёрен").
//   node tools/bench/macro_wait.mjs SCENE REST [--link] [--limit 40] [--at LAT,LON] [--most 2]
// SCENE: what examples/world/build.sh made, or a checkout of gh-pages; REST: a checkout of gh-pages for what it lacks. --link: no rest over the planet first, as with a shared address.
// Every picture is 34 ms of the scene's own clock, and the eye looks around all the while. What counts is the time from the moment the shader is built and the stuffs of the ground are here to
// the first picture with grains. No mesh is drawn, so it needs no card; how long a driver builds is not told.
// Ends with 0: they come at once (within --most 2 s), 1: they are held back, 2: not measured.
import { createRequire } from 'node:module'; import { open, layers } from './world_release.mjs';
const args = process.argv.slice(2), opt = (k, d) => { const i = args.indexOf(k); return i < 0 ? d : args.splice(i, 2)[1]; }, flag = k => { const i = args.indexOf(k); if (i >= 0) args.splice(i, 1); return i >= 0; };
const link = flag('--link'), limit = +opt('--limit', 40), most = +opt('--most', 2), [lat, lon] = opt('--at', '-19.426459,47.263598').split(',').map(Number), [scene, rest] = args;
if (!scene || !rest) { console.error('SCENE REST'); process.exit(2); }
// Over everything else, for the meshes themselves are left out (B.skip) and only what the scene decides is timed: which programs know of grains, when they are linked, and when one draws more than the corner of nothing of a rehearsal.
const watch = () => {
  const P = WebGL2RenderingContext.prototype, G = window.__grains = { programs: new Set(), drawn: false }, knows = new WeakSet(), wrap = (k, f) => { const was = P[k]; P[k] = function (...a) { f(this, a); return was.apply(this, a); }; }; let now = null;
  wrap('shaderSource', (g, [s, text]) => { if (text.includes('#define MC_GRAINS 1')) knows.add(s); }); wrap('attachShader', (g, [p, s]) => { if (knows.has(s)) G.programs.add(p); }); wrap('useProgram', (g, [p]) => { now = p; });
  for (const k of ['drawElements', 'drawElementsInstanced']) wrap(k, (g, a) => { if (a[1] > 3 && G.programs.has(now)) G.drawn = true; });
  { const was = P.drawArrays; P.drawArrays = function (...a) { if (!G.blank) was.apply(this, a); }; }      // clouds, air and light over all of the picture: nobody looks at them here
  // The processor has no driver that builds beside the page, and a scene without one takes a way of its own (pageBlunt() of World.cpp). Here it is told that there is one, done with every program in .3 s.
  const DONE = 0x91B1, linked = new WeakMap(), ask = P.getExtension, tell = P.getProgramParameter, ready = p => performance.now() - (linked.get(p) ?? Infinity) > 300; wrap('linkProgram', (g, [p]) => { linked.set(p, performance.now()); });
  P.getExtension = function (n) { return n === 'KHR_parallel_shader_compile' ? { COMPLETION_STATUS_KHR: DONE } : ask.call(this, n); }; P.getProgramParameter = function (p, k) { return k === DONE ? ready(p) : tell.call(this, p, k); };
  G.built = () => [...G.programs].some(ready);
};
let side; try {
  const { chromium } = createRequire(process.cwd() + '/')('playwright'), watched = { launch: async o => { const b = await chromium.launch(o), page = b.newPage.bind(b); b.newPage = async x => { const p = await page(x); const go = p.goto.bind(p); p.goto = async u => { await p.addInitScript(watch); return go(u); }; return p; }; return b; } };
  side = await open(watched, layers(scene, layers(rest, [])), { card: false, phone: false, W: 320, H: 200 });
  const r = await side.do(async ([lat, lon, limit, link]) => {
    const v = window.view, B = window.__bench, G = window.__grains, g = v.canvas.getContext('webgl2'); v.sharp(1); B.skip = true; G.blank = true;
    B.free = false;
    // Over the planet until it has nothing more to make ready: then it draws no pictures of its own.
    if (!link) { await B.frames(70, () => v.turn(.01, 0)); for (let calm = 0, n = 0; calm < 60 && n < 1500; n++) { await B.frames(1).catch(() => {}); calm = !v.building && v.state().share >= .98 && n > 200 ? calm + 1 : 0; } }
    const ahead = G.programs.size > 0 && G.built(); B.free = false; G.drawn = false; v.go({ body: 'earth', lat, lon, distance: .02, tilt: 45, heading: 0, fly: false }); v.sunOver(lat - 4, lon - 27);
    let n = 0, ready = -1; for (; n < 4000; n++) {
      await B.frames(1, () => v.turn(.01, 0)); if (ready < 0 && G.programs.size && G.built() && !/materials/.test(v.waits())) ready = n;
      if (G.drawn && ready >= 0 || ready >= 0 && (n - ready) * .034 > limit) break; }
    return { ahead, ready: ready * .034, held: G.drawn ? Math.max(n - ready, 0) * .034 : Infinity, step: v.thrift ? v.thrift() : null }; }, [lat, lon, limit, link]);
  if (r.ready < 0) throw new Error('the shader or the stuffs of the ground never came');
  console.log(`${r.ahead ? 'the shader of the grains was ready before the landing' : 'the shader of the grains was built after the landing'}; all there after ${r.ready.toFixed(1)} s of the scene, grains ${r.held === Infinity ? `not within ${limit} s` : r.held.toFixed(1) + ' s'} later`);
  process.exitCode = r.held <= most ? 0 : 1; console.log(process.exitCode ? 'the grains are held back' : 'the grains come at once');
} catch (e) { console.error(e.message, side ? side.errors.slice(-2).join(' ') : ''); process.exitCode = 2; } finally { if (side) await side.close(); } process.exit();
