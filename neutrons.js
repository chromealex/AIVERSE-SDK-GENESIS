// Neutron stars and pulsars among «Другие звёзды»: their worlds for the wheel, the panel of numbers and its drawings.
// The data are world/neutrons.json (tools/world/neutrons.py); what stands there under `drawn` nobody has measured, and the panel says so.
//
//   const n=GenesisNeutrons({T,fmt,near2});
//   n.stars(json)      the stars as worlds, set 'far', kids: the planets and the companion
//   n.dress(w)         a star of the catalogue of planets that is one of these gets the same numbers;  n.words(w) its words again
//   n.cells(w,cell)    the panel;  n.draw  its drawings: (g,w,W,H,t)
((root)=>{
'use strict';
const LY=3.261564,AU=149597870.7,SUN=695700,TURN=7;                 // TURN: seconds one turn takes on the screen, Neutron.h slower()
const CLASS={magnetar:'magnetar',millisecond:'millisecond',pulsar:'pulsar',quiet:'quiet'};
const TOLD={
  crab:'Вспышку, в которой он родился, увидели в 1054 году, даже днём. Остались этот пульсар и Крабовидная туманность вокруг.',
  vela:'Один из самых ярких пульсаров в гамма-лучах. Вокруг него видны кольца горячего газа, который он разгоняет.',
  'cas-a':'Одна из самых молодых нейтронных звёзд нашей Галактики. Ей около 350 лет, и она стоит в середине разлетающейся оболочки.',
  'psr-b1919-21':'Первый найденный пульсар. Его ровные сигналы в 1967 году заметила Джоселин Белл и сначала пометила на ленте LGM, «зелёные человечки».',
  'psr-b1257-12':'У этого пульсара в 1992 году нашли первые планеты за пределами Солнечной системы.',
  geminga:'Её двадцать лет видели только в гамма-лучах и не могли понять, что это.',
  'rx-j1856':'Одна из самых близких нейтронных звёзд. Радиосигналов от неё нет, зато виден свет самой поверхности.',
  'psr-j0740-6620':'Одна из самых тяжёлых нейтронных звёзд, у которых масса измерена точно.',
  'psr-j0437-4715':'Ближайший пульсар, который делает оборот за тысячные доли секунды. Его размер измерил телескоп NICER.',
  'psr-j0030-0451':'Первая нейтронная звезда, у которой составили карту горячих пятен. Они оказались не на полюсах, а в одном полушарии.',
  'psr-j0737-3039':'Единственная известная пара, где пульсарами были обе звезды. По ней проверяют теорию Эйнштейна.',
  'psr-b1913-16':'Две нейтронные звезды сближаются, потому что теряют энергию на гравитационные волны. За это открытие дали Нобелевскую премию.',
  'psr-b1957-20':'Пульсар испаряет звезду рядом с собой своим излучением, поэтому его и назвали чёрной вдовой.',
  'psr-j1748-2446ad':'Самый быстрый из известных пульсаров: 716 оборотов в секунду. Экватор движется почти с четвертью скорости света.',
  'sgr-1806-20':'В декабре 2004 года этот магнетар за 0,2 секунды выбросил столько энергии, сколько Солнце излучает за четверть миллиона лет.',
  'psr-j2322-2650':'Он делает 289 оборотов в секунду. Его планету раскаляют гамма-лучи, а в её атмосфере из гелия телескоп «Уэбб» нашёл чистый углерод.',
  'psr-j1719-1438':'Его планета была звездой: пульсар содрал с неё почти всё. Осталось ядро плотнее золота.',
  'm62h':'Пульсар в шаровом скоплении M62. Его спутник весит как планета, но он почти вдвое плотнее Земли.',
  'psr-b1620-26':'Пульсар и белый карлик в шаровом скоплении M4. Вокруг обоих ходит планета, одна из самых старых: ей около 13 миллиардов лет.',
  'psr-b0329-54':'Один из самых ярких пульсаров в радиотелескопах. Есть ли у него планета, учёные ещё спорят.',
  'mxb-1658-298':'Нейтронная звезда забирает газ у соседней звезды. Диск из этого газа здесь не нарисован, а третье тело пока только вероятно.',
  '4u-0142-61':'Магнетар, вокруг которого нашли диск из пыли.'};
const MADE={mass:'масса',radius:'размер',heat:'температура',spots:'горячие пятна',magnet:'наклон магнитной оси',axis:'направление оси',turn:'поворот орбиты',tilt:'наклон орбиты',phase:'место звезды на орбите',star:'размер и цвет звезды рядом',planet:'размеры и вид планет',nebula:'узор туманности'};

const make=({T,fmt,near2})=>{
  const skies=root.GenesisSkies&&root.GenesisSkies({T}),where=q=>skies?skies.line(q.ra,q.dec):'';      // skies.js
  const said=n=>typeof n==='string'?T(n):n[T.code]||(T.code==='ru'?n.ru:n.en);
  const large=x=>{const zh=/^(zh|ja)$/.test(T.code);if(zh&&x>=1e4)return x.toLocaleString(T.locale,{notation:'compact',maximumSignificantDigits:2});for(const [k,u] of [[1e15,'квадрлн'],[1e12,'трлн'],[1e9,'млрд'],[1e6,'млн']])if(x>=k*.9995)return near2(x/k)+' '+T(u);return fmt(+x.toPrecision(2));};
  const span=ms=>ms<1e3?near2(ms)+' '+T('мс'):near2(ms/1e3)+' '+T('с'),circle=d=>d>=2?T.n(+d.toFixed(d<20?1:0),'день'):near2(d*24)+' '+T('ч');
  const type=q=>q.group==='magnetar'?CLASS.magnetar:!q.ms||q.dim?CLASS.quiet:q.ms<30?CLASS.millisecond:CLASS.pulsar;
  // Newton with the pull of Einstein at the surface, in g.
  const pull=q=>{const R=q.radiusKm*1e3,m=1476.625*q.massSun;return m*299792458**2/(R*R)/Math.sqrt(1-2*m/R)/9.80665;};
  function words(w){
    const q=w.neutron||w.beside;if(!q)return w;
    if(w.beside){const m=w.mate,dead=m.kind==='neutron';w.title=dead?said(m.name):T('Звезда у {n}',{n:q.id==='psr-b1957-20'?'PSR B1957+20':said(q.name).split(/, /)[0]});w.sub=T(dead?'нейтронная звезда':m.kind==='dwarf'?'белый карлик':'звезда');w.line=said(q.name).split(/, /)[0]+(/^(zh|ja)$/.test(T.code)?'。':'.')+where(q);w.type=w.sub;w.caption=T('Орбита измерена, вид звезды нарисован');w.notes={heat:T('оценка'),size:T('оценка'),mass:T('измерено'),light:''};return w;}
    const c=w.cls=root.GenesisStar.klass(w.starK,w.starR,null,w.dead);w.type=T(c.name);w.badge=c.letter;w.title=said(q.name).split(/, /)[0];w.sub=T(c.name);w.line=T(TOLD[q.id]||c.line)+where(q);w.caption=T('Лучи и магнитное поле глаз не увидел бы, они нарисованы');
    const tag=k=>q.drawn.includes(k)?T('оценка'):T('измерено');w.notes={heat:tag('heat'),size:tag('radius'),mass:tag('mass'),light:''};return w;
  }
  const dress=(w,q)=>{Object.assign(w,{neutron:q,dead:type(q),starK:q.kelvin,starR:q.radiusKm/SUN,radiusKm:q.radiusKm,massSun:q.massSun,starM:q.massSun,starL:(q.radiusKm/SUN)**2*(q.kelvin/5772)**4,ly:q.pc*LY,star:[q.ra,q.dec,q.pc*LY],meanC:q.kelvin-273.15,system:()=>null,links:q.sources.map(s=>s.url)});return w;};
  function beside(q){const m=q.mate,dead=m.kind==='neutron',R=m.radiusKm||m.radiusSun*SUN;
    return words({id:m.id,set:'far',kind:'star',parent:q.id,beside:q,mate:m,kids:[],moons:0,dead:dead&&'quiet',starK:m.kelvin,starR:R/SUN,radiusKm:R,massSun:m.massSun,starM:m.massSun,starL:(R/SUN)**2*(m.kelvin/5772)**4,meanC:m.kelvin-273.15,ly:q.pc*LY,star:[q.ra,q.dec,q.pc*LY],system:()=>null});}
  const stars=s=>s.neutrons.map((q,i)=>words(dress({id:q.id,set:'far',kind:'star',parent:null,order:i,kids:q.mate?[beside(q)]:[],moons:0},q)));
  function cells(w,cell){
    const q=w.neutron||w.beside,own=w.beside?{...w.mate,drawn:q.drawn}:q,mate=q.mate,dead=!w.beside||w.mate.kind==='neutron';
    const orbit=()=>cell('pair',T(w.beside?'Оборот вокруг пульсара':'Звезда рядом'),circle(mate.days),T('Между ними {n} км',{n:large(mate.au*AU)}),true);
    if(w.beside&&!dead){orbit();cell('heavy',T('Масса'),T('×{x} Солнца',{x:near2(w.starM)}),T('измерено'));return;}
    if(own.ms)cell('beat',T('Один оборот')+(own.ms<TURN*1e3?'. '+T('Показано медленнее: ×{n}',{n:large(TURN*1e3/own.ms)}):''),span(own.ms),T('{n} Гц',{n:near2(1e3/own.ms)}),true);      // in the heading: low screens hide the small print
    else cell('beat',T('Один оборот'),T('неизвестно'),T('Сигналов вращения не нашли'),true);
    cell('town',T('Поперечник'),near2(2*w.radiusKm)+' '+T('км'),w.beside||own.drawn.includes('radius')?T('Обычный размер, у этой звезды не измерен'):T('измерено'));
    cell('heavy',T('Масса'),T('×{x} Солнца',{x:near2(w.starM)}),w.beside||!own.drawn.includes('mass')?T('измерено'):T('Обычная масса, у этой звезды не измерена'));
    cell('press',T('Тяжесть'),large(+pull(own).toPrecision(2))+' g',T('Горы здесь ниже миллиметра'));
    if(own.gauss)cell('magnet',T('Магнитное поле'),'×'+large(own.gauss/.5),T('Сильнее земного. Посчитано по тому, как тормозит вращение'));
    if(!w.beside)cell('heat',T('На поверхности'),large(w.meanC)+' °C',w.notes.heat);
    if(mate)orbit();
    if(q.planets&&!w.beside)cell('kids',T('Планеты'),fmt(q.planets.length),T('Те, что уже нашли'));
    if(!w.beside)cell('away',T('От Земли'),T('{n} св. лет',{n:fmt(+w.ly.toPrecision(2))}),q.rough?T('оценка'):'');
    cell('known',T('Что здесь нарисовано'),T('Изгиб света рассчитан'),T('Не измерено, нарисовано: {list}.',{list:own.drawn.map(k=>T(MADE[k])).join(', ')})+' '+T('Лучи и магнитное поле невидимы, они показаны условно.'),true);
  }
  const say=(g,t,x,y,W)=>{const m=g.measureText(t).width/2;g.textAlign='center';g.fillText(t,Math.max(m,Math.min(W-m,x)),y);};
  const ball=(g,x,y,r)=>{const q=g.createRadialGradient(x,y,r*.6,x,y,r*2.2);q.addColorStop(0,'#7fb2ff70');q.addColorStop(1,'#4a80ff00');g.fillStyle=q;g.beginPath();g.arc(x,y,r*2.2,0,7);g.fill();const b=g.createRadialGradient(x-r*.3,y-r*.3,0,x,y,r);b.addColorStop(0,'#fff');b.addColorStop(1,'#8db8ff');g.fillStyle=b;g.beginPath();g.arc(x,y,r,0,7);g.fill();};
  const draw={
    // The star turns, slowed, and the pulse is written on a tape as the beam goes by. Nothing on it flashes.
    beat(g,w,W,H,t){const q=w.neutron||w.mate,r=Math.min(H*.16,11),x=r*2.6+6,y=H/2,a=t*2*Math.PI/TURN;if(!q.ms){ball(g,x,y,r);return;}
      g.save();g.translate(x,y);g.rotate(-.5);const c=Math.cos(a);for(const s of [1,-1]){const l=c*s*r*2.7,q=g.createLinearGradient(0,0,l,0);q.addColorStop(0,'#a9c8ffd0');q.addColorStop(1,'#a9c8ff00');g.fillStyle=q;g.beginPath();g.moveTo(0,0);g.lineTo(l,-r*.5);g.lineTo(l,r*.5);g.fill();}g.restore();ball(g,x,y,r);
      const x0=x+r*3+4;g.strokeStyle='#a9c8ff';g.lineWidth=1.5;g.beginPath();for(let i=0;i<=W-x0;i++){const p=((t-(W-x0-i)/(W-x0)*TURN*2.4)/TURN%1+1)%1,d=Math.min(p,1-p),e=Math.abs(p-.5),v=Math.exp(-((d/.035)**2))+.35*Math.exp(-((e/.045)**2));g.lineTo(x0+i,H*.78-v*H*.56);}g.stroke();},
    // Beside the ring of Moscow's roads, 39 km across: Garden Ring and MKAD are what people know, elsewhere it is a city forty kilometres wide.
    town(g,w,W,H){const d=2*w.radiusKm,k=Math.min((H-20)/39,(W-20)/39),x=W/2,y=(H-16)/2;g.strokeStyle='#ffffff70';g.fillStyle='#ffffff10';g.lineWidth=1.5;g.beginPath();g.ellipse(x,y,17*k,19.5*k,.1,0,7);g.fill();g.stroke();g.lineWidth=1;g.strokeStyle='#ffffff38';for(const f of [.3,.62]){g.beginPath();g.ellipse(x,y,17*k*f,19.5*k*f,.1,0,7);g.stroke();}for(let i=0;i<9;i++){const a=i*.698+.2;g.beginPath();g.moveTo(x+5*k*Math.cos(a),y+5*k*Math.sin(a));g.lineTo(x+17.5*k*Math.cos(a),y+18.5*k*Math.sin(a));g.stroke();}
      g.globalAlpha=.88;ball(g,x,y,d*k/2);g.globalAlpha=1;g.fillStyle='#c5cfe4';say(g,T('Москва внутри МКАД'),x,H-3,W);},
    pair(g,w,W,H,t){const q=w.neutron||w.beside,s=q.mate,e=s.e||0,f=q.massSun/(q.massSun+s.massSun),a=Math.min((W-26)/2,(H-16)/2/Math.sqrt(1-e*e)),b=a*Math.sqrt(1-e*e),X=W/2,Y=H/2,M=(t*.7)%(2*Math.PI);let E=M+e*Math.sin(M);for(let i=0;i<9;i++)E-=(E-e*Math.sin(E)-M)/(1-e*Math.cos(E));
      const dx=a*(Math.cos(E)-e),dy=b*Math.sin(E);g.lineWidth=1;g.strokeStyle='#ffffff60';for(const [k,z] of [[f,1],[1-f,-1]]){g.beginPath();g.ellipse(X-z*a*e*k,Y,a*k,b*k,0,0,7);g.stroke();}
      if(s.kind==='neutron')ball(g,X+dx*f,Y+dy*f,4);else root.GenesisStar&&root.GenesisStar.paint(g,X+dx*f,Y+dy*f,s.kind==='dwarf'?4:7,s.kelvin);ball(g,X-dx*(1-f),Y-dy*(1-f),4);}
  };
  return {stars,dress,words,cells,draw,pull,beside};
};
if(typeof module!=='undefined')module.exports=make;else root.GenesisNeutrons=make;
})(this);
