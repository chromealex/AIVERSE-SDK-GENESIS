// The sky behind a page header: the planet from its orbit.
//
//   const space = GenesisSpace.mount(header, {gap: element, caption: element, cut: 0.62, anchor: {x, y, radius}, live: true, dive: element});
//   space.show({base: 'mars/', globe: true, environment, starK, clock});   // globe: base + 'globe/' has the generator's files
//
// `clock` is the world for the panel of daytime.js: {id, set, dayHours, locked, periodDays, pressurePa}.
//
// `dive` gets a button that opens the planet over the whole window, where wheel, pinch and mouse take the
// visitor down to the ground; on the page itself the planet only turns and never takes the scroll.
//
// With `globe` the header shows globe/orbit.jpg at once and then the live view of orbit.js
// (GenesisOrbit.mount). Without it, or while nothing has loaded, only the lit rim of the air is
// drawn: its colour and thickness follow the model's pressure, gravity, dryness and star; the
// surface stays dark, because this file knows nothing about it.
(function(){
'use strict';
const T=window.T||(t=>t);   // i18n.js, when the page has it
const here=(document.currentScript&&document.currentScript.src||'').replace(/[^/]*$/,'');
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
  const still=document.createElement('canvas'),photo=document.createElement('img'),live=document.createElement('canvas');
  photo.alt='';photo.hidden=true;live.hidden=true;box.append(still,photo,live);header.prepend(box);
  const down=opt.dive?dive():null;
  let now=null,view=null,turn=0;
  // Where the planet stands, in shares of the header: right of the text, or in the gap on a phone.
  function anchor(){
    if(box.classList.contains('dive'))return {x:.5,y:.5,radius:Math.min(window.GenesisDaytime?.34:.4,box.clientWidth*.44/box.clientHeight)};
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
    if(view&&view.layout)view.layout(a);
  }
  function dive(){
    const css=document.createElement('style');css.textContent=`.space.dive{position:fixed;inset:0;z-index:60;background:#04060a;transform:none!important}
.space.dive~*{visibility:hidden}.dive-bar{position:fixed;z-index:61;left:0;right:0;bottom:0;padding:18px max(20px,3.6vw) max(18px,env(safe-area-inset-bottom));display:flex;flex-wrap:wrap;gap:10px 28px;align-items:center;color:#fff;font:400 16px/1.35 Geologica,system-ui,sans-serif;background:linear-gradient(transparent,#04060ad9 40%)}
.dive-bar{pointer-events:none}.dive-bar button{pointer-events:auto}@media(max-width:760px),(max-height:500px){.dive-bar{font-size:14px}.dive-bar i{display:none}}
.dive-bar b{font-weight:500;font-size:24px;min-width:7em;font-variant-numeric:tabular-nums}.dive-bar span{flex:1 1 260px;max-width:60ch}
.dive-go,.dive-bar button{font:500 17px Geologica,system-ui,sans-serif;min-height:56px;padding:0 28px;border-radius:99px;border:1.5px solid #ffffff80;background:#04060a80;color:#fff;cursor:pointer;transition:transform .2s,background-color .2s}.dive-go:hover,.dive-bar button:hover{background:#fff;color:#04060a}
body.diving{overflow:hidden}`;document.head.append(css);
    const go=document.createElement('button');go.type='button';go.className='dive-go';go.textContent=T('Спуститься к планете');go.hidden=true;opt.dive.append(go);
    const bar=document.createElement('div');bar.className='dive-bar';bar.hidden=true;bar.style.display='none';
    const touch=matchMedia('(pointer:coarse)').matches;
    bar.innerHTML=`<b></b><span>${T(touch?'Разведите два пальца, чтобы приблизиться, одним пальцем двигайте планету.':'Колесо приближает до самой земли, мышь двигает планету, правая кнопка наклоняет взгляд.')} <i style="font-style:normal"></i></span><button type="button">${T('Вернуться')}</button>`;
    document.body.append(bar);const high=bar.querySelector('b'),stay=header.style.zIndex;let kept=null;
    const clock=window.GenesisDaytime&&window.GenesisDaytime.mount(document.body,{open:true,view:()=>view});   // the time of day, when the page has daytime.js
    const lamp=window.GenesisLamp&&window.GenesisLamp.mount(document.body,{view:()=>view});   // a searchlight for the dark side, lamp.js
    if(window.GenesisDetail)window.GenesisDetail.mount(document.body,{alone:true,view:()=>view,idle:()=>bar.hidden});   // how sharp the ground is by now
    if(window.GenesisThermometer)window.GenesisThermometer.mount(document.body,{alone:true,view:()=>view,idle:()=>bar.hidden||!view||view.state().orbit});   // how warm it is there
    const set=on=>{
      if(!view)return;if(on)scrollTo({top:0,behavior:'instant'});
      box.classList.toggle('dive',on);document.body.classList.toggle('diving',on);header.style.zIndex=on?60:stay;
      if(on)box.removeAttribute('aria-hidden');else box.setAttribute('aria-hidden','true');
      bar.hidden=!on;bar.style.display=on?'':'none';bar.querySelector('i').textContent=view.caption||'';
      view.o.onFrame=on?v=>{const t=window.GenesisOrbit.distanceText(v.altitude);if(t!==kept)high.textContent=kept=t;}:null;
      view.interact(on);draw();if(lamp)on?lamp.show():lamp.hide();if(clock){if(on&&now.clock)clock.show(now.clock);else clock.hide();}(on?live:go).focus({preventScroll:true});};
    go.onclick=()=>set(true);bar.querySelector('button').onclick=()=>set(false);
    addEventListener('keydown',e=>{if(e.key==='Escape'&&!bar.hidden)set(false);});
    return go;
  }
  function say(t){if(opt.caption){opt.caption.textContent=t;opt.caption.hidden=!t;}}
  function script(){
    if(window.GenesisOrbit)return Promise.resolve();
    return script.once=script.once||new Promise((ok,no)=>{const s=document.createElement('script');s.src=here+'orbit.js';s.onload=ok;s.onerror=()=>no(new Error('orbit.js'));document.head.append(s);});
  }
  async function show(p){
    const mine=++turn;now=p;if(down)down.hidden=true;photo.hidden=true;live.hidden=true;draw();
    say(p.globe?'':T('Пока виден только край планеты: цвет и толщина каймы — из модели воздуха, поверхность не показана.'));
    if(!p.globe){if(view){view.dispose();view=null;}return;}
    const maps=p.base+'globe/';
    photo.onload=()=>{if(mine===turn&&live.hidden){photo.hidden=false;draw();}};photo.src=maps+'orbit.jpg';
    if(opt.live===false)return;
    try{
      await script();if(mine!==turn)return;
      if(view)await view.show(maps);
      else view=await window.GenesisOrbit.mount(live,{maps,anchor:anchor(),interactive:false});
      if(mine!==turn)return;
      live.hidden=false;photo.hidden=true;if(down)down.hidden=false;draw();say(view.caption||'');
    }catch(e){if(mine===turn&&view){view.dispose();view=null;}}   // no WebGL 2: the picture stays
  }
  new ResizeObserver(draw).observe(box);
  return {show,draw};
}
window.GenesisSpace={mount,starColour};
})();
