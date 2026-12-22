// The walk of the home page: animals of four planets at their true size, seen by someone standing beside them.
// The place is photographed in Blender (tools/blender/walk.py): a picture of the ground lies on the ground, what grows
// stands in upright layers at its true distance, and mountains and sky are at infinity. The animals are live models that
// walk between the layers under the same star; their shadows fall on the ground and on the grass.
import * as THREE from 'three';
import {clone} from 'three/addons/utils/SkeletonUtils.js';
import {load} from './real.js';

const V_TAN=.2867;                                     // half of the 32° the pictures were taken for
const pictures=new THREE.TextureLoader();
const picture=url=>new Promise((ok,no)=>pictures.load(url,t=>{t.colorSpace=THREE.NoColorSpace;t.anisotropy=4;ok(t);},undefined,no));

// Pictures already carry their light and film; only the shadows of the animals and the wind are added.
const VERT=`varying vec3 at;
  #include <common>
  #include <shadowmap_pars_vertex>
  void main(){vec3 objectNormal=normal,transformedNormal=normalMatrix*objectNormal;vec4 worldPosition=modelMatrix*vec4(position,1.);at=worldPosition.xyz;
  #include <shadowmap_vertex>
  gl_Position=projectionMatrix*viewMatrix*worldPosition;}`;
const MOST=24;                                         // animals that darken the ground
const FRAG=body=>`varying vec3 at;uniform sampler2D map;uniform vec4 box;uniform float time,eye;uniform vec4 under[${MOST}];
  #include <common>
  #include <packing>
  #include <lights_pars_begin>
  #include <shadowmap_pars_fragment>
  #include <shadowmask_pars_fragment>
  void main(){vec4 c;${body}
  vec3 dark=c.rgb*vec3(.50,.53,.60);gl_FragColor=vec4(mix(dark,c.rgb,getShadowMask()),c.a);}`;
// Upright layer: box = half width, low, high, stiffness. Grass bends in gusts that run across the plain.
const LAYER=FRAG(`float h=max(at.y,0.),gust=sin(at.x*.35-time*1.1+at.z)*.5+.5,bend=min(h*h,h*.45)*box.w;
  float x=at.x+bend*((.05+.06*gust)*sin(time*1.9+at.x*1.3+at.z*3.)+.018*sin(time*5.3+at.x*7.+h*4.));
  c=texture2D(map,vec2(x/box.x*.5+.5,(at.y-box.y)/(box.z-box.y)));if(c.a<.004)discard;`);
// Hooves stand in the grass, not on top of its picture: blades cover the lowest part of a leg.
const BLADES=`{float k=at.x*46.+at.z*9.,b=fract(sin(floor(k)*91.7+floor(at.z*2.)*37.3)*4375.5),s=abs(fract(k)-.5)*2.;
  if(at.y<grass*(.7+.3*b)*(1.-s*s*.45))discard;}`;
function wade(m,grass){if(!grass||m.userData.wade)return;m.userData.wade=true;m.onBeforeCompile=s=>{s.uniforms.grass={value:grass};
  s.vertexShader='varying vec3 at;\n'+s.vertexShader.replace('#include <project_vertex>','#include <project_vertex>\nat=(modelMatrix*vec4(transformed,1.)).xyz;');
  s.fragmentShader='varying vec3 at;uniform float grass;\n'+s.fragmentShader.replace('void main() {','void main() {'+BLADES);};}
// The sky does not reach the ground under a body. under = x, z, half length, strength of every animal.
// Ground: every point looks up the picture where the camera at the origin saw it. box = width, low, high in tangents.
const GROUND=FRAG(`float d=-at.z;c=texture2D(map,vec2(at.x/d/box.x+.5,((at.y-eye)/d-box.y)/(box.z-box.y)));c.a=1.;
  float sky=1.;for(int i=0;i<${MOST};i++){vec2 q=(at.xz-under[i].xy)/vec2(under[i].z,under[i].z*.7);sky-=under[i].w*exp(-dot(q,q)*1.6);}c.rgb*=max(sky,.35);`);

function light(image,gl){                              // light.png: colour and a shared exponent, the whole sphere
  const c=document.createElement('canvas');c.width=image.width;c.height=image.height;const g=c.getContext('2d',{willReadFrequently:true});g.drawImage(image,0,0);
  const s=g.getImageData(0,0,c.width,c.height).data,w=c.width,h=c.height,f=new Float32Array(w*h*4);
  for(let y=0;y<h;y++)for(let x=0;x<w;x++){const a=4*(y*w+(x+w/4)%w),b=4*((h-1-y)*w+x),k=Math.pow(2,s[a+3]-128)/255;f[b]=s[a]*k;f[b+1]=s[a+1]*k;f[b+2]=s[a+2]*k;f[b+3]=1;}
  const t=new THREE.DataTexture(f,w,h,THREE.RGBAFormat,THREE.FloatType);t.mapping=THREE.EquirectangularReflectionMapping;t.minFilter=t.magFilter=THREE.LinearFilter;t.needsUpdate=true;
  const pm=new THREE.PMREMGenerator(gl),e=pm.fromEquirectangular(t).texture;pm.dispose();t.dispose();return e;
}

export async function mount(o){
  // base: address of the site's root, so the walk also runs on a page in a folder.
  const {canvas,veil,tags,planets,calm,base=''}=o,phone=Math.min(innerWidth,innerHeight)<700;
  const gl=new THREE.WebGLRenderer({canvas,antialias:true,powerPreference:'high-performance'});
  gl.toneMapping=THREE.ACESFilmicToneMapping;gl.shadowMap.enabled=true;gl.shadowMap.type=THREE.PCFShadowMap;
  const cam=new THREE.PerspectiveCamera(32,1,.3,3000),worlds=[],clock={value:0};
  let half=8;                                          // tangent of half the width of the view

  async function build(i){
    const p=planets[i],dir=base+p.walk,scene=new THREE.Scene(),W=await (await fetch(dir+'walk.json')).json(),pic=f=>picture(dir+(phone?'half/':'')+f+'.webp');
    const names=[['far',W.far],['ground',W.ground],...W.layers.map(l=>[l.file,l])],maps=await Promise.all(names.map(n=>pic(n[0])));
    const sphere=await new THREE.ImageLoader().loadAsync(dir+'light.png');
    gl.toneMappingExposure=W.exposure;scene.environment=light(sphere,gl);
    const under=Array.from({length:MOST},()=>new THREE.Vector4(0,0,1,0));
    const flat=(map,frag,box)=>new THREE.ShaderMaterial({lights:true,transparent:frag===LAYER,depthWrite:false,vertexShader:VERT,fragmentShader:frag,toneMapped:false,
      uniforms:{...THREE.UniformsUtils.clone(THREE.UniformsLib.lights),map:{value:map},box:{value:new THREE.Vector4(...box)},time:clock,eye:{value:W.eye},under:{value:under}}});
    const F=W.far,D=1500,far=new THREE.Mesh(new THREE.PlaneGeometry(F.w*D,(F.high-F.low)*D),new THREE.MeshBasicMaterial({map:maps[0],toneMapped:false,depthWrite:false,fog:false}));
    maps[0].colorSpace=THREE.SRGBColorSpace;far.position.set(0,W.eye+(F.low+F.high)/2*D,-D);far.renderOrder=-3;scene.add(far);
    const G=new THREE.PlaneGeometry(1,1,1,1);G.setAttribute('position',new THREE.Float32BufferAttribute([-12,0,-3.6, 12,0,-3.6, -150,0,-W.ground.end, 150,0,-W.ground.end],3));G.setIndex([0,1,2,2,1,3]);
    G.setAttribute('normal',new THREE.Float32BufferAttribute([0,1,0,0,1,0,0,1,0,0,1,0],3));
    const ground=new THREE.Mesh(G,flat(maps[1],GROUND,[W.ground.w,W.ground.low,W.ground.high,0]));ground.receiveShadow=true;ground.renderOrder=-2;ground.frustumCulled=false;scene.add(ground);
    W.layers.forEach((l,k)=>{const m=new THREE.Mesh(new THREE.PlaneGeometry(2*l.half,l.high-l.low),flat(maps[k+2],LAYER,[l.half,l.low,l.high,l.d>20?.35:1]));
      m.position.set(0,(l.low+l.high)/2,-l.d);m.receiveShadow=true;m.renderOrder=-l.d;scene.add(m);});
    // Behind an animal the layers are hidden by its depth, in front of it they are painted over it.
    scene.traverse(m=>{if(m.isMesh&&m.renderOrder<-3)m.renderOrder=1+1/-m.renderOrder;});

    const sun=new THREE.DirectionalLight(new THREE.Color().setRGB(...W.warm,THREE.LinearSRGBColorSpace),W.sun||5.2);
    sun.position.set(...W.towards).multiplyScalar(40).add(new THREE.Vector3(0,0,-15));sun.target.position.set(0,0,-15);sun.castShadow=true;
    Object.assign(sun.shadow.camera,{left:-24,right:24,top:13,bottom:-13,near:4,far:90});sun.shadow.mapSize.set(phone?1024:4096,phone?512:2048);sun.shadow.bias=-.0006;sun.shadow.normalBias=.03;sun.shadow.radius=4;
    scene.add(sun,sun.target);

    // Every kind has its lane between two layers and walks at the speed of its own gait; a herd keeps its order.
    const walkers=[],lanes=W.lanes;
    await Promise.all(p.cast.animals.map(async(a,k)=>{
      const f=await load(base+a.glb);f.scene.traverse(n=>{n.name=n.name||n.uuid;});const lane=a.flies?lanes[1]+1:lanes[a.lane??k%lanes.length],herd=(a.herd||[[0,0,1]]).slice(0,phone?3:9);
      herd.forEach((h,n)=>{const inner=n||f.used?clone(f.scene):f.scene;f.used=true;inner.position.y=-(a.ground||0);
        inner.traverse(m=>{if(!m.isMesh)return;m.frustumCulled=false;m.castShadow=m.receiveShadow=true;m.renderOrder=0;if(m.material.map)m.material.map.anisotropy=8;if(!a.flies)wade(m.material,W.grass??.24);});
        const box=new THREE.Group();box.add(inner);box.scale.setScalar(h[2]);box.rotation.y=(a.back?-1:1)*Math.PI/2;scene.add(box);
        const mixer=new THREE.AnimationMixer(inner),clip=f.animations.find(c=>c.name===(a.flies?'Flap':'Walk'))||f.animations[0];if(clip)mixer.clipAction(clip).play();
        const pace=a.flies?6:a.speed||.8;
        walkers.push({a,box,mixer,first:!n,lead:h,rate:1/Math.sqrt(h[2]),z:-(lane+h[1]),y:a.flies?3.6+n*.3:0,v:pace*(a.back?-1:1),top:(a.flies?a.top*.8:a.top)*h[2],long:a.long||a.top*1.4,shift:n*.37,room:1.5-Math.min(...herd.map(q=>q[0]))/2,start:a.start??(k*.41+.3)%1});});
    }));
    return {scene,walkers,W,under};
  }

  const told=o.told||document.querySelector('.told');
  let at=-1,want=0,u=.5,live=null,time=0,last=0,visible=false,px=0,drag=0,run=0;const labels=new Map();
  const fade=to=>new Promise(ok=>{veil.style.transition=calm?'none':'opacity .32s';veil.style.opacity=to;setTimeout(ok,calm?0:330);});
  async function show(i){
    want=i;if(run)return;run=1;
    while(at!==want){
      const next=want;await fade(1);
      worlds[next]=worlds[next]||build(next);const w=await worlds[next];
      if(next!==want)continue;
      live=w;at=next;tags.innerHTML='';labels.clear();gl.toneMappingExposure=w.W.exposure;
      for(const x of w.walkers)if(x.first){const e=document.createElement(x.a.id?'a':'span');
        if(x.a.id)e.href=`${base}atlas/#${planets[next].slug}/${x.a.id}`;e.className='tag';e.innerHTML=o.label(x.a);tags.append(e);labels.set(x,e);}
      await gl.compileAsync?.(w.scene,cam);frame(performance.now(),true);await fade(0);
      if(planets[next+1]&&!worlds[next+1])(worlds[next+1]=build(next+1)).catch(()=>{});
    }
    run=0;
  }
  function size(){const w=canvas.clientWidth,h=canvas.clientHeight;if(!w)return;
    const most=phone?1.6e6:5e6;gl.setPixelRatio(Math.min(devicePixelRatio||1,2,Math.sqrt(most/(w*h))));gl.setSize(w,h,false);
    // The pictures reach .74 to each side: a very wide window takes less height instead.
    cam.aspect=w/h;const t=Math.min(V_TAN,.70/cam.aspect);cam.fov=2*Math.atan(t)*180/Math.PI;half=t*cam.aspect;cam.updateProjectionMatrix();if(live)frame(performance.now(),true);}
  // A step aside: by the page's scroll, and by dragging or moving the pointer.
  canvas.addEventListener('pointermove',e=>{if(e.pointerType==='mouse')drag=(e.clientX/canvas.clientWidth-.5)*1.6;});
  const p3=new THREE.Vector3();
  function frame(now,once){
    if(!live){if(!once&&visible)requestAnimationFrame(frame);return;}const dt=Math.min(.05,(now-last)/1000||0);last=now;if(!calm)time+=dt;clock.value=time;
    const reach=live.W.step,goal=Math.max(-reach,Math.min(reach,(u-.5)*2*reach*.8+drag));px+=once&&calm?goal-px:(goal-px)*Math.min(1,dt*2.4);
    cam.position.set(px,live.W.eye,0);const t=Math.tan(cam.fov*Math.PI/360);cam.rotation.set(Math.atan(t*(live.W.pitch??.4)),0,0);cam.updateMatrixWorld();
    live.scene.children[0].position.x=px;
    const W=canvas.clientWidth,H=canvas.clientHeight,used=[];
    let shade=0;for(const w of live.walkers){
      const span=half*-w.z+live.W.step+w.long*1.2+2.5,run=2*Math.max(span,w.room);
      w.mixer.setTime((time+w.shift)*w.rate);const x=(((w.start*run+w.v*time+w.lead[0]*Math.sign(w.v))%run)+run)%run-run/2;
      w.box.position.set(x,w.y+(w.a.flies?Math.sin(time*1.3)*.15:0),w.z);
      if(!w.a.flies&&shade<MOST)live.under[shade++].set(x,w.z,w.long*w.lead[2]*.55,.8);
      const e=labels.get(w);if(!e)continue;
      p3.set(x+(w.a.flies?0:w.long*.25*Math.sign(w.v)),w.box.position.y+w.top+.12,w.z).project(cam);const lx=(p3.x*.5+.5)*W,ly=(.5-p3.y*.5)*H,wide=e.offsetWidth/2;
      let yy=ly-e.offsetHeight-6;for(const q of used)if(Math.abs(q.x-lx)<q.wide+wide+8&&Math.abs(q.y-yy)<e.offsetHeight+4)yy=q.y-e.offsetHeight-6;
      used.push({x:lx,y:yy,wide});const off=lx-wide<4||lx+wide>W-4||yy<8||lx-wide<told.offsetLeft+told.offsetWidth&&yy<told.offsetTop+told.offsetHeight+8;
      e.style.transform=`translate(${(lx-wide).toFixed(1)}px,${yy.toFixed(1)}px)`;e.style.opacity=off?0:1;e.style.pointerEvents=off?'none':'';
    }
    gl.render(live.scene,cam);
    if(!once&&visible)requestAnimationFrame(frame);
  }
  const sized=new ResizeObserver(size);sized.observe(canvas);size();
  const wake=on=>{if(on&&!visible){visible=true;last=performance.now();if(!calm)requestAnimationFrame(frame);}else if(!on)visible=false;};
  const near=new IntersectionObserver(es=>wake(es[es.length-1].isIntersecting&&!document.hidden));near.observe(canvas);
  const back=()=>{const r=canvas.getBoundingClientRect();wake(!document.hidden&&r.bottom>0&&r.top<innerHeight);};document.addEventListener('visibilitychange',back);
  return {show,name(){for(const [x,e] of labels)e.innerHTML=o.label(x.a);},along(x){u=x;if(calm&&live)frame(performance.now(),true);},close(){visible=false;live=null;sized.disconnect();near.disconnect();document.removeEventListener('visibilitychange',back);gl.dispose();gl.forceContextLoss();},
    debug:()=>({at,time,calls:gl.info.render.calls,triangles:gl.info.render.triangles}),
    tick(t,side){time=t;if(side!=null){u=.5;drag=side;px=side;}frame(performance.now(),true);}};
}
