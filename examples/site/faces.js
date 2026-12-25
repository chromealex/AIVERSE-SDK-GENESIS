// Pictures of stars and gas planets for the lists of worlds, painted beside the page: one takes 20 to 110 ms, and a tab needs two dozen of them.
//
//   const faces=await GenesisFaces([{kelvin:4500},{gas:planet,star}]);   // data: addresses in the same order, null where a picture failed
//
// A worker draws them with the files the page has, atlas/star.js and world/gas.js. What it can not do the page paints itself, one in a turn.
(()=>{
'use strict';
function draw(job){if(job.gas)return GenesisGas.face(job.gas,job.star);const c=document.createElement('canvas');c.width=c.height=192;GenesisStar.paint(c.getContext('2d'),96,96,82,job.kelvin,.25);return c;}
const fine=job=>job.gas?.92:.9;
// The worker as text: the two files take its canvases for those of a page.
function works(){
  self.window=self;self.document={createElement:()=>new OffscreenCanvas(1,1)};
  onmessage=async({data:{files,jobs}})=>{importScripts(...files);const out=[];for(const [job,quality] of jobs)try{out.push(new FileReaderSync().readAsDataURL(await draw(job).convertToBlob({type:'image/webp',quality})));}catch(e){out.push(null);}postMessage(out);};
}
const beside=jobs=>new Promise((ok,no)=>{
  const url=URL.createObjectURL(new Blob([`${draw};(${works})();`],{type:'text/javascript'})),w=new Worker(url),end=f=>x=>{w.terminate();URL.revokeObjectURL(url);f(x);};
  w.onerror=end(e=>no(new Error('faces: '+(e.message||'no worker'))));w.onmessage=end(e=>ok(e.data));
  w.postMessage({files:['atlas/star.js','world/gas.js'].map(f=>new URL(f+(window.GENESIS_V||''),location.href).href),jobs:jobs.map(j=>[j,fine(j)])});
});
window.GenesisFaces=async jobs=>{
  let out=jobs.map(()=>null);if(jobs.length&&window.OffscreenCanvas)try{out=await beside(jobs);}catch(e){console.warn(e);}
  for(const [i,j] of jobs.entries())if(!out[i])try{if(j.gas&&!window.GenesisGas)await window.GENESIS_LOAD('world/gas.js','GenesisGas');out[i]=draw(j).toDataURL('image/webp',fine(j));await new Promise(f=>setTimeout(f));}catch(e){console.warn(e);}
  return out;
};
})();
