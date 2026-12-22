// node tools/world/steer.mjs PORT OUT: the ways of steering with a real mouse and keys in real Chrome (docs/world-viewer.md); JSON lines, stills, frames of a film.
// Run it where playwright is found; the page is a build of examples/world with solar/, atlas/ and craft/ beside it.
import {createRequire} from 'module';import fs from 'fs';const require=createRequire(process.cwd()+'/');
let chromium;for(const m of ['playwright','playwright-core','puppeteer-core'])try{chromium=require(m).chromium;if(chromium)break;}catch{}
const [,,port,out]=process.argv,W=1440,H=810;fs.mkdirSync(out+'/f',{recursive:true});
const b=await chromium.launch({channel:'chrome',headless:false,args:['--window-size=1460,960','--disable-backgrounding-occluded-windows','--disable-renderer-backgrounding']});
const p=await b.newPage({viewport:{width:W,height:H},deviceScaleFactor:1});const seen={};
p.on('console',m=>{const t=m.text().slice(0,220);if(/GL Driver|404/.test(t))return;if((seen[t]=(seen[t]||0)+1)<3)console.log('>',t)});p.on('pageerror',e=>console.log('!',e.message));
await p.goto(`http://127.0.0.1:${port}/index.html`);await p.waitForFunction('window.view',null,{timeout:90000});
await p.evaluate(()=>{document.querySelector('nav')?.remove();document.querySelector('.box')?.remove();window.L=[];window.I={wheel:0,keydown:0,mousedown:0,mousemove:0};for(const k in I)addEventListener(k,e=>{if(!e.repeat)I[k]++},{capture:true,passive:true});let l=performance.now();const f=n=>{const s=view.state();L.push([n,n-l,s.heading,s.tilt,s.altitude,view.mode,s.lat,s.lon]);l=n;requestAnimationFrame(f)};requestAnimationFrame(f);});
// Somebody else's hand on the mouse or the keyboard spoils a part: what the page saw beside what was sent.
const sent={wheel:0,keydown:0,mousedown:0,mousemove:0},count=(o,f,k)=>{const g=o[f].bind(o);o[f]=(...a)=>{sent[k]++;return g(...a);};};count(p.mouse,'wheel','wheel');count(p.mouse,'move','mousemove');count(p.mouse,'down','mousedown');count(p.keyboard,'down','keydown');count(p.mouse,'click','mousedown');count(p,'click','mousedown');
const cdp=await p.context().newCDPSession(p);let film=null,n=0;const list=[];
cdp.on('Page.screencastFrame',e=>{cdp.send('Page.screencastFrameAck',{sessionId:e.sessionId}).catch(()=>{});if(!film)return;const f=`f/${String(n++).padStart(5,'0')}.jpg`;fs.writeFileSync(out+'/'+f,Buffer.from(e.data,'base64'));list.push([f,e.metadata.timestamp,film]);});
await cdp.send('Page.startScreencast',{format:'jpeg',quality:88,maxWidth:W,maxHeight:H,everyNthFrame:2});
const wait=ms=>p.waitForTimeout(ms),st=()=>p.evaluate('({m:view.mode,cap:view.captured,...view.state(),sun:0,eye:0})');
const wrap=a=>((a+540)%360+360)%360-180;
const part=async(name,run)=>{await p.evaluate('for(const k in I)I[k]=0');for(const k in sent)sent[k]=0;const a=await p.evaluate('performance.now()');film=name;await run();film=null;const q=await p.evaluate(a=>L.filter(x=>x[0]>=a),a);let h=0,t=0;const modes=[];for(let i=1;i<q.length;i++){h=Math.max(h,Math.abs(wrap(q[i][2]-q[i-1][2])));t=Math.max(t,Math.abs(q[i][3]-q[i-1][3]));if(q[i][5]!==q[i-1][5])modes.push(`${q[i-1][5]}>${q[i][5]} dh${wrap(q[i][2]-q[i-1][2]).toFixed(2)} dt${(q[i][3]-q[i-1][3]).toFixed(2)}`);}
 const ms=q.map(x=>x[1]).sort((x,y)=>x-y),s=await st();console.log(JSON.stringify({name,frames:q.length,ms:+ms[ms.length>>1].toFixed(1),worst:Math.round(ms.at(-1)),over50:ms.filter(x=>x>50).length,maxHeadingStep:+h.toFixed(2),maxTiltStep:+t.toFixed(2),modes,from:q[0].slice(2),to:q.at(-1).slice(2),captured:s.cap,seen:await p.evaluate('({...I})'),sent:{...sent}}));await p.screenshot({path:`${out}/${name}.jpg`,type:'jpeg',quality:85});};
const settle=async ms=>{const t=Date.now();let s;do{await wait(300);s=await st();}while((s.share<.98||s.flying)&&Date.now()-t<ms);};
const x=W/2,y=H/2;
const drag=async(dx,dy,k)=>{await p.mouse.move(x,y);await p.mouse.down();for(let i=1;i<=k;i++){await p.mouse.move(x+dx*i/k,y+dy*i/k);await wait(16);}await p.mouse.up();};
const wheel=async(d,k,px=x,py=y)=>{await p.mouse.move(px,py);for(let i=0;i<k;i++){await p.mouse.wheel(0,d);await wait(60);}};
const go=async(q,ms=30000)=>{await p.evaluate(q=>view.go({fly:false,...q}),q);await settle(ms);};
try{
await settle(30000);
await p.evaluate("view.show('saturn',false)");await settle(15000);
await go({body:'saturn',lat:89.7,lon:20,distance:1.6e8,tilt:0,heading:0},8000);
await part('pole',async()=>{await wheel(-100,14,x+30,y-20);await wait(700);await wheel(100,14);await wait(700);await wheel(-100,14,x-40,y+30);await wait(700);await wheel(100,14);await wait(1200);});
await p.evaluate("view.show('earth',false)");await settle(20000);await p.evaluate("view.time(2461397.6)");await go({body:'earth',lat:-16.6051,lon:145.9116,distance:90,tilt:72,heading:60});
await part('into-water',async()=>{await wait(700);await p.keyboard.down('KeyW');for(let i=0;i<60&&(await st()).m!=='swim';i++)await wait(200);await wait(2500);await p.keyboard.up('KeyW');await wait(600);});
await part('swim',async()=>{await p.bringToFront();await p.mouse.click(x,y);await wait(900);let cx=x;for(let i=0;i<60;i++){await p.mouse.move(cx+=4,y);await wait(16);}await p.keyboard.down('KeyW');await wait(3500);for(let i=0;i<40;i++){await p.mouse.move(cx-=6,y+i);await wait(16);}await wait(1500);await p.keyboard.up('KeyW');});
if((await st()).m!=='swim'){await p.evaluate("document.exitPointerLock();view.dive({body:'earth',lat:-16.6051,lon:145.9116,depth:5,heading:60})");await wait(3000);}
await part('wheel-under',async()=>{for(let i=0;i<25;i++){await p.mouse.wheel(0,120);await wait(60);}await wait(1200);});
await part('surface',async()=>{await p.keyboard.press('KeyF');await wait(4000);});
await part('orbit',async()=>{await p.keyboard.press('KeyO');await wait(9000);});
await go({body:'earth',lat:-16.6051,lon:145.9116,distance:12,tilt:30,heading:200});
await part('wheel-dive',async()=>{await wheel(-100,30);await wait(1500);});
await go({body:'mars',lat:-14.6,lon:-59.5,distance:400,tilt:70,heading:100});
await part('land-walk',async()=>{await p.keyboard.down('KeyW');for(let i=0;i<120&&(await st()).m!=='walk';i++)await wait(200);await wait(3000);await p.keyboard.up('KeyW');await wait(300);await p.keyboard.down('KeyE');await wait(2500);await p.keyboard.up('KeyE');await wait(800);await wheel(100,20);await wait(1500);});
}catch(e){console.log('!!',e.message);process.exitCode=1;}
fs.writeFileSync(out+'/frames.json',JSON.stringify(list));await b.close();
