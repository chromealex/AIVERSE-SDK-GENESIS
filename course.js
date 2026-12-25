// The way of the camera from any world to any other, apart from whatever draws it: no DOM, no WebGL, the same numbers in any renderer.
//
//   const C = GenesisCourse, place = C.places({data, worlds, where, sky});     // orbits.json; every world; GenesisGalaxy.where; GenesisSolar.sky
//   let trip = C.begin(place(to), {from: place(from), F, D, q}, {radius, place});   // from the camera as it is now; `peek: true`: up to the Galaxy and back
//   each frame:  C.step(trip, dt);  const c = C.camera(trip);                  // c.C the eye, c.X c.Y c.Z right, up and back, c.F the point it looks at, D away
//   C.land(trip, {q, D});                                                      // the new world is ready, this is its camera: only now the flight comes down
//   C.ended(trip)                                                              // the camera stands exactly there
//   trip = C.begin(place(other), C.now(trip), {radius, place});                       // another choice on the way: from where it is, at the speed it has
//
// Kilometres from the Sun, north of the Sun up; the numbers reach 1e18, so keep doubles and give the renderer differences from the eye.
// Bodies are GROW times larger than life, a planet together with the orbits of its moons, stars STAR times. The field of
// view is TH, the tangent of its half height. The path is van Wijk's: out until both worlds are in sight, across, and
// down at an even pace for the eye; to another star it goes straight up out of the Galaxy and straight down into it.
(()=>{
'use strict';
const TAU=Math.PI*2,RAD=Math.PI/180,AU=149597870.7,SUN=695700,GROW=150,STAR=12,LY=9.4607e12,TH=Math.tan(.31),KM=3.0857e16,TOP=4.2e18,RHO=2.05,HUB=8.15;
const clamp=(x,a,b)=>Math.max(a,Math.min(b,x)),mix=(a,b,t)=>a+(b-a)*t,smooth=(a,b,x)=>{const t=clamp((x-a)/(b-a),0,1);return t*t*(3-2*t);};
const dot=(a,b)=>a[0]*b[0]+a[1]*b[1]+a[2]*b[2],mul=(a,s)=>[a[0]*s,a[1]*s,a[2]*s],add=(a,b,s=1)=>[a[0]+b[0]*s,a[1]+b[1]*s,a[2]+b[2]*s],len=a=>Math.hypot(...a),unit=a=>mul(a,1/(len(a)||1));
const cross=(a,b)=>[a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]],NORTH=[0,1,0];
const BELT={'main-belt':9.8e8,'kuiper-belt':1.75e10};

// ---- camera poses as quaternions ------------------------------------------------
function quat(X,Y,Z){const t=X[0]+Y[1]+Z[2];let q;
  if(t>0){const s=2*Math.sqrt(t+1);q=[(Y[2]-Z[1])/s,(Z[0]-X[2])/s,(X[1]-Y[0])/s,s/4];}
  else if(X[0]>Y[1]&&X[0]>Z[2]){const s=2*Math.sqrt(1+X[0]-Y[1]-Z[2]);q=[s/4,(Y[0]+X[1])/s,(Z[0]+X[2])/s,(Y[2]-Z[1])/s];}
  else if(Y[1]>Z[2]){const s=2*Math.sqrt(1+Y[1]-X[0]-Z[2]);q=[(Y[0]+X[1])/s,s/4,(Z[1]+Y[2])/s,(Z[0]-X[2])/s];}
  else{const s=2*Math.sqrt(1+Z[2]-X[0]-Y[1]);q=[(Z[0]+X[2])/s,(Z[1]+Y[2])/s,s/4,(X[1]-Y[0])/s];}
  return q;}
function axes([x,y,z,w]){return [[1-2*(y*y+z*z),2*(x*y+z*w),2*(x*z-y*w)],[2*(x*y-z*w),1-2*(x*x+z*z),2*(y*z+x*w)],[2*(x*z+y*w),2*(y*z-x*w),1-2*(x*x+y*y)]];}
function slerp(a,b,t){let d=a[0]*b[0]+a[1]*b[1]+a[2]*b[2]+a[3]*b[3];if(d<0){b=b.map(v=>-v);d=-d;}
  let p=1-t,q=t;if(d<.9995){const o=Math.acos(d),s=Math.sin(o);p=Math.sin(p*o)/s;q=Math.sin(q*o)/s;}const r=a.map((v,i)=>v*p+b[i]*q),l=Math.hypot(...r);return r.map(v=>v/l);}
const looking=(z,up=NORTH)=>{const Z=unit(z),X=unit(cross(up,Z));return quat(X,cross(Z,X),Z);};
// The camera that sees its star at `s` (camera axes) when the star is in the direction S, with north as high as it can be.
function lit(s,S){
  const a=unit(s),b=unit(S),k=cross(a,b),c=dot(a,b);let turn;
  if(c<-.9999){const p=unit(cross(a,Math.abs(a[0])<.9?[1,0,0]:NORTH));turn=v=>add(mul(p,2*dot(p,v)),v,-1);}else turn=v=>add(add(mul(v,c),cross(k,v)),k,dot(k,v)/(1+c));
  const Y=turn(NORTH),along=mul(b,dot(b,Y)),flat=add(Y,along,-1),side=cross(b,Y),f=Math.atan2(side[1],flat[1]);
  const spin=v=>add(add(mul(v,Math.cos(f)),cross(b,v),Math.sin(f)),b,dot(b,v)*(1-Math.cos(f)));return quat(spin(turn([1,0,0])),spin(Y),spin(turn([0,0,1])));
}
// Smooth and efficient zooming and panning (van Wijk, Nuij 2003): how far along and from what distance at each step.
// `at` gives [done, distance, rest]; each half is counted from its own end, or a planet reached from above the Galaxy would shake.
function path(w0,w1,u){
  if(u<1e-6*Math.max(w0,w1)){const k=Math.sign(w1-w0)||1;return {S:Math.abs(Math.log(w1/w0))/RHO,at:s=>[0,w0*Math.exp(k*RHO*s),u]};}
  const r2=RHO*RHO,lean=(w,o)=>Math.asinh(-(o*o-w*w+r2*r2*u*u)/(2*w*r2*u)),r0=lean(w0,w1),r1=lean(w1,w0),S=-(r0+r1)/RHO;
  const way=(w,r,s)=>w/r2*Math.sinh(RHO*s)/Math.cosh(RHO*s+r),far=(w,r,s)=>w*Math.cosh(r)/Math.cosh(RHO*s+r);      // the way as one fraction: no difference of two large numbers
  return {S,at:s=>{if(s<S/2){const d=way(w0,r0,s);return [d,far(w0,r0,s),u-d];}const e=way(w1,r1,S-s);return [u-e,far(w1,r1,S-s),e];}};
}

// By way of the whole Galaxy: straight away from one star, a slow turn at the top, straight down to the other.
function abroad(w0,w1,u){
  const top=Math.max(TOP,w0*3,w1*3),a=Math.log(top/w0),b=Math.log(top/w1),S=(a+b)/RHO,e0=Math.log1p(Math.exp(-2*a)),e1=Math.log1p(Math.exp(-2*b));
  return {S,top:a/RHO,at:s=>{const x=RHO*s,up=x,down=a+b-x+(Math.log(w1/w0)),k=clamp(s/S,0,1),m=Math.min(up,down),y=m-Math.log1p(Math.exp(-Math.abs(up-down)))+e0*(1-k)+e1*k;return [u*smooth(-1.6,1.6,x-a),w0*Math.exp(y)];}};
}


// ---- where everything is ------------------------------------------------------------
// The galactic pole and the way to the centre of the Galaxy, HUB kiloparsecs from the Sun
function orbit(r,t){const e=r[3];if(e>1){const M=(r[4]+r[5]*t)*RAD;let H=Math.asinh(M/e);for(let i=0;i<40;i++)H-=(e*Math.sinh(H)-H-M)/(e*Math.cosh(H)-1);return [H,point(r,H)];}      // a guest from another star: open, never round
  const M=((r[4]*RAD+r[5]*RAD*t+Math.PI)%TAU+TAU)%TAU-Math.PI;let E=e<.8?M+e*Math.sin(M):Math.sign(M)*3;for(let i=0;i<12;i++)E-=(E-e*Math.sin(E)-M)/(1-e*Math.cos(E));return [E,point(r,E)];}
const point=(r,E)=>r[3]>1?add(mul(r.slice(6,9),r[2]*(r[3]-Math.cosh(E))),r.slice(9,12),r[2]*Math.sqrt(r[3]*r[3]-1)*Math.sinh(E)):add(mul(r.slice(6,9),r[2]*(Math.cos(E)-r[3])),r.slice(9,12),r[2]*Math.sqrt(1-r[3]*r[3])*Math.sin(E));
function sunward(ra,dec){const a=286.13*RAD,d=63.87*RAD,N=[-Math.sin(a),Math.cos(a),0],Z=[Math.cos(d)*Math.cos(a),Math.cos(d)*Math.sin(a),Math.sin(d)],v=[Math.cos(dec*RAD)*Math.cos(ra*RAD),Math.cos(dec*RAD)*Math.sin(ra*RAD),Math.sin(dec*RAD)];return [dot(v,N),dot(v,Z),-dot(v,cross(Z,N))];}
const POLE=unit(sunward(192.8595,27.1284)),CENTRE=sunward(266.405,-28.9362);
function places({data,worlds,where,sky}){
  const world=id=>worlds().find(w=>w.id===id);
  const days=()=>place.now===null?Date.now()/864e5+2440587.5-data.jd:place.now;      // `now`: the day of a live view whose time runs faster
  const round=w=>w.id==='webb'?'earth':w.parent;
  // {key, p, R, star, light, body}: the point, the radius as drawn, the star that lights it, the world whose face it shows
  function place(w){
    if(!w)return null;if(w.kind==='craft'){                 // beside its planet, on the lit side; how far and how large is for the eye
      const h=place(world(round(w)));if(!h)return null;const sun=unit(h.p[0]||h.p[1]||h.p[2]?mul(h.p,-1):[1,0,0]),side=unit(cross(NORTH,sun)),k=[...w.id].reduce((q,c)=>(q*31+c.charCodeAt(0))%997,3)/997;
      return {...h,key:w.id,host:h.key,body:w,craft:true,ring:null,R:h.R*.02,p:add(h.p,unit(add(add(mul(sun,.75),side,k<.5?.8:-.8),NORTH,.25+.5*k)),h.R*(w.id==='webb'?6:1.7+k*.5))};}
    if(w.set==='far'){const id=w.like||w.id,h=[...id].reduce((s,c)=>(s*31+c.charCodeAt(0))%9973,7),at0=where(w),star=mul(at0.made?sunward(h%360,h%80-40):sunward(at0.ra,at0.dec),(at0.made?6000:at0.ly)*LY),a=h*.7,d=(w.au||1)*AU;
      const at=k=>[Math.cos(a-k)*d,d*.05*Math.cos(k),Math.sin(a-k)*d];return {key:id,ring:k=>add(star,at(k)),p:add(star,at(0)),R:GROW*w.radiusKm,star,light:{K:w.starK,R:STAR*SUN*Math.sqrt(w.starL||1)*(5772/w.starK)**2},body:w};}
    const light={K:5772,R:STAR*SUN},star=[0,0,0];
    if(w.kind==='star'||BELT[w.id])return {key:w.id,p:star,R:w.kind==='star'?STAR*SUN:SUN,star:null,light,body:w,belt:BELT[w.id]};
    if(w.kind==='moon'){const h=place(world(w.parent)),r=h&&(data.hosts[w.parent]||[]).find(q=>q[0]===w.id),m=sky();if(!r||!m)return null;
      const jd=data.jd+days(),v=m.inBody(m.pole('sun',jd),m.fromBody(m.pole(w.parent,jd),orbit(r,days())[1])),host=world(w.parent);return {key:w.id,p:add(h.p,v,h.R),R:h.R*Math.max(w.radiusKm/host.radiusKm,.03),star,light,body:w,host:w.parent};}
    const r=data.hosts.sun.find(q=>q[0]===w.id);return r?{key:w.id,p:mul(orbit(r,days())[1],SUN),R:GROW*Math.max(w.radiusKm||0,1200),star,light,body:w}:null;
  }
  return Object.assign(place,{now:null,days,of:id=>place(world(id))});
}

// ---- the way --------------------------------------------------------------------------
// The camera a world is met with before its own view has loaded: lit from the side, the disc `radius` of the height large
const guess=(at,radius)=>({q:at.belt||!at.star?looking([.5,.5,.8]):lit(unit([-.62,.2,.75]),add(at.star,at.p,-1)),D:at.belt||at.R/Math.sin(Math.atan(2*radius*TH*(at.key==='saturn'?.5:1)))});
const slerpZ=(a,b)=>axes(slerp(a,b,.5))[2];
function begin(to,now,{radius=.4,peek=false,place=null}={}){                      // from where the camera is to the next world; `radius`: its disc on arrival, a share of the picture's height
  const e=guess(to,radius),line=add(to.p,now.F,-1),u=len(line),high=now.D>.01*TOP,tall=!high&&(peek||[to,now.from].some(a=>a.body.set==='far')),way=tall?abroad(now.D,e.D,u):path(now.D,e.D,u),dir=u?mul(line,1/u):[0,0,1],flat=unit([dir[0],0,dir[2]]),half=add(mul(now.F,.5),to.p,.5),out=len(half)<6e10?unit([half[0],0,half[2]]):cross(NORTH,flat),back=add(mul(flat,-.35),out);   // behind the flight and outside of it: the Sun stays in sight
  const host=(to.host||to.key)===(now.from.host||now.from.key)&&!tall&&place&&place.of(to.host||to.key),off=host&&unit(add(half,host.p,-1));   // among the moons the planet stays behind them, in sight
  return {to,F:now.F,q:now.q,D0:now.D,tall,high,peek,mid:high?now.q:tall?looking(add(POLE,CENTRE,-.62),CENTRE):looking(off&&u?add(off,NORTH,.3):u?add(unit(back),NORTH,.36):slerpZ(now.q,e.q)),e,real:null,blend:0,dir,u,way,s:0,v:now.v||0,time:tall?6.6:clamp(2+way.S*RHO*.13,2.2,5.2),from:now.from};
}
function camera(t){
  const k=t.way.S?clamp(t.s/t.way.S,0,1):1,e=t.real?{q:slerp(t.e.q,t.real.q,smooth(0,1,t.blend)),D:t.e.D*Math.pow(t.real.D/t.e.D,smooth(0,1,t.blend))}:t.e;
  const [u,w,rest]=t.way.at(t.s),g=smooth(.06,.94,k),m=t.mid,a=slerp(t.q,m,g),b=slerp(m,e.q,g),q=t.tall?slerp(slerp(t.q,m,smooth(0,.4,k)),e.q,smooth(.6,1,k)):slerp(slerp(a,m,g),slerp(m,b,g),g),D=w*Math.pow(e.D/t.e.D,smooth(.3,1,k)),own=k>=1||u===t.u?t.to.p:u?add(t.to.p,t.dir,rest===undefined?u-t.u:-rest):t.F,out=t.tall?smooth(-4.5,-.7,Math.log(D/TOP)):0,F=out?add(mul(own,1-out),CENTRE,out*HUB*KM*.92):own,[X,Y,Z]=axes(q);
  return {F,D,q,X,Y,Z,C:add(F,Z,D),k,own,over:t.u?u/t.u:0};
}
function step(t,dt){
  const S=t.way.S;if(t.real)t.blend=Math.min(1,t.blend+dt/.7);
  // Until the new world has loaded, the camera slows down while its disc is still small.
  const slow=t.tall?1-.86*Math.exp(-(((t.s-t.way.top)*RHO/1.7)**2)):1,stopAt=t.real?S:t.tall?t.way.top+.3:Math.max(S*.5,S-1.5/RHO),fast=S/t.time*1.2*slow,left=Math.max(0,stopAt-t.s),want=Math.max(Math.min(fast,Math.sqrt(2*left*fast/(t.time*.30)),left*7),t.real?.02:0);
  t.v+=(want-t.v)*Math.min(1,dt*(want>t.v?4.5:14));t.s=Math.min(stopAt>t.s?stopAt:t.s,t.s+t.v*dt);if(t.real&&t.blend>=1&&S-t.s<.006)t.s=S;
}
const land=(t,real)=>{t.real=real;},ended=t=>!!t.real&&t.blend>=1&&t.s>=t.way.S;
const now=t=>{const c=camera(t);return {F:c.F,D:c.D,q:c.q,v:t.v,from:t.to};};
const rim=(R,D)=>Math.tan(Math.asin(Math.min(.98,R/D)))/TH;                                         // the radius of a ball on the screen, in half heights

const all={TAU,RAD,AU,SUN,GROW,STAR,LY,TH,KM,TOP,RHO,HUB,POLE,CENTRE,NORTH,clamp,mix,smooth,dot,mul,add,len,unit,cross,quat,axes,slerp,looking,lit,path,abroad,orbit,point,sunward,places,guess,begin,camera,step,land,ended,now,rim,BELT};
if(typeof module==='object'&&module.exports)module.exports=all;else window.GenesisCourse=all;
})();
