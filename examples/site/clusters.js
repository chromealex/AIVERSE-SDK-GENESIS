// Clusters of stars among «Другие звёзды»: their worlds for the wheel, the panel of numbers and its drawing.
// The data are world/clusters.json (tools/world/clusters.py); what nobody has measured the panel names in its last line.
//
//   const c=GenesisClusters({T,fmt,near2});
//   c.stars(json)      the clusters as worlds, set 'far', each with w.deep=c: what stars.js and explore.js ask about a thing that is neither star nor planet
//   c.words(w)         its words again;  c.cells(w,cell)  the panel;  c.draw  its drawings: (g,w,W,H)
//   c.star(name)       a named star of a cluster in the language of the page
((root)=>{
'use strict';
const LY=3.261564,PC=3.0857e13;                                 // light years and km in a parsec
const NAME={pleiades:'Плеяды',hyades:'Гиады',praesepe:'Ясли','coma-star-cluster':'Волосы Вероники','alpha-persei-cluster':'Скопление Альфа Персея','h-persei':'Аш Персея','chi-persei':'Хи Персея',
  'jewel-box':'Шкатулка драгоценностей',m11:'Дикая Утка','omega-centauri':'Омега Центавра','47-tucanae':'47 Тукана',m13:'Скопление Геркулеса'};
const STAR={Alcyone:'Альциона',Atlas:'Атлант',Electra:'Электра',Maia:'Майя',Merope:'Меропа',Taygeta:'Тайгета',Pleione:'Плейона',Celaeno:'Келено',Asterope:'Астеропа',Ain:'Айн','Prima Hyadum':'Первая Гиада','Secunda Hyadum':'Вторая Гиада',Chamukuy:'Чамукуй'};
const TOLD={
  pleiades:'Простым глазом видно шесть или семь звёзд, а всего их больше тысячи. Они родились вместе, когда на Земле жили динозавры.',
  hyades:'Ближайшее к нам рассеянное скопление. Каждая звезда стоит на измеренном расстоянии.',
  praesepe:'Глаз видит здесь туманное пятно. Галилей навёл на него телескоп и увидел десятки звёзд.',
  'h-persei':'Вместе с соседним Хи Персея это знаменитое двойное скопление: два роя молодых горячих звёзд рядом.',
  'chi-persei':'Вторая половина двойного скопления в Персее. Среди голубых звёзд здесь видны красные сверхгиганты.',
  m67:'Одно из самых старых рассеянных скоплений. Его звёзды почти того же возраста, что и Солнце.',
  'omega-centauri':'Самое большое шаровое скопление нашей Галактики. Возможно, это ядро маленькой галактики, которую наша когда-то поглотила.',
  '47-tucanae':'Одно из самых плотных больших скоплений. В середине звёзды стоят в сто раз теснее, чем возле Солнца.',
  m13:'В 1974 году в сторону этого скопления отправили радиопослание Аресибо.',
  'm-4':'Одно из ближайших к нам шаровых скоплений.','ngc-6397':'Одно из ближайших к нам шаровых скоплений.',
  'm-54':'Скопление стоит в середине маленькой галактики в Стрельце, которую разрывает наша.',
  'm-15':'Одно из самых плотных скоплений: звёзды собрались в тесную кучу в самой середине.'};
const GROUP={open:'Рассеянное скопление: эти звёзды родились из одного облака газа и всё ещё летят вместе.',globular:'Шаровое скопление: старые звёзды держатся вместе своим притяжением и обходят Галактику одним роем.'};
const KIND={open:'рассеянное скопление',globular:'шаровое скопление'};
const MADE={below:'самые слабые звёзды',depth:'глубина звёзд внутри скопления',stars:'места отдельных звёзд'};

const make=({T,fmt,near2})=>{
  const skies=root.GenesisSkies&&root.GenesisSkies({T}),where=q=>skies?skies.line(q.ra,q.dec):'';      // skies.js
  const large=x=>{if(/^(zh|ja)$/.test(T.code)&&x>=1e4)return x.toLocaleString(T.locale,{notation:'compact',maximumSignificantDigits:2});return x>=9.995e5?near2(x/1e6)+' '+T('млн'):fmt(+x.toPrecision(2));};
  const years=m=>m>=1e3?T('{n} млрд лет',{n:near2(m/1e3),e:fmt(m/100)}):T('{n} млн лет',{n:fmt(m),w:fmt(m*100)});
  // Between neighbours in the crowd of the middle, light years: 0.55 n^(-1/3), half a mass of the Sun a star.
  const apart=q=>.554*Math.cbrt(.5/q.dense)*LY;
  const self={key:'crowd',chip:'Звёздные скопления'};
  function words(w){const q=w.cluster;w.title=NAME[q.id]?T(NAME[q.id]):q.name;w.type=w.sub=T(KIND[q.kind]);w.line=T(TOLD[q.id]||GROUP[q.kind])+where(q);w.about=TOLD[q.id]?T(GROUP[q.kind]):'';
    w.caption=q.kind==='open'?T('Звёзды стоят там, где их измерил телескоп Gaia'):q.placed?T('Самые яркие звёзды измерены, остальные нарисованы по плотности скопления'):T('Место и плотность измерены, отдельные звёзды нарисованы');
    w.find=[w.title,q.name,q.also,q.also.replace(' ',''),q.id,q.id.replace(/^(m|ngc)-/,'$1')].join(' ').toLowerCase();w.notes={heat:'',size:'',mass:'',light:''};return w;}
  // Its face on the wheel: a crowd of dots, the same for the same cluster.
  function portrait(w){const n=176,c=document.createElement('canvas');c.width=c.height=n;const g=c.getContext('2d'),q=w.cluster,round=q.kind==='globular';let s=1;for(const x of q.id)s=(s*31+x.charCodeAt(0))>>>0;const rnd=()=>{s^=s<<13;s^=s>>>17;s^=s<<5;s>>>=0;return s/4294967296;};
    if(round){const a=g.createRadialGradient(n/2,n/2,0,n/2,n/2,n*.42);a.addColorStop(0,'#ffe9c8c0');a.addColorStop(.3,'#ffdcae50');a.addColorStop(1,'#ffdcae00');g.fillStyle=a;g.fillRect(0,0,n,n);}
    for(let i=round?420:60;i--;){const r=Math.min(.47,(round?.09:.17)/Math.sqrt(Math.pow(rnd()*.96+.02,-(round?1:.8))-1+1e-3)*(round?1:1.2)),a=rnd()*7,k=rnd(),young=!round&&q.age<400;if(r>.46)continue;
      g.fillStyle=round?k<.2?'#ffc48a':k<.3?'#cfe0ff':'#fff3e0':young?k<.06?'#ffc48a':'#cfe0ff':k<.2?'#ffc48a':'#fff6e8';g.globalAlpha=.45+.55*rnd();g.beginPath();g.arc(n/2+r*n*Math.cos(a),n/2+r*n*Math.sin(a),round?.7+1.1*k*k:1+2.6*Math.pow(rnd(),3),0,7);g.fill();}
    return c.toDataURL('image/png');}
  const stars=s=>s.clusters.map((q,i)=>{const w={id:q.id,set:'far',kind:'cluster',deep:self,cluster:q,parent:null,order:i,kids:[],moons:0,starK:q.kind==='globular'?4800:q.age<100?14000:q.age<1000?8500:5400,ly:q.pc*LY,star:[q.ra,q.dec,q.pc*LY],radiusKm:q.half*PC,system:()=>null,
      links:q.kind==='open'?['https://www.cosmos.esa.int/web/gaia/dr3']:['https://people.smp.uq.edu.au/HolgerBaumgardt/globular/','https://physics.mcmaster.ca/~harris/mwgc.dat']};
    let small='';Object.defineProperty(w,'thumb',{enumerable:true,get:()=>small||(small=portrait(w))});return words(w);});
  function cells(w,cell){const q=w.cluster,round=q.kind==='globular';
    cell('count',T('Звёзды'),round?'≈ '+large(q.seen):fmt(q.seen),round?T('Посчитано по свету скопления'):T('Столько его звёзд различает телескоп Gaia'));
    cell('across',T('Поперечник'),T('{n} св. лет',{n:near2(2*q.half*LY)}),T('В этом шаре половина звёзд'));
    if(round)cell('gap',T('До соседней звезды в середине'),T('{n} св. лет',{n:near2(apart(q))}),T('Оценка. От Солнца до ближайшей звезды 4,2 св. года'),true);
    cell('old',T('Возраст'),round?T('больше {t}',{t:years(1e4)}):years(q.age),round?T('Так у почти всех шаровых скоплений'):T('оценка'));
    if(q.mass)cell('heavy',T('Масса'),T('{n} масс Солнца',{n:large(q.mass)}),T('Посчитано по движению звёзд'));
    cell('away',T('От Земли'),T('{n} св. лет',{n:fmt(+w.ly.toPrecision(3))}),T('измерено'));
    cell('known',T('Что здесь нарисовано'),q.kind==='open'&&!q.drawn.includes('depth')?T('Место каждой звезды измерено'):round&&!q.placed?T('Число и плотность звёзд измерены'):T('Места звёзд на небе измерены'),(q.drawn.length?T('Не измерено, нарисовано: {list}.',{list:q.drawn.map(k=>T(MADE[k])).join(', ')})+' ':'')+T('Яркость показана как на снимке с выдержкой.'),true);}
  const draw={
    // The neighbours of the middle and, below in the same scale, the Sun with the nearest star.
    gap(g,w,W,H){if(w.cluster.kind!=='globular')return;const k=(W-16)/4.24,d=apart(w.cluster)*k,x=8,a=H*.32,b=H*.74,dot=(x,y,r,c)=>{const q=g.createRadialGradient(x,y,0,x,y,r*2.4);q.addColorStop(0,c);q.addColorStop(.35,c);q.addColorStop(1,c+'00');g.fillStyle=q;g.beginPath();g.arc(x,y,r*2.4,0,7);g.fill();};
      g.strokeStyle='#ffffff30';g.lineWidth=1;for(const y of [a,b]){g.beginPath();g.moveTo(x,y);g.lineTo(W-8,y);g.stroke();}
      for(let i=0,n=Math.min(60,Math.floor((W-16)/Math.max(d,3)));i<=n;i++)dot(x+i*Math.max(d,3),a,2,i%4?'#ffe6c0':'#ffc48a');dot(x,b,2.6,'#fff3d0');dot(W-8,b,2,'#ff9a6a');}
  };
  return Object.assign(self,{stars,words,cells,draw,star:n=>T(STAR[n]||n)});
};
if(typeof module!=='undefined')module.exports=make;else root.GenesisClusters=make;
})(this);
