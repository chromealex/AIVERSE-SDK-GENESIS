// The searchlight: a glass button that comes up when the camera is over the dark side of a world, and a beam from the camera.
//
//   GenesisLamp.mount(parent, {view: () => view});   // -> {box, show(world), hide(), put(on), words(), dispose()}
//
// The beam goes from the camera where it looks, like a torch in the hand, and goes out by itself over the lit side. A viewer reads
// `view.lamp`, {power 0..1, x, y: where it points, shares of the canvas}, and takes the light from here: GLSL is the light in a
// shader, beam() its uniforms. It is a strong lamp: a spot with a sharp edge that grows and pales with the
// height, nothing from orbit, so the button comes from NEAR metres down. A viewer that keeps its light to itself (the AIVERSE
// scene) has a method instead: `searchlight(power, x, y)`, and `state().sun` = {lat, lon}, the place under the star.
//
// Near the ground of a dark place the lamp goes on by itself and goes out at dawn, high up, under water (a diver's lamp is there)
// and in a town, which has lamps of its own. Whoever puts it out keeps it out, until they light it again.
(function(){
'use strict';
if(window.GenesisLamp)return;
const T=window.T||((s,v)=>v?s.replace(/\{(\w+)\}/g,(_,k)=>v[k]):s);
const RAD=Math.PI/180,DUSK=-.035;                  // the sine of the star's height at which the lamp is offered: two degrees under the horizon
const dot=(a,b)=>a[0]*b[0]+a[1]*b[1]+a[2]*b[2],len=a=>Math.hypot(a[0],a[1],a[2]),unit=a=>{const l=len(a)||1;return a.map(x=>x/l);};
// p counts from the eye. uTorch: colour and strength, uTorchAt: where the lamp hangs, uTorchTo: the way it looks and the cosine
// at the rim, uTorchCut: the cosine where the edge ends, the distance the light is set for. The middle is brighter than the rim.
const GLSL=`
uniform vec3 uTorch,uTorchAt;uniform vec4 uTorchTo;uniform vec2 uTorchCut;
float torchBeam(vec3 p){vec3 v=uTorchAt-p;float k=uTorchCut.y*uTorchCut.y/max(dot(v,v),1e-30);float c=-dot(normalize(v),uTorchTo.xyz);return smoothstep(uTorchTo.w,uTorchCut.x,c)*mix(.5,1.,smoothstep(uTorchTo.w,1.,c))*min(k,2.2);}
vec3 torchOn(vec3 p,vec3 n,vec3 alb){return uTorch.x>0.?alb*uTorch*(torchBeam(p)*max(dot(n,normalize(uTorchAt-p)),0.)*.31831):vec3(0);}
vec3 torchShine(vec3 p,vec3 n,float sharp){if(uTorch.x<=0.)return vec3(0);vec3 v=-normalize(p),h=normalize(v+normalize(uTorchAt-p));return uTorch*(torchBeam(p)*(.02+.98*pow(1.-max(dot(v,h),0.),5.))*(sharp+8.)*.0398*pow(max(dot(n,h),0.),sharp));}
`;
// Does the lamp of a scene {high, low: metres over the ground, town: share of streets and houses} burn by itself? It lets go later than it takes.
const SHINES=new Set(['film-pandora']);   // its own woods light the night there: the lamp waits for a hand
const alone=(q,lit)=>!!q&&!q.shines&&q.high<(lit?-.045:-.07)&&q.low<(lit?2600:2000)&&!(q.town>(lit?.25:.1));
const COLOR=[1,.985,.94];
const NEAR=6000,HALF=300,CONE=.25;                  // metres: the button comes, the light is a third of its strength; tangent of half the cone
// How bright the spot is for an eye that opens in the dark, r metres away: paler with the height, nothing from twice NEAR.
const pale=r=>{const k=Math.min(Math.max(2-r/NEAR,0),1);return Math.pow(1+r*r/(HALF*HALF),-.75)*k*k*(3-2*k);};
// The uniforms of a view {x, y, z, th, asp, ox, oy} (axes of the camera, half its height at one metre, shift of the middle).
// far(d): how far the beam goes in that direction, metre: metres in a unit of the view. The lamp is held in the right hand, a
// little below and beside the eye: just enough for things to have a form.
function beam(lamp,a,strength,far,metre=1){
  const off={uTorch:[0,0,0],uTorchAt:[0,0,0],uTorchTo:[0,0,1,1],uTorchCut:[1,1]};if(!lamp||!(lamp.power>0)||!a)return off;
  const x=(lamp.x*2-1-a.ox)*a.th*a.asp,y=(1-lamp.y*2-a.oy)*a.th,d=unit([0,1,2].map(i=>a.x[i]*x+a.y[i]*y-a.z[i])),r=far(d),q=lamp.power*lamp.power*strength*pale(r*metre);if(!(q>0))return off;
  const hang=Math.min(r*.06,2/metre),at=[0,1,2].map(i=>(a.x[i]*.8-a.y[i]*.6)*hang);
  return {uTorch:COLOR.map(c=>c*q),uTorchAt:at,uTorchTo:[...unit([0,1,2].map(i=>d[i]*r-at[i])),Math.cos(Math.atan(CONE))],uTorchCut:[Math.cos(Math.atan(CONE*.97)),r]};
}
// The way from an eye to a ball of radius R; past its rim, to the horizon.
function reach(eye,R,d){const b=dot(eye,d),r=len(eye),c=Math.max((r-R)*(r+R),0),q=b*b-c;return b<0&&q>=0?Math.max(-b-Math.sqrt(q),r-R):Math.sqrt(c);}

const CSS=`.lamp.glass{position:absolute;z-index:4;left:var(--edge,20px);bottom:86px;--glass-r:28px;width:56px;height:56px;display:grid;place-items:center;padding:0;border:0;cursor:pointer;opacity:0;visibility:hidden;transform:scale(.7);transition:opacity .35s,transform .35s cubic-bezier(.2,1.3,.4,1),visibility 0s .35s,left .3s}
.lamp.glass.ready{opacity:1;visibility:visible;transform:none;transition:opacity .35s,transform .35s cubic-bezier(.2,1.3,.4,1),left .3s}
.lamp svg{width:32px;height:32px;display:block;overflow:visible}.lamp .ray{opacity:.28;transition:opacity .25s,transform .35s;transform:scaleX(.55);transform-origin:20px 16px}
.lamp:hover .ray{opacity:.7;transform:scaleX(.8)}.lamp:active svg{transform:scale(.94)}
.lamp[aria-pressed=true]{color:#1b1503;background:linear-gradient(160deg,#fffdf0f2,#ffe9a3e6)}.lamp[aria-pressed=true] .ray{opacity:1;transform:none}
.lamp:focus-visible{outline:2px solid #fff;outline-offset:3px}
@media(min-width:821px){.explore:not(.near)>.lamp{left:34vw}}
@media(max-width:820px){.explore>.lamp{bottom:auto;top:calc(58svh - 172px);left:20px}}
@media(prefers-reduced-motion:reduce){.lamp.glass,.lamp.glass.ready,.lamp .ray{transition:none}}`;
const ICON='<svg viewBox="0 0 32 32" aria-hidden="true"><g transform="rotate(-38 16 16)"><path fill="currentColor" fill-rule="evenodd" d="M1.5 13.2h12.2l4.3-2.7h2.5v11h-2.5l-4.3-2.7H1.5a1 1 0 0 1-1-1v-3.6a1 1 0 0 1 1-1zM7 14.9a1.1 1.1 0 1 0 0 2.2h2.4a1.1 1.1 0 1 0 0-2.2z"/><g class="ray" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round"><path d="M24 16h7M23.8 11.6l6-2.6M23.8 20.4l6 2.6"/></g></g></svg>';

function mount(parent,opt){
  if(!document.getElementById('lamp-css')){const s=document.createElement('style');s.id='lamp-css';s.textContent=CSS;document.head.append(s);}
  const b=document.createElement('button');b.type='button';b.className='lamp glass';b.innerHTML=ICON;b.tabIndex=-1;parent.append(b);
  let on=false,self=false,refused=false,dark=false,shown=false,power=0,raf=0,then=0,lit=null;const at={x:.5,y:.5},to={x:.5,y:.5},calm=matchMedia('(prefers-reduced-motion:reduce)');
  // What takes the light now, and how high the star stands under the camera (its sine); null where there is nothing to light.
  function scene(){
    const v=opt.view&&opt.view();if(!v)return null;
    if(v.searchlight){const s=v.state(),p=s.sun;if(!p&&!s.starless||!s.craft&&!s.near&&s.altitude>NEAR)return null;const f=(a,o)=>[Math.cos(a*RAD)*Math.cos(o*RAD),Math.sin(a*RAD),Math.cos(a*RAD)*Math.sin(o*RAD)];return {v,s:null,high:s.starless?-1:s.craft?s.shadow?-1:1:dot(f(s.lat,s.lon),f(p.lat,p.lon)),low:s.craft||!s.near||v.under||v.depth?Infinity:s.altitude,town:s.town,shines:SHINES.has(s.body),anchor:v.anchor};}
    if(v.body&&v.body.view&&v.body.view.type==='star')return null;
    if(v.probe&&v.live===v.probe)return v.probe.lost?null:{v,s:v.probe,high:v.probe.lit<.5?-1:1,low:Infinity,anchor:v.anchor};   // a craft is dark in the shadow of its planet only
    const s=[v.stage,v.live,v].find(x=>x&&x.eye&&(x.sunDir||x.sun));if(!s||s.sea&&s.sea.on||s.altitude>NEAR)return null;   // under water a diver's lamp goes on by itself
    return {v,s,high:Math.max(...[s.eye,s.cam&&!s.orbit?s.cam.dir:s.eye].map(p=>dot(unit(p),unit(s.sunDir||s.sun)))),low:s.altitude,anchor:s.anchor||v.anchor};
  }
  function give(q){if(lit&&(!q||lit.s!==q.s)&&lit.s)lit.s.lamp=null;lit=q;if(!q)return;if(!q.s)return void q.v.searchlight(power*power,at.x,at.y);q.s.lamp=power>0?{power,x:at.x,y:at.y}:null;q.s.still=false;q.v.wake();}
  function step(t){
    raf=0;const dt=Math.min(.1,(t-then)/1000||0),q=scene(),want=on&&dark&&q?1:0;then=t;power=calm.matches?want:want>power?Math.min(want,power+dt*(self?.7:3.2)):Math.max(want,power-dt*(self?.7:4.5));
    const k=calm.matches?1:1-Math.exp(-dt*12);at.x+=(to.x-at.x)*k;at.y+=(to.y-at.y)*k;give(q);if(power!==want||want&&Math.hypot(to.x-at.x,to.y-at.y)>5e-4)run();
  }
  function run(){if(!raf){if(!power)then=performance.now();raf=requestAnimationFrame(step);}}
  function middle(q){const a=q&&q.anchor,o=q&&q.s?q.s.orbit:q&&q.v.state().orbit;to.x=o&&a?a.x:.5;to.y=o&&a?a.y:.5;}
  function look(){
    const q=shown?scene():null;dark=!!q&&q.high<(dark?DUSK+.02:DUSK);
    if(b.classList.contains('ready')!==dark){b.classList.toggle('ready',dark);b.tabIndex=dark?0:-1;if(!dark){if(document.activeElement===b)b.blur();press(false,true);}}
    if(on?self&&!alone(q,true):!refused&&dark&&alone(q))press(!on,true);
    if(!q&&lit){power=0;give(null);}else if(q&&on){middle(q);if(Math.hypot(to.x-at.x,to.y-at.y)>5e-4)run();}
  }
  function press(v,own=false){if(!own)refused=!v;if(on===v)return;on=v;self=own;b.setAttribute('aria-pressed',on);b.title=T(on?'Выключить прожектор':'Включить прожектор');b.setAttribute('aria-label',T('Прожектор'));if(on){middle(scene());if(!power)Object.assign(at,to);}run();}
  function words(){b.title=T(on?'Выключить прожектор':'Включить прожектор');b.setAttribute('aria-label',T('Прожектор'));b.setAttribute('aria-pressed',on);}
  b.onclick=()=>press(!on);const beat=setInterval(()=>{if(!document.hidden)look();},200);words();
  return {box:b,put:press,words,look,get on(){return on;},get power(){return power;},
    show(){shown=true;look();},hide(){shown=false;look();},
    dispose(){clearInterval(beat);cancelAnimationFrame(raf);power=0;give(null);b.remove();}};
}
const api=window.GenesisLamp={mount,GLSL,alone,beam,reach,pale,NEAR};if(typeof module!=='undefined')module.exports=api;
const top=document.querySelector('.explore#top');
if(top){let view=null;const lamp=api.site=mount(top,{view:()=>{const m=window.GENESIS_EXPLORE&&window.GENESIS_EXPLORE.view;return m&&m.canvas&&m.canvas.dataset&&m.canvas.dataset.solarMinutes?null:view;}});   // the lunar demo has a lamp of its own, it goes on by itself
  addEventListener('genesis:leave',()=>{view=null;lamp.hide();});addEventListener('genesis:land',e=>{view=e.detail.view;lamp.show();});if(T.onchange)T.onchange(()=>lamp.words());}
})();
