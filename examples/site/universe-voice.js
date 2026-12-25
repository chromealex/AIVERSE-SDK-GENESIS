// The teller of the history of the Universe (universe.js): one recorded line for each chapter (but those in SILENT), in the language of the film (window.GENESIS_FILM_TONGUE, explore.js). The voice is synthetic, the page says so.
//
//   GenesisUniverseVoice.open(starts)    the film stands; starts: the seconds at which its chapters begin
//   GenesisUniverseVoice.at(s, plays)    every frame, after the sound: a line begins at its cue, stops with the film and goes on from the same word
//   await GenesisUniverseVoice.ready()   the first line has come, or there is none, or some seconds have passed
//   GenesisUniverseVoice.leap(s)         the film itself goes on from another second: the line that is being told is not cut
//   GenesisUniverseVoice.set(on)         the button of the voice, remembered; the button of the sound silences the voice too
//
// Recordings: universe-voice/<language>/<line, two digits>.mp3, their lengths in universe-voice/index.json, both made by tools/site/voice.py from tools/site/voice/<language>.json.
(() => {
'use strict';
// A line begins this long after its chapter; the longer waits leave room for the blow of the asteroid.
const LATE = { 0: .8, 36: .8, 46: 1, 47: 1.2, 48: 1.6, 50: .3 }, cue = (starts, i) => starts[i] + (LATE[i] ?? .5);
// The line about the Earth of today is told over two chapters: the second of them changes only the words on the screen. Nor is anything told over the fall seen from the glade: it has its own sounds.
// SILENT: both, counted among the chapters. From here on the lines are counted without them.
const SILENT = [49, 52], told = starts => starts.filter((_, i) => !SILENT.includes(i));
if (typeof module !== 'undefined') { module.exports = { cue, told }; return; }

const HOME = new URL('universe-voice/', document.baseURI).href, V = window.GENESIS_V || '', S = window.GenesisUniverseSound, T = window.GENESIS_FILM_TONGUE || window.T.tongue(), TARDY = 1.5;      // a line later than this is left out
let on = true, open = false, missing = false, starts = [], index = null, lang = '', takes = [], line = null, was = -1; try { on = localStorage.getItem('genesis-film-voice') !== 'off'; } catch (e) {}
const lengths = () => index && index[lang], heard = () => on && S.on && S.ctx;
/// The line, decoded when it is needed and the one after it ahead of time; a failed one is asked for again after a while.
function take(i) {
  if (!lengths() || i < 0 || i >= starts.length || !S.ctx) return null; const t = takes[i]; if (t && !(t.failed && performance.now() - t.failed > 4000)) return t; const mine = takes[i] = {};
  fetch(`${HOME}${lang}/${String(i).padStart(2, '0')}.mp3${V}`).then(r => { if (!r.ok) throw new Error(r.status); return r.arrayBuffer(); }).then(b => new Promise((ok, no) => S.ctx.decodeAudioData(b, ok, no))).then(b => { mine.sound = b; }).catch(() => { mine.failed = performance.now(); }); return mine;
}
function speak(i, from) {
  const c = S.ctx, n = c.createBufferSource(), g = c.createGain(), t = c.currentTime + .02, b = takes[i].sound; n.buffer = b; g.gain.setValueAtTime(0, t); g.gain.linearRampToValueAtTime(S.volume, t + (from ? .12 : .01)); n.connect(g); g.connect(c.destination); n.start(t, from);
  const mine = line = { i, n, g, zero: t - from, left: 0, runs: true, done: false }; n.onended = () => { if (line === mine && mine.runs) { mine.done = true; S.under(false); } }; S.under(true);
}
function rest() { if (!line || !line.runs || line.done) return; const c = S.ctx, t = c.currentTime; line.left = Math.max(0, t - line.zero); line.runs = false; line.g.gain.cancelScheduledValues(t); line.g.gain.setTargetAtTime(0, t, .03); line.n.stop(t + .2); S.under(false); }
function at(s, plays) {
  if (!open) return; if (Math.abs(s - was) > .4) { rest(); line = null; } const over = !plays && s >= window.GenesisCosmos.END - .01; was = s;
  let i = -1; while (i + 1 < starts.length && cue(starts, i + 1) <= s) i++; if (on) { take(i < 0 ? 0 : i); take(i + 1); } for (const k in takes) if (k < i - 1 || k > i + 2) delete takes[k];      // decoded, all the lines together take 80 MB
  if (!heard() || !plays && !over) return rest(); if (over && !(line && line.runs)) return;
  if (line && line.i === i) { if (!line.runs && !line.done && plays) speak(i, line.left); return; }
  if (line && line.runs && !line.done) return;      // the line before is still being told
  if (i >= 0 && s - cue(starts, i) < TARDY && takes[i] && takes[i].sound) speak(i, 0);
}
/// The first line can be told (or nothing has to be waited for): the film begins with it, not before it.
async function ready(most = 7000) {
  const end = performance.now() + most; while (open && heard() && performance.now() < end) { if (missing) return; if (index) { if (!lengths()) return; const t = take(0); take(1); if (t && (t.sound || t.failed)) return; } await new Promise(ok => setTimeout(ok, 50)); }
}
function turn() { rest(); line = null; takes = []; lang = T.code; }
window.GenesisUniverseVoice = { at, ready, leap(s) { was = s; }, get on() { return on; }, get able() { return !!lengths(); }, set(x) { on = !!x; if (!on) rest(); try { localStorage.setItem('genesis-film-voice', on ? 'on' : 'off'); } catch (e) {} },
  open(at) { starts = told(at); open = true; was = -1; turn(); if (!index) fetch(HOME + 'index.json' + V).then(r => r.ok ? r.json() : null).then(x => { index = x; missing = !x; }).catch(() => { missing = true; }); }, close() { rest(); line = null; open = false; takes = []; } };
T.onchange(() => { if (open) turn(); });
})();
