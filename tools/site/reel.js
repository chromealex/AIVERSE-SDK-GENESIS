// Takes the seconds of the film about the Universe that a phone shows as a video (reel() of universe.js): the way down to the triceratops and back, then the step before the camera and the fall of the
// asteroid seen from the ground. The very scene of the page is taken, picture by picture: its clock is stopped and goes on by one picture at a time, so that a slow machine takes the same as a fast one.
//   node tools/site/reel.js ADDRESS OUT tall|wide [FPS 30] [SCALE 2] [dive|eyes]      OUT/tall/00000.jpg ...
//   python3 tools/site/reel.py OUT examples/site/film                                  both videos and reel.json
// CHROME: the browser to take, GPU=1: draw with the card of this machine.
const [,, ADDRESS, OUT, SHAPE = 'tall', FPS = 30, SCALE = 2, ONLY = ''] = process.argv, fs = require('fs'), { chromium } = require('playwright'), wait = ms => new Promise(ok => setTimeout(ok, ms));
const SIZE = { tall: [360, 780], wide: [780, 360] }[SHAPE], dir = `${OUT}/${SHAPE}`, name = i => `${dir}/${String(i).padStart(5, '0')}.jpg`;
// The clock of the page: as fast as it is, slowed, or by steps.
const clock = () => {
  const real = performance.now.bind(performance), day = Date.now.bind(Date), raf = requestAnimationFrame.bind(window), off = cancelAnimationFrame.bind(window), line = new Map(); let rate = 1, at = 0, from = 0, id = 1e7, stopped = false;
  const now = () => stopped ? at : at + (real() - from) * rate; performance.now = now; const born = day() - real(); Date.now = () => Math.floor(born + now());
  window.requestAnimationFrame = f => { const n = ++id; line.set(n, f); if (!stopped) raf(() => { if (!stopped && line.delete(n)) f(now()); }); return n; }; window.cancelAnimationFrame = n => { line.delete(n); };
  window.REEL = { slow(k) { at = now(); from = real(); rate = k; }, stop() { at = now(); stopped = true; }, step(ms) { at += ms; const all = [...line.values()]; line.clear(); for (const f of all) try { f(at); } catch (e) { console.error(e); } } };
};
(async () => {
  fs.mkdirSync(dir, { recursive: true });
  const b = await chromium.launch({ executablePath: process.env.CHROME || undefined, args: [...(process.env.GPU ? [] : ['--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader']), '--ignore-gpu-blocklist', '--mute-audio', '--autoplay-policy=no-user-gesture-required'] });
  const p = await b.newPage({ viewport: { width: SIZE[0], height: SIZE[1] }, deviceScaleFactor: +SCALE }); p.on('pageerror', e => console.log('!', e.message.slice(0, 300))); await p.addInitScript(clock); await p.goto(ADDRESS);
  await p.waitForFunction(() => window.GENESIS_EXPLORE && GENESIS_EXPLORE.flight && GENESIS_EXPLORE.flight.view && window.GENESIS_UNIVERSE && window.GenesisEra, null, { timeout: 180000 });
  await p.evaluate(() => { GENESIS_UNIVERSE(10); }); await p.waitForFunction(() => window.GenesisUniverse && GenesisUniverse.playing, null, { timeout: 180000 });
  await p.evaluate(() => { REEL.slow(.12); document.querySelector('#universe .run').click(); GenesisUniverse.seek(GenesisCosmos.DIVE - 3); });
  await p.waitForFunction(() => GenesisUniverse.visit && GenesisUniverse.visit.ready, null, { timeout: 1500000, polling: 500 }); console.log('ready, with the step:', await p.evaluate(() => !!GenesisUniverse.visit.steps));
  await p.evaluate(() => {
    const view = GENESIS_EXPLORE.flight.view, from = view.canvas || [...document.querySelectorAll('canvas')].sort((a, b) => b.width * b.height - a.width * a.height)[0], copy = () => Object.assign(document.createElement('canvas'), { width: from.width, height: from.height }), out = copy(), pen = out.getContext('2d', { alpha: false }); let fade = null;
    REEL.stop(); view.sharp(1);      // all of its points: the clock tells the scene nothing about the speed of the card
    // What melts on the page lies over the canvas there: here it is laid over the picture that is taken.
    view.melt = async () => { const c = copy(); c.getContext('2d').drawImage(out, 0, 0); return { lay() { fade = { c, t: 0, long: 0 }; }, fade(long = .6) { if (fade) fade.long = long; } }; };
    REEL.forget = () => { fade = null; };
    let owed = 0;
    // The scene leaves out a picture now and then; its canvas is empty by then. So it is asked again, and the hundredths of a second that takes come off the next step.
    REEL.take = ms => { let was = view.state().frames; const rest = Math.max(0, ms - owed); owed -= ms - rest; REEL.step(rest); for (let i = 0; i < 12 && view.state().frames === was; i++) { REEL.step(.2); owed += .2; } if (view.state().frames === was) return { share: 0, size: [from.width, from.height], s: GenesisUniverse.s, dry: true };
      pen.globalAlpha = 1; pen.drawImage(from, 0, 0); if (fade) { if (fade.long) fade.t += ms / 1000; const k = fade.long ? Math.min(1, fade.t / fade.long) : 0; if (k >= 1) fade = null; else { pen.globalAlpha = 1 - k * k * (3 - 2 * k); pen.drawImage(fade.c, 0, 0); pen.globalAlpha = 1; } } return { share: view.state().share, size: [from.width, from.height], s: GenesisUniverse.s }; };
    REEL.picture = () => out.toDataURL('image/jpeg', .94);
  });
  const C = await p.evaluate(() => ({ DIVE: GenesisCosmos.DIVE, LONG: GenesisCosmos.LONG, EYES: GenesisCosmos.EYES, EYED: GenesisCosmos.EYED, DROPS: GenesisCosmos.DROPS })), step = 1 / FPS;
  const parts = [['dive', C.DIVE + .16, C.LONG - .43], ['eyes', C.EYES + C.DROPS, C.EYED - C.DROPS - .05]]; let first = 0; const told = [];
  for (const [part, from, long] of parts) {
    const count = Math.floor(long * FPS); told.push({ part, from, first, count }); if (ONLY && ONLY !== part) { first += count; continue; }
    // It comes to its first picture standing, and stands there till all of the ground is drawn.
    // The clouds go first, and their shade leaves the ground only when it is worked out anew, some twenty seconds of the scene later.
    await p.evaluate(s => { GenesisUniverse.seek(s); for (let i = 0; i < 6; i++) REEL.take(33); const v = GENESIS_EXPLORE.flight.view; v.sunOver(-10, -26.66825, true, 'earth'); v.fair({ body: 'earth', lat: 53.703037, lon: -66.66825, km: 1500 }); }, from);
    for (let i = 0, still = 0; i < 400 && still < 12; i++) { const q = await p.evaluate(() => REEL.take(200)); still = q.share >= .97 && i > 90 ? still + 1 : 0; await wait(30); }
    await p.evaluate(s => { REEL.forget(); GenesisUniverse.seek(s); REEL.take(300); REEL.take(0); REEL.forget(); document.querySelector('#universe .run').click(); }, from); await wait(200); const began = Date.now();
    for (let i = 0; i < count; i++) {
      let q = await p.evaluate(ms => REEL.take(ms), i ? step * 1000 : 0); for (let k = 0; k < 2 && q.share < .97; k++) { await wait(250); q = await p.evaluate(() => REEL.take(0)); }
      const f = name(first + i); fs.writeFileSync(f, Buffer.from((await p.evaluate(() => REEL.picture())).split(',')[1], 'base64')); if (i % 30 === 0) console.log(part, i, 'of', count, JSON.stringify(q), ((Date.now() - began) / 1000 / (i + 1)).toFixed(2), 's a picture');
    }
    first += count;
  }
  fs.writeFileSync(`${dir}/told.json`, JSON.stringify({ fps: +FPS, parts: told })); await b.close(); console.log('done');
})().catch(e => { console.log(e); process.exit(1); });
