// How sharp the picture is: a small plate at the top while the view is still being made finer.
//
//   const d = GenesisDetail.mount(parent, {view: () => view, idle: () => false}); d.words(); d.dispose();
//
// `view` is GenesisOrbit, GenesisSolar or GenesisMoon; while `idle` answers true nothing is said. The share is what is on
// the screen, not a guess of time: how fine the drawn ground is against its final detail, and how many of the files
// the view asked for have come. Files are counted at fetch(), so a new layer of the viewer needs nothing for it.
// Any other source, the AIVERSE engine above all, answers `loading` itself: {share: 0..1, lost} while the picture is not
// final, null when it is. Then nothing else is asked of it; examples/site/moon.js does so for the lunar demo.
// On the main screen it mounts itself at the top, under the clock of the place (on a phone beside it); space.js mounts it for the way down from the atlas.
(function(){
'use strict';
const T=window.T||Object.assign(t=>t,{locale:'ru-RU'}),clamp=(x,a,b)=>Math.max(a,Math.min(b,x));
const PART=/\.(bin|webp|jpe?g|png|glb|pack|gz)(\?|$)/i,LATE=600,STUCK=60000,DECODE=250;
const files=new Map();                          // window -> {open, came, asked}

// Counts the pictures and models a page asks for. A file has come when its last byte has: the browser reports that as a
// `resource` entry. It then gets a moment to be unpacked.
function watch(win){
  if(files.has(win)||!win.fetch)return;const f={open:new Map(),asked:0,came:0},own=win.fetch;files.set(win,f);
  const end=(url,ms)=>{const l=f.open.get(url);if(!l||l.done)return;l.done=true;win.setTimeout(()=>{f.open.delete(url);f.came++;},ms);};
  win.fetch=function(input,o){
    const p=own.apply(this,arguments);let url='';try{url=new URL(input&&input.url||input,win.document.baseURI).href;}catch(e){return p;}
    if(!PART.test(url)||f.open.has(url))return p;if(!f.open.size)f.asked=f.came=0;f.open.set(url,{at:Date.now()});f.asked++;p.catch(()=>end(url,0));return p;
  };
  try{new win.PerformanceObserver(l=>{for(const e of l.getEntries())end(e.name,DECODE);}).observe({type:'resource'});}catch(e){win.fetch=own;files.delete(win);}
}
function arriving(win){
  const f=files.get(win);if(!f)return null;const now=Date.now();for(const [u,l] of f.open)if(now-l.at>STUCK){f.open.delete(u);f.came++;}
  return f.open.size?{share:f.came/Math.max(1,f.asked)}:null;
}
// One reading of a view: null when it is as sharp as it gets.
function read(v,memo){
  if(!v)return null;const parts=[];
  if('loading' in v){if(v.loading)parts.push(v.loading);}
  else{
    const g=v.stage||v,s=v.state();                                                // the planet inside GenesisSolar
    const at=[s.lat,s.lon,Math.log(s.distance)].map(x=>(+x).toFixed(s.orbit?0:3)).join();if(at!==memo.at){memo.at=at;memo.best=0;memo.frame=g.frames;}   // a camera at rest only gains
    if(g.pending>0)parts.push({share:memo.best=g.frames===memo.frame?0:Math.max(memo.best,g.sharpness||0)});
    if(!s.orbit){const f=arriving(window);if(f)parts.push(f);}                      // far away files are only fetched ahead
  }
  return parts.length?{share:clamp(Math.min(...parts.map(p=>p.share)),0,.99),lost:parts.some(p=>p.lost)}:null;
}
const CSS=`.detail{position:absolute;right:0;top:calc(100% + 12px);width:max-content;color:#f3f6fb;font-size:14px;line-height:1.3;text-align:right;text-shadow:0 0 6px #000,0 0 2px #000;opacity:0;transition:opacity .35s;pointer-events:none}
.detail.on{opacity:1}.detail b{font-weight:500;font-variant-numeric:tabular-nums;display:inline-block;min-width:2.6em}
.detail i{display:block;height:3px;margin-top:6px;border-radius:3px;background:#ffffff40;overflow:hidden;box-shadow:0 0 6px #0008}
.detail i::before{content:"";display:block;height:100%;width:100%;border-radius:3px;background:var(--star,#fff6e0);transform:scaleX(var(--share,0));transform-origin:0 50%;transition:transform .25s}
.detail.wait i{animation:detail 1.4s ease-in-out infinite}@keyframes detail{50%{background:#ffffff80}}
.explore>.detail{z-index:6;right:auto;bottom:auto;top:76px;left:50%;transform:translateX(-50%);padding:8px 18px 10px;border-radius:16px;background:var(--window);box-shadow:var(--rim),0 6px 20px #0005;-webkit-backdrop-filter:blur(14px) saturate(1.6);backdrop-filter:blur(14px) saturate(1.6);font-size:15px;text-align:center;white-space:nowrap}
.explore.slim>.detail{padding:6px 12px 7px;border-radius:13px;font-size:12px}.explore.slim>.detail i{margin-top:4px}
.detail.alone{position:fixed;z-index:61;right:20px;top:50%}
@media(prefers-reduced-motion:reduce){.detail.wait i{animation:none}.detail,.detail i::before{transition:none}}`;
let styled=false;
function mount(parent,o){
  if(!styled){styled=true;const s=document.createElement('style');s.textContent=CSS;document.head.append(s);}
  const box=document.createElement('div');box.className='detail'+(o.alone?' alone':'');box.setAttribute('role','progressbar');box.setAttribute('aria-hidden','true');
  box.innerHTML='<span></span> <b></b><i></i>';parent.append(box);const [say,num]=box.children;
  let since=0,last=0,on=false,drawn='',memo={},was=null,view=null;
  const shares={},put=(text,share)=>{const n=share==null?'':(shares[T.locale]=shares[T.locale]||new Intl.NumberFormat(T.locale,{style:'percent'})).format(share),k=text+n;if(k===drawn)return;drawn=k;say.textContent=text;num.textContent=n;num.hidden=!n;
    box.setAttribute('aria-label',text);box.setAttribute('aria-valuenow',Math.round((share??1)*100));box.style.setProperty('--share',share??1);};
  const show=x=>{if(x===on)return;on=x;box.classList.toggle('on',x);box.setAttribute('aria-hidden',!x);};
  function look(){
    if(document.hidden)return;const now=performance.now(),v=o.idle&&o.idle()?null:o.view();if(v!==view){view=v;memo={};}
    let r=null;try{r=read(v,memo);}catch(e){}   // between two worlds a view has no state yet
    if(!v){since=0;show(false);return;}
    if(r){since=since||now;last=now;was=r;box.classList.add('wait');if(on||now-since>LATE)put(T(r.lost?'Не загрузилось, пробуем ещё раз':'Догружаются детали'),Math.floor(r.share*100)/100),show(true);return;}
    if(now-last<350)return;since=0;if(!on)return;                                    // the next step down often follows at once
    box.classList.remove('wait');put(T('Детали загружены'),null);if(now-last>1700)show(false);
  }
  const beat=setInterval(look,100);
  return {box,look,words(){drawn='';if(on&&was)look();},dispose(){clearInterval(beat);box.remove();}};
}
const api=window.GenesisDetail={mount,watch,arriving,read};
if(typeof module!=='undefined')module.exports=api;else watch(window);
const top=typeof document!=='undefined'&&document.querySelector('.explore#top');
if(top){const E=()=>window.GENESIS_EXPLORE,sky=top.querySelector('#sky');
  // Its place: under the clock, in the middle of the picture; on a phone in the row of the clock, between it and the button of the facts.
  const rect=q=>{const e=top.querySelector(q),r=e&&e.getBoundingClientRect();return r&&r.width&&getComputedStyle(e).visibility!=='hidden'?r:null;};
  const put=()=>{const t=top.getBoundingClientRect(),own=line.box.getBoundingClientRect(),day=rect('.daytime'),bar=rect('.bar'),slim=top.classList.contains('slim'),wide=day&&day.width>t.width*.6;let x=t.left+t.width/2,y=(bar?bar.bottom:t.top+48)+8;
    if(slim){const about=rect('.stars>.to-seek')||rect('.to-facts'),heat=rect('.thermo'),pull=rect('.lift .pull'),name=rect('.where'),low=Math.max(day&&!wide?day.right:t.left,name&&name.top<y+own.height&&name.bottom>y?name.right:t.left),end=[about,heat,pull].filter(r=>r&&r.top<y+own.height&&r.bottom>y).reduce((m,r)=>Math.min(m,r.left),t.right);if(wide)y=day.bottom+6;else if(end-low>own.width+8)x=(low+end)/2;else{y=Math.max(day?day.bottom:y,(rect('.epochs')||{bottom:y}).bottom,(rect('.g-fall.at')||{bottom:y}).bottom,name?name.bottom:y)+6;if(heat&&heat.top<y+own.height&&heat.left<x+own.width/2+70)x=t.left+own.width/2+12;}}
    else{const v=E()&&E().view,a=v&&v.anchor;if(day){x=day.left+day.width/2;y=day.bottom+10;}else if(a&&isFinite(a.x))x=t.left+a.x*t.width;for(const g of [rect('.galaxy'),rect('.arcs'),rect('.g-in')])if(g&&g.top<y+own.height&&g.bottom>y&&g.left<x+own.width/2+8&&g.right>x-own.width/2-8)y=g.bottom+8;}
    x=clamp(x,t.left+own.width/2+8,t.right-own.width/2-8);line.box.style.left=Math.round(x-t.left)+'px';line.box.style.top=Math.round(y-t.top)+'px';};
  const line=api.site=mount(top,{view:()=>E()&&E().view,idle:()=>!E()||!sky.classList.contains('on')||!!(E().flight&&E().flight.flying)});
  // Its class is written ten times a second while something loads: it is put to its place when it appears, not at every writing, each of which is a new layout of the page.
  let there=false;new MutationObserver(()=>{const on=line.box.classList.contains('on');if(on&&!there)put();there=on;}).observe(line.box,{attributes:true,attributeFilter:['class']});setInterval(()=>{if(line.box.classList.contains('on')&&!document.hidden)put();},500);addEventListener('resize',put);
  addEventListener('load',()=>{const day=top.querySelector('.daytime');if(day&&window.ResizeObserver)new ResizeObserver(()=>{if(line.box.classList.contains('on'))put();}).observe(day);});   // the clock unfolds under the mouse
  if(T.onchange)T.onchange(()=>line.words());}
})();
