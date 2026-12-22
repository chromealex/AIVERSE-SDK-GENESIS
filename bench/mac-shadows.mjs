// node mac-shadows.mjs PORT OUT: nested shadow maps against the virtual ones in real Chrome, 1920x1080. The same page, switched in turn. JSON lines.
import {createRequire} from 'module';import os from 'os';const require=createRequire(process.cwd()+'/');
let chromium;for(const m of ['playwright','playwright-core','puppeteer-core'])try{chromium=require(m).chromium;if(chromium)break;}catch{}
const [,,port,out]=process.argv;
const b=await chromium.launch({channel:'chrome',headless:false,args:['--window-size=1920,1200','--disable-backgrounding-occluded-windows','--disable-renderer-backgrounding','--disable-gpu-vsync','--disable-frame-rate-limit']});
const p=await b.newPage({viewport:{width:1920,height:1080},deviceScaleFactor:1});const seen={};
p.on('console',m=>{const t=m.text().slice(0,260);if(/GL Driver|404/.test(t))return;seen[t]=(seen[t]||0)+1;if(seen[t]<3)console.log('>',t);});p.on('pageerror',e=>console.log('!',e.message));
await p.goto(`http://127.0.0.1:${port}/index.html`);await p.waitForFunction('window.view',null,{timeout:60000});await p.addStyleTag({content:'nav,.box,output,#names,#flight{display:none!important}'});
await p.evaluate(()=>{window.F=[];let l=performance.now();const f=n=>{F.push([n,n-l]);l=n;if(F.length>90000)F.splice(0,30000);requestAnimationFrame(f)};requestAnimationFrame(f);
 window.pages=n=>JSON.parse(Module.UTF8ToString(Module._world_pages(n)));
 window.lap=async(s,go)=>{const a=performance.now(),k=[];const i=setInterval(go,16),j=setInterval(()=>k.push(pages(-1)),100);await new Promise(r=>setTimeout(r,s*1000));clearInterval(i);clearInterval(j);
  const t=F.filter(x=>x[0]>=a).map(x=>x[1]).sort((x,y)=>x-y),q=c=>+(t[Math.min(t.length-1,t.length*c|0)]||0).toFixed(1),m=w=>+(k.reduce((s,x)=>s+(x[w]||0),0)/k.length).toFixed(1);
  return{n:t.length,mid:q(.5),p95:q(.95),max:q(1),pages:k[0].mb?{wanted:m('wanted'),drawn:m('drawn'),calls:m('calls'),missing:m('missing'),moving:m('moving'),coarser:m('coarser'),mb:k[0].mb}:null}};});
const still='()=>view.wheel(0)',turn='()=>view.turn(.8,0)';
for(const [n,lat,lon,d,t,h] of [['forest55',46.9999,8.4991,75,62,200],['forest127',46.9999,8.4991,260,80,150],['ground2',47,8.5,3,80,200],['mara',-2.65,37.26,4,80,60],['paris',48.8566,2.3535,60,75,20],['high700',47,8.5,1500,65,200]])try{
 await p.evaluate(`pages(0);view.time(${lat<0?2461210.79:2461210.79}).go({body:'earth',lat:${lat},lon:${lon},distance:${d},tilt:${t},heading:${h},fly:false})`);
 const z=Date.now();let s;do{await p.waitForTimeout(300);s=await p.evaluate('({share:view.state().share,flying:view.state().flying,alt:view.state().altitude})');}while((s.share<.98||s.flying)&&Date.now()-z<45000);
 for(const [w,on] of [['nested',0],['virtual',1],['nested',0],['virtual',1]]){
  await p.evaluate(`pages(${on})`);await p.waitForTimeout(1500);if(!seen[n+w]){seen[n+w]=1;await p.screenshot({path:`${out}/${n}-${w}.jpg`,type:'jpeg',quality:88});}
  for(const [g,f] of [['still',still],['turn',turn]])console.log(JSON.stringify({place:n,maps:w,move:g,alt:+s.alt.toFixed(1),share:+s.share.toFixed(2),load:+os.loadavg()[0].toFixed(0),...await p.evaluate(`lap(4,${f})`)}));
  await p.evaluate(`view.go({heading:${h},fly:false})`);
 }}catch(e){console.log(n,'failed',e.message.slice(0,200))}
await b.close();
