/* GENESIS: the famous places of the Earth: wonders of nature, deeps of the sea, known disasters and what is left of them on the sea floor. The list and the cards.
 *
 *   The site tells which world is on the screen: 'genesis:land' {world: {id}, view, sky, spots} and 'genesis:leave'.
 *   GenesisPlaces.open(id, go);  GenesisPlaces.dive(id, part, view);  GenesisPlaces.show({world, view, sky, spots});  GenesisPlaces.hide();
 *
 * Data, models and their fields: docs/places.md. The marks, the wrecks and the way down are those of the scene (site/scene.js, world/Wrecks.h).
 * The panel looks like the one of the spacecraft and takes its style from craft/craft.css.
 */
(() => {
"use strict";
const RAD = Math.PI / 180, clamp = (x, a, b) => Math.max(a, Math.min(b, x));
const HERE = (document.currentScript && document.currentScript.src || "").replace(/[^/]*$/, ""), V = window.GENESIS_V || "";
const T = window.T || Object.assign((t, v) => v ? t.replace(/\{(\w+)\}/g, (m, k) => v[k] ?? m) : t, { num: (x, d = 0) => Number(x).toLocaleString("ru-RU", { maximumFractionDigits: d }), locale: "ru-RU", onchange() {} });
const esc = s => String(s ?? "").replace(/[&<>"']/g, c => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;" }[c]));
// Where the day reaches the bed a wreck is shown by day and in water clearer than it mostly is: in the true one there is a wall of mist.
const DAY = 250, daily = p => !!(p.parts && p.parts[0].model && p.depthM <= DAY);
const calm = matchMedia("(prefers-reduced-motion: reduce)").matches;
const NATURE = ["nature", "ancient", "deep"], KINDS = [["nature", "Чудеса природы"], ["ancient", "Древние постройки"], ["deep", "Глубины и моря"], ["ship", "Корабли"], ["sub", "Подводные лодки"], ["air", "Воздух и космос"], ["tech", "Аварии"], ["volcano", "Вулканы"], ["seamount", "Подводные вулканы"], ["quake", "Землетрясения"], ["impact", "Удары из космоса"], ["ice", "Айсберги"]];

/* ---------- words ---------------------------------------------------------------------------------------- */
function when(p) { if (p.what) return T(p.what); if (p.when) return T(p.when); const [y, m, d] = p.date.split("-").map(Number); return new Intl.DateTimeFormat(T.locale, { year: "numeric", month: "long", ...(d ? { day: "numeric" } : {}), timeZone: "UTC" }).format(new Date(Date.UTC(y, m - 1, d || 1))); }
const year = p => p.what ? T(p.what) : p.when ? T(p.when) : p.date.slice(0, 4);      // a place of nature has no day: it says what it is
const people = p => { const d = p.dead; if (!d) return ""; if (d.length > 1) return T("от {a} до {b}", { a: T.num(d[0]), b: T.num(d[1]) }); return !d[0] ? T("никто") : T(p.more ? "больше {n}" : p.about ? "около {n}" : "{n}", { n: T.num(d[0]) }); };
const metres = m => m >= 1e3 ? T("{x} км", { x: T.num(m / 1e3, m < 1e4 ? 1 : 0) }) : T("{x} м", { x: T.num(m) });
const angle = (v, a, b) => T(v < 0 ? b : a, { x: T.num(Math.abs(v), 2) });

/* ---------- the places of one planet ---------------------------------------------------------------------- */
class Atlas {
  constructor(d, data) {
    this.scene = d.view; this.view = d.view.view; this.spots = d.spots; this.box = d.sky.closest(".explore") || d.sky.parentNode; this.list = data.places; this.lit = this.bright = false; this.clear = 0; this.near = null; this.part = 0; this.sight = -1;
    const make = (tag, c, to) => { const e = document.createElement(tag); e.className = c; if (to) to.append(e); if (tag === "button") e.type = "button"; return e; };
    this.panel = make("aside", "craft-panel place-panel", this.box); this.panel.hidden = true; this.panel.onclick = e => this.click(e); for (const n of ["pointerover", "pointerdown"]) this.panel.addEventListener(n, e => this.peek(e), { passive: true });
    this.button = make("button", "craft-button place-button"); this.button.onclick = () => this.panel.hidden ? this.browse() : this.close();
    this.off = [["click", this.box, e => { if (e.target.closest(".craft-button:not(.place-button)")) this.close(); }], ["keydown", window, e => { if (e.key === "Escape" && !this.panel.hidden) this.close(); }]].map(([n, el, f]) => { el.addEventListener(n, f, true); return () => el.removeEventListener(n, f, true); });
    this.clock = setInterval(() => this.look(), 60); this.words();
  }
  dispose() { clearInterval(this.clock); this.off.forEach(f => f()); this.view.thin(0); this.panel.remove(); this.button.remove(); if (!this.fleet || this.fleet.panel.hidden) this.box.classList.remove("crafts"); }
  get fleet() { return window.GenesisCraft && window.GenesisCraft.fleet; }
  find(id) { return this.list.find(p => p.id === id); }
  words() { this.button.textContent = T("Места") + " · " + T.num(this.list.length); this.button.setAttribute("aria-pressed", !this.panel.hidden); let d = this.spots && this.spots.querySelector("div"); if (this.spots && !d) { d = document.createElement("div"); this.spots.append(d); } if (d) { const other = d.querySelector(".craft-button:not(.place-button)"); other ? other.after(this.button) : d.prepend(this.button); this.spots.hidden = false; }
    if (!this.panel.hidden) this.shown ? this.card(this.shown) : this.catalog(); }
  // Whose water the camera is in. It is as dark as it is; the card can show the water beside a wreck clear and lit, to see the whole of it.
  look() {
    this.wait();
    const u = this.scene.under, far = p => { const a = (p.at.lat - u.lat) * RAD, b = ((p.at.lon - u.lon + 540) % 360 - 180) * RAD * Math.cos(u.lat * RAD); return Math.hypot(a, b) * 6371e3; }, near = u && this.list.filter(p => p.parts).map(p => [far(p), p]).filter(q => q[0] < 2e4).sort((a, b) => a[0] - b[0])[0], p = near ? near[1] : null;
    if (this.wet !== !!u) { this.wet = !!u; this.panel.classList.toggle("deep", this.wet); }
    if (p !== this.near) { this.near = p; if (!p) this.lit = false; if (!this.panel.hidden && this.shown) this.card(this.shown, true); }
    const bed = !!u && this.deep(this.shown); if (this.bed !== bed) { this.bed = bed; if (!bed && !p) this.lit = false; if (!this.panel.hidden && this.shown) this.card(this.shown, true); }
    const lit = !!(p || bed) && this.lit, to = lit ? 1 : p && daily(p) ? .45 : 0; if (this.clear !== to) this.view.thin(this.clear = calm || Math.abs(to - this.clear) < .05 ? to : this.clear + Math.sign(to - this.clear) * .05);
    if (this.bright !== to > 0) this.noon(p || this.shown, this.bright = to > 0);
  }
  // Clear water is lit by the day: a low sun or none would leave the camera at its highest gain. The true sun comes back with the dark.
  noon(p, on) {
    if (!on) { if (this.sunny) this.view.sunOver(null); this.sunny = false; return; }
    const q = this.deep(p) ? p.sights[this.sight] : p.at, s = this.view.state().sun;
    if (s && Math.sin(q.lat * RAD) * Math.sin(s.lat * RAD) + Math.cos(q.lat * RAD) * Math.cos(s.lat * RAD) * Math.cos((q.lon - s.lon) * RAD) < .5) { this.sunny = true; this.view.sunOver(q.lat / 2, q.lon); }
  }
  // Clear water and from as far off as it takes to see all of it, then back to the look one came from.
  light(p) {
    this.lit = !this.lit; const q = this.near === p && p.parts && p.parts[this.part]; this.card(p, true);
    if (q && q.whole) this.lit ? this.down(p, { ...q, ...q.whole }) : this.dive(p.id, this.part, this.closer); else if (this.deep(p)) this.fly(p, this.sight);
  }
  // The chosen view of a place on land can lie on the sea floor as well.
  deep(p) { const s = p && p.sights && p.sights[this.sight]; return !!(s && s.depth); }
  // To the water over a place in one flight, then just under the surface: from there the camera swims down by itself (Dive.h, glide), with no cut
  // on the whole way. Places within a swim of the camera need none of it. false: something else was chosen on the way.
  // The height, the tilt and the heading over the water are those from which a dive begins (World.cpp, sinkTo).
  async over(lat, lon, heading) {
    const me = this.way = (this.way || 0) + 1, view = this.view, h = ((heading % 360) + 360) % 360, off = s => Math.hypot(s.lat - lat, (((s.lon - lon + 540) % 360) - 180) * Math.cos(lat * RAD)) * RAD * 6371e3;
    if (calm || view.under && off(this.scene.under) < 2400) return true;
    this.scene.go({ body: "earth", lat, lon, distance: 40, tilt: .6 / RAD, heading: h, hour: 11 }); let asked = view.asked;
    // `flying` is only said of ways between bodies: here the place itself tells that the camera has come.
    const till = async (done, seconds) => { for (const end = performance.now() + seconds * 1e3; !done();) { await new Promise(ok => setTimeout(ok, 50)); if (me !== this.way || view.asked !== asked) return false; if (performance.now() > end) break; } return true; };
    if (!await till(() => { const s = view.state(); return !view.under && !s.flying && s.distance < 44 && off(s) < 30; }, 40)) return false;
    view.dive({ body: "earth", lat, lon, depth: 3, heading: h, look: -14 }); asked = view.asked;
    return till(() => view.under, 60);
  }
  // A wonder of nature is come to see from above: once the camera is over it, the sky clears. The button of the weather shows it and gives the true sky back.
  async fair(s) {
    const me = this.way, view = this.view, far = q => Math.hypot(q.lat - s.lat, ((q.lon - s.lon + 540) % 360 - 180) * Math.cos(s.lat * RAD)) * RAD * 6371e3;
    for (const end = performance.now() + 6e4; performance.now() < end;) {
      await new Promise(ok => setTimeout(ok, 200)); if (me !== this.way) return; const q = view.state(), w = view.weather;
      if (q.body === "earth" && Math.abs(q.distance - s.distance) < s.distance * .2 && far(q) < s.distance * 2) { if (w && !w.chosen) view.sky("clear"); return; }
    }
  }
  // A part may have views of its own, seen from close by; under water the camera swims from one to the next.
  async dive(id, i = 0, k = -1) { const p = this.find(id), q = p && p.parts && p.parts[i]; if (!q) return false; const v = q.views && q.views[k]; this.part = i; this.going = p; this.closer = v ? k : -1; if (this.shown === p) this.card(p, true); if (!await this.over(q.lat ?? p.at.lat, q.lon ?? p.at.lon, q.heading || 0)) return false; const ok = v ? this.down(p, { ...q, ...v }) : await this.view.wreck(id, i) || this.down(p, q); if (ok && !v && p.kind === "deep") this.settle(p, q); if (this.shown === p) this.card(p, true); return ok; }
  // The bed near by is some metres higher or lower than the map says: once the camera hangs still where it was sent, it goes to its height over the bed it sees.
  async settle(p, q) {
    const me = this.way, view = this.view, { lat, lon } = this.spot(p, q); let was = NaN, tries = 0;
    for (const end = performance.now() + 9e4; performance.now() < end && tries < 3;) {
      await new Promise(ok => setTimeout(ok, 600)); const u = view.under; if (me !== this.way) return; if (!u) continue;
      const still = Math.abs(u.depthM - was) < .05; was = u.depthM; if (!still || view.state().share < .9 || Math.abs(u.depthM - (q.depthM - q.eye[1])) > 150) continue;
      if (Math.hypot(u.lat - lat, (u.lon - lon) * Math.cos(lat * RAD)) * RAD * 6371e3 > 4) return;      // somebody swims already
      if (Math.abs(u.bedM - u.depthM - q.eye[1]) < .7) return; tries++; this.down(p, q = { ...q, depthM: u.bedM });
    }
  }
  // What another layer draws, a volcano or a vent, has no hull: the eye of its record becomes a place in the water.
  down(p, q) { this.view.dive({ body: "earth", ...this.spot(p, q) }); return true; }
  spot(p, q) {
    const h = q.heading * RAD, c = Math.cos(h), s = Math.sin(h), [x, y, z] = q.eye, d = q.look.map((v, i) => v - q.eye[i]), north = (a, b) => a * s + b * c, east = (a, b) => b * s - a * c, lat = q.lat ?? p.at.lat, lon = q.lon ?? p.at.lon;
    return { lat: lat + north(x, z) / 6371e3 / RAD, lon: lon + east(x, z) / 6371e3 / Math.cos(lat * RAD) / RAD, depth: (q.depthM || p.depthM) - y, heading: Math.atan2(east(d[0], d[2]), north(d[0], d[2])) / RAD, look: Math.atan2(d[1], Math.hypot(d[0], d[2])) / RAD };
  }
  // The view of the place or of one of its spots, for scene.go(); null: it lies under water.
  sees(p, i = 0) {
    const s = p.sights && p.sights[i]; if (s && s.depth) return null;
    if (s && s.eye) {      // from a point beside a model to a point on it: metres to the port side, up, forward, as `eye` and `look` of the parts
      const h = s.heading * RAD, c = Math.cos(h), n = Math.sin(h), place = ([x, , z]) => [z * n - x * c, x * n + z * c], [e0, n0] = place(s.eye), [e1, n1] = place(s.look), flat = Math.hypot(e1 - e0, n1 - n0);
      return { lat: s.lat + n1 / 6371e3 / RAD, lon: s.lon + e1 / 6371e3 / Math.cos(s.lat * RAD) / RAD, distance: Math.hypot(flat, s.eye[1]), tilt: Math.atan2(flat, s.eye[1]) / RAD, heading: (Math.atan2(e1 - e0, n1 - n0) / RAD + 360) % 360, hour: s.hour ?? 11 };
    }
    if (s) return { lat: s.lat, lon: s.lon, distance: s.distance, tilt: s.tilt, heading: s.heading, hour: s.hour ?? 11, sun: s.sun };      // `sun`: the light the shape is best seen in, where winter has none
    return { lat: p.at.lat, lon: p.at.lon, distance: p.parts ? 1400 : (p.seeKm || 3) * 1000, tilt: p.parts ? 54 : p.seeKm > 100 ? 17 : 52, hour: 11 };
  }
  // The pointer is over a place of the list or over a spot of the card: its ground is asked for before the press.
  peek(e) { const b = e.target.closest("[data-id],[data-sight]"), p = b && (b.dataset.id ? this.find(b.dataset.id) : this.shown); if (!p || !this.scene.scout || (b.dataset.id && p.parts)) return; const q = this.sees(p, b.dataset.id ? 0 : +b.dataset.sight); if (q) this.scene.scout(q); }
  // Over the place: close by day, from where the land round it is seen; over a wreck just above the water.
  // Where there is something to see close up, the way leads to the first such spot, and buttons lead to the others.
  fly(p, i = 0) {
    this.way = (this.way || 0) + 1;
    const s = p.sights && p.sights[i]; this.sight = s ? i : -1;
    if (s && s.depth) {      // a trace on the sea floor: within reach of the searchlight, and in clear water from where the whole of it is seen
      const back = this.lit ? 45 : 0, h = s.heading * RAD;
      return this.over(s.lat, s.lon, s.heading).then(on => on && this.view.dive({ body: "earth", lat: s.lat - back * Math.cos(h) / 6371e3 / RAD, lon: s.lon - back * Math.sin(h) / 6371e3 / Math.cos(s.lat * RAD) / RAD, depth: s.depth - back / 5, heading: s.heading, look: back ? 2 : s.look }));
    }
    if (s && !s.eye && (p.kind === "nature" || p.kind === "ancient")) this.fair(s);
    return this.scene.go(this.sees(p, i));
  }

  /* ----- the panel: all places, then one card ----- */
  show(html, keep) { const f = this.fleet; if (f && !f.panel.hidden) f.close(); window.GenesisSheet.put(this.panel, html, keep); this.box.classList.add("crafts"); if ((window.GENESIS_TALL||(window.GENESIS_TALL=matchMedia('(max-width:820px),(max-width:1100px) and (orientation:portrait)'))).matches) scrollTo(0, 0); this.button.setAttribute("aria-pressed", true); }
  close() { if (this.panel.hidden) return; this.shown = null; this.view.trace?.(""); this.panel.hidden = true; if (!this.fleet || this.fleet.panel.hidden) this.box.classList.remove("crafts"); this.button.setAttribute("aria-pressed", false); }
  refresh() { if (!this.panel.hidden && this.shown) this.card(this.shown, true); }
  // The place whose card is open. What one moment of the past left in the sky is there only with it.
  get shown() { return this.shown_ || null; }
  set shown(p) { this.shown_ = p; this.view?.smoke?.(p ? p.id : ""); }
  browse() { this.shown = null; this.view.trace?.(""); this.catalog(); }
  rows(kind) { return this.list.filter(p => p.kind === kind); }
  catalog() {
    this.tab = this.tab || KINDS[0][0]; const rows = this.rows(this.tab), icon = p => p.parts && p.parts[0].model ? `<img src="${HERE}models/${p.parts[0].model}.webp${V}" alt="" loading="lazy" onerror="this.style.visibility='hidden'">` : "<i></i>";
    this.show(`${window.GenesisSheet.head({ title: T("Места") })}<nav>${KINDS.map(([k, t]) => `<button type="button" data-tab="${k}" aria-pressed="${k === this.tab}">${esc(T(t))}</button>`).join("")}</nav><div class="place-list${rows.some(p => p.parts) ? " seen" : ""}">${rows.map(p => `<button type="button" data-id="${p.id}">${icon(p)}<span><b>${esc(T(p.name))}</b><small>${esc([year(p), p.dead && (p.dead[0] ? T("погибло: {n}", { n: people(p) }) : T("никто не погиб")), p.depthM && !p.what && T("глубина {x}", { x: T("{x} м", { x: T.num(p.depthM) }).replace(" ", "\u00a0") })].filter(Boolean).join(" · "))}</small></span></button>`).join("")}</div>`);
  }
  open(id, go) { const p = this.find(id); if (!p) return false; this.tab = p.kind; this.part = 0; this.sight = -1; if (go && this.near !== p) p.parts ? this.dive(id) : this.fly(p); this.card(p); return true; }      // what lies under water is looked at under water
  // The views of a place in pictures: parts of a wreck with the close looks at each, spots on land. `views/` holds one picture for each.
  looks(p, here) {
    const pic = k => `${HERE}views/${p.id}-${k}.webp${V}`, o = [];
    (p.parts || []).forEach((q, i) => {
      o.push({ name: T(q.name || p.name), img: pic(i), spare: q.model && `${HERE}models/${q.model}.webp${V}`, data: { part: i }, on: here && i === this.part && !(this.closer >= 0) });
      (q.views || []).forEach((v, k) => o.push({ name: T(v.name), img: pic(i + "-" + k), data: { part: i, view: k }, on: here && i === this.part && k === this.closer }));
    });
    if (!here) (p.sights || []).forEach((s, i) => o.push({ name: T(s.name), img: pic("s" + i), data: { sight: i }, on: i === this.sight }));
    return o;
  }
  // What is on its way, in words: a wreck is some megabytes, and nobody should look for it in empty water.
  wait() {
    const p = this.shown, line = p && !this.panel.hidden && this.panel.querySelector(".sheet-wait"); if (!line) return; const q = p.parts && p.parts[this.part], s = this.going === p && q && this.view.wreckState && this.view.wreckState(p.id, this.part), step = s && (s.step === "lost" || s.step === "coming") ? s.step : "";
    if (line.dataset.step !== step) { line.dataset.step = step; line.hidden = !step; line.innerHTML = step === "lost" ? `<span>${esc(T("Не удалось загрузить: {x}", { x: T(q.name || p.name) }))}</span><button type="button" data-do="again">${esc(T("Попробовать ещё раз"))}</button>` : step ? `<span>${esc(T("Загружается: {x}", { x: T(q.name || p.name) }))}</span><i></i>` : ""; }
    if (step === "coming") line.lastChild.style.setProperty("--share", Math.max(.04, s.share).toFixed(2));
  }
  card(p, keep) {
    const S = window.GenesisSheet, same = keep || this.shown === p; this.shown = p; this.view.trace?.(p.id); const here = this.near === p, at = p.at, notes = (p.layer && !p.parts ? [] : p.notes || []).map(n => T(n)), m = p.magnitude, model = p.parts && p.parts[0].model, deep = p.depthM && T("{x} м", { x: T.num(p.depthM) });
    if (at.errorKm) notes.unshift(T(model ? "Место известно с ошибкой до {r}, модель поставлена в центр этого круга." : "Место известно с ошибкой до {r}.", { r: metres(at.errorKm * 1000) })); if (model) notes.push(T("Модель сделана по описаниям и съёмкам экспедиций, мелкие детали условные."));
    const wet = here || this.bed, clear = wet && this.lit; if (!wet && !p.parts && !p.sights && !NATURE.includes(p.kind)) notes.push(p.layer ? T("Сам вулкан под водой здесь не нарисован, отмечено только его место.") : T("Постройки и следы разрушений на поверхности не нарисованы, только само место.")); if (daily(p)) notes.push(T("Показан день, а вода прозрачнее, чем там обычно бывает.")); if (this.lent && !here) notes.push(T("Солнце передвинуто, чтобы место было видно."));
    const [first, rest] = S.split(T(p.text)), rows = this.rows(p.kind), i = rows.indexOf(p), side = (d, t) => { const n = rows[(i + d + rows.length) % rows.length]; return n === p ? null : { id: n.id, word: T(t), name: T(n.name), img: `${HERE}views/${n.id}-${n.parts ? 0 : "s0"}.webp${V}` }; }, sight = !here && p.sights && p.sights[this.sight];
    const acts = wet ? [{ do: "light", icon: "light", name: T("Показать целиком"), on: this.lit }, { do: "up", icon: "up", name: T("Всплыть") }] : p.parts ? [{ do: "dive", icon: "down", main: true, name: T("Погрузиться на {x}", { x: deep }) }] : p.sights ? [] : [{ do: "fly", icon: "fly", main: true, name: T("Подлететь") }];
    this.show(S.head({ title: T(p.name), sub: when(p), back: T("Все места") }) + S.reel(this.looks(p, here)) + `<p class="sheet-wait" hidden></p>` + S.acts(acts) + (clear ? `<p class="sheet-aside">${esc(T("Вода показана прозрачной и светлой, чтобы было видно целиком. На самом деле там темно, а видно на десяток метров."))}</p>` : "")
      + `<p class="sheet-lead">${esc(sight && sight.text ? T(sight.text) : first)}</p>` + S.share(p.dead, p.saved, people(p)) + S.depth(p.parts && p.depthM, p.found, p.kind === "deep") + S.tiles([{ name: "Магнитуда", value: m && m.map(x => T.num(x, 1)).join("–") }, { name: "Высота", value: p.heightM && T("{x} м", { x: T.num(p.heightM) }) }, { name: "Глубина", value: !p.parts && deep }])
      + S.more({ text: [sight && sight.text ? first : "", rest], rows: [["Место", angle(at.lat, "{x}° с. ш.", "{x}° ю. ш.") + ", " + angle(at.lon, "{x}° в. д.", "{x}° з. д.")]], notes, sources: p.sources }) + S.sides(side(-1, "Назад"), side(1, "Дальше")), same);
    this.wait();
  }
  click(e) {
    const b = e.target.closest("button"); if (!b) return; const d = b.dataset, p = this.shown;
    if (d.id) this.open(d.id, true); else if (d.tab) { this.tab = d.tab; this.catalog(); } else if (d.part) this.dive(p.id, +d.part, d.view ? +d.view : -1); else if (d.sight) { this.fly(p, +d.sight); this.card(p, true); }
    else ({ close: () => this.close(), list: () => this.browse(), fly: () => this.fly(p), dive: () => this.dive(p.id), light: () => this.light(p), up: () => this.fly(p), again: () => { this.view.again(p.id, this.part); this.wait(); } })[d.do]?.();
  }
}

/* ---------- the world on the screen ------------------------------------------------------------------------ */
let atlas = null, turn = 0, book = null;
const sheet = window.GenesisSheet || new Promise((ok, no) => { const e = document.createElement("script"); e.src = HERE + "../craft/sheet.js" + V; e.onload = ok; e.onerror = () => no(new Error("sheet.js")); document.head.append(e); });
async function show(d) { hide(); const me = ++turn; if (d.world.id !== "earth" || !d.view.engine) return null; book = book || fetch(HERE + "earth.json" + V).then(r => { if (!r.ok) throw new Error("earth.json: " + r.status); return r.json(); }).catch(e => { book = null; throw e; }); const data = await book; await sheet; return me === turn ? atlas = new Atlas(d, data) : null; }
function hide() { turn++; if (atlas) atlas.dispose(); atlas = null; }
addEventListener("genesis:land", e => show(e.detail).catch(x => console.warn("places.js:", x.message))); addEventListener("genesis:leave", hide); T.onchange(() => atlas && atlas.words(), 2);
for (const f of [document.querySelector('link[href*="craft/craft.css"]') ? "" : "../craft/craft.css", "places.css"]) if (f) { const l = document.createElement("link"); l.rel = "stylesheet"; l.href = HERE + f + V; document.head.append(l); }
window.GenesisPlaces = { show, hide, open: (id, go = true) => !!atlas && atlas.open(id, go), dive: (id, i, view) => atlas && atlas.dive(id, i, view), get atlas() { return atlas; } };
})();
