// How to steer right now, as a picture of keys, and the way back: "to the surface" under water, "to orbit" near the ground.
//
//   const h = GenesisHelm.mount(parent, {view: () => view, orbit: true});   h.words();  h.dispose();
//
// `view` is the viewer of examples/world: mode, captured, surface(), home(). orbit: false where the page has a button of its own for that.
// The keys show for a while whenever the way of steering changes and on the round button; to fingers only the ways back are shown.
(function () {
'use strict';
if (window.GenesisHelm) return;
const T = window.T || (s => s);
const CSS = `
.helm{position:absolute;left:50%;bottom:calc(24px + env(safe-area-inset-bottom,0px));transform:translateX(-50%);z-index:6;display:flex;align-items:flex-end;justify-content:center;gap:10px;pointer-events:none;font:500 13px/1.25 -apple-system,"SF Pro Text",system-ui,sans-serif;color:#f6f8fc;-webkit-user-select:none;user-select:none}
.helm>*{pointer-events:auto}.helm [hidden]{display:none!important}
.helm .keys{--glass-r:22px;display:flex;gap:18px;align-items:flex-end;padding:12px 18px;pointer-events:none;transition:opacity .35s,transform .35s,visibility 0s}
.helm .keys.away{opacity:0;visibility:hidden;transform:translateY(8px);position:absolute;bottom:0;transition:opacity .35s,transform .35s,visibility 0s .35s}
.helm .key{display:grid;justify-items:center;gap:6px;white-space:nowrap}.helm .key svg{display:block;height:46px;width:auto;fill:none;stroke:currentColor;stroke-width:1.6;stroke-linecap:round;stroke-linejoin:round}
.helm .key text{fill:currentColor;stroke:none;font:600 11px -apple-system,system-ui,sans-serif;text-anchor:middle}
.helm button{font:inherit;color:inherit;min-height:44px;border:0;cursor:pointer}
.helm .go{--glass-r:22px;display:flex;align-items:center;gap:8px;padding:0 18px 0 14px;font-weight:600;font-size:15px;white-space:nowrap}.helm .go svg,.helm .ask svg{width:22px;height:22px;fill:none;stroke:currentColor;stroke-width:1.8;stroke-linecap:round;stroke-linejoin:round}
.helm .go:hover{background:#fffffff0;color:#0a0f1f}.helm button:focus-visible{outline:2px solid #fff;outline-offset:2px}
.helm .ask{--glass-r:50%;width:44px;padding:0;display:grid;place-items:center}
/* The main screen of the site has its own button to orbit at the foot. */
.explore>.helm{bottom:calc(84px + env(safe-area-inset-bottom,0px))}
@media(pointer:coarse){.helm .keys,.helm .ask{display:none!important}.helm,.explore>.helm{bottom:calc(172px + env(safe-area-inset-bottom,0px))}}
@media(max-width:900px){.helm .keys{gap:12px;padding:10px 12px}}
@media(prefers-reduced-motion:reduce){.helm .keys{transition:none}}`;
const cap = (x, y, s, w = 20) => `<rect x="${x}" y="${y}" width="${w}" height="20" rx="5"/><text x="${x + w / 2}" y="${y + 14}">${s}</text>`;
const PIC = {
  wasd: `<svg viewBox="0 0 70 46">${cap(25, 1, 'W')}${cap(2, 24, 'A')}${cap(25, 24, 'S')}${cap(48, 24, 'D')}</svg>`,
  eq: `<svg viewBox="0 0 42 46">${cap(2, 1, 'E')}${cap(2, 24, 'Q')}<path d="M33 17V6m-4 4l4-4 4 4M33 29v11m-4-4l4 4 4-4"/></svg>`,
  shift: `<svg viewBox="0 0 50 46">${cap(2, 24, 'Shift', 46)}</svg>`,
  space: `<svg viewBox="0 0 62 46">${cap(2, 24, '', 58)}<path d="M22 32v4h18v-4"/></svg>`,
  esc: `<svg viewBox="0 0 38 46">${cap(2, 24, 'Esc', 34)}</svg>`,
  drag: '<svg viewBox="0 0 52 46"><rect x="15" y="6" width="22" height="34" rx="11"/><path d="M26 6v12M15 18h22"/><path d="M16 17c0-6 4-10 9.3-10.300V17z" fill="currentColor"/><path d="M9 19l-5 4 5 4M43 19l5 4-5 4"/></svg>',
  wheel: '<svg viewBox="0 0 40 46"><rect x="9" y="6" width="22" height="34" rx="11"/><rect x="17.5" y="12" width="5" height="10" rx="2.5" fill="currentColor"/></svg>',
  move: '<svg viewBox="0 0 52 46"><rect x="15" y="6" width="22" height="34" rx="11"/><path d="M26 6v12M15 18h22M9 19l-5 4 5 4M43 19l5 4-5 4"/></svg>',
  click: '<svg viewBox="0 0 40 46"><rect x="9" y="6" width="22" height="34" rx="11"/><path d="M20 6v12M9 18h22"/><path d="M10 17c0-6 4-10 9.3-10.300V17z" fill="currentColor"/></svg>'
};
// Which keys, and what they do, by the way of steering. head: the mouse, free or captured.
const head = own => own ? [['move', 'осмотреться'], ['esc', 'отпустить мышь']] : [['click', 'захватить мышь'], ['drag', 'осмотреться']];
const LISTS = {
  orbit: () => [['drag', 'крутить планету'], ['wheel', 'ближе и дальше'], ['wasd', 'лететь над планетой']],
  low: () => [['wasd', 'лететь по взгляду'], ['eq', 'выше и ниже'], ['drag', 'тянуть землю'], ['wheel', 'ближе и дальше']],
  fly: own => [['wasd', 'лететь по взгляду'], ['eq', 'выше и ниже'], ['shift', 'быстрее'], ...head(own)],
  swim: own => [['wasd', 'плыть по взгляду'], ['eq', 'выше и ниже'], ['shift', 'быстрее'], ['wheel', 'шаг вперёд и назад'], ...head(own)],
  walk: own => [['wasd', 'идти'], ['shift', 'быстрее'], ['space', 'прыгнуть'], ['eq', 'взлететь: E'], ...head(own)],
  air: () => [['wasd', 'лететь по взгляду'], ['shift', 'быстрее'], ['drag', 'осмотреться'], ['wheel', 'ближе и дальше']]
};
const UP = '<svg viewBox="0 0 24 24" aria-hidden="true"><path d="M12 13V3m-4 4l4-4 4 4M3 17c2 0 2-1.5 4.5-1.500S10 17 12 17s2-1.5 4.5-1.500S19 17 21 17M3 21c2 0 2-1.5 4.5-1.500S10 21 12 21s2-1.5 4.5-1.500S19 21 21 21"/></svg>';
const ORBIT = '<svg viewBox="0 0 24 24" aria-hidden="true"><circle cx="12" cy="12" r="4.5"/><ellipse cx="12" cy="12" rx="10.5" ry="4" transform="rotate(-28 12 12)"/></svg>';
const ASK = '<svg viewBox="0 0 24 24" aria-hidden="true"><rect x="2" y="5.5" width="20" height="13" rx="3"/><path d="M6 9.500h.01M10 9.500h.01M14 9.500h.01M18 9.500h.01M6 12.500h.01M18 12.500h.01M8.5 15.300h7"/></svg>';
const SHOWN = 9000;

function mount(parent, o) {
  if (!document.getElementById('helm-css')) { const s = document.createElement('style'); s.id = 'helm-css'; s.textContent = CSS; document.head.append(s); }
  const box = document.createElement('div'); box.className = 'helm';
  box.innerHTML = `<div class="keys glass away" role="note"></div><button type="button" class="go up glass" hidden>${UP}<span></span></button><button type="button" class="go out glass" hidden>${ORBIT}<span></span></button><button type="button" class="ask glass" hidden>${ASK}</button>`; parent.append(box);
  const [keys, up, out, ask] = box.children; let state = '', until = 0, pinned = false, seen = new Set();
  const name = (e, s) => { if (e.lastChild.textContent !== s) e.lastChild.textContent = s; };
  function words() { name(up, T('К поверхности')); name(out, T('На орбиту')); ask.setAttribute('aria-label', T('Клавиши управления')); ask.title = T('Клавиши управления'); state = ''; }
  function look() {
    const v = o.view(); let m = null, own = false; try { m = v && v.mode; own = !!(v && v.captured); } catch (_) {}        // between two worlds a view has no state yet
    const list = LISTS[m], now = m + (own ? '+' : '');
    if (now !== state) {
      const kind = state.replace('+', '') !== m; state = now; if (list) keys.innerHTML = list(own).map(([p, s]) => `<span class="key">${PIC[p]}<span>${T(s)}</span></span>`).join('');
      // A hint once for the way of steering, again when the mouse is caught: how to get it back must be seen.
      if (list && (!seen.has(now) || (kind && m === 'swim'))) { seen.add(now); until = performance.now() + SHOWN; } else if (kind) until = 0;
    }
    keys.classList.toggle('away', !list || !(pinned || performance.now() < until)); up.hidden = m !== 'swim'; out.hidden = o.orbit === false || !(m === 'fly' || m === 'walk' || m === 'low' || m === 'air'); ask.hidden = !list; ask.setAttribute('aria-pressed', pinned);
  }
  const back = e => { e.currentTarget.blur(); };
  up.addEventListener('click', e => { back(e); o.view().surface(); look(); }); out.addEventListener('click', e => { back(e); o.view().home(); look(); }); ask.addEventListener('click', e => { back(e); pinned = keys.classList.contains('away'); if (!pinned) until = 0; look(); });
  const beat = setInterval(() => { if (!document.hidden) look(); }, 150); words(); look();
  return { box, words, look, dispose() { clearInterval(beat); box.remove(); } };
}
window.GenesisHelm = { mount };
})();
