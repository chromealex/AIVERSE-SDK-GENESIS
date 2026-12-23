// The page keeps its size under fingers: a pinch belongs to the scene, a double tap to the buttons, nothing enlarges the page.
// Safari on a phone does not listen to user-scalable=no. It listens to touch-action, to a cancelled gesture of its own
// (gesturestart) and to a cancelled movement of two fingers; a field with letters under 16 pixels it enlarges by itself.
// Scrolling with one finger stays. A computer keeps its zoom, also by a trackpad. In the head: it has to be here before the first touch.
(() => {
'use strict';
if (!(navigator.maxTouchPoints > 0)) return;
const css = document.createElement('style');
css.textContent = 'html{touch-action:pan-x pan-y}@media(pointer:coarse){input:not([type=range],[type=checkbox],[type=radio],.forge-name),select,textarea{font-size:16px!important}}';
document.head.append(css);
const stop = e => { if (e.cancelable) e.preventDefault(); }, now = { passive: false, capture: true };
for (const n of ['gesturestart', 'gesturechange', 'gestureend']) document.addEventListener(n, stop, now);
document.addEventListener('touchmove', e => { if (e.touches.length > 1) stop(e); }, now);      // not touchstart: a second finger still presses buttons
// The wheels and the names lie over the picture, on a phone over half of it. Two fingers there turn no wheel: both are handed to the picture under them.
const OVER = '#dial,#name,.spots,.foot', fingers = new Map();
const lose = e => { if (e.isTrusted) fingers.delete(e.pointerId); };
for (const n of ['pointerup', 'pointercancel']) document.addEventListener(n, lose, true);
document.addEventListener('pointerdown', e => {
  if (!e.isTrusted || e.pointerType !== 'touch') return;
  const over = e.target.closest && e.target.closest(OVER); fingers.set(e.pointerId, { e, over, at: e.target });
  const canvas = document.querySelector('#sky #canvas'); if (fingers.size !== 2 || !canvas || !window.GenesisWorld || !GenesisWorld.view) return;
  const two = [...fingers.values()]; if (!two.some(f => f.over) || !two.every(f => f.over || canvas.contains(f.at))) return;
  for (const f of two) if (f.over) {
    if (f.e === e) e.stopPropagation(); else f.at.dispatchEvent(new PointerEvent('pointercancel', f.e));
    canvas.dispatchEvent(new PointerEvent('pointerdown', f.e));
  }
}, true);
})();
