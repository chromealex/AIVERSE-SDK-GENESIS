/* Animals of the chosen world on the main screen: a button that comes down to a herd, and names over the herds in sight.
 * The herds themselves are a layer of the planet's viewer (atlas/fauna.js); a world without animals gets no button.
 * On the Earth every press goes to the next species in the land where it lives. A planet of «Собрать свою систему» has a button for every kind its
 * numbers give: they stand under the picture once the camera has come down (forge/forge.css), when the panel with their names is out of the way. */
(()=>{
"use strict";
if(!window.T)return;
const NAMES=3,FAR=900,SHOWN=6,MOST=8;                      // names on the screen at once; metres to the farthest named herd; kinds of a planet of one's own with a button: the first ones, or as many as the scene calls main
const LOST='Никого не нашлось. Перелетите в другое место этой планеты и нажмите ещё раз.';
let at=null,turn=0,run=0,w=0,h=0,told='',who='';      // told: the words under the animals, who: the kind they are about; class past: they are of another age
const stage=()=>at&&(at.view.stage||at.view),herds=()=>{const v=stage(),w=at&&at.world;return v&&v.fauna&&!(w&&/^(craft|star|belt|ring|hole|companion)$/.test(w.kind||''))&&v.fauna.has()?v.fauna:null;};      // the view of a station belongs to the planet under it: its herds are not the station's
const layer=document.createElement('div');layer.className='herds';layer.setAttribute('aria-hidden','true');
const tags=Array.from({length:NAMES},()=>{const e=document.createElement('p');e.append(document.createElement('b'),document.createElement('i'));e.hidden=true;e.addEventListener('click',()=>{const f=herds();if(f&&f.follow&&e.beast)f.follow(e.beast);});layer.append(e);return e;});let handed=false;      // a press on a name: the camera goes along with one of that herd (follow.js)
if(window.ResizeObserver)new ResizeObserver(()=>{w=layer.clientWidth;h=layer.clientHeight;}).observe(layer);else addEventListener('resize',()=>{w=h=0;});
const call=()=>{const f=herds();return f&&f.past?T('К древним животным'):T('К животным');};
const named=()=>{const f=herds(),a=window.GENESIS_ANCIENT;return !!(f&&f.past&&a&&a.ready);};      // in the past every kind has a button of its own (ancient/ancient.js)
// The kinds of a planet of one's own, by name: the main ones, for a rich planet has hundreds. The row is made anew when they change with the planet, or when the
// places of the page were written over it.
let asked=0,chosen=null;const own=()=>!!(at&&at.world&&at.world.set==='mine'),mark=file=>{chosen=file;if(at)for(const x of at.spots.querySelectorAll('[aria-pressed]'))x.setAttribute('aria-pressed',!!file&&x.dataset.folk===file);};
const beasts=l=>l.filter(k=>!k.grove),main=l=>{const all=beasts(l),m=all.filter(k=>k.main);return (m.length?m:all).slice(0,m.length?MOST:SHOWN);};
function people(){
  const f=herds(),list=f?main(f.kinds):[],key=[T.code,...list.map(k=>k.file)].join('|');let row=at.spots.querySelector('div:not(.clock):not(.kinds)');
  if(row&&(row.dataset.folks||'')===(list.length?key:'')&&!row.querySelector('[data-folk]')===!list.length)return pool();
  if(!row){if(!list.length)return;row=document.createElement('div');at.spots.prepend(row);}for(const b of row.querySelectorAll('[data-folk]'))b.remove();row.dataset.folks=list.length?key:'';if(!list.length)return pool();
  row.prepend(...list.map(k=>{const b=document.createElement('button');b.type='button';b.dataset.folk=k.file;b.textContent=T(k.name);b.title=T(k.line||'');b.setAttribute('aria-pressed',k.file===chosen);b.addEventListener('click',e=>seek(e.currentTarget,[k]));return b;}));
  at.spots.hidden=false;pool();
}
// How many species live on a planet, in one line beside the buttons once one comes near it. The scene counts them (view.census: {animals, plants, seaAnimals,
// seaPlants, stage}, those of the water are among all; null: it has no numbers); a scene that cannot count gives those of its list, and says nothing of plants.
const planetary=w=>!!w&&!/^(star|craft|belt|ring|hole|companion)$/.test(w.kind||'')&&!w.kids&&!w.cat;
async function census(v,id,f){const c=v&&v.census?await v.census(id):null;if(c)return c;const wet=f&&f.sea?f.sea.kinds.length:0,dry=f?beasts(f.kinds).length:0;return dry+wet?{animals:dry+wet,seaAnimals:wet,plants:null,seaPlants:0,stage:'animals'}:null;}
function tally(c,w){
  // Known to science, not those of the scene: Zhang 2013 (doi:10.11646/zootaxa.3703.1.3), the plants of universe.js, WoRMS 2025 for the sea (docs/own-system.md).
  if(w.id==='earth')return T('Науке известны около {a} млн видов животных и {p} тыс. видов растений. В море живут около {s} тыс. известных видов.',{a:T.num(1.5,1),p:T.num(400),s:T.num(250)});
  if(w.set==='solar'||w.solar)return T('Жизни здесь не нашли');if(!c)return '';
  const {animals:a,plants:p}=c,wet=(c.seaAnimals||0)+(c.seaPlants||0),n=a+(p||0);if(!n)return T(/^(microbial|subsurface)$/.test(c.stage)?'По расчёту здесь могут жить только микробы':'По расчёту жизни здесь нет');
  const all=p==null||!p&&a?T.n(a,'вид животных',0):a?T.n(a,'вид животных',0)+', '+T.n(p,'вид растений',0):T('Животных нет, {p}',{p:T.n(p,'вид растений',0)});return !wet?all:wet===n?T('{all}, все в воде',{all}):T('{all}, из них {w} в воде',{all,w:T.num(wet)});
}
let line=null,count=null,counted='';
function lives(){
  const w=at.world,v=stage(),box=at.spots.parentNode,near=!!(box&&box.classList.contains('near')),scene=v&&v.view||v;if(!near||!planetary(w)||scene&&(scene.aged||scene.past)){if(line)line.hidden=true;if(!near)counted='';return;}
  const f=herds(),key=[w.id,f?f.kinds.length+(f.kinds[0]||{}).file+(f.sea?f.sea.kinds.length:0):''].join('|');if(key!==counted){const mine=at;if(!counted.startsWith(w.id+'|'))count=null;counted=key;census(scene,w.id,f).then(c=>{if(at===mine&&counted===key)count=c;}).catch(e=>console.warn(e));}
  const text=tally(count,w);if(!line){line=document.createElement('output');line.className='census';}if(line.parentNode!==at.spots)at.spots.prepend(line);if(line.textContent!==text)line.textContent=text;line.hidden=!text;if(text)at.spots.hidden=false;
}
function button(){                          // among the places of the world, by the age on the scale
  if(!at||at.world&&at.world.living)return;if(own())return people();const old=at.spots.querySelector('[data-herds]');if(!herds()||named()){if(old)old.remove();return;}if(old){old.textContent=call();return;}
  const b=document.createElement('button');b.type='button';b.dataset.herds='';b.textContent=call();b.addEventListener('click',visit);
  let row=at.spots.querySelector('div:not(.clock)');if(!row){row=document.createElement('div');at.spots.prepend(row);}row.append(b);at.spots.hidden=false;pool();
}
// Those in the water of an invented planet: a button of their own beside the first.
function pool(){shore();if(own())deep();}
// Who else lives in the open sea of such a planet, once its scene has them: the camera goes to the nearest place by itself. Each button stands after the one before.
const OPEN=[['deep','abyss','К гигантам глубин','Море здесь мелкое, гигантов в нём нет.'],['raft','raft','К поплавкам','Поплавков поблизости не нашлось.']];      // [mark, call of the view, words, words when nobody is found]
function deep(){
  const v=stage(),scene=v&&v.view||v,f=herds(),sea=!!(f&&!f.past&&f.sea&&f.sea.kinds.some(k=>!k.film));let by=at.spots.querySelector('[data-shoal]');
  for(const [id,call,name,none] of OPEN){
    let b=at.spots.querySelector(`[data-${id}]`);if(!sea||!by||!scene[call]){if(b)b.remove();continue;}
    const t=T(name);if(!b){b=document.createElement('button');b.type='button';b.dataset[id]='';b.addEventListener('click',e=>sink(e,call,none));by.after(b);}if(b.textContent!==t)b.textContent=t;by=b;
  }
}
async function sink(e,call,none){
  const mine=at,v=stage(),b=e.currentTarget,me=++asked;if(!v||b.disabled)return;b.disabled=true;mark(null);say(T('Ищу животных…'));
  try{const spot=await(v.view||v)[call]();if(at!==mine||me!==asked)return;if(!spot){say(T(none));return;}say('');if(mine.view.light)mine.view.light(spot.lat,spot.lon);lit(mine);join({sea:true,great:call});}catch(e){console.warn(e);if(at===mine&&me===asked)say(T(LOST));}finally{b.disabled=false;}
}
function shore(){
  if(!at||at.world&&at.world.living)return;const f=herds(),is=!!(f&&!f.past&&f.sea&&f.sea.kinds.length),old=at.spots.querySelector('[data-shoal]'),land=own()?[...at.spots.querySelectorAll('[data-folk]')].pop():at.spots.querySelector('[data-herds]');if(!is){if(old)old.remove();return;}if(old){const t=T('К морским животным');if(old.textContent!==t)old.textContent=t;return;}if(!land)return;
  const b=document.createElement('button');b.type='button';b.dataset.shoal='';b.textContent=T('К морским животным');b.addEventListener('click',wade);land.after(b);
}
// The sea is looked for on the day side, but the giant may stand before the star: then it is black under the water. The sun is put over the place, a little aside; the real one comes back when one leaves.
let shone=null;
function lit(mine){const v=mine.view,s=v.state();if(!v.sunOver||!s.sun||!s.sun.real||s.lat==null)return;v.sunOver(Math.max(-23,Math.min(23,s.lat)),s.lon-25);shone=v;}
async function wade(e){
  const mine=at,f=herds(),b=e.currentTarget;if(!f||!f.sea||b.disabled)return;b.disabled=true;
  try{const film=f.sea.kinds.some(k=>k.film);const found=await f.sea.go();if(at!==mine)return;if(!found){say(T(LOST));return;}lit(mine);join({sea:true});const p=mine.spots.querySelector('p');if(p){p.textContent=told=T(film?'Тулкун, илу и акула с рифов взяты из фильма, остальные животные этого моря выведены моделью по числам планеты.':'Животные этого моря выведены моделью по числам планеты.');who='';p.classList.remove('past');}
    for(const x of mine.spots.querySelectorAll('[aria-pressed]'))x.setAttribute('aria-pressed','false');
  }finally{b.disabled=false;}
}
const words=k=>k.film?`${T('{name}. Вид из фильма, тело, кожа и походка сделаны у нас.',{name:T(k.name)})} ${T(k.line)}`:k.past?`${T(k.name)}, ${k.latin}. ${T('Известно по находкам')}: ${T(k.known)}. ${T('Предположение')}: ${T(k.guess)}${k.as?'; '+T('показан на модели близкого родича: {name}',{name:T(k.as)}):''}.`:k.latin?T('{name}, {latin}. Вид живёт в этих краях на самом деле, а стадо на этом месте поставила программа.',{name:T(k.name),latin:k.latin}):T('{name}. Таких животных никто не видел: их тело рассчитала модель по условиям планеты.',{name:T(k.name)});
/// Words under the planet; name: of the kind they are about, null: they stay until others come.
function say(text,past,name=null){const p=at&&at.spots.querySelector('p');if(!p)return;p.textContent=told=text;who=name;p.classList.toggle('past',!!past);}
function show(spot,night){if(own())mark(spot.file);say(words(spot),spot.past,spot.name);at.view.go({lat:spot.lat,lon:spot.lon,distance:spot.distance,tilt:spot.tilt,heading:spot.heading,...night?{}:{hour:10}});if(!spot.grove)join({file:spot.kind||spot.file,spot});}
// Whoever pressed a button to come to an animal wants to stay with it (the owner's rule): once the camera is there it goes along with the nearest of them, as after a press on it (follow.js), and its card is open.
// Who is in the picture comes first; after two seconds whoever is near, for the words over a herd may stand past its edge.
// want: {file, spot: where it was found} on land; {sea: true} under water, great: the giant or the floater that button calls. A hand on the picture, a key or another button calls it off.
let joins=0,quit=null;const LONG=60000;
async function join(want){
  if(quit)quit();const mine=at,me=++joins,view=()=>mine.view.stage||mine.view;let free=true,since=0;if(!mine)return false;
  const off=e=>{if(e.type==='keydown'&&!/^(Tab|Enter|Shift|Control|Alt|Meta| )$/.test(e.key)||e.type!=='keydown'&&e.target&&(e.target.tagName==='CANVAS'||e.type==='pointerdown'&&e.target.closest&&e.target.closest('#spots button')))free=false;},on=['pointerdown','wheel','keydown'];
  quit=()=>{free=false;for(const n of on)removeEventListener(n,off,true);quit=null;};for(const n of on)addEventListener(n,off,{capture:true,passive:true});
  try{while(free&&at===mine&&me===joins&&(!since||performance.now()-since<(want.great?3:1)*LONG)){
    await new Promise(r=>setTimeout(r,150));if(!free||at!==mine||me!==joins)return false;const f=herds(),s=view().state();if(!f||!f.follow||f.followed)continue;if(s.flying||want.sea&&want.great!=='raft'&&s.altitude>0){since=0;continue;}const p=want.spot;
    if(p&&(s.altitude>Math.max(60,1.5*(p.distance||60))||Math.hypot(s.lat-p.lat,(s.lon-p.lon)*Math.cos(s.lat*Math.PI/180))*(mine.world.radiusKm||6371)*17.45>Math.max(250,3*(p.distance||60))))continue;
    since=since||performance.now();const all=want.great?f.sea&&f.sea.great?f.sea.great(want.great):[]:want.sea?f.sea?f.sea.near():[]:f.near().filter(q=>(q.kind||q.file)===want.file||q.file===want.file),late=performance.now()-since>2000,seen=q=>q.id&&(late||q.x>.02&&q.x<.98&&q.y>-.05&&q.y<1.05)&&q.distance<(p?4*(p.distance||60)+60:1e4),one=all.find(seen);if(one&&await f.follow(one.id))return true;
  }return false;}finally{if(me===joins&&quit)quit();}
}
window.GENESIS_HERDS={get at(){return at;},get herds(){return herds();},say:text=>say(text,true),show,join,main,census};      // for ancient/ancient.js and forge/forge.js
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
  run=0;const f=herds();if(!at)return;const said=at.spots.querySelector('p.past');if(said){if(said.textContent!==told)said.classList.remove('past');else if(who&&(!f||!f.kinds.some(k=>k.name===who)))said.textContent=told='';}const b=at.spots.querySelector('[data-herds]');lives();if(own())people();else if(!at.world?.living&&(!b!==!(f&&!named())||b&&b.textContent!==call()))button();else pool();if(window.GENESIS_ANCIENT)window.GENESIS_ANCIENT.row(at);const v=stage(),wet=f&&v.dive&&f.sea,low=f&&!v.orbit&&v.altitude<3000&&!document.hidden,list=low?(wet?f.sea.near():f.near()).filter(h=>h.distance<FAR&&h.x>.04&&h.x<.96&&h.y>.05&&h.y<.9):[];
  const put=[];if(list.length&&(!w||!h)){w=layer.clientWidth;h=layer.clientHeight;}
  for(const q of list){if(put.length===NAMES)break;const x=q.x*w,y=q.y*h;if(put.some(p=>Math.abs(p.x-x)<190&&Math.abs(p.y-y)<46))continue;put.push({x,y,q});}
  tags.forEach((e,i)=>{const p=put[i];if(e.hidden!==!p)e.hidden=!p;if(!p)return;if(!handed&&i===0&&f.over){handed=true;tags.forEach(f.over);}e.beast=f.follow&&p.q.id||0;const led=!!e.beast;if(e.led!==led){e.led=led;e.classList.toggle('led',led);}const name=T(p.q.name),more=!p.q.line&&p.q.latin||T(p.q.line?p.q.film?'из фильма':/нарисован нами/.test(p.q.line)?'смоделировано':'выведено моделью':at.world&&at.world.film?'из фильма':at.world&&at.world.living?/^gen:/.test(p.q.file||'')?'выведено моделью':'смоделировано':'расчёт модели');if(e.firstChild.textContent!==name)e.firstChild.textContent=name;if(e.lastChild.textContent!==more)e.lastChild.textContent=more;e.style.transform=`translate(${p.x.toFixed(1)}px,${p.y.toFixed(1)}px) translate(-50%,-100%)`;});
  if(low)run=requestAnimationFrame(names);else run=setTimeout(names,400);
}
addEventListener('genesis:leave',()=>{if(shone)shone.sunOver(null);shone=at=null;turn=0;asked++;chosen=null;counted='';count=null;for(const e of tags)e.hidden=true;});
addEventListener('genesis:land',e=>{at=e.detail;if(layer.parentNode!==at.sky)at.sky.append(layer);button();if(!run)names();});
if(T.onchange)T.onchange(button);
})();
