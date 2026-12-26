/* Beautiful places of a planet somebody has put together (examples/world/Grotto.h, docs/own-system.md, «Места»): a button for each, folded into «Пещеры» and «Глубины», in the row under the picture and before the
 * animals of the planet (wildlife.js). A press leads in, further presses lead on through the place, «Наружу» leads out. */
(()=>{
"use strict";
if(!window.T)return;
const NAMES={glow:'Светящаяся пещера',deep:'Подводный зал',ice:'Ледяной грот',crystal:'Кристальная пещера',kelp:'Лес водорослей',garden:'Светящиеся сады',vents:'Горячие источники',abyss:'Край бездны'};
const SAY={glow:'Пещера с озером под проломом. Светятся грибы и нити на своде.',deep:'Затопленный зал под дном моря. Вход в него: тёмная круглая дыра в светлой отмели, через неё можно заплыть и выплыть самому.',ice:'Грот в леднике. Дневной свет проходит сквозь лёд.',crystal:'Полость в камне, где выросли кристаллы.',kelp:'Водоросли поднимаются со дна до самой поверхности.',garden:'Каньон в морских сумерках. Почти всё живое здесь светится.',vents:'Чёрное дно без дневного света. Из труб бьёт горячая вода.',abyss:'Обрыв морского дна. Внизу дневной свет гаснет.'};
const HOW={caves:'Сюда можно войти и самому: вход темнеет в скале.',depths:'Сюда можно и заплыть самому: спуститесь ко дну на этом месте.'},how=k=>k==='deep'?'':T(HOW[GROUPS.caves.of.includes(k)?'caves':'depths'])+' ';      // that no button is needed
const GROUPS={caves:{name:'Пещеры',of:['glow','ice','crystal']},depths:{name:'Глубины',of:['kelp','garden','deep','vents','abyss']}};      // one button for each while it is folded: the row is short
let at=null,open='',was=-1,run=0,lit=null,told='';
const world=()=>at&&at.world&&at.world.set==='mine'&&at.view&&at.view.view||null,list=()=>{const v=world();return v&&v.state().body===at.world.id&&v.grottos||[];};
function row(){                             // kept up to date: the planet may be made anew, and the page writes its own row over this one
  const v=world(),q=list(),u=v&&v.grotting,here=u?u.which:-1,inside=!!(u&&!u.coming),key=q.length?[T.code,...q.map(g=>g.kind)].join('|'):'';let e=at.spots.querySelector('div:not(.clock):not(.kinds)');
  if((e&&e.dataset.dens||'')!==key||!!key&&!(e&&e.querySelector('[data-den]'))){
    if(e)for(const b of e.querySelectorAll('[data-den],[data-dens],[data-den-out]'))b.remove();if(!key){if(e)e.dataset.dens='';return;}
    if(!e){e=document.createElement('div');at.spots.prepend(e);}e.dataset.dens=key;at.spots.hidden=false;
    const make=(text,title,press)=>{const b=document.createElement('button');b.type='button';b.textContent=text;b.title=title;b.style.order=-1;b.addEventListener('click',press);e.append(b);return b;};
    for(const [id,{name,of}] of Object.entries(GROUPS)){
      const mine=of.map(k=>q.findIndex(g=>g.kind===k)).filter(i=>i>=0);if(mine.length>1)make(T(name),'',()=>{open=open===id?'':id;row();}).dataset.dens=id;
      for(const i of mine){const b=make(T(NAMES[q[i].kind]),T(SAY[q[i].kind]),()=>enter(i));b.dataset.den=i;b.dataset.of=mine.length>1?id:'';}
    }make(T('Наружу'),'',()=>{const v=world();if(v)v.grotto(null,'out');}).dataset.denOut='';
  }
  if(!e)return;if(inside&&here!==was&&q[here])open=Object.keys(GROUPS).find(k=>GROUPS[k].of.includes(q[here].kind));was=inside?here:-1;for(const b of e.querySelectorAll('[data-dens]')){const on=String(b.dataset.dens===open);if(b.getAttribute('aria-expanded')!==on)b.setAttribute('aria-expanded',on);}
  for(const b of e.querySelectorAll('[data-den]')){const shut=!!b.dataset.of&&b.dataset.of!==open;if(b.hidden!==shut)b.hidden=shut;const on=String(+b.dataset.den===here);if(b.getAttribute('aria-pressed')!==on)b.setAttribute('aria-pressed',on);}const out=e.querySelector('[data-den-out]');if(out&&out.hidden!==!inside)out.hidden=!inside;
}
function say(text){const p=at.spots.querySelector('p');if(p){p.textContent=told=text;p.classList.remove('past');}}
function enter(i){
  const v=world(),g=list()[i];if(!v||!g)return;const u=v.grotting;
  if(!(u&&!u.coming)){v.sunOver(Math.max(-23,Math.min(23,g.lat)),g.lon-30);lit=v;}      // by day: a beam of the star stands in the hole
  if(v.grotto(i,u&&!u.coming&&u.which===i?undefined:'hall'))say(`${T(SAY[g.kind])} ${how(g.kind)}${T('Нажмите ещё раз, чтобы пройти дальше. Это место придумано, условия для него взяты из модели планеты.')}`);row();
}
// The journal of finds (journal.js, if the page has it) takes a place once somebody has looked round there with their own hand: the flight of a button is no find.
let hand=0,found=-1;
const KEYS=/^(Key[WASDQE]|Arrow(Up|Down|Left|Right))$/,moved=()=>{const v=world(),u=v&&v.grotting;if(u&&!u.coming&&!hand)hand=Date.now();};
addEventListener('pointermove',e=>{if(e.buttons&&e.target&&e.target.tagName==='CANVAS')moved();},{passive:true});addEventListener('wheel',e=>{if(e.target&&e.target.tagName==='CANVAS')moved();},{passive:true});addEventListener('keydown',e=>{if(KEYS.test(e.code)&&!/^(INPUT|TEXTAREA|SELECT)$/.test(e.target&&e.target.tagName))moved();});
function find(){
  const v=world(),u=v&&v.grotting,q=list(),g=u&&!u.coming&&q[u.which];if(!g){hand=0;found=-1;return;}if(found!==u.which&&found>=0){hand=0;found=-1;}
  if(!hand||found===u.which||Date.now()-hand<1500||!window.GENESIS_JOURNAL)return;found=u.which;
  Promise.resolve(window.GENESIS_JOURNAL.add({sort:'place',id:g.kind,name:NAMES[g.kind],why:SAY[g.kind],from:'model',total:q.length,at:{x:.5,y:.5,tall:.6}})).catch(e=>console.warn(e));
}
function look(){run=0;if(!at)return;row();find();run=setTimeout(look,400);}
addEventListener('genesis:leave',()=>{if(lit)lit.sunOver(null);if(at&&told){const p=at.spots.querySelector('p');if(p&&p.textContent===told)p.textContent='';}lit=at=null;told=open='';was=-1;hand=0;found=-1;clearTimeout(run);run=0;});
addEventListener('genesis:land',e=>{at=e.detail;if(!run)look();});
})();
