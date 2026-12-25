// The tabs over the main screen (examples/site/explore.js): a press changes the menu and sends the camera off in the same moment, whatever has yet to be fetched.
// The lines of the page itself are run here, between two marks, with a wheel and a scene that only write down what they are told.
//   node tests/tabs.js
'use strict';
const fs=require('fs'),path=require('path'),src=fs.readFileSync(path.join(__dirname,'../examples/site/explore.js'),'utf8'),bad=[],check=(ok,what)=>{if(!ok)bad.push(what);};
const from=src.indexOf('const newer='),to=src.indexOf('// The history of the Universe stands over the whole screen');if(from<0||to<from){console.error('explore.js: the tabs are not found');process.exit(1);}
const later=()=>{let ok;const p=new Promise(f=>{ok=f;});return Object.assign(p,{ok});},tick=()=>new Promise(ok=>setTimeout(ok));
function page(ready,out='a'){      // out: the build that is published now, the page itself is 'a'; null: no network
  const log=[],W=(id,set)=>({id,set}),worlds=[W('earth','solar'),W('sgr-a','holes'),W('my-star','mine')],far=W('star','far'),life=W('eden','life'),film=W('miller','films'),wait={far:later(),life:later(),films:later(),mine:later()};
  const st={now:worlds[0]},make=new Function('log','worlds','wait','st','kit','out',`
    let set='solar',host=worlds[0],stage='earth',mine=1,now=worlds[0],stars=null,alien=null,films=null,forge=null;const S={lead:'x'},calm=false,window={GENESIS_V:'a'},T=Object.assign(t=>t,{onchange(){}}),location={pathname:'/',reload:()=>log.push('reload')},history={replaceState:(a,b,u)=>log.push('address '+u)},fetch=async()=>{if(out===null)throw new Error('no network');return {ok:true,text:async()=>"GENESIS_V='"+out+"'"};},
      box={append:b=>log.push('says: '+b.textContent)},document={createElement:()=>({remove(){log.push('says no more');}})},scene={lift:h=>log.push('lift '+h)},svg=s=>s,flat=()=>false,sets=()=>log.push('tab '+set),row=()=>['row '+set],place=()=>{},box2=()=>{},universe=()=>log.push('film');
    const load=(k,f)=>()=>wait[k].then(v=>{if(v)f(v);return v;}),heavens=load('far',v=>stars=v),strange=load('life',v=>alien=v),cinema=load('films',v=>films=v),workshop=load('mine',v=>forge=v),benches=()=>Promise.resolve();
    const wheel={fill:(l,id)=>log.push(l[0]&&l[0].blank?'menu empty':'menu '+set+' '+id)},moons={fill:()=>{}},company=()=>log.push('moons'),land=w=>{log.push('back to '+w.id);setOut=false;},choose=w=>{if(!w)throw new Error('no world');if(w===now)return;now=w;host=w;setOut=false;log.push('fly '+w.id);};
    let press;const $=()=>({classList:{remove(){}},addEventListener:(n,f)=>{if(n==='click')press=f;}});
    if(kit)({stars,alien,films,forge}=kit);
    ${src.slice(from,to)}
    return k=>press({target:{closest:()=>({dataset:{set:k}})}});`);
  const kit={far:{lead:'star',find:id=>id==='star'?far:null,reset(){log.push('all stars');}},life:{lead:'eden',find:()=>life},films:{lead:'miller',find:()=>film},mine:{}};
  const press=make(log,worlds,wait,st,ready&&{stars:kit.far,alien:kit.life,films:kit.films,forge:kit.mine},out);return {log,press,give:(k,no)=>wait[k].ok(no?null:kit[k])};
}
(async()=>{
  for(const [k,w] of [['far','star'],['life','eden'],['films','miller'],['mine','my-star'],['holes','sgr-a']]){
    const p=page(true);p.press(k);check(p.log[0]==='tab '+k&&p.log.some(l=>l.startsWith('menu '+k))&&p.log.at(-1)==='fly '+w&&!p.log.includes('menu empty'),k+', all here: '+p.log);        // no await in between: the same frame
    if(k==='holes')continue;
    const q=page();q.press(k);check(q.log.join()===`tab ${k},menu empty,lift true`,k+', still to come, at the press: '+q.log);q.give(k);await tick();check(q.log.at(-1)==='fly '+w&&q.log.at(-2).startsWith('menu '+k),k+', come: '+q.log);
    for(const out of ['a',null]){const f=page(false,out);f.press(k);f.give(k,true);await tick();check(f.log.slice(3).join()==='says: Вкладка не загрузилась. Открыть её заново,tab solar,menu solar earth,back to earth',k+', never came: '+f.log);f.press('holes');check(f.log.includes('says no more')&&f.log.at(-1)==='fly sgr-a',k+', never came, another one: '+f.log);}
    // The site was published anew under an open page: it opens itself anew on this very tab.
    const o=page(false,'b');o.press(k);o.give(k,true);await tick();check(o.log.slice(3).join()===`address #${{far:'stars',mine:'my-star'}[k]||k},reload`,k+', an old page: '+o.log);
  }
  {const p=page();p.press('films');p.press('life');p.give('films');await tick();check(!p.log.some(l=>l.startsWith('fly')),'the tab left behind takes the camera: '+p.log);p.give('life');await tick();check(p.log.filter(l=>l.startsWith('fly')).join()==='fly eden','two presses: '+p.log);}
  {const p=page();p.press('films');p.press('solar');check(p.log.at(-1)==='back to earth','back at once: '+p.log);p.give('films');await tick();check(p.log.at(-1)==='back to earth','back at once, then the files came: '+p.log);}
  {const p=page(false,'b');p.press('films');p.give('films',true);p.press('holes');await tick();check(!p.log.includes('reload')&&p.log.at(-1)==='fly sgr-a','an old page, another tab: '+p.log);}
  {const p=page();p.press('birth');check(p.log.join()==='film','the Big Bang: '+p.log);}
  if(bad.length){console.error(bad.join('\n'));process.exit(1);}console.log('tabs: the menu and the camera answer the press itself, loaded or not');
})().catch(e=>{console.error(e);process.exit(1);});
