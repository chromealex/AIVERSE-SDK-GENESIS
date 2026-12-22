// The walk of the home page: atlas bodies at their true size beside a person, one planet at a time.
// Bodies, gaits and walking speeds come from the atlas (genesis_export); sky, soil and placing are a sketch.
import * as THREE from 'three';
import {GLTFLoader} from 'three/addons/loaders/GLTFLoader.js';
import {MeshoptDecoder} from 'three/addons/libs/meshopt_decoder.module.js';

export async function mount(o){
  const {canvas,veil,tags,planets,star,srgb,mix,calm}=o,phone=Math.min(innerWidth,innerHeight)<700;
  const renderer=new THREE.WebGLRenderer({canvas,antialias:true,powerPreference:'high-performance'});
  renderer.shadowMap.enabled=true;renderer.shadowMap.type=THREE.PCFSoftShadowMap;
  const loader=new GLTFLoader();loader.setMeshoptDecoder(MeshoptDecoder);
  const cam=new THREE.PerspectiveCamera(32,1,.1,400),files=new Map(),worlds=[];
  const load=u=>{if(!files.has(u))files.set(u,loader.loadAsync(u));return files.get(u);};
  const col=c=>new THREE.Color().setRGB(c[0],c[1],c[2],THREE.SRGBColorSpace);
  let seed=1;const rnd=()=>(seed=(seed*16807)%2147483647)/2147483647;

  async function build(i){
    const p=planets[i],cast=p.cast,scene=new THREE.Scene(),s=star(p.starK);seed=97+i*31;
    // Blue scattering times the star's light, paler as the air gets thicker.
    const thick=Math.min(1,p.environment.pressurePa/101325/6),top=mix([.46,.67,.9],[.72,.8,.84],thick).map((x,k)=>x*s[k]),low=mix(top,[.97,.95,.9].map((x,k)=>x*s[k]),.62);
    const leaf=srgb(p.leaf.rgb),soil=mix([.72,.62,.47],leaf,.42);
    scene.background=col(low);scene.fog=new THREE.Fog(col(low),14,phone?58:90);
    const dome=new THREE.Mesh(new THREE.SphereGeometry(200,24,12),new THREE.ShaderMaterial({side:THREE.BackSide,depthWrite:false,fog:false,uniforms:{a:{value:col(low)},b:{value:col(top)}},
      vertexShader:'varying float h;void main(){h=normalize(position).y;gl_Position=projectionMatrix*modelViewMatrix*vec4(position,1.);}',
      fragmentShader:'uniform vec3 a,b;varying float h;void main(){gl_FragColor=vec4(mix(a,b,smoothstep(0.,.42,h)),1.);\n#include <colorspace_fragment>\n}'}));
    scene.add(dome,new THREE.HemisphereLight(col(mix(top,[1,1,1],.4)),col(soil),1.5));
    const sun=new THREE.DirectionalLight(col(mix(s,[1,1,1],.2)),2.9);sun.position.set(-7,10,6);sun.castShadow=true;
    Object.assign(sun.shadow.camera,{left:-8,right:8,top:7,bottom:-5,near:1,far:30});sun.shadow.mapSize.set(phone?1024:2048,phone?1024:2048);sun.shadow.bias=-.0006;sun.shadow.normalBias=.02;scene.add(sun);
    // Ground: flat where the animals walk, low hills behind.
    const g=new THREE.PlaneGeometry(240,170,120,85);g.rotateX(-Math.PI/2);g.translate(0,0,-60);
    const v=g.attributes.position,tint=new Float32Array(v.count*3),a=col(soil),b=col(mix(soil,leaf,.55)),c=new THREE.Color();
    for(let k=0;k<v.count;k++){const x=v.getX(k),z=v.getZ(k),far=THREE.MathUtils.smoothstep(-z,7,60);
      const n=Math.sin(x*.07+i)*Math.cos(z*.09)+.5*Math.sin(x*.19+z*.13+i*2);v.setY(k,far*(3.4+n*3.2));
      c.lerpColors(a,b,.5+.5*Math.sin(x*.55+Math.sin(z*.8)*2)*Math.cos(z*.45+x*.2));tint.set([c.r,c.g,c.b],k*3);}
    g.setAttribute('color',new THREE.BufferAttribute(tint,3));g.computeVertexNormals();
    const land=new THREE.Mesh(g,new THREE.MeshLambertMaterial({vertexColors:true}));land.receiveShadow=true;scene.add(land);
    const height=(x,z)=>{const far=THREE.MathUtils.smoothstep(-z,7,60);return far*(3.4+(Math.sin(x*.07+i)*Math.cos(z*.09)+.5*Math.sin(x*.19+z*.13+i*2))*3.2);};

    // Plants: every kind once, drawn many times.
    const scatter=async(url,n,where,cast_)=>{const f=await load(url);f.scene.updateMatrixWorld(true);const spots=[];
      for(let k=0;k<n;k++){const [x,z]=where(k),q=new THREE.Object3D();q.position.set(x,height(x,z),z);q.rotation.y=rnd()*6.28;q.scale.setScalar(.75+rnd()*.5);q.updateMatrix();spots.push(q.matrix);}
      f.scene.traverse(m=>{if(!m.isMesh)return;const im=new THREE.InstancedMesh(m.geometry,m.material,n);im.castShadow=cast_;im.receiveShadow=true;im.frustumCulled=false;
        spots.forEach((q,k)=>im.setMatrixAt(k,new THREE.Matrix4().multiplyMatrices(q,m.matrixWorld)));scene.add(im);});};
    const lane=()=>{let z=1.9-rnd()*rnd()*17;return [(rnd()-.5)*(12+Math.abs(z-6)*1.5),z];};
    const jobs=[];
    if(cast.ground)jobs.push(scatter(cast.ground,phone?46:130,lane,!phone));
    if(cast.shrub)jobs.push(scatter(cast.shrub,phone?9:20,k=>[(k%2?1:-1)*(3.5+rnd()*12),-3.5-rnd()*13],true));
    if(cast.tree)jobs.push(scatter(cast.tree,phone?4:10,k=>{const z=-(phone?38:20)-rnd()*(phone?14:34);return [(phone?-.2:.12)*-z+k*(phone?5:3.4)+rnd()*3,z];},false));

    // Walkers cross the frame and come round again, at the speed of their own gait.
    const walkers=[],span=phone?3.4:7,add=async(a,slot,n)=>{
      const f=await load(a.glb),root=f.scene;   // every body is used once
      root.traverse(m=>{if(m.isMesh){m.castShadow=true;m.frustumCulled=false;}});
      const box=new THREE.Group();box.add(root);box.rotation.y=a.back?-Math.PI/2:Math.PI/2;scene.add(box);
      const mixer=new THREE.AnimationMixer(root),clip=f.animations.find(k=>k.name===(a.flies?'Flap':'Walk'))||f.animations[0];
      if(clip)mixer.clipAction(clip).play();
      walkers.push({a,box,mixer,z:a.flies?-2.5:1.1-slot*1.5,y:a.flies?2.35:0,x0:-span+2*span*((n*.37+.18)%1),v:(a.flies?2.2:a.speed||.8)*(a.back?-1:1),head:a.flies?a.top*.8:a.top});
    };
    const beasts=cast.animals.map((a,k)=>({...a,back:k===2}));
    beasts.forEach((a,k)=>jobs.push(add(a,k+(k>0?1:0),k)));
    jobs.push(human().then(h=>{walkers.push({a:{human:true},box:h.box,mixer:h.mixer,z:-1.1,y:0,x0:phone?.9:1.6,v:0,head:1.86,shared:true});}));
    await Promise.all(jobs);
    return {scene,walkers,span,sky:low};
  }
  const told=document.querySelector('.told');
  let person=null;
  function human(){return person=person||load(o.human.glb).then(f=>{const box=new THREE.Group();box.add(f.scene);box.rotation.y=-.5;
    f.scene.traverse(m=>{if(m.isMesh){m.castShadow=true;m.frustumCulled=false;}});
    const mixer=new THREE.AnimationMixer(f.scene);mixer.clipAction(f.animations.find(k=>k.name==='Idle')).play();return {box,mixer};});}

  let at=-1,want=0,u=0,live=null,time=0,last=0,visible=false,px=0,run=0;const labels=new Map();
  const fade=to=>new Promise(ok=>{veil.style.transition=calm?'none':'opacity .32s';veil.style.opacity=to;setTimeout(ok,calm?0:330);});
  async function show(i){
    want=i;if(run)return;run=1;
    while(at!==want){
      const next=want;await fade(1);
      worlds[next]=worlds[next]||build(next);const w=await worlds[next];
      if(next!==want)continue;
      veil.style.background=`rgb(${w.sky.map(x=>Math.round(255*x)).join(',')})`;
      const h=w.walkers.find(x=>x.shared);if(h)w.scene.add(h.box);
      live=w;at=next;tags.innerHTML='';labels.clear();
      for(const x of w.walkers){const e=document.createElement(x.a.human?'span':'a');
        if(x.a.human){e.hidden=true;}else{e.href=`atlas/#${planets[next].slug}/${x.a.id}`;e.innerHTML=o.label(x.a);}tags.append(e);labels.set(x,e);}
      frame(performance.now(),true);await fade(0);
      if(planets[next+1]&&!worlds[next+1])(worlds[next+1]=build(next+1)).catch(()=>{});
    }
    run=0;
  }
  function size(){const w=canvas.clientWidth,h=canvas.clientHeight;if(!w)return;renderer.setPixelRatio(Math.min(devicePixelRatio||1,phone?1.5:1.75));renderer.setSize(w,h,false);cam.aspect=w/h;cam.fov=w<h?46:31;cam.updateProjectionMatrix();if(live)frame(performance.now(),true);}
  const p3=new THREE.Vector3();
  function frame(now,once){
    if(!live)return;const dt=Math.min(.05,(now-last)/1000||0);last=now;if(!calm)time+=dt;
    const tall=cam.aspect<1;px+=((u-.5)*1.6-px)*.08;
    cam.position.set(px*1.2,1.32,tall?9.4:8.6);cam.lookAt(px*.55,tall?1.55:1.42,0);
    const W=canvas.clientWidth,H=canvas.clientHeight,s=live.span,used=[];
    for(const w of live.walkers){
      w.mixer.setTime(time);const x=((w.x0+w.v*time+s)%(2*s)+2*s)%(2*s)-s;w.box.position.set(x,w.y+(w.a.flies?Math.sin(time*1.3)*.12:0),w.z);
      const e=labels.get(w);if(!e||w.a.human)continue;
      p3.set(x,w.box.position.y+w.head+.12,w.z).project(cam);const lx=(p3.x*.5+.5)*W,ly=(.5-p3.y*.5)*H,half=e.offsetWidth/2;
      let yy=ly-e.offsetHeight;for(const q of used)if(Math.abs(q.x-lx)<q.half+half+8&&Math.abs(q.y-yy)<34)yy=q.y-36;
      used.push({x:lx,y:yy,half});const off=lx-half<4||lx+half>W-4||lx-half<told.offsetLeft+told.offsetWidth&&yy<told.offsetTop+told.offsetHeight+8;e.style.transform=`translate(${Math.max(4,Math.min(W-2*half-4,lx-half)).toFixed(1)}px,${yy.toFixed(1)}px)`;e.style.opacity=off?0:1;e.style.pointerEvents=off?'none':'';
    }
    renderer.render(live.scene,cam);
    if(!once&&visible)requestAnimationFrame(frame);
  }
  new ResizeObserver(size).observe(canvas);size();
  new IntersectionObserver(es=>{const on=es[es.length-1].isIntersecting&&!document.hidden;if(on&&!visible){visible=true;last=performance.now();if(!calm)requestAnimationFrame(frame);}else if(!on)visible=false;}).observe(canvas);
  document.addEventListener('visibilitychange',()=>{const r=canvas.getBoundingClientRect(),on=!document.hidden&&r.bottom>0&&r.top<innerHeight;if(on&&!visible){visible=true;last=performance.now();if(!calm)requestAnimationFrame(frame);}else if(!on)visible=false;});
  return {show,along(x){u=x;if(calm&&live)frame(performance.now(),true);},debug:()=>({at,time}),tick(t){time=t;frame(performance.now(),true);}};
}
