// node tools/world/through.mjs PORT [LAT LON]: through the surface of the sea and back by the wheel, a trackpad and the keys, at three looks (docs/world-viewer.md).
// For every way a line: heights, the whole range of tilt and heading, which must be none, and the farthest step against the way. Run it where playwright is found;
// the page is a build of examples/world with solar/ and atlas/ beside it; in the cloud with QUERY='&heights=0&globes=atlas/'.
import {createRequire} from 'module';const require=createRequire(process.cwd()+'/');const {chromium}=require('playwright');
const [,,port,lat=30,lon=-40]=process.argv,b=await chromium.launch(process.env.QUERY?{args:['--use-gl=angle','--use-angle=swiftshader','--enable-unsafe-swiftshader','--ignore-gpu-blocklist']}:{channel:'chrome',headless:false});
const p=await b.newPage({viewport:{width:+process.env.W||1280,height:+process.env.H||720}});await p.goto(`http://127.0.0.1:${port}/index.html?instant=1${process.env.QUERY||''}`);await p.waitForFunction('window.view',null,{timeout:200000});
await p.addStyleTag({content:'nav,.box,output,button{display:none!important}'});
await p.evaluate(()=>{window.L=[];const f=()=>{const s=view.state();L.push([s.altitude,s.tilt,s.heading,view.mode]);requestAnimationFrame(f);};f();});
const frames=n=>p.evaluate(n=>new Promise(r=>{const f=()=>n--?requestAnimationFrame(f):r();f();}),n);let bad=0;
const part=async(name,test,act,before=async()=>{},after=async()=>{})=>{
  const a=await p.evaluate('L.length');await before();let there=false;for(let i=0;i<900&&!there;i++){await act();await frames(1);there=await p.evaluate(test);}await after();await frames(8);
  const q=await p.evaluate(a=>L.slice(a),a),of=k=>{const v=q.map(x=>x[k]);return Math.max(...v)-Math.min(...v);},s=Math.sign(q.at(-1)[0]-q[0][0]);let back=0;for(let i=1;i<q.length;i++)back=Math.max(back,(q[i-1][0]-q[i][0])*s);
  const ok=there&&of(1)<.05&&of(2)<.05&&back<.5;bad+=!ok;console.log(ok?'ok  ':'FAIL',name,`${q[0][0].toFixed(1)} -> ${q.at(-1)[0].toFixed(1)} m, ${q.length} frames, tilt ${of(1).toFixed(3)}, heading ${of(2).toFixed(3)}, back ${back.toFixed(2)} m`,[...new Set(q.map(x=>x[3]))].join(' '));};
const under='!!view.under&&view.under.depthM>3',over='!view.under&&view.state().altitude>8',keys=(...k)=>[async()=>{for(const x of k)await p.keyboard.down(x);},async()=>{for(const x of k)await p.keyboard.up(x);}];
for(const tilt of [20,60,84]){
  await p.evaluate(o=>view.go({body:'earth',fly:false,heading:40,distance:120,...o}),{lat:+lat,lon:+lon,tilt});await p.waitForTimeout(+process.env.REST||15000);await p.mouse.move(400,300);const n=tilt+' deg, ';
  await part(n+'wheel in',under,()=>p.mouse.wheel(0,-100));await part(n+'wheel out',over,()=>p.mouse.wheel(0,100));
  await part(n+'trackpad in',under,async()=>{for(let i=0;i<4;i++)await p.mouse.wheel(0,-14);});await part(n+'S',over,()=>{},...keys('KeyS'));
  await part(n+'W',under,()=>{},...keys('KeyW'));await part(n+'Shift S',over,()=>{},...keys('ShiftLeft','KeyS'));
}
await b.close();process.exitCode=bad?1:0;
