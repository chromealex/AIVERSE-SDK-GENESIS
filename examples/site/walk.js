// The walk beside the animals of one planet as a block for any page of the site:
//
//   const {walk,WALKS}=await import('../walk.js'+(window.GENESIS_V||''));
//   const w=await walk(element,'earth');      // null: this planet has no walk
//   w.close();                                // when the page moves on to another planet
//
// The page needs i18n.js (T) and nothing else: styles, texts and scene come from here. AIVERSE draws it (walk-live.js). The scene
// loads when the block is about to be seen. The block is as wide as its element; --walk-height sets its height.
const HOME=new URL('.',import.meta.url).href,V=window.GENESIS_V||'';
export const WALKS=['earth','planet-of-an-f-star-hypothetical','kepler-452b','super-earth-of-a-k-star-hypothetical'];

const CSS=`.walking .scene-names{visibility:hidden}.gwalk{position:relative;height:var(--walk-height,clamp(460px,82svh,900px));overflow:hidden;background:#0b1226;color:#0b1226;container-type:inline-size;font-size:17px;line-height:1.45}
.gwalk canvas,.gwalk .veil{position:absolute;inset:0;width:100%;height:100%;display:block}.gwalk .veil{background:#b9d3ea center/cover;pointer-events:none}
.gwalk .load{position:absolute;z-index:1;left:clamp(14px,2.4cqw,36px);bottom:16px;display:flex;align-items:center;gap:10px;margin:0;font-size:14px;color:#fff;font-variant-numeric:tabular-nums}.gwalk .load i{width:120px;height:3px;border-radius:2px;background:linear-gradient(#fff 0 0) 0/var(--done,0%) 100% no-repeat #ffffff50}.gwalk [hidden]{display:none}
.gwalk:has(.fine:not(:empty),.load:not([hidden]))::after{content:"";position:absolute;inset:auto 0 0;height:88px;background:linear-gradient(transparent,#0b1226a8 70%);pointer-events:none}
.gwalk .told{position:absolute;left:clamp(10px,2.4cqw,36px);top:clamp(10px,2.4cqw,36px);max-width:min(440px,calc(100cqw - 20px));box-sizing:border-box;margin:0;padding:14px 18px 15px;color:#f6f8fc}
.gwalk .told.glass{position:absolute;--glass-r:18px}.gwalk .told b{display:block;font-size:clamp(20px,2cqw,27px);line-height:1.2;font-weight:600}.gwalk .told p{margin:6px 0 0;max-width:44ch;color:inherit;font-size:16px}
.gwalk .fine{position:absolute;z-index:1;left:clamp(14px,2.4cqw,36px);right:clamp(14px,2.4cqw,36px);bottom:12px;margin:0;max-width:124ch;font-size:13px;line-height:1.4;color:#fff}
.gwalk .tag{position:absolute;left:0;top:0;padding:6px 13px;border-radius:99px;background:var(--pill,#10162699);box-shadow:var(--pill-rim,none);color:#f6f8fc;font-size:15px;font-weight:500;line-height:1.3;text-decoration:none;white-space:nowrap;will-change:transform}
.gwalk a.tag:hover,.gwalk a.tag:focus-visible{background:#fffffff0;color:#0a0f1f}.gwalk .tag span{font-weight:400;opacity:.75}
@container (max-width:640px){.gwalk .told p{font-size:15px}.gwalk .fine{font-size:12px}.gwalk .tag{font-size:14px;padding:5px 11px}}`;

const esc=s=>String(s??'').replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
const mass=kg=>kg>=1000?T.num(kg/1000,1)+' '+T('т'):kg>=10?T.num(kg)+' '+T('кг'):kg>=1?T.num(kg,1)+' '+T('кг'):T.num(kg*1000)+' '+T('г');
const air=pa=>T.num(pa/101325,pa<5000?3:pa<1e6?1:0)+' '+T('атм');
const label=a=>`${esc(T(a.label))} <span>${a.latin?`<i lang="la">${esc(a.latin)}</i>, `:''}${mass(a.kg)}</span>`;
let list;

function words(p){
  if(p.cast.real)return [T('Настоящие жители'),T('Национальный парк Амбосели, Кения. На горизонте Килиманджаро, до него 46 км. Рядом идут его настоящие обитатели в настоящий рост.'),''];
  const big=p.cast.animals.reduce((x,y)=>x.kg>y.kg?x:y);
  return [T('Расчёт: кто мог бы здесь жить'),T('{t} °C, {p}, тяжесть {g} g. Самое крупное травоядное весит {m}.',{t:T.num(p.surfaceC),p:air(p.environment.pressurePa),g:T.num(p.environment.gravityMilliG/1000,2),m:mass(big.kg)}),
    T('Облик условный: жизнь здесь не обнаружена')];
}

export async function walk(host,slug){
  if(!WALKS.includes(slug))return null;
  list=list||fetch(HOME+'walk/walks.json'+V).then(r=>{if(!r.ok)throw new Error('walks.json '+r.status);return r.json();});
  let p;try{p=(await list)[slug];}catch(e){list=null;throw e;}
  if(!p)return null;
  if(!document.getElementById('gwalk-css'))document.head.append(Object.assign(document.createElement('style'),{id:'gwalk-css',textContent:CSS}));
  const box=document.createElement('section'),$=s=>box.querySelector(s);box.className='gwalk';
  box.innerHTML='<canvas></canvas><div class="veil"></div><div class="tags"></div><div class="told glass window"><b></b><p></p></div><p class="fine"></p><p class="load" hidden><span></span><i></i></p>';host.append(box);
  // A frame of the same place from the first moment; the live picture comes in its stead when it is ready, and it stays if that one never comes.
  $('.veil').style.backgroundImage=`url("${HOME}world/walk/${p.live}.jpg")`;
  let scene=null,closed=false;
  const write=()=>{if(closed)return;const w=words(p);$('.told b').textContent=w[0];$('.told p').textContent=w[1];$('.fine').textContent=w[2];$('.load span').textContent=T('Догружаются детали');box.setAttribute('aria-label',w[0]);if(scene)scene.name();};
  write();T.onchange?.(write);
  // Scrolling past the block is a few steps to the side.
  const along=()=>{if(!scene)return;const r=box.getBoundingClientRect();scene.along(Math.max(0,Math.min(1,(innerHeight-r.top)/(innerHeight+r.height))));};
  addEventListener('scroll',along,{passive:true,capture:true});
  // Without WebGL 2, or when the scene does not come: the frame alone. progress(null): nothing more is on its way.
  const progress=x=>{const e=$('.load');e.hidden=x==null;if(x!=null)e.style.setProperty('--done',Math.round(x*100)+'%');},flat=()=>{progress(null);const v=$('.veil').style;v.transition='none';v.opacity=1;};
  const seen=new IntersectionObserver(async es=>{
    if(!es.some(e=>e.isIntersecting))return;seen.disconnect();
    if(window.GENESIS_SCENE==='old')return flat();      // the old viewer holds the page: two scenes are too much for a phone
    try{
      const m=await import('./walk-live.js'+V);if(closed)return;
      const s=await m.mount({canvas:$('canvas'),veil:$('.veil'),tags:$('.tags'),told:$('.told'),planets:[p],calm:matchMedia('(prefers-reduced-motion:reduce)').matches,base:HOME,label,flat,progress});
      if(closed)return s.close();scene=s;}
    catch(e){if(closed)return;console.warn(e);flat();}
  },{rootMargin:'60% 0px'});seen.observe(box);
  return {element:box,close(){closed=true;seen.disconnect();removeEventListener('scroll',along,{capture:true});scene?.close();box.remove();}};
}
