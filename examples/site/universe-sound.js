// The sound of the history of the Universe (universe.js). Everything is made here from noise and plain tones, nothing is a recording and nobody else's rights are touched;
// space itself is silent, so this is music and effects for the pictures, not a calculation. docs/cosmos.md, "Звук".
//
//   GenesisUniverseSound.open(context)       while the film stands; the context was made by the press that opened it (explore.js)
//   GenesisUniverseSound.at(second, plays)   every frame: layers follow the second, blows are heard when the film runs over them
//   GenesisUniverseSound.set(on)             the button of the film, remembered; the volume is that of the site (sound.js)
//
// The first half is sums without a browser; tests/cosmos.js checks that every curve stays within bounds.
(() => {
'use strict';
const C = typeof window !== 'undefined' ? window.GenesisCosmos : require('../world/cosmos.js'), SUN = C.SUN, F = C.FLASH, P = C.PRE;
const clamp = (x, a, b) => Math.max(a, Math.min(b, x)), up = (a, b, x) => { const t = clamp((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }, span = (a, b, c, d, x) => up(a, b, x) * (1 - up(c, d, x)), hz = n => 440 * 2 ** ((n - 69) / 12);
// Chords, notes as in MIDI, from which second on: low and open in the dark, warmer with the galaxies, whole at the Earth.
const OLD = t => SUN + C.later(t);      // a second of the story of the planets, in which the moons are not counted
const CHORDS = [[0, [26, 38, 45]], [P + 32, [38, 45, 52, 57]], [P + 44, [33, 45, 52, 59, 64]], [P + 56, [36, 43, 52, 59, 67]], [P + 68, [33, 45, 52, 60, 67]], [P + 80, [29, 41, 48, 57, 64]], [P + 92, [31, 43, 50, 59, 66]], [P + 103, [28, 40, 47, 55, 62]], [P + 112, [26, 38, 45, 53]], [SUN - 1, [33, 45, 52, 61, 64, 69]], [SUN + 9, [38, 45, 54, 61, 66]],
  [OLD(17.3), [36, 43, 52, 59, 64]], [OLD(27), [33, 45, 52, 57, 64]], [OLD(38), [29, 41, 48, 57, 64]], [OLD(49), [31, 43, 50, 57, 62]], [OLD(57.5), [26, 38, 41, 45]], [OLD(74), [28, 40, 47, 55]], [OLD(82), [33, 45, 52, 60, 67]], [OLD(89), [36, 43, 52, 60, 67]], [OLD(93), [40, 47, 59, 66]], [OLD(99), [29, 41, 53, 60, 64]], [OLD(106), [31, 43, 55, 62, 67]], [OLD(113.5), [26, 38, 44, 50]], [OLD(117), [36, 43, 52, 60, 67, 72]]];
const chord = s => { let c = CHORDS[0]; for (const q of CHORDS) if (q[0] <= s) c = q; return c[1]; };
/// How loud each layer is at a second of the film, 0..1.
function layers(s) {
  const t = s - SUN, flash = s - F, star = span(.3, 4.5, F - .25, F - .02, s);
  return { star, beat: .9 + .16 * Math.max(0, s), rise: s < F - .06 ? up(F - 3.2, F - .1, s) ** 2 : 0, roar: flash > 0 ? Math.max(.95 * Math.exp(-flash / 4.5), .30 * (1 - up(P + 20, P + 36, s))) : 0, glow: span(P + 24, P + 31, P + 34, P + 41, s), pad: flash < 0 ? .12 * up(0, 3, s) : mix_(.10, .62, up(P + 26, P + 34, s)) * (1 - .55 * span(P + 38, P + 40, P + 43, P + 47, s)) * (1 - .8 * span(OLD(57.8), OLD(58.6), OLD(60), OLD(66), s)) * (1 - .75 * span(OLD(113.2), OLD(113.6), OLD(114.6), OLD(118), s)),
    wind: .55 * span(P + 99, P + 108, P + 114, P + 121, s) + .16 * span(SUN + 8, SUN + 13, OLD(40), OLD(52), s) + .42 * span(OLD(91), OLD(94), OLD(96.5), OLD(99), s), fire: .7 * span(SUN - 6, SUN + 1, SUN + 5, SUN + 12, s) + .55 * span(OLD(50), OLD(58), OLD(66), OLD(77), s), sea: .42 * span(OLD(74), OLD(79), OLD(90), OLD(93), s) + .36 * span(OLD(98), OLD(102), OLD(113), OLD(114), s) + .46 * up(OLD(116), OLD(120), s) };
}
const mix_ = (a, b, t) => a + (b - a) * t;
/// Blows: second, how strong, how low. Each planet ends with a soft one; the smaller ones while it gathers are thrown at random.
const BLOWS = [[F, 1, 34], [SUN - .4, .55, 46], ...C.WHOLE.map(t => [SUN + t, .22, 58]), [SUN + C.SWING, .30, 44], [SUN + 97.4, .30, 50], [OLD(58.65), .95, 32], [OLD(113.62), .9, 36]];
const bells = s => .9 * span(P + 44, P + 47, P + 62, P + 78, s) + .35 * span(P + 78, P + 82, P + 100, P + 106, s) + .55 * (span(SUN + 18, SUN + 20, SUN + 24, SUN + 26, s) + span(SUN + 32, SUN + 34, SUN + 37, SUN + 39, s) + span(SUN + 96, SUN + 99, SUN + 103, SUN + 107, s)) + .3 * up(OLD(118), OLD(121), s), stones = s => span(SUN + 11, SUN + 14, OLD(50), OLD(67), s);
if (typeof module !== 'undefined') { module.exports = { layers, chord, BLOWS, bells, stones, CHORDS }; return; }

// ---- the page ------------------------------------------------------------------------------------------------------
let on = true, open = false, ctx = null, out = null, hall = null, parts = null, was = -1, moved = 0, ran = false, tuned = null, toll = 0, knock = 0, site = false; try { on = localStorage.getItem('genesis-film-sound') !== 'off'; } catch (e) {}
const volume = () => { try { return clamp(+(localStorage.getItem('genesis-volume') ?? .7), 0, 1); } catch (e) { return .7; } }, now = () => ctx.currentTime, to = (p, v, t = .15) => p.setTargetAtTime(v, now(), t);
const noise = (seconds, brown) => { const b = ctx.createBuffer(1, seconds * ctx.sampleRate, ctx.sampleRate), x = b.getChannelData(0); let q = 0; for (let i = 0; i < x.length; i++) { const w = Math.random() * 2 - 1; q = (q + .02 * w) / 1.02; x[i] = brown ? q * 3.5 : w; } const f = Math.min(x.length >> 2, ctx.sampleRate); for (let i = 0; i < f; i++) { const k = i / f; x[i] = x[i] * Math.sqrt(k) + x[x.length - f + i] * Math.sqrt(1 - k); } return { b, end: (x.length - f) / ctx.sampleRate }; };
const gain = (v, next) => { const g = ctx.createGain(); g.gain.value = v; g.connect(next); return g; }, filter = (type, f, q, next) => { const n = ctx.createBiquadFilter(); n.type = type; n.frequency.value = f; n.Q.value = q; n.connect(next); return n; };
const loop = (n, next) => { const s = ctx.createBufferSource(); s.buffer = n.b; s.loop = true; s.loopEnd = n.end; s.connect(next); s.start(0, Math.random() * n.end); return s; }, tone = (type, f, next) => { const o = ctx.createOscillator(); o.type = type; o.frequency.value = f; o.connect(next); o.start(); return o; };
function build() {
  const guard = ctx.createDynamicsCompressor(); guard.threshold.value = -12; guard.ratio.value = 6; guard.connect(ctx.destination); out = gain(0, guard);
  const room = ctx.createBuffer(2, 4.5 * ctx.sampleRate, ctx.sampleRate); for (let c = 0; c < 2; c++) { const x = room.getChannelData(c); let q = 0; for (let i = 0; i < x.length; i++) { const t = i / x.length; q += (Math.random() * 2 - 1 - q) * (.55 - .45 * t); x[i] = q * (1 - t) ** 3.2; } }
  const wide = ctx.createConvolver(); wide.buffer = room; wide.connect(gain(.9, out)); hall = wide; const white = noise(6), brown = noise(9, true), send = (g, k) => { g.connect(gain(k, hall)); return g; };
  const L = {}; parts = { L, white, brown };
  { const g = send(gain(0, out), .5), am = gain(.5, g), deep = gain(.5, am); tone('sine', 55, deep); tone('triangle', 110.4, gain(.35, am)); tone('sine', 1318, gain(.035, am)); const lfo = tone('sine', 1, gain(.5, am.gain)); L.star = g; parts.lfo = lfo; }
  { const g = send(gain(0, out), .7), f = filter('bandpass', 300, 1.4, g); loop(white, f); parts.sweep = f; L.rise = g; }
  { const g = send(gain(0, out), .25), f = filter('lowpass', 420, .6, g); loop(brown, f); parts.low = f; L.roar = g; }
  { const g = send(gain(0, out), .9); [880, 1108.7, 1318.5, 1760].forEach((f, i) => { const v = gain(.05, g); tone('sine', f, v); tone('sine', .11 + .07 * i, gain(.04, v.gain)); }); L.glow = g; }
  { const g = send(gain(0, out), .55), f = filter('bandpass', 380, .7, g); loop(white, f); const slow = tone('sine', .13, gain(170, f.frequency)); L.wind = g; void slow; }
  { const g = send(gain(0, out), .2), f = filter('lowpass', 190, .8, g); loop(brown, f); const v = gain(.3, g); loop(white, filter('bandpass', 900, .5, v)); tone('sine', 7.3, gain(.18, v.gain)); L.fire = g; }
  { const g = send(gain(0, out), .2); [[.09, 620], [.125, 900]].forEach(([r, f]) => { const v = gain(.3, g); loop(white, filter('lowpass', f, .3, v)); tone('sine', r, gain(.24, v.gain)); }); L.sea = g; }
  { const f = filter('lowpass', 900, .3, out), g = gain(0, f); f.connect(gain(.8, hall)); parts.voices = [...Array(6)].map((_, i) => { const v = gain(0, g), o = [tone('sawtooth', 110, gain(.16, v)), tone('triangle', 110, gain(.5, v))]; o[0].detune.value = -6 + i * 2.5; o[1].detune.value = 5 - i * 2; return { v, o }; }); L.pad = g; }
}
function boom(k, note) {      // a low tone that falls, a burst of noise, and the hall answers
  const t = now() + .01, g = ctx.createGain(), o = ctx.createOscillator(), long = 1 + 4.5 * k, f = hz(note); o.frequency.setValueAtTime(f * 3.2, t); o.frequency.exponentialRampToValueAtTime(f, t + .35 + .5 * k); o.frequency.exponentialRampToValueAtTime(f * .7, t + long); g.gain.setValueAtTime(0, t); g.gain.linearRampToValueAtTime(.72 * k, t + .012); g.gain.exponentialRampToValueAtTime(.0008, t + long); o.connect(g); g.connect(out); g.connect(gain(.35, hall)); o.start(t); o.stop(t + long);
  const n = ctx.createBufferSource(), h = ctx.createGain(), w = ctx.createBiquadFilter(); n.buffer = parts.white.b; w.type = 'lowpass'; w.frequency.setValueAtTime(400 + 7000 * k * k, t); w.frequency.exponentialRampToValueAtTime(90, t + .5 + 2.6 * k); h.gain.setValueAtTime(0, t); h.gain.linearRampToValueAtTime(.45 * k, t + .01); h.gain.exponentialRampToValueAtTime(.0006, t + .6 + 3.4 * k); n.connect(w).connect(h); h.connect(out); h.connect(gain(.6, hall)); n.start(t, Math.random() * 2); n.stop(t + 1 + 3.6 * k);
}
function bell(note, k) { const t = now() + .02, f = hz(note); for (const [m, a, d] of [[1, 1, 2.8], [2.01, .35, 1.6], [3.03, .12, .8]]) { const o = ctx.createOscillator(), g = ctx.createGain(); o.frequency.value = f * m; g.gain.setValueAtTime(0, t); g.gain.linearRampToValueAtTime(.075 * k * a, t + .012); g.gain.exponentialRampToValueAtTime(.0004, t + d); o.connect(g); g.connect(hall); g.connect(gain(.4, out)); o.start(t); o.stop(t + d); } }
function thud(k) { const t = now() + .01, n = ctx.createBufferSource(), w = filter('bandpass', 110 + 420 * Math.random() ** 2, 1.3, gain(1, out)), g = ctx.createGain(); n.buffer = parts.white.b; g.gain.setValueAtTime(0, t); g.gain.linearRampToValueAtTime(k * (.10 + .22 * Math.random()), t + .006); g.gain.exponentialRampToValueAtTime(.0005, t + .28); n.connect(g).connect(w); g.connect(gain(.25, hall)); n.start(t, Math.random() * 4); n.stop(t + .3); }
function at(s, plays) {
  if (!ctx || !open) return; const l = layers(s), t = performance.now(), dt = Math.min(.1, (t - moved) / 1000), step = s - was; moved = t; if (ctx.state === 'suspended' && on && !document.hidden) ctx.resume().catch(() => {});
  if (plays !== ran) { ran = plays; level(); } for (const k in parts.L) to(parts.L[k].gain, l[k] * { star: .55, rise: .5, roar: .75, glow: .6, pad: .42, wind: .5, fire: .5, sea: .6 }[k], k === 'rise' ? .03 : .12);
  parts.lfo.frequency.setTargetAtTime(l.beat, now(), .1); parts.sweep.frequency.setTargetAtTime(260 + 5200 * l.rise, now(), .03); parts.low.frequency.setTargetAtTime(160 + 1500 * Math.exp(-Math.max(0, s - F) / 2.5), now(), .1);
  const c = chord(s); if (c !== tuned) { tuned = c; parts.voices.forEach((v, i) => { const n = c[i]; to(v.v.gain, n ? .30 / Math.sqrt(c.length) : 0, 1.1); if (n) for (const o of v.o) o.frequency.setTargetAtTime(hz(n), now(), .35); }); }
  if (plays && on && step > 0 && step < .5) { for (const [q, k, n] of BLOWS) if (was < q && s >= q) boom(k, n); toll += dt * 3.2 * bells(s); if (toll > 1) { toll = -Math.random() * .8; const n = c[1 + Math.floor(Math.random() * (c.length - 1))]; bell(n + 12 * (1 + Math.floor(Math.random() * 2)) + (n < 50 ? 12 : 0), .5 + .5 * Math.random()); } knock += dt * 6 * stones(s); if (knock > 1) { knock = -Math.random(); thud(stones(s)); } }
  was = s;
}
function level() { if (out) to(out.gain, open && on && ran ? volume() ** 2 * 1.3 : 0, ran ? .25 : .35); }
const wake = () => { if (ctx && open && on) ctx.resume().catch(() => {}); };
window.GenesisUniverseSound = { at, get on() { return on; }, set(x) { on = !!x; try { localStorage.setItem('genesis-film-sound', on ? 'on' : 'off'); } catch (e) {} wake(); level(); },
  open(context) {
    const S = window.GenesisSound && GenesisSound.site; site = !!(S && S.on); if (site) S.on = false;      // the sound of the scene under the film rests
    const A = window.AudioContext || window.webkitAudioContext; if (!A) return; ctx = context || ctx || window.GENESIS_FILM_AUDIO || (window.GENESIS_FILM_AUDIO = new A()); if (!parts) build(); open = true; ran = false; was = -1; tuned = null; wake(); for (const e of ['pointerdown', 'keydown']) addEventListener(e, wake, true); },
  close() { if (!open) return; open = false; level(); for (const e of ['pointerdown', 'keydown']) removeEventListener(e, wake, true); const c = ctx; setTimeout(() => { if (!open && c) c.suspend().catch(() => {}); }, 1500); const S = window.GenesisSound && GenesisSound.site; if (site && S) S.on = true; site = false; } };
document.addEventListener('visibilitychange', () => { if (ctx && open) document.hidden ? ctx.suspend().catch(() => {}) : wake(); });
})();
