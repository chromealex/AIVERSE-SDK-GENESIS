// Two glass sticks for fingers. The left one flies and swims, the right one turns the head. They stand over the picture near
// the ground, under water and inside the giants; from orbit fingers turn the planet itself and there are none.
//
//   GenesisTouch.mount(parent, {view: () => view, idle: () => false});   // -> {box, words(), dispose()}
//
// A viewer gives two methods, both with shares of a full stroke, -1..1, and the seconds since the last call (the last one of a stroke carries zeros):
// `drive(x, y, dt)`, x to the right, y ahead, and `gaze(x, y, dt)`, x to the right, y up. A viewer whose object cannot be
// flown over right now answers `steers` with false. From `state()` the sticks read `altitude`, `orbit` and `dive`.
//
// On a phone the picture near the ground takes the whole screen, upright and on its side: the class `pilot` on the main screen,
// its rules are here. What does not help to fly hides until the camera is back in orbit.
(function(){
'use strict';
if(window.GenesisTouch)return;
const T=window.T||(s=>s),clamp=(x,a,b)=>Math.max(a,Math.min(b,x));
const DEAD=.1,IN=.35,OUT=.5;                       // rest of the thumb; the sticks come below this height in radii and leave above the other
// Gentle near the middle, whole at the rim: a thumb is not a mouse.
function stroke(dx,dy,reach){const l=Math.hypot(dx,dy)/reach;if(l<=DEAD)return [0,0];const k=Math.pow(Math.min(1,(l-DEAD)/(1-DEAD)),1.7)/(l*reach);return [dx*k,-dy*k];}
// Near enough to fly: `was` keeps the answer from flickering at the border.
function low(s,R,was){return !!s&&!s.orbit&&isFinite(s.altitude)&&(!!s.dive||!!s.rings||s.altitude<R*(was?OUT:IN));}

const CSS=`.sticks{position:absolute;z-index:5;inset:auto 0 0;height:0;pointer-events:none;--stick:clamp(108px,15vmax,132px);--foot:calc(18px + env(safe-area-inset-bottom,0px));--side:18px}
.stick.glass{--glass-r:50%;position:absolute;bottom:var(--foot);width:var(--stick);height:var(--stick);touch-action:none;pointer-events:auto;opacity:0;visibility:hidden;transform:scale(.8);transition:opacity .3s,transform .3s,visibility 0s .3s;-webkit-user-select:none;user-select:none;-webkit-touch-callout:none;-webkit-tap-highlight-color:transparent}
.sticks.on .stick{opacity:1;visibility:visible;transform:none;transition:opacity .3s,transform .3s}
.stick.go{left:calc(var(--side) + env(safe-area-inset-left,0px))}.stick.look{right:calc(var(--side) + env(safe-area-inset-right,0px))}
.stick::after{content:"";position:absolute;inset:-14px;border-radius:50%}
.stick svg{position:absolute;inset:0;width:100%;height:100%;fill:none;stroke:currentColor;stroke-width:2.4;stroke-linecap:round;stroke-linejoin:round;opacity:.75;pointer-events:none}
.stick i{position:absolute;left:50%;top:50%;width:44%;height:44%;margin:-22%;border-radius:50%;display:grid;place-items:center;pointer-events:none;background:radial-gradient(circle at 36% 28%,#fff,#dfe6f3 55%,#b9c5dc);color:#0b1330;box-shadow:0 4px 14px #0007,inset 0 -2px 5px #0002;transition:transform .16s cubic-bezier(.2,1.3,.4,1)}
.stick.held i{transition:none}.stick i svg{position:static;width:56%;height:56%;opacity:1;stroke-width:1.9}
.steering{overflow:hidden!important}
@media(prefers-reduced-motion:reduce){.stick.glass,.sticks.on .stick,.stick i{transition:none}}
/* The main screen of a phone while one flies. */
@media(max-width:820px),(max-height:500px){
.explore.pilot{position:fixed;inset:0;z-index:50;height:100vh;height:100dvh;min-height:0;padding:0;--stick:clamp(108px,15vmax,132px);--low:calc(18px + env(safe-area-inset-bottom,0px));--left:calc(18px + env(safe-area-inset-left,0px));--right:calc(12px + env(safe-area-inset-right,0px));--top:env(safe-area-inset-top,0px)}
.explore.pilot .sky{height:100%}
.explore.pilot>:is(.dial,.name,.gauges,.galaxy,.spots,.under,.article,.small-bodies),.explore.pilot .bar>:not(.logo,.sound){display:none!important}
.explore.pilot .bar{height:auto;padding:calc(6px + var(--top)) var(--left) 0;flex-wrap:nowrap}.explore.pilot .bar .logo{margin-right:0}
.explore.pilot .lift{right:var(--right);top:calc(64px + var(--top));transform:none}.explore.pilot .rod{height:clamp(96px,20vh,190px)}
.explore.pilot>.here{left:var(--left);top:auto;bottom:calc(var(--low) + var(--stick) + 74px);width:76px}
.explore.pilot>.spot{left:var(--left);right:auto;top:auto;bottom:calc(var(--low) + var(--stick) + 16px);max-width:calc(100% - 36px)}
.explore.pilot>.lamp{left:calc(var(--left) + 90px);top:auto;bottom:calc(var(--low) + var(--stick) + 84px)}
.explore.pilot .foot{left:0!important;right:0!important;top:auto;bottom:calc(var(--low) + var(--stick)/2 - 28px);align-items:center}
.explore.pilot #home{width:56px;min-height:56px;height:56px;padding:0;font-size:0;border-radius:50%;color:#f6f8fc;background:linear-gradient(160deg,#ffffff2e,#ffffff0a 42%,#ffffff17),#10162663;-webkit-backdrop-filter:blur(14px) saturate(1.7);backdrop-filter:blur(14px) saturate(1.7);box-shadow:inset 0 1px 1px #ffffff73,inset 0 -1px 1px #ffffff2b,0 6px 20px #0005}
.explore.pilot #home::before{content:"";display:block;width:34px;height:34px;margin:auto;background:currentColor;-webkit-mask:var(--orbit) center/contain no-repeat;mask:var(--orbit) center/contain no-repeat;--orbit:url("data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 32 32' fill='none' stroke='%23000' stroke-width='2' stroke-linecap='round'%3E%3Ccircle cx='16' cy='16' r='5.5' fill='%23000' stroke='none'/%3E%3Cellipse cx='16' cy='16' rx='14' ry='6' transform='rotate(-28 16 16)'/%3E%3Ccircle cx='27' cy='7.4' r='2.6' fill='%23000' stroke='none'/%3E%3C/svg%3E")}
.explore.pilot>.daytime{position:absolute;margin:0;max-width:320px;top:calc(62px + var(--top));left:var(--left);right:84px}
.explore.pilot>.daytime .in{grid-template-columns:auto minmax(0,1fr) auto;gap:0 8px;padding:6px}.explore.pilot>.daytime :is(output,.signs,.words,.today){display:none}
.explore.pilot>.daytime .run{width:40px;height:40px;grid-column:1;grid-row:1}.explore.pilot>.daytime .side{grid-column:3;grid-row:1}.explore.pilot>.daytime .side button{width:40px;height:40px}.explore.pilot>.daytime .sky-day{grid-column:2;grid-row:1;height:44px}
.explore.pilot>.daytime.fixed .in{grid-template-columns:minmax(0,1fr) auto}.explore.pilot>.daytime.fixed .sky-day{grid-column:1}.explore.pilot>.daytime.fixed .side{grid-column:2}
.explore.pilot :is(.sea-panel,.dive-panel){top:calc(132px + var(--top));left:var(--left)}
.explore.pilot>.spot{font-size:14px;padding:0 12px}.explore.pilot>.spot span{overflow:hidden;text-overflow:ellipsis}.explore.pilot>.spot svg{flex:none}
.explore.pilot .thermo{right:calc(var(--right) + 104px);top:calc(150px + var(--top));transform:none;height:clamp(84px,17vh,170px)}
.explore.pilot>.detail{top:auto;right:var(--right);bottom:calc(var(--low) + var(--stick) + 88px)}
.explore.pilot :is(.rod span,.foot details,.sea-strip,.sea-names,.sea-bead,.sea-note,.dive-strip,.dive-names,.dive-bead,.dive-note),.explore.pilot.deep .thermo{display:none}
}
@media(max-height:500px){
.explore.pilot .rod{height:44px}.explore.pilot .lift{top:calc(8px + var(--top));flex-direction:row-reverse;align-items:flex-start;gap:12px}.explore.pilot .lift output{width:auto;padding-top:4px}
.explore.pilot>.daytime{top:calc(8px + var(--top));left:calc(50% - 170px);right:auto;width:260px}
.explore.pilot>.here{bottom:calc(var(--low) + var(--stick) + 22px);width:70px}.explore.pilot>.lamp{bottom:calc(var(--low) + var(--stick) + 28px);left:calc(var(--left) + 82px)}
.explore.pilot>.spot{left:calc(50% + 40px);bottom:var(--low);max-width:calc(50% - var(--stick) - 76px)}.explore.pilot .foot{bottom:var(--low)}
.explore.pilot .thermo{right:calc(var(--right) + 236px);top:calc(86px + var(--top));height:96px}.explore.pilot .thermo .pane{display:none}.explore.pilot :is(.sea-panel,.dive-panel){top:calc(64px + var(--top));bottom:auto;width:44vw}.explore.pilot .sea-panel b{display:none}
.explore.pilot>.detail{top:calc(170px + var(--top));bottom:auto}.explore.pilot .lift .detail{top:calc(100% + 10px)}
}
/* On its side with the bars of the browser: 250 pixels are left. */
@media(max-height:300px){
.sticks{--stick:92px;--foot:10px}.explore.pilot{--stick:92px;--low:10px}
.explore.pilot :is(.rod,.here),.explore.pilot>.here{display:none}.explore.pilot .lift .detail{display:none}
.explore.pilot>.detail{top:calc(62px + var(--top));right:calc(var(--right) + 76px)}
}
/* The overview of a phone on its side. */
@media(max-height:500px) and (min-width:821px){.explore:not(.pilot){min-height:0}.explore:not(.pilot) .gauges{display:block;overflow-y:auto;scrollbar-width:none}.explore:not(.pilot) .gauge{height:136px;border-right:0;padding-left:0}.explore:not(.pilot) :is(.name p,.spots,.foot){display:none}.explore:not(.pilot) .sets{top:60px;gap:0 16px}.explore:not(.pilot) .sets button{font-size:14px}.explore:not(.pilot) .wheel{top:110px}.explore:not(.pilot) .rod{height:70px}.explore:not(.pilot) .lift{top:142px;transform:none}.explore:not(.pilot)>.daytime .side{display:none!important}.explore:not(.pilot)>.galaxy{display:none}}`;
const DIRS='<svg viewBox="0 0 100 100" aria-hidden="true"><path d="M44 13l6-6 6 6M44 87l6 6 6-6M13 44l-6 6 6 6M87 44l6 6-6 6"/></svg>';
const ICON={go:'<svg viewBox="0 0 24 24" aria-hidden="true"><path d="M12 3.2l7 16.6-7-3.9-7 3.9z"/></svg>',look:'<svg viewBox="0 0 24 24" aria-hidden="true"><path d="M2.6 12S6 5.8 12 5.8 21.4 12 21.4 12 18 18.2 12 18.2 2.6 12 2.6 12z"/><circle cx="12" cy="12" r="2.8" fill="currentColor"/></svg>'};
const NAME={go:'Лететь и плыть',look:'Повернуть взгляд'};

function mount(parent,o){
  if(!document.getElementById('touch-css')){const s=document.createElement('style');s.id='touch-css';s.textContent=CSS;document.head.append(s);}
  const box=document.createElement('div');box.className='sticks';parent.append(box);
  const coarse=matchMedia('(pointer:coarse)');let fingers=coarse.matches,on=false,near=false,raf=0,then=0;const sticks={};
  const able=v=>v&&v.drive&&v.gaze&&v.steers!==false;
  for(const kind of ['go','look']){
    const e=document.createElement('div');e.className='stick glass '+kind;e.setAttribute('role','group');e.innerHTML=DIRS+'<i>'+ICON[kind]+'</i>';box.append(e);
    const knob=e.lastChild,s=sticks[kind]={e,id:null,want:[0,0],is:[0,0]};
    const move=q=>{const r=e.getBoundingClientRect(),R=r.width*.34;let x=q.clientX-r.left-r.width/2,y=q.clientY-r.top-r.height/2;const l=Math.hypot(x,y);s.want=stroke(x,y,R);if(l>R){x*=R/l;y*=R/l;}knob.style.transform=`translate(${x.toFixed(1)}px,${y.toFixed(1)}px)`;run();};
    s.free=()=>{s.id=null;s.want=[0,0];e.classList.remove('held');knob.style.transform='';};
    e.addEventListener('pointerdown',q=>{if(s.id!==null)return;q.preventDefault();q.stopPropagation();s.id=q.pointerId;try{e.setPointerCapture(q.pointerId);}catch(_){}e.classList.add('held');move(q);});
    e.addEventListener('pointermove',q=>{if(q.pointerId===s.id)move(q);});
    for(const n of ['pointerup','pointercancel','lostpointercapture'])e.addEventListener(n,q=>{if(q.pointerId===s.id)s.free();});
    for(const n of ['contextmenu','touchstart'])e.addEventListener(n,q=>q.preventDefault(),{passive:false});
  }
  function run(){if(!raf){then=performance.now();raf=requestAnimationFrame(step);}}
  function step(t){
    raf=0;const v=on?o.view():null,dt=clamp((t-then)/1000,0,.4),k=1-Math.exp(-dt*11);then=t;let busy=false;
    for(const kind of ['go','look']){const s=sticks[kind],went=s.is[0]||s.is[1];s.is=s.is.map((x,i)=>{const n=x+(s.want[i]-x)*k;return s.want[i]||Math.abs(n)>.004?n:0;});if(!went&&!s.want[0]&&!s.want[1])continue;busy=true;if(able(v)&&dt)v[kind==='go'?'drive':'gaze'](s.is[0],s.is[1],dt);}
    if(busy)raf=requestAnimationFrame(step);
  }
  function look(){
    const v=fingers&&!(o.idle&&o.idle())?o.view():null;let s=null;try{s=v&&v.state();}catch(_){}     // between two worlds a view has no state yet
    const inner=v&&v.live||v,R=s&&s.radius||inner&&inner.R||1737400;near=low(s,R,near);const now=near&&able(v);
    if(now!==on){on=now;box.classList.toggle('on',on);box.setAttribute('aria-hidden',!on);if(!on)for(const q of Object.values(sticks)){q.free();q.is=[0,0];}}
    if(o.near)o.near(near&&(able(v)||!!(v&&v.canvas&&v.canvas.dataset&&v.canvas.dataset.solarMinutes)),!!(s&&s.dive));      // the lunar demo has sticks of its own
  }
  function words(){for(const k in sticks)sticks[k].e.setAttribute('aria-label',T(NAME[k]));}
  const touched=e=>{const f=e.pointerType==='touch'||e.pointerType==='mouse'&&coarse.matches;if(f!==fingers&&(f||e.pointerType==='mouse')){fingers=f;look();}};    // a laptop with a touch screen gets them with the first touch
  addEventListener('pointerdown',touched,{capture:true,passive:true});const beat=setInterval(()=>{if(!document.hidden)look();},150),drop=()=>{for(const q of Object.values(sticks))q.free();};addEventListener('blur',drop);words();
  return {box,words,look,get on(){return on;},dispose(){clearInterval(beat);cancelAnimationFrame(raf);removeEventListener('pointerdown',touched,true);removeEventListener('blur',drop);if(o.near)o.near(false);box.remove();}};
}
const api=window.GenesisTouch={mount,stroke,low};if(typeof module!=='undefined')module.exports=api;
const top=document.querySelector('.explore#top');
if(top){let view=null,held=false;const root=document.documentElement;
  const sticks=api.site=mount(top,{view:()=>view,idle:()=>{const f=window.GENESIS_EXPLORE&&window.GENESIS_EXPLORE.flight;return !!(f&&f.flying);},near(v,deep){top.classList.toggle('deep',v&&deep);if(v===held)return;held=v;top.classList.toggle('pilot',v);root.classList.toggle('steering',v&&matchMedia('(max-width:820px),(max-height:500px)').matches);}});
  addEventListener('genesis:leave',()=>{view=null;sticks.look();});addEventListener('genesis:land',e=>{view=e.detail.view;sticks.look();});if(T.onchange)T.onchange(()=>sticks.words());}
})();
