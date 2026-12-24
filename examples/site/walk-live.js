// The walk drawn live by AIVERSE: the viewer of worlds (examples/world) at the place of one walk, for walk.js.
// mount(o) gives {along, name, close}. There is one engine on a page. Where the page has a scene of its own (scene.js), the walk
// borrows it: while the block is in sight the canvas stands in it, then it goes back to where it was, with its world and its time.
let own=null;

const script=src=>new Promise((ok,no)=>{const s=document.createElement('script');s.src=src;s.onload=ok;s.onerror=()=>no(new Error(src));document.head.append(s);}),wait=ms=>new Promise(ok=>setTimeout(ok,ms));
const FILL='position:absolute;inset:0;width:100%;height:100%;display:block;pointer-events:none;transform:none;opacity:1';

// The page's own scene if it has one or is about to, else one for the walks alone.
async function engine(o,place){
  const V=window.GENESIS_V||'',base=o.base;
  if(window.SITE&&SITE.world)for(let i=0;i<300&&!window.GenesisWorld?.view;i++)await wait(200);
  if(window.GenesisWorld?.view&&!own)return {view:GenesisWorld.view,canvas:GenesisWorld.view.canvas,shared:true};
  if(!window.GenesisWorld)await script(base+'world/world.js'+V);
  const canvas=own?own.canvas:document.createElement('canvas');
  if(!own){canvas.style.cssText=FILL;o.canvas.replaceWith(canvas);
    own={canvas,view:GenesisWorld.mount(canvas,{solar:base+'solar/',atlas:base+'atlas/',craft:base+'craft/',live:base+'live/live.json',globes:id=>id==='earth'?base+'atlas/earth/globe/':null,start:place.body,gestures:false})};
    own.view.catch(()=>{own=null;});}
  return {view:await own.view,canvas,shared:false};
}

export async function mount(o){
  const base=o.base,V=window.GENESIS_V||'',p=o.planets[0],place=await fetch(`${base}world/walk/${p.live}.json${V}`).then(r=>{if(!r.ok)throw new Error('walk '+r.status);return r.json();});
  const {veil,tags,calm}=o,box=veil.parentNode,tag=new Map(),{view,canvas,shared}=await engine(o,place);let closed=false,here=false,ready=false,low=0,step=.5,was=null,frame=0,since=0,mine=0;
  // One label a kind: over the nearest of it that stands clear of the block's words.
  function label(){
    const w=canvas.clientWidth,h=canvas.clientHeight,told=o.told.getBoundingClientRect(),box=canvas.getBoundingClientRect(),best=new Map(),taken=[];
    for(const a of view.walkers()){const x=a.x*w,y=a.y*h,half=(tag.get(a.file)?.e.offsetWidth||200)/2+10;if(a.x<.06||a.x>.94||a.y<.05||a.y>.85||(x+half>told.left-box.left&&x-half<told.right-box.left&&y-44<told.bottom-box.top))continue;
      const had=tag.get(a.file),d=a.distance*(had&&had.id===a.id?.7:1);if(!best.has(a.file)||d<best.get(a.file).d)best.set(a.file,{d,x,y,id:a.id});}
    for(const [file,t] of tag){const b=best.get(file);if(!b){t.e.style.opacity=0;t.id=0;continue;}
      let y=b.y;const wide=t.e.offsetWidth/2,x=Math.max(wide+6,Math.min(w-wide-6,b.x));for(const q of taken)if(Math.abs(q.x-x)<q.wide+wide+6&&Math.abs(q.y-y)<34)y=q.y-36;
      taken.push({x,y,wide});t.id=b.id;t.e.style.opacity=1;t.e.style.transform=`translate(${x.toFixed(1)}px,${(y-6).toFixed(1)}px) translate(-50%,-100%)`;}
  }
  function look(){
    if(!here)return;frame=requestAnimationFrame(look);
    if(!ready){const s=view.state(),now=performance.now();if(now-since<9e4)o.progress(Math.min(.99,s.share||0));else o.progress(null);low=s.body===place.body&&s.altitude<60&&!s.flying?low||now:0;if(!low||(s.share<.95&&now-low<25000))return;
      ready=true;o.progress(null);veil.style.transition='opacity .9s';veil.style.opacity=0;if(calm)setTimeout(()=>{if(here)view.sleep(true);},1600);}
    label();
  }
  async function enter(){
    if(here||closed)return;here=true;const E=shared&&window.GenesisEpochs;ready=false;low=0;since=performance.now();veil.style.transition='none';veil.style.opacity=1;
    if(shared){const s=view.state();was={at:{body:s.body,lat:s.lat,lon:s.lon,distance:s.distance,tilt:s.tilt,heading:s.heading},craft:s.craft,anchor:{...view.anchor},css:canvas.style.cssText,mark:document.createComment('scene'),age:E&&E.world?E.t:null};mine=view.asked;
      canvas.replaceWith(was.mark);canvas.style.cssText=FILL;document.documentElement.classList.add('walking');view.layout({x:.5,y:.5});}
    if(canvas.parentNode!==box){box.querySelector('canvas')?.remove();box.prepend(canvas);}
    view.sleep(false);frame=requestAnimationFrame(look);
    // The walk is of our days: another age of the planet waits until it is over.
    if(shared&&was.age!=null){E.set(null);for(let i=0;i<150&&here&&view.aged;i++)await wait(100);if(!here)return;}
    try{await view.walk(place,base+'world/walk/');}catch(e){console.warn(e);leave();o.flat();}
  }
  function leave(){
    if(!here)return;here=false;o.progress(null);cancelAnimationFrame(frame);veil.style.transition='none';veil.style.opacity=1;for(const t of tag.values())t.e.style.opacity=0;view.walk(null);
    if(!shared)return view.sleep(true);
    was.mark.replaceWith(canvas);canvas.style.cssText=was.css;document.documentElement.classList.remove('walking');view.layout(was.anchor);view.sleep(false);
    // Another world was chosen meanwhile: the scene is on its way there. The turns of the head are the walk's own.
    if(view.asked===mine){if(was.age!=null)window.GenesisEpochs.set(was.age);if(was.craft)view.craft(was.craft,undefined,false);else view.go(was.at);}
    dispatchEvent(new Event('genesis:walked'));      // the page puts the camera where the chapter in sight wants it
  }
  const name=()=>{for(const [file,t] of tag){const a=p.cast.animals.find(a=>a.glb&&a.glb.endsWith('/'+file+'.glb'));t.e.innerHTML=a?o.label(a):'';}};
  for(const file of new Set(place.herds.map(h=>h.file))){const e=document.createElement('span');e.className='tag';e.style.opacity=0;e.style.transition='opacity .4s';tags.append(e);tag.set(file,{e,id:0});}
  name();
  // Two bounds, so the canvas does not go to and fro at one of them.
  const seen=new IntersectionObserver(es=>{const s=es.at(-1).intersectionRatio;if(s>(shared?.4:.05))enter();else if(s<(shared?.2:.01))leave();},{threshold:[0,.01,.05,.2,.4,.6]});seen.observe(box);
  return {
    // Scrolling past turns the head a little.
    along(t){if(!here||!ready||Math.abs(t-step)<.004)return;step=t;view.go({body:place.body,lat:place.lat,lon:place.lon,distance:place.distance,tilt:place.tilt,heading:place.heading+(t-.5)*10});mine=view.asked;},
    name,
    close(){closed=true;seen.disconnect();leave();}
  };
}
