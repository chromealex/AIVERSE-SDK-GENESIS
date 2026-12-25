// The lives of double and multiple stars on the page: the story the slider of the age (epochs.js) tells of them, and the worlds of the page as they
// are at that age. The numbers are those of world/lives.js; the words stand here.
//
//   const story=GenesisStarLives.story(w)     w: a world of suns.js; null: a star without such a story
//     story.nowGyr, endGyr, x(t), t(x), events [{t, from, words()}]
//     story.set(t)                            the worlds of the system take the numbers of that age, null: those of today; gives what view.lives() wants
//     story.line(w)                           [title, text, from] of the moment for the star w
//     story.after()                           how long ago the last explosion was, in words; '' if there is nothing to tell
(()=>{
'use strict';
const T=window.T,L=()=>window.GenesisLives,SUN=695700,AU=149597870.7,GM=1.32712440018e20,KEPT=['au','ecc','periodDays','starK','starR','starL','starM','massSun','radiusKm','meanC','member','sun','notes','type','sub','cls','badge','line','fate'];
const n2=x=>T.num(+x.toPrecision(2),x<1?2:x<10?1:0),n3=x=>T.num(x,x<10?1:0);
/// A stretch of time of any length, Gyr.
const span=g=>{const y=g*1e9;return y<5?T('{n} дней',{n:T.num(Math.max(10,Math.round(y*36.5)*10),0)}):y<1e4?T('{n} лет',{n:T.num(+y.toPrecision(2),0)}):y<1e6?T('{n} тыс. лет',{n:T.num(+(y/1e3).toPrecision(2),0),w:T.num(+(y/1e4).toPrecision(2),0)}):g<.9995?T('{n} млн лет',{n:T.num(g*1000,g<.01?1:0),w:T.num(g*1e5,0)}):T('{n} млрд лет',{n:T.num(g,g<10?2:1),e:T.num(g*10,g<10?1:0)});};
const TELL={
  giant:(a)=>[T('{a}: раздувается',{a}),T('Водород в ядре кончился. Звезда растёт, остывает снаружи и становится красным гигантом.')],
  super:(a)=>[T('{a}: красный сверхгигант',{a}),T('Звезда выросла в сотни раз. Через миллион-другой лет её ядро рухнет.')],
  wolf:(a)=>[T('{a}: голое горячее ядро',{a}),T('Собственный ветер сорвал со звезды внешние слои. Такие звёзды называют звёздами Вольфа — Райе.')],
  white:(a,e)=>[T('{a}: белый карлик',{a}),T('Оболочка рассеялась. Осталось ядро размером с Землю и массой {n} Солнца, оно только остывает.',{n:n2(e.left)})],
  gives:(a)=>[T('{a}: газ уходит к соседке',{a}),T('Звезда раздулась и больше не помещается рядом с соседкой. Её внешние слои перетекают к ней.')],
  bared:(a,e)=>[T('{a}: оболочка отдана',{a}),T('От звезды осталось ядро массой {n} Солнца. Соседка потяжелела, пара разошлась шире.',{n:n2(e.left)})],
  shared:(a,e)=>[T('{a}: общая оболочка',{a}),T('Раздувшаяся звезда накрыла соседку. Газ улетел, пара сжалась, от звезды осталось ядро массой {n} Солнца.',{n:n2(e.left)})],
  merge:(a,e,b)=>[T('{a}: слияние',{a}),T('{b} оказывается внутри раздувшейся звезды. По расчёту трение о газ сводит их вместе, и остаётся одна звезда.',{b})],
  burst:(a,e)=>[T('{a}: взрыв сверхновой',{a}),T('Ядро рухнуло за доли секунды, оболочка разлетается на тысячи километров в секунду.')+(e.free?' '+T('Взрыв разорвал связь с соседкой: так кончают 86 таких пар из 100.'):'')],
  neutron:(a,e)=>[T('{a}: нейтронная звезда',{a}),T('В шаре поперечником 24 км осталось {n} массы Солнца. Так кончают звёзды от 8 до примерно 20 Солнц, верхняя граница известна плохо.',{n:n2(e.left)})],
  hole:(a,e)=>[T('{a}: чёрная дыра',{a}),T('Ядро рухнуло целиком, яркого взрыва может и не быть. Масса дыры около {n} Солнц, разные расчёты дают от 10 до 28.',{n:n2(e.left)})] };
const NOW={
  dwarf:['Ровная жизнь','В ядре горит водород. Звезда понемногу растёт и светит всё ярче.'],gap:['Водород в ядре кончился','Звезда быстро раздувается и остывает снаружи.'],giant:['Красный гигант','Водород горит слоем вокруг ядра, звезда продолжает расти.'],
  clump:['Гигант на гелии','В ядре горит гелий. Это спокойное время, оно займёт около десятой части жизни звезды.'],last:['Последнее раздувание','Звезда огромна и сбрасывает внешние слои.'],super:['Красный сверхгигант','До взрыва осталось немного: в ядре горят всё более тяжёлые вещества.'],
  wolf:['Голое горячее ядро','Ветер звезды уносит массу Солнца примерно за сто тысяч лет.'],gives:['Газ уходит к соседке','Раздувшаяся звезда отдаёт соседке внешние слои.'],helium:['Голое ядро из гелия','Оболочки больше нет. Ядро маленькое, очень горячее и вскоре взорвётся.'],
  white:['Белый карлик','Топливо кончилось. Звезда размером с Землю только остывает.'],burst:['Взрыв сверхновой','Светится разлетающаяся оболочка, она шире орбиты Нептуна.'],neutron:['Нейтронная звезда','Она остывает и вращается всё медленнее. Облако взрыва тает за десятки тысяч лет.'],
  hole:['Чёрная дыра','Она ничего не светит. Увидеть её можно по тому, как она искажает звёзды за собой.'],gone:['Этой звезды больше нет','Она слилась с соседкой.'] };
const TYPE={gap:'звезда раздувается',giant:'красный гигант',clump:'красный гигант',last:'красный гигант',super:'красный сверхгигант',wolf:'звезда Вольфа — Райе',helium:'ядро из гелия',white:'белый карлик',burst:'сверхновая',neutron:'нейтронная звезда',hole:'чёрная дыра',gone:'слилась с соседкой'};
const DARK="data:image/svg+xml,"+encodeURIComponent('<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 176 176"><circle cx="88" cy="88" r="66" fill="#ffb868" opacity=".25"/><circle cx="88" cy="88" r="58" fill="none" stroke="#ffcf96" stroke-width="5"/><circle cx="88" cy="88" r="54"/></svg>');
const GONE="data:image/svg+xml,"+encodeURIComponent('<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 176 176"><circle cx="88" cy="88" r="56" fill="none" stroke="#8d93a8" stroke-width="4" stroke-dasharray="10 14"/></svg>');      // a star that merged with its neighbour
const known={};
function story(w){
  const q=w&&w.sun;if(!q||w.candidate||!L())return null;let s=known[q.id];if(s!==undefined)return s;const lives=L().of(q);if(!lives)return known[q.id]=null;
  const all=w.clan||[w],byId=Object.fromEntries(all.map(x=>[x.id,x])),name=id=>(byId[id]||{title:id}).title;let state=null,shown=null;
  s=known[q.id]={nowGyr:lives.now,endGyr:lives.end,x:lives.toX,t:lives.toT,events:lives.events.map(e=>({t:e.t+(/white|shared/.test(e.id)?6e-4:e.id==='burst'?1.2e-10:0),      // the shell of a white dwarf needs half a million years to go: the step leads to the dwarf
    from:'model',star:e.star,id:e.id,words:()=>TELL[e.id](name(e.star),e,name(e.mate))})),get state(){return state;}};
  // The worlds of the page are changed where they stand, so the list, the map of orbits and the card agree; today's numbers are kept beside.
  const keep=x=>{if(!x.kept){x.kept={};for(const k of KEPT)x.kept[k]=x[k];}},back=x=>{if(x.kept){Object.assign(x,x.kept);delete x.kept;}};
  s.set=t=>{
    if(t==null){state=null;shown=null;for(const x of all){back(x);for(const k of x.kids||[])back(k);}return null;}
    state=shown=lives.at(t);const members=q.bodies.map(b=>{const v=state.stars[b.id],o=state.orbits[b.id];return v?{...b,massSun:v.M,radiusSun:v.R,kelvin:Math.round(v.K),odd:undefined,turnHours:0,gauss:0,drawn:[],...(o&&!o.free&&{au:o.au,e:o.e,days:365.25*Math.sqrt(o.au**3/o.m)}),...((o&&o.free||v.kind==='gone'||b.parent>=0&&(state.stars[q.bodies[b.parent].id]||{}).kind==='gone')&&{days:0})}:b;}),sun={...q,bodies:members,drawn:[]};
    for(const x of all){keep(x);const v=state.stars[x.id],o=state.orbits[x.id];if(!v){const a=x.kept.au/state.thinner;Object.assign(x,{au:a,periodDays:x.kept.periodDays/state.thinner**2});continue;}
      const K=Math.round(v.K),cls=window.GenesisStar.klass(K,v.R,'',v.kind==='neutron'?'quiet':undefined),type=T(TYPE[v.kind]||cls.name),calc=T('расчёт');Object.assign(x,{fate:v,starK:v.kind==='hole'?3e3:v.kind==='neutron'?3e4:K,starR:v.R,starL:v.L,starM:v.M,massSun:v.M,radiusKm:v.R*SUN,meanC:K-273.15,member:members[q.bodies.findIndex(b=>b.id===x.id)],sun,cls,badge:v.kind==='hole'?'BH':v.kind==='gone'?'×':cls.letter,type,sub:type,notes:{heat:calc,size:calc,mass:calc,light:''},line:s.line(x)[1]});
      if(o)Object.assign(x,o.free?{au:0,ecc:0,periodDays:0}:{au:v.kind==='gone'?0:o.au,ecc:o.e,periodDays:365.25*Math.sqrt(o.au**3/o.m)});
      for(const k of x.kids||[])if(!state.stars[k.id]&&!k.sun){keep(k);k.au=k.kept.au/state.thinner;k.periodDays=k.kept.periodDays/state.thinner**2;}}
    return state;};
  s.after=()=>{if(!shown)return '';let last=Infinity;for(const v of Object.values(shown.stars))if(v.since!=null&&v.kind!=='hole')last=Math.min(last,v.since);return last<.002?T('После взрыва прошло {span}.',{span:span(last)}):'';};
  s.line=x=>{const v=shown&&shown.stars[x.id];if(!v)return [T('Орбита стала другой'),T('Звёзды теряют массу, и всё вокруг них расходится шире.'),'model'];const o=shown.orbits[x.id],loose=o&&o.free||q.bodies.some(b=>{const k=shown.orbits[b.id];return k&&k.free&&q.bodies[b.parent].id===x.id;});
    return [T(NOW[v.kind][0]),[T(NOW[v.kind][1]),loose&&v.kind!=='gone'?T('Пара распалась, звёзды расходятся на {n} км каждую секунду.',{n:T.num(300,0)}):'',s.after()].filter(Boolean).join(' '),'model'];};
  return s;
}
/// The cells of the card for what is no longer an ordinary star; false: the card of a star will do.
function cells(w,cell){
  const v=w.fate;if(!v||!/^(neutron|hole|gone|burst)$/.test(v.kind))return false;const calc=T('расчёт');
  if(v.kind==='gone'){cell('known',T('Что с ней стало'),T('Она слилась с соседкой'),T('Так выходит по расчёту: общая оболочка тормозит обе звезды'),true);return true;}
  if(v.kind==='burst'){cell('cloud',T('Поперечник облака'),T('{n} а. е.',{n:n3(2*w.radiusKm/AU)}),calc,true);cell('heat',T('На поверхности'),T.num(+w.meanC.toPrecision(2),0)+' °C',calc,true);cell('shine',T('Светит'),T('×{x} Солнца',{x:T.num(1,0)+' '+T('млрд')}),calc);cell('since',T('После взрыва прошло'),span(v.since),'',true);return true;}
  const q=v.kind==='neutron'?L().ember(v.since):null;
  if(q){cell('across',T('Поперечник'),T('{n} км',{n:24}),T('Как большой город'),true);cell('heavy',T('Масса'),T('×{x} Солнца',{x:n2(v.M)}),calc);cell('heat',T('На поверхности'),T.num(+q.kelvin.toPrecision(2),0)+' °C',T('Остывает, числа примерные'),true);cell('spin',T('Один оборот'),q.ms<1000?T('{n} мс',{n:T.num(+q.ms.toPrecision(2),0)}):T('{n} с',{n:n3(q.ms/1000)}),T('Со временем вращается медленнее'));}
  else{cell('across',T('Поперечник тени'),T('{n} км',{n:T.num(+(2*2.598*2*1.476625*v.M).toPrecision(2),0)}),T('Отсюда свет не выходит'),true);cell('heavy',T('Масса'),T('×{x} Солнца',{x:n2(v.M)}),calc);}
  cell('since',T(q?'После взрыва прошло':'Дырой она стала'),q?span(v.since):T('{span} назад',{span:span(v.since)}),'',true);return true;
}
window.GenesisStarLives={story,cells,span,DARK,GONE};
})();
