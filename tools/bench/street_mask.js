// Is the map of places that streets cover whole (Cities::hide) drawn, and how much does it say? Put into the page before its own scripts
// (world_webkit.swift takes it as its probe); after a minute in a street read window.__mask: draws, size, share of points told hidden,
// and `cover`: how the streets' own opacity A spreads there, in tenths, with the last box for A over .998.
(() => {
  const G = WebGL2RenderingContext.prototype, text = new WeakMap(), of = new WeakMap(), m = window.__mask = { whole: 0, share: null, cover: null, size: null, near: 0, bound: {} }; let cur = '';
  const wrap = (k, f) => { const old = G[k]; G[k] = f(old); };
  wrap('shaderSource', f => function (s, t) { if (t.includes('#define WHOLE')) t = t.replace('o=vec4(step(.998,A),0.,0.,1.);', 'o=vec4(step(.998,A),A,0.,1.);'); text.set(s, t); return f.call(this, s, t); });
  wrap('attachShader', f => function (p, s) { const t = text.get(s) || ''; if (!t.includes('gl_Position')) of.set(p, t); return f.call(this, p, s); });
  wrap('useProgram', f => function (p) { cur = of.get(p) || ''; return f.call(this, p); });
  for (const k of ['drawElements', 'drawElementsInstanced', 'drawArrays', 'drawArraysInstanced']) wrap(k, f => function (...a) {
    const r = f.apply(this, a);
    if (cur.includes('#define WHOLE') && m.whole++ % 60 === 0) {
      const v = this.getParameter(this.VIEWPORT), b = new Uint8Array(v[2] * v[3] * 4), box = new Array(11).fill(0); this.readPixels(v[0], v[1], v[2], v[3], this.RGBA, this.UNSIGNED_BYTE, b); let n = 0;
      for (let i = 0; i < b.length; i += 4) { if (b[i] > 252) n++; box[b[i + 1] >= 254 ? 10 : Math.floor(b[i + 1] / 25.6)]++; }
      m.size = [v[2], v[3]]; m.share = n * 4 / b.length; m.cover = box.map(x => +(x * 4 / b.length).toFixed(3));
    } else if (cur.includes('macroGround(') && cur.includes('half_') && m.near++ % 400 === 0) {
      const at = this.getParameter(this.ACTIVE_TEXTURE); this.activeTexture(this.TEXTURE0 + 11); const t = this.getParameter(this.TEXTURE_BINDING_2D); this.activeTexture(at); if (t) t.__no ||= ++m.bound.last || (m.bound.last = 1); m.bound[t ? t.__no : 0] = (m.bound[t ? t.__no : 0] || 0) + 1;
    }
    return r;
  });
})();
