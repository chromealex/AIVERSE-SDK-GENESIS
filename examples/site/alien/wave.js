// How a people spreads over the galaxy: a map with years under it. The wave is worked out beforehand (tools/world/waves.py, src/Diaspora.h, docs/starfaring.md);
// the page only draws it, so a phone has no work with it beyond some thousands of lines.
//   GenesisWave.has(id)                 is there a wave of the people of this planet; true only after GenesisWave.know()
//   GenesisWave.open(id, name)          the map over the page; Escape, the cross or a click beside it closes it
//   GenesisWave.at(wave, i, year)       kpc: where a place is in that year, x to the left from the Sun's side, y up to the centre (for tests)
(function () {
  'use strict';
  const T = window.T || Object.assign((t, v) => t.replace(/\{(\w+)\}/g, (m, k) => v && k in v ? v[k] : m), { num: (x, d = 0) => x.toLocaleString('ru-RU', { maximumFractionDigits: d }) });
  const here = document.currentScript ? document.currentScript.src.replace(/[^/]*$/, '') : 'alien/', V = window.GENESIS_V || '';
  // Six colours for the branches of the tree; which first colony a branch goes back to matters less than that there are several.
  const CLANS = ['#ffb04a', '#ff7a5c', '#ffd680', '#e88cbe', '#bedc78', '#78d6c8'], WHO = ['во сне', 'за одну жизнь', 'кораблём поколений', 'замороженными клетками', 'записью, по которой их вырастят', 'вместе со своей звездой'];
  // From the centre of the galaxy, kpc: x to the galactic centre from the Sun, y the way the disc turns. Only the side they lie to is true on the map.
  const OUT = { 'Карликовая галактика в Стрельце': [17.1, 2.5, 5], 'Большое Магелланово Облако': [-1.1, -41, 9], 'Малое Магелланово Облако': [14.9, -38, 7], 'Андромеда': [-378.9, 612.7, 15] };
  const HALF = 22.5, REACH = 20, KPC = 3.15576e7 / 3.0857e19, spin = r => 230e3 * KPC / Math.max(r, .001) * Math.min(1, .25 + .75 * r / 1.2) / 1;
  let told = null, asking = null, el = null; const files = {};
  const know = () => asking = asking || fetch(here + 'waves.json' + V).then(r => r.ok ? r.json() : {}).then(j => told = j).catch(() => { asking = null; return told = null; });
  async function wave(id) {
    if (files[id]) return files[id]; const b = await (await fetch(here + 'waves/' + id + '.bin' + V)).arrayBuffer(), n = b.byteLength / 9, u = k => new Uint16Array(b.slice(k * n * 2, (k + 1) * n * 2)), info = told[id];
    const w = { n, info, r: Float32Array.from(u(0), v => v / 1000), turn: Float32Array.from(u(1), v => v / 65536 * 2 * Math.PI), year: Float32Array.from(u(2), v => v / 65535 * info.last), from: u(3), clan: new Uint8Array(b, n * 8, n) };
    w.spin = w.r.map(spin); w.x = new Float32Array(n); w.y = new Float32Array(n); return files[id] = w;
  }
  const at = (w, i, year) => { const a = w.turn[i] - w.spin[i] * year; return [-w.r[i] * Math.sin(a), w.r[i] * Math.cos(a)]; };
  const count = (w, year) => { let a = 0, b = w.n; while (a < b) { const m = a + b >> 1; if (w.year[m] <= year) a = m + 1; else b = m; } return a; };
  const years = y => y < 1e6 ? T('{n} тыс. лет', { n: T.num(y / 1e3, 0) }) : T('{n} млн лет', { n: T.num(y / 1e6, 1) });
  // Four fifths of the slider are the wave, the rest is the way to Andromeda.
  const whole = w => Math.max(w.info.last, ...w.info.outside.map(o => o.year)) * 1.02, toYear = (w, k) => k <= .8 ? k / .8 * w.info.last : w.info.last + (k - .8) / .2 * (whole(w) - w.info.last);
  const soft = (() => { let c = null; return () => { if (c) return c; c = document.createElement('canvas'); c.width = c.height = 32; const g = c.getContext('2d'), q = g.createRadialGradient(16, 16, 0, 16, 16, 16); q.addColorStop(0, 'rgba(255,255,255,.75)'); q.addColorStop(1, 'rgba(255,255,255,0)'); g.fillStyle = q; g.fillRect(0, 0, 32, 32); return c; }; })();

  function draw(s) {
    const { w, canvas, year } = s, g = canvas.getContext('2d'), W = canvas.width, k = W / (2 * HALF), px = x => W / 2 + x * k, py = y => W / 2 - y * k, n = count(w, year), hot = year - Math.max(3e4, year * .06), dpr = s.dpr;
    for (let i = 0; i < n; i++) { const a = w.turn[i] - w.spin[i] * year; w.x[i] = px(-w.r[i] * Math.sin(a)); w.y[i] = py(w.r[i] * Math.cos(a)); }
    g.globalCompositeOperation = 'source-over'; g.globalAlpha = 1; g.fillStyle = '#000'; g.fillRect(0, 0, W, W); if (s.sky.complete && s.sky.naturalWidth) { g.globalAlpha = .62; g.drawImage(s.sky, px(-18), py(18), 36 * k, 36 * k); g.globalAlpha = 1; }
    // Where they live the light of the stars goes through their sheets and comes out as warmth.
    const L = s.low, m = L.getContext('2d'), q = L.width / W, d = 1.5 * k * q, dot = soft(); m.globalCompositeOperation = 'source-over'; m.clearRect(0, 0, L.width, L.width); for (let i = 0; i < n; i++) m.drawImage(dot, w.x[i] * q - d / 2, w.y[i] * q - d / 2, d, d);
    m.globalCompositeOperation = 'source-in'; m.fillStyle = '#d8761f'; m.fillRect(0, 0, L.width, L.width); g.imageSmoothingEnabled = true; g.globalCompositeOperation = 'color'; g.drawImage(L, 0, 0, W, W); g.globalCompositeOperation = 'screen'; g.globalAlpha = .16; g.drawImage(L, 0, 0, W, W); g.globalAlpha = 1;
    g.globalCompositeOperation = 'lighter'; g.lineCap = 'round'; for (const young of [false, true]) for (let c = 0; c < CLANS.length; c++) { g.beginPath(); for (let i = 1; i < n; i++) if (w.clan[i] % CLANS.length === c && (w.year[i] > hot) === young) { const f = w.from[i]; g.moveTo(w.x[f], w.y[f]); g.lineTo(w.x[i], w.y[i]); } g.strokeStyle = CLANS[c]; g.globalAlpha = young ? .95 : .42; g.lineWidth = (young ? 1.5 : .8) * dpr; g.stroke(); }
    g.globalCompositeOperation = 'source-over'; g.globalAlpha = 1; g.font = `500 ${12.5 * dpr}px Geologica, system-ui, sans-serif`; g.textBaseline = 'middle';
    const word = (t, x, y, side) => { g.textAlign = side < 0 ? 'right' : side > 0 ? 'left' : 'center'; g.lineWidth = 4 * dpr; g.strokeStyle = 'rgba(0,0,0,.75)'; g.strokeText(t, x, y); g.fillStyle = '#fff'; g.fillText(t, x, y); };
    const hx = w.n ? px(at(w, 0, year)[0]) : 0, hy = py(at(w, 0, year)[1]);
    for (const o of w.info.outside) { const p = OUT[o.name]; if (!p) continue; const f = Math.min(1, REACH / Math.hypot(p[0], p[1])), x = px(-p[1] * f), y = py(p[0] * f), r = p[2] * dpr * .8, there = year >= o.year, k_ = Math.max(0, Math.min(1, (year - o.left) / (o.year - o.left)));
      const c = g.createRadialGradient(x, y, 0, x, y, r * 1.6); c.addColorStop(0, there ? '#ffd9a0' : '#dfe8ff'); c.addColorStop(.35, there ? '#d8761fcc' : '#8ea6e088'); c.addColorStop(1, 'transparent'); g.fillStyle = c; g.beginPath(); g.ellipse(x, y, r * 1.6, r * (o.name === 'Андромеда' ? .7 : 1.2), -.5, 0, 7); g.fill();
      if (k_ > 0) { g.setLineDash([3 * dpr, 5 * dpr]); g.strokeStyle = '#ffffff70'; g.lineWidth = dpr; g.beginPath(); g.moveTo(hx, hy); g.lineTo(x, y); g.stroke(); g.setLineDash([]); if (k_ < 1) { g.fillStyle = '#fff'; g.beginPath(); g.arc(hx + (x - hx) * k_, hy + (y - hy) * k_, 3 * dpr, 0, 7); g.fill(); } }
      const right = x > W * .6, left = x < W * .4; word(T(o.name), Math.min(W - 6 * dpr, Math.max(6 * dpr, x + (right ? r : left ? -r : 0))), y + (r + 12 * dpr) * (y > W / 2 ? 1 : -1), right ? -1 : left ? 1 : 0); }
    g.strokeStyle = '#fff'; g.lineWidth = 1.6 * dpr; g.beginPath(); g.arc(hx, hy, 4.5 * dpr, 0, 7); g.stroke(); word(s.name, hx + 10 * dpr, hy + 10 * dpr, 1);
    const $ = q => el.querySelector(q); $('.year').textContent = year < 500 ? T('Год первого корабля') : T('Через {n}', { n: years(year) }); $('.share').textContent = T('Заселено {n} % Галактики', { n: T.num(n / w.n * 100, n / w.n < .01 ? 1 : 0) });
    const gone = w.info.outside.filter(o => year >= o.left).pop(), last = [...w.info.outside].sort((a, b) => a.year - b.year), came = last.filter(o => year >= o.year).pop(), next = last.find(o => year < o.year);
    $('.far').textContent = (came ? T('Первый корабль добрался: {name}.', { name: T(came.name) }) + ' ' : '') + (gone && next ? T('В пути: {name}, ещё {n}.', { name: T(next.name), n: years(next.year - year) }) : ''); $('input').setAttribute('aria-valuetext', $('.year').textContent);
  }
  /// The engine by its number in src/Thrust.h: way of pushing * 8 + source of force, then two digits of what is thrown and how fast. Empty for one without words.
  const ENGINES = { 9: 'свет звезды даёт ток, и поле разгоняет заряженные частицы', 12: 'слияние ядер даёт ток, и поле разгоняет заряженные частицы', 52: 'вспышки слияния ядер толкают плазму в магнитное горло' };
  const engine = (id, kmS) => { const words = ENGINES[Math.floor(id / 100)]; return words ? T('Двигатель: {how}. Струя летит {n} км/с.', { how: T(words), n: T.num(kmS, 0) }) : ''; };
  function close() { if (!el) return; cancelAnimationFrame(el.loop); removeEventListener('resize', el.sized); el.remove(); el = null; }
  async function open(id, name) {
    await know(); if (!told || !told[id]) return false; const w = await wave(id), i = w.info, beam = i.outside.find(o => o.push === 1); close(); el = document.createElement('dialog'); el.className = 'wave'; el.setAttribute('aria-label', T('Расселение по Галактике'));
    el.innerHTML = `<form method="dialog"><button aria-label="${T('Закрыть')}">×</button></form><canvas></canvas><div class="told"><h2></h2><b class="year"></b><span class="share"></span><p class="far" aria-live="off"></p><div class="run"><button type="button" class="play"></button><input type="range" min="0" max="1000" step="1" value="0" aria-label="${T('Годы')}"></div><p class="how"></p><p class="how"></p><p class="how"></p><small></small></div>`;
    const canvas = el.querySelector('canvas'), input = el.querySelector('input'), play = el.querySelector('.play'), how = el.querySelectorAll('.how'), s = { w, canvas, name, year: 0, dpr: 1, low: document.createElement('canvas'), sky: new Image() }; s.low.width = s.low.height = 256;
    el.querySelector('h2').textContent = T('Расселение по Галактике') + ': ' + name; how[0].textContent = T('До следующей звезды {ly} световых лет, это {years} лет {who}. Потом колония растёт {wait} лет и отправляет свои корабли.', { ly: T.num(i.hopLy, 0), years: T.num(i.first.years, 0), who: T(WHO[i.first.who]), wait: T.num(i.wait, 0) });
    how[1].textContent = [engine(i.first.engine, i.first.exhaustKmS), beam ? T('К другим галактикам: {who}, корабль толкает луч из дома, {n} % скорости света.', { who: T(WHO[beam.who]), n: T.num(beam.light * 100, 0) }) : ''].filter(Boolean).join(' '); how[1].hidden = !how[1].textContent; how[2].textContent = T('Каждая колония становится своим народом. Цвет линии говорит, от какой первой колонии она пошла.'); el.querySelector('small').textContent = T('Это расчёт, а не предсказание: цены кораблей и рост народа приняты нами, быстрее света никто не летит. Другие галактики показаны ближе, чем они есть.');
    let asked = 0; const paint = () => { if (!asked) asked = requestAnimationFrame(() => { asked = 0; if (el) draw(s); }); }, show = k => { s.k = k; s.year = toYear(w, k); input.value = Math.round(k * 1000); paint(); };
    const sized = el.sized = () => { s.dpr = Math.min(2, devicePixelRatio || 1); const q = Math.round(canvas.clientWidth * s.dpr); if (q && canvas.width !== q) { canvas.width = canvas.height = q; paint(); } };
    let going = false, was = 0; const say = () => { play.textContent = going ? T('Пауза') : T('Показать волну'); }, step = t => { if (!going || !el) return; const dt = Math.min(.1, (t - was) / 1000); was = t; const k = s.k + dt / 24; show(Math.min(1, k)); if (k >= 1) { going = false; say(); return; } el.loop = requestAnimationFrame(step); };
    play.onclick = () => { going = !going; if (going) { if (s.k >= .999) show(0); was = performance.now(); el.loop = requestAnimationFrame(step); } say(); }; input.oninput = () => { going = false; say(); show(input.value / 1000); };
    el.addEventListener('close', close); el.addEventListener('click', e => { if (e.target === el) el.close(); }); el.addEventListener('keydown', e => e.stopPropagation()); s.sky.onload = paint; s.sky.src = here + '../galaxy.webp' + V; document.body.append(el); el.showModal(); sized(); addEventListener('resize', sized); say(); show(0);
    if (matchMedia('(prefers-reduced-motion: reduce)').matches) show(.4); else play.click(); return true;
  }
  window.GenesisWave = { know, has: id => !!(told && told[id]), engine, open, close, at, count, wave };
})();
