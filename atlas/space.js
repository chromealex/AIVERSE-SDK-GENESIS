// The sky behind a page header: the planet from its orbit.
//
//   const space = GenesisSpace.mount(header, {gap: element, caption: element, cut: 0.62, anchor: {x, y, radius}});
//   space.show({base: 'mars/', globe: true, environment, starK});   // globe: base + 'globe/' has the generator's files
//
// With `globe` the header shows the portrait globe/orbit.jpg. Without it, or while it has not loaded, only the lit rim
// of the air is drawn: its colour and thickness follow the model's pressure, gravity, dryness and star; the surface
// stays dark, because this file knows nothing about it. The live planet is the site's main screen, drawn by AIVERSE.
(function(){
'use strict';
const T=window.T||(t=>t);   // i18n.js, when the page has it
const mix=(a,b,t)=>a.map((x,i)=>x+(b[i]-x)*t);
const css=(c,a)=>`rgba(${c.map(x=>Math.round(255*Math.max(0,Math.min(1,x)))).join(',')},${a})`;
const starColour=k=>window.GenesisStar.colour(k);   // star.js: one colour for the page and the sky of the planet
// The rim: how much air stands above the ground (pressure over gravity, Earth = 1) and what colours it.
function rim(e,starK){
  const column=(e.pressurePa||0)/101325/Math.max(.05,(e.gravityMilliG||1000)/1000);
  const star=starColour(starK||5772);
  const dry=(e.oceanPermille||0)<=0&&(e.rainMm||0)<=0;
  let c=[.38,.64,1];
  if(column>20)c=[1,.9,.68];                          // a deep cloud deck: white-yellow
  else if(dry)c=[.93,.68,.47];                        // dust
  else c=mix(c,[.86,.93,1],Math.min(1,Math.max(0,column-1)/8));
  return {colour:c.map((x,i)=>x*star[i]),strength:column<1e-4?.0:Math.min(1,.35+.3*Math.log10(1+column*30)/1.5),
          width:.018+.02*Math.min(1,Math.log10(1+column)),star};
}
function mount(header,opt){
  opt=opt||{};
  const box=document.createElement('div');box.className='space';box.setAttribute('aria-hidden','true');
  const still=document.createElement('canvas'),photo=document.createElement('img');
  photo.alt='';photo.hidden=true;box.append(still,photo);header.prepend(box);
  let now=null,turn=0;
  // Where the planet stands, in shares of the header: right of the text, or in the gap on a phone.
  function anchor(){
    if(opt.anchor)return opt.anchor;
    const w=box.clientWidth,h=box.clientHeight,g=opt.gap&&opt.gap.offsetHeight>0?opt.gap.getBoundingClientRect():null;
    if(g){const b=box.getBoundingClientRect();return {x:.5,y:(g.top-b.top+g.height*.5)/h,radius:Math.min(g.height*.44,w*.44)/h};}
    // A tall header keeps the planet on the first screen.
    const s=Math.min(h,innerHeight||h),r=Math.min(s*(opt.cut||.52),w*.24);
    return {x:1-r*.86/w,y:Math.min(h*.5,s*.54)/h,radius:r/h};
  }
  function draw(){
    if(!now||!box.clientWidth)return;
    const w=box.clientWidth,h=box.clientHeight,d=Math.min(2,devicePixelRatio||1),a=anchor();
    still.width=w*d;still.height=h*d;
    const g=still.getContext('2d');g.scale(d,d);g.fillStyle='#04060a';g.fillRect(0,0,w,h);
    let seed=7;const rnd=()=>(seed=(seed*16807)%2147483647)/2147483647;
    for(let i=0;i<w*h/5200;i++){const m=rnd();g.fillStyle=`rgba(255,255,255,${.12+.6*m*m*m})`;const s=.5+m*m*.9;g.fillRect(rnd()*w,rnd()*h,s,s);}
    const x=a.x*w,y=a.y*h,r=a.radius*h;
    if(photo.hidden){
      const k=rim(now.environment||{},now.starK),lx=-.62,ly=-.78;      // light from the upper left
      const out=r*(1+k.width*3.2),halo=g.createRadialGradient(x,y,r*.985,x,y,out);
      halo.addColorStop(0,css(k.colour,k.strength));halo.addColorStop(.3,css(k.colour,k.strength*.42));halo.addColorStop(1,css(k.colour,0));
      const air=document.createElement('canvas');air.width=still.width;air.height=still.height;
      const q=air.getContext('2d');q.scale(d,d);q.fillStyle=halo;q.beginPath();q.arc(x,y,out,0,7);q.fill();
      const body=q.createRadialGradient(x+lx*r*.5,y+ly*r*.5,r*.4,x,y,r);
      q.globalCompositeOperation='source-over';q.fillStyle='#05070b';q.beginPath();q.arc(x,y,r,0,7);q.fill();
      body.addColorStop(0,css(k.colour,0));body.addColorStop(.8,css(k.colour,k.strength*.06));body.addColorStop(1,css(mix(k.colour,[1,1,1],.35),Math.max(.25,k.strength)*.75));
      q.fillStyle=body;q.beginPath();q.arc(x,y,r,0,7);q.fill();
      const lit=q.createLinearGradient(x+lx*r,y+ly*r,x-lx*r,y-ly*r);
      lit.addColorStop(0,'rgba(0,0,0,1)');lit.addColorStop(.42,'rgba(0,0,0,.5)');lit.addColorStop(.72,'rgba(0,0,0,0)');
      q.globalCompositeOperation='destination-in';q.fillStyle=lit;q.fillRect(0,0,w,h);
      g.fillStyle='#04060a';g.beginPath();g.arc(x,y,r,0,7);g.fill();
      g.setTransform(1,0,0,1,0,0);g.drawImage(air,0,0);
    }else{
      // orbit.jpg holds the whole planet in its centre; `disc` is the planet's radius over the picture's height.
      const ph=r/(now.disc||.4),pw=ph*photo.naturalWidth/photo.naturalHeight;
      Object.assign(photo.style,{height:ph+'px',width:pw+'px',left:x-pw/2+'px',top:y-ph/2+'px'});
    }
  }
  function say(t){if(opt.caption){opt.caption.textContent=t;opt.caption.hidden=!t;}}
  function show(p){
    const mine=++turn;now=p;photo.hidden=true;draw();
    say(p.globe?'':T('Пока виден только край планеты: цвет и толщина каймы — из модели атмосферы, поверхность не показана.'));
    if(p.globe){photo.onload=()=>{if(mine===turn){photo.hidden=false;draw();}};photo.src=p.base+'globe/orbit.jpg';}
  }
  new ResizeObserver(draw).observe(box);
  return {show,draw};
}
window.GenesisSpace={mount,starColour};
})();
