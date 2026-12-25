/* GENESIS orbit, layer "sites": where a craft stands the ground is passable.
 *
 * Maps stop at kilometres, finer ground is grown from noise, and noise does not know that landing sites are chosen flat
 * and that a rover does not stop in a ravine. Round every craft the waves of two metres to 200 m sink to a seventh; pebbles and ripples,
 * the hills and the relief of the maps stay. The table is written by tools/craft/build.py --index from examples/craft.
 */
(() => {
"use strict";
const MOST = 8, NEAR = 25, FAR = 190, RAD = Math.PI / 180;
const PLACES = /*places*/{"Mars": [[-45, 47], [-45.045, 202.019], [-23.9, 340.58], [22.272, 312.054], [47.668, 134.281], [19.13, 326.78], [-76, 165], [-75.3, 163.9], [-75.4, 164.3], [11.52879, 90.43139], [-14.60374, 175.52409], [-14.5692, 175.4729], [-2.32895, 354.65005], [-1.9462, 354.4734], [-1.95311, 354.48527], [68.2188, 234.2508], [68.21374, 234.2508], [-4.82915, 137.38969], [-4.58171, 137.43538], [-2.07, 353.79], [4.502, 135.623], [4.508, 135.635], [4.49413, 135.62778], [18.43556, 77.23274], [18.4516, 77.43231], [18.49727, 77.32253], [25.066, 109.925], [25.06013, 109.92426], [25.03803, 109.93223]], "Moon": [[0.67416, 23.47314], [0.67345, 23.47307], [-3.64417, -17.47865], [26.1334, 3.6285], [38.31517, -35.00798], [25.83232, 30.92215], [-3.0128, -23.4219], [-3.0098, -23.4248], [-3.64589, -17.47194], [-3.64419, -17.47768], [26.13239, 3.6333], [26.13406, 3.62991], [26.13174, 3.63803], [-8.9734, 15.5011], [-8.9759, 15.4986], [-8.9729, 15.5037], [20.1911, 30.7723], [20.1923, 30.7655], [20.1896, 30.7769], [20.192, 30.7768], [-2.4745, -43.3398], [-3.0162, -23.418], [1.4551, 23.1942], [0.4743, -1.4275], [-40.9811, -11.5127], [-0.5137, 56.3638], [38.23764, -35.00163], [3.7863, 56.6242], [25.9994, 30.4076], [12.6667, 62.1511], [12.7142, 62.2129], [44.1214, -19.5117], [44.1208, -19.5122], [9.3864, 21.4806], [-10.634, -20.677], [2.6377, 24.788], [-12.8281, -2.3884], [-2.555, -27.8875], [-8.181, -26.0305], [-1.2897, -11.8245], [1.9213, -24.6231], [-4.1681, -12.3307], [75.6088, -26.594], [75.6508, -26.8341], [11.8493, -93.2493], [-3.9195, -21.1721], [-3.0086, -23.4184], [1.4464, 23.1982], [0.4862, -1.4187], [-45.4562, 177.5886], [43.0576, -51.9161], [32.5953, 19.3495], [16.6956, 159.517], [-70.8811, 22.7834], [5.2269, -125.5152], [47.58, 44.0938], [-69.374, 32.3187], [-57.8651, 61.3588], [-13.316, 25.251], [-80.1276, 1.4367], [-41.6383, -153.9857], [-84.678, -48.6937], [18.5622, 61.8102], [-84.7906, 29.19567], [60.4445, -4.588], [19.473, -93.286], [30, 0], [-15.5, -130.7], [-1.35, -25.48], [9, -49], [9.1, -63.3], [7.02907, -64.32867], [5.5, -12], [6.35, 160.71], [18.87, -62.05], [14.3, -92.7], [3, 119.1], [-2.79, -83.04], [17, 60], [-3.42, -19.637], [26.36, 0.25], [3.76, 56.66], [10.16, 111.9], [19.97, 30.49], [-34, 55.3], [-87.7, 42], [-34.262, -46.193], [-89, -30], [28.213, -159.033], [-1.66, 52.27], [-65.5, 80.4], [-84.719, -49.61], [-45.45186, 177.57159], [-69.37365, 32.31529], [0.5, -1.5], [-30, 0]]}/*end*/;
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
