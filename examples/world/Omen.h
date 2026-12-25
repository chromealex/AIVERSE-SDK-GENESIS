#pragma once
// The fall of the asteroid as it is seen from the glade of the triceratops, three and a half thousand kilometres to the north (docs/bygone.md, "The fall seen from the glade").
// The stone goes down behind the horizon in the light of the Sun; there the sky flares up, a cloud of fire climbs over the edge of the Earth, and what was thrown out comes
// down over the glade in burning streaks while the day turns red. One pass over the sky, behind everything that stands on the land; the light it throws on the land is
// light(), which the scene lays into that of the Sun: both come from the same side. Last comes the blast: a wall of dust and vapour that rolls over the woods and the glade and
// over the eye, kSheets sheets across its way, each at its own depth, so that trees and animals drown in it one after another. Where the stone is and when all this happens is told by the film (universe.js).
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
    /// The blast: in the open from kRises, over the eye at kArrives, seconds after the flash. front(): metres before the eye, below zero past it.
    static constexpr double kRises=5, kArrives=9;
    static double front(double t) { return t<kArrives ? 9500*std::pow((kArrives-t)/(kArrives-kRises),2.2) : -75*(t-kArrives); }
    static double dusk(double t) { const double k=std::clamp((t-kArrives+.25)/1.1,0.,1.); return k*k*(3-2*k); }
    /// How much stronger than on a usual day the wind bends the grass; 0: as the weather has it.
    double gust() const { const double t=now.ago-kArrives; return now.body<0 || t<-.35 ? 0 : 1+3.5*std::min((t+.35)/.4,1.)*(.45+.55*std::exp(-std::max(t,0.)/1.6)); }
    /// The light on the land: a share of the Sun's that stays, and what is added to it.
    aiverse::render::float3 light(aiverse::render::float3 sun) const {
        if (now.body<0) return sun; const float f=float(flash(now.ago)), r=float(red(now.ago)), stays=1-.72f*r, open=1-.5f*float(dusk(now.ago));
        return {sun.x*(stays+3.2f*f+.62f*r)*open,sun.y*(stays+2.5f*f+.13f*r)*open,sun.z*(stays+1.7f*f+.02f*r)*open};
    }
    /// Built while the place is made ready, not when it is seen first.
    bool ready(gfx::Device& dev) {
        if (!made_) { made_=true; Program::Desc d{std::string(kPlaceGlsl)+kBlock+kLensGlsl+kNoise+kSky,1,1,{gfx::PixelFormat::RGBA8},gfx::BlendMode::Premultiplied,true}; d.behind=true;
            if (!sky_.init(dev,"fall seen from the glade",std::move(d))) error_="omen: "+sky_.error();
            d.fragment=std::string(kPlaceGlsl)+kBlock+kLensGlsl+kNoise+kWall; if (!wall_.init(dev,"blast over the glade",std::move(d))) error_="omen: "+wall_.error(); }
        const bool sky=sky_.valid() && sky_.ready(dev), wall=wall_.valid() && wall_.ready(dev); for (const Program* p:{&sky_,&wall_}) if (p->broken()) error_="omen: "+p->error(); return sky && wall;
    }
    void blend(gfx::Device& dev, const Frame& f) override {
        if (f.body!=now.body || !ready(dev)) return; const Lens l=Lens::of(f); const Vec up=planet::normalize(f.eye), east=planet::normalize(planet::cross(Vec{0,1,0},up)), north=planet::cross(up,east);
        const auto way=[&](double a) { return north*std::cos(a)+east*std::sin(a); }; const Vec to=way(now.toward), stone=way(now.azimuth)*std::cos(now.high)+up*std::sin(now.high); const auto pack=[](Vec v, double w) { return float4{float(v.x),float(v.y),float(v.z),float(w)}; };
        Block b{}; std::copy(l.wide,l.wide+4,b.lens); std::copy(l.clip,l.clip+4,b.clip); b.x=pack(l.x,0); b.y=pack(l.y,0); b.z=pack(l.z,0);
        b.up=pack(up,now.ago); b.to=pack(to,flash(now.ago)); b.side=pack(planet::cross(to,up),red(now.ago)); b.stone=pack(stone,now.wide); b.more={float(now.clock),float(2*l.wide[1]/f.height),float(front(now.ago)),float(f.altitude)};
        sky_.use(dev); dev.setTexture(0,f.groundDepth); dev.setUniforms(0,&b,sizeof b); dev.draw(3);
        if (now.ago<=kRises) return; const double away=std::max(front(now.ago),0.), wide=1+away/1500, thin=(1-.45*std::clamp((now.ago-kArrives-1)/2.6,0.,1.))*std::min((now.ago-kRises)/.5,1.);
        wall_.use(dev); dev.setTexture(0,f.groundDepth);
        for (int i=kSheets-1;i>=0;--i) { const double at=kBehind[i]*wide, deep=kBehind[i]-(i ? kBehind[i-1] : 0); b.sheet={float(away+at),float(at),float(.0085*deep*thin),i ? 0.f : 1.f}; dev.setUniforms(0,&b,sizeof b); dev.draw(3); }
    }
    void shutdown(gfx::Device& dev) override { sky_.shutdown(dev); wall_.shutdown(dev); made_=false; }

private:
    struct Block { float lens[4]; float4 x, y, z; float clip[4]; float4 up, to, side, stone, more, sheet; };
    static constexpr int kSheets=9; static constexpr double kBehind[kSheets]={3,7,15,30,60,115,210,380,650};    // metres behind the front, from the eye once it is past
    Program sky_, wall_; bool made_=false; std::string error_;

    // oUp.w seconds since the flash; oTo.w flash; oSide.w how red the day is; oStone.w half width of the stone, radians; oMore: clock, a pixel in radians, metres to the front of the blast, height of the eye.
    // oSheet, of the blast: metres from the eye, metres behind the front, how much it hides, 1 for the first one.
    static constexpr const char* kBlock="layout(std140) uniform U0 { vec4 uLens,uX,uY,uZ,uClip,oUp,oTo,oSide,oStone,oMore,oSheet; };\n";
    static constexpr const char* kNoise=R"(
float oh(vec2 p){ p=fract(p*vec2(.1031,.1030)); p+=dot(p,p.yx+33.33); return fract((p.x+p.y)*p.x); }
float on(vec2 p){ vec2 i=floor(p), f=p-i; f=f*f*(3.-2.*f); return mix(mix(oh(i),oh(i+vec2(1.,0.)),f.x),mix(oh(i+vec2(0.,1.)),oh(i+vec2(1.,1.)),f.x),f.y); }
float of_(vec2 p){ float s=0., a=.5; for(int i=0;i<5;i++){ s+=a*on(p); p=mat2(1.6,1.2,-1.2,1.6)*p+7.3; a*=.5; } return s; }
)";
    static constexpr const char* kSky=R"(
in vec2 vUv; layout(location=0) out vec4 o; uniform highp sampler2D tex0;
// Streaks that come out of one point of the sky: q: angle round it and distance from it; so many sectors, how fast they go, how long they are, share of the sectors that have one.
vec3 streaks(vec2 q,float many,float pace,float len,float share,float seed){ vec3 sum=vec3(0.); float s=q.x*many, i0=floor(s); for(int k=-1;k<=1;k++){ float i=i0+float(k), h=oh(vec2(i,seed)), t=oMore.x*pace*(.7+.6*oh(vec2(i,seed+3.)))+h*17., turn=floor(t); if(oh(vec2(i,turn+seed*5.))>share) continue;
    float head=.12+fract(t)*1.5, mid=i+.25+.5*oh(vec2(i+turn,seed+9.)), off=abs(s-mid)/many*max(q.y,.05), back=head-q.y, wide=max(oMore.y*1.1,.0011*(.5+oh(vec2(turn,i)))); if(back<-.012||back>len) continue;
    float body=smoothstep(wide*1.6,wide*.3,off)*exp(-3.2*max(back,0.)/len)*smoothstep(-.004,.0,back), lamp=exp(-off*off/(wide*wide*2.2)-back*back/(wide*wide*26.)), live=smoothstep(0.,.12,fract(t))*smoothstep(1.,.6,fract(t)); sum+=(vec3(1.,.30,.06)*body*1.5+vec3(1.,.62,.26)*lamp*1.5)*live; } return sum; }
void main(){ vec3 d=lensRay(vUv); float along=lensAlong(d); gl_FragDepth=lensDepth(4.e5,along); float e=dot(d,oUp.xyz); if(e<-.04) discard;
  float el=asin(clamp(e,-1.,1.)), az=atan(dot(d,oSide.xyz),dot(d,oTo.xyz)), t=oUp.w, low=smoothstep(-.02,.012,el); vec3 L=vec3(0.); float A=0.;
  // The stone: a rough body that turns, lit by the Sun from its side, with dust and splinters behind it; low over the horizon its brow glows and it draws fire after it.
  if(oStone.w>0.){ float c=dot(d,oStone.xyz); if(c>.8){ vec3 v=d/c-oStone.xyz, back=normalize(oUp.xyz*.93-oSide.xyz*.36), flank=normalize(cross(back,oStone.xyz)); float w=oStone.w, x=dot(v,flank)/w, y=dot(v,back)/w, r=length(vec2(x,y)), sink=smoothstep(-.012,.004,el), hot=smoothstep(.17,.03,asin(dot(oStone.xyz,oUp.xyz)));
      if(y>-1.5&&abs(x)<9.){ float wide=.62+max(y,0.)*.085, rag=of_(vec2(x*1.1,y*.42-oMore.x*2.6)+3.), tail=exp(-pow(x/wide,2.)*(1.6-rag))*smoothstep(-.6,.5,y)*exp(-max(y,0.)/mix(5.5,9.,hot))*(.35+1.1*rag); vec3 dust=mix(vec3(.80,.76,.70),vec3(1.4,.50,.12)+vec3(1.,.7,.35)*exp(-max(y,0.)/2.2),hot); float a=clamp(tail*mix(.42,.95,hot),0.,.95)*sink; L+=dust*a; A=max(A,a*.75); }
      L+=vec3(1.,.42,.12)*hot*.55*exp(-max(r-1.,0.)*1.5)*sink;
      if(r<1.5){ float q=oMore.x*.10, cs=cos(q), sn=sin(q); vec2 p=vec2(x*cs-y*sn,x*sn+y*cs), u=p/max(length(p),1e-3); float R=.74+1.05*(of_(u*.95+11.)-.42), px=oMore.y/w, body=smoothstep(R+px,R-px,r);
        if(body>0.){ float z=sqrt(max(R*R-r*r,0.)); vec2 g=vec2(0.); float h0=0., pit=0.; for(int k=0;k<3;k++){ vec2 e=k==0?vec2(0.):k==1?vec2(.035,0.):vec2(0.,.035), m=(p+e)*(1.+.35*(1.-z)); float h=of_(m*2.3+5.)*1.1+of_(m*6.5+1.)*.35; for(int n=0;n<5;n++){ vec2 at=vec2(oh(vec2(n,3.)),oh(vec2(n,7.)))*1.5-.75; float s=.14+.20*oh(vec2(n,9.)), b=length(m-at)/s; h-=(1.-smoothstep(.55,1.,b))*s*.75-exp(-pow((b-1.08)*5.,2.))*s*.16; } if(k==0) h0=h; else if(k==1) g.x=h-h0; else g.y=h-h0; }
          g=vec2(g.x*cs+g.y*sn,-g.x*sn+g.y*cs)/.035; vec3 N=normalize(vec3(x-g.x*.30,y-g.y*.30,z+.12)); float sun=max(dot(N,normalize(vec3(.80,.28,.42))),0.), brow=pow(max(-y/R*.75+.35*(1.-z),0.),1.6);
          vec3 rock=vec3(.215,.165,.130)*(.45+1.1*of_(p*4.+2.))*(sun*3.1+.12)+vec3(.045,.06,.085)+vec3(2.6,.75,.14)*brow*hot*(.6+.8*of_(p*5.+vec2(0.,oMore.x))); float k=body*sink; L=L*(1.-k)+rock*k; A=A*(1.-k)+k; } } } }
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
    // One sheet of the blast. Far away it is a wall that billows; at the eye, gusts of dust that fly past.
    static constexpr const char* kWall=R"(
in vec2 vUv; layout(location=0) out vec4 o; uniform highp sampler2D tex0;
float o3(vec3 p){ float i=floor(p.z), f=p.z-i; f=f*f*(3.-2.*f); return mix(on(p.xy+i*vec2(37.2,17.7)),on(p.xy+(i+1.)*vec2(37.2,17.7)),f); }
void main(){ vec3 d=lensRay(vUv); float ahead=dot(d,oTo.xyz); if(ahead<.05) discard; float r=oSheet.x/ahead, e=dot(d,oUp.xyz), across=r*dot(d,oSide.xyz), h=oMore.w+r*e+r*r/1.274e7, t=oUp.w-9.; if(h<-60.||h>1400.) discard; gl_FragDepth=lensDepth(r,lensAlong(d));
  float along=oSheet.y-min(oMore.z,0.), H=270.*(.60+.80*on(vec2(across/420.,along/700.+3.))), n=0., m=0., a=.5; vec3 p=vec3(across,h*1.1-t*22.,along*1.3)/150., q=p+vec3(.10,.26,0.); for(int i=0;i<5;i++){ n+=a*o3(p); if(i<3) m+=a*o3(q); else m+=a*.5; p=p*2.03+vec3(5.1,1.7,9.2); q=q*2.03+vec3(5.1,1.7,9.2); a*=.5; }
  float near=smoothstep(420.,60.,r), gust=near>0.?on(vec2(across/14.+t*4.,h/3.4+along*.11))*.6+on(vec2(across/4.+t*11.,h/1.3+along*.3))*.4:.5, y=max(h,0.)/H, body=smoothstep(.02,.26,1.-y+(n-.47)*2.1-.12), foot=smoothstep(-.3,.35+.014*r*near,h+3.*(1.-near)), dust=(1.-exp(-oSheet.z*body*mix(1.,.15+1.7*gust,near)*mix(2.4,1.,near)))*foot;
  // Lit from above by the red sky, billow by billow, and from behind by the fire; its feet are dark with earth.
  float lit=clamp(.42+(n-m)*3.4,0.,1.)*(.35+.80*min(y,1.)), az=across/max(r,1.); vec3 c=mix(vec3(.040,.018,.012),vec3(.40,.165,.085),lit)+vec3(.50,.14,.025)*exp(-az*az*16.)*lit*min(y*1.3,1.); c=mix(c,mix(vec3(.085,.036,.020),vec3(.27,.115,.058),gust*.6+lit*.5),near*.8);
  vec3 L=c*dust; float A=dust;
  // The shock itself runs before the dust: a thin shell of vapour, brightest at its rim.
  if(oSheet.w>.5){ float k=h/470.+az*az*1.5+.16*(on(vec2(across/800.,h/500.+t*.2))-.5), skin=smoothstep(1.,.93,k)*(.05+.30*smoothstep(.5,.96,k))*smoothstep(40.,500.,r); L=L+vec3(.98,.72,.58)*skin*(1.-A); A=A+skin*(1.-A); }
  if(A<.003) discard; o=vec4(rtsEncodeScene(L),A); }
)";
};

} // namespace genesis::world
