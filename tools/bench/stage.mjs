// Speed of the cards drawn by the engine (docs/stage.md) in a real browser: first picture and frames of each view, with screenshots.
//   node tools/bench/stage.mjs --stage STAGE --site SITE [--cdp http://127.0.0.1:9222] [--shots DIR] [--size 900x675]
// SITE: a built site or a checkout of gh-pages. --cdp: Chrome of a phone after `adb forward tcp:9222 localabstract:chrome_devtools_remote`
// and `adb reverse tcp:8973 tcp:8973`. Needs Playwright and, without --cdp, an installed Chrome.
import http from 'node:http';import fs from 'node:fs';import path from 'node:path';import {createRequire} from 'node:module';
const arg=(k,d)=>{const i=process.argv.indexOf('--'+k);return i<0?d:process.argv[i+1];},stage=arg('stage'),site=arg('site'),cdp=arg('cdp'),shots=arg('shots');
if(!stage||!site)throw new Error('--stage and --site are needed');
const {chromium}=createRequire(path.join(process.cwd(),'x.js'))('playwright'),[w,h]=arg('size','900x675').split('x').map(Number);
const types={'.html':'text/html','.js':'text/javascript','.wasm':'application/wasm','.jpg':'image/jpeg'},page=`<!doctype html><meta charset="utf-8"><meta name="viewport" content="width=device-width"><body style="margin:0;background:#c3d3e6"><div id="b" style="position:relative;width:${cdp?'100vw':w+'px'};aspect-ratio:4/3;overflow:hidden"></div><script src="stage/stage.js"></script>`;
const server=http.createServer((q,r)=>{const u=decodeURIComponent(q.url.split('?')[0]);if(u==='/bench.html'){r.writeHead(200,{'content-type':'text/html'});r.end(page);return;}
  fs.readFile(u.startsWith('/stage/')?path.join(stage,u.slice(7)):path.join(site,u),(e,d)=>{r.writeHead(e?404:200,{'content-type':types[path.extname(u)]||'application/octet-stream'});r.end(d);});}).listen(8973,'127.0.0.1');
const forms='atlas/earth/forms/',SITE=JSON.parse(fs.readFileSync(path.join(site,'site.js'),'utf8').replace(/^window\.SITE=/,'').replace(/;\s*$/,'')),grazer=Object.values(SITE.gravity.bodies).find(b=>/fur-2/.test(b.glb)),pick=(dir,re)=>dir+fs.readdirSync(path.join(site,dir)).find(f=>re.test(f));
const views={body:`GenesisStage.body(b,{url:'${pick(forms,/grazer.*glb$/)}'})`,plant:`GenesisStage.body(b,{url:'${pick(forms,/canopy.*broad.*glb$/)}'})`,mat:`GenesisStage.microbes(b,{look:'green'})`,cells:`GenesisStage.microbes(b,{look:'green',close:true})`,
  dark:`GenesisStage.microbes(b,{look:'colourless'})`,field:`(async()=>{b.innerHTML='<canvas style="width:100%;height:100%;display:block"></canvas>';const v=await GenesisStage.field(b.firstChild,{calm:false});await v.show(${JSON.stringify(grazer)},1);return v;})()`};
const browser=cdp?await chromium.connectOverCDP(cdp):await chromium.launch({channel:'chrome',headless:false}),context=cdp?browser.contexts()[0]:await browser.newContext({viewport:{width:w,height:h}}),out={};
for(const [name,code] of Object.entries(views)){
  const p=await context.newPage();p.on('pageerror',e=>console.error(name,e.message));
  try{await p.goto('http://127.0.0.1:8973/bench.html');
    out[name]=await p.evaluate(async code=>{const b=document.getElementById('b'),t0=performance.now(),tasks=[];new PerformanceObserver(l=>tasks.push(...l.getEntries().map(e=>Math.round(e.duration)))).observe({entryTypes:['longtask']});
      const v=window.view=await (0,eval)('b=>'+code)(b),ready=performance.now()-t0,next=()=>new Promise(requestAnimationFrame);await next();await next();
      const gl=b.querySelector('canvas').getContext('webgl2'),px=new Uint8Array(4);gl.readPixels(0,0,1,1,gl.RGBA,gl.UNSIGNED_BYTE,px);const first=performance.now()-t0;for(let i=0;i<20;i++)await next();
      const at=[];for(let last=await next(),end=last+4000;last<end;){const t=await next();at.push(t-last);last=t;}at.sort((a,b)=>a-b);const i=gl.getExtension('WEBGL_debug_renderer_info');
      return {readyMs:Math.round(ready),firstPictureMs:Math.round(first),fps:+(1000*at.length/at.reduce((a,b)=>a+b)).toFixed(1),p95Ms:+at[Math.floor(at.length*.95)].toFixed(1),longTasksMs:tasks,canvas:gl.canvas.width+'x'+gl.canvas.height,gpu:i&&gl.getParameter(i.UNMASKED_RENDERER_WEBGL)};},code);
    if(shots){fs.mkdirSync(shots,{recursive:true});await p.screenshot({path:path.join(shots,name+'.png')});}
  }catch(e){out[name]={error:e.message.split('\n')[0]};}
  await p.close();console.log(name,JSON.stringify(out[name]));
}
server.close();if(cdp)process.exit(0);await browser.close();
