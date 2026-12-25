// Planets that belong to no star, among «Другие звёзды»: their worlds for the wheel, the panel of numbers, its drawings and the page of the «Атлас» tab.
// The data are world/rogues.json (tools/world/rogues.py); what stands there under `drawn` nobody has measured, and the panel says so.
//
//   const r=GenesisRogues({T,fmt,near2});
//   r.worlds(json)     the planets as worlds, set 'far', without a star;  r.words(w)  their words again, in the language of now
//   r.cells(w,cell)    the panel;  r.draw  its drawings: (g,w,W,H,t);  r.paper(el,w)  the page
((root)=>{
'use strict';
const LY=3.261564,EARTH=6371,JUPITER=317.83,GLOWS=700;             // GLOWS: kelvins from which an eye sees heat as light, as on iron in a smithy
const TOLD={
  'pso-j318':'Молодая планета, которая не ходит вокруг звезды. Ей около 23 миллионов лет, она ещё не остыла и светится тусклым красным.',
  'simp-j0136':'Она делает оборот за 2,4 часа. У неё нашли облака, полярные сияния и магнитное поле в тысячи раз сильнее земного.',
  'kmt-2024-blg-0792':'Она немного легче Сатурна. Её взвесили, когда она прошла перед далёкой звездой: за этим следили с Земли и телескоп Gaia.',
  'ogle-2016-blg-1928':'Одна из самых лёгких планет без звезды: возможно, втрое легче Земли. Её выдала вспышка далёкой звезды, которая длилась 42 минуты.'};
const MADE={radius:'размер',heat:'температура',turn:'длина суток',axis:'направление оси',clouds:'рисунок облаков',ground:'поверхность',place:'расстояние'};
// What iron looks like at that heat, as an eye sees it.
const EMBER=[[700,'#1a0503'],[900,'#5c0d05'],[1100,'#a81d08'],[1300,'#e0430f'],[1600,'#ff8a2e'],[2000,'#ffd28a']];

const make=({T,fmt,near2})=>{
  const esc=s=>String(s??'').replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
  const said=n=>n[T.code]||(T.code==='ru'?n.ru:n.en),tag=(q,k)=>T(q.drawn.includes(k)?'оценка':'измерено'),glows=q=>q.kelvin>GLOWS;
  const mass=q=>q.massEarth>30?T('×{x} Юпитера',{x:near2(q.massEarth/JUPITER)}):T('×{x} Земли',{x:near2(q.massEarth)});
  const skies=root.GenesisSkies&&root.GenesisSkies({T}),where=q=>skies?skies.line(q.ra,q.dec):'';      // skies.js
  const self={key:'lone',chip:'Планеты без звезды'};
  function words(w){const q=w.rogue;w.title=said(q.name);w.sub=T('планета без звезды');w.line=T(TOLD[w.id])+where(q);w.find=[w.title,w.sub,q.name.en,w.id,w.id.replace(/-/g,' ')].join(' ').toLowerCase();
    w.caption=T(glows(q)?'Планета светится сама, рисунок облаков рассчитан':'Вид рассчитан. Света здесь почти нет, он усилен');w.notes={heat:tag(q,'heat'),size:tag(q,'radius'),mass:T('измерено')};return w;}
  // Its face on the wheel: an ember that shines all round, or a ball the Milky Way hardly lights.
  function portrait(w){
    const q=w.rogue,n=176,m=n/2,r=m*.8,c=document.createElement('canvas');c.width=c.height=n;const g=c.getContext('2d');
    if(glows(q)){const h=g.createRadialGradient(m,m,r*.9,m,m,m);h.addColorStop(0,'#b0260a90');h.addColorStop(1,'#b0260a00');g.fillStyle=h;g.fillRect(0,0,n,n);}
    const b=g.createRadialGradient(m,m,0,m,m,r),stops=glows(q)?[[0,'#ee4b14'],[.7,'#c42c0a'],[1,'#5a0d04']]:q.gas?[[0,'#2b3038'],[.8,'#171a20'],[1,'#0c0e12']]:[[0,'#3a3733'],[.8,'#1f1d1b'],[1,'#0e0d0c']];for(const [a,s] of stops)b.addColorStop(a,s);
    g.beginPath();g.arc(m,m,r,0,7);g.save();g.clip();g.fillStyle=b;g.fillRect(0,0,n,n);
    if(q.gas)for(let i=0;i<9;i++){const y=m-r+(i+.5)*r*2/9;g.fillStyle=glows(q)?(i%2?'#ffb06030':'#2a040040'):(i%2?'#ffffff0c':'#00000030');g.beginPath();g.ellipse(m,y,r,r*.07,0,0,7);g.fill();}
    else for(let i=0;i<16;i++){const a=i*2.4,d=r*.9*Math.sqrt((i+.5)/16);g.fillStyle=i%2?'#ffffff12':'#00000040';g.beginPath();g.arc(m+d*Math.cos(a),m+d*Math.sin(a),4+i%5*3,0,7);g.fill();}
    g.restore();if(!glows(q)){g.strokeStyle='#8fa3c840';g.lineWidth=2;g.beginPath();g.arc(m,m,r-1,-2.6,-.4);g.stroke();}
    return c.toDataURL('image/png');}
  const worlds=s=>s.rogues.map((q,i)=>{const w=words({id:q.id,set:'far',kind:'planet',deep:self,rogue:q,kids:[],parent:null,order:99+i,moons:0,gassy:!!q.gas,starK:5772,starL:null,radiusKm:q.radiusEarth*EARTH,meanC:q.kelvin?q.kelvin-273.15:undefined,gravity:q.gas?undefined:q.massEarth/q.radiusEarth**2,
      ly:q.pc*LY,star:[q.ra,q.dec,q.pc*LY],year:q.year,links:q.sources.map(s=>s.url)});let small='';Object.defineProperty(w,'thumb',{enumerable:true,get:()=>small||(small=portrait(w))});return w;});
  function cells(w,cell){
    const q=w.rogue,off=(a,x)=>a?T('от {a} до {b}',{a:near2(x-a[0]),b:near2(x+a[1])}):'',big=q.massEarth>30?JUPITER:1;
    if(q.kelvin)cell('heat',T(q.gas?'У верхушек облаков':'На поверхности'),fmt(Math.round(w.meanC/10)*10)+' °C',T('измерено')+'. '+T('Это её собственное тепло: греть её некому'),true);
    if(glows(q))cell('ember',T('Светится сама'),T('тёмно-красным'),T('Как железо, нагретое до такой же температуры'),true);
    else cell('dark',T('Свет'),T('почти никакого'),T('Своей звезды нет, температуру никто не измерил. Подлетите ниже и включите фонарь'),true);
    cell('heavy',T('Масса'),mass(q),q.massOff?off(q.massOff.map(v=>v/big),q.massEarth/big):T('измерено'));
    cell('size',T('Размер рядом с Землёй'),'×'+near2(w.radiusKm/EARTH),T('Поперечник {d} км',{d:near2(2*w.radiusKm)})+(q.drawn.includes('radius')?', '+T('оценка'):''));
    if(!q.drawn.includes('turn'))cell('day',T('Сутки'),near2(q.hours)+' '+T('ч'),T('измерено'));
    cell('away',T('От Земли'),T('{n} св. лет',{n:fmt(+w.ly.toPrecision(3),w.ly<30?1:0)}),q.drawn.includes('place')?T('оценка'):q.pcOff?off(q.pcOff.map(v=>v*LY),w.ly):T('измерено'));
    cell('found',T('Открыта'),String(q.year),T(q.kelvin?'Прямой снимок':'Микролинзирование'));
    cell('known',T('Что здесь нарисовано'),T(q.gas?'Облака рассчитаны':'Поверхность рассчитана'),T('Не измерено, нарисовано: {list}.',{list:q.drawn.map(k=>T(MADE[k])).join(', ')})+(glows(q)?'':' '+T('Свет Млечного Пути усилен, иначе планета была бы чёрной.')),true);
  }
  const face=(g,w,x,y,r)=>{const im=face[w.id]||(face[w.id]=Object.assign(new Image(),{src:w.thumb}));if(im.complete&&im.naturalWidth)g.drawImage(im,x-r/.8,y-r/.8,2*r/.8,2*r/.8);};
  const draw={
    // The colours of hot iron, and where the planet stands among them.
    ember(g,w,W,H){const q=w.rogue;if(!q.kelvin)return;const x0=8,x1=W-8,y=H*.42,h=Math.min(20,H*.3),a=EMBER[0][0],b=EMBER.at(-1)[0],at=k=>x0+(x1-x0)*(k-a)/(b-a),c=g.createLinearGradient(x0,0,x1,0);for(const [k,s] of EMBER)c.addColorStop((k-a)/(b-a),s);
      g.fillStyle=c;g.beginPath();g.roundRect(x0,y-h/2,x1-x0,h,h/2);g.fill();g.strokeStyle='#ffffff50';g.lineWidth=1;g.stroke();const x=at(q.kelvin);g.strokeStyle='#fff';g.lineWidth=2;g.beginPath();g.arc(x,y,h*.72,0,7);g.stroke();
      g.fillStyle='#c5cfe4';g.textAlign='left';g.fillText(fmt(a-273)+'°',x0,y+h/2+18);g.textAlign='right';g.fillText(fmt(b-273)+'°',x1,y+h/2+18);},
    // The ball before the stars: what is black there is the planet.
    dark(g,w,W,H){for(let i=0;i<70;i++){const x=(i*.61803*W*7)%W,y=(i*.41421*H*5)%H,s=i%7?.7:1.3;g.fillStyle=i%5?'#ffffff80':'#ffe9c0c0';g.beginPath();g.arc(x,y,s,0,7);g.fill();}
      const r=H*.4;g.fillStyle='#05060a';g.beginPath();g.arc(W/2,H/2,r,0,7);g.fill();g.strokeStyle='#8fa3c866';g.lineWidth=1;g.beginPath();g.arc(W/2,H/2,r,-2.7,-.4);g.stroke();},
    day(g,w,W,H,t){const r=Math.min(H*.36,W*.2),x=W/2,y=H/2,a=t*24/w.rogue.hours*.5;face(g,w,x,y,r);g.strokeStyle='#ffffffb0';g.lineWidth=1.5;g.beginPath();g.ellipse(x,y,r*1.5,r*.42,0,.25,Math.PI-.25);g.stroke();const u=Math.PI-.25-((a%1+1)%1)*(Math.PI-.5);g.fillStyle='#fff';g.beginPath();g.arc(x+r*1.5*Math.cos(u),y+r*.42*Math.sin(u),3,0,7);g.fill();}
  };
  function paper(el,w){
    const q=w.rogue,out=[],row=(name,value,note)=>out.push(`<div><dt>${esc(T(name))}</dt><dd${value?'':' class="blank"'}>${esc(value||T('неизвестно'))}${value&&note?`<small${note===T('измерено')?' class="got"':''}>${esc(note)}</small>`:''}</dd></div>`);
    row('Масса',mass(q),T('измерено'));row('Радиус',T('×{x} Земли',{x:near2(q.radiusEarth)}),tag(q,'radius'));row('Температура',q.kelvin&&fmt(Math.round(w.meanC/10)*10)+' °C',tag(q,'heat'));row('Сутки',!q.drawn.includes('turn')&&near2(q.hours)+' '+T('ч'),T('измерено'));
    row('Возраст',q.ageMyr&&T('{n} млн лет',{n:fmt(q.ageMyr)}),T('оценка'));row('Расстояние от нас',T('{n} св. лет',{n:fmt(+w.ly.toPrecision(3))}),tag(q,'place'));row('Звезда',T('нет'),'');row('Открыта',String(q.year),T(q.kelvin?'Прямой снимок':'Микролинзирование'));
    el.innerHTML=`<section class="far-paper"><p class="kind">${esc(w.sub)}</p><h2>${esc(w.title)}</h2><p>${esc(w.line)}</p><p>${esc(T(q.kelvin?'Откуда берутся такие планеты, пока неизвестно. Одни могли сжаться из облака газа сами, как маленькие звёзды, другие выбросило из их планетных систем.':'Своего света от неё не видно. Планета прошла точно перед далёкой звездой, её тяжесть ненадолго собрала свет этой звезды, как линза, и звезда стала ярче. По длине и форме вспышки посчитали массу.'))}</p><dl>${out.join('')}</dl>
<p class="fine">${esc(T('Не измерено, нарисовано: {list}.',{list:q.drawn.map(k=>T(MADE[k])).join(', ')}))}</p><p class="ways">${q.sources.map(s=>`<a href="${esc(s.url)}">${esc(s.title)}</a>`).join('')}</p></section>`;}
  return Object.assign(self,{worlds,words,cells,draw,paper});
};
if(typeof module!=='undefined')module.exports=make;else root.GenesisRogues=make;
})(this);
