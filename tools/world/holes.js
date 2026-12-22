// holes.js: quick ways down with a cold load; counts sights that fall through the ground on every frame (view.holes()). There must be none.
// SITE=built examples/world CASES='[["name","mars",43.73,40.86,"wheel"]]' node tools/world/holes.js    ways: wheel, go, dive, turn; SLOW=ms delays every file
const {chromium}=require('playwright');const http=require('http'),fs=require('fs'),path=require('path');const root=process.env.SITE,T={'.js':'text/javascript','.wasm':'application/wasm','.html':'text/html','.json':'application/json','.jpg':'image/jpeg','.png':'image/png'};
const slow=+(process.env.SLOW||0);
http.createServer((q,r)=>setTimeout(()=>fs.readFile(path.join(root,decodeURIComponent(q.url.split('?')[0])),(e,d)=>{if(e){r.writeHead(404);return r.end();}r.writeHead(200,{'content-type':T[path.extname(q.url.split('?')[0])]||'application/octet-stream'});r.end(d);}),slow)).listen(0,async function(){
const b=await chromium.launch({args:['--use-gl=angle','--use-angle=swiftshader','--enable-unsafe-swiftshader','--ignore-gpu-blocklist']});
for(const [n,body,lat,lon,way] of JSON.parse(process.env.CASES)){const p=await b.newPage({viewport:{width:240,height:150}});p.on('pageerror',e=>console.log('!',e.message));p.on('console',m=>/holes|rror/.test(m.text())&&console.log(m.text().slice(0,200)));
await p.goto(`http://localhost:${this.address().port}/index.html?instant=1&heights=0`);await p.waitForFunction('window.view',null,{timeout:90000});
for(const l of (process.env.OFF||'clouds,stones,forest,fauna,craft,traffic,cities,undersea,swarm').split(',').filter(Boolean))await p.evaluate(`view.layer('${l}',0)`);
const o=await p.evaluate(async([body,lat,lon,way,ms])=>{const v=view,r={frames:0,bad:0,most:0,at:null,tiles:0};v.go({body,lat,lon,distance:way==='wheel'?3e6:way==='dive'?2e5:5e5,tilt:15,heading:20},false);
const until=Date.now()+90000;while(Date.now()<until&&!v.state().tiles)await new Promise(q=>setTimeout(q,50));if(way==='dive')v.dive({lat,lon,depth:1e5,look:-40});
const t=Date.now();let f=-1,k=0;while(Date.now()-t<ms){await new Promise(q=>requestAnimationFrame(q));const s=v.state(),low=v.under?0:s.distance;k++;
if(way==='wheel'&&low>12)v.wheel(low>3e4?-.35:-.12);if(way==='go'&&k===4)v.go({lat,lon,distance:30,tilt:70,heading:20},false);
if(way==='dive'&&v.under&&k%2)v.stroke(1,.3,true);if(way==='turn'){if(k===4)v.go({lat,lon,distance:40,tilt:75,heading:0},false);if(k>4&&k%6===0)v.go({lat,lon,distance:40,tilt:75,heading:k*9%360},false);}
if(way==='wheel'&&low<=30&&k%5===0)v.go({lat:s.lat,lon:s.lon,distance:s.distance,tilt:65,heading:(s.heading+35)%360},false);
if(s.frames===f)continue;f=s.frames;const h=v.holes();r.frames++;r.tiles=Math.max(r.tiles,s.tiles);if(h.n){r.bad++;if(h.n>r.most){r.most=h.n;r.at=[h.lat.toFixed(5),h.lon.toFixed(5),s.altitude.toFixed(0),s.share.toFixed(2),s.tilt.toFixed(0)];}}}
r.end=v.state().altitude.toFixed(1);r.share=v.state().share.toFixed(2);return r;},[body,lat,lon,way,+(process.env.MS||20000)]);
console.log(n,way,JSON.stringify(o));if(o.bad||!o.frames)process.exitCode=1;if(process.env.SHOT)await p.screenshot({path:`bare-${n}.jpg`,type:'jpeg'});await p.close();}process.exit(process.exitCode||0)});
