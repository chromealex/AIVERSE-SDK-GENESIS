// "All worlds": every body of the wheel as it looks from space, a few words about it and where to go next.
// Bodies come from explore.js (atlas planets, and the Solar System when solar/bodies.json is there).
{
const ABOUT={
  'earth':'Дом и точка отсчёта. Рельеф измерен, а растения и зверей модель вывела сама из климата и тяжести.',
  'planet-of-an-f-star-hypothetical':'Придумана для сравнения: вторая Земля у более горячей и яркой звезды. Год здесь длится два с половиной земных.',
  'kepler-452b':'Тяжёлый мир у звезды, похожей на Солнце. Почти весь под океаном, а травоядным под такой тяжестью нужны шесть ног.',
  'super-earth-of-a-k-star-hypothetical':'Придумана для сравнения: большая планета у оранжевой звезды, с тёплым океаном и плотным воздухом.',
  'toi-700d':'Всегда повёрнута к красной звезде одной стороной. На свету хватает тепла растениям, но кислорода для зверей нет.',
  'proxima-b':'Экзопланета у ближайшей к нам звезды. Одна сторона всегда освещена, другая замёрзла. На свету могли бы расти растения.',
  'proxima-b-infrared':'Тот же мир, но растения ловят инфракрасный свет: у красной звезды его больше всего.',
  'mars':'Холодная пустыня, где воздух почти в 170 раз тоньше земного. Если жизнь и есть, то это микробы под поверхностью.',
  'trappist-1e':'Каменный мир у крошечной красной звезды. По расчёту звезда сдула почти весь его воздух, и жизни здесь не удержаться.',
  'trappist-1e-atmosphere-retained':'Что было бы, сохрани TRAPPIST-1 e свой воздух: океан, местами 20 °C и растения.',
  'venus':'По размеру почти двойник Земли, по климату печь: 464 °C и давление в 91 атмосферу под сплошными облаками.',
};
const box=document.querySelector('#gallery');let E=null;
const esc=s=>String(s??'').replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
const num=(x,d=0)=>Number(x).toLocaleString(T.locale,{maximumFractionDigits:d}).replace('-','\u2212');
const air=pa=>pa<1?T('без воздуха'):num(pa/101325,pa<1000?3:pa<1e4?2:pa<1e6?1:0)+' '+T('атм');
const FAIL="this.style.visibility='hidden'";
function body(w,moons){
  // Size on the page follows the size of the world, squeezed so that Jupiter and Ceres share a row.
  const big=Math.max(.5,Math.min(1,.78+.24*Math.log10((w.radiusKm||6371)/6371)*1.4));
  const facts=[w.meanC!=null&&num(w.meanC)+' °C',w.gravity&&num(w.gravity,2)+' g',w.pressurePa!=null&&air(w.pressurePa)].filter(Boolean);
  const pair=E.pairOf(w);
  return `<a class="globe" href="#${esc(w.id)}" data-go="${esc(w.id)}" tabindex="-1" aria-hidden="true"><img src="${esc(w.thumb)}" alt="" loading="lazy" width="512" height="512" style="width:${Math.round(100*big)}%" onerror="${FAIL}"></a>
<h3>${esc(w.title)}</h3>${w.sub&&!pair?`<p class="kind">${esc(w.sub)}</p>`:''}${pair?`<div class="pair">${pair.map(([id,t])=>`<button type="button" data-pair="${esc(id)}" aria-pressed="${id===w.id}">${esc(T(t))}</button>`).join('')}</div>`:''}<p>${esc(ABOUT[w.id]?T(ABOUT[w.id]):w.line)}</p><p class="nums">${facts.map(t=>`<span>${t}</span>`).join('')}</p>
<p class="ways"><a href="#${esc(w.id)}" data-go="${esc(w.id)}">${T('Рассмотреть')}</a>${w.atlas?`<a href="atlas/#${esc(w.id)}">${T('Открыть атлас')}</a>`:''}</p>
${moons.length?`<div class="moons" aria-label="${T('Спутники')}">${moons.map(m=>`<a href="#${esc(m.id)}" data-go="${esc(m.id)}"><img src="${esc(m.thumb)}" alt="" loading="lazy" width="56" height="56" onerror="${FAIL}">${esc(m.title)}</a>`).join('')}</div>`:''}`;
}
const card=(w,moons)=>`<article class="body">${body(w,moons)}</article>`;
function draw(){
  E=window.GENESIS_EXPLORE;const all=E.worlds,sets=[['solar','Солнечная система'],['far','У других звёзд']];
  box.innerHTML=sets.map(([k,t])=>{const main=E.sorted(k);
    return main.length?`<h3 class="set">${T(t)}</h3><div class="bodies">${main.map(w=>card(w,all.filter(m=>m.parent===w.id))).join('')}</div>`:'';}).join('');
}
// One planet, two answers: the card turns into the other one in place
box.addEventListener('click',e=>{const b=e.target.closest('[data-pair]');if(!b||b.getAttribute('aria-pressed')==='true')return;
  const c=b.closest('.body'),w=E.worlds.find(x=>x.id===b.dataset.pair),im=c.querySelector('.globe img'),old=im.cloneNode();c.innerHTML=body(w,[]);old.className='was';c.querySelector('.globe').append(old);setTimeout(()=>old.remove(),900);c.querySelector(`[data-pair="${w.id}"]`).focus({preventScroll:true});});
box.addEventListener('click',e=>{const a=e.target.closest('[data-go]');if(!a||e.ctrlKey||e.metaKey||e.button)return;e.preventDefault();
  E.go(a.dataset.go);scrollTo({top:0,behavior:matchMedia('(prefers-reduced-motion:reduce)').matches?'auto':'smooth'});});
if(window.GENESIS_EXPLORE)draw();addEventListener('genesis-worlds',draw);   // again when the language changes
}
