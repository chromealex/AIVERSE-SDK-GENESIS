// The page changes its language at once, and no word of the last one stays. Opens the built page, walks over all its tabs, changes the
// language on each and looks for letters of the language before it: Cyrillic after ru -> ja, kana after ja -> ru. A German word on an
// English page would look right to a machine; Japanese beside Russian does not, and all languages go the same way.
//
//   node tools/site/languages.js http://127.0.0.1:8099/genesis/ [world,world:near,...]
//
// `:near` goes down to a place of the world first. Prints what is left, by the element it stands in; the exit code is the number of worlds with leftovers.
'use strict';
const { chromium } = require('playwright');
const page_ = process.argv[2], WORLDS = (process.argv[3] || 'earth,mars:near,jupiter,sun,halley,kepler-442-b,alpha-centauri-a,sgr-a,life-aera,film-mann,film-tatooine:near,my-star').split(',');
const GL = ['--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'];

const left = letters => {                       // runs in the page: every word one can see or hear
  const old = new RegExp(letters), out = new Set(), seen = e => !e.closest('.langs,[hidden],[aria-hidden=true]') && e.checkVisibility({ checkOpacity: true, checkVisibilityCSS: true }), at = e => { const q = e.closest('[id],[class]'); return q ? q.id || String(q.className.baseVal ?? q.className) : e.nodeName; };
  const walk = document.createTreeWalker(document.body, NodeFilter.SHOW_TEXT); let n;
  while ((n = walk.nextNode())) if (old.test(n.nodeValue) && !/^(SCRIPT|STYLE|NOSCRIPT)$/.test(n.parentNode.nodeName) && seen(n.parentNode)) out.add(at(n.parentNode) + ': ' + n.nodeValue.trim().slice(0, 80));
  for (const a of ['aria-label', 'title', 'placeholder', 'alt', 'aria-valuetext']) for (const e of document.querySelectorAll(`[${a}]`)) if (old.test(e.getAttribute(a)) && seen(e)) out.add(at(e) + ' @' + a + ': ' + e.getAttribute(a).slice(0, 80));
  if (old.test(document.title)) out.add('title: ' + document.title);
  return [...out];
};

(async () => {
  const browser = await chromium.launch({ args: GL }); let bad = 0;
  const page = await browser.newPage({ viewport: { width: 1440, height: 900 }, locale: 'ru' }); page.setDefaultTimeout(90000);
  page.on('pageerror', e => { bad++; console.log('ERROR', e.stack.slice(0, 400)); });
  await page.goto(page_ + '?lang=ru#' + WORLDS[0].split(':')[0]); await page.waitForFunction(() => window.GENESIS_EXPLORE); await page.waitForTimeout(9000);
  for (const name of WORLDS) {
    const [id, near] = name.split(':');
    await page.evaluate(id => window.GENESIS_EXPLORE.go(id), id); await page.waitForTimeout(7000);
    if (near) { await page.evaluate(() => { const b = document.querySelector('#spots button'); if (b) b.click(); }); await page.waitForTimeout(12000); }
    for (const [to, letters] of [['ja', '[А-Яа-яЁё]'], ['ru', '[\u3041-\u30fa]']]) {
      await page.evaluate(to => window.T.set(to), to); await page.waitForTimeout(1500);
      const l = await page.evaluate(left, letters); if (l.length) bad++; console.log(l.length ? 'LEFT' : 'ok  ', name, '->', to, l.length ? '\n     ' + l.slice(0, 25).join('\n     ') : '');
    }
  }
  await browser.close(); process.exit(Math.min(bad, 100));
})();
