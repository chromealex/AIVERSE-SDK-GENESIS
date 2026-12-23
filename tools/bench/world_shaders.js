// Every shader the scene hands to the card at its start, compiled at once: a program that is built only when first drawn hides its faults until then.
// NODE_PATH=$(npm root -g) node tools/bench/world_shaders.js <folder of the built scene>   exit code 1 when one is broken
const {chromium}=require('playwright');const http=require('http'),fs=require('fs'),path=require('path');
const root=process.env.ROOT||process.argv[2],T={'.js':'text/javascript','.wasm':'application/wasm','.html':'text/html','.json':'application/json','.jpg':'image/jpeg','.png':'image/png'};
const srv=http.createServer((q,r)=>{const f=path.join(root,decodeURIComponent(q.url.split('?')[0]));fs.readFile(f,(e,d)=>{if(e){r.writeHead(404);return r.end();}r.writeHead(200,{'content-type':T[path.extname(f)]||'application/octet-stream'});r.end(d);});}).listen(0,async()=>{
 const b=await chromium.launch({args:['--use-gl=angle','--use-angle=swiftshader','--enable-unsafe-swiftshader','--ignore-gpu-blocklist']}),p=await b.newPage({viewport:{width:240,height:136}});
 await p.addInitScript(()=>{const G=WebGL2RenderingContext.prototype,cs=G.createShader,ss=G.shaderSource;window.S=new Map();G.createShader=function(k){const s=cs.call(this,k);s.K=k;return s};G.shaderSource=function(x,t){S.set(t,x.K);return ss.call(this,x,t)}});
 await p.goto(`http://localhost:${srv.address().port}/index.html?instant=1`);await p.waitForFunction('window.view',null,{timeout:60000});await p.waitForTimeout(+(process.env.WAIT||25)*1000);
 const out=await p.evaluate(()=>{const g=document.createElement('canvas').getContext('webgl2');const bad=[];for(const [t,k] of S){const s=g.createShader(k);g.shaderSource(s,t);g.compileShader(s);if(!g.getShaderParameter(s,g.COMPILE_STATUS))bad.push(g.getShaderInfoLog(s).slice(0,160)+' | '+(t.match(/BONES|STONE|HERD|GENESIS_[A-Z]+/)||[''])[0]+' '+t.length);g.deleteShader(s)}return {n:S.size,bad}});
 console.log(JSON.stringify(out,null,1));await b.close();process.exit(out.bad.length?1:0);});
