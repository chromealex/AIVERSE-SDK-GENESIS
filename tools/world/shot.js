// Pictures of the world viewer without a window or a video card, for checks: slow, but the same shaders.
//   SITE=dir OUT=dir [W=800 H=500 Q=instant=1] node tools/world/shot.js NAME "v.show('mars',false)" 30 [NAME CODE SECONDS ...]
// SITE: what examples/world/build.sh made, with solar/ and atlas/<planet>/ beside the page. Prints the state after each picture.
const {chromium}=require('playwright');const http=require('http'),fs=require('fs'),path=require('path');
const root=process.env.SITE,T={'.js':'text/javascript','.wasm':'application/wasm','.html':'text/html','.json':'application/json','.jpg':'image/jpeg','.png':'image/png'};
const srv=http.createServer((q,r)=>{const f=path.join(root,decodeURIComponent(q.url.split('?')[0]));fs.readFile(f,(e,d)=>{if(e){r.writeHead(404);return r.end();}r.writeHead(200,{'content-type':T[path.extname(f)]||'application/octet-stream'});r.end(d);});}).listen(0,async()=>{
 const b=await chromium.launch({args:['--use-gl=angle','--use-angle=swiftshader','--enable-unsafe-swiftshader','--ignore-gpu-blocklist']}),p=await b.newPage({viewport:{width:+(process.env.W||800),height:+(process.env.H||500)}});
 p.on('console',m=>console.log('>',m.text().slice(0,700)));p.on('pageerror',e=>console.log('!',e.message));
 await p.goto(`http://localhost:${srv.address().port}/index.html?${process.env.Q||''}`);
 try{await p.waitForFunction('window.view',null,{timeout:25000});}catch(e){console.log('no view',await p.textContent('output'));await b.close();process.exit(1);}
 const a=process.argv.slice(2);
 for(let i=0;i<a.length;i+=3){const t=Date.now();await p.evaluate('(()=>{const v=window.view;'+a[i+1]+'})()');await p.waitForTimeout(400);
  try{await p.waitForFunction('(()=>{const s=view.state();return !s.flying&&s.share>=.999&&!view.drawn})()',null,{timeout:1000*(+a[i+2]||25),polling:200});}catch(e){console.log('not settled');}
  console.log(a[i],Date.now()-t,'ms',JSON.stringify(await p.evaluate('({...view.state(),ms:view.ms,lost:view.lost})')));
  await p.screenshot({path:process.env.OUT+'/'+a[i]+'.jpg',type:'jpeg',quality:88,timeout:180000});}
 await b.close();process.exit(0);});
