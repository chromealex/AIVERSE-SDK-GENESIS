// How large a thing is, seen at once: its outline from the side, out of the very model in the scene (examples/world/Outline.h), and beside it, at the same scale, a person of 1.75 m.
// What is smaller than a forearm stands beside a hand, what is smaller than a finger is wide beside a fingertip.
//
//   GenesisBeside.draw({outline, along, up, wide}, name)     // wide: say its width, not its length. Markup of one <figure>; '' where there is no outline. along, up: metres of its picture
//   GenesisBeside.plan(along, up)                      // {with: 'person' | 'hand' | 'finger', ...}: what stands where, in the units of the drawing
(() => {
'use strict';
const T = window.T, SIDE = 96, W = 320, H = 150, GROUND = 128, TOP = 12, GAP = 22;
// Outlines a metre high, the foot at 0, y down, drawn for this: somebody who stands; an open hand; the end of a finger. [path, width, metres high in life].
const MATES = {
  person: ['M0-1c.041 0 .064.028.064.066 0 .03-.012.056-.031.07v.022c.01.012.045.02.075.034.028.014.035.04.04.085l.022.19c.003.03-.03.045-.044.012l-.03-.15-.012.14.02.17-.012.33c0 .012.028.018.028.031H.022L.01-.42h-.02l-.012.42h-.098c0-.013.028-.019.028-.031l-.012-.33.02-.17-.012-.14-.03.15c-.014.033-.047.018-.044-.012l.022-.19c.005-.045.012-.071.04-.085.03-.014.065-.022.075-.034v-.022c-.019-.014-.031-.04-.031-.07 0-.038.023-.066.064-.066z', .3, 1.75, 'человек, 1,75 м'],
  hand: ['M-.17 0C-.18-.12-.24-.2-.25-.31L-.37-.5c-.03-.06.05-.1.1-.05l.1.12.01-.37c0-.07.09-.07.1 0l.02.27.02-.4c0-.08.1-.08.1 0l.01.4.05-.34c.01-.07.1-.06.1.01l-.02.38.07-.22c.02-.06.1-.04.09.03L.34-.35C.33-.2.2-.12.19 0z', .75, .19, 'ладонь, 19 см'],
  finger: ['M-.33 0v-.62C-.33-.88-.18-1 0-1s.33.12.33.38V0z', .66, .025, 'кончик пальца, 1,6 см'],
};
const plan = (along, up) => {
  const size = Math.max(along, up), who = size > .45 ? 'person' : size > .03 ? 'hand' : 'finger', [, wide, high] = MATES[who], mw = wide * high, room = W - 20;
  const k = Math.min((GROUND - TOP) / Math.max(up, high), (room - GAP) / (along + mw)), all = along * k + GAP + mw * k, x = (W - all) / 2;
  return { with: who, k, thing: { x, y: GROUND - up * k, w: along * k, h: up * k }, mate: { x: x + along * k + GAP + mw * k / 2, h: high * k, w: mw * k } };
};
// The picture of cells as one path: every run of a row, joined with the same run of the rows below. A path stays sharp at any size and takes no picture file.
const path = hex => {
  const on = (r, c) => { const v = parseInt(hex[(r * SIDE + c) >> 2], 16); return v >> (3 - (c & 3)) & 1; }, open = new Map(), out = [];
  for (let r = 0; r <= SIDE; r++) { const now = new Set(); if (r < SIDE) for (let c = 0; c < SIDE; c++) if (on(r, c)) { const a = c; while (c < SIDE && on(r, c)) c++; const key = a + ',' + c; now.add(key); if (!open.has(key)) open.set(key, r); } for (const [key, from] of open) if (!now.has(key)) { const [a, b] = key.split(',').map(Number); out.push(`M${a} ${from}H${b}V${r}H${a}z`); open.delete(key); } }
  return out.join('');
};
const length = m => m < .01 ? T('{x} мм', { x: T.num(m * 1000, 1) }) : m < 1 ? T('{x} см', { x: T.num(m * 100, m < .1 ? 1 : 0) }) : T('{x} м', { x: T.num(m, m < 100 ? 1 : 0) });
const esc = s => String(s).replace(/[&<>"]/g, c => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;' }[c]));
window.GenesisBeside = {
  plan, path, MATES,
  draw(side, name) {
    if (!side || !side.outline || side.outline.length * 4 !== SIDE * SIDE || !(side.along > 0) || !(side.up > 0)) return '';
    const p = plan(side.along, side.up), [d, , , word] = MATES[p.with], t = p.thing, m = p.mate, f = x => x.toFixed(2), speck = m.h < 7;
    const word_ = T(word), said = T(side.wide ? '{a}: ширина {b}, высота {c}. Рядом для сравнения {d}.' : '{a}: длина {b}, высота {c}. Рядом для сравнения {d}.', { a: name || '', b: length(side.along), c: length(side.up), d: word_ });
    return `<figure class="beside" role="img" aria-label="${esc(said)}"><svg viewBox="0 0 ${W} ${H - 4}" aria-hidden="true"><path class="beside-ground" d="M6 ${GROUND + .5}H${W - 6}"/>`
      + `<g class="beside-thing" transform="translate(${f(t.x)} ${f(t.y)}) scale(${(t.w / SIDE).toFixed(5)} ${(t.h / SIDE).toFixed(5)})"><path d="${path(side.outline)}"/></g><path class="beside-mate" transform="translate(${f(m.x)} ${GROUND}) scale(${(m.h).toFixed(4)})" d="${d}"/>`
      + (speck ? `<path class="beside-point" d="M${f(m.x)} ${f(GROUND - m.h - 22)}V${f(GROUND - m.h - 5)}m-4-5 4 5 4-5"/>` : '') + `</svg><figcaption><span>${esc(T(side.wide ? 'ширина {a}, высота {b}' : 'длина {a}, высота {b}', { a: length(side.along), b: length(side.up) }))}</span><span>${esc(word_)}</span></figcaption></figure>`;
  },
};
})();
