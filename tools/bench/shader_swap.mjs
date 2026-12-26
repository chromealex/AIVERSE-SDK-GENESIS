// The price of a piece of a shader without a build: the text of the shaders lies in engine.wasm as it was written, so it can be changed there.
//   node tools/bench/shader_swap.mjs SITE OUT 'FROM=>TO' ['FROM=>TO' ...]
// SITE: a checkout of gh-pages or what examples/world/build.sh made. OUT/world gets engine.wasm alone, all the rest world_release.mjs takes from the other side:
//   node tools/bench/world_release.mjs SITE OUT/world out.json --card
// FROM must stand there; every place of it is changed. TO may not be longer, it is filled up with blanks.
import fs from 'node:fs'; import path from 'node:path';
const [site, out, ...swaps] = process.argv.slice(2); if (!out || !swaps.length) { console.log('node tools/bench/shader_swap.mjs SITE OUT "FROM=>TO" ...'); process.exit(2); }
const from = [path.join(site, 'world', 'engine.wasm'), path.join(site, 'engine.wasm')].find(f => fs.existsSync(f)); if (!from) { console.log('no engine.wasm in ' + site); process.exit(2); }
const code = fs.readFileSync(from);
for (const swap of swaps) {
  const cut = swap.indexOf('=>'), a = Buffer.from(swap.slice(0, cut)), b = Buffer.from(swap.slice(cut + 2)); let n = 0;
  if (cut < 1 || b.length > a.length) { console.log(`not longer than what it stands for, please: ${swap}`); process.exit(2); }
  for (let i = 0; (i = code.indexOf(a, i)) >= 0; i += a.length) { code.fill(' ', i, i + a.length); b.copy(code, i); n++; }
  if (!n) { console.log(`not in the shaders: ${a}`); process.exit(2); } console.log(`${n} x ${a} => ${b}`);
}
fs.mkdirSync(path.join(out, 'world'), { recursive: true }); fs.writeFileSync(path.join(out, 'world', 'engine.wasm'), code);
