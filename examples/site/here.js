// Where on the world the camera is: a small globe in the corner that shows up close to the ground, under water and in clouds.
//
//   const here = GenesisHere(button);              // a <button>; the page places it and hears the press
//   here.show({globe: 'atlas/mars/globe/'});       // or {map: 'solar/bennu/color.jpg'}, or {} for a body without a map
//   here.move({lat, lon, heading, tilt});          // degrees, every frame; heading from north, eastwards
//
// It knows nothing of the viewer behind the page: a map, a place and a heading are all it needs. The globe turns after the
// camera, north stays up; the point is where the camera looks at, the light cone is the side it looks to.
(()=>{
'use strict';
const RAD=Math.PI/180,clamp=(x,a,b)=>Math.min(b,Math.max(a,x)),W=1024,H=512,maps=new Map();
const picture=u=>new Promise((ok,no)=>{const im=new Image();im.onload=()=>ok(im);im.onerror=()=>no(new Error(u));im.src=u;});
function pixels(im){const c=document.createElement('canvas');c.width=W;c.height=H;const g=c.getContext('2d',{willReadFrequently:true});g.imageSmoothingQuality='high';g.drawImage(im,0,0,W,H);return g.getImageData(0,0,W,H).data;}
// The same picture the viewer has where one was measured; elsewhere from the planet's own heights, plants and ice.
async function globe(dir){
  const info=await(await fetch(dir+'globe.json')).json();const wet=info.sea!=='none'&&info.sea!=='ice'&&info.shares&&info.shares.ocean>0,seen=info.color==='measured'?pixels(await picture(dir+'color.jpg')):null;if(seen&&!wet)return seen;
  const [bin,life]=await Promise.all([fetch(dir+'height.bin').then(r=>r.blob()),picture(dir+'life.jpg').then(pixels)]);   // a measured colour is that of bare land: seas, plants and ice come over it
  const raw=new Uint8Array(await new Response(bin.stream().pipeThrough(new DecompressionStream('deflate'))).arrayBuffer()),w=info.width,h=w/2,n=w*h,k=w/W,z=new Float32Array(W*H),out=new Uint8ClampedArray(W*H*4);
  for(let y=0,i=0;y<h;y++){let a=0;for(let x=0;x<w;x++,i++){const q=raw[i]|raw[n+i]<<8;a=a+((q>>1)^-(q&1))<<16>>16;if(!(y%k)&&!(x%k))z[y/k*W+x/k]=a>0?a*2:a*8;}}
  const G=info.ground||{},soil=G.soil||[.26,.2,.13],rock=G.rock||[.19,.18,.17],P=info.plants||{},leaf=p=>p&&p.leafColor||[.03,.08,.01],tree=leaf(P.canopy),grass=leaf(P.ground),top=Math.max(1,info.heightM?info.heightM[1]:3000);
  for(let y=0;y<H;y++)for(let x=0;x<W;x++){
    const i=y*W+x,m=z[i],r=life[i*4]/255,g=life[i*4+1]/255,ice=life[i*4+2]/255;let c;
    if(wet&&m<0){const d=Math.exp(m/1500);c=[.006+.03*d,.022+.09*d,.06+.13*d];}
    else{const s=clamp(m/top*1.4,0,1),e=z[y*W+(x+1)%W]-z[y*W+(x+W-1)%W],f=clamp(1-e/2600,.6,1.4);c=[0,1,2].map(j=>{let v=seen?Math.pow(seen[i*4+j]/255,2.2):soil[j]+(rock[j]-soil[j])*s;v+=(grass[j]*1.5-v)*g*.8;v+=(tree[j]*1.2-v)*r*.8;return v*f;});}
    for(let j=0;j<3;j++)out[i*4+j]=255*Math.pow(clamp(c[j]+(.8-c[j])*ice,0,1),1/2.2);out[i*4+3]=255;}
  return out;
}
// Dark worlds and bright ones are shown in the same light: the map is a place to find oneself on, not a measurement.
function even(d){let sum=0,n=0;for(let y=8;y<H;y+=16)for(let x=8;x<W;x+=16){const i=(y*W+x)*4;sum+=Math.pow((d[i]*.3+d[i+1]*.6+d[i+2]*.1)/255,2.2);n++;}const k=clamp(Math.pow(.2/Math.max(sum/n,.004),.6),.8,3),t=new Uint8ClampedArray(256);for(let v=0;v<256;v++){const q=Math.pow(v/255,2.2)*k;t[v]=255*Math.pow(q<.6?q:.6+.4*(1-Math.exp(-(q-.6)/.4)),1/2.2);}for(let i=0;i<d.length;i++)if((i&3)<3)d[i]=t[d[i]];return d;}
const load=s=>{const u=s.globe||s.map;if(!u)return Promise.resolve(null);if(!maps.has(u)){maps.set(u,(s.globe?globe(u):picture(u).then(pixels)).then(even).catch(e=>{console.warn(e);maps.delete(u);return null;}));if(maps.size>4)maps.delete(maps.keys().next().value);}return maps.get(u);};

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
        if(data){const X=((lon/(2*Math.PI)+.5)%1+1)%1*W|0,Y=Math.min(H-1,(.5-Math.asin(s)/Math.PI)*H|0),k=(Y*W+X)*4;R=data[k];G=data[k+1];B=data[k+2];}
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
