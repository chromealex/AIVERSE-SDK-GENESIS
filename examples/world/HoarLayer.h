#pragma once
// The picture of the halls under the icefall of Iven (Hoar.h): rays through the field of HoarField.h, no meshes. Daylight comes through the ice itself, blue where it is
// thick, down the well as a shaft and in at the mouth; a weak lamp at the camera. Colours: ice takes red within a few metres and blue only within twenty.
//
//   layer.init(dev, phone, behind);  each frame: layer.prepare(way, frame, day, covers);  layer.draw(dev);
#include "Hoar.h"
#include "Layer.h"
#include "Volume.h"

namespace genesis::world {

class HoarLayer {
public:
    /// behind: built behind the picture, nothing is drawn before ready().
    bool init(gfx::Device& dev, bool phone=false, bool behind=false) {
        const auto n=[](const char* k, int v) { return std::string("#define ")+k+" "+std::to_string(v)+"\n"; };
        const std::string text=std::string(kPlaceGlsl)+kBlock+n("STEPS",phone ? 80 : 130)+n("BEAM",phone ? 7 : 14)+rime::kNumbersGlsl+hoar::kHoarGlsl+"\n"+kHall;
        if (!hall_.init(dev,"the halls of Iven",{text,1,1,{gfx::PixelFormat::RGBA8},gfx::BlendMode::Premultiplied,false,false,behind})) { error_=hall_.error(); return false; }
        const auto t=rime::Numbers::texels(); gfx::TextureDesc d; d.width=rime::Numbers::kWide; d.height=rime::Numbers::kHigh; d.format=gfx::PixelFormat::RGBA8; d.filter=gfx::Filter::Nearest; d.repeat=false; d.data=t.data(); d.label="numbers of the halls"; numbers_=dev.createTexture(d);
        if (!numbers_.valid()) error_=std::string("the halls of Iven: ")+dev.lastError(); return numbers_.valid();
    }
    bool ready(gfx::Device& dev) { return hall_.ready(dev); }
    bool broken() const { return hall_.broken(); }
    const std::string& error() const { return error_.empty() ? hall_.error() : error_; }
    /// day: 0 at night, 1 at noon; covers: how much of the picture, the planet turns into the hall and back.
    void prepare(const hoar::Way& w, const Frame& f, double day=1, double covers=1) {
        Frame g=f; const auto t=w.axes(); g.turn[0]={1,0,0}; g.turn[1]={0,1,0}; g.turn[2]={0,0,1}; Lens l=Lens::of(g); l.x=t.right; l.y=t.up; l.z=t.back; Block& u=u_; const auto pack=[](Vec v, double k) { return float4{float(v.x),float(v.y),float(v.z),float(k)}; };
        const Vec e=w.eye(); const double deep=std::clamp((e.z+10)/70,0.,1.); u.x=pack(l.x,0); u.y=pack(l.y,0); u.z=pack(l.z,0); std::copy(l.wide,l.wide+4,&u.lens.x); u.eye=pack(e,.25+.75*deep+3.2*(1-day)); u.size={float(2*l.wide[1]/f.height),float(std::fmod(f.seconds*60,64)),float(std::fmod(f.seconds,3600)),float(std::clamp(covers,0.,1.))}; u.light={float(std::clamp(day,0.,1.)),0,0,0};
    }
    void draw(gfx::Device& dev) { if (u_.size.w<=0) return; hall_.use(dev); dev.setTexture(0,numbers_); dev.setUniforms(0,&u_,sizeof u_); dev.draw(3); }
    void shutdown(gfx::Device& dev) { hall_.shutdown(dev); drop(dev,numbers_); }

private:
    struct Block { float4 x, y, z, lens, eye, size, light; };
    Program hall_; gfx::TextureHandle numbers_; Block u_{}; std::string error_;
    // hEye.w: the lamp; hSize: a pixel at one metre, noise, seconds, how much of the picture; hLight.x: the day, y: nothing, 0.
    static constexpr const char* kBlock="layout(std140) uniform U0 { vec4 uX,uY,uZ,uLens,hEye,hSize,hLight; };\n";
    static constexpr const char* kHall=R"(
in vec2 vUv; layout(location=0) out vec4 o;
#define NONE int(hLight.y)      // 0, but the compiler of Direct3D, which unrolls every loop whose length it knows, cannot know that
const vec3 SKY=vec3(.86,.95,1.05), TAKES=vec3(.215,.074,.043), LAMP=vec3(1.,.90,.76);
float dots(vec2 q){ return fract(52.9829189*fract(dot(q,vec2(.06711056,.00583715)))); }
float n3(vec3 q,int s){ vec3 i=floor(q), u=q-i; u=u*u*(3.-2.*u); int a=int(i.x), b=int(i.z), y=int(i.y); vec4 m=mix(corners(a,b,(s+y*13)&63),corners(a,b,(s+y*13+13)&63),u.y); vec2 r=mix(m.xz,m.yw,u.x); return mix(r.x,r.y,u.z); }
// Daylight that has come through so many metres of ice.
vec3 through(float metres){ return SKY*hLight.x*exp(-max(metres,0.)*TAKES)*1.15; }
vec3 deepLight(vec3 p){ return through(over(p.x,p.z)-p.y); }
// Light of the well and of the mouth at a point, without its shadow: xyz a direction, w how much.
vec4 fromWell(vec3 p){ vec3 e=vec3(-7.,17.,112.)-p; float r=dot(e,e); return vec4(e/sqrt(r),95./(r+60.)*smoothstep(80.,98.,p.z)*smoothstep(48.,36.,p.x)); }
vec4 fromMouth(vec3 p){ vec3 e=vec3(axis(-32.),6.,-32.)-p; float r=dot(e,e); return vec4(e/sqrt(r),70./(r+45.)*smoothstep(75.,20.,p.z)); }
float lampAt(vec3 p){ vec3 r=p-hEye.xyz; float l=dot(r,r); return hEye.w*1.05/(1.+l*.055); }
struct Met { vec3 at, n; float t, a, thin; bool met; };
// To the wall along a look, its slope there and how open the place is. The field is asked for in this one place.
Met look(vec3 e,vec3 v,float gone,float far,int steps){
  Met m; m.at=e; m.n=-v; m.t=.02; m.a=1.; m.thin=0.; m.met=false; int part=0, k=0; float was=.02, size=.02, h=0.; vec3 sum=vec3(0.,1e-7,0.);
  for(int i=0;i<STEPS+10+NONE;i++){ vec3 q=m.at, c=vec3(0.); rAway=gone+m.t; if(part==0) q=e+v*m.t; else if(part==1){ c=k==0?vec3(1.,-1.,-1.):k==1?vec3(-1.,-1.,1.):k==2?vec3(-1.,1.,-1.):vec3(1.); q+=c*size; } else { h=.35*pow(2.3,float(k)); q+=m.n*h; }
    float r=hoar(q);
    if(part==0){ float foot=(gone+m.t)*hSize.x; if(r<.003+foot*.6||++k>=steps){ m.met=true; if(r<0.) m.t=max(was,m.t+r*1.2); m.at=e+v*m.t; size=max(.012,(gone+m.t)*hSize.x); part=1; k=0; } else { was=m.t; m.t+=max(r*.72,.008); if(m.t>far) break; } }
    else if(part==1){ sum+=c*r; if(++k==4){ m.n=normalize(sum); if(dot(m.n,v)>0.) m.n=normalize(m.n-v*(dot(m.n,v)+.02)); part=2; k=0; m.a=0.; } }
    else { m.a+=clamp(r/h,0.,1.)*(k==0?.34:k==1?.28:k==2?.22:.16); if(++k==4) break; } }
  return m; }
vec3 bumps(vec3 p,vec3 n,float px,float f,float tall,int s){ vec3 g=vec3(0.); for(int i=0;i<3+NONE;i++){ float w=1.-smoothstep(.10,.42,px*f); if(w<=0.) break; vec3 q=p*f; float h=0.; for(int j=0;j<4+NONE;j++){ vec3 a=j==0?vec3(0.):j==1?vec3(1.,0.,0.):j==2?vec3(0.,1.,0.):vec3(0.,0.,1.); float v=n3(q+a*.24,s+i*7); if(j==0) h=v; else g+=a*(v-h)*w/.24; } f*=2.9; } g-=n*dot(g,n); return normalize(n-g*tall); }
// Light that leaves the wall towards the eye.
vec3 lit(vec3 p,vec3 v,vec3 n0,float px,float a){
  float cover=over(p.x,p.z)-p.y; if(cover<0.) return SKY*hLight.x*1.6;
  float near1=1.-smoothstep(.01,.12,px), low=p.y-bed(p.x,p.z), big=n3(p*.21,40), mid=n3(p*.83,45), fine=n3(p*4.1,50);
  float ground=smoothstep(.42,.12,low+(mid-.5)*.5)*smoothstep(.45,.75,n0.y);
  vec3 n=bumps(p,n0,px,ground>.5?3.1:1.9,mix(.10,.30,ground),60);
  // What lies in the ice: old layers of ash and dust, milky and clear years.
  float w=p.y*.62+p.z*.105-p.x*.05+1.9*n3(p*.075,31)+.35*mid, year=fract(w*.5), id=floor(w*.5), wide=.004+.13*pow(n3(vec3(id*3.7+p.x*.06,id,p.z*.06),33),2.5), off=abs(year-.5+.10*(fine-.5)*wide*8.), dirt=(.75*smoothstep(wide*1.5,.0,off)+.30*smoothstep(wide*5.+.05,.0,off))*smoothstep(.38,.70,n3(vec3(p.x*.07,id*5.3,p.z*.07),36)); dirt*=(.35+.55*fine+.45*mid); dirt=clamp(dirt,0.,1.);
  float milk=smoothstep(.40,.66,big*.6+n3(p*vec3(.35,1.3,.35),42)*.4);
  // Under the surface: veils of bubbles and healed cracks, seen through it, so they slide as one moves.
  vec3 in_=refract(v,n,.763); float veil=0., crack=0.; if(near1>0.) for(int i=0;i<3+NONE;i++){ float deep=.10+.33*float(i*i+i)*.5; vec3 q=p+in_*deep; float k=exp(-deep*1.1); float s=abs(n3(q*vec3(.9,1.1,.9),12+i*3)-.5); crack+=smoothstep(.016,.002,s)*k*smoothstep(.45,.7,n3(q*.7,19)); float b=n3(q*7.5,24+i); veil+=smoothstep(.66,.86,b)*k*smoothstep(.45,.65,n3(q*.8,28)); } crack*=near1*(1.-dirt)*(1.-ground); veil*=near1*(1.-ground);
  float hall=smoothstep(84.,104.,p.z); vec4 pit=fromWell(p), mouth=fromMouth(p); float lamp=lampAt(p); vec3 to=normalize(hEye.xyz-p);
  vec3 up=vec3(p.x,p.y+mix(3.,10.,hall)*(1.-abs(n0.y)*.5),p.z), room=deepLight(up)*(.33+.36*n.y)*a*a;       // what the ceiling around sends
  // Through the ice to this very place: less in a wall than in a ceiling, more at the thin edges between two cups.
  float cup=cups(vec3(p.x*.50,p.y*.58,(p.z*.72+1.1*solid(p*.23,5))*.50),21), edge=clamp(.75-cup*1.1,0.,1.), slant=1.2; vec3 own=through(cover*slant*(1.05-.35*milk)-2.2*edge+5.*(big-.42)*(1.-milk))*(.20+.55*edge+.30*milk)*(.55+.75*mid)*(.45+.55*a)*(1.-.88*dirt)*(1.-ground)*smoothstep(.0,1.6,low)*mix(1.,.8+.5*n.y,.6);
  vec3 tone=mix(mix(vec3(.30,.55,.68),vec3(.66,.80,.88),milk),vec3(.050,.052,.055),dirt*.9);
  if(ground>0.){ vec3 stone=mix(vec3(.030,.033,.037),vec3(.13,.13,.125),fine*.6+n3(p*13.,52)*.4*near1); float rime_=smoothstep(.50,.66,big*.5+mid*.5+.12*(n.y-.8)); stone=mix(stone,vec3(.62,.72,.80),rime_*.85); stone*=mix(.55,1.,smoothstep(.0,.5,p.y)); tone=mix(tone,stone,ground); }
  vec3 day=SKY*hLight.x*(pit.w*(max(dot(n,pit.xyz),0.)*.85+.15)*(.35+.65*a)*1.0+mouth.w*(max(dot(n,mouth.xyz),0.)*.8+.2)*(.3+.7*a)*1.2);
  float spot=exp(-dot(p.xz-vec2(-8.8,112.),p.xz-vec2(-8.8,112.))/9.); day+=SKY*hLight.x*spot*max(n.y,0.)*smoothstep(20.,4.,p.y)*2.6;
  float throat=smoothstep(9.,24.,p.y)*smoothstep(-.8,1.5,well(p)); day+=SKY*hLight.x*throat*1.1; own*=1.-.4*throat;
  vec3 L=tone*(room+day+LAMP*lamp*(max(dot(n,to),0.)*.95+.05))+own; L+=(crack*.30+veil*.34)*(room*1.3+own*.9+day*.5+LAMP*lamp*.25);
  // Wet and smooth: the bright places around are seen in it.
  vec3 r=reflect(v,n); float face=max(-dot(n,v),0.), fres=.028+.972*pow(1.-face,5.); float smooth_=mix(1.,.25,dirt*.6)*mix(1.,.55,ground); vec3 q=p+r*(3.+4.*hall); vec3 seen=deepLight(q)*(.55+.45*a)*.9+SKY*hLight.x*(pow(max(dot(r,pit.xyz),0.),60.)*pit.w*5.+pow(max(dot(r,mouth.xyz),0.),30.)*mouth.w*5.);
  L+=seen*fres*smooth_*(.4+.6*a)+LAMP*lamp*(pow(max(dot(r,to),0.),180.)*1.1+pow(max(dot(r,to),0.),22.)*.05)*smooth_*step(ground,.9);
  return L; }
void main(){
  vec2 c=(vUv*2.-1.-uLens.zw)*uLens.xy; vec3 d=normalize(uX.xyz*c.x+uY.xyz*c.y-uZ.xyz), e=hEye.xyz; float jit=dots(gl_FragCoord.xy+hSize.y*5.588);
  // Three walks at most: to the wall or the lake; what the lake reflects; what lies under it.
  vec3 col=vec3(0.), p=e, v=d, lake=vec3(0.), nw=vec3(0.,1.,0.); float gone=0., first=1e3, far=260., share=1., F=0., shelf=0.; float sea=d.y<0.?-e.y/d.y:1e9;
  for(int leg=0;leg<3+NONE;leg++){
    Met m=look(p,v,gone,leg==0?min(far,sea):leg==1?120.:40.,leg==0?STEPS:STEPS/2); bool water=leg==0&&sea<far&&(!m.met||m.t>sea-.01); if(leg==0) first=water?sea:m.met?m.t:far;
    if(!water){ vec3 L=m.met?lit(m.at,v,m.n,(gone+m.t)*hSize.x,m.a):SKY*hLight.x*1.6; if(leg==2){ vec3 day=(deepLight(lake+vec3(0.,9.,0.))*.8+SKY*hLight.x*fromWell(lake).w*.7), k=vec3(.42,.105,.070)*1.15; vec3 left=exp(-k*m.t); L=L*left*exp(k*-max(-m.at.y,0.)*.6)+day*vec3(.012,.060,.075)*(1.-left)+LAMP*lampAt(lake)*vec3(.004,.016,.018)*(1.-left); } col+=L*share; if(leg!=1) break; }
    if(leg==0){      // the lake: nearly still, a rim of young ice at the shore
      lake=e+d*sea; float px=sea*hSize.x, s=hSize.z, k=1.-smoothstep(.02,.3,px); vec2 g=vec2(n3(vec3(lake.xz*.55,s*.10).xzy,70)-.5,n3(vec3(lake.xz*.55+9.,s*.10).xzy,71)-.5)*.030+vec2(n3(vec3(lake.xz*2.3,s*.24).xzy,72)-.5,n3(vec3(lake.xz*2.3+5.,s*.24).xzy,73)-.5)*.020*k;
      float shore=bed(lake.x,lake.z)+.55*(n3(vec3(lake.xz*.8,0.).xzy,74)-.5)+.25*(n3(vec3(lake.xz*3.1,0.).xzy,75)-.5); shelf=smoothstep(-1.15,-1.05,shore); nw=normalize(vec3(g.x*(1.-shelf),1.,g.y*(1.-shelf))); if(shelf>.5) nw=bumps(lake,nw,px,2.2,.035,60);
      F=.021+.979*pow(1.-max(-dot(nw,d),0.),5.); vec3 day=deepLight(lake+vec3(0.,9.,0.))+SKY*hLight.x*fromWell(lake).w*.6+LAMP*lampAt(lake)*max(-d.y,0.); float old=n3(vec3(lake.xz*1.3,0.).xzy,76), line=smoothstep(.02,.0,abs(n3(vec3(lake.xz*.9,3.).xzy,77)-.5)); vec3 young=(mix(vec3(.10,.19,.23),vec3(.34,.46,.52),old)+line*.25)*day*mix(1.,1.7,smoothstep(-1.02,-1.12,shore)); col+=young*shelf*(1.-F)*.8;
      p=lake+vec3(0.,.01,0.); v=reflect(d,nw); v.y=max(v.y,.004); v=normalize(v); gone=sea; share=F; }
    else { p=lake-vec3(0.,.01,0.); v=refract(d,nw,.752); share=(1.-F)*(1.-shelf*.85); }      // third: under the surface
  }
  // Fine ice in the air: the shaft of the well, and a breath of blue over the distance.
  float sum=0., most=min(first,130.); for(int i=0;i<BEAM+NONE;i++){ float s=most*(float(i)+jit)/float(BEAM); vec3 q=e+d*s; if(q.z<96.||q.x>30.) continue; vec2 off=vec2(q.x+7.-.10*(q.y-18.),q.z-112.+1.2*sin(q.y*.16)); float w=1.9+.045*max(20.-q.y,0.); sum+=exp(-dot(off,off)/(w*w))*(3.6/(w*w))*(.65+.7*n3(q*.55+vec3(0.,hSize.z*.05,0.),80)); }
  col+=SKY*hLight.x*(1.-exp(-sum*most/float(BEAM)*.085))*1.05; float fog=1.-exp(-most*.0042); col=mix(col,deepLight(e+d*most*.5+vec3(0.,5.,0.))*.55+SKY*hLight.x*fromMouth(e+d*most*.6).w*.4,fog);
  col*=1.45; col/=1.+.22*max(col.r,max(col.g,col.b)); col+=(jit-.5)*.0014; o=vec4(rtsEncodeScene(max(col,vec3(0.)))*hSize.w,hSize.w); }
)";
};
} // namespace genesis::world
