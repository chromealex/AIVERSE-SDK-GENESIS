// What tools/bench/world_release.mjs says about made up numbers: when a release may go out and when it waits.
import assert from 'node:assert/strict'; import { judge, table } from '../tools/bench/world_release.mjs';
const place = (name, ratios, more = {}) => ({ name, now: { rounds: ratios.map(() => Array(12).fill(100)), work: 5, draws: 10, kTris: 20, load: 10, share: 1, memory: 1000 }, next: { rounds: ratios.map(r => Array(12).fill(100 * r)), work: 5, draws: 10, kTris: 20, load: 10, share: 1, memory: 1000, ...more } });
const run = (places, more = {}) => ({ now: 'a', next: 'b', card: false, size: '1x1', renderer: 'none', start: { now: 1, next: 1 }, places, ...more }), stops = (...a) => judge(run(...a)).stops.length;
const same = [1, 1.02, 1.1, 1.01, 1, 1], slow = [1.24, 1.26, 1.25, 1.27, 1.23, 1.25];
assert.equal(stops([place('a', same), place('b', same)]), 0);
assert.match(table(run([place('a', same)])), /Можно выпускать/);
assert.equal(stops([place('a', slow), ...Array(9).fill(0).map((_, i) => place('p' + i, same))]), 1);      // one place alone is enough
assert.match(table(run([place('лес', slow)])), /Выпуск остановить: лес: кадр дольше на 23 %/);
assert.equal(stops([place('a', [1, 1.6, 1.8, 1.5]), place('b', same)]), 0); assert.match(table(run([place('a', [1, 1.6, 1.8, 1.5])])), /Решать рано/);      // somebody else was busy in the other rounds
assert.equal(stops(Array(10).fill(0).map((_, i) => place('p' + i, same.map(x => x * 1.07)))), 1);      // a little everywhere
assert.equal(stops([place('a', same, { memory: 1200 })]), 1); assert.equal(stops([place('a', same, { memory: 1040 })]), 0);
const held = (a, b) => { const p = place('a', same, { given: b }); p.now.given = a; return p; }; assert.equal(stops([held(500, 700)]), 1); assert.equal(stops([held(500, 530)]), 0);
assert.equal(stops([place('a', same, { load: 14 })]), 1); assert.equal(stops([place('a', same, { load: 11 })]), 0);
assert.equal(stops([place('a', slow.map(x => x / 1.2)), place('b', same)], { card: true }), 0);
assert.equal(judge(run([{ ...place('a', same), now: { ...place('a', same).now, rounds: Array(3).fill(Array(12).fill(32)) }, next: { ...place('a', same).next, rounds: Array(3).fill(Array(12).fill(34.5)) } }, place('b', same), place('c', same)], { card: true })).stops.length, 1);      // 30 pictures a second are lost
assert.match(table(run([place('a', same), { name: 'b', error: 'lost' }])), /Решать рано/);  assert.doesNotMatch(table(run([{ name: 'b', error: 'lost' }])), /NaN|Infinity/);
assert.equal(stops([place('a', same, { memory: 1200 })], { card: true }), 0);      // with a card the memory depends on who was opened second
const cloud = differs => run([{ ...place('облака', slow), drifts: 7, differs }, place('b', same)]); assert.equal(judge(cloud(30)).stops.length, 0); assert.match(table(cloud(30)), /Решать рано/); assert.match(table(cloud(3)), /облака: кадр дольше/);      // one eye in a cloud, the other outside
const cycle = [1, 1, 1, 2, 2, 3, 1, 1, 1, 2, 2, 3], late = [...cycle.slice(4), ...cycle.slice(0, 4)], shadows = place('a', same); shadows.now.rounds = Array(4).fill(cycle); shadows.next.rounds = Array(4).fill(late);
assert.equal(judge(run([shadows])).rows[0].by, 0);      // the same shadows, another picture to begin with
console.log('ok');
