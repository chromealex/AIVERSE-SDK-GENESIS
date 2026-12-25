#pragma once
// The picture of a place under the ground of an own planet (GrottoForm.h, Grotto.h): one mesh with the light of the day and of living things at its corners; the beam of the star through
// the hole is worked out for every dot and along every look; the lake shows the hall drawn a second time upside down; ice lets the day through; under water red dies first.
//
//   layer.init(dev, phone);  layer.give(dev, bytes, size) what Worker.cpp made (grotto::pack);  each frame inside: layer.prepare(way, look, frame, day, black);  in the main pass: layer.draw(dev, bind);
#include "Grotto.h"
#include "Layer.h"
#include "Volume.h"
#include "engine/render/Shaders.h"

namespace genesis::world {

/// Colours the planet gives a place, linear: bare rock and earth, leaves, and the two lights of its living things.
struct GrottoLook {
    float rock[3]{.17f,.155f,.14f}, soil[3]{.24f,.18f,.12f}, leaf[3]{.07f,.16f,.035f}, one[3]{.05f,.75f,.85f}, two[3]{.55f,.25f,1.f}; bool alive=true;
    void leafy(bool life) { alive=life; }
    /// The lights differ from planet to planet; both stay in what living things on the Earth can do, from violet to green, and orange as fireflies.
    void lights(std::uint32_t seed, int kind) {
        if (kind==grotto::Crystal) { static constexpr float g[][3]{{.42f,.12f,1.f},{.08f,.55f,1.f},{1.f,.20f,.50f},{1.f,.50f,.10f},{.06f,.90f,.62f}}; const auto a=std::size_t(grotto::dice(seed,917)*4.99f), b=(a+1+std::size_t(grotto::dice(seed,918)*3.99f))%5; std::copy_n(g[a],3,one); std::copy_n(g[b],3,two); return; }      // gems
        static constexpr float k[][3]{{.04f,.55f,1.f},{.05f,.95f,.62f},{.55f,.22f,1.f},{.32f,1.f,.22f},{1.f,.52f,.14f},{1.f,.24f,.55f}}; static constexpr int pairs[][2]{{0,2},{1,0},{0,5},{1,2},{3,0},{0,4},{2,1}}; const auto& p=pairs[std::size_t(grotto::dice(seed,911)*6.99f)];
        std::copy_n(k[p[0]],3,one); std::copy_n(k[p[1]],3,two);
    }
};

class GrottoLayer {
public:
    /// step of the net the worker is asked for, metres; how much grows there
    static float step(bool phone) { return phone ? .72f : .5f; }
    static float rich(bool phone) { return phone ? .45f : 1; }
    bool init(gfx::Device& dev, int kind, bool phone=false) {
        kind_=kind; phone_=phone; const std::string head=std::string(AIVERSE_GLSL_FRAME)+kPlaceGlsl+kBlock+"#define KIND "+std::to_string(kind)+"\n"+(phone ? "#define WALK 7\n#define LEAN 1\n" : "#define WALK 16\n#define LEAN 0\n")+kCommon; gfx::ShaderDesc d; d.uniformSlots=2; d.textureSlots=0; const auto make=[&](gfx::ShaderHandle& s, const std::string& v, const std::string& f, const char* name) { d.glslVertex=v.c_str(); d.glslFragment=f.c_str(); d.label=name; s=dev.createShader(d); return s.valid(); };
        if (!make(hall_,head+kHallVs,head+kHallFs,"grotto") || !make(water_,head+kWaterVs,head+kWaterFs,"grotto, lake") || !make(thread_,head+kThreadVs,head+kThreadFs,"grotto, threads") || !make(mote_,head+kMoteVs,head+kMoteFs,"grotto, motes") || !make(dusk_,kDuskVs,std::string(kBlock)+kDuskFs,"grotto, dusk")) return lost(dev);
        gfx::PipelineDesc p; p.shader=hall_; p.stride=sizeof(grotto::Point); p.indexType=gfx::IndexType::UInt32; p.cull=gfx::CullMode::None; p.label="grotto"; p.attrCount=5; p.attrs[0]={0,gfx::VertexFormat::Float3,0}; for (std::uint32_t i=1;i<5;++i) p.attrs[i]={i,i==1 ? gfx::VertexFormat::UByte4 : gfx::VertexFormat::UByte4N,8+4*i}; hallPipe_=dev.createPipeline(p);
        gfx::PipelineDesc q; q.shader=thread_; q.stride=sizeof(Corner); q.indexType=gfx::IndexType::UInt32; q.cull=gfx::CullMode::None; q.blend=gfx::BlendMode::Premultiplied; q.depthWrite=false; q.label="grotto, threads"; q.attrCount=2; q.attrs[0]={0,gfx::VertexFormat::Float4,0}; q.attrs[1]={1,gfx::VertexFormat::Float4,16}; threadPipe_=dev.createPipeline(q); q.shader=mote_; q.label="grotto, motes"; motePipe_=dev.createPipeline(q);
        gfx::PipelineDesc w; w.shader=water_; w.indexType=gfx::IndexType::UInt16; w.cull=gfx::CullMode::None; w.blend=gfx::BlendMode::Premultiplied; w.depthWrite=false; w.label="grotto, lake"; waterPipe_=dev.createPipeline(w); w.shader=dusk_; w.depthTest=false; w.label="grotto, dusk"; duskPipe_=dev.createPipeline(w);
        const std::uint16_t quad[]{0,1,2,2,1,3}; gfx::BufferDesc i; i.type=gfx::BufferType::Index; i.size=sizeof quad; i.data=quad; i.label="grotto, quad"; quad_=dev.createBuffer(i);
        return hallPipe_.valid() && waterPipe_.valid() && threadPipe_.valid() && motePipe_.valid() && duskPipe_.valid() ? true : lost(dev);
    }
    int kind() const { return kind_; }
    const std::string& error() const { return error_; }
    bool give(gfx::Device& dev, const std::uint8_t* bytes, std::size_t size) {
        grotto::Place c; if (!grotto::unpack(bytes,size,c) || c.index.empty() || c.spec.kind!=kind_) return false; empty(dev); gfx::BufferDesc b; bytes_=0; const auto put=[&](gfx::BufferHandle& to, gfx::BufferType type, const void* data, std::size_t n) { b.type=type; b.size=n; b.data=data; b.label="grotto"; to=dev.createBuffer(b); bytes_+=n; };
        put(points_,gfx::BufferType::Vertex,c.points.data(),c.points.size()*sizeof(grotto::Point)); put(index_,gfx::BufferType::Index,c.index.data(),c.index.size()*4); corners_=std::uint32_t(c.index.size()); spec_=c.spec;
        std::vector<Corner> t; std::vector<std::uint32_t> i; for (const auto& q:c.threads) { const auto base=std::uint32_t(t.size()); for (int k=0;k<4;++k) t.push_back({{q.a.x,q.a.y,q.a.z-(k>>1)*q.tall,(k&1) ? q.wide : -q.wide},{float(k>>1),q.tall,q.seed,0}}); for (const std::uint32_t j:{0u,1u,2u,2u,1u,3u}) i.push_back(base+j); }
        if (!i.empty()) { put(lines_,gfx::BufferType::Vertex,t.data(),t.size()*sizeof(Corner)); put(lineIndex_,gfx::BufferType::Index,i.data(),i.size()*4); } strands_=std::uint32_t(i.size()); t.clear(); i.clear();
        for (const auto& q:c.motes) { const auto base=std::uint32_t(t.size()); const float r=grotto::dice(base,5), s=grotto::dice(base,6); for (int k=0;k<4;++k) t.push_back({{q.x,q.y,q.z,r},{(k&1)*2.f-1,(k>>1)*2.f-1,s,0}}); for (const std::uint32_t j:{0u,1u,2u,2u,1u,3u}) i.push_back(base+j); }
        if (!i.empty()) { put(dust_,gfx::BufferType::Vertex,t.data(),t.size()*sizeof(Corner)); put(dustIndex_,gfx::BufferType::Index,i.data(),i.size()*4); } specks_=std::uint32_t(i.size()); return true;
    }
    /// Is this very place at hand?
    bool ready(const grotto::Spec& s) const { return points_.valid() && spec_.seed==s.seed && spec_.code()==s.code(); }
    std::size_t bytes() const { return bytes_; }
    std::size_t triangles() const { return corners_/3; }

    /// day: colour and strength of the star over the hole, 1: a clear noon; black: 0..1, how much of the picture is dark.
    void prepare(const grotto::Way& w, const GrottoLook& look, const Frame& f, float3 day, double black) {
        const auto t=w.axes(); const auto& form=w.field(); Block& u=u_; u.right=world::pack(t.right,f.seconds>0 ? std::fmod(f.seconds,3600) : 0); u.up=world::pack(t.up,2*std::tan(f.camera.fovY*.5)/f.height); u.back=world::pack(t.back,black); const double night=1-std::min(double(day.x+day.y+day.z)/1.2,1.); u.eye=world::pack(w.eye(),.05+.10*night); u.day={day.x,day.y,day.z,0}; u.misc={0,form.roof(),form.top(),form.lakeReach()};
        const auto s=form.sun(); u.sun={s.x,s.y,s.z,0}; const auto l=form.lake(); u.lake={l.x,l.y,0,0}; const auto c=[](const float* q) { return float4{q[0],q[1],q[2],0}; }; u.rock=c(look.rock); u.soil=c(look.soil); u.leaf=c(look.leaf); u.leaf.w=look.alive ? 1.f : 0.f; u.one=c(look.one); u.two=c(look.two);
        for (std::size_t i=0;i<3;++i) { const auto& h=form.holes(); u.holes[i]=i<h.size() ? float4{h[i].x,h[i].y,h[i].r,h[i].phase} : float4{0,0,-1,0}; }
    }
    void shade(double black) { u_.back.w=float(black); }
    void drawShade(gfx::Device& dev) { if (u_.back.w<=.001f) return; dev.setPipeline(duskPipe_); dev.setUniforms(0,&u_,sizeof u_); dev.setIndexBuffer(quad_); dev.drawIndexed(6); }
    void draw(gfx::Device& dev, const std::function<void()>& bind) {
        if (!points_.valid()) return; const auto part=[&](gfx::PipelineHandle p, float down, gfx::BufferHandle v, gfx::BufferHandle i, std::uint32_t n) { if (!n) return; dev.setPipeline(p); bind(); u_.misc.x=down; dev.setUniforms(0,&u_,sizeof u_); if (v.valid()) dev.setVertexBuffer(v); dev.setIndexBuffer(i); dev.drawIndexed(n); };
        part(hallPipe_,0,points_,index_,corners_); const double far=std::hypot(u_.eye.x-u_.lake.x,u_.eye.y-u_.lake.y); if (kind_!=grotto::Deep && far<u_.misc.w+34) { part(hallPipe_,1,points_,index_,corners_); part(threadPipe_,1,lines_,lineIndex_,strands_); part(waterPipe_,0,{},quad_,6); }
        part(threadPipe_,0,lines_,lineIndex_,strands_); part(motePipe_,0,dust_,dustIndex_,specks_); drawShade(dev);
    }
    void shutdown(gfx::Device& dev) { empty(dev); if (quad_.valid()) dev.destroyBuffer(quad_); quad_={}; for (auto* p:{&hallPipe_,&waterPipe_,&threadPipe_,&motePipe_,&duskPipe_}) { if (p->valid()) dev.destroyPipeline(*p); *p={}; } for (auto* s:{&hall_,&water_,&thread_,&mote_,&dusk_}) { if (s->valid()) dev.destroyShader(*s); *s={}; } }

private:
    struct Block { float4 right, up, back, eye, day, misc, sun, lake, rock, soil, leaf, one, two, holes[3]; };
    struct Corner { float at[4], way[4]; };
    bool lost(gfx::Device& dev) { error_=std::string("grotto: ")+std::string(dev.lastError()); return false; }
    void empty(gfx::Device& dev) { for (auto* q:{&points_,&index_,&lines_,&lineIndex_,&dust_,&dustIndex_}) { if (q->valid()) dev.destroyBuffer(*q); *q={}; } corners_=strands_=specks_=0; }
    int kind_=0; bool phone_=false; std::string error_; Block u_{}; grotto::Spec spec_; std::uint32_t corners_=0, strands_=0, specks_=0; std::size_t bytes_=0; gfx::BufferHandle points_, index_, lines_, lineIndex_, dust_, dustIndex_, quad_; gfx::ShaderHandle hall_, water_, thread_, mote_, dusk_; gfx::PipelineHandle hallPipe_, waterPipe_, threadPipe_, motePipe_, duskPipe_;

    // cRight.w: seconds, cUp.w: a dot at one metre, cBack.w: the dark over all, cEye.w: the lamp of the eye; cMisc: 1 while the hall is drawn upside down for the lake, heights of the
    // hole and of the vault, no water farther from cLake than that. KIND: grotto::Kind.
    static constexpr const char* kBlock="layout(std140) uniform U0 { vec4 cRight,cUp,cBack,cEye,cDay,cMisc,cSun,cLake,cRock,cSoil,cLeaf,cOne,cTwo,cHole[3]; };\n";
    static constexpr const char* kCommon=R"(
vec4 onto(vec3 p){ vec3 r=p-cEye.xyz; return u_viewProj*vec4(place(vec3(dot(r,cRight.xyz),dot(r,cUp.xyz),dot(r,cBack.xyz))),1.); }
#define DEEP (KIND==2)
const float POWER=3.6;
float dice(vec3 i){ i=mod(i,289.); return fract(sin(dot(i,vec3(127.1,311.7,74.7)))*4375.8547); }
float speck(vec3 p){ vec3 i=floor(p), f=p-i; f=f*f*(3.-2.*f); return mix(mix(mix(dice(i),dice(i+vec3(1,0,0)),f.x),mix(dice(i+vec3(0,1,0)),dice(i+vec3(1,1,0)),f.x),f.y),mix(mix(dice(i+vec3(0,0,1)),dice(i+vec3(1,0,1)),f.x),mix(dice(i+vec3(0,1,1)),dice(i+vec3(1,1,1)),f.x),f.y),f.z); }
const mat3 TURN=mat3(.36,.48,-.80,-.80,.60,.0,.48,.64,.60);
float many(vec3 p){ return speck(p)*.55+speck(TURN*p*2.13+7.)*.28+speck(TURN*p.zxy*4.7+3.)*.17; }
float seen(float size,float foot){ return smoothstep(size*.6,size*.15,foot); }
vec3 eyeNow(){ return cMisc.x>.5?vec3(cEye.xy,-cEye.z):cEye.xyz; }
vec3 lifeOf(float tone){ return mix(cOne.rgb,cTwo.rgb,smoothstep(.35,.65,tone)); }
float dots(vec2 q){ return fract(52.9829189*fract(dot(q,vec2(.06711056,.00583715)))); }
// Metres inside a hole as Field::through() has it; q: metres from its axis at its own height.
float hole(int i,vec2 q){ float a=atan(q.y,q.x); return cHole[i].z*(1.+.16*sin(3.*a+cHole[i].w)+.09*sin(5.*a+cHole[i].w*2.))-length(q); }
vec2 axisOf(int i,vec3 p){ return p.xy-cHole[i].xy-cSun.xy*((p.z-cMisc.y)/cSun.z); }
// Bright threads of the light that moving water gathers.
float net(vec2 q){ float t=cRight.w*.35, s=0.; for(int i=0;i<2;i++){ vec3 p=vec3(q*(i==0?1.1:1.9),t*(1.+.4*float(i))); float a=speck(p)+.5*speck(p*2.03+5.); s+=pow(max(1.-abs(a-.75)*3.4,0.),4.); } return s; }
float sunAt(vec3 p){ float w=.05+max(cMisc.y-p.z,0.)*(DEEP?.035:.014), s=0.; for(int i=0;i<3;i++) if(cHole[i].z>0.) s=max(s,smoothstep(-w,w,hole(i,axisOf(i,p)))); 
#if KIND==2
  if(s>0.){ vec2 q=p.xy-cSun.xy*(p.z/cSun.z); s*=.45+1.1*net(q*.55); }
#endif
  return s; }
// The star's light that dust, spores or silt throw at the eye: walked only where the look goes through the slanted pipe under each hole.
float beam(vec3 o,vec3 d,float t,float jit){ float all=0.; vec2 b=d.xy-cSun.xy*(d.z/cSun.z); float bb=max(dot(b,b),1e-5);
  for(int i=0;i<3;i++){ if(cHole[i].z<=0.) continue; vec2 a=axisOf(i,o); float R=cHole[i].z*1.3+(DEEP?.6:.2), m=dot(a,b), c=dot(a,a)-R*R, D=m*m-bb*c; if(D<=0.) continue; D=sqrt(D); vec2 k=vec2(max((-m-D)/bb,0.),min((-m+D)/bb,t)); if(k.y<=k.x) continue;
    float s=(k.y-k.x)/float(WALK), sum=0.; for(int j=0;j<WALK;j++){ float x=k.x+(float(j)+jit)*s; vec3 p=o+d*x; vec2 q=axisOf(i,p); float w=.05+max(cMisc.y-p.z,0.)*(DEEP?.035:.014), in_=smoothstep(-w,w,hole(i,q));
#if KIND==2
      in_*=(.30+1.5*pow(speck(vec3(q*1.25,cRight.w*.13+float(i)*7.)),2.2))*exp(-x*.028)*(.35+.65*smoothstep(-2.,cMisc.y,p.z));
#else
      in_*=.5+speck(p*.5+vec3(0.,cRight.w*.05,-cRight.w*.03))*.95;
#endif
      sum+=in_*smoothstep(-2.,8.,x); } all+=sum*s; }
  return all; }
// Water takes red first; what is far away goes over into the colour of the water itself.
vec3 takes(){ return mix(vec3(.105,.030,.021),vec3(.06,.045,.055),clamp(cLake.w,0.,1.)); }
vec3 airy(vec3 col,vec3 o,vec3 d,float t,float jit){
#if KIND==2
  vec3 k=exp(-takes()*t); float up=smoothstep(-.7,.9,d.z), high=clamp(o.z/cMisc.z,0.,1.); vec3 water=cDay.rgb*vec3(.010,.085,.125)*(.25+.75*up)*(.45+.75*high)+mix(cOne.rgb,cTwo.rgb,.35)*.0035;
  return col*k+water*(1.-k)+cDay.rgb*vec3(.32,.80,.86)*beam(o,d,t,jit)*.050;
#else
  float far=max(t-2.,0.); vec3 k=vec3(exp(-far*.0065)), glow=cDay.rgb*vec3(.9,.97,1.)*(KIND==1?.055:.015)+mix(cOne.rgb,cTwo.rgb,.3)*(KIND==0?.004:.001);
  return col*k+glow*(1.-k)+cDay.rgb*vec3(1.,.98,.95)*beam(o,d,t,jit)*(KIND==1?.026:.036);
#endif
}
)";
    static constexpr const char* kHallVs=R"(
layout(location=0) in vec3 a_at; layout(location=1) in vec4 a_n; layout(location=2) in vec4 a_c; layout(location=3) in vec4 a_l; layout(location=4) in vec4 a_own;
out vec3 v_at; out vec3 v_n; out vec4 v_c; out vec4 v_l; out vec4 v_own; flat out float v_stuff;
void main(){ vec3 p=a_at; v_n=a_n.xyz/127.5-1.; v_c=vec4(a_c.rgb*a_c.rgb,a_c.g); v_l=vec4(a_l.x*a_l.x*2.,a_l.y*a_l.y*2.,a_l.zw); v_own=a_own; v_stuff=a_n.w; float T=cRight.w, ph=a_own.z*6.283;
#if KIND==2
  if(a_n.w>4.5&&a_n.w<5.5){ // a jelly: the bell beats, all of it drifts, its arms trail after
    float beat=sin(T*(1.5+a_own.z)+ph), late=sin(T*(1.5+a_own.z)+ph-a_own.y*4.); p+=v_n*vec3(1.,1.,0.)*.05*(a_own.y>.01?0.:beat); p.xy+=a_own.y*.18*vec2(sin(T*.8+ph+p.z*2.6),cos(T*.7+ph*2.+p.z*2.2)); p.z+=.10*late; p+=vec3(sin(T*.11+ph*3.),cos(T*.09+ph*5.),.6*sin(T*.13+ph*7.))*1.1; }
  else if(a_own.y>0.) p.xy+=a_own.y*a_own.y*.75*vec2(sin(T*.62+ph*.3+a_at.x*.35+a_own.y*2.2),cos(T*.47+a_at.y*.31+a_own.y*1.7));
#else
  if(a_own.y>0.) p.xy+=a_own.y*.05*vec2(sin(T*.9+ph),cos(T*.7+ph*2.));
#endif
  v_at=p; if(cMisc.x>.5){ // upside down, and swaying where the water it is seen in is not quite still
    p.z=-p.z; vec3 r=p-cEye.xyz; float k=cEye.z/max(cEye.z-p.z,.01); vec2 h=cEye.xy+r.xy*k; vec2 w=(KIND==1?.0012:.0035)*vec2(sin(h.y*2.3+T*.9)+sin(h.x*1.1+h.y*3.7-T*1.3),sin(h.x*2.7-T*1.1)+sin(h.y*1.3-h.x*3.1+T*.8)); p.xy+=w*max(-p.z,0.)*2.; p.z+=w.x*max(-p.z,0.)*3.; }
  gl_Position=onto(p); }
)";
    // Stuffs: those of GrottoForm.h: 0 rock (or ice), 1 fungi, 2 soft leaves and fans, 3 corals, 4 crystals, 5 jellies, 6 clear ice, 7 the sky over the hole.
    static constexpr const char* kHallFs=R"(
in vec3 v_at; in vec3 v_n; in vec4 v_c; in vec4 v_l; in vec4 v_own; flat in float v_stuff; layout(location=0) out vec4 o_color;
float skin(int s,vec3 p,float foot){
  if(s==0){
#if KIND==1
    float h=.05*(speck(p*1.3)-.5), k=seen(.35,foot); if(k<=0.) return h; vec3 q=p*vec3(1.,1.,.8)*2.1+1.3*speck(p*.7); float a=speck(q); h+=k*.085*(1.-abs(2.*a-1.)*1.6); k=seen(.06,foot); return k>0.?h+k*.006*(speck(p*21.)-.5):h;
#else
    float h=.16*(speck(TURN*p*1.3+2.)-.5), k=seen(.35,foot); if(k<=0.) return h; vec3 q=TURN*(TURN*p*vec3(1.,1.,.7)); float bed=p.z*1.7+2.2*speck(q*.5); h+=k*(.045*abs(fract(bed)-.5)+.10*(speck(q*3.1+7.)-.5)); k=seen(.12,foot); if(k<=0.) return h; h+=k*(.040*(speck(TURN*q*7.7)-.5)-.035*smoothstep(.58,.8,speck(q*5.3+3.))); k=seen(.03,foot); if(k<=0.) return h; return h+k*(.012*(speck(TURN*q*31.)-.5)+.005*(speck(q*83.)-.5));
#endif
  }
  if(s==3) return seen(.08,foot)*.012*speck(p*23.); if(s==1) return seen(.03,foot)*.003*speck(p*vec3(60.,60.,14.)); return 0.; }
void main(){
  vec3 E=eyeNow(), r=v_at-E; float t=length(r); vec3 d=r/t, n0=normalize(v_n), p=v_at; float foot=t*cUp.w; int s=int(v_stuff+.5);
  if(!DEEP&&p.z<(cMisc.x>.5?0.:-.04)&&length(p.xy-cLake.xy)<cMisc.w) discard;
  float jit=dots(gl_FragCoord.xy+cRight.w*37.);
  if(s==7){ vec3 sky=DEEP?vec3(.16,.62,.78)*(.8+.7*net(p.xy*.8)):vec3(.70,.86,1.08); o_color=vec4(rtsEncodeScene(airy(cDay.rgb*sky*2.4,E,d,t,jit)),1.); return; }
  bool thin=s==2||s==5; if((s!=0)&&dot(n0,d)>0.) n0=-n0; vec3 n=n0; float h=0.;
  if(s==0||s==1||s==3){ float e=max(foot*1.5,.004); h=skin(s,p,foot); vec3 g=(vec3(skin(s,p+vec3(e,0,0),foot),skin(s,p+vec3(0,e,0),foot),skin(s,p+vec3(0,0,e),foot))-h)/e; n=normalize(n0-(g-n0*dot(g,n0))); if(dot(n,d)>.2) n=n0; }
  float ne=max(dot(n,-d),0.), a=many(p*.5), b=many(p*2.7+4.), up=n0.z, gloss=.05, rough=.8, own=0., soft=0.; vec3 base, live=lifeOf(v_own.w+.25*(speck(p*.8)-.5));
  if(s==0){ float stand=1.-smoothstep(.5,.85,abs(up)), streak=speck(vec3(p.xy*3.1,p.z*.22)+5.)*.6+speck(vec3(p.xy*9.,p.z*.5))*.4, grain=mix(.5,speck(p*41.),seen(.05,foot)), high=v_c.a;
#if KIND==1
    float snow=smoothstep(.55,.85,up)*smoothstep(.35,.75,a+.45*v_l.x+.25*high); base=mix(vec3(.30,.52,.66),vec3(.86,.90,.94),snow); gloss=mix(.55,.05,snow); rough=mix(.13,.8,snow); soft=1.-.5*snow;
#else
    float bed=speck(vec3(p.xy*.10,p.z*1.1+1.5*a)); base=mix(cRock.rgb*.62,cRock.rgb*1.35,.15+.75*bed); base=mix(base,mix(cSoil.rgb,cRock.rgb,.35)*1.15,smoothstep(.55,.78,speck(vec3(p.xy*.07,p.z*.75)+11.)+.12*(b-.5))*.7);
    base=mix(base,base*.38,smoothstep(.50,.80,streak)*.65*stand); float lime=smoothstep(.58,.80,speck(vec3(p.xy*.8,p.z*.10)+21.))*(.3+.7*stand)*smoothstep(1.5,8.,p.z); base=mix(base,mix(cRock.rgb,vec3(.62,.58,.50),.75),lime*(KIND==3?.15:.6)); base*=(.70+.55*a)*(.86+.28*grain);
    float flat_=smoothstep(.62,.9,up); base=mix(base,(DEEP?mix(cSoil.rgb,vec3(.50,.45,.36),.65):cSoil.rgb)*(.65+.6*b),flat_*(1.-high)*.85);
    float wet=DEEP?0.:max(smoothstep(1.3,.0,p.z-.7*b)*step(length(p.xy-cLake.xy),cMisc.w*1.1),max(lime*.8,smoothstep(.45,.7,streak)*.6)*(KIND==0?1.:.2)); base*=1.-.42*wet; gloss=mix(.045,.55,wet); rough=mix(.8,.2,wet); base*=1.+clamp(h*3.5,-.45,.3);
    // Moss, algae and lichens where light comes to; life of the planet has the colour of its leaves.
    if(cLeaf.w>.5){ float green=smoothstep(.10,.55,v_l.x+.35*(a-.5))*smoothstep(-.1,.5,up)*smoothstep(.38,.62,many(p*1.3+9.)); base=mix(base,cLeaf.rgb*(.55+.9*b)*(DEEP?1.4:1.),green*(KIND==3?.45:.85)); gloss*=1.-.7*green; float crust=(KIND==3?0.:1.)*smoothstep(.58,.80,many(p*.9+31.))*smoothstep(.02,.18,v_l.y); own=crust*.05*(.4+1.2*speck(p*9.)); }
#if KIND==3
    { vec3 q=p*3.1; float f=speck(q)+.5*speck(TURN*q*2.3); float druse=smoothstep(1.05,1.20,f)*(1.-flat_*.7); base=mix(base,mix(cOne.rgb,cTwo.rgb,v_own.w)*.35+.25,druse*.7); gloss=mix(gloss,.9,druse); rough=mix(rough,.12,druse); }
#endif
#endif
  }
  else if(s==1){ float dots_=smoothstep(.60,.74,speck(p*15.))*seen(.07,foot)*step(v_c.g,.35); base=v_c.rgb*(.65+.6*b)*(1.-.35*speck(p*5.)); own=v_own.x*v_own.x*(1.1+.5*sin(cRight.w*.5+v_own.z*40.)*.35); own*=.75+1.6*dots_; base=mix(base,live*.30,.45)*(1.+.5*dots_); gloss=.22; rough=.3; }
  else if(s==2){ base=DEEP?v_c.rgb:cLeaf.rgb*(v_c.g/.16)*(.7+.6*b); if(DEEP&&v_own.y>.0&&v_own.x<.1&&cLeaf.w>.5) base=cLeaf.rgb*(v_c.g/.13)*(.8+.5*b); own=v_own.x*v_own.x*.9; }
  else if(s==3){ float pol=smoothstep(.55,.8,speck(p*31.)); base=v_c.rgb*(.65+.5*b)+.18*pol*seen(.05,foot); own=v_own.x*v_own.x*(1.2+pol*1.5); gloss=.08; }
  else if(s==4){ base=v_c.rgb; gloss=1.; rough=.06; }
  else if(s==5){ base=v_c.rgb*.4; own=v_own.x*(.35+.9*pow(1.-ne,2.)); }
  else { base=v_c.rgb*.5; gloss=1.; rough=.07; soft=1.; }
  // Light: baked day and living light, the star itself.
  vec3 hub=vec3(cHole[0].xy*.8,cMisc.y), D=normalize(hub-p); float kd=clamp((max(dot(n,D),0.)+.30)/(max(dot(n0,D),0.)+.30),.3,1.7), kl=clamp(1.+(dot(n,n0)-1.)*1.5+h*3.,.35,1.5), open=v_l.w, holeK=s==0?clamp(1.+h*5.,.4,1.15):1.;
  vec3 dayTint=DEEP?vec3(.24,.80,1.):KIND==1?vec3(.80,.95,1.05):vec3(1.,.97,.92), light=cDay.rgb*dayTint*v_l.x*kd*holeK+live*v_l.y*kl*(s==1?.45:1.25); light+=(cDay.rgb*dayTint*(DEEP?.050:KIND==1?.10:KIND==3?.040:.026)+mix(cOne.rgb,cTwo.rgb,.3)*(KIND==0||DEEP?.008:.0015))*(.25+.75*open)*holeK*(.75+.25*n.z);
  float nl=max(dot(n,cSun.xyz),0.)*smoothstep(-.02,.12,dot(n0,cSun.xyz)); if(thin) nl=.30+.6*abs(dot(n,cSun.xyz)); float sun=v_l.z>.01?sunAt(p)*v_l.z:0.; vec3 S=cDay.rgb*(DEEP?vec3(.40,.92,1.):vec3(1.,.96,.88))*POWER*sun; light+=S*nl;
  // What the lake throws up again wanders over the vault.
  if(!DEEP&&KIND!=1&&p.z>.25){ vec2 w=p.xy+cSun.xy/cSun.z*p.z; float hit=length(w-cLake.xy)<cMisc.w*.6?sunAt(vec3(w,0.)):0.; if(hit>0.) light+=cDay.rgb*hit*max(dot(n,vec3(cSun.xy,-cSun.z)),0.)*(.05+.55*net(w*1.3+p.xy*.4))*.55*open; }
  if(DEEP&&s==0) light*=.75+.5*net(p.xy*.5+p.z*.3)*smoothstep(-.2,.6,n.z)*min(v_l.x*2.,1.);
  float l2=max(t*t,.5); light+=vec3(1.,.92,.80)*cEye.w*ne*(cMisc.x>.5?0.:1.)/(1.+l2*.07);
  vec3 col=base*light, re=reflect(d,n), H=normalize(cSun.xyz-d); float fres=.04+.96*pow(1.-ne,5.);
#if KIND==1
  if(s==0){ // day that has come through metres of ice: pale near the surface and the hole, deep blue below; darker veins of old dirt, white ones of air
    float thick=1.5+7.*(1.-clamp(p.z/cMisc.z,0.,1.))+3.5*(speck(p*.13+3.)-.3)-2.5*min(v_l.x,1.)+h*9.; vec3 pass=exp(-max(thick,.2)*vec3(.62,.155,.070)); float vein=smoothstep(.58,.92,speck(vec3(p.xy*.25,p.z*1.1)+2.*a)*.8+.3*b)*.7, air=smoothstep(.52,.86,many(p*vec3(.45,.45,1.9)+17.))*(.5+speck(p*17.)*seen(.12,foot));
    vec3 inner=cDay.rgb*pass*(.55+.35*max(up*-1.,0.)+.30*(1.-ne))*(.45+.55*open)*(1.-.55*vein); inner+=cDay.rgb*vec3(.10,.15,.17)*air*pass.b; col=mix(col,col*.35+inner,soft); }
#endif
  if(s==4||s==6){ // looks into the prism: what stands behind it bent and coloured, clouds, cracks that glitter, and the light it holds
    vec3 tint=s==6?vec3(.62,.86,1.):mix(cOne.rgb,cTwo.rgb,smoothstep(.3,.7,v_own.w)); tint=mix(tint/max(max(tint.r,tint.g),tint.b),vec3(1.),.12); vec3 in_=refract(d,n,.66); float cloud=0., glit=0.; for(int i=1;i<=3;i++){ vec3 q=p+in_*float(i)*.13; cloud+=speck(q*2.3+v_own.z*50.)*.33; vec3 g=TURN*q*vec3(3.1,3.1,9.)+float(i)*5.; glit+=smoothstep(.74,.80,speck(g))*.33; }
    vec3 back=in_-2.*dot(in_,n)*n*.6; float gate=pow(clamp(back.z*.5+.5,0.,1.),2.), stripe=.5+.5*sin(dot(back,vec3(5.1,3.7,7.3))+v_own.z*20.), thick=.35+.65*ne; vec3 deep_=pow(tint,vec3(1.+2.2*thick));
    vec3 body=(cDay.rgb*v_l.x*(s==6?1.1:.95)*gate*(.35+.9*stripe)+live*v_l.y*.45*(.4+stripe))*deep_+S*deep_*(.22+.8*glit)+light*tint*(.05+.16*cloud*cloud); if(s==4) body+=mix(deep_,tint,.35)*(v_own.x*v_own.x)*(.10+.95*cloud*cloud+.35*glit)*(.55+.45*stripe);
    float env=pow(.5+.5*re.z,3.)*(.6+.8*speck(re*3.+p*.2)); col=body+(cDay.rgb*v_l.x*env*1.4+live*v_l.y*(.35+.4*stripe))*(fres*1.5+.07); gloss=1.; rough=.03; }
  if(s==6){ vec3 b2=refract(d,n,.70); float thick=1.+6.*(1.-clamp(p.z/cMisc.z+b2.z*.5,0.,1.)); vec3 pass=exp(-thick*vec3(.50,.13,.060)); col+=cDay.rgb*pass*(.30+.50*speck(b2*4.+p*.6)+.9*pow(1.-ne,3.))*(.5+.5*v_l.w); }
  if(s==5){ col=col*.4+live*own*.55+cDay.rgb*vec3(.3,.8,1.)*v_l.x*.25*pow(1.-ne,1.5); }
  else col+=live*own;
  if(s==2) col+=base*S*.35;
  col+=S*gloss*pow(max(dot(n,H),0.),mix(220.,14.,rough))*1.8; if(!DEEP) col+=gloss*fres*(cDay.rgb*v_l.x*1.3*max(re.z+.2,0.)+live*v_l.y*.9);
  o_color=vec4(rtsEncodeScene(airy(col,E,d,t,jit)),1.);
}
)";
    static constexpr const char* kWaterVs="out vec3 v_at; void main(){ v_at=vec3(cLake.xy+(vec2(gl_VertexID&1,gl_VertexID>>1)*2.-1.)*cMisc.w,0.); gl_Position=onto(v_at); }\n";
    // The lake: its bed, blue-green with the depth, and as much of the upside-down hall as water throws back at this slant. In a glacier it is frozen: clear, cracked, with bubbles in it.
    static constexpr const char* kWaterFs=R"(
in vec3 v_at; layout(location=0) out vec4 o_color;
vec2 rings(vec2 p,float foot){ vec2 s=vec2(0.); float T=cRight.w; for(int i=0;i<7;i++){ float id=float(i), beat=3.1+1.3*id, q=T/beat+id*.37, n=floor(q), a=(q-n)*beat; vec2 e=p-(vec2(dice(vec3(n,id,1.)),dice(vec3(n,id,2.)))-.5)*cMisc.w*1.5; float r=length(e), front=r-a*.62, w=.055+.035*a, k=exp(-front*front/(w*w*6.))*exp(-a*.9)*smoothstep(0.,.1,a); s+=e/max(r,.02)*cos(front/w)*k*seen(w*5.,foot); } return s; }
// Borders between cells: how ice breaks.
float crackle(vec2 p,float w){ vec2 i=floor(p); float a=9., b=9.; for(int y=-1;y<=1;y++) for(int x=-1;x<=1;x++){ vec2 c=i+vec2(x,y); float l=length(c+.1+.8*vec2(dice(vec3(c,5.)),dice(vec3(c,6.)))-p); if(l<a){ b=a; a=l; } else b=min(b,l); } return smoothstep(w,0.,b-a); }
void main(){ vec2 c0=v_at.xy-cLake.xy; float r=length(c0); if(r>cMisc.w) discard; vec3 q=v_at-cEye.xyz; float t=length(q); vec3 d=q/t; float foot=t*cUp.w, T=cRight.w, deep=3.4*(1.-smoothstep(.0,.78,r/cMisc.w))+.10; if(d.z>=0.) discard;
#if KIND==1
  float crack=(crackle(v_at.xy*.24+.12*vec2(speck(vec3(v_at.xy*.9,1.)),speck(vec3(v_at.yx*.9,2.))),.010+foot*.2)+.55*crackle(v_at.xy*.83+9.,.012+foot*.7)*seen(.25,foot))*(.35+.65*speck(vec3(v_at.xy*.7,8.))), frost=smoothstep(.48,.80,many(vec3(v_at.xy*.35,4.))+.10*(speck(vec3(v_at.xy*9.,2.))-.5));
  vec3 n=normalize(vec3((vec2(speck(vec3(v_at.xy*1.3,3.)),speck(vec3(v_at.yx*1.3+5.,3.)))-.5)*.03,1.)); float c=max(dot(n,-d),.02), F=.02+.98*pow(1.-c,5.); vec3 in_=refract(d,n,.76); float bub=0.; for(int i=1;i<=3;i++){ vec3 p=v_at+in_*float(i)*.35; vec2 g=p.xy*3.1+float(i)*7., f=fract(g)-.5; float z=dice(vec3(floor(g),float(i))); f+=.34*(vec2(dice(vec3(floor(g),float(i)+20.)),dice(vec3(floor(g),float(i)+40.)))*2.-1.); bub+=smoothstep(.30*z,.24*z,length(f))*step(.4,speck(vec3(p.xy*.5,3.)))*step(.74,z)*(1.-.25*float(i)); }
  float sun=sunAt(v_at); vec3 S=cDay.rgb*vec3(1.,.96,.88)*POWER*sun, col=cDay.rgb*vec3(.018,.085,.135)*(1.+.5*speck(vec3(v_at.xy*.2,1.)))+S*vec3(.03,.09,.11); col+=(cDay.rgb*vec3(.10,.15,.17)+S*.22)*(crack*.8+bub*.55*seen(.3,foot)); float white=frost*.75+crack*.2; col=mix(col,cDay.rgb*vec3(.21,.32,.40)+S*.24,frost*.75); F*=1.-white;
  vec3 re=reflect(d,n); col=col*(1.-F)+S*pow(max(dot(re,cSun.xyz),0.),400.)*4.; float k=exp(-max(t-2.,0.)*.0065);
#else
  vec2 w=.006*(vec2(speck(vec3(v_at.xy*2.1,T*.3)),speck(vec3(v_at.yx*2.1+9.,T*.3)))-.5)*2.+.004*(vec2(speck(vec3(v_at.xy*7.,T*.7)),speck(vec3(v_at.yx*7.+9.,T*.7)))-.5)*2.*seen(.4,foot); vec2 o=rings(c0,foot); vec3 n=normalize(vec3(-w-o*.16,1.));
  float c=max(dot(n,-d),.02), F=.02+.98*pow(1.-c,5.); vec3 in_=refract(d,n,.75); vec3 bed=v_at+in_*(deep/max(-in_.z,.2)); float road=deep/max(-in_.z,.2); vec3 takes_=vec3(.42,.085,.070), S=cDay.rgb*vec3(1.,.96,.88)*POWER; float k0=many(vec3(bed.xy*.9,1.)), peb=speck(vec3(bed.xy*4.7,2.)); vec3 stone=mix(cSoil.rgb*.8,vec3(.42,.38,.30),k0*.7)*(.7+.5*peb);
  float sun=sunAt(v_at), under=sunAt(vec3(bed.xy+cSun.xy*deep*.5,0.)); vec3 light=S*under*.75*(.55+.9*net(bed.xy*1.2))*exp(-deep*takes_)+cDay.rgb*.10*exp(-deep*takes_*.8); vec3 col=stone*light*exp(-road*takes_)+vec3(.020,.105,.100)*(1.-exp(-road*.30))*(cDay.rgb*.13+S*(.42*sun+.20*sunAt(vec3(v_at.xy+in_.xy*2.,0.))));
  if(cLeaf.w>.5&&KIND==0){ // small things in the water that shine where it is stirred
    float stir=clamp(length(o)*1.4,0.,1.5), dot_=smoothstep(.80,.90,speck(vec3(v_at.xy*13.,T*.4)))*seen(.10,foot), drift=smoothstep(.45,.8,many(vec3(v_at.xy*.22,T*.02))); col+=lifeOf(.2+.6*speck(vec3(v_at.xy*.3,7.)))*(stir*.35+drift*(.022+.16*dot_)); }
  vec3 re=reflect(d,n); col=col*(1.-F)+S*pow(max(dot(re,cSun.xyz),0.),900.)*sun*18.; float k=exp(-max(t-2.,0.)*.0065); F=clamp(F*(1.+dot(o,normalize(d.xy+1e-4))*2.2),0.,1.);
#endif
  col=col*k+cDay.rgb*vec3(1.,.98,.95)*beam(cEye.xyz,d,t,dots(gl_FragCoord.xy+T*37.))*(KIND==1?.026:.036); o_color=vec4(rtsEncodeScene(col),1.-clamp(F,0.,1.)); }
)";
    static constexpr const char* kThreadVs=R"(
layout(location=0) in vec4 a_at; layout(location=1) in vec4 a_way; out vec3 v_at; out float v_side; out float v_thin; out vec3 v_way;
void main(){ vec3 p=a_at.xyz; p.xy+=.05*a_way.x*vec2(sin(cRight.w*.7+a_way.z*40.),cos(cRight.w*.6+a_way.z*70.)); v_at=p; vec3 r=p-eyeNow(); float t=length(r), wide=abs(a_at.w), px=t*cUp.w, now=max(wide,px); vec3 s=cross(vec3(0.,0.,1.),r); float l=length(s); s=l>1e-4?s/l:vec3(1.,0.,0.); p+=s*sign(a_at.w)*now; v_side=sign(a_at.w); v_thin=wide/now; v_way=a_way.xyz; if(cMisc.x>.5) p.z=-p.z; gl_Position=onto(p); }
)";
    // Threads of glue that hunters under the vault let down: a hair, drops that shine, and the hunter itself at the top.
    static constexpr const char* kThreadFs=R"(
in vec3 v_at; in float v_side; in float v_thin; in vec3 v_way; layout(location=0) out vec4 o_color;
void main(){ if(v_at.z<0.) discard; float t=length(v_at-eyeNow()), foot=t*cUp.w, z=v_way.x*v_way.y, q=z*(9.+5.*v_way.z)+v_way.z*30., bead=smoothstep(.30,.08,abs(fract(q)-.5))*(.6+.4*sin(cRight.w*1.3+floor(q))), top=exp(-z*z*90.); bead=mix(.35,bead,seen(.09,foot)); vec3 live=lifeOf(.05+.35*v_way.z);
  float round_=1.-.6*v_side*v_side, a=v_thin*round_; vec3 col=(live*(bead*.9*(1.-.55*v_way.x)+top*7.)+cDay.rgb*.02)*a*exp(-t*.0065); o_color=vec4(rtsEncodeScene(col),a*.25); }
)";
    // What floats: dust in the beam, spores and sparks of life, flakes of the sea.
    static constexpr const char* kMoteVs=R"(
layout(location=0) in vec4 a_at; layout(location=1) in vec4 a_way; out vec2 v_q; out vec3 v_col;
void main(){ float T=cRight.w, r=a_at.w, s=a_way.z; vec3 p=a_at.xyz+vec3(sin(T*.13+r*50.)+.4*sin(T*.41+s*90.),cos(T*.11+s*70.)+.4*cos(T*.37+r*60.),.8*sin(T*.09+r*90.))*(DEEP?.8:.6); vec3 d=p-cEye.xyz; float t=length(d), size=mix(.004,DEEP?.016:.010,s*s), px=t*cUp.w*.9, now=max(size,px), thin=size*size/(now*now); vec3 o=vec3(dot(d,cRight.xyz),dot(d,cUp.xyz),dot(d,cBack.xyz)); bool alive_=cLeaf.w>.5&&KIND!=1&&KIND!=3&&r<.30; float sun=sunAt(p);
  if(alive_){ now=max(size*1.6,px*1.4); thin=1.; } o.xy+=a_way.xy*now; v_q=a_way.xy; gl_Position=u_viewProj*vec4(place(o),1.); float fade=smoothstep(.25,.9,t)*exp(-t*(DEEP?.06:.02));
  v_col=(cDay.rgb*(sun*(DEEP?2.2:3.4)+.05)*(DEEP?vec3(.45,.9,1.):vec3(1.,.95,.86))*thin*.8+(alive_?lifeOf(s)*(.22+.9*pow(.5+.5*sin(T*(.5+s)+r*300.),6.)):vec3(0.)))*fade; }
)";
    static constexpr const char* kMoteFs="in vec2 v_q; in vec3 v_col; layout(location=0) out vec4 o_color; void main(){ float k=1.-dot(v_q,v_q); if(k<=0.) discard; o_color=vec4(rtsEncodeScene(v_col*k*k),0.); }\n";
    static constexpr const char* kDuskVs="void main(){ gl_Position=vec4(vec2(gl_VertexID&1,gl_VertexID>>1)*2.-1.,.5,1.); }\n";
    static constexpr const char* kDuskFs="layout(location=0) out vec4 o_color; void main(){ o_color=vec4(0.,0.,0.,clamp(cBack.w,0.,1.)); }\n";
};
} // namespace genesis::world
