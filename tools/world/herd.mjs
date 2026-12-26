// Makes the animals of the world viewer from the models of tools/blender/beasts.py: pictures as JPEG and two far copies.
//   npm i meshoptimizer sharp; node tools/world/herd.mjs [--apart] OUT zebra.glb elephant.glb ...
// The far copies keep skin and bones: meshes near, middle (about a third), far (1400 triangles, legs still whole) and mark (300, for a few pixels).
// --apart, for the animals of planets: NAME.glb.gz without pictures, and NAME.webp (colour), NAME.n.webp, NAME.m.webp, which the browser
// unpacks beside the page. --large: pictures of 4096, for a lens at a metre. Numbers are rounded to what the eye can see, so they pack twice as well.
// AIVERSE reads neither WebP nor packed geometry, so the file is plain glTF; the server's gzip packs the numbers.
import {readFileSync,writeFileSync,copyFileSync,existsSync,mkdirSync} from 'node:fs';
import {basename,resolve} from 'node:path';
import {createRequire} from 'node:module';
import {gzipSync} from 'node:zlib';
import {pathToFileURL} from 'node:url';
const need=createRequire(resolve('package.json')), sharp=need('sharp');
const {MeshoptSimplifier:meshopt}=await import(pathToFileURL(need.resolve('meshoptimizer')));
await meshopt.ready;
const KIND={5126:Float32Array,5125:Uint32Array,5123:Uint16Array,5121:Uint8Array}, WIDE={SCALAR:1,VEC2:2,VEC3:3,VEC4:4,MAT4:16};
const apart=process.argv.includes('--apart'), large=process.argv.includes('--large'), [out,...files]=process.argv.slice(2).filter(a=>!a.startsWith('--')); mkdirSync(out,{recursive:true});

for(const file of files){
  const raw=readFileSync(file), size=raw.readUInt32LE(12), j=JSON.parse(raw.toString('utf8',20,20+size)), bin=raw.subarray(28+size);
  const read=i=>{const a=j.accessors[i], v=j.bufferViews[a.bufferView], T=KIND[a.componentType], w=WIDE[a.type], step=v.byteStride||T.BYTES_PER_ELEMENT*w, r=new T(a.count*w);
    const from=(v.byteOffset||0)+(a.byteOffset||0);
    for(let k=0;k<a.count;k++){const b=bin.subarray(from+k*step,from+k*step+T.BYTES_PER_ELEMENT*w); r.set(new T(new Uint8Array(b).buffer),k*w);} return r;};
  const parts=[], views=[], accessors=[]; let length=0;
  const view=(bytes,target)=>{const pad=(4-length%4)%4; if(pad){parts.push(Buffer.alloc(pad));length+=pad;} views.push({buffer:0,byteOffset:length,byteLength:bytes.length,...(target?{target}:{})}); parts.push(bytes); length+=bytes.length; return views.length-1;};
  const put=(array,like,target)=>{const w=WIDE[like.type], a={bufferView:view(Buffer.from(array.buffer,array.byteOffset,array.byteLength),target),componentType:like.componentType,count:array.length/w,type:like.type};
    if(like.normalized) a.normalized=true;
    if(like.min){a.min=Array(w).fill(Infinity);a.max=Array(w).fill(-Infinity);array.forEach((x,k)=>{a.min[k%w]=Math.min(a.min[k%w],x);a.max[k%w]=Math.max(a.max[k%w],x);});}
    accessors.push(a); return accessors.length-1;};
  for(const s of j.skins) s.inverseBindMatrices=put(read(s.inverseBindMatrices),j.accessors[s.inverseBindMatrices]);
  for(const c of j.animations) for(const s of c.samplers){s.input=put(read(s.input),j.accessors[s.input]);s.output=put(read(s.output),j.accessors[s.output]);}

  const body=j.nodes.findIndex(n=>n.mesh!=null), source=j.meshes[0].primitives, told=[];
  const level=(name,want,error=.2)=>{
    const primitives=[]; let all=0;
    for(const p of source){
      const keys=Object.keys(p.attributes), data=Object.fromEntries(keys.map(k=>[k,read(p.attributes[k])])), index=Uint32Array.from(read(p.indices)), hair=j.materials[p.material].name==='hair', eye=j.materials[p.material].name==='eye', glow=j.materials[p.material].name==='glow';
      const n=data.POSITION.length/3; let kept=index;
      const share=Math.floor(want(index.length/3,hair,eye,glow)); if(!share) continue;
      if(share<index.length/3){
        // Hair is thousands of loose blades, rows of two points (hair() in beasts.py): whole blades go, the rest grow wider in their place.
        if(hair){const root=Uint32Array.from({length:n},(_,i)=>i), find=i=>{while(root[i]!==i)i=root[i]=root[root[i]];return i;};
          for(let t=0;t<index.length;t+=3){root[find(index[t+1])]=find(index[t]);root[find(index[t+2])]=find(index[t]);}
          const hash=i=>(Math.imul(find(i)+1,2654435761)>>>0)/4294967296, q=share*3/index.length, r=[]; for(let t=0;t<index.length;t+=3) if(hash(index[t])<q) r.push(index[t],index[t+1],index[t+2]); kept=Uint32Array.from(r);
          const wider=Math.min(1/q,2.4)*.5, P=data.POSITION=data.POSITION.slice(); for(let i=0;i+1<n;i+=2) for(let c=0;c<3;c++){const a=P[i*3+c], b=P[i*3+3+c], m=(a+b)/2, d=(b-a)*wider; P[i*3+c]=m-d; P[i*3+3+c]=m+d;}}
        else{const wide=data.TEXCOORD_0?5:3, side=new Float32Array(n*wide); for(let i=0;i<n;i++){side.set(data.NORMAL.subarray(i*3,i*3+3),i*wide);if(wide>3)side.set(data.TEXCOORD_0.subarray(i*2,i*2+2),i*wide+3);}
          kept=meshopt.simplifyWithAttributes(index,data.POSITION,3,side,wide,[.4,.4,.4,.6,.6].slice(0,wide),null,share*3,error,[])[0];
          // Cloth of many seams stays far too heavy that way: for a few pixels the shape alone will do.
          if(name==='mark'&&kept.length>share*3*3) kept=meshopt.simplifySloppy(index,data.POSITION,3,null,share*3,1)[0];}
      }
      const at=new Int32Array(n).fill(-1), order=[]; const packed=kept.map(i=>{if(at[i]<0){at[i]=order.length;order.push(i);}return at[i];});
      const attributes={}; for(const k of keys){const like=j.accessors[p.attributes[k]], w=WIDE[like.type], r=new data[k].constructor(order.length*w); order.forEach((i,o)=>r.set(data[k].subarray(i*w,i*w+w),o*w)); if(apart&&r instanceof Float32Array){const step={POSITION:4096,TEXCOORD_0:8192,NORMAL:127,WEIGHTS_0:255}[k]; if(step) for(let i=0;i<r.length;i++) r[i]=Math.fround(Math.round(r[i]*step)/step);} attributes[k]=put(r,like,34962);}
      const short=order.length<65536; primitives.push({attributes,indices:put(short?Uint16Array.from(packed):packed,{type:'SCALAR',componentType:short?5123:5125},34963),material:p.material}); all+=packed.length/3;
    }
    told.push(`${name} ${all}`); return {name,primitives};
  };
  const meshes=[level('near',n=>n),level('middle',(n,hair,eye,glow)=>hair?n*.45:glow?n:n*.3),level('far',(n,hair,eye,glow)=>hair||eye?0:glow?n*.3:1400),level('mark',(n,hair,eye,glow)=>hair||eye?0:glow?n*.1:300,1)];
  j.meshes=meshes; j.nodes[body].mesh=0;
  for(let i=1;i<meshes.length;i++){j.nodes.push({...j.nodes[body],name:meshes[i].name,mesh:i}); for(const s of j.scenes) if(s.nodes.includes(body)) s.nodes.push(j.nodes.length-1);
    for(const n of j.nodes) if(n.children?.includes(body)) n.children.push(j.nodes.length-1);}
  const images=[]; for(const p of j.images){const v=j.bufferViews[p.bufferView], b=bin.subarray(v.byteOffset||0,(v.byteOffset||0)+v.byteLength);
    if(apart){const which={colour:'',normal:'.n',orm:'.m'}[p.name], size=large?(p.name==='orm'?1024:4096):p.name==='orm'?512:p.name==='normal'?1536:2048; const w=await sharp(b).removeAlpha().resize(size,null,{withoutEnlargement:true}).webp({quality:p.name==='normal'?80:82,smartSubsample:true,effort:6}).toBuffer(); writeFileSync(`${out}/${basename(file,'.glb')}${which}.webp`,w); told.push(`${p.name} ${w.length>>10} KB`); continue;}
    const jpg=await sharp(b).removeAlpha().resize(p.name==='orm'?1024:2048).jpeg({quality:p.name==='normal'?84:86,chromaSubsampling:p.name==='colour'?'4:2:0':'4:4:4',mozjpeg:true}).toBuffer(); images.push({name:p.name,mimeType:'image/jpeg',bufferView:view(jpg)}); told.push(`${p.name} ${jpg.length>>10} KB`);}
  if(apart){delete j.images;delete j.textures;delete j.samplers;for(const m of j.materials){delete m.normalTexture;delete m.occlusionTexture;const q=m.pbrMetallicRoughness;if(q){delete q.baseColorTexture;delete q.metallicRoughnessTexture;}}} else j.images=images; j.accessors=accessors; j.bufferViews=views; const pad=(4-length%4)%4; if(pad){parts.push(Buffer.alloc(pad));length+=pad;} j.buffers=[{byteLength:length}];
  let text=Buffer.from(JSON.stringify(j)); text=Buffer.concat([text,Buffer.alloc((4-text.length%4)%4,32)]);
  const head=Buffer.alloc(20); head.write('glTF',0); head.writeUInt32LE(2,4); head.writeUInt32LE(28+text.length+length,8); head.writeUInt32LE(text.length,12); head.write('JSON',16);
  const mid=Buffer.alloc(8); mid.writeUInt32LE(length,0); mid.write('BIN\0',4);
  const to=`${out}/${basename(file)}`, whole=Buffer.concat([head,text,mid,...parts]); if(apart){const z=gzipSync(whole,{level:9}); writeFileSync(to+'.gz',z); console.log(basename(file),(z.length>>10)+' KB',told.join(', ')); continue;} writeFileSync(to,whole); const about=file.replace(/\.glb$/,'.json'); if(existsSync(about)) copyFileSync(about,to.replace(/\.glb$/,'.json'));
  console.log(basename(file),((28+text.length+length)/1048576).toFixed(1)+' MB',told.join(', '));
}
