// Black holes on the main screen: the third wheel, their faces, the panel of numbers and the words of the article.
// The data are world/holes.json (tools/world/holes.py); what stands there under `drawn` nobody has measured, and the panel says so.
//
//   const h = GenesisHoles({T, fmt, near2});
//   h.worlds(json)      the holes and the stars beside them as worlds of the page, set 'holes'
//   h.cells(w, cell)    the panel of a hole;  h.draw  its drawings: (g, w, W, H, face)
((root)=>{
'use strict';
const LY=3.261564,KM=2.953250,AU=149597870.7,KIN=2;                        // light years in a parsec, horizon's radius in km and au in km
const KIND={giant:'Сверхмассивная чёрная дыра',fed:'Чёрная дыра, которую кормит звезда',quiet:'Спящая чёрная дыра',born:'Чёрная дыра, родившаяся при слиянии',quasar:'Квазар, сверхмассивная чёрная дыра'};
const SHORT={fed:'ест газ звезды',quiet:'спящая',born:'родилась в слиянии',quasar:'квазар'};
// Every card says where the hole stands and how this very hole was weighed. Those of Gaia are many and alike: see quiet() below.
const TOLD={
  'sgr-a':'Чёрная дыра в самом центре нашей Галактики, Млечного Пути. Её взвесили по звёздам, которые носятся вокруг неё, прежде всего по звезде S2.',
  'm87':'Стоит в центре M87, огромной эллиптической галактики в скоплении Девы. Это первая дыра, чью тень сфотографировали: снимок показали в 2019 году, и по размеру тени её взвесили.',
  'm31':'Стоит в центре Туманности Андромеды, ближайшей к нам большой галактики. Её взвесили по скорости молодых голубых звёзд, которые кружат совсем рядом с ней.',
  'cen-a':'Стоит в центре галактики NGC 5128, которую зовут и Центавр A, в созвездии Центавра. Её взвесили по движению звёзд вокруг неё.',
  'ngc-4258':'Стоит в центре спиральной галактики M106, она же NGC 4258, в созвездии Гончих Псов. Её взвесили по облакам водяного пара, которые обходят её по кругу и светят в радиоволнах.',
  'perseus-a':'Стоит в центре NGC 1275, главной галактики скопления Персея. Её взвесили по вращению газа вокруг неё. Её струи раздувают в горячем газе скопления пузыри, и от них расходятся звуковые волны.',
  '3c-273':'Первый найденный квазар, в созвездии Девы. Он стоит в центре эллиптической галактики, у которой нет своего имени: газ вокруг дыры светит ярче всех её звёзд вместе взятых и виден в любительский телескоп за два миллиарда световых лет. Дыру взвесили по облакам газа, которые её обходят. Голубой луч сбоку: выброс газа почти со скоростью света.',
  'ton-618':'Квазар в созвездии Гончих Псов. Он стоит в центре далёкой галактики, у которой нет своего имени: свет квазара её затмевает. Дыру взвесили по скорости газа вокруг неё, и разные способы дают от 40 до 66 миллиардов масс Солнца. Это одна из самых тяжёлых известных дыр.',
  'gw150914':'Две дыры слились в одну, и дрожь пространства дошла до Земли 14 сентября 2015 года: так впервые поймали гравитационные волны. По форме этой волны дыру и взвесили. В какой галактике она стоит, неизвестно: место нашли только с точностью до дуги на южном небе. Сейчас дыра спокойна.',
  'cyg-x-1':'Первый объект, который признали чёрной дырой. Стоит в нашей Галактике, в созвездии Лебедя, и стягивает газ с голубого сверхгиганта HDE 226868. По движению этой звезды дыру и взвесили.',
  'grs-1915-105':'Стоит в нашей Галактике, в созвездии Орла, и стягивает газ с красного гиганта рядом. По движению этой звезды дыру и взвесили.',
  'v404-cyg':'Стоит в нашей Галактике, в созвездии Лебедя, рядом с оранжевым гигантом. Она стягивает с него газ и иногда вспыхивает, последний раз в 2015 году. Дыру взвесили по движению и блеску этой звезды.',
  'a0620-00':'Стоит в нашей Галактике, в созвездии Единорога, рядом с оранжевым карликом. В 1975 году она ярко вспыхнула, сейчас почти не ест. Дыру взвесили по движению и блеску этой звезды.'};
const HEART={'sgr-a':'центр Млечного Пути',m31:'центр Туманности Андромеды'},HOST={m87:'M87','cen-a':'NGC 5128','ngc-4258':'M106','perseus-a':'NGC 1275'};     // whose centre it is, on the wheel
const MADE={gas:'рисунок газа',disc:'наклон газового диска',crowd:'небо вокруг',star:'размер и цвет звезды',mass:'масса звезды',phase:'место звезды на орбите',turn:'поворот орбиты',tilt:'наклон орбиты',place:'место на небе внутри дуги',knots:'узлы выброса'};
// What a horizon is set beside: diameter, km.
const RULER=[[42.195,'марафон'],[12742,'Земля'],[1391400,'Солнце'],[115.8e6,'орбита Меркурия'],[299.2e6,'орбита Земли'],[9.01e9,'орбита Нептуна']];

const make=({T,fmt,near2})=>{
  const said=n=>typeof n==='string'?T(n):n[T.code]||(T.code==='ru'?n.ru:n.en);
  const large=x=>/^(zh|ja)$/.test(T.code)&&x>=1e4?x.toLocaleString(T.locale,{notation:'compact',maximumSignificantDigits:2}):x>=9.995e11?near2(x/1e12)+' '+T('трлн'):x>=9.995e8?near2(x/1e9)+' '+T('млрд'):x>=9.995e5?near2(x/1e6)+' '+T('млн'):x>=1e4?fmt(x/1e3)+' '+T('тыс.'):fmt(x,x<100?1:0);
  const span=s=>s<1e-3?near2(s*1e6)+' '+T('мкс'):s<1?near2(s*1e3)+' '+T('мс'):s<90?near2(s)+' '+T('с'):s<5400?fmt(s/60)+' '+T('мин'):s<172800?fmt(s/3600)+' '+T('ч'):T.n(Math.round(s/86400),'день');
  const circle=d=>d>730?T.n(+(d/365.25).toFixed(1),'год'):d>=2?T.n(+d.toFixed(d<20?1:0),'день'):near2(d*24)+' '+T('ч');
  // A star in the wheel has the colour of its own heat (atlas/star.js), not that of the Sun: blue at 31 100 K. Paler in the middle, as a bright light is.
  const disc=k=>{const c=root.GenesisStar?root.GenesisStar.colour(k):[1,1,1],css=w=>`rgb(${c.map(v=>Math.round(255*(v+(1-v)*w)))})`,stop=(at,w,o=1)=>`<stop offset="${at}" stop-color="${css(w)}" stop-opacity="${o}"/>`;
    return 'data:image/svg+xml,'+encodeURIComponent(`<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 88 88" width="88" height="88"><radialGradient id="g">${stop(0,.75)}${stop(.6,.35)}${stop(.8,0)}${stop(.84,0,.35)}${stop(1,0,0)}</radialGradient><circle cx="44" cy="44" r="44" fill="url(#g)"/></svg>`);};
  // Gas round a giant goes round in hours and years: it is shown faster; round a hole left by a star in hundredths of a second: slower, as Holes.h pace() does.
  const pace=w=>{const p=w.massSun*4.925491e-6/.4;return w.gas==='none'?1:w.massSun>7e4?Math.max(p,1):p;};
  const skies=root.GenesisSkies&&root.GenesisSkies({T});
  const gap=()=>/^(zh|ja)$/.test(T.code)?'':' ';
  const quiet=q=>[T('Она ничего не ест и не светится.'),skies?T('Стоит в нашей Галактике, в созвездии {n}.',{n:skies.name(q.ra,q.dec)}):'',root.GenesisStar?T('Звезда рядом с ней: {s}.',{s:T(root.GenesisStar.klass(q.star.kelvin,q.star.radiusSun).name)+(q.gaia?', Gaia DR3 '+q.gaia:'')}):'',T('Телескоп Gaia нашёл и взвесил дыру по тому, как качается эта звезда.')].filter(Boolean).join(gap());
  const words=w=>{const q=w.hole,heart=q&&(HEART[q.id]?T(HEART[q.id]):HOST[q.id]?T('центр галактики {n}',{n:HOST[q.id]}):'');if(q)return Object.assign(w,{title:said(q.name),sub:heart||T(SHORT[q.group]),
    line:T(KIND[q.group])+(heart?({zh:'，',ja:'、'}[T.code]||', ')+heart:q.group==='born'||!skies?'':(/^(zh|ja)$/.test(T.code)?'。':'.')+skies.line(q.ra,q.dec)),about:TOLD[q.id]?T(TOLD[q.id]):quiet(q)});
    const h=w.of,n=said(h.name);return Object.assign(w,{title:h.id==='sgr-a'?'S2':h.id==='cyg-x-1'?'HDE 226868':T('Звезда у {n}',{n}),sub:T('звезда'),line:n,
      about:h.id==='sgr-a'?T('Звезда S2 обходит Стрелец A*, чёрную дыру в центре Млечного Пути, за 16 лет. По её движению эту дыру и взвесили.'):T('Звезда ходит вокруг чёрной дыры {n}, и по этому движению дыру взвесили.',{n})+(h.gaia?gap()+T('Номер этой звезды в каталоге Gaia: {n}.',{n:h.gaia}):'')});};
  function worlds(s){
    const all=[];s.holes.forEach((q,i)=>{const km=KM*q.massSun;
      all.push(words({id:q.id,set:'holes',kind:'hole',hole:q,order:i,parent:null,star:[q.ra,q.dec,q.pc*LY],gas:q.gas,massSun:q.massSun,massError:q.massError||0,ly:q.pc*LY,radiusKm:km,starK:q.gas==='hot'?3200:q.gas==='thin'?9500:5772,
        thumb:`hole-${q.gas==='hot'?'hot':q.gas==='none'?'quiet':/^(giant|quasar)$/.test(q.group)?'disc':'thin'}.webp`,links:q.sources.map(x=>x.url),mate:q.star||null,drawn:q.drawn,highlights:q.quasar&&q.quasar.jet?[{title:'Струя со стороны',text:'Сбоку видно всю струю, она почти в десять раз длиннее, чем кажется с Земли. Длина посчитана по наклону, яркость и толщина узлов нарисованы.',go:{lat:12,lon:90,distance:5.2e22,heading:35}}]:undefined}));
      if(q.star)all.push(words({id:q.star.id,set:'holes',kind:'companion',of:q,order:i,parent:q.id,thumb:disc(q.star.kelvin||5772),starK:q.star.kelvin,starM:q.star.massSun,radiusKm:q.star.radiusSun*695700,meanC:q.star.kelvin&&Math.round(q.star.kelvin-273.15),hot:6000,ly:q.pc*LY,star:[q.ra,q.dec,q.pc*LY]}));
    });return all;
  }
  function cells(w,cell){
    if(w.of){const q=w.of;
      cell('mate',T('Оборот вокруг дыры'),circle(q.star.days),T('Дыра в отмеченной точке, форма орбиты настоящая'),true);
      cell('mass',T('Масса звезды'),T('{n} масс Солнца',{n:near2(q.star.massSun)}),'');cell('size2',T('Размер'),T('{n} Солнц в поперечнике',{n:near2(q.star.radiusSun)}),q.drawn.includes('star')?T('Оценка по цвету и яркости'):'');
      return;}
    const far=w.ly>5e8;
    cell('mass',T('Масса дыры'),T('{n} масс Солнца',{n:large(w.massSun)}),w.massError?T('Точность измерения ±{n}\u00a0%',{n:near2(w.massError/w.massSun*100)}):T('Лучшая из опубликованных оценок'));
    cell('away',T('От Земли'),T('{n} св. лет',{n:w.ly<1e4?fmt(w.ly):large(w.ly)}),far?T('Вселенная растёт: пока свет шёл к нам, дыра ушла дальше'):T('Столько лет шёл к нам её свет'));
    cell('edge',T('Поперечник горизонта'),large(2*w.radiusKm)+' '+T('км'),T('Из-под этой границы не выходит даже свет'),true);
    if(w.hole.group==='quasar'){cell('blaze',T('Светит ярче Солнца'),T('в {n} раз',{n:large(+(w.hole.watts/3.828e26).toPrecision(2))}),T('Это свет газа, который падает в дыру. Он в сотни раз ярче всех звёзд Млечного Пути вместе'));
      if(w.hole.quasar.jet)cell('jet',T('Длина выброса'),T('{n} св. лет',{n:large(+(w.hole.quasar.jet.toKpc*1e3*LY).toPrecision(2))}),T('Столько видно с Земли. Он летит почти на нас, поэтому на деле ещё длиннее'));}
    if(w.mate)cell('mate',T('Звезда рядом обходит дыру за'),circle(w.mate.days),T('Дыра в отмеченной точке, форма орбиты настоящая'),true);
    const turn=w.hole.spin||{a:0,kind:'assumed'},a=turn.a,part=x=>fmt(x*100,x>.99?1:0);
    if(turn.kind==='assumed')cell('spin',T('Вращение'),T('не измерено'),T('Рисуем дыру без вращения'));
    else cell('spin',T('Вращение'),T('{n}\u00a0% от предела',{n:part(a)}),T(turn.kind==='measured'?'Измерено: от {a} до {b}\u00a0%':'Оценки расходятся: от {a} до {b}\u00a0%',{a:part(turn.low),b:part(turn.high)}));
    if(a>0){          // along the axis, from rest far away: dr/ds=sqrt(2r/(r2+a2)), as far as the inner horizon
      const half=Math.sqrt(1-a*a),N=400;let s=0;for(let i=0;i<N;i++){const r=1-half+2*half*(i+.5)/N;s+=Math.sqrt((r*r+a*a)/(2*r))*2*half/N;}
      cell('drop',T('От горизонта до внутренней границы'),span(w.massSun*4.925491e-6*s),T('Столько по часам того, кто падает вдоль оси. Глубже расчётам верить нельзя'));
    }else cell('drop',T('От горизонта до центра'),span(w.massSun*4.925491e-6*4/3),T('Столько длится падение по часам падающего'));
    const pull=.5*299792458**2*KIN/(1000*w.radiusKm)**2/9.80665;      // over a body two metres long: c^2 h / r^2 at the horizon
    cell('pull',T('Растяжение у горизонта'),pull<.05?T('не почувствуете'):large(pull)+' g',T('Настолько ноги тянет сильнее, чем голову'));
    const p=pace(w),made=[...w.drawn.map(k=>T(MADE[k]))];
    cell('known',T('Что здесь нарисовано'),T('Изгиб света рассчитан'),T('Не измерено, нарисовано: {list}.',{list:made.join(', ')})+(p>1.5?' '+T('Движение газа ускорено: ×{n}.',{n:large(+p.toPrecision(2))}).replace('..','.'):p<.7?' '+T('Движение газа замедлено в {n} раз.',{n:large(+(1/p).toPrecision(2))}):'')+(a>0?' '+T(w.gas==='none'?'Наклон оси дыры нарисован.':'Осью дыры считаем ось диска.'):''),true);
  }
  const say=(g,t,x,y,W)=>{const m=g.measureText(t).width/2;g.textAlign='center';g.fillText(t,Math.max(m,Math.min(W-m,x)),y);};
  const draw={
    edge(g,w,W,H){          // the horizon to scale beside something known; the smaller of the two may be a point
      const d=2*w.radiusKm;let r=RULER[0];for(const q of RULER)if(Math.abs(Math.log(q[0]/d))<Math.abs(Math.log(r[0]/d)))r=q;
      const room=H-22,k=Math.min(room/Math.max(d,r[0]),(W-40)/(d+r[0])),a=d*k/2,b=r[0]*k/2,x1=(W-2*a-2*b-40)/2+a,x2=x1+a+40+b,y=room/2+1;
      const q=g.createRadialGradient(x1,y,a*.96,x1,y,a*1.16+2);q.addColorStop(0,'#ffcf8a');q.addColorStop(1,'#ff9a4000');g.fillStyle=q;g.beginPath();g.arc(x1,y,a*1.16+2,0,7);g.fill();g.fillStyle='#000';g.beginPath();g.arc(x1,y,Math.max(a,1),0,7);g.fill();
      g.strokeStyle='#ffffffb0';g.fillStyle='#ffffff14';g.lineWidth=1.5;if(r[1]==='марафон'){g.beginPath();g.moveTo(x2-b,y);g.lineTo(x2+b,y);g.moveTo(x2-b,y-5);g.lineTo(x2-b,y+5);g.moveTo(x2+b,y-5);g.lineTo(x2+b,y+5);g.stroke();}else{g.beginPath();g.arc(x2,y,Math.max(b,1),0,7);g.fill();g.stroke();}
      g.fillStyle='#c5cfe4';const m=t=>g.measureText(t).width/2,near=Math.max(0,m(T(r[1]))+m(T('дыра'))+10-(x2-x1))/2;say(g,T(r[1]),x2+near,H-5,W);say(g,T('дыра'),x1-near,H-5,W);},      // on a low drawing the two words step aside
    mate(g,w,W,H,face,t){       // the orbit of the star about the hole, with its true shape
      const q=(w.of||w.hole),s=q.star,e=s.e,room=H-24,a=Math.min((W-30)/2,room/2/Math.sqrt(1-e*e)),b=a*Math.sqrt(1-e*e),cx=W/2,cy=room/2+2,x=cx-a*e;
      g.strokeStyle='#ffffff8c';g.lineWidth=1;g.beginPath();g.ellipse(cx,cy,a,b,0,0,7);g.stroke();
      const M=(t*.5)%(2*Math.PI);let E=M+e*Math.sin(M);for(let i=0;i<9;i++)E-=(E-e*Math.sin(E)-M)/(1-e*Math.cos(E));
      g.fillStyle='#000';g.strokeStyle='#ffb868';g.lineWidth=1.5;g.beginPath();g.arc(x,cy,4.5,0,7);g.fill();g.stroke();root.GenesisStar&&root.GenesisStar.paint(g,cx-a*Math.cos(E),cy+b*Math.sin(E),7,s.kelvin||5772);
      const d=au=>au<1?T('{n} млн км',{n:near2(au*AU/1e6)}):au*AU>=1e9?T('{n} млрд км',{n:near2(au*AU/1e9)}):T('{n} млн км',{n:fmt(au*AU/1e6)});
      g.fillStyle='#c5cfe4';if(e<.02)say(g,d(s.au),W/2,H-5,W);else{g.textAlign='left';g.fillText(d(s.au*(1-e)),0,H-5);g.textAlign='right';g.fillText(d(s.au*(1+e)),W,H-5);}}
  };
  return {worlds,words,cells,draw,pace,large};
};
if(typeof module!=='undefined')module.exports=make;else root.GenesisHoles=make;
})(this);
