// The ways into Enceladus and Europa in a window of Safari's engine: pictures a second and stills (macOS).
//   PART=enceladus|europa node tools/bench/world_inside.mjs WEBKIT_BINARY OUT_DIR WORLD_DIR
// WEBKIT_BINARY: world_webkit.swift of the same folder, built with swiftc; WORLD_DIR: a built viewer (build.sh, or world/ of the site) with its solar/.
import fs from 'node:fs';import http from 'node:http';import path from 'node:path';import {spawn} from 'node:child_process';import readline from 'node:readline';
const [bin,out,root]=process.argv.slice(2),T={'.js':'text/javascript','.wasm':'application/wasm','.html':'text/html','.json':'application/json','.jpg':'image/jpeg','.png':'image/png'};fs.mkdirSync(out,{recursive:true});
const srv=http.createServer((q,r)=>{const f=path.join(root,path.normalize(decodeURIComponent(q.url.split('?')[0])));if(!f.startsWith(root)||!fs.existsSync(f)||!fs.statSync(f).isFile()){r.writeHead(404);return r.end();}r.writeHead(200,{'content-type':T[path.extname(f)]||'application/octet-stream'});fs.createReadStream(f).pipe(r);});await new Promise(k=>srv.listen(0,'127.0.0.1',k));
const pre=`(()=>{const raf=requestAnimationFrame.bind(window);let last=0;window.__g=[];window.__err=[];addEventListener('error',e=>__err.push(e.message));window.requestAnimationFrame=f=>raf(t=>{const v=window.view,n=v&&v.state?v.state().frames:0;f(t);if(v&&v.state&&v.state().frames!==n){const w=performance.now();if(last)__g.push(w-last);last=w;if(window.__want){const k=__want;__want=null;k(v.canvas.toDataURL('image/jpeg',.9));}}});})()`;
const p=spawn(bin,[`http://127.0.0.1:${srv.address().port}/index.html?body=enceladus&heights=0`,'1600','1000',pre],{stdio:['pipe','pipe','inherit']}),lines=readline.createInterface({input:p.stdout})[Symbol.asyncIterator]();
const ev=async x=>{p.stdin.write(JSON.stringify(x)+'\n');const l=await lines.next();if(l.done)throw Error('window closed');const o=JSON.parse(l.value);if(o.error)throw Error(o.error);return JSON.parse(o.ok);},nap=s=>new Promise(k=>setTimeout(k,s*1e3)),t0=Date.now(),log=[];
const st=()=>ev(`(()=>{const w=view.within,s=view.state();return {m:view.mode,d:w&&!w.coming?+w.depthM.toFixed(1):null,alt:+s.altitude.toFixed(2),share:+s.share.toFixed(2)}})()`);
const pace=async(name,s)=>{await ev('__g.length=0');await nap(s);const g=(await ev('__g')).sort((a,b)=>a-b),q=await st(),r={at:name,fps:+(g.length/s).toFixed(1),p95:+(g[Math.floor(g.length*.95)]||0).toFixed(1),max:+(g[g.length-1]||0).toFixed(0),...q};log.push(r);console.log(JSON.stringify(r));};
const shot=async n=>{const u=await ev(`new Promise(k=>{window.__want=k;view.canvas.dispatchEvent(new PointerEvent('pointermove',{bubbles:true}));setTimeout(()=>k(''),4000)})`);if(u)fs.writeFileSync(path.join(out,n+'.jpg'),Buffer.from(u.split(',')[1],'base64'));else console.log('no picture',n);};
const till=async(f,s)=>{const e=Date.now()+s*1e3;let q;while(Date.now()<e){q=await st();if(f(q))return q;await nap(.4);}console.log('waited too long',JSON.stringify(q));return q;};
const kill=setTimeout(()=>{console.log('time is up');p.kill();process.exit(1);},280e3);
try{for(let i=0;i<60&&!await ev('!!window.view');i++)await nap(1);await nap(4);
 const start=(process.env.PART||'enceladus');
 if(start==='enceladus'){
 await ev(`view.inside('water');null`);await till(q=>q.d>=524.9,45);await nap(2);await pace('enceladus water',4);await shot('e1');
 await ev(`view.inside('bed');null`);await till(q=>q.d>=51984,30);await nap(4);await pace('enceladus bed',5);await shot('e3');
 await ev(`view.inside('out');null`);const t1=Date.now();let k=0;while(Date.now()-t1<45e3){const q=await st();if(q.d===null)break;if(q.d<14&&k<14)await shot('out'+String(k++).padStart(2,'0'));await nap(.45);}console.log('out after',((Date.now()-t1)/1e3).toFixed(1),JSON.stringify(await st()));await nap(1);await shot('out99');
 await ev(`view.go({lat:-83.121528,lon:-29.879240,distance:60,tilt:10,heading:0,fly:false});null`);await nap(5);await shot('free0');await ev(`dispatchEvent(new KeyboardEvent('keydown',{code:'KeyQ',key:'q',bubbles:true}));null`);await till(q=>q.d>45,15);await ev(`dispatchEvent(new KeyboardEvent('keyup',{code:'KeyQ',key:'q',bubbles:true}));null`);await pace('enceladus free entry',3);await shot('free1');
 }else{ await ev(`view.go({body:'europa',distance:0,fly:false});null`);await nap(4);await ev(`view.inside('water');null`);await till(q=>q.d>=2850,50);await nap(2);await pace('europa water',4);await shot('u1');
 await ev(`view.inside('ice');null`);await nap(9);await pace('europa ice',4);await shot('u2');await ev(`view.inside('bed');null`);await till(q=>q.d>=120740,30);await nap(4);await pace('europa bed',5);await shot('u3'); }
 console.log('errors',JSON.stringify(await ev('__err')));}catch(e){console.log('FAILED',e.message);}
fs.writeFileSync(path.join(out,`pace-${process.env.PART||'enceladus'}.json`),JSON.stringify(log,null,1));clearTimeout(kill);p.kill();srv.close();console.log('seconds',((Date.now()-t0)/1e3).toFixed(0));process.exit(0);
