/* The card of a thing on the world: one look for spacecraft (craft.js) and places (../places/places.js, places-old.js).
 *
 *   GenesisSheet.head({title, sub, back, state}) + reel(items) + share(...) + depth(...) + tiles(...) + acts(...) + more(...) + sides(...)
 *
 * Each returns markup for an <aside class="craft-panel glass">; buttons carry data-* that the owner of the panel reads. Pictures
 * come first, numbers are large, long words and reservations wait under "Подробнее". The dress is craft.css, the glass atlas/glass.js. */
(() => {
"use strict";
if (window.GenesisSheet) return;
const T = window.T, esc = s => String(s ?? "").replace(/[&<>"']/g, c => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;" }[c]));
const data = d => Object.entries(d || {}).map(([k, v]) => ` data-${k}="${esc(v)}"`).join("");
const ICON = {
  back: '<path d="M14.5 5.5 8 12l6.5 6.5"/>', close: '<path d="m6.5 6.5 11 11m0-11-11 11"/>', up: '<path d="M12 19V6m-5.5 5L12 5.5l5.5 5.5"/>', down: '<path d="M12 5v13m-5.5-5 5.5 5.5 5.5-5.5"/>',
  light: '<circle cx="12" cy="12" r="4"/><path d="M12 3v2.2M12 18.8V21M3 12h2.2M18.8 12H21M5.6 5.6l1.6 1.6M16.8 16.8l1.6 1.6M18.4 5.6l-1.6 1.6M7.2 16.8l-1.6 1.6"/>', round: '<path d="M19.5 12a7.5 7.5 0 1 1-2.6-5.7M17.5 3v4h-4"/>', fly: '<path d="m4 11 16-7-6.5 16-2.6-6.6z"/>',
};
const icon = k => `<svg viewBox="0 0 24 24" aria-hidden="true">${ICON[k]}</svg>`;
const round = (k, name) => `<button type="button" class="glass-round" data-do="${k === "back" ? "list" : k}" aria-label="${esc(name)}" title="${esc(name)}">${icon(k)}</button>`;
/// The first sentence is what happened; the rest is for those who open the details.
const split = s => { const m = /^(?:.*?[.!?](?=\s+[«"„“A-ZА-ЯЁÀ-Þ])|.*?。)/s.exec(s); return m ? [m[0], s.slice(m[0].length).trim()] : [s, ""]; };
const head = o => `<header>${o.back ? round("back", o.back) : ""}<div><h2>${esc(o.title)}</h2>${o.sub ? `<p>${o.state ? `<i data-state="${esc(o.state)}"></i>` : ""}${esc(o.sub)}</p>` : ""}</div>${round("close", T("Закрыть"))}</header>`;
/// Views in small pictures: {name, img, spare, on, data}. One alone is as wide as the card.
const reel = items => !items.length ? "" : `<div class="sheet-reel${items.length < 2 ? " one" : ""}">${items.map(q => `<button type="button"${data(q.data)}${q.on === undefined ? "" : ` aria-pressed="${!!q.on}"`}>${q.img ? `<img src="${esc(q.img)}" alt=""${q.spare ? ` data-spare="${esc(q.spare)}"` : ""}>` : ""}<span>${esc(q.name)}</span></button>`).join("")}</div>`;
/// Who died and who was saved: one bar, the parts are shares.
const share = (dead, saved, words) => {
  const mean = dead && dead.length ? (dead[0] + dead[dead.length - 1]) / 2 : 0, cell = (c, k, v) => v ? `<div class="${c}"><b>${esc(v)}</b><small>${esc(T(k))}</small></div>` : "";
  if (!words) return ""; return `<div class="sheet-share">${mean && saved ? `<i style="--dead:${(mean / (mean + saved) * 100).toFixed(1)}%"></i>` : ""}<div>${cell("toll", "Погибли", words)}${cell("saved", "Спаслись", saved && T.num(saved))}</div></div>`;
};
/// A cut through the water from the surface to the bed in its true scale. `bare`: nothing lies there, it is the deep itself.
const MARKS = [[40, "аквалангисты"], [200, "сумерки"], [1000, "вечная темнота"]];
const depth = (m, found, bare) => {
  if (!m) return ""; const H = 128, top = 16, bed = 106, y = v => top + (bed - top) * v / m, lines = MARKS.filter(([v]) => v < m * .8 && y(v) - top > 3), kept = lines.filter(([v], i) => !lines[i + 1] || y(lines[i + 1][0]) - y(v) > 15);
  return `<figure class="sheet-depth"><svg viewBox="0 0 330 ${H}" preserveAspectRatio="xMidYMid slice" aria-hidden="true"><defs><linearGradient id="sheet-water" x1="0" y1="${top}" x2="0" y2="${bed}" gradientUnits="userSpaceOnUse"><stop offset="0" stop-color="#4f9fc4"/><stop offset="${Math.min(.96, 200 / m).toFixed(3)}" stop-color="${m > 200 ? "#174a72" : "#2b6f98"}"/><stop offset="${Math.min(1, Math.max(200 / m + .02, 1000 / m)).toFixed(3)}" stop-color="${m > 600 ? "#071427" : "#123c5e"}"/></linearGradient></defs>
<path d="M0 ${top}q11-4 22 0t22 0 22 0 22 0 22 0 22 0 22 0 22 0 22 0 22 0 22 0 22 0 22 0 22 0 22 0V${H}H0z" fill="url(#sheet-water)"/>${kept.map(([v, w]) => `<path d="M0 ${y(v).toFixed(1)}H330" stroke="#fff" stroke-opacity=".34" stroke-dasharray="2 5"/><text x="318" y="${(y(v) + 12).toFixed(1)}" text-anchor="end">${esc(T("{x} м", { x: T.num(v) }))} · ${esc(T(w))}</text>`).join("")}
<path d="M0 ${bed + 3}q40-6 88-2t96-1 80 2 66-3V${H}H0z" fill="#4b4438"/>${bare ? "" : `<path class="hull" d="M222 ${bed + 2}l5-9 9 1 2-6 13 1 1 5 21 2 6 7z"/>`}</svg>
<figcaption><b>${esc(T("{x} м", { x: T.num(m) }))}</b><small>${esc(found ? T("на дне, найден в {y}", { y: found }) : T("глубина"))}</small></figcaption></figure>`;
};
/// Numbers: {name, value, wide}; the empty ones are left out.
const tiles = list => { const l = list.filter(q => q.value); return l.length ? `<dl class="sheet-tiles">${l.map(q => `<div${q.wide ? ' class="wide"' : ""}><dt>${esc(T(q.name))}</dt><dd${String(q.value).length > 9 ? ' class="long"' : ""}>${esc(q.value)}</dd></div>`).join("")}</dl>` : ""; };
const acts = list => list.length ? `<div class="sheet-acts">${list.map(q => `<button type="button" data-do="${q.do}"${q.on === undefined ? "" : ` aria-pressed="${!!q.on}"`}${q.main ? ' class="main"' : ""}>${q.icon ? icon(q.icon) : ""}${esc(q.name)}</button>`).join("")}</div>` : "";
/// The rest of the story, the reservations and the sources.
const more = (o, open) => `<details class="sheet-more"${open ? " open" : ""}><summary>${esc(T("Подробнее"))}</summary>${(o.text || []).filter(Boolean).map(s => `<p>${esc(s)}</p>`).join("")}${(o.rows || []).filter(r => r[1]).map(([k, v]) => `<p class="row"><span>${esc(T(k))}</span> ${esc(v)}</p>`).join("")}${(o.notes || []).length ? `<p class="note">${esc(o.notes.join(" "))}</p>` : ""}<p class="note">${esc(T("Источники"))}: ${o.sources.map(s => `<a href="${esc(s)}" target="_blank" rel="noopener">${esc(new URL(s).hostname.replace(/^www\./, ""))}</a>`).join(", ")}</p></details>`;
const sides = (a, b) => { const one = (q, c) => q ? `<button type="button" class="${c}" data-id="${esc(q.id)}">${q.img ? `<img src="${esc(q.img)}" alt="">` : ""}<span><small>${esc(q.word)}</small>${esc(q.name)}</span></button>` : ""; return `<footer>${one(a, "to-back")}${one(b, "to-next")}</footer>`; };
/// Puts a card into its panel. A picture that is not there gives way to the spare one, then to its name alone; `keep`: the same card again.
const put = (panel, html, keep) => {
  const old = panel.querySelector(".sheet-reel"), at = keep && old ? old.scrollLeft : 0, open = keep && panel.querySelector(".sheet-more[open]"), top = keep ? panel.scrollTop : 0; panel.classList.add("glass"); panel.innerHTML = html; panel.hidden = false; panel.scrollTop = top;
  for (const i of panel.querySelectorAll("img")) i.onerror = () => { const s = i.dataset.spare; if (s) { delete i.dataset.spare; i.classList.add("whole"); i.src = s; } else i.remove(); };
  if (open) { const m = panel.querySelector(".sheet-more"); if (m) m.open = true; }
  const r = panel.querySelector(".sheet-reel"), on = r && r.querySelector('[aria-pressed="true"]'); if (!r) return; r.scrollLeft = at;
  if (on) { const l = on.offsetLeft - r.offsetLeft, to = l < r.scrollLeft ? l - 24 : l + on.offsetWidth > r.scrollLeft + r.clientWidth ? l + on.offsetWidth - r.clientWidth + 24 : r.scrollLeft; r.scrollTo({ left: to, behavior: keep && !matchMedia("(prefers-reduced-motion: reduce)").matches ? "smooth" : "auto" }); }
  r.onwheel = e => { if (Math.abs(e.deltaY) > Math.abs(e.deltaX) && r.scrollWidth > r.clientWidth + 1) { const was = r.scrollLeft; r.scrollLeft += e.deltaY; if (r.scrollLeft !== was) e.preventDefault(); } };
};
window.GenesisSheet = { esc, split, head, reel, share, depth, tiles, acts, more, sides, put };
})();
