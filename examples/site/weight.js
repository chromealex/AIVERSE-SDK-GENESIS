// One grazer under a gravity you choose: its mass, height and legs change (site.js, `gravity`). A block of the article:
//   const stop=await GenesisWeight(section,planet);   // starts at the planet's own gravity
window.GenesisWeight=async function(section,planet){
const S=window.SITE,D=S.gravity,calm=matchMedia('(prefers-reduced-motion:reduce)').matches;if(!D)return ()=>{};
const esc=s=>String(s??'').replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
const fmt=(x,d=0)=>Number(x).toLocaleString(T.locale,{maximumFractionDigits:d}).replace('-','\u2212');
const mass=kg=>kg>=1000?fmt(kg/1000,1)+' '+T('т'):kg>=10?fmt(kg)+' '+T('кг'):kg>=1?fmt(kg,1)+' '+T('кг'):fmt(kg*1000)+' '+T('г');
const own=p=>p.environment.gravityMilliG/1000,lo=Math.log2(D.values[0]),hi=Math.log2(D.values[D.values.length-1]),pos=g=>(Math.log2(g)-lo)/(hi-lo),legs=k=>2*Number(k.split('/')[3]);
const short=p=>T(p.title.replace(/ \(.*/,'').replace(/ звезды.*/,''));
section.insertAdjacentHTML('beforeend',`<h3>${esc(T('Тяжесть лепит тело'))}</h3><p>${esc(T('Одно и то же травоядное, рассчитанное для разной тяжести. Подвиньте ползунок: меняются масса, рост и число ног. Рейка рядом — два метра.'))}</p>
<div class="view"><canvas role="img" aria-label="${esc(T('Травоядное на фоне равнины, рядом рейка высотой два метра'))}"></canvas><div class="weight-now"><b></b><span></span></div></div>
<label>${esc(T('Тяжесть:'))} <output></output><input type="range" min="0" max="1000"></label><div class="ticks"></div><p class="fine">${esc(T('Меняется только тяжесть, остальное как на Земле. Масса и строение тела посчитаны моделью.'))}</p>`);
const $=q=>section.querySelector(q),input=$('input'),canvas=$('canvas'),ticks=$('.ticks');let stage=null,g=1,raf=0,rest=0;
let last=-1;ticks.innerHTML=S.planets.filter(p=>p.tick===1||p===planet).map(p=>[pos(own(p)),p]).sort((a,b)=>a[0]-b[0]).filter(([x,p])=>{const ok=p===planet||x-last>.14;if(ok)last=x;return ok;}).map(([x,p])=>`<button type="button" data-g="${own(p)}" style="left:${100*x}%">${esc(short(p))}</button>`).join('');
function draw(){
  let i=0;while(i<D.values.length-2&&g>D.values[i+1])i++;
  const t=(Math.log2(g)-Math.log2(D.values[i]))/(Math.log2(D.values[i+1])-Math.log2(D.values[i])),kg=Math.exp(Math.log(D.kg[i])*(1-t)+Math.log(D.kg[i+1])*t),key=D.body[t<.5?i:i+1],b=D.bodies[key];
  if(stage)stage.show(b,Math.cbrt(kg/b.kg)).catch(console.warn);
  $('.weight-now b').textContent=mass(kg);$('.weight-now span').textContent=T.n(legs(key),'нога')+', '+T(key.includes('/fur/')?'шерсть':'чешуя');$('output').textContent=fmt(g,2)+' g';input.setAttribute('aria-valuetext',`${fmt(g,2)} g, ${mass(kg)}`);
}
const set=x=>{g=Math.max(D.values[0],Math.min(D.values[D.values.length-1],x));input.value=1000*pos(g);draw();};
input.addEventListener('input',()=>{cancelAnimationFrame(raf);g=Math.pow(2,lo+(hi-lo)*input.value/1000);draw();});
ticks.addEventListener('click',e=>{const b=e.target.closest('[data-g]');if(!b)return;const a=pos(g),z=pos(+b.dataset.g),t0=performance.now();cancelAnimationFrame(raf);
  (function run(){const u=calm?1:Math.min(1,(performance.now()-t0)/900),k=u*u*(3-2*u);set(Math.pow(2,lo+(hi-lo)*(a+(z-a)*k)));if(u<1)raf=requestAnimationFrame(run);})();});
set(own(planet));
// The animal beside its pole is drawn by the engine (examples/stage, docs/stage.md); the other bodies come once the first one stands.
try{const V=window.GENESIS_V||'';if(!window.GenesisStage)await new Promise((ok,no)=>{const e=document.createElement('script');e.src='stage/stage.js'+V;e.onload=ok;e.onerror=()=>no(new Error('stage.js'));document.head.append(e);});
  stage=await window.GenesisStage.field(canvas,{calm});draw();canvas.classList.add('on');rest=setTimeout(()=>Object.values(D.bodies).forEach(b=>stage.get(b).catch(console.warn)),1500);}catch(e){console.warn(e);}
return ()=>{cancelAnimationFrame(raf);clearTimeout(rest);if(stage&&stage.dispose)stage.dispose();};
};
