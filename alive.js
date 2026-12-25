// Life in the atlas, four chapters of pictures: is there life, the chain of causes, the creatures one by one, their tree.
//   const alive=GenesisAlive(world,window.ATLAS[slug],{base:'atlas/<slug>/',onpick:id=>{},go:chapter=>{}});
//   alive.chance(el);  alive.chain(el);  alive.beasts(el,'species id or nothing');  alive.tree(el);  alive.pick(id);  alive.close();
// The words and numbers behind a picture open in a window of glass; they are the ones of atlas/life.js. Needs words.js and life.js
// before it. Bodies are drawn by the engine (docs/stage.md). A chapter never scrolls inside and fits a window of 1000x640.
(()=>{
'use strict';
const V=window.GENESIS_V||'',esc=s=>String(s??'').replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c])),clamp=(x,a,b)=>Math.max(a,Math.min(b,x));
let engine=null;
const stage=()=>window.GenesisStage?Promise.resolve(window.GenesisStage):engine||=new Promise((ok,no)=>{const e=document.createElement('script');e.src='stage/stage.js'+V;e.onload=()=>ok(window.GenesisStage);e.onerror=()=>{engine=null;e.remove();no(new Error('stage.js'));};document.head.append(e);});
const svg=(w,h,inner,cls='')=>`<svg viewBox="0 0 ${w} ${h}" class="${cls}" aria-hidden="true">${inner}</svg>`;
const range=(n,f)=>Array.from({length:n},(_,i)=>f(i)).join('');
const seeded=s=>()=>(s=(s*16807)%2147483647)/2147483647;

// ---- the four kinds of life
const KINDS={
  life:'<g fill="none" stroke="#8fe3c4" stroke-width="3" stroke-linecap="round"><rect x="38" y="26" width="58" height="32" rx="16" fill="#8fe3c433" transform="rotate(-14 67 42)"/><path d="M96 34c12-8 14 6 26-2M96 40c12-3 15 9 27 4M39 50c-9 5-12-3-22 3"/></g><g fill="#d6ffe9"><circle cx="56" cy="46" r="3.5"/><circle cx="68" cy="39" r="4.5"/><circle cx="80" cy="37" r="3"/></g>',
  photosynthesis:'<circle cx="116" cy="16" r="10" fill="#ffd98a"/><g stroke="#ffd98a" stroke-width="2.5" stroke-linecap="round"><path d="M104 24L92 33M100 14L86 15"/></g><path d="M66 78C66 62 66 52 70 44" stroke="#7fd394" stroke-width="3.5" fill="none" stroke-linecap="round"/><path d="M70 45C40 48 30 30 30 14C56 12 72 24 70 45Z" fill="#7fd394"/><path d="M69 58C82 58 94 50 97 38C82 36 70 44 69 58Z" fill="#5fb87a"/><g fill="none" stroke="#bfe7ff" stroke-width="2"><circle cx="104" cy="52" r="5"/><circle cx="115" cy="64" r="3.5"/></g>',
  animals:'<path fill="#f0c08c" d="M22 40C30 30 46 32 60 32C78 32 88 26 96 16C98 10 104 10 108 13L122 20C124 24 121 27 116 27L108 28C106 40 100 46 97 50L99 76H92L88 56C76 60 62 58 50 56L42 64L44 76H37L33 62C26 56 24 50 26 44L20 58Z"/><path d="M103 12L98 3M108 13L107 4" stroke="#f0c08c" stroke-width="2.5" stroke-linecap="round"/><circle cx="110" cy="19" r="1.8" fill="#1b1207"/>',
  hidden:'<path d="M8 22L30 14L52 20L78 11L104 20L132 15V38C104 44 40 34 8 42Z" fill="#dcefff"/><path d="M8 42C40 34 104 44 132 38V82H8Z" fill="#1f5b8f"/><path d="M52 20L58 30L50 39M96 18L92 29L99 38" stroke="#8fb9da" stroke-width="2" fill="none"/><g fill="#a8f0d3"><rect x="40" y="56" width="16" height="7" rx="3.5"/><rect x="72" y="64" width="16" height="7" rx="3.5" transform="rotate(-18 80 67)"/><rect x="98" y="52" width="14" height="6" rx="3" transform="rotate(14 105 55)"/></g>'};

window.GenesisAlive=function(w,A,{base,onpick=()=>{},go=()=>{}}){
  const W=window.GENESIS_WORDS,{fmt,mass,len,NICHE,ONE,PLACE,BIOME,TOPIC,why,cap}=W,ex=A.exoplanet||{},E=A.environment,value=k=>ex.derived&&ex.derived[k]?ex.derived[k].value:null;
  const seen=A.claim==='observed'||(ex.verdict||{}).claim==='observed',form=s=>s&&s.mesh?A.forms.find(f=>f.id===s.mesh):null,picture=s=>{const f=form(s);return f&&f.png?base+f.png+V:null;};
  const name=s=>cap(s.kingdom==='animal'?NICHE[s.group]||s.group:s.kingdom==='plant'?ONE[s.group]||s.group:T('Микробы')),biome=s=>A.biomes.find(b=>b.id===(s.biomes||[])[0]);
  const place=s=>{const b=biome(s);return b?BIOME[b.kind]||b.kind:s.group==='subsurface'?T('под поверхностью'):s.kingdom==='microbe'?T('на поверхности'):String(PLACE(s.place||'')).replace(/ \(.*/,'');};
  const cleaning=[];let life=null,box=null;

  // ---- the window with the words
  function sheet(){
    if(box)return box;box=document.createElement('dialog');box.className='alive-more glass window';box.innerHTML=`<div class="scrolls"><div class="say"></div><div class="full"></div></div><button type="button" class="shut glass-round" aria-label="${esc(T('Закрыть'))}">×</button>`;document.body.append(box);
    box.addEventListener('click',e=>{if(e.target===box||e.target.closest('.shut'))box.close();});box.addEventListener('close',()=>{if(life){life.clear();life=null;box.querySelector('.full').textContent='';}});
    for(const n of ['keydown','wheel'])box.addEventListener(n,e=>e.stopPropagation());cleaning.push(()=>{if(box.open)box.close();box.remove();box=null;});return box;
  }
  function tell(html){const b=sheet();b.querySelector('.say').innerHTML=html;b.querySelector('.full').hidden=true;b.showModal();b.querySelector('.scrolls').scrollTop=0;}
  function full(part,id){                    // a part of atlas/life.js: card, reasons, gallery
    const b=sheet();b.querySelector('.say').innerHTML='';const f=b.querySelector('.full');f.hidden=false;f.dataset.part=part;b.showModal();
    life=window.GenesisLife.mount(f,{base:'atlas/',onpick:x=>onpick(x)});life.show({slug:base.split('/')[1]},A,id);b.querySelector('.scrolls').scrollTop=0;
  }
  const more=(part,text=T('Подробнее'))=>`<button type="button" class="tell" data-part="${part}">${esc(text)}</button>`;
  const model=()=>`<span class="reckon">${esc(T('расчёт, не наблюдение'))}</span>`;
  const listen=(el,id=()=>null)=>el.addEventListener('click',e=>{const b=e.target.closest('[data-part]');if(b)full(b.dataset.part,id());});

  // ---- is there life: a sign for each kind, and how wide the unknown is
  function chance(el){
    const o=ex.odds||{},by=Object.fromEntries((o.levels||[]).map(l=>[l.level,l])),pc=x=>x>=.995?'>99':x>=.01?String(Math.round(100*x)):'<1';
    const NAMES={life:T('Жизнь'),photosynthesis:T('Фотосинтез'),animals:T('Крупные животные'),hidden:T('Подо льдом и в породе')};
    let guess=false;const tile=k=>{
      const l=k==='hidden'?o.hidden:by[k];if(!l&&!seen)return '';
      // Microbes kilometres deep in the rock of the Earth are observed too: Magnabosco et al. 2018, doi:10.1038/s41561-018-0221-6.
      const c=seen?1:l.conditions||0,sign=seen?'yes':!c?'no':c<.25?'rare':'may',word={yes:T('Есть'),no:T('Нет условий'),rare:T('Вряд ли'),may:T('Возможно')}[sign],g=c&&l?l.given:null;
      // Never one number for life: the share of the planet's possible versions that suit it, and apart from it the chance if they do (src/ExoplanetOdds.h).
      const bar=(t,n,a,b,cls='')=>`<div><span>${esc(t)}</span><span>${esc(n)}</span><i class="unsure">${b?`<b class="${cls}" style="left:${(100*a).toFixed(1)}%;right:${(100-100*b).toFixed(1)}%"></b>`:''}</i></div>`,low=k==='hidden'?c:l&&l.conditionsLow!=null?l.conditionsLow:c,sh=x=>String(Math.round(100*x));
      // The Earth: life is seen, and beside it what the model would say of a twin of the Earth nobody has looked at.
      const fork=(t,g)=>g?bar(t,(pc(g.low)===pc(g.high)?pc(g.high):pc(g.low)+' \u2026 '+pc(g.high))+' %',g.low,g.high,'soft'):'',born=T('если жизнь зародилась:').replace(/\s*[:：]\s*$/,'');if(g)guess=true;
      const band=`${seen?`<p>${esc(T('наблюдаем'))}</p>`:''}<div class="odd">${seen?'':bar(T('условия'),(sh(low)===sh(c)?sh(c):sh(low)+'\u2013'+sh(c))+' %',low<c-.005?low:0,c)}${g?fork(seen?T('у двойника Земли'):T('шанс при них'),g)+fork(born,l.givenLife):seen||!c?'':`<p>${esc(T('шанс не оцениваем: на Земле такого зарождения не видно'))}</p>`}</div>`;
      return `<li class="${sign}"><h4>${esc(NAMES[k])}</h4>${svg(140,86,KINDS[k])}<strong>${esc(word)}</strong>${band}</li>`;};
    el.innerHTML=`<h3>${esc(T('Есть ли здесь жизнь'))}</h3><ul class="chances">${['life','photosynthesis','animals','hidden'].map(tile).join('')}</ul><div class="alive-foot">${seen?'':model()}</div>`;
    const say=[guess&&T('Как часто зарождается жизнь, неизвестно: пример один, Земля. Поэтому нижний край вилки задан допущением, а не данными.'),!seen&&o.samples>1&&T('Условия: доля из {n} вариантов планеты в пределах ошибок измерений.',{n:o.samples})].filter(Boolean).join(' ');if(say)el.lastChild.insertAdjacentHTML('beforeend',`<p class="guess">${esc(say)}</p>`);
  }

  // ---- why it is so: a chain, a link is a drawing and a number
  function links(){
    const has=k=>value(k)!=null,S=value('fluxEarth'),P=(value('pressurePa')??E.pressurePa)/101325,g=value('gravityG')??E.gravityMilliG/1e3,K=value('starTemperatureK')||5772,wet=(ex.verdict||{}).liquidWater,sea=wet?(value('oceanPermille')??E.oceanPermille)/1e3:0,C=value('surfaceK')!=null?value('surfaceK')-273.15:E.temperatureC,
      still=value('locked'),h=value('dayHours')||E.dayHours,O=(value('oxygenPermille')??E.oxygenPermille)/1e3,kept=has('shorelinePermille')?1/(1+Math.pow(1e3/value('shorelinePermille'),4)):1,rgb=window.GenesisStar?`rgb(${window.GenesisStar.colour(K).map(x=>Math.round(x*255))})`:'#ffd98a',r=seeded(7),near=x=>x>.85&&x<1.18;
    const hot=C>60,level=clamp((C+100)/250,.06,1),out=[
      {id:'star',n:fmt(Math.round((K-273)/100)*100,0)+' °C',say:K<3900?T('красный карлик'):K<5300?T('оранжевая звезда'):K<6100?T('звезда, как Солнце'):T('горячее Солнца'),art:`<circle cx="60" cy="42" r="38" fill="${rgb}" opacity=".16"/><circle cx="60" cy="42" r="30" fill="${rgb}" opacity=".25"/><circle cx="60" cy="42" r="22" fill="${rgb}"/>`},
      has('fluxEarth')&&{id:'zone',n:'×'+fmt(S,S<10?2:0),bad:!wet&&(S>value('recentVenusFluxEarth')||S<value('earlyMarsFluxEarth')),say:near(S)?T('света, как на Земле'):S>1?T('света больше земного'):T('света меньше земного'),art:`<g stroke="${rgb}" stroke-linecap="round">${range(5,i=>`<path d="M${8+i*3} ${14+i*14}L${62-Math.abs(i-2)*3} ${24+i*9}" stroke-width="${clamp(4*Math.sqrt(S),1.2,8).toFixed(1)}"/>`)}</g><circle cx="88" cy="42" r="23" fill="#33507c"/><path d="M88 19a23 23 0 0 0 0 46a30 30 0 0 1 0-46" fill="${rgb}" opacity=".85"/>`},
      {id:'body',n:fmt(g,2)+' g',say:near(g)?T('тяжесть, как на Земле'):T('70 кг весят как {n} кг',{n:fmt(70*g,0)}),art:`<path d="M6 76H114" stroke="#ffffff70" stroke-width="3"/><circle cx="34" cy="${76-12}" r="12" fill="#a9b9e8"/><path d="M34 46V${46-clamp(26/g,6,34)}" stroke="#ffffff50" stroke-width="2" stroke-dasharray="3 4"/><g stroke="#ffb26b" stroke-width="${clamp(4*Math.sqrt(g),2,9).toFixed(1)}" stroke-linecap="round" stroke-linejoin="round" fill="none"><path d="M82 ${66-clamp(30*g,12,54)}V66M72 55L82 66L92 55"/></g>`},
      {id:'air',n:fmt(P,P<.1?3:P<10?2:0)+T(' атм'),bad:!wet&&kept<.1,say:P<.1?T('атмосферы почти нет'):near(P)?T('атмосфера, как на Земле'):P<1?T('атмосфера тоньше земной'):T('атмосфера гуще земной'),art:`<path d="M6 80H114" stroke="#ffffff70" stroke-width="3"/><g fill="#9cc9ff">${range(clamp(Math.round(26*Math.pow(P,.42)),2,90),()=>{const y=Math.pow(r(),1.7);return `<circle cx="${(8+r()*104).toFixed(1)}" cy="${(75-y*68).toFixed(1)}" r="2.6" opacity="${(1-y*.6).toFixed(2)}"/>`;})}</g>`},
      {id:'water',n:fmt(100*sea,0)+' %',bad:!wet,say:wet?T('поверхности под водой'):T('жидкой воды нет'),art:`<clipPath id="alive-sea"><circle cx="60" cy="42" r="36"/></clipPath><circle cx="60" cy="42" r="36" fill="#8d7458"/>${sea>.005?`<g clip-path="url(#alive-sea)"><path d="M20 ${(78-72*sea).toFixed(1)}q10-5 20 0t20 0t20 0t20 0V90H20Z" fill="#3f8fe0"/></g>`:'<path d="M36 34l10 8l-4 12M62 22l4 14l-8 10l8 14M82 38l-8 12" stroke="#5d4a35" stroke-width="2.5" fill="none"/>'}<circle cx="60" cy="42" r="36" fill="none" stroke="#ffffff50" stroke-width="1.5"/>`},
      {id:'climate',n:fmt(C,0)+' °C',say:T('в среднем на поверхности'),art:`<rect x="50" y="4" width="20" height="62" rx="10" fill="#ffffff18" stroke="#ffffff80" stroke-width="2"/><circle cx="60" cy="68" r="14" fill="${hot?'#ff7a4f':C<0?'#7fb8ff':'#ffb35c'}"/><rect x="55" y="${(58-46*level).toFixed(1)}" width="10" height="${(14+46*level).toFixed(1)}" rx="5" fill="${hot?'#ff7a4f':C<0?'#7fb8ff':'#ffb35c'}"/><path d="M74 ${(58-46*.4).toFixed(1)}H84" stroke="#fff" stroke-width="2"/><text x="88" y="${(62-46*.4).toFixed(1)}" fill="#fff" font-size="12">0°</text>`},
      {id:'spin',n:still?T('вечный день'):h>99?fmt(h/24,0)+T(' сут'):fmt(h,0)+T(' ч'),say:still?T('на одной стороне'):T('длятся сутки'),art:`<circle cx="60" cy="44" r="27" fill="#10192e"/><path d="M60 17a27 27 0 0 0 0 54Z" fill="#ffd98a"/>${still?`<circle cx="10" cy="44" r="7" fill="${rgb}"/><path d="M20 44H28" stroke="${rgb}" stroke-width="3" stroke-linecap="round"/>`:'<path d="M22 24A44 30 0 0 1 98 24M98 24L96 12M98 24L86 23" fill="none" stroke="#fff" stroke-width="3" stroke-linecap="round" stroke-linejoin="round"/>'}`},
      {id:'oxygen',n:fmt(100*O,O<.001?0:O<.1?1:0)+' %',bad:wet&&(O*P*101325<2100||A.stage==='plants'||A.stage==='microbial'),say:O*P*101325<2100||A.stage!=='animals'?T('кислорода животным мало'):T('кислорода животным хватит'),art:`<g>${range(50,i=>`<circle cx="${15+i%10*10}" cy="${22+Math.floor(i/10)*11}" r="3.8" fill="${(49-i)<Math.round(50*O)?'#7ff0e0':'#ffffff26'}"/>`)}</g>`},
      {id:'life',n:seen?T('Есть'):{animals:T('до животных'),plants:T('до растений'),microbial:T('до микробов'),subsurface:T('в глубине'),none:T('нет')}[A.stage]||A.stage,say:seen?T('жизнь наблюдаем'):A.stage==='none'?T('условий для жизни нет'):A.stage==='subsurface'?T('только микробы подо льдом'):T('условия для жизни'),art:`<g transform="translate(-2 0) scale(.9)">${KINDS[{animals:'animals',plants:'photosynthesis',microbial:'life',subsurface:'hidden',none:'life'}[A.stage]||'life']}</g>`,off:A.stage==='none'}].filter(Boolean);
    const at=out.findIndex(l=>l.bad);out.forEach((l,i)=>{l.cut=i===at;l.after=at>=0&&i>at;});return out;
  }
  const HEAD={star:'Звезда',zone:'Свет',body:'Тяжесть',air:'Атмосфера',water:'Вода',climate:'Тепло',spin:'Сутки',oxygen:'Кислород',life:'Жизнь'};
  function chain(el){
    const all=links();el.innerHTML=`<h3>${esc(T('Почему здесь так'))}</h3><ol class="links">${all.map(l=>`<li class="${l.cut?'cut ':''}${l.after?'after ':''}${l.off?'off':''}"><button type="button" data-link="${l.id}"><h4>${esc(T(HEAD[l.id]))}</h4>${svg(120,86,l.art)}<strong>${esc(l.n)}</strong><span>${esc(l.say)}</span>${l.cut?`<em>${esc(T('здесь обрыв'))}</em>`:''}</button></li>`).join('')}</ol><div class="alive-foot">${seen?'':model()}${ex.why?more('reasons',T('Все причины и источники')):''}</div>`;listen(el);
    el.addEventListener('click',e=>{const b=e.target.closest('[data-link]'),q=b&&(ex.why||[]).find(x=>x.topic===b.dataset.link);if(!q)return;const l=all.find(x=>x.id===q.topic);
      tell(`${svg(120,86,l.art)}<h3>${esc(TOPIC[q.topic]||q.topic)}</h3><p>${esc(why(q.because))} ${(q.links||[]).map((u,i)=>`<a href="${esc(u)}" target="_blank" rel="noopener">[${i+1}]</a>`).join(' ')}</p>`);});
  }

  // ---- the creatures: one body stands for all species that share it
  const cast=(()=>{
    const same={},out=[];for(const s of A.species){const k=s.kingdom==='animal'?[s.group,s.cover,s.form==='burrowing'?'legged':s.form,s.legPairs,s.wingPairs].join():s.kingdom==='plant'?s.id:s.kingdom+s.group,c=same[k];if(!c)out.push(same[k]={all:[s]});else c.all.push(s);}
    const rank={grazer:0,predator:1,flyer:2,swimmer:3,crawler:4};
    for(const c of out){c.s=c.all.find(s=>(form(s)||{}).glb&&/coats/.test(form(s).glb))||c.all.find(s=>picture(s))||c.all[0];c.key=c.s.kingdom==='animal'?rank[c.s.group]??5:c.s.kingdom==='plant'?10:20;}
    const kept=out.filter(c=>c.s.kingdom==='microbe'||picture(c.s)),shown=[];const lines={};for(const c of kept.sort((a,b)=>b.all.length-a.all.length)){const k=c.key;(lines[k]=lines[k]||[]).push(c);}
    for(let i=0;Object.values(lines).some(l=>l[i]);i++)for(const k of Object.keys(lines).map(Number).sort((a,b)=>a-b))if(lines[k][i])shown.push(lines[k][i]);return shown;
  })();
  // Where it lives: a painted ground, air or water of its biome, with the plants of the same biome in it.
  const LAND={ice:['#b9d3e8','#eaf4fb','#dbe9f2','#b7cddd'],tundra:['#9fb8cb','#dbe3e4','#8f9474','#5f6a4c'],desert:['#8fb4d6','#f1dfc0','#d9b27c','#a97b48'],barren:['#94aabf','#dcd3c8','#9b8a78','#6b5d50'],savanna:['#86b2da','#f3e2b9','#c7a95d','#8c7437'],grassland:['#86b4de','#e6ebcd','#94a656','#5d7434'],shrubland:['#8ab1d4','#ecdfc2','#a99a5b','#6e6a3a'],woodland:['#84b0d8','#dfe6cf','#7f944f','#4c6432'],default:['#7fa9cf','#d3dfcf','#5f7f45','#33502b']};
  function backdrop(cv,s){
    const g=cv.getContext('2d'),w=cv.width=Math.max(2,cv.clientWidth),h=cv.height=Math.max(2,cv.clientHeight),b=biome(s),kind=b?b.kind:s.group==='subsurface'?'deep':'open-ocean',sea=b?b.marine:true,r=seeded((s.id.length*131+w)|1),red=clamp((E.redPermille-500)/400,0,1),fill=(st,x=0)=>{const q=g.createLinearGradient(0,x,0,h);st.forEach((c,i)=>q.addColorStop(i/(st.length-1),c));return q;};
    const flora=A.species.filter(p=>p.kingdom==='plant'&&p!==s&&picture(p)&&(p.biomes||[]).some(i=>(A.biomes.find(x=>x.id===i)||{}).kind===kind));let line=h*.56;
    if(kind==='deep'){g.fillStyle=fill(['#0c1a2b','#071019']);g.fillRect(0,0,w,h);}
    else if(sea){g.fillStyle=fill(['#4fa6cf','#1d6795','#0b3358','#061d36']);g.fillRect(0,0,w,h);g.globalAlpha=.1;g.fillStyle='#e9fbff';for(let i=0;i<9;i++){const x=w*(r()*1.2-.1),d=w*(.02+r()*.05);g.beginPath();g.moveTo(x,0);g.lineTo(x+d,0);g.lineTo(x+d*2.4-w*.12,h);g.lineTo(x-w*.16,h);g.fill();}g.globalAlpha=1;
      if(kind!=='open-ocean'){g.fillStyle=kind==='reef'?'#2f6a74':'#29516a';g.beginPath();g.moveTo(0,h);for(let x=0;x<=w;x+=w/24)g.lineTo(x,h*(.84+.04*Math.sin(x/w*9)+.02*r()));g.lineTo(w,h);g.fill();}line=h*.86;}
    else{const [a,c,d,e]=LAND[kind]||LAND.default;g.fillStyle=fill([a,c,c]);g.fillRect(0,0,w,h);
      for(let k=0;k<2;k++){g.fillStyle=d;g.globalAlpha=.35+.3*k;g.beginPath();g.moveTo(0,h);for(let x=0;x<=w+1;x+=w/60)g.lineTo(x,line-h*(.1-.06*k)*(.5+.5*Math.sin(x/w*(7+5*k)+k*2+s.id.length))-3);g.lineTo(w,h);g.fill();}
      g.globalAlpha=1;g.fillStyle=fill([d,d,e,e],line-h*.1);g.fillRect(0,line,w,h);for(let i=0;i<w/2;i++){const y=line+Math.pow(r(),1.6)*(h-line),k=(y-line)/(h-line);g.fillStyle=r()<.5?'#0000000d':'#ffffff12';g.beginPath();g.ellipse(r()*w,y,3+26*k,1+5*k,0,0,7);g.fill();}}
    if(!sea&&kind!=='deep'){const q=g.createRadialGradient(0,0,0,0,0,1);q.addColorStop(0,'#0008');q.addColorStop(1,'#0000');g.save();g.translate(w/2,h*.79);g.scale(Math.min(w*.2,h*.42),h*.075);g.fillStyle=q;g.fillRect(-1,-1,2,2);g.restore();}
    if(red&&!sea){g.fillStyle=`rgba(255,120,50,${.35*red})`;g.fillRect(0,0,w,h);}
    if(kind!=='deep'&&flora.length)Promise.all(flora.slice(0,6).map(p=>new Promise(ok=>{const i=new Image();i.onload=()=>ok([i,p]);i.onerror=()=>ok(null);i.src=picture(p);}))).then(all=>{all=all.filter(Boolean);if(!all.length)return;
      const spots=Array.from({length:Math.round(w/(sea?90:34))},()=>[Math.pow(r(),1.4),r(),r()]).sort((a,b)=>a[0]-b[0]);
      for(const [z,x,q] of spots){const [i,p]=all[Math.floor(q*all.length)],tall=clamp(Math.log10((p.heightMm||500)/60)/2.4,.12,1)*h*(.16+.5*z)*(sea?1.1:1.25),y=sea?h*(.86+.12*z):line+(h-line)*z*.6,X=x*w;if(!sea&&Math.abs(X-w/2)<w*.17*(z+.2)&&z>.25)continue;g.globalAlpha=.45+.5*z;g.filter=`brightness(${(.95-.3*z).toFixed(2)}) blur(${z>.75?1.5:0}px)`;g.drawImage(i,X-tall*.7,y-tall*.95,tall*1.4,tall*1.05);}
      g.filter='none';g.globalAlpha=1;});
  }
  const MAN='<path d="M0-1.75a.12.12 0 0 1 .01.24A.12.12 0 0 1 0-1.75M-.2-1.46H.2L.25-.85H.17L.13-1.2L.12 0H.02L0-.75L-.02 0H-.12L-.13-1.2L-.17-.85H-.25Z" fill="#fff"/>';
  const bounds={};                           // the body inside its picture
  const inside=async u=>bounds[u]||=(async()=>{const i=new Image();i.src=u;await i.decode();const c=document.createElement('canvas'),k=160/i.naturalWidth;c.width=160;c.height=Math.round(i.naturalHeight*k);const g=c.getContext('2d',{willReadFrequently:true});g.drawImage(i,0,0,c.width,c.height);const d=g.getImageData(0,0,c.width,c.height).data;let a=c.width,b=c.height,x=0,y=0;for(let j=0;j<c.height;j++)for(let q=0;q<c.width;q++)if(d[(j*c.width+q)*4+3]>150){a=Math.min(a,q);x=Math.max(x,q);b=Math.min(b,j);y=Math.max(y,j);}return {x:a/k,y:b/k,w:(x-a+1)/k,h:(y-b+1)/k,W:i.naturalWidth,H:i.naturalHeight};})();
  const crop=async root=>{for(const i of root.querySelectorAll('img[data-cut]')){const u=i.dataset.cut,t=await inside(u).catch(()=>null);if(!t||!i.isConnected)continue;const c=document.createElement('canvas'),k=Math.min(1,220/t.w);c.width=Math.ceil(t.w*k);c.height=Math.ceil(t.h*k);const all=new Image();all.src=u;await all.decode();c.getContext('2d').drawImage(all,t.x,t.y,t.w,t.h,0,0,c.width,c.height);c.setAttribute('aria-hidden','true');c.className=i.className;i.replaceWith(c);}};
  let show=null;
  function beasts(el,first){
    let i=0,turn=0,view=null,shown=null;const free=()=>{if(view){view.dispose();view=null;}};cleaning.push(()=>{turn++;free();});
    el.innerHTML=`<h3>${esc(seen?T('Кого вывела бы модель'):T('Кто мог бы здесь жить'))}</h3><div class="habitat${cast.length>1?'':' lone'}"><canvas class="land" aria-hidden="true"></canvas><div class="body"></div><div class="who" aria-live="polite"></div><svg class="beside" role="img"></svg><button type="button" class="turn back" aria-label="${esc(T('Предыдущее существо'))}">‹</button><button type="button" class="turn on" aria-label="${esc(T('Следующее существо'))}">›</button></div>
      <div class="faces" role="group">${cast.map((c,n)=>`<button type="button" data-face="${n}" aria-label="${esc(name(c.s)+', '+place(c.s))}">${picture(c.s)?`<img src="${esc(picture(c.s))}" data-cut="${esc(picture(c.s))}" class="${c.s.kingdom}" alt="">`:svg(140,86,KINDS.life)}</button>`).join('')}</div><div class="alive-foot">${seen?`<span class="reckon">${esc(T('расчёт, на Земле таких нет'))}</span>`:model()}${more('card')}</div>`;
    const q=s=>el.querySelector(s),land=q('.land'),body=q('.body');listen(el,()=>shown.id);
    body.addEventListener('wheel',e=>{if(e.ctrlKey)return;e.preventDefault();e.stopPropagation();body.parentNode.dispatchEvent(new WheelEvent('wheel',e));},{capture:true,passive:false});       // the wheel turns chapters, not the size of the beast
    async function beside(s){                // its size beside a man, a small one beside a coin of 23 mm
      const b=q('.beside'),u=picture(s),size=(s.kingdom==='plant'?s.heightMm:s.lengthMm)/1e3;b.innerHTML='';b.style.visibility=u&&size?'':'hidden';if(!u||!size)return;const t=await inside(u).catch(()=>null);if(!t||shown!==s)return;
      const wide=s.kingdom==='plant'?size*t.w/t.h:size,high=s.kingdom==='plant'?size:size*t.h/t.w,small=Math.max(wide,high)<.25,man=small?.023:1.75,own=small?.03:.7,W0=own+wide,H0=Math.max(man,high),k=Math.min(148/W0,84/H0),x=(156-W0*k)/2,m=wide*k/t.w;
      b.setAttribute('viewBox','0 0 156 96');b.setAttribute('aria-label',small?T('рядом с монетой'):T('рядом с человеком'));
      b.innerHTML=(small?`<circle cx="${x+own*k*.42}" cy="${90-.0115*k}" r="${.0115*k}" fill="#e6c36a" stroke="#fff" stroke-width="1"/>`:`<g transform="translate(${x+own*k*.4} 90) scale(${k})">${MAN}</g>`)+`<svg x="${x+own*k}" y="${90-high*k}" width="${wide*k}" height="${high*k}" viewBox="${t.x} ${t.y} ${t.w} ${t.h}"><image href="${esc(u)}" width="${t.W}" height="${t.H}"/></svg><path d="M2 91H154" stroke="#ffffff90"/>`;
    }
    show=async(n,told=true)=>{
      i=(n+cast.length)%cast.length;const me=++turn,{s,all}=cast[i],f=form(s);shown=s;free();if(told)onpick(s.id);
      for(const b of el.querySelectorAll('[data-face]')){const on=+b.dataset.face===i;b.toggleAttribute('aria-current',on);if(on){const p=b.parentNode;p.scrollTo({left:b.offsetLeft-p.clientWidth/2+b.offsetWidth/2,behavior:'smooth'});}}
      const facts=s.kingdom==='animal'?[mass(s.massMg),len(s.lengthMm)]:s.kingdom==='plant'?[len(s.heightMm)]:[];
      q('.who').innerHTML=`<h4>${esc(name(s))}</h4><p>${esc([...facts,place(s)].join(' · '))}</p>${all.length>1?`<p class="kin">${esc(T('ещё {n} похожих',{n:all.length-1}))}</p>`:''}`;
      backdrop(land,s);beside(s);const u=picture(s);body.innerHTML=u?`<img src="${esc(u)}" alt="${esc(name(s))}">`:'';
      try{const G=await stage();if(me!==turn)return;const v=s.kingdom==='microbe'?await G.microbes(body,{look:s.look||(s.group==='surface'?'':'colourless'),close:s.group!=='surface'}):f&&f.glb?await G.body(body,{url:base+f.glb+V}):null;
        if(!v)return;if(me!==turn)return v.dispose();view=v;v.canvas.style.touchAction='pan-y';const im=body.querySelector('img');if(im)im.remove();}catch(e){console.warn(e);}
    };
    el.addEventListener('click',e=>{const b=e.target.closest('.turn,[data-face]');if(b)show(b.dataset.face?+b.dataset.face:i+(b.classList.contains('on')?1:-1));});
    const key=e=>{const d={ArrowRight:1,ArrowLeft:-1}[e.key];if(d&&el.closest('.on')&&!e.target.closest?.('input,select,dialog,.film,.dock')&&!document.querySelector('dialog[open]')){e.preventDefault();show(i+d);}};addEventListener('keydown',key);cleaning.push(()=>removeEventListener('keydown',key));
    crop(q('.faces'));let wide=0;const fit=new ResizeObserver(()=>{if(shown&&Math.abs(land.clientWidth-wide)>2){wide=land.clientWidth;backdrop(land,shown);}});fit.observe(land);cleaning.push(()=>fit.disconnect());
    wide=land.clientWidth;show(Math.max(0,find(first)),false);
  }
  const find=id=>id?cast.findIndex(c=>c.all.some(s=>s.id===id||s.legacyId===id)):-1;

  // ---- the tree: from the common ancestor below to the bodies of today above; on a phone it grows to the right
  function tree(el){
    el.innerHTML=`<h3>${esc(T('Дерево жизни'))}</h3><div class="grown"></div><div class="alive-foot"><span class="dead">${esc(T('вымершая ветвь'))}</span>${seen?`<span class="reckon">${esc(T('расчёт, на Земле таких нет'))}</span>`:model()}</div>`;
    const box=el.querySelector('.grown'),node=Object.fromEntries(A.tree.map(n=>[n.id,n])),COLOUR={microbe:'#7fd8d0',plant:'#86d58f',animal:'#f3c48d'};
    function draw(){
      const across=(window.GENESIS_TALL||(window.GENESIS_TALL=matchMedia('(max-width:820px),(max-width:1100px) and (orientation:portrait)'))).matches,wide=box.clientWidth,high=box.clientHeight;if(!wide)return;const most=across?14:Math.max(5,Math.floor(wide/86)),tips=cast.slice(0,most),root={id:'life',kids:[],t:0},made={life:root};
      const born=n=>n.line==null?null:n.born,put=n=>{if(!n)return root;if(made[n.id])return made[n.id];const up=put(node[n.parent]),b=born(n),m=made[n.id]={id:n.id,n,kids:[],t:Math.max(up.t,b==null?up.t+.17:0),b};up.kids.push(m);return m;};
      for(const c of tips){const own=A.tree.filter(n=>n.species&&c.all.some(s=>s.id===n.species)).sort((a,b)=>(a.born??0)-(b.born??0))[0];if(own){const m=put(own);m.tip=c;}}
      const gone=A.tree.filter(n=>n.kind==='extinct').sort((a,b)=>(b.heldEpochs||0)-(a.heldEpochs||0)).slice(0,across?3:6);for(const n of gone){let p=node[n.parent];while(p&&!made[p.id])p=node[p.parent];const up=p?made[p.id]:root;up.kids.push({id:n.id,n,kids:[],dead:true,t:up.t});}
      const thin=m=>{m.kids=m.kids.map(thin);return m.kids.length===1&&!m.tip&&m!==root?m.kids[0]:m;};thin(root);
      // height is the order of the splits, not their dates
      const all=[];(function walk(m){for(const k of m.kids){if(k.kids.length&&k.b!=null)all.push(k);walk(k);}})(root);all.sort((a,b)=>a.b-b.b).forEach((m,i)=>{m.t=.14+.5*i/Math.max(1,all.length-1);});(function walk(m){for(const k of m.kids){if(k.b==null||k.dead)k.t=Math.max(k.t,m.t+(k.dead?0:.12));walk(k);}})(root);
      // a species that itself gave rise to others stands beside them, at the same split
      const open=m=>{m.kids.forEach(open);if(m.tip&&m.kids.length){m.kids.unshift({id:m.id+'.tip',tip:m.tip,kids:[],t:m.t});m.tip=null;}};open(root);
      const kind=m=>m.tip?m.tip.s.kingdom:m.dead?'dead':[...new Set(m.kids.map(kind).filter(k=>k!=='dead'))].join();
      const order=m=>m.id==='microbes'||m.tip&&m.tip.s.kingdom==='microbe'?1:m.id==='plants'||m.tip&&m.tip.s.kingdom==='plant'||m.kids.length&&kind(m)==='plant'?2:0;
      let slots=0;const place=m=>{if(!m.kids.length){const s=m.dead?.45:1;m.x=slots+s/2;slots+=s;return;}m.kids.forEach(place);const own=[];(function walk(k){if(!k.kids.length)own.push(k.x);k.kids.forEach(walk);})(m);m.x=own.reduce((a,x)=>a+x,0)/own.length;};root.kids.sort((a,b)=>order(a)-order(b));place(root);
      const H=across?Math.max(420,slots*58):high,reach=across?wide-172:H-112,end=m=>m.tip?1:m.dead?Math.min(.86,m.t+.17):m.t,
        at=(m,t=end(m))=>across?[16+t*reach,m.x/slots*H]:[m.x/slots*wide,H-12-t*(reach-12)];
      const line=(a,b,ta)=>{const [x,y]=at(a,ta),[X,Y]=at(b),d=.55;return across?`M${x.toFixed(1)} ${y.toFixed(1)}C${(x+(X-x)*d).toFixed(1)} ${y.toFixed(1)} ${(x+(X-x)*.3).toFixed(1)} ${Y.toFixed(1)} ${X.toFixed(1)} ${Y.toFixed(1)}`:`M${x.toFixed(1)} ${y.toFixed(1)}C${x.toFixed(1)} ${(y+(Y-y)*d).toFixed(1)} ${X.toFixed(1)} ${(y+(Y-y)*.3).toFixed(1)} ${X.toFixed(1)} ${Y.toFixed(1)}`;};
      const count=m=>m.tip?1:m.kids.reduce((a,k)=>a+count(k),0);let paths='',marks='';(function walk(m){for(const k of m.kids){const c=COLOUR[kind(k)]||'#dfe6f7';paths+=`<path d="${line(m,k)}" stroke="${k.dead?'#8c96b4':c}" stroke-width="${k.dead?2:(1.8+1.7*Math.sqrt(count(k))).toFixed(1)}"${k.dead?' stroke-dasharray="4 5"':''}/>`;if(k.dead){const [x,y]=at(k);marks+=`<path d="M${x-5} ${y-5}l10 10m0-10l-10 10" stroke="#aeb7d0" stroke-width="2.4"/>`;}walk(k);}})(root);
      const leaves=[];(function walk(m){if(m.tip)leaves.push(m);m.kids.forEach(walk);})(root);const [rx,ry]=at(root);box.style.height=across?H+'px':'';
      box.innerHTML=`<svg width="${wide}" height="${H}" aria-hidden="true"><g fill="none" stroke-linecap="round">${paths}${marks}</g><circle cx="${rx}" cy="${ry}" r="7" fill="#fff"/></svg><span class="origin" style="left:${rx}px;top:${ry}px">${esc(T('общий предок'))}</span>${leaves.map(m=>{const [x,y]=at(m),s=m.tip.s;return `<button type="button" class="tip" data-tip="${cast.indexOf(m.tip)}" style="left:${x.toFixed(1)}px;top:${y.toFixed(1)}px;${across?'':`width:${(wide/slots-4).toFixed(0)}px`}">${picture(s)?`<img src="${esc(picture(s))}" data-cut="${esc(picture(s))}" class="${s.kingdom}" alt="">`:svg(140,86,KINDS.life)}<span>${esc(name(s))}${m.tip.all.length>1?` <i>×${m.tip.all.length}</i>`:''}</span></button>`;}).join('')}`;crop(box);
    }
    let was='';const fit=new ResizeObserver(()=>{const k=box.clientWidth+'x'+((window.GENESIS_TALL||(window.GENESIS_TALL=matchMedia('(max-width:820px),(max-width:1100px) and (orientation:portrait)'))).matches?0:box.clientHeight);if(k!==was){was=k;draw();}});fit.observe(box);cleaning.push(()=>fit.disconnect());
    el.addEventListener('click',e=>{const b=e.target.closest('[data-tip]');if(b){go('beasts');if(show)show(+b.dataset.tip);else later=+b.dataset.tip;}});
  }
  let later=null;
  return {chance,chain,tree,beasts(el,id){beasts(el,id||(later!=null?cast[later].s.id:null));},get many(){return cast.length;},get face(){return cast.length?picture(cast[0].s):null;},
    pick(id){const n=find(id);if(n>=0&&show)show(n,false);},close(){for(const f of cleaning.splice(0))f();show=null;}};
};
})();
