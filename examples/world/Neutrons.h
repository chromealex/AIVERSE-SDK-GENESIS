#pragma once
// Neutron stars and pulsars: the glowing ball bent open by its own pull, its hot spots, the beams that sweep round, the magnetic field, and
// the cloud around it (Nebula.h). The sky behind is bent by Holes.h: seen from outside, a star and a hole of one mass bend it alike.
// One layer of the common scene. The numbers are those of Neutron.h; what is measured and what is drawn: docs/neutron-stars.md.
//
//   layer.add(body, spec);  layer.slower(body)    how many times slower it is shown turning: the page has to say so
//   layer.unseen(false)     leaves out what no eye would see: beams and lines of the field
#include "Nebula.h"
#include "Neutron.h"
#include <cstring>
#include <map>
#include <numbers>

namespace genesis::world {

struct NeutronSpot { double low=0, lon=0, wide=.05, heat=2, inner=0; };    // radians: from the axis, around it, radius; heat over that of the rest; hole of a ring
struct NeutronSpec {
    double radius=12e3, metre=2067;     // m; GM/c2, m
    double turn=0;                      // s; 0: nobody has seen it turn, no beams
    double lean=.7;                     // from the axis of the turning to the magnetic one, radians
    double kelvin=1e6;
    bool magnetar=false;                // a twisted field, a cracked crust
    bool field=true;                    // false: neither turning nor a field has been found
    double dim=1;                       // of the beams: some stars have none that is seen
    std::array<NeutronSpot,4> spots{}; int count=0;
    NebulaSpec nebula;
    std::uint32_t seed=1;
    double wide() const { return radius/metre; }
};
struct NeutronQuality {
    int steps=60, fine=6; NebulaQuality nebula;
    static NeutronQuality phone() { return {26,4,NebulaQuality::phone()}; }
};

class Neutrons final : public Layer {
public:
    explicit Neutrons(NeutronQuality q={}) : quality_(q) {}
    const char* name() const override { return "neutrons"; }

    bool init(gfx::Device& dev) override {
        if (!dev.supports(gfx::PixelFormat::RGBA16F) || !dev.supportsRenderTargetPasses()) { error_="neutrons: this backend cannot draw them yet"; return false; }
        const std::string head="#define STEPS "+std::to_string(quality_.steps)+"\n#define FINE "+std::to_string(quality_.fine)+"\n"+kPlaceGlsl+kBlocks+kLensGlsl+kShared;
        gfx::TextureDesc t; t.width=kBent; t.height=1; t.format=gfx::PixelFormat::RGBA32F; t.filter=gfx::Filter::Nearest; t.label="neutron light"; bent_=dev.createTexture(t);
        const std::uint32_t none=0; gfx::TextureDesc n; n.width=n.height=1; n.data=&none; none_=dev.createTexture(n);
        ok_=surface_.init(dev,"neutron star",{head+kSurface,2,4,{gfx::PixelFormat::RGBA16F},gfx::BlendMode::Opaque,true,true}) &&
            around_.init(dev,"neutron star surroundings",{head+kAround,4,4,{gfx::PixelFormat::RGBA16F},gfx::BlendMode::Premultiplied,true}) &&
            noise_.init(dev,64) && nebula_.init(dev,quality_.nebula) && bent_.valid() && none_.valid();
        if (!ok_) error_="neutrons: "+surface_.error()+around_.error()+noise_.error()+nebula_.error()+std::string(dev.lastError());
        return ok_;
    }
    void add(int body, const NeutronSpec& s) { Star q; q.spec=s; stars_[body]=q; }
    void remove(int body) { stars_.erase(body); }
    /// Grows cooler and slower and its cloud wider without a new start of its turning.
    void change(int body, const NeutronSpec& s) { const auto i=stars_.find(body); if (i==stars_.end()) add(body,s); else i->second.spec=s; }
    const NeutronSpec* spec(int body) const { const auto i=stars_.find(body); return i==stars_.end() ? nullptr : &i->second.spec; }
    double slower(int body) const { const auto i=stars_.find(body); return i==stars_.end() ? 1 : i->second.slow; }
    /// It is seen turning: frames are needed.
    bool alive(int body, double altitude) const { const auto* s=spec(body); return s && altitude<reach(*s)*40; }
    void unseen(bool on) { unseen_=on; }
    /// How much of its cloud is drawn by Nebulae.h, from a photograph: that share is left out here.
    void covered(int body, double share) { coveredOf_=share>0 ? body : -1; covered_=share; }
    bool unseen() const { return unseen_; }
    void instant(bool on) { instant_=on; }
    /// For stills: the turn of the star, radians.
    void face(int body, double angle) { const auto i=stars_.find(body); if (i!=stars_.end()) i->second.phase=angle; }

    void prepare(gfx::Device& dev, const Frame& f) override {
        asked_=true; ready_=noise_.step(dev,instant_ ? 1<<30 : 6); const auto i=stars_.find(f.body); if (!ok_ || i==stars_.end()) return;      // until the noise is made the star shines without its pattern: never a black ball
        Star& s=i->second; const auto& q=s.spec; s.slow=neutron::slower(q.turn,f.altitude,q.radius);
        const double turn=q.turn>0 ? q.turn : 7; s.phase=std::fmod(s.phase+2*kPi*std::min(double(f.dt),.1)/(turn*s.slow),2*kPi); s.age=std::fmod(s.age+std::min(double(f.dt),.1),3600.);      // whole numbers of everything that runs by it
        flow(s,f,std::min(double(f.dt),.1));
        // From several places at once only the one at hand has its cloud.
        if (f.body==coveredOf_ && covered_>.997) s.cloud={}; else if (ready_ && q.nebula.kind!=NebulaSpec::None) { s.cloud=nebula_.draw(dev,f.body,q.nebula,noise_,Lens::of(f),f.eye,f.width,f.height); s.outside=Nebula::outside(q.nebula,length(f.eye)); }
        const double R=q.wide(), r=std::max((q.radius+std::max(f.altitude,.5))/q.metre,R*(1+1e-6)), edge=neutron::edge(R,r);
        if (s.cloud.valid() && !s.outside && r<1e5 && (r!=bentAt_ || bentOf_!=f.body)) {
            const hole::Eye eye(r,hole::hover(r)); std::array<float,kBent*4> all{};
            for (int k=0;k<kBent;++k) { const double x=double(k)/(kBent-1); all[std::size_t(k)*4]=float(eye.look(std::min(edge+(kPi-edge)*x*x,kPi-1e-9)).turn); }
            dev.updateTexture(bent_,0,0,kBent,1,all.data(),kBent*16); bentAt_=r; bentOf_=f.body;
        }
        block(s,f,R,r,edge);
    }
    void opaque(gfx::Device& dev, const Frame& f) override {
        const auto i=stars_.find(f.body); if (!ok_ || i==stars_.end() || f.pixels<.4) return;
        surface_.use(dev); bind(dev,i->second,f); dev.draw(3);
    }
    void blend(gfx::Device& dev, const Frame& f) override {
        const auto i=stars_.find(f.body); if (!ok_ || i==stars_.end()) return;
        around_.use(dev); bind(dev,i->second,f); dev.setTexture(2,bent_); dev.setTexture(3,i->second.cloud.valid() ? i->second.cloud : none_); dev.draw(3);
    }
    double ready() const override { return std::exchange(asked_,false) ? noise_.share() : 1; }
    const std::string& error() const { return error_; }
    void shutdown(gfx::Device& dev) override { drop(dev,bent_); drop(dev,none_); noise_.shutdown(dev); nebula_.shutdown(dev); surface_.shutdown(dev); around_.shutdown(dev); stars_.clear(); ok_=false; }

private:
    static constexpr int kBent=192;
    struct View { float lens[4]; float4 x, y, z; float clip[4]; float4 more; };
    struct Block { float4 out, ray, size, turn, magnet, look, at[6], bend[7], spot[4], heat[4]; };       // as kBlocks
    struct Star { NeutronSpec spec; Block block{}; double phase=0, age=0, slow=1; Vec flow[6]{}; gfx::TextureHandle cloud; bool outside=false; };

    static double reach(const NeutronSpec& s) { return std::max(s.turn>0 ? neutron::cylinder(s.turn)*4 : 0,s.radius*40); }
    void block(Star& s, const Frame& f, double R, double r, double edge) const {
        const auto& q=s.spec; Block& b=s.block; const Vec out=length(f.eye)>0 ? normalize(f.eye) : Vec{1,0,0}; const double c=std::cos(s.phase), n=std::sin(s.phase);
        const auto own=[&](Vec v) { return Vec{v.x*c-v.z*n,v.y,v.x*n+v.z*c}; };      // the axes that turn with the star
        b.out=pack(out,r/R); b.ray={float(edge),float(neutron::widest(R)/R),float(1/R),float(f.altitude/q.radius)};
        b.size={float(q.radius),float(neutron::equator(q.radius,q.turn)),float(neutron::beam(q.turn)),float(q.turn>0 ? neutron::cylinder(q.turn)/q.radius : 1e9)};
        b.turn={float(c),float(n),float(s.age),float(neutron::fades(R)/std::sqrt(1-2/r))};
        b.magnet={float(std::sin(q.lean)),float(std::cos(q.lean)),q.magnetar ? 1.f : 0.f,float(q.count)};
        // How far the beams are drawn follows the eye out, up to four times the way at which nothing can turn with the star any more.
        const double eye=r/R, far=std::min(std::max(eye*3,40.),std::max(b.size.w*4.5,40.)); const double gone=1-course::smooth(std::log(reach(q)*6),std::log(reach(q)*60),std::log(std::max(f.altitude,1.)));
        // The glow grows a little when the beam sweeps over the eye.
        double facing=0; if (q.turn>0) { const double back=std::min(eye/b.size.w,50.); const Vec e=own(out); const double a=back, x=e.x*std::cos(a)-e.z*std::sin(a), z=e.x*std::sin(a)+e.z*std::cos(a); (void)z;
            const double along=std::fabs(x*std::sin(q.lean)+e.y*std::cos(q.lean)), off=std::acos(std::min(along,1.)); facing=std::exp(-off*off/(b.size.z*b.size.z*1.4)); }
        b.look={float(far),float(unseen_ && q.turn>0 ? q.dim*gone : 0),float(unseen_ && q.field ? gone : 0),float(facing*(unseen_ ? 1 : 0))};
        // Noise repeats after one box: only what is read at whole multiples of its place may be cut at one, so the bending, wider than its box, has a place of its own.
        const Vec ground=own(out)*q.radius;
        const auto place=[&](double box, double shift, Vec moved) { const auto part=[&](double v, double m) { v=v/box+shift+m; return float(v-std::floor(v)); }; return float4{part(ground.x,moved.x),part(ground.y,moved.y),part(ground.z,moved.z),float(1/box)}; };
        for (int i=0;i<6;++i) { const double box=boxOf(q,i), shift=q.seed%17*.0571*(i+1); b.at[i]=place(box,shift,s.flow[i]); if (i>1) b.bend[i]=place(box/kBend,shift*kBend,s.flow[i]*(-.6)); if (i<3) b.bend[i<2 ? i : 6]=place(box/1.3,shift,{}); }
        for (int i=0;i<4;++i) { const auto& p=q.spots[std::size_t(i)]; b.spot[i]=pack(Vec{std::sin(p.low)*std::cos(p.lon),std::cos(p.low),-std::sin(p.low)*std::sin(p.lon)},p.wide); b.heat[i]={float(p.heat),float(p.inner),0,0}; }
    }
    static constexpr double kBend=.37;
    static double boxOf(const NeutronSpec& q, int i) { return std::array{q.radius*1.7,q.radius*.31,460.,57.,7.1,.83}[std::size_t(i)]; }
    /// The pattern lives without going anywhere: the noise is a volume, the ground cuts it, and the cut goes down through it. What is seen
    /// swells, parts and closes in place. The way is added up step by step, so neither a turn of the star nor a flight makes it leap.
    static void flow(Star& s, const Frame& f, double dt) {
        if (!(length(f.eye)>0)) return; const Vec o=normalize(f.eye); const double c=std::cos(s.phase), n=std::sin(s.phase); const Vec down{o.x*c-o.z*n,o.y,o.x*n+o.z*c};
        constexpr double pace[6]={0,0,.0025,.004,.006,.009};      // boxes a second: the wider, the slower
        for (int i=2;i<6;++i) { Vec& at=s.flow[i]; at=at+down*(pace[i]*dt); }
    }
    void bind(gfx::Device& dev, const Star& s, const Frame& f) {
        const Lens l=Lens::of(f); View v{}; std::copy(l.wide,l.wide+4,v.lens); std::copy(l.clip,l.clip+4,v.clip); v.x=pack(l.x); v.y=pack(l.y); v.z=pack(l.z);
        v.more={2*l.wide[1]/float(f.height),float(std::fmod(double(++tick_)*.61803399,1.)),s.cloud.valid() ? s.outside ? 1.f : 2.f : 0.f,f.body==coveredOf_ ? float(1-covered_) : 1.f};
        dev.setTexture(0,noise_.body()); dev.setTexture(1,noise_.soft()); dev.setUniforms(0,&v,sizeof v); dev.setUniforms(3,&s.block,sizeof s.block);
    }
    NeutronQuality quality_; bool ok_=false, ready_=false, unseen_=true, instant_=false; mutable bool asked_=false; std::uint32_t tick_=0;
    std::string error_; std::map<int,Star> stars_; Noise noise_; Nebula nebula_; Program surface_, around_; gfx::TextureHandle bent_, none_; double bentAt_=0, covered_=0; int bentOf_=-1, coveredOf_=-1;

    static constexpr const char* kBlocks=R"(
layout(std140) uniform U0 { vec4 uLens,uX,uY,uZ,uClip,uMore; };       // uMore: a pixel at one metre, 0..1 another every frame, the cloud: 1 a picture of this view, 2 of the whole sky
layout(std140) uniform U3 {
  vec4 nOut;      // the way from the star to the eye; how far, radii
  vec4 nRay;      // half the angle of the disc; closest pass of a ray that grazes the star, radii; GM/c2 in radii; altitude in radii
  vec4 nSize;     // radius, m; speed of the equator, c; half the width of a beam; where nothing turns with the star any more, radii
  vec4 nTurn;     // cosine and sine of the turn; seconds; frequency at the eye over that at the surface
  vec4 nMagnet;   // sine and cosine of the lean of the magnetic axis; a magnetar; how many spots
  vec4 nLook;     // how far beams go, radii; their light; that of the field; does a beam hit the eye
  vec4 nAt[6];    // the ground under the eye in the boxes of noise, 1/box
  vec4 nBend[7];  // the same for the wide noise that bends the threads; 0, 1 and 6: for the cracks of a magnetar
  vec4 nSpot[4];  // middle, radius
  vec4 nHeat[4];  // heat, hole of a ring
};
in vec2 vUv; layout(location=0) out vec4 o;
)";
    static constexpr const char* kShared=R"(
vec3 own(vec3 v){ return vec3(v.x*nTurn.x-v.z*nTurn.y,v.y,v.x*nTurn.y+v.z*nTurn.x); }
// Angle from the middle of the star, and the way to that side.
float aside(vec3 d,out vec3 t,out float ca,out float sa){ ca=-dot(d,nOut.xyz); t=d+nOut.xyz*ca; sa=length(t); t=sa>1e-7?t/sa:normalize(cross(nOut.xyz,vec3(.3,.5,.81))); return atan(sa,ca); }
// Colour of the glow. All that is hotter than a hundred thousand degrees looks the same blue white; the shades are drawn apart so that hot and cool can be told.
vec3 glow(float h){ float x=log2(max(h,.05)); return mix(mix(vec3(.03,.11,.85),vec3(.15,.40,1.),smoothstep(-1.4,.05,x)),vec3(1.,.95,.98),smoothstep(.05,1.7,x)); }
)";
    static constexpr const char* kSurface=R"(
uniform highp sampler3D tex0,tex1;
float ridge(float a,float k){ return 1.-min(abs(a-.5)*k,1.); }
void main(){
  vec3 d=lensRay(vUv), t; float ca, sa, a=aside(d,t,ca,sa); if(a>=nRay.x) discard;
  float r=nOut.w, m=nRay.z, b=r*sa/sqrt(1.-2.*m/r), x=b/nRay.y, mu2=max(1.-x*x,0.), mu=sqrt(mu2);
  // The angle at the centre between the eye and the place: arc() of Neutron.h, in radii.
  float D=nRay.w/r, A=mu2/max(b*b,1e-12), psi=0., was=sqrt(A); for(int i=0;i<8;i++){ float t1=float(i+1)*.125, u=1.-D*(t1-.0625), K=(1.+u)-2.*m*(1.+u+u*u), now=sqrt(A+D*K*t1); psi+=.25*D/max(was+now,1e-9); was=now; }
  float s=sin(psi), h=sin(psi*.5); vec3 q=t*s-nOut.xyz*(2.*h*h), n=normalize(nOut.xyz+q), qs=own(q)*nSize.x, ns=own(n);
  float path=nSize.x*sqrt(nRay.w*nRay.w+4.*r*h*h), foot=path*uMore.x/max(mu,.06);
  // The magnetic field lets heat out at its poles, less at its equator.
  float pole=abs(ns.x*nMagnet.x+ns.y*nMagnet.y), T=mix(.72,1.18,pole*pole);
  float w0=textureLod(tex0,nAt[0].xyz+qs*nAt[0].w,max(log2(foot*nAt[0].w*64.),0.)).a, w1=textureLod(tex0,nAt[1].xyz+qs*nAt[1].w,max(log2(foot*nAt[1].w*64.),0.)).a; T*=1.+(w0-.5)*.55+(w1-.5)*.28;
  for(int i=0;i<int(nMagnet.w);i++){ float g=2.*asin(min(length(ns-nSpot[i].xyz)*.5,1.)), w=nSpot[i].w, soft=w*.16+foot/nSize.x, jag=(w1-.5)*w*.5; float in_=smoothstep(w+soft,w-soft,g+jag); if(nHeat[i].y>0.) in_*=smoothstep(nHeat[i].y-soft,nHeat[i].y+soft,g+jag); T=mix(T,nHeat[i].x*(1.+(w1-.5)*.5),in_); }
  // Close up: threads of the hot thin air, a few centimetres deep, combed by the field, over a crust without a hill higher than a millimetre.
  float grain=0.; vec3 mag=normalize(vec3(nMagnet.x,nMagnet.y,0.)-ns*dot(vec3(nMagnet.x,nMagnet.y,0.),ns)+1e-5);
  for(int i=2;i<FINE;i++){ float k=nAt[i].w, lod=log2(foot*k*64.), see=1.-smoothstep(2.,4.5,lod); if(see<=0.) continue; vec3 p=nAt[i].xyz+qs*k; vec3 e=p+mag*(textureLod(tex1,nBend[i].xyz+qs*nBend[i].w,0.).g-.5)*.35;
    float v=textureLod(tex0,e,max(lod,0.)).a, v2=textureLod(tex0,e.zxy+vec3(.3),max(lod,0.)).a; grain+=see*((ridge(v,6.)*ridge(v2,4.)-.3)*.34+(v-.5)*.36); }
  T*=1.+grain*.62;
  if(nMagnet.z>.5){ float k=0.; for(int i=0;i<3;i++){ vec4 at=nBend[i<2?i:6]; vec3 p=at.xyz+qs*at.w; float lod=max(log2(foot*at.w*64.),0.); float v=ridge(textureLod(tex0,p.yzx,lod).a,30./(1.+lod*2.)); k+=v*v*(i==0?.9:i==1?.6:.3)*(1.-smoothstep(2.5,5.,lod)); } T*=1.+k*(1.1+.5*sin(nTurn.z*.69813170+w0*20.)); }     // the field of a magnetar strains the crust until it cracks
  // The side that comes at the eye is seen hotter, the one that runs away cooler.
  vec3 back=nOut.xyz*s-t*cos(psi), v=vec3(n.z,0.,-n.x)*nSize.y; float g=nTurn.w*sqrt(1.-dot(v,v))/(1.-dot(v,back)*x*1.0);
  float H=T*g/nTurn.w, near=smoothstep(.12,.0008,nRay.w); vec3 c=glow(H*mix(.92,1.2,near))*pow(H,mix(1.7,3.2,near))*(1.+.5*near)*(.28+.72*mix(mu,1.,near*.6));   // over the ground the whole view glows: it goes white hot
  float along=lensAlong(d); gl_FragDepth=lensDepth(max(path,.01),along); o=vec4(rtsEncodeScene(c*.42/(1.+.16*c)),1.);
}
)";
    static constexpr const char* kAround=R"(
uniform highp sampler3D tex0,tex1; uniform highp sampler2D tex2; uniform sampler2D tex3;
// Two bells of width one: the integral of exp(-x*x) up to x, over the root of pi.
float upTo(float x){ float a=abs(x), t=1./(1.+.47047*a), e=1.-((.7478556*t-.0958798)*t+.3480242)*t*exp(-a*a); return x<0.?-.5*e:.5*e; }
// A place as the magnet saw it when the light that is there now left: side ways over the way out, and how far along the axis.
vec3 seen(vec3 p,float r){ vec3 q=own(p); float a=min(r/nSize.w,40.), c=cos(a), s=sin(a); q=vec3(q.x*c-q.z*s,q.y,q.x*s+q.z*c); return vec3(q.x*nMagnet.y-q.y*nMagnet.x,q.z,q.x*nMagnet.x+q.y*nMagnet.y); }
float shellOf(vec3 q,float M){ float z=q.z/M; return log(M/max(1.-z*z,1e-3)/2.1)/.48242615; }
void main(){
  vec3 d=lensRay(vUv), t; float ca, sa, a=aside(d,t,ca,sa), r=nOut.w, m=nRay.z, px=uMore.x; vec3 c=vec3(0.); float cover=0.;
  bool ball=a<nRay.x && nRay.x>px*.4;
  if(!ball){
    // The cloud behind, bent as the sky is.
    if(uMore.z>.5){ vec4 g; if(uMore.z<1.5){ vec2 q=.9/vec2(textureSize(tex3,0)); g=(textureLod(tex3,vUv+q*vec2(.5,1.),0.)+textureLod(tex3,vUv+q*vec2(-1.,.5),0.)+textureLod(tex3,vUv+q*vec2(-.5,-1.),0.)+textureLod(tex3,vUv+q*vec2(1.,-.5),0.))*.25; } else { vec3 far=d; if(r*nSize.x<1e8&&a>nRay.x){ float x=sqrt((a-nRay.x)/(3.14159265-nRay.x))*191.; int i=min(int(x),190); float w=mix(texelFetch(tex2,ivec2(i,0),0).x,texelFetch(tex2,ivec2(i+1,0),0).x,x-float(i)); far=nOut.xyz*cos(w)+t*sin(w); }
        g=textureLod(tex3,vec2(atan(far.z,far.x)*.15915494+.5,asin(clamp(far.y,-1.,1.))*.31830989+.5),0.); }
      g*=uMore.w; c+=g.rgb*(uMore.z<1.5?1.:.35); cover=g.a; }     // beside the star the eye has narrowed
    // The ball outshines everything: light spread by the lens of the camera.
    float x=max(a-nRay.x,0.), R=clamp(nRay.x,px*1.2,.6), lit=smoothstep(.0,1.,3.14159265-a); if(nRay.x<px*.5) c+=vec3(.8,.9,1.)*1.4*exp(-a*a/(px*px*1.7));
    c+=vec3(.14,.34,1.)*lit*(.10*exp(-x*9./R)+.010*exp(-x*2.6/R)+(.0006+.02*nLook.w)*exp(-x*.3/max(R,px*3.)))*(1.+.6*nLook.w); }
  // Beams and field: along the bent ray, x''=-3 m h2 x/r5 with h the turning of the ray, all in radii.
  float far=nLook.x; if(nLook.y+nLook.z>.003){
    vec3 p, v; float w=0.; bool in_=r<far;
    if(in_){ p=nOut.xyz*r; v=normalize(t*sa-nOut.xyz*(ca*sqrt(1.-2.*m/r))); w=1.; } else { float b=r*sa, q=far*far-b*b; if(q>0.&&ca>0.){ p=t*(b*ca)+nOut.xyz*(b*sa); p=p*(b/max(length(p),1e-9)); p-=d*sqrt(q); v=d; w=1.; } }
    // The ground ends the ray: from low over it a step is longer than the way to the horizon and would come out behind.
    float wall=1e9; if(ball){ float R0=nRay.y, b=r*sa/sqrt(1.-2.*m/r), x=b/R0, mu2=max(1.-x*x,0.), D=nRay.w/r, A=mu2/max(b*b,1e-12), psi=0., was=sqrt(A); for(int i=0;i<8;i++){ float t1=float(i+1)*.125, u=1.-D*(t1-.0625), K=(1.+u)-2.*m*(1.+u+u*u), now=sqrt(A+D*K*t1); psi+=.25*D/max(was+now,1e-9); was=now; } float h=sin(psi*.5); wall=sqrt(nRay.w*nRay.w+4.*r*h*h); }
    if(w>0.){ float core=max(1.,r*.012), k=max(2.*(1.+log(2.*far/core))/float(STEPS),.05), h2=dot(cross(p,v),cross(p,v)), jit=fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715)))+uMore.y), R=length(p); vec3 s=seen(p,R); float beam=0., field=0., S=nSize.z, y=shellOf(s,R), gone=0.;
      for(int i=0;i<STEPS;i++){ float h=min(k*max(R,core)*(i==0?.8+.2*jit:1.),wall-gone); if(h<=0.) break; vec3 f=p*(-3.*m*h2/(R*R*R*R*R)); vec3 p1=p+v*h+f*(.5*h*h); float R1=length(p1); vec3 f1=p1*(-3.*m*h2/(R1*R1*R1*R1*R1)); v+=(f+f1)*(.5*h);
        vec3 s1=seen(p1,R1); float M=.5*(R+R1); if(R1<.98&&ball) break;
        if(nLook.y>.003){ vec2 e0=s.xy/R, e=s1.xy/R1-e0; float n=length(e), at=n>1e-6?-dot(e0,e)/(n*n):.5, off=n>1e-6?length(e0+e*at):length(e0), g=exp(-off*off/(S*S))*(n>S*.02?S/n*1.7724539*(upTo((1.-at)*n/S)-upTo(-at*n/S)):exp(-pow((.5-at)*n/S,2.)));
          if(g>1e-4){ float z=abs(s.z+s1.z)*.5/M; vec2 e2=(s.xy+s1.xy)*.5/M/S; float flow=textureLod(tex1,vec3(e2*.22+sign(s.z)*.3,log(M)*.55-nTurn.z*.09),0.).g; beam+=g*h/(S*M*1.7724539)*pow(M/core,-.42)*(.35+1.3*flow)*smoothstep(far,far*.3,M)*smoothstep(4.4,1.5,M/nSize.w)*step(.5,z); } }
        // Lines of the field: where the ray goes through one of a few nested shells of a dipole, twelve lines lie on each.
        if(nLook.z>.003){ float y1=shellOf(s1,R1); if(min(R,R1)<9.){ vec3 a0=s, a1=(s+s1)*.5; float ya=y, yb=shellOf(a1,length(a1)), ga=gone;
            for(int half_=0;half_<2;half_++){ for(int n=0;n<4;n++){ float edge=float(n), L=2.1*pow(1.62,edge); if((ya<edge)==(yb<edge)||L>=nSize.w) continue;
                float w=clamp((edge-ya)/(yb-ya),0.,1.), lo=0., hi=1., y0=ya, y2=yb; vec3 q=mix(a0,a1,w); for(int j=0;j<2;j++){ float yq=shellOf(q,length(q)); if((yq<edge)==(y0<edge)){ lo=w; y0=yq; } else { hi=w; y2=yq; } w=lo+(hi-lo)*clamp((edge-y0)/(y2-y0),0.,1.); q=mix(a0,a1,w); }
                float Q=length(q), z=q.z/Q, phi=(atan(q.y,q.x)+nMagnet.z*z*1.4)*1.90985932+edge*.5, off=abs(fract(phi)-.5)*.5235988*length(q.xy), way=ga+w*h*.5, wide=max(way*px*1.1,.004*Q);
                field+=exp(-off*off/(wide*wide))*pow(Q,-.7)*smoothstep(.12,.5,way/r)*min(way*px*4./wide+.35,1.); }
              a0=a1; a1=s1; ya=yb; yb=y1; ga+=h*.5; } }
          y=y1; }
        if(R1>far*1.01||R1<1.&&!ball) break; gone+=h; p=p1; R=R1; s=s1; }
      c+=mix(vec3(.26,.42,1.),vec3(.55,.40,1.),nMagnet.z)*(beam*.06*nLook.y); c+=mix(vec3(.16,.42,.95),vec3(.85,.34,.75),nMagnet.z)*(field*(.10+.08*nMagnet.z)*nLook.z); } }
  o=vec4(rtsEncodeScene(c),clamp(cover*.8,0.,1.));
}
)";
};
} // namespace genesis::world
