const fs=require('fs');const out=[];const p={addInitScript:async f=>{out.push('('+f+')();')}};const s=fs.readFileSync('flow.js','utf8');
const a=s.indexOf("const inv=fs.readFileSync"),b=s.indexOf("const os=require('child_process')");const W=ms=>new Promise(r=>setTimeout(r,ms));
(async()=>{await eval('(async()=>{'+s.slice(a,b)+'})()');await W(500);fs.writeFileSync('init.js',out.join('\n'));console.log(out.length,out.map(x=>x.length))})();
