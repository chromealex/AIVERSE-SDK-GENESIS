// The sound of the history of the Universe (universe.js). Everything is made here from noise and plain tones, nothing is a recording and nobody else's rights are touched;
// space itself is silent, so this is music and effects for the pictures, not a calculation. docs/cosmos.md, "Звук".
//
//   GenesisUniverseSound.open(context)       while the film stands; the context was made by the press that opened it (explore.js)
//   GenesisUniverseSound.at(second, plays)   every frame: layers follow the second, blows are heard when the film runs over them
//   GenesisUniverseSound.aim(degrees)        the fall of the stone comes from there, to the right of where the camera looks (universe.js); null: from all round
//   GenesisUniverseSound.under(yes)          the teller speaks (universe-voice.js): everything here steps back until the line is over
//   GenesisUniverseSound.set(on)             the button of the film, remembered; the volume is that of the site (sound.js)
//
// The first half is sums without a browser; tests/cosmos.js checks that every curve stays within bounds.
(() => {
'use strict';
const C = typeof window !== 'undefined' ? window.GenesisCosmos : require('../world/cosmos.js'), SUN = C.SUN, F = C.FLASH, P = C.PRE;
const clamp = (x, a, b) => Math.max(a, Math.min(b, x)), up = (a, b, x) => { const t = clamp((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }, span = (a, b, c, d, x) => up(a, b, x) * (1 - up(c, d, x)), hz = n => 440 * 2 ** ((n - 69) / 12);
// Chords, notes as in MIDI, from which second on: low and open in the dark, warmer with the galaxies, whole at the Earth.
const P_ = t => C.full(P + t);      // a second after the blast, in which the visits to the galaxies and stars of today are not counted
const OLD = t => SUN + C.later(t);      // a second of the story of the planets, in which the moons are not counted
const CHORDS = [[0, [26, 38, 45]], [P + 32, [38, 45, 52, 57]], [P + 44, [33, 45, 52, 59, 64]], [P + 56, [36, 43, 52, 59, 67]], [P + 68, [33, 45, 52, 60, 67]], [P_(80), [29, 41, 48, 57, 64]], [P_(92), [31, 43, 50, 59, 66]], [P_(103), [28, 40, 47, 55, 62]], [P_(112), [26, 38, 45, 53]], [SUN - 1, [33, 45, 52, 61, 64, 69]], [SUN + 9, [38, 45, 54, 61, 66]],
  [OLD(17.3), [36, 43, 52, 59, 64]], [OLD(27), [33, 45, 52, 57, 64]], [OLD(38), [29, 41, 48, 57, 64]], [OLD(49), [31, 43, 50, 57, 62]], [OLD(57.5), [26, 38, 41, 45]], [OLD(74), [28, 40, 47, 55]], [OLD(82), [33, 45, 52, 60, 67]], [OLD(89), [36, 43, 52, 60, 67]], [OLD(93), [40, 47, 59, 66]], [OLD(99), [29, 41, 53, 60, 64]], [OLD(106), [31, 43, 55, 62, 67]], [OLD(113.5), [26, 38, 44, 50]], [OLD(117), [36, 43, 52, 60, 67, 72]]];
const chord = s => { let c = CHORDS[0]; for (const q of CHORDS) if (q[0] <= s) c = q; return c[1]; };
/// The second of the film T seconds before the asteroid strikes, counted by its way.
const NEARS = T => C.EYES + 11 + T;
/// How loud each layer is at a second of the film, 0..1.
// Beside the dinosaurs the wind of an open plain is heard and not the sea.
const plain = s => { const q = C.ground(s); return q < 0 ? 0 : up(0, .12, q) * (1 - up(.88, 1, q)); };
// The fall seen from the glade: wind until the sky flares up without a sound; then the ground is heard, and fire in the air; the blast comes nearer as a roar and leaves a storm. on: the stone itself, that the film flew beside, is not heard meanwhile.
const eyes = s => { const t = s - C.EYES, on = up(C.DROPS + 5, C.TREADS + 1, t) * (1 - up(C.EYED - .8, C.EYED + .4, t)), u = t - C.FLARE - 4.2, b = t - C.BLAST; return { on, calm: on * Math.max(1 - .7 * up(C.FLARE, C.FLARE + 1, t), 1.7 * up(-.4, .3, b)), quake: on * Math.max(u > 0 ? up(0, .35, u) * (.35 + .6 * Math.exp(-u / 3)) : 0, b < 0 ? .85 * up(-3.2, 0, b) ** 2 : .5 + .5 * Math.exp(-b / 1.8)), fire: on * .6 * up(-.5, 5, u) }; };
function layers(s) {
  const E = eyes(s), t = s - SUN, flash = s - F, star = span(.3, 5, F - 1.4, F - .5, s), after = (q, long) => t > q ? Math.exp((q - t) / long) : 0;
  return { star, rise: s < F ? .8 * span(1.5, F - 1.5, F - 1.4, F - .5, s) : t < C.STRIKE - .05 ? .85 * up(C.STRIKE - 6, C.STRIKE - .1, t) ** 2 : 0, roar: flash > 0 ? Math.max(.75 * after(C.HIT, 5), .9 * after(C.STRIKE, 4), .3 * after(C.MARS, 2), .85 * C.quake(C.falls(s)) * (1 - E.on), .95 * E.quake, .95 * Math.exp(-flash / 4.5), .30 * (1 - up(P + 20, P + 36, s))) : 0, glow: span(P + 24, P + 31, P + 34, P + 41, s), pad: flash < 0 ? .12 * up(0, 3, s) : mix_(.10, .62, up(P + 26, P + 34, s)) * (1 - .55 * span(P + 38, P + 40, P + 43, P + 47, s)) * (1 - .8 * span(OLD(57.8), OLD(58.6), OLD(60), OLD(66), s)) * (1 - .75 * span(OLD(113.2), OLD(113.6), OLD(114.6), OLD(118), s)),
    wind: .55 * span(P_(99), P_(108), P_(114), P_(121), s) + .16 * span(SUN + 8, SUN + 13, OLD(40), OLD(52), s) + .42 * span(OLD(91), OLD(94), OLD(96.5), OLD(99), s) + .5 * plain(s) + .5 * E.calm, fire: E.fire + .7 * span(SUN - 6, SUN + 1, SUN + 5, SUN + 12, s) + .55 * span(OLD(50), OLD(58), OLD(66), OLD(77), s), sea: (.42 * span(OLD(74), OLD(79), OLD(90), OLD(93), s) + .36 * span(OLD(98), OLD(102), OLD(113), OLD(114), s) + .46 * up(OLD(116), OLD(120), s) * (1 - up(C.LEAVE, C.LEAVE + 7, s))) * (1 - plain(s)) };
}
const mix_ = (a, b, t) => a + (b - a) * t;
/// Blows: second, how strong, how low. Each planet ends with a soft one; the smaller ones while it gathers are thrown at random.
const BLOWS = [[F, 1, 34], [SUN - .4, .55, 46], ...C.WHOLE.map(t => [SUN + t, .22, 58]), [SUN + C.SWING, .30, 44], [SUN + C.MARS, .42, 38], ...C.CLODS.map(q => [SUN + q.meets, .08 + 1.1 * q.r, 40]), [SUN + C.GATHERED + .2, .30, 44], [SUN + C.HIT + 1.3, .5, 34], [NEARS(-12.6), .55, 36], [SUN + C.STRIKE + 1.1, .5, 32], [OLD(58.65), .95, 32], [SUN + C.STRIKE, 1, 30], [C.EYES + C.FLARE + 4.2, .9, 31]];
const bells = s => .9 * span(P + 44, P + 47, P + 62, P_(78), s) + .35 * span(P_(78), P_(82), P_(100), P_(106), s) + .55 * (span(SUN + 18, SUN + 20, SUN + 24, SUN + 26, s) + span(SUN + 32, SUN + 34, SUN + 37, SUN + 39, s) + span(SUN + C.GATHERED + 1, SUN + C.GATHERED + 4, SUN + C.GATHERED + 11, SUN + C.GATHERED + 15, s)) + .3 * up(OLD(118), OLD(121), s), stones = s => Math.max(s < SUN + C.HIT - 6 ? span(SUN + 11, SUN + 14, OLD(50), OLD(57.5), s) : 0, .8 * span(SUN + C.HIT + .5, SUN + C.HIT + 2, SUN + C.HIT + 9, SUN + C.GATHERED, s), .75 * span(NEARS(-17.5), NEARS(-14), NEARS(-11.5), NEARS(-9.8), s), .7 * span(SUN + C.STRIKE + 1, SUN + C.STRIKE + 2.5, SUN + C.STRIKE + 6, SUN + C.STRIKE + 10, s));
if (typeof module !== 'undefined') { module.exports = { layers, chord, BLOWS, bells, stones, CHORDS }; return; }

// ---- the page ------------------------------------------------------------------------------------------------------
let under = false, ended = false, on = true, open = false, ctx = null, out = null, hall = null, parts = null, was = -1, moved = 0, ran = false, tuned = null, turned = -1e9, bank = 6, toll = 0, knock = 0, site = false; try { on = localStorage.getItem('genesis-film-sound') !== 'off'; } catch (e) {}
const volume = () => { try { return clamp(+(localStorage.getItem('genesis-volume') ?? .7), 0, 1); } catch (e) { return .7; } }, now = () => ctx.currentTime, to = (p, v, t = .15) => p.setTargetAtTime(v, now(), t);
const noise = (seconds, brown) => { const b = ctx.createBuffer(1, seconds * ctx.sampleRate, ctx.sampleRate), x = b.getChannelData(0); let q = 0; for (let i = 0; i < x.length; i++) { const w = Math.random() * 2 - 1; q = (q + .02 * w) / 1.02; x[i] = brown ? q * 3.5 : w; } const f = Math.min(x.length >> 2, ctx.sampleRate); for (let i = 0; i < f; i++) { const k = i / f; x[i] = x[i] * Math.sqrt(k) + x[x.length - f + i] * Math.sqrt(1 - k); } return { b, end: (x.length - f) / ctx.sampleRate }; };
const gain = (v, next) => { const g = ctx.createGain(); g.gain.value = v; g.connect(next); return g; }, filter = (type, f, q, next) => { const n = ctx.createBiquadFilter(); n.type = type; n.frequency.value = f; n.Q.value = q; n.connect(next); return n; };
const loop = (n, next) => { const s = ctx.createBufferSource(); s.buffer = n.b; s.loop = true; s.loopEnd = n.end; s.connect(next); s.start(0, Math.random() * n.end); return s; }, tone = (type, f, next) => { const o = ctx.createOscillator(); o.type = type; o.frequency.value = f; o.connect(next); o.start(); return o; };
function build() {
  const guard = ctx.createDynamicsCompressor(); guard.threshold.value = -12; guard.ratio.value = 6; guard.connect(ctx.destination); out = gain(0, guard);
  const room = ctx.createBuffer(2, 4.5 * ctx.sampleRate, ctx.sampleRate); for (let c = 0; c < 2; c++) { const x = room.getChannelData(c); let q = 0; for (let i = 0; i < x.length; i++) { const t = i / x.length; q += (Math.random() * 2 - 1 - q) * (.55 - .45 * t); x[i] = q * (1 - t) ** 3.2; } }
  const wide = ctx.createConvolver(); wide.buffer = room; wide.connect(gain(.9, out)); hall = wide; const white = noise(6), brown = noise(9, true), send = (g, k) => { g.connect(gain(k, hall)); return g; };
  const L = {}; parts = { L, white, brown };
  { const g = send(gain(0, out), .6); tone('sine', 55, gain(.42, g)); tone('sine', 82.5, gain(.16, g)); tone('triangle', 110, gain(.12, g)); loop(white, filter('bandpass', 620, .4, gain(.10, g))); L.star = g; }      // the white hole: an even hum and the rush of what flies out, then a held breath before the flash
  { const g = send(gain(0, out), .7), f = filter('lowpass', 340, .5, gain(2.4, g)); loop(brown, f); L.rise = g; }
  // What a camera on the ground hears of the blow has a side: the shape of a head tells ahead from behind. All of it goes two ways, all round and through `way`, and aim() says which is open.
  { const way = ctx.createPanner(); way.panningModel = 'HRTF'; way.distanceModel = 'linear'; way.rolloffFactor = 0; way.connect(gain(1.3, out)); parts.way = way; parts.round = gain(1, out); parts.there = gain(0, way); parts.from = gain(1, parts.round); parts.from.connect(parts.there); }
  { const g = send(gain(0, parts.from), .25), f = filter('lowpass', 420, .6, g); loop(brown, f); parts.low = f; L.roar = g; }
  { const g = send(gain(0, out), .9); [440, 554.4, 659.3, 880].forEach((f, i) => { const v = gain(.032, g); tone('sine', f, v); tone('sine', .11 + .07 * i, gain(.024, v.gain)); }); L.glow = g; }
  { const g = send(gain(0, out), .55), f = filter('bandpass', 380, .7, g); loop(white, f); const slow = tone('sine', .13, gain(170, f.frequency)); L.wind = g; void slow; }
  { const g = send(gain(0, parts.from), .2), f = filter('lowpass', 190, .8, g); loop(brown, f); const v = gain(.3, g); loop(white, filter('bandpass', 900, .5, v)); tone('sine', 7.3, gain(.18, v.gain)); L.fire = g; }
  { const g = send(gain(0, out), .2); [[.09, 620], [.125, 900]].forEach(([r, f]) => { const v = gain(.3, g); loop(white, filter('lowpass', f, .3, v)); tone('sine', r, gain(.24, v.gain)); }); L.sea = g; }
  { const f = filter('lowpass', 900, .3, out), g = gain(0, f); f.connect(gain(.8, hall)); parts.voices = [...Array(12)].map((_, k) => { const i = k % 6; const v = gain(0, g), o = [tone('sawtooth', 110, gain(.16, v)), tone('triangle', 110, gain(.5, v))]; o[0].detune.value = -6 + i * 2.5; o[1].detune.value = 5 - i * 2; return { v, o }; }); L.pad = g; }
}
// Nothing here slides in pitch: a tone that falls sounds like a toy. A blow is a low chord that swells and dies, with the rumble of brown noise under it.
function boom(k, note) {
  const t = now() + .01, long = 1.8 + 4.5 * k, f = hz(note - 12 * (note > 40)), soft = .05 + .10 * (1 - k);
  for (const [m, a, d] of [[1, 1, 1], [1.5, .34, .7], [2, .20, .5]]) { const o = ctx.createOscillator(), g = ctx.createGain(); o.frequency.value = f * m; g.gain.setValueAtTime(0, t); g.gain.linearRampToValueAtTime(.48 * k * a, t + soft); g.gain.exponentialRampToValueAtTime(.0006, t + long * d); o.connect(g); g.connect(parts.from); g.connect(gain(.35, hall)); o.start(t); o.stop(t + long * d); }
  const n = ctx.createBufferSource(), h = ctx.createGain(), w = ctx.createBiquadFilter(); n.buffer = parts.brown.b; w.type = 'lowpass'; w.frequency.value = 140 + 900 * k * k; h.gain.setValueAtTime(0, t); h.gain.linearRampToValueAtTime(1.15 * k, t + soft * .6); h.gain.exponentialRampToValueAtTime(.0008, t + long); n.connect(w).connect(h); h.connect(parts.from); h.connect(gain(.6, hall)); n.start(t, Math.random() * 2); n.stop(t + long);
}
// A breath of the chord: comes and goes in seconds.
function bell(note, k) { const t = now() + .02, f = hz(note); for (const [m, a, d] of [[1, 1, 5], [2, .16, 3.6]]) { const o = ctx.createOscillator(), g = ctx.createGain(); o.frequency.value = f * m; g.gain.setValueAtTime(0, t); g.gain.linearRampToValueAtTime(.06 * k * a, t + d * .35); g.gain.linearRampToValueAtTime(0, t + d); o.connect(g); g.connect(hall); g.connect(gain(.3, out)); o.start(t); o.stop(t + d); } }
function thud(k) { const t = now() + .01, n = ctx.createBufferSource(), w = filter('lowpass', 90 + 160 * Math.random() ** 2, .5, gain(2.2, out)), g = ctx.createGain(); n.buffer = parts.white.b; g.gain.setValueAtTime(0, t); g.gain.linearRampToValueAtTime(k * (.10 + .22 * Math.random()), t + .02); g.gain.exponentialRampToValueAtTime(.0005, t + .55); n.connect(g).connect(w); w.connect(gain(.6, hall)); n.start(t, Math.random() * 4); n.stop(t + .6); }
function at(s, plays) {
  if (!ctx || !open) return; const l = layers(s), t = performance.now(), dt = Math.min(.1, (t - moved) / 1000), step = s - was; moved = t; if (ctx.state !== 'running' && on && !document.hidden) ctx.resume().catch(() => {});
  if (plays !== ran || s >= LAST !== ended) { ran = plays; ended = s >= LAST; level(); } for (const k in parts.L) to(parts.L[k].gain, l[k] * { star: .55, rise: .5, roar: .75, glow: .6, pad: .42, wind: .5, fire: .5, sea: .6 }[k], k === 'rise' ? .03 : .12);
  parts.low.frequency.setTargetAtTime(160 + 1100 * Math.max(Math.exp(-Math.max(0, s - F) / 2.5), s > SUN + C.HIT ? .4 * Math.exp((SUN + C.HIT - s) / 3) : 0, s > SUN + C.STRIKE ? .6 * Math.exp((SUN + C.STRIKE - s) / 3) : 0), now(), .1);
  // A new chord comes in on voices that were silent, the old one fades: no note is drawn to another.
  const c = chord(s); if (c !== tuned && t - turned > 1600) { tuned = c; turned = t; bank = 6 - bank; parts.voices.forEach((v, i) => { const n = i >= bank && i < bank + 6 && c[i - bank]; if (n) for (const o of v.o) o.frequency.setValueAtTime(hz(n), now()); to(v.v.gain, n ? .30 / Math.sqrt(c.length) : 0, n ? .55 : .30); }); }
  if (plays && on && step > 0 && step < .5) { for (const [q, k, n] of BLOWS) if (was < q && s >= q) boom(k, n); toll += dt * 1.1 * bells(s); if (toll > 1) { toll = -Math.random() * .8; const n = c[1 + Math.floor(Math.random() * (c.length - 1))]; bell(n + 12 * (n < 50 ? 2 : 1), .5 + .5 * Math.random()); } knock += dt * 6 * stones(s); if (knock > 1) { knock = -Math.random(); thud(stones(s)); } }
  was = s;
}
// From the names at the end of the film the music dies away over some seconds, but not under words of the teller; a pause before them stops it at once.
const LAST = (C.LOGO ?? C.END) - .01;
function level() { if (out) to(out.gain, open && on && (ended ? under : ran) ? volume() ** 2 * 1.3 * (under ? .38 : 1) : 0, !open || !on ? .35 : ended && !under ? 1.7 : ran ? .25 : .35); }
// A finger allows sound only when it is lifted, a mouse already when it is pressed.
const TOUCHES = ['pointerdown', 'pointerup', 'touchend', 'click', 'keydown'], loud = yes => { if (window.GENESIS_LOUD) window.GENESIS_LOUD(yes); };
const wake = () => { if (ctx && open && on) ctx.resume().catch(() => {}); };
function aim(x) {
  if (!parts || !ctx) return; const on = x != null; if (on !== !!parts.aimed) { parts.aimed = on; to(parts.round.gain, on ? .25 : 1, .1); to(parts.there.gain, on ? 1 : 0, .1); } if (!on) return;
  const a = x * Math.PI / 180, p = parts.way; if (p.positionX) { to(p.positionX, Math.sin(a), .05); to(p.positionZ, -Math.cos(a), .05); } else p.setPosition(Math.sin(a), 0, -Math.cos(a)); }
window.GenesisUniverseSound = { at, aim, foot() { if (on && ran && parts) { boom(.34, 36); thud(.8); } }, get on() { return on; }, get ctx() { return open ? ctx : null; }, get volume() { return volume(); }, under(x) { if (under !== !!x) { under = !!x; level(); } }, set(x) { on = !!x; loud(on && open); try { localStorage.setItem('genesis-film-sound', on ? 'on' : 'off'); } catch (e) {} wake(); level(); },
  open(context) {
    const S = window.GenesisSound && GenesisSound.site; site = !!(S && S.on); if (site) S.on = false;      // the sound of the scene under the film rests
    const A = window.AudioContext || window.webkitAudioContext; if (!A) return; ctx = context || ctx || window.GENESIS_FILM_AUDIO || (window.GENESIS_FILM_AUDIO = new A()); if (!parts) build(); open = true; ran = ended = false; was = -1; tuned = null; loud(on); wake(); for (const e of TOUCHES) addEventListener(e, wake, true); },
  close() { loud(false); if (!open) return; open = false; level(); for (const e of TOUCHES) removeEventListener(e, wake, true); const c = ctx; setTimeout(() => { if (!open && c) c.suspend().catch(() => {}); }, 1500); const S = window.GenesisSound && GenesisSound.site; if (site && S) S.on = true; site = false; } };
document.addEventListener('visibilitychange', () => { if (ctx && open) document.hidden ? ctx.suspend().catch(() => {}) : wake(); });
})();
