/* GENESIS forest: the trees and the grass of orbit.js, from the grass at your feet to the woods on the horizon.
 *
 *   where      a field of density (glsl "height.land"): the model's share of trees, broken into groves and glades, more
 *              in hollows and along rivers, less on steep ground, none where the summer is too cold. Trees are points of a
 *              jittered lattice fixed to the planet, each with a number of its own, and one stands where its number is
 *              below the density. So the same trees stand at every distance, and nothing depends on the zoom.
 *   which      a main kind from the planet's plan and one or two companions in groves of their own; age in patches,
 *              younger trees at the edge of a wood, saplings and bushes between the grown ones
 *   how        near: models in three levels; further: one card a tree, photographed from its model when it loads, with the
 *              same light; past that the ground takes on the crowns, pixel by pixel, as the cards shrink away
 *
 * View options for tests: treeDetail and treeReach multiply how far models and cards go.
 * Models: tools/plants/pack.py (Terra of the engine: oak, spruce, shrub) and tools/blender/plants.py (palm, tufts).
 * They hold no colour: that is the planet's. orbit.js loads this file as a layer (LAYERS there). */
(function () {
"use strict";
const install = kit => {
const { INNER, EDGE, L0, HERE, HEAD, NOISE, PLACE, LIGHT, CLOUD, SHADE, flat, ROT, FACES, TAU, rotK, dot, add, len, unit, mulS, clamp, mix, smooth } = kit;
const WITH = { oak: [["spruce", .20, 1.1, .8, .84], ["shrub", .14, .22, .5, 1.05]], spruce: [["oak", .16, .8, .95, 1.12], ["shrub", .14, .18, .7, 1.1]], palm: [["shrub", .30, .28, .75, .95]], shrub: [] };   // who grows with whom: share, height and crown against the main kind, tint
const UNDER = 5;                                       // saplings are drawn as cards up to 1/5 of the way
const COARSE = `float coarse(float d){ return uShadowOn<.5?1.:smoothstep(uSR.y*.55,uSR.y*1.15,d); }`;   // where shadow maps no longer hold a tree
// The ground's part: where trees may stand, the floor of the wood, and its crowns where trees are too small to draw.
const GLSL = {
  "height.head": `uniform vec3 uWoodTemp;   // coldest and warmest place in the warm month, degrees a kilometre`,
  "height.land": `
  if(uPlants>0.&&life.r>.02&&deep<1.){ int k=int(clamp(floor(log2(${L0}./(uTreeM*1.7))+.5),0.,24.)); float grove=0., lost=0.;
    for(int j=8;j>=2;j-=2){ int q=max(k-j,0); float lam=${L0}./exp2(float(q)), a=j==8?.35:j==6?.50:j==4?.50:.38, w=smoothstep(2.,4.5,lam/uTexel); if(w>0.) grove+=a*w*noised(uCellW[q],uFracW[q]+rot(q)*(P+warp)/lam,77u+uint(j)).x; lost+=a*(1.-w)*.35; }
    float river=uSeaOn>0.?exp(-pow((coarse-h*.55)/(10.+.06*h),2.))*smoothstep(12.,60.,h)*(1.-uLandOn):0., moist=clamp(-cav*.45,-.12,.30)+.28*river;
    float e=.16+lost; keep=smoothstep(-e,e,grove+(life.r-.42)*1.25+moist)*mix(.5,1.,life.r)*(1.-smoothstep(.55,1.0,steep))+.03*life.r;
    // The line of trees on a mountain: the warm month cools with height above what the map knows; wind and snow fray it.
    float warm=mix(uWoodTemp.x,uWoodTemp.y,gr.g), limit=min(7.,warm-3.); keep*=smoothstep(limit-2.,limit+2.,warm-uWoodTemp.z*(coarse-max(hMap,0.))/1000.+grove*2.5);
    if(uSeaOn>0.) keep*=smoothstep(3.,8.,coarse+fine-level); }`,
  "color.land": `
    { float wood=B.x*uPlants; vec3 litter=uSoil*.42+uLeaf*.12, shoots=mix(uLeaf,uHerb,.3)*.36+uSoil*.05;   // leaf litter under a few trees, undergrowth in a closed wood
      col=mix(col,mix(litter,shoots,smoothstep(.3,.8,wood+mott*.2))*(1.+n3*.35+n4*.35),.85*smoothstep(0.,.55,wood)); }`,
  "mesh.vertex.head": `uniform sampler2D uTK; uniform vec2 uWoodReach; uniform float uWoodTall;`,
  "mesh.vertex": `  if(uWoodTall>0.) h+=uWoodTall*texelFetch(uTK,ivec2(aT.xy*${INNER}.+.5)+${EDGE},0).r*smoothstep(uWoodReach.x,uWoodReach.y,length(uRel+d*(uR+uBase)+n*h));   // a far wood still stands above the plain`,
  "mesh.head": `uniform sampler2D uTK,uPK; uniform vec2 uWoodReach; uniform vec4 uWoodLeaf; uniform float uWoodCrown;
${COARSE}`,
  "mesh.surface": `
  if(uWoodLeaf.a>0.&&mat>.3){ float away=length(vP), far=smoothstep(uWoodReach.x,uWoodReach.y,away), dim=coarse(away)*(1.-far);
    if(far>0.||dim>0.){ float k=texture(uTK,u).r; if(uFade<1.) k=mix(texture(uPK,((uPar.xy+vT*uPar.z)*${INNER}.+${EDGE}.+.5)/${kit.TEX}.).r,k,uFade);
      alb*=1.-.6*dim*smoothstep(0.,.8,k);
      if(k>.004&&far>0.){ float cover=(1.-exp(-1.5*k/clamp(dot(up,V),.22,1.)))*far; vec3 bump=vec3(0); float light=0.;
        for(int i=0;i<3;i++){ float lam=uWoodCrown*(i==0?1.3:i==1?3.7:11.), w=smoothstep(1.5,4.,lam/(away*uPixel)); if(w>0.){ vec4 z=noised(ivec3(i*31),(vP+uAnchorF)/lam,uint(91+i)); bump+=z.yzw*w*(i==0?.55:.3); light+=z.x*w*(i==0?.6:.22); } }
        alb=mix(alb,uWoodLeaf.rgb*(1.+light),cover); N=normalize(mix(N,normalize(up+N*.6-(bump-up*dot(bump,up))*.7),cover)); } } }`,
};
const PLANT_VS = HEAD + NOISE + PLACE + `
layout(location=0) in vec4 aP; layout(location=1) in vec4 aO; layout(location=2) in vec4 aI; layout(location=3) in vec2 aT; layout(location=4) in vec4 aN; layout(location=5) in vec4 aD;   // see tools/blender/plants.py; aI: place on the tile, size, seed
uniform float uBase; uniform sampler2D uTH,uTN,uTC,uTK; uniform mat4 uVP; uniform vec3 uRel; uniform vec4 uFace; uniform float uK,uTime,uGrass,uTall,uRange,uGrow,uWind; uniform vec2 uModel; uniform vec4 uForm; uniform int uTile;
out vec3 vP; out vec3 vN; out vec3 vD; out vec3 vUp; out vec4 vQ; out vec3 vTint; out float vAo;
void main(){
  vec2 t; float a; if(uGrass>0.){ uint h=hsh(ivec3(gl_InstanceID,uTile,7),51u); vec3 r=h3(h); t=r.xy; a=h1(h); } else { t=aI.xy; a=fract(aI.w)*1.0002; }
  ivec2 at=ivec2(t*${INNER}.+.5)+${EDGE}; vec4 g=texelFetch(uTN,at,0); vec3 n; vec3 d=offs(t,n); float h=texelFetch(uTH,at,0).r;
  vec3 e=normalize(abs(n.y)<.99?vec3(n.z,0,-n.x):vec3(1,0,0)), f=cross(n,e), b=uRel+d*(uR+uBase)+n*h, up=n; float dist=length(b);
  float yaw=a*39.7, c=cos(yaw), s=sin(yaw); vec3 x=e*c+f*s, z=f*c-e*s; mat3 M=mat3(x,up,z); vec3 p, q;
  float gust=noised(ivec3(0),vec3(dot(b,e)*.05+uTime*.45,dot(b,f)*.05,uTime*.13),5u).x*uWind, flut=sin(uTime*(3.1+aP.w*4.)+aP.w*60.+a*30.)*uWind;
  if(uGrass>0.){ // crossed cards of a tuft, bent by their own weight and the wind
    float on=g.a>.5&&g.a<.8?1.:g.a>.2&&g.a<.5?step(a,.45):g.a>.9?step(a,.5)*.62:0.; float far=smoothstep(uRange*.25,uRange,dist), size=uTall*(.62+.75*fract(a*7.1))*on*(1.-smoothstep(uRange*.7,uRange,dist)*.9)*uGrow*mix(1.,1.25,far);
    float kind=fract(a*23.7); kind=g.a>.9?(kind<.55?1.:3.):kind<.44?0.:kind<.86?1.:kind<.94?2.:3.; vec3 r=x*aP.x+z*aP.z;
    p=b+(r*1.12+up*(aP.y*1.02-.03))*size+(e*(gust*.8+flut*.08)+x*(fract(a*3.7)-.5)*.6)*aP.y*aP.y*size*.45; if(size<=.002) p=b;
    vN=normalize(up+M*aN.xyz*.35); vD=up; vec3 gc=texelFetch(uTC,at,0).rgb; vTint=gc*gc*(.82+.36*fract(a*17.3)); vAo=mix(.42,1.05,aP.y); vQ=vec4((aT.x/65535.+kind)*.25,aT.y/65535.*.25+.5,2.,a);
  } else {
    float keep=texelFetch(uTK,at,0).r, on=step(a+.002,keep), young=mix(.45,1.,smoothstep(0.,.25,keep-a)), H=uForm.x*mix(.42,1.16,aI.z)*young, W=uForm.y*mix(.5,1.28,aI.z)*young, k=H/uModel.x, l=clamp(W/uModel.y,.2,1.6); vec3 o=aO.xyz/8192.;
    vec3 pl=aP.xyz*2.*vec3(W,H,W); if(aO.w<.5) q=M*(pl+o*k); else if(aO.w<1.5) q=M*(pl+o*l);
    else { vec3 m=b+M*pl, v=uFace.w>0.?uFace.xyz:normalize(m), r1=normalize(cross(v,up+.001)), u1=cross(r1,v); q=M*pl+(r1*o.x+u1*o.y)*l; vD=r1*-aD.y+u1*aD.x; }
    if(aO.w<1.5) vD=M*aD.xyz;
    float sway=aD.w; q+=e*gust*H*.014*(pl.y/H)*(pl.y/H)+(x*flut+up*flut*.6)*sway*.022*step(.5,aO.w);
    vN=normalize(M*aN.xyz); vQ=vec4(aO.w<.5?aT*uForm.w:aT/65535.,step(.5,aO.w)*(aO.w<1.5?1.:1.5),aP.w); vTint=vec3(.80+.4*fract(a*17.3))*uForm.z*(.86+.28*fract(aP.w*31.7)); vAo=aN.w;
    p=b+q*on*uGrow; }
  vP=p; vUp=up; gl_Position=uVP*vec4(p*uK,1); if(uGrass<=0.&&texelFetch(uTK,at,0).r<a+.002) gl_Position=vec4(2,2,2,1); }`;
const LEAVES = `
in vec3 vP; in vec3 vN; in vec3 vD; in vec3 vUp; in vec4 vQ; in vec3 vTint; in float vAo; uniform sampler2D uLeaves;
vec4 spray(){ vec4 c=texture(uLeaves,vQ.xy); vec2 w=fwidth(vQ.xy)*float(textureSize(uLeaves,0).x); float lod=max(0.,log2(max(w.x,w.y))); c.a*=1.+lod*.22; return c; }`;   // small pictures of leaves average to air: keep the crown closed
const PLANT_DEPTH_FS = HEAD + LEAVES + `void main(){ if(vQ.z>.5){ if(spray().a<.5) discard; vec2 q=floor(vQ.xy*(vQ.z>1.2?72.:40.)); if(fract(sin(dot(q,vec2(12.99,78.23))+vQ.w*91.)*43758.5)<.34) discard; } }`;   // crowns let spots of sun through
// The shadow of the clouds, as it falls on the ground (MESH_FS).
const UNDERCLOUD = `
float overcast(vec3 p,float mu){ if(uDeck.w<=0.||mu<=-.05) return 1.; vec3 w=p+uCam; float e=hit(w,uSun,uRg+mix(uDeck.x,uDeck.y,.4)).y; vec2 c=coverAt(normalize(w+uSun*max(e,0.)),1.); return 1.-(.72*smoothstep(.38,.85,c.x)+.06*c.y)*uCover; }`;
const PLANT_FS = HEAD + NOISE + LIGHT + CLOUD + LEAVES + `
layout(location=0) out vec4 o; uniform vec3 uSun,uCam,uLeaf,uBark; uniform sampler2D uSkyE,uRelief,uRind; uniform sampler2DShadow uShadow; uniform mat4 uSM[3]; uniform vec3 uSR; uniform float uShadowOn;
vec3 gP;   // where the shadow is read: leaves of one card lie at different depths, a flat card must not show
${SHADE.replace(/\bvP\b/g, "gP")}${UNDERCLOUD}
void main(){ float leafy=step(.5,vQ.z); vec4 c=vec4(1); vec3 m; vec3 bk=texture(uRind,vQ.xy).rgb; vec3 sp=vec3(1); 
  c=spray(); if(leafy>.5&&c.a<.5) discard;
  gP=vP+(leafy>.5?uSun*(vQ.z>1.8?.02:(vQ.z>1.2?1.5:.35)*(.25+1.5*fract(c.r*7.3+c.b+vQ.w*13.))):vec3(0));
  vec3 up=normalize(vUp), G=normalize(vN), V=normalize(-vP), Y=normalize(vD-G*dot(vD,G)+1e-5), X=cross(Y,G);
  if(leafy>.5) m=texture(uRelief,vQ.xy).xyz*2.-1.; else { m=vec3(bk.g,bk.b,0.)*2.-1.; m.z=sqrt(max(.05,1.-dot(m.xy,m.xy))); X=-X; }
  vec3 N=normalize(X*m.x*1.15+Y*m.y*1.15+G*max(m.z,.25)*.9);
  float r=length(vP+uCam), mu=dot(up,uSun); vec3 T=transAt(max(r,uRg+1.),mu), skyE=texture(uSkyE,vec2(mu*.5+.5,.5)).rgb;
  float day=smoothstep(-.02,.03,mu), sh=day>0.?shade(leafy>.5?normalize(G+uSun*.6):G):0.; vec3 E=uSunE*T*day*overcast(vP,mu);
  float lum=dot(uLeaf,vec3(.3,.6,.1)); vec3 green=mix(uLeaf,vec3(1.02,1.05,.52)*lum,.45); float s=c.r/.62; if(vQ.z<1.8) s=mix(s,s*s,.6);
  vec3 leaf=vQ.z>1.8?vTint*(.35+.75*s)*mix(vec3(1.),vec3(1.22,1.08,.8),smoothstep(.8,1.5,s)*.5):green*vTint*(.18+.80*s)*mix(vec3(1),vec3(1.25,1.1,.7),fract(vQ.w*57.)*.35)+.0015;
  vec3 rind=uBark*(.30+1.35*bk.r*bk.r*2.)*vTint; vec3 alb=leafy>.5?mix(leaf,uBark*.55*s,smoothstep(.4,.8,c.b)*step(vQ.z,1.8)):rind;
  float nl=dot(N,uSun), ao=clamp(vAo,0.,1.), k=leafy>.5?max(nl*.72+.18,0.)*mix(.75,1.,smoothstep(-.4,.4,dot(G,uSun))):max(nl,0.);
  // Light that comes through a leaf is yellower and strongest against the sun.
  float back=leafy*(max(-nl,0.)*.30+.10+pow(max(dot(-V,uSun),0.),4.)*.85); vec3 through=alb*vec3(1.25,1.2,.45);
  vec3 sky=mix(skyE,vec3(dot(skyE,vec3(.33))),.45)*mix(.45,1.,.5+.5*dot(N,up))*ao*3.6, bounce=E*max(mu,0.)*vec3(.05,.055,.03)*mix(1.,.4,ao)+E*max(mu,0.)*vec3(.10,.115,.06)*(.35+.65*ao);
  vec3 L=(alb*(E*k*sh*mix(.55,1.,ao)+sky+bounce)+through*E*back*sh*mix(.4,1.,ao))/3.14159;
  vec3 H=normalize(V+uSun); float nh=max(dot(N,H),0.), fr=.04+.96*pow(1.-max(dot(V,H),0.),5.); if(leafy>.5) L+=E*sh*max(nl,0.)*fr*pow(nh,22.)*(vQ.z>1.2?.10:.55)*ao+skyE*.012*ao*pow(1.-max(dot(N,V),0.),3.);
  if(uTorch.x>0.) L+=alb*uTorch*torchBeam(vP)*(leafy>.5?.24*mix(.35,1.,abs(dot(N,V)))*mix(.4,1.,ao):.32*max(dot(N,V),0.));
  o=vec4(L,1); }`;
// Far trees: every model photographed from eight sides and three heights when it loads, one card a tree, standing where
// the model stands, as tall, with the same light. From here to where a crown is a pixel or two.
const SIDES = 8, RISE = [8, 36, 66], CELL = 128;       // pictures round a tree, their heights in degrees, pixels
const IMP_VS = HEAD + NOISE + PLACE + `
layout(location=2) in vec4 aI; uniform float uBase; uniform sampler2D uTH,uTK; uniform mat4 uVP; uniform vec3 uRel; uniform vec4 uFace; uniform vec4 uForms[16]; uniform vec2 uReach; uniform float uK,uGrow,uKinds,uThin;
out vec3 vP; out vec3 vUp; out vec2 vU; out vec3 vTint; out vec2 vLow; flat out mat3 vM;
void main(){
  vec2 t=aI.xy; float a=fract(aI.w)*1.0002, kind=floor(aI.w); vec4 F=uForms[int(kind)]; ivec2 at=ivec2(t*${INNER}.+.5)+${EDGE}; vec3 n; vec3 d=offs(t,n); vec3 b=uRel+d*(uR+uBase)+n*texelFetch(uTH,at,0).r, up=n;
  vec3 e=normalize(abs(n.y)<.99?vec3(n.z,0,-n.x):vec3(1,0,0)), f=cross(n,e); float yaw=a*39.7, c=cos(yaw), s=sin(yaw); vec3 x=e*c+f*s, z=f*c-e*s; vM=mat3(x,up,z);
  float keep=texelFetch(uTK,at,0).r, size=uGrow*mix(.45,1.,smoothstep(0.,.25,keep-a))*(1.-smoothstep(uReach.x,uReach.y,length(b)*(aI.z<0.?${UNDER}.:1.)))*mix(1.,1.35,uThin); bool on=keep>=a+.002&&size>.02&&(uThin<=0.||fract(a*331.7)<.5);
  float H=F.x*mix(.42,1.16,aI.z)*size, W=F.y*mix(.5,1.28,aI.z)*size; vec3 v=uFace.w>0.?uFace.xyz:normalize(b), r1=normalize(cross(v,up+.001)), u1=cross(r1,v), w=-(v*vM);
  float el=degrees(asin(clamp(w.y,0.,1.))), h=fract(a*713.3), j=mod(floor(atan(w.z,w.x)/6.2831853*${SIDES}.+h),${SIDES}.), row=el<${RISE[1]}.?step(h,(el-${RISE[0]}.)/${RISE[1] - RISE[0]}.):1.+step(h,(el-${RISE[1]}.)/${RISE[2] - RISE[1]}.);
  vec2 q=vec2(gl_VertexID&1,gl_VertexID>>1); float sn=max(w.y,0.), cs=sqrt(1.-sn*sn); vec2 half_=vec2(W*1.3,H*.56*cs+W*1.3*sn);
  vU=(vec2(j,kind*3.+row)+mix(vec2(.02),vec2(.98),q))/vec2(${SIDES}.,uKinds*3.); vTint=vec3(.80+.4*fract(a*17.3))*F.z; vUp=up; vLow=vec2(q.y,keep);
  vP=b+up*H*.5+r1*(q.x*2.-1.)*half_.x+u1*(q.y*2.-1.)*half_.y; gl_Position=on?uVP*vec4(vP*uK,1):vec4(2,2,2,1); }`;
const IMP_IN = `
in vec3 vP; in vec3 vUp; in vec2 vU; in vec3 vTint; in vec2 vLow; flat in mat3 vM; uniform sampler2D uShape,uSkin;
vec4 skin(){ vec4 c=texture(uSkin,vU,-.7); if(c.a<.45) discard; c.rgb/=max(c.a,.05); return c; }`;
const IMP_DEPTH_FS = HEAD + IMP_IN + `void main(){ skin(); }`;
const IMP_FS = HEAD + NOISE + LIGHT + CLOUD + IMP_IN + `
layout(location=0) out vec4 o; uniform vec3 uSun,uCam; uniform float uTall; uniform sampler2D uSkyE; uniform sampler2DShadow uShadow; uniform mat4 uSM[3]; uniform vec3 uSR; uniform float uShadowOn; vec3 gP;
${SHADE.replace(/\bvP\b/g, "gP")}${UNDERCLOUD}${COARSE}
void main(){ vec4 c=skin(), m=texture(uShape,vU,-.7); vec3 alb=c.rgb*c.rgb*vTint, up=normalize(vUp), N=normalize(vM*(m.xyz*2.-1.)+up*.02), V=normalize(-vP); float ao=m.a;
  gP=vP+uSun*uTall*.45; float r=length(vP+uCam), mu=dot(up,uSun); vec3 T=transAt(max(r,uRg+1.),mu), skyE=texture(uSkyE,vec2(mu*.5+.5,.5)).rgb;
  float day=smoothstep(-.02,.03,mu), sh=day>0.?shade(up):0.; vec3 E=uSunE*T*day*overcast(vP,mu); float nl=dot(N,uSun), k=max(nl*.72+.18,0.)*mix(.72,1.1,smoothstep(-.4,.4,nl));
  float back=max(-nl,0.)*.30+.10+pow(max(dot(-V,uSun),0.),4.)*.85; vec3 through=alb*vec3(1.25,1.2,.45);
  vec3 sky=mix(skyE,vec3(dot(skyE,vec3(.33))),.45)*mix(.45,1.,.5+.5*dot(N,up))*ao*3.6, bounce=E*max(mu,0.)*vec3(.05,.055,.03)*mix(1.,.4,ao)+E*max(mu,0.)*vec3(.10,.115,.06)*(.35+.65*ao);
  sh*=smoothstep(.0,.3,ao)*mix(1.,mix(.25,1.,smoothstep(.1,.75,vLow.x)),vLow.y*coarse(length(vP)));   // too far for shadow maps the lower half stands in the shade of the neighbours
  o=vec4((alb*(E*k*sh*mix(.55,1.,ao)+sky+bounce)+through*E*back*sh*mix(.4,1.,ao))/3.14159,1); if(uTorch.x>0.) o.rgb+=alb*uTorch*torchBeam(vP)*.24*mix(.35,1.,max(dot(N,V),0.))*mix(.4,1.,ao); }`;
// What lies deeper than its surroundings in a picture is dark: the gaps between the sprays, which a card has no depth for.
const HOLLOW_FS = HEAD + `
in vec2 vUv; out vec4 o; uniform sampler2D uSkin,uShape,uDepth; uniform vec2 uCells;
void main(){ ivec2 p=ivec2(gl_FragCoord.xy), z=textureSize(uDepth,0), c=z/ivec2(uCells), lo=p/c*c, hi=lo+c-1; vec4 m=texelFetch(uShape,p,0); float d=texelFetch(uDepth,p,0).r, s=0., n=0.;
  if(texelFetch(uSkin,p,0).a<.5){ o=m; return; }
  for(int i=0;i<40;i++){ float r=1.+13.*sqrt((float(i)+.5)/40.), a=float(i)*2.39996; ivec2 q=p+ivec2(round(vec2(cos(a),sin(a))*r)); if(any(lessThan(q,lo))||any(greaterThan(q,hi))) continue; float e=(d-texelFetch(uDepth,q,0).r)*${CELL}.; n+=1.; s+=clamp(e/r*2.2,0.,1.)*step(e,40.); }
  o=vec4(m.rgb,m.a*pow(1.-s/max(n,1.),1.1)); }`;
const SNAP_VS = HEAD + `
layout(location=0) in vec4 aP; layout(location=1) in vec4 aO; layout(location=3) in vec2 aT; layout(location=4) in vec4 aN; layout(location=5) in vec4 aD;
uniform vec2 uModel; uniform vec3 uView; uniform float uBarkScale; out vec3 vP; out vec3 vN; out vec3 vD; out vec3 vUp; out vec4 vQ; out vec3 vTint; out float vAo;
void main(){ vec3 v=-uView, up=vec3(0,1,0), r1=normalize(cross(v,up)), u1=cross(r1,v), o=aO.xyz/8192., q=aP.xyz*2.*uModel.yxy; vD=aD.xyz; if(aO.w<1.5) q+=o; else { q+=r1*o.x+u1*o.y; vD=r1*-aD.y+u1*aD.x; }
  vP=v; vN=aN.xyz; vUp=up; vAo=aN.w; vTint=vec3(.86+.28*fract(aP.w*31.7)); vQ=vec4(aO.w<.5?aT*uBarkScale:aT/65535.,step(.5,aO.w)*(aO.w<1.5?1.:1.5),aP.w);
  vec3 c=q-up*uModel.x*.5; float sn=uView.y, cs=sqrt(1.-sn*sn); gl_Position=vec4(dot(c,r1)/(uModel.y*1.3)/.96,dot(c,u1)/(uModel.x*.56*cs+uModel.y*1.3*sn)/.96,dot(c,v)/(uModel.x+uModel.y*2.),1); }`;
const SNAP_FS = HEAD + LEAVES + `
layout(location=0) out vec4 oS; layout(location=1) out vec4 oN; uniform vec3 uLeaf,uBark; uniform sampler2D uRelief,uRind;
void main(){ float leafy=step(.5,vQ.z); vec4 c=spray(); if(leafy>.5&&c.a<.5) discard; vec3 bk=texture(uRind,vQ.xy).rgb, G=normalize(vN), m=leafy>.5?texture(uRelief,vQ.xy).xyz*2.-1.:vec3(0,0,1), Y=normalize(vD-G*dot(vD,G)+1e-5), X=cross(Y,G);
  float lum=dot(uLeaf,vec3(.3,.6,.1)); vec3 green=mix(uLeaf,vec3(1.02,1.05,.52)*lum,.45); float s=c.r/.62; s=mix(s,s*s,.6);
  vec3 leaf=green*vTint*(.18+.80*s)*mix(vec3(1),vec3(1.25,1.1,.7),fract(vQ.w*57.)*.35)+.0015, alb=leafy>.5?mix(leaf,uBark*.55*s,smoothstep(.4,.8,c.b)):uBark*(.30+1.35*bk.r*bk.r*2.);
  oS=vec4(sqrt(clamp(alb,0.,1.)),1); oN=vec4(normalize(X*m.x*.8+Y*m.y*.8+G)*.5+.5,clamp(vAo,0.,1.)); }`;
const fast = (s, x, y, z) => { let h = Math.imul(s, 0x9E3779B1); h = Math.imul(h ^ x, 0x85EBCA77); h ^= h >>> 15; h = Math.imul(h ^ y, 0xC2B2AE3D); h ^= h >>> 13; h = Math.imul(h ^ z, 0x27D4EB2F); h ^= h >>> 16; return (Math.imul(h, 0x165667B1) ^ h >>> 11) >>> 0; };   // hsh() of the shaders
// Slow noise 0..1 on the lattice of the trees: which kind a grove belongs to and how old it is.
function soft(x, y, z, s, seed) {
  x /= s; y /= s; z /= s; const X = Math.floor(x), Y = Math.floor(y), Z = Math.floor(z); x -= X; y -= Y; z -= Z; x *= x * (3 - 2 * x); y *= y * (3 - 2 * y); z *= z * (3 - 2 * z); let sum = 0;
  for (let i = 0; i < 8; i++) { const a = i & 1, b = i >> 1 & 1, c = i >> 2; sum += (a ? x : 1 - x) * (b ? y : 1 - y) * (c ? z : 1 - z) * (fast(seed, X + a, Y + b, Z + c) >>> 7 & 1023); } return sum / 1023;
}
const inflate = async b => new Response(b.stream().pipeThrough(new DecompressionStream("deflate"))).arrayBuffer();
// The models of a kind: [{v, l, size: [height, crown radius], bark, vertices, index}]. Two formats: see the tools above.
function unpack(buf, size) {
  const d = new DataView(buf), n = d.getUint32(0, true), out = [];
  if (size) { let at = 4 + n * 16; for (let i = 0; i < n; i++) { const [v, l, nv, ni] = [0, 4, 8, 12].map(o => d.getUint32(4 + i * 16 + o, true)); out.push({ v, l, size, bark: 1 / 4096, vertices: new Uint8Array(buf, at, nv * 28), index: new Uint8Array(buf, at + nv * 28, ni * 2) }); at += nv * 28 + ni * 2 + (ni * 2) % 4; } return out; }
  let at = 4 + n * 24; const planes = (count, width) => { const o = new Uint8Array(count * width), b = new Uint8Array(buf, at, count * width); for (let p = 0, i = 0; p < width; p++) { let a = 0; for (let k = 0; k < count; k++) { a = a + b[i++] & 255; o[k * width + p] = a; } } at += count * width; return o; };
  for (let i = 0; i < n; i++) { const [v, l, nv, ni, h, w] = [0, 4, 8, 12, 16, 20].map(o => d.getUint32(4 + i * 24 + o, true)), vertices = planes(nv, 28), index = new Uint16Array(planes(ni, 2).buffer); let a = 0; for (let k = 0; k < ni; k++) index[k] = a = a + index[k] & 65535; out.push({ v, l, size: [h / 1000, w / 1000], bark: 1 / 2048, vertices, index }); }
  return out;
}
const PALM = [11, 3.1], LAWN = ["foliage", "relief", "bark"];
const methods = {
  grow() {
    const gl = this.gl, g = this.g, c = g.plants.canopy, h = g.plants.ground; if (this.trees) for (const q of this.trees.values()) if (q.buf) gl.deleteBuffer(q.buf); this.trees = new Map(); this.treeLevel = this.farLevel = this.grassLevel = 99; this.treeTop = this.woodReach = 0; if (this.plantVao) this.plantVao.forEach(v => { gl.deleteVertexArray(v.vao); v.own.forEach(b => gl.deleteBuffer(b)); }); this.plantVao = [];
    const level = size => Math.max(8, Math.round(Math.log2(2 * this.R / size)));
    if (c) {
      this.crown = clamp(c.crownM, 2, 20); this.treeLam = this.crown * .98; this.treeTop = c.heightM * 1.2;
      this.species = c.heightM < 3.5 ? "shrub" : c.leaf === "needle" || c.habit === "columnar" && c.leaf !== "frond" ? "spruce" : c.habit === "rosette" || c.leaf === "frond" ? "palm" : "oak";
    }
    if (h && h.heightM > .03) { this.tall = clamp(h.heightM * .8, .05, 1.2); this.lawnLevel = level(6.4); this.grassSize = 2 * this.R / 2 ** this.lawnLevel; this.tufts = Math.round(clamp((this.grassSize / (this.tall * .36)) ** 2, 200, 4200) * (this.mobile ? .3 : 1)); }
    this.level = level; this.wants = c || h && h.heightM > .03 ? true : false; this.models = null; this.plantsReady = null;
  },
  // Models and pictures of plants, fetched when the camera comes down to a living world.
  plants() {
    if (!this.wants || this.plantsReady) return this.plantsReady; const g = this.g, gl = this.gl, base = this.o.plants || HERE + "../world/plants/", pics = this.leafPics = this.leafPics || {};
    const get = async n => { const r = await fetch(base + n); if (!r.ok) throw new Error(n + ": " + r.status); return r.blob(); }, img = async (n, o) => { if (pics[n]) return; const b = await createImageBitmap(await get(n + ".webp"), { colorSpaceConversion: "none", premultiplyAlpha: "none" }); if (!this.dead && !pics[n]) pics[n] = this.texture(b.width, b.height, gl.RGBA8, gl.RGBA, gl.UNSIGNED_BYTE, b, o); };
    const kinds = g.plants.canopy ? [[this.species, 1, 1, 1, 1], ...WITH[this.species]] : [], names = kinds.map(k => k[0]), terra = names.some(n => n !== "palm"), old = names.includes("palm"), lawn = g.plants.ground && this.tall;
    const need = [...(terra ? [["leaves", 7], ["leaves-relief", 7]] : []), ...(old || lawn ? [["foliage", 7], ["relief", 7]] : []), ...[...new Set(names.map(n => n === "palm" ? "bark" : n === "spruce" ? "bark-spruce" : "bark-oak"))].map(n => [n, 9, true])];
    return this.plantsReady = Promise.all([Promise.all(names.map(async n => unpack(await inflate(await get(n + ".bin")), n === "palm" ? PALM : null))), ...need.map(([n, mips, tile]) => img(n, { mips, tile }))]).then(([bins]) => {
      if (this.dead || this.g !== g) return;
      const own = [], vao = () => { const v = gl.createVertexArray(); gl.bindVertexArray(v); return v; }, put = (target, data) => { const b = gl.createBuffer(); own.push(b); gl.bindBuffer(target, b); gl.bufferData(target, data, gl.STATIC_DRAW); }, link = () => { [[0, 4, gl.SHORT, true, 0], [1, 4, gl.SHORT, false, 8], [3, 2, gl.UNSIGNED_SHORT, false, 16], [4, 4, gl.BYTE, true, 20], [5, 4, gl.BYTE, true, 24]].forEach(([l, n, t, k, o]) => { gl.enableVertexAttribArray(l); gl.vertexAttribPointer(l, n, t, k, 28, o); }); };
      const m = { tree: [], tuft: null }, plan = g.plants.canopy;
      this.sorts = kinds.map(([name, share, tall, wide, tint], i) => { const sort = { share, first: m.tree.length, n: 0 };
        for (const p of bins[i]) { const q = { vao: vao(), count: p.index.byteLength / 2, own: own.splice(0) }, w = sort.first + p.v; put(gl.ARRAY_BUFFER, p.vertices); link(); put(gl.ELEMENT_ARRAY_BUFFER, p.index); q.own = own.splice(0); gl.enableVertexAttribArray(2); gl.vertexAttribDivisor(2, 1);
          if (!m.tree[w]) { const t = m.tree[w] = [], palm = name === "palm", H = plan.heightM * tall; t.size = p.size; t.bark = p.bark; t.skin = palm ? ["foliage", "relief", "bark"] : ["leaves", "leaves-relief", name === "spruce" ? "bark-spruce" : "bark-oak"];
            const W = H * p.size[1] / p.size[0], plan2 = this.crown * .54 * wide; t.form = [H, name === "shrub" ? W : clamp(Math.sqrt(W * plan2), W * .75, W * 1.35), tint, p.bark]; sort.n++; }   // a tree keeps its proportions, give or take a third for the plan's crown
          m.tree[w][p.l] = q; this.plantVao.push(q); } return sort; });
      // A tuft: three cards through one root, three rows each, so that it can bend.
      { const v = new ArrayBuffer(18 * 28), d = new DataView(v), ix = []; let k = 0; for (let c = 0; c < 3; c++) { const w = c * TAU / 6, x = Math.cos(w), z = Math.sin(w), n0 = k; for (let y = 0; y < 3; y++) for (const e of [-.5, .5]) { const o = k++ * 28; [x * e, y / 2, z * e, 0].forEach((q, i) => d.setInt16(o + i * 2, q * 32767, true)); d.setFloat32(o + 8, 0, true); [e + .5, 1 - y / 2].forEach((q, i) => d.setUint16(o + 16 + i * 2, q * 65535, true)); [-z, 0, x, 1].forEach((q, i) => d.setInt8(o + 20 + i, q * 127)); } for (let y = 0; y < 2; y++) { const a = n0 + y * 2; ix.push(a, a + 1, a + 3, a, a + 3, a + 2); } }
        const q = { vao: vao(), count: ix.length }; put(gl.ARRAY_BUFFER, v); link(); put(gl.ELEMENT_ARRAY_BUFFER, new Uint16Array(ix)); q.own = own.splice(0); m.tuft = q; this.plantVao.push(q); }
      gl.bindVertexArray(null); this.models = m; if (kinds.length) { this.treeLevel = this.level(this.treeLam * (this.mobile ? 5 : 10)); this.farLevel = this.treeLevel - (this.mobile ? 2 : 4); this.woodBorn = this.time; this.snap(); } if (lawn) this.grassLevel = this.lawnLevel; this.still = false; this.wake();
    }).catch(e => { console.warn("forest.js: no plants near the ground:", e.message); });
  },
  // The trees of one tile: {n, at: [place on the tile x2, age, model + number], buf}. Counted out row by row until `end`;
  // null when there was no time to finish. The ground cuts the lattice in a sheet: only the cells along it are looked at.
  plant(t, end = Infinity) {
    let q = this.trees.get(t); if (q && q.at) return q; if (!q) { if (this.trees.size > 900) for (const [o, x] of this.trees) if (o.used < this.tick - 60) { if (x.buf) this.gl.deleteBuffer(x.buf); this.trees.delete(o); }
      q = { out: [] }; q.next = this.rows(t, q.out); this.trees.set(t, q); }
    while (!q.next.next().done) if (performance.now() > end) return null;
    q.at = new Float32Array(q.out); q.n = q.at.length / 4; q.out = q.next = null; return q;
  },
  *rows(t, out) {
    const sorts = this.sorts, F = FACES[t.face][0], R = this.R, lean = t.level >= this.treeLevel - 1 ? 2 : 1, main = this.treeLam;   // the second round: what grows between the grown trees, near enough to see it
    for (let round = 0; round < lean; round++) {
      const lam = round ? main * .56 : main, S = R / lam, k = round, s = 211 + round * 40, lo = [1e18, 1e18, 1e18], hi = [-1e18, -1e18, -1e18];
      for (const [a, b] of [[0, 0], [1, 0], [0, 1], [1, 1], [.5, .5]]) { const p = rotK(k, mulS(unit(add(add(t.q0, t.U, a * t.span), t.V, b * t.span)), S)); for (let i = 0; i < 3; i++) { lo[i] = Math.min(lo[i], p[i]); hi[i] = Math.max(hi[i], p[i]); } }
      const up = [0, 1, 2].map(i => Math.abs(lo[i] + hi[i])), A = up.indexOf(Math.max(...up)), B = (A + 1) % 3, C = (A + 2) % 3, side = Math.sign(lo[A] + hi[A]), n = [0, 0, 0], c = [0, 0, 0], f1 = rotK(k, F), u1 = rotK(k, t.U), v1 = rotK(k, t.V), near = (S - .5) ** 2, far = (S + .5) ** 2;
      for (let i = Math.floor(lo[B]) - 1; i <= hi[B] + 1; i++) { for (let j = Math.floor(lo[C]) - 1; j <= hi[C] + 1; j++) {
        const deep = side * Math.sqrt(Math.max(S * S - (i + .5) ** 2 - (j + .5) ** 2, 0)); n[B] = i; n[C] = j;
        for (n[A] = Math.floor(deep) - 2; n[A] <= deep + 2; n[A]++) {
          const h = fast(s, n[0], n[1], n[2]); c[0] = n[0] + .5 + ((h & 1023) / 1023 - .5) * .98; c[1] = n[1] + .5 + ((h >>> 10 & 1023) / 1023 - .5) * .98; c[2] = n[2] + .5 + ((h >>> 20 & 1023) / 1023 - .5) * .98;
          const l = c[0] * c[0] + c[1] * c[1] + c[2] * c[2]; if (l < near || l > far) continue;
          const w = dot(c, f1), u = (dot(c, u1) / w + 1) / t.span - t.x, v = (dot(c, v1) / w + 1) / t.span - t.y; if (u < 0 || u >= 1 || v < 0 || v >= 1) continue;
          const a = (Math.imul(h ^ h >>> 13, 0x5bd1e995) >>> 8 & 0xffff) / 65535, r = a * 53.3 % 1, own = a * 211.7 % 1, z = lam / main, x0 = c[0] * z, x1 = c[1] * z, x2 = c[2] * z, where = soft(x0, x1, x2, 17, 3000 + round * 7); let sort = sorts[0], sum = 0;
          for (let q = 1; q < sorts.length; q++) { const x = sorts[q], here = q === 1 && sorts.length > 2 ? x.share * (3 * smooth(.45, .75, where) + .12) : x.share * (round ? 3 : 1); sum += here; if (own < sum) { sort = x; break; } }
          const bush = sort === sorts[sorts.length - 1] && sorts.length > 1, old = round ? (bush ? -.30 : -.42) + .3 * r : clamp(soft(x0, x1, x2, 9, 7000) * 1.1 - .25 + (r - .35) * .9, 0, 1);   // below zero: a sapling, a tenth to a third of a tree
          out.push(u, v, old, sort.first + Math.floor(a * 977) % sort.n + a * (round ? .8 : .9998)); } } yield; } }
  },
  // One empty draw of a program of the wood with its own kinds of vertices and target: only then does the driver build it whole.
  warmWood(name) {
    const gl = this.gl, far = name.startsWith("far"); if (!this.coldVao) { this.coldVao = gl.createVertexArray(); gl.bindVertexArray(this.coldVao); const b = gl.createBuffer(); gl.bindBuffer(gl.ARRAY_BUFFER, b); gl.bufferData(gl.ARRAY_BUFFER, 256, gl.STATIC_DRAW); this.coldFar = gl.createVertexArray();
      [[0, 4, gl.SHORT, true, 0], [1, 4, gl.SHORT, false, 8], [3, 2, gl.UNSIGNED_SHORT, false, 16], [4, 4, gl.BYTE, true, 20], [5, 4, gl.BYTE, true, 24]].forEach(([l, n, t, k, o]) => { gl.enableVertexAttribArray(l); gl.vertexAttribPointer(l, n, t, k, 28, o); });
      for (const v of [this.coldVao, this.coldFar]) { gl.bindVertexArray(v); gl.enableVertexAttribArray(2); gl.vertexAttribPointer(2, 4, gl.FLOAT, false, 0, 0); gl.vertexAttribDivisor(2, 1); } }
    let f = null, t = []; if (name === "snap" || name === "hollow") { t = (name === "snap" ? [0, 1] : [0]).map(() => this.texture(4, 4, gl.RGBA8, 0, 0, null, {})); if (name === "snap") t.push(this.texture(4, 4, gl.DEPTH_COMPONENT24, 0, 0, null, { nearest: true })); f = this.target(name === "snap" ? t.slice(0, 2) : t, t[2]); }
    gl.bindVertexArray(name === "hollow" ? this.empty : far ? this.coldFar : this.coldVao); if (name === "snap") gl.disableVertexAttribArray(2); if (name === "hollow") { gl.disable(gl.DEPTH_TEST); gl.drawArrays(gl.TRIANGLES, 0, 3); } else gl.drawArraysInstanced(far ? gl.TRIANGLE_STRIP : gl.TRIANGLES, 0, far ? 4 : 3, 1);
    if (name === "snap") gl.enableVertexAttribArray(2); gl.bindVertexArray(null); if (f) gl.deleteFramebuffer(f); t.forEach(x => gl.deleteTexture(x));
  },
  skins(t) { this.tex("uLeaves", this.leafPics[t.skin[0]]); this.tex("uRelief", this.leafPics[t.skin[1]]); this.tex("uRind", this.leafPics[t.skin[2]]); },
  // The pictures of the far trees, taken from the models: colour and cover, normal and the light inside the crown.
  snap() {
    const gl = this.gl, M = this.models.tree, V = M.length, w = SIDES * CELL, h = V * 3 * CELL, c = this.g.plants.canopy, depth = this.texture(w, h, gl.DEPTH_COMPONENT24, 0, 0, null, { nearest: true }); if (this.shots) this.shots.forEach(t => gl.deleteTexture(t));
    this.shots = [0, 1].map(() => this.texture(w, h, gl.RGBA8, 0, 0, null, { mips: 5 })); const f = this.target(this.shots, depth); gl.viewport(0, 0, w, h); gl.disable(gl.BLEND); gl.disable(gl.CULL_FACE); gl.disable(gl.SCISSOR_TEST); gl.enable(gl.DEPTH_TEST); gl.depthMask(true); gl.clearDepth(1);
    gl.clearBufferfv(gl.COLOR, 0, [0, 0, 0, 0]); gl.clearBufferfv(gl.COLOR, 1, [.5, .9, .5, .7]); gl.clear(gl.DEPTH_BUFFER_BIT);
    this.use("snap"); this.v3("uLeaf", c.leafColor); this.v3("uBark", c.stemColor.map(v => v * .5)); 
    for (let v = 0; v < V; v++) { this.skins(M[v]); this.f("uModel", ...M[v].size); this.f("uBarkScale", M[v].bark); const m = M[v][1] || M[v][0]; gl.bindVertexArray(m.vao); gl.disableVertexAttribArray(2); for (let r = 0; r < 3; r++) for (let i = 0; i < SIDES; i++) { const e = RISE[r] * Math.PI / 180, a = i / SIDES * TAU; gl.viewport(i * CELL, (v * 3 + r) * CELL, CELL, CELL); this.v3("uView", [Math.cos(e) * Math.cos(a), Math.sin(e), Math.cos(e) * Math.sin(a)]); gl.drawElements(gl.TRIANGLES, m.count, gl.UNSIGNED_SHORT, 0); } gl.enableVertexAttribArray(2); }
    gl.disable(gl.DEPTH_TEST); gl.deleteFramebuffer(f);
    const last = this.shots[1], shape = this.texture(w, h, gl.RGBA8, 0, 0, null, { mips: 5 }), f2 = this.target([shape]); gl.viewport(0, 0, w, h); this.use("hollow"); this.tex("uSkin", this.shots[0]); this.tex("uShape", last); this.tex("uDepth", depth); this.f("uCells", SIDES, V * 3); gl.bindVertexArray(this.empty); gl.drawArrays(gl.TRIANGLES, 0, 3); gl.bindVertexArray(null); gl.deleteFramebuffer(f2); gl.deleteTexture(last); gl.deleteTexture(depth); this.shots[1] = shape; gl.activeTexture(gl.TEXTURE0 + 15); this.shots.forEach(t => { gl.bindTexture(gl.TEXTURE_2D, t); gl.generateMipmap(gl.TEXTURE_2D); }); this.farVao = this.farVao || gl.createVertexArray();
  },
  // The tiles too far for models: cards. New ones are counted out a few milliseconds a frame.
  afar(list) {
    const gl = this.gl, end = performance.now() + (this.instant ? 1e9 : 3); this.wood = [];
    for (const t of list.sort((a, b) => a.d - b.d)) {
      const q = this.plant(t, end); if (!q) { this.fading = true; if (performance.now() > end) break; continue; } if (!q.n) continue; q.used = this.tick;
      if (!q.buf) { q.buf = gl.createBuffer(); gl.bindBuffer(gl.ARRAY_BUFFER, q.buf); gl.bufferData(gl.ARRAY_BUFFER, q.at, gl.STATIC_DRAW); } this.wood.push(t); }
  },
  drawFar(VP, K, main, near) {
    const gl = this.gl, reach = this.woodReach; if (!this.woods.length) this.cards = []; if (!reach || !this.cards.length && !this.wood.length) return;
    this.use(main ? "far" : "farDepth"); this.m4("uVP", VP); this.f("uK", K); this.f("uR", this.R); this.f("uTall", this.g.plants.canopy.heightM); if (this.cur.u.uForms) gl.uniform4fv(this.cur.u.uForms, this.models.tree.flatMap(v => v.form)); this.f("uReach", reach * .6, reach); this.f("uKinds", this.models.tree.length); this.f("uFace", ...mulS(this.sunDir, -1), main ? 0 : 1); this.tex("uSkin", this.shots[0]); this.tex("uShape", this.shots[1]);
    if (main) this.lit();
    gl.bindVertexArray(this.farVao); gl.enableVertexAttribArray(2); gl.vertexAttribDivisor(2, 1);
    const put = (t, buf, first, n) => { if (t.d > (main ? reach : Math.min(near, reach))) return; this.where(t); this.v3("uRel", add(mulS(t.n0, this.R + t.base), this.eye, -1)); this.tex("uTH", t.tex[0]); this.tex("uTK", t.tex[3]); this.f("uThin", !this.mobile && t.level === this.farLevel ? 1 : 0); this.f("uGrow", this.instant ? 1 : mix(.8, 1, clamp((this.time - t.born) / .5, 0, 1))); gl.bindBuffer(gl.ARRAY_BUFFER, buf); gl.vertexAttribPointer(2, 4, gl.FLOAT, false, 0, first * 16); gl.drawArraysInstanced(gl.TRIANGLE_STRIP, 0, 4, n); };
    for (const [t, first, n] of this.cards) put(t, this.treeBuf, first, n); for (const t of this.wood) { const q = this.trees.get(t); put(t, q.buf, 0, q.n); }
    gl.bindVertexArray(null);
  },
  // Star, air and shadows for the program in use.
  lit() { this.air(); this.cloudUniforms(); this.v3("uSun", this.sunDir); this.v3("uCam", this.eye); this.tex("uSkyE", this.skyE); this.tex("uShadow", this.shadowT); this.f("uShadowOn", this.shadowOn ? 1 : 0); this.v3("uSR", this.SR); this.v3("uSB", this.SB); if (this.SM.length && this.cur.u.uSM) this.gl.uniformMatrix4fv(this.cur.u.uSM, false, this.SM); },
  // The tiles that carry trees and grass in this frame.
  stand(list) {
    const up = level => { const s = new Set(); if (level < 99) for (let t of list) { while (t && t.level > level) t = t.parent; if (t && t.level === level && t.tex) s.add(t); } return [...s]; };
    this.lawns = this.models && this.cam.dist < 600 ? up(this.grassLevel) : []; this.woods = []; this.cards = []; this.wood = []; this.runs = []; this.under = 0; this.woodReach = 0; if (!this.models || this.farLevel > 90) return;
    // Up to here the ground is always fine enough to stand trees on. When the models come the wood grows out from the eye.
    const grow = this.instant ? 1 : clamp((this.time - this.woodBorn) / .8, 0, 1); if (grow < 1) this.fading = true;
    this.woodReach = 2 * this.R / 2 ** this.farLevel / INNER * .8 * this.focal / this.sharp / this.ease * .5 * grow * (this.o.treeReach || 1);
    const near = this.crown * (this.mobile ? 7 : 14) * 1.2 * (this.o.treeDetail || 1), all = up(this.treeLevel); for (const t of all) t.away = len(add(mulS(t.c, this.R + (t.h0 || 0)), this.eye, -1)) - t.rad;
    this.woods = all.filter(t => t.away <= near); this.sortTrees(); for (const t of all) if (t.away > near) t.d = t.away;
    this.afar([...all.filter(t => t.away > near), ...list.filter(t => t.level < this.treeLevel && t.level >= this.farLevel)]);
  },
  // Which model every tree near the eye shows: runs of [tile, variant, level, first, count], cards of [tile, first, count].
  sortTrees() {
    const far = this.crown, V = this.models.tree.length, near = (this.mobile ? [1, 7, 7] : [2.5, 14, 14]).map(v => v * far * (this.o.treeDetail || 1)), eye = this.eye, end = performance.now() + (this.instant ? 1e9 : 6); let total = 0, under = 0; const sets = [];
    for (const t of this.woods) { const q = this.plant(t, end); if (!q) { this.fading = true; continue; } if (q.n) { sets.push([t, q]); total += q.n; } q.used = this.tick; }
    if (!this.treeAll || this.treeAll.length < total * 4) this.treeAll = new Float32Array(total * 6); const all = this.treeAll, keys = this.treeKeys && this.treeKeys.length >= total ? this.treeKeys : this.treeKeys = new Uint8Array(total + (total >> 1)), count = new Uint32Array(V * 3 + 1); let base = 0;
    for (const [t, q] of sets) {
      // The tile is small: its trees stand on the plane through its corners, near enough to choose a model.
      const at = q.at, r = this.R + (t.h0 || 0), P = (u, v) => add(mulS(unit(add(add(t.q0, t.U, u * t.span), t.V, v * t.span)), r), eye, -1), o = P(0, 0), a = add(P(1, 0), o, -1), b = add(P(0, 1), o, -1); count.fill(0);
      for (let i = 0; i < q.n; i++) { const u = at[i * 4], v = at[i * 4 + 1], w = at[i * 4 + 3], k = Math.floor(w), x = o[0] + a[0] * u + b[0] * v, y = o[1] + a[1] * u + b[1] * v, z = o[2] + a[2] * u + b[2] * v, e = Math.sqrt(x * x + y * y + z * z) * (at[i * 4 + 2] < 0 ? 2.2 : 1) * (.9 + .2 * ((w - k) * 97 % 1));   // every tree changes at a distance of its own: no ring runs through the wood
        if (e < far * 4 && at[i * 4 + 2] >= 0) under += Math.exp(-((e / far) ** 2) * .5); const key = e < near[0] ? k * 3 : e < near[1] ? k * 3 + 1 : e < near[2] ? k * 3 + 2 : V * 3; keys[i] = key; count[key]++; }
      let first = base; const start = count.map((n, k) => { const s = first; if (n) { if (k === V * 3) this.cards.push([t, s, n]); else this.runs.push([t, k / 3 | 0, k % 3, s, n]); } first += n; return s; });
      for (let i = 0; i < q.n; i++) { const p = start[keys[i]]++ * 4; all[p] = at[i * 4]; all[p + 1] = at[i * 4 + 1]; all[p + 2] = at[i * 4 + 2]; all[p + 3] = at[i * 4 + 3]; } base += q.n;
    }
    const gl = this.gl; this.treeBuf = this.treeBuf || gl.createBuffer(); gl.bindBuffer(gl.ARRAY_BUFFER, this.treeBuf); gl.bufferData(gl.ARRAY_BUFFER, all.subarray(0, base * 4), gl.DYNAMIC_DRAW); this.under = under;
  },
  drawPlants(VP, K, main) {
    const gl = this.gl, M = this.models; if (!M || !this.woods.length && !this.lawns.length) return; this.use(main ? "plant" : "plantDepth"); this.m4("uVP", VP); this.f("uK", K); this.f("uR", this.R); this.f("uTime", this.time % 4096); this.f("uWind", this.calm.matches ? 0 : 1); const g = this.g, c = g.plants.canopy; this.f("uFace", ...mulS(this.sunDir, -1), main ? 0 : 1);   // masses of leaves turn to the camera, for shadows to the star
    if (main) { this.lit(); if (c) { this.v3("uLeaf", c.leafColor); this.v3("uBark", c.stemColor.map(v => v * .5)); } }
    const tile = t => { this.where(t); this.v3("uRel", add(mulS(t.n0, this.R + t.base), this.eye, -1)); this.tex("uTH", t.tex[0]); this.tex("uTN", t.tex[1]); this.tex("uTC", t.tex[2]); this.tex("uTK", t.tex[3]); this.f("uGrow", this.instant ? 1 : mix(.8, 1, clamp((this.time - t.born) / .5, 0, 1))); };
    if (this.woods.length && M.tree.length) { this.f("uGrass", 0); let last = null, skin = null;
      for (const [t, v, l, first, n] of this.runs) { const V = M.tree[v], m = V[main ? l : Math.max(l, 1)]; this.f("uModel", ...V.size); this.f("uForm", ...V.form); if (V.skin !== skin) this.skins({ skin: skin = V.skin }); if (t !== last) { tile(t); last = t; } gl.bindVertexArray(m.vao); gl.bindBuffer(gl.ARRAY_BUFFER, this.treeBuf); gl.vertexAttribPointer(2, 4, gl.FLOAT, false, 0, first * 16); gl.drawElementsInstanced(gl.TRIANGLES, m.count, gl.UNSIGNED_SHORT, 0, n); } }
    if (main && this.lawns.length) { const far = this.grassSize * (this.mobile ? 3 : 6); this.skins({ skin: LAWN }); gl.bindVertexArray(M.tuft.vao); this.f("uGrass", 1); this.f("uTall", this.tall); this.f("uRange", far); for (const t of this.lawns) { const d = Math.max(0, len(add(mulS(t.c, this.R + (t.h0 || 0)), this.eye, -1)) - t.rad), n = Math.round(this.tufts * clamp(1.05 - d / far, 0, 1) ** 1.4); if (n < 1) continue; tile(t); gl.uniform1i(this.cur.u.uTile, (t.x * 7919 + t.y * 104729 + t.face) | 0); gl.drawElementsInstanced(gl.TRIANGLES, M.tuft.count, gl.UNSIGNED_SHORT, 0, n); } }
  },
};
return { GLSL, methods, programs: { hollow: [kit.QUAD_VS, HOLLOW_FS], plant: [PLANT_VS, PLANT_FS], plantDepth: [flat(PLANT_VS), PLANT_DEPTH_FS], snap: [SNAP_VS, SNAP_FS], far: [IMP_VS, IMP_FS], farDepth: [flat(IMP_VS), IMP_DEPTH_FS] } };
};
const greens = l => { const lum = l[0] * .3 + l[1] * .6 + l[2] * .1; return [1.02, 1.05, .52].map((v, i) => (l[i] * .55 + v * lum * .45) * CROWNS); }, CROWNS = .8;   // the leaves as in PLANT_FS, times what the crowns shade of each other
let made = null; const glsl = {};
(window.GenesisLayers = window.GenesisLayers || {}).forest = {
  order: 20, glsl,
  weave(view, kit) { made = made || install(kit); Object.assign(glsl, made.GLSL); },
  ready(view) { Object.assign(view, made.methods); for (const n in made.programs) view.program(n, ...made.programs[n]); },
  bind(view, stage) {
    const c = view.g.plants.canopy;
    if (stage === "height") view.f("uWoodTemp", ...view.g.warmC, view.lapse || 0);
    if (stage === "mesh") { const r = view.woodReach || 0; view.f("uWoodReach", ...(r ? [r * .32, r * .72] : [-2, -1])); view.f("uWoodTall", c ? c.heightM * .55 : 0); view.f("uWoodCrown", c ? view.crown : 8); view.f("uWoodLeaf", ...(c ? greens(c.leafColor) : [0, 0, 0]), c ? 1 : 0); }
  },
};
})();
