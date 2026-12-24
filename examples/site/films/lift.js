// The lift of the Death Star on the page (world/Lift.h): the names on its buttons in the language of the page, the keys 1 to 9, its sounds.
//   const lift = GenesisLift({view, name});    name(stop): what a button says      lift.words(): in another language      lift.stop()
// The board and the cabin are drawn by the scene; a press by mouse or finger comes to it through the picture itself (gestures() in world.js).
// The sounds are sums, no recordings, and are heard only while the sound of the page is on (sound.js).
(() => {
'use strict';
const WIDE = 640, HIGH = 96, ROWS = 14;      // deck::lift in Lift.h
/// The picture of the names: one byte a pixel, a row a button. names: from the top.
function paint(names, family) {
  const c = document.createElement('canvas'); c.width = WIDE; c.height = HIGH * ROWS; const g = c.getContext('2d', { willReadFrequently: true }); g.fillStyle = '#000'; g.fillRect(0, 0, c.width, c.height); g.fillStyle = g.strokeStyle = '#fff'; g.textBaseline = 'middle';
  names.slice(0, ROWS).forEach((n, i) => {
    const y = (i + .5) * HIGH + 2; g.font = `700 50px ${family}`; g.textAlign = 'center'; g.fillText(String(i + 1), 46, y); g.fillRect(88, i * HIGH + 20, 3, HIGH - 40);
    g.textAlign = 'left'; let px = 46; do g.font = `600 ${px}px ${family}`; while (g.measureText(n).width > WIDE - 126 && --px > 30); g.fillText(n, 110, y, WIDE - 126);
  });
  const a = g.getImageData(0, 0, c.width, c.height).data, out = new Uint8Array(WIDE * HIGH * ROWS); for (let i = 0; i < out.length; i++) out[i] = a[i * 4]; return out;
}
window.GenesisLift = ({ view, name }) => {
  let done = false, raf = 0, was = null, told = '', hum = null;
  const words = () => { const l = view.cabin; if (!l) { told = ''; return; } const names = l.buttons.map(name), key = names.join('\n'); if (key === told) return; if (view.cabinNames(paint(names, getComputedStyle(document.body).fontFamily || 'sans-serif'))) told = key; };

  // ---- what is heard
  const heard = () => { const s = window.GenesisSound; return s && s.site && s.site.on && s.context && s.out ? s : null; };
  let grit = null; const noise = ctx => { if (!grit || grit.sampleRate !== ctx.sampleRate) { grit = ctx.createBuffer(1, ctx.sampleRate * 2, ctx.sampleRate); const d = grit.getChannelData(0); for (let i = 0; i < d.length; i++) d[i] = Math.random() * 2 - 1; } const n = ctx.createBufferSource(); n.buffer = grit; n.loop = true; return n; };
  const tone = (s, type, from, to, at, long, loud) => { const c = s.context, t = c.currentTime + at, o = c.createOscillator(), g = c.createGain(); o.type = type; o.frequency.setValueAtTime(from, t); o.frequency.exponentialRampToValueAtTime(to, t + long); g.gain.setValueAtTime(0, t); g.gain.linearRampToValueAtTime(loud, t + .006); g.gain.exponentialRampToValueAtTime(1e-4, t + long); o.connect(g).connect(s.out); o.start(t); o.stop(t + long + .02); };
  const air = (s, from, to, at, long, loud) => { const c = s.context, t = c.currentTime + at, n = noise(c), f = c.createBiquadFilter(), g = c.createGain(); f.type = 'bandpass'; f.Q.value = 1.1; f.frequency.setValueAtTime(from, t); f.frequency.exponentialRampToValueAtTime(to, t + long); g.gain.setValueAtTime(1e-4, t); g.gain.linearRampToValueAtTime(loud, t + long * .25); g.gain.linearRampToValueAtTime(loud * .7, t + long * .8); g.gain.exponentialRampToValueAtTime(1e-4, t + long); n.connect(f).connect(g).connect(s.out); n.start(t); n.stop(t + long + .02); };
  const press = s => { tone(s, 'square', 1250, 1180, 0, .05, .05); tone(s, 'sine', 1870, 1870, .06, .11, .12); };
  const doors = (s, open) => { air(s, open ? 500 : 1500, open ? 1700 : 420, 0, .72, .22); tone(s, 'sine', 92, 46, open ? 0 : .70, .20, .45); };
  const come = s => { tone(s, 'sine', 740, 740, 0, .16, .13); tone(s, 'sine', 988, 988, .17, .30, .13); };
  function run(s, speed) {      // the hum of the ride: two low voices and the wind of the shaft, higher and louder with the speed
    if (hum && (!s || hum.s !== s.context)) { for (const n of hum.all) try { n.stop(); } catch (_) {} hum = null; } if (!s || (!speed && !hum)) return; const c = s.context, t = c.currentTime;
    if (!hum) { const g = c.createGain(), f = c.createBiquadFilter(), w = c.createBiquadFilter(), a = c.createOscillator(), b = c.createOscillator(), n = noise(c), v = c.createGain(); g.gain.value = 0; f.type = 'lowpass'; f.frequency.value = 240; w.type = 'bandpass'; w.frequency.value = 300; w.Q.value = .7; v.gain.value = .5; a.type = b.type = 'sawtooth'; a.connect(f); b.connect(f); f.connect(g); n.connect(w).connect(v).connect(g); g.connect(s.out); for (const q of [a, b, n]) q.start(); hum = { s: c, g, a, b, w, all: [a, b, n], still: 0 }; }
    hum.g.gain.setTargetAtTime(speed * .30, t, .06); hum.a.frequency.setTargetAtTime(38 + 30 * speed, t, .08); hum.b.frequency.setTargetAtTime(57.4 + 45 * speed, t, .08); hum.w.frequency.setTargetAtTime(220 + 520 * speed, t, .1); hum.still = speed ? 0 : hum.still + 1; if (hum.still > 60) run(null, 0);
  }

  const look = () => {
    if (done) return; const l = view.cabin; if (!l) { if (was) run(null, 0); was = null; raf = setTimeout(look, 300); return; } raf = requestAnimationFrame(look); words(); const s = heard();
    if (s && was) { if (l.held !== null && was.held === null) press(s); if (was.door >= .999 && l.door < .999) doors(s, false); if (was.door <= .001 && l.door > .001) { doors(s, true); if (was.lit !== null) come(s); } } run(s, l.speed); was = l;
  };
  const key = e => { const m = /^(?:Digit|Numpad)([1-9])$/.exec(e.code), l = m && !e.repeat && !e.ctrlKey && !e.metaKey && !e.altKey && !/INPUT|TEXTAREA|SELECT/.test(e.target.tagName) && view.cabin; if (l && m[1] <= l.buttons.length && view.cabinPress(m[1] - 1)) { e.preventDefault(); e.stopPropagation(); } };
  addEventListener('keydown', key, true); look();
  return { words, stop() { done = true; clearTimeout(raf); cancelAnimationFrame(raf); run(null, 0); removeEventListener('keydown', key, true); } };
};
window.GenesisLift.paint = paint;
})();
