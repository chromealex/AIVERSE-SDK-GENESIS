// Frames and speeds of Jupiter and Saturn in the common scene, in the real Chrome: node giants_scene.mjs PORT OUT
import {createRequire} from 'module';const require=createRequire(process.cwd()+'/');
let chromium;for(const m of ['playwright','playwright-core'])try{chromium=require(m).chromium;if(chromium)break;}catch{}
const port=process.argv[2],out=process.argv[3];
const b=await chromium.launch({channel:'chrome',headless:false,args:['--window-size=1600,1000','--disable-backgrounding-occluded-windows','--disable-renderer-backgrounding']});
const p=await b.newPage({viewport:{width:1600,height:900},deviceScaleFactor:2});
p.on('console',m=>{const t=m.text();if(!/GL Driver|404/.test(t))console.log('>',t.slice(0,300));});p.on('pageerror',e=>console.log('!',e.message));
await p.goto(`http://127.0.0.1:${port}/index.html?body=saturn`);await p.waitForFunction('window.view',null,{timeout:60000});
await p.evaluate(()=>{window.lap=(s)=>new Promise(r=>{const t=[],e=performance.now()+s*1000;let l=performance.now();const f=n=>{t.push(n-l);l=n;n<e?requestAnimationFrame(f):(t.sort((a,b)=>a-b),r({n:t.length,mid:+t[t.length>>1].toFixed(1),p95:+t[t.length*.95|0].toFixed(1),max:+t.at(-1).toFixed(0)}));};requestAnimationFrame(f);});});
const say=(n,f)=>console.log(JSON.stringify({place:n,...f}));
const spin=`(async()=>{const i=setInterval(()=>view.turn(2,0),16);const r=await lap(4);clearInterval(i);return r;})()`;
const shot=n=>p.screenshot({path:`${out}/${n}.jpg`,type:'jpeg',quality:88,scale:'css'});
for(const body of ['saturn','jupiter']){
  await p.evaluate(`view.show('${body}',false)`);await p.waitForTimeout(7000);await shot(body+'-far');say(body+' far',await p.evaluate(spin));
  const sun=await p.evaluate('view.state().sun'), lat=body==='saturn'?-14:-48, lon=sun.lon-72;
  await p.evaluate(`view.go({body:'${body}',lat:${lat},lon:${lon+40},distance:3e7,tilt:0})`);await p.waitForTimeout(4000);await shot(body+'-30000');say(body+' 30000 km',await p.evaluate(spin));
  await p.evaluate(`view.go({body:'${body}',lat:${lat},lon:${lon},distance:3e6,tilt:0})`);await p.waitForTimeout(4000);
  for(const [h,look] of [[6e5,60],[1e5,80],[7.4e4,82],[3e4,84],[-1e4,88],[-1.2e5,88],[-1e6,88],[-5e6,70],[-1.55e7,70],[-3.05e7,70],[-5e7,70]]){await p.evaluate(`view.sink(${h},${look},false)`);await p.waitForTimeout(2500);const f=await p.evaluate(spin);await p.waitForTimeout(1200);say(`${body} ${h/1000} km`,{...f,...await p.evaluate("(()=>{const d=view.depth;return d&&{bar:+(d.pressurePa/1e5).toPrecision(3),c:Math.round(d.temperatureC)}})()"),lost:await p.evaluate('view.lost')});
    for(let k=0;k<(h>0?4:1);k++){await shot(`${body}${h/1000}-${k}`);await p.evaluate('for(let i=0;i<30;i++)view.turn(10,0)');await p.waitForTimeout(1500);}}
}
for(const id of ['eps-eri-b','hd-209458-b','bet-pic-b']){      // giants of other stars, computed
  await p.evaluate(`view.show('${id}',false)`);await p.waitForFunction(`view.state().body==='${id}'`,null,{timeout:60000});await p.waitForTimeout(6000);await shot(id+'-far');say(id+' far',await p.evaluate(spin));
  await p.evaluate(`view.sink(${id==='hd-209458-b'?1.3e6:1.1e5},80,false)`);await p.waitForTimeout(4000);await shot(id+'-clouds');say(id+' clouds',await p.evaluate(spin));
}
await b.close();
