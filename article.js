// The atlas of the chosen world, the «Atlas» tab of the main screen: a flight round the living planet. Every chapter is one
// screen of scrolling, and the camera flies to what it tells about; the strip of pictures below leads to any chapter.
//   const article=GenesisArticle(element,{gauges,worlds,family,visit,dive,view,ring,open,onpick});
//   article.show(world, species);  article.shelf(world): only the worlds at hand, for a page of another hand;  article.leave();  article.speak();   the page's words in another language: speak()
// view() is the viewer when it shows the article's world, else null; dive(world,{lat,lon,distance}) leaves the article for a
// place, visit(world,i) for a place of the world's own list; ring() are the worlds of the wheel, for the strip of a phone.
// The text comes from stories/<language>.json, the numbers are the panel of the main screen itself (it moves in here),
// places from the world, spacecraft from craft/<body>.json, life from alive.js and atlas/life.js, the past and the future from atlas/time.js.
(()=>{
'use strict';
const V=window.GENESIS_V||'',S=window.SITE,esc=s=>String(s??'').replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
const calm=matchMedia('(prefers-reduced-motion:reduce)').matches,thin=()=>(window.GENESIS_TALL||(window.GENESIS_TALL=matchMedia('(max-width:820px),(max-width:1100px) and (orientation:portrait)'))).matches;
const once={};
const json=u=>once[u]=once[u]||fetch(u+V).then(r=>r.ok?r.json():null).catch(()=>null);
const script=u=>once[u]=once[u]||new Promise((ok,no)=>{const s=document.createElement('script');s.src=u+V;s.onload=ok;s.onerror=()=>{delete once[u];no(new Error(u));};document.head.append(s);});
const year=s=>s?String(s).slice(0,4):'';
const RAD=Math.PI/180,clamp=(x,a,b)=>Math.max(a,Math.min(b,x)),dot=(a,b)=>a[0]*b[0]+a[1]*b[1]+a[2]*b[2],cross=(a,b)=>[a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]],
  unit=v=>{const l=Math.hypot(...v)||1;return v.map(x=>x/l);},dirOf=(lat,lon)=>{const a=lat*RAD,o=lon*RAD;return [Math.cos(a)*Math.cos(o),Math.sin(a),-Math.cos(a)*Math.sin(o)];};
// Where the camera stands while a story is told, story by story: [latitude, longitude, distance in km], or the number of the
// world's own place that tells the same (its separate chapter is dropped then). null: a side of its own (around).
const STOPS={
  sun:[null,1,0],mercury:[[10,40,4200],3,2],venus:[null,[5,-60,6500],[-7.5,-56,3000],null],
  earth:[[-22,120,3800],[5,-150,10500],[29,86.5,3000],[-4,-61,4200]],
  moon:[null,[32,-16,2400],[0,180,4200],[-86,0,1100]],
  mars:[[82,-30,3000],[24,-62,2300],0,1,[-5.4,137.8,700]],
  ceres:[null,0],vesta:[null,0],phobos:[0],jupiter:[null,1,null],io:[null,2],europa:[1,3],ganymede:[null,2],callisto:[0,null],
  saturn:[[24,-40,270000],null,[84,0,60000,45000]],titan:[null,1,0],enceladus:[0,null],mimas:[0],iapetus:[0,2],uranus:[null,null,1],triton:[null,[-57,28,300]],pluto:[null,0,null],charon:[0],
};
// A story without a place of its own is told beside another side of the world each time, near enough for it to fill the picture. A world that
// always turns the same face to its star is met on that face, whose middle is the meridian 0.
const around=(w,i)=>{if(!(w.radiusKm>0)||['star','belt','craft','hole'].includes(w.kind)||w.swarm)return null;const a=[[14,-52],[-16,38],[24,110],[-9,-145],[5,0]][i%5],face=w.locked||w.id==='moon';return [a[0],face?a[1]*(Math.abs(a[1])>90?.35:1):a[1],Math.round(w.radiusKm*1.25*100)/100];};
// The height of Olympus Mons along the line from west to east (MOLA), every 16 km from 320 km west of the top, km; and Everest beside it.
const OLYMPUS=[0,.8,2.5,5,7.1,7.7,8.2,9,9.9,10.8,11.6,12.6,13.7,15.1,16.1,17.6,18.6,19.6,19.9,19.2,18.5,18.4,18.5,20,19.7,18.7,17.3,15.7,14.1,12.3,10.9,9.3,7.6,6.2,4.9,3.1,2,1.4,1.1,.8,0];
const FIGURES={mars:{2:t=>{const y=h=>112-h*4.1,k=5.3,km=T('км');return `<svg viewBox="0 0 330 142" role="img" aria-label="${esc(t+': 21,9 '+km+'; '+T('Эверест')+': 8,8 '+km)}"><path fill="#e58b53" d="M8 112L${OLYMPUS.map((h,i)=>`${8+i*k} ${y(h).toFixed(1)}`).join('L')}L220 112Z"/><path fill="#a9b9e8" d="M250 112L268 ${y(6.2)}L276 ${y(8.8)}L285 ${y(5.6)}L304 112Z"/><path stroke="#ffffff70" d="M0 112.5H330"/><g fill="#fff" text-anchor="middle"><text x="114" y="17" font-size="17" font-weight="600">${esc(T.num(21.9,1))} ${esc(km)}</text><text x="277" y="66" font-size="15" font-weight="600">${esc(T.num(8.8,1))} ${esc(km)}</text><text x="114" y="133" font-size="13">${esc(t)}</text><text x="277" y="133" font-size="13">${esc(T('Эверест'))}</text></g></svg>`;}}};
const ICON={numbers:'<circle cx="32" cy="32" r="19" fill="none" stroke="#ffffff30" stroke-width="6"/><path d="M32 13a19 19 0 0 1 17 28" fill="none" stroke="var(--star)" stroke-width="6" stroke-linecap="round"/><circle cx="32" cy="32" r="5" fill="#fff"/>',
  living:'<g fill="none" stroke="#9fe0b8" stroke-width="2.6" stroke-linecap="round"><path d="M32 54V40M32 40C32 30 16 30 16 18M32 40C32 30 48 30 48 18M32 40V16"/></g><g fill="#d6ffe5"><circle cx="16" cy="15" r="4.5"/><circle cx="32" cy="12" r="4.5"/><circle cx="48" cy="15" r="4.5"/></g>',
  chance:'<path d="M32 54C32 44 32 38 34 32" stroke="#9fe0b8" stroke-width="3" fill="none" stroke-linecap="round"/><path d="M34 33C18 34 13 24 13 14C27 13 35 21 34 33Z" fill="#9fe0b8"/><path d="M33 42C42 42 49 36 51 28C41 27 34 33 33 42Z" fill="#6cc493"/>',
  beasts:'<path transform="translate(-1 8) scale(.5)" fill="#f0c08c" d="M22 40C30 30 46 32 60 32C78 32 88 26 96 16C98 10 104 10 108 13L122 20C124 24 121 27 116 27L108 28C106 40 100 46 97 50L99 76H92L88 56C76 60 62 58 50 56L42 64L44 76H37L33 62C26 56 24 50 26 44L20 58Z"/>',
  chain:'<g fill="none" stroke="#dfe6f7" stroke-width="3"><rect x="6" y="24" width="22" height="14" rx="7"/><rect x="36" y="24" width="22" height="14" rx="7"/><path d="M22 31H42" stroke="#ffd98a" stroke-linecap="round"/></g>',
  craft:'<g fill="none" stroke="#dfe6f7" stroke-width="2.6"><path d="M24 24h16v16H24zM24 32H6v-7h12v14M40 32h18v-7H46v14M32 24V12"/></g>'};
// The map a place is cut out of for the strip; earth.webp is made of the photo of the land, Sentinel-2 (examples/planets/earth-photo.jpg).
const flat=w=>w.solar||w.set==='solar'?w.id==='earth'?['earth.webp']:w.id==='mars'?['atlas/mars/globe/color.jpg']:[`solar/${w.id}/globe/color.jpg`,`solar/${w.id}/color.jpg`]:[];
const picture=u=>new Promise(ok=>{const i=new Image();i.onload=()=>ok(i);i.onerror=()=>ok(null);i.src=u+V;});
// A long text says its first thought at once, the rest is folded.
const fold=t=>{const l=t.replace(/([.!?])\s+|([。！？])(?!$)/g,(m,a,b)=>(a||b)+'\n').split('\n');let n=1;const wide=/[\u3040-\u9fff]/.test(t),least=wide?34:80;while(n<l.length&&l.slice(0,n).join(' ').length<least)n++;const j=x=>x.join(wide?'':' ');
  return l.length-n<1?`<p>${esc(t)}</p>`:`<p>${esc(j(l.slice(0,n)))}</p><details><summary>${esc(T('Подробнее'))}</summary><p>${esc(j(l.slice(n)))}</p></details>`;};
window.GenesisArticle=function(el,{gauges,worlds,family,visit,dive,view,ring,open,onpick,age}){
  const box=el.parentNode,home=gauges.parentNode,after=gauges.nextSibling;let now=null,turn=0,life=null,time=null,watch=[],aged=false;
  const make=(cls,tag='nav')=>{const e=document.createElement(tag);e.className=cls;e.hidden=true;el.after(e);return e;},film=make('film glass'),dock=make('dock glass'),pins=make('pins','div');
  const scroller=()=>thin()?document.scrollingElement:el;
  const port=()=>thin()?innerHeight:el.clientHeight,topOf=e=>e.getBoundingClientRect().top-(thin()?0:el.getBoundingClientRect().top)+scroller().scrollTop;
  // ---- the scroll goes from chapter to chapter: one push of the wheel, one key, one swipe is one chapter, never a stop between
  // two. A chapter taller than the screen is first read to its end. Fingers are served by the browser itself (scroll-snap in
  // article.css), the wheel and the keys here.
  let going=0,goal=null,rest=0,touched=false;const root=document.documentElement;
  const stopGlide=()=>{cancelAnimationFrame(going);going=0;goal=null;root.classList.remove('gliding');};
  function slideTo(to,ms=620){                // to(): where, asked at every frame, for a chapter may still grow while it loads
    stopGlide();clearTimeout(rest);const b=scroller(),from=b.scrollTop,t0=performance.now();goal=to;root.classList.add('gliding');
    if(calm||document.hidden||Math.abs(to()-from)<1){b.scrollTop=to();stopGlide();return;}
    (function step(){const t=Math.min(1,(performance.now()-t0)/ms),k=t<.5?4*t*t*t:1-Math.pow(2-2*t,3)/2;b.scrollTop=from+(to()-from)*k;if(t<1)going=requestAnimationFrame(step);else{stopGlide();place();}})();
  }
  const tall=s=>s.offsetHeight>port()+24,limits=s=>{const a=topOf(s);return [a,tall(s)?a+s.offsetHeight-port():a];};
  const bring=(s,end)=>slideTo(()=>limits(s)[end?1:0]);
  let kept=null;const place=()=>{if(list.length)follow();kept=current&&list.includes(current)?{s:current,off:scroller().scrollTop-topOf(current)}:null;};      // the chapter in sight stays where it is while others grow
  const grown=new ResizeObserver(()=>{for(const s of list)s.classList.toggle('tall',tall(s));if(going||!kept||touched||!kept.s.isConnected)return;const [a,z]=limits(kept.s);scroller().scrollTop=clamp(a+kept.off,a,z);});
  function step(d){                          // to the neighbour, from its near edge
    const s=current,n=s&&list[list.indexOf(s)+d];if(!s)return;const [a,z]=limits(s),y=scroller().scrollTop;
    if(d>0&&y<a-4)return bring(s);if(n)bring(n,d<0);else slideTo(()=>limits(s)[d>0?1:0],260);
  }
  const room=d=>{if(!current)return 0;const [a,z]=limits(current),y=scroller().scrollTop;return d>0?Math.max(0,z-y):Math.max(0,y-a);};    // what is left to read in this chapter
  function settle(){if(!now||going||touched||!current||matchMedia('(pointer:coarse)').matches)return;const [a,z]=limits(current),y=scroller().scrollTop;if(y<a-2)bring(current);else if(y>z+2)bring(current,true);else place();}
  const later=()=>{if(!going){clearTimeout(rest);rest=setTimeout(settle,180);}};el.addEventListener('scroll',later,{passive:true});addEventListener('scroll',later,{passive:true});
  addEventListener('touchstart',()=>{touched=true;stopGlide();},{passive:true});for(const n of ['touchend','touchcancel'])addEventListener(n,()=>{touched=false;later();},{passive:true});
  // The push of a wheel. A trackpad goes on by itself for a second after the fingers left: its steps come close together and
  // fade, and all of them are still the same push. A pause, a turn back or a clear rise of the speed begins the next one; what goes on fading after a stall of the page does not.
  const push={last:0,sizes:[],sign:0,did:'',began:0};
  function pushed(delta,time){              // sizes are per frame: a page that stalled gets several steps as one
    const gap=time-push.last,size=Math.abs(delta)*(gap<140?16/clamp(gap,16,140):1),sign=Math.sign(delta),p=push,seen=p.sizes,mean=seen.reduce((a,b)=>a+b,0)/(seen.length||1),last=seen[seen.length-1]||0;if(gap>140)p.pause=last||1;
    const fresh=gap>380||p.pause&&size>=p.pause*.97&&size>2||sign!==p.sign||time-p.began>500&&seen.length>=4&&size>14&&size>mean*1.6&&size>last*1.15;
    if(fresh){p.pause=0;p.sizes=[];p.did='';p.began=time;p.sign=sign;}p.last=time;p.sizes.push(size);if(p.sizes.length>6)p.sizes.shift();return fresh;
  }
  const within=(t,d)=>{for(let e=t;e&&e!==el&&e!==box&&e.nodeType===1;e=e.parentNode)if(e.scrollHeight>e.clientHeight+4&&/auto|scroll/.test(getComputedStyle(e).overflowY)&&(d>0?e.scrollTop<e.scrollHeight-e.clientHeight-1:e.scrollTop>1))return true;return false;};
  let ease=0,want=0;
  function read(d){                          // inside a tall chapter, up to its edge
    const b=scroller(),[a,z]=limits(current);want=clamp((ease?want:b.scrollTop)+d,a,z);if(ease)return;
    (function go(){const l=want-b.scrollTop;if(going||Math.abs(l)<1){if(!going)b.scrollTop=want;ease=0;place();return;}const was=b.scrollTop;b.scrollTop=was+(calm?l:Math.sign(l)*Math.max(1,Math.abs(l)*.28));ease=b.scrollTop===was?0:requestAnimationFrame(go);})();
  }
  box.addEventListener('wheel',e=>{
    if(!now||!list.length||e.ctrlKey||e.defaultPrevented||Math.abs(e.deltaX)>Math.abs(e.deltaY)||!e.deltaY)return;const d=e.deltaY*(e.deltaMode===1?30:e.deltaMode===2?port():1),fresh=pushed(d,e.timeStamp),p=push;
    if((fresh||p.did==='inner')&&within(e.target,d)){p.did='inner';return;}
    e.preventDefault();if(going)return void(p.did=p.did||'step');
    if(p.did==='step'||p.did==='inner')return;
    if(p.did==='read'){if(room(d)>1)read(d);return;}
    if(room(d)>4){p.did='read';read(d);}else{p.did='step';step(Math.sign(d));}
  },{passive:false});
  addEventListener('keydown',e=>{
    if(!now||!list.length||e.defaultPrevented||e.ctrlKey||e.metaKey||e.altKey)return;const t=e.target,k=e.key,on=t.closest?t:document.body;
    if(on.closest('input,select,textarea,[contenteditable],[role=listbox],[role=slider]')||k===' '&&on.closest('button,a,summary'))return;
    const d={ArrowDown:1,PageDown:1,ArrowUp:-1,PageUp:-1,' ':e.shiftKey?-1:1}[k];if(!d&&k!=='Home'&&k!=='End')return;e.preventDefault();if(e.repeat&&going)return;
    if(!d)return bring(list[k==='Home'?0:list.length-1]);if(going)return;
    if(room(d)>4)read(d*(k.startsWith('Arrow')?140:port()*.85));else step(d);
  });
  const near=(e,fn)=>{const io=new IntersectionObserver(es=>{if(es.some(x=>x.isIntersecting)){io.disconnect();fn();}},{root:thin()?null:el,rootMargin:'700px 0px'});io.observe(e);watch.push(()=>io.disconnect());};
  // ---- chapters and the strip of their pictures
  let list=[],current=null;
  function part(id,title,html='',o={}){const s=document.createElement('section');s.id='a-'+id;s.className='part '+(o.dense?'dense ':'')+id.replace(/\d+$/,'');s.innerHTML=`<div class="words">${title?`<h3>${esc(title)}</h3>`:''}${html}</div>`;s.words=s.firstChild;s.pose=o.pose||null;s.film=o.film||null;el.append(s);return s;}
  let map=null;
  function strip(){
    const all=[...el.querySelectorAll('.part')].filter(s=>!s.hidden);list=all;const shown=all.filter(s=>s.film);film.hidden=shown.length<2;
    film.setAttribute('aria-label',T('Содержание статьи'));
    film.innerHTML=shown.map(s=>`<button type="button" data-to="${s.id}"${s.film.at?` data-at="${s.film.at.join()}"`:''}>${s.film.icon?`<svg viewBox="0 0 64 64" aria-hidden="true">${s.film.icon}</svg>`:s.film.at?'<canvas width="264" height="184"></canvas>':`<img src="${esc(s.film.img)}" alt="" class="${s.film.cls||''}">`}<span>${esc(s.film.name)}</span></button>`).join('');
    current=null;paintFilm(shown);grown.disconnect();for(const s of all)grown.observe(s);follow();place();
  }
  // The strip shows what is seen from there: pictures of the scene itself, film/ (tools/site/film.js). A place that has none, or was moved since,
  // is cut out of the map of the body.
  async function paintFilm(shown){
    const me=turn,w=now,table=await json('film/film.json')||{},own=table[w.id]||{},cuts=[];if(me!==turn)return;
    for(const s of shown){if(!s.film.at)continue;const c=film.querySelector(`[data-to="${s.id}"] canvas`);if(!c)continue;if(own[s.id]!==s.film.at.join()){cuts.push(s);continue;}
      const i=new Image();i.alt='';i.className='seen';i.onerror=()=>{const k=document.createElement('canvas');k.width=264;k.height=184;i.replaceWith(k);};i.src=`film/${w.id}-${s.id}.webp${V}`;c.replaceWith(i);}
    if(!cuts.length)return;
    if(!map||map.id!==w.id)map={id:w.id,cut:{},im:(async()=>{for(const u of flat(w)){const i=await picture(u);if(i)return i;}return null;})()};
    const m=map,im=await m.im;
    for(const s of cuts){const c=film.querySelector(`[data-to="${s.id}"] canvas`);if(!c||me!==turn)return;const [lat,lon,km]=s.film.at,key=s.film.at.join();
      if(!m.cut[key]&&im&&im!==true){const k=document.createElement('canvas');k.width=264;k.height=184;const W=im.naturalWidth,H=im.naturalHeight,hy=clamp(km/(w.radiusKm||1e3)*30,5,80)/180*H,wy=Math.min(W,hy*264/184/Math.max(.3,Math.cos(lat*RAD))),x=((lon+180)/360*W-wy/2+W)%W,y=clamp((90-lat)/180*H-hy/2,0,H-hy),g=k.getContext('2d');
        for(const o of [0,-W])g.drawImage(im,x+o,y,wy,hy,0,0,264,184);m.cut[key]=k;}
      if(m.cut[key])c.getContext('2d').drawImage(m.cut[key],0,0);else{const i=new Image();i.src=w.thumb;i.alt='';c.replaceWith(i);}
      await new Promise(ok=>setTimeout(ok));}
  }
  let asked=0;const track=()=>{if(!asked)asked=requestAnimationFrame(()=>{asked=0;if(now)follow();});};
  el.addEventListener('scroll',track,{passive:true});addEventListener('scroll',track,{passive:true});addEventListener('resize',track);
  function follow(){                         // which chapter is in the middle of the screen now
    const mid=thin()?innerHeight*.5:el.getBoundingClientRect().top+el.clientHeight*.5;let c=list[0];for(const s of list)if(s.getBoundingClientRect().top<=mid)c=s;
    if(!c||c===current)return;if(current&&current.id==='a-ages')today();else if(c.id==='a-ages')before=ages();current=c;for(const s of list)s.classList.toggle('on',s===c);box.classList.toggle('dense',c.classList.contains('dense'));box.classList.toggle('aging',c.id==='a-ages'&&!c.classList.contains('dense'));
    const f=c.film?c:list.slice(0,list.indexOf(c)).reverse().find(s=>s.film);for(const b of film.children){const on=f&&b.dataset.to===f.id;if(on)b.setAttribute('aria-current','true');else b.removeAttribute('aria-current');if(on)film.scrollTo({left:b.offsetLeft-film.clientWidth/2+b.offsetWidth/2,behavior:calm?'auto':'smooth'});}
    clearTimeout(aim.wait);aim.wait=setTimeout(aim,320);pin();
  }
  // ---- the camera
  const inner=v=>[v,v.live].find(x=>x&&(x.sunDir||Array.isArray(x.sun)))||null;      // the viewer that draws by itself, with its Sun and its anchor
  let posed=undefined,run=0,before=null;
  // The age set in the chapter of the evolution belongs to it: the next chapter tells of the world as it was before.
  const ages=()=>window.GenesisEpochs?window.GenesisEpochs.t:null;
  function today(){const E=window.GenesisEpochs;if(E?ages()===before:!aged)return;aged=before!=null;if(E)E.set(before);else if(age())age()(before);if(time&&time.data)time.go(before??time.data.nowGyr);}
  // The camera was led down to the ground from a chapter that shows the whole world (a find of animals, a walk).
  const low=v=>{const s=v.state();return s.altitude<Math.min((now.radiusKm||1e3)*250,3e6)&&!s.craft;};
  function aim(){if(!now||!current)return;const v=view();if(!v||root.classList.contains('walking')){clearTimeout(aim.wait);aim.wait=setTimeout(aim,v?300:600);return;}const p=current.pose,face=!p&&side(v),key=p?p.join():face?'side':'';if(key===posed&&(key||!low(v)))return;const fresh=posed==null&&!low(v);posed=key;cancelAnimationFrame(run);
    if(!p){if(face)return glide(v,...face);if(fresh&&v.state().orbit)return;if(v.rise)v.rise();else v.home();if(v.wake)v.wake();return;}glide(v,p);}
  function side(v){                          // the whole planet turned to the side where most of the marks are
    const who=inner(v),R=now.radiusKm,at=list.filter(x=>x.dataset.pin&&x.pose);if(!who||!who.anchor||!current.classList.contains('opening')||!at.length||now.kind==='star'||!(R<2e4))return null;const far=R/Math.sin(Math.atan(who.anchor.radius*2*Math.tan(.31)))-R;
    const all=at.map(x=>dirOf(x.pose[0],x.pose[1])),by=all.map(d=>all.filter(e=>dot(d,e)>.35)).sort((a,b)=>b.length-a.length)[0],c=unit(by.reduce((a,b)=>a.map((x,i)=>x+b[i])));
    return [[clamp(Math.asin(c[1])/RAD,-35,35),Math.atan2(-c[2],c[0])/RAD,far],0];
  }
  addEventListener('genesis:walked',()=>{if(now&&current){posed=undefined;clearTimeout(aim.wait);aim.wait=setTimeout(aim,60);}});
  addEventListener('genesis:land',()=>{if(now){posed=undefined;clearTimeout(aim.wait);aim.wait=setTimeout(aim,500);}});
  // The viewer in C++ and the Moon fly by themselves; the others are put down at once, so the way there is made here:
  // along the great circle, higher the farther it is, and the Sun goes with it, for a place to open by daylight.
  function glide(v,[lat,lon,km],heading=0){
    const who=inner(v),goal={lat,lon,distance:km*1e3,tilt:0,heading};if(!who||calm)return v.go(v.engine?{lat,lon,distance:km*1e3,hour:11}:{...goal,hour:11});
    const s=v.state(),R=(now.radiusKm||1e3)*1e3,a=dirOf(s.lat,s.lon),b=dirOf(lat,lon),light=who.sunDir||who.sun,locked=who.g&&who.g.locked,day=dirOf(lat*.45,lon+20),far=Math.acos(clamp(dot(a,b),-1,1)),la=Math.log(s.distance),lb=Math.log(goal.distance),
      top=Math.log(R*(.5+far)),up=Math.max(0,top-Math.max(la,lb))*Math.min(1,far*2),turned=((s.heading-heading+540)%360+360)%360-180,ms=clamp(1100+far*900+Math.abs(la-lb)*350,1400,3600);
    const mix=(p,q,k)=>{const w=Math.acos(clamp(dot(p,q),-1,1));if(w<1e-4)return q;if(w>3.12)p=unit([p[0]+.03,p[1]+.05,p[2]]);const n=Math.sin(w);return unit(p.map((x,i)=>x*Math.sin((1-k)*w)/n+q[i]*Math.sin(k*w)/n));};let t=0,last=performance.now();
    (function step(){const me=view();if(me!==v||!now)return;const n=performance.now();t=Math.min(1,t+Math.min(n-last,70)/ms);last=n;const k=t*t*t*(t*(6*t-15)+10),d=mix(a,b,k);
      v.go({lat:Math.asin(clamp(d[1],-1,1))/RAD,lon:Math.atan2(-d[2],d[0])/RAD,distance:Math.exp(la+(lb-la)*k+up*Math.sin(Math.PI*k)),tilt:s.tilt*(1-k),heading:heading+turned*(1-k),...(locked?{}:{sun:mix(unit(light),day,Math.min(1,k*1.4))})});
      if(t<1)run=requestAnimationFrame(step);})();
  }
  // ---- marks of the chapters on the whole planet
  let pinning=0;
  function pin(){cancelAnimationFrame(pinning);pins.hidden=true;if(!current||!current.classList.contains('opening'))return;
    const at=list.filter(s=>s.pose&&s.pose.length&&s.dataset.pin).slice(0,5);pins.innerHTML=at.map(s=>`<button type="button" data-to="${s.id}">${esc(s.dataset.pin)}</button>`).join('');if(!at.length||now.kind==='star')return;const marks=[...pins.children];
    (function draw(){if(!current||!current.classList.contains('opening'))return;pinning=requestAnimationFrame(draw);const v=view(),who=v&&inner(v);if(!who||!who.anchor){pins.hidden=true;return;}
      const s=v.state();if(!(s.distance>now.radiusKm*1500)){pins.hidden=true;return;}pins.hidden=false;
      const R=now.radiusKm*1e3,D=R+s.distance,q=R/D,h=pins.clientHeight,f=h/2/Math.tan(.31),d=dirOf(s.lat,s.lon),e=unit(cross([0,1,0],d)),n=cross(d,e),c=Math.cos(s.heading*RAD),z=Math.sin(s.heading*RAD);
      at.forEach((x,i)=>{const p=dirOf(x.pose[0],x.pose[1]),k=dot(p,d),X=dot(p,e),Y=dot(p,n),g=f*q/(1-q*k),px=who.anchor.x*pins.clientWidth+g*(X*c-Y*z),py=who.anchor.y*h-g*(Y*c+X*z),on=clamp((k-q-.12)*7,0,1);marks[i].style.transform=`translate(${px.toFixed(1)}px,${py.toFixed(1)}px)`;marks[i].style.opacity=on;marks[i].style.visibility=on?'':'hidden';});})();
  }
  // ---- the worlds at hand on a phone, where the wheel has no room
  function shelf(w,all){
    const id=w.parent&&!w.like?w.parent:w.id,out=[],near=all.filter(m=>m.id!==id);for(const x of ring()){out.push(x);if(x.id===id)out.push(...near.slice(0,16));}if(!out.some(x=>x.id===w.id))out.unshift(w);
    const other=w.set==='far'?['earth','Солнечная система']:S.lead&&['','Другие звёзды'],o=other&&worlds.find(x=>x.id===(other[0]||S.lead));
    dock.hidden=false;dock.setAttribute('aria-label',T('Колесо миров'));dock.innerHTML=out.map(m=>`<button type="button" data-world="${esc(m.id)}" class="${near.includes(m)?'moon':''}"${m.id===w.id?' aria-current="true"':''}><img src="${esc(m.thumb)}" alt=""><span>${esc(m.title)}</span></button>`).join('')+(o?`<button type="button" data-world="${esc(o.id)}" class="set"><img src="${esc(o.thumb)}" alt=""><span>${esc(T(other[1]))}</span></button>`:'');
    const on=dock.querySelector('[aria-current]');if(on)dock.scrollLeft=on.offsetLeft-dock.clientWidth/2+on.offsetWidth/2;
  }
  function clean(){stopGlide();clearTimeout(rest);kept=null;grown.disconnect();for(const f of watch)f();watch=[];if(life)life.close();life=time=null;if(aged){aged=false;if(!window.GenesisEpochs)age()(null);}clearTimeout(aim.wait);cancelAnimationFrame(run);cancelAnimationFrame(pinning);pins.hidden=film.hidden=true;list=[];current=null;posed=undefined;box.classList.remove('dense','aging');if(el.contains(gauges))home.insertBefore(gauges,after);el.textContent='';}
  async function show(w,species,at){          // at: the chapter to open, after a flight from it
    const me=++turn,same=now&&now.id===w.id;now=w;clean();if(!same)scroller().scrollTop=0;el.classList.remove('in');void el.offsetWidth;el.classList.add('in');
    const top=part('opening','',`<h2></h2><p class="lead"></p>`,{film:{img:w.thumb,name:w.title}}),about=w.about||w.line||'';top.querySelector('h2').textContent=w.title;
    top.querySelector('.lead').outerHTML=fold(about).replace('<p>','<p class="lead">');list=[top];track();root.classList.add('paged');
    const [told,all,craft]=await Promise.all([json(`stories/${T.code}.json`),family(w),S.craft&&(w.solar||w.set==='solar')?json('craft/index.json').then(i=>i&&i[w.id]?json(`craft/${w.id}.json`):null):null]);if(me!==turn)return;
    const text=told&&(told[w.id]||told[w.like])||[],stops=STOPS[w.id]||[],spots=w.swarm?[]:(w.highlights||[]).map((h,i)=>({h,i,pose:h.lat!=null?[h.lat,h.lon,h.distanceKm||w.radiusKm]:h.go&&h.go.lat!=null?[...(h.mark||[h.go.lat,h.go.lon]),Math.max(h.go.distance/1000,w.radiusKm*.2)]:null})).filter(p=>p.h.text);
    const down=(p,i)=>p||i!=null?`<button type="button" class="flyto" ${p&&!(i!=null&&w.highlights[i].go)?`data-dive="${p.join()}"`:`data-place="${i}"`}>${esc(T('Подлететь'))}</button>`:'';
    let turnings=-1;text.forEach(([h,...p],i)=>{const q=stops[i],spot=typeof q==='number'?spots.find(x=>x.i===q):null,pose=spot?spot.pose:Array.isArray(q)?q:null,seen=pose||(w.id==='main-belt'?null:around(w,++turnings)),fig=FIGURES[w.id]&&FIGURES[w.id][i];if(spot)spots.splice(spots.indexOf(spot),1);
      const s=part('story'+i,h,p.map(fold).join('')+down(spot||!pose||pose[2]<w.radiusKm*3?pose:null,spot?spot.i:null),{pose:seen,film:seen?{at:seen,name:h}:{img:w.thumb,name:h}});if(fig){const a=document.createElement('aside');a.className='figure glass';a.innerHTML=fig(h);s.append(a);}if(spot)s.dataset.pin=T(spot.h.title);});
    for(const {h,i,pose} of spots){const seen=pose||around(w,++turnings),s=part('place'+i,T(h.title),fold(T(h.text))+(pose||h.dive||h.go?down(pose,i):''),{pose:seen,film:seen?{at:seen,name:T(h.title)}:{img:w.thumb,name:T(h.title)}});if(pose)s.dataset.pin=T(h.title);}
    if(w.id==='mars')for(const i of [2,3])if(text[i])el.querySelector('#a-story'+i).dataset.pin=text[i][0];
    if(w.kind!=='belt'){const numbers=part('numbers',T('В числах'),'',{dense:true,film:{icon:ICON.numbers,name:T('В числах')}});numbers.words.append(gauges);dispatchEvent(new Event('genesis:panel'));}
    if(craft&&craft.craft&&craft.craft.length){
      const tile=c=>{const k='name:'+c.id,t=T(k),n=T.code==='ru'?c.name.ru:t===k?c.name.en:t,a=year(c.arrival||c.launch),b=year(c.end);
        return `<li><button type="button" data-craft="${esc(c.id)}">${c.model||c.live?`<img src="craft/models/${esc(c.model||c.live)}.webp${V}" alt="" loading="lazy">`:`<svg viewBox="0 0 64 64" aria-hidden="true">${ICON.craft}</svg>`}<b>${esc(n)}</b><time>${esc(a)}${b&&b!==a?'\u2013'+esc(b):c.state==='works'||c.state==='active'?'\u2013':''}</time></button></li>`;},
        sorted=craft.craft.slice().sort((a,b)=>String(a.arrival||a.launch).localeCompare(String(b.arrival||b.launch))),good=c=>(c.model||c.live?4:0)+(['rover','lander','helicopter','balloon','sample'].includes(c.kind)?2:c.kind==='flyby'?-1:0)+(c.state==='works'||c.state==='active'?2:0)+(c.found?1:0),few=thin()?6:clamp(Math.floor((Math.min(1180,el.clientWidth-40)+10)/168)*Math.floor((port()-150)/188),4,12),best=new Set(sorted.slice().sort((a,b)=>good(b)-good(a)).slice(0,few)),face=sorted.slice().sort((a,b)=>good(b)-good(a)).find(c=>c.model||c.live);
      const s=part('craft',T('Кто здесь побывал'),`<ul>${sorted.filter(c=>best.has(c)).map(tile).join('')}</ul>${sorted.length>few?`<button type="button" class="rest">${esc(T('Показать все: {n}',{n:sorted.length}))}</button>`:''}`,{dense:true,film:face?{img:`craft/models/${face.model||face.live}.webp${V}`,name:T('Аппараты'),cls:'whole'}:{icon:ICON.craft,name:T('Аппараты')}});
      for(const i of s.querySelectorAll('img'))i.onerror=()=>i.remove();const rest=s.querySelector('.rest');if(rest)rest.addEventListener('click',()=>{s.querySelector('ul').innerHTML=sorted.map(tile).join('');for(const i of s.querySelectorAll('img'))i.onerror=()=>i.remove();rest.remove();});
    }
    const others=all.filter(m=>m.id!==w.id);
    if(others.length){const t=w.parent||w.kind!=='planet'?T('Рядом'):T('Спутники');part('family',t,`<div>${others.slice(0,24).map(m=>`<button type="button" data-world="${esc(m.id)}"><img src="${esc(m.thumb)}" alt="" loading="lazy" width="64" height="64"><span>${esc(m.title)}</span></button>`).join('')}</div>`,{dense:others.length>8,film:{img:others[0].thumb,name:t}});}
    if(w.atlas)living(w,me,species);
    part('sources',T('Откуда это известно'),`${w.caption?`<p>${esc(T(w.caption))}</p>`:''}${w.id==='earth'?'<p lang="en">© OpenStreetMap contributors, Overture Maps Foundation (ODbL) · ESA WorldCover (CC BY 4.0) · adsb.lol (ODbL)</p>':''}${(w.links||[]).map(u=>`<p><a href="${esc(u)}" target="_blank" rel="noopener">${esc(u.replace(/^https?:\/\/(www\.)?/,'').replace(/\/$/,''))}</a></p>`).join('')}<p><a href="https://github.com/chromealex/AIVERSE-SDK-GENESIS/blob/main/examples/solar/CREDITS.md">${T('Авторы снимков, карт и каталогов')}</a> · <a href="LICENSE.txt">${T('Условия использования: продавать нельзя')}</a></p>`);
    shelf(w,all);strip();const to=at&&list.find(s=>s.id===at);let tries=40;(function land(){if(!to||me!==turn||touched)return;stopGlide();scroller().scrollTop=limits(to)[0];follow();place();if(Math.abs(limits(to)[0]-scroller().scrollTop)>2&&--tries)requestAnimationFrame(land);})();      // a phone gives the page its height a little later
  }
  // What the model says about life here. Everything heavy waits until the reader comes near it.
  function living(w,me,species){
    const p=w.atlas,base=`atlas/${p.slug}/`,beast=p.crew&&p.crew[0]?{img:base+p.crew[0],cls:'whole'}:{icon:ICON.living};
    if(p.ages){const s=part('ages','','',{dense:!(age&&age()),film:{img:w.thumb,name:T('Эволюция'),cls:'young'}});const slot=document.createElement('section');s.words.append(slot);
      near(s,async()=>{try{await script('atlas/time.js');if(me!==turn)return;time=window.GenesisTime.mount(slot,age&&age()?{age:t=>{aged=t!=null;age()(t,base);}}:{});const notes=new MutationObserver(()=>{const f=slot.querySelector('.gt-in>.gt-foot');if(f){const d=document.createElement('details');d.className='gt-more';d.innerHTML=`<summary>${esc(T('Подробнее'))}</summary>`;f.replaceWith(d);d.append(f);}});notes.observe(slot,{childList:true});watch.push(()=>notes.disconnect());time.show({base}).then(()=>{const m=window.GenesisEpochs&&GenesisEpochs.t;if(m!=null&&time)time.go(m);});}catch(e){console.warn(e);s.hidden=true;strip();}});}
    if(S.walks&&S.walks.includes(p.slug)){const s=part('walk','','',{dense:true,film:{...beast,name:T('Звери')}});
      near(s,async()=>{try{const {walk}=await import('./walk.js'+V);if(me!==turn)return;const q=await walk(s.words,p.slug);if(!q){s.hidden=true;strip();}else if(me!==turn)q.close();else watch.push(()=>q.close());}catch(e){console.warn(e);s.hidden=true;strip();}});}
    if(p.stage==='animals'&&S.gravity){const s=part('weight','','',{dense:true});near(s,async()=>{try{await script('weight.js');if(me!==turn)return;const stop=await window.GenesisWeight(s.words,p);if(me!==turn)stop();else watch.push(stop);}catch(e){console.warn(e);s.hidden=true;}});}
    // Is there life, why, who, and their tree (alive.js). The chapters stand at once, their pictures come when the reader is near.
    const titles={chance:T('Есть ли жизнь'),chain:T('Почему здесь так'),beasts:T('Кто мог бы жить'),tree:T('Дерево жизни')},none=['none','subsurface'].includes(p.stage),parts=(none?p.stage==='none'?['chance','chain']:['chance','chain','beasts']:['chance','chain','beasts','tree']).map(id=>{const s=part(id,'','',{dense:true,film:{icon:ICON[id]||ICON.living,name:titles[id]}});s.words.classList.add('alive');s.key=id;return s;});
    const ready=once['life '+T.code+p.slug]=once['life '+T.code+p.slug]||(async()=>{await script('atlas/words.js');if(window.GENESIS_WORDS.code!==T.code)window.GENESIS_WORDS=window.GENESIS_WORDS.again();await Promise.all([script('atlas/star.js'),script('atlas/life.js'),script('alive.js'),window.ATLAS&&window.ATLAS[p.slug]?0:script(base+'atlas.js')]);})().catch(e=>{delete once['life '+T.code+p.slug];throw e;});
    const chapter=async s=>{try{await ready;if(me!==turn)return;if(!life)life=window.GenesisAlive(w,window.ATLAS[p.slug],{base,onpick:id=>onpick(w,id),go:id=>{const to=parts.find(x=>x.key===id);if(to)bring(to);}});life[s.key](s.words,species);}catch(e){console.warn(e);s.words.innerHTML=`<p>${esc(T('Не загрузились данные'))} ${esc(p.slug)}</p>`;}};
    for(const s of parts)if(species&&s.key==='beasts')chapter(s).then(()=>{if(me===turn){stopGlide();scroller().scrollTop=limits(s)[0];follow();place();}});else near(s,()=>chapter(s));
  }
  el.addEventListener('click',e=>{
    const pl=e.target.closest('[data-place]'),d=e.target.closest('[data-dive]'),c=e.target.closest('[data-craft]'),m=e.target.closest('[data-world]');
    if(pl)visit(now,+pl.dataset.place);else if(d){const [lat,lon,km,near]=d.dataset.dive.split(',').map(Number);dive(now,{lat,lon,distance:near?near*1e3:km*400});}else if(c)open(c.dataset.craft,true);else if(m)open(m.dataset.world);
  });
  for(const e of [film,pins])e.addEventListener('click',x=>{const b=x.target.closest('[data-to]'),s=b&&document.getElementById(b.dataset.to);if(s)bring(s);});
  dock.addEventListener('click',e=>{const b=e.target.closest('[data-world]');if(b)open(b.dataset.world);});
  film.addEventListener('wheel',e=>{if(film.scrollWidth<=film.clientWidth)return;e.preventDefault();e.stopPropagation();film.scrollLeft+=Math.abs(e.deltaX)>Math.abs(e.deltaY)?e.deltaX:e.deltaY;},{passive:false});
  return {show,shelf:w=>shelf(w,[]),leave(){turn++;const v=posed&&view();clean();dock.hidden=true;now=map=null;root.classList.remove('paged');if(v){if(v.rise)v.rise();else v.home();}},speak(w){if(now){const b=scroller(),at=b.scrollTop;show(w||now).then(()=>{b.scrollTop=at;});}},get world(){return now;},get at(){return current&&current.id;}};
};
})();
