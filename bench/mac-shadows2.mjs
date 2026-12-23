// node mac-shadows2.mjs PORT OUT chrome|webkit: nested shadow maps against the virtual ones, 1920x1080. The same page, switched in turn. JSON lines.
import {createRequire} from 'module';import os from 'os';const require=createRequire(process.cwd()+'/');
let pw;for(const m of ['playwright','playwright-core'])try{pw=require(m);if(pw.chromium)break;}catch{}
const [,,port,out,kind='chrome']=process.argv;
const b=kind==='webkit'?await pw.webkit.launch({headless:false}):await pw.chromium.launch({channel:'chrome',headless:false,args:['--window-size=1920,1200','--disable-backgrounding-occluded-windows','--disable-renderer-backgrounding','--disable-gpu-vsync','--disable-frame-rate-limit']});
const p=await b.newPage({viewport:{width:1920,height:1080},deviceScaleFactor:1});const seen={};
p.on('console',m=>{const t=m.text().slice(0,260);if(/GL Driver|404|READ-usage/.test(t))return;seen[t]=(seen[t]||0)+1;if(seen[t]<3)console.log('>',t);});p.on('pageerror',e=>console.log('!',e.message));
await p.goto(`http://127.0.0.1:${port}/index.html?pages=1`);await p.waitForFunction('window.view',null,{timeout:60000});await p.addStyleTag({content:'nav,.box,output,#names,#flight{display:none!important}'});
await p.evaluate(()=>{window.F=[];let l=performance.now();const f=n=>{F.push([n,n-l]);l=n;if(F.length>90000)F.splice(0,30000);requestAnimationFrame(f)};requestAnimationFrame(f);
 window.pages=n=>JSON.parse(Module.UTF8ToString(Module._world_pages(n)));
 window.lap=async(s,go)=>{const a=performance.now(),k=[];const i=setInterval(go,16),j=setInterval(()=>k.push(pages(-1)),100);await new Promise(r=>setTimeout(r,s*1000));clearInterval(i);clearInterval(j);
  const t=F.filter(x=>x[0]>=a).map(x=>x[1]).sort((x,y)=>x-y),q=c=>+(t[Math.min(t.length-1,t.length*c|0)]||0).toFixed(1),m=w=>+(k.reduce((s,x)=>s+(x[w]||0),0)/k.length).toFixed(1);
  return{n:t.length,mid:q(.5),p95:q(.95),max:q(1),pages:k[0].mb?{wanted:m('wanted'),drawn:m('drawn'),calls:m('calls'),missing:m('missing'),moving:m('moving'),coarser:m('coarser'),mb:k[0].mb}:null}};});
const still='()=>view.wheel(0)',turn='()=>view.turn(.8,0)';
for(const [n,body,lat,lon,d,t,h] of [['forest55','earth',46.9999,8.4991,75,62,200],['ground2','earth',47,8.5,3,80,200],['forest127','earth',46.9999,8.4991,260,80,150],['mara','earth',-2.65,37.26,4,80,60],['slab','mars',27.431162,-57.843946,6,55,0],['high700','earth',47,8.5,1500,65,200]])try{
 await p.evaluate(`pages(0);view.time(2461210.79);${body==='mars'?"view.sunOver(20,-90);":'view.sunOver(null);'}view.go({body:'${body}',lat:${lat},lon:${lon},distance:${d},tilt:${t},heading:${h},fly:false})`);
 const z=Date.now();let s;do{await p.waitForTimeout(300);s=await p.evaluate('({share:view.state().share,flying:view.state().flying,alt:view.state().altitude})');}while((s.share<.98||s.flying)&&Date.now()-z<45000);
 for(const [w,on] of [['nested',0],['virtual',1],['nested',0],['virtual',1]]){
  await p.evaluate(`pages(${on})`);await p.waitForTimeout(1500);if(!seen[n+w]){seen[n+w]=1;await p.screenshot({path:`${out}/${kind}-${n}-${w}.jpg`,type:'jpeg',quality:88});}
  for(const [g,f] of [['still',still],['turn',turn]])console.log(JSON.stringify({kind,place:n,maps:w,move:g,alt:+s.alt.toFixed(1),share:+s.share.toFixed(2),load:+os.loadavg()[0].toFixed(0),...await p.evaluate(`lap(4,${f})`)}));
  await p.evaluate(`view.go({heading:${h},fly:false})`);
 }}catch(e){console.log(n,'failed',e.message.slice(0,200))}
await b.close();
