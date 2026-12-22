// The walk beside the animals of one planet as a block for any page of the site:
//
//   const {walk,WALKS}=await import('../walk.js'+(window.GENESIS_V||''));
//   const w=await walk(element,'earth');      // null: this planet has no walk
//   w.close();                                // when the page moves on to another planet
//
// The page needs i18n.js (T), an import map for three and nothing else: styles, texts and scene come from here. The scene
// loads when the block is about to be seen. The block is as wide as its element; --walk-height sets its height.
const HOME=new URL('.',import.meta.url).href,V=window.GENESIS_V||'';
export const WALKS=['earth','planet-of-an-f-star-hypothetical','kepler-452b','super-earth-of-a-k-star-hypothetical'];

const CSS=`.gwalk{position:relative;height:var(--walk-height,clamp(460px,82svh,900px));overflow:hidden;background:#0b1226;color:#0b1226;container-type:inline-size;font-size:17px;line-height:1.45}
.gwalk canvas,.gwalk .veil{position:absolute;inset:0;width:100%;height:100%;display:block}.gwalk .veil{background:#b9d3ea;pointer-events:none}
.gwalk::after{content:"";position:absolute;inset:auto 0 0;height:88px;background:linear-gradient(transparent,#0b1226a8 70%);pointer-events:none}
.gwalk .told{position:absolute;left:clamp(10px,2.4cqw,36px);top:clamp(10px,2.4cqw,36px);max-width:min(440px,calc(100cqw - 20px));box-sizing:border-box;margin:0;padding:14px 18px 15px;border-radius:16px;background:#ffffffe0}
.gwalk .told b{display:block;font-size:clamp(20px,2cqw,27px);line-height:1.2;font-weight:600}.gwalk .told p{margin:6px 0 0;max-width:44ch;color:inherit;font-size:16px}
.gwalk .fine{position:absolute;z-index:1;left:clamp(14px,2.4cqw,36px);right:clamp(14px,2.4cqw,36px);bottom:12px;margin:0;max-width:124ch;font-size:13px;line-height:1.4;color:#fff}
.gwalk .tag{position:absolute;left:0;top:0;padding:6px 13px;border-radius:99px;background:#fffffff0;color:#0b1226;font-size:15px;font-weight:500;line-height:1.3;text-decoration:none;white-space:nowrap;will-change:transform}
.gwalk a.tag:hover,.gwalk a.tag:focus-visible{background:#0b1226;color:#fff}.gwalk .tag span{font-weight:400;opacity:.75}
@container (max-width:640px){.gwalk .told p{font-size:15px}.gwalk .fine{font-size:12px}.gwalk .tag{font-size:14px;padding:5px 11px}}`;

const esc=s=>String(s??'').replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
const mass=kg=>kg>=1000?T.num(kg/1000,1)+' '+T('т'):kg>=10?T.num(kg)+' '+T('кг'):kg>=1?T.num(kg,1)+' '+T('кг'):T.num(kg*1000)+' '+T('г');
const air=pa=>T.num(pa/101325,pa<5000?3:pa<1e6?1:0)+' '+T('атм');
const label=a=>`${esc(T(a.label))} <span>${a.latin?`<i lang="la">${esc(a.latin)}</i>, `:''}${mass(a.kg)}</span>`;
let list;

function words(p){
  if(p.cast.real)return [T('Настоящие жители'),T('Национальный парк Амбосели, Кения. На горизонте Килиманджаро, до него 46 км. Рядом идут его настоящие обитатели в настоящий рост.'),
    T('Место и звери настоящие, модели сделаны в Blender. Рельеф: SRTM, Terrain Tiles.')];
  const big=p.cast.animals.reduce((x,y)=>x.kg>y.kg?x:y);
  return [T('Расчёт: кто мог бы здесь жить'),T('{t} °C, {p}, тяжесть {g} g. Самое крупное травоядное весит {m}.',{t:T.num(p.surfaceC),p:air(p.environment.pressurePa),g:T.num(p.environment.gravityMilliG/1000,2),m:mass(big.kg)}),
    T('Размеры, число ног, покров и цвет посчитала модель. Морды, узор и пейзаж дорисованы.')];
}

export async function walk(host,slug){
  if(!WALKS.includes(slug))return null;
  list=list||fetch(HOME+'walk/walks.json'+V).then(r=>{if(!r.ok)throw new Error('walks.json '+r.status);return r.json();});
  let p;try{p=(await list)[slug];}catch(e){list=null;throw e;}
  if(!p)return null;
  if(!document.getElementById('gwalk-css'))document.head.append(Object.assign(document.createElement('style'),{id:'gwalk-css',textContent:CSS}));
  const box=document.createElement('section'),$=s=>box.querySelector(s);box.className='gwalk';
  box.innerHTML='<canvas></canvas><div class="veil"></div><div class="tags"></div><div class="told"><b></b><p></p></div><p class="fine"></p>';host.append(box);
  let scene=null,closed=false;
  const write=()=>{if(closed)return;const w=words(p);$('.told b').textContent=w[0];$('.told p').textContent=w[1];$('.fine').textContent=w[2];$('canvas').setAttribute('aria-label',w[0]);if(scene)scene.name();};
  $('canvas').setAttribute('role','img');write();T.onchange?.(write);
  // Scrolling past the block is a few steps to the side.
  const along=()=>{if(!scene)return;const r=box.getBoundingClientRect();scene.along(Math.max(0,Math.min(1,(innerHeight-r.top)/(innerHeight+r.height))));};
  addEventListener('scroll',along,{passive:true,capture:true});
  // Without WebGL: the same animals as pictures.
  const flat=()=>{$('.tags').innerHTML=`<div style="position:absolute;inset:auto 0 14%;display:flex;justify-content:center;height:46%">${p.cast.animals.filter(a=>a.png).map(a=>`<img alt="${esc(T(a.label))}" src="${esc(HOME+a.png)}" style="height:100%;object-fit:contain;flex:0 1 30%">`).join('')}</div>`;};
  const seen=new IntersectionObserver(async es=>{
    if(!es.some(e=>e.isIntersecting))return;seen.disconnect();
    const o={canvas:$('canvas'),veil:$('.veil'),tags:$('.tags'),told:$('.told'),planets:[p],calm:matchMedia('(prefers-reduced-motion:reduce)').matches,base:HOME,label};
    // The live place on AIVERSE where the site carries the engine, else the photographed one. A canvas that met one kind of context gives no other.
    const open=async file=>{const m=await import(file+V);if(closed)return;const s=await m.mount(o);if(closed)return s.close();scene=s;await s.show(0);along();};
    try{
      if(p.live)try{return await open('./walk-live.js');}catch(e){if(closed)return;console.warn(e);scene?.close();scene=null;const c=o.canvas.cloneNode();c.removeAttribute('id');o.canvas.replaceWith(c);o.canvas=c;}
      await open('./diorama.js');}
    catch(e){if(closed)return;console.warn(e);flat();}
  },{rootMargin:'60% 0px'});seen.observe(box);
  return {element:box,close(){closed=true;seen.disconnect();removeEventListener('scroll',along,{capture:true});scene?.close();box.remove();}};
}
