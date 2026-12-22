/* GENESIS orbit, layer "sites": where a craft stands the ground is passable.
 *
 * Maps stop at kilometres, finer ground is grown from noise, and noise does not know that landing sites are chosen flat
 * and that a rover does not stop in a ravine. Round every craft the waves of two metres to 200 m sink to a seventh; pebbles and ripples,
 * the hills and the relief of the maps stay. The table is written by tools/craft/build.py --index from examples/craft.
 */
(() => {
"use strict";
const MOST = 8, NEAR = 25, FAR = 190, RAD = Math.PI / 180;
const PLACES = /*places*/{"Mars": [[-45, 47], [-45.045, 202.019], [-23.9, 340.58], [22.272, 312.054], [47.668, 134.281], [19.13, 326.78], [-76, 165], [-75.3, 163.9], [-75.4, 164.3], [11.52879, 90.43139], [-14.60374, 175.52409], [-14.5692, 175.4729], [-2.32895, 354.65005], [-1.9462, 354.4734], [-1.95311, 354.48527], [68.2188, 234.2508], [68.21374, 234.2508], [-4.82915, 137.38969], [-4.58171, 137.43538], [-2.07, 353.79], [4.502, 135.623], [4.508, 135.635], [4.49413, 135.62778], [18.43556, 77.23274], [18.4516, 77.43231], [18.49727, 77.32253], [25.066, 109.925], [25.06013, 109.92426], [25.03803, 109.93223]]}/*end*/;
const dirOf = ([lat, lon]) => { const a = lat * RAD, o = lon * RAD; return [Math.cos(a) * Math.cos(o), Math.sin(a), -Math.cos(a) * Math.sin(o)]; };
(window.GenesisLayers = window.GenesisLayers || {}).sites = {
  order: 90,
  glsl: {
    "height.head": `uniform vec3 uSitesAt[${MOST}]; uniform int uSitesN; float sitesCalm=-1.;
float sites(vec3 P){ float c=0.; for(int i=0;i<uSitesN;i++) c=max(c,smoothstep(${FAR}.,${NEAR}.,length(P+uSitesAt[i]))); return c; }`,
    "height.octave": `      if(uSitesN>0){ if(sitesCalm<0.) sitesCalm=sites(P); float c=1.-.86*sitesCalm*smoothstep(420.,110.,lam)*smoothstep(.5,2.5,lam); add*=c; rockM*=c; }`
  },
  show(view, globe) { this.dirs = (PLACES[globe.name] || []).map(dirOf); },
  // Which stones of a tile (place in it 0..1, radius in metres) a craft would stand on; null where no craft is.
  bare(t, R) {
    const near = (this.dirs || []).filter(d => Math.hypot(d[0] - t.c[0], d[1] - t.c[1], d[2] - t.c[2]) * R < t.rad + 30); if (!near.length) return null;
    return (x, y, r) => { if (r < .05) return false; const q = [0, 1, 2].map(i => t.q0[i] + (t.U[i] * x + t.V[i] * y) * t.span), l = Math.hypot(...q); return near.some(d => Math.hypot(d[0] - q[0] / l, d[1] - q[1] / l, d[2] - q[2] / l) * R < 3 + r * 1.1); };
  },
  bind(view, stage, tile) { // places near the tile, from its corner in metres: a direction alone has no digits for centimetres
    if (stage !== "height") return; const u = view.cur.u; if (!u.uSitesN) return; const n = tile.n0, R = view.R, reach = tile.span * R * 1.8 + FAR, out = [];
    for (const d of this.dirs || []) { const q = [0, 1, 2].map(i => (n[i] - d[i]) * R), l = Math.hypot(...q); if (l < reach) out.push([l, q]); }
    out.sort((a, b) => a[0] - b[0]); const near = out.slice(0, MOST); view.gl.uniform1i(u.uSitesN, near.length); if (near.length) view.gl.uniform3fv(u.uSitesAt, new Float32Array(near.flatMap(q => q[1])));
  }
};
})();
