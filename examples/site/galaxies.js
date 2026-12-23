// Other galaxies among «Другие звёзды»: their worlds for the wheel, the panel of numbers and its drawing. The same contract as clusters.js.
// The data are world/galaxies/galaxies.json (tools/world/galaxies.py). The black hole in the middle of a galaxy has a card of its own among the holes.
//
//   const g=GenesisGalaxies({T,fmt,near2});
//   g.stars(json)      the galaxies as worlds, set 'far', id 'galaxy-m33', each with w.deep=g
//   g.words(w)         its words again;  g.cells(w,cell)  the panel;  g.draw  its drawings: (g,w,W,H)
((root)=>{
'use strict';
const LY=3.261564,PC=3.0857e13,HOME=17.5;                       // light years and km in a parsec; radius of our Galaxy as the scene draws it, kpc
const TOLD={
  m31:'Ближайшая к нам большая галактика. В тёмную ночь её видно простым глазом.',
  m87:'Огромная галактика в скоплении Девы. Её чёрную дыру сфотографировали первой.',
  'cen-a':'Тёмная полоса пыли поперёк неё, скорее всего, осталась от галактики, которую она поглотила.',
  'ngc-4258':'По движению водяного пара у её чёрной дыры расстояние до неё измерили точнее, чем до большинства галактик.',
  'perseus-a':'Галактика в середине скопления Персея. Её чёрная дыра раздувает вокруг пузыри в горячем газе.',
  lmc:'Спутник нашей Галактики. В южном полушарии его видно простым глазом.',
  smc:'Маленький спутник нашей Галактики, сосед Большого Магелланова Облака.',
  m33:'Третья по величине галактика нашей Местной группы, после Туманности Андромеды и Млечного Пути.',
  m81:'Соседка Сигары: несколько сотен миллионов лет назад они прошли рядом.',
  m82:'Звёзды здесь рождаются так быстро, что горячий газ вылетает из галактики наружу.',
  m83:'Спираль с перемычкой, повёрнутая к нам почти плашмя.',
  'ngc-253':'Одна из самых ярких галактик неба. Мы видим её почти с ребра.',
  m51:'Первая галактика, у которой разглядели спираль. Это сделал лорд Росс в 1845 году.',
  m101:'Большая спираль, повёрнутая к нам плашмя. Она шире нашей Галактики.',
  m104:'Мы видим её почти с ребра, и тёмная полоса пыли делает её похожей на шляпу.',
  'ngc-6946':'За сто лет в ней заметили десять вспышек сверхновых.',
  'ic-342':'Большая соседка, которую трудно увидеть: её заслоняет пыль нашей Галактики.',
  m100:'Одна из самых ярких спиралей скопления Девы.',
  m49:'Ближайшее к нам большое скопление галактик. M49 в нём самая яркая.',
  'ngc-1399':'Соседнее с нами скопление, меньше скопления Девы.',
  'eso-137-6':'Стоит в области Великого аттрактора: туда движутся тысячи галактик, и наша тоже.',
  'ngc-4889':'По движению этих галактик Фриц Цвикки в 1933 году догадался о тёмной материи.',
  'ngc-6166':'В середине стоит NGC 6166, огромная галактика, которая росла, поглощая соседей.',
  'ngc-383':'Цепочка галактик, часть длинной нити Персея и Рыб.'};
const KIND={disc:'спиральная галактика',ball:'эллиптическая галактика',ragged:'неправильная галактика',round:'скопление галактик'};
const GROUP={disc:'Плоский диск из звёзд, газа и пыли. В рукавах рождаются молодые голубые звёзды.',ball:'Шар из старых звёзд. Новые здесь почти не рождаются.',ragged:'Галактика без ясной формы: в ней нет ни ровных рукавов, ни большого шара старых звёзд.',round:'Сотни галактик держатся вместе своим притяжением. Место скопления отмечает галактика в его середине.'};
const FIRST=['m31','lmc','smc','m33','m51','m104','m82','m101','m49','ngc-4889'];

const make=({T,fmt,near2})=>{
  const self={key:'galaxy',chip:'Галактики'},kind=q=>q.round!=null?'round':q.kind;
  // Two digits in the order the language counts in; years and light years alike.
  const large=x=>/^(zh|ja)$/.test(T.code)&&x>=1e4?x.toLocaleString(T.locale,{notation:'compact',maximumSignificantDigits:2}):x>=9.995e5?near2(x/1e6)+' '+T('млн'):x>=1e4?near2(x/1e3)+' '+T('тыс.'):fmt(+x.toPrecision(2));
  const light=x=>T('{n} св. лет',{n:large(x)});
  const wide=q=>2*q.kpc*1e3*LY;
  function words(w){const q=w.galaxy,k=kind(q);w.title=q[T.code]||q.en;w.type=w.sub=T(KIND[k]);w.line=T(TOLD[q.key]||GROUP[k]);w.about=TOLD[q.key]?T(GROUP[k]):'';
    w.caption=k==='round'?T('Направления галактик измерены, глубина внутри скопления условная'):T('Место, размер и наклон измерены, звёзды нарисованы');
    w.find=[w.title,q.ru,q.en,q.key,q.key.replace(/-/g,' '),q.key.replace(/-/g,''),k==='round'?w.type:''].join(' ').toLowerCase();w.notes={heat:'',size:'',mass:'',light:''};return w;}
  // One galaxy as a drawing: a disc with two arms, a ball or a heap, leaning as it does on the sky.
  function one(g,q,x,y,r,rnd){const old='#ffd9a8',young='#bcd2ff';g.save();g.translate(x,y);g.rotate((90-q.turn)*Math.PI/180);g.scale(1,Math.max(q.flat,.24));
    const glow=(R,c,a)=>{const s=g.createRadialGradient(0,0,0,0,0,R);s.addColorStop(0,c+a);s.addColorStop(.35,c+'50');s.addColorStop(1,c+'00');g.fillStyle=s;g.beginPath();g.arc(0,0,R,0,7);g.fill();};
    if(q.kind==='ball')glow(r,old,'ff');
    else{glow(r,q.kind==='ragged'?young:'#9fb6e8','60');const n=Math.round(clamp(r*9,40,700));
      for(let i=0;i<n;i++){const t=Math.sqrt(rnd()),arm=q.kind==='disc'&&rnd()<.8,a=arm?(i%2)*Math.PI+t*5.4+(rnd()-.5)*.7:rnd()*7,s=(rnd()-.5)*(q.kind==='ragged'?.35:.05);g.globalAlpha=.25+.6*rnd()*(1-t*.5);g.fillStyle=rnd()<.08?'#ff9fb0':t<.25?old:young;g.beginPath();g.arc((t+s)*r*Math.cos(a),(t+s)*r*Math.sin(a),Math.max(.4,r*(.008+.02*rnd())),0,7);g.fill();}
      g.globalAlpha=1;if(q.kind==='disc')glow(r*.3,old,'ff');}
    g.restore();}
  const clamp=(x,a,b)=>Math.max(a,Math.min(b,x)),chance=q=>{let s=1;for(const x of q.key)s=(s*31+x.charCodeAt(0))>>>0;return()=>{s^=s<<13;s^=s>>>17;s^=s<<5;s>>>=0;return s/4294967296;};};
  function portrait(w){const n=176,c=document.createElement('canvas');c.width=c.height=n;const g=c.getContext('2d'),q=w.galaxy,rnd=chance(q);
    if(q.round==null)one(g,q,n/2,n/2,n*.46,rnd);
    else for(let i=0;i<26;i++){const r=i?n*.44*Math.pow(rnd(),.7):0,a=rnd()*7;one(g,i?{kind:rnd()<.6?'ball':'disc',flat:.3+.7*rnd(),turn:rnd()*180}:q,n/2+r*Math.cos(a),n/2+r*Math.sin(a),i?n*(.025+.05*rnd()*rnd()):n*.16,rnd);}
    return c.toDataURL('image/png');}
  const stars=s=>Object.entries(s.names).filter(([,q])=>q.kind!=='home').map(([key,v],i)=>{const q={...v,key},ly=q.mpc*1e6*LY,first=FIRST.indexOf(key),w={id:'galaxy-'+key,set:'far',kind:'galaxy',deep:self,galaxy:q,parent:null,order:first<0?FIRST.length+i:first,kids:[],moons:0,starK:q.kind==='ball'?4500:6500,ly,star:[q.ra,q.dec,ly],radiusKm:q.kpc*1e3*PC,system:()=>null,
      links:['https://ned.ipac.caltech.edu/byname?objname='+encodeURIComponent(q.key.replace('-',' ')),'https://tdc-www.harvard.edu/2mrs/']};
    let small='';Object.defineProperty(w,'thumb',{enumerable:true,get:()=>small||(small=portrait(w))});return words(w);}).sort((a,b)=>a.order-b.order);
  function cells(w,cell){const q=w.galaxy,k=kind(q),times=q.kpc/HOME;
    if(q.round>=10)cell('many',T('Галактик на нашей карте'),fmt(q.round),T('Только яркие, в 10 миллионах световых лет от середины'));
    cell('span',T(k==='round'?'Поперечник главной галактики':'Поперечник'),light(wide(q)),T('{n} ширины нашей Галактики',{n:near2(times)}),true);
    cell('away',T('От Земли'),light(w.ly),q.mpc>50?T('Оценка по скорости, с которой она удаляется'):T('измерено'));
    cell('then',T('Свет в пути'),T('{n} лет',{n:large(w.ly)}),T('Такой давней мы её видим'));
    cell('known',T('Что здесь нарисовано'),k==='round'?T('Направления галактик измерены'):k==='ball'?T('Форма и размер измерены'):T('Размер и наклон измерены'),
      (k==='round'?T('Глубина галактик внутри скопления условная.'):q.kind==='ball'?T('Свет распределён как в похожих галактиках.'):q.own?T('Диск взят с её собственного снимка.'):T('Диск взят со снимка похожей галактики.'))+' '+T('Звёзды вблизи нарисованы.')+' '+T('Яркость показана как на снимке с выдержкой.'),true);}
  const draw={
    // It and, beside it in the same scale, our own.
    span(g,w,W,H){const q=w.galaxy,rnd=chance(q),r=Math.min(H*.46,(W-36)/2/(1+HOME/q.kpc)),R=r*HOME/q.kpc,f=Math.min(1,H*.46/R),x=12+r*f;one(g,{...q,flat:Math.max(q.flat,.5),turn:90},x,H/2,Math.max(r*f,1.5),rnd);
      const X=Math.min(W-12-R*f,x+r*f+12+R*f);g.strokeStyle='#ffffff70';g.setLineDash([3,3]);g.lineWidth=1;g.beginPath();g.ellipse(X,H/2,R*f,R*f*.5,0,0,7);g.stroke();g.setLineDash([]);if(R*f>24){g.fillStyle='#ffffffa0';g.font='11px system-ui,sans-serif';g.textAlign='center';g.textBaseline='middle';const t=T('Млечный Путь');if(g.measureText(t).width<R*f*1.8)g.fillText(t,X,H/2);}}
  };
  return Object.assign(self,{stars,words,cells,draw});
};
if(typeof module!=='undefined')module.exports=make;else root.GenesisGalaxies=make;
})(this);
