/* GENESIS: a spacecraft close up, over the planet it flies round. The planet is the usual view with its camera
 * carried by the craft; the craft (examples/solar/<id>/model.bin, color.webp from tools/solar/craft.py) is drawn on
 * the layer of the orbits above it. Loaded by solar.js when a body of type "craft" is shown. */
"use strict";
window.GenesisProbe = ({ add, mul, dot, cross, len, unit, clamp, turnBy, RAD }) => {
const VS = `#version 300 es
precision highp float;layout(location=0)in vec3 aP;layout(location=1)in vec2 aK;layout(location=2)in vec3 aN;layout(location=3)in vec2 aT;uniform mat3 uTurn;uniform vec3 uEye,uX,uY,uZ;uniform vec4 uLens;uniform vec2 uClip;uniform mat4 uCast;uniform float uSize;out vec3 vP,vN,vC;out vec2 vK,vT;
void main(){vec3 p=uTurn*(aP*uSize),r=p-uEye;float w=-dot(r,uZ);vP=r;vN=uTurn*aN;vK=aK;vT=aT;vC=(uCast*vec4(p+vN*uSize*.0012,1.)).xyz;gl_Position=vec4(dot(r,uX)/uLens.x+uLens.z*w,dot(r,uY)/uLens.y+uLens.w*w,(w*(uClip.y+uClip.x)-2.*uClip.x*uClip.y)/(uClip.y-uClip.x),w);}`;
const FS = `#version 300 es
precision highp float;precision highp sampler2DShadow;in vec3 vP,vN,vC;in vec2 vK,vT;uniform sampler2D uMap;uniform sampler2DShadow uShade;uniform vec3 uSun,uUp,uGround;uniform float uLit,uDisc,uFill;out vec4 O;
float lit(){vec3 c=vC*.5+.5;float s=0.;for(int y=-1;y<=1;y++)for(int x=-1;x<=1;x++)s+=texture(uShade,vec3(c.xy+vec2(x,y)/2048.,c.z-.0009));return s/9.;}
void main(){vec3 v=normalize(-vP),n=normalize(vN);if(dot(n,v)<0.)n=-n;vec3 a=pow(texture(uMap,vT).rgb,vec3(2.2));float m=vK.x,r=clamp(vK.y,.22,1.),nv=max(dot(n,v),.02);vec3 f0=mix(vec3(.04),a,m),d=a*(1.-m*.75);
  vec3 h=normalize(v+uSun);float nl=max(dot(n,uSun),0.),nh=max(dot(n,h),0.),q=r*r,D=q*q/(3.1416*pow(nh*nh*(q*q-1.)+1.,2.)),k=(r+1.)*(r+1.)/8.,G=.25/((nl*(1.-k)+k)*(nv*(1.-k)+k));vec3 F=f0+(1.-f0)*pow(1.-max(dot(h,v),0.),5.);
  float s=nl>0.?lit()*uLit:0.;vec3 c=(d/3.1416+F*min(D*G,6.))*nl*s*3.6;
  float below=clamp(.5-.5*dot(n,uUp)*1.0,0.,1.);below=below*below*uDisc;vec3 R=reflect(-v,n);float seen=smoothstep(.25,-.35,dot(R,uUp))*uDisc;c+=uGround*(d*below+F*seen*(1.-.6*r))*.9+d*uFill*vec3(.82,.92,1.12);   // light from the planet, and a trace of light so that the night side can be read
  c*=1.1;c=c*(2.51*c+.03)/(c*(2.43*c+.59)+.14);O=vec4(pow(clamp(c,0.,1.),vec3(1./2.2)),1.);}`;
const CAST_V = `#version 300 es
precision highp float;layout(location=0)in vec3 aP;uniform mat4 uCast;uniform mat3 uTurn;uniform float uSize;void main(){gl_Position=uCast*vec4(uTurn*(aP*uSize),1.);}`, CAST_F = `#version 300 es
precision mediump float;void main(){}`;
const around = (v, k, a) => { const c = Math.cos(a), s = Math.sin(a), d = dot(k, v) * (1 - c), x = cross(k, v); return [0, 1, 2].map(i => v[i] * c + x[i] * s + k[i] * d); };

return class Probe {
  // host: the Solar that owns the view; it gives the planet's view, the layer of the orbits and the options
  constructor(host) { this.host = host; this.o = host.o; this.anchor = { ...host.anchor }; this.canvas = host.over.canvas; this.meshes = {}; this.shift = 1; this.home0(); }
  async load(body, base) {
    this.body = body; this.v = body.view; if (this.meshes[body.id]) { this.mesh = this.meshes[body.id]; return; } const over = this.host.over, gl = over.gl, program = (n, f, v) => over.shader(n, f, v), dir = base + body.id + "/";
    const [raw, pic] = await Promise.all([fetch(dir + "model.bin").then(r => { if (!r.ok) throw new Error(r.url + ": " + r.status); return r.arrayBuffer(); }), fetch(dir + "color.webp").then(r => r.blob()).then(b => createImageBitmap(b, { colorSpaceConversion: "none" }))]);
    this.paint = program("craft", FS, VS); this.cast = program("cast", CAST_F, CAST_V); const h = new DataView(raw), nv = h.getUint32(0, true), nt = h.getUint32(4, true), size = h.getFloat32(8, true), vao = gl.createVertexArray(); gl.bindVertexArray(vao);
    gl.bindBuffer(gl.ARRAY_BUFFER, gl.createBuffer()); gl.bufferData(gl.ARRAY_BUFFER, new Uint8Array(raw, 12, nv * 16), gl.STATIC_DRAW); [[3, gl.SHORT, 0], [2, gl.UNSIGNED_BYTE, 6], [3, gl.BYTE, 8], [2, gl.UNSIGNED_SHORT, 12]].forEach(([n, t, at], i) => { gl.enableVertexAttribArray(i); gl.vertexAttribPointer(i, n, t, true, 16, at); });
    gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER, gl.createBuffer()); gl.bufferData(gl.ELEMENT_ARRAY_BUFFER, new Uint8Array(raw, 12 + nv * 16, nt * 12), gl.STATIC_DRAW); gl.bindVertexArray(null);
    const map = gl.createTexture(); gl.bindTexture(gl.TEXTURE_2D, map); gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA8, gl.RGBA, gl.UNSIGNED_BYTE, pic); gl.generateMipmap(gl.TEXTURE_2D); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, gl.LINEAR_MIPMAP_LINEAR); const an = gl.getExtension("EXT_texture_filter_anisotropic"); if (an) gl.texParameterf(gl.TEXTURE_2D, an.TEXTURE_MAX_ANISOTROPY_EXT, 8);
    if (!this.shade) { const t = this.shade = gl.createTexture(); gl.bindTexture(gl.TEXTURE_2D, t); gl.texStorage2D(gl.TEXTURE_2D, 1, gl.DEPTH_COMPONENT24, 2048, 2048); for (const [k, v] of [[gl.TEXTURE_MIN_FILTER, gl.LINEAR], [gl.TEXTURE_MAG_FILTER, gl.LINEAR], [gl.TEXTURE_COMPARE_MODE, gl.COMPARE_REF_TO_TEXTURE], [gl.TEXTURE_COMPARE_FUNC, gl.LEQUAL], [gl.TEXTURE_WRAP_S, gl.CLAMP_TO_EDGE], [gl.TEXTURE_WRAP_T, gl.CLAMP_TO_EDGE]]) gl.texParameteri(gl.TEXTURE_2D, k, v); const f = this.shadeF = gl.createFramebuffer(); gl.bindFramebuffer(gl.FRAMEBUFFER, f); gl.framebufferTexture2D(gl.FRAMEBUFFER, gl.DEPTH_ATTACHMENT, gl.TEXTURE_2D, t, 0); gl.drawBuffers([gl.NONE]); gl.readBuffer(gl.NONE); gl.bindFramebuffer(gl.FRAMEBUFFER, null); }
    this.mesh = this.meshes[body.id] = { vao, map, size, n: nt * 3 };
  }
  /* ----- camera: round the craft, in the frame of its flight ----- */
  home0() { this.yaw = null; this.pitch = .34; this.far = 3.4; this.dist = 3.4; this.orbit = true; this.shift = 1; this.speed = 0; }
  home() { this.home0(); this.wake(); }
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
    const cp = Math.cos(this.pitch), b = add(add(mul(fore, cp * Math.cos(this.yaw)), left, cp * Math.sin(this.yaw)), top, Math.sin(this.pitch)), x = unit(cross(top, b)), y = cross(b, x); this.local = mul(b, this.dist * this.R);
    const w = this.canvas.clientWidth || 1, h = this.canvas.clientHeight || 1, k = this.shift += ((this.orbit ? 1 : 0) - this.shift) * .12, a = this.anchor; this.axes = { x, y, z: b, th: Math.tan(.31), asp: this.o.size ? this.o.size[0] / this.o.size[1] : w / h, ox: (a.x - .5) * 2 * k, oy: (.5 - a.y) * 2 * k }; if (this.orbit) this.dist = this.far = this.fit();
  }
  fit() { return 1.08 / Math.sin(Math.atan(Math.max(this.anchor.radius * 2 * Math.tan(.31), .02))); }
  draw(over) {
    if (!this.mesh || !this.axes) return; const gl = over.gl; if (this.lost) { gl.clearColor(0, 0, 0, 1); gl.clear(gl.COLOR_BUFFER_BIT); } const m = this.mesh, a = this.axes, W = over.canvas.width, H = over.canvas.height, s = this.sun, sx = unit(cross(Math.abs(s[1]) > .9 ? [1, 0, 0] : [0, 1, 0], s)), sy = cross(s, sx), R = m.size * 1.75, cast = [0, 1, 2].flatMap(i => [sx[i] / R, sy[i] / R, -s[i] / R, 0]).concat([0, 0, 0, 1]);
    const set = q => { gl.useProgram(q.p); const f = (n, ...x) => q.u[n] && gl["uniform" + x.length + "f"](q.u[n], ...x); gl.uniformMatrix4fv(q.u.uCast, false, cast); gl.uniformMatrix3fv(q.u.uTurn, false, this.turn); f("uSize", m.size); return f; };
    gl.disable(gl.BLEND); gl.enable(gl.DEPTH_TEST); gl.depthMask(true); gl.bindVertexArray(m.vao);
    gl.bindFramebuffer(gl.FRAMEBUFFER, this.shadeF); gl.viewport(0, 0, 2048, 2048); gl.clear(gl.DEPTH_BUFFER_BIT); gl.enable(gl.POLYGON_OFFSET_FILL); gl.polygonOffset(1.5, 3); set(this.cast); gl.drawElements(gl.TRIANGLES, m.n, gl.UNSIGNED_INT, 0); gl.disable(gl.POLYGON_OFFSET_FILL);
    gl.bindFramebuffer(gl.FRAMEBUFFER, null); gl.viewport(0, 0, W, H); gl.clear(gl.DEPTH_BUFFER_BIT); const f = set(this.paint), d = this.dist * m.size; f("uEye", ...this.local); f("uX", ...a.x); f("uY", ...a.y); f("uZ", ...a.z); f("uLens", a.th * a.asp, a.th, a.ox, a.oy); f("uClip", Math.max(d * .02, d - m.size * 2), d + m.size * 2); f("uSun", ...s); f("uUp", ...this.up); f("uGround", ...mul(this.v.ground || [.30, .36, .44], this.shine)); f("uLit", this.lit); f("uDisc", this.disc); f("uFill", (this.v.fill || .02) + .11 * (1 - this.lit));
    gl.activeTexture(gl.TEXTURE0); gl.bindTexture(gl.TEXTURE_2D, m.map); gl.uniform1i(this.paint.u.uMap, 0); gl.activeTexture(gl.TEXTURE1); gl.bindTexture(gl.TEXTURE_2D, this.shade); gl.uniform1i(this.paint.u.uShade, 1); gl.drawElements(gl.TRIANGLES, m.n, gl.UNSIGNED_INT, 0); gl.activeTexture(gl.TEXTURE0); gl.bindVertexArray(null); gl.disable(gl.DEPTH_TEST);
  }
  /* ----- the same calls as the other views ----- */
  state() { const l = this.p ? unit(this.p) : [1, 0, 0]; return { lat: Math.asin(l[1]) / RAD, lon: Math.atan2(-l[2], l[0]) / RAD, distance: this.altitude, tilt: 90 - this.pitch / RAD, heading: this.yaw / RAD, altitude: this.altitude, orbit: this.orbit, shadow: this.lit < .5, lost: this.lost, heightKm: this.p ? (len(this.p) - 1) * this.km : NaN }; }
  layout(a) { Object.assign(this.anchor, a); this.wake(); }
  leave() { this.orbit = false; this.wake(); }
  rise() { this.speed = Math.log(this.far * 1.02 / this.dist); this.held = false; this.wake(); return this; }
  zoom(f) { const was = this.dist; this.leave(); this.dist = clamp(was * f, this.v.near || .55, 40); if (f > 1 && was < this.far && this.dist >= this.far * .98) { this.orbit = true; } this.wake(); }
  go(o) { if (o.distance) { this.orbit = false; this.shift = 0; this.dist = clamp(o.distance / this.R, this.v.near || .55, 40); } if (o.heading !== undefined) this.yaw = o.heading * RAD; if (o.tilt !== undefined) this.pitch = (90 - o.tilt) * RAD; this.wake(); return this; }
  step(dt) { if (Math.abs(this.speed) > 1e-3) { const s = this.speed * Math.min(1, dt * 9); this.speed -= s; this.zoom(Math.exp(s)); } else this.speed = 0; if (this.orbit && this.yaw !== null && !this.held && !this.host.over.calm) this.yaw += dt * .05; }
  interact(on = true) {
    for (const f of this.off || []) f(); this.off = null; const c = this.host.live === this && this.host.stage ? this.host.stage.canvas : null; if (!on || !c) return this; const off = this.off = [], ptr = new Map(), hear = (n, f, o) => { c.addEventListener(n, f, o); off.push(() => c.removeEventListener(n, f, o)); }; let pinch = 0; c.style.touchAction = this.o.touch || "none"; if (!c.hasAttribute("tabindex")) c.tabIndex = 0; c.style.outline = "none";
    hear("wheel", e => { if (this.o.wheel === "focus" && document.activeElement !== c && !e.ctrlKey) return; e.preventDefault(); this.speed = clamp(this.speed + clamp(e.deltaY * (e.deltaMode ? 30 : 1), -160, 160) * .0024, -2.4, 2.4); this.wake(); }, { passive: false });
    hear("pointerdown", e => { c.focus({ preventScroll: true }); c.setPointerCapture(e.pointerId); ptr.set(e.pointerId, [e.clientX, e.clientY]); pinch = 0; this.held = true; });
    hear("pointermove", e => { const p = ptr.get(e.pointerId); if (!p) return; const dx = e.clientX - p[0], dy = e.clientY - p[1]; ptr.set(e.pointerId, [e.clientX, e.clientY]); if (ptr.size === 1) { this.yaw += dx * .006; this.pitch = clamp(this.pitch + dy * .006, -1.5, 1.5); } else { const [a, b] = [...ptr.values()], d = Math.hypot(a[0] - b[0], a[1] - b[1]); if (pinch) this.zoom(clamp(pinch / d, .5, 2)); pinch = d; } this.wake(); });
    for (const n of ["pointerup", "pointercancel"]) hear(n, e => { ptr.delete(e.pointerId); pinch = 0; }); hear("dblclick", () => { this.speed = -1.2; this.wake(); }); hear("contextmenu", e => e.preventDefault());
    hear("keydown", e => { const k = { ArrowLeft: [-.08, 0], ArrowRight: [.08, 0], ArrowUp: [0, .08], ArrowDown: [0, -.08], KeyA: [-.08, 0], KeyD: [.08, 0], KeyW: [0, .08], KeyS: [0, -.08] }[e.code]; if (e.metaKey) return; if (k) { this.held = true; this.yaw += k[0]; this.pitch = clamp(this.pitch + k[1], -1.5, 1.5); } else if (e.code === "Equal" || e.code === "NumpadAdd") this.speed = -.5; else if (e.code === "Minus" || e.code === "NumpadSubtract") this.speed = .5; else if (e.code === "Home" || e.code === "KeyO") { this.held = false; this.home(); } else return; e.preventDefault(); this.wake(); }); return this;
  }
  wake() { if (this.host.stage) this.host.stage.wake(); }
  capture() { this.host.stage.capture(); }
  dispose() { this.interact(false); }
};
};
