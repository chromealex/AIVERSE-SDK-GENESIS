// The gases of the air under the manometer: what the atmosphere is made of where the camera is.
//
//   GenesisGases.read(view, world, pressure)   // {kind, basis, gases: [[symbol, share], ...], traces: [symbol, ...], note}; null where there is nothing to say
//   const g = GenesisGases.list(box); g.show(reading); g.words()                 // thermometer.js mounts it, a row of its sheet of glass
//
// `view` and `world` are those of thermometer.js, `pressure` is what manometer.js has read there. Any viewer may answer
// state().atmosphere = {gases: [[symbol, share], ...], basis} itself, with the words of BASIS below.
//
// Where the numbers come from (docs/site.md, "Состав атмосферы"): the bodies of the Solar System were measured (bodies.json), and where the mixture is known
// to change with height it changes here: water vapour over the Earth (climate.js) and its thin air above 86 km, methane of Titan, Uranus and Neptune.
// Everywhere else it is one mixture for the whole height. Planets of other stars have the model's gases, or nothing is shown.
(function(){
'use strict';
const T=window.T||Object.assign(t=>t,{locale:'ru-RU'}),clamp=(x,a,b)=>Math.max(a,Math.min(b,x));
const NAME={'N₂':'Азот','O₂':'Кислород',Ar:'Аргон','CO₂':'Углекислый газ','CH₄':'Метан','H₂':'Водород',He:'Гелий','H₂O':'Водяной пар',Ne:'Неон',CO:'Угарный газ','SO₂':'Сернистый газ','NH₃':'Аммиак','H₂S':'Сероводород',O:'Атомарный кислород',H:'Атомарный водород',Na:'Натрий'};
const HUE={'N₂':'#6f8fe8','O₂':'#5fd0c5','CO₂':'#e59a5b','CH₄':'#c98be0','H₂':'#f0d9a8',He:'#f3b7a4',Ar:'#9cb0c9','H₂O':'#8fd2ff','SO₂':'#e8d85c',Ne:'#ff9a8a',CO:'#b98a6a','NH₃':'#b7d98a','H₂S':'#cfc06a',O:'#3fb0a5',H:'#fff0cf',Na:'#ffd24a'};      // the colours of the card "Воздух" (explore.js)
const KIND={air:'состав атмосферы на этой высоте',whole:'состав атмосферы',below:'состав атмосферы внизу',rest:'почти вакуум, последние остатки газа',none:'почти вакуум, следы газов'};
const BASIS={climate:'в среднем за много лет',probe:'по измерениям зондов',standard:'стандартная атмосфера 1976 года',model:'расчёт модели'};
const NOTE={acid:'Вокруг облака из серной кислоты',helium:'Измерения гелия расходятся: от 3 до 15 %'};

const EARTH=[['N₂',.7808],['O₂',.2095],['Ar',.0093],['CO₂',.00043],['Ne',1.8e-5],['He',5.2e-6],['CH₄',1.9e-6]];      // dry air (NASA fact sheet; CO2 and methane of the 2020s, NOAA)
// Above 86 km light gases part from heavy ones: U.S. Standard Atmosphere 1976, shares by number of N2, O2, Ar, He, O, H at the height, km.
const HIGH=[[86,.7808,.2095,.0093,0,0,0],[90,.779,.208,.009,0,.0035,0],[100,.773,.18,.008,0,.039,0],[110,.76,.121,.005,0,.114,0],[120,.72,.085,.0026,0,.192,0],[150,.588,.052,.0009,.0004,.359,0],[200,.391,.026,0,.0018,.581,0],[250,.2405,.0124,0,.0048,.742,0],[300,.139,.0057,0,.011,.844,0],
  [400,.0415,.0011,0,.0432,.913,.0008],[500,.011,0,0,.138,.847,.0035],[600,.0025,0,0,.346,.64,.0117],[800,0,0,0,.803,.149,.048],[1000,0,0,0,.89,.019,.091]];
const TITAN=[[0,.0565],[7,.0565],[45,.0148],[140,.0148]];                                                          // methane by height, km: Huygens GCMS (Niemann et al. 2010)
const FROST={uranus:[[-1,3e-5],[.1,.023]],neptune:[[-1,3e-4],[.15,.015]]};                                         // methane by log10 of bars: above its clouds it is frozen out, and only the higher air of Neptune keeps some
const MORE={venus:[['SO₂',1.5e-4],['Ar',7e-5],['H₂O',3e-5],['CO',1.7e-5]],mars:[['O₂',.0016],['CO',5.8e-4]],saturn:[['CH₄',.0047]],triton:[['CH₄',2.4e-4]]};      // what the list of bodies leaves out
const TRACES={moon:['He','Ar','Ne'],mercury:['Na','O','H','He'],io:['SO₂'],europa:['O₂'],ganymede:['O₂'],callisto:['O₂','CO₂'],enceladus:['H₂O'],rhea:['O₂','CO₂'],dione:['O₂']};
const line=(P,x)=>{let i=0;while(i<P.length-2&&x>P[i+1][0])i++;const [a,b]=[P[i],P[i+1]],k=clamp((x-a[0])/(b[0]-a[0]),0,1);return a.map((q,j)=>q+(b[j]-q)*k);};
const plain=s=>s.replace(/\d/g,d=>'₀₁₂₃₄₅₆₇₈₉'[d]);
// The largest first, together one whole.
function tidy(list){const q=(list||[]).map(([n,x])=>[plain(n),+x]).filter(([,x])=>x>0),sum=q.reduce((a,g)=>a+g[1],0);return sum>0?q.map(([n,x])=>[n,x/sum]).sort((a,b)=>b[1]-a[1]):[];}
const add=(list,name,x)=>{x=clamp(x,0,1);return [...tidy(list.filter(g=>g[0]!==name)).map(([n,s])=>[n,s*(1-x)]),[name,x]];};      // one gas takes its share, the others keep their proportions

// Vapour over a place of the Earth: the whole column of the climate (kg/m2) thins twice every 1.5 km, a scale height of 2.2 km.
let wet=null;
function vapour(lat,lon,season,ground,up,pa,c){
  const d=window.GenesisClimate&&window.GenesisClimate.wet;if(!d||!(pa>0))return 0;
  if(!wet)wet=d.planes.map((s,i)=>{const b=Uint8Array.from(atob(s),q=>q.charCodeAt(0));return Float32Array.from(i?new Int8Array(b.buffer):b,x=>x*d.scale[i]);});
  const u=((lon+180)/360*d.w%d.w+d.w)%d.w,v=clamp((90-lat)/180*(d.h-1),0,d.h-1),i=Math.floor(u),j=Math.min(d.h-2,Math.floor(v)),fu=u-i,fv=v-j;
  const at=P=>(P[j*d.w+i]*(1-fu)+P[j*d.w+(i+1)%d.w]*fu)*(1-fv)+(P[(j+1)*d.w+i]*(1-fu)+P[(j+1)*d.w+(i+1)%d.w]*fu)*fv;
  const column=Math.max(.1,at(wet[0])+at(wet[1])*season),rho=column/2200*Math.exp(-Math.max(0,up-Math.max(0,ground))/2200);
  return clamp(rho*461.5*(c+273.15)/pa,4e-6,.05);      // the stratosphere keeps four millionths
}
function read(v,w,p){
  if(!v)return null;const q=v.state(),s=q.craft&&isFinite(q.height)?{...q,altitude:q.height}:q,own=s.atmosphere;w=w||{};
  if(p&&p.kind==='water'||s.dive&&s.dive.depthM!=null)return null;
  if(own&&own.gases){const g=tidy(own.gases);return g.length?{kind:'whole',basis:'model',...own,gases:g}:null;}
  if(!p)return null;const globe=v.stage&&v.stage.g||v.g||w.g,id=w.id||(globe&&/^(Earth|Venus|Mars|Titan)$/.test(globe.name)?globe.name.toLowerCase():''),then=w.then;
  const low=isFinite(s.ground)?s.ground:0,up=low+Math.max(0,isFinite(s.altitude)?s.altitude:0),out=p.kind==='out',km=(out?low:up)/1000,kind=out?'below':'whole';
  if(p.kind==='none')return !then&&TRACES[id]?{kind:'none',basis:'probe',gases:[],traces:TRACES[id]}:null;
  // The air of another age, or of a planet nobody has flown to, is the model's: one mixture, and none is named where the model has none.
  if(then||w.set&&w.set!=='solar'||w.atlas&&!/^(earth|venus|mars|titan)$/.test(id)){
    let g=tidy(then?then.gases:w.gases);const giant=!g.length&&!then&&v.strata;if(giant&&giant.helium)g=tidy([['H₂',1-giant.helium-(giant.methane||0)],['He',giant.helium],['CH₄',giant.methane||0]]);
    return g.length&&!deep(s)?{kind,basis:'model',gases:g}:null;
  }
  if(id==='earth'){
    if(up>86000&&up<1e6){const [,n,o2,ar,he,o,h]=line(HIGH,up/1000);return {kind:'rest',basis:'standard',gases:tidy([['N₂',n],['O₂',o2],['Ar',ar],['He',he],['O',o],['H',h]])};}
    const H=window.GenesisThermometer,x=H&&H.summer?H.summer(v,s):0,at=out?low:up,c=H&&window.GenesisClimate&&isFinite(s.lat)?H.earth(s.lat,s.lon,x,12,low,at).c:15,water=isFinite(s.lat)?vapour(s.lat,s.lon,x,low,at,out?p.ground:p.pa,c):0;
    return {kind:out?'below':'air',basis:'climate',gases:tidy(water?add(EARTH,'H₂O',water):EARTH)};
  }
  let g=(w.gases||[]).map(([n,x])=>[plain(n),x]);if(!g.length||deep(s))return null;for(const [n,x] of MORE[id]||[])if(!g.some(q=>q[0]===n))g=add(g,n,x);
  if(id==='titan')g=add(g,'CH₄',line(TITAN,km)[1]);
  if(FROST[id])g=add(g,'CH₄',line(FROST[id],Math.log10(Math.max(1,p.pa)/1e5))[1]);
  const note=id==='venus'&&up>47000&&up<70000?'acid':id==='saturn'?'helium':undefined;
  return {kind:(id==='titan'||FROST[id])&&!out?'air':kind,basis:'probe',gases:tidy(g),note};
}
// Below the last clouds of a giant hydrogen is a liquid, and the scale of layers names what lies there (depths.js).
const deep=s=>!!s.dive&&/^(Жидкий|Горячий|Металлический) водород|дождь|мантия|углерод|ядро/.test(s.dive.layer||'');

// ---- words: two digits, one more near a hundred, where the last ones tell how much is left for the rest
function part(x){const p=100*x;if(p<.01)return T('следы');const n=p>99.9&&p<100?99.9:p>=90?+p.toFixed(1):+p.toPrecision(2);return n.toLocaleString(T.locale,{maximumSignificantDigits:4})+' %';}
const CSS=`.gases.row{display:block}.gases .bar-of{display:flex;gap:1px;height:7px;border-radius:4px;overflow:hidden;background:#0008;box-shadow:0 0 0 1px #ffffff38;margin-bottom:5px}.gases .bar-of i{flex:0 1 auto;min-width:0;background:var(--gas);transition:width .4s}
.gases .main{display:grid;grid-template-columns:minmax(0,1fr);font-size:13px;line-height:1.28}.gases .main span,.gases .all span{display:flex;justify-content:space-between;gap:6px;white-space:nowrap}.gases .main em,.gases .all em{font-style:normal;font-variant-numeric:tabular-nums}.gases .main u{text-decoration:none;min-width:0;overflow:hidden}
.gases .all{display:grid;gap:2px;margin:5px 0;font-size:14px;line-height:1.25;text-align:left}.gases .all span{gap:18px}.gases .all u{text-decoration:none}.gases .all u::before{content:"";display:inline-block;width:9px;height:9px;margin-right:7px;border-radius:50%;background:var(--gas)}.gases .all:empty,.gases .note:empty{display:none}
@media(max-width:820px),(max-height:680px){.gases .bar-of{height:6px;margin:2px 0 3px}.gases .main{font-size:12px;line-height:1.2}}@media(max-height:500px){.gases .main{display:none}.gases .bar-of{margin:4px 0 1px}}
@media(prefers-reduced-motion:reduce),(pointer:coarse){.gases .bar-of i{transition:none}}`;
let styled=false;
function list(parent){
  if(!styled){styled=true;const s=document.createElement('style');s.textContent=CSS;document.head.append(s);}
  const box=document.createElement('div');box.className='row gases';box.hidden=true;box.tabIndex=0;box.setAttribute('role','img');
  box.innerHTML='<div class="bar-of"></div><div class="main"></div><div class="says"><small class="what"></small><div class="all"></div><small class="note"></small><small class="from"></small></div>';parent.append(box);
  const [bar,main]=box.children,[what,all,note,from]=box.querySelector('.says').children;let drawn='',shown='';
  const row=(n,x,text)=>{const e=document.createElement('span'),a=document.createElement('u'),b=document.createElement('em');a.textContent=text;b.textContent=x;e.style.setProperty('--gas',HUE[n]||'#aab');e.append(a,b);return e;};
  return {box,words(){drawn='';},show(r){
    const off=!r;if(box.hidden!==off)box.hidden=off;if(off)return;
    const none=!r.gases.length,big=r.gases.filter((g,i)=>!i||g[1]>=.0005).slice(0,3),names=r.gases.map(([n,x])=>[n,part(x),T(NAME[n]||n)]),key=JSON.stringify([r.kind,r.basis,r.note,names,r.traces]);
    if(key===drawn)return;drawn=key;
    // One strip for every gas that can be seen, kept from one reading to the next: its width runs.
    const seen=r.gases.filter(g=>g[1]>=.004),order=seen.map(g=>g[0]).join();if(order!==shown){shown=order;bar.replaceChildren(...seen.map(([n])=>{const e=document.createElement('i');e.style.setProperty('--gas',HUE[n]||'#aab');return e;}));}
    seen.forEach(([,x],i)=>{bar.children[i].style.width=(100*x).toFixed(2)+'%';});
    if(none){const e=document.createElement('span');e.textContent=T('следы газов');main.replaceChildren(e);}
    else{main.replaceChildren(...names.slice(0,big.length).map(([n,x,t])=>row(n,x,t)));for(const [i,e] of [...main.children].entries()){const u=e.firstChild;if(u.scrollWidth>u.clientWidth+1)u.textContent=big[i][0];}}      // a name that finds no room is its formula
    what.textContent=T(KIND[r.kind]);all.replaceChildren(...(none?r.traces.map(n=>row(n,'',T(NAME[n]))):names.map(([n,x,t])=>row(n,x,t))));note.textContent=r.note?T(NOTE[r.note]):'';from.textContent=T(BASIS[r.basis]);
    box.setAttribute('aria-label',[T(KIND[r.kind])+': '+(none?r.traces.map(n=>T(NAME[n])):names.map(([,x,t])=>t+' '+x)).join(', '),note.textContent,from.textContent].filter(Boolean).join('. '));
  }};
}
const api={read,list,tidy,part,vapour,NAME,KIND,BASIS,NOTE};
if(typeof module!=='undefined')module.exports=api;
window.GenesisGases=api;
})();
