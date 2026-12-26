// A page in the engine of Safari on this Mac (webkit_host.swift), in the installed Chrome on the real card, or in the browser of Playwright: ask() runs a line of JavaScript there and gives its value, which must be plain data.
// `before` runs in front of the page's own scripts; for Safari it is written beside `out`.
import fs from 'node:fs'; import path from 'node:path'; import readline from 'node:readline'; import { spawn } from 'node:child_process'; import { createRequire } from 'node:module';
const here = path.dirname(new URL(import.meta.url).pathname);
export async function page(url, { safari, card, W, H, density = 1, out, before = '' }) {
  if (safari) {
    const none = out + '.before.js'; fs.writeFileSync(none, before);
    const host = spawn('swift', [here + '/webkit_host.swift', url, none, String(W), String(H)], { env: { SCALE: String(density), ...process.env }, stdio: ['pipe', 'pipe', 'inherit'] }), lines = readline.createInterface({ input: host.stdout }), queue = [], heard = []; let gone = null;
    lines.on('line', l => { let m; try { m = JSON.parse(l); } catch { return; } (queue.shift() || (x => heard.push(x)))(m); }); host.on('exit', c => { gone = c ?? -1; for (const q of queue.splice(0)) q({ crashed: true, error: 'the page is gone' }); });
    const next = () => heard.length ? Promise.resolve(heard.shift()) : gone !== null ? Promise.resolve({ crashed: true, error: 'the page is gone' }) : new Promise(ok => queue.push(ok)); await next();
    return { ask: async s => { host.stdin.write(s.replace(/\n/g, ' ') + '\n'); const m = await next(); if (m.crashed || m.error) throw new Error(m.error); return m.value; }, stop: () => host.kill() };
  }
  const { chromium } = createRequire(process.cwd() + '/')('playwright'), b = await chromium.launch(card ? { channel: 'chrome', headless: false } : {}), p = await b.newPage({ viewport: { width: W, height: H }, deviceScaleFactor: density }); p.on('pageerror', e => console.log('error: ' + e.message)); p.on('console', m => { if (/GL_INVALID|shader/i.test(m.text())) console.log(m.text().slice(0, 300)); }); if (before) await p.addInitScript(before); await p.goto(url);
  return { ask: s => p.evaluate(s), stop: () => b.close() };
}
