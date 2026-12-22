// The walk drawn live by AIVERSE: the viewer of worlds (examples/world) at the place of one walk, for walk.js.
// Same face as diorama.js: mount(o) gives {show, along, name, close}. The engine stays on the page once loaded: a second walk takes it over.
let engine=null,canvas=null;

const script=src=>new Promise((ok,no)=>{const s=document.createElement('script');s.src=src;s.onload=ok;s.onerror=()=>no(new Error(src));document.head.append(s);});

export async function mount(o){
  const base=o.base,V=window.GENESIS_V||'',p=o.planets[0],place=await fetch(`${base}world/walk/${p.live}.json${V}`).then(r=>{if(!r.ok)throw new Error('walk '+r.status);return r.json();});
  const {veil,tags,calm}=o,home=o.canvas,tag=new Map();let closed=false,ready=false,out=false,step=.5,since=0,low=0;
  if(!window.GenesisWorld)await script(base+'world/world.js'+V);
  if(canvas)home.replaceWith(canvas);else canvas=home;
  let turn;const each=v=>turn&&turn(v);
  engine=engine||GenesisWorld.mount(canvas,{solar:base+'solar/',craft:base+'craft/',live:base+'live/live.json',globes:id=>id===place.body?base+'atlas/'+p.slug+'/globe/':null,start:place.body,gestures:false,onFrame:v=>canvas.turn?.(v)}).catch(e=>{engine=null;canvas=null;throw e;});
  const view=await engine;
  const seen=new IntersectionObserver(es=>{out=!es.at(-1).isIntersecting;rest();}),rest=()=>view.sleep(out||(calm&&ready&&performance.now()-since>1500));
  // One label a kind: over the nearest of it that stands clear of the block's words.
  turn=v=>{
    if(closed)return;const s=v.state();
    if(!ready){low=s.altitude<60?low||performance.now():0;if(low&&(s.share>=.95||performance.now()-low>25000)){ready=true;since=performance.now();veil.style.transition='opacity .9s';veil.style.opacity=0;if(calm)setTimeout(()=>closed||rest(),1600);}else return;}
    const w=canvas.clientWidth,h=canvas.clientHeight,told=o.told.getBoundingClientRect(),box=canvas.getBoundingClientRect(),best=new Map(),taken=[];
    for(const a of v.walkers()){const x=a.x*w,y=a.y*h,half=(tag.get(a.file)?.e.offsetWidth||200)/2+10;if(a.x<.06||a.x>.94||a.y<.05||a.y>.85||(x+half>told.left-box.left&&x-half<told.right-box.left&&y-44<told.bottom-box.top))continue;
      const had=tag.get(a.file),d=a.distance*(had&&had.id===a.id?.7:1);if(!best.has(a.file)||d<best.get(a.file).d)best.set(a.file,{d,x,y,id:a.id});}
    for(const [file,t] of tag){const b=best.get(file);if(!b){t.e.style.opacity=0;t.id=0;continue;}
      let y=b.y;const wide=t.e.offsetWidth/2,x=Math.max(wide+6,Math.min(w-wide-6,b.x));for(const q of taken)if(Math.abs(q.x-x)<q.wide+wide+6&&Math.abs(q.y-y)<34)y=q.y-36;
      taken.push({x,y,wide});t.id=b.id;t.e.style.opacity=1;t.e.style.transform=`translate(${x.toFixed(1)}px,${(y-6).toFixed(1)}px) translate(-50%,-100%)`;}
  };
  canvas.turn=each;
  const name=()=>{for(const [file,t] of tag){const a=p.cast.animals.find(a=>a.glb&&a.glb.endsWith('/'+file+'.glb'));t.e.innerHTML=a?o.label(a):'';}};
  return {
    async show(){
      for(const file of new Set(place.herds.map(h=>h.file))){const e=document.createElement('span');e.className='tag';e.style.opacity=0;e.style.transition='opacity .4s';tags.append(e);tag.set(file,{e,id:0});}
      name();view.sleep(false);await view.walk(place,base+'world/walk/');seen.observe(canvas);
    },
    // Scrolling past turns the head a little.
    along(t){if(closed||Math.abs(t-step)<.004)return;step=t;view.go({...place,heading:place.heading+(t-.5)*10});},
    name,
    close(){closed=true;seen.disconnect();canvas.turn=null;view.walk(null);view.sleep(true);}
  };
}
