// Pictures of the Moon's ground on the main screen, from 10 m down to 1 cm, in the lunar demo and in the spare viewer
// (orbit.js, shown while the demo loads or when it cannot start). Prints when each height was ready and how long the
// staged model uploads took.
//
//   node tools/bench/moon_ground.mjs --url http://127.0.0.1:8123/ --out shots [--spare] [--query moon-gfx=webgl2] [--at 4.24,10.77;70.18,3.0]
import {createRequire} from "node:module";
import fs from "node:fs";
const arg=(k,d)=>{const i=process.argv.indexOf("--"+k);return i<0?d:process.argv[i+1]&&!process.argv[i+1].startsWith("--")?process.argv[i+1]:true;};
const {chromium}=createRequire(process.env.PLAYWRIGHT||import.meta.url)("playwright");
const out=arg("out","moon-ground"),spare=!!arg("spare",false),wait=+arg("wait",60)*1000,[w,h]=arg("size","1728x1000").split("x").map(Number);
const spots=arg("at","4.240777,10.77648;70.184976,3.003263").split(";").map(x=>x.split(",").map(Number)),heights=arg("heights","10,2,.5,.1,.04,.01").split(",").map(Number);
fs.mkdirSync(out,{recursive:true});
const args=process.platform==="darwin"?["--use-angle=metal","--enable-gpu","--enable-unsafe-webgpu"]:["--use-angle=swiftshader","--enable-unsafe-swiftshader"];
const b=await chromium.launch({args,channel:arg("channel",undefined),headless:!arg("headed",false)}),p=await b.newPage({viewport:{width:w,height:h},deviceScaleFactor:+arg("dpr",1)});
p.on("pageerror",e=>console.log("ERROR",e.message));p.on("console",m=>{if(m.type()==="error"&&!/404|Failed to load/.test(m.text()))console.log("console",m.text().slice(0,300));});
if(spare)await p.route(u=>/\/moon\/$/.test(u.pathname),r=>r.abort());   // the page of the demo, not solar/moon/
const t0=Date.now(),log=(...x)=>console.log(((Date.now()-t0)/1000).toFixed(1).padStart(6),...x),state=()=>p.evaluate(()=>{const v=GENESIS_EXPLORE.view;return v&&v.state?v.state():null;});
await p.goto(arg("url","http://127.0.0.1:8123/")+(arg("query","")?"?"+arg("query",""):"")+"#moon");
if(spare)await p.waitForFunction(()=>window.GENESIS_EXPLORE&&GENESIS_EXPLORE.view&&GENESIS_EXPLORE.view.state,null,{timeout:180000});
else await p.waitForFunction(()=>{const f=document.querySelector("iframe");return f&&f.style.opacity==="1";},null,{timeout:300000});
await p.waitForTimeout(3000);log(spare?"spare viewer":"lunar demo","ready");
for(const [lat,lon] of spots){
  for(const distance of heights){
    const from=Date.now();
    await p.evaluate(o=>{GENESIS_EXPLORE.view.go(o);},{lat,lon,distance,hour:9});
    let s,still=0,last="";while(Date.now()-from<wait&&still<3){await p.waitForTimeout(700);s=await state();const k=JSON.stringify(s);still=k===last&&s&&!s.orbit&&Math.abs(Math.log(s.distance/distance))<.3?still+1:0;last=k;}
    await p.waitForTimeout(2500);const file=`${out}/${spare?"spare":"demo"}-${lat.toFixed(1)}-${distance}m.jpg`;await p.screenshot({path:file,quality:88,type:"jpeg",timeout:120000}).catch(e=>log("no picture",e.message.slice(0,80)));
    log(file,s?`${s.lat.toFixed(5)} ${s.lon.toFixed(5)} ${s.distance.toPrecision(3)} m`:"no state",`${((Date.now()-from)/1000).toFixed(1)} s`);
  }
}
if(!spare)log("steps",JSON.stringify(await p.evaluate(()=>document.querySelector("iframe").contentWindow.Module.craftTimes||null)));
await b.close();
