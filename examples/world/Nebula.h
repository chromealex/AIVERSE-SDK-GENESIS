#pragma once
// What a supernova left around a neutron star: threads of gas, the glow of the wind of the star, its rings and jets. Light years wide,
// so it is worked out twice: from afar as a body, in a small picture for every view; from its middle once, as a picture of the whole sky,
// which Neutrons.h bends around the star. Sizes and the lean of the rings are measured, every thread is drawn (docs/neutron-stars.md).
#include "Volume.h"

namespace genesis::world {

struct NebulaSpec {
    enum Kind { None, Threads, Rings, Shell };      // Threads: like the Crab; Rings: only the wind of the star; Shell: like Cassiopeia A
    Kind kind=None;
    double along=1, across=1;       // half sizes, parsecs, along the axis of the star and across it
    double ring=0, torus=0;         // radii of the rings of the wind, parsecs
};
struct NebulaQuality {
    int steps=96, sky=1024; double points=260e3;
    static NebulaQuality phone() { return {26,512,50e3}; }
};

class Nebula {
public:
    static constexpr double kPc=3.0857e16;
    bool init(gfx::Device& dev, const NebulaQuality& q) {
        quality_=q; const auto text=[&](int steps, const char* main) { return "#define STEPS "+std::to_string(steps)+"\n"+std::string(kPlaceGlsl)+kHead+kLensGlsl+kGas+main; };
        ok_=body_.init(dev,"nebula",{text(q.steps,kBody),2,3}) && sky_.init(dev,"nebula sky",{text(q.steps*2,kSky),2,3});
        return ok_;
    }
    /// Metres from the star from which it is drawn as a body; closer it is a sky.
    static bool outside(const NebulaSpec& s, double metres) { return metres>std::min(s.along,s.ring>0 ? s.ring : s.along)*.02*kPc; }
    /// No pass open. eye: metres from the star, its axes. Returns the picture to put on the screen, or that of the whole sky.
    gfx::TextureHandle draw(gfx::Device& dev, int body, const NebulaSpec& s, const Noise& noise, const Lens& lens, Vec eye, int width, int height) {
        if (!ok_ || s.kind==NebulaSpec::None || !noise.ready()) return {};
        const double big=std::max(s.along,s.across); struct { float4 size, wind, eye; } g{{float(s.along),float(s.across),float(big),float(s.kind)},{float(s.ring),float(s.torus),0,0},pack(eye*(1/kPc))};
        View v{}; if (!outside(s,length(eye))) {
            if (skyOf_==body) return whole_;
            if (!whole_.valid()) { gfx::TextureDesc d; d.width=quality_.sky; d.height=quality_.sky/2; d.format=gfx::PixelFormat::RGBA16F; d.renderTarget=true; d.repeat=false; d.label="nebula sky"; whole_=dev.createTexture(d); }
            g.eye={0,0,0,0}; if (!openTargets(dev,{whole_},true,true)) return {};
            sky_.use(dev); bind(dev,noise,v,&g,sizeof g); dev.endPass(); skyOf_=body; return whole_;
        }
        const double k=std::min(1.,std::sqrt(quality_.points/std::max(double(width)*height,1.))); const int w=std::max(int(width*k),16), h=std::max(int(height*k),16);
        if (w!=w_ || h!=h_) { drop(dev,sheet_); sheet_=target(dev,w_=w,h_=h,gfx::PixelFormat::RGBA16F,false,"nebula"); past_={}; }
        std::copy(lens.wide,lens.wide+4,v.lens); std::copy(lens.clip,lens.clip+4,v.clip); v.x=pack(lens.x); v.y=pack(lens.y); v.z=pack(lens.z); v.more={2*lens.wide[1]/float(h),0,0,0};
        // A picture that stands is drawn once.
        if (bodyOf_==body && !std::memcmp(&v,&past_,sizeof v) && !std::memcmp(&g.eye,&eye_,sizeof eye_)) return sheet_;
        if (!sheet_.valid() || !openTargets(dev,{sheet_},true,true)) return {};
        body_.use(dev); bind(dev,noise,v,&g,sizeof g); dev.endPass(); bodyOf_=body; past_=v; eye_=g.eye; return sheet_;
    }
    std::string error() const { return body_.error()+sky_.error(); }
    void shutdown(gfx::Device& dev) { drop(dev,whole_); drop(dev,sheet_); body_.shutdown(dev); sky_.shutdown(dev); ok_=false; skyOf_=bodyOf_=-1; w_=h_=0; }
private:
    struct View { float lens[4]; float4 x, y, z; float clip[4]; float4 more; };
    void bind(gfx::Device& dev, const Noise& n, const View& v, const void* g, std::size_t size) { dev.setTexture(0,n.body()); dev.setTexture(1,n.soft()); dev.setUniforms(0,&v,sizeof v); dev.setUniforms(2,g,size); dev.draw(3); }
    NebulaQuality quality_; bool ok_=false; Program body_, sky_; gfx::TextureHandle whole_, sheet_; int skyOf_=-1, bodyOf_=-1, w_=0, h_=0; View past_{}; float4 eye_{};

    static constexpr const char* kHead=R"(
layout(std140) uniform U0 { vec4 uLens,uX,uY,uZ,uClip,uMore; };
layout(std140) uniform U2 { vec4 gSize,gWind,gEye; };      // half sizes along and across, the larger, kind; radii of the rings; the eye, parsecs
uniform highp sampler3D tex0,tex1; in vec2 vUv; layout(location=0) out vec4 o;
)";
    static constexpr const char* kGas=R"(
float ridge(float a){ return 1.-min(abs(a-.5)*5.2,1.); }
// Light a parsec of the gas gives, and how much of what is behind it a parsec takes away. foot: size of a pixel there.
vec4 gas(vec3 p,vec3 d,float foot){
  vec3 q=vec3(p.x/gSize.y,p.y/gSize.x,p.z/gSize.y); float r=length(q), kind=gSize.w, lod=log2(max(foot/gSize.z*64.*.55,1.)); vec3 c=vec3(0.); float dark=0.;
  if(kind!=2.&&r<1.25){
    vec3 w=q*.23; float a=textureLod(tex1,w+.13,0.).g; vec3 s=q*.42+(vec3(a,textureLod(tex1,w.yzx+.57,0.).g,textureLod(tex1,w.zxy+.31,0.).g)-.5)*.22;
    float n1=textureLod(tex0,s,lod).a, n2=textureLod(tex0,s.zxy+.37,lod).a, n3=textureLod(tex0,s*2.3+.71,lod+1.2).a, n4=textureLod(tex0,s.yzx*2.3+.17,lod+1.2).a;
    float big=ridge(n1)*ridge(n2), fine=ridge(n3)*ridge(n4), lump=r+(a-.5)*.5;
    if(kind<1.5){      // threads: where two sheets of gas cross; they hang inwards from the outer shell, none in the middle
      float shell=smoothstep(.3,.72,lump)*smoothstep(1.12,.9,lump)*smoothstep(1.22,1.,r), th=pow(big,3.2)*(.45+1.5*fine)+.5*pow(fine,3.)*big; th*=shell;
      float hot=smoothstep(.35,.65,textureLod(tex1,q*.6+.4,0.).g+(r-.8)*.7);
      c+=th*mix(vec3(1.9,.40,.13),vec3(.34,1.25,.78),hot*.85)*2.6; dark+=th*.9;
      c+=vec3(.20,.36,.80)*exp(-r*r*2.6)*smoothstep(1.15,.7,lump)*(.55+.9*pow(ridge(n1),2.))*.62; }
    else {      // the shell of a young remnant: clumps thrown out, a thin rim of the shock outside
      float shell=smoothstep(.5,.62,lump)*smoothstep(.84,.7,lump), clump=pow(big,2.)*(.3+2.2*fine)*smoothstep(.35,.7,a+.15); float sort=textureLod(tex1,q*.35+.2,0.).g;
      c+=shell*clump*mix(vec3(2.1,.62,.22),vec3(1.1,1.15,1.0),smoothstep(.45,.62,sort))*3.; dark+=shell*clump;
      float rim=exp(-pow((r-.97-(a-.5)*.06)*26.,2.)); c+=vec3(.22,.42,1.)*rim*(.3+1.6*pow(ridge(n1),2.))*.8; c+=vec3(.5,.2,.14)*shell*.05; } }
  if(gWind.x>0.){      // the wind of the star: it rushes out at half the speed of light, so the side that comes at the eye is brighter
    float R=length(p.xz), h=p.y, near=pow(1.-.52*dot(vec3(p.x,0.,p.z)/max(R,1e-6),-d),-2.6), t=gWind.y, i=gWind.x;
    float wisp=.6+.8*textureLod(tex1,vec3(atan(p.z,p.x)*.159*2.,R/t*.7,.2),0.).g;
    float a1=(R-i)/(i*.13), b1=h/(i*.10), a2=(R-t)/(t*.23), b2=h/(t*.17), e1=exp(-a1*a1-b1*b1), e2=exp(-a2*a2-b2*b2);
    c+=vec3(.55,.70,1.)*near*wisp*(e1*.30/i+e2*.16/t); c+=vec3(.40,.5,1.)*exp(-pow(R/(t*.9),2.)-pow(h/(t*.2),2.))*.03/t*near;
    float up=abs(h)/t, bend=.16*up*up; vec2 g=p.xz/t-vec2(bend,bend*.4)*sign(h); float w=.05+.09*up; c+=vec3(.6,.72,1.)*exp(-dot(g,g)/(w*w))*smoothstep(0.,.12,up)*smoothstep(1.5,.5,up)*.22/t*(.5+wisp*.5)*(h*dot(vec3(0.,1.,0.),-d)>0.?1.4:.7); }
  return vec4(c,dark); }
vec4 walk(vec3 e,vec3 d,float px,float jit){
  float R=gSize.z*1.2; if(gSize.w==2.) R=gWind.y*2.; float b=dot(e,d), q=b*b-dot(e,e)+R*R; if(q<=0.) return vec4(0.); q=sqrt(q); float t0=max(-b-q,0.), t1=-b+q; if(t1<=t0) return vec4(0.);
  // Short steps in the middle, where the rings are, long ones outside.
  float mid=clamp(-b,t0,t1), core=max(gWind.x*.5,gSize.z*.12), a0=asinh((t0-mid)/core), a1=asinh((t1-mid)/core), h=(a1-a0)/float(STEPS); vec3 s=vec3(0.); float T=1.;
  for(int i=0;i<STEPS;i++){ float a=a0+h*(float(i)+jit), t=mid+core*sinh(a), dt=core*cosh(a)*h; vec4 g=gas(e+d*t,d,max(px*t,dt*.35)); float k=exp(-g.a*dt); s+=T*g.rgb*dt; T*=k; }
  return vec4(s*s/(s+.55)*.30,1.-T); }      // the thin haze is held back so that the threads stand out
float grain(){ return fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715)))); }
)";
    static constexpr const char* kBody="void main(){ o=walk(gEye.xyz,lensRay(vUv),uMore.x,grain()); }\n";
    static constexpr const char* kSky="void main(){ float l=(vUv.x-.5)*6.2831853, a=(vUv.y-.5)*3.14159265; o=walk(vec3(0.),vec3(cos(a)*cos(l),sin(a),cos(a)*sin(l)),.004,.5); }\n";
};
} // namespace genesis::world
