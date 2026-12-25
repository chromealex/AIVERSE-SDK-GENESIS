/* Animals of the chosen world on the main screen: a button that comes down to a herd, and names over the herds in sight.
 * The herds themselves are a layer of the planet's viewer (atlas/fauna.js); a world without animals gets no button.
 * On the Earth every press goes to the next species in the land where it lives. A planet of «Собрать свою систему» has a button for every kind its
 * numbers give: they stand under the picture once the camera has come down (forge/forge.css), when the panel with their names is out of the way. */
(()=>{
"use strict";
if(!window.T)return;
const NAMES=3,FAR=900,SHOWN=6;                      // names on the screen at once; metres to the farthest named herd; kinds of a planet of one's own named before «Ещё N»
const LOST='Никого не нашлось. Перелетите в другое место этой планеты и нажмите ещё раз.';
let at=null,turn=0,run=0,w=0,h=0,told='',who='';      // told: the words under the animals, who: the kind they are about; class past: they are of another age
const stage=()=>at&&(at.view.stage||at.view),herds=()=>{const v=stage(),w=at&&at.world;return v&&v.fauna&&!(w&&/^(craft|star|belt|ring|hole|companion)$/.test(w.kind||''))&&v.fauna.has()?v.fauna:null;};      // the view of a station belongs to the planet under it: its herds are not the station's
const layer=document.createElement('div');layer.className='herds';layer.setAttribute('aria-hidden','true');
const tags=Array.from({length:NAMES},()=>{const e=document.createElement('p');e.append(document.createElement('b'),document.createElement('i'));e.hidden=true;e.addEventListener('click',()=>{const f=herds();if(f&&f.follow&&e.beast)f.follow(e.beast);});layer.append(e);return e;});let handed=false;      // a press on a name: the camera goes along with one of that herd (follow.js)
if(window.ResizeObserver)new ResizeObserver(()=>{w=layer.clientWidth;h=layer.clientHeight;}).observe(layer);else addEventListener('resize',()=>{w=h=0;});
const call=()=>{const f=herds();return f&&f.past?T('К древним животным'):T('К животным');};
const named=()=>{const f=herds(),a=window.GENESIS_ANCIENT;return !!(f&&f.past&&a&&a.ready);};      // in the past every kind has a button of its own (ancient/ancient.js)
// The kinds of a planet of one's own, by name. The row is made anew when they change with the planet, or when the places of the page were written over it.
let asked=0,open=false,chosen=null;const own=()=>!!(at&&at.world&&at.world.set==='mine'),mark=file=>{chosen=file;if(at)for(const x of at.spots.querySelectorAll('[aria-pressed]'))x.setAttribute('aria-pressed',!!file&&x.dataset.folk===file);};
const folk=f=>f?f.kinds.filter(k=>!k.grove):[];
function people(){
  const f=herds(),list=folk(f),key=[T.code,open,...list.map(k=>k.file)].join('|');let row=at.spots.querySelector('div:not(.clock):not(.kinds)');
  if(row&&(row.dataset.folks||'')===(list.length?key:'')&&!row.querySelector('[data-folk]')===!list.length)return pool();
  if(!row){if(!list.length)return;row=document.createElement('div');at.spots.prepend(row);}for(const b of row.querySelectorAll('[data-folk],[data-folks-more]'))b.remove();row.dataset.folks=list.length?key:'';if(!list.length)return pool();
  const make=(name,text,press)=>{const b=document.createElement('button');b.type='button';b.dataset[name[0]]=name[1];b.textContent=text;b.addEventListener('click',press);return b;},left=list.length-SHOWN,few=left>1;      // one more button takes no more room than «Ещё 1»
  const some=(few&&!open?list.slice(0,SHOWN):list).map(k=>{const b=make(['folk',k.file],T(k.name),e=>seek(e.currentTarget,[k]));b.title=T(k.line||'');b.setAttribute('aria-pressed',k.file===chosen);return b;});
  if(few){const b=make(['folksMore',''],open?T('Свернуть'):T('Ещё {n}',{n:left}),()=>{open=!open;people();});b.setAttribute('aria-expanded',open);some.push(b);}
  row.prepend(...some);at.spots.hidden=false;pool();
}
function button(){                          // among the places of the world, by the age on the scale
  if(!at||at.world&&at.world.living)return;if(own())return people();const old=at.spots.querySelector('[data-herds]');if(!herds()||named()){if(old)old.remove();return;}if(old){old.textContent=call();return;}
  const b=document.createElement('button');b.type='button';b.dataset.herds='';b.textContent=call();b.addEventListener('click',visit);
  let row=at.spots.querySelector('div:not(.clock)');if(!row){row=document.createElement('div');at.spots.prepend(row);}row.append(b);at.spots.hidden=false;pool();
}
// Those in the water of an invented planet: a button of their own beside the first.
function pool(){
  if(!at||at.world&&at.world.living)return;const f=herds(),is=!!(f&&!f.past&&f.sea&&f.sea.kinds.length),old=at.spots.querySelector('[data-shoal]'),land=own()?[...at.spots.querySelectorAll('[data-folk],[data-folks-more]')].pop():at.spots.querySelector('[data-herds]');if(!is){if(old)old.remove();return;}if(old){const t=T('К морским животным');if(old.textContent!==t)old.textContent=t;return;}if(!land)return;
  const b=document.createElement('button');b.type='button';b.dataset.shoal='';b.textContent=T('К морским животным');b.addEventListener('click',wade);land.after(b);
}
// The sea is looked for on the day side, but the giant may stand before the star: then it is black under the water. The sun is put over the place, a little aside; the real one comes back when one leaves.
let shone=null;
function lit(mine){const v=mine.view,s=v.state();if(!v.sunOver||!s.sun||!s.sun.real||s.lat==null)return;v.sunOver(Math.max(-23,Math.min(23,s.lat)),s.lon-25);shone=v;}
async function wade(e){
  const mine=at,f=herds(),b=e.currentTarget;if(!f||!f.sea||b.disabled)return;b.disabled=true;
  try{const film=f.sea.kinds.some(k=>k.film);const found=await f.sea.go();if(at!==mine)return;if(!found){say(T(LOST));return;}lit(mine);const p=mine.spots.querySelector('p');if(p){p.textContent=told=T(film?'Тулкун, илу и акула с рифов взяты из фильма, остальные животные этого моря выведены моделью по числам планеты.':'Животные этого моря выведены моделью по числам планеты.');who='';p.classList.remove('past');}
    for(const x of mine.spots.querySelectorAll('[aria-pressed]'))x.setAttribute('aria-pressed','false');
  }finally{b.disabled=false;}
}
const words=k=>k.film?`${T('{name}. Вид из фильма, тело, кожа и походка сделаны у нас.',{name:T(k.name)})} ${T(k.line)}`:k.past?`${T(k.name)}, ${k.latin}. ${T('Известно по находкам')}: ${T(k.known)}. ${T('Предположение')}: ${T(k.guess)}${k.as?'; '+T('показан на модели близкого родича: {name}',{name:T(k.as)}):''}.`:k.latin?T('{name}, {latin}. Вид живёт в этих краях на самом деле, а стадо на этом месте поставила программа.',{name:T(k.name),latin:k.latin}):T('{name}. Таких животных никто не видел: их тело рассчитала модель по условиям планеты.',{name:T(k.name)});
/// Words under the planet; name: of the kind they are about, null: they stay until others come.
function say(text,past,name=null){const p=at&&at.spots.querySelector('p');if(!p)return;p.textContent=told=text;who=name;p.classList.toggle('past',!!past);}
function show(spot,night){if(own())mark(spot.file);const f=herds();say(words(spot)+(f&&f.follow&&!spot.grove?' '+T('Нажмите на животное, и камера пойдёт за ним.'):''),spot.past,spot.name);at.view.go({lat:spot.lat,lon:spot.lon,distance:spot.distance,tilt:spot.tilt,heading:spot.heading,...night?{}:{hour:10}});}
window.GENESIS_HERDS={get at(){return at;},get herds(){return herds();},say:text=>say(text,true),show};      // for ancient/ancient.js
async function visit(e){
  const f=herds(),b=e.currentTarget;if(!f||b.disabled)return;b.disabled=true;try{await f.read();}finally{b.disabled=false;}
  const film=f.kinds.filter(k=>k.film);return seek(b,film.length?film:f.kinds.filter(k=>!k.fly&&!k.grove));
}
/// To the nearest herd of these kinds. A newer press takes the place of this one.
async function seek(b,list){
  const mine=at,f=herds(),me=++asked;if(!f||b.disabled)return;b.disabled=true;
  if(own()){mark(null);say(T('Ищу животных…'));}      // a search through a planet nobody has been to may take a while
  try{let spot=null,night=null;      // night: a kind that shuns every sun is shown where and when it is dark
    for(let i=0;i<list.length&&!spot&&me===asked;i++){const k=list[turn++%list.length];night=k.dark&&mine.darken?mine.darken():null;spot=await f.find(k.body,night||undefined);}
    if(at!==mine||me!==asked)return;if(!spot){say(T(LOST));return;}mark(null);show({...list.find(k=>k.file===spot.file),...spot},night);
  }finally{b.disabled=false;}
}
function names(){                           // follow the herds while the camera is near them
  run=0;const f=herds();if(!at)return;const said=at.spots.querySelector('p.past');if(said){if(said.textContent!==told)said.classList.remove('past');else if(who&&(!f||!f.kinds.some(k=>k.name===who)))said.textContent=told='';}const b=at.spots.querySelector('[data-herds]');if(own())people();else if(!at.world?.living&&(!b!==!(f&&!named())||b&&b.textContent!==call()))button();else pool();if(window.GENESIS_ANCIENT)window.GENESIS_ANCIENT.row(at);const v=stage(),wet=f&&v.dive&&f.sea,low=f&&!v.orbit&&v.altitude<3000&&!document.hidden,list=low?(wet?f.sea.near():f.near()).filter(h=>h.distance<FAR&&h.x>.04&&h.x<.96&&h.y>.05&&h.y<.9):[];
  const put=[];if(list.length&&(!w||!h)){w=layer.clientWidth;h=layer.clientHeight;}
  for(const q of list){if(put.length===NAMES)break;const x=q.x*w,y=q.y*h;if(put.some(p=>Math.abs(p.x-x)<190&&Math.abs(p.y-y)<46))continue;put.push({x,y,q});}
  tags.forEach((e,i)=>{const p=put[i];if(e.hidden!==!p)e.hidden=!p;if(!p)return;if(!handed&&i===0&&f.over){handed=true;tags.forEach(f.over);}e.beast=f.follow&&p.q.id||0;const led=!!e.beast;if(e.led!==led){e.led=led;e.classList.toggle('led',led);}const name=T(p.q.name),more=!p.q.line&&p.q.latin||T(p.q.line?p.q.film?'из фильма':'выведено моделью':at.world&&at.world.film?'из фильма':at.world&&at.world.living?/^gen:/.test(p.q.file||'')?'выведено моделью':'смоделировано':'расчёт модели');if(e.firstChild.textContent!==name)e.firstChild.textContent=name;if(e.lastChild.textContent!==more)e.lastChild.textContent=more;e.style.transform=`translate(${p.x.toFixed(1)}px,${p.y.toFixed(1)}px) translate(-50%,-100%)`;});
  if(low)run=requestAnimationFrame(names);else run=setTimeout(names,400);
}
addEventListener('genesis:leave',()=>{if(shone)shone.sunOver(null);shone=at=null;turn=0;asked++;open=false;chosen=null;for(const e of tags)e.hidden=true;});
addEventListener('genesis:land',e=>{at=e.detail;if(layer.parentNode!==at.sky)at.sky.append(layer);button();if(!run)names();});
if(T.onchange)T.onchange(button);
})();
