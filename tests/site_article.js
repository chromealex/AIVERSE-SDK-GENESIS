// The atlas of the site: the same stories in every language, a place of the camera for each of them, and all words translated.
//   node tests/site_article.js
'use strict';
const fs=require('fs'),path=require('path'),root=path.join(__dirname,'..'),read=p=>fs.readFileSync(path.join(root,p),'utf8'),fail=[];
const code=read('examples/site/article.js'),alive=read('examples/site/alive.js'),langs=['en','es','pt','fr','de','zh','ja'],tales=Object.fromEntries(['ru',...langs].map(l=>[l,JSON.parse(read(`examples/site/stories/${l}.json`))]));
const table=/const STOPS=(\{[\s\S]*?\n\});/.exec(code);if(!table)throw new Error('no STOPS in article.js');
const STOPS=Function('return '+table[1])(),bodies=JSON.parse(read('examples/solar/bodies.json')),list=bodies.bodies||bodies;
for(const l of langs)for(const id of new Set([...Object.keys(tales.ru),...Object.keys(tales[l])])){const a=(tales.ru[id]||[]).length,b=(tales[l][id]||[]).length;if(a!==b)fail.push(`${l}: ${id} has ${b} stories, not ${a}`);}
for(const [id,stops] of Object.entries(STOPS)){
  const told=tales.ru[id]||[],body=list.find(b=>b.id===id),places=body&&body.highlights||[];if(stops.length!==told.length)fail.push(`${id}: ${stops.length} places of the camera for ${told.length} stories`);
  stops.forEach((s,i)=>{
    if(typeof s==='number'){if(!places[s]||(places[s].lat??places[s].go?.lat)==null)fail.push(`${id}, story ${i}: no place ${s} with coordinates`);}
    else if(s&&!(Math.abs(s[0])<=90&&Math.abs(s[1])<=180&&s[2]>0))fail.push(`${id}, story ${i}: wrong place ${s}`);});
}
const dict={};for(const l of langs){dict[l]={};Function('GENESIS_LANG',read(`examples/atlas/lang/${l}.js`))(d=>Object.assign(dict[l],d));}
const words=[...(code+alive).matchAll(/\bT\('([^']*[а-яё][^']*)'/gi),.../const HEAD=(\{.*?\})/.exec(alive)[1].matchAll(/'([^']+)'/g)].map(m=>m[1]);if(words.length<15)fail.push('the words of article.js were not found');
for(const w of new Set(words))for(const l of langs)if(!dict[l][w])fail.push(`${l}: no word for «${w}»`);
if(fail.length){console.error(fail.join('\n'));process.exit(1);}
console.log(`${Object.keys(STOPS).length} worlds, ${new Set(words).size} words, ${langs.length+1} languages`);
