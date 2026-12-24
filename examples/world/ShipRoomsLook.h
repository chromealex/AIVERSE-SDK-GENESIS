#pragma once
// Paint and light of the rooms of ShipRooms.h, GLSL ES 3.00: the functions lookAt, lightAt and air that DeckLayer.h asks every level for. It stands on the same
// tools: kTools of DeckLayer.h, kMetalGlsl of Metal.h, kPlainGlsl of LevelsLook.h, kLiftLook of Lift.h (the corridor alone has the lift), kPartsLook of ShipParts.h.
namespace genesis::world::ship {
inline constexpr const char* kShipTools=R"(
const vec3 AMBER=vec3(1.,.70,.34), RED=vec3(1.,.16,.07), BLUE=vec3(.40,.68,1.);
Look bare(){ Look m; m.color=vec3(.3); m.shine=vec3(0.); m.gloss=0.; m.bend=vec2(0.); m.sheen=.14; m.sharp=24.; return m; }
void wallLook(inout Look m,vec2 q,vec2 size,float px,int s,vec3 tone,float down){ float w=worn(q,px,s+52); m.color=tone; for(int i=int(dPlan.y);i<2;i++){ vec2 u=q+1.1*float(i), z=i==0?size:size*.25, k=plates(u,z,px,s+13*i); m.color*=(1.+k.x*(i==0?.30:.10))*(1.-(i==0?.55:.11)*k.y); dress(m,u,z,px,s+26+13*i,i==0?.8:.7); } m.color*=(1.+.45*w)*(1.-.38*down*runs(q,s+65)); }
void floorLook(inout Look m,vec2 q,float size,float px,int s){ float dirt=worn(q,px,s); vec2 k=plates(q,vec2(size),px,s+13); m.bend=vec2(0.); m.color=vec3(.038,.040,.044)*(1.+k.x*.55)*(1.-.4*k.y)*(1.+.9*dirt); m.gloss=clamp(.75*(1.-.5*k.y)*(1.+.55*dirt+.25*k.x),.1,1.); m.sheen=.25; m.sharp=110.; }
vec3 hazard(float t){ return mix(vec3(.03),vec3(.62,.44,.06),step(.5,fract(t))); }
// A desk of switches and small screens.
vec3 keys(vec2 q,float px,int s){ vec2 b=q*9., i=floor(b), f=abs(fract(b)-.5); float h=dLuck(int(i.x),int(i.y),s); return (h>.90?RED:h>.78?AMBER:h>.62?BLUE:vec3(.85))*step(.40,h)*mark(max(f.x,f.y)/9.,.030,px); }
void boxLook(inout Look m,vec2 q,float px,float h){ m.color=(h>.7?vec3(.22,.12,.065):h>.35?vec3(.20,.215,.23):vec3(.11,.12,.14))*(1.+.35*worn(q,px,333)); m.bend=vec2(0.); m.sheen=.2; }
)";

inline constexpr const char* kBridgeLook=R"(
Look lookAt(vec3 p,vec3 n,float px){
  Look m=bare(); if(doorLook(vec3(34.-p.x,p.y,-p.z),vec3(-n.x,n.y,-n.z),px,dRoom.x,m)) return m; vec3 a=abs(n); vec2 q=flat_(p,n); float z=abs(p.z), pz=abs(z-4.1), r=length(vec2(10.4-p.x,p.z));
  if(p.x>24.05) return passageLook(p,n,px,every(p.x-24.5,3.));
  if(p.x<10.4&&r>10.65){ m.color=vec3(.13,.135,.14)*(1.+.3*worn(q,px,301)); return m; }                                                         // the skin outside
  if(p.x<10.4&&r>9.9){ m.color=vec3(.085,.09,.10); m.sheen=.4; m.shine=vec3(0.); return m; }
  if(p.y<-.06&&z>1.6&&z<6.6){                                                                                                                                // ---- the pits
    m.color=vec3(.055,.058,.065)*(1.+.3*worn(q*2.,px*2.,302)); m.sheen=.35; m.sharp=50.; float cx=every(p.x-6.4,1.9);
    if(n.y>.8&&p.y<-1.6){ m.color=vec3(.035); m.gloss=.4; return m; }
    if(pz>1.44&&p.y>-1.02&&p.y<-.05){ float side=abs(cx); if(side<.88){ if(p.y>-.88){ float row=floor((p.x-5.45)/.95); vec2 g=vec2(every(p.x-5.925,.95),p.y+.50); float w=max(abs(g.x)-.36,abs(g.y)-.25); m.color=vec3(.02); float h=dLuck(int(row),p.z>0.?1:0,303+int(step(4.1,z))); vec3 tone=h>.75?AMBER:h>.6?RED:BLUE; float line=mark(abs(every(p.y+.03*sin(p.x*9.+float(row)*3.+dSize.z*.8),.11)),.016,px); m.shine=w<0.?tone*(.16+.85*line)*.9:keys(vec2(p.x,p.y),px,304)*step(p.y,-.76)*.8; } else m.shine=keys(vec2(p.x,p.z),px,305)*.9; } return m; }
    if(a.z>.6&&p.y<-1.0) m.shine=BLUE*mark(abs(p.y+1.58),.02,px)*.8; return m; }
  if(n.y>.8&&p.y<.05){ floorLook(m,p.xz,1.6,px,306); m.color*=.75; m.gloss=1.; float e=max(max(5.2-p.x,p.x-18.6),pz-2.4); m.shine=COOL*mark(abs(e-.12),.022,px)*1.4; return m; }
  if(n.y<-.7){ vec2 k=plates(p.xz,vec2(1.5,1.2),px,307); m.color=vec3(.11,.115,.125)*(1.+.35*k.x)*(1.-.6*k.y); if(p.y>4.55) m.shine=COOL*mark(max(abs(z-1.35)-.07,abs(every(p.x-2.,3.))-1.2),.02,px)*2.0*step(2.2,p.x); return m; }
  if(p.y>3.9&&pz<.62){ m.color=vec3(.16,.165,.175)*(1.-.6*mark(abs(every(p.x,.75)),.02,px)); m.sheen=.35; return m; }
  if(z>9.6&&p.x>19.&&p.x<24.){ m.color=vec3(.07,.075,.085); if(z>11.65){ float w=max(abs(p.y-1.6)-.55,abs(p.x-21.6)-1.6); m.shine=w<0.?mix(BLUE,AMBER,step(.7,dLuck(int(floor(p.x*1.6)),p.z>0.?1:0,308)))*(.12+.8*mark(abs(every(p.y+.05*sin(p.x*5.+dSize.z),.16)),.018,px)):keys(p.xy,px,309)*step(.7,p.y)*step(p.y,1.); } else m.shine=RED*mark(abs(p.y-2.6),.02,px)*.8; return m; }
  wallLook(m,q,vec2(1.5,1.15),px,310,vec3(.125,.13,.14),0.); if(p.x>9.&&a.z>.6){ float e=abs(every(p.x-11.,3.)); m.shine=COOL*mark(max(e-.10,abs(p.y-2.2)-1.3),.02,px)*1.8; } if(p.x>23.8&&z>2.4){ float w=max(abs(every(z-5.,2.4))-.9,abs(p.y-2.4)-.9); if(w<0.){ m.bend=vec2(0.); m.color=vec3(.03); m.shine=keys(p.zy*.6,px*.6,311)*.8; } } return m; }
vec3 lightAt(vec3 p,vec3 n,bool s){
  gKeep=0.; gLit=vec3(0.); float a=s?open(p,n):.75, z=abs(p.z); if(p.x>31.9) return doorLight(vec3(34.-p.x,p.y,-p.z),vec3(-n.x,n.y,-n.z)); if(p.x>24.) return passageLight(p,n,a,every(p.x-24.5,3.));
  vec3 q=p+n*(.02+gNear); if(p.x<10.4&&length(vec2(10.4-p.x,p.z))>10.6) return vec3(.05)+vec3(1.6)*max(dot(n,dSun.xyz),0.);
  vec3 L=COOL*a*a*(.10+.05*n.y); float x=2.+3.*floor((p.x-2.)/3.+.5); L+=lampAt(p,n,vec3(clamp(x,3.,20.),4.5,sign(p.z)*1.35),COOL*.95,7.,s,5.); if(p.y<0.||z>6.) { vec3 v=vec3(0.,-.7-p.y,(4.1+sign(z-4.1)*1.9)-z); float d=dot(v,v); L+=BLUE*.35*a/(1.+d*1.5); }
  return L+sunIn(p,q,n,s); }
vec4 air(vec3 e){ return vec4(COOL*.03,260.); }
)";

inline constexpr const char* kShaftLook=R"(
Look lookAt(vec3 p,vec3 n,float px){
  Look m=bare(); if(doorLook(vec3(16.-p.x,p.y,-p.z),vec3(-n.x,n.y,-n.z),px,dRoom.x,m)) return m; vec3 a=abs(n); float r=length(p.xz), t=atan(p.z,p.x), z=abs(p.z);
  if(p.x>7.6&&z<1.9&&p.y>-.05&&p.y<3.1) return passageLook(p,n,px,every(p.x-9.,3.));
  if(p.y>-.45&&p.y<1.1&&p.x>3.2&&r<8.9&&z<5.6){ if(n.y>.7&&p.y<.05){ floorLook(m,p.xz,.8,px,401); m.shine=AMBER*mark(abs(p.x-3.55),.04,px)*1.4; } else { m.color=vec3(.16); m.sheen=.4; if(p.y<0.) m.shine=AMBER*mark(abs(p.y+.2),.04,px); } return m; }
  float u=z-6.1; if(length(vec2(p.x,u))<1.7){ float cy=every(p.y-34.-(p.z>0.?21.:0.),60.); m.color=vec3(.24,.25,.27)*(1.+.3*worn(vec2(t*6.,p.y),px,402)); m.sheen=.35; m.shine=COOL*mark(abs(abs(cy)-1.5),.09,px)*2.2+AMBER*mark(max(abs(cy)-.8,abs(p.x)-.35),.03,px)*step(u,0.)*1.2; return m; }
  vec2 w=vec2(t*r,p.y); wallLook(m,w,vec2(3.534,3.),px,403,vec3(.24,.25,.265),1.); float ey=every(p.y-6.,12.); if(r<8.6) m.shine=COOL*mark(abs(ey),.12,px)*2.4*step(8.25,r); else if(a.y<.5){ float f=abs(every(t*1.2732395+.5,1.))*7.07; m.shine=BLUE*mark(max(f-.09,abs(ey-6.*sign(ey))-4.6),.03,px)*2.; } return m; }
vec3 lightAt(vec3 p,vec3 n,bool s){
  gKeep=0.; gLit=vec3(0.); float a=s?open(p,n):.75; if(p.x>13.9) return doorLight(vec3(16.-p.x,p.y,-p.z),vec3(-n.x,n.y,-n.z)); if(p.x>8.8&&abs(p.z)<2.&&p.y>-.1&&p.y<3.2) return passageLight(p,n,a,every(p.x-9.,3.));
  float r=max(length(p.xz),.1), ey=every(p.y-6.,12.); vec2 o_=p.xz/r; vec3 L=COOL*a*a*(.09+.03*n.y); vec3 at=vec3(-o_.x*7.6,p.y-ey,-o_.y*7.6); L+=lampAt(p,n,at,COOL*1.35,55.,s,5.); at=vec3(o_.x*7.6,p.y-ey,o_.y*7.6); L+=lampAt(p,n,at,COOL*.9,7.,false,5.); L+=AMBER*.18*a*smoothstep(2.,4.5,p.x)*(1.-smoothstep(1.,4.,abs(p.y))); return L; }
vec4 air(vec3 e){ return vec4(COOL*.05,190.); }
)";

inline constexpr const char* kQuartersLook=R"(
Look lookAt(vec3 p,vec3 n,float px){
  Look m=bare(); if(doorLook(p,n,px,dRoom.x,m)) return m; vec3 a=abs(n); vec2 q=flat_(p,n); float z=abs(p.z);
  if(p.x>54.05){                                                                                                             // ---- the mess
    float x=p.x-66., tx=every(x-2.,4.); if(n.y>.8&&p.y<.05){ floorLook(m,p.xz,2.,px,501); return m; }
    if(p.y>.35&&p.y<.85&&abs(x)<9.5&&z<9.){ m.color=n.y>.7?vec3(.30,.31,.32):vec3(.10); m.sheen=.4; if(p.y>.79&&n.y>.7){ vec2 g=vec2(every(p.x,.45),every(p.z,.8)); m.color*=1.-.6*mark(abs(max(abs(g.x)-.14,abs(g.y)-.20)),.012,px)*step(.35,dLuck(int(floor(p.x/.45+.5)),int(floor(p.z/.8+.5)),502)); } return m; } if(p.y<.76&&abs(x)<9.5&&z<9.&&z>3.) { m.color=vec3(.08); return m; }
    if(n.y<-.7){ m.color=vec3(.16); m.shine=COOL*mark(max(abs(tx)-.22,abs(z-6.)-2.6),.03,px)*2.2; return m; }
    wallLook(m,q,vec2(2.,1.5),px,503,vec3(.27,.28,.295),0.); float w=max(abs(p.y-1.9)-.75,abs(every(q.x,4.))-1.4); if(p.x>77.8&&z<8.){ m.bend=vec2(0.); m.color=w<0.?vec3(.05):m.color; m.shine=w<0.?AMBER*(.10+.5*mark(abs(every(p.y,.5)),.02,px))+keys(p.zy*.5,px*.5,504)*.6:vec3(0.); } else m.shine=COOL*mark(abs(p.y-3.6),.035,px)*1.4; return m; }
  if(z<1.95&&!(p.y<2.25&&z>1.75&&abs(every(p.x-13.,9.))<.9&&p.x>8.4)) { m=passageLook(p,n,px,every(p.x-3.4,3.)); if(a.z>.5&&p.x>8.4){ float f=max(abs(every(p.x-13.,9.))-.88,p.y-2.33); m.shine*=step(.3,f); m.shine+=BLUE*mark(abs(f-.08),.025,px)*1.4; } return m; }
  float x=every(p.x-13.,9.), bx=abs(x);                                                           // ---- a sleeping room
  if(n.y>.8&&p.y<.05){ floorLook(m,p.xz,1.4,px,505); m.gloss*=.6; return m; } if(n.y<-.7&&p.y>2.8){ m.color=vec3(.18); m.shine=COOL*mark(max(bx-.16,abs(z-7.4)-2.6),.03,px)*2.; return m; }
  if(bx>2.95&&z>3.9&&z<11.1&&p.y<2.45){ float e=p.y-.55-1.15*clamp(floor((p.y-.55)/1.15+.5),0.,1.), bz=every(z-5.3,2.3); if(abs(e)<.15&&abs(bz)<1.09&&bx<4.15){ m.color=n.y>.7?mix(vec3(.13,.14,.155),vec3(.40,.41,.42),step(.72,bz)):vec3(.09); if(n.y>.7) m.color*=1.-.3*mark(abs(bz-.70),.02,px); m.sheen=.05; } else { m.color=vec3(.20,.21,.225); m.sheen=.3; if(a.x>.6&&bx>4.1) m.shine=AMBER*mark(max(abs(bz-.85)-.10,abs(abs(e)-.72)-.02),.012,px)*1.2; } return m; }
  if(bx<1.3&&z>5.9&&z<9.3&&p.y<.85){ m.color=vec3(.26,.27,.28)*(p.y>.7?1.:.5); m.sheen=.4; return m; }
  wallLook(m,q,vec2(1.5,1.),px,506,vec3(.30,.31,.325),0.); if(z>11.6){ float c=abs(every(p.x-13.,1.5)); m.color*=1.-.7*mark(abs(c-.75),.02,px); m.shine=mix(BLUE,RED,step(.6,dLuck(int(floor(p.x/1.5)),1,507)))*mark(max(abs(c-.2)-.05,abs(p.y-1.5)-.02),.01,px); } return m; }
vec3 lightAt(vec3 p,vec3 n,bool s){
  gKeep=0.; gLit=vec3(0.); float a=s?open(p,n):.75, z=abs(p.z); if(p.x<2.1) return doorLight(p,n);
  if(p.x>54.){ vec3 L=COOL*a*a*(.16+.06*n.y); float x=68.+4.*floor((p.x-68.)/4.+.5); return L+lampAt(p,n,vec3(clamp(x,56.,76.),4.45,sign(p.z)*6.),vec3(1.,.97,.92)*.85,11.,s,4.); }
  if(z<2.) return passageLight(p,n,a,every(p.x-3.4,3.)); float c=13.+9.*floor((p.x-13.)/9.+.5); return COOL*a*a*(.16+.06*n.y)+lampAt(p,n,vec3(c,2.8,sign(p.z)*clamp(z,5.2,9.6)),vec3(1.,.95,.88)*.75,5.,s,4.)+BLUE*.10*a*exp(-abs(z-2.7)); }
vec4 air(vec3 e){ return vec4(COOL*.05,280.); }
)";

inline constexpr const char* kHangarLook=R"(
Look lookAt(vec3 p,vec3 n,float px){
  Look m=bare(); vec3 a=abs(n); vec2 q=flat_(p,n); float z=abs(p.z), y=p.y-26.; if(doorLook(vec3(320.-p.x,y,-p.z),vec3(-n.x,n.y,-n.z),px,dRoom.x,m)) return m;
  if(p.x>310.05) return passageLook(vec3(p.x,y,p.z),n,px,every(p.x-309.5,3.));
  if(p.x>251.6){                                                                                                 // ---- the deck
    float x=p.x-249., ez=28.-z; vec3 f=vec3(p.x-rackAt(p.x),y-17.,abs(z-18.)); if(max(max(abs(f.x)-3.6,abs(f.y)-4.3),f.z-3.4)<0.&&ship(f)<.05+gNear*2.){ fighterLook(m,f,a,px); return m; }
    vec3 c=vec3(p.x-281.,y,p.z); if(abs(c.x)<11.&&z<9.&&y>.02&&shuttle(c)<.05+gNear*2.){ shuttleLook(m,c,n,px); return m; }
    if(n.y>.8&&y<.1+gNear){ floorLook(m,p.xz,4.,px,601); float ring=length(vec2(p.x-281.,p.z)); m.color=mix(m.color,hazard(atan(p.z,p.x-281.)*9.5493),mark(abs(ring-16.),.25,px)); m.color=mix(m.color,vec3(.42),mark(abs(z-21.),.12,px)*step(8.,x)*.8); m.color=mix(m.color,hazard((p.x+p.z)*.4),mark(abs(p.x-255.4),.5,px)); m.shine=COOL*mark(abs(z-21.6),.05,px)*1.3*step(8.,x); return m; }
    if(ez<6.5&&ez>1.3&&y<4.&&a.y<2.&&x>9.){ boxLook(m,q,px,dLuck(int(floor(p.x/5.)),p.z>0.?1:0,602)); dress(m,q,vec2(1.2,.8),px,603,.7); return m; }
    if(n.y<-.8&&y>25.){ m.color=vec3(.22); m.shine=COOL*mark(max(abs(every(x-10.75,8.5))-.4,abs(every(p.z,9.))-3.),.05,px)*3.2; return m; }
    wallLook(m,q,vec2(4.,3.),px,604,vec3(.40,.41,.425),1.); float e=every(x-10.75,8.5); if(a.z>.6&&ez<1.2) m.shine=COOL*mark(max(abs(abs(e)-1.8)-.18,abs(every(y-6.,11.))-3.),.05,px)*2.4;
    if(a.x>.6&&x>60.){ crest(m,vec2(z-14.,y-13.),4.,px); if(z<4.&&y<5.) m.shine+=AMBER*mark(abs(max(z-2.6,y-3.6)),.06,px)*1.6; } return m; }
  // ---- the great opening
  float ez=61.-z, ex=every(p.x-15.8,31.6); wallLook(m,q,vec2(6.,5.),px,611,vec3(.36,.37,.385),1.);
  float lip=max(max(3.-p.x,p.x-250.),z-58.5); if(p.y<3.1&&lip<1.2){ if(p.y>-.05&&a.y<.5) { m.bend=vec2(0.); m.color=vec3(.2); m.shine=BLUE*mark(abs(p.y-1.5),.35,px)*3.2; } else if(a.y<.5) m.color*=.6; return m; }
  if(p.y>33.&&z<18.2&&abs(abs(p.x-125.)-46.)<6.2){ m.color=mix(vec3(.23,.24,.25),vec3(.46,.33,.07),step(52.,p.y)*step(.5,fract((p.x+p.z)*.25))*.8)*(1.+.4*worn(q,px,612)); m.sheen=.3; if(p.y<43.) m.shine=AMBER*mark(abs(p.y-42.4),.08,px); return m; }
  if(n.y<-.7&&p.y>56.){ m.color*=.7; m.shine=COOL*mark(max(abs(abs(ex)-8.)-.6,abs(every(p.z,20.))-7.),.08,px)*3.4; return m; }
  float e=p.y-16.-14.*clamp(floor((p.y-16.)/14.+.5),0.,2.); if(ez<5.6&&(abs(e)<.4||abs(e-1.4)<.1)){ m.color=n.y>.7?vec3(.06):vec3(.24); m.shine=a.z>.6?COOL*mark(abs(e),.08,px)*1.5:vec3(0.); return m; }
  if(p.x<6.5&&abs(p.y-38.)<4.8&&z<20.2&&n.x>.4){ float w=max(abs(p.y-38.5)-2.4,z-18.), bar=mark(abs(every(p.z,3.)),.12,px); if(w<0.){ m.bend=vec2(0.); m.color=mix(vec3(.005),vec3(.05),bar); m.gloss=mix(1.2,.1,bar); m.sheen=.35; m.sharp=160.; m.shine=(1.-bar)*(vec3(.05,.065,.085)*(1.-smoothstep(36.5,40.5,p.y))+keys(vec2(p.z,p.y)*.35,px*.35,613)*step(p.y,37.3)*.5); } return m; }
  if(a.z>.6&&ez<1.2){ m.shine=COOL*mark(max(abs(abs(ex)-7.)-.35,abs(every(p.y-9.,14.))-4.5),.08,px)*2.4; vec2 b=vec2(p.x/2.6,p.y/1.75), i=floor(b), f=(b-i-.5)*vec2(2.6,1.75); float h=dLuck(int(i.x),int(i.y)+(p.z>0.?70:0),614); if(h>.80) m.shine+=mix(COOL,WARM,step(.92,h))*mark(max(abs(f.x)-.7,abs(f.y)-.22),.05,px)*1.4; }
  if(a.x>.6&&p.x>250.){ float w=max(z-23.,abs(y-10.5)-10.5); m.shine=BLUE*mark(abs(w-.7),.22,px)*3.; if(z>30.) m.shine+=COOL*mark(max(abs(every(z-38.,9.))-.3,abs(every(p.y-9.,14.))-4.5),.08,px)*2.4; } if(a.x>.6&&p.x<1.&&z>24.) { m.shine=COOL*mark(max(abs(every(z-38.,9.))-.3,abs(every(p.y-9.,14.))-4.5),.08,px)*2.4; crest(m,vec2(z-46.,p.y-37.),6.,px); }
  vec3 g=vec3(p.x-234.,p.y-55.,z-43.); if(length(g)<10.2){ m.bend*=.3; m.color=vec3(.30)*(1.-.5*mark(abs(every(atan(g.z,g.x)*7.6394,3.)),.06,px)); m.sheen=.3; } return m; }
vec3 lightAt(vec3 p,vec3 n,bool s){
  gKeep=0.; gLit=vec3(0.); float a=s?open(p,n):.8, z=abs(p.z), y=p.y-26.; if(p.x>317.9) return doorLight(vec3(320.-p.x,y,-p.z),vec3(-n.x,n.y,-n.z)); if(p.x>310.) return passageLight(vec3(p.x,y,p.z),n,a,every(p.x-309.5,3.));
  if(p.x>252.4){ vec3 at=vec3(259.75+8.5*floor((p.x-259.75)/8.5+.5)+(p.x>281.?-3.:3.),51.3,clamp(p.z*.8,-22.,22.)); vec3 L=COOL*a*a*(.16+.08*n.y+.06*abs(n.z))+lampAt(p,n,at,vec3(.93,.97,1.)*1.05,330.,s,5.); float e=every(p.x-259.75,8.5); vec3 v=vec3(-e,0.,(27.-z)*sign(p.z)); float d=dot(v,v); return L+COOL*.7*a*max(.3+.7*dot(n,v/sqrt(max(d,.01))),0.)/(1.+d*.4); }
  float cx=every(p.x-15.8,31.6); vec3 at=vec3(p.x-cx+(cx>0.?8.:-8.),58.5,clamp(p.z*.7,-45.,45.)); vec3 L=COOL*a*a*(.13+.07*n.y+.05*abs(n.z))+lampAt(p,n,at,vec3(.93,.97,1.)*1.05,1700.,s,5.);
  float w=61.-z, yy=every(p.y-9.,14.); yy-=clamp(yy,-4.5,4.5); vec3 v=vec3((cx>0.?7.:-7.)-cx,-yy,(w-.4)*sign(p.z)); float d=dot(v,v); L+=COOL*1.2*a*max(.3+.7*dot(n,v/sqrt(max(d,.01))),0.)/(1.+d*.10); L+=BLUE*.35*a*exp(-max(p.y,0.)*.16)*(.6-.4*n.y); return L+sunIn(p,p+n*(.05+gNear),n,s); }
vec4 air(vec3 e){ return vec4(COOL*.09,1100.); }
)";

inline constexpr const char* kFightersLook=R"(
Look lookAt(vec3 p,vec3 n,float px){
  Look m=bare(); vec3 a=abs(n); vec2 q=flat_(p,n); float z=abs(p.z), y=p.y-20.; if(doorLook(vec3(p.x+12.,y,p.z),n,px,dRoom.x,m)) return m; if(p.x<-.05) return passageLook(vec3(p.x,y,p.z),n,px,every(p.x+8.5,3.));
  float bx=alongX(p.x), ry=tier(p.y); vec3 f=vec3(p.x-bx,p.y-ry,abs(z-43.)); if(z>37.&&max(max(abs(f.x)-3.6,abs(f.y)-4.3),f.z-3.4)<0.&&ship(f)<.05+gNear*2.){ fighterLook(m,f,a,px); return m; }
  if(p.y<19.9){ wallLook(m,q,vec2(4.,3.),px,701,vec3(.30,.31,.325),1.); if(a.y<.5) m.shine=BLUE*mark(abs(p.y-1.3),.30,px)*3.*step(0.,p.y)+COOL*mark(max(abs(every(q.x,8.))-2.4,abs(p.y-12.)-.14),.05,px)*1.8; return m; }
  if(n.y>.8&&p.y<20.1+gNear){ floorLook(m,p.xz,4.,px,702); float e=max(max(14.-p.x,p.x-150.),z-34.); m.color=mix(m.color,hazard((p.x+p.z)*.4),mark(abs(e-1.1),.45,px)); m.color=mix(m.color,vec3(.42),mark(max(abs(every(p.x-18.,16.))-.08,abs(z-43.)-4.5),.04,px)*.7); m.shine=COOL*mark(abs(e-.35),.05,px)*1.6; return m; }
  if(n.y<-.8&&p.y>65.){ m.color=vec3(.2); m.shine=COOL*mark(max(abs(abs(every(p.x-18.,16.))-4.)-.4,abs(every(p.z,14.))-5.),.06,px)*3.2; return m; }
  float e=p.y-35.6-13.*clamp(floor((p.y-35.6)/13.+.5),0.,1.); if(z>47.3&&abs(e)<.25){ m.color=n.y>.7?vec3(.06):vec3(.24); m.shine=a.z>.5?AMBER*mark(abs(e),.05,px)*1.5:vec3(0.); return m; }
  if(z>42.&&z<44.&&p.y>21.){ m.color=mix(vec3(.24),vec3(.45,.32,.07),step(.5,fract(p.x*.5))*step(5.,p.y-ry))*(1.+.3*worn(q,px,703)); m.sheen=.3; return m; }
  wallLook(m,q,vec2(4.,3.),px,704,vec3(.38,.39,.405),1.); float x=every(p.x-26.,16.); if(a.z>.6&&z>51.) m.shine=COOL*mark(max(abs(abs(x)-5.)-.2,abs(p.y-ry-.5)-3.6),.05,px)*2.4; if(a.x>.6){ if(p.x>153.) crest(m,vec2(p.z,p.y-46.),7.,px); m.shine=COOL*mark(max(abs(every(z-20.,9.))-.22,abs(every(p.y-29.,13.))-3.6),.05,px)*2.2*step(9.,z); if(p.x<1.&&z<3.&&y<5.) m.shine+=AMBER*mark(abs(max(z-2.3,y-3.5)),.06,px)*1.6; } return m; }
vec3 lightAt(vec3 p,vec3 n,bool s){
  gKeep=0.; gLit=vec3(0.); float a=s?open(p,n):.8, z=abs(p.z), y=p.y-20.; if(p.x<-9.9) return doorLight(vec3(p.x+12.,y,p.z),n); if(p.x<0.) return passageLight(vec3(p.x,y,p.z),n,a,every(p.x+8.5,3.));
  float x=every(p.x-18.,16.); vec3 at=vec3(p.x-x+(x>0.?4.:-4.),z>34.&&p.y<65.?64.8:68.5,z>34.?sign(p.z)*37.:p.z*.7); vec3 L=COOL*a*a*(.15+.07*n.y+.05*abs(n.z))+lampAt(p,n,at,vec3(.93,.97,1.),420.,s,5.);
  if(z>34.){ float x2=every(p.x-26.,16.), yy=p.y-tier(p.y)-.5; yy-=clamp(yy,-3.6,3.6); vec3 v=vec3((x2>0.?5.:-5.)-x2,-yy,(51.4-z)*sign(p.z)); float d=dot(v,v); L+=COOL*1.1*a*max(.3+.7*dot(n,v/sqrt(max(d,.01))),0.)/(1.+d*.14); }
  L+=BLUE*.35*a*exp(-max(p.y,0.)*.16)*(.6-.4*n.y); return L+sunIn(p,p+n*(.05+gNear),n,s); }
vec4 air(vec3 e){ return vec4(COOL*.09,800.); }
)";

inline constexpr const char* kReactorLook=R"(
Look lookAt(vec3 p,vec3 n,float px){
  Look m=bare(); vec3 a=abs(n); float z=abs(p.z), l=length(p), r=length(p.xz), t=atan(p.z,p.x)*.15915494; if(doorLook(vec3(97.-p.x,p.y,-p.z),vec3(-n.x,n.y,-n.z),px,dRoom.x,m)) return m; if(p.x>84.05) return passageLook(p,n,px,every(p.x-83.5,3.));
  if(l<21.4){ float b=asin(clamp(p.y/l,-1.,1.)); vec2 c=vec2(t*36.,b*11.), f=abs(fract(c)-.5); float g=smoothstep(.48,.36,f.x)*smoothstep(.48,.38,f.y), pulse=.86+.14*sin(dSize.z*1.7+b*9.)+.10*sin(dSize.z*3.1+t*31.); float boil=haze2(vec2(t*72.+dSize.z*.35,b*18.-dSize.z*.6),67)*.6+haze2(vec2(t*216.-dSize.z*.8,b*50.+dSize.z*.5),68)*.4; m.color=vec3(.02); m.shine=mix(CORE,vec3(1.),smoothstep(.45,.8,boil)*.7)*(.08+g*(.45+1.5*boil*boil))*pulse*3.; return m; }
  if(abs(p.y)<1.2&&r>38.){ if(n.y>.7&&p.y<.05){ floorLook(m,p.xz,1.2,px,801); float e=min(min(abs(p.x),z),9.); float w=r>45.5?1.7-e:min(r-38.5,45.5-r); m.shine=CORE*mark(abs(w-.25),.05,px)*1.6; } else { m.color=vec3(.20); m.sheen=.4; if(p.y<0.&&a.y<.5) m.shine=CORE*mark(abs(p.y+.4),.06,px)*1.2; } return m; }
  vec2 w=vec2(t*6.2831853*max(r,8.),p.y); if(l>78.){ wallLook(m,w,vec2(5.5,4.),px,802,vec3(.27,.285,.30),1.); vec2 c=vec2(t*24.*8.,p.y/2.), i=floor(c), f=(c-i-.5)*vec2(r*.0327,2.); float h=dLuck(int(i.x),int(i.y),803); if(h>.70&&l>83.) m.shine=mix(WARM,COOL,step(.86,h))*mark(max(abs(f.x)-.5*h,abs(f.y)-.14),.05,px)*1.5; m.shine+=CORE*mark(abs(every(p.y-7.,14.)),.10,px)*1.6*step(l,82.6); return m; }
  wallLook(m,w,vec2(2.4,2.),px,804,vec3(.24,.25,.265),0.); if(abs(p.y)>25.&&r<30.){ float e=abs(every(abs(p.y)-32.,11.)); m.shine=CORE*mark(abs(e-1.3),.14,px)*2.; float s=abs(every(t*12.,1.)); m.shine+=CORE*mark(s*r*.52,.12,px)*step(2.4,e)*.9; } return m; }
vec3 lightAt(vec3 p,vec3 n,bool s){
  gKeep=0.; gLit=vec3(0.); float a=s?open(p,n):.8; if(p.x>94.9) return doorLight(vec3(97.-p.x,p.y,-p.z),vec3(-n.x,n.y,-n.z)); if(p.x>84.) return passageLight(p,n,a,every(p.x-83.5,3.));
  float d=length(p); vec3 v=-p/d; float sh=s&&d>21.6?shade(p+n*(.06+gNear),v,d-21.6,6.):1., near=30./max(d,21.); gTo=v; gLit=CORE*2.*sh*near; return CORE*(1.9*max(dot(n,v),0.)*sh*(.12+1.0*near*near)+.07*a)+COOL*.05*a*(.6+.4*n.y); }
vec4 air(vec3 e){ return vec4(CORE*.06,420.); }
)";

inline constexpr const char* kEngineLook=R"(
const vec3 HOT=vec3(.46,.72,1.);
Look lookAt(vec3 p,vec3 n,float px){
  Look m=bare(); vec3 a=abs(n); vec2 q=flat_(p,n); float z=abs(p.z), ez=62.-z, y=p.y-58., r=length(vec2(y,p.z)); if(doorLook(vec3(291.-p.x,p.y,-p.z),vec3(-n.x,n.y,-n.z),px,dRoom.x,m)) return m; if(p.x>280.05) return passageLook(p,n,px,every(p.x-279.5,3.));
  if(r<25.&&p.x<280.){ float t=atan(p.z,y), cx=every(p.x-20.,40.); vec2 w=vec2(p.x,t*r); wallLook(m,w,vec2(5.,3.6),px,901,vec3(.30,.31,.32),0.); m.sheen=.3; if(r<23.&&r>14.&&abs(cx)>15.&&p.x<196.){ float g=abs(abs(cx)-18.5), boil=haze2(vec2(p.x*.4-dSize.z*1.5,t*9.),902); m.shine=HOT*(mark(g,.7,px)*(1.6+1.8*boil)); m.color*=.7; }
    else if(r>24.) m.shine=HOT*mark(max(abs(every(t*r,6.))-1.6,abs(abs(cx)-1.4)-.16),.06,px)*1.6; else if(p.x>226.) m.shine=HOT*mark(abs(abs(every(p.x-5.,10.))-1.4),.14,px)*2.; return m; }
  if(abs(p.x-214.)<6.5&&abs(y)<6.5){ m.color=vec3(.27,.28,.29)*(1.+.4*worn(q,px,903)); m.sheen=.3; m.shine=HOT*mark(abs(abs(every(z-3.,9.))-1.1),.12,px)*1.8; return m; }
  if(n.y>.8&&p.y<.05+gNear){ floorLook(m,p.xz,4.,px,904); m.gloss*=.8; m.color=mix(m.color,hazard((p.x+p.z)*.4),mark(abs(z-26.),.35,px)*.9); m.shine=AMBER*mark(abs(z-26.7),.05,px)*1.2; return m; }
  if(abs(z-36.)<2.&&abs(p.y-40.)<1.3){ m.color=n.y>.7?vec3(.06)*(1.-.5*mark(min(abs(every(p.x,.6)),abs(every(p.z,.4))),.015,px)):vec3(.42,.31,.08); m.shine=a.z>.5&&p.y<40.?AMBER*mark(abs(p.y-39.75),.05,px)*1.4:vec3(0.); return m; }
  if(z>26.&&z<57.&&p.y<14.){ wallLook(m,q,vec2(1.8,1.4),px,905,vec3(.21,.225,.24),0.); if(a.y<.5) m.shine=keys(q*.4,px*.4,906)*step(.72,dLuck(int(floor(q.x/2.5)),int(floor(p.y/1.8)),907)); return m; }
  if(n.y<-.7&&p.y>110.){ m.color=vec3(.18); m.shine=COOL*mark(max(abs(every(p.x,20.))-.6,abs(every(p.z,14.))-5.),.08,px)*3.; return m; }
  wallLook(m,q,vec2(5.,4.),px,908,vec3(.28,.29,.305),1.); if(a.z>.5&&ez<1.6+max(abs(y)-40.,0.)) m.shine=COOL*mark(max(abs(abs(every(p.x-10.,20.))-5.)-.25,abs(every(p.y-14.,24.))-6.),.06,px)*2.2; if(a.x>.6&&p.x<1.){ float g=abs(r-27.); m.shine=HOT*mark(abs(g-1.),.35,px)*2.4; crest(m,vec2(z-46.,p.y-58.),6.,px); } return m; }
vec3 lightAt(vec3 p,vec3 n,bool s){
  gKeep=0.; gLit=vec3(0.); float a=s?open(p,n):.8, z=abs(p.z), y=p.y-58.; if(p.x>288.9) return doorLight(vec3(291.-p.x,p.y,-p.z),vec3(-n.x,n.y,-n.z)); if(p.x>280.) return passageLight(p,n,a,every(p.x-279.5,3.));
  vec3 L=COOL*a*a*(.11+.05*n.y+.03*abs(n.z)); float c=every(p.x,20.); L+=lampAt(p,n,vec3(p.x-c,111.,clamp(p.z*.7,-35.,35.)),vec3(.93,.97,1.),1500.,s,5.);
  float r=max(length(vec2(y,p.z)),.1), cx=every(p.x-40.,40.); float near=max(r-22.,.5); vec3 v=vec3(-cx,-y/r*near,-p.z/r*near); float d=length(v); if(p.x<205.) L+=HOT*1.5*a*max(dot(n,v/d)*.8+.2,0.)*70./(d*d+90.);
  vec3 w=vec3(-every(p.x-10.,10.),-every(p.y-14.,24.)*.4,(61.-z)*sign(p.z)); float e=dot(w,w); L+=COOL*.8*a*max(.3+.7*dot(n,w/sqrt(max(e,.01))),0.)/(1.+e*.10); L+=AMBER*.12*a*(1.-smoothstep(4.,18.,p.y))*smoothstep(20.,32.,z); return L; }
vec4 air(vec3 e){ return vec4(vec3(.055,.075,.10),620.); }
)";

inline constexpr const char* kCargoLook=R"(
Look lookAt(vec3 p,vec3 n,float px){
  Look m=bare(); vec3 a=abs(n); vec2 q=flat_(p,n); float z=abs(p.z), ez=26.-z; if(doorLook(vec3(p.x+12.,p.y,p.z),n,px,dRoom.x,m)) return m; if(p.x<-.05) return passageLook(p,n,px,every(p.x+8.5,3.));
  if(n.y>.8&&p.y<.05+gNear){ floorLook(m,p.xz,4.,px,951); m.gloss*=.7; m.color=mix(m.color,vec3(.55,.42,.08),mark(abs(z-4.3),.14,px)*.8); m.color=mix(m.color,vec3(.4),mark(max(z-.12,abs(every(p.x,6.))-1.6),.03,px)*.7); return m; }
  float i=floor(p.x/10.), k=clamp(floor((z-5.)/6.6),0.,2.); if(z>4.9&&ez>.9&&p.y<16.&&p.x>9.&&p.x<150.){ float lv=floor(p.y/3.1), h=dLuck(int(i)*3+int(lv),int(k)+(p.z>0.?11:0),952), e=every(p.y-1.55,3.1); vec3 tone=h>.84?vec3(.42,.20,.07):h>.62?vec3(.26,.30,.33):h>.36?vec3(.15,.19,.24):h>.18?vec3(.33,.32,.28):vec3(.12); m.color=tone*(1.+.4*worn(q,px,953))*(1.-.3*runs(q,954)); m.sheen=.18;
    float u=a.x>.6?every(z-5.-k*6.6-3.3,60.):p.x-i*10.-5.; if(a.y<.5){ float f=fract(u*2.2); m.bend.x=(f<.5?-.5:.5)*(1.-smoothstep(.05,.2,px)); m.color*=1.-.25*step(.5,f); m.color*=1.-.6*mark(abs(abs(e)-1.32),.05,px); float w=max(abs(u-1.6)-1.,abs(e+.55)-.35); if(w<0.){ m.bend=vec2(0.); m.color=mix(vec3(.6),tone*.4,step(.45,dLuck(int(floor(u*7.)),int(floor(e*7.)),955+int(h*90.)))); } m.shine=(h>.5?BLUE:AMBER)*mark(max(abs(u+3.4)-.22,abs(e-.9)-.05),.02,px)*1.6; } return m; }
  if(p.y>17.&&p.y<38.&&abs(p.x-92.)<5.&&ez>2.5){ m.color=mix(vec3(.50,.36,.07),vec3(.10),step(.55,fract((p.z+p.x)*.18))*step(32.,p.y))*(1.+.35*worn(q,px,956)); if(p.y<21.){ m.color=vec3(.42,.20,.07)*(1.+.3*worn(q,px,957)); if(a.y<.5) m.color*=1.-.25*step(.5,fract(q.x*2.2)); } if(p.y>34.&&abs(p.z-3.)<2.6&&n.y<-.6) m.shine=vec3(1.,.95,.85)*mark(length(vec2(p.x-92.,p.z-3.))-.0,.5,px)*3.; return m; }
  if(n.y<-.7&&p.y>41.){ m.color=vec3(.18); m.shine=vec3(1.,.95,.87)*mark(max(abs(every(p.x,20.))-.5,abs(every(p.z,13.))-4.),.06,px)*3.; return m; }
  wallLook(m,q,vec2(5.,4.),px,958,vec3(.31,.31,.31),1.); if(a.z>.6&&ez<1.) m.shine=AMBER*mark(max(abs(every(p.x,20.))-3.,abs(p.y-20.)-.18),.05,px)*2.2; if(a.x>.6){ float w=max(z-12.,abs(p.y-13.)-13.); if(p.x>159.){ m.color=mix(m.color,hazard((p.y+p.z)*.25),mark(abs(w-.6),.6,px)); if(w<0.) m.color*=1.-.5*mark(abs(every(p.y,4.)),.12,px); crest(m,vec2(p.z,p.y-33.),4.,px); } else { m.shine=AMBER*mark(abs(max(z-2.3,p.y-3.5)),.06,px)*1.6; crest(m,vec2(p.z,p.y-22.),5.,px); } } return m; }
vec3 lightAt(vec3 p,vec3 n,bool s){
  gKeep=0.; gLit=vec3(0.); float a=s?open(p,n):.8, z=abs(p.z); if(p.x<-9.9) return doorLight(vec3(p.x+12.,p.y,p.z),n); if(p.x<0.) return passageLight(p,n,a,every(p.x+8.5,3.));
  float c=every(p.x,20.); vec3 L=vec3(.90,.94,1.)*a*a*(.12+.06*n.y+.04*abs(n.x))+lampAt(p,n,vec3(p.x-c,41.5,clamp(p.z*.6,-13.,13.)),vec3(1.,.96,.89)*1.05,520.,s,5.); vec3 v=vec3(-c,20.-p.y,(25.4-z)*sign(p.z)); v.x-=clamp(-c,-3.,3.); float d=dot(v,v); return L+AMBER*.9*a*max(.3+.7*dot(n,v/sqrt(max(d,.01))),0.)/(1.+d*.10); }
vec4 air(vec3 e){ return vec4(vec3(.07,.068,.062),420.); }
)";

// Shared by the small rooms (ShipParts.h, chamber): walls of flats, lamps between the beams of the ceiling. b, w, h: how long, half how wide, how high.
inline constexpr const char* kChamberLook=R"(
Look chamberLook(vec3 p,vec3 n,float px,float b,float w,float h,vec3 tone){
  Look m=steel(vec3(.13,.135,.15)); vec3 a=abs(n); float z=abs(p.z), x=every(p.x-1.9,2.4);
  if(n.y>.8&&p.y<.05){ floorLook(m,p.xz,1.2,px,981); m.color*=.7; m.gloss=1.; m.shine=tone*mark(abs(z-w+.12),.015,px)*.8*step(2.2,p.x); return m; }
  if(n.y<-.7&&p.y>h-.3){ m.color=vec3(.10); if(p.y>h-.05) m.shine=tone*mark(max(abs(x)-.13,abs(z-w*.48)-w*.24),.02,px)*2.4; return m; } if(p.y>h-.2) return m;
  if(p.x<2.12&&hole(p.z,p.y)<.32){ m.color=vec3(.155,.16,.175); return m; }
  float ew=w-z, eb=b-p.x; if(min(ew,eb)<.2) cladLook(m,ew<eb?p.x-.7:p.z+.6,p.y,h,px); else if(p.x<2.) { vec2 k=plates(p.zy,vec2(1.2,.9),px,983); m.color*=(1.+.4*k.x)*(1.-.6*k.y); } return m; }
vec3 chamberLight(vec3 p,vec3 n,bool s,float b,float w,float h,vec3 tone,float power){
  if(p.x<1.9) return doorLight(p,n); float a=s?open(p,n):.75, x=1.9+2.4*floor((p.x-1.9)/2.4+.5), sg=p.z>0.?1.:-1.;
  vec3 L=tone*a*a*(.17+.06*n.y)+lampAt(p,n,vec3(clamp(x,2.6,b-.7),h-.22,sg*w*.48),tone*power,5.5,s,5.); return L+cladLight(n,vec3(0.,0.,-sg),p.x-.7,w-abs(p.z),a); }
)";

inline constexpr const char* kCorridorLook=R"(
Look lookAt(vec3 p,vec3 n,float px){
  Look m=steel(vec3(.17,.175,.19)); vec3 a=abs(n); if(p.x<3.2&&lift(p,n,px,m)) return m; m=steel(vec3(.17,.175,.19)); float e=2.4-abs(p.z), k=slot(p);
  if(k>-.5){ int i=int(k); vec3 q=inDoor(p,k); float o=hole(q.z,q.y); if(e<.02+gNear&&o<.02+gNear&&doorLook(q,p.z>0.?vec3(-n.z,n.y,-n.x):vec3(n.z,n.y,n.x),px,dDoor[i].z,m)) return m;
    if(e<.25&&p.y>.03){ if(o<.33+gNear){ m.color=vec3(.155,.16,.175); if(a.z>.6) m.shine=mix(vec3(1.,.45,.14),vec3(.35,.9,1.),step(.02,dDoor[i].z))*mark(abs(o-.16),.012,px)*1.1; return m; }
      vec2 c=vec2(q.z*(p.z>0.?-1.:1.),q.y-3.40); if(abs(c.x)<.87&&abs(c.y)<.14){ m.color=vec3(.02); m.gloss=.3; if(a.z>.6&&e>.05) m.shine=vec3(.004,.008,.013)+vec3(.62,.82,1.)*1.2*word(dDoor[i].w,vec2(.5+(p.z>0.?-1.:1.)*(p.x-dDoor[i].x)/1.62,.5-c.y/.243),px*.6); return m; }
      if(max(.45-o,min(1.02-abs(q.z),q.y-2.7))>0.){ m.color=vec3(.12,.125,.135); return m; } } }
  if(n.y>.8&&p.y<.05){ m.color=vec3(.010,.011,.013); m.gloss=.75; m.sheen=.3; m.sharp=300.; vec2 s=abs(vec2(every(p.x,2.4),every(p.z,2.4))); m.gloss*=1.-.5*mark(min(s.x,s.y),.008,px); return m; }
  if(p.y>3.62){ m.color=vec3(.07); m.gloss=.05; m.shine=vec3(.93,.97,1.)*step(n.y,-.7)*mark(abs(every(p.x-3.5,1.6)),.20,px)*step(3.7,p.y)*2.; return m; }
  if(p.x>dWay.x-.25&&e>.2) return panelLook(p.z+.6,p.y,dWay.x-p.x,8,px);
  if(p.x<2.1&&e>.02){ vec2 g=plates(p.zy,vec2(1.2,.95),px,985); m.color=vec3(.15,.155,.17)*(1.+.4*g.x)*(1.-.6*g.y); m.shine=COOL*mark(max(abs(abs(p.z)-1.62)-.05,abs(p.y-1.6)-.9),.02,px)*2.; return m; }
  return panelLook(p.x,p.y,e,p.z>0.?5:6,px); }
vec3 lightAt(vec3 p,vec3 n,bool s){
  if(p.x<1.9||(p.x<2.05&&abs(p.z)<1.3)) return liftLight(p,n); if(abs(p.z)>2.42){ float k=slot(p); vec3 q=inDoor(p,k); return doorLight(q,p.z>0.?vec3(-n.z,n.y,-n.x):vec3(n.z,n.y,n.x)); }
  float a=s?open(p,n):.8, x=every(p.x-3.5,1.6); vec3 q=p+n*(.03+gNear), v=vec3(-x,3.8-p.y,-p.z*.6); float d=length(v); v/=max(d,.1); gTo=v; gLit=COOL*.9; float sh=s?shade(q,v,min(d-.35,2.4),5.):1.;
  vec3 L=COOL*a*(.13+.05*n.y)+COOL*.62*max(dot(n,v),0.)*sh*3./(d*.55+2.2);
  float u=every(p.x-.6,4.8), e=2.4-abs(p.z), y=p.y-clamp(p.y,.7,3.2), g=p.z>0.?1.:-1.; vec3 w=vec3(-u,-y,e*g); float d2=dot(w,w); L+=COOL*.55*a*max(.30+.7*dot(n,w)/sqrt(max(d2,.01)),0.)/(.7+d2*.7); w.z=-(2.4+abs(p.z))*g; d2=dot(w,w); return L+COOL*.5*a*max(dot(n,w)/sqrt(d2),0.)/(1.+d2*.25); }
vec4 air(vec3 e){ return vec4(COOL*.05,400.); }
)";

inline constexpr const char* kCouncilLook=R"(
float turnOf(vec3 p,out float e){ float x=p.x-10.5, ex=8.-abs(x), ez=8.-abs(p.z), ed=8.-(abs(x)+abs(p.z))*.7071068; e=min(ex,min(ez,ed)); return (ed<=e?(abs(x)-abs(p.z))*.7071068:ez<ex?x:p.z)+.6; }
Look lookAt(vec3 p,vec3 n,float px){
  Look m=steel(vec3(.13,.135,.15)); if(doorLook(p,n,px,dRoom.x,m)) return m; m=steel(vec3(.13,.135,.15)); m.gloss=0.; float x=p.x-10.5, r=length(vec2(x,p.z)), e; if(p.x<2.7&&hole(p.z,p.y)<.32){ m.color=vec3(.155,.16,.175); if(n.y>.7) m.color=vec3(.03); return m; }
  if(p.y>.55&&p.y<.9&&r<3.){ m.color=vec3(.007); m.gloss=1.35; m.sheen=.45; m.sharp=220.; if(n.y>.7) m.shine=COOL*mark(abs(r-2.72),.010,px)*.35+vec3(.6,.8,1.)*mark(abs(r-.72),.05,px)*.5; return m; }
  if(r<1.3&&p.y<.7){ m.color=vec3(.05); return m; } if(p.y>.03&&p.y<1.9&&r<4.9){ m.color=vec3(.036,.037,.041); m.sheen=.55; m.sharp=30.; if(p.y<.36) m.color=vec3(.16); return m; }
  if(n.y>.7&&p.y<.1){ m.color=vec3(.014,.015,.018); m.gloss=1.1; m.sharp=160.; m.shine=COOL*mark(abs(r-4.9),.02,px)*.6; return m; }
  if(p.y>4.&&r<3.3){ m.color=vec3(.09); if(n.y<-.7&&p.y<4.2) m.shine=vec3(.92,.97,1.)*mark(abs(r-2.7)-.30,.02,px)*3.4; return m; } if(n.y<-.7){ m.color=vec3(.075); return m; }
  float u=turnOf(p,e); if(e<.18) cladLook(m,u,p.y,5.,px); return m; }
vec3 lightAt(vec3 p,vec3 n,bool s){
  gKeep=0.; gLit=vec3(0.); if(p.x<2.3) return doorLight(p,n); float a=s?open(p,n):.75, x=p.x-10.5, z=abs(p.z); vec2 o_=vec2(x,p.z); float r=length(o_), e; vec2 w=r>.05?o_/r:vec2(0.,1.); vec3 L=COOL*a*a*(.10+.04*n.y);
  for(int i=ZERO;i<2;i++){ vec2 g=i==0?w:-w; L+=lampAt(p,n,vec3(10.5+g.x*2.7,4.0,g.y*2.7),vec3(1.9,1.98,2.08)*(i==0?1.:.8),7.,s,5.); }
  float u=turnOf(p,e); vec3 v=e==8.-abs(x)?vec3(-sign(x),0.,0.):e==8.-z?vec3(0.,0.,-sign(p.z)):normalize(vec3(-sign(x),0.,-sign(p.z))); return L+cladLight(n,v,u,e,a); }
vec4 air(vec3 e){ return vec4(COOL*.03,300.); }
)";

inline constexpr const char* kComputersLook=R"(
Look lookAt(vec3 p,vec3 n,float px){
  Look m=steel(vec3(.1)); if(doorLook(p,n,px,dRoom.x,m)) return m; vec3 a=abs(n); float z=abs(p.z), zz=abs(z-3.3), r=length(vec2(p.x-9.7,p.z));
  if(z>2.6&&z<4.&&p.x>3.7&&p.x<15.7&&p.y>.02&&p.y<2.78){ m=steel(vec3(.075,.08,.09)); m.gloss=.1; float x=every(p.x-4.9,2.4); if(a.z>.6&&zz>.42&&zz<.52&&abs(x)<.94){ vec2 g=vec2(every(p.x-4.9-.25,.5),every(p.y-.40,.40)); float in_=max(abs(g.x)-.215,abs(g.y)-.155); if(in_<.004){ int i=int(floor((p.x-4.9)/.5)), j=int(floor(p.y/.4+.5)); float h=dLuck(i,j,p.z>0.?201:202); m.color=vec3(.02);
      vec2 f=vec2(p.x,p.y)/vec2(.045,.05), c=floor(f); f=abs(f-c-.5); float l=dLuck(int(c.x),int(c.y),203), on=step(.45,l)*step(.25,fract(l*13.+dSize.z*(.15+.5*h))); vec3 t=h>.86?vec3(1.,.18,.07):h>.62?vec3(1.,.62,.2):h>.4?vec3(.3,1.,.6):vec3(.5,.78,1.); if(h>.14) m.shine=t*on*mark(max(f.x*.045,f.y*.05),.013,px)*1.1; } }
    if(p.y<.15) m.color=vec3(.03); return m; }
  if(r<.75){ m=steel(vec3(.12)); if(r<.56&&p.y>.9&&p.y<3.1){ float t=atan(p.z,p.x-9.7)*4., w=haze2(vec2(t,p.y*2.-dSize.z*1.3),205); m.color=vec3(.02); m.shine=BLUE*(.30+1.9*w*w); } return m; }
  if(p.x>15.8&&p.x<16.8&&z<2.45&&p.y<1.2&&p.y>.02){ m=steel(vec3(.09)); if(n.y>.6) m.shine=lamps(p.zx,px,206); return m; }
  if(p.x>14.8&&p.x<15.8&&p.y<1.45&&p.y>.02&&z<3.){ m=steel(vec3(.04)); m.sheen=.4; return m; }
  if(p.x>17.7&&z<3.35&&abs(p.y-2.45)<1.){ m=steel(vec3(.02)); float w=max(z-3.18,abs(p.y-2.45)-.84); if(w<0.&&a.x>.6){ m.color=vec3(.004); m.gloss=.25; vec2 q=vec2(p.z,p.y-2.45); float g=mark(min(abs(every(q.x,.4)),abs(every(q.y,.4))),.004,px); vec2 f=vec2(q.x*9.,q.y*7.), i=floor(f); f=abs(f-i-.5); m.shine=vec3(.004,.012,.02)+BLUE*.10*g; if(abs(q.x)>1.4) m.shine+=vec3(.45,.8,1.)*.7*step(.5,dLuck(int(i.x),int(i.y)+int(floor(dSize.z*.9+i.x*.3)),207))*mark(max(f.x/9.,f.y/7.),.034,px); else { float y=.45*sin(q.x*4.+dSize.z*.7)*cos(q.x*1.7-dSize.z*.3); m.shine+=AMBER*mark(abs(q.y-y)*.7,.012,px)*1.4; } } return m; }
  return chamberLook(p,n,px,18.,6.,4.2,BLUE); }
vec3 lightAt(vec3 p,vec3 n,bool s){ gKeep=0.; gLit=vec3(0.); vec3 L=chamberLight(p,n,s,18.,6.,4.2,vec3(.70,.86,1.),.62); vec3 v=vec3(9.7-p.x,0.,-p.z); float d=max(length(v)-.5,.1); return L+BLUE*.55*max(.2+.8*dot(n,normalize(v)),0.)/(.5+d*d*.35)*step(.8,p.y+1.)*(p.x<1.9?0.:1.); }
vec4 air(vec3 e){ return vec4(BLUE*.04,220.); }
)";

inline constexpr const char* kCellsLook=R"(
const vec3 PALE=vec3(1.,.93,.82);
Look lookAt(vec3 p,vec3 n,float px){
  Look m=steel(vec3(.1)); if(doorLook(p,n,px,dRoom.x,m)) return m; m=steel(vec3(.12)); m.gloss=0.; m.sheen=.12; m.sharp=30.; vec3 a=abs(n); vec2 q=flat_(p,n); float z=abs(p.z), y=p.y+.9;
  if(p.x<3.0&&hole(p.z,p.y)<.3){ if(n.y>.7) m.color=vec3(.03); return m; }
  if(p.z<-2.55&&p.x<15.&&p.x>11.5){ m.color=vec3(.50,.51,.52)*(1.+.12*worn(q,px,151)); m.sheen=.25; if(n.y>.7&&y<1.3){ m.color=vec3(.05); m.gloss=.5; return m; } if(n.y<-.7&&y>3.5){ m.shine=COOL*mark(abs(length(vec2(p.x-13.2,p.z+4.3))-.55),.07,px)*2.; return m; }
    if(y<1.8&&p.z<-4.9){ m.color=vec3(.035); m.sheen=.5; return m; } if(a.y<.5){ vec2 b=(q-vec2(0.,.34))/vec2(.62,.615), f=(fract(b)-.5)*.62; float w=max(abs(f.x),abs(f.y)); if(abs(w-.20)<.022) m.bend=(abs(f.x)>abs(f.y)?vec2(sign(f.x),0.):vec2(0.,sign(f.y)))*.9; m.color*=1.-.45*mark(abs(w-.225),.012,px)-.10*step(w,.2); } return m; }
  float ex=p.x-cell(p.x), e=abs(ex); vec2 k=plates(vec2(p.x,y),vec2(1.2,.6),px,161); m.color=vec3(.115,.115,.12)*(1.+.5*k.x)*(1.-.6*k.y);
  if(n.y>.7){ if(p.y<.1){ vec2 g=abs(vec2(every(p.x,.10),every(p.z,.30))); float bar=max(mark(.05-g.x,.016,px),mark(.15-g.y,.022,px)), far_=smoothstep(.02,.12,px); bar=mix(bar,.45,far_); m.color=vec3(.05); m.gloss=.25*bar; m.shine=PALE*(1.-bar)*(.55+.55*exp(-ex*ex*1.2))*smoothstep(1.32,1.05,z)*1.25; return m; } m.color=vec3(.10); return m; }
  if(n.y<-.7&&y>3.8){ m.shine=PALE*mark(max(abs(e-1.62)-.03,z-.7),.02,px)*.8; m.color*=.7; return m; }
  if(z>1.95||(e<.64&&z>1.5&&a.z<.5)){ bool door=a.z>.6&&z>2.2; m.color=vec3(.16,.155,.15)*(1.+.35*worn(vec2(p.x+p.z,y)*2.,px*2.,163))*(1.-.4*runs(p.xy,164)); if(door){ float v=y-1.24; m.color*=1.-.6*mark(abs(every(v,.30)),.014,px); m.color*=1.-.7*mark(max(abs(e)-.20,abs(v-1.38)-.055),.012,px); m.shine=RED*mark(max(abs(e-.44)-.035,abs(v-.95)-.05),.01,px)*1.4; } else if(n.y<-.5) m.shine=RED*mark(max(e-.30,abs(z-2.05)-.06),.02,px)*2.2; return m; }
  dress(m,vec2(p.x,y),vec2(1.2,.6),px,165,.8); m.color*=1.+.4*worn(p.xy*2.,px*2.,166); if(a.z>.4){ vec2 b=vec2((e-1.02)*7.,(y-2.55)*7.), i=floor(b+.5), f=abs(b-i); float h=dLuck(int(floor(p.x/3.6))*9+int(i.x),int(i.y)+(p.z>0.?20:0),167); if(abs(i.x)<1.5&&abs(i.y)<2.5&&h>.4) m.shine=(h>.9?RED:PALE)*mark(max(f.x,f.y)/7.,.035,px)*.8; }
  if(p.x>22.){ m.color=vec3(.12)*(1.+k.x*.5); m.shine=PALE*mark(max(abs(z-.8)-.05,abs(y-2.4)-1.),.02,px)*1.4; } return m; }
vec3 lightAt(vec3 p,vec3 n,bool s){
  gKeep=0.; gLit=vec3(0.); if(p.x<2.3) return doorLight(p,n); float a=s?open(p,n):.75, z=abs(p.z); if(p.z<-2.5) return COOL*a*a*(.42+.12*n.y)+lampAt(p,n,vec3(13.2,2.7,-4.3),vec3(1.3),3.5,s,5.);
  float ex=p.x-cell(p.x); vec3 L=PALE*a*(.10+.035*n.y), v=vec3(-ex*.6,-p.y-.25,-p.z*.9); float d=length(v); v/=d; float c=max(dot(n,v)*.75+.25,0.); L+=PALE*a*c*1.25/(1.+d*d*.55); gTo=v; gLit=PALE*.9/(1.+d*d*.4);
  vec3 w=vec3(-ex,2.38-p.y,(z>1.9?2.05:1.95)-z); w.z*=sign(p.z); float r=dot(w,w); return L+RED*a*.55*max(dot(n,w/sqrt(r+.001))*.7+.3,0.)/(1.+9.*r); }
vec4 air(vec3 e){ return vec4(PALE*.05,120.); }
)";

inline constexpr const char* kMedicalLook=R"(
Look lookAt(vec3 p,vec3 n,float px){
  Look m=steel(vec3(.1)); if(doorLook(p,n,px,dRoom.x,m)) return m; vec3 a=abs(n); float z=abs(p.z), r=length(vec2(p.x-12.5,p.z)), x=p.x-5.-3.*clamp(floor((p.x-5.)/3.+.5),0.,2.);
  if(r<1.08&&p.y>.01){ m=steel(vec3(.45,.47,.49)); if(r<.80&&p.y>.42&&p.y<2.75){ float t=atan(p.z,p.x-12.5), w=haze2(vec2(t*3.,p.y*1.5-dSize.z*.5),301); vec2 g=vec2(t*7.,p.y*5.-dSize.z*1.1), i=floor(g); g=(g-i-.5); float b=dLuck(int(i.x),int(i.y),302); m.color=vec3(.03,.08,.09); m.gloss=.7; m.shine=vec3(.22,.80,.92)*(.22+.55*w+.9*step(.72,b)*smoothstep(.30*b,.0,length(g)))*(.75+.25*max(-n.x,0.)); } else if(a.y<.5) m.shine=vec3(.3,.9,1.)*mark(min(abs(p.y-.36),abs(p.y-2.81)),.012,px); return m; }
  if(z>2.4&&z<4.75&&abs(x)<1.&&p.y<2.&&p.y>.02&&p.x>3.9){ m=steel(vec3(.50,.52,.54)); if(p.y>.78&&p.y<1.01&&abs(x)<.42){ m.color=p.z*p.z>17.8&&abs(p.y-.93)<.08?vec3(.72):vec3(.30,.40,.46); m.sheen=.05; m.gloss=0.; return m; } float y=max(p.y-.95,0.), q=length(vec2(x,y)); if(abs(z-3.37)<.18&&q>.7){ if(q<.76) m.shine=vec3(.35,.9,1.)*mark(abs(z-3.37),.03,px)*2.; } return m; }
  if(z<.4&&abs(p.x-8.)<.8&&p.y<.95&&p.y>.02){ m=steel(vec3(.42,.44,.46)); if(n.y>.7){ vec2 g=vec2(every(p.x,.3),every(p.z,.24)); m.color*=1.-.5*mark(abs(max(abs(g.x)-.09,abs(g.y)-.07)),.008,px)*step(.4,dLuck(int(floor(p.x/.3+.5)),int(floor(p.z/.24+.5)),303)); } return m; }
  if(p.x>13.2&&z>1.7&&z<2.9&&p.y<2.){ m=steel(vec3(.40,.42,.44)); if(a.x>.6){ vec2 g=vec2(every(z-2.3,.55),every(p.y-.33,.65)); m.color*=1.-.7*mark(abs(max(abs(g.x)-.25,abs(g.y)-.30)),.010,px); m.shine=vec3(.3,1.,.7)*mark(max(abs(g.x)-.04,abs(g.y-.2)-.012),.005,px); } return m; }
  m=chamberLook(p,n,px,14.,5.,3.4,vec3(.92,1.,1.)); if(n.y>.8&&p.y<.05){ m.color=vec3(.16,.17,.18); m.gloss=.6; } else m.color*=1.9;
  if(a.z>.6&&5.-z<.2&&p.x>3.6&&p.x<12.2){ vec2 q=vec2(x,p.y-1.85); float w=max(abs(q.x)-.46,abs(q.y)-.30); if(w<.05){ m=steel(vec3(.05)); if(w<0.){ int s=int(floor(p.x/3.))+(p.z>0.?9:0); float t=q.x*9.+dSize.z*2.2+float(s)*2., b=fract(t*.159), v=.02*sin(t*3.)+.17*exp(-sq((b-.5)*26.))-.07*exp(-sq((b-.57)*30.)); m.color=vec3(.004); m.shine=vec3(.003,.016,.018)+vec3(.25,1.,.65)*mark(abs(q.y-.08-v)*.5,.008,px)*1.3+vec3(.4,.75,1.)*mark(abs(q.y+.16-.03*sin(t*1.3)),.008,px)*.8; } } } return m; }
vec3 lightAt(vec3 p,vec3 n,bool s){ gKeep=0.; gLit=vec3(0.); vec3 L=chamberLight(p,n,s,14.,5.,3.4,vec3(.92,1.,1.),1.05); vec3 v=vec3(12.5-p.x,0.,-p.z); float d=max(length(v)-.75,.1); return L+vec3(.2,.75,.9)*.6*max(.25+.75*dot(n,normalize(v)),0.)/(.6+d*d*.8)*step(2.,p.x); }
vec4 air(vec3 e){ return vec4(vec3(.05,.06,.062),260.); }
)";

inline constexpr const char* kCabinLook=R"(
Look lookAt(vec3 p,vec3 n,float px){
  Look m=steel(vec3(.1)); if(doorLook(p,n,px,dRoom.x,m)) return m; vec3 a=abs(n);
  if(p.z>2.2&&p.x>4.6&&p.x<7.5&&p.y>.02&&p.y<2.6){ m=steel(vec3(.10,.105,.115)); if(p.y>.375&&p.y<.72&&abs(p.x-6.1)<1.1&&p.z>2.38){ m.color=p.y>.56&&p.x>6.7?vec3(.46,.46,.45):vec3(.085,.10,.125); if(n.y>.6&&p.x<6.7) m.color=mix(m.color,vec3(.33,.34,.35),mark(abs(p.x-5.25),.10,px)); m.sheen=.03; m.gloss=0.; return m; } if(p.y>2.3&&n.y<-.6) m.shine=WARM*mark(max(abs(p.x-6.1)-.9,abs(p.z-2.8)-.03),.01,px)*2.; if(p.y<.4&&a.z>.6) m.color*=1.-.7*mark(abs(abs(p.x-6.1)-.02)-.0,.010,px); return m; }
  if(p.z<-2.7&&p.x>2.6&&p.x<5.2&&p.y<2.35&&p.y>.02){ m=steel(vec3(.15,.155,.17)); float u=every(p.x-4.3,.8); if(a.z>.6&&abs(u)<.37){ m.color*=1.-.8*mark(max(abs(u-.27)-.012,abs(p.y-1.2)-.12),.004,px); m.color*=1.-.55*mark(max(abs(abs(every(p.y-2.0,.05))),abs(u)-.2),.008,px)*step(1.85,p.y)*step(p.y,2.1); m.shine=vec3(.3,.9,1.)*mark(max(abs(u-.27)-.012,abs(p.y-1.42)-.006),.003,px); } else if(a.z>.6) m.color=vec3(.03); return m; }
  if(p.x>6.4&&abs(p.z+.7)<1.3&&p.y<1.7&&p.y>.02){ m=steel(vec3(.11,.115,.125)); if(p.x<7.4){ m.color=vec3(.045); m.gloss=0.; m.sheen=.4; return m; } if(p.y>.95&&a.x>.6){ vec2 q=vec2(p.z+.7,p.y-1.32); float w=max(abs(q.x)-.57,abs(q.y)-.29); if(w<0.){ m.color=vec3(.004); m.gloss=.3; vec2 f=vec2(q.x*22.,q.y*15.), i=floor(f); f=abs(f-i-.5); float l=length(q-vec2(-.30,0.)); m.shine=vec3(.004,.010,.016)+vec3(.45,.75,1.)*(q.x>-.02?step(.42,dLuck(int(i.x),int(i.y),401))*step(i.x*.05,.45-.2*dLuck(int(i.y),3,402))*mark(max(f.x/22.,f.y/15.),.014,px)*.7:mark(abs(l-.20),.006,px)+.5*mark(abs(abs(q.y)-.05),.004,px)*step(l,.2)); } } else if(p.y>.70&&n.y>.7){ m.gloss=.4; vec2 g=abs(vec2(p.x-7.62,p.z+.7)); if(max(g.x-.07,g.y-.26)<0.) m.shine=keys(p.zx*1.6,px*1.6,403)*.5; } return m; }
  if(length(p.xz-vec2(4.3,2.1))<.45&&p.y<.5&&p.y>.02){ m=steel(vec3(.05)); m.gloss=.8; return m; }
  m=chamberLook(p,n,px,8.2,3.5,2.9,WARM); if(n.y>.8&&p.y<.05){ float w=max(abs(p.x-5.)-1.9,abs(p.z-.6)-1.25); m.shine*=.4; if(w<0.){ m.color=mix(vec3(.10,.035,.032),vec3(.16),mark(abs(w+.12),.02,px))*(1.+.4*worn(p.xz*6.,px*6.,404)); m.gloss=0.; m.bend=vec2(0.); m.sheen=0.; } } return m; }
vec3 lightAt(vec3 p,vec3 n,bool s){ gKeep=0.; gLit=vec3(0.); return chamberLight(p,n,s,8.2,3.5,2.9,vec3(1.,.95,.86),.72)+(p.x>4.5&&p.z>1.5?lampAt(p,n,vec3(6.1,2.25,2.8),WARM*.8,.8,false,5.):vec3(0.)); }
vec4 air(vec3 e){ return vec4(WARM*.035,260.); }
)";

inline constexpr const char* kArmouryLook=R"(
Look lookAt(vec3 p,vec3 n,float px){
  Look m=steel(vec3(.1)); if(doorLook(p,n,px,dRoom.x,m)) return m; vec3 a=abs(n); float z=abs(p.z), e=4.5-z;
  if(e<.80&&p.x>2.95&&p.x<11.35&&p.y<2.55&&p.y>.02){ float u=every(p.x-.17,.34); m=steel(vec3(.10,.105,.115)); bool gun=abs(u)<.045&&e>.28&&e<.72&&p.y>.37&&p.y<1.95&&abs(p.y-1.62)>.04;
    if(gun){ m.color=vec3(.022,.023,.026); m.sheen=.6; m.sharp=60.; if(p.y>1.45&&p.y<1.8) m.color*=1.-.6*mark(abs(every(p.y,.05)),.008,px); m.shine=RED*mark(max(abs(p.y-1.18)-.008,e-9.),.004,px)*step(.55,dLuck(int(floor(p.x/.34)),p.z>0.?1:0,501))*.8; return m; }
    if(e<.26){ m.color=vec3(.055); return m; } if(p.y<.36){ m.color=vec3(.16); if(a.z>.6) m.shine=AMBER*mark(abs(p.y-.28),.008,px)*.9; } if(p.y>2.34&&n.y<-.6) m.shine=COOL*mark(abs(e-.5),.03,px)*2.6; return m; }
  if(z<.7&&abs(p.x-7.)<1.8&&p.y<1.2&&p.y>.02){ m=steel(vec3(.13,.135,.145)); if(p.y>.952&&(p.x<6.95||p.x>7.4)){ m.color=p.x<7.?vec3(.17,.18,.15):vec3(.05); m.color*=1.-.7*mark(abs(p.y-1.05),.006,px); m.shine=(p.x<7.?AMBER:BLUE)*mark(max(abs(p.x-(p.x<7.?6.3:7.75))-.03,abs(p.y-1.0)-.008),.003,px); } else if(p.y>.94){ m.color=vec3(.05,.052,.055)*(1.+.5*worn(p.xz*3.,px*3.,502)); m.gloss=.3; } else if(a.z>.6){ vec2 g=vec2(every(p.x-7.,.62),every(p.y-.44,.38)); m.color*=1.-.7*mark(abs(max(abs(g.x)-.28,abs(g.y)-.16)),.008,px); m.color*=1.-.6*mark(max(abs(g.x)-.08,abs(g.y-.09)),.010,px); } return m; }
  if(p.x>11.3&&z<2.7&&p.y<2.1&&p.y>.02){ m=steel(vec3(.09)); vec2 g=vec2(every(p.z,.9),every(p.y-.42,.62)); if(abs(g.x)<.375&&g.y>-.21&&g.y<.205&&p.x<11.9){ float h=dLuck(int(floor(p.z/.9+.5)),int(floor(p.y/.62)),503); m.color=h>.66?vec3(.15,.16,.12):h>.33?vec3(.18,.185,.195):vec3(.055); if(a.x>.6){ m.color*=1.-.6*mark(abs(g.y-.06),.007,px); m.color*=1.-.5*mark(abs(abs(g.x)-.25)-.02,.006,px); vec2 b=vec2((g.x+.12)*40.,(g.y+.07)*30.), i=floor(b); if(abs(g.x)<.12&&abs(g.y+.07)<.05) m.color=mix(vec3(.55),m.color,step(.5,dLuck(int(i.x),int(i.y),504))); } } return m; }
  m=chamberLook(p,n,px,12.,4.5,3.4,COOL); if(n.y>.8&&p.y<.05) m.color=mix(m.color,hazard((p.x+p.z)*1.6),mark(abs(e-1.05),.05,px)*step(2.9,p.x)*step(p.x,11.4)); return m; }
vec3 lightAt(vec3 p,vec3 n,bool s){ gKeep=0.; gLit=vec3(0.); vec3 L=chamberLight(p,n,s,12.,4.5,3.4,COOL,.85); float e=4.5-abs(p.z); if(e<1.6&&p.x>2.6) { vec3 v=vec3(0.,2.36-p.y,(e-.62)*sign(p.z)); float d=length(v); L+=COOL*.7*max(.25+.75*dot(n,v/max(d,.05)),0.)/(1.+1.4*d*d); } return L; }
vec4 air(vec3 e){ return vec4(COOL*.035,260.); }
)";

inline constexpr const char* kPostLook=R"(
// Screens: columns of figures, a round chart, bars. q: metres from the middle; r: half its size.
vec3 screenAt(vec2 q,vec2 r,float px,int s){ float h=dLuck(s,3,601), w=max(abs(q.x)-r.x,abs(q.y)-r.y); if(w>0.) return vec3(0.); vec3 t=h>.8?RED:h>.52?AMBER:h>.25?vec3(.3,1.,.7):vec3(.45,.78,1.), c=t*.012+t*.05*mark(min(abs(every(q.x,r.x*.4)),abs(every(q.y,r.x*.4))),.003,px); float k=dLuck(s,5,602);
  if(k>.66){ float l=length(q)/r.y, a=atan(q.y,q.x); c+=t*(mark(abs(l-.8)*r.y,.008,px)+.6*mark(abs(l-.45)*r.y,.005,px)+.5*pow(fract(a*.159-dSize.z*.15),6.)*step(l,.8)); vec2 g=q/r.y*4., i=floor(g); g-=i+.5; c+=t*1.3*step(.80,dLuck(int(i.x),int(i.y),s+603))*mark(length(g)*r.y*.25,.014,px)*step(l,.75); }
  else if(k>.33){ vec2 f=vec2(q.x/r.x*14.,q.y/r.y*9.), i=floor(f); f=abs(f-i-.5); c+=t*.9*step(.45,dLuck(int(i.x),int(i.y)+int(floor(dSize.z*.7)),s+604))*step(f.x,.36)*step(f.y,.28)*step(abs(i.x+.5),12.)*mix(1.,.5,smoothstep(.01,.05,px)); }
  else { float i=floor(q.x/r.x*8.), v=dLuck(int(i),2,s+605)*(.7+.3*sin(dSize.z*(.5+i*.07)+i)); c+=t*.8*step(abs(fract(q.x/r.x*8.)-.5),.34)*step((q.y/r.y+1.)*.5,v*.9+.05); } return c; }
Look lookAt(vec3 p,vec3 n,float px){
  Look m=steel(vec3(.1)); if(doorLook(p,n,px,dRoom.x,m)) return m; vec3 a=abs(n); float z=abs(p.z);
  if(p.x>4.3&&p.x<7.5&&z<2.&&p.y<1.45&&p.y>.02){ m=steel(vec3(.11,.115,.125)); if(p.x>5.4&&z<.5&&p.x<6.6){ m.color=vec3(.04); m.gloss=0.; m.sheen=.4; return m; } if(n.y>.7&&p.y<1.1&&p.y>1.) m.shine=lamps(p.xz,px,611)*.9; else if(p.y>1.05&&n.x>.6) m.shine=screenAt(vec2(every(p.z,.85),p.y-1.21),vec2(.34,.15),px,int(floor(p.z/.85+.5))+20); return m; }
  if(z>3.6&&p.x>3.1&&p.x<8.5&&p.y<2.45&&p.y>.02){ if(p.y>1.42&&5.5-z<.13&&a.z>.6){ float u=every(p.x-5.8,1.3), w=max(abs(u)-.56,abs(p.y-1.92)-.48); if(w<.01){ m=steel(vec3(.02)); m.gloss=.25; m.shine=screenAt(vec2(u,p.y-1.92),vec2(.50,.42),px,int(floor((p.x-5.8)/1.3+.5))+(p.z>0.?40:50)); return m; } } if(z<4.6){ m=steel(vec3(.04)); m.gloss=0.; m.sheen=.4; return m; } if(p.y<1.22&&z>4.68){ m=steel(vec3(.10,.105,.115)); if(n.y>.5) m.shine=lamps(vec2(p.x,z),px,612); return m; } }
  if(p.x>8.75&&z<3.15&&abs(p.y-2.05)<.8&&a.x>.6){ float u=every(p.z,2.1); if(abs(u)<.97){ m=steel(vec3(.02)); m.gloss=.25; m.shine=screenAt(vec2(u,p.y-2.05),vec2(.90,.72),px,int(floor(p.z/2.1+.5))+int(dRoom.y)*7+30)*1.2; return m; } }
  return chamberLook(p,n,px,9.,5.5,3.6,COOL); }
vec3 lightAt(vec3 p,vec3 n,bool s){ gKeep=0.; gLit=vec3(0.); vec3 L=chamberLight(p,n,s,9.,5.5,3.6,COOL,.55); if(p.x>2.){ vec3 v=vec3(8.7-p.x,2.05-p.y,clamp(p.z,-2.5,2.5)-p.z); float d=dot(v,v); L+=vec3(.40,.72,.85)*.35*max(.2+.8*dot(n,v/sqrt(max(d,.01))),0.)/(1.+d*.25); } return L; }
vec4 air(vec3 e){ return vec4(COOL*.03,260.); }
)";
} // namespace genesis::world::ship
