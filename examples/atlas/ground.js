/* GENESIS ground: what lies under your feet, from fifty metres down to a grain of sand, for examples/atlas/orbit.js.
 *
 * Two parts, both fixed to the planet and never to the zoom, so that coming closer only adds to what is seen:
 *
 *   patches   pictures of real geometry made in Blender (tools/blender/ground.py): ripples, pebbles, crumbs of soil,
 *             lava plates, bedrock, lunar dust, sand grains. Every pixel of the ground lays them down at three sizes
 *             (metres, a hand, a coin). Copies are turned and shifted cell by cell, so no pattern repeats; a steep
 *             slope takes them from the side, so nothing is stretched. Close by the ground has depth: stones of the
 *             patch cover each other and throw shadows.
 *   stones    models from the same script, 2 cm to 7 m, scattered by a lattice on the cube of the planet. Where one
 *             lies, how high the ground is there and how stony the place is comes from the shader of the ground itself.
 *             A stone appears once it is a few pixels wide and stays where it is from there on.
 *
 * Which patches and stones a body gets is decided in `bodyOf` from globe.json; `look` in globe.json overrides it:
 *   {"look": {"loose": "sand", "plain": "pebbles", "bare": "slabs", "stones": [3,1,4], "stony": .5, "dust": .5}}
 *
 * Which material a slot shows (basalt, clay, salt, snow ...) and everything finer than a centimetre come from macro.js:
 * the MACRO materials of the AIVERSE engine. They take over from the pictures of grains (`fine`) where those get blurred.
 *
 * It is a layer of orbit.js (LAYERS there); needs its slots mesh.head and mesh.surface and the shader of the heights.
 */
(function () {
"use strict";
const HERE = typeof document !== "undefined" && document.currentScript && document.currentScript.src.replace(/[^/]*$/, "") || "";
const TAU = Math.PI * 2, SIDE = 32, ROWS = 24, SLOTS = ROWS * 32, KEEP = 1.9, R0 = .062;   // stones of a tile: SIDE x SIDE places; R0: the smallest radius in cells
const STEPS = [.74, .17, .0135], WIDE = [6.3, 1.45];                                       // cells of the three sizes and of the slow variation, metres
const MOST = 12;                                                                           // patches of one body
const FIRST = ["sand", "pebbles", "soil", "slabs", "rock", "regolith", "grains", "dust", "crystal", "ash", "basalt", "clay", "cobbles", "duricrust", "granite", "gravel", "lava", "lava_aa", "lava_glass", "lava_pillow", "lichen", "limestone", "mud", "salt", "sandstone", "shells", "slate", "snow", "snow_crust"];
const Macro = () => typeof GenesisMacro !== "undefined" && typeof GenesisMacroEngine !== "undefined" ? GenesisMacro : null;

/* What the ground of a body is made of. Venus: plates 0.3 to 2 m wide and thin beds with rubble and little soil
 * between them (Venera 9, 10, 13, 14). Mars: rippled sand, a pavement of pebbles in dust, layered bedrock (rovers). */
function bodyOf(g) {
  const wet = g.sea === "water" || g.plants && (g.plants.ground || g.plants.canopy);
  const b = g.pressurePa < 60 ? { loose: "regolith", plain: "regolith", bare: "rock", fine: ["dust", "dust", "crystal"], hand: ["", "", "rock"], stones: [6, 1, 1], stony: .45, dust: .55 }
    : g.overcast ? { loose: "pebbles", plain: "slabs", bare: "slabs", fine: ["dust", "dust", "dust"], hand: ["pebbles", "pebbles", "rock"], stones: [3, 0, 6], stony: .5, dust: .2, largest: 4 }
    : !wet ? { loose: "sand", plain: "pebbles", bare: "slabs", fine: ["grains", "dust", "crystal"], hand: ["", "pebbles", "rock"], stones: [5, 1, 3], stony: .5, dust: .7 }
    : { loose: "sand", plain: "soil", bare: "rock", fine: ["grains", "dust", "crystal"], hand: ["", "pebbles", "rock"], stones: [4, 5, 1], stony: .22, dust: .3 };
  return Object.assign(b, g.look);
}
/* The materials of macro.js on a body: of loose sand, plain ground, bare rock and snow. They bring their own patches;
 * what `look` names stays. */
function materialsOf(g, b, lib) {
  const p = Macro().pick(g, lib), look = g.look || {}, own = n => Object.keys(lib.materials).find(k => lib.materials[k].patch === n) || "rock", out = [b.loose, b.plain, b.bare].map(own);
  if (g.pressurePa >= 60 && !g.overcast) { ["loose", "plain", "bare"].forEach((k, i) => { if (!look[k] && p[k]) { out[i] = p[k][0]; b[k] = lib.materials[p[k][0]].patch; } }); if (!look.hand && p.hand) b.hand = [b.hand[0], lib.materials[p.hand[0]].patch, b.hand[2]]; }
  if (look.materials) look.materials.forEach((n, i) => { if (n) { out[i] = n; b[["loose", "plain", "bare", "snow"][i]] = lib.materials[n].patch; } });
  if (!out[3]) out[3] = p.snow ? p.snow[0] : "snow"; return out;
}

/* ---------- the ground, pixel by pixel ---------------------------------------------------------------- */
/* Asks for hsh, h3, h1, noised (orbit.js NOISE), the varyings vP (from the eye) and vS (the same on the bare sphere,
 * from the point under the eye) and uPixel. */
// g: 0 loose sand, .47 plain ground, 1 bare rock.
const KINDS = `vec3 kinds(float g){ vec3 w; w.x=1.-smoothstep(.16,.32,g); w.z=smoothstep(.64,.80,g); w.y=1.-w.x-w.z; w=max(w-.02,0.); return w/(w.x+w.y+w.z); }`;
const GLSL = () => KINDS + `
#ifdef NEAR_GRAINS${Macro() ? "\n" + Macro().GLSL(4, true) + "\nuniform vec3 uGndMf; uniform ivec3 uGndMb; uniform float uGndMc;" : ""}
#else
const float uGndMc=0.;
#endif
uniform vec3 uGndPal[9]; uniform int uGndSnow; vec3 gndHue;
#define GROUND_SNOW (uGndMc*uMacro)
uniform vec3 uGndQ,uGndU,uGndV,uGndFoot; uniform float uGndSpan,uGndR; uniform highp sampler2DArray uPatch; uniform vec4 uLayer[${MOST}]; uniform ivec3 uCoat[3]; uniform float uStone[${MOST}],uSkyM[${MOST}],uMacro;
uniform vec3 uT1,uT2,uT3; uniform mat2 uJ,uJi; uniform ivec3 uLb[5]; uniform vec3 uLf[5];
const vec3 LS=vec3(${STEPS.map(v => v.toFixed(4)).join()});
// One patch laid over the plane in cells of s metres: three copies meet, each with its own turn and shift.
// q: place in cells; J: cells to metres; dx, dy: metres a pixel covers; out: slope and height in metres, look.
void lay(int id,float k,ivec2 b,vec2 q,mat2 J,float s,vec2 dx,vec2 dy,float w0,bool all,inout vec3 shape,inout vec3 look){
  if(id<0) return; vec4 L=uLayer[id]; int layer=int(L.w); float side=L.x*k; vec2 fl=floor(q), f=q-fl; b+=ivec2(fl); float e=1.-f.x-f.y; bool lo=e>0.;
  vec3 w=lo?vec3(e,f.x,f.y):vec3(-e,1.-f.x,1.-f.y); w*=w*w; w*=w; w=max(w/(w.x+w.y+w.z)-.03,0.); w/=w.x+w.y+w.z;
  for(int j=0;j<3;j++){ if(w[j]<=0.) continue; ivec2 o=lo?ivec2(j==1,j==2):ivec2(j!=1,j!=2); uint h=hsh(ivec3(b+o,id),77u); vec3 r=h3(h); float a=id==0?(r.z-.5)*.5:h1(h)*6.2831853, c=cos(a), n=sin(a); mat2 R=mat2(c,n,-n,c);
    vec2 u=R*(J*(f-vec2(o))*s)/side+r.xy, gx=R*dx/side, gy=R*dy/side; u.y=-u.y; gx.y=-gx.y; gy.y=-gy.y;
    vec3 t=textureGrad(uPatch,vec3(u,layer*2),gx,gy).rgb; vec2 g=t.xy*2.-1.; g/=sqrt(max(1.-dot(g,g),.08)); shape+=w0*w[j]*vec3(g*R,(t.z-L.z)*L.y*k);
    if(all) look+=w0*w[j]*textureGrad(uPatch,vec3(u,layer*2+1),gx,gy).rgb; }
}
// The bare sphere under a pixel, metres from the point under the eye: offs() of orbit.js.
vec3 footing(vec2 t){ vec3 d=(uGndU*t.x+uGndV*t.y)*uGndSpan, q=uGndQ+d; float l0=length(uGndQ), l=length(q); return uGndFoot+(d/l-uGndQ*(dot(d,uGndQ+q)/(l*l0*(l+l0))))*uGndR; }
// The plane a patch is laid in: 0 the ground, 1 and 2 the two upright ones.
mat2 planeJ(int p){ return p==0?uJ:p==1?mat2(uJ[0][0],0,0,1):mat2(uJ[1][1],0,0,1); }
vec2 cellsAt(int p,int l,vec2 m,float s){ vec3 f=uLf[l]; return p==0?f.xy+uJi*m/s:p==1?f.xz+vec2(m.x/uJ[0][0],m.y)/s:f.yz+vec2(m.x/uJ[1][1],m.y)/s; }
ivec2 cellOf(int p,int l){ ivec3 b=uLb[l]; return p==0?b.xy:p==1?b.xz:b.yz; }
// The three sizes in one plane, k how much of each. shape: slopes, those of the two larger sizes only when all is asked for; look: what they change.
void coat(int p,vec2 m,vec2 dx,vec2 dy,vec3 w,vec3 k,bool all,inout vec3 look,out vec2 slope){
  mat2 J=planeJ(p); vec3 q, s, shape=vec3(0), fine=vec3(0); vec2 x;
  if(k.z>0.){ x=cellsAt(p,2,m,LS.z); for(int i=0;i<3;i++) if(w[i]>0.){ q=s=vec3(0); lay(uCoat[2][i],1.,cellOf(p,2),x,J,LS.z,dx,dy,1.,true,s,q); fine+=w[i]*k.z*s; look+=w[i]*k.z*vec3((q.x-.5)*1.15,0.,q.z-.78); }
    m+=fine.xy*.0008; }   // a picture of a stone is coarser than a grain: its edges get the shape of the grains
  if(k.x>0.){ x=cellsAt(p,0,m,LS.x); for(int i=0;i<3;i++) if(w[i]>0.){ q=s=vec3(0); lay(uCoat[0][i],1.,cellOf(p,0),x,J,LS.x,dx,dy,1.,true,s,q); shape+=w[i]*k.x*s; look+=w[i]*k.x*(q-vec3(.5,uStone[uCoat[0][i]],uSkyM[uCoat[0][i]])); float a=clamp(q.y,0.,1.)*2.; gndHue+=w[i]*k.x*((a<1.?mix(uGndPal[i*3],uGndPal[i*3+1],a):mix(uGndPal[i*3+1],uGndPal[i*3+2],a-1.))-1.); } }
  if(k.y>0.){ x=cellsAt(p,1,m-fine.xy*.0006,LS.y); for(int i=0;i<3;i++) if(w[i]>0.&&uCoat[1][i]>=0){ q=s=vec3(0); lay(uCoat[1][i],.21,cellOf(p,1),x,J,LS.y,dx,dy,1.,true,s,q); shape+=w[i]*k.y*s*(i==2?.5:.8); look+=w[i]*k.y*vec3((q.x-.5)*.8,0.,q.z-.9); } }
  if(!all) shape=vec3(0); shape+=fine*.95;
  slope=shape.xy; }
// Material i of macro.js on the ground, or on an upright plane where it is steep; z: height over the point under the eye.
void grains(int i,vec2 m,vec2 dx,vec2 dy,float z,vec2 dz,float side,float px,float much,inout vec3 N,inout vec3 alb,inout float lit,vec3 sun){
#ifdef NEAR_GRAINS${Macro() ? `
  much*=uGndMc*uMacro*(1.-smoothstep(.003,.006,px)); if(much<=0.) return; vec3 X=uT1, Y=uT2, Z=uT3, f=uGndMf; ivec3 b=uGndMb; vec2 p=uJi*m, gx=uJi*dx, gy=uJi*dy, o=f.xy; ivec2 c=b.xy;
  if(side>.5){ vec2 xg=vec2(dx.x/uJ[0][0],dz.x), xh=vec2(dy.x/uJ[0][0],dz.y), yg=vec2(dx.y/uJ[1][1],dz.x), yh=vec2(dy.y/uJ[1][1],dz.y); float t=abs(gx.x*gy.y-gx.y*gy.x), a=abs(xg.x*xh.y-xg.y*xh.x), e=abs(yg.x*yh.y-yg.y*yh.x);   // the plane the pixel covers most of: seen in another the grains become streaks
    if(a>t&&a>=e){ p=vec2(m.x/uJ[0][0],z); gx=xg; gy=xh; o=f.xz; c=b.xz; Y=uT3; Z=uT2; } else if(e>t){ p=vec2(m.y/uJ[1][1],z); gx=yg; gy=yh; o=f.yz; c=b.yz; X=uT2; Y=uT3; Z=uT1; } }
  if(dot(N,Z)<0.) Z=-Z; p+=o; vec2 n=floor(p/${GenesisMacroEngine.block}.); p-=n*${GenesisMacroEngine.block}.; mat3 R=mat3(X,Y,Z); vec3 V=normalize(-vP), h=N*R, a=alb; float rough=uMcT[i].y, l=1.; macroSkin(i,c+ivec2(n),p,gx,gy,1.,normalize(V*R),normalize(sun*R),a,h,rough,l);
  float flat0=max(dot(N,sun),0.); N=normalize(mix(N,R*h,much)); N=normalize(N+sun*max(0.,flat0*(i==3?.6:.32)-dot(N,sun))*much*.9);   // sand passes light on: a side turned from the star gets it from the neighbouring grains
  alb=mix(alb,a,much); lit*=mix(1.,l,much); ` : ""}
#endif
}
// N: normal, alb: colour, mat: .44 loose sand, .60 plain ground, .78 bare rock; ao: openness to the sky; lit: share of starlight.
void ground(vec3 up,inout vec3 N,inout vec3 alb,float mat,inout float ao,inout float lit,vec3 sun){
  float d=length(vP), px=d*uPixel, white=uGndMc>0.?smoothstep(.95,.99,mat):0., land=smoothstep(.36,.42,mat)*(1.-smoothstep(.86,.93,mat)); if(uMacro<=0.||land+white<=0.||px>.22) return;
  vec3 k=1.-smoothstep(vec3(.05,.005,.00035),vec3(.22,.018,.0013),vec3(px)); k.z*=uMacro; k*=vec3(uMacro,uMacro,1.); k.z*=1.-.85*uGndMc; gndHue=vec3(1);   // where the grains of macro.js stand, the picture of grains steps back

  vec3 vS=footing(vT); vec2 m=vec2(dot(vS,uT1),dot(vS,uT2)), dx=dFdx(m), dy=dFdy(m); float z=dot(vP,uT3); vec2 dz=vec2(dFdx(z),dFdy(z));
  float broad=smoothstep(.02,.08,abs(dx.x*dy.y-dx.y*dy.x)/(px*px)); k*=broad;   // the skirt under the edge of a tile has no width on the ground: drawn as sharp as it asks for, it was a row of dark dots
  float g=(mat-.44)/.34;
  vec3 w=kinds(g);
  // A steep slope takes everything from the side; the sides of stones and plates on level ground only the grains.
  float wall=clamp((mat-.785)/.05,0.,1.), side=max(wall,smoothstep(.22,.42,1.-dot(N,uT3))); vec3 tilt=vec3(0), kt=k*vec3(1.-wall,1.-wall,1.-side), ks=k*vec3(wall,wall,side); vec2 s; w=mix(w,vec3(0,0,1),wall);
  int which=3; float share=white*broad;   // one call of grains() for all: the shader holds it once
  if(land<=0.){ vec3 q=vec3(0), f=vec3(0); if(uGndSnow>=0&&k.x>0.){ lay(uGndSnow,1.,cellOf(0,0),cellsAt(0,0,m,LS.x),uJ,LS.x,dx,dy,1.,true,f,q); vec3 t=(uT1*f.x+uT2*f.y)*k.x; t-=N*dot(t,N); N=normalize(N-t*white); alb*=mix(1.,clamp(q.x*2.,.6,1.3),k.x*white); ao*=mix(1.,clamp(q.z/uSkyM[uGndSnow],.3,1.1),k.x*white); }
  } else {
  vec3 mean=vec3(.5,0,0); for(int i=0;i<3;i++) mean.yz+=w[i]*vec2(uStone[uCoat[0][i]],uSkyM[uCoat[0][i]]); vec3 look=mean;
  if(wall<1.){ coat(0,m,dx,dy,w,kt,false,look,s); tilt+=uT1*s.x+uT2*s.y; }   // the relief of the two larger sizes is in the ground itself: RELIEF
  if(side>0.){ float a=abs(dot(N,uT2)), b=abs(dot(N,uT1)), e=smoothstep(.40,.60,b/(a+b+1e-4));
    if(e<1.){ coat(1,vec2(m.x,z),vec2(dx.x,dz.x),vec2(dy.x,dz.y),w,ks*(1.-e),true,look,s); tilt+=uT1*s.x+uT3*s.y; }
    if(e>0.){ coat(2,vec2(m.y,z),vec2(dx.y,dz.x),vec2(dy.y,dz.y),w,ks*e,true,look,s); tilt+=uT2*s.x+uT3*s.y; } }
  tilt-=N*dot(tilt,N); N=normalize(N-tilt*land);
  vec3 hue=clamp(gndHue,.2,2.6);
  alb*=mix(vec3(1),clamp(look.x*2.,.25,2.4)*hue,land); ao*=mix(1.,clamp(look.z/max(mean.z,.3),.12,1.25),land);
  which=w.z>w.x&&w.z>w.y?2:w.y>w.x?1:0; share=land*broad; }
  grains(which,m,dx,dy,z,dz,side,px,share,N,alb,lit,sun);
}`;

/* The two larger sizes as relief: the shader of the heights (slots height.head and height.end) lays down the same patches
 * at the same places, so stones and cracks of a patch hide each other, throw shadows and carry what stands on them. */
const RELIEF = KINDS + `
uniform highp sampler2DArray uGndDeep; uniform vec4 uGndL[6]; uniform ivec2 uGndB[2]; uniform vec2 uGndF[2]; uniform float uGndOn,uGndS[2]; uniform mat2 uGndJ;
float gndLay(int i,float k,vec2 t,int l,float s){ vec4 L=uGndL[i]; if(L.w<0.) return 0.; int id=int(L.w)&15, layer=int(L.w)>>4; float side=L.x*k, sum=0., lod=max(log2(uTexel*512./side),0.); vec2 q=uGndF[l]+t*uGndS[l], fl=floor(q), f=q-fl; ivec2 b=uGndB[l]+ivec2(fl); float e=1.-f.x-f.y; bool lo=e>0.;
  vec3 w=lo?vec3(e,f.x,f.y):vec3(-e,1.-f.x,1.-f.y); w*=w*w; w*=w; w=max(w/(w.x+w.y+w.z)-.03,0.); w/=w.x+w.y+w.z;
  for(int j=0;j<3;j++){ if(w[j]<=0.) continue; ivec2 o=lo?ivec2(j==1,j==2):ivec2(j!=1,j!=2); uint h=hsh(ivec3(b+o,id),77u); vec3 r=h3(h); float a=id==0?(r.z-.5)*.5:h1(h)*6.2831853, c=cos(a), n=sin(a); mat2 R=mat2(c,n,-n,c); vec2 u=R*(uGndJ*(f-vec2(o))*s)/side+r.xy; u.y=-u.y; sum+=w[j]*(textureLod(uGndDeep,vec3(u,layer),lod).r-L.z)*L.y*k; }
  return sum; }
float gndRelief(vec2 t,float kind,float wall){ vec2 k=1.-smoothstep(vec2(.05,.003),vec2(.22,.010),vec2(uTexel)); vec3 w=kinds(kind); float sum=0.;
  for(int i=0;i<3;i++) if(w[i]>0.) sum+=w[i]*(gndLay(i,1.,t,0,${STEPS[0]})*k.x+(k.y>0.?(i==2?.5:.8)*gndLay(3+i,.21,t,1,${STEPS[1]})*k.y:0.)); return sum*(1.-wall); }`;
const RELIEF_END = `  if(uGndOn>0.&&uTexel<.22&&(uSeaOn<=0.||coarse+fine>level)) fine+=gndRelief(t,kind,wall)*(1.-smoothstep(.34,.60,life.b))*(uSeaOn>0.?smoothstep(0.,.6,coarse+fine-level):1.);
`;

/* ---------- stones ------------------------------------------------------------------------------------ */
/* One tile of places for stones, written by the shader of the ground: its height, its slope and how stony it is. */
function placesFS(height) {
  const swap = (s, a, b) => { if (!(a instanceof RegExp ? a.test(s) : s.includes(a))) throw new Error("ground.js: the shader of the ground has changed: " + a); return s.replace(a, b); };
  let s = swap(height, "uniform vec4 uProbe;", "vec4 uProbe;"); s = swap(s, /layout\(location=0\) out vec4 oH;.*\n/, "layout(location=0) out vec4 o0; layout(location=1) out vec4 o1; layout(location=2) out vec4 o2; vec4 oH,oA,oB,oC;\n"); s = swap(s, "void main(){", "void place(){");
  return s + `
uniform ivec4 uWho; uniform ivec2 uAt; uniform float uKeep,uCellM,uTinted; uniform sampler2D uSeen;
void main(){ ivec2 c=ivec2(gl_FragCoord.xy)-uAt; uint q=hsh(ivec3(uWho.xy+c,uWho.z),uint(uWho.w)*31u+7u); vec3 r=h3(q); float a=h1(q); vec2 t=(vec2(c)+.5+(r.xy-.5)*.8)/${SIDE}.; float e=.25/${SIDE}., h=0., hx=0., hy=0.; vec4 A=vec4(0),C=vec4(0);
  for(int i=0;i<3;i++){ uProbe=vec4(t+(i==1?vec2(e,0):i==2?vec2(0,e):vec2(0)),1,0); place(); float v=oH.x+oH.y; if(i==0){ h=v; A=oA; C=oC; } else if(i==1) hx=(v-h)/e; else hy=(v-h)/e; }
  vec3 n; vec3 P=offs(t,n)*uR; int k=int(clamp(floor(log2(L0/(uCellM*9.))+.5),0.,24.)); float lam=L0/exp2(float(k)); vec4 z=noised(uCell[k],uFrac[k]+rot(k)*P/lam,901u); float slope=length(vec2(hx,hy))/(uCellM*${SIDE}.);
  float keep=uKeep*(1.-.88*A.a)*(1.-smoothstep(.25,.5,A.b))*(1.-.75*clamp(A.g*1.2,0.,1.))*(1.+1.1*C.z)*(.12+1.9*smoothstep(-.25,.6,z.x))*smoothstep(1.3,.7,slope); if(uSeaOn>0.&&h<.03) keep=0.;
  vec3 tint=vec3(1); if(uTinted>0.){ vec2 dm=mapAt(offs(t,n),n); tint=textureLod(uSeen,(vec2(uBaseL)+uFracL+dm*uSize*.5+.5)/(uSize*.5),1.).rgb; tint*=tint; }
  o0=vec4(h,hx,hy,keep); o1=vec4(t,a,r.z); o2=vec4(tint,A.a); }`;
}
const WHERE = `
uniform sampler2D uS0,uS1,uS2,uSlot; uniform mat4 uVP; uniform float uK,uR,uCut,uFocal; layout(location=2) in uint aId;
const vec3 FA[18]=vec3[18](vec3(1,0,0),vec3(0,0,-1),vec3(0,1,0),vec3(-1,0,0),vec3(0,0,1),vec3(0,1,0),vec3(0,1,0),vec3(1,0,0),vec3(0,0,-1),vec3(0,-1,0),vec3(1,0,0),vec3(0,0,1),vec3(0,0,1),vec3(1,0,0),vec3(0,1,0),vec3(0,0,-1),vec3(-1,0,0),vec3(0,1,0));
vec3 at; mat3 turn; float rad; vec4 g,q; vec3 tint; float sand; float a;
bool stand(){ int slot=int(aId>>10u), cell=int(aId&1023u); ivec2 i=ivec2((slot&31)*${SIDE}+(cell&31),(slot>>5)*${SIDE}+(cell>>5)); g=texelFetch(uS0,i,0); q=texelFetch(uS1,i,0); vec4 c=texelFetch(uS2,i,0); a=q.z; if(a>=g.w) return false;
  vec4 u=texelFetch(uSlot,ivec2(0,slot),0), v=texelFetch(uSlot,ivec2(1,slot),0); int F=int(v.w)*3; float span=u.w; vec3 q0=v.xyz, d=(FA[F+1]*q.x+FA[F+2]*q.y)*span, w=q0+d; float l0=length(q0), l=length(w); vec3 n=w/l, o=d/l-q0*(dot(d,q0+w)/(l*l0*(l+l0)));
  float e=1e-3; vec3 tu=(FA[F+1]-n*dot(n,FA[F+1]))*span/l*uR+n*g.y, tv=(FA[F+2]-n*dot(n,FA[F+2]))*span/l*uR+n*g.z, G=normalize(cross(tu,tv)); G*=sign(dot(G,n));
  at=u.xyz+o*uR+n*g.x; rad=uR*span/${SIDE}.*${R0}/sqrt(1.-.75*fract(a*53.3)); float born=texelFetch(uSlot,ivec2(2,slot),0).x, px=2.*rad*uFocal/max(length(at),1e-3); rad*=smoothstep(uCut,uCut*1.5,px)*born; if(rad<=0.) return false;
  vec3 y=normalize(mix(n,G,.8)), x=normalize(cross(abs(y.y)<.9?vec3(0,1,0):vec3(1,0,0),y)), z=cross(x,y); float s=sin(q.w*6.2832+a*91.), k=cos(q.w*6.2832+a*91.); turn=mat3(x*k+z*s,y,z*k-x*s); tint=c.rgb; sand=c.a; return true; }`;
const STONE_VS = (H, OUT) => H + WHERE + `
layout(location=0) in vec4 aP; layout(location=1) in vec4 aN; ${OUT ? "out vec3 vP; out vec3 vN; out vec3 vL; out vec3 vO; out vec3 vUp; out vec4 vQ; out vec3 vTint; flat out mat3 vM;" : ""}
void main(){ if(!stand()){ gl_Position=vec4(2,2,2,1); return; } vec3 p=aP.xyz/16384.; float flat_=.72+.55*fract(a*17.7); p.y*=flat_; vec3 w=at+turn*(p*rad); gl_Position=uVP*vec4(w*uK,1); ${OUT ? "" : "gl_Position.z=max(gl_Position.z,-gl_Position.w);   // a stone nearer to the sun than the box of a cascade"}
  ${OUT ? "vP=w; vO=normalize(aN.xyz*vec3(1,1./flat_,1)); vN=turn*vO; vUp=turn[1]; vL=p*rad+fract(a*vec3(31.7,57.3,83.1))*7.; vQ=vec4(aP.w/16384.,p.y,a,rad); vTint=tint; vM=turn;" : ""} }`;
/* The ground right under a stone is darker: less of the sky reaches it. */
const FOOT_VS = H => H + WHERE + `out vec3 vF; void main(){ if(!stand()){ gl_Position=vec4(2,2,2,1); return; } vec2 c=vec2(gl_VertexID&1,gl_VertexID>>1)*2.-1.; vF=vec3(c*1.7,0.); vec3 w=at+turn*(vec3(c.x*1.7,.015,c.y*1.7)*rad); w-=normalize(w)*min(rad*.25,length(w)*.3); gl_Position=uVP*vec4(w*uK,1); }`;
const FOOT_FS = H => H + `in vec3 vF; layout(location=0) out vec4 o; void main(){ float d=length(vF.xy); o=vec4(vec3(1.-.52*(1.-smoothstep(.55,1.65,d))),1); }`;
const STONE_FS = (S) => S.HEAD + S.NOISE + S.LIGHT + S.CLOUD + `
in vec3 vP; in vec3 vN; in vec3 vL; in vec3 vO; in vec3 vUp; in vec4 vQ; in vec3 vTint; flat in mat3 vM; layout(location=0) out vec4 o;
uniform vec3 uSun,uCam,uStoneC,uFines; uniform sampler2D uSkyE; uniform sampler2DShadow uShadow; uniform mat4 uSM[3]; uniform vec3 uSR; uniform float uShadowOn,uPixel,uDust,uTinted,uAirless; uniform vec4 uGlow; uniform highp sampler2DArray uPatch; uniform ivec2 uSkin; uniform vec2 uSkinM;
vec3 gP;   // where the shadow is read: the map is too coarse for a small stone, it would lie in its own shadow
${S.SHADE.replace(/\bvP\b/g, "gP")}
void main(){ gP=vP+uSun*vQ.w*(1.-smoothstep(20.,90.,vQ.w/(length(vP)*uPixel))); vec3 up=normalize(vUp), O=normalize(vO), V=normalize(-vP); float d=length(vP), px=d*uPixel; vec3 A=abs(O); int ax=A.y>A.x&&A.y>A.z?1:A.x>A.z?0:2;
  vec3 X=ax==0?vec3(0,0,1):vec3(1,0,0), Y=ax==1?vec3(0,0,1):vec3(0,1,0); vec2 u=vec2(dot(vL,X),dot(vL,Y)), gx=vec2(dot(dFdx(vL),X),dot(dFdx(vL),Y)), gy=vec2(dot(dFdy(vL),X),dot(dFdy(vL),Y)); vec3 look=vec3(.5,1,.9); vec2 s=vec2(0);
  float k1=1.-smoothstep(.002,.008,px), k2=1.-smoothstep(.0003,.0012,px);
  if(k1>0.){ float m=uSkinM.x*.30; vec3 a=textureGrad(uPatch,vec3(u/m,uSkin.x*2),gx/m,gy/m).rgb, b=textureGrad(uPatch,vec3(u/m,uSkin.x*2+1),gx/m,gy/m).rgb; s+=(a.xy*2.-1.)*k1*.55; look=mix(look,b,k1*.8); }
  if(k2>0.){ float m=uSkinM.y; vec3 a=textureGrad(uPatch,vec3(u/m+.37,uSkin.y*2),gx/m,gy/m).rgb, b=textureGrad(uPatch,vec3(u/m+.37,uSkin.y*2+1),gx/m,gy/m).rgb; s+=(a.xy*2.-1.)*k2*.6; look.x*=mix(1.,b.x*2.,k2*.7); look.z*=mix(1.,b.z*1.1,k2*.6); }
  vec3 t=X*s.x-Y*s.y; t-=O*dot(t,O); vec3 N=normalize(vM*normalize(O-t)), G=normalize(vN);
  { float f=smoothstep(3.,16.,vQ.w*2./px); N=normalize(mix(up,N,.35+.65*f)); G=normalize(mix(up,G,.35+.65*f)); }   // a stone of a few pixels is mostly seen from its lit side
  float a=vQ.z, r=length(vP+uCam), mu=dot(up,uSun); vec3 T=transAt(max(r,uRg+1.),mu), skyE=texture(uSkyE,vec2(mu*.5+.5,.5)).rgb; float cs=1.; if(uDeck.w>0.&&mu>-.05) cs=${S.CLOUD.includes("cloudShade") ? "cloudShade(vP+uCam,uSun,px)" : "1.-(.72*smoothstep(.38,.85,coverAt(up,1.).x))*uCover"};
  vec3 fines=uTinted>0.?mix(uFines,vTint,.85):uFines, c=uStoneC*(uTinted>0.?mix(1.,dot(vTint,vec3(.33))/max(dot(uFines,vec3(.33)),.02),.5):1.); vec3 alb=c*(.70+.62*fract(a*29.3))*mix(vec3(1.05,1.,.93),vec3(.95,1.,1.06),fract(a*71.9))*clamp(look.x*2.,.3,2.2);
  float lie=smoothstep(.45,.95,dot(N,up))*uDust*(.4+.9*fract(a*11.3)), foot=1.-smoothstep(.0,.13,vQ.y); alb=mix(alb,fines,clamp(max(lie,foot*(.35+uDust*.5)),0.,.92));
  float ao=mix(.3,1.,vQ.x)*mix(.7,1.,look.z), day=smoothstep(-.02,.03,mu+max(r-uRg,0.)/uRg*2.), nl=dot(N,uSun), k=max(nl,0.)*smoothstep(-.12,.10,dot(G,uSun)), nv=max(dot(N,V),.02), hemi=.5+.5*dot(N,up), sh=k>0.&&day>0.?shade(G):0.; vec3 E=uSunE*T*day*cs;
  if(uAirless>0.) k=mix(k,2.*k/(k+nv+1e-3)*.72,.6*uAirless);
  vec3 L=alb/3.14159*(E*k*sh+mix(skyE,vec3(dot(skyE,vec3(.33))),.4)*(3.6+2.4*smoothstep(3.,.05,d))*mix(.35,1.,hemi)*mix(.72,1.,cs)*ao+(E*max(mu,0.)*.5+skyE*.4)*fines*(1.-hemi)*ao+E*max(mu,0.)*vec3(.115,.125,.075)*(1.-sh)*(1.-uAirless)*ao+E*max(mu,0.)*fines*.10*(1.-uAirless)*(1.-sh)*hemi*ao);
  vec3 H=normalize(V+uSun); L+=E*sh*k*pow(max(dot(N,H),0.),18.)*.03; L+=alb*uGlow.rgb*uGlow.a*mix(.30,1.,hemi)*ao+torchOn(vP,N,alb)*mix(.4,1.,ao);
  o=vec4(L,smoothstep(-.02,.035,vQ.y+(look.x-.5)*.05)); }`;

const sub = (a, b) => [a[0] - b[0], a[1] - b[1], a[2] - b[2]], dot = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2], unit = a => { const l = Math.hypot(...a) || 1; return a.map(v => v / l); }, cross = (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]];
const FACES = [[[1, 0, 0], [0, 0, -1], [0, 1, 0]], [[-1, 0, 0], [0, 0, 1], [0, 1, 0]], [[0, 1, 0], [1, 0, 0], [0, 0, -1]], [[0, -1, 0], [1, 0, 0], [0, 0, 1]], [[0, 0, 1], [1, 0, 0], [0, 1, 0]], [[0, 0, -1], [-1, 0, 0], [0, 1, 0]]];

// Metres on the ground (along t1 and t2) for a metre on the face of the cube, at a direction n.
function metric(n, F, U, V) { const T = A => sub(A, n.map(x => x * dot(n, A))).map(x => x * dot(n, F)), u = T(U), v = T(V), t1 = unit(u), t2 = cross(n, t1); return { t1, t2, J: [dot(u, t1), dot(u, t2), dot(v, t1), dot(v, t2)] }; }

class Ground {
  constructor(view, S) { // S: the shader pieces of orbit.js
    this.v = view; this.S = S; this.base = view.o.ground || HERE + "ground/"; this.ready = false; this.slots = new Map(); this.free = []; this.packs = []; this.waiting = []; this.lists = null;
    if (view.weak) { this.warmed = 9; return; }   // no stones: `places` is the whole shader of the heights once more
    view.program("places", S.QUAD_VS, placesFS(S.HEIGHT_FS)); view.program("stone", STONE_VS(S.HEAD, true), STONE_FS(S)); view.program("stoneDepth", STONE_VS(S.HEAD, false), S.HEAD + "void main(){}"); view.program("foot", FOOT_VS(S.HEAD), FOOT_FS(S.HEAD));
  }
  // The pictures and models for one body, fetched when the camera comes down to it.
  async load() {
    const v = this.v, gl = v.gl, g = v.g; if (this.asked === g) return; this.asked = g; this.ready = false; const get = async n => { const r = await fetch(this.base + n); if (!r.ok) throw new Error(n + ": " + r.status); return r; };
    try {
      const b = this.body = bodyOf(g), lib = this.lib = Macro() && await Macro().load().catch(e => (console.warn("ground.js: no materials close up:", e.message), null)); this.kinds = lib && materialsOf(g, b, lib); if (lib && !b.snow && ((g.shares || {}).ice > 0 || (g.warmC || [0])[0] < -2) && g.pressurePa >= 60) b.snow = lib.materials[this.kinds[3]].patch;
      const need = [...new Set([b.loose, b.plain, b.bare, ...b.hand, ...b.fine, b.snow, "rock", "crystal"].filter(Boolean))].sort((a, c) => FIRST.indexOf(a) - FIRST.indexOf(c)), size = v.mobile ? 512 : 1024, high = [...new Set([b.loose, b.plain, b.bare, ...b.hand].filter(Boolean))];
      const deepOf = async n => { const b = new Uint8Array(await new Response((await (await get(n + "_deep.bin")).blob()).stream().pipeThrough(new DecompressionStream("deflate"))).arrayBuffer()), m = b.length / 2, w = Math.sqrt(m), o = new Float32Array(m); for (let y = 0, i = 0; y < w; y++) for (let x = 0, a = 0; x < w; x++, i++) { a += (b[i] | b[m + i] << 8) << 16 >> 16; o[i] = a / 4095; } return o; };
      const [table, bin, deeps, ...pics] = await Promise.all([this.table || get("ground.json").then(r => r.json()), this.models ? null : get("stones.bin").then(async r => new Response((await r.blob()).stream().pipeThrough(new DecompressionStream("deflate"))).arrayBuffer()), Promise.all(high.map(deepOf)), ...need.flatMap(n => ["shape", "tone"].map(async k => createImageBitmap(await (await get(n + "_" + k + ".webp")).blob(), { colorSpaceConversion: "none", premultiplyAlpha: "none", resizeWidth: size, resizeHeight: size, resizeQuality: "high" })))]);
      if (v.dead || v.g !== g) return; this.table = table; if (bin) this.models = this.unpack(bin);
      if (this.patch) gl.deleteTexture(this.patch); this.patch = gl.createTexture(); gl.activeTexture(gl.TEXTURE0 + 15); gl.bindTexture(gl.TEXTURE_2D_ARRAY, this.patch); gl.texStorage3D(gl.TEXTURE_2D_ARRAY, Math.log2(size) - 1, gl.RGBA8, size, size, pics.length);
      for (let i = 0; i < pics.length; i++) { gl.activeTexture(gl.TEXTURE0 + 15); gl.bindTexture(gl.TEXTURE_2D_ARRAY, this.patch); gl.texSubImage3D(gl.TEXTURE_2D_ARRAY, 0, 0, 0, i, size, size, 1, gl.RGBA, gl.UNSIGNED_BYTE, pics[i]); pics[i].close(); if (!v.instant) await new Promise(r => setTimeout(r, 12)); if (v.dead || v.g !== g || this.asked !== g) return pics.slice(i + 1).forEach(p => p.close()); }   // one a frame: together they stop the picture
      gl.activeTexture(gl.TEXTURE0 + 15); gl.bindTexture(gl.TEXTURE_2D_ARRAY, this.patch); gl.generateMipmap(gl.TEXTURE_2D_ARRAY);
      gl.texParameteri(gl.TEXTURE_2D_ARRAY, gl.TEXTURE_MIN_FILTER, gl.LINEAR_MIPMAP_LINEAR); const an = gl.getExtension("EXT_texture_filter_anisotropic"); if (an) gl.texParameterf(gl.TEXTURE_2D_ARRAY, an.TEXTURE_MAX_ANISOTROPY_EXT, v.mobile ? 4 : 8);
      if (this.deep) gl.deleteTexture(this.deep); { const w = Math.sqrt(deeps[0].length); this.deep = gl.createTexture(); gl.bindTexture(gl.TEXTURE_2D_ARRAY, this.deep); gl.texStorage3D(gl.TEXTURE_2D_ARRAY, 8, gl.R16F, w, w, deeps.length); deeps.forEach((d, i) => gl.texSubImage3D(gl.TEXTURE_2D_ARRAY, 0, 0, 0, i, w, w, 1, gl.RED, gl.FLOAT, d)); gl.generateMipmap(gl.TEXTURE_2D_ARRAY); gl.texParameteri(gl.TEXTURE_2D_ARRAY, gl.TEXTURE_MIN_FILTER, gl.LINEAR_MIPMAP_LINEAR); }
      const id = n => n ? need.indexOf(n) : -1, G = g.ground; this.high = new Float32Array([b.loose, b.plain, b.bare, ...b.hand].flatMap(n => n ? [table[n].side, table[n].deep, table[n].middle, id(n) | high.indexOf(n) << 4] : [1, 0, 0, -1])); this.layers = new Float32Array(MOST * 4); this.stone = new Float32Array(MOST); this.sky = new Float32Array(MOST); need.forEach((n, i) => { const t = table[n]; this.layers.set([t.side, t.deep, t.middle, i], i * 4); this.stone[i] = t.stone; this.sky[i] = t.sky; });
      this.coat = new Int32Array([[b.loose, b.plain, b.bare], b.hand, b.fine].flat().map(id)); this.skin = [id("rock"), id("crystal")]; const lum = c => c[0] * .3 + c[1] * .59 + c[2] * .11, r = lum(G.rock) / Math.max(lum(G.soil), .01), keep = Math.min(1.25, Math.max(.8, r)) / Math.max(r, .01); this.colour = G.rock.map((c, i) => c * .5 + .5 * G.soil[i] * r); this.hue = this.colour.map((c, i) => c / Math.max(G.soil[i], .01) * keep);
      // What the colours of a patch make of the colour of the ground there; one on average.
      const kinds = [b.loose, b.plain, b.bare], bare = 1 - .75 * b.dust; this.palette = new Float32Array(kinds.flatMap((n, i) => { const P = lib && !["sand", "pebbles", "soil", "slabs", "rock", "regolith"].includes(n) ? Macro().palette(lib.materials[this.kinds[i]], g) : [0, .5, 1].map(a => this.hue.map(c => 1 + (c - 1) * a * bare)), a = table[n].stone * 2, k = P[0].map((_, j) => a < 1 ? P[0][j] + (P[1][j] - P[0][j]) * a : P[1][j] + (P[2][j] - P[1][j]) * (a - 1)); return P.flatMap(c => c.map((v, j) => v / Math.max(k[j], .004))); }));
      this.snow = lib ? id(b.snow) : -1; this.macros = lib && Macro().uniforms(lib, this.kinds); if (this.macros && v.mobile) for (let i = 0; i < 4; i++) this.macros.uMcT[i * 4] = 0;   // phones: no shadow of a grain on its neighbour
      const w = b.stones, sum = w.reduce((a, c) => a + c, 0); this.mix = []; w.forEach((n, k) => { for (let i = 0; i < Math.round(n / sum * 16); i++) this.mix.push(k * 4 + i % 4); }); this.drop(); this.since = v.time; this.ready = true; v.forget(.5); v.still = false; v.wake();
    } catch (e) { console.warn("ground.js: no details of the ground:", e.message); }
  }
  unpack(bin) {
    const gl = this.v.gl, d = new DataView(bin), n = d.getUint32(0, true), L = d.getUint32(4, true), out = []; let at = 8 + n * L * 8;
    for (let i = 0; i < n; i++) { out.push([]); for (let l = 0; l < L; l++) { const [nv, ni] = [0, 4].map(o => d.getUint32(8 + (i * L + l) * 8 + o, true)), vao = gl.createVertexArray(); gl.bindVertexArray(vao);
      const b = gl.createBuffer(), x = gl.createBuffer(); gl.bindBuffer(gl.ARRAY_BUFFER, b); gl.bufferData(gl.ARRAY_BUFFER, new Uint8Array(bin, at, nv * 12), gl.STATIC_DRAW); at += nv * 12; gl.enableVertexAttribArray(0); gl.vertexAttribPointer(0, 4, gl.SHORT, false, 12, 0); gl.enableVertexAttribArray(1); gl.vertexAttribPointer(1, 4, gl.BYTE, true, 12, 8);
      gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER, x); gl.bufferData(gl.ELEMENT_ARRAY_BUFFER, new Uint8Array(bin, at, ni * 2), gl.STATIC_DRAW); at += ni * 2 + (ni * 2) % 4; gl.enableVertexAttribArray(2); gl.vertexAttribDivisor(2, 1); out[i].push({ vao, count: ni }); } }
    this.foot = gl.createVertexArray(); gl.bindVertexArray(this.foot); gl.enableVertexAttribArray(2); gl.vertexAttribDivisor(2, 1); gl.bindVertexArray(null); return out;
  }
  // The first picture with a program waits until the driver has built it, up to a second: build them while the planet is far.
  warm() {
    const v = this.v, gl = v.gl, [n, target] = [["places", null], ["stoneDepth", v.shadowF], ["foot", v.sceneF], ["stone", v.sceneF]][this.warmed || 0] || []; if (!n) return false; if (!v.sceneF || !v.linked(n)) return true; this.warmed = (this.warmed || 0) + 1;
    if (!target) this.sheets(); const main = target === v.sceneF, vao = gl.createVertexArray(), b = gl.createBuffer(); gl.bindFramebuffer(gl.FRAMEBUFFER, target || this.atlasF); v.use(n); for (let i = 0; i < 15; i++) { gl.activeTexture(gl.TEXTURE0 + i); gl.bindTexture(gl.TEXTURE_2D, null); } if (v.cur.u.uShadow) v.tex("uShadow", v.shadowT);
    if (target) { gl.enable(gl.DEPTH_TEST); gl.bindVertexArray(vao); gl.bindBuffer(gl.ARRAY_BUFFER, b); gl.bufferData(gl.ARRAY_BUFFER, 64, gl.STATIC_DRAW); if (n !== "foot") { gl.enableVertexAttribArray(0); gl.vertexAttribPointer(0, 4, gl.SHORT, false, 12, 0); gl.enableVertexAttribArray(1); gl.vertexAttribPointer(1, 4, gl.BYTE, true, 12, 8); } gl.enableVertexAttribArray(2); gl.vertexAttribDivisor(2, 1); gl.vertexAttribIPointer(2, 1, gl.UNSIGNED_INT, 0, 0); } else { gl.disable(gl.DEPTH_TEST); gl.bindVertexArray(v.empty); }
    if (main) { gl.enable(gl.BLEND); if (n === "foot") { gl.depthMask(false); gl.blendFunc(gl.DST_COLOR, gl.ZERO); } else gl.blendFunc(gl.SRC_ALPHA, gl.ONE_MINUS_SRC_ALPHA); }
    if (n === "foot") gl.drawArraysInstanced(gl.TRIANGLE_STRIP, 0, 4, 1); else if (target) gl.drawArraysInstanced(gl.TRIANGLES, 0, 3, 1); else { gl.viewport(0, 0, 1, 1); gl.drawArrays(gl.TRIANGLES, 0, 3); }   // all numbers are zero: nothing is seen
    gl.disable(gl.BLEND); gl.depthMask(true); gl.disable(gl.DEPTH_TEST); gl.bindVertexArray(null); gl.deleteVertexArray(vao); gl.deleteBuffer(b); return true;
  }
  sheets() { const v = this.v, gl = v.gl; if (!this.atlas) { this.atlas = [gl.RGBA32F, gl.RGBA32F, gl.RGBA16F].map(f => v.texture(32 * SIDE, ROWS * SIDE, f, 0, 0, null, { nearest: true })); this.atlasF = v.target(this.atlas); } }
  drop() { this.slots.clear(); this.free = [...Array(SLOTS).keys()].reverse(); this.lists = null; this.key = null; }
  // Where the eye is on the lattices, in doubles; once a frame, before anything is drawn.
  aim() {
    const v = this.v, g = v.g, R = v.R, e = v.eye; this.on = false; if (!g.rocky || v.altitude > 2e4 || v.orbit) return; this.load(); if (!this.ready || this.asked !== g) return; this.on = true; this.collect();
    const n = this.up = unit(e); let f = 0, best = -9; FACES.forEach((F, i) => { const d = dot(F[0], n); if (d > best) { best = d; f = i; } }); const F = FACES[f], a = dot(n, F[1]) / best, b = dot(n, F[2]) / best, l = Math.hypot(1, a, b); this.face = f; this.ab = [a, b]; this.l = l;
    const { t1, t2, J } = metric(n, F[0], F[1], F[2]), q = J[0] * J[3] - J[1] * J[2]; this.t1 = t1; this.t2 = t2; this.J = J; this.Ji = [J[3] / q, -J[1] / q, -J[2] / q, J[0] / q];
    const at = [a * R, b * R, Math.hypot(...e) - R]; this.lb = new Int32Array(15); this.lf = new Float32Array(15); [...STEPS, ...WIDE].forEach((s, i) => at.forEach((x, k) => { const c = Math.floor(x / s); this.lb[i * 3 + k] = c | 0; this.lf[i * 3 + k] = x / s - c; }));
    if (this.macros) { const c = GenesisMacroEngine.block; this.mb = new Int32Array(3); this.mf = new Float32Array(3); at.forEach((x, k) => { const i = Math.floor(x / c); this.mb[k] = i | 0; this.mf[k] = x - i * c; }); }
    const age = v.instant ? 1 : Math.min(1, (v.time - this.since) / .8); this.macro = age; if (age < 1) v.fading = true; if (!v.weak) this.scatter();
  }
  foothold(rel) { return [0, 1, 2].map(i => rel[i] + this.v.eye[i] - (this.up || [0, 0, 0])[i] * this.v.R); }   // of a tile's corner, from the point under the eye
  // For the shader of the heights: where the tile's corner is on the same lattices.
  relief(t) {
    const v = this.v, gl = v.gl, u = v.cur.u, on = this.ready && this.asked === v.g; v.f("uGndOn", on ? 1 : 0); v.tex("uGndDeep", on ? this.deep : null, gl.TEXTURE_2D_ARRAY); if (!on || !u.uGndL) return;
    const n = unit(t.q0), N = cross(t.U, t.V), J = metric(n, dot(N, t.q0) < 0 ? N.map(x => -x) : N, t.U, t.V).J, b = [], f = [], s = []; for (const c of STEPS.slice(0, 2)) { for (const A of [t.U, t.V]) { const x = dot(t.q0, A) * v.R / c, i = Math.floor(x); b.push(i | 0); f.push(x - i); } s.push(t.span * v.R / c); }
    gl.uniform4fv(u.uGndL, this.high); gl.uniform2iv(u.uGndB, b); gl.uniform2fv(u.uGndF, f); gl.uniform1fv(u.uGndS, s); gl.uniformMatrix2fv(u.uGndJ, false, J);
  }
  tile(t) { const v = this.v; if (!this.on) return; v.v3("uGndQ", t.q0); v.v3("uGndU", t.U); v.v3("uGndV", t.V); v.f("uGndSpan", t.span); v.f("uGndR", v.R); v.v3("uGndFoot", this.foothold([0, 1, 2].map(i => t.n0[i] * v.R - v.eye[i]))); }
  uniforms() { // for the shader that holds GLSL
    const v = this.v, gl = v.gl, u = v.cur.u; v.f("uMacro", this.on ? this.macro : 0); v.tex("uPatch", this.on ? this.patch : null, gl.TEXTURE_2D_ARRAY); if (!this.on || !u.uLayer) return;
    gl.uniform4fv(u.uLayer, this.layers); gl.uniform3iv(u.uCoat, this.coat); gl.uniform1fv(u.uStone, this.stone); gl.uniform1fv(u.uSkyM, this.sky); v.v3("uT1", this.t1); v.v3("uT2", this.t2); v.v3("uT3", this.up); gl.uniform3fv(u.uGndPal, this.palette); v.f("uGndMc", this.macros ? 1 : 0); if (this.macros) { Macro().bind(gl, u, this.macros); gl.uniform3iv(u.uGndMb, this.mb); gl.uniform3fv(u.uGndMf, this.mf); gl.uniform1i(u.uGndSnow, this.snow); } gl.uniformMatrix2fv(u.uJ, false, this.J); gl.uniformMatrix2fv(u.uJi, false, this.Ji); gl.uniform3iv(u.uLb, this.lb); gl.uniform3fv(u.uLf, this.lf);
  }
  /* ----- which stones stand around the eye; sorted anew every fourth frame at most, the margins of the view cover the rest ----- */
  scatter() {
    const v = this.v, R = v.R, cut = this.cut = v.focal / (v.mobile ? 250 : 520), hash = (x, y, z, s) => { let h = Math.imul(s, 0x9E3779B1); h = Math.imul(h ^ x, 0x85EBCA77); h ^= h >>> 15; h = Math.imul(h ^ y, 0xC2B2AE3D); h ^= h >>> 13; h = Math.imul(h ^ z, 0x27D4EB2F); h ^= h >>> 16; return (Math.imul(h, 0x165667B1) ^ h >>> 11) >>> 0; };
    const key = [...v.eye, ...v.axes.z, v.focal], old = this.key; this.tick = (this.tick || 0) + 1; const moved = !old || Math.hypot(key[0] - old[0], key[1] - old[1], key[2] - old[2]) > v.altitude * .02 || Math.hypot(key[3] - old[3], key[4] - old[4], key[5] - old[5]) > .03 || key[6] !== old[6];
    this.rest = (this.rest || 0) - 1; if (!v.instant && this.rest > 0 || !moved && !this.missing && !this.young) { if (moved || this.missing || this.young) v.fading = true; return this.sheet(); } this.rest = 4; this.key = key; this.missing = 0; this.young = false; const want = [], cam = v.eye;
    for (let level = 4; level < 30; level++) {
      const cell = 2 * R / 2 ** level / SIDE; if (cell > (this.body.largest || 28)) continue; if (cell < .13) break; const reach = 4 * R0 * cell * v.focal / cut; if (v.altitude > reach) continue; const span = 2 / 2 ** level, wide = reach / R * this.l * this.l * 1.1, n = 2 ** level;
      FACES.forEach((F, f) => { const c = dot(this.up, F[0]); if (c < .4) return; const a = dot(this.up, F[1]) / c, b = dot(this.up, F[2]) / c; if (Math.abs(a) > 1 + wide || Math.abs(b) > 1 + wide) return; const lim = x => Math.min(n - 1, Math.max(0, x));
        for (let y = lim(Math.floor((b - wide + 1) / span)); y <= lim(Math.floor((b + wide + 1) / span)); y++) for (let x = lim(Math.floor((a - wide + 1) / span)); x <= lim(Math.floor((a + wide + 1) / span)); x++) {
          const id = f + "/" + level + "/" + x + "/" + y; let s = this.slots.get(id); const t = s ? s.t : v.tile(f, level, x, y, null), h = s && s.h !== undefined ? s.h : v.ground, rel = [0, 1, 2].map(i => t.c[i] * (R + h) - cam[i]), d = Math.hypot(...rel); if (d - t.rad > reach) continue; let out = false; for (const p of v.planes) if (dot(p, rel) + p[3] < -t.rad * 1.3 - Math.min(200, d * .3)) { out = true; break; } if (out) continue;
          if (s) { s.used = this.tick; s.rel = rel; s.d = d; continue; } want.push({ id, t, d: d / t.rad, level, cell, f, x, y }); } });
    }
    want.sort((a, b) => a.d - b.d); let room = v.instant ? 1e9 : v.mobile ? 6 : 24;
    for (const w of want) { if (!room--) { this.missing = want.length; v.fading = true; break; }
      if (!this.free.length) { const l = [...this.slots.values()].filter(s => s.used < this.tick).sort((a, b) => a.used - b.used).slice(0, 48); if (!l.length) break; for (const s of l) { this.slots.delete(s.id); this.free.push(s.i); } }
      const s = { id: w.id, i: this.free.pop(), t: w.t, used: this.tick, d: w.d * w.t.rad, h: v.ground, born: v.instant ? -9 : v.time, r: [], n: 0 }; const ids = new Uint32Array(SIDE * SIDE), r = new Float32Array(SIDE * SIDE), shape = new Uint8Array(SIDE * SIDE), px = new Float32Array(SIDE * SIDE * 2), rnd = new Float32Array(SIDE * SIDE); let n = 0;
      for (let y = 0; y < SIDE; y++) for (let x = 0; x < SIDE; x++) { const h = hash(w.x * SIDE + x, w.y * SIDE + y, w.f, w.level * 31 + 7), a = ((Math.imul(h ^ h >>> 13, 0x5bd1e995) >>> 8) & 0xffff) / 65535; if (a >= KEEP * this.body.stony) continue; rnd[n] = a; ids[n] = s.i << 10 | y * SIDE + x; r[n] = R0 * w.cell / Math.sqrt(1 - .75 * (a * 53.3 % 1)); shape[n] = this.mix[Math.floor(a * 977) % this.mix.length]; px[n * 2] = (x + .5 + ((h & 1023) / 1023 - .5) * .8) / SIDE; px[n * 2 + 1] = (y + .5 + ((h >>> 10 & 1023) / 1023 - .5) * .8) / SIDE; n++; }
      Object.assign(s, { ids, r, shape, px, n, rnd, cell: w.cell, up: new Float32Array(SIDE * SIDE), known: false }); this.slots.set(w.id, s); this.bake(s, w); }
    // Sort what stands near by model and by detail.
    const N = this.models.length, lists = this.lists = Array.from({ length: N * 5 }, () => []), feet = this.feet = []; let big = 0;
    for (const s of this.slots.values()) { if (s.used !== this.tick || !s.known) continue; const t = s.t, o = [0, 1, 2].map(i => t.n0[i] * (R + s.h) - cam[i]), l = Math.hypot(...t.q0), du = t.U.map((x, i) => (x - t.n0[i] * dot(t.n0, t.U)) * t.span / l * R), dv = t.V.map((x, i) => (x - t.n0[i] * dot(t.n0, t.V)) * t.span / l * R), F = 2 * v.focal, least = cut * .8;
      for (let k = 0; k < s.n; k++) { const a = s.px[k * 2], b = s.px[k * 2 + 1], x = o[0] + du[0] * a + dv[0] * b, y = o[1] + du[1] * a + dv[1] * b, z = o[2] + du[2] * a + dv[2] * b, p = s.r[k] * F / Math.sqrt(x * x + y * y + z * z); if (p < least) continue; lists[s.shape[k] * 5 + (p < 8 ? 0 : p < 22 ? 1 : p < 70 ? 2 : p < 240 ? 3 : 4)].push(s.ids[k]); if (p > 9) feet.push(s.ids[k]); } }
    const gl = v.gl, all = lists.flat(); this.first = []; let c = 0; lists.forEach(l => { this.first.push(c); c += l.length; }); this.feetAt = c; this.count = c; const data = new Uint32Array(c + feet.length); data.set(all); data.set(feet, c); this.ids = this.ids || gl.createBuffer(); gl.bindBuffer(gl.ARRAY_BUFFER, this.ids); gl.bufferData(gl.ARRAY_BUFFER, data, gl.DYNAMIC_DRAW); this.sheet();
  }
  sheet() { // where every tile of stones is this frame, seen from the eye
    const v = this.v, gl = v.gl, d = this.info = this.info || new Float32Array(SLOTS * 12); for (const s of this.slots.values()) { if (s.used < this.tick - 1 && !this.lists) continue; const t = s.t, k = s.i * 12; for (let i = 0; i < 3; i++) { d[k + i] = t.n0[i] * v.R - v.eye[i]; d[k + 4 + i] = t.q0[i]; } d[k + 3] = t.span; d[k + 7] = t.face; const age = v.instant ? 1 : (v.time - s.born) / .45; if (age < 1) v.fading = true; d[k + 8] = Math.min(1, Math.max(.02, age)); }
    if (!this.infoT) this.infoT = v.texture(3, SLOTS, gl.RGBA32F, 0, 0, null, { nearest: true }); gl.activeTexture(gl.TEXTURE0 + 15); gl.bindTexture(gl.TEXTURE_2D, this.infoT); gl.texSubImage2D(gl.TEXTURE_2D, 0, 0, 0, 3, SLOTS, gl.RGBA, gl.FLOAT, d);
  }
  bake(s, w) {
    const v = this.v, gl = v.gl, g = v.g, t = v.place(s.t); this.sheets();
    gl.bindFramebuffer(gl.FRAMEBUFFER, this.atlasF); gl.disable(gl.DEPTH_TEST); gl.disable(gl.BLEND); gl.disable(gl.CULL_FACE); gl.bindVertexArray(v.empty); const x = (s.i & 31) * SIDE, y = (s.i >> 5) * SIDE; gl.viewport(x, y, SIDE, SIDE);
    v.heightPass(t, w.cell * .04, "places"); const u = v.cur.u; v.f("uFlat", 1); gl.uniform4i(u.uWho, w.x * SIDE, w.y * SIDE, w.f, w.level); gl.uniform2i(u.uAt, x, y); v.f("uCellM", w.cell); v.f("uKeep", this.body.stony * Math.min(1, (w.cell / .3) ** -.28)); v.f("uTinted", v.seen ? 1 : 0); v.tex("uSeen", v.sTex); gl.drawArrays(gl.TRIANGLES, 0, 3);
    // Which places really hold a stone, and how high the ground is there, comes back some frames later.
    gl.readBuffer(gl.COLOR_ATTACHMENT0); if (v.instant || v.o.manual) { const a = new Float32Array(SIDE * SIDE * 4); gl.readPixels(x, y, SIDE, SIDE, gl.RGBA, gl.FLOAT, a); this.know(s, a); return; }
    const b = this.packs.pop() || gl.createBuffer(); gl.bindBuffer(gl.PIXEL_PACK_BUFFER, b); gl.bufferData(gl.PIXEL_PACK_BUFFER, SIDE * SIDE * 16, gl.STREAM_READ); gl.readPixels(x, y, SIDE, SIDE, gl.RGBA, gl.FLOAT, 0); gl.bindBuffer(gl.PIXEL_PACK_BUFFER, null); this.waiting.push({ b, s, sync: gl.fenceSync(gl.SYNC_GPU_COMMANDS_COMPLETE, 0) });
  }
  collect() { const gl = this.v.gl; while (this.waiting.length) { const q = this.waiting[0]; if (gl.getSyncParameter(q.sync, gl.SYNC_STATUS) !== gl.SIGNALED) { this.v.fading = true; break; } this.waiting.shift(); gl.deleteSync(q.sync); const a = this.back = this.back || new Float32Array(SIDE * SIDE * 4); gl.bindBuffer(gl.PIXEL_PACK_BUFFER, q.b); gl.getBufferSubData(gl.PIXEL_PACK_BUFFER, 0, a); gl.bindBuffer(gl.PIXEL_PACK_BUFFER, null); this.packs.push(q.b); if (this.slots.get(q.s.id) === q.s) this.know(q.s, a); } }
  know(s, a) { let n = 0, h = 0; const sites = (window.GenesisLayers || {}).sites, bare = sites && sites.bare ? sites.bare(s.t, this.v.R) : null;   // no boulder under the feet of a craft (sites.js)
    for (let k = 0; k < s.n; k++) { const p = (s.ids[k] & 1023) * 4; if (s.rnd[k] >= a[p + 3] || bare && bare(s.px[k * 2], s.px[k * 2 + 1], s.r[k])) continue; s.ids[n] = s.ids[k]; s.r[n] = s.r[k]; s.shape[n] = s.shape[k]; s.px[n * 2] = s.px[k * 2]; s.px[n * 2 + 1] = s.px[k * 2 + 1]; s.up[n] = a[p]; h += a[p]; n++; } s.n = n; if (n) s.h = h / n; s.known = true; s.born = this.v.instant ? -9 : this.v.time; this.young = true; }
  // How far the top of a stone stands above the ground at a direction from the middle of the planet: the eye stays out of it.
  top(dir) {
    if (!this.on) return 0; const R = this.v.R; let best = 0; for (const s of this.slots.values()) { if (!s.known || !s.n) continue; const t = s.t, w = dot(dir, FACES[t.face][0]); if (w <= 0) continue; const u = (dot(dir, t.U) / w + 1) / t.span - t.x, y = (dot(dir, t.V) / w + 1) / t.span - t.y; if (u < -.03 || u > 1.03 || y < -.03 || y > 1.03) continue; const l = Math.hypot(...t.q0), side = R * t.span / l;
      for (let k = 0; k < s.n; k++) { const d = Math.hypot(s.px[k * 2] - u, s.px[k * 2 + 1] - y) * side / (s.r[k] * 1.08); if (d < 1) best = Math.max(best, s.r[k] * .95 * Math.sqrt(1 - d * d * d * d)); } } return best;
  }
  draw(VP, K, main) {
    if (!this.on || !this.lists || !this.count) return; const v = this.v, gl = v.gl, g = v.g, set = () => { v.m4("uVP", VP); v.f("uK", K); v.f("uR", v.R); v.f("uCut", this.cut); v.f("uFocal", v.focal); ["uS0", "uS1", "uS2"].forEach((n, i) => v.tex(n, this.atlas[i])); v.tex("uSlot", this.infoT); }, id = at => { gl.bindBuffer(gl.ARRAY_BUFFER, this.ids); gl.vertexAttribIPointer(2, 1, gl.UNSIGNED_INT, 0, at * 4); };
    if (main) {
      gl.enable(gl.BLEND); gl.depthMask(false); gl.blendFunc(gl.DST_COLOR, gl.ZERO); v.use("foot"); set(); gl.bindVertexArray(this.foot); id(this.feetAt); if (this.feet.length) gl.drawArraysInstanced(gl.TRIANGLE_STRIP, 0, 4, this.feet.length); gl.depthMask(true);
      gl.blendFunc(gl.SRC_ALPHA, gl.ONE_MINUS_SRC_ALPHA); v.use("stone"); v.air(); v.cloudUniforms(); v.v3("uSun", v.sunDir); v.v3("uCam", v.eye); v.f("uPixel", 1 / v.focal); v.tex("uSkyE", v.skyE); v.tex("uShadow", v.shadowT); v.f("uShadowOn", v.shadowOn ? 1 : 0); v.v3("uSR", v.SR); v.v3("uSB", v.SB); if (v.SM.length && v.cur.u.uSM) gl.uniformMatrix4fv(v.cur.u.uSM, false, v.SM);
      v.v3("uStoneC", this.colour); v.v3("uFines", g.ground.soil); v.f("uDust", this.body.dust); v.f("uTinted", v.seen ? 1 : 0); v.f("uAirless", g.pressurePa < 2000 ? 1 : 0); v.f("uGlow", ...(v.glow || [0, 0, 0, 0])); v.tex("uPatch", this.patch, gl.TEXTURE_2D_ARRAY); gl.uniform2i(v.cur.u.uSkin, ...this.skin); v.f("uSkinM", this.layers[this.skin[0] * 4], this.layers[this.skin[1] * 4]);
    } else v.use("stoneDepth"); set();
    this.lists.forEach((l, i) => { const lod = i % 5; if (!l.length || !main && lod < 1) return; const m = this.models[i / 5 | 0][main ? lod : Math.min(lod, 3)]; gl.bindVertexArray(m.vao); id(this.first[i]); gl.drawElementsInstanced(gl.TRIANGLES, m.count, gl.UNSIGNED_SHORT, 0, l.length); }); gl.bindVertexArray(null); if (main) gl.disable(gl.BLEND);
  }
}
if (typeof window !== "undefined") {
  window.GenesisGround = { get GLSL() { return GLSL(); }, Ground, bodyOf, materialsOf };
  (window.GenesisLayers = window.GenesisLayers || {}).ground = {
    order: 50, glsl: { "height.head": RELIEF, "height.end": RELIEF_END, get "mesh.head"() { return GLSL(); }, "mesh.surface": "  ground(up,N,alb,mat,ao,lit,uSun);" },
    ready(v, shaders) { v.near = new Ground(v, shaders); },
    aim(v) { v.near.aim(); }, top: (v, dir) => v.near.top(dir), bind(v, stage, t) { if (stage === "mesh") v.near.uniforms(); if (stage === "height") v.near.relief(t); }, tile(v, t) { v.near.tile(t); },
    shadow(v, m, i) { if (i < 2) v.near.draw(m, 1, false); }, draw(v) { v.near.draw(v.VP, v.K, true); }, warm: v => v.near.warm(),
  };
}
})();
