#pragma once
// The lens of the camera at arm's length and nearer: a macro lens with its plane of focus tilted (tilt-shift). What lies in the middle
// of the picture is sharp, a band across it with it, and what is nearer or farther melts away. From a metre and a half down it comes in
// with the distance to what is looked at, so it neither starts nor ends at once. The grain under the eye is never touched: where the
// lens is in focus the pixels of the picture pass through as they are.
// Along a flat look the ground at the foot of the picture is a third or a tenth as far as its middle: with one plane of focus half the
// picture was melted. There all is in focus that lies between an upright plane through the middle and the level ground the eye is over,
// so the band is as wide as from above or wider, and its edges are melted less. From above nothing changes.
//
// The engine has lenses too: its depthOfField has no tilt and reads fifty texels for every pixel, its macro lens (MacroFocus.h) opens
// only over the engine's own macro materials. This one gathers in a picture of half the sides, a tenth of that work, and none at all
// while nothing is near.
//
//   step(metres to the nearest thing)  ->  on(): the picture goes to target(), then gather(), then lay() in an open pass
#include "Volume.h"
#include <algorithm>
#include <cmath>
#include <string>

namespace genesis::world {

class MacroLens {
public:
    static constexpr double kFrom=1.5, kFull=.25;       // m to what is looked at: from here on some of it, down there all
    static constexpr double kReady=6;                   // m: the programs are built from here on
    static constexpr double kTilt=.45;                  // the plane of focus: nearer by this share at the top of the picture, farther at the foot
    static constexpr double kSharp=.10, kSoft=.50;      // how far out of focus is still sharp, and how much more until all is melted
    static constexpr double kFlat=.28;                  // the tilt along a flat look
    static constexpr double kBeyond=.35;                // how much of the way of the ground is followed beyond the middle: the far end still melts
    static constexpr double kRadius=.013;               // of the largest circle, share of the height of the picture

    /// How much of the lens there is over something so far away, 0..1.
    static double share(double metres) { const double t=std::clamp(std::log(kFrom/std::max(metres,1e-6))/std::log(kFrom/kFull),0.,1.); return t*t*(3-2*t); }
    /// How level ground runs away from the middle of the picture to its top: 0 from above, 1 where its foot is half as far as the middle.
    /// down: cosine between the look and straight down; half: tangent of half the height of the picture.
    static double slant(double down, double half) { down=std::clamp(down,0.,1.); return std::min(half*std::sqrt(1-down*down)/std::max(down,.01),16.); }
    /// Out of focus: -1 near .. 0 sharp .. 1 far. `y`: height in the picture, -1 at the foot, 1 at the top. The shader does the same.
    /// eye: metres over the ground, 0: not known, or it is no ground that is looked at.
    static double blur(double metres, double focus, double y, double slant=0, double half=1, double eye=0) {
        const double k=std::clamp((slant-.1)/.4,0.,1.), deep=eye>0 ? std::max(focus*sight(slant,half)/eye,1.) : 1, ground=std::max(1-slant*y,1.)*(1+(deep-1)*k*k*(3-2*k));
        const double q=focus/std::max(metres,1e-6), way=q/std::clamp(q,std::clamp(1-slant*y*kBeyond,.2,1.),ground);
        const double f=std::clamp((slant-.25)/.75,0.,1.), tilt=kTilt+(kFlat-kTilt)*f*f*(3-2*f), c=1-way*(1-tilt*y);
        const double t=std::clamp((std::fabs(c)-kSharp)/kSoft,0.,1.); return std::copysign(t*t*(3-2*t),c);
    }
    /// How fast the look goes down to the ground in the middle of the picture: metres of height for a metre along the view.
    static double sight(double slant, double half) { return half/std::sqrt(half*half+slant*slant); }

    /// Once a frame. nearest: metres to the nearest thing, anything large while nobody looks at the ground. True: draw on, it is coming or going.
    bool step(gfx::Device& dev, double nearest, double dt, bool lean) {
        if (nearest<kReady && !built_ && !broken_) build(dev,lean);
        if (!built_ || broken_) return false;
        if (nearest<kReady && !ready_) { const bool a=meter_.ready(dev), b=half_.ready(dev), c=disk_.ready(dev), d=lay_.ready(dev); ready_=a && b && c && d; if (meter_.broken() || half_.broken() || disk_.broken() || lay_.broken()) { broken_=true; return false; } if (!ready_) return nearest<kFrom; }
        const double to=ready_ && nearest<kFrom ? asked_ : 0, was=have_; have_=std::fabs(to-have_)<.01 ? to : have_+(to-have_)*(1-std::exp(-dt/.25)); dt_=dt;
        if (have_>0) idle_=0; else if (held_ && (idle_+=dt)>3) forget(dev);
        return have_!=was;
    }
    /// For comparisons and measurements: 0 takes the lens off, 1 puts it back.
    void ask(double share) { asked_=std::clamp(share,0.,1.); }
    bool on() const { return have_>0; }
    double amount() const { return have_; }
    /// The depth of the scene, as the engine hands it over within the frame.
    void depth(gfx::TextureHandle d) { depth_=d; }

    /// Where the finished picture goes while the lens is on. An invalid one: no memory, the picture goes its usual way.
    gfx::TextureHandle target(gfx::Device& dev, int w, int h) {
        if (w!=w_ || h!=h_ || !picture_.valid()) {
            forget(dev); w_=w; h_=h; const int less=lean_ ? 3 : 2; sw_=std::max(2,(w+less-1)/less); sh_=std::max(2,(h+less-1)/less); held_=true;
            picture_=world::target(dev,w,h,gfx::PixelFormat::RGBA8,false,"picture before the macro lens");
            small_=world::target(dev,sw_,sh_,gfx::PixelFormat::RGBA8,false,"macro lens: how far out of focus"); soft_=world::target(dev,sw_,sh_,gfx::PixelFormat::RGBA8,false,"macro lens: melted");
            for (auto& f:focus_) f=world::target(dev,1,1,gfx::PixelFormat::RGBA16F,false,"macro lens: distance in focus");
            if (!small_.valid() || !soft_.valid() || !focus_[0].valid() || !focus_[1].valid()) forget(dev);
        }
        return picture_;
    }
    /// After the picture is finished, between passes.
    /// down: cosine between the look and straight down; eye: metres over the ground.
    void gather(gfx::Device& dev, const Lens& lens, double down, double eye) {
        good_=false; gfx::TextureInfo t{}; if (!picture_.valid() || !depth_.valid() || !dev.textureInfo(depth_,t) || t.width<2) { depth_={}; return; }
        struct { float lens[4], clip[4], how[4], size[4]; } u{};
        std::copy(lens.wide,lens.wide+4,u.lens); std::copy(lens.clip,lens.clip+4,u.clip);
        u.how[0]=float(have_); u.how[1]=met_ ? float(1-std::exp(-dt_/.16)) : 1.f; u.how[2]=float(kRadius*h_); u.how[3]=float(sw_)/float(w_);
        u.size[0]=float(sw_); u.size[1]=float(sh_); const double lean=slant(down,lens.wide[1]); u.size[2]=float(lean); u.size[3]=eye>0 ? float(sight(lean,lens.wide[1])/eye) : 0.f;
        const auto pass=[&](const Program& p, gfx::TextureHandle to, gfx::TextureHandle a, gfx::TextureHandle b, gfx::TextureHandle c) {
            if (!openTargets(dev,{to},false,false)) return false;
            p.use(dev); dev.setTexture(0,a); if (b.valid()) dev.setTexture(1,b); if (c.valid()) dev.setTexture(2,c); dev.setUniforms(0,&u,sizeof(u)); dev.draw(3); dev.endPass(); return true;
        };
        const int next=1-at_; if (!pass(meter_,focus_[next],depth_,focus_[at_],{})) return; at_=next; met_=true;
        good_=pass(half_,small_,picture_,depth_,focus_[at_]) && pass(disk_,soft_,small_,{},{}); depth_={};
    }
    /// In an open pass over the whole picture. crisp: the picture is stretched over more pixels, its edges want a little sharpening (Blow).
    void lay(gfx::Device& dev, bool crisp) {
        const float u[4]={good_ ? 1.f : 0.f,crisp ? .8f : 0.f,0,0};
        lay_.use(dev); dev.setTexture(0,picture_); dev.setTexture(1,soft_); dev.setUniforms(0,u,sizeof(u)); dev.draw(3);
    }
    void forget(gfx::Device& dev) { for (auto* t:{&picture_,&small_,&soft_,&focus_[0],&focus_[1]}) drop(dev,*t); held_=met_=good_=false; w_=h_=0; idle_=0; }
    void shutdown(gfx::Device& dev) { forget(dev); for (auto* p:{&meter_,&half_,&disk_,&lay_}) p->shutdown(dev); built_=ready_=false; }
    std::string error() const { return meter_.error()+half_.error()+disk_.error()+lay_.error(); }

private:
    void build(gfx::Device& dev, bool lean) {
        built_=true; lean_=lean; const auto number=[](double v) { return std::to_string(v); };
        const std::string head=std::string(kPlaceGlsl)+kBlock+"const float kTilt="+number(kTilt)+",kSharp="+number(kSharp)+",kSoft="+number(kSoft)+",kFlat="+number(kFlat)+",kBeyond="+number(kBeyond)+",kFrom="+number(kFrom)+",kFull="+number(kFull)+";\n#define TAPS "+(lean ? "12" : "22")+"\n";
        const auto make=[&](Program& p, const char* name, std::string text, int textures, gfx::PixelFormat to) { Program::Desc d{std::move(text),textures,1,{to}}; d.behind=true; return p.init(dev,name,d); };
        if (!make(meter_,"macro lens: focus",head+kMeter,2,gfx::PixelFormat::RGBA16F) || !make(half_,"macro lens: half",head+kHalf,3,gfx::PixelFormat::RGBA8) || !make(disk_,"macro lens: disk",head+kDisk,1,gfx::PixelFormat::RGBA8) || !make(lay_,"macro lens",kLay,2,gfx::PixelFormat::RGBA8)) broken_=true;
        if (broken_) std::fprintf(stderr,"macro lens: %s\n",error().c_str());
    }
    Program meter_, half_, disk_, lay_; gfx::TextureHandle picture_, small_, soft_, focus_[2], depth_;
    int w_=0, h_=0, sw_=0, sh_=0, at_=0; bool built_=false, ready_=false, broken_=false, lean_=false, held_=false, met_=false, good_=false; double have_=0, asked_=1, idle_=0, dt_=0;

    // uHow: how much of the lens, how fast the focus follows, largest circle in pixels of the picture, pixels of the small picture in one of those. uSize: sides of the small picture, slant(), sight() in the middle over the height of the eye.
    static constexpr const char* kBlock=R"(
layout(std140) uniform U0 { vec4 uLens,uClip,uHow,uSize; }; in vec2 vUv;
// Metres along the view to what the depth shows.
float along(float depth,vec2 uv){ float back=1.-depth; if(back<=0.) return 1e9; vec2 s=(uv*2.-1.-uLens.zw)*uLens.xy; float ray=sqrt(1.+dot(s,s)); return unplace(uClip.x/(back+uClip.y)*ray)*uClip.w/ray; }
)";
    // What the middle of the picture shows: the median of nine places, so that one grain or a gap between two leaves does not pull the focus away.
    static constexpr const char* kMeter=R"(
uniform highp sampler2D tex0; uniform highp sampler2D tex1; layout(location=0) out vec4 o;
void main(){ float d[9]; vec2 mid=.5+.5*uLens.zw, a=vec2(uLens.y/uLens.x,1.)*.022; for(int i=0;i<9;++i){ vec2 uv=mid+a*vec2(float(i%3)-1.,float(i/3)-1.); d[i]=log2(clamp(along(textureLod(tex0,uv,0.).r,uv),1e-4,1e4)); }
  float m=d[4]; for(int i=0;i<9;++i){ int below=0, same=0; for(int k=0;k<9;++k){ if(d[k]<d[i]) ++below; else if(d[k]==d[i]) ++same; } if(below<=4&&below+same>4) m=d[i]; }
  o=vec4(uHow.y>=1.?m:mix(texelFetch(tex1,ivec2(0),0).r,m,uHow.y),0.,0.,1.); }
)";
    // Half the sides: light, squared and back so that bright grains stay bright, and in the last number how far out of focus.
    static constexpr const char* kHalf=R"(
uniform sampler2D tex0; uniform highp sampler2D tex1; uniform highp sampler2D tex2; layout(location=0) out vec4 o;
void main(){ float focus=exp2(texelFetch(tex2,ivec2(0),0).r), k=clamp(log(kFrom/focus)/log(kFrom/kFull),0.,1.); k*=k*(3.-2.*k)*uHow.x; float y=vUv.y*2.-1.-uLens.w, low=clamp(1.-uSize.z*y*kBeyond,.2,1.), high=max(1.-uSize.z*y,1.)*mix(1.,max(focus*uSize.w,1.),smoothstep(.1,.5,uSize.z)), tilt=mix(kTilt,kFlat,smoothstep(.25,1.,uSize.z)); vec2 e=.25/uSize.xy; vec3 c=vec3(0.); float s=0.;
  for(int i=0;i<4;++i){ vec2 uv=vUv+e*vec2((i&1)==0?-1.:1.,i<2?-1.:1.); vec3 q=textureLod(tex0,uv,0.).rgb; c+=q*q; float q0=focus/along(textureLod(tex1,uv,0.).r,uv), f=1.-q0/clamp(q0,low,high)*(1.-tilt*y); s+=sign(f)*smoothstep(kSharp,kSharp+kSoft,abs(f)); }
  o=vec4(sqrt(c*.25),.5+.5*k*s*.25); }
)";
    // The finest grain is gone in a circle of a pixel already, so the picture passes over into the melted one slowly: no line where the band ends.
    // A disk of places. Each brings its light as far as its own circle reaches; what lies behind the pixel no farther than the circle of the pixel,
    // or a melted background would creep over a sharp stone. What is near and melted spreads over all.
    static constexpr const char* kDisk=R"(
uniform sampler2D tex0; layout(location=0) out vec4 o;
void main(){ vec4 a=textureLod(tex0,vUv,0.); float s=a.a*2.-1., own=abs(s); if(own<.006) own=0.; vec3 sum=a.rgb*a.rgb; float n=1., over=0., R=uHow.z*uHow.w; vec2 dir=vec2(1.,0.); const mat2 turn=mat2(-.737369,.675490,-.675490,-.737369);
  for(int i=0;i<TAPS;++i){ dir=turn*dir; float r=sqrt((float(i)+.5)/float(TAPS)); vec4 t=textureLod(tex0,vUv+dir*r*R/uSize.xy,0.); float q=t.a*2.-1., w=abs(q); if(q>s) w=min(w,own);
    float m=smoothstep(r-.14,r+.14,w); sum+=mix(sum/n,t.rgb*t.rgb,m); n+=1.; if(q<0.) over+=m; }
  o=vec4(sqrt(sum/n),max(smoothstep(.1,3.2,own*uHow.z),clamp(over/float(TAPS)*2.,0.,1.))); }
)";
    static constexpr const char* kLay=R"(
layout(std140) uniform U0 { vec4 uLay; }; uniform sampler2D tex0; uniform sampler2D tex1; in vec2 vUv; layout(location=0) out vec4 o;
void main(){ vec3 c=textureLod(tex0,vUv,0.).rgb; if(uLay.y>0.){ vec2 s=.75/vec2(textureSize(tex0,0)); vec3 r=(textureLod(tex0,vUv+s,0.).rgb+textureLod(tex0,vUv-s,0.).rgb+textureLod(tex0,vUv+vec2(s.x,-s.y),0.).rgb+textureLod(tex0,vUv+vec2(-s.x,s.y),0.).rgb)*.25; c=clamp(c+clamp((c-r)*uLay.y,-.08,.08),0.,1.); }
  if(uLay.x>0.){ vec2 e=.5/vec2(textureSize(tex1,0)); vec4 b=(textureLod(tex1,vUv+e,0.)+textureLod(tex1,vUv-e,0.)+textureLod(tex1,vUv+vec2(e.x,-e.y),0.)+textureLod(tex1,vUv+vec2(-e.x,e.y),0.))*.25; c=mix(c,b.rgb,b.a); }
  o=vec4(c,1.); }
)";
};

} // namespace genesis::world
