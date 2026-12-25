#pragma once
// What a people has hung about its star (src/StarWork.h), as it was found there: caps of hanging sheets over the poles, rounds of falling ones, the flat ring of
// cold plates in the plane of the planets. No shape is chosen here.
//
//   collectors->set(body, sun, design, cover, seed);     // cover 0: nothing is left there
//   collectors->has(body)
//
// Millions of sheets, each tens of thousands of kilometres wide and a micrometre thick: they are drawn on the surface they lie on, so the price is the same for
// any number. From afar a sheet is smaller than a pixel; then fields of 4 x 4, 16 x 16 ... of them are seen, with the lanes between. How large a sheet is, how
// much of the light is stopped, where the sheets lie, how deep and how far out the cold ring goes is the model's. The lanes, the colours of the stuffs and how
// brightly a dark back or a dull red plate shows beside a star are drawn.
//
// All is thin and lets some light by, so it is blended from the back: under the plane, the plane, over it, for an eye over the plane, the other way round under it;
// of each cap or round the far half first.
#include "Layer.h"
#include "../../src/HeatScale.h"
#include "../../src/StarWork.h"
#include <map>
#include <string>

namespace genesis::world {

class Collectors final : public Layer {
public:
    static constexpr int kRounds=600;
    bool heat=false;                                 // the look in infrared: colours by warmth, src/HeatScale.h
    bool lean=false;                                 // a phone: half of the pieces
    const char* name() const override { return "collectors"; }
    bool init(gfx::Device& dev) override {
        const char* vertex[4]={kCapVertex,kRoundVertex,kColdVertex,kGlareVertex}; const char* fragment[4]={kCap,kRound,kCold,kGlare}; static constexpr const char* label[4]={"collector caps","collector rounds","collector cold ring","collectors' star"};
        for (int i=0;i<4;++i) {
            const std::string v=std::string(kPlaceGlsl)+kBlock+kPut+vertex[i], f=std::string(kBlock)+aiverse::genesis::heatscale::kGlsl+kGrain+fragment[i]; gfx::ShaderDesc s; s.glslVertex=v.c_str(); s.glslFragment=f.c_str(); s.uniformSlots=1; s.label=label[i]; shader_[i]=dev.createShader(s); if (!shader_[i].valid()) return false;
            gfx::PipelineDesc p; p.shader=shader_[i]; p.indexType=gfx::IndexType::None; p.cull=gfx::CullMode::None; p.blend=gfx::BlendMode::Premultiplied; p.depthWrite=false; p.depthTest=i<3; p.label=label[i]; pipe_[i]=dev.createPipeline(p); if (!pipe_[i].valid()) return false;
        }
        return true;
    }
    bool has(int body) const { return work_.count(body)>0; }
    /// Radius of all of it, m.
    double reach(int body) const { const auto i=work_.find(body); return i==work_.end() ? 0 : i->second.reach; }
    /// Share of the light of the star that gets out in a direction, in the axes of the star: caps close the poles and leave the plane of the planets free, rounds go every way.
    double open(int body, const planet::Vec& way) const {
        const auto i=work_.find(body); if (i==work_.end()) return 1; const Work& w=i->second; if (w.at.rounds) return 1-w.cover; const double h=std::clamp((std::fabs(way.y)/std::max(planet::length(way),1e-30)-w.at.sine)/.02+.5,0.,1.); return 1-aiverse::genesis::starwork::kLoose*h;
    }
    void set(int body, const aiverse::genesis::starswarm::Sun& sun, const aiverse::genesis::starwork::Design& design, double cover, std::uint64_t seed) {
        using namespace aiverse::genesis; Work w; w.at=starwork::laid(design,sun,cover); w.design=design; w.cover=std::clamp(cover,0.,1.); w.kelvin=sun.kelvin; w.seed=double(seed%997); if (w.at.au<=0) { work_.erase(body); return; }
        // More rounds than are drawn: fewer and wider ones, the light they stop is the same.
        if (w.at.count>kRounds) { const double n=w.at.count-1+w.at.built, k=std::ceil(n/kRounds); w.at.half*=k; w.at.count=std::max(int(std::ceil(n/k)),1); w.at.built=n/k-(w.at.count-1); }
        w.reach=std::max(w.at.au*(1+w.at.depth),w.at.coldTo)*starswarm::kAu; work_[body]=w;
    }
    void blend(gfx::Device& dev, const Frame& f) override {
        const auto it=work_.find(f.body); if (it==work_.end()) return; const Work& w=it->second; const auto& a=w.at; const int wide=lean ? 96 : 160; Block u{}; const auto put=[](float (&o)[4], double x, double y, double z, double q) { o[0]=float(x); o[1]=float(y); o[2]=float(z); o[3]=float(q); };
        const auto clip=f.camera.proj(float(f.width)/float(f.height),dev.info().clipDepthZeroToOne)*f.camera.view(); std::memcpy(u.clip,clip.m,sizeof u.clip); const double R=w.reach, au=aiverse::genesis::starswarm::kAu, eye=std::sqrt(f.eye.x*f.eye.x+f.eye.y*f.eye.y+f.eye.z*f.eye.z), round=2*planet::kPi;
        for (int i=0;i<3;++i) put(u.turn[i],f.turn[i].x,f.turn[i].y,f.turn[i].z,0); put(u.eye,f.eye.x/R,f.eye.y/R,f.eye.z/R,R/f.unit); put(u.more,int(w.design.stuff),wide,2*std::tan(f.camera.fovY*.5)/f.height,f.radius/R);
        put(u.form,a.au*au/R,2*a.half,a.half,a.sine); put(u.side,0,0,std::fmod(f.seconds,4096.),w.seed); put(u.count,a.count,a.built,a.turnDays>0 ? std::fmod(f.julianDay/a.turnDays,1.)*round : 0,int(w.design.way));
        // The dull red of the plates against a body at 900 K.
        put(u.cold,a.coldFrom*au/R,a.coldTo*au/R,a.coldK>0 ? std::pow(a.coldK/900,3.) : 0,a.depth); put(u.heat,heat,w.design.kelvin,a.coldK,w.kelvin); const double up=f.eye.y/eye;
        const int rows=wide*3/10, pieces=wide/2; const auto draw=[&](int p, double side, double part, int vertices) { u.side[0]=float(side); u.side[1]=float(part); dev.setPipeline(pipe_[p]); dev.setUniforms(0,&u,sizeof u); dev.draw(std::uint32_t(vertices)); };
        for (int half=0;half<2;++half) {
            const double side=(half==0)==(up>0) ? -1 : 1; if (!a.rounds) for (int near=0;near<2;++near) draw(0,side,near,rows*wide*6);
            if (half==0) { if (a.rounds) draw(1,0,0,a.count*pieces*6); if (a.coldTo>a.coldFrom) draw(2,0,0,wide*2*6); if (a.rounds) draw(1,0,1,a.count*pieces*6); }
        }
        // The glare in a lens goes by what the sheets leave free of the disc of the star.
        double seen=1; if (a.rounds) { double t=0; t=2*(a.count-1+a.built)*a.half*.45; seen=std::exp(-t); } else { const double s=f.radius/(a.au*au), h=std::clamp((std::fabs(up)-a.sine)/(2*s)+.5,0.,1.); seen=1-.85*h*h*(3-2*h); } draw(3,seen,0,6);
    }
    void shutdown(gfx::Device& dev) override { work_.clear(); for (int i=0;i<4;++i) { if (pipe_[i].valid()) dev.destroyPipeline(pipe_[i]); if (shader_[i].valid()) dev.destroyShader(shader_[i]); } }
private:
    struct Work { aiverse::genesis::starwork::Laid at; aiverse::genesis::starwork::Design design; double seed=0, reach=0, cover=0, kelvin=5772; };
    struct Block { float clip[16]; float turn[3][4]; float eye[4], more[4], form[4], side[4], count[4], cold[4], heat[4]; };
    std::map<int,Work> work_; gfx::ShaderHandle shader_[4]; gfx::PipelineHandle pipe_[4];

    static constexpr const char* kBlock=R"(
layout(std140) uniform U0 { mat4 uClip; vec4 uTurn[3]; vec4 uEye,uMore,uForm,uSide,uCount,uCold,uHeat; };
// All lengths in the radius of the whole. uEye: w: that in units of the scene; uMore: stuff, pieces of a whole round, width of a pixel at distance 1, radius of the star; uForm: radius of the sheets, a sheet in radians, half of it, sine of the edge of the caps
// uSide: which cap or how free the star is, the near half, seconds, seed; uCount: rounds, how much of the last, turned, the way they use light; uCold: from, to, glow, depth; uHeat: in infrared, warmth of the sheets, of the cold plates, of the star, K
)";
    static constexpr const char* kGrain=R"(
layout(location=0) out vec4 o;
//<grain
float h1(vec2 p){ vec3 q=fract(vec3(p.xyx)*.1031); q+=dot(q,q.yzx+33.33); return fract((q.x+q.y)*q.z); }
// Light of the star on a polished or a clear sheet, by its stuff: 1 living, 2 film, 3 iron, 4 glass, 5 light metal, 6 carbon.
vec3 shine(){ int s=int(uMore.x+.5); return s==1?vec3(.55,.85,.35):s==2?vec3(1.,.78,.50):s==3?vec3(1.,.62,.36):s==4?vec3(.86,.95,1.):s==5?vec3(1.,.90,.74):vec3(.5,.5,.55); }
vec3 dark(){ int s=int(uMore.x+.5); return s==1?vec3(.012,.030,.012):s==3?vec3(.030,.020,.016):s==4?vec3(.010,.020,.034):s==5?vec3(.024,.024,.028):vec3(.014,.014,.018); }
// A field of n x n sheets that a few pixels hold. foot: a pixel in sheets. x: sheets along one side of it, y: how far on the way to fields four times as wide.
vec2 field(float foot,float pixels){ float l=max(log2(foot*pixels)*.5,0.), k=floor(l); return vec2(exp2(2.*k),smoothstep(.55,1.,l-k)); }
//>
)";
    static constexpr const char* kPut=R"(
vec4 put(vec3 p){ vec3 d=p-uEye.xyz; return uClip*vec4(place(vec3(dot(uTurn[0].xyz,d),dot(uTurn[1].xyz,d),dot(uTurn[2].xyz,d))*uEye.w),1.); }
)";
    // A cap: rows from the pole down. vOn: angle from the pole, angle about it.
    static constexpr const char* kCapVertex=R"(
out vec3 vAt; out vec2 vOn;
//<capplace
void main(){ int k=gl_VertexID%6, n=gl_VertexID/6, wide=int(uMore.y), rows=wide*3/10; float i=float(n%wide+((k==1||k==2||k==4)?1:0))/float(wide), j=float(n/wide+((k==2||k==4||k==5)?1:0))/float(rows);
  float t=j*acos(clamp(uForm.w,0.,1.)), a=i*6.2831853; vec3 p=vec3(sin(t)*cos(a),cos(t)*uSide.x,sin(t)*sin(a))*uForm.x; vAt=p; vOn=vec2(t,a); gl_Position=put(p); }
//>
)";
    static constexpr const char* kCap=R"(
in vec3 vAt; in vec2 vOn;
//<cap
// Sheets of n x n in rows about the pole. x: a number of the field, y: is there sheet here, z: its place along the row.
vec3 rows(float n,float foot){ float c=uForm.y*n, q=vOn.x/c, row=floor(q), many=max(floor(6.2831853*sin((row+.5)*c)/c),1.), p=vOn.y/6.2831853*many+h1(vec2(row,uSide.w)), id=floor(p); vec2 f=abs(vec2(fract(p),fract(q))-.5)*2.; float lane=n>1.5?.10:.05, e=foot/n*2.;
  float own=h1(vec2(mod(id,many)+n*7.,row+uSide.w)), edge=acos(clamp(uForm.w,0.,1.))-(own*own)*uForm.y*max(n,10.)*.8; return vec3(own,(1.-smoothstep(1.-lane-e,1.-lane+e,max(f.x,f.y)))*step(q*c,edge),mod(id,many)); }
void main(){
  vec3 d=vAt-uEye.xyz; float far=length(d); d/=far; vec3 up=normalize(vAt); float cosine=dot(d,up); bool inner=cosine>0.; if(inner==(uSide.y>.5)) discard; float slant=max(abs(cosine),.04), foot=far*uMore.z/uForm.x/uForm.y/sqrt(slant);
  vec2 l=field(foot,5.); vec3 a=rows(l.x,foot), b=rows(l.x*4.,foot), big=rows(l.x*16.,foot); float own=mix(a.x,b.x,l.y), there=mix(a.y,b.y,l.y)*mix(1.,big.y,.55);
  float hides=there*.97, close=smoothstep(3.,.4,l.x*foot*0.+foot); vec3 c, tone=shine();
  if(inner){      // The side that works: a mirror throws the star down to the plane, only what its dust scatters and a stray flash comes here.
    float beam=pow(max(dot(reflect(d,-up),normalize(vec3(-up.x,0.,-up.z)+vec3(1e-4))),0.),3.); float flash=step(.985,h1(vec2(a.x*91.,floor(uSide.z*.7+a.x*9.))));
    c=tone*(.16+.26*own+.5*beam*(.4+own))*(.55+.8*big.x)+tone*flash*(.5+.7*beam); }
  else { float rim=pow(1.-slant,3.); c=dark()*(.6+1.5*own)*(.7+.6*big.x)+tone*.05*rim*(.5+own)+vec3(.05,.07,.10)*rim*.5; }
  // Where they are building: lights along the edge.
  float left=(acos(clamp(uForm.w,0.,1.))-vOn.x)/uForm.y/max(l.x,1.); c+=vec3(1.,.80,.5)*step(.90,h1(vec2(a.z,floor(uSide.z*.5))))*smoothstep(5.,0.,left)*.8;
  if(uHeat.x>.5) c=heatColour(uHeat.y)*(.72+.36*own)*(.85+.3*big.x);
  if(hides<.004) discard; o=vec4(rtsEncodeScene(c*hides),hides);
}
//>
)";
    // Rounds: each has a lean of its own and lies over the one before. A round narrower than a pixel is drawn a pixel wide and as much fainter. vOn: along, across -1..1.
    static constexpr const char* kRoundVertex=R"(
out vec3 vAt; out vec2 vOn; flat out vec3 vOwn;
//<roundplace
void main(){ int pieces=int(uMore.y)/2, n=gl_VertexID/6, b=n/pieces, k=gl_VertexID%6; if(uSide.y<.5) b=int(uCount.x)-1-b; float i=float(n%pieces+((k==1||k==2||k==4)?1:0)), y=(k==2||k==4||k==5)?1.:-1., own=float(b);
  float up=1.-fract((own+.5)*.61803399), turn=own*2.39996323+uSide.w, out1=sqrt(max(1.-up*up,0.)), r=uForm.x*(1.+(uCold.w>0.?2.*own*uForm.z:0.)); vec3 Z=vec3(out1*sin(turn),up,-out1*cos(turn)), X=normalize(cross(vec3(0.,1.,0.),Z)+vec3(1e-6,0.,0.)), Y=cross(Z,X);
  // Half a round away from the eye, then the half beside it.
  float to=atan(dot(uEye.xyz,Y),dot(uEye.xyz,X))+(uSide.y>.5?0.:3.1415927), a=to+(i/float(pieces)-.5)*3.1415927; vec3 p=(X*cos(a)+Y*sin(a))*r; float pixel=length(p-uEye.xyz)*uMore.z*.75, w=max(uForm.z*r,pixel);
  vec3 side=normalize(mix(Z,normalize(cross(p-uEye.xyz,Y*cos(a)-X*sin(a))),smoothstep(1.5,.8,uForm.z*r/pixel))); if(dot(side,Z)<0.) side=-side; p+=side*w*y;
  vAt=p; vOn=vec2(a-uCount.z*pow(uForm.x/r,1.5)+own,y); vOwn=vec3(own,uForm.z*r/w,own>uCount.x-1.5?uCount.y:1.); gl_Position=put(p); }
//>
)";
    static constexpr const char* kRound=R"(
in vec3 vAt; in vec2 vOn; flat in vec3 vOwn;
//<round
void main(){
  vec3 d=vAt-uEye.xyz; float far=length(d); d/=far; vec3 up=normalize(vAt); float cosine=dot(d,up), slant=max(abs(cosine),.05), r=length(vAt), cell=uForm.y, foot=far*uMore.z/r/cell;
  if(fract(vOn.x/6.2831853)>vOwn.z) discard; vec2 l=field(foot,4.); float q=vOn.x/(cell*l.x), id=floor(q), own=mix(h1(vec2(id,vOwn.x+l.x)),h1(vec2(floor(q*.25),vOwn.x+l.x*4.)),l.y), group=h1(vec2(floor(q/16.),vOwn.x+l.x*16.));
  // One sheet close by is round, with ridges about its middle; a train of them from afar has gaps.
  vec2 f=vec2((fract(q)-.5)*2.,vOn.y); float m=length(f), e=foot*2., whole=1.-smoothstep(1.-e,1.+e*.2,m), gap=1.-smoothstep(.90,.96,abs(f.x))*(1.-l.y)*.7, near=step(l.x,1.5)*smoothstep(.35,.12,foot); float there=mix(gap*(.55+.45*step(.12,group)),whole,near)*vOwn.y;
  vec3 tone=shine(), c; float hides;
  if(uCount.w>1.5){      // A sheet that bends light is clear: bright only where the star stands nearly behind it, a thread of glass elsewhere.
    float beside=max(dot(d,-normalize(uEye.xyz)),0.), veil=pow(beside,24.), ridge=.5+.5*sin(m*60.), glint=pow(1.-slant,2.), warm=step(.93,h1(vec2(id,vOwn.x+floor(uSide.z*.6+own*5.))));
    vec3 split=.5+.5*cos(6.2831853*(vec3(0.,.33,.67)+own*.5+slant*.8)); float lit=.35+1.1*group*group; c=(tone*vec3(.55,.80,1.)*(.035+.07*own+.22*glint)+split*.05*(.3+own))*lit+vec3(1.,.66,.34)*veil*(.10+.45*own*lit)+tone*warm*.55; c*=mix(1.,.55+.6*ridge,near); hides=there*mix(.42,.75,glint); }
  else if(cosine>0.){ c=tone*(.16+.30*own)*(.7+.6*group)+tone*step(.97,own)*.8; hides=there; }
  else { c=dark()*(.8+1.6*own)+tone*.06*pow(1.-slant,3.)+vec3(.04,.05,.07)*pow(1.-slant,2.); hides=there; }
  if(uHeat.x>.5){ c=heatColour(uHeat.y*sqrt(uForm.x/r))*(.70+.40*own)*(.85+.3*group); hides=there; }
  if(hides<.004) discard; o=vec4(rtsEncodeScene(c*hides),hides);
}
//>
)";
    // The ring of cold plates: tracks in one plane, edge on to the star; at its inner rim the works, where the light comes together.
    static constexpr const char* kColdVertex=R"(
out vec3 vAt;
//<coldplace
void main(){ int k=gl_VertexID%6, n=gl_VertexID/6, wide=int(uMore.y)*2; float a=float(n+((k==1||k==2||k==4)?1:0))/float(wide)*6.2831853, r=(k==2||k==4||k==5)?uCold.y/cos(3.1415927/float(wide)):uCold.x*.985; vec3 p=vec3(cos(a),0.,sin(a))*r; vAt=p; gl_Position=put(p); }
//>
)";
    static constexpr const char* kCold=R"(
in vec3 vAt;
//<cold
float tracks(float x,float foot){ float f=abs(fract(x)-.5)*2.; return 1.-smoothstep(.82-foot*2.,.82+foot*2.,f)*(1.-smoothstep(.3,.8,foot)); }
void main(){
  float r=length(vAt.xz); if(r>uCold.y) discard; vec3 d=vAt-uEye.xyz; float far=length(d); d/=far; float slant=max(abs(d.y),.05), foot=far*uMore.z/slant, x=(r-uCold.x)/uForm.x, turn=atan(vAt.z,vAt.x)/6.2831853, span=(uCold.y-uCold.x)/uForm.x;
  float wide=x*34., fine=x*230., track=floor(wide), own=h1(vec2(track,uSide.w)), thread=h1(vec2(floor(fine),uSide.w+3.)), f=foot/uForm.x;
  float speed=pow(uForm.x/r,1.5), along=(turn+h1(vec2(track,7.)))*floor(420.+300.*own), plate=h1(vec2(floor(along),track)), cut=tracks(along,foot/r*90.);
  float lane=tracks(wide,f*34.), there=mix(.86,1.,lane)*mix(.94,1.,tracks(fine,f*230.)*cut); vec3 ember=vec3(1.,.27,.06)*uCold.z;
  // Dull red plates; the light that is thrown past them warms the inner tracks.
  float inside=exp(-max(x,0.)*9.); float vein=1.-smoothstep(.05,.16+f*68.,abs(fract(wide)-.5)*2.), seam=1.-tracks(fine,f*230.)*cut; vec3 c=vec3(.019,.019,.023)*(.35+1.3*own*plate+.5*thread)*(1.-.6*seam)+vec3(.05,.055,.07)*pow(1.-slant,5.)+ember*(.035+.05*plate*own)+ember*vein*.55*(.4+.6*own)/(1.+f*200.)+vec3(1.,.60,.28)*inside*inside*(.03+.16*plate*thread);
  // The works.
  float rim=1.-smoothstep(0.,.03+f*1.5,abs(x-.0)), spots=turn*180., s=abs(fract(spots)-.5)*2.; c+=vec3(1.,.70,.36)*rim*(.20+1.6*pow(1.-s,3.)*(.4+h1(vec2(floor(spots),uSide.w)))); if(x<0.) there*=rim;
  if(uHeat.x>.5) c=heatColour(mix(uHeat.z,uHeat.y,rim*.8))*(.42+.55*own*plate+.18*thread)*(1.-.5*seam)*(1.-.45*vein);
  float hides=clamp(there*.985,0.,1.); if(hides<.004) discard; o=vec4(rtsEncodeScene(c*hides),hides);
}
//>
)";
    // The light of the star spread by the lens of a camera, over all that stands before it: weaker where sheets hide the disc.
    static constexpr const char* kGlareVertex=R"(
out vec2 vOn;
//<glareplace
void main(){ int k=gl_VertexID; vec2 c=vec2((k==1||k==2||k==4)?1.:-1.,(k==2||k==4||k==5)?1.:-1.); vec3 z=normalize(uEye.xyz), x=normalize(cross(abs(z.y)<.9?vec3(0.,1.,0.):vec3(1.,0.,0.),z)), y=cross(z,x); vOn=c*1.15; gl_Position=put(x*vOn.x+y*vOn.y); }
//>
)";
    static constexpr const char* kGlare=R"(
in vec2 vOn;
//<glare
void main(){ float r=length(vOn), s=r/max(uMore.w,1.5*uMore.z*length(uEye.xyz)), end=smoothstep(1.15,.35,r), core=1.6/(1.+pow(s/1.15,4.)), near=.60/(1.+s*s*.10), wide=.06*exp(-r*3.6); vec3 tone=vec3(1.,.66,.36);
  vec3 c=vec3(1.,.90,.74)*core*uSide.x+(mix(tone,vec3(1.,.85,.62),1./(1.+s*.35))*near+tone*wide)*(.30+.70*uSide.x); if(uHeat.x>.5) c=heatColour(uHeat.w)*1.5*core*uSide.x+heatColour(uHeat.w*.3)*near*.25*uSide.x; o=vec4(rtsEncodeScene(c*end),0.); }
//>
)";
};

} // namespace genesis::world
