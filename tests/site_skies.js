// Constellations of the cards (examples/site/skies.js) at places everyone knows, and the words of black holes:
// each says where it stands, in eight languages, with nothing left untranslated.   node tests/site_skies.js
const fs=require('fs'),path=require('path'),vm=require('vm'),HERE=path.join(__dirname,'../examples/'),read=f=>fs.readFileSync(HERE+f,'utf8');
const box={console,Intl};box.window=box;vm.createContext(box);for(const f of ['atlas/star.js','site/skies.js','site/holes.js'])vm.runInContext(read(f),box,{filename:f});
const no=m=>{console.error(m);process.exitCode=1;},at=box.GenesisSkies.at;
const KNOWN={Cyg:[299.59,35.2],Aql:[288.8,10.95],Mon:[95.69,-.35],Oph:[262.17,-.58],Cen:[207.57,-59.24],Sgr:[266.42,-29.01],And:[10.68,41.27],CVn:[184.74,47.3],Vir:[187.7,12.39],Per:[49.95,41.5],UMi:[37.95,89.26],Ori:[88.79,7.4],Oct:[317,-88.9],Dor:[80.9,-69.7],Tau:[83.63,22.01],Hya:[204.25,-29.86],Cas:[350.85,58.8]};
for(const k in KNOWN)if(at(...KNOWN[k])!==k)no(`${k} is taken for ${at(...KNOWN[k])}`);
const met=new Set();for(let i=0;i<4e4;i++)met.add(at(i*137.50776%360,Math.asin(1-(2*i+1)/4e4)*180/Math.PI));if(met.size!==88)no(met.size+' constellations of 88');
const holes=JSON.parse(read('world/holes.json')).holes;let cards=0;
for(const code of ['ru','en','es','pt','fr','de','zh','ja']){
  const book={};if(code!=='ru')vm.runInNewContext(read(`atlas/lang/${code}.js`),{GENESIS_LANG:o=>Object.assign(book,o),window:{}});
  const T=(s,v)=>(book[s]||s).replace(/\{(\w+)\}/g,(m,k)=>v&&k in v?v[k]:m);T.code=code;T.locale=code;T.n=String;
  const g=box.GenesisHoles({T,fmt:String,near2:x=>String(+(+x).toPrecision(3))}),seen=new Set();
  for(const w of g.worlds({holes})){cards++;const s=[w.title,w.sub,w.line,w.about].join(' | ');
    if(/undefined|\{\w+\}/.test(s)||code!=='ru'&&/[а-яё]/i.test(s))no(code+': '+s);
    if(!w.of)g.cells(w,(id,...say)=>{const t=say.filter(x=>typeof x==='string').join(' | ');if(/undefined|NaN|\{\w+\}/.test(t)||code!=='ru'&&/[а-яё]/i.test(t))no(`${code}, ${w.id}, ${id}: ${t}`);if(process.argv[2]===code&&/^(spin|drop|known)$/.test(id))console.log(w.id,id,t);});
    if(seen.has(w.about))no(`${code}: two cards say the same: ${w.about}`);seen.add(w.about);}
}
if(!process.exitCode)console.log(`88 constellations, ${cards} cards of black holes in 8 languages`);
