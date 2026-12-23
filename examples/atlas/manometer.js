// The manometer under the thermometer: how hard the air, the water or the gas presses where the camera is.
//
//   GenesisManometer.read(view, world)     // {pa, kind, basis, ground}: pressure here and at the surface, Pa; null where there is nothing to say
//   const m = GenesisManometer.dial(box); m.show(reading); m.words(); m.label      // thermometer.js mounts it and moves it
//
// `view` and `world` are those of thermometer.js. Any viewer may answer state().pressure = {pa, kind, basis, ground} itself, with the words
// of BASIS below, and state().dive.pressurePa under water and inside a giant is believed.
//
// Where the numbers come from (docs/site.md, "Манометр"): the pressure at the surface is measured (bodies.json) or the model's (globe.json);
// above it the weight of the air is summed up through the temperatures the thermometer uses, with the body's own gravity.
// The scale is a logarithm and the same for every world: the Earth at sea level is on top, a vacuum on the left stop, 10 000 atmospheres on the right one.
(function(){
'use strict';
const T=window.T||Object.assign((t,v)=>t.replace(/\{(\w+)\}/g,(m,k)=>v&&k in v?v[k]:m),{locale:'ru-RU'}),ATM=101325,VOID=.1,clamp=(x,a,b)=>Math.max(a,Math.min(b,x));
const BASIS={climate:'в среднем за много лет',probe:'по измерениям зондов',mean:'измерено, среднее',column:'расчёт по измеренному у поверхности',depth:'расчёт по глубине',model:'расчёт модели',weight:'оценка по силе тяжести'};
const KIND={air:'',near:'',water:'',gas:'',out:'выше атмосферы',none:'атмосферы здесь нет'};
const HAS_GROUND=/^(planet|moon|dwarf|asteroid|comet)$/,MOLAR={'H₂':2.016,He:4.003,'CH₄':16.04,'H₂O':18.02,Ne:20.18,'N₂':28.01,CO:28.01,'O₂':32,Ar:39.95,'CO₂':44.01,'SO₂':64.07};

// Temperature against kilometres above the mean ground, where thermometer.js has none or starts too high; molar mass, g/mol.
const AIR={earth:{m:28.96,p:[[0,15],[11,-56.5]]},venus:{m:43.45},mars:{m:43.34},titan:{m:27.8},
  pluto:{m:28,p:[[0,-234],[4,-223],[25,-166],[60,-175],[200,-203]]}};                                     // New Horizons (Gladstone et al. 2016), rounded
const line=(P,x)=>{let i=0;while(i<P.length-2&&x>P[i+1][0])i++;const [a,b]=[P[i],P[i+1]];return a[1]+(b[1]-a[1])*clamp((x-a[0])/(b[0]-a[0]),0,1);};

// The pressure `km` above (below, if negative) the level where it is `p0`: heat(km) in kelvins, m in g/mol, g in m/s2 at that level, R in km.
function column(p0,km,heat,m,g,R){
  if(!(p0>0))return 0;const step=clamp(Math.abs(km)/200,.25,5),n=Math.max(1,Math.ceil(Math.abs(km)/step)),d=km/n,most=Math.log(p0/VOID);let sum=0;
  for(let i=0;i<n;i++){const z=(i+.5)*d;sum+=m*g*Math.pow(R/(R+z),2)/(8.314*Math.max(20,heat(z)))*d;if(sum>most)return 0;}      // m in g/mol and d in km: the thousands cancel
  return p0*Math.exp(-sum);
}
const molar=gases=>{let a=0,n=0;for(const [k,x] of gases||[])if(MOLAR[k]&&x>0){a+=MOLAR[k]*x;n+=x;}return n>.3?a/n:29;};

// What the air of a world is made of: {p0, heat, m, g, R, basis, base}; `basis` up in the air, `base` at the ground.
function sky(w,g,s){
  const K=273.15,H=window.GenesisThermometer,id=w.id||(g&&/^(Earth|Venus|Mars|Titan)$/.test(g.name)?g.name.toLowerCase():''),then=w.then,known=AIR[id],shift=w.shift||0,p0=then?then.pressurePa:g?g.pressurePa:w.pressurePa;
  const gravity=(w.gravity||g&&g.gravityG||1)*9.80665,R=w.radiusKm||g&&g.radiusKm||6371,m=then&&then.gases?molar(then.gases):known?known.m:g&&g.air&&g.air.molarMg?g.air.molarMg/1000:molar(w.gases);
  if(p0==null)return {p0,g:gravity};
  if(known){
    const rows=(known.p||[]).concat(H&&H.AIR[id]?H.AIR[id].p:[]),place=id==='earth'&&H&&window.GenesisClimate&&isFinite(s.lat);
    const heat=z=>K+shift+(place&&z<80?H.earth(s.lat,s.lon,0,12,0,z*1000).c:line(rows,z));      // over the Earth the warm air of the tropics is a taller column than the cold air of the poles
    return {p0,heat,m,g:gravity,R,basis:then?'model':id==='earth'?'climate':'probe',base:then?'model':id==='earth'?'climate':'mean'};
  }
  if(g&&g.star){const skin=278.5*Math.pow(g.star.fluxEarth*.7,.25)*.841,near=g.surfaceC+shift+K,lapse=clamp(6.5*gravity/9.80665,0,10);return {p0,heat:z=>Math.max(Math.min(skin,near),near-lapse*Math.max(0,z)),m,g:gravity,R,basis:'model',base:'model'};}
  const warm=(w.meanC??-20)+K+shift,far=w.atlas||then?'model':0;return {p0,heat:()=>warm,m,g:gravity,R,basis:far||'column',base:far||'mean'};
}
function read(v,w){
  if(!v)return null;const q=v.state(),s=q.craft&&isFinite(q.height)?{...q,altitude:q.height}:q,own=s.pressure;      // beside a craft `altitude` is the way to the craft
  if(own&&isFinite(own.pa))return own;w=w||{};
  if(s.rings||s.craft&&!isFinite(s.height)||v.live&&v.live===v.probe||w.kind&&!HAS_GROUND.test(w.kind))return null;
  const g=w.id&&!w.atlas?null:v.stage&&v.stage.g||v.g||w.g||null;if(!g&&!w.id)return null;const a=sky(w,g,s),d=s.dive;
  if(d&&isFinite(d.pressurePa))return d.depthM!=null?{pa:d.pressurePa,kind:'water',basis:'depth',ground:a.p0||0}:{pa:d.pressurePa,kind:'gas',basis:/^measured/.test(d.basis)?'probe':'model',ground:0};
  if(a.p0==null)return w.then?null:a.g<1.5*9.80665*.1||!(w.radiusKm>1500)?{pa:0,kind:'none',basis:'weight',ground:0}:null;       // too light to hold air: nobody measured, and nobody needs to
  if(a.p0<VOID)return {pa:a.p0,kind:'none',basis:a.base,ground:0};
  const giant=w.kind==='planet'&&w.radiusKm>20000&&!w.atlas,low=isFinite(s.ground)?s.ground:0,up=low+Math.max(0,isFinite(s.altitude)?s.altitude:0),at=m=>column(a.p0,m/1000,a.heat,a.m,a.g,a.R),pa=up>4e6?0:at(up);
  if(pa<VOID)return {pa:0,kind:'out',basis:a.basis,ground:at(low)};
  const near=up-Math.max(low,0)<100;return {pa,kind:giant?'gas':near?'near':'air',basis:near&&Math.abs(low)<100?a.base:a.basis,ground:at(low)};
}

// ---- words: atmospheres down to a hundredth, pascals below; beside them how many times that is more or less than at home
const two=x=>{const q=Math.pow(10,Math.floor(Math.log10(x))-1);return Math.round(x/q)*q;},say=x=>x>=1e6?x.toLocaleString(T.locale,{notation:'compact',maximumSignificantDigits:2}):x.toLocaleString(T.locale,{maximumSignificantDigits:4});
const amount=pa=>pa<VOID?T('вакуум'):pa<ATM/100?say(two(pa))+' '+T('Па'):say(two(pa/ATM))+' '+T('атм');
function times(pa){
  const r=pa/ATM;if(r>.95&&r<1.05)return T('как на Земле у моря');const n=two(r>1?r:1/r),few=n%1>1e-6||n%10>=2&&n%10<=4&&(n%100<12||n%100>14);
  return T(r>1?'{n} больше, чем на Земле у моря':'{n} меньше, чем на Земле у моря',{n:T(few?'в {n} раза':'в {n} раз',{n:say(+n.toPrecision(2))}),x:say(+n.toPrecision(2))});
}

// ---- the dial: 270 degrees, the logarithm of atmospheres, 1 on top
const wide=pa=>pa>1.05e4*ATM,turn=(pa,big)=>{const x=pa>0?Math.log10(pa/ATM):-9;return clamp(x<0?x*33.75:x*(big?16.875:33.75),-135,135);};
const HUE=[[-135,[104,128,214]],[-60,[104,186,255]],[0,[150,232,170]],[45,[255,206,96]],[90,[255,136,64]],[135,[255,84,60]]];
const colour=a=>`rgb(${[0,1,2].map(i=>Math.round(line(HUE.map(h=>[h[0],h[1][i]]),a))).join()})`;
const spot=(a,r)=>[(r*Math.sin(a*Math.PI/180)).toFixed(2),(-r*Math.cos(a*Math.PI/180)).toFixed(2)],ARC=`M${spot(-135,41)}A41 41 0 1 1 ${spot(135,41)}`;
const CSS=`.mano{position:absolute;right:-54px;top:calc(100% + 26px);width:112px;height:112px;transition:opacity .4s}.mano[hidden]{display:none}.mano .face{position:absolute;inset:0;--glass-r:50%}
.mano svg{position:absolute;inset:0;width:100%;height:100%;overflow:visible}.mano path{fill:none;stroke-width:5;stroke-linecap:round}.mano .way{stroke:#0007}.mano .below{stroke:#ffffff5c;transition:stroke-dasharray .35s}.mano .here{stroke:var(--press);transition:stroke-dasharray .35s,stroke .4s}
.mano line{stroke:#ffffffd0;stroke-width:1.2}.mano line.home{stroke:#fff;stroke-width:2.4}.mano text{fill:#e6ebf6;font-size:10.5px;text-anchor:middle;dominant-baseline:central;font-variant-numeric:tabular-nums}.mano text.home{fill:#fff;font-weight:600;font-size:12px}
.mano .hand{transition:transform .35s}.mano .hand path{fill:#fff;stroke:none;filter:drop-shadow(0 1px 2px #000a)}.mano circle{fill:#fff}
.thermo .mano .says{right:calc(100% + 10px);bottom:auto;top:50%;transform:translateY(-50%);transition:none}
/* The lines keep room for the longest comparison: a new number does not move them. */
.mano .what{display:grid}.mano .what>*{grid-area:1/1}.mano .what i{visibility:hidden;font-style:normal}
.thermo.mute>:not(.mano){display:none}
.thermo.alone .mano{width:96px;height:96px}
/* Both together are as tall as the scale of height beside them: under it stand the height and the line about details. */
.explore:not(.pilot) .thermo.both{height:calc(min(36vh,330px) - 124px);min-height:96px;transform:translateY(calc(-56% - 69px))}
@media(max-width:820px),(max-height:500px){.mano,.thermo.alone .mano{width:84px;height:84px;right:-50px;top:calc(100% + 12px)}.mano text:not(.home,.end){display:none}.mano text{font-size:12px}.mano text.home{font-size:14px}}
@media(max-width:820px){.thermo .mano .says{max-width:128px}}
@media(max-width:820px){.explore:not(.pilot) .thermo.both{transform:none;top:calc(29svh - 88px);height:calc(19svh - 62px);min-height:84px}}
@media(max-width:820px) and (min-height:501px){.explore.pilot .thermo.both{top:calc(138px + var(--top));height:clamp(60px,20vh - 70px,120px)}}
@media(prefers-reduced-motion:reduce){.mano,.mano *{transition:none!important}}`;
let styled=false;
function dial(parent){
  if(!styled){styled=true;const s=document.createElement('style');s.textContent=CSS;document.head.append(s);}
  let ticks='';for(let x=-4;x<=4;x++){const a=x*33.75;ticks+=`<line ${x?'':'class="home" '}x1="${spot(a,x?36:35)[0]}" y1="${spot(a,x?36:35)[1]}" x2="${spot(a,x%2?33.5:31)[0]}" y2="${spot(a,x%2?33.5:31)[1]}"/>`;}
  const box=document.createElement('div');box.className='mano';box.hidden=true;
  box.innerHTML=`<div class="face glass"></div><svg viewBox="-50 -50 100 100"><path class="way" d="${ARC}"/><path class="below" d="${ARC}" pathLength="270"/><path class="here" d="${ARC}" pathLength="270"/>${ticks}<text class="end"></text><text></text><text class="home"></text><text></text><text class="end"></text><g class="hand"><path d="M-2.6 6L-.7 -34L.7 -34L2.6 6Z"/></g><circle r="4.2"/></svg><div class="says"><b></b><small class="what"></small><small class="from"></small></div>`;
  [-135,-67.5,0,67.5,135].forEach((a,i)=>{const t=box.querySelectorAll('text')[i],end=Math.abs(a)>100,[x,y]=end?[Math.sign(a)*15,28]:spot(a,i===2?22:21);t.setAttribute('x',x);t.setAttribute('y',y);});
  parent.append(box);const [num,what,from]=box.querySelectorAll('.says>*'),hand=box.querySelector('.hand'),here=box.querySelector('.here'),below=box.querySelector('.below'),names=box.querySelectorAll('text');let drawn='',ruled='',moved='';
  const arc=(e,a)=>{const n=a+135;e.style.strokeDasharray=n>.5?n.toFixed(2)+' 400':'0 400';e.style.opacity=n>.5?1:0;};
  const m={box,label:'',words(){drawn=ruled='';},show(r){
    const off=!r;if(box.hidden!==off)box.hidden=off;if(off){m.label='';return;}
    const big=wide(r.pa),a=turn(r.pa<VOID?0:r.pa,big),way=turn(r.ground>=VOID?r.ground:0,big),none=r.pa<VOID,text=amount(r.pa),second=none?T(KIND[r.kind]||KIND.none):times(r.pa),basis=T(BASIS[r.basis]),key=[text,second,basis].join('|'),rule=String(big);
    if(rule!==ruled){ruled=rule;const ten=big?['0',.01,1,'10⁴','10⁸']:['0',.01,1,100,'10⁴'];names.forEach((t,i)=>{t.textContent=typeof ten[i]==='number'?ten[i].toLocaleString(T.locale):ten[i];});}
    if(key!==drawn){drawn=key;num.textContent=text;what.replaceChildren(...[second,...(none?[]:[1.3,2,33,1e3,2e4,1/1.3,1/2,1/33,1e-3,1/2e4,1/2e5,1/9e5].map(x=>times(x*ATM)))].map((t,i)=>{const e=document.createElement(i?'i':'span');if(i)e.setAttribute('aria-hidden',true);e.textContent=t;return e;}));from.textContent=basis;m.label=T('Давление')+': '+text+', '+second+', '+basis;}
    const at=[a.toFixed(1),way.toFixed(1)].join();if(at!==moved){moved=at;hand.style.transform=`rotate(${a.toFixed(1)}deg)`;arc(here,a);arc(below,way);box.style.setProperty('--press',colour(a));}
  }};return m;
}
const api={read,column,molar,dial,amount,times,turn,wide,AIR,BASIS,KIND,ATM};
if(typeof module!=='undefined')module.exports=api;
window.GenesisManometer=api;
})();
