// Stars unlike the Sun among «Другие звёзды»: red supergiants, flattened stars, white and brown dwarfs, close pairs.
// The data are world/suns.json (tools/world/suns.py); what stands there under `drawn` nobody has measured, and the panel says so.
//
//   const n=GenesisSuns({T,fmt,near2});
//   n.stars(json)      the systems as worlds of the wheel: the first star, its companions in kids
//   n.words(w)         its words again, for another language
//   n.cells(w,cell)    the panel;  n.draw  its drawings: (g,w,W,H,t)
((root)=>{
'use strict';
const LY=3.261564,AU=149597870.7,SUN=695700,LIVE=45,PASS=60,DRIFT=.35,RIM=26;        // LIVE: Supergiant.h kLive; PASS, DRIFT: Dwarf.h; RIM: Pair.h kTurn
const TOLD={
  'alpha-centauri-a':'Ближайшая к нам звезда, похожая на Солнце: она чуть тяжелее и ярче. С соседкой B они обходят друг друга за 80 лет, а вокруг обеих ходит Проксима со своими планетами.',
  'alpha-centauri-b':'Она немного меньше и холоднее Солнца. Соседка A то подходит к ней почти как Сатурн к Солнцу, то уходит дальше Нептуна.',
  'alpha-centauri-s1':'Планету никто не подтвердил. В августе 2024 года телескоп Джеймса Уэбба увидел рядом со звездой A слабую точку, похожую на газовый гигант, но в следующих наблюдениях её не нашли.',
  betelgeuse:'Красный сверхгигант в плече Ориона. На месте Солнца он занял бы всё до пояса астероидов. Газ на нём кипит немногими ячейками, каждая шире земной орбиты.',
  siwarha:'Её искали сто лет и нашли в 2025 году: маленькая звезда летит прямо сквозь внешние слои Бетельгейзе.',
  antares:'Красное сердце Скорпиона. Он в 680 раз шире Солнца, но такой рыхлый, что его край похож на туман.',
  'antares-b':'Горячая голубая звезда рядом с Антаресом. Один оборот вокруг него длится больше тысячи лет.',
  'r-doradus':'Первая звезда после Солнца, на которой увидели, как движется кипящий газ. Каждая ячейка в 75 раз шире Солнца и живёт около месяца.',
  mira:'Она дышит: за 332 дня раздувается, сжимается и меняет яркость в сотни раз. Иногда её видно без телескопа, иногда нет.',
  'mira-b':'Белый карлик, который ловит ветер Миры.',
  rigel:'Голубой сверхгигант, самая яркая звезда Ориона. Он светит как сто с лишним тысяч Солнц.',
  achernar:'Она вертится так быстро, что сплющилась: по экватору на треть шире, чем от полюса до полюса. Полюса у неё горячее.',
  vega:'Оборот за 17 часов сплющил и её. Мы смотрим почти точно на её полюс, поэтому долго этого не замечали.',
  r136a1:'Самая массивная из известных звёзд, в соседней галактике, Большом Магеллановом Облаке. Её свет сдувает с неё собственный газ.',
  sirius:'Самая яркая звезда ночного неба. Рядом с ней ходит белый карлик.',
  'sirius-b':'Ядро умершей звезды: масса как у Солнца, а размером меньше Земли. Ложка его вещества весит тонны.',
  'ztf-j2033':'Белый карлик с двумя лицами: на одной половине водород, на другой гелий. Почему так, пока не знают.',
  'ztf-j1901':'Один из самых маленьких белых карликов: тяжелее Солнца, а шириной немного больше Луны. Оборот за семь минут.',
  'luhman-16-a':'Ближайшие к нам коричневые карлики. Они величиной с Юпитер, а облака там из каменной пыли.',
  'luhman-16-b':'Облака здесь рвутся, и в просветах виден жар снизу. Поэтому за один оборот её яркость заметно меняется.',
  'wise-0855':'Самый холодный из известных: на нём около 12 градусов тепла, как у нас осенью. Глаз увидел бы почти чёрный шар.',
  algol:'Звезда-демон: каждые 2 дня и 21 час она тускнеет, потому что её заслоняет соседка. Газ соседки падает прямо на неё.',
  'algol-b':'Раньше она была тяжелее соседки, но отдала ей свой газ. Она вытянута каплей.',
  'algol-c':'Третья звезда. Она обходит тесную пару за 680 дней.',
  'beta-lyrae':'Голубая звезда спрятана в толстом диске газа, который течёт к ней от соседки. Каждый год пара кружится на 19 секунд медленнее.',
  'beta-lyrae-b':'Она отдаёт соседке массу Солнца за каких-то 50 тысяч лет.',
  'w-uma':'Две звезды касаются друг друга и делают оборот за 8 часов.',
  'w-uma-b':'Меньшая из двух касающихся звёзд.',
  'ss-cygni':'Белый карлик собирает газ соседки в диск. Каждые семь или восемь недель диск вспыхивает.',
  'ss-cygni-b':'Оранжевая звезда, из которой соседка вытягивает газ.',
  't-crb':'Раз в восемьдесят лет газ на белом карлике взрывается, и на небе появляется новая звезда. В прошлый раз это было в 1946 году, следующего взрыва ждут.',
  't-crb-b':'Красный гигант, который кормит белый карлик своим газом.',
  'hm-cancri':'Два белых карлика делают оборот вокруг друг друга за 5 минут 21 секунду. Быстрее пары не знают.',
  'hm-cancri-b':'Лёгкий белый карлик. Он отдаёт газ соседу, а места для диска между ними нет.'};
// Where a star has a name of its own in a language; the rest go by the names of suns.json.
const NAMES={'alpha-centauri-a':{ja:'アルファ・ケンタウリA',zh:'南门二A'},'alpha-centauri-b':{ja:'アルファ・ケンタウリB',zh:'南门二B'},
  betelgeuse:{de:'Beteigeuze',fr:'Bételgeuse',ja:'ベテルギウス',zh:'参宿四'},antares:{fr:'Antarès',ja:'アンタレス',zh:'心宿二'},'antares-b':{fr:'Antarès B',ja:'アンタレスB',zh:'心宿二B'},mira:{ja:'ミラ',zh:'蒭藁增二'},'mira-b':{ja:'ミラB',zh:'蒭藁增二B'},
  rigel:{ja:'リゲル',zh:'参宿七'},achernar:{ja:'アケルナル',zh:'水委一'},vega:{de:'Wega',fr:'Véga',ja:'ベガ',zh:'织女星'},sirius:{es:'Sirio',ja:'シリウス',zh:'天狼星'},'sirius-b':{es:'Sirio B',ja:'シリウスB',zh:'天狼星B'},algol:{ja:'アルゴル',zh:'大陵五'},'algol-b':{ja:'アルゴルB',zh:'大陵五B'},'algol-c':{ja:'アルゴルC',zh:'大陵五C'}};
const CLASS={sirius:'A0V'};                  // hotter than its class says
const MADE={radius:'размер',heat:'температура',mass:'масса',phase:'место звезды на орбите',turn:'поворот орбиты',tilt:'наклон орбиты',axis:'направление оси',disc:'размер и жар диска',clouds:'расположение облаков'};
// The orbits of the planets, au: beside a supergiant they say more than the Sun does.
const ORBITS=[[.387,'Меркурий'],[.723,'Венера'],[1,'Земля'],[1.524,'Марс'],[5.203,'Юпитер']];

const make=({T,fmt,near2})=>{
  const skies=root.GenesisSkies&&root.GenesisSkies({T}),where=q=>skies?skies.line(q.ra,q.dec):'';      // skies.js
  const said=n=>typeof n==='string'?T(n):n[T.code]||(T.code==='ru'?n.ru:n.en);
  const large=x=>{const zh=/^(zh|ja)$/.test(T.code);if(zh&&x>=1e4)return x.toLocaleString(T.locale,{notation:'compact',maximumSignificantDigits:2});for(const [k,u] of [[1e12,'трлн'],[1e9,'млрд'],[1e6,'млн']])if(x>=k*.9995)return near2(x/k)+' '+T(u);return x<100?near2(x):fmt(+x.toPrecision(2));};
  const span=d=>d>730?T.n(+(d/365.25).toPrecision(3),'год'):d>=2?T.n(+d.toFixed(d<20?1:0),'день'):d*24>=1?near2(d*24)+' '+T('ч'):near2(d*1440)+' '+T('мин');
  const kindOf=b=>b.odd&&b.odd.kind==='supergiant'?b.radiusSun>450?'красный сверхгигант':'красный гигант':b.massSun<.075?'коричневый карлик':'';
  const made=w=>[...new Set([...w.sun.drawn,...(w.member.drawn||[])])];
  function words(w){
    if(w.candidate){const b=w.member,tag=k=>T(b.drawn.includes(k)?'оценка':'по публикации');w.short=b.id.slice(-2).toUpperCase();w.title=T('Кандидат {n}',{n:w.short});w.sub=T('не подтверждён');w.type=T('Планета не подтверждена');w.line=T(TOLD[b.id]);w.caption=T('Планета не подтверждена, её вид и орбита условные');
      w.notes={heat:tag('heat'),size:tag('radius'),mass:tag('mass')};return w;}
    const b=w.member,c=w.cls=root.GenesisStar.klass(w.starK,w.starR,CLASS[b.id]),name=kindOf(b)||c.name;w.type=T(name);w.badge=c.letter;w.title=((NAMES[b.id]||{})[T.code]||said(b.name)).split(/, /)[0];w.sub=T(name);const own_=/^(.*\S)\s*([A-F][a-z]?)$/.exec(w.title);w.short=own_?own_[2]:'';w.whole=own_&&b.parent<0?own_[1]:'';w.line=T(TOLD[b.id]||c.line)+where(w.sun);
    w.caption=T(b.odd&&b.odd.kind==='dwarf'?'Облака измерены только в среднем, их узор нарисован':b.odd&&(b.odd.pair||b.odd.drop)?'Звёзды и орбита измерены, путь газа рассчитан, его узор нарисован':'Размер, цвет и место измерены, узор поверхности нарисован');
    const own=b.drawn||[],close=w.sun.bodies[1]&&w.sun.bodies[1].days<36525&&!(b.odd&&b.odd.kind==='supergiant'),        // weighed by its orbit; any other mass comes from a model of stars
      tag=k=>own.includes(k)||w.sun.drawn.includes(k)||k==='mass'&&!close?T('оценка'):T('измерено');w.notes={heat:tag('heat'),size:tag('radius'),mass:tag('mass'),light:''};return w;
  }
  const one=(q,b)=>words({id:b.id,set:'far',kind:'star',parent:b.parent<0?null:q.id,sun:q,member:b,kids:[],moons:0,starK:b.kelvin,starR:b.radiusSun,radiusKm:b.radiusSun*SUN,massSun:b.massSun,starM:b.massSun,starL:b.radiusSun**2*(b.kelvin/5772)**4,meanC:b.kelvin-273.15,ly:q.pc*LY,star:[q.ra,q.dec,q.pc*LY],au:b.au,ecc:b.e,periodDays:b.days,phase0:b.phase,inGalaxy:q.galaxy||null,system:()=>null,links:q.sources.map(s=>s.url)});
  // A planet that somebody has seen once: it stands in its place with a word about that.
  const unsure=(q,b)=>{const s=q.bodies[b.parent];let face='';const w={id:b.id,set:'far',kind:'planet',candidate:true,parent:s.id,sun:q,member:b,gassy:true,flies:true,radiusKm:b.radiusEarth*6371,meanC:b.kelvin-273.15,massEarth:b.gas.massEarth,au:b.au,ecc:b.e,periodDays:b.days,phase0:b.phase,starK:s.kelvin,starM:s.massSun,starL:s.radiusSun**2*(s.kelvin/5772)**4,ly:q.pc*LY,star:[q.ra,q.dec,q.pc*LY],links:q.sources.map(s=>s.url)};
    Object.defineProperty(w,'thumb',{enumerable:true,get:()=>{const c=!face&&root.GenesisGas&&root.GenesisGas.face(b,s,176);return face||(face=c?c.toDataURL('image/png'):'');}});return words(w);};
  const stars=s=>s.suns.map((q,i)=>{const [first,...rest]=q.bodies.map(b=>b.gas?unsure(q,b):one(q,b));rest.sort((a,b)=>a.member.parent-b.member.parent||a.au-b.au);first.guests=q.guests;first.kids=rest;first.moons=rest.length;first.order=i;return first;});

  // How many times faster than in nature the gas runs here, as the layers count it.
  function hurry(w){const b=w.member,o=b.odd||{};if(o.kind==='supergiant')return (o.turnover||150)*86400/LIVE;if(o.kind==='dwarf')return w.radiusKm*1e3*DRIFT/PASS/(o.wind||300);
    if(o.pair){const m=w.sun.bodies[1],r=(o.pair.disc||w.radiusKm*1e3)/(m.au*AU*1e3);return Math.sqrt(r**3*(1+m.massSun/b.massSun))*m.days*86400/RIM;}return 0;}
  function cells(w,cell){
    if(w.candidate){
      cell('known',T('Планета не подтверждена'),T('Её видели один раз'),T('Если она есть, это газовый гигант. Размер, масса и орбита взяты из статьи об этом наблюдении, место на орбите условное'),true);
      cell('heat',T('Температура'),large(w.meanC)+' °C',w.notes.heat,true);
      cell('orbit',T('Год'),span(w.periodDays),T('Слева ближе всего к звезде, справа дальше')+'. '+T('Зелёное кольцо: вода может быть жидкой'),true);
      cell('size',T('Размер рядом с Землёй'),'×'+near2(w.radiusKm/6371),T('Поперечник {d} км',{d:large(2*w.radiusKm)})+', '+w.notes.size);
      cell('heavy',T('Масса'),T('×{x} Земли',{x:near2(w.massEarth)}),w.notes.mass);
      cell('away',T('От Земли'),T('{n} св. лет',{n:fmt(+w.ly.toFixed(2),2)}),'');return;
    }
    const b=w.member,q=w.sun,R=w.starR,small=b.massSun<.075?'jove':R<.05?'earth':'',mate=b.parent<0?q.bodies[1]:b,fast=hurry(w);
    const km=T('Поперечник {d} км',{d:large(2*w.radiusKm)})+', '+w.notes.size;
    if(small==='earth')cell('scale',T('Размер рядом с Землёй'),'×'+near2(w.radiusKm/6371),km,true);
    else if(small==='jove')cell('scale',T('Размер рядом с Юпитером'),'×'+near2(w.radiusKm/69911),km,true);
    else cell('scale',T('Размер рядом с Солнцем'),'×'+near2(R),R>80?T('На месте Солнца она дошла бы до орбиты: {o}',{o:T(reach(R*SUN/AU))}):km,true);
    cell('heat',T(small==='jove'?'Температура':'На поверхности'),large(w.meanC)+' °C',b.poleK?T('На полюсах {a} °C, на экваторе {b} °C',{a:large(b.poleK-273),b:large(b.equatorK-273)}):w.notes.heat,true);
    cell('heavy',T('Масса'),small==='jove'?T('×{x} Юпитера',{x:near2(b.massSun/9.5459e-4)}):T('×{x} Солнца',{x:near2(b.massSun)}),w.notes.mass);
    if(small!=='jove')cell('shine',T('Светит'),T('×{x} Солнца',{x:large(w.starL)}),'');
    if(small==='earth')cell('press',T('Тяжесть'),large(1.32712440018e20*b.massSun/(w.radiusKm*1e3)**2/9.80665)+' g',T('Во столько раз сильнее земной'));
    if(b.turnHours)cell('spin',T('Один оборот'),span(b.turnHours/24),b.equatorSun?T('Экватор шире полюсов в {x} раза',{x:near2(b.equatorSun/b.polarSun)}):'',!!b.equatorSun);
    if(b.odd&&b.odd.pulse)cell('beat2',T('Раздувается и сжимается'),span(b.odd.period),T('Здесь это показано за {n} с',{n:fmt(Math.round(b.odd.period*86400/fast))}));
    if(b.gauss)cell('magnet',T('Магнитное поле'),'×'+large(b.gauss/.5),T('Сильнее земного'));
    if(mate)cell('dance',T(b.parent<0?'Звезда рядом':'Оборот вокруг соседней звезды'),span(mate.days),T('Между ними {n} км',{n:large(mate.au*AU)}),true);
    cell('away',T('От Земли'),T('{n} св. лет',{n:fmt(w.ly<100?+w.ly.toFixed(w.ly<10?2:1):+w.ly.toPrecision(3),w.ly<10?2:w.ly<100?1:0)}),w.ly<1900?T('Мы видим её такой, какой она была около {y} года',{y:Math.floor(new Date().getFullYear()-w.ly)}):T('Свет оттуда идёт {t}',{t:T.n(+w.ly.toPrecision(3),'год')}));
    const list=made(w).map(k=>T(MADE[k]));cell('known',T('Что здесь нарисовано'),fast>1.5?T('Газ движется быстрее: ×{n}',{n:large(fast)}):T('Узор поверхности'),(fast>5e3?T('В жизни за минуту здесь ничего бы не сдвинулось.')+' ':'')+(b.odd&&b.odd.face?T('Разница половин усилена.')+' ':'')+(list.length?T('Не измерено, нарисовано: {list}.',{list:list.join(', ')}):''),true);
  }
  const reach=au=>{let n=ORBITS[0][1];for(const [a,t] of ORBITS)if(au>a)n=t;return n;};
  const say=(g,t,x,y,W)=>{const m=g.measureText(t).width/2;g.textAlign='center';g.fillText(t,Math.max(m,Math.min(W-m,x)),y);};
  const disc=(g,x,y,r,k,glow=.5)=>root.GenesisStar.paint(g,x,y,r,k,glow,Math.min(r*1.6,r+18));
  const draw={
    // True to scale. A giant stands with the orbits of the planets, for the Sun beside it would be a grain; a dead star with the Earth.
    scale(g,w,W,H){
      const R=w.radiusKm,small=w.massSun<.075?69911:w.starR<.05?6371:0,ink='#c5cfe4';g.save();g.beginPath();g.rect(0,0,W,H);g.clip();
      if(small){const D=2*(R+small),k=Math.min((H-22)/2/Math.max(R,small),(W-50)/D),a=R*k,b=small*k,x=(W-2*(a+b)-26)/2+a,y=(H-14)/2;disc(g,x,y,a,w.starK);const u=x+a+26+b,q=g.createRadialGradient(u-b*.4,y-b*.4,0,u,y,b);for(const [s,c] of small>1e4?[[0,'#ead9bd'],[1,'#8a6547']]:[[0,'#9ed0ff'],[.6,'#2f6fb4'],[1,'#123357']])q.addColorStop(s,c);g.fillStyle=q;g.beginPath();g.arc(u,y,b,0,7);g.fill();g.fillStyle=ink;say(g,T(small>1e4?'Юпитер':'Земля'),u,H-2,W);}
      else if(w.starR>80){const au=R/AU,most=ORBITS.find(o=>o[0]>au)||ORBITS[4],k=(W-16)/(au+most[0]*1.08),x=8+au*k-Math.max(0,au*k*2-W*.62)*.5,y=H/2;disc(g,x,y,au*k,w.starK,.4);
        g.lineWidth=1;g.textAlign='center';let last=-99;for(const [a,t] of ORBITS){if(a>most[0])break;g.strokeStyle=a<au?'#00000070':'#ffffff60';g.beginPath();g.arc(x,y,a*k,0,7);g.stroke();const X=x+a*k;g.fillStyle=a<au?'#1a0d06':ink;if((a===1||a>=au||a>1.3)&&X-last>g.measureText(T(t)).width+4&&X<W-8){g.save();g.translate(X-4,y);g.rotate(-Math.PI/2);g.fillText(T(t),0,0);g.restore();last=X;}}
        g.fillStyle='#fff6d8';g.beginPath();g.arc(x,y,Math.max(1.2,SUN/AU*k),0,7);g.fill();}
      else {const k=Math.min((H-20)/2/Math.max(R,SUN),(W-50)/(2*(R+SUN))),a=R*k,b=Math.max(1.2,SUN*k),x=(W-2*(a+b)-22)/2+a,y=(H-12)/2;
        const m=w.member;if(m.equatorSun){g.save();g.translate(x,y);g.rotate(-.35);g.scale(m.equatorSun/w.starR,m.polarSun/w.starR);disc(g,0,0,a,w.starK);g.restore();}else disc(g,x,y,a,w.starK);disc(g,x+a+22+b,y,b,5772);g.fillStyle=ink;say(g,T('Солнце'),x+a+22+b,H-2,W);}
      g.restore();},
    // The pair in its own proportions, seen along the axis; for the wide ones the stars are dots.
    dance(g,w,W,H,t){const q=w.sun,a=q.bodies[0],s=w.member.parent<0?q.bodies[1]:w.member,e=s.e||0,f=a.massSun/(a.massSun+s.massSun),A=Math.min((W-26)/2,(H-14)/2/Math.sqrt(1-e*e)),B=A*Math.sqrt(1-e*e),X=W/2,Y=H/2,M=(t*.5)%(2*Math.PI);let E=M+e*Math.sin(M);for(let i=0;i<9;i++)E-=(E-e*Math.sin(E)-M)/(1-e*Math.cos(E));
      const dx=A*(Math.cos(E)-e),dy=-B*Math.sin(E),k=A/(s.au*AU);g.lineWidth=1;g.strokeStyle='#ffffff50';for(const [h,z] of [[f,1],[1-f,-1]]){g.beginPath();g.ellipse(X-z*A*e*h,Y,A*h,B*h,0,0,7);g.stroke();}
      const near=(a.radiusSun+s.radiusSun)*SUN*k>4,ball=(b,x,y,least)=>disc(g,x,y,Math.max(near?b.radiusSun*SUN*k:0,least),b.kelvin,.35),x1=X+dx*f,y1=Y+dy*f,x0=X-dx*(1-f),y0=Y-dy*(1-f);
      if(a.odd&&a.odd.pair){g.strokeStyle='#ffd9a8b0';g.lineWidth=2;g.beginPath();g.moveTo(x1,y1);const n=Math.hypot(x0-x1,y0-y1)||1,ux=(x0-x1)/n,uy=(y0-y1)/n;g.quadraticCurveTo((x0+x1)/2+uy*n*.12,(y0+y1)/2-ux*n*.12,x0+uy*n*.09,y0-ux*n*.09);g.stroke();if(a.odd.pair.disc){g.fillStyle='#ffe2bc66';g.beginPath();g.arc(x0,y0,a.odd.pair.disc/1e3*k,0,7);g.fill();}}
      ball(s,x1,y1,s.radiusSun<.05?2:3.5);ball(a,x0,y0,a.radiusSun<.05?2:4);},
    // A flattened star turns: a mark on its equator goes round.
    spin(g,w,W,H,t){const m=w.member;if(!m.equatorSun)return;const r=Math.min(H/2-8,W/5),k=r/m.equatorSun,p=m.polarSun*k,x=W/2,y=H/2;g.save();g.translate(x,y);g.save();g.scale(1,p/r);disc(g,0,0,r,w.starK,.4);g.restore();g.strokeStyle='#ffffff70';g.setLineDash([3,3]);g.beginPath();g.arc(0,0,p,0,7);g.stroke();g.setLineDash([]);
      g.beginPath();g.moveTo(0,-p-7);g.lineTo(0,p+7);g.stroke();const a=t*.9;for(let i=0;i<3;i++){const b=a+i*2.094,c=Math.cos(b);if(c<0)continue;g.fillStyle='#20304c88';g.beginPath();g.ellipse(Math.sin(b)*r*.98,0,3.2*c+.4,3.2,0,0,7);g.fill();}g.restore();}
  };
  return {stars,words,cells,draw,hurry};
};
if(typeof module!=='undefined')module.exports=make;else root.GenesisSuns=make;
})(globalThis);
