// Bake display materials for the NASA LRO GLB. Run with glTF Transform 4.2.1,
// draco3dgltf and sharp. GPU-TWIN: exempt — one-time presentation asset bake.
import {NodeIO} from '@gltf-transform/core';
import {ALL_EXTENSIONS} from '@gltf-transform/extensions';
import {prune} from '@gltf-transform/functions';
import draco from 'draco3dgltf';
import sharp from 'sharp';
const io=new NodeIO().registerExtensions(ALL_EXTENSIONS)
  .registerDependencies({'draco3d.decoder':await draco.createDecoderModule()});
const doc=await io.read(process.argv[2]);
const root=doc.getRoot();
for(const e of root.listExtensionsUsed())
  if(['EXT_texture_webp','KHR_draco_mesh_compression'].includes(e.extensionName))e.dispose();
for(const t of root.listTextures())if(t.getMimeType()==='image/webp')
  t.setImage(await sharp(t.getImage()).png().toBuffer()).setMimeType('image/png');

async function chart(name,shade){
  const n=512, pixels=Buffer.alloc(n*n*3);
  for(let y=0;y<n;y++)for(let x=0;x<n;x++){
    const rgb=shade(x,y);
    for(let k=0;k<3;k++)pixels[(y*n+x)*3+k]=Math.min(255,Math.max(0,rgb[k]));
  }
  return doc.createTexture(name).setMimeType('image/png')
    .setImage(await sharp(pixels,{raw:{width:n,height:n,channels:3}}).png().toBuffer());
}
const cells=await chart('Cell strings',(x,y)=>{
  if(x%64<2||y%32<2)return [85,91,104];
  if(x%32===16||y%8===0)return [53,68,99];
  const d=6*Math.sin((x>>6)*7+(y>>5)*17);
  return [25+d,39+d,68+d];
});
const foil=await chart('Silver blankets',(x,y)=>{
  const u=x*Math.PI/256,v=y*Math.PI/256;
  const a=Math.sin(9*u+3*v+2*Math.sin(6*v+u));
  const b=Math.sin(15*v-5*u+2*Math.sin(4*u-3*v));
  const c=Math.sin(39*u+21*v+4*b);
  const l=x%256<4||y%256<4?97:151+27*a+18*b+9*c+43*(1-Math.abs(a))**8;
  return [l,l+2,l+5];
});
for(const mesh of root.listMeshes())for(const p of mesh.listPrimitives()){
  const m=p.getMaterial(),name=m?.getName();
  if(name!=='foil_silver'&&name!=='shiny_panel')continue;
  const panel=name==='shiny_panel';
  m.setBaseColorTexture(panel?cells:foil).setRoughnessFactor(panel?.32:.52).setMetallicFactor(panel?.12:.35);
  const pos=p.getAttribute('POSITION'),normal=p.getAttribute('NORMAL');
  const uv=doc.createAccessor().setType('VEC2').setBuffer(root.listBuffers()[0])
    .setArray(new Float32Array(pos.getCount()*2));
  for(let i=0;i<pos.getCount();i++){
    const [x,y,z]=pos.getElement(i,[]),[a,b,c]=normal.getElement(i,[]).map(Math.abs);
    uv.setElement(i,panel?[x*1.5,z*1.5]:a>b&&a>c?[z,y]:b>c?[x,z]:[x,y]);
  }
  p.setAttribute('TEXCOORD_0',uv);
}
await doc.transform(prune());
await io.write(process.argv[3],doc);
