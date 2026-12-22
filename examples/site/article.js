// The article about the chosen world, the «Atlas» tab of the main screen: the planet stands aside, the text scrolls.
//   const article=GenesisArticle(element,{gauges,worlds,family,visit,open,onpick});
//   article.show(world, species);  article.leave();  article.speak();   the page's words in another language: speak()
// The text comes from stories/<language>.json, the numbers are the panel of the main screen itself (it moves in here),
// places from the world, spacecraft from craft/<body>.json, life from atlas/life.js, the past and the future from atlas/time.js.
(()=>{
'use strict';
const V=window.GENESIS_V||'',S=window.SITE,esc=s=>String(s??'').replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
const calm=matchMedia('(prefers-reduced-motion:reduce)').matches,thin=()=>innerWidth<821;
const once={};
const json=u=>once[u]=once[u]||fetch(u+V).then(r=>r.ok?r.json():null).catch(()=>null);
const script=u=>once[u]=once[u]||new Promise((ok,no)=>{const s=document.createElement('script');s.src=u+V;s.onload=ok;s.onerror=()=>{delete once[u];no(new Error(u));};document.head.append(s);});
const year=s=>s?String(s).slice(0,4):'';
window.GenesisArticle=function(el,{gauges,worlds,family,visit,open,onpick,age}){
  let now=null,turn=0,life=null,time=null,watch=null,aged=false;const home=gauges.parentNode,after=gauges.nextSibling;
  const bring=(e,behavior=calm?'auto':'smooth')=>{const box=thin()?document.scrollingElement:el;box.scrollTo({top:box.scrollTop+e.getBoundingClientRect().top-(thin()?0:el.getBoundingClientRect().top)-10,behavior});};
  const near=(e,fn)=>{const io=new IntersectionObserver(es=>{if(es.some(x=>x.isIntersecting)){io.disconnect();fn();}},{root:thin()?null:el,rootMargin:'700px 0px'});io.observe(e);watch.push(()=>io.disconnect());};
  const part=(id,title,html='')=>{const s=document.createElement('section');s.id='a-'+id;s.className='part '+id;s.innerHTML=(title?`<h3>${esc(title)}</h3>`:'')+html;el.append(s);return s;};
  function clean(){if(watch)watch.forEach(f=>f());watch=[];if(life)life.clear();if(aged){aged=false;age()(null);}life=time=null;if(el.contains(gauges))home.insertBefore(gauges,after);el.textContent='';}
  function contents(){                       // a short way to each part of a long article
    const nav=el.querySelector('.contents'),list=[...el.querySelectorAll('.part')].filter(s=>s.dataset.name&&!s.hidden);nav.hidden=list.length<3;
    nav.innerHTML=list.map(s=>`<button type="button" data-to="${s.id}">${esc(s.dataset.name)}</button>`).join('');
  }
  async function show(w,species){
    const me=++turn;now=w;clean();el.scrollTop=0;el.classList.remove('in');void el.offsetWidth;el.classList.add('in');
    const top=document.createElement('div');top.className='opening';top.innerHTML=`${w.sub?`<p class="kind">${esc(w.sub)}</p>`:''}<h2></h2><p class="lead"></p><nav class="contents" aria-label="${esc(T('Содержание статьи'))}" hidden></nav>`;
    top.querySelector('h2').textContent=w.title;top.querySelector('.lead').textContent=w.about||w.line;el.append(top);
    const numbers=part('numbers','');numbers.dataset.name=T('В числах');numbers.append(gauges);dispatchEvent(new Event('genesis:panel'));
    const [told,all,craft]=await Promise.all([json(`stories/${T.code}.json`),family(w),S.craft&&(w.solar||w.set==='solar')?json('craft/index.json').then(i=>i&&i[w.id]?json(`craft/${w.id}.json`):null):null]);if(me!==turn)return;
    const text=told&&(told[w.id]||told[w.like]);
    if(text)text.forEach(([h,...p],i)=>{const s=part('story',h,p.map(t=>`<p>${esc(t)}</p>`).join(''));s.id='a-story'+i;if(!i)s.dataset.name=T('О планете');if(!i&&w.kind!=='planet')s.dataset.name=T('Описание');if(!i)numbers.before(s);});
    if(w.highlights&&w.highlights.some(h=>h.text)&&!w.swarm){const s=part('places',T('Места'),`<ul>${w.highlights.map((h,i)=>`<li><b>${esc(T(h.title))}</b><p>${esc(T(h.text))}</p><button type="button" data-place="${i}">${esc(T('Показать'))}</button></li>`).join('')}</ul>`);s.dataset.name=T('Места');}
    if(craft&&craft.craft&&craft.craft.length){
      const row=c=>{const k='name:'+c.id,t=T(k),n=T.code==='ru'?c.name.ru:t===k?c.name.en:t,a=year(c.arrival||c.launch),b=year(c.end);
        return `<li><time>${esc(a)}${b&&b!==a?'\u2013'+esc(b):c.state==='works'||c.state==='active'?'\u2013':''}</time><div><b>${esc(n)}</b> <small>${esc(T(c.country||''))}</small>${c.found?`<p>${esc(T(c.found))}</p>`:''}${c.fate?`<p class="fate">${esc(T(c.fate))}</p>`:''}</div></li>`;},
        list=craft.craft.slice().sort((a,b)=>String(a.arrival||a.launch).localeCompare(String(b.arrival||b.launch))),few=10;
      const s=part('craft',T('Кто здесь побывал'),`<ol>${list.slice(0,few).map(row).join('')}</ol>${list.length>few?`<button type="button" class="rest">${esc(T('Показать все: {n}',{n:list.length}))}</button>`:''}`);s.dataset.name=T('Аппараты');
      const rest=s.querySelector('.rest');if(rest)rest.addEventListener('click',()=>{s.querySelector('ol').innerHTML=list.map(row).join('');rest.remove();});
    }
    if(all.length>1){const s=part('family',w.parent?T('Рядом'):T('Спутники'),`<div>${all.filter(m=>m.id!==w.id).slice(0,24).map(m=>`<button type="button" data-world="${esc(m.id)}"><img src="${esc(m.thumb)}" alt="" loading="lazy" width="64" height="64"><span>${esc(m.title)}</span></button>`).join('')}</div>`);s.dataset.name=w.parent?T('Рядом'):T('Спутники');}
    if(w.atlas)living(w,me,species);
    {const s=part('sources',T('Откуда это известно'),`${w.caption?`<p>${esc(T(w.caption))}</p>`:''}${w.id==='earth'?'<p lang="en">© OpenStreetMap contributors, Overture Maps Foundation (ODbL) · ESA WorldCover (CC BY 4.0) · adsb.lol (ODbL)</p>':''}${(w.links||[]).map(u=>`<p><a href="${esc(u)}" target="_blank" rel="noopener">${esc(u.replace(/^https?:\/\/(www\.)?/,'').replace(/\/$/,''))}</a></p>`).join('')}<p><a href="https://github.com/chromealex/AIVERSE-SDK-GENESIS/blob/main/examples/solar/CREDITS.md">${T('Авторы снимков, карт и каталогов')}</a> · <a href="LICENSE.txt">${T('Условия использования: продавать нельзя')}</a></p>`);s.dataset.name='';}
    contents();
  }
  // What the model says about life here. Everything heavy waits until the reader comes near it.
  function living(w,me,species){
    const p=w.atlas,base=`atlas/${p.slug}/`;
    if(p.ages){const s=part('ages','');s.dataset.name=T('Эволюция');const box=document.createElement('section');s.append(box);
      near(s,async()=>{try{await script('atlas/time.js');if(me!==turn)return;const turnTo=age&&age();time=window.GenesisTime.mount(box,turnTo?{age:t=>{aged=t!=null;turnTo(t,base);}}:{});time.show({base});}catch(e){console.warn(e);s.hidden=true;contents();}});}
    if(S.walks&&S.walks.includes(p.slug)){const s=part('walk','');s.dataset.name=T('Звери');
      near(s,async()=>{try{const {walk}=await import('./walk.js'+V);if(me!==turn)return;const q=await walk(s,p.slug);if(!q){s.hidden=true;contents();}else if(me!==turn)q.close();else watch.push(()=>q.close());}catch(e){console.warn(e);s.hidden=true;contents();}});}
    if(p.stage==='animals'&&S.gravity){const s=part('weight','');near(s,async()=>{try{await script('weight.js');if(me!==turn)return;const stop=await window.GenesisWeight(s,p);if(me!==turn)stop();else watch.push(stop);}catch(e){console.warn(e);s.hidden=true;}});}
    const s=part('living',T('Жизнь по расчёту модели'),`<p class="verdict">${esc(w.stage||'')}</p>${w.id==='earth'?`<p>${esc(T('Эти виды вывела модель по условиям Земли, на самой Земле таких нет. Их сравнивают с настоящими, чтобы проверить модель.'))}</p>`:''}<div class="holder"></div>`);s.dataset.name=T('Дерево жизни');
    const go=async()=>{try{
      await script('atlas/words.js');if(window.GENESIS_WORDS.code!==T.code)window.GENESIS_WORDS=window.GENESIS_WORDS.again();
      await script('atlas/life.js');if(!(window.ATLAS&&window.ATLAS[p.slug]))await script(base+'atlas.js');if(me!==turn)return;
      life=window.GenesisLife.mount(s.querySelector('.holder'),{base:'atlas/',onpick:id=>onpick(w,id)});life.show(p,window.ATLAS[p.slug],species);s.querySelector('.verdict').textContent=life.verdict();
      if(species)bring(s.querySelector('#card'),'auto');
    }catch(e){console.warn(e);s.querySelector('.verdict').textContent=T('Не загрузились данные ')+p.slug;}};
    if(species)go();else near(s,go);
  }
  el.addEventListener('click',e=>{
    const to=e.target.closest('[data-to]'),pl=e.target.closest('[data-place]'),m=e.target.closest('[data-world]');
    if(to){const s=document.getElementById(to.dataset.to);if(s)bring(s);}
    else if(pl)visit(now,+pl.dataset.place);else if(m)open(m.dataset.world);
  });
  return {show,leave(){turn++;clean();now=null;},speak(w){if(now){const at=el.scrollTop;show(w||now).then(()=>{el.scrollTop=at;});}},get world(){return now;}};
};
})();
