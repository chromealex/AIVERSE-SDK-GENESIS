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
const {TAU,AU,SUN,GROW,STAR,LY,TH,KM,TOP,RHO,POLE,CENTRE,clamp,mix,smooth,dot,mul,add,len,unit,cross,quat,axes,lit,orbit,point,places,guess,begin,camera,step,rim}=window.GenesisCourse,UNIT=1e6,C=window.GenesisCourse;
// Pictures of the wheel: the radius of the body in halves of the picture and the side its light comes from.
const FACE={sun:[.45,0],saturn:[.355,-1],jupiter:[.92,1],uranus:[.69,1],neptune:[.69,-1]};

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
  if(uShot>0.){float r=length(q)*uShot,l=max(c.r,max(c.g,c.b)),a=max(smoothstep(.02,.16,l)*smoothstep(1.,.86,length(q)),1.-smoothstep(uInner-.012,uInner+.006,r));if(uInner<0.){float f=smoothstep(-uInner,-uInner*.45,length(q));f=max(f,1.-smoothstep(1.,1.03,r));a=l*f;c.rgb*=f;c=vec4(c.rgb,a);}else c=vec4(c.rgb*a,a);}
  O=c*uAlpha;}`;
const GLOW=`#version 300 es
precision highp float;in vec2 q;out vec4 O;uniform vec3 uTint;uniform float uDisc,uAlpha;
void main(){float r=length(q),d=1.-smoothstep(uDisc*.94,uDisc*1.02,r),h=max(r-uDisc*.8,0.)/(1.-uDisc*.8),g=(.75*exp(-h*13.)+.22*exp(-h*4.))*smoothstep(1.,.45,r);vec3 c=mix(uTint*g,mix(uTint,vec3(1),.5),d);O=vec4(c,max(d,g*.6))*uAlpha;}`;

window.GenesisFlight=(box,o)=>{
  const canvas=document.createElement('canvas'),words=document.createElement('div'),note=document.createElement('p');words.append(note);canvas.className='flight';words.className='flight-words';canvas.hidden=words.hidden=true;box.append(canvas,words);
  const V=window.GENESIS_V||'',T=window.T,G=window.GenesisGalaxy,textures={},shots=new Map(),tags=new Map(),belts=[];let galaxy=null,place=null,gl=null,progs={},buf,vao,sky,near,data=null,started=null,trip=null,raf=0,last=0,frame=null;
  const world=id=>o.worlds().find(w=>w.id===id);

  // ---- WebGL ----
  function program(vs,fs){const p=gl.createProgram();for(const [t,s] of [[gl.VERTEX_SHADER,vs],[gl.FRAGMENT_SHADER,fs]]){const x=gl.createShader(t);gl.shaderSource(x,s);gl.compileShader(x);if(!gl.getShaderParameter(x,gl.COMPILE_STATUS))throw new Error(gl.getShaderInfoLog(x));gl.attachShader(p,x);}
    gl.linkProgram(p);const u={};for(let i=0;i<gl.getProgramParameter(p,gl.ACTIVE_UNIFORMS);i++){const n=gl.getActiveUniform(p,i).name;u[n]=gl.getUniformLocation(p,n);}return {p,u};}
  function points(list){const v=gl.createVertexArray();gl.bindVertexArray(v);gl.bindBuffer(gl.ARRAY_BUFFER,gl.createBuffer());gl.bufferData(gl.ARRAY_BUFFER,list,gl.STATIC_DRAW);layout();return {v,n:list.length/7};}
  function layout(){gl.enableVertexAttribArray(0);gl.vertexAttribPointer(0,3,gl.FLOAT,false,28,0);gl.enableVertexAttribArray(1);gl.vertexAttribPointer(1,4,gl.FLOAT,false,28,12);}
  function texture(src){const t=gl.createTexture();gl.bindTexture(gl.TEXTURE_2D,t);gl.pixelStorei(gl.UNPACK_PREMULTIPLY_ALPHA_WEBGL,true);gl.texImage2D(gl.TEXTURE_2D,0,gl.RGBA8,gl.RGBA,gl.UNSIGNED_BYTE,src);gl.generateMipmap(gl.TEXTURE_2D);gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MIN_FILTER,gl.LINEAR_MIPMAP_LINEAR);for(const k of [gl.TEXTURE_WRAP_S,gl.TEXTURE_WRAP_T])gl.texParameteri(gl.TEXTURE_2D,k,gl.CLAMP_TO_EDGE);return t;}
  function face(w){const u=w.thumb;if(textures[u]===undefined){textures[u]=null;const im=new Image();im.onload=()=>{textures[u]=texture(im);};im.src=u;}return textures[u];}
  function start(){return started=started||(async()=>{
    data=await(await fetch(o.solar+'orbits.json'+V)).json();place=places({data,worlds:o.worlds,where:G.where,sky:()=>window.GenesisSolar&&window.GenesisSolar.sky});
    gl=canvas.getContext('webgl2',{alpha:false,antialias:true,powerPreference:'high-performance'});if(!gl)throw new Error('WebGL 2');
    canvas.addEventListener('webglcontextlost',()=>{stop();started=Promise.reject(new Error('context lost'));started.catch(()=>{});});
    progs={dots:program(DOTS,DOTF),lines:program(DOTS,LINEF),face:program(QUAD,FACEF),glow:program(QUAD,GLOW),disc:program(DISCV,DISCF)};buf=gl.createBuffer();vao=gl.createVertexArray();gl.bindVertexArray(vao);gl.bindBuffer(gl.ARRAY_BUFFER,buf);layout();
    let s=7;const rnd=()=>(s=s*48271%2147483647)/2147483647,ball=()=>{const z=rnd()*2-1,a=rnd()*TAU,q=Math.sqrt(1-z*z);return [q*Math.cos(a),z,q*Math.sin(a)];},tint=()=>{const k=rnd();return k<.3?[1,.8,.62]:k<.6?[1,.96,.9]:[.74,.84,1];};
    const a=[],b=[];                                              // stars crowd towards the plane of the Milky Way
    for(let i=0;i<5200;i++){let d=ball();if(i>1500)d=unit(add(d,POLE,-dot(d,POLE)*(.75+.2*rnd())));a.push(...d,...tint(),i<1500?rnd()**5:rnd()*.10);}
    for(let i=0;i<6000;i++){const R=Math.exp(mix(-.2,10.2,rnd()));let d=ball();d=add(d,POLE,-dot(d,POLE)*smooth(300,3000,R)*.97);b.push(...mul(d,R),...tint(),.25+.7*rnd());}   // light years, as many at every scale
    const im=new Image();im.onload=()=>{galaxy=texture(im);};im.src=G.picture+V;sky=points(new Float32Array(a));near=points(new Float32Array(b));
    for(const w of o.worlds())if(w.set==='solar'&&(w.kind==='planet'||w.kind==='star'))face(w);
    for(const [f,c] of [['main.bin',[.47,.42,.36]],['kuiper.bin',[.52,.46,.42]]])fetch(o.solar+f+V).then(r=>r.arrayBuffer()).then(x=>belts.push(belt(x,c))).catch(()=>{});
  })();}
  function belt(b,c){const d=new DataView(b),n=b.byteLength/16,out=new Float32Array(n*7),F=data.ecliptic,mu=.01720209895*(AU/SUN)**1.5,t=place.days();
    for(let i=0;i<n;i++){const k=i*16,u=j=>d.getUint16(k+4+j*2,true)/65535,a=d.getFloat32(k,true),e=u(0),ci=Math.cos(u(1)*Math.PI),si=Math.sin(u(1)*Math.PI),N=u(2)*TAU,w=u(3)*TAU,M=(u(4)*TAU+mu*a**-1.5*t)%TAU;let E=M+e*Math.sin(M);for(let j=0;j<5;j++)E-=(E-e*Math.sin(E)-M)/(1-e*Math.cos(E));
      const X=a*(Math.cos(E)-e),Y=a*Math.sqrt(1-e*e)*Math.sin(E),A=X*Math.cos(w)-Y*Math.sin(w),B=X*Math.sin(w)+Y*Math.cos(w),g=[A*Math.cos(N)-B*ci*Math.sin(N),A*Math.sin(N)+B*ci*Math.cos(N),B*si],h=1-d.getUint8(k+15)/255;
      for(let j=0;j<3;j++)out[i*7+j]=(F[j]*g[0]+F[j+3]*g[1]+F[j+6]*g[2])*SUN/UNIT;out.set([...c,.2+.5*h],i*7+3);}
    return points(out);}

  // ---- the live views: their camera and their picture ----
  const stage=v=>v.stage||v;
  const away=v=>{const s=stage(v);return !!s.cam&&s.cam.dist>=(s.far||2)*.98;};      // as far as the overview or farther: the camera sets off as it stands
  function pose(v,at){                       // the camera of a live view, carried into this scene
    const s=stage(v);if(!s.eye)s.setup();const e=v.eye instanceof Function?v.eye():{eye:mul(s.eye,1/s.R),axes:s.axes,sun:s.sunDir||s.sun},{x,y,z}=e.axes,r=len(e.eye),far=1+(s.far||2),real=at.body.kind==='star'?smooth(Math.log(far*1.05),Math.log(far*8),Math.log(r)):0,D=r*at.R/Math.pow(STAR,real);      // the Sun is drawn larger than it is, the orbits around it are not: seen from afar, the flight begins with the real sizes
    if(!at.star){const m=v.over&&v.over.spin&&v.over.host?v.over.spin():[1,0,0,0,1,0,0,0,1],back=q=>[m[0]*q[0]+m[1]*q[1]+m[2]*q[2],m[3]*q[0]+m[4]*q[1]+m[5]*q[2],m[6]*q[0]+m[7]*q[1]+m[8]*q[2]];return {q:quat(back(x),back(y),back(z)),D,real,disc:rim(1,r)};}
    return {q:lit([dot(e.sun,x),dot(e.sun,y),dot(e.sun,z)],add(at.star,at.p,-1)),D,real,disc:rim(1,r)};
  }
  function shoot(v,at){                      // the picture of the body as the live view draws it now
    const s=stage(v),a=v.anchor,c=s.canvas;s.frame();const p=pose(v,at),h=c.height,r=p.disc*h/2,kind=at.body.kind,ext=kind==='star'?3:at.key==='saturn'?2.5:1.14,size=2*r*ext;if(!(r>2))return p;
    const n=Math.round(clamp(size,64,2048)),b=document.createElement('canvas');b.width=b.height=n;// Only what the canvas has: a piece past its edge is not drawn the same way everywhere.
    const x0=a.x*c.width-size/2,y0=a.y*h-size/2,x=Math.max(x0,0),y=Math.max(y0,0),X=Math.min(x0+size,c.width),Y=Math.min(y0+size,h),k=n/size;if(X>x&&Y>y)b.getContext('2d').drawImage(c,x,y,X-x,Y-y,(x-x0)*k,(y-y0)*k,(X-x)*k,(Y-y)*k);
    // The light of a star ends in a circle, before the nearest edge of the window: cut by it, the star looked drawn out.
    const free=clamp(Math.min(a.x*c.width,(1-a.x)*c.width,a.y*h,(1-a.y)*h)/(size/2),.34,1);
    const old=shots.get(at.key);if(old)gl.deleteTexture(old.map);const rock=v.rock&&s===v.rock;shots.set(at.key,{map:texture(b),ext,Y:axes(p.q)[1],inner:kind==='star'?-free:rock?.5:(s.flat||1)-.004,k:old?old.k:0});return p;
  }

  // ---- the way ----
  const size=()=>o.anchor().radius;
  function set(to,now,peek){                      // from where the camera is to the next world
    trip=Object.assign(begin(to,now,{radius:size(),peek,place}),{bodies:cast(to,now.from),fade:now.fade||0,small:now.real||0,open:!now.from.star,done:[]});
    const tall=trip.tall||trip.high,far=[to,now.from].find(a=>a.body.set==='far'),at=far&&G.where(far.body);
    note.textContent=!tall||!at?T('Планеты там, где они сегодня. Размеры увеличены в {n} раз',{n:GROW}):at.made?T('Планета гипотетическая, её место в Галактике условное'):T('До звезды {d} св. лет. Расстояния настоящие, планеты увеличены',{d:at.ly.toLocaleString(T.locale,{maximumFractionDigits:at.ly<10?1:0})});
  }
  function cast(to,from){                    // who is on the stage: the planets, the moons of both ends, the ends themselves
    const near=new Set([to,from].flatMap(a=>[a.host,a.key]).filter(Boolean)),list=new Map(),solar=[to,from].some(a=>a.body.set==='solar');
    if(solar)for(const w of o.worlds())if(w.set==='solar'&&(w.kind==='planet'||w.id==='pluto'||w.id==='ceres'||w.kind==='moon'&&near.has(w.parent)||near.has(w.id))){const p=place(w);if(p&&p.star)list.set(p.key,p);}
    if(trip)for(const b of trip.bodies)if(shots.has(b.key))list.set(b.key,b);
    for(const a of [from,to])if(a.star)list.set(a.key,a);return [...list.values()];
  }

  function draw(dt){
    const W=Math.max(1,box.clientWidth),H=Math.max(1,box.clientHeight),dpr=Math.min(devicePixelRatio||1,2,Math.sqrt(3e6/(W*H))),w=Math.round(W*dpr),h=Math.round(H*dpr);if(canvas.width!==w||canvas.height!==h){canvas.width=w;canvas.height=h;}
    const c=frame=camera(trip),t=trip,a=o.anchor(),asp=w/h,ox=(a.x-.5)*2,oy=(.5-a.y)*2,left=t.way.S-t.s,mid=Math.max(t.fade,t.open?1:smooth(.1,1.3,t.s*RHO))*(t.to.star?smooth(.1,1.5,left*RHO):1);const small=t.now=t.small*(1-smooth(0,1.8,t.s*RHO)),grown=Math.pow(GROW,-small),bright=Math.pow(STAR,-small);t.shown=mid;
    gl.viewport(0,0,w,h);gl.clearColor(0,0,0,1);gl.clear(gl.COLOR_BUFFER_BIT);gl.enable(gl.BLEND);gl.blendFunc(gl.ONE,gl.ONE_MINUS_SRC_ALPHA);
    const use=(p,size,fade,far,scale=1,at=mul(c.C,1/UNIT))=>{gl.useProgram(p.p);const u=p.u;gl.uniform3f(u.uCam,...at);gl.uniform1f(u.uScale,scale);gl.uniform3f(u.uX,...c.X);gl.uniform3f(u.uY,...c.Y);gl.uniform3f(u.uZ,...c.Z);gl.uniform4f(u.uLens,TH*asp,TH,ox,oy);gl.uniform1f(u.uSize,size*dpr);gl.uniform1f(u.uFade,fade);gl.uniform1f(u.uSky,far?1:0);};
    const cloud=(q,size,fade,far,scale,at)=>{if(fade<=0)return;use(progs.dots,size,fade,far,scale,at);gl.bindVertexArray(q.v);gl.drawArrays(gl.POINTS,0,q.n);};
    const wide=smooth(-4.6,-1.4,Math.log(c.D/TOP));cloud(sky,2.1,1-.8*wide,true);
    const haze=smooth(1e11,3e12,c.D)*(1-wide);if(haze>0)for(const [o,f] of [[t.F,1-c.over],[t.to.star||t.to.p,c.over]])if(f*haze>.01)cloud(near,1.7,f*haze,false,LY/c.D,mul(add(c.C,o,-1),1/c.D));
    if(wide>0&&galaxy){const right=mul(cross(POLE,CENTRE),-1),half=G.HALF*KM,mid=mul(CENTRE,G.SUN*KM),v=[];for(const [x,y] of [[-1,-1],[1,-1],[-1,1],[1,1]])v.push(...mul(add(add(add(mid,right,x*half),CENTRE,y*half),c.C,-1),1/c.D),x*.5+.5,.5-y*.5,0,1);
      const u=progs.disc.u;gl.useProgram(progs.disc.p);gl.uniform3f(u.uX,...c.X);gl.uniform3f(u.uY,...c.Y);gl.uniform3f(u.uZ,...c.Z);gl.uniform4f(u.uLens,TH*asp,TH,ox,oy);gl.uniform1f(u.uAlpha,wide);gl.activeTexture(gl.TEXTURE0);gl.bindTexture(gl.TEXTURE_2D,galaxy);gl.uniform1i(u.uMap,0);gl.bindVertexArray(vao);gl.bindBuffer(gl.ARRAY_BUFFER,buf);gl.bufferData(gl.ARRAY_BUFFER,new Float32Array(v),gl.DYNAMIC_DRAW);gl.drawArrays(gl.TRIANGLE_STRIP,0,4);}
    const home=smooth(1.2e11,2e10,len(c.C));belts.forEach(q=>cloud(q,1.3,mid*home*.7,false));
    // Orbits, doubles relative to the camera; they start at the planet and fade behind it
    {const N=240,d=place.days(),out=[],line=(at,on)=>{for(let k=0;k<=N;k++){const p=add(at(TAU*k/N),c.C,-1);out.push(p[0]/UNIT,p[1]/UNIT,p[2]/UNIT,.66,.76,1,on*mix(1,.15,Math.pow(k/N,.5)));}};
      for(const b of t.bodies){const on=b.key===t.to.key?1:.75;if(b.ring)line(b.ring,on);else if(home>0&&b.star&&!b.host){const r=data.hosts.sun.find(q=>q[0]===b.key),E=orbit(r,d)[0];line(k=>mul(point(r,E-k),SUN),on*home);}}
      use(progs.lines,1,mid,false);gl.uniform3f(progs.lines.u.uCam,0,0,0);gl.bindVertexArray(vao);gl.bindBuffer(gl.ARRAY_BUFFER,buf);gl.bufferData(gl.ARRAY_BUFFER,new Float32Array(out),gl.DYNAMIC_DRAW);for(let k=0;k<out.length/7;k+=N+1)gl.drawArrays(gl.LINE_STRIP,k,N+1);}
    // Bodies, the farthest first
    const see=(p,R)=>{const v=add(p,c.C,-1),z=-dot(v,c.Z);return z>R*.5?{z,x:dot(v,c.X)/(TH*asp*z)+ox,y:dot(v,c.Y)/(TH*z)+oy,r:rim(R,Math.max(z,R*1.02))}:null;};
    const lamps=new Map([[t.to.light.K+'@'+(t.to.star||t.to.p),{star:t.to.star||t.to.p,light:t.to.light}]]);for(const b of t.bodies)if(b.star)lamps.set(b.light.K+'@'+b.star,b);
    const things=[...t.bodies.map(b=>({b,...see(b.p,b.R*grown)})),...[...lamps.values()].map(l=>({l,...see(l.star,l.light.R*bright)}))].filter(q=>q.z).sort((p,q)=>q.z-p.z),bare=[];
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
    const m=wide>.3&&see(mul(CENTRE,(G.SUN-G.HALF*.9)*KM),0);label(bare.filter(([b])=>b),W,H,mid,wide,m&&[{id:'galaxy',title:T('Млечный Путь')},m]);
  }
  function label(list,W,H,mid,wide,milky){
    const taken=[],seen=new Set(),ends=[trip.to.body.id,trip.from.body.id],rank=b=>b.id===ends[0]?0:b.id===ends[1]?.5:b.kind==='star'?1:b.kind==='planet'?2:3;if(milky)list.push(milky);list.sort((p,q)=>rank(p[0])-rank(q[0])||q[1].r-p[1].r);note.style.opacity=mid;
    for(const [b,q] of list){const x=(q.x*.5+.5)*W+q.r*H/2+7,wideness=b.title.length*8+10;let y=(.5-q.y*.5)*H;const hit=()=>taken.some(t=>Math.abs(t[1]-y)<18&&x<t[0]+t[2]&&t[0]<x+wideness);for(let i=0;i<2&&wide>.2&&rank(b)<2&&hit();i++)y+=19;if(q.r>.5||x<4||y<8||x+wideness>W||y>H-8||hit())continue;taken.push([x,y,wideness]);seen.add(b.id);
      let e=tags.get(b.id);if(!e){e=document.createElement('span');tags.set(b.id,e);words.append(e);}if(e.textContent!==b.title)e.textContent=b.title;e.className=wide>.2&&b.id===trip.to.body.id?'here':'';e.style.transform=`translate(${x.toFixed(1)}px,${(y-9).toFixed(1)}px)`;e.style.opacity=mid*smooth(.5,.3,q.r)*(rank(b)>2?.75:1);}
    for(const [id,e] of tags)if(!seen.has(id)){e.remove();tags.delete(id);}
  }
  function tick(dt){
    const t=trip;step(t,dt);if(C.ended(t))for(const f of t.done.splice(0))f(true);
    if(t.real&&t.view&&!t.again&&t.way.S-t.s<.35){t.again=true;C.land(t,shoot(t.view,t.to));}                // the same picture once more: more of it has loaded
  }
  function loop(ms){raf=0;if(!trip)return;const dt=clamp((ms-last)/1000,0,.05);last=ms;try{tick(dt);if(trip){draw(dt);raf=requestAnimationFrame(loop);}}catch(e){console.warn(e);stop();}}
  function clear(){place.now=null;cancelAnimationFrame(raf);raf=0;trip=null;canvas.hidden=words.hidden=true;for(const s of shots.values())gl.deleteTexture(s.map);shots.clear();for(const e of tags.values())e.remove();tags.clear();}
  function stop(){if(!trip)return;const d=trip.done;clear();for(const f of d)f(false);}
  const wait=ms=>new Promise(ok=>setTimeout(ok,ms));
  // Pictures that do not match, a craft alone here and the same craft over its planet there, never show through each other: one goes dark, then the other comes up.
  const dip=async swap=>{const e=canvas.parentElement,o={duration:200,easing:'ease-in-out',fill:'forwards'},a=e.animate([{filter:'brightness(1)'},{filter:'brightness(0)'}],o);await a.finished.catch(()=>{});swap();const b=e.animate([{filter:'brightness(0)'},{filter:'brightness(1)'}],{...o,fill:'none'});a.cancel();return b.finished.catch(()=>{});};
  canvas.addEventListener('click',()=>{if(trip)trip.time=Math.min(trip.time,.7);});                // in a hurry: a click hastens the flight

  return {
    prepare:()=>start().catch(e=>console.warn(e)),
    away,
    get flying(){return !!trip;},get state(){return trip&&{s:trip.s,S:trip.way.S,ready:!!trip.real,to:trip.to.key,D:frame&&frame.D};},
    async leave(v,from,to,peek){                // peek: up to the Galaxy and back to the same world
      try{
        await start();if(!trip)place.now=v&&from&&from.id==='sun'&&v.over&&away(v)?v.over.t:null;const b=place(to);if(!b)return stop(),false;
        if(trip){const n=C.now(trip);if(b.key===trip.to.key)return true;for(const f of trip.done.splice(0))f(false);set(b,{...n,fade:trip.shown,real:trip.now});return true;}
        const a=v&&place(from);if(!a||a.key===b.key&&!peek||!stage(v).eye||document.hidden)return false;
        // A view close to the ground leaves from its overview, a little nearer; it is put back at once, the page never shows the jump
        const s=v.state(),low=!s.orbit&&!a.belt&&!a.craft&&!away(v);if(low){v.home();stage(v).setup();}const p=a.craft?guess(a,size()):a.belt?pose(v,a):shoot(v,a);if(low){const was=clamp((s.altitude/(a.body.radiusKm*1000)+1)*a.R,a.R*1.15,p.D);v.go({lat:s.lat,lon:s.lon,distance:s.distance,tilt:s.tilt,heading:s.heading});stage(v).frame();p.D=was;}
        const mine=shots.get(a.key);if(mine)mine.k=1;set(b,{F:a.p,D:p.D,q:p.q,from:a,real:p.real},peek);
        const lift=()=>{canvas.hidden=words.hidden=false;canvas.style.opacity=1;last=performance.now();draw(0);raf=requestAnimationFrame(loop);};
        if(a.craft)await dip(()=>{if(trip)lift();});else{lift();canvas.animate([{opacity:0},{opacity:1}],{duration:260,easing:'ease-out'});await wait(260);}return !!trip;
      }catch(e){console.warn(e);stop();return false;}
    },
    async arrive(v,w){                       // true when the camera has come; false when it was sent elsewhere
      const t=trip;if(!t)return false;if(t.to.craft)t.real=t.e;else{try{t.real=t.to.belt?pose(v,t.to):shoot(v,t.to);}catch(e){console.warn(e);t.real=t.e;}t.view=t.to.belt?null:v;}
      if(!await new Promise(ok=>t.done.push(ok)))return false;if(t.to.craft){await dip(()=>{if(trip===t)clear();});return true;}const end=canvas.animate([{opacity:1},{opacity:0}],{duration:420,easing:'ease-in-out'});words.hidden=true;canvas.style.opacity=0;await end.finished.catch(()=>{});if(trip===t)clear();return true;
    },
    stop};
};
})();
