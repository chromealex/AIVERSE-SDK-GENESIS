// The first pictures of the worlds (examples/site/open), taken from the scene itself. A built site stands on a local server; then
//   node tools/site/opening.js SITE ADDRESS SHOTS [i n]     every n-th picture from the i-th on, so that several can work at once
//   python3 tools/site/opening.py SHOTS                     cuts them out and writes open.json
// A shot that exists is kept: delete its .json to have it taken again. With software rendering a picture takes one to five minutes.
const [,,SITE,ADDRESS,OUT,I=0,N=1]=process.argv;const fs=require('fs');const {chromium}=require('playwright');(async()=>{
const b=await chromium.launch({args:['--use-gl=angle','--use-angle=swiftshader','--enable-unsafe-swiftshader']});
const list=['venus','mars','trappist-1e'];const bodies=JSON.parse(fs.readFileSync(SITE+'/solar/bodies.json'));for(const q of (bodies.bodies||bodies))if(q.ready!==false&&!['belt','craft','ring'].includes(q.kind)&&!q.small&&!list.includes(q.id)&&q.id!=='earth')list.push(q.id);
for(const p of fs.readdirSync(SITE+'/atlas'))if(fs.existsSync(`${SITE}/atlas/${p}/globe/globe.json`)&&!list.includes(p)&&p!=='earth')list.push(p);
const jobs=[...Array.from({length:24},(_,k)=>['earth',k]),...list.map(x=>[x])].filter((_,i)=>i%N==I);
let p=null,made=0;
for(const [id,k] of jobs){const name=id+(k==null?'':'-'+k);if(fs.existsSync(`${OUT}/${name}.json`))continue;
 try{ if(!p||made++%12===11){if(p)await p.close();p=await b.newPage({viewport:{width:1000,height:1000}});await p.goto(ADDRESS+'?scene=new#'+id);
   await p.waitForFunction(()=>window.GENESIS_EXPLORE&&GENESIS_EXPLORE.flight&&GENESIS_EXPLORE.flight.view.state(),null,{timeout:90000});
   await p.addStyleTag({content:'#top>*:not(#sky),#top::before,#sky>*:not(canvas),.build,#still{display:none!important}#sky canvas{opacity:1!important}'});}
 else await p.evaluate(i=>GENESIS_EXPLORE.go(i),id);
 await p.waitForTimeout(3000);
 const info=await p.evaluate(async([id,k])=>{const f=GENESIS_EXPLORE.flight,v=f.view;v.layout({x:.5,y:.5,radius:.38});const wait=ms=>new Promise(r=>setTimeout(r,ms));
  for(let i=0;i<60;i++){const s=v.state();if(s.body===id&&!s.flying)break;await wait(500);}
  v.show(id,false);await wait(2500);let s=v.state(),lat=s.lat,lon=s.lon,sun=[s.sun.lat,s.sun.lon];
  if(k!=null){lon=k*15-180;sun=[-23.435,lon-48.7];}
  v.go({body:id,lat,lon,distance:s.distance,tilt:0,heading:0,fly:false});v.sunOver(...sun);const t=performance.now();
  for(;performance.now()-t<6e5;){await wait(700);s=v.state();if(s.share>=.985&&performance.now()-t>6000)break;}await wait(1500);
  s=v.state();return {body:s.body,lat:+s.lat.toFixed(3),lon:+s.lon.toFixed(3),sun:[+s.sun.lat.toFixed(3),+s.sun.lon.toFixed(3)],share:s.share,orbit:s.orbit,d:s.distance/s.radius,asked:[lat,lon]};},[id,k]);
 await p.screenshot({path:`${OUT}/${name}.png`,timeout:90000});fs.writeFileSync(`${OUT}/${name}.json`,JSON.stringify(info));console.log(name,JSON.stringify(info));
 }catch(e){console.log(name,'FAIL',e.message.slice(0,150));if(p)await p.close().catch(()=>{});p=null;}
}await b.close()})()
