// "Gravity shapes the body": the same grazer at the gravity of the slider, standing beside a two-metre pole.
// Bodies come from examples/coats.py (body and coat of the model), the size follows the mass.
import {THREE,renderer,world,stones,pole,body} from './real.js';

export async function mount({canvas,bodies,calm,star}){
  const phone=Math.min(innerWidth,innerHeight)<700,gl=renderer(canvas,phone);let seed=5;const rnd=()=>(seed=(seed*16807)%2147483647)/2147483647;
  const height=(x,z)=>{const far=THREE.MathUtils.smoothstep(Math.hypot(x*.7,z),9,70);return far*(7+5*Math.sin(x*.05+1)*Math.cos(z*.06)+2.5*Math.sin(x*.13+z*.09))+.03*Math.sin(x*1.1)*Math.sin(z*1.3);};
  const {scene}=world(gl,{star,sun:[-.5,.5,.72],power:5,low:[.93,.76,.62],top:[.30,.42,.62],soil:[.45,.36,.27],tint:[1,.95,.88],height,reach:4,phone});
  scene.add(stones(phone?18:42,k=>{const a=rnd()*6.28,d=3.6+rnd()*rnd()*26;return [Math.cos(a)*d*1.2,-Math.abs(Math.sin(a))*d+1.2,.08+rnd()*rnd()*.75];},height,[.92,.88,.82],rnd));
  const rod=pole();scene.add(rod);
  const cam=new THREE.PerspectiveCamera(30,1,.05,600),herd=new Map();let now=null,scale=1,turn=-.62,tilt=0,time=0,last=0,on=false,raf=0,grab=null,want=null,rest=0;
  async function get(k){if(!herd.has(k))herd.set(k,body(bodies[k].glb,bodies[k].ground).then(b=>{b.play('Idle','Walk');b.box.visible=false;scene.add(b.box);return b;}));return herd.get(k);}
  async function show(k,s){want=k;scale=s;const b=await get(k);if(want!==k)return;if(now&&now!==b)now.box.visible=false;now=b;b.box.visible=true;ask();
    if(!rest)rest=setTimeout(()=>Object.keys(bodies).forEach(get),1500);}   // the other bodies, once the first one stands
  function draw(){
    const W=canvas.clientWidth,H=canvas.clientHeight,tall=W/H<1;cam.aspect=W/H;cam.fov=tall?40:30;
    if(now){now.mixer.setTime(time);now.box.scale.setScalar(scale);now.box.rotation.y=turn;}
    const far=tall?9.2:7.6,eye=1.25+tilt;rod.position.set(tall?-1.3:-1.5,0,-.35);
    cam.position.set(0,eye,far);cam.lookAt(tall?0:-.1,tall?1.15:1.18,0);cam.setViewOffset(W,H,tall?-W*.04:-W*.09,tall?H*.075:H*.1,W,H);cam.updateProjectionMatrix();gl.render(scene,cam);
  }
  function loop(t){raf=0;const dt=Math.min(.05,(t-last)/1000||0);last=t;if(!calm)time+=dt;draw();if(on&&!calm)raf=requestAnimationFrame(loop);}
  const ask=()=>{if(!raf&&on)raf=requestAnimationFrame(loop);};
  const size=()=>{const w=canvas.clientWidth,h=canvas.clientHeight;if(!w)return;gl.setPixelRatio(Math.min(devicePixelRatio||1,phone?1.5:1.75));gl.setSize(w,h,false);if(on)draw();};
  canvas.addEventListener('pointerdown',e=>{grab=[e.clientX,e.clientY,turn,tilt];canvas.setPointerCapture(e.pointerId);});
  canvas.addEventListener('pointermove',e=>{if(!grab)return;turn=grab[2]+(e.clientX-grab[0])*.009;if(e.pointerType==='mouse')tilt=Math.max(-.8,Math.min(1.6,grab[3]+(e.clientY-grab[1])*.006));ask();});
  for(const n of ['pointerup','pointercancel'])canvas.addEventListener(n,()=>{grab=null;});
  const wide=new ResizeObserver(size);wide.observe(canvas);size();
  const seen=new IntersectionObserver(es=>{on=es[es.length-1].isIntersecting;ask();});seen.observe(canvas);
  const dispose=()=>{on=false;cancelAnimationFrame(raf);clearTimeout(rest);wide.disconnect();seen.disconnect();gl.dispose();gl.forceContextLoss();};
  return {show,draw,dispose};
}
