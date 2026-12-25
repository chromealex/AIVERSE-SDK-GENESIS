/* GENESIS: a spacecraft close up, over the planet it flies round. The planet is the usual view with its camera
 * carried by the craft; the craft (examples/solar/<id> from tools/solar/craft.py, skin.webp from tools/solar/skin.py) is drawn on
 * the layer of the orbits above it. Loaded by solar.js when a body of type "craft" is shown. */
"use strict";
window.GenesisProbe = ({ add, mul, dot, cross, len, unit, clamp, turnBy, RAD }) => {
const PLACE = `#version 300 es
precision highp float;layout(location=0)in vec3 aP;layout(location=1)in uvec4 aL;layout(location=2)in vec3 aN;layout(location=3)in vec2 aT;layout(location=4)in vec2 aS;layout(location=5)in vec3 aC;uniform mat3 uTurn;uniform mat4 uCast;`;
const VS = PLACE + `uniform vec3 uEye,uX,uY,uZ,uSun;uniform vec4 uLens;uniform vec2 uClip;uniform float uBias;out vec3 vP,vN,vC,vO,vM,vF;out vec2 vT,vS;flat out uint vL,vK;
void main(){vec3 p=uTurn*aP,r=p-uEye;float w=-dot(r,uZ);vP=r;vN=uTurn*aN;vO=aP;vM=aN;vT=aT/4096.;vS=aS;vF=pow(aC,vec3(2.2));vL=aL.x|(aL.y<<8)|(aL.z<<16);vK=aL.w;vC=(uCast*vec4(p+vN*(dot(vN,uSun)<0.?-uBias:uBias),1.)).xyz;gl_Position=vec4(dot(r,uX)/uLens.x+uLens.z*w,dot(r,uY)/uLens.y+uLens.w*w,(w*(uClip.y+uClip.x)-2.*uClip.x*uClip.y)/(uClip.y-uClip.x),w);}`;
const Lamp = window.GenesisLamp, TORCH = Lamp ? Lamp.GLSL : "const vec3 uTorch=vec3(0);float torchBeam(vec3 p){return 0.;}vec3 torchOn(vec3 p,vec3 n,vec3 a){return vec3(0);}";   // the searchlight of lamp.js
const HOLE = `uniform highp sampler2DArray uWide,uSmall;uniform int uFirst;vec4 paint(uint l,vec2 t){int i=int(l&255u);return i<uFirst?texture(uWide,vec3(t,i)):texture(uSmall,vec3(t,i-uFirst));}`;
const FS = `#version 300 es
precision highp float;precision highp int;precision highp sampler2DShadow;in vec3 vP,vN,vC,vO,vM,vF;in vec2 vT,vS;flat in uint vL,vK;uniform highp sampler2DArray uWideX,uWideY,uSmallX,uSmallY,uSkin;uniform sampler2D uDim;uniform sampler2DShadow uShade;uniform vec3 uSun,uUp,uGround;uniform float uLit,uDisc,uFill,uPix;uniform mat3 uTurn;out vec4 O;${HOLE}${TORCH}
float lit(){vec3 c=vC*.5+.5;float s=0.;for(int y=-1;y<=1;y++)for(int x=-1;x<=1;x++)s+=texture(uShade,vec3(c.xy+vec2(x,y)/2048.,c.z-.0006));return s/9.;}
vec2 bump(uint l,vec2 t){int i=int(l&255u);vec2 q=i<uFirst?vec2(texture(uWideX,vec3(t,i)).r,texture(uWideY,vec3(t,i)).r):vec2(texture(uSmallX,vec3(t,i-uFirst)).r,texture(uSmallY,vec3(t,i-uFirst)).r);return q*2.-1.004;}
// what a mirror sees: the planet, and in the shade a soft light that is not there, so that the form can be read
vec3 around(vec3 d,float r){float seen=smoothstep(.12+r*.5,-.12-r*.5,dot(d,uUp)+sqrt(max(1.-uDisc,0.))*.9)*step(.001,uDisc);vec3 k=normalize(vec3(.35,.8,.45)),g=normalize(vec3(.5,-.35,.79));float band=exp(-pow(dot(d,g)/(.16+r*.5),2.));vec3 f=vec3(.80,.90,1.10)*(.30+.9*pow(max(dot(d,k),0.),2.)+2.2*smoothstep(.80-r*.4,.98,dot(d,normalize(vec3(-.6,.35,.7))))+1.3*band*(1.-r*.6));return uGround*seen*.95+f*uFill;}
void main(){vec4 q=paint(vL,vT);if(q.a<.10)discard;vec3 v=normalize(-vP),n0=normalize(vN),n=n0;float side=gl_FrontFacing?1.:-1.;if(dot(n,v)*side<0.&&abs(dot(n,v))>.15)side=dot(n,v)<0.?-1.:1.;n*=side;n0=n;
  vec3 a=q.rgb*vF;float m=float((vL>>8)&255u)/255.,r=clamp(q.a*float((vL>>16)&255u)/255.*1.02,.05,1.),px=length(vP)*uPix;
  {vec2 b=bump(vL,vT),dx=dFdx(vT),dy=dFdy(vT);vec3 X=dFdx(vP),Y=dFdy(vP),c1=cross(Y,n),c2=cross(n,X),T=c1*dx.x+c2*dy.x,B=c1*dx.y+c2*dy.y;float k=inversesqrt(max(max(dot(T,T),dot(B,B)),1e-20));n=normalize(n+(T*b.x-B*b.y)*k*1.1);}
  float near=smoothstep(.02,.004,px);if(near>0.){vec3 w=abs(vM);bool x=w.x>w.y&&w.x>w.z,y=!x&&w.y>w.z;vec2 t=(x?vO.zy:y?vO.xz:vO.xy);vec3 A=x?vec3(0,0,1):vec3(1,0,0),B=y?vec3(0,0,1):vec3(0,1,0);float K=float(vK),z=vK==2u?.32:vK==1u?.45:vK==5u?1.6:.8;vec4 g=texture(uSkin,vec3(t/z,K));vec2 e=vK==4u?vec2(0):(g.rg*2.-1.004)*near;n=normalize(n+uTurn*(A*e.x+B*e.y)*1.2);n=dot(n,v)<.0?normalize(n-v*dot(n,v)*1.02):n;a*=mix(1.,g.b*2.,near);r=clamp(r*mix(1.,g.a*2.,near),.05,1.);}
  if(vK==5u){vec2 p=vO.xz;n=normalize(n+uTurn*vec3(cos(p.x*4.1+2.2*sin(p.y*1.9))+.5*cos(p.x*9.7-p.y*3.+1.7*sin(p.y*3.1)),0.,cos(p.y*3.3+2.*sin(p.x*1.6))+.5*cos(p.y*8.9+p.x*2.+1.5*sin(p.x*2.7)))*.014);}   // the slow waves of the shield
  m*=mix(1.,.4,smoothstep(.16,.45,r));   // rough metal of the hulls is anodised: it scatters light like paint
  float ao=mix(.25,1.,texture(uDim,vS).r),nv=max(dot(n,v),.02);vec3 f0=mix(vec3(.04),a,m),d=a*(1.-m);
  vec3 h=normalize(v+uSun);float nl=max(dot(n,uSun),0.),nh=max(dot(n,h),0.),q2=max(r*r,.012),D=q2*q2/(3.1416*pow(nh*nh*(q2*q2-1.)+1.,2.)),k=(r+1.)*(r+1.)/8.,G=.25/((nl*(1.-k)+k)*(nv*(1.-k)+k));vec3 F=f0+(1.-f0)*pow(1.-max(dot(h,v),0.),5.),Fa=f0+(max(vec3(1.-r),f0)-f0)*pow(1.-nv,5.);
  float s=dot(n0,uSun)>0.?lit()*uLit:0.;vec3 c=(d/3.1416+F*min(D*G,9.))*nl*s*3.6+(d+f0*r*r)*uFill*nv*ao*.7;
  c+=(d*(around(n,1.)*.55)+Fa*around(reflect(-v,n),r)*(1.-.35*r))*ao;
  if(uTorch.x>0.)c+=torchOn(vP,n,d)*mix(.5,1.,ao)+uTorch*torchBeam(vP)*Fa*mix(.10,.5,pow(nv,2./q2))*ao;
  c*=1.1;c=c*(2.51*c+.03)/(c*(2.43*c+.59)+.14);O=vec4(pow(clamp(c,0.,1.),vec3(1./2.2)),1.);}`;
const CAST_V = PLACE + `out vec2 vT;flat out uint vL;void main(){vT=aT/4096.;vL=aL.x;gl_Position=uCast*vec4(uTurn*aP,1.);}`, CAST_F = `#version 300 es
precision highp float;precision highp int;in vec2 vT;flat in uint vL;${HOLE}void main(){if(paint(vL,vT).a<.10)discard;}`;
const SKINS = 6, TALL = matchMedia("(pointer:coarse)").matches ? 2 : 1;               // a phone takes pictures of half the side
// The file of tools/solar/craft.py: byte planes of differences, packed by gzip.
async function unpack(url) {
  const r = await fetch(url); if (!r.ok) throw new Error(url + ": " + r.status); const b = new Uint8Array(await new Response(r.body.pipeThrough(new DecompressionStream("gzip"))).arrayBuffer()), h = new DataView(b.buffer), n = h.getUint32(0, true), two = h.getUint32(4, true) * 3, one = h.getUint32(8, true) * 3, size = h.getFloat32(12, true), v = new Uint8Array(n * 32), idx = new Uint32Array(two + one); let at = 16;
  for (let k = 0; k < 32; k++) for (let i = k, c = 0; i < v.length; i += 32) v[i] = c = c + b[at++] & 255; const m = idx.length; for (let i = 0, c = 0; i < m; i++) { const d = b[at + i] | b[at + m + i] << 8 | b[at + 2 * m + i] << 16 | b[at + 3 * m + i] << 24; c += d & 1 ? -(d >>> 1) - 1 : d >>> 1; idx[i] = c; } return { n, two, one, size, v, idx };
}
const breath = () => new Promise(r => setTimeout(r, 0)), bitmap = (src, ...a) => createImageBitmap(src, ...a, { colorSpaceConversion: "none", premultiplyAlpha: "none" }), picture = async url => { const r = await fetch(url); if (!r.ok) throw new Error(url + ": " + r.status); return bitmap(await r.blob()); };
const TURN = Math.PI * 2, around = (v, k, a) => { const c = Math.cos(a), s = Math.sin(a), d = dot(k, v) * (1 - c), x = cross(k, v); return [0, 1, 2].map(i => v[i] * c + x[i] * s + k[i] * d); };

return class Probe {
  // host: the Solar that owns the view; it gives the planet's view, the layer of the orbits and the options
  constructor(host) { this.host = host; this.o = host.o; this.anchor = { ...host.anchor }; this.canvas = host.over.canvas; this.meshes = {}; this.shift = 1; this.home0(); }
  async load(body, base) {
    this.body = body; this.v = body.view; if (this.meshes[body.id]) { this.mesh = this.meshes[body.id]; return; } const over = this.host.over, gl = over.gl, dir = base + body.id + "/", look = await (await fetch(dir + "look.json")).json(), kinds = [[look.wide, 1024], [look.small, 512]].map(([n, side]) => ({ n, side, per: (4096 / side) ** 2 })); let k = 0; for (const q of kinds) { q.first = k; k += Math.ceil(q.n / q.per); }
    const [raw, dim, skin, ...pics] = await Promise.all([unpack(dir + "model.bin"), picture(dir + "shade.webp"), this.skin ? null : picture(base + "skin.webp"), ...Array.from({ length: k }, (_, i) => picture(dir + `color-${i}.webp`)), ...Array.from({ length: k }, (_, i) => picture(dir + `normal-${i}.webp`))]);
    this.paint = over.shader("craft", FS, VS); this.cast = over.shader("cast", CAST_F, CAST_V); const vao = gl.createVertexArray(); gl.bindVertexArray(vao); gl.bindBuffer(gl.ARRAY_BUFFER, gl.createBuffer()); gl.bufferData(gl.ARRAY_BUFFER, raw.v, gl.STATIC_DRAW);
    [[3, gl.FLOAT, 0], [4, gl.UNSIGNED_BYTE, 12, 1], [3, gl.BYTE, 16], [2, gl.SHORT, 20, 2], [2, gl.UNSIGNED_SHORT, 24], [3, gl.UNSIGNED_BYTE, 28]].forEach(([n, t, at, as], i) => { gl.enableVertexAttribArray(i); if (as === 1) gl.vertexAttribIPointer(i, n, t, 32, at); else gl.vertexAttribPointer(i, n, t, !as, 32, at); }); gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER, gl.createBuffer()); gl.bufferData(gl.ELEMENT_ARRAY_BUFFER, raw.idx, gl.STATIC_DRAW); gl.bindVertexArray(null);
    // a picture at a time, with a breath between them: all at once would stop the page
    const an = gl.getExtension("EXT_texture_filter_anisotropic"), stack = (n, side, inner, sharp) => { const t = gl.createTexture(); gl.bindTexture(gl.TEXTURE_2D_ARRAY, t); gl.texStorage3D(gl.TEXTURE_2D_ARRAY, Math.log2(side) + 1, inner, side, side, Math.max(n, 1)); gl.texParameteri(gl.TEXTURE_2D_ARRAY, gl.TEXTURE_MIN_FILTER, gl.LINEAR_MIPMAP_LINEAR); if (an) gl.texParameterf(gl.TEXTURE_2D_ARRAY, an.TEXTURE_MAX_ANISOTROPY_EXT, sharp); return t; };
    const lay = (t, i, side, format, pic) => { gl.bindTexture(gl.TEXTURE_2D_ARRAY, t); gl.pixelStorei(gl.UNPACK_ALIGNMENT, 1); gl.pixelStorei(gl.UNPACK_COLORSPACE_CONVERSION_WEBGL, gl.NONE); gl.pixelStorei(gl.UNPACK_PREMULTIPLY_ALPHA_WEBGL, false); gl.texSubImage3D(gl.TEXTURE_2D_ARRAY, 0, 0, 0, i, side, side, 1, format, gl.UNSIGNED_BYTE, pic); pic.close(); }, ready = t => { gl.bindTexture(gl.TEXTURE_2D_ARRAY, t); gl.generateMipmap(gl.TEXTURE_2D_ARRAY); }, cut = (pic, x, y, a, b) => createImageBitmap(pic, x, y, a, a, { resizeWidth: b, resizeHeight: b, resizeQuality: "high", colorSpaceConversion: "none", premultiplyAlpha: "none" });
    const sets = []; for (const q of kinds) { const side = q.side / TALL, c = stack(q.n, side, gl.SRGB8_ALPHA8, 8), x = stack(q.n, side, gl.R8, 4), y = stack(q.n, side, gl.R8, 4), row = 4096 / q.side; for (let i = 0; i < q.n; i++) { const s = q.first + Math.floor(i / q.per), j = i % q.per, u = j % row * q.side, w = Math.floor(j / row) * q.side; lay(c, i, side, gl.RGBA, await cut(pics[s], u, w, q.side, side)); lay(x, i, side, gl.RED, await cut(pics[k + s], u, w, q.side, side)); lay(y, i, side, gl.RED, await cut(pics[k + s], 4096 + u, w, q.side, side)); await breath(); } for (const t of [c, x, y]) { ready(t); await breath(); } sets.push(c, x, y); }
    if (skin) { const t = stack(SKINS, 512, gl.RGBA8, 8); for (let i = 0; i < SKINS; i++) lay(t, i, 512, gl.RGBA, await cut(skin, 0, i * 512, 512, 512)); ready(t); this.skin = t; }
    const shade = gl.createTexture(); gl.bindTexture(gl.TEXTURE_2D, shade); gl.texImage2D(gl.TEXTURE_2D, 0, gl.R8, gl.RED, gl.UNSIGNED_BYTE, dim); gl.generateMipmap(gl.TEXTURE_2D); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, gl.LINEAR_MIPMAP_LINEAR); for (const p of [dim, skin, ...pics]) if (p) p.close();
    if (!this.shade) { const t = this.shade = gl.createTexture(); gl.bindTexture(gl.TEXTURE_2D, t); gl.texStorage2D(gl.TEXTURE_2D, 1, gl.DEPTH_COMPONENT24, 2048, 2048); for (const [k, v] of [[gl.TEXTURE_MIN_FILTER, gl.LINEAR], [gl.TEXTURE_MAG_FILTER, gl.LINEAR], [gl.TEXTURE_COMPARE_MODE, gl.COMPARE_REF_TO_TEXTURE], [gl.TEXTURE_COMPARE_FUNC, gl.LEQUAL], [gl.TEXTURE_WRAP_S, gl.CLAMP_TO_EDGE], [gl.TEXTURE_WRAP_T, gl.CLAMP_TO_EDGE]]) gl.texParameteri(gl.TEXTURE_2D, k, v); const f = this.shadeF = gl.createFramebuffer(); gl.bindFramebuffer(gl.FRAMEBUFFER, f); gl.framebufferTexture2D(gl.FRAMEBUFFER, gl.DEPTH_ATTACHMENT, gl.TEXTURE_2D, t, 0); gl.drawBuffers([gl.NONE]); gl.readBuffer(gl.NONE); gl.bindFramebuffer(gl.FRAMEBUFFER, null); }
    this.meshes[body.id] = { vao, size: raw.size, two: raw.two, one: raw.one, first: look.wide, sets, dim: shade }; if (this.body === body) this.mesh = this.meshes[body.id];
  }
  /* ----- camera: round the craft, in the frame of its flight ----- */
  home0() { this.yaw = null; this.pitch = .34; this.far = 3.4; this.dist = 3.4; this.orbit = true; this.shift = 1; this.speed = 0; this.at = [0, 0, 0]; this.trip = null; }
  // Back to the whole craft by the same way, not in a jump.
  home() { if (!this.mesh || this.yaw === null || this.orbit || len(this.at) < .01 && !this.trip) { this.home0(); this.wake(); } else this.rise(); }
  get R() { return this.mesh ? this.mesh.size : 10; }                                     // metres
  get altitude() { return this.dist * this.R; }
  // Where the craft is and how it stands: called before each frame of the planet.
  place() {
    const over = this.host.over, r = over.rows && over.rows.find(q => q.id === this.body.id); this.lost = !r; if (!this.mesh) return false; if (!r) { this.stand(); return false; } over.tick(0); const p = turnBy(over.spin(), over.at(r)), t0 = over.t; over.t = t0 + 1e-4; const q = turnBy(over.spin0 || over.spin(), over.at(r)); over.t = t0;
    const star = over.host.id === "sun", sun = star ? unit(mul(p, -1)) : over.sunlight() || [1, 0, 0]; let up = this.v.faces === "sun" ? sun : unit(p), go = add(q, p, -1); go = unit(add(go, up, -dot(go, up))); if (!isFinite(go[0])) go = unit(cross(up, [0, 1, 0]));
    const side = cross(go, up); this.turn = [...go, ...up, ...side]; this.p = p; this.sun = sun; this.up = unit(p); this.km = over.host.view.radiusKm || over.host.facts.radiusKm;
    const top = star || over.host.id === "jupiter" ? sun : unit(p), fore = unit(add(go, top, -dot(go, top))), left = cross(fore, top); if (this.yaw === null) { const f = this.v.from; this.pitch = f ? f[0] * RAD : .34; this.yaw = f && f[1] !== undefined ? f[1] * RAD : top === sun ? Math.atan2(dot(p, left), dot(p, fore)) + .3 : Math.atan2(dot(sun, left), dot(sun, fore)) + .8; }        // the camera starts on the lit side
    this.lit = star ? 1 : dot(p, sun) < 0 ? clamp((len(add(p, sun, -dot(p, sun))) - .992) / .012, 0, 1) : 1; this.disc = star ? 0 : 1 / dot(p, p); this.shine = star ? 0 : clamp(dot(this.up, sun) * 1.2 + .12, 0, 1); this.aim(fore, left, top); this.eye = add(p, mul(this.local, 1 / (this.km * 1000))); return true;
  }
  // Its orbit is not known now: the craft alone in sunlight, with no planet that would be a guess.
  stand() { const sun = unit([.55, .5, .67]), go = [1, 0, 0], up = this.v.faces === "sun" ? sun : [0, 1, 0], ahead = unit(add(go, up, -dot(go, up))), side = cross(ahead, up); this.turn = [...ahead, ...up, ...side]; this.sun = sun; this.up = [0, 1, 0]; this.p = null; this.lit = 1; this.disc = this.shine = 0; if (this.yaw === null) { const f = this.v.from; this.yaw = f && f[1] !== undefined ? f[1] * RAD : 2.3; if (f) this.pitch = f[0] * RAD; } this.aim(ahead, side, up); this.eye = [0, 0, 1e4]; }
  aim(fore, left, top) {
    const cp = Math.cos(this.pitch), b = add(add(mul(fore, cp * Math.cos(this.yaw)), left, cp * Math.sin(this.yaw)), top, Math.sin(this.pitch)), x = unit(cross(top, b)), y = cross(b, x); const T = this.turn, q = this.at; this.focus = [0, 1, 2].map(i => T[i] * q[0] + T[3 + i] * q[1] + T[6 + i] * q[2]); this.frame = [fore, left, top]; this.local = add(this.focus, b, this.dist * this.R);
    const w = this.canvas.clientWidth || 1, h = this.canvas.clientHeight || 1, k = this.shift += ((this.orbit || this.trip && this.trip.to.home ? 1 : 0) - this.shift) * .12, a = this.anchor; this.axes = { x, y, z: b, th: Math.tan(.31), asp: this.o.size ? this.o.size[0] / this.o.size[1] : w / h, ox: (a.x - .5) * 2 * k, oy: (.5 - a.y) * 2 * k }; if (this.orbit) this.dist = this.far = this.fit();
  }
  fit() { return 1.08 / Math.sin(Math.atan(Math.max(this.anchor.radius * 2 * Math.tan(.31), .02))); }
  draw(over) {
    if (!this.mesh || !this.axes) return; const gl = over.gl; if (this.lost) { gl.clearColor(0, 0, 0, 1); gl.clear(gl.COLOR_BUFFER_BIT); } const m = this.mesh, a = this.axes, W = over.canvas.width, H = over.canvas.height, s = this.sun, sx = unit(cross(Math.abs(s[1]) > .9 ? [1, 0, 0] : [0, 1, 0], s)), sy = cross(s, sx), d = this.dist * m.size, Z = m.size * 1.75, R = Math.min(Z, Math.max(d * 1.5, 3)), o = R < Z ? this.focus : [0, 0, 0];
    const cast = [0, 1, 2].flatMap(i => [sx[i] / R, sy[i] / R, -s[i] / Z, 0]).concat([-dot(sx, o) / R, -dot(sy, o) / R, 0, 1]), sets = m.sets, tex = (q, n, i, t, flat) => { gl.activeTexture(gl.TEXTURE0 + i); gl.bindTexture(flat ? gl.TEXTURE_2D : gl.TEXTURE_2D_ARRAY, t); gl.uniform1i(q.u[n], i); };
    const set = q => { gl.useProgram(q.p); const f = (n, ...x) => q.u[n] && gl["uniform" + x.length + "f"](q.u[n], ...x); gl.uniformMatrix4fv(q.u.uCast, false, cast); gl.uniformMatrix3fv(q.u.uTurn, false, this.turn); gl.uniform1i(q.u.uFirst, m.first); tex(q, "uWide", 0, sets[0]); tex(q, "uSmall", 1, sets[3]); return f; };
    gl.disable(gl.BLEND); gl.enable(gl.DEPTH_TEST); gl.depthMask(true); gl.bindVertexArray(m.vao);
    gl.bindFramebuffer(gl.FRAMEBUFFER, this.shadeF); gl.viewport(0, 0, 2048, 2048); gl.clear(gl.DEPTH_BUFFER_BIT); gl.enable(gl.POLYGON_OFFSET_FILL); gl.polygonOffset(1.5, 3); set(this.cast); gl.drawElements(gl.TRIANGLES, m.two + m.one, gl.UNSIGNED_INT, 0); gl.disable(gl.POLYGON_OFFSET_FILL);
    gl.bindFramebuffer(gl.FRAMEBUFFER, null); gl.viewport(0, 0, W, H); gl.clear(gl.DEPTH_BUFFER_BIT); const q = this.paint, f = set(q), away = len(this.local); f("uEye", ...this.local); f("uX", ...a.x); f("uY", ...a.y); f("uZ", ...a.z); f("uLens", a.th * a.asp, a.th, a.ox, a.oy); f("uClip", Math.max(Math.min(d, away) * .03, away - m.size * 2), away + m.size * 2); f("uBias", R * .0030); f("uPix", 2 * a.th / H); f("uSun", ...s); f("uUp", ...this.up); f("uGround", ...mul(this.v.ground || [.30, .36, .44], this.shine)); f("uLit", this.lit); f("uDisc", this.disc); f("uFill", Math.max(this.v.fill || .03, (.12 + .24 * clamp(.6 - 1.2 * dot(s, unit(add(this.local, this.focus, -1))), 0, 1)) * clamp((1.5 - this.dist) / .8, 0, 1)) + .13 * (1 - this.lit));
    tex(q, "uWideX", 2, sets[1]); tex(q, "uWideY", 3, sets[2]); tex(q, "uSmallX", 4, sets[4]); tex(q, "uSmallY", 5, sets[5]); tex(q, "uSkin", 6, this.skin); tex(q, "uDim", 7, m.dim, true); tex(q, "uShade", 8, this.shade, true);
    if (Lamp) { const t = Lamp.beam(this.lamp, a, 3.2, () => Math.max(away - m.size * .4, away * .4)); for (const k in t) f(k, ...t[k]); }
    // two faces back to back on one place would flicker: such a face is drawn from its own side only
    gl.drawElements(gl.TRIANGLES, m.two, gl.UNSIGNED_INT, 0); if (m.one) { gl.enable(gl.CULL_FACE); gl.drawElements(gl.TRIANGLES, m.one, gl.UNSIGNED_INT, m.two * 4); gl.disable(gl.CULL_FACE); }
    gl.activeTexture(gl.TEXTURE0); gl.bindVertexArray(null); gl.disable(gl.DEPTH_TEST);
  }
  /* ----- the same calls as the other views ----- */
  state() { const l = this.p ? unit(this.p) : [1, 0, 0]; return { lat: Math.asin(l[1]) / RAD, lon: Math.atan2(-l[2], l[0]) / RAD, distance: this.altitude, tilt: 90 - this.pitch / RAD, heading: this.yaw / RAD, altitude: this.altitude, orbit: this.orbit, shadow: this.lit < .5, lost: this.lost, heightKm: this.p ? (len(this.p) - 1) * this.km : NaN }; }
  layout(a) { Object.assign(this.anchor, a); this.wake(); }
  leave() { this.orbit = false; this.wake(); }
  rise() { this.held = false; if (this.mesh && this.yaw !== null && !this.orbit) this.fly({ at: [0, 0, 0], yaw: this.yaw, pitch: .34, dist: this.fit(), home: true }); this.wake(); return this; }
  zoom(f) { const was = this.dist; this.leave(); this.trip = null; this.dist = clamp(was * f, this.near, 40); if (f > 1 && this.dist > .9) this.at = mul(this.at, clamp(1 - (f - 1) * 3, 0, 1)); if (f > 1 && was < this.far && this.dist >= this.far * .98) { this.orbit = true; } this.wake(); }
  get near() { return len(this.at) > .01 ? Math.min(this.v.near || .55, 2.5 / this.R) : this.v.near || .55; }
  // {at, eye}: metres in the frame of the craft (x ahead, y up): the camera flies there and looks at the place.
  go(o) {
    if (o.at && this.frame) { const T = this.turn, e = [0, 1, 2].map(i => o.eye[i] - o.at[i]), d = len(e), b = unit([0, 1, 2].map(i => T[i] * e[0] + T[3 + i] * e[1] + T[6 + i] * e[2])), [fore, left, top] = this.frame; this.fly({ at: o.at, yaw: Math.atan2(dot(b, left), dot(b, fore)), pitch: Math.asin(clamp(dot(b, top), -1, 1)), dist: d / this.R }); return this; }
    this.trip = null; if (o.distance) { this.orbit = false; this.shift = 0; this.dist = clamp(o.distance / this.R, this.v.near || .55, 40); } if (o.heading !== undefined) this.yaw = o.heading * RAD; if (o.tilt !== undefined) this.pitch = (90 - o.tilt) * RAD; this.wake(); return this;
  }
  fly(to) {
    const turn = ((to.yaw - this.yaw + Math.PI) % TURN + TURN) % TURN - Math.PI, way = len(add(to.at, this.at, -1)) / this.R; this.held = !to.home; this.speed = 0; this.orbit = false;
    this.trip = { t: 0, time: this.host.over.calm ? .01 : clamp(1.6 + way * .7 + Math.abs(turn) * .5 + Math.abs(Math.log(to.dist / this.dist)) * .25, 1.8, 4.2), from: { at: this.at, yaw: this.yaw, pitch: this.pitch, dist: this.dist }, to, turn, rise: Math.max(0, Math.min(1.5, way + Math.abs(turn) * .5) - .5 * (this.dist + to.dist)) }; this.wake();
  }
  // Along the trip the camera first backs off, then comes down: a straight way would lead through the craft.
  move(dt) { const q = this.trip, a = q.from, b = q.to; q.t = Math.min(1, q.t + dt / q.time); const k = q.t * q.t * q.t * (q.t * (q.t * 6 - 15) + 10); this.at = add(mul(a.at, 1 - k), b.at, k); this.yaw = a.yaw + q.turn * k; this.pitch = a.pitch + (b.pitch - a.pitch) * k; this.dist = Math.exp(Math.log(a.dist) * (1 - k) + Math.log(b.dist) * k) + q.rise * 4 * k * (1 - k); if (q.t >= 1) { this.trip = null; if (b.home) { this.orbit = true; this.at = [0, 0, 0]; } } }
  step(dt) { if (this.trip) { this.move(dt); return; } if (Math.abs(this.speed) > 1e-3) { const s = this.speed * Math.min(1, dt * 9); this.speed -= s; this.zoom(Math.exp(s)); } else this.speed = 0; if (this.orbit && this.yaw !== null && !this.held && !this.host.over.calm) this.yaw += dt * .05; }
  interact(on = true) {
    for (const f of this.off || []) f(); this.off = null; const c = this.host.live === this && this.host.stage ? this.host.stage.canvas : null; if (!on || !c) return this; const off = this.off = [], ptr = new Map(), hear = (n, f, o) => { c.addEventListener(n, f, o); off.push(() => c.removeEventListener(n, f, o)); }; let pinch = 0; c.style.touchAction = this.o.touch || "none"; if (!c.hasAttribute("tabindex")) c.tabIndex = 0; c.style.outline = "none";
    hear("wheel", e => { if (this.o.wheel === "focus" && document.activeElement !== c && !e.ctrlKey) return; e.preventDefault(); this.speed = clamp(this.speed + clamp(e.deltaY * (e.deltaMode ? 30 : 1), -160, 160) * .0024, -2.4, 2.4); this.wake(); }, { passive: false });
    hear("pointerdown", e => { c.focus({ preventScroll: true }); c.setPointerCapture(e.pointerId); ptr.set(e.pointerId, [e.clientX, e.clientY]); pinch = 0; this.held = true; this.trip = null; });
    hear("pointermove", e => { const p = ptr.get(e.pointerId); if (!p) return; const dx = e.clientX - p[0], dy = e.clientY - p[1]; ptr.set(e.pointerId, [e.clientX, e.clientY]); if (ptr.size === 1) { this.yaw += dx * .006; this.pitch = clamp(this.pitch + dy * .006, -1.5, 1.5); } else { const [a, b] = [...ptr.values()], d = Math.hypot(a[0] - b[0], a[1] - b[1]); if (pinch) this.zoom(clamp(pinch / d, .5, 2)); pinch = d; } this.wake(); });
    for (const n of ["pointerup", "pointercancel"]) hear(n, e => { ptr.delete(e.pointerId); pinch = 0; }); hear("dblclick", () => { this.speed = -1.2; this.wake(); }); hear("contextmenu", e => e.preventDefault());
    hear("keydown", e => { const k = { ArrowLeft: [-.08, 0], ArrowRight: [.08, 0], ArrowUp: [0, .08], ArrowDown: [0, -.08], KeyA: [-.08, 0], KeyD: [.08, 0], KeyW: [0, .08], KeyS: [0, -.08] }[e.code]; if (e.metaKey) return; if (k) { this.held = true; this.yaw += k[0]; this.pitch = clamp(this.pitch + k[1], -1.5, 1.5); } else if (e.code === "Equal" || e.code === "NumpadAdd") this.speed = -.5; else if (e.code === "Minus" || e.code === "NumpadSubtract") this.speed = .5; else if (e.code === "Home" || e.code === "KeyO") { this.held = false; this.home(); } else return; e.preventDefault(); this.wake(); }); return this;
  }
  wake() { if (this.host.stage) this.host.stage.wake(); }
  capture() { this.host.stage.capture(); }
  dispose() { this.interact(false); }
};
};
