#pragma once
// The swarm of collectors round a star (src/StarSwarm.h), from a few bands of sheets to a Dyson sphere: poured mirrors, living leaves or sails of thread.
//
//   collectors->set(body, sun, sheet, swarm, seed);     // cover 0: nothing is left there
//   collectors->has(body)
//
// Every band of orbits is one strip round the star with the sheets drawn on it, so the price is the same for a thousand sheets and for a million millions:
// 40 strips, 20 thousand triangles, one call for the far halves and one for the near ones. The places of single sheets are drawn, not counted: up close a
// sheet of one size falls into smaller ones, down to kLeast. How much light the bands stop, where they lie and how hot they are is the model's.
// Their heat is dull red at 900 K and dark at 400: it is shown brighter than an eye would see it beside the star, as the corona is.
#include "Layer.h"
#include "../../src/StarSwarm.h"
#include <map>
#include <string>

namespace genesis::world {

class Collectors final : public Layer {
public:
    static constexpr int kBands=40, kTurns=128;      // pieces of half a round
    int turns=kTurns;                                // a phone takes fewer
    const char* name() const override { return "collectors"; }
    bool init(gfx::Device& dev) override {
        const std::string v=std::string(kPlaceGlsl)+kBlock+kVertex, f=std::string(kBlock)+kFragment;
        gfx::ShaderDesc s; s.glslVertex=v.c_str(); s.glslFragment=f.c_str(); s.uniformSlots=1; s.label="collectors"; shader_=dev.createShader(s); if (!shader_.valid()) return false;
        gfx::PipelineDesc p; p.shader=shader_; p.indexType=gfx::IndexType::None; p.cull=gfx::CullMode::None; p.blend=gfx::BlendMode::Premultiplied; p.depthWrite=false; p.label="collectors"; pipe_=dev.createPipeline(p); return pipe_.valid();
    }
    bool has(int body) const { return round_.count(body)>0; }
    /// Radius of all of it, m.
    double reach(int body) const { const auto i=round_.find(body); return i==round_.end() ? 0 : i->second.reach; }
    void set(int body, const aiverse::genesis::starswarm::Sun& sun, const aiverse::genesis::starswarm::Sheet& sheet, const aiverse::genesis::starswarm::Swarm& s, std::uint64_t seed) {
        using namespace aiverse::genesis; const auto look=starswarm::swarmLook(sun,sheet,s,seed); if (look.bands.empty()) { round_.erase(body); return; }
        Round r; r.make=int(sheet.make); r.count=std::min(int(look.bands.size()),kBands); r.heat=look.heatK;
        for (int i=0;i<r.count;++i) { const auto& b=look.bands[std::size_t(i)]; r.bands[i]=b; r.reach=std::max(r.reach,b.au*starswarm::kAu); } round_[body]=r;
    }
    void blend(gfx::Device& dev, const Frame& f) override {
        const auto it=round_.find(f.body); if (it==round_.end() || !pipe_.valid()) return; const Round& r=it->second;
        Block u{}; const auto clip=f.camera.proj(float(f.width)/float(f.height),dev.info().clipDepthZeroToOne)*f.camera.view(); std::memcpy(u.clip,clip.m,sizeof u.clip);
        const double R=r.reach; for (int i=0;i<3;++i) { u.turn[i][0]=float(f.turn[i].x); u.turn[i][1]=float(f.turn[i].y); u.turn[i][2]=float(f.turn[i].z); }
        u.eye[0]=float(f.eye.x/R); u.eye[1]=float(f.eye.y/R); u.eye[2]=float(f.eye.z/R); u.eye[3]=float(R/f.unit);
        u.more[0]=float(r.make); u.more[1]=float(turns); u.more[2]=float(2*std::tan(f.camera.fovY*.5)/f.height); u.more[3]=float(kLeast/R);
        // A body of that heat in the red, green and blue, against the red of one at 900 K.
        for (int c=0;c<3;++c) { const double um[3]={.65,.55,.45}; u.heat[c]=float(std::min(std::exp(14387.77/.65/900-14387.77/um[c]/std::max(r.heat,100.)),1.5)); } u.heat[3]=float(f.radius/R);
        for (int i=0;i<r.count;++i) { const auto& b=r.bands[i]; const double turn=b.turnDays>0 ? std::fmod(f.julianDay/b.turnDays,1.)*2*planet::kPi : 0; u.band[2*i][0]=float(b.tilt); u.band[2*i][1]=float(b.node); u.band[2*i][2]=float(b.wide); u.band[2*i][3]=float(b.cover); u.band[2*i+1][0]=float(b.au*aiverse::genesis::starswarm::kAu/R); u.band[2*i+1][1]=float(turn); u.band[2*i+1][2]=float(i*.6180339887498949-int(i*.6180339887498949)); u.band[2*i+1][3]=float(b.built); }
        dev.setPipeline(pipe_); for (int near=0;near<2;++near) { u.side[0]=float(near); u.side[1]=float(std::fmod(f.seconds,4096.)); dev.setUniforms(0,&u,sizeof u); dev.draw(std::uint32_t(r.count*turns*6)); }
    }
    void shutdown(gfx::Device& dev) override { round_.clear(); if (pipe_.valid()) dev.destroyPipeline(pipe_); if (shader_.valid()) dev.destroyShader(shader_); }
private:
    static constexpr double kLeast=200e3;           // metres of the smallest sheet that is drawn
    struct Round { int make=0, count=0; double reach=0, heat=0; aiverse::genesis::starswarm::Band bands[kBands]; };
    struct Block { float clip[16]; float turn[3][4]; float eye[4], more[4], heat[4], side[4], band[2*kBands][4]; };
    std::map<int,Round> round_; gfx::ShaderHandle shader_; gfx::PipelineHandle pipe_;

    static constexpr const char* kBlock=R"(
layout(std140) uniform U0 { mat4 uClip; vec4 uTurn[3]; vec4 uEye,uMore,uHeat,uSide; vec4 uBand[80]; };
// uEye: in the outer radius, w: that in units of the scene; uMore: make, pieces of half a round, width of a pixel at distance 1, the smallest sheet; uHeat: glow, radius of the star
)";
    static constexpr const char* kVertex=R"(
out vec3 vAt; out vec2 vOn; flat out vec4 vBand; flat out vec4 vOwn;
void main(){ int pieces=int(uMore.y), n=gl_VertexID/6, b=n/pieces, k=gl_VertexID%6; float i=float(n%pieces+((k==1||k==2||k==4)?1:0)), y=(k==2||k==4||k==5)?1.:-1.;
  vec4 B=uBand[2*b], C=uBand[2*b+1]; vec3 X=vec3(cos(B.y),0.,sin(B.y)), S=vec3(-X.z,0.,X.x), Y=S*cos(B.x)+vec3(0.,1.,0.)*sin(B.x), Z=normalize(cross(Y,X));
  // Half a round away from the eye, then the half beside it: so what is behind is drawn first.
  float to=atan(dot(uEye.xyz,Y),dot(uEye.xyz,X))+(uSide.x>.5?0.:3.1415927), a=to+(i/float(pieces)-.5)*3.1415927, v=y*B.z; vec3 p=((X*cos(a)+Y*sin(a))*cos(v)+Z*sin(v))*C.x, d=p-uEye.xyz;
  vAt=p; vOn=vec2(a-C.y,v); vBand=B; vOwn=vec4(C.x,C.z,float(b),C.w); vec3 s=vec3(dot(uTurn[0].xyz,d),dot(uTurn[1].xyz,d),dot(uTurn[2].xyz,d))*uEye.w; gl_Position=uClip*vec4(place(s),1.); }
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
  if(uMore.x<.5){      // Ranks of mirrors: plates of plates, a rib along both rims, ducts of heat between the rows; the ring grows from one end and is ragged there.
    float grown=built>=.999?1.:step(along,built+(h1(vec3(floor(vOn*180.),vOwn.z))-.5)*.05*smoothstep(0.,.02,built)); if(grown<.5) discard;
    float cell,part; steps(fx,4.5,cell,part); vec2 q=vOn/cell, q4=q*.25; vec2 f=abs(fract(q)-.5)*2., g=abs(fract(q4)-.5)*2.; float e=fx/cell*2.;
    float seam=max(smoothstep(.93-e,.93+e,max(f.x,f.y))*(1.-part),smoothstep(.95-e*.25,.95+e*.25,max(g.x,g.y))); vec2 plate=floor(q4), big=floor(q4*.25); float own=mix(h1(vec3(floor(q),vOwn.z)),h1(vec3(plate,vOwn.z)),.3+.7*part), group=h1(vec3(big,vOwn.z+9.));
    float gone=step(.93,h1(vec3(plate,vOwn.z+4.)))*step(edge,.9); hides=clamp((1.-seam*.55)*(1.-gone),0.,1.)*vBand.w/.9; float rib=smoothstep(.90,.93,edge)*(1.-smoothstep(.985,1.,edge)), duct=(1.-smoothstep(.0,.035+foot/vBand.z*1.5,abs(abs(vOn.y/vBand.z)-.45)));
    hides=max(hides,max(rib,duct*.9)); hides*=1.-smoothstep(1.-foot/vBand.z,1.,edge)*.8;
    if(outside){ float pulse=.55+.45*sin(vOn.x*90.+group*6.); c=vec3(.016,.018,.022)*(.6+.8*own)*(1.+group)+ember*(.012+.035*own*own+.03*seam)+ember*duct*(.35+.65*pulse)+vec3(.07,.065,.055)*rib+vec3(1.,.75,.5)*pow(1.-slant,4.)*.12*(.5+own); if(built<.999) c+=vec3(.7,.85,1.)*step(.90,h1(vec3(floor(q),floor(uSide.y*3.))))*smoothstep(built-.03,built,along)*1.5; }
    else { float sheen=pow(1.-slant,3.); c=mix(vec3(.30,.285,.26),vec3(.42,.42,.43),own)*vec3(1.,.93,.82)*(.18+.82*group*own)*(.16+.34*slant+1.1*sheen)*(1.-.7*seam)+vec3(1.,.93,.80)*step(.988,h1(vec3(plate,vOwn.z+floor(uSide.y*.5+own*8.))))*1.2+ember*duct*.25; }
  } else {
    float leaf=uMore.x<1.5?1.:0., crowd=soft(vOn*vec2(5.,34.)+vOwn.y*40.,1.)*.55+soft(vOn*vec2(23.,90.)+vOwn.y*70.,2.)*.45, loose=mix(.35,1.,leaf), rim=1.-smoothstep(1.-.7*loose-.03,1.,edge+(crowd-.5)*loose*.9);
    float share=clamp(vBand.w*mix(1.,smoothstep(.15,.8,crowd)*2.,loose)*rim,0.,.96); if(built<.999) share*=1.-smoothstep(built-.03,built,along); if(share<.002) discard;
    float cell,part; steps(fx,5.,cell,part); vec4 a=sheets(vOn,cell,share,fx/cell), b=sheets(vOn,cell*4.,share,fx/(cell*4.)); float there=mix(a.x,b.x,part), own=mix(a.y,b.y,step(.5,part)), r=mix(a.z,b.z,step(.5,part)), vein=mix(a.w,b.w,step(.5,part)); own=min(own,1.); r=min(r,1.);
    hides=mix(there,1.-pow(1.-share,1./max(slant,.08)),smoothstep(.45,.12,slant));
    if(leaf>.5){ float ribs=1.-smoothstep(.0,.07,abs(vein)); vec3 through=mix(vec3(.10,.30,.05),vec3(.42,.36,.06),own*own); c=outside?through*(.30+.25*ribs)*(1.-.35*r)+through*veil*1.4:mix(vec3(.05,.15,.04),vec3(.20,.22,.07),own)*(.4+.5*slant)*(1.+.4*ribs)+vec3(.9,.95,.7)*pow(1.-slant,3.)*.10; }
    else { vec3 film=.5+.5*cos(6.2832*(vec3(0.,.33,.67)+own*.35+slant*1.3)); c=outside?vec3(.012,.011,.016)+film*.018+ember*(.03+.05*own)+vec3(.12,.10,.16)*smoothstep(.80,.98,r):vec3(.10,.09,.12)*(.5+.6*own)+film*.05*(1.-slant)+vec3(1.,.93,.80)*step(.985,own)*.5;
      vec2 g=abs(fract(vOn/(vBand.z*vec2(2.,1.)))-.5)*2.; float w=foot/vBand.z, line=max(1.-smoothstep(w*.6,w*1.6+.004,1.-g.x),1.-smoothstep(w*.6,w*1.6+.004,1.-g.y))*rim*step(along,max(built,.0)+.02)*.6; c=mix(c,vec3(.22,.18,.26)+ember*.1,line*(1.-there)); hides=max(hides,line); }
  }
  if(outside) c+=vec3(1.,.86,.66)*veil*.10; if(hides<.003) discard;
  o=vec4(rtsEncodeScene(c*hides),hides);
//>
}
)";
};

} // namespace genesis::world
