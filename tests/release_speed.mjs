// What tools/bench/world_release.mjs says about made up numbers: when a release may go out and when it waits.
import assert from 'node:assert/strict'; import { judge, table } from '../tools/bench/world_release.mjs';
const place = (name, ratios, more = {}) => ({ name, pairs: ratios.map(r => [100, 100 * r]), now: { work: 5, draws: 10, kTris: 20, load: 10, share: 1, memory: 1000 }, next: { work: 5, draws: 10, kTris: 20, load: 10, share: 1, memory: 1000, ...more } });
const run = (places, more = {}) => ({ now: 'a', next: 'b', card: false, size: '1x1', renderer: 'none', start: { now: 1, next: 1 }, places, ...more }), stops = (...a) => judge(run(...a)).stops.length;
const same = [1, 1.02, .98, 1.01, .99, 1], slow = [1.24, 1.26, 1.25, 1.27, 1.23, 1.25];
assert.equal(stops([place('a', same), place('b', same)]), 0);
assert.match(table(run([place('a', same)])), /Можно выпускать/);
assert.equal(stops([place('a', slow), ...Array(9).fill(0).map((_, i) => place('p' + i, same))]), 1);      // one place alone is enough
assert.match(table(run([place('лес', slow)])), /Выпуск остановить: лес: кадр дольше на 25 %/);
assert.equal(stops([place('a', [.7, 1.6, .8, 1.5, 1.12, 1.12]), place('b', same)]), 0);      // rounds that disagree prove nothing
assert.equal(stops(Array(10).fill(0).map((_, i) => place('p' + i, same.map(x => x * 1.07)))), 1);      // a little everywhere
assert.equal(stops([place('a', same, { memory: 1200 })]), 1); assert.equal(stops([place('a', same, { memory: 1040 })]), 0);
assert.equal(stops([place('a', same, { load: 14 })]), 1); assert.equal(stops([place('a', same, { load: 11 })]), 0);
assert.equal(stops([place('a', slow.map(x => x / 1.2)), place('b', same)], { card: true }), 0);
assert.equal(judge(run([{ ...place('a', [1.08, 1.08, 1.08]), pairs: Array(3).fill([32, 34.5]) }, place('b', same), place('c', same)], { card: true })).stops.length, 1);      // 30 pictures a second are lost
assert.match(table(run([place('a', same), { name: 'b', pairs: [], error: 'lost' }])), /Решать рано/);
console.log('ok');
