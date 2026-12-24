// Double and multiple stars at any age: examples/world/lives.js against the numbers it names, and the page that shows them (examples/site/lives.js).
//   node tests/lives.js
'use strict';
const path=require('path'),fs=require('fs'),ok=(c,m)=>{if(!c){console.error('FAIL '+m);process.exitCode=1;}},near=(a,b,e,m)=>ok(Math.abs(a/b-1)<e,`${m}: ${a} instead of ${b}`),root=path.join(__dirname,'../examples');
global.window=global;require(path.join(root,'atlas/star.js'));require(path.join(root,'world/lives.js'));
const T=(s,o={})=>String(s).replace(/\{(\w+)\}/g,(_,k)=>{if(o[k]==null)throw Error(s+': no '+k);return o[k];});T.code=T.locale='ru';T.n=(n,w)=>n+' '+w;T.num=String;global.T=T;
const L=window.GenesisLives,json=JSON.parse(fs.readFileSync(path.join(root,'world/suns.json'))),suns=json.suns,of=id=>L.of(suns.find(q=>q.id===id)),first=(s,id,star)=>s.events.find(e=>e.id===id&&(!star||e.star===star));
// The Sun: its light at the birth and the time its hydrogen lasts.
near(L.young(1).L,.70,.03,'light of the young Sun');near(L.hydrogen(1),10.5,.1,'hydrogen of the Sun');ok(L.hydrogen(10)<.03&&L.hydrogen(10)>.015,'hydrogen of a star of ten Suns');near(L.ash(1),.57,.05,'white dwarf of the Sun');
near(L.lobe(1),.379,.01,'room beside an equal neighbour');near(L.small(.6),.0124,.05,'radius of a white dwarf');
let n=0;for(const q of suns){const s=L.of(q);if(!s)continue;n++;const now=s.at(s.now);
  for(const b of q.bodies){const v=now.stars[b.id];if(!v)continue;near(v.R,b.radiusSun,1e-9,q.id+' radius today');near(v.K,b.kelvin,1e-9,q.id+' heat today');const w=s.at(s.now*(1+1e-7)).stars[b.id];near(w.R,b.radiusSun,.02,b.id+' just after today');near(w.K,b.kelvin,.02,b.id+' just after today');near(s.at(s.now*(1-1e-7)).stars[b.id].R,b.radiusSun,.02,b.id+' just before today');}
  for(const b of q.bodies)if(now.orbits[b.id])near(now.orbits[b.id].au,b.au,1e-6,b.id+' orbit today');
  for(let i=0;i<=3000;i++){const t=s.toT(i/3000),v=s.at(t);ok(Math.abs(s.toX(t)-i/3000)<1e-4,q.id+' the scale comes back');for(const [k,o] of Object.entries(v.stars))ok(o.K>0&&o.R>=0&&o.M>=0&&isFinite(o.L)&&isFinite(o.R),`${k} at ${t}`);for(const [k,o] of Object.entries(v.orbits))ok(o.free?o.since>=0&&o.au>0:o.au>0&&o.e>=0&&o.e<1,`orbit of ${k} at ${t}`);}
  const end=s.at(s.end);for(const b of q.bodies)if(end.stars[b.id]&&s.massive(b.id))ok(/neutron|hole|gone/.test(end.stars[b.id].kind),`${b.id} ends as ${end.stars[b.id].kind}`);}
ok(n===14,n+' systems');
// Who ends how: up to 8 Suns a white dwarf, up to about 20 a neutron star, a black hole above; the heavy one goes first.
{const s=of('spica'),a=first(s,'burst','spica'),b=first(s,'burst','spica-b');ok(a&&b&&a.t<b.t&&a.t>s.now&&a.t<.04,'Spica A goes first');ok(first(s,'gives','spica').t<a.t&&a.free,'gas goes over before, the pair breaks up');ok(s.at(a.t+1e-6).stars.spica.kind==='neutron'&&s.at(a.t+1e-6).orbits['spica-b'].free,'a neutron star flies away');const x=s.at(a.t+L.BALL/2).stars.spica;ok(x.kind==='burst'&&x.R>1000,'the ball of the explosion');}
{const s=of('wr-20a'),h=s.events.filter(e=>e.id==='hole');ok(h.length===2&&h.every(e=>e.left>10&&e.left<=28)&&!first(s,'burst'),'WR 20a leaves two holes');}
{const s=of('alpha-centauri-a'),v=s.at(s.end).stars;ok(!first(s,'burst')&&!first(s,'hole'),'no explosion at Alpha Centauri');ok(v['alpha-centauri-a'].kind==='white'&&v['alpha-centauri-a'].M<.65,'its A ends as a white dwarf');}
{const s=of('sirius');ok(s.at(.05).stars['sirius-b'].kind==='dwarf'&&s.at(.05).stars['sirius-b'].M>4&&s.at(s.now).stars['sirius-b'].kind==='white','Sirius B was the heavy one');ok(s.at(.05).orbits['sirius-b'].au<s.at(s.now).orbits['sirius-b'].au,'and stood closer');}
ok(L.of(suns.find(q=>q.id==='algol'))===null,'a pair that trades gas today has no story');
{const a=L.ember(3e-7),b=L.ember(1e-3);ok(a.kelvin>b.kelvin&&a.ms<b.ms&&a.cloud>0&&b.cloud===0,'a neutron star cools, slows, its cloud goes');}
// The page: words and numbers of every star at every event, and today back as it was.
require(path.join(root,'site/lives.js'));const page=require(path.join(root,'site/suns.js'))({T,fmt:(n,d=0)=>(+n).toFixed(d),near2:n=>String(+(+n).toPrecision(2))});
for(const f of page.stars(json)){const s=window.GenesisStarLives.story(f);if(!s)continue;const was=f.all.map(w=>JSON.stringify([w.au,w.ecc,w.periodDays,w.starK,w.starR,w.massSun,w.type,w.badge,w.line]));
  for(const e of [...s.events,{t:0},{t:s.endGyr}])for(const t of [e.t,e.t+3e-10,e.t+1e-5]){s.set(Math.min(t,s.endGyr));if(e.words)ok(e.words().join('').length>20,'words of '+e.id);
    for(const w of f.all){const got=[],l=s.line(w);page.cells(w,(id,h,b,x)=>got.push([id,h,b,x]));ok(l[0]&&l[1]&&!/NaN|undefined|null|Infinity/.test(l.join(' ')+got.join(' | ')),`${w.id} at ${t}: ${got.join(' | ')}`);ok(new Set(got.map(c=>c[0])).size===got.length,w.id+' twice in the card at '+t);}}
  {const m=s.events.find(e=>e.id==='merge');const w=m&&f.all.find(x=>x.id===m.star);if(w&&w.member.parent<0){s.set(m.t+1e-5);const got=[];page.cells(w,id=>got.push(id));ok(!got.includes('dance'),w.id+' has no neighbour after the merger');}}
  s.set(null);f.all.forEach((w,i)=>ok(JSON.stringify([w.au,w.ecc,w.periodDays,w.starK,w.starR,w.massSun,w.type,w.badge,w.line])===was[i],w.id+' today comes back'));}
if(!process.exitCode)console.log('ok');
