#!/usr/bin/env python3
"""The camera's way between worlds (examples/site/course.js): from any body of the Solar System to any other, and to other stars.
It starts and ends exactly where it must, never jumps, and goes far enough out for both worlds to be in the picture."""
import shutil, subprocess, sys
from pathlib import Path

EX = Path(__file__).resolve().parents[1] / "examples"
if not shutil.which("node"):
    print("no node: skipped")
    sys.exit(77)
SUMS = r"""
const fs=require('fs'),C=require(process.argv[1]),data=JSON.parse(fs.readFileSync(process.argv[2],'utf8')),bad=[];
// Any fixed axes of the planets do for this test: the page takes them from solar.js.
const sky={pole:()=>0,inBody:(p,v)=>v,fromBody:(p,v)=>v};
const worlds=[{id:'sun',kind:'star',set:'solar',radiusKm:695700}];
for(const [host,rows] of Object.entries(data.hosts))for(const r of rows)if(host==='sun'||data.hosts.sun.some(q=>q[0]===host))worlds.push({id:r[0],set:'solar',kind:host==='sun'?'planet':'moon',parent:host==='sun'?null:host,radiusKm:r[12]||1000});
worlds.push({id:'iss',set:'solar',kind:'craft',parent:'earth'},{id:'webb',set:'solar',kind:'craft',parent:'sun'});
for(const [id,ra,dec,ly] of [['near',217,-62,4.25],['distant',296,44,1799]])worlds.push({id,set:'far',radiusKm:7000,starK:3500,starL:.01,au:.05,ra,dec,ly});
const radius=.37,place=C.places({data,worlds:()=>worlds,where:w=>w,sky:()=>sky}),some=worlds.filter((w,i)=>i%Math.ceil(worlds.length/60)===0||['sun','earth','moon','iss','webb','near','distant'].includes(w.id));
let flights=0,turn=0,zoom=0,long=0;
const sees=(c,at)=>{const v=C.add(at.p,c.C,-1),z=-C.dot(v,c.Z);return z>0&&Math.max(Math.abs(C.dot(v,c.X)),Math.abs(C.dot(v,c.Y)))/z/C.TH<1.05;};
for(const A of some)for(const B of some){
  const a=place(A),b=place(B);if(!a||!b||a.key===b.key)continue;const name=A.id+' to '+B.id,g=C.guess(a,radius),t=C.begin(b,{from:a,F:a.p,D:g.D,q:g.q},{radius,place}),end={q:C.guess(b,radius).q,D:t.e.D*1.1};
  let c=C.camera(t),was=c,both=false,time=0;const first=C.len(C.add(c.F,a.p,-1))/g.D;if(first>1e-6||Math.abs(c.D/g.D-1)>1e-6)bad.push(name+': starts elsewhere');
  while(!C.ended(t)&&time<30){C.step(t,1/60);time+=1/60;if(time>1)C.land(t,end);c=C.camera(t);
    if(![...c.F,c.D,...c.q].every(Number.isFinite)){bad.push(name+': not a number');break;}
    turn=Math.max(turn,2*Math.acos(Math.min(1,Math.abs(c.q.reduce((s,v,i)=>s+v*was.q[i],0))))/C.RAD);if(!t.tall)zoom=Math.max(zoom,Math.abs(Math.log(c.D/was.D)));if(sees(c,a)&&sees(c,b))both=true;was=c;}
  flights++;long=Math.max(long,time);if(!C.ended(t))bad.push(name+': never comes');if(!both)bad.push(name+': the two are never in one picture');
  if(C.len(C.add(c.F,b.p,-1))/end.D>1e-6||Math.abs(c.D/end.D-1)>1e-6||Math.abs(Math.abs(c.q.reduce((s,v,i)=>s+v*end.q[i],0))-1)>1e-9)bad.push(name+': comes elsewhere');
}
// Another choice on the way goes on from the same camera.
{const [a,b,d]=['earth','saturn','venus'].map(place.of),g=C.guess(a,radius),t=C.begin(b,{from:a,F:a.p,D:g.D,q:g.q},{radius,place});for(let i=0;i<70;i++)C.step(t,1/60);const p=C.camera(t),n=C.camera(C.begin(d,C.now(t),{radius,place}));if(C.len(C.add(p.C,n.C,-1))/p.D>1e-6)bad.push('a new course jumps');}
// Seen from afar (the whole Solar System around the Sun) or on the way above the Galaxy, a new choice starts right there: straight on, never back by the Sun.
for(const B of some){const b=place(B);if(!b||b.key==='sun')continue;
  for(const [name,F,D] of [['from outside the system',[0,0,0],3e4*C.SUN],['from above the Galaxy',C.mul(C.CENTRE,C.HUB*C.KM*.92),C.TOP]]){
    const s=place.of('sun'),q=C.looking([.3,.4,.8]),t=C.begin(b,{from:s,F,D,q},{radius,place}),end={q:C.guess(b,radius).q,D:t.e.D*1.1};let c=C.camera(t),was=c,time=0,off=0;
    if(C.len(C.add(c.C,C.add(F,C.axes(q)[2],D),-1))/D>1e-6)bad.push(B.id+' '+name+': starts elsewhere');
    while(!C.ended(t)&&time<30){C.step(t,1/60);time+=1/60;if(time>1)C.land(t,end);c=C.camera(t);turn=Math.max(turn,2*Math.acos(Math.min(1,Math.abs(c.q.reduce((s,v,i)=>s+v*was.q[i],0))))/C.RAD);
      if(!t.tall&&c.D>was.D*1.5)bad.push(B.id+' '+name+': jumps away');const at=x=>{const v=C.add(b.p,x.C,-1),z=-C.dot(v,x.Z);return [C.dot(v,x.X)/z,C.dot(v,x.Y)/z];},[x,y]=at(c),[X,Y]=at(was);if(c.k>.5&&c.k<1)off=Math.max(off,Math.hypot(x-X,y-Y));was=c;}
    if(!C.ended(t))bad.push(B.id+' '+name+': never comes');if(off>.2)bad.push(B.id+' '+name+': shakes by '+off.toFixed(2));if(C.len(C.add(c.F,b.p,-1))/end.D>1e-6)bad.push(B.id+' '+name+': comes elsewhere');}}
if(flights<2000)bad.push('only '+flights+' flights');if(turn>5)bad.push('turns by '+turn.toFixed(1)+' degrees in a frame');if(zoom>.35)bad.push('zooms by '+zoom.toFixed(2)+' in a frame');
console.log(bad.length?bad.slice(0,20).join('\n'):`course.js: ${flights} flights, at most ${turn.toFixed(1)} degrees a frame, ${long.toFixed(1)} s`);process.exit(bad.length?1:0);
"""
r = subprocess.run(["node", "-e", SUMS, str(EX / "site/course.js"), str(EX / "solar/orbits.json")], capture_output=True, text=True)
print((r.stdout + r.stderr[-800:]).strip())
sys.exit(r.returncode)
