#pragma once
// Air of a planet from the ground to space for every shader of the viewer, block U2. Air.h binds it in scene axes.
//   vec3 airSun(float r, float mu)      light of the star at r metres from the centre, on a surface that faces it
//   vec3 airSky(float mu)               light of the sky on level ground, mu: height of the star
//   void airHaze(vec3 d, float t, out vec3 L, out vec3 T)   the air between the eye and t metres along d
//   vec2 cloudOpen(vec3 p)              p: metres from the eye. x: share of the star's rays that pass the clouds over p, y: share that comes scattered from all their underside
//   vec3 airRound(vec3 R, float rough, vec3 plain)   what a mirror sees along R, as light divided by pi: the land round the eye, the sky, its clouds; plain: where nobody has drawn them
//   float cloudLit(vec3 p, float lit)   the same for a surface at p of the scene, lit: what other shadows leave of the rays
// Rayleigh, haze and ozone; light scattered many times after Hillaire (2020).
#include "Around.h"
#include "Crystals.h"
#include "Suns.h"
#include "Volume.h"

namespace genesis::world {

/// The keys of `air` in globe.json (src/Sky.h).
struct AirModel {
    double rayleighPermille=1000, rayleighHeightM=8000, miePermille=1000, mieHeightM=1200, mieTint[3]={1000,1000,1000};
    bool ozone=false;
    double dust=0;                          // 1: the haze is the dust of Mars, see airPhD
    double groundPermille[3]={0,0,0};       // of the star's light on level ground, `air.ground` of globe.json; needed where the air is so thick that light scatters hundreds of times
    Crystals crystals;
    double hotC=0;                          // of the ground: under so thick an air a hot one glows, dull red, and lights its night
    /// Is there enough of it to lighten a shadow? How much of green light a way straight up scatters: the Earth 0.11, Mars 0.05 by its dust, the trace of haze over a bare rock 0.001.
    bool veils() const { return 13.5e-9*rayleighPermille*rayleighHeightM+4.4e-9*miePermille*mieHeightM>.005; }
};

class CloudAir {
public:
    static constexpr int kTextures=3;
    struct Block { float4 size, ray, haze, lost, ozone, sun, eye, to, torch[4], season, roofX, roofY, roof, roofMap, pixel[3], mist, fall, tint, hot, dust, whirl[9], cave{}, life, ground{.10f,.11f,.06f,0}, foot[2]; Suns suns; };      // ground: Under.h; foot: the craft that stands at hand, Craft::foot()
    /// What the clouds let through, drawn by Clouds::roof() into the sheet of the sky, so that no shader needs one more texture: squares across
    /// the rays, each `ratio` times wider than the last. A place on the ground, on a slope or in the air finds its own ray in them.
    struct Roof {
        Vec x, y;                               // across the rays, body axes
        double ox=0, oy=0;                      // the eye in the finest square, metres from its middle
        double half=1, ratio=8, base=0, thick=1, strength=0;
    };
    bool init(gfx::Device& dev) {
        trans_=target(dev,256,64,gfx::PixelFormat::RGBA16F,false,"air transmittance");
        multi_=target(dev,32,32,gfx::PixelFormat::RGBA16F,false,"air many times scattered");
        sky_=target(dev,128,kSkyRows,gfx::PixelFormat::RGBA16F,false,"air sky light"); next_=target(dev,128,kSkyRows,gfx::PixelFormat::RGBA16F,false,"air sky light, the other");
        // One star at a time: the light of another is the same sheets read at its own height.
        const int many=std::exchange(Suns::many,0); const std::string head=glsl(0)+"in vec2 vUv; layout(location=0) out vec4 o;\n"; Suns::many=many;
        return trans_.valid() && multi_.valid() && sky_.valid() && next_.valid() && draws(dev,head);
    }
    /// How much of the light of the air stays before what it covers, 0..1: from space a camera is exposed for the ground, not for the veil.
    void veil(float share) { at_.ozone.w=share; }
    /// Fog, dust and what falls round the eye: aMist, aFall and aTint of Layer.h. Every frame, for the body at hand; zeros: clear.
    void weather(float4 mist, float4 fall, float4 tint) { at_.mist=mist; at_.fall=fall; at_.tint=tint; }
    /// Diamond dust round an eye so many metres over the ground. Every frame, as the weather.
    void crystals(const Crystals& c, double over) { at_.dust=c.any() ? float4{float(c.depth/c.height),float(over),float(c.height),float(c.plates)} : float4{}; }
    /// The sea is knee-deep from pole to pole (planet/Shoals.h): no surf breaks over a bed that rises nowhere. aHot.w.
    void shallow(bool on) { knee_=on; marks(); }
    /// The light comes from the glowing disc round a black hole, so many radians from its middle to its end; 0: from the round face of a star. aHot.w holds it beside the above, a tenth of it.
    void disc(double half) { half_=float(std::clamp(half,0.,1.5)); marks(); }
    /// For the whirlpools of the sea (Whirl.h), which write their numbers themselves.
    Block& own() { return at_; }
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
        // At the 460 C of Venus rock glows just below what an eye used to the dark can see; drawn a little brighter than it is. A cold one
        // like that of Titan keeps only what comes round from the day and from the planet in its sky.
        const double glow=std::clamp((a.hotC-380)/80,0.0,2.0); at_.hot=closed() ? float4{float(.0022+.0078*glow),float(.0015+.0012*glow),.0007f,0} : float4{}; marks();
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
        f.torch.pack(at_.torch,[&](aiverse::render::float3 v) { return f.toBodyAxis(v); }); at_.suns.light(f,[&](aiverse::render::float3 v) { return f.toBodyAxis(v); });
        if (fresh_) return;
        fresh_=true;
        const auto run=[&](const Program& p, gfx::TextureHandle to) {
            if (!openTargets(dev,{to},false,true)) { fresh_=false; return; }
            if (to!=trans_ && to!=multi_) dev.setViewport({0,roofLine(dev,0,kLightRows),side_ ? side_*levels_ : 128,kLightRows});
            p.use(dev); dev.setTexture(0,to==trans_ ? gfx::TextureHandle{} : trans_); dev.setTexture(1,to==sky_ || to==next_ ? multi_ : gfx::TextureHandle{}); dev.setTexture(2,{});
            dev.setUniforms(2,&at_,sizeof(at_)); dev.draw(3); dev.endPass(); };
        run(drawTrans_,trans_); run(drawMulti_,multi_); run(drawSky_,sky_); if (next_.valid()) run(drawSky_,next_); round_=false;
    }
    /// What stands round the eye, for mirrors: 1536 texels of the sheet of the sky. Outside any pass, after the clouds have
    /// laid theirs. ground: under the eye. False: there is none, and whatever mirrors keeps its plain sky.
    bool around(gfx::Device& dev, const around::Ring& ring, const under::Tone& ground, bool changed) {
        if (!ring.full() || !next_.valid() || !sky_.valid() || !fresh_) return false;
        // As long as the eye and the star stand still, once is enough; the wind takes the clouds along within some seconds.
        const float far=std::fabs(at_.eye.x-seen_[0])+std::fabs(at_.eye.y-seen_[1])+std::fabs(at_.eye.z-seen_[2]), turned=std::fabs(at_.to.x-seen_[3])+std::fabs(at_.to.y-seen_[4])+std::fabs(at_.to.z-seen_[5]);
        if (round_ && !changed && far<4 && turned<.004f && ++age_<60) return true;
        float4 u[around::kWays*2+1]; for (int i=0;i<around::kWays;++i) { const auto& s=ring.side[std::size_t(i)]; u[i]={s.tone[0],s.tone[1],s.tone[2],s.rise}; u[around::kWays+i]={s.lit,s.far,0,0}; } u[around::kWays*2]={ground[0],ground[1],ground[2],0};
        // The clouds that count lie in the sheet that is read: the picture is made in the other one and copied over, so that both have it when they change places.
        for (const auto to:{next_,sky_}) {
            if (!openTargets(dev,{to},false,true)) return false;
            dev.setViewport({0,roofLine(dev,kLightRows,kRoundRows),kRoundWide,kRoundRows}); drawRound_.use(dev); dev.setTexture(0,trans_); dev.setTexture(1,multi_); dev.setTexture(2,to==sky_ ? next_ : sky_);
            u[around::kWays*2].w=to==sky_ ? 1.f : 0.f; dev.setUniforms(0,u,sizeof(u)); dev.setUniforms(2,&at_,sizeof(at_)); dev.draw(3); dev.endPass();
        }
        seen_={at_.eye.x,at_.eye.y,at_.eye.z,at_.to.x,at_.to.y,at_.to.z}; age_=0; return round_=true;
    }
    const Block& block() const { return at_; }
    /// Room for the squares of the clouds in the sheet of the sky, two of them: one is read while the other is drawn. 0: they go.
    /// Under them lie the light of the sky by the height of the star, and what stands round the eye (around()): kAir has these numbers too.
    static constexpr int kLightRows=4, kRoundRows=24, kRoundWide=64, kSkyRows=kLightRows+kRoundRows;
    bool roofed(gfx::Device& dev, int side, int levels) {
        if (side==side_ && levels==levels_) return true;
        drop(dev,sky_); drop(dev,next_); side_=side; levels_=levels; fresh_=round_=false; at_.roof=at_.roofMap={};
        const int w=side ? side*levels : 128, h=kSkyRows+side;
        sky_=target(dev,w,h,gfx::PixelFormat::RGBA16F,false,"air sky light"); next_=target(dev,w,h,gfx::PixelFormat::RGBA16F,false,"air sky light, the other");
        return sky_.valid() && next_.valid();
    }
    /// Rows of that sheet for setViewport() and setScissor(), which count from the top where a shader counts from below.
    int roofLine(const gfx::Device& dev, int row, int rows) const { return dev.info().renderTargetFlipY ? row : kSkyRows+side_-row-rows; }
    int roofSide() const { return side_; }
    bool roofed() const { return at_.roofMap.x>0; }
    void roof(const Roof& r, const Lens& lens, int width, int height) { roof(at_,r,1,lens,width,height,[](Vec v) { return v; }); }
    gfx::TextureHandle roofNext() const { return next_; }
    void roofSwap() { std::swap(sky_,next_); round_=false; }
    /// Where the squares lie for the eye of this frame; in the axes of the block that is written.
    template<class Axis> void roof(Block& b, const Roof& r, double unit, const Lens& lens, int width, int height, const Axis& axis) const {
        if (r.strength<=0 || !side_) { b.roof=b.roofMap={}; return; }
        b.roofX=pack4(axis(r.x),1/r.half,r.ox/r.half); b.roofY=pack4(axis(r.y),1/r.half,r.oy/r.half);
        b.roof={float(1/r.ratio),float(r.base),float(1/r.thick),float(unit)}; b.roofMap={float(r.strength),float(side_),float(levels_),0};
        const Vec o=(lens.x*(-(1+double(lens.wide[2]))*lens.wide[0]))+(lens.y*(-(1+double(lens.wide[3]))*lens.wide[1]))-lens.z;
        b.pixel[0]=pack4(axis(lens.x),2.*lens.wide[0]/width,0); b.pixel[1]=pack4(axis(lens.y),2.*lens.wide[1]/height,0); b.pixel[2]=pack4(axis(o),1,0);
    }
    gfx::TextureHandle sky() const { return sky_; }
    void bind(gfx::Device& dev, int first) const { bind(dev,first,at_); }
    void bind(gfx::Device& dev, int first, const Block& b) const {
        dev.setTexture(first,trans_); dev.setTexture(first+1,multi_); dev.setTexture(first+2,sky_); dev.setUniforms(2,&b,sizeof(b));
    }
    /// The land, the sky and the clouds round the eye (around()): turns from the star on, heights with more rows near the level. A dull thing blurs them: it keeps the
    /// plain light. For a shader with the air of its own it wants AIR_SKY, ROUND_UP, the upright of the eye, ROUND_ON, 1 where they are drawn, and aTo.
    static constexpr const char* kRoundGlsl=R"(
vec3 airRound(vec3 R,float rough,vec3 plain){ if(ROUND_ON<=0.||rough>=.8) return plain; vec3 up=ROUND_UP, x=aTo.xyz-up*dot(aTo.xyz,up); if(dot(x,x)<1e-6) return plain; x=normalize(x); vec3 y=cross(up,x); float s=clamp(dot(R,up),-1.,1.), a=fract(atan(dot(R,y),dot(R,x)+1e-7)*.15915494);
  vec2 q=vec2(1.+a*62.,4.+clamp((sign(s)*sqrt(abs(s))*.5+.5)*24.,.5,23.5))/vec2(textureSize(AIR_SKY,0)); return mix(plain,textureLod(AIR_SKY,q,0.).rgb,(1.-smoothstep(.3,.8,rough))*ROUND_ON); }
)";
    /// A phone takes fewer steps along a ray. Set before the first shader is made.
    static inline bool lean=false;
    /// The functions, with the sheets in three slots from `first`.
    static std::string glsl(int first) {
        const auto t=[&](int i) { return "tex"+std::to_string(first+i); };
        return "uniform sampler2D "+t(0)+","+t(1)+","+t(2)+";\n#define AIR_TRANS "+t(0)+"\n#define AIR_MULTI "+t(1)+"\n#define AIR_SKY "+t(2)+"\n#define AIR_FAR "+(lean ? "4" : "6")+"\n#define AIR_RIM "+(lean ? "8" : "20")+(lean ? "\n#define SHADE_TAPS 1\n#define SHADE_AT(j) vec2(0.)\n" : "\n#define SHADE_TAPS 4\n#define SHADE_AT(j) ((vec2(float(j&1),float(j>>1))-0.5)*1.5)\n")+(Suns::many ? sunsBlock()+kTorchGlsl+sunsAir(kAir) : std::string(kAirBlock)+kTorchGlsl+kAir)+std::string("#define ROUND_UP normalize(aEye.xyz)\n#define ROUND_ON aGround.w\n")+kRoundGlsl+crystalsGlsl();
    }
    std::string error() const { return drawTrans_.error()+drawMulti_.error()+drawSky_.error()+drawRound_.error(); }
    void shutdown(gfx::Device& dev) { drop(dev,trans_); drop(dev,multi_); drop(dev,sky_); drop(dev,next_); }
private:
    Block at_{};
    void marks() { at_.hot.w=(knee_ ? 1.f : 0.f)+half_*.1f; }
    bool fresh_=false, knee_=false; float half_=0;
    float drawn_=0;
    bool round_=false; int age_=0; std::array<float,6> seen_{};      // the picture of what stands round the eye: it is there, frames since, the eye and the star it was drawn for
    int side_=0, levels_=0;                     // of the squares of the clouds, 0: none
    gfx::TextureHandle trans_, multi_, sky_, next_;
    template<class V> static float4 pack4(const V& v, double k, double w) { return {float(double(v.x)*k),float(double(v.y)*k),float(double(v.z)*k),float(w)}; }
    /// The three shaders are the same for every body: built once, kept for all that come. Anew for each world they held the page for a fifth of a second.
    static bool draws(gfx::Device& dev, const std::string& head) {
        static gfx::Device* made=nullptr; if (made==&dev && drawSky_.valid()) return true;
        drawTrans_={}; drawMulti_={}; drawSky_={}; drawRound_={}; made=&dev;
        return drawTrans_.init(dev,"air transmittance",{head+kTrans,3,3}) && drawMulti_.init(dev,"air many times scattered",{head+kMulti,3,3}) && drawSky_.init(dev,"air sky light",{head+kSky,3,3}) && drawRound_.init(dev,"what stands round the eye",{head+kRound,3,3});
    }
    static inline Program drawTrans_, drawMulti_, drawSky_, drawRound_;

    static constexpr const char* kAir=R"(
// The disc round a black hole as a lamp (disc() above): how much of its light comes from a way `d`, a steradian; pole: of the disc; blur: radians. Seen almost from its edge: a bar before the
// shadow and the far side of it bent up round the shadow, with a dark gap between. All of it together is 1.
float starHalf(){ return fract(aHot.w)*10.; }
float starDisc(vec3 d,vec3 pole,float blur){ float h=starHalf(); vec3 S=aTo.xyz, side=normalize(cross(pole,S)+1e-5), n=cross(S,side); if(h<=0.||dot(d,S)<=0.) return 0.; float x=dot(d,side), y=dot(d,n), b=blur*blur, sb=sqrt(.0036*h*h+b), sr=sqrt(.012*h*h+b), sx=sqrt(.08*h*h+b), r0=.46*h, r=length(vec2(x,y))-r0;
  return .6*exp(-x*x/(2.*sx*sx))*exp(-y*y/(2.*sb*sb))/(sx*sb*6.2832)+.4*exp(-r*r/(2.*sr*sr))/(6.2832*(r0*r0+sr*sr)*.5+6.2832*r0*sr); }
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
vec3 airSky(float mu){ return textureLod(AIR_SKY,vec2(mu*.5+.5,0.),0.).rgb+aTint.w*vec3(.72,.82,1.); }      // its lowest rows; over them lie the squares of the clouds
vec2 cloudOpen(vec3 p){ if(aRoofMap.x<=0.) return vec2(1.,0.); vec2 g=vec2(dot(p,aRoofX.xyz)+aRoofX.w,dot(p,aRoofY.xyz)+aRoofY.w); float e=max(abs(g.x),abs(g.y)), k=0.; if(aRoofMap.z>1.5&&e>.96){ g*=aRoof.x; e*=aRoof.x; k=1.; } if(e>=.98) return vec2(1.,0.);
  vec4 m=textureLod(AIR_SKY,vec2((g.x*.5+.5+k)/aRoofMap.z,(28.+(g.y*.5+.5)*aRoofMap.y)/(28.+aRoofMap.y)),0.); float h=(length(p+aEye.xyz)-aSize.x-aRoof.y)*aRoof.z;      // over the cloud that shades this ray there is no shade
  return mix(vec2(1.,0.),m.rg,(1.-smoothstep(m.b-m.a,m.b+m.a,h))*aRoofMap.x*(1.-smoothstep(.80,.96,e*(k>0.||aRoofMap.z<1.5?1.:0.)))); }
// What comes scattered from the clouds has no direction: it reaches into the shadow of a tree too, half of it past what stands around.
float cloudLit(vec3 p,float lit){ if(aRoofMap.x<=0.) return lit; vec2 o=cloudOpen(p*aRoof.w); return lit*o.x+o.y*(.5+.5*lit); }
#define AIR_ROOF
void airWalk(vec3 p,vec3 d,vec3 s,float a,float b,int n,out vec3 L,out vec3 T){ float c=dot(d,s), e=b-a; L=vec3(0.); T=vec3(1.); if(e<=0.) return;
  vec3 pm=aSun.w>0.?airPhD(c):vec3(airPhM(c)); float pr=airPhR(c);
  // Short steps where the air is thick: at the far end of a way down, at the near end of a way up; evenly along the edge of a planet.
  float ra=length(p+d*a), rb=length(p+d*b), even=a>0.&&abs(ra-rb)<1e-4*ra?1.:0.; bool down=ra>rb;
  for(int i=0;i<n;i++){ float u0=float(i)/float(n), u1=float(i+1)/float(n); u0=mix(down?u0*(2.-u0):u0*u0,u0,even); u1=mix(down?u1*(2.-u1):u1*u1,u1,even); vec3 x=p+d*(a+e*(u0+u1)*.5); float dt=e*(u1-u0), r=length(x), mu=dot(x,s)/r; vec3 q=airDens(r-aSize.x), ex=aRay.rgb*q.x+aLost.rgb*q.y+aOzone.rgb*q.z, st=exp(-ex*dt);
    vec3 S=(aRay.rgb*q.x*pr+aHaze.rgb*q.y*pm)*airTrans(r,mu)+(aRay.rgb*q.x+aHaze.rgb*q.y)*airMulti(r,mu); L+=T*S*(1.-st)/max(ex,vec3(1e-12)); T*=st; }
  L*=aSun.rgb; }
void airCrystals(vec3 d,float t,inout vec3 L,inout vec3 T);      // of Crystals.h
// Fog or dust that thins out with the height, and the rain near the eye, over the haze behind them. Below the level of the ground there the fog is as thick as on it.
void airMist(vec3 d,float t,inout vec3 L,inout vec3 T){ if(aDust.x>0.) airCrystals(d,t,L,T); if(aMist.x+aFall.x<=0.) return; float r=length(aEye.xyz), up=dot(aEye.xyz,d)/r, mu=dot(aEye.xyz,aTo.xyz)/r, s=min(t,3e4), od=0.;
  if(aMist.x>0.){ float a=max(aMist.y,0.), b=max(aMist.y+up*s,0.), e=exp(-a/aMist.z), k=b-a; od=aMist.x*s*(abs(k)<.02*aMist.z?e:aMist.z*(e-exp(-b/aMist.z))/k); }
  if(aFall.x>0.) od+=aFall.x*min(up>1e-3?min(s,aFall.w/up):s,1200.);
  float k=exp(-od); vec3 sun=airSun(max(r,aSize.x),mu)*max(mu+.02,0.)*aMist.w; L=mix(aTint.rgb*((sun+airSky(mu)*(.45+.55*aMist.w))*.25+airSun(max(r,aSize.x),mu)*aMist.w*aMist.w*airPhM(dot(d,aTo.xyz))*.35*exp(-aFall.x*5e3)),L,k); T*=k; }
void airHaze(vec3 d,float t,out vec3 L,out vec3 T){ vec2 h=hit(aEye.xyz,d,aSize.y); if(h.y<=0.||h.x>=t){ L=vec3(0.); T=vec3(1.); return; } float a=max(h.x,0.), b=min(h.y,t); airWalk(aEye.xyz,d,aTo.xyz,a,b,aRay.w>0.?(b-a<500.?3:14):b-a<aSize.w?2:b-a<aSize.w*8.?3:AIR_FAR,L,T); L*=aOzone.w; airMist(d,t,L,T); }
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
  o=vec4(L/(1.-min(F,vec3(.97)))+mix(aHot.rgb,vec3(aRay.w,aHaze.w,aLost.w),smoothstep(-.12,.35,mu))*(1.-exp(-over)),1.); }
)";
    // One texel stands on either side for the way round. The edge of the land is as soft as a texel is high; what lies under it goes from the ground at the feet to what stands there.
    static constexpr const char* kRound=R"(
layout(std140) uniform U0 { vec4 rSide[16], rMore[16], rFeet; };
void main(){ if(rFeet.w>.5){ o=textureLod(AIR_SKY,vec2(vUv.x*64.,4.+vUv.y*24.)/vec2(textureSize(AIR_SKY,0)),0.); return; }
  float a=(floor(vUv.x*64.)+.5-1.)/62.*6.2831853, t=vUv.y*2.-1., s=sign(t)*t*t; vec3 up=normalize(aEye.xyz), x=aTo.xyz-up*dot(aTo.xyz,up); if(dot(x,x)<1e-6){ x=abs(up.x)<.9?vec3(1.,0.,0.):vec3(0.,1.,0.); x-=up*dot(x,up); } x=normalize(x); vec3 y=cross(up,x), d=normalize((x*cos(a)+y*sin(a))*sqrt(max(1.-s*s,0.))+up*s);
  float k=mod(a*2.5464791,16.), f=fract(k); int i=int(k)&15, j=(i+1)&15; vec4 side=mix(rSide[i],rSide[j],f), more=mix(rMore[i],rMore[j],f);
  float r=max(length(aEye.xyz),aSize.x), mu=dot(up,aTo.xyz), soft=max(fwidth(s),.01); vec3 sun=airSun(r,mu), sky=airSky(mu), L, T, c;
  // Above: the sky, and the clouds where their squares know of any, lit through and from below.
  airHaze(normalize(d+up*max(.01-s,0.)),1e30,L,T); c=L;
  if(aRoofMap.x>0.&&s>.03){ float h=length(aEye.xyz)-aSize.x, w=max(aRoof.y-h,0.)/s; vec2 g=cloudOpen(d*w); c=mix(c,(sun*max(mu,0.)*(g.y+.12)+sky*.8)*.31830989,(1.-g.x)*exp(-w/3e4)*step(1.,w)); }
  float near=smoothstep(side.w-.35,side.w,s); vec3 land=mix(rFeet.rgb*(sun*max(mu,0.)+sky),side.rgb*(sun*more.x+sky),near)*.31830989; airHaze(d,mix(5.,more.y,near*near),L,T); land=land*T+L;
  o=vec4(mix(land,c,smoothstep(side.w-soft,side.w+soft,s)),1.); }
)";
    static constexpr const char* kSky=R"(
void main(){ float mu=vUv.x*2.-1.; vec3 s=vec3(sqrt(max(0.,1.-mu*mu)),mu,0.), p=vec3(0.,aSize.x+2.,0.), E=vec3(0.);
  for(int i=0;i<64;i++){ float z=sqrt((float(i)+.5)/64.), a=float(i)*2.39996; vec3 d=vec3(sqrt(1.-z*z)*cos(a),z,sqrt(1.-z*z)*sin(a)), L, T; airWalk(p,d,s,0.,hit(p,d,aSize.y).y,20,L,T); E+=L; }
  o=vec4(E/64.*3.14159265*(aRay.w>0.?4.6:1.)+vec3(.0022,.0028,.004)*smoothstep(.02,-.14,mu),1.); }   // starlight, brighter than it is: an eye used to the dark; under the air of Venus the eye is set for the ground, not for the glow at the horizon
)";
};

} // namespace genesis::world
