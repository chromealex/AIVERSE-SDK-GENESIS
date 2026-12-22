#pragma once
// Stuffs of a street in the last centimetres: asphalt, concrete, slabs, granite, road paint, cast iron, brick, plaster. No textures: every stone, bead
// and pore is worked out for the pixel that sees it, so a road stays sharp down to a tenth of a millimetre. Where a pixel is wider than 4 mm the
// function returns at once and the sheets of the caller stand alone. Sizes are those of the trade: dense asphalt of 11 mm stone, concrete of 8 mm
// gravel, beads of 0.2 to 0.8 mm in road paint; where a single stone lies is made up.
//
//   paveMacro(stuff, p, block, px, v, sun, wet, alb, n, rough, sky, lit)
//     p      metres in the plane of the stuff inside a block of 8 m, block its number: floats keep a hundredth of a millimetre that way
//     px     metres a pixel covers there
//     v, sun directions to the eye and to the star in the frame of the stuff, z out of it
//     wet    0 dry .. 1 after rain
//     alb, n, rough  as the caller has them, n in the same frame; changed in place
//     sky, lit       share of the sky and of the star that is left, 0..1
#include "Grains.h"

namespace genesis::world {
struct Pave { enum Stuff { None, Asphalt, Concrete, Slab, Granite, Paint, Iron, Brick, Plaster }; };

inline constexpr const char* kPaveGlsl=R"glsl(
float pvHash(ivec2 c,uint k){ return float(mcDice(c,k).x>>8)/16777215.; }
// Value noise whose cells fit a block, and its slope.
vec3 pvWave(ivec2 b,vec2 p,float size,uint k){ int m=int(8./size+.5); vec2 q=p*float(m)/8.,c=floor(q),f=q-c,u=f*f*(3.-2.*f),d=6.*f*(1.-f)*float(m)/8.; ivec2 a=b*m+ivec2(c); float A=pvHash(a,k),B=pvHash(a+ivec2(1,0),k),C=pvHash(a+ivec2(0,1),k),D=pvHash(a+ivec2(1,1),k);
  return vec3(mix(mix(A,B,u.x),mix(C,D,u.x),u.y),mix(B-A,D-C,u.y)*d.x,mix(C-A,D-B,u.x)*d.y); }
// The nearest of points strewn one a cell: its number, how far the border to the next one is (metres), and the way to the point.
vec4 pvCell(ivec2 b,vec2 p,float size,uint k,out uvec2 id){ int m=int(8./size+.5); float s=8./float(m); vec2 q=p/s,c=floor(q),f=q-c; ivec2 a=b*m+ivec2(c); float d1=9.,d2=9.; vec2 w1=vec2(0),w2=w1; id=uvec2(0);
  for(int y=-1;y<=1;y++) for(int x=-1;x<=1;x++){ uvec2 h=mcDice(a+ivec2(x,y),k); vec2 o=vec2(x,y)+.12+.76*mcBytes(h.y).xy-f; float d=dot(o,o); if(d<d1){ d2=d1; w2=w1; d1=d; w1=o; id=h; } else if(d<d2){ d2=d; w2=o; } }
  return vec4(w1*s,dot(.5*(w1+w2),normalize(w2-w1+1e-5))*s,sqrt(d1)); }
// Rock of the stones: granite and gneiss, basalt, reddish porphyry, pale quartzite and limestone.
vec3 pvRock(vec4 e){ vec3 c=e.x<.42?mix(vec3(.20,.195,.185),vec3(.34,.33,.31),e.y):e.x<.66?mix(vec3(.055,.058,.062),vec3(.11,.11,.108),e.y):e.x<.80?mix(vec3(.20,.125,.095),vec3(.33,.20,.15),e.y):mix(vec3(.38,.36,.32),vec3(.58,.56,.51),e.y); return c; }
// Crystals of granite, millimetres across. Returns colour and how smooth each is; slope: of its broken face.
vec4 pvGranite(ivec2 b,vec2 p,float px,uint k,out vec2 slope){ uvec2 id,fine; vec2 warp=pvWave(b,p,.0024,k+1u).yz*3.5e-7+pvWave(b,p,.0008,k+4u).yz*4e-8; vec4 c=pvCell(b,p+warp,.0052,k,id),s=pvCell(b,p+warp*1.4,.0019,k+2u,fine); vec4 e=mcBytes(id.x),g=mcBytes(fine.x); float in_=smoothstep(.0011,.0021,.0052/px),sm=smoothstep(.9,2.4,.0021/px);
  vec3 a=e.x<.38?vec3(.23,.226,.22)*(.75+.5*e.y):e.x<.95?mix(vec3(.46,.44,.41),vec3(.45,.34,.28),step(.70,e.y))*(.85+.3*e.z):vec3(.05,.049,.05); float smooth_=e.x<.38?.55:e.x<.95?.35:.75; a*=mix(1.,.80+.4*g.y,sm);
  if(g.x<.15){ a=mix(a,vec3(.03,.029,.031),sm); smooth_=mix(smooth_,.8,sm); }                       // flakes of mica between the larger ones
  a*=.90+.20*pvWave(b,p,.0004,k+3u).x*smoothstep(.0002,.0001,px); a*=1.-.16*smoothstep(.00012+px*.5,0.,c.z);
  slope=(e.zw-.5)*.34+(g.zw-.5)*.16*sm; return vec4(mix(vec3(.40,.37,.34),a,smoothstep(.9,2.2,.0052/px)),smooth_); }

void paveMacro(int stuff,vec2 p,ivec2 b,float px,vec3 v,vec3 sun,float wet,inout vec3 alb,inout vec3 n,inout float rough,inout float sky,inout float lit){
  if(stuff<1||stuff>8||px>.004) return; float near=1.-smoothstep(.0014,.004,px); uint key=1301u+uint(stuff)*97u; vec3 w=normalize(vec3(v.xy,max(v.z,.16))), l=normalize(vec3(sun.xy,max(sun.z,.2))); float low=dot(alb,vec3(.3,.59,.11));
  float fine=smoothstep(1.2,3.,.0006/px), dust=smoothstep(.0006,.00012,px); vec3 a=alb,h=vec3(0,0,1); float r=.9,o=1.,s=1.,water=0.;
  if(stuff==1||stuff==5){
    // Asphalt: crushed stone up to 11 mm in bitumen, worn level by wheels. The bitumen has sunk between the stones and holds sand.
    vec3 wave=pvWave(b,p,.05,key),mid=pvWave(b,p,.0125,key+1u); float worn=smoothstep(.30,.62,pvWave(b,p,.8,key+2u).x*.6+wave.x*.4), level=-.0016+.0010*(mid.x-.5)+.0006*(wave.x-.5);
    McHit hit=McHit(level/w.z,vec3(0,0,1),uvec2(0),0.,0.); float bare=hit.t, far=.03;
    mcPile(b,.0092,.92,vec2(.44,.66),vec2(-.40,-.24),1.,.18,key+3u,vec3(p,0),w,-far,far,hit); mcPile(b,.0046,.95,vec2(.42,.64),vec2(-.66,-.36),1.,.15,key+4u,vec3(p,0),w,-far,far,hit);
    bool stone=hit.t>bare, bead=false; vec3 at=vec3(p,0)+w*hit.t; McHit sand=hit;
    if(fine>0.&&!stone){ mcPile(b,.0011,.55,vec2(.22,.50),vec2(-.6,.1)+at.z/.0011,.7,.1,key+5u,vec3(p,0),w,-far,far,sand); }
    // Stones rolled by wheels are cut level: what stood out of the road is gone, a polished face is left.
    float top=.0004+.0008*(wave.x-.5); if(stone&&at.z>top){ at=vec3(p,0)+w*(top/w.z); hit.n=normalize(mix(hit.n,vec3(0,0,1),.85)); hit.t=top/w.z; }
    vec4 e=mcBytes(hit.id.y*0x9E3779B1u^hit.id.x); vec3 grit=pvWave(b,at.xy,.0005,key+6u),big=pvWave(b,at.xy,.002,key+7u); vec3 tar=vec3(.030,.029,.028)*(.8+.5*mid.x);
    if(stone){ vec3 rock=mix(pvRock(e),vec3(.165,.160,.150)*(.62+.76*e.w),.62); uvec2 id;      // most of it comes from one quarry
      vec4 c=pvCell(b,at.xy,.0009,key+8u,id); rock*=mix(1.,.74+.5*mcBytes(id.x).x,smoothstep(.0008,.0003,px)*.8); float skin=smoothstep(.10,.55,(1.-worn)*.55+(big.x-.5)*.9+(e.z-.5)*.7+smoothstep(.2,-.9,at.z*1000.)*.55); a=mix(rock,tar*1.25,skin); h=normalize(hit.n+vec3((grit.yz*.00010+big.yz*.00022)*(1.-.5*worn),0.)); r=mix(.72,.60,skin); }
    else if(sand.t>hit.t){ vec4 g=mcBytes(sand.id.y); a=mix(tar,mix(vec3(.17,.155,.13),vec3(.42,.39,.34),g.x*g.x),fine*(.25+.75*step(.35,g.y))); h=normalize(mix(vec3(0,0,1),sand.n,fine)); hit=sand; at=vec3(p,0)+w*sand.t; r=.85; }
    else { a=mix(tar,vec3(.13,.115,.095),.28*smoothstep(.35,.8,wave.x)); h=normalize(vec3(-(mid.yz*.0009+grit.yz*.00006)*vec2(1.),1.)); r=.66; }
    float grey=.080; if(stuff==5){       // Paint: a skin a third of a millimetre thick; it is gone from the tops of the stones first
      float gone=smoothstep(.40,.58,pvWave(b,p,.11,key+9u).x*.42+big.x*.22+pvWave(b,p,.02,key+10u).x*.22+clamp(at.z*260.,-.2,.35)); vec3 white=vec3(low>.25?low:.62)*mix(vec3(1.),alb/max(low,.02),.8)*(.86+.22*mid.x)*(1.-.35*smoothstep(-.4,-1.5,at.z*1000.)); vec3 flat_=normalize(mix(h,normalize(vec3(-mid.yz*.0008-grit.yz*.00003,1.)),.72));
      a=mix(white,a,gone); h=normalize(mix(flat_,h,gone)); r=mix(.62,r,gone); grey=mix(.62,.080,.35);
      if(fine>0.&&gone<.6){ McHit g=McHit(at.z/w.z,vec3(0,0,1),uvec2(0),0.,0.); float was=g.t; mcPile(b,.0010,.34,vec2(.16,.36),vec2(-.05,.10)+at.z/.0010,0.,0.,key+11u,vec3(p,0),w,-far,far,g); if(g.t>was){ bead=true; at=vec3(p,0)+w*g.t; h=normalize(mix(h,g.n,fine)); a=mix(a,white*mix(.78,1.12,max(dot(g.n,-reflect(w,g.n)),0.)),fine); r=mix(r,.10,fine); hit=g; } } }
    // Neighbours hide the star and the sky.
    McHit q=McHit(.0004,vec3(0),uvec2(0),0.,0.); vec3 from=at+h*.0002; if(sun.z>.02){ mcPile(b,.0092,.92,vec2(.44,.66),vec2(-.40,-.24),1.,.18,key+3u,from,l,.0004,far,q); bool cut=(from+l*q.t).z>top; if(q.t>.0004&&q.id!=hit.id&&!cut) s=.12; else { q.t=.0004; mcPile(b,.0046,.95,vec2(.42,.64),vec2(-.66,-.36),1.,.15,key+4u,from,l,.0004,far,q); if(q.t>.0004&&q.id!=hit.id&&(from+l*q.t).z<top) s=.2; } }
    o=mix(.42,1.,smoothstep(-.0026,.0002,at.z)); if(bead) s=max(s,.7);
    a*=mix(1.,clamp(low/grey,.55,1.7),stuff==5?.0:.6);
    // Hair cracks where the bitumen has grown old.
    float line=abs(pvWave(b,p+(mid.yz)*.0004,.4,key+12u).x-.5+(wave.x-.5)*.10+(mid.x-.5)*.03), old=smoothstep(.55,.70,pvWave(b,p,2.,key+13u).x), crack=old*smoothstep(.0036,.0012,line); a*=1.-.8*crack; o*=1.-.6*crack; s*=1.-.8*crack;
    water=smoothstep(-.0003,-.0009,at.z)*(1.-crack);
  } else if(stuff==2||stuff==3){
    // Concrete: cement and fine sand, pores left by air, and gravel where the skin has worn off. Slabs are pressed and hold finer, brighter grit.
    float worn=stuff==3?.42:.10; vec3 wide=pvWave(b,p,.1,key),mid=pvWave(b,p,.017,key+1u),skin=pvWave(b,p,.0014,key+2u),grit=pvWave(b,p,.00035,key+3u); float open=smoothstep(.62-worn*.35,.78-worn*.30,wide.x*.45+mid.x*.40+skin.x*.15);
    a*=.90+.20*mid.x; a*=mix(1.,.88+.24*grit.x,dust); h=normalize(vec3(-(skin.yz*.00016+grit.yz*.00006*dust+mid.yz*.0004),1.)); r=.88;
    float size=stuff==3?.0044:.0078; uvec2 id; vec4 c=pvCell(b,p,size,key+4u,id); vec4 e=mcBytes(id.x),g=mcBytes(id.y); float rim=size*(.10+.16*e.w), in_=smoothstep(rim+px,rim-px*.5+.0002,length(c.xy)*mix(1.,.55,e.z)-size*.16)*open*step(e.z,.8)*smoothstep(0.,.0004+px,c.z);
    vec3 rock=pvRock(vec4(g.x,g.y,0,0)); a=mix(a,mix(rock,vec3(low),.35),in_*.8); h=normalize(mix(h,normalize(vec3((g.zw-.5)*.35,1.)),in_*.6)); r=mix(r,.6,in_); a*=1.-.25*open*(1.-in_);
    if(fine>0.){ McHit q=McHit(0.,vec3(0,0,1),uvec2(0),0.,0.); mcPile(b,.0008,mix(.45,.9,open),vec2(.2,.45),vec2(-.35,-.05),.5,.1,key+5u,vec3(p,0),w,-.01,.01,q); if(q.t>0.&&in_<.5){ vec4 k=mcBytes(q.id.y); a=mix(a,a*mix(vec3(.55),vec3(1.7,1.6,1.45),k.x),fine); h=normalize(mix(h,q.n,fine*.8)); r=mix(r,k.y>.8?.3:.8,fine); } }
    // Pores.
    for(int i=0;i<2;i++){ float ps=i==0?.011:.0037; uvec2 pi_; vec4 q=pvCell(b,p,ps,key+6u+uint(i),pi_); vec4 k=mcBytes(pi_.x); if(k.x<.42){ float R=ps*(.03+.10*k.y*k.y*k.y), d=length(q.xy), hole=smoothstep(R+px*.6,R-px*.6-R*.15,d); vec2 in2=q.xy/max(R,1e-6); h=normalize(mix(h,normalize(vec3(in2*.9,.7)),hole*(1.-in_))); float dark=dot(normalize(l.xy+1e-5),in2)*(l.z<.8?1.:.5); s*=1.-hole*smoothstep(-.5,.4,-dark)*.85; o*=1.-.55*hole; a*=1.-.15*hole; water=max(water,hole*.6); } }
  } else if(stuff==4){
    vec2 t; vec4 g=pvGranite(b,p,px,key,t); vec3 wide=pvWave(b,p,.03,key+7u),sk=pvWave(b,p,.0012,key+8u); a=g.rgb*clamp(low/.36,.45,1.7)*mix(vec3(1.),alb/max(low,.02),.5); a*=.92+.16*wide.x; h=normalize(vec3(-t-(sk.yz*.00020+wide.yz*.0012),1.)); r=1.-.55*g.a; s*=1.-.35*smoothstep(.62,.85,sk.x)*dust; o=.92+.08*sk.x;
    a=mix(a,vec3(.09,.08,.065),.35*smoothstep(.40,.22,sk.x*.5+wide.x*.5));                          // dirt keeps to the hollows
  } else if(stuff==6){
    vec3 wide=pvWave(b,p,.04,key),mid=pvWave(b,p,.0050,key+1u); vec2 p1=p+mid.yz*6e-6; vec3 sk=pvWave(b,p1,.0016,key+2u); vec2 p2=p1+sk.yz*4e-7; vec3 s2=pvWave(b,p2,.0008,key+4u),gr=pvWave(b,p2+s2.yz*1e-7,.0003,key+3u); float high=mid.x*.40+sk.x*.30+s2.x*.20+gr.x*.10+(wide.x-.5)*.5, rub=smoothstep(.44,.70,high), rust=smoothstep(.47,.26,high)*smoothstep(.45,.75,1.-wide.x);
    a=mix(vec3(.060,.057,.055),vec3(.17,.165,.16),rub); a=mix(a,mix(vec3(.10,.050,.026),vec3(.19,.095,.045),gr.x),rust*.8); a*=.8+.4*sk.x; h=normalize(vec3(-(mid.yz*.0008+sk.yz*.00028+s2.yz*.00012+gr.yz*.00004*dust)*(1.-.6*rub),1.)); r=mix(mix(.62,.30,rub),.92,rust); o=.7+.3*high; water=rust*.6; a*=clamp(low/.09,.6,1.6);
  } else if(stuff==7){
    // Brick: burnt clay with sand of the mould on its face, drag lines, pores and dark drops of iron.
    vec3 wide=pvWave(b,p,.03,key),mid=pvWave(b,p*vec2(.25,1.),.004,key+1u),sk=pvWave(b,p,.0014,key+2u),gr=pvWave(b,p,.00035,key+3u); a*=.82+.36*(wide.x*.5+mid.x*.5); a*=mix(1.,.82+.36*gr.x,dust); h=normalize(vec3(-(wide.yz*.0012+mid.yz*vec2(.25,1.)*.0003+sk.yz*.00026+gr.yz*.00005*dust),1.)); r=.9;
    if(fine>0.){ McHit q=McHit(0.,vec3(0,0,1),uvec2(0),0.,0.); mcPile(b,.0009,.85,vec2(.20,.50),vec2(-.36,-.05),.6,.1,key+4u,vec3(p,0),w,-.01,.01,q); if(q.t>0.){ vec4 k=mcBytes(q.id.y); a=mix(a,k.x<.6?a*1.18:k.x<.86?mix(a,vec3(.55,.48,.40),.55):a*.35,fine); h=normalize(mix(h,q.n,fine*.8)); } }
    for(int i=0;i<2;i++){ float ps=i==0?.016:.0045; uvec2 id; vec4 q=pvCell(b,p,ps,key+6u+uint(i),id); vec4 k=mcBytes(id.x); if(k.x<.5){ vec2 u=q.xy*mat2(k.z,k.w,-k.w,k.z); float R=ps*(.05+.13*k.y*k.y), d=length(u)*(1.3+.6*sk.x), hole=smoothstep(R+px*.6,R*.7-px*.4,d); bool iron=k.x<.14; if(iron) a=mix(a,vec3(.035,.028,.026),hole*.9); else { h=normalize(mix(h,normalize(vec3(q.xy/R,.75)),hole)); s*=1.-hole*.6*smoothstep(-.2,.5,-dot(normalize(l.xy+1e-5),q.xy/R)); o*=1.-.5*hole; a*=1.-.25*hole; } } }
  } else {
    // Plaster: sand rubbed with a float and painted over; the paint rounds the grains, hair cracks run through it, dust sits on its ledges.
    vec3 wide=pvWave(b,p,.05,key),mid=pvWave(b,p,.0060,key+1u),sk=pvWave(b,p,.0016,key+2u),gr=pvWave(b,p,.0004,key+3u); McHit q=McHit((-.0004+.0005*(sk.x-.5))/w.z,vec3(0,0,1),uvec2(0),0.,0.); float was=q.t;
    h=normalize(vec3(-(mid.yz*.0010+sk.yz*.00040+gr.yz*.00005*dust),1.)); if(px<.0011){ mcPile(b,.0019,1.,vec2(.44,.68),vec2(-.42,-.22),.35,.2,key+4u,vec3(p,0),w,-.02,.02,q); if(q.t>was) h=normalize(mix(h,normalize(q.n+vec3(-gr.yz*.00012,0.)),.55*smoothstep(.0011,.0006,px))); McHit z=McHit(.0002,vec3(0),uvec2(0),0.,0.); vec3 at=vec3(p,0)+w*q.t; mcPile(b,.0019,1.,vec2(.44,.68),vec2(-.42,-.22),.35,.2,key+4u,at+h*.0001,l,.0002,.02,z); if(z.t>.0002&&z.id!=q.id) s=mix(1.,.55,smoothstep(.0011,.0006,px)); o=mix(1.,mix(.6,1.,smoothstep(-.0009,.0004,at.z)),smoothstep(.0011,.0006,px)); }
    a*=.93+.14*wide.x; a*=mix(1.,.94+.12*gr.x,dust); a=mix(a,a*vec3(.62,.58,.52),.45*smoothstep(.38,.18,sk.x*.6+mid.x*.4)); float line=abs(pvWave(b,p+mid.yz*.0002,.35,key+5u).x-.5+(wide.x-.5)*.14), crack=smoothstep(.0022,.0006,line)*smoothstep(.5,.62,pvWave(b,p,1.,key+6u).x); a*=1.-.65*crack; s*=1.-.6*crack; r=.9;
  }
  // Water darkens what soaks it up and lies in the hollows as a mirror.
  if(wet>0.){ float film=smoothstep(1.05-wet,1.35-wet,water+.35); a*=mix(1.,.55,wet*(stuff==6?.2:1.)); r=mix(r,mix(.35,.05,film),wet); h=normalize(mix(h,vec3(0,0,1),film*wet)); o=mix(o,1.,film*wet); }
  alb=mix(alb,a,near); n=normalize(n+vec3(h.xy/max(h.z,.12),0.)*near); rough=mix(rough,r,near); sky*=mix(1.,o,near); lit*=mix(1.,s,near); }
)glsl";
} // namespace genesis::world
