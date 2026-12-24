// The thermometer beside the scale of height: how warm it is where the camera is, on the way down to a world.
//
//   const t = GenesisThermometer.mount(parent, {view: () => view, world: () => world, idle: () => false}); t.words(); t.dispose();
//   GenesisThermometer.read(view, world)   // {c, kind, basis, range: [from, to]} or null
//
// `view` is GenesisOrbit, GenesisSolar or GenesisMoon; `world` {id, kind, minC, meanC, maxC, pressurePa, au, dayHours, locked}
// may be left out for a planet of the atlas, whose globe.json has the same numbers.
// Any other source, the AIVERSE engine above all, may answer state().temperature = {c, kind, basis} itself, with the
// words of KIND and BASIS below. Then nothing is worked out here.
//
// Where the numbers come from (docs/site.md, "Градусник"): the Earth's air is measured (climate.js, ERA5 1990-2019), for
// the place, the season, the hour and the height; the air of Venus, Mars and Titan follows what landers measured; bodies
// without air follow the height of the Sun between their measured extremes; planets of other stars have the model's map.
// Under water and inside the giants sea.js and dive.js know better, and their number is shown.
// The manometer (manometer.js) stands under it in the same block and is moved and hidden together with it.
// On the main screen it mounts itself and stands there only near a world; space.js mounts it for the descent of the atlas.
(function(){
'use strict';
const T=window.T||Object.assign(t=>t,{locale:'ru-RU'}),RAD=Math.PI/180,clamp=(x,a,b)=>Math.max(a,Math.min(b,x)),mix=(a,b,t)=>a+(b-a)*t;
const HERE=(typeof document!=='undefined'&&document.currentScript&&document.currentScript.src||'').replace(/[^/]*$/,'');
const KIND={air:'температура на этой высоте',near:'температура у поверхности',below:'внизу, у поверхности',ground:'поверхность под вами',whole:'в среднем по планете',water:'вода на этой глубине',cloud:'у верхушек облаков',gas:'газ на этой глубине',star:'поверхность звезды'};
const BASIS={climate:'в среднем за много лет',probe:'по измерениям зондов',extremes:'расчёт по измеренным крайним',mean:'измерено, среднее',model:'расчёт модели',distance:'оценка по расстоянию до Солнца',starward:'оценка по расстоянию до звезды',light:'по свету звезды'};
const latOf=d=>Math.asin(clamp(d[1]/Math.hypot(...d),-1,1))/RAD,lonOf=d=>Math.atan2(-d[2],d[0])/RAD;
const line=(P,x)=>{let i=0;while(i<P.length-2&&x>P[i+1][0])i++;const [a,b]=[P[i],P[i+1]];return mix(a[1],b[1],clamp((x-a[0])/(b[0]-a[0]),0,1));};

// ---- the air against height: kilometres above the mean ground, C
const AIR={
  earth:{top:100,p:[[20,-56.5],[32,-44.5],[47,-2.5],[51,-2.5],[71,-58.5],[85,-86],[91,-86],[100,-78]]},              // U.S. Standard Atmosphere 1976, over the measured 20 km
  venus:{top:100,p:[[-3,485],[0,462],[5,424],[10,385],[15,348],[20,307],[25,266],[30,224],[35,182],[40,144],[45,112],[50,75],[55,29],[60,-10],[65,-30],[70,-43],[80,-76],[90,-104],[100,-98]]},   // VIRA (Seiff et al. 1985)
  mars:{top:100,p:[[0,-46],[5,-55],[10,-62],[20,-79],[30,-94],[40,-105],[50,-116],[60,-125],[80,-133],[100,-135]]},   // Viking landers on their way down (Seiff & Kirk 1977), rounded
  titan:{top:500,p:[[0,-179.5],[5,-184],[10,-189],[20,-196],[30,-200],[44,-202.7],[60,-196],[80,-150],[100,-133],[150,-105],[200,-93],[250,-87],[300,-93],[400,-110],[490,-121],[500,-121]]}   // Huygens HASI (Fulchignoni et al. 2005), rounded
};
// Night before dawn and noon under the Sun at the equator, where the printed extremes belong to the poles, a volcano or warm cracks.
const DAY={mars:[-83,-8,-125],io:[-183,-143],europa:[-187,-141],enceladus:[-223,-188]};

// The Earth: mean, season and hour of a place on the grid of 1.5 degrees, zonal air above.
let sheet=null;
function climate(){
  const d=window.GenesisClimate;if(!d)return null;if(sheet)return sheet;const raw=d.planes.map((s,i)=>{const b=Uint8Array.from(atob(s),c=>c.charCodeAt(0)),a=i===4?b:new Int8Array(b.buffer);return Float32Array.from(a,x=>x*d.scale[i]);});
  return sheet={...d,raw};
}
function earth(lat,lon,x,hour,ground,up){              // x: the season, -1 December .. 1 June; ground and up in metres above the sea
  const d=climate();if(!d)return null;const [mean,season,c,s,z0,pm,ps,half]=d.raw;
  const u=((lon+180)/360*d.w%d.w+d.w)%d.w,v=(90-lat)/180*(d.h-1),i=Math.floor(u),j=Math.min(d.h-2,Math.floor(v)),fu=u-i,fv=v-j;
  const at=P=>mix(mix(P[j*d.w+i],P[j*d.w+(i+1)%d.w],fu),mix(P[(j+1)*d.w+i],P[(j+1)*d.w+(i+1)%d.w],fu),fv);
  const h=hour*15*RAD,low=Math.max(0,ground),near=at(mean)+at(season)*x+at(half)*(2*x*x-1)+at(c)*Math.cos(h)+at(s)*Math.sin(h)-6*(low-at(z0))/1000;
  const r=(90-lat)/180*(d.rows-1),k=Math.min(d.rows-2,Math.floor(r)),free=km=>{km=clamp(km,0,d.km-1);const q=Math.min(d.km-2,Math.floor(km)),one=(P,a)=>mix(P[a*d.km+q],P[a*d.km+q+1],km-q);return mix(one(pm,k)+one(ps,k)*x,one(pm,k+1)+one(ps,k+1)*x,r-k);};
  const km=Math.max(up,low)/1000,own=free(km)+(near-free(low/1000))*Math.exp(-(km-low/1000)/1.5);   // the ground's own warmth is gone a few kilometres up
  return {near,c:km<=20?own:mix(own,line(AIR.earth.p,km),clamp((km-20)/12,0,1))};
}
// Ground without air to speak of: between the night's cold and noon, by the height of the Sun; it cools through the night.
function bare(cold,hot,lat,dec,hour,floor){
  const K=273.15,mu=Math.sin(lat*RAD)*Math.sin(dec*RAD)+Math.cos(lat*RAD)*Math.cos(dec*RAD)*Math.cos((hour-12)*15*RAD),c=-Math.tan(clamp(lat,-89.9,89.9)*RAD)*Math.tan(dec*RAD),half=c>=1?0:c<=-1?12:Math.acos(c)/RAD/15;
  const gone=((hour-12-half)%24+24)%24,dark=24-2*half,after=half>0&&Math.abs(hour-12)<=half?Math.max(0,hour-12)/half:dark>0?Math.pow(clamp(1-gone/dark,0,1),2):0;
  const night=Math.max((cold+K)*Math.pow(Math.max(Math.cos((lat-dec)*RAD),.004),.25),(floor??-250)+K)*(1+.22*after),day=Math.pow(hot+K,4)-Math.pow(cold+K,4);
  return Math.pow(Math.pow(night,4)+day*Math.max(mu,0),.25)-K;
}
// The model's planet: its map of the warmest month, brought to the year's mean and then to this season and hour.
const maps=new WeakMap();
function warmth(v,g){
  if(maps.has(g))return maps.get(g);const im=v.pics&&v.pics.ground;if(!im||typeof document==='undefined')return null;let m=null;
  try{const w=256,h=128,c=document.createElement('canvas');c.width=w;c.height=h;const x=c.getContext('2d',{willReadFrequently:true});x.drawImage(im,0,0,w,h);const q=x.getImageData(0,0,w,h).data;m=field(Float32Array.from({length:w*h},(_,i)=>mix(g.warmC[0],g.warmC[1],q[i*4+1]/255)),w,h,g.surfaceC);}catch(e){}
  maps.set(g,m);return m;
}
function field(t,w,h,mean){let a=0,n=0;for(let y=0;y<h;y++){const k=Math.cos((.5-(y+.5)/h)*Math.PI);for(let x=0;x<w;x++){a+=t[y*w+x]*k;n+=k;}}return {t,w,h,over:Math.max(0,a/n-mean)};}
function sample(m,lat,lon){const u=(lon/360+.5)*m.w-.5,v=clamp((.5-lat/180)*m.h-.5,0,m.h-1),i=Math.floor(u),j=Math.min(m.h-2,Math.floor(v)),at=(x,y)=>m.t[y*m.w+((x%m.w)+m.w)%m.w];return mix(mix(at(i,j),at(i+1,j),u-i),mix(at(i,j+1),at(i+1,j+1),u-i),v-j);}
function computed(g,m,lat,lon,dec,hour,ground,up){
  const K=273.15,swing=m.over*2*Math.abs(Math.sin(lat*RAD)),lean=g.locked?0:Math.min(g.tiltDeg>90?180-g.tiltDeg:g.tiltDeg||0,90),x=lean>1?clamp(Math.sin(dec*RAD)/Math.sin(lean*RAD),-1,1)*Math.sign(lat):0;
  const beat=g.locked?0:clamp(5*Math.sqrt(101325/Math.max(g.pressurePa,100)*(g.dayHours||24)/24),0,40)*(ground<0?.1:1)*Math.max(0,Math.cos((lat-dec)*RAD));      // how far noon stands from midnight: thin air and a long day make it more
  const near=sample(m,lat,lon)-swing+swing*x+beat*Math.cos((hour-14)*15*RAD),skin=Math.min(near,278.5*Math.pow(g.star.fluxEarth*.7,.25)*.841-K);
  return {near,c:Math.max(skin,near-clamp(6.5*g.gravityG,0,10)*Math.max(0,up-Math.max(0,ground))/1000)};
}
const roof=g=>{const H=8.314*Math.max(60,g.surfaceC+223)/((g.air&&g.air.molarMg||29000)/1e6*g.gravityG*9.80665);return g.pressurePa>1?H*Math.log(g.pressurePa/.1)/1000:0;};   // where the air ends, km: a millionth of the Earth's pressure

// ---- one reading of a view
const dirOf=(la,lo)=>[Math.cos(la*RAD)*Math.cos(lo*RAD),Math.sin(la*RAD),-Math.cos(la*RAD)*Math.sin(lo*RAD)];
function part(v,q){const s=[v.stage,v.live,v].find(x=>x&&x.cam&&x.cam.dir&&(x.sunDir||x.sun));return s||(q.sun&&isFinite(q.sun.lat)?{cam:{dir:dirOf(q.lat,q.lon)},sunDir:dirOf(q.sun.lat,q.sun.lon)}:null);}      // the AIVERSE scene names the place under its star
function today(){const n=(Date.now()/864e5+2440587.5-2451545)%365.25;return n;}      // days since the 1st of January
// Beside a craft a view tells the way to the craft as its altitude; the height over the ground is `height` there.
const over=s=>s.craft&&isFinite(s.height)?{...s,altitude:s.height}:s;
function read(v,w,moon){
  if(!v)return null;const s=over(v.state()),own=s.temperature;if(own&&isFinite(own.c))return {range:[-100,60],...own};
  w=w||{};const st=moon||part(v,s),g=v.stage&&v.stage.g||v.g||w.g||null;const id=w.id||(g&&/^(Earth|Venus|Mars|Titan)$/.test(g.name)?g.name.toLowerCase():'');
  if(/^(belt|ring|craft)$/.test(w.kind||'')||v.live&&v.live===v.probe||s.rings||s.craft&&!isFinite(s.height))return null;
  if(w.then&&'meanC' in w.then&&w.then.meanC==null)return null;      // molten or not whole yet: the story has no number for it
  const k=w.then&&w.then.times||1,warmer=c=>(c+273.15)*k-273.15;      // another age of a body that has only its share of sunlight to go by (world/era.js)
  if(s.dive&&isFinite(s.dive.temperatureC)){const sea=s.dive.depthM!=null;if(sea||s.altitude<=0||s.dive.windMs!=null)return {c:sea?s.dive.temperatureC:warmer(s.dive.temperatureC),kind:sea?'water':s.altitude>0?'cloud':'gas',basis:sea?id==='earth'?'climate':'model':k===1&&/^measured/.test(s.dive.basis)?'probe':'model',range:sea?[-10,40]:[-250,50]};}
  if(w.kind==='star'||w.kind==='companion')return w.meanC==null?null:{c:w.meanC,kind:'star',basis:'light',range:[0,roomy(w.meanC*1.05)]};
  const giant=w.kind==='planet'&&w.radiusKm>20000&&!w.atlas;if(giant)return w.meanC==null?null:{c:warmer(w.meanC),kind:'cloud',basis:k===1?'mean':'model',range:[-250,50]};
  const d=st&&st.cam.dir,sun=st&&(st.sunDir||st.sun),lat=isFinite(s.lat)?s.lat:d?latOf(d):0,lon=isFinite(s.lon)?s.lon:d?lonOf(d):0,year=v.year&&isFinite(v.year.ls)?v.year:null;
  // The date tells the season wherever the view knows it: its star may stand higher only to show a place by daylight.
  const dec=year?Math.asin(Math.sin((year.tilt||0)*RAD)*Math.sin(year.ls*RAD))/RAD:sun?latOf(sun):0;
  let hour=12;if(sun){const back=window.GenesisDaytime&&id?window.GenesisDaytime.sense(w.id?w:{id}):1;hour=((12+back*(((lon-lonOf(sun)+540)%360+360)%360-180)/15)%24+24)%24;}
  const ground=isFinite(s.ground)?s.ground:0,up=ground+Math.max(0,isFinite(s.altitude)?s.altitude:0),high=up/1000,shift=w.shift||0,grown=c=>k===1?c+shift:warmer(c);
  const say=(near,c,top,basis,range)=>{const on=up-Math.max(ground,0)<100,out=high>top;return {c:grown(out||on?near:c),kind:out?'below':on?'near':'air',basis:shift?'model':basis,range};};
  // The ground of another age has a climate of its own: today's measured one belongs to other lands under other parallels.
  const old=v.climate;if(old&&old.warm&&!moon){
    if(!maps.has(old))maps.set(old,field(old.warm.t,old.warm.w,old.warm.h,old.g.surfaceC));const e=computed(old.g,maps.get(old),lat,lon,dec,hour,ground,up),out=high>roof(old.g);
    return {c:out||up-Math.max(ground,0)<100?e.near:e.c,kind:out?'below':up-Math.max(ground,0)<100?'near':'air',basis:'model',range:[-100,60]};
  }
  if(id==='earth'){
    const lean=clamp(Math.sin(dec*RAD)/Math.sin(23.44*RAD),-1,1),n=today(),wave=q=>-Math.cos((n-q+10)/365.25*2*Math.PI),lag=30,x=year?Math.sin(year.ls*RAD-lag/365.25*2*Math.PI):Math.abs(wave(0)-lean)<.03?wave(lag):lean*Math.cos(lag/365.25*2*Math.PI);   // the Sun of this very day tells spring from autumn, a chosen one does not
    const e=earth(lat,lon,x,hour,ground,up);return e&&say(e.near,e.c,AIR.earth.top,'climate',[-100,60]);
  }
  if(AIR[id]){
    const a=AIR[id],free=line(a.p,high);if(id!=='mars'){const near=line(a.p,Math.max(ground,-3000)/1000);return say(near,free,a.top,'probe',id==='venus'?[-150,500]:[-220,-60]);}
    const [cold,hot,floor]=DAY.mars,near=bare(cold,hot,lat,dec,(hour+23)%24,floor),far=Math.max(0,up-ground)/1000;return say(near,free+(near-line(a.p,ground/1000))*Math.exp(-far/6),a.top,far<.1||high>a.top?'extremes':'probe',[-150,30]);
  }
  if(g&&g.warmC&&(!w.id||w.atlas)){
    if(g.pressurePa<100||g.climate==='airless'&&!g.air)return {c:g.surfaceC+shift,kind:'ground',basis:'model',range:around(g.surfaceC-60,g.surfaceC+60)};
    const m=warmth(v.stage&&v.stage.g?v.stage:v.g?v:w,g);if(!m)return null;const e=computed(g,m,lat,lon,dec,hour,ground,up),skin=278.5*Math.pow(g.star.fluxEarth*.7,.25)*.841-273.15;
    return say(e.near,e.c,roof(g),'model',around(Math.min(g.warmC[0],skin),g.warmC[1]+10));
  }
  if(w.meanC!=null){
    const [cold,hot]=DAY[id]||[w.minC,w.maxC];if(cold==null||hot-cold<4)return {c:warmer(w.meanC),kind:'ground',basis:k===1?'mean':'model',range:around(warmer(w.meanC)-40,warmer(w.meanC)+40)};
    return {c:warmer(bare(cold,hot,lat,dec,hour)),kind:'ground',basis:k===1?'extremes':'model',range:around(Math.max(-273,warmer(cold)-20),warmer(hot))};
  }
  if(w.au>0){const c=warmer(273/Math.sqrt(w.au)-273.15);return {c,kind:'ground',basis:w.set&&w.set!=='solar'?'starward':'distance',about:true,range:around(c-40,c+40)};}
  return null;
}
const around=(a,b)=>{const q=step(b-a);return [Math.max(-273,Math.floor(a/q)*q),Math.ceil(b/q)*q];};
const step=d=>{for(let p=10;;p*=10)for(const k of [1,2,5])if(d/(k*p)<=6)return k*p;};      // four to seven marks, however hot
const roomy=c=>{const q=step(c*1.2);return Math.ceil(c/q)*q;};
function widen(r,c){let [a,b]=r;if(c>b)b=[100,200,500,1000,2000,6000,20000,50000].find(x=>x>=c)||roomy(c);if(c<a)a=Math.max(-273,Math.floor(c/50)*50);return [a,b];}
function marks([a,b]){const q=step(b-a),out=[];for(let x=Math.ceil(a/q)*q;x<=b;x+=q)out.push(x+0);return out;}
// Blue below freezing, white near it, warm above: the same colour for the same warmth on every world.
const HUE=[[-250,[96,92,214]],[-120,[84,128,240]],[-30,[104,186,255]],[0,[190,232,255]],[15,[255,226,150]],[35,[255,160,72]],[100,[255,96,56]],[600,[255,70,44]],[2000,[255,190,120]],[5500,[255,240,214]],[10000,[206,222,255]],[30000,[160,190,255]]];
const colour=c=>`rgb(${[0,1,2].map(i=>Math.round(line(HUE.map(h=>[h[0],h[1][i]]),c))).join()})`;

const CSS=`.thermo{position:absolute;z-index:3;right:calc(var(--edge,24px) + 142px);top:50%;transform:translateY(-56%);height:min(36vh,330px);width:20px;color:#f3f6fb;opacity:0;visibility:hidden;transition:opacity .4s,visibility 0s .4s;pointer-events:none;text-shadow:0 0 2px #000,0 0 4px #000c,0 0 9px #000c}
.thermo.on{opacity:1;visibility:visible;transition:opacity .4s}
.thermo .pane{position:absolute;--glass-r:20px;left:-12px;right:-54px;top:-16px;bottom:-16px}
.thermo .tube{position:absolute;left:5px;width:10px;top:0;bottom:16px;border-radius:9px 9px 0 0;border:1.5px solid #ffffffb0;border-bottom:0;background:#0008;overflow:hidden}
.thermo .bulb{position:absolute;left:-2px;bottom:-4px;width:24px;height:24px;box-sizing:border-box;border-radius:50%;border:1.5px solid #ffffffb0;background:radial-gradient(circle at 35% 32%,#fff9 0 12%,transparent 34%),var(--heat);transition:background-color .4s}
.thermo .tube i{position:absolute;left:1.5px;right:1.5px;bottom:-2px;height:calc(var(--at)*100% + 2px);background:var(--heat);border-radius:3px 3px 0 0;transition:height .35s,background-color .4s}
.thermo .marks{position:absolute;left:19px;top:0;bottom:22px}.thermo .marks span{position:absolute;left:0;transform:translateY(50%);padding-left:12px;font-size:12px;line-height:1;color:#dbe3f3;white-space:nowrap;font-variant-numeric:tabular-nums}
.thermo .marks span::before{content:"";position:absolute;left:0;top:50%;width:5px;height:1px;background:#ffffffd0;box-shadow:0 0 2px #000}.thermo.long .marks span{font-size:10.5px;padding-left:9px}.thermo .marks .ice{color:#fff;font-weight:600}.thermo .marks .ice::before{width:6px;height:2px;margin-top:-1px}
.thermo .says{position:absolute;right:42px;bottom:calc(22px + (100% - 22px)*var(--at));transform:translateY(50%);width:max-content;max-width:150px;text-align:right;transition:bottom .35s}
.thermo b{display:block;font-size:26px;font-weight:600;line-height:1.1;height:1.1em;white-space:nowrap;font-variant-numeric:tabular-nums}.thermo small{display:block;font-size:14px;line-height:1.25}.thermo .from{font-size:12px;color:#e6ebf6;margin-top:2px}
.thermo.alone{position:fixed;z-index:61;right:62px;top:auto;bottom:calc(50% + 8px);transform:none;height:min(30vh,260px)}
@media(max-width:820px){.thermo:not(.alone) .pane{display:none}.thermo .says{right:31px}.thermo{right:112px;top:29svh;height:19svh}.thermo b{font-size:20px}.thermo small{font-size:12px}.thermo .from{font-size:11px}.thermo .says{max-width:112px}.thermo .marks span:nth-child(even):not(.ice){display:none}.thermo.alone{right:56px;top:auto;height:22vh}}
@media(prefers-reduced-motion:reduce){.thermo,.thermo *{transition:none!important}}
@media(pointer:coarse){.thermo *{transition:none!important}.thermo :is(.says,.tube i){will-change:transform}}   /* a phone: a slide between two values would paint in every frame */`;
let styled=false,asked=null;
const learn=()=>asked=asked||(window.GenesisClimate?Promise.resolve():new Promise((ok,no)=>{const s=document.createElement('script');s.src=HERE+'climate.js'+(window.GENESIS_V||'');s.onload=ok;s.onerror=()=>{asked=null;no(new Error('climate.js'));};document.head.append(s);}));
function mount(parent,o){
  if(!styled){styled=true;const s=document.createElement('style');s.textContent=CSS;document.head.append(s);}
  const box=document.createElement('div');box.className='thermo'+(o.alone?' alone':'');box.setAttribute('role','img');box.setAttribute('aria-hidden','true');
  box.innerHTML='<div class="pane glass"></div><div class="tube"><i></i></div><div class="bulb"></div><div class="marks"></div><div class="says"><b></b><small></small><small class="from"></small></div>';parent.append(box);
  const [num,what,from]=box.querySelectorAll('.says>*'),scale=box.querySelector('.marks');let on=false,drawn='',ruled='',failed=0,heat='',stood='';const mano=window.GenesisManometer&&window.GenesisManometer.dial(box);
  const show=x=>{if(x===on)return;on=x;box.classList.toggle('on',x);box.setAttribute('aria-hidden',!x);};
  const name=()=>{const s=[heat,mano&&mano.label].filter(Boolean).join('. ');if(box.getAttribute('aria-label')!==s)box.setAttribute('aria-label',s);};
  function look(){
    if(document.hidden)return;const v=o.idle&&o.idle()?null:o.view();if(!v){show(false);return;}
    const w=o.world&&o.world();let r=null,p=null;try{r=read(v,w,o.moon&&o.moon(v));}catch(e){}try{p=mano&&window.GenesisManometer.read(v,w);}catch(e){}      // between two worlds a view has no state yet
    if(w&&w.calculated&&r&&r.kind==='ground'&&r.basis==='mean')r.kind='whole';
    if(w&&w.calculated)for(const x of [r,p])if(x)x.basis='model';      // a world somebody has put together: nothing there is measured
    if(mano)mano.show(p);box.classList.toggle('mute',!r);box.classList.toggle('both',!!(p&&r));
    if(!r){const g=v.stage&&v.stage.g||v.g;if((w&&w.id==='earth'||g&&g.name==='Earth')&&!window.GenesisClimate&&Date.now()>failed)learn().catch(()=>{failed=Date.now()+20000;});heat='';name();show(!!p);return;}
    const c=Math.round(r.c/(r.about?5:1))*(r.about?5:1),R=widen(r.range,r.c),text=(r.about?'≈ ':'')+c.toLocaleString(T.locale).replace('-','\u2212')+' °C',kind=T(KIND[r.kind]),basis=T(BASIS[r.basis]),key=[text,kind,basis].join('|'),rule=R.join();
    if(rule!==ruled){ruled=rule;box.classList.toggle('long',R[1]>=1e5);scale.replaceChildren(...marks(R).map(x=>{const e=document.createElement('span');e.textContent=x.toLocaleString(T.locale).replace('-','\u2212');e.style.bottom=100*(x-R[0])/(R[1]-R[0])+'%';if(!x)e.className='ice';return e;}));drawn='';}
    if(key!==drawn){drawn=key;num.textContent=text;what.textContent=kind;from.textContent=basis;box.style.setProperty('--heat',colour(r.c));heat=T('Температура')+': '+text+', '+kind+', '+basis;}
    const at=clamp((r.c-R[0])/(R[1]-R[0]),0,1).toFixed(3);if(at!==stood)box.style.setProperty('--at',stood=at);      // between two degrees too, or it goes by jumps
    name();show(true);
  }
  const beat=setInterval(look,matchMedia('(pointer:coarse)').matches?250:150);
  return {box,look,words(){drawn=ruled='';if(mano)mano.words();look();},dispose(){clearInterval(beat);box.remove();}};
}
const api={mount,read,earth,bare,computed,field,line,widen,marks,AIR,KIND,BASIS};
if(typeof module!=='undefined')module.exports=api;
window.GenesisThermometer=api;
const top=typeof document!=='undefined'&&document.querySelector('.explore#top');
if(top){let world=null,shift=0,then=null,moon=null;const lent={};const E=()=>window.GENESIS_EXPLORE,sky=top.querySelector('#sky');
  // The demo of the Moon keeps its Sun in its own page; daytime.js reads it.
  const lunar=v=>{if(!v.canvas||!v.canvas.dataset||!v.canvas.dataset.solarMinutes||!window.GenesisDaytime)return null;if(!moon||moon.m!==v)moon=window.GenesisDaytime.lunar(v);return moon.stage;};
  const far=w=>{if(w.au>0||!w.parent)return w.au;const h=E().worlds.find(x=>x.id===w.parent);return h&&h.au;};
  // A scene that keeps the maps of a computed planet to itself: its globe.json and warm month are read here.
  const maps=w=>{const v=E().view;if(!w.atlas||!w.maps||v.stage&&v.stage.g||v.g)return null;let q=lent[w.id];if(!q){q=lent[w.id]={};fetch(w.maps+'globe.json').then(r=>r.json()).then(g=>{const im=new Image();im.onload=()=>{q.pics={ground:im};q.g=g;};im.src=w.maps+'ground.jpg';}).catch(()=>{});}return q;};
  const t=api.site=mount(top,{view:()=>E()&&E().view,moon:lunar,idle:()=>!world||!top.classList.contains('near')||!sky.classList.contains('on')||!!(E()&&E().flight&&E().flight.flying),world:()=>({...world,au:far(world),shift,then,...maps(world)})});
  addEventListener('genesis:leave',()=>{world=null;shift=0;then=null;});addEventListener('genesis:land',e=>{world=e.detail.world;shift=0;then=null;});
  addEventListener('genesis:world',e=>{const d=e.detail;then=d||null;shift=world&&d&&d.meanC!=null&&world.meanC!=null?d.meanC-world.meanC:0;});   // the slider of evolution: another age, warmer or colder as a whole
  if(T.onchange)T.onchange(()=>t.words());}
})();
