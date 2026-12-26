// The main screen: wheel of worlds, live planet, instruments. Worlds come from site.js (the atlas) and,
// when it is there, from solar/bodies.json.
window.GENESIS_BEGUN=true;
(async()=>{
'use strict';
// A file of the page that did not come, or came empty, is asked for again; without holes, neutron stars and sound the rest goes on.
const again=(...list)=>Promise.all(list.map(([src,name])=>window[name]?0:GENESIS_LOAD(src,name)));
await again(['site.js','SITE'],['atlas/star.js','GenesisStar'],['article.js','GenesisArticle'],['satellites.js','GENESIS_SATELLITES']);
await again(['skies.js','GenesisSkies'],['holes.js','GenesisHoles'],['neutrons.js','GenesisNeutrons'],['suns.js','GenesisSuns'],['rogues.js','GenesisRogues'],['guests.js','GenesisGuests'],['clusters.js','GenesisClusters'],['nebulae.js','GenesisNebulae'],['galaxies.js','GenesisGalaxies']).catch(e=>console.warn(e));
const $=s=>document.querySelector(s),S=window.SITE,box=$('#top'),calm=matchMedia('(prefers-reduced-motion:reduce)').matches;
const esc=s=>String(s??'').replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
const forms={},fmt=(x,d=0)=>(forms[T.locale+d]=forms[T.locale+d]||new Intl.NumberFormat(T.locale,{maximumFractionDigits:d})).format(x).replace('-','\u2212');      // asked for with every frame: one maker of numbers for all
const near2=x=>fmt(x,Math.max(0,1-Math.floor(Math.log10(Math.abs(x)||1))));                // two figures
const clamp=(x,a,b)=>Math.max(a,Math.min(b,x)),slim=()=>document.querySelector('#top').classList.contains('slim'),thin=()=>innerWidth<821&&!(slim()&&innerHeight<501);      // slim: the one-screen look of a phone (phone.js); on its side it keeps the arc at the left
const STAGES={animals:'Условия допускают животных',plants:'Условия допускают растения',microbial:'Условия допускают микробов',subsurface:'Жизнь возможна под поверхностью',none:'Условий для жизни нет'},STAGE=k=>T(STAGES[k]);
// Two answers for one planet: a single world with a switch. The first of each pair is the planet itself.
const MODES={'proxima-b-infrared':['proxima-b','обычный фотосинтез','в инфракрасном свете'],'trappist-1e-atmosphere-retained':['trappist-1e','почти без атмосферы','с атмосферой']};
const HOME=['venus','earth','mars'];

// ---- worlds ------------------------------------------------------------------
function ofAtlas(p){
  const f=p.facts||{},e=p.environment,[title,...more]=p.title.replace(/ \((гипотетическая|с атмосферой)\)/,'').split(', '),sub=more.length?[0,more.join(', ')]:/\((.*)\)/.exec(p.title);
  return {id:p.slug,title:T(title),sub:sub?T(sub[1]):HOME.includes(p.slug)?'':T('экзопланета'),set:HOME.includes(p.slug)?'solar':'far',kind:'planet',thumb:`atlas/${p.slug}/globe/thumb.webp`,
    stage:STAGE(p.stage),still:`atlas/${p.slug}/globe/orbit.jpg`,maps:`atlas/${p.slug}/globe/`,line:STAGE(p.stage),like:(MODES[p.slug]||[])[0],atlas:p,starK:p.starK,starL:f.starL,starM:f.starM,
    gravity:e.gravityMilliG/1000,radiusKm:(p.radius||1)*6371,meanC:p.surfaceC,minC:f.warm&&f.warm[0],maxC:f.warm&&f.warm[1],pressurePa:e.pressurePa,gases:f.gases,au:f.au,
    periodDays:f.periodDays,dayHours:f.dayHours,locked:f.locked,ecc:f.eccentricity,guess:!!f.roundAssumed,parent:null};
}
const called=b=>{const k='name:'+b.id,t=T(k);return T.code==='ru'?b.name.ru:t===k?b.name[T.code]||b.name.en:t;};
// Asteroids of the belt are shown beside the belt, those that come close to the Earth beside the Sun, the comets beside the comets.
const NEAR=/^(eros|itokawa|ryugu|bennu|toutatis|didymos|torifune|kamooalewa|oumuamua|borisov|atlas-3i)$/,group=b=>b.parent?null:NEAR.test(b.id)?'sun':b.kind==='comet'?'comets':b.id==='arrokoth'||b.small&&b.kind==='asteroid'?'kuiper-belt':b.kind==='asteroid'?'main-belt':null;
function ofSolar(b){
  const f=b.facts||{},t=f.temperatureC||[];
  return {id:b.id,title:called(b),guest:b.guest,perihelionKm:f.perihelionKm,sub:T(b.guest?'межзвёздный гость':b.sub||({moon:'спутник',dwarf:'карликовая планета',belt:'пояс',asteroid:'астероид',comet:'комета',star:'звезда',ring:'кольца',craft:'космический аппарат'})[b.kind]||''),set:'solar',kind:b.kind,parent:b.parent||null,order:b.order||0,
    thumb:b.small?`solar/moons/${b.id}.webp`:`solar/${b.id}/thumb.webp`,small:b.small,solar:b.id,line:T(b.blurb||''),starK:5772,starL:1,starM:1,gravity:f.gravityMs2&&f.gravityMs2/9.80665,radiusKm:f.radiusKm,minC:t[0],meanC:t[1],maxC:t[2],
    pressurePa:f.pressurePa,gases:(b.air||[]).map(g=>[g.gas,g.share]),au:!b.parent||b.parent==='sun'?f.distanceKm&&f.distanceKm/1.495979e8:null,orbitKm:b.parent&&b.parent!=='sun'?f.distanceKm:null,periodDays:f.yearDays,dayHours:f.dayHours&&Math.abs(f.dayHours),highlights:b.highlights||[],caption:b.caption,links:(b.source||{}).links,layers:b.layers,moons:f.moons,...(b.kind==='craft'?{sizeM:f.sizeM,massKg:f.massKg,speedKmS:f.speedKmS,heightKm:f.heightKm,periodDays:f.periodMin&&f.periodMin/1440,launch:f.launch}:{})};
}
let worlds=S.planets.map(ofAtlas),raw=[];const words=()=>{for(const p of S.planets){const w=worlds.find(x=>x.id===p.slug),{title,sub,line}=ofAtlas(p);Object.assign(w,{title,sub,line});const b=raw.find(x=>x.id===w.id);if(b)w.about=T(b.blurb||'');}
  for(const b of raw){const w=worlds.find(x=>x.id===b.id);if(w&&!w.atlas){const {title,sub,line}=ofSolar(b);Object.assign(w,{title,sub,line});}}
  for(const w of worlds)if(w.set==='holes')pits.words(w);};
const pulsars=window.GenesisNeutrons?window.GenesisNeutrons({T,fmt,near2}):{stars:()=>[],dress:w=>w,words(){}};     // neutron stars: neutrons.js, world/neutrons.json; they stand among the stars of stars.js
const odd=window.GenesisSuns?window.GenesisSuns({T,fmt,near2}):{stars:()=>[],words(){},draw:{}};           // stars unlike the Sun: suns.js, world/suns.json
const strays=window.GenesisRogues?window.GenesisRogues({T,fmt,near2}):null;      // planets without a star: rogues.js, world/rogues.json
const visitors=window.GenesisGuests?window.GenesisGuests({T,fmt,near2,span:k=>span2(k),flash:k=>flash(k)}):{draw:{},cells(){}};      // guests from other stars: guests.js
const crowds=window.GenesisClusters?window.GenesisClusters({T,fmt,near2}):null;           // clusters of stars: clusters.js, world/clusters.json
const mists=window.GenesisNebulae?window.GenesisNebulae({T,fmt,near2,bare:on=>{if(scene&&scene.bare)scene.bare(on);if(cur&&cur.nebula){write(cur);paint();}}}):null;           // nebulae: nebulae.js, world/nebulae.json
const isles=window.GenesisGalaxies?window.GenesisGalaxies({T,fmt,near2}):null;           // other galaxies: galaxies.js, world/galaxies/book.js
const pits=window.GenesisHoles?window.GenesisHoles({T,fmt,near2}):{worlds:()=>[],words(){},large:x=>fmt(x)};           // black holes: holes.js, world/holes.json
if(S.solar)try{
  // moons.json: the small moons of the giants, bodies like the others, worked out from what is measured of them (docs/solar.md)
  const [list,few]=await Promise.all(['bodies','moons'].map(n=>fetch(`solar/${n}.json`+(window.GENESIS_V||'')).then(r=>r.json()).catch(e=>{if(n==='bodies')throw e;console.warn(e);return {bodies:[]};}))),bodies=(raw=[...(list.bodies||list),...few.bodies].filter(b=>b.ready!==false)).map(ofSolar);
  for(const b of bodies){if(b.parent==='sun')b.parent=b.kind==='craft'?'earth':null;b.parent=b.parent||group(b);const mine=worlds.find(w=>w.id===b.id);
    if(mine){for(const k in b)if(mine[k]==null)mine[k]=b[k];mine.order=b.order;mine.about=b.line;if(b.minC!=null)Object.assign(mine,{minC:b.minC,maxC:b.maxC});}else worlds.push(b);}
}catch(e){console.warn(e);}
try{worlds.push(...pits.worlds(await(await fetch('world/holes.json'+(window.GENESIS_V||''))).json()));}catch(e){console.warn(e);}
// The class of the Sun and of the stars beside black holes. Published: S2, Habibi 2017; Cygnus X-1, Walborn 1973; V404 Cygni, Khargharia 2010; A0620-00, Johannsen 2009;
// GRS 1915+105, Harlaftis and Greiner 2004. The others from their temperature and radius.
const SPECTRA={sun:'G2V','sgr-a-star':'B0–2.5 V','cyg-x-1-star':'O9.7 Iab','v404-cyg-star':'K3 III','a0620-00-star':'K5 V','grs-1915-105-star':'K1–5 III'};
for(const w of worlds)if(w.id==='sun'||w.kind==='companion')Object.assign(w,{cls:GenesisStar.klass(w.starK,(w.radiusKm||695700)/695700,SPECTRA[w.id])}).badge=w.cls.letter;
const ORDER={sun:-1,mercury:0,venus:1,earth:2,mars:3};
// Every known planet of other stars, with the search and the filters (stars.js): 1.5 MB, so only when somebody goes there.
let nest=null,stars=null,far=null;const quest=$('#seek');
const heavens=()=>far=far||Promise.all([need('catalog/view.js'),T.book('catalog/lang/'),Promise.all([need('stars.js'),need('world/gas.js').catch(e=>console.warn(e))]),read('world/suns.json',{suns:[]}),read('world/neutrons.json',{neutrons:[]}),read('world/clusters.json',{clusters:[]}),read('world/rogues.json',{rogues:[]}),read('world/nebulae.json',{nebulae:[]}),isles?need('world/galaxies/book.js').then(()=>isles.load()).catch(e=>{console.warn(e);return [];}):[],read('world/systems.json',{systems:[]}),need('invented.js')]).then(([,,,odds,dense,herds,lone,gas,outer,hung])=>window.GenesisStars({nested:true,moons:Object.fromEntries(hung.systems.flatMap(q=>q.planets).filter(p=>p.moons).map(p=>[p.id,p.moons])),deep:[[strays,'worlds',lone],[crowds,'stars',herds],[mists,'stars',gas],[isles,'stars',outer]].filter(q=>q[0]).map(([d,f,s])=>Object.assign(d,{stars:d[f](s)})),dead:{stars:pulsars.stars(dense),dress:pulsars.dress,words:pulsars.words},odd:{stars:odd.stars(odds),words:odd.words,cells:odd.cells},sky,anchor:()=>anchor(),onFrame:hear,open:id=>go(id),alive:async()=>{if(S.alien)await strange();return worlds.filter(w=>w.id==='earth'||w.living);},atlas:worlds.filter(w=>w.set==='far'&&!w.like)})).then(s=>{
  stars=s;twins();s.seek(quest,(list,typing)=>{if(set!=='far')return;const here=list.includes(host);if(here)wheel.swap(list,host.id);else wheel.fill(list,list[0]&&list[0].id);clearTimeout(late);if(!here&&list[0])late=setTimeout(()=>{if(set==='far'&&stars.list===list)choose(list[0]);},typing?700:0);});
  if(set==='far'&&host&&s.has(host))wheel.swap(s.list,host.id);return s;}).catch(e=>{far=null;console.warn(e);quest.textContent=T('Каталог не загрузился. Обновите страницу.');return null;});
const twins=()=>{for(const w of worlds)if(w.like&&w.set==='far'){const m=worlds.find(x=>x.id===w.like);if(m)w.title=m.title;}};      // two answers for one planet carry one name
let late=0;const row=(k=set)=>k==='far'&&stars?stars.list:sorted(k);
const kids=h=>h.kids||worlds.filter(m=>m.parent===h.id).sort((a,b)=>(b.radiusKm||0)-(a.radiusKm||0)),flat=w=>!!w.cat&&!w.flies;      // flat: a planet the scene cannot build yet, drawn from its numbers (stars.js)
const sorted=set=>worlds.filter(w=>w.set===set&&!w.parent&&!w.like).sort((a,b)=>(a.order??ORDER[a.id]??50)-(b.order??ORDER[b.id]??50));

// ---- wheels: the planets, and beside them the moons of the chosen one -------------
const svg=s=>'data:image/svg+xml,'+encodeURIComponent('<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 96 96">'+s+'</svg>');
const ROCK=svg('<defs><radialGradient id="a" cx=".3" cy=".3" r=".8"><stop offset="0" stop-color="#b4b2ad"/><stop offset=".5" stop-color="#66635f"/><stop offset="1" stop-color="#0c0b0b"/></radialGradient></defs><path d="M30 16c14-8 34-4 42 8s14 26 6 38-26 22-42 18S10 62 12 46s6-24 18-30z" fill="url(#a)"/><g fill="#0004"><circle cx="40" cy="38" r="7"/><circle cx="58" cy="54" r="5"/><circle cx="34" cy="60" r="4"/></g>');
const CRAFT_ICON=svg('<defs><linearGradient id="p" x2="0" y2="1"><stop stop-color="#5f86d8"/><stop offset="1" stop-color="#16295c"/></linearGradient><linearGradient id="b" x2="1" y2="1"><stop stop-color="#ffe2a0"/><stop offset="1" stop-color="#8d6424"/></linearGradient></defs><g transform="rotate(-28 48 48)"><path d="M4 38h28v20H4zM64 38h28v20H64z" fill="url(#p)"/><path d="M13 38v20M22 38v20M73 38v20M82 38v20M4 48h28M64 48h28" stroke="#0b1533"/><path d="M32 47h32v2H32z" fill="#cfd6e4"/><path d="M39 34h18v28H39z" fill="url(#b)"/><path d="M41 34q7-13 14 0z" fill="#e9edf5"/></g>');
const edge=()=>Math.max(20,innerWidth*.026),gap=()=>clamp(innerWidth*.166,200,290);
let set='solar',now=null,host=null;
// A name is one piece of text at every size: it is laid out once as a headline and drawn smaller away from the middle,
// so it grows and shrinks with the wheel and never breaks its lines anew. A planet with moons leaves room for their arc.
const kin=w=>!w.like&&w.id!=='my-star'&&(w.kids||w.set!=='far')&&(w.moons>0||crewed[w.id]||worlds.some(m=>m.parent===w.id)),fits=new Map();
function fit(b,w,small){
  const flat=thin(),head=slim()?(small?14:21):flat?(small?25:31):clamp(innerWidth*(small?.021:.028),small?24:28,small?38:52),dial=Math.min(innerWidth*.34,520);
  const room=flat?slim()?(small?92:190):innerWidth*.66:small?Math.max(140,innerWidth*.33-edge()-gap()-94):kin(w)?gap()-104:dial-edge()-108,key=[b.textContent,head,room].join('|');let f=fits.get(key);b.style.maxWidth=room+'px';
  if(!f){let q=head;b.style.fontSize=q+'px';if(b.scrollWidth>room)b.style.fontSize=(q*=room/b.scrollWidth*.98)+'px';for(let n=0;n<4&&b.offsetHeight>q*(slim()&&!small?1.6:flat&&small?2.4:3.4);n++)b.style.fontSize=(q*=.86)+'px';f={q,h:b.offsetHeight};fits.set(key,f);}
  b.style.fontSize=f.q+'px';return f;
}
// One arc of round faces that turns under a finger, a mouse wheel or the arrow keys. Only the faces in sight are in the page.
function ring(el,circle,small,pick,pin){            // pin: an element that stands before the first face and stays at the end of the arc when the faces go on
  let items=[],at=0,to=0,raf=0,lead=0,settle=0,dwell=0,grab=null;const shown=new Map(),last=()=>items.length-1;
  function place(){
    const W=el.clientWidth,H=el.clientHeight,flat=thin(),X=el.offsetLeft,Y=el.offsetTop;if(!W||!items.length&&(!pin||pin.hidden))return;
    const one=slim(),pitch=one?(small?58:84):small?78:126,base=flat?Math.max(420,innerWidth*1.1):Math.max(430,H*.86),R=flat||!small?base:base+gap(),step=flat?(one?(small?76:98):small?84:100)/R:Math.min(.24,pitch/R),cx=flat?W/2:edge()+44-base-X,cy=flat?(one?(small?22:34):small?37:48)+R:H*.5,half=one?(small?20:32):small?28:44,keep=new Set(),ease=x=>x*x*(3-2*x);
    let push=0;for(const i of [Math.floor(at),Math.floor(at)+1]){const e=shown.get(i);if(e&&!flat)push+=Math.max(0,1-Math.abs(i-at))*lead*Math.max(0,(e.f.h/2+44)/pitch-1);}
    circle.setAttribute('cx',cx+X);circle.setAttribute('cy',cy+Y);circle.setAttribute('r',R);
    const end=flat?(W/2-46)/(R*step):Math.max(1.6,Math.min(3.1,H*.33/(R*step))),stop=pin&&!pin.hidden?items.length?Math.max(-1-at,-end):0:null;
    if(stop!==null){const a=(stop+push*clamp(stop,-1,1))*step;pin.style.transform=flat?`translate(${(X+cx+R*Math.sin(a)).toFixed(1)}px,${(Y+cy-R*Math.cos(a)).toFixed(1)}px)`:`translate(${(X+cx+R*Math.cos(a)).toFixed(1)}px,${(Y+cy+R*Math.sin(a)).toFixed(1)}px) rotate(${(a*.55).toFixed(4)}rad)`;}
    for(let i=Math.max(0,Math.ceil(at-5));i<=Math.min(last(),at+5);i++){
      const w=items[i],o=i-at,d=o+push*clamp(o,-1,1),a=d*step,big=Math.max(0,1-Math.abs(d)),k=(flat?.7:small?.78:.68)+(flat?.3:small?.22:.32)*big;keep.add(i);let e=shown.get(i);
      if(!e){e=document.createElement('div');e.className='world-item'+(small?' moon':'');e.setAttribute('role','option');e.id=(small?'m-':'w-')+w.id;e.dataset.i=i;
        e.innerHTML=`<img src="${esc(w.thumb)}" alt="" width="88" height="88" draggable="false" fetchpriority="low"><span><b>${esc(w.title)}</b><small>${esc(w.tiny||small?'':w.sub)}</small></span>${w.badge?`<em style="--k:${GenesisStar.tint(w.badge)}">${w.badge}</em>`:''}`;e.firstChild.onerror=function(){this.onerror=null;this.src=ROCK;};shown.set(i,e);el.append(e);const b=e.children[1].firstChild;b.style.fontWeight=w.gravity?Math.round(clamp(100+800*Math.log2(Math.max(.25,w.gravity)/.25)/4,300,800)):500;e.f=fit(b,w,small);}
      const x=flat?cx+R*Math.sin(a):cx+R*Math.cos(a),y=flat?cy-R*Math.cos(a):cy+R*Math.sin(a);
      const grow=ease(Math.max(0,1-Math.abs(o)))*lead,tiny=Math.min(1,(one?12:flat?13.5:small?14:17)/e.f.q),s=tiny+(1-tiny)*grow,[im,tx,em]=e.children,rad=half*k;if(em)em.style.transform=`translate(${(rad*.62).toFixed(1)}px,${(rad*.62).toFixed(1)}px) translate(-50%,-50%)`;
      e.style.transform=`translate(${x.toFixed(1)}px,${y.toFixed(1)}px)`+(flat?'':` rotate(${(a*.55).toFixed(4)}rad)`);
      im.style.transform=`translate(-50%,-50%) scale(${k.toFixed(3)})`;tx.lastChild.style.opacity=1-grow;tx.lastChild.style.fontSize=(flat?12:13)/s+'px';
      tx.style.transform=flat?`translate(-50%,${(rad+5+grow*(one?0:small?30:40)).toFixed(1)}px) scale(${s.toFixed(4)})`:`translate(${(rad+14).toFixed(1)}px,-50%) scale(${s.toFixed(4)})`;
      e.style.opacity=clamp(1.15-Math.abs(d)*.24,0,1)*(stop===null?1:clamp((o-stop-.45-(flat?.6*Math.min(1,stop+1+at):0))*2.2,0,1));e.style.visibility=stop!==null&&o-stop<.5?'hidden':'';e.setAttribute('aria-selected',w===now||(!small&&w===host));}
    for(const [i,e] of shown)if(!keep.has(i)){e.remove();shown.delete(i);}
  }
  const aim=()=>small?+(now&&(i=>i&&(i===now||i.id===now.like))(items[Math.round(to)])||0):now===host?1:.3;            // the headline belongs to the chosen world: the planet or its moon
  function spin(){raf=0;const d=to-at,g=aim()-lead;if(Math.abs(d)<.002&&Math.abs(g)<.004){at=to;lead+=g;place();return;}at+=d*(calm?1:.16);lead+=g*(calm?1:.14);place();raf=requestAnimationFrame(spin);}
  const wake=()=>{if(!raf)raf=requestAnimationFrame(spin);};
  function turn(x,snap){if(!items.length||items[0].blank)return;to=clamp(x,-.35,last()+.35);if(snap)to=clamp(Math.round(to),0,last());wake();clearTimeout(settle);
    settle=setTimeout(()=>{to=clamp(Math.round(to),0,last());wake();pick(items[to]);},snap?170:240);}
  el.addEventListener('pointerdown',e=>{grab={x:e.clientX,y:e.clientY,to,moved:0};});
  addEventListener('pointermove',e=>{if(!grab)return;if(e.pointerType!=='touch'&&!e.buttons){grab=null;turn(to,true);return;}const d=thin()?e.clientX-grab.x:e.clientY-grab.y;grab.moved=Math.max(grab.moved,Math.abs(d));if(grab.moved>6)turn(grab.to-d/(thin()?100:small?78:126));});
  addEventListener('pointerup',e=>{if(!grab)return;const g=grab;grab=null;if(g.moved<=6){const it=e.target.closest&&e.target.closest('.world-item');if(it&&el.contains(it)&&!items[+it.dataset.i].blank){turn(+it.dataset.i,true);clearTimeout(settle);pick(items[to]);}}else turn(to,true);});      // a press is a choice, only a turn of the arc waits until it stands
  el.addEventListener('pointerover',e=>{const it=e.target.closest&&e.target.closest('.world-item'),w=it&&items[+it.dataset.i];clearTimeout(dwell);if(w&&!w.blank&&w!==now)dwell=setTimeout(()=>{if(scene&&scene.hint&&w.kind!=='craft'&&w.kind!=='belt')scene.hint(w.id);},70);});
  addEventListener('pointercancel',()=>{if(!grab)return;const g=grab;grab=null;if(g.moved>6)turn(to,true);});       // a finger that did not turn it chooses nothing: a pinch took it over (pinch.js)
  el.addEventListener('keydown',e=>{const d={ArrowDown:1,ArrowRight:1,ArrowUp:-1,ArrowLeft:-1}[e.key];if(d){e.preventDefault();turn(Math.round(to)+d,true);}});
  return {place,get blank(){return !!(items[0]&&items[0].blank);},roll(d){if(items.length)turn(clamp(to+clamp(d,-120,120)/150,0,last()));},refit(){for(const e of shown.values())e.remove();shown.clear();},has:id=>items.some(w=>w.id===id),some:f=>items.some(f),
    fill(list,id){clearTimeout(settle);clearTimeout(dwell);items=list;el.classList.toggle('blank',!!(list[0]&&list[0].blank));el.setAttribute('aria-busy',!!(list[0]&&list[0].blank));for(const e of shown.values())e.remove();shown.clear();at=to=Math.max(0,items.findIndex(w=>w.id===id));place();wake();},
    swap(list,id){if(list.length===items.length&&list.every((w,i)=>w===items[i])){for(const [i,e] of shown){const b=e.children[1].firstChild;if(b.textContent!==list[i].title)b.textContent=list[i].title;}this.show(id);return;}   // the list grows or folds round the chosen one, which stays where it is
      const a=items.findIndex(w=>w.id===id),b=list.findIndex(w=>w.id===id);if(a<0||b<0||!items.length){this.fill(list,id);return;}clearTimeout(settle);items=list;for(const e of shown.values())e.remove();shown.clear();at=clamp(at+b-a,0,last());to=b;place();wake();},
    renew(){for(const [i,e] of shown){const w=items[i],[im,tx,em]=e.children,face=w.thumb;if(im.getAttribute('src')!==face)im.src=face;if(tx.lastChild.textContent&&w.sub)tx.lastChild.textContent=w.sub;if(em&&w.badge&&em.textContent!==w.badge){em.textContent=w.badge;em.style.setProperty('--k',GenesisStar.tint(w.badge==='BH'?'NS':w.badge));}}},      // the same worlds, grown older (lives.js)
    show(id){const i=items.findIndex(w=>w.id===id);if(i>=0)to=i;wake();el.setAttribute('aria-activedescendant',(small?'m-':'w-')+id);}};
}
const wheel=ring($('#wheel'),$('#arc circle'),false,w=>choose(w)),moons=ring($('#moons'),$('#arc .second'),true,w=>choose(w),window.GENESIS_SATELLITES.line);
const crafts=window.GENESIS_SATELLITES,box2=()=>{const h=!(moons.some(w=>w.kind==='craft')),two=!h||moons.some(()=>true),d=$('#dial').classList;if(crafts.line.hidden===h&&d.contains('two')===two)return;crafts.line.hidden=h;d.toggle('two',two);place();moons.place();};
const place=()=>{box.style.setProperty('--gap',gap()+'px');wheel.place();moons.place();};
// How far from the Earth a world is: today, and between which limits the two orbits let it go. A moon is where its planet is.
// The limits come from the shapes of both orbits: a coarse grid over them, then steps ever smaller from its best point.
function remote(o,t){
  const at=(r,E)=>{const a=r[2]*(Math.cos(E)-r[3]),b=r[2]*Math.sqrt(1-r[3]*r[3])*Math.sin(E);return [0,1,2].map(i=>r[6+i]*a+r[9+i]*b);},apart=(p,q)=>Math.hypot(p[0]-q[0],p[1]-q[1],p[2]-q[2])*SUN_KM;
  const today=r=>{const M=((r[4]+r[5]*t)*Math.PI/180+Math.PI)%(2*Math.PI)-Math.PI;let a=-Math.PI,b=Math.PI;for(let i=0;i<50;i++){const E=(a+b)/2,m=E-r[3]*Math.sin(E);if(m<(M<-Math.PI?M+2*Math.PI:M))a=E;else b=E;}return at(r,a);};
  const rows=o.hosts.sun,home=rows.find(r=>r[0]==='earth'),N=72,ours=Array.from({length:N},(_,i)=>at(home,i/N*2*Math.PI)),here=today(home),set={};
  const limit=(r,sign)=>{let best=Infinity,e=0,f=0;for(let j=0;j<N;j++){const q=at(r,j/N*2*Math.PI);for(let i=0;i<N;i++){const d=sign*apart(ours[i],q);if(d<best){best=d;e=i/N*2*Math.PI;f=j/N*2*Math.PI;}}}
    for(let h=.09;h>1e-6;h/=2)for(let more=true;more;){more=false;for(const [x,y] of [[h,0],[-h,0],[0,h],[0,-h],[h,h],[-h,-h],[h,-h],[-h,h]]){const d=sign*apart(at(home,e+x),at(r,f+y));if(d<best-1){best=d;e+=x;f+=y;more=true;}}}
    return sign*best;};
  set.sun={awayKm:apart(here,[0,0,0]),nearKm:home[2]*(1-home[3])*SUN_KM,farKm:home[2]*(1+home[3])*SUN_KM};
  for(const r of rows)if(r[3]>1){const w=worlds.find(w=>w.id===r[0]);if(w)w.path={row:r,days:t,jd:o.jd};}      // an open orbit has no farthest point: guests.js
    else if(r[0]!=='earth'&&worlds.some(w=>w.id===r[0]&&w.set==='solar'))set[r[0]]={awayKm:apart(here,today(r)),nearKm:limit(r,1),farKm:limit(r,-1)};
  const m=o.hosts.earth.find(r=>r[0]==='moon');if(m)set.moon={awayKm:Math.hypot(...today(m))*6378.137,nearKm:356400,farKm:406700};   // the nearest and the farthest Moon: the Sun pulls its orbit about, the ellipse of today is not enough
  for(const w of worlds)if(w.set==='solar'&&!w.sizeM&&w.kind!=='belt')Object.assign(w,set[w.id]||(w.kind==='moon'&&set[w.parent])||{});
}
const SUN_KM=695700;
// The second arc (arc.js): every moon and craft of the chosen world. All that has a name in the scene stands there and opens.
const read=(u,no)=>fetch(u+(window.GENESIS_V||'')).then(r=>{if(!r.ok)throw new Error(u+': '+r.status);return r.json();}).catch(e=>{if(no===undefined)throw e;return no;});
const sheets=Promise.all([read('solar/orbits.json'),read('solar/names.json',{}),read('craft/index.json',{})]),decks={},deck=b=>decks[b]=decks[b]||read(`craft/${b}.json`,{craft:[]}).then(d=>d.craft);sheets.catch(()=>{});
let tiny=null,crewed={};const known=()=>tiny=tiny||sheets.then(([o,n,c])=>{
  crewed=c;const today=Date.now()/864e5+2440587.5-o.jd,fresh=!worlds.some(w=>w.M0!=null);   // the shape of each orbit round the Sun and the place on it today
  for(const r of o.hosts.sun){const w=worlds.find(x=>x.id===r[0]);if(w&&w.set==='solar')Object.assign(w,{ecc:r[3],guess:false,M0:(r[4]+r[5]*today)*Math.PI/180});}
  remote(o,today);if(fresh&&now&&(now.M0!=null||now.awayKm||now.ly)&&goal){const w=worlds.find(x=>x.id===now.id)||now;gauges({...w},300);}
  return window.GenesisArc({worlds,T,main:id=>wheel.has(id)||sorted('solar').some(w=>w.id===id),orbits:o,names:n[T.code]||{},icons:{rock:ROCK,craft:CRAFT_ICON}});}).catch(e=>{console.warn(e);return null;});
const up=w=>{const id=w.parent||w.like;return id?worlds.find(x=>x.id===id)||stars&&stars.find(id)||undefined:undefined;},root=w=>{let h=w;for(let p;(p=up(h));)h=p;return h;},
  top=w=>{let h=w;for(let p;!(set==='far'&&wheel.has(h.id))&&(p=up(h));)h=p;return h;};   // the world of the wheel that a moon or a craft belongs to
if(window.GenesisNest)nest=window.GenesisNest({T,fmt,near2,up,calm,choose:w=>choose(w),wide:(w,au)=>wide(w,au),state:()=>{const v=scene&&landed===now?scene.view.state():null;return v&&{body:v.body,au:v.distance/1.495978707e11*anchor().radius*.98/1.65};}});
const ground=w=>w&&(w.tiny||w.swarm)?up(w)||host:w;                                                        // the world on the screen when this item is chosen
const opened=new Set();let full=[];const inSight=id=>full.find(x=>x.id===id)||full.find(x=>x.live===id);
async function arc(h,w,open=opened){
  const a=await known();if(!a)return null;const b=ground(w),f=b.kind==='craft'?up(b)||b:b,cards={};await Promise.all([h.id,f.id].map(async i=>{if(crewed[i])cards[i]=await deck(i);}));
  return a.list(h,{focus:f===h?null:f,cards,rows:null,at:null,open,chosen:w.group?null:w.id});
}
// Systems inside one another (nest.js): beside a chosen star or planet stands what goes round the same star, and all that holds it.
const dolls=(h,w)=>{const open=new Set(),out=[];for(let x=w;x&&x!==h;x=up(x))open.add(x);(function walk(p){for(const k of kids(p)){out.push(k);if(open.has(k)&&k.kids)walk(k);}})(h);return out;};
async function company(w){                 // the second arc for a planet, or for the planet of a moon
  if(wheel.blank)return;const h=top(w),put=(l,how)=>{$('#dial').classList.toggle('two',!!l.length);place();moons[how](l,w.like||w.id);box2();};
  if(h!==host){host=h;opened.clear();full=[];put(dolls(h,w),'fill');}else if(h.kids)put(dolls(h,w),'swap');else moons.show(w.like||w.id);
  if(!S.solar||h.set!=='solar')return;const l=await arc(h,w);if(!l||now!==w)return;const all=await arc(h,w,true);if(now!==w)return;full=all;put(l,'swap');

}
function sets(){box.classList.toggle('stars',set==='far');box.classList.toggle('holes',set==='holes');if(set==='far')heavens();$('#sets').innerHTML=[['solar','Солнечная система'],['far','Другие звёзды'],...(worlds.some(w=>w.set==='holes')?[['holes','Чёрные дыры']]:[]),...(S.alien?[['life','Неземная жизнь']]:[]),...(S.films?[['films','Планеты из фильмов']]:[]),...(S.forge?[['mine','Мои системы']]:[]),['birth','Большой взрыв']].map(([k,t])=>`<button type="button" data-set="${k}" aria-pressed="${k===set}">${T(t)}</button>`).join('');line();}
// The sets stand in one line beside the tabs where there is room for all of them, else in two rows over the wheel.
function line(){const e=$('#sets');if(innerWidth<821||slim()){box.classList.remove('line');return;}box.classList.add('line');const from=$('#tabs').getBoundingClientRect().right+28;box.style.setProperty('--sets',from+'px');
  const next=[...document.querySelectorAll('#top .bar>*')].map(x=>x.getBoundingClientRect()).filter(q=>q.width&&q.left>=from-28).reduce((a,q)=>Math.min(a,q.left),innerWidth);box.classList.toggle('line',!!e.lastChild&&e.lastChild.getBoundingClientRect().right<next-20);}
{const o=new ResizeObserver(()=>line());for(const q of document.querySelectorAll('#top .bar>*'))o.observe(q);o.observe(box);}
// A page opened before the site was published anew asks for files that belong to a page of today: old and new do not fit together, and the tab would never open. Such a page
// opens itself anew, on the tab that was pressed. Where the site is the same, something was lost on the way: the page says so.
const newer=()=>fetch(location.pathname,{cache:'no-store'}).then(r=>r.ok?r.text():'').catch(()=>'').then(t=>{const v=(t.match(/GENESIS_V='([^']+)'/)||[])[1];return !!v&&!!window.GENESIS_V&&v!==window.GENESIS_V;});
const afresh=k=>{history.replaceState(null,'','#'+(k==='mine'?'my-star':k==='far'?'stars':k));location.reload();};
let offered=null;function offer(words,run){if(offered)offered.remove();const b=offered=document.createElement('button');b.type='button';b.className='renew';b.say=()=>{b.textContent=T(words);};b.say();b.onclick=run;box.append(b);}
T.onchange(()=>{if(offered)offered.say();});
// A press on a tab is answered in the same frame: the menu is the new one and the camera sets out. What is not here yet comes while it flies; until then
// the menu holds empty places (BLANKS). Another press on the way takes over, and where nothing comes the page goes back to the world it had.
const SETS={far:{here:()=>stars,load:()=>heavens()},life:{here:()=>alien,load:()=>strange()},films:{here:()=>films,load:()=>cinema()},mine:{here:()=>forge,load:()=>workshop(),near:()=>benches().catch(e=>console.warn(e))}};
const BLANKS=Array.from({length:6},(_,i)=>({blank:true,id:'blank-'+i,title:'',sub:'',thumb:svg('<circle cx="48" cy="48" r="47" fill="#39415a"/>')}));
let setOut=false;                           // the camera has left the chosen world, and nobody has said yet where to
function depart(){if(!scene||calm||flat(now))return;setOut=true;mine++;scene.lift(true);}
function stay(){host=null;if(setOut){setOut=false;stage='';land(now);}else company(now);}
$('#sets').addEventListener('click',async e=>{const b=e.target.closest('[data-set]');if(!b||b.dataset.set===set)return;if(b.dataset.set==='birth'){universe();return;}const k=set=b.dataset.set,s=SETS[k];sets();
  if(s&&!s.here()){wheel.fill(BLANKS,'blank-0');moons.fill([]);$('#dial').classList.remove('two');box2();place();depart();const came=await s.load();if(set!==k)return;if(!came){const old=await newer();if(set!==k)return;if(old){afresh(k);return;}offer('Вкладка не загрузилась. Открыть её заново',()=>afresh(k));offered.lost=true;set=host?host.set:'solar';sets();wheel.fill(row(),host&&host.id);stay();return;}}
  if(offered&&offered.lost){offered.remove();offered=null;}if(k==='far')stars.reset();
  if(k==='life'){const w=alien.find(alien.lead);wheel.fill(row(),w.parent);choose(w);return;}
  if(k==='films'){wheel.fill(row(),films.lead);choose(films.find(films.lead));return;}
  const id={solar:'earth',far:stars?stars.lead:S.lead,holes:'sgr-a',mine:'my-star'}[k],w=worlds.find(w=>w.id===id)||stars.find(id);wheel.fill(row(),id);if(w===now)stay();else choose(w);});
// The history of the Universe stands over the whole screen and changes nothing under it (universe.js).
// The screen is black in the frame of the press; while everything loads, words in the middle say what will be told. universe.js lifts it (`curtain.lift`) when the film is
// ready and the words have been read. The sound of the film must be allowed by the press itself, so its context is made here too.
// The two screens of words before the film are written in AIVERSE Display, the typeface of the engine (fonts/); all else keeps the face of the site. It is asked for when somebody reaches for the button, never by the page itself.
const FACE='"AIVERSE Display"';let faces=null;const lettered=()=>faces=faces||(()=>{try{return Promise.all([['400','regular'],['700','bold']].map(([weight,name])=>{const f=new FontFace('AIVERSE Display',`url(fonts/aiverse_full-${name}.woff2)`,{weight});document.fonts.add(f);return f.load();})).then(()=>true,e=>{console.warn(e);return false;});}catch(e){return Promise.resolve(false);}})();
// The first words of the teller are fetched along with it: both screens and the first two lines of the film (universe-voice.js asks for these again and finds them in the store of the browser).
// The film has a language of its own: that of the page until another is chosen on its first screen; the page keeps what it had.
const film=window.GENESIS_FILM_TONGUE=T.tongue();
const kept=(k,d)=>{try{return localStorage.getItem(k)??d;}catch(e){return d;}},silent=()=>kept('genesis-film-voice')==='off'||kept('genesis-film-sound')==='off',spokenFor={};
const voiced=()=>{const l=film.code;if(silent())return {};return spokenFor[l]=spokenFor[l]||Object.fromEntries(['t0','t1','00','01'].map(n=>[n,fetch(new URL(`universe-voice/${l}/${n}.mp3`,document.baseURI).href+(window.GENESIS_V||'')).then(r=>{if(!r.ok)throw new Error(r.status);return r.arrayBuffer();}).catch(()=>{delete spokenFor[l];return null;})]));};
for(const n of ['pointerover','focusin','pointerdown'])$('#sets').addEventListener(n,e=>{if(e.target.closest('[data-set=birth]')){lettered();voiced();}},{passive:true});
let telling=null,curtain=null;function darken(at,again){
  if(curtain||!again&&window.GenesisUniverse&&GenesisUniverse.on)return;const el=document.createElement('div'),said=!at;el.className='cosmos-curtain';el.lang=film.code;el.setAttribute('role','status');el.style.cssText='position:fixed;inset:0;z-index:3000;background:#000;color:#f6f8fc;display:grid;place-items:center;cursor:default';
  const p=document.createElement('p'),x=document.createElement('button');p.style.cssText='margin:0;padding:0 28px;max-width:min(780px,calc(100vw - 16px));box-sizing:border-box;text-align:center;font-size:clamp(17px,1.8vw,25px);line-height:1.6;text-wrap:balance;opacity:0;transition:opacity .8s';if(said)p.textContent=film('Это рассказ по теории Большого взрыва. Он основан на фактах, но не претендует на точную научную достоверность.');
  x.type='button';x.textContent='×';x.setAttribute('aria-label',film('Закрыть'));x.style.cssText='position:absolute;right:max(20px,env(safe-area-inset-right));top:max(20px,env(safe-area-inset-top));width:48px;height:48px;border:0;border-radius:50%;background:none;color:#ffffffa0;font-size:36px;font-weight:300;line-height:1;cursor:pointer';
  el.append(p,x);const tongues=said?choice():null;if(tongues)el.append(tongues);document.body.append(el);
  // The words wait for their letters, but not long; what is once on the screen keeps its face, so nothing jumps.
  // They wait for the voice that reads them too, HEAR milliseconds at most; a breathing dot stands there meanwhile.
  let heard;const HEAR=7000,able=new Promise(ok=>{heard=ok;}),dot=document.createElement('i');dot.style.cssText='position:absolute;width:10px;height:10px;border-radius:50%;background:#f6f8fc;opacity:0;transition:opacity .4s';dot.animate([{transform:'scale(.6)'},{transform:'scale(1.25)'},{transform:'scale(.6)'}],{duration:1600,iterations:Infinity});el.append(dot);const slow=setTimeout(()=>{dot.style.opacity=.75;},900);able.then(()=>{clearTimeout(slow);dot.style.opacity=0;setTimeout(()=>dot.remove(),500);});
  Promise.all([Promise.race([lettered(),new Promise(ok=>setTimeout(ok,700,false))]),able]).then(([ok])=>{if(ok)p.style.fontFamily=face();void p.offsetWidth;setTimeout(()=>{if(!mine.hushed&&!mine.busy)p.style.opacity=1;},40);});const mine=curtain={el,said,since:performance.now(),off:false,passed:false,sound:null,other:false,held:0};
  function face(){return FACE+','+(film.face()||'Geologica,system-ui,sans-serif');}
  const go=()=>{hush();if(curtain!==mine)return;curtain=null;removeEventListener('keydown',key,true);el.remove();},drop=()=>{mine.off=true;go();if(window.GENESIS_LOUD)GENESIS_LOUD(false);if(window.GenesisUniverse)GenesisUniverse.quit();};
  const key=e=>{if(e.key==='Tab')return;e.stopImmediatePropagation();if(tongues&&tongues.contains(e.target)&&/^( |Enter|Arrow.*|Home|End)$/.test(e.key))return void pick(e);if(e.key==='Escape')drop();else if(e.key===' '||e.key==='Enter'){e.preventDefault();press();}};addEventListener('keydown',key,true);x.onclick=e=>{e.stopPropagation();drop();};
  // Opened by its link, the film may not sound before a press: a word says so, and that press begins the first screen anew, with the voice, instead of turning the page.
  const mute=()=>{const c=mine.sound;return !!c&&c.state!=='running'&&said&&!silent()&&!mine.read;},ask=document.createElement('p');ask.style.cssText='position:absolute;left:0;right:0;bottom:max(3vh,calc(12px + env(safe-area-inset-bottom)));margin:0;padding:0 28px;text-align:center;font-size:16px;color:#f6f8fcb0;opacity:0;transition:opacity .5s';ask.textContent=film('Нажмите, чтобы включить звук');el.append(ask);
  const asked=setInterval(()=>{if(curtain!==mine)return void clearInterval(asked);const on=mute()&&performance.now()-mine.since>1500;ask.style.opacity=on?1:0;el.style.cursor=on?'pointer':'default';},200);
  // The sound may already run by the time of the click: what counts is whether it was silent when the finger came down.
  let held=false;el.addEventListener('pointerdown',()=>{held=mute();});
  function press(){const dumb=held||mute();held=false;if(!dumb||mine.anew){mine.passed=true;return;}mine.anew=true;Promise.race([mine.sound.resume().catch(()=>{}),nap(600)]).then(()=>{mine.back=mine.sound.state==='running';mine.anew=mine.back;mine.passed=true;});}el.onclick=press;
  // The teller reads both screens too (universe-voice/<language>/t0.mp3 and t1.mp3, docs/cosmos.md): a screen stays until he is done. No sound, no waiting.
  let page=-1,spoken=null,until=0;
  const load=()=>[0,1].map(i=>{const b=said&&voiced()['t'+i];return b?b.then(b=>b&&new Promise((ok,no)=>mine.sound.decodeAudioData(b.slice(0),ok,no))).catch(()=>null):null;});let takes=load();
  function hush(){until=0;page=-1;if(!spoken)return;const {n,g}=spoken,c=mine.sound,t=c.currentTime;spoken=null;g.gain.cancelScheduledValues(t);g.gain.setTargetAtTime(0,t,.04);n.stop(t+.3);}
  function read(i){page=i;const t=performance.now();Promise.resolve(takes[i]).then(b=>{const c=mine.sound,late=(performance.now()-t)/1000;if(!b||page!==i||mine.off||c.state!=='running'||late>3)return;const n=c.createBufferSource(),g=c.createGain(),wait=Math.max(.02,.6-late);n.buffer=b;g.gain.value=Math.max(0,Math.min(1,+kept('genesis-volume',.7)));n.connect(g);g.connect(c.destination);n.start(c.currentTime+wait);spoken={n,g};until=performance.now()+(wait+b.duration+.5)*1000;});}
  // The language of the film, on its first screen only: a row of names under the words. A touch begins the screen anew in that language, voice and all; the page behind stays as it is.
  // While the mouse moves over the names, or the keys stand on them, the page does not turn.
  function choice(){const b=document.createElement('div');b.setAttribute('role','radiogroup');b.setAttribute('aria-label','Language');b.className='cosmos-tongues';b.style.cssText='position:absolute;left:0;right:0;bottom:max(9vh,calc(56px + env(safe-area-inset-bottom)));margin:0 auto;padding:0 12px;box-sizing:border-box;max-width:'+(innerWidth<560?'350px':'760px')+';display:flex;flex-wrap:wrap;justify-content:center;gap:2px 4px;transition:opacity .5s';
    for(const [c,name] of Object.entries(T.names)){const q=document.createElement('button');q.type='button';q.lang=c;q.dataset.tongue=c;q.textContent=name;q.setAttribute('role','radio');q.style.cssText='border:0;background:none;color:inherit;min-height:44px;padding:0 14px;border-radius:22px;font:400 16px/1 Geologica,"Noto Sans SC","Noto Sans JP",system-ui,sans-serif;cursor:pointer;transition:opacity .2s,background .2s';b.append(q);}
    const mark=()=>{for(const q of b.children){const on=q.dataset.tongue===film.code;q.setAttribute('aria-checked',on);q.tabIndex=on?0:-1;q.style.opacity=on?1:.62;q.style.background=on?'#ffffff24':'none';}};b.mark=mark;mark();
    b.onpointerover=e=>{const q=e.target.closest('button');for(const o of b.children)if(o.getAttribute('aria-checked')!=='true')o.style.opacity=o===q?1:.62;};b.onpointerleave=mark;
    b.onpointermove=e=>{if(e.pointerType==='mouse'&&e.target!==b)mine.held=performance.now()+4000;};b.addEventListener('focusin',e=>{if(e.target.matches(':focus-visible'))mine.held=performance.now()+6000;});
    b.onclick=e=>{const q=e.target.closest('button');if(!q)return;e.stopPropagation();speakIn(q.dataset.tongue);};return b;}
  function pick(e){const all=[...tongues.children],i=all.indexOf(document.activeElement),to={ArrowRight:i+1,ArrowDown:i+1,ArrowLeft:i-1,ArrowUp:i-1,Home:0,End:all.length-1}[e.key];if(to==null)return;e.preventDefault();all[(to+all.length)%all.length].focus();mine.held=performance.now()+6000;}
  async function speakIn(c){mine.held=0;const dumb=mute();if(mine.sound&&!silent())mine.sound.resume().catch(()=>{});if(c===film.code&&!dumb)return;const turn=mine.turn=(mine.turn||0)+1;hush();mine.other=true;mine.busy=true;p.style.opacity=0;
    await Promise.all([film.set(c),nap(calm?0:350)]);if(turn!==mine.turn||mine.off)return;tongues.mark();el.lang=film.code;if([...document.fonts].some(f=>/AIVERSE/.test(f.family)&&f.status==='loaded'))p.style.fontFamily=face();ask.textContent=film('Нажмите, чтобы включить звук');x.setAttribute('aria-label',film('Закрыть'));
    p.textContent=film('Это рассказ по теории Большого взрыва. Он основан на фактах, но не претендует на точную научную достоверность.');takes=load();const wait=setTimeout(()=>{dot.style.opacity=.75;if(!dot.isConnected)el.append(dot);},700);await Promise.race([takes[0],nap(HEAR)]);clearTimeout(wait);dot.style.opacity=0;if(turn!==mine.turn||mine.off)return;p.style.opacity=1;mine.busy=false;}
  // Two screens of words, each read at leisure (READ, milliseconds) while everything loads; a press or a key turns the page. mine.read: both have been read.
  const READ=[6200,8500],nap=ms=>new Promise(ok=>setTimeout(ok,ms));mine.read=!said;if(!said)heard();else(async()=>{const c=await Promise.resolve().then(()=>mine.sound);await Promise.race([Promise.all([takes[0],c&&takes[0]?Promise.race([c.resume().catch(()=>{}),nap(1200)]):0]),nap(HEAR),(async()=>{while(!mine.passed&&!mine.off)await nap(60);})()]);heard();if(mine.off)return;
    for(let i=0;i<2;i++){
      if(i){tongues.style.opacity=0;tongues.style.pointerEvents='none';p.style.opacity=0;await nap(650);if(mine.off)return;if([...document.fonts].some(f=>/AIVERSE/.test(f.family)&&f.status==='loaded'))p.style.fontFamily=face();p.textContent=film('Это не видеозапись: вся симуляция идёт в реальном времени на движке AIVERSE.')+(/^(zh|ja)$/.test(film.code)?'':' ')+film('В любой момент можно нажать на паузу, повернуть кадр и рассмотреть всё вокруг.');p.style.opacity=1;}
      else if(mine.back===null){mine.back=undefined;p.style.opacity=0;await nap(500);if(!mine.busy)p.style.opacity=1;}
      while(mine.busy){await nap(60);if(mine.off)return;}
      const t=performance.now();mine.passed=mine.other=false;read(i);while(!mine.passed&&!mine.other&&performance.now()<Math.max(t+READ[i],until,i?0:mine.held)){await nap(60);if(mine.off)return;}
      hush();if(mine.other)i=-1;else if(mine.back){mine.back=null;i=-1;}
    }
    mine.read=true;})();
  mine.hush=()=>{mine.hushed=true;p.style.opacity=0;if(tongues)tongues.style.opacity=0;x.style.display='none';};mine.lift=ms=>{removeEventListener('keydown',key,true);el.style.pointerEvents='none';el.style.transition=`opacity ${ms}ms`;el.style.opacity=0;setTimeout(go,ms);};mine.drop=go;
  try{const A=window.AudioContext||window.webkitAudioContext;if(A){if(window.GENESIS_LOUD)GENESIS_LOUD(kept('genesis-film-sound')!=='off');mine.sound=window.GENESIS_FILM_AUDIO=window.GENESIS_FILM_AUDIO||new A();mine.sound.resume().catch(()=>{});}}catch(e){}
}
// The page fell while the film was on (note() in universe.js): it says so once and gives the note to whoever wants to send it.
(function fell(){const K='genesis:film-note';let n='';try{n=localStorage.getItem(K)||'';if(!n)return;localStorage.removeItem(K);localStorage.setItem(K+'-last',n);}catch(_){return;}
  const e=document.createElement('div'),b=document.createElement('button'),x=document.createElement('button'),p=document.createElement('p');e.className='film-fell';e.setAttribute('role','status');b.type=x.type='button';x.className='shut';x.textContent='×';
  const say=()=>{p.textContent=T('Фильм прервался, страница открылась заново');if(!b.classList.contains('done'))b.textContent=T('Скопировать заметку о причине');x.setAttribute('aria-label',T('Закрыть'));};say();T.onchange(say);
  b.onclick=async()=>{try{await navigator.clipboard.writeText(n);}catch(_){const a=document.createElement('textarea');a.value=n;document.body.append(a);a.select();document.execCommand('copy');a.remove();}b.classList.add('done');b.textContent=T('Заметка скопирована');};x.onclick=()=>e.remove();e.append(p,b,x);document.body.append(e);})();
// Wound back to its very beginning, or seen again from the end, the film opens with both screens anew (universe.js).
window.GENESIS_PREFACE=()=>{darken(0,true);return curtain;};
const universe=window.GENESIS_UNIVERSE=at=>{darken(at);const mine=curtain;return (telling=telling||(()=>{const l=document.createElement('link'),styled=new Promise((ok,no)=>{l.onload=ok;l.onerror=no;});l.rel='stylesheet';l.href='universe.css'+(window.GENESIS_V||'');document.head.append(l);return Promise.all([styled,need('world/cosmos.js').then(()=>need('universe-sound.js')).then(()=>need('universe-voice.js')).then(()=>need('stampede.js')).then(()=>need('universe.js'))]);})()).then(()=>mine&&mine.off?false:window.GenesisUniverse.open(at,mine)).catch(e=>{telling=null;if(mine)mine.drop();console.warn(e);});};
// The tab «Неземная жизнь» (alien/alien.js): invented systems, on the wheel like all others.
let alien=null,inventing=null,wanted=null;const strange=()=>inventing=inventing||Promise.all([need('invented.js'),need('faces.js'),need('alien/alien.js'),need('alien/wave.js').then(()=>GenesisWave.know(),()=>0)]).then(()=>window.GenesisAlien({wanted:()=>{const f=wanted;wanted=null;return f;},dive:f=>descend(()=>{const w=now.main?alien.find(now.main):now;if(w===now)alien.visit(f);else{wanted=f;choose(w);}})})).then(a=>{alien=a;worlds.push(...a.worlds);return a;}).catch(e=>{inventing=null;console.warn(e);return null;});
// The tab «Планеты из фильмов» (films/films.js): places that films have made up.
let films=null,screening=null;const cinema=()=>screening=screening||Promise.all([need('faces.js'),need('films/films.js')]).then(()=>window.GenesisFilms({dive:(id,there)=>descend(()=>{if(now.id===id)there();else choose(films.find(id));}),say:t=>say(story=t)})).then(f=>{films=f;worlds.push(...f.worlds);return f;}).catch(e=>{screening=null;console.warn(e);return null;});
// The tab «Собрать свою систему» (forge/forge.js): its worlds stand on the wheel like all others. It draws their faces as it starts: the menu of the press is shown first.
let forge=null,making=null;const benches=()=>['orbits','universe','moons','lava','interior','air','nature'].reduce((p,f)=>p.then(()=>need('forge/'+f+'.js')),Promise.resolve()).then(()=>Promise.all(['catalog/view.js','forge/system.js','forge/groups.js','forge/life.js','forge/forge.js','world/gas.js'].map(f=>need(f)))).then(()=>need('forge/tasks.js')),workshop=()=>making=making||benches().then(()=>new Promise(ok=>{setTimeout(ok,120);requestAnimationFrame(()=>setTimeout(ok));})).then(()=>window.GenesisForge({box,need,before:$('.terms'),scene:()=>scene,now:()=>now,calm,place:()=>standing&&standing.id===now.id&&standing.place||sight(),coded:recode,changed:remake,stands:()=>{const w=now&&ground(now);if(w&&w.set==='mine'&&landed===w)wonders(w).catch(e=>console.warn(e));dispatchEvent(new CustomEvent('genesis:stands',{detail:{world:w}}));},choose:id=>choose(worlds.find(w=>w.id===id))})).then(f=>{forge=f;remake(f.worlds);return f;}).catch(e=>{making=null;console.warn(e);return null;});
let dealt='';function remake(list){
  for(let i=worlds.length;i--;)if(worlds[i].set==='mine')worlds.splice(i,1);worlds.push(...list);if(set!=='mine'||!now||now.set!=='mine')return;if(!list.includes(now))return;      // the chosen one is gone: the tab picks another at once
  const l=sorted('mine'),key=JSON.stringify(list.map(w=>[w.id,w.title,w.sub,w.badge,w.order]))+list.map(w=>w.thumb.length+w.thumb.slice(-40)).join();if(key!==dealt){dealt=key;host=top(now);if(l.every(w=>wheel.has(w.id))&&!wheel.some(w=>!l.includes(w)))wheel.refit();wheel.swap(l,host.id);const k=kids(host);$('#dial').classList.toggle('two',!!k.length);moons.fill(k,now.id);place();}
  name(now);gauges(now,400);
}
// Whoever comes near a tab is likely to press it: what it needs is asked for then. After the first world has come the small tabs are fetched in quiet moments,
// on a computer the catalogue of the stars and the files of the workshop too; a phone keeps its memory and its traffic for what is on the screen.
for(const n of ['pointerover','pointerdown','focusin'])$('#sets').addEventListener(n,e=>{const b=e.target.closest('[data-set]'),s=b&&SETS[b.dataset.set];if(s&&!s.here())(s.near||s.load)();},{passive:true});
addEventListener('genesis:land',()=>{const quiet=()=>new Promise(ok=>window.requestIdleCallback?requestIdleCallback(ok,{timeout:4000}):setTimeout(ok,600)),net=navigator.connection||{},small=matchMedia('(pointer:coarse)').matches;if(net.saveData)return;
  (async()=>{await new Promise(ok=>setTimeout(ok,1500));const ahead=[()=>scene&&scene.prepare&&scene.prepare(),S.films&&cinema,S.alien&&strange,!small&&heavens,!small&&S.forge&&benches].filter(Boolean);
    for(const f of ahead){do await quiet();while(document.hidden||scene&&scene.flying||telling_());try{await f();}catch(e){console.warn(e);}}})();},{once:true});

// ---- the world itself -----------------------------------------------------------
const sky=$('#sky'),still=$('#still');let scene=null,mine=0;   // all worlds in one scene on AIVERSE (scene.js)
const live=document.createElement('canvas');sky.append(live);
// The browser took the picture away, as phones do when memory runs out: the still planet comes back and the viewer opens the
// page again, lighter. If that is not enough either, it stays, with a word about it.
sky.addEventListener('webglcontextlost',e=>{if(!e.target.isConnected||e.target!==live)return;sky.classList.remove('on');if(now&&now.still){delete still.dataset.square;still.src=now.still;lay();still.hidden=false;}
  const said=e.statusMessage||'';setTimeout(()=>{if(live.isConnected&&!sky.classList.contains('on'))halt(said,true);},2400);},true);
// The engine listens to the keys of the whole window before anybody else and forbids what the browser does with each of them: no letter came into
// a search field, no Tab moved on, no Cmd+R opened the page anew. These keys are not its own: its ban does not count, those of the page do.
{const own=e=>{const t=e.target,typing=t.closest&&t.closest('input,textarea,select,[contenteditable]');return typing||e.metaKey||e.ctrlKey||e.altKey||/^(Tab|F\d+)$/.test(e.key)||(e.key==='Enter'||e.key===' '&&!document.pointerLockElement)&&t.closest&&t.closest('button,a,summary');};
for(const n of ['keydown','keyup']){addEventListener(n,e=>{if(own(e))Object.defineProperty(e,'preventDefault',{value(){},configurable:true});},true);document.addEventListener(n,e=>{delete e.preventDefault;},true);}}
// The engine itself stopped: its frames do not come back without a new page.
// A lost picture ends the engine too, and then the page is on its way to open anew: the word comes only if it did not.
const stopped=(m,like)=>{m=String(m||'');if(like.test(m))setTimeout(()=>{if(sky.classList.contains('on')||!document.querySelector('#halt'))halt(m);},2500);};
addEventListener('error',e=>stopped(e.message,/RuntimeError|Aborted|out of memory|unreachable/i));
// A browser that gives up its own crossfade between pages, or a request called off, is no stop of the engine, though its words say "aborted".
addEventListener('unhandledrejection',e=>/^(AbortError|InvalidStateError)$/.test(e.reason&&e.reason.name)||stopped(e.reason&&e.reason.message||e.reason,/Aborted|out of memory|unreachable/i));
let leading=false;addEventListener('genesis:follow',e=>{leading=!!e.detail;lay();});
let reading=false,aside=0;                  // the «Atlas» tab, and how far the planet has moved aside for it
function anchor(){const a=middle();if(!aside)return a;const k=(p,q)=>p+(q-p)*aside;if(thin())return {x:.5,y:k(a.y,.53),radius:k(a.radius,Math.min(.36,sky.clientWidth*.43/sky.clientHeight))};return {x:k(a.x,.65),y:k(a.y,.46),radius:k(a.radius,Math.min(.37,innerWidth*.29/sky.clientHeight))};}
function middle(){
  if(slim()){                                // between the plates above and the wheel below; on its side, right of the arc
    const w=sky.clientWidth,h=sky.clientHeight,css=getComputedStyle($('#top .bar')),up=parseFloat(css.height)||48,foot=parseFloat(getComputedStyle($('#dial')).bottom)||14;
    if(!thin()){const card=box.classList.contains('crafts')&&document.querySelector('.craft-panel:not([hidden])');if(card){const free=w-card.offsetWidth-96,R=Math.max(50,Math.min(free/2-20,h/2-60));return {x:(free/2+20)/w,y:.52,radius:R/h};}      // left of an open card
      const l=Math.max(w*.46,330),q=h-60-foot;const R=Math.max(50,Math.min((q-up)/2-4,(w-70-l)/2));return {x:(w-64-R)/w,y:(up+q)/2/h,radius:R/h};}
    const q=h-foot-250;return {x:.5,y:(up+q)/2/h,radius:Math.max(60,Math.min((q-up)/2-4,w/2-50))/h};}
  if(thin()){const h=sky.clientHeight,w=sky.clientWidth;return {x:.5,y:.56,radius:Math.min(.37,w*.4/h)};}
  // An animal is led: it stands in what the panel, the instruments beside it and the clock leave free.
  if(leading&&!reading){const w=sky.clientWidth,h=sky.clientHeight,free=w-clamp(w*.28,340,450)-175;return {x:free/2/w,y:.6,radius:Math.min(.3,free*.4/h)};}
  const w=innerWidth,h=sky.clientHeight,g=(innerWidth>1100?clamp(innerWidth*.27,330,430):300)+edge()+70,l=w*.33,room=w-l-g;const top=innerWidth>1360&&innerHeight>830?200:142,r=Math.max(60,Math.min(.37*h,room*.52,(h-top-(set==='mine'?250:window.GenesisEpochs?228:150))/2));return {x:(l+room*.5)/w,y:set==='mine'?(top+r)/h:clamp((top+r)/h,.5,.6),radius:r/h};   // clear of the clock above and of the places below
}
function lay(){const a=anchor(),h=sky.clientHeight,w=sky.clientWidth,ph=a.radius*h/.4,pw=still.dataset.square?ph:ph*16/9;
  Object.assign(still.style,{height:ph+'px',width:pw+'px',left:a.x*w-pw/2+'px',top:a.y*h-ph/2+'px'});for(const v of [scene,stars&&stars.view])if(v)v.layout(a);}
// Over the arcs a mouse wheel turns only them, between the names and past the last one too: the page must not move there.
box.addEventListener('wheel',e=>{
  if(box.matches('.near:not(.orbiting)'))return;const inside=q=>{const r=$(q).getBoundingClientRect();return e.clientX>=r.left&&e.clientX<=r.right&&e.clientY>=r.top&&e.clientY<=r.bottom;},two=$('#dial').classList.contains('two'),face=e.target.closest&&e.target.closest('.world-item');
  const moon=two&&(face?$('#moons').contains(face):thin()?inside('#moons'):inside('#moons')&&e.clientX>edge()+gap()-10&&e.clientX<Math.max(innerWidth*.33,edge()+gap()+170));if(!moon&&!face&&!inside('#wheel'))return;
  e.preventDefault();e.stopPropagation();if(!e.ctrlKey)(moon?moons:wheel).roll((Math.abs(e.deltaY)>Math.abs(e.deltaX)?e.deltaY:e.deltaX)*(e.deltaMode?30:1));
},{passive:false,capture:true});
const NAMED={'world/world.js':'GenesisWorld','scene.js':'GenesisScene','depths.js':'GenesisDepths','galaxy.js':'GenesisGalaxy','stars.js':'GenesisStars','world/gas.js':'GenesisGas'};
const once={};function need(src){return once[src]=once[src]||GENESIS_LOAD(src,NAMED[src]).catch(e=>{delete once[src];throw e;});}
let shown='',what='',pace=0,level=1;const body=()=>now.sizeM?now.sizeM/2:(now.radiusKm||6371)*1000;
// Below a kilometre metres, below ten metres metres and centimetres, below a metre centimetres. In orbit of a small craft metres go on to 2 km.
// Out of the system kilometres stop saying anything: billions of them, then light years.
const away=m=>{if(now.set==='holes'&&m>=1e10)return pits.large(m/1e3)+' '+T('км');if(m>=1e12&&!now.sizeM){const y=m/9.4607e15;return y<.095?T('{n} млрд км',{n:fmt(m/1e12,m<1e14?1:0)}):T('{n} св. лет',{n:y<1e4?fmt(y,y<10?1:0):pits.large(y)});}const cm=Math.round(m*100);return cm<100?fmt(Math.max(cm,1))+' '+T('см'):cm<1000?fmt(Math.floor(cm/100))+' '+T('м')+(cm%100?' '+fmt(cm%100)+' '+T('см'):''):m<999.5||now.sizeM&&m<2e3?fmt(m)+' '+T('м'):m>=1e5?fmt(Math.round(m/1e4)*10)+' '+T('км'):fmt(m/1000,m<1e4?1:0)+' '+T('км');};
// The words beside the picture follow it nine times a second, on a phone four, and once more when it comes to rest: there is no time for more.
let heard=0,later=0;const PACE=matchMedia('(pointer:coarse)').matches?250:110,hide=(e,x)=>{if(e.hidden!==x)e.hidden=x;},drop=(e,y)=>{const t=y.toFixed(1)+'%';if(e.style.top!==t)e.style.top=t;};const hear=v=>{const t=performance.now();if(t-heard>=PACE){heard=t;clearTimeout(later);later=0;height(v);}else if(!later)later=setTimeout(()=>{later=0;heard=performance.now();if(active()===v)height(v);},PACE);};
// The ground of another age may be out of reach: then the page says why.
const BARRED={load:'до поверхности. Карты того времени ещё загружаются, пока видна сегодняшняя',soon:'до поверхности, она ещё готовится',melt:'до поверхности. Она расплавлена, ниже не спуститься',steam:'до поверхности. Её закрывает горячий пар, ниже не спуститься',cloud:'до поверхности. Её закрывают сплошные облака, ниже не спуститься',grow:'до поверхности. Планета в это время не целая, ниже не спуститься'};
let lift=null;                              // the words of the height, for another language
// Beside a place of an own planet the number counts from the lake of its cave, or from the bed; at the edge of the abyss from the edge.
const denned=(g,m)=>!g||!/^(kelp|garden|deep|vents|abyss)$/.test(g.kind)?m<0?'под землёй':'до земли':m<0&&g.kind==='abyss'?'ниже края':'до дна',depthless=(g,m)=>g&&/^(kelp|garden|deep|vents)$/.test(g.kind)?Math.max(m,0):m;      // a hollow of the bed goes a little under its middle
function height(v){
  const s=v.state(),h=s.altitude;if(v.flying)sign(s,false);if(!isFinite(h)||v.flying)return;const R=body(),far=Math.max(R*2.2,v.far||0);
  const aboard=v.view&&v.view.aboard,ship=aboard&&!aboard.coming&&aboard.metres>0,hollow=v.view&&v.view.hollow,tide=v.view&&v.view.tiding,below=v.view&&v.view.beneath,drip=v.view&&v.view.seeping,den=v.view&&v.view.grotting,sunk=v.view&&v.view.descent||hollow||tide||below||drip||den,icy=sunk&&!sunk.coming,deep=h<0&&v.view&&v.view.within,say_=window.GenesisInside&&window.GenesisInside.metres,t=(lift=()=>ship?away(aboard.metres):icy?away(Math.abs(sunk===den?depthless(v.view.grottos[den.which],den.metres):sunk.metres)):deep&&!deep.coming&&say_?say_(deep.depthM):away(Math.abs(h)+(now.galaxy?now.radiusKm*250:0)))();if(t!==shown)$('#high b').textContent=shown=t;
  const on=ground(now),giant=on.kind==='planet'&&(on.gassy||on.radiusKm>20000&&!on.atlas&&!on.cat),craft=now.kind==='craft'&&!now.swarm&&!now.tiny||!!s.craft&&!/^(flight|train)-/.test(s.craft),q=ship?(aboard.crawler?'до трапа':'до ворот ангара'):icy?(sunk===tide?'над океаном':sunk===below?'над озером подо льдом':sunk===drip?'над озером в скале':sunk===den?denned(v.view.grottos[den.which],den.metres):hollow?sunk.metres<0?'под землёй':'до земли':sunk.metres<0?'подо льдом':'над ледником'):s.rings?'до колец':craft&&h>=0?'до аппарата':giant?(h<0?'глубина под облаками':'до облаков'):h<0?(v.view&&v.view.within?'глубина':'глубина под водой'):craft?'до аппарата':now.kind==='belt'?now.solar==='oort-cloud'||now.solar==='zodiacal-light'?'до Солнца':'до середины пояса':now.kind==='hole'?'до горизонта':now.deep?'до середины':BARRED[v.view&&(h<R*.6||v.view.barred==='load')&&v.view.barred]||'до поверхности';   // what the number measures
  if(q!==what){what=q;$('#high small').textContent=T(q);$('#high small').classList.toggle('why',q.length>20);}
  const wave=v.view&&v.view.wave,sea=wave&&wave.up>5&&!deep?away(Math.max(h+wave.up,0)):'',n=sea||(s.cloudPace>=10?+s.cloudPace.toPrecision(2):0);if(n!==pace){pace=n;$('#high .pace').textContent=sea?T('{n} над уровнем моря',{n:sea}):n?T('облака ускорены в {n} раз',{n:fmt(n)}):'';}      // on a giant wave the number above counts from its water      // seen from orbit the wind of the clouds is hurried: say how much
  level=clamp((Math.log(far)-Math.log(Math.max(h,1.5)))/(Math.log(far)-Math.log(1.5)),0,1);if(s.level!=null)level=s.level;drop($('#rod i'),100-100*level);
  for(const e of rodMarks)hide(e,s.level!=null||!!now.deep||giant&&h<0),drop(e,100-100*clamp((Math.log(far)-Math.log(Math.min(far,+e.dataset.km)))/(Math.log(far)-Math.log(1.5)),0,1));
  where(s,h);
  const off=now.atlas&&now.set==='far';hide($('#how'),!off||/hypothetical/.test(now.id));const alive=off&&!s.orbit&&h>-200&&h<3e3&&/plants|animals/.test(now.atlas.stage),built=!alive&&h<R*4&&!!(v.view&&v.view.built)&&s.body===ground(now).id&&v.view.built(s.lat,s.lon);      // nobody has seen life there; or no spacecraft came near this place
  if(alive||built){const t=T(alive?'Облик условный: жизнь здесь не обнаружена':'Здесь поверхность достроена: вблизи это место не снимали');if($('#guess').textContent!==t)$('#guess').textContent=t;}hide($('#guess'),!alive&&!built);
  const near=!reading&&(!!(v.view&&(v.view.falling||v.view.within||ship||icy))||(!s.orbit||now.nebula)&&h<R*1.1||!!descent&&now.kind!=='craft'&&!v.flying);if(box.classList.contains('near')!==near){box.classList.toggle('near',near);homeward();}box.classList.toggle('within',!!(v.view&&v.view.within&&!v.view.within.coming));if(now.film&&box.classList.contains('enclosed')&&!aboard&&!icy){say(story='');for(const x of spots.querySelectorAll('[data-film]'))x.setAttribute('aria-pressed','false');}      // the words of a room stay in it
  box.classList.toggle('enclosed',!!(ship||icy&&(sunk.metres<0||sunk===drip)));hide($('#home'),!(near||descent&&!reading)||!!(v.view&&(v.view.falling||v.view.within||ship||icy&&sunk!==tide)));locate(s,near);sign(s,near);
}
// Down there the picture alone does not tell which world it is: its name stands at the top all the way, under water and inside too. A craft or a chosen place
// goes by its own name, with the world under it.
const plaque=$('#where');let calling='';
function sign(s,near){
  // Inside another galaxy the picture does not tell whose stars these are, near a body or between them.
  const isle=isles&&scene&&active()===scene&&scene.view.island;if(!near&&isle&&now.id!==isle.id){hide(plaque,false);const a=isles.title(isle),key='isle|'+a;if(key!==calling){calling=key;plaque.querySelector('b').textContent=a;plaque.querySelector('small').textContent=T('Вы в этой галактике');plaque.querySelector('img').hidden=true;}return;}
  hide(plaque,!near);if(!near)return;
  const w=ground(now),p=w.id==='earth'&&window.GenesisPlaces&&GenesisPlaces.atlas&&GenesisPlaces.atlas.shown,by=p&&p.at&&isFinite(s.lat)&&Math.hypot(p.at.lat-s.lat,(((p.at.lon-s.lon+540)%360)-180)*Math.cos(s.lat*Math.PI/180))<3?p:null,home=now.kind==='craft'?ground(up(now)||host):w;
  // A world whose second line is its warmth: down there it is that of the place, the number of the thermometer itself.
  const heat=w.mild&&w.sub&&window.GenesisThermometer&&GenesisThermometer.site,own=heat?heat.text||(w.sub+' '+T('в среднем по планете')):w.sub||'';
  const a=by?T(by.name):now.title,b=by||now!==home?home.title:own,key=a+'|'+b+'|'+home.id;
  if(key!==calling){calling=key;plaque.querySelector('b').textContent=a;const m=plaque.querySelector('small');m.textContent=b===a?'':b;if(b===own&&(w.invented||w.moonlet)&&m.scrollWidth>m.clientWidth)m.textContent=T('смоделировано').replace(/^./,c=>c.toUpperCase());const i=plaque.querySelector('img');i.hidden=!home.thumb;if(home.thumb)i.src=home.thumb;}
  if(slim()){const d=$('.daytime'),r=d&&!d.hidden&&!box.classList.contains('hours')&&!box.classList.contains('low')?d.offsetLeft+d.offsetWidth+6:0,x=r?r+'px':'';if(plaque.dataset.x!==x){plaque.dataset.x=x;plaque.style.setProperty('--after',x||'var(--l)');}}
}
// Craft fly where they are now: how fresh their orbits are, and a button that runs the time ahead
const clockBox=$('#clock');
function clock(t=scene&&scene.timing){const e=clockBox;box2();e.hidden=!t||!t.text;if(e.hidden)return;spots.hidden=false;letter(e.firstElementChild,t.text);}
// A small globe with the place under the camera (here.js); a press goes back up over it. It lives on the page, whatever draws the world.
let here=null,hereOf='',hereMap=null;
function locate(s,near){
  const e=$('#here'),w=now.tiny?ground(now):now,on=near&&isFinite(s.lat)&&!s.rings&&w.kind!=='belt'&&w.kind!=='craft'&&w.set!=='holes'&&(!w.deep||w.rogue);if(e.hidden===on)e.hidden=!on;if(!on)return;
  if(!here){if(here===null){here=0;need('here.js').then(()=>{here=window.GenesisHere(e);hereOf='';}).catch(x=>console.warn(x));}return;}
  // What has no files on the server the scene has made itself; its map may come after the planet, or be another one when an age or a slider changes it.
  const q=scene&&active()===scene&&scene.view.chart&&s.body?scene.view.chart(s.body):null,v=((raw.find(b=>b.id===w.id)||{}).view)||{},own=q&&!w.face&&(q.files&&q.files.ready||!w.maps&&!v.type)?q:null;
  if(hereOf!==w.id+(w.face||'')||hereMap!==(own&&own.of)){hereOf=w.id+(w.face||'');hereMap=own&&own.of;here.show(own?{scene:own}:w.face?{map:w.face}:w.maps?{globe:w.maps}:v.type==='globe'?{globe:`solar/${w.id}/globe/`}:v.type==='rock'&&v.map!==false||v.type==='giant'?{map:`solar/${w.id}/color.jpg`}:{});e.title=T('Подняться на орбиту над этим местом');e.setAttribute('aria-label',e.title);}
  here.move(s);
}
$('#here').addEventListener('click',()=>{const v=active();if(!v)return;v.rise?v.rise(true):v.home();if(v.wake)v.wake();});
// The place under the camera, and a link that opens the same view
const degrees=(x,a,b,n)=>T(x<0?b:a,{x:fmt(Math.abs(x),n).replace(/^(\d+)$/,'$1')});let spot='',told=0;
const tall=m=>m>=1e3?fmt(m/1e3,m>=1e4?0:1)+' '+T('км'):m>=1?fmt(m,m>=10?0:1)+' '+T('м'):fmt(m*100,0)+' '+T('см');
// The plate is as wide as the longest place needs, digits as zeros: it does not breathe while the camera flies over 9°, 10° and 100°.
// What follows « · » is the height or the sea: a line of its own where the screen is narrow.
const lines=(e,t)=>{const k=t.indexOf(' · ');if(e.dataset.t===t)return;e.dataset.t=t;e.textContent=k<0?t:t.slice(0,k);if(k>0){const m=document.createElement('em');m.textContent=t.slice(k);e.append(m);}};
function plate(t,wide){const e=$('#spot').firstChild;if(e.dataset.wide!==wide){e.dataset.wide=wide;e.replaceChildren(document.createElement('span'),...wide.split('\n').map(x=>{const i=document.createElement('i');i.setAttribute('aria-hidden',true);lines(i,x);return i;}));}lines(e.firstChild,t);}
function where(s,h){
  const e=$('#spot'),on=!s.orbit&&isFinite(s.lat)&&now.kind!=='belt'&&now.set!=='holes'&&(!now.deep||now.rogue)&&(now.kind!=='craft'||now.tiny);if(e.hidden===on)e.hidden=!on;if(!on||told)return;const n=clamp(Math.ceil(Math.log10(1.1e5/Math.max(s.distance||h,1)))+2,1,6),lon=((s.lon+540)%360)-180;
  // The height of the place, not of the camera (that one stands at the scale). Over the sea there is no height: its depth where the scene knows it. Places below the level of the sea come as 0 too: nothing is said there.
  const whole=m=>T('{x} м',{x:fmt(Math.round(m),0)}),near=now.id==='earth'&&s.ground!=null&&s.distance<2e5,wet=near&&s.sea,deep=s.bed!=null&&s.bed<=-1?-s.bed:0;
  const sea=!near||!wet&&s.ground<.5?'':' · '+(wet?deep?T('море, глубина {h}',{h:whole(deep)}):T('море'):T('высота места {h}',{h:whole(s.ground)}));
  const t=degrees(s.lat,'{x}° с. ш.','{x}° ю. ш.',n)+' '+degrees(lon,'{x}° в. д.','{x}° з. д.',n);if(t+sea!==spot){spot=t+sea;const all=[];for(const a of [88,-88])for(const b of [188,-188])all.push((degrees(a,'{x}° с. ш.','{x}° ю. ш.',n)+' '+degrees(b,'{x}° в. д.','{x}° з. д.',n)+sea).replace(/\d/g,'0'));plate(spot,all.join('\n'));}
}
const link=()=>{const u=new URL(location.href),h=standing?standing.hash:spell(sight());u.search='';if(h)u.hash=h;return u.href;};
// The address of the page follows the camera (address.js). It is written when the camera has come to rest, in place of the last one: the arrow of the
// browser does not walk through every turn, and Safari allows a hundred such calls in half a minute. A world nobody has turned keeps its short name.
const Address=window.GenesisAddress;let standing=null,moved=false,rest=null,last=null,written=null,wrote=0;      // standing: a link whose place is on its way to the screen
const sight=()=>scene&&active()===scene&&landed&&landed===ground(now)&&now.kind!=='belt'&&now.id!=='my-star'?Address.look(scene,ground(now).id):null;
const spell=p=>p&&(now.set==='mine'?(q=>q&&'#'+q)(forge.at(now.id,p)):'#'+Address.write(p.craft?now.id:ground(now).id,p));
const own=w=>w.set==='mine'&&forge&&forge.at(w.id,null)||w.id;      // a system somebody has put together lies in its address whole: whoever gets it opens the same
/// The system has changed under the same camera: so does the address.
function recode(){if(!now||now.set!=='mine'||reading||standing||telling_())return;const h=location.hash.includes('@')&&spell(sight())||where2();if(h!==location.hash)try{history.replaceState(null,'',h);}catch(e){console.warn(e);}}
for(const n of ['pointerdown','wheel','keydown'])addEventListener(n,()=>{moved=true;if(standing&&sky.classList.contains('on'))standing=null;},{capture:true,passive:true});      // a hand on the picture has its way
setInterval(()=>{
  if(document.hidden||reading||standing||!landed||telling_())return;const p=sight(),quiet=Address.same(p,last),t=performance.now();last=p;if(!p||p.craft&&(now.kind!=='craft'||now.group))return;
  if(!moved){rest=p;return;}if(!quiet&&!(p.way==='r'&&t-wrote>5e3)||Address.same(p,written)&&location.hash.includes('@'))return;      // among the blocks of a ring nothing ever stands
  const h=Address.same(p,rest)?where2():spell(p);written=p;wrote=t;if(h===location.hash||h===location.pathname+location.search&&!location.hash)return;
  try{history.replaceState(null,'',h);if(descent&&descent.steps===history.length)descent.hash=location.hash;}catch(e){console.warn(e);}
},400);
const shares=()=>$('#spot').dataset.share=T('Поделиться');shares();T.onchange(shares);
$('#spot').addEventListener('click',async()=>{const e=$('#spot'),url=now.set==='mine'?new URL('#'+await forge.address(now.id,standing&&standing.place||sight()),location.href.replace(/[?#].*/,'')).href:link(),text=spot+'\n'+url;if(navigator.share&&matchMedia('(pointer:coarse)').matches)try{await navigator.share({title:T(ground(now).title),text:spot,url});return;}catch(x){if(x.name==='AbortError')return;}try{await navigator.clipboard.writeText(text);}catch(_){const a=document.createElement('textarea');a.value=text;document.body.append(a);a.select();document.execCommand('copy');a.remove();}
  plate(T('Ссылка скопирована'),e.firstChild.dataset.wide||'');e.classList.add('done');clearTimeout(told);told=setTimeout(()=>{told=0;spot='';e.classList.remove('done');const v=active();if(v)height(v);},1600);});
let arrive=null;                            // the view a link asks for, taken once its world is there
const rodMarks=[...document.querySelectorAll('#rod span')];
let stage='';
let broad=0;const wide=(w,au)=>{if(w===now&&landed===w&&scene)scene.wide(w,au);else{broad=au;if(w===now)land(w);else choose(w);}};      // a level of nest.js: the star in its middle and how far around it one has to see
async function land(w){
  const at=ground(w);if(stage===at.id&&active()&&sky.classList.contains('on')){mark(w);if(w.card){approach(w);return;}const c=window.GenesisCraft&&window.GenesisCraft.fleet;if(c&&c.shown)c.close();if(w.group)return;const v=active();if(v.rise)v.rise();else if(v.home)v.home();return;}
  stage=at.id;await bring(at);if(now!==w&&ground(now)!==at)return;company(now);mark(now);if(now.card)approach(now);}
async function approach(w){                  // the card of a craft and the flight to it, once its body has its craft
  for(let i=0;i<100&&now===w;i++){const c=window.GenesisCraft;if(c&&c.fleet&&landed===ground(w)){if(!c.fleet.shown||c.fleet.shown.id!==w.card)c.card(w.card);return;}await new Promise(ok=>setTimeout(ok,100));}
}
function mark(w){if(!scene)return;kinds();clock();}
// Blocks that live inside the chosen world (craft around it, the lunar demo) listen on window:
// 'genesis:leave' before a world is replaced, 'genesis:land' {world,view,sky,spots} when the new one is on the screen.
const tellAll=(name,detail)=>dispatchEvent(new CustomEvent(name,{detail}));
let helm=null;                              // the keys of the camera drawn over the picture (world/helm.js)
let plunge=null;                            // the fall into a black hole: two clocks and three buttons (world/fall.js)
let inner=null;                             // the way inside Enceladus and Europa: a cut of the moon and the stops (world/inside.js)
let landed=null;                            // the world the scene has come to
// The place in the Galaxy: a small map beside the planet; a press flies up to the whole Galaxy and back.
let chart=null;const plot=()=>need('galaxy.js').then(()=>{chart=chart||window.GenesisGalaxy.map($('#galaxy'),glance);if(!now)return;chart.show(now);if(now.set==='far'&&!now.ly){for(const w of worlds)if(w.set==='far')w.ly=window.GenesisGalaxy.where(w).ly;if(now.ly&&goal)gauges({...now},300);}}).catch(e=>console.warn(e));
const sited=w=>{const on=w.set!=='mine'&&!w.invented;$('#galaxy').hidden=!on;if(on)plot();};      // an invented world has no place in the Galaxy
function glance(){if(!scene||flat(now))return;if(scene.state().galaxy>.5)scene.home();else scene.view.go({distance:1.2e21,fly:true});}
// The scene did not start or has stopped: say so and why, never swap the viewer in silence. The reason stays in localStorage, 'genesis-scene-error'.
function halt(e,lost){
  GENESIS_HALT(e,scene||lost?'':T('Живой вид не запустился'),false,lost);
}
// One scene: the camera flies from where it is, nothing is swapped. The name of the body in the scene is the world's id.
// The first picture is a photograph of the world in its place: it stays until the scene behind it has most of its detail, or a hand or another choice wants the scene itself.
let first=false,waiting=0,pictured=null;      // pictured: the picture made from the scene itself (opening.js), which then opens on the same view
async function clear(w){const me=waiting=mine,t=performance.now();let touched=false;const hand=()=>{touched=scene.state().share>=.5;};sky.addEventListener('pointerdown',hand,true);
  // view.first: the promise of the viewer that its first picture is whole, ground, clouds and shaders. A viewer without it is asked for its share.
  const sure=scene.view.first;let whole=false;if(sure)sure.then(()=>{whole=true;},()=>{whole=true;});
  while(waiting===me&&mine===me&&!touched&&performance.now()-t<25e3){const s=scene.state();if(sure?whole:s.body===w.id&&s.share>=.95)break;await new Promise(ok=>setTimeout(ok,120));}
  // Mars stood as a black ball for its first moments: a little longer for the ground to come up, a hand does not wait.
  for(const u=performance.now();whole&&waiting===me&&mine===me&&!touched&&performance.now()-u<2000&&(performance.now()-u<400||scene.state().share<.9);)await new Promise(ok=>setTimeout(ok,80));waiting=0;sky.removeEventListener('pointerdown',hand,true);}
let raising=null;                           // the scene is being started: whoever chooses another world meanwhile waits for it
async function bring(w){
  tellAll('genesis:leave',{world:w});const me=++mine;setOut=false;box.classList.remove('near');plaque.hidden=$('#home').hidden=$('#spot').hidden=true;const place=arrive,trip=standing;arrive=null;moved=false;rest=last=written=null;
  // .31 is half of the scene's angle of view (examples/world/World.cpp, fovY).
  const paint=()=>{const v=stars.view;still.hidden=true;const own=scene&&landed===w&&scene.state().body===w.id;v.ball=own?()=>{const q=scene.state(),a=scene.view.anchor,k=q.radius/q.distance;return k<1?{x:a.x,y:a.y,radius:live.clientHeight/2*Math.tan(Math.asin(k))/Math.tan(.31)}:null;}:null;v.layout(anchor());v.show(w);sky.classList.add('on','flat');clock();height(v);$('#cap').textContent=w.caption;const far=own?scene.state().distance:0;v.follow=far?k=>scene.view.go({distance:far/k,fly:false}):null;};
  if(stars){stars.view.follow=null;stars.view.leave();}sky.classList.remove('flat');
  try{
    // The scene makes the ground of a rocky planet itself, from its numbers. The few it cannot build are only balls in their places: the camera
    // flies there, and the picture drawn from the numbers (stars.js) comes up over the ball. Opened by its address, with nothing to fly from, it is drawn at once.
    if(flat(w)&&!landed)paint();
    if(raising)await raising;if(!scene){raising=(async()=>{const open=window.GENESIS_OPENING&&GENESIS_OPENING.id===w.id?GENESIS_OPENING:null;pictured=place?null:open;if(!open){delete still.dataset.square;still.hidden=!w.still||flat(w);if(w.still)still.src=w.still;}lay();await Promise.all([need('world/world.js'),need('scene.js'),need('depths.js'),need('galaxy.js')]);
      const made=await window.GenesisScene(live,{called:n=>crowds?crowds.star(n):n,herds:S.herds,facts:()=>raw,anchor2:anchor,star:w=>w.set==='mine'?forge:w.set==='life'||w.moonlet?top(w):w.set==='films'?films.find(w.parent):stars.find(w.parent),worlds:()=>worlds,start:w.kind==='craft'?w.parent||'earth':w.kind==='belt'?'sun':w.kids||w.cat||w.set==='mine'||w.set==='life'||w.set==='films'?'sun':w.id,anchor:anchor(),onFrame:v=>{if(active()===v)hear(v);},onHover:tell,onGalaxy:async q=>{if(!isles||!await heavens())return;const w=stars.take(isles.world(q));go(w.id);},onPlace:n=>{if(n.deck)return films&&films.visit(n.deck);if(n.beast)return alien.visit(n.beast,n);const b=spots.querySelector(`[data-i="${n.at}"]`);if(b)b.click();},star2:id=>{const w=worlds.find(x=>x.id===id)||stars&&stars.find(id);return w&&w.kind==='star'&&w.id!=='sun'?{root:root(w).id,kelvin:w.toK||w.starK}:null;},title:id=>(inSight(id)||worlds.find(x=>x.id===id)||stars&&stars.find(id)||{}).title,
        onPick:async n=>{const x=n.craft||n.place?null:inSight(n.id);if(n.craft)window.GenesisCraft?window.GenesisCraft.card(n.id):go(n.id);else if(n.place)window.GenesisPlaces&&window.GenesisPlaces.open(n.id,true);else if(x)choose(x);else go(n.id);}});
      scene=made;need('world/helm.js').then(()=>{helm=helm||window.GenesisHelm.mount(box,{view:()=>scene&&scene.view,orbit:false});}).catch(e=>console.warn(e));lay();})();try{await raising;}finally{raising=null;}first=!still.hidden&&!place;}if(me!==mine)return;if(place&&!landed);else if(first&&(pictured||w.still)&&!flat(w)){first=false;clear(w).then(()=>{sky.classList.add('on');if(!still.dataset.square)still.hidden=true;else setTimeout(()=>{if(still.dataset.square)still.hidden=true;},900);});}else if(!waiting||me!==waiting){waiting=0;sky.classList.add('on');still.hidden=true;}
    if(w.sown)$('#cap').textContent=T('Рисую поверхность…');
    const hop=!!landed||me>1&&scene.view.drawn;      // chosen before the first world had come: the camera flies from what is in the picture
    const au=broad;broad=0;if(!await scene.show(w,!calm&&hop&&!place,!hop&&pictured,au)||me!==mine)return;
    if(w.sown&&!((scene.view.others||{})[w.id]||{drawn:[]}).drawn?.includes('ground'))w.flies=w.sown=false;
    landed=w;pins(w);wonders(w).catch(e=>console.warn(e));if(flat(w)){paint();if(me===mine)tellAll('genesis:land',{world:w,view:stars.view,sky,spots});return;}$('#cap').textContent=T(w.caption||'');if(place){await settle(w,place,trip);if(me!==mine)return;}height(scene);
    const extra=[S.craft&&w.solar&&'craft/craft.js',S.places&&w.id==='earth'&&'places/places.js',(w.kind==='hole'||w.id==='film-miller')&&'world/fall.js',['enceladus','europa'].includes(w.id)&&'world/inside.js'].filter(Boolean);await Promise.all(extra.map(f=>need(f).catch(e=>console.warn(e))));if((w.kind==='hole'||w.id==='film-miller')&&window.GenesisFall&&!plunge)plunge=window.GenesisFall.mount(box,{view:()=>scene&&scene.view});if(['enceladus','europa'].includes(w.id)&&window.GenesisInside&&!inner)inner=window.GenesisInside.mount(box,{view:()=>scene&&scene.view});if(me!==mine)return;tellAll('genesis:land',{world:w,view:scene,sky,spots});if(place)dress(place,trip);
  }catch(e){console.warn(e);if(flat(w)){if(me===mine){landed=w;paint();}return;}if(scene)return;halt(e);$('#lift').hidden=true;$('#about').open=true;}
}
// To the place of a link at once, without a flight. On a page just opened the picture of the world stays until the place itself is sharp.
async function settle(w,q,trip){
  const me=mine;if(w.set==='mine'){sky.classList.add('on');still.hidden=true;await forge.ready(w.id,()=>standing===trip&&me===mine);if(me!==mine||standing!==trip||q.age!=null)return;}      // its ground is drawn here first, and meanwhile it hangs there whole; to a place in the past dress() goes, after the age
  try{if(q.way||q.sun||q.own)await Address.stand(scene,q,()=>standing===trip);else scene.go({...q,hour:11,fly:false});}catch(e){console.warn(e);}      // a short link has no light of its own: that of the morning
  if(me!==mine||sky.classList.contains('on'))return;if(!still.hidden)await clear(w);if(me!==mine)return;sky.classList.add('on');if(still.dataset.square)await new Promise(ok=>setTimeout(ok,900));if(me===mine)still.hidden=true;
}
const dress=(q,trip)=>Address.dress(scene,q,()=>standing===trip).catch(e=>console.warn(e)).finally(()=>arrived(trip)),arrived=trip=>{if(standing===trip){standing=null;moved=true;}};
const active=()=>now&&flat(now)&&stars&&stars.view.shown?stars.view:scene;
// + and −: a press is a step, a held button goes on until it is let go, down through the surface of a sea and up again.
let going=0,longer=false;
$('#lift').addEventListener('pointerdown',e=>{const b=e.target.closest('[data-zoom]');longer=false;if(!b||e.button)return;try{b.setPointerCapture(e.pointerId);}catch(_){}const way=+b.dataset.zoom<1?-1:1,t0=performance.now();let last=t0,pace=0;cancelAnimationFrame(going);
  going=requestAnimationFrame(function go(t){const v=active(),dt=clamp((t-last)/1000,0,.3);last=t;if(t-t0>280&&v){longer=true;pace+=(1.5-pace)*Math.min(1,dt*5);v.zoom(Math.exp(way*pace*dt));}going=requestAnimationFrame(go);});});
for(const n of ['pointerup','pointercancel','lostpointercapture'])$('#lift').addEventListener(n,()=>{cancelAnimationFrame(going);going=0;});
$('#lift').addEventListener('contextmenu',e=>e.preventDefault());
$('#lift').addEventListener('click',e=>{const b=e.target.closest('[data-zoom]'),v=active();if(!b||!v||longer){longer=false;return;}let n=calm?1:14;const f=Math.pow(+b.dataset.zoom,1/n);(function go(){v.zoom(f);if(--n>0)requestAnimationFrame(go);})();});
{ // the rod: pull the bead down to come down
  const rod=$('#rod');let held=false,want=0,run=0,drawn=-1,at=0,until=0,taken=null,off=0;      // taken: where the rod stood when the hand took it. Near the ground the panel is laid out anew, and the hand must not mean another height for that; off: how far from the middle of the bead it was taken, or a hold of its edge alone would send the camera off
  // One step for each picture that was drawn: where the camera is, is known only from there. A page that steps more often than the scene draws would count the same way twice, run past the goal and come back.
  const step=()=>{run=0;const v=active();if(!v)return;const s=v.state(),more=()=>{if(held||performance.now()<until)run=requestAnimationFrame(step);};if(v.sink&&s.level!=null){if(Math.abs(level-want)>.002){v.sink(want);height(v);}if(held||Math.abs(level-want)>.004)run=requestAnimationFrame(step);return;}
    const now_=performance.now();if(s.frames!=null&&s.frames===drawn&&now_-at<1500)return more();const dt=clamp((now_-at)/1000,.008,.12);drawn=-1;at=now_;height(v);
    const R=body(),span=Math.log(Math.max(R*2.2,v.far||0))-Math.log(1.5),d=(level-want)*span;if(Math.abs(d)>.04){drawn=s.frames;v.zoom(Math.exp(clamp(d*(1-Math.exp(-9*dt)),-12*dt,8*dt)));more();}else if(held)more();};
  const move=e=>{const r=taken||(taken=rod.getBoundingClientRect());want=1-clamp((e.clientY-off-r.top)/r.height,0,1);until=performance.now()+3000;if(!run)run=requestAnimationFrame(step);};
  rod.addEventListener('pointerdown',e=>{held=true;taken=null;const b=$('#rod i').getBoundingClientRect(),by=e.clientY-b.top-b.height/2;off=Math.abs(by)<=b.height/2+2?by:0;rod.setPointerCapture(e.pointerId);move(e);});rod.addEventListener('pointermove',e=>{if(e.pointerType!=='touch'&&!e.buttons)held=false;if(held)move(e);});
  for(const n of ['pointerup','pointercancel','lostpointercapture'])rod.addEventListener(n,()=>{if(held)until=performance.now()+3000;held=false;});addEventListener('blur',()=>{held=false;});
}
// Down from a chapter of the atlas and back to the same chapter, by the light that was there: the button, O, Esc and the arrow of the browser.
let descent=null;const homeward=()=>{$('#home').firstChild.nodeValue=T(descent?'Вернуться в атлас':now&&now.deep?'Вернуться':'Вернуться на орбиту');};
function descend(run){
  const s=scene&&active()===scene?scene.state():null;descent={w:now,part:paper.at,sun:!!(s&&s.sun&&s.sun.real),jd:s&&scene.view.jd};const mine=descent;history.scrollRestoration='manual';tab(false);descent=mine;descent.steps=history.length;descent.hash=location.hash;homeward();run();
}
function ascend(){if(!descent||descent.going)return;descent.going=true;if(history.length===descent.steps&&location.hash===descent.hash)history.back();else if(ground(now)!==descent.w)route('#atlas/'+descent.w.id);else tab(true);}
$('#home').addEventListener('click',()=>{if(descent)return ascend();const v=active();if(v){v.rise?v.rise():v.home();if(v.wake)v.wake();}});
addEventListener('keydown',e=>{if((e.key==='Escape'||descent&&e.code==='KeyO'&&!e.repeat&&!e.ctrlKey&&!e.metaKey&&!e.altKey&&!/INPUT|TEXTAREA|SELECT/.test(e.target.tagName))&&!$('#home').hidden)$('#home').click();});

// ---- places and satellites: where to look on this body --------------------------------
const spots=$('#spots'),CRAFT=[[null,'Все спутники'],[[1],'Starlink'],[[2],'Навигация'],[[3],'Геостационарные'],[[0],'Другие действующие'],[[4],'Отключённые'],[[5],'Ступени ракет'],[[6],'Обломки']];
let story='',kind=0;
// Which satellites the points show, while the box on the arc lets them be seen.
const sorts=document.createElement('div');sorts.className='kinds';
function kinds(){const v=active(),on=!!now&&ground(now).id==='earth'&&crafts.on;if(!on)kind=0;sorts.hidden=!on;if(on){spots.append(sorts);spots.hidden=false;sorts.innerHTML=CRAFT.map((c,i)=>`<button type="button" data-kind="${i}" aria-pressed="${i===kind}">${esc(T(c[1]))}</button>`).join('');}if(v&&v.filter)v.filter(CRAFT[kind][0]);}
addEventListener('genesis:satellites',kinds);
// The same places stand in the picture; those of the Earth have marks of their own.
const pins=w=>{if(scene&&scene.places)scene.places(w.id,w.living&&alien?alien.pins(w):w.id==='earth'||w.swarm?[]:(w.highlights||[]).map((h,at)=>({at,title:h.title,lat:h.mark?h.mark[0]:h.lat,lon:h.mark?h.mark[1]:h.lon})).filter(h=>h.lat!=null));};
// A planet made from its numbers has places nobody has listed: the ground itself tells where they are (examples/planet/Vistas.h). One of a kind.
const VISTAS={towers:["Каменный лес","Башни известняка вдоль реки: дожди растворили всё, кроме самых прочных. На Земле так стоит Гуйлинь."],
  bay:["Залив каменных островов","Море затопило известняковые башни, и над водой остались вершины. На Земле это бухта Халонг."],
  buttes:["Столовые горы","Остатки древнего плато: твёрдая плита сверху бережёт стены от разрушения. На Земле это Долина монументов."],
  canyon:["Большой каньон","Река прорезала слои породы, и стены спускаются к ней ступенями. На Земле это Гранд-Каньон."],
  loops:["Петли реки","Река врезалась в скалу, не меняя русла, и петля осталась на дне пропасти. На Земле это Подкова в Аризоне."],
  cone:["Одинокий вулкан","Вулкан стоит один посреди равнины, поэтому виден целиком. На Земле так стоит Фудзияма."],
  caldera:["Озеро в кальдере","Вулкан обрушился внутрь себя, чашу заполнила вода, посередине вырос молодой конус. На Земле это озеро Крейтер."],
  valley:["Долина отвесных стен","Ледник выпахал прямую долину, и по её сторонам остались километровые стены. На Земле это Йосемити."],
  horn:["Острый пик","Ледники точили гору с нескольких сторон, пока от неё не остался гранёный пик. На Земле это Маттерхорн."],
  hoodoos:["Каменные иглы","Край плато распался на столбы: вода расширяла трещины, а твёрдые слои держались дольше. На Земле это Брайс-Каньон."],
  stripes:["Цветные холмы","Слои глины и песка разного цвета смяло в складки и размыло. На Земле это холмы Чжанъе."],
  braids:["Река в рукавах","Река принесла больше камней, чем может унести: она бросает их в долине и расходится между ними на десятки рукавов. Такие реки есть на Аляске."],
  gate:["Закат между горами","Здесь звезда садится точно в проём между хребтами. Размер её диска следует из звезды и расстояния до неё."]};
// A lone volcano is at work, asleep or dead by the heat of the depths (examples/planet/Heat.h); the title says which, the text why.
const volcano=v=>v.heat==null?VISTAS.cone:[...v.fire?["Действующий вулкан","Планета ещё горячая: из недр идёт {x} мВт тепла на квадратный метр, у Земли 87. Поэтому вулкан извергается. Сама лава нарисована, она следует из этого расчёта."]:
  v.heat>40?["Спящий вулкан","Из недр планеты идёт {x} мВт тепла на квадратный метр, у Земли 87. Другие вулканы здесь извергаются, этот пока молчит."]:
  ["Потухший вулкан","Планета остыла: из недр идёт всего {x} мВт тепла на квадратный метр, у Земли 87. Кратер обвалился, от лавы остались старые потоки."]].map((t,i)=>i?T(t,{x:T.num(v.heat,v.heat<10?1:0)}):t);
async function wonders(w){      // four at most where creatures live: those come first, and the ball stays in sight
  const first=v=>v.kind==='gate'||v.kind==='braids'||!!v.fire;
  if(w.wonders||!scene||!scene.view.vistas)return;const soil=scene.view.soil(w.id),old=w.soil!=null;if(old?w.soil===soil:(w.highlights||[]).length)return;
  // The planet was changed since: its volcano and its canyons of before are gone, and so are their names, at once.
  w.soil=soil;if(old&&(w.highlights||[]).length){w.highlights=[];if(ground(now)===w){places(w);if(landed===w)pins(w);}}
  const kinds=new Set();let list=await scene.view.vistas(w.id,24);
  // The star must be seen as it goes down: a gap where its planet or a moon stands before it is left for another one; where there is none, no button.
  const free=v=>v.kind!=='gate'||!scene.view.free||scene.view.free(w.id,v,v.sun)>.98;
  if(list.some(v=>v.kind==='gate')&&!list.some(v=>v.kind==='gate'&&free(v)))list=await scene.view.vistas(w.id,90);
  if(w.soil!==soil)return;if(scene.view.soil(w.id)!==soil)return wonders(w);      // changed again while the places were looked for
  const gates=list.filter(v=>v.kind==='gate'&&free(v));list=list.filter(free);if(!list.length){w.soil=null;return;}
  w.highlights=list.filter(v=>VISTAS[v.kind]&&!kinds.has(v.kind)&&kinds.add(v.kind)).sort((a,b)=>first(b)-first(a)).slice(0,w.living||w.set==='films'?4:9).flatMap(v=>{const {kind,lat,lon,distance,tilt,heading,sun}=v,[title,text]=kind==='cone'?volcano(v):VISTAS[kind];return [{title,text,say:VISTAS[kind][1],lat,lon,fair:kind==='braids'?'fog':'clear',go:{lat,lon,distance,tilt,heading,...(sun?{sun}:kind==='gate'?{}:{hour:v.fire?17:10})},...(kind==='gate'?{gates}:{})},...v.lake?[{title:"Озеро лавы",text:"Плиты тёмной корки плавают по расплаву, расходятся светящимися трещинами и тонут у стен.",lat:v.lake[0],lon:v.lake[1],fair:'clear',go:{lat:v.lake[0],lon:v.lake[1],distance:v.lake[2]*2,tilt:50,heading,hour:17}}]:[]];});
  if(w.town)w.highlights.unshift(w.town);
  if(ground(now)===w){const p=$('#story'),told=p?p.textContent:'';places(w);if(told)say(told);if(landed===w)pins(w);}
}
// The settlement of its people stands first among the places of a planet (towns.js).
addEventListener('genesis:town',e=>{const {world:w,place}=e.detail,had=(w.highlights||[]).some(h=>h.town);w.town=place;if(!place&&!had)return;w.highlights=(w.highlights||[]).filter(h=>!h.town);if(place)w.highlights.unshift(place);if(ground(now)!==w)return;const p=$('#story'),told=p?p.textContent:'';places(w);if(told)say(told);if(landed===w)pins(w);});
function places(w){
  const list=(w.highlights||[]).map(h=>T(h.title));story=w.cat||w.kids||w.sun||w.rogue?w.line:'';spots.hidden=!list.length&&!story;
  spots.innerHTML=`<p id="story" aria-live="polite"></p><div class="scrolls">${list.map((t,i)=>`<button type="button" data-i="${i}" aria-pressed="false">${esc(t)}</button>`).join('')}</div>`;if(story)say(story);spots.append(clockBox);if(!clockBox.hidden)spots.hidden=false;kinds();if(w.living&&alien)alien.buttons();if(w.film&&films)films.buttons(w);
}
const polar=v=>{if(v.polar)say(story=(story?story+' ':'')+T('Сейчас здесь полярная ночь, показан летний полдень.'));};      // the light of another season is said beside the picture
const say=t=>{const p=$('#story');if(p&&p.textContent!==t)p.textContent=t;};
function tell(o){                          // what the pointer is on: a moon, an artificial satellite
  if(!o)return say(story);
  say(o.altitudeKm!=null?T('{name}: высота {h} км, оборот за {t} мин',{name:o.name,h:fmt(o.altitudeKm),t:fmt(o.periodMin)}):
    o.radiusKm&&o.periodDays?T('{name}: радиус {r} км, оборот за {t}',{name:o.name,r:near2(o.radiusKm),t:T.n(+o.periodDays.toFixed(o.periodDays<20?1:0),'день')}):o.name||'');
}
// A place that belongs to another day sets the clock of the scene; the next world brings today back.
let then=null;const back2=()=>{if(then&&scene)scene.view.time(then[0]);then=null;},soon=f=>requestAnimationFrame(()=>requestAnimationFrame(f));
// A place of an invented planet is seen in fair weather, a valley in the woods in rags of mist: asked for once the eye is there, the button of the weather shows it and gives the true one back.
const fair=h=>{const w=now,t=performance.now();(function look(){if(now!==w||performance.now()-t>40000||story!==T(h.text))return;const s=scene.state();if(s.body===w.id&&s.altitude<30000&&Math.abs(s.lat-h.lat)<.3)scene.sky(h.fair);else setTimeout(look,400);})();};
// Whoever is over a place is likely to press it: its ground is asked for then, and the camera finds it there (Course::expect).
for(const n of ['pointerover','pointerdown'])spots.addEventListener(n,e=>{const b=e.target.closest('[data-i]'),h=b&&now&&!now.swarm&&now.highlights&&now.highlights[+b.dataset.i];if(!h||h.dive||h.aside||!scene||!scene.scout||active()!==scene)return;const q=h.go||h;if(q.lat!=null)scene.scout({...q,distance:h.go?q.distance:(h.distanceKm||now.radiusKm)*1000});},{passive:true});
spots.addEventListener('click',e=>{const v=active(),k=e.target.closest('[data-kind]');if(k){kind=+k.dataset.kind;kinds();return;}const b=e.target.closest('[data-i]');if(!b||!v)return;
  const was=b.getAttribute('aria-pressed')==='true';for(const x of spots.querySelectorAll('[data-i],[data-film]'))x.setAttribute('aria-pressed',x===b);
  if(now.swarm){v.filter(CRAFT[+b.dataset.i][0]);if(!$('#home').hidden)v.rise?v.rise():v.home();return;}
  const h=now.highlights[+b.dataset.i];if(h.gates){const g=h.gates.find(g=>!scene.view.free||scene.view.free(now.id,g,g.sun)>.98);if(g){const {lat,lon,distance,tilt,heading,sun}=g;h.lat=lat;h.lon=lon;h.go={lat,lon,distance,tilt,heading,...(sun?{sun}:{})};}}      // moons have gone on since the list was made
  if(v.maybe)v.maybe(!!h.maybe&&!was);if(h.maybe&&was){b.setAttribute('aria-pressed','false');say(story='');return;}      // what is not confirmed is drawn only while it is chosen
  say(story=T(h.text));
  if(h.jd&&scene&&v===scene){then??=[scene.view.jd,now.id];scene.view.time(h.jd);}else back2();      // another moment: a comet beside the Sun
  if(h.aside)soon(()=>{const s=scene.state().sun;v.go({lat:12,lon:s?s.lon+100:0,distance:h.go.distance});});      // from the side, so that the tail lies across the picture
  else if(h.dive&&v.dive)v.dive();else if(h.go){v.go(h.go);if(h.fair)fair(h);}else if(h.lat!=null)v.go({lat:h.lat,lon:h.lon,distance:(h.distanceKm||now.radiusKm)*1000,hour:11});
  if(!h.go)polar(v);
  else if(now.kind==='star'){let n=36;(function out(){v.zoom(1.13);if(--n>0)requestAnimationFrame(out);})();}});

// ---- instruments -----------------------------------------------------------------
const starRGB=k=>GenesisStar.colour(k).map(c=>Math.round(255*c)),inSky=w=>GenesisStar.size(w.starL,w.starK,w.au)/GenesisStar.size(1,5772,1);   // atlas/star.js: the card and the planet's sky show one star
function pen(id){const c=$('#'+id);if(!c)return null;const d=Math.min(2,devicePixelRatio||1),w=c.clientWidth,h=c.clientHeight;if(!w||!h)return null;if(c.width!==Math.round(w*d)||c.height!==Math.round(h*d)){c.width=Math.round(w*d);c.height=Math.round(h*d);}
  const g=c.getContext('2d');g.setTransform(d,0,0,d,0,0);g.clearRect(0,0,w,h);g.font='400 12px Geologica,sans-serif';return {g,w,h};}
const thumbs={};const thumb=u=>{if(!thumbs[u]){thumbs[u]=new Image();thumbs[u].onload=()=>paint();thumbs[u].src=u;}return thumbs[u];};
const GAS={'N₂':'#6f8fe8','N2':'#6f8fe8','O₂':'#5fd0c5','O2':'#5fd0c5','CO₂':'#e59a5b','CO2':'#e59a5b','CH₄':'#c98be0','CH4':'#c98be0','H₂':'#f0d9a8','H2':'#f0d9a8','He':'#f3b7a4','Ar':'#9cb0c9','H₂O':'#8fd2ff','SO₂':'#e8d85c'};
const pic=(g,im,x,y,r)=>{if(im.complete&&im.naturalWidth)g.drawImage(im,x-r,y-r,2*r,2*r);};
const melt=(g,w,was,is)=>{const k=w.melt??1;if(k<1&&w.was){g.globalAlpha=1-k;was(w.was);g.globalAlpha=k;}is();g.globalAlpha=1;};   // the last world dissolves into the next
const face=(g,w,x,y,r)=>melt(g,w,o=>pic(g,thumb(o.thumb),x,y,r),()=>pic(g,thumb(w.thumb),x,y,r));
const sun=(g,w,x,y,r,far)=>melt(g,w,o=>GenesisStar.paint(g,x,y,r,o.starK,1,far),()=>GenesisStar.paint(g,x,y,r,w.toK||w.starK,1,far));
const draw={
  heat(w){const p=pen('i-heat');if(!p)return;const {g,w:W,h:H}=p,y=H*.5,hot=w.hot||500,pos=c=>{const v=Math.asinh(c/60),a=Math.asinh(-260/60),b=Math.asinh(hot/60);return clamp((v-a)/(b-a),0,1)*(W-12)+6;};
    const q=g.createLinearGradient(6,0,W-6,0);for(const [c,k] of [[-260,'#3a4a9e'],[-60,'#6fa7ff'],[0,'#dff0ff'],[25,'#b9e28c'],[60,'#ffd36a'],[150,'#ff8a3c'],[500,'#d8291c'],...(hot>505?[[1500,'#ff9d4a'],[6000,'#fff3d6']]:[])])q.addColorStop((pos(c)-6)/(W-12),k);
    g.lineCap='round';g.lineWidth=5;g.globalAlpha=.28;g.strokeStyle=q;g.beginPath();g.moveTo(6,y);g.lineTo(W-6,y);g.stroke();g.globalAlpha=1;
    const a=pos(w.minC??w.meanC),b=pos(w.maxC??w.meanC),m=pos(w.meanC);g.lineWidth=11;g.beginPath();g.moveTo(a,y);g.lineTo(b,y);g.stroke();
    g.fillStyle='#fff';g.beginPath();g.arc(m,y,8,0,7);g.fill();g.fillStyle='#a9b4cf';g.textAlign='center';
    const lean=Math.min(26,(pos(100)-pos(0))/2-6);for(const [c,t] of [[0,T('лёд тает')],[100,T('вода кипит')]]){const x=pos(c);g.fillRect(x-.5,y-14,1,28);g.textAlign=c?'left':'right';g.fillText(t,x+(c?-lean:lean),Math.min(y+30,H-4));}
    if(w.minC!=null&&b-a>24){g.fillStyle='#fff';g.textAlign='right';g.fillText(fmt(w.minC)+'°',Math.max(30,a-2),y-14);g.textAlign='left';g.fillText(fmt(w.maxC)+'°',Math.min(W-34,b+2),y-14);
      const l=T('холоднее всего'),m=T('жарче всего'),n=g.measureText(l).width;g.fillStyle='#a9b4cf';if(n<b-8&&H>84){g.textAlign='right';g.fillText(l,Math.max(n,a-2),y-29);g.textAlign='left';g.fillText(m,Math.min(W-g.measureText(m).width,b+2),y-29);}}},
  air(w){const p=pen('i-air');if(!p)return;const {g,w:W,h:H}=p,r=Math.min(H*.42,W*.22),x=r+6,y=H/2,l=clamp(4+4*Math.log10(1+(w.pressurePa||0)/1000),2,r*.8);
    const gs=w.gases||[];let a=-Math.PI/2;g.lineWidth=l;
    if(!gs.length||!(w.pressurePa>1e-6)){g.setLineDash([2,5]);g.lineWidth=1;g.strokeStyle='#a9b4cf';g.beginPath();g.arc(x,y,r*.8,0,7);g.stroke();g.setLineDash([]);}
    else for(const [n,q] of gs){const s=q/gs.reduce((k,x)=>k+x[1],0);g.strokeStyle=GAS[n]||'#9cb0c9';g.beginPath();g.arc(x,y,r-l/2,a,a+Math.max(.04,s*2*Math.PI)-(s<.98?.03:0));g.stroke();a+=s*2*Math.PI;}
    g.textAlign='left';const row=Math.min(19,(H-14)/2);gs.slice(0,row<12?1:3).forEach(([n,s],i)=>{if(!s)return;const yy=y+3+(row<12?0:i-1)*row;g.fillStyle=GAS[n]||'#9cb0c9';g.beginPath();g.arc(x+r+14,yy-4,4,0,7);g.fill();g.fillStyle='#e4e9f5';g.fillText(`${n} ${s<.001?T('следы'):fmt(s*100,s<.1?1:0)+' %'}`,x+r+24,yy);});},
  jump(w,t){const p=pen('i-jump');if(!p||!w.gravity)return;const {g,w:W,h:H}=p,v=2.97,G=9.81*w.gravity,top=v*v/2/G,earth=.45,tall=Math.max(.7,top*1.1),r=clamp(H*.13,8,14),k=Math.max(1,H-10-2*r)/tall,y0=H-6;
    const air=2*v/G,u=calm?air/2:(bounce%1)*(air+.5),h=u<air?v*u-G*u*u/2:0,X=W*.3;
    g.fillStyle='#ffffff30';g.fillRect(0,y0,W,1);g.fillStyle='#a9b4cf';if(w.id!=='earth'){const e=y0-earth*k-2*r;g.textAlign='right';const er=T('на Земле');g.fillText(er,W,e+4);const q=W-g.measureText(er).width-6;g.fillRect(q-Math.min(28,q-W*.5),e,Math.min(28,q-W*.5),1);}
    g.fillStyle='#fff';g.fillRect(W*.12,y0-top*k-2*r,W*.36,1);g.fillStyle='#0008';g.beginPath();g.ellipse(X,y0+1,r*(1.2-.5*h/top),3,0,0,7);g.fill();
    const rgb=starRGB(w.starK),q=g.createRadialGradient(X-r*.4,y0-r-h*k-r*.45,r*.1,X,y0-r-h*k,r*1.05);q.addColorStop(0,`rgb(${rgb})`);q.addColorStop(.18,'#c9d0dc');q.addColorStop(.55,'#6c7686');q.addColorStop(.86,'#1d222d');q.addColorStop(1,'#475064');g.fillStyle=q;g.beginPath();g.arc(X,y0-r-h*k,r,0,7);g.fill();},
  star(w){const p=pen('i-star');if(!p||!w.au)return;const {g,w:W}=p,H=Math.max(12,p.h-20),size=inSky(w),k=Math.min((H-4)/Math.max(size,1)*.58,(W-24)/(size+1)*.66,H*.5),a=size*k/2,b=k/2,gap=Math.min(34,W*.14),x1=(W-2*a-2*b-gap)/2+a,x2=x1+a+gap+b,y=H/2;
    sun(g,w,x1,y,a,Math.min(y,x1));if(w.id!=='earth'){GenesisStar.paint(g,x2,y,b,5772,.6,Math.min(y,W-x2));
      g.fillStyle='#c5cfe4';g.textAlign='center';const l=T('отсюда'),m=T('с Земли'),d=(g.measureText(l).width+g.measureText(m).width)/2+14-(x2-x1),q=Math.max(0,d/2);g.fillText(l,Math.max(x1-q,g.measureText(l).width/2),p.h-6);g.fillText(m,Math.min(x2+q,W-g.measureText(m).width/2),p.h-6);}},
  // The orbit from above, with its true shape: the star in the focus, the nearest point on the left, the farthest on
  // the right. The planet starts where it is today and keeps Kepler's pace, faster near the star.
  orbit(w,t){const p=pen('i-orbit');if(!p||!w.au)return;const {g,w:W}=p,H=Math.max(12,p.h-20),L=w.starL||1,T0=clamp(w.starK||5772,2600,7200)-5780,S0=(a,b,c,d,e)=>a+T0*(b+T0*(c+T0*(d+T0*e)));
    const inn=Math.sqrt(L/S0(1.107,1.332e-4,1.58e-8,-8.308e-12,-1.931e-15)),out=Math.sqrt(L/S0(.356,6.171e-5,1.698e-9,-3.198e-12,-5.575e-16)),e=w.ecc||0,a=w.au,b=a*Math.sqrt(1-e*e),near=a*(1-e),far=a*(1+e);
    const l=Math.max(near,out),r=Math.max(far,out),k=Math.min(Math.max(8,W-26)/(l+r),Math.max(8,H-22)/2/Math.max(b,out)),x=(W-(l+r)*k)/2+l*k,y=H/2,cx=x+(far-near)/2*k;
    const spot=M=>{M%=2*Math.PI;let E=M+e*Math.sin(M);for(let i=0;i<9;i++)E-=(E-e*Math.sin(E)-M)/(1-e*Math.cos(E));return [x-a*(Math.cos(E)-e)*k,y+b*Math.sin(E)*k];};
    if(w.starL!==null){g.fillStyle='#7fd8a72e';g.beginPath();g.arc(x,y,out*k,0,2*Math.PI);g.closePath();g.moveTo(x+inn*k,y);g.arc(x,y,inn*k,0,2*Math.PI);g.fill('evenodd');}   // a star of unknown light has no such ring
    g.strokeStyle='#ffffff8c';g.lineWidth=1;g.beginPath();g.ellipse(cx,y,a*k,b*k,0,0,7);g.stroke();
    if(w.M0!=null){const [u,v]=spot(w.M0);g.setLineDash([2,3]);g.beginPath();g.arc(u,v,11,0,7);g.stroke();g.setLineDash([]);}
    const sr=clamp(Math.sqrt(L)*4+3,4,9);sun(g,w,x,y,sr);
    const [u,v]=spot((w.M0||0)+(calm?0:t*.35));face(g,w,u,v,9);
    const d=au=>{const m=au*149.5979;return m>=1000?T('{n} млрд км',{n:near2(m/1000)}):T('{n} млн км',{n:fmt(m,m<10?1:0)});};g.fillStyle='#c5cfe4';
    if(w.guess){g.textAlign='center';g.fillText(d(a),W/2,p.h-6);}
    else{g.fillStyle='#fff';g.fillRect(x-near*k-1.5,y-1.5,3,3);g.fillRect(x+far*k-1.5,y-1.5,3,3);g.fillStyle='#c5cfe4';g.textAlign='left';g.fillText(d(near),0,p.h-6);g.textAlign='right';g.fillText(d(far),W,p.h-6);}},
  size(w){const p=pen('i-size');if(!p||!w.radiusKm)return;const {g,w:W,h:H}=p,q=w.radiusKm/(w.kids?SUN_KM:6371),k=Math.min((H-4)/2/Math.max(1,q),(W-14)/2/(1+q)),a=q*k,b=k,x1=(W-2*a-2*b-12)/2+a,x2=x1+a+12+b,base=(H+2*Math.max(a,b))/2,e=thumb('atlas/earth/globe/thumb.webp');
    if(w.kids){GenesisStar.paint(g,x1,base-a,Math.max(a,1),w.toK||w.starK,.25);GenesisStar.paint(g,x2,base-b,Math.max(b,1),5772,.25);return;}
    face(g,w,x1,base-a,a/.92);if(w.id!=='earth')pic(g,e,x2,base-b,b/.92);},
  // The classes from hot to cool, each in its own colour; the star stands among them.
  klass(w){const p=pen('i-klass');if(!p||!w.cls)return;const {g,w:W,h:H}=p,me=w.cls.letter,row=/[OBAFGKM]/.test(me)&&me.length<2?[...'OBAFGKM']:/[LTY]/.test(me)?[...'GKMLTY']:[me],d=Math.min(30,(W-40)/Math.max(1,row.length-1)),x0=Math.max(19,d/2+2),y=H/2;g.textAlign='center';g.textBaseline='middle';
    row.forEach((l,i)=>{const on=l===me,x=x0+i*d,r=on?Math.min(15,d*.62):d*.3;g.fillStyle=GenesisStar.tint(l);g.globalAlpha=on?1:.45;g.beginPath();g.arc(x,y,r,0,7);g.fill();g.globalAlpha=1;if(on){g.strokeStyle='#fff';g.lineWidth=1.5;g.beginPath();g.arc(x,y,r+3,0,7);g.stroke();g.fillStyle='#10131c';g.font='600 13px Geologica,sans-serif';g.fillText(l,x,y+1);}});g.textBaseline='alphabetic';},
  // The Earth on the left, the world as far away as it is today; the bright stretch is where it can be. The spark is its light on the way to us.
  away(w,t){const p=pen('i-away');if(!p)return;const {g,w:W,h:H}=p,r=clamp(H*.13,8,13),y=Math.max(r+4,H*.44),x0=r,x1=W-r-2,far=w.set!=='solar',at=km=>x0+(x1-x0)*km/w.farKm,x=far?x1:at(w.awayKm),e=thumb('atlas/earth/globe/thumb.webp');
    g.fillStyle='#ffffff40';g.fillRect(x0,y-.5,(far?x1:at(w.farKm))-x0,1);
    if(!far){const a=at(w.nearKm),b=at(w.farKm);g.fillStyle='#ffffffb0';g.fillRect(a,y-1.5,Math.max(3,b-a),3);g.fillStyle='#c5cfe4';const f=span2(w.farKm),m=g.measureText(f).width;let n=span2(w.nearKm);if(g.measureText(n).width+m+12>W)n=n.replace(/[^\d.,\s].*$/,'').trim();const l=g.measureText(n).width,q=clamp(a-l/2,0,Math.max(0,W-m-12-l)),ty=Math.min(H-4,y+r+20);
      g.fillRect(a-.5,y-5,1,10);g.fillRect(b-.5,y-5,1,10);g.textAlign='left';g.fillText(n,q,ty);g.textAlign='right';g.fillText(f,W,ty);}
    if(!calm){const u=1-t/2.6%1,sx=x0+(x-x0)*u,tail=Math.min(26,x-sx),q=g.createLinearGradient(sx,0,sx+tail+.1,0);q.addColorStop(0,'#fff');q.addColorStop(1,'#fff0');g.fillStyle=q;g.fillRect(sx,y-1,tail,2);}
    pic(g,e,x0,y,r/.92);if(far&&w.kind!=='hole'&&!w.rogue)sun(g,w,x-2,y,r*.6);else if(w.kind==='star')sun(g,w,x,y,r);else face(g,w,x,y,r*.85/.92);},
  round(w,t){const p=pen('i-round'),host=worlds.find(x=>x.id===(w.around||w.parent));const orbit=w.orbitKm||w.heightKm&&host&&host.radiusKm+w.heightKm;if(!p||!host||!orbit)return;const {g,w:W,h:H}=p,q=.3,x=W/2,y=H/2,ry=Math.max(3,Math.min(H/2-10,(W/2-12)*q)),rx=ry/q,R=Math.max(5,Math.min(H*.42,rx*host.radiusKm/orbit)),r=w.sizeM?10:clamp(R*w.radiusKm/host.radiusKm,3.5,11),f=t*.6+.6,px=x+rx*Math.cos(f),py=y+ry*Math.sin(f),back=Math.sin(f)<0;
    const half=(a,b)=>{g.beginPath();g.ellipse(x,y,rx,ry,0,a,b);g.stroke();};g.strokeStyle='#ffffff8c';g.lineWidth=1;
    half(Math.PI,2*Math.PI);if(back)face(g,w,px,py,r/.92);pic(g,thumb(host.thumb),x,y,R/.92);half(0,Math.PI);if(!back)face(g,w,px,py,r/.92);},
  long(w){const p=pen('i-long');if(!p||!w.sizeM)return;const {g,w:W,h:H}=p,k=Math.max(1e-4,Math.min((W-70)/w.sizeM,(H-26)/w.sizeM*1.25,(H-26)/1.8)),a=w.sizeM*k,x=W/2-20,y=H-14,m=1.8*k;   // the craft over its measure, a person beside it
    face(g,w,x,y-6-a*.4,a/2/.92);g.fillStyle='#a9b4cf';g.fillRect(x-a/2,y,a,1);g.fillRect(x-a/2,y-4,1,9);g.fillRect(x+a/2,y-4,1,9);
    const q=Math.min(W-26,x+a/2+18+m*.3);g.fillStyle='#fff';g.beginPath();g.arc(q,y-m*.91,m*.085,0,7);g.fill();g.beginPath();g.roundRect(q-m*.13,y-m*.8,m*.26,m*.42,m*.07);g.fill();g.fillRect(q-m*.1,y-m*.42,m*.085,m*.42);g.fillRect(q+m*.015,y-m*.42,m*.085,m*.42);
    g.textAlign='center';g.fillStyle='#a9b4cf';if(m<14)g.fillText(T('человек'),Math.min(q,W-28),y-m-8);},
  kids(w){const p=pen('i-kids');if(!p)return;const {g,w:W,h:H}=p,n=Math.max(1,Math.round(w.moons)),k=Math.min(W,H)/2.1/Math.sqrt(n),big=kids(w).filter(m=>!m.small);   // one dot a moon, the known faces in the middle
    for(let i=n-1;i>=0;i--){const a=i*2.39996,d=k*Math.sqrt(i+.5),x=W*.42+d*Math.cos(a),y=H/2+d*Math.sin(a),r=k*.62,im=big[i]&&thumb(big[i].thumb);if(im&&im.complete&&im.naturalWidth){const s=Math.max(r*1.5,5);g.drawImage(im,x-s,y-s,2*s,2*s);}else{g.fillStyle=i%3?'#8d97ad':'#c5cfe4';g.beginPath();g.arc(x,y,Math.min(3,r*.7),0,7);g.fill();}}},
  inside(w){const p=pen('i-inside');if(!p||!w.layers)return;const {g,w:W,h:H}=p,L=w.layers.slice().sort((a,b)=>b.toKm-a.toKm),R=Math.min(H*.94,W*.5,W-34-Math.max(...w.layers.flatMap(l=>T(l.name).match(/[^ \u3040-\u9fff：]*[\u3040-\u9fff：]|[^ \u3040-\u9fff：]+/g)).map(t=>g.measureText(t).width))),full=L[0].toKm,m=w.melt??1,x=2,y=H/2+R/2;   // a quarter cut out of the ball
    g.globalAlpha=m;const col=L.map((l,i)=>LAYER.find(c=>c[0].test(l.name))||[0,'#7a7f8e','#4d5262']);
    L.forEach((l,i)=>{const r=R*l.toKm/full,q=g.createRadialGradient(x,y,R*l.fromKm/full,x,y,r);q.addColorStop(0,col[i][1]);q.addColorStop(1,col[i][2]);g.fillStyle=q;g.beginPath();g.moveTo(x,y);g.arc(x,y,r,-Math.PI/2,0);g.closePath();g.fill();});
    g.textAlign='left';g.textBaseline='middle';const n=L.length,row=Math.min(34,(H-4)/n),lx=x+R+16;L.forEach((l,i)=>{const yy=H/2+(i-(n-1)/2)*row;g.fillStyle=col[i][1];g.beginPath();g.arc(lx,yy,4,0,7);g.fill();g.fillStyle='#e4e9f5';const lines=[''];for(const word of T(l.name).match(/[^ \u3040-\u9fff：]*[ \u3040-\u9fff：]|[^ \u3040-\u9fff：]+/g)){const at=lines.length-1;if(lines[at]&&g.measureText(lines[at]+word).width>W-lx-10)lines.push(word);else lines[at]+=word;}if(lines.length*13>row+4){lines.length=Math.max(1,Math.floor((row+4)/13));lines[lines.length-1]=lines[lines.length-1].trim()+'…';}lines.forEach((s,k)=>g.fillText(s.trim(),lx+10,yy+(k-(lines.length-1)/2)*13));});g.textBaseline='alphabetic';}
};
for(const k of ['edge','mate'])draw[k]=(w,t)=>{if(w.set!=='holes'||k==='mate'&&!w.mate&&!w.of)return;const p=pen('i-'+k);if(p)pits.draw[k](p.g,w,p.w,p.h,null,calm?.6:t);};
if(isles)isles.again=()=>paint();
for(const d of [crowds,mists,isles])for(const k in d?d.draw:{})draw[k]=w=>{if(w.deep!==d)return;const p=pen('i-'+k);if(p)d.draw[k](p.g,w,p.w,p.h);};
for(const k in visitors.draw)draw[k]=(w,t)=>{if(!w.path)return;const p=pen('i-'+k);if(p)visitors.draw[k](p.g,w,p.w,p.h,calm?.6:t);};
for(const k in strays?strays.draw:{})draw[k]=(w,t)=>{if(!w.rogue)return;const p=pen('i-'+k);if(p)strays.draw[k](p.g,w,p.w,p.h,calm?.6:t);};
draw.nest=(w,t)=>{const p=nest&&pen('i-nest');if(p&&now)nest.draw(p.g,now,p.w,p.h,t);};
for(const k in pulsars.draw)draw[k]=(w,t)=>{if(!w.neutron&&!w.beside)return;const p=pen('i-'+k);if(p)pulsars.draw[k](p.g,w,p.w,p.h,calm?.6:t);};
for(const k in odd.draw)draw[k]=(w,t)=>{if(!w.sun)return;const p=pen('i-'+k);if(p)odd.draw[k](p.g,w,p.w,p.h,calm?.6:t);};
const LAYER=[[/лёд|лед/,'#cfe6f5','#8fb6d0'],[/океан/,'#3f8fd0','#1f5a98'],[/водород|гелий/,'#e9c79a','#a9794f'],[/синтез/,'#fffbe8','#ffd98a'],[/лучистого/,'#ffc766','#f08a34'],[/конвекции/,'#f08a34','#c9471c'],[/ядро/,'#ffd9a0','#c8743a'],[/мантия/,'#c2603a','#7d3521'],[/камень/,'#a8937d','#6d5c4d'],[/кора/,'#8b8175','#5d564f']];
const span2=km=>km>=9.995e8?T('{n} млрд км',{n:near2(km/1e9)}):km>=1e6?T('{n} млн км',{n:fmt(km/1e6,km<1e7?1:0)}):T('{n} тыс. км',{n:fmt(km/1e3)});
const flash=km=>{const s=km/299792.458;return s<90?fmt(s,s<10?1:0)+' '+T('с'):s<3600?fmt(s/60)+' '+T('мин'):fmt(Math.floor(s/3600))+' '+T('ч')+(Math.round(s%3600/60)?' '+fmt(Math.min(59,Math.round(s%3600/60)))+' '+T('мин'):'');};
const share=x=>x<.995?near2(x*100)+' %':x<1.005?'100 %':'×'+near2(x);   // next to the Earth: a part of it, or so many times more
function panelOf(w){                         // what the panel says about a world; `w` may be halfway between two of them
  const giant=w.kind==='planet'&&w.radiusKm>20000&&!w.atlas&&!!w.moons,G=[],cell=(id,h,b,s,wide)=>G.push({id,h,b,s:s||'',wide});
  if(w.sizeM){                              // a craft
    cell('long',T('Размер'),fmt(w.sizeM,w.sizeM<100?1:0)+' '+T('м'),'',true);
    if(w.heightKm)cell('round',T('Оборот вокруг планеты'),fmt(w.periodDays*1440)+' '+T('мин'),T('{d} км над поверхностью',{d:fmt(w.heightKm)}));
    if(w.massKg)cell('mass',T('Масса'),fmt(w.massKg/1000,w.massKg<1e5?1:0)+' '+T('т'),T('как {n} легковых машин',{n:near2(w.massKg/1500)}));
    if(w.speedKmS)cell('fast',T('Скорость'),fmt(w.speedKmS,1)+' '+T('км/с'),fmt(w.speedKmS*3600)+' '+T('км/ч'));
    if(w.launch)cell('since',T('В космосе'),T.n(Math.floor((Date.now()-Date.parse(w.launch))/3.15576e10),'год'),new Date(w.launch+'T12:00Z').toLocaleDateString(T.locale,{day:'numeric',month:'long',year:'numeric'}));
    return G;
  }
  if(w.path)visitors.cells(w,cell);
  if(w.neutron||w.beside){pulsars.cells(w,cell);return G;}
  if(w.sun){odd.cells(w,cell);return G;}
  if(w.deep){w.deep.cells(w,cell);return G;}
  if(w.set==='holes'){pits.cells(w,cell);if(w.cls)cell('klass',T('Класс звезды'),w.cls.text,T(w.cls.name)+(w.cls.guess?', '+T('оценка'):''));return G;}
  if(w.cls)cell('klass',T('Класс звезды'),w.cls.text,T(w.cls.name));
  if(w.film){films.cells(w,cell);if(w.kids)return G;}
  if(w.kids){                               // a star with its planets
    cell('heat',T('На поверхности'),fmt(w.meanC)+' °C',w.notes.heat,true);
    cell('klass',T('Класс звезды'),w.cls.text,w.type+(w.cls.guess&&w.host?', '+T('оценка'):''));
    cell('size',T('Размер рядом с Солнцем'),share(w.radiusKm/SUN_KM),[T('Поперечник {d} км',{d:near2(2*w.radiusKm)}),w.notes.size].filter(Boolean).join(', '));
    cell('kids',T('Планеты'),fmt(w.moons),T('Те, что уже нашли'));
    if(w.starM)cell('heavy',T('Масса'),T('×{x} Солнца',{x:near2(w.starM)}),w.notes.mass);
    cell('shine',T('Светит'),T('×{x} Солнца',{x:near2(w.starL)}),w.notes.light);
    if(w.ly)cell('away',T('От Земли'),T('{n} св. лет',{n:fmt(w.ly,w.ly<10?2:w.ly<1e3?1:0)}),w.ly<1900?T('Мы видим её такой, какой она была около {y} года',{y:Math.floor(new Date().getFullYear()-w.ly)}):T('Свет оттуда идёт {t}',{t:T.n(+w.ly.toPrecision(3),'год')}));
    return G;
  }
  if(w.meanC!=null)cell('heat',giant?T('У верхушек облаков'):w.gassy?T('Температура'):T('На поверхности'),fmt(w.meanC)+' °C',w.notes?w.notes.heat:giant||w.minC==null||w.maxC-w.minC<3?'':w.set==='solar'&&!w.then?T('Белая точка: в среднем за год. Края полосы: рекорды холода и жары'):T('Белая точка: в среднем за год. Края полосы: самое холодное и самое тёплое место летом'),true);
  // The year of a moon is that of its planet; its own round has a cell of its own.
  const host=w.orbitKm&&worlds.find(x=>x.id===w.parent),year=host?host.periodDays:w.periodDays;
  if(w.au&&year)cell('orbit',T('Год'),year>800?T.n(+(year/365.25).toFixed(1),'год'):T.n(+year.toFixed(year<20?1:0),'день'),
    [w.locked?T('Одна сторона всегда к звезде'):w.dayHours?T('Сутки {t}',{t:w.dayHours>240?T.n(Math.round(w.dayHours/24),'день'):fmt(w.dayHours,1)+' '+T('ч')}):'',w.guess?T('Форма орбиты неизвестна, принят круг'):T('Слева ближе всего к звезде, справа дальше'),T('Зелёное кольцо: вода может быть жидкой')].filter(Boolean).join('. '),true);
  if(w.pressurePa!=null)cell('air',giant?T('Атмосфера'):T('Атмосферное давление'),giant?T('без дна'):w.pressurePa<1?T('почти пустота'):w.pressurePa<100?near2(w.pressurePa)+' '+T('Па'):near2(w.pressurePa/101325)+' '+T('атм'),
    giant?T('Чем глубже, тем плотнее газ, твёрдой земли нет'):w.pressurePa<1?T('Дышать нечем'):w.id==='earth'&&!w.then?T('Столько у моря'):T('На Земле у моря 1 атм'));
  if(giant)cell('kids',T('Спутники'),fmt(w.moons),w.then?T('Как сегодня, для другого времени не посчитано'):T('Одна точка: один спутник'));
  else if(w.gravity){const fly=2*w.gravity*9.81*(w.radiusKm||1e4)*1000<=9,h=.45/w.gravity;cell('jump',T('Высота прыжка'),fly?T('улетите'):h>=1?fmt(h,h<20?1:0)+' '+T('м'):fmt(h*100)+' '+T('см'),
    w.id==='earth'&&!w.was?T('Обычный человек без разбега'):fly?T('Толчок ног сильнее притяжения'):T('На Земле тот же прыжок 45 см'));}
  if(w.au&&w.kind!=='belt'&&w.starL!==null){const x=inSky(w),far=w.set==='far'||!!w.invented;cell('star',far?T('Звезда в небе'):T('Солнце в небе'),share(x),
    w.id==='earth'&&!w.was?T('Таким мы видим его с Земли'):T('Ширина диска на вид'));}
  if(w.orbitKm&&w.periodDays)cell('round',T('Оборот вокруг планеты'),T.n(+w.periodDays.toFixed(w.periodDays<20?1:0),'день'),T('{d} км до неё',{d:fmt(w.orbitKm)}));
  if(w.radiusKm)cell('size',T('Размер рядом с Землёй'),share(w.radiusKm/6371),w.id==='earth'&&!w.was?T('Поперечник {d} км',{d:fmt(12742)}):T('Поперечник {d} км',{d:near2(2*w.radiusKm)}));
  if(w.awayKm&&w.farKm&&w.id!=='earth')cell('away',T('От Земли сейчас'),span2(w.awayKm),T('Свет оттуда идёт {t}',{t:flash(w.awayKm)}));
  else if(w.ly&&w.set==='far')cell('away',T('От Земли'),T('{n} св. лет',{n:fmt(w.ly,w.ly<10?2:w.ly<1e3?1:0)}),w.ly<1900?T('Мы видим её звезду такой, какой она была около {y} года',{y:Math.floor(new Date().getFullYear()-w.ly)}):T('Свет оттуда идёт {t}',{t:T.n(+w.ly.toPrecision(3),'год')}));
  if(w.massText)cell('heavy',w.massName,w.massText,w.notes.mass);if(w.year)cell('found',T('Открыта'),String(w.year),w.found);
  if(!w.atlas&&w.layers)cell('inside',T('Внутри'),w.radiusKm?fmt(w.radiusKm)+' '+T('км'):'',w.then?T('Как сегодня, для другого времени не посчитано'):T('От центра до поверхности'));
  return G;
}
const cells=w=>{const l=panelOf(w),n=nest&&nest.cell(w);if(n)l.splice(1,0,n);return l;};
function life(w){if(w.living&&alien)return alien.card(w);const p=w.atlas;if(!p)return '';const has=p.crew&&p.crew.length;
  return `<h2>${has?w.id==='earth'?T('Кого вывела бы модель'):T('Кто мог бы здесь жить'):T('Жизнь')}</h2>${has?`<div class="crew">${p.crew.slice(0,2).map(c=>`<a href="#atlas/${esc(p.slug)}" tabindex="-1" aria-hidden="true"><img src="atlas/${esc(p.slug)}/${esc(c)}" alt=""></a>`).join('')}</div>`:`<b style="white-space:normal;font-size:19px;flex:1">${esc(STAGE(p.stage))}</b>`}${has&&w.id==='earth'?`<small>${T('Это расчёт, а не настоящие земные виды')}</small>`:''}`;}
// The panel is built once and flows from world to world: every number runs, every drawing is redrawn on the way.
const LOG=['awayKm','nearKm','farKm','ly','pressurePa','gravity','au','starL','radiusKm','orbitKm','periodDays','dayHours','hot','sizeM','massKg','speedKmS','starM'],EVEN=['ecc','meanC','minC','maxC','starK','moons'],parts={};
const panel=$('#gauges');let cur=null,from=null,goal=null,went=0,span=0,bounce=0;
const letter=(e,s)=>{s=s.replace(/(\d) (см|м|км|атм)(?![а-я])/g,'$1\u00a0$2');if(e.textContent!==s)e.textContent=s;};
function between(a,b,k){
  const w={...b,melt:k,was:a,toK:b.starK};for(const f of EVEN)if(a[f]!=null&&b[f]!=null)w[f]=a[f]+(b[f]-a[f])*k;
  for(const f of LOG)if(a[f]>0&&b[f]>0)w[f]=Math.exp(Math.log(a[f])+(Math.log(b[f])-Math.log(a[f]))*k);else if(f==='pressurePa'&&a[f]!=null&&b[f]!=null)w[f]=Math.exp(Math.log(a[f]+1e-3)*(1-k)+Math.log(b[f]+1e-3)*k);
  if(a.gases&&b.gases){const x=new Map(a.gases),y=new Map(b.gases);w.gases=[...b.gases.map(([n,s])=>[n,(x.get(n)||0)*(1-k)+s*k]),...a.gases.filter(([n])=>!y.has(n)).map(([n,s])=>[n,s*(1-k)])];}
  return w;
}
function write(w){                         // the words and numbers; only what changed touches the page
  for(const c of cells(w)){const q=parts[c.id];if(!q)continue;letter(q.h,c.h);letter(q.b,c.b);letter(q.s,c.s);}}
// On which side of the panel there is more to read (explore.css melts that edge).
const edges=()=>{const over=panel.scrollHeight-panel.clientHeight,own=over>2&&/auto|scroll/.test(getComputedStyle(panel).overflowY);panel.classList.toggle('above',own&&panel.scrollTop>4);panel.classList.toggle('below',own&&panel.scrollTop<over-4);};
panel.addEventListener('scroll',edges,{passive:true});new ResizeObserver(edges).observe(panel);
function gauges(w,ms=900){
  goal={...w,hot:(w.maxC??w.meanC)>520?6000:500,gases:(w.gases||[]).slice().sort((a,b)=>b[1]-a[1])};from=cur;went=0;span=calm||!from?0:ms;
  const list=cells(goal),isle=isles&&isles.home(w),box=panel,keep=new Set(list.map(c=>c.id));if(isles&&!isle&&isles.abroad(w))need('world/galaxies/book.js').then(()=>isles.learn(w)).then(on=>{if(on&&now&&now.id===w.id)gauges(now,0);}).catch(e=>console.warn(e));let at=0;if(isle){list.push({id:'isle',h:T('Галактика'),b:isle.title,s:T('Стоит в другой галактике, нажмите, чтобы увидеть её целиком'),wide:true});keep.add('isle');}if(box.classList.toggle('long',list.length>(isles&&w.deep===isles?7:10))&&from&&from.id!==w.id)box.scrollTop=0;
  for(const id in parts)if(id!=='life'&&id!=='ancient'&&!keep.has(id)){parts[id].e.remove();delete parts[id];}
  for(const c of list){let q=parts[c.id];if(!q){const e=document.createElement('div');e.className='gauge fresh '+c.id+(c.wide?' wide':'')+(draw[c.id]?'':' plain');e.innerHTML=`<h2></h2><b></b><canvas id="i-${c.id}" role="img"></canvas><small></small>`;const [h,b,i,s]=e.children;q=parts[c.id]={e,h,b,i,s};}
    q.i.setAttribute('aria-label',c.h+': '+c.b);if(c.id==='isle')q.e.onclick=()=>go(isle.id);if(c.id==='nest')nest.dress(q.e,now);if(box.children[at]!==q.e)box.insertBefore(q.e,box.children[at]||null);at++;}
  const html=life(goal),old=parts.life;if(!old||old.html!==html){if(old)old.e.remove();delete parts.life;if(html){const e=document.createElement('div');e.className='gauge fresh life';e.innerHTML=html;box.append(e);parts.life={e,html};}}else box.append(old.e);
  const older=goal.id==='earth'&&window.GENESIS_ANCIENT?window.GENESIS_ANCIENT.card():'',strip=parts.ancient;if(older&&!(strip&&strip.html===older)){if(strip)strip.e.remove();const e=document.createElement('div');e.className='gauge fresh wide ancient';e.innerHTML=older;parts.ancient={e,html:older};}else if(!older&&strip){strip.e.remove();delete parts.ancient;}if(older)box.prepend(parts.ancient.e);      // animals of its past, a button for each
  if(goal.living&&parts.life){parts.life.e.classList.add('wide');box.prepend(parts.life.e);}      // who lives there comes first
  let side=0,rows=0;for(const e of box.children){if(e.classList.contains('wide')){side=0;rows++;continue;}const n=e.nextElementSibling,left=side%2===0;e.classList.toggle('left',left);e.classList.toggle('alone',left&&(!n||n.classList.contains('wide')));if(left)rows++;side=left&&n&&!n.classList.contains('wide')?1:0;}
  if(rows>5&&!isle&&innerWidth>820&&!slim())box.classList.toggle('long',rows*150>box.clientHeight||list.length>10);      // six rows and more on a low screen are read by scrolling, never one over another
  if(span)cur=between(from.was?{...from,was:null}:from,goal,0);else{cur=goal;from=null;}write(cur);if(isle){const q=parts.isle,c=list.at(-1);letter(q.h,c.h);letter(q.b,c.b);letter(q.s,c.s);}edges();paint();if(!tick)tick=requestAnimationFrame(beat);
}
let t0=0,seen=true,tick=0;
function paint(t=performance.now()/1000){if(cur)for(const k in draw)try{draw[k](cur,t);}catch(e){if(!paint.told)console.warn(paint.told=e);}}   // a drawing that fails never holds up the world
function beat(ms){tick=0;if(!seen||document.hidden||!cur)return;const flow=!!from;if(calm&&!flow)return;
  if(ms-t0>(flow?15:30)&&!box.classList.contains('near')){const t=ms/1000,since=ms-t0;if(cur&&cur.gravity)bounce+=Math.min(.1,(ms-t0)/1000)/(2*2.97/9.81/cur.gravity+.5);t0=ms;
    if(flow){went+=Math.min(50,since);const x=clamp(went/span,0,1),k=x*x*(3-2*x);if(x<1)cur=between(from,goal,k);else{cur=goal;from=null;}write(cur);if(!from)edges();paint(t);}else{for(const k of ['jump','orbit','round','away','mate','day','nest'])try{draw[k](cur,t);}catch(e){}}}
  tick=requestAnimationFrame(beat);}
// Other blocks (the evolution slider) send their numbers here: dispatchEvent(new CustomEvent('genesis:world',{detail:{meanC,pressurePa,gases,…}})); no detail brings today back.
addEventListener('genesis:world',e=>{if(now&&cur)gauges({...now,...(e.detail||{})},e.detail?260:700);});
addEventListener('genesis:ancient',()=>{if(goal&&goal.id==='earth')gauges(goal,0);});
new IntersectionObserver(e=>{seen=e[e.length-1].isIntersecting;if(seen&&!tick)tick=requestAnimationFrame(beat);}).observe(panel);
document.addEventListener('visibilitychange',()=>{if(!document.hidden&&!tick)tick=requestAnimationFrame(beat);});

// ---- choice ------------------------------------------------------------------------
// A world somebody made up says so under its name and has nothing measured to tell of: no «Что измерено» there.
const made=w=>!!w.invented||w.set==='mine'||/hypothetical/.test(w.id);
const name=w=>{$('#h1').textContent=w.title;$('#stage').textContent=w.invented||w.moonlet?(w.made||T(w.kids?'Смоделированная система':w.moonlet?'Смоделированный спутник':'Смоделированный мир'))+'. '+w.line:w.line;hide($('#about'),made(w));};
function choose(w){
  if(standing&&w&&standing.id!==w.id)standing=null;if(!w||now===w)return;if(then&&then[1]!==w.id)back2();if(descent&&!descent.going&&ground(w)!==descent.w){descent=null;homeward();}const was=now&&ground(now);if(forge&&w.set!=='mine')forge.hide();if(w.group)opened.add(w.id);now=w;aboard(w);
  company(w);wheel.show(host.id);box.classList.toggle('bare',w.kind==='belt');
  const r=document.documentElement.style;r.setProperty('--star',`rgb(${starRGB(w.starK).map(c=>Math.round(c*.8+51))})`);
  name(w);
  gauges(w);if(ground(w)!==was)places(w);modes(w);sited(w);history.replaceState(null,'',where2());if(reading){sheet(w);document.title=T('Атлас')+': '+w.title;}land(w);if(w.set==='mine')forge.show(w);
}
// A chosen craft is alone in the picture, without the points round it. Beside one that flies the arcs stay: the next one is a turn away.
// Down at a planet or a moon, at a landed craft or a wreck too, they are gone until the camera goes back up.
// On a narrow screen they fold into one button.
const more=document.createElement('button');more.type='button';more.className='arcs glass';more.innerHTML='<img alt=""><span></span>';box.append(more);
function aboard(w){const on=w.kind==='craft'&&!w.group;box.classList.toggle('aboard',on);box.classList.toggle('orbiting',on&&!w.landed);box.classList.remove('dialed');more.setAttribute('aria-expanded',false);more.firstChild.src=(top(w)||w).thumb;more.lastChild.textContent=T('Планеты и спутники');crafts.alone=on;}
more.addEventListener('click',()=>{const on=box.classList.toggle('dialed');more.setAttribute('aria-expanded',on);place();if(on&&thin()&&!slim())$('#dial').scrollIntoView({block:'center',behavior:calm?'auto':'smooth'});});
function become(w){now=w;aboard(w);company(w);name(w);gauges(w);mark(w);history.replaceState(null,'',where2());}
addEventListener('genesis:card',e=>{             // a card opened from a point or from the list, or closed: the arcs follow
  const id=e.detail.id,x=id&&inSight(id);if(id){if(x&&x!==now&&x.card&&ground(x)===ground(now))become(x);else if(!x)crafts.alone=true;}else if(now&&now.card&&!e.detail.list)become(ground(now));else if(now)crafts.alone=now.kind==='craft'&&!now.group;});
// The switch between two answers for one planet
const pairOf=w=>{const e=Object.entries(MODES).find(([k,m])=>k===w.id||m[0]===w.id);return e&&worlds.some(x=>x.id===e[0])&&worlds.some(x=>x.id===e[1][0])?[[e[1][0],e[1][1]],[e[0],e[1][2]]]:null;};
function modes(w){const p=pairOf(w),e=$('#modes');e.hidden=!p;if(p)e.innerHTML=p.map(([id,t])=>`<button type="button" data-mode="${id}" aria-pressed="${id===w.id}">${esc(T(t))}</button>`).join('');}
$('#modes').addEventListener('click',e=>{const b=e.target.closest('[data-mode]');if(b)choose(worlds.find(w=>w.id===b.dataset.mode));});
function open(w){const on=root(w).id;if(set!==w.set||!wheel.has(on)){set=w.set;dealt='';lay();if(stars&&w.set==='far'&&!stars.has(root(w)))stars.reset();sets();wheel.fill(row(),on);}choose(w);}
async function go(id){
  if(id==='stars'){await heavens();id=stars?stars.lead:S.lead;}
  if(id==='life'&&S.alien||id==='films'&&S.films){const t=await(id==='life'?strange():cinema());if(!t)return false;id=t.lead;}
  if(/^(mine=|my-)/.test(id)){const f=await workshop(),q=Address.own(id);if(!f)return false;let whole=true;if(q.code)try{await f.load(q.code);}catch(e){whole=false;console.warn(e);}
    const w=whole&&worlds.find(x=>x.id===q.id)||worlds.find(x=>x.id==='my-star'),place=w.id===q.id?q.place:null;standing=arrive=null;if(!place){if(now===w)forge.show(w);else open(w);return true;}
    const trip=standing={id:w.id,hash:'#'+id,place};arrive=place;setTimeout(()=>arrived(trip),4e5);if(now===w)forge.show(w);else open(w);if(arrive&&landed===w){arrive=null;settle(w,place,trip).then(()=>dress(place,trip));}return true;}
  if(id==='satellites'){crafts.set(true);id='earth';}
  standing=arrive=null;if(id.includes('@')&&!/^mine=/.test(id)){const q=Address.read(id),hash='#'+id;id=q.id;arrive=q.place;if(arrive){const trip=standing={id,hash};setTimeout(()=>arrived(trip),9e4);}}
  if(landed&&!arrive&&scene&&scene.lift&&!inSight(id)&&(q=>!q||q.set==='far'&&!stars)(worlds.find(x=>x.id===id)))scene.lift();      // it has to be fetched first: the camera sets out all the same
  if(/^life-/.test(id)&&S.alien&&!await strange())return false;if(/^film-/.test(id)&&S.films&&!await cinema())return false;
  let w=inSight(id)||worlds.find(x=>x.id===id);if(w&&w.set==='far'&&!stars)await heavens();      // a planet of another star stands on the wheel inside its star
  w=w||S.solar&&await seek(id)||(await heavens()||{find(){}}).find(id);if(!w&&isles&&stars&&/^galaxy-/.test(id)){w=await isles.open(id).catch(e=>{console.warn(e);return null;});if(w)w=stars.take(w);}if(!w){standing=arrive=null;return false;}
  const q=arrive,trip=standing;if(w.kind==='craft'&&!w.tiny)arrive=null;open(w);      // a new world takes the place itself, on its way to the screen
  if(!q)return true;if(w.kind==='craft'&&!w.tiny)Address.round(()=>scene,q,()=>standing===trip).catch(e=>console.warn(e)).finally(()=>arrived(trip));
  else if(arrive){arrive=null;if(landed===ground(w)&&active()===scene)settle(w,q,trip).then(()=>dress(q,trip));else arrived(trip);}
  return true;}
async function seek(id){                     // a moon seen only as a point, or a craft with a card, anywhere
  if(!await known())return null;const [o]=await sheets,b=Object.keys(crewed).find(k=>crewed[k].includes(id))||Object.keys(o.hosts).find(k=>o.hosts[k].some(r=>r[0]===id)),w=worlds.find(x=>x.id===b);return w&&(await arc(top(w),w,true)).find(x=>x.id===id)||null;
}
addEventListener('genesis:slim',()=>{wheel.refit();moons.refit();lay();place();paint();});
// The wheel of the stars begins under the search, however many rows its buttons take.
const under=()=>{const e=$('#wheel');e.style.top='';if(set!=='far'||thin()||!quest.offsetHeight)return;const low=Math.min(quest.offsetTop+quest.offsetHeight-14,box.clientHeight-220);if(low>e.offsetTop)e.style.top=low+'px';};
new ResizeObserver(()=>{under();place();}).observe(quest);
new ResizeObserver(()=>{under();wheel.refit();moons.refit();lay();place();paint();}).observe(box);
// ---- two tabs: «Планеты» is the live planet alone, «Атлас» moves it aside and opens the article about it --------------
const paper=window.GenesisArticle($('#article'),{gauges:$('#gauges'),worlds,age:()=>scene&&((t,base)=>scene.age(t,base)),open:(id,leave)=>{if(leave)descend(()=>go(id));else go(id);},ring:()=>set==='far'&&stars?stars.list.slice(0,24):sorted(set),view:()=>reading&&landed&&landed===ground(now)&&!active().flying?active():null,
  dive(w,p){descend(()=>{const v=active();if(v){v.go({...p,hour:11});polar(v);}});},
  family:async w=>{const h=top(w);if(h.kids||h.set==='holes')return [h,...kids(h)];if(!h||S.solar&&h.set!=='solar')return [];const all=(S.solar&&await arc(h,h)||[]).filter(x=>!x.group&&!x.card);return w===h||w.like?all:[h,...all];},
  visit(w,i){descend(()=>{const b=spots.querySelector(`[data-i="${i}"]`);if(b)b.click();});},
  onpick(w,id){history.replaceState(null,'','#atlas/'+w.id+'/'+id);}});
const sheet=(w,species,part)=>{if(w.moonlet){paper.leave();paper.shelf(w);window.GenesisInvented.paper($('#article'),w,up(w));}else if(w.invented){paper.leave();paper.shelf(w);(w.film?films:alien).paper($('#article'),w);}else if(w.rogue){paper.leave();paper.shelf(w);strays.paper($('#article'),w);}else if(w.cat||w.kids||w.sun){paper.leave();paper.shelf(w);stars.paper($('#article'),w);}else paper.show(w,species,part);};
const telling_=()=>!!(window.GenesisUniverse&&GenesisUniverse.on);
const where2=()=>{if(telling_())return '#universe';if(standing&&!reading&&standing.id===now.id)return standing.hash;const id=now.group?now.parent:now.id;return reading?'#atlas/'+id:now.set==='mine'?'#'+own(now):id==='earth'?location.pathname+location.search:'#'+id;};
let sliding=0;
function slide(to){cancelAnimationFrame(sliding);const a=aside,t0=performance.now(),ms=calm?0:1100;(function step(){const u=ms?Math.min(1,(performance.now()-t0)/ms):1;aside=a+(to-a)*(u<.5?4*u*u*u:1-Math.pow(2-2*u,3)/2);lay();if(u<1)sliding=requestAnimationFrame(step);})();}
function tab(on,species,quiet){
  if(on===reading){if(on&&species)sheet(now,species);return;}reading=on;const back=on&&descent&&descent.w===now?descent:null;descent=null;homeward();
  if(on){const v=active(),c=window.GenesisCraft&&window.GenesisCraft.fleet;if(c&&c.shown)c.close();if(back){if(scene&&v===scene){if(back.jd&&scene.view.jd!==back.jd)scene.view.time(back.jd);if(back.sun)scene.shine(null);}}else if(v)v.home();box.classList.remove('near','dialed');}      // the article stands beside the whole planet, whatever was looked at
  box.classList.toggle('reading',on);for(const a of $('#tabs').children){if((a.dataset.tab==='atlas')===on)a.setAttribute('aria-current','page');else a.removeAttribute('aria-current');}
  slide(on?1:0);if(on){sheet(now,back?null:species,back&&back.part);if(!thin())$('#article').focus({preventScroll:true});}else{paper.leave();scrollTo(0,0);}
  document.title=on?T('Атлас')+': '+now.title:TITLE();place();paint();if(!quiet)history.pushState(null,'',where2());
}
const TITLE=()=>T('GENESIS: другие миры вблизи');
$('#tabs').addEventListener('click',e=>{const a=e.target.closest('[data-tab]');if(!a||e.metaKey||e.ctrlKey||e.shiftKey)return;e.preventDefault();const on=a.dataset.tab==='atlas';if(on&&now.set==='mine')open(worlds.find(w=>w.id==='earth'));      // an article is written about real planets only
  if(on&&now.kind==='craft'&&!reading){const home=up(now)||worlds.find(w=>w.id==='earth'),c=window.GenesisCraft&&window.GenesisCraft.fleet;if(c&&c.shown)c.close();choose(home);}tab(on);});   // from a craft to the page of the planet it belongs to
// Over the planet the mouse wheel moves the article: there is nothing else to scroll in this tab.
box.addEventListener('wheel',e=>{if(!reading||thin()||e.ctrlKey||$('#article').contains(e.target)||e.defaultPrevented)return;e.preventDefault();$('#article').scrollTop+=e.deltaY*(e.deltaMode?30:1);},{passive:false});
addEventListener('genesis:panel',()=>requestAnimationFrame(()=>paint()));
// A tab stays open for days while the site goes on. When one comes back to it, or every half hour, the page asks which build is out; another one is offered, with the same view, and never taken by itself.
{let asked=performance.now(),told=false;const ask=async()=>{if(told||document.hidden||!window.GENESIS_V||performance.now()-asked<6e5)return;asked=performance.now();
    if(!await newer()||told)return;told=true;
    offer('Сайт обновился. Открыть новую версию',()=>{try{const s=active()&&active().state();if(s&&!s.orbit&&isFinite(s.lat))history.replaceState(null,'',new URL(link()).hash);}catch(e){}location.reload();});};
  document.addEventListener('visibilitychange',ask);addEventListener('pageshow',e=>{if(e.persisted){asked=-1e9;ask();}});setInterval(ask,18e5);window.GENESIS_RENEW=()=>{asked=-1e9;return ask();};}
// Addresses: #mars, #mars@lat,lon,…, #atlas/mars, #atlas/mars/<species>. The blocks that stood under the first screen are in the article of the Earth now.
async function route(hash){
  let h=hash.replace(/^#/,'');try{h=decodeURIComponent(h);}catch(e){}if(h==='universe'){darken(0);if(!now)await go('earth');universe();return;}if(telling_())GenesisUniverse.close();const m=/^atlas(?:\/([^/]*)(?:\/(.+))?)?$/.exec(h),old=/^(planets|gravity|world)$/.test(h);
  if(old)return route(h==='planets'?'':'#atlas/earth');
  if(m){const id=m[1]||(now?now.id:'earth'),species=m[2];if(!await go(id))await go('earth');tab(true,species,true);history.replaceState(null,'',where2()+(species?'/'+species:''));return;}
  if(reading)tab(false,null,true);if(!h||!await go(h)){if(!now||!h)await go('earth');}
}
sets();wheel.fill(sorted(set),'earth');await route(location.hash);
if(document.fonts)document.fonts.ready.then(()=>{fits.clear();wheel.refit();moons.refit();place();paint();});
// A shared link to the lunar demo names a landing place (?site=) or a track that starts at one (?track=).
if(window.GENESIS_LUNAR)(async()=>{
  const q=window.GENESIS_LUNAR,place=q.get('site')||{boots:'A11_LM',lrv:'A17_LM',lunokhod:'Luna17',yutu:'ChangE3'}[q.get('track')];if(!place)return;
  const c=(await(await fetch('craft/moon.json')).json()).craft.find(x=>x.site===place);if(!c)return;
  for(let i=0;i<150&&!(window.GenesisCraft&&window.GenesisCraft.has(c.id));i++)await new Promise(ok=>setTimeout(ok,100));
  if(window.GenesisCraft&&now&&now.id==='moon')window.GenesisCraft.card(c.id);
})().catch(e=>console.warn(e));
addEventListener('popstate',()=>route(location.hash));addEventListener('genesis:universe',()=>history.replaceState(null,'',where2()));      // the history of the Universe has come or gone
window.GENESIS_EXPLORE={all:()=>Promise.all([S.alien&&strange(),S.films&&cinema()]),link,tab,get forge(){return forge;},get reading(){return reading;},get flight(){return scene;},get at(){return now&&(now.card||now.group?now.parent:now.id);},go,worlds,sorted,pairOf,renew(){wheel.renew();moons.renew();},again(w){if(scene&&landed===w&&now===w)scene.show(w,!calm);},get view(){return active();}};
dispatchEvent(new Event('genesis-worlds'));
T.onchange(async()=>{                      // another language: the same world, the same view, other words
  words();homeward();if(forge)forge.speak();aboard(now);if(plunge)plunge.words();if(helm)helm.words();tiny=null;dispatchEvent(new Event('genesis-worlds'));const id=now.id,w=now,h=host;sets();if(stars){stars.speak();twins();}wheel.fill(row(),h.id);host=null;
  company(now);name(w);places(w);modes(w);sited(w);if(reading){w.cat||w.kids||w.sun||w.rogue||w.invented?sheet(w):paper.speak(w);document.title=T('Атлас')+': '+w.title;}else document.title=TITLE();if(cur)gauges(w,0);
  if(w.tiny||w.swarm){full=[];const x=(await arc(h,w,true)||[]).find(m=>m.id===id);if(x&&now===w){now=x;name(x);}}company(now);
  const v=active();if(what)$('#high small').textContent=T(what);if(lift)$('#high b').textContent=shown=lift();pace=-1;if(v){height(v);$('#cap').textContent=T(now.caption||v.caption||'');}
},1);
})().catch(e=>{console.error(e);if(!document.querySelector('#sky.on'))GENESIS_HALT(e);});
