// The ground, sky and light that the scenes of the home page share: a low star over real soil. The star's
// colour and the thickness of the air set the sky; the sky lights the scene (image-based light), so fur,
// scales and stones answer to the same star.
import * as THREE from 'three';
import {GLTFLoader} from 'three/addons/loaders/GLTFLoader.js';
import {MeshoptDecoder} from 'three/addons/libs/meshopt_decoder.module.js';

const lin=c=>new THREE.Color().setRGB(c[0],c[1],c[2],THREE.SRGBColorSpace);
const files=new Map(),loader=new GLTFLoader().setMeshoptDecoder(MeshoptDecoder);
export const load=u=>{if(!files.has(u))files.set(u,loader.loadAsync(u));return files.get(u);};

export function renderer(canvas,phone){
  const r=new THREE.WebGLRenderer({canvas,antialias:true,powerPreference:'high-performance'});
  r.toneMapping=THREE.ACESFilmicToneMapping;r.toneMappingExposure=.95;r.shadowMap.enabled=true;r.shadowMap.type=THREE.PCFSoftShadowMap;return r;
}

const maps=new Map(),pictures=new THREE.TextureLoader();
function picture(url,colour){if(!maps.has(url)){const t=pictures.load(url);t.wrapS=t.wrapT=THREE.RepeatWrapping;t.anisotropy=8;if(colour)t.colorSpace=THREE.SRGBColorSpace;maps.set(url,t);}return maps.get(url);}

// A soil or rock map in metres. Two scales of the same map are mixed by slow noise, so no tile shows.
export function material(kind,o={}){
  const u=n=>`ground/${kind}_${n}.jpg`,m=new THREE.MeshStandardMaterial({map:picture(u('colour'),true),normalMap:picture(u('normal')),roughnessMap:picture(u('orm')),aoMap:null,roughness:1,color:o.tint?lin(o.tint):0xffffff});
  m.normalScale.set(1.1,1.1);
  m.onBeforeCompile=s=>{
    s.fragmentShader=s.fragmentShader.replace('#include <common>',`#include <common>
      float hs(vec2 p){return fract(sin(dot(p,vec2(12.9898,78.233)))*43758.5453);}
      float ns(vec2 p){vec2 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);return mix(mix(hs(i),hs(i+vec2(1,0)),f.x),mix(hs(i+vec2(0,1)),hs(i+vec2(1,1)),f.x),f.y);}
      float two;`)
     .replace('#include <map_fragment>',`two=smoothstep(.3,.7,ns(vMapUv*.31)*.65+ns(vMapUv*1.3+7.)*.35);
      vec4 sampledDiffuseColor=mix(texture2D(map,vMapUv),texture2D(map,vMapUv.yx*.37+.31),two);
      sampledDiffuseColor.rgb*=.72+.5*ns(vMapUv*.12+3.)+.18*ns(vMapUv*.9);diffuseColor*=sampledDiffuseColor;`);
  };
  return m;
}

// World: star light, sky dome, ground. o: star [r,g,b], low/top sky colours (sRGB), tint, height(x,z), phone.
export function world(gl,o){
  const scene=new THREE.Scene(),dir=new THREE.Vector3(...(o.sun||[-.72,.36,.55])).normalize();
  const dome=new THREE.Mesh(new THREE.SphereGeometry(300,48,24),new THREE.ShaderMaterial({side:THREE.BackSide,depthWrite:false,fog:false,
    uniforms:{d:{value:dir},a:{value:lin(o.low)},b:{value:lin(o.top)},s:{value:lin(o.star)},g:{value:lin(o.soil)}},
    vertexShader:'varying vec3 p;void main(){p=position;gl_Position=projectionMatrix*modelViewMatrix*vec4(position,1.);}',
    fragmentShader:`uniform vec3 d,a,b,s,g;varying vec3 p;
      float hs(vec2 p){return fract(sin(dot(p,vec2(12.9898,78.233)))*43758.5453);}
      float ns(vec2 p){vec2 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);return mix(mix(hs(i),hs(i+vec2(1,0)),f.x),mix(hs(i+vec2(0,1)),hs(i+vec2(1,1)),f.x),f.y);}
      float fb(vec2 p){return ns(p)*.5+ns(p*2.1+3.)*.26+ns(p*4.3+9.)*.14+ns(p*9.1)*.07+ns(p*19.)*.03;}
      void main(){vec3 n=normalize(p);float h=max(n.y,0.),k=max(dot(n,d),0.);vec3 c=mix(a,b,pow(h,.45));
      c+=s*(.28*pow(k,5.)+.9*pow(k,60.)+9.*smoothstep(.99955,.9997,k));
      vec2 q=n.xz/(h+.12);float w=smoothstep(.5,.86,fb(q*vec2(.7,1.5)+4.))*smoothstep(.02,.2,h);c=mix(c,(a*.75+s*(.25+.5*pow(k,3.))),w*.6);
      c=mix(c,g*.45,smoothstep(0.,-.03,n.y));gl_FragColor=vec4(c,1.);
      #include <tonemapping_fragment>
      #include <colorspace_fragment>
      }`}));
  const probe=new THREE.Scene();probe.add(dome.clone());const pm=new THREE.PMREMGenerator(gl);scene.environment=pm.fromScene(probe,.015,.1,400).texture;pm.dispose();
  scene.add(dome);scene.fog=new THREE.Fog(lin(o.low),16,o.phone?90:150);
  const sun=new THREE.DirectionalLight(lin(o.star),o.power||4.4);sun.position.copy(dir).multiplyScalar(18);sun.castShadow=true;const R=o.reach||8;
  Object.assign(sun.shadow.camera,{left:-R,right:R,top:R*.7,bottom:-R*.7,near:1,far:40});sun.shadow.mapSize.setScalar(o.phone?1024:2048);sun.shadow.bias=-.0005;sun.shadow.normalBias=.015;scene.add(sun);
  const geo=new THREE.PlaneGeometry(260,190,170,130);geo.rotateX(-Math.PI/2);geo.translate(0,0,-70);
  const v=geo.attributes.position,uv=geo.attributes.uv;for(let k=0;k<v.count;k++){const x=v.getX(k),z=v.getZ(k);v.setY(k,o.height(x,z));uv.setXY(k,x/2.4,z/2.4);}geo.computeVertexNormals();
  const land=new THREE.Mesh(geo,material('earth',{tint:o.tint}));land.receiveShadow=true;scene.add(land);
  return {scene,dome,sun};
}

// Weathered boulders: a lumpy icosahedron with the rock map, half sunk.
export function stones(n,where,height,tint,rnd){
  const group=new THREE.Group(),mat=material('rock',{tint});
  for(let k=0;k<3;k++){
    const g=new THREE.IcosahedronGeometry(1,5),p=g.attributes.position,uv=g.attributes.uv,q=new THREE.Vector3();
    for(let i=0;i<p.count;i++){q.fromBufferAttribute(p,i).normalize();const a=q.x*2.1+k*9,b=q.y*2.3+k*4,c=q.z*1.9+k*7;
      let r=1+.24*Math.sin(a+1.7*Math.sin(b))*Math.cos(c)+.11*Math.sin(a*2.7+b)*Math.sin(c*2.9)+.03*Math.sin(a*8+c*7)*Math.sin(b*9);
      for(const f of [[.8,.5,.3],[-.6,.7,.5],[.1,.4,-.9],[-.7,-.1,-.6],[.3,.2,.93]]){const d=q.x*f[0]+q.y*f[1]+q.z*f[2];if(d*r>.78)r=.78/d;}   // flat broken faces
      p.setXYZ(i,q.x*r*1.2,q.y*r*.8,q.z*r);uv.setXY(i,uv.getX(i)*2.4,uv.getY(i)*1.4);}
    g.computeVertexNormals();
    const im=new THREE.InstancedMesh(g,mat,Math.ceil(n/3)),o=new THREE.Object3D();im.castShadow=im.receiveShadow=true;im.frustumCulled=false;
    for(let i=0;i<im.count;i++){const [x,z,s]=where(i*3+k);o.position.set(x,height(x,z)+s*.12,z);o.rotation.set(rnd()*.5,rnd()*6.28,rnd()*.5);o.scale.setScalar(s);o.updateMatrix();im.setMatrixAt(i,o.matrix);}
    group.add(im);
  }
  return group;
}

// A surveyor's pole, two metres in half-metre bands: the size of everything beside it.
export function pole(){
  const g=new THREE.Group(),red=new THREE.MeshPhysicalMaterial({color:0xa51d16,roughness:.42,clearcoat:.5,clearcoatRoughness:.3}),white=new THREE.MeshPhysicalMaterial({color:0xe9e5da,roughness:.45,clearcoat:.5,clearcoatRoughness:.3});
  for(let k=0;k<4;k++){const m=new THREE.Mesh(new THREE.CylinderGeometry(.017,.017,.5,20),k%2?white:red);m.position.y=.25+k*.5;g.add(m);}
  const tip=new THREE.Mesh(new THREE.SphereGeometry(.018,20,12),new THREE.MeshStandardMaterial({color:0x8d9196,metalness:1,roughness:.35}));tip.position.y=2;g.add(tip);
  g.traverse(m=>{if(m.isMesh){m.castShadow=m.receiveShadow=true;}});return g;
}

// One body of examples/coats.py: feet on the ground, clips by name.
export async function body(url,ground,shadow=true){
  const f=await load(url),inner=f.scene;inner.position.y=-(ground||0);
  inner.traverse(m=>{if(m.isMesh){m.frustumCulled=false;m.castShadow=shadow&&!m.material.alphaTest;m.receiveShadow=true;if(m.material.map)m.material.map.anisotropy=8;}});
  const box=new THREE.Group();box.add(inner);const mixer=new THREE.AnimationMixer(inner),clips=Object.fromEntries(f.animations.map(c=>[c.name,c]));
  return {box,mixer,clips,play(...names){const c=names.map(n=>clips[n]).find(Boolean)||f.animations[0];if(c){mixer.stopAllAction();mixer.clipAction(c).play();}}};
}
export {THREE,lin};
