// Every slider of the page under a mouse: input[type=range] follows the pointer while the button is down, and lets go for certain.
//
// The browser's own drag ends only when it sees the button go up over the page. Safari may miss that, and the knob then runs after a mouse
// nobody holds. Here the drag is the page's: the pointer is captured, and any sign that the button is up ends it, also a move without a
// button, a lost capture, a menu, another window. Fingers and keys stay with the browser. Load it before the sliders are touched; nothing to call.
// The pages hear what they always heard: pointerdown, input, change, and pointerup or pointercancel on the input.
// data-edge: points from the side of the input to the first value, 8 unless given, as half of the browser's own knob.
(function () {
'use strict';
if (window.GenesisSlide) return;
let held = null;
function follow(e) {
  const i = held.input, r = i.getBoundingClientRect(), edge = +(i.dataset.edge ?? 8), min = +(i.min || 0), max = +(i.max || 100);
  const x = Math.min(1, Math.max(0, (e.clientX - r.left - edge) / (r.width - 2 * edge))), was = i.value;
  i.value = min + (getComputedStyle(i).direction === 'rtl' ? 1 - x : x) * (max - min);
  if (i.value !== was) i.dispatchEvent(new Event('input', { bubbles: true }));
}
// told: the input itself hears the end from the browser. Else it is told here, for the page may hold something until then.
function free(told) {
  if (!held) return; const { input, id, from } = held; held = null;
  try { if (input.hasPointerCapture(id)) input.releasePointerCapture(id); } catch (_) {}
  if (!told) input.dispatchEvent(new PointerEvent('pointercancel', { bubbles: true, pointerId: id, pointerType: 'mouse' }));
  if (input.value !== from) input.dispatchEvent(new Event('change', { bubbles: true }));
}
const on = (n, f) => addEventListener(n, f, true);
on('pointerdown', e => {
  if (held) free(false); const i = e.target;
  if (!(i instanceof HTMLInputElement) || i.type !== 'range' || i.disabled || e.button || e.ctrlKey || e.pointerType === 'touch') return;
  e.preventDefault(); held = { input: i, id: e.pointerId, from: i.value }; i.focus({ preventScroll: true });
  try { i.setPointerCapture(e.pointerId); } catch (_) {}
  setTimeout(() => { if (held && held.input === i) follow(e); });      // after the page's own pointerdown
});
on('mousedown', e => { if (held && e.target === held.input) e.preventDefault(); });      // the browser's drag must not begin beside this one
on('pointermove', e => { if (!held || e.pointerId !== held.id) return; if (!(e.buttons & 1)) free(false); else follow(e); });
on('pointerup', e => { if (held && e.pointerId === held.id) { if (e.target === held.input) follow(e); free(e.target === held.input); } });
on('pointercancel', e => { if (held && e.pointerId === held.id && e.isTrusted) free(e.target === held.input); });
on('lostpointercapture', e => { if (held && e.target === held.input) free(false); });
on('mouseup', () => free(false)); on('contextmenu', () => free(false)); on('blur', e => { if (e.target === window) free(false); });
document.addEventListener('visibilitychange', () => { if (document.hidden) free(false); });
window.GenesisSlide = { get held() { return held && held.input; } };
})();
