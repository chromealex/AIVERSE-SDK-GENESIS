#pragma once
// What one sees inside an icy moon (Inside.h): walls of the crack, the boiling water in it, the lower side of the ice, the bed with its hot
// springs. The rooms have overhangs and hang from above, which no tile of ground can do, so rays walk through the field of InsideField.h.
// The only light is the lamp of the camera and, near the mouth, the day outside; shadows are walked along the same field, nothing is baked.
//
//   layer.init(dev, phone);   each frame: layer.prepare(dev, way, frame, day);  inside the main pass: layer.draw(dev);
//
// frame needs only its camera, size, time and dt. draw() covers the picture as far as cover() says: it grows while the camera sinks into
// the mouth, so the view from outside passes over into this one. The smoke of the springs is the engine's gas solver (Gas.h).
#include "Gas.h"
#include "Inside.h"
#include "Volume.h"

namespace genesis::world {

class InsideLayer {
public:
    bool init(gfx::Device& dev, bool phone=false, bool behind=false) {
        phone_=phone;
        const std::string head=std::string(kPlaceGlsl)+kBlock, field=std::string(inside::kNoiseGlsl)+inside::kFieldGlsl;
        const auto n=[](const char* k, int v) { return std::string("#define ")+k+" "+std::to_string(v)+"\n"; };
        const std::string walk=n("STEPS",phone ? 70 : 130)+n("SHADE",phone ? 14 : 40)+n("GLOW",phone ? 8 : 14)+n("PUFF",phone ? 6 : 12)+n("TIPS",kTips);
        const std::vector<gfx::PixelFormat> scene{gfx::PixelFormat::RGBA8};
        const std::string gas="uniform highp sampler3D tex0;\n"+GasTape::glsl("tex0");
        // The bed apart from the way down: Direct3D builds the two in ten seconds, one that holds both in half a minute.
        const auto room=[&](const char* which) { return head+walk+gas+field+"\n"+kIn+which+kOptics+kRoom; };
        if (!room_.init(dev,"inside a moon",{room("#define BED 0\n"),1,1,scene,gfx::BlendMode::Premultiplied,false,false,behind})) { error_=room_.error(); return false; }
        if (!bed_.init(dev,"bed of a sea inside a moon",{room("#define BED 1\n"),1,1,scene,gfx::BlendMode::Premultiplied,false,false,behind})) { error_=bed_.error(); return false; }
        const std::string v=head+kDrift, f=head+kDriftSkin; gfx::ShaderDesc s; s.glslVertex=v.c_str(); s.glslFragment=f.c_str(); s.textureSlots=0; s.uniformSlots=1; s.label="drift inside a moon";
        drift_=dev.createShader(s); if (!drift_.valid()) { error_="drift: "+std::string(dev.lastError()); return false; }
        gfx::PipelineDesc p; p.shader=drift_; p.indexType=gfx::IndexType::None; p.cull=gfx::CullMode::None; p.blend=gfx::BlendMode::Additive; p.depthTest=false; p.depthWrite=false; p.label="drift inside a moon"; drifts_=dev.createPipeline(p);
        const std::uint8_t none=0; gfx::TextureDesc t; t.dimension=gfx::TextureDimension::Texture3D; t.width=t.height=t.depth=1; t.format=gfx::PixelFormat::R8; t.data=&none; empty_=dev.createTexture(t);
        return drifts_.valid() && empty_.valid();
    }
    /// May this room be drawn. The bed is built once the way down to it is.
    bool ready(gfx::Device& dev, int hall=0) { return room_.ready(dev) && (hall!=1 || bed_.ready(dev)); }
    bool broken() const { return room_.broken() || bed_.broken(); }
    const std::string& error() const { return !error_.empty() ? error_ : bed_.broken() ? bed_.error() : room_.error(); }
    /// The record of rising gas (Gas.h). Until it comes the springs do not smoke.
    bool gas(gfx::Device& dev, const std::uint8_t* bytes, std::size_t size) { return tape_.take(dev,bytes,size); }
    bool smokes() const { return tape_.ready(); }
    /// 0: as dark as it is, seen by the lamp of the camera; 1: the whole room lit, which the page has to call invented.
    void clear(double k) { clearWant_=k; }
    void instant(bool on) { instant_=on; }
    /// How plain the room is, 0..1. From over the ground it is seen only through the opening of the crack; whole() says that nothing outside is seen.
    static double cover(const inside::Way& w) { return w.on() ? std::clamp((150-w.eye().y)/70,0.,1.) : 0; }
    static bool whole(const inside::Way& w) { return w.on() && w.eye().y<=0; }

    /// day: light of the Sun on white snow at the mouth, as the scene gives it.
    /// covers: how much of the picture, where it is not cover(): the last look at a room one has left at once.
    void prepare(const inside::Way& w, const Frame& f, float3 day, double covers=-1) {
        Frame g=f; const auto t=w.axes(); // the scene's own axes stand along the room's
        g.turn[0]={1,0,0}; g.turn[1]={0,1,0}; g.turn[2]={0,0,1}; g.eye=w.eye();
        Lens l=Lens::of(g); l.x=t.right; l.y=t.up; l.z=t.back; Block& u=u_;
        u.x=pack(l.x); u.y=pack(l.y); u.z=pack(l.z); std::copy(l.wide,l.wide+4,&u.lens.x);
        const auto& m=w.at(); const int hall=hall_=w.hall(); const double base=w.floorOf(hall); Vec e=w.eye(); e.y-=base; u.eye=pack(e,hall==1); u.cave=inside4(inside::Way::fieldOf(m,hall).iCave);
        const double k=instant_ ? 1 : 1-std::exp(-f.dt*1.6); clear_+=(clearWant_-clear_)*k;
        const bool wet=w.wet(); const double rush=w.rush();
        // The lamp hangs over the right shoulder, on a longer arm where there is room: shadows show the shape of what is lit.
        const double arm=std::clamp((w.room(w.eye())-.25)*.55,.10,1.5); arm_+=(arm-arm_)*k; const Vec at=l.x*(.75*arm_)+l.y*(.62*arm_); Vec to=planet::normalize(l.z*-1-l.x*(.02*arm_)); if (aim_.x==0 && aim_.y==0 && aim_.z==0) aim_=to; aim_=planet::normalize(aim_+(to-aim_)*(instant_ ? 1 : 1-std::exp(-f.dt*7)));
        // The camera sets itself for the way to what it sees, as an eye does.
        double sum=0; for (const auto& [a,b]:{std::pair{0.,0.},{.6,.45},{-.6,.45},{.6,-.45},{-.6,-.45}}) sum+=std::log(ahead(w,planet::normalize(l.z*-1+l.x*(a*l.wide[0])+l.y*(b*l.wide[1]))));
        const double want=std::clamp(std::exp(sum/5),1.5,wet ? 17. : 13.); set_=set_<=0 ? want : set_+(want-set_)*(instant_ ? 1 : 1-std::exp(-f.dt*2.2));
        const double power=(wet ? .78 : .28)*(set_*set_*.8+.5)*(1-.55*rush);
        // Under water it gives back the colours lost on the way there and back, as a diver's camera does, up to where red is gone for good.
        const double both=wet ? std::min(1.7*set_,15.) : 0; u.tint={float(std::exp(.222*std::min(both,10.))),float(std::exp(.057*both)),float(std::exp(.033*both)*.93),0};
        u.lamp=pack(at,power); u.aim=pack(aim_,std::lerp(wet ? 62. : 48.,240.,clear_)*(1-.72*rush));
        // Pure cold water, a little cloudy: losses a metre. Red goes first.
        u.water={.21f,.045f,.021f,float(.012+.02*rush)}; u.state={float(std::fmod(f.seconds,3600)),float(rush),float(covers>=0 ? covers : cover(w)),float(clear_)};
        const double mouth=std::exp(std::min(w.eye().y,0.)/26); const float sun=float(.62); u.day={day.x*sun,day.y*sun,day.z*sun,float(mouth)};
        u.size={float(2*l.wide[1]/f.height),float(f.width)/float(f.height),float(wet ? 1 : 0),float(std::fmod(f.seconds*60,64))};
        const double flow=wet ? .02 : w.eye().y>m.table()+60 ? 26 : 9;      // vapour carries grains up, m/s
        rise_=std::fmod(rise_+(flow-0.)*f.dt,1e6); const Vec q=w.eye()*(1/kCube); const double r=rise_/kCube; const auto part=[](double a) { return float(a-std::floor(a)); };
        const double streak=std::clamp(std::fabs((flow-w.climb())*.016),0.,2.2); u.drift={part(q.x),part(q.y-r),part(q.z),float(streak)};
        tips(w,hall); 
    }
    void draw(gfx::Device& dev) {
        if (u_.state.z<=0 || !ready(dev,hall_)) return;
        (hall_==1 ? bed_ : room_).use(dev); dev.setTexture(0,tape_.ready() ? tape_.texture() : empty_); dev.setUniforms(0,&u_,sizeof u_); dev.draw(3);
        dev.setPipeline(drifts_); dev.setUniforms(0,&u_,sizeof u_); dev.draw(std::uint32_t(phone_ ? 700 : 2400)*6);
    }
    void shutdown(gfx::Device& dev) {
        room_.shutdown(dev); bed_.shutdown(dev); tape_.shutdown(dev); drop(dev,empty_); if (drifts_.valid()) dev.destroyPipeline(drifts_); if (drift_.valid()) dev.destroyShader(drift_); drifts_={}; drift_={};
    }

private:
    static constexpr int kTips=10; static constexpr double kCube=11;
    struct Block { float4 x, y, z, lens, eye, cave, lamp, aim, water, state, day, size, drift, tint, tip[kTips]; };
    // eye: w the hall; lamp: from the eye, w power; aim: w how far rays go; state: seconds, rush, cover, clear; day: w how much of it comes down here;
    // size: a pixel at one metre, picture's shape, under water, noise; drift: lattice of the grains, length of a streak; tip: mouth of a spring, w its radius
    bool phone_=false, instant_=false; double clear_=0, clearWant_=0, arm_=.5, set_=0, rise_=0; Vec aim_{};
    Program room_, bed_; int hall_=0; gfx::ShaderHandle drift_; gfx::PipelineHandle drifts_; gfx::TextureHandle empty_; GasTape tape_; Block u_{}; std::string error_;
    static float4 inside4(inside::vec4 v) { return {v.x,v.y,v.z,v.w}; }
    static double ahead(const inside::Way& w, Vec d) {
        double t=.2; for (int i=0;i<60 && t<30;++i) { const double r=w.room(w.eye()+d*t); if (r<.03) break; t+=std::max(r,.05); if (!w.wet() && w.eye().y>w.at().table() && (w.eye()+d*t).y<w.at().table()) break; } return std::min(t,30.);
    }
    void tips(const inside::Way& w, int hall) {
        for (auto& t:u_.tip) t={0,-1e4f,0,0};
        if (hall!=1 || w.at().bored()) return;
        inside::Field f=inside::Way::fieldOf(w.at(),hall); struct Tip { float4 at; double far; }; std::vector<Tip> all; const Vec e=w.eye();
        for (int i=-5;i<5;++i) for (int k=-5;k<5;++k) {
            const float tall=f.pipeTall(i,k); if (tall<3.2f || f.luck(i,37,k)<.25f) continue; const float x=f.pipeX(i,k), z=f.pipeZ(i,k), s=f.luck(i,36,k)*50.f;
            const float4 at{x+.5f*std::sin(tall*.33f+s),f.bedAt(x,z)+tall-.1f,z+.5f*std::sin(tall*.27f+s*1.7f),.07f+.011f*tall}; all.push_back({at,std::hypot(at.x-e.x,at.z-e.z)});
        }
        std::sort(all.begin(),all.end(),[](const Tip& a, const Tip& b) { return a.far<b.far; });
        for (std::size_t i=0;i<all.size() && i<std::size_t(kTips);++i) u_.tip[i]=all[i].at;
    }

    static constexpr const char* kBlock="layout(std140) uniform U0 { vec4 uX,uY,uZ,uLens,iEye,iCave,iLamp,iAim,iWater,iState,iDay,iSize,iDrift,iTint,iTip[10]; };\n";
    static constexpr const char* kIn="in vec2 vUv; layout(location=0) out vec4 o;\n";
    static constexpr const char* kOptics=R"(
#if BED
#define room roomBed
#else
#define room roomTop
#endif
bool wetAt(vec3 p){ return BED==1||p.y<iCave.x; }
float dots(vec2 q){ return fract(52.9829189*fract(dot(q,vec2(.06711056,.00583715)))); }
float beam(vec3 v){ float c=dot(normalize(v),iAim.xyz); return smoothstep(.70,.93,c)*.93+.07*smoothstep(-.2,.7,c); }     // a wide soft spot and what the housing lets by
// Light of the lamp at p, before the water: 1 on a white wall that faces it at the distance the camera is set for.
// What stands much nearer than that is held back, as film does, or it burns out.
float lampAt(vec3 p){ vec3 v=p-iLamp.xyz; float d2=dot(v,v), k=iLamp.w*beam(v)/(d2+.5); return k*1.8/(1.+.8*k); }
float roughTo(vec3 p,float foot){ float h=0.; if(foot<.35) h+=(soft(p*2.7)-.5)*.10; if(foot<.12) h+=(soft(p*8.1)-.5)*.034; if(foot<.04) h+=(soft(p*26.)-.5)*.010; if(foot<.012) h+=(soft(p*83.)-.5)*.0032; if(foot<.004) h+=(soft(p*260.)-.5)*.0011; return h; }
)";
    static constexpr const char* kRoom=R"(
struct Stuff { vec3 color; float bright; float clear; float bumps; };     // bright: how sharp its glint is; clear: how much light goes on inside it
// Cloudy noise, 0..1 with its middle at .5; what is finer than a pixel is not asked for.
float cloudy(vec3 p,float foot){ float s=.5*soft(p)+.25*soft(p*2.13+7.)+.125*soft(p*4.51+3.); s+=foot<.12?.0625*soft(p*9.7+11.):.03125; s+=foot<.05?.0425*soft(p*21.+5.):.02125; return clamp((s-.49)*1.5+.5,0.,1.); }
Stuff stuffAt(vec3 p,float foot){ Stuff m; float a=cloudy(p*.7,foot*.7), b=cloudy(p*3.7+9.,foot*3.7), c=foot<.05?soft(p*17.):.5;
  if(BED==0){
    float frost=smoothstep(iCave.x+3.,iCave.x+45.,p.y);          // above the water vapour freezes to the walls as hoar
    // Sea ice: clear and dark blue where it froze slowly, milky where it took in bubbles; strings of them hang along the way it grew.
    float veil=smoothstep(.36,.70,cloudy(vec3(p.x*.30,p.y*.75,p.z*.30)+a*.8,foot*.5)), string=smoothstep(.45,.75,a)*mix(.30,smoothstep(.35,.95,.6*soft(p*vec3(13.,1.3,13.))+.4*soft(p*vec3(31.,3.7,31.)+5.)),smoothstep(.03,.008,foot));
    float line=foot<.03?(1.-smoothstep(0.,.010+.02*c,abs(cloudy(p*vec3(.8,.35,.8)+20.,foot)-.5)))*smoothstep(.5,.7,soft(p*.55+40.)):0.;
    vec3 blue=mix(vec3(.13,.33,.42),vec3(.50,.70,.75),veil); blue=mix(blue,vec3(.80,.88,.90),max(line*.4,max(string*.34,.45*smoothstep(.55,.8,b)*veil)));
    float dust=smoothstep(.56,.74,cloudy(vec3(p.x*.10,p.y*.42,p.z*.10)+17.,foot*.4)); blue=mix(blue,vec3(.40,.40,.34)*(.7+.6*b),dust*.5);      // salts and grains of rock frozen in
    m.color=mix(blue,vec3(.86,.90,.93)*(.88+.18*b),frost); m.bright=mix(.75,.12,frost); m.clear=mix(.85,.5,frost); m.bumps=mix(.34+.4*veil,.75+.5*b,frost);
    if(p.y<iCave.x&&p.y>iCave.x-1.5) m.color=mix(m.color,vec3(.9),.4*b);
  } else {
    float lime=smoothstep(.9,-.05,pipes(p)-.35*b), g=1., foam=bored()?0.:smoothstep(26.,9.,length(p.xz))*.55; lime=max(lime,foam*smoothstep(.35,.6,a+.2*b));
    float rocks=rockAt(p.x,p.z), silt=siltAt(p.x,p.z), over=rocks-silt, lean=max(.4-abs(over),0.), stony=smoothstep(-.12,.30,over+.25*(a-.5)); if(foot<.02) stony=max(stony,.85*smoothstep(.02+foot*5.,.05+foot*10.,p.y-under(p.x,p.z)-max(rocks,silt)-lean*lean*.625));      // a loose stone; less than that is only how the ray ended
    float grain=foot<.012?soft(p*61.):.5, seam=smoothstep(.10,.0,abs(cloudy(vec3(p.x*.5+p.y*.4,p.y*1.6,p.z*.5)+71.,foot)-.5))*smoothstep(.45,.6,a), top=smoothstep(.2,1.2,over);
    vec3 rock=mix(vec3(.052,.056,.055),vec3(.150,.145,.125),b)*(.65+.5*c+.4*grain); rock=mix(rock,vec3(.085,.125,.105),.7*smoothstep(.5,.7,cloudy(p*.45+13.,foot))); rock=mix(rock,vec3(.42,.40,.36),seam*.55); rock=mix(rock,vec3(.27,.26,.215),.45*smoothstep(.45,.65,a)*(1.-top*.5));
    vec3 clay=mix(vec3(.30,.29,.245),vec3(.40,.385,.33),a)*(.9+.2*c);
    vec3 pale=mix(vec3(.60,.565,.49),vec3(.80,.785,.74),b)*(.85+.3*c); pale=mix(pale,vec3(.42,.27,.13),.75*smoothstep(.55,.75,cloudy(p*vec3(1.1,.45,1.1)+31.,foot))); pale=mix(pale,vec3(.15,.145,.14),.7*smoothstep(.56,.74,cloudy(p*vec3(.7,.3,.7)+57.,foot)));
    m.color=mix(mix(clay,rock,stony),pale,lime); m.bright=.10+.10*stony; m.clear=lime*.25; m.bumps=mix(mix(.35,1.2,stony),1.5,lime);
  }
  m.bumps*=1.-iState.y; m.color=mix(m.color,BED==0?mix(vec3(.30,.52,.60),vec3(.84,.88,.9),smoothstep(iCave.x,iCave.x+30.,p.y)):vec3(.28),iState.y*.8); return m; }
// Direct3D writes every call of a function out in full, and room() is long: so it is asked for in two places only, one loop to the wall and
// around the point that is met, another from there to the lamp. Another place costs seconds, and a minute there loses the picture.
// To the wall: distance, above far when there is none. a, b: slope of the room and of its roughness there, over the size of the pixel.
float walk(vec3 p,vec3 d,float t,float far,out vec3 a,out vec3 b){ int n=0, part=0; float foot=0., e=0.; vec3 at=p; a=b=vec3(0.); if(t>far) return 1e9;
  for(int i=0;i<STEPS+6;i++){
    vec3 q=part<2?vec3(0.):part==2?vec3(1.,-1.,-1.):part==3?vec3(-1.,-1.,1.):part==4?vec3(-1.,1.,-1.):vec3(1.); if(part<2) at=p+d*t;
    float r=room(at+q*e);
    if(part==0){ if(r<.0012+t*iSize.x*.6){ t+=r; part=1; } else { t+=max(r,.004+t*.0012); if(t>far) return 1e9; if(++n>=STEPS) part=2; } }
    else if(part==1){ t+=r; if(t>=far) return 1e9; part=2; }
    else { a+=q*r; b+=q*roughTo(at+q*e,foot); if(++part>5) break; }
    if(part==2){ at=p+d*t; foot=t*iSize.x; e=max(.0025,foot*1.1); } }
  return t; }
// Light that leaves the wall towards the eye. way: metres of light through water from the wall to the eye.
vec3 lit(vec3 p,vec3 d,float t,vec3 slope,vec3 rough){
  float foot=t*iSize.x; Stuff m=stuffAt(p,foot); vec3 n=normalize(slope+m.bumps*rough); if(dot(n,d)>.0) n=normalize(n-d*(dot(n,d)+.02));
  const bool bed=BED==1; vec3 from=iLamp.xyz+iEye.xyz-p; float far=length(from); vec3 l=from/far; float c=max(dot(n,l),0.), power=lampAt(p-iEye.xyz);
  // Three looks around the point, how open and how thin it is, then on to the lamp for the shadow.
  vec3 near=vec3(0.), off=p+n*(bed?.035+.005*far:.012+.002*far); float s=1., go=(bed?.07+.012*far:.03+.01*far)*(.6+.8*dots(gl_FragCoord.xy+iSize.w*5.588)), full=bed?34.:18.;      // the field tells less than the distance: the edge of a shadow is as soft either way
  for(int i=0;i<SHADE+3;i++){ if(i>2&&go>far-.05) break;
    float r=room(i==0?p+n*.35:i==1?p+n*1.4:i==2?p-n*.25+l*.55:off+l*go);
    if(i==0) near.x=r; else if(i==1) near.y=r; else if(i==2) near.z=r; else { s=min(s,full*r/go+.02); if(s<.01){ s=0.; break; } go+=clamp(r*(bed?1.7:1.),.015+.012*go,2.5); } }
  s=clamp(s,0.,1.);
  bool wet=wetAt(p); vec3 lost=wet?iWater.rgb+iWater.w:vec3(.004); vec3 way=exp(-lost*far)*iTint.rgb;
  float open=clamp(.35+.65*min(near.x/.22,1.),0.,1.)*clamp(.45+.55*min(near.y/.9,1.),0.,1.);
  // Ice hands light on inside itself: edges and thin places glow, shadows are blue and not black.
  float thin=clamp(near.z*2.2+.35,0.,1.); vec3 deep=vec3(.16,.47,.62)*m.clear*(.10+.42*thin)*(.35+.65*s)*power;
  vec3 body=m.color*(power*(s*c)+iLamp.w*open*(BED==0?.018:.006)*exp(-t*.10)/(1.+.02*t*t)*20.*(BED==0?.35:.12))+deep*m.color;
  vec3 h=normalize(l-d); float sharp=mix(12.,240.,m.bright), glint=(.02+.98*pow(1.-max(dot(l,h),0.),5.))*(sharp+8.)*.125*pow(max(dot(n,h),0.),sharp); body+=vec3(glint*power*s*(wet?.35:1.)*m.bright*2.);
  // Hoar sparkles: here and there a crystal lies just so.
  if(!wet&&foot<.006){ vec3 q=p*190.; vec3 i=floor(q); float g=luck(int(i.x),int(i.y),int(i.z)); body+=power*s*step(.985,g)*pow(max(dot(normalize(vec3(fract(g*71.),fract(g*913.),fract(g*3571.))-.5),h),0.),14.)*5.; }
  body*=way;
  float down=BED==0?exp(min(p.y-iCave.w,0.)/17.):0.; body+=m.color*iDay.rgb*down*(.25+.75*clamp(n.y*.5+.5,0.,1.))*open*.8;
  // The whole room lit, for the button of the page.
  if(iState.w>.001) body+=m.color*iState.w*(.16+.30*max(dot(n,normalize(vec3(.35,.75,.4))),0.)+.22*max(dot(n,normalize(iEye.xyz-p)),0.))*open*vec3(.72,.94,1.);
  return body; }
vec3 lossTo(bool wet){ return mix(wet?iWater.rgb+iWater.w:vec3(.014,.012,.011),vec3(.012,.0052,.004),iState.w*(wet?1.:0.)); }
// What the water or the vapour before the wall sends back of the lamp.
vec3 glowTo(vec3 d,float t,float jit,bool wet){ float far=min(t,wet?46.:36.); if(wet) jit=.5; vec3 sum=vec3(0.), lost=lossTo(wet); float was=0.;
  for(int i=0;i<GLOW;i++){ float a=(float(i)+jit)/float(GLOW), s=far*a*a, w=far*(2.*a)/float(GLOW); vec3 p=d*s; float dl=length(p-iLamp.xyz), thick=1.;
    if(!wet){ vec3 q=(p+iEye.xyz); thick=.35+1.9*smoothstep(.35,.8,soft(vec3(q.x*.45,q.y*.16-iState.x*1.9,q.z*.45)))*mix(1.,.55,smoothstep(iCave.x+40.,iCave.x+200.,q.y)); }
    sum+=lampAt(p)*thick*exp(-lost*(s+dl))*w; }
  return sum*(wet?vec3(.00042,.00062,.00072)*(.6+iWater.w*20.):vec3(.0016,.00165,.0017)); }
vec4 smoke(vec3 o_,vec3 d,float t,float jit){ vec4 a=vec4(0.); if(textureSize(GAS_MAP,0).x<8) return a;
  for(int k=0;k<TIPS;k++){ vec4 m=iTip[k]; if(m.w<=0.) continue; vec3 c=o_-m.xyz; float dd=max(1.-d.y*d.y,1e-4), b=c.x*d.x+c.z*d.z, near=-b/dd; float up=clamp(c.y+d.y*near,0.,16.), r=gasWide(up,m.w)*1.35+.1, q=b*b-dd*(dot(c.xz,c.xz)-r*r); if(q<=0.) continue; q=sqrt(q)/dd; float t0=max(near-q,0.), t1=min(near+q,t); if(t1<=t0) continue;
    float w=(t1-t0)/float(PUFF), left=1.; vec3 L=vec3(0.);
    for(int i=0;i<PUFF;i++){ float s=t0+w*(float(i)+jit); vec3 p=c+d*s; if(p.y<-.05||p.y>16.) continue; float bend=.045*p.y; float g=gasJet(p.xz-vec2(bend,bend*.4),p.y,m.w,.55,iState.x,luck(k,5,5))*smoothstep(16.,9.,p.y); if(g<=.002) continue;
      float od=1.-exp(-g*w*(1.1/(m.w*4.+.17*p.y))*1.5); vec3 e=p+m.xyz-iEye.xyz; float dl=length(e-iLamp.xyz); vec3 lamp=iTint.rgb*lampAt(e)*exp(-(iWater.rgb+iWater.w)*(dl+s))+iState.w*vec3(.25,.34,.36)*exp(-lossTo(true)*s); L+=left*od*lamp*vec3(.62,.61,.57); left*=1.-od; }
    a.rgb+=(1.-a.a)*L; a.a+=(1.-a.a)*(1.-left); }
  return a; }
void main(){
  float jit=dots(gl_FragCoord.xy+iSize.w*5.588); vec2 q=(vUv*2.-1.-uLens.zw)*uLens.xy; vec3 d=normalize(uX.xyz*q.x+uY.xyz*q.y-uZ.xyz), e=iEye.xyz, L=vec3(0.); bool wet=iSize.z>.5; float t, far=iAim.w, level=BED==0?(iCave.x-e.y)/d.y:-1.;
  bool out_=!wet&&d.y>0.&&e.y<0.; if(out_) far=min(far*3.,-e.y/d.y);
  // From over the ground: through the opening alone. It closes some way off, where the ground is no longer the plane it is cut in.
  float t0=.02, hole=1.; if(BED==0&&!wet&&e.y>0.){ if(d.y>-1e-3) discard; t0=-e.y/d.y; vec3 p0=vec3(e.x+d.x*t0,0.,e.z+d.z*t0); hole=smoothstep(-.12-t0*iSize.x,.12+t0*iSize.x,walls(p0)-9.*smoothstep(25.,110.,abs(p0.x))); if(hole<=0.) discard; far+=t0; }
  vec3 lost=lossTo(wet);
  bool pool=level>0.&&level<far; vec3 p=e, r=d, part=vec3(1.), slope, rough; float start=t0, end=pool?level:far; t=1e9;      // pool: the ray meets the water in the crack
  for(int leg=0;leg<2-BED;leg++){                  // the second one: what the water mirrors
    float go=walk(p,r,start,end,slope,rough); if(leg==0) t=pool?min(go,level):go;
    if(go<end){ vec3 seen=lit(p+r*go,r,go,slope,rough); L+=part*(leg==0?seen:seen*exp(-lost*min(go,40.))); break; }
    if(leg>0) break;
    if(!pool){ if(out_&&far<iAim.w*2.99) L=iDay.rgb*(.10+.5*soft(vec3(e.xz*.1+d.xz*9.,iState.x*.6)))*smoothstep(.0,.35,d.y); else if(out_) L=iDay.rgb*.30*exp(-(-e.y/d.y-far)/55.)*smoothstep(.0,.35,d.y); break; }
    p=e+d*level; float foot=level*iSize.x, k=iState.x, a=.02+foot; vec2 u=p.xz;
    // It boils in the cold: domes of bubbles come up and burst.
    vec3 h=vec3(0.); for(int i=0;i<3;i++){ vec2 at=u+(i==1?vec2(a,0.):i==2?vec2(0.,a):vec2(0.)); float b=soft(vec3(at.x*1.1,k*1.4,at.y*1.1))*.30+soft(vec3(at.x*3.3+5.,k*3.1,at.y*3.3))*.11+(foot<.03?soft(vec3(at.x*11.,k*6.,at.y*11.))*.028:0.); if(i==0) h.x=b; else if(i==1) h.y=b; else h.z=b; }
    vec3 n=normalize(vec3(h.x-h.y,a,h.x-h.z)); if(wet) n=-n;
    float c=max(-dot(d,n),0.), f; float foam=smoothstep(.24,.42,h.x+.07*soft(vec3(u*7.,k*5.)))*(.35+.65*soft(vec3(u*19.,k*4.)))*.8; r=reflect(d,n); float s1=lampAt(p-e);
    if(wet){ float s=1.-1.777*(1.-c*c); f=s<=0.?1.:mix(.03,1.,pow(1.-sqrt(s),3.)); } else f=.02+.98*pow(1.-c,5.);
    r.y=wet?min(r.y,-.05):max(r.y,.05); r=normalize(r);
    vec3 under=wet?vec3(.30,.36,.38)*s1*.5+iDay.rgb*iDay.w:vec3(.012,.045,.055)*s1*3., way=exp(-lost*length(p-e-iLamp.xyz))*iTint.rgb;
    L=(under*(1.-f)+vec3(.80,.86,.88)*foam*s1*(.35+.65*max(n.y*(wet?-1.:1.),0.)))*way; part=way*f; p+=r*.03; start=.02; end=22.; }
  t=min(t,far); vec3 way=exp(-lost*t); L=L*way*smoothstep(0.,.18,1.-(t-t0)/iAim.w+(out_?1.:0.));
  if(BED==1&&iState.y<.5){ vec4 s=smoke(e,d,t,jit); L=L*(1.-s.a)+s.rgb; }
  L+=glowTo(d,t,jit,wet)*(1.-.5*iState.y); if(iState.w>0.&&wet) L+=vec3(.016,.075,.10)*iState.w*(1.-exp(-t*.011));
  if(!wet) L+=iDay.rgb*iDay.w*.10*(1.-exp(-t*.05));
  L/=1.+.30*max(L.r,max(L.g,L.b)); L+=(jit-.5)*.0006; o=vec4(rtsEncodeScene(max(L,vec3(0.))),1.)*iState.z*hole; }
)";
    // Grains: ice that flies up with the vapour, flakes and small bubbles in the water. Streaks as long as the way of one sixtieth of a second.
    static constexpr const char* kDrift=R"(
out vec2 vQ; out vec3 vC;
float bit(int n){ uint h=uint(n)*0x8da6b343u; h^=h>>13; h*=0x5bd1e995u; h^=h>>15; return float(h>>8)*5.9604645e-8; }
void main(){ int id=gl_VertexID/6, k=gl_VertexID%6; vec2 c=vec2(k==1||k==2||k==4?1.:-1.,k==2||k==4||k==5?1.:-1.); vQ=c;
  vec3 h=vec3(bit(id*3),bit(id*3+1),bit(id*3+2)); vec3 p=(fract(h-iDrift.xyz)-.5)*11.; float far=length(p), big=mix(.0009,.0032,pow(bit(id+7001),4.))*(iSize.z>.5?1.:.8);
  float z=-dot(p,uZ.xyz); vec2 s=vec2(dot(p,uX.xyz),dot(p,uY.xyz)); float w=max(big,z*iSize.x*.55); vec3 fall=vec3(0.,1.,0.)*(iDrift.w*.5);
  vec2 a=vec2(dot(fall,uX.xyz),dot(fall,uY.xyz)); float l=length(a); vec2 on=l>1e-6?a/l:vec2(0.,1.); s+=on*c.y*(w+l)+vec2(on.y,-on.x)*c.x*w;
  vec3 v=p-iLamp.xyz; float light=iLamp.w*smoothstep(.70,.93,dot(normalize(v),iAim.xyz))/(dot(v,v)+.5); float dim=(big*big)/(w*w)*w/(w+l);
  vC=vec3(.95,.98,1.)*iTint.rgb*exp(-(iSize.z>.5?iWater.rgb:vec3(.01))*(far+length(v)))*min(light,3.)*dim*smoothstep(5.5,4.,far)*(iSize.z>.5?.8:1.3)*iState.z;
  if(z<.12||(iSize.z<.5&&p.y+iEye.y<iCave.x)){ gl_Position=vec4(0.,0.,2.,1.); return; } gl_Position=vec4(s/z/uLens.xy+uLens.zw,0.,1.); }
)";
    static constexpr const char* kDriftSkin="in vec2 vQ; in vec3 vC; layout(location=0) out vec4 o; void main(){ float k=1.-dot(vQ,vQ); if(k<=0.) discard; o=vec4(rtsEncodeScene(vC*k),0.); }\n";
};
} // namespace genesis::world
