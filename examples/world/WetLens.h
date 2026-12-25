#pragma once
// Sea water on the glass of the camera after it comes up: a film that tears and runs down, drops that slide in fits and starts and
// leave a wet track of beads, still drops between them, dry in under three seconds. The water is a height over the glass and the
// picture bends by its slope, so nothing is painted: every drop shows the scene upside down. A pass of its own over the finished
// picture, only while the glass is wet.
#include "Volume.h"
#include <algorithm>
#include <string>

namespace genesis::world {
/// A picture of fewer pixels over the whole screen, its edges a little sharpened: where a phone can not draw them all in time.
class Blow {
public:
    bool init(gfx::Device& dev) { return draw_.init(dev,"smaller picture",{R"(
uniform sampler2D tex0; in vec2 vUv; layout(location=0) out vec4 o;
void main(){ vec2 s=.75/vec2(textureSize(tex0,0)); vec3 c=texture(tex0,vUv).rgb, r=(texture(tex0,vUv+s).rgb+texture(tex0,vUv-s).rgb+texture(tex0,vUv+vec2(s.x,-s.y)).rgb+texture(tex0,vUv+vec2(-s.x,s.y)).rgb)*.25; o=vec4(clamp(c+clamp((c-r)*.8,-.08,.08),0.,1.),1.); }
)",1,0,{gfx::PixelFormat::RGBA8}}); }
    gfx::TextureHandle target(gfx::Device& dev, int w, int h) {
        if (w!=w_ || h!=h_ || !small_.valid()) { drop(dev,small_); small_=world::target(dev,w,h,gfx::PixelFormat::RGBA8,false,"smaller picture"); w_=w; h_=h; }
        return small_;
    }
    void draw(gfx::Device& dev) { draw_.use(dev); dev.setTexture(0,small_); dev.draw(3); }
private:
    Program draw_; gfx::TextureHandle small_; int w_=0, h_=0;
};

class WetLens {
public:
    static constexpr double kDry=2.9;                   // seconds until the last drop is gone
    bool init(gfx::Device& dev) { return draw_.init(dev,"wet lens",{kShader,1,1,{gfx::PixelFormat::RGBA8}}); }
    /// Every frame, dry ones too.
    void step(bool submerged, double dt) {
        if (submerged) { if (age_!=0) seed_+=1; age_=0; return; }
        if (age_>=0) { age_+=dt; if (age_>=kDry) age_=-1; }
    }
    /// Where the glass itself is in the water there are no drops: height over it, m, x+y*u+z*v across the picture (Waterline.h).
    void over(const float4& plane) { plane_=plane; }
    bool wet() const { return age_>0 && draw_.valid(); }
    void age(double seconds) { age_=seconds; }           // for checks
    /// The texture the finished picture goes to while the glass is wet.
    gfx::TextureHandle target(gfx::Device& dev, int w, int h) {
        if (w!=w_ || h!=h_ || !scene_.valid()) { drop(dev,scene_); scene_=world::target(dev,w,h,gfx::PixelFormat::RGBA8,false,"scene behind the wet lens"); w_=w; h_=h; }
        return scene_;
    }
    /// In an open pass over the picture: `behind` as seen through the wet glass.
    void draw(gfx::Device& dev, gfx::TextureHandle behind, int w, int h) {
        const float u[8]={float(w),float(h),float(age_),float(kDry),float(seed_%97)*7.31f,plane_.x,plane_.y,plane_.z};
        draw_.use(dev); dev.setTexture(0,behind); dev.setUniforms(0,u,sizeof(u)); dev.draw(3);
    }
    void forget(gfx::Device& dev) { drop(dev,scene_); }
    const std::string& error() const { return draw_.error(); }
private:
    Program draw_;
    gfx::TextureHandle scene_;
    int w_=0, h_=0, seed_=0; float4 plane_{1,0,0,1};
    double age_=-1;                                     // seconds since the camera came up; 0 under water, below 0 dry

    static constexpr const char* kShader=R"(
layout(std140) uniform U0 { vec4 wSize, wMore; }; uniform sampler2D tex0; in vec2 vUv; layout(location=0) out vec4 o;
float h1(vec2 p){ uvec2 q=uvec2(ivec2(floor(p))+32768); uint n=q.x*1597334677u^q.y*3812015801u; n=(n^(n>>16))*2654435769u; n^=n>>15; n*=2246822519u; n^=n>>13; return float(n>>8)/16777215.; }
float vn(vec2 p){ vec2 i=floor(p), f=p-i; f=f*f*(3.-2.*f); return mix(mix(h1(i),h1(i+vec2(1.,0.)),f.x),mix(h1(i+vec2(0.,1.)),h1(i+1.),f.x),f.y); }
// When the film leaves a height of the glass: from the top down, in lobes, fast at last.
float gone(vec2 p){ float lobe=vn(vec2(p.x*4.3+wMore.x,1.))*.55+vn(vec2(p.x*11.+wMore.x,p.y*1.3))*.30+vn(vec2(p.x*31.,p.y*3.+wMore.x))*.10; return .10+.62*pow(clamp(1.-p.y,0.,1.),.62)*(.70+.6*lobe)+.10*lobe; }
float dome(vec2 q){ float r=dot(q,q); return r<1.?sqrt(1.-r)*(1.-r*.25):0.; }
// Still drops: each of its own size, none round.
float beads(vec2 p,float cell,float share,float t){
  p+=(vec2(vn(p/cell*1.7+3.),vn(p/cell*1.7+40.))-.5)*cell*.42; vec2 u=p/cell, c=floor(u); float o=0.;
  for(int j=-1;j<=1;++j) for(int i=-1;i<=1;++i){ vec2 k=c+vec2(i,j); float a=h1(k+wMore.x), b=h1(k+vec2(19.,7.)+wMore.x); if(a>share) continue; vec2 m=k+.2+.6*vec2(h1(k+3.7),h1(k+vec2(8.,41.))), q=u-m;
    float s=(.09+.30*b*b*b), born=gone(m*cell), dies=mix(born+.35,wSize.w,.25+.75*fract(a*37.)*sqrt(b)); q.y*=.88;
    s*=smoothstep(0.,.10,t-born)*sqrt(clamp((dies-t)/.55,0.,1.)); if(s>.01) o=max(o,dome(q/s)*s*cell); }
  return o; }
// Drops that run: they wait, let go, wait again; the track behind them narrows and breaks into beads.
float runs(vec2 p,float wide,float share,float t){
  float o=0., c=floor(p.x/wide);
  for(int i=-1;i<=1;++i) for(int n=0;n<2;++n){ float k=c+float(i), a=h1(vec2(k,5.+float(n))+wMore.x), b=h1(vec2(k,17.+float(n))+wMore.x), d=h1(vec2(k,29.+float(n))+wMore.x); if(a>share) continue;
    float x0=(k+.15+.7*b)*wide, top=1.05-float(n)*.55*d-.25*b, born=gone(vec2(x0,clamp(top,0.,1.)))+.05, q=t-born; if(q<0.) continue;
    float pace=.30+.55*d, fits=q*pace+.13*sin(q*(3.+4.*b)+a*30.)*min(q*2.,1.)*pace, y=top-max(fits,0.)*(1.+q*.35), r=wide*(.10+.13*d)*(1.-.35*smoothstep(.6,2.4,q));
    float way=x0+(vn(vec2(p.y*7.+a*90.,b*50.))-.5)*wide*.42+(vn(vec2(p.y*19.+a*70.,d*50.))-.5)*wide*.13, head=x0+(vn(vec2(y*7.+a*90.,b*50.))-.5)*wide*.42+(vn(vec2(y*19.+a*70.,d*50.))-.5)*wide*.13;
    float die=clamp((wSize.w-.15*a-t)/.7,0.,1.); vec2 e=vec2(p.x-mix(way,head,smoothstep(r*3.,0.,p.y-y)),p.y-y); e.y*=e.y>0.?.52:1.1; o=max(o,dome(e/r)*r*sqrt(die));
    float up=p.y-y; if(up>0.&&p.y<top){ float old=up/max(pace,.1), w=r*mix(.62,.30,smoothstep(0.,.35,up))*(.75+.5*vn(vec2(p.y*60.,a*80.))), whole=smoothstep(.9,.25,old), bead=smoothstep(.35,.62,vn(vec2(p.y*46.+a*60.,b*9.))); w*=mix(bead,1.,whole)*sqrt(clamp(1.-old/1.6,0.,1.)*die)*smoothstep(0.,.07,top-p.y); if(w>1e-4){ float z=(p.x-way)/w; if(abs(z)<1.) o=max(o,sqrt(1.-z*z)*w*.75); } } }
  return o; }
float water(vec2 p){ float t=wSize.z, g=gone(p), film=smoothstep(.0,.10,g-t);
  float flow=vn(vec2(p.x*7.+vn(p*3.)*1.2,p.y*2.2+t*3.1))*.6+vn(vec2(p.x*17.+wMore.x,p.y*4.5+t*5.2))*.28+vn(vec2(p.x*41.,p.y*9.+t*8.))*.10;
  float o=film*(.010+.030*flow)+.006*exp(-pow((g-t-.05)/.035,2.));                 // the edge that lets go is thicker
  if(film<1.) o=max(o,max(max(beads(p,.085,.42,t),beads(p+3.1,.030,.42,t)),runs(p,.13,.62,t))*smoothstep(.45,0.,film));
  return o*smoothstep(.002,.007,dot(wMore.yzw,vec3(1.,p.x*wSize.y/wSize.x,p.y))); }
void main(){ vec2 a=vec2(wSize.x/wSize.y,1.), p=vUv*a; float e=1.4/wSize.y, c=water(p); vec2 g=vec2(water(p+vec2(e,0.))-c,water(p+vec2(0.,e))-c)/e; float s=length(g); g*=min(1.,2.2/max(s,1e-4));
  float t=wSize.z, film=smoothstep(.0,.10,gone(p)-t); vec2 off=-g*mix(.085,.055,film);
  // The glass is far nearer than anything the lens is set to: what is seen through a drop is soft.
  vec2 px=vec2(1.)/a*(.0016+.0022*min(s,1.5))*step(1e-5,c); vec3 col=vec3(0.); vec2 at=vUv+off/a; at=abs(at); at=1.-abs(1.-at);
  if(c>0.){ for(int i=0;i<5;++i){ vec2 k=i==0?vec2(0.):vec2(i<3?1.:-1.,(i&1)==0?1.:-1.); col+=textureLod(tex0,clamp(at+k*px,.001,.999),0.).rgb*.2; } } else col=textureLod(tex0,vUv,0.).rgb;
  float rim=smoothstep(.9,2.4,s)*(1.-film); col*=1.-.30*rim; float lit=max(dot(normalize(vec3(-g,1.)),normalize(vec3(-.35,.62,.55))),0.); vec3 sky=textureLod(tex0,vec2(clamp(vUv.x-.1,0.,1.),.93),0.).rgb;
  col+=sky*pow(lit,34.)*.55*smoothstep(.15,.6,s); o=vec4(col,1.); }
)";
};
}
