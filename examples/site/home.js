// The home page: planet switcher, gravity slider, the walk through four planets, leaf colours, the
// habitable zone and the list. All numbers come from site.js, written by examples/site.py from the atlas.
{
const $=s=>document.querySelector(s),S=window.SITE,G=window.gsap,calm=matchMedia('(prefers-reduced-motion:reduce)').matches;
const esc=s=>String(s??'').replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
const fmt=(x,d=0)=>Number(x).toLocaleString('ru-RU',{maximumFractionDigits:d}).replace('-','\u2212');
const pl=(n,a,b,c)=>{const m=n%10,h=n%100;return n+' '+(m==1&&h!=11?a:m>=2&&m<=4&&(h<12||h>14)?b:c);};
const css=(c,a=1)=>`rgba(${c.map(x=>Math.round(255*Math.max(0,Math.min(1,x)))).join(',')},${a})`;
const srgb=c=>c.map(x=>Math.pow(Math.max(0,x),1/2.2));
const mix=(a,b,t)=>a.map((x,i)=>x+(b[i]-x)*t);
const star=k=>GenesisSpace.starColour(k||5772);
const short=p=>p.title.replace(/ \(.*/,'').replace('звезды класса','звезды').replace(/ (b|d|e|F|K)$/,'\u00a0$1');
const by=slug=>S.planets.find(p=>p.slug===slug);
const grav=p=>p.environment.gravityMilliG/1000;
// Type weighs what the planet weighs: 0.25 g is hairline, 4 g is black.
const weight=g=>Math.round(100+800*Math.max(0,Math.min(1,Math.log2(g/.25)/4)));
const atm=pa=>fmt(pa/101325,pa<5000?3:pa<1e6?1:0)+' атм';
const mass=kg=>kg>=1000?fmt(kg/1000,1)+' т':kg>=10?fmt(kg)+' кг':kg>=1?fmt(kg,1)+' кг':fmt(kg*1000)+' г';
const STAGE={animals:'Условия допускают животных',plants:'Условия допускают растения',microbial:'Условия допускают микробов',subsurface:'Микробы возможны под поверхностью',none:'Условий для жизни нет'};
if(G)G.registerPlugin(ScrollTrigger);

// ---- hero ----------------------------------------------------------------
const sky=GenesisSpace.mount($('#top'),{gap:$('#gap'),cut:.62,dive:$('#acts')});
const old={};
function count(el,to,d,unit){                     // numbers roll from the last planet's to this one's
  const key=el.dataset.k,from=old[key]??to;old[key]=to;const put=v=>{el.textContent=fmt(v,d)+unit;};
  if(!G||calm||from===to)return put(to);
  const o={v:from};G.to(o,{v:to,duration:.9,ease:'power3.out',onUpdate:()=>put(o.v),onComplete:()=>put(to)});
}
$('#now').innerHTML=[['t','на поверхности'],['g','тяжесть'],['p','давление'],['f','свет звезды, доля земного']].map(([k,t])=>`<div><dt>${t}</dt><dd data-k="${k}"></dd></div>`).join('');
$('#rail').innerHTML=S.planets.map(p=>`<button type="button" data-hero="${esc(p.slug)}" style="--c:${css(star(p.starK))}">${esc(p.title)}</button>`).join('');
function hero(slug,first){
  const p=by(slug)||S.planets[0],r=document.documentElement.style;
  r.setProperty('--star',css(mix(star(p.starK),[1,1,1],.25)));$('#h1').style.setProperty('--w',weight(grav(p)));
  for(const b of document.querySelectorAll('[data-hero]')){const on=b.dataset.hero===p.slug;b.setAttribute('aria-pressed',on);
    if(on&&!first)b.scrollIntoView({behavior:calm?'auto':'smooth',block:'nearest',inline:'center'});}
  const v=k=>$(`#now [data-k=${k}]`),pa=p.environment.pressurePa/101325;
  count(v('t'),p.surfaceC,0,' °C');count(v('g'),grav(p),2,' g');count(v('p'),pa,pa<.05?3:pa<10?1:0,' атм');count(v('f'),p.flux,2,'');
  $('#go').href='atlas/#'+p.slug;$('#go').textContent='Открыть: '+p.title.replace(' (гипотетическая)','');
  sky.show({base:'atlas/'+p.slug+'/',globe:!!p.globe,disc:p.disc,environment:p.environment,starK:p.starK});
}
$('#rail').addEventListener('click',e=>{const b=e.target.closest('[data-hero]');if(b)hero(b.dataset.hero);});
hero(S.lead,true);
if(G&&!calm){                                      // one opening move: the light comes over the limb, then the words
  const words=$('#h1');words.innerHTML=words.textContent.split(' ').map(w=>`<span style="display:inline-block">${w}</span>`).join(' ');
  G.timeline().from('.space',{opacity:0,scale:1.12,duration:2,ease:'power2.out'})
    .from('#h1 span',{opacity:0,yPercent:55,duration:.9,stagger:.05,ease:'power3.out'},.35)
    .from('.say p,.acts,.dock',{opacity:0,y:18,duration:.7,stagger:.1,ease:'power2.out',clearProps:'all'},'-=.45');
  G.to('.space',{yPercent:16,ease:'none',scrollTrigger:{trigger:'#top',start:'top top',end:'bottom top',scrub:true}});
}

// ---- gravity ---------------------------------------------------------------
{
const D=S.gravity,lo=Math.log2(D.values[0]),hi=Math.log2(D.values[D.values.length-1]);
const pos=g=>(Math.log2(g)-lo)/(hi-lo),input=$('#g'),beast=$('#beast'),field=$('#field'),man=field.querySelector('.man');
// A picture of the atlas shows 1.25 r metres over its height; `feet` is where the ground line falls in it.
beast.innerHTML=Object.entries(D.bodies).map(([k,b])=>`<img data-b="${esc(k)}" src="${esc(b.png)}" alt="">`).join('');
const legs=k=>2*Number(k.split('/')[3]);
const own=S.planets.filter(p=>p.tick);
$('#ticks').innerHTML=own.map(p=>`<button type="button" data-g="${grav(p)}" class="${p.tick===2?'minor':''}" style="left:${100*pos(grav(p))}%">${esc(p.title.replace(/ \(.*/,'').replace(/ звезды.*/,''))}</button>`).join('');
let g=1;
function draw(){
  const W=field.clientWidth,H=field.clientHeight,tall=Math.max(D.reach,1.95),px=Math.min(H/tall,W/(innerWidth<821?3.1:4.4));   // px per metre
  const place=(im,b,scale)=>{const h=1.25*b.r*scale*px;im.style.height=h+'px';im.style.width=h*4/3+'px';return h;};
  const mh=place(man,S.human,1);man.style.transform=`translate(${-mh*4/3*.34}px,${mh*(1-S.human.feet)}px)`;
  let i=0;while(i<D.values.length-2&&g>D.values[i+1])i++;
  const t=(Math.log2(g)-Math.log2(D.values[i]))/(Math.log2(D.values[i+1])-Math.log2(D.values[i]));
  const kg=Math.exp(Math.log(D.kg[i])*(1-t)+Math.log(D.kg[i+1])*t),key=D.body[t<.5?i:i+1],b=D.bodies[key];
  for(const im of beast.children){const q=D.bodies[im.dataset.b],h=place(im,q,Math.cbrt(kg/q.kg));
    im.classList.toggle('on',im.dataset.b===key);im.style.left=-h*4/6+'px';im.style.bottom=-h*(1-q.feet)+'px';}
  beast.style.transform=`translateX(${(innerWidth<821?1.95:2.4)*px}px)`;
  $('#kg').textContent=mass(kg);$('#body').textContent=pl(legs(key),'нога','ноги','ног')+', '+(key.includes('/fur/')?'шерсть':'чешуя');
  $('#gout').textContent=fmt(g,2)+' g';$('#gravity').style.setProperty('--w',weight(g));input.setAttribute('aria-valuetext',`${fmt(g,2)} g, ${mass(kg)}`);
}
const set=(x,move)=>{g=Math.max(D.values[0],Math.min(D.values[D.values.length-1],x));if(!move)input.value=1000*pos(g);draw();};
input.addEventListener('input',()=>{if(G)G.killTweensOf(run);g=Math.pow(2,lo+(hi-lo)*input.value/1000);draw();});
const run={u:pos(1)},go=(x,d=.9)=>{if(!G||calm)return set(x);run.u=pos(g);G.to(run,{u:pos(x),duration:d,ease:'power2.inOut',overwrite:true,onUpdate:()=>set(Math.pow(2,lo+(hi-lo)*run.u))});};
$('#ticks').addEventListener('click',e=>{const b=e.target.closest('[data-g]');if(b)go(+b.dataset.g);});
set(1);new ResizeObserver(draw).observe(field);
// Shows once, by itself, that the slider changes the body.
if(G&&!calm){set(.3);ScrollTrigger.create({trigger:field,start:'top 45%',once:true,onEnter:()=>{if(!input.matches(':active'))go(1,2);}});}
}

// ---- the walk --------------------------------------------------------------
{
const own=S.planets.filter(p=>p.cast),world=$('#world'),tags=$('#tags');
world.style.height=(own.length*115)+'vh';
$('#steps').innerHTML=own.map((p,i)=>`<button type="button" data-step="${i}">${esc(short(p))}</button>`).join('');
$('#told').innerHTML=own.map((p,i)=>{const a=p.cast.animals[0];
  return `<div data-told="${i}" hidden><h3>${esc(p.title)}</h3><p>${fmt(p.surfaceC)} °C, ${atm(p.environment.pressurePa)}, тяжесть ${fmt(grav(p),2)} g. Самое крупное травоядное весит ${mass(a.kg)}.</p><a href="atlas/#${esc(p.slug)}">Смотреть всех: ${pl(p.animals,'вид','вида','видов')} животных</a></div>`;}).join('');
let at=-1,scene=null;
function step(i){
  if(i===at)return;at=i;
  for(const e of document.querySelectorAll('[data-told]'))e.hidden=+e.dataset.told!==i;
  for(const b of document.querySelectorAll('[data-step]'))b.setAttribute('aria-pressed',+b.dataset.step===i);
  if(scene)scene.show(i);
}
const place=()=>{const r=world.getBoundingClientRect(),span=r.height-innerHeight;return Math.max(0,Math.min(.9999,-r.top/span));};
const bars=[...document.querySelectorAll('[data-step]')];
const onScroll=()=>{const u=place()*own.length;step(Math.floor(u));bars.forEach((b,i)=>b.style.setProperty('--u',Math.max(0,Math.min(1,u-i)).toFixed(3)));if(scene)scene.along(u-Math.floor(u));};
$('#steps').addEventListener('click',e=>{const b=e.target.closest('[data-step]');if(!b)return;
  scrollTo({top:world.offsetTop+(world.offsetHeight-innerHeight)*(+b.dataset.step+.35)/own.length,behavior:calm?'auto':'smooth'});});
step(0);addEventListener('scroll',onScroll,{passive:true});
new IntersectionObserver(async(es,io)=>{
  if(!es.some(e=>e.isIntersecting))return;io.disconnect();
  try{const m=await import('./diorama.js');scene=await m.mount({canvas:$('#scene'),veil:$('#veil'),tags,planets:own,human:S.human,star,srgb,mix,calm,
      label:a=>`${esc(a.label)} <span>${mass(a.kg)}</span>`});scene.show(at);onScroll();}
  catch(e){console.warn(e);flat();}
},{rootMargin:'120% 0px'}).observe(world);
// No WebGL: the same animals as pictures.
function flat(){$('#veil').style.opacity=1;tags.innerHTML='';scene={along(){},show(i){tags.innerHTML='';const box=document.createElement('div');box.style.cssText='position:absolute;inset:auto 0 12%;display:flex;justify-content:center;height:46%';
  box.innerHTML=own[i].cast.animals.map(a=>`<img alt="${esc(a.label)}" src="${esc(a.png)}" style="height:100%;object-fit:contain;flex:0 1 30%">`).join('');tags.append(box);}};scene.show(at);}
}

// ---- leaves ----------------------------------------------------------------
{
const own=S.planets.filter(p=>p.leaf).sort((a,b)=>b.starK-a.starK);
const leaf='M50 4C82 34 92 74 80 108C74 126 62 138 52 143L52 190L48 190L48 143C38 138 26 126 20 108C8 74 18 34 50 4Z',veins='M50 14V143M50 44L70 32M50 44L30 32M50 70L79 54M50 70L21 54M50 97L81 82M50 97L19 82M50 122L72 109M50 122L28 109';
$('#panels').innerHTML=own.map(p=>{const s=mix(star(p.starK),[1,1,1],.12),l=srgb(p.leaf.rgb),dark=mix(l,[0,0,0],.42);
  return `<a class="panel" href="atlas/#${esc(p.slug)}/${esc(p.leaf.id)}" style="--s:${css(s)};--l:${css(dark)}"><em>${fmt(p.starK)} K</em><svg viewBox="0 0 100 192" aria-hidden="true"><path d="${leaf}" fill="${css(l)}"/><path class="v" d="${veins}" fill="none" stroke="${css(mix(l,[1,1,1],.45))}" stroke-width="1.6" stroke-linecap="round"/></svg><div><b>${esc(p.title.replace(' (гипотетическая)',''))}</b>больше всего фотонов у листа: ${fmt(p.leaf.peakNm)} нм</div></a>`;}).join('');
if(G&&!calm)G.from('.panel svg',{scaleY:0,scaleX:.4,duration:1.1,stagger:.09,ease:'back.out(1.5)',clearProps:'transform',scrollTrigger:{trigger:'#panels',start:'top 62%',once:true}});
}

// ---- habitable zone ----------------------------------------------------------
{
const thin=innerWidth<821,W=thin?440:1200,H=thin?690:600,L=74,R=thin?8:20,T=34,B=64,x=f=>L+(W-L-R)*(Math.log(2.3)-Math.log(f))/(Math.log(2.3)-Math.log(.24)),y=t=>T+(H-T-B)*(7300-t)/(7300-2350);
// Kopparapu et al. 2014, as in src/Exoplanet.h: S = s0 + aT + bT2 + cT3 + dT4, T = star - 5780 K.
const E={hot:[1.107,1.332e-4,1.58e-8,-8.308e-12,-1.931e-15],cold:[.356,6.171e-5,1.698e-9,-3.198e-12,-5.575e-16]};
const edge=(e,k)=>{const t=Math.max(2600,Math.min(7200,k))-5780;return e[0]+t*(e[1]+t*(e[2]+t*(e[3]+t*e[4])));};
const ks=[];for(let k=7200;k>=2600;k-=100)ks.push(k);
const side=e=>ks.map(k=>`${x(edge(e,k)).toFixed(1)} ${y(k).toFixed(1)}`),a=side(E.hot),b=side(E.cold).reverse();
const own=S.planets.filter(p=>p.main).map(p=>({...p,cx:x(p.flux),cy:y(p.starK),r:(thin?.62:1)*Math.max(7,15*p.radius)})),taken=own.map(p=>[p.cx-p.r,p.cx+p.r,p.cy-p.r,p.cy+p.r]);
// Names go under the discs, above them where the place is taken.
for(const p of own){const w=4.3*short(p).length;p.tx=Math.max(L+w,Math.min(W-R-w,p.cx));
  p.ty=[p.cy+p.r+20,p.cy-p.r-9,p.cy+p.r+40,p.cy-p.r-28].find(v=>!taken.some(q=>q[0]<p.tx+w&&q[1]>p.tx-w&&q[2]<v+4&&q[3]>v-13))??p.cy+p.r+20;taken.push([p.tx-w,p.tx+w,p.ty-13,p.ty+4]);}
let s=`<svg viewBox="0 0 ${W} ${H}" role="group" aria-label="Планеты по свету, который они получают, и температуре звезды"><defs><linearGradient id="hz"><stop stop-color="#ffd9a8" stop-opacity=".55"/><stop offset=".5" stop-color="#a9dcc0" stop-opacity=".42"/><stop offset="1" stop-color="#9cc4ff" stop-opacity=".4"/></linearGradient><clipPath id="wipe"><rect x="0" y="0" width="${W}" height="${H}"/></clipPath></defs>
<path clip-path="url(#wipe)" d="M${a.join('L')}L${b.join('L')}Z" fill="url(#hz)"/>`;
for(const k of [7000,6000,5000,4000,3000])s+=`<text class="ax" x="${L-14}" y="${y(k)+5}" text-anchor="end">${fmt(k)} K</text>`;
for(const f of [2,1,.5,.25])s+=`<path d="M${x(f)} ${H-B+6}v8" stroke="#a9b4cf"/><text class="ax" x="${x(f)}" y="${H-B+34}" text-anchor="middle">${f===1?(thin?'×1':'как на Земле'):'×'+fmt(f,2)}</text>`;
s+=`<text class="ax" x="${L}" y="${H-4}">${thin?'Жарче':'Света больше, жарче'}</text><text class="ax" x="${W-R}" y="${H-4}" text-anchor="end">${thin?'Холоднее':'Света меньше, холоднее'}</text><text class="ax" x="${L-14}" y="16" text-anchor="start">Температура звезды</text>`;
s+=own.map(p=>{const {r,cx,cy}=p,c=star(p.starK);
  return `<a href="atlas/#${esc(p.slug)}" aria-label="${esc(p.title)}: ${esc(STAGE[p.stage])}"><title>${esc(p.title)}: ${STAGE[p.stage]}</title><circle class="h" cx="${cx}" cy="${cy}" r="${r+14}" fill="transparent"/><circle class="d" cx="${cx}" cy="${cy}" r="${r}" fill="${css(p.stage==='none'?mix(c,[.1,.13,.25],.72):p.stage==='subsurface'?mix(c,[.1,.13,.25],.45):c)}" stroke="#070b1d" stroke-width="3"/><text x="${p.tx}" y="${p.ty}" text-anchor="middle">${esc(short(p))}</text></a>`;}).join('')+'</svg>';
$('#chart').innerHTML=s+'<p class="fine">Размер кружка — размер планеты, цвет — свет звезды. Тусклые кружки: условий для жизни на поверхности нет. Границы зоны: Kopparapu и др., 2014.</p>';
if(G&&!calm){const t=G.timeline({scrollTrigger:{trigger:'#chart',start:'top 65%',once:true}});
  t.from('#wipe rect',{attr:{width:0},duration:1.4,ease:'power2.inOut'}).from('#chart .d',{scale:0,transformOrigin:'50% 50%',duration:.6,stagger:.07,ease:'back.out(2)',clearProps:'transform'},'-=.7').from('#chart a text',{opacity:0,duration:.4,stagger:.05},'<.2');}
}

// ---- list --------------------------------------------------------------------
{
const kinds=p=>[p.animals?pl(p.animals,'вид','вида','видов')+' животных':'',p.plants?pl(p.plants,'форма','формы','форм')+' растений':''].filter(Boolean).join(', ');
const pic=p=>p.globe?`atlas/${p.slug}/globe/orbit.jpg`:p.crew[0]?`atlas/${p.slug}/${p.crew[0]}`:'';
$('#rows').innerHTML=S.planets.map(p=>`<a href="atlas/#${esc(p.slug)}" data-row="${esc(p.slug)}"><b>${esc(p.title)}</b><span>${STAGE[p.stage]}</span><span>${kinds(p)||`${fmt(p.surfaceC)} °C, ${atm(p.environment.pressurePa)}`}</span>${pic(p)?`<img class="mini" alt="" loading="lazy" src="${esc(pic(p))}">`:''}</a>`).join('');
const peek=$('#peek');
if(G&&matchMedia('(hover:hover) and (min-width:821px)').matches){
  const X=G.quickTo(peek,'x',{duration:calm?0:.5,ease:'power3'}),Y=G.quickTo(peek,'y',{duration:calm?0:.5,ease:'power3'});
  $('#rows').addEventListener('pointermove',e=>{X(Math.min(innerWidth-360,e.clientX+36));Y(Math.max(10,Math.min(innerHeight-270,e.clientY-130)));});
  $('#rows').addEventListener('pointerover',e=>{const r=e.target.closest('[data-row]');if(!r)return;const p=by(r.dataset.row),u=pic(p);
    if(u&&peek.dataset.u!==u){peek.dataset.u=u;peek.innerHTML=`<img class="${p.globe?'orbit':''}" alt="" src="${esc(u)}">`;}G.to(peek,{opacity:u?1:0,duration:.25});});
  $('#rows').addEventListener('pointerleave',()=>G.to(peek,{opacity:0,duration:.2}));
}
if(G&&!calm)for(const im of document.querySelectorAll('.tall'))G.fromTo(im.querySelector('div'),{y:60},{y:0,ease:'none',scrollTrigger:{trigger:im,start:'top bottom',end:'bottom bottom',scrub:true}});
}
$('#date').textContent=S.date;
if(document.fonts&&G)document.fonts.ready.then(()=>ScrollTrigger.refresh());
}
