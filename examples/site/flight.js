// From world to world by a flight of the camera, instead of one picture replacing another.
//
//   const flight = GenesisFlight(sky, {worlds: () => [...], solar: 'solar/', anchor});
//   await flight.leave(view, from, to);   // take the picture over from a live view and set off; false when there is no way to fly
//   await flight.arrive(view, to);        // the live view of the new world is ready behind: finish on exactly its picture
//   flight.stop();
//
// The Sun, the planets and their moons stand where they are today (solar/orbits.json, mean elements), the belts are the
// real asteroids of main.bin and kuiper.bin. Sizes are enlarged GROW times, a planet together with the orbits of its
// moons, otherwise there would be nothing to see on the way. To another star the camera goes by way of the whole Galaxy
// (galaxy.js): stars and distances are true, a hypothetical planet gets a place made up for it. Both ends of the way are pictures of the live views themselves, turned so that their light comes
// from where the star is. The path is van Wijk's: away, across and down again at an even pace for the eye.
(()=>{
'use strict';
const TAU=Math.PI*2,RAD=Math.PI/180,AU=149597870.7,SUN=695700,GROW=150,STAR=12,LY=9.4607e12,TH=Math.tan(.31),KM=3.0857e16,TOP=4.2e18,RHO=2.05,UNIT=1e6;
const clamp=(x,a,b)=>Math.max(a,Math.min(b,x)),mix=(a,b,t)=>a+(b-a)*t,smooth=(a,b,x)=>{const t=clamp((x-a)/(b-a),0,1);return t*t*(3-2*t);};
const dot=(a,b)=>a[0]*b[0]+a[1]*b[1]+a[2]*b[2],mul=(a,s)=>[a[0]*s,a[1]*s,a[2]*s],add=(a,b,s=1)=>[a[0]+b[0]*s,a[1]+b[1]*s,a[2]+b[2]*s],len=a=>Math.hypot(...a),unit=a=>mul(a,1/(len(a)||1));
const cross=(a,b)=>[a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]],NORTH=[0,1,0];
// Pictures of the wheel: the radius of the body in halves of the picture and the side its light comes from.
const FACE={sun:[.45,0],saturn:[.355,-1],jupiter:[.92,1],uranus:[.69,1],neptune:[.69,-1]};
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
function path(w0,w1,u){
  if(u<1e-6*Math.max(w0,w1)){const k=Math.sign(w1-w0)||1;return {S:Math.abs(Math.log(w1/w0))/RHO,at:s=>[0,w0*Math.exp(k*RHO*s)]};}
  const r2=RHO*RHO,r=(w,sign)=>Math.asinh(-(w1*w1-w0*w0+sign*r2*r2*u*u)/(2*w*r2*u)),r0=r(w0,1),r1=r(w1,-1),c=Math.cosh(r0);
  return {S:(r1-r0)/RHO,at:s=>[w0/r2*(c*Math.tanh(RHO*s+r0)-Math.sinh(r0)),w0*c/Math.cosh(RHO*s+r0)]};
}

// By way of the whole Galaxy: straight away from one star, a slow turn at the top, straight down to the other.
function abroad(w0,w1,u){
  const top=Math.max(TOP,w0*3,w1*3),a=Math.log(top/w0),b=Math.log(top/w1),S=(a+b)/RHO,e0=Math.log1p(Math.exp(-2*a)),e1=Math.log1p(Math.exp(-2*b));
  return {S,top:a/RHO,at:s=>{const x=RHO*s,up=x,down=a+b-x+(Math.log(w1/w0)),k=clamp(s/S,0,1),m=Math.min(up,down),y=m-Math.log1p(Math.exp(-Math.abs(up-down)))+e0*(1-k)+e1*k;return [u*smooth(-1.6,1.6,x-a),w0*Math.exp(y)];}};
}

// ---- drawing ----------------------------------------------------------------------
const DOTS=`#version 300 es
layout(location=0)in vec3 p;layout(location=1)in vec4 c;uniform vec3 uCam,uX,uY,uZ;uniform vec4 uLens;uniform float uSize,uFade,uSky,uScale;out vec4 vC;
void main(){vec3 r=p*uScale-uCam*(1.-uSky);float w=-dot(r,uZ);gl_Position=vec4(dot(r,uX)/uLens.x+uLens.z*w,dot(r,uY)/uLens.y+uLens.w*w,0.,w);float big=uSky>.5?c.a*c.a:.4+.3*c.a;gl_PointSize=uSize*(1.+1.4*big);vC=vec4(c.rgb,(uSky>.5?.2+.8*c.a:c.a)*uFade*(uScale<1.?smoothstep(.05,.3,length(p)*uScale):1.));}`;
const DOTF=`#version 300 es
precision highp float;in vec4 vC;out vec4 O;void main(){float a=vC.a*smoothstep(1.,.2,length(gl_PointCoord*2.-1.));O=vec4(vC.rgb*a,a);}`;
const LINEF=`#version 300 es
precision highp float;in vec4 vC;out vec4 O;void main(){O=vec4(vC.rgb*vC.a,vC.a);}`;
const DISCV=`#version 300 es
layout(location=0)in vec3 p;layout(location=1)in vec4 c;uniform vec3 uX,uY,uZ;uniform vec4 uLens;out vec2 q;void main(){float w=-dot(p,uZ);gl_Position=vec4(dot(p,uX)/uLens.x+uLens.z*w,dot(p,uY)/uLens.y+uLens.w*w,0.,w);q=c.xy;}`;
const DISCF=`#version 300 es
precision highp float;in vec2 q;out vec4 O;uniform sampler2D uMap;uniform float uAlpha;
// Close up the picture runs out of pixels: it is smoothed (cubic, four samples), and stars of the screen's own sharpness stand in for what it can't show.
vec3 soft(vec2 u){vec2 n=vec2(textureSize(uMap,0)),p=u*n-.5,f=fract(p);p-=f;vec2 a=f*f*f/6.,b=(1.-f)*(1.-f)*(1.-f)/6.,c=(4.-6.*f*f+3.*f*f*f)/6.,d=1.-a-b-c,g=b+c,h=d+a;vec4 s=vec4(p-.5+c/g,p+1.5+a/h)/n.xyxy;
  return mix(mix(textureLod(uMap,s.zw,0.).rgb,textureLod(uMap,s.xw,0.).rgb,g.x),mix(textureLod(uMap,s.zy,0.).rgb,textureLod(uMap,s.xy,0.).rgb,g.x),g.y);}
uvec3 hash(uvec3 v){v=v*1664525u+1013904223u;v.x+=v.y*v.z;v.y+=v.z*v.x;v.z+=v.x*v.y;v^=v>>16u;v.x+=v.y*v.z;v.y+=v.z*v.x;v.z+=v.x*v.y;return v;}
float stars(float k,float px){float n=exp2(k);vec2 g=q*n,c=floor(g);vec3 r=vec3(hash(uvec3(uvec2(c),uint(k)))>>8u)/16777216.;float d=length(g-c-.15-.7*r.xy)/(n*px);float b=max(r.z-.72,0.)/.28;return smoothstep(1.5,.3,d)*b*b*1.6;}
void main(){vec2 w=fwidth(q);float px=max(w.x,w.y),big=1./(px*float(textureSize(uMap,0).x)),near=smoothstep(1.2,4.,big);vec3 c=near>0.?mix(texture(uMap,q).rgb,soft(q),near):texture(uMap,q).rgb;
  if(near>0.){float k=-log2(px*9.),i=floor(k),f=k-i,l=max(c.r,max(c.g,c.b));float s=stars(i-1.,px)*(1.-f)+stars(i,px)+stars(i+1.,px)*f;c=c*mix(1.,.36,near)+near*s*(c/max(l,.05)*.5+.5)*sqrt(l)*.9;}
  O=vec4(c*uAlpha,0.);}`;
const QUAD=`#version 300 es
uniform vec4 uAt;uniform vec2 uTurn;out vec2 q;void main(){q=vec2(gl_VertexID&1,gl_VertexID>>1)*2.-1.;vec2 v=vec2(q.x*uTurn.x+q.y*uTurn.y,-q.x*uTurn.y+q.y*uTurn.x);gl_Position=vec4(uAt.xy+v*uAt.zw,0.,1.);}`;
const FACEF=`#version 300 es
precision highp float;in vec2 q;out vec4 O;uniform sampler2D uMap;uniform float uAlpha,uFlip,uShot,uInner;
void main(){vec4 c=texture(uMap,vec2(q.x*uFlip,-q.y)*.5+.5);
  if(uShot>0.){float r=length(q)*uShot,l=max(c.r,max(c.g,c.b)),a=max(smoothstep(.02,.16,l)*smoothstep(1.,.86,length(q)),1.-smoothstep(uInner-.012,uInner+.006,r));if(uInner<0.)a=l*smoothstep(1.,.6,length(q));c=vec4(uInner<0.?c.rgb*smoothstep(1.,.6,length(q)):c.rgb*a,a);}
  O=c*uAlpha;}`;
const GLOW=`#version 300 es
precision highp float;in vec2 q;out vec4 O;uniform vec3 uTint;uniform float uDisc,uAlpha;
void main(){float r=length(q),d=1.-smoothstep(uDisc*.94,uDisc*1.02,r),h=max(r-uDisc*.8,0.)/(1.-uDisc*.8),g=(.75*exp(-h*13.)+.22*exp(-h*4.))*smoothstep(1.,.45,r);vec3 c=mix(uTint*g,mix(uTint,vec3(1),.5),d);O=vec4(c,max(d,g*.6))*uAlpha;}`;

window.GenesisFlight=(box,o)=>{
  const canvas=document.createElement('canvas'),words=document.createElement('div'),note=document.createElement('p');words.append(note);canvas.className='flight';words.className='flight-words';canvas.hidden=words.hidden=true;box.append(canvas,words);
  const V=window.GENESIS_V||'',T=window.T,G=window.GenesisGalaxy,textures={},shots=new Map(),tags=new Map(),belts=[];let galaxy=null,pole,centre,gl=null,progs={},buf,vao,sky,near,data=null,started=null,trip=null,raf=0,last=0,frame=null;
  const world=id=>o.worlds().find(w=>w.id===id);

  // ---- where everything is, kilometres, north of the Sun up ----
  const days=()=>Date.now()/864e5+2440587.5-data.jd;
  function orbit(r,t){const e=r[3],M=((r[4]*RAD+r[5]*RAD*t+Math.PI)%TAU+TAU)%TAU-Math.PI;let E=e<.8?M+e*Math.sin(M):Math.sign(M)*3;for(let i=0;i<12;i++)E-=(E-e*Math.sin(E)-M)/(1-e*Math.cos(E));return [E,point(r,E)];}
  const point=(r,E)=>add(mul(r.slice(6,9),r[2]*(Math.cos(E)-r[3])),r.slice(9,12),r[2]*Math.sqrt(1-r[3]*r[3])*Math.sin(E));
  function sunward(ra,dec){const a=286.13*RAD,d=63.87*RAD,N=[-Math.sin(a),Math.cos(a),0],Z=[Math.cos(d)*Math.cos(a),Math.cos(d)*Math.sin(a),Math.sin(d)],v=[Math.cos(dec*RAD)*Math.cos(ra*RAD),Math.cos(dec*RAD)*Math.sin(ra*RAD),Math.sin(dec*RAD)];return [dot(v,N),dot(v,Z),-dot(v,cross(Z,N))];}
  const round=w=>w.id==='webb'?'earth':w.parent;
  // {key, p, R, star, light, body}: the point, the radius as drawn, the star that lights it, the world whose face it shows
  function place(w){
    if(!w)return null;if(w.kind==='craft'){                 // beside its planet, on the lit side; how far and how large is for the eye
      const h=place(world(round(w)));if(!h)return null;const sun=unit(h.p[0]||h.p[1]||h.p[2]?mul(h.p,-1):[1,0,0]),side=unit(cross(NORTH,sun)),k=[...w.id].reduce((q,c)=>(q*31+c.charCodeAt(0))%997,3)/997;
      return {...h,key:w.id,host:h.key,body:w,craft:true,ring:null,R:h.R*.02,p:add(h.p,unit(add(add(mul(sun,.75),side,k<.5?.8:-.8),NORTH,.25+.5*k)),h.R*(w.id==='webb'?6:1.7+k*.5))};}
    if(w.set==='far'){const id=w.like||w.id,h=[...id].reduce((s,c)=>(s*31+c.charCodeAt(0))%9973,7),at0=G.where(w),star=mul(at0.made?sunward(h%360,h%80-40):sunward(at0.ra,at0.dec),(at0.made?6000:at0.ly)*LY),a=h*.7,d=(w.au||1)*AU;
      const at=k=>[Math.cos(a-k)*d,d*.05*Math.cos(k),Math.sin(a-k)*d];return {key:id,ring:k=>add(star,at(k)),p:add(star,at(0)),R:GROW*w.radiusKm,star,light:{K:w.starK,R:STAR*SUN*Math.sqrt(w.starL||1)*(5772/w.starK)**2},body:w};}
    const light={K:5772,R:STAR*SUN},star=[0,0,0];
    if(w.kind==='star'||BELT[w.id])return {key:w.id,p:star,R:w.kind==='star'?STAR*SUN:SUN,star:null,light,body:w,belt:BELT[w.id]};
    if(w.kind==='moon'){const h=place(world(w.parent)),r=h&&(data.hosts[w.parent]||[]).find(q=>q[0]===w.id),m=window.GenesisSolar&&window.GenesisSolar.sky;if(!r||!m)return null;
      const jd=data.jd+days(),v=m.inBody(m.pole('sun',jd),m.fromBody(m.pole(w.parent,jd),orbit(r,days())[1])),host=world(w.parent);return {key:w.id,p:add(h.p,v,h.R),R:h.R*Math.max(w.radiusKm/host.radiusKm,.03),star,light,body:w,host:w.parent};}
    const r=data.hosts.sun.find(q=>q[0]===w.id);return r?{key:w.id,p:mul(orbit(r,days())[1],SUN),R:GROW*Math.max(w.radiusKm||0,1200),star,light,body:w}:null;
  }

  // ---- WebGL ----
  function program(vs,fs){const p=gl.createProgram();for(const [t,s] of [[gl.VERTEX_SHADER,vs],[gl.FRAGMENT_SHADER,fs]]){const x=gl.createShader(t);gl.shaderSource(x,s);gl.compileShader(x);if(!gl.getShaderParameter(x,gl.COMPILE_STATUS))throw new Error(gl.getShaderInfoLog(x));gl.attachShader(p,x);}
    gl.linkProgram(p);const u={};for(let i=0;i<gl.getProgramParameter(p,gl.ACTIVE_UNIFORMS);i++){const n=gl.getActiveUniform(p,i).name;u[n]=gl.getUniformLocation(p,n);}return {p,u};}
  function points(list){const v=gl.createVertexArray();gl.bindVertexArray(v);gl.bindBuffer(gl.ARRAY_BUFFER,gl.createBuffer());gl.bufferData(gl.ARRAY_BUFFER,list,gl.STATIC_DRAW);layout();return {v,n:list.length/7};}
  function layout(){gl.enableVertexAttribArray(0);gl.vertexAttribPointer(0,3,gl.FLOAT,false,28,0);gl.enableVertexAttribArray(1);gl.vertexAttribPointer(1,4,gl.FLOAT,false,28,12);}
  function texture(src){const t=gl.createTexture();gl.bindTexture(gl.TEXTURE_2D,t);gl.pixelStorei(gl.UNPACK_PREMULTIPLY_ALPHA_WEBGL,true);gl.texImage2D(gl.TEXTURE_2D,0,gl.RGBA8,gl.RGBA,gl.UNSIGNED_BYTE,src);gl.generateMipmap(gl.TEXTURE_2D);gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MIN_FILTER,gl.LINEAR_MIPMAP_LINEAR);for(const k of [gl.TEXTURE_WRAP_S,gl.TEXTURE_WRAP_T])gl.texParameteri(gl.TEXTURE_2D,k,gl.CLAMP_TO_EDGE);return t;}
  function face(w){const u=w.thumb;if(textures[u]===undefined){textures[u]=null;const im=new Image();im.onload=()=>{textures[u]=texture(im);};im.src=u;}return textures[u];}
  function start(){return started=started||(async()=>{
    data=await(await fetch(o.solar+'orbits.json'+V)).json();
    gl=canvas.getContext('webgl2',{alpha:false,antialias:true,powerPreference:'high-performance'});if(!gl)throw new Error('WebGL 2');
    canvas.addEventListener('webglcontextlost',()=>{stop();started=Promise.reject(new Error('context lost'));started.catch(()=>{});});
    progs={dots:program(DOTS,DOTF),lines:program(DOTS,LINEF),face:program(QUAD,FACEF),glow:program(QUAD,GLOW),disc:program(DISCV,DISCF)};buf=gl.createBuffer();vao=gl.createVertexArray();gl.bindVertexArray(vao);gl.bindBuffer(gl.ARRAY_BUFFER,buf);layout();
    let s=7;const rnd=()=>(s=s*48271%2147483647)/2147483647,ball=()=>{const z=rnd()*2-1,a=rnd()*TAU,q=Math.sqrt(1-z*z);return [q*Math.cos(a),z,q*Math.sin(a)];},tint=()=>{const k=rnd();return k<.3?[1,.8,.62]:k<.6?[1,.96,.9]:[.74,.84,1];};
    pole=unit(sunward(192.8595,27.1284));centre=sunward(266.405,-28.9362);const a=[],b=[];                                              // stars crowd towards the plane of the Milky Way
    for(let i=0;i<5200;i++){let d=ball();if(i>1500)d=unit(add(d,pole,-dot(d,pole)*(.75+.2*rnd())));a.push(...d,...tint(),i<1500?rnd()**5:rnd()*.10);}
    for(let i=0;i<6000;i++){const R=Math.exp(mix(-.2,10.2,rnd()));let d=ball();d=add(d,pole,-dot(d,pole)*smooth(300,3000,R)*.97);b.push(...mul(d,R),...tint(),.25+.7*rnd());}   // light years, as many at every scale
    const im=new Image();im.onload=()=>{galaxy=texture(im);};im.src=G.picture+V;sky=points(new Float32Array(a));near=points(new Float32Array(b));
    for(const w of o.worlds())if(w.set==='solar'&&(w.kind==='planet'||w.kind==='star'))face(w);
    for(const [f,c] of [['main.bin',[1,.84,.66]],['kuiper.bin',[.7,.8,1]]])fetch(o.solar+f+V).then(r=>r.arrayBuffer()).then(x=>belts.push(belt(x,c))).catch(()=>{});
  })();}
  function belt(b,c){const d=new DataView(b),n=b.byteLength/16,out=new Float32Array(n*7),F=data.ecliptic,mu=.01720209895*(AU/SUN)**1.5,t=days();
    for(let i=0;i<n;i++){const k=i*16,u=j=>d.getUint16(k+4+j*2,true)/65535,a=d.getFloat32(k,true),e=u(0),ci=Math.cos(u(1)*Math.PI),si=Math.sin(u(1)*Math.PI),N=u(2)*TAU,w=u(3)*TAU,M=(u(4)*TAU+mu*a**-1.5*t)%TAU;let E=M+e*Math.sin(M);for(let j=0;j<5;j++)E-=(E-e*Math.sin(E)-M)/(1-e*Math.cos(E));
      const X=a*(Math.cos(E)-e),Y=a*Math.sqrt(1-e*e)*Math.sin(E),A=X*Math.cos(w)-Y*Math.sin(w),B=X*Math.sin(w)+Y*Math.cos(w),g=[A*Math.cos(N)-B*ci*Math.sin(N),A*Math.sin(N)+B*ci*Math.cos(N),B*si],h=1-d.getUint8(k+15)/255;
      for(let j=0;j<3;j++)out[i*7+j]=(F[j]*g[0]+F[j+3]*g[1]+F[j+6]*g[2])*SUN/UNIT;out.set([...c,.2+.5*h],i*7+3);}
    return points(out);}

  // ---- the live views: their camera and their picture ----
  const stage=v=>v.stage||v;
  function pose(v,at){                       // the camera of a live view, carried into this scene
    const s=stage(v);if(!s.eye)s.setup();const e=v.eye instanceof Function?v.eye():{eye:mul(s.eye,1/s.R),axes:s.axes,sun:s.sunDir||s.sun},{x,y,z}=e.axes,D=len(e.eye)*at.R;
    if(!at.star){const m=v.over&&v.over.spin&&v.over.host?v.over.spin():[1,0,0,0,1,0,0,0,1],back=q=>[m[0]*q[0]+m[1]*q[1]+m[2]*q[2],m[3]*q[0]+m[4]*q[1]+m[5]*q[2],m[6]*q[0]+m[7]*q[1]+m[8]*q[2]];return {q:quat(back(x),back(y),back(z)),D};}
    return {q:lit([dot(e.sun,x),dot(e.sun,y),dot(e.sun,z)],add(at.star,at.p,-1)),D};
  }
  const rim=(R,D)=>Math.tan(Math.asin(Math.min(.98,R/D)))/TH;                                       // the radius of a ball on the screen, in half heights
  function shoot(v,at){                      // the picture of the body as the live view draws it now
    const s=stage(v),a=v.anchor,c=s.canvas;s.frame();const p=pose(v,at),h=c.height,r=rim(at.R,p.D)*h/2,kind=at.body.kind,ext=kind==='star'?3:at.key==='saturn'?2.5:1.14,size=2*r*ext;if(!(r>2))return p;
    const n=Math.round(clamp(size,64,2048)),b=document.createElement('canvas');b.width=b.height=n;b.getContext('2d').drawImage(c,a.x*c.width-size/2,a.y*h-size/2,size,size,0,0,n,n);
    const old=shots.get(at.key);if(old)gl.deleteTexture(old.map);const rock=v.rock&&s===v.rock;shots.set(at.key,{map:texture(b),ext,Y:axes(p.q)[1],inner:kind==='star'?-1:rock?.5:(s.flat||1)-.004,k:old?old.k:0});return p;
  }

  // ---- the way ----
  const guess=at=>({q:at.belt||!at.star?looking([.5,.5,.8]):lit(unit([-.62,.2,.75]),add(at.star,at.p,-1)),D:at.belt||at.R/Math.sin(Math.atan(2*o.anchor().radius*TH*(at.key==='saturn'?.5:1)))});
  function set(to,now,peek){                      // from where the camera is to the next world
    const e=guess(to),line=add(to.p,now.F,-1),u=len(line),tall=peek||[to,now.from].some(a=>a.body.set==='far'),way=tall?abroad(now.D,e.D,u):path(now.D,e.D,u),dir=u?mul(line,1/u):[0,0,1],flat=unit([dir[0],0,dir[2]]),half=add(mul(now.F,.5),to.p,.5),out=len(half)<6e10?unit([half[0],0,half[2]]):cross(NORTH,flat),back=add(mul(flat,-.35),out);   // behind the flight and outside of it: the Sun stays in sight
    const host=(to.host||to.key)===(now.from.host||now.from.key)&&!tall&&place(world(to.host||to.key)),off=host&&unit(add(half,host.p,-1));   // among the moons the planet stays behind them, in sight
    trip={to,F:now.F,q:now.q,D0:now.D,tall,peek,mid:tall?looking(add(pole,centre,-.62),centre):looking(off&&u?add(off,NORTH,.3):u?add(unit(back),NORTH,.36):slerpZ(now.q,e.q)),e,real:null,blend:0,dir,u,way,s:0,v:now.v||0,fade:now.fade||0,time:tall?6.6:clamp(2+way.S*RHO*.13,2.2,5.2),bodies:cast(to,now.from),from:now.from,open:!now.from.star,done:[]};
const far=[to,now.from].find(a=>a.body.set==='far'),at=far&&G.where(far.body);
    note.textContent=!tall||!at?T('Планеты там, где они сегодня. Размеры увеличены в {n} раз',{n:GROW}):at.made?T('Планета гипотетическая, её место в Галактике условное'):T('До звезды {d} св. лет. Расстояния настоящие, планеты увеличены',{d:at.ly.toLocaleString(T.locale,{maximumFractionDigits:at.ly<10?1:0})});
  }
  const slerpZ=(a,b)=>axes(slerp(a,b,.5))[2];
  function cast(to,from){                    // who is on the stage: the planets, the moons of both ends, the ends themselves
    const near=new Set([to,from].flatMap(a=>[a.host,a.key]).filter(Boolean)),list=new Map(),solar=[to,from].some(a=>a.body.set==='solar');
    if(solar)for(const w of o.worlds())if(w.set==='solar'&&(w.kind==='planet'||w.id==='pluto'||w.id==='ceres'||w.kind==='moon'&&near.has(w.parent)||near.has(w.id))){const p=place(w);if(p)list.set(p.key,p);}
    if(trip)for(const b of trip.bodies)if(shots.has(b.key))list.set(b.key,b);
    for(const a of [from,to])if(a.star)list.set(a.key,a);return [...list.values()];
  }
  function camera(){
    const t=trip,k=t.way.S?clamp(t.s/t.way.S,0,1):1,e=t.real?{q:slerp(t.e.q,t.real.q,smooth(0,1,t.blend)),D:t.e.D*Math.pow(t.real.D/t.e.D,smooth(0,1,t.blend))}:t.e;
    const [u,w]=t.way.at(t.s),g=smooth(.06,.94,k),m=t.mid,a=slerp(t.q,m,g),b=slerp(m,e.q,g),q=t.tall?slerp(slerp(t.q,m,smooth(0,.4,k)),e.q,smooth(.6,1,k)):slerp(slerp(a,m,g),slerp(m,b,g),g),D=w*Math.pow(e.D/t.e.D,smooth(.3,1,k)),own=k>=1||u===t.u?t.to.p:u?add(t.to.p,t.dir,u-t.u):t.F,out=t.tall?smooth(-4.5,-.7,Math.log(D/TOP)):0,F=out?add(mul(own,1-out),centre,out*G.SUN*KM*.92):own,[X,Y,Z]=axes(q);
    return {F,D,q,X,Y,Z,C:add(F,Z,D),k,own,over:t.u?u/t.u:0};
  }
  function step(dt){
    const t=trip,S=t.way.S;if(t.real)t.blend=Math.min(1,t.blend+dt/.7);
    // Until the new world has loaded, the camera slows down while its disc is still small.
    const slow=t.tall?1-.86*Math.exp(-(((t.s-t.way.top)*RHO/1.7)**2)):1,stopAt=t.real?S:t.tall?t.way.top+.3:Math.max(S*.5,S-1.5/RHO),fast=S/t.time*1.2*slow,left=Math.max(0,stopAt-t.s),want=Math.max(Math.min(fast,Math.sqrt(2*left*fast/(t.time*.30)),left*7),t.real?.02:0);
    t.v+=(want-t.v)*Math.min(1,dt*(want>t.v?4.5:14));t.s=Math.min(stopAt>t.s?stopAt:t.s,t.s+t.v*dt);
    if(t.real&&t.blend>=1&&S-t.s<.006){t.s=S;for(const f of t.done.splice(0))f(true);}
    if(t.real&&t.view&&!t.again&&S-t.s<.35){t.again=true;t.real=shoot(t.view,t.to);}                // the same picture once more: more of it has loaded
  }

  function draw(dt){
    const W=Math.max(1,box.clientWidth),H=Math.max(1,box.clientHeight),dpr=Math.min(devicePixelRatio||1,2,Math.sqrt(3e6/(W*H))),w=Math.round(W*dpr),h=Math.round(H*dpr);if(canvas.width!==w||canvas.height!==h){canvas.width=w;canvas.height=h;}
    const c=frame=camera(),t=trip,a=o.anchor(),asp=w/h,ox=(a.x-.5)*2,oy=(.5-a.y)*2,left=t.way.S-t.s,mid=Math.max(t.fade,t.open?1:smooth(.1,1.3,t.s*RHO))*(t.to.star?smooth(.1,1.5,left*RHO):1);t.shown=mid;
    gl.viewport(0,0,w,h);gl.clearColor(0,0,0,1);gl.clear(gl.COLOR_BUFFER_BIT);gl.enable(gl.BLEND);gl.blendFunc(gl.ONE,gl.ONE_MINUS_SRC_ALPHA);
    const use=(p,size,fade,far,scale=1,at=mul(c.C,1/UNIT))=>{gl.useProgram(p.p);const u=p.u;gl.uniform3f(u.uCam,...at);gl.uniform1f(u.uScale,scale);gl.uniform3f(u.uX,...c.X);gl.uniform3f(u.uY,...c.Y);gl.uniform3f(u.uZ,...c.Z);gl.uniform4f(u.uLens,TH*asp,TH,ox,oy);gl.uniform1f(u.uSize,size*dpr);gl.uniform1f(u.uFade,fade);gl.uniform1f(u.uSky,far?1:0);};
    const cloud=(q,size,fade,far,scale,at)=>{if(fade<=0)return;use(progs.dots,size,fade,far,scale,at);gl.bindVertexArray(q.v);gl.drawArrays(gl.POINTS,0,q.n);};
    const wide=t.tall?smooth(-4.6,-1.4,Math.log(c.D/TOP)):0;cloud(sky,2.1,1-.8*wide,true);
    const haze=t.tall?smooth(1e11,3e12,c.D)*(1-wide):0;if(haze>0)for(const [o,f] of [[t.F,1-c.over],[t.to.star||t.to.p,c.over]])if(f*haze>.01)cloud(near,1.7,f*haze,false,LY/c.D,mul(add(c.C,o,-1),1/c.D));
    if(wide>0&&galaxy){const right=mul(cross(pole,centre),-1),half=G.HALF*KM,mid=mul(centre,G.SUN*KM),v=[];for(const [x,y] of [[-1,-1],[1,-1],[-1,1],[1,1]])v.push(...mul(add(add(add(mid,right,x*half),centre,y*half),c.C,-1),1/c.D),x*.5+.5,.5-y*.5,0,1);
      const u=progs.disc.u;gl.useProgram(progs.disc.p);gl.uniform3f(u.uX,...c.X);gl.uniform3f(u.uY,...c.Y);gl.uniform3f(u.uZ,...c.Z);gl.uniform4f(u.uLens,TH*asp,TH,ox,oy);gl.uniform1f(u.uAlpha,wide);gl.activeTexture(gl.TEXTURE0);gl.bindTexture(gl.TEXTURE_2D,galaxy);gl.uniform1i(u.uMap,0);gl.bindVertexArray(vao);gl.bindBuffer(gl.ARRAY_BUFFER,buf);gl.bufferData(gl.ARRAY_BUFFER,new Float32Array(v),gl.DYNAMIC_DRAW);gl.drawArrays(gl.TRIANGLE_STRIP,0,4);}
    const home=smooth(1.2e11,2e10,len(c.C));belts.forEach(q=>cloud(q,1.3,mid*home*.7,false));
    // Orbits, doubles relative to the camera; they start at the planet and fade behind it
    {const N=240,d=days(),out=[],line=(at,on)=>{for(let k=0;k<=N;k++){const p=add(at(TAU*k/N),c.C,-1);out.push(p[0]/UNIT,p[1]/UNIT,p[2]/UNIT,.66,.76,1,on*mix(1,.15,Math.pow(k/N,.5)));}};
      for(const b of t.bodies){const on=b.key===t.to.key?1:.75;if(b.ring)line(b.ring,on);else if(home>0&&b.star&&!b.host){const r=data.hosts.sun.find(q=>q[0]===b.key),E=orbit(r,d)[0];line(k=>mul(point(r,E-k),SUN),on*home);}}
      use(progs.lines,1,mid,false);gl.uniform3f(progs.lines.u.uCam,0,0,0);gl.bindVertexArray(vao);gl.bindBuffer(gl.ARRAY_BUFFER,buf);gl.bufferData(gl.ARRAY_BUFFER,new Float32Array(out),gl.DYNAMIC_DRAW);for(let k=0;k<out.length/7;k+=N+1)gl.drawArrays(gl.LINE_STRIP,k,N+1);}
    // Bodies, the farthest first
    const see=(p,R)=>{const v=add(p,c.C,-1),z=-dot(v,c.Z);return z>R*.5?{z,x:dot(v,c.X)/(TH*asp*z)+ox,y:dot(v,c.Y)/(TH*z)+oy,r:rim(R,Math.max(z,R*1.02))}:null;};
    const lamps=new Map([[t.to.light.K+'@'+(t.to.star||t.to.p),{star:t.to.star||t.to.p,light:t.to.light}]]);for(const b of t.bodies)if(b.star)lamps.set(b.light.K+'@'+b.star,b);
    const things=[...t.bodies.map(b=>({b,...see(b.p,b.R)})),...[...lamps.values()].map(l=>({l,...see(l.star,l.light.R)}))].filter(q=>q.z).sort((p,q)=>q.z-p.z),bare=[];
    gl.bindVertexArray(vao);const quad=(p,x,y,r,cos=1,sin=0)=>{gl.useProgram(p.p);gl.uniform4f(p.u.uAt,x,y,r/asp,r);gl.uniform2f(p.u.uTurn,cos,sin);};
    const show=(map,q,size,alpha,flip,shot,inner,cos,sin)=>{const u=progs.face.u;quad(progs.face,q.x,q.y,size,cos,sin);gl.activeTexture(gl.TEXTURE0);gl.bindTexture(gl.TEXTURE_2D,map);gl.uniform1i(u.uMap,0);gl.uniform1f(u.uAlpha,alpha);gl.uniform1f(u.uFlip,flip);gl.uniform1f(u.uShot,shot);gl.uniform1f(u.uInner,inner);gl.drawArrays(gl.TRIANGLE_STRIP,0,4);};
    const shotOf=(s,q,alpha)=>{const y=[dot(s.Y,c.X),dot(s.Y,c.Y)],l=Math.hypot(...y)||1;s.k=Math.min(1,s.k+dt/.35);show(s.map,q,q.r*s.ext,alpha*s.k,1,s.ext,s.inner,y[1]/l,y[0]/l);};
    for(const q of things){
      if(q.l){const rgb=o.starColour(q.l.light.K),sun=!t.to.star&&t.to.key==='sun',s=sun&&shots.get('sun'),dim=Math.pow(clamp(6e9/q.z,.004,1),.45),size=Math.max(q.r*3.4,.42*dim),cap=s?smooth(1.4,.5,left*RHO)*s.k:0,own=1-smooth(.6,1,cap);
        if(Math.abs(q.x)>1+size||Math.abs(q.y)>1+size)continue;gl.blendFunc(gl.ONE,gl.ONE_MINUS_SRC_ALPHA);
        quad(progs.glow,q.x,q.y,size);gl.uniform3f(progs.glow.u.uTint,...rgb);gl.uniform1f(progs.glow.u.uDisc,Math.max(q.r/size,1.6/(size*h/2)));gl.uniform1f(progs.glow.u.uAlpha,own*(t.to.star||sun?Math.max(mid,sun?1:0):1));gl.drawArrays(gl.TRIANGLE_STRIP,0,4);
        if(s)shotOf(s,q,smooth(1.4,.5,left*RHO));if(q.l.light.K===5772&&!len(q.l.star))bare.push([world('sun'),q]);continue;}
      const b=q.b,s=shots.get(b.key),end=b.key===t.to.key,alpha=end||s&&t.s*RHO<2?1:mid*smooth(3,1.6,q.r);if(alpha<=0||Math.abs(q.x)>1+q.r*3||Math.abs(q.y)>1+q.r*3)continue;
      const f=FACE[b.key]||[.92,-1],tiny=1.5/(h/2/dpr),r=Math.max(q.r,tiny);
      if(!s||s.k<1){const map=face(b.body),S=see(b.star,0),side=S?Math.sign(S.x-q.x):Math.sign(dot(add(b.star,b.p,-1),c.X));if(map){const e=end?guessY(b):null,l=e&&Math.hypot(e[0],e[1])||1;show(map,q,r/f[0],alpha,end||!f[1]||side===f[1]?1:-1,0,0,e?e[1]/l:1,e?e[0]/l:0);}}
      if(s)shotOf(s,{...q,r},alpha);bare.push([b.body,{...q,r}]);
    }
    function guessY(b){const Y=axes(t.e.q)[1];return [dot(Y,c.X),dot(Y,c.Y)];}
    const m=wide>.3&&see(mul(centre,(G.SUN-G.HALF*.9)*KM),0);label(bare.filter(([b])=>b),W,H,mid,wide,m&&[{id:'galaxy',title:T('Млечный Путь')},m]);
  }
  function label(list,W,H,mid,wide,milky){
    const taken=[],seen=new Set(),ends=[trip.to.body.id,trip.from.body.id],rank=b=>b.id===ends[0]?0:b.id===ends[1]?.5:b.kind==='star'?1:b.kind==='planet'?2:3;if(milky)list.push(milky);list.sort((p,q)=>rank(p[0])-rank(q[0])||q[1].r-p[1].r);note.style.opacity=mid;
    for(const [b,q] of list){const x=(q.x*.5+.5)*W+q.r*H/2+7,wideness=b.title.length*8+10;let y=(.5-q.y*.5)*H;const hit=()=>taken.some(t=>Math.abs(t[1]-y)<18&&x<t[0]+t[2]&&t[0]<x+wideness);for(let i=0;i<2&&wide>.2&&rank(b)<2&&hit();i++)y+=19;if(q.r>.5||x<4||y<8||x+wideness>W||y>H-8||hit())continue;taken.push([x,y,wideness]);seen.add(b.id);
      let e=tags.get(b.id);if(!e){e=document.createElement('span');tags.set(b.id,e);words.append(e);}if(e.textContent!==b.title)e.textContent=b.title;e.className=wide>.2&&b.id===trip.to.body.id?'here':'';e.style.transform=`translate(${x.toFixed(1)}px,${(y-9).toFixed(1)}px)`;e.style.opacity=mid*smooth(.5,.3,q.r)*(rank(b)>2?.75:1);}
    for(const [id,e] of tags)if(!seen.has(id)){e.remove();tags.delete(id);}
  }
  function loop(ms){raf=0;if(!trip)return;const dt=clamp((ms-last)/1000,0,.05);last=ms;try{step(dt);if(trip){draw(dt);raf=requestAnimationFrame(loop);}}catch(e){console.warn(e);stop();}}
  function clear(){cancelAnimationFrame(raf);raf=0;trip=null;canvas.hidden=words.hidden=true;for(const s of shots.values())gl.deleteTexture(s.map);shots.clear();for(const e of tags.values())e.remove();tags.clear();}
  function stop(){if(!trip)return;const d=trip.done;clear();for(const f of d)f(false);}
  const wait=ms=>new Promise(ok=>setTimeout(ok,ms));
  canvas.addEventListener('click',()=>{if(trip)trip.time=Math.min(trip.time,.7);});                // in a hurry: a click hastens the flight

  return {
    prepare:()=>start().catch(e=>console.warn(e)),
    get flying(){return !!trip;},get state(){return trip&&{s:trip.s,S:trip.way.S,ready:!!trip.real,to:trip.to.key,D:frame&&frame.D};},
    async leave(v,from,to,peek){                // peek: up to the Galaxy and back to the same world
      try{
        await start();const b=place(to);if(!b)return stop(),false;
        if(trip){const n=camera();if(b.key===trip.to.key)return true;for(const f of trip.done.splice(0))f(false);set(b,{F:n.F,D:n.D,q:n.q,v:trip.v,fade:trip.shown,from:trip.to});return true;}
        const a=v&&place(from);if(!a||a.key===b.key&&!peek||!stage(v).eye||document.hidden)return false;
        // A view close to the ground leaves from its overview, a little nearer; it is put back at once, the page never shows the jump
        const s=v.state(),low=!s.orbit&&!a.belt&&!a.craft;if(low){v.home();stage(v).setup();}const p=a.craft?guess(a):a.belt?pose(v,a):shoot(v,a);if(low){const was=clamp((s.altitude/(a.body.radiusKm*1000)+1)*a.R,a.R*1.15,p.D);v.go({lat:s.lat,lon:s.lon,distance:s.distance,tilt:s.tilt,heading:s.heading});stage(v).frame();p.D=was;}
        const mine=shots.get(a.key);if(mine)mine.k=1;set(b,{F:a.p,D:p.D,q:p.q,from:a},peek);
        canvas.hidden=words.hidden=false;canvas.style.opacity=0;last=performance.now();draw(0);canvas.animate([{opacity:0},{opacity:1}],{duration:260,easing:'ease-out'});canvas.style.opacity=1;raf=requestAnimationFrame(loop);await wait(260);return !!trip;
      }catch(e){console.warn(e);stop();return false;}
    },
    async arrive(v,w){                       // true when the camera has come; false when it was sent elsewhere
      const t=trip;if(!t)return false;if(t.to.craft)t.real=t.e;else{try{t.real=t.to.belt?pose(v,t.to):shoot(v,t.to);}catch(e){console.warn(e);t.real=t.e;}t.view=t.to.belt?null:v;}
      if(!await new Promise(ok=>t.done.push(ok)))return false;const end=canvas.animate([{opacity:1},{opacity:0}],{duration:420,easing:'ease-in-out'});words.hidden=true;canvas.style.opacity=0;await end.finished.catch(()=>{});if(trip===t)clear();return true;
    },
    stop};
};
})();
