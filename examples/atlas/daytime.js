// Local time on the globe: what hour it is under the camera, how long the day is, and a slider that turns it.
//
//   const clock = GenesisDaytime.mount(parent, {view: () => view});   // view: GenesisOrbit or GenesisSolar
//   clock.show({id, dayHours, locked, periodDays, parent, pressurePa, set}); clock.hide();
//
// The hour is the local solar time in the middle of the view: noon is when the star stands highest, a local hour is
// 1/24 of the day. The slider moves the star over the planet; day and night follow from the latitude and from where
// the star stands, so the words always agree with the picture. A planet that always turns one side to its star has no
// time of day: there the same slider carries the camera from the night side to the day side.
// On the main screen the panel mounts itself and listens to genesis:land and genesis:leave.
(function(){
'use strict';
const T=window.T||Object.assign((t,v)=>t.replace(/\{(\w+)\}/g,(m,k)=>v&&k in v?v[k]:m),{num:(x,d=0)=>x.toLocaleString('ru-RU',{maximumFractionDigits:d}),locale:'ru-RU'});
const RAD=Math.PI/180,clamp=(x,a,b)=>Math.max(a,Math.min(b,x)),wrap=x=>((x+540)%360+360)%360-180,day24=h=>((h%24)+24)%24;
const latOf=d=>Math.asin(clamp(d[1]/Math.hypot(...d),-1,1))/RAD,lonOf=d=>Math.atan2(-d[2],d[0])/RAD;
const dirOf=(la,lo)=>[Math.cos(la*RAD)*Math.cos(lo*RAD),Math.sin(la*RAD),-Math.cos(la*RAD)*Math.sin(lo*RAD)];
const DAY_MINUTE=60000;                         // the slider's own run: a whole day in a minute

// Which way the star crosses the sky of the map: east to west (1), or west to east where the planet turns backwards.
const sense=w=>/^(venus|uranus|triton)$/.test(w.id)||w.parent==='uranus'?-1:1;
// Hours of light at a latitude with the star over `dec`: 0 in the polar night, 24 in the polar day.
function light(lat,dec){const c=-Math.tan(clamp(lat,-89.9,89.9)*RAD)*Math.tan(dec*RAD);return c>=1?0:c<=-1?24:Math.acos(c)/RAD/7.5;}
const hourAt=(lon,sun,s)=>day24(12+s*wrap(lon-sun)/15),sunAt=(lon,hour,s)=>wrap(lon-s*(hour-12)*15);
// The point of the Earth under the Sun at a moment, to about 0.02 degrees (Astronomical Almanac, low precision).
function overEarth(ms){
  const n=ms/864e5+2440587.5-2451545,g=(357.528+.9856003*n)*RAD,L=280.46+.9856474*n,l=(L+1.915*Math.sin(g)+.02*Math.sin(2*g))*RAD,e=(23.439-4e-7*n)*RAD;
  const ra=Math.atan2(Math.cos(e)*Math.sin(l),Math.cos(l))/RAD;return dirOf(Math.asin(Math.sin(e)*Math.sin(l))/RAD,wrap(ra-(280.46062+360.98564737*n)));
}
// How far from the equator the star can stand: the tilt of the axis; a moon leans with its planet.
function lean(w,bodies){
  if(w.id==='moon')return 1.54;const of=id=>{const b=bodies&&bodies.get(id),t=b&&b.facts&&b.facts.tiltDeg;return t==null?null:t>90?180-t:t;};
  const own=of(w.id),host=w.parent&&of(w.parent);if(own==null&&host==null)return 23.44;return Math.min(90,(own||0)+(host||0));
}
const span=(hours,short)=>lasts(hours,short).replace(/ /g,'\u00a0');   // a number stays with its unit
function lasts(hours,short){                     // a length of time in the units of the Earth
  const m=Math.round(hours*60);if(m<60)return T('{m} мин',{m});
  if(hours<48){const h=Math.floor(m/60),r=m%60;return r?T('{h} ч {m} мин',{h,m:r}):T('{h} ч',{h});}
  return T(short?'{d} сут.':'{d} земных суток',{d:T.num(hours/24,hours<2400?1:0)});
}
const face=h=>{const m=Math.floor(day24(h)*60+1e-6)%1440;return String(m/60|0).padStart(2,'0')+':'+String(m%60).padStart(2,'0');};

const CSS=`.daytime{position:absolute;z-index:4;display:grid;grid-template-columns:auto auto minmax(90px,1fr) auto;align-items:center;gap:0 12px;color:#f3f6fb;font-size:14px;line-height:1.35;text-align:left;transition:background .4s,top .4s}
.daytime[hidden]{display:none}.daytime button{height:44px;border:0;background:none;color:inherit;font:inherit;cursor:pointer;padding:0}
.daytime .run{width:44px;border-radius:50%;border:1px solid #ffffff59;background:#0006;display:grid;place-items:center}.daytime .run:hover{background:#fff;color:#000}.daytime .run svg{width:16px;height:16px;fill:currentColor}
.daytime .run[aria-pressed=false] .halt,.daytime .run[aria-pressed=true] .go-on{display:none}
.daytime output{font-size:26px;font-weight:500;line-height:1;letter-spacing:-.02em;font-variant-numeric:tabular-nums;white-space:nowrap;text-shadow:0 0 10px #000}.daytime.fixed output{font-size:19px;letter-spacing:0;grid-column:1/3}.daytime.fixed .run{display:none}
.daytime input{-webkit-appearance:none;appearance:none;width:100%;height:44px;margin:0;background:none;cursor:ew-resize;touch-action:none}
.daytime input::-webkit-slider-runnable-track{height:8px;border-radius:9px;background:var(--sky)}.daytime input::-moz-range-track{height:8px;border-radius:9px;background:var(--sky)}
.daytime input::-webkit-slider-thumb{-webkit-appearance:none;width:22px;height:22px;margin-top:-7px;border-radius:50%;background:var(--star,#fff6e0);border:2px solid #04060a;box-shadow:0 0 14px var(--star,#fff6e0)}
.daytime input::-moz-range-thumb{width:18px;height:18px;border-radius:50%;background:var(--star,#fff6e0);border:2px solid #04060a;box-shadow:0 0 14px var(--star,#fff6e0)}
.daytime input:focus-visible{outline-offset:-9px;border-radius:12px}
.daytime .today{padding:0 4px;text-decoration:underline;text-underline-offset:4px;text-decoration-color:#ffffff60}.daytime .today[hidden]{display:none}.daytime .today:disabled{text-decoration:none;color:#a9b4cf;cursor:default}
.daytime p{grid-column:1/-1;margin:0;color:#c5cfe4;text-shadow:0 0 8px #000,0 0 2px #000;text-wrap:pretty}.daytime .more{display:none}
.daytime:hover .more,.daytime:focus-within .more,.near .daytime .more,.daytime.open .more{display:block}
.explore>.daytime{top:74px;left:34vw;right:calc(var(--edge) + clamp(330px,27vw,430px) + 92px);max-width:560px;margin:0 auto}
/* The map of the Galaxy (examples/site/galaxy.js) stands in the same corner: with the clock there it goes below the scale of height, free of the planet. */
@media(min-width:821px){.explore:has(.daytime:not([hidden])) .galaxy{left:auto;right:calc(var(--edge) + clamp(300px,27vw,430px) + 34px);top:auto;bottom:clamp(28px,6svh,90px)}.explore:has(.daytime:not([hidden])) .galaxy span{display:none}}
.explore.near>.daytime,.daytime.open{background:#0a0f1fd9;border-radius:22px;padding:4px 16px 12px 8px}.explore.near>.daytime{top:142px;left:20vw;right:20vw}.near .daytime p,.daytime.open p{padding-left:8px}
.daytime.open{position:fixed;z-index:61;top:20px;left:20px;right:20px;max-width:560px;margin:0 auto;visibility:visible}
@media(max-width:1100px) and (min-width:821px){.explore>.daytime{right:calc(var(--edge) + 345px);gap:0 8px;font-size:13px}.explore>.daytime:not(.fixed) output{font-size:20px}}
@media(max-width:820px){.explore>.daytime,.explore.near>.daytime{position:relative;top:0;left:0;right:0;margin:10px 20px 18px;max-width:none;padding:0;background:none}.near .daytime p{padding-left:0}.daytime .more{display:block}}`;

function mount(parent,opt){
  if(!document.getElementById('daytime-css')){const s=document.createElement('style');s.id='daytime-css';s.textContent=CSS;document.head.append(s);}
  const box=document.createElement('section');box.className='daytime'+(opt.open?' open':'');box.hidden=true;
  box.innerHTML='<button type="button" class="run" aria-pressed="false"><svg class="go-on" viewBox="0 0 16 16" aria-hidden="true"><path d="M4 2l10 6-10 6z"/></svg><svg class="halt" viewBox="0 0 16 16" aria-hidden="true"><path d="M3 2h4v12H3zM9 2h4v12H9z"/></svg></button><output></output><input type="range" min="0" max="24" step="any"><button type="button" class="today" hidden></button><p class="long"></p><p class="more"></p>';
  if(opt.after)opt.after.after(box);else parent.append(box);
  const q=s=>box.querySelector(s),run=q('.run'),clock=q('output'),knob=q('input'),today=q('.today'),long=q('.long'),more=q('.more');
  let w=null,going=false,held=false,raf=0,then=0,drawn='',painted='',old={},chosen=null;
  const put=(e,t)=>{if(old[e.className||e.tagName]!==t){old[e.className||e.tagName]=t;e.textContent=t;}};
  // The part of the view that draws the planet: GenesisSolar keeps it in `stage`, and close to a craft shows none of this.
  function stage(){const v=opt.view();if(!v||v.live&&v.live===v.probe)return null;const s=[v.stage,v.live,v].find(x=>x&&x.cam);return s&&s.cam.dir&&(s.sunDir||s.sun)?{v,s,key:s.sunDir?'sunDir':'sun'}:null;}
  function real(a){                             // where the star is now, if that is known for this body
    if(w.set!=='solar')return null;const o=a.v.over;if(o&&o.host&&o.host.id===w.id&&o.sunlight){const d=o.sunlight();if(d)return d;}return w.id==='earth'?overEarth(Date.now()):null;}
  function put_sun(a,dir){if('sunny' in a.v)a.v.sunny=false;a.s[a.key]=dir;a.s.still=false;a.v.wake();}
  function turn(hour){
    const a=stage();if(!a||!w)return;const d=a.s.cam.dir,sun=a.s[a.key];w.live=false;chosen=lonOf(d);
    if(!w.locked)return put_sun(a,dirOf(latOf(sun),sunAt(lonOf(d),hour,sense(w))));
    const lon=wrap(lonOf(sun)+(hour-12)*15),lat=latOf(d);if(a.s.orbit){a.s.spinning=false;a.s.cam.dir=dirOf(lat,lon);a.s.still=false;a.v.wake();}else a.v.go({lat,lon});
  }
  function draw(){
    const a=w&&stage();if(box.hidden!==!a)box.hidden=!a;if(!a)return;
    // The overview sways by itself: an hour the visitor chose goes with it.
    const d=a.s.cam.dir,at=lonOf(d),sway=a.v.swing;if(chosen!=null&&!w.live&&a.v.sunny===false&&sway&&sway.last===d&&at!==chosen){const x=a.s[a.key];a.s[a.key]=dirOf(latOf(x),lonOf(x)+wrap(at-chosen));}if(chosen!=null)chosen=at;
    let sun=a.s[a.key],la=latOf(d),dec=latOf(sun);const s=w.locked?1:sense(w),top=w.locked?90:lean(w,a.v.bodies);
    if(w.live){const n=real(a);if(!n)w.live=false;else if(Math.hypot(n[0]-sun[0],n[1]-sun[1],n[2]-sun[2])>2e-4){a.s[a.key]=sun=n;a.s.still=false;a.v.wake();dec=latOf(sun);}}
    else if(Math.abs(dec)>top+.05&&!a.v.sunny){dec=clamp(dec,-top,top);a.s[a.key]=sun=dirOf(dec,lonOf(sun));a.s.still=false;a.v.wake();}
    const h=hourAt(lonOf(d),lonOf(sun),s),lit=light(la,dec),up=12-lit/2,down=12+lit/2,high=Math.asin(clamp((d[0]*sun[0]+d[1]*sun[1]+d[2]*sun[2])/Math.hypot(...d)/Math.hypot(...sun),-1,1))/RAD,now=!w.locked&&real(a);
    const key=[h.toFixed(2),la.toFixed(1),dec.toFixed(1),w.live||a.v.sunny].join();if(key===drawn)return;drawn=key;
    if(!held&&document.activeElement!==knob||going||Math.abs(knob.value-h)>.02)knob.value=h;
    paint(lit,up,down);const own=w.set==='solar',air=(w.pressurePa||0)>100;
    today.hidden=!now;if(now){const at=w.live||!!(a.v.sunny&&a.v.real);today.disabled=at;put(today,T(at?'сейчас':'Сейчас'));today.title=T('Вернуть настоящее время');}
    if(w.locked){
      const t=T(high>0?'Вечный день':air&&high>-6?'Вечные сумерки':'Вечная ночь');put(clock,t);knob.setAttribute('aria-valuetext',t);
      put(long,T('Суток нет: планета всегда повёрнута к звезде одной стороной. Ползунок ведёт с ночной стороны на дневную.'));
      put(more,(high>0?T('Звезда всегда стоит на высоте {x}°.',{x:T.num(high)}):T('Звезда здесь никогда не восходит.'))+(w.periodDays?' '+T('Оборот вокруг звезды: {t}.',{t:span(w.periodDays*24)}):''));return;}
    const t=face(h);put(clock,t);knob.setAttribute('aria-valuetext',t);const D=w.dayHours,part=x=>span(x/24*D,true);
    const next=lit>=24?T('полярный день'):lit<=0?T('полярная ночь'):!D?T(high>0?'сейчас день':'сейчас ночь'):h>=up&&h<down?T('до заката {t}',{t:part(down-h)}):T('до восхода {t}',{t:part(day24(up-h))});
    const whole=D&&T(own?'Сутки: {t}':'Сутки: {t} (допущение)',{t:span(D)}),even=lit>0&&lit<24;
    put(long,!D?T('Тело кувыркается, постоянных суток у него нет'):whole+(even?', '+T('день {a}, ночь {b}',{a:part(lit),b:part(24-lit)}):' · '+next));
    put(more,[...(D&&!even?[]:[next]),T(own?high>0?'Солнце на высоте {x}°':'Солнце под горизонтом, {x}°':high>0?'Звезда на высоте {x}°':'Звезда под горизонтом, {x}°',{x:T.num(Math.abs(high))}),...(D&&Math.abs(D/24-1)>.02?[T('местный час длится {t}',{t:span(D/24)})]:[]),...(s<0?[T('планета вращается в обратную сторону, восход на западе')]:[])].join(' · '));
  }
  function paint(lit,up,down){                  // the track is this very day: its night, dawn, light and dusk
    const air=(w.pressurePa||0)>100,p=x=>(clamp(x,0,24)/.24).toFixed(1)+'%',night='#1a2650',noon=air?'#9fd0ff':'#f1eadb',dawn='#f09a5c',e=air?1.1:.05;
    const g=lit>=24?noon:lit<=0?night:`linear-gradient(90deg,${night} ${p(up-e)},${air?dawn+' '+p(up)+',':''}${noon} ${p(up+e)},${noon} ${p(down-e)},${air?dawn+' '+p(down)+',':''}${night} ${p(down+e)})`;
    if(g!==painted)box.style.setProperty('--sky',painted=g);
  }
  function step(t){raf=0;if(!going||!w)return;const a=stage(),dt=Math.min(100,t-then);then=t;if(a){turn(day24(hourAt(lonOf(a.s.cam.dir),lonOf(a.s[a.key]),sense(w))+24*dt/DAY_MINUTE));draw();}raf=requestAnimationFrame(step);}
  function play(on){going=on&&!!w&&!w.locked;run.setAttribute('aria-pressed',going);cancelAnimationFrame(raf);raf=0;if(going){then=performance.now();raf=requestAnimationFrame(step);}}
  function words(){old={};drawn='';run.setAttribute('aria-label',T('Запустить время: сутки за минуту'));run.title=T('Запустить время: сутки за минуту');box.setAttribute('aria-label',T('Время суток'));knob.setAttribute('aria-label',T(w&&w.locked?'С ночной стороны на дневную':'Местное время в середине вида'));clock.title=T('Местное время в середине вида');draw();}
  run.onclick=()=>play(!going);today.onclick=()=>{const a=stage();if(!a)return;play(false);if(a.v.real!==undefined&&'sunny' in a.v&&a.v.real)a.v.sunny=true;else w.live=true;a.v.wake();drawn='';draw();setTimeout(draw,120);};
  knob.addEventListener('pointerdown',()=>{held=true;play(false);});for(const n of ['pointerup','pointercancel'])knob.addEventListener(n,()=>{held=false;});
  knob.addEventListener('input',()=>{const x=+knob.value;if(going)play(false);turn(x>=24?23.999:x);draw();});
  knob.addEventListener('keydown',e=>{const k={ArrowRight:.25,ArrowUp:.25,ArrowLeft:-.25,ArrowDown:-.25,PageUp:2,PageDown:-2}[e.key];if(!k)return;e.preventDefault();e.stopPropagation();play(false);turn(day24(+knob.value+k));draw();});
  const beat=setInterval(()=>{if(w&&!going&&!document.hidden)draw();},150);
  return {box,hour:turn,play,words,
    show(world){play(false);w=world&&!/^(star|belt|ring|craft)$/.test(world.kind||'')?{...world,live:false}:null;box.classList.toggle('fixed',!!(w&&w.locked));painted='';if(w)words();else box.hidden=true;},
    hide(){play(false);w=null;box.hidden=true;},
    dispose(){play(false);clearInterval(beat);box.remove();}};
}
const api={mount,light,hourAt,sunAt,overEarth,latOf,lonOf,dirOf,sense,lunar:m=>lunar(m)};
if(typeof module!=='undefined')module.exports=api;
window.GenesisDaytime=api;
// The lunar demo inside the main screen (examples/site/moon.js) keeps a clock of its own, for one meridian, and turns it
// only by its keys J and L, two hours a second: the panel shows the chosen hour at once and holds the key until the light is there.
const MERIDIAN=23.47314;
function lunar(m){
  const has=()=>!!(m.on&&m.canvas),lon=()=>MERIDIAN-(m.canvas.dataset.solarMinutes/60-12)*15;let aim=null,held='',beat=0;
  const press=k=>{if(k===held||!has())return;for(const [t,q] of [['keyup',held],['keydown',k]])if(q)m.canvas.dispatchEvent(new m.win.KeyboardEvent(t,{key:q,code:'Key'+q.toUpperCase(),bubbles:true,cancelable:true}));held=k;};
  const chase=()=>{if(!has()){clearInterval(beat);beat=0;return;}const x=wrap(lon()-aim)/15,k=held==='l'?(x>.03?'l':''):held==='j'?(x<-.03?'j':''):x>.08?'l':x<-.08?'j':'';press(k);if(!k){clearInterval(beat);beat=0;aim=null;}};
  const s={spinning:false,cam:{get dir(){return dirOf(m.pose.lat,m.pose.lon);}},get sunDir(){return dirOf(0,aim===null?lon():aim);},set sunDir(d){aim=lonOf(d);if(!beat)beat=setInterval(chase,30);}};
  return {m,has,stage:s,over:m.under&&m.under.over,wake(){}};
}
const top=document.querySelector('.explore#top');
if(top){let view=null,moon=null;const at=()=>{const m=view&&window.GENESIS_EXPLORE&&window.GENESIS_EXPLORE.view;if(!m||!m.canvas||!m.canvas.dataset||!m.canvas.dataset.solarMinutes)return view;if(!moon||moon.m!==m)moon=lunar(m);return moon.has()?moon:view;};
  const clock=api.site=mount(top,{after:top.querySelector('.bar'),view:at});
  addEventListener('genesis:leave',()=>{view=null;clock.hide();});addEventListener('genesis:land',e=>{view=e.detail.view;clock.show(e.detail.world);});if(T.onchange)T.onchange(()=>clock.words());}
})();
