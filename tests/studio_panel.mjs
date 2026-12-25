// Headless check of the GENESIS planet panel (studio/panel/main.js) against the real
// Studio module, without Studio: Chromium (Playwright) renders the window with React 18,
// and the panel's studio.invoke('studio.op', ...) goes to studio_host, which loads the
// module exactly like Studio's native loader.
//
//   node tests/studio_panel.mjs <studio_host> <genesis_studio module> <node_modules with react@18, react-dom@18> [out dir]
//
// Checks: the window registers and renders five animal and four plant cards; moving the
// gravity slider to 2.5 g turns the grazer into a six-legged animal and lists the change;
// the grazer's draft mesh arrives from the background worker and draws on the canvas;
// returning to an earlier slider value is answered from the cache; "Populate map" writes
// genesis/world.population.json into the project; the generated animals and plants list, draw a draft
// and save a GLB; the history strip draws, rewinding shows
// early plans, pin and move report their results; a catalog planet opens, a world is saved
// into genesis/worlds/ and its code reopens it; a description gives a keyword draft and
// the (stand-in) Studio agent's saved world opens. Screenshots go to the out dir.
import { spawn } from 'node:child_process';
import { createRequire } from 'node:module';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import readline from 'node:readline';
import { fileURLToPath } from 'node:url';

const [host, module, nodeModules, outDir = fs.mkdtempSync(path.join(os.tmpdir(), 'genesis-panel-'))] = process.argv.slice(2);
if (!host || !module || !nodeModules) { console.error('usage: studio_panel.mjs <studio_host> <module> <node_modules> [out]'); process.exit(2); }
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
    if (!windows.planet) throw new Error('window planet not registered');
    ReactDOM.createRoot(document.getElementById('root')).render(windows.planet({ projectPath: '/project' }));
  }, source);

  await page.waitForSelector('.genesis-card[data-niche="swimmer"]', { timeout: 15000 });
  const count = async sel => page.locator(sel).count();
  if (await count('.genesis-card[data-niche]') !== 5) fail('expected 5 animal cards');
  if (await count('.genesis-card[data-layer]') !== 4) fail('expected 4 plant cards');
  const grazerText = () => page.locator('.genesis-card[data-niche="grazer"] .genesis-card-facts').innerText();
  if (!/^4 ноги/.test(await grazerText())) fail('Earth grazer should have 4 legs: ' + await grazerText());
  await page.waitForSelector('.genesis-mesh-label[data-status="ready"]', { timeout: 120000 });
  await page.waitForTimeout(300);
  await page.screenshot({ path: path.join(outDir, 'panel-earth.png') });

  // Heavy world: one slider, the whole planet re-evaluated.
  await page.locator('input[data-key="gravityMilliG"]').fill('2500');
  await page.waitForFunction(() => /^6 ног/.test(document.querySelector('.genesis-card[data-niche="grazer"] .genesis-card-facts').innerText), null, { timeout: 15000 });
  const changes = await page.locator('.genesis-changes').innerText();
  if (!/Травоядное: 4 ноги → 6 ног/.test(changes)) fail('change list should name the grazer legs: ' + changes);
  if (await count('.genesis-card.is-changed') < 1) fail('changed cards should be highlighted');
  await page.waitForSelector('.genesis-mesh-label[data-status="ready"]', { timeout: 120000 });
  await page.waitForTimeout(300);
  await page.screenshot({ path: path.join(outDir, 'panel-heavy.png') });
  const meshPixels = await page.evaluate(() => {
    const c = document.querySelector('.genesis-mesh canvas');
    const d = c.getContext('2d').getImageData(0, 0, c.width, c.height).data;
    let n = 0;
    for (let i = 3; i < d.length; i += 4) if (d[i]) n++;
    return n;
  });
  if (meshPixels < 2000) fail('draft mesh did not draw: ' + meshPixels + ' pixels');

  // Back to 1 g: same plans as Earth, so the grazer mesh comes from the cache; then 2.5 g
  // again, a request the module has seen, answered from the world cache.
  await page.locator('input[data-key="gravityMilliG"]').fill('1000');
  await page.waitForFunction(() => /^4 ноги/.test(document.querySelector('.genesis-card[data-niche="grazer"] .genesis-card-facts').innerText), null, { timeout: 15000 });
  // Until the new plan arrives the label still tells of the heavy one's mesh.
  await page.waitForFunction(() => /из кэша/.test(document.querySelector('.genesis-mesh-label').innerText), null, { timeout: 5000 }).catch(() => {});
  const cachedMesh = await page.locator('.genesis-mesh-label').innerText();
  if (!/из кэша/.test(cachedMesh)) fail('returning to Earth should reuse the cached mesh: ' + cachedMesh);
  await page.locator('input[data-key="gravityMilliG"]').fill('2500');
  await page.waitForFunction(() => /из кэша/.test(document.querySelector('.genesis-timing')?.innerText || ''), null, { timeout: 15000 });
  await page.locator('input[data-key="gravityMilliG"]').fill('1000');

  // A hot dry red-star world for the third screenshot.
  for (const [key, value] of [['temperatureC', '36'], ['rainMm', '400'], ['redPermille', '880'], ['lightPermille', '800']])
    await page.locator(`input[data-key="${key}"]`).fill(value);
  await page.waitForFunction(() => document.querySelector('input[data-key="temperatureC"]').parentElement.querySelector('.genesis-value').innerText === '36 °C', null, { timeout: 15000 });
  await page.waitForTimeout(800);
  await page.screenshot({ path: path.join(outDir, 'panel-hot-red.png') });

  // Populate a living world: the heavy preset (choosing a preset drops the pinned keys).
  // History: the timeline strip draws, rewinding shows early plans, interventions report results.
  await page.waitForSelector('.genesis-timeline rect[data-line]', { timeout: 15000 });
  if (await count('.genesis-timeline rect[data-line]') < 20) fail('timeline should draw the niche lanes');
  await page.locator('input[data-key="atEpoch"]').fill('32');
  await page.waitForFunction(() => document.querySelector('[data-epoch]')?.dataset.epoch === '32', null, { timeout: 15000 });
  await page.waitForFunction(() => document.querySelectorAll('.genesis-card.is-off[data-niche]').length >= 2, null, { timeout: 15000 });
  await page.locator('.genesis-card[data-niche="swimmer"]').click();
  await page.locator('[data-action="pin"]').click();
  await page.waitForFunction(() => document.querySelector('.genesis-act-list li')?.dataset.result === 'applied', null, { timeout: 15000 });
  await page.locator('select[data-key="to"]').selectOption('crawler');
  await page.locator('[data-action="move"]').click();
  await page.waitForFunction(() => document.querySelectorAll('.genesis-act-list li[data-result]').length === 2, null, { timeout: 15000 });
  await page.locator('.genesis-history').scrollIntoViewIfNeeded();
  await page.screenshot({ path: path.join(outDir, 'panel-history.png') });
  await page.locator('.genesis-history button', { hasText: 'Сейчас' }).last().click();
  await page.waitForFunction(() => document.querySelector('[data-epoch]')?.dataset.epoch === '1024', null, { timeout: 15000 });
  await page.waitForFunction(() => document.querySelector('.genesis-card[data-niche="swimmer"] .genesis-pin'), null, { timeout: 15000 });
  // Catalog: a curated planet opens, a world is saved into the project, its code reopens it.
  const grazerLegs = () => page.evaluate(() => document.querySelector('.genesis-card[data-niche="grazer"] .genesis-card-facts').innerText);
  await page.waitForSelector('.genesis-planet-chip[data-planet="heavy"]', { timeout: 15000 });
  if (await count('.genesis-planet-chip') < 8) fail('catalog should list curated planets');
  await page.locator('.genesis-planet-chip[data-planet="heavy"]').click();
  await page.waitForFunction(() => /^6 ног/.test(document.querySelector('.genesis-card[data-niche="grazer"] .genesis-card-facts').innerText), null, { timeout: 15000 });
  await page.waitForFunction(() => /^G1-/.test(document.querySelector('input[data-key="code"]').value), null, { timeout: 15000 });
  const heavyCode = await page.locator('input[data-key="code"]').inputValue();
  await page.locator('input[data-key="name"]').fill('heavy-test');
  await page.locator('input[data-key="note"]').fill('тяжёлый мир из каталога');
  await page.locator('[data-action="save-world"]').click();
  await page.waitForSelector('.genesis-saved li[data-world="heavy-test"]', { timeout: 15000 });
  if (!fs.existsSync(path.join(project, 'genesis', 'worlds', 'heavy-test.world.json'))) fail('saved world file missing');
  await page.locator('.genesis-planet-chip[data-planet="earth"]').click();
  await page.waitForFunction(() => /^4 ноги/.test(document.querySelector('.genesis-card[data-niche="grazer"] .genesis-card-facts').innerText), null, { timeout: 15000 });
  await page.locator('input[data-key="paste"]').fill(heavyCode.toLowerCase());
  await page.locator('[data-action="open-code"]').click();
  await page.waitForFunction(() => /^6 ног/.test(document.querySelector('.genesis-card[data-niche="grazer"] .genesis-card-facts').innerText), null, { timeout: 15000 });
  if (!/^6 ног/.test(await grazerLegs())) fail('code should reopen the heavy world');
  await page.locator('.genesis-catalog').scrollIntoViewIfNeeded();
  await page.screenshot({ path: path.join(outDir, 'panel-catalog.png') });
  // Describe: the keyword draft opens at once; the agent's saved world opens when it lands.
  await page.locator('textarea[data-key="description"]').fill('Жаркая пустыня у красного карлика, хищник не страшный, до 1,5 м');
  await page.locator('[data-action="draft"]').click();
  await page.waitForSelector('.genesis-understood .genesis-chip', { timeout: 15000 });
  await page.waitForFunction(() => document.querySelector('input[data-key="temperatureC"]').parentElement.querySelector('.genesis-value').innerText === '35 °C', null, { timeout: 15000 });
  await page.locator('.genesis-describe').scrollIntoViewIfNeeded();
  await page.screenshot({ path: path.join(outDir, 'panel-describe.png') });
  await page.locator('[data-action="ask-agent"]').click();
  await page.waitForSelector('.genesis-agent[data-state="done"]', { timeout: 30000 });
  if (!/genesis_describe/.test(agentPrompts[0]) || !/genesis_catalog/.test(agentPrompts[0])) fail('agent prompt should name the GENESIS tools');
  await page.waitForFunction(() => document.querySelector('input[data-key="seed"]').value === '7', null, { timeout: 15000 });
  await page.locator('select[data-key="preset"]').selectOption('superEarth');
  await page.waitForFunction(() => document.querySelector('.genesis-badge')?.dataset.status === 'living', null, { timeout: 15000 });
  // Generated animals and plants: the list comes from the worker, a picked one draws and is saved with its body.
  for (const [what, action, least] of [['animals', 'wild', 8], ['plants', 'greens', 6]]) {
    const at = `[data-wild="${what}"] `;
    await page.locator(`[data-action="${action}"]`).click();
    await page.waitForSelector(at + '.genesis-card[data-kind]', { timeout: 60000 });
    const kinds = await count(at + '.genesis-card[data-kind]');
    if (kinds < least) fail(`expected more generated ${what}, got ` + kinds);
    await page.locator(at + '.genesis-card[data-kind]').first().click();
    await page.waitForSelector(at + '.genesis-mesh-label[data-status="ready"]', { timeout: 60000 });
    await page.waitForTimeout(300);
    await page.locator(at + '[data-action="wild-save"]').click();
    await page.waitForSelector(at + '[data-saved]', { timeout: 60000 });
    const glb = path.join(project, await page.locator(at + '[data-saved]').getAttribute('data-saved'));
    if (fs.readFileSync(glb).subarray(0, 4).toString() !== 'glTF') fail('saved body is not a GLB');
    await page.locator(at).scrollIntoViewIfNeeded();
    await page.screenshot({ path: path.join(outDir, `panel-wild-${what}.png`) });
  }
  await page.locator('[data-action="populate"]').click();
  await page.waitForSelector('.genesis-population', { timeout: 15000 });
  const saved = path.join(project, 'genesis', 'world.population.json');
  if (!fs.existsSync(saved)) fail('population file not written');
  const population = JSON.parse(fs.readFileSync(saved, 'utf8'));
  if (population.schema !== 'genesis.population/1' || !(population.spawn.agents > 0)) fail('bad population file');
  await page.locator('.genesis-populate').scrollIntoViewIfNeeded();
  await page.screenshot({ path: path.join(outDir, 'panel-populated.png'), fullPage: true });
  if (errors.length) fail('page errors: ' + errors.join('\n'));
  console.log(`studio panel: ${calls} module calls, mesh ${meshPixels} px, population ${population.spawn.agents} animals, screenshots in ${outDir}`);
} finally {
  await browser.close();
  child.stdin.end();
  fs.rmSync(project, { recursive: true, force: true });
}
