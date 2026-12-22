// Life of one planet as the model derives it: chances, tree of life, a card for every species with its 3D body, all
// bodies, reasons and sources. Shown by the atlas page (index.html) and by the article of a planet on the site.
//   const life=GenesisLife.mount(element,{base:'atlas/',onpick:id=>{}});
//   life.show(planet, window.ATLAS[planet.slug], 'species id or nothing');   life.pick(id);   life.clear();
// Needs i18n.js and words.js before it, and an import map with three for the 3D bodies.
(()=>{
'use strict';
const CSS_=`.genesis-life{
&>main{display:grid;grid-template-columns:minmax(0,5fr) minmax(0,7fr);gap:18px;padding:18px 20px}
@media(max-width:900px){&>main{grid-template-columns:minmax(0,1fr)}}
.panel{background:var(--panel);border-radius:20px;padding:20px}.card{view-transition-name:card}
.tree{max-height:78vh;overflow:auto;padding:8px 6px}
.panel:has(>.tree){position:sticky;top:18px;align-self:start}@media(max-width:900px){.panel:has(>.tree){position:static}.tree{max-height:62vh}.tree ul{padding-left:6px!important}.row{flex-wrap:wrap}.row>span:not(.tag):not(.dot){flex:1 1 0}}
.tree ul{list-style:none;margin:0;padding-left:16px;border-left:1px dashed var(--line)}
.tree>ul{padding-left:0;border:0}
.row{display:flex;align-items:center;gap:8px;padding:3px 6px;border-radius:8px;cursor:pointer;min-height:36px}
.row:hover{background:var(--sel)}.row.on{background:var(--sel);font-weight:600}
.row img{width:46px;height:34px;object-fit:contain;flex:none}
.row .dot{width:10px;height:10px;border-radius:50%;flex:none;background:var(--mute)}
.row.clade{font-size:14px;color:var(--mute);cursor:default}
.row.clade b{color:var(--ink);font-weight:600}
.row.extinct{color:var(--mute);font-size:14px}
.tw{border:0;background:none;color:var(--mute);width:22px;height:22px;cursor:pointer;flex:none;font-size:13px;padding:0}
.tag{font-size:12px;border:1px solid var(--line);border-radius:6px;padding:0 6px;color:var(--mute);white-space:nowrap}
.tag{flex:none}
.row.clade{flex-wrap:wrap}.row.clade b{flex:0 1 auto}
.tag.new{border-color:var(--acc);color:var(--acc)}
.card h2{font-size:clamp(28px,2.6vw,40px);margin-bottom:8px}
.sub{color:var(--mute);margin:0 0 12px}
.stage{position:relative;aspect-ratio:4/3;background:radial-gradient(ellipse at 50% 70%,light-dark(#fff,#33426e),light-dark(#c3d3e6,#141d3b));border-radius:12px;overflow:hidden}
.stage img,.stage canvas{width:100%;height:100%;object-fit:contain;display:block}
.stage .ctl{position:absolute;right:10px;bottom:10px;display:flex;gap:8px}
.btn{font:500 15px Geologica;border:0;border-radius:99px;padding:10px 20px;min-height:44px;background:var(--acc);color:var(--accink);cursor:pointer;transition:transform .2s}.btn:hover{transform:scale(1.04)}@media(max-width:520px){.btn{font-size:14px;padding:10px 14px;white-space:nowrap}}
.btn.alt{background:light-dark(#ffffffd9,#0b1024d9);color:var(--ink)}
.facts{display:grid;grid-template-columns:repeat(auto-fit,minmax(130px,1fr));gap:10px;margin:14px 0}
.facts div{border-top:2px solid var(--line);padding-top:6px}.facts b{display:block;font-size:19px}.facts span{font-size:13px;color:var(--mute)}
.why{display:grid;gap:10px;margin-top:8px}
.why article{border-top:1px solid var(--line);padding:14px 0 4px}
.why h3{font:600 16px Geologica;margin:0 0 2px}.why h3 em{font-style:normal;color:var(--acc)}
.why p{margin:2px 0 6px}
.chips{display:flex;flex-wrap:wrap;gap:6px}
.chip{font-size:13px;background:light-dark(#e6ecf6,#1f2a4d);border-radius:6px;padding:2px 8px}
.lv{--c:#8a8f8c;display:inline-block;font:600 12px Geologica;border-radius:6px;padding:1px 8px;margin-left:8px;color:#fff;background:var(--c);vertical-align:2px}
.lv-physics{--c:#2b6cb0}.lv-pattern{--c:#23805a}.lv-hypothesis{--c:#a86400}.lv-drawn{--c:#6f7572}
.ev{display:grid;grid-template-columns:minmax(120px,220px) 1fr;gap:4px 12px;align-items:center;font-size:14px;margin:4px 0 8px}
@media(max-width:520px){.ev{grid-template-columns:1fr}}
.share{position:relative;height:12px;border-radius:6px;background:light-dark(#dbe3ef,#2b3557)}
.share i{position:absolute;inset:0 auto 0 0;border-radius:6px;background:var(--leaf);transform-origin:0 50%;animation:grow .7s cubic-bezier(.2,.8,.2,1)}
.share u{position:absolute;top:-3px;bottom:-3px;width:3px;background:var(--ink);border-radius:2px}
.legend{display:flex;flex-wrap:wrap;gap:6px 14px;font-size:14px;margin:10px 0}.legend .lv{margin:0 6px 0 0}
.vars{display:flex;gap:10px;overflow-x:auto;padding:4px 2px 10px}
.var{flex:0 0 138px;border:1px solid var(--line);border-radius:12px;padding:8px;font-size:13px}
.var.me{border:2px solid var(--acc)}
.var img,.var .no{width:100%;aspect-ratio:4/3;object-fit:contain;display:grid;place-items:center;color:var(--mute);text-align:center;font-size:12px}
.var b{display:block;font-size:19px}
.slide{border:1px solid var(--line);border-radius:12px;padding:12px;margin:8px 0 14px}
.slide select{font:16px Geologica;padding:8px;border-radius:8px;border:1px solid var(--line);background:var(--panel);color:var(--ink);min-height:44px;max-width:100%}
.slide input{width:100%;accent-color:var(--acc);min-height:36px}
.src{font-size:13px;color:var(--mute)}
&>section.band{padding:26px 20px 40px}
&>section.band h2{font-size:clamp(28px,3.4vw,52px);margin:26px 0 20px}
.grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(150px,1fr));gap:10px}
.tile{background:var(--panel);border-radius:16px;padding:10px;cursor:pointer;text-align:center;font-size:14px;overflow:hidden}.tile img{transition:transform .5s cubic-bezier(.2,1.3,.4,1)}
.tile img{width:100%;aspect-ratio:4/3;object-fit:contain}
.tile:hover img{transform:scale(1.16) rotate(-2deg)}
.list{display:grid;gap:8px;max-width:900px}
.list p{margin:0}
.refs{font-size:14px;columns:2 320px;gap:24px}.refs li{break-inside:avoid;margin-bottom:4px}
.scalebar{position:absolute;left:14px;bottom:14px;color:#fff;font-size:13px;text-shadow:0 1px 3px #000;pointer-events:none}.scalebar i{display:block;height:3px;background:#fff;box-shadow:0 0 3px #000;margin-bottom:3px}
.empty{padding:30px;text-align:center;color:var(--mute)}
.note{font-size:13px;color:var(--mute)}
.odds:empty{display:none}.olevel{display:flex;flex-wrap:wrap;gap:4px 22px;align-items:baseline;padding:12px 0;border-top:1px solid var(--line);font-size:17px}.olevel>b{min-width:min(100%,280px);font-weight:600}.odds .note{max-width:90ch}.odds .note{color:inherit;opacity:.75}
}
@keyframes grow{from{transform:scaleX(0)}}
::view-transition-old(root),::view-transition-new(root){animation:none}::view-transition-group(card){animation-duration:.28s}`;
let styled=false;
function mount(root,{base:at='',onpick=()=>{}}={}){
if(!styled){styled=true;const e=document.createElement('style');e.textContent=CSS_;document.head.append(e);}
root.classList.add('genesis-life');
root.innerHTML=`<section class="band wrap odds" id="odds"></section>
<main class="wrap">
  <div class="panel"><h2 style="font-size:26px;margin:4px 6px 12px">${T('Дерево жизни')}</h2><div class="tree" id="tree"></div></div>
  <div class="panel card" id="card"></div>
</main>
<section class="band wrap" id="gallery"></section>
<section class="band wrap" id="reasons"></section>`;
const $=s=>root.querySelector(s);
const esc=s=>String(s??'').replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
const {fmt,mass,len,NICHE,NICHES,BIOME,ZONE,COVER,SKEL,FORM,ONE,NAME,RUNAME,LAYER,HABIT,STEM,LEAF,TRAIT,DRV,COLW,colw,VAL,tv,words,unitsRu,name,local,RU,WHERE,LIQ,WHY,why,ru,PLACE,DRAWN,bodyWords,title,cap,describe,treeLabel,traitValue,TOPIC}=window.GENESIS_WORDS;
const STAGE={none:T('условий для жизни нет'),subsurface:T('условия допускают только микробов под поверхностью'),microbial:T('условия допускают: до микробов'),plants:T('условия допускают: до растений (для животных — нет)'),animals:T('условия допускают: до растений и животных')};
const STAGE_OBS={microbial:T('жизнь наблюдается: микробы'),plants:T('жизнь наблюдается: растения'),animals:T('жизнь наблюдается: растения и животные')};
// Chances (exoplanet `odds`, src/ExoplanetOdds.h): never one number for life, only a range "if the conditions hold".
const pc=x=>x==null?'—':x>=0.995?'>99 %':x>=0.1?Math.round(100*x)+' %':x>=0.01?fmt(100*x,1)+' %':'<1 %';
const rng=(lo,hi)=>lo==null?pc(hi):pc(lo)===pc(hi)?pc(hi):pc(lo).replace(' %','')+' – '+pc(hi);
const sh=x=>x==null?'—':Math.round(100*x)+' %';
const cond=(lo,hi,n)=>n>1?(lo==null||sh(lo)===sh(hi)?sh(hi):sh(lo).replace(' %','')+'–'+sh(hi))+T(' выборок'):hi>=0.5?T('есть'):T('нет');
const observed=()=>A.claim==='observed'||((A.exoplanet||{}).verdict||{}).claim==='observed';

// Evidence: labels, shares of the runs, variants and planet sliders (docs/evidence.md).
const LEVEL={physics:[T('Физика'),T('следует из измеренных или выведенных условий планеты')],pattern:[T('Закономерность'),T('сошлось с земными данными, под которые модель не настраивали')],hypothesis:[T('Гипотеза'),T('вывод нашей модели, проверить его пока нечем')],drawn:[T('Дорисовано'),T('нужно для картинки, планета этого не задаёт')]};
const LEVELC={physics:0x2b6cb0,pattern:0x2f9e6e,hypothesis:0xe0a030,drawn:0x9a9f9c};
const share=x=>fmt(x/10,0)+' %';
const lv=l=>`<span class="lv lv-${esc(l)}" title="${esc((LEVEL[l]||['',''])[1])}">${esc((LEVEL[l]||[l])[0])}</span>`;
const NUMERIC={size:1.6,height:1.6,eyes:1.25,proportions:1.25,colour:0};
function evidence(r){
  const e=r.evidence;if(!e||e.share==null)return e&&e.outsideEarth?T('<p class="note">Планета вне диапазона земных данных: это экстраполяция.</p>'):'';
  const say=[];
  if(r.trait==='place')say.push(`${T('Ниша занята в')} ${share(e.share)} ${T('прогонов на этой планете и в')} ${share(e.elsewhere)} ${T('на случайных.')}`);
  else{
    const num=r.trait in NUMERIC;
    say.push(`${share(e.share)} ${T('прогонов')}${num?(NUMERIC[r.trait]?` ${T('(в пределах ×')}${fmt(NUMERIC[r.trait],2)})`:T(' (тот же цвет на словах)')):''}; ${num?'':`${T('случайная модель')} ${share(e.chance)}, `}${T('другие планеты')} ${share(e.elsewhere)}.`);
    say.push({planet:T('Признак говорит об этой планете.'),general:T('Признак не случаен, но так было бы и на большинстве планет.'),chance:num?T('Не отличается от случайной планеты.'):T('<b>Не отличается от случайности:</b> признаком планеты его считать нельзя.'),rule:T('Правила ниши почти не оставляют другого выбора.')}[e.verdict]||'');
  }
  if(e.rows&&e.level!=='pattern'&&e.rows.some(x=>!x.agrees))say.push(T('Сверка с Землёй: ')+e.rows.filter(x=>!x.agrees).length+T(' из ')+e.rows.length+T(' не сходится.'));
  if(e.rows&&e.rows.some(x=>x.agrees&&x.repaired))say.push(T('С земными данными сходится, но только после правки модели, поэтому доказательством не считается.'));
  if(e.outsideEarth)say.push(T('Планета вне диапазона земных данных: это экстраполяция.'));
  const mark=r.trait==='place'||r.trait in NUMERIC?e.elsewhere:e.chance;
  return `<div class="ev"><div class="share" role="img" aria-label="${share(e.share)} ${T('прогонов">')}<i style="width:${e.share/10}%"></i><u style="left:calc(${mark/10}${T('% - 1px)" title="без связи с планетой">')}</u></div><div>${say.join(' ')}</div></div>`;
}
function variantImg(s,t){
  const v=(A.variantForms||[]).find(v=>v.group===s.group&&v.topology===t);if(!v)return null;
  const f=v.mesh?A.forms.find(f=>f.id===v.mesh):v;return f&&f.png?base()+f.png:null;
}
function variantFails(s,t){
  const v=(A.variantForms||[]).find(v=>v.group===s.group&&v.topology===t);if(!v)return false;
  const f=v.mesh?A.forms.find(f=>f.id===v.mesh):v;return !!(f&&f.mechanics&&f.mechanics.verdict==='fail');
}
function variantsHtml(s){
  if(!s.variants||!s.variants.length)return '';
  const own=img(s);
  return `<h3 style="font-size:18px;margin-top:14px">${T('Кто ещё мог бы здесь жить')}</h3><p class="note">${T('Как часто каждое тело выигрывает эту нишу, если цены модели неточны до ×')}${fmt(A.evidence.ensemble.spreadPercent/100,2)}${T('. В рамке показанный вид.')}</p>
  <div class="vars">${s.variants.map(v=>{const im=v.shown?own:variantImg(s,v.topology);return `<div class="var${v.shown?' me':''}">${im?`<img src="${esc(im)}" alt="" loading="lazy">`:`<div class="no">${variantFails(s,v.topology)?T('модель не прошла проверку прочности'):T('модели нет')}</div>`}<b>${share(v.share)}</b>${esc(bodyWords(s,v.topology))}${v.massMg?`<div class="note">${mass(v.massMg)}</div>`:''}</div>`}).join('')}</div>`;
}
const SLIDE={gravityMilliG:[T('Тяжесть'),x=>fmt(x/1000,2)+' g'],pressurePa:[T('Давление'),x=>fmt(x/101325,2)+T(' атм')],oxygenPermille:[T('Доля кислорода'),x=>fmt(x/10,1)+' %'],lightPermille:[T('Свет звезды'),x=>'×'+fmt(x/1000,2)+T(' земного')],rainMm:[T('Осадки'),x=>fmt(x,0)+T(' мм')],temperatureC:[T('Температура'),x=>fmt(x,0)+' °C']};
function sliderHtml(s){
  if(!s.sliders)return '';
  return `<h3 style="font-size:18px;margin-top:6px">${T('Что изменит планета')}</h3><div class="slide"><label>${T('Меняем:')} <select id="slk">${Object.keys(s.sliders).map(k=>`<option value="${k}">${esc(SLIDE[k][0])}</option>`).join('')}</select></label>
  <input type="range" id="slv" min="0" max="6" step="1" value="3" aria-label="${T('Значение')}"><div id="slo" aria-live="polite"></div><p class="note" style="margin:6px 0 0">${T('Меняется одно число, климат за ним не пересчитывается. Показано самое дешёвое тело, без истории эволюции.')}</p></div>`;
}
// Outside the range of Earth's data (docs/evidence.md) every forecast is an extrapolation.
function beyond(s,k,i){
  const at=q=>s.sliders[q].values[q===k?i:3],g=at('gravityMilliG'),t=at('temperatureC'),o=at('pressurePa')*at('oxygenPermille')/101325/209.5;
  return g<900||g>1100||t<-10||t>30||(s.kingdom==='animal'&&(o<.57||o>1.67));
}
function sliderShow(s){
  const k=$('#slk').value,i=+$('#slv').value,d=s.sliders[k],size=d.massMg||d.heightMm,f=d.massMg?mass:len;
  const now=d.body[3],b=d.body[i];
  $('#slo').innerHTML=`<b>${esc(SLIDE[k][1](d.values[i]))}</b>${i===3?T(' (как сейчас)'):''}${beyond(s,k,i)?T(' <span class="lv lv-hypothesis">Экстраполяция</span>'):''}: `+(b==null?T('в этой нише никто не выживает.'):`${esc(bodyWords(s,b))}; ${f(size[i])}.`+(i!==3&&now!=null?(b!==now?T(' <b>Тело другое.</b>'):T(' Тело то же.'))+` ${d.massMg?T('Масса'):T('Высота')} ×${fmt(size[i]/size[3],2)}.`:''));
}

let P=null,A=null,sel=null,viewer=null;
function sp(id){return A.species.find(s=>s.id===id);}
function form(s){return s&&s.mesh?A.forms.find(f=>f.id===s.mesh):null;}
function base(){return at+P.slug+'/';}
function img(s){const f=form(s);return f&&f.png?base()+f.png:null;}
function swatch(v){const m=/rgb (\S+) (\S+) (\S+)/.exec(v);if(!m)return '';const c=[m[1],m[2],m[3]].map(x=>Math.round(255*Math.pow(Math.min(1,+x),1/2.2)));return `<span style="display:inline-block;width:14px;height:14px;border-radius:4px;vertical-align:-2px;margin-right:6px;background:rgb(${c.join(',')})"></span>`;}
function srcLink(k){const s=A.sources.find(x=>x.key===k);if(!s)return '';return s.link?`<a href="${esc(s.link)}">${esc(s.cite.split(':')[0])}</a>`:esc(s.cite.split(':')[0]);}

// The honest chance of life: conditions as a share of samples, the chance only as a range if they
// hold, and the assumption that sets the range's low end always next to it.
function renderOdds(){
  const o=(A.exoplanet||{}).odds;const el=$('#odds');
  if(!o||!o.levels){el.innerHTML='';return;}
  const LV={life:T('Жизнь'),photosynthesis:T('Кислородный фотосинтез'),animals:T('Крупные животные')};
  const row=l=>`<div class="olevel" data-level="${esc(l.level)}" ${T.code==='en'?`title="${esc(l.text||'')}"`:''}><b>${LV[l.level]||esc(l.level)}</b>`+
    (l.observed?`<span class="tag">${T('наблюдается')}</span>`:'')+
    `<span>${T('условия:')} ${cond(l.conditionsLow,l.conditions,o.samples)}</span>`+
    (l.given?`<span>${l.observed?T('модель для двойника Земли'):T('при подходящих условиях')} <b>${rng(l.given.low,l.given.high)}</b></span>`+(l.givenLife?`<span class="note">${T('если жизнь зародилась:')} ${rng(l.givenLife.low,l.givenLife.high)}</span>`:''):`<span class="note">${T('шанс не оцениваем: условий нет')}</span>`)+`</div>`;
  el.innerHTML=`<h2>${T('Шанс жизни')}</h2>${o.levels.map(row).join('')}`+
    (o.hidden?`<div class="olevel" data-level="hidden"><b>${T('Подо льдом или в породе')}</b><span>${T('условия:')} ${cond(null,o.hidden.conditions,o.samples)}</span><span class="note">${T('шанс не оцениваем: на Земле такого зарождения не видно')}</span></div>`:'')+
    `<p class="note"><b>${T('Зарождение: допущение.')}</b> ${T('Как часто зарождается жизнь, неизвестно: Земля — единственный случай. Вилка предполагает, что ни один шаг не длится в среднем дольше 1000 млрд лет; нижний край задаёт этот выбор, а не данные, и земная летопись допускает, что жизнь ещё реже.')}${o.samples>1?T(' Условия — доля из ')+o.samples+T(' выборок по погрешностям каталога; нижний край учитывает воду, потерянную при молодой звезде.'):''}</p>`;
}

function renderTree(){
  const kids={};for(const n of A.tree){(kids[n.parent||'']=kids[n.parent||'']||[]).push(n);}
  const label=n=>treeLabel(n,n.species?sp(n.species):null,observed());
  const inno=n=>n.innovation?n.innovation.split(', ').map(x=>`<span class="tag new">${esc(x.startsWith('to ')?'→ '+(NICHE[x.slice(3)]||x.slice(3)):x.startsWith('into ')?'→ '+name(x.slice(5)):tv(x))}</span>`).join(''):'';
  const node=(n,depth)=>{
    const ch=kids[n.id]||[];
    let row;
    if(n.kind==='species'){const s=sp(n.species);const im=s&&img(s);
      row=`<div class="row" data-s="${esc(n.species)}">${im?`<img src="${esc(im)}" alt="" loading="lazy">`:'<span class="dot"></span>'}<span>${esc(label(n))}</span>${inno(n)}</div>`;}
    else if(n.kind==='minds'){const m=n.minds||{};const h=m.hard||{};const g=m.gated||{};
      const CEIL={none:T('нет'),tools:T('орудия'),fire:T('огонь'),metal:T('металл'),industry:T('промышленность'),astronomy:T('астрономия'),spaceflight:T('космос')};
      const HAB={land:T('суша'),sea:T('море'),'under-ice':T('подо льдом'),none:'—'};
      const ev=[h.ever,g.ever].filter(x=>x!=null);
      row=`<div class="row clade" ${T.code==='en'?`title="${esc((n.because||[]).join(' '))}"`:''}><b>${m.ceiling==='none'?T('Разумных нет'):T('Разумные: ')+esc(HAB[m.habitat]||m.habitat)}</b>`+
        (m.ceiling!=='none'?`<span class="tag">${T('потолок:')} ${esc(CEIL[m.ceiling]||m.ceiling)}</span><span class="tag" title="${T('Вилка двух прочтений земной летописи (трудные шаги … ворота), при подходящих условиях')}">${T('при подходящих условиях')} ${ev.length?rng(Math.min(...ev),Math.max(...ev)):'—'}</span><span class="tag">${T('трудные шаги: ×')}${fmt(h.vsEarth,2)} ${T('Земли')}</span>${h.medianGyr!=null?`<span class="tag">~${fmt(h.medianGyr,1)} ${T('млрд лет')}</span>`:''}`:'')+
        (m.stoppedBy&&(T.code==='en'||why(m.stoppedBy)!==m.stoppedBy)?`<span class="tag">${esc(why(m.stoppedBy))}</span>`:'')+`</div>`;}
    else if(n.kind==='extinct'){row=`<div class="row extinct">✝ <span>${esc(label(n))}</span><span class="tag">${n.cause==='catastrophe'?T('катастрофа'):n.cause==='habitat lost'?T('потеря среды'):T('вытеснена')}${T(', эпоха')} ${n.died}</span>${inno(n)}</div>`;}
    else row=`<div class="row clade">${ch.length?`<button class="tw" aria-expanded="true" aria-label="${T('Свернуть')}">▾</button>`:''}<b>${esc(label(n))}</b>${n.born!=null&&n.kind==='clade'&&n.line!=null?`<span class="tag">${T('эпоха')} ${n.born}</span>`:''}${inno(n)}</div>`;
    return `<li>${row}${ch.length?`<ul>${ch.map(c=>node(c,depth+1)).join('')}</ul>`:''}</li>`;
  };
  $('#tree').innerHTML=`<ul>${(kids['']||[]).map(n=>node(n,0)).join('')}</ul><p class="note">${T('✝ — вымершие линии, дольше всех державшие нишу. Оранжевые метки — что изменилось в линии (новый признак, ниша или биом).')}</p>`;
}

// Leaf reflectance 400-1150 nm with its pigments (plan.pigments, src/Pigment.h) and the leaf, autumn and frost colours.
function rgbCss(c){const k=Math.max(...c)>1?1000:1;return 'rgb('+c.map(x=>Math.round(255*Math.pow(Math.min(1,Math.max(0,x/k)),1/2.2))).join(',')+')';}
function spectrum(s){
  const g=s.pigments;if(!g||!g.reflectance)return '';
  const W=320,H=110,x=nm=>14+(nm-400)/750*(W-24),y=r=>H-18-r/600*(H-30);
  const pts=g.reflectance.map((r,i)=>x(400+50*i).toFixed(1)+','+y(r).toFixed(1)).join(' ');
  const mark=(nm,t,c,ty=16,left=false)=>nm?`<line x1="${x(nm)}" x2="${x(nm)}" y1="8" y2="${H-18}" stroke="${c}" stroke-dasharray="3 3"/><text x="${left?x(nm)-3:x(nm)+3}" y="${ty}" font-size="9" fill="${c}" text-anchor="${left?'end':'start'}">${t}</text>`:'';
  const vis=[];for(let nm=400;nm<=700;nm+=20){const h=nm<440?270:nm<490?240-(nm-440)*1.2:nm<580?180-(nm-490)*1.6:nm<620?36-(nm-580)*.6:12-(nm-620)*.15;vis.push(`<rect x="${x(nm)}" y="${H-14}" width="${x(nm+20)-x(nm)+.5}" height="6" fill="hsl(${h},85%,50%)"/>`);}
  const sw=(c,t)=>c?`<span class="chip"><span style="display:inline-block;width:12px;height:12px;border-radius:3px;vertical-align:-2px;margin-right:5px;background:${rgbCss(c)}"></span>${t}</span>`:'';
  return `<h3 style="font-size:16px;margin-top:6px">${T('Пигменты и спектр листа')}</h3>
  <svg viewBox="0 0 ${W} ${H}${T('" width="100%" style="max-width:420px" role="img" aria-label="Отражение листа по длинам волн">')}
  ${vis.join('')}<polyline points="${pts}" fill="none" stroke="currentColor" stroke-width="2"/>
  ${mark(g.peakNm,T('антенна'),'#c0392b',16,true)}${mark(g.coreNm,'','#8e44ad')}${mark(g.redEdgeNm,T('красный край'),'#7f8c8d',28)}
  <text x="${x(400)}" y="${H-1}" font-size="9" fill="currentColor">400</text><text x="${x(700)-8}" y="${H-1}" font-size="9" fill="currentColor">700</text><text x="${x(1100)-12}" y="${H-1}${T('" font-size="9" fill="currentColor">1100 нм')}</text></svg>
  <div class="chips">${sw(s.leafColor,T('лист'))}${sw(s.autumnColor,T('осень'))}${sw(s.chillColor,T('после заморозков'))}${s.accent?sw(s.accent,T('цветки')):''}<span class="chip">${T('озон')} ${g.ozoneDu} DU</span><span class="chip">${T('полезные фотоны ×')}${(g.usablePermille/1000).toLocaleString(T.locale,{maximumFractionDigits:2})}</span></div>`;
}

// What the finished 3D body was checked for (src/Mechanics.h): what it asks for against what it has.
const MECH={bone:T('Кости ног'),cuticle:T('Панцирь ног'),buckling:T('Ноги не гнутся под весом'),muscle:T('Мышцы ног'),stand:T('Стоит, не падая'),wind:T('Буря'),neck:T('Шея держит голову'),tail:T('Хвост'),flight:T('Сила для полёта'),headwind:T('Полёт против ветра'),wing:T('Кость крыла'),glide:T('Скорость посадки'),cold:T('Тепло в холодный месяц'),heat:T('Охлаждение в тёплый месяц'),mass:T('Вес модели против плана'),closed:T('Кожа замкнута'),skin:T('Сетка тоньше плана')};
const HELD={ok:T('с запасом'),strained:T('на пределе'),fail:T('не держит')};
function mechanics(f){
  const m=f&&f.mechanics;if(!m)return '';
  const row=c=>{const k=c.value>0?c.limit/c.value:Infinity;return `<span class="chip" ${T.code==='en'?`title="${esc(c.why)}"`:''}>${esc(MECH[c.id]||c.id)}: ${c.id==='mass'?T('расходится ×')+c.value.toLocaleString(T.locale,{maximumFractionDigits:1}):c.id==='skin'?T('ошибка сетки, взято сечение из плана'):HELD[c.verdict]+(k<100?' ×'+k.toLocaleString(T.locale,{maximumFractionDigits:1}):'')}</span>`;};
  const order={fail:0,strained:1,ok:2};
  return `<h3 style="font-size:18px;margin-top:6px">${T('Выдержит ли такое тело')}</h3><p class="note">${m.verdict==='fail'?T('Нет: готовое тело измерено, и на этой планете оно не живёт, поэтому 3D-модели нет.'):T('Да.')} ${T('Проверена сама 3D-модель (она весит')} ${esc(mass(m.massKg*1e6))}${T('), а не формулы плана. Число — запас: во сколько раз тело способно на большее, чем нужно.')}</p><div class="chips">${[...m.checks].sort((a,b)=>order[a.verdict]-order[b.verdict]).map(row).join('')}</div>`;
}

function renderCard(){
  const s=sel&&sp(sel);
  if(viewer){viewer.dispose();viewer=null;}
  if(!s){$('#card').innerHTML=A.stage==='none'?`<div class="empty"><h2>${T('Условий для жизни здесь нет')}</h2><p>${T('Причины — в разделе «Почему на планете такая жизнь» ниже.')}</p></div>`:`<div class="empty">${T('Выберите вид в дереве.')}</div>`;return;}
  const f=form(s),im=img(s);
  const same=f?f.species.length:0;
  const facts=[];
  if(s.kingdom==='animal'){facts.push([T('Масса'),mass(s.massMg)],[T('Длина тела'),len(s.lengthMm)],[T('Ниша'),NICHE[s.group]]);if(s.since!=null&&s.since>=0)facts.push([T('Держит нишу с'),`${T('эпохи')} ${s.since}`]);facts.push([T('Биомов'),String(s.biomes.length)]);}
  if(s.kingdom==='plant'){facts.push([T('Высота'),len(s.heightMm)],[T('Ярус'),LAYER[s.group]],[T('Биомов'),String(s.biomes.length||1)]);}
  const reasons=(s.reasons||[]).map(r=>`<article><h3>${r.trait==='colour'?swatch(r.value):''}${esc(TRAIT[r.trait]||r.trait)}: <em>${esc(r.trait==='colour'&&/^rgb/.test(r.value)?'':traitValue(r))}</em>${r.evidence?lv(r.evidence.level):''}</h3>${evidence(r)}<p>${esc(ru(r.because))}</p>${r.drivers&&r.drivers.length?`<div class="chips">${r.drivers.filter(d=>d.key!=='lives in'&&d.key!=='grows in'&&d.key!=='habitat').map(d=>`<span class="chip">${esc(DRV[d.key]||d.key)}: ${esc(unitsRu(d.value))}${d.earth?` <span class="src">${T('(Земля')} ${esc(unitsRu(d.earth))})</span>`:''}</span>`).join('')}</div>`:''}${r.sources&&r.sources.length?`<div class="src">${T('Основа:')} ${r.sources.map(srcLink).join('; ')}</div>`:''}</article>`).join('');
  const where=s.biomes.length?s.biomes.map(id=>{const b=A.biomes.find(x=>x.id===id);return b?name(b.kind)+' ('+(ZONE[b.zone]||b.zone)+')':''}).filter((x,i,a)=>x&&a.indexOf(x)===i).join(', '):PLACE(s.place);
  $('#card').innerHTML=`<h2>${esc(title(s))}</h2><p class="sub">${esc(where)}</p>
  <div class="stage" id="stage">${im?`<img src="${esc(im)}" alt="${esc(title(s))}">`:`<div class="empty">${s.kingdom==='microbe'?T('Готовлю макросъёмку…'):f&&f.mechanics&&f.mechanics.verdict==='fail'?T('Модель снята: такое тело здесь не выживет.'):T('Модель не построена.')}</div>`}
  ${f&&f.glb?`<div class="ctl"><button class="btn alt" id="vev" aria-pressed="false">${T('Покрасить по меткам')}</button><button class="btn" id="v3d">${T('Открыть в 3D')}</button></div>`:s.kingdom==='microbe'&&!dark(s)?`<div class="ctl"><button class="btn" id="mz" aria-pressed="false">${T('Под микроскопом')}</button></div>`:''}</div>
  ${s.kingdom==='microbe'?`<p class="note">${T('Изображение дорисовано по земным микробам:')} ${dark(s)?T('бесцветные палочки и шарики в слизи на зерне минерала, света там нет.'):T('сверху клетки, ловящие свет, под ними пурпурные серные бактерии, ниже чёрный сульфид железа и песок. Цвет верхнего слоя задаёт звезда.')}</p>`:''}
  <div class="legend" aria-label="${T('Метки обоснования')}">${Object.entries(LEVEL).map(([k,[n,t]])=>`<span>${lv(k)}${esc(t)}</span>`).join('')}</div>
  <p>${esc(describe(s))}</p>
  ${s.drawn?`<p class="note">${T('Дорисовано, ни планета, ни модель этого не решают:')} ${esc(s.drawn.map(x=>DRAWN[x]||x).join(', '))}.</p>`:''}
  ${variantsHtml(s)}
  ${sliderHtml(s)}
  ${same>1?`<p class="note">${T('Одна 3D-модель на')} ${same} ${T('близких вида (та же ниша и строение тела, масса в пределах ×1,6).')}</p>`:''}
  <div class="facts">${facts.map(([k,v])=>`<div><b>${esc(v)}</b><span>${esc(k)}</span></div>`).join('')}</div>
  ${s.kingdom==='plant'?spectrum(s):mechanics(f)}
  <h3 style="font-size:18px;margin-top:6px">${T('Почему он такой')}</h3><p class="note">${T('Цены — условные единицы модели тела: отбор и эволюция предпочитают более дешёвое тело в данном климате.')}${A.evidence&&A.evidence.ensemble?T(' Полоса — доля прогонов, где признак появился; чёрточка — его доля в случайной модели, а для чисел, места и цвета на случайных планетах.'):''}</p><div class="why">${reasons}</div>`;
  const b=$('#v3d'),url=f&&f.glb&&((window.GLBURL||{})[base()+f.glb]||base()+f.glb);if(b)b.onclick=()=>open3d(url,s);
  if(s.kingdom==='microbe')closeup(s,'mat');
  const ve=$('#vev');if(ve)ve.onclick=async()=>{const on=ve.getAttribute('aria-pressed')!=='true';if(!viewer)await open3d(url,s);if(!viewer)return;viewer.paint(on);ve.setAttribute('aria-pressed',String(on));ve.textContent=on?T('Вернуть окраску'):T('Покрасить по меткам');};
  if(s.sliders){$('#slk').onchange=()=>{$('#slv').value=3;sliderShow(s);};$('#slv').oninput=()=>sliderShow(s);sliderShow(s);}
  for(const r of root.querySelectorAll('.row.on'))r.classList.remove('on');
  const row=root.querySelector(`.row[data-s="${CSS.escape(sel)}"]`);if(row)row.classList.add('on');
}

// Colours every part of the body by what its trait rests on: joints are named after the parts (body_3, limb0_L_2).
function painter(THREE,root,s){
  const level=t=>t?((s.reasons||[]).find(r=>r.trait===t)||{evidence:{level:'hypothesis'}}).evidence.level:'drawn';
  const colour=l=>new THREE.Color(LEVELC[l]),was=new Map();
  return on=>root.traverse(o=>{
    if(!o.isMesh)return;
    if(!on){if(was.has(o))o.material=was.get(o);return;}
    if(!was.has(o))was.set(o,o.material);
    if(!o.isSkinnedMesh){o.material=new THREE.MeshStandardMaterial({color:colour(level(s.kingdom==='plant'?'form':'size')),roughness:.8,side:THREE.DoubleSide});return;}
    const g=o.geometry,n=g.attributes.position.count,ix=g.attributes.skinIndex,w=g.attributes.skinWeight,c=new Float32Array(n*3);
    const by=o.skeleton.bones.map(b=>{const part=(/^[a-z]+/.exec(b.name)||[''])[0];return colour(level(part==='root'?'size':(A.evidence.parts||{})[part]));});
    for(let i=0;i<n;i++){let k=0;for(let j=1;j<4;j++)if(w.getComponent(i,j)>w.getComponent(i,k))k=j;const q=by[ix.getComponent(i,k)]||by[0];c.set([q.r,q.g,q.b],i*3);}
    const h=g.clone();h.setAttribute('color',new THREE.BufferAttribute(c,3));o.geometry=h;
    o.material=new THREE.MeshStandardMaterial({vertexColors:true,roughness:.8,side:THREE.DoubleSide});
  });
}
// Microbes: a macro shot of the mat and its cells (microbes.js), open at once.
const look=s=>s.look||(s.place==='surface'?(A.species.find(x=>x.kingdom==='microbe'&&x.look)||{}).look||'':'colourless');
const dark=s=>/colourless/.test(look(s));
async function closeup(s,scale){
  const stage=$('#stage'),empty=stage.querySelector('.empty'),z=$('#mz');
  try{
    const [m,{OrbitControls}]=await Promise.all([import('./microbes.js'),import('three/addons/controls/OrbitControls.js')]);
    if(!stage.isConnected)return;
    if(viewer){viewer.dispose();viewer=null;}
    viewer=await m.open(stage,{look:look(s),scale,OrbitControls});if(empty)empty.remove();
    if(z){z.textContent=scale==='mat'?T('Под микроскопом'):T('Мат целиком');z.setAttribute('aria-pressed',String(scale!=='mat'));z.onclick=()=>closeup(s,scale==='mat'?'cells':'mat');}
  }catch(e){if(empty)empty.textContent=T('Макросъёмка не загрузилась: ')+e.message+'.';}
}
async function open3d(url,s){
  if(viewer)return;
  const stage=$('#stage');stage.querySelector('img')?.remove();
  const note=document.createElement('div');note.className='empty';note.textContent=T('Загружаю модель…');stage.prepend(note);
  try{
    const THREE=await import('three');const {GLTFLoader}=await import('three/addons/loaders/GLTFLoader.js');
    const {OrbitControls}=await import('three/addons/controls/OrbitControls.js');const {MeshoptDecoder}=await import('three/addons/libs/meshopt_decoder.module.js');
    const r=new THREE.WebGLRenderer({antialias:true,alpha:true});r.outputColorSpace=THREE.SRGBColorSpace;
    const w=stage.clientWidth,h=stage.clientHeight;r.setSize(w,h);r.setPixelRatio(Math.min(devicePixelRatio,2));
    const scene=new THREE.Scene();scene.add(new THREE.HemisphereLight(0xe8f0ff,0x6b5a45,1.7));const sun=new THREE.DirectionalLight(0xffffff,2.2);sun.position.set(3,6,4);scene.add(sun);
    const loader=new GLTFLoader();loader.setMeshoptDecoder(MeshoptDecoder);
    const g=await loader.loadAsync(url);scene.add(g.scene);g.scene.updateMatrixWorld(true);g.scene.traverse(o=>{if(o.isMesh)o.frustumCulled=false;});
    const box=new THREE.Box3().setFromObject(g.scene,true),c=box.getCenter(new THREE.Vector3()),R=box.getSize(new THREE.Vector3()).length()/2;
    const cam=new THREE.PerspectiveCamera(35,w/h,R/100,R*100);cam.position.copy(c).add(new THREE.Vector3(R*1.6,R*.9,R*2.2));
    const ctl=new OrbitControls(cam,r.domElement);ctl.target.copy(c);ctl.update();
    let mixer=null;if(g.animations.length){mixer=new THREE.AnimationMixer(g.scene);const clip=g.animations.find(a=>/^(Walk|Swim|Flap|Slither|Glide)$/.test(a.name))||g.animations[0];mixer.clipAction(clip).play();}
    note.remove();stage.prepend(r.domElement);
    const clock=new THREE.Clock();let on=true;
    const loop=()=>{if(!on)return;requestAnimationFrame(loop);if(document.body.classList.contains('diving'))return;if(mixer)mixer.update(clock.getDelta());ctl.update();r.render(scene,cam);};loop();
    viewer={paint:painter(THREE,g.scene,s),dispose(){on=false;r.dispose();}};const vb=$('#v3d');if(vb)vb.remove();
  }catch(e){note.textContent=T('3D не загрузилось: ')+e.message+T('. Откройте страницу через веб-сервер (python3 -m http.server).');}
}

function renderGallery(){
  const groups=[['animal',T('Животные')],['plant',T('Растения')]];
  let h='';
  for(const [k,t] of groups){const fs=A.forms.filter(f=>f.kingdom===k&&f.png);if(!fs.length)continue;
    h+=`<h2>${t}: ${T.n(fs.length,'3D-модель')}</h2><div class="grid">${fs.map(f=>{const s=sp(f.representative);return `<div class="tile" data-s="${esc(f.representative)}" tabindex="0"><img src="${esc(base()+f.png)}" alt="" loading="lazy"><div>${esc(title(s))}</div><div class="note">${f.species.length>1?T.n(f.species.length,'вид'):''}</div></div>`}).join('')}</div>`;}
  $('#gallery').innerHTML=h;
}

function renderReasons(){
  const ex=A.exoplanet;let h=T('<h2>Почему на планете такая жизнь</h2>');
  if(!ex){$('#reasons').innerHTML=h+T('<p>Планета задана параметрами мира, без каталога.</p>');return;}
  h+=`<div class="list">${(ex.why||[]).map(w=>`<p><b>${esc(TOPIC[w.topic]||w.topic)}.</b> ${esc(why(w.because))} ${(w.links||[]).map((l,i)=>`<a class="src" href="${esc(l)}">[${i+1}]</a>`).join(' ')}</p>`).join('')}</div>`;
  if(A.history)h+=`<h2>${T('Эволюция')}</h2><p>${T('Модель истории:')} ${fmt(A.history.epochs,0)} ${T('эпох,')} ${fmt(A.history.lines,0)} ${T('линий,')} ${fmt(A.history.extinctions,0)} ${T('вымираний,')} ${fmt(A.history.takeovers,0)} ${T('захватов ниш; катастрофы:')} ${A.history.events.map(e=>({drought:T('засуха'),eruption:T('извержение'),glaciation:T('оледенение')}[e.type]||e.type)+T(' (эпоха ')+e.epoch+T(', вымерло ')+e.extinctions+')').join(', ')||T('нет')}.</p>`;
  h+=`<h2>${T('Источники')}</h2><ol class="refs">${[...(ex.references||[]).map(r=>typeof r==='string'?{cite:r}:r),...A.sources.filter(x=>!(ex.references||[]).some(r=>r.link&&r.link===x.link))].map(r=>`<li>${r.link?`<a href="${esc(r.link)}">${esc(r.cite||r.text||r.key)}</a>`:esc(r.cite||r.text||r.key)}</li>`).join('')}</ol><p class="note">${T('Объяснения «Почему на планете такая жизнь» даёт метод exoplanet, перевод сделан на этой странице. Названия работ оставлены на английском.')}</p>`;
  $('#reasons').innerHTML=h;
}

// Links: #<planet>/<species id>. Species ids are stable (id scheme 2, src/AtlasId.h); an id that is
// gone opens the closest species of the same kingdom and niche or layer, an old a17-style id its legacyId.
function find(id){
  if(!id)return null;const S=A.species;let x=S.find(s=>s.id===id)||S.find(s=>s.legacyId===id);if(x)return x;
  const parts=i=>i.length>2&&i[1]==='.'?[i[0],...i.slice(2).replace(/~\d+$/,'').split('.')]:null;const w=parts(id);if(!w)return null;
  let best=-1;for(const s of S){const h=parts(s.id);if(!h||h[0]!==w[0])continue;if(w[0]!=='m'&&h[1]!==w[1])continue;
    let sc=0;for(let i=2;i<w.length&&i<h.length;i++)sc+=h[i]===w[i]?100*(w.length-i):h[i].split('-').filter(t=>w[i].split('-').includes(t)).length;
    if(sc>best){best=sc;x=s;}}
  return x;
}

// One card melts into the next where the browser can do it.
const calm=matchMedia('(prefers-reduced-motion:reduce)').matches;
function swap(){const go=()=>{renderCard();onpick(sel);};if(document.startViewTransition&&!calm)document.startViewTransition(go);else go();}
root.addEventListener('click',e=>{
  const tw=e.target.closest('.tw');if(tw){const ul=tw.closest('li').querySelector(':scope>ul');const open=tw.getAttribute('aria-expanded')==='true';ul.style.display=open?'none':'';tw.setAttribute('aria-expanded',String(!open));tw.textContent=open?'▸':'▾';return;}
  const s=e.target.closest('[data-s]');if(s){sel=s.dataset.s;swap();if(s.classList.contains('tile'))$('#card').scrollIntoView({behavior:calm?'auto':'smooth'});}
});
root.addEventListener('keydown',e=>{if(e.key==='Enter'&&e.target.matches('.tile')){sel=e.target.dataset.s;swap();}});
function verdict(){                        // one sentence on what may live there
  const n=k=>A.species.filter(s=>s.kingdom===k).length,seen=observed(),head=seen?(STAGE_OBS[A.stage]||STAGE[A.stage]||A.stage):(STAGE[A.stage]||A.stage);
  return head[0].toUpperCase()+head.slice(1)+'. '+(A.stage!=='none'&&!seen?T('Зародилась ли там жизнь, неизвестно; ниже — какой она могла бы быть. '):'')+(A.stage==='animals'?`${T.n(n('animal'),'вид животных')}, ${T.n(n('plant'),'форма растений')}, ${T.n(A.forms.length,'3D-модель')}.`:A.stage==='plants'?`${T.n(n('plant'),'форма растений')}; ${(A.exoplanet&&A.exoplanet.future)?T('животные — позже, когда в воздухе накопится кислород.'):T('для животных не хватает кислорода.')}`:A.stage==='none'?T('Ниже — почему.'):'');
}
return {
  show(planet,atlas,want){
    P=planet;A=atlas;const first=find(want)||A.species.find(s=>s.kingdom==='animal'&&s.group==='grazer')||A.species.find(s=>s.kingdom==='animal')||A.species.find(s=>s.kingdom==='plant')||A.species[0];
    sel=first?first.id:null;renderOdds();renderTree();renderCard();renderGallery();renderReasons();return sel;},
  pick(id){const s=find(id);if(s&&s.id!==sel){sel=s.id;swap();}},
  clear(){if(viewer){viewer.dispose();viewer=null;}for(const q of ['#odds','#tree','#card','#gallery','#reasons'])$(q).innerHTML='';},
  get observed(){return observed();},verdict,get sel(){return sel;}
};
}
window.GenesisLife={mount};
})();
