// An airliner or a train under the pointer: a ring, a card and the way along with it. scene.js calls it while the Earth is on the screen.
//
//   const planes = GenesisPlanes(canvas, layer, {view, say});   // layer: the words over the picture; say(null | {name}): what the pointer is on
//   planes.at(x, y, touch);      // what is there, shares of the picture: null or a row of view.plane()
//   planes.open(row); planes.hover(row); planes.tick(); planes.close(); planes.dispose();
//
// Where an airliner is was measured minutes ago, the rest is worked out from its course; a train is worked out altogether. The card says both.
(() => {
'use strict';
const TYPES = { B738: 'Boeing 737-800', A320: 'Airbus A320', A321: 'Airbus A321', A20N: 'Airbus A320neo', A21N: 'Airbus A321neo', B38M: 'Boeing 737 MAX 8', B737: 'Boeing 737-700', B739: 'Boeing 737-900', E75L: 'Embraer E175', A319: 'Airbus A319', B39M: 'Boeing 737 MAX 9', B77W: 'Boeing 777-300ER', B789: 'Boeing 787-9',
  A333: 'Airbus A330-300', A359: 'Airbus A350-900', B788: 'Boeing 787-8', A332: 'Airbus A330-200', CRJ9: 'CRJ900', CRJ7: 'CRJ700', BCS3: 'Airbus A220-300', E190: 'Embraer E190', E195: 'Embraer E195', E295: 'Embraer E195-E2', AT76: 'ATR 72-600', DH8D: 'Dash 8 Q400', B763: 'Boeing 767-300', B752: 'Boeing 757-200', B772: 'Boeing 777-200',
  B77L: 'Boeing 777-200LR', B744: 'Boeing 747-400', B748: 'Boeing 747-8', A388: 'Airbus A380-800', A35K: 'Airbus A350-1000', B78X: 'Boeing 787-10', BCS1: 'Airbus A220-100', E170: 'Embraer E170', CRJ2: 'CRJ200', A339: 'Airbus A330-900' };
const TRAINS = { fast: 'Скоростной поезд', local: 'Пригородный поезд', long: 'Пассажирский поезд', freight: 'Грузовой поезд', metro: 'Поезд метро', tram: 'Трамвай' };
const T = window.T, still = matchMedia('(prefers-reduced-motion:reduce)').matches, V = window.GENESIS_V || '';
const name = f => f.train ? T(TRAINS[f.kind]) : f.call || TYPES[f.type] || f.type, key = f => f.train ? 'train-' + f.train : f.icao, visit = f => f.train ? 'train-' + f.train : 'flight-' + f.icao;
const speed = v => T('{x} км/ч', { x: T.num(Math.round(v * 3.6)) });
// The dress of the cards comes with the craft; where they are not loaded yet it is fetched.
const dress = () => window.GenesisSheet ? Promise.resolve() : dress.on = dress.on || new Promise((ok, no) => {
  if (!document.querySelector('link[href*="craft/craft.css"]')) { const l = document.createElement('link'); l.rel = 'stylesheet'; l.href = 'craft/craft.css' + V; document.head.append(l); }
  const s = document.createElement('script'); s.src = 'craft/sheet.js' + V; s.onload = ok; s.onerror = () => { dress.on = null; no(new Error('sheet.js')); }; document.head.append(s); });

window.GenesisPlanes = (canvas, layer, { view, say }) => {
  const box = canvas.closest('.explore') || canvas.parentElement, panel = document.createElement('aside'), ring = document.createElement('div');
  panel.className = 'craft-panel plane-panel'; panel.hidden = true; box.append(panel); ring.className = 'plane-ring'; ring.hidden = true; layer.append(ring);
  let shown = null, over = null, was = '', along = null, asked = 0;
  const others = () => [window.GenesisCraft && window.GenesisCraft.fleet, window.GenesisPlaces && window.GenesisPlaces.atlas].filter(f => f && f.panel && !f.panel.hidden);
  const again = f => f.train ? view.train(f.train) : view.flight(f.icao), beside = () => !!shown && view.state().craft === visit(shown);
  const numbers = f => {
    if (f.train) return [['Скорость', speed(f.speed)], ['Длина', T('{x} м', { x: T.num(Math.round(f.length)) })]];
    const old = Math.round(f.age / 60); return [['Высота', f.ground ? T('на земле') : f.altitude < 1000 ? T('{x} м', { x: T.num(Math.round(f.altitude / 10) * 10) }) : T('{x} км', { x: T.num(f.altitude / 1000, 1) })], ['Скорость', speed(f.speed)],
      ['Положение измерено', old < 1 ? T('меньше минуты назад') : T('{n} мин назад', { n: T.num(old) })]];
  };
  function card(keep) {
    const S = window.GenesisSheet, f = shown; if (!S || !f) return; along = beside();
    const acts = [along ? { do: 'leave', icon: 'up', name: T('Отстать') } : { do: 'fly', icon: 'fly', main: true, name: T(f.train ? 'Ехать рядом' : 'Лететь рядом') }];
    const lead = f.train ? 'Поезд расчётный: пути настоящие, а расписания всех поездов мира в открытом доступе нет.' : 'Это настоящий рейс. Приёмники на земле слышали его в указанное время, дальше место рассчитано по курсу и скорости.';
    S.put(panel, S.head({ title: name(f), sub: f.train ? '' : TYPES[f.type] || f.type }) + S.acts(acts) + S.tiles(numbers(f).map(([name, value]) => ({ name, value }))) + `<p class="sheet-aside">${S.esc(T(lead))}</p>`
      + `<p class="sheet-aside">${S.esc(f.train ? '© OpenStreetMap contributors (ODbL)' : T('Окраска самолёта условная.') + ' adsb.lol (ODbL)')}</p>`, keep);
  }
  // Once a second the numbers alone: a panel of glass written anew in every picture costs a phone its pace.
  function refresh() {
    if (!shown) return; const f = again(shown); if (!f || view.state().body !== 'earth' || view.past || view.under) return close(); shown = f;
    const at = view.state().craft; if (others().length || at && at !== visit(f) && !(view.state().flying)) return close();
    if (along !== beside()) return card(true);
    const now = numbers(f); panel.querySelectorAll('.sheet-tiles dd').forEach((e, i) => { if (now[i] && e.textContent !== now[i][1]) e.textContent = now[i][1]; });
  }
  const clock = setInterval(refresh, 1000);
  function open(f) {
    over = null; shown = f; asked = performance.now(); const me = asked; for (const o of others()) o.close(); say(null);
    return dress().then(() => { if (me !== asked || !shown) return; card(); box.classList.add('crafts'); if ((window.GENESIS_TALL||(window.GENESIS_TALL=matchMedia('(max-width:820px),(max-width:1100px) and (orientation:portrait)'))).matches) scrollTo(0, 0); }).catch(e => console.warn('planes.js: ' + e.message));
  }
  function close() { shown = null; asked = 0; if (panel.hidden) return; panel.hidden = true; if (!others().length) box.classList.remove('crafts'); tick(); }
  // Back to the ground under it, from where the thing itself can still be seen.
  function leave() { const f = shown; if (f) view.go({ body: 'earth', lat: f.lat, lon: f.lon, distance: f.train ? 900 : f.altitude + 7000, tilt: f.train ? 40 : 0, heading: view.state().heading || 0, fly: !still }); }
  panel.onclick = e => { const b = e.target.closest('button'); if (!b || !shown) return; ({ close, fly: () => { if (!view.follow(key(shown), !still)) close(); else setTimeout(refresh, 60); }, leave: () => { leave(); setTimeout(refresh, 60); } })[b.dataset.do]?.(); };
  const esc = e => { if (e.key === 'Escape' && !panel.hidden) close(); }; addEventListener('keydown', esc);
  // The ring stands round what is chosen or lies under the pointer, while it is small. The canvas is asked for its size only when there is one: every such question may lay the page out anew.
  function tick() {
    const f = over || !beside() && shown, q = f && again(f), H = q && q.x != null ? canvas.clientHeight : 0, size = H && q.size * H, to = size && size < 70 ? `translate(${(q.x * canvas.clientWidth).toFixed(1)}px,${(q.y * H).toFixed(1)}px) scale(${(Math.max(size * 1.25, 30) / 30).toFixed(2)})` : '';
    if (to === was) return; if (!to !== ring.hidden) ring.hidden = !to; if (to) ring.style.transform = to; was = to;
  }
  T.onchange(() => setTimeout(() => { if (shown && !panel.hidden) card(true); }, 0));
  return {
    at: (x, y, touch) => view.plane(x, y, touch ? 28 : 16), open, close, tick, get shown() { return shown; },
    hover(f) { const id = f && key(f); if ((over && key(over)) === id || !f && !over) return; over = f; say(f ? { name: name(f) + (f.train || !f.call ? '' : ' · ' + (TYPES[f.type] || f.type)) } : null); tick(); },
    dispose() { clearInterval(clock); removeEventListener('keydown', esc); close(); panel.remove(); ring.remove(); }
  };
};
})();
