// Makes the animals of the world viewer from the models of tools/blender/beasts.py: pictures as JPEG and two far copies.
//   npm i meshoptimizer sharp; node tools/world/herd.mjs OUT zebra.glb elephant.glb ...
// The far copies keep skin and bones: meshes near, middle (about a third) and far (1400 triangles, legs still whole).
// AIVERSE reads neither WebP nor packed geometry, so the file is plain glTF; the server's gzip packs the numbers.
import {readFileSync,writeFileSync,copyFileSync,existsSync,mkdirSync} from 'node:fs';
import {basename,resolve} from 'node:path';
import {createRequire} from 'node:module';
import {pathToFileURL} from 'node:url';
const need=createRequire(resolve('package.json')), sharp=need('sharp');
const {MeshoptSimplifier:meshopt}=await import(pathToFileURL(need.resolve('meshoptimizer')));
await meshopt.ready;
const KIND={5126:Float32Array,5125:Uint32Array,5123:Uint16Array,5121:Uint8Array}, WIDE={SCALAR:1,VEC2:2,VEC3:3,VEC4:4,MAT4:16};
const [out,...files]=process.argv.slice(2); mkdirSync(out,{recursive:true});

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
  const level=(name,want)=>{
    const primitives=[]; let all=0;
    for(const p of source){
      const keys=Object.keys(p.attributes), data=Object.fromEntries(keys.map(k=>[k,read(p.attributes[k])])), index=Uint32Array.from(read(p.indices)), hair=j.materials[p.material].name==='hair', eye=j.materials[p.material].name==='eye';
      const n=data.POSITION.length/3; let kept=index;
      const share=Math.floor(want(index.length/3,hair,eye)); if(!share) continue;
      if(share<index.length/3){
        // Hair is thousands of loose blades, rows of two points (hair() in beasts.py): whole blades go, the rest grow wider in their place.
        if(hair){const root=Uint32Array.from({length:n},(_,i)=>i), find=i=>{while(root[i]!==i)i=root[i]=root[root[i]];return i;};
          for(let t=0;t<index.length;t+=3){root[find(index[t+1])]=find(index[t]);root[find(index[t+2])]=find(index[t]);}
          const hash=i=>(Math.imul(find(i)+1,2654435761)>>>0)/4294967296, q=share*3/index.length, r=[]; for(let t=0;t<index.length;t+=3) if(hash(index[t])<q) r.push(index[t],index[t+1],index[t+2]); kept=Uint32Array.from(r);
          const wider=Math.min(1/q,2.4)*.5, P=data.POSITION=data.POSITION.slice(); for(let i=0;i+1<n;i+=2) for(let c=0;c<3;c++){const a=P[i*3+c], b=P[i*3+3+c], m=(a+b)/2, d=(b-a)*wider; P[i*3+c]=m-d; P[i*3+3+c]=m+d;}}
        else{const wide=data.TEXCOORD_0?5:3, side=new Float32Array(n*wide); for(let i=0;i<n;i++){side.set(data.NORMAL.subarray(i*3,i*3+3),i*wide);if(wide>3)side.set(data.TEXCOORD_0.subarray(i*2,i*2+2),i*wide+3);}
          kept=meshopt.simplifyWithAttributes(index,data.POSITION,3,side,wide,[.4,.4,.4,.6,.6].slice(0,wide),null,share*3,.2,[])[0];}
      }
      const at=new Int32Array(n).fill(-1), order=[]; const packed=kept.map(i=>{if(at[i]<0){at[i]=order.length;order.push(i);}return at[i];});
      const attributes={}; for(const k of keys){const like=j.accessors[p.attributes[k]], w=WIDE[like.type], r=new data[k].constructor(order.length*w); order.forEach((i,o)=>r.set(data[k].subarray(i*w,i*w+w),o*w)); attributes[k]=put(r,like,34962);}
      const short=order.length<65536; primitives.push({attributes,indices:put(short?Uint16Array.from(packed):packed,{type:'SCALAR',componentType:short?5123:5125},34963),material:p.material}); all+=packed.length/3;
    }
    told.push(`${name} ${all}`); return {name,primitives};
  };
  const meshes=[level('near',n=>n),level('middle',(n,hair)=>hair?n*.45:n*.3),level('far',(n,hair,eye)=>hair||eye?0:1400)];
  j.meshes=meshes; j.nodes[body].mesh=0;
  for(let i=1;i<meshes.length;i++){j.nodes.push({...j.nodes[body],name:meshes[i].name,mesh:i}); for(const s of j.scenes) if(s.nodes.includes(body)) s.nodes.push(j.nodes.length-1);
    for(const n of j.nodes) if(n.children?.includes(body)) n.children.push(j.nodes.length-1);}
  const images=[]; for(const p of j.images){const v=j.bufferViews[p.bufferView], b=bin.subarray(v.byteOffset||0,(v.byteOffset||0)+v.byteLength);
    const jpg=await sharp(b).removeAlpha().resize(p.name==='orm'?1024:2048).jpeg({quality:p.name==='normal'?84:86,chromaSubsampling:p.name==='colour'?'4:2:0':'4:4:4',mozjpeg:true}).toBuffer(); images.push({name:p.name,mimeType:'image/jpeg',bufferView:view(jpg)}); told.push(`${p.name} ${jpg.length>>10} KB`);}
  j.images=images; j.accessors=accessors; j.bufferViews=views; const pad=(4-length%4)%4; if(pad){parts.push(Buffer.alloc(pad));length+=pad;} j.buffers=[{byteLength:length}];
  let text=Buffer.from(JSON.stringify(j)); text=Buffer.concat([text,Buffer.alloc((4-text.length%4)%4,32)]);
  const head=Buffer.alloc(20); head.write('glTF',0); head.writeUInt32LE(2,4); head.writeUInt32LE(28+text.length+length,8); head.writeUInt32LE(text.length,12); head.write('JSON',16);
  const mid=Buffer.alloc(8); mid.writeUInt32LE(length,0); mid.write('BIN\0',4);
  const to=`${out}/${basename(file)}`; writeFileSync(to,Buffer.concat([head,text,mid,...parts])); const about=file.replace(/\.glb$/,'.json'); if(existsSync(about)) copyFileSync(about,to.replace(/\.glb$/,'.json'));
  console.log(basename(file),((28+text.length+length)/1048576).toFixed(1)+' MB',told.join(', '));
}
