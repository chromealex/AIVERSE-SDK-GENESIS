#pragma once
// Air of a planet from the ground to space for every shader of the viewer, block U2. Air.h binds it in scene axes.
//   vec3 airSun(float r, float mu)      light of the star at r metres from the centre, on a surface that faces it
//   vec3 airSky(float mu)               light of the sky on level ground, mu: height of the star
//   void airHaze(vec3 d, float t, out vec3 L, out vec3 T)   the air between the eye and t metres along d
// Rayleigh, haze and ozone; light scattered many times after Hillaire (2020).
#include "Volume.h"

namespace genesis::world {

/// The keys of `air` in globe.json (src/Sky.h).
struct AirModel {
    double rayleighPermille=1000, rayleighHeightM=8000, miePermille=1000, mieHeightM=1200, mieTint[3]={1000,1000,1000};
    bool ozone=false;
    double dust=0;                          // 1: the haze is the dust of Mars, see airPhD
    double groundPermille[3]={0,0,0};       // of the star's light on level ground, `air.ground` of globe.json; needed where the air is so thick that light scatters hundreds of times
};

class CloudAir {
public:
    static constexpr int kTextures=3;
    struct Block { float4 size, ray, haze, lost, ozone, sun, eye, to, torch[3], season, mist, fall, tint; };
    bool init(gfx::Device& dev) {
        trans_=target(dev,256,64,gfx::PixelFormat::RGBA16F,false,"air transmittance");
        multi_=target(dev,32,32,gfx::PixelFormat::RGBA16F,false,"air many times scattered");
        sky_=target(dev,128,1,gfx::PixelFormat::RGBA16F,false,"air sky light");
        const std::string head=glsl(0)+"in vec2 vUv; layout(location=0) out vec4 o;\n";
        return trans_.valid() && multi_.valid() && sky_.valid() && draws(dev,head);
    }
    /// How much of the light of the air stays before what it covers, 0..1: from space a camera is exposed for the ground, not for the veil.
    void veil(float share) { at_.ozone.w=share; }
    /// Fog, dust and what falls round the eye: aMist, aFall and aTint of Layer.h. Every frame, for the body at hand; zeros: clear.
    void weather(float4 mist, float4 fall, float4 tint) { at_.mist=mist; at_.fall=fall; at_.tint=tint; }
    void set(const AirModel& a, double radius) {
        const double k=a.rayleighPermille/1000, mie=a.miePermille/1000*4.4e-6;
        at_.size={float(radius),float(radius+std::clamp(std::max(a.rayleighHeightM,a.mieHeightM)*8.5,12000.0,160000.0)),float(a.rayleighHeightM),float(a.mieHeightM)};
        at_.ray={float(5.75e-6*k),float(13.5e-6*k),float(33.1e-6*k),0};
        at_.haze={float(mie*a.mieTint[0]*.95e-3),float(mie*a.mieTint[1]*.95e-3),float(mie*a.mieTint[2]*.95e-3),0};
        at_.lost={float(mie),float(mie),float(mie),0}; at_.sun.w=float(a.dust);
        if (a.dust>0) { const double k[3]={1+.029*a.dust,1,1-.027*a.dust}; at_.lost.x*=float(k[0]); at_.lost.z*=float(k[2]); at_.haze.x*=float(k[0]); at_.haze.z*=float(k[2]); }     // it takes a little more red than blue, so a low sun turns blue
        at_.ozone=a.ozone ? float4{.65e-6f,1.88e-6f,.085e-6f,1} : float4{0,0,0,1};
        // Under an air as thick as that of Venus all the light has been scattered many times: the sheets, which follow it a few times, leave the
        // ground black. There the colour is the calculated one, and it is as bright as a dull day: an eye opens up for it.
        const double deep=std::clamp((double(at_.ray.x)*a.rayleighHeightM+double(at_.lost.x)*a.mieHeightM-1.5)/3.5,0.0,1.0), most=std::max({a.groundPermille[0],a.groundPermille[1],a.groundPermille[2],1e-6})/(.6*deep*.31830989);
        at_.ray.w=float(a.groundPermille[0]/most); at_.haze.w=float(a.groundPermille[1]/most); at_.lost.w=float(a.groundPermille[2]/most);
        fresh_=false;
    }
    /// Under so thick an air that its light on the ground is the calculated one.
    bool closed() const { return at_.ray.w>0; }
    /// Once a frame, outside any pass.
    void prepare(gfx::Device& dev, const Frame& f, const Lens& lens) {
        constexpr float pi=3.14159265f;
        const float4 sun{f.sunColor.x*pi,f.sunColor.y*pi,f.sunColor.z*pi,at_.sun.w};
        // The sheets do not notice a star that comes a little closer along the orbit.
        if (std::fabs(sun.x-drawn_)>drawn_*.005f) { fresh_=false; drawn_=sun.x; }
        at_.sun=sun; at_.eye=pack(f.eye);
        at_.to=pack(f.turn[0]*double(f.sun.x)+f.turn[1]*double(f.sun.y)+f.turn[2]*double(f.sun.z)); (void)lens;
        f.torch.pack(at_.torch,[&](aiverse::render::float3 v) { return f.toBodyAxis(v); });
        if (fresh_) return;
        fresh_=true;
        const auto run=[&](const Program& p, gfx::TextureHandle to) {
            if (!openTargets(dev,{to},false,true)) { fresh_=false; return; }
            p.use(dev); dev.setTexture(0,to==trans_ ? gfx::TextureHandle{} : trans_); dev.setTexture(1,to==sky_ ? multi_ : gfx::TextureHandle{}); dev.setTexture(2,{});
            dev.setUniforms(2,&at_,sizeof(at_)); dev.draw(3); dev.endPass(); };
        run(drawTrans_,trans_); run(drawMulti_,multi_); run(drawSky_,sky_);
    }
    const Block& block() const { return at_; }
    void bind(gfx::Device& dev, int first) const { bind(dev,first,at_); }
    void bind(gfx::Device& dev, int first, const Block& b) const {
        dev.setTexture(first,trans_); dev.setTexture(first+1,multi_); dev.setTexture(first+2,sky_); dev.setUniforms(2,&b,sizeof(b));
    }
    /// A phone takes fewer steps along a ray. Set before the first shader is made.
    static inline bool lean=false;
    /// The functions, with the sheets in three slots from `first`.
    static std::string glsl(int first) {
        const auto t=[&](int i) { return "tex"+std::to_string(first+i); };
        return "uniform sampler2D "+t(0)+","+t(1)+","+t(2)+";\n#define AIR_TRANS "+t(0)+"\n#define AIR_MULTI "+t(1)+"\n#define AIR_SKY "+t(2)+"\n#define AIR_FAR "+(lean ? "4" : "6")+"\n#define AIR_RIM "+(lean ? "8" : "20")+(lean ? "\n#define SHADE_TAPS 1\n#define SHADE_AT(j) vec2(0.)\n" : "\n#define SHADE_TAPS 4\n#define SHADE_AT(j) ((vec2(float(j&1),float(j>>1))-0.5)*1.5)\n")+kAirBlock+kTorchGlsl+kAir;
    }
    std::string error() const { return drawTrans_.error()+drawMulti_.error()+drawSky_.error(); }
    void shutdown(gfx::Device& dev) { drop(dev,trans_); drop(dev,multi_); drop(dev,sky_); }
private:
    Block at_{};
    bool fresh_=false;
    float drawn_=0;
    gfx::TextureHandle trans_, multi_, sky_;
    /// The three shaders are the same for every body: built once, kept for all that come. Anew for each world they held the page for a fifth of a second.
    static bool draws(gfx::Device& dev, const std::string& head) {
        static gfx::Device* made=nullptr; if (made==&dev && drawSky_.valid()) return true;
        drawTrans_={}; drawMulti_={}; drawSky_={}; made=&dev;
        return drawTrans_.init(dev,"air transmittance",{head+kTrans,3,3}) && drawMulti_.init(dev,"air many times scattered",{head+kMulti,3,3}) && drawSky_.init(dev,"air sky light",{head+kSky,3,3});
    }
    static inline Program drawTrans_, drawMulti_, drawSky_;

    static constexpr const char* kAir=R"(
vec2 hit(vec3 o,vec3 d,float r){ float b=dot(o,d), c=(length(o)-r)*(length(o)+r), q=b*b-c; if(q<0.) return vec2(1e30,-1e30); q=sqrt(q); return vec2(-b-q,-b+q); }
vec3 airDens(float a){ return vec3(exp(-max(a,0.)/aSize.z),exp(-max(a,0.)/aSize.w),max(0.,1.-abs(a-3.1*aSize.z)/(1.9*aSize.z))); }
vec3 airTrans(float r,float mu){ float x=clamp((r-aSize.x)/(aSize.y-aSize.x),0.,1.); return textureLod(AIR_TRANS,vec2(.5+.5*sign(mu)*sqrt(abs(mu)),sqrt(x)),0.).rgb; }
vec3 airMulti(float r,float mu){ return textureLod(AIR_MULTI,vec2(mu*.5+.5,clamp((r-aSize.x)/(aSize.y-aSize.x),0.,1.)),0.).rgb; }
float airPhR(float c){ return .0596831*(1.+c*c); }
float airPhM(float c){ const float g=.78; float k=1.+g*g-2.*g*c; return .0795775*((1.-g*g)/(k*sqrt(k))*.9+.1); }
// Grains of Mars' dust, 1.5 um: blue goes ahead in a narrow beam, red spreads wide. So the sky is tan and blue only round the sun. Two lobes laid
// over Mie's sums for 680, 550 and 440 nm (refraction 1.5, absorption after the share of light a grain gives back).
vec3 airPhD(float c){ const vec3 g=vec3(.926,.941,.953), w=vec3(.535,.622,.739); const float h=.6; vec3 k=1.+g*g-2.*g*c; float m=1.+h*h-2.*h*c; return .0795775*(w*(1.-g*g)/(k*sqrt(k))+(1.-w)*(1.-h*h)/(m*sqrt(m))); }
vec3 airSun(float r,float mu){ return aSun.rgb*airTrans(r,mu); }
vec3 airSky(float mu){ return textureLod(AIR_SKY,vec2(mu*.5+.5,.5),0.).rgb+aTint.w*vec3(.72,.82,1.); }
void airWalk(vec3 p,vec3 d,vec3 s,float a,float b,int n,out vec3 L,out vec3 T){ float c=dot(d,s), e=b-a; L=vec3(0.); T=vec3(1.); if(e<=0.) return;
  vec3 pm=aSun.w>0.?airPhD(c):vec3(airPhM(c)); float pr=airPhR(c);
  // Short steps where the air is thick: at the far end of a way down, at the near end of a way up; evenly along the edge of a planet.
  float ra=length(p+d*a), rb=length(p+d*b), even=a>0.&&abs(ra-rb)<1e-4*ra?1.:0.; bool down=ra>rb;
  for(int i=0;i<n;i++){ float u0=float(i)/float(n), u1=float(i+1)/float(n); u0=mix(down?u0*(2.-u0):u0*u0,u0,even); u1=mix(down?u1*(2.-u1):u1*u1,u1,even); vec3 x=p+d*(a+e*(u0+u1)*.5); float dt=e*(u1-u0), r=length(x), mu=dot(x,s)/r; vec3 q=airDens(r-aSize.x), ex=aRay.rgb*q.x+aLost.rgb*q.y+aOzone.rgb*q.z, st=exp(-ex*dt);
    vec3 S=(aRay.rgb*q.x*pr+aHaze.rgb*q.y*pm)*airTrans(r,mu)+(aRay.rgb*q.x+aHaze.rgb*q.y)*airMulti(r,mu); L+=T*S*(1.-st)/max(ex,vec3(1e-12)); T*=st; }
  L*=aSun.rgb; }
// Fog or dust that thins out with the height, and the rain near the eye, over the haze behind them. Below the level of the ground there the fog is as thick as on it.
void airMist(vec3 d,float t,inout vec3 L,inout vec3 T){ if(aMist.x+aFall.x<=0.) return; float r=length(aEye.xyz), up=dot(aEye.xyz,d)/r, mu=dot(aEye.xyz,aTo.xyz)/r, s=min(t,3e4), od=0.;
  if(aMist.x>0.){ float a=max(aMist.y,0.), b=max(aMist.y+up*s,0.), e=exp(-a/aMist.z), k=b-a; od=aMist.x*s*(abs(k)<.02*aMist.z?e:aMist.z*(e-exp(-b/aMist.z))/k); }
  if(aFall.x>0.) od+=aFall.x*min(up>1e-3?min(s,aFall.w/up):s,1200.);
  float k=exp(-od); vec3 sun=airSun(max(r,aSize.x),mu)*max(mu+.02,0.)*aMist.w; L=mix(aTint.rgb*((sun+airSky(mu)*(.45+.55*aMist.w))*.25+airSun(max(r,aSize.x),mu)*aMist.w*aMist.w*airPhM(dot(d,aTo.xyz))*.35*exp(-aFall.x*5e3)),L,k); T*=k; }
void airHaze(vec3 d,float t,out vec3 L,out vec3 T){ vec2 h=hit(aEye.xyz,d,aSize.y); if(h.y<=0.||h.x>=t){ L=vec3(0.); T=vec3(1.); return; } float a=max(h.x,0.), b=min(h.y,t); airWalk(aEye.xyz,d,aTo.xyz,a,b,b-a<aSize.w?2:b-a<aSize.w*8.?3:AIR_FAR,L,T); L*=aOzone.w; airMist(d,t,L,T); }
)";
    static constexpr const char* kTrans=R"(
void main(){ float r=aSize.x+vUv.y*vUv.y*(aSize.y-aSize.x), q=vUv.x*2.-1., mu=sign(q)*q*q; vec3 p=vec3(0.,r,0.), d=vec3(sqrt(1.-mu*mu),mu,0.); vec2 g=hit(p,d,aSize.x);
  if(g.x>0.&&g.x<1e29){ o=vec4(0.,0.,0.,1.); return; } float e=hit(p,d,aSize.y).y; vec3 t=vec3(0.); for(int i=0;i<48;i++) t+=airDens(length(p+d*e*(float(i)+.5)/48.)-aSize.x); t*=e/48.;
  o=vec4(exp(-(aRay.rgb*t.x+aLost.rgb*t.y+aOzone.rgb*t.z)),1.); }
)";
    static constexpr const char* kMulti=R"(
void main(){ float mu=vUv.x*2.-1., r=aSize.x+max(vUv.y,.002)*(aSize.y-aSize.x); vec3 s=vec3(sqrt(max(0.,1.-mu*mu)),mu,0.), L=vec3(0.), F=vec3(0.);
  for(int i=0;i<48;i++){ float z=1.-(2.*float(i)+1.)/48., a=float(i)*2.39996; vec3 d=vec3(sqrt(1.-z*z)*cos(a),z,sqrt(1.-z*z)*sin(a)), p=vec3(0.,r,0.); float g=hit(p,d,aSize.x).x; bool gr=g>0.&&g<1e29; float e=gr?g:hit(p,d,aSize.y).y; vec3 T=vec3(1.);
    for(int k=0;k<16;k++){ vec3 x=p+d*e*(float(k)+.5)/16.; float rr=length(x); vec3 q=airDens(rr-aSize.x), sc=aRay.rgb*q.x+aHaze.rgb*q.y, ex=aRay.rgb*q.x+aLost.rgb*q.y+aOzone.rgb*q.z, st=exp(-ex*e/16.), in1=(1.-st)/max(ex,vec3(1e-12)); L+=T*sc*in1*airTrans(rr,dot(x,s)/rr)*.0795775; F+=T*sc*in1; T*=st; }
    if(gr){ float c=max(dot(normalize(p+d*e),s),0.); L+=T*airTrans(aSize.x,c)*c*.0795775; } }
  L/=48.; F/=48.; float over=aRay.x*aSize.z*exp(-(r-aSize.x)/aSize.z)+aLost.x*aSize.w*exp(-(r-aSize.x)/aSize.w);
  o=vec4(L/(1.-min(F,vec3(.97)))+vec3(aRay.w,aHaze.w,aLost.w)*smoothstep(-.12,.35,mu)*(1.-exp(-over)),1.); }
)";
    static constexpr const char* kSky=R"(
void main(){ float mu=vUv.x*2.-1.; vec3 s=vec3(sqrt(max(0.,1.-mu*mu)),mu,0.), p=vec3(0.,aSize.x+2.,0.), E=vec3(0.);
  for(int i=0;i<64;i++){ float z=sqrt((float(i)+.5)/64.), a=float(i)*2.39996; vec3 d=vec3(sqrt(1.-z*z)*cos(a),z,sqrt(1.-z*z)*sin(a)), L, T; airWalk(p,d,s,0.,hit(p,d,aSize.y).y,20,L,T); E+=L; }
  o=vec4(E/64.*3.14159265*(aRay.w>0.?4.6:1.)+vec3(.0022,.0028,.004)*smoothstep(.02,-.14,mu),1.); }   // starlight, brighter than it is: an eye used to the dark; under the air of Venus the eye is set for the ground, not for the glow at the horizon
)";
};

} // namespace genesis::world
