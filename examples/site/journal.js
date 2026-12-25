/* The journal of finds (docs/journal.md). Whoever came up to an animal and looked at it has found its kind: a quiet mark on the screen, and in the journal
 * a picture of that moment, the name, the world, the place to come back to and why the animal is so. Everything lies in this browser, there is no server.
 *
 *   GENESIS_JOURNAL.show()                  // the journal on the screen
 *   GENESIS_JOURNAL.found(world, sort, id)  // is it in the journal already? world: mark(w)
 *   await GENESIS_JOURNAL.add(q)            // for other things to be found, the caller says when somebody has looked at it; false: it was there already
 *      q: {sort: 'beast' | 'sea' | 'plant' | 'place', id, name, latin, why, from, total, at: {x, y, tall}}
 *      name, why: Russian keys of the dictionary; from: a key of FROM; total: how many of this sort the world has, if it is known;
 *      at: where in the picture, shares of the page, tall: its height there; the picture is cut round it
 *
 * A find counts only by the hand of the visitor: a button that brings the camera to a herd finds nobody, one has to come nearer or look round there. */
(()=>{
"use strict";
if(!window.T||window.GENESIS_SCENE!=='new')return;
const box=document.querySelector('#top'),sky=document.querySelector('#sky'),bar=document.querySelector('nav.bar');if(!box||!sky||!bar)return;
const esc=s=>String(s??'').replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c])),clamp=(x,a,b)=>Math.max(a,Math.min(b,x));
const LOOK=1500,STEP=250,REACH=10,ONE=13,WIDE=480,TALL=300,HALF=Math.tan(.31);      // ms an animal has to stay in sight; its lengths to the middle of its herd and, where the scene tells one animal from another, to itself; the picture; half of the scene's angle of view (World.cpp, fovY)
const FROM={latin:'настоящий вид',known:'известно по находкам',model:'выведено моделью',made:'смоделировано',film:'из фильма'},SORTS={beast:'Животные',sea:'Морские животные',plant:'Растения',place:'Места'};
const E=()=>window.GENESIS_EXPLORE,herds=()=>window.GENESIS_HERDS;

// ---- what is kept: one row a find. Where the browser gives no room the find stays until the page is closed, and the journal says so ------------------
const rows=new Map();let base=null,full=false;
const opened=new Promise(ok=>{try{const q=indexedDB.open('genesis.journal',1);q.onupgradeneeded=()=>q.result.createObjectStore('finds',{keyPath:'key'});q.onsuccess=()=>{base=q.result;base.onversionchange=()=>{base.close();base=null;};ok();};q.onerror=q.onblocked=()=>ok();}catch(_){ok();}});
const ready=opened.then(()=>base&&new Promise(ok=>{try{const q=base.transaction('finds').objectStore('finds').getAll();q.onsuccess=()=>{for(const r of q.result)if(r&&r.key&&r.world&&!rows.has(r.key))rows.set(r.key,r);ok();};q.onerror=()=>ok();}catch(_){ok();}})).then(()=>count());
const put=r=>new Promise(ok=>{if(!base)return ok(false);try{const t=base.transaction('finds','readwrite');t.oncomplete=()=>ok(true);t.onerror=t.onabort=()=>ok(false);t.objectStore('finds').put(r);}catch(_){ok(false);}});
async function keep(r){rows.set(r.key,r);if(await put(r))return;if(r.pic&&await put({...r,pic:null}))return;full=true;}

// ---- the world a find belongs to ---------------------------------------------------------------------------------------------------------------------
/// The same planet of «Собрать свою систему» is known by its numbers, not by its place in the list: by a link it comes with another one.
const mark=w=>{if(w.set!=='mine')return w.id;const f=E().forge,k=f&&window.GenesisSystem.key(f.state,w.id.replace('my-',''));return k?'own:'+k:null;};
const past=()=>{const f=herds()&&herds().herds;return !!(f&&f.past);};
/// The text after # that leads back to where the camera stands. One's own planet is written down whole: it may be long gone from the workshop.
async function way(w,place){
  const A=window.GenesisAddress;if(w.set!=='mine')return place?A.write(w.id,place):w.id;return E().forge.address(w.id,place);
}

// ---- the picture -------------------------------------------------------------------------------------------------------------------------------------
/// The canvas can be read only in the frame it was drawn in. at: {x, y, tall}, shares of the page. null: nothing was drawn or nobody is to be seen there.
async function shot(scene,at){
  const view=scene.view,c=scene.canvas,frame=()=>new Promise(ok=>{const t=setTimeout(ok,3000);requestAnimationFrame(()=>{clearTimeout(t);ok();});});
  let was=view.state().frames,drawn=false;for(let i=0;i<40&&!drawn;i++){await frame();const n=view.state().frames;drawn=n!==was;was=n;}if(!drawn||!c.width)return null;
  const W=c.width,H=c.height,h=Math.min(H,W*TALL/WIDE,H*clamp((at.tall||.3)*2.4,at.one?.42:.85,1)),w=h*WIDE/TALL,x=clamp(at.x*W-w/2,0,W-w),y=clamp((at.y+(at.tall||0)/2)*H-h/2,0,H-h);
  const p=document.createElement('canvas');p.width=WIDE;p.height=TALL;const g=p.getContext('2d',{willReadFrequently:true});if(!g)return null;g.imageSmoothingQuality='high';g.drawImage(c,x,y,w,h,0,0,WIDE,TALL);
  const im=g.getImageData(0,0,WIDE,TALL),d=im.data,lum=i=>d[i]*.3+d[i+1]*.6+d[i+2]*.1,all=[];for(let i=0;i<d.length;i+=4*97)all.push(lum(i));all.sort((a,b)=>a-b);const bright=all[Math.floor(all.length*.985)],mean=all.reduce((a,b)=>a+b)/all.length;
  // In murky water an animal some metres away may be no more than a name: there it counts once its outline is seen, by the steps of light from point to point.
  if(at.murky){let steps=0,n=0;for(let y=8;y<TALL-8;y+=6)for(let x=8;x<WIDE-8;x+=6){const i=(y*WIDE+x)*4,a=lum(i);n++;if(Math.max(Math.abs(lum(i+24)-a),Math.abs(lum(i+24*WIDE)-a))>Math.max(5,bright*.12))steps++;}if(steps/n<.02)return null;}else if(mean<9)return null;
  const gain=Math.min(2.6,190/Math.max(1,bright));if(gain>1.15){for(let i=0;i<d.length;i+=4)for(let k=0;k<3;k++)d[i+k]=Math.min(255,d[i+k]*gain);g.putImageData(im,0,0);}return p.toDataURL('image/jpeg',.74);      // a longer exposure for what is dark
}

// ---- a find ------------------------------------------------------------------------------------------------------------------------------------------
const keyOf=(world,sort,id)=>world+'|'+sort+'|'+id,found=(world,sort,id)=>rows.has(keyOf(world,sort,id));
let busy=false;
async function add(q){
  const at=herds()&&herds().at,scene=E()&&E().flight,w=at&&at.world;if(!w||!scene||busy)return false;busy=true;
  try{
    await ready;const world=mark(w);if(!world||found(world,q.sort,q.id))return false;
    const place=window.GenesisAddress.look(scene,w.id),pic=await shot(scene,q.at||{x:.5,y:.4});if(!pic||herds().at!==at||mark(w)!==world)return false;      // the planet was changed or left meanwhile
    const r={key:keyOf(world,q.sort,q.id),world,sort:q.sort,id:q.id,name:q.name,latin:q.latin||null,why:q.why||null,kind:q.kind||null,from:q.from,total:q.total||null,title:w.title,home:w.set==='mine'?null:w.id,when:Date.now(),past:!!q.past,way:await way(w,place).catch(()=>null),pic};
    await keep(r);for(const o of rows.values())if(o.world===world&&o.past===r.past&&o.sort===r.sort&&r.total)o.total=r.total;count();tell(r);if(!sheet.hidden)fill();dispatchEvent(new CustomEvent('genesis:found',{detail:r}));return true;
  }finally{busy=false;}
}

// ---- who is looked at: the hand has led the camera, the animal is near and stays in the picture -------------------------------------------------------
let hand=false,since=0,whom=null,led=null;
const steers=e=>sky.contains(e.target)||!!(e.target.closest&&e.target.closest('.lift,.sticks,.helm'));
for(const n of ['pointerdown','wheel'])addEventListener(n,e=>{if(steers(e))hand=true;else if(e.target.closest&&e.target.closest('.spots,.gauges,.forge'))hand=false;},{capture:true,passive:true});
addEventListener('keydown',e=>{if(/^(Key[WASDQE]|Arrow)/.test(e.code)&&!/^(INPUT|TEXTAREA|SELECT)$/.test(e.target.tagName||''))hand=true;},{capture:true,passive:true});
addEventListener('genesis:leave',()=>{hand=false;whom=led=null;});
addEventListener('genesis:follow',e=>{led=e.detail;});      // somebody chose this one animal and the camera goes after it
const row=k=>Object.fromEntries(['id','file','name','latin','line','tall','length','massKg','body','known','guess','as','film','folk'].filter(n=>k[n]!=null&&(n!=='body'||typeof k[n]==='object')).map(n=>[n,k[n]]));      // what why.js tells the reasons from, in any language
const why=k=>k.past?k.known:k.line||null,from=k=>k.film?'film':k.past?'known':k.latin?'latin':k.line||k.made?'model':'made';
/// The animals in the middle of the picture themselves, not their herds: view.beastAt() of world.js says who stands under a point.
const aimed=(v,land)=>{const out=new Map();for(const y of [.42,.52,.62])for(const x of [.5,.42,.58,.34,.66]){const b=v.beastAt(x,y),k=b&&land.find(k=>k.file===b.file);if(k&&!out.has(k.file))out.set(k.file,{file:k.file,name:k.name,latin:k.latin,distance:b.distance,x,y:y-.05});}const f=led&&v.following,k=f&&land.find(k=>k.file===f.file);if(k)out.set(k.file,{file:k.file,name:k.name,latin:k.latin,distance:f.distance,x:.5,y:.45});return [...out.values()];};
/// The nearest animal in sight that is not in the journal: {q for add(), key}. seen: what the scene says of those in the picture.
function sight(){
  const H=herds(),f=H&&H.herds,at=H&&H.at,scene=E()&&E().flight;if(!f||!scene||E().reading||scene.flying)return null;const world=mark(at.world);if(!world)return null;const v=scene.view,s=scene.state(),wet=!!v.under;if(s.orbit||!wet&&s.height>3000)return null;
  const size=k=>Math.max(k.tall||0,k.length||0),land=f.kinds.filter(k=>!k.grove),one=!wet&&!!v.beastAt,list=wet?v.near():one?aimed(v,land):f.near();
  for(const n of list){
    const k=wet?(f.sea&&f.sea.kinds.find(k=>k.name===n.name)||n):land.find(k=>k.file===n.file);if(!k)continue;const sort=wet?'sea':'beast',id=wet?n.name:k.id||k.file;if(found(world,sort,id))continue;
    const big=size(k)||(wet?3:1),mine=led&&(led.file===k.file||led.name===k.name);      // the scene does not say how large those of the sea are
    if(n.x<.1||n.x>.9||n.y<.04||n.y>.86||!mine&&(!hand||n.distance>clamp(big*(one?ONE:REACH),one?4:10,260)))continue;
    return {key:keyOf(world,sort,id),q:{sort,id,name:n.name,latin:n.latin||k.latin||null,why:why(k),kind:wet?null:row(k),from:from({...k,latin:n.latin||k.latin}),past:!!f.past,total:wet?(f.sea&&f.sea.kinds.length)||null:f.past?window.GENESIS_ANCIENT&&window.GENESIS_ANCIENT.count||null:land.length,at:{one:one||wet,murky:wet,x:n.x,y:n.y,tall:clamp((k.tall||big)/(n.distance*2*HALF),.02,1)}}};
  }
  return null;
}
setInterval(()=>{
  if(document.hidden||busy||!sheet.hidden)return;const s=E()&&E().flight;if(s&&s.flying){if(!led)hand=false;whom=null;return;}let n=null;try{n=sight();}catch(e){if(!sight.told){sight.told=true;console.warn('journal:',e);}}
  const t=performance.now();if(!n||n.key!==whom){whom=n&&n.key;since=t;return;}if(t-since<LOOK)return;since=t+4000;add(n.q).catch(e=>console.warn('journal:',e));      // too dark now: once more in some seconds
},STEP);

// ---- the button and the quiet mark -------------------------------------------------------------------------------------------------------------------
const BOOK='<svg viewBox="0 0 24 24" width="20" height="20" fill="none" stroke="currentColor" stroke-width="1.6" stroke-linejoin="round" aria-hidden="true"><path d="M12 6.5C10 5 7 4.5 3.5 4.7v13.6C7 18 10 18.6 12 20c2-1.4 5-2 8.5-1.7V4.7C17 4.5 14 5 12 6.5zM12 6.5V20"/></svg>';
const button=document.createElement('button');button.type='button';button.className='journal-open';button.setAttribute('aria-haspopup','dialog');button.innerHTML=BOOK+'<span></span><b hidden></b>';bar.insertBefore(button,bar.querySelector('.code'));button.addEventListener('click',()=>show());
const note=document.createElement('button');note.type='button';note.className='journal-note glass';note.hidden=true;note.innerHTML='<img alt="" width="64" height="40"><span><b></b><small></small></span>';box.append(note);note.addEventListener('click',()=>show());
const live=document.createElement('p');live.className='journal-live';live.setAttribute('aria-live','polite');box.append(live);
function count(){button.children[1].textContent=T('Журнал');button.title=T('Журнал открытий');button.setAttribute('aria-label',T('Журнал открытий'));const b=button.lastChild;b.hidden=!rows.size;b.textContent=rows.size;}
const of=r=>[...rows.values()].filter(o=>o.world===r.world&&o.past===r.past&&o.sort===r.sort).length;
let hides=0;function tell(r){
  const n=of(r),said=r.total&&n<=r.total?T('Новое в журнале, {a} из {b}',{a:n,b:r.total}):T('Новое в журнале');note.children[0].src=r.pic;note.querySelector('b').textContent=T(r.name);note.querySelector('small').textContent=said;live.textContent=T(r.name)+'. '+said;
  note.hidden=false;clearTimeout(hides);hides=setTimeout(()=>{note.hidden=true;live.textContent='';},6000);
}

// ---- the journal: a sheet over the page, a chapter for every world ------------------------------------------------------------------------------------
const sheet=document.createElement('section');sheet.className='journal glass window';sheet.hidden=true;sheet.setAttribute('role','dialog');sheet.setAttribute('aria-modal','true');sheet.innerHTML='<header><h2></h2><button type="button" class="glass-round" data-shut>×</button></header><div class="scrolls"></div>';
const veil=document.createElement('div');veil.className='journal-veil';veil.hidden=true;box.append(veil,sheet);veil.addEventListener('click',()=>shut());
const nameOf=r=>{const w=r.home&&E()&&E().worlds.find(w=>w.id===r.home);return w?w.title:r.title;};
const day=ms=>new Date(ms).toLocaleDateString(T.locale||T.code,{day:'numeric',month:'short',year:'numeric'});
function chapters(){      // the newest world first, in it the newest find
  const out=new Map();for(const r of [...rows.values()].sort((a,b)=>b.when-a.when)){const k=r.world+(r.past?'~':'');if(!out.has(k))out.set(k,[]);out.get(k).push(r);}return [...out.values()];
}
/// The first reason of why.js; without it the line of the table of kinds.
const because=r=>{let q=null;try{q=r.kind&&window.GenesisWhy&&window.GenesisWhy.of(r.kind);}catch(e){console.warn('journal:',e);}return q&&q.why&&q.why[0]?q.why[0].text:r.why?T(r.why):'';};
const card=r=>{const tag=T(FROM[r.from]||FROM.model),cause=because(r);
  return `<li><button type="button" data-find="${esc(r.key)}"${r.way?'':' disabled'}>${r.pic?`<img src="${esc(r.pic)}" alt="" width="${WIDE}" height="${TALL}">`:'<i></i>'}<b>${esc(T(r.name))}</b>${r.latin?`<em lang="la">${esc(r.latin)}</em>`:''}${cause?`<span>${esc(cause)}</span>`:''}<small><mark>${esc(tag)}</mark> <time>${esc(day(r.when))}</time></small></button></li>`;};
function fill(){
  sheet.setAttribute('aria-label',T('Журнал открытий'));sheet.querySelector('h2').textContent=T('Журнал открытий');sheet.querySelector('[data-shut]').setAttribute('aria-label',T('Закрыть'));const list=chapters();
  sheet.lastChild.innerHTML=(list.length?list.map(l=>{
    const sorts=Object.keys(SORTS).map(s=>[s,l.filter(r=>r.sort===s)]).filter(([,q])=>q.length).map(([s,q])=>{const n=Math.max(...q.map(r=>r.total||0)),left=n-q.length;return T(SORTS[s])+': '+(n&&left>=0?T('{a} из {b}',{a:q.length,b:n})+(left?', '+T('ещё не найдено: {n}',{n:left}):''):q.length);});
    return `<h3>${esc(nameOf(l[0]))}${l[0].past?`<small>${esc(T('Далёкое прошлое'))}</small>`:''}</h3><p>${sorts.map(esc).join('<br>')}</p><ul>${l.map(card).join('')}</ul>`;}).join('')
    :`<p class="journal-none">${esc(T('Пока пусто. Спуститесь к животному, подойдите ближе и задержите на нём взгляд: оно попадёт сюда само.'))}</p>`)
    +`<p class="fine">${esc(T(full?'В браузере кончилось место: последние находки пропадут, когда вы закроете страницу.':'Журнал хранится только в этом браузере. Нажмите на находку, чтобы вернуться туда, где вы её увидели.'))}</p>`;
}
let before=null;
async function show(){await ready;note.hidden=true;fill();before=document.activeElement;sheet.hidden=veil.hidden=false;box.classList.add('journaling');sheet.lastChild.scrollTop=0;sheet.querySelector('[data-shut]').focus();}
function shut(){if(sheet.hidden)return;sheet.hidden=veil.hidden=true;box.classList.remove('journaling');if(before&&before.isConnected)before.focus();}
sheet.addEventListener('click',e=>{if(e.target.closest('[data-shut]'))return shut();const b=e.target.closest('[data-find]'),r=b&&rows.get(b.dataset.find);if(r&&r.way){shut();hand=false;E().go(r.way).then(ok=>{if(ok===false)console.warn('journal: no way to '+r.way);});}});
sheet.addEventListener('keydown',e=>{      // the keys of the camera stay out of it, Tab stays in it
  e.stopPropagation();if(e.key==='Escape')return shut();if(e.key!=='Tab')return;const all=[...sheet.querySelectorAll('button:not(:disabled)')],a=all[0],z=all[all.length-1];if(e.shiftKey&&document.activeElement===a){e.preventDefault();z.focus();}else if(!e.shiftKey&&document.activeElement===z){e.preventDefault();a.focus();}});
T.onchange(()=>{count();if(!sheet.hidden)fill();});count();
window.GENESIS_JOURNAL={show,shut,add,mark,found,FROM,get finds(){return [...rows.values()];}};
})();
