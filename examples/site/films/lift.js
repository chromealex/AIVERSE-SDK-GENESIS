// The lift of the Death Star on the page (world/Lift.h): the levels on its buttons in the language of the page, the keys 1 to 9, its sounds.
//   const lift = GenesisLift({view, name, note, plates, wait});    name(stop, row): what a button says, note(stop, row): what there is on that level, small on the screen over the door; plates(): what stands over the doors of the warship, or null; wait(): what to say while a room is still built      lift.words(): in another language      lift.stop()
// The board and the cabin are drawn by the scene; a press by mouse or finger comes to it through the picture itself (gestures() in world.js).
// The sounds are sums, no recordings, and are heard only while the sound of the page is on (sound.js).
(() => {
'use strict';
const WIDE = 640, HIGH = 96, ROWS = 20, NOTES = 10;      // deck::lift in Lift.h
/// The picture of the words: one byte a pixel, a row a button from the top, and from row NOTES on what is on that level.
/// signs: what stands over the doors of the warship, a row each after the notes (ShipLayer.h); the picture is higher then.
function paint(names, notes, family, signs = []) {
  const c = document.createElement('canvas'); c.width = WIDE; c.height = HIGH * (ROWS + signs.length); const g = c.getContext('2d', { willReadFrequently: true }); g.fillStyle = '#000'; g.fillRect(0, 0, c.width, c.height); g.fillStyle = '#fff'; g.textBaseline = 'middle'; g.textAlign = 'center';
  // wide: what a row may take of its width; a button is narrower than the screen.
  const row = (text, at, wide, high) => { let px = high; do g.font = `600 ${px}px ${family}`; while (g.measureText(text).width > wide && --px > 30); g.fillText(text, WIDE / 2, (at + .5) * HIGH + 2, wide); };
  names.slice(0, NOTES).forEach((n, i) => row(n, i, 480, 60)); notes.slice(0, NOTES).forEach((n, i) => row(n, i + NOTES, WIDE - 12, 56)); signs.forEach((n, i) => row(n, i + ROWS, WIDE - 12, 60));
  const a = g.getImageData(0, 0, c.width, c.height).data, out = new Uint8Array(WIDE * c.height); for (let i = 0; i < out.length; i++) out[i] = a[i * 4]; return out;
}
window.GenesisLift = ({ view, name, note = () => '', plates = () => null, wait = () => '' }) => {
  let done = false, raf = 0, was = null, told = '', hum = null;
  const words = () => { const l = view.cabin; if (!l) { told = ''; return; } const names = l.buttons.map(name), notes = l.buttons.map(note), signs = plates() || [], key = [...names, ...notes, ...signs].join('\n'); if (key === told) return; if (view.cabinNames(paint(names, notes, getComputedStyle(document.body).fontFamily || 'sans-serif', signs))) told = key; };

  // ---- what is heard
  const heard = () => { const s = window.GenesisSound; return s && s.site && s.site.on && s.context && s.out ? s : null; };
  let grit = null; const noise = ctx => { if (!grit || grit.sampleRate !== ctx.sampleRate) { grit = ctx.createBuffer(1, ctx.sampleRate * 2, ctx.sampleRate); const d = grit.getChannelData(0); for (let i = 0; i < d.length; i++) d[i] = Math.random() * 2 - 1; } const n = ctx.createBufferSource(); n.buffer = grit; n.loop = true; return n; };
  const tone = (s, type, from, to, at, long, loud) => { const c = s.context, t = c.currentTime + at, o = c.createOscillator(), g = c.createGain(); o.type = type; o.frequency.setValueAtTime(from, t); o.frequency.exponentialRampToValueAtTime(to, t + long); g.gain.setValueAtTime(0, t); g.gain.linearRampToValueAtTime(loud, t + .006); g.gain.exponentialRampToValueAtTime(1e-4, t + long); o.connect(g).connect(s.out); o.start(t); o.stop(t + long + .02); };
  const air = (s, from, to, at, long, loud) => { const c = s.context, t = c.currentTime + at, n = noise(c), f = c.createBiquadFilter(), g = c.createGain(); f.type = 'bandpass'; f.Q.value = 1.1; f.frequency.setValueAtTime(from, t); f.frequency.exponentialRampToValueAtTime(to, t + long); g.gain.setValueAtTime(1e-4, t); g.gain.linearRampToValueAtTime(loud, t + long * .25); g.gain.linearRampToValueAtTime(loud * .7, t + long * .8); g.gain.exponentialRampToValueAtTime(1e-4, t + long); n.connect(f).connect(g).connect(s.out); n.start(t); n.stop(t + long + .02); };
  const press = s => { tone(s, 'square', 1250, 1180, 0, .05, .05); tone(s, 'sine', 1870, 1870, .06, .11, .12); };
  // The leaf is heavy and quick: a short breath of air, and it knocks where it stops.
  const doors = (s, open) => { air(s, open ? 700 : 2600, open ? 3000 : 600, 0, .34, .34); tone(s, 'sawtooth', open ? 95 : 150, open ? 170 : 80, 0, .30, .05); tone(s, 'sine', open ? 120 : 84, open ? 58 : 38, .31, open ? .12 : .24, open ? .28 : .55); };
  const come = s => { tone(s, 'sine', 740, 740, 0, .16, .13); tone(s, 'sine', 988, 988, .17, .30, .13); };
  function run(s, speed) {      // the hum of the ride: two low voices and the wind of the shaft, higher and louder with the speed
    if (hum && (!s || hum.s !== s.context)) { for (const n of hum.all) try { n.stop(); } catch (_) {} hum = null; } if (!s || (!speed && !hum)) return; const c = s.context, t = c.currentTime;
    if (!hum) { const g = c.createGain(), f = c.createBiquadFilter(), w = c.createBiquadFilter(), a = c.createOscillator(), b = c.createOscillator(), n = noise(c), v = c.createGain(); g.gain.value = 0; f.type = 'lowpass'; f.frequency.value = 240; w.type = 'bandpass'; w.frequency.value = 300; w.Q.value = .7; v.gain.value = .5; a.type = b.type = 'sawtooth'; a.connect(f); b.connect(f); f.connect(g); n.connect(w).connect(v).connect(g); g.connect(s.out); for (const q of [a, b, n]) q.start(); hum = { s: c, g, a, b, w, all: [a, b, n], still: 0 }; }
    hum.g.gain.setTargetAtTime(speed * .30, t, .06); hum.a.frequency.setTargetAtTime(38 + 30 * speed, t, .08); hum.b.frequency.setTargetAtTime(57.4 + 45 * speed, t, .08); hum.w.frequency.setTargetAtTime(220 + 520 * speed, t, .1); hum.still = speed ? 0 : hum.still + 1; if (hum.still > 60) run(null, 0);
  }

  // A browser builds a level when somebody goes there for the first time; the doors stay shut so long, and the page says why.
  let plate = null; const making = () => {
    const on = (view.roomLate || 0) > 1.2; if (!on && !plate) return;
    if (!plate) { plate = document.createElement('p'); plate.className = 'lift-wait'; plate.setAttribute('role', 'status'); (document.querySelector('.explore') || document.body).append(plate); } const t = on ? wait() : ''; if (plate.textContent !== t) plate.textContent = t; plate.hidden = !t;
  };

  // In the cabin the names of the places take one row, so that they do not lie on the board.
  const cabin = on => { const e = document.querySelector('.explore'); if (e && e.classList.contains('cabin') !== on) e.classList.toggle('cabin', on); };
  const look = () => {
    if (done) return; making(); const l = view.cabin; cabin(!!l && l.inside); if (!l) { if (was) run(null, 0); was = null; raf = setTimeout(look, 300); return; } raf = requestAnimationFrame(look); words(); const s = heard();
    if (s && was) { if (l.held !== null && was.held === null) press(s); if (was.door >= .999 && l.door < .999) doors(s, false); if (was.door <= .001 && l.door > .001) { doors(s, true); if (was.lit !== null) come(s); } } run(s, l.speed); was = l;
  };
  const key = e => { const m = /^(?:Digit|Numpad)([1-9])$/.exec(e.code), l = m && !e.repeat && !e.ctrlKey && !e.metaKey && !e.altKey && !/INPUT|TEXTAREA|SELECT/.test(e.target.tagName) && view.cabin; if (l && m[1] <= l.buttons.length && view.cabinPress(m[1] - 1)) { e.preventDefault(); e.stopPropagation(); } };
  addEventListener('keydown', key, true); look();
  return { words, stop() { done = true; clearTimeout(raf); cancelAnimationFrame(raf); run(null, 0); cabin(false); if (plate) plate.remove(); removeEventListener('keydown', key, true); } };
};
window.GenesisLift.paint = paint;
})();
