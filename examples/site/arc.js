/* What stands on the second arc beside a world: its moons, its spacecraft, and for the Sun all it holds.
 * One rule: whatever has a name in the scene stands on the arc of that world (or on the wheel of planets) and opens from
 * there, and the other way round. tests/site_arc.js checks it for every body.
 *
 *   GenesisArc({worlds, T, main, orbits, names, icons}).list(host, {focus, cards, rows, open, chosen}) -> items
 *     host    the world of the wheel; focus: the moon chosen on its arc, whose own spacecraft then stand after it
 *     cards   {body: craft of examples/craft/<body>.json}; rows: what the scene draws now, {id, name, kind}
 *     open    a Set of the ids of opened groups; a group with the chosen item is open anyway
 * An item is a world of the page, or {tiny: true, parent, ...}: `card` opens the card of a craft, `group` opens in place,
 * without either it is a stone seen only as a point on its orbit; a moon is one only in the old viewer of the phones,
 * the scene has every moon as a body (solar/moons.json). `live` is its name in the feed of orbits.
 */
(root=>{'use strict';
const FEW=3;                                 // so many stand on the arc by themselves, more go into a group
function make({worlds,T,main,orbits,names={},icons}){
  const made=new Map(),byId=id=>worlds.find(w=>w.id===id),once=(k,f)=>{if(!made.has(k))made.set(k,f());return made.get(k);};
  const base={set:'solar',tiny:true,sub:'',line:'',starK:5772,starL:1};
  const stone=(r,h)=>byId(r[0])||once(h.id+'/'+r[0],()=>{const sun=h.id==='sun';
    return {...base,id:r[0],title:names[r[0]]||r[1],sub:T(sun?{dwarf:'карликовая планета',comet:'комета'}[r[13]]||'астероид':'спутник'),kind:sun?r[13]:'moon',parent:h.id,thumb:sun&&r[13]!=='dwarf'?icons.rock:`solar/moons/${r[0]}.webp`,radiusKm:r[12]||null,
      ...(sun?{au:r[2]*695700/1.495979e8,ecc:r[3]}:{orbitKm:r[2]*h.radiusKm,awayKm:h.awayKm,nearKm:h.nearKm,farKm:h.farKm}),periodDays:360/r[5],line:sun?'':T('Маленький спутник. Отсюда виден только точкой на своей орбите.')};});
  const craft=(c,b)=>{const w=byId(c.live||c.id);if(w&&w.kind==='craft')return w;
    return once(b.id+'/'+c.id,()=>({...base,id:c.id,live:c.live,card:c.id,landed:!!c.at,title:T.code==='ru'?c.name.ru:c.name.en,sub:T('космический аппарат'),kind:'craft',parent:b.id,thumb:c.model||c.live?`craft/models/${c.model||c.live}.webp`:icons.craft,line:T(c.found||'')}));};
  const has=(l,id)=>l.some(x=>x.id===id||x.live===id);
  function group(b,key,title,kind,all,q){
    if(!all.length)return [];if(all.length<=FEW)return all;const id=`${b.id}-${key}`,open=q.open&&(q.open===true||q.open.has(id))||q.chosen&&has(all,q.chosen);
    const g=once(id,()=>({...base,id,group:key,title:'',kind,parent:b.id,thumb:kind==='craft'?icons.craft:icons.rock}));g.title=T(title)+' '+all.length;g.open=!!open;return open?[g,...all]:[g];
  }
  // The craft of one body: those that fly there now one by one, the landed, the silent and the passers-by in a group.
  function crew(b,q){
    const own=(q.cards&&q.cards[b.id]||[]),now=(q.rows||[]).filter(r=>r.kind==='craft'&&!own.some(c=>c.id===r.id||c.live===r.id)).map(r=>byId(r.id)||once(b.id+'/'+r.id,()=>({...base,id:r.id,card:r.id,title:r.name,sub:T('космический аппарат'),kind:'craft',parent:b.id,thumb:icons.craft})));
    const fly=[],rest=[];for(const c of own)(c.live?fly:rest).push(craft(c,b));for(const w of worlds)if(w.kind==='craft'&&w.parent===b.id&&!has(fly,w.id))fly.push(w);fly.push(...now.filter(x=>!has(fly,x.id)));
    if(b.id==='sun')return group(b,'craft','Аппараты','craft',[...fly,...rest],q);return [...fly,...group(b,'craft','Аппараты','craft',rest,q)];
  }
  function list(h,q={}){
    let out=worlds.filter(w=>w.parent===h.id&&w.kind!=='craft'&&w.set===h.set);const rows=(orbits.hosts[h.id]||[]).filter(r=>r[13]!=='craft'&&!main(r[0])),add=(l,x)=>{if(!has(l,x.id))l.push(x);};
    if(h.set!=='solar')return out;
    if(h.id==='sun'){const of=k=>rows.filter(r=>r[13]===k).map(r=>stone(r,h)).filter(x=>!has(out,x.id));
      out=[...out,...group(h,'dwarfs','Карликовые планеты','dwarf',of('dwarf'),q),...group(h,'comets','Кометы','comet',of('comet'),q),...group(h,'asteroids','Астероиды','asteroid',of('asteroid'),q)];}
    else for(const r of rows)add(out,stone(r,h));
    if(h.id!=='sun')out.sort((a,b)=>(b.radiusKm||0)-(a.radiusKm||0));
    // After the chosen one its own: the craft of a moon; of an asteroid (a child of the Sun or of the belt) its moons too, and they stay while one of them is chosen.
    const m=q.focus&&(q.focus.parent===h.id?q.focus:byId(q.focus.parent)||q.focus);if(m&&m.id!==h.id){const i=out.findIndex(x=>x.id===m.id),own=worlds.filter(w=>w.parent===m.id&&w.kind==='moon');
      if(i>=0){for(const r of orbits.hosts[m.id]||[])if(r[13]!=='craft')add(own,stone(r,m));out.splice(i+1,0,...own,...crew(m,{...q,rows:q.at===m.id?q.rows:null}));}}
    const near={...q,rows:!q.at||q.at===h.id?q.rows:null};
    for(const x of crew(h,near))add(out,x);
    return out;
  }
  return {list,find:(l,id)=>l.find(x=>x.id===id)||l.find(x=>x.live===id)};
}
root.GenesisArc=make;if(typeof module!=='undefined')module.exports=make;
})(typeof window!=='undefined'?window:globalThis);
