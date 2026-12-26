// How a people spreads over the galaxy: a map with years under it. The wave is worked out beforehand (tools/world/waves.py, src/Diaspora.h, docs/starfaring.md);
// the page only draws it, so a phone has no work with it beyond some thousands of lines.
//   GenesisWave.has(id)                 is there a wave of the people of this planet; true only after GenesisWave.know()
//   GenesisWave.ship(id)               the ship that goes first: {heads, aged, tonnes, fuel, long, ringKm, years, form}, or null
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
  const years = y => y >= 9.95e8 ? T('{n} млрд лет', { n: T.num(y / 1e9, 0), e: T.num(y / 1e8, 0) }) : y < 1e6 ? T('{n} тыс. лет', { n: T.num(y / 1e3, 0) }) : T('{n} млн лет', { n: T.num(y / 1e6, y < 1e7 ? 1 : 0) });
  // More than half of the slider is the wave, then the way to Andromeda, then on to a billion years, each step longer than the last.
  const LONG = 1e9, whole = w => Math.max(w.info.last, ...w.info.outside.map(o => o.year)) * 1.02;
  const toYear = (w, k) => { const a = w.info.last, b = whole(w); return k <= .6 ? k / .6 * a : k <= .72 ? a + (k - .6) / .12 * (b - a) : b * Math.pow(LONG / b, (k - .72) / .28); };
  // What becomes of the light of stars that have been lived at for so many years (`light` of waves.json): what is seen of it, what leaves as warmth, how warm.
  const lit = (w, name, age) => { const l = w.info.light, y = l.years; if (age <= y[0]) return l[name][0]; const k = Math.min((Math.log(age) - Math.log(y[0])) / (Math.log(y[y.length - 1]) - Math.log(y[0])) * (y.length - 1), y.length - 1.001), i = Math.floor(k); return l[name][i] + (l[name][i + 1] - l[name][i]) * (k - i); };
  // Colours of warmth by kelvin, dark red to white.
  const WARM = [[0, 40, 4, 30], [250, 110, 14, 50], [400, 214, 52, 24], [550, 255, 146, 38], [700, 255, 222, 130], [900, 255, 255, 240]];
  const warm = K => { let i = 1; while (i < WARM.length - 1 && WARM[i][0] < K) i++; const a = WARM[i - 1], b = WARM[i], k = Math.max(0, Math.min(1, (K - a[0]) / (b[0] - a[0]))); return [1, 2, 3].map(j => a[j] + (b[j] - a[j]) * k); };
  /// The galaxy as squares: how much is seen of the light of each, how much leaves it as warmth; and both for the whole, by where its stars are.
  const G = 96, sums = [new Float32Array(G * G), new Float32Array(G * G), new Float32Array(G * G), new Float32Array(G * G)];
  function dims(w, year) {
    const [n, seen, heat, kelvin] = sums, q = G / (2 * HALF); for (const a of sums) a.fill(0); let all = 0, left = 0, gone = 0, i = 0;
    // Of the same age, the same light: looked up once for each thousandth of the wave.
    const step = Math.max(w.info.last / 1500, 60), known = new Map(), of = age => { const k = age < 6000 ? -1 - Math.floor(Math.max(age, 0) / 60) : Math.floor(age / step); let v = known.get(k); if (!v) known.set(k, v = age < 0 ? [1, 0, 0] : [lit(w, 'seen', age), lit(w, 'heat', age), lit(w, 'kelvin', age)]); return v; };
    for (; i < w.n; i++) { const [x, y] = at(w, i, year), v = year < w.year[i] ? [1, 0, 0] : of(year - w.year[i]), much = Math.exp(w.r[i] / 9 - w.r[i] / 2.6); all += much; left += much * v[0]; gone += much * v[1];
      const gx = (x + HALF) * q - .5, gy = (HALF - y) * q - .5, cx = Math.round(gx), cy = Math.round(gy); for (let b = -2; b <= 2; b++) for (let a = -2; a <= 2; a++) { const X = cx + a, Y = cy + b; if (X < 0 || Y < 0 || X >= G || Y >= G) continue; const d = (X - gx) ** 2 + (Y - gy) ** 2, m = Math.exp(-d / 1.6), j = Y * G + X; n[j] += m; seen[j] += m * v[0]; heat[j] += m * v[1]; kelvin[j] += m * v[1] * v[2]; } }
    return { left: left / all, gone: gone / all };
  }
  /// The same squares as a picture to lay over the galaxy.
  function squares(s, infra) {
    const c = s.low, g = c.getContext('2d'), im = g.createImageData(G, G), [n, seen, heat, kelvin] = sums; for (let j = 0; j < G * G; j++) { const empty = .02, m = n[j] + empty; let v; if (infra) { const h = heat[j] / m; v = warm(heat[j] ? kelvin[j] / heat[j] : 0).map(x => x * Math.min(1, h * 1.25)); } else { const k = (seen[j] + empty) / m, t = 1 - k; v = [255 * (k + .05 * t), 255 * k, 255 * k]; } im.data[j * 4] = v[0]; im.data[j * 4 + 1] = v[1]; im.data[j * 4 + 2] = v[2]; im.data[j * 4 + 3] = 255; } g.putImageData(im, 0, 0); return c;
  }

  function draw(s) {
    const { w, canvas, year } = s, g = canvas.getContext('2d'), W = canvas.width, k = W / (2 * HALF), px = x => W / 2 + x * k, py = y => W / 2 - y * k, n = count(w, year), hot = year - Math.max(3e4, year * .06), dpr = s.dpr;
    for (let i = 0; i < n; i++) { const a = w.turn[i] - w.spin[i] * year; w.x[i] = px(-w.r[i] * Math.sin(a)); w.y[i] = py(w.r[i] * Math.cos(a)); }
    const all = dims(w, year), low = squares(s, s.infra), sky = s.sky.complete && s.sky.naturalWidth > 0; g.imageSmoothingEnabled = true; g.globalCompositeOperation = 'source-over'; g.globalAlpha = 1; g.fillStyle = '#000'; g.fillRect(0, 0, W, W);
    if (sky && !s.infra) { g.globalAlpha = .8; g.drawImage(s.sky, px(-18), py(18), 36 * k, 36 * k); g.globalAlpha = 1; g.globalCompositeOperation = 'multiply'; g.drawImage(low, 0, 0, W, W); }
    if (sky && s.infra) {
      // At this warmth a star itself hardly shines; what is seen are the sheets round it, as many as there are stars.
      const o = s.own, m = o.getContext('2d'); if (o.width !== W) o.width = o.height = W; m.globalCompositeOperation = 'source-over'; m.globalAlpha = 1; m.fillStyle = '#000'; m.fillRect(0, 0, W, W); m.drawImage(s.sky, px(-18), py(18), 36 * k, 36 * k); m.globalCompositeOperation = 'saturation'; m.fillStyle = '#808080'; m.fillRect(0, 0, W, W);
      g.globalAlpha = .16; g.drawImage(o, 0, 0); g.globalAlpha = 1; g.globalCompositeOperation = 'multiply'; g.fillStyle = '#7a5cff'; g.fillRect(0, 0, W, W); m.globalCompositeOperation = 'multiply'; m.drawImage(low, 0, 0, W, W); g.globalCompositeOperation = 'lighter'; g.drawImage(o, 0, 0); g.globalAlpha = .7; g.drawImage(o, 0, 0); g.globalAlpha = 1;
    }
    // After some turns of the galaxy nobody can tell any more who came from where.
    const fresh = Math.exp(-Math.max(0, year - w.info.last) / 1.2e7), old = (s.infra ? .10 : .13) * fresh;
    g.globalCompositeOperation = 'lighter'; g.lineCap = 'round'; for (const young of [false, true]) for (let c = 0; c < CLANS.length; c++) { g.beginPath(); if (young || old > .004) for (let i = 1; i < n; i++) if (w.clan[i] % CLANS.length === c && (w.year[i] > hot) === young) { const f = w.from[i]; g.moveTo(w.x[f], w.y[f]); g.lineTo(w.x[i], w.y[i]); } g.strokeStyle = CLANS[c]; g.globalAlpha = young ? .95 : old; g.lineWidth = (young ? 1.5 : .8) * dpr; g.stroke(); }
    g.globalCompositeOperation = 'source-over'; g.globalAlpha = 1; g.font = `500 ${12.5 * dpr}px Geologica, system-ui, sans-serif`; g.textBaseline = 'middle';
    const word = (t, x, y, side) => { g.textAlign = side < 0 ? 'right' : side > 0 ? 'left' : 'center'; g.lineWidth = 4 * dpr; g.strokeStyle = 'rgba(0,0,0,.75)'; g.strokeText(t, x, y); g.fillStyle = '#fff'; g.fillText(t, x, y); };
    const hx = w.n ? px(at(w, 0, year)[0]) : 0, hy = py(at(w, 0, year)[1]);
    for (const o of w.info.outside) { const p = OUT[o.name]; if (!p) continue; const f = Math.min(1, REACH / Math.hypot(p[0], p[1])), x = px(-p[1] * f), y = py(p[0] * f), r = p[2] * dpr * .8, there = year >= o.year, k_ = Math.max(0, Math.min(1, (year - o.left) / (o.year - o.left)));
      const c = g.createRadialGradient(x, y, 0, x, y, r * 1.6); c.addColorStop(0, there ? '#ffd9a0' : '#dfe8ff'); c.addColorStop(.35, there ? '#d8761fcc' : '#8ea6e088'); c.addColorStop(1, 'transparent'); g.fillStyle = c; g.beginPath(); g.ellipse(x, y, r * 1.6, r * (o.name === 'Андромеда' ? .7 : 1.2), -.5, 0, 7); g.fill();
      if (k_ > 0) { g.setLineDash([3 * dpr, 5 * dpr]); g.strokeStyle = '#ffffff70'; g.lineWidth = dpr; g.beginPath(); g.moveTo(hx, hy); g.lineTo(x, y); g.stroke(); g.setLineDash([]); if (k_ < 1) { g.fillStyle = '#fff'; g.beginPath(); g.arc(hx + (x - hx) * k_, hy + (y - hy) * k_, 3 * dpr, 0, 7); g.fill(); } }
      const right = x > W * .6, left = x < W * .4; word(T(o.name), Math.min(W - 6 * dpr, Math.max(6 * dpr, x + (right ? r : left ? -r : 0))), y + (r + 12 * dpr) * (y > W / 2 ? 1 : -1), right ? -1 : left ? 1 : 0); }
    g.strokeStyle = '#fff'; g.lineWidth = 1.6 * dpr; g.beginPath(); g.arc(hx, hy, 4.5 * dpr, 0, 7); g.stroke(); word(s.name, hx + 10 * dpr, hy + 10 * dpr, 1);
    const $ = q => el.querySelector(q); $('.year').textContent = year < 500 ? T('Год первого корабля') : T('Через {n}', { n: years(year) }); $('.share').textContent = T('Заселено {n} % Галактики', { n: T.num(n / w.n * 100, n / w.n < .01 ? 1 : 0) });
    const pc = x => T.num(x * 100, 0); $('.light').textContent = T('Видимого света звёзд осталось {n} %, а {m} % всей энергии уходит теплом.', { n: pc(all.left), m: pc(all.gone) }).replace(/ %/g, '\u00a0%') + (year > w.info.last && all.left > .22 ? ' ' + T(all.left > .97 ? 'Вещество для собирателей кончилось, Галактика снова светит как прежде.' : 'Ветер звёзд уносит собиратели, вещество для новых кончается, и звёзды снова видны.') : '');
    const gone = w.info.outside.filter(o => year >= o.left).pop(), last = [...w.info.outside].sort((a, b) => a.year - b.year), came = last.filter(o => year >= o.year).pop(), next = last.find(o => year < o.year);
    $('.far').textContent = (came ? T('Первый корабль добрался: {name}.', { name: T(came.name) }) + ' ' : '') + (gone && next ? T('В пути: {name}, ещё {n}.', { name: T(next.name), n: years(next.year - year) }) : ''); $('input').setAttribute('aria-valuetext', $('.year').textContent);
  }
  /// The engine by its number in src/Thrust.h: way of pushing * 8 + source of force, then two digits of what is thrown and how fast. Empty for one without words.
  const ENGINES = { 9: 'свет звезды даёт ток, и поле разгоняет заряженные частицы', 12: 'слияние ядер даёт ток, и поле разгоняет заряженные частицы', 52: 'вспышки слияния ядер толкают плазму в магнитное горло' };
  const engine = (id, kmS) => { const words = ENGINES[Math.floor(id / 100)]; return words ? T('Двигатель: {how}. Струя летит {n} км/с.', { how: T(words), n: T.num(kmS, 0) }) : ''; };
  function close() { if (!el) return; cancelAnimationFrame(el.loop); removeEventListener('resize', el.sized); el.remove(); el = null; }
  async function open(id, name) {
    await know(); if (!told || !told[id]) return false; const w = await wave(id), i = w.info, beam = i.outside.find(o => o.push === 1); close(); el = document.createElement('dialog'); el.className = 'wave'; el.setAttribute('aria-label', T('Расселение по Галактике'));
    el.innerHTML = `<form method="dialog"><button aria-label="${T('Закрыть')}">×</button></form><canvas></canvas><div class="told"><h2></h2><b class="year"></b><span class="share"></span><p class="light" aria-live="off"></p><div class="sight" role="group" aria-label="${T('Каким светом смотреть')}"><button type="button">${T('Видимый свет')}</button><button type="button">${T('Инфракрасный')}</button></div><p class="far" aria-live="off"></p><div class="run"><button type="button" class="play"></button><input type="range" min="0" max="1000" step="1" value="0" aria-label="${T('Годы')}"></div><p class="how"></p><p class="how"></p><p class="how"></p><small></small></div>`;
    const canvas = el.querySelector('canvas'), input = el.querySelector('input'), play = el.querySelector('.play'), how = el.querySelectorAll('.how'), s = { w, canvas, name, year: 0, dpr: 1, low: document.createElement('canvas'), own: document.createElement('canvas'), infra: false, sky: new Image() }; s.low.width = s.low.height = G;
    el.querySelector('h2').textContent = T('Расселение по Галактике') + ': ' + name; how[0].textContent = T('До следующей звезды {ly} световых лет, это {years} лет {who}. Потом колония растёт {wait} лет и отправляет свои корабли.', { ly: T.num(i.hopLy, 0), years: T.num(i.first.years, 0), who: T(WHO[i.first.who]), wait: T.num(i.wait, 0) });
    how[1].textContent = [engine(i.first.engine, i.first.exhaustKmS), beam ? T('К другим галактикам: {who}, корабль толкает луч из дома, {n} % скорости света.', { who: T(WHO[beam.who]), n: T.num(beam.light * 100, 0) }) : ''].filter(Boolean).join(' '); how[1].hidden = !how[1].textContent; how[2].textContent = T('Каждая колония становится своим народом. Цвет линии говорит, от какой первой колонии она пошла.'); el.querySelector('small').textContent = T('Это расчёт, а не предсказание: цены кораблей и рост народа приняты нами, быстрее света никто не летит. Дома есть у каждой четвёртой звезды, у остальных свет собирают одни машины: это тоже допущение. Другие галактики показаны ближе, чем они есть.');
    let asked = 0; const paint = () => { if (!asked) asked = requestAnimationFrame(() => { asked = 0; if (el) draw(s); }); }, show = k => { s.k = k; s.year = toYear(w, k); input.value = Math.round(k * 1000); paint(); };
    const sized = el.sized = () => { s.dpr = Math.min(2, devicePixelRatio || 1); const q = Math.round(canvas.clientWidth * s.dpr); if (q && canvas.width !== q) { canvas.width = canvas.height = q; paint(); } };
    let going = false, was = 0; const say = () => { play.textContent = going ? T('Пауза') : T('Показать волну'); }, step = t => { if (!going || !el) return; const dt = Math.min(.1, (t - was) / 1000); was = t; const k = s.k + dt / 32; show(Math.min(1, k)); if (k >= 1) { going = false; say(); return; } el.loop = requestAnimationFrame(step); };
    const sights = [...el.querySelectorAll('.sight button')], sight = infra => { s.infra = infra; sights.forEach((b, i) => b.setAttribute('aria-pressed', String(!!i === infra))); paint(); }; sights.forEach((b, i) => b.onclick = () => sight(!!i)); sight(false);
    play.onclick = () => { going = !going; if (going) { if (s.k >= .999) show(0); was = performance.now(); el.loop = requestAnimationFrame(step); } say(); }; input.oninput = () => { going = false; say(); show(input.value / 1000); };
    el.addEventListener('close', close); el.addEventListener('click', e => { if (e.target === el) el.close(); }); el.addEventListener('keydown', e => e.stopPropagation()); s.sky.onload = paint; s.sky.src = here + '../galaxy.webp' + V; document.body.append(el); el.showModal(); sized(); addEventListener('resize', sized); say(); show(0);
    if (matchMedia('(prefers-reduced-motion: reduce)').matches) show(.4); else play.click(); return true;
  }
  window.GenesisWave = { know, has: id => !!(told && told[id]), ship: id => { const w = told && told[id]; return w && w.ship ? { ...w.ship, years: w.first.years } : null; }, engine, open, close, at, count, wave, lit, dims };
})();
