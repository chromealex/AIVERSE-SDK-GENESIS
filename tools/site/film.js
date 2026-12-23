// The pictures of the strip of the atlas (examples/site/film), taken from the scene itself, and with them the check that every
// place somebody can fly to is lit. A built site stands on a local server; then
//   node tools/site/film.js ADDRESS SHOTS [i n] [world,world]     every n-th world from the i-th on, so that several can work at once
//   python3 tools/site/film.py SHOTS                              cuts them for the page, writes film.json, names the dark ones
// A shot that exists is kept: delete its .json to have it taken again.
const [,,ADDRESS,OUT,I=0,N=1,ONLY='']=process.argv;const fs=require('fs');const {chromium}=require('playwright');(async()=>{
fs.mkdirSync(OUT,{recursive:true});const b=await chromium.launch({args:['--use-gl=angle','--use-angle=swiftshader','--enable-unsafe-swiftshader']});
let p=null,made=0;
const start=async()=>{if(p)await p.close().catch(()=>{});p=await b.newPage({viewport:{width:576,height:400},reducedMotion:'reduce'});await p.goto(ADDRESS+'?scene=new#atlas/moon');
  await p.waitForFunction(()=>window.GENESIS_EXPLORE&&GENESIS_EXPLORE.flight&&GENESIS_EXPLORE.flight.view.state()&&document.querySelector('.film button'),null,{timeout:120000});};
await start();
const worlds=(await p.evaluate(async()=>{const told=await(await fetch('stories/ru.json')).json();return GENESIS_EXPLORE.worlds.filter(w=>(told[w.id]||told[w.like]||(w.highlights||[]).length)&&((w.solar||w.atlas)&&!w.cat&&!w.kids&&!['star','belt','craft','hole'].includes(w.kind)||w.id==='sun')).map(w=>w.id);})).filter((w,i)=>ONLY?ONLY.split(',').includes(w):i%N==I);console.log(worlds.length,'worlds');
for(const w of worlds){try{
  if(made>14){made=0;await start();}
  await p.evaluate(async w=>{const X=GENESIS_EXPLORE;for(const s of document.querySelectorAll('#film-tool'))s.remove();await X.go(w);X.tab(true);for(let i=0;i<80;i++){await new Promise(r=>setTimeout(r,250));const s=X.flight.view.state();if(s.body===w&&!s.flying&&document.querySelector('.film button'))break;}await new Promise(r=>setTimeout(r,600));},w);
  const jobs=await p.evaluate(w=>[...document.querySelectorAll('.film [data-at]')].map(e=>{const s=document.getElementById(e.dataset.to),f=s.querySelector('.flyto'),i=f&&f.dataset.place,h=i!=null?GENESIS_EXPLORE.worlds.find(x=>x.id===w).highlights[i]:null;return {part:e.dataset.to,at:e.dataset.at,go:h&&h.go||null,dive:!!(h&&h.dive),button:!!f};}),w);
  if(jobs.every(j=>fs.existsSync(`${OUT}/${w}-${j.part}.json`)))continue;
  await p.evaluate(()=>{GENESIS_EXPLORE.tab(false);const s=document.createElement('style');s.id='film-tool';s.textContent='#top>*:not(#sky),#top::before,#sky>*:not(canvas),.build,#still{display:none!important}#sky canvas{opacity:1!important}';document.head.append(s);});
  for(const j of jobs){const name=`${OUT}/${w}-${j.part}`;if(fs.existsSync(name+'.json'))continue;made++;
    const got=await p.evaluate(async j=>{const f=GENESIS_EXPLORE.flight,v=f.view,wait=ms=>new Promise(r=>setTimeout(r,ms));v.layout({x:.5,y:.5,radius:.38});v.home();await wait(300);v.sunOver(null);await wait(200);
      const [lat,lon,km]=j.at.split(',').map(Number);if(j.dive){f.go({lat:12,lon,distance:km*1e3,hour:11});await wait(800);f.dive();}else if(j.go)f.go(j.go);else f.go({lat,lon,distance:km*1e3,hour:11});
      const t=performance.now();let s;do{await wait(700);s=v.state();}while(performance.now()-t<70000&&(performance.now()-t<(j.dive||j.go?9000:3500)||s.share<.88));
      s=v.state();const R=Math.PI/180,high=s.sun?90-Math.acos(Math.min(1,Math.sin(s.lat*R)*Math.sin(s.sun.lat*R)+Math.cos(s.lat*R)*Math.cos(s.sun.lat*R)*Math.cos((s.lon-s.sun.lon)*R)))/R:90;
      return {high:+high.toFixed(1),lat:+s.lat.toFixed(2),lon:+s.lon.toFixed(2),distance:s.distance,tilt:s.tilt,share:s.share,sun:s.sun&&[s.sun.lat,s.sun.lon,s.sun.real],polar:!!f.polar};},j);
    await p.screenshot({path:name+'.png',timeout:90000});fs.writeFileSync(name+'.json',JSON.stringify({world:w,...j,...got}));console.log(w,j.part,got.high,got.share.toFixed(2));}
}catch(e){console.log(w,'FAIL',e.message.slice(0,200));await start().catch(e=>console.log('no page',e.message.slice(0,100)));}}
await b.close();console.log('done');})().catch(e=>{console.log(e);process.exit(1);});
