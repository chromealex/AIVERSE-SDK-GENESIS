#pragma once
// Fallen leaves for the shader of the ground: every leaf is a sheet of its own, curled and lying askew over the ones below, cut by the ray of the eye.
// The same leaf is the same leaf from three metres to a centimetre: near by it only shows its veins and fibres, at their true size. Which leaves
// lie there is said by the plant that dropped them (`leaves` in library.json); where a single one lies is made up. Needs Grains.h.
//   mcLeafA  kind (1 broad, 2 strip of a palm frond, 6 blade of grass; the others are in Litter.h), length and half width in metres, share of the places taken
//   mcLeafB  how high they are heaped, metres; how curled; how grey with age; 0
namespace genesis::world {
inline constexpr const char* kLeafGlsl=R"glsl(
vec3 mcGreen=vec3(.05,.10,.02);      // the living leaf of this planet, for the blades of grass
struct McLeaf { float t; vec3 n; uvec2 id; vec2 at; float size, z; };
// Leaves of one layer along the ray o + v t between a and b; keeps the last one the ray leaves. at: along and across the leaf, metres.
void mcStrew(ivec2 block,float cell,vec4 A,vec4 B,float base,uint key,vec3 o,vec3 v,float a,float b,inout McLeaf hit){
  float N=floor(8./cell+.5); cell=8./N; vec2 mid=o.xy+v.xy*clamp((base-o.z)/v.z,a,b), c0=floor(mid/cell); float slip=B.x*1.1*length(v.xy)/abs(v.z);
  for(int k=0;k<9;k++){ ivec2 c=ivec2(c0)+ivec2(k%3-1,k/3-1); uvec2 id=mcDice(c+block*int(N),key); vec4 e=mcBytes(id.x),g=mcBytes(id.y); if(e.x>A.w) continue;      // towards a border the leaves are fewer; the last of them shrink, or it would cut them
    float whole=smoothstep(0.,.10,A.w-e.x)+.001,L=A.y*(.62+.38*e.y)*.5*whole,W=A.z*(.70+.30*e.z)*whole,w=e.w*6.2831853; vec2 m0=mid-(vec2(c)+.5+(g.xy-.5)*.8)*cell; if(dot(m0,m0)>(L+W+slip)*(L+W+slip)) continue; vec4 u=mcBytes(id.x*0x9E3779B1u^id.y); vec2 X=vec2(cos(w),sin(w)); vec3 q=o-vec3((vec2(c)+.5+(g.xy-.5)*.8)*cell,base+B.x*.30*(u.x-.3)); vec2 p=vec2(dot(q.xy,X),dot(q.xy,vec2(-X.y,X.x))),d=vec2(dot(v.xy,X),dot(v.xy,vec2(-X.y,X.x)));
    // z = lean x + roll y + bow x^2 + curl y^2
    float lean=(g.z-.5)*B.x*1.3/L,roll=(g.w-.5)*.5*B.y,bow=(u.y-.35)*B.x*1.2/(L*L),curl=(u.z-.18)*B.y*.62/W;
    // The sheet stays within `tall` of its middle, so the ray meets it no farther aside than it slips in that height. Most strips of a palm go here: they are fourteen times as long as wide.
    float E=A.x<1.5?W*1.6:W*1.2,tall=(abs(lean)+abs(bow)*L)*L+(abs(roll)+abs(curl)*E)*E,slip_=(tall+B.x*.30*abs(u.x-.3))/abs(v.z); if(abs(dot(m0,vec2(-X.y,X.x)))>E+slip_*abs(d.y)||abs(dot(m0,X))>L+slip_*abs(d.x)) continue;
    float qa=bow*d.x*d.x+curl*d.y*d.y,qb=lean*d.x+roll*d.y+2.*(bow*p.x*d.x+curl*p.y*d.y)-v.z,qc=lean*p.x+roll*p.y+bow*p.x*p.x+curl*p.y*p.y-q.z,D=qb*qb-4.*qa*qc; if(D<0.) continue; D=sqrt(D);
    for(int s=0;s<2;s++){ float t; if(abs(qa)<1e-5){ if(s==1) break; t=-qc/qb; } else t=(-qb+(s==0?D:-D))/(2.*qa); if(t<max(a,hit.t)||t>b) continue; vec2 x=p+d*t; float l=x.x/L; if(abs(l)>1.) continue;
      float edge; if(A.x<1.5){ float r=1.-l*l; edge=W*r*(.80+.36*l*-.6+.14*sin(l*19.+u.w*40.)*r)*1.25; } else edge=W*min(1.,(1.-l)*2.2+.10)*(1.-.18*sin(l*7.+u.w*30.)*sin(l*3.+e.z*20.));
      // Bites and torn ends.
      if(A.x<2.5){ float tear=sin(x.y*(A.x<1.5?260.:900.)+u.w*50.)*.5+.5; if(l<-.93+.10*tear||(u.w>.62&&length(vec2((l-(u.x-.5)*1.4)*L*.8,abs(x.y)-edge))<W*.42*u.y)) continue; }
      if(abs(x.y)>edge) continue; vec3 m=vec3(-(lean+2.*bow*x.x),-(roll+2.*curl*x.y),1.); m=normalize(vec3(X*m.x+vec2(-X.y,X.x)*m.y,m.z)); hit=McLeaf(t,m,id,x,edge,o.z+v.z*t); } } }
// Blades of grass, met from the top layer down: the first one hides the rest. The loop keeps no more than how far it is and which one; how it lies is worked out once,
// after it, for every value kept alive through a loop is paid for in every pixel. A blade is a flat strip that lies askew and bends aside; it is hollow only for the light.
// from, step: the layers asked. Gives the distance, the place along and across the blade and its half width there; mcBlade: which one.
uvec2 mcBlade=uvec2(0);
vec4 mcGrass(ivec2 block,vec4 A,vec4 B,uint key,vec3 o,vec3 v,float a,float b,int from,int step_,float layers){
  float N=floor(8./(A.y*.46)+.5),cell=8./N; vec2 aside=v.xy/v.z; float reach=A.z+B.x*.5*length(aside); vec4 met=vec4(0);
  for(int j=from*9+8;j>=0;j--){ int row=j/9,k=j-row*9; if(k==8&&met.x>0.) break; if((from-row)%step_!=0) continue; float base=B.x*(.15+float(row)/layers),t0=(base-o.z)/v.z; if(t0<a) continue; vec2 mid=o.xy+v.xy*t0; ivec2 c=ivec2(floor(mid/cell))+ivec2(k%3-1,k/3-1);
    uvec2 id=mcDice(c+block*int(N),key+uint(row)); vec4 e=mcBytes(id.x),g=mcBytes(id.y); if(e.x>A.w) continue; float whole=smoothstep(0.,.10,A.w-e.x)+.001,L=A.y*(.62+.38*e.y)*.5*whole; vec2 m=mid-(vec2(c)+.5+(g.xy-.5)*.8)*cell; if(dot(m,m)>(L+reach)*(L+reach)) continue;
    vec2 X=vec2(cos(e.w*6.2831853),sin(e.w*6.2831853)),p=vec2(dot(m,X),dot(m,vec2(-X.y,X.x))),d=vec2(dot(aside,X),dot(aside,vec2(-X.y,X.x))); float lean=(g.z-.5)*B.x*1.3/L,roll=(g.w-.5)*.5*B.y,up=(lean*p.x+roll*p.y+B.x*.3*(fract(e.y*7.)-.3))/max(1.-lean*d.x-roll*d.y,.3); p+=d*up;
    float l=p.x/L; if(abs(l)>1.) continue; p.y-=(fract(e.w*5.)-.5)*.34*l*l*L; float edge=A.z*(.70+.30*e.z)*whole*min(1.,(1.-l)*2.2+.10); if(abs(p.y)>edge) continue; float t=t0+up/v.z; if(t<=max(a,met.x)||t>b) continue; met=vec4(t,p,edge); mcBlade=id; }
  return met; }
// From how small a pixel on what lies there is worth a ray of its own: the last half metre for grass and needles; farther off their sheet is as sharp, lies closer and costs a third.
float mcLies(vec4 A,float px){ return A.x>5.5||A.x>2.5&&A.x<3.5?smoothstep(.00022,.00011,px):A.x<2.5?smoothstep(3.,1.1,px/A.z)*(MC_LEAN==1?smoothstep(.002,.0014,px):smoothstep(.03,.016,px)):smoothstep(1.3,.45,px/A.z); }
int mcLayers(vec4 A){ return A.x>5.5&&(MC_LEAN==1||mcThrift.x<2)?2:3; }
// What the eye meets, asked before the earth under it is worked out: where a blade covers it nobody sees the earth.
McLeaf mcMet(int i,vec4 A,vec4 B,ivec2 block,vec2 p,float away,vec3 v){
  McLeaf hit=McLeaf(0.,vec3(0,0,1),uvec2(0),vec2(0),0.,0.); int layers=mcLayers(A); uint key=uint(5000+i*7); float step_=1./float(layers),cell=A.x>1.5?A.y*.46:A.y*.66; vec3 w=normalize(vec3(v.xy,max(v.z,.20)));
  if(A.x>5.5){ vec4 m=mcGrass(block,A,B,key,vec3(p,0),w,0.,min(.6,away*.92),layers-1,1,float(layers)); if(m.x<=0.) return hit;
    vec4 e=mcBytes(mcBlade.x),g=mcBytes(mcBlade.y); vec2 X=vec2(cos(e.w*6.2831853),sin(e.w*6.2831853)); vec2 s=vec2((g.z-.5)*B.x*1.3/(A.y*(.62+.38*e.y)*.5),(g.w-.5)*.5*B.y+m.z/m.w*(e.z-.18)*B.y*1.24); return McLeaf(m.x,normalize(vec3(-X*s.x-vec2(-X.y,X.x)*s.y,1.)),mcBlade,m.yz,m.w,w.z*m.x); }
  for(int k=0;k<layers;k++) mcStrew(block,cell,A,B,B.x*(.15+step_*float(k)),key+uint(k),vec3(p,0),w,0.,min(.6,away*.92),hit);
  return hit; }
void mcLitter(McLeaf hit,int i,vec4 A,vec4 B,ivec2 block,vec2 p,float px,float away,vec3 v,vec3 sun,inout vec3 alb,inout vec3 n,inout float rough,inout float sky,inout float lit){
  float seen=mcLies(A,px); if(seen<=0.) return; uint key=uint(5000+i*7); vec3 w=normalize(vec3(v.xy,max(v.z,.20))),o=vec3(p,0); float far=.6,cell=A.x>1.5?A.y*.46:A.y*.66;      // a leaf above the eye is behind it
  int layers=mcLayers(A); float step_=1./float(layers); bool thrifty=A.x>5.5&&(MC_LEAN==1||mcThrift.y==0);
  bool leaf=hit.t>0.; vec3 at=o+w*hit.t; float s=1.;
  if(thrifty) s=leaf?1.:.7;      // without shadows the earth under grass is evenly dimmer
  else if(sun.z>.02&&mcSunny>.004){ vec3 l=normalize(vec3(sun.xy,max(sun.z,.22)));
    if(A.x>5.5){ mcBlade=hit.id; if(mcGrass(block,A,B,key,at,l,.0006,far,layers-1,layers,float(layers)).x>0.&&mcBlade!=hit.id) s=.3; }      // only the top layer throws a shadow: a third of the price, and nobody counts them
    else { McLeaf z=McLeaf(.0006,vec3(0),uvec2(0),vec2(0),0.,0.); for(int k=0;k<layers;k++){ float up=B.x*(.15+step_*float(k)); mcStrew(block,cell,A,B,up,key+uint(k),at+vec3(0,0,.0004),l,.0006,far,z); if(z.t>.0006) break; } if(z.t>.0006&&z.id!=hit.id) s=A.x<2.5?.16:.3; } }
  float open=mix(.42,1.,smoothstep(-.2,1.1,hit.z/B.x));
  if(leaf){ px*=max(1.-hit.t/away,.04); vec4 e=mcBytes(hit.id.x^hit.id.y*0x85EBCA77u),g=mcBytes(hit.id.y); float x=hit.at.x,y=hit.at.y,W=max(hit.size,1e-4),old=clamp(B.z+(e.x-.5)*.9,0.,1.); vec3 c; float line=0.,ridge=0.; vec2 q=vec2(x,y)+4.+e.zw*2.;
    if(A.x<1.5){ c=mix(mix(vec3(.30,.155,.060),vec3(.40,.25,.095),e.y),vec3(.155,.095,.058),old); c=mix(c,vec3(.33,.20,.05),step(.93,e.z));
      float rib=smoothstep(.0009+px,.0003,abs(y)),n1=(x-abs(y)*.62)/.0105,s1=abs(fract(n1)-.5)*.0105,side=smoothstep(.00045+px,.0001,s1)*smoothstep(1.,.86,abs(y)/W); line=max(rib,side*.7); ridge=(fract(n1)-.5)*.22; c*=.90+.20*mcNoise(ivec2(e.xy*255.),q,.03125,key+3u); c=mix(c,c*vec3(.42,.38,.36),smoothstep(.60,.74,mcNoise(ivec2(e.zw*255.),q,.0078125,key+4u))*.8*(.4+old));
      float net=smoothstep(.00022,.00010,px); if(net>0.){ vec2 u=q/.0009,cc=floor(u); float d1=9.,d2=9.; for(int k=0;k<9;k++){ vec2 h=cc+vec2(k%3-1,k/3-1); vec2 f=h+mcBytes(mcDice(ivec2(h),key+5u).x).xy*.8+.1-u; float d=dot(f,f); if(d<d1){ d2=d1; d1=d; } else if(d<d2) d2=d; } line=max(line,net*.55*smoothstep(.22,.04,sqrt(d2)-sqrt(d1))); } }
    else { c=mix(mix(vec3(.42,.285,.135),vec3(.32,.20,.09),e.y),vec3(.20,.165,.125),old);
      // Grass that lies: green, or dried to straw from the tip down, the ribs of the blade pale.
      if(A.x>5.5){ float lum=dot(mcGreen,vec3(.3,.59,.11)); vec3 straw=mix(vec3(1.75,1.22,.50)*lum,mcGreen,step(.7,B.z)*.8)*(1.15+.5*g.y),green=mcGreen*(.85+.65*e.y); c=mix(green,straw,smoothstep(.45,.75,old+.30*x/max(A.y*.5,1e-3))); } float n1=y/.0011+e.z*9.,fib=mcNoise(ivec2(e.xy*255.),vec2(x*.03125+1.,y+2.)+e.zw,.0009765625,key+3u); line=smoothstep(.0011,.0004,px)*.8*smoothstep(.36,.5,abs(fract(n1)-.5)); ridge=sin(n1*6.2831853)*.30*smoothstep(.0011,.0004,px); float hair=smoothstep(.00010,.00004,px); if(hair>0.){ float n2=y/.00016+sin(x*900.+e.z*9.)*.5,row=floor(n2),u2=x/.0021+mcBytes(mcDice(ivec2(int(row),7),key+6u).x).x*7.; vec4 h=mcBytes(mcDice(ivec2(row,floor(u2)),key+7u).x); c*=mix(1.,(.90+.18*h.x)*(1.-.30*smoothstep(.30,.5,abs(fract(n2)-.5)))*(1.-.10*smoothstep(.40,.5,abs(fract(u2)-.5))),hair); ridge+=sin(n2*6.2831853)*.22*hair; } c*=.72+.56*mix(.5,fib,smoothstep(.0012,.0004,px)); c*=mix(1.,.66,smoothstep(.0012+px,.0003,abs(y))); c=mix(c,c*vec3(.35,.32,.30),smoothstep(.62,.78,mcNoise(ivec2(e.zw*255.),q,.03125,key+4u))*.85); }
    c*=mix(1.,.93+.14*mcNoise(ivec2(e.xy*255.),q,.000244140625,key+8u),smoothstep(.0002,.00006,px));
    c=mix(c,c*vec3(1.35,1.28,1.12),line*.55); vec3 N=normalize(hit.n+vec3(-ridge*sin(e.w*6.28),ridge*cos(e.w*6.28),0.)*.8); if(dot(N,v)<0.) N=-N; N.z=abs(N.z);
    if(A.x<2.5) c*=1.+.35*max(-dot(hit.n,sun),0.); alb=mix(alb,c*(.56+.24*open),seen); n=normalize(mix(n,N,seen)); rough=mix(rough,A.x<1.5?.62:.70,seen); }
  if(leaf){ sky=mix(sky,open,seen); lit=mix(lit,s,seen); } else { sky*=mix(1.,open,seen); lit*=mix(1.,s,seen); } }      // what is under a leaf throws no shadow on it
)glsl";
} // namespace genesis::world
