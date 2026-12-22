// The catalogue of all known planets: planets.json (examples/catalog.py) in, search, choice and cards out.
// Pictures are drawn on the spot by view.js, only for what is on the screen; there is no file per planet.
(async()=>{
'use strict';
const $=s=>document.querySelector(s),calm=matchMedia('(prefers-reduced-motion:reduce)').matches,dpr=Math.min(2,devicePixelRatio||1);
if(T.code==='ru')GENESIS_LANG({'#экзопланета':{one:'экзопланета',few:'экзопланеты',many:'экзопланет',other:'экзопланеты'}});
T.page();document.querySelector('.bar').append(T.menu());
const esc=s=>String(s??'').replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
const clamp=(x,a,b)=>Math.max(a,Math.min(b,x)),two=x=>T.num(x,Math.max(0,2-Math.floor(Math.log10(Math.abs(x)||1))-1)),LY=3.26156;
const slug=n=>n.toLowerCase().replace(/'/g,'').replace(/[^a-z0-9]+/g,'-').replace(/^-|-$/g,'');
const word=(n,w)=>T.n(n,w).replace(T.num(n),'').trim();

// ---- data --------------------------------------------------------------------
const doc=await(await fetch('planets.json')).json(),C=doc.columns,keys=Object.keys(C),ENUM=['surface','climate','stage','zone'];
const all=[];for(let i=0;i<doc.count;i++){const p={};for(const k of keys)p[k]=C[k][i];p.id=slug(p.name);p.stageNo=p.stage;for(const k of ENUM)p[k]=p[k]<0?null:doc.lists[k][p[k]];p.stageNo=Math.max(0,p.stageNo);all.push(p);}
const SOLAR=['mercury','venus','earth','mars','jupiter','saturn','uranus','neptune'];
try{ // the Solar System comes from its own viewer, with its own pictures
  const r=await fetch('../solar/bodies.json');if(r.ok){const b=await r.json();for(const s of (b.bodies||b).filter(s=>SOLAR.includes(s.id))){const f=s.facts,t=f.temperatureC||[],gas=f.radiusKm>2e4;
    all.push({solar:true,id:s.id,name:(s.name[T.code]||T(s.name.ru)),alias:s.name.en+' '+s.name.ru,host:T('Солнце'),planets:8,year:0,method:-1,facility:-1,est:'',lim:'',kind:'mass',radius:f.radiusKm/6371,mass:f.massKg/5.9722e24,
      au:f.distanceKm/1.495979e8,period:f.yearDays,pc:0,teff:5772,ground:t[1]!=null?t[1]+273:null,teq:t[1]!=null?t[1]+273:null,surface:gas?'envelope':'rocky',stageNo:0,line:T(s.blurb||''),thumb:['venus','earth','mars'].includes(s.id)?`../atlas/${s.id}/globe/thumb.webp`:`../solar/${s.id}/thumb.webp`});}}
}catch(e){}
const byId=new Map(all.map(p=>[p.id,p]));
const KIND={giant:'Газовый гигант',neptune:'Планета типа Нептуна',mini:'Мини-нептун',ocean:'Планета-океан',rock:'Каменная планета',none:'Размер неизвестен'};
const MANY={rock:'Каменные',ocean:'Океанические',mini:'Мини-нептуны',neptune:'Нептуны',giant:'Газовые гиганты'};
// The archive writes "bet Pic" and "KOI-351"; people look for "beta Pic" and "Kepler-90".
const GREEK={alf:'alpha',bet:'beta',gam:'gamma',gam1:'gamma',del:'delta',eps:'epsilon',zet:'zeta',tet:'theta',iot:'iota',kap:'kappa',lam:'lambda',ksi:'xi',omi:'omicron',sig:'sigma',ups:'upsilon',ome:'omega'};
const ALSO={'KOI-351':'Kepler-90','Proxima Cen':'Proxima Centauri','HD 160691':'mu Arae','51 Peg':'51 Pegasi','HD 39091':'pi Mensae','bet Pic':'beta Pictoris','eps Eri':'epsilon Eridani','tau Cet':'tau Ceti','GJ 273':"Luyten's Star",'GJ 887':'Lacaille 9352'};
for(const p of all){
  p.type=!p.radius?'none':p.surface==='rocky'?'rock':p.surface==='water-world'?'ocean':p.surface==null&&p.radius<1.64?'rock':p.radius>=8?'giant':p.radius>=4?'neptune':'mini';
  p.t=p.type==='rock'||p.type==='ocean'?p.ground||p.teq||p.model:p.teq||p.model;     // kelvin shown on the card
  p.sun=p.solar?p.t:p.teq||p.model;                                                    // kelvin from starlight alone: the axis of the field
  const g=GREEK[p.host.split(' ')[0]],more=ALSO[p.host];p.alias=[p.alias,g&&p.name.replace(/^\S+/,g),more&&p.name.replace(p.host,more)].filter(Boolean).join(' ');
  p.ly=p.pc==null||p.pc===''?null:p.pc*LY;p.find=(p.name+' '+p.host+' '+(p.alias||'')).toLowerCase();
}
const METHOD={'Transit':'Транзит','Radial Velocity':'Качание звезды','Microlensing':'Микролинзирование','Imaging':'Прямой снимок','Astrometry':'Астрометрия','Transit Timing Variations':'Сбои транзитов','Eclipse Timing Variations':'Сбои затмений',
  'Orbital Brightness Modulation':'Яркость по орбите','Pulsar Timing':'Сигналы пульсара','Pulsation Timing Variations':'Пульсации звезды','Disk Kinematics':'Движение диска'};
const method=p=>p.method<0?'':T(METHOD[doc.lists.method[p.method]]||doc.lists.method[p.method]);
const looks=new Map(),look=p=>{let l=looks.get(p);if(!l)looks.set(p,l=GenesisView.look(p));return l;};
const deg=k=>T.num(Math.round((k-273.15)/(Math.abs(k-273.15)>200?10:1))*(Math.abs(k-273.15)>200?10:1))+' °C';
const ground=k=>(k>2490?'> ':'')+deg(k);                 // the model's climate ends at 2500 K
const light=y=>T('{n} св. лет',{n:y<100?T.num(y,1):T.num(+y.toPrecision(3))});
const sign=(p,m)=>p.lim.includes(m+'<')?'< ':p.lim.includes(m+'>')?'> ':p.est.includes(m)?'≈ ':'';

// ---- choice --------------------------------------------------------------------
const want={q:'',kinds:new Set(),zone:false,water:false,solar:false,far:0,method:-1,sort:'near'};
const WHERE=[['zone','Зона обитаемости'],['water','Возможна жидкая вода'],...(byId.has('saturn')?[['solar','Солнечная система']]:[])];
const SORT=[['near','ближайшие'],['big','самые большие'],['small','самые маленькие'],['hot','самые горячие'],['cold','самые холодные'],['new','недавно открытые'],['old','открытые раньше всех'],['name','по имени']];
const order={near:p=>p.ly??1e9,big:p=>-(p.radius||0),small:p=>p.radius||1e9,hot:p=>-(p.t||0),cold:p=>p.t||1e9,new:p=>-p.year,old:p=>p.year||1e9,name:p=>p.find};
const usual=new Intl.Collator('en',{numeric:true}).compare;
const options=(e,l)=>{e.innerHTML=l.map(([v,t])=>`<option value="${v}">${esc(t)}</option>`).join('');};
const fits=p=>(!want.q||want.q.split(/\s+/).every(w=>p.find.includes(w)))&&(!want.kinds.size||want.kinds.has(p.type))&&(!want.zone||(p.zone&&p.zone!=='outside')||p.id==='earth'&&p.solar)&&(!want.water||p.climate==='temperate'||p.id==='earth'&&p.solar)&&
  (!want.solar||p.solar)&&(!want.far||p.ly!=null&&p.ly<=want.far)&&(want.method<0||p.method===want.method);
options($('#far'),[[0,T('любое расстояние')],...[20,50,100,300,1000,3000].map(n=>[n,light(n)])]);
{const n={};for(const p of all)if(p.method>=0)n[p.method]=(n[p.method]||0)+1;options($('#method'),[[-1,T('любым способом')],...Object.keys(n).sort((a,b)=>n[b]-n[a]).map(m=>[m,`${T(METHOD[doc.lists.method[m]]||doc.lists.method[m])} (${T.num(n[m])})`])]);}
options($('#sort'),SORT.map(([k,t])=>[k,T(t)]));
function chips(){
  $('#kinds').innerHTML=Object.keys(MANY).map(k=>`<button type="button" data-kind="${k}" aria-pressed="${want.kinds.has(k)}">${T(MANY[k])}</button>`).join('');
  $('#where').innerHTML=WHERE.map(([k,t])=>`<button type="button" data-where="${k}" aria-pressed="${want[k]}">${T(t)}</button>`).join('');
}
$('#tools').addEventListener('submit',e=>{e.preventDefault();const f=found[0];if(want.q&&f)show(f);});
$('#tools').addEventListener('click',e=>{const b=e.target.closest('button');if(!b)return;const {kind,where}=b.dataset;
  if(kind)want.kinds.has(kind)?want.kinds.delete(kind):want.kinds.add(kind);else if(where)want[where]=!want[where];else if(b.id==='reset'){Object.assign(want,{q:'',zone:false,water:false,solar:false,far:0,method:-1});want.kinds.clear();$('#q').value='';$('#far').value=0;$('#method').value=-1;$('#q').focus();}else return;
  if(b.dataset.kind||b.dataset.where)b.setAttribute('aria-pressed',b.getAttribute('aria-pressed')!=='true');else chips();choose();});
let typing=0;$('#q').addEventListener('input',e=>{clearTimeout(typing);typing=setTimeout(()=>{want.q=e.target.value.trim().toLowerCase();choose();},120);});
$('#far').addEventListener('change',e=>{want.far=+e.target.value;choose();});$('#method').addEventListener('change',e=>{want.method=+e.target.value;choose();});$('#sort').addEventListener('change',e=>{want.sort=e.target.value;choose();});
let found=[];
// A whole word first: "kepler-90" is the star Kepler-90, then Kepler-900 and the rest.
const whole=p=>{for(let i=p.find.indexOf(want.q);i>=0;i=p.find.indexOf(want.q,i+1))if(!/[\p{L}\d]/u.test(p.find[i-1]||' ')&&!/[\p{L}\d]/u.test(p.find[i+want.q.length]||' '))return 0;return 1;};
function choose(){
  const key=order[want.sort],k=new Map(all.map(p=>[p,key(p)]));found=all.filter(fits);const w=new Map(found.map(p=>[p,want.q?whole(p):0]));found.sort((a,b)=>{if(w.get(a)!==w.get(b))return w.get(a)-w.get(b);const x=k.get(a),y=k.get(b);return typeof x==='number'&&x!==y?x-y:usual(a.name,b.name);});
  $('#count').textContent=T('Найдено: {n}',{n:T.num(found.length)});$('#reset').hidden=!(want.q||want.kinds.size||want.zone||want.water||want.solar||want.far||want.method>=0);
  cards();aim();
}

// ---- cards ---------------------------------------------------------------------
const box=$('#cards');let laid=0;
const near=new IntersectionObserver(es=>{for(const e of es){const c=e.target,p=byId.get(c.dataset.id);if(e.isIntersecting){if(c.width<2)queue.add(c);}else{queue.delete(c);c.width=c.height=1;}}drain();},{rootMargin:'300px'});
const queue=new Set();let draining=0;
function drain(){if(draining||!queue.size)return;draining=requestAnimationFrame(()=>{draining=0;const t=performance.now();for(const c of queue){queue.delete(c);const n=Math.round(clamp(c.clientWidth||200,120,300)*dpr);c.width=c.height=n;GenesisView.paint(c,look(byId.get(c.dataset.id)));if(performance.now()-t>10)break;}drain();});}
function lay(){
  const part=found.slice(laid,laid+48);laid+=part.length;if(!part.length)return;const f=document.createElement('template');
  f.innerHTML=part.map(p=>`<button type="button" class="planet" data-open="${p.id}"><span class="disc">${p.thumb?`<img src="${p.thumb}" alt="" loading="lazy">`:`<canvas data-id="${p.id}" width="1" height="1"></canvas>`}</span><b>${esc(p.name)}</b><i>${T(KIND[p.type])}</i><span class="nums">${[p.radius&&sign(p,'r')+T('×{x} Земли',{x:two(p.radius)}),p.t&&(p.t===p.ground?ground:deg)(p.t),p.ly&&light(p.ly)].filter(Boolean).map(t=>`<span>${t}</span>`).join('')}</span></button>`).join('');
  const cs=[...f.content.querySelectorAll('canvas')];box.append(f.content);cs.forEach(c=>near.observe(c));
}
function cards(){near.disconnect();queue.clear();box.innerHTML=found.length?'':`<p class="none">${T('Таких планет в каталоге нет. Попробуйте убрать часть условий.')}</p>`;laid=0;lay();}
new IntersectionObserver(es=>{if(es[0].isIntersecting)lay();},{rootMargin:'900px'}).observe($('#more'));
document.addEventListener('click',e=>{const b=e.target.closest('[data-open]');if(b)show(byId.get(b.dataset.open));});

// ---- the field: every planet at its size and temperature -----------------------------
const field=$('#field'),g=field.getContext('2d'),tip=$('#tip'),swarm=$('#swarm');let W=0,H=0,sheet=null,hot=null,raf=0,since=0,big=1;
const far=all.filter(p=>!p.solar),pics=new Map(),PAD={l:20,r:20,t:26,b:44},T0=3300,T1=28;
const X=k=>PAD.l+(W-PAD.l-PAD.r)*(Math.log(T0)-Math.log(clamp(k,T1,T0)))/(Math.log(T0)-Math.log(T1)),Y=r=>PAD.t+(H-PAD.t-PAD.b)*(1-(Math.log(clamp(r,.3,30))-Math.log(.3))/(Math.log(30)-Math.log(.3)));
far.forEach((p,i)=>{p.at=i;p.s=0;p.to=1;});
function size(){const r=swarm.getBoundingClientRect();if(!r.width)return;W=r.width;H=r.height;field.width=Math.round(W*dpr);field.height=Math.round(H*dpr);place();since=0;wake();}
let shown=[];
function place(){shown=all.filter(p=>p.radius&&p.sun);for(const p of shown){p.x=X(p.sun);p.y=Y(p.radius);}shown.sort((a,b)=>b.radius-a.radius);}
function aim(){const on=new Set(found);let n=0;for(const p of shown){p.from=p.s;p.to=on.has(p)?1:0;n+=p.to;}for(const p of all)if(p.s==null)p.s=0;
  bigFrom=big;bigTo=clamp(Math.pow(3000/Math.max(n,1),.3),.86,3.4)*clamp(Math.sqrt(W*H/7e5),.62,1.35);since=0;wake();}
let bigFrom=1,bigTo=1;
const rad=p=>(1.9+2.3*Math.pow(p.radius,.52))*big;
function wake(){if(!raf)raf=requestAnimationFrame(frame);}
function frame(now){raf=0;if(!since)since=now;const u=calm?1:clamp((now-since)/520,0,1),e=1-Math.pow(1-u,3);big=bigFrom+(bigTo-bigFrom)*e;for(const p of shown)p.s=(p.from||0)+((p.to||0)-(p.from||0))*e;scene();if(u<1)wake();}
function label(t,x,y,a='left',c='#a9b4cf'){g.textAlign=a;g.lineWidth=4;g.strokeStyle='#070b1dcc';g.strokeText(t,x,y);g.fillStyle=c;g.fillText(t,x,y);}
const MARKS=[[1,'Земля'],[3.88,'Нептун'],[11.2,'Юпитер']];
function scene(){
  g.setTransform(dpr,0,0,dpr,0,0);g.clearRect(0,0,W,H);g.font=`400 14px ${getComputedStyle(document.body).fontFamily}`;
  g.fillStyle='#ffffff1c';for(const [r] of MARKS)g.fillRect(PAD.l,Y(r),W-PAD.l-PAD.r,1);
  if(sheet){const {canvas,cols,cell}=sheet;for(const p of shown){if(p.s<.02)continue;const r=rad(p)*p.s;if(p.thumb){const i=pics.get(p);if(i&&i.naturalWidth)g.drawImage(i,p.x-r*1.2,p.y-r*1.2,r*2.4,r*2.4);continue;}if(p.at>=sheet.count)continue;const d=r/.92;g.drawImage(canvas,(p.at%cols)*cell,Math.floor(p.at/cols)*cell,cell,cell,p.x-d,p.y-d,2*d,2*d);}}
  for(const [r,t] of MARKS)label(T(t),W-PAD.r,Y(r)-7,'right','#dbe2f2');
  const step=W<700?[1000,100,-100,-200]:[2000,1000,500,200,50,-50,-100,-150,-200];for(const c of step)label(T.num(c)+' °C',X(c+273.15),H-14,'center');
  if(W>=700){label(T('горячее'),PAD.l,H-14);label(T('холоднее'),W-PAD.r,H-14,'right');}
  if(hot&&hot.s>.5){const r=rad(hot)+4;g.strokeStyle='#fff';g.lineWidth=2;g.beginPath();g.arc(hot.x,hot.y,r,0,7);g.stroke();}
}
function under(e){const b=field.getBoundingClientRect(),x=e.clientX-b.left,y=e.clientY-b.top,reach=e.pointerType==='touch'?22:7;let best=null,d=1e9;for(const p of shown){if(p.to<1)continue;const q=Math.hypot(p.x-x,p.y-y)-rad(p);if(q<reach&&q<=Math.min(d,Math.max(d,0))){d=q;best=p;}}return best;}
function point(p){if(p===hot)return;hot=p;swarm.classList.toggle('hit',!!p);tip.hidden=!p;if(p){tip.innerHTML=`<b>${esc(p.name)}</b>${T(KIND[p.type])}${p.ly?', '+light(p.ly):''}`;const w=tip.offsetWidth,h=tip.offsetHeight,x=clamp(p.x-w/2,8,W-w-8),y=p.y-rad(p)-h-12;tip.style.transform=`translate(${x}px,${y<0?p.y+rad(p)+12:y}px)`;}if(!raf)scene();}
field.addEventListener('pointermove',e=>{if(e.pointerType!=='touch')point(under(e));});field.addEventListener('pointerleave',()=>point(null));
field.addEventListener('click',e=>{const p=under(e);if(p)show(p);});

// ---- one planet -------------------------------------------------------------------
const card=$('#card'),live=$('#live'),facts=$('#facts');let now=null,turn=0,run=0,last=0,slow=0,held=null;
const STAGE=['','Микробы возможны под поверхностью','Условия допускают микробов','Условия допускают растения','Условия допускают животных'];
function say(p){
  if(p.solar)return p.line;if(p.type==='none')return T('Ни размер, ни масса этой планеты ещё не измерены, поэтому её вид неизвестен.');
  if(p.type==='giant'||p.type==='neptune'||p.type==='mini')return T(!p.t?'Твёрдой поверхности, скорее всего, нет. Температура неизвестна, поэтому цвет условный.':p.t>1400?'Твёрдой поверхности нет. Так горячо, что облака состоят из каменной пыли, а сама планета светится.':p.t>800?'Твёрдой поверхности нет. Горячий тёмный газ почти не отражает свет.':p.t>300?'Твёрдой поверхности нет. Для водяных облаков здесь слишком тепло, и чистый газ выглядит синим.':p.t>150?'Твёрдой поверхности нет. Небо закрывают белые облака из воды.':'Твёрдой поверхности нет. Холодный мир под облаками из аммиака и метана.');
  if(p.melt||p.ground>1350)return T('Так жарко, что камень на поверхности плавится.');
  return T({temperate:'По расчёту на поверхности может быть жидкая вода.',frozen:'По расчёту вода здесь замёрзла.',dry:'По расчёту это сухой мир: воды почти не осталось.',airless:'По расчёту звезда сдула с планеты воздух, остался голый камень.',runaway:'По расчёту океаны выкипели, а плотный воздух держит жар, как на Венере.'}[p.climate]||'Данных мало, чтобы рассчитать климат.');
}
function rows(p){
  const out=[],GOT=['got',T('измерено')],EST=['',T('оценка')],MOD=['',T('расчёт GENESIS')],row=(name,value,tag)=>out.push(`<div><dt>${T(name)}</dt>${value==null?`<dd class="blank">${T('неизвестно')}</dd>`:`<dd>${value}${tag?`<small class="${tag[0]}">${tag[1]}</small>`:''}</dd>`}</div>`);
  const how=m=>p.lim.includes(m)?['got',T('измерен только предел')]:p.est.includes(m)?EST:GOT,limit=m=>p.lim.includes(m+'<')?'< ':p.lim.includes(m+'>')?'> ':'';
  row('Радиус',p.radius&&limit('r')+T('×{x} Земли',{x:two(p.radius)}),how('r'));
  row(p.kind==='msini'?'Масса, не меньше':'Масса',p.mass&&limit('m')+T('×{x} Земли',{x:two(p.mass)}),!p.solar&&!/[rm]/.test(p.est+p.lim)&&p.mass>2*(p.radius/.77)**3.7?['',T('опубликовано, но тяжелее железного шара того же размера')]:how('m'));
  if(p.solar)row('Температура',p.t&&deg(p.t),GOT);
  else{if(p.ground&&(p.type==='rock'||p.type==='ocean'))row('На поверхности',ground(p.ground),MOD);row(p.type==='rock'||p.type==='ocean'?'Без учёта воздуха':'Температура',(p.teq||p.model)&&deg(p.teq||p.model),p.teq?(p.est.includes('t')?EST:['got',T('по публикации')]):EST);}
  if(p.g&&(p.type==='rock'||p.type==='ocean'))row('Тяжесть',two(p.g)+' g',MOD);
  row('Год',p.period&&limit('p')+(p.period>800?T.n(+(p.period/365.25).toPrecision(3),'год'):T.n(+p.period.toPrecision(3),'день',2)),how('p'));
  row('До своей звезды',p.au&&limit('a')+T('{n} а. е.',{n:T.num(p.au,p.au<.1?4:p.au<10?2:0)}),how('a'));
  if(p.flux)row('Свет звезды',T('×{x} земного',{x:two(p.flux)}),MOD);
  if(!p.solar){row('Расстояние от нас',p.ly&&light(p.ly),GOT);
    row('Звезда',esc([p.host,p.spectrum].filter(Boolean).join(', '))+(p.teff?`<small${p.est.includes('s')?'':' class="got"'}>${deg(p.teff)}${p.est.includes('s')?', '+T('оценка'):''}</small>`:''));
    row('Открыта',p.year+`<small>${esc(method(p))}<br>${esc(doc.lists.facility[p.facility])}</small>`);}
  return out.join('');
}
const EARTH={id:'earth-like',surface:'rocky',climate:'temperate',radius:1,ground:288,warm:300,night:270,pa:101325,ocean:700,stageNo:4,stage:4,teff:5772};
function family(p){
  const kin=all.filter(q=>q.host===p.host&&q.radius).sort((a,b)=>(a.au||0)-(b.au||0)),list=kin.includes(p)||!p.radius?kin:[p,...kin],top=Math.max(1,...list.map(q=>q.radius)),k=clamp(300/list.length,60,130)/top,px=r=>Math.max(5,Math.round(r*k));
  const disc=(r,q)=>q.thumb?`<img src="${q.thumb}" alt="" width="${px(r)}" height="${px(r)}">`:`<canvas data-kin="${q.id}" style="width:${px(r)}px;height:${px(r)}px" width="${px(r)*2}" height="${px(r)*2}"></canvas>`;
  const own=list.map(q=>`<button type="button" data-open="${q.id}" ${q===p?'aria-current="true"':''}>${disc(q.radius,q)}<span>${esc(q.solar?q.name:q.name.replace(q.host,'').trim()||q.name)}</span></button>`).join('');
  return list.length?`<h3>${p.solar?T('Солнечная система'):list.length>1?T('Планеты этой звезды и Земля, в одном масштабе'):T('Рядом с Землёй, в одном масштабе')}</h3><div class="row">${own}${p.solar?'':`<div>${disc(1,{...EARTH})}<span>${T('Земля')}</span></div>`}</div>`:'';
}
function show(p,quiet){
  if(!p)return;now=p;turn=0;slow=0;
  const link=p.link&&(Array.isArray(p.link)?doc.links[p.link[0]]+'/'+p.link[1]:''),deep=doc.atlas[p.id],zone={conservative:'Планета в зоне обитаемости: с подходящим воздухом вода на ней могла бы быть жидкой.',optimistic:'Планета у края зоны обитаемости.'}[p.zone];
  facts.innerHTML=`<h2 id="name">${esc(p.name)}</h2><p class="kind">${T(KIND[p.type])}</p><p class="say">${esc(say(p))}${zone?' '+T(zone):''}</p>${p.stageNo?`<p class="fine">${T(STAGE[p.stageNo])}. ${T('Есть ли там жизнь на самом деле, никто не знает.')}</p>`:''}
<dl>${rows(p)}</dl>${family(p)}<div class="ways">${p.solar?`<a class="main" href="../#${p.id}">${T('Спуститься к планете')}</a>`:''}${deep?`<a class="main" href="../${deep}">${T(deep.startsWith('atlas')?'Кто мог бы там жить':'Подробная страница')}</a>`:''}${deep&&deep.startsWith('atlas')?`<a href="../#${deep.split('#')[1]}">${T('Спуститься к планете')}</a>`:''}
${link?`<a href="${esc(link)}">${T('Статья')}: ${esc(p.ref)}</a>`:''}${p.solar?'':`<a href="https://exoplanetarchive.ipac.caltech.edu/overview/${encodeURIComponent(p.name)}">${T('Страница NASA')}</a>`}</div>`;
  $('.note').textContent=p.solar?'':p.type==='none'?T('Вид неизвестен'):T('Вид рассчитан, снимков планеты нет');
  for(const c of facts.querySelectorAll('[data-kin]'))GenesisView.paint(c,c.dataset.kin==='earth-like'?GenesisView.look(EARTH):look(byId.get(c.dataset.kin)),{fill:.96});
  if(!card.open){card.showModal();document.documentElement.style.overflow='hidden';}facts.scrollTop=card.scrollTop=0;
  if(!quiet&&location.hash!=='#'+p.id)history.pushState(null,'','#'+p.id);document.title=p.name+' · GENESIS';spinning();
}
let photo=null;
function spinning(){cancelAnimationFrame(run);last=0;live.width=live.height=Math.round(clamp(live.clientWidth*dpr,200,1000));photo=null;
  if(now.thumb){photo=new Image();photo.onload=()=>{const n=live.width;live.getContext('2d').drawImage(photo,n*.06,n*.06,n*.88,n*.88);};photo.src=now.thumb;return;}draw();if(!calm)run=requestAnimationFrame(tick);}
const draw=()=>GenesisView.paint(live,look(now),{turn});
function tick(t){if(!card.open)return;run=requestAnimationFrame(tick);if(t-last<32||document.hidden)return;const d=last?Math.min(t-last,200):33;last=t;if(!held)turn+=d*4e-5;const a=performance.now();draw();
  if(d>70&&++slow===12&&live.width>420){live.width=live.height=Math.round(live.width*.6);slow=0;}}
live.addEventListener('pointerdown',e=>{held={x:e.clientX,turn};live.setPointerCapture(e.pointerId);});live.addEventListener('pointermove',e=>{if(!held||photo)return;turn=held.turn+(held.x-e.clientX)/live.clientWidth*2.6;if(calm)draw();});
for(const n of ['pointerup','pointercancel'])live.addEventListener(n,()=>{held=null;});
const title=document.title;
card.addEventListener('close',()=>{cancelAnimationFrame(run);document.documentElement.style.overflow='';document.title=title;if(location.hash)history.pushState(null,'',location.pathname+location.search);});
$('#close').addEventListener('click',()=>card.close());
function follow(){const p=byId.get(decodeURIComponent(location.hash.slice(1)));if(p)show(p,true);else if(card.open)card.close();}
addEventListener('popstate',follow);addEventListener('hashchange',follow);
addEventListener('resize',()=>{if(card.open&&!photo)live.width=live.height=Math.round(clamp(live.clientWidth*dpr,200,1000));if(card.open&&calm)draw();});

// ---- go ------------------------------------------------------------------------------
$('#total').textContent=T.num(doc.count);$('#word').textContent=word(doc.count,'экзопланета');
$('#source').textContent=T('Данные: архив экзопланет NASA, выгрузка {d}. «Измерено» значит взято из научной статьи; «оценка» получена из других величин, а не наблюдением.',{d:new Date(doc.retrieved+'T12:00:00Z').toLocaleDateString(T.locale,{day:'numeric',month:'long',year:'numeric'})});
$('#wait').remove();for(const p of all)if(p.thumb){const i=new Image();i.onload=()=>{since=0;wake();};i.src=p.thumb;pics.set(p,i);}
chips();new ResizeObserver(()=>{size();aim();}).observe(swarm);size();choose();follow();
GenesisView.sheet(far.map(look),32*(dpr>1?1.5:1),s=>{sheet=s;if(!raf)scene();});
if(document.fonts)document.fonts.ready.then(()=>{if(!raf)scene();});
window.GENESIS_CATALOG={all,want,choose,show,get found(){return found;},get sheet(){return sheet;}};
})().catch(e=>{console.error(e);const w=document.querySelector('#wait');if(w)w.textContent=T('Каталог не загрузился. Обновите страницу.');});
