// The weather over the place one looks at: a glass button with the sky as it is there, and a row of others to choose from.
//
//   GenesisWeather.mount(parent, {view: () => view});   // -> {box, show(), hide(), words(), look(), dispose()}
//
// The viewer has `weather`, null where a body has none, and `sky(kind)`, null for the true one (examples/world/world.js, docs/weather.md). What is chosen is
// told as chosen: the button wears a ring and the words say so. It stands beside the searchlight (lamp.js) and takes its places from there.
(function(){
'use strict';
const T=(typeof window!=='undefined'&&window.T)||Object.assign((t,v)=>v?t.replace(/\{(\w+)\}/g,(m,k)=>k in v?v[k]:m):t,{num:(x,d=0)=>String(+x.toFixed(d))});
const NEAR=9000;                                   // metres: lower than the tops of the clouds the weather can be seen
const ALOFT=6e4;                                 // where the rain dries up in the air one meets it on the way down, under the clouds
const FAR=3e6;                                     // a chosen one is looked at from above too, and can be taken back there
const cloud='<path d="M9 21.500h13.500a4.700 4.700 0 0 0 .6-9.360A7 7 0 0 0 9.700 11 5.300 5.300 0 0 0 9 21.500z" fill="currentColor"/>',high='<g transform="translate(0 -4)">'+cloud+'</g>',line=d=>'<path d="'+d+'" fill="none" stroke="currentColor" stroke-width="2.100" stroke-linecap="round" stroke-linejoin="round"/>';
const ICONS={
  clear:'<circle cx="16" cy="16" r="5.500" fill="currentColor"/>'+line('M16 4.500v2.500M16 25v2.500M4.500 16H7M25 16h2.500M7.900 7.900l1.800 1.800M22.300 22.300l1.800 1.800M24.100 7.900l-1.800 1.800M9.700 22.300l-1.800 1.800'),
  cloudy:cloud,rain:high+line('M10.500 21l-1.500 5M16.500 21L15 26M22.500 21L21 26'),
  snow:high+line('M10 21.500v5M7.800 22.800l4.400 2.500M12.200 22.800l-4.400 2.500M21 21.500v5M18.800 22.800l4.400 2.500M23.200 22.800l-4.400 2.500'),
  storm:high+line('M17 18.500l-3.500 4.500h4.500l-3 5'),fog:line('M6 10h15M10 15h16M6 20h13M12 25h12'),
  tornado:line('M6 6h20M9 10.500h15M12 15h10M14 19.500h6M16 24h3M16 28h.5'),hurricane:'<circle cx="16" cy="16" r="2.600" fill="none" stroke="currentColor" stroke-width="2.100"/>'+line('M22.500 16a6.500 6.500 0 1 1-6.500-6.500c3.500 0 7-1 9-4M9.500 16a6.500 6.500 0 1 1 6.500 6.500c-3.500 0-7 1-9 4'),
  dust:line('M4 11h14.500a3.300 3.300 0 1 0-3.200-4M4 16h20a3.300 3.300 0 1 1-3.200 4M4 21h9.500a3 3 0 1 1-2.900 3.700')};
// What stands on the button for the weather of a place, and the name of each choice there.
const dries=w=>!!w.layer&&w.layer.endKm>0;
function kind(w){return dries(w)?w.layer.frozen?'snow':'rain':w.tornado?'tornado':w.chosen==='hurricane'?'hurricane':w.dust>.3?'dust':w.fog>.3?'fog':w.storm>.3&&w.fall>.05?'storm':w.fall>.03?w.snow>.5?'snow':'rain':w.cover>.45?'cloudy':'clear';}
const RAIN={water:'Дождь',methane:'Метановый дождь',acid:'Кислотный дождь',ammonia:'Аммиачный дождь',carbonDioxide:'Снег из углекислоты'},SNOW={ammonia:'Аммиачный снег',carbonDioxide:'Снег из углекислоты'};
function choice(w,c){return c==='fall'?w.kind==='methane'?['rain','Метановый дождь']:w.temperatureC<1.3?['snow','Снег']:['rain','Дождь']:[c,{clear:'Ясно',cloudy:'Облачно',storm:'Гроза',fog:'Туман',dust:'Пыльная буря',tornado:'Смерч',hurricane:'Ураган'}[c]];}
function say(w){
  const now=kind(w),name={clear:'Ясно',cloudy:'Облачно',rain:RAIN[w.layer?w.layer.of:w.kind]||'Дождь',snow:w.layer&&SNOW[w.layer.of]||'Снег',storm:'Гроза',fog:'Туман',dust:'Пыльная буря',tornado:'Смерч',hurricane:'Ураган'}[now],wind=Math.max(1,Math.round(w.wind));
  if(dries(w))return T(name)+', '+T('до земли не доходит');
  const parts=[T(name)];if(w.mmH>=.1&&w.fall>.03)parts.push(T('{x} мм/ч',{x:T.num(w.mmH,w.mmH<10?1:0)}));parts.push(T('ветер {x} м/с',{x:T.num(wind)}));return parts.join(', ');
}
const CSS=`.skies{position:absolute;z-index:5;left:var(--edge,20px);bottom:86px;width:56px;height:56px;margin:0 70px;opacity:0;visibility:hidden;transition:opacity .35s,visibility 0s .35s}
.lamp:not(.skies,.ready)~.skies{margin:0}
.skies.ready{opacity:1;visibility:visible;transition:opacity .35s}
.skies button{font:inherit;padding:0;border:0;cursor:pointer;display:grid;place-items:center}
.skies>button{--glass-r:28px;width:56px;height:56px}.skies svg{width:32px;height:32px;display:block}.skies.chosen>button{box-shadow:0 0 0 2px var(--star,#ffe9a3),0 6px 20px #0005}
.skies .row{--glass-r:24px;width:max-content;position:absolute;right:0;bottom:66px;display:grid;gap:4px;padding:8px;color:#f6f8fc}.skies.east .row{right:auto;left:0}.skies.under .row{bottom:auto;top:66px}.skies .row[hidden]{display:none}
.skies .row div{display:grid;grid-template-columns:repeat(4,auto);gap:6px;justify-content:space-between}.skies .row button{width:46px;height:46px}.skies .row svg{width:27px;height:27px}
.skies .row button[aria-checked=true]{background:linear-gradient(160deg,#fffdf0f2,#ffe9a3e6);color:#1b1503}
.skies .row p{margin:2px 6px 0;font-size:13px;line-height:1.3;text-align:center;white-space:nowrap}.skies .row small{display:block;font-size:12px;opacity:.8}
.skies .auto{font-size:15px;font-weight:600}
.skies button:focus-visible{outline:2px solid #fff;outline-offset:3px}
@media(max-width:420px){.skies .row button{width:42px;height:42px}}
@media(prefers-reduced-motion:reduce){.skies,.skies.ready{transition:none}}`;
const REAL='<path d="M16 5.500a8 8 0 0 0-8 8c0 6 8 13 8 13s8-7 8-13a8 8 0 0 0-8-8z" fill="none" stroke="currentColor" stroke-width="2.100" stroke-linejoin="round"/><circle cx="16" cy="13.500" r="2.800" fill="currentColor"/>';      // the place itself
const svg=i=>'<svg viewBox="0 0 32 32" aria-hidden="true">'+i+'</svg>';

function mount(parent,opt){
  if(!document.getElementById('weather-css')){const s=document.createElement('style');s.id='weather-css';s.textContent=CSS;document.head.append(s);}
  const box=document.createElement('div');box.className='lamp skies';box.innerHTML='<button type="button" class="glass" aria-haspopup="true" aria-expanded="false" tabindex="-1"></button><section class="row glass" hidden><div role="radiogroup"></div><p><span></span><small></small></p></section>';parent.append(box);
  const [b,row]=box.children,list=row.querySelector('div'),told=row.querySelector('span'),how=row.querySelector('small');let shown=false,icon='',made='',ready=false;
  const viewer=()=>{const v=opt.view&&opt.view();return v&&v.sky?v:null;};
  function open(x){if(x===!row.hidden)return;if(x){const r=b.getBoundingClientRect();box.classList.toggle('east',r.left<innerWidth/2);box.classList.toggle('under',r.top<150);}row.hidden=!x;b.setAttribute('aria-expanded',x);if(x){look();fit();}}
  // Off the edge of a narrow screen and off the slider of the height there; on a phone on its side, off the left stick too.
  function fit(){row.style.translate='';const q=row.getBoundingClientRect(),low=innerHeight<501;let d=Math.min(0,innerWidth-64-q.right);if(low)d=Math.max(d,140-q.left);if(d)row.style.translate=d+'px';}
  function look(){
    const v=shown?viewer():null,s=v&&v.state(),w=v&&!s.craft&&!s.flying&&s.altitude<FAR?v.weather:null,on=!!w&&(w.choices.length>0||dries(w))&&(!!w.chosen||s.altitude<(dries(w)?ALOFT:NEAR)*(ready?1.15:1));
    if(on!==ready){ready=on;box.classList.toggle('ready',on);b.tabIndex=on?0:-1;if(!on){open(false);if(document.activeElement===b)b.blur();}}
    if(!on)return;
    const k=kind(w);if(k!==icon){icon=k;b.innerHTML=svg(ICONS[k]);}box.classList.toggle('chosen',!!w.chosen);const t=T('Погода')+': '+say(w);if(b.title!==t){b.title=t;b.setAttribute('aria-label',t);}
    if(row.hidden)return;
    const all=[[null,REAL,'Как есть'],...w.choices.map(c=>{const [i,n]=choice(w,c);return [c,ICONS[i],n];})],key=all.map(a=>a[2]).join()+T('Погода');
    if(key!==made){made=key;list.setAttribute('aria-label',T('Погода'));list.replaceChildren(...all.map(([c,i,n])=>{const e=document.createElement('button');e.type='button';e.className='glass-round';e.setAttribute('role','radio');e.innerHTML=svg(i);e.title=T(n);e.setAttribute('aria-label',T(n));e.dataset.kind=c||'';e.onclick=()=>{const v=viewer();if(v){v.sky(c);look();}};return e;}));}
    for(const e of list.children)e.setAttribute('aria-checked',(w.chosen||'')===e.dataset.kind);
    const line=say(w),mark=T(w.chosen?'Эту погоду выбрали вы':'Расчёт по климату и облакам');if(told.textContent!==line)told.textContent=line;if(how.textContent!==mark)how.textContent=mark;
  }
  b.onclick=()=>open(row.hidden);
  const away=e=>{if(!row.hidden&&!box.contains(e.target))open(false);},esc=e=>{if(e.key==='Escape'&&!row.hidden){e.stopPropagation();open(false);b.focus();}};
  addEventListener('pointerdown',away,true);addEventListener('keydown',esc,true);const beat=setInterval(()=>{if(!document.hidden)look();},300);
  return {box,look,open,words(){made='';look();},show(){shown=true;look();},hide(){shown=false;look();},
    dispose(){clearInterval(beat);removeEventListener('pointerdown',away,true);removeEventListener('keydown',esc,true);box.remove();}};
}
const api={mount,kind,choice,say,ICONS,NEAR};if(typeof module!=='undefined'){module.exports=api;return;}
if(window.GenesisWeather)return;window.GenesisWeather=api;
const top=document.querySelector('.explore#top');
if(top){let view=null;const w=api.site=mount(top,{view:()=>view});addEventListener('genesis:leave',()=>{view=null;w.hide();});addEventListener('genesis:land',e=>{view=e.detail.view;w.show();});if(T.onchange)T.onchange(()=>w.words());}
})();
