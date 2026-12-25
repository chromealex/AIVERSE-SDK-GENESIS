// The arc of the site and the scene name the same things: for every body, whatever solar.js and craft.js put a name on
// stands on the arc (or on the wheel of planets) and opens from there, and nothing on the arc leads nowhere.
//   node tests/site_arc.js
'use strict';
const fs=require('fs'),path=require('path'),root=path.join(__dirname,'..'),json=p=>JSON.parse(fs.readFileSync(path.join(root,p),'utf8')),make=require('../examples/site/arc.js');
const bodies=json('examples/solar/bodies.json'),orbits=json('examples/solar/orbits.json'),index=json('examples/craft/index.json'),fail=[];
const T=Object.assign(t=>t,{code:'ru'}),NEAR=/^(eros|itokawa|ryugu|bennu|toutatis|didymos|torifune|kamooalewa|oumuamua|borisov|atlas-3i)$/;
// The worlds of the page, with the parents explore.js gives them.
const worlds=[...(bodies.bodies||bodies),...json('examples/solar/moons.json').bodies].filter(b=>b.ready!==false).map(b=>({id:b.id,title:b.name.ru,kind:b.kind,set:'solar',radiusKm:(b.facts||{}).radiusKm,
  parent:(b.parent==='sun'?b.kind==='craft'?'earth':null:b.parent)||(NEAR.test(b.id)?'sun':b.kind==='comet'?'comets':b.id==='arrokoth'||b.small&&b.kind==='asteroid'?'kuiper-belt':b.kind==='asteroid'?'main-belt':null)}));
const byId=id=>worlds.find(w=>w.id===id),wheel=id=>{const w=byId(id);return !!w&&!w.parent;},top=w=>{while(w.parent&&byId(w.parent))w=byId(w.parent);return w;};
for(const id of ['venus','earth','mars'])if(!byId(id))worlds.push({id,title:id,kind:'planet',set:'solar',radiusKm:6000,parent:null});   // these come from the atlas
// The craft of the daily feed: host and ids, as tools/solar/live.py asks for them.
const live={},py=fs.readFileSync(path.join(root,'tools/solar/live.py'),'utf8');
live.earth=[...py.match(/^EARTH = \{(.*)\}/m)[1].matchAll(/: \("([^"]+)"/g)].map(m=>m[1]);
for(const m of py.match(/^CRAFT = \[([\s\S]*?)^\]/m)[1].matchAll(/\("([a-z]+)", "500@\d+"([\s\S]*?)\]\)/g))live[m[1]]=[...m[2].matchAll(/\(-?\d+, "([^"]+)"/g)].map(x=>x[1]);
if(!live.mars||!live.mars.includes('hope')||live.sun.length<10)fail.push('live.py: the table of craft was not read');
const arc=make({worlds,T,main:wheel,orbits,names:{},icons:{rock:'rock',craft:'craft'}});let checked=0,items=0;
for(const id of new Set([...Object.keys(orbits.hosts),...Object.keys(live),...Object.keys(index)])){
  const b=byId(id);if(!b){fail.push(id+': no such world');continue;}const h=top(b),cards={};for(const i of [h.id,id])if(index[i])cards[i]=json(`examples/craft/${i}.json`).craft;
  const rows=[...(orbits.hosts[id]||[]).filter(r=>!(live[id]||[]).includes(r[0])).map(r=>({id:r[0],name:r[1],kind:r[13]})),...(live[id]||[]).map(i=>({id:i,name:i,kind:'craft'}))];
  const q={focus:b===h?null:b,cards,rows,at:id},all=arc.list(h,{...q,open:true}),shut=arc.list(h,q);
  // the scene -> the arc: moons, planets and craft of solar.js, marks of craft.js
  for(const r of [...rows,...(cards[id]||[])]){checked++;if(!wheel(r.id)&&!arc.find(all,r.live||r.id)&&!arc.find(all,r.id))fail.push(`${id}: "${r.id}" has a name in the scene and is not on the arc`);}
  // the arc -> the scene
  const ids=all.map(x=>x.id);items+=ids.length;for(const x of new Set(ids))if(ids.filter(y=>y===x).length>1)fail.push(`${id}: "${x}" stands on the arc twice`);
  for(const x of all)if(x.kind==='moon'&&x.tiny)fail.push(`${id}: the moon "${x.id}" is only a dot, not a body: run tools/solar/moons.py`);
  for(const x of all){if(!x.title)fail.push(`${id}: "${x.id}" has no name`);const ok=byId(x.id)||x.swarm||x.group||x.card&&(rows.some(r=>r.id===x.card)||Object.values(cards).some(l=>l.some(c=>c.id===x.card)))||(orbits.hosts[x.parent]||[]).some(r=>r[0]===x.id);if(!ok)fail.push(`${id}: "${x.id}" on the arc opens nothing`);}
  // a folded group unfolds with the chosen item in it, and the items stay the same objects
  for(const x of all)if(!x.group){const l=arc.list(h,{...q,chosen:x.id});if(!l.includes(x)){fail.push(`${id}: "${x.id}" is lost when it is chosen`);break;}}
  if(id==='mars'){for(const i of ['mro','mars-express','tgo','hope','mars-odyssey'])if(!shut.some(x=>x.id===i))fail.push(`mars: ${i} is hidden in a group though it flies there now`);console.log('Mars: '+shut.map(x=>x.title).join(', '));}
}
// A world that is not on the wheel of planets shows its moons right after itself, and they stay when one of them is chosen.
for(const [id,moon] of [['didymos','dimorphos'],['ida','dactyl']])for(const at of [id,moon]){const l=arc.list(top(byId(id)),{focus:byId(at),chosen:at,at}).map(x=>x.id);
  if(l.indexOf(moon)<0||l.indexOf(moon)!==l.indexOf(id)+1)fail.push(`${at} is chosen: "${moon}" does not stand after "${id}"`);}
for(const id of ['orcus','haumea','quaoar','makemake','gonggong','eris'])if(!wheel(id)||arc.list(byId(id),{}).length!==orbits.hosts[id].length)fail.push(`${id}: not on the wheel, or without its moons`);
if(fail.length){console.error(fail.slice(0,40).join('\n'));process.exit(1);}
console.log(`${checked} names of the scene stand on the arcs, ${items} items of the arcs open`);
