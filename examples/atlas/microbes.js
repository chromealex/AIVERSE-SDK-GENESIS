// Microbes in close-up: a cut piece of a microbial mat (millimetres) and its cells (micrometres),
// drawn in the page, since no single mesh of a microbe says anything at the scale of the other cards.
// What it rests on: the layers and sizes are those of Earth's mats (light-harvesting cells on top,
// purple sulphur bacteria below, black iron sulphide under them; filaments 4-6 um wide, rods 1-3 um),
// the colours come from the planet's star (`look` of the species). Life in rock or under ice has no
// light: colourless rods and spheres in slime on mineral grains. The page says that this is a drawing.
import * as THREE from 'three';
import {RoomEnvironment} from 'three/addons/environments/RoomEnvironment.js';

function random(seed){let a=seed>>>0;return()=>{a=a+0x6D2B79F5|0;let t=Math.imul(a^a>>>15,1|a);t=t+Math.imul(t^t>>>7,61|t)^t;return((t^t>>>14)>>>0)/4294967296;};}
// Smooth value noise, about -1..1.
function noise(seed){
  const h=(x,y,z)=>{let n=Math.imul(x,374761393)^Math.imul(y,668265263)^Math.imul(z,2147483647)^Math.imul(seed,1274126177);n=Math.imul(n^n>>>13,1274126177);return((n^n>>>16)>>>0)/2147483648-1;};
  const s=t=>t*t*(3-2*t),l=(a,b,t)=>a+(b-a)*t;
  const one=(x,y,z)=>{const i=Math.floor(x),j=Math.floor(y),k=Math.floor(z),u=s(x-i),v=s(y-j),w=s(z-k);
    const f=c=>l(l(h(i,j,c),h(i+1,j,c),u),l(h(i,j+1,c),h(i+1,j+1,c),u),v);return l(f(k),f(k+1),w);};
  return(x,y=0,z=0,n=4)=>{let r=0,a=.55;for(let i=0;i<n;i++){r+=a*one(x,y,z);x*=2.03;y*=2.03;z*=2.03;a*=.5;}return r;};
}
// Colours by the light the cells live on (see microbes() in src/ExoplanetReply.h).
const PALETTES=[
  [/colourless/,{dark:true,cells:['#d9d2bd','#c7ccc4','#e4dcc8'],slime:'#cfd6cf'}],
  [/near-black/,{top:['#2b1a30','#1b1420'],layers:['#3a1d45','#5c2a5e','#7a3a5e'],cells:['#55306a','#3d2450','#6d3b6b'],rods:['#a4466f','#8d3a66']}],
  [/red-brown/,{top:['#6d3325','#4a2320'],layers:['#5e2a2a','#6d2f49','#824466'],cells:['#8a4030','#6e2f2c','#9a5638'],rods:['#a4486f','#8a3b62']}],
  [/./,{top:['#8d7430','#3f6b3f'],layers:['#2f6f55','#2a5b52','#94506f'],cells:['#3f8f62','#2f7a5f','#6ea04a'],rods:['#b0527c','#96436c']}],
];
const palette=look=>PALETTES.find(([k])=>k.test(look||''))[1];

function add(scene,geo,mat,list){
  const m=new THREE.InstancedMesh(geo,mat,list.length);
  list.forEach((o,i)=>{m.setMatrixAt(i,o.m);if(o.c)m.setColorAt(i,o.c);});
  m.castShadow=m.receiveShadow=true;m.frustumCulled=false;scene.add(m);return m;
}
// Fine grain of the cell contents and slime, seen as a rough sheen.
function grain(seed,size=128){const n=noise(seed),d=new Uint8Array(size*size*4);for(let y=0;y<size;y++)for(let x=0;x<size;x++){const v=128+110*n(x*.16,y*.16,0);d.set([v,v,v,255],(y*size+x)*4);}const t=new THREE.DataTexture(d,size,size);t.wrapS=t.wrapT=THREE.MirroredRepeatWrapping;t.magFilter=THREE.LinearFilter;t.minFilter=THREE.LinearMipmapLinearFilter;t.generateMipmaps=true;t.needsUpdate=true;return t;}
const matrix=(p,q,s)=>new THREE.Matrix4().compose(p,q,s);
const UP=new THREE.Vector3(0,1,0);
const wet=(o={})=>new THREE.MeshPhysicalMaterial({roughness:.5,clearcoat:.45,clearcoatRoughness:.3,...o});
const tint=(hex,r,k=.12)=>{const c=new THREE.Color(hex);return c.offsetHSL((r()-.5)*k*.25,(r()-.5)*k,(r()-.5)*k);};

// A block 10 x 10 mm, 5 mm deep.
function mat(scene,pal){
  const r=random(7),n=noise(3),S=10,D=5,N=170;
  const top=(x,z)=>.42*n(x*.32,z*.32,5)+.13*n(x*1.3,z*1.3,1)+.035*n(x*5,z*5,2);
  const colour=new THREE.Color(),a=new THREE.Color(pal.top[0]),b=new THREE.Color(pal.top[1]);
  const g=new THREE.PlaneGeometry(S,S,N,N);g.rotateX(-Math.PI/2);
  const p=g.attributes.position,c=new Float32Array(p.count*3);
  for(let i=0;i<p.count;i++){const x=p.getX(i),z=p.getZ(i);p.setY(i,top(x,z));
    colour.copy(a).lerp(b,THREE.MathUtils.smoothstep(n(x*.8,z*.8,9)+.35*n(x*6,z*6,4),-.35,.35)).multiplyScalar(.85+.3*n(x*9,z*9,8));c.set([colour.r,colour.g,colour.b],i*3);}
  g.setAttribute('color',new THREE.BufferAttribute(c,3));g.computeVertexNormals();
  const skin=new THREE.Mesh(g,wet({vertexColors:true,roughness:.5}));skin.receiveShadow=true;scene.add(skin);
  // Cut faces: the layers, by depth, on wavy borders. Their last one is sand.
  const L=[[.28,pal.top[0]],[.95,pal.layers[0]],[1.35,pal.layers[1]],[1.95,pal.layers[2]],[3.1,'#17150f'],[9,'#8f7f63']].map(([d,h])=>[d,new THREE.Color(h)]);
  const at=(x,z,d)=>{const w=.22*n(x*.9,z*.9,d*.4+20)+.07*n(x*4,z*4,d*3);let k=0;while(k<L.length-1&&d+w>L[k][0])k++;
    const f=k?THREE.MathUtils.smoothstep(d+w-L[k-1][0],0,.13):1;colour.copy(L[Math.max(k-1,0)][1]).lerp(L[k][1],f);
    const lam=.5+.5*Math.sin(d*42+5*n(x*1.4,z*1.4,d));return colour.multiplyScalar(.78+.22*lam+.35*n(x*7,z*7,d*14));};
  for(let side=0;side<4;side++){
    const f=new THREE.PlaneGeometry(S,D,220,130),q=f.attributes.position,e=new Float32Array(q.count*3);
    for(let i=0;i<q.count;i++){const u=q.getX(i),d=D/2-q.getY(i);let x,z;
      if(side===0){x=u;z=S/2;}else if(side===1){x=S/2;z=-u;}else if(side===2){x=-u;z=-S/2;}else{x=-S/2;z=u;}
      const y=top(x,z)*(1-d/D)-d,h=d<.02?0:.07*n(u*3,d*7,side*9)+.03*n(u*10,d*16,side);
      at(x,z,d);e.set([Math.max(colour.r,0),Math.max(colour.g,0),Math.max(colour.b,0)],i*3);
      q.setXYZ(i,x+(side===1?h:side===3?-h:0),y,z+(side===0?h:side===2?-h:0));}
    f.setAttribute('color',new THREE.BufferAttribute(e,3));f.computeVertexNormals();
    const m=new THREE.Mesh(f,wet({vertexColors:true,roughness:.62,clearcoat:.35}));m.receiveShadow=true;scene.add(m);
  }
  // Sand below, sticking out of the cut.
  const stone=new THREE.IcosahedronGeometry(1,2),gp=stone.attributes.position,v=new THREE.Vector3();
  for(let i=0;i<gp.count;i++){v.fromBufferAttribute(gp,i);v.multiplyScalar(1+.28*n(v.x*1.2,v.y*1.2,v.z*1.2+40));gp.setXYZ(i,v.x,v.y,v.z);}
  stone.computeVertexNormals();
  const sand=[];
  for(let i=0;i<1500;i++){const u=(r()-.5)*S,front=i%2,d=2.9+2.05*Math.pow(r(),.75),s=.05+.13*r()*r();
    const pos=front?new THREE.Vector3(u,-d,S/2-.02):new THREE.Vector3(S/2-.02,-d,u);
    sand.push({m:matrix(pos,new THREE.Quaternion().setFromEuler(new THREE.Euler(r()*6,r()*6,r()*6)),new THREE.Vector3(s,s*(.7+.4*r()),s)),c:tint(['#b9a27a','#8c7a5c','#d6c8a8','#6f6455'][i%4],r,.15)});}
  add(scene,stone,new THREE.MeshPhysicalMaterial({roughness:.45,clearcoat:.4}),sand);
  // Filaments that glide up to the light: a felt on the surface.
  for(let k=0;k<7;k++){
    const pts=[];let x=0,z=0;for(let i=0;i<6;i++){pts.push(new THREE.Vector3(x,.018+.03*Math.sin(i/5*Math.PI*(1+k%3))+(k===6?.05*i:0),z));x+=.12+.05*r();z+=(r()-.5)*.16;}
    const t=new THREE.TubeGeometry(new THREE.CatmullRomCurve3(pts),10,.0052,4),list=[];
    for(let i=0;i<(k===6?260:1500);i++){const X=(r()-.5)*S*.985,Z=(r()-.5)*S*.985,s=.6+.8*r();
      list.push({m:matrix(new THREE.Vector3(X,top(X,Z)-.02,Z),new THREE.Quaternion().setFromAxisAngle(UP,r()*6.283),new THREE.Vector3(s,s*(.5+r()),s)),c:tint(pal.cells[i%3],r,.2)});}
    add(scene,t,wet(),list);
  }
  // Oxygen that the top layer makes stays in it as bubbles.
  const bubbles=[];
  for(let i=0;i<46;i++){const X=(r()-.5)*S*.9,Z=(r()-.5)*S*.9,s=.05+.19*r()*r();bubbles.push({m:matrix(new THREE.Vector3(X,top(X,Z)+s*.55,Z),new THREE.Quaternion(),new THREE.Vector3(s,s,s))});}
  add(scene,new THREE.SphereGeometry(1,24,16),new THREE.MeshPhysicalMaterial({color:'#eaf6f2',transparent:true,opacity:.3,roughness:.03,clearcoat:1,envMapIntensity:2.2,depthWrite:false}),bubbles).castShadow=false;
  return{eye:[11.6,8.3,14.6],target:[0,-2,0],near:.1,far:80,bar:[2,T('2 мм')],light:9};
}

// The same mat 200 times closer, or cells on a mineral grain. Micrometres.
function cells(scene,pal){
  const r=random(21),n=noise(11),v=new THREE.Vector3(),q=new THREE.Quaternion(),t=new THREE.Vector3();
  const slimeAt=[],bump={bumpMap:grain(5),bumpScale:1.5};
  if(pal.dark){
    const g=new THREE.SphereGeometry(17,320,200),p=g.attributes.position,c=new Float32Array(p.count*3),k=new THREE.Color();
    const skin=d=>1+.2*n(d.x*1.5,d.y*1.5,d.z*1.5+3)+.05*n(d.x*6,d.y*6,d.z*6);
    for(let i=0;i<p.count;i++){v.fromBufferAttribute(p,i).normalize();const h=17*skin(v);k.set('#5d6460').lerp(new THREE.Color('#8a5a3c'),THREE.MathUtils.smoothstep(n(v.x*3,v.y*3,v.z*3+9),0,.4)).multiplyScalar(.8+.5*n(v.x*14,v.y*14,v.z*14));p.setXYZ(i,v.x*h,v.y*h,v.z*h);c.set([k.r,k.g,k.b],i*3);}
    g.setAttribute('color',new THREE.BufferAttribute(c,3));g.computeVertexNormals();
    const rock=new THREE.Mesh(g,new THREE.MeshPhysicalMaterial({vertexColors:true,roughness:.6,clearcoat:.5,clearcoatRoughness:.4}));rock.position.y=-10;rock.receiveShadow=true;scene.add(rock);
    const rods=[],balls=[];
    for(let i=0;i<620;i++){
      const cluster=random(500+i%23),d=new THREE.Vector3(cluster()*2-1,.15+cluster()*.9,cluster()*2-.7).normalize();
      d.add(new THREE.Vector3((r()-.5)*.55,(r()-.5)*.55,(r()-.5)*.55)).normalize();
      const h=17*skin(d)+.45+.9*r()*r(),pos=d.clone().multiplyScalar(h);pos.y-=10;
      if(i%4){t.set(r()-.5,r()-.5,r()-.5).cross(d).normalize().addScaledVector(d,.25*(r()-.3)).normalize();q.setFromUnitVectors(UP,t);const w=.9+.3*r();rods.push({m:matrix(pos,q.clone(),new THREE.Vector3(w,.8+.6*r(),w)),c:tint(pal.cells[i%3],r,.1)});}
      else{const s=.45+.25*r();balls.push({m:matrix(pos,new THREE.Quaternion(),new THREE.Vector3(s,s,s)),c:tint(pal.cells[(i>>2)%3],r,.1)});}
      if(i%5===0)slimeAt.push([pos,d.clone()]);
    }
    add(scene,new THREE.CapsuleGeometry(.42,1.7,8,16),wet({roughness:.4,...bump}),rods);
    add(scene,new THREE.SphereGeometry(1,20,14),wet({roughness:.35}),balls);
  }else{
    // Filaments: chains of cells, a wall between each pair; some in a clear sheath.
    const disc=new THREE.LatheGeometry([[0,-.5],[.82,-.5],[.97,-.4],[1,-.25],[1,.25],[.97,.4],[.82,.5],[0,.5]].map(([x,y])=>new THREE.Vector2(x,y)),22),list=[];
    for(let k=0;k<17;k++){
      const w=1.9+1.1*r(),y=-9+k*1.05,a=(r()-.5)*1.5+(k%5===0?1.5:0),pts=[];
      for(let i=0;i<7;i++){const s=(i-3)*13;pts.push(new THREE.Vector3(Math.cos(a)*s+4*n(i*.7,k*3,1)*3+(r()-.5)*6,y+n(i*.8,k*5,2)*5,Math.sin(a)*s+n(i*.7,k*3,7)*11+(k%4-1.5)*5));}
      const curve=new THREE.CatmullRomCurve3(pts),len=curve.getLength(),step=w*.82,count=Math.floor(len/step),hue=pal.cells[k%3];
      for(let i=0;i<count;i++){const u=(i+.5)/count;curve.getPointAt(u,v);curve.getTangentAt(u,t);q.setFromUnitVectors(UP,t);const e=Math.min(1,.55+.25*Math.min(i,count-1-i));
        list.push({m:matrix(v.clone(),q.clone(),new THREE.Vector3(w*e,step*.985,w*e)),c:tint(hue,r,.09)});}
      if(k%3===0){const sh=new THREE.Mesh(new THREE.TubeGeometry(curve,140,w*1.32,18),new THREE.MeshPhysicalMaterial({color:'#dfe9dc',transparent:true,opacity:.13,roughness:.15,clearcoat:1,depthWrite:false}));scene.add(sh);}
      for(let i=0;i<5;i++)slimeAt.push([curve.getPointAt(r()),new THREE.Vector3(r()-.5,r()-.5,r()-.5).normalize()]);
    }
    add(scene,disc,wet({roughness:.45,...bump}),list);
    // Purple sulphur bacteria: rods with bright sulphur grains inside the wall.
    const rods=[],sulphur=[];
    for(let i=0;i<150;i++){
      const c=random(900+i%11),pos=new THREE.Vector3((c()-.5)*54+(r()-.5)*11,(c()-.5)*17+(r()-.5)*7,(c()-.5)*40+6+(r()-.5)*11);
      t.set(r()-.5,(r()-.5)*.7,r()-.5).normalize();q.setFromUnitVectors(UP,t);const s=.8+.4*r();
      rods.push({m:matrix(pos,q.clone(),new THREE.Vector3(s,s,s)),c:tint(pal.rods[i%2],r,.12)});
      for(let j=0;j<4;j++){v.set(r()-.5,0,r()-.5).normalize().multiplyScalar(.86).setY((r()-.5)*1.5).applyQuaternion(q).multiplyScalar(s).add(pos);const o=.13+.1*r();sulphur.push({m:matrix(v.clone(),new THREE.Quaternion(),new THREE.Vector3(o,o,o))});}
    }
    add(scene,new THREE.CapsuleGeometry(.9,1.7,8,18),wet(bump),rods);
    add(scene,new THREE.SphereGeometry(1,10,8),new THREE.MeshPhysicalMaterial({color:'#fff3b8',roughness:.2,clearcoat:1}),sulphur);
  }
  // Threads of slime (polysaccharides) that hold the mat together.
  const thread=new THREE.MeshPhysicalMaterial({color:pal.slime||'#d6dccb',emissive:pal.slime||'#d6dccb',emissiveIntensity:.18,transparent:true,opacity:.45,roughness:.3,depthWrite:false});
  for(let i=0;i<slimeAt.length;i++){
    const [a]=slimeAt[i];let b=null,d=1e9;for(let j=0;j<slimeAt.length;j++){const e=a.distanceTo(slimeAt[j][0]);if(j!==i&&e>2.5&&e<d&&(i*7+j)%3){d=e;b=slimeAt[j][0];}}
    if(!b||d>16)continue;const m=a.clone().lerp(b,.5).add(new THREE.Vector3((r()-.5)*2,(r()-.5)*2+(pal.dark?1.6:0),(r()-.5)*2));
    scene.add(new THREE.Mesh(new THREE.TubeGeometry(new THREE.CatmullRomCurve3([a,m,b]),16,.05+.09*r(),6),thread));
  }
  return pal.dark?{eye:[13,15,25],target:[1,3,3],near:.5,far:400,bar:[5,T('5 мкм')],light:30,fog:[22,60]}:{eye:[20,25,46],target:[0,-1,1],near:.5,far:400,bar:[10,T('10 мкм')],light:45,fog:[42,92]};
}

// Draws `scale` ('mat' or 'cells') of a species into `stage`. Returns what the page's viewer needs.
export async function open(stage,{look,scale,OrbitControls}){
  const pal=palette(look),w=stage.clientWidth,h=stage.clientHeight;
  const r=new THREE.WebGLRenderer({antialias:true,alpha:true});
  r.setPixelRatio(Math.min(devicePixelRatio,2));r.setSize(w,h);
  r.toneMapping=THREE.ACESFilmicToneMapping;r.toneMappingExposure=.95;r.shadowMap.enabled=true;r.shadowMap.type=THREE.PCFSoftShadowMap;
  const scene=new THREE.Scene(),pm=new THREE.PMREMGenerator(r),env=pm.fromScene(new RoomEnvironment(r),.04).texture;scene.environment=env;
  const v=scale==='mat'&&!pal.dark?mat(scene,pal):cells(scene,pal);
  if(v.fog){const back=pal.dark?'#101614':'#0e1a17';scene.background=new THREE.Color(back);scene.fog=new THREE.Fog(back,...v.fog);}
  const sun=new THREE.DirectionalLight('#fff3e0',2.3),k=v.light;sun.position.set(-k*.5,k*1.3,k*.9);sun.castShadow=true;
  Object.assign(sun.shadow.camera,{left:-k,right:k,top:k,bottom:-k,near:k*.2,far:k*4});sun.shadow.mapSize.set(2048,2048);sun.shadow.normalBias=k*.002;scene.add(sun);
  scene.traverse(o=>{if(o.material)o.material.envMapIntensity*=.38;});
  const cam=new THREE.PerspectiveCamera(32,w/h,v.near,v.far);cam.position.set(...v.eye);
  const ctl=new OrbitControls(cam,r.domElement);ctl.target.set(...v.target);ctl.enableDamping=true;ctl.enablePan=false;
  const away=cam.position.distanceTo(ctl.target);ctl.minDistance=away*.35;ctl.maxDistance=away*1.4;
  if(!matchMedia('(prefers-reduced-motion: reduce)').matches){ctl.autoRotate=true;ctl.autoRotateSpeed=.5;ctl.addEventListener('start',()=>{ctl.autoRotate=false;});}
  stage.prepend(r.domElement);
  const bar=document.createElement('div');bar.className='scalebar';bar.innerHTML='<i></i><span></span>';bar.lastChild.textContent=v.bar[1];stage.append(bar);
  let on=true;
  const resize=()=>{const W=stage.clientWidth,H=stage.clientHeight;if(!W||!H)return;cam.aspect=W/H;cam.updateProjectionMatrix();r.setSize(W,H);};
  const seen=new ResizeObserver(resize);seen.observe(stage);
  const loop=()=>{if(!on)return;requestAnimationFrame(loop);if(document.body.classList.contains('diving'))return;ctl.update();r.render(scene,cam);
    // The bar is true at the distance of the point the camera looks at.
    const px=v.bar[0]*stage.clientHeight/(2*Math.tan(cam.fov*Math.PI/360)*cam.position.distanceTo(ctl.target));bar.firstChild.style.width=px.toFixed(1)+'px';};
  loop();
  return{paint(){},dispose(){on=false;seen.disconnect();ctl.dispose();scene.traverse(o=>{o.geometry&&o.geometry.dispose();o.material&&o.material.dispose();});env.dispose();pm.dispose();r.dispose();r.domElement.remove();bar.remove();}};
}
