// What a planet of the catalogue may look like from space, drawn by AIVERSE from its numbers (examples/world/Pictures.cpp). Nobody has seen these planets:
// the kind of body, its air, water, ice and heat come from the model (planets.json), the pattern is drawn by a seed.
//   GenesisView.look(planet)                     the numbers of the picture
//   GenesisView.paint(canvas, look, {turn, fill}) one frame into a 2D canvas; turn in radians, fill = radius / half size
//   GenesisView.sheet(looks, cell, done)         small pictures of many planets in one canvas, in portions
// Colours of gas planets follow their clouds by temperature (Sudarsky et al. 2000, 2003): ammonia below 150 K, water
// below 250 K, clear blue up to about 800 K, dark with sodium up to 1400 K, silicate clouds and a glow of heat above.
(()=>{
'use strict';
const mix=(a,b,t)=>a.map((x,i)=>x+(b[i]-x)*t),clamp=(x,a,b)=>Math.max(a,Math.min(b,x));
const lin=c=>c.map(x=>Math.pow(x/255,2.2)),hex=s=>lin([1,3,5].map(i=>parseInt(s.slice(i,i+2),16)));
function along(table,t){let i=1;while(i<table.length-1&&t>table[i][0])i++;const [a,x]=table[i-1],[b,y]=table[i],k=clamp((t-a)/(b-a),0,1);return x.map((v,j)=>typeof v==='number'?v+(y[j]-v)*k:mix(v,y[j],k));}
const G=(t,...a)=>[t,a.map(v=>typeof v==='string'?hex(v):v)];
//            K     dark      middle    light     storms   contrast haze
const GIANT=[G(60,'#4f7fae','#6fa3c8','#9cc6da','#cfe4ee',.35,.55),G(95,'#8d7a5c','#c4ad84','#e6d9ba','#d8b48a',.75,.35),G(140,'#7d5236','#c39a70','#eadfc9','#b8674a',1,.1),
  G(200,'#9aa6b4','#cdd3da','#f3f4f3','#ffffff',.6,.25),G(270,'#7f9dbd','#b9cbdc','#eef3f7','#ffffff',.6,.25),G(380,'#1c4a86','#2f6aa8','#6f9fca','#9cc0dc',.5,.35),
  G(700,'#12326a','#1f4a86','#416fa6','#6d94bf',.5,.3),G(950,'#1a1f33','#2f3348','#564f5c','#6f6470',.6,.2),G(1250,'#1c1514','#3a2a26','#6a4c3d','#7d5a48',.75,.15),
  G(1550,'#4a332c','#86634f','#b99a80','#d9bfa3',.7,.2),G(2100,'#6a4132','#a87253','#d9ab80','#f0cfa6',.6,.25),G(3000,'#a4603c','#d99762','#f4cb94','#fff0cc',.45,.3)];
const SMALL=[G(60,'#3f74a8','#5b98c4','#86bcd6','#c8e2ec',.3,.6),G(140,'#5f97a8','#86b9c2','#b4d8d8','#e4f1ee',.3,.6),G(260,'#8aa9b8','#b5cbd2','#dfe9ea','#ffffff',.35,.55),G(420,'#4a7396','#6f9ab8','#a3c1d2','#c9dbe4',.3,.6),
  G(750,'#6c6f86','#8f90a2','#b5b0b5','#cbc4c4',.25,.7),G(1050,'#6f5a58','#96796f','#b99a89','#cdb29f',.35,.6),G(1500,'#5a3a2e','#91604a','#c0906e','#dcb48e',.5,.35),G(2300,'#8a4b30','#c47c50','#ecb884','#ffe0b0',.4,.3)];
// The light of the star as the main screen and the planet from orbit have it: atlas/star.js, with the same habit of the eye.
function starLight(k){const S=window.GenesisStar,c=S.linear(k),w=S.balance(c),v=c.map((x,i)=>x*w[i]),y=v[0]*.25+v[1]*.65+v[2]*.1;return v.map(x=>x*.95/y);}
function heatGlow(k){const x=clamp((k-900)/2600,0,1),s=clamp((k-1050)/900,0,1);return [1,.16+.5*x,.02+.3*x*x].map(v=>v*s*(.3+1.1*x));}
function hash(s){let h=2166136261;for(const c of s)h=Math.imul(h^c.charCodeAt(0),16777619);return h>>>0;}
function look(p){
  const id=hash(p.id),rnd=i=>((Math.imul(id^(i*0x9e3779b1),0x85ebca6b)>>>0)%10007)/10007,o={seed:id%9973+1,star:starLight(p.teff),turn:rnd(9)*6.28,
    c0:[0,0,0],c1:[.12,.13,.15],c2:[.2,.2,.2],c3:[1,1,1],gas:[0,0,0,0],land:[0,0,0,0],heat:[0,0,0,p.locked?1:0],sky:[0,.15,0,0],air:[.3,.5,.9],cloud:[.9,.9,.9],glow:[0,0,0],kind:2};
  const kelvin=p.surface==='envelope'||p.surface==null?p.teq||p.model:p.ground;
  if(!p.radius||!kelvin&&!p.radius)return o;
  const cool=kelvin||140,gassy=p.surface==='envelope'||p.surface==null&&p.radius>=1.64;
  if(gassy){
    const small=clamp((6.5-p.radius)/3.5,0,1),big=along(GIANT,cool),wee=along(SMALL,cool),c=big.map((v,i)=>typeof v==='number'?v+(wee[i]-v)*small:mix(v,wee[i],small));
    const shift=[1+.16*(rnd(1)-.5),1,1+.16*(rnd(2)-.5)],tint=v=>v.map((x,i)=>x*shift[i]);
    Object.assign(o,{kind:0,c0:tint(c[0]),c1:tint(c[1]),c2:tint(c[2]),c3:tint(c[3]),gas:[(p.locked?3.2:6.5)+4*rnd(3)-2*small,(p.locked?1.5:.85)*(.7+.6*rnd(4)),c[4]*(.8+.4*rnd(5)),c[5]],
      sky:[0,cool>1700?.35:.6+.25*small,cool>1100?1:0,0],air:mix(tint(c[2]),cool>1300?[1,.55,.3]:[.35,.6,1],.55),glow:heatGlow(cool*(p.locked?1.02:1))});
    return o;
  }
  const g=p.ground||p.teq||p.model||250,C=g-273,pa=p.pa||0,air=clamp(.16*Math.log10(1+pa/300),0,1),sea=p.ocean>1?p.ocean/1000:0,frozen=p.climate==='frozen'||sea>0&&C<-5;
  o.kind=1;o.heat=[C,(p.warm||g)-273,(p.night||g-40)-273,p.locked?1:0];o.air=[.30,.55,1];o.cloud=[.93,.94,.95];
  const rock=[['#4a4440','#7d736a','#a69a8c'],['#574a40','#8d7862','#b6a184'],['#3f3d40','#6c6a6c','#97938f'],['#5b4238','#8f6650','#b98f70']][Math.floor(rnd(1)*4)].map(hex);
  [o.c0,o.c1,o.c2]=rock;o.land=[sea,pa<2e3?1:pa<3e4?.35:0,0,.05];
  if(p.surface==='water-world')o.land[0]=1;
  if(p.climate==='airless'||pa<50){o.sky=[0,0,0,C<-90?.85*(rnd(5)>.35):0];if(C>250){o.c0=hex('#2b2625');o.c1=hex('#4c4340');o.c2=hex('#6e6058');}}
  else if(p.climate==='runaway'||pa>4e6){const w=clamp((g-600)/1000,0,1);o.cloud=mix(mix(hex('#eadcb6'),hex('#dfe0dc'),rnd(4)),hex('#c08a5c'),w);o.sky=[1,.75,0,0];o.air=mix([1,.86,.6],[1,.6,.35],w);}
  else if(p.climate==='dry'){[o.c0,o.c1,o.c2]=[['#6b3d26','#b0703f','#d6a271'],['#7a5a3c','#b99566','#dcc398'],['#4d3a34','#87604c','#b58a6b']][Math.floor(rnd(2)*3)].map(hex);
    o.sky=[.12+.25*rnd(3),clamp(air,.12,.8),0,C<-60?.5:0];o.air=[.95,.68,.45];o.cloud=hex('#e6d3b8');}
  else{o.c3=hex(p.teff&&p.teff<3800?'#0b2436':'#0a2a55');o.sky=[frozen?.22+.2*rnd(3):.42+.18*rnd(3),clamp(air,.25,.85),0,1];
    if(p.stage>=3&&C>-20){o.c0=mix(o.c0,hex(p.teff<3900?'#2a2a1c':'#2f4a26'),.8);o.c1=mix(o.c1,hex(p.teff<3900?'#4a4227':'#6b7a3f'),.6);}}
  if(p.melt||g>1350){const m=clamp((g-1200)/900,.25,1);[o.c0,o.c1,o.c2]=['#1a1514','#2c2320','#43342d'].map(hex);o.land=[0,0,m,.06];o.sky=[0,clamp(air,.0,.5),clamp((g-1700)/1500,0,.6),0];o.air=[1,.5,.25];o.glow=heatGlow(Math.max(1500,g)).map(v=>v*1.25);}
  return o;
}

// The engine: world/pictures.js, built with the viewer (examples/world/build.sh). Until it is here, and where there is no
// WebGL 2, planets are plain balls; those already painted are painted again when it comes.
const HOME=new URL('../world/',document.currentScript.src).href,SIZE=60;
let engine=null,board=null,state='none',tries=0;const waiting=new Map(),later=[];
function load(){
  if(state!=='none')return;state='loading';
  const fail=e=>{console.warn('GenesisView: '+(e&&e.message||e));state='dead';if(board)board.remove();waiting.clear();later.splice(0).forEach(f=>f());};
  const open=()=>GenesisPictures({locateFile:f=>HOME+f}).then(m=>{
    board=document.createElement('canvas');board.id='genesis-pictures';board.hidden=true;document.body.append(board);
    const name=m.stringToNewUTF8('#'+board.id),ok=m._pictures_open(name);m._free(name);if(!ok)throw Error('no WebGL 2');
    board.addEventListener('webglcontextlost',()=>{board.remove();engine=null;state=++tries<3?'none':'dead';});
    engine=m;m.room=0;state='ready';for(const [c,[o,opt]] of [...waiting])if(c.isConnected&&c.width>1)paint(c,o,opt);waiting.clear();later.splice(0).forEach(f=>f());
  }).catch(fail);
  if(window.GenesisPictures){open();return;}
  const s=document.createElement('script');s.src=HOME+'pictures.js';s.onload=open;s.onerror=()=>fail('no '+s.src);document.head.append(s);
}
const ready=()=>{if(state==='none')load();return state==='ready';};
const S=(()=>{const v=[-.56,.38,.72],l=Math.hypot(...v);return v.map(x=>x/l);})();
// The block of examples/world/Look.h, vector by vector.
function numbers(o,size,opt,to,at){
  [[opt.fill||.86,o.turn+(opt.turn||0),o.seed,2/size],[o.kind,size>300?8:size>110?6:4],o.star,opt.sun||S,o.c0,o.c1,o.c2,o.c3,o.air,o.cloud,o.glow,o.gas,o.land,o.heat,o.sky].forEach((v,i)=>{for(let j=0;j<4;j++)to[at+i*4+j]=v[j]||0;});
}
function draw(looks,cell,row,opt){                  // looks into the board, cells row by row from its top left
  const n=looks.length*SIZE,w=row*cell;if(engine.room<n){engine._free(engine.at||0);engine.at=engine._malloc(n*4);engine.room=n;}
  if(board.width!==w||board.height!==w)board.width=board.height=w;
  const f=engine.HEAPF32,at=engine.at>>2;looks.forEach((o,i)=>numbers(o,cell,opt,f,at+i*SIZE));engine._pictures_draw(engine.at,looks.length,cell,w,w);
}
function paint(canvas,o,opt={}){
  const n=canvas.width,g=canvas.getContext('2d');g.clearRect(0,0,n,n);
  if(!ready()){if(state==='loading')waiting.set(canvas,[o,opt]);flat(g,o,n/2,n/2,n/2*(opt.fill||.86));return;}
  draw([o],n,1,opt);g.drawImage(board,0,0);
}
const css=c=>'rgb('+c.map(x=>Math.round(255*Math.pow(clamp(x,0,1),1/2.2))).join()+')';
function flat(g,o,x,y,r){const q=g.createRadialGradient(x-r*.4,y-r*.35,r*.1,x,y,r),c=o.sky[0]>.9?o.cloud:o.land[0]>.5?o.c3:o.c1;q.addColorStop(0,css(c.map(v=>v*1.7)));q.addColorStop(.6,css(c));q.addColorStop(1,'#05070c');g.fillStyle=q;g.beginPath();g.arc(x,y,r,0,7);g.fill();}
function sheet(looks,cell,done){
  const cols=Math.ceil(Math.sqrt(looks.length)),c=document.createElement('canvas');c.width=c.height=cols*cell;const g=c.getContext('2d');let i=0;const row=16;
  const plain=()=>{looks.forEach((o,j)=>flat(g,o,(j%cols+.5)*cell,(Math.floor(j/cols)+.5)*cell,cell*.45));done({canvas:c,cols,cell,count:looks.length,ready:true});};
  const part=()=>{const t=performance.now();
    if(!ready()){if(state==='loading')later.push(part);else plain();return;}
    while(i<looks.length&&performance.now()-t<12&&engine){const some=looks.slice(i,i+row*row);draw(some,cell,row,{fill:.92});
      for(let j=0;j<some.length;j++,i++){const x=(i%cols)*cell,y=Math.floor(i/cols)*cell;g.clearRect(x,y,cell,cell);g.drawImage(board,(j%row)*cell,Math.floor(j/row)*cell,cell,cell,x,y,cell,cell);}}
    done({canvas:c,cols,cell,count:i,ready:i>=looks.length});if(i<looks.length)setTimeout(part,8);};
  if(!ready()&&state==='loading')plain();
  part();
}
window.GenesisView={look,paint,sheet};
})();
