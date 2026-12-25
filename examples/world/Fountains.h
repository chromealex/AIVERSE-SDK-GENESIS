#pragma once
// A layer of the world viewer: jets of fountains as bodies of spray one can walk up to, marched by Volume.h. Now the Fontaine de Varsovie in the
// gardens of the Trocadero: pairs of upright jets along the basin and twenty-four water cannons aimed at the Eiffel Tower. Nozzles stand where the open map
// has them (tools/landmarks/varsovie.py builds them); heights and reach of the water are after photographs. The jets play from 11 in the morning until late.
#include "../planet/places/Relief.h"
#include "../planet/Tile.h"
#include "Air.h"
#include "Volume.h"
#include <functional>
#include <string>
#include <utility>

namespace genesis::world {

class Fountains final : public Layer {
public:
    Fountains(int body, std::function<const Air*(int)> air, bool phone=false) : body_(body), phone_(phone), air_(std::move(air)) {}
    const char* name() const override { return "fountains"; }
    void body(int b) { body_=b; }
    void instant(bool on) { instant_=on; }              // everything at once, for stills
    const std::string& error() const { return error_; }

    bool init(gfx::Device& dev) override {
        const std::string air=airGlsl(2), hooks="uniform highp sampler3D tex0; uniform highp sampler2D tex1;\n"+air+kBlock+kJets;
        ok_=noise_.init(dev,64) && march_.init(dev,hooks,1+CloudAir::kTextures,true) &&
            place_.init(dev,"fountains",{std::string(kPlaceGlsl)+kLensBlock+kLensGlsl+VolumePass::kAtGlsl+kPut,3,1,{gfx::PixelFormat::RGBA8},gfx::BlendMode::Premultiplied,true});
        if (!ok_) error_="fountains: "+noise_.error()+march_.error()+place_.error();
        return ok_;
    }
    void prepare(gfx::Device& dev, const Frame& f) override {
        drawn_=false; asked_=false; if (!ok_ || f.body!=body_ || f.altitude>1800) { fresh_=true; return; }
        const Vec up=planet::direction(kLat,kLon), foot=up*(f.radius+kSea), to=f.eye-foot; if (planet::length(to)>2600) { fresh_=true; return; }
        const Air* air=air_(body_); if (!air || !air->sheets) return;
        asked_=true; if (!noise_.step(dev,instant_ ? 1<<20 : 6) || !march_.ready(dev)) return;
        const double la=kLat*planet::kPi/180, lo=kLon*planet::kPi/180, t=44.2*planet::kPi/180; const Vec e{-std::sin(lo),0,-std::cos(lo)}, n{-std::sin(la)*std::cos(lo),std::cos(la),std::sin(la)*std::sin(lo)};
        const Vec a=e*std::cos(t)-n*std::sin(t), b=e*std::sin(t)+n*std::cos(t);           // along the axis of the place and to its left, as in places/Relief.h
        constexpr double globe=6378137./6371000;                                            // metres of the map in a metre of the globe
        Block u{}; u.at={float(planet::dot(to,a)*globe),float(planet::dot(to,b)*globe),float(planet::dot(to,up)+.0165),float(std::fmod(f.seconds,3600.))};
        u.a=pack(a); u.b=pack(b); u.up=pack(up); const Vec sun=planet::normalize(f.toBodyAxis(f.sun)); u.sun=pack(sun,f.radius+60);
        const double mu=planet::dot(sun,up), hour=std::fmod(std::atan2(planet::dot(sun,e),-planet::dot(sun,n))*12/planet::kPi+24.,24.);
        u.more={mu>.25 || (hour>11 && hour<23.5) ? 1.f : 0.f,float(std::clamp((-.01-mu)/.09,0.,1.)),0,0}; if (u.more.x<=0) return;
        lens_=Lens::of(f); VolumePass::Shot s; s.lens=lens_; s.move=fresh_ ? Vec{} : f.eye-was_; s.reset=fresh_; const double part=phone_ ? 3 : 2;
        s.width=std::max(2,int(f.width/part)); s.height=std::max(2,int(f.height/part)); s.steps=phone_ ? 28 : 56;
        for (int i=instant_ ? 10 : 1;i>0;--i) { drawn_=march_.draw(dev,noise_,s,[&] { dev.setTexture(1,f.groundDepth); air->bind(dev,2); dev.setUniforms(1,&u,sizeof u); }); s.move={}; s.reset=false; }
        was_=f.eye; fresh_=false;
    }
    void blend(gfx::Device& dev, const Frame& f) override {
        if (!drawn_ || f.body!=body_) return; place_.use(dev); dev.setTexture(0,march_.color()); dev.setTexture(1,march_.far()); dev.setTexture(2,f.groundDepth);
        struct { float lens[4]; float4 x, y, z; float clip[4]; } v{}; std::copy(lens_.wide,lens_.wide+4,v.lens); std::copy(lens_.clip,lens_.clip+4,v.clip); v.x=pack(lens_.x); v.y=pack(lens_.y); v.z=pack(lens_.z); dev.setUniforms(0,&v,sizeof v); dev.draw(3);
    }
    double ready() const override { return asked_ && !drawn_ ? noise_.share() : 1; }
    void shutdown(gfx::Device& dev) override { noise_.shutdown(dev); march_.shutdown(dev); place_.shutdown(dev); ok_=false; }

private:
    static constexpr double kLat=48.8582603, kLon=2.2945005, kSea=0;      // heights of the shader are metres above the sea
    struct Block { float4 at, a, b, up, sun, more; };
    int body_; bool phone_, instant_=false, ok_=false, drawn_=false, fresh_=true, asked_=false; std::function<const Air*(int)> air_;
    Noise noise_; VolumePass march_; Program place_; Lens lens_{}; Vec was_{}; std::string error_;

    static constexpr const char* kBlock="layout(std140) uniform U1 { vec4 fAt,fA,fB,fUp,fSun,fMore; };\n";
    static constexpr const char* kLensBlock="layout(std140) uniform U0 { vec4 uLens,uX,uY,uZ,uClip; };\nin vec2 vUv;\n";
    static constexpr const char* kJets=R"(
// Metres of the place: x along its axis, y to the left, z above the sea.
vec3 here(vec3 p){ return fAt.xyz+vec3(dot(p,fA.xyz),dot(p,fB.xyz),dot(p,fUp.xyz)); }
float volumeEnd(vec2 uv,vec3 d){ vec2 n=vec2(textureSize(tex1,0)); float h=1.-texelFetch(tex1,clamp(ivec2(uv*n),ivec2(0),ivec2(n)-1),0).r; return lensFar(h,lensAlong(d)); }
bool volumeSpan(vec3 d,float end,out vec2 s){ vec3 r=vec3(dot(d,fA.xyz),dot(d,fB.xyz),dot(d,fUp.xyz)); r=mix(r,vec3(1e-6),lessThan(abs(r),vec3(1e-6))); vec3 a=(vec3(-518.,-31.,35.1)-fAt.xyz)/r, b=(vec3(-404.,31.,46.6)-fAt.xyz)/r, lo=min(a,b), hi=max(a,b); s=vec2(max(max(lo.x,lo.y),max(lo.z,.05)),min(min(hi.x,hi.y),min(hi.z,end))); return s.y>s.x; }
// The upright jet next to a point: distance to its axis; height over the nozzle and how high this one goes.
vec3 upright(vec3 q){ float k=clamp(floor((q.x+505.)/5.9+.5),0.,15.), y=abs(q.y), row=y<7.3?6.:8.6; float H=(row<7.?3.9:2.7)*(.93+.07*sin(fAt.w*2.1+k*1.7+row)); return vec3(length(vec2(q.x+505.-5.9*k,y-row)),q.z-35.5,H); }
// The cannon next to it: distance to the middle of its arc; metres from the muzzle along the ground, luck. They draw together over the basin.
vec3 cannon(vec3 q){ float x=q.x+514.3, close=1.-.0132*clamp(x,0.,50.), y=abs(q.y)/close, k=clamp(floor((y-14.5)/1.95+.5),0.,7.), luck=fract(sin(k*12.9+sign(q.y)*3.1)*43.7), z=37.95+.70*x-(.0149+.0016*luck)*x*x, slope=.70-.031*x; return vec3(length(vec2((y-14.5-1.95*k)*close,(q.z-z)/sqrt(1.+slope*slope))),x,luck); }
float volumeStep(vec3 p,float t,float foot,float last){ vec3 q=here(p), u=upright(q), c=cannon(q); float a=max(u.x-.45,max(u.y-u.z,0.)), b=max(c.x-(.2+.03*max(c.y,0.)),max(-c.y,c.y-49.)), h=max(max(min(a,b),0.)*.75+.07,foot*.6); return last>1e-6?min(h,.5/last):h; }
vec4 volumeMatter(vec3 p,float foot){ vec3 q=here(p); float D=0.; vec3 u=upright(q);
  if(u.y>-.1&&u.y<u.z*1.12&&u.x<1.2){ float h=clamp(u.y/u.z,0.,1.), n=textureLod(tex0,vec3(q.xy*.55,q.z*.22-fAt.w*1.3),0.).g, m=textureLod(tex0,vec3(q.xy*.9,q.z*.4+fAt.w*.9),0.).b, r=.05+.11*h*h, w=max(r,foot*.7), fall=.16+.34*(1.-h);      // the core that rises, the veil that falls round it
    D+=9.*exp(-u.x*u.x/(w*w))*(r*r)/(w*w)*(.55+.9*n)*smoothstep(u.z*1.1,u.z*.86,u.y+(n-.5)*.7); D+=1.5*smoothstep(fall*1.5,fall*.3,u.x+(m-.5)*.5)*smoothstep(.45,.8,m+.12*h)*smoothstep(u.z*1.06,u.z*.8,u.y); }
  vec3 c=cannon(q); if(c.y>0.&&c.y<49.){ float r=.07+.020*c.y, w=max(r,foot*.7), n=textureLod(tex0,vec3((q.x-fAt.w*14.)*.16,q.yz*.42)+c.z,0.).g, m=textureLod(tex0,vec3((q.x-fAt.w*11.)*.5,q.y*.9,q.z*.9+fAt.w*1.5)+c.z,0.).b, beat=.8+.2*sin(c.y*.9-fAt.w*13.+c.z*9.);
    float e=c.x+(n-.5)*r*1.3; D+=5.*pow(.07/r,.95)*exp(-e*e/(w*w))*(r*r)/(w*w)*smoothstep(.22+.004*c.y,.62,n*.5+m*.6)*1.7*beat; }
  return D>0.?vec4(.93,.95,.96,min(D,30.)):vec4(0.); }
vec3 volumeLight(vec3 p,vec3 d,vec4 m,float foot){ float mu=dot(fUp.xyz,fSun.xyz), c=dot(d,fSun.xyz); vec3 sun=airSunAt(fSun.w,mu)*smoothstep(-.02,.03,mu), sky=airSky(mu); float od=min(m.a*.12,2.); vec3 q=here(p);
  return sun*volumeMany(od,c)*1.6+sky*.29+vec3(1.,.80,.52)*fMore.y*.55*exp(-max(q.z-35.4,0.)*.16); }      // after dark lamps in the basin light the water from below
vec3 volumeGlow(vec3 p,vec4 m){ return vec3(0.); }
)";
    static constexpr const char* kPut=R"(
uniform sampler2D tex0,tex1,tex2; layout(location=0) out vec4 o;
void main(){ vec3 d=lensRay(vUv); float along=lensAlong(d), t; vec2 n=vec2(textureSize(tex2,0)); float end=lensFar(1.-texelFetch(tex2,clamp(ivec2(vUv*n),ivec2(0),ivec2(n)-1),0).r,along);
  vec4 g=volumeAt(tex0,tex1,vUv,end,t); if(t<=0.||g.a>.996) discard; gl_FragDepth=lensDepth(t,along); o=vec4(rtsEncodeScene(g.rgb),1.-g.a); }
)";
};

} // namespace genesis::world
