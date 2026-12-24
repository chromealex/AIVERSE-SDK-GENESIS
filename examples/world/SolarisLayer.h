#pragma once
// The picture of the ocean of Solaris (SolarisField.h): rays through its field, no meshes. Two suns, a red one and a blue one, light it by turns.
#include "SolarisField.h"
#include "Layer.h"
#include "Volume.h"

namespace genesis::world {

class SolarisLayer {
public:
    /// What the picture is taken from: metres of the field, radians (heading from +x towards +z), and the light. red, blue: how high each sun stands, radians, and where; below the horizon it is gone.
    struct View { Vec eye{0,20,0}; double heading=0, look=0, seconds=0, grown=1, redHigh=.3, redWay=-1.2, blueHigh=-1, blueWay=2; };
    bool init(gfx::Device& dev, bool phone=false, bool behind=false) {
        const auto n=[](const char* k, int v) { return std::string("#define ")+k+" "+std::to_string(v)+"\n"; };
        if (!room_.init(dev,"the ocean of Solaris",{std::string(kPlaceGlsl)+kBlock+n("STEPS",phone ? 110 : 210)+n("FOLDS",phone ? 10 : 19)+solaris::kNumbersGlsl+solaris::kSolarisGlsl+"\n"+kRoom,1,1,{gfx::PixelFormat::RGBA8},gfx::BlendMode::Premultiplied,false,false,behind})) return false;
        if (!globe_.init(dev,"Solaris from space",{std::string(kBlock)+solaris::kNumbersGlsl+solaris::kSolarisGlsl+"\n"+kGlobe,1,1,{gfx::PixelFormat::RGBA8},gfx::BlendMode::Premultiplied,false,false,behind})) return false;
        const auto t=rime::Numbers::texels(); gfx::TextureDesc d; d.width=rime::Numbers::kWide; d.height=rime::Numbers::kHigh; d.format=gfx::PixelFormat::RGBA8; d.filter=gfx::Filter::Nearest; d.repeat=false; d.data=t.data(); d.label="numbers of Solaris"; numbers_=dev.createTexture(d);
        return numbers_.valid();
    }
    bool ready(gfx::Device& dev) { return room_.ready(dev); }
    bool broken() const { return room_.broken(); }
    const std::string& error() const { return room_.error(); }
    void prepare(const View& v, const Frame& f, double covers=1) {
        const Vec a{std::cos(v.heading),0,std::sin(v.heading)}, up{0,1,0}, right{-std::sin(v.heading),0,std::cos(v.heading)}, back=(a*std::cos(v.look)+up*std::sin(v.look))*-1.;
        Frame g=f; g.turn[0]={1,0,0}; g.turn[1]={0,1,0}; g.turn[2]={0,0,1}; Lens l=Lens::of(g); l.x=right; l.y=planet::cross(back,right); l.z=back;
        const auto pack=[](Vec q, double k) { return float4{float(q.x),float(q.y),float(q.z),float(k)}; }; const auto way=[](double high, double w) { return Vec{std::cos(high)*std::cos(w),std::sin(high),std::cos(high)*std::sin(w)}; };
        const auto risen=[](double high) { const double t=std::clamp((high+.14)/.34,0.,1.); return t*t*(3-2*t); };
        Block& u=u_; u.x=pack(l.x,0); u.y=pack(l.y,0); u.z=pack(l.z,0); std::copy(l.wide,l.wide+4,&u.lens.x); u.eye=pack(v.eye,covers); u.when={float(std::fmod(v.seconds,36000)),float(v.grown),1,0};
        u.red=pack(way(v.redHigh,v.redWay),risen(v.redHigh)); u.blue=pack(way(v.blueHigh,v.blueWay),risen(v.blueHigh)); u.size={float(2*l.wide[1]/f.height),float(std::fmod(f.seconds*60,64)),0,1.f};
    }
    /// The whole planet as one sees it from space, its middle at zero, radius 1. eye: in radii; towards the axes of `v`.
    void drawGlobe(gfx::Device& dev) { globe_.use(dev); dev.setTexture(0,numbers_); dev.setUniforms(0,&u_,sizeof u_); dev.draw(3); }
    void draw(gfx::Device& dev) { room_.use(dev); dev.setTexture(0,numbers_); dev.setUniforms(0,&u_,sizeof u_); dev.draw(3); }
    void shutdown(gfx::Device& dev) { room_.shutdown(dev); globe_.shutdown(dev); drop(dev,numbers_); }

private:
    struct Block { float4 x, y, z, lens, eye, when, red, blue, size; };
    Program room_, globe_; gfx::TextureHandle numbers_; Block u_{};
    static constexpr const char* kBlock="layout(std140) uniform U0 { vec4 uX,uY,uZ,uLens,sEye,pWhen,sRed,sBlue,sSize; };\n";
    static constexpr const char* kRoom=R"(
in vec2 vUv; layout(location=0) out vec4 o;
#define NONE int(sSize.z)
const vec3 REDDY=vec3(1.,.36,.13), BLUEY=vec3(.62,.78,1.);
float dots(vec2 q){ return fract(52.9829189*fract(dot(q,vec2(.06711056,.00583715)))); }
float fbm(vec2 q,int s){ return flat2(q.x,q.y,s)*.52+flat2(q.x*2.1+7.,q.y*2.1,s+1)*.27+flat2(q.x*4.3,q.y*4.3+3.,s+2)*.14+flat2(q.x*9.1,q.y*9.1,s+3)*.07; }
float luck2(vec2 i){ return corners(int(i.x),int(i.y),58).x; }
float n3(vec3 q,int s){ return solid(q.x,q.y,q.z,s); }
// The light of each sun at the ocean, and what the sky throws down all round.
vec3 redLight(){ return REDDY*3.1*sRed.w; }
vec3 blueLight(){ return BLUEY*3.6*sBlue.w; }
vec3 dome(){ return vec3(.250,.105,.110)*sRed.w+vec3(.215,.265,.390)*sBlue.w+vec3(.010,.009,.016); }
// The sky: thick and dusty over the horizon, a veil of foam that has flown up, the suns through it.
vec3 sky(vec3 d,bool suns){ float up=max(d.y,0.), low=exp(-up*4.2);
  vec3 L=sRed.w*mix(vec3(.120,.034,.040),vec3(.66,.245,.150),low)+sBlue.w*mix(vec3(.135,.190,.360),vec3(.66,.70,.80),low)+vec3(.006,.006,.012)*(1.+2.*low);
  vec2 q=d.xz/(up+.16)*.55+vec2(pWhen.x*.0009,0.); q+=(vec2(fbm(q*.7,60),fbm(q*.7+9.,64))-.5)*1.3; float veil=smoothstep(.36,.74,fbm(q*vec2(1.,1.9),70)); L*=.80+.52*veil*smoothstep(.0,.16,up);
  float a=max(dot(d,sRed.xyz),0.), b=max(dot(d,sBlue.xyz),0.); L+=sRed.w*(vec3(1.,.24,.08)*(.42*pow(a,12.)+.55*pow(a,140.)))+sBlue.w*vec3(.72,.84,1.)*(.35*pow(b,18.)+1.2*pow(b,240.));
  if(suns){ L+=sRed.w*vec3(2.4,.40,.08)*smoothstep(.99925,.99945,a)*(.75+.25*veil); L+=sBlue.w*vec3(13.,16.,21.)*smoothstep(.99988,.99994,b); } return L; }
vec3 mirror(vec3 d,float rough){ d.y=abs(d.y); return mix(sky(normalize(d+vec3(0.,.04+rough*.35,0.)),false),dome(),rough*.6); }
// How many layers of the stirring are wider than a pixel.
float folds(float px){ return clamp(5.+log(230.*1.2/max(px*7.,.02))/log(1.46)-4.,4.,float(FOLDS)); }
struct Met { float t; float what; float part; bool hit; };
Met march(vec3 e,vec3 d,float far,float jit){ Met m; m.hit=false; m.what=0.; m.part=0.; float t=.2+jit*.4, was=0.; vec4 q=vec4(0.); for(int i=0;i<STEPS+NONE;i++){ vec3 p=e+d*t; if(p.y>380.&&d.y>0.&&t>300.&&(p.y>1500.||length(p.xz)>400.)&&length(p.xz-vec2(3900.,-5200.))>1300.&&dot(p.xz-vec2(3900.,-5200.),d.xz)>0.) break; rPixel=t*sSize.x; q=nearestOf(p); float near=max(t*sSize.x*.6,.015); if(q.x<near){ m.hit=true; m.what=q.y; m.part=q.z; break; } was=q.x; t+=max(q.x,near*.7); if(t>far) break; } if(!m.hit&&t<far&&q.x<t*.004+.3){ m.hit=true; m.what=q.y; m.part=q.z; } m.t=t; return m; }
vec3 normalOf(vec3 p,float px,float what){ float e=max(px*.8,.02); vec2 k=vec2(1.,-1.); vec3 g=vec3(0.); for(int i=0;i<4+NONE;i++){ vec3 a=i==0?k.xyy:i==1?k.yyx:i==2?k.yxy:k.xxx; g+=a*nearestOf(p+a*e).x; } return normalize(g); }
// Light that gets past what stands about: to the sun, and from the sky.
float shade(vec3 p,vec3 to,float jit){ float s=1., t=3.+jit*5.; for(int i=0;i<26+NONE;i++){ vec3 q=p+to*t; if(q.y>1500.) break; float r=min(station(q),symmetriad(q)); if(q.y<240.) r=min(r,min(mimoid(q),extensor(q))); s=min(s,.5+.5*r/(t*.035)); if(s<=0.) break; t+=clamp(r,3.,260.); if(t>4200.) break; } s=clamp(s,0.,1.); return s*s*(3.-2.*s); }
float open_(vec3 p,vec3 n,float wide){ float a=0., k=1.; for(int i=1;i<5+NONE;i++){ float h=wide*float(i)*float(i)*.25; a+=max(h-room(p+n*h)*1.5,0.)*k/h; k*=.62; } return clamp(1.-a*.42,0.,1.); }
vec3 bend(vec3 p,vec3 n,float f,float tall,int s){ float e=.18; float h=n3(p*f,s); vec3 g=vec3(n3(p*f+vec3(e,0.,0.),s),n3(p*f+vec3(0.,e,0.),s),n3(p*f+vec3(0.,0.,e),s))-h; g/=e; g-=n*dot(g,n); return normalize(n-g*tall); }
// The ocean. It is like ink under a skin of metal dust: the dust lies along the way the liquid slides, so whole sheets of it flash and go dark. Foam gathers in the creases.
vec3 ocean(vec3 p,vec3 d,float px,float jit,float beside){
  float n=folds(px/sqrt(max(-d.y,.03))); float e=max(px*.9,.03); vec4 q=plasmAt(p.x,p.z,n); float hx=plasmAt(p.x+e,p.z,n).z, hz=plasmAt(p.x,p.z+e,n).z; vec3 N=normalize(vec3(q.z-hx,e,q.z-hz)); vec3 wide=normalize(vec3(plasm(p.x,p.z)-plasm(p.x+9.,p.z),9.,plasm(p.x,p.z)-plasm(p.x,p.z+9.)));
  float near=1.-smoothstep(.02,.35,px), mid=1.-smoothstep(.6,7.,px);
  // Threads drawn out by the stirring.
  float a=flat2(q.x*1.7,q.y*1.7,3), b=flat2(q.x*5.1+a*2.,q.y*2.3-a,17), c=flat2(q.x*11.-b*3.,q.y*19.+a*4.,29), f=flat2(q.x*47.+c*3.,q.y*61.-b*5.,41); float thread=a*.34+b*.32+mix(.5,c,mid)*.22+mix(.5,f,near)*.12;
  float crease=clamp(q.w*.42,0.,1.), skin=(.30+.70*smoothstep(.40,.72,thread+(b-.5)*.30))*(1.-.5*crease), ochre=smoothstep(.58,.80,a*.6+c*.4);
  vec3 lean=normalize(N+vec3(b-.5,0.,a-.5)*.9+vec3(c-.5,0.,b-c)*.9*mid+vec3(f-.5,0.,c-f)*.5*near);
  vec3 ink=vec3(.0065,.0055,.0095), dust=mix(mix(vec3(.24,.22,.30),vec3(.60,.56,.62),smoothstep(.35,.68,thread)),vec3(.52,.42,.38),ochre*.6);
  float up=max(-dot(d,N),0.), fr=.04+.96*pow(1.-up,5.); vec3 M=normalize(mix(N,wide,.25)), R=reflect(d,M);
  float hollow=clamp(.75+(q.z-plasm(p.x,p.z))*.06-crease*.55,.10,1.);
  float sh=1.; if(sRed.w>.01||sBlue.w>.01) sh=shade(p+vec3(0.,1.5,0.),sRed.w>=sBlue.w?sRed.xyz:sBlue.xyz,jit);
  // The body: black, a little of the light comes back out of it, wine red where a fold is thin.
  vec3 L=dome()*(ink*3.+dust*skin*.055)*hollow;
  for(int i=0;i<2+NONE;i++){ vec3 to=i==0?sRed.xyz:sBlue.xyz, l=i==0?redLight():blueLight(); if(i==0?sRed.w<=0.:sBlue.w<=0.) continue; vec3 h=normalize(to-d); float nl=max(dot(N,to),0.), sheet=pow(max(dot(lean,h),0.),22.), glint=pow(max(dot(N,h),0.),420.), wideGlint=pow(max(dot(N,h),0.),60.);
    L+=l*sh*(dust*skin*(.030*nl+.30*sheet)+ink*nl*2.+(vec3(2.6)*glint+.16*wideGlint)*hollow); float thin=pow(max(dot(d,to),0.),4.)*smoothstep(-4.,26.,q.z)*(1.-up); L+=l*vec3(.30,.05,.10)*thin*.30*sh; }
  // The metal in its skin throws the sky back even where one looks straight down on it, by its own lie; between its threads it is a mirror only at a slant.
  vec3 T=reflect(d,normalize(mix(N,lean,.55))); L+=mirror(R,.10)*fr*hollow+mirror(T,.45)*dust*skin*(.10+.30*(1.-up))*hollow;
  // Foam: threads of bubbles along some creases and a crowd of them round what stands in it, dirty pink.
  float foam=smoothstep(.80,1.25,crease*(.55+1.0*c)+(a-.5)*.4)*.7*mid; foam=max(foam,(1.-smoothstep(2.,34.,beside+30.*(b-.5)))*.9); if(foam>.01){ float g=flat2(p.x*.9,p.z*.9,51), k=flat2(p.x*4.7,p.z*4.7,53); float cell=mix(.55,g*.45+k*.55,near); foam*=smoothstep(.15,.70,cell+foam*.35); vec3 tone=mix(vec3(.46,.31,.29),vec3(.66,.56,.51),c); vec3 F=dome()*.8*hollow; F+=(redLight()*max(dot(N,sRed.xyz)*.8+.2,0.)+blueLight()*max(dot(N,sBlue.xyz)*.8+.2,0.))*sh*.22; L=mix(L,tone*F,foam); }
  // Its own light, seen when the suns are down: veins along the folds, rose where they are thick.
  float dark=1.-.93*max(sRed.w,sBlue.w), pulse=.55+.45*sin(pWhen.x*.21+a*9.+q.x*.6); vec3 own=mix(vec3(.10,.16,.95),vec3(.85,.16,.62),smoothstep(.35,.7,a))*(pow(crease,2.2)*.75+pow(1.-abs(thread*2.-1.),26.)*.8)*pulse; L+=own*dark*dark*.42;
  return L; }
vec3 flesh(vec3 p,vec3 d,vec3 n,vec3 tone,vec3 deep,float ao,float sh,float thin){ vec3 L=tone*dome()*(.30+.70*ao)*(.62+.38*n.y); for(int i=0;i<2+NONE;i++){ vec3 to=i==0?sRed.xyz:sBlue.xyz, l=i==0?redLight():blueLight(); float w=i==0?sRed.w:sBlue.w; if(w<=0.) continue; float c=dot(n,to); L+=l*.318*tone*max(c*.78+.22,0.)*sh; L+=l*deep*(.10+.9*thin)*pow(max(dot(d,to)*.5+.5,0.),3.)*.35*(.4+.6*ao); vec3 h=normalize(to-d); L+=l*.05*pow(max(dot(n,h),0.),38.)*sh; } return L; }
vec3 metal(vec3 p,vec3 d,vec3 n,float px,float ao,float sh){ vec3 q=p-vec3(0.,640.,0.); float r=length(q.xz), a=atan(q.z,q.x); vec2 u=abs(n.y)>.6?vec2(r,a*48.):vec2(a*max(r,6.),q.y*1.); vec2 g=abs(n.y)>.6?vec2(6.5,7.54):vec2(5.2,2.8); vec2 c=u/g, i=floor(c), k=abs(c-i-.5); float one=luck2(i), seam=smoothstep(.5-max(.012,px/g.x),.5,max(k.x,k.y));
  float dirt=n3(q*.11,7)*.6+n3(q*vec3(.9,.16,.9),19)*.4; vec3 tone=mix(vec3(.44,.45,.46),vec3(.60,.60,.58),one)*(.62+.62*dirt); float rust=smoothstep(.56,.74,dirt+.16*one); tone=mix(tone,vec3(.30,.17,.10),rust*.55); tone*=1.-.55*seam;
  vec3 L=tone*dome()*(.25+.75*ao)*1.05; for(int j=0;j<2+NONE;j++){ vec3 to=j==0?sRed.xyz:sBlue.xyz, l=j==0?redLight():blueLight(); float w=j==0?sRed.w:sBlue.w; if(w<=0.) continue; vec3 h=normalize(to-d); L+=l*sh*(tone*.30*max(dot(n,to),0.)+.35*pow(max(dot(n,h),0.),46.)*(1.-rust)); } L+=mirror(reflect(d,n),.35)*(.10+.6*pow(1.-max(-dot(d,n),0.),4.))*ao*(1.-rust*.7);
  // Windows: a belt round the rim, two rows round the middle.
  if(abs(n.y)<.55&&r>16.){ float row=r>90.?abs(q.y-1.9)-.62:min(abs(q.y-7.6)-.55,abs(q.y-10.)-.55); float w=a*r/2.6, x=abs(fract(w)-.5)*2.6-.85; float in_=(1.-smoothstep(-px,px,row))*(1.-smoothstep(-px,px,x)); float lit_=step(.42,luck2(vec2(floor(w),floor(q.y*.4)))); L=mix(L,mirror(reflect(d,n),.05)*.5+vec3(1.,.74,.42)*lit_*1.5,in_); }
  return L; }
void main(){
  vec2 c=(vUv*2.-1.-uLens.zw)*uLens.xy; vec3 d=normalize(uX.xyz*c.x+uY.xyz*c.y-uZ.xyz), e=sEye.xyz; float jit=dots(gl_FragCoord.xy+sSize.y*5.588), far=15000.;
  Met m=march(e,d,far,jit); vec3 L; float t=m.t;
  if(m.hit){ vec3 p=e+d*t; float px=t*sSize.x; rPixel=px;
    if(m.what<.5) L=ocean(p,d,px,jit,max(m.part,0.));
    else { vec3 n=normalOf(p,px,m.what); bool built=m.what>3.5; float ao=open_(p,n,built?5.:m.what>2.5?26.:22.), sh=shade(p+n*(built?.6:3.),sRed.w>=sBlue.w?sRed.xyz:sBlue.xyz,jit);
      if(built) L=metal(p,d,n,px,ao,sh);
      else { float near=1.-smoothstep(.05,.8,px); if(near>0.) n=bend(p,n,1.7,(m.what>1.5&&m.what<2.5?.10:.35)*near,33); n=bend(p,n,.22,(m.what>1.5&&m.what<2.5?.16:.42)*(1.-smoothstep(1.,6.,px)),21); float a=n3(p*.021,3), b=n3(p*.17,13), k=mix(.5,n3(p*2.3,27),near); float low=smoothstep(60.,-5.,p.y);
        vec3 tone, deep; float thin=.15;
        if(m.what<1.5){ tone=mix(vec3(.62,.47,.36),vec3(.80,.70,.58),a*.5+b*.5)*(.72+.5*k); tone=mix(tone,vec3(.42,.20,.19),smoothstep(.75,.2,ao)*.6); deep=vec3(.50,.20,.14); }
        else if(m.what<2.5){ tone=mix(vec3(.34,.20,.26),vec3(.58,.44,.46),a*.6+b*.4)*(.8+.4*k); deep=vec3(.48,.17,.22); thin=.42+.30*smoothstep(20.,120.,p.y)*b; }
        else { tone=mix(vec3(.70,.66,.66),vec3(.86,.80,.74),a)*(.82+.32*b); deep=vec3(.45,.30,.42); thin=.3; }
        L=flesh(p,d,n,tone,deep,ao,sh,thin); if(m.what>2.5) L+=mix(vec3(.55,.20,.75),vec3(.20,.42,1.),a)*(1.-ao)*(.05+.55*(1.-max(sRed.w,sBlue.w)));
        L=mix(L,tone*.5*dome(),low*.25); } }
    // Thick air: more of it low over the ocean.
    float y0=max(e.y,0.), y1=max(p.y,0.), H=420., k=abs(y1-y0)<1.?exp(-y0/H):(exp(-min(y0,y1)/H)-exp(-max(y0,y1)/H))*H/abs(y1-y0); float lost=t*(1./16000.+k/8500.); vec3 fog=sky(normalize(vec3(d.x,max(d.y,.015),d.z)),false); lost=1.-exp(-lost); lost=max(lost,smoothstep(9000.,15000.,t)); L=mix(L,fog,lost);
  } else { L=sky(d.y<0.?normalize(vec3(d.x,.01,d.z)):d,true); }
  L*=sSize.w; L/=1.+.22*max(L.r,max(L.g,L.b)); L+=(jit-.5)*.0012; o=vec4(rtsEncodeScene(max(L,vec3(0.)))*sEye.w,sEye.w); }
)";
    static constexpr const char* kGlobe=R"(
in vec2 vUv; layout(location=0) out vec4 o;
float dots(vec2 q){ return fract(52.9829189*fract(dot(q,vec2(.06711056,.00583715)))); }
vec3 spin(vec3 p,vec3 a,float t){ float c=cos(t), s=sin(t); return p*c+cross(a,p)*s+a*dot(a,p)*(1.-c); }
// The same stirring on a ball: layers slide along it, each finer than the last. xyz: where the liquid has come from, w: how near a crease; high: relief.
vec4 stirred(vec3 p,float layers,out float high){ high=0.;
  for(int i=0;i<7;i++){ vec4 l=corners(i*7+1,i*3+2,61), m=corners(i*5+3,i*11+1,62); vec3 a=normalize(l.xyz-.5); float w=.10+.20*m.w, r=1.-dot(p,a); p=spin(p,a,(m.x>.5?1.:-1.)*(2.2+2.6*m.y)*exp(-r/(w*w))); high-=1.2*exp(-r/(w*w*.05)); }
  vec3 a=normalize(vec3(.8,.5,.33)), b=normalize(vec3(-.5,.8,.0)), q=p*3.6; float f=1., crease=0., k=1.;
  for(int i=0;i<16;i++){ float w=min(layers-float(i),1.); if(w<=0.) break; float t=f*dot(q,a)+pWhen.x*(.004+.0016*float(i))+float(i)*1.9; q+=b*(.74*w/f)*sin(t); float e=abs(cos(t*.5+.6)); high+=w*(e-.6366)/f; crease+=w*(1.-e)*(1.-e)*k; vec3 n=normalize(a*.41+cross(a,b)*.83+b*.38), c=normalize(cross(n,a)); a=n; b=c; f*=1.42; k*=.86; }
  return vec4(q,crease); }
void main(){
  vec2 c=(vUv*2.-1.-uLens.zw)*uLens.xy; vec3 d=normalize(uX.xyz*c.x+uY.xyz*c.y-uZ.xyz), e=sEye.xyz; float jit=dots(gl_FragCoord.xy+sSize.y*5.588); vec3 L=vec3(0.);
  float b=dot(e,d), h=b*b-dot(e,e)+1., near=sqrt(max(dot(e,e)-b*b,0.)); bool on=h>0.&&b<0.;
  vec2 s=d.xz/(abs(d.y)+.6)*340.; vec2 g=floor(s); vec4 l=corners(int(g.x),int(g.y),63); if(!on&&l.x>.985){ vec2 v=s-g-.2-.6*l.yz; L+=vec3(.9,.92,1.)*smoothstep(.10,.0,length(v))*l.w*1.3; }
  float day=0.;
  if(on){ float t=-b-sqrt(h); vec3 p=e+d*t, n=normalize(p); float px=t*sSize.x, slant=max(-dot(n,d),.06), layers=clamp(2.+log(1./(px*3.2/sqrt(slant)))/log(1.42),3.,15.), hi, hx, hz; vec4 q=stirred(p,layers,hi);
    vec3 a=normalize(cross(n,vec3(.31,.94,.13))), u=cross(n,a); float step_=max(px*1.4,.0012); stirred(normalize(p+a*step_),layers,hx); stirred(normalize(p+u*step_),layers,hz); vec3 N=normalize(n-(a*(hx-hi)+u*(hz-hi))*.0075/step_*(.35+.65*slant));
    float k1=solid(q.x*1.3,q.y*1.3,q.z*1.3,5), k2=solid(q.x*4.3,q.y*2.1,q.z*3.1,17), k3=solid(q.x*9.,q.y*13.,q.z*7.,29), thread=k1*.42+k2*.34+k3*.24, crease=clamp(q.w*.36,0.,1.);
    vec3 dust=mix(mix(vec3(.10,.085,.15),vec3(.46,.40,.52),smoothstep(.34,.66,thread)),vec3(.50,.33,.30),smoothstep(.55,.75,k1*.6+k3*.4)*.7), lean=normalize(N+(a*(k2-.5)+u*(k3-.5))*.55);
    for(int i=0;i<2;i++){ vec3 to=i==0?sRed.xyz:sBlue.xyz, li=i==0?vec3(1.,.40,.17)*2.3:vec3(.62,.78,1.)*2.6; float m=dot(n,to), lit=smoothstep(-.12,.30,m); day=max(day,lit); if(lit<=0.) continue; vec3 half_=normalize(to-d); li*=mix(vec3(1.,.42,.22),vec3(1.),smoothstep(-.05,.45,m)); L+=li*lit*(dust*(.10+.34*max(dot(N,to),0.))+dust*.75*pow(max(dot(lean,half_),0.),9.)+.34*pow(max(dot(N,half_),0.),70.)); }
    float pulse=.6+.4*sin(pWhen.x*.05+k1*11.+q.x); vec3 own=mix(vec3(.07,.13,1.),vec3(.92,.16,.62),smoothstep(.36,.66,k1))*(pow(crease,2.)*1.0+pow(1.-abs(thread*2.-1.),22.)*1.15)*pulse+mix(vec3(.05,.03,.16),vec3(.16,.03,.12),k1); L=L*(1.-.3*crease)+own*mix(.62,.16,day);
    float rim=pow(1.-slant,3.); L=mix(L,mix(vec3(.16,.09,.42),vec3(.62,.36,.60),day),rim*.62); }
  // Thin air over it, and veils of light that rise from the ocean and lean with its stirring.
  float from=on?max(-b-sqrt(max(b*b-dot(e,e)+1.0484,0.)),0.):-b-sqrt(max(b*b-dot(e,e)+1.0484,0.)), to_=on?-b-sqrt(h):-b+sqrt(max(b*b-dot(e,e)+1.0484,0.)); if(near<1.0239&&b<0.||on){ float span=(to_-from)/22.; vec3 sum=vec3(0.); for(int i=0;i<22;i++){ vec3 p=e+d*(from+span*(float(i)+jit)); float r=length(p), y=(r-1.)/.024; if(y>1.||y<0.) continue; vec3 n=p/r, q=n*7.; q+=1.3*vec3(sin(q.y*1.7+1.),sin(q.z*1.5+pWhen.x*.004),sin(q.x*1.9))*.6; float v=1.-abs(solid(q.x*1.6+y*.8,q.y*1.6,q.z*1.6+y*.5,8)*2.-1.), w=1.-abs(solid(q.x*5.+y*2.,q.y*5.,q.z*5.,21)*2.-1.); float veil=pow(v,14.)*(.35+.65*w*w)*(1.-y)*smoothstep(0.,.08,y);
      float sun=max(smoothstep(-.2,.25,dot(n,sRed.xyz)),smoothstep(-.2,.25,dot(n,sBlue.xyz))); vec3 air=vec3(.16,.09,.42)*.4+vec3(.72,.44,.66)*sun*1.5; sum+=air*exp(-y*6.)*2.2+mix(vec3(.30,.26,1.),vec3(1.,.30,.78),v*w)*veil*30.*(1.-.55*sun); } L+=sum*span*.62; }
  L/=1.+.22*max(L.r,max(L.g,L.b)); L+=(jit-.5)*.0012; o=vec4(rtsEncodeScene(max(L,vec3(0.))),1.); }
)";
};
} // namespace genesis::world
