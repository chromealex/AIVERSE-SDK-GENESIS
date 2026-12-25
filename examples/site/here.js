// Where on the world the camera is: a small globe in the corner that shows up close to the ground, under water and in clouds.
//
//   const here = GenesisHere(button);              // a <button>; the page places it and hears the press
//   here.show({globe: 'atlas/mars/globe/'});       // or {map: 'solar/bennu/color.jpg'}, or {} for a body without a map
//   here.show({scene: view.chart('kepler-22-b')}); // what the scene itself made in the page: a map, maps of a globe, or only a colour
//   here.move({lat, lon, heading, tilt});          // degrees, every frame; heading from north, eastwards
//
// It knows nothing of the viewer behind the page: a map, a place and a heading are all it needs. The globe turns after the
// camera, north stays up; the point is where the camera looks at, the light cone is the side it looks to.
(()=>{
'use strict';
const RAD=Math.PI/180,clamp=(x,a,b)=>Math.min(b,Math.max(a,x)),maps=new Map();      // a map: {d: RGBA, W, H}
const picture=u=>new Promise((ok,no)=>{const im=new Image();im.onload=()=>ok(im);im.onerror=()=>no(new Error(u));im.src=u;});
function pixels(im,W=1024,H=512){const c=document.createElement('canvas');c.width=W;c.height=H;const g=c.getContext('2d',{willReadFrequently:true});g.imageSmoothingQuality='high';g.drawImage(im,0,0,W,H);return g.getImageData(0,0,W,H).data;}
// The same picture the viewer has where one was measured; elsewhere from the planet's own heights, plants and ice. `get` gives a file as a blob.
const seas=info=>info.sea!=='none'&&info.sea!=='ice'&&info.shares&&info.shares.ocean>0;
// A map takes a third of a second to paint: the page gets its turn every few milliseconds. Where its turns are long a part is larger too, or a slow machine would wait for the map for a minute.
const breath=()=>{let t=performance.now(),part=8;return ()=>{const q=performance.now();return q-t<part?null:new Promise(ok=>setTimeout(ok)).then(()=>{t=performance.now();part=clamp((t-q)/4,8,50);});};};
async function globe(info,get,W=1024){
  const H=W/2,look=async n=>{const u=URL.createObjectURL(await get(n));try{return pixels(await picture(u),W,H);}finally{URL.revokeObjectURL(u);}};
  const wet=seas(info),seen=info.color==='measured'?await look('color.jpg'):null;if(seen&&!wet)return {d:seen,W,H};
  const [bin,life]=await Promise.all([get('height.bin'),look('life.jpg')]);   // a measured colour is that of bare land: seas, plants and ice come over it
  return paint(info,new Uint8Array(await new Response(bin.stream().pipeThrough(new DecompressionStream('deflate'))).arrayBuffer()),life,4,seen,W);
}
// raw: heights as height.bin keeps them, info.width pixels round; life: trees, grass, ice, `step` bytes a pixel; the map comes out W pixels wide.
async function paint(info,raw,life,step,seen,W){
  const late=breath();let rest;
  const wet=seas(info),H=W/2,w=info.width,h=w/2,n=w*h,k=Math.max(1,w/W),z=new Float32Array(W*H),out=new Uint8ClampedArray(W*H*4);
  for(let y=0,i=0;y<h;y++){if(rest=late())await rest;let a=0;for(let x=0;x<w;x++,i++){const q=raw[i]|raw[n+i]<<8;a=a+((q>>1)^-(q&1))<<16>>16;if(!(y%k)&&!(x%k))z[y/k*W+x/k]=a>0?a*2:a*8;}}
  const G=info.ground||{},soil=G.soil||[.26,.2,.13],rock=G.rock||[.19,.18,.17],P=info.plants||{},leaf=p=>p&&p.leafColor||[.03,.08,.01],grass=leaf(P.ground||P.canopy),tree=leaf(P.canopy||P.ground),top=Math.max(1,info.heightM?info.heightM[1]:3000),c=[0,0,0];      // one list for all pixels: half a million small ones were twenty megabytes
  for(let y=0;y<H;y++){if(rest=late())await rest;for(let x=0;x<W;x++){
    const i=y*W+x,m=z[i],r=life[i*step]/255,g=life[i*step+1]/255,ice=life[i*step+2]/255;
    if(wet&&m<0){const d=Math.exp(m/1500);c[0]=.006+.03*d;c[1]=.022+.09*d;c[2]=.06+.13*d;}
    else{const s=clamp(m/top*1.4,0,1),e=z[y*W+(x+1)%W]-z[y*W+(x+W-1)%W],f=clamp(1-e*W/2662400,.6,1.4);for(let j=0;j<3;j++){let v=seen?Math.pow(seen[i*4+j]/255,2.2):soil[j]+(rock[j]-soil[j])*s;v+=(grass[j]*1.5-v)*g*.8;v+=(tree[j]*1.2-v)*r*.8;c[j]=v*f;}}
    for(let j=0;j<3;j++)out[i*4+j]=255*Math.pow(clamp(c[j]+(.8-c[j])*ice,0,1),1/2.2);out[i*4+3]=255;}}
  return {d:out,W,H};
}
// Dark worlds and bright ones are shown in the same light: the map is a place to find oneself on, not a measurement.
function even(m){const {d,W,H}=m,by=Math.max(1,W>>6);let sum=0,n=0;for(let y=by>>1;y<H;y+=by)for(let x=by>>1;x<W;x+=by){const i=(y*W+x)*4;sum+=Math.pow((d[i]*.3+d[i+1]*.6+d[i+2]*.1)/255,2.2);n++;}const k=clamp(Math.pow(.2/Math.max(sum/n,.004),.6),.8,3),t=new Uint8ClampedArray(256);for(let v=0;v<256;v++){const q=Math.pow(v/255,2.2)*k;t[v]=255*Math.pow(q<.6?q:.6+.4*(1-Math.exp(-(q-.6)/.4)),1/2.2);}for(let i=0;i<d.length;i++)if((i&3)<3)d[i]=t[d[i]];return m;}
// What the scene made in the page: half as wide, read once, and not kept when another body is shown.
const bytes=async b=>new Uint8Array(await b.arrayBuffer());
async function made(q){
  if(q.map){const {width:w,height:h,data}=q.map,W=Math.min(512,w),H=W/2,d=new Uint8ClampedArray(W*H*4),k=w/W,l=h/H,m=Math.max(1,k|0);      // the mean of what falls into a pixel
    for(let y=0,o=0;y<H;y++)for(let x=0;x<W;x++,o+=4){for(let j=0;j<3;j++){let v=0;for(let a=0;a<m;a++)for(let b=0;b<m;b++)v+=data[(Math.min(h-1,(y*l|0)+a)*w+(x*k|0)+b)*4+j];d[o+j]=v/(m*m);}d[o+3]=255;}
    return {d,W,H};}
  if(q.files&&q.files.ready){const {relief,pictures}=q.files.ready,p=pictures[0],life=await bytes(p.blob),W=p.width;return paint(q.info,await bytes(relief),life,3,null,W);}
  if(q.files)return globe(q.info,async n=>{const r=await fetch(typeof q.files==='string'?q.files+n:q.files[n]);if(!r.ok)throw new Error(n+': '+r.status);return r.blob();},512);
  return {d:new Uint8ClampedArray([...q.color.map(v=>255*Math.pow(clamp(v,0,1),1/2.2)),255]),W:1,H:1};
}
const load=s=>{if(s.scene)return made(s.scene).then(even).catch(e=>{console.warn(e);return null;});const u=s.globe||s.map;if(!u)return Promise.resolve(null);if(!maps.has(u)){maps.set(u,(s.globe?fetch(u+'globe.json').then(r=>r.json()).then(info=>globe(info,async n=>{const r=await fetch(u+n);if(!r.ok)throw new Error(n+': '+r.status);return r.blob();})):picture(u).then(im=>({d:pixels(im),W:1024,H:512}))).then(even).catch(e=>{console.warn(e);maps.delete(u);return null;}));if(maps.size>4)maps.delete(maps.keys().next().value);}return maps.get(u);};

window.GenesisHere=button=>{
  const c=document.createElement('canvas');c.setAttribute('aria-hidden','true');button.append(c);const g=c.getContext('2d'),ball=document.createElement('canvas'),b=ball.getContext('2d');
  let what={},data=null,at=null,face='',mark='',rows=null,queued=0,turn=0,wide=0,drew=0;
  if(window.ResizeObserver)new ResizeObserver(()=>{wide=c.clientWidth;ask();}).observe(c);      // asking for the size with every frame makes the browser lay the page out anew
  // For every point of the disc: which way it looks and how much light it gets.
  function grind(n){const r=n/2,list=[];for(let y=0;y<n;y++)for(let x=0;x<n;x++){const u=(x+.5-r)/r,v=(r-y-.5)/r,q=u*u+v*v;if(q>=1)continue;const z=Math.sqrt(1-q);list.push(y*n+x,u,v,z,(.34+.78*clamp(.72*z-.34*u+.5*v,0,1))*(.55+.45*Math.sqrt(z)),Math.min(1,(1-Math.sqrt(q))*r));}rows={n,p:new Float32Array(list)};}
  function draw(){
    queued=0;const css=wide||(wide=c.clientWidth);if(!at||!css)return;drew=performance.now();const n=Math.round(css*Math.min(2,devicePixelRatio||1));if(!n)return;
    if(c.width!==n){c.width=c.height=ball.width=ball.height=n;grind(n);face=mark='';}
    // The globe leans less than the camera goes, so the point moves over it too and the poles stay in sight.
    const la=at.lat*.62,lo=at.lon,key=[la.toFixed(1),lo.toFixed(1),!!data].join();
    const sa=Math.sin(la*RAD),ca=Math.cos(la*RAD);
    if(key!==face){face=key;mark='';const im=b.createImageData(n,n),o=im.data,p=rows.p;
      for(let i=0;i<p.length;i+=6){const u=p[i+1],v=p[i+2],z=p[i+3],s=clamp(v*ca+z*sa,-1,1),lon=lo*RAD+Math.atan2(u,z*ca-v*sa),j=p[i]*4,l=p[i+4];let R=128,G=132,B=140;
        if(data){const {d,W,H}=data,X=((lon/(2*Math.PI)+.5)%1+1)%1*W+W-.5,Y=clamp((.5-Math.asin(s)/Math.PI)*H-.5,0,H-1),x0=X|0,y0=Y|0,fx=X-x0,fy=Y-y0,a=y0*W,b=Math.min(H-1,y0+1)*W,l=x0%W,r=(x0+1)%W,A=(a+l)*4,D=(a+r)*4,E=(b+l)*4,F=(b+r)*4,p1=(1-fx)*(1-fy),p2=fx*(1-fy),p3=(1-fx)*fy,p4=fx*fy;
          R=d[A]*p1+d[D]*p2+d[E]*p3+d[F]*p4;G=d[A+1]*p1+d[D+1]*p2+d[E+1]*p3+d[F+1]*p4;B=d[A+2]*p1+d[D+2]*p2+d[E+2]*p3+d[F+2]*p4;}
        o[j]=R*l;o[j+1]=G*l;o[j+2]=B*l;o[j+3]=255*p[i+5];}
      b.putImageData(im,0,0);}
    const d=(at.lat*RAD-la*RAD),hd=(at.heading||0)*RAD,m=[d.toFixed(3),hd.toFixed(2)].join();if(m===mark)return;mark=m;
    g.clearRect(0,0,n,n);g.drawImage(ball,0,0);const r=n/2,x=r,y=r-Math.sin(d)*r,k=n/css;
    // The cone lies on the ground, seen from above the globe's middle: towards the poles it is drawn shorter.
    g.save();g.translate(x,y);g.scale(1,Math.max(.35,Math.cos(d)));g.rotate(hd);const L=r*.62,fan=g.createRadialGradient(0,0,0,0,0,L);fan.addColorStop(0,'#fffc');fan.addColorStop(1,'#fff0');g.fillStyle=fan;g.beginPath();g.moveTo(0,0);g.arc(0,0,L,-Math.PI/2-.42,-Math.PI/2+.42);g.fill();g.restore();
    g.beginPath();g.arc(x,y,5.5*k,0,7);g.fillStyle='#0a0f1f';g.fill();g.beginPath();g.arc(x,y,4*k,0,7);g.fillStyle='#fff';g.fill();
  }
  const ask=()=>{if(!queued)queued=setTimeout(draw,Math.max(0,200-(performance.now()-drew)));};      // five times a second is enough for a small globe
  return {
    show(s){what=s||{};data=null;at=null;face='';turn++;},
    // The map is asked for the first time it is needed: most visitors stay in orbit.
    move(s){if(!isFinite(s.lat)||!isFinite(s.lon))return;if(!at){const mine=turn;load(what).then(d=>{if(mine===turn){data=d;ask();}});}
      if(at&&Math.abs(at.lat-s.lat)<.02&&Math.abs(at.lon-s.lon)<.02&&Math.abs((at.heading||0)-(s.heading||0))<.3&&c.width===Math.round(wide*Math.min(2,devicePixelRatio||1)))return;
      at={lat:s.lat,lon:s.lon,heading:s.heading};ask();}
  };
};
})();
