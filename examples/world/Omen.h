#pragma once
// The fall of the asteroid as it is seen from the glade of the triceratops, three and a half thousand kilometres to the north (docs/bygone.md, "The fall seen from the glade").
// The stone goes down behind the horizon in the light of the Sun; there the sky flares up, a cloud of fire climbs over the edge of the Earth, and what was thrown out comes
// down over the glade in burning streaks while the day turns red. One pass over the sky, behind everything that stands on the land; the light it throws on the land is
// light(), which the scene lays into that of the Sun: both come from the same side. Where the stone is and when all this happens is told by the film (universe.js).
#include "Volume.h"
#include <string>

namespace genesis::world {

class Omen final : public Layer {
public:
    /// east of north, radians: the way to the blow; ago: seconds of the film since the flash, below zero before it; azimuth, high: of the stone, radians; wide: its half width as drawn;
    /// clock: seconds of the shot, for the streaks. body -1: nothing.
    struct Sight { int body=-1; double toward=0, ago=-9, azimuth=0, high=0, wide=0, clock=0; };
    const char* name() const override { return "omen"; }
    const std::string& error() const { return error_; }
    Sight now;

    static double flash(double t) { return t<0 ? 0 : std::min(t/.12,1.)*(std::exp(-t/.55)+.13*std::exp(-t/5.)); }
    static double red(double t) { const double k=std::clamp((t-2.5)/7,0.,1.); return k*k*(3-2*k); }
    /// The light on the land: a share of the Sun's that stays, and what is added to it.
    aiverse::render::float3 light(aiverse::render::float3 sun) const {
        if (now.body<0) return sun; const float f=float(flash(now.ago)), r=float(red(now.ago)), stays=1-.72f*r;
        return {sun.x*(stays+3.2f*f+.62f*r),sun.y*(stays+2.5f*f+.13f*r),sun.z*(stays+1.7f*f+.02f*r)};
    }
    /// Built while the place is made ready, not when it is seen first.
    bool ready(gfx::Device& dev) {
        if (!made_) { made_=true; Program::Desc d{std::string(kPlaceGlsl)+kBlock+kLensGlsl+kSky,1,1,{gfx::PixelFormat::RGBA8},gfx::BlendMode::Premultiplied,true}; d.behind=true;
            if (!sky_.init(dev,"fall seen from the glade",std::move(d))) error_="omen: "+sky_.error(); }
        const bool done=sky_.valid() && sky_.ready(dev); if (sky_.broken()) error_="omen: "+sky_.error(); return done;
    }
    void blend(gfx::Device& dev, const Frame& f) override {
        if (f.body!=now.body || !ready(dev)) return; const Lens l=Lens::of(f); const Vec up=planet::normalize(f.eye), east=planet::normalize(planet::cross(Vec{0,1,0},up)), north=planet::cross(up,east);
        const auto way=[&](double a) { return north*std::cos(a)+east*std::sin(a); }; const Vec to=way(now.toward), stone=way(now.azimuth)*std::cos(now.high)+up*std::sin(now.high); const auto pack=[](Vec v, double w) { return float4{float(v.x),float(v.y),float(v.z),float(w)}; };
        Block b{}; std::copy(l.wide,l.wide+4,b.lens); std::copy(l.clip,l.clip+4,b.clip); b.x=pack(l.x,0); b.y=pack(l.y,0); b.z=pack(l.z,0);
        b.up=pack(up,now.ago); b.to=pack(to,flash(now.ago)); b.side=pack(planet::cross(to,up),red(now.ago)); b.stone=pack(stone,now.wide); b.more={float(now.clock),float(2*l.wide[1]/f.height),0,0};
        sky_.use(dev); dev.setTexture(0,f.groundDepth); dev.setUniforms(0,&b,sizeof b); dev.draw(3);
    }
    void shutdown(gfx::Device& dev) override { sky_.shutdown(dev); made_=false; }

private:
    struct Block { float lens[4]; float4 x, y, z; float clip[4]; float4 up, to, side, stone, more; };
    Program sky_; bool made_=false; std::string error_;

    // oUp.w seconds since the flash; oTo.w flash; oSide.w how red the day is; oStone.w half width of the stone, radians; oMore: clock, a pixel in radians.
    static constexpr const char* kBlock="layout(std140) uniform U0 { vec4 uLens,uX,uY,uZ,uClip,oUp,oTo,oSide,oStone,oMore; };\n";
    static constexpr const char* kSky=R"(
in vec2 vUv; layout(location=0) out vec4 o; uniform highp sampler2D tex0;
float oh(vec2 p){ p=fract(p*vec2(.1031,.1030)); p+=dot(p,p.yx+33.33); return fract((p.x+p.y)*p.x); }
float on(vec2 p){ vec2 i=floor(p), f=p-i; f=f*f*(3.-2.*f); return mix(mix(oh(i),oh(i+vec2(1.,0.)),f.x),mix(oh(i+vec2(0.,1.)),oh(i+vec2(1.,1.)),f.x),f.y); }
float of_(vec2 p){ float s=0., a=.5; for(int i=0;i<5;i++){ s+=a*on(p); p=mat2(1.6,1.2,-1.2,1.6)*p+7.3; a*=.5; } return s; }
// Streaks that come out of one point of the sky: q: angle round it and distance from it; so many sectors, how fast they go, how long they are, share of the sectors that have one.
vec3 streaks(vec2 q,float many,float pace,float len,float share,float seed){ vec3 sum=vec3(0.); float s=q.x*many, i0=floor(s); for(int k=-1;k<=1;k++){ float i=i0+float(k), h=oh(vec2(i,seed)), t=oMore.x*pace*(.7+.6*oh(vec2(i,seed+3.)))+h*17., turn=floor(t); if(oh(vec2(i,turn+seed*5.))>share) continue;
    float head=.12+fract(t)*1.5, mid=i+.25+.5*oh(vec2(i+turn,seed+9.)), off=abs(s-mid)/many*max(q.y,.05), back=head-q.y, wide=max(oMore.y*1.1,.0011*(.5+oh(vec2(turn,i)))); if(back<-.012||back>len) continue;
    float body=smoothstep(wide*1.6,wide*.3,off)*exp(-3.2*max(back,0.)/len)*smoothstep(-.004,.0,back), lamp=exp(-off*off/(wide*wide*2.2)-back*back/(wide*wide*26.)), live=smoothstep(0.,.12,fract(t))*smoothstep(1.,.6,fract(t)); sum+=(vec3(1.,.30,.06)*body*1.5+vec3(1.,.62,.26)*lamp*1.5)*live; } return sum; }
void main(){ vec3 d=lensRay(vUv); float along=lensAlong(d); gl_FragDepth=lensDepth(4.e5,along); float e=dot(d,oUp.xyz); if(e<-.04) discard;
  float el=asin(clamp(e,-1.,1.)), az=atan(dot(d,oSide.xyz),dot(d,oTo.xyz)), t=oUp.w, low=smoothstep(-.02,.012,el); vec3 L=vec3(0.); float A=0.;
  // The stone and the dust it brings along: a bright body with a faint tail the way it came.
  if(oStone.w>0.){ float c=dot(d,oStone.xyz); if(c>.8){ vec3 v=d-oStone.xyz*c; float r=length(v)/c, w=oStone.w, disc=smoothstep(w+oMore.y,w-oMore.y,r); vec3 back=normalize(oUp.xyz*.93-oSide.xyz*.36); float y=dot(v,back)/c, x=length(v/c-back*y);
      float sink=smoothstep(-.012,.004,el), tail=y>0.?exp(-y*11.)*exp(-pow(x/(w*.7+y*.075),2.))*.34:0.; vec3 lit=mix(vec3(1.,.93,.82),vec3(1.,.70,.40),smoothstep(.12,.0,el));
      L+=lit*(disc*2.6+.55*exp(-r/(w*2.2))+.10*exp(-r/.06)+tail)*sink; A=max(A,disc*sink); } }
  // The flash behind the edge of the Earth.
  if(oTo.w>0.){ float r=length(vec2(az*.62,el+.05)); L+=(vec3(1.,.95,.86)*7.*exp(-r*r/.035)+vec3(1.,.72,.42)*2.2*exp(-r/.24)+vec3(1.,.80,.62)*.35)*oTo.w*low; }
  // The cloud of fire: it swells over the horizon, bright below and in its folds, its crown cooling to smoke.
  if(t>.35){ float g=1.-exp(-(t-.35)/2.3), H=.26*g, W=.30*g+.10*smoothstep(3.,12.,t); vec2 p=vec2(az/W,(el+.012)/H); float n=of_(vec2(az,el)*(9./(.35+g))+vec2(3.1,-t*.16)), m=of_(vec2(az*1.3,el)*(26./(.35+g))+vec2(9.,-t*.3)), crown=1.-smoothstep(.0,1.,length(vec2(p.x,p.y*.96)*(1.+.55*(n-.5)+.22*(m-.5))));
    float stem=exp(-p.x*p.x*7.)*smoothstep(1.,.2,p.y), body=clamp(crown*2.6,0.,1.), heat=clamp((1.12-p.y*1.05)*(.42+1.9*(m-.40)+.9*(n-.45))+stem*.42-.22*smoothstep(4.,13.,t),0.,1.4)*exp(-t/16.); vec3 fire=vec3(1.,.22,.035)*heat*heat*1.7+vec3(1.,.55,.18)*pow(heat,4.)*1.5, smoke=mix(vec3(.15,.095,.08),vec3(.055,.020,.013),smoothstep(3.,10.,t))*(.5+1.1*n); float a=body*low*.96;
    // Thin vapour that runs ahead of it.
    float R=length(vec2(az*.8,el+.02)), front=.42*g+.02*t, shell=smoothstep(front,front*.8,R)*(.10+.42*smoothstep(front*.55,front,R))*exp(-max(t-1.,0.)/6.); L+=vec3(1.,.66,.42)*shell*.75*low*(1.-a); L=L*(1.-a)+(fire+smoke)*a; A=A*(1.-a)+a; }
  // The day turns red: soot and glowing stones between the eye and the sky.
  float r=oSide.w; if(r>0.){ float n=of_(vec2(az*3.,el*9.)+vec2(oMore.x*.05,0.)), k=r*low*(.70+.36*n); vec3 glow=mix(vec3(.62,.125,.018),vec3(.10,.016,.007),smoothstep(-.02,.27,el))*(.35+1.1*n); L=L*(1.-k*.45)+glow*k*(1.-A*.6); A=A+(1.-A)*min(k,.97); }
  // A few small stones that come with it; afterwards everything that was thrown out falls back.
  vec3 c0=normalize(oTo.xyz*.72+oUp.xyz*.69), c1=normalize(cross(oUp.xyz,c0)), c2=cross(c0,c1); vec2 q=vec2(atan(dot(d,c1),-dot(d,c2)),acos(clamp(dot(d,c0),-1.,1.))); float back=smoothstep(3.6,8.5,t);
  if(back>0.) L+=(streaks(q,26.,.34,.30,.30+.55*back,1.)+streaks(q,61.,.46,.20,.18+.62*back,2.)*.8+streaks(q,127.,.62,.12,.75*back,4.)*.5)*back*low*1.5; else if(t<0.) L+=streaks(q,17.,.42,.16,.10,6.)*low*.8;
  if(A<.002&&max(L.r,L.g)<.002) discard; o=vec4(rtsEncodeScene(L),A); }
)";
};

} // namespace genesis::world
