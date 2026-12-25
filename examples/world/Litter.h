#pragma once
// What lies under trees besides leaves, for the shader of the ground: fallen needles and twigs as round rods. Everything is
// cut by the ray of the eye like the grains and the leaves; no textures, no meshes, nothing kept in memory. Moss stands as
// bodies of its own, Moss.h. Which kind lies there: `leaves` in library.json; where a single one lies is made up. Needs Grains.h.
//   mcLeafA  kind (3 needles, 4 twigs; 6, grass, is drawn by Leaves.h), length and half width in metres, share of the places taken
//   mcLeafB  how high they are heaped, metres; needles side by side in a bunch; how grey with age; 0
namespace genesis::world {
inline constexpr const char* kLitterGlsl=R"glsl(
struct McRod { float t; vec3 n; uvec2 id; vec2 at; float r, l, z; };     // at: along the rod and round it, metres; l: half length
// Rods along the ray o + v t, t from a to b: bunches of nearly parallel needles, or single twigs. A bunch costs as much as one needle.
void mcRods(ivec2 block,vec4 A,vec4 B,float base,uint key,vec3 o,vec3 v,float a,float b,inout McRod hit){
  float N=floor(8./(A.y*.75)+.5),cell=8./N,lane=A.z*8.5,half_=B.y*.5; vec2 mid=o.xy+v.xy*clamp((base-o.z)/v.z,a,b),c0=floor(mid/cell); bool twig=A.x>3.5; float slip=B.x*.55*length(v.xy)/v.z;       // how far the ray goes aside within the height of one layer
  for(int k=0;k<9;k++){ vec2 cc=c0+vec2(k%3-1,k/3-1); uvec2 id=mcDice(ivec2(cc)+block*int(N),key); vec4 e=mcBytes(id.x),g=mcBytes(id.y); if(e.x>A.w) continue;
    float L=A.y*(twig?.22+.78*e.y*e.y:.8+.2*e.y)*.5*smoothstep(0.,.12,A.w-e.x),r=A.z*(twig?.16+.84*e.y*e.y*(.4+.6*e.z):1.),reach=slip+(twig?L*1.45:L*1.2+half_*lane*.5); vec2 m=mid-(cc+.5+(g.xy-.5)*.7)*cell; if(dot(m,m)>reach*reach) continue; float w=e.w*6.2831853; vec2 X=vec2(cos(w),sin(w)); float y=dot(m,vec2(-X.y,X.x)); if(abs(dot(m,X))>L*1.35+slip||abs(y)>half_*lane+L*(twig?.62:.15)+slip) continue;
   for(int j=0;j<(twig&&e.z>.35?2:1);j++){ vec2 c1=(cc+.5+(g.xy-.5)*.7)*cell; if(j>0){ c1+=X*L*(g.w-.5)*.7; w+=g.z>.5?.65:-.65; X=vec2(cos(w),sin(w)); L*=.48; r*=.6; c1+=X*L; }      // a side shoot of the twig
    vec3 q=o-vec3(c1,base+B.x*.16*(g.z-.5)); vec2 p=vec2(dot(q.xy,X),dot(q.xy,vec2(-X.y,X.x))),d=vec2(dot(v.xy,X),dot(v.xy,vec2(-X.y,X.x))); float lean=(g.w-.5)*B.x*.9/L,t=-q.z/v.z,x=p.x+d.x*t; t=(lean*x-q.z)/(v.z-lean*d.x*.5); x=p.x+d.x*t; y=p.y+d.y*t;
    vec4 h=g; float mine=0.; if(!twig){ y-=(e.z-.5)*.22*x*x/L; mine=floor(y/lane); if(abs(mine+.5)>half_) continue; h=mcBytes(mcDice(ivec2(int(mine),int(id.x&65535u)),key+9u).x); if(h.x>.85) continue; x-=(h.w-.5)*L*.7; }
    // Where the middle of the rod is: needles sway within their lane, a twig bends and has a knee.
    float u=x/L,yc=twig?L*(.16*(h.x-.5)*u*u+.05*abs(u-(h.y-.5))+.012*sin(u*9.+h.z*40.)):(mine+.5)*lane+(lane*.5-r)*((h.y-.5)+1.3*(h.z-.5)*u+.5*(h.w-.5)*u*u),zc=lean*x+(twig?0.:B.x*.10*(h.z-.5)); if(twig) r*=1.-.30*u; else r*=min(1.,(1.02-abs(u))*7.);
    float ry=y-yc,rz=q.z+v.z*t-zc,qa=d.y*d.y+v.z*v.z,qb=ry*d.y+rz*v.z,D=qb*qb-qa*(ry*ry+rz*rz-r*r); if(D<=0.) continue; float s=(sqrt(D)-qb)/qa; t+=s; if(t<=max(a,hit.t)||t>b) continue; x+=d.x*s; if(abs(x)>L) continue;
    vec2 n=vec2(ry+d.y*s,rz+v.z*s)/r; hit=McRod(t,normalize(vec3(vec2(-X.y,X.x)*n.x-X*lean*n.y,n.y)),id+uvec2(uint(int(mine)+64)*7919u,0u),vec2(x,atan(n.x,n.y)*r),r,L,o.z+v.z*t); } } }
// The sheets of needles, twigs and turf are pictures of them: where they are bodies only bare soil is left.
float mcSwept(vec4 A,float px){ return A.x>5.5||A.x>2.5&&A.x<4.5?mcLies(A,px):0.; }
McRod mcMetRod(int i,vec4 A,vec4 B,ivec2 block,vec2 p,float away,vec3 v){
  McRod hit=McRod(0.,vec3(0,0,1),uvec2(0),vec2(0),0.,1.,0.); bool twig=A.x>3.5; int layers=twig||MC_LEAN==1||mcThrift.x<2?2:3; float step_=B.x/float(layers); vec3 w=normalize(vec3(v.xy,max(v.z,.28)));
  for(int k=layers-1;k>=0;k--){ mcRods(block,A,B,step_*(float(k)+.4),uint(5000+i*7+k),vec3(p,0),w,0.,min(.5,away*.92),hit); if(hit.t>0.&&!twig) break; }     // from the top down: the first layer met hides the rest
  return hit; }
void mcFallen(McRod hit,int i,vec4 A,vec4 B,ivec2 block,vec2 p,float px,float away,vec3 v,vec3 sun,inout vec3 alb,inout vec3 n,inout float rough,inout float sky,inout float lit){
  float seen=mcLies(A,px); if(seen<=0.) return; uint key=uint(5000+i*7); vec3 w=normalize(vec3(v.xy,max(v.z,.28))),o=vec3(p,0); bool twig=A.x>3.5; int layers=twig||MC_LEAN==1||mcThrift.x<2?2:3; float far=.5,step_=B.x/float(layers);
  bool rod=hit.t>0.; vec3 at=o+w*hit.t; float s=1.; if(!twig&&(MC_LEAN==1||mcThrift.y==0)) s=rod?1.:.7; else if(sun.z>.02&&mcSunny>.004){ vec3 l=normalize(vec3(sun.xy,max(sun.z,.28))); McRod z=hit; z.t=A.z*.8; int left=twig?2:1; for(int k=twig?0:layers-1;k<layers&&left>0;k++){ float up=step_*(float(k)+.4); if(up<at.z-A.z) continue; left--; mcRods(block,A,B,up,key+uint(k),at,l,A.z*.8,far,z); if(z.t>A.z*.8) break; } if(z.t>A.z*.8&&z.id!=hit.id) s=.2; }
  float open=mix(twig?.75:.30,1.,smoothstep(-.1,.85,hit.z/B.x)); if(!rod){ float share=smoothstep(0.,.9,A.w)*seen; if(!twig) alb*=mix(1.,.62,share); sky*=mix(1.,open,twig?seen:share); lit*=mix(1.,s,seen); return; }
  vec4 e=mcBytes(hit.id.x^hit.id.y*0x85EBCA77u); px*=max(1.-hit.t/away,.04); float u=hit.at.x/hit.l,old=clamp(B.z+(e.x-.5)*1.1,0.,1.); vec3 c,N=hit.n; ivec2 own=ivec2(e.yz*255.); vec2 q=hit.at+vec2(3.,1.);
  if(twig){ // Bark: furrows along it, lenticels across, scales that have come off, lichen, and pale wood where it broke.
    float f=mcNoise(own,vec2(q.x*.25,q.y),.0009765625,key+3u)*.6+.4*mcNoise(own,vec2(q.x*.5,q.y),.000244140625,key+6u),b=mcNoise(own,q,.0078125,key+4u),fine=smoothstep(.0008,.0002,px); c=mix(vec3(.170,.108,.066),vec3(.235,.195,.155),old)*(.75+.6*e.w); c*=mix(1.,.70+.6*f,fine); c=mix(c,vec3(.27,.185,.11),smoothstep(.66,.74,b)*.8);
    c=mix(c,vec3(.27,.31,.22)*(.8+.4*f),smoothstep(.62,.70,mcNoise(own,q,.015625,key+5u))*step(.55,e.y)*.85); float cut=smoothstep(.0035,.0015,hit.l-abs(hit.at.x)+.0015*(f-.5)); c=mix(c,vec3(.42,.31,.19)*(.8+.4*f),cut); N=normalize(N+vec3(-sin(e.w*6.2831853),cos(e.w*6.2831853),0.)*(f-.5)*.7*fine); }
  else { c=mix(mix(vec3(.46,.235,.088),vec3(.34,.150,.055),e.y),vec3(.27,.170,.105),old*.8)*(.72+.56*e.z); c=mix(c,vec3(.11,.065,.04),smoothstep(-.90,-.97,u)); float lines=smoothstep(.00016,.00005,px); c*=1.-.30*lines*smoothstep(.2,.45,abs(fract(hit.at.y/.00022+e.w)-.5)); c*=mix(1.,.8+.4*mcNoise(own,q,.00390625,key+3u),smoothstep(.0012,.0004,px)); vec3 tone=mix(alb,mcGreen,mcSwept(A,px)); c=mix(c,tone*dot(c,vec3(1.))/max(dot(tone,vec3(1.)),.02),.6*smoothstep(.05,.45,px/A.z)); }      // farther off they take the tone of the picture of needles
  alb=mix(alb,c,seen); n=normalize(mix(n,N,seen)); rough=mix(rough,twig?.88:.52,seen); sky=mix(sky,open*(.55+.45*max(N.z,0.)),seen); lit=mix(lit,s,seen); }
)glsl";
} // namespace genesis::world
