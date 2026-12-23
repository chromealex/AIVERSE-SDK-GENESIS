#pragma once
// Red giants and supergiants: Betelgeuse, Antares, R Doradus, Mira. A star so wide and so weakly held that its gas boils in a few cells as
// wide as the orbit of the Earth, its outline is not round and its edge is a mist. One layer of the common scene; docs/odd-stars.md says
// what is measured, what is calculated and what is drawn.
//
// The cells are a list of places on the ball, each of which swells, wanders and closes again; a point belongs to all of them by a soft
// share, so nothing ever leaps when one of them wins. Gas streams from the middle of a cell to its borders and takes the fine pattern along.
//
//   layer.add(body, spec);   layer.pace(body)   how many times faster than in nature the gas moves: the page has to say so
#include "Volume.h"
#include <map>
#include <numbers>

namespace genesis::world {

struct SupergiantSpec {
    double radius=764*695700e3, kelvin=3600;
    double mass=17.5;               // Suns
    int cells=12;                   // on the whole ball
    double lump=.035;               // how far the outline leaves the round one, radii
    double mist=.035;               // height in which the gas over the edge thins out e times, radii
    double turnover=150*86400.;     // life of a large cell, s
    double pulse=0, period=1;       // share of the radius by which it swells and sinks, s
    float tint[3]{1,.45,.14};       // as in StarSpec
    std::uint32_t seed=1;
    /// Height in which the pressure of the gas falls e times, m: nothing on the surface can be finer than this.
    double scaleHeight() const { return 8314.46*kelvin/(1.3*mass*1.32712440018e20)*radius*radius; }
};
struct SupergiantQuality {
    int march=22, fine=4;           // steps through the mist; layers of the fine pattern
    static SupergiantQuality phone() { return {10,2}; }
};

class Supergiants final : public Layer {
public:
    explicit Supergiants(SupergiantQuality q={}) : quality_(q) {}
    const char* name() const override { return "supergiants"; }
    static constexpr double kLive=45;           // seconds in which a large cell lives here

    bool init(gfx::Device& dev) override {
        const std::string head="#define MARCH "+std::to_string(quality_.march)+"\n#define FINE "+std::to_string(quality_.fine)+"\n"+kPlaceGlsl+kBlocks+kLensGlsl+kShared;
        ok_=surface_.init(dev,"supergiant",{head+kSurface,2,4,{gfx::PixelFormat::RGBA16F},gfx::BlendMode::Opaque,true,true}) &&
            around_.init(dev,"supergiant mist",{head+kMist,2,4,{gfx::PixelFormat::RGBA16F},gfx::BlendMode::Premultiplied,true}) && noise_.init(dev,64);
        if (!ok_) error_="supergiants: "+surface_.error()+around_.error()+noise_.error()+std::string(dev.lastError());
        return ok_;
    }
    void add(int body, const SupergiantSpec& s) {
        Star q; q.spec=s; std::uint32_t h=s.seed*747796405u+2891336453u; const auto next=[&] { h=h*1664525u+1013904223u; return double(h>>8)/double(1<<24); };
        const int n=std::clamp(s.cells*2,4,kCells); q.count=n;              // half of them are open at a time
        for (int i=0;i<n;++i) { Cell& c=q.cells[std::size_t(i)]; const double y=1-(i+.5)*2/n, a=i*2.39996+next()*.9, r=std::sqrt(1-y*y); c.at={r*std::cos(a),y,r*std::sin(a)}; c.phase=next(); c.rate=.75+.5*next(); c.sway=next()*6.28; c.heat=next(); }
        stars_[body]=q;
    }
    void remove(int body) { stars_.erase(body); }
    const SupergiantSpec* spec(int body) const { const auto i=stars_.find(body); return i==stars_.end() ? nullptr : &i->second.spec; }
    double pace(int body) const { const auto* s=spec(body); return s ? s->turnover/kLive : 1; }
    bool shown(int body) const { return ready_ && stars_.count(body); }
    /// Light of the disc in the picture, as in StarBody.
    void exposure(float e) { exposure_=e; }
    void instant(bool on) { instant_=on; }
    /// For stills: so many seconds of the picture at once.
    void run(double seconds) { ahead_=seconds; }

    void prepare(gfx::Device& dev, const Frame& f) override {
        const auto i=stars_.find(f.body); if (!ok_ || i==stars_.end() || f.pixels<kLeast) return;
        asked_=true; ready_=noise_.step(dev,instant_ ? 1<<30 : 6);
        Star& s=i->second; s.age+=std::min(double(f.dt),.1)+std::exchange(ahead_,0); block(s,f);
    }
    void opaque(gfx::Device& dev, const Frame& f) override { draw(dev,f,surface_); }
    void blend(gfx::Device& dev, const Frame& f) override { draw(dev,f,around_); }
    double ready() const override { return std::exchange(asked_,false) ? noise_.share() : 1; }
    const std::string& error() const { return error_; }
    void shutdown(gfx::Device& dev) override { noise_.shutdown(dev); surface_.shutdown(dev); around_.shutdown(dev); stars_.clear(); ok_=ready_=false; }

private:
    static constexpr int kCells=32; static constexpr double kLeast=3;
    struct View { float lens[4]; float4 x, y, z; float clip[4]; float4 more; };
    struct Block { float4 eye, size, tint, heat, time, cell[kCells], look[(kCells+3)/4]; };      // as kBlocks
    struct Cell { Vec at; double phase=0, rate=1, sway=0, heat=0; };
    struct Star { SupergiantSpec spec; Block block{}; std::array<Cell,kCells> cells; int count=0; double age=0; };

    void draw(gfx::Device& dev, const Frame& f, const Program& p) {
        const auto i=stars_.find(f.body); if (!ok_ || !ready_ || i==stars_.end() || f.pixels<kLeast) return;
        const Lens l=Lens::of(f); View v{}; std::copy(l.wide,l.wide+4,v.lens); std::copy(l.clip,l.clip+4,v.clip); v.x=pack(l.x); v.y=pack(l.y); v.z=pack(l.z);
        v.more={2*l.wide[1]/float(f.height),float(std::fmod(double(++tick_)*.61803399,1.)),0,0};
        p.use(dev); dev.setTexture(0,noise_.body()); dev.setTexture(1,noise_.soft()); dev.setUniforms(0,&v,sizeof v); dev.setUniforms(3,&i->second.block,sizeof(Block)); dev.draw(3);
    }
    void block(Star& s, const Frame& f) const {
        const auto& q=s.spec; Block& b=s.block; const double t=s.age/kLive, beat=q.pulse>0 ? std::sin(t*q.turnover/q.period*2*std::numbers::pi) : 0;
        b.eye=pack(f.eye*(1/q.radius),q.radius); b.size={float(s.count),float(q.lump),float(q.mist),float(1+q.pulse*beat)};
        const double g=std::max({double(q.tint[0]),double(q.tint[1]),double(q.tint[2]),.01});
        // Bands of titanium oxide eat the green and blue of a cool giant (StarBody::block has the same).
        const double oxide=std::clamp((4500-q.kelvin)/1200,0.,1.);
        b.tint={float(q.tint[0]/g),float(q.tint[1]/g*(1-.42*oxide)),float(q.tint[2]/g*(1-.62*oxide)),exposure_*.215f};
        for (int i=0;i<3;++i) { const double um[3]={.61,.55,.465}, x=14387.77/(um[i]*q.kelvin); (&b.heat.x)[i]=float(x/(1-std::exp(-x))); }
        b.heat.w=float(1-.06*beat);                     // hotter while it is small
        const auto turn=[](double v) { return float(v-std::floor(v)); };
        // Whole numbers of circles, so that the noise is never cut.
        b.time={turn(t*1.7),turn(t*3.1),turn(t*.05),turn(t*.11)};
        for (int i=0;i<kCells;++i) {
            if (i>=s.count) { b.cell[i]={0,1,0,-9}; continue; }
            const Cell& c=s.cells[std::size_t(i)]; double p=t*.5*c.rate+c.phase; const double life=p-std::floor(p), open=std::sin(std::numbers::pi*life); const double born=std::floor(p);
            // Each time it opens somewhere else near its place; it is closed while it moves there.
            const double a=c.sway+born*2.4, w=.42; const Vec e=normalize(Vec{c.at.z,.001,-c.at.x}), m=cross(c.at,e); const Vec at=normalize(c.at+e*(w*std::cos(a)+.12*std::sin(2*std::numbers::pi*life))+m*(w*std::sin(a)+.12*std::cos(2*std::numbers::pi*life)));
            b.cell[i]=pack(at,-1.1*(1-std::pow(open,.6)));
            (&b.look[i/4].x)[i%4]=float(.5+.5*std::sin(c.heat*40+born*1.9));
        }
    }

    SupergiantQuality quality_; bool ok_=false, ready_=false, instant_=false; mutable bool asked_=false; float exposure_=1; double ahead_=0; std::uint32_t tick_=0;
    std::string error_; std::map<int,Star> stars_; Noise noise_; Program surface_, around_;

    static constexpr const char* kBlocks=R"(
layout(std140) uniform U0 { vec4 uLens,uX,uY,uZ,uClip,uMore; };       // uMore: a pixel at one metre, 0..1 another every frame
layout(std140) uniform U3 {
  vec4 gEye;       // the eye from the centre, radii; the radius, m
  vec4 gSize;      // how many cells, unevenness of the outline, height of the mist, how far the star has swollen
  vec4 gTint;      // colour of the star; light of the disc
  vec4 gHeat;      // powers of the temperature in red, green, blue light; heat of the whole star
  vec4 gTime;      // circling phases: fine, finer, outline, mist
  vec4 gCell[32];  // middle of a cell, how far it is closed
  vec4 gLook[8];   // its own heat, 0..1
};
in vec2 vUv; layout(location=0) out vec4 o;
)";
    static constexpr const char* kShared=R"(
uniform highp sampler3D tex0,tex1;
#define uGas tex0
#define uWide tex1
const vec3 kRim=vec3(.52,.19,.06);     // the light of the gas where the disc passes into the mist
// Two copies of the noise that take turns, so that it can be carried along `flow` for ever. -.5 .. .5.
vec4 living(vec3 p,vec3 flow,float phase){ float a=phase, b=fract(phase+.5), w=abs(2.*a-1.); vec4 x=textureLod(uGas,p-flow*(a-.5),0.)-.5, y=textureLod(uGas,p.yzx+.37-flow.yzx*(b-.5),0.)-.5; return (x*(1.-w)+y*w)/sqrt((1.-w)*(1.-w)+w*w); }
// The outline: a few wide swellings that come and go.
float outline(vec3 n){ float a=6.2831853*gTime.z; vec3 s=vec3(cos(a),sin(a),0.)*.13; float x=textureLod(uWide,n*.23+s,2.).g*.6+textureLod(uWide,n.zxy*.41-s.yzx+.4,1.).g*.4; return gSize.w*(1.+gSize.y*(x-.5)*4.); }
// Metres are radii here. The way to a ball, below 0: missed.
vec2 ball(vec3 d,float R){ float b=dot(gEye.xyz,d), q=b*b-dot(gEye.xyz,gEye.xyz)+R*R; if(q<0.) return vec2(-1.); q=sqrt(q); return vec2(-b-q,-b+q); }
float meet(vec3 d){ vec2 s=ball(d,gSize.w*(1.+gSize.y*1.2)); if(s.y<=0.) return -1.; float t=max(s.x,0.); for(int i=0;i<14;i++){ vec3 p=gEye.xyz+d*t; float l=length(p), h=l-outline(p/l); if(h<3e-4) return max(t,1e-5); t+=h*.8; if(t>s.y) return -1.; } vec3 p=gEye.xyz+d*t; return length(p)-outline(normalize(p))<.012?t:-1.; }
)";
    static constexpr const char* kSurface=R"(
void main(){
  vec3 d=lensRay(vUv); float t=meet(d); if(t<0.) discard; vec3 p=gEye.xyz+d*t, n=normalize(p); float px=t*uMore.x;
  vec3 east=normalize(vec3(n.z,0.,-n.x)+vec3(1e-5,0.,0.)), north=cross(n,east); float e=.03, h0=outline(n); vec3 N=normalize(n-(east*(outline(normalize(n+east*e))-h0)+north*(outline(normalize(n+north*e))-h0))/e);
  float mu=clamp(-dot(d,N),0.,1.);
  // Shares of the cells, borders torn by the motions within.
  vec3 w0=textureLod(uGas,n*.55+.1,1.).rga-.5, w1=textureLod(uGas,n.yzx*1.6+.3,0.).gab-.5, m=normalize(n+w0*.34+w1*.15);
  float sum=0., heat=0., best=-9., next=-9.; vec3 mid=vec3(0.); int count=int(gSize.x);
  for(int i=0;i<count;i++){ float s=dot(m,gCell[i].xyz)-1.+gCell[i].w; if(s>best){ next=best; best=s; } else next=max(next,s); float w=exp(s*26.); sum+=w; heat+=w*gLook[i>>2][i&3]; mid+=w*gCell[i].xyz; }
  heat/=sum; mid/=sum; float edge=sqrt(max(best-next,0.)), lane=1.-smoothstep(.0,.42,edge), core=1.-smoothstep(.06,.75,-best);
  // From the middle to the borders.
  vec3 out_=n-normalize(mid); out_-=n*dot(out_,n); vec3 flow=out_*.55;
  float grain=0., amp=1., f=1.35; vec3 bend=vec3(0.); float edges=0.;
  for(int i=0;i<FINE;i++){ float see=1.-smoothstep(.12,.5,px*f*8./max(mu,.12)); if(see<=0.) break; vec4 x=living(n*f+bend+float(i)*.21,flow*f*.5,fract(gTime[i&1]*float(1+(i>>1))+float(i)*.31)); grain+=amp*see*(x.r*.9+x.g*.55); edges+=amp*see*x.b; bend+=(x.gab)*.10; f*=2.35; amp*=.62; }
  // Heat of the gas against the star's: bright middles, dark lanes that break up into threads.
  float net=smoothstep(-.42,.05,grain);
  float s=.96+.24*(heat-.5)+.10*core-.30*lane*(1.-.45*net)-.12*(1.-net)+grain*(.13+.08*lane)+w0.y*.14;
  s=clamp(s,.58,1.30)*gHeat.w;
  // The edge is not an edge: one looks into higher, cooler gas.
  s*=mix(.80,1.,pow(mu,.5)); vec3 I=pow(vec3(s),gHeat.xyz*vec3(.95,1.25,1.55))*vec3(1.,.70,.42);
  I=mix(kRim,I,smoothstep(0.,.75,mu)*.6+.4*mu);
  gl_FragDepth=lensDepth(max(t*gEye.w,.01),lensAlong(d)); o=vec4(rtsEncodeScene(I*gTint.rgb*gTint.w),1.);
}
)";
    // The mist over the edge: gas lifted by the boiling in plumes, thinner and thinner, and far out a faint shell of dust in clumps.
    static constexpr const char* kMist=R"(
void main(){
  o=vec4(0.); gl_FragDepth=0.; vec3 d=lensRay(vUv); float top=gSize.w*2.6; vec2 s=ball(d,top); if(s.y<=0.) discard; s.x=max(s.x,0.);
  float hit=meet(d); if(hit>0.) s.y=min(s.y,hit); float along=-dot(gEye.xyz,d), low=sqrt(max(dot(gEye.xyz,gEye.xyz)-along*along,0.)), near=clamp(along,s.x,s.y);
  // Steps are close together where the ray passes lowest.
  float jit=fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715)))+uMore.y), H=gSize.z, T=1.; vec3 S=vec3(0.); float a=6.2831853*gTime.w; vec3 sway=vec3(cos(a),0.,sin(a))*.10;
  float x0=asinh((s.x-near)/(H*2.)), x1=asinh((s.y-near)/(H*2.)), dx=(x1-x0)/float(MARCH);
  for(int i=0;i<MARCH;i++){ float x=x0+dx*(float(i)+jit), t=near+sinh(x)*H*2., dt=cosh(x)*H*2.*dx; vec3 p=gEye.xyz+d*t; float l=length(p); vec3 n=p/l; float h=max(l-outline(n),0.);
    vec4 g=textureLod(uGas,n*.8+sway-n*h*.12,0.); float w=textureLod(uWide,n*.55-sway.zxy+.2,0.).g, f=textureLod(uGas,p*2.1-sway*1.5,0.).a;
    float plume=exp((g.a-.5)*3.4+(w-.5)*3.2+(f-.5)*2.6), den=exp(-h/(H*mix(.55,1.5,w)))*plume*.30/H, deep=1.1*exp(-h/(H*.22))/H, dust=.010*smoothstep(.25,.7,h)*exp((w-.55)*7.+(f-.5)*4.)/(l*l*l)*smoothstep(2.55,1.5,l);
    float k=1.-exp(-(den*.55+deep+dust)*dt); vec3 glow=mix(kRim,kRim*vec3(.36,.27,.22),smoothstep(0.,H*4.,h))/(1.+h*1.4); S+=T*k*glow; T*=1.-k; if(T<.02) break; }
  float t=hit>0.?hit:max(near,1e-4); gl_FragDepth=min(lensDepth(max(max(s.x,min(near,t))*gEye.w,.01),lensAlong(d)),.99999);
  o=vec4(rtsEncodeScene(S*gTint.rgb/max(gTint.r,.01)*gTint.w),1.-T);
}
)";
};

} // namespace genesis::world
