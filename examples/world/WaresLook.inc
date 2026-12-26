    // The shaders of Wares.h. wX, wY, wZ: its own axes in the scene, with how much dust lies there, its years, the water in the air; wAt: its place, metres in a unit; wSoil: colour of the dust; wMore: a pixel at a metre, seconds.
    static constexpr const char* kBlock=R"(
layout(std140) uniform U0 { vec4 wX, wY, wZ, wAt, wSoil, wMore; mat4 wClip; };
)";
    static constexpr const char* kCast=R"(
layout(location=0) in vec3 a_at; layout(location=1) in vec4 a_n; layout(location=2) in vec4 a_c; layout(location=3) in vec2 a_uv; layout(location=4) in vec4 a_l;
void main(){ vec3 p=a_at/wAt.w; gl_Position=wClip*vec4(wAt.xyz+wX.xyz*p.x*wAt.w+wY.xyz*p.y*wAt.w+wZ.xyz*p.z*wAt.w,1.+0.*(a_n.x+a_c.x+a_uv.x+a_l.x)); }
)";
    static constexpr const char* kVertex=R"(
layout(location=0) in vec3 a_at; layout(location=1) in vec4 a_n; layout(location=2) in vec4 a_c; layout(location=3) in vec2 a_uv; layout(location=4) in vec4 a_l;
out vec3 v_pos; out vec3 v_n; out vec3 v_own; out vec3 v_haze; out vec3 v_left; out vec3 v_sun; out vec3 v_sky; out vec4 v_c; out vec4 v_l; out vec2 v_uv; flat out int v_what;
void main(){ vec3 n=a_n.xyz/127.5-1., w=wAt.xyz+wX.xyz*a_at.x+wY.xyz*a_at.y+wZ.xyz*a_at.z, up=normalize(w*wAt.w+aEye.xyz); float mu=dot(up,aTo.xyz);
  v_pos=w; v_own=a_at; v_n=n; v_c=vec4(a_c.rgb*a_c.rgb,a_c.a); v_l=a_l; v_uv=a_uv; v_what=int(a_n.w+.5);
  v_sun=airSun(max(length(w*wAt.w+aEye.xyz),aSize.x),mu)*.31830989; v_sky=airSky(mu)*.31830989; airThrough(normalize(w),length(w)*wAt.w,v_haze,v_left); gl_Position=u_viewProj*vec4(place(w),1.); }
)";
    static constexpr const char* kFragment=R"glsl(
in vec3 v_pos; in vec3 v_n; in vec3 v_own; in vec3 v_haze; in vec3 v_left; in vec3 v_sun; in vec3 v_sky; in vec4 v_c; in vec4 v_l; in vec2 v_uv; flat in int v_what; layout(location=0) out vec4 o_color;
float dice(vec3 i){ i=mod(i,289.); return fract(sin(dot(i,vec3(127.1,311.7,74.7)))*4375.8547); }
float speck(vec3 p){ vec3 i=floor(p), f=p-i; f=f*f*(3.-2.*f); return mix(mix(mix(dice(i),dice(i+vec3(1,0,0)),f.x),mix(dice(i+vec3(0,1,0)),dice(i+vec3(1,1,0)),f.x),f.y),mix(mix(dice(i+vec3(0,0,1)),dice(i+vec3(1,0,1)),f.x),mix(dice(i+vec3(0,1,1)),dice(i+vec3(1,1,1)),f.x),f.y),f.z); }
float many(vec3 p){ return speck(p)*.5+speck(p*2.13+7.)*.27+speck(p*4.7+3.)*.15+speck(p*9.9+1.)*.08; }
vec3 slope(vec3 p,float k){ float e=.35/k, m=speck(p*k); return vec3(speck((p+vec3(e,0,0))*k)-m,speck((p+vec3(0,e,0))*k)-m,speck((p+vec3(0,0,e))*k)-m); }
float seen(float size,float foot){ return smoothstep(.55,.16,foot/size); }
/// What stands around it, looked at in one direction: the sky with the glow of the star, and the ground up to the horizon.
vec3 around(vec3 d,vec3 up,float rough,vec3 ground,vec3 sky){ float h=dot(d,up); vec3 L,T,high=normalize(d+up*max(.02-h,0.)*1.01); airHaze(high,1e30,L,T); L=mix(L,sky,smoothstep(.12,.75,rough)); return mix(ground*(1.-.35*rough),L,smoothstep(-.015-rough*.55,.015+rough*.55,h)); }
float lobe(float nh,float a){ float a2=a*a, q=nh*nh*(a2-1.)+1.; return a2/(3.14159265*q*q); }
void main(){
  vec3 up=normalize(v_pos*wAt.w+aEye.xyz), eye=-normalize(v_pos), m=normalize(v_n); mat3 M=mat3(wX.xyz,wY.xyz,wZ.xyz); if(dot(M*m,eye)<0.) m=-m; float foot=length(v_pos)*wAt.w*wMore.x; vec3 p=v_own, base=v_c.rgb, side=abs(m); float worn=v_l.a, dirt=v_l.b, age=clamp(wY.w/8.,0.,1.), slow=many(p*2.3), mid=many(p*11.), rough=.6, metal=0., coat=0., F=.04, lies=1.;
  // Its grain runs along the part it is of: uv in metres, the second one along.
  vec2 q=v_uv; vec3 bent=vec3(0.), T=normalize(cross(side.z>.8?vec3(1,0,0):vec3(0,0,1),m)), B=cross(m,T);
  if(v_what==0){      // wood: rings cut along, darker late wood, a check here and there; where hands go it is smooth and dark
    float board=floor(q.x/.19), gap=abs(fract(q.x/.19)-.5)*2., stripe=many(vec3(q.x*16.+board*7.,q.y*.55+board*3.,4.)); base*=(.62+.75*stripe)*(.84+.32*dice(vec3(board,3.,1.)))*(1.-.75*smoothstep(.955,.99,gap)*seen(.012,foot));      // no tree is wider than a board, each has a tone of its own
    float ring=q.x*95.+speck(vec3(q*vec2(9.,.9),2.))*7., late=smoothstep(.55,.95,fract(ring)), pore=speck(vec3(q*vec2(900.,26.),1.)), check=smoothstep(.965,.99,speck(vec3(q*vec2(120.,2.2),5.))); base*=(.78+.45*slow)*mix(1.,.62,late*.7*seen(.008,foot))*mix(1.,.8+.3*pore,seen(.0015,foot)); base=mix(base,vec3(dot(base,vec3(.33)))*1.15,age*.35*(1.-worn)); base*=1.-.7*check*seen(.006,foot); rough=.72-.18*pore; bent=T*(late-.5)*.10*seen(.008,foot); }
  else if(v_what==1){ float at=q.x*70.+.35*sin(q.x*23.+q.y*.8), stalk=fract(at), round_=sin(stalk*3.1416), s=seen(.014,foot), knot=smoothstep(.955,.985,fract(q.y*3.1+dice(vec3(floor(at),2.,1.)))); base*=mix(.95,.62+.42*sqrt(round_),s)*(.74+.5*dice(vec3(floor(at),7.,3.)))*(.8+.35*speck(vec3(at*3.,q.y*14.,1.)))*(1.-.35*knot*s); bent=T*cos(stalk*3.1416)*.45*s; rough=.66; }
  else if(v_what==2){ base*=.82+.3*mid; base=mix(base,base*vec3(.75,.62,.45),smoothstep(.6,.8,many(p*5.+3.))*.5); rough=.34+.25*mid; coat=.25; }
  else if(v_what==3){ float pore=speck(p*620.), fold=many(p*vec3(30.)); base*=.7+.5*slow; base*=mix(1.,.75+.4*pore,seen(.002,foot)); bent=slope(p,420.)*1.1*seen(.0025,foot)+slope(p,46.)*.35; rough=.58+.1*fold; coat=.12; }
  else if(v_what==4||v_what==5){ base*=.6+.7*mid; bent=slope(p,90.)*.9*seen(.01,foot); rough=.9; }
  else if(v_what==6){ float cell=speck(p*160.); base*=.7+.4*slow+.25*cell*seen(.006,foot); bent=slope(p,160.)*.7*seen(.006,foot); rough=.42; coat=.3; }
  else if(v_what==7){      // threads over and under each other
    vec2 g=q*vec2(420.); float over=mod(floor(g.x)+floor(g.y),2.); vec2 c=fract(g)-.5; float s=seen(.0024,foot); base*=(.75+.4*slow)*mix(1.,over>.5?1.-1.4*c.x*c.x:.82-1.2*c.y*c.y,s); bent=(over>.5?T*c.x:B*c.y)*1.7*s; rough=.78; F=.03; }
  else if(v_what==13){      // tows of carbon, two over two, under a clear skin of what glues them
    vec2 g=q*vec2(340.); float d=mod(floor(g.x)-floor(g.y),4.); bool warp=d<1.5; vec2 c=fract(g)-.5; float s=seen(.0029,foot), hair=speck(vec3(warp?q*vec2(9000.,300.):q*vec2(300.,9000.),1.)); vec3 along=warp?B:T; vec3 h0=normalize(eye+aTo.xyz); base=vec3(.020)+.022*slow; float shine=1.-abs(dot(normalize(M*along),h0)); base*=mix(1.,(warp?1.25:.8)*(.8+.4*hair),s); bent=(warp?T*c.x:B*c.y)*.35*s; metal=.55; F=.10; rough=mix(.42,.34+.2*(1.-shine),s); coat=1.; }
  else if(v_what>=9&&v_what<=11){      // metal as it left the tool: fine marks along it, a cloud of handling, what the air makes of it
    float line=speck(vec3(q*vec2(1900.,34.),3.)), scratch=smoothstep(.985,1.,speck(vec3(q.x*260.+q.y*90.,q.y*210.-q.x*60.,9.))); metal=1.; rough=.30+.16*mid+.12*line*seen(.0012,foot); bent=T*(line-.5)*.05*seen(.0012,foot); base*=.92+.16*slow; float rust=v_what==9?smoothstep(.70-.35*age*wZ.w,.86-.25*age*wZ.w,many(p*17.)*.75+.35*dirt)*age*wZ.w*(1.-worn):0.; base=mix(base,vec3(.17,.062,.022)*(.6+.8*mid),rust); metal*=1.-rust; rough=mix(rough,.92,rust);
    if(v_what==10){ float green=smoothstep(.62,.8,many(p*13.)+.25*dirt)*age*wZ.w*(1.-worn); base=mix(base*mix(1.,.55,age*.8*(1.-worn)),vec3(.10,.24,.19),green); metal*=1.-green; rough=mix(rough,.85,green); } base+=scratch*.10*seen(.004,foot); }
  else if(v_what==12||v_what==14){ rough=.04; base*=.2; coat=1.; }
  else if(v_what==21){ base=vec3(.045,.042,.040)*(.7+.6*mid); bent=slope(p,260.)*.8*seen(.004,foot); rough=.88; }      // a sole: what grips the ground
  else if(v_what==22){ float orange=speck(p*520.); rough=.36+.1*slow; coat=.7; bent=(slope(p,240.)*.05)*seen(.004,foot); base*=.93+.12*slow; float chip=smoothstep(.80,.84,many(p*31.)*.72+.42*worn); base=mix(base,vec3(.30,.30,.31),chip); metal=chip*.9; coat*=1.-chip; rough=mix(rough,.45,chip); }
  else if(v_what==20){ o_color=vec4(rtsEncodeScene((v_c.rgb*(.35+5.*smoothstep(.08,-.05,dot(up,aTo.xyz)))+.02)*v_left+v_haze),1.); return; }
  // Hands and feet leave it smooth and a little dark; dust lies on what looks up and clings low down, fingers and rain have taken it off again.
  rough=mix(rough,max(rough*.55,.22),worn*(1.-metal)); base*=1.-.18*worn*(1.-metal);
  float low=exp(-max(p.z,0.)*2.6), fall=smoothstep(.25,.95,m.z), streak=.55+.6*speck(vec3(p.x*26.,p.y*26.,p.z*1.7)), dust=clamp(wX.w*(fall*(.35+.65*mid)+low*.85*streak+.12*mid)*(1.-.8*worn)*(.55+dirt)*(.45+.55*v_l.r)+(1.-v_l.r)*.25*dirt*wX.w,0.,.93);
  vec3 n=normalize(m-bent+slope(p,7.)*.012); n=normalize(M*n); vec3 plain=normalize(M*m); if(dot(n,eye)<.02) n=normalize(n+eye*(.03-dot(n,eye)));
  float mu=dot(up,aTo.xyz), day=smoothstep(-.02,.04,mu), open=v_l.r, shade=sunShade(v_pos,plain), lift=dot(n,up); vec3 ground=wSoil.rgb*(v_sun*max(mu,0.)+v_sky), sky=v_sky*1.05, h=normalize(eye+aTo.xyz); float nl=max(dot(n,aTo.xyz),0.), nv=clamp(dot(n,eye),.02,1.), nh=max(dot(n,h),0.), vh=max(dot(eye,h),0.);
#ifdef SHEER
  // What is seen through: the sky stands in it, twice as strong where one looks along it; a little of it is dust and fine scratches that catch the light.
  vec3 wave=slope(p,3.1)*.035+slope(p,14.)*.010; n=normalize(M*normalize(m+wave)); if(dot(n,eye)<.02) n=normalize(n+eye*(.03-dot(n,eye))); nv=clamp(dot(n,eye),.02,1.); nh=max(dot(n,h),0.); nl=max(dot(n,aTo.xyz),0.); float fr=.045+.955*pow(1.-nv,5.), film=clamp(.018+.16*dust+.04*worn+.02*smoothstep(.62,.9,mid),0.,.5); vec3 lit=(v_sun*(abs(dot(n,aTo.xyz))*.8+.12)*shade*day+sky*(.5+.5*lift)*open)*mix(vec3(.75),wSoil.rgb*1.5,clamp(dust*1.4,0.,.8)), re=reflect(-eye,n);
  vec3 c=around(re,up,.03,ground,sky)*fr*(.35+.65*open)+lit*film+v_sun*3.14159265*min(lobe(nh,.0025)*.25,900.)*(.045+.955*pow(1.-vh,5.))*nl*shade*day; float a=clamp(fr*.9+film+v_c.a*.12,0.,1.); o_color=vec4(rtsEncodeScene(c*v_left+v_haze*a),a);
#else
  base=mix(base,wSoil.rgb*(.8+.35*mid),dust); rough=mix(rough,.95,dust); metal*=1.-dust; coat*=1.-dust; base=snowed(base,n,up,.8);
  vec3 diffuse=base*(1.-metal), F0=mix(vec3(F),base,metal); float al=max(rough*rough,.004), k=al*.5, vis=.25/((nv*(1.-k)+k)*(max(nl,.001)*(1.-k)+k)); vec3 Fh=F0+(1.-F0)*pow(1.-vh,5.), Fv=F0+(max(vec3(1.-rough),F0)-F0)*pow(1.-nv,5.), re=reflect(-eye,n);
  float shut=clamp(pow(nv+open,exp2(-6.*rough-1.))-1.+open,0.,1.); vec3 round_=sky*(.5+.5*lift)+ground*(.5-.5*lift)*.9, c=diffuse*(v_sun*nl*shade*day+round_*open+base*round_*(1.-open)*.25);
  c+=around(re,up,rough,ground,sky)*Fv*(1.-.35*rough)*shut; c+=v_sun*3.14159265*min(lobe(nh,al)*vis,60.)*Fh*nl*shade*day;
  if(coat>0.){ vec3 o=normalize(M*m); float nc=clamp(dot(o,eye),.02,1.), fc=(.04+.96*pow(1.-nc,5.))*coat, hc=max(dot(o,h),0.); c*=1.-fc; c+=around(reflect(-eye,o),up,.09,ground,sky)*fc*shut; c+=v_sun*3.14159265*min(lobe(hc,.012)*.25,120.)*(.04+.96*pow(1.-vh,5.))*coat*max(dot(o,aTo.xyz),0.)*shade*day; }
  c+=base*vec3(1.,.78,.5)*v_l.g*.5*smoothstep(.08,-.05,mu); if(aTorch.x>0.) c+=base*torchOn(v_pos,plain,n,wAt.w); o_color=vec4(rtsEncodeScene(c*v_left+v_haze),1.);
#endif
}
)glsl";
