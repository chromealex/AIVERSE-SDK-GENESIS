// The ground of the Moon on the main screen comes from the lunar demo (moon/, a separate WebGL 2 and WebGPU build) until
// the shared scene has a Moon of its own (docs/world-viewer.md). From orbit the Moon is the one of GenesisSolar, like every
// other world, with the landing places of craft/moon.json. The demo loads unseen while the Moon stays chosen, takes over
// below LOWER in the same place and light once it is sharp, and hands the camera back above UPPER.
// dispose() removes its page, and the browser gives back all of its memory.
//
//   const view=GenesisMoon.mount(sky,{under,anchor,onFrame,onReady});   // under: the GenesisSolar view of the same Moon
//   view.state(); view.go({lat,lon,distance}); view.zoom(.8); view.home(); view.layout(anchor); view.speak(); view.dispose();
//
// The demo's files are not touched: its page has the same origin, so this file reads its telemetry and sends it the
// same mouse and key events a visitor would. Opened by itself, moon/ leads to the main screen (?alone keeps it).
(()=>{
'use strict';
const R=1737400,ORBIT=4200000,START=23.47314,LOW=R*1.1,RAD=Math.PI/180;     // ORBIT, START: how the demo opens
const disc=d=>Math.tan(Math.asin(R/(R+d)))/Math.tan(.36)/2,DISC=disc(ORBIT);     // its disc from a distance: radius over the shorter side of the frame
const clamp=(x,a,b)=>Math.max(a,Math.min(b,x)),turn=x=>((x+180)%360+360)%360-180;
const HIGH=700000;                                                             // above it the demo draws only the globe
const LOWER=600000,UPPER=1100000;                                              // here the demo takes the camera and gives it back; HIGH*1.15, where go() flies far ways, lies between
const apart=(a,b)=>{const p=a.lat*RAD,q=b.lat*RAD;return Math.acos(clamp(Math.sin(p)*Math.sin(q)+Math.cos(p)*Math.cos(q)*Math.cos((a.lon-b.lon)*RAD),-1,1));};
const calm=()=>matchMedia('(prefers-reduced-motion:reduce)').matches;
const LOOK=`
html,body{background:#000!important}
#clock,.signature,footer h1,footer .caption,#range,#level,#sun,#touchHud .hint,#touchHud .zoom,#boot,#stream{display:none!important}
main{background:none!important;padding:92px clamp(20px,2.6vw,60px) 22px!important}
html.card #guide{display:none!important}
header{justify-content:flex-end!important}#eva{top:208px!important;left:clamp(20px,2.6vw,60px)!important}
#eva,header,footer{transition:opacity .4s}html:not(.near) #eva,html:not(.near) header,html:not(.near) footer{opacity:0;visibility:hidden}
#eva,header,footer,#guide,#markerList,#orbitInfo,#lro{font-family:Geologica,system-ui,sans-serif!important}
#key{font:13px Geologica,system-ui,sans-serif!important}
.controls{flex-direction:column;align-items:flex-start!important;gap:8px!important;margin:0 auto 0 0;font-size:13px!important}
#eva [data-tool]{border-radius:99px!important;padding:0 18px!important;background:#0006!important}#guide{font-size:13px!important}
#markers span{width:calc(16px*var(--back,1));height:calc(16px*var(--back,1));left:calc(-8px*var(--back,1));top:calc(-8px*var(--back,1));font-size:calc(10px*var(--back,1))}
#markers span:empty{width:calc(8px*var(--back,1));height:calc(8px*var(--back,1));left:calc(-4px*var(--back,1));top:calc(-4px*var(--back,1))}#lro{font-size:calc(11px*var(--back,1))!important}
#orbitInfo{bottom:90px!important}
html.touch main{padding:64px 12px 66px!important}html.touch #eva{top:64px!important;left:12px!important}html.touch #touchHud{display:flex!important}
@media(max-height:560px){.controls{display:none!important}}
@media(max-width:600px){html main{padding-top:100px!important}html.touch #eva{top:100px!important}#key{display:none!important}
#touchHud .tools{position:fixed;left:12px;top:190px;bottom:auto;right:auto;display:flex;flex-direction:column;align-items:flex-start;gap:8px}#touchHud .rail{flex-direction:column!important}#touchHud [data-tool="4"]{display:none!important}
html.walking #touchHud .tools{top:252px}html.walking #touchHud .time{display:none}
#guide{margin-top:-24px;left:66px!important;max-width:220px!important}}`;

// ---- the demo's English lines in the language of the site (moon-words.js)
const LEGEND='Heights and images were measured by LRO, landing places come from catalogues. Small craters, stones, dust and some of the tracks near the ground are reconstructed.';
const ALIAS={zoom:'closer and farther','select / look':'select, look around',local:'local time'},MONTHS='jan feb mar apr may jun jul aug sep oct nov dec'.split(' ');
let book=null;
function open(){                                                               // the tables of one language, made once
  const W=window.GenesisMoonWords,L=T.locale,own=W[T.code]||W.en,line=new Map(),forms=[],unit=u=>{const f={};return (x,d)=>(f[d]=f[d]||new Intl.NumberFormat(L,{style:'unit',unit:u,minimumFractionDigits:d,maximumFractionDigits:d})).format(x);};
  W.en.forEach((e,i)=>{if(!e.includes('{}'))line.set(e,own[i]);else{const [a,b]=e.split('{}').map(x=>x.replace(/[.*+?^${}()|[\]\\]/g,'\\$&'));forms.push([new RegExp('^'+a+'(.+?)'+b+'$'),own[i]]);}});
  const terms=W.en.slice(W.en.indexOf('Lunar Module Impact'),W.en.indexOf('Rover')+1).concat('impact site','landing site').sort((a,b)=>b.length-a.length),names=Object.entries((W.names||{})[T.code]||{});
  const day=new Intl.DateTimeFormat(L,{day:'numeric',month:'short',year:'numeric',timeZone:'UTC'});
  return {code:T.code,line,forms,terms,names,day,km:unit('kilometer'),m:unit('meter'),speed:unit('kilometer-per-second')};
}
const digits=x=>(x.split('.')[1]||'').length;
function name(t){                                                              // "Yutu-2 Rover (estimated place, October 2020)"
  const m=/^(.+?) \((.+)\)$/.exec(t);if(m)return `${name(m[1])} (${book.line.get(m[2])||name(m[2])})`;
  const term=T.code==='en'?null:book.terms.find(x=>t.endsWith(' '+x));let who=term?t.slice(0,-term.length-1):t;
  for(const [a,b] of book.names)who=who.replace(new RegExp('(^| )'+a+'(?![a-z])'),'$1'+b);
  return term?who+(/zh|ja/.test(T.code)?' ':', ')+book.line.get(term):who;
}
function part(t){
  t=ALIAS[t]||t;let m=book.line.get(t);if(m!=null)return m;
  if((m=/^(\d{4}) ([a-z]{3}) (\d\d)$/.exec(t))&&MONTHS.includes(m[2]))return book.day.format(Date.UTC(m[1],MONTHS.indexOf(m[2]),m[3]));
  if((m=/^([\d.]+) (km\/s|km|m)$/.exec(t)))return book[{km:'km',m:'m','km/s':'speed'}[m[2]]](+m[1],digits(m[1]));
  if((m=/^(\d+) km altitude$/.exec(t)))return part(`altitude ${m[1]} km`);
  if((m=/^([≈↗]) (.+)$/.exec(t)))return m[1]+' '+name(m[2]);
  for(const [re,own] of book.forms)if((m=re.exec(t)))return own.replace('{}',()=>part(m[1]));
  return /[a-z]/i.test(t)?name(t):t;
}
function say(t){
  if(!t||!window.GenesisMoonWords)return t;if(!book||book.code!==T.code)book=open();
  const all=book.line.get(ALIAS[t]||t);if(all!=null)return all;const s=/^(.+) Stationary · (Checked .+)$/.exec(t);if(s)return `${say(s[1])} ${part('Stationary')} · ${part(s[2])}`;
  if(t.includes(' · ')&&!book.forms.some(([re])=>re.source.includes(' · ')&&re.test(t)))return t.split(/( +· +)/).map((x,i)=>i%2?x:part(x.trim())).join('');
  return part(t);
}

class Moon{
  constructor(sky,o){
    this.sky=sky;this.o=o;this.under=o.under;this.anchor={x:.5,y:.5,radius:.4,...o.anchor};this.on=false;this.pose={lat:.67416,lon:START,distance:ORBIT,altitude:ORBIT,heading:0,tilt:0};
    const f=this.frame=document.createElement('iframe');f.title=T('Луна');f.allow='autoplay';
    f.style.cssText='position:absolute;inset:0;width:100%;height:100%;border:0;opacity:0;pointer-events:none;transform-origin:50% 50%;background:#000;transition:opacity '+(calm()?0:.7)+'s';
    const q=new URLSearchParams(),mine=new URLSearchParams(location.search);for(const k of ['gfx','profile'])if(mine.get('moon-'+k))q.set(k,mine.get('moon-'+k));   // ?gfx= of an old link becomes ?moon-gfx= at the root
    if(this.under&&this.under.live)this.under.live.spinning=false;try{const s=this.under.eye().sun,hour=12+turn(START-Math.atan2(-s[2],s[0])/RAD)/15;q.set('time',(((hour%24)+24)%24).toFixed(3));}catch(e){}
    f.src='moon/?'+q;sky.append(f);this.watch=setInterval(()=>this.enter(),40);this.place();
  }
  // ---- the demo's page: also after it reloads itself on another backend
  enter(){
    const w=this.frame.contentWindow,d=this.frame.contentDocument,c=d&&d.getElementById('canvas');if(!c||!w.Module||!w.Module.projectSites||!d.head)return;
    if(c!==this.canvas){this.canvas=c;this.win=w;this.doc=d;this.loaded=false;if(window.GenesisDetail)window.GenesisDetail.watch(w);this.dress();}
    if(!this.loaded&&d.getElementById('boot').hidden&&c.dataset.pose)this.loaded=true;
    d.documentElement.classList.toggle('card',!!this.sky.closest('.crafts'));           // the card of the site tells the same
    if(this.loaded&&!this.on&&!this.meeting&&(this.low||this.target)){this.meeting=true;this.tries=0;this.meet().catch(e=>console.warn(e)).then(()=>{this.meeting=false;});}
    else if(this.on&&!this.tracking&&this.pose.distance>UPPER)this.yield();
  }
  // The solar view sets off for a landing place: the demo goes there unseen meanwhile, or flies itself if it is on the screen.
  land(at){if(this.on)this.go(at);else this.target=at;}
  get low(){const s=this.under&&this.under.state&&this.under.state();return !s||!s.orbit&&s.distance<LOWER;}
  // The camera goes back to the Moon of the main screen, at the same place and in the same light.
  yield(){
    const f=this.frame,u=this.under,s=this.state(),up=this.rising;if(!u||!u.el)return;this.on=this.rising=false;this.going=null;f.style.pointerEvents='none';u.el.hidden=false;
    u.go({lat:s.lat,lon:s.lon,distance:s.distance,heading:s.heading,tilt:clamp(s.tilt,0,60)});if(up&&u.rise)u.rise();u.wake();f.style.opacity=0;this.sky.classList.remove('moon');if(this.o.onYield)this.o.onYield(this);
  }
  dress(){
    const d=this.doc,w=this.win,M=w.Module,css=d.createElement('style'),font=d.createElement('link');css.textContent=LOOK;font.rel='stylesheet';
    font.href='https://fonts.googleapis.com/css2?family=Geologica:wght@400;500&display=swap';d.head.append(font,css);
    const pose=M.lunarPose,sites=M.projectSites,at=M.siteAt;
    M.lunarPose=(...a)=>{pose(...a);Object.assign(this.pose,{distance:a[2],lat:a[6],lon:a[7],altitude:a[10]===undefined?a[2]:a[10]});this.tell();};
    M.projectSites=(...a)=>{Object.assign(this.pose,{heading:-a[2]/RAD,tilt:90-a[3]/RAD});return sites(...a);};
    M.siteAt=(...a)=>this.aim===undefined?at(...a):this.aim;
    w.addEventListener('keydown',e=>{if(e.key!=='Escape')return;e.stopImmediatePropagation();e.preventDefault();if(d.documentElement.classList.contains('walking'))this.key('f','KeyF');else this.home();},true);
    const run=d.getElementById('boost');if(run)run.after(' faster');this.lines=new WeakMap();this.speak();
    new w.MutationObserver(list=>this.words(new Set(list.flatMap(m=>m.type==='characterData'?[m.target]:[...m.addedNodes])))).observe(d.body,{subtree:true,childList:true,characterData:true});this.place();
  }
  tell(){if(!this.said)this.said=requestAnimationFrame(()=>{this.said=0;if(this.dead)return;this.place();if(this.on&&this.o.onFrame)this.o.onFrame(this);});}
  get tracking(){return !!this.doc&&this.doc.body.classList.contains('tracking');}   // the camera flies with LRO
  // ---- taking over
  async until(test,ms){const end=performance.now()+ms;while(!this.dead&&performance.now()<end){if(test())return true;await new Promise(ok=>setTimeout(ok,60));}return false;}
  get sharp(){let o;try{o=JSON.parse(this.canvas.dataset.orbitTiles||'{}');}catch(e){return false;}return !!o.visible&&o.visible.length>0&&o.visible.every(i=>o.loaded.includes(i)||o.failed.includes(i));}
  // What detail.js shows: the demo on its way, then its pictures from orbit and the ground of a landing place.
  get loading(){
    const d=this.doc,bar=d&&d.querySelector('#boot progress');if(!this.on&&!this.low)return null;if(!this.loaded)return {share:bar?.6*Math.min(1,(+bar.value||0)/3):0};
    let o={};try{o=JSON.parse(this.canvas.dataset.orbitTiles||'{}');}catch(e){}const all=o.visible||[],have=all.filter(i=>o.loaded.includes(i)||o.failed.includes(i)).length,part=all.length?have/all.length:1;
    if(!this.on)return {share:.6+.4*part};
    const ground=this.pose.distance<=650000&&!this.win.Module.surfaceReady,f=ground&&window.GenesisDetail.arriving(this.win),share=Math.min(part,ground?f?f.share*.9:.9:1);
    return share<1?{share,lost:ground&&d.getElementById('stream').textContent===say('Surface unavailable. Retrying…')}:null;
  }
  get still(){const p=JSON.stringify(this.pose);if(p!==this.last){this.last=p;this.since=performance.now();}return performance.now()-this.since>250;}
  async meet(){                                                                // the solar view stops its slow turn first, so both show one place in one light
    const page=this.canvas,live=this.under&&this.under.live;if(live)live.spinning=false;await this.light();const goal=this.target;this.target=null;const s=goal?{...goal,orbit:false,tilt:0}:this.under&&this.under.state?this.under.state():null,cam=live&&live.cam;
    if(s&&isFinite(s.lat)){if(cam){live.north=-this.pose.heading*RAD;if(!goal)live.turnTo={head:live.north,tilt:cam.tilt};this.under.wake();}await this.go({lat:s.lat,lon:s.lon,distance:s.orbit?ORBIT:clamp(s.distance,.02,ORBIT)});}
    if(this.pose.distance<650000)await this.until(()=>this.win.Module.surfaceReady&&this.still,15000);else await this.until(()=>this.sharp&&this.still,12000);
    if(goal)await this.until(()=>this.target||!this.under||!this.under.live.guest||!this.under.live.guest.flight,30000);       // the flight above it ends first
    if(this.dead||this.on||page!==this.canvas||!this.low||this.target)return;
    const now=this.under&&this.under.state?this.under.state():null;                    // the visitor moved on meanwhile: follow once more
    if(s&&now&&(Math.abs(turn(now.lon-s.lon))+Math.abs(now.lat-s.lat)>.5||Math.abs(Math.log(now.distance/s.distance))>.1)&&(this.tries=(this.tries||0)+1)<12)return this.meet();
    if(now&&Math.abs(Math.log(now.distance/this.pose.distance))>.2)return;             // it has not come down yet: enter() sends it on
    if(cam&&now){live.turnTo={head:-this.pose.heading*RAD,tilt:this.pose.tilt*RAD};this.under.wake();await this.until(()=>Math.abs(this.under.state().tilt-this.pose.tilt)<1,1500);if(this.dead||this.on||!this.low)return;}
    this.on=true;this.sky.classList.add('moon');this.place();this.frame.style.opacity=1;this.frame.style.pointerEvents='';if(this.o.onReady)this.o.onReady(this);this.tell();
    setTimeout(()=>{if(!this.dead&&this.on&&this.under)this.under.el.hidden=true;},calm()?0:800);    // out of sight it draws nothing
  }
  // In the overview the disc stands where the other worlds stand. The frame fills the screen by the time the disc reaches
  // its edge, or the Moon would be cut there.
  place(){
    const w=this.sky.clientWidth,h=this.sky.clientHeight,a=this.anchor,p=this.pose;if(!w||!h)return;const ease=x=>x*x*(3-2*x),far=this.tracking?0:1;
    const t=far*ease(clamp((.49-disc(p.distance))/(.49-DISC),0,1)),pale=far*ease(clamp(Math.log(p.distance/LOW)/Math.log(ORBIT/LOW),0,1));
    const k=1+(a.radius*h/(DISC*Math.min(w,h))-1)*t,css=t?`translate(${((a.x-.5)*w*t).toFixed(2)}px,${((a.y-.5)*h*t).toFixed(2)}px) scale(${k.toFixed(5)})`:'';
    if(css!==this.css){this.css=css;this.frame.style.transform=css;}
    // From afar the demo is paler than the other worlds of the screen; the difference fades out before the ground is near.
    if(this.canvas){const l=pale?`brightness(${(1-.15*pale).toFixed(3)}) contrast(${(1+.35*pale).toFixed(3)}) sepia(${(.12*pale).toFixed(3)})`:'';if(l!==this.look){this.look=l;this.canvas.style.filter=l;}}
    if(this.doc){const e=this.doc.documentElement;e.classList.toggle('near',!this.state().orbit&&(p.distance<LOW||this.tracking));const b=(1/k).toFixed(3);if(b!==this.back){this.back=b;e.style.setProperty('--back',b);}}
  }
  // ---- the visitor's own mouse and keys
  mouse(type,o={}){const c=this.canvas,x=c.clientWidth/2,y=c.clientHeight/2,E=type==='wheel'?this.win.WheelEvent:this.win.MouseEvent;c.dispatchEvent(new E(type,{bubbles:true,cancelable:true,view:this.win,clientX:x,clientY:y,screenX:x,screenY:y,button:0,...o}));}
  key(key,code){for(const t of ['keydown','keyup'])setTimeout(()=>{if(!this.dead)this.canvas.dispatchEvent(new this.win.KeyboardEvent(t,{key,code,bubbles:true,cancelable:true}));},t==='keyup'?80:0);}
  frames(n=1){return new Promise(ok=>{const f=()=>n-->0&&!this.dead?requestAnimationFrame(f):ok();f();});}
  // Straight down the middle: without a pointer the demo does not hold the zoom to the point under it.
  zoom(f){if(!this.canvas||!(f>0))return;this.win.dispatchEvent(new this.win.Event('blur'));this.mouse('wheel',{deltaY:Math.log(f)*100/.16});}
  async click(aim){this.aim=aim;this.mouse('mousemove');await this.frames(2);this.mouse('mousedown',{buttons:1});await this.frames(2);this.mouse('mouseup');await this.frames(4);this.aim=undefined;}
  async reach(distance,ok){                                                       // the demo eases towards its own goal: send the whole way once, then wait for it
    const d=clamp(distance,.02,ORBIT),there=()=>Math.abs(Math.log(d/this.pose.distance))<.01;
    for(let left=Math.log(d/this.pose.distance);Math.abs(left)>1e-6&&ok();){const part=clamp(left,-3,3);left-=part;this.zoom(Math.exp(part));await this.frames(2);}
    await this.until(()=>!ok()||there(),20000);
  }
  async go(o){
    if(!this.canvas)return this;const M=this.win.Module,all=M.sites,me=this.going={},ok=()=>!this.dead&&me===this.going;if(this.tracking){this.home();await this.until(()=>!this.tracking,4000);}
    this.rising=false;
    // A place out of sight of a low camera: the demo would build its ground in one frame and stand still. From above it builds it piece by piece.
    if(o.lat!==undefined&&this.pose.distance<HIGH&&apart(this.pose,{lat:o.lat,lon:o.lon??this.pose.lon})*R>20000){o={distance:this.pose.distance,...o};await this.reach(HIGH*1.15,ok);if(!ok())return this;}
    if(o.lat!==undefined||o.lon!==undefined){
      const lat=o.lat??this.pose.lat,lon=o.lon??this.pose.lon;let i=all.findIndex(s=>Math.hypot(s[2]-lat,turn(s[3]-lon)*Math.cos(lat*RAD))<.02);
      if(i>=0)await this.click(i);
      else{                                                                       // any other place: the catalogue lends one entry for a moment
        i=all.findIndex(s=>!M.hardware[s[5]]);const list=all.slice();list[i]=all[i].slice();list[i][2]=lat;list[i][3]=lon;
        M.sites=list;await this.click(i);M.sites=all;if(ok())await this.click(-1);
      }
    }
    if(o.distance&&ok()){if(o.hour!==undefined)this.day(this.pose.lon,o.hour,ok);await this.reach(o.distance,ok);}
    return this;
  }
  // The visitor may have turned the Sun of the solar view since the demo began to load.
  async light(){try{const s=this.under.eye().sun;await this.day(START,12+turn(START-Math.atan2(-s[2],s[0])/RAD)/15,()=>true,.3);}catch(e){}}
  // Daylight at a place: holds the demo's key of time, two hours a second, until the Sun is up there.
  async day(lon,hour,ok,near=4){
    const turn=x=>((x+12)%24+24)%24-12,left=()=>turn(hour-this.canvas.dataset.solarMinutes/60-turn((lon-START)/15));   // the demo's clock stands at START
    const need=left();if(!isFinite(need)||Math.abs(need)<near)return;const e=need>0?{key:'l',code:'KeyL'}:{key:'j',code:'KeyJ'},send=t=>this.canvas.dispatchEvent(new this.win.KeyboardEvent(t,{...e,bubbles:true,cancelable:true}));
    send('keydown');await this.until(()=>!ok()||left()*need<=0||Math.abs(left())<.15,9000);if(!this.dead)send('keyup');
  }
  home(){this.going=null;this.rising=true;this.key('Home','Home');return this;}
  // The demo's Home turns the camera in one frame. The way out by the wheel is smooth; Home only ends a walk or a flight with LRO.
  rise(){if(calm()||this.tracking||this.doc&&this.doc.documentElement.classList.contains('walking'))return this.home();this.go({distance:ORBIT});this.rising=true;return this;}
  // ---- what the main screen asks of any viewer
  get far(){return ORBIT;}
  state(){const p=this.pose,l=this.tracking;return {...p,altitude:l?100000:p.altitude,orbit:!l&&p.distance>ORBIT*.98,body:'moon'};}
  layout(a){Object.assign(this.anchor,a);this.place();}
  interact(on=true){this.frame.style.pointerEvents=on&&this.on?'':'none';return this;}
  wake(){}
  get caption(){return say(LEGEND);}
  // The demo writes its cards and labels in English and as it goes: every line is replaced before it is drawn.
  speak(){this.words([this.doc&&this.doc.body]);}
  words(roots){if(!this.doc)return;
    const put=n=>{if(!n.parentNode||/^(SCRIPT|STYLE)$/.test(n.parentNode.nodeName))return;let was=this.lines.get(n);if(!was||n.nodeValue!==was.out){was={text:n.nodeValue};this.lines.set(n,was);}
      const m=/^(\s*)([^]*?)(\s*)$/.exec(was.text);was.out=m[1]+say(m[2])+m[3];if(n.nodeValue!==was.out)n.nodeValue=was.out;};
    for(const e of roots){if(!e)continue;if(e.nodeType===3){put(e);continue;}const walk=this.doc.createTreeWalker(e,4);let n;while((n=walk.nextNode()))put(n);}
  }
  // The solar view takes the Moon back at the same place, for the camera that flies on to another world.
  dispose(){
    if(this.dead)return;const f=this.frame,u=this.under,on=this.on,s=this.state();this.dead=true;this.on=false;clearInterval(this.watch);cancelAnimationFrame(this.said);f.style.pointerEvents='none';this.sky.classList.remove('moon');
    if(u&&u.el){u.el.hidden=false;if(on&&!s.orbit&&u.go)u.go({lat:s.lat,lon:s.lon,distance:Math.max(s.distance,2e5),heading:s.heading,tilt:clamp(s.tilt,0,60)});u.wake();}
    const end=()=>f.remove();this.win=this.doc=this.canvas=this.frame=null;if(on&&!calm()){f.style.transition='opacity .3s';f.style.opacity=0;setTimeout(end,320);}else end();
  }
}
window.GenesisMoon={mount:(sky,o)=>new Moon(sky,o)};
})();
