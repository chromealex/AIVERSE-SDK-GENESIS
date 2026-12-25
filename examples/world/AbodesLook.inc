    // The shaders of Abodes.h. cMore: a pixel at a metre, share of lit windows, seconds, a storey; cRight.w, cAhead.w, cUp.w: the shape of openings, a window against its bay, the size of the people; cHue: leaves, height of the form; cOne: place, size; cTwo: turn, seed, how far down the foundation goes; cThree.x: below 1 so much of it is built, above 2 it falls to ruin.
    static constexpr const char* kBlock=R"(
layout(std140) uniform U0 { vec4 cRight, cAhead, cUp, cAt, cSoil, cMore, cHue, cGlow; mat4 cClip; vec4 cOne[80], cTwo[80], cThree[80]; };
)";
    static constexpr const char* kCast=R"(
layout(location=0) in vec3 a_at; layout(location=1) in vec4 a_n; layout(location=2) in vec4 a_c; layout(location=3) in vec2 a_uv; layout(location=4) in vec4 a_l; out vec3 v_own; flat out vec3 v_state;
void main(){ vec4 o=cOne[gl_InstanceID], t=cTwo[gl_InstanceID]; vec3 p=a_at; if(p.z<0.) p.z*=t.w; p*=o.w; v_own=p; v_state=vec3(cThree[gl_InstanceID].x,t.z,a_n.w+a_uv.x*0.+a_c.x*0.+a_l.x*0.); p=vec3(p.x*t.x-p.y*t.y,p.x*t.y+p.y*t.x,p.z)+o.xyz; gl_Position=cClip*vec4(cAt.xyz+cRight.xyz*p.x+cAhead.xyz*p.y+cUp.xyz*p.z,1.); }
)";
    static constexpr const char* kCastCut=R"(
in vec3 v_own; flat in vec3 v_state;
void main(){ if(v_state.z>19.5&&v_state.z<20.5) discard; if(v_state.x<.999&&v_own.z>v_state.x*cHue.w) discard; if(v_state.x>1.5&&v_own.z>cHue.w*(1.05-(v_state.x-2.)*.8)+.5*sin(v_own.x*2.1+v_state.y)*sin(v_own.y*1.7)) discard; }
)";
    static constexpr const char* kVertex=R"(
layout(location=0) in vec3 a_at; layout(location=1) in vec4 a_n; layout(location=2) in vec4 a_c; layout(location=3) in vec2 a_uv; layout(location=4) in vec4 a_l;
out vec3 v_pos; out vec3 v_n; out vec3 v_own; out vec3 v_haze; out vec3 v_left; out vec3 v_sun; out vec3 v_sky; out vec4 v_c; out vec4 v_l; out vec2 v_uv; flat out vec3 v_stuff; flat out vec2 v_turn;
void main(){ vec4 o=cOne[gl_InstanceID], t=cTwo[gl_InstanceID]; vec3 p=a_at, n=a_n.xyz/127.5-1.; if(p.z<0.) p.z*=t.w; p*=o.w; v_own=p; int s=int(a_n.w+.5);
  if(s==20) p.xy+=.10*max(p.z,0.)*vec2(sin(cMore.z*5.+p.z*4.),cos(cMore.z*4.3+p.z*3.)); if(s==23||s==24||s==29) p.x+=.05*max(p.z,0.)*sin(cMore.z*1.7+o.x*.4+o.y*.3+p.z);
  p=vec3(p.x*t.x-p.y*t.y,p.x*t.y+p.y*t.x,p.z)+o.xyz; n=vec3(n.x*t.x-n.y*t.y,n.x*t.y+n.y*t.x,n.z); vec3 w=cAt.xyz+cRight.xyz*p.x+cAhead.xyz*p.y+cUp.xyz*p.z, up=normalize(cAt.xyz*cAt.w+aEye.xyz); float mu=dot(up,aTo.xyz);
#ifdef SUNS
  airUp=up;
#endif
  v_pos=w; v_n=normalize(cRight.xyz*n.x+cAhead.xyz*n.y+cUp.xyz*n.z); v_c=vec4(a_c.rgb*a_c.rgb,a_c.a); v_l=a_l; v_uv=a_uv*(s==17?1.:o.w); v_stuff=vec3(a_n.w,t.z,cThree[gl_InstanceID].x); v_turn=t.xy;
  v_sun=airSun(max(length(w*cAt.w+aEye.xyz),aSize.x),mu)*.31830989; v_sky=airSky(mu)*.31830989; airThrough(normalize(w),length(w)*cAt.w,v_haze,v_left); gl_Position=u_viewProj*vec4(place(w),1.); }
)";
    static constexpr const char* kGrain=R"(
float dice(vec3 i){ i=mod(i,289.); return fract(sin(dot(i,vec3(127.1,311.7,74.7)))*4375.8547); }
float speck(vec3 p){ vec3 i=floor(p), f=p-i; f=f*f*(3.-2.*f); return mix(mix(mix(dice(i),dice(i+vec3(1,0,0)),f.x),mix(dice(i+vec3(0,1,0)),dice(i+vec3(1,1,0)),f.x),f.y),mix(mix(dice(i+vec3(0,0,1)),dice(i+vec3(1,0,1)),f.x),mix(dice(i+vec3(0,1,1)),dice(i+vec3(1,1,1)),f.x),f.y),f.z); }
float many(vec3 p){ return speck(p)*.55+speck(p*2.13+7.)*.28+speck(p*4.7+3.)*.17; }
// Stones that nobody cut, on a plane: x how far to the seam, y the stone's own number.
vec2 cobbles(vec2 p){ vec2 c=floor(p); float a=9., b=9., n=0.; for(int i=-1;i<2;i++) for(int j=-1;j<2;j++){ vec2 g=c+vec2(i,j), q=g+.5+.38*(vec2(dice(vec3(g,1.)),dice(vec3(g,2.)))*2.-1.)-p; float d=dot(q,q); if(d<a){ b=a; a=d; n=dice(vec3(g,3.)); } else b=min(b,d); } return vec2(sqrt(b)-sqrt(a),n); }
)";
    // Stuffs of AbodeForm.h: 0 earth, 1 turf, 2 skin, 3 thatch, 4 daub, 5 log, 6 plank, 7 mud, 8 brick, 9 rubble, 10 ashlar, 11 tile, 12 shake, 13 snow, 14 iron, 15 sheet, 16 concrete, 17 pane, 18 paint, 19 lamp, 20 fire, 21 dark, 22 facade, 23 leaf, 24 cloth.
    static constexpr const char* kFragment=R"(
in vec3 v_pos; in vec3 v_n; in vec3 v_own; in vec3 v_haze; in vec3 v_left; in vec3 v_sun; in vec3 v_sky; in vec4 v_c; in vec4 v_l; in vec2 v_uv; flat in vec3 v_stuff; flat in vec2 v_turn;
layout(location=0) out vec4 o_color;
float fade(float size,float foot){ return smoothstep(.45,.12,foot/size); }      // 1 while a thing of this size is wider than some pixels
// A course of things laid side by side, each row shifted: x: 0 at the seam .. 1 in the middle, y: number of the piece, z: way through it, up.
vec3 course(vec2 q,vec2 size,float shift){ float r=floor(q.y/size.y), x=q.x/size.x+shift*mod(r,2.); vec2 e=vec2(fract(x),fract(q.y/size.y)); vec2 d=min(e,1.-e)*size; return vec3(min(d.x,d.y),dice(vec3(floor(x),r,3.)),e.y); }
void main(){
  int s=int(v_stuff.x+.5); vec3 up=normalize(cAt.xyz*cAt.w+aEye.xyz), v=-normalize(v_pos), n=normalize(v_n), skew=cross(dFdx(v_pos)*cAt.w*256.,dFdy(v_pos)*cAt.w*256.), face=dot(skew,skew)>1e-24?normalize(skew):n;
  float far=length(v_pos)*cAt.w, foot=far*cMore.x, seed=v_stuff.y; if(foot>.05) face=n; if(dot(face,v)<0.) face=-face; if(dot(n,face)<0.) n=-n; if(s==23) { n=normalize(n*.35+up); face=up; }
  if(v_stuff.z<.999&&v_own.z>v_stuff.z*cHue.w) discard; float old=clamp(v_stuff.z-2.,0.,1.); if(v_stuff.z>1.5&&v_own.z>cHue.w*(1.05-old*.8)+.5*sin(v_own.x*2.1+seed)*sin(v_own.y*1.7)) discard;
  vec3 p=v_own+vec3(seed*3.7,seed*1.3,0.), base=v_c.rgb; vec2 q=v_uv; float rough=mix(.95,.3,v_c.a), metal=0., dirt=v_l.b, a=many(p*.55), b=many(p*3.1), z=v_own.z, lift=dot(n,up), stand=1.-smoothstep(.5,.85,abs(lift)), glow=0., bump=0., mossy=0.; vec3 light=vec3(0.), shine=vec3(0.);
  float runs=speck(vec3(p.xy*5.,p.z*.35))*.6+speck(vec3(p.xy*17.,p.z*.8))*.4, own=fract(seed*.377);
  if(s==3){      // straw or reeds in thick coats: stems run down the slope, each coat ends in a ragged edge with a shadow
    float w=q.y*2.2+.45*many(vec3(q.x*1.9,floor(q.y*2.2),seed)), coat=fract(w), stem=speck(vec3(q.x*46.,q.y*2.4,seed)), fine=speck(vec3(q.x*130.,q.y*5.,seed)); float f1=fade(.03,foot), f2=fade(.4,foot);
    base*=.66+.46*a; base*=mix(1.,.62+.76*stem,f1*.8+.1); base*=mix(1.,.8+.4*fine,fade(.01,foot)); base*=mix(.95,.74+.30*smoothstep(0.,.30,coat),f2); base=mix(base,base*vec3(.62,.64,.62),smoothstep(.45,.75,many(p*.8+4.))*.7); bump=(stem*.018+coat*.03)*f1; rough=.96; mossy=.35; }
  else if(s==5||s==6){ float g=s==5?speck(vec3(q.x*.9,q.y*34.,seed)):speck(vec3(q.x*1.3,q.y*28.,seed)), plank=1.; if(s==6){ float w=.19, k=floor(q.y/w), e=abs(fract(q.y/w)-.5)*w; plank=mix(.8,.62+.42*dice(vec3(k,seed,2.)),fade(.2,foot)); plank*=1.-.6*smoothstep(w*.5-.012,w*.5-.002,e)*fade(.03,foot); } base*=(.62+.62*a)*plank; base*=mix(1.,.62+.76*g,fade(.03,foot)*.8); base=mix(base,vec3(dot(base,vec3(.33)))*vec3(1.05,1.05,1.08),.35*smoothstep(.35,.7,b)); bump=g*.006*fade(.03,foot); rough=.88; mossy=.25; }
  else if(s==4||s==7){      // lime over clay, or bare clay smoothed by hand
    float strokes=speck(vec3(p.xy*2.6,p.z*9.)); base*=.80+.30*a+.10*(b-.5); base*=mix(1.,.93+.14*strokes,fade(.2,foot)); base=mix(base,base*vec3(.60,.50,.42),stand*(.3+.6*dirt)*smoothstep(.52,.78,runs)); base=mix(base,cSoil.rgb*.9,smoothstep(1.,-.1,z+.9*(b-.5))*.45*stand);
    float f=s==4?smoothstep(.66,.70,many(p*.8+31.)+.05*own):0.; base=mix(base,cSoil.rgb*vec3(1.25,1.2,1.1)*(.7+.5*speck(p*vec3(3.,3.,14.))),f*.8); if(s==7) base*=mix(1.,.8+.4*speck(p*vec3(23.,23.,23.)),fade(.05,foot)*.6); float cv=speck(p*1.3+speck(p*7.)*.35)-.5; base*=1.-.4*smoothstep(max(.012,fwidth(cv)),0.,abs(cv))*smoothstep(.02,.004,foot)*smoothstep(.45,.6,a); bump=.012*many(p*2.3)+.004*b-f*.02; rough=.95; }
  else if(s==8){ vec3 c=course(q,vec2(.25,.078),.5); float m=smoothstep(.004,.010,c.x), k=fade(.08,foot); base*=mix(1.,.72+.56*c.y,fade(.2,foot))*(.8+.36*a); base=mix(base,mix(base*.92+.02,vec3(.36,.34,.30),1.-m),k); base=mix(base,base*.55,stand*dirt*smoothstep(.5,.8,runs)*.7); bump=m*.006*k; }
  else if(s==9||s==10){ vec2 w=abs(lift)>.7?p.xy:vec2(q.x,p.z); if(s==9){ vec2 c=cobbles(w*vec2(2.3,3.3)+.25*vec2(speck(vec3(w*1.3,seed)),speck(vec3(w*1.3,seed+5.)))); float m=smoothstep(.03,.15,c.x), k=fade(.3,foot); base*=mix(1.,.66+.62*c.y,k)*(.76+.44*a); base*=mix(.9,mix(.42,1.,m),k); bump=.05*smoothstep(.0,.35,c.x)*k+.006*speck(p*18.)*fade(.05,foot); mossy=.7; } else { vec3 c=course(w,vec2(.82,.40),.5); float m=smoothstep(.006,.018,c.x), k=fade(.3,foot); base*=mix(1.,.82+.32*c.y,k)*(.8+.38*a); base*=mix(.97,mix(.55,1.,m),k); bump=.012*m*k+.003*speck(p*24.)*fade(.04,foot); mossy=.35; } base*=mix(1.,.88+.24*speck(p*31.),fade(.03,foot)); base=mix(base,base*.6,stand*dirt*smoothstep(.5,.8,runs)); }
  else if(s==11){ float r=q.y/.30, x=q.x/.21, k=fade(.2,foot); float cup=abs(fract(x)-.5)*2., piece=dice(vec3(floor(x),floor(r),7.)); base*=(.74+.40*a)*mix(1.,.72+.55*piece,k); base*=mix(.86,(.45+.62*sqrt(max(1.-cup*cup,0.)))*(.62+.42*smoothstep(0.,.25,fract(r))),k); bump=(.05*sqrt(max(1.-cup*cup,0.))+.025*fract(r))*k; rough=.8; mossy=.5; }
  else if(s==12){ vec3 c=course(q,vec2(.24,.27),.5); float k=fade(.2,foot), g=speck(vec3(q.x*40.,q.y*3.,seed)); base*=(.72+.46*a)*mix(1.,.62+.70*c.y,k); base*=mix(.88,(.55+.5*smoothstep(0.,.22,c.z))*mix(.55,1.,smoothstep(.002,.012,c.x)),k)*mix(1.,.8+.4*g,fade(.03,foot)); bump=(c.z*.02+c.y*.012)*k; rough=.88; mossy=.7; }
  else if(s==1){ float g=many(p*4.); vec3 green=mix(cHue.rgb*1.3,vec3(.20,.16,.07),smoothstep(.35,.7,a)); base=mix(green,base,.25)*(.55+.9*g)*(.7+.6*speck(p*vec3(38.,38.,9.))); bump=.05*many(p*6.)*fade(.2,foot)+.02*speck(p*40.)*fade(.04,foot); rough=.98; }
  else if(s==2){ vec3 c=vec3(cobbles(q*vec2(.8,.62)+.35*speck(vec3(q,seed))),0.); float seam=smoothstep(.06,.02,c.x)*fade(.08,foot); base*=(.66+.55*a)*mix(1.,.72+.55*c.y,.8); base=mix(base,base*.45,seam); base*=mix(1.,.85+.3*speck(p*vec3(9.)),fade(.1,foot)); base*=mix(1.,.55,smoothstep(.75,1.,z/max(cHue.w,.1))); bump=.02*many(p*1.5)-seam*.01; rough=.82; }
  else if(s==13){ vec2 w=vec2(q.x,p.z); vec3 c=course(w,vec2(.85,.42),.5); base*=(.90+.12*a)*mix(1.,.90+.12*c.y,fade(.4,foot)); base*=mix(1.,mix(.80,1.,smoothstep(.0,.04,c.x)),fade(.1,foot)); bump=.03*smoothstep(0.,.08,c.x)*fade(.2,foot)+.01*b; rough=.7; }
  else if(s==14||s==15){ float r=s==15?abs(fract(q.x/.12)-.5)*2.:1., sheet=s==15?dice(vec3(floor(q.x/.9),floor(q.y/2.2),5.)):.5, rust=smoothstep(.55,.72,many(p*1.3+sheet*9.)+.3*(dirt-.4)); base*=(.78+.36*sheet)*(.85+.3*a); base=mix(base,vec3(.17,.075,.035)*(.6+.8*b),rust*.8); base*=mix(1.,.72+.4*r,s==15?fade(.12,foot):0.); bump=s==15?r*.012*fade(.12,foot):0.; metal=.55*(1.-rust); rough=mix(.45,.9,rust); }
  else if(s==16||s==22){ vec2 w=vec2(s==22?q.x*2.6*cUp.w:q.x,p.z); base*=.82+.26*a; if(s==22&&v_c.a<.15){ vec3 c=course(w,vec2(.25,.078),.5); base*=mix(1.,.78+.44*c.y,fade(.2,foot)); } base=mix(base,base*.62,stand*(.3+.5*dirt)*smoothstep(.5,.8,runs)); vec2 e=abs(fract(vec2(w.x/2.6,z/cMore.w))-.5)*vec2(2.6,cMore.w); if(s==16) base*=1.-.35*smoothstep(1.3-.02,1.3,e.x)*fade(.05,foot);
    if(s==22&&stand>.3&&q.y>0.){      // windows by the bay and the storey, in the shape the people gives every opening
      float bay=2.6*cUp.w, glassy=smoothstep(.5,.75,v_c.a), wide=clamp(cAhead.w*mix(1.15,1.,glassy),.18,.46); vec2 g=q, i=floor(g), f=fract(g)-.5; vec2 half_=mix(vec2(wide*.62,.30),vec2(.475,.40),glassy); f.y-=mix(.03,.0,glassy); int arch=int(cRight.w+.5); float r=half_.x*bay, y=f.y*cMore.w, top=half_.y*cMore.w, x=abs(f.x)*bay, d=max(x-r,abs(y)-top);
      if(glassy<.5){ if(arch==1||arch==4) d=max(d,length(vec2(x,max(y-(top-r),0.)))-r); else if(arch==2) d=max(d,x-r+max(y-(top-r*1.6),0.)*.62); else if(arch==3) d=max(d,x-r*(1.-.35*(y/top*.5+.5))); else if(arch==5) d=max(d,x-r*(1.-.45*smoothstep(0.,1.,y/top))); }
      float aa=max(foot*.7,.012), in_=smoothstep(aa,-aa,d), k=fade(bay*.8,foot), mean=4.*half_.x*half_.y*.86; float pane=mix(mean,in_,k), rim=smoothstep(aa,-aa,d-.14)*(1.-in_)*k; base=mix(base,base*1.35+.02,rim*(1.-glassy)); float bars=smoothstep(.03+aa,.03-aa,min(abs(x),abs(y-top*.25)))*fade(.06,foot); vec3 dark=mix(vec3(.018,.024,.03),vec3(.05,.06,.065),glassy);
      base=mix(base,mix(dark,base*.8,bars*(1.-glassy)*.8),pane); rough=mix(rough,.10,pane); float one=dice(vec3(i,seed+7.)), on=step(one,cMore.y*.85), rate=mix(cMore.y*.8,on,fade(bay*1.6,foot)); float curtain=.5+.5*dice(vec3(i,seed+19.)); vec3 hue=mix(vec3(1.,.62,.28),vec3(1.,.86,.66),dice(vec3(i,seed+3.))); shine=hue*pane*rate*curtain*.55; bump=-in_*.05*fade(.12,foot)*(1.-glassy); }
  }
  else if(s==18||s==24){ base*=.82+.3*a; base*=mix(1.,.9+.2*speck(p*vec3(60.)),fade(.03,foot)); base=mix(base,base*.6+cSoil.rgb*.15,smoothstep(.55,.75,b)*dirt); }
  else if(s==23){ float g=speck(p*2.3+seed), t=speck(p*7.), e=speck(p*19.), up_=clamp(lift*.5+.5,0.,1.); float leaf=mix(g,.55*g+.45*mix(.5,mix(t,e,.4*fade(.05,foot)),fade(.12,foot)),.8), rim=1.-abs(dot(n,v)); if(leaf<.24+.30*rim*rim) discard; vec3 lit_=mix(base,base*vec3(1.7,1.45,.7),smoothstep(.45,.75,speck(p*.8+3.))); base=lit_*(.25+.55*up_+.75*smoothstep(.35,.8,leaf)); bump=.16*g+.05*t*fade(.12,foot); rough=.75; }
  else if(s==25){ float layer=speck(vec3(p.xy*.35,z*2.6)), grit=speck(p*vec3(15.)); base*=.72+.42*a; base*=mix(1.,.80+.40*layer,fade(.3,foot)); base=mix(base,base*vec3(1.25,1.12,.95),smoothstep(.5,.8,b)*.5); base*=mix(1.,.85+.3*grit,fade(.05,foot)); bump=.03*layer*fade(.3,foot)+.006*grit*fade(.05,foot); rough=.9; }
  else if(s==26){ vec3 c=course(q*vec2(1.,1.),vec2(.34,.30),.5); base*=(.75+.4*a)*mix(1.,.65+.7*c.y,fade(.25,foot)); base*=mix(1.,.45,smoothstep(.02,.0,c.x)*fade(.06,foot)); rough=.16; bump=.012*smoothstep(0.,.10,c.x)*fade(.1,foot); }
  else if(s==27){ float g=speck(vec3(q.x*.8,q.y*9.,seed)); base*=.84+.22*a; base*=mix(1.,.86+.22*g,fade(.2,foot)); rough=.28; }
  else if(s==28){ float g=speck(vec3(q.x*7.,q.y*.8,seed+a*2.)), w=speck(p*vec3(1.7,1.7,.6)); base*=.62+.6*w; base*=mix(1.,.65+.6*g,fade(.3,foot)); base=mix(base,cGlow.rgb*.25,smoothstep(.62,.8,b)*.35); bump=(.04*g+.05*w)*fade(.3,foot); rough=mix(rough,.5,.5); }
  else if(s==29){ float vein=abs(fract(q.x*2.+.25*sin(q.y*3.))-.5)*2., web=smoothstep(.10,.0,1.-vein); base*=(.8+.35*a)*mix(1.,.55,web*fade(.2,foot)); rough=.4; shine=cGlow.rgb*(.10+.5*web*fade(.2,foot))*v_l.g; }
  else if(s==30){ float beat=.75+.25*sin(cMore.z*.8+seed*6.+p.z*.3); base*=.9; shine=mix(cGlow.rgb,v_c.rgb*1.6,.45)*beat*1.4; }
  else if(s==32){      // ice blown thin: sheets inside it, frost where the wind comes from, a light from within
    float sheet=speck(vec3(q.x*1.3,q.y*2.6+speck(p*.6)*2.,seed)), crack=abs(speck(p*vec3(1.1,1.1,.8)+seed)-.5), edge=pow(1.-abs(dot(n,v)),2.5); base*=.62+.55*sheet; base=mix(base,vec3(.80,.87,.92),max(edge*.55,smoothstep(.55,.8,a+.25*lift)*.7)); base=mix(base,vec3(.84,.92,.96),smoothstep(max(.018,foot),0.,crack)*.6*fade(.4,foot)); rough=mix(.10,.55,smoothstep(.45,.7,a)); shine=mix(cGlow.rgb,base,.3)*(.03+.42*cMore.y*(.35+.65*sheet)*(1.-.6*edge)); bump=.02*sheet*fade(.4,foot); }
  else if(s==33){      // living rock: beds of the stone, the comb of the chisel over them
    float bed=speck(vec3(p.xy*.10,p.z*1.7+.8*speck(vec3(p.xy*.35,1.)))), comb=abs(fract((q.x*1.2+q.y*3.1)*2.2+.4*b)-.5)*2., vein=smoothstep(.05,.0,abs(speck(p*vec3(.5,.5,.8)+9.)-.5)); base*=.60+.62*bed; base*=.82+.34*a; base*=mix(1.,.80+.32*comb,fade(.14,foot)); base=mix(base,base*1.7+.02,vein*.45*fade(.3,foot)); bump=(.030*bed+.008*comb*fade(.1,foot))*fade(.5,foot); rough=.86; }
  else if(s==34){      // settled out of water: small cups on a skin of lime
    vec2 w2=q*vec2(5.5,5.5); vec2 c=cobbles(w2); float cup=smoothstep(.04,.55,c.x), k=fade(.09,foot), wave=speck(vec3(q*.9,seed)); base*=(.62+.40*a+.30*wave)*mix(1.,.90+.16*c.y,k); base=mix(base,base*.42,(1.-smoothstep(.10,.30,abs(cup-.95)))*k*.75); base=mix(base,vec3(.70,.64,.56),smoothstep(.62,.82,b)*.45); shine=cGlow.rgb*cMore.y*(.05+.35*step(.72,c.y)*cup*k); bump=.022*(cup-.9*smoothstep(.80,1.,cup))*k+.01*speck(p*11.)*fade(.08,foot); rough=.62; }
  else if(s==31){      // a wall with holes: round and rimmed in hills of earth, skins between veins in what has grown, narrow eyes in shell
    int way=int(cGlow.w+.5); vec2 g=q; float layer=speck(vec3(p.xy*.35,z*2.2)); float hole, rim, one, size; vec2 w=vec2(length(vec2(dFdx(q.x),dFdy(q.x))),length(vec2(dFdx(q.y),dFdy(q.y)))); w.x=min(w.x,w.y*3.+.02); float aa=max(max(w.x,w.y),.012);
    if(way==0){ g.x+=.5*mod(floor(g.y),2.); vec2 i=floor(g), f=fract(g)-.5; one=dice(vec3(i,seed+2.)); size=mix(.13,.33,dice(vec3(i,seed+5.)))*step(.22,one); float d=length(f-.12*(vec2(dice(vec3(i,8.)),dice(vec3(i,9.)))-.5)); hole=smoothstep(aa*.7,-aa*.7,d-size); rim=smoothstep(.085+aa,.085-aa,abs(d-size-.045))*step(.01,size); base*=(.70+.42*a)*mix(1.,.78+.42*layer,fade(.3,foot)); float band=step(.86,fract(q.y*.125+seed*.13)); base=mix(base,mix(base,cGlow.rgb*vec3(.18,.34,.60)*.55+.02,.0),band); vec3 enamel=v_stuff.y>50.?vec3(.05,.20,.22):vec3(.16,.09,.04); base=mix(base,enamel*(.8+.5*one),max(rim,band*.85*smoothstep(.03,.0,abs(fract(q.y*1.)-.5)-.42))*fade(.6,foot)); rough=mix(rough,.2,rim); }
    else if((way==1||way==6)){ vec2 c=cobbles(g*1.05); one=c.y; float e=c.x; hole=smoothstep(.10-aa,.10+aa,e)*step(.18,one); rim=1.-smoothstep(.02,.16,e); base*=.70+.5*a; base=mix(base,base*.55,rim*fade(1.,foot)); base*=mix(1.,.8+.4*speck(vec3(q*9.,1.)),fade(.2,foot)); bump=.12*smoothstep(0.,.35,e)*fade(1.,foot); size=1.; }
    else { g.x+=g.y*.35; float r=floor(g.y); g.x+=.5*mod(r,2.); vec2 i=floor(g), f=fract(g)-.5; one=dice(vec3(i,seed+2.)); float high=.42, wide=.15*step(.30,one); float d=abs(f.x)-wide*max(1.-pow(abs(f.y)/high,1.8),0.); hole=smoothstep(aa*.7,-aa*.7,d)*step(.001,wide)*step(abs(f.y),high); rim=smoothstep(.05+aa,.0,abs(d-.02))*step(.001,wide)*step(abs(f.y),high+.03); base*=.86+.2*a; base*=mix(1.,.90+.16*speck(vec3(q.x*3.,q.y*14.,seed)),fade(.3,foot)); float band=smoothstep(.06,.03,abs(fract(q.y*.11+.05*q.x)-.5)); base=mix(base,base*.55,rim*fade(.8,foot)); base*=1.-.25*band; size=1.; }
    float k=fade(1.6*2.6,foot), mean=way==0?.16:(way==1||way==6)?.42:.11; hole=mix(mean,hole,k); float on=step(dice(vec3(floor(g*((way==1||way==6)?1.:1.)),seed+7.)),cMore.y), rate=mix(cMore.y,(way==1||way==6)?step(one,.18+.82*cMore.y):on,k); vec3 in_=(way==1||way==6)?mix(base*.55,cGlow.rgb*.16,.6):vec3(.016,.014,.013); base=mix(base,in_,hole); rough=mix(rough,(way==1||way==6)?.18:.35,hole); shine=cGlow.rgb*hole*rate*(.45+.55*dice(vec3(floor(g),4.)))*((way==1||way==6)?.45:.85); if(way!=1) bump-=.10*hole*fade(.6,foot); }
  else if(s==17) rough=.08; else if(s==0) base*=.7+.6*b;
  if(bump!=0.&&foot<.2){ vec3 dx=dFdx(v_pos)*cAt.w, dy=dFdy(v_pos)*cAt.w; vec3 r1=cross(dy,n), r2=cross(n,dx); float det=dot(dx,r1); vec3 g=sign(det)*(dFdx(bump)*r1+dFdy(bump)*r2); n=normalize(abs(det)*n-g*1.0); if(dot(n,v)<-.2) n=normalize(v_n)*sign(dot(v_n,v)); }
  if(mossy>0.) base=mix(base,cHue.rgb*(.8+.6*b),mossy*smoothstep(.60,.78,many(p*.9+17.)+.12*lift)*.7);
  float white=clamp(cSoil.w*1.1,0.,1.)*smoothstep(.38,.62,dot(normalize(v_n),up)*sign(dot(v_n,face))+.22*(many(p*1.4+3.)-.5))*step(.4,v_l.r)*(s==17||s==19||s==20||s==21?0.:1.); base=mix(base,vec3(.80,.84,.89),white); rough=mix(rough,.9,white); base=snowed(base,n,up,s==13?0.:1.);
  float open=v_l.r, mu=dot(up,aTo.xyz), day=smoothstep(-.02,.04,mu), night=smoothstep(.08,-.05,mu), nl=max(dot(n,aTo.xyz),0.)*(s==23?1.:smoothstep(-.02,.10,dot(face,aTo.xyz))), shade=nl>0.&&open>.02?sunShade(v_pos,face):0., nv=clamp(dot(n,v),.02,1.);
  vec3 ground=cSoil.rgb*(v_sun*max(mu,0.)+v_sky), diffuse=v_sun*nl*shade*day+open*(v_sky*(.5+.5*lift)*(.55+.45*smoothstep(-.3,1.3,z))+ground*(.5-.5*lift)*.8);
  vec3 F0=mix(vec3(.04),base,metal), h=normalize(v+aTo.xyz); float al=max(rough*rough,.01), a2=al*al, nh=max(dot(n,h),0.), D=a2/(3.14159265*pow(nh*nh*(a2-1.)+1.,2.)), k=al*.5, vis=.25/((nv*(1.-k)+k)*(max(nl,.001)*(1.-k)+k)); vec3 F=F0+(1.-F0)*pow(1.-max(dot(h,v),0.),5.);
  vec3 re=reflect(-v,n); float t=dot(re,up), wide=.05+rough*.9; vec3 seen=mix(ground,v_sky*mix(1.5,1.05,smoothstep(0.,.7,t)),smoothstep(-wide,wide,t))*open, Fs=F0+(max(vec3(1.-rough),F0)-F0)*pow(1.-nv,5.);
  vec3 c=base*(1.-metal)*diffuse+seen*Fs*.8+v_sun*3.14159265*min(D*vis,40.)*F*nl*shade*day;
#ifdef SUNS
  c+=base*(1.-metal)*moreLight(v_pos,n,face,v,.12,1.,1.)*smoothstep(.02,.2,open);
#endif
  vec3 warm=vec3(1.,.60,.27); if(s!=17&&s<25) c+=base*warm*v_l.g*(.10+.8*night)*.5;
  if(s==17){ float lit=step(fract(v_l.g*17.31+seed*.731),cMore.y); vec2 e=q-.5; float room=1.-.55*smoothstep(.1,.6,length(e))+.15*sin(q.x*9.+seed); c+=(cGlow.w>-.5?cGlow.rgb:mix(warm,vec3(1.,.78,.5),fract(v_l.g*7.7+seed)))*lit*night*.55*room; }
  c+=shine*night; if(s==19) c=v_c.rgb*(.35+2.4*night); if(s==20){ float x=(q.x/max(1.,1.)-.5), t2=cMore.z; float f=clamp(1.-z/1.35,0.,1.), w=.42*f*f+.05, m=many(vec3(v_own.xy*5.,z*4.-t2*5.)); float core=smoothstep(w,w*.2,length(v_own.xy)+.25*(m-.5)); if(core*f<.12) discard; c=mix(vec3(1.4,.28,.04),vec3(2.2,1.2,.35),core*f)*(.8+1.2*night)*core; }
  if(aTorch.x>0.) c+=base*(1.-metal)*torchOn(v_pos,n,face,cAt.w);
  o_color=vec4(rtsEncodeScene(c*v_left+v_haze),1.);
}
)";
    // ----- the ground of a town. Scene axes, metres from the eye. uRight, uAhead: axes of its plane, in w where the eye stands; uTown: half its side, a pixel at a metre, lit windows, power; uSoil.w: size of the people; uStone.w: a texel of the map.
    static constexpr const char* kLandBlock="layout(std140) uniform U0 { vec4 uLens,uX,uY,uZ,uClip,uRight,uAhead,uTop,uTown,uSoil,uStone,uRoof,uLeaf,uGlow,uField[48],uFieldTwo[48]; };\nin vec2 vUv; layout(location=0) out vec4 o;\nuniform highp sampler2D tex1,tex2,tex3,tex4;\n"; static_assert(kFields==48);
    static constexpr const char* kLay=R"(
float back(ivec2 i){ return 1.-texelFetch(tex1,clamp(i,ivec2(0),textureSize(tex1,0)-1),0).r; }
float metres(ivec2 i,out vec3 p){ vec2 z=vec2(textureSize(tex1,0)); vec3 d=lensRay((vec2(i)+.5)/z); float t=lensFar(back(i),lensAlong(d)); p=d*t; return t; }
float meets(vec3 d,out vec3 n,out float near){ vec2 z=vec2(textureSize(tex1,0)), g=vUv*z-.5, f=fract(g); ivec2 b=ivec2(floor(g)); vec3 p0,p1,p2,p3; vec4 t=vec4(metres(b,p0),metres(b+ivec2(1,0),p1),metres(b+ivec2(0,1),p2),metres(b+ivec2(1,1),p3));
  float far=max(max(t.x,t.y),max(t.z,t.w)); near=min(min(t.x,t.y),min(t.z,t.w)); n=normalize(cross(p1-p0,p2-p0)); if(dot(n,d)>0.) n=-n; vec4 k=1./t; if(far>1e29||far>near*1.12+1.){ n=uTop.xyz; return near; } return 1./mix(mix(k.x,k.y,f.x),mix(k.z,k.w,f.x),f.y); }
float fade(float size,float foot){ return smoothstep(.45,.12,foot/size); }
void main(){
  vec3 d=lensRay(vUv), n; float near, t=meets(d,n,near); if(t>1e29) discard; vec3 P=d*t; vec2 w=vec2(dot(P,uRight.xyz)+uRight.w,dot(P,uAhead.xyz)+uAhead.w), e=w/uTown.x; if(max(abs(e.x),abs(e.y))>.99||dot(P,uTop.xyz)+uTop.w<0.) discard;
  float foot=t*uTown.y/sqrt(max(-dot(n,d),.05)), lod=log2(max(foot/uStone.w,1.)), u=uSoil.w; vec2 at=e*.5+.5; vec4 m=textureLod(tex3,at,lod), l=textureLod(tex4,at,max(lod-1.,0.)); vec4 sheet=texture(tex2,vUv); vec3 land=clamp(sheet.rgb,0.,.8), up=normalize(P+aEye.xyz); if(sheet.a<-.3) discard;
  float rag=many(vec3(w*.7,1.)), fine=many(vec3(w*3.1,2.)), grit=speck(vec3(w*19.,3.)); float in_=(m.r*255.-128.)/8.*uStone.w, grade=(m.a*255.-40.)/60., soft=max(foot,.05);
  vec3 soil=mix(min(land*1.5+.012,vec3(.3)),uSoil.rgb*vec3(.50,.47,.44),.45)*(.80+.30*rag+.18*(fine-.5)*fade(.4,foot))*mix(1.,.8+.4*grit,fade(.05,foot)); vec3 c=land; float A=0., gloss=0.;
  // Trodden ground round the houses.
  float yard=smoothstep(.12,.75,m.g+.45*(rag-.5)+.15*(fine-.5)); c=mix(c,mix(soil*.92,uStone.rgb*(.62+.25*rag)*mix(1.,.8+.4*cobbles(w/1.4).y,fade(1.4,foot)),.75*smoothstep(0.,.3,uTown.w)),yard); A=max(A,yard*.92);
  // Fields: the map says which one is near, its own edge is counted.
  int id=int(textureLod(tex3,(floor(at*vec2(textureSize(tex3,0)))+.5)/vec2(textureSize(tex3,0)),0.).b*255.+.5); if(id>0&&id<=48){ vec4 f=uField[id-1], g=uFieldTwo[id-1]; vec2 r=w-f.xy, q=vec2(r.x*f.z+r.y*f.w,r.y*f.z-r.x*f.w), k=q/g.xy; float lobes=1.+.07*sin(3.*atan(k.y,k.x)+g.w*40.)+.04*sin(5.*atan(k.y,k.x)+g.w*70.), edge=(lobes*.94-length(k))*min(g.x,g.y)+.5*(fine-.5); float inside=smoothstep(-soft,soft+.25,edge); int crop=int(g.z+.5);
    vec3 green=crop==0?mix(uLeaf.rgb*2.2,vec3(.46,.35,.12),.7):crop==1?uLeaf.rgb*1.7:uLeaf.rgb*2.1; float row=abs(fract(length(k)*min(g.x,g.y)/(.8*u))-.5)*2., on=fade(.8*u,foot); float thick=.62+.35*many(vec3(w*.25,g.w*50.)); vec3 plant=green*(.62+.5*fine)*(.8+.4*rag); vec3 tilled=soil*.72; vec3 f3=mix(mix(tilled,plant,thick*.72),mix(tilled*(.75+.5*row),plant,smoothstep(.85,.25,row+.3*(fine-.5))*thick),on); c=mix(c,f3,inside); A=max(A,inside); }
  // Roads.
  float worn=grade<1.5?.55*(rag-.5)+.35*(fine-.5):.05*(fine-.5), road=smoothstep(-soft,soft+(grade<1.5?.35:.04),in_+worn); if(road>0.){ vec3 r=soil*(grade<.5?1.02:.88); if(grade<1.5){ float rut=smoothstep(.22,.06,abs(in_-.62*u))*fade(.4,foot)*smoothstep(.4,1.2,grade+.2); r*=1.-.32*rut*(.6+.8*fine); r=mix(r,land,smoothstep(.95*u,1.35*u,in_)*(grade<.5?0.:.35)*smoothstep(.4,.6,rag)); }
    else if(grade<2.5){ vec2 k=cobbles(w/.24); float f=fade(.24,foot); r=uStone.rgb*(.72+.3*rag)*mix(.82,mix(.35,.78+.42*k.y,smoothstep(.02,.14,k.x)),f); r=mix(r,soil,.18+.2*rag); } else { r=vec3(.055,.055,.057)*(.8+.4*rag)*mix(1.,.75+.5*speck(vec3(w*60.,1.)),fade(.03,foot)); } c=mix(c,r,road); A=max(A,road*(grade<.5?.85:1.)); }
  // Seen from above and from afar: roofs and yards as one tone.
  float high=smoothstep(2.5,9.,foot); if(high>0.){ c=mix(c,mix(soil,uRoof.rgb,.6)*.8,l.g*high); A=max(A,l.g*high); }
  float mu=dot(up,aTo.xyz), night=smoothstep(.08,-.05,mu); float lamp=l.r*l.r*2.; vec3 lamps=uGlow.rgb*lamp*night; A*=smoothstep(1.,.93,max(abs(e.x),abs(e.y)));
  if(A<.004&&dot(lamps,vec3(1.))<1e-4) discard; vec3 sun=airSun(max(length(P+aEye.xyz),aSize.x),mu)*.31830989, sky=airSky(mu)*.31830989, L, T; if(!airy()) sun=aSun.rgb*.31830989; c=snowed(c,n,up,1.);
  float nl=max(dot(n,aTo.xyz),0.), shade=nl>0.?sunShade(P/uClip.w,n):0.; vec3 lit=c*(sun*nl*shade*smoothstep(-.02,.04,mu)+sky*(.5+.5*dot(n,up))); vec3 from=mix(land,c,A)*lamps*mix(.42,.42+2.5*uTown.w,high); airThrough(d,t,L,T);
  o=vec4(rtsEncodeScene((lit*A+from)*T+L*A),A); gl_FragDepth=lensDepth(near*(1.-4e-3)-.01,lensAlong(d)); }
)";
