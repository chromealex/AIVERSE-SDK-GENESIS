// Records the film about the Universe as a video, with its sound and its words, in real time: for a machine with a card that keeps up (docs/cosmos.md).
//   node tools/site/record.mjs ADDRESS OUT.mp4 [--from 0] [--to 0] [--size 1280x720] [--density 2] [--fps 60] [--mbit 45] [--lang ru] [--headed]        needs playwright; --to 0: to the end
// The page is taken by the browser itself, so nothing else on the screen gets in, no permission of the system is asked and nothing is heard: the sound goes into the video instead of the loudspeaker.
// The buttons and the scale are hidden, the clock stays. Beside OUT it writes OUT.json: `start`, the second of the video at which the film begins to move, and for every second of the film
// how many pictures were drawn and the longest gap, ms. A second with a long gap is seen as a jerk: record it again.
import { createWriteStream, writeFileSync } from 'node:fs'; import { createRequire } from 'node:module';
const { chromium } = createRequire(process.cwd() + '/')('playwright'), [address, out, ...rest] = process.argv.slice(2), opt = (k, d) => rest.includes(k) ? rest[rest.indexOf(k) + 1] : d;
const [width, height] = opt('--size', '1280x720').split('x').map(Number), density = +opt('--density', 2), fps = +opt('--fps', 60), from = +opt('--from', 0), to = +opt('--to', 0), mac = process.platform === 'darwin', wait = ms => new Promise(ok => setTimeout(ok, ms));
const b = await chromium.launch({ channel: mac ? 'chrome' : 'chromium', headless: !rest.includes('--headed'), args: ['--auto-accept-this-tab-capture', '--autoplay-policy=no-user-gesture-required', '--disable-backgrounding-occluded-windows', '--disable-renderer-backgrounding', '--ignore-gpu-blocklist', '--mute-audio', ...(mac ? ['--use-angle=metal'] : [])] });
const p = await b.newPage({ viewport: { width, height }, deviceScaleFactor: density, locale: opt('--lang', 'ru') }), file = createWriteStream(out), errors = []; p.on('pageerror', e => errors.push(e.message.slice(0, 300)));
await p.exposeFunction('RECORD_KEEP', data => { file.write(Buffer.from(data, 'base64')); });
await p.addInitScript(() => {      // whatever is bound for the loudspeaker goes to the video
  const plain = AudioNode.prototype.connect, ends = new WeakMap(); window.RECORD_ENDS = [];
  AudioNode.prototype.connect = function (to, ...more) {
    if (to instanceof AudioDestinationNode) { let e = ends.get(to.context); if (!e) { e = to.context.createMediaStreamDestination(); ends.set(to.context, e); RECORD_ENDS.push(e); } to = e; }
    return plain.call(this, to, ...more);
  };
});
await p.goto(address); await p.waitForFunction(() => window.GENESIS_EXPLORE && GENESIS_EXPLORE.flight && GENESIS_EXPLORE.flight.view && window.GENESIS_UNIVERSE && window.GenesisEra, null, { timeout: 180000 });
await p.addStyleTag({ content: '.build,.universe .run,.universe .line,.universe .hear,.universe .tell,.universe .shut,.universe .ways,.universe .quiet,.universe .story em::after{display:none!important}.universe .deck{left:var(--edge)!important;transform:none!important;padding-left:0!important;background:none!important;box-shadow:none!important;border:0!important;backdrop-filter:none!important;-webkit-backdrop-filter:none!important;text-shadow:0 1px 3px #000c,0 0 24px #0009}.universe .deck::before,.universe .deck::after{display:none!important}*{cursor:none!important}' });
console.log('card: ' + await p.evaluate(() => { const g = document.querySelector('#sky canvas').getContext('webgl2'), e = g.getExtension('WEBGL_debug_renderer_info'); return g.getParameter(e ? e.UNMASKED_RENDERER_WEBGL : g.RENDERER); }));
await p.evaluate(s => { GENESIS_UNIVERSE(s); }, from || .01); await p.waitForFunction(() => window.GenesisUniverse && GenesisUniverse.playing, null, { timeout: 180000 });
// It stands at its first second until the picture is taken and all is there.
await p.evaluate(s => { document.querySelector('#universe .run').click(); GenesisUniverse.seek(s); }, Math.max(from, .06)); if (from) await p.waitForFunction(() => !GenesisUniverse.visit || GenesisUniverse.visit.ready !== false, null, { timeout: 600000 }).catch(() => {}); await wait(3000);
const kind = await p.evaluate(async ({ w, h, fps, mbit }) => {
  const shown = await navigator.mediaDevices.getDisplayMedia({ video: { width: { ideal: w }, height: { ideal: h }, frameRate: { ideal: fps }, cursor: 'never' }, audio: false, preferCurrentTab: true, selfBrowserSurface: 'include' }), track = shown.getVideoTracks()[0]; track.contentHint = 'motion';
  const kinds = ['video/mp4;codecs=avc1.640033,mp4a.40.2', 'video/mp4;codecs=avc1.640033,opus', 'video/webm;codecs=vp9,opus', 'video/webm;codecs=vp8,opus'], type = kinds.find(k => MediaRecorder.isTypeSupported(k)), end = RECORD_ENDS[0]; if (!end) throw new Error('the film has no sound');
  const r = new MediaRecorder(new MediaStream([track, ...end.stream.getAudioTracks()]), { mimeType: type, videoBitsPerSecond: mbit * 1e6, audioBitsPerSecond: 256000 }); let line = Promise.resolve();
  r.ondataavailable = e => { line = line.then(async () => { if (!e.data.size) return; const u = new Uint8Array(await e.data.arrayBuffer()); let t = ''; for (let i = 0; i < u.length; i += 32768) t += String.fromCharCode.apply(null, u.subarray(i, i + 32768)); await RECORD_KEEP(btoa(t)); }); };
  window.RECORD = { sums: {}, stop: () => new Promise(ok => { r.onstop = () => line.then(ok); r.stop(); }) }; await new Promise(ok => { r.onstart = ok; r.start(1000); }); const zero = performance.now(); let last = 0;
  const watch = now => { const s = GenesisUniverse.s, q = RECORD.sums[Math.floor(s)] ||= { pictures: 0, worst: 0 }; if (GenesisUniverse.playing) { RECORD.start ??= (now - zero) / 1000; q.pictures++; if (last) q.worst = Math.max(q.worst, Math.round(now - last)); last = now; } else last = 0; requestAnimationFrame(watch); }; requestAnimationFrame(watch);
  return { type, size: track.getSettings() };
}, { w: width * density, h: height * density, fps, mbit: +opt('--mbit', 45) }); console.log(JSON.stringify(kind)); await wait(1000);
await p.evaluate(() => document.querySelector('#universe .run').click()); let told = 0;
for (;;) { await wait(1000); const q = await p.evaluate(to => ({ s: GenesisUniverse.s, end: GenesisUniverse.s >= (to || GenesisCosmos.END) - .02 }), to); if (Date.now() - told > 15000) { told = Date.now(); console.log(q.s.toFixed(1)); } if (q.end) break; }
await wait(to ? 0 : 4000); const sums = await p.evaluate(async () => { await RECORD.stop(); return { start: RECORD.start, seconds: RECORD.sums }; }); await b.close(); await new Promise(ok => file.end(ok));
writeFileSync(out + '.json', JSON.stringify({ ...kind, errors, ...sums })); const slow = Object.entries(sums.seconds).filter(([, q]) => q.worst > 50).map(([s, q]) => `${s} s: ${q.pictures} pictures, ${q.worst} ms`); console.log(`start ${sums.start.toFixed(2)}\n${slow.length} seconds with a gap over 50 ms\n${slow.join('\n')}${errors.length ? '\nerrors: ' + errors.join('\n') : ''}`);
