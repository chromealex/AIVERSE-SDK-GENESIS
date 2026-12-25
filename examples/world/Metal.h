#pragma once
// Old painted metal by formulas, for the Death Star outside (Station.h) and inside (DeckLayer.h): no textures, nothing to load. All of it fades before it gets
// finer than a pixel. mLuck: one number from 0 to 1 for a square; seeds of neighbours in the text must differ by more than 12.
namespace genesis::world {
inline constexpr const char* kMetalGlsl=R"(
float mLuck(int x,int y,int z){ uint h=(uint(x)*0x8da6b343u)^(uint(y)*0xd8163841u)^(uint(z)*0xcb1ab31fu); h^=h>>13; h*=0x5bd1e995u; h^=h>>15; h*=0x2c1b3c6du; h^=h>>12; return float(h>>8)*5.9604645e-8; }
float mEvery(float x,float s){ return x-s*floor(x/s+.5); }
// Uneven tone of old paint: patches, dust, and what ran down the wall.
float haze2(vec2 q,int s){ vec2 c=floor(q), f=q-c; f=f*f*(3.-2.*f); int x=int(c.x), y=int(c.y); return mix(mix(mLuck(x,y,s),mLuck(x+1,y,s),f.x),mix(mLuck(x,y+1,s),mLuck(x+1,y+1,s),f.x),f.y); }
float worn(vec2 q,float px,int s){ float a=(haze2(q*.45,s)-.5)*.9+(haze2(q*1.7,s+1)-.5)*.55*(1.-smoothstep(.1,.5,px)); if(px<.06) a+=(haze2(q*8.,s+2)-.5)*.35*(1.-smoothstep(.02,.06,px)); if(px<.012) a+=(haze2(q*47.,s+3)-.5)*.3*(1.-smoothstep(.004,.012,px)); return a; }
float runs(vec2 q,int s){ float a=haze2(vec2(q.x*3.1,q.y*.16),s); a*=haze2(vec2(q.x*11.,q.y*.4),s+1); return smoothstep(.30,.75,a); }
// What years do to a painted wall: patches of tone, oil that ran down, boots at its foot, paint rubbed off to bright steel, sheets that are never quite flat.
// q: metres on the wall, q.y up; up: metres over the floor; much: 0..1.
void aged(inout vec3 color,inout float sheen,inout vec2 bend,vec2 q,float up,float px,int s,float much){
  float big=haze2(q*vec2(.55,.16),s)-.5, w=haze2(q*1.6,s+13)-.5, ran=haze2(vec2(q.x*4.3,q.y*.21),s+26), foot=exp(-max(up,0.)*2.8), near=1.-smoothstep(.004,.016,px);
  ran=smoothstep(.55,.95,ran); if(px<.03) ran*=mix(1.,haze2(vec2(q.x*17.,q.y*.5),s+39)*1.5,1.-smoothstep(.01,.03,px));
  float rub=.5; if(near>0.) rub=mix(.5,haze2(vec2(q.x*5.,q.y*29.),s+52),near); float bare=smoothstep(.62,.80,rub)*(foot+.35*smoothstep(.10,.32,w));
  color*=max((1.+much*(.38*w+.62*big+.22*(rub-.5)))*(1.-much*.40*ran)*(1.-much*foot*(.25+.40*rub)),.05); color=mix(color,color*1.5+vec3(.022),bare*much*.7);
  sheen*=clamp(1.+much*(1.1*w+.9*bare+.6*big-.5*ran),.2,2.5); bend+=vec2(w,big)*.05*much; }
// A floor that is polished and walked on: dull lanes, scratches, lamps that come back a little bent.
void trodden(inout vec3 color,inout float gloss,inout vec2 bend,vec2 q,float px,int s){
  float a=haze2(q*.8,s)*.6+haze2(q*3.1,s+13)*.4, near=1.-smoothstep(.004,.014,px), cut=0.; if(near>0.) cut=smoothstep(.74,.90,haze2(vec2(q.x*1.6+q.y*.3,q.y*37.),s+39))*near;
  gloss*=(.66+.60*a)*(1.-.30*cut); color*=1.+.7*(a-.5); color+=vec3(.008)*cut; bend+=(vec2(haze2(q*vec2(1.3,2.9),s+52),haze2(q*vec2(2.9,1.3),s+65))-.5)*.008*(1.-smoothstep(.03,.15,px)); }
// What is fixed to a square of a wall: slats, a sunken plate, pipes, a hatch, boxes. gives: slope along q, how dark it lies, its tone.
vec4 fixture(vec2 q,vec2 size,float px,int seed){
  float fade=1.-smoothstep(.02,.075,px/min(size.x,size.y)); if(fade<=0.) return vec4(0.); vec2 k=q/size, c=floor(k), z=(k-c-.5)*size, half_=size*.5; float h=mLuck(int(c.x),int(c.y),seed), h2=mLuck(int(c.x),int(c.y),seed+5), m=min(size.x,size.y); vec2 e=half_-abs(z); float in_=min(e.x,e.y); vec4 o_=vec4(0.);
  if(h<.24){ vec2 b=abs(z)-(half_-m*.07); float d=length(b); o_.z=(1.-smoothstep(m*.012,m*.02+px,d))*.8; }
  else if(h<.40){ if(in_>m*.09){ float n=m/9., f=fract(z.y/n); o_.y=(f<.6?-.75:1.1); o_.z=.25+.6*smoothstep(.55,.95,f); } else if(in_>m*.06) o_.xy=(e.x<e.y?vec2(sign(z.x),0.):vec2(0.,sign(z.y)))*.9; }
  else if(h<.56){ float g=in_-m*.11; vec2 way=e.x<e.y?vec2(sign(z.x),0.):vec2(0.,sign(z.y)); if(abs(g)<m*.022) o_.xy=way; o_.z=g>0.?.30*exp(-g/(m*.06))+.08:0.; o_.w=g>0.?-.12:0.; vec2 b=abs(z-vec2(0.,half_.y*.25))-half_*vec2(.45,.25); float w=max(b.x,b.y); if(abs(w)<m*.018) o_.xy-=way*.9; if(w<0.) o_.w+=.16; }
  else if(h<.68){ bool tall=h2>.4; float a=tall?z.x:z.y, w=(tall?size.x:size.y)/(h2>.7?3.:5.), f=fract(a/w+.5)*2.-1.; float b=-f/sqrt(max(1.05-f*f,.08))*.55; if(tall) o_.x=-b; else o_.y=-b; o_.z=smoothstep(.72,1.,abs(f))*.85; float l=tall?z.y:z.x, g=abs(abs(l)-m*.33); if(g<m*.03){ o_=vec4(0.,0.,.1,.12); } }
  else if(h<.78){ int kind=int(h2*4.); vec2 b=abs(z)-half_*vec2(.72,.66); float w=max(b.x,b.y); vec2 way=b.x>b.y?vec2(sign(z.x),0.):vec2(0.,sign(z.y));      // a hatch of two leaves, a grate of holes, a vent of slanting slats, a cover on four hinges
    if(abs(w)<m*.022) o_.xy=way*(kind==1?-.8:.8); o_.z=(1.-smoothstep(m*.006,m*.02+px,abs(w-m*.035)))*.55; if(w<-m*.03){
      if(kind==0){ float a=abs(z.x); o_.z=max(o_.z,(1.-smoothstep(m*.006,m*.014+px,a))*.85); vec2 g=abs(vec2(a-half_.x*.22,z.y))-vec2(m*.022,m*.13); float q_=max(g.x,g.y); if(abs(q_)<m*.012) o_.xy=vec2(sign(a-half_.x*.22)*sign(z.x),0.)*.9; o_.w=.08; }
      else if(kind==1){ float n=m/8.; vec2 g=abs(fract(z/n+.5)-.5); o_.z=max(o_.z,.75*(1.-smoothstep(.27,.33,max(g.x,g.y)))); o_.w=-.05; }
      else if(kind==2){ float f=fract((z.x+z.y*.55)/(m/6.)); o_.x+=f<.55?-.7:.9; o_.z=max(o_.z,.2+.6*smoothstep(.5,.9,f)); }
      else { vec2 g=abs(abs(z)-half_*vec2(.52,.60))-m*vec2(.05,.03); o_.w=max(g.x,g.y)<0.?.22:-.04; o_.z=max(o_.z,.45*exp(-max(max(g.x,g.y),0.)/(m*.02))*step(0.,max(g.x,g.y))); } } }
  else { vec2 n=vec2(4.,3.), k2=(z/size+.5)*n, c2=floor(k2), z2=(k2-c2-.5)*size/n, e2=size/n*(.20+.28*mLuck(int(c2.x)+int(c.x)*7,int(c2.y)+int(c.y)*5,seed+9))-abs(z2); float w=min(e2.x,e2.y), hi=mLuck(int(c2.x)+int(c.x)*7,int(c2.y)+int(c.y)*5,seed+11); if(abs(w)<m*.014+px*.4) o_.xy=(e2.x<e2.y?vec2(sign(z2.x),0.):vec2(0.,sign(z2.y)))*-.9; o_.w=w>0.?(hi-.4)*.35:0.; o_.z=w<0.?.38*exp(w/(m*.05)):0.; }
  o_.xy*=1.-smoothstep(m*.003,m*.018,px); return o_*fade; }
)";
} // namespace genesis::world
