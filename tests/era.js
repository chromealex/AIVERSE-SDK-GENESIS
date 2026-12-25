// The Solar System at any age: examples/world/era.js against the numbers it names, and the stretch of an uncertain ocean (examples/atlas/time.js).
//   node tests/era.js
'use strict';
const path=require('path'),ok=(c,m)=>{if(!c){console.error('FAIL '+m);process.exitCode=1;}},near=(a,b,e,m)=>ok(Math.abs(a/b-1)<e,`${m}: ${a} instead of ${b}`);
global.window=global;global.matchMedia=()=>({matches:false,addEventListener(){}});global.document={createElement:()=>({}),head:{append(){}}};
for(const f of ['atlas/star.js','atlas/time.js','world/era.js'])require(path.join(__dirname,'../examples',f));
const E=window.GenesisEra,ids=[['sun',null],...['mercury','venus','earth','mars','jupiter','saturn','uranus','neptune'].map(i=>[i,'sun']),['moon','earth'],['phobos','mars'],['io','jupiter']],at=t=>E.solar(t,ids),has=(t,i)=>(at(t).bodies[i]||[1])[0]>0;
// Today is today.
{const e=at(E.NOW);ok(e.today&&e.size===1&&e.kelvin===5772&&e.mass===1&&e.dust===0&&!Object.keys(e.bodies).length,'today differs from today');}
// Table 1 of Schroeder & Smith 2008: luminosity, radius, mass.
for(const [t,L,R,M] of [[7.13,1.26,1.11,1],[10,1.84,1.37,1],[12.17,2730,256,.668],[12.30,4170,179,.544]]){const s=E.sun(t);near(s.L,L,.04,`light at ${t}`);near(s.R,R,.04,`radius at ${t}`);near(s.M,M,.01,`mass at ${t}`);}
// Up to the giant the Sun only grows brighter once it has settled; nothing jumps from one step to the next.
let last=null;for(let i=0;i<=4000;i++){const t=E.toT(i/4000),s=E.sun(t);near(E.toT(E.toX(t))+1,t+1,1e-6,'the scale comes back');if(last&&t<12.29){ok(Math.abs(Math.log(s.L/last.L))<.9||t>12.1699,`the light jumps at ${t}`);if(t>.2&&t<12.169)ok(s.L>=last.L,`the light falls at ${t}`);}last=s;ok(s.K>2500&&s.K<1e5+1&&s.R>0,`numbers at ${t}`);}
// Who is there.
ok(!has(.001,'jupiter')&&has(.004,'jupiter')&&!has(.03,'moon')&&has(.06,'moon'),'births');ok(has(4,'mercury')&&has(12.16,'mercury')&&!has(12.17,'mercury')&&!has(12.17,'venus')&&!has(12.2,'earth')&&!has(12.2,'moon'),'the Sun swallows');
ok(has(13.9,'mars')&&has(13.9,'jupiter')&&has(13.9,'io')&&!has(6,'phobos'),'who is left');near(at(.3).bodies.jupiter[0],1.105,.001,'a young giant is wider');near(at(1).bodies.saturn[0],1.04,.001,'and cools');ok(at(.01).bodies.jupiter[0]>1.2&&at(.01).bodies.jupiter[0]<1.35&&!(at(4.57).bodies.jupiter)&&at(.05).bodies.jupiter[0]>at(.2).bodies.jupiter[0],'all the way');near(at(13).bodies.jupiter[1],1/.544,.001,'the orbits widen');
near(E.moon(2.46),320452,.002,'the Moon 2.46 billion years ago');near(at(E.NOW-1.4).bodies.moon[1],53.27/60.14,.001,'the orbit of the Moon');
// The ocean of a planet like Kepler-452 b: a flux that grows by a tenth in a billion years, an edge at 6.64; the stretch holds it, and today with it.
{const frames=[];for(let t=0;t<=11;t+=.5)frames.push({t,flux:.6+.0835*t,starK:5700,starRad:.005,lum:1});for(const f of frames)for(const k of ['ocean','ice','trees','over','grow','disc','melt','steam','swallow'])f[k]=0;for(const f of frames)for(const k of ['light','soil','rock','sand','air'])f[k]=[1,1,1];
 const d={id:'kepler-452b',nowGyr:6,endGyr:11,shift:0,frames,events:[{id:'runaway',t:6.64}]},b=window.GenesisTime.blur(d);ok(b&&b[0]<6&&b[0]>3&&b[1]>7,`the stretch is ${b}`);
 ok(window.GenesisTime.blur({...d,blur:undefined,events:[]})===null,'a stretch without an event');}
// What the panel says of a body without a story of its own: today is today, sunlight alone warms it, a guess at its air is not given.
{const titan={id:'titan',parent:'saturn',kind:'moon',minC:-180,meanC:-179.2,maxC:-179,pressurePa:146700,layers:[1]},moon={id:'moon',parent:'earth',kind:'moon',minC:-173,meanC:-20,maxC:127,pressurePa:3e-10},b=(w,t)=>E.body(w,t);
 near(b(titan,E.NOW).times,1,1e-9,'today');ok(!('pressurePa' in b(titan,E.NOW)),'today the air is known');near(b(titan,12.17).meanC+273.15,93.95*Math.pow(2730*.668**2,.25),.01,'Titan by the red giant');ok(b(titan,12.17).melts&&b(titan,12.17).pressurePa===null&&b(titan,12.17).layers===null,'its ice melts');
 ok(b(titan,13).meanC< -250,'and freezes by the dwarf');ok(!('pressurePa' in b(moon,10)),'a vacuum stays one');const j=t=>b({id:'jupiter',kind:'planet',parent:null,meanC:-108,pressurePa:1e5},t);ok(j(.5).meanC>-20&&!('pressurePa' in j(.5)),'a young giant is hot of itself');
 near(E.day(0),24,.01,'the day');ok(Math.abs(E.day(1.4)-18.7)<.6&&E.day(4.4)<9,'the day was shorter');}
// The Earth of the last 480 million years is as warm as its rocks say (HEAT in time.js), with no step at either end; other planets keep the model.
{const frames=[0,2,4,4.57,6].map(t=>({t,surfaceC:14,warm:[-20,30],lum:1,flux:1,starRad:.005,light:[1,1,1],soil:[1,1,1],rock:[1,1,1],sand:[1,1,1],air:[1,1,1]}));
 const d={record:{},nowGyr:4.57,endGyr:6,shift:0,frames},T=(ma,o)=>window.GenesisTime.at({...d,...o},4.57-ma/1000);
 near(T(0).surfaceC,14,1e-6,'today');near(T(152.01).surfaceC,24.5,.001,'the Morrison formation');near(T(152.01).warm[0],-9.5,.01,'the map goes with the mean');near(T(152.01,{record:null}).surfaceC,14,1e-6,'another planet');near(T(600).surfaceC,14,1e-6,'before the table');
 for(let m=0,b=null;m<520;m+=.25){const c=T(m).surfaceC;ok(isFinite(c)&&c>9&&c<37,`warmth ${m} million years ago: ${c}`);ok(b===null||Math.abs(c-b)<1.7,`a step ${m} million years ago`);b=c;}}
if(!process.exitCode)console.log('ok');
