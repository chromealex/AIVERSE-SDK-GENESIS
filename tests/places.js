// The names of the finest places of a planet (wonders() of examples/site/explore.js) belong to its ground: once the planet is changed in «Собрать свою систему»
// a volcano of before is nowhere, and its name may not stand over a wood. The lines of the page itself are run here with a scene that only answers.
//   node tests/places.js
'use strict';
const fs=require('fs'),path=require('path'),src=fs.readFileSync(path.join(__dirname,'../examples/site/explore.js'),'utf8'),bad=[],check=(ok,what)=>{if(!ok)bad.push(what);};
const from=src.indexOf('async function wonders('),to=src.indexOf('function places(w){');if(from<0||to<from){console.error('explore.js: the places are not found');process.exit(1);}
const tick=()=>new Promise(ok=>setTimeout(ok));
function page(){
  const st={soil:'a',asked:0,pins:[],hold:null,fire:true};
  const wonders=new Function('st','w',`const VISTAS={cone:['cone','']},volcano=v=>[v.fire?'Действующий вулкан':'Потухший вулкан',''],ground=x=>x,now=w,landed=w,$=()=>null,places=()=>{},say=()=>{},
    pins=w=>st.pins.push((w.highlights||[]).map(h=>h.title+' '+h.lat).join()),addEventListener=()=>{},scene={view:{soil:()=>st.soil,vistas:async()=>{st.asked++;const s=st.soil,fire=st.fire;if(st.hold)await st.hold;return s==='none'?[]:[{kind:'cone',fire:+fire,heat:fire?96:9,lat:s==='a'?1:2,lon:0,...(fire?{lake:[s==='a'?1:2,0,90]}:{})}];}}};
    ${src.slice(from,to)}
    return wonders;`);
  return st.make=w=>wonders(st,w),st;
}
(async()=>{
  {const p=page(),w={id:'my-p1',set:'mine'},go=p.make(w);await go(w);check(p.pins.at(-1)==='Действующий вулкан 1,Озеро лавы 1','the first ground: '+p.pins);
    await go(w);check(p.asked===1,'the same ground is asked once: '+p.asked);
    p.soil='b';const run=go(w);check(p.pins.at(-1)==='','names of the old ground go at once: '+p.pins);await run;check(p.pins.at(-1)==='Действующий вулкан 2,Озеро лавы 2','the second ground: '+p.pins);
    p.soil='c';p.fire=false;await go(w);check(p.pins.at(-1)==='Потухший вулкан 2','a planet that has cooled has no lake of lava: '+p.pins);
    p.soil='none';await go(w);check(p.pins.at(-1)===''&&!w.highlights.length,'no places at all: '+p.pins);}
  {const p=page(),w={id:'my-p1',set:'mine'},go=p.make(w);let free;p.hold=new Promise(ok=>{free=ok;});const run=go(w);p.soil='b';await tick();free();p.hold=null;await run;check(p.pins.join('|')==='Действующий вулкан 2,Озеро лавы 2','changed while the places were looked for: '+p.pins.join('|'));}
  {const p=page(),w={id:'io',highlights:[{title:'Локи',lat:12}]};await p.make(w)(w);check(p.asked===0&&w.highlights.length===1,'places written by hand stay');}
  if(bad.length){console.error(bad.join('\n'));process.exit(1);}console.log('places: the names go with the ground they were on');
})().catch(e=>{console.error(e);process.exit(1);});
