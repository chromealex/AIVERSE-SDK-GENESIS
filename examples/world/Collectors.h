#pragma once
// The swarm of collectors round a star (src/StarSwarm.h), from a few bands of sheets to a Dyson sphere: poured mirrors, living leaves or sails of thread.
//
//   collectors->set(body, sun, sheet, swarm, seed);     // cover 0: nothing is left there
//   collectors->has(body)
//
// The bands lie one shell over another. Mirrors have a body: a deck between rails with a spine along it, or, where the bands cannot be joined, plates that fly in
// file; knots where joined bands cross. They write depth, so what is near hides the star and the shells behind it. The star is the only lamp: it lights the inner
// faces, less with the square of the way and less behind other bands, for its disc is wider than a band there and no shadow is whole. Outer faces get what the
// shells beyond throw back; the cold light on them is none that is there, it only shows them. Leaves and sails, and mirrors too far to have a body, are strips
// that are blended, from the farthest shell to the nearest. The places of single sheets are drawn, not counted: up close a sheet of one size falls into smaller
// ones, down to kLeast. How much light the bands stop, where they lie, if they are joined and how hot they are is the model's; how thick they are is not.
// Their heat is dull red at 900 K and dark at 400: it is shown brighter than an eye would see it beside the star, as the corona is.
#include "Layer.h"
#include "../../src/StarSwarm.h"
#include <map>
#include <string>

namespace genesis::world {

class Collectors final : public Layer {
public:
    static constexpr int kBands=40, kKnots=180, kTurns=128;      // pieces of half a round
    int turns=kTurns; bool lean=false;               // a phone: fewer pieces, bands without rails, no shadows of band on band
    const char* name() const override { return "collectors"; }
    bool init(gfx::Device& dev) override {
        const std::string v=std::string(kPlaceGlsl)+kBlock+kVertex, f=std::string(kBlock)+kFragment;
        gfx::ShaderDesc s; s.glslVertex=v.c_str(); s.glslFragment=f.c_str(); s.uniformSlots=1; s.label="collectors"; shader_=dev.createShader(s); if (!shader_.valid()) return false;
        gfx::PipelineDesc p; p.shader=shader_; p.indexType=gfx::IndexType::None; p.cull=gfx::CullMode::None; p.blend=gfx::BlendMode::Premultiplied; p.depthWrite=false; p.label="collectors"; pipe_=dev.createPipeline(p); if (!pipe_.valid()) return false;
        const std::string lit=std::string(kBlock)+(lean ? "#define LEAN\n" : "")+kLit;
        for (int i=0;i<2;++i) {
            const std::string bv=std::string(kPlaceGlsl)+kBlock+(lean ? "#define LEAN\n" : "")+(i ? kKnotVertex : kBarVertex); s={}; s.glslVertex=bv.c_str(); s.glslFragment=lit.c_str(); s.uniformSlots=1; s.label=i ? "collector knots" : "collector bands"; if (body_[i]=dev.createShader(s); !body_[i].valid()) return false;
            p={}; p.shader=body_[i]; p.indexType=gfx::IndexType::None; p.cull=gfx::CullMode::None; p.label=s.label; if (stand_[i]=dev.createPipeline(p); !stand_[i].valid()) return false;
        }
        const std::string gv=std::string(kPlaceGlsl)+kBlock+kGlareVertex, gf=std::string(kBlock)+kGlare; s={}; s.glslVertex=gv.c_str(); s.glslFragment=gf.c_str(); s.uniformSlots=1; s.label="collectors' star"; glare_=dev.createShader(s); if (!glare_.valid()) return false;
        p={}; p.shader=glare_; p.indexType=gfx::IndexType::None; p.cull=gfx::CullMode::None; p.blend=gfx::BlendMode::Premultiplied; p.depthTest=p.depthWrite=false; p.label=s.label; shine_=dev.createPipeline(p); return shine_.valid();
    }
    bool has(int body) const { return round_.count(body)>0; }
    /// Radius of all of it, m.
    double reach(int body) const { const auto i=round_.find(body); return i==round_.end() ? 0 : i->second.reach; }
    void set(int body, const aiverse::genesis::starswarm::Sun& sun, const aiverse::genesis::starswarm::Sheet& sheet, const aiverse::genesis::starswarm::Swarm& s, std::uint64_t seed, bool framed) {
        using namespace aiverse::genesis; const auto look=starswarm::swarmLook(sun,sheet,s,seed,framed); if (look.bands.empty()) { round_.erase(body); return; }
        Round r; r.make=int(sheet.make); r.count=std::min(int(look.bands.size()),kBands); r.heat=look.heatK; r.framed=framed; r.knots.assign(look.knots.begin(),look.knots.begin()+std::min<std::ptrdiff_t>(kKnots,std::ptrdiff_t(look.knots.size())));
        for (int i=0;i<r.count;++i) { const auto& b=look.bands[std::size_t(i)]; r.bands[i]=b; r.reach=std::max(r.reach,b.au*starswarm::kAu); } round_[body]=r;
    }
    void opaque(gfx::Device& dev, const Frame& f) override {
        const auto it=round_.find(f.body); if (it==round_.end() || !solid(it->second,f)) return; const Round& r=it->second; const Block u=block(r,f,dev);
        dev.setPipeline(stand_[0]); dev.setUniforms(0,&u,sizeof u); dev.draw(std::uint32_t(r.count*(r.framed ? turns*3/2*(lean ? 4 : 16) : turns*4/3*6)*6));
        if (!r.knots.empty()) { dev.setPipeline(stand_[1]); dev.setUniforms(0,&u,sizeof u); dev.draw(std::uint32_t(r.knots.size()*6*(lean ? 5 : 11)*6)); }
    }
    void blend(gfx::Device& dev, const Frame& f) override {
        const auto it=round_.find(f.body); if (it==round_.end()) return; const Round& r=it->second; Block u=block(r,f,dev);
        if (!solid(r,f)) { dev.setPipeline(pipe_); for (int near=0;near<2;++near) { u.side[0]=float(near); dev.setUniforms(0,&u,sizeof u); dev.draw(std::uint32_t(r.count*turns*6)); } }
        u.side[0]=float(seen(r,f)); dev.setPipeline(shine_); dev.setUniforms(0,&u,sizeof u); dev.draw(6);
    }
    void shutdown(gfx::Device& dev) override { round_.clear(); for (auto p:{pipe_,shine_,stand_[0],stand_[1]}) if (p.valid()) dev.destroyPipeline(p); for (auto q:{shader_,glare_,body_[0],body_[1]}) if (q.valid()) dev.destroyShader(q); }
private:
    static constexpr double kLeast=200e3;           // metres of the smallest sheet that is drawn
    struct Round { int make=0, count=0; bool framed=false; double reach=0, heat=0; aiverse::genesis::starswarm::Band bands[kBands]; std::vector<aiverse::genesis::starswarm::Knot> knots; };
    struct Block { float clip[16]; float turn[3][4]; float eye[4], more[4], heat[4], side[4], band[2*kBands][4], across[kBands][4], knot[kKnots][4]; };
    std::map<int,Round> round_; gfx::ShaderHandle shader_, glare_, body_[2]; gfx::PipelineHandle pipe_, shine_, stand_[2];

    /// Are the bands wide enough on the screen to have a body?
    static bool solid(const Round& r, const Frame& f) {
        if (r.make || !r.count) return false; const double eye=std::sqrt(f.eye.x*f.eye.x+f.eye.y*f.eye.y+f.eye.z*f.eye.z), au=aiverse::genesis::starswarm::kAu;
        return r.bands[0].wide*r.bands[0].au*au>1.3*eye*2*std::tan(f.camera.fovY*.5)/f.height;
    }
    /// What of the disc of the star the near halves of the bands leave free for the eye: the glare in a lens goes by it.
    static double seen(const Round& r, const Frame& f) {
        const double eye=std::sqrt(f.eye.x*f.eye.x+f.eye.y*f.eye.y+f.eye.z*f.eye.z); double all=1;
        for (int i=0;i<r.count;++i) { const auto& b=r.bands[i]; const double q=b.au*aiverse::genesis::starswarm::kAu; if (q>eye) continue; const double s=f.radius*(1-q/eye)/q, off=std::fabs(f.eye.x*std::sin(b.node)*std::sin(b.tilt)+f.eye.y*std::cos(b.tilt)-f.eye.z*std::cos(b.node)*std::sin(b.tilt))/eye, k=std::clamp((off-std::fabs(b.wide-s))/(2*std::min(b.wide,s)),0.,1.); all*=1-b.built*std::min(1.,b.wide/s)*(1-k*k*(3-2*k)); }
        return all;
    }
    Block block(const Round& r, const Frame& f, gfx::Device& dev) const {
        Block u{}; const auto clip=f.camera.proj(float(f.width)/float(f.height),dev.info().clipDepthZeroToOne)*f.camera.view(); std::memcpy(u.clip,clip.m,sizeof u.clip); const auto put=[](float (&o)[4], double x, double y, double z, double w) { o[0]=float(x); o[1]=float(y); o[2]=float(z); o[3]=float(w); };
        const double R=r.reach, au=aiverse::genesis::starswarm::kAu, round=2*planet::kPi; for (int i=0;i<3;++i) put(u.turn[i],f.turn[i].x,f.turn[i].y,f.turn[i].z,0);
        put(u.eye,f.eye.x/R,f.eye.y/R,f.eye.z/R,R/f.unit); put(u.more,r.make,turns,2*std::tan(f.camera.fovY*.5)/f.height,kLeast/R); put(u.side,0,std::fmod(f.seconds,4096.),r.count,r.framed);
        // A body of that heat in the red, green and blue, against the red of one at 900 K.
        for (int c=0;c<3;++c) { const double um[3]={.65,.55,.45}; u.heat[c]=float(std::min(std::exp(14387.77/.65/900-14387.77/um[c]/std::max(r.heat,100.)),1.5)); } u.heat[3]=float(f.radius/R);
        for (int i=0;i<r.count;++i) {
            const auto& b=r.bands[i]; const double turn=b.turnDays>0 ? std::fmod(f.julianDay/b.turnDays,1.)*round : 0, own=i*.6180339887498949; put(u.band[2*i],b.tilt,b.node,b.wide,b.cover);
            put(u.band[2*i+1],b.au*au/R,r.framed ? b.phase : turn,r.framed ? b.phase/-round-std::floor(b.phase/-round) : own-int(own),b.built); put(u.across[i],std::sin(b.node)*std::sin(b.tilt),std::cos(b.tilt),-std::cos(b.node)*std::sin(b.tilt),b.built);
        }
        for (std::size_t i=0;i<r.knots.size();++i) { const auto& k=r.knots[i]; const double far=k.au*au/R; put(u.knot[i],k.x*far,k.y*far,k.z*far,k.a); } return u;
    }

    static constexpr const char* kBlock=R"(
layout(std140) uniform U0 { mat4 uClip; vec4 uTurn[3]; vec4 uEye,uMore,uHeat,uSide; vec4 uBand[80],uAcross[40],uKnot[180]; };
// uEye: in the outer radius, w: that in units of the scene; uMore: make, pieces of half a round, width of a pixel at distance 1, the smallest sheet; uHeat: glow, radius of the star; uSide: the near half, seconds, how many bands, joined
// uBand: tilt, node, half of the width, cover; radius, angle, a number of its own, built. uAcross: square to the band, built; uKnot: its place, one of its bands
)";
    static constexpr const char* kVertex=R"(
out vec3 vAt; out vec2 vOn; flat out vec4 vBand; flat out vec4 vOwn;
void main(){ int pieces=int(uMore.y), n=gl_VertexID/6, b=n/pieces, k=gl_VertexID%6; if(uSide.x<.5) b=int(uSide.z)-1-b;      // the farthest shell first
  float i=float(n%pieces+((k==1||k==2||k==4)?1:0)), y=(k==2||k==4||k==5)?1.:-1.;
  vec4 B=uBand[2*b], C=uBand[2*b+1]; vec3 X=vec3(cos(B.y),0.,sin(B.y)), S=vec3(-X.z,0.,X.x), Y=S*cos(B.x)+vec3(0.,1.,0.)*sin(B.x), Z=normalize(cross(Y,X));
  // Half a round away from the eye, then the half beside it: so what is behind is drawn first.
  float to=atan(dot(uEye.xyz,Y),dot(uEye.xyz,X))+(uSide.x>.5?0.:3.1415927), a=to+(i/float(pieces)-.5)*3.1415927, v=y*B.z; vec3 p=((X*cos(a)+Y*sin(a))*cos(v)+Z*sin(v))*C.x, d=p-uEye.xyz;
  vAt=p; vOn=vec2(a-(uSide.w>.5?0.:C.y),v); vBand=B; vOwn=vec4(C.x,C.z,float(b),C.w); vec3 s=vec3(dot(uTurn[0].xyz,d),dot(uTurn[1].xyz,d),dot(uTurn[2].xyz,d))*uEye.w; gl_Position=uClip*vec4(place(s),1.); }
)";
    static constexpr const char* kFragment=R"(
in vec3 vAt; in vec2 vOn; flat in vec4 vBand; flat in vec4 vOwn; layout(location=0) out vec4 o;
//<collectors
float h1(vec3 p){ p=fract(p*vec3(.1031,.1030,.0973)); p+=dot(p,p.yzx+33.33); return fract((p.x+p.y)*p.z); }
float soft(vec2 p,float n){ vec2 i=floor(p), f=fract(p); f=f*f*(3.-2.*f); return mix(mix(h1(vec3(i,n)),h1(vec3(i+vec2(1.,0.),n)),f.x),mix(h1(vec3(i+vec2(0.,1.),n)),h1(vec3(i+1.,n)),f.x),f.y); }
// The size of things that a few pixels hold: `whole` of steps by four over the smallest, `part` of the way to the next.
void steps(float foot,float pixels,out float cell,out float part){ float level=max(log2(foot*pixels/uMore.w)*.5,0.), whole=floor(level); part=smoothstep(.5,1.,level-whole); cell=uMore.w*exp2(2.*whole); }
// Leaves and sails of one size, `cell` radians apart. x: is there one, y: a number of its own, z: distance from its middle, 1 at the rim, w: along its rib. foot: a pixel in cells.
vec4 sheets(vec2 on,float cell,float share,float foot){ vec2 q=on/cell, i, f; float n=vOwn.z*17.+uMore.x, e=foot*1.6;
  if(uMore.x>1.5){ i=floor(q); f=fract(q)-.5; vec2 a=abs(f)*2.; float r=max(a.x,a.y)+.28*a.x*a.y-.10; float k=h1(vec3(i,n)); return vec4(step(k,share*1.2)*(1.-smoothstep(.84-e,.84+e,r)),k/max(share*1.2,1e-3),r/.84,f.x+f.y); }
  float odd=mod(floor(q.y/.866),2.); i=vec2(floor(q.x+odd*.5),floor(q.y/.866)); f=vec2(fract(q.x+odd*.5)-.5,(fract(q.y/.866)-.5)*.866); f+=(vec2(h1(vec3(i,n+5.)),h1(vec3(i,n+6.)))-.5)*.16;
  float t=h1(vec3(i,n+3.))*6.2832; f=mat2(cos(t),-sin(t),sin(t),cos(t))*f; float r=length(vec2(f.x,f.y*(1.7+2.2*abs(f.x))))/.46, k=h1(vec3(i,n)); return vec4(step(k,share/.36)*(1.-smoothstep(1.-e*2.,1.+e*2.,r)),k*.36/max(share,1e-3),r,f.y); }
void main(){
  float edge=abs(vOn.y)/vBand.z; vec3 d=vAt-uEye.xyz; float far=length(d); d/=far; vec3 up=normalize(vAt); float slant=abs(dot(d,up)); bool outside=dot(d,up)<0.;
  float foot=far*uMore.z/vOwn.x, fx=foot/max(slant,.1), built=vOwn.w, along=fract(vOn.x/6.2831853+vOwn.y); vec3 ember=uHeat.r*vec3(1.,.30+uHeat.g,.05+uHeat.b), c; float hides;
  // How near the star stands to the line of sight: its light creeps round the sheets.
  float beside=max(dot(d,-normalize(uEye.xyz)),0.), veil=pow(beside,60.)*.5+pow(beside,900.);
  if(uMore.x<.5){      // Mirrors too far to have a body: bright within, dark without; the ring grows from one end.
    if(built<.999&&along>built) discard; hides=vBand.w/.9*(1.-smoothstep(1.-foot/vBand.z,1.,edge)*.8); float near=uBand[1].x/vOwn.x; c=outside?vec3(.030,.032,.042)+ember*.03*near:(uSide.w>.5?vec3(1.,.47,.15):vec3(1.,.76,.48))*near*near*.45;
  } else {
    float leaf=uMore.x<1.5?1.:0., crowd=soft(vOn*vec2(5.,34.)+vOwn.y*40.,1.)*.55+soft(vOn*vec2(23.,90.)+vOwn.y*70.,2.)*.45, loose=mix(.35,1.,leaf), rim=1.-smoothstep(1.-.7*loose-.03,1.,edge+(crowd-.5)*loose*.9);
    float share=clamp(vBand.w*mix(1.,smoothstep(.15,.8,crowd)*2.,loose)*rim,0.,.96); if(built<.999) share*=1.-smoothstep(built-.03,built,along); if(share<.002) discard;
    float cell,part; steps(fx,5.,cell,part); vec4 a=sheets(vOn,cell,share,fx/cell), b=sheets(vOn,cell*4.,share,fx/(cell*4.)); float there=mix(a.x,b.x,part), own=mix(a.y,b.y,step(.5,part)), r=mix(a.z,b.z,step(.5,part)), vein=mix(a.w,b.w,step(.5,part)); own=min(own,1.); r=min(r,1.);
    hides=mix(there,1.-pow(1.-share,1./max(slant,.08)),smoothstep(.45,.12,slant));
    if(leaf>.5){ float ribs=1.-smoothstep(.0,.07,abs(vein)); vec3 through=mix(vec3(.10,.30,.05),vec3(.42,.36,.06),own*own); c=outside?through*(.30+.25*ribs)*(1.-.35*r)+through*veil*1.4:mix(vec3(.05,.15,.04),vec3(.20,.22,.07),own)*(.4+.5*slant)*(1.+.4*ribs)+vec3(.9,.95,.7)*pow(1.-slant,3.)*.10; }
    else { vec3 film=.5+.5*cos(6.2832*(vec3(0.,.33,.67)+own*.35+slant*1.3)); c=outside?vec3(.012,.011,.016)+film*.018+ember*(.03+.05*own)+vec3(.12,.10,.16)*smoothstep(.80,.98,r):vec3(.10,.09,.12)*(.5+.6*own)+film*.05*(1.-slant)+vec3(1.,.93,.80)*step(.985,own)*.5;
      vec2 g=abs(fract(vOn/(vBand.z*vec2(2.,1.)))-.5)*2.; float w=foot/vBand.z, line=max(1.-smoothstep(w*.6,w*1.6+.004,1.-g.x),1.-smoothstep(w*.6,w*1.6+.004,1.-g.y))*rim*step(along,max(built,.0)+.02)*.6; c=mix(c,vec3(.22,.18,.26)+ember*.1,line*(1.-there)); hides=max(hides,line); }
  }
  if(outside&&uMore.x>.5) c+=vec3(1.,.86,.66)*veil*.10; if(hides<.003) discard;
  o=vec4(rtsEncodeScene(c*hides),hides);
//>
}
)";
    // Flat to every vertex: vBand: half of the width, radius, a number of its own, built. vKind: 0 outer deck, 1 inner deck, 2 a side, 3 a rail, 4 the spine, 5 a knot.
    static constexpr const char* kBarVertex=R"(
out vec3 vAt,vN; out vec2 vOn; flat out vec4 vBand; flat out float vKind;
//<bars
#ifdef LEAN
const int kFaces=4; const vec2 kSide[5]=vec2[5](vec2(-1.,1.),vec2(1.,1.),vec2(1.,-1.),vec2(-1.,-1.),vec2(-1.,1.)); const float kKind[4]=float[4](0.,2.,1.,2.);
#else
const int kFaces=16; const vec2 kSide[17]=vec2[17](vec2(-1.,1.),vec2(-.80,1.),vec2(-.75,.5),vec2(-.17,.5),vec2(-.11,1.15),vec2(.11,1.15),vec2(.17,.5),vec2(.75,.5),vec2(.80,1.),vec2(1.,1.),vec2(1.,-1.),vec2(.80,-1.),vec2(.75,-.5),vec2(-.75,-.5),vec2(-.80,-1.),vec2(-1.,-1.),vec2(-1.,1.));
const float kKind[16]=float[16](3.,3.,0.,4.,4.,4.,0.,3.,3.,2.,3.,3.,1.,3.,3.,2.);
#endif
const float kThick=.20;      // half of it, of half of the width
float h1(float p){ p=fract(p*.1031); p*=p+33.33; p*=p+p; return fract(p); }
void main(){ int k=gl_VertexID%6, n=gl_VertexID/6; bool framed=uSide.w>.5; int faces=framed?kFaces:6, pieces=framed?int(uMore.y)*3/2:int(uMore.y)*4/3, face=n%faces, i=(n/faces)%pieces, b=n/faces/pieces; float e=(k==1||k==2||k==4)?1.:0., g=(k==2||k==4||k==5)?1.:0.;
  vec4 B=uBand[2*b], C=uBand[2*b+1]; vec3 X=vec3(cos(B.y),0.,sin(B.y)), S=vec3(-X.z,0.,X.x), Y=S*cos(B.x)+vec3(0.,1.,0.)*sin(B.x), Z=uAcross[b].xyz, p; float w=B.z*C.x, half1=w*kThick; vBand=vec4(B.z,C.x,C.z*97.,C.w);
  if(framed){ float part=min((float(i)+e)/float(pieces),C.w), a=C.y+part*6.2831853; vec3 up=X*cos(a)+Y*sin(a); vec2 q0=kSide[face], q1=kSide[face+1], q=mix(q0,q1,g), t=q1-q0; p=up*(C.x+q.y*half1)+Z*q.x*w; vN=normalize(up*t.x*w-Z*t.y*half1); vOn=vec2(a/B.z,q.x); vKind=kKind[face]; if(face>15) vKind=2.; }
  else {      // One plate of the file: flat, a little out of line, each looks at an engine of its own.
    float own=h1(float(i)+vBand.z*7.), a=C.y+(float(i)+.5)*6.2831853/float(pieces), l=3.0/float(pieces)*C.x; vec3 up=X*cos(a)+Y*sin(a), T=Y*cos(a)-X*sin(a), W=Z; float lean=(own-.5)*.30, tip=(h1(own*911.)-.5)*.22;
    vec3 u2=normalize(up+T*lean+W*tip); T=normalize(T-u2*dot(T,u2)); W=cross(u2,T); vec2 c=vec2(e,g)*2.-1.; vec3 o=up*C.x*(1.+(own-.5)*.006); float th=half1*.45;
    if(face<2){ float s=face==0?1.:-1.; p=o+T*c.x*l*.90+W*c.y*w+u2*s*th; vN=u2*s; vKind=float(face); } else if(face<4){ float s=face==2?1.:-1.; p=o+T*c.x*l*.90+W*s*w+u2*c.y*th; vN=W*s; vKind=2.; } else { float s=face==4?1.:-1.; p=o+T*s*l*.90+W*c.x*w+u2*c.y*th; vN=T*s; vKind=2.; }
    vOn=vec2(c.x,c.y); vBand.z+=float(i)*3.17; if(float(i)/float(pieces)>=C.w) p=o; }
  vAt=p; vec3 d=p-uEye.xyz; vec3 s=vec3(dot(uTurn[0].xyz,d),dot(uTurn[1].xyz,d),dot(uTurn[2].xyz,d))*uEye.w; gl_Position=uClip*vec4(place(s),1.); }
//>
)";
    static constexpr const char* kKnotVertex=R"(
out vec3 vAt,vN; out vec2 vOn; flat out vec4 vBand; flat out float vKind;
//<knots
#ifdef LEAN
const int kRings=5; const vec2 kCut[6]=vec2[6](vec2(0.,1.2),vec2(.55,1.4),vec2(1.,1.2),vec2(1.,-1.2),vec2(.55,-1.3),vec2(0.,-1.));
#else
const int kRings=11; const vec2 kCut[12]=vec2[12](vec2(0.,1.22),vec2(.24,1.22),vec2(.28,1.75),vec2(.50,1.75),vec2(.57,1.25),vec2(.79,1.25),vec2(.86,1.55),vec2(1.,1.4),vec2(1.,-1.25),vec2(.82,-1.4),vec2(.5,-1.),vec2(0.,-1.));
#endif
void main(){ int k=gl_VertexID%6, n=gl_VertexID/6, ring=n%kRings, side=(n/kRings)%6, id=n/kRings/6; float e=(k==1||k==2||k==4)?1.:0., g=(k==2||k==4||k==5)?1.:0.; vec4 K=uKnot[id]; int b=int(K.w+.5); vec4 B=uBand[2*b]; float far=length(K.xyz); vec3 up=K.xyz/far, W=uAcross[b].xyz, T=cross(W,up); float w=B.z*far;
  vec2 q=mix(kCut[ring],kCut[ring+1],g), t=kCut[ring+1]-kCut[ring]; t.x*=2.25*w*.866; t.y*=w*.20; float a=(float(side)+e)*1.0471976, m=(float(side)+.5)*1.0471976; vec3 r=T*cos(a)+W*sin(a), f=T*cos(m)+W*sin(m), p=K.xyz+r*q.x*2.25*w+up*q.y*w*.20;
  vAt=p; vN=normalize(up*t.x-f*t.y); vOn=vec2(cos(a),sin(a))*q.x*2.25; vBand=vec4(B.z,far,float(id)*13.7,1.); vKind=5.+float(ring)*.01+(q.y<0.&&t.y>=0.?.5:0.);
  vec3 d=p-uEye.xyz; vec3 s=vec3(dot(uTurn[0].xyz,d),dot(uTurn[1].xyz,d),dot(uTurn[2].xyz,d))*uEye.w; gl_Position=uClip*vec4(place(s),1.); }
//>
)";
    static constexpr const char* kLit=R"(
in vec3 vAt,vN; in vec2 vOn; flat in vec4 vBand; flat in float vKind; layout(location=0) out vec4 o;
//<lit
float h1(vec2 p){ vec3 q=fract(vec3(p.xyx)*.1031); q+=dot(q,q.yzx+33.33); return fract((q.x+q.y)*q.z); }
// Plates of one size on a deck. x: a number of the plate, y: how near its rim, z: is the pixel on the side of the rim that light catches. wide: a pixel, in plates.
vec3 plates(vec2 q,float n,float wide){ float row=floor(q.y); q.x+=h1(vec2(row,n))*7.; float len=1.+floor(h1(vec2(floor(q.x/3.),row+n*3.))*3.); vec2 c=vec2(q.x/len,q.y), i=floor(c), f=c-i; vec2 a=min(f,1.-f)*vec2(len,1.); float near=min(a.x,a.y), fade=1.-smoothstep(.12,.5,wide); return vec3(mix(.5,h1(i+n*17.),fade),(1.-smoothstep(.05,.07+wide*1.5,near))*fade,step(f.y,.5)*fade); }
// What of the disc of the star the bands between leave free.
float free(vec3 p,float r){
#ifdef LEAN
  return 1.;
#else
  vec3 up=p/r; float s=uHeat.w/r, all=1.; for(int i=0;i<int(uSide.z);++i){ float q=uBand[2*i+1].x; if(q>r*.985) continue; float part=(r-q)/q, w=uBand[2*i].z/part, off=abs(dot(up,uAcross[i].xyz))/part; all*=1.-uAcross[i].w*min(1.2*w/(s+w*.5),1.)*(1.-smoothstep(s*.4,s+w,off)); } return all;
#endif
}
void main(){
  vec3 d=vAt-uEye.xyz; float far=length(d); d/=far; float r=length(vAt); vec3 up=vAt/r, n=normalize(vN); if(dot(n,d)>0.) n=-n; bool iron=uSide.w>.5; float w=vBand.x*vBand.y, foot=far*uMore.z/w/max(abs(dot(n,d)),.15);      // foot: a pixel in half widths
  float least=uBand[1].x, near=least/r, light=near*near, faces=dot(n,-up), warm=pow(near,6.); vec3 ember=uHeat.r*vec3(1.,.30+uHeat.g,.05+uHeat.b)*warm;
  if(!iron&&vKind<1.5){ vec2 a=abs(vOn); if(a.x+a.y>1.62) discard; }      // the corners of a plate are cut
  vec3 lamp=iron?vec3(1.,.47,.15):vec3(1.,.76,.48), cold=iron?vec3(.62,.70,.95):vec3(.55,.72,.85);
  bool knot=vKind>4.5, inner=faces>.35, outer=faces<-.35; float number=vBand.z, deck=vKind<1.5||(vKind>3.5&&!knot)?1.:0.;
  // Decks of iron: sections with a frame between them, in them hatches and boxes in rows. A knot: the same in the six wedges of its cap. A plate of glass: a rim and ribs to a hub on its back.
  vec2 q=vOn; float hub=0.; if(knot){ float a=atan(q.y,q.x), wedge=floor(a/1.0471976), m=(wedge+.5)*1.0471976; hub=dot(q,vec2(cos(m),sin(m)))/1.9486; q=vec2(dot(q,vec2(-sin(m),cos(m)))*1.6+wedge*9.,hub*2.6); number+=wedge; }
  vec3 big=plates(q*vec2(1.1,1.7),number,foot*1.7), small=plates(q*vec2(6.,5.),number+3.,foot*6.), tiny=plates(q*vec2(23.,19.),number+5.,foot*23.);
  float part=fract(q.x/5.), frame=knot||!iron?0.:(1.-smoothstep(.035,.045+foot*.2,min(part,1.-part))), own=h1(vec2(floor(q.x/5.),number));
  if(!iron){ vec2 g=abs(vOn); float rib=min(min(g.x,g.y),abs(g.x-g.y)*.7), rim=max(max(g.x,g.y),(g.x+g.y)*.64); frame=max(1.-smoothstep(.025,.05+foot,rib),smoothstep(.90-foot,.93,rim)); frame=max(frame,1.-smoothstep(.20,.23+foot,length(vOn))); own=h1(vec2(number,3.)); }
  float rough=(.5+.5*own)*(.35+1.1*big.x*(.4+small.x)+.35*tiny.x*small.x), seam=clamp(big.y*.7+small.y*.6+tiny.y*.35*step(.5,small.x),0.,.92), lip=(big.y*big.z*.8+small.y*small.z+frame*.5)*.5; vec3 c;
  float open=faces>-.3?free(vAt,r):0.;
  // The star on what looks at it; a side sees half of its disc.
  float lit=light*open*max(faces*.96+.04,.10*step(-.5,faces)); vec3 back=lamp*light*.05;
  if(inner){      // The working face: mirrors in ranks, bright rails, a dark groove along them.
    float rail=(!knot&&vKind>2.5)?1.:0., glass=1.-rail; vec3 h=reflect(d,n); float sheen=pow(max(dot(h,-up),0.),24.); float groove=knot||!iron?0.:(1.-smoothstep(.02,.05+foot,abs(abs(vOn.y)-.70)))*glass;
    c=lamp*lit*(iron?mix(.30,1.10,rail):.55)*mix(1.,iron?.45+.75*rough:.35+1.*own,glass)*(1.-.7*seam*glass)*(1.-.65*frame*deck*(iron?1.:0.))*(iron?vec3(1.):mix(vec3(.75,.95,1.25),vec3(1.12,.98,.82),big.x))*(1.-.85*groove)+lamp*lit*sheen*1.5; c+=vec3(1.,.93,.80)*lit*1.6*step(.955,small.x)*glass*(1.-smoothstep(.1,.5,foot*9.)); c+=ember*(.10+.5*groove);
  } else {
    float sky=pow(1.-max(dot(n,-d),0.),4.), facing=.35+.65*max(dot(n,-d),0.); c=(iron?vec3(.021,.023,.031):vec3(.011,.019,.027))*rough*rough*1.6*facing*(1.-.8*seam)*(vKind>2.5&&!knot?1.7:1.);
    c+=(iron?vec3(.030,.033,.046):vec3(.013,.019,.025))*frame*deck*facing+cold*(.12*sky+.075*lip*facing);
    c+=back*rough*.35*(1.-seam*.6)*step(r,.97)+lamp*lit*.9;       // what the shells beyond throw back, and the star along a side
    if(outer&&!knot){ float lamps=step(.955,h1(floor(q*vec2(30.,30.))+number))*step(.45,small.x)*(1.-smoothstep(.25,.9,foot*30.)); c+=vec3(1.,.72,.38)*lamps*.55;
      if(iron){ float along=abs(abs(vOn.y)-.46), duct=(1.-smoothstep(.006,.012+foot,along))*step(.35,own)*(1.-frame); c+=vec3(1.,.34,.07)*duct*min(.012/(.012+foot)*2.,1.)*(.16+.9*uHeat.r*warm); } }
  }
  if(knot){ float ring=floor(fract(vKind)*2.)>0.?0.:fract(vKind)*100.; if(outer&&ring<.5) c=vec3(1.,.42,.12)*mix(.75,.25,clamp(hub/.24,0.,1.)); else if(outer) c=c*1.3+vec3(.030,.033,.045)*(1.-smoothstep(.0,.03+foot*.3,min(abs(hub-.96),abs(hub-.54)))); }
  o=vec4(rtsEncodeScene(c),1.);
}
//>
)";
    // The light of the star spread by the lens of a camera, over all that stands before it: weaker with every band across the disc.
    static constexpr const char* kGlareVertex=R"(
out vec2 vOn;
//<glareplace
void main(){ int k=gl_VertexID; vec2 c=vec2((k==1||k==2||k==4)?1.:-1.,(k==2||k==4||k==5)?1.:-1.); vec3 z=normalize(uEye.xyz), x=normalize(cross(abs(z.y)<.9?vec3(0.,1.,0.):vec3(1.,0.,0.),z)), y=cross(z,x); vOn=c*1.15; vec3 d=x*vOn.x+y*vOn.y-uEye.xyz;
  vec3 s=vec3(dot(uTurn[0].xyz,d),dot(uTurn[1].xyz,d),dot(uTurn[2].xyz,d))*uEye.w; gl_Position=uClip*vec4(place(s),1.); }
//>
)";
    static constexpr const char* kGlare=R"(
in vec2 vOn; layout(location=0) out vec4 o;
//<glare
void main(){ float r=length(vOn), s=r/max(uHeat.w,1.5*uMore.z*length(uEye.xyz)), end=smoothstep(1.15,.35,r), core=1.6/(1.+pow(s/1.15,4.)), near=.60/(1.+s*s*.10), wide=.075*exp(-r*3.6); vec3 tone=uSide.w>.5?vec3(1.,.50,.17):vec3(1.,.66,.36);
  vec3 c=vec3(1.,.90,.74)*core*uSide.x+(mix(tone,vec3(1.,.85,.62),1./(1.+s*.35))*near+tone*wide)*(.30+.70*uSide.x); o=vec4(rtsEncodeScene(c*end),0.); }
//>
)";
};

} // namespace genesis::world
