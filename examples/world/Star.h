#pragma once
// The body of a star close up: boiling granules, spots with fibrous penumbrae, faculae, the darkened limb, spicules,
// prominences and the corona. One layer from the whole disc down to a few kilometres. docs/world-viewer.md, "Солнце".
//
// Sizes, times and heat are measured ones (docs/world-viewer.md lists the sources); the places of the Sun's spots come from
// the map of SDO/HMI, everything finer is drawn. Real granules change in minutes, so time runs `pace` times faster here and
// the page has to say so. The corona is a million times fainter than the disc: it is shown brightened, and the page says that.
//
// Granules.h computes the granulation on a small square that repeats. The star is laid out in patches, each with its own turn
// and shift of that square; where patches meet, the higher gas wins, so a join is one more dark lane between granules.
#include "Granules.h"
#include "Volume.h"
#include <cstring>
#include <map>
#include <memory>

namespace genesis::world {

/// What the layer has to know of one star.
struct StarSpec {
    double radius=695700e3, kelvin=5772;
    double gravity=274;                     // m/s2; granules grow with the scale height of the gas, T/g
    double pace=60;                         // how many times faster than in nature the gas moves
    bool spots=true;                        // the measured map of spots; it belongs to the Sun
    bool gilded=true;                       // golden as pictures of the Sun are; false: the star's own colour, for stars are told apart by it
    std::uint32_t seed=1;                   // of the prominences
    float tint[3]{1,1,1};                   // light beside the Sun's, linear: GenesisStar.linear() of star.js, luminance 1
    /// Distance between granules, m: 1300 km on the Sun.
    double granule() const { return 1300e3*(kelvin/5772)*(274/gravity); }
    /// 0: a star like the Sun, 1: a red giant. A few cells cover the whole of it, their borders are torn and pale (Paladini et al. 2018, pi1 Gruis).
    /// -1: a white dwarf, a still ball without prominences or a corona.
    double swollen() const { if (gravity>1e4) return -1; const double x=std::clamp(std::log10(30/gravity)/2,0.0,1.0); return x*x*(3-2*x); }
    /// Time in which the pattern of granules changes, s: six minutes on the Sun, longer the wider they are.
    double turnover() const { return 360*std::sqrt(274/gravity)*std::sqrt(kelvin/5772); }
};

struct StarQuality {
    int detail=3;               // octaves of the finest gas
    int fibre=8;                // samples along a filament to either side
    int march=28;               // steps through a prominence
    int stride=1;               // the granulation is computed every so many frames
    static StarQuality phone() { return {2,4,12,2}; }
};

class StarBody final : public Layer {
public:
    explicit StarBody(StarQuality q={}) : quality_(q) {}
    const char* name() const override { return "star"; }

    bool init(gfx::Device& dev) override {
        if (!dev.supports(gfx::PixelFormat::RGBA16F) || !dev.supportsRenderTargetPasses()) { error_="star: this backend cannot draw it yet"; return false; }
        const std::string head="#define DETAIL "+std::to_string(quality_.detail)+"\n#define FIBRE "+std::to_string(quality_.fibre)+"\n#define MARCH "+std::to_string(quality_.march)+"\n"+kPlaceGlsl+kView+kLensGlsl+kBlock+kShared;
        const std::string surface=head+kGas+kSurface;
        gfx::ShaderDesc s; s.glslVertex=kFullScreen; s.glslFragment=surface.c_str(); s.textureSlots=4; s.uniformSlots=4; s.label="star surface";
        surface_=dev.createShader(s);
        if (!surface_.valid()) { error_="star surface: "+dev.lastError(); return false; }
        gfx::PipelineDesc p; p.shader=surface_; p.indexType=gfx::IndexType::None; p.cull=gfx::CullMode::None; p.label="star surface";
        pipe_=dev.createPipeline(p);
        gfx::TextureDesc g; g.width=g.height=Granules::kSide; g.repeat=true; g.mipmaps=true; g.label="granules";
        pixels_.assign(std::size_t(Granules::kSide)*Granules::kSide*4,128); g.data=pixels_.data(); map_=dev.createTexture(g);
        const std::uint32_t none=0; gfx::TextureDesc n; n.width=n.height=1; n.data=&none; none_=dev.createTexture(n);
        ok_=pipe_.valid() && map_.valid() && none_.valid() && noise_.init(dev,64) &&
            around_.init(dev,"star surroundings",{head+kAround,2,4,{gfx::PixelFormat::RGBA16F},gfx::BlendMode::Premultiplied,true});
        if (!ok_) error_="star: "+dev.lastError()+noise_.error()+around_.error();
        return ok_;
    }
    void add(int body, const StarSpec& s) { Sun& q=suns_[body]; q=Sun{}; q.spec=s; plant(q); }
    /// Another size or heat of the same star; its gas goes on.
    void change(int body, const StarSpec& s) { const auto i=suns_.find(body); if (i==suns_.end()) { add(body,s); return; } i->second.spec=s; plant(i->second); }
    void remove(int body) { suns_.erase(body); }

    /// spots.bin (tools/solar/spots.py).
    bool file(gfx::Device& dev, const std::uint8_t* b, std::size_t size) override {
        std::uint32_t h[6]; if (size<28 || std::memcmp(b,"SPT1",4)) return false;
        std::memcpy(h,b+4,24); const std::size_t side=h[4], piece=4+side*side*3;
        if (!side || side>256 || h[0]>16384 || h[3]>8192 || (size-28)/piece<h[5]) return false;
        gfx::TextureDesc d; d.width=int(h[0]); d.height=int(h[3]); d.repeat=true; d.mipmaps=true; d.label="spots of the Sun";
        std::vector<std::uint8_t> all(std::size_t(h[0])*h[3]*4); const std::uint8_t* p=b+28;
        for (std::uint32_t i=0;i<h[5];++i,p+=piece) {
            const std::size_t x=(p[0]|p[1]<<8)*side, y=(p[2]|p[3]<<8)*side; if (x+side>h[0] || y+side>h[3]) return false;
            for (std::size_t j=0;j<side;++j) for (std::size_t k=0;k<side;++k) std::memcpy(&all[((y+j)*h[0]+x+k)*4],p+4+(j*side+k)*3,3);
        }
        d.data=all.data(); drop(dev,spots_); spots_=dev.createTexture(d);
        spotRow_[0]=float(h[2])/float(h[1]); spotRow_[1]=float(h[1])/float(h[3]); spotRow_[2]=float(h[0]);
        return spots_.valid();
    }

    /// The light of the star's disc in the picture, 1: white. The viewer lowers it as the disc grows, as a camera would.
    void exposure(float e) { exposure_=e; }
    /// How strongly the colours of hot and cold gas are drawn apart, 0: as the eye would see them, 1: as solar telescopes show them.
    void colour(float c) { colour_=c; }
    double pace(int body) const { const auto i=suns_.find(body); return i==suns_.end() ? 1 : i->second.spec.pace; }
    /// Lets the gas run for so many seconds of the star at once, for stills.
    void run(double seconds) { ahead_=seconds; }
    /// For stills: the whole warming up in one frame.
    void instant(bool on) { instant_=on; }

    void prepare(gfx::Device& dev, const Frame& f) override {
        Sun* s=find(f); if (!s) return;
        asked_=true;
        const bool ready=noise_.step(dev,instant_ ? 1<<30 : 6);
        const double dt=std::min(double(f.dt),.1)*s->spec.pace+std::exchange(ahead_,0); s->age+=dt;
        // Cells of a planet-sized disc are far below a pixel: they boil only where they are seen.
        const double foot=2*std::tan(f.camera.fovY*.5)/f.height*std::max(f.altitude,1.0); const bool seen=foot<s->spec.granule()*1.5;
        int steps=0;
        if (gas_.unripe()) steps=instant_ ? gas_.unripe() : std::min(gas_.unripe(),24);
        else if (seen) { owed_+=dt/s->spec.turnover()*Granules::kLife/Granules::kTime; if (++beat_%quality_.stride==0 || instant_) { steps=int(owed_); owed_-=steps; if (!instant_) steps=std::min(steps,8); } }
        if (steps>0) { gas_.step(steps); gas_.pack(pixels_.data()); fresh_=true; }
        if (fresh_ && (seen || !gas_.unripe())) {
            gfx::TextureUploadDesc u; u.width=u.height=Granules::kSide; u.rowPitchBytes=Granules::kSide*4; u.slicePitchBytes=int(pixels_.size()); u.data=pixels_.data(); dev.updateTextureRegion(map_,u); fresh_=false;
        }
        s->ready=ready;
        block(*s,f);
    }
    void opaque(gfx::Device& dev, const Frame& f) override {
        Sun* s=find(f); if (!s || !s->ready) return;
        dev.setPipeline(pipe_); bind(dev,*s,f); dev.draw(3);
    }
    void blend(gfx::Device& dev, const Frame& f) override {
        Sun* s=find(f); if (!s || !s->ready) return;
        around_.use(dev); bind(dev,*s,f); dev.draw(3);
    }
    double ready() const override { return std::exchange(asked_,false) ? .5*noise_.share()+.5*gas_.share() : 1; }
    const std::string& error() const { return error_; }
    void shutdown(gfx::Device& dev) override {
        drop(dev,map_); drop(dev,none_); drop(dev,spots_); noise_.shutdown(dev); around_.shutdown(dev);
        if (pipe_.valid()) dev.destroyPipeline(pipe_);
        if (surface_.valid()) dev.destroyShader(surface_);
        pipe_={}; surface_={}; suns_.clear(); ok_=false;
    }

private:
    static constexpr int kLoops=7;
    struct View { float lens[4]; float4 x, y, z; float clip[4]; float4 more; };
    struct Block { float4 eye, low, size, tint, heat, spot, time, at[5], loop[kLoops], arch[kLoops]; };     // as kBlock
    struct Loop { Vec up; double turn=0, half=0, high=0, thick=0, kind=0; };
    struct Sun { StarSpec spec; Block block{}; std::array<Loop,kLoops> loops; double age=0; bool ready=false; };

    Sun* find(const Frame& f) { const auto i=suns_.find(f.body); return !ok_ || i==suns_.end() || f.pixels<kLeast ? nullptr : &i->second; }

    // Prominences stand where fields of opposite sign meet: beside the belts of spots and as long hedges nearer the poles.
    static void plant(Sun& s) {
        std::uint32_t h=s.spec.seed*747796405u+2891336453u;
        const auto next=[&] { h=h*1664525u+1013904223u; return double(h>>8)/double(1<<24); };
        for (int i=0;i<kLoops;++i) {
            Loop& l=s.loops[std::size_t(i)]; const bool hedge=i%2; const double lat=(next()>.5 ? 1 : -1)*(hedge ? 32+next()*22 : 8+next()*20), lon=(i+next()*.7)*360/kLoops;
            l.up=planet::direction(lat,lon); l.turn=(next()-.5)*1.6; const double k=s.spec.radius/695700e3;
            l.half=(hedge ? 70e6+next()*60e6 : 32e6+next()*30e6)*k; l.high=(hedge ? 34e6+next()*22e6 : 38e6+next()*38e6)*k; l.thick=(hedge ? 5e6 : 7e6)*k; l.kind=hedge;
        }
    }
    void block(Sun& s, const Frame& f) {
        Block& b=s.block; const StarSpec& q=s.spec;
        b.eye=pack(f.eye); b.eye.w=float(f.altitude); b.low=pack(f.eye-Vec{double(b.eye.x),double(b.eye.y),double(b.eye.z)});
        const double t=s.age, cell=q.granule();
        b.low.w=float(cell); b.size={float(q.radius),float(cell*Granules::cells()),float(std::numbers::pi*q.radius/(24e6*cell/1300e3)),exposure_};
        b.size.z=std::max(6.f,std::round(b.size.z)); b.size.w=exposure_*kWhite;
        const double g=std::max({double(q.tint[0]),double(q.tint[1]),double(q.tint[2]),.01}); b.tint={float(q.tint[0]/g),float(q.tint[1]/g),float(q.tint[2]/g),colour_};
        // Planck's law near the star's own heat: light of a wavelength goes as T to the power of hc/(kT) / wavelength.
        for (int i=0;i<3;++i) { const double um[3]={.61,.55,.465}, x=14387.77/(um[i]*q.kelvin); (&b.heat.x)[i]=float(x/(1-std::exp(-x))); }
        b.heat.w=float(cell/1300e3);
        b.spot={spotRow_[0],spotRow_[1],spotRow_[2],q.spots && spots_.valid() ? 1.f : 0.f};
        const auto turn=[](double v) { return float(v-std::floor(v)); };
        b.time={turn(t/420),turn(t/150),turn(t/900),float(std::fmod(t,86400*64.))};
        const double box[5]={1250e3,137e3,15.1e3,120e6,9.7e6};
        for (int i=0;i<5;++i) { const double w=box[i]*double(b.heat.w); b.at[i]={turn(f.eye.x/w),turn(f.eye.y/w),turn(f.eye.z/w),float(1/w)}; }
        for (int i=0;i<kLoops;++i) { const Loop& l=s.loops[std::size_t(i)]; b.loop[i]=pack(l.up,l.turn); b.arch[i]={float(l.half),float(l.high),float(l.thick),float(l.kind)}; }
    }
    void bind(gfx::Device& dev, const Sun& s, const Frame& f) {
        const Lens l=Lens::of(f); View v{};
        std::copy(l.wide,l.wide+4,v.lens); std::copy(l.clip,l.clip+4,v.clip); v.x=pack(l.x); v.y=pack(l.y); v.z=pack(l.z); v.more={2*l.wide[1]/float(f.height),turnOf(++tick_),s.spec.gilded ? 0.f : 1.f,float(s.spec.swollen())};
        dev.setTexture(0,noise_.body()); dev.setTexture(1,noise_.soft()); dev.setTexture(2,map_); dev.setTexture(3,spots_.valid() ? spots_ : none_);
        dev.setUniforms(0,&v,sizeof v); dev.setUniforms(3,&s.block,sizeof s.block);
    }
    static float turnOf(std::uint32_t n) { return float(std::fmod(double(n)*.61803399,1.0)); }
    static constexpr float kWhite=.47f;      // light of the middle of the disc before the engine's tone curve, so that granules keep their shades
    static constexpr double kLeast=3;       // pixels of radius from which the layer draws the star instead of the sky

    StarQuality quality_;
    bool ok_=false, instant_=false, fresh_=false;
    mutable bool asked_=false;
    float exposure_=1, colour_=1, spotRow_[3]{0,1,1};
    double ahead_=0, owed_=0;
    std::uint32_t beat_=0, tick_=0;
    std::string error_;
    Granules gas_;
    std::vector<std::uint8_t> pixels_;
    Noise noise_;
    Program around_;
    gfx::ShaderHandle surface_;
    gfx::PipelineHandle pipe_;
    gfx::TextureHandle map_, spots_, none_;
    std::map<int,Sun> suns_;

    static constexpr const char* kView=R"(
layout(std140) uniform U0 { vec4 uLens,uX,uY,uZ,uClip,uMore; };
in vec2 vUv;
)";
    static constexpr const char* kBlock=R"(
layout(std140) uniform U3 {     // U1 is the engine's
  vec4 sEye;      // the eye from the centre, rounded to floats; altitude
  vec4 sLow;      // what the rounding took away; distance between granules
  vec4 sSize;     // radius, side of the square of granules, rows of patches from pole to pole, exposure
  vec4 sTint;     // colour of the star; how far colours are drawn apart
  vec4 sHeat;     // powers of the temperature in red, green, blue light; granules against the Sun's
  vec4 sSpot;     // map of spots: first row, height of the whole map against it, width in pixels, is there one
  vec4 sTime;     // three circling phases, seconds
  vec4 sAt[5];    // the eye in the boxes of noise, 1/box: fine gas, finer, finest, network, spicules
  vec4 sLoop[7];  // prominences: place, turn
  vec4 sArch[7];  // half length, height, thickness, is it a hedge
};
)";
    static constexpr const char* kShared=R"(
uniform highp sampler3D tex0,tex1; uniform sampler2D tex2,tex3;
#define uGas tex0
#define uWide tex1
#define uCells tex2
#define uSpots tex3
// Metres to a sphere of radius R+h around the star; below 0: missed.
float shell(vec3 d,float h){ float b=dot(sEye.xyz,d), a=sEye.w-h, q=b*b-a*(sEye.w+h+2.*sSize.x); if(q<0.||b>0.&&a>0.) return -1.; return a>0.?a*(sEye.w+h+2.*sSize.x)/(-b+sqrt(q)):-b+sqrt(q); }
float hash(vec2 p){ uvec2 q=uvec2(ivec2(p))*uvec2(1597334677u,3812015801u); uint n=(q.x^q.y)*1597334677u; n^=n>>15; n*=2246822519u; n^=n>>13; return float(n>>8)/16777216.; }
// Limb darkening measured at 0.6, 0.55 and 0.45 micrometres (Allen's Astrophysical Quantities, 4th edition).
vec3 limb(float m){ m=clamp(m,0.,1.); return 1.-vec3(.88,.93,.99)*(1.-m)+vec3(.23,.23,.17)*(1.-m*m); }
)";
    // The gas of the surface: q metres from the eye, n the direction of the place from the centre.
    static constexpr const char* kGas=R"(
vec4 bs(float t){ float s=1.-t; return vec4(s*s*s,3.*t*t*t-6.*t*t+4.,3.*s*s*s-6.*s*s+4.,t*t*t)/6.; }
vec4 smoothAt(sampler2D s,vec2 uv,float lod){ vec2 z=vec2(textureSize(s,int(lod))), u=uv*z-.5, b=floor(u), f=u-b; vec4 x=bs(f.x), y=bs(f.y); vec2 gx=vec2(x.x+x.y,x.z+x.w), gy=vec2(y.x+y.y,y.z+y.w); vec4 h=vec4(x.y/gx.x-.5,x.w/gx.y+1.5,y.y/gy.x-.5,y.w/gy.y+1.5), c=vec4(b+h.xz,b+h.yw); c/=z.xyxy; float l=floor(lod);
  return (textureLod(s,c.xy,l)*gx.x+textureLod(s,c.zy,l)*gx.y)*gy.x+(textureLod(s,c.xw,l)*gx.x+textureLod(s,c.zw,l)*gx.y)*gy.y; }
// Height 0..1, heat 0..1, and how clear the winner of the patches is.
vec3 cells(vec3 q,vec3 n,float lod,bool fine){
  float lat=asin(clamp(n.y,-1.,1.)), lon=atan(-n.z,n.x), row=(lat/3.14159265+.5)*sSize.z, r0=floor(row), best=-9., next=-9.; vec3 o=vec3(.5,.5,1.);
  for(int j=0;j<2;j++){ float r=min(r0+float(j),sSize.z), wr=j==0?1.-(row-r0):row-r0, a=(r/sSize.z-.5)*3.14159265, N=max(1.,floor(2.*sSize.z*cos(a)+.5)), col=N<1.5?0.:(lon/6.2831853+.5)*N, c0=floor(col);
    if(wr<.02) continue;
    for(int i=0;i<2;i++){ float w=wr*(i==0?1.-(col-c0):col-c0); if(w<.03) continue; float c=mod(c0+float(i),N), l=(c/N-.5)*6.2831853; vec2 id=vec2(r,c);
      vec3 up=vec3(cos(a)*cos(l),sin(a),-cos(a)*sin(l)), e=vec3(-sin(l),0.,-cos(l)), m=cross(up,e), p=(sEye.xyz-up*sSize.x)+(sLow.xyz+q);
      float t=hash(id)*6.2831853; vec2 v=vec2(dot(p,e),dot(p,m)); v=vec2(v.x*cos(t)-v.y*sin(t),v.x*sin(t)+v.y*cos(t))*(.88+.28*hash(id+71.))/sSize.y+vec2(hash(id+13.),hash(id+37.));
      vec4 g=fine?smoothAt(uCells,v,0.):textureLod(uCells,v,lod); float h=g.x+g.y/255., s=h+2.*log2(w);
      if(s>best){ next=best; best=s; o.xy=vec2(h,g.z); } else next=max(next,s); } }
  o.z=best-next; o.x=mix(min(o.x,.36),o.x,smoothstep(0.,.5,o.z)); return o; }
// Noise that lives: it is carried along `flow` and into the depth while a second copy, half a turn later, takes over.
vec4 living(int k,vec3 q,vec3 n,vec3 flow,float phase,float deep){ vec3 p=sAt[k].xyz+q*sAt[k].w; float a=phase, b=fract(phase+.5), w=abs(2.*a-1.);
  vec4 x=textureLod(uGas,p-flow*sAt[k].w*(a-.5)+n*a*deep,0.)-.5, y=textureLod(uGas,p.yzx+.37-flow.yzx*sAt[k].w*(b-.5)+n.yzx*b*deep,0.)-.5; return (x*(1.-w)+y*w)/sqrt((1.-w)*(1.-w)+w*w); }
// Between the points of a map met far above its own size filtering in eight bits shows as steps: there the sixteen are summed here.
vec4 exactAt(sampler2D s,vec2 uv){ ivec2 z=textureSize(s,0); vec2 u=uv*vec2(z)-.5, b=floor(u), f=u-b; vec4 x=bs(f.x), y=bs(f.y), o=vec4(0.); for(int j=0;j<4;j++) for(int i=0;i<4;i++){ ivec2 k=ivec2(b)+ivec2(i-1,j-1); k=ivec2((k.x+z.x)%z.x,clamp(k.y,0,z.y-1)); o+=texelFetch(s,k,0)*x[i]*y[j]; } return o; }
vec3 spotAt(vec2 uv,float lod){ if(sSpot.w<.5) return vec3(-16.,-16.,0.); float y=(uv.y-sSpot.x)*sSpot.y; if(y<.01||y>.99) return vec3(-16.,-16.,0.); vec4 s=lod<0.?exactAt(uSpots,vec2(uv.x,y)):smoothAt(uSpots,vec2(uv.x,y),lod); return vec3((s.rg*255.-128.)/8.,s.b); }
)";
    static constexpr const char* kSurface=R"(
layout(location=0) out vec4 o;
void main(){
  vec3 d=lensRay(vUv); float t=shell(d,0.); if(t<=0.) discard;
  float R=sSize.x, big=sHeat.w; vec3 q=d*t, n=normalize(sEye.xyz+sLow.xyz+q); float mu=clamp(-dot(d,n),0.,1.), across=t*uMore.x, foot=across/sqrt(max(mu,.02));
  vec3 east=normalize(vec3(n.z,0.,-n.x)+vec3(1e-6,0.,0.)), north=cross(n,east);
  vec2 uv=vec2(atan(-n.z,n.x)/6.2831853+.5,.5-asin(clamp(n.y,-1.,1.))/3.14159265);
  float px=6.2831853*R/max(sSpot.z,1.), lodS=clamp(log2(foot/px),0.,8.); vec3 spot=spotAt(uv,lodS); if(spot.x>-3.&&foot<px*.25) spot=spotAt(uv,-1.);
  float texel=sSize.y/256., lod=max(0.,log2(foot/texel)), see=1.-smoothstep(.45,1.3,foot/sLow.w);
  // The visible surface is not smooth: granules swell by tens of kilometres, a spot lies half a thousand deeper.
  vec3 g=vec3(.5,.54,1.); float deepS=clamp((spot.x+1.)*.12,0.,1.)*.4+clamp((spot.y+1.)*.25,0.,1.)*.6;
  if(see>0.){ float amp=520e3*big*min(1.,mu*2.5)*(1.-smoothstep(.1,.45,foot/sLow.w));
    if(amp>0.) for(int i=0;i<3;i++){ g=cells(q,n,lod,false); float u=shell(d,(g.x-.62)*amp*(1.-deepS)-deepS*550e3*min(1.,mu*2.5)); if(u<=0.) break; q=d*u; n=normalize(sEye.xyz+sLow.xyz+q); } }
  // Edges of cells are torn by the finer motions.
  float fine=1.-smoothstep(.02,.16,foot/sLow.w); vec4 w0=vec4(0.); if(fine>0.){ w0=living(0,q,n,vec3(0.),sTime.x,.5); }
  vec3 bent=q+(east*w0.a+north*(w0.g*.8))*150e3*big*fine;
  g=cells(bent,n,lod,fine>0.);
  float giant=max(uMore.w,0.); if(giant>0.){ vec3 w=n*.42+vec3(0.,sTime.w*2e-6,.31), k=(textureLod(uWide,w*1.7,0.).rgb-.5)*.22;     // on a giant the square of granules would show its edges: clouds of gas instead
    float a=(textureLod(uGas,w+k,0.).a-.5)+(textureLod(uGas,w*2.3+k*1.6+.4,0.).a-.5)*.55+(textureLod(uGas,w*5.9+k*3.+.7,0.).a-.5)*.3+(textureLod(uGas,w*14.+k*5.,0.).a-.5)*.14; g=mix(g,vec3(clamp(.55+a*1.5,0.,1.),clamp(.55+a*2.1,0.,1.),1.),giant); }
  float heat=g.y; heat=min(heat,mix(1.,.25+smoothstep(-.03,.24,g.z)*.9,1.-smoothstep(.08,.35,foot/sLow.w)));
  vec3 slope=vec3(0.);
  if(fine>0.){ float e=90e3*big, a=cells(bent+east*e,n,lod,false).x-g.x, b=cells(bent+north*e,n,lod,false).x-g.x; slope=clamp((east*a+north*b)*520e3*big/e,-.6,.6)*fine; }
  // Gas spreads from the middle of a granule to its edges and takes the fine pattern along.
  float calm=1.;
  float grain=0.;
  { vec3 flow=-slope*1500e3*big; float f0=1.-smoothstep(.03,.2,foot/sLow.w); if(f0>0.){ vec4 x=living(0,q,n,flow,sTime.y,.25); grain+=f0*(x.a*.55+x.g*.3); }
    f0=1.-smoothstep(3e3,16e3,foot/big); if(f0>0.){ vec4 x=living(1,q,n,flow*.35,fract(sTime.y*3.),.3); grain+=f0*(x.a*.34+x.g*.2); }
#if DETAIL > 2
    f0=1.-smoothstep(.3e3,1.8e3,foot/big); if(f0>0.){ vec4 x=living(2,q,n,flow*.05,fract(sTime.y*7.),.3); grain+=f0*(x.a*.22+x.g*.13); }
#endif
  }
  float cool=1.-heat, s=mix(.862,1.05,smoothstep(.0,.85,heat)*.72+heat*.28)+(g.x-.62)*.07*see+grain*mix(.10,.075,heat)+w0.a*fine*.05*heat;
  // Magnetic fields gather in the lanes, along the borders of supergranules and around spots: chains of small bright points.
  float net=textureLod(uWide,sAt[3].xyz+q*sAt[3].w,0.).r, act=clamp(smoothstep(.36,.12,net)*.55+spot.z*1.15,0.,1.);
  { float bead=fine>0.?smoothstep(-.06,.32,w0.a*.9+w0.b*.25+act*.12-.04):.18; float lane=smoothstep(.62,.12,heat);
    s+=act*lane*bead*mix(.02,.15,see*fine+(1.-fine)*.25); s+=act*pow(1.-mu,1.5)*.035*(1.+3.*see*(heat-.5)); }
  // Spots. The map gives the edges, fibres along the field give their look.
  if(spot.x>-2.2){ vec2 e=vec2(1.6)/vec2(sSpot.z,sSpot.z*.5); float l=max(lodS,2.); vec3 a=spotAt(uv+vec2(e.x,0.),l), b=spotAt(uv-vec2(e.x,0.),l), c=spotAt(uv+vec2(0.,e.y),l), f=spotAt(uv-vec2(0.,e.y),l);
    vec3 in_=east*(a.x+a.y-b.x-b.y)+north*(f.x+f.y-c.x-c.y); in_=normalize(in_+east*1e-5);
    float fib=0., fw=0., thin=1.-smoothstep(60e3,420e3,foot/big);
    if(thin>0.){ vec3 at=sAt[0].xyz+q*sAt[0].w; float jig=(fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715)))+uMore.y)-.5)/float(FIBRE); for(int i=-FIBRE;i<=FIBRE;i++){ float x=float(i)/float(FIBRE), k=1.-x*x*.8; vec3 v=at+in_*((x+jig)*1500e3*big*sAt[0].w); float ph=sTime.z, k2=abs(2.*ph-1.);
        fib+=k*mix(textureLod(uGas,v-in_*(ph-.5)*1.6,0.).a,textureLod(uGas,v.yzx+.3-in_.yzx*(fract(ph+.5)-.5)*1.6,0.).a,k2); fw+=k; }
      fib=clamp((fib/fw-.5)*4.2,-1.,1.)*thin; }
    float edge=foot/px, pen=smoothstep(-.35-edge*.5,.35+edge*.5,spot.x+fib*1.1+w0.a*thin*.9), umb=smoothstep(-.3-edge*.5,.3+edge*.5,spot.y+fib*.75);
    float sp=.925+.062*fib+grain*.03-.02*clamp(spot.y+3.,0.,1.);
    float dots=thin*smoothstep(.10,.42,w0.a*.9+w0.b*.45)*.085, su=mix(.77,.695,clamp(spot.y/3.5,0.,1.))+dots+grain*.03;
    s=mix(s,sp,pen); s=mix(s,su,umb); slope*=1.-pen; }
  slope*=1.-giant;
  s=mix(s,.945+(s-.945)*.55,giant);      // a giant: gas so thin that the cells hardly differ
  // A wall of hot gas that faces the eye is seen deeper into, so it is brighter.
  float m=clamp(mu+dot(slope,d)*.55*(1.-mu*.5),.0,1.);
  vec3 I=pow(vec3(max(s,.4)/.982),sHeat.xyz)*limb(mix(mu,m,.8));
  I=pow(I,1.+vec3(.12,.75,1.7)*sTint.w*(1.-.6*uMore.z))*sTint.rgb*mix(mix(vec3(1.),vec3(1.45,.80,.24),sTint.w),vec3(1.6-.85*giant),uMore.z);     // uMore.z: its own colour, not gold
  gl_FragDepth=lensDepth(t,lensAlong(d)); o=vec4(rtsEncodeScene(I*sSize.w),1.);
}
)";
    // Outside the disc: only rays that pass the star by.
    static constexpr const char* kAround=R"(
layout(location=0) out vec4 o;
void main(){
  o=vec4(0.); vec3 d=lensRay(vUv); float R=sSize.x, big=R/6.957e8;
  if(shell(d,0.)>0.) return;
  vec3 e=sEye.xyz+sLow.xyz; float len=length(e), b=-dot(e,d), over=sEye.w*(sEye.w+2.*R), r, high; vec3 q;
  if(b>0.){ high=(over-b*b)/(sqrt(max(R*R+over-b*b,1.))+R); r=R+high; q=d*b; } else { high=sEye.w; r=len; q=vec3(0.); }
  vec3 n=(e+q)/r, c=vec3(0.); float solid=0.; float x=r/R;
  // The corona: electrons scatter the light of the disc; its brightness falls as in an eclipse, compressed to fit a picture.
  float edge=sqrt(max(over,1.));
  if(x<9.){ n=normalize(e+d*edge); float a=textureLod(uWide,n*.62+.2,0.).g, f=textureLod(uGas,n*1.35+vec3(0.,sTime.w*2e-7,0.),0.).a, f2=textureLod(uGas,n*3.1+.4,0.).a;
    float belt=1.-.55*n.y*n.y, ray=exp((a-.5)*1.9+(f-.5)*2.2+(f2-.5)*1.3-.35)*belt, up=max(x,1.0);
    float k=.16*pow(up,-9.)+.07*pow(up,-3.6)*mix(1.,ray,smoothstep(1.,1.4,up))+.005*pow(up,-1.8)*ray; k*=smoothstep(9.,4.,x)*mix(.012,.45,smoothstep(.03,1.6,sEye.w/R))*mix(.35,1.,smoothstep(-.1,.2,b/len))*(1.-.6*abs(uMore.w)); c+=vec3(1.,.93,.84)*k; }
  // Spicules: jets of gas three hundred kilometres wide that rise to five or ten thousand and fall back within minutes.
  if(high<16e6*big&&abs(uMore.w)<.5){ float foot=edge*uMore.x/big, near=1.-smoothstep(250e3,1500e3,foot), sum=0.; float hs=high/big;
    // Upright curtains at set distances around the edge of the disc, so that a jet stays a jet when the eye turns or rises.
    float wide=min(.012*R,edge*.22), along=dot(e,d);
    for(int i=0;i<5;i++){ float at=edge+(float(i)-2.+uMore.y-.5)*wide, hh=over+2.*along*at+at*at; hh/=(sqrt(max(R*R+hh,1.))+R)*big; if(hh<0.) continue; vec3 v=d*at, m=normalize(e+v), ground=v-m*(hh*big);
      vec4 w=textureLod(uWide,sAt[4].xyz*.5+ground*sAt[4].w*.5,0.); vec3 lean=vec3(w.g-.5,w.r-.4,.5-w.g)*.5; vec3 p=sAt[4].xyz+(ground+lean*hh*big)*sAt[4].w;
      float ph=fract(sTime.x+w.g*3.+float(i)*.21), p2=fract(ph+.5), k=abs(2.*ph-1.); float s1=textureLod(uGas,p*3.1+ph*.05,0.).a, s2=textureLod(uGas,p.zxy*3.1+.5+p2*.05,0.).a;
      float top1=(3.0e6+9.0e6*w.r)*(4.*ph*(1.-ph))+1., top2=(3.0e6+9.0e6*w.g)*(4.*p2*(1.-p2))+1.;
      float j1=smoothstep(.52,.70,s1)*smoothstep(top1,top1*.35,hh), j2=smoothstep(.52,.70,s2)*smoothstep(top2,top2*.35,hh); sum+=mix(j1+j2,.55*smoothstep(8e6,0.,hh),1.-near)*exp(-hh/5.5e6); }
    c+=vec3(.85,.075,.03)*(sum*.24+.45*exp(-hs/1.1e6)*smoothstep(0.,.8,b/edge)); }
  // Prominences: cool dense gas held up by magnetic fields, threads along the field, seen in the red line of hydrogen.
  if(abs(uMore.w)<.5) for(int i=0;i<7;i++){ vec3 up=sLoop[i].xyz; vec4 A=sArch[i]; vec3 base=up*(R-A.y*.04)-e; float bound=max(A.x,A.y)*1.25, mid=dot(base,d); if(length(base-d*max(mid,0.))>bound*1.2) continue;
    vec3 E=normalize(vec3(up.z,0.,-up.x)), N=cross(up,E), X=E*cos(sLoop[i].w)+N*sin(sLoop[i].w), Z=cross(X,up);
    vec3 ro=-vec3(dot(base,X),dot(base,up),dot(base,Z)), rd=vec3(dot(d,X),dot(d,up),dot(d,Z)), box=vec3(A.x*1.1,A.y*1.1,A.z*3.);
    vec3 inv=1./(rd+vec3(1e-7)), lo=(vec3(-box.x,0.,-box.z)-ro)*inv, hi=(box-ro)*inv, mn=min(lo,hi), mx=max(lo,hi); float t0=max(max(max(mn.x,mn.y),mn.z),0.), t1=min(min(mx.x,mx.y),mx.z); if(t1<=t0) continue;
    float dt=(t1-t0)/float(MARCH), sum=0., seed=float(i)*.173, jit=fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715)))+uMore.y);
    for(int k=0;k<MARCH;k++){ vec3 p=ro+rd*(t0+dt*(float(k)+jit)); vec2 u=p.xy/A.xy; float drift=sTime.w*(A.w>.5?5e-5:1.1e-4); vec3 nz=p/(A.y*2.2)+seed; float wob=textureLod(uGas,nz*vec3(1.,1.,1.5)+vec3(0.,drift*.4,seed),0.).a-.5, zz=(p.z/A.z)+wob*2.6+sin(u.x*5.+seed*40.)*.8, den;
      if(A.w>.5){ float hill=(.45+.55*textureLod(uWide,vec3(u.x*.33+seed,seed,drift*.15),0.).g*1.5)*(1.-u.x*u.x), y=u.y/max(hill,.05); vec3 v=vec3(p.x/A.y*.95+wob*.16,p.y/A.y*.16+drift,p.z/A.y*.9)+seed; float th=textureLod(uGas,v,0.).a, tf=textureLod(uGas,v*vec3(2.7,2.2,2.7)+.4,0.).a; den=smoothstep(.40,.72,th*.62+tf*.38+.10*(1.-y))*smoothstep(1.05,.55,y+wob*.7); float foot=.5+.5*cos(u.x*11.+seed*50.+wob*3.); den*=mix(foot*foot,1.,smoothstep(.12,.5,y)); }
      else { vec2 w=vec2(p.x/A.x,p.y/A.y+.02)+wob*.10; float rho=length(w), th=atan(w.y,w.x)/3.14159265; vec3 v=vec3(rho*2.6,th*.42*(1.+.0*rho)+drift*(p.x>0.?1.:1.),p.z/A.y*1.3)+seed; float a=textureLod(uGas,v,0.).a, f=textureLod(uGas,v*vec3(2.6,1.7,2.6)+.3,0.).a; den=smoothstep(.42,.66,a*.42+f*.58)*smoothstep(1.02,.86,rho)*smoothstep(.42,.66,rho); }
      sum+=den*exp(-zz*zz*1.4); }
    sum=1.-exp(-sum*dt/(A.z*1.5)); c=mix(c,vec3(.72,.06,.025)*(.55+.7*sum),sum); solid=max(solid,sum); }
  c*=sTint.rgb*sSize.w;
  o=vec4(rtsEncodeScene(c),clamp(max(solid*.9,dot(c,vec3(.33))*.8),0.,.95));
}
)";
};

} // namespace genesis::world
