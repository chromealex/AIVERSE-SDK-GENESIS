#pragma once
// The picture of the ocean of Orthea (OrtheaField.h): rays through its field, no meshes. Two suns, an amber one and a white one, light it by turns.
#include "OrtheaField.h"
#include "Layer.h"
#include "Volume.h"

namespace genesis::world {

class OrtheaLayer {
public:
    /// What the picture is taken from: metres of the field, radians (heading from +x towards +z), and the light. amber, white: how high each sun stands, radians, and where; below the horizon it is gone.
    struct View { Vec eye{0,20,0}; double heading=0, look=0, seconds=0, grown=1, amberHigh=.3, amberWay=-1.2, whiteHigh=-1, whiteWay=2; };
    bool init(gfx::Device& dev, bool phone=false, bool behind=false) {
        const auto n=[](const char* k, int v) { return std::string("#define ")+k+" "+std::to_string(v)+"\n"; };
        if (!room_.init(dev,"the ocean of Orthea",{std::string(kPlaceGlsl)+kBlock+n("STEPS",phone ? 110 : 210)+n("FOLDS",phone ? 10 : 19)+orthea::kNumbersGlsl+orthea::kOrtheaGlsl+"\n"+kSeen+kRoom,1,1,{gfx::PixelFormat::RGBA8},gfx::BlendMode::Premultiplied,false,false,behind})) return false;
        numbers_=texels(dev);
        return numbers_.valid();
    }
    /// The table of dice both pictures of the planet draw from.
    static gfx::TextureHandle texels(gfx::Device& dev) { const auto t=rime::Numbers::texels(); gfx::TextureDesc d; d.width=rime::Numbers::kWide; d.height=rime::Numbers::kHigh; d.format=gfx::PixelFormat::RGBA8; d.filter=gfx::Filter::Nearest; d.repeat=false; d.data=t.data(); d.label="numbers of Orthea"; return dev.createTexture(d); }
    bool ready(gfx::Device& dev) { return room_.ready(dev); }
    bool broken() const { return room_.broken(); }
    const std::string& error() const { return room_.error(); }
    void prepare(const View& v, const Frame& f, double covers=1) {
        const Vec a{std::cos(v.heading),0,std::sin(v.heading)}, up{0,1,0}, right{-std::sin(v.heading),0,std::cos(v.heading)}, back=(a*std::cos(v.look)+up*std::sin(v.look))*-1.;
        Frame g=f; g.turn[0]={1,0,0}; g.turn[1]={0,1,0}; g.turn[2]={0,0,1}; Lens l=Lens::of(g); l.x=right; l.y=planet::cross(back,right); l.z=back;
        const auto pack=[](Vec q, double k) { return float4{float(q.x),float(q.y),float(q.z),float(k)}; }; const auto way=[](double high, double w) { return Vec{std::cos(high)*std::cos(w),std::sin(high),std::cos(high)*std::sin(w)}; };
        const auto risen=[](double high) { const double t=std::clamp((high+.14)/.34,0.,1.); return t*t*(3-2*t); };
        Block& u=u_; u.x=pack(l.x,0); u.y=pack(l.y,0); u.z=pack(l.z,0); std::copy(l.wide,l.wide+4,&u.lens.x); u.eye=pack(v.eye,covers); u.when={float(std::fmod(v.seconds,36000)),float(v.grown),1,0};
        // Under a high sun the eye closes a little, and by the amber one the far white one is weak.
        const auto shut=[](double high) { const double t=std::clamp((high-.35)/.85,0.,1.); return 1-.27*t*t*(3-2*t); }; const double first=risen(v.amberHigh);
        u.amber=pack(way(v.amberHigh,v.amberWay),first*shut(v.amberHigh)); u.white=pack(way(v.whiteHigh,v.whiteWay),risen(v.whiteHigh)*shut(v.whiteHigh)*(1-.72*first)); u.size={float(2*l.wide[1]/f.height),float(std::fmod(f.seconds*60,64)),0,1.f};
    }
    void draw(gfx::Device& dev) { room_.use(dev); dev.setTexture(0,numbers_); dev.setUniforms(0,&u_,sizeof u_); dev.draw(3); }
    void shutdown(gfx::Device& dev) { room_.shutdown(dev); drop(dev,numbers_); }

    struct Block { float4 x, y, z, lens, eye, when, amber, white, size; };
private:
    Program room_; gfx::TextureHandle numbers_; Block u_{};
public:
    static constexpr const char* kBlock="layout(std140) uniform U0 { vec4 uX,uY,uZ,uLens,sEye,pWhen,sAmber,sWhite,sSize; };\n";
    /// The picture is mixed as the eye should see it; a scene kept in half floats goes through the film curve of the renderer afterwards (PrismaShaders.h), so here that curve is undone.
    static constexpr const char* kSeen=R"(
vec3 seen_(vec3 L){
#if AIVERSE_HDR
  vec3 y=rtsSrgbDecode(sqrt(clamp(L,vec3(0.),vec3(.93)))), a=2.43*y-2.51, b=.59*y-.03; return (-b-sqrt(max(b*b-a*y*.56,vec3(0.))))/(2.*a)+max(L-.93,vec3(0.))*3.;
#else
  return rtsEncodeScene(max(L,vec3(0.)));
#endif
}
)";
private:
    static constexpr const char* kRoom=R"(
in vec2 vUv; layout(location=0) out vec4 o;
#define NONE int(sSize.z)
const vec3 AMBER=vec3(1.,.66,.27), WHITE=vec3(.86,.95,1.);
float dots(vec2 q){ return fract(52.9829189*fract(dot(q,vec2(.06711056,.00583715)))); }
float fbm(vec2 q,int s){ return flat2(q.x,q.y,s)*.52+flat2(q.x*2.1+7.,q.y*2.1,s+1)*.27+flat2(q.x*4.3,q.y*4.3+3.,s+2)*.14+flat2(q.x*9.1,q.y*9.1,s+3)*.07; }
float luck2(vec2 i){ return corners(int(i.x),int(i.y),58).x; }
float n3(vec3 q,int s){ return solid(q.x,q.y,q.z,s); }
// The light of each sun at the ocean, and what the sky throws down all round.
vec3 amberLight(){ return AMBER*3.1*sAmber.w; }
vec3 whiteLight(){ return WHITE*3.6*sWhite.w; }
vec3 dome(){ return vec3(.170,.165,.120)*sAmber.w+vec3(.200,.300,.330)*sWhite.w+vec3(.006,.012,.014); }
// The sky: thick and dusty over the horizon, a veil of foam that has flown up, the suns through it.
vec3 sky(vec3 d,bool suns){ float up=max(d.y,0.), low=exp(-up*4.2);
  vec3 L=sAmber.w*mix(vec3(.050,.092,.088),vec3(.64,.45,.21),low)+sWhite.w*mix(vec3(.075,.200,.240),vec3(.60,.74,.74),low)+vec3(.003,.008,.010)*(1.+2.*low);
  vec2 q=d.xz/(up+.16)*.55+vec2(pWhen.x*.0009,0.); q+=(vec2(fbm(q*.7,60),fbm(q*.7+9.,64))-.5)*1.3; float veil=smoothstep(.36,.74,fbm(q*vec2(1.,1.9),70)); L*=.80+.52*veil*smoothstep(.0,.16,up);
  float a=max(dot(d,sAmber.xyz),0.), b=max(dot(d,sWhite.xyz),0.); L+=sAmber.w*(vec3(1.,.55,.18)*(.36*pow(a,12.)+.55*pow(a,140.)))+sWhite.w*vec3(.88,.96,1.)*(.35*pow(b,18.)+1.2*pow(b,240.));
  if(suns){ L+=sAmber.w*vec3(5.,2.5,.70)*smoothstep(.99965,.99976,a)*(.75+.25*veil); L+=sWhite.w*vec3(13.,16.,21.)*smoothstep(.99988,.99994,b); } return L; }
vec3 mirror(vec3 d,float rough){ d.y=abs(d.y); return mix(sky(normalize(d+vec3(0.,.04+rough*.35,0.)),false),dome(),rough*.6); }
// How many layers of the stirring are wider than a pixel.
float folds(float px){ return clamp(5.+log(230.*1.2/max(px*7.,.02))/log(1.46)-4.,4.,float(FOLDS)); }
struct Met { float t; float what; float part; bool hit; };
Met march(vec3 e,vec3 d,float far,float jit){ Met m; m.hit=false; m.what=0.; m.part=0.; float t=.2+jit*.4, was=0.; vec4 q=vec4(0.); for(int i=0;i<STEPS+NONE;i++){ vec3 p=e+d*t; if(p.y>1440.&&d.y>0.) break; rPixel=t*sSize.x; q=nearestOf(p); float near=max(t*sSize.x*.6,.015); if(q.x<near){ m.hit=true; m.what=q.y; m.part=q.z; break; } was=q.x; t+=max(q.x,near*.7); if(t>far) break; } if(!m.hit&&t<far&&q.x<t*.004+.3){ m.hit=true; m.what=q.y; m.part=q.z; } m.t=t; return m; }
vec3 normalOf(vec3 p,float px,float what){ float e=max(px*.8,.02); vec2 k=vec2(1.,-1.); vec3 g=vec3(0.); for(int i=0;i<4+NONE;i++){ vec3 a=i==0?k.xyy:i==1?k.yyx:i==2?k.yxy:k.xxx; g+=a*nearestOf(p+a*e).x; } return normalize(g); }
// Light that gets past what stands about: to the sun, and from the sky.
float shade(vec3 p,vec3 to,float jit){ float s=1., t=3.+jit*5.; for(int i=0;i<26+NONE;i++){ vec3 q=p+to*t; if(q.y>1500.) break; float r=min(station(q),min(columns(q),min(crown(q),loops(q)))); s=min(s,.5+.5*r/(t*.035)); if(s<=0.) break; t+=clamp(r,3.,260.); if(t>4200.) break; } s=clamp(s,0.,1.); return s*s*(3.-2.*s); }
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
  vec3 ink=vec3(.0045,.0075,.0080), dust=mix(mix(vec3(.15,.22,.23),vec3(.56,.60,.57),smoothstep(.35,.68,thread)),vec3(.50,.38,.20),ochre*.55);
  float up=max(-dot(d,N),0.), fr=.04+.96*pow(1.-up,5.); vec3 M=normalize(mix(N,wide,.25)), R=reflect(d,M);
  float hollow=clamp(.75+(q.z-plasm(p.x,p.z))*.06-crease*.55,.10,1.);
  float sh=1.; if(sAmber.w>.01||sWhite.w>.01) sh=shade(p+vec3(0.,1.5,0.),sAmber.w>=sWhite.w?sAmber.xyz:sWhite.xyz,jit);
  // The body: black, a little of the light comes back out of it, bottle green where a fold is thin.
  vec3 L=dome()*(ink*3.+dust*skin*.055)*hollow;
  for(int i=0;i<2+NONE;i++){ vec3 to=i==0?sAmber.xyz:sWhite.xyz, l=i==0?amberLight():whiteLight(); if(i==0?sAmber.w<=0.:sWhite.w<=0.) continue; vec3 h=normalize(to-d); float nl=max(dot(N,to),0.), sheet=pow(max(dot(lean,h),0.),22.), glint=pow(max(dot(N,h),0.),420.), wideGlint=pow(max(dot(N,h),0.),60.);
    L+=l*sh*(dust*skin*(.030*nl+.30*sheet)+ink*nl*2.+(vec3(2.6)*glint+.16*wideGlint)*hollow); float thin=pow(max(dot(d,to),0.),4.)*smoothstep(-4.,26.,q.z)*(1.-up); L+=l*vec3(.05,.26,.17)*thin*.30*sh; }
  // The metal in its skin throws the sky back even where one looks straight down on it, by its own lie; between its threads it is a mirror only at a slant.
  vec3 T=reflect(d,normalize(mix(N,lean,.55))); L+=mirror(R,.10)*fr*hollow+mirror(T,.45)*dust*skin*(.10+.30*(1.-up))*hollow;
  // Foam: threads of bubbles along some creases and a crowd of them round what stands in it, pale as milk.
  float foam=smoothstep(.80,1.25,crease*(.55+1.0*c)+(a-.5)*.4)*.7*mid; foam=max(foam,(1.-smoothstep(2.,34.,beside+30.*(b-.5)))*.9); if(foam>.01){ float g=flat2(p.x*.9,p.z*.9,51), k=flat2(p.x*4.7,p.z*4.7,53); float cell=mix(.55,g*.45+k*.55,near); foam*=smoothstep(.15,.70,cell+foam*.35); vec3 tone=mix(vec3(.40,.44,.39),vec3(.68,.70,.62),c); vec3 F=dome()*.8*hollow; F+=(amberLight()*max(dot(N,sAmber.xyz)*.8+.2,0.)+whiteLight()*max(dot(N,sWhite.xyz)*.8+.2,0.))*sh*.22; L=mix(L,tone*F,foam); }
  // Its own light, seen when the suns are down: veins along the folds, gold where they are thick.
  float dark=1.-.93*max(sAmber.w,sWhite.w), pulse=.55+.45*sin(pWhen.x*.21+a*9.+q.x*.6); vec3 own=mix(vec3(.03,.72,.62),vec3(.95,.60,.10),smoothstep(.45,.75,a))*(pow(crease,2.2)*.75+pow(1.-abs(thread*2.-1.),26.)*.8)*pulse; L+=own*dark*dark*.42;
  return L; }
vec3 flesh(vec3 p,vec3 d,vec3 n,vec3 tone,vec3 deep,float ao,float sh,float thin){ vec3 L=tone*dome()*(.30+.70*ao)*(.62+.38*n.y); for(int i=0;i<2+NONE;i++){ vec3 to=i==0?sAmber.xyz:sWhite.xyz, l=i==0?amberLight():whiteLight(); float w=i==0?sAmber.w:sWhite.w; if(w<=0.) continue; float c=dot(n,to); L+=l*.318*tone*max(c*.78+.22,0.)*sh; L+=l*deep*(.10+.9*thin)*pow(max(dot(d,to)*.5+.5,0.),3.)*.35*(.4+.6*ao); vec3 h=normalize(to-d); L+=l*.05*pow(max(dot(n,h),0.),38.)*sh; } return L; }
vec3 metal(vec3 p,vec3 d,vec3 n,float px,float ao,float sh){ vec3 q=p-vec3(0.,640.,0.), an=abs(n); vec2 u=an.y>.6?q.xz:an.x>an.z?q.zy:q.xy, g=vec2(5.2,3.), c=u/g, i=floor(c), k=abs(c-i-.5); float one=luck2(i+vec2(40.,60.)), seam=smoothstep(.5-max(.012,px/g.x),.5,max(k.x,k.y));
  float dirt=n3(q*.11,7)*.6+n3(q*vec3(.9,.16,.9),19)*.4; vec3 tone=mix(vec3(.50,.52,.50),vec3(.66,.66,.61),one)*(.62+.62*dirt); float rust=smoothstep(.60,.78,dirt+.12*one); tone=mix(tone,vec3(.14,.30,.26),rust*.6); tone*=1.-.55*seam; bool fin=abs(q.x)>44.5&&q.y>0.&&abs(q.z)<.8; if(fin) tone=vec3(.035,.045,.06)+.05*step(.44,abs(fract(q.y*.5)-.5));
  vec3 L=tone*dome()*(.25+.75*ao)*1.05; for(int j=0;j<2+NONE;j++){ vec3 to=j==0?sAmber.xyz:sWhite.xyz, l=j==0?amberLight():whiteLight(); float w=j==0?sAmber.w:sWhite.w; if(w<=0.) continue; vec3 h=normalize(to-d); L+=l*sh*(tone*.30*max(dot(n,to),0.)+.35*pow(max(dot(n,h),0.),46.)*(1.-rust)); } L+=mirror(reflect(d,n),.35)*(.10+.6*pow(1.-max(-dot(d,n),0.),4.))*ao*(1.-rust*.7);
  // Windows: storey over storey up both blades, narrow ones round the bow.
  if(an.y<.5&&!fin&&q.y>-30.&&q.y<150.&&abs(abs(q.x)-36.)<9.){ float row=abs(fract(q.y/4.)-.5)*4.-.60, w=an.x>an.z?q.z:q.x, x=abs(fract(w/1.9)-.5)*1.9-.52; float in_=(1.-smoothstep(-px,px,row))*(1.-smoothstep(-px,px,x))*step(.16,luck2(vec2(floor(q.y/4.)+30.,n.x>0.?3.:7.))); float lit_=step(.50,luck2(vec2(floor(w/1.9)+40.,floor(q.y/4.)+44.))); L=mix(L,mirror(reflect(d,n),.05)*.5+vec3(1.,.80,.50)*lit_*1.4,in_); }
  return L; }
void main(){
  vec2 c=(vUv*2.-1.-uLens.zw)*uLens.xy; vec3 d=normalize(uX.xyz*c.x+uY.xyz*c.y-uZ.xyz), e=sEye.xyz; float jit=dots(gl_FragCoord.xy+sSize.y*5.588), far=15000.;
  Met m=march(e,d,far,jit); vec3 L; float t=m.t;
  if(m.hit){ vec3 p=e+d*t; float px=t*sSize.x; rPixel=px;
    if(m.what<.5) L=ocean(p,d,px,jit,max(m.part,0.));
    else { vec3 n=normalOf(p,px,m.what); bool built=m.what>3.5; float ao=open_(p,n,built?5.:m.what>2.5?26.:22.), sh=shade(p+n*(built?.6:3.),sAmber.w>=sWhite.w?sAmber.xyz:sWhite.xyz,jit);
      if(built) L=metal(p,d,n,px,ao,sh);
      else { // The crown is the black liquid itself, mirror smooth; ropes and columns let light through.
        float near=1.-smoothstep(.05,.8,px); if(m.what>1.5) n=bend(p,n,.05,.35*(1.-smoothstep(4.,20.,px)),21); if(near>0.) n=bend(p,n,.7,.08*near,33); float a=n3(p*.021,3), b=n3(p*vec3(.12,.03,.12),13), up=max(-dot(d,n),0.), fr=pow(1.-up,4.), low=smoothstep(70.,-5.,p.y), night=1.-max(sAmber.w,sWhite.w);
        // Columns are clear like thick glass: the sky comes through them bent and greener where they are thick. Ropes are dark liquid drawn thin, with molten threads inside.
        bool rope=m.what>1.5&&m.what<2.5, glass=m.what>2.5; vec3 tone=m.what<1.5?mix(vec3(.018,.026,.028),vec3(.06,.075,.07),b):rope?mix(vec3(.050,.034,.022),vec3(.16,.10,.055),b):vec3(.035,.075,.060), deep=m.what<1.5?vec3(.02,.09,.07):rope?vec3(.80,.34,.08):vec3(.10,.55,.36); float thin=m.what<1.5?.05:rope?.30+.4*fr:.25+.5*fr;
        L=flesh(p,d,n,tone,deep,ao,sh,thin); vec3 R=reflect(d,n); float gloss=glass?.06+.80*fr:.34+.6*fr; L+=mirror(R,.08)*gloss*(.25+.75*ao)*(R.y<0.?.45:1.); vec3 h1=normalize(sAmber.xyz-d), h2=normalize(sWhite.xyz-d); L+=(amberLight()*pow(max(dot(n,h1),0.),260.)+whiteLight()*pow(max(dot(n,h2),0.),260.))*1.6*sh;
        if(glass){ vec3 T=normalize(d-n*.55*(1.-up*.6)), below=sky(normalize(vec3(T.x,.02,T.z)),false)*.30+vec3(.004,.012,.011); vec3 seen=mix(below,sky(normalize(vec3(T.x,max(T.y,.01),T.z)),false),smoothstep(-.16,.12,T.y)); float deepness=pow(up,.8); seen*=exp(-vec3(2.6,.70,1.25)*deepness*(.8+.9*a)); L=L*.55+seen*(1.-fr)*.95; }
        float run=smoothstep(.34,1.02,n3(vec3(p.x*.030,p.y*.014-pWhen.x*.10,p.z*.030),37)*.6+n3(vec3(p.x*.15,p.y*.04-pWhen.x*.16,p.z*.15),39)*.45), core=pow(up,2.5);
        vec3 own=m.what<1.5?vec3(.03,.80,.66)*pow(max(b*1.5-.35,0.),3.)*.28*night:rope?vec3(1.,.42,.07)*(run*1.5+.05)*(.25+.75*core)*(.45+.9*night):mix(vec3(.02,.62,.48),vec3(.95,.62,.14),smoothstep(.25,1.05,n3(vec3(p.x*.008,p.y*.006-pWhen.x*.035,p.z*.008),3)*.8+.25*core))*(core*.55+.45*core*core*core)*(.45+.75*n3(vec3(p.x*.02,p.y*.012-pWhen.x*.06,p.z*.02),7))*(.05+.80*night); L+=own; L=mix(L,ocean(vec3(p.x,min(p.y,plasm(p.x,p.z)),p.z),d,px,jit,60.),low*.35*step(p.y,40.)); } }
    // Thick air: more of it low over the ocean.
    float y0=max(e.y,0.), y1=max(p.y,0.), H=420., k=abs(y1-y0)<1.?exp(-y0/H):(exp(-min(y0,y1)/H)-exp(-max(y0,y1)/H))*H/abs(y1-y0); float lost=t*(1./16000.+k/8500.)*mix(1.,.42,smoothstep(700.,2300.,e.y));      // from above one looks through the haze, not along it
     vec3 fog=sky(normalize(vec3(d.x,max(d.y,.015),d.z)),false); lost=1.-exp(-lost); lost=max(lost,smoothstep(9000.,15000.,t)); L=mix(L,fog,lost);
  } else { L=sky(d.y<0.?normalize(vec3(d.x,.01,d.z)):d,true); }
  L*=sSize.w; L/=1.+.22*max(L.r,max(L.g,L.b)); L+=(jit-.5)*.0012; o=vec4(seen_(L)*sEye.w,sEye.w); }
)";
};

/// Orthea from space, drawn as a ball of its own instead of ground, sea and air: currents of the liquid by day, their light by night, veils of light over the rim.
/// Its room takes over under orthea::Way::kTop.
class OrtheaBall final : public Layer {
public:
    explicit OrtheaBall(bool phone=false) : phone_(phone) {}
    const char* name() const override { return "living ocean"; }
    void set(int body) { if (!has(body)) bodies_.push_back(body); }
    bool has(int body) const { return std::find(bodies_.begin(),bodies_.end(),body)!=bodies_.end(); }
    bool draws(const Frame& f) const { return ok_ && has(f.body); }
    const std::string& error() const { return ball_.error(); }
    bool init(gfx::Device& dev) override {
        ok_=ball_.init(dev,"Orthea from space",{std::string(kPlaceGlsl)+"layout(std140) uniform U0 { vec4 uX,uY,uZ,uLens,sEye,pWhen,sAmber,sWhite,sSize,uClip,nEast,nSouth; };\n"+kLensGlsl+"#define FOLDS "+(phone_ ? "14" : "23")+"\n"+orthea::kNumbersGlsl+orthea::kOrtheaGlsl+"\n"+OrtheaLayer::kSeen+kGlobe,1,1,{gfx::PixelFormat::RGBA8},gfx::BlendMode::Premultiplied,true,true});
        if (ok_) numbers_=OrtheaLayer::texels(dev); return ok_ && numbers_.valid();
    }
    void blend(gfx::Device& dev, const Frame& f) override {
        if (!draws(f)) return; const Lens l=Lens::of(f); const double R=f.radius, r=planet::length(f.eye)/R; const auto pack=[](Vec q, double k) { return float4{float(q.x),float(q.y),float(q.z),float(k)}; };
        // Exposed for itself, for its day is all there is to see: how strong each sun is here does not depend on how wide the scene has opened its eye.
        const auto sun=[&](float3 way, float3 c, double full) { return pack(planet::normalize(f.toBodyAxis(way)),std::clamp((double(c.x)*.35+c.y*.5+c.z*.15)*40,0.,1.)*full); };
        Block u{}; u.x=pack(l.x,0); u.y=pack(l.y,0); u.z=pack(l.z,0); std::copy(l.wide,l.wide+4,&u.lens.x); u.clip={l.clip[0],l.clip[1],float(R),l.clip[3]}; u.eye=pack(f.eye*(1/R),1); const double over=(planet::length(f.eye)-R)/R;
        u.when={float(std::fmod(f.seconds,36000)),0,1,float(over*(r+1))}; u.amber=sun(f.sun,f.sunColor,.55); if (f.moreCount>0) u.white=sun(f.more[0].way,f.more[0].colour,.24); u.size={float(2*l.wide[1]/f.height),float(std::fmod(f.seconds*60,64)),0,1};
        // Low over it the currents are drawn from a flat piece of the ocean, round a place that stays the same while one is near.
        if (over>.06 || planet::dot(planet::normalize(f.eye),near_)<.998) near_=planet::normalize(f.eye); { const Vec east=planet::normalize(planet::cross(std::fabs(near_.y)<.95 ? Vec{0,1,0} : Vec{1,0,0},near_)), south=planet::cross(east,near_); u.east=pack(east,planet::dot(east,f.eye)); u.south=pack(south,planet::dot(south,f.eye)); }
        ball_.use(dev); dev.setTexture(0,numbers_); dev.setUniforms(0,&u,sizeof u); dev.draw(3);
    }
    void shutdown(gfx::Device& dev) override { ball_.shutdown(dev); drop(dev,numbers_); ok_=false; }

private:
    struct Block { float4 x, y, z, lens, eye, when, amber, white, size, clip, east, south; };
    bool phone_=false, ok_=false; Vec near_{0,1,0}; std::vector<int> bodies_; Program ball_; gfx::TextureHandle numbers_;
    static constexpr const char* kGlobe=R"(
in vec2 vUv; layout(location=0) out vec4 o;
float dots(vec2 q){ return fract(52.9829189*fract(dot(q,vec2(.06711056,.00583715)))); }
vec3 spin(vec3 p,vec3 a,float t){ float c=cos(t), s=sin(t); return p*c+cross(a,p)*s+a*dot(a,p)*(1.-c); }
// The same stirring on a ball: layers slide along it, each finer than the last. xyz: where the liquid has come from, w: how near a crease; high: relief.
vec4 stirred(vec3 p,float layers,out float high){ high=0.;
  for(int i=0;i<7;i++){ vec4 l=corners(i*7+1,i*3+2,61), m=corners(i*5+3,i*11+1,62); vec3 a=normalize(l.xyz-.5); float w=.10+.20*m.w, r=1.-dot(p,a); p=spin(p,a,(m.x>.5?1.:-1.)*(2.2+2.6*m.y)*exp(-r/(w*w))); high-=1.2*exp(-r/(w*w*.05)); }
  vec3 a=normalize(vec3(.8,.5,.33)), b=normalize(vec3(-.5,.8,.0)), q=p*3.6; float f=1., crease=0., k=1.;
  for(int i=0;i<24;i++){ float w=min(layers-float(i),1.); if(w<=0.) break; float t=f*dot(q,a)+pWhen.x*(.004+.0016*float(i))+float(i)*1.9; q+=b*(.74*w/f)*sin(t); float e=abs(cos(t*.5+.6)); high+=w*(e-.6366)/f; crease+=w*(1.-e)*(1.-e)*k; vec3 n=normalize(a*.41+cross(a,b)*.83+b*.38), c=normalize(cross(n,a)); a=n; b=c; f*=1.42; k*=.86; }
  return vec4(q,crease); }
void main(){
  vec2 c=(vUv*2.-1.-uLens.zw)*uLens.xy; vec3 d=normalize(uX.xyz*c.x+uY.xyz*c.y-uZ.xyz), e=sEye.xyz; float jit=dots(gl_FragCoord.xy+sSize.y*5.588); vec3 L=vec3(0.);
  float b=dot(e,d), over=pWhen.w, h=b*b-over, near=sqrt(max(over+1.-b*b,0.)); bool on=h>0.&&b<0.;
  float day=0.;
  if(on){ float t=over/(-b+sqrt(h)); vec3 p=e+d*t, n=normalize(p); float px=t*sSize.x, slant=max(-dot(n,d),.06), layers=clamp(2.+log(1./(px*3.2/sqrt(slant)))/log(1.42),3.,float(FOLDS)), hi, hx, hz; vec4 q=stirred(p,layers,hi);
    vec3 a=normalize(cross(n,vec3(.31,.94,.13))), u=cross(n,a); float step_=clamp(px*1.4,2e-5,.0012); stirred(normalize(p+a*step_),layers,hx); stirred(normalize(p+u*step_),layers,hz); vec3 N=normalize(n-(a*(hx-hi)+u*(hz-hi))*.0075/step_*(.35+.65*slant));
    float k1=solid(q.x*1.3,q.y*1.3,q.z*1.3,5), k2=solid(q.x*4.3,q.y*2.1,q.z*3.1,17), k3=solid(q.x*9.,q.y*13.,q.z*7.,29), fine=smoothstep(.012,.002,px), thread=k1*.42+k2*.34+k3*.24+fine*((solid(q.x*41.,q.y*67.,q.z*38.,33)-.5)*.22+smoothstep(.002,.0003,px)*(solid(q.x*190.,q.y*330.,q.z*170.,41)-.5)*.16), crease=clamp(q.w*.36,0.,1.);
    // Under two hundred kilometres: the same folds as in the room below, wide ones first, so that nothing is ever smooth. No derivatives, only a second and a third look beside.
    float close=smoothstep(.032,.007,t); if(close>0.){ float M=uClip.z*t, wide=uClip.z*px/sqrt(slant); vec2 at=vec2(nEast.w+dot(d,nEast.xyz)*M,nSouth.w+dot(d,nSouth.xyz)*M); float n_=clamp(log(7400./max(wide*5.,1.))/log(1.46),3.,float(FOLDS)), e_=max(wide*1.3,2.); vec4 f0=stir(begin(at.x/32.,at.y/32.),n_), f1=stir(begin((at.x+e_)/32.,at.y/32.),n_), f2=stir(begin(at.x/32.,(at.y+e_)/32.),n_);
      float a1=flat2(f0.x*1.7,f0.y*1.7,3), a2=flat2(f0.x*5.1+a1*2.,f0.y*2.3-a1,17), a3=flat2(f0.x*11.-a2*3.,f0.y*19.+a1*4.,29), a4=flat2(f0.x*47.+a3*3.,f0.y*61.-a2*5.,41); thread=mix(thread,clamp(k1*.25+a1*.27+a2*.24+a3*.15+a4*.09*smoothstep(900.,90.,wide)+.03,0.,1.),close); crease=mix(crease,clamp(f0.w*.42,0.,1.),close); k2=mix(k2,a2,close); k3=mix(k3,a3,close);
      vec3 fine_=normalize(n-(nEast.xyz*(f1.z-f0.z)+nSouth.xyz*(f2.z-f0.z))*32./e_*.9); N=normalize(mix(N,fine_,close)); }
    vec3 dust=mix(mix(vec3(.045,.085,.090),vec3(.42,.47,.45),smoothstep(.34,.66,thread)),vec3(.50,.36,.17),smoothstep(.55,.75,k1*.6+k3*.4)*.65), lean=normalize(N+(a*(k2-.5)+u*(k3-.5))*.55);
    for(int i=0;i<2;i++){ vec3 to=i==0?sAmber.xyz:sWhite.xyz, li=i==0?vec3(1.,.72,.38)*2.4:vec3(.86,.95,1.)*2.5; float m=dot(n,to), lit=smoothstep(-.12,.30,m); day=max(day,lit); if(lit<=0.) continue; vec3 half_=normalize(to-d); li*=mix(vec3(1.,.42,.22),vec3(1.),smoothstep(-.05,.45,m)); L+=li*lit*(dust*(.10+.34*max(dot(N,to),0.))+dust*.75*pow(max(dot(lean,half_),0.),9.)+.34*pow(max(dot(N,half_),0.),70.)); }
    float pulse=.6+.4*sin(pWhen.x*.05+k1*11.+q.x); vec3 own=mix(vec3(.02,.70,.62),vec3(.95,.58,.10),smoothstep(.46,.72,k1))*(pow(crease,2.)*1.0+pow(1.-abs(thread*2.-1.),22.)*1.15)*pulse+mix(vec3(.004,.045,.050),vec3(.05,.045,.012),k1); L=L*(1.-.3*crease)*mix(1.,.6,smoothstep(.010,.001,t)); L=max(mix(vec3(dot(L,vec3(.3,.6,.1))),L,1.35),vec3(0.))+own*mix(.62,.16,day);
    float rim=pow(1.-slant,3.); L=mix(L,mix(vec3(.02,.20,.20),vec3(.50,.60,.52),day),rim*.62); }
  // Thin air over it, and veils of light that rise from the ocean and lean with its stirring.
  float from=on?max(-b-sqrt(max(b*b-over+.0484,0.)),0.):-b-sqrt(max(b*b-over+.0484,0.)), to_=on?-b-sqrt(h):-b+sqrt(max(b*b-over+.0484,0.)); if(near<1.0239&&b<0.||on){ float span=(to_-from)/22.; vec3 sum=vec3(0.); for(int i=0;i<22;i++){ vec3 p=e+d*(from+span*(float(i)+jit)); float r=length(p), y=(r-1.)/.024; if(y>1.||y<0.) continue; vec3 n=p/r, q=n*7.; q+=1.3*vec3(sin(q.y*1.7+1.),sin(q.z*1.5+pWhen.x*.004),sin(q.x*1.9))*.6; float v=1.-abs(solid(q.x*1.6+y*.8,q.y*1.6,q.z*1.6+y*.5,8)*2.-1.), w=1.-abs(solid(q.x*5.+y*2.,q.y*5.,q.z*5.,21)*2.-1.); float veil=pow(v,14.)*(.35+.65*w*w)*(1.-y)*smoothstep(0.,.08,y);
      float sun=max(smoothstep(-.2,.25,dot(n,sAmber.xyz)),smoothstep(-.2,.25,dot(n,sWhite.xyz))); vec3 air=vec3(.03,.20,.20)*.4+vec3(.60,.66,.54)*sun*.8; sum+=air*exp(-y*6.)*2.2+mix(vec3(.12,1.,.62),vec3(.95,.80,.30),v*w)*veil*30.*(1.-.55*sun); } L+=sum*span*.62; }
  L/=1.+.22*max(L.r,max(L.g,L.b)); L+=(jit-.5)*.0012; o=vec4(seen_(L),on?1.:0.); if(!on&&near>=1.0239) discard; gl_FragDepth=lensDepth((on?over/(-b+sqrt(h)):-b)*uClip.z,lensAlong(d)); }
)";
};
} // namespace genesis::world
