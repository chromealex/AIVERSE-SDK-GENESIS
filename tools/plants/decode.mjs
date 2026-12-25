// Opens a GLB with meshopt and quantized vertices (what the Terra vegetation of AIVERSE is exported to) for pack.py.
//
//   NODE_PATH=node_modules node decode.mjs trees.glb OUT       # needs the npm package meshoptimizer
//
// OUT gets every picture under its own name and meshes.json + meshes.f32: per mesh and material the triangles and
// place, normal, uv, _OPEN and _SWAY of every vertex, in metres.
import fs from "node:fs"; import path from "node:path"; import { createRequire } from "node:module";
const { MeshoptDecoder } = createRequire(path.join(process.cwd(), "x.js"))("meshoptimizer"); await MeshoptDecoder.ready;
const [file, out] = process.argv.slice(2), b = fs.readFileSync(file), n = b.readUInt32LE(12), j = JSON.parse(b.subarray(20, 20 + n)), bin = b.subarray(28 + n); fs.mkdirSync(out, { recursive: true });
const pack = v => v.extensions && v.extensions.EXT_meshopt_compression;
const views = j.bufferViews.map(v => { const e = pack(v); if (!e) return bin.subarray(v.byteOffset || 0, (v.byteOffset || 0) + v.byteLength);
  const o = new Uint8Array(e.count * e.byteStride); MeshoptDecoder.decodeGltfBuffer(o, e.count, e.byteStride, bin.subarray(e.byteOffset || 0, (e.byteOffset || 0) + e.byteLength), e.mode, e.filter); return o; });
for (const i of j.images) fs.writeFileSync(path.join(out, path.basename(i.name) + ".webp"), views[i.bufferView]);
const KIND = { 5120: ["getInt8", 1, 127], 5121: ["getUint8", 1, 255], 5122: ["getInt16", 2, 32767], 5123: ["getUint16", 2, 65535], 5125: ["getUint32", 4, 1], 5126: ["getFloat32", 4, 1] };
const read = i => { const a = j.accessors[i], v = j.bufferViews[a.bufferView], c = { SCALAR: 1, VEC2: 2, VEC3: 3, VEC4: 4 }[a.type], [get, size, top] = KIND[a.componentType], stride = v.byteStride || pack(v) && pack(v).byteStride || c * size, u = views[a.bufferView], d = new DataView(u.buffer, u.byteOffset), o = new Float32Array(a.count * c);
  for (let k = 0; k < a.count; k++) for (let q = 0; q < c; q++) { const x = d[get]((a.byteOffset || 0) + k * stride + q * size, true); o[k * c + q] = a.normalized ? x / top : x; } return o; };
const list = [], data = []; let at = 0; const put = a => { data.push(Buffer.from(a.buffer, a.byteOffset, a.byteLength)); const o = [at, a.length]; at += a.length; return o; };
for (const node of j.nodes) if (node.mesh !== undefined) { const s = node.scale || [1, 1, 1], t = node.translation || [0, 0, 0];
  for (const p of j.meshes[node.mesh].primitives) { const A = p.attributes; list.push({ name: node.name, material: j.materials[p.material].name, index: put(read(p.indices)), place: put(read(A.POSITION).map((x, i) => x * s[i % 3] + t[i % 3])), normal: put(read(A.NORMAL)), uv: put(read(A.TEXCOORD_0)), open: put(read(A._OPEN)), sway: put(read(A._SWAY)) }); } }
fs.writeFileSync(path.join(out, "meshes.json"), JSON.stringify(list)); fs.writeFileSync(path.join(out, "meshes.f32"), Buffer.concat(data)); console.log(list.length, "meshes", j.images.length, "pictures");
