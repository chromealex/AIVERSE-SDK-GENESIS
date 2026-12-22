// The main screen: wheel of worlds, live planet, instruments. Worlds come from site.js (the atlas) and,
// when it is there, from solar/bodies.json with its own viewer solar/solar.js.
(async()=>{
'use strict';
const $=s=>document.querySelector(s),S=window.SITE,box=$('#top'),calm=matchMedia('(prefers-reduced-motion:reduce)').matches;
const esc=s=>String(s??'').replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
const fmt=(x,d=0)=>Number(x).toLocaleString(T.locale,{maximumFractionDigits:d}).replace('-','\u2212');
const near2=x=>fmt(x,Math.max(0,1-Math.floor(Math.log10(Math.abs(x)||1))));                // two figures
const clamp=(x,a,b)=>Math.max(a,Math.min(b,x)),thin=()=>innerWidth<821;
const STAGE={animals:T('Условия допускают животных'),plants:T('Условия допускают растения'),microbial:T('Условия допускают микробов'),subsurface:T('Микробы возможны под поверхностью'),none:T('Условий для жизни нет')};
const HOME=['venus','earth','mars'];

// ---- worlds ------------------------------------------------------------------
function ofAtlas(p){
  const f=p.facts||{},e=p.environment,[title,...more]=p.title.replace(/ \((гипотетическая|с атмосферой)\)/,'').split(', '),sub=more.length?[0,more.join(', ')]:/\((.*)\)/.exec(p.title);
  return {id:p.slug,title:T(title),sub:sub?T(sub[1]):HOME.includes(p.slug)?'':T('экзопланета'),set:HOME.includes(p.slug)?'solar':'far',kind:'planet',thumb:`atlas/${p.slug}/globe/thumb.webp`,
    still:`atlas/${p.slug}/globe/orbit.jpg`,maps:`atlas/${p.slug}/globe/`,line:STAGE[p.stage],atlas:p,starK:p.starK,starL:f.starL,starM:f.starM,
    gravity:e.gravityMilliG/1000,radiusKm:(p.radius||1)*6371,meanC:p.surfaceC,minC:f.warm&&f.warm[0],maxC:f.warm&&f.warm[1],pressurePa:e.pressurePa,gases:f.gases,au:f.au,
    periodDays:f.periodDays,dayHours:f.dayHours,locked:f.locked,parent:null};
}
function ofSolar(b){
  const f=b.facts||{},t=f.temperatureC||[];
  return {id:b.id,title:b.name[T.code]||T(b.name.ru),sub:T(({moon:'спутник',dwarf:'карликовая планета',belt:'пояс',asteroid:'астероид',comet:'комета',star:'звезда',ring:'кольца'})[b.kind]||''),set:'solar',kind:b.kind,parent:b.parent||null,order:b.order||0,
    thumb:`solar/${b.id}/thumb.webp`,solar:b.id,line:T(b.blurb||''),starK:5772,starL:1,starM:1,gravity:f.gravityMs2&&f.gravityMs2/9.80665,radiusKm:f.radiusKm,minC:t[0],meanC:t[1],maxC:t[2],
    pressurePa:f.pressurePa,gases:(b.air||[]).map(g=>[g.gas,g.share]),au:!b.parent||b.parent==='sun'?f.distanceKm&&f.distanceKm/1.495979e8:null,orbitKm:b.parent&&b.parent!=='sun'?f.distanceKm:null,periodDays:f.yearDays,dayHours:f.dayHours&&Math.abs(f.dayHours),highlights:b.highlights||[],layers:b.layers,moons:f.moons};
}
let worlds=S.planets.map(ofAtlas);
if(S.solar)try{
  const list=(await(await fetch('solar/bodies.json')).json()),bodies=(list.bodies||list).filter(b=>b.ready!==false).map(ofSolar);
  for(const b of bodies){if(b.parent==='sun')b.parent=null;const mine=worlds.find(w=>w.id===b.id);
    if(mine){for(const k in b)if(mine[k]==null)mine[k]=b[k];mine.order=b.order;if(b.minC!=null)Object.assign(mine,{minC:b.minC,maxC:b.maxC});}else worlds.push(b);}
}catch(e){console.warn(e);}
const ORDER={sun:-1,mercury:0,venus:1,earth:2,mars:3};
const sorted=set=>worlds.filter(w=>w.set===set&&!w.parent).sort((a,b)=>(a.order??ORDER[a.id]??50)-(b.order??ORDER[b.id]??50));

// ---- wheel --------------------------------------------------------------------
const wheel=$('#wheel'),arc=$('#arc circle');
let set='solar',items=[],at=0,to=0,now=null,open=null,raf=0;
function fill(id){
  items=[];for(const w of sorted(set)){items.push(w);if(w.id===open)items.push(...worlds.filter(m=>m.parent===w.id).sort((a,b)=>a.order-b.order));}
  wheel.innerHTML=items.map((w,i)=>`<div class="world-item ${w.parent?'moon':''}" role="option" id="w-${esc(w.id)}" data-i="${i}">${`<img src="${esc(w.thumb)}" alt="" width="88" height="88" draggable="false" onerror="this.outerHTML='<i class=orb></i>'">`}<span><b>${esc(w.title)}</b><small>${esc(w.sub)}</small></span></div>`).join('');
  at=to=Math.max(0,items.findIndex(w=>w.id===id));place();
}
function place(){
  const W=wheel.clientWidth,H=wheel.clientHeight,flat=thin(),pad=wheel.offsetTop;
  const R=flat?Math.max(420,W*1.1):Math.max(430,H*.86),step=flat?100/R:Math.min(.24,126/R);
  const cx=flat?W/2:edge()+44-R,cy=flat?48+R:H*.5;
  arc.setAttribute('cx',cx);arc.setAttribute('cy',cy+pad);arc.setAttribute('r',R);
  box.style.setProperty('--mid',(cy+pad)+'px');
  [...wheel.children].forEach((e,i)=>{
    const d=i-at,a=d*step,big=Math.max(0,1-Math.abs(d)),s=(flat?.7:.68)+(flat?.3:.32)*big;
    if(Math.abs(d)>(flat?3:4.6)){e.style.visibility='hidden';return;}e.style.visibility='';
    const x=flat?cx+R*Math.sin(a):cx+R*Math.cos(a),y=flat?cy-R*Math.cos(a):cy+R*Math.sin(a);
    e.style.transform=flat?`translate(${(x-60).toFixed(1)}px,${(y-44).toFixed(1)}px) scale(${s.toFixed(3)})`:`translate(${(x-44).toFixed(1)}px,${(y-44).toFixed(1)}px) rotate(${(a*.55).toFixed(4)}rad) scale(${s.toFixed(3)})`;
    e.style.opacity=clamp(1.15-Math.abs(d)*.24,.0,1);e.setAttribute('aria-selected',i===Math.round(at));});
}
const edge=()=>Math.max(20,innerWidth*.026);
function spin(){raf=0;const d=to-at;if(Math.abs(d)<.002){at=to;place();return;}at+=d*(calm?1:.16);place();raf=requestAnimationFrame(spin);}
const wake=()=>{if(!raf)raf=requestAnimationFrame(spin);};
let settle=0;
function turn(x,snap){to=clamp(x,-.35,items.length-.65);if(snap)to=clamp(Math.round(to),0,items.length-1);wake();clearTimeout(settle);
  settle=setTimeout(()=>{to=clamp(Math.round(to),0,items.length-1);wake();choose(items[to]);},snap?170:240);}
$('#dial').addEventListener('wheel',e=>{const d=e.deltaY*(e.deltaMode?30:1);if((to<=0&&d<0)||(to>=items.length-1&&d>0))return;   // at the ends the page scrolls on
  e.preventDefault();turn(to+clamp(d,-120,120)/150);},{passive:false});
let grab=null;
wheel.addEventListener('pointerdown',e=>{grab={x:e.clientX,y:e.clientY,to,moved:0};});
addEventListener('pointermove',e=>{if(!grab)return;const d=thin()?e.clientX-grab.x:e.clientY-grab.y;grab.moved=Math.max(grab.moved,Math.abs(d));if(grab.moved>6)turn(grab.to-d/(thin()?100:126));});
addEventListener('pointerup',e=>{if(!grab)return;const g=grab;grab=null;if(g.moved<=6){const it=e.target.closest&&e.target.closest('.world-item');if(it)turn(+it.dataset.i,true);}else turn(to,true);});
addEventListener('pointercancel',()=>{if(grab){grab=null;turn(to,true);}});
wheel.addEventListener('keydown',e=>{const d={ArrowDown:1,ArrowRight:1,ArrowUp:-1,ArrowLeft:-1}[e.key];if(d){e.preventDefault();turn(Math.round(to)+d,true);}});
function sets(){$('#sets').innerHTML=[['solar','Солнечная система'],['far','Другие звёзды']].map(([k,t])=>`<button type="button" data-set="${k}" aria-pressed="${k===set}">${T(t)}</button>`).join('');}
$('#sets').addEventListener('click',e=>{const b=e.target.closest('[data-set]');if(!b||b.dataset.set===set)return;set=b.dataset.set;open=null;sets();fill(set==='solar'?'earth':S.lead);choose(items[to]);});

// ---- the world itself -----------------------------------------------------------
const sky=$('#sky'),still=$('#still');let view=null,solar=null,mine=0;
const live=document.createElement('canvas'),other=document.createElement('div');other.hidden=true;sky.append(live,other);
function anchor(){
  if(thin()){const h=sky.clientHeight,w=sky.clientWidth;return {x:.5,y:.56,radius:Math.min(.37,w*.4/h)};}
  const w=innerWidth,h=sky.clientHeight,g=$('#gauges').offsetWidth+edge()+70,l=w*.33,room=w-l-g;return {x:(l+room*.5)/w,y:.5,radius:Math.min(.37,room*.52/h)};
}
function lay(){const a=anchor(),h=sky.clientHeight,w=sky.clientWidth,ph=a.radius*h/.4,pw=ph*16/9;
  Object.assign(still.style,{height:ph+'px',width:pw+'px',left:a.x*w-pw/2+'px',top:a.y*h-ph/2+'px'});for(const v of [view,solar])if(v&&v.layout)v.layout(a);}
const script=src=>new Promise((ok,no)=>{const s=document.createElement('script');s.src=src;s.onload=ok;s.onerror=()=>no(new Error(src));document.head.append(s);});
const once={};const need=src=>once[src]=once[src]||script(src);
let shown='',level=1;
function height(v){
  const s=v.state(),h=s.altitude;if(!isFinite(h))return;const R=(now.radiusKm||6371)*1000,far=Math.max(R*2.2,v.far||0);
  const t=(h<0?'\u2212':'')+(window.GenesisOrbit&&Math.abs(h)>=1?window.GenesisOrbit.distanceText(Math.abs(h)):fmt(Math.abs(h)/1000,Math.abs(h)<1e4?1:0)+' '+T('км'));if(t!==shown)$('#high').textContent=shown=t;
  level=clamp((Math.log(far)-Math.log(Math.max(h,1.5)))/(Math.log(far)-Math.log(1.5)),0,1);if(s.level!=null)level=s.level;$('#rod i').style.top=100-100*level+'%';
  for(const e of rodMarks)e.hidden=s.level!=null,e.style.top=100-100*clamp((Math.log(far)-Math.log(Math.min(far,+e.dataset.km)))/(Math.log(far)-Math.log(1.5)),0,1)+'%';
  const near=!s.orbit&&h<R*1.1;box.classList.toggle('near',near);$('#home').hidden=!near;
}
const rodMarks=[...document.querySelectorAll('#rod span')];
async function land(w){
  const me=++mine,a=anchor();sky.classList.remove('on');box.classList.remove('near');$('#home').hidden=true;still.hidden=!w.still;if(w.still)still.src=w.still;lay();
  try{
    if(!w.solar){
      await need('atlas/orbit.js');if(me!==mine)return;other.hidden=true;live.hidden=false;
      if(view)await view.show(w.maps);
      else view=await window.GenesisOrbit.mount(live,{maps:w.maps,anchor:a,interactive:true,wheel:'always',onFrame:height});
    }else{
      await need('solar/solar.js');if(me!==mine)return;live.hidden=true;other.hidden=false;
      if(solar)await solar.show(w.solar);else solar=await window.GenesisSolar.mount(other,{body:w.solar,anchor:a,interactive:true,panel:box,maps:Object.fromEntries(worlds.filter(x=>x.solar&&x.maps).map(x=>[x.id,x.maps])),onFrame:height,onPick:id=>go(id),onHover:tell});
    }
    if(me!==mine)return;const v=active();v.layout(anchor());sky.classList.add('on');height(v);$('#cap').textContent=v.caption||'';
  }catch(e){console.warn(e);$('#cap').textContent=T('Живой вид не запустился: нужен браузер с WebGL 2.');$('#lift').hidden=true;$('#about').open=true;}
}
const active=()=>now&&!now.solar?view:solar;
$('#lift').addEventListener('click',e=>{const b=e.target.closest('[data-zoom]'),v=active();if(!b||!v)return;let n=calm?1:14;const f=Math.pow(+b.dataset.zoom,1/n);(function go(){v.zoom(f);if(--n>0)requestAnimationFrame(go);})();});
{ // the rod: pull the bead down to come down
  const rod=$('#rod');let held=false,want=0,run=0;
  const step=()=>{run=0;const v=active();if(!v)return;if(v.sink&&v.state().level!=null){if(Math.abs(level-want)>.002){v.sink(want);height(v);}if(held||Math.abs(level-want)>.004)run=requestAnimationFrame(step);return;}const R=(now.radiusKm||6371)*1000,span=Math.log(Math.max(R*2.2,v.far||0))-Math.log(1.5),d=(level-want)*span;if(Math.abs(d)>.04){v.zoom(Math.exp(clamp(d,-.35,.35)));height(v);if(held||Math.abs(d)>.05)run=requestAnimationFrame(step);}else if(held)run=requestAnimationFrame(step);};
  const move=e=>{const r=rod.getBoundingClientRect();want=1-clamp((e.clientY-r.top)/r.height,0,1);if(!run)run=requestAnimationFrame(step);};
  rod.addEventListener('pointerdown',e=>{held=true;rod.setPointerCapture(e.pointerId);move(e);});rod.addEventListener('pointermove',e=>{if(held)move(e);});
  for(const n of ['pointerup','pointercancel'])rod.addEventListener(n,()=>{held=false;});
}
$('#home').addEventListener('click',()=>{const v=active();if(v){v.home();if(v.wake)v.wake();}});
addEventListener('keydown',e=>{if(e.key==='Escape'&&!$('#home').hidden)$('#home').click();});

// ---- places and satellites: where to look on this body --------------------------------
const spots=$('#spots'),CRAFT=[[null,'Все спутники'],[[1],'Starlink'],[[2],'Навигация'],[[3],'Геостационарные'],[[0],'Другие действующие'],[[4],'Отключённые'],[[5],'Ступени ракет'],[[6],'Обломки']];
let story='';
function places(w){
  const list=w.id==='earth'&&w.solar?CRAFT.map(c=>T(c[1])):(w.highlights||[]).map(h=>T(h.title));story='';spots.hidden=!list.length;
  spots.innerHTML=`<p id="story" aria-live="polite"></p><div>${list.map((t,i)=>`<button type="button" data-i="${i}" aria-pressed="${w.id==='earth'&&!i}">${esc(t)}</button>`).join('')}</div>`;
}
const say=t=>{const p=$('#story');if(p&&p.textContent!==t)p.textContent=t;};
function tell(o){                          // what the pointer is on: a moon, an artificial satellite
  if(!o)return say(story);
  say(o.altitudeKm!=null?T('{name}: высота {h} км, оборот за {t} мин',{name:o.name,h:fmt(o.altitudeKm),t:fmt(o.periodMin)}):
    o.radiusKm&&o.periodDays?T('{name}: радиус {r} км, оборот за {t}',{name:o.name,r:near2(o.radiusKm),t:T.n(+o.periodDays.toFixed(o.periodDays<20?1:0),'день')}):o.name||'');
}
spots.addEventListener('click',e=>{const b=e.target.closest('[data-i]'),v=active();if(!b||!v)return;
  for(const x of spots.querySelectorAll('button'))x.setAttribute('aria-pressed',x===b);
  if(now.id==='earth'){v.filter(CRAFT[+b.dataset.i][0]);if(!$('#home').hidden)v.home();return;}
  const h=now.highlights[+b.dataset.i];say(story=T(h.text));
  if(h.dive&&v.dive)v.dive();else if(h.go)v.go(h.go);else if(h.lat!=null)v.go({lat:h.lat,lon:h.lon,distance:(h.distanceKm||now.radiusKm)*1000});
  else if(now.kind==='star'){let n=36;(function out(){v.zoom(1.13);if(--n>0)requestAnimationFrame(out);})();}});

// ---- instruments -----------------------------------------------------------------
const starRGB=k=>GenesisSpace.starColour(k||5772).map(c=>Math.round(255*c));
function pen(id){const c=$('#'+id);if(!c)return null;const d=Math.min(2,devicePixelRatio||1),w=c.clientWidth,h=c.clientHeight;if(!w||!h)return null;if(c.width!==Math.round(w*d)||c.height!==Math.round(h*d)){c.width=Math.round(w*d);c.height=Math.round(h*d);}
  const g=c.getContext('2d');g.setTransform(d,0,0,d,0,0);g.clearRect(0,0,w,h);g.font='400 12px Geologica,sans-serif';return {g,w,h};}
function starDisc(k){                      // a photosphere: limb darkening, granules, colour of a black body
  const n=220,c=document.createElement('canvas');c.width=c.height=n;const g=c.getContext('2d'),im=g.createImageData(n,n),rgb=starRGB(k);let s=9;const rnd=()=>(s=(s*16807)%2147483647)/2147483647;
  const m=40,grid=Array.from({length:m*m},rnd),noise=(x,y)=>{const i=Math.floor(x),j=Math.floor(y),u=x-i,v=y-j,q=(a,b)=>grid[((b%m+m)%m)*m+(a%m+m)%m],e=u*u*(3-2*u),f=v*v*(3-2*v);return (q(i,j)*(1-e)+q(i+1,j)*e)*(1-f)+(q(i,j+1)*(1-e)+q(i+1,j+1)*e)*f;};
  for(let y=0;y<n;y++)for(let x=0;x<n;x++){const a=(x-n/2+.5)/(n/2),b=(y-n/2+.5)/(n/2),r=Math.hypot(a,b),i=(y*n+x)*4;if(r>1){im.data[i+3]=0;continue;}
    const mu=Math.sqrt(1-r*r),dark=1-.62*(1-mu)-.12*(1-mu)*(1-mu),q=1/(mu+.35),t=.93+.16*(noise(a*q*14+20,b*q*14+20)-.5)+.12*(noise(a*q*31+7,b*q*31+3)-.5),l=dark*t*1.12;
    for(let k=0;k<3;k++)im.data[i+k]=255*Math.min(1,Math.pow(rgb[k]/255,1+(1-mu)*.9)*l);im.data[i+3]=255*clamp((1-r)*n/2,0,1);}
  g.putImageData(im,0,0);return c;}
const discs={};const disc=k=>discs[k]=discs[k]||starDisc(k);
const thumbs={};const thumb=u=>{if(!thumbs[u]){thumbs[u]=new Image();thumbs[u].onload=()=>paint();thumbs[u].src=u;}return thumbs[u];};
const GAS={'N₂':'#6f8fe8','N2':'#6f8fe8','O₂':'#5fd0c5','O2':'#5fd0c5','CO₂':'#e59a5b','CO2':'#e59a5b','CH₄':'#c98be0','CH4':'#c98be0','H₂':'#f0d9a8','H2':'#f0d9a8','He':'#f3b7a4','Ar':'#9cb0c9','H₂O':'#8fd2ff','SO₂':'#e8d85c'};
function glow(g,x,y,r,rgb,a){const q=g.createRadialGradient(x,y,r*.9,x,y,r*1.9);q.addColorStop(0,`rgba(${rgb},${a})`);q.addColorStop(1,`rgba(${rgb},0)`);g.fillStyle=q;g.beginPath();g.arc(x,y,r*1.9,0,7);g.fill();}
const draw={
  heat(w){const p=pen('i-heat');if(!p)return;const {g,w:W,h:H}=p,y=H*.5,hot=w.maxC>520?6000:500,pos=c=>{const v=Math.asinh(c/60),a=Math.asinh(-260/60),b=Math.asinh(hot/60);return clamp((v-a)/(b-a),0,1)*(W-12)+6;};
    const q=g.createLinearGradient(6,0,W-6,0);for(const [c,k] of [[-260,'#3a4a9e'],[-60,'#6fa7ff'],[0,'#dff0ff'],[25,'#b9e28c'],[60,'#ffd36a'],[150,'#ff8a3c'],[500,'#d8291c'],...(hot>500?[[1500,'#ff9d4a'],[6000,'#fff3d6']]:[])])q.addColorStop((pos(c)-6)/(W-12),k);
    g.lineCap='round';g.lineWidth=5;g.globalAlpha=.28;g.strokeStyle=q;g.beginPath();g.moveTo(6,y);g.lineTo(W-6,y);g.stroke();g.globalAlpha=1;
    const a=pos(w.minC??w.meanC),b=pos(w.maxC??w.meanC),m=pos(w.meanC);g.lineWidth=11;g.beginPath();g.moveTo(a,y);g.lineTo(b,y);g.stroke();
    g.fillStyle='#fff';g.beginPath();g.arc(m,y,8,0,7);g.fill();g.fillStyle='#a9b4cf';g.textAlign='center';
    for(const [c,t] of [[0,T('лёд тает')],[100,T('вода кипит')]]){const x=pos(c);g.fillRect(x-.5,y-14,1,28);g.textAlign=c?'left':'right';g.fillText(t,x+(c?-26:26),y+30);}
    if(w.minC!=null&&b-a>24){g.fillStyle='#fff';g.textAlign='right';g.fillText(fmt(w.minC)+'°',Math.max(30,a-2),y-14);g.textAlign='left';g.fillText(fmt(w.maxC)+'°',Math.min(W-34,b+2),y-14);}},
  air(w){const p=pen('i-air');if(!p)return;const {g,w:W,h:H}=p,r=Math.min(H*.42,W*.22),x=r+6,y=H/2,l=clamp(4+4*Math.log10(1+(w.pressurePa||0)/1000),2,r*.8);
    const gs=(w.gases||[]).slice().sort((a,b)=>b[1]-a[1]);let a=-Math.PI/2;g.lineWidth=l;
    if(!gs.length||!(w.pressurePa>1e-6)){g.setLineDash([2,5]);g.lineWidth=1;g.strokeStyle='#a9b4cf';g.beginPath();g.arc(x,y,r*.8,0,7);g.stroke();g.setLineDash([]);}
    else for(const [n,s] of gs){g.strokeStyle=GAS[n]||'#9cb0c9';g.beginPath();g.arc(x,y,r-l/2,a,a+Math.max(.04,s*2*Math.PI)-(s<.98?.03:0));g.stroke();a+=s*2*Math.PI;}
    g.textAlign='left';gs.slice(0,3).forEach(([n,s],i)=>{const yy=y-16+i*19;g.fillStyle=GAS[n]||'#9cb0c9';g.beginPath();g.arc(x+r+14,yy-4,4,0,7);g.fill();g.fillStyle='#e4e9f5';g.fillText(`${n} ${s<.001?T('следы'):fmt(s*100,s<.1?1:0)+' %'}`,x+r+24,yy);});},
  jump(w,t){const p=pen('i-jump');if(!p||!w.gravity)return;const {g,w:W,h:H}=p,v=2.97,G=9.81*w.gravity,top=v*v/2/G,earth=.45,tall=Math.max(.7,top*1.1),r=clamp(H*.13,8,14),k=(H-10-2*r)/tall,y0=H-6;
    const air=2*v/G,u=calm?air/2:(t%(air+.5)),h=u<air?v*u-G*u*u/2:0,X=W*.3;
    g.fillStyle='#ffffff30';g.fillRect(0,y0,W,1);g.fillStyle='#a9b4cf';if(w.id!=='earth'){const e=y0-earth*k-2*r;g.textAlign='right';const er=T('на Земле');g.fillText(er,W,e+4);const q=W-g.measureText(er).width-6;g.fillRect(q-Math.min(28,q-W*.5),e,Math.min(28,q-W*.5),1);}
    g.fillStyle='#fff';g.fillRect(W*.12,y0-top*k-2*r,W*.36,1);g.fillStyle='#0008';g.beginPath();g.ellipse(X,y0+1,r*(1.2-.5*h/top),3,0,0,7);g.fill();
    const rgb=starRGB(w.starK),q=g.createRadialGradient(X-r*.4,y0-r-h*k-r*.45,r*.1,X,y0-r-h*k,r*1.05);q.addColorStop(0,`rgb(${rgb})`);q.addColorStop(.18,'#c9d0dc');q.addColorStop(.55,'#6c7686');q.addColorStop(.86,'#1d222d');q.addColorStop(1,'#475064');g.fillStyle=q;g.beginPath();g.arc(X,y0-r-h*k,r,0,7);g.fill();},
  star(w){const p=pen('i-star');if(!p||!w.au)return;const {g,w:W,h:H}=p,Rs=Math.sqrt(w.starL||1)*Math.pow(5772/(w.starK||5772),2),size=Rs/w.au,k=Math.min((H-4)/Math.max(size,1)*.58,(W-24)/(size+1)*.66,H*.5),a=size*k/2,b=k/2,gap=Math.min(34,W*.14),x1=(W-2*a-2*b-gap)/2+a,x2=x1+a+gap+b,y=H/2;
    glow(g,x1,y,a,starRGB(w.starK),.5);g.drawImage(disc(w.starK),x1-a,y-a,2*a,2*a);if(w.id!=='earth'){glow(g,x2,y,b,starRGB(5772),.4);g.drawImage(disc(5772),x2-b,y-b,2*b,2*b);}},
  orbit(w,t){const p=pen('i-orbit');if(!p||!w.au)return;const {g,w:W,h:H}=p,L=w.starL||1,T=clamp(w.starK||5772,2600,7200)-5780,S0=(a,b,c,d,e)=>a+T*(b+T*(c+T*(d+T*e)));
    const inn=Math.sqrt(L/S0(1.107,1.332e-4,1.58e-8,-8.308e-12,-1.931e-15)),out=Math.sqrt(L/S0(.356,6.171e-5,1.698e-9,-3.198e-12,-5.575e-16)),max=Math.max(w.au,out)*1.06,sx=W/2-3,sy=H/2-3,q=.46,k=Math.min(sx/max,sy/max/q),x=W/2,y=H/2;
    const el=r=>{g.beginPath();g.ellipse(x,y,r*k,r*k*q,0,0,7);};g.fillStyle='#7fd8a72e';g.beginPath();g.ellipse(x,y,out*k,out*k*q,0,0,2*Math.PI);g.closePath();g.moveTo(x+inn*k,y);g.ellipse(x,y,inn*k,inn*k*q,0,0,2*Math.PI);g.fill('evenodd');
    g.strokeStyle='#ffffff8c';g.lineWidth=1;el(w.au);g.stroke();const f=t*.35+1,px=x+w.au*k*Math.cos(f),py=y+w.au*k*q*Math.sin(f),back=Math.sin(f)<0,im=thumb(w.thumb),r=9;
    const body=()=>{if(im.complete&&im.naturalWidth)g.drawImage(im,px-r,py-r,2*r,2*r);};if(back)body();const sr=clamp(Math.sqrt(L)*4+3,4,9);glow(g,x,y,sr,starRGB(w.starK),.7);g.drawImage(disc(w.starK),x-sr,y-sr,2*sr,2*sr);if(!back)body();},
  size(w){const p=pen('i-size');if(!p||!w.radiusKm)return;const {g,w:W,h:H}=p,q=w.radiusKm/6371,k=Math.min((H-4)/2/Math.max(1,q),(W-14)/2/(1+q)),a=q*k,b=k,x1=(W-2*a-2*b-12)/2+a,x2=x1+a+12+b,base=(H+2*Math.max(a,b))/2,e=thumb('atlas/earth/globe/thumb.webp'),im=thumb(w.thumb),put=(i,x,r)=>{if(i.complete&&i.naturalWidth){const s=r/.92;g.drawImage(i,x-s,base-r-s,2*s,2*s);}};
    put(im,x1,a);if(w.id!=='earth')put(e,x2,b);},
  round(w,t){const p=pen('i-round'),host=worlds.find(x=>x.id===w.parent);if(!p||!host||!w.orbitKm)return;const {g,w:W,h:H}=p,q=.3,x=W/2,y=H/2,ry=Math.min(H/2-10,(W/2-12)*q),rx=ry/q,R=Math.max(5,Math.min(H*.42,rx*host.radiusKm/w.orbitKm)),r=clamp(R*w.radiusKm/host.radiusKm,3.5,11),f=t*.6+.6,px=x+rx*Math.cos(f),py=y+ry*Math.sin(f),back=Math.sin(f)<0;
    const put=(im,X,Y,s)=>{s/=.92;if(im.complete&&im.naturalWidth)g.drawImage(im,X-s,Y-s,2*s,2*s);},half=(a,b)=>{g.beginPath();g.ellipse(x,y,rx,ry,0,a,b);g.stroke();};g.strokeStyle='#ffffff8c';g.lineWidth=1;
    half(Math.PI,2*Math.PI);if(back)put(thumb(w.thumb),px,py,r);put(thumb(host.thumb),x,y,R);half(0,Math.PI);if(!back)put(thumb(w.thumb),px,py,r);},
  inside(w){const p=pen('i-inside');if(!p||!w.layers)return;const {g,w:W,h:H}=p,L=w.layers.slice().sort((a,b)=>b.toKm-a.toKm),R=Math.min(H*.94,W*.62),full=L[0].toKm,x=2,y=H/2+R/2;   // a quarter cut out of the ball
    const col=L.map((l,i)=>LAYER.find(c=>c[0].test(l.name))||[0,'#7a7f8e','#4d5262']);
    L.forEach((l,i)=>{const r=R*l.toKm/full,q=g.createRadialGradient(x,y,R*l.fromKm/full,x,y,r);q.addColorStop(0,col[i][1]);q.addColorStop(1,col[i][2]);g.fillStyle=q;g.beginPath();g.moveTo(x,y);g.arc(x,y,r,-Math.PI/2,0);g.closePath();g.fill();});
    g.textAlign='left';g.textBaseline='middle';const n=L.length,row=Math.min(30,(H-4)/n),lx=x+R+16;L.forEach((l,i)=>{const yy=H/2+(i-(n-1)/2)*row;g.fillStyle=col[i][1];g.beginPath();g.arc(lx,yy,4,0,7);g.fill();g.fillStyle='#e4e9f5';let s=T(l.name),cut=s;while(g.measureText(cut).width>W-lx-10&&cut.length>3)cut=cut.slice(0,-2);g.fillText(cut===s?s:cut.trimEnd()+'…',lx+10,yy);});g.textBaseline='alphabetic';}
};
const LAYER=[[/лёд|лед/,'#cfe6f5','#8fb6d0'],[/океан/,'#3f8fd0','#1f5a98'],[/водород|гелий/,'#e9c79a','#a9794f'],[/синтез/,'#fffbe8','#ffd98a'],[/лучистого/,'#ffc766','#f08a34'],[/конвекции/,'#f08a34','#c9471c'],[/ядро/,'#ffd9a0','#c8743a'],[/мантия/,'#c2603a','#7d3521'],[/камень/,'#a8937d','#6d5c4d'],[/кора/,'#8b8175','#5d564f']];
function gauges(w){
  const G=[],cell=(id,h,b,s,wide)=>G.push(`<div class="gauge ${wide?'wide':''}"><h2>${h}</h2><b>${b}</b><canvas id="i-${id}" role="img" aria-label="${esc(h+': '+b.replace(/<[^>]*>/g,''))}"></canvas>${s?`<small>${s}</small>`:''}</div>`);
  if(w.meanC!=null)cell('heat',T('На поверхности'),fmt(w.meanC)+' °C','',true);
  if(w.pressurePa!=null)cell('air',T('Воздух'),w.pressurePa<1?T('почти пустота'):near2(w.pressurePa/101325)+' '+T('атм'),'');
  if(w.gravity)cell('jump',T('Прыжок при {g} g',{g:fmt(w.gravity,2)}),2*w.gravity*9.81*(w.radiusKm||1e4)*1000>9?(h=>h>=1?fmt(h,h<20?1:0)+' '+T('м'):fmt(h*100)+' '+T('см'))(.45/w.gravity):T('улетите'),'');
  if(w.au)cell('star',T('Звезда в небе'),(x=>w.id==='earth'?T('Солнце'):T('×{x} Солнца',{x:fmt(x,x<10?1:0)}))(Math.sqrt(w.starL||1)*Math.pow(5772/(w.starK||5772),2)/w.au),'');
  if(w.au&&w.periodDays)cell('orbit',T('Год'),w.periodDays>800?T.n(+(w.periodDays/365.25).toFixed(1),'год'):T.n(+w.periodDays.toFixed(w.periodDays<20?1:0),'день'),w.locked?T('Одна сторона всегда к звезде'):w.dayHours?T('Сутки {t}',{t:w.dayHours>240?T.n(Math.round(w.dayHours/24),'день'):fmt(w.dayHours,1)+' '+T('ч')}):'');
  if(w.orbitKm&&w.periodDays)cell('round',T('Оборот вокруг планеты'),T.n(+w.periodDays.toFixed(w.periodDays<20?1:0),'день'),T('{d} км до неё',{d:fmt(w.orbitKm)}));
  if(w.radiusKm)cell('size',T('Размер рядом с Землёй'),w.id==='earth'?fmt(6371)+' '+T('км'):'×'+near2(w.radiusKm/6371),'');
  const p=w.atlas;if(!p&&w.layers)cell('inside',T('Внутри'),w.radiusKm?fmt(w.radiusKm)+' '+T('км'):'','');
  if(p){const has=p.crew&&p.crew.length;G.push(`<div class="gauge"><h2>${has?T('Кто мог бы здесь жить'):T('Жизнь')}</h2>${has?`<div class="crew">${p.crew.slice(0,2).map(c=>`<a href="atlas/#${esc(p.slug)}" tabindex="-1" aria-hidden="true"><img src="atlas/${esc(p.slug)}/${esc(c)}" alt=""></a>`).join('')}</div>`:`<b style="white-space:normal;font-size:19px;flex:1">${esc(STAGE[p.stage])}</b>`}<a class="go" href="atlas/#${esc(p.slug)}">${T('Открыть атлас')}</a></div>`);}
  $('#gauges').innerHTML=G.join('');
}
let t0=0,seen=true,tick=0;
function paint(t=performance.now()/1000){if(now)for(const k in draw)draw[k](now,t);}
function beat(ms){tick=0;if(!seen||document.hidden||calm)return;if(ms-t0>30&&!box.classList.contains('near')){t0=ms;draw.jump(now,ms/1000);draw.orbit(now,ms/1000);draw.round(now,ms/1000);}tick=requestAnimationFrame(beat);}
new IntersectionObserver(e=>{seen=e[e.length-1].isIntersecting;if(seen&&!tick)tick=requestAnimationFrame(beat);}).observe($('#gauges'));
document.addEventListener('visibilitychange',()=>{if(!document.hidden&&!tick)tick=requestAnimationFrame(beat);});

// ---- choice ------------------------------------------------------------------------
function choose(w){
  if(!w||now===w)return;now=w;
  const kids=worlds.some(m=>m.parent===w.id)?w.id:w.parent;if(kids!==open){open=kids||null;fill(w.id);}
  const r=document.documentElement.style,h=$('#h1');r.setProperty('--star',`rgb(${starRGB(w.starK).map(c=>Math.round(c*.8+51))})`);
  h.textContent=w.title;h.style.setProperty('--w',w.gravity?Math.round(100+800*clamp(Math.log2(Math.max(.25,w.gravity)/.25)/4,0,1)):400);$('#stage').textContent=w.line;
  wheel.setAttribute('aria-activedescendant','w-'+w.id);
  gauges(w);places(w);paint();history.replaceState(null,'',w.id==='earth'?location.pathname:'#'+w.id);land(w);
}
function go(id){const w=worlds.find(x=>x.id===id);if(!w)return;set=w.set;open=w.parent||null;sets();fill(id);choose(w);}
new ResizeObserver(()=>{lay();place();paint();}).observe(box);
sets();go(worlds.some(w=>w.id===location.hash.slice(1))?location.hash.slice(1):'earth');
if(document.fonts)document.fonts.ready.then(()=>{place();paint();});
window.GENESIS_EXPLORE={go,worlds,sorted,get view(){return active();}};
dispatchEvent(new Event('genesis-worlds'));
})();
