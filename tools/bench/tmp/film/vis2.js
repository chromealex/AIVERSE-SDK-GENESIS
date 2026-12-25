// node vis.js K A B FROM TO: pictures of one visit, 12 a second, 960x540, from the page itself
const {chromium}=require('playwright'),fs=require('fs');const [K,A,B,F,T]=process.argv.slice(2).map(Number),dir='/tmp/v/d';fs.mkdirSync(dir,{recursive:true});
(async()=>{const b=await chromium.launch({args:['--use-gl=angle','--use-angle=swiftshader','--enable-unsafe-swiftshader','--ignore-gpu-blocklist']});
const p=await (await b.newContext({viewport:{width:960,height:540},locale:'ru-RU'})).newPage();
await p.addInitScript(()=>{const now=performance.now.bind(performance),raf=window.requestAnimationFrame.bind(window);let base=0;window.__v=null;performance.now=()=>window.__v===null?now():window.__v;
 window.__step=null;window.requestAnimationFrame=f=>raf(t=>f(window.__v===null?t:window.__v));window.__tick=()=>{if(window.__v===null)window.__v=now();raf(function k(){window.__v+=1000/36;raf(k)})};});const T0=Date.now(),log=s=>console.log(((Date.now()-T0)/1000).toFixed(0),JSON.stringify(s));p.on('pageerror',e=>log('ERR '+e.stack.slice(0,300)));
await p.goto('http://127.0.0.1:8174/',{waitUntil:'domcontentloaded'});await p.waitForFunction(()=>window.GENESIS_EXPLORE&&GENESIS_EXPLORE.flight&&document.querySelector('#sky.on'),null,{timeout:300000});
await p.evaluate(()=>{GENESIS_UNIVERSE(60)});await p.waitForFunction(()=>window.GenesisUniverse&&GenesisUniverse.on&&!document.querySelector('#universe').classList.contains('dark'),null,{timeout:300000});
await p.evaluate(a=>GenesisUniverse.seek(a),A-25);for(let i=0;i<1500;i++){await p.waitForTimeout(1000);if(await p.evaluate(()=>!!(GenesisUniverse.visit&&GenesisUniverse.visit.ready)))break;}log('ready');
await p.evaluate(()=>{const c=[...document.querySelectorAll('canvas')].sort((a,b)=>b.width*b.height-a.width*a.height)[0];
 window.grab=(s,n)=>new Promise(ok=>{GenesisUniverse.seek(s);const V=GENESIS_EXPLORE.flight.view,f0=V.state().frames,t0=Date.now();const f=()=>{const q=V.state();if(q.frames<f0+n||(Date.now()-t0<12000&&n>3&&q.share<.97))return requestAnimationFrame(f);ok(c.toDataURL('image/jpeg',.92))};requestAnimationFrame(f)})});
const q=Math.max(A+.05,F/12);await p.evaluate(([s])=>grab(s,8),[q]);await p.evaluate(()=>__tick());let n=0;for(let i=F;i<T;i++){const o=`${dir}/${K}-${(i/12).toFixed(4).padStart(9,'0')}.jpg`;if(fs.existsSync(o))continue;const d=await p.evaluate(([s,n])=>grab(s,n),[i/12,3]);fs.writeFileSync(o,Buffer.from(d.split(',')[1],'base64'));if(++n%20==1)log([i,n]);}
log('done');await b.close();})().catch(e=>{console.log(String(e).slice(0,500));process.exit(1)});
