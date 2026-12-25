// A planet from the disc it was born in to the death of its star, under one slider.
//
//   const time = GenesisTime.mount(section, {});
//   time.show({base: 'earth/', name});     // reads base + 'evolution/' (examples/evolution.py) and base + 'globe/'
//   time.go(4.2);                          // Gyr after birth
//   GenesisTime.mount(section, {onChange: facts => ...});          // the numbers of the moment on every move
//   GenesisTime.mount(section, {age: t => ...});                  // no picture here: the scene of the page shows the age t, null is today
//   (await GenesisTime.story('earth/')).facts(2.5)                 // the same numbers without the picture
//
// The numbers, maps and dates come from evolution.json; every one of them says where it is from
// (model, rocks, papers). This file only draws them: one sphere in one fragment shader, two maps
// blended into a third, so the planet changes smoothly wherever the slider jumps.
// What is drawn by eye and not computed: the disc, lava, impacts, steam, cloud and coast detail.
(function(){
'use strict';
const T=window.T||Object.assign((t,v)=>v?t.replace(/\{(\w+)\}/g,(m,k)=>v[k]??m):t,{num:(x,d=0)=>Number(x).toLocaleString('ru-RU',{maximumFractionDigits:d})});
const num=(x,d)=>T.num(x,d),esc=s=>String(s??'').replace(/[&<>"]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c]));
const clamp=(x,a,b)=>Math.min(b,Math.max(a,x)),lerp=(a,b,k)=>a+(b-a)*k,smooth=(a,b,x)=>{x=clamp((x-a)/(b-a),0,1);return x*x*(3-2*x);};
const calm=matchMedia('(prefers-reduced-motion:reduce)');

// ---- words ------------------------------------------------------------------------------------------
// Ages: billions of years, or millions below 0.1.
// Chinese and Japanese count in 10^8 (e) and 10^4 (w) years.
const span=g=>g>=.0995?T('{n} млрд лет',{n:num(g,g<10?2:1),e:num(g*10,g<10?1:0)}):T('{n} млн лет',{n:num(g*1000,g<.01?1:0),w:num(g*1e5,0)});
function when(t,now){
  const d=now-t;if(Math.abs(d)<.004)return T('Сегодня');
  return d>0?T('{span} назад',{span:span(d)}):T('Через {span}',{span:span(-d)});
}
const EVENTS={
  disc:()=>[T('Диск пыли и газа'),T('Вокруг молодой звезды пыль слипается в камни, а камни в зародыши планет. Такие диски живут несколько миллионов лет.')],
  born:e=>[T('Планета собралась'),e.assumed?T('Когда именно она выросла, неизвестно. Принято {span} после рождения звезды.',{span:span(e.t)}):T('Марс вырос очень быстро, за несколько миллионов лет: об этом говорит состав марсианских метеоритов.')],
  moon:()=>[T('Удар, создавший Луну'),T('В Землю врезалось тело размером с планету. Из обломков собралась Луна, а сама Земля расплавилась. Возраст взят из лунных цирконов.')],
  magma:e=>[T('Океан магмы'),e.long?T('Звезда греет так сильно, что пар не выпадает дождём и держит расплав горячим. Он остывает долго.'):T('Вся поверхность расплавлена. Без лишнего тепла от звезды она застывает за несколько миллионов лет.')],
  rain:()=>[T('Первый дождь'),T('Атмосфера остыла, и пар пролился на поверхность. Так появляется первый океан.')],
  zircon:()=>[T('Древнейшие минералы Земли'),T('Цирконам из Австралии 4,4 млрд лет. По их составу видно, что рядом уже были кора и вода.')],
  stromatolites:()=>[T('Древние следы жизни'),T('Микробы оставили слоистые постройки у горячих источников. Им 3,48 млрд лет.')],
  snowball0:()=>[T('Первая «Земля-снежок»'),T('Ледники дошли до тропиков. Это знают из горных пород: модель такого оледенения не находит.')],
  snowball1:()=>[T('«Земля-снежок»: стертское оледенение'),T('Лёд накрыл планету почти на 60 миллионов лет, от полюсов до экватора. Это знают из горных пород: модель такого оледенения не находит.')],
  snowball2:()=>[T('«Земля-снежок»: мариноанское оледенение'),T('Последний раз, когда льды сошлись у экватора. Вскоре после него появились животные.')],
  oxygen:()=>[T('Кислород в атмосфере'),T('Микробы, живущие на свету, наполнили атмосферу кислородом. Насовсем он остался 2,2 млрд лет назад.')],
  animals:()=>[T('Первые животные'),T('Дикинсония, плоское существо на дне моря. В её отпечатках нашли следы животного жира.')],
  landplants:()=>[T('Растения выходят на сушу'),T('Споры первых наземных растений найдены в породах Аргентины. До этого суша была голой.')],
  columbia:()=>[T('Суперконтинент Колумбия'),T('Почти вся суша того времени сошлась вместе. Она голая: растений на ней ещё нет.')],
  rodinia:()=>[T('Суперконтинент Родиния'),T('Материки снова собрались вместе. Позже они разойдутся, и начнутся великие оледенения.')],
  gondwana:()=>[T('Гондвана'),T('Африка, Южная Америка, Индия, Австралия и Антарктида срослись в один большой материк.')],
  oldPangaea:()=>[T('Пангея'),T('Почти вся суша стала одним материком. На юге его накрывали ледники.')],
  greatDying:()=>[T('Самое большое вымирание'),T('Извержения в Сибири перегрели планету, и погибло больше четырёх пятых видов моря. На опустевшей суше позже появятся динозавры.')],
  jurassic:()=>[T('Время гигантов'),T('Конец юрского периода: на западе Америки живут диплодоки, брахиозавры, стегозавры и аллозавры. Спуститесь к ним.')],
  lastDinosaurs:()=>[T('Последние динозавры'),T('На западе Америки живут тираннозавр и трицератопс. Через миллион лет в Землю врежется астероид, и из динозавров уцелеют только птицы.')],
  atlantic:()=>[T('Открывается Атлантический океан'),T('Пангея раскололась, Америка отходит от Африки. Океан между ними растёт до сих пор.')],
  pangaea:(e,d)=>[T('Новый суперконтинент'),d&&d.moves?T('Материки могут снова сойтись в один, и внутри него станет слишком жарко для большинства млекопитающих. Как они пойдут, неизвестно: здесь показан один из возможных путей.'):T('Материки могут снова сойтись в один, и внутри него станет слишком жарко для большинства млекопитающих. Здесь материки оставлены на сегодняшних местах.')],
  c3:()=>[T('Большинству растений не хватает углекислого газа'),T('Его остаётся меньше 150 частей на миллион. Деревья уходят; дольше держатся травы вроде кукурузы, которым хватает и меньшего.')],
  valleys:()=>[T('Реки на Марсе'),T('Высохшие русла говорят, что тогда по Марсу текла вода. Модель его согреть не может и показывает лёд. Почему Марс был тёплым, до сих пор спорят.')],
  venusSea:()=>[T('Был ли на Венере океан?'),T('Работы спорят: в одних расчётах пар так и не пролился дождём, в других океан был почти три миллиарда лет. Модель здесь на стороне первых.')],
  runaway:(e,d)=>{const b=d&&blur(d);return [T('Океан выкипает'),T('Атмосфера так влажна, что пар запирает тепло, и остановить нагрев нечему. Океан выкипает за десятки тысяч лет, а пар уходит в космос сотни миллионов лет.')+(b?' '+T('По ошибкам измерений и по спору моделей это случится между {a} и {b}.',{a:span(b[0]),b:span(b[1])}):'')];},
  microbes:()=>[T('Появляются микробы'),T('Океан остыл и успокоился: с этого времени в нём могли бы жить микробы.')],
  green:()=>[T('Суша зеленеет'),T('В атмосфере набралось кислорода, и озон закрыл сушу от ультрафиолета. Растения могут выйти из воды.')],
  beasts:()=>[T('Появляются животные'),T('Кислорода теперь хватает и крупным животным. Кто они, выведено из условий планеты.')],
  frozen:()=>[T('Планета замерзает'),T('Атмосферы стало мало, и она больше не удерживает тепло. Вода остаётся только льдом.')],
  airless:()=>[T('Атмосферы почти не осталось'),T('Звезда сдула атмосферу. Открытая вода при таком давлении не держится.')],
  thaw:()=>[T('Лёд начинает таять'),T('Звезда разгорелась, и в самых низких местах может появиться вода. Это самый край возможного, и модель тут может ошибаться.')],
  climate:()=>[T('Климат сменился'),T('Модель находит здесь переход к другому климату.')],
  giant:()=>[T('Звезда сходит с ровного пути'),T('Водород в её ядре кончился. Дальше она раздувается и краснеет: это красный гигант.')],
  swallowed:()=>[T('Звезда поглощает планету'),T('Красный гигант дорастает до её орбиты, и планета испаряется внутри звезды.')],
  tip:()=>[T('Самый большой размер звезды'),T('До планеты звезда не дотягивается, но выжигает её дочиста. Потом она сбросит оболочку и станет белым карликом.')],
  beyond:e=>[T('Дальше модель не считает'),T('Звезда проживёт ещё очень долго: всего ей отпущено {span}. Расчёт останавливается на 20 млрд лет.',{span:span(e.lifetimeGyr)})]
};
function state(f,d){
  if(f.climate==='birth')return [T('Планета рождается'),T('Сталкиваются зародыши планет, и каждый удар плавит камень.')];
  if(f.climate==='magma')return EVENTS.magma({long:false});
  if(f.climate==='steam')return [T('Горячий пар'),T('Кора уже застыла, но вся вода ещё в атмосфере. Планету закрывают облака.')];
  if(f.climate==='snowball')return [T('«Земля-снежок»'),T('Лёд от полюсов до экватора.')];
  if(f.climate==='giant-star')return [f.swallow?T('Внутри звезды'):T('Под красным гигантом'),f.surfaceC>1200?T('Камень снова плавится.'):T('Звезда раздувается и печёт всё сильнее. Жизни на поверхности больше нет.')];
  if(f.climate==='runaway'&&f.steam>.25)return [T('Океан выкипел'),T('Вся вода висит паром над раскалённой поверхностью и медленно уходит в космос.')];
  if(f.climate==='runaway')return [T('Раскалённая печь'),T('Океана нет, облака закрывают всё небо, под ними жар и огромное давление.')];
  if(f.climate==='airless')return [T('Почти без атмосферы'),f.ice>.003?T('Сухой холодный камень и лёд у полюсов.'):T('Голый камень, по которому бьют метеориты.')];
  if(f.climate==='frozen')return [T('Замёрзшая планета'),f.ice>.003?T('Вода есть только в виде льда.'):T('Холодно и сухо. Воды на поверхности почти нет.')];
  if(f.climate!=='temperate')return [T('Климат другого рода'),''];
  const a=f.ocean>.85?T('Планета-океан'):f.ocean>.35?T('Моря и суша'):f.ocean>.03?T('Суша с небольшими морями'):T('Почти сухая планета');
  const earth=d.record&&f.t<=d.nowGyr+.004,edge=!earth&&blur(d);
  if(edge&&f.t>=edge[0])return [T('На пороге: океан может выкипеть'),T('По расчёту вода ещё жидкая, но порог близко: из-за ошибок измерений и спора моделей он может лежать между {a} и {b}.',{a:span(edge[0]),b:span(edge[1])})];
  const b=earth?(f.t<d.record.life?T('Суша голая. Бесспорных следов жизни из этого времени нет.'):f.t<d.nowGyr-.47?T('Жизнь есть только в воде и на камнях. Суша без растений.'):T('Живая планета: леса, травы, животные.'))
    :f.surfaceC>45?T('Уже очень жарко, но вода ещё жидкая.'):f.stage==='animals'?T('Условия подходят растениям, а атмосфера уже годится и животным.'):f.stage==='plants'?T('Условия подходят растениям. Кислорода для животных мало.'):f.stage==='microbial'?T('Условия подходят микробам в воде.'):T('Вода уже есть. Для жизни, похоже, ещё слишком рано.');
  return [a,b+(f.locked&&f.ocean<.9?' '+T('Одна сторона всегда смотрит на звезду, на другой вечная ночь.'):'')];
}
// A word for the track itself, where the colour changes.
const BRIEF={runaway:()=>T('океан выкипает'),frozen:()=>T('вода замерзает'),airless:()=>T('атмосфера улетучилась'),thaw:()=>T('лёд тает')};
// Continents move only in the scene of the page (examples/world/age.js); what is known of them at this age.
const land=(d,t)=>!d.moves?(d.measured&&t>=d.bornGyr&&Math.abs(t-d.nowGyr)>=.004?T('Рельеф измерен и на всей ленте сегодняшний: где материки были раньше и где будут потом, точно не знает никто.'):''):t<d.bornGyr||t>d.mainSequenceGyr||Math.abs(t-d.nowGyr)<.004?'':t>d.nowGyr||t<d.drift.known?T('Положение материков предположительное: надёжных данных о нём нет.'):t<d.drift.dated?T('Положение материков восстановлено по горным породам, рельеф нарисован.'):T('Положение и рельеф материков восстановлены по горным породам.');
const FROM={model:()=>T('расчёт модели'),rocks:()=>T('следы в породах и на поверхности'),papers:()=>T('научные работы, модель это время не считает')};

// ---- the frame at an age ------------------------------------------------------------------------------
// Mean temperature of the Earth's ground by stages of the last 480 million years: million years ago, °C, medians of PhanDA (Judd et al. 2024,
// Science 385, eadk3705; data CC BY 4.0). The model knows only the star and the gases and leaves the age of dinosaurs ten degrees too cold.
const HEAT=[4.465,16.3,6.29,16.9,9.44,20.6,12.725,23.6,14.905,23.8,18.22,24.1,21.745,22.1,25.165,23.4,30.595,23.4,35.805,26.1,39.37,28,44.55,27,52.035,32.3,55.85,33.6,57.62,25.6,62.62,28.8,69.085,24.5,77.91,28.1,84.675,31.4,87.545,32.3,91.645,35.6,97.2,34.1,106.85,26,117.3,32,123.95,30.5,129.55,27.3,135.15,28.2,140.4,27,146.17,27.3,152.01,24.5,158.16,23.9,163.41,20.1,166.73,17.8,169.53,21.4,172.8,23.2,179.45,26.4,188.55,24.1,197.13,25.1,203.55,22.3,216.52,25,232.15,23.4,239.23,19.2,245.67,25.8,250.89,28.5,253.07,18,256.89,22.2,264.38,18.7,271.79,13.5,278.83,18.7,286.9,20.8,292.01,20.8,296.2,20.2,301.29,16.5,305.35,14.5,311.08,18.1,319.27,14.1,326.87,12,338.54,12.8,353.01,21.8,365.2,23.8,375,27.9,382.1,25.7,389.8,22.5,402.4,25.3,414.75,28.8,420.87,33.2,423.87,34,425.88,25.6,428.68,21,431.77,19.9,435.76,24.4,440.83,19.5,444.14,20.8,448.98,27.8,455.46,27.3,463.8,31,470.34,30.9,474.17,31.5,481.96,32.1];
function heat(ma){   // from today's own number over the first stage of the table, back to the model's over 20 million years before the last
  const n=HEAT.length;if(ma<=0||ma>=HEAT[n-2]+20)return null;if(ma<HEAT[0])return [HEAT[1],ma/HEAT[0]];if(ma>HEAT[n-2])return [HEAT[n-1],1-(ma-HEAT[n-2])/20];
  let i=0;while(HEAT[i+2]<ma)i+=2;return [lerp(HEAT[i+1],HEAT[i+3],(ma-HEAT[i])/(HEAT[i+2]-HEAT[i])),1];
}
const LIN=['ocean','ice','trees','over','grow','disc','melt','steam','swallow'],LOG=['lum','flux','starRad'],VEC=['light','soil','rock','sand','air'];
function at(d,t){
  const F=d.frames;let i=0,hi=F.length-1;while(hi-i>1){const m=i+hi>>1;if(F[m].t<=t)i=m;else hi=m;}
  const a=F[i],b=F[hi],k=clamp((t-a.t)/Math.max(b.t-a.t,1e-9),0,1),near=k<.5?a:b,s={...near,t,i,j:hi,k};
  for(const n of LIN)s[n]=lerp(a[n],b[n],k);
  for(const n of LOG)s[n]=Math.exp(lerp(Math.log(a[n]),Math.log(b[n]),k));
  for(const n of VEC)s[n]=a[n].map((x,q)=>lerp(x,b[n][q],k));
  s.starK=lerp(a.starK,b.starK,k);
  // A number is shown only between two that were computed.
  const both=(n,log)=>a[n]==null||b[n]==null?(k===0?a[n]:k===1?b[n]:near[n]==null?null:near[n]):log?Math.exp(lerp(Math.log(Math.max(a[n],1e-12)),Math.log(Math.max(b[n],1e-12)),k)):lerp(a[n],b[n],k);
  s.surfaceC=both('surfaceC');s.pressurePa=both('pressurePa',1);s.co2=both('co2',1);s.o2=both('o2',1);s.ch4=both('ch4',1);s.warm=a.warm&&b.warm?a.warm.map((v,q)=>lerp(v,b.warm[q],k)):near.warm||null;
  const hot=d.record&&s.surfaceC!=null&&heat((d.nowGyr-t)*1000);
  if(hot){const by=(hot[0]-s.surfaceC)*hot[1];s.surfaceC+=by;if(s.warm)s.warm=s.warm.map(v=>v+by);}
  const wet=f=>f.sea!=='none'&&f.ocean>0?1:0;s.wet=lerp(wet(a),wet(b),k);
  const la=wet(a)?a.level:null,lb=wet(b)?b.level:null;s.level=la==null?lb??0:lb==null?la:lerp(la,lb,k);
  s.level-=d.shift;s.firn=lerp(a.sea==='ice'?1:0,b.sea==='ice'?1:0,k);
  const leaf=n=>{const p=a[n],q=b[n];return p&&q?p.map((x,v)=>lerp(x,q[v],k)):p||q||[.04,.08,.02];};s.leafC=leaf('leaf');s.herbC=leaf('herb');
  return s;
}
// The same moment as plain numbers, under the names of a world on the home page (examples/site/explore.js).
// null: not computed at that age. Gravity, size, orbit and day are today's: the model keeps them.
function facts(d,t){
  const s=at(d,clamp(t,0,d.endGyr)),near=Math.abs(t-d.nowGyr)<1e-6,gas=[['CO₂',s.co2],['O₂',s.o2],['CH₄',s.ch4]].filter(g=>g[1]!=null),known=s.co2!=null;
  return {t:s.t,x:toX(d,s.t),when:when(s.t,d.nowGyr),now:near,from:s.from,climate:s.climate,stage:s.stage,title:state(s,d)[0],text:state(s,d)[1],
    meanC:s.surfaceC,minC:s.warm&&s.warm[0],maxC:s.warm&&s.warm[1],pressurePa:s.pressurePa,gases:known?[['N₂',Math.max(0,1-gas.reduce((a,g)=>a+g[1],0))],...gas.filter(g=>g[1]>1e-4)]:null,
    starK:s.starK,starL:s.lum,starRad:s.starRad,flux:s.flux,ocean:s.ocean*s.wet,ice:s.ice,plants:s.trees>.002,color:tint(s),steam:s.steam,grow:s.grow,
    gravity:d.gravityG,radiusKm:d.radiusKm,au:d.semiMajorAU,periodDays:d.periodDays,dayHours:d.dayHours,locked:s.locked,land:land(d,s.t)};
}
// The colour of the track: what the eye would see from far away.
function hue(s){
  const mix=(a,b,k)=>a.map((x,i)=>lerp(x,b[i],k));
  let c=mix(s.soil.map(v=>v*1.5),s.leafC.map((v,i)=>v*1.4+[.01,.05,.01][i]),clamp(s.trees*4,0,.8));
  c=mix(c,[.03,.13,.30],clamp(s.ocean*1.15,0,1)*s.wet);c=mix(c,[.80,.88,.95],clamp(s.ice*1.1,0,1));
  c=mix(c,[.82,.68,.42],s.over*.9);c=mix(c,[.82,.84,.86],s.steam*.75);c=mix(c,[.95,.26,.04],s.melt*.95);
  c=mix(c,[.75,.10,.03],smooth(.02,.35,s.starRad)*.8);
  return c;
}
const ink=c=>'rgb('+c.map(v=>Math.round(255*Math.pow(clamp(v,0,1),1/2.2))).join(',')+')',tint=s=>ink(hue(s));
// The same for the track: no change of climate is a line there, each takes a stretch of time.
function shade(d,t){
  const x=toX(d,t),c=[0,0,0];let w=0;for(let i=-4;i<=4;i++){const y=x+i*.003;if(y<0||y>1)continue;const k=1-Math.abs(i)/5;hue(at(d,i?toT(d,y):t)).forEach((v,j)=>{c[j]+=v*k;});w+=k;}
  return ink(c.map(v=>v/w));
}
// How well the time is known at which the ocean boils off: [from, to] in billions of years, null where it never does.
// The light that starts it: from 1.015 of the Earth's (Kopparapu et al. 2013) to 1.21 (Wolf & Toon 2015) for a planet like ours, where the model has 1.11.
// The light the planet gets: one-sigma errors of the catalogue (src/ExoplanetCatalog.h), a star's luminosity by its radius and temperature.
const LIGHT={'kepler-452b':[.176,.28],'toi-700d':[.13,.115]};
function blur(d){
  if(d.blur!==undefined)return d.blur;const e=d.events.find(v=>v.id==='runaway');if(!e||e.t<d.nowGyr)return d.blur=null;
  const [up,down]=LIGHT[d.id]||[0,0],F=d.frames.filter(f=>f.t>.2),f0=at(d,e.t).flux,lo=f0/(1+Math.hypot(up,.083)),hi=f0*(1+Math.hypot(down/(1-down),.094));
  const when_=q=>{for(let i=1;i<F.length;i++)if(F[i].flux>=q){const a=F[i-1],b=F[i];return a.flux>=q?a.t:lerp(a.t,b.t,(q-a.flux)/(b.flux-a.flux));}return d.endGyr;};
  return d.blur=[Math.min(when_(lo),e.t),Math.max(when_(hi),e.t)];
}
const curve=(rows,t,n)=>{if(!rows||!rows.length)return null;let i=0;while(i<rows.length-1&&rows[i+1][0]<=t)i++;const a=rows[i],b=rows[Math.min(i+1,rows.length-1)];if(t<a[0])return a[n]*clamp(t/a[0],0,1);return b[0]>a[0]?lerp(a[n],b[n],clamp((t-a[0])/(b[0]-a[0]),0,1)):a[n];};
const toX=(d,t)=>{const s=d.scale;for(let i=1;i<s.length;i++)if(t<=s[i][0]||i===s.length-1)return clamp(lerp(s[i-1][1],s[i][1],(t-s[i-1][0])/(s[i][0]-s[i-1][0])),0,1);};
const toT=(d,x)=>{const s=d.scale;for(let i=1;i<s.length;i++)if(x<=s[i][1]||i===s.length-1)return clamp(lerp(s[i-1][0],s[i][0],(x-s[i-1][1])/(s[i][1]-s[i-1][1])),0,d.endGyr);};

// ---- the picture --------------------------------------------------------------------------------------
const VERT='#version 300 es\nvoid main(){vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);gl_Position=vec4(p*2.-1.,0,1);}';
const BLEND=`#version 300 es
precision highp float;precision highp sampler2DArray;uniform sampler2DArray uM;uniform int uI,uJ;uniform float uK,uA;
layout(location=0) out vec4 a;layout(location=1) out vec4 b;
void main(){ivec2 p=ivec2(gl_FragCoord.xy);ivec2 q=p+ivec2(512,0);
 a=vec4(mix(texelFetch(uM,ivec3(p,uI),0),texelFetch(uM,ivec3(p,uJ),0),uK).rgb,uA);b=vec4(mix(texelFetch(uM,ivec3(q,uI),0),texelFetch(uM,ivec3(q,uJ),0),uK).rgb,uA);}`;
const FRAG=`#version 300 es
precision highp float;precision highp sampler3D;
uniform vec2 uCtr;uniform float uFocal,uD,uTime,uKm;
uniform vec3 uStarC,uRt,uUp,uFw,uSun,uLight,uSoil,uRock,uSand,uLeaf,uHerb,uBr,uMt;
uniform float uBm,uHr,uHm,uGrow,uDisc,uMelt,uSteam,uSwallow,uWet,uFirn,uLevel,uOver,uSeen,uStar,uGain,uHot,uAir;
uniform sampler2D uH,uA,uB,uG,uC;uniform sampler3D uN;out vec4 o;
const float PI=3.14159265;
float ns(vec3 p){vec3 i=floor(p),f=p-i;f=f*f*(3.-2.*f);return textureLod(uN,(i+f+.5)/64.,0.).r;}
float fbm(vec3 p,int n){float s=0.,a=.5,w=0.;for(int i=0;i<n;i++){s+=a*ns(p);w+=a;a*=.52;p=p*2.03+vec3(17.1,3.7,9.2);}return s/w;}
float ridge(vec3 p,int n){float s=0.,a=.5,w=0.;for(int i=0;i<n;i++){s+=a*(1.-abs(2.*ns(p)-1.));w+=a;a*=.5;p=p*2.07+vec3(5.3,11.7,2.9);}return s/w;}
vec2 uv(vec3 n){return vec2(atan(-n.z,n.x)/(2.*PI)+.5,acos(clamp(n.y,-1.,1.))/PI);}
vec3 turn(vec3 v,float a){float c=cos(a),s=sin(a);return vec3(c*v.x+s*v.z,v.y,-s*v.x+c*v.z);}
// Air between a point and the star, in scale heights (Chapman's function, Schueler's fit).
float chap(float x,float mu){float c=sqrt(1.5708*x);if(mu>=0.)return c/((c-1.)*mu+1.);float s=sqrt(max(0.,1.-mu*mu));return min(2.*c*exp(min(x-x*s,30.))-c/(1.-(c-1.)*mu),1e6);}
vec3 dim(float r,float mu){float hr=max(uHr,1e-5),hm=max(uHm,1e-5),e=max(r-uGrow,0.);
 return exp(-(uBr*uHr*exp(-e/hr)*chap(r/hr,mu)+vec3(uBm*uHm*exp(-e/hm)*chap(r/hm,mu))));}
vec3 lava(float h){return vec3(1.,.03+.32*h*h,.07*h*h*h)*(.03+1.5*h*h);}

float clouds(vec3 n,out float thin){
 vec3 m=turn(n,uTime*.012);vec2 u=uv(m)+(vec2(ns(n*11.),ns(n*11.+7.))-.5)*.012;vec2 c=textureLod(uB,u,0.).rg;
 vec3 w=m*7.+2.2*vec3(fbm(m*4.+uTime*.01,3),fbm(m*4.+9.,3),fbm(m*4.-uTime*.008,3));float f=fbm(w*2.2,5);
 thin=smoothstep(.45,1.,f)*c.g*.5;float k=smoothstep(.30,.95,c.r*.92+(f-.5)*1.9*smoothstep(.02,.35,c.r));
 float s=uSteam*smoothstep(.02,.74,f*.45+.75*fbm(w*.75,4)+uSteam*.12);return max(k*(1.-uMelt),s);}

vec3 ground(vec3 n,vec3 rd,float foot,out vec3 glow){
 vec2 u=uv(n),du=vec2(1./2048.,1./1024.);glow=vec3(0);
 float fine=fbm(n*70.,3)-.5,rough=fbm(n*9.+3.,4)-.5;
 float hc=textureLod(uH,u,0.).r,h=hc-uLevel+(1.-uWet)*9000.+fine*420.;
 float ca=max(.12,sqrt(max(0.,1.-n.y*n.y))),R=uKm*1000.;
 float hx=(textureLod(uH,u+vec2(du.x,0),0.).r-textureLod(uH,u-vec2(du.x,0),0.).r)/(4.*PI*du.x*ca*R);
 float hy=(textureLod(uH,u-vec2(0,du.y),0.).r-textureLod(uH,u+vec2(0,du.y),0.).r)/(2.*PI*du.y*R);
 vec3 e=normalize(vec3(n.z,0.,-n.x)+1e-6),no=cross(n,e);
 vec3 N=normalize(n-10.*(e*hx+no*hy)+.10*(vec3(ns(n*150.),ns(n*150.+5.),ns(n*150.+11.))-.5));
 vec2 v=u+vec2(fine,rough)*.008;vec3 A=textureLod(uA,v,0.).rgb;float sand=textureLod(uB,v,0.).b,tone=textureLod(uG,v,0.).b;
 float slope=clamp(length(vec2(hx,hy))*22.,0.,1.);
 vec3 alb=mix(uSoil,uSand,sand*.85);alb=mix(alb,uRock,clamp(slope*.8+smoothstep(2200.,5200.,hc)*.35,0.,.85));alb*=.62+.76*tone+.35*rough;
 vec3 real=textureLod(uC,u,0.).rgb;alb=mix(alb,real*real,uSeen);
 alb=mix(alb,uHerb*(1.2+.9*rough),clamp(A.g*1.05,0.,.88));alb=mix(alb,uLeaf*(1.05+1.2*fine),smoothstep(.12,.62,A.r+.35*rough));
 float ice=smoothstep(.32,.62,A.b+.45*rough*smoothstep(.02,.4,A.b)+.25*fine);
 float sea=uWet>.01?smoothstep(20.,-40.,h):0.;
 float crack=smoothstep(.93,.985,ridge(n*13.,3));vec3 white=mix(vec3(.80,.86,.92),vec3(.42,.60,.74),max(crack*.7,.35*sea*smoothstep(.45,.75,fbm(n*21.,3))));
 float froz=max(ice,sea*uFirn*(.75+.25*step(.2,A.b)));
 vec3 deep=mix(vec3(.004,.020,.048),vec3(.016,.095,.115),exp(min(h,0.)/300.));
 vec3 S=mix(alb,deep,sea);S=mix(S,white,froz);N=normalize(mix(N,n,sea*.93));
 float mu=dot(n,uSun),wrap=uStar*.9,li=max(0.,(dot(N,uSun)+wrap)/(1.+wrap))*smoothstep(-.06-wrap,.10,mu);
 float g;vec3 sh=normalize(n+uSun*.012);float under=clouds(sh,g);
 vec3 sun=uLight*dim(uGrow,max(mu,-.02)+wrap*.5)*li*(1.-.62*under);
 vec3 sky=uLight*(uBr*uHr/(uBr*uHr+.25)*.22+.012)*smoothstep(-.18,.35,mu+wrap);
 vec3 c=S*(sun+sky);
 vec3 hv=normalize(uSun-rd);float sp=pow(max(dot(N,hv),0.),220.)*.42+pow(max(dot(N,hv),0.),50.)*.03;
 float fr=.02+.98*pow(clamp(1.-dot(n,-rd),0.,1.),5.);c+=sea*(1.-froz)*(sun*sp*(.35+fr)+sky*fr*1.6);
 if(uMelt>.002){ // plates of crust on the melt: the hotter, the fewer
  vec3 q=n*3.1+vec3(0.,uTime*.012,0.)+.9*vec3(fbm(n*4.+uTime*.02,3),fbm(n*4.+8.,3),fbm(n*4.+15.-uTime*.015,3));
  float r=ridge(q*1.7,5),w=mix(.90,.40,uMelt),web=smoothstep(w-.06,w+.30,r+.10*fine);
  float pool=fbm(q*1.3+4.,5),flow=fbm(q*5.+3.*pool,4);float hot=mix(web,clamp(.10+1.15*smoothstep(.22,.80,pool+.55*(flow-.5))*.8+.35*web,0.,1.),smoothstep(.45,1.,uMelt));
  vec3 crust=vec3(.035,.028,.026)*(sun+sky)*(.7+rough);c=mix(c,crust,smoothstep(0.,.10,uMelt));glow=lava(hot)*smoothstep(0.,.06,uMelt)*(.55+.45*max(dot(n,-rd),0.));c*=1.-.85*smoothstep(.3,1.,uMelt);}
 return c;}

void main(){
 vec2 p=(gl_FragCoord.xy-uCtr)/uFocal;vec3 rd=normalize(uRt*p.x+uUp*p.y+uFw),eye=-uFw*uD;
 // stars and the star itself
 vec3 c=vec3(0);{vec3 q=rd*130.;vec3 i=floor(q);float r=fract(sin(dot(i,vec3(12.99,78.23,37.72)))*43758.54);if(r>.985&&length(p)<.36){vec3 ct=i+.5+.3*(vec3(fract(r*713.),fract(r*171.),fract(r*937.))-.5);float d=length(q-ct);c+=vec3(.9,.95,1.)*smoothstep(.16,.0,d)*(r-.985)*46.*smoothstep(.36,.27,length(p));}}
 float ca=dot(rd,uSun),an=acos(clamp(ca,-1.,1.)),ar=asin(min(uStar,.9995));
 {float px=1.4/uFocal,in_=smoothstep(ar+px,ar-px,an);float l=sqrt(max(0.,1.-pow(min(an/ar,1.),2.)));
  float gr=ar>.05?fbm(rd*22.+uTime*.02,5):.5;vec3 sc=uStarC;
  c=mix(c,sc*(.34+.62*l)*(.50+1.*gr),in_);c+=sc*(1.-in_)*(.34*exp(-(an-ar)*mix(26.,7.,smoothstep(.05,.6,ar)))+.10*exp(-(an-ar)*3.));}
 // the planet
 float b=dot(eye,rd),m2=uD*uD-b*b,md=sqrt(max(m2,0.)),g=uGrow,px=uD/uFocal,cov=clamp((g-md)/px+.5,0.,1.);
 float hit=1e9;
 if(cov>0.){float t=-b-sqrt(max(g*g-m2,0.));hit=t;vec3 n=normalize(eye+rd*t),gl;vec3 s=ground(n,rd,px,gl);
  float thin,k=clouds(n,thin),mu=dot(n,uSun),wrap=uStar*.9;
  float bump=fbm(turn(n,uTime*.012)*15.+uSun*.35,4)-fbm(turn(n,uTime*.012)*15.,4);
  vec3 lit=uLight*(dim(g,max(mu,-.05)+wrap*.5)*max(0.,(mu+wrap)/(1.+wrap))*(1.-2.6*bump)+.03*smoothstep(-.2,.3,mu+wrap));
  s=mix(s,lit*.70,clamp(thin,0.,.5));s=mix(s,lit*(.40+.44*k)*mix(vec3(1),vec3(.93,.95,1.),uSteam),clamp(k*1.6,0.,.96));gl*=1.-k*.80;
  gl+=vec3(1.,.25,.05)*k*uMelt*.16*fbm(n*6.,3);
  if(uOver>.001){float lat=n.y;vec3 q=turn(n,uTime*.03*(1.+.5*(1.-lat*lat)));float a=atan(-q.z,q.x),y=.5+.5*cos(a+abs(lat)*4.2);
   float f=fbm(vec3(q.x,q.y*4.6,q.z)*2.6+1.7*fbm(q*3.1,4),5);float band=smoothstep(.28,.72,f*.8+.2*y);
   vec3 deck=mix(vec3(.50,.35,.17),vec3(.92,.82,.60),band);s=mix(s,deck*uLight*(max(0.,(mu+wrap*.8+.04)/(1.04+wrap*.8))*smoothstep(-.06,.12,mu+wrap)+.01),uOver);gl*=1.-uOver;}
  // a body still growing: impacts flash on it
  if(uGrow<.995||uMelt>.6)for(int i=0;i<5;i++){float cy=floor(uTime*.45+float(i)*.37),ph=fract(uTime*.45+float(i)*.37);vec3 d=normalize(vec3(fract(sin(cy*12.9+float(i)*4.1)*4375.5),fract(sin(cy*7.7+float(i)*9.2)*2375.1),fract(sin(cy*3.3+float(i)*6.7)*1375.7))-.5);
   float w=.03+.10*ph;gl+=vec3(1.,.62,.28)*exp(-pow(length(n-d)/w,2.))*(1.-ph)*(1.-ph)*4.*max(uDisc,.25);}
  c=mix(c,s*uGain+gl,cov);}
 // the air, seen as light scattered on the way
 // The last f may come out as 1.0000001 on a GPU: without max() its pow() is NaN and the whole disc is black.
 float top=g+7.5*max(uHr,uHm);
 if(uAir>0.&&md<top){float half_=sqrt(max(top*top-m2,0.)),t0=-b-half_,t1=cov>.5?hit:-b+half_;vec3 od=vec3(0),L=vec3(0);float cs=dot(rd,uSun);
  float pr=.0597*(1.+cs*cs),pm=.0597*.42*(1.+cs*cs)/pow(1.5776-1.52*cs,1.5)*1.15+.045;const int S=12;float last=t0;
  for(int i=0;i<S;i++){float f=(float(i)+1.)/float(S);float t=cov>.5?t1-(t1-t0)*pow(max(0.,1.-f),2.2):-b+half_*sign(2.*f-1.)*pow(abs(2.*f-1.),1.6);float dt=t-last;vec3 x=eye+rd*(last+dt*.5);last=t;
   float r=length(x),e=max(r-g,0.);vec3 dr=uBr*exp(-e/max(uHr,1e-5));float dm=uBm*exp(-e/max(uHm,1e-5));vec3 st=(dr+dm)*dt;
   float mu=dot(x/r,uSun);vec3 a=dim(max(r,g),mu+uStar*.45);vec3 so=(dr*pr+uMt*dm*pm)*a+(dr+uMt*dm)*.014*smoothstep(-.25,.45,mu+uStar)*exp(-uBr*uHr*.5);
   L+=so*exp(-od-st*.5)*dt;od+=st;}
  c=c*exp(-od*mix(1.,.55,cov))+L*uLight*3.1*uGain*mix(1.,.62,cov);}
 // dust of the disc the planet grows in
 if(uDisc>.003){vec3 N=normalize(uUp-uFw*.30+uRt*.10),A=normalize(cross(N,uFw)),B=cross(N,A);float dn=dot(rd,N),tc=-dot(eye,N)/(abs(dn)<1e-4?1e-4:dn);float a=0.;vec3 l=vec3(0);
  for(int i=0;i<12;i++){float s=(float(i)+.5)/12.*2.-1.;float t=tc+s*.42/max(abs(dn),.03);if(t<.5||t>40.||t>hit)continue;vec3 x=eye+rd*t;float y=dot(x,N),r=length(x-N*y);
   vec2 q=vec2(dot(x,A),dot(x,B));float d=fbm(vec3(q.x*.55-uTime*.05,q.y*2.3,y*3.),4)*.7+ns(vec3(q.x*2.1-uTime*.12,q.y*9.,y*9.))*.3;d=smoothstep(.42,.78,d)*exp(-y*y*16.)*smoothstep(g*1.05,g*1.05+1.1,r)*smoothstep(11.,2.,r)*smoothstep(1.2,4.2,t);
   float k=1.-exp(-d*.85*uDisc);vec3 col=mix(vec3(.62,.40,.24),vec3(1.,.80,.58),smoothstep(6.,-7.,dot(q,vec2(dot(A,uSun),dot(B,uSun)))*-1.));l+=(1.-a)*k*col*(.10+.42*exp(-r*.45));a+=(1.-a)*k;}
  c=c*(1.-a)+l;}
 if(uSwallow>.001){float f=fbm(vec3(p*5.,uTime*.10)+2.*fbm(vec3(p*3.,-uTime*.06),4),5);vec3 fire=vec3(1.9,.62,.16)*(.35+1.3*f*f)+vec3(.9,.7,.4)*smoothstep(.55,.85,f);c=mix(c,fire,uSwallow*(1.-.5*cov*(.6+.4*f)));}
 c*=.95;c=(c*(2.51*c+.03))/(c*(2.43*c+.59)+.14);o=vec4(pow(clamp(c,0.,1.),vec3(1./2.2)),1.);}`;

function painter(canvas){
  const gl=canvas.getContext('webgl2',{alpha:false,antialias:false,powerPreference:'high-performance'});if(!gl)return null;
  const float16=gl.getExtension('EXT_color_buffer_float')||gl.getExtension('EXT_color_buffer_half_float');
  const build=(v,f)=>{const p=gl.createProgram();for(const [k,s] of [[gl.VERTEX_SHADER,v],[gl.FRAGMENT_SHADER,f]]){const h=gl.createShader(k);gl.shaderSource(h,s);gl.compileShader(h);if(!gl.getShaderParameter(h,gl.COMPILE_STATUS))throw new Error('time.js: '+gl.getShaderInfoLog(h));gl.attachShader(p,h);}
    gl.linkProgram(p);if(!gl.getProgramParameter(p,gl.LINK_STATUS))throw new Error('time.js: '+gl.getProgramInfoLog(p));
    const u={};for(let i=gl.getProgramParameter(p,gl.ACTIVE_UNIFORMS);i--;){const n=gl.getActiveUniform(p,i).name;u[n]=gl.getUniformLocation(p,n);}return {p,u};};
  const pass=build(VERT,BLEND),main=build(VERT,FRAG);gl.bindVertexArray(gl.createVertexArray());
  const make=(target,w,h,inner,fmt,type,data,o={})=>{const t=gl.createTexture();gl.bindTexture(target,t);const f=o.near?gl.NEAREST:gl.LINEAR;gl.texParameteri(target,gl.TEXTURE_MIN_FILTER,f);gl.texParameteri(target,gl.TEXTURE_MAG_FILTER,f);
    gl.texParameteri(target,gl.TEXTURE_WRAP_S,gl.REPEAT);gl.texParameteri(target,gl.TEXTURE_WRAP_T,o.repeat?gl.REPEAT:gl.CLAMP_TO_EDGE);if(target===gl.TEXTURE_3D)gl.texParameteri(target,gl.TEXTURE_WRAP_R,gl.REPEAT);
    gl.pixelStorei(gl.UNPACK_ALIGNMENT,1);
    if(target===gl.TEXTURE_2D){if(data&&data.width)gl.texImage2D(target,0,inner,fmt,type,data);else gl.texImage2D(target,0,inner,w,h,0,fmt,type,data||null);}else gl.texImage3D(target,0,inner,w,h,o.depth,0,fmt,type,data||null);return t;};
  let seed=9241;const grain=new Uint8Array(64*64*64);for(let i=0;i<grain.length;i++){seed=Math.imul(seed^seed>>>15,2246822519)+0x9e3779b9|0;grain[i]=(seed>>>13)&255;}
  const noise=make(gl.TEXTURE_3D,64,64,gl.R8,gl.RED,gl.UNSIGNED_BYTE,grain,{depth:64,repeat:1});
  const side=[0,1].map(()=>float16?make(gl.TEXTURE_2D,512,256,gl.RGBA16F,gl.RGBA,gl.HALF_FLOAT,null):make(gl.TEXTURE_2D,512,256,gl.RGBA8,gl.RGBA,gl.UNSIGNED_BYTE,null)),fbo=gl.createFramebuffer();
  gl.bindFramebuffer(gl.FRAMEBUFFER,fbo);side.forEach((t,i)=>gl.framebufferTexture2D(gl.FRAMEBUFFER,gl.COLOR_ATTACHMENT0+i,gl.TEXTURE_2D,t,0));gl.drawBuffers([gl.COLOR_ATTACHMENT0,gl.COLOR_ATTACHMENT1]);gl.bindFramebuffer(gl.FRAMEBUFFER,null);
  let own=null;
  return {gl,float16,
    free(){if(own){for(const t of Object.values(own))if(t)gl.deleteTexture(t);own=null;}},
    load(d,sheet,z,ground,colour){
      this.free();const w=d.cell[0]*2,h=d.cell[1],big=gl.getParameter(gl.MAX_TEXTURE_SIZE);own={};
      own.maps=make(gl.TEXTURE_2D_ARRAY,w,h,gl.RGBA8,gl.RGBA,gl.UNSIGNED_BYTE,null,{depth:d.maps,near:1});
      const cv=document.createElement('canvas');cv.width=w;cv.height=h;const g=cv.getContext('2d',{willReadFrequently:true});
      for(let i=0;i<d.maps;i++){g.drawImage(sheet,0,i*h,w,h,0,0,w,h);gl.bindTexture(gl.TEXTURE_2D_ARRAY,own.maps);gl.texSubImage3D(gl.TEXTURE_2D_ARRAY,0,0,0,i,w,h,1,gl.RGBA,gl.UNSIGNED_BYTE,g.getImageData(0,0,w,h).data);}
      const half=new Uint16Array(z.v.length),f=new Float32Array(1),n=new Int32Array(f.buffer);
      for(let i=0;i<half.length;i++){f[0]=z.v[i];const x=n[0],e=(x>>23&255)-112;half[i]=e<=0?0:x>>16&0x8000|e<<10|x>>13&1023;}
      own.height=make(gl.TEXTURE_2D,z.w,z.h,gl.R16F,gl.RED,gl.HALF_FLOAT,half);own.ground=make(gl.TEXTURE_2D,0,0,gl.RGBA8,gl.RGBA,gl.UNSIGNED_BYTE,ground);
      if(colour){let c=colour;const s=Math.min(1,2048/c.width,big/c.width);if(s<1){const k=document.createElement('canvas');k.width=c.width*s;k.height=c.height*s;k.getContext('2d').drawImage(c,0,0,k.width,k.height);c=k;}own.colour=make(gl.TEXTURE_2D,0,0,gl.RGBA8,gl.RGBA,gl.UNSIGNED_BYTE,c);}
    },
    maps(s,a){ // the shown maps drift towards the wanted ones by the share `a`
      gl.bindFramebuffer(gl.FRAMEBUFFER,fbo);gl.viewport(0,0,512,256);gl.useProgram(pass.p);gl.activeTexture(gl.TEXTURE0);gl.bindTexture(gl.TEXTURE_2D_ARRAY,own.maps);
      gl.uniform1i(pass.u.uM,0);gl.uniform1i(pass.u.uI,s.mi);gl.uniform1i(pass.u.uJ,s.mj);gl.uniform1f(pass.u.uK,s.k);gl.uniform1f(pass.u.uA,float16?a:1);
      gl.enable(gl.BLEND);gl.blendFunc(gl.SRC_ALPHA,gl.ONE_MINUS_SRC_ALPHA);gl.drawArrays(gl.TRIANGLES,0,3);gl.disable(gl.BLEND);gl.bindFramebuffer(gl.FRAMEBUFFER,null);
    },
    draw(u){
      gl.viewport(0,0,canvas.width,canvas.height);gl.useProgram(main.p);
      [[gl.TEXTURE_2D,own.height,'uH'],[gl.TEXTURE_2D,side[0],'uA'],[gl.TEXTURE_2D,side[1],'uB'],[gl.TEXTURE_2D,own.ground,'uG'],[gl.TEXTURE_2D,own.colour||own.ground,'uC'],[gl.TEXTURE_3D,noise,'uN']].forEach(([k,t,n],i)=>{gl.activeTexture(gl.TEXTURE0+i);gl.bindTexture(k,t);gl.uniform1i(main.u[n],i);});
      for(const n in u){const l=main.u[n],v=u[n];if(!l)continue;if(v.length===3)gl.uniform3fv(l,v);else if(v.length===2)gl.uniform2fv(l,v);else gl.uniform1f(l,v);}
      gl.drawArrays(gl.TRIANGLES,0,3);
    }};
}
// height.bin of genesis_globe: zlib, two planes of bytes, zigzag differences along a row.
async function heights(blob){
  const raw=new Uint8Array(await new Response(blob.stream().pipeThrough(new DecompressionStream('deflate'))).arrayBuffer()),n=raw.length/2,w=Math.round(Math.sqrt(2*n)),h=w/2,v=new Float32Array(n);
  for(let y=0,i=0;y<h;y++){let a=0;for(let x=0;x<w;x++,i++){const q=raw[i]|raw[n+i]<<8;a=a+((q>>1)^-(q&1))<<16>>16;v[i]=a>0?a*2:a*8;}}
  return {v,w,h};
}

// ---- the page's part -----------------------------------------------------------------------------------
// The layout follows the width of the section, not of the window. The page may set --gt-bg and --gt-pad (the side margins).
const CSS=`.gt{position:relative;container:gt/inline-size;background:var(--gt-bg,#04060a);color:#f3f6fb;overflow:hidden;isolation:isolate}
.gt canvas.gt-sky{position:absolute;inset:0;width:100%;height:100%;z-index:-1}
@container gt (min-width:1001px){.gt-shade{position:absolute;inset:0;z-index:-1;background:linear-gradient(90deg,#04060ae8,#04060ac0 22%,#04060a00 35%,#04060a00 68%,#04060ac0 80%,#04060ae8),linear-gradient(0deg,#04060af0 24%,#04060a00 38%)}}
.gt-in{box-sizing:border-box;max-width:calc(1480px + 7.2cqi);margin:0 auto;padding:34px var(--gt-pad,max(20px,3.6cqi));display:grid;grid-template-columns:minmax(0,3.3fr) minmax(0,5fr) minmax(0,2.7fr);grid-template-areas:"head globe life" "say globe life" "bar bar bar" "foot foot foot";gap:0 26px}
.gt h2{grid-area:head;font-size:clamp(26px,2.5cqi,40px);margin:0;color:#fff}
.gt-aside{background:none!important}.gt-aside :is(.gt-sky,.gt-shade,.gt-globe){display:none!important}.gt-globe{grid-area:globe;min-height:min(66vh,640px);cursor:grab;touch-action:pan-y;user-select:none;-webkit-user-select:none}.gt-globe:active{cursor:grabbing}
.gt-say{grid-area:say;padding-top:30px}
.gt-when{font:500 clamp(28px,2.55cqi,40px)/1.1 Geologica,system-ui,sans-serif;letter-spacing:-.02em;font-variant-numeric:tabular-nums;color:#fff;min-height:2.16em;display:flex;align-items:end}
.gt-age{font-size:15px;color:#a9b4cf;margin:8px 0 22px;font-variant-numeric:tabular-nums}
.gt-say h3{font-size:22px;font-weight:500;color:#fff;line-height:1.2}.gt-say p.gt-text{margin:8px 0 0;font-size:17px;color:#d5ddf0;max-width:44ch;min-height:7.8em}
.gt-src{font-size:14px;color:#a9b4cf;margin:0;max-width:52ch;min-height:3em}.gt-src b{font-weight:500;color:#f3f6fb}.gt-src a{color:inherit;text-underline-offset:3px}
.gt-life{grid-area:life;align-self:end;padding-bottom:18px}
.gt-figs{display:grid;grid-template-columns:1fr 1fr;gap:16px 18px;margin-bottom:28px}.gt-figs b{display:block;font:500 21px/1.2 Geologica,system-ui,sans-serif;font-variant-numeric:tabular-nums;white-space:nowrap;color:#fff}.gt-figs span{font-size:13px;color:#a9b4cf}.gt-figs b.no{color:#a9b4cf;font-weight:400;font-size:16px;line-height:1.6}
.gt-row{margin:0 0 14px;font-size:15px}.gt-row div{display:flex;justify-content:space-between;gap:10px}.gt-row em{font-style:normal;color:#a9b4cf;text-align:right;font-variant-numeric:tabular-nums}
.gt-row i{position:relative;display:block;height:4px;margin-top:6px;background:#ffffff24}.gt-row i u{position:absolute;inset:0 auto 0 0;background:#6cc493}.gt-row i u+u{opacity:.42}
.gt-bar{grid-area:bar;display:grid;grid-template-columns:auto minmax(0,1fr) auto;gap:0 18px;align-items:start;padding-top:14px}
.gt-bar button.gt-b{width:56px;height:56px;border-radius:50%;border:0;background:var(--pill,#04060a80);box-shadow:var(--pill-rim,inset 0 0 0 1.5px #ffffff80);color:#fff;cursor:pointer;display:grid;place-items:center;padding:0;transition:background-color .2s,color .2s}.gt-bar button.gt-b:hover{background:#fff;color:#04060a}.gt-b svg{width:22px;height:22px;fill:currentColor;display:block}
.gt-steps{display:flex;gap:8px}
.gt-track{position:relative;height:56px}
.gt-track canvas{position:absolute;left:0;right:0;top:19px;width:100%;height:18px;border-radius:9px;display:block}
.gt-track input{position:absolute;inset:0;width:100%;height:56px;margin:0;opacity:0;cursor:pointer;touch-action:pan-y}
.gt-knob{position:absolute;top:6px;width:6px;height:44px;margin-left:-3px;border-radius:3px;background:#fff;box-shadow:0 0 0 3px #04060a;pointer-events:none}.gt-track input:focus-visible~.gt-knob{outline:3px solid #fff;outline-offset:5px}
.gt-blur{position:absolute;top:19px;height:18px;border-radius:9px;pointer-events:none;background:repeating-linear-gradient(115deg,#fff9 0 1.5px,transparent 1.5px 7px)}.gt-word{position:absolute;top:0;transform:translateX(-2px);padding-left:6px;border-left:1.5px solid #ffffffb0;height:19px;font-size:12px;line-height:1.2;color:#dbe3f3;white-space:nowrap;pointer-events:none}.gt-word.left{transform:translateX(calc(-100% + 2px));padding:0 6px 0 0;border:0;border-right:1.5px solid #ffffffb0}
.gt-dot{position:absolute;top:37px;width:24px;height:24px;margin-left:-12px;border:0;background:none;padding:0;cursor:pointer}.gt-dot::before{content:"";position:absolute;left:11px;top:3px;width:2px;height:8px;background:#ffffffb0;transition:height .2s}.gt-dot:hover::before,.gt-dot.on::before{height:15px;background:#fff}
.gt-marks{position:relative;height:42px;font-size:14px;color:#a9b4cf;font-variant-numeric:tabular-nums}.gt-marks span{position:absolute;top:8px;transform:translateX(-50%);white-space:nowrap}.gt-marks span.now{color:#fff;font-weight:500}.gt-marks span.first{transform:none}.gt-marks span.last{transform:translateX(-100%)}
.gt-foot{grid-area:foot;font-size:14px;color:#a9b4cf;max-width:none;columns:2 420px;gap:40px;margin-top:8px}.gt-foot p{margin:0 0 8px;break-inside:avoid}
.gt :focus-visible{outline:3px solid #fff;outline-offset:2px}
@container gt (max-width:1000px){.gt-in{grid-template-columns:minmax(0,1fr) minmax(0,1fr);grid-template-areas:"head head" "globe globe" "bar bar" "say life" "foot foot"}.gt-globe{min-height:0;height:max(200px,min(76cqi,80svh - 200px))}.gt-life{align-self:start;padding-top:36px}}
@container gt (min-width:521px) and (max-width:700px){.gt-figs{gap:14px 12px}.gt-figs b{font-size:18px}.gt-in{column-gap:20px}}
@container gt (max-width:520px){.gt-in{padding-top:26px;grid-template-areas:"head head" "globe globe" "bar bar" "say say" "life life" "foot foot"}.gt-globe{height:max(200px,min(88cqi,80svh - 252px))}.gt-say{padding-top:24px}.gt-when{min-height:0}.gt-say p.gt-text{min-height:0}.gt-src{margin-top:14px;min-height:0}.gt-life{padding-top:26px}
.gt-bar{grid-template-columns:auto 1fr;gap:4px 10px}.gt-line{grid-column:1/-1;grid-row:1}.gt-steps{justify-self:end}.gt-bar{padding-top:4px}}`;
const PLAY='<svg viewBox="0 0 24 24" aria-hidden="true"><path d="M7 4.5v15l13-7.5z"/></svg>',PAUSE='<svg viewBox="0 0 24 24" aria-hidden="true"><path d="M6 5h4.4v14H6zM13.6 5H18v14h-4.4z"/></svg>';
const BACK='<svg viewBox="0 0 24 24" aria-hidden="true"><path d="M5 5h2.6v14H5zM19 5v14L9 12z"/></svg>',NEXT='<svg viewBox="0 0 24 24" aria-hidden="true"><path d="M16.4 5H19v14h-2.6zM5 5l10 7-10 7z"/></svg>';

function mount(box,opt){
  opt=opt||{};
  if(!document.getElementById('gt-css')){const s=document.createElement('style');s.id='gt-css';s.textContent=CSS;document.head.append(s);}
  let d=null,x=0,want=null,shown=null,view=null,failed=false,turnNo=0,playing=false,seen=false,raf=0,then=0,clock=0,spin=0,yaw=0,pitch=.16,settle=0,scale=1,slow=0,part=null,said='',aged=null;
  const $=s=>box.querySelector(s);
  function frame(){
    box.className=opt.age?'gt gt-aside':'gt';box.innerHTML=`<canvas class="gt-sky" aria-hidden="true"></canvas><div class="gt-shade"></div><div class="gt-in"><h2>${T('От рождения до далёкого будущего')}</h2><div class="gt-globe"></div>
<div class="gt-say"><div class="gt-when"><span></span></div><p class="gt-age"></p><h3></h3><p class="gt-text"></p><p class="gt-src"></p></div>
<div class="gt-life"><div class="gt-figs"></div><div class="gt-rows"></div></div>
<div class="gt-bar"><button type="button" class="gt-b gt-play" aria-label="${T('Показать всю историю')}">${PLAY}</button><div class="gt-line"><div class="gt-track"><canvas height="1"></canvas><input type="range" data-edge="0" min="0" max="4000" step="1" aria-label="${T('Возраст планеты')}"><div class="gt-knob"></div></div><div class="gt-marks"></div></div>
<div class="gt-steps"><button type="button" class="gt-b" data-step="-1" aria-label="${T('Предыдущее событие')}" title="${T('Предыдущее событие')}">${BACK}</button><button type="button" class="gt-b" data-step="1" aria-label="${T('Следующее событие')}" title="${T('Следующее событие')}">${NEXT}</button></div></div>
<div class="gt-foot"></div></div>`;
    const input=$('input');input.oninput=()=>{play(false);set(input.value/4000);};
    input.onkeydown=e=>{const k={PageUp:1,PageDown:-1}[e.key];if(k){e.preventDefault();step(k);}};
    $('.gt-play').onclick=()=>{if(!playing&&(x>=.999||Math.abs(toT(d,x)-d.nowGyr)<1e-6))set(0);play(!playing);};
    box.querySelectorAll('[data-step]').forEach(b=>b.onclick=()=>{play(false);step(+b.dataset.step);});
    const g=$('.gt-globe');let last=null;
    g.onpointerdown=e=>{last=[e.clientX,e.clientY];g.setPointerCapture(e.pointerId);};
    g.onpointermove=e=>{if(!last)return;const r=place().r;yaw-=(e.clientX-last[0])/r;pitch=clamp(pitch+(e.clientY-last[1])/r,-1.2,1.2);last=[e.clientX,e.clientY];wake();};
    g.onpointerup=g.onpointercancel=()=>{last=null;};
    // Dead while nobody looks at it.
    if(part)part.disconnect();part=new IntersectionObserver(q=>{seen=q[q.length-1].isIntersecting;if(seen){start();wake();}},{rootMargin:'200px 0px'});part.observe(box);
    // The section changes its width without the window too: a column that opens, a panel that slides away.
    let wide=0;if(size.on)size.on.disconnect();size.on=new ResizeObserver(()=>{if(!d)return;const w=$('.gt-track').clientWidth;if(w&&w!==wide){wide=w;dress();words();}settle=0;wake();});size.on.observe(box);
  }
  // The language changed on an open page: new words, the same moment, the same picture.
  function relabel(){
    const put=(q,t)=>{const e=$(q);e.setAttribute('aria-label',t);if(e.title)e.title=t;};
    $('h2').textContent=T('От рождения до далёкого будущего');put('input',T('Возраст планеты'));put('.gt-play',playing?T('Остановить'):T('Показать всю историю'));
    put('[data-step="-1"]',T('Предыдущее событие'));put('[data-step="1"]',T('Следующее событие'));dress();words();
  }
  if(T.onchange)T.onchange(()=>{if(d&&box.classList.contains('gt'))relabel();});
  function size(){const c=$('.gt-sky'),k=Math.min(devicePixelRatio||1,opt.sharp||1.5)*scale,w=Math.max(2,Math.round(box.clientWidth*k)),h=Math.max(2,Math.round(box.clientHeight*k));if(c.width!==w||c.height!==h){c.width=w;c.height=h;}return k;}
  function place(){const a=box.getBoundingClientRect(),g=$('.gt-globe').getBoundingClientRect(),r=Math.min(g.height*.42,g.width*.44);return {x:g.left-a.left+g.width/2,y:g.top-a.top+g.height*.5,r};}
  function step(k){const now=toT(d,x),near=d.events.map(e=>toX(d,e.t)).concat(toX(d,d.nowGyr)).sort((a,b)=>a-b);const to=k>0?near.find(v=>v>x+4e-4):near.filter(v=>v<x-4e-4).pop();set(to==null?(k>0?1:0):to);}
  function play(on){playing=on;const b=$('.gt-play');b.innerHTML=on?PAUSE:PLAY;b.setAttribute('aria-label',on?T('Остановить'):T('Показать всю историю'));wake();}
  function set(v){x=clamp(v,0,1);const nowX=toX(d,d.nowGyr);if(Math.abs(x-nowX)<.0022)x=nowX;settle=0;words();wake();}

  // ---- words and numbers ----
  function words(){
    const t=Math.abs(x-toX(d,d.nowGyr))<1e-9?d.nowGyr:toT(d,x);want=at(d,t);want.mi=d.frames[want.i].map;want.mj=d.frames[want.j].map;
    if(opt.onChange)opt.onChange(facts(d,t));const s=want,name=when(t,d.nowGyr);$('.gt-when span').textContent=name;$('.gt-age').textContent=t<1e-6?T('начало отсчёта: рождение звезды'):T('возраст: {span}',{span:span(t)});
    let e=null;for(const v of d.events){const q=Math.abs(toX(d,v.t)-x);if(q<.011&&(!e||q<e.q))e={...v,q};}
    if(Math.abs(t-d.nowGyr)<1e-6)e=null;
    const [title,text]=e&&EVENTS[e.id]?EVENTS[e.id](e,d):state(s,d),from=e?e.from:s.from;
    $('.gt-say h3').textContent=title;$('.gt-text').textContent=text;const ground=d.moves?land(d,t):'';
    const cite=e&&e.cite?e:s.from==='papers'?d.events.find(v=>v.id===(s.climate==='giant-star'?'giant':'magma')&&v.cite):null;
    $('.gt-src').innerHTML=`<b>${T('Откуда это:')}</b> ${esc((FROM[from]||FROM.model)())}${cite?'. '+(cite.url?`<a href="${esc(cite.url)}" target="_blank" rel="noopener">${esc(cite.cite)}</a>`:esc(cite.cite)):''}${ground?'. '+esc(ground):''}`;
    const no=T('нет расчёта'),f=[[T('Поверхность'),s.surfaceC==null?null:num(s.surfaceC,0)+' °C'],[T('Давление'),s.pressurePa==null?null:pressure(s.pressurePa)],[T('Кислород'),share(s.o2)],[T('Углекислый газ'),share(s.co2)],[T('Море и лёд на нём'),s.from==='papers'&&s.climate!=='giant-star'?null:num(100*s.ocean*s.wet,0)+' %'],[T('Звезда, сегодня = 1'),num(s.lum/d.lumNow,s.lum/d.lumNow<10?2:0)]];
    $('.gt-figs').innerHTML=f.map(([k,v])=>`<div><b${v==null?' class="no"':''}>${esc(v??no)}</b><span>${esc(k)}</span></div>`).join('');
    $('.gt-rows').innerHTML=rows(s,t);
    const input=$('input');input.value=Math.round(x*4000);input.setAttribute('aria-valuetext',name+'. '+title);$('.gt-knob').style.left=x*100+'%';
    box.querySelectorAll('.gt-dot').forEach(b=>b.classList.toggle('on',!!e&&b.dataset.id===e.id));
  }
  const pressure=p=>p>=1e6?T('{n} атм',{n:num(p/101325,0)}):p>=1000?T('{n} атм',{n:num(p/101325,2)}):T('{n} Па',{n:num(p,0)});
  const share=v=>v==null?null:v>=.001?num(v*100,v<.01?2:1)+' %':v>=1e-6?T('{n} на млн',{n:num(v*1e6,v<1e-5?1:0)}):T('следы');
  function rows(s,t){
    const list=[['life',T('Микробы'),1],['oxygen',T('Фотосинтез с кислородом'),2],['animals',T('Животные'),3]],past=d.record&&t<=d.nowGyr+1e-6;
    const pc=v=>v<.01?T('меньше 1 %'):num(v*100,0)+' %';
    return list.map(([k,label,n])=>{
      let a=0,b=0,say;
      if(past){const has=t>=d.record[k];a=b=has?1:0;say=has?T('есть'):T('следов нет');}
      else if(s.from!=='model'||!d.chances)say=s.from==='papers'?T('условий нет'):T('нет расчёта');
      else if(s.climate!=='temperate')say=T('условий нет');   // the curves are coarser than a change of climate
      else{const v=[curve(d.chances.hard,t,n),curve(d.chances.gated,t,n)].sort((p,q)=>p-q);[a,b]=v;
        if(d.record){a=b=b>0?1:0;say=b?T('условия есть'):T('условий нет');}
        else say=b<.005?T(k==='life'||curve(d.chances.gated,t,1)<.005?'условий нет':'почти невозможно'):a<.01&&b<.01?pc(b):T('шанс {range}',{range:pc(a)===pc(b)?pc(a):num(a*100,a<.01?1:0)+'–'+num(b*100,0)+' %'});}
      return `<div class="gt-row"><div><span>${label}</span><em>${esc(say)}</em></div><i><u style="width:${a*100}%"></u><u style="width:${b*100}%"></u></i></div>`;}).join('');
  }
  function dress(){
    const c=$('.gt-track canvas'),W=c.width=1000,g=c.getContext('2d');for(let i=0;i<W;i++){g.fillStyle=shade(d,toT(d,(i+.5)/W));g.fillRect(i,0,1,1);}
    const track=$('.gt-track');track.querySelectorAll('.gt-dot,.gt-blur,.gt-word').forEach(b=>b.remove());track.insertAdjacentHTML('beforeend',marks(d,t=>toX(d,t),'gt'));
    for(const e of d.events){if(!EVENTS[e.id])continue;const b=document.createElement('button');b.type='button';b.className='gt-dot';b.tabIndex=-1;b.dataset.id=e.id;b.title=EVENTS[e.id](e,d)[0];b.setAttribute('aria-label',b.title);b.style.left=toX(d,e.t)*100+'%';b.onclick=()=>{play(false);set(toX(d,e.t));};track.append(b);}
    const m=[[0,T('рождение'),'first'],[toX(d,d.nowGyr),T('сегодня'),'now']],end=toX(d,d.endGyr);m.push([end,d.endGyr<19.99?T('гибель звезды'):span(d.endGyr),'last']);
const W0=track.clientWidth||900,small=W0<560,box_=(q,t,k)=>{const w=t.length*8+18,l=q*W0-(k==='first'?0:k==='last'?w:w/2);return [l,l+w];},free=(q,t)=>{const [l,h]=box_(q,t,'');return l>0&&m.every(v=>{const [a,b]=box_(...v);return h<a||l>b;});};
    for(const n of [2,4,6,8,10,12,14,16,18]){const q=toX(d,n),t=small?num(n):span(n);if(n<d.endGyr&&free(q,t))m.push([q,t,'']);}
    $('.gt-marks').innerHTML=m.map(([q,t,k])=>`<span class="${k}" style="left:${q*100}%">${esc(t)}</span>`).join('');
    const lies=d.moves?T('Материки движутся по реконструкциям Cao et al. 2024 и Scotese & Wright 2018. Раньше 1,8 млрд лет назад и в будущем их положение предположительное.'):d.measured?T('Рельеф измерен и на всей ленте сегодняшний: где материки были раньше и где будут потом, точно не знает никто.'):T('Материки и горы нарисованы условно и на всей ленте стоят на месте: телескопы их не видят.');
    $('.gt-foot').innerHTML=`<p>${T('Температура, атмосфера, вода, цвет растений и доля моря взяты из расчёта модели для каждого возраста. Рождение и красный гигант она не считает: они показаны по научным работам.')} ${lies}${d.cover==='measured'?' '+T('Леса, травы и льды сегодня показаны по снимкам спутников (ESA WorldCover 2021), в другие эпохи модель сдвигает эту карту.'):''}</p><p>${T('Лава, пыль, удары, пар и рисунок облаков нарисованы, чтобы было видно, что происходит.')} ${d.record?T('Прошлое жизни на Земле взято из горных пород.')+' '+T('Средняя температура Земли за последние 480 млн лет взята из реконструкции по остаткам древних морских животных (PhanDA, Judd и др., 2024).'):T('Шанс жизни дан вилкой: по двум прочтениям земной истории. Даже там, где условия подходят, жизнь могла не начаться.')} ${T('Шкала неравномерная: рождение и конец растянуты, чтобы их было видно.')}</p>`;
  }

  // ---- picture ----
  const EASE=['ocean','ice','over','grow','disc','melt','steam','swallow','wet','firn','level','starRad','flux'],EASEV=['light','soil','rock','sand','air','leafC','herbC'];
  function ease(k){
    if(!shown||k>=1){shown=JSON.parse(JSON.stringify(want));return;}
    for(const n of EASE)shown[n]=n==='flux'||n==='starRad'?Math.exp(lerp(Math.log(shown[n]),Math.log(want[n]),k)):lerp(shown[n],want[n],k);
    for(const n of EASEV)shown[n]=shown[n].map((v,i)=>i<4&&n==='air'?Math.expm1(lerp(Math.log1p(v),Math.log1p(want[n][i]),k)):lerp(v,want[n][i],k));shown.locked=want.locked;
  }
  function uniforms(k){
    const s=shown,a=s.air,R=d.radiusKm*1000,p=place(),big=smooth(0,Math.log(8),Math.log(s.starRad/d.radNow)),phase=lerp(lerp(.86,1.05,s.disc),2.45,smooth(Math.log(.03),Math.log(.25),Math.log(s.starRad)));
    // Longitude of the camera: a locked planet keeps one face to the star, so the camera moves round it.
    const lock=d.lock,L=(lock?phase:spin)+yaw,c=[Math.cos(pitch)*Math.cos(L),Math.sin(pitch),-Math.cos(pitch)*Math.sin(L)],f=c.map(v=>-v),rt=[-Math.sin(L),0,-Math.cos(L)],up=[rt[1]*f[2]-rt[2]*f[1],rt[2]*f[0]-rt[0]*f[2],rt[0]*f[1]-rt[1]*f[0]];
    // The star of a free planet stays where it is on the screen: left, a little above.
    const lift=lerp(.24,.13,big),sun=lock?[1,0,0]:c.map((v,i)=>(v*Math.cos(phase)-rt[i]*Math.sin(phase))*Math.cos(lift)+up[i]*Math.sin(lift));
    const over=s.over,thick=a[0]/1000,g=d.gravityG,Hr=lerp(a[1],Math.min(a[1],6500),over),Hm=lerp(a[3],4200,over),dead=want.climate==='giant-star',kr=lerp(dead?0:Math.min(thick,60),.55/g,over),air=(s.pressurePa??want.pressurePa)==null?1:want.pressurePa<60?0:1;
    const born=smooth(.75,1,s.grow)*(1-s.disc),on=air*born*(1-.9*s.melt)*(1-smooth(.05,.3,s.starRad));
    const light=s.light,y=light[0]*.25+light[1]*.65+light[2]*.1,col=light.map(v=>Math.pow(v/y,lerp(.55,1,big))*1.75),top=Math.max(...light);
    const bright=clamp(Math.pow(s.flux/d.fluxNow,.45),.7,1.35),D=5.2,r=p.r*k;
    return {uCtr:[p.x*k,$('.gt-sky').height-p.y*k],uFocal:r*Math.sqrt(D*D-1),uD:D,uTime:clock,uKm:d.radiusKm,uRt:rt,uUp:up,uFw:f,uSun:sun,uLight:col,uStarC:GenesisStar.shade(light).map(v=>Math.pow(v,2.2)),uSoil:s.soil,uRock:s.rock,uSand:s.sand,uLeaf:s.leafC,uHerb:s.herbC,
      uBr:[5.75e-6,13.5e-6,33.1e-6].map(v=>v*kr*R*on),uMt:[a[4],a[5],a[6]].map((v,i)=>lerp(v/1000,[1,.93,.76][i],over)),uBm:lerp(dead?0:Math.min(a[2]/1000*4.4e-6,2.2e-5),1.0e-5,over)*R*on,uHr:Hr/R,uHm:Hm/R,uAir:on>.001?1:0,
      uGrow:lerp(.16,1,s.grow),uDisc:s.disc,uMelt:s.melt,uSteam:s.steam,uSwallow:s.swallow,uWet:s.wet,uFirn:s.firn,uLevel:s.level,uOver:over,uSeen:d.colour?1-s.melt:0,uStar:Math.min(s.starRad,1),uGain:bright,uHot:0};
  }
  function render(dt){if(!view||!d||!want)return;const k=size(),a=calm.matches||!shown?1:1-Math.exp(-dt/.22);ease(a);view.maps(want,a);view.draw(uniforms(k));}
  function tick(now){
    raf=0;const dt=Math.min(.1,(now-then)/1000||.016);then=now;if(!seen||document.hidden||!d)return;
    if(!opt.still){if(!calm.matches){clock+=dt;spin-=dt*.05;}
      if(playing){let v=1/46;const near=Math.min(...d.events.map(e=>Math.abs(toX(d,e.t)-x)));v*=lerp(.16,1,smooth(.003,.013,near));x=Math.min(1,x+v*dt);words();if(x>=1)play(false);}}
    if(opt.age){const t=Math.abs(x-toX(d,d.nowGyr))<1e-9?null:toT(d,x);if(t!==aged){aged=t;opt.age(t);}if(playing)wake();return;}
    render(dt);settle+=dt;
    // Too slow for this machine: fewer pixels, never fewer than half.
    if(dt>.045&&view){if(++slow>12&&scale>.5){scale=Math.max(.5,scale*.8);slow=0;}}else slow=Math.max(0,slow-1);
    if(!opt.still&&(!calm.matches||playing||settle<.1))wake();
  }
  function wake(){if(!raf&&!opt.still)raf=requestAnimationFrame(tick);}
  document.addEventListener('visibilitychange',()=>{then=performance.now();wake();});

  // ---- loading: the words at once, the planet when it comes near the screen ----
  let base='',begun=false;
  async function start(){
    if(begun||!d)return;begun=true;if(opt.age)return;const mine=turnNo,me=d;
    try{
      const get=async(u,k)=>{const r=await fetch(base+u);if(!r.ok)throw new Error(u+': '+r.status);return r[k]();},image=async u=>createImageBitmap(await get(u,'blob'),{colorSpaceConversion:'none'});
      const [sheet,bin,ground,globe]=await Promise.all([image('evolution/maps.jpg'),get('globe/height.bin','blob'),image('globe/ground.jpg'),get('globe/globe.json','json')]);
      const colour=globe.color==='measured'?await image('globe/color.jpg'):null,z=await heights(bin);if(mine!==turnNo)return;
      me.colour=!!colour;view=view||painter($('.gt-sky'));if(!view)throw new Error('WebGL2');view.load(me,sheet,z,ground,colour);shown=null;then=performance.now();wake();if(opt.onReady)opt.onReady(api);
    }catch(e){console.warn('time.js:',e.message);if(mine===turnNo)blind();}
  }
  // Without the picture the story still works: the track, the words and the numbers.
  function blind(){failed=true;const g=$('.gt-globe');g.style.minHeight='0';g.innerHTML=`<p class="gt-src">${T('Планету здесь не нарисовать: браузеру не хватает WebGL2 или не загрузились карты.')}</p>`;}
  const api={
    async show(p){
      const mine=++turnNo;playing=false;base=p.base;begun=false;let got=null;
      try{got=await read(base,!!opt.age);}catch(e){}
      if(mine!==turnNo)return api;if(!got){d=null;box.hidden=true;return api;}
      box.hidden=false;
      d=got;shown=null;yaw=0;pitch=.16;spin=opt.spin??2.0;
      if(!box.classList.contains('gt')||failed){failed=false;view=null;frame();}else play(false);
      dress();x=toX(d,d.nowGyr);words();if(seen)start();wake();return api;},
    go(t){play(false);set(toX(d,t));},seek:set,play,
    // One picture without the clock, for tests and stills.
    frame(o={}){if(o.clock!=null)clock=o.clock;if(o.spin!=null)spin=o.spin;shown=null;render(1);},
    get data(){return d;},get state(){return want;},get view(){return view;}
  };
  return api;
}
// The stretch where the ocean may boil off, and a word beside every change that ends or begins the open water.
function marks(d,x,k){
  const b=blur(d),e=d.events.filter(v=>BRIEF[v.id]&&v.t>d.nowGyr);
  return (b?`<i class="${k}-blur" title="${esc(T('Когда именно, неизвестно: порог лежит где-то здесь'))}" style="left:${x(b[0])*100}%;width:${(x(b[1])-x(b[0]))*100}%"></i>`:'')+e.map((v,i)=>`<span class="${k}-word${x(v.t)>.7?' left':''}" style="left:${x(v.t)*100}%">${esc(BRIEF[v.id]())}</span>`).join('');
}
function ready(d){
  // Between the seas and the dry furnace the model has nothing: the steam is told by the water that is left, the haze before it by the heat
  // (from 340 K at the ground the air is wet up to the stratosphere, and water leaves to space: Kasting et al. 1993).
  for(const f of d.frames)if(f.from==='model'){
    if(f.climate==='runaway'&&f.over){const wet=smooth(.02,.6,f.waterOceans||0);f.steam=Math.max(f.steam,wet);f.over=1-.9*wet;}
    else if(f.climate==='temperate'&&f.surfaceC>38&&f.ocean>.02)f.steam=Math.max(f.steam,.55*smooth(38,68,f.surfaceC));}
  const now=d.frames.find(f=>Math.abs(f.t-d.nowGyr)<1e-6)||d.frames[0];
  d.lumNow=now.lum;d.fluxNow=now.flux;d.radNow=now.starRad;d.lock=now.locked;d.shift=now.level!=null&&Math.abs(now.level)<200?now.level:0;return d;
}
const read=async(base,moves)=>{const r=await fetch(base+'evolution/evolution.json');if(!r.ok)return null;const d=await r.json();d.moves=!!(moves&&d.drift);if(!d.moves)d.events=d.events.filter(e=>!e.moves);return d.schema===1?ready(d):null;};
// The story without the picture: numbers of any moment for other instruments. tell: of numbers that are there already (examples/site/forge/past.js).
const tell=d=>(ready(d),{data:d,nowGyr:d.nowGyr,endGyr:d.endGyr,at:t=>at(d,clamp(t,0,d.endGyr)),facts:t=>facts(d,t),x:t=>toX(d,t),t:x=>toT(d,x),event:t=>{const e=d.events.find(v=>v.t===t);return e&&{...e,words:EVENTS[e.id](e,d)};}});
const story=async base=>{const d=await read(base,true);return d&&tell(d);};
window.GenesisTime={mount,story,tell,ready,facts,at,toX,toT,heights,shade,blur,marks,EVENTS};
})();
