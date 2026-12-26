    // The shaders of Bustle.h. cOne: place in the scene, size across; cTwo: its turn; cThree: size along x, seed, does it bear a light. cMore: a pixel at a metre, -, seconds.
    static constexpr const char* kBlock=R"(
layout(std140) uniform U0 { vec4 cRight, cAhead, cUp, cAt, cMore; mat4 cClip; vec4 cOne[96], cTwo[96], cThree[96]; };
vec3 spun(vec4 q,vec3 p){ vec3 t=2.*cross(q.xyz,p); return p+q.w*t+cross(q.xyz,t); }
)";
    static constexpr const char* kCast=R"(
layout(location=0) in vec3 a_at; layout(location=1) in vec4 a_n; layout(location=2) in vec4 a_c; layout(location=3) in vec2 a_uv; layout(location=4) in vec4 a_l;
void main(){ vec4 o=cOne[gl_InstanceID], t=cThree[gl_InstanceID]; vec3 p=spun(cTwo[gl_InstanceID],a_at*vec3(t.x,o.w,o.w)); gl_Position=cClip*vec4(o.xyz+cRight.xyz*p.x+cAhead.xyz*p.y+cUp.xyz*p.z,1.+0.*(a_n.x+a_c.x+a_uv.x+a_l.x)); }
)";
    static constexpr const char* kVertex=R"(
layout(location=0) in vec3 a_at; layout(location=1) in vec4 a_n; layout(location=2) in vec4 a_c; layout(location=3) in vec2 a_uv; layout(location=4) in vec4 a_l;
out vec3 v_pos; out vec3 v_n; out vec3 v_own; out vec3 v_haze; out vec3 v_left; out vec3 v_sun; out vec3 v_sky; out vec4 v_c; out vec4 v_l; out vec2 v_uv; flat out vec3 v_what;
void main(){ vec4 o=cOne[gl_InstanceID], q=cTwo[gl_InstanceID], t=cThree[gl_InstanceID]; vec3 own=a_at*vec3(t.x,o.w,o.w), p=spun(q,own), n=spun(q,a_n.xyz/127.5-1.), w=o.xyz+cRight.xyz*p.x+cAhead.xyz*p.y+cUp.xyz*p.z, up=normalize(w*cAt.w+aEye.xyz); float mu=dot(up,aTo.xyz);
#ifdef SUNS
  airUp=up;
#endif
  v_pos=w; v_own=own; v_n=normalize(cRight.xyz*n.x+cAhead.xyz*n.y+cUp.xyz*n.z); v_c=vec4(a_c.rgb*a_c.rgb,a_c.a); v_l=a_l; v_uv=a_uv; v_what=vec3(a_n.w,t.y,t.z);
  v_sun=airSun(max(length(w*cAt.w+aEye.xyz),aSize.x),mu)*.31830989; v_sky=airSky(mu)*.31830989; airThrough(normalize(w),length(w)*cAt.w,v_haze,v_left); gl_Position=u_viewProj*vec4(place(w),1.); }
)";
    static constexpr const char* kFragment=R"(
in vec3 v_pos; in vec3 v_n; in vec3 v_own; in vec3 v_haze; in vec3 v_left; in vec3 v_sun; in vec3 v_sky; in vec4 v_c; in vec4 v_l; in vec2 v_uv; flat in vec3 v_what; layout(location=0) out vec4 o_color;
float dice(vec3 i){ i=mod(i,289.); return fract(sin(dot(i,vec3(127.1,311.7,74.7)))*4375.8547); }
float speck(vec3 p){ vec3 i=floor(p), f=p-i; f=f*f*(3.-2.*f); return mix(mix(mix(dice(i),dice(i+vec3(1,0,0)),f.x),mix(dice(i+vec3(0,1,0)),dice(i+vec3(1,1,0)),f.x),f.y),mix(mix(dice(i+vec3(0,0,1)),dice(i+vec3(1,0,1)),f.x),mix(dice(i+vec3(0,1,1)),dice(i+vec3(1,1,1)),f.x),f.y),f.z); }
float many(vec3 p){ return speck(p)*.55+speck(p*2.13+7.)*.28+speck(p*4.7+3.)*.17; }
void main(){ int s=int(v_what.x+.5); vec3 up=normalize(v_pos*cAt.w+aEye.xyz), v=-normalize(v_pos), n=normalize(v_n); if(dot(n,v)<0.) n=-n; float far=length(v_pos)*cAt.w, foot=far*cMore.x, seed=v_what.y, fine=1.-smoothstep(.006,.03,foot), mid=1.-smoothstep(.03,.15,foot), mu=dot(up,aTo.xyz), night=smoothstep(.08,-.05,mu), lift=dot(n,up);
  vec3 p=v_own+seed*17., base=v_c.rgb*mix(vec3(1.),vec3(.82)+.36*vec3(dice(vec3(seed*91.,1.,2.)),dice(vec3(seed*77.,3.,5.)),dice(vec3(seed*53.,7.,2.))),.7); float a=many(p*2.2), b=many(p*9.), rough=mix(.95,.25,v_c.a), metal=0., through=0., bump=0.;
  if(s==0){ float flow=speck(p*vec3(3.,3.,14.)+a*3.); base*=.72+.56*a; base*=mix(1.,.80+.40*flow,mid*.8); base=mix(base,base*1.5+.03,smoothstep(.62,.80,b)*mid*.6); bump=(.006*flow+.004*b)*fine; rough=clamp(rough+.25*(b-.4),.18,.98); }
  else if(s==1){ vec2 q=v_uv*vec2(34.,34.); float weft=.5+.5*sin(q.x*6.2832)*sign(sin(q.y*3.1416)), band=smoothstep(.42,.5,abs(fract(v_uv.y*2.3+.2*a)-.5)); base*=(.70+.55*a)*mix(1.,.72+.5*weft,fine)*mix(1.,.62,band*.7); bump=.002*weft*fine; through=.12; }
  else if(s==2){ float twist=.5+.5*sin((v_uv.y*55.+v_uv.x*70.)); base*=(.75+.5*b)*mix(1.,.65+.6*twist,fine); }
  else if(s==4){ base*=.66+.62*a; base*=mix(1.,.84+.32*speck(p*38.),fine); bump=.01*a*mid; }
  else if(s==5){ base*=.5+.5*a; }
  else if(s==6){ float vein=smoothstep(.10,.0,abs(fract(v_uv.x*2.7+.35*a)-.5)); base*=.80+.34*a; base*=mix(1.,.70,vein*mid); through=.55; }
  if(bump!=0.){ vec3 dx=dFdx(v_pos)*cAt.w, dy=dFdy(v_pos)*cAt.w, r1=cross(dy,n), r2=cross(n,dx); float det=dot(dx,r1); vec3 g=sign(det)*(dFdx(bump)*r1+dFdy(bump)*r2); if(abs(det)>1e-12) n=normalize(abs(det)*n-g); }
  base=mix(base,vec3(.24,.17,.11),v_l.b*.35*smoothstep(.5,.75,b)); base=snowed(base,n,up,s==3||s==5?0.:.7);
  float open=v_l.r, day=smoothstep(-.02,.04,mu), nl=max(dot(n,aTo.xyz),0.), shade=open>.02?sunShade(v_pos,n):0., back=max(-dot(n,aTo.xyz),0.)*through; vec3 ground=aGround.rgb*(v_sun*max(mu,0.)+v_sky), diffuse=v_sun*(nl*shade+back*shade)*day+open*(v_sky*(.5+.5*lift)+ground*(.5-.5*lift)*.8);
  vec3 F0=vec3(.045), h=normalize(v+aTo.xyz); float al=max(rough*rough,.02), a2=al*al, nh=max(dot(n,h),0.), nv=clamp(dot(n,v),.03,1.), D=a2/(3.14159265*pow(nh*nh*(a2-1.)+1.,2.)), k=al*.5, vis=.25/((nv*(1.-k)+k)*(max(nl,.001)*(1.-k)+k)); vec3 F=F0+(1.-F0)*pow(1.-max(dot(h,v),0.),5.), re=reflect(-v,n), seen=airRound(re,rough,mix(ground,v_sky*1.3,smoothstep(-.2-rough,.2+rough,dot(re,up))))*open, Fs=F0+(max(vec3(1.-rough),F0)-F0)*pow(1.-nv,5.);
  vec3 c=base*diffuse+seen*Fs*.8+v_sun*3.14159265*min(D*vis,30.)*F*nl*shade*day;
#ifdef SUNS
  c+=base*moreLight(v_pos,n,n,v,.12,1.,1.)*smoothstep(.02,.2,open);
#endif
  if(s==3) c=v_c.rgb*(.25+1.9*night)*(.8+.3*sin(cMore.z*1.3+seed*40.))*v_what.z+base*diffuse*.4; else c+=base*vec3(1.,.72,.42)*v_l.g*.35*night;
  if(aTorch.x>0.) c+=base*torchOn(v_pos,n,n,cAt.w);
  o_color=vec4(rtsEncodeScene(c*v_left+v_haze),1.);
}
)";
    // Smoke, steam, motes, lights. pUp.w: seconds; pWind: m/s over the ground, w metres in a unit; pHue: of the motes, w a pixel at a metre; pLamp: of the lights, w puffs in a plume. pOne: foot of the plume, its width; pTwo: sort, strength, seed.
    static constexpr const char* kPuffBlock=R"(
layout(std140) uniform U0 { vec4 pUp, pWind, pHue, pLamp; vec4 pOne[48], pTwo[48]; };
)";
    static constexpr const char* kPuffVertex=R"(
layout(location=0) in vec2 a_at; out vec2 v_at; out vec4 v_c; out vec3 v_haze; out vec4 v_how;
float toss(float a,float b){ return fract(sin(a*127.1+b*311.7)*4375.8547); }
void main(){ int each=int(pLamp.w+.5), k=gl_InstanceID/each, i=gl_InstanceID-k*each; vec4 o=pOne[k], h=pTwo[k]; float seed=h.z*91., t=pUp.w, unit=pWind.w; int sort=int(h.x+.5); vec3 up=pUp.xyz, foot=o.xyz, w=foot; float r=o.w, alpha=0., bright=1.; vec3 tint=vec3(1.);
  if(sort<2){ float life=sort==0?16.:9., u=fract(t/life+(float(i)+.6*toss(float(i),seed))/float(each)), n=floor(t/life+(float(i)+.6*toss(float(i),seed))/float(each)), gust=.75+.35*sin(t*.23+seed)+.2*sin(t*.61+seed*2.), q=toss(n,float(i)+seed)-.5, e=toss(n+3.,float(i)+seed)-.5; float s=u*life;
    vec3 blow=pWind.xyz*gust, side=cross(up,normalize(blow+1e-5)); float rise=(sort==0?1.45:2.1)*s*(1.-.32*u); w=foot+up*rise+blow*(s*smoothstep(0.,.55,u)*.9)+(side*q+normalize(blow+1e-5)*e)*(1.4*u*(1.+2.*u)); r=o.w*(.75+.5*toss(float(i),seed+5.))+(sort==0?3.3:3.9)*pow(u,1.15); alpha=h.y*(sort==0?.40:.34)*smoothstep(0.,.05,u)*pow(1.-u,1.5)*mix(1.,.42,u); tint=sort==0?mix(vec3(.30,.27,.25),vec3(.56,.57,.60),u):vec3(.93); }
  else if(sort==2){ float a=toss(float(i),seed)*6.2832, d=(1.5+9.*toss(float(i),seed+2.)), y=.5+3.8*toss(float(i),seed+4.); vec3 blow=normalize(pWind.xyz+1e-5)/unit, side=cross(up*unit,blow); a+=t*.07*(toss(float(i),seed+6.)-.5); w=foot+up*(y+.4*sin(t*.5+a*3.))+blow*(d*sin(a))+side*(d*cos(a)); r=.045; alpha=h.y; bright=.25+.75*pow(.5+.5*sin(t*(.6+.8*toss(float(i),seed+8.))+a*7.),3.); }
  else alpha=h.y;
  float far=max(length(w)*unit,.01), least=far*pHue.w*.9; vec3 z=normalize(w), x=normalize(cross(z,abs(z.y)>.95?vec3(1,0,0):vec3(0,1,0))), y=cross(x,z), n0=normalize(w*unit+aEye.xyz); float mu=dot(n0,aTo.xyz), night=smoothstep(.10,-.06,mu); vec3 light=airSun(max(length(w*unit+aEye.xyz),aSize.x),mu)*smoothstep(-.03,.05,mu)*.079577*(1.+1.6*pow(max(dot(z,aTo.xyz),0.),6.))*1.6+airSky(mu)*.31830989*.85, left; airThrough(z,far,v_haze,left);
  if(sort<2){ v_c=vec4(tint*light*left,alpha*smoothstep(0.,1.5,far-r*.5)); } else { float big=max(r*(sort==2?2.6:4.),least), dim=sort==3?min(1.,pow(r*4./big,1.2)*1.3+.12):min(1.,r*2.6/big); r=big; vec3 hue=sort==2?pHue.rgb:pLamp.rgb; v_c=vec4(hue*left*alpha*bright*dim*night*(sort==2?1.6:1.3),0.); v_haze=vec3(0.); }
  v_at=a_at; v_how=vec4(h.x,seed+float(i)*7.3,t,0.); gl_Position=(sort>=2&&night<.01)||alpha<.003?vec4(2.,2.,2.,1.):u_viewProj*vec4(place(w+(x*a_at.x+y*a_at.y)*(r/unit)),1.); }
)";
    static constexpr const char* kPuffFragment=R"(
in vec2 v_at; in vec4 v_c; in vec3 v_haze; in vec4 v_how; layout(location=0) out vec4 o_color;
float dice(vec2 i){ return fract(sin(dot(mod(i,289.),vec2(127.1,311.7)))*4375.8547); }
float speck(vec2 p){ vec2 i=floor(p), f=p-i; f=f*f*(3.-2.*f); return mix(mix(dice(i),dice(i+vec2(1,0)),f.x),mix(dice(i+vec2(0,1)),dice(i+vec2(1,1)),f.x),f.y); }
void main(){ float d=dot(v_at,v_at); if(d>1.) discard; if(v_how.x>1.5){ float g=pow(1.-d,5.)*.35+smoothstep(.09,.02,d); o_color=vec4(rtsEncodeScene(v_c.rgb*g),0.); return; }
  vec2 q=v_at*1.9+v_how.y; float m=speck(q+.13*v_how.z)*.55+speck(q*2.3-.2*v_how.z)*.30+speck(q*5.1)*.15, a=v_c.a*pow(1.-d,1.4)*smoothstep(.16,.72,m+.30*(1.-d)); if(a<.002) discard; o_color=vec4(rtsEncodeScene(v_c.rgb*(.72+.5*m)+v_haze)*a,a); }
)";
