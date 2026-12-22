// Spacecraft models of NASA 3D Resources (free of copyright) made ready for the site: true size, +Y up, few draws, WebP maps.
//
//   git clone --depth 1 https://github.com/nasa/nasa-3d-resources NASA        (folder "3D Models" is enough)
//   npm install @gltf-transform/core @gltf-transform/extensions @gltf-transform/functions draco3dgltf meshoptimizer sharp
//   node tools/craft/nasa.mjs NASA [model ...]        writes examples/craft/models/<model>.glb
//
// Foil, cells, paint and bare metal get the finishes of tools/reproduce/lunar/hardware/kit.py (docs/craft.md);
// parts with a drawn map keep it. GPU-TWIN: exempt, offline asset authoring only.
import {NodeIO, getBounds} from '@gltf-transform/core';
import {ALL_EXTENSIONS} from '@gltf-transform/extensions';
import {dedup, dequantize, flatten, join, prune, quantize, simplify, textureCompress, transformPrimitive, weld} from '@gltf-transform/functions';
import {MeshoptSimplifier} from 'meshoptimizer';
import draco3d from 'draco3dgltf';
import sharp from 'sharp';
import {execFileSync} from 'node:child_process';
import {fileURLToPath} from 'node:url';
import path from 'node:path';

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '../..'), OUT = path.join(ROOT, 'examples/craft/models');
// The finishes come from kit.py itself, so the two never disagree.
const KIT = JSON.parse(execFileSync('python3', ['-c', `import ast,json,re,sys
t=open(sys.argv[1]).read();n=[x.strip() for x in re.search(r'^(.*) = range\\(8\\)',t,re.M).group(1).split(',')]
b=re.search(r'^MATERIALS = \\{(.*?)^\\}',t,re.M|re.S).group(1)
for i,k in enumerate(n): b=re.sub(r'\\('+k+',', '(%d,'%i, b)
print(json.dumps(ast.literal_eval('{'+b+'}')))`, path.join(ROOT, 'tools/reproduce/lunar/hardware/kit.py')]));

// Name of a NASA material -> finish. The first match wins; null keeps the drawn map or the plain colour.
const COMMON = [[/^foil_gold|gold_?foil|goldfoil|foil_gold_2/i, 'gold'], [/^foil_silver|^foil_antenna/i, 'silverfoil'], [/shiny_panel|SolarFaces|SolarPanelFaces/i, 'cells'], [/black_krinkle|krinkle_black/i, 'blackfoil'], [/^aluminum/i, 'alloy']];
const X = [1, 0, 0], turn = (axis, deg) => { const a = deg * Math.PI / 180, c = Math.cos(a), s = Math.sin(a), [x, y, z] = axis; return [c + x * x * (1 - c), y * x * (1 - c) + z * s, z * x * (1 - c) - y * s, 0, x * y * (1 - c) - z * s, c + y * y * (1 - c), z * y * (1 - c) + x * s, 0, x * z * (1 - c) + y * s, y * z * (1 - c) - x * s, c + z * z * (1 - c), 0, 0, 0, 0, 1]; };
const M = {
  messenger: {file: 'MErcury Surface, Space ENvironment, GEochemistry, and Ranging (MESSENGER)/MErcury Surface, Space ENvironment, GEochemistry, and Ranging (MESSENGER).glb', rules: [[/Mess_slv/, 'alloy']]},
  cassini: {file: 'Cassini-Huygens (A)/Cassini-Huygens (A) (without Hyugens).glb', rules: [[/tex_01/, 'grey'], [/plastic_dark/, 'darkgrey'], [/plastic_white/, 'white']]},
  galileo: {file: 'Galileo/Galileo.glb', scale: .0585, nodes: [[/F42/, 'copper'], [/F43|F45/, 'white'], [/F46|F19|F2[0-2]|F33|F34|Fac/, 'blackfoil'], [/F50/, 'cream'], [/F51|F52/, 'grey'], [/Fa[579]|Fa8|F1[1345]/, 'darkgrey'], [/Fa4|F36|Fa1/, 'grey'], [/F28|F29/, 'steel']], rules: [[/gold/, 'gold'], [/./, 'darkgrey']]},
  voyager: {file: 'Voyager Probe (B)/Voyager Probe (B).glb'},
  pioneer: {file: 'Pioneer 10/Pioneer 10.glb', rules: [[/silver_0/, 'alloy'], [/norm_trans/, 'glass']]},
  ulysses: {file: 'Ulysses/Ulysses.glb', wires: 8},
  dawn: {file: 'Dawn/Dawn.glb'},
  near_shoemaker: {file: 'NEAR Shoemaker/NEAR Shoemaker.glb', ground: true},
  osiris_rex: {file: 'Origins, Spectral Interpretation, Resource Identification, and Security - Regolith Explorer (OSIRIS-REx)/OSIRIS-REx.glb', scale: 6.17 / 34.66, simplify: .25, crease: 35,
    rules: [[/SolarBack/, 'darkgrey'], [/mainbody\./, 'silverfoil'], [/Black/, 'black'], [/Bronze|dishbronze|SRC-Bottom|Tpp/, 'amber'], [/White/, 'white'], [/velcro/, 'webbing'], [/Silver-Puck/, 'alloy'], [/Silver|puck|Bottome/, 'alloy'], [/Grey/, 'grey'], [/./, 'grey']]},
  rosetta: {file: 'Rosetta/Rosetta.glb', rules: [[/dish_AO/, 'white'], [/^tex_01$/, 'grey'], [/^parts_AO/, 'grey']]},
  deep_impact: {file: 'Deep Impact (EPOXI)/EPOXI (without impactor).glb', rules: [[/tex_02/, 'white']]},
  deep_impact_impactor: {file: 'Deep Impact (EPOXI)/Deep Impact.glb', ground: true, rules: [[/aluminum/, 'copper']]},
  deep_space_1: {file: 'Deep Space 1/Deep Space 1.glb'},
  stardust: {file: 'Stardust/Stardust.glb', rules: [[/tex_01\.001/, 'grey']]},
  parker: {file: 'Parker Solar Probe/Parker Solar Probe.glb', rules: [[/base metal/, 'titanium'], [/black matte/, 'black']]},
  stereo_a: {file: 'Solar TErrestrial RElations Observatory (STEREO)/Solar TErrestrial RElations Observatory (STEREO).glb', scale: .00206, rules: [[/gold/, 'gold'], [/bronze/, 'amber'], [/black|Dots/, 'black'], [/dkgrey|Edge/, 'darkgrey'], [/MainBody/, 'silverfoil'], [/silver/, 'alloy'], [/white|MainTube|Ins1|Dish/, 'white'], [/./, 'grey']]},
  soho: {file: 'Solar and Heliospheric Observatory/Solar and Heliospheric Observatory.glb', scale: 9.5 / 43.26, crease: 35, rules: [[/SolarBack|darkGrey|saBlack/, 'darkgrey'], [/SOHO-Main-|gold/, 'gold'], [/SOHO-/, 'blackfoil'], [/brown/, 'amber'], [/darkblue/, 'cells'], [/black/, 'black'], [/white/, 'white'], [/./, 'grey']]},
  ace: {file: 'Advanced Composition Explorer/Advanced Composition Explorer.glb', scale: 8.3 / 1345.3},
  wind: {file: 'Wind/Wind.glb', wires: 8, scale: .8},
  dscovr: {file: 'Deep Space Climate Observatory (DSCOVR) (Triana)/Deep Space Climate Observatory (DSCOVR) (Triana).glb', scale: .0254},
  juno: {file: 'Juno (A)/Juno (A).glb'},
  kepler: {file: 'Kepler (A)/Kepler (A).glb'},
  spitzer: {file: 'Spitzer Space Telescope/Spitzer Space Telescope.glb', crease: 35, rules: [[/./, 'grey']]},
};

const io = new NodeIO().registerExtensions(ALL_EXTENSIONS).registerDependencies({'draco3d.decoder': await draco3d.createDecoderModule()});
await MeshoptSimplifier.ready;

// Area-weighted normals split at edges sharper than the crease, for models whose own normals are broken or flat.
function smooth(doc, p, limit) {
  const pos = p.getAttribute('POSITION'), index = p.getIndices().getArray(), n = index.length, at = pos.getArray(), out = new Float32Array(n * 3), nor = new Float32Array(n * 3), face = new Float32Array(n), around = Array.from({length: pos.getCount()}, () => []);
  for (let f = 0; f < n; f += 3) { const [a, b, c] = [0, 1, 2].map(k => [...at.subarray(index[f + k] * 3, index[f + k] * 3 + 3)]), u = b.map((x, i) => x - a[i]), v = c.map((x, i) => x - a[i]); face.set([u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]], f); for (let k = 0; k < 3; k++) around[index[f + k]].push(f); }
  const len = f => Math.hypot(face[f], face[f + 1], face[f + 2]) || 1e-12;
  for (let f = 0; f < n; f += 3) for (let k = 0; k < 3; k++) { const s = [0, 0, 0], l = len(f); for (const g of around[index[f + k]]) if ((face[f] * face[g] + face[f + 1] * face[g + 1] + face[f + 2] * face[g + 2]) / l / len(g) > limit) for (let i = 0; i < 3; i++) s[i] += face[g + i]; const q = Math.hypot(...s) || 1; for (let i = 0; i < 3; i++) { out[(f + k) * 3 + i] = at[index[f + k] * 3 + i]; nor[(f + k) * 3 + i] = s[i] / q; } }
  const buffer = doc.getRoot().listBuffers()[0], make = a => doc.createAccessor().setType('VEC3').setArray(a).setBuffer(buffer); p.setIndices(null).setAttribute('POSITION', make(out)).setAttribute('NORMAL', make(nor));
}

async function make(name, source) {
  const o = M[name], doc = await io.read(path.join(source, '3D Models', o.file)), root = doc.getRoot(), finish = {};
  for (const e of root.listExtensionsUsed()) if (/draco|specular/.test(e.extensionName)) e.dispose();
  for (const a of root.listAnimations()) a.dispose();
  const paint = k => { if (!KIT[k]) throw new Error('finish ' + k); if (!finish[k]) { const [f, t] = KIT[k], metal = [0, 1, 7].includes(f); finish[k] = doc.createMaterial(k).setBaseColorFactor([...t.map(x => x * ({3: .07, 4: .03, 5: .35, 6: .02}[f] || 1)), 1]).setMetallicFactor(+metal).setRoughnessFactor(metal ? .35 : .8).setExtras({finish: f, tint: [...t, 1]}); } return finish[k]; };
  for (const node of root.listNodes()) for (const p of node.getMesh()?.listPrimitives() || []) {
    const was = p.getMaterial()?.getName() || '', hit = (o.nodes || []).find(r => r[0].test(node.getName())) || [...(o.rules || []), ...COMMON].find(r => r[0].test(was)), textured = p.getMaterial()?.getBaseColorTexture();
    if (hit && !(hit[0].source === '.' && textured)) p.setMaterial(paint(hit[1])); else p.getMaterial()?.setExtras({}).setNormalTexture(null).setOcclusionTexture(null).setEmissiveTexture(null).setMetallicRoughnessTexture(null).setAlphaMode('OPAQUE');
    if (p.getMaterial()?.getExtras().finish !== undefined) for (const s of p.listSemantics()) if (/TEXCOORD|TANGENT|COLOR/.test(s)) p.setAttribute(s, null);
  }
  await doc.transform(dequantize(), dedup(), flatten(), join({keepNamed: false}), prune());
  const scene = root.getDefaultScene() || root.listScenes()[0], k = o.scale || 1, m = o.turn || turn(X, 0);
  for (const node of scene.listChildren()) {                                       // everything into metres on the model's own axes
    const w = node.getWorldMatrix(); for (const p of node.getMesh()?.listPrimitives() || []) { transformPrimitive(p, w); transformPrimitive(p, m); transformPrimitive(p, [k, 0, 0, 0, 0, k, 0, 0, 0, 0, k, 0, 0, 0, 0, 1]); }
    node.setTranslation([0, 0, 0]).setRotation([0, 0, 0, 1]).setScale([1, 1, 1]);
  }
  if (o.wires) for (const mesh of root.listMeshes()) for (const p of mesh.listPrimitives()) { const a = p.getAttribute('POSITION'), v = []; for (let i = 0; i < a.getCount(); i++) { a.getElement(i, v); if (v.some(x => Math.abs(x) > o.wires)) a.setElement(i, v.map(x => Math.max(-o.wires, Math.min(o.wires, x)))); } }
  if (o.ground) { const b = getBounds(scene); for (const mesh of root.listMeshes()) for (const p of mesh.listPrimitives()) transformPrimitive(p, [1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, -b.min[1], 0, 1]); }
  if (o.crease) for (const mesh of root.listMeshes()) for (const p of mesh.listPrimitives()) p.setAttribute('NORMAL', null);
  const steps = [weld()]; if (o.simplify) steps.push(simplify({simplifier: MeshoptSimplifier, ratio: o.simplify, error: .0008}));
  await doc.transform(...steps);
  if (o.crease) { for (const mesh of root.listMeshes()) for (const p of mesh.listPrimitives()) smooth(doc, p, Math.cos(o.crease * Math.PI / 180)); await doc.transform(weld()); }
  await doc.transform(textureCompress({encoder: sharp, targetFormat: 'webp', resize: [1024, 1024], quality: 84}), prune(), quantize({quantizePosition: 14, quantizeNormal: 8, quantizeTexcoord: 12}));
  const out = path.join(OUT, name + '.glb'); await io.write(out, doc); const b = getBounds(scene), tri = root.listMeshes().flatMap(x => x.listPrimitives()).reduce((s, p) => s + p.getIndices().getCount() / 3, 0);
  console.log(name.padEnd(22), String(tri).padStart(7), 'triangles', root.listMaterials().length, 'materials', b.max.map((x, i) => (x - b.min[i]).toFixed(2)).join(' x '), 'm');
}

const [source, ...names] = process.argv.slice(2); if (!source) { console.error('node tools/craft/nasa.mjs NASA_FOLDER [model ...]'); process.exit(1); }
for (const n of names.length ? names : Object.keys(M)) await make(n, source);
