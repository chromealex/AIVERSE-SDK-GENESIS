// What a planet of the catalogue may look like from space, drawn from its numbers. Nobody has seen these planets:
// the kind of body, its air, water, ice and heat come from the model (planets.json), the pattern is drawn by a seed.
//   GenesisView.look(planet)                     the numbers of the picture
//   GenesisView.paint(canvas, look, {turn, fill}) one frame into a 2D canvas; turn in radians, fill = radius / half size
//   GenesisView.sheet(looks, cell, done)         small pictures of many planets in one canvas, in portions
// Colours of gas planets follow their clouds by temperature (Sudarsky et al. 2000, 2003): ammonia below 150 K, water
// below 250 K, clear blue up to about 800 K, dark with sodium up to 1400 K, silicate clouds and a glow of heat above.
(()=>{
'use strict';
const VS=`#version 300 es
in vec2 q;out vec2 uv;uniform vec4 box;void main(){uv=q;gl_Position=vec4(box.xy+q*box.zw,0,1);}`;
const FS=`#version 300 es
precision highp float;precision highp int;in vec2 uv;out vec4 frag;
uniform float fill,turn,seed,px;uniform int kind,oct;
uniform vec3 star,sun,c0,c1,c2,c3,airCol,cloudCol,glowCol;
uniform vec4 gas;    // bands, turbulence, contrast, haze
uniform vec4 land;   // sea share, craters, molten share, relief
uniform vec4 heat;   // mean, warmest, coldest (C), tidally locked
uniform vec4 sky;    // clouds, air, own light, ice possible
uint h3(ivec3 p){uvec3 v=uvec3(p)*uvec3(1664525u,1013904223u,2654435769u)+uint(seed*7919.);v.x+=v.y*v.z;v.y+=v.z*v.x;v.z+=v.x*v.y;v^=v>>16u;v.x+=v.y*v.z;v.y+=v.z*v.x;v.z+=v.x*v.y;return v.x^v.z;}
float h(ivec3 p){return float(h3(p)>>8u)/16777215.;}
float n(vec3 p){ivec3 i=ivec3(floor(p));vec3 f=fract(p);f=f*f*f*(f*(f*6.-15.)+10.);
  return mix(mix(mix(h(i),h(i+ivec3(1,0,0)),f.x),mix(h(i+ivec3(0,1,0)),h(i+ivec3(1,1,0)),f.x),f.y),
             mix(mix(h(i+ivec3(0,0,1)),h(i+ivec3(1,0,1)),f.x),mix(h(i+ivec3(0,1,1)),h(i+ivec3(1,1,1)),f.x),f.y),f.z)*2.-1.;}
const mat3 R=mat3(.0,.8,.6,-.8,.36,-.48,-.6,-.48,.64);
float fbm(vec3 p,int k){float s=0.,a=.5;for(int i=0;i<k;i++){s+=a*n(p);p=R*p*2.03+3.1;a*=.52;}return s;}
float ridge(vec3 p,int k){float s=0.,a=.5;for(int i=0;i<k;i++){float v=1.-abs(n(p));s+=a*v*v;p=R*p*2.1+1.7;a*=.5;}return s;}
vec2 crater(vec3 p,float size){                      // height and fresh ray brightness of bowls scattered over cells
  vec3 g=p*size;ivec3 b=ivec3(floor(g));float z=0.,ray=0.;
  for(int x=-1;x<=1;x++)for(int y=-1;y<=1;y++)for(int w=-1;w<=1;w++){ivec3 c=b+ivec3(x,y,w);uint k=h3(c+77);if((k&3u)==0u)continue;
    vec3 o=vec3(float(k&1023u),float((k>>10u)&1023u),float((k>>20u)&1023u))/1023.;vec3 at=vec3(c)+o;float on=abs(length(at)/size-1.)*size;if(on>.5)continue;
    float r=.16+.34*pow(o.x*o.y,.8),d=length(g-at)/r;if(d>1.9)continue;
    float bowl=d<1.?(d*d-1.)*.75:0.,rim=.38*exp(-pow((d-1.)/.2,2.));z+=(bowl+rim)*r;if((k&56u)==0u)ray+=smoothstep(1.9,.9,d)*.5;}
  return vec2(z/size,ray);}
float seaLevel(float s){return s<=0.?-9.:s>=1.?9.:.21*log(s/(1.-s))/1.35;}
float relief(vec3 p,int k){vec3 w=vec3(fbm(p*1.3+5.,3),fbm(p*1.3+11.,3),fbm(p*1.3+17.,3));float v=fbm(p*1.55+w*.85,k);return v+.22*ridge(p*3.1+w,max(k-3,2))*smoothstep(-.1,.35,v)-.06;}
vec3 spin(vec3 p,float a){float c=cos(a),s=sin(a);return vec3(c*p.x+s*p.z,p.y,-s*p.x+c*p.z);}
vec3 black(float t){                                 // colour of hot matter, 900..3500 K
  float x=clamp((t-900.)/2600.,0.,1.);return vec3(1.,mix(.16,.78,x),mix(.02,.5,x*x))*smoothstep(800.,1900.,t)*mix(.35,1.6,x);}
void main(){
  vec2 s=uv/fill;float r2=dot(s,s),r=sqrt(r2),edge=px/fill;
  vec3 col=vec3(0);float alpha=0.;
  if(r<1.+edge){
    vec3 N=vec3(s,sqrt(max(0.,1.-min(r2,1.))));if(r2>1.)N=vec3(s/r,0.);
    float ct=.956,st=.292;vec3 T=vec3(ct*N.x+st*N.y,-st*N.x+ct*N.y,N.z),L=vec3(ct*sun.x+st*sun.y,-st*sun.x+ct*sun.y,sun.z);
    bool lock=heat.w>.5;vec3 P=spin(T,turn);
    float day=dot(N,sun),mu=N.z;vec3 nn=N;vec3 base;float gloss=0.,lava=0.,own=0.;
    if(kind==0){
      float tu=gas.y,lat=P.y;vec3 q=P*vec3(1.6,3.6,1.6);
      vec3 w=vec3(fbm(q+3.,4),fbm(q*1.7+9.,4),fbm(q+21.,3));
      float y=lat+tu*.085*w.x+tu*.03*w.y;
      float storms=0.;vec3 S=P;
      for(int i=0;i<4;i++){float a=h(ivec3(i,5,1))*6.283,b=(h(ivec3(i,7,2))-.5)*1.3,z=(.05+.13*h(ivec3(i,3,3)))*(i==0?1.2:.7);
        vec3 c=vec3(cos(b)*cos(a),sin(b),cos(b)*sin(a));vec3 d=P-c;d.y*=1.9;float e=length(d)/z;if(e<2.5){float k=exp(-e*e*1.1)*tu;storms+=k*(i%2==0?1.:-.7);float g=2.6*k;vec3 m=S-c;S=c+m*cos(g)+cross(c,m)*sin(g);y+=(S.y-P.y)*.6;}}
      float f=gas.x,b1=n(vec3(y*f,seed*.13,1.5)),b2=n(vec3(y*f*2.7,4.5,seed*.07)),b3=n(vec3(y*f*7.1,8.5,2.5));
      float band=b1*.62+b2*.32+b3*.16;
      vec3 str=S*vec3(3.,1.,3.);str.y=y*34.;float fine=fbm(str+w*1.6*tu,oct>5?6:4);
      float curl=fbm(S*vec3(7.,17.,7.)+w*3.1,oct>5?6:4);
      float v=.5+gas.z*(band*.95+fine*.34*(.4+tu)+curl*.24*tu);
      base=v<.5?mix(c0,c1,smoothstep(.05,.5,v)):mix(c1,c2,smoothstep(.5,.95,v));
      base=mix(base,c3,clamp(abs(storms)*.75+smoothstep(.62,.95,abs(lat))*.45,0.,1.)*gas.z);
      base*=1.+.16*gas.z*curl;
      base=mix(base,(c1+c2)*.5,gas.w*.7);
      own=.55+.45*band*gas.z-.25*max(curl,0.);
    }else if(kind==1){
      float H=relief(P,oct)*(1.-.45*land.y),lvl=seaLevel(land.x),z=H;vec2 cr=vec2(0);
      if(land.y>0.){cr=crater(P,3.1)*vec2(1.,1.);cr+=crater(P.zxy,7.3)*vec2(1.,.8);if(oct>5){cr+=crater(P.yzx,17.)*vec2(1.1,.5);cr.x+=crater(P,39.).x*1.2;}}
      z+=cr.x*land.y*2.4;
      vec3 e1=normalize(cross(P,vec3(.13,1.,.21))),e2=cross(P,e1);float ep=oct>5?.004:.014;
      float hx=relief(P+e1*ep,oct)*(1.-.45*land.y),hy=relief(P+e2*ep,oct)*(1.-.45*land.y);
      if(land.y>0.){hx+=(crater(P+e1*ep,3.1).x+crater((P+e1*ep).zxy,7.3).x+(oct>5?crater((P+e1*ep).yzx,17.).x*1.1+crater(P+e1*ep,39.).x*1.2:0.))*land.y*2.4;
        hy+=(crater(P+e2*ep,3.1).x+crater((P+e2*ep).zxy,7.3).x+(oct>5?crater((P+e2*ep).yzx,17.).x*1.1+crater(P+e2*ep,39.).x*1.2:0.))*land.y*2.4;}
      vec3 g=(e1*(hx-z)+e2*(hy-z))/ep;
      bool sea=H<lvl;float up=clamp((H-max(lvl,-.5))*1.6,0.,1.);
      // warmth of this place: from the point under the star on a locked planet, from the equator otherwise
      float lit=dot(T,L),place=lock?mix(heat.z,heat.y,smoothstep(-.15,1.,lit)):mix(heat.y,2.*heat.x-heat.y,pow(abs(P.y),1.6)*1.15);
      place+=9.*fbm(P*5.+31.,4)-(sea?0.:26.*up);
      float tone=fbm(P*4.3+40.,min(oct,5));
      vec3 ground=mix(c0,c1,smoothstep(-.35,.4,tone+.6*(H-lvl)*step(-8.,lvl)));
      ground=mix(ground,c2,smoothstep(.12,.5,H+.25*tone)*.75);ground*=1.+.35*fbm(P*17.,oct>5?5:3);ground*=1.+cr.y*.5*land.y;
      float ice=sky.w*smoothstep(1.5,-5.,place);
      if(sea){float deep=smoothstep(0.,.35,lvl-H);base=mix(c3*2.1+vec3(.0,.02,.02),c3,deep);gloss=1.-ice;g*=.0;}
      else base=ground;
      vec3 white=vec3(.86,.91,.96)*(1.-.14*max(0.,fbm(P*7.+3.,4)+.1))*mix(vec3(1),vec3(.74,.86,.95),smoothstep(.55,.8,ridge(P*6.+w0(),4))*.75);
      base=mix(base,white,ice);
      nn=normalize(N-(vec3(ct*g.x-st*g.y,st*g.x+ct*g.y,g.z)*0.+spinBack(g,ct,st))*land.w*(sea&&ice<.5?0.:mix(1.,.45,ice)));
      if(land.z>0.){float v=ridge(P*3.4+fbm(P*2.,3)*.8,oct),hot=lock?smoothstep(-.25,.75,lit):.75;lava=smoothstep(1.02-.75*land.z*hot,1.25-.75*land.z*hot,v+.35*(.5-up));base=mix(base,c0*.4,lava*.7);float skin=ridge(P*9.+fbm(P*6.,3)*1.2,min(oct,6));lava*=mix(.10,1.25,smoothstep(.42,.95,skin))*(.55+.45*hot);}
      // clouds, their shadow and their own relief
      if(sky.x>0.){vec3 w=vec3(fbm(P*2.1+51.,4),fbm(P*2.1+57.,4),fbm(P*2.1+63.,3));vec3 cp=P*vec3(2.1,3.2,2.1)+w*1.5;
        float d=fbm(cp,oct)+.16*sin(P.y*9.+w.x*3.)+(lock?.5*(lit-.45)*min(1.,sky.x*2.):0.),cut=mix(.42,-.62,sky.x),k=smoothstep(cut,cut+.34,d);
        if(sky.x>.985){float m=fbm(P*vec3(1.4,4.6,1.4)+w*2.2,oct);base=cloudCol*(.9+.22*m);nn=N;gloss=0.;}
        else{float sh=smoothstep(cut,cut+.34,fbm(cp+vec3(.10,.07,.0),4)+.16*sin(P.y*9.+w.x*3.)+(lock?.5*(lit-.45)*min(1.,sky.x*2.):0.));base*=1.-.35*sh*(1.-k);base=mix(base,cloudCol*(.86+.16*d),k*.94);nn=normalize(mix(nn,N,k));gloss*=1.-k;lava*=1.-k*.8;}}
    }else base=c1*(1.+.05*fbm(P*3.,4));
    float dl=dot(nn,sun),soft=.02+.10*sky.y,lam=smoothstep(-soft,1.,dl)*max(0.,mix(dl,.5+.5*dl,sky.y*.12))*smoothstep(-soft*1.4,soft*2.,day);
    lam=kind==0?pow(max(0.,day*.94+.06),.86)*mix(1.,.55+.45*mu,.75):lam;
    col=base*star*lam*1.75;
    vec3 Hh=normalize(sun+vec3(0,0,1));if(gloss>0.)col+=star*gloss*(.75*pow(max(0.,dot(N,Hh)),190.)+.12*pow(max(0.,dot(N,Hh)),22.))*smoothstep(0.,.2,day);
    float rim=pow(1.-mu,3.2);col=mix(col,airCol*star*max(0.,day*.85+.2)*1.35,sky.y*(.10+.80*rim)*smoothstep(-.25,.25,day));
    float side=lock?mix(.16,1.,smoothstep(-.7,.7,day)):.8;col+=glowCol*lava*1.35+glowCol*side*(kind==0?sky.z*max(0.,own)*(.35+.65*mu):sky.z*.12*(1.-lava));
    alpha=smoothstep(1.+edge,1.-edge,r);col*=alpha;
  }
  if(r>1.-edge&&sky.y>0.){float w=.016+.03*sky.y,a=exp(-(max(r,1.)-1.)/w)*sky.y*smoothstep(1.28,1.05,r)*smoothstep(-.35,.45,dot(normalize(s),sun.xy)*1.05+.06);vec3 c=airCol*star*a*.85;col+=c*(1.-alpha);alpha=max(alpha,a*.8*(1.-alpha)+alpha);}
  col=col*(1.+col*.10)/(1.+col*.42);col=pow(max(col,0.),vec3(1./2.2));
  col+=(h(ivec3(gl_FragCoord.xy,9))-.5)/255.;frag=vec4(clamp(col,0.,1.)*1.,clamp(alpha,0.,1.));frag.rgb=min(frag.rgb,vec3(max(frag.a,.001)));
}`.replace('void main(){\n  vec2 s',`vec3 w0(){return vec3(.4,.2,.7);}
vec3 spinBack(vec3 g,float ct,float st){vec3 a=spin(g,-turn);return vec3(ct*a.x-st*a.y,st*a.x+ct*a.y,a.z);}
void main(){\n  vec2 s`).replace('(vec3(ct*g.x-st*g.y,st*g.x+ct*g.y,g.z)*0.+spinBack(g,ct,st))','spinBack(g,ct,st)');

const mix=(a,b,t)=>a.map((x,i)=>x+(b[i]-x)*t),clamp=(x,a,b)=>Math.max(a,Math.min(b,x));
const lin=c=>c.map(x=>Math.pow(x/255,2.2)),hex=s=>lin([1,3,5].map(i=>parseInt(s.slice(i,i+2),16)));
function along(table,t){let i=1;while(i<table.length-1&&t>table[i][0])i++;const [a,x]=table[i-1],[b,y]=table[i],k=clamp((t-a)/(b-a),0,1);return x.map((v,j)=>typeof v==='number'?v+(y[j]-v)*k:mix(v,y[j],k));}
const G=(t,...a)=>[t,a.map(v=>typeof v==='string'?hex(v):v)];
//            K     dark      middle    light     storms   contrast haze
const GIANT=[G(60,'#4f7fae','#6fa3c8','#9cc6da','#cfe4ee',.35,.55),G(95,'#8d7a5c','#c4ad84','#e6d9ba','#d8b48a',.75,.35),G(140,'#7d5236','#c39a70','#eadfc9','#b8674a',1,.1),
  G(200,'#9aa6b4','#cdd3da','#f3f4f3','#ffffff',.6,.25),G(270,'#7f9dbd','#b9cbdc','#eef3f7','#ffffff',.6,.25),G(380,'#1c4a86','#2f6aa8','#6f9fca','#9cc0dc',.5,.35),
  G(700,'#12326a','#1f4a86','#416fa6','#6d94bf',.5,.3),G(950,'#1a1f33','#2f3348','#564f5c','#6f6470',.6,.2),G(1250,'#1c1514','#3a2a26','#6a4c3d','#7d5a48',.75,.15),
  G(1550,'#4a332c','#86634f','#b99a80','#d9bfa3',.7,.2),G(2100,'#6a4132','#a87253','#d9ab80','#f0cfa6',.6,.25),G(3000,'#a4603c','#d99762','#f4cb94','#fff0cc',.45,.3)];
const SMALL=[G(60,'#3f74a8','#5b98c4','#86bcd6','#c8e2ec',.3,.6),G(140,'#5f97a8','#86b9c2','#b4d8d8','#e4f1ee',.3,.6),G(260,'#8aa9b8','#b5cbd2','#dfe9ea','#ffffff',.35,.55),G(420,'#4a7396','#6f9ab8','#a3c1d2','#c9dbe4',.3,.6),
  G(750,'#6c6f86','#8f90a2','#b5b0b5','#cbc4c4',.25,.7),G(1050,'#6f5a58','#96796f','#b99a89','#cdb29f',.35,.6),G(1500,'#5a3a2e','#91604a','#c0906e','#dcb48e',.5,.35),G(2300,'#8a4b30','#c47c50','#ecb884','#ffe0b0',.4,.3)];
// The light of the star as the main screen and the planet from orbit have it: atlas/star.js, with the same habit of the eye.
function starLight(k){const S=window.GenesisStar,c=S.linear(k),w=S.balance(c),v=c.map((x,i)=>x*w[i]),y=v[0]*.25+v[1]*.65+v[2]*.1;return v.map(x=>x*.95/y);}
function heatGlow(k){const x=clamp((k-900)/2600,0,1),s=clamp((k-1050)/900,0,1);return [1,.16+.5*x,.02+.3*x*x].map(v=>v*s*(.3+1.1*x));}
function hash(s){let h=2166136261;for(const c of s)h=Math.imul(h^c.charCodeAt(0),16777619);return h>>>0;}
function look(p){
  const id=hash(p.id),rnd=i=>((Math.imul(id^(i*0x9e3779b1),0x85ebca6b)>>>0)%10007)/10007,o={seed:id%9973+1,star:starLight(p.teff),turn:rnd(9)*6.28,
    c0:[0,0,0],c1:[.12,.13,.15],c2:[.2,.2,.2],c3:[1,1,1],gas:[0,0,0,0],land:[0,0,0,0],heat:[0,0,0,p.locked?1:0],sky:[0,.15,0,0],air:[.3,.5,.9],cloud:[.9,.9,.9],glow:[0,0,0],kind:2};
  const kelvin=p.surface==='envelope'||p.surface==null?p.teq||p.model:p.ground;
  if(!p.radius||!kelvin&&!p.radius)return o;
  const cool=kelvin||140,gassy=p.surface==='envelope'||p.surface==null&&p.radius>=1.64;
  if(gassy){
    const small=clamp((6.5-p.radius)/3.5,0,1),big=along(GIANT,cool),wee=along(SMALL,cool),c=big.map((v,i)=>typeof v==='number'?v+(wee[i]-v)*small:mix(v,wee[i],small));
    const shift=[1+.16*(rnd(1)-.5),1,1+.16*(rnd(2)-.5)],tint=v=>v.map((x,i)=>x*shift[i]);
    Object.assign(o,{kind:0,c0:tint(c[0]),c1:tint(c[1]),c2:tint(c[2]),c3:tint(c[3]),gas:[(p.locked?3.2:6.5)+4*rnd(3)-2*small,(p.locked?1.5:.85)*(.7+.6*rnd(4)),c[4]*(.8+.4*rnd(5)),c[5]],
      sky:[0,cool>1700?.35:.6+.25*small,cool>1100?1:0,0],air:mix(tint(c[2]),cool>1300?[1,.55,.3]:[.35,.6,1],.55),glow:heatGlow(cool*(p.locked?1.02:1))});
    return o;
  }
  const g=p.ground||p.teq||p.model||250,C=g-273,pa=p.pa||0,air=clamp(.16*Math.log10(1+pa/300),0,1),sea=p.ocean>1?p.ocean/1000:0,frozen=p.climate==='frozen'||sea>0&&C<-5;
  o.kind=1;o.heat=[C,(p.warm||g)-273,(p.night||g-40)-273,p.locked?1:0];o.air=[.30,.55,1];o.cloud=[.93,.94,.95];
  const rock=[['#4a4440','#7d736a','#a69a8c'],['#574a40','#8d7862','#b6a184'],['#3f3d40','#6c6a6c','#97938f'],['#5b4238','#8f6650','#b98f70']][Math.floor(rnd(1)*4)].map(hex);
  [o.c0,o.c1,o.c2]=rock;o.land=[sea,pa<2e3?1:pa<3e4?.35:0,0,.05];
  // Somebody made this planet up and chose the colour of its ground (forge/system.js ROCKS), its craters and its clouds.
  const own=p.tone&&(()=>{[o.c0,o.c1,o.c2]=[p.tone.rock.map(v=>v*.8),p.tone.soil,p.tone.sand];});if(p.craters!=null)o.land[1]=Math.min(1,o.land[1]*p.craters);
  if(p.surface==='water-world')o.land[0]=1;if(own)own();
  if(p.climate==='airless'||pa<50){o.sky=[0,0,0,C<-90?.85*(rnd(5)>.35):0];if(C>250){o.c0=hex('#2b2625');o.c1=hex('#4c4340');o.c2=hex('#6e6058');}if(own)own();}
  else if(p.climate==='runaway'||pa>4e6){const w=clamp((g-600)/1000,0,1);o.cloud=mix(mix(hex('#eadcb6'),hex('#dfe0dc'),rnd(4)),hex('#c08a5c'),w);o.sky=[1,.75,0,0];o.air=mix([1,.86,.6],[1,.6,.35],w);}
  else if(p.climate==='dry'){[o.c0,o.c1,o.c2]=[['#6b3d26','#b0703f','#d6a271'],['#7a5a3c','#b99566','#dcc398'],['#4d3a34','#87604c','#b58a6b']][Math.floor(rnd(2)*3)].map(hex);if(own)own();
    o.sky=[.12+.25*rnd(3),clamp(air,.12,.8),0,C<-60?.5:0];o.air=[.95,.68,.45];o.cloud=hex('#e6d3b8');
    if(own){const w=clamp(pa/1e5,0,1);o.sky[0]*=1-w;o.air=mix(o.air,[.30,.55,1],.8*w);}}      // thick clear air is blue over dry ground as well, dust colours only a thin one
  else{o.c3=hex(p.teff&&p.teff<3800?'#0b2436':'#0a2a55');o.sky=[frozen?.22+.2*rnd(3):.42+.18*rnd(3),clamp(air,.25,.85),0,1];if(p.cloud!=null&&!frozen)o.sky[0]=p.cloud;
    if(p.stage>=3&&C>-20){o.c0=mix(o.c0,hex(p.teff<3900?'#2a2a1c':'#2f4a26'),.8);o.c1=mix(o.c1,hex(p.teff<3900?'#4a4227':'#6b7a3f'),.6);}}
  if(p.melt||g>1350){const m=clamp((g-1200)/900,.25,1);[o.c0,o.c1,o.c2]=['#1a1514','#2c2320','#43342d'].map(hex);o.land=[0,0,m,.06];o.sky=[0,clamp(air,.0,.5),clamp((g-1700)/1500,0,.6),0];o.air=[1,.5,.25];o.glow=heatGlow(Math.max(1500,g)).map(v=>v*1.25);}
  return o;
}

let gl=null,board,at={},dead=false;
function start(){
  board=document.createElement('canvas');gl=board.getContext('webgl2',{alpha:true,premultipliedAlpha:true,antialias:false,preserveDrawingBuffer:true});
  if(!gl){dead=true;return;}
  const make=(t,s)=>{const x=gl.createShader(t);gl.shaderSource(x,s);gl.compileShader(x);if(!gl.getShaderParameter(x,gl.COMPILE_STATUS)&&!gl.isContextLost())throw Error(gl.getShaderInfoLog(x));return x;};
  const pr=gl.createProgram();gl.attachShader(pr,make(gl.VERTEX_SHADER,VS));gl.attachShader(pr,make(gl.FRAGMENT_SHADER,FS));gl.linkProgram(pr);
  if(!gl.getProgramParameter(pr,gl.LINK_STATUS)&&!gl.isContextLost())throw Error(gl.getProgramInfoLog(pr));gl.useProgram(pr);
  for(const u of ['fill','turn','seed','px','kind','oct','star','sun','c0','c1','c2','c3','airCol','cloudCol','glowCol','gas','land','heat','sky','box'])at[u]=gl.getUniformLocation(pr,u);
  gl.bindBuffer(gl.ARRAY_BUFFER,gl.createBuffer());gl.bufferData(gl.ARRAY_BUFFER,new Float32Array([-1,-1,3,-1,-1,3]),gl.STATIC_DRAW);const q=gl.getAttribLocation(pr,'q');gl.enableVertexAttribArray(q);gl.vertexAttribPointer(q,2,gl.FLOAT,false,0,0);
  board.addEventListener('webglcontextlost',e=>{e.preventDefault();gl=null;});
}
const S=(()=>{const v=[-.56,.38,.72],l=Math.hypot(...v);return v.map(x=>x/l);})();
function draw(o,size,opt){
  gl.uniform4f(at.box,0,0,1,1);gl.uniform1f(at.fill,opt.fill||.86);gl.uniform1f(at.px,2/size);gl.uniform1f(at.turn,o.turn+(opt.turn||0));gl.uniform1f(at.seed,o.seed);
  gl.uniform1i(at.kind,o.kind);gl.uniform1i(at.oct,size>300?8:size>110?6:4);
  gl.uniform3fv(at.star,o.star);gl.uniform3fv(at.sun,opt.sun||S);for(const [u,v] of [['c0',o.c0],['c1',o.c1],['c2',o.c2],['c3',o.c3],['airCol',o.air],['cloudCol',o.cloud],['glowCol',o.glow]])gl.uniform3fv(at[u],v);
  for(const u of ['gas','land','heat','sky'])gl.uniform4fv(at[u],o[u]);
  gl.drawArrays(gl.TRIANGLES,0,3);
}
function ready(){if(!gl&&!dead)start();return !dead;}
function paint(canvas,o,opt={}){
  const n=canvas.width,g=canvas.getContext('2d');g.clearRect(0,0,n,n);
  if(!ready()){flat(g,o,n/2,n/2,n/2*(opt.fill||.86));return;}
  if(board.width<n||board.height<n)board.width=board.height=n;
  gl.disable(gl.SCISSOR_TEST);gl.viewport(0,board.height-n,n,n);gl.clearColor(0,0,0,0);gl.clear(gl.COLOR_BUFFER_BIT);draw(o,n,opt);g.drawImage(board,0,0,n,n,0,0,n,n);
}
const css=c=>'rgb('+c.map(x=>Math.round(255*Math.pow(clamp(x,0,1),1/2.2))).join()+')';
function flat(g,o,x,y,r){const q=g.createRadialGradient(x-r*.4,y-r*.35,r*.1,x,y,r),c=o.sky[0]>.9?o.cloud:o.land[0]>.5?o.c3:o.c1;q.addColorStop(0,css(c.map(v=>v*1.7)));q.addColorStop(.6,css(c));q.addColorStop(1,'#05070c');g.fillStyle=q;g.beginPath();g.arc(x,y,r,0,7);g.fill();}
function sheet(looks,cell,done){
  const cols=Math.ceil(Math.sqrt(looks.length)),c=document.createElement('canvas');c.width=c.height=cols*cell;const g=c.getContext('2d');let i=0;const row=16;
  const part=()=>{const t=performance.now();
    while(i<looks.length&&performance.now()-t<12){const k=Math.min(row*row,looks.length-i);
      if(!ready()){for(let j=0;j<k;j++,i++)flat(g,looks[i],(i%cols+.5)*cell,(Math.floor(i/cols)+.5)*cell,cell*.45);continue;}
      const n=row*cell;if(board.width<n||board.height<n)board.width=board.height=n;gl.enable(gl.SCISSOR_TEST);gl.clearColor(0,0,0,0);
      for(let j=0;j<k;j++){const x=(j%row)*cell,y=board.height-(Math.floor(j/row)+1)*cell;gl.viewport(x,y,cell,cell);gl.scissor(x,y,cell,cell);gl.clear(gl.COLOR_BUFFER_BIT);draw(looks[i+j],cell,{fill:.92});}
      gl.disable(gl.SCISSOR_TEST);
      for(let j=0;j<k;j++,i++)g.drawImage(board,(j%row)*cell,Math.floor(j/row)*cell,cell,cell,(i%cols)*cell,Math.floor(i/cols)*cell,cell,cell);}
    done({canvas:c,cols,cell,count:i,ready:i>=looks.length});if(i<looks.length)setTimeout(part,8);};
  part();
}
window.GenesisView={look,paint,sheet};
})();
