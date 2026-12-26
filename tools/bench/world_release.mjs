// Is the next scene slower than the one on the site? Twelve places people stop at, both scenes side by side in one run; to be asked before a release.
//   node tools/bench/world_release.mjs NOW NEXT OUT.json [--card] [--phone] [--only forest,snow] [--rounds 4] [--size 320x200] [--shots DIR] [--rest DIR]
//   node tools/bench/world_release.mjs --table OUT.json [...]
//   node tools/bench/world_release.mjs --serve PORT DIR [--rest DIR]      the same page for another bench, world_pace.mjs with --webkit: http://127.0.0.1:PORT/bench.html
// NOW and NEXT may carry an address: 'DIR?packs=1' opens the page with it, so one build is compared with itself under a switch.
// NOW: a checkout of gh-pages. NEXT: another one (the branch site-check), or what examples/world/build.sh made, alone or as world/ in a folder beside alien/ and films/ of examples/site; what it lacks is taken from NOW. Needs playwright.
// --rest DIR: two builds are compared with each other, and what both lack is taken from this checkout of gh-pages.
// Ends with 0: may go out, 1: stop and look (the limits are below), 2: the measurement failed.
// Without --card SwiftShader draws, a video card made of the processor: only the difference of the two scenes means something there, never the milliseconds.
// --card: the installed Chrome on the real card, 1600x1000; there a place that no longer keeps 30 pictures a second stops the release too. --phone: the light settings of a phone. --thrift N: the step of view.thrift() both hold, where there is one.
// How it is made fair: the clock of both pages stands at the same day and chance gives them the same numbers; a page draws only when it is asked to; both make the same small turns there
// and back, in turns (now, next, next, now), so whoever else uses the machine disturbs both. A picture is over when a pixel of it has been read back: `ms` is all of it, `work` what
// the page itself did, the rest the card. The number after ± tells how sure a difference is, percent; one inside it says nothing.
import fs from 'node:fs'; import http from 'node:http'; import path from 'node:path'; import { createRequire } from 'node:module'; import { execFileSync } from 'node:child_process';
// picture: the mean difference of two pictures, of 255, from which on the two scenes do not show the same thing: the table says so, and the time is then the price of what came or went.
// Percent the next scene may lose, and what must be lost at the same time in plain units, so that a tiny place does not stop a release.
const LIMIT = { place: 10, all: 5, memory: 10, memoryMB: 60, load: 25, loadS: 3, card: 1000 / 30, picture: 12 };
const args = process.argv.slice(2), opt = (k, d) => { const i = args.indexOf(k); return i < 0 ? d : args.splice(i, 2)[1]; }, flag = k => { const i = args.indexOf(k); if (i >= 0) args.splice(i, 1); return i >= 0; };
const mean = a => a.reduce((s, x) => s + x, 0) / a.length, mid = a => { const s = [...a].sort((x, y) => x - y), n = s.length; return n ? (s[n - 1 >> 1] + s[n >> 1]) / 2 : NaN; }, percent = (a, b) => (b / a - 1) * 100, sign = x => `${x > 0 ? '+' : x < 0 ? '−' : ''}${Math.abs(x).toFixed(0)} %`;

/// The price of a picture, ms, from rounds of dozens of pictures. Whoever else uses the machine only makes a picture longer, never shorter, and shadows make some pictures dear in a steady
/// order: so every dozen is sorted, and of each rank the least counts.
const price = rounds => { const dozens = rounds.flatMap(f => Array.from({ length: Math.floor(f.length / 12) }, (_, i) => f.slice(i * 12, i * 12 + 12).sort((a, b) => a - b))); return mean(Array.from({ length: 12 }, (_, k) => Math.min(...dozens.map(d => d[k])))); };
/// Percent between the two and how sure that is: what it would have been without one round or another.
const compare = (a, b) => { const by = percent(price(a), price(b)), n = a.length, without = a.map((_, i) => percent(price(a.filter((_, j) => j !== i)), price(b.filter((_, j) => j !== i)))), m = mean(without); return { by, spread: 2 * Math.sqrt((n - 1) / n * without.reduce((s, x) => s + (x - m) ** 2, 0)) }; };

/// What the numbers mean: {rows, whole, stops: [why the release waits], broken: [places that did not measure]}.
export function judge(r) {
  // Where the clouds have parted, one eye in a cloud and the other in clear air, a slower picture says nothing of the build.
  const parted = p => p.drifts && !p.error && p.differs > LIMIT.picture && (q => q.by - q.spread > LIMIT.place)(compare(p.now.rounds, p.next.rounds));
  const rows = r.places.filter(p => !p.error && !parted(p)).map(p => {
    const { by, spread } = compare(p.now.rounds, p.next.rounds), now = price(p.now.rounds), next = price(p.next.rounds);
    return { name: p.name, now, next, by, spread, work: percent(p.now.work, p.next.work), draws: [p.now.draws, p.next.draws], kTris: [p.now.kTris, p.next.kTris], load: [p.now.load, p.next.load], memory: [p.now.memory, p.next.memory], given: [p.now.given ?? 0, p.next.given ?? 0], whole: p.now.share >= .98 && p.next.share >= .98, other: p.differs > LIMIT.picture, again: p.again };
  }), broken = [...r.places.filter(p => p.error).map(p => `${p.name}: ${p.error}`), ...r.places.filter(parted).map(p => `${p.name}: облака разошлись, картинки разные`), ...rows.filter(q => q.spread > LIMIT.place && q.by - q.spread <= LIMIT.place && q.by + q.spread > LIMIT.place).map(q => `${q.name}: разброс ${q.spread.toFixed(0)} % больше порога`)], stops = [];
  for (const q of rows) {
    if (q.by - q.spread > LIMIT.place) stops.push(`${q.name}: кадр дольше на ${q.by.toFixed(0)} %`);
    if (r.card && q.next > LIMIT.card && q.now <= LIMIT.card) stops.push(`${q.name}: меньше 30 кадров в секунду`);
  }
  const all = (Math.exp(rows.reduce((s, q) => s + Math.log1p(q.by / 100), 0) / rows.length) - 1) * 100, sum = (k, i) => rows.reduce((s, q) => s + q[k][i], 0), top = (k, i) => Math.max(...rows.map(q => q[k][i])), start = [r.start.now, r.start.next];
  const doubt = Math.hypot(...rows.map(q => q.spread)) / rows.length, whole = { all, doubt, load: [sum('load', 0), sum('load', 1)], memory: [top('memory', 0), top('memory', 1)], given: [top('given', 0), top('given', 1)], start };
  if (all - doubt > LIMIT.all) stops.push(`все места в среднем: кадр дольше на ${all.toFixed(0)} %`);
  // With a card the side that opened second weighs a gigabyte less, even when both are one build: there only what was given to the card is judged.
  if (!r.card && percent(...whole.memory) > LIMIT.memory && whole.memory[1] - whole.memory[0] > LIMIT.memoryMB) stops.push(`память: больше на ${percent(...whole.memory).toFixed(0)} %`);
  if (percent(...whole.given) > LIMIT.memory && whole.given[1] - whole.given[0] > LIMIT.memoryMB) stops.push(`память карты: больше на ${percent(...whole.given).toFixed(0)} %`);
  if (percent(...whole.load) > LIMIT.load && whole.load[1] - whole.load[0] > LIMIT.loadS) stops.push(`загрузка мест: дольше на ${percent(...whole.load).toFixed(0)} %`);
  return { rows, whole, stops, broken };
}
export function table(r) {
  const { rows, whole, stops, broken } = judge(r), out = [], word = q => q.by - q.spread > LIMIT.place ? '**СТОП**' : Math.abs(q.by) <= Math.max(q.spread, 3) ? 'так же' : q.by > 0 ? 'медленнее' : 'быстрее';
  out.push(`${r.card ? 'Настоящая видеокарта' : 'Программная видеокарта: миллисекунды годятся только для сравнения двух сборок'} (${r.renderer}), ${r.size}${r.phone ? ', настройки телефона' : ''}${(r.sharp ?? 1) < 1 ? `, картинка уменьшена до ${r.sharp}` : ''}. Было: ${r.now}. Стало: ${r.next}.`, '');
  out.push('| Место | Кадр, мс | Разница | Итог | Работа процессора | Команд рисования | Тысяч треугольников | Загрузка, с | Память, МБ | Отдано карте, МБ |', '|---|---|---|---|---|---|---|---|---|---|');
  for (const q of rows) out.push(`| ${q.name} | ${q.now.toFixed(1)} → ${q.next.toFixed(1)} | ${sign(q.by)} ± ${q.spread.toFixed(0)} | ${word(q)}${q.whole ? '' : ', место не догрузилось'}${q.other ? ', картинка другая' : ''}${q.again ? `, ${q.again.length > 2 ? 'несколько раз' : 'дважды'}: ${q.again.map(sign).join(' и ')}` : ''} | ${sign(q.work)} | ${q.draws.join(' → ')} | ${q.kTris.join(' → ')} | ${q.load.map(x => x.toFixed(1)).join(' → ')} | ${q.memory.join(' → ')} | ${q.given.join(' → ')} |`);
  if (rows.length) out.push('', `Все места вместе: кадр ${sign(whole.all)} ± ${whole.doubt.toFixed(0)}, запуск ${whole.start.map(x => x.toFixed(1)).join(' → ')} с, загрузка мест ${whole.load.map(x => x.toFixed(0)).join(' → ')} с, память в пике ${whole.memory.join(' → ')} МБ${r.card ? ' (зависит от порядка открытия, в решение не входит)' : ''}.`);
  for (const b of broken) out.push(`Не измерено: ${b}`);
  out.push('', stops.length ? `Выпуск остановить: ${stops.join('; ')}.` : broken.length ? 'Решать рано: измерены не все места.' : 'Можно выпускать: ни один порог не превышен.'); return out.join('\n');
}
const main = import.meta.url === `file://${process.argv[1]}` || fs.realpathSync(process.argv[1]) === new URL(import.meta.url).pathname;
if (main && flag('--table')) { for (const f of args) console.log(table(JSON.parse(fs.readFileSync(f, 'utf8'))) + '\n'); process.exit(0); }

// The places. go: a place for view.go(), at: seconds of the film, born: seconds after its Sun is born, walk: a walk among animals, system: FOLDER#N, a system of FOLDER/systems.json, each side's own; bench#0 is velora.json beside this file, the first one of the constructor. sun: degrees west of the place where the Sun stands.
const PLACES = {
  'лес': { go: { body: 'earth', lat: -3, lon: -62, distance: 150, tilt: 75 } },
  'хвойный лес': { extra: true, go: { body: 'earth', lat: 46.75, lon: -121.95, distance: 150, tilt: 78 }, season: 90 },
  'снег': { go: { body: 'earth', lat: 46.55, lon: 7.98, distance: 1500, tilt: 65 }, season: 280, clear: true },
  'облака у земли': { drifts: 7, go: { body: 'earth', lat: 5, lon: -30, distance: 9000, tilt: 80 } },
  'облака с высоты': { drifts: 7, go: { body: 'earth', lat: 5, lon: -30, distance: 1.5e5, tilt: 40 } },
  'море': { extra: true, go: { body: 'earth', lat: -16.6, lon: 145.9, distance: 30, tilt: 78 } },
  // Water, for a change of it: from high above, at the shore, a river that ends in the sea, a planet of nothing but sea, and from below. dive: the depth, m.
  'море с высоты': { extra: true, go: { body: 'earth', lat: -22.06, lon: 48.07, distance: 4000, tilt: 60 } }, 'берег': { extra: true, go: { body: 'earth', lat: -22.060057, lon: 48.060864, distance: 8, tilt: 80 } }, 'река у моря': { extra: true, go: { body: 'earth', lat: -22.059142, lon: 48.057641, distance: 60, tilt: 70 } },
  'Миллер': { extra: true, system: 'films#0', go: { body: 'film-miller', lat: 5, lon: 40, distance: 30, tilt: 80 } }, 'под водой': { extra: true, go: { body: 'earth', lat: -16.6, lon: 145.85, distance: 20, tilt: 60 }, dive: 5 }, 'берег ближе': { extra: true, go: { body: 'earth', lat: -22.06055, lon: 48.05864, distance: 4, tilt: 80 } },
  'лава': { go: { body: 'earth', lat: 37.745, lon: 15.0, distance: 900, tilt: 65 }, clear: true },
  'стадо': { walk: 'amboseli' },
  'Луна': { go: { body: 'moon', lat: 26.13, lon: 3.63, distance: 30, tilt: 70 } },
  'лес Леты': { system: 'alien#3', go: { body: 'life-lethe', lat: -13.8479, lon: 119.8765, distance: 80, tilt: 80 } },
  'лес Аэры': { system: 'alien#0', go: { body: 'life-aera', lat: -13.4607, lon: 120.8816, distance: 80, tilt: 80 } },
  'река': { system: 'films#0', go: { body: 'film-edmunds', lat: -14.5254, lon: 62.0339, distance: 60, tilt: 75 } },
  'фильм: паутина галактик': { at: 100 }, 'фильм: рождение планет': { born: 9 },
  // Only when --only names them.
  // Where one plant close to the camera, moved by a change of the groves, must not decide: from higher up, and a few kilometres aside.
  'Аэра с 400 м': { extra: true, system: 'alien#0', go: { body: 'life-aera', lat: -13.4607, lon: 120.8816, distance: 400, tilt: 65 } }, 'Аэра в стороне': { extra: true, system: 'alien#0', go: { body: 'life-aera', lat: -13.41, lon: 120.84, distance: 80, tilt: 80 } },
  'лес Мороси': { extra: true, system: 'alien#6', go: { body: 'life-moros', lat: 13.406139, lon: -.565266, distance: 80, tilt: 80 } },
  // Among the trunks of a forest; turf from 30 and 10 centimetres, looking down at 45 degrees.
  'стволы Велоры': { extra: true, system: 'bench#0', go: { body: 'my-p2', lat: 2, lon: 100, distance: 8, tilt: 84, heading: 60 } },
  'дёрн 30 см': { extra: true, system: 'bench#0', go: { body: 'my-p2', lat: -31.459699, lon: 122.589501, distance: .42, tilt: 45 } }, 'дёрн 10 см': { extra: true, system: 'bench#0', go: { body: 'my-p2', lat: -31.459699, lon: 122.589501, distance: .14, tilt: 45 } },
  // Fur: the herd nearest to the place, from a distance and from close by; it walks, so look at the pictures. Mammoths of an invented planet, and two kinds of the Earth.
  'мамонты 30 м': { extra: true, system: 'alien#3', go: { body: 'life-lethe', lat: -59.2189068, lon: -116.69374268, distance: 30, tilt: 80, heading: 150 }, sun: [-21, -61], herd: 'gen:life-lethe:374' }, 'мамонты 9 м': { extra: true, system: 'alien#3', go: { body: 'life-lethe', lat: -59.2189068, lon: -116.69374268, distance: 9, tilt: 80, heading: 150 }, sun: [-21, -61], herd: 'gen:life-lethe:374' },
  'бизоны': { extra: true, go: { body: 'earth', lat: 44.65, lon: -110.45, distance: 15, tilt: 80 }, herd: 'bison' }, 'олени': { extra: true, go: { body: 'earth', lat: 68.5, lon: 25, distance: 15, tilt: 80 }, herd: 'reindeer' },
  'лес сверху': { extra: true, go: { body: 'earth', lat: 48.6, lon: 8.2, distance: 1000, tilt: 70 } }, 'саванна сверху': { extra: true, go: { body: 'earth', lat: -2.65, lon: 37.25, distance: 1000, tilt: 70 } },
  'среди стволов': { extra: true, go: { body: 'earth', lat: 48.6, lon: 8.2, distance: 10, tilt: 80 } }, 'джунгли': { extra: true, go: { body: 'earth', lat: -3, lon: -62, distance: 60, tilt: 75 } }, 'саванна': { extra: true, go: { body: 'earth', lat: -2.69, lon: 37.25, distance: 14, tilt: 83, heading: 168 } }, 'луг': { extra: true, go: { body: 'earth', lat: 47, lon: 8.5, distance: 3, tilt: 70 } }, 'Марс 100 м': { extra: true, go: { body: 'mars', lat: -14, lon: -170, distance: 200, tilt: 60 } }, 'Марс 1 м': { extra: true, go: { body: 'mars', lat: -14, lon: -170, distance: 3, tilt: 70 } }, 'луг 100 м': { extra: true, go: { body: 'earth', lat: 47, lon: 8.5, distance: 200, tilt: 60 } }, 'Альпы': { extra: true, go: { body: 'earth', lat: 46.5, lon: 8, distance: 1500, tilt: 65 } },
};

// The ground itself from 2, 8 and 60 centimetres, looking down at 45 degrees to the north, the Sun 35 degrees high: where sand meets rubble, rubble alone, a meadow, ice under some snow.
for (const [name, body, at, lon] of [['стык', 'mercury', { 2: 1.000044, 8: 1.000042, 60: 1.00003 }, -98.99998], ['щебень', 'mercury', { 2: 1, 8: 1, 60: 1 }, -99], ['луг', 'earth', { 2: 48.5, 8: 48.5, 60: 48.5 }, 70], ['лёд', 'earth', { 2: 72.5, 8: 72.5, 60: 72.5 }, -38]])
  for (const [cm, lat] of Object.entries(at)) PLACES[`почва ${name} ${cm} см`] = { extra: true, go: { body, lat, lon, distance: cm / 100 * Math.SQRT2, tilt: 45 }, sun: [lat - 55, lon] };

/// Before the page's own scripts: the same day, the same chance, and pictures only when they are asked for.
const before = () => {
  // The clock of the page: it goes by itself while a place loads; in measured pictures it makes the same step each time, so that both sides redraw the same shadows and the same wind.
  const true_ = performance.now.bind(performance); let shift = 0, stands = null; const page = () => stands ?? true_() + shift; performance.now = page;
  const day = Date.UTC(2026, 5, 21, 12), real = Date, t0 = page(), now = () => Math.floor(day + page() - t0);
  window.Date = class extends real { constructor(...a) { a.length ? super(...a) : super(now()); } static now() { return now(); } };
  let seed = 7; Math.random = () => { seed = seed + 0x6D2B79F5 | 0; let t = Math.imul(seed ^ seed >>> 15, 1 | seed); t = t + Math.imul(t ^ t >>> 7, 61 | t) ^ t; return ((t ^ t >>> 14) >>> 0) / 4294967296; };
  const raf = window.requestAnimationFrame.bind(window), B = window.__bench = { free: true, sharp: 1, draws: 0, corners: 0, get asked() { return queue.size; } }; let queue = new Map(), id = 0;
  window.requestAnimationFrame = f => { queue.set(++id, f); return id; }; window.cancelAnimationFrame = i => { queue.delete(i); };
  const run = t => { const q = queue; queue = new Map(); for (const f of q.values()) try { f(t); } catch (e) { setTimeout(() => { throw e; }); } };
  const loop = () => { if (B.free) run(page()); raf(loop); }; raf(loop);
  const P = WebGL2RenderingContext.prototype; for (const [k, n, m] of [['drawArrays', 2], ['drawElements', 1], ['drawArraysInstanced', 2, 3], ['drawElementsInstanced', 1, 4], ['drawRangeElements', 3]]) { const f = P[k]; P[k] = function (...a) { B.draws++; B.corners += a[n] * (m ? a[m] : 1); if (B.skip && k !== 'drawArrays') return; return f.apply(this, a); }; }
  // What the page gave the card to keep, byte for byte: textures with their levels, depth and buffers. A processor that plays the card keeps packed pictures unpacked too, so its own memory says little.
  const kept = new WeakMap(), C = WebGL2RenderingContext, wide = { [C.R8]: 1, [C.R8UI]: 1, [C.RG8]: 2, [C.R16F]: 2, [C.R16UI]: 2, [C.DEPTH_COMPONENT16]: 2, [C.RGBA16F]: 8, [C.RG32F]: 8, [C.RGBA16UI]: 8, [C.RGBA16I]: 8, [C.RGBA32F]: 16, [C.RGBA32UI]: 16, [C.LUMINANCE]: 1, [C.ALPHA]: 1, [C.RED]: 1 }; B.given = 0; B.sorts = {};
  const bytes = (f, w, h, d) => { const half = [0x83F0, 0x83F1, 0x8C4C, 0x8C4D, 0x8DBB, 0x8DBC, 0x9270, 0x9271, 0x9274, 0x9275, 0x9276, 0x9277].includes(f), packed = half || f >= 0x83F0 && f <= 0x83F3 || f >= 0x8C4C && f <= 0x8C4F || f >= 0x8DBB && f <= 0x8E8F || f >= 0x9270 && f <= 0x9279; return packed ? Math.ceil(w / 4) * Math.ceil(h / 4) * d * (half ? 8 : 16) : w * h * d * (wide[f] || 4); };
  const bound = { [C.TEXTURE_2D]: C.TEXTURE_BINDING_2D, [C.TEXTURE_3D]: C.TEXTURE_BINDING_3D, [C.TEXTURE_2D_ARRAY]: C.TEXTURE_BINDING_2D_ARRAY, [C.RENDERBUFFER]: C.RENDERBUFFER_BINDING, [C.ARRAY_BUFFER]: C.ARRAY_BUFFER_BINDING, [C.ELEMENT_ARRAY_BUFFER]: C.ELEMENT_ARRAY_BUFFER_BINDING, [C.UNIFORM_BUFFER]: C.UNIFORM_BUFFER_BINDING, [C.PIXEL_UNPACK_BUFFER]: C.PIXEL_UNPACK_BUFFER_BINDING, [C.PIXEL_PACK_BUFFER]: C.PIXEL_PACK_BUFFER_BINDING, [C.COPY_WRITE_BUFFER]: C.COPY_WRITE_BUFFER_BINDING, [C.COPY_READ_BUFFER]: C.COPY_READ_BUFFER_BINDING, [C.TRANSFORM_FEEDBACK_BUFFER]: C.TRANSFORM_FEEDBACK_BUFFER_BINDING };
  const count = (sort, size, n) => { const e = B.sorts[sort] ||= [0, 0]; e[0] += size; e[1] += n; if (!e[0]) delete B.sorts[sort]; };
  const keep = (g, target, part, size, sort) => { const o = g.getParameter(bound[target] || C.TEXTURE_BINDING_CUBE_MAP); if (!o) return; const all = kept.get(o) || new Map(), was = all.get(part); kept.set(o, all); if (was) { B.given -= was[0]; count(was[1], -was[0], -1); } B.given += size; count(sort, size, 1); all.set(part, [size, sort]); };
  const levels = (n, f, w, h, d, solid) => { let sum = 0; for (let i = 0; i < n; i++) sum += bytes(f, Math.max(w >> i, 1), Math.max(h >> i, 1), solid ? Math.max(d >> i, 1) : d); return sum; };
  for (const [k, size] of Object.entries({
    texStorage2D: (t, n, f, w, h) => ['', levels(n, f, w, h, t === C.TEXTURE_CUBE_MAP ? 6 : 1)], texStorage3D: (t, n, f, w, h, d) => ['', levels(n, f, w, h, d, t === C.TEXTURE_3D)], renderbufferStorage: (t, f, w, h) => ['', bytes(f, w, h, 1)], renderbufferStorageMultisample: (t, n, f, w, h) => ['', bytes(f, w, h, Math.max(n, 1))],
    texImage2D: (t, l, f, w, h) => typeof h === 'number' && typeof w === 'number' && [t + ':' + l, bytes(f, w, h, 1)], texImage3D: (t, l, f, w, h, d) => [t + ':' + l, bytes(f, w, h, d)], compressedTexImage2D: (t, l, f, w, h) => [t + ':' + l, bytes(f, w, h, 1)], compressedTexImage3D: (t, l, f, w, h, d) => [t + ':' + l, bytes(f, w, h, d)],
    bufferData: (t, x, use, at, n) => ['', typeof x === 'number' ? x : n ? n * (x.BYTES_PER_ELEMENT || 1) : x ? x.byteLength - (at || 0) * (x.BYTES_PER_ELEMENT || 1) : 0] })) { const f = P[k]; P[k] = function (...a) { const s = size(...a); if (s) keep(this, a[0], ...s, k === 'bufferData' ? 'buffers' : `${k.replace(/Storage|Image|compressed/g, '')} ${k.startsWith('tex') || k.startsWith('comp') ? a.slice(3, k.endsWith('3D') ? 6 : 5).join('x') : a.slice(-2).join('x')} ${'0x' + (typeof a[k.endsWith('Multisample') || k.startsWith('tex') || k.startsWith('comp') ? 2 : 1] === 'number' ? a[k.endsWith('Multisample') || k.startsWith('tex') || k.startsWith('comp') ? 2 : 1] : 0).toString(16)}`); return f.apply(this, a); }; }
  for (const k of ['deleteTexture', 'deleteBuffer', 'deleteRenderbuffer']) { const f = P[k]; P[k] = function (o) { if (o && kept.has(o)) { for (const [n, sort] of kept.get(o).values()) { B.given -= n; count(sort, -n, -1); } kept.delete(o); } return f.call(this, o); }; }
  const wait = ms => new Promise(r => setTimeout(r, ms)), px = new Uint8Array(4);
  /// Waits until the card has drawn everything.
  const done = () => { const g = window.view.canvas.getContext('webgl2'), was = g.getParameter(g.READ_FRAMEBUFFER_BINDING), pack = g.getParameter(g.PIXEL_PACK_BUFFER_BINDING); g.bindFramebuffer(g.READ_FRAMEBUFFER, null); g.bindBuffer(g.PIXEL_PACK_BUFFER, null); g.readPixels(0, 0, 1, 1, g.RGBA, g.UNSIGNED_BYTE, px); g.bindFramebuffer(g.READ_FRAMEBUFFER, was); g.bindBuffer(g.PIXEL_PACK_BUFFER, pack); };
  /// `n` pictures, the camera a little further after each: [[all of it, the page's own part], ...], ms.
  B.frames = async (n, step) => {
    const v = window.view, out = []; B.draws = B.corners = 0; done(); stands = page();
    for (let i = 0, idle = 0; i < n && idle < 400;) { if (step) step(i); stands += 34; const f = v.state().frames, a = true_(); run(stands); if (v.state().frames === f) { idle++; await wait(2); continue; } const b = true_(); done(); out.push([true_() - a, b - a]); if (B.look) { B.look = false; const c = document.createElement('canvas'), k = c.getContext('2d'); c.width = 32; c.height = 20; k.drawImage(v.canvas, 0, 0, 32, 20); B.small = [...k.getImageData(0, 0, 32, 20).data].filter((_, i) => i % 4 < 3); B.seen = v.canvas.toDataURL('image/jpeg', .9); } i++; idle = 0; await wait(0); }
    shift = stands - true_(); stands = null; if (out.length < n) throw new Error('the scene does not draw'); return out;
  };
  /// Until everything a place needs is there: seconds. Things are made ready a piece a picture. Where the processor draws (B.soft), the meshes are left out meanwhile and only the
  /// passes that fill textures are drawn, or a forest would load for ten minutes: there this is the time of the page and its workers, not of the card.
  B.nudge = () => window.view.turn(.01, 0);
  B.settle = async (limit, ready) => {
    const v = window.view, a = true_(); let calm = 0, last = a; B.free = !B.soft; B.skip = B.soft;
    // A forest takes the pictures of its far trees one form a picture: what still waits is waited for, unless nothing has moved for forty seconds.
    let said = null, since = 0; const still = () => { const w = v.cosmic ? '' : v.waits(); if (w !== said) { said = w; since = true_(); } return !w || true_() - since > 40000; };
    const until = async () => { for (calm = 0; true_() - a < limit;) { B.nudge(); if (B.soft) { run(page()); done(); await wait(v.memory().jobs.some(n => n > 0) ? 60 : 10); } else await wait(100); const s = v.state(); if (!s.flying && (!ready || ready()) && (v.cosmic || s.share >= .98) && !v.building && still()) { if (!calm++) last = true_(); if (calm > 5) break; } else calm = 0; } };
    // Trees and grass come piece by piece after the ground: it is ready when two dozens of pictures one after another draw as much.
    const much = async () => { const was = B.corners, f = v.state().frames; while (v.state().frames < f + 12 && true_() - a < limit) { B.nudge(); if (B.soft) { run(page()); done(); } await wait(5); } return (B.corners - was) / Math.max(v.state().frames - f, 1); };
    await until(); for (let was = await much(), i = 0; i < 30 && true_() - a < limit; i++) { await wait(200); const now = await much(), same = Math.abs(now - was) <= was * .01; was = now; if (same) break; last = true_(); }
    if (B.soft) { B.skip = false; await until(); }
    return { load: ((calm > 5 ? last : true_()) - a), share: v.cosmic ? 1 : v.state().share, waits: v.waits() };
  };
};
const PAGE = `<!doctype html><meta charset="utf-8"><base href="/"><style>html,body{margin:0;height:100%;background:#000;overflow:hidden}canvas{width:100%;height:100%;display:block}</style><canvas id="canvas"></canvas><script src="world/world.js"></script><script src="world/cosmos.js"></script><script>
GenesisWorld.mount(document.querySelector('canvas'), { solar: 'solar/', craft: 'craft/', live: null, aircraft: '', start: 'earth', jd: 2461213, workers: 2, lean: LEAN, globes: id => ['earth', 'mars', 'venus'].includes(id) ? 'atlas/' + id + '/globe/' : null }).then(v => { window.view = v; v.satellites(false); v.traffic({ planes: false, trains: false }); }, e => { window.failed = e.message; });</script>`;
const TYPES = { html: 'text/html', js: 'text/javascript', json: 'application/json', css: 'text/css', wasm: 'application/wasm', webp: 'image/webp', jpg: 'image/jpeg', png: 'image/png', svg: 'image/svg+xml' };
/// One folder over the others: the first that has the file gives it.
const serve = (dirs, page, port = 0) => new Promise(ok => { const s = http.createServer((q, a) => {
  const u = path.normalize(decodeURIComponent(q.url.split('?')[0])).replace(/^\/+/, ''), type = { 'content-type': TYPES[u.split('.').pop()] || 'application/octet-stream', 'accept-ranges': 'bytes' }; if (u === 'bench.html') { a.writeHead(200, { 'content-type': 'text/html' }); return a.end(page); }
  if (u === 'bench/systems.json') { a.writeHead(200, type); return a.end(fs.readFileSync(new URL('velora.json', import.meta.url))); }
  const f = dirs.map(([d, under]) => under ? u.startsWith(under) ? path.join(d, u.slice(under.length)) : '' : path.join(d, u)).find(f => f && fs.existsSync(f) && fs.statSync(f).isFile()); if (!f) { a.writeHead(404); return a.end(); }
  const b = fs.readFileSync(f), r = /bytes=(\d+)-(\d*)/.exec(q.headers.range || ''); if (!r) { a.writeHead(200, type); return a.end(b); } const from = +r[1], to = Math.min(b.length - 1, r[2] ? +r[2] : 1e12); a.writeHead(206, { ...type, 'content-range': `bytes ${from}-${to}/${b.length}` }); a.end(b.subarray(from, to + 1));
}).listen(port, '127.0.0.1', () => ok(s)); });
const layers = (dir, under) => fs.existsSync(path.join(dir, 'world', 'world.js')) ? [[dir, ''], ...under] : [[dir, 'world/'], ...under];
const split = a => { const i = a.indexOf('?'); return i < 0 ? [a, ''] : [a.slice(0, i), a.slice(i)]; };
const about = dir => { const f = [path.join(dir, 'world', 'COMMIT.txt'), path.join(dir, 'COMMIT.txt')].find(f => fs.existsSync(f)); return f ? fs.readFileSync(f, 'utf8').split('\n')[0].replace(/^(\w{9})\w*/, '$1') : path.basename(path.resolve(dir)); };
/// Megabytes as the system counts them: of the page and the card's process together; without a card, of the page, and what it gave the card is added.
const weigh = pids => pids.reduce((sum, pid) => { try { if (process.platform === 'darwin') { const m = /Footprint:\s*([\d.]+)\s*(KB|MB|GB)/i.exec(execFileSync('footprint', ['-p', String(pid)], { encoding: 'utf8', maxBuffer: 1 << 26 })); return sum + m[1] * { KB: 1 / 1024, MB: 1, GB: 1024 }[m[2].toUpperCase()] * 1.048576; }
  return sum + [...fs.readFileSync(`/proc/${pid}/smaps_rollup`, 'utf8').matchAll(/Private_\w+:\s+(\d+)/g)].reduce((s, m) => s + +m[1], 0) * 1024 / 1e6; } catch { return sum; } }, 0);

async function open(chromium, dirs, o, query = '') {
  const server = await serve(dirs, PAGE.replace('LEAN', o.phone)), browser = await chromium.launch(o.card ? { channel: 'chrome', headless: false, args: [`--window-size=${o.W + 20},${o.H + 140}`, '--disable-backgrounding-occluded-windows', '--disable-renderer-backgrounding'] } : { args: ['--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist', '--disable-gpu-watchdog'] });
  const page = await browser.newPage({ viewport: { width: o.W, height: o.H }, deviceScaleFactor: 1 }), root = await browser.newBrowserCDPSession(), side = { errors: [], page }; page.setDefaultTimeout(0);
  page.on('pageerror', e => side.errors.push(e.message)); page.on('crash', () => side.errors.push('the page has crashed')); await page.addInitScript(before); if (!o.card && !o.phone) await page.addInitScript(() => { __bench.soft = true; });      // a phone whose meshes are left out while it loads often stays without its forest for good
  const t = Date.now(); await page.goto(`http://127.0.0.1:${server.address().port}/bench.html${query}`);
  await page.waitForFunction(() => window.view || window.failed, null, { timeout: 300000, polling: 200 }); const bad = await page.evaluate(() => window.failed); if (bad) throw new Error(bad); side.start = (Date.now() - t) / 1000;
  side.do = (f, x) => page.evaluate(f, x); side.shot = file => page.evaluate(() => { __bench.free = false; __bench.look = true; return __bench.frames(1, () => view.turn(.01, 0)).then(() => [__bench.seen, __bench.small]); }).then(([d, small]) => { if (file) fs.writeFileSync(file, Buffer.from(d.split(',')[1], 'base64')); return small; });
  side.weigh = async () => { const given = (await side.do(() => __bench.given)) / 1e6, all = (await root.send('SystemInfo.getProcessInfo')).processInfo.filter(p => p.type === 'renderer' || o.card && p.type === 'GPU').map(p => p.id); const kept = await side.do(() => { const m = view.memory(); return { heap: [m.engine, ...m.workers].map(n => Math.round(n / 1e6)), sorts: Object.entries(__bench.sorts).sort((a, b) => b[1][0] - a[1][0]).slice(0, 40).map(([k, [n, of]]) => `${k}: ${of}, ${(n / 1e6).toFixed(1)} MB`) }; }); return { kept, given: Math.round(given), memory: Math.round(weigh(all) + (o.card ? 0 : given)) }; }; side.close = async () => { await browser.close(); server.close(); }; return side;
}
const arrive = async (side, p, limit) => side.do(async ([p, limit]) => {
  const v = window.view, B = window.__bench, film = p.at !== undefined || p.born !== undefined; B.free = true; v.sharp(B.sharp); B.nudge = () => v.turn(.01, 0);
  if (!film && v.cosmic) v.cosmos(false); if (!p.walk && v.walking) await v.walk(null);
  if (film) { if (!v.cosmic) { await v.cosmos(true); await v.webbed; } v.moment(GenesisCosmos.moment(p.at ?? GenesisCosmos.SUN + p.born), 0); return B.settle(limit); }
  const [dir, n] = (p.system || '').split('#'), system = dir && (await (await fetch(dir + '/systems.json')).json()).systems[n];
  if (system && !B.joined?.has(system.star.id)) { await v.system(system); (B.joined ||= new Set()).add(system.star.id); }
  if (p.walk) { await v.walk(await (await fetch('world/walk/' + p.walk + '.json')).json()); return B.settle(limit); }
  const { body, lat, lon } = p.go;
  // Whoever has dived swims on, and would stay a metre over the next place.
  const dived = v.mode === 'swim'; if (dived) { B.free = true; v.surface(); for (let i = 0; i < 200 && v.mode === 'swim'; i++) await new Promise(r => setTimeout(r, 50)); }
  if (dived || v.state().body !== body) { v.go({ body, lat, lon, distance: 6e6, tilt: 0, fly: false }); for (let i = 0; i < 600 && (v.state().body !== body || dived && v.mode !== 'orbit'); i++) await new Promise(r => setTimeout(r, 100)); }
  if (p.season !== undefined) v.season(p.season); else v.sunOver(null);
  const [sunLat, sunLon] = p.sun || [lat > 0 ? 10 : -10, lon - 25], place = { heading: 0, ...p.go };
  // The ground comes after the camera, higher or lower than it was thought to be. A hand that turns the camera meanwhile leaves it where the eye is, a centimetre or a kilometre above the new ground: so here the
  // Sun asks for the next picture, not the hand, and whoever has loaded a place is sent there once more.
  B.nudge = () => v.sunOver(sunLat, sunLon);
  let load = 0, r, s; for (let i = 0; i < 3; i++) {
    // The animals of an invented planet are counted on the page, half a minute or more after its ground.
    if (p.herd && i) { B.free = true; let h = null; for (const from = Date.now(); !h && Date.now() - from < 240000; await new Promise(r => setTimeout(r, 1000))) { if (v.settled) await v.settled(); const w = v.living, all = w && w.table.planets[body]; if (all && all.kinds.some(k => (k.id || k.file) === p.herd)) h = await v.find(p.herd, { lat, lon }); } if (!h) throw new Error(`nobody by the name of ${p.herd} among ${((v.living || { table: { planets: {} } }).table.planets[body] || { kinds: [] }).kinds.map(k => k.id || k.file).join(' ').slice(0, 150)}`); place.lat = h.lat; place.lon = h.lon; }
    v.go({ ...place, fly: false }); await new Promise(r => setTimeout(r, 500)); if (!i) { v.sunOver(sunLat, sunLon); v.fair(p.clear ? { body, lat, lon, km: 60 } : null); }
    r = await B.settle(limit, () => v.state().body === body); load += r.load; s = v.state(); if (i && p.dive) { B.free = true; v.dive({ body, lat, lon, depth: p.dive, heading: 40, look: -8 }); r = await B.settle(limit); s = v.state(); if (v.mode !== 'swim') throw new Error('the camera is not under water: ' + v.mode); return { ...r, load: load + r.load, stands: [s.lat, s.lon, s.altitude] }; } if (i && Math.abs(s.distance / p.go.distance - 1) < .1 && Math.abs(s.tilt - (p.go.tilt || 0)) < 3) return { ...r, load, stands: [s.lat, s.lon, s.altitude] };
  } throw new Error(`the camera does not stand where it was sent: ${s.distance.toFixed(2)} m from the ground instead of ${p.go.distance}`);
}, [p, limit]);
const measure = (side, n) => side.do(async n => { const v = window.view, B = window.__bench; B.free = false; v.sharp(B.sharp); const f = await B.frames(n, i => v.turn(i < n / 2 ? 3 : -3, 0)); return { f, size: v.canvas.width + 'x' + v.canvas.height, draws: Math.round(B.draws / n), kTris: Math.round(B.corners / n / 3000) }; }, n);

export { PLACES, open, arrive, measure, layers, price, compare };
if (main && args.includes('--serve')) { const port = +opt('--serve'), rest = opt('--rest'); await serve(layers(args[0], rest ? layers(rest, []) : []), PAGE.replace('LEAN', flag('--phone')), port); console.log(`http://127.0.0.1:${port}/bench.html`); }
else if (main) {
  const card = flag('--card'), phone = flag('--phone'), rounds = +opt('--rounds', 4), only = opt('--only'), shots = opt('--shots'), rest = opt('--rest'), thrift = +opt('--thrift', 0), sharp = +opt('--sharp', 1), limit = +opt('--limit', 240) * 1000, [W, H] = opt('--size', card ? '1600x1000' : '320x200').split('x').map(Number), [a, b, out] = args, [now, askNow] = split(a || ''), [next, askNext] = split(b || '');
  if (!out) { console.error('NOW NEXT OUT.json'); process.exit(2); }
  const require = createRequire(process.cwd() + '/'), { chromium } = require('playwright'), result = { now: about(now) + askNow, next: about(next) + askNext, card, phone, sharp, size: `${W}x${H}`, limits: LIMIT, start: {}, places: [] }, sides = {}; if (shots) fs.mkdirSync(shots, { recursive: true });
  try {
    for (const [k, dirs] of [['now', layers(now, rest ? layers(rest, []) : [])], ['next', layers(next, layers(rest || now, []))]]) { sides[k] = await open(chromium, dirs, { card, phone, W, H }, k === 'now' ? askNow : askNext); result.start[k] = sides[k].start; await sides[k].do(() => __bench.settle(20000)); await sides[k].do(() => { __bench.free = false; }); }
    result.renderer = await sides.now.do(() => { const g = view.canvas.getContext('webgl2'), e = g.getExtension('WEBGL_debug_renderer_info'); return g.getParameter(e ? e.UNMASKED_RENDERER_WEBGL : g.RENDERER); });
    for (const [name, p] of Object.entries(PLACES)) {
      if (only ? !only.split(',').includes(name) : p.extra) continue; const row = { name, drifts: p.drifts }, began = Date.now(), order = result.places.length % 2 ? ['next', 'now'] : ['now', 'next']; result.places.push(row);
      const once = async (row, at = p) => {
        const come = async k => { if (thrift) await sides[k].do(n => { if (view.thrift) view.thrift(n); }, thrift); const { load, share, waits, stands } = await arrive(sides[k], at, limit); row[k] = { load: load / 1000, share, waits, stands, works: [], rounds: [] }; }; for (const k of order) await sides[k].do(n => { __bench.sharp = n; }, sharp); if (card) for (const k of order) await come(k); else await Promise.all(order.map(come));      // without a card half the time goes on loading: both at once, two threads for each
        // A phone draws 1.2 million pixels at most (world.js). Whoever loads slowly with its settings is drawn a fifth smaller to a side, and in full again only after forty quick pictures or, if that went to and fro, hundreds: both sides are waited for.
        if (phone) for (const k of order) if (!await sides[k].do(async () => { const v = window.view, B = window.__bench, full = () => v.canvas.width >= Math.floor(v.canvas.clientWidth * devicePixelRatio * Math.min(1, Math.sqrt(1.2e6 / (v.canvas.clientWidth * v.canvas.clientHeight * devicePixelRatio ** 2))) * B.sharp) - 2; B.free = false; v.sharp(B.sharp); B.skip = B.soft; for (let i = 0; i < 90 && !full(); i++) await B.frames(10, () => v.turn(.01, 0)); B.skip = false; return full(); })) throw new Error('the scene goes on drawing a smaller picture');
        const small = {}; for (const k of order) small[k] = await sides[k].shot(shots && path.join(shots, `${name.replace(/[: ]+/g, '-')}-${k}.jpg`)); row.differs = +mean(small.now.map((x, i) => Math.abs(x - small.next[i]))).toFixed(1);
        // One round to warm up. Shadows are drawn anew every third, fourth or sixth picture, so a round is a dozen of them or several, up to four seconds of them where they are fast.
        const warm = {}; for (const k of order) warm[k] = await measure(sides[k], 12); const n = 12 * Math.min(10, Math.max(1, Math.round(4000 / 12 / mean(warm.now.f.map(x => x[0])))));
        for (let i = 0; i < rounds; i++) for (const k of i % 2 ? ['next', 'now'] : ['now', 'next']) { const m = await measure(sides[k], n); row[k].rounds.push(m.f.map(x => +x[0].toFixed(2))); row[k].works.push(...m.f.map(x => x[1])); row[k].size = m.size; row[k].draws = m.draws; row[k].kTris = m.kTris; }
        if (row.now.size !== row.next.size) throw new Error(`the pictures are not of one size: ${row.now.size} and ${row.next.size}`);
        if (row.now.stands) { const [a, b] = [row.now.stands[2], row.next.stands[2]]; row.apart = +(Math.max(a / b, b / a) - 1).toFixed(3); if (row.apart > (p.herd ? .4 : .1)) throw new Error(`the cameras stand at different heights: ${a.toFixed(2)} and ${b.toFixed(2)} m`); }
        for (const k of order) { row[k].work = mid(row[k].works); delete row[k].works; Object.assign(row[k], await sides[k].weigh()); }
        return row;
      };
      try {
        await once(row); const slow = r => (q => q.by - q.spread > LIMIT.place || q.spread > LIMIT.place)(compare(r.now.rounds, r.next.rounds));
        // Clouds that drifted elsewhere look like a slower scene: a place over the limit, or one that cannot be told, is left and seen again, and the better of the two counts.
        // The wind carries clouds on while a place loads, longer on one side than on the other: then degrees further, up to three times, until both see much the same.
        const by = r => compare(r.now.rounds, r.next.rounds).by, tries = [by(row)];
        for (let i = 1; i < (p.drifts ? 4 : 2) && slow(row); i++) {
          for (const k of order) await arrive(sides[k], { go: { body: 'moon', lat: 0, lon: 0, distance: 1e6, tilt: 0 } }, 30000);
          const next = await once({ name }, p.drifts ? { ...p, go: { ...p.go, lon: p.go.lon + p.drifts * i } } : p), alike = r => r.differs <= LIMIT.picture; tries.push(by(next));
          if (p.drifts && alike(next) !== alike(row) ? alike(next) : by(next) < by(row) || !slow(next)) Object.assign(row, next); if (p.drifts && alike(row)) break;
        }
        if (tries.length > 1) row.again = tries.map(x => +x.toFixed(1));
      } catch (e) { row.error = e.message.split('\n')[0].slice(0, 200); }
      row.took = Math.round((Date.now() - began) / 1000); console.error(name, row.error || (q => `${sign(q.by)} ± ${q.spread.toFixed(1)}`)(compare(row.now.rounds, row.next.rounds)), `${row.took} с`); fs.writeFileSync(out, JSON.stringify(result, null, 1));
    }
    result.errors = { now: sides.now.errors, next: sides.next.errors }; fs.writeFileSync(out, JSON.stringify(result, null, 1));
  } catch (e) { console.error('stopped: ' + e.message); process.exitCode = 2; } finally { for (const s of Object.values(sides)) await s.close().catch(() => {}); }
  if (!process.exitCode) { console.log(table(result)); const j = judge(result); process.exitCode = j.stops.length ? 1 : j.broken.length || !j.rows.length ? 2 : 0; } process.exit();
}
