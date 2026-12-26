// The one 3D scene of the page: the viewer of worlds on AIVERSE (world/world.js, docs/world-viewer.md) with the calls
// the main screen knows. Everything stands in it at once: planets, moons, craft, belts, stars; to choose a world is to fly.
//
//   const scene = await GenesisScene(canvas, {base: 'world/', anchor, worlds, title, onFrame, onPick, onHover});
//   await scene.show(world);        // flies there; true once it has come, false when another choice came first
//   scene.state(); scene.go({lat, lon, distance, tilt, heading, hour}); scene.zoom(f); scene.sink(level); scene.rise(); scene.layout({x, y, radius});
(() => {
'use strict';
const clamp = (x, a, b) => Math.max(a, Math.min(b, x)), RAD = Math.PI / 180;
const said = n => typeof n === 'string' ? T(n) : n[T.code] || n.en || n.ru;
const BELTS = { 'main-belt': 'asteroids', 'kuiper-belt': 'kuiper', comets: 'comets', 'oort-cloud': 'oort', 'zodiacal-light': 'dust' }, still = matchMedia('(prefers-reduced-motion:reduce)').matches;
const way = m => m < 1000 ? T('{x} м', { x: T.num(Math.round(m)) }) : T('{x} км', { x: T.num(m / 1000, m < 1e4 ? 1 : 0) });
const settled = () => new Promise(ok => { const t = setTimeout(ok, 60); requestAnimationFrame(() => { clearTimeout(t); ok(); }); });

window.GenesisScene = async (canvas, o) => {
  const globes = Object.fromEntries(o.worlds().filter(w => w.maps).map(w => [w.id, w.maps]));
  const cards = await fetch('globes.json' + (window.GENESIS_V || '')).then(r => r.json()).catch(e => { console.warn(e); return {}; });      // every globe.json in one file
  let view = null;      // frames come before mount() has returned: a world of another star loads for long
  view = await window.GenesisWorld.mount(canvas, { solar: 'solar/', craft: 'craft/', live: 'live/live.json', ...(window.SITE && window.SITE.cities ? { cities: window.SITE.cities, peaks: window.SITE.peaks || null, relief: window.SITE.relief || null } : {}), models: window.SITE && window.SITE.models || null, ...(window.SITE && window.SITE.past ? { past: window.SITE.past } : {}), globes: id => globes[id], infos: url => cards[url], animals: null, anchor: o.anchor, start: o.start,
    onFrame: () => tick() });
  // A star with its planets: from so far that the widest orbit fits beside the panels, a little from above, as the Solar System is drawn.
  const AU = 1.495978707e11; let whole = null;
  const overlook = (w, fly, span = w.span) => { whole = w; const R = w.radiusKm * 1e3, a = o.anchor2 ? o.anchor2() : o.anchor; view.go({ body: w.id, lat: 24, lon: 20, distance: Math.max(R * 4, span * AU * 1.65 / (a.radius * .98)), tilt: 0, heading: 0, fly }); };
  let trip = 0, tags = new Map(), hot = null, cools = 0, seen = [];
  const DISC = 12, point = (id, touched) => { clearTimeout(cools); hot = id; if (touched) cools = setTimeout(() => { hot = null; o.onHover(null); }, 4000); };      // the name asked for by the pointer; a finger does not stay, so its name does
  // Within walls, in water or in ice no star is seen: only the marks of the place itself.
  const inner = q => q && !q.coming, walls = () => !!(inner(view.aboard) || inner(view.descent) || inner(view.hollow) || inner(view.tiding) || inner(view.beneath) || inner(view.seeping) || inner(view.grotting) || inner(view.within)), shut_ = () => walls() || !!view.under;

  // ---- names over the picture: a point and a word, the older gives way --------------------------------------
  const layer = document.createElement('div'); layer.className = 'scene-names'; canvas.after(layer); if (view.over) view.over(layer);      // a drag or the wheel that starts on a word goes to the picture
  const glow = document.createElement('span'); glow.className = 'scene-glow'; glow.hidden = true; layer.append(glow);
  // A name keeps its button while it is on the screen, and nothing is written that is already there: on a phone every word written anew is painted anew.
  const slow = matchMedia('(pointer:coarse)').matches, put = (b, k, v) => { if (b.was[k] === v) return false; b.was[k] = v; return true; };
  const tag = id => tags.get(id) || (tags.set(id, (() => { const b = document.createElement('button'); b.type = 'button'; b.tabIndex = -1; b.was = {}; b.append(document.createElement('i'), document.createElement('span'));
    b.onclick = e => { if (!b.row) return; if (!b.knew) { point(b.row.id, true); return; }      // a point without a word says its name first
      if (e.timeStamp - (lead.shut || -1e9) > 500) b.row.spot ? o.onPlace(b.row) : sunOf(b.row) ? lead(b.row) : o.onPick(b.row); }; b.onpointerdown = () => { b.knew = b.since > 0 && performance.now() - b.since > 250; }; b.onpointerenter = e => { point(b.row && b.row.id, e.pointerType === 'touch'); if (view.hint && b.row && b.row.id && !b.row.craft && !b.row.place && !b.row.spot) view.hint(b.row.id); o.onHover(b.row.spot ? { name: T(b.row.title) } : b.row); }; b.onpointerleave = e => { if (e.pointerType !== 'touch') { point(null); o.onHover(null); } }; layer.append(b); return b; })()), tags.get(id));
  let W = canvas.clientWidth, H = canvas.clientHeight; const sized = new ResizeObserver(() => { W = canvas.clientWidth; H = canvas.clientHeight; names.at = 0; }); sized.observe(canvas);      // read when it changes, not with every frame
  // Stars of one system. From far off they fall together into one point: they share a name then, and a press on it asks which of them to fly to.
  let near = 1; const known = new Map(), sunOf = n => { if (!n || !n.id || n.craft || n.place || n.spot || !o.star2) return null; if (!known.has(n.id)) known.set(n.id, o.star2(n.id)); return known.get(n.id); };
  const small = n => n.radius * near < 13, gap = (a, b) => Math.hypot((a.x - b.x) * W, (a.y - b.y) * H);
  function gather() {      // leaves in `seen` the first star of every heap, with all of them in `heap`
    near = W / Math.max(1, canvas.width); const heads = [], out = [], was = gather.was || new Map(); gather.was = new Map();
    for (const n of seen) {
      delete n.heap; const s = sunOf(n); if (!s || !small(n)) { out.push(n); continue; }
      const h = heads.find(h => h.root === s.root && gap(h.n, n) < (was.get(n.id) === was.get(h.n.id) && was.has(n.id) ? 34 : 26));      // once together, they part a little later: no flicker at the edge
      if (h) { (h.n.heap = h.n.heap || [h.n]).push(n); gather.was.set(h.n.id, h.n.id); gather.was.set(n.id, h.n.id); } else { heads.push({ n, root: s.root }); out.push(n); }
    }
    seen = out;
  }
  const inOrder = l => l.slice().sort((a, b) => o.title(a.id).localeCompare(o.title(b.id), T.locale));
  const heapOf = id => { const n = seen.find(n => n.heap && n.heap.some(q => q.id === id)); return n && n.heap; };
  const heaped = l => (l = inOrder(l)).length === 2 ? T('{a} и {b}', { a: o.title(l[0].id), b: o.title(l[1].id) }) : T('{a} и ещё {n}', { a: o.title(l[0].id), n: l.length - 1 });
  /// A star was pressed or zoomed at: to it, or the question which one. The star at hand is a point when its whole system is seen: then the camera goes down to it.
  function lead(n) {
    const l = n.heap || heapOf(n.id); if (l) return ask(n, l);
    if (n.id === view.state().body) { if (sunOf(n) && small(n)) view.show(n.id, !still); return; } o.onPick(n);
  }
  let menu = null; const shut = () => { if (!menu) return; menu.remove(); menu = null; removeEventListener('pointerdown', aside, true); removeEventListener('keydown', escape, true); }, aside = e => { if (!menu.contains(e.target)) { shut(); lead.shut = e.timeStamp; } }, escape = e => { if (e.key === 'Escape') { e.stopPropagation(); shut(); } };
  function ask(n, l) {
    shut(); menu = document.createElement('div'); menu.className = 'scene-choice'; menu.setAttribute('role', 'group'); menu.setAttribute('aria-label', T('К какой звезде лететь?'));
    for (const q of inOrder(l)) { const b = document.createElement('button'), i = document.createElement('i'), s = sunOf(q); b.type = 'button'; i.style.background = `rgb(${GenesisStar.colour(s.kelvin || 5772).map(v => Math.round(v * 255))})`; b.append(i, o.title(q.id)); b.onclick = () => { shut(); if (q.id === view.state().body) view.show(q.id, !still); else o.onPick(q); }; menu.append(b); }
    (canvas.closest('.explore') || canvas.parentElement).append(menu); const w = menu.offsetWidth, h = menu.offsetHeight; menu.style.transform = `translate(${Math.round(clamp(n.x * W - w / 2, 8, W - w - 8))}px,${Math.round(clamp(n.y * H + 18 + h > H - 8 ? n.y * H - 18 - h : n.y * H + 18, 8, H - h - 8))}px)`;
    addEventListener('pointerdown', aside, true); addEventListener('keydown', escape, true);
  }
  /// The wheel or two fingers draw the picture nearer over a star or a world that is not the one at hand: the camera goes to it (gestures() of world.js asks first). k < 0: nearer.
  let drawn = 0, heard = 0, taken = false; view.lead = (k, x, y, fingers) => {
    const t = performance.now(), on = t - heard < 400; heard = t; if (menu) shut(); if (!on) { drawn = 0; taken = false; } if (taken) return k < 0 || fingers; if (k >= 0) { drawn = 0; return false; } drawn += k;
    const at = view.state().body, me = sunOf({ id: at }); if (drawn > (fingers ? -.12 : -.05) || view.state().flying || shut_()) return false;
    let best = null, least = fingers ? 56 : 40; if (me) for (const n of seen) { const s = sunOf(n); if (!s || s.root !== me.root) continue; const d = gap(n, { x, y }); if (d < Math.max(least, n.radius * near)) { least = d; best = n; } }
    // No star there: another world, a planet or a moon, whose name is seen or whose disc is large enough to be one.
    if (!best && /^(orbit|low|air)$/.test(view.mode)) { least = fingers ? 40 : 26; for (const n of seen) { if (!n.id || n.id === at || n.craft || n.place || n.spot || n.galaxy || n.heap || sunOf(n) || !(tags.get(n.id) || {}).word && n.radius * near < DISC) continue; const d = gap(n, { x, y }); if (d < Math.max(least, n.radius * near)) { least = d; best = n; } } }
    if (!best || best.id === at || best.heap && best.heap.some(q => q.id === at)) return false; taken = true; o.onPick(best); return true;
  };
  function names() {
    const busy = [], most = W < 700 ? 9 : 22; const now = performance.now(), sort = !slow || !(now - names.sorted < 250); if (sort) names.sorted = now; names.pass = (names.pass || 0) + 1; let words = 0; seen = view.names().filter(shut_() ? n => n.place : () => true).concat(view.spotted && !view.past ? view.spotted().map(s => ({ ...view.placed[s.i], ...s, id: 'spot:' + s.i, spot: true, radius: 0, rank: 3 })) : []).sort((a, b) => !!(b.id && b.id === hot) - !!(a.id && a.id === hot) || a.rank - b.rank);
    gather(); if (!names.at || now - names.at > (slow ? 2000 : 700)) { names.at = now; known.clear(); const r = canvas.getBoundingClientRect(); names.taken = [...document.querySelectorAll('.bar>*,#where,#sets,#seek,.galaxy,.here,.name,.lift,.daytime,#epochs,#spots button,.world-item,.crafts,#gauges,.thermo,.craft-panel')].filter(e => e.offsetWidth).map(e => { const q = e.getBoundingClientRect(); return [q.left - r.left, q.top - r.top, q.right - r.left, q.bottom - r.top]; }); }
    for (const n of seen) {
      const x = n.x * W, y = n.y * H, text = n.craft ? said(n.craft.name) : n.spot ? T(n.title) : n.place ? T(n.place.name) + (view.under ? ' · ' + way(n.metres) : '') : n.star ? o.called(n.star) : n.galaxy ? said(n.galaxy.name) : n.heap ? heaped(n.heap) : n.id ? o.title(n.id) : T('Центр Галактики'); if (!text || x < 0 || y < 0 || x > W || y > H) continue;
      const key = n.star ? 'star:' + n.star : n.galaxy ? 'galaxy:' + n.galaxy.id : n.id; let b = tag(key || ''); for (let i = 2; b.pass === names.pass; i++) b = tag(key + ' ' + i); const wide = text.length * 7.6 + 22, r = n.radius * near > 6 ? n.radius * near : 0, fresh = sort || b.pass !== names.pass - 1;
      // Between the two of a close pair flows gas: their names stand under or over them.
      const bound = !!sunOf(n) && (b.bound ??= view.others[n.id]?.sun?.bodies.find(q => q.id === n.id)?.odd?.mate != null);
      const side = (left, drop) => { const m = Math.abs(drop); if (m && m < 4) { const at = Math.sign(drop) * (Math.max(r, bound ? 9 : 0) + (m === 3 ? 37 : 15)), go = Math.max(wide * (m === 2 ? -.2 : -.5), 2 - x); return [x + go, y - 11 + at, x + go + wide, y + 11 + at, go, at]; } const off = left ? x - r - wide < 0 ? 0 : -r : r; return [left ? x + off - wide : x + off + 6, y - 11 + drop, left ? x + off - 6 : x + off + wide, y + 11 + drop, off, drop]; };      // a word stands beside a disc, not across it; drop 1, -1: in the middle under or over it; 2, -2: there, but more to the right; 3, -3: a line farther off
      const others = (r || bound) && sunOf(n) ? seen.filter(q => q !== n && sunOf(q) && q.radius * near > 6) : [], covers = at => others.some(q => Math.hypot(Math.max(at[0] - q.x * W, 0, q.x * W - at[2]), Math.max(at[1] - q.y * H, 0, q.y * H - at[3])) < q.radius * near * 1.02);      // nor across the star beside it, two may touch
      const full = at => at[0] < 0 || at[2] > W || covers(at) || busy.concat(names.taken).some(q => at[0] < q[2] && at[2] > q[0] && at[1] < q[3] && at[3] > q[1]);
      if (fresh) { if (b.pass !== names.pass - 1 || full(side(b.left, b.drop))) { b.left = !bound && x + r + wide > W; b.drop = bound ? 1 : 0; if (full(side(b.left, b.drop))) { const way = [...bound ? [] : [[!b.left, 0]], ...sunOf(n) && !bound ? [[b.left, -20], [!b.left, -20], [b.left, 20], [!b.left, 20], ...r ? [[false, 1], [false, -1], [false, 2], [false, -2]] : []] : [], ...bound ? [[false, -1], [false, 2], [false, -2], [false, -3], [false, 3]] : []].find(([l, d]) => !full(side(l, d))); if (way) [b.left, b.drop] = way; } } }      // on the other side where the first one is taken, a sun also over and under its point; where it stands well it stays, or words would jump as the camera turns
      const left = b.left, at = side(left, b.drop), off = at[4];
      if (fresh) b.word = !(left && r && !off) && ((n.id && n.id === hot) || words < most && !covers(at) && !busy.concat(names.taken).some(q => at[0] < q[2] && at[2] > q[0] && at[1] < q[3] && at[3] > q[1])); if (b.word) { busy.push(at); words++; }
      b.since = b.word ? b.since || now : 0; b.row = n; b.pass = names.pass; const look = (n.craft ? 'craft' : n.spot ? 'place' : n.place ? 'place ' + (n.place.parts ? 'sunk' : n.place.kind) : 'body') + (left ? ' left' : '') + (b.word ? '' : ' mute') + (n.radius > 6 || view.others[n.id]?.spread ? ' big' : ''), aside = off || b.drop ? off.toFixed(slow ? 0 : 1) + 'px ' + at[5].toFixed(slow ? 0 : 1) + 'px' : '';
      if (put(b, 'gone', false)) b.hidden = false; if (put(b, 'look', look)) b.className = look; if (put(b, 'text', text)) b.lastChild.textContent = text; if (put(b, 'aside', aside)) b.lastChild.style.translate = aside;
      // a place under a passing cloud goes out and comes back softly, not at a quarter of its light
      const faint = (n.id && n.id === hot) ? 1 : +clamp(n.strength, n.place ? .05 : .25, .95).toFixed(slow ? 1 : 2), place = `translate(${x.toFixed(1)}px,${y.toFixed(1)}px)`; if (put(b, 'faint', faint)) b.style.opacity = faint; if (put(b, 'place', place)) b.style.transform = place;
    }
    for (const [id, b] of tags) if (b.pass !== names.pass) { if (put(b, 'gone', true)) b.hidden = true; if (tags.size > 160 && names.pass - b.pass > 600) { b.remove(); tags.delete(id); } }
    // From where the whole system is seen its star is a point: the glow keeps it the brightest thing there, in its own colour.
    const s = whole && view.state().body === whole.id ? seen.flatMap(n => n.heap || n).find(n => n.id === whole.id) : null; const dark = !s || s.radius > 40; if (glow.hidden !== dark) glow.hidden = dark; if (dark) return;
    const size = clamp(H * .16, 70, 130); glow.style.cssText = `width:${size}px;height:${size}px;opacity:${clamp((40 - s.radius) / 25, 0, 1).toFixed(2)};transform:translate(${(s.x * W - size / 2).toFixed(1)}px,${(s.y * H - size / 2).toFixed(1)}px);--c:${GenesisStar.colour(whole.starK).map(v => Math.round(v * 255))}`;
  }
  let last = 0, deep = null;      // the scale of layers in a giant (depths.js)
  let planes = true; const fly = far => { if (planes === !far || !view.traffic) return; planes = !far; view.traffic({ planes }); };      // from orbit hundreds of airliners are only specks over the continents
  // Airliners and trains: a ring, a card, the way along with them (planes.js). Loaded with the Earth.
  let planes_ = null, called = false; const crew = () => { if (called || !view.plane) return; called = true; window.GENESIS_LOAD('planes.js', 'GenesisPlanes').then(() => { planes_ = window.GenesisPlanes(canvas, layer, { view, say: q => o.onHover(q) }); }).catch(e => { called = false; console.warn(e); }); };
  // An animal: the camera goes along with it, and a panel says why it is the way it is (follow.js). Loaded where somebody lives.
  let along = null, bidden = false; const guide = () => { if (bidden || !view.beastAt || !scene.fauna || !scene.fauna.has()) return; bidden = true; window.GENESIS_LOAD('follow.js', 'GenesisFollow').then(() => { along = window.GenesisFollow(canvas, { view, kinds: () => scene.fauna.kinds, say: q => o.onHover(q) }); }).catch(e => { bidden = false; console.warn(e); }); };
  // Anything else that stands, lies, flows or hangs there: a card about it (things.js). Loaded with the first press.
  let label = null, calling = null; const things = () => calling = calling || window.GENESIS_LOAD('things.js', 'GenesisCards').then(() => label = window.GenesisCards(canvas, { view, world: async id => ({ id, name: o.title(id), numbers: view.numbersOf ? await view.numbersOf(id) : null }) })).catch(e => { calling = null; throw e; });
  const thing = (x, y) => {
    const s = view.state(); if (!view.thingAt || s.orbit || s.flying || s.craft || view.past || view.strolled) return null; const t = view.thingAt(x, y); if (!t || t.kind !== 'sky') return t; const n = view.pick(x, y, 0); if (!n || !n.id || n.id === s.body || n.craft || n.place || n.galaxy) return t;
    return { ...t, kind: 'disc', other: { id: n.id, name: o.title(n.id), star: !!sunOf(n), ...view.discOf ? view.discOf(n.id) : {} } };
  };
  function tick() { if (!view) return; if (label) label.tick(); if (view.state().altitude < 6e4) guide(); if (along) along.tick(); const t = performance.now(), up = view.state().altitude; const earth = view.state().body === 'earth' && !view.past; if (earth) crew(); name(earth && view.drawn && !canvas.closest('.reading')); if (up > 1.2e6) fly(true); else if (up < 8e5) fly(false); if (view.drawn && t - last > 30) { last = t; names(); if (planes_) planes_.tick(); } const q = view.depth, sea = view.under; if (q || sea || deep) { deep = deep || window.GenesisDepths(canvas.closest('.explore') || canvas.parentElement); const at = view.state().body, afar = !!(view.others || {})[at]; if (sea) deep.sea(sea, afar); else deep.show(q && view.strata(at), q, afar); } o.onFrame(scene); }

  // A satellite, a piece of debris or a small moon under the pointer says what it is; a finger asks by a tap.
  let asked = 0, round = null; const about = e => { const t = performance.now(); if (e.buttons || hot || t - asked < 60) return; asked = t; const r = canvas.getBoundingClientRect(), f = planes_ && e.pointerType !== 'touch' ? planes_.at((e.clientX - r.left) / r.width, (e.clientY - r.top) / r.height) : null; if (planes_) planes_.hover(f); const b = !f && along && !walls() && e.pointerType !== 'touch' ? along.at((e.clientX - r.left) / r.width, (e.clientY - r.top) / r.height) : null; if (along) along.hover(b); if (f || b) { round = null; canvas.style.cursor = 'pointer'; return; } const q = view.circling((e.clientX - r.left) / r.width, (e.clientY - r.top) / r.height), name = q && q.name;
    if (name !== round || canvas.style.cursor === 'pointer') { round = name; canvas.style.cursor = q ? 'help' : ''; o.onHover(q); } };
  canvas.addEventListener('pointermove', about); canvas.addEventListener('pointerleave', () => { if (planes_) planes_.hover(null); if (along) along.hover(null); if (round) { round = null; o.onHover(null); } });
  // Only a name that is seen leads somewhere (the owner's rule); beside the names a press leads nowhere. Three things are plain enough to be pressed without one:
  // from orbit the disc of another world, and an airliner or a train, which only opens its card,
  // and an animal, with which the camera goes along. A drag is not a click.
  // A finger is heard as it goes up: where the pictures are slow the browser takes a short tap for a long press and sends no click.
  let down = null, fingers = 0, wander = 0, caught = false; canvas.addEventListener('pointerdown', e => { fingers = e.isPrimary ? 1 : fingers + 1; if (e.isPrimary) { down = [e.clientX, e.clientY, e.pointerType, e.timeStamp]; wander = 0; caught = !!view.captured; } });
  // How far the pointer has been from where it went down: a turn of the camera that ends where it began is no press. Where pictures are slow, one event stands for several movements.
  canvas.addEventListener('pointermove', e => { if (!down || !e.isPrimary || !e.buttons) return; const all = e.getCoalescedEvents ? e.getCoalescedEvents() : []; for (const q of all.length ? all : [e]) wander = Math.max(wander, Math.hypot(q.clientX - down[0], q.clientY - down[1])); }, { passive: true });
  canvas.addEventListener('pointerup', e => { if (e.pointerType === 'touch' && e.isPrimary && fingers === 1 && down && e.timeStamp - down[3] < 700) press(e); });
  canvas.addEventListener('click', e => { if (!down || down[2] !== 'touch') press(e); });
  const press = e => { if (!down || Math.max(wander, Math.hypot(e.clientX - down[0], e.clientY - down[1])) > (down[2] === 'touch' ? 12 : 6)) return; asked = 0; about(e); if (walls() || e.timeStamp - (lead.shut || -1e9) < 500) return;
    const r = canvas.getBoundingClientRect(), x = (e.clientX - r.left) / r.width, y = (e.clientY - r.top) / r.height, f = planes_ && planes_.at(x, y, down[2] === 'touch'); if (f) { planes_.open(f); return; }
    const b = along && along.at(x, y, down[2] === 'touch'); if (b) { along.open(b); return; }
    const q = e.timeStamp - down[3] < 700 ? caught ? thing(.5, .5) : thing(x, y) : null; if (q) { things().then(() => label.open(q)).catch(e => console.warn(e)); return; } if (label) label.close();
    const s = view.state(), n = s.orbit ? view.pick(x, y, 0) : null; if (!n || !n.id || n.place || n.spot || n.galaxy || n.id === s.body || n.craft && s.craft === n.id || n.radius * r.width / canvas.width < DISC) return;
    if (sunOf(n)) lead(n); else o.onPick(n); };

  // Whose data the Earth is drawn from: the licences ask for it on the screen itself, not behind a link.
  const credit = document.createElement('small'); credit.className = 'scene-credit'; credit.hidden = true; credit.lang = 'en'; credit.innerHTML = 'Map data © <a href="https://www.openstreetmap.org/copyright" target="_blank" rel="noopener">OpenStreetMap</a>'; canvas.after(credit);
  // The owner of the map is named for five seconds when the Earth is first drawn, then stands with all others in «Источники»: so the guidelines of OSMF allow (osmfoundation.org/wiki/Attribution).
  let named = false, naming = 0; const name = here => { if (named) return; if (!here) { clearTimeout(naming); naming = 0; credit.hidden = true; } else if (!naming) { credit.hidden = false; naming = setTimeout(() => { named = credit.hidden = true; }, 5000); } };

  view.wreck ||= async () => false; view.thin ||= () => view;      // a viewer built before the wrecks: their places open, the hulls are not there yet
  let model = null, pics = null, wants = '', shining = 0, going = null, truly = null, facts = null;
  // The date of the picture goes on as the true one does. It is given in steps: each turns the planet under its star by a hair and the frames before no longer
  // fit, so a picture at rest gets one a minute (and Safari its pause for breath), one in motion every five seconds. Between them `behind` tells how far the star has gone.
  // A date somebody set (a comet on its day) goes on from there. It stands on the way, beside a craft, on a walk, at another age and among the blocks of rings, which have a clock of their own.
  const today = () => Date.now() / 864e5 + 2440587.5, opened = view.jd || today(); let given = opened, known_ = opened, shift = 0, speed = 1, look = '', fast = null, ridden = null;
  const late = () => { const jd = view.jd || opened; if (speed > 1) return 0; if (Math.abs(jd - known_) > 1e-7) { known_ = jd; shift = jd >= opened && jd <= given ? 0 : jd - today(); } return (today() + shift - jd) * 86400; };
  const hostOf = id => { const w = o.worlds().find(w => w.id === id); return w && w.parent && w.parent !== 'sun' ? w.parent : id; };
  const clock = setInterval(() => {
    const s = view.state(); if (document.hidden || !s.body || speed > 1) return; if (view.ring) ridden = hostOf(s.body); else if (ridden && hostOf(s.body) !== ridden) ridden = null;
    const pose = [s.body, s.lat.toFixed(4), s.lon.toFixed(4), s.distance.toPrecision(4), s.heading.toFixed(1), s.tilt.toFixed(1)].join(), moves = pose !== look, wait = late(); look = pose;
    if (wait < (moves || !fast || fast.body !== s.body || fast.turn === null && s.sun && s.sun.real ? 5 : 60) || s.flying || s.craft || view.strolled || view.aged || view.past || ridden) return;
    const own = shift === 0; view.time(today() + shift); known_ = view.jd; if (own) given = view.jd; const n = view.state(), a = s.sun, b = n.sun;
    fast = { body: s.body, turn: a && b && a.real && b.real ? (((a.lon - b.lon + 540) % 360 + 360) % 360 - 180) / wait : fast && fast.body === s.body ? fast.turn : null };
  }, 1000);
  // Faster than in truth the scene moves the date itself, every frame: moons go round planets, planets round stars, all of them turn, and phases and eclipses go with them.
  // `away`: days between the date in the picture and today's; now() takes both the date and the star back.
  const pace = r => { if (!view.rush || r === speed) return; if (speed === 1) late(); speed = r; view.rush(r > 1 ? r / 86400 : 0); if (r === 1) { known_ = view.jd; shift = known_ - today(); fast = null; } };
  const now = () => { pace(1); cancelAnimationFrame(shining); going = null; view.time(today()); known_ = given = view.jd; shift = 0; fast = null; view.sunOver(null); };
  const scene = {
    pace: view.rush && pace, now, get away() { return speed > 1 ? view.jd - today() : (late(), shift); }, get date() { return speed > 1 ? view.jd : today() + (late(), shift); }, get carried() { return view.carried || 0; }, rounds() { return view.rounds ? view.rounds() : null; },
    get behind() { const s = view.state(); return fast && fast.body === s.body ? late() * (fast.turn || 0) : 0; },
    engine: true, view, canvas, get altitude() { return this.state().altitude; }, get orbit() { return this.state().orbit; }, caption: '', get flying() { return view.state().flying; }, get under() { return view.under; }, get depth() { return view.depth; }, get loading() { return view.depth ? null : view.loading; },
    state() { const s = view.state(), u = view.under; return u ? { ...s, dive: u, altitude: -u.depthM, level: u.level, lat: u.lat, lon: u.lon, orbit: false } : { ...s, dive: view.depth, rings: s.body.endsWith('-rings') || !!view.ring, altitude: s.craft && !/^(flight|train)-/.test(s.craft) ? s.distance : s.altitude, height: s.altitude, orbit: s.orbit && !s.craft }; },      // beside a craft `altitude` is the way to it, `height` is over the ground
    get climate() { return view.climate || null; },      // of the ground of another age
    get g() { return model; }, get pics() { return pics; },      // what the model says about a planet of the atlas (globe.json): the thermometer and the manometer go by it
    async show(w, fly = true, opening = null, wide = 0) {      // wide: au around a star that the picture has to hold (nest.js)
      model = pics = null; if (w.maps && w.atlas) { const m = w.maps; (cards[m] ? Promise.resolve(cards[m]) : fetch(m + 'globe.json').then(r => r.json())).then(g => { if (wants !== m) return; model = g; const im = new Image(); im.onload = () => { if (wants === m) pics = { ground: im }; }; im.src = m + 'ground.jpg'; }).catch(e => console.warn('scene: ' + e.message)); wants = m; } else wants = '';
      const id = w.id, me = ++trip, belt = BELTS[id];
      if (w.kind === 'craft') { if (Math.abs(scene.away) > 4e-4) now(); await view.fleet; const c = view.crafts.find(c => c.live === id || c.id === id); if (me !== trip) return false; if (!c || !view.craft(c.id, c.body, fly)) throw new Error('no place for ' + id); }
      else if (belt === 'comets') view.go({ body: 'sun', lat: 28, lon: 0, distance: 3.5e12, tilt: 0, heading: 0, fly });      // out to Saturn, where most of their orbits bend
      else if (belt) view.belt(belt);      // started without a flight it snaps back to the overview of the Sun
      // A planet whose orbit nobody knows has no place in its system: to its star.
      else if (w.kids || w.cat || w.flies) { const at = w.kids ? w : o.star(w), q = at.system && at.system(), close = !wide && (w.neutron || w.beside || w.deep || w.sun || w.film); if (q && view.system) await view.system(q); if (me !== trip) return false; if (!close && (w.kids || q && !q.planets.some(p => p.id === id || (p.moons || []).some(m => m.id === id)))) overlook(at, fly, wide || at.span); else view.show(id, fly); if (view.coming) await view.coming; if (me !== trip) return false; }
      else { view.show(id, fly); if (view.coming) await view.coming; if (me !== trip) return false; if (opening) { await settled(); view.go({ body: id, lat: opening.lat, lon: opening.lon, distance: view.state().distance, tilt: 0, heading: 0, fly: false }); if (!opening.real) view.sunOver(...opening.sun); } }      // the view of the first picture (opening.js)
      await settled(); for (let calm = 0; calm < 2;) { if (me !== trip) return false; calm = view.state().flying ? 0 : calm + 1; await settled(); } return true;
    },
    wide(w, au) { overlook(w, !still, au); },      // the star chosen already, from as far off as its companions need
    go(q) {
      if (q.ring) { const s = view.state(), at = s.body.replace(/-rings$/, ''); view.show((at === 'sun' ? 'saturn' : at) + '-rings', !still); return this; } if (q.at) { const c = view.state().craft; if (c) view.craft(c); return this; }      // among the blocks of the rings; to a part of a craft: the craft for now
      const { hour, sun, ...at } = q; this.polar = false; let low = null;
      if (sun) this.shine(...sun);      // the light of the place itself: a plume is seen against the dark
      else if (hour != null && at.lat != null) low = this.light(at.lat, at.lon);
      // At the pole of an upright world the star never climbs: seen from its side over the pole, the far walls are lit. A small body is no ball: from aside the eye would miss its end.
      view.go({ fly: !still, ...(at.lat == null || hour == null ? {} : low && low.high < 30 ? { tilt: view.state().radius < 3e5 ? 20 : 50, heading: at.lat > 0 ? 0 : 180 } : { tilt: 0, heading: 0 }), ...at }); return this;
    },
    /// The pointer is over the name of a place, or a finger has come down on it: what go() would show is asked for already.
    scout(q) { if (q && q.lat != null && view.scout) view.scout(q); },
    /// Daylight for a place of this body: the star is moved when it stands low there, or never rises now (`polar`): atlas/daytime.js. The page says so.
    light(lat, lon) {
      const s = view.state(), D = window.GenesisDaytime; if (!s.sun || s.sun.real === undefined) return null; const w = o.worlds().find(w => w.id === s.body) || { id: s.body }; if (w.locked) return null;      // its day never moves
      if (s.sun.real) truly = { body: s.body, ...s.sun };
      const to = D.daylight(lat, lon, going && going.body === s.body ? going : s.sun, D.lean(w, this.bodies), D.sense(w)); this.polar = !!truly && truly.body === s.body && Math.abs(lat - truly.lat) >= 90; if (to) this.shine(to.lat, to.lon); return to;
    },
    /// The star goes to its new place smoothly, by the shorter way round; null: back to where it truly is.
    shine(lat, lon) {
      cancelAnimationFrame(shining); going = null; const { body, sun: s } = view.state(); if (!s) return; if (s.real) truly = { body, ...s }; const back = lat == null;
      if (back) { if (s.real) return; if (!truly || truly.body !== body) { view.sunOver(null); return; } ({ lat, lon } = truly); } if (still) { view.sunOver(back ? null : lat, lon); return; }
      const t0 = performance.now(), turn = ((lon - s.lon + 540) % 360 + 360) % 360 - 180; going = { body, lat, lon };
      (function step() { const t = Math.min(1, (performance.now() - t0) / 1400), k = t * t * (3 - 2 * t); if (view.state().body !== body) { going = null; return; } if (t < 1) { view.sunOver(s.lat + (lat - s.lat) * k, s.lon + turn * k); shining = requestAnimationFrame(step); } else { going = null; view.sunOver(back ? null : lat, lon); } })();
    },
    get strata() { return view && view.strata ? view.strata() : null; },      // what a giant is made of: the ring of gases (atlas/gases.js)
    get year() { return view.year || null; }, season(ls) { cancelAnimationFrame(shining); going = null; view.season(ls); },      // the time of the year: the second slider of atlas/daytime.js, the thermometer
    get weather() { return view.weather || null; }, sky(kind) { if (view.sky) view.sky(kind); },      // the weather over the place: the button of atlas/weather.js
    polar: false, get bodies() { return facts || (facts = o.facts ? new Map(o.facts().map(b => [b.id, b])) : null); },
    craft(id) { return view.craft(id); }, home() { const s = view.state(); if (s.craft) view.show(s.body, !still); else if (whole && whole.id === s.body) overlook(whole, !still); else view.home(); }, rise() { if (whole && whole.id === view.state().body) overlook(whole, !still); else view.home(); }, zoom(f) { view.zoom(f); }, layout(a) { view.layout(a); }, wake() {},
    drive(x, y, dt) { view.drive(x, y, dt); }, gaze(x, y, dt) { view.gaze(x, y, dt); }, get steers() { return view.steers; },      // the glass sticks (atlas/touch.js)
    sink(level) { view.sink(level); }, dive(q) { const at = view.state(); if (view.airy) this.light(at.lat, at.lon); if (view.airy) view.sink(view.state().body === 'jupiter' ? -9e3 : -4e4);      // among the towers of Jupiter's clouds: farther down the haze is all there is
      else view.dive(q); }, filter(kinds) { if (view.kinds) view.kinds(kinds); }, bare(on) { if (view.bare) view.bare(on); }, sunOver(a, b) { view.sunOver(a, b); }, searchlight(p, x, y) { view.searchlight(p, x, y); }, get animals() { return view.wild; }, find: f => view.find(f),
    places(id, list) { if (view.spots) view.spots(id, list); }, maybe(on) { if (view.plumes) view.plumes(on); },      // the places of the list, as marks in the picture; what is not confirmed is drawn only while it is chosen
    lift(hold) { trip += hold ? 1 : 0; if (view.lift && !still) view.lift(hold); },      // a world is chosen whose files are still on their way; hold: which one is not known yet
    prepare() { return view.prepare ? view.prepare() : null; },
    hint(id) { if (view.hint) view.hint(id); },      // the pointer is over its name
    names: () => seen, words() { names(); }, sleep(on) { view.sleep(on); }, dispose() { trip++; clearInterval(clock); shut(); if (planes_) planes_.dispose(); layer.remove(); credit.remove(); view.dispose(); }
  };
  // Herds near the ground, in the words of site/wildlife.js
  if (o.herds) { let kinds = [], of = null, at = null; const table = () => { const b = view.state().body, w = view.living; if (of !== w || at !== b) { of = w; at = b; kinds = (w && w.table.planets[b] || { kinds: [] }).kinds.map(k => ({ ...k, body: k.id || k.file })); } return kinds; };      // of the age on the scale, not only of today
    await view.animals('world/animals/fauna.json', 'world/animals/').catch(e => console.warn(e));
    scene.fauna = { has: () => table().length > 0, get past() { return !!view.past; }, read: async () => { if (view.settled) await view.settled(); }, get kinds() { return table(); }, find: (f, from) => view.find(f, from), bodyOf: f => view.bodyOf(f), near: () => view.herds(), cries: () => view.cries ? view.cries() : [], noises: () => view.noises ? view.noises() : null, ear: () => view.ear ? view.ear() : null, muffled: at => view.muffled(at), sources: () => view.sources ? view.sources() : [],
      over: el => view.over(el), follow: id => { const b = along && view.beastOf(id); return b ? along.open(b) : false; }, get followed() { return along && along.shown; },
      sea: view.wade && { get kinds() { return view.shoals(view.state().body); }, go: async () => { const p = await view.wade(); if (p) scene.light(p.lat, p.lon); return p; }, near: () => view.near().filter(q => q.line), great: call => { const q = call === 'raft' ? view.drifter : view.giant; return q ? [{ id: q.id, x: .5, y: .5, distance: q.metres }] : []; } } }; }
  // The planet at another age, billions of years after birth: base is the folder with evolution/ (atlas/time.js). null: today.
  // The scale of the main screen (epochs.js) keeps the moment for the whole system, so the slider of an article asks it.
  const tales = {}; scene.age = async (t, base) => { if (window.GenesisEpochs && GenesisEpochs.world) { GenesisEpochs.follow(t); return; }
    const s = base ? await (tales[base] = tales[base] || window.GenesisTime.story(base)) : null; if (t == null) { if (scene.aged) view.age(scene.aged[0], null, scene.aged[1]); scene.aged = null; } else { scene.aged = [s, base]; view.age(s, t, base); } };
  return scene;
};
})();
