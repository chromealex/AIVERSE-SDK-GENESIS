// What is known of the 46 thousand galaxies of galaxies.bin: by row, by name, by address. For the scene and for the page of the site.
//
//   const book=GenesisGalaxyBook('world/galaxies/');
//   await book.named()      galaxies.json: those with a name in every language, in the order of the first rows
//   await book.row(i)       {row, id, key, ra, dec, mpc, kpc, kind, flat, turn, facts, ru, en, ...}; facts: a row of facts/N.json, see tools/world/galaxy_facts.py
//                          photo: {file, by, free: the licence, page, wide: width over height} for some two hundred, photos.json
//                          disc: a picture of its disc laid flat, for the famous ones, own/
//   await book.id(id)       the same by its address: 'galaxy-m33', 'galaxy-ngc-4565', 'galaxy-j188.123n25.987' for one that has no name; null: none
//   await book.find(text,n) rows whose name begins so, the best first;  await book.told()  rows people know by name
// Nothing is asked for before it is needed: a part of 512 rows is 40 KB, the names 440 KB.
((root)=>{
'use strict';
const PART=512,KIND=['disc','ball','ragged','home'],plain=s=>s.toLowerCase().replace(/[^\p{L}\d]+/gu,'');
const make=(base,open)=>{
  const get=open||(async f=>{const r=await fetch(base+f+(root.GENESIS_V||''));if(!r.ok)throw new Error(base+f+': '+r.status);return f.endsWith('.bin')?r.arrayBuffer():r.json();}),kept=new Map();
  const once=f=>{let p=kept.get(f);if(!p){p=get(f);kept.set(f,p);p.catch(()=>kept.delete(f));}return p;};
  const named=()=>once('galaxies.json').then(s=>Object.entries(s.names).map(([key,q])=>({...q,key,id:'galaxy-'+key})));
  // The rows of galaxies.bin begin with the named ones, and two of those have no name to show: their quasars do.
  const keys=()=>once('galaxies.json').then(s=>s.rows);
  const call=f=>{const n=f.n.find(x=>/^(NGC|IC) \d/.test(x))||f.n.find(x=>/^(M|UGC|ESO|DDO|PGC) \d/.test(x))||f.n[0];return n?n.toLowerCase().replace(/[^a-z0-9]+/g,'-').replace(/^-|-$/g,''):`j${f.ra.toFixed(3)}${f.dec<0?'s':'n'}${Math.abs(f.dec).toFixed(3)}`;};
  async function row(i){
    if(!(i>=0))return null;const [part,first,list,shots,people,discs]=await Promise.all([once(`facts/${Math.floor(i/PART)}.json`),keys(),named(),once('photos.json').catch(()=>({})),once('facts/people.json').catch(()=>[]),once('own/list.json').catch(()=>[])]),r=part.r[i%PART];if(!r)return null;
    const f={};part.k.forEach((k,j)=>{if(r[j]||r[j]===0&&(k==='kd'||k==='v'&&0))f[k]=r[j];});f.n=f.n||[];f.kd=f.kd||0;const own=first[i]&&list.find(q=>q.key===first[i]),key=first[i]||call(f),shot=shots[key];
    if(f.by)f.by=people[f.by-1]||null;if(f.sn)f.sn=f.sn.split(';').map(x=>{const w=x.split(' '),d=/^\d{4}(-|$)/.test(w.at(-1))?w.pop():'';return {name:w[0],type:w[1]||'',day:d};});
    return {row:i,key,id:'galaxy-'+key,en:f.n[0]||'',ra:f.ra,dec:f.dec,mpc:f.d,kpc:f.r,kind:KIND[f.kd],flat:f.q||1,turn:f.pa||0,...own,facts:f,disc:discs.includes(key)?base+'own/'+key+'.webp':null,photo:shot?{file:base+'photos/'+shot[0],by:shot[1],free:shot[2],page:'https://commons.wikimedia.org/wiki/File:'+encodeURIComponent(shot[3].replace(/ /g,'_')),wide:shot[4]}:null};}
  const spot=(names,q)=>{let a=0,b=names.length;while(a<b){const m=(a+b)>>1;names[m]<q?a=m+1:b=m;}return a;};
  async function id(s){
    const key=String(s).replace(/^galaxy-/,''),first=await keys(),n=first.indexOf(key);if(n>=0)return row(n);
    const j=/^j([\d.]+)([ns])([\d.]+)$/.exec(key);
    if(j){const b=new DataView(await once('galaxies.bin')),R=Math.PI/180,a=+j[1]*R,d=(j[2]==='s'?-1:1)*j[3]*R,w=[Math.cos(d)*Math.cos(a),Math.cos(d)*Math.sin(a),Math.sin(d)];let best=.9999999,at=-1;
      for(let i=0,k=16,c=b.getUint32(4,true);i<c;i++,k+=12){const x=b.getInt16(k,true),y=b.getInt16(k+2,true),z=b.getInt16(k+4,true),v=(x*w[0]+y*w[1]+z*w[2])/Math.sqrt(x*x+y*y+z*z);if(v>best){best=v;at=i;}}return row(at);}
    const f=await once('facts/find.json'),q=plain(key),i=spot(f.names,q);return f.names[i]===q?row(f.rows[i]):null;}
  async function find(text,most=40){
    const f=await once('facts/find.json'),q=plain(text).replace(/^messier/,'m'),out=[];if(!q)return out;
    for(let i=spot(f.names,q);i<f.names.length&&f.names[i].startsWith(q)&&out.length<4000;i++)out.push([f.names[i].length,f.rows[i]]);
    if(/^\p{L}{4}/u.test(q))f.names.forEach((n,i)=>{if(n.indexOf(q)>0)out.push([n.length+50,f.rows[i]]);});
    return [...new Set(out.sort((a,b)=>a[0]-b[0]).map(x=>x[1]))].slice(0,most);}
  return {named,keys,row,id,find,told:()=>once('facts/find.json').then(f=>f.told),rows:l=>Promise.all(l.map(row)),plain};
};
if(typeof module!=='undefined')module.exports=make;else root.GenesisGalaxyBook=make;
})(typeof self!=='undefined'?self:this);
