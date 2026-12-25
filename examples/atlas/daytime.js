// Local time on the globe: what hour it is under the camera, how long the day is, and a slider that turns it.
//
//   const clock = GenesisDaytime.mount(parent, {view: () => view});   // view: GenesisOrbit or GenesisSolar
//   clock.show({id, dayHours, locked, periodDays, parent, pressurePa, set}); clock.hide();
//
// The hour is the local solar time in the middle of the view: noon is when the star stands highest, a local hour is
// 1/24 of the day. The slider moves the star over the planet; day and night follow from the latitude and from where
// the star stands, so the words always agree with the picture. A planet that always turns one side to its star has no
// time of day: there the same slider carries the camera from the night side to the day side.
// Time goes on by itself at its true speed, seconds and all, from the hour of now or from the one somebody chose; the buttons make it faster.
// A local second is 1/86400 of the local day, so on a slow planet it lasts longer than ours; the time left to sunset is in true seconds everywhere.
// The star is moved in steps nobody sees (REST), between them the panel counts on: a picture that stands may rest.
// The AIVERSE scene (`pace`) moves its date instead of the star: moons and planets go round, all of them turn, phases and eclipses agree with the hour.
// The camera then hangs among the stars and the ground runs under it, so the clock stays with the place it was over when the speed was chosen.
// Over a star the panel is the date and the speeds alone: the planets go round.
// A viewer that knows the time of the year (`year`, `season(ls)` of the AIVERSE scene) gets a second slider under the first: the
// whole year from side to side, in months on the Earth, in seasons of the hemisphere in view elsewhere.
// On the main screen the panel mounts itself and listens to genesis:land and genesis:leave.
(function(){
'use strict';
const T=window.T||Object.assign((t,v)=>t.replace(/\{(\w+)\}/g,(m,k)=>v&&k in v?v[k]:m),{num:(x,d=0)=>x.toLocaleString('ru-RU',{maximumFractionDigits:d}),locale:'ru-RU'});
const RAD=Math.PI/180,clamp=(x,a,b)=>Math.max(a,Math.min(b,x)),wrap=x=>((x+540)%360+360)%360-180,day24=h=>((h%24)+24)%24;
const latOf=d=>Math.asin(clamp(d[1]/Math.hypot(...d),-1,1))/RAD,lonOf=d=>Math.atan2(-d[2],d[0])/RAD;
const dirOf=(la,lo)=>[Math.cos(la*RAD)*Math.cos(lo*RAD),Math.sin(la*RAD),-Math.cos(la*RAD)*Math.sin(lo*RAD)];
const REST=60;                                  // seconds between two steps of the star at true speed, seen from orbit
// How many times faster than in truth: true time, then the fastest ones at which a day still lasts 20 seconds. Round a planet with moons, seen from orbit, 4: they go slower than it turns.
const RATES=[60,600,3600,21600,86400],ratesOf=(hours,least=20)=>[1,...RATES.filter(r=>(hours||24)*3600/r>=least).slice(-3)];
// Over a star: the fastest ones at which its nearest planet still takes a second and a half to go round.
const YEARS=[60,600,3600,21600,86400,864e3,2592e3],turnsOf=days=>[1,...YEARS.filter(r=>days*86400/r>=1.5).slice(-3)];

// Which way the star crosses the sky of the map: east to west (1), or west to east where the planet turns backwards.
const sense=w=>/^(venus|uranus|triton)$/.test(w.id)||w.parent==='uranus'?-1:1;
// Hours of light at a latitude with the star over `dec`: 0 in the polar night, 24 in the polar day.
function light(lat,dec){const c=-Math.tan(clamp(lat,-89.9,89.9)*RAD)*Math.tan(dec*RAD);return c>=1?0:c<=-1?24:Math.acos(c)/RAD/7.5;}
const hourAt=(lon,sun,s)=>day24(12+s*wrap(lon-sun)/15),sunAt=(lon,hour,s)=>wrap(lon-s*(hour-12)*15);
// The point of the Earth under the Sun at a moment, to about 0.02 degrees (Astronomical Almanac, low precision).
function overEarth(ms){
  const n=ms/864e5+2440587.5-2451545,g=(357.528+.9856003*n)*RAD,L=280.46+.9856474*n,l=(L+1.915*Math.sin(g)+.02*Math.sin(2*g))*RAD,e=(23.439-4e-7*n)*RAD;
  const ra=Math.atan2(Math.cos(e)*Math.sin(l),Math.cos(l))/RAD;return dirOf(Math.asin(Math.sin(e)*Math.sin(l))/RAD,wrap(ra-(280.46062+360.98564737*n)));
}
// How far from the equator the star can stand: the tilt of the axis; a moon leans with its planet.
function lean(w,bodies){
  if(w.id==='moon')return 1.54;const of=id=>{const b=bodies&&bodies.get(id),t=b&&b.facts&&b.facts.tiltDeg;return t==null?null:t>90?180-t:t;};
  const own=of(w.id),host=w.parent&&of(w.parent);if(own==null&&host==null)return 23.44;return Math.min(90,(own||0)+(host||0));
}
const span=(hours,short)=>lasts(hours,short).replace(/ /g,'\u00a0');   // a number stays with its unit
function lasts(hours,short){                     // a length of time in the units of the Earth
  const m=Math.round(hours*60);if(m<60)return T('{m} мин',{m});
  if(hours<48){const h=Math.floor(m/60),r=m%60;return r?T('{h} ч {m} мин',{h,m:r}):T('{h} ч',{h});}
  return T(short?'{d} сут.':'{d} земных суток',{d:T.num(hours/24,hours<2400?1:0)});
}
const two=x=>String(x).padStart(2,'0'),clockOf=s=>two(s/3600|0)+':'+two((s/60|0)%60)+':'+two(s%60),face=h=>clockOf(Math.floor(day24(h)*3600+1e-4)%86400);
function counted(hours){                        // a length of time to its last second: what is left runs in true seconds
  const s=Math.max(0,Math.floor(hours*3600+1e-4)),h=s/3600|0,m=(s/60|0)%60;
  return (h>=48?T('{d} сут. {t}',{d:h/24|0,t:clockOf(s%86400)}):h?T('{h} ч {m} мин {s} с',{h,m:two(m),s:two(s%60)}):T('{m} мин {s} с',{m,s:two(s%60)})).replace(/ /g,'\u00a0');
}

// The year. ls: longitude of the star, 0 the northern spring, 90 summer. The Earth's strip begins with January, that of others with the northern spring.
const MONTHS=[280,312,340,371,400.7,430,459,488.7,518,547.7,578,608.6],JANUARY=280;
const monthOf=ls=>{const x=((ls-JANUARY)%360+360)%360+JANUARY;let m=0;while(m<11&&x>=MONTHS[m+1]-1e-6)m++;return m;};
const partOf=(ls,lat)=>Math.floor((((ls+(lat<0?180:0))%360+360)%360)/90);                 // 0 spring, 1 summer, 2 autumn, 3 winter
const monthName=m=>new Intl.DateTimeFormat(T.locale||'ru-RU',{month:'long',timeZone:'UTC'}).format(new Date(Date.UTC(2024,m,15)));
const PART=['#7fb65a','#3f8f3d','#d98a2b','#dfe9f5'];                                        // their colours, each full in its middle; months run 20 degrees ahead of the solstices
const yearStrip=(from,lat)=>`linear-gradient(90deg,${Array.from({length:13},(_,i)=>{const x=(from+i*30-(from?25:45)+(lat<0?180:0)+720)%360/90,k=Math.floor(x),f=x-k;return `color-mix(in srgb,${PART[(k+1)%4]} ${Math.round(f*100)}%,${PART[k%4]})`;}).join()})`;

// How high the star stands at an hour of the day, degrees.
const height=(lat,dec,hour)=>Math.asin(clamp(Math.sin(lat*RAD)*Math.sin(dec*RAD)+Math.cos(lat*RAD)*Math.cos(dec*RAD)*Math.cos((hour-12)*15*RAD),-1,1))/RAD;
// Light for a place somebody flies to: where the star has to stand to be over 30 degrees high there. null: it is already. Else it is
// moved round the planet to 11 o'clock of the place, and, where even noon is low, on to the summer, no farther than the axis leans.
// night: the star does not rise there now. high: how high it stands then; at a pole of an upright world that is still low.
function daylight(lat,lon,sun,top,s=1){
  const at=(la,lo)=>90-Math.acos(clamp(dirOf(lat,lon).reduce((a,x,i)=>a+x*dirOf(la,lo)[i],0),-1,1))/RAD;if(at(sun.lat,sun.lon)>=30)return null;
  const noon=90-Math.abs(lat-sun.lat),dec=noon>=36?sun.lat:clamp(clamp(sun.lat,lat-54,lat+54),-Math.max(top,Math.abs(sun.lat)),Math.max(top,Math.abs(sun.lat))),to=sunAt(lon,11,s);
  return {lat:dec,lon:to,night:noon<=0,high:at(dec,to)};
}
const icon=d=>`<svg viewBox="0 0 24 24" width="18" height="18" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">${d}</svg>`;
const DISC='<path d="M3 18.5h18M7.5 18.5a4.5 4.5 0 0 1 9 0M4 12.5l1.2 1M20 12.5l-1.2 1"/>';
const ICON={set:icon(DISC+'<path d="M12 3v6.5M9 7l3 3 3-3"/>'),rise:icon(DISC+'<path d="M12 10V3.5M9 6l3-3 3 3"/>'),turn:icon('<circle cx="12" cy="12" r="4.2"/><path d="M20.5 12a8.5 8.5 0 1 1-2.6-6.1M20.6 2.8v4h-4"/>'),
  sun:icon('<circle cx="12" cy="12" r="4.4" fill="currentColor"/><path d="M12 2.6v2.6M12 18.8v2.6M2.6 12h2.6M18.8 12h2.6M5.4 5.4l1.8 1.8M16.8 16.8l1.8 1.8M18.6 5.4l-1.8 1.8M7.2 16.8l-1.8 1.8"/>'),
  year:icon('<path d="M12 21V11M12 15.5c-4.6 0-7-2.6-7-7 4.6 0 7 2.6 7 7zM12 12.5c0-4.6 2.5-7.5 7-8.5.4 5-2 8.5-7 8.5z"/>'),
  back:icon('<circle cx="12" cy="12" r="8.5"/><path d="M12 7v5l3.2 2"/>')};

const CSS=`.daytime{position:absolute;z-index:4;font-size:14px;line-height:1.35;text-align:left;transition:top .4s;container-type:inline-size}
.daytime[hidden]{display:none}.daytime button{font:inherit;padding:0;border:0;cursor:pointer}
.daytime .in{display:grid;grid-template-columns:auto auto minmax(0,1fr) auto;align-items:center;gap:0 14px;padding:10px 12px}
.daytime .rates{grid-row:1/3;display:grid;grid-template-columns:1fr 1fr;gap:4px}.daytime .rates button{min-width:44px;height:38px;padding:0 5px;border-radius:12px;background:#ffffff14;color:#e6ecf8;font-size:12px;font-weight:500;font-variant-numeric:tabular-nums;white-space:nowrap}.daytime .rates button:hover{background:#ffffff2b}.daytime .rates button[aria-pressed=true]{background:#f3f6fb;color:#0a0f1f}.daytime .rates button:focus-visible{outline:2px solid #fff;outline-offset:1px}.daytime .side{grid-row:1/3;grid-column:4;display:grid;gap:8px}.daytime .side button{width:36px;height:36px}.daytime .sun:not(:hover){color:var(--star,#fff6e0)}.daytime.night .sun{box-shadow:0 0 0 2px var(--star,#fff6e0),0 0 16px #ffe9a380}.daytime .today:disabled{opacity:.45;cursor:default}.daytime .side button[hidden]{display:none}
.daytime output{grid-column:2;align-self:end;font-size:28px;font-weight:500;line-height:1.1;letter-spacing:-.02em;font-variant-numeric:tabular-nums;white-space:nowrap}
.daytime .signs{grid-column:2;align-self:start;display:grid;gap:1px;min-height:24px;background:none;color:#e6ecf8;text-align:left;font-variant-numeric:tabular-nums}.daytime .signs span{display:flex;align-items:center;gap:6px;white-space:nowrap}.daytime .signs span[hidden]{display:none}.daytime .signs svg{flex:none;opacity:.9}.daytime .signs b{font-weight:400}
.daytime .sky-day{grid-column:3;grid-row:1/3;position:relative;height:84px;border-radius:14px;overflow:hidden;box-shadow:0 0 0 1px #ffffff26}.daytime canvas{position:absolute;inset:0;width:100%;height:100%;display:block}
.daytime input{-webkit-appearance:none;appearance:none;position:absolute;inset:0;width:100%;height:100%;margin:0;background:none;opacity:0;cursor:ew-resize;touch-action:none}.daytime .sky-day:focus-within{box-shadow:0 0 0 2px #fff}
.daytime .season{grid-column:1/-1;display:flex;align-items:center;gap:8px;margin-top:8px}.daytime .season[hidden]{display:none}.daytime .season b{font-weight:500;white-space:nowrap}.daytime .season>div{position:relative;flex:1;height:24px}
.daytime .season .strip{position:absolute;inset:8px 0;border-radius:8px;box-shadow:0 0 0 1px #ffffff26}.daytime .season u{position:absolute;top:50%;width:16px;height:16px;margin:-8px;border-radius:50%;background:#fff;box-shadow:0 1px 4px #0009;pointer-events:none}.daytime .season>div:focus-within .strip{box-shadow:0 0 0 2px #fff}
/* Room for the longest text of the day in every line: numbers change, the panel does not move. */
.daytime .hold{display:grid}.daytime .hold>*{grid-area:1/1;min-width:0}.daytime .hold>i{visibility:hidden;font-style:normal}.daytime .signs .gone{visibility:hidden;order:1}
.daytime.fixed:not(.runs) .rates{display:none}.daytime.fixed.runs output{grid-column:2}.daytime.fixed output{grid-column:1/3;grid-row:1/3;align-self:center;padding-left:6px;font-size:18px;letter-spacing:0;white-space:normal;max-width:8em}
.daytime .words{grid-column:1/-1;display:grid;grid-template-rows:0fr;transition:grid-template-rows .3s}.daytime .words>div{overflow:hidden;min-height:0}.daytime p{margin:0;color:#e6ecf8;text-wrap:pretty}.daytime .long{padding-top:8px}
.daytime.told-all .words{grid-template-rows:1fr}@media(hover:hover){.daytime:hover .words{grid-template-rows:1fr;transition-delay:.5s}}
@container (max-width:480px){.daytime output{font-size:24px}.daytime .rates button{min-width:40px;padding:0 2px;font-size:11px;letter-spacing:-.02em}.daytime .signs{font-size:13px}.daytime .in{gap:0 9px}}
@container (max-width:410px){.daytime .in{gap:8px 10px}.daytime .rates button{font-size:13px;letter-spacing:0}.daytime .side{display:flex;justify-self:end}.daytime .sky-day{grid-column:1/-1;grid-row:3;height:66px}.daytime .rates{grid-column:1/-1;grid-row:4;grid-template-columns:none;grid-auto-flow:column;grid-auto-columns:1fr}.daytime output,.daytime .signs{grid-column:1/4}.daytime .season{grid-row:5;margin-top:0}.daytime .words{grid-row:6}.daytime .side{align-self:center}}
.explore>.daytime{top:74px;left:34vw;right:calc(var(--edge) + clamp(330px,27vw,430px) + 92px);max-width:520px;margin:0 auto}
/* The map of the Galaxy (examples/site/galaxy.js) stands in the same corner: with the clock there it goes below the scale of height, free of the planet. */
@media(min-width:821px){.explore:has(.daytime:not([hidden])) .galaxy{left:auto;right:calc(var(--edge) + clamp(300px,27vw,430px) + 34px);top:auto;bottom:clamp(28px,6svh,90px)}.explore:has(.daytime:not([hidden])) .galaxy span{display:none}}
.explore.near>.daytime{top:84px;left:20vw;right:20vw}
.daytime.open{position:fixed;z-index:61;top:20px;left:20px;right:20px;max-width:520px;margin:0 auto;visibility:visible}
@media(max-width:1100px) and (min-width:821px){.explore>.daytime{right:calc(var(--edge) + 345px)}}
/* A low window: one row, so that the pole of the planet stays free. */
@media(max-height:830px) and (min-width:821px),(max-width:1360px) and (min-width:821px){.explore:not(.near)>.daytime .in{grid-template-columns:auto auto minmax(0,1fr) auto;gap:0 10px;padding:7px 8px}.explore:not(.near)>.daytime .signs{display:none}.explore:not(.near)>.daytime .side{display:flex}.explore:not(.near)>.daytime .rates{grid-column:1;grid-row:1/3;display:block}.explore:not(.near)>.daytime .rates button{min-width:48px;height:40px}.explore:not(.near)>.daytime .rates button:not([aria-pressed=true]){display:none}.explore:not(.near)>.daytime output{grid-column:2;font-size:18px;align-self:center;grid-row:1/3}.explore:not(.near)>.daytime .sky-day{grid-column:3;grid-row:1/3;height:46px}.explore:not(.near)>.daytime .words{grid-row:3}}
@media(max-width:820px){.explore>.daytime,.explore.near>.daytime{position:relative;top:0;left:0;right:0;margin:10px 20px 18px;max-width:none}}
/* Over a star: the date and the speeds. */
.daytime.star .sky-day,.daytime.star .signs,.daytime.star .sun{display:none}.daytime.star{container-type:normal}.explore>.daytime.star{width:fit-content}.daytime.star .in{display:flex;flex-wrap:wrap;justify-content:space-between;gap:4px 14px}.daytime.star .rates{flex:1 0 auto}.daytime.star .rates button{flex:1}.daytime.star output{padding-left:6px}.daytime.star output{font-size:18px;letter-spacing:0}.daytime.star .rates,.explore:not(.near)>.daytime.star .rates{display:flex}.explore>.daytime.star .rates button:not(:empty){display:block;padding:0 9px}.daytime.star .words{flex-basis:100%;width:0;min-width:100%}
@media(max-width:820px){.explore>.daytime.star{width:auto}}
@media(prefers-reduced-motion:reduce){.daytime,.daytime .words{transition:none}}`;

// The whole day as a picture: the sky of every hour from left to right, the horizon, the way of the star at its true height.
const SKY=[[-90,[7,11,32],[10,16,44]],[-14,[9,14,40],[18,26,66]],[-7,[24,34,86],[88,72,120]],[-1,[58,84,150],[240,146,86]],[6,[92,150,222],[247,206,150]],[22,[70,142,228],[176,214,248]],[90,[44,118,216],[150,202,250]]];
// Dust and haze make other skies: Mars is butterscotch by day and blue round the setting Sun, Venus and Titan stay orange.
const DUST=[[-90,[10,9,16],[14,12,20]],[-14,[13,12,22],[26,24,38]],[-7,[42,36,46],[70,84,118]],[-1,[92,72,66],[126,164,206]],[6,[150,112,82],[206,190,176]],[22,[182,134,92],[226,190,146]],[90,[190,142,98],[232,200,158]]];
const HAZE=[[-90,[20,10,6],[28,15,8]],[-10,[28,14,8],[52,26,12]],[0,[104,56,22],[168,92,36]],[25,[186,112,44],[224,156,74]],[90,[212,138,58],[240,182,98]]];
const skyOf=id=>id==='mars'?DUST:/^(venus|titan)$/.test(id)?HAZE:SKY;
function tint(row,alt,k){let i=1;while(i<row.length-1&&alt>row[i][0])i++;const a=row[i-1],b=row[i],t=clamp((alt-a[0])/(b[0]-a[0]),0,1);return `rgb(${a[k].map((v,j)=>Math.round(v+(b[k][j]-v)*t))})`;}
function scenery(c,{row,air,W,H,pw,ph,dpr,hz,alt,x,y}){
  const g=c.getContext('2d');g.setTransform(dpr,0,0,dpr,0,0);
  for(const [k,from,to] of [[1,0,hz],[2,0,hz]]){                                      // zenith colour, then the horizon's fading in over it
    const s=g.createLinearGradient(0,0,W,0);for(let i=0;i<=72;i++){const a=alt(i/3);s.addColorStop(i/72,air?tint(row,a,k):a>0?(k===1?'#15171f':'#4a4640'):(k===1?'#06070d':'#0b0d16'));}
    if(k===1){g.fillStyle=s;g.fillRect(0,from,W,to);continue;}
    const l=picture.layer=picture.layer||document.createElement('canvas');l.width=pw;l.height=ph;const q=l.getContext('2d');q.setTransform(dpr,0,0,dpr,0,0);q.fillStyle=s;q.fillRect(0,0,W,H);
    const f=q.createLinearGradient(0,0,0,hz);f.addColorStop(0,'#0000');f.addColorStop(1,'#000');q.globalCompositeOperation='destination-in';q.fillStyle=f;q.fillRect(0,0,W,H);g.drawImage(l,0,0,W,H);}
  for(let i=0,r=7;i<60;i++){r=r*16807%2147483647;const u=r/2147483647;r=r*16807%2147483647;const v=r/2147483647,dim=air?clamp((-alt(u*24)-6)/8,0,1):1;if(dim)g.fillStyle=`rgba(255,255,255,${(.3+.6*v)*dim})`,g.fillRect(u*W,v*hz*.95,i%5?1:1.6,i%5?1:1.6);}
  g.fillStyle='#090c16';g.fillRect(0,hz,W,H-hz);{const s=g.createLinearGradient(0,0,W,0);for(let i=0;i<=48;i++){const l=clamp((alt(i/2)+3)/25,0,1);s.addColorStop(i/48,`rgba(150,134,112,${.10+.5*l})`);}g.fillStyle=s;g.fillRect(0,hz,W,H-hz);}
  const way=()=>{g.beginPath();for(let i=0;i<=96;i++)g.lineTo(x(i/4),y(alt(i/4)));};
  g.lineWidth=2;g.strokeStyle='#ffffff40';g.setLineDash([2,5]);way();g.stroke();g.save();g.beginPath();g.rect(0,0,W,hz);g.clip();g.setLineDash([]);g.strokeStyle='#ffffffd0';way();g.stroke();g.restore();g.setLineDash([]);
  g.fillStyle='#ffffff66';g.fillRect(0,hz-.5,W,1);
}
// The sky of a day is painted once and kept; only the star moves over it.
function picture(c,{id,lat,dec,hour,air,star}){
  const dpr=Math.min(devicePixelRatio||1,2),W=c.clientWidth,H=c.clientHeight;if(!W||!H)return false;const pw=Math.round(W*dpr),ph=Math.round(H*dpr);if(c.width!==pw||c.height!==ph){c.width=pw;c.height=ph;}
  const hz=Math.round(H*.7),top=Math.min(14,H*.24),alt=h=>height(lat,dec,h),y=a=>a>0?hz-a/90*(hz-top):hz-a/90*(H-hz-4),x=h=>h/24*W,key=[id,lat.toFixed(1),dec.toFixed(1),air,pw,ph].join(),back=c.back=c.back||document.createElement('canvas');
  if(c.day!==key){c.day=key;back.width=pw;back.height=ph;scenery(back,{row:skyOf(id),air,W,H,pw,ph,dpr,hz,alt,x,y});}
  const g=c.getContext('2d');g.setTransform(1,0,0,1,0,0);g.clearRect(0,0,pw,ph);g.drawImage(back,0,0);g.setTransform(dpr,0,0,dpr,0,0);
  const a=alt(hour),R=clamp(H*.105,6,9),sx=clamp(x(hour),R+1,W-R-1),sy=y(a),up=a>0;
  if(up){const o=g.createRadialGradient(sx,sy,R*.8,sx,sy,R*3.6);o.addColorStop(0,star+'b0');o.addColorStop(.35,star+'45');o.addColorStop(1,star+'00');g.fillStyle=o;g.fillRect(sx-R*4,sy-R*4,R*8,R*8);}
  g.beginPath();g.arc(sx,sy,R,0,7);g.fillStyle=up?star:'#151b2e';g.fill();if(!up){g.fillStyle=star+'8c';g.fill();}g.lineWidth=2;g.strokeStyle=up?'#fff':star;g.stroke();
  if(!up){g.beginPath();g.moveTo(sx-4,sy-R-4);g.lineTo(sx,sy-R-8);g.lineTo(sx+4,sy-R-4);g.stroke();}   // below the horizon: a dim star, and the way to it is up
  c.star=[sx,sy];return true;
}

function mount(parent,opt){
  if(!document.getElementById('daytime-css')){const s=document.createElement('style');s.id='daytime-css';s.textContent=CSS;document.head.append(s);}
  const box=document.createElement('section');box.className='daytime glass'+(opt.open?' open':'');box.hidden=true;
  box.innerHTML='<div class="in"><div class="rates" role="group"></div><output class="hold" aria-live="off"><span></span></output><button type="button" class="signs" aria-expanded="false"><span class="next">'+ICON.set+'<b class="hold"><span></span></b></span><span class="whole">'+ICON.turn+'<b></b></span></button><div class="sky-day"><canvas></canvas><input type="range" min="0" max="24" step="any"></div><div class="side"><button type="button" class="sun glass-round">'+ICON.sun+'</button><button type="button" class="today glass-round" hidden>'+ICON.back+'</button></div><div class="season" hidden>'+ICON.year+'<b class="hold"><span></span></b><div><i class="strip"></i><u></u><input type="range" min="0" max="360" step="any"></div></div><div class="words"><div><p class="long hold"><span></span></p><p class="more hold"><span></span></p></div></div></div>';
  if(opt.after)opt.after.after(box);else parent.append(box);
  const q=s=>box.querySelector(s),rates=q('.rates'),clock=q('output span'),knob=q('input'),today=q('.today'),sunny=q('.sun'),long=q('.long span'),more=q('.more span'),signs=q('.signs'),next_=q('.next'),left_=q('.next .hold span'),whole_=q('.whole'),pic=q('canvas'),season=q('.season'),month=q('.season b span'),strip=q('.season .strip'),mark=q('.season u'),yearly=q('.season input');
  let w=null,rate=1,anchor=null,held=false,raf=0,then=0,driven=null,base=0,stood='',drawn='',seen='',arrow='set',old=new Map(),chosen=null;
  const put=(e,t)=>{if(old.get(e)!==t){old.set(e,t);e.textContent=t;}};
  // Every text that may stand in the place of e lies under it unseen, digits as zeros: the figures are of one width.
  const room=(e,all)=>{const box=e.parentNode,list=[...new Set(all.map(t=>t.replace(/\d/g,'0')))],key=list.join('\n');if(old.get(box)===key)return;old.set(box,key);while(e.nextSibling)e.nextSibling.remove();for(const t of list){const i=document.createElement('i');i.setAttribute('aria-hidden',true);i.textContent=t;box.append(i);}};
  const HOURS=Array.from({length:97},(_,i)=>i/4);
  // The part of the view that draws the planet: GenesisSolar keeps it in `stage`, and close to a craft shows none of this.
  function stage(){let v=opt.view();if(!v||v.live&&v.live===v.probe)return null;if(v.sunOver)v=engine(v);const s=[v.stage,v.live,v].find(x=>x&&x.cam);return s&&s.cam.dir&&(s.sunDir||s.sun)?{v,s,key:s.sunDir?'sunDir':'sun'}:null;}
  function real(a){                             // where the star is now, if that is known for this body
    if(w.set!=='solar')return null;const o=a.v.over;if(o&&o.host&&o.host.id===w.id&&o.sunlight){const d=o.sunlight();if(d)return d;}return w.id==='earth'?overEarth(Date.now()):null;}
  function put_sun(a,dir){if('sunny' in a.v)a.v.sunny=false;a.s[a.key]=dir;a.s.still=false;a.v.wake();anchor={id:w.id,sun:dir,at:performance.now()};}
  // Degrees the star has gone since the viewer was told: with the true time that is what the viewer lags behind (`behind`), with an hour
  // somebody chose the time since then. Who else moves the star starts the count anew.
  const perSecond=()=>sense(w)*360/((w.dayHours||24)*3600);
  function gone(a){
    if(driven){anchor=null;return 0;}if(w.locked||w.live)return 0;if(a.v.sunny){anchor=null;return a.v.behind||0;}
    const x=a.s[a.key];if(!anchor||anchor.id!==w.id||Math.abs(wrap(lonOf(x)-lonOf(anchor.sun)))+Math.abs(latOf(x)-latOf(anchor.sun))>1e-5)anchor={id:w.id,sun:x,at:performance.now()};
    return (performance.now()-anchor.at)/1000*perSecond();
  }
  const onward=(sun,deg)=>deg?dirOf(latOf(sun),wrap(lonOf(sun)-deg)):sun;
  function turn(hour){
    const a=stage();if(!a||!w)return;base=a.v.carried||0;const d=a.s.cam.dir,sun=a.s[a.key];w.live=false;chosen=lonOf(d);
    if(!w.locked)return put_sun(a,dirOf(latOf(sun),sunAt(lonOf(d),hour,sense(w))));
    const lon=wrap(lonOf(sun)+(hour-12)*15),lat=latOf(d);if(a.s.orbit){a.s.spinning=false;a.s.cam.dir=dirOf(lat,lon);a.s.still=false;a.v.wake();}else a.v.go({lat,lon});
  }
  // The way to the star. Near the ground: the hour goes to the nearest one with the star low over the horizon, and the camera
  // turns to it; from far away: to noon under the camera. A hand on the picture stops it.
  let quest=0;const dot=(p,q)=>p[0]*q[0]+p[1]*q[1]+p[2]*q[2],unit=p=>{const l=Math.hypot(...p)||1;return p.map(x=>x/l);},add=(p,q,k)=>p.map((x,i)=>x+q[i]*k),turnTo=(p,q,a)=>add(p.map(x=>x*Math.cos(a)),q,Math.sin(a));
  function halt(){cancelAnimationFrame(quest);quest=0;}
  function toStar(){
    const a=stage();if(!a||!w||w.star)return;pace(1);halt();base=a.v.carried||0;
    const s=a.s,c=s.cam,near=c.head!==undefined&&!s.orbit&&!w.locked&&!!s.eye,U=a.key==='sunDir'?1:1/(s.R||1),R=(s.R||1)*U,high=(s.altitude||0)*U,side=w.locked?1:sense(w),sun=s[a.key],top=w.locked?90:lean(w,a.v.bodies),dec=clamp(latOf(sun),-top,top),foot=near?unit(s.eye):c.dir,h0=hourAt(lonOf(foot),lonOf(sun),side);
    let hour=12,view=null;
    if(near&&high<R*.6){                         // the eye stays; the star comes 3 to 6 degrees over the horizon of the place it looks at
      const dip=Math.acos(R/(R+high))/RAD,down=clamp(dip-7,U===1?2:4,5),tilt=(90-down)*RAD,dist=Math.min(Math.max(high,1e-9)/Math.cos(tilt),R*.12),ahead=dist*Math.sin(tilt)/R,want=Math.max(8-down,3)-ahead/RAD,la=latOf(foot);view={tilt,dist,ahead};
      if(height(la,dec,12)>want){let lo=0,hi=12;for(let i=0;i<30;i++){const m=(lo+hi)/2;height(la,dec,m)<want?lo=m:hi=m;}hour=Math.abs(wrap((lo-h0)*15))<=Math.abs(wrap((24-lo-h0)*15))?lo:24-lo;}
    }
    const go=wrap((hour-h0)*15)/15,was={head:c.head,tilt:c.tilt,dist:c.dist,dir:c.dir},t0=performance.now(),secs=matchMedia('(prefers-reduced-motion:reduce)').matches?0:1.2+Math.abs(go)*.14;
    if(view){s.leave();s.turnTo=null;s.speed=0;}
    const step=t=>{quest=0;const b=stage();if(!b||b.s!==s)return;const u=secs?clamp((t-t0)/1000/secs,0,1):1,k=u*u*(3-2*u);
      if(w.locked)turn(day24(h0+go*k));else{w.live=false;chosen=lonOf(c.dir);put_sun(a,dirOf(dec,sunAt(lonOf(foot),day24(h0+go*k),side)));}
      if(view){
        const x=s[a.key],end=turnTo(foot,unit(add(x,foot,-dot(x,foot))),view.ahead),d=c.dir=unit(add(was.dir.map(v=>v*(1-k)),end,k)),e=unit([d[2],0,-d[0]]),n=[d[1]*e[2]-d[2]*e[1],d[2]*e[0]-d[0]*e[2],d[0]*e[1]-d[1]*e[0]];
        c.head=was.head+wrap((Math.atan2(dot(x,e),dot(x,n))-was.head)/RAD)*RAD*k;c.tilt=was.tilt+(view.tilt-was.tilt)*k;c.dist=Math.exp(Math.log(was.dist)*(1-k)+Math.log(view.dist)*k);chosen=lonOf(d);s.still=false;a.v.wake();}
      draw();if(u<1)quest=requestAnimationFrame(step);};
    quest=requestAnimationFrame(step);
  }
  for(const n of ['pointerdown','wheel'])addEventListener(n,e=>{if(quest&&!box.contains(e.target))halt();},{passive:true,capture:true});
  function drawYear(a){
    const y=!w.locked&&a.v.year||null;if(season.hidden!==!y)season.hidden=!y;if(!y)return;
    const lat=latOf(a.s.cam.dir),earth=w.id==='earth',from=earth?JANUARY:0,x=((y.ls-from)%360+360)%360,names=earth?MONTHS.map((_,m)=>monthName(m)):[T('Весна'),T('Лето'),T('Осень'),T('Зима')];
    const now=names[earth?monthOf(y.ls):partOf(y.ls,lat)];put(month,now);room(month,names);const side=earth+','+(lat<0);if(old.get(strip)!==side){old.set(strip,side);strip.style.background=yearStrip(from,lat);}
    const at='calc(8px + (100% - 16px)*'+(x/360).toFixed(4)+')';if(old.get(mark)!==at){old.set(mark,at);mark.style.left=at;}
    if(document.activeElement!==yearly||Math.abs(yearly.value-x)>.6)yearly.value=x;if(old.get(yearly)!==now){old.set(yearly,now);yearly.setAttribute('aria-valuetext',now);}
  }
  function turnYear(x){const a=stage();if(!a||!w||!a.v.season)return;pace(1);w.live=false;chosen=lonOf(a.s.cam.dir);a.v.season((x>=360?359.9:x)+(w.id==='earth'?JANUARY:0));drawn='';draw();}
  function draw(){
    const a=w&&stage();const none=!a||w.star&&!(a.v.pace&&a.v.rounds());if(box.hidden!==none)box.hidden=none;if(none)return;speeds(a);if(w.star)return drawStar(a);drawYear(a);
    // The overview sways by itself: an hour the visitor chose goes with it.
    let d=a.s.cam.dir;const at=lonOf(d),sway=a.v.swing;if(chosen!=null&&!w.live&&a.v.sunny===false&&sway&&sway.last===d&&at!==chosen){const x=a.s[a.key];a.s[a.key]=dirOf(latOf(x),lonOf(x)+wrap(at-chosen));}if(chosen!=null)chosen=at;
    // How far the camera has fallen behind the ground while time ran: the clock is that of the place it left, until a hand moves the picture.
    const pose=latOf(d).toFixed(1)+','+at.toFixed(1);if(rate>1)stood=pose;else if(stood&&stood!==pose){stood='';base=a.v.carried||0;}
    const off=w.locked?0:wrap((a.v.carried||0)-base);if(Math.abs(off)>.05)d=dirOf(latOf(d),wrap(at-off));const about=T(Math.abs(off)>.05?'Местное время там, где включили скорость':'Местное время в середине вида');if(clock.title!==about)clock.title=about;
    const far=gone(a);let sun=onward(a.s[a.key],far),la=latOf(d),dec=latOf(sun);const s=w.locked?1:sense(w),top=w.locked?90:lean(w,a.v.bodies);
    if(w.live){const n=real(a);if(!n)w.live=false;else if(Math.hypot(n[0]-sun[0],n[1]-sun[1],n[2]-sun[2])>2e-4){a.s[a.key]=sun=n;a.s.still=false;a.v.wake();dec=latOf(sun);}}
    else if(Math.abs(dec)>top+.05&&!a.v.sunny){dec=clamp(dec,-top,top);a.s[a.key]=sun=dirOf(dec,lonOf(sun));a.s.still=false;a.v.wake();}
    else if(!driven&&!w.locked&&!a.v.sunny&&!a.v.m&&!held&&!quest&&Math.abs(far)>=.02&&(!(a.v.engine&&a.s.altitude>3e5)||performance.now()-anchor.at>=REST*1000)){if(chosen!=null)chosen=at;put_sun(a,sun);}
    const h=hourAt(lonOf(d),lonOf(sun),s),lit=light(la,dec),up=12-lit/2,down=12+lit/2,high=Math.asin(clamp((d[0]*sun[0]+d[1]*sun[1]+d[2]*sun[2])/Math.hypot(...d)/Math.hypot(...sun),-1,1))/RAD,now=w.locked?!!a.v.now:a.v.real===true&&!a.v.over||real(a);
    const key=[h.toFixed(3),la.toFixed(1),dec.toFixed(1),w.live||a.v.sunny].join();const pw=sized?wide:pic.clientWidth;if(key!==seen||pw&&Math.abs(pic.width/Math.min(devicePixelRatio||1,2)-pw)>1){if(picture(pic,{id:w.id,lat:la,dec,hour:h,air:(w.pressurePa||0)>100,star:colour()}))seen=key;}
    const D=w.dayHours,part=x=>span(x/24*D,true),day=x=>x>=up&&x<down,ahead=x=>day(x)?down-x:day24(up-x),told=[key,w.locked?0:face(h),D&&!w.locked?Math.floor(ahead(h)*D*150):0,Math.abs(a.v.away)>4e-4].join();if(told===drawn)return;drawn=told;
    if(!held&&document.activeElement!==knob||rate>1||Math.abs(knob.value-h)>.02)knob.value=h;
    const own=w.set==='solar',air=(w.pressurePa||0)>100;
    box.classList.toggle('night',high<=0);const never=!w.locked&&lit<=0;sunny.disabled=never;sunny.title=T(never?'Сегодня звезда здесь не восходит':'Показать звезду: время пойдёт к свету');sunny.setAttribute('aria-label',sunny.title);
    today.hidden=!now;if(now){const at=w.live||(w.locked||!!(a.v.sunny&&a.v.real))&&!(Math.abs(a.v.away)>4e-4);today.disabled=at;today.title=T(at?'сейчас':'Вернуть настоящее время');today.setAttribute('aria-label',today.title);}
    if(w.locked){
      const t=T(high>0?'Вечный день':air&&high>-6?'Вечные сумерки':'Вечная ночь');put(clock,t);room(clock,['Вечный день','Вечные сумерки','Вечная ночь'].map(x=>T(x)));room(long,[]);room(more,[]);knob.setAttribute('aria-valuetext',t);signs.hidden=true;
      put(long,T('Суток нет: к звезде всегда повёрнута одна и та же сторона. Ползунок ведёт с ночной стороны на дневную.'));
      put(more,(high>0?T('Звезда всегда стоит на высоте {x}°.',{x:T.num(high)}):T('Звезда здесь никогда не восходит.'))+(w.periodDays?' '+T('Оборот вокруг звезды: {t}.',{t:span(w.periodDays*24)}):''));return;}
    const t=face(h);put(clock,t);room(clock,[t]);knob.setAttribute('aria-valuetext',t.slice(0,5));
    // What the panel says at an hour x with the star y degrees high: the same line for now and for the room it needs all day.
    const whole=D&&T(own?'Сутки: {t}':'Сутки: {t} (допущение)',{t:span(D)}),even=lit>0&&lit<24,left=x=>part(ahead(x)),count=x=>counted(ahead(x)/24*D);
    const next=(x,y)=>lit>=24?T('полярный день'):lit<=0?T('полярная ночь'):!D?T(y>0?'сейчас день':'сейчас ночь'):T(own?day(x)?'до заката {t}':'до восхода {t}':day(x)?'до захода звезды {t}':'до восхода звезды {t}',{t:left(x)});
    const first=(x,y)=>!D?T('Тело кувыркается, постоянных суток у него нет'):whole+(even?', '+T('день {a}, ночь {b}',{a:part(lit),b:part(24-lit)}):' · '+next(x,y));
    const then_=(x,y)=>[...(D&&!even?[]:[next(x,y)]),T(own?y>0?'Солнце на высоте {x}°':'Солнце под горизонтом, {x}°':y>0?'Звезда на высоте {x}°':'Звезда под горизонтом, {x}°',{x:T.num(Math.abs(y))}),...(D&&Math.abs(D/24-1)>.02?[T('местный час длится {t}, местная секунда {s} с',{t:span(D/24),s:T.num(D/24,D<240?2:0)})]:[]),...(s<0?[T(own?'планета вращается в обратную сторону, восход на западе':'планета вращается в обратную сторону, звезда восходит на западе')]:[])].join(' · ');
    signs.hidden=!D;if(D){                       // the same two facts as signs: how long until the star sets or rises, how long a day is
      next_.classList.toggle('gone',!even);if(even){const k=day(h)?'set':'rise';if(k!==arrow){arrow=k;next_.firstElementChild.outerHTML=ICON[k];}put(left_,count(h));}put(whole_.lastElementChild,(own?'':'≈ ')+span(D));}
    put(long,first(h,high));put(more,then_(h,high));
    const place=[w.id,D,Math.round(la/5),Math.round(dec)].join();if(place!==old.get(box)){old.set(box,place);const all=HOURS.map(x=>[x,height(la,dec,x)]);room(left_,D?HOURS.map(count):[]);room(long,all.map(q=>first(...q)));room(more,all.map(q=>then_(...q)));}
  }
  // Over a star: the date where it is ours, else the days since now.
  function drawStar(a){
    const own=w.set==='solar',away=a.v.away,still=Math.abs(away)<=4e-4;season.hidden=true;if(own&&Math.abs(away)>1.1e6&&rate>1)pace(1);      // the orbits are not good for more than three thousand years
    const say=jd=>new Intl.DateTimeFormat(T.locale||'ru-RU',{day:'numeric',month:'long',year:'numeric',timeZone:'UTC'}).format(new Date((jd-2440587.5)*864e5)),days=x=>(x<0?'−':'+')+T('{d} сут.',{d:T.num(Math.abs(x),Math.abs(x)<9.95?1:0)}).replace(/ /g,'\u00a0');
    const t=own?say(a.v.date):still?T('сейчас'):days(away);if(t===drawn&&today.disabled===still)return;drawn=t;put(clock,t);room(clock,own?Array.from({length:12},(_,m)=>say(2461041.5+27+m*30.4)):[T('сейчас'),days(1000)]);
    clock.title=T(own?'Дата в картине':'Сколько прошло от настоящего времени');today.hidden=false;today.disabled=still;today.title=T(still?'сейчас':'Вернуть настоящее время');today.setAttribute('aria-label',today.title);
    put(long,own&&Math.abs(away)>18262?T('Так далеко от сегодняшнего дня места планет приблизительные.'):'');put(more,'');room(long,[]);room(more,[]);
  }
  // How wide the strip is comes from an observer, and the star of the page, as #rrggbb, is looked up every other second: either question makes the browser lay the page out anew.
  let wide=0,hue='',hued=-1e9;const sized=window.ResizeObserver&&new ResizeObserver(()=>{wide=pic.clientWidth;});if(sized)sized.observe(pic);
  function colour(){const t=performance.now();if(t-hued>2000){hued=t;const c=getComputedStyle(box).getPropertyValue('--star').trim();hue=/^#[\da-f]{6}$/i.test(c)?c:'#fff6e0';}return hue;}
  function step(t){raf=0;if(rate===1||!w)return;if(driven){draw();if(rate>1)raf=requestAnimationFrame(step);return;}const a=stage(),dt=Math.min(250,t-then)/1000;then=t;if(a){w.live=false;chosen=lonOf(a.s.cam.dir);put_sun(a,onward(a.s[a.key],gone(a)+dt*(rate-1)*perSecond()));draw();}raf=requestAnimationFrame(step);}
  function pace(r){if(r>1)halt();const a=w&&stage(),runs=a&&a.v.pace;rate=w&&(runs||!w.locked&&!w.star)?r:1;if(driven&&(rate===1||driven!==a.v)){driven.pace(1);driven=null;}if(rate>1&&runs){driven=a.v;w.live=false;driven.pace(rate);}for(const b of rates.children)b.setAttribute('aria-pressed',+b.dataset.rate===rate);cancelAnimationFrame(raf);raf=0;if(rate>1){then=performance.now();raf=requestAnimationFrame(step);}}
  const PACE={1:'Время идёт как в жизни',60:'За секунду проходит минута',600:'За секунду проходит 10 минут',3600:'За секунду проходит час',21600:'За секунду проходит 6 часов',86400:'За секунду проходят земные сутки',864e3:'За секунду проходят 10 земных суток',2592e3:'За секунду проходят 30 земных суток'};
  const named=r=>w.star&&r>=3600?T(r<86400?'{n} ч/с':'{n} сут/с',{n:r<86400?r/3600:r/86400}):r+'×';
  function speeds(a){
    const runs=!!(a&&a.v.pace),round=runs&&a.s.orbit&&a.v.rounds();box.classList.toggle('runs',runs);
    const list=!w?[]:w.star?round||runs&&a.v.rounds()?turnsOf(a.v.rounds()[0]):[]:w.locked&&!runs?[]:ratesOf(w.dayHours||w.locked&&w.periodDays*24,round?4:20);
    if(rates.dataset.of===list.join()&&a)return;if(!list.includes(rate))pace(list.filter(r=>r<=rate).pop()||1);if(rates.dataset.of!==list.join()){rates.dataset.of=list.join();rates.replaceChildren(...list.map(r=>{const b=document.createElement('button');b.type='button';b.dataset.rate=r;b.textContent=named(r);return b;}));}
    rates.setAttribute('aria-label',T('Скорость времени'));for(const b of rates.children){b.textContent=named(+b.dataset.rate);b.title=T(PACE[b.dataset.rate]);b.setAttribute('aria-label',b.textContent+'. '+b.title);b.setAttribute('aria-pressed',+b.dataset.rate===rate);}
  }
  // Where there is room for one button only, it is the speed of now, and a press takes the next.
  rates.onclick=e=>{const b=e.target.closest('button');if(!b)return;const l=[...rates.children],one=l.filter(x=>x.offsetWidth).length<2,to=one?l[(l.indexOf(b)+1)%l.length]:b;pace(+to.dataset.rate);if(one)to.focus({preventScroll:true});draw();};
  function words(){old.clear();drawn=seen='';signs.setAttribute('aria-label',T('Подробнее о сутках'));signs.title=T('Подробнее о сутках');speeds(w&&stage());box.setAttribute('aria-label',T('Время суток'));knob.setAttribute('aria-label',T(w&&w.locked?'С ночной стороны на дневную':'Местное время в середине вида'));season.title=T('Время года');yearly.setAttribute('aria-label',T('Время года'));draw();}
  today.onclick=()=>{const a=stage();if(!a)return;pace(1);base=a.v.carried||0;if(a.v.now)a.v.now();else if(a.v.real!==undefined&&'sunny' in a.v&&a.v.real)a.v.sunny=true;else w.live=true;a.v.wake();drawn='';draw();setTimeout(draw,120);};
  let from_=12;knob.addEventListener('pointerdown',()=>{from_=seen?+seen.split(',')[0]:12;halt();held=true;pace(1);});for(const n of ['pointerup','pointercancel'])knob.addEventListener(n,()=>{held=false;});
  knob.addEventListener('input',()=>{const x=+knob.value;if(rate>1)pace(1);turn(x>=24?23.999:x);draw();});
  knob.addEventListener('keydown',e=>{const k={ArrowRight:.25,ArrowUp:.25,ArrowLeft:-.25,ArrowDown:-.25,PageUp:2,PageDown:-2}[e.key];if(!k)return;e.preventDefault();e.stopPropagation();pace(1);turn(day24(+knob.value+k));draw();});
  yearly.addEventListener('input',()=>turnYear(+yearly.value));
  yearly.addEventListener('keydown',e=>{const k={ArrowRight:5,ArrowUp:5,ArrowLeft:-5,ArrowDown:-5,PageUp:30,PageDown:-30}[e.key];if(!k)return;e.preventDefault();e.stopPropagation();turnYear(((+yearly.value+k)%360+360)%360);});
  sunny.onclick=toStar;knob.addEventListener('click',e=>{const p=pic.star,r=pic.getBoundingClientRect();if(p&&e.detail&&Math.hypot(e.clientX-r.left-p[0],e.clientY-r.top-p[1])<16&&Math.abs(+knob.value-from_)<.6)toStar();});
  signs.onclick=()=>signs.setAttribute('aria-expanded',box.classList.toggle('told-all'));
  const beat=setInterval(()=>{if(w&&rate===1&&!document.hidden)draw();},matchMedia('(pointer:coarse)').matches?400:220);
  return {box,hour:turn,pace,get rate(){return rate;},words,toStar,
    show(world){pace(1);hued=-1e9;w=world&&!world.rogue&&!/^(belt|ring|craft|hole|companion|cluster|nebula|galaxy)$/.test(world.kind||'')&&!(world.kind==='star'&&world.set==='mine')?{...world,live:false,star:world.kind==='star'}:null;box.classList.toggle('star',!!(w&&w.star));{const a=w&&stage();base=a&&a.v.carried||0;stood='';}rates.dataset.of='-';box.classList.toggle('fixed',!!(w&&w.locked));anchor=null;if(w)words();else box.hidden=true;},
    hide(){pace(1);w=null;box.hidden=true;},
    dispose(){pace(1);clearInterval(beat);if(sized)sized.disconnect();box.remove();}};
}
const api={mount,ratesOf,turnsOf,counted,face,light,hourAt,sunAt,overEarth,latOf,lonOf,dirOf,sense,height,daylight,lean,monthOf,partOf,lunar:m=>lunar(m)};
if(typeof module!=='undefined')module.exports=api;
window.GenesisDaytime=api;
// The lunar demo inside the main screen (examples/site/moon.js) keeps a clock of its own, for one meridian, and turns it
// only by its keys J and L, two hours a second: the panel shows the chosen hour at once and holds the key until the light is there.
const MERIDIAN=23.47314;
function lunar(m){
  const has=()=>!!(m.on&&m.canvas),lon=()=>MERIDIAN-(m.canvas.dataset.solarMinutes/60-12)*15;let aim=null,held='',beat=0;
  const press=k=>{if(k===held||!has())return;for(const [t,q] of [['keyup',held],['keydown',k]])if(q)m.canvas.dispatchEvent(new m.win.KeyboardEvent(t,{key:q,code:'Key'+q.toUpperCase(),bubbles:true,cancelable:true}));held=k;};
  const chase=()=>{if(!has()){clearInterval(beat);beat=0;return;}const x=wrap(lon()-aim)/15,k=held==='l'?(x>.03?'l':''):held==='j'?(x<-.03?'j':''):x>.08?'l':x<-.08?'j':'';press(k);if(!k){clearInterval(beat);beat=0;aim=null;}};
  const s={spinning:false,cam:{get dir(){return dirOf(m.pose.lat,m.pose.lon);}},get sunDir(){return dirOf(0,aim===null?lon():aim);},set sunDir(d){aim=lonOf(d);if(!beat)beat=setInterval(chase,30);}};
  return {m,has,stage:s,over:m.under&&m.under.over,wake(){}};
}
// A viewer that keeps the star to itself (the AIVERSE scene) needs two things for this panel: `state().sun`, the {lat, lon} it
// stands over, and `sunOver(lat, lon)`, which puts it there; `sunOver(null)` returns the real moment, when `state().sun.real` can be true.
// `behind`: how many degrees west the star has gone in truth since the picture was last given the date (0 without it).
// Two more give the slider of the year: `year`, {ls} or null where there are no seasons, and `season(ls)`.
// `pace(r)` runs the date of the whole scene r times faster than in truth, `now()` takes it back; `away`: days from now, `date`: the date in the picture (JD), `carried`: degrees the
// camera has fallen behind the ground meanwhile, `rounds()`: days of the shortest and the longest way round the body in view, or null.
const engines=new WeakMap();
function engine(v){
  if(engines.has(v))return engines.get(v);const at=()=>v.state();let to=null;const cam=(k,f=1)=>({get:()=>to&&k in to?to[k]/f:at()[k]/f,set:x=>{(to=to||{})[k]=x*f;}});
  const s={spinning:false,get orbit(){return !!at().orbit;},cam:Object.defineProperties({get dir(){const p={...at(),...to};return dirOf(p.lat,p.lon);},set dir(d){to={...to,lat:latOf(d),lon:lonOf(d)};}},{head:cam('heading',1/RAD),tilt:cam('tilt',1/RAD),dist:cam('distance')}),get eye(){const e=at().eye;return e&&dirOf(e.lat,e.lon);},get altitude(){return at().altitude;},get R(){return at().radius;},leave(){},get sunDir(){const p=at().sun||{lat:0,lon:0};return dirOf(p.lat,p.lon);},set sunDir(d){v.sunOver(latOf(d),lonOf(d));}};
  const e={engine:true,pace:v.pace&&(r=>v.pace(r)),now:v.now&&(()=>v.now()),get away(){return v.away||0;},get date(){return v.date;},get carried(){return v.carried||0;},rounds(){return v.rounds?v.rounds():null;},get behind(){return v.behind||0;},stage:s,get bodies(){return v.bodies;},wake(){const q=to;to=null;if(q)v.go(q);},go:o=>v.go(o),get real(){return at().sun&&at().sun.real!==undefined?true:undefined;},get sunny(){return !!(at().sun&&at().sun.real);},set sunny(on){if(on)v.sunOver(null);},get year(){return v.season&&v.year||null;},season:v.season&&(ls=>v.season(ls))};engines.set(v,e);return e;
}
const top=document.querySelector('.explore#top');
if(top){let view=null,moon=null;const at=()=>{const m=view&&window.GENESIS_EXPLORE&&window.GENESIS_EXPLORE.view;if(!m||!m.canvas||!m.canvas.dataset||!m.canvas.dataset.solarMinutes)return view;if(!moon||moon.m!==m)moon=lunar(m);return moon.has()?moon:view;};
  const clock=api.site=mount(top,{after:top.querySelector('.bar'),view:at});
  addEventListener('genesis:leave',()=>{view=null;clock.hide();});addEventListener('genesis:land',e=>{view=e.detail.view;clock.show(e.detail.world);});if(T.onchange)T.onchange(()=>clock.words());}
})();
