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
// Value noise whose cells fit a block, and its slope. The four corners are asked at once, the numbers are those of mcDice().
vec3 pvWave(ivec2 b,vec2 p,float size,uint k){ int m=int(8./size+.5); vec2 q=p*float(m)/8.,c=floor(q),f=q-c,u=f*f*(3.-2.*f),d=6.*f*(1.-f)*float(m)/8.; ivec2 a=b*m+ivec2(c);
  uvec4 h=(uvec4(a.x,a.x+1,a.x,a.x+1)*0x9E3779B1u)^(uvec4(a.y,a.y,a.y+1,a.y+1)*0x85EBCA77u+k); h^=h>>15; h*=0x2C1B3C6Du; h^=h>>12; h*=0x297A2D39u; h^=h>>15; vec4 e=vec4(h>>8)/16777215.;
  return vec3(mix(mix(e.x,e.y,u.x),mix(e.z,e.w,u.x),u.y),mix(e.y-e.x,e.w-e.z,u.y)*d.x,mix(e.z-e.x,e.w-e.y,u.x)*d.y); }
// The nearest of points strewn one a cell: its number, how far the border to the next one is (metres), and the way to the point.
vec4 pvCell(ivec2 b,vec2 p,float size,uint k,out uvec2 id){ int m=int(8./size+.5); float s=8./float(m); vec2 q=p/s,c=floor(q),f=q-c; ivec2 a=b*m+ivec2(c); float d1=9.,d2=9.; vec2 w1=vec2(0),w2=w1; id=uvec2(0);
  int nine=p.x<1e6?9:0;      // always 9, but no compiler knows: one copy of the neighbours in the program, not nine
  for(int i=0;i<nine;i++){ ivec2 at=ivec2(i%3-1,i/3-1); uvec2 h=mcDice(a+at,k); vec2 o=vec2(at)+.12+.76*mcBytes(h.y).xy-f; float d=dot(o,o); if(d<d1){ d2=d1; w2=w1; d1=d; w1=o; id=h; } else if(d<d2){ d2=d; w2=o; } }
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
  bool road=stuff==1||stuff==5,wall=stuff==8,cast_=stuff==2||stuff==3; vec3 wide=vec3(0),mid=wide,sk=wide,gr=wide;
  if(road||cast_||stuff>6){ vec4 size=road?vec4(.05,.0125,1.,1.):cast_?vec4(.1,.017,.0014,.00035):wall?vec4(.05,.0060,.0016,.0004):vec4(.03,.004,.0014,.00035);
    wide=pvWave(b,p,size.x,key); mid=pvWave(b,stuff==7?p*vec2(.25,1.):p,size.y,key+1u); if(!road){ sk=pvWave(b,p,size.z,key+2u); gr=pvWave(b,p,size.w,key+3u); } }
  float open=0.; if(cast_){ float bare_=stuff==3?.42:.10; open=smoothstep(.62-bare_*.35,.78-bare_*.30,wide.x*.45+mid.x*.40+sk.x*.15); }
  if(wall) h=normalize(vec3(-(mid.yz*.0010+sk.yz*.00040+gr.yz*.00005*dust),1.));
  // Every pile of grains is walked by one place in the program, round after round, and what a pile needs to know of the one before is worked out in between. Written out one after another
  // they were ten copies of a long function: Direct3D's compiler took over a minute for them. The number of rounds is not known to it, so it leaves them a loop.
  //   0, 1  what the eye meets: the large and the middle stones of a road, or the one kind of the other stuffs     2  sand between the stones     3  beads on paint     4, 5  0 and 1 again on the way to the star
  McHit hit=McHit((road?-.0016+.0010*(mid.x-.5)+.0006*(wide.x-.5):wall?-.0004+.0005*(sk.x-.5):0.)/w.z,vec3(0,0,1),uvec2(0),0.,0.), met=hit;
  float was=hit.t, far=road?.03:wall?.02:.01, from=-far, top=.0004+.0008*(wide.x-.5), grey=.080; vec3 at=vec3(p,0), eye=at, ray=w; bool stone=false, bead=false, beads=false; vec3 white=vec3(0);
  int rounds=road?(sun.z>.02?6:4):wall?(px<.0011?5:0):(cast_||stuff==7)&&fine>0.?1:0;
  for(int j=0;j<=rounds;j++){
    if(road){
      if(j==2){ hit=met; stone=hit.t>was; at=vec3(p,0)+w*hit.t; if(stone&&at.z>top){ at=vec3(p,0)+w*(top/w.z); hit.n=normalize(mix(hit.n,vec3(0,0,1),.85)); hit.t=top/w.z; } }      // stones rolled by wheels are cut level: what stood out of the road is gone, a polished face is left
      if(j==3){
        // Asphalt: crushed stone up to 11 mm in bitumen, worn level by wheels. The bitumen has sunk between the stones and holds sand.
        float worn=smoothstep(.30,.62,pvWave(b,p,.8,key+2u).x*.6+wide.x*.4); vec4 e=mcBytes(hit.id.y*0x9E3779B1u^hit.id.x); vec3 grit=pvWave(b,at.xy,.0005,key+6u),big=pvWave(b,at.xy,.002,key+7u); vec3 tar=vec3(.030,.029,.028)*(.8+.5*mid.x);
        if(stone){ vec3 rock=mix(pvRock(e),vec3(.165,.160,.150)*(.62+.76*e.w),.62); uvec2 id;      // most of it comes from one quarry
          vec4 c=pvCell(b,at.xy,.0009,key+8u,id); rock*=mix(1.,.74+.5*mcBytes(id.x).x,smoothstep(.0008,.0003,px)*.8); float skin=smoothstep(.10,.55,(1.-worn)*.55+(big.x-.5)*.9+(e.z-.5)*.7+smoothstep(.2,-.9,at.z*1000.)*.55); a=mix(rock,tar*1.25,skin); h=normalize(hit.n+vec3((grit.yz*.00010+big.yz*.00022)*(1.-.5*worn),0.)); r=mix(.72,.60,skin); }
        else if(met.t>hit.t){ vec4 g=mcBytes(met.id.y); a=mix(tar,mix(vec3(.17,.155,.13),vec3(.42,.39,.34),g.x*g.x),fine*(.25+.75*step(.35,g.y))); h=normalize(mix(vec3(0,0,1),met.n,fine)); hit=met; at=vec3(p,0)+w*met.t; r=.85; }
        else { a=mix(tar,vec3(.13,.115,.095),.28*smoothstep(.35,.8,wide.x)); h=normalize(vec3(-(mid.yz*.0009+grit.yz*.00006)*vec2(1.),1.)); r=.66; }
        if(stuff==5){       // Paint: a skin a third of a millimetre thick; it is gone from the tops of the stones first
          float gone=smoothstep(.40,.58,pvWave(b,p,.11,key+9u).x*.42+big.x*.22+pvWave(b,p,.02,key+10u).x*.22+clamp(at.z*260.,-.2,.35)); white=vec3(low>.25?low:.62)*mix(vec3(1.),alb/max(low,.02),.8)*(.86+.22*mid.x)*(1.-.35*smoothstep(-.4,-1.5,at.z*1000.)); vec3 flat_=normalize(mix(h,normalize(vec3(-mid.yz*.0008-grit.yz*.00003,1.)),.72));
          a=mix(white,a,gone); h=normalize(mix(flat_,h,gone)); r=mix(.62,r,gone); grey=mix(.62,.080,.35); beads=fine>0.&&gone<.6; }
        met=McHit(at.z/w.z,vec3(0,0,1),uvec2(0),0.,0.); was=met.t; }
      if(j==4){ if(beads&&met.t>was){ bead=true; at=vec3(p,0)+w*met.t; h=normalize(mix(h,met.n,fine)); a=mix(a,white*mix(.78,1.12,max(dot(met.n,-reflect(w,met.n)),0.)),fine); r=mix(r,.10,fine); hit=met; }
        from=.0004; eye=at+h*.0002; ray=l; met=McHit(from,vec3(0),uvec2(0),0.,0.); }      // neighbours hide the star
      if(j==5){ if(met.t>from&&met.id!=hit.id&&(eye+l*met.t).z<=top){ s=.12; break; } met.t=from; }
      if(j==6&&met.t>from&&met.id!=hit.id&&(eye+l*met.t).z<top) s=.2;
    } else if(wall){ float clear=smoothstep(.0011,.0006,px);
      if(j==4){ hit=met; if(hit.t>was) h=normalize(mix(h,normalize(hit.n+vec3(-gr.yz*.00012,0.)),.55*clear)); at=vec3(p,0)+w*hit.t; from=.0002; eye=at+h*.0001; ray=l; met=McHit(from,vec3(0),uvec2(0),0.,0.); o=mix(1.,mix(.6,1.,smoothstep(-.0009,.0004,at.z)),clear); }
      if(j==5&&met.t>from&&met.id!=hit.id) s=mix(1.,.55,clear); }
    if(j==rounds) break;
    if(road?j==2&&(fine<=0.||stone)||j==3&&!beads:j>0&&j<4) continue;
    int k=j&3; float cell=road?(k==0?.0092:k==1?.0046:k==2?.0011:.0010):wall?.0019:cast_?.0008:.0009;
    vec4 how=road?(k==0?vec4(.44,.66,-.40,-.24):k==1?vec4(.42,.64,-.66,-.36):k==2?vec4(.22,.50,-.6,.1):vec4(.16,.36,-.05,.10)):wall?vec4(.44,.68,-.42,-.22):cast_?vec4(.2,.45,-.35,-.05):vec4(.20,.50,-.36,-.05);
    vec3 kind=road?(k==0?vec3(.92,1.,.18):k==1?vec3(.95,1.,.15):k==2?vec3(.55,.7,.1):vec3(.34,0.,0.)):wall?vec3(1.,.35,.2):cast_?vec3(mix(.45,.9,open),.5,.1):vec3(.85,.6,.1);      // share of cells that hold one, how angular, how flat
    if(road&&k>1) how.zw+=at.z/cell; mcPile(b,cell,kind.x,how.xy,how.zw,kind.y,kind.z,key+(road?k==3?11u:3u+uint(k):cast_?5u:4u),eye,ray,from,far,met);
  }
  if(road){
    o=mix(.42,1.,smoothstep(-.0026,.0002,at.z)); if(bead) s=max(s,.7);
    a*=mix(1.,clamp(low/grey,.55,1.7),stuff==5?.0:.6);
    // Hair cracks where the bitumen has grown old.
    float line=abs(pvWave(b,p+(mid.yz)*.0004,.4,key+12u).x-.5+(wide.x-.5)*.10+(mid.x-.5)*.03), old=smoothstep(.55,.70,pvWave(b,p,2.,key+13u).x), crack=old*smoothstep(.0036,.0012,line); a*=1.-.8*crack; o*=1.-.6*crack; s*=1.-.8*crack;
    water=smoothstep(-.0003,-.0009,at.z)*(1.-crack);
  } else if(cast_){
    // Concrete: cement and fine sand, pores left by air, and gravel where the skin has worn off. Slabs are pressed and hold finer, brighter grit.
    a*=.90+.20*mid.x; a*=mix(1.,.88+.24*gr.x,dust); h=normalize(vec3(-(sk.yz*.00016+gr.yz*.00006*dust+mid.yz*.0004),1.)); r=.88;
    float size=stuff==3?.0044:.0078; uvec2 id; vec4 c=pvCell(b,p,size,key+4u,id); vec4 e=mcBytes(id.x),g=mcBytes(id.y); float rim=size*(.10+.16*e.w), in_=smoothstep(rim+px,rim-px*.5+.0002,length(c.xy)*mix(1.,.55,e.z)-size*.16)*open*step(e.z,.8)*smoothstep(0.,.0004+px,c.z);
    vec3 rock=pvRock(vec4(g.x,g.y,0,0)); a=mix(a,mix(rock,vec3(low),.35),in_*.8); h=normalize(mix(h,normalize(vec3((g.zw-.5)*.35,1.)),in_*.6)); r=mix(r,.6,in_); a*=1.-.25*open*(1.-in_);
    if(met.t>0.&&in_<.5){ vec4 k=mcBytes(met.id.y); a=mix(a,a*mix(vec3(.55),vec3(1.7,1.6,1.45),k.x),fine); h=normalize(mix(h,met.n,fine*.8)); r=mix(r,k.y>.8?.3:.8,fine); }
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
    a*=.82+.36*(wide.x*.5+mid.x*.5); a*=mix(1.,.82+.36*gr.x,dust); h=normalize(vec3(-(wide.yz*.0012+mid.yz*vec2(.25,1.)*.0003+sk.yz*.00026+gr.yz*.00005*dust),1.)); r=.9;
    if(met.t>0.){ vec4 k=mcBytes(met.id.y); a=mix(a,k.x<.6?a*1.18:k.x<.86?mix(a,vec3(.55,.48,.40),.55):a*.35,fine); h=normalize(mix(h,met.n,fine*.8)); }
    for(int i=0;i<2;i++){ float ps=i==0?.016:.0045; uvec2 id; vec4 q=pvCell(b,p,ps,key+6u+uint(i),id); vec4 k=mcBytes(id.x); if(k.x<.5){ vec2 u=q.xy*mat2(k.z,k.w,-k.w,k.z); float R=ps*(.05+.13*k.y*k.y), d=length(u)*(1.3+.6*sk.x), hole=smoothstep(R+px*.6,R*.7-px*.4,d); bool iron=k.x<.14; if(iron) a=mix(a,vec3(.035,.028,.026),hole*.9); else { h=normalize(mix(h,normalize(vec3(q.xy/R,.75)),hole)); s*=1.-hole*.6*smoothstep(-.2,.5,-dot(normalize(l.xy+1e-5),q.xy/R)); o*=1.-.5*hole; a*=1.-.25*hole; } } }
  } else {
    // Plaster: sand rubbed with a float and painted over; the paint rounds the grains, hair cracks run through it, dust sits on its ledges.
    a*=.93+.14*wide.x; a*=mix(1.,.94+.12*gr.x,dust); a=mix(a,a*vec3(.62,.58,.52),.45*smoothstep(.38,.18,sk.x*.6+mid.x*.4)); float line=abs(pvWave(b,p+mid.yz*.0002,.35,key+5u).x-.5+(wide.x-.5)*.14), crack=smoothstep(.0022,.0006,line)*smoothstep(.5,.62,pvWave(b,p,1.,key+6u).x); a*=1.-.65*crack; s*=1.-.6*crack; r=.9;
  }
  // Water darkens what soaks it up and lies in the hollows as a mirror.
  if(wet>0.){ float film=smoothstep(1.05-wet,1.35-wet,water+.35); a*=mix(1.,.55,wet*(stuff==6?.2:1.)); r=mix(r,mix(.35,.05,film),wet); h=normalize(mix(h,vec3(0,0,1),film*wet)); o=mix(o,1.,film*wet); }
  alb=mix(alb,a,near); n=normalize(n+vec3(h.xy/max(h.z,.12),0.)*near); rough=mix(rough,r,near); sky*=mix(1.,o,near); lit*=mix(1.,s,near); }
)glsl";
} // namespace genesis::world
