/* Beautiful places of a planet somebody has put together (examples/world/Grotto.h, docs/own-system.md, «Места»): a button for each, in the row under the picture and before the
 * animals of the planet (wildlife.js). A press leads in, further presses lead on through the place, «Наружу» leads out. */
(()=>{
"use strict";
if(!window.T)return;
const NAMES={glow:'Светящаяся пещера',deep:'Подводный зал',ice:'Ледяной грот',crystal:'Кристальная пещера'};
const SAY={glow:'Пещера с озером под проломом. Светятся грибы и нити на своде.',deep:'Затопленный зал под дном моря. Вход в него сверху, через пролом.',ice:'Грот в леднике. Дневной свет проходит сквозь лёд.',crystal:'Полость в камне, где выросли кристаллы.'};
let at=null,run=0,lit=null,told='';
const world=()=>at&&at.world&&at.world.set==='mine'&&at.view&&at.view.view||null,list=()=>{const v=world();return v&&v.state().body===at.world.id&&v.grottos||[];};
function row(){                             // kept up to date: the planet may be made anew, and the page writes its own row over this one
  const v=world(),q=list(),u=v&&v.grotting,here=u?u.which:-1,inside=!!(u&&!u.coming),key=q.length?[T.code,...q.map(g=>g.kind)].join('|'):'';let e=at.spots.querySelector('div:not(.clock):not(.kinds)');
  if((e&&e.dataset.dens||'')!==key||!!key&&!(e&&e.querySelector('[data-den]'))){
    if(e)for(const b of e.querySelectorAll('[data-den],[data-den-out]'))b.remove();if(!key){if(e)e.dataset.dens='';return;}
    if(!e){e=document.createElement('div');at.spots.prepend(e);}e.dataset.dens=key;at.spots.hidden=false;
    const make=(text,title,press)=>{const b=document.createElement('button');b.type='button';b.textContent=text;b.title=title;b.style.order=-1;b.addEventListener('click',press);e.append(b);return b;};
    q.forEach((g,i)=>{const b=make(T(NAMES[g.kind]),T(SAY[g.kind]),()=>enter(i));b.dataset.den=i;});make(T('Наружу'),'',()=>{const v=world();if(v)v.grotto(null,'out');}).dataset.denOut='';
  }
  if(!e)return;for(const b of e.querySelectorAll('[data-den]')){const on=String(+b.dataset.den===here);if(b.getAttribute('aria-pressed')!==on)b.setAttribute('aria-pressed',on);}const out=e.querySelector('[data-den-out]');if(out&&out.hidden!==!inside)out.hidden=!inside;
}
function say(text){const p=at.spots.querySelector('p');if(p){p.textContent=told=text;p.classList.remove('past');}}
function enter(i){
  const v=world(),g=list()[i];if(!v||!g)return;const u=v.grotting;
  if(!(u&&!u.coming)){v.sunOver(Math.max(-23,Math.min(23,g.lat)),g.lon-30);lit=v;}      // by day: a beam of the star stands in the hole
  if(v.grotto(i,u&&!u.coming&&u.which===i?undefined:'hall'))say(`${T(SAY[g.kind])} ${T('Нажмите ещё раз, чтобы пройти дальше. Это место придумано, условия для него взяты из модели планеты.')}`);row();
}
function look(){run=0;if(!at)return;row();run=setTimeout(look,400);}
addEventListener('genesis:leave',()=>{if(lit)lit.sunOver(null);if(at&&told){const p=at.spots.querySelector('p');if(p&&p.textContent===told)p.textContent='';}lit=at=null;told='';clearTimeout(run);run=0;});
addEventListener('genesis:land',e=>{at=e.detail;if(!run)look();});
})();
