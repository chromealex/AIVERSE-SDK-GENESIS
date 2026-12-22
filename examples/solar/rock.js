// Asteroids, small moons and a comet: a measured shape with craters, grit and boulders that are only ever added
// on the way down. Loaded by solar.js for the bodies of view type "rock". Files: tools/solar/rocks.py, docs/solar.md.
//
// Units: the largest radius of the body is 1. Every drawn detail belongs to a size on the ground, not to a step
// of the zoom: coming closer never moves a crater, it only brings the smaller ones out.
//
// Close up (macro): from some tens of metres down to a centimetre the ground takes the Blender patches of
// atlas/ground (gravel, a hand's width, grains), laid from three sides and fixed to the body, and stones from
// 15 m down to 2 cm stand on a lattice of their own. A float cannot hold a grain on a body of 260 km, so everything
// near is counted from the eye in doubles: the triangles underfoot are cut small, stones come relative to the eye.
(() => {
"use strict";
const TAU = Math.PI * 2, clamp = (x, a, b) => Math.max(a, Math.min(b, x)), mix = (a, b, t) => a + (b - a) * t, smooth = (a, b, x) => { const t = clamp((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); };
const dot = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2], cross = (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]], len = a => Math.hypot(a[0], a[1], a[2]), unit = a => { const l = len(a) || 1; return [a[0] / l, a[1] / l, a[2] / l]; };

const SKY = `void main(){vec3 d=ray();O=vec4(sunny(show(stars(d)),d,1.),1.);}`;
const COPY = `#version 300 es
precision mediump float;uniform sampler2D uMap;out vec4 O;void main(){O=vec4(texelFetch(uMap,ivec2(gl_FragCoord.xy),0).rgb,1.);}`;
// The place of a vertex: of the body itself, or of a boulder set on it.
const PLACE = `#version 300 es
precision highp float;layout(location=0)in vec4 aP;layout(location=1)in vec4 aN;layout(location=2)in vec4 iC;layout(location=3)in vec4 iQ;layout(location=4)in vec4 iU;uniform float uStone;uniform vec3 uEye,uEyeL;
vec3 turn(vec4 q,vec3 v){return v+2.*cross(q.xyz,cross(q.xyz,v)+q.w*v);}
vec3 place(){return uStone>0.?iC.xyz+turn(iQ,aP.xyz)*iC.w:uStone<0.?aP.xyz:(aP.xyz-uEye)-uEyeL;}   // from the eye`;
const BODY_V = PLACE + `
uniform vec3 uX,uY,uZ;uniform vec4 uLens;uniform vec2 uClip;out vec3 vR,vP,vN,vC;out vec4 vL;
void main(){vR=place();vP=vR+uEye;vN=uStone>0.?turn(iQ,aN.xyz):aN.xyz;vC=uStone>0.?iC.xyz+uEye:vP;
  vL=uStone>0.?vec4(aP.xyz,mix(.45,1.,smoothstep(-.7,.5,dot(turn(iQ,aP.xyz),iU.xyz)))):vec4(0.,0.,0.,aP.w);
  vec3 r=vR;float w=-dot(r,uZ);gl_Position=vec4(dot(r,uX)/uLens.x+uLens.z*w,dot(r,uY)/uLens.y+uLens.w*w,(w*(uClip.y+uClip.x)-2.*uClip.x*uClip.y)/(uClip.y-uClip.x),w);}`;
const DEPTH_V = PLACE + `
uniform vec3 uSX,uSY,uSun;uniform vec4 uCast;uniform float uDeep;out float vZ;void main(){vec3 p=place()-uCast.xyz;gl_Position=vec4(dot(p,uSX)/uCast.w,dot(p,uSY)/uCast.w,0.,1.);vZ=-dot(p,uSun)/uDeep*.5+.5;}`;   // uCast: the middle from the eye, half the width
const DEPTH_F = `#version 300 es
precision highp float;in float vZ;void main(){gl_FragDepth=clamp(vZ+fwidth(vZ)*1.5,0.,1.);}`;   // by the pixel: a hill far up the sun is not cut off, and a triangle of kilometres stays flat
const BODY_F = `
precision highp sampler2DShadow;in vec3 vR,vP,vN,vC;in vec4 vL;
uniform sampler2D uMap,uNorm;uniform sampler2DShadow uNear,uFar;uniform vec3 uSX,uSY,uFlatCol;uniform vec4 uCast,uCastF,uLook;uniform float uDeep;uniform float uStone,uHasMap,uHasNorm,uGain,uStart,uSeed;   // uLook: craters, grit, spots, softness
float lit(sampler2DShadow m,vec4 box,float deep,vec3 p,vec3 n,float size){vec3 q=p+n*box.w*(uStone>0.?.0036:.0014);q-=box.xyz;vec3 s=vec3(dot(q,uSX)/box.w,dot(q,uSY)/box.w,clamp(-dot(q,uSun)/deep,-1.,1.))*.5+.5;if(any(lessThan(s.xy,vec2(.004)))||any(greaterThan(s.xy,vec2(.996))))return -1.;
  float a=0.;for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++)a+=texture(m,vec3(s.xy+vec2(i,j)*1.1/size,s.z-.0004));return a/9.;}
// Craters of one size: uneven bowls round points scattered in space, where they meet the ground.
vec4 craters(vec3 x,vec3 n,uint s){vec4 a=vec4(0);ivec3 b=ivec3(floor(x-.5));for(int k=0;k<8;k++){ivec3 c=b+ivec3(k&1,k>>1&1,k>>2);uint h=hash(c,s);vec3 at=vec3(float(h&1023u),float(h>>10&1023u),float(h>>20&1023u))/1023.;uint g=h*0x9E3779B1u;float u=float(g>>16)/65535.;
    float r=mix(.10,.49,u*u);vec3 d=x-(vec3(c)+at);float up=dot(d,n),q=1.-smoothstep(.2,.62,abs(up)/r);if(q<=0.)continue;vec3 t=d-up*n;float l=length(t),e=l/r;if(e>2.2)continue;
    e*=1.+.16*noised(t/max(l,1e-5)*1.2+u*61.,h).x+.10*noised(t/r*2.4+u*37.,h+3u).x;if(e>1.7)continue;   // a rim gives way unevenly: it is never a circle
    float old=float(g&255u)/255.;q*=mix(1.,.25,old);float rim=exp(-(e-1.)*(e-1.)*mix(26.,11.,old)),in1=smoothstep(1.06,.86,e);
    a.xyz+=t/max(l,1e-5)*q*(.72*e*in1-rim*(e-1.)*2.4);a.w+=q*(.09*rim-.30*(1.-min(e*e,1.)));}return a;}
// The ground from tens of metres to a grain. m: metres from the eye; g: slope, look: brightness and openness to the sky.
uniform highp sampler2DArray uPatch;uniform vec2 uSide[5],uMacro;uniform ivec3 uLb[3];uniform vec3 uLf[3];uniform float uRub;   // uSide: size and mean openness of a patch, uMacro: metres in a radius, how much
void lay(int id,ivec2 b,vec2 q,float s,float k,vec2 dx,vec2 dy,float w0,inout vec2 g,inout vec2 look){
  float side=uSide[id].x*k;vec2 fl=floor(q),f=q-fl;b+=ivec2(fl);float e=1.-f.x-f.y;bool lo=e>0.;vec3 w=lo?vec3(e,f.x,f.y):vec3(-e,1.-f.x,1.-f.y);w*=w*w;w*=w;w=max(w/(w.x+w.y+w.z)-.03,0.);w/=w.x+w.y+w.z;
  for(int j=0;j<3;j++){if(w[j]<=0.)continue;ivec2 o=lo?ivec2(j==1,j==2):ivec2(j!=1,j!=2);uint h=hash(ivec3(b+o,id),77u);float a=float(h>>16)*9.587e-5,c=cos(a),n=sin(a);mat2 R=mat2(c,n,-n,c);
    vec2 u=R*((f-vec2(o))*s)/side+vec2(h&255u,h>>8&255u)/256.,gx=R*dx/side,gy=R*dy/side;u.y=-u.y;gx.y=-gx.y;gy.y=-gy.y;float v=w0*w[j];
    vec2 t=textureGrad(uPatch,vec3(u,id*2),gx,gy).xy*2.-1.;t/=sqrt(max(1.-dot(t,t),.08));g+=v*(t*R);vec3 c3=textureGrad(uPatch,vec3(u,id*2+1),gx,gy).rgb;look+=v*vec2(c3.x*2.-1.,c3.z/uSide[id].y-1.);}}
vec3 macro(vec3 m,vec3 n,out vec2 look){
  look=vec2(0);vec3 k=(1.-smoothstep(vec3(.05,.005,.00035),vec3(.22,.018,.0013),vec3(length(m)*uPix)))*uMacro.y,g=vec3(0),X=dFdx(m),Y=dFdy(m),w=pow(abs(n),vec3(5));if(k.x<=0.)return g;
  w=max(w/(w.x+w.y+w.z)-.06,0.);w/=w.x+w.y+w.z;const vec3 S=vec3(.74,.17,.0135);
  float rub=clamp(uRub+noised(m/5.3+uLf[0]*.14+vec3(uLb[0]%100000)*.1396,9u).x*.7,0.,1.);
  for(int p=0;p<3;p++){if(w[p]<=0.)continue;ivec2 a=p==0?ivec2(1,2):p==1?ivec2(0,2):ivec2(0,1);vec2 s=vec2(0),dx=vec2(X[a.x],X[a.y]),dy=vec2(Y[a.x],Y[a.y]),q=vec2(m[a.x],m[a.y]);
    for(int l=0;l<3;l++){if(k[l]<=0.)continue;ivec2 b=ivec2(uLb[l][a.x],uLb[l][a.y]);vec2 x=vec2(uLf[l][a.x],uLf[l][a.y])+q/S[l];
      if(uStone>0.){lay(l==2?4:3,b,x,S[l],l==1?.21:1.,dx,dy,w[p]*k[l]*(l==1?.5:1.),s,look);continue;}
      if(l==0){if(rub<1.)lay(0,b,x,S[0],1.,dx,dy,w[p]*k.x*(1.-rub),s,look);if(rub>0.)lay(1,b,x,S[0],1.,dx,dy,w[p]*k.x*rub,s,look);}
      else lay(l==1?1:2,b,x,S[l],l==1?.21:1.,dx,dy,w[p]*k[l]*(l==1?.8:.95),s,look);}
    g[a.x]+=s.x;g[a.y]+=s.y;}
  return g;}
void main(){
  float far=length(vR),px=far*uPix;vec3 V=-vR/far,N0=normalize(vN),N=N0,d=normalize(vC),c=uFlatCol;float sky=vL.w;
  vec2 uv=vec2(atan(-d.z,d.x)*.15915494+.5,acos(clamp(d.y,-1.,1.))*.31830989);vec2 gx=dFdx(uv),gy=dFdy(uv);gx.x-=round(gx.x);gy.x-=round(gy.x);if(uStone>0.){gx=vec2(1e-3);gy=vec2(1e-3);}
  if(uHasMap>0.)c=lin(textureGrad(uMap,uv,gx,gy).rgb);
  if(uHasNorm>0.&&uStone<1.)N=N0=normalize(textureGrad(uNorm,uv,gx,gy).xyz*2.-1.);
  vec3 g=vec3(0);float cav=0.,tone=0.;
  if(uStone<1.){float s=uStart;for(int k=0;k<13;k++,s*=.5){float w=smoothstep(2.2,7.,s/px);if(w<=0.)break;w*=mix(1.,smoothstep(.3,1.5,s*uMacro.x),uMacro.y);if(w<=0.)break;uint sd=uint(uSeed)+uint(k)*17u;
      if(uLook.x>0.){vec4 q=craters(vP/s,N0,sd)*w*uLook.x;g+=q.xyz;cav+=q.w;}
      vec4 m=noised(vP/s*1.9+3.7,sd+5u);g+=m.yzw*w*uLook.y*.30;tone+=m.x*w*(k<4?1.:.5);cav+=m.x*w*uLook.y*.12;}}
  else{vec3 q=vL.xyz;float s=.5;for(int k=0;k<6;k++,s*=.5){float w=smoothstep(2.5,7.,s*length(vP-vC)/px);if(w<=0.)break;vec4 m=noised(q/s*1.3+vC*91.,uint(k)+77u);g+=m.yzw*w*.34*smoothstep(-.1,.7,dot(N0,uSun));tone+=m.x*w*.7;cav+=m.x*w*.10;}tone+=fract(vC.x*913.7+vC.y*517.3)*2.4-1.0;}
  vec2 mac;g+=macro(vR*uMacro.x,N0,mac);
  g-=N0*dot(g,N0);N=normalize(N0-g);
  c*=clamp(1.+tone*uLook.z,.45,1.8)*clamp(1.+mac.x*.8,.4,2.);float ao=sky*clamp(1.+cav*1.1,.35,1.12)*clamp(1.+mac.y,.2,1.2);
  float m0=dot(N,uSun),flatten=smoothstep(-.03,.07,dot(N0,uSun)),mu=max(dot(N,V),.04),sh=flatten;
  if(m0>0.&&sh>0.){float a=uCast.w>0.?lit(uNear,uCast,uDeep,vR,N0,2048.):-1.;if(a<0.)a=lit(uFar,uCastF,1.25,vR,N0,2048.);sh*=max(a,0.);}
  float m=max(m0,0.),I=.62*2.*m/(m+mu+.02)+.38*m;I*=1.+.35*pow(max(dot(uSun,V),0.),6.);   // dust throws light back to where it came from
  vec3 col=c*uGain*(I*sh*mix(1.,ao,.55)+vec3(.010,.011,.014)*(1.+2.5*uMacro.y)*ao)+torchOn(vP-uEye,N,c*uGain*3.1416)*mix(.5,1.,ao);
  O=vec4(show(col),1.);
}`;

const HERE = document.currentScript && document.currentScript.src.replace(/[^/]*$/, "") || "", STEPS = [.74, .17, .0135], PATCHES = ["regolith", "pebbles", "dust", "rock", "crystal"];
const FACES = [[[1, 0, 0], [0, 1, 0], [0, 0, 1]], [[-1, 0, 0], [0, 1, 0], [0, 0, 1]], [[0, 1, 0], [1, 0, 0], [0, 0, 1]], [[0, -1, 0], [1, 0, 0], [0, 0, 1]], [[0, 0, 1], [1, 0, 0], [0, 1, 0]], [[0, 0, -1], [1, 0, 0], [0, 1, 0]]];
window.GenesisRock = (Far, HEAD) => class Rock extends Far {
  async show(body, base) {
    const token = this.token = {}, v = body.view, dir = base + body.id + "/", raw = async u => { const r = await fetch(u); if (!r.ok) throw new Error(u + ": " + r.status); return r.arrayBuffer(); };
    this.stones = this.stones || raw(base + "rocks.bin"); const [shape, kit, map, norm] = await Promise.all([raw(dir + "shape.bin"), this.stones, v.map === false ? null : this.image(dir + "color.jpg"), v.normal ? this.image(dir + "normal.webp") : null]); if (this.token !== token || this.dead) return this;
    const gl = this.gl; for (const t of this.maps || []) gl.deleteTexture(t); if (this.mesh) this.drop(this.mesh); this.body = body; this.v = v; this.flat = 1; this.map = map ? this.texture(map, 0, 0, true) : null; this.norm = norm ? this.texture(norm, 0, 0, true) : null; this.maps = [this.map, this.norm].filter(Boolean);
    const m = this.mesh = this.load(shape); this.field(m); this.bin(m); this.R = body.facts.radiusKm * 1000 / m.mean; this.cells = new Map(); this.small = []; this.close = false; this.scatter(m); if (!this.kit) { const d = new DataView(kit); this.kit = []; for (let i = 0, at = 4; i < d.getUint32(0, true); i++) { const n = d.getUint32(at, true); this.kit.push(this.load(kit.slice(at + 4, at + 4 + n), true)); at += 4 + n; } }
    this.cast = null; this.home(); this.wake(); return this;
  }
  drop(m) { const gl = this.gl; gl.deleteVertexArray(m.vao); m.buffers.forEach(b => gl.deleteBuffer(b)); }
  // shape.bin to the GPU: normals are the mean of the triangles round a vertex, weighted by their areas.
  load(b, many) {
    const gl = this.gl, [n, t] = new Uint32Array(b, 0, 2), q = new Uint16Array(b, 8, n * 3), sky = new Uint8Array(b, 8 + n * 6, n), ix = new Uint16Array(b, 8 + n * 7 + (n & 1), t * 3), p = new Float32Array(n * 4), N = new Float32Array(n * 3); let vol = 0;
    for (let i = 0; i < n; i++) { for (let k = 0; k < 3; k++) p[i * 4 + k] = q[i * 3 + k] / 32767.5 - 1; p[i * 4 + 3] = sky[i] / 255; }
    for (let i = 0; i < t * 3; i += 3) { const a = ix[i] * 4, b = ix[i + 1] * 4, c = ix[i + 2] * 4, ux = p[b] - p[a], uy = p[b + 1] - p[a + 1], uz = p[b + 2] - p[a + 2], vx = p[c] - p[a], vy = p[c + 1] - p[a + 1], vz = p[c + 2] - p[a + 2], x = uy * vz - uz * vy, y = uz * vx - ux * vz, z = ux * vy - uy * vx; vol += (p[a] * x + p[a + 1] * y + p[a + 2] * z) / 6; for (const j of [a, b, c]) { const k = j / 4 * 3; N[k] += x; N[k + 1] += y; N[k + 2] += z; } }
    const nn = new Int16Array(n * 4); for (let i = 0; i < n; i++) { const l = Math.hypot(N[i * 3], N[i * 3 + 1], N[i * 3 + 2]) || 1; for (let k = 0; k < 3; k++) nn[i * 4 + k] = (N[i * 3 + k] /= l) * 32767; }
    const vao = gl.createVertexArray(), buffers = [p, nn, ix].map((d, i) => { const h = gl.createBuffer(); gl.bindVertexArray(vao); const to = i < 2 ? gl.ARRAY_BUFFER : gl.ELEMENT_ARRAY_BUFFER; gl.bindBuffer(to, h); gl.bufferData(to, d, gl.STATIC_DRAW); if (i < 2) { gl.enableVertexAttribArray(i); gl.vertexAttribPointer(i, 4, i ? gl.SHORT : gl.FLOAT, !!i, 0, 0); } return h; });
    if (many) { const h = gl.createBuffer(); buffers.push(h); gl.bindBuffer(gl.ARRAY_BUFFER, h); for (let i = 0; i < 3; i++) { gl.enableVertexAttribArray(2 + i); gl.vertexAttribPointer(2 + i, 4, gl.FLOAT, false, 48, i * 16); gl.vertexAttribDivisor(2 + i, 1); } } gl.bindVertexArray(null);
    return { vao, buffers, count: t * 3, p, N, ix, mean: Math.cbrt(vol * 3 / 4 / Math.PI) };
  }
  // The outermost radius in every direction, for the camera.
  field(m) { const W = this.W = 96, H = this.H = 48, f = new Float32Array(W * H), n = m.p.length / 4; for (let i = 0; i < n; i++) { const x = m.p[i * 4], y = m.p[i * 4 + 1], z = m.p[i * 4 + 2], r = Math.hypot(x, y, z), u = Math.floor((Math.atan2(-z, x) / TAU + .5) * W) % W, v = Math.min(H - 1, Math.floor(Math.acos(clamp(y / r, -1, 1)) / Math.PI * H)); f[v * W + u] = Math.max(f[v * W + u], r); }
    for (let k = 0; k < 12; k++) { const g = f.slice(); let hole = false; for (let v = 0; v < H; v++) for (let u = 0; u < W; u++) if (!g[v * W + u]) { let s = 0, c = 0; for (const [a, b] of [[1, 0], [-1, 0], [0, 1], [0, -1]]) { const q = g[clamp(v + b, 0, H - 1) * W + (u + a + W) % W]; if (q) { s += q; c++; } } if (c) f[v * W + u] = s / c; else hole = true; } if (!hole) break; } this.f = f; }
  // Triangles by the place they are seen at from the middle, to ask for the ground itself.
  bin(m) {
    const { W, H } = this, { p, ix } = m, n = p.length / 4, u = new Float32Array(n), v = new Float32Array(n), bins = this.bins = Array.from({ length: W * H }, () => []);
    for (let i = 0; i < n; i++) { const x = p[i * 4], y = p[i * 4 + 1], z = p[i * 4 + 2]; u[i] = (Math.atan2(-z, x) / TAU + .5) * W; v[i] = Math.acos(clamp(y / Math.hypot(x, y, z), -1, 1)) / Math.PI * H; }
    for (let t = 0; t < ix.length; t += 3) { const k = [ix[t], ix[t + 1], ix[t + 2]], a = k.map(i => u[i]), b = k.map(i => v[i]); let u0 = Math.min(...a), u1 = Math.max(...a); const v0 = Math.min(...b) - .15, v1 = Math.max(...b) + .15; if (u1 - u0 > W / 2) { const c = a.map(x => x < W / 2 ? x + W : x); u0 = Math.min(...c); u1 = Math.max(...c); } if (v0 < 1.5 || v1 > H - 1.5) { u0 = 0; u1 = W - .3; }
      for (let y = Math.max(0, Math.floor(v0)); y <= Math.min(H - 1, Math.floor(v1)); y++) for (let x = Math.floor(u0 - .15); x <= Math.min(Math.floor(u0 - .15) + W - 1, Math.floor(u1 + .15)); x++) bins[y * W + (x + W) % W].push(t); }
  }
  // The ground in a direction: how far it is from the middle, and its triangle.
  hit(d) {
    const { p, ix } = this.mesh, W = this.W, H = this.H, list = this.bins[Math.min(H - 1, Math.floor(Math.acos(clamp(d[1], -1, 1)) / Math.PI * H)) * W + Math.floor((Math.atan2(-d[2], d[0]) / TAU + .5) * W) % W]; let best = null;
    for (const t of list) { const a = ix[t] * 4, b = ix[t + 1] * 4, c = ix[t + 2] * 4, ax = p[a], ay = p[a + 1], az = p[a + 2], ux = p[b] - ax, uy = p[b + 1] - ay, uz = p[b + 2] - az, vx = p[c] - ax, vy = p[c + 1] - ay, vz = p[c + 2] - az, hx = d[1] * vz - d[2] * vy, hy = d[2] * vx - d[0] * vz, hz = d[0] * vy - d[1] * vx, q = ux * hx + uy * hy + uz * hz; if (Math.abs(q) < 1e-14) continue;
      const f = 1 / q, e1 = -(ax * hx + ay * hy + az * hz) * f; if (e1 < -1e-6 || e1 > 1 + 1e-6) continue; const qx = -(ay * uz - az * uy), qy = -(az * ux - ax * uz), qz = -(ax * uy - ay * ux), e2 = (d[0] * qx + d[1] * qy + d[2] * qz) * f; if (e2 < -1e-6 || e1 + e2 > 1 + 1e-6) continue; const l = (vx * qx + vy * qy + vz * qz) * f; if (l > 0 && (!best || l > best.l)) best = { l, t, e1, e2 }; }
    return best;
  }
  // Coming down, the camera leaves the outermost radius for the ground and the stones on it.
  ground(d) { const far = this.outer(d), k = this.cam && !this.orbit ? smooth(.16, .03, this.cam.dist) : 0; if (!k || !this.bins) return far; const h = this.hit(d); return mix(far, h ? h.l : far, k); }
  outer(d) { if (!this.f) return 1; const W = this.W, H = this.H, x = (Math.atan2(-d[2], d[0]) / TAU + .5) * W - .5, y = Math.acos(clamp(d[1], -1, 1)) / Math.PI * H - .5, i = Math.floor(x), j = Math.floor(y), a = x - i, b = y - j, g = (u, v) => this.f[clamp(v, 0, H - 1) * W + (u + W) % W]; return mix(mix(g(i, j), g(i + 1, j), a), mix(g(i, j + 1), g(i + 1, j + 1), a), b); }
  focus(d) { return mix(this.ground(d), 1, smooth(.35, 1.5, this.cam.dist)); }
  get min() { return Math.min(.02, .04 / this.R); }
  // Near the ground the camera stands on the slope under it, not on a line from the middle: a comet has walls that a line grazes.
  setup() {
    super.setup(); const c = this.cam, k = this.orbit ? 0 : smooth(.16, .03, c.dist), h = k && this.bins && this.hit(c.dir); if (!h) { this.lift = this.goal = 0; return; }
    const a = this.axes, up = unit(this.upright(h).map((x, i) => mix(c.dir[i], x, k))), g = this.focus(c.dir), goal = this.close ? this.over(c.dir.map(x => x * g), up) : 0; this.lift = mix(this.lift || 0, goal, this.o.manual ? 1 : .15); this.goal = goal;
    const base = c.dir.map((x, i) => x * g + up[i] * this.lift), e = Math.abs(up[1]) > .9999 ? [0, 0, 1] : unit(cross([0, 1, 0], up)), n = cross(up, e), fwd = n.map((x, i) => x * Math.cos(c.head) + e[i] * Math.sin(c.head)), back = up.map((x, i) => x * Math.cos(c.tilt) - fwd[i] * Math.sin(c.tilt)); let eye = base.map((x, i) => x + back[i] * c.dist);
    const least = Math.min(c.dist * .12, 3 / this.R), t = this.over(eye, up); if (t > -least) eye = eye.map((x, i) => x + up[i] * (t + least)); this.altitude = Math.min(this.altitude, Math.max(least, -t) * this.R); if (t > -9) this.altitude = Math.max(least, -t) * this.R;
    this.eye = eye; a.z = unit(eye.map((x, i) => x - base[i])); a.x = unit(cross(c.tilt < .001 ? fwd : up, a.z)); a.y = cross(a.z, a.x);
  }
  upright(h) { const { N, ix } = this.mesh, w = [1 - h.e1 - h.e2, h.e1, h.e2]; return unit([0, 1, 2].map(x => w.reduce((S, y, t) => S + N[ix[h.t + t] * 3 + x] * y, 0))); }
  round(d) { const W = this.W, H = this.H, u = Math.floor((Math.atan2(-d[2], d[0]) / TAU + .5) * W), v = Math.floor(Math.acos(clamp(d[1], -1, 1)) / Math.PI * H), seen = new Set(); for (let y = Math.max(0, v - 1); y <= Math.min(H - 1, v + 1); y++) for (let x = u - 1; x <= u + 1; x++) for (const t of this.bins[y * W + (x + W) % W]) seen.add(t); return seen; }
  // How far the ground or the top of a stone lies above a point, along up; far below when there is none.
  over(o, up) {
    const { p, ix } = this.mesh; let best = -99, lim = this.cam.dist * 3;
    for (const t of this.round(unit(o))) { const a = ix[t] * 4, b = ix[t + 1] * 4, c = ix[t + 2] * 4, A = [p[a] - o[0], p[a + 1] - o[1], p[a + 2] - o[2]], U = [p[b] - p[a], p[b + 1] - p[a + 1], p[b + 2] - p[a + 2]], V = [p[c] - p[a], p[c + 1] - p[a + 1], p[c + 2] - p[a + 2]], n = cross(U, V), q = dot(n, up); if (q <= 1e-12) continue; const l = dot(A, n) / q; if (l > lim || l < best) continue; const P = up.map((x, i) => x * l - A[i]), f = 1 / dot(n, n), e1 = dot(cross(P, V), n) * f, e2 = dot(cross(U, P), n) * f; if (e1 > -1e-6 && e2 > -1e-6 && e1 + e2 < 1 + 1e-6) best = l; }
    if (this.close) for (const l of [this.rocks, this.small]) for (const s of l) { const x = s[0] - o[0], y = s[1] - o[1], z = s[2] - o[2], b = x * up[0] + y * up[1] + z * up[2], r = s[3] * 1.05, q = r * r - (x * x + y * y + z * z - b * b); if (q > 0 && b < lim) best = Math.max(best, b + Math.sqrt(q)); }
    return best;
  }
  /* ----- close up ----- */
  async patches() {
    if (this.asked) return; this.asked = true; const gl = this.gl, base = this.o.ground || HERE + "../atlas/ground/", size = this.mobile ? 512 : 1024;
    try {
      const [table, ...pics] = await Promise.all([fetch(base + "ground.json").then(r => r.json()), ...PATCHES.flatMap(n => ["shape", "tone"].map(async k => createImageBitmap(await (await fetch(base + n + "_" + k + ".webp")).blob(), { colorSpaceConversion: "none", premultiplyAlpha: "none", resizeWidth: size, resizeHeight: size, resizeQuality: "high" })))]); if (this.dead) return;
      const t = gl.createTexture(), A = gl.TEXTURE_2D_ARRAY; gl.bindTexture(A, t); gl.texStorage3D(A, Math.log2(size) - 1, gl.RGBA8, size, size, pics.length); pics.forEach((p, i) => { gl.texSubImage3D(A, 0, 0, 0, i, size, size, 1, gl.RGBA, gl.UNSIGNED_BYTE, p); p.close(); }); gl.generateMipmap(A); gl.texParameteri(A, gl.TEXTURE_MIN_FILTER, gl.LINEAR_MIPMAP_LINEAR); if (this.aniso) gl.texParameterf(A, this.aniso.TEXTURE_MAX_ANISOTROPY_EXT, this.mobile ? 4 : 8);
      this.side = PATCHES.flatMap(n => [table[n].side, table[n].sky]); this.patch = t; this.since = this.time; this.wake();
    } catch (e) { console.warn("rock.js: no patches of the ground:", e.message); }
  }
  // Stones of the lattice round the eye, from 15 m or the smallest boulder of the body down to 2 cm.
  sow() {
    const key = [...this.eye, ...this.axes.z, this.h].join(); if (key === this.sown && !this.owing) return; this.sown = key;
    const R = this.R, e = this.eye, d = unit(e), s = this.v.stones, px = 2 * this.axes.th / this.h, many = this.v.macro === undefined ? clamp((s ? s.count / 16000 : .25) * (this.v.grit || .5) * 1.1, .12, .6) : this.v.macro, big = Math.min(15, s ? s.min * R : 15), out = this.small = [], cut = px * (this.mobile ? 3.2 : 2), alt = this.altitude / R; let room = this.o.manual ? 1e9 : 1500; if (this.cells.size > 250000) this.cells.clear();
    let f = 0, m = -9; FACES.forEach((F, i) => { const x = dot(F[0], d); if (x > m) { m = x; f = i; } }); const F = FACES[f], a = dot(d, F[1]) / m, b = dot(d, F[2]) / m, l = Math.hypot(1, a, b), near = len(e), z = this.axes.z;   // a lattice on the face of a cube, the same from every place
    for (let k = 0, c = big / .2; c > .1; k++, c /= 2) { const step = c / R, reach = Math.min(.2 * step / cut, 26 * step); if (alt <= reach) this.ring(out, f, F, a, b, k, step, reach, Math.ceil(reach / step * l * l / near) + 1, many, z, () => room-- > 0); }
    this.owing = room < 0;
  }
  ring(out, f, F, a, b, k, c, reach, n, many, z, may) {
    const e = this.eye, i0 = Math.floor(a / c), j0 = Math.floor(b / c), v = this.axes, wide = Math.hypot(v.th * v.asp * (1 + Math.abs(v.ox)), v.th * (1 + Math.abs(v.oy))) * 1.1, far = (reach + 2 * c) * (reach + 2 * c) * (1 + a * a + b * b) / dot(e, e), high = Math.min(1.07, (len(e) + reach + 2 * c) ** 2);
    for (let j = j0 - n; j <= j0 + n; j++) { const y = (j + .5) * c - b, A = 1 + b * b, B = a * b * y, q = B * B - A * (y * y * (1 + a * a) - far * (1 + a * a + b * b) * 1.5); if (q < 0) continue; for (let i = i0 + Math.floor((B - Math.sqrt(q)) / A / c) - 1, to = i0 + Math.ceil((B + Math.sqrt(q)) / A / c) + 1; i <= to; i++) {
      const u0 = (i + .5) * c - a, v0 = (j + .5) * c - b, w0 = a * v0 - b * u0, L = 1 + (a + u0) * (a + u0) + (b + v0) * (b + v0); if (u0 * u0 + v0 * v0 + w0 * w0 > far * L) continue;
      let h = Math.imul(i, 0x85EBCA77) ^ Math.imul(j, 0xC2B2AE3D) ^ Math.imul(f * 97 + k + 1, 0x27D4EB2F); const rnd = () => { h = Math.imul(h ^ h >>> 15, 0x2c1b3c6d) + 0x6D2B79F5 | 0; let t = Math.imul(h ^ h >>> 12, 0x297a2d39); t ^= t >>> 15; return (t >>> 0) / 4294967296; }, keep = rnd() * L * Math.sqrt(L), much = Math.min(.95, many * 1.9); if (keep > much * high) continue;   // as many on a square metre everywhere, whatever the size of the cell there
      const id = f + k * 6 + 120 * (i + 3e6 + 6e6 * (j + 3e6)); let q = this.cells.get(id);
      if (q === undefined) { if (!may()) return; const u = (i + rnd()) * c, v = (j + rnd()) * c, D = unit(F[0].map((x, w) => x + F[1][w] * u + F[2][w] * v)), g = this.hit(D); if (!g || keep > much * g.l * g.l) q = null; else {
          const o = this.upright(g), r = c * .2 * Math.pow(mix(.16, 1, rnd()), .8) * .9, sink = mix(-.1, .5, rnd()), A = rnd() * TAU, B = rnd() * TAU, C = rnd(); q = [...D.map((x, w) => x * g.l + o[w] * r * sink), r, Math.sqrt(1 - C) * Math.sin(A), Math.sqrt(1 - C) * Math.cos(A), Math.sqrt(C) * Math.sin(B), Math.sqrt(C) * Math.cos(B), ...o, Math.floor(rnd() * 64)]; }
        this.cells.set(id, q); }
      if (!q) continue; const x = q[0] - e[0], y = q[1] - e[1], w = q[2] - e[2], d = Math.hypot(x, y, w), lim = reach * q[3] / (c * .2); if (d > lim) continue; const deep = -(x * z[0] + y * z[1] + w * z[2]); if (deep < -q[3] * 6 || Math.sqrt(Math.max(0, d * d - deep * deep)) > wide * Math.max(deep, 0) + q[3] * 8) continue; const grow = smooth(1, .7, d / lim); if (grow < .05) continue; const s = grow === 1 ? q : q.slice(); s[3] = q[3] * grow; out.push(s); } }
  }
  // The triangles underfoot, cut until none is much larger than its distance; places from the eye.
  cut() {
    const { p, N, ix } = this.mesh, e = this.eye, out = [], low = this.altitude / this.R;
    const vert = i => [p[i * 4] - e[0], p[i * 4 + 1] - e[1], p[i * 4 + 2] - e[2], p[i * 4 + 3], N[i * 3], N[i * 3 + 1], N[i * 3 + 2]], gap = (a, b) => Math.hypot(a[0] - b[0], a[1] - b[1], a[2] - b[2]), half = (a, b) => a.map((x, i) => (x + b[i]) / 2);
    const cutting = (a, b, c, n) => { const ab = gap(a, b), bc = gap(b, c), ca = gap(c, a), m = Math.max(ab, bc, ca), away = Math.hypot((a[0] + b[0] + c[0]) / 3, (a[1] + b[1] + c[1]) / 3, (a[2] + b[2] + c[2]) / 3) - m * .6; if (n > 44 || m < Math.max(low, away) * 1.2) { out.push(...a, ...b, ...c); return; } if (m === ab) { const h = half(a, b); cutting(a, h, c, n + 1); cutting(h, b, c, n + 1); } else if (m === bc) { const h = half(b, c); cutting(a, b, h, n + 1); cutting(a, h, c, n + 1); } else { const h = half(c, a); cutting(a, b, h, n + 1); cutting(h, b, c, n + 1); } };
    for (const t of this.round(unit(e))) cutting(vert(ix[t]), vert(ix[t + 1]), vert(ix[t + 2]), 0);
    const gl = this.gl; if (!this.foot) { this.foot = { vao: gl.createVertexArray(), b: gl.createBuffer() }; gl.bindVertexArray(this.foot.vao); gl.bindBuffer(gl.ARRAY_BUFFER, this.foot.b); gl.enableVertexAttribArray(0); gl.enableVertexAttribArray(1); gl.vertexAttribPointer(0, 4, gl.FLOAT, false, 28, 0); gl.vertexAttribPointer(1, 3, gl.FLOAT, false, 28, 16); } gl.bindBuffer(gl.ARRAY_BUFFER, this.foot.b); gl.bufferData(gl.ARRAY_BUFFER, new Float32Array(out), gl.STREAM_DRAW); this.foot.n = out.length / 7;
  }
  home() { super.home(); const at = this.v.from || [8, 0], a = (at[0] + 14) * Math.PI / 180, o = (at[1] + 50) * Math.PI / 180; if (!this.v.sun) this.sun = [Math.cos(a) * Math.cos(o), Math.sin(a), -Math.cos(a) * Math.sin(o)]; this.wake(); }
  // A place to look at is shown by day: no body here has a known hour.
  go(o) { super.go(o); if (o.hour === undefined && !o.sun) { const h = this.bins && this.hit(this.cam.dir), up = h ? this.upright(h) : this.cam.dir; if (dot(this.sun, up) < .5) this.sun = unit(cross([0, 1, 0], up).map((x, i) => x * -.62 + up[i] * .72 + (i === 1 ? .22 : 0))); } return this; }
  // Boulders: the same ones every time; the sizes follow the measured rule, many small ones for every large one.
  scatter(m) {
    const s = this.v.stones, out = this.rocks = []; if (!s) return; let h = 7; for (const c of this.body.id) h = Math.imul(h ^ c.charCodeAt(0), 16777619); const rnd = () => { h = Math.imul(h ^ h >>> 15, 0x2c1b3c6d) + 0x6D2B79F5 | 0; let t = Math.imul(h ^ h >>> 12, 0x297a2d39); t ^= t >>> 15; return (t >>> 0) / 4294967296; };
    const { p, N, ix } = m, n = ix.length / 3, sum = new Float64Array(n); let S = 0; for (let i = 0; i < n; i++) { const a = ix[i * 3] * 4, b = ix[i * 3 + 1] * 4, c = ix[i * 3 + 2] * 4, x = [p[b] - p[a], p[b + 1] - p[a + 1], p[b + 2] - p[a + 2]], y = [p[c] - p[a], p[c + 1] - p[a + 1], p[c + 2] - p[a + 2]], low = 1 - len([p[a], p[a + 1], p[a + 2]]); S += len(cross(x, y)) * Math.max(.1, 1 + (s.low || 0) * low); sum[i] = S; }
    const count = this.mobile ? s.count >> 1 : s.count; for (let i = 0; i < count; i++) {
      const r = Math.min(s.max, s.min * Math.pow((i + .5) / s.count, -1 / (s.rule || 2.6))), w = rnd() * S; let lo = 0, hi = n - 1; while (lo < hi) { const k = lo + hi >> 1; if (sum[k] < w) lo = k + 1; else hi = k; } let u = rnd(), v = rnd(); if (u + v > 1) { u = 1 - u; v = 1 - v; } const e = [1 - u - v, u, v], at = [0, 0, 0], up = [0, 0, 0]; for (let k = 0; k < 3; k++) { const j = ix[lo * 3 + k]; for (let c = 0; c < 3; c++) { at[c] += p[j * 4 + c] * e[k]; up[c] += N[j * 3 + c] * e[k]; } }
      const o = unit(up), sink = mix(-.1, .45, rnd()), a = rnd() * TAU, b = rnd() * TAU, c = rnd(), q = [Math.sqrt(1 - c) * Math.sin(a), Math.sqrt(1 - c) * Math.cos(a), Math.sqrt(c) * Math.sin(b), Math.sqrt(c) * Math.cos(b)]; out.push([...at.map((x, k) => x + o[k] * r * sink), r, ...q, ...o, 0]); }
  }
  // Which boulders are worth drawing: large enough on the screen, on this side and near the view.
  gather(full) {
    const a = this.axes, e = this.eye, px = 2 * a.th / this.h, lists = this.kit.map(() => []), wide = Math.hypot(a.th * a.asp * (1 + Math.abs(a.ox)), a.th * (1 + Math.abs(a.oy))) * 1.15;
    for (let i = 0; i < this.rocks.length; i++) { const s = this.rocks[i], x = s[0] - e[0], y = s[1] - e[1], z = s[2] - e[2], d = Math.hypot(x, y, z), r = s[3]; if (r / d < px * .9) { if (d < this.cam.dist * 1.2 && r / this.cam.dist < px * .5) break; continue; } if (-(x * s[8] + y * s[9] + z * s[10]) < -.25 * d) continue; const w = -(x * a.z[0] + y * a.z[1] + z * a.z[2]); if (w < -r * 4 || Math.sqrt(Math.max(0, d * d - w * w)) > wide * Math.max(w, 0) + r * 8) continue; lists[i % lists.length].push(s); }
    for (const s of this.small) lists[s[11] % lists.length].push(s);
    const gl = this.gl; this.kit.forEach((k, i) => { const l = lists[i], b = new Float32Array(l.length * 12); l.forEach((s, j) => { b.set(s, j * 12); for (let c = 0; c < 3; c++) b[j * 12 + c] = s[c] - e[c]; }); k.n = l.length; if (l.length) { gl.bindBuffer(gl.ARRAY_BUFFER, k.buffers[3]); gl.bufferData(gl.ARRAY_BUFFER, b, gl.STREAM_DRAW); } });
  }
  meshes(u, foot) { const gl = this.gl; gl.uniform1f(u.uStone, 0); gl.bindVertexArray(this.mesh.vao); gl.vertexAttrib4f(2, 0, 0, 0, 0); if (foot) { gl.enable(gl.POLYGON_OFFSET_FILL); gl.polygonOffset(1, 6); } gl.drawElements(gl.TRIANGLES, this.mesh.count, gl.UNSIGNED_SHORT, 0); if (foot) { gl.disable(gl.POLYGON_OFFSET_FILL); gl.uniform1f(u.uStone, -1); gl.bindVertexArray(this.foot.vao); gl.drawArrays(gl.TRIANGLES, 0, this.foot.n); } gl.uniform1f(u.uStone, 1); for (const k of this.kit) if (k.n) { gl.bindVertexArray(k.vao); gl.drawElementsInstanced(gl.TRIANGLES, k.count, gl.UNSIGNED_SHORT, 0, k.n); } }
  target() {
    const gl = this.gl; if (!this.shadows) this.shadows = [0, 1].map(() => { const t = gl.createTexture(), f = gl.createFramebuffer(); gl.bindTexture(gl.TEXTURE_2D, t); gl.texStorage2D(gl.TEXTURE_2D, 1, gl.DEPTH_COMPONENT24, 2048, 2048); for (const [k, v] of [[gl.TEXTURE_COMPARE_MODE, gl.COMPARE_REF_TO_TEXTURE], [gl.TEXTURE_COMPARE_FUNC, gl.LEQUAL], [gl.TEXTURE_MIN_FILTER, gl.LINEAR], [gl.TEXTURE_MAG_FILTER, gl.LINEAR], [gl.TEXTURE_WRAP_S, gl.CLAMP_TO_EDGE], [gl.TEXTURE_WRAP_T, gl.CLAMP_TO_EDGE]]) gl.texParameteri(gl.TEXTURE_2D, k, v); gl.bindFramebuffer(gl.FRAMEBUFFER, f); gl.framebufferTexture2D(gl.FRAMEBUFFER, gl.DEPTH_ATTACHMENT, gl.TEXTURE_2D, t, 0); gl.drawBuffers([gl.NONE]); return { t, f }; });
    if (this.tw === this.w && this.thh === this.h) return; this.tw = this.w; this.thh = this.h; const q = this.t = this.t || { ms: gl.createFramebuffer(), one: gl.createFramebuffer(), c: gl.createRenderbuffer(), d: gl.createRenderbuffer() }, n = Math.min(4, gl.getParameter(gl.MAX_SAMPLES)); if (q.x) gl.deleteTexture(q.x); q.x = gl.createTexture();
    gl.bindRenderbuffer(gl.RENDERBUFFER, q.c); gl.renderbufferStorageMultisample(gl.RENDERBUFFER, n, gl.RGBA8, this.w, this.h); gl.bindRenderbuffer(gl.RENDERBUFFER, q.d); gl.renderbufferStorageMultisample(gl.RENDERBUFFER, n, gl.DEPTH_COMPONENT24, this.w, this.h); gl.bindFramebuffer(gl.FRAMEBUFFER, q.ms); gl.framebufferRenderbuffer(gl.FRAMEBUFFER, gl.COLOR_ATTACHMENT0, gl.RENDERBUFFER, q.c); gl.framebufferRenderbuffer(gl.FRAMEBUFFER, gl.DEPTH_ATTACHMENT, gl.RENDERBUFFER, q.d);
    gl.bindTexture(gl.TEXTURE_2D, q.x); gl.texStorage2D(gl.TEXTURE_2D, 1, gl.RGBA8, this.w, this.h); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, gl.NEAREST); gl.bindFramebuffer(gl.FRAMEBUFFER, q.one); gl.framebufferTexture2D(gl.FRAMEBUFFER, gl.COLOR_ATTACHMENT0, gl.TEXTURE_2D, q.x, 0);
  }
  draw() {
    const gl = this.gl, v = this.v, a = this.axes, e = this.eye, S = this.sun, sx = unit(cross(Math.abs(S[1]) > .99 ? [1, 0, 0] : [0, 1, 0], S)), sy = cross(S, sx); this.target(); const low = !this.orbit && this.cam.dist * this.R < 400 && this.altitude < 1000; if (low) this.patches(); this.close = low && !!this.patch; this.busy = Math.abs((this.lift || 0) - (this.goal || 0)) > this.cam.dist * .001; if (this.close) { this.sow(); if (this.owing) this.busy = true; this.cut(); } else { this.small = []; this.sown = null; }
    const macro = this.close ? (this.o.manual ? 1 : clamp((this.time - this.since) / .8, 0, 1)) * smooth(400, 250, this.cam.dist * this.R) : 0; if (macro > 0 && this.time - this.since < .8) this.busy = true; this.gather(); const eyeF = e.map(Math.fround), eyeL = e.map((x, i) => x - eyeF[i]);
    const set = q => { const u = q.u, f = (n, ...x) => u[n] && gl["uniform" + x.length + "f"](u[n], ...x); gl.useProgram(q.p); f("uEye", ...eyeF); f("uEyeL", ...eyeL); f("uX", ...a.x); f("uY", ...a.y); f("uZ", ...a.z); f("uSun", ...S); f("uSX", ...sx); f("uSY", ...sy); f("uLens", a.th * a.asp, a.th, a.ox, a.oy); f("uPix", 2 * a.th / this.h); f("uSunR", this.sunR); f("uBack", this.o.back === undefined ? -1 : this.o.back); f("uFlat", 1); return f; };
    // Two shadow maps: of the whole body, and of the ground in view when the camera is low.
    gl.disable(gl.BLEND); gl.enable(gl.DEPTH_TEST); gl.viewport(0, 0, 2048, 2048); const dq = this.program("depth", DEPTH_F, DEPTH_V); let near = [0, 0, 0, 0];
    if (this.cam.dist < .6) { const size = Math.pow(2, Math.ceil(Math.log2(clamp(this.cam.dist * 1.5, .3 / this.R, .7)) * 2) / 2), g = this.ground(this.cam.dir), c = this.cam.dir.map(x => x * g), k = 2 * size / 2048, X = Math.round(dot(c, sx) / k) * k, Y = Math.round(dot(c, sy) / k) * k; near = [0, 1, 2].map(i => sx[i] * X + sy[i] * Y + S[i] * dot(c, S) - e[i]).concat(size); }
    const deep = Math.min(1.25, near[3] * 4), whole = [-e[0], -e[1], -e[2], 1.03];
    for (const [i, c] of [[0, near], [1, whole]]) { if (!c[3]) continue; if (i && this.cast && dot(this.cast, S) > .9999999) continue; gl.bindFramebuffer(gl.FRAMEBUFFER, this.shadows[i].f); gl.clear(gl.DEPTH_BUFFER_BIT); const h = set(dq); h("uCast", ...c); h("uDeep", i ? 1.25 : deep); this.meshes(dq.u); if (i) this.cast = S.slice(); }
    gl.bindFramebuffer(gl.FRAMEBUFFER, this.t.ms); gl.viewport(0, 0, this.w, this.h); gl.clear(gl.DEPTH_BUFFER_BIT); gl.disable(gl.DEPTH_TEST); gl.bindVertexArray(this.vao); set(this.program("sky", HEAD + SKY)); gl.drawArrays(gl.TRIANGLES, 0, 3); gl.enable(gl.DEPTH_TEST);
    const q = this.program("body", HEAD.replace("in vec2 vP;", "").replace(/vec3 ray\(\)\{.*\n/, "") + BODY_F, BODY_V), f = set(q), t = (n, i, x) => { gl.activeTexture(gl.TEXTURE0 + i); gl.bindTexture(gl.TEXTURE_2D, x); gl.uniform1i(q.u[n], i); }, dist = this.cam.dist;
    this.beam(f); f("uClip", clamp(dist * .08, .01 / this.R, .5), len(e) + 1.1); t("uMap", 0, this.map || this.black); t("uNorm", 1, this.norm || this.black); t("uNear", 2, this.shadows[0].t); t("uFar", 3, this.shadows[1].t); f("uHasMap", this.map ? 1 : 0); f("uHasNorm", this.norm ? 1 : 0); f("uFlatCol", ...(v.color || [.3, .3, .3])); f("uCast", ...near); f("uCastF", ...whole); f("uDeep", deep || 1); f("uMacro", this.R, macro); gl.activeTexture(gl.TEXTURE4); gl.bindTexture(gl.TEXTURE_2D_ARRAY, this.patch || null); gl.uniform1i(q.u.uPatch, 4); if (this.side) gl.uniform2fv(q.u.uSide, this.side); f("uRub", clamp((v.grit || .5) * .8 - .05, .1, .8)); { const lb = new Int32Array(9), lf = new Float32Array(9); STEPS.forEach((c, l) => e.forEach((x, i) => { const y = x * this.R / c, b = Math.floor(y); lb[l * 3 + i] = b | 0; lf[l * 3 + i] = y - b; })); gl.uniform3iv(q.u.uLb, lb); gl.uniform3fv(q.u.uLf, lf); } f("uGain", v.gain || 1.25); f("uStart", v.start || .12); f("uLook", v.craters === undefined ? .8 : v.craters, v.grit === undefined ? .5 : v.grit, v.spots === undefined ? .10 : v.spots, 0); f("uSeed", this.body.id.length * 131 + this.body.id.charCodeAt(0));
    this.meshes(q.u, this.close); gl.bindFramebuffer(gl.READ_FRAMEBUFFER, this.t.ms); gl.bindFramebuffer(gl.DRAW_FRAMEBUFFER, this.t.one); gl.blitFramebuffer(0, 0, this.w, this.h, 0, 0, this.w, this.h, gl.COLOR_BUFFER_BIT, gl.NEAREST);
    gl.bindFramebuffer(gl.FRAMEBUFFER, null); gl.disable(gl.DEPTH_TEST); gl.bindVertexArray(this.vao); const c = this.program("copy", COPY); gl.useProgram(c.p); gl.activeTexture(gl.TEXTURE0); gl.bindTexture(gl.TEXTURE_2D, this.t.x); gl.uniform1i(c.u.uMap, 0); gl.drawArrays(gl.TRIANGLES, 0, 3);
  }
  // Where a ray meets the ground: steps along it until it is below the outermost radius.
  pick(px, py) { const a = this.axes, r = this.canvas.getBoundingClientRect(), x = ((px - r.left) / r.width * 2 - 1 - a.ox) * a.th * a.asp, y = (1 - (py - r.top) / r.height * 2 - a.oy) * a.th, d = unit([0, 1, 2].map(i => a.x[i] * x + a.y[i] * y - a.z[i])), e = this.eye, b = dot(e, d), q = b * b - dot(e, e) + 1; if (q < 0) return null; const t0 = Math.max(0, -b - Math.sqrt(q)), t1 = -b + Math.sqrt(q); for (let i = 0; i <= 160; i++) { const p = e.map((v, k) => v + d[k] * (t0 + (t1 - t0) * i / 160)); if (len(p) < this.ground(unit(p))) return p; } return null; }
};
})();
