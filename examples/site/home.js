// The home page: planet switcher, gravity slider, the walk through four planets, leaf colours, the
// habitable zone and the list. All numbers come from site.js, written by examples/site.py from the atlas.
{
const $=s=>document.querySelector(s),S=window.SITE,G=window.gsap,calm=matchMedia('(prefers-reduced-motion:reduce)').matches;
const esc=s=>String(s??'').replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
const fmt=(x,d=0)=>Number(x).toLocaleString(T.locale,{maximumFractionDigits:d}).replace('-','\u2212');
const css=(c,a=1)=>`rgba(${c.map(x=>Math.round(255*Math.max(0,Math.min(1,x)))).join(',')},${a})`;
const srgb=c=>c.map(x=>Math.pow(Math.max(0,x),1/2.2));
const mix=(a,b,t)=>a.map((x,i)=>x+(b[i]-x)*t);
const star=k=>GenesisSpace.starColour(k||5772);
const name=p=>T(p.title.replace(/ \(.*/,'')),short=p=>T(p.title.replace(/ \(.*/,'').replace('звезды класса','звезды')).replace(/ (b|d|e|F|K)$/,'\u00a0$1');
const by=slug=>S.planets.find(p=>p.slug===slug);
const grav=p=>p.environment.gravityMilliG/1000;
// Type weighs what the planet weighs: 0.25 g is hairline, 4 g is black.
const weight=g=>Math.round(100+800*Math.max(0,Math.min(1,Math.log2(g/.25)/4)));
const atm=pa=>fmt(pa/101325,pa<5000?3:pa<1e6?1:0)+' '+T('атм');
const mass=kg=>kg>=1000?fmt(kg/1000,1)+' '+T('т'):kg>=10?fmt(kg)+' '+T('кг'):kg>=1?fmt(kg,1)+' '+T('кг'):fmt(kg*1000)+' '+T('г');
if(G)G.registerPlugin(ScrollTrigger);

// ---- gravity ---------------------------------------------------------------
{
const D=S.gravity,lo=Math.log2(D.values[0]),hi=Math.log2(D.values[D.values.length-1]);
const pos=g=>(Math.log2(g)-lo)/(hi-lo),input=$('#g'),canvas=$('#beast'),field=$('#field');let stage=null;
const legs=k=>2*Number(k.split('/')[3]);
const own=S.planets.filter(p=>p.tick);
const ticks=()=>{$('#ticks').innerHTML=own.map(p=>`<button type="button" data-g="${grav(p)}" class="${p.tick===2?'minor':''}" style="left:${100*pos(grav(p))}%">${esc(T(p.title.replace(/ \(.*/,'').replace(/ звезды.*/,'')))}</button>`).join('');};ticks();T.onchange(()=>{ticks();draw();});
let g=1;
function draw(){
  let i=0;while(i<D.values.length-2&&g>D.values[i+1])i++;
  const t=(Math.log2(g)-Math.log2(D.values[i]))/(Math.log2(D.values[i+1])-Math.log2(D.values[i]));
  const kg=Math.exp(Math.log(D.kg[i])*(1-t)+Math.log(D.kg[i+1])*t),key=D.body[t<.5?i:i+1],b=D.bodies[key];
  if(stage)stage.show(key,Math.cbrt(kg/b.kg));
  $('#kg').textContent=mass(kg);$('#body').textContent=T.n(legs(key),'нога')+', '+T(key.includes('/fur/')?'шерсть':'чешуя');
  $('#gout').textContent=fmt(g,2)+' g';$('#gravity').style.setProperty('--w',weight(g));input.setAttribute('aria-valuetext',`${fmt(g,2)} g, ${mass(kg)}`);
}
const set=(x,move)=>{g=Math.max(D.values[0],Math.min(D.values[D.values.length-1],x));if(!move)input.value=1000*pos(g);draw();};
input.addEventListener('input',()=>{if(G)G.killTweensOf(run);g=Math.pow(2,lo+(hi-lo)*input.value/1000);draw();});
const run={u:pos(1)},go=(x,d=.9)=>{if(!G||calm)return set(x);run.u=pos(g);G.to(run,{u:pos(x),duration:d,ease:'power2.inOut',overwrite:true,onUpdate:()=>set(Math.pow(2,lo+(hi-lo)*run.u))});};
$('#ticks').addEventListener('click',e=>{const b=e.target.closest('[data-g]');if(b)go(+b.dataset.g);});
set(1);
new IntersectionObserver(async(es,io)=>{
  if(!es.some(e=>e.isIntersecting))return;io.disconnect();
  try{const m=await import('./beast.js'+(window.GENESIS_V||''));stage=await m.mount({canvas,bodies:D.bodies,calm,star:mix(star(5772),[1,.82,.62],.55)});draw();canvas.classList.add('on');}catch(e){console.warn(e);}
},{rootMargin:'0px'}).observe(canvas);
// Shows once, by itself, that the slider changes the body.
if(G&&!calm){set(.3);ScrollTrigger.create({trigger:field,start:'top 45%',once:true,onEnter:()=>{if(!input.matches(':active'))go(1,2);}});}
}

// ---- the walk --------------------------------------------------------------
{
const own=S.planets.filter(p=>p.cast),world=$('#world'),tags=$('#tags');
world.style.height=(own.length*115)+'vh';
const told=()=>{$('#steps').innerHTML=own.map((p,i)=>`<button type="button" data-step="${i}">${esc(short(p))}</button>`).join('');
$('#told').innerHTML=own.map((p,i)=>{const a=p.cast.animals.reduce((x,y)=>x.kg>y.kg?x:y);
  return p.cast.real?`<div data-told="${i}" hidden><h3>${esc(name(p))}</h3><p class="kind">${T('Настоящие жители')}</p><p>${T('Национальный парк Амбосели, Кения. На горизонте Килиманджаро, до него 46 км. Рядом идут его настоящие обитатели в настоящий рост.')}</p><a href="atlas/#${esc(p.slug)}">${T('Каких животных модель вывела для Земли')}</a></div>`
  :`<div data-told="${i}" hidden><h3>${esc(name(p))}</h3><p class="kind">${T('Расчёт: кто мог бы здесь жить')}</p><p>${T('{t} °C, {p}, тяжесть {g} g. Самое крупное травоядное весит {m}.',{t:fmt(p.surfaceC),p:atm(p.environment.pressurePa),g:fmt(grav(p),2),m:mass(a.kg)})}</p><a href="atlas/#${esc(p.slug)}">${T('Смотреть всех: {n}',{n:T.n(p.animals,'вид животных')})}</a></div>`;}).join('');};told();
let at=-1,scene=null;T.onchange(()=>{told();const i=at;at=-1;step(i);});
function step(i){
  if(i===at)return;at=i;
  for(const e of document.querySelectorAll('[data-told]'))e.hidden=+e.dataset.told!==i;
  for(const b of document.querySelectorAll('[data-step]'))b.setAttribute('aria-pressed',+b.dataset.step===i);
  if(scene)scene.show(i);
}
const place=()=>{const r=world.getBoundingClientRect(),span=r.height-innerHeight;return Math.max(0,Math.min(.9999,-r.top/span));};
const onScroll=()=>{const u=place()*own.length;step(Math.floor(u));[...document.querySelectorAll('[data-step]')].forEach((b,i)=>b.style.setProperty('--u',Math.max(0,Math.min(1,u-i)).toFixed(3)));if(scene)scene.along(u-Math.floor(u));};
$('#steps').addEventListener('click',e=>{const b=e.target.closest('[data-step]');if(!b)return;
  scrollTo({top:world.offsetTop+(world.offsetHeight-innerHeight)*(+b.dataset.step+.35)/own.length,behavior:calm?'auto':'smooth'});});
step(0);addEventListener('scroll',onScroll,{passive:true});
new IntersectionObserver(async(es,io)=>{
  if(!es.some(e=>e.isIntersecting))return;io.disconnect();
  try{const m=await import('./diorama.js'+(window.GENESIS_V||''));scene=await m.mount({canvas:$('#scene'),veil:$('#veil'),tags,planets:own,star,srgb,mix,calm,
      label:a=>`${esc(T(a.label))} <span>${a.latin?`<i lang="la">${esc(a.latin)}</i>, `:''}${mass(a.kg)}</span>`});scene.show(at);onScroll();}
  catch(e){console.warn(e);flat();}
},{rootMargin:'40% 0px'}).observe(world);
// No WebGL: the same animals as pictures.
function flat(){$('#veil').style.opacity=1;tags.innerHTML='';scene={along(){},show(i){tags.innerHTML='';const box=document.createElement('div');box.style.cssText='position:absolute;inset:auto 0 12%;display:flex;justify-content:center;height:46%';
  box.innerHTML=own[i].cast.animals.filter(a=>a.png).map(a=>`<img alt="${esc(T(a.label))}" src="${esc(a.png)}" style="height:100%;object-fit:contain;flex:0 1 30%">`).join('');tags.append(box);}};scene.show(at);}
}

{
if(G&&!calm)for(const im of document.querySelectorAll('.tall'))G.fromTo(im.querySelector('div'),{y:60},{y:0,ease:'none',scrollTrigger:{trigger:im,start:'top bottom',end:'bottom bottom',scrub:true}});
}
const dated=()=>{$('#date').textContent=new Date(S.date+'T12:00').toLocaleDateString(T.locale,{day:'numeric',month:'long',year:'numeric'});};dated();T.onchange(dated);
if(document.fonts&&G)document.fonts.ready.then(()=>ScrollTrigger.refresh());
}
