/* The animals of the Earth's past by name (docs/bygone.md): a button for every kind of world/bygone.json, on the Earth of any day. Portraits stand
 * beside the planet, names in the row under it. A press turns the scale of ages to the time of that kind, waits for the Earth of then and leads the
 * camera to its nearest herd, the words under the planet say what is known of it (wildlife.js).
 *
 *   GENESIS_ANCIENT.card()      // the strip of portraits for the panel of explore.js, '' until the list is here
 *   GENESIS_ANCIENT.row(at)     // keeps the names in the row of places; at: detail of genesis:land
 *   GENESIS_ANCIENT.visit(id)   // to that kind
 *   GENESIS_ANCIENT.when(kind, ma)  // the moment to see it, millions of years ago; ma: the moment shown, kept if the kind lived then */
(()=>{
"use strict";
if(!window.T||window.GENESIS_SCENE!=='new')return;
const V=window.GENESIS_V||'',esc=s=>String(s??'').replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c])),of=k=>k.id||k.file,LONG=90000;
let list=[],open=false,chosen=null,run=0,told='',row=null;
const era=()=>window.GenesisEpochs,now=()=>{const t=era()&&era().t;return t==null||!window.GenesisEra?0:Math.round((window.GenesisEra.NOW-t)*1e6)/1e3;};
const alive=(k,ma)=>ma<=k.ma[0]&&ma>=k.ma[1]&&k.sites.some(([,,,a=k.ma[0],b=k.ma[1]])=>ma<=a&&ma>=b);
/// The middle of the time of its first place of finds, where no neighbour of the scale is near.
const when=(k,ma)=>{if(alive(k,ma))return ma;const [,,,a=k.ma[0],b=k.ma[1]]=k.sites[0];return Math.round((a+b)*5)/10;};
const span=k=>T('{a}–{b} млн лет назад',{a:T.num(k.ma[0],0),b:T.num(k.ma[1],0)}),size=k=>T('{x} м',{x:T.num(k.length,k.length<10&&k.length%1?1:0)});
const face=k=>`ancient/pictures/${k.file}.webp${V}`;

function card(){if(!list.length)return '';
  return `<h2>${esc(T('Динозавры и другие древние животные'))}</h2><div class="dwellers">${list.map(k=>`<button type="button" data-ancient="${of(k)}" aria-pressed="${of(k)===chosen}" title="${esc(k.latin+(k.as?'. '+T('показан на модели близкого родича: {name}',{name:T(k.as)}):''))}"><span><img src="${face(k)}" alt="" loading="lazy" width="360" height="270"></span><b>${esc(T(k.name))}</b><i>${esc(size(k))}<br>${esc(span(k))}</i></button>`).join('')}</div>`;}
/// In the past the kinds of that time stand in the row at once, all the others behind «Ещё N»; today one button opens the whole list.
function names(at){
  const on=at&&at.world&&at.world.id==='earth'&&list.length>0;let r=at&&at.spots.querySelector('div:not(.clock):not(.kinds)');
  if(!on){if(row){for(const b of row.querySelectorAll('[data-ancient],[data-ancients]'))b.remove();row.classList.remove('ancients');row=null;told='';}open=false;return;}
  const ma=now(),here=ma?list.filter(k=>alive(k,ma)):[],key=[open,T.code,here.map(of),chosen].join('|');if(key===told&&row&&row===r&&row.querySelector('[data-ancients]'))return;
  if(!r){r=document.createElement('div');at.spots.prepend(r);}row=r;told=key;for(const b of r.querySelectorAll('[data-ancient],[data-ancients]'))b.remove();
  const some=open?list:here,left=list.length-here.length,more=open?T('Свернуть'):here.length?T('Ещё {n}',{n:left}):T('Динозавры');
  const turn=`<button type="button" data-ancients aria-expanded="${open}">${esc(more)}</button>`;
  r.insertAdjacentHTML('afterbegin',(open?turn:'')+some.map(k=>`<button type="button" data-ancient="${of(k)}" aria-pressed="${of(k)===chosen}">${esc(T(k.name))}</button>`).join('')+(open||!left?'':turn));
  r.classList.toggle('ancients',open);at.spots.hidden=false;
}
const mark=id=>{chosen=id;for(const b of document.querySelectorAll('[data-ancient]'))b.setAttribute('aria-pressed',b.dataset.ancient===id);if(id)for(const b of document.querySelectorAll('#spots [data-i]'))b.setAttribute('aria-pressed','false');};
const until=async(ok,mine)=>{for(const t=performance.now();performance.now()-t<LONG;){if(!mine())return false;if(ok())return true;await new Promise(r=>setTimeout(r,120));}return false;};
async function visit(id){
  const k=list.find(q=>of(q)===id),H=window.GENESIS_HERDS,at=H&&H.at,me=++run;if(!k||!at||at.world.id!=='earth')return false;
  const mine=()=>me===run&&H.at===at,fail=()=>{if(mine()){H.say(T('Не удалось найти это место. Попробуйте ещё раз.'));mark(null);}return false;};open=false;mark(id);
  if(!await until(()=>era()&&era().world&&era().world.id==='earth'&&window.GenesisEra&&H.herds,mine))return fail();
  const ma=when(k,now());if(ma!==now()){H.say(T('{name}: возвращаем Землю на {n} млн лет назад…',{name:T(k.name),n:T.num(ma,ma%1?1:0)}));era().set(window.GenesisEra.NOW-ma/1e3);}
  // The scene opens the maps of that age first, then says who lives there.
  const f=()=>H.herds,there=()=>{const q=f();return !!q&&q.past&&q.kinds.some(q=>q.body===id);};if(!await until(there,mine))return fail();
  const spot=await f().find(id).catch(e=>{console.warn(e);return null;});if(!mine())return false;if(!spot)return fail();H.show(spot);again(k,id,spot,mine);return true;
}
/// A lone animal may walk out of the picture while the camera comes down: then once more, to where it is by now. Not when somebody has taken the camera over.
async function again(k,id,spot,mine){
  let hand=false;const stop=()=>{hand=true;},kinds=['pointerdown','wheel','keydown'],free=()=>mine()&&!hand,view=()=>{const v=window.GENESIS_HERDS.at.view;return v.stage||v;},H=window.GENESIS_HERDS;for(const e of kinds)addEventListener(e,stop,{capture:true,passive:true});
  try{
    if(!await until(()=>{const s=view().state();return s.altitude<Math.max(60,1.3*spot.distance)&&Math.hypot(s.lat-spot.lat,(s.lon-spot.lon)*Math.cos(s.lat*.01745))<.002;},free))return;await new Promise(r=>setTimeout(r,4000));if(!free()||!H.herds||H.herds.followed)return;
    if(H.herds.near().some(q=>q.name===k.name&&q.distance<4*spot.distance+30&&q.x>.06&&q.x<.94&&q.y>.04&&q.y<.9))return;
    const s=await H.herds.find(id).catch(()=>null);if(s&&free())H.show(s);
  }finally{for(const e of kinds)removeEventListener(e,stop,{capture:true});}
}
document.addEventListener('click',e=>{const b=e.target.closest&&e.target.closest('[data-ancient],[data-ancients],#spots [data-i],#spots [data-herds]');if(!b)return;
  if(b.dataset.ancient)visit(b.dataset.ancient);else if('ancients' in b.dataset){open=!open;names(window.GENESIS_HERDS&&window.GENESIS_HERDS.at);}else if(chosen){run++;mark(null);}});
addEventListener('genesis:leave',()=>{run++;open=false;chosen=null;});
window.GENESIS_ANCIENT={get count(){return list.length;},card,row:names,visit,when,get ready(){return list.length>0;}};
const load=()=>fetch('world/bygone.json'+V).then(r=>{if(!r.ok)throw new Error('world/bygone.json: '+r.status);return r.json();}).then(d=>{list=d.kinds.slice().sort((a,b)=>a.ma[1]-b.ma[1]||a.ma[0]-b.ma[0]);dispatchEvent(new CustomEvent('genesis:ancient'));}).catch(e=>console.warn(e));
(window.requestIdleCallback||setTimeout)(load);
})();
