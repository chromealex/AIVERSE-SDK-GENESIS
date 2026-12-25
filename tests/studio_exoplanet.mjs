// Headless check of the GENESIS exoplanet window (studio/panel/main.js) against the real
// Studio module, without Studio: Chromium (Playwright) renders the window with React 18,
// and the panel's studio.invoke('studio.op', ...) goes to studio_host, which loads the
// module exactly like Studio's native loader.
//
//   node tests/studio_panel.mjs <studio_host> <genesis_studio module> <node_modules with react@18, react-dom@18> [out dir]
//
// Checks: the window registers; TRAPPIST-1 e opens with its verdict and climate facts
// (each with its source); the ages strip, levers and atlas/spread sections fill from the
// background worker; moving the planet closer changes the climate; applying a lever and
// picking an age re-run the planet; Earth shows animals with a draft 3D mesh; "Populate
// map" and "Save for the live scene" write into the project. Screenshots go to the out dir.
import { spawn } from 'node:child_process';
import { createRequire } from 'node:module';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import readline from 'node:readline';
import { fileURLToPath } from 'node:url';

const [host, module, nodeModules, outDir = fs.mkdtempSync(path.join(os.tmpdir(), 'genesis-exo-'))] = process.argv.slice(2);
if (!host || !module || !nodeModules) { console.error('usage: studio_exoplanet.mjs <studio_host> <module> <node_modules> [out]'); process.exit(2); }
const require = createRequire(import.meta.url);
const { chromium } = require('playwright');
const here = path.dirname(fileURLToPath(import.meta.url));
const panel = path.join(here, '..', 'studio', 'panel');
const project = fs.mkdtempSync(path.join(os.tmpdir(), 'genesis-project-'));
fs.mkdirSync(outDir, { recursive: true });

// studio_host: one JSON line per call, answers in order.
const child = spawn(host, [module, project], { stdio: ['pipe', 'pipe', 'inherit'] });
const lines = readline.createInterface({ input: child.stdout });
const waiting = [];
lines.on('line', line => waiting.shift()(JSON.parse(line)));
let calls = 0;
const callHost = (op, params) => new Promise(resolve => { calls++; waiting.push(resolve); child.stdin.write(JSON.stringify({ op, params }) + '\n'); });

const fail = message => { throw new Error(message); };
const browser = await chromium.launch();
try {
  const page = await browser.newPage({ viewport: { width: 1280, height: 1100 } });
  const errors = [];
  page.on('pageerror', e => errors.push(String(e)));
  page.on('console', m => { if (m.type() === 'error') errors.push(m.text()); });
  // A stand-in for the Studio agent: it follows the panel's prompt with the real module
  // (describe, then save under the name the prompt gives).
  const agentPrompts = [];
  await page.exposeFunction('genesisHost', async (method, params) => {
    if (method === 'studio.agentStart') {
      agentPrompts.push(params.prompt);
      const name = /"name":"(agent-[a-z0-9]+)"/.exec(params.prompt)[1];
      const text = /«([^»]*)»/.exec(params.prompt)[1];
      setTimeout(async () => {
        const draft = await callHost('genesis_describe', { text });
        const request = { ...draft.result.request, seed: 7 };
        await callHost('genesis_catalog', { action: 'save', name, note: text, request });
      }, 500);
      return { running: true, lines: [], total: 0 };
    }
    if (method === 'studio.agentInfo') return { running: true, lines: [], total: 0 };
    if (method !== 'studio.op') throw new Error('panel used ' + method);
    // Live Studio refuses a plugin operation without the open project's path.
    if (params.expectedProject !== '/project') throw new Error('Extension project changed');
    const r = await callHost(params.op, params.params);
    if (!r.ok) throw new Error(r.error);
    return { op: params.op, result: r.result, changed: false };
  });
  await page.setContent('<!doctype html><html lang="ru"><body style="margin:0;background:#1b1d21;color-scheme:dark"><div id="root" style="height:100vh"></div></body></html>');
  await page.addStyleTag({ content: ':root{--aiverse-text:#e6e6e6;--aiverse-muted:#9aa0a6;--aiverse-accent:#6aa7ff;--aiverse-surface:#24272c;--aiverse-border:#3a3f46}' });
  await page.addStyleTag({ path: path.join(panel, 'main.css') });
  await page.addScriptTag({ path: path.join(nodeModules, 'react/umd/react.production.min.js') });
  await page.addScriptTag({ path: path.join(nodeModules, 'react-dom/umd/react-dom.production.min.js') });
  // As packaged: the Russian of the model's English (examples/atlas/words.js) in front of the module.
  await page.addScriptTag({ path: path.join(here, '..', 'examples', 'atlas', 'words.js') });
  const source = fs.readFileSync(path.join(panel, 'main.js'), 'utf8');
  await page.evaluate(async source => {
    const url = URL.createObjectURL(new Blob([source], { type: 'text/javascript' }));
    const mod = await import(url);
    const windows = {};
    const store = new Map();
    const studio = {
      apiVersion: 1, plugin: { id: 'genesis', version: 'test', title: 'GENESIS' }, React: window.React, ui: {},
      windows: { register: (id, render) => { windows[id] = render; return { dispose() {} }; } },
      invoke: (method, params) => window.genesisHost(method, params),
      locale: () => 'ru', nativeConnected: () => true,
      storage: { get: k => store.get(k) ?? null, set: (k, v) => store.set(k, v), remove: k => store.delete(k) },
      log: { info: console.log, warn: console.warn, error: console.error }, onStop() {},
    };
    mod.activate(studio);
    if (!windows.exoplanet) throw new Error('window exoplanet not registered');
    ReactDOM.createRoot(document.getElementById('root')).render(windows.exoplanet({ projectPath: '/project' }));
  }, source);

  const count = async sel => page.locator(sel).count();
  const text = async sel => page.locator(sel).first().innerText();
  // Catalogue planet: verdict and climate at once.
  await page.waitForSelector('.genesis-exo-name', { timeout: 15000 }).catch(e => { throw new Error(e.message + '\n' + errors.join('\n')); });
  if (!/TRAPPIST-1 e/.test(await text('.genesis-exo-name'))) fail('should open TRAPPIST-1 e');
  if (await count('select[data-key="planet"] option') < 16) fail('catalogue should list the measured planets');
  if (await count('.genesis-factbox') < 10) fail('climate facts missing');
  if (await count('.genesis-factbox .genesis-src[data-source="observed"]') < 1 && await count('.genesis-slider .genesis-src[data-source="observed"]') < 1) fail('observed values should be marked');
  const climate = () => page.evaluate(() => document.querySelector('.genesis-badge[data-climate]').dataset.climate);
  const before = await climate();
  // Background parts: the planet through its ages and the levers.
  await page.waitForSelector('.genesis-age', { timeout: 60000 });
  if (await count('.genesis-age') < 8) fail('ages strip should show the planet at many ages');
  await page.waitForSelector('[data-lever]', { timeout: 120000 });
  await page.waitForFunction(() => !document.querySelector('[data-job="pending"]'), null, { timeout: 120000 });
  await page.screenshot({ path: path.join(outDir, 'exoplanet-trappist-1e.png'), fullPage: true });
  // Move the planet: closer to the star (log slider).
  await page.locator('input[data-key="semiMajorAU"]').fill('100');
  await page.waitForFunction(b => document.querySelector('.genesis-badge[data-climate]').dataset.climate !== b, before, { timeout: 45000 });
  // Apply the first lever: the request takes its value.
  await page.waitForSelector('[data-lever] button', { timeout: 120000 });
  const leverKey = await page.locator('[data-lever]').first().getAttribute('data-lever');
  await page.locator('[data-lever] button').first().click();
  await page.waitForFunction(k => document.querySelector(`input[data-key="${k}"]`)?.closest('.genesis-slider').classList.contains('is-pinned'), leverKey, { timeout: 15000 });
  // Earth: animals, a 3D draft, the age strip picks an age.
  await page.locator('select[data-key="planet"]').selectOption('earth');
  await page.waitForFunction(() => /Земля|Earth/.test(document.querySelector('.genesis-exo-name')?.innerText || ''), null, { timeout: 15000 });
  await page.waitForSelector('.genesis-card[data-niche="grazer"]', { timeout: 15000 });
  if (await count('.genesis-card[data-niche]') !== 5) fail('Earth should show five animals');
  await page.waitForSelector('.genesis-cards .genesis-mesh-label[data-status="ready"]', { timeout: 120000 });
  await page.waitForSelector('.genesis-age[data-age="2"]', { timeout: 60000 });
  await page.locator('.genesis-age[data-age="2"]').click();
  await page.waitForFunction(() => document.querySelector('input[data-key="atAgeGyr"]').closest('.genesis-slider').classList.contains('is-pinned'), null, { timeout: 15000 });
  await page.waitForFunction(() => document.querySelector('.genesis-badge[data-stage]').dataset.stage !== 'animals', null, { timeout: 15000 });
  await page.locator('.genesis-slider', { has: page.locator('input[data-key="atAgeGyr"]') }).locator('.genesis-reset').click();
  await page.waitForSelector('.genesis-card[data-niche="grazer"]', { timeout: 15000 });
  await page.waitForSelector('.genesis-cards .genesis-mesh-label[data-status="ready"]', { timeout: 120000 });
  await page.waitForFunction(() => !document.querySelector('[data-job="pending"]'), null, { timeout: 180000 });
  await page.waitForTimeout(400);
  await page.screenshot({ path: path.join(outDir, 'exoplanet-earth.png'), fullPage: true });
  // Odds of life and minds (biosphere, minds): table, curves, ladder; odds on the atlas tree.
  await page.waitForSelector('[data-odds="ready"] tr[data-step="intelligence"]', { timeout: 240000 });
  if (await count('.genesis-odds-chart polyline[data-step]') !== 7) fail('odds chart should draw seven stages');
  await page.waitForSelector('[data-minds] .genesis-ladder li', { timeout: 60000 });
  if (await page.locator('[data-minds]').getAttribute('data-minds') !== 'spaceflight') fail('Earth minds should reach spaceflight');
  await page.locator('input[data-reading="gated"]').check();
  await page.waitForSelector('.genesis-atlas .genesis-odds-chip[data-odds="life"]', { timeout: 240000 });
  await page.locator('.genesis-odds-section').scrollIntoViewIfNeeded();
  await page.waitForTimeout(300);
  await page.screenshot({ path: path.join(outDir, 'exoplanet-odds.png') });
  await page.locator('.genesis-atlas').scrollIntoViewIfNeeded();
  await page.waitForTimeout(300);
  await page.screenshot({ path: path.join(outDir, 'exoplanet-atlas-odds.png') });
  // Evidence labels from the atlas ensemble: a label per reason, shares of runs, other bodies.
  if (await count('.genesis-atlas .genesis-reasons .genesis-ev-label[data-level]') < 3) fail('atlas reasons should carry evidence labels');
  if (await count('.genesis-atlas .genesis-ev-bar') < 2) fail('atlas reasons should show shares of runs');
  if (await count('.genesis-atlas .genesis-variants li') < 2) fail('atlas card should list other bodies for the niche');
  if (await count('.genesis-atlas [data-drawn]') !== 1) fail('atlas card should say what is drawn');
  await page.locator('.genesis-atlas .genesis-reasons').scrollIntoViewIfNeeded();
  await page.waitForTimeout(300);
  await page.screenshot({ path: path.join(outDir, 'exoplanet-evidence.png') });
  // Russian window: the model's English goes through examples/atlas/words.js.
  if (!/Первая жизнь/.test(await page.locator('.genesis-atlas .genesis-tree').innerText())) fail('atlas tree should be in Russian');
  if (!/^\S*\s*Размер/.test(await page.locator('.genesis-atlas .genesis-reasons li').first().innerText())) fail('atlas reasons should be in Russian');
  const english = await page.evaluate(() => [...document.querySelectorAll('.genesis-exoplanet li, .genesis-exoplanet p, .genesis-card-text, .genesis-chip, h4')]
    .filter(e => !e.children.length || e.matches('li, p')).map(e => e.innerText).filter(x => /\b[a-z]{3,} [a-z]{3,} [a-z]{3,} [a-z]{3,}\b/.test(x)));
  console.log('english left: ' + english.length + (english.length ? '\n  ' + english.slice(0, 40).join('\n  ') : ''));
  // A docked Studio panel is narrow (845 px in a 1440 x 900 window): nothing may stick out.
  await page.setViewportSize({ width: 845, height: 1100 });
  await page.waitForTimeout(300);
  const wide = await page.evaluate(() => {
    const e = document.querySelector('.genesis-exoplanet'), right = e.getBoundingClientRect().right;
    const out = [...e.querySelectorAll('*')].filter(x => x.getBoundingClientRect().right > right + 1 && x.getClientRects().length)
      .filter(x => !x.parentElement || x.parentElement.getBoundingClientRect().right <= right + 1)
      .filter(x => { for (let p = x.parentElement; p && p !== e; p = p.parentElement) if (/auto|scroll|hidden/.test(getComputedStyle(p).overflowX)) return false; return true; })
      .slice(0, 5).map(x => x.tagName.toLowerCase() + '.' + [...x.classList].join('.') + ' ' + Math.round(x.getBoundingClientRect().width));
    return { by: e.scrollWidth - e.clientWidth, out };
  });
  if (wide.by > 1) fail('window is ' + wide.by + ' px wider than an 845 px panel: ' + wide.out.join(', '));
  if (/\[object Object\]|NaN/.test(await page.locator('.genesis-exoplanet').innerText())) fail('window shows [object Object] or NaN');
  await page.screenshot({ path: path.join(outDir, 'exoplanet-narrow.png') });
  await page.setViewportSize({ width: 1280, height: 1100 });
  // The honest chance of life (odds): Earth is observed, conditions and the chance stay apart,
  // the assumption is on screen, and nothing claims a flat 100 %.
  await page.waitForSelector('[data-chance="ready"] [data-level="animals"]', { timeout: 240000 });
  if (await count('[data-chance] [data-observed]') !== 3) fail('Earth should show its three levels as observed');
  if (await count('[data-chance] [data-assumption]') !== 1) fail('the assumption behind the chance should be visible');
  if (await count('[data-zone="conservative"] circle') !== 1) fail('Earth should sit in the conservative habitable zone');
  for (const sel of ['[data-given]', '.genesis-odds-section', '.genesis-minds-section', '.genesis-atlas'])
    if (/\b100 %/.test((await page.locator(sel).allInnerTexts()).join(' '))) fail('no chance should read 100 % (' + sel + ')');
  if (!/наблюдается|observed/.test(await page.locator('.genesis-exoplanet .genesis-status').innerText())) fail('Earth verdict should say life is observed');
  // Scene: populate a map from the planet and save the request for the live scene.
  await page.locator('select[data-key="planet"]').selectOption('kepler-442b');
  await page.waitForFunction(() => /Kepler-442/.test(document.querySelector('.genesis-exo-name')?.innerText || ''), null, { timeout: 15000 });
  await page.locator('input[data-key="name"]').fill('k442');
  await page.locator('[data-action="populate"]').click();
  await page.waitForFunction(() => /k442\.population\.json/.test(document.querySelector('.genesis-populate')?.innerText || ''), null, { timeout: 30000 });
  await page.locator('[data-action="save-planet"]').click();
  await page.waitForFunction(() => /GENESIS_SCENE_EXOPLANET=genesis\/exoplanet\/k442\.json/.test(document.querySelector('input[data-key="command"]').value), null, { timeout: 15000 });
  const savedPlanet = JSON.parse(fs.readFileSync(path.join(project, 'genesis', 'exoplanet', 'k442.json'), 'utf8'));
  if (savedPlanet.planet !== 'kepler-442b') fail('saved planet request wrong');
  if (!fs.existsSync(path.join(project, 'genesis', 'k442.population.json'))) fail('population file missing');
  await page.waitForTimeout(800);   // slow jobs start once the request has rested 0.6 s
  await page.waitForSelector('[data-lever]', { timeout: 120000 });
  await page.waitForFunction(() => !document.querySelector('[data-job="pending"]'), null, { timeout: 180000 });
  await page.waitForTimeout(400);
  await page.waitForSelector('[data-chance="ready"] [data-level="life"] [data-given]', { timeout: 240000 });
  if (await count('[data-chance] [data-observed]') !== 0) fail('Kepler-442b life is not observed');
  if (/наблюдается|observed/.test(await page.locator('.genesis-exoplanet .genesis-status').innerText())) fail('Kepler-442b verdict should speak of conditions');
  await page.locator('.genesis-chance-section').scrollIntoViewIfNeeded();
  await page.waitForTimeout(300);
  await page.screenshot({ path: path.join(outDir, 'exoplanet-chance.png') });
  await page.screenshot({ path: path.join(outDir, 'exoplanet-kepler-442b.png'), fullPage: true });
  // Custom planet: starts from the numbers on screen.
  await page.locator('select[data-key="planet"]').selectOption('');
  await page.waitForFunction(() => /Custom/.test(document.querySelector('.genesis-exo-name')?.innerText || ''), null, { timeout: 15000 });
  if (errors.length) fail('page errors: ' + errors.join('\n'));
  const atlas = await page.locator('.genesis-atlas').count() ? 'atlas shown' : 'no atlas in this build';
  console.log(`studio exoplanet: ${calls} module calls, ${atlas}, screenshots in ${outDir}`);
} finally {
  await browser.close();
  child.stdin.end();
  fs.rmSync(project, { recursive: true, force: true });
}
