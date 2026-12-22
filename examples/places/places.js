/* GENESIS: the places of known disasters on the Earth, and what is left of them on the sea floor: the list and the cards.
 *
 *   The site tells which world is on the screen: 'genesis:land' {world: {id}, view, sky, spots} and 'genesis:leave'.
 *   GenesisPlaces.open(id, go);  GenesisPlaces.dive(id, part);  GenesisPlaces.show({world, view, sky, spots});  GenesisPlaces.hide();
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
const calm = matchMedia("(prefers-reduced-motion: reduce)").matches;
const KINDS = [["ship", "Корабли"], ["sub", "Подводные лодки"], ["air", "Воздух и космос"], ["tech", "Аварии"], ["volcano", "Вулканы"], ["seamount", "Подводные вулканы"], ["quake", "Землетрясения"], ["impact", "Удары из космоса"]];

/* ---------- words ---------------------------------------------------------------------------------------- */
function when(p) { if (p.when) return T(p.when); const [y, m, d] = p.date.split("-").map(Number); return new Intl.DateTimeFormat(T.locale, { year: "numeric", month: "long", ...(d ? { day: "numeric" } : {}), timeZone: "UTC" }).format(new Date(Date.UTC(y, m - 1, d || 1))); }
const year = p => p.when ? T(p.when) : p.date.slice(0, 4);
const people = p => { const d = p.dead; if (!d) return ""; if (d.length > 1) return T("от {a} до {b}", { a: T.num(d[0]), b: T.num(d[1]) }); return !d[0] ? T("никто") : T(p.more ? "больше {n}" : p.about ? "около {n}" : "{n}", { n: T.num(d[0]) }); };
const metres = m => m >= 1e3 ? T("{x} км", { x: T.num(m / 1e3, m < 1e4 ? 1 : 0) }) : T("{x} м", { x: T.num(m) });
const angle = (v, a, b) => T(v < 0 ? b : a, { x: T.num(Math.abs(v), 2) });

/* ---------- the places of one planet ---------------------------------------------------------------------- */
class Atlas {
  constructor(d, data) {
    this.scene = d.view; this.view = d.view.view; this.spots = d.spots; this.box = d.sky.closest(".explore") || d.sky.parentNode; this.list = data.places; this.lit = true; this.clear = 0; this.near = null; this.part = 0;
    const make = (tag, c, to) => { const e = document.createElement(tag); e.className = c; if (to) to.append(e); if (tag === "button") e.type = "button"; return e; };
    this.panel = make("aside", "craft-panel place-panel", this.box); this.panel.hidden = true; this.panel.onclick = e => this.click(e);
    this.button = make("button", "craft-button place-button"); this.button.onclick = () => this.panel.hidden ? this.browse() : this.close();
    this.off = [["click", this.box, e => { if (e.target.closest(".craft-button:not(.place-button)")) this.close(); }], ["keydown", window, e => { if (e.key === "Escape" && !this.panel.hidden) this.close(); }]].map(([n, el, f]) => { el.addEventListener(n, f, true); return () => el.removeEventListener(n, f, true); });
    this.clock = setInterval(() => this.look(), 60); this.words();
  }
  dispose() { clearInterval(this.clock); this.off.forEach(f => f()); this.view.thin(0); this.panel.remove(); this.button.remove(); if (!this.fleet || this.fleet.panel.hidden) this.box.classList.remove("crafts"); }
  get fleet() { return window.GenesisCraft && window.GenesisCraft.fleet; }
  find(id) { return this.list.find(p => p.id === id); }
  words() { this.button.textContent = T("Места") + " · " + T.num(this.list.length); this.button.setAttribute("aria-pressed", !this.panel.hidden); let d = this.spots && this.spots.querySelector("div"); if (this.spots && !d) { d = document.createElement("div"); this.spots.append(d); } if (d) { const other = d.querySelector(".craft-button:not(.place-button)"); other ? other.after(this.button) : d.prepend(this.button); this.spots.hidden = false; }
    if (!this.panel.hidden) this.shown ? this.card(this.shown) : this.catalog(); }
  // Whose water the camera is in. Beside a wreck it is shown clear and lit until the card is asked for the real one; everywhere else it is as it is.
  look() {
    const u = this.scene.under, far = p => { const a = (p.at.lat - u.lat) * RAD, b = ((p.at.lon - u.lon + 540) % 360 - 180) * RAD * Math.cos(u.lat * RAD); return Math.hypot(a, b) * 6371e3; }, near = u && this.list.filter(p => p.parts).map(p => [far(p), p]).filter(q => q[0] < 2e4).sort((a, b) => a[0] - b[0])[0], p = near ? near[1] : null;
    if (this.wet !== !!u) { this.wet = !!u; this.panel.classList.toggle("deep", this.wet); }
    if (p !== this.near) { this.near = p; if (!p) this.lit = true; if (!this.panel.hidden && this.shown) this.card(this.shown, true); }
    const to = p && this.lit ? 1 : 0; if (this.clear !== to) this.view.thin(this.clear = calm ? to : clamp(this.clear + Math.sign(to - this.clear) * .05, 0, 1));
  }
<<<<<<< HEAD
  async dive(id, i = 0) { const p = this.find(id); if (!p || !p.parts || !p.parts[i]) return false; this.part = i; const ok = await this.view.wreck(id, i); if (this.shown === p) this.card(p, true); return ok; }
  // Over the place: close by day, from where the land round it is seen; over a wreck just above the water.
  fly(p) { this.scene.go({ lat: p.at.lat, lon: p.at.lon, distance: p.parts ? 1400 : (p.seeKm || 3) * 1000, tilt: p.parts ? .95 : p.seeKm > 100 ? .3 : .9, hour: 11 }); }
=======
  dive(id, i = 0) {
    const p = this.find(id), q = p && p.parts && p.parts[i]; if (!q) return; const s = this.sea, a = this.pose(p, q); this.part = i; this.wrecks.model(q.model); if (s && len(add(s.dir, p.dir, -1)) * this.v.R < 2e4) { this.swim(a); return this.refresh(); }
    this.fly(p, () => { this.flight = { kind: "wait", p, a }; this.v.dip(); }, a.dir, 46, 1.12, a.head); this.refresh();
  }
  swim(a, from) { this.free(); const s = this.sea, way = len(add(s.dir, a.dir, -1)) * this.v.R, down = Math.abs(a.y - s.y); this.flight = { kind: "swim", t: 0, T: calm.matches || this.v.instant ? 0 : from ? 3.5 + 1.05 * Math.log(1 + down / 12) : clamp(1.6 + .55 * Math.log(1 + (way + down) / 5), 1.8, 6), d0: s.dir, y0: s.y, h0: s.head, e0: s.el, a: { ...a, head: nearer(s.head, a.head) }, hump: from ? 0 : clamp(way * .1, 0, 34) * smooth(30, 160, way), from }; this.wake(); }
  around() { const s = this.sea, p = this.shown, q = p && p.parts && p.parts[this.part || 0]; if (this.round) { this.round = null; return this.refresh(); } if (!s || !q) return; this.free(); const m = this.wrecks.model(q.model), X = q.M.slice(0, 3), Z = q.M.slice(6, 9), t = mul(add(s.dir, q.dir, -1), this.v.R), h = m ? m.hi[1] : 10, a = m ? Math.max(m.hi[0], -m.lo[0]) + 22 : 40, b = m ? Math.max(m.hi[2], -m.lo[2]) + 20 : 60; this.round = { p, q, a, b, h, u: Math.atan2(dot(t, X) / a, dot(t, Z) / b), t: 0, from: { dir: s.dir, y: s.y, head: s.head, el: s.el } }; this.refresh(); this.wake(); }
  up() { const p = this.shown, s = this.sea; if (!s || !p) return; this.fly(p, null, p.dir, 900, 1.0); this.refresh(); }
  // The shader of the bed holds sixteen measured depths: the nearest places. A new array only when the choice changes, sea.js goes by that.
  sound() {
    const s = this.sea, e = s ? s.dir : this.v.cam.dir, near = this.sunk.map(p => [dot(e, p.dir), p]).sort((a, b) => b[0] - a[0]).slice(0, 16).map(q => q[1]).sort((a, b) => this.sunk.indexOf(a) - this.sunk.indexOf(b));
    if (near.some((p, i) => p !== this.chosen[i])) { this.chosen = near; this.deeps = near.map(p => ({ dir: p.dir, depthM: p.depthM })); }
  }
  // Before a frame of the planet.
  step() {
    const v = this.v, q = this.flight, now = performance.now(), dt = clamp((now - (this.last || now)) / 1000, 0, .15); this.last = now; if (this.lent && v.orbit && !q) { this.lent = false; this.facade.sunny = true; this.facade.dawn = true; }
    this.sound(); const s = this.sea; if (this.round && s) { const o = this.round; o.t += dt; o.u += dt * 5.5 / Math.max(o.a, o.b); const eye = [Math.sin(o.u) * o.a, o.h * .75 + 6, Math.cos(o.u) * o.b], a = this.pose(o.p, o.q, eye, [0, o.h * .35, clamp(eye[2] * .55, -o.b, o.b)]), k = smooth(0, 5, o.t), f = o.from; s.dir = unit(add(mul(f.dir, 1 - k), a.dir, k)); s.y = mix(f.y, a.y, k); s.head = mix(nearer(a.head, f.head), a.head, k); s.el = mix(f.el, a.el, k); s.goalEl = null; s.vy = 0; } else if (this.round) this.round = null;
    if (s && !(q && q.from)) { const near = this.list.some(p => p.parts && len(add(s.dir, p.dir, -1)) * v.R < 2e4), to = this.lit && near ? 1 : 0; s.torch = near ? 3.5 : 1; s.veil = v.instant ? to : clamp((s.veil || 0) + Math.sign(to - (s.veil || 0)) * dt * .8, 0, 1); }
    if (!q) return; if (q.kind === "wait") { const w = v.sea; if (w && w.ready && !w.on) { this.flight = null; w.veil = 0; w.start(q.a.dir, -.35, q.a.head, -.3, true); this.swim(q.a, true); this.refresh(); } else if (!w) v.dip(); return; }
    q.t = q.T ? Math.min(1, q.t + dt / q.T * (v.pending > 8 ? .5 : 1)) : 1; const u = q.t * q.t * (3 - 2 * q.t);
    if (q.kind === "swim") { if (!s) { this.flight = null; return; } const a = q.a, deep = y => Math.asinh(-y / 9), k = q.from ? smooth(.55, 1, q.t) : u; s.dir = unit(add(mul(q.d0, 1 - u), a.dir, u)); s.y = q.from ? -9 * Math.sinh(mix(deep(q.y0), deep(a.y), u)) : mix(q.y0, a.y, u) + q.hump * 4 * u * (1 - u); s.head = mix(q.h0, a.head, k); s.el = mix(q.from ? mix(q.e0, -.42, smooth(0, .3, q.t)) : q.e0, a.el, k); s.goalEl = null; s.vy = 0; if (q.from) s.veil = this.lit ? smooth(.6, .95, q.t) : 0; if (q.t >= 1) { this.flight = null; this.refresh(); } return; }
    const i = u * 128, j = Math.min(127, Math.floor(i)), far = mix(q.way[j], q.way[j + 1], i - j) / q.way[128], c = v.cam; c.dir = q.t >= 1 ? q.to : unit(turned(q.from, q.axis, q.th * far)); c.dist = Math.exp(q.L(u)); const e = smooth(.45, 1, u); c.tilt = mix(q.tilt0 * (1 - smooth(0, .3, u)), q.tilt1, e); c.head = mix(q.head0, q.head1, smooth(.15, .9, u)); if (q.s0 !== q.s1) v.sunDir = unit(add(mul(q.s0, 1 - far), q.s1, far + 1e-6));
    if (q.t >= 1) { this.flight = null; if (q.then) q.then(); }
  }
  // A panel over one side: the target moves to the middle of what is left, across and up in halves of the picture.
  // On a phone the card stands over the lower edge of the picture: how much of it is hidden.
  covered() { return clamp(this.sky.getBoundingClientRect().bottom - this.panel.getBoundingClientRect().top, 0, this.sky.clientHeight); }
  aim() { const w = innerWidth > 820, on = !this.v.orbit && !this.panel.hidden, to = on ? w ? [-this.panel.offsetWidth / Math.max(1, this.sky.clientWidth), 0] : [0, this.covered() / Math.max(1, this.sky.clientHeight)] : [0, 0], k = calm.matches || this.v.instant ? 1 : .1; this.side = this.side.map((x, i) => Math.abs(to[i] - x) < .002 ? to[i] : mix(x, to[i], k)); if (this.side.some((x, i) => x !== to[i])) this.v.fading = true; return this.side; }
  shadow(view, m) { if (this.sea) this.wrecks.shadow(m); }
  under(sea) { this.wrecks.draw(sea); }

  /* ----- marks above the picture ----- */
  see(p) { const a = this.v.axes, r = add(p, this.v.eye, -1), w = -dot(r, a.z), x = dot(r, a.x) / (Math.abs(w) * a.th * a.asp) + a.ox, y = dot(r, a.y) / (Math.abs(w) * a.th) + a.oy; return { x: (x * .5 + .5) * this.W, y: (.5 - y * .5) * this.H, d: len(r), back: w <= 0 }; }
  // The ball that hides is as low as the lower end of the line: places beyond the horizon are gone also from the ground and under water.
  behind(p) { const e = this.v.eye, d = add(p, e, -1), l = len(d), u = mul(d, 1 / l), G = len(e) - this.v.altitude, R = Math.min(len(e), len(p), Math.abs(G - this.v.R) < this.v.R * .02 ? G : this.v.R) - 100, b = dot(e, u), q = b * b - (dot(e, e) - R * R), at = -b - Math.sqrt(Math.max(q, 0)); return q > 0 && at > 0 && at < l; }
  rough(dir) { const v = this.v; if (!v.z) return 0; const w = v.g.width, h = w / 2, x = Math.floor((Math.atan2(-dir[2], dir[0]) / TAU + .5) * w) % w, y = clamp(Math.floor((.5 - Math.asin(clamp(dir[1], -1, 1)) / Math.PI) * h), 0, h - 1); return Math.max(v.z[y * w + x], 0); }
  after() {
    const v = this.v, W = this.W = this.layer.clientWidth, H = this.H = this.layer.clientHeight, s = this.sea; if (!W || !v.axes) return; if (this.wet !== !!s) { this.wet = !!s; this.box.classList.toggle("sunken", this.wet); this.refresh(); }
    const c = this.ink, k = Math.min(2, devicePixelRatio || 1), g = c.getContext("2d"); if (c.width !== Math.round(W * k) || c.height !== Math.round(H * k)) { c.width = Math.round(W * k); c.height = Math.round(H * k); } g.setTransform(k, 0, 0, k, 0, 0); g.clearRect(0, 0, W, H); this.point(s, W, H); if (s) { for (const b of this.tags.values()) if (!b.hidden) b.hidden = true; return; }
    const R = v.R, alt = v.altitude, near = v.cam.dist < R * .02, main = this.shown || this.hot, rank = alt < R * .7 ? alt < R * .18 ? 2 : 1 : 0, shelf = !this.panel.hidden && !this.shown && this.tab; for (const p of new Set([this.shown, this.hot])) if (p) this.ring(g, p);
    if (!(this.count = (this.count || 0) + 1 & 15) || !this.gap) { const l = this.box.querySelector(".lift"), r = this.sky.getBoundingClientRect(); this.gap = l && !l.hidden && l.offsetWidth ? l.getBoundingClientRect().left - r.left - 6 : W; } const gap = Math.min(W, this.gap, this.panel.hidden || innerWidth <= 820 ? W : W - this.panel.offsetWidth), kept = [];
    for (const p of this.order || (this.order = [...this.list].sort((a, b) => a.rank - b.rank))) { const b = this.tags.get(p), on = p === this.shown || p === this.hot, at = mul(p.dir, R + this.rough(p.dir)), q = this.behind(at) ? null : this.see(at), ok = q && !q.back && q.x > 4 && q.y > 4 && q.x < gap && q.y < H - 4 && !(near && !on && q.d > 4e5); if (b.hidden === !!ok) b.hidden = !ok; if (!ok) continue;
      if (!b.wide) { b.classList.add("named"); b.wide = b.firstChild.offsetWidth; } const w = b.wide, left = q.x + w + 14 > gap, box = [left ? q.x - w - 12 : q.x + 12, q.y - 11, left ? q.x - 12 : q.x + w + 12, q.y + 11]; let named = on || (shelf ? p.kind === shelf : p.rank <= rank); if (named && !on) named = box[0] > 0 && !kept.some(k => box[0] < k[2] && box[2] > k[0] && box[1] < k[3] && box[3] > k[1]); if (named) kept.push(box);
      b.classList.toggle("named", !!named); b.classList.toggle("left", left); b.classList.toggle("on", on); b.style.transform = `translate(${q.x.toFixed(1)}px,${q.y.toFixed(1)}px)`; }
  }
  // Under water: where the pieces lie and how far, held at the edge of the picture when they are out of it.
  point(s, W, H) {
    const v = this.v, out = []; if (s && !this.flight) for (const p of this.list) for (const q of p.parts || []) { const foot = mul(q.dir, v.R - p.depthM), d = len(add(foot, v.eye, -1)), at = add(foot, q.dir, 5 + d * .17); if (d < 3e4) out.push({ p, q, d, at }); } out.sort((a, b) => a.d - b.d); out.length = Math.min(out.length, 5);
    while (this.hints.length < out.length) { const b = document.createElement("button"); b.type = "button"; b.className = "place-hint"; b.append(document.createElement("i"), document.createElement("span")); b.onclick = () => { const o = b.of; this.shown = o.p; this.card(o.p); this.dive(o.p.id, o.p.parts.indexOf(o.q)); }; this.layer.append(b); this.hints.push(b); }
    // The gauge of the depth stands on the left.
    const right = this.panel.hidden || innerWidth <= 820 ? W : W - this.panel.offsetWidth, low = this.panel.hidden || innerWidth > 820 ? H : H - this.covered(), left = right > 900 ? 330 : 0, used = []; this.hints.forEach((b, i) => { const o = out[i], m = o && this.wrecks.models.get(o.q.model), close = o && m && o.d < Math.max(m.hi[2], m.hi[0]) + 45; if (b.hidden === (!!o && !close)) b.hidden = !o || close; if (!o || close) return; b.of = o; const t = `${T(o.q.name || o.p.name)} · ${metres(Math.round(o.d))}`; if (b.lastChild.textContent !== t) { b.lastChild.textContent = t; b.wide = b.offsetWidth; }
      const a = this.see(o.at), cx = (left + right) / 2, cy = low / 2; let x = a.x - cx, y = a.y - cy; const X = (right - left) / 2 - b.wide / 2 - 16, Y = cy - 86, out_ = a.back || Math.abs(x) > X || Math.abs(y) > Y; if (a.back && Math.hypot(x, y) < 1) x = 1; const f = out_ ? Math.min(X / Math.max(1e-6, Math.abs(x)), Y / Math.max(1e-6, Math.abs(y))) : 1; x = cx + x * f; y = cy + y * f; const aside = y > cy ? -36 : 36; while (used.some(u => Math.abs(u[1] - y) < 34 && Math.abs(u[0] - x) < (u[2] + b.wide) / 2 + 8)) y += aside; used.push([x, y, b.wide]);
      b.firstChild.style.transform = `rotate(${out_ ? Math.atan2(y - cy, x - cx) : Math.PI / 2}rad)`; b.style.transform = `translate(${x.toFixed(1)}px,${y.toFixed(1)}px) translate(-50%,-50%)`; });
  }
  // The land a disaster took, or how well its place is known: a circle on the ground.
  ring(g, p) { const R = this.v.R, dist = len(add(mul(p.dir, R), this.v.eye, -1)); for (const [km, name] of [[p.circle && p.circle.km, p.circle && p.circle.name], [p.at.errorKm]]) { const r = (km || 0) * 1000; if (!r || r * 40 < dist || dist < r * .12) continue; const a = r / R, N = northOf(p.dir), E = cross(N, p.dir); g.strokeStyle = name ? "#ffd0bcd8" : "#ffffffa0"; g.lineWidth = 1.6; g.setLineDash(name ? [] : [5, 5]); g.beginPath(); let up = true, best = null; for (let i = 0; i <= 120; i++) { const u = i / 120 * TAU, d = unit(add(mul(p.dir, Math.cos(a)), add(mul(N, Math.cos(u)), E, Math.sin(u)), Math.sin(a))), at = mul(d, R + this.rough(d)), q = this.behind(at) ? null : this.see(at); if (!q || q.back) { up = true; continue; } up ? g.moveTo(q.x, q.y) : g.lineTo(q.x, q.y); up = false; if (!best || q.y > best.y) best = q; } g.stroke(); g.setLineDash([]);
      if (name && best) { g.font = "500 13px Geologica,sans-serif"; g.textAlign = "center"; g.fillStyle = "#fff"; g.shadowColor = "#000"; g.shadowBlur = 6; g.fillText(T(name), best.x, Math.min(best.y + 20, this.H - 12)); g.shadowBlur = 0; } } }
>>>>>>> origin/main

  /* ----- the panel: all places, then one card ----- */
  show(html, keep) { const f = this.fleet, top = keep ? this.panel.scrollTop : 0; if (f && !f.panel.hidden) f.close(); this.panel.innerHTML = html; this.panel.hidden = false; this.panel.scrollTop = top; this.box.classList.add("crafts"); if (innerWidth <= 820) scrollTo(0, 0); this.button.setAttribute("aria-pressed", true); }
  close() { if (this.panel.hidden) return; this.shown = null; this.panel.hidden = true; if (!this.fleet || this.fleet.panel.hidden) this.box.classList.remove("crafts"); this.button.setAttribute("aria-pressed", false); }
  browse() { this.shown = null; this.catalog(); }
  rows(kind) { return this.list.filter(p => p.kind === kind); }
  catalog() {
    this.tab = this.tab || KINDS[0][0]; const rows = this.rows(this.tab), icon = p => p.parts && p.parts[0].model ? `<img src="${HERE}models/${p.parts[0].model}.webp${V}" alt="" loading="lazy" onerror="this.style.visibility='hidden'">` : "<i></i>";
    this.show(`<header><h2>${esc(T("Места"))}</h2><button type="button" data-do="close" aria-label="${esc(T("Закрыть"))}">×</button></header><nav>${KINDS.map(([k, t]) => `<button type="button" data-tab="${k}" aria-pressed="${k === this.tab}">${esc(T(t))}</button>`).join("")}</nav><div class="place-list${rows.some(p => p.parts) ? " seen" : ""}">${rows.map(p => `<button type="button" data-id="${p.id}">${icon(p)}<span><b>${esc(T(p.name))}</b><small>${esc([year(p), p.dead && (p.dead[0] ? T("погибло: {n}", { n: people(p) }) : T("никто не погиб")), p.depthM && T("глубина {x}", { x: T("{x} м", { x: T.num(p.depthM) }).replace(" ", "\u00a0") })].filter(Boolean).join(" · "))}</small></span></button>`).join("")}</div>`);
  }
  open(id, go) { const p = this.find(id); if (!p) return false; this.tab = p.kind; this.part = 0; if (go && this.near !== p) this.fly(p); this.card(p); return true; }
  card(p, keep) {
    this.shown = p; const here = this.near === p, row = (k, t) => t ? `<div><dt>${esc(T(k))}</dt><dd>${esc(t)}</dd></div>` : "", at = p.at, notes = (p.layer && !p.parts ? [] : p.notes || []).map(n => T(n)), m = p.magnitude;
    if (at.errorKm) notes.unshift(T(p.parts && p.parts[0].model ? "Место известно с ошибкой до {r}, модель поставлена в центр этого круга." : "Место известно с ошибкой до {r}.", { r: metres(at.errorKm * 1000) })); if (p.parts && p.parts[0].model) notes.push(T("Модель сделана по описаниям и съёмкам экспедиций, мелкие детали условные.")); if (here && this.lit) notes.push(T("Вода показана прозрачной и светлой, чтобы было видно целиком. На самом деле там темно, а видно на десяток метров.")); else if (!p.parts) notes.push(p.layer ? T("Сам вулкан под водой здесь не нарисован, отмечено только его место.") : T("Постройки и следы разрушений на поверхности не нарисованы, только само место.")); if (this.lent && !here) notes.push(T("Солнце передвинуто, чтобы место было видно."));
    const rows = this.rows(p.kind), i = rows.indexOf(p), side = (d, t) => { const n = rows[(i + d + rows.length) % rows.length]; return `<button type="button" data-id="${n.id}"><small>${esc(T(t))}</small>${esc(T(n.name))}</button>`; }, tool = (k, t, on) => `<button type="button" data-do="${k}"${on === undefined ? "" : ` aria-pressed="${on}"`}>${esc(T(t))}</button>`;
    const acts = here ? `<div class="place-acts">${p.parts.length > 1 ? p.parts.map((q, i) => `<button type="button" data-part="${i}" aria-pressed="${i === this.part}">${esc(T(q.name))}</button>`).join("") : ""}</div><div class="place-acts">${tool("light", "Как на самом деле", !this.lit)}${tool("up", "Всплыть")}</div>` : p.parts ? `<button type="button" class="craft-go" data-do="dive">${esc(T("Погрузиться на {x}", { x: T("{x} м", { x: T.num(p.depthM) }) }))}</button>` : `<button type="button" class="craft-go" data-do="fly">${esc(T("Подлететь"))}</button>`;
    this.show(`<header><button type="button" data-do="list">‹ ${esc(T("Все места"))}</button><button type="button" data-do="close" aria-label="${esc(T("Закрыть"))}">×</button></header>${p.parts && p.parts[0].model && !here ? `<img src="${HERE}models/${p.parts[0].model}.webp${V}" alt="">` : ""}<h2>${esc(T(p.name))}</h2><p class="craft-kind">${esc(when(p))}</p>${acts}
<p class="craft-found">${esc(T(p.text))}</p><dl>${row("Погибли", people(p))}${row("Спаслись", p.saved && T.num(p.saved))}${row("Магнитуда", m && m.map(x => T.num(x, 1)).join("–"))}${row("Глубина", p.depthM && T("{x} м", { x: T.num(p.depthM) }))}${row("Найден на дне", p.found && String(p.found))}${row("Место", angle(at.lat, "{x}° с. ш.", "{x}° ю. ш.") + ", " + angle(at.lon, "{x}° в. д.", "{x}° з. д."))}</dl>
<p class="craft-note">${esc(notes.join(" "))}</p><p class="craft-src">${esc(T("Источники"))}: ${p.sources.map(s => `<a href="${esc(s)}" target="_blank" rel="noopener">${esc(new URL(s).hostname.replace(/^www\./, ""))}</a>`).join(", ")}</p><footer>${side(-1, "Назад")}${side(1, "Дальше")}</footer>`, keep);
  }
  click(e) { const b = e.target.closest("button"); if (!b) return; const d = b.dataset, p = this.shown; if (d.id) this.open(d.id, true); else if (d.tab) { this.tab = d.tab; this.catalog(); } else if (d.part) this.dive(p.id, +d.part); else ({ close: () => this.close(), list: () => this.browse(), fly: () => this.fly(p), dive: () => this.dive(p.id), light: () => { this.lit = !this.lit; this.card(p, true); }, up: () => this.fly(p) })[d.do](); }
}

/* ---------- the world on the screen ------------------------------------------------------------------------ */
let atlas = null, turn = 0, book = null;
async function show(d) { hide(); const me = ++turn; if (d.world.id !== "earth" || !d.view.engine) return null; book = book || fetch(HERE + "earth.json" + V).then(r => { if (!r.ok) throw new Error("earth.json: " + r.status); return r.json(); }).catch(e => { book = null; throw e; }); const data = await book; return me === turn ? atlas = new Atlas(d, data) : null; }
function hide() { turn++; if (atlas) atlas.dispose(); atlas = null; }
addEventListener("genesis:land", e => show(e.detail).catch(x => console.warn("places.js:", x.message))); addEventListener("genesis:leave", hide); T.onchange(() => setTimeout(() => atlas && atlas.words(), 0));
for (const f of [document.querySelector('link[href*="craft/craft.css"]') ? "" : "../craft/craft.css", "places.css"]) if (f) { const l = document.createElement("link"); l.rel = "stylesheet"; l.href = HERE + f + V; document.head.append(l); }
window.GenesisPlaces = { show, hide, open: (id, go = true) => !!atlas && atlas.open(id, go), dive: (id, i) => atlas && atlas.dive(id, i), get atlas() { return atlas; } };
})();
