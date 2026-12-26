// One model on a small canvas, drawn by the AIVERSE engine (Stage.cpp, docs/stage.md). Three views:
//   const v=await GenesisStage.body(box,{url,clips:'Walk|Swim'});   a GLB of the site; v.paint({limb:0x2b6cb0,'*':0x9a9f9c}) or v.paint(null)
//   const v=await GenesisStage.microbes(box,{look,close});          a mat, or its cells; v.bar: micrometres a pixel of the page holds
//   const v=await GenesisStage.field(canvas,{calm});                a plain with a two-metre pole; v.show({glb,ground},scale)
//   v.dispose();   const p=await GenesisStage.portraits(canvas);   await p.shoot(url)   pictures for lists (examples/atlas.py)
// `box` gets a canvas of its own as its first child. The page is not redrawn while nobody sees it.
(()=>{
'use strict';
const here=document.currentScript.src,at=f=>new URL(f,here).href+new URL(here).search,phone=()=>matchMedia('(pointer:coarse)').matches||Math.min(innerWidth,innerHeight)<700;
let code=null;   // the engine is fetched and compiled once, every canvas starts a copy of its own
function engine(){
  return code||=Promise.all([
    WebAssembly.compileStreaming(fetch(at('stage-engine.wasm'))).catch(async()=>WebAssembly.compile(await (await fetch(at('stage-engine.wasm'))).arrayBuffer())),
    new Promise((ok,no)=>{const s=document.createElement('script');s.src=at('stage-engine.js');s.onload=()=>ok(window.GenesisStageEngine);s.onerror=()=>no(new Error('stage-engine.js'));document.head.append(s);})
  ]).catch(e=>{code=null;throw e;});
}
// Which programs the driver still builds. The engine leaves out what they draw, so a picture is whole only when this says no. Without the extension the engine waits for each by itself.
function builds(gl){
  const k=gl.getExtension('KHR_parallel_shader_compile'),open=new Set(),link=gl.linkProgram,drop=gl.deleteProgram,ask=()=>{for(const p of open)if(gl.isContextLost()||gl.getProgramParameter(p,k.COMPLETION_STATUS_KHR))open.delete(p);return open.size>0;};ask.sent=0;if(!k)return ask;
  gl.linkProgram=p=>{link.call(gl,p);open.add(p);ask.sent++;};gl.deleteProgram=p=>{open.delete(p);drop.call(gl,p);};
  return ask;
}
async function start(canvas,{alpha=true,shadows=0}={}){
  const [wasm,make]=await engine(),lite=phone();
  const M=await make({stage:canvas,instantiateWasm(imports,done){WebAssembly.instantiate(wasm,imports).then(i=>done(i,wasm));return {};}});
  const call=(f,types,...a)=>M.ccall('stage_'+f,'number',types,a),why=()=>new Error(M.UTF8ToString(call('error',[]))||'WebGL 2');
  if(!call('open',['number','number','number'],+lite,+alpha,shadows))throw why();
  const bytes=b=>{const p=M._malloc(b.length);M.HEAPU8.set(b,p);return p;};
  const picture=(n,{data,width,height})=>{const p=bytes(data);call('picture',['number','number','number','number'],n,p,width,height);M._free(p);};
  const building=builds(canvas.getContext('webgl2'));let closed=false;
  return {M,lite,call,why,picture,building,get closed(){return closed;},
    async load(key,url,{clips='',ground=0,keep=false}={}){
      const r=await fetch(url);if(!r.ok)throw new Error(r.status+' '+url);const file=new Uint8Array(await r.arrayBuffer()),pictures=await webp(file);if(closed)return null;
      pictures.forEach(([n,p])=>picture(n,p));const p=bytes(file),ok=call('load',['string','number','number','string','number','number'],key,p,file.length,clips,ground,+keep);M._free(p);if(!ok)throw why();
      const b=call('bounds',[])>>2;return [...M.HEAPF32.subarray(b,b+6)];
    },
    close(){if(closed)return;closed=true;call('close',[]);const gl=canvas.getContext('webgl2');gl&&gl.getExtension('WEBGL_lose_context')?.loseContext();}};
}
// Pictures come out of WebGL and not of a 2D canvas: that one keeps colours multiplied by opacity and spoils both.
let reader=null;
function pixels(bitmap){
  const {width,height}=bitmap;if(!reader||reader.isContextLost()){reader=new OffscreenCanvas(1,1).getContext('webgl2');reader.bindFramebuffer(reader.FRAMEBUFFER,reader.createFramebuffer());}
  const g=reader,t=g.createTexture();g.bindTexture(g.TEXTURE_2D,t);g.pixelStorei(g.UNPACK_COLORSPACE_CONVERSION_WEBGL,g.NONE);g.texImage2D(g.TEXTURE_2D,0,g.RGBA,g.RGBA,g.UNSIGNED_BYTE,bitmap);
  g.framebufferTexture2D(g.FRAMEBUFFER,g.COLOR_ATTACHMENT0,g.TEXTURE_2D,t,0);const data=new Uint8Array(width*height*4);g.readPixels(0,0,width,height,g.RGBA,g.UNSIGNED_BYTE,data);g.deleteTexture(t);bitmap.close();return {data,width,height};
}
const decode=(blob,width)=>createImageBitmap(blob,{premultiplyAlpha:'none',colorSpaceConversion:'none',...(width?{resizeWidth:width,resizeQuality:'medium'}:{})}).then(pixels);
function webp(file){
  const v=new DataView(file.buffer),n=v.getUint32(12,true),d=JSON.parse(new TextDecoder().decode(file.subarray(20,20+n))),body=28+n;
  return Promise.all((d.images||[]).map((im,i)=>[im,i]).filter(([im])=>im.mimeType==='image/webp').map(async([im,i])=>{const b=d.bufferViews[im.bufferView],s=body+(b.byteOffset||0);return [i,await decode(new Blob([file.subarray(s,s+b.byteLength)],{type:'image/webp'}))];}));
}
// Draws while the canvas is in sight and the page does not dive to a planet.
function clock(canvas,frame,{still=false}={}){
  let on=false,raf=0,last=0,live=true;
  const loop=t=>{raf=0;const dt=Math.min(.05,(t-last)/1000||0);last=t;if(!live||!on)return;const more=document.body.classList.contains('diving')||frame(dt);if(more||!still)raf=requestAnimationFrame(loop);};
  const ask=()=>{if(!raf&&on&&live)raf=requestAnimationFrame(loop);};
  const seen=new IntersectionObserver(e=>{on=e[e.length-1].isIntersecting;ask();}),wide=new ResizeObserver(ask);seen.observe(canvas);wide.observe(canvas);
  return {ask,stop(){live=false;cancelAnimationFrame(raf);seen.disconnect();wide.disconnect();}};
}
function fit(canvas,most){const k=Math.min(devicePixelRatio||1,most),w=Math.max(1,Math.round(canvas.clientWidth*k)),h=Math.max(1,Math.round(canvas.clientHeight*k));if(canvas.width!==w||canvas.height!==h){canvas.width=w;canvas.height=h;}return [w,h];}
// A camera that hands turn round a point: drag, wheel, two fingers.
function orbit(canvas,eye,target,{near,far,spin=0}){
  const d=eye.map((x,i)=>x-target[i]),away=Math.hypot(...d);let yaw=Math.atan2(d[0],d[2]),pitch=Math.asin(d[1]/away),dist=away,vy=0,vp=0,turning=spin;const hands=new Map();let gap=0;
  canvas.style.touchAction='none';canvas.style.cursor='grab';
  const free=e=>{hands.delete(e.pointerId);gap=0;if(!hands.size)canvas.style.cursor='grab';},zoom=k=>{dist=Math.max(near*away,Math.min(far*away,dist*k));};
  const on={pointerdown(e){hands.set(e.pointerId,[e.clientX,e.clientY]);canvas.setPointerCapture(e.pointerId);turning=0;canvas.style.cursor='grabbing';},pointerup:free,pointercancel:free,
    pointermove(e){const p=hands.get(e.pointerId);if(!p)return;const k=2*Math.PI/canvas.clientHeight/hands.size;vy-=(e.clientX-p[0])*k*.12;vp+=(e.clientY-p[1])*k*.12;hands.set(e.pointerId,[e.clientX,e.clientY]);
      if(hands.size===2){const [a,b]=[...hands.values()],g=Math.hypot(a[0]-b[0],a[1]-b[1]);if(gap)zoom(gap/g);gap=g;}},
    wheel(e){e.preventDefault();turning=0;zoom(Math.pow(1.001,e.deltaY));}};
  for(const n in on)canvas.addEventListener(n,on[n],{passive:false});
  return {get distance(){return dist;},step(dt){const k=1-Math.pow(.88,dt*60),f=k/.12;yaw+=vy*f+turning*dt;pitch=Math.max(-1.5,Math.min(1.5,pitch+vp*f));vy*=1-k;vp*=1-k;const c=Math.cos(pitch);return [target[0]+Math.sin(yaw)*c*dist,target[1]+Math.sin(pitch)*dist,target[2]+Math.cos(yaw)*c*dist,...target];}};
}
const still=()=>matchMedia('(prefers-reduced-motion:reduce)').matches,numbers=n=>Array(n).fill('number');
async function boxed(box,options,fill){
  const canvas=document.createElement('canvas');canvas.style.cssText='position:absolute;inset:0;width:100%;height:100%';box.prepend(canvas);
  try{const S=await start(canvas,options);try{return await fill(S,canvas);}catch(e){S.close();throw e;}}catch(e){canvas.remove();throw e;}
}
/// True: something was left out, its program is not built yet.
const draw=(S,size,view,fov,near,far,sx,sy,turn,time)=>{const b=S.building,was=b(),n=b.sent;S.call('draw',numbers(15),...size,...view,fov*Math.PI/180,near,far,sx,sy,turn,time);return was||b.sent!==n;};

const body=(box,{url,clips='Walk|Swim|Flap|Slither|Glide'})=>boxed(box,{},async(S,canvas)=>{
  const b=await S.load('body',url,{clips,keep:true});S.call('show',['string','number'],'body',1);
  const c=[0,1,2].map(i=>(b[i]+b[i+3])/2),R=Math.hypot(b[3]-b[0],b[4]-b[1],b[5]-b[2])/2,hand=orbit(canvas,[c[0]+R*1.6,c[1]+R*.9,c[2]+R*2.2],c,{near:.3,far:3});let time=0;
  const tick=clock(canvas,dt=>{time+=dt;draw(S,fit(canvas,2),hand.step(dt),35,R/50,R*30,0,0,0,time);});
  return {canvas,paint(by){const list=by?Object.entries(by).map(([k,v])=>k+'='+v.toString(16).padStart(6,'0')).join(';'):'';if(!S.call('paint',['number','string'],+!!by,list))throw S.why();},dispose(){tick.stop();S.close();canvas.remove();}};
});
const microbes=(box,{look='',close=false})=>boxed(box,{shadows:phone()?0:2},async(S,canvas)=>{
  const kind=S.call('microbes',['string','number'],look,+close),error=S.M.UTF8ToString(S.call('error',[]));if(error)throw new Error(error);
  const v={16:{eye:[13.6,9.1,17.1],target:[0,-2.7,0],near:.5,far:120},1:{eye:[20,25,46],target:[0,-1,1],near:1,far:400},2:{eye:[13,15,25],target:[1,3,3],near:1,far:400}}[kind];
  const hand=orbit(canvas,v.eye,v.target,{near:.35,far:1.4,spin:still()?0:-.052}),view={canvas,mat:kind===16,bar:0,onbar:null,paint(){},dispose(){tick.stop();S.close();canvas.remove();}};
  const tick=clock(canvas,dt=>{draw(S,fit(canvas,S.lite?1.5:2),hand.step(dt),32,v.near,v.far,0,0,0,0);const px=canvas.clientHeight/(2*Math.tan(16*Math.PI/180)*hand.distance);if(px!==view.bar){view.bar=px;view.onbar?.(px);}});
  return view;
});
async function field(canvas,{calm=still(),ground='ground/'}={}){
  const S=await start(canvas,{alpha:false,shadows:phone()?1:2});
  try{(await Promise.all(['earth','rock'].flatMap(k=>['colour','normal','orm'].map(async n=>{const r=await fetch(`${ground}${k}_${n}.jpg`);if(!r.ok)throw new Error(r.status+' '+r.url);return decode(await r.blob(),S.lite?512:0);})))).forEach((p,i)=>S.picture(i,p));
    if(!S.call('field',numbers(2),-1.5,-.35))throw S.why();}catch(e){S.close();throw e;}
  const herd=new Map();let ready=false,turn=-.62,tilt=0,time=0,grab=null,want=null;
  const get=b=>{if(!herd.has(b.glb))herd.set(b.glb,S.load(b.glb,b.glb,{clips:'Idle|Walk',ground:b.ground||0}));return herd.get(b.glb);};
  const tick=clock(canvas,dt=>{if(!ready)return false;if(!calm)time+=dt;const size=fit(canvas,S.lite?1.5:1.75),tall=size[0]/size[1]<1;S.call('pole',numbers(2),tall?-1.3:-1.5,-.35);
    const part=draw(S,size,[0,1.25+tilt,tall?9.2:7.6,tall?0:-.1,tall?1.15:1.18,0],tall?40:30,.1,400,tall?.08:.18,tall?.15:.2,turn,time);return !calm||part;},{still:true});
  const on={pointerdown(e){grab=[e.clientX,e.clientY,turn,tilt];canvas.setPointerCapture(e.pointerId);},pointerup(){grab=null;},pointercancel(){grab=null;},
    pointermove(e){if(!grab)return;turn=grab[2]+(e.clientX-grab[0])*.009;if(e.pointerType==='mouse')tilt=Math.max(-.8,Math.min(1.6,grab[3]+(e.clientY-grab[1])*.006));tick.ask();}};
  for(const n in on)canvas.addEventListener(n,on[n]);
  return {get,async show(b,scale){want=b;if(await get(b)===null||want!==b||S.closed)return;S.call('show',['string','number'],b.glb,scale);ready=true;tick.ask();},dispose(){tick.stop();S.close();}};
}
// Pictures of models for lists, without a page to look at them: shoot(url,0xdfe8ff) gives a PNG as a data address.
async function portraits(canvas){
  const S=await start(canvas,{shadows:2});
  return {async shoot(url,sky=0xdfe8ff){
    const b=await S.load('body',url,{clips:'Idle|Swim|Walk|Flap|Slither|Glide'}),c=[0,1,2].map(i=>(b[i]+b[i+3])/2),r=Math.max(b[3]-b[0],b[4]-b[1],b[5]-b[2]);
    if(!S.call('portrait',numbers(6),sky,c[0],b[1],c[2],c[1],r))throw S.why();S.call('show',['string','number'],'body',1);
    const long=S.M.ccall('stage_clip','number',['string'],['body']),d=Math.hypot(1,.55,1.25),far=r/(2*Math.tan(Math.PI/12))*1.25/d;
    for(const t=performance.now();draw(S,[canvas.width,canvas.height],[c[0]+far,c[1]+.55*far,c[2]+1.25*far,...c],30,r/20,r*20,0,0,0,long>0?long*.3:0);)
      do{if(S.closed||performance.now()-t>240000)throw new Error('the programs of a portrait are not built');await new Promise(ok=>setTimeout(ok,50));}while(S.building());
    return canvas.toDataURL('image/png');},
    close:S.close};
}
window.GenesisStage={body,microbes,field,portraits};
})();
