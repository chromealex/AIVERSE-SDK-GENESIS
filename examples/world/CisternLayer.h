#pragma once
// The picture of «Капель» (CisternForm.h, Cistern.h): one mesh with the light of the day and of the lamps baked at its corners, the blade of sunlight through the slit worked out for
// every dot and along every look, the lake: the hall drawn a second time upside down, and over it a sheet that lets as much of it through as water throws back.
//
//   layer.init(dev, phone);  layer.give(dev, bytes, size) what Worker.cpp made (cistern::pack);  each frame inside: layer.prepare(way, frame, day);  in the main pass: layer.draw(dev, bind);
#include "Cistern.h"
#include "Layer.h"
#include "Volume.h"
#include "engine/render/Shaders.h"

namespace genesis::world {

class CisternLayer {
public:
    /// step of the net the worker is asked for, metres; how many people stand about
    static float step(bool phone) { return phone ? .7f : .5f; }
    static int people(bool phone) { return phone ? 9 : 26; }
    bool init(gfx::Device& dev, bool phone=false) {
        phone_=phone; const std::string head=std::string(AIVERSE_GLSL_FRAME)+kPlaceGlsl+kBlock+(phone ? "#define WALK 8\n" : "#define WALK 18\n")+kCommon; gfx::ShaderDesc d; d.uniformSlots=2; d.textureSlots=0; const auto make=[&](gfx::ShaderHandle& s, const std::string& v, const std::string& f, const char* name) { d.glslVertex=v.c_str(); d.glslFragment=f.c_str(); d.label=name; s=dev.createShader(d); return s.valid(); };
        if (!make(hall_,head+kHallVs,head+kHallFs,"cistern") || !make(water_,head+kWaterVs,head+kWaterFs,"cistern, lake") || !make(thread_,head+kThreadVs,head+kThreadFs,"cistern, threads") || !make(dusk_,kDuskVs,std::string(kBlock)+kDuskFs,"cistern, dusk")) { error_=std::string("cistern: ")+dev.lastError(); return false; }
        gfx::PipelineDesc p; p.shader=hall_; p.stride=sizeof(hamlet::Point); p.indexType=gfx::IndexType::UInt32; p.cull=gfx::CullMode::None; p.label="cistern"; p.attrCount=5; p.attrs[0]={0,gfx::VertexFormat::Float3,0}; p.attrs[1]={1,gfx::VertexFormat::UByte4,12}; p.attrs[2]={2,gfx::VertexFormat::UByte4N,16}; p.attrs[3]={3,gfx::VertexFormat::Float2,20}; p.attrs[4]={4,gfx::VertexFormat::UByte4N,28}; hallPipe_=dev.createPipeline(p);
        gfx::PipelineDesc q; q.shader=thread_; q.stride=sizeof(Corner); q.indexType=gfx::IndexType::UInt32; q.cull=gfx::CullMode::None; q.blend=gfx::BlendMode::Premultiplied; q.depthWrite=false; q.label="cistern, threads"; q.attrCount=2; q.attrs[0]={0,gfx::VertexFormat::Float4,0}; q.attrs[1]={1,gfx::VertexFormat::Float4,16}; threadPipe_=dev.createPipeline(q);
        gfx::PipelineDesc w; w.shader=water_; w.indexType=gfx::IndexType::UInt16; w.cull=gfx::CullMode::None; w.blend=gfx::BlendMode::Premultiplied; w.depthWrite=false; w.label="cistern, lake"; waterPipe_=dev.createPipeline(w); w.shader=dusk_; w.depthTest=false; w.label="cistern, dusk"; duskPipe_=dev.createPipeline(w);
        const std::uint16_t quad[]{0,1,2,2,1,3}; gfx::BufferDesc i; i.type=gfx::BufferType::Index; i.size=sizeof quad; i.data=quad; i.label="cistern, quad"; quad_=dev.createBuffer(i);
        if (!hallPipe_.valid() || !waterPipe_.valid() || !threadPipe_.valid() || !duskPipe_.valid()) { error_=std::string("cistern: ")+dev.lastError(); return false; } return true;
    }
    const std::string& error() const { return error_; }
    bool give(gfx::Device& dev, const std::uint8_t* bytes, std::size_t size) {
        cistern::Cave c; if (!cistern::unpack(bytes,size,c) || c.index.empty()) return false; empty(dev); gfx::BufferDesc b; const auto put=[&](gfx::BufferHandle& to, gfx::BufferType type, const void* data, std::size_t n) { b.type=type; b.size=n; b.data=data; b.label="cistern"; to=dev.createBuffer(b); bytes_+=n; }; bytes_=0;
        put(points_,gfx::BufferType::Vertex,c.points.data(),c.points.size()*sizeof(hamlet::Point)); put(index_,gfx::BufferType::Index,c.index.data(),c.index.size()*4); corners_=std::uint32_t(c.index.size());
        std::vector<Corner> t; std::vector<std::uint32_t> i; constexpr int kBits=6; for (const auto& q:c.threads) { const auto base=std::uint32_t(t.size()); const float l=cave::length(q.b-q.a); for (int k=0;k<=kBits;++k) for (int s=-1;s<=1;s+=2) { const float u=float(k)/kBits; const auto e=q.a+(q.b-q.a)*u; t.push_back({{e.x,e.y,e.z,float(s)*q.wide},{(q.b.x-q.a.x)/l,(q.b.y-q.a.y)/l,(q.b.z-q.a.z)/l,q.seed}}); } for (std::uint32_t k=0;k<kBits;++k) for (const std::uint32_t j:{0u,1u,2u,2u,1u,3u}) i.push_back(base+k*2+j); }
        if (!i.empty()) { put(lines_,gfx::BufferType::Vertex,t.data(),t.size()*sizeof(Corner)); put(lineIndex_,gfx::BufferType::Index,i.data(),i.size()*4); } strands_=std::uint32_t(i.size()); return true;
    }
    bool ready() const { return points_.valid(); }
    std::size_t bytes() const { return bytes_; }
    std::size_t triangles() const { return corners_/3; }

    /// day: colour and strength of the sun over the slit, 1: a clear noon; black: 0..1, how much of the picture is dark.
    void prepare(const cistern::Way& w, const Frame& f, float3 day, double black) {
        const auto t=w.axes(); Block& u=u_; u.right=world::pack(t.right,f.seconds>0 ? std::fmod(f.seconds,3600) : 0); u.up=world::pack(t.up,2*std::tan(f.camera.fovY*.5)/f.height); u.back=world::pack(t.back,black); const double in=cave::ease(float((-w.eye().x-24)/12)); u.eye=world::pack(w.eye(),.10+.25*in); u.day={day.x,day.y,day.z,0}; u.misc={0,0,0,0};
    }
    void shade(double black) { u_.back.w=float(black); }
    void drawShade(gfx::Device& dev) { if (u_.back.w<=.001f) return; dev.setPipeline(duskPipe_); dev.setUniforms(0,&u_,sizeof u_); dev.setIndexBuffer(quad_); dev.drawIndexed(6); }
    void draw(gfx::Device& dev, const std::function<void()>& bind) {
        if (!points_.valid()) return; const auto hall=[&](float down) { dev.setPipeline(hallPipe_); bind(); u_.misc.x=down; dev.setUniforms(0,&u_,sizeof u_); dev.setVertexBuffer(points_); dev.setIndexBuffer(index_); dev.drawIndexed(corners_); }; const auto lines=[&](float down) { if (!strands_) return; dev.setPipeline(threadPipe_); bind(); u_.misc.x=down; dev.setUniforms(0,&u_,sizeof u_); dev.setVertexBuffer(lines_); dev.setIndexBuffer(lineIndex_); dev.drawIndexed(strands_); };
        hall(0); const bool lake=u_.eye.x>-66; if (lake) { hall(1); lines(1); dev.setPipeline(waterPipe_); bind(); u_.misc.x=0; dev.setUniforms(0,&u_,sizeof u_); dev.setIndexBuffer(quad_); dev.drawIndexed(6); } lines(0); drawShade(dev);
    }
    void shutdown(gfx::Device& dev) { empty(dev); if (quad_.valid()) dev.destroyBuffer(quad_); quad_={}; for (auto* p:{&hallPipe_,&waterPipe_,&threadPipe_,&duskPipe_}) { if (p->valid()) dev.destroyPipeline(*p); *p={}; } for (auto* s:{&hall_,&water_,&thread_,&dusk_}) { if (s->valid()) dev.destroyShader(*s); *s={}; } }

private:
    struct Block { float4 right, up, back, eye, day, misc; };
    struct Corner { float at[4], way[4]; };
    void empty(gfx::Device& dev) { for (auto* q:{&points_,&index_,&lines_,&lineIndex_}) { if (q->valid()) dev.destroyBuffer(*q); *q={}; } corners_=strands_=0; }
    bool phone_=false; std::string error_; Block u_{}; std::uint32_t corners_=0, strands_=0; std::size_t bytes_=0; gfx::BufferHandle points_, index_, lines_, lineIndex_, quad_; gfx::ShaderHandle hall_, water_, thread_, dusk_; gfx::PipelineHandle hallPipe_, waterPipe_, threadPipe_, duskPipe_;

    // cRight.w: seconds, cUp.w: a dot at one metre, cBack.w: the dark over all, cEye.w: the lamp of the eye; cMisc.x: 1 while the hall is drawn upside down for the lake.
    static constexpr const char* kBlock="layout(std140) uniform U0 { vec4 cRight,cUp,cBack,cEye,cDay,cMisc; };\n";
    static constexpr const char* kCommon=R"(
vec4 onto(vec3 p){ vec3 r=p-cEye.xyz; return u_viewProj*vec4(place(vec3(dot(r,cRight.xyz),dot(r,cUp.xyz),dot(r,cBack.xyz))),1.); }
const vec3 SUN=vec3(.150,-.575,.8043), FIRE=vec3(1.,.56,.24), DUSTY=vec3(1.,.93,.82); const float POWER=3.4;
float dice(vec3 i){ i=mod(i,289.); return fract(sin(dot(i,vec3(127.1,311.7,74.7)))*4375.8547); }
float speck(vec3 p){ vec3 i=floor(p), f=p-i; f=f*f*(3.-2.*f); return mix(mix(mix(dice(i),dice(i+vec3(1,0,0)),f.x),mix(dice(i+vec3(0,1,0)),dice(i+vec3(1,1,0)),f.x),f.y),mix(mix(dice(i+vec3(0,0,1)),dice(i+vec3(1,0,1)),f.x),mix(dice(i+vec3(0,1,1)),dice(i+vec3(1,1,1)),f.x),f.y),f.z); }
const mat3 TURN=mat3(.36,.48,-.80,-.80,.60,.0,.48,.64,.60);
float many(vec3 p){ return speck(p)*.55+speck(TURN*p*2.13+7.)*.28+speck(TURN*p.zxy*4.7+3.)*.17; }
float seen(float size,float foot){ return smoothstep(size*.6,size*.15,foot); }
vec3 eyeNow(){ return cMisc.x>.5?vec3(cEye.xy,-cEye.z):cEye.xyz; }
// The slit as CisternForm.h has it: metres inside it at the height of 28.
float slit(vec2 q){ q.y-=6.; float u=.982*q.x-.186*q.y, v=.186*q.x+.982*q.y+1.1*sin(u*.41+.6)+.45*sin(u*1.13); return 1.7*sqrt(max(1.-u*u/289.,0.))-max(abs(u)-17.,0.)-abs(v); }
float sunAt(vec3 p){ float w=.05+max(28.-p.z,0.)*.013; return smoothstep(-w,w,slit(p.xy-SUN.xy*((p.z-28.)/SUN.z))+.1); }
// Sun that dust and damp throw at the eye along a look: walked only where the look goes through the slab the slit lies in.
float blade(vec3 o,vec3 d,float t,float jit){ vec2 a=o.xy-vec2(0.,6.)-SUN.xy*((o.z-28.)/SUN.z), b=d.xy-SUN.xy*(d.z/SUN.z); float v0=.186*a.x+.982*a.y, v1=.186*b.x+.982*b.y, u0=.982*a.x-.186*a.y, u1=.982*b.x-.186*b.y; vec2 k=vec2(0.,t);
  float s=abs(v1)<1e-4?1e-4:v1, p=(-3.3-v0)/s, q=(3.3-v0)/s; k=vec2(max(k.x,min(p,q)),min(k.y,max(p,q))); s=abs(u1)<1e-4?1e-4:u1; p=(-17.5-u0)/s; q=(17.5-u0)/s; k=vec2(max(k.x,min(p,q)),min(k.y,max(p,q))); if(abs(d.z)>1e-4){ p=-o.z/d.z; if(d.z>0.) k.x=max(k.x,p); else k.y=min(k.y,p); } else if(o.z<0.) return 0.; if(k.y<=k.x) return 0.;
  float step_=(k.y-k.x)/float(WALK), sum=0.; for(int i=0;i<WALK;i++){ vec3 x=o+d*(k.x+(float(i)+jit)*step_); sum+=sunAt(x)*(.55+.9*speck(x*.55+vec3(0.,cRight.w*.05,-cRight.w*.03)))*(.45+.55*smoothstep(0.,26.,x.z)); } return sum*step_; }
float dots(vec2 q){ return fract(52.9829189*fract(dot(q,vec2(.06711056,.00583715)))); }
vec3 airy(vec3 col,vec3 o,vec3 d,float t,float jit){ float far=max(t-2.,0.), k=exp(-far*.0075); vec3 glow=cDay.rgb*DUSTY*.018+FIRE*.0035; return col*k+glow*(1.-k)+cDay.rgb*DUSTY*blade(o,d,t,jit)*.043; }
// Light the moving water throws up: bright threads that wander.
float net(vec2 q){ float t=cRight.w*.35, s=0.; for(int i=0;i<2;i++){ vec3 p=vec3(q*(i==0?1.1:1.9),t*(1.+.4*float(i))); float a=speck(p)+.5*speck(p*2.03+5.); s+=pow(max(1.-abs(a-.75)*3.4,0.),4.); } return s; }
)";
    static constexpr const char* kHallVs=R"(
layout(location=0) in vec3 a_at; layout(location=1) in vec4 a_n; layout(location=2) in vec4 a_c; layout(location=3) in vec2 a_uv; layout(location=4) in vec4 a_l;
out vec3 v_at; out vec3 v_n; out vec4 v_c; out vec4 v_l; out vec2 v_uv; flat out float v_stuff;
void main(){ v_at=a_at; v_n=a_n.xyz/127.5-1.; v_c=vec4(a_c.rgb*a_c.rgb,a_c.a); v_l=vec4(a_l.x*a_l.x*1.5,a_l.y*a_l.y*3.,a_l.zw); v_uv=a_uv; v_stuff=a_n.w; vec3 p=a_at;
  if(cMisc.x>.5){ // upside down, and swaying where the water it is seen in is not quite still
    p.z=-p.z; vec3 r=p-cEye.xyz; float k=cEye.z/max(cEye.z-p.z,.01); vec2 h=cEye.xy+r.xy*k; float t=cRight.w; vec2 w=.0035*vec2(sin(h.y*2.3+t*.9)+sin(h.x*1.1+h.y*3.7-t*1.3),sin(h.x*2.7-t*1.1)+sin(h.y*1.3-h.x*3.1+t*.8)); p.xy+=w*max(-p.z,0.)*2.; p.z+=w.x*max(-p.z,0.)*3.; }
  gl_Position=onto(p); }
)";
    // Stuffs: those of HamletKit.h, 12 rock, 13 leaves, 14 the sky over the slit.
    static constexpr const char* kHallFs=R"(
in vec3 v_at; in vec3 v_n; in vec4 v_c; in vec4 v_l; in vec2 v_uv; flat in float v_stuff; layout(location=0) out vec4 o_color;
float skin(int s,vec3 p,float foot){ float h=0.;
  if(s==12){ h=.16*(speck(TURN*p*1.3+2.)-.5); float k=seen(.35,foot); if(k<=0.) return h; vec3 q=TURN*(TURN*p*vec3(1.,1.,.7)); float bed=p.z*1.7+2.2*speck(q*.5); h+=k*(.045*abs(fract(bed)-.5)+.10*(speck(q*3.1+7.)-.5)); k=seen(.12,foot); if(k<=0.) return h; h+=k*(.040*(speck(TURN*q*7.7)-.5)-.035*smoothstep(.58,.8,speck(q*5.3+3.))); k=seen(.03,foot); if(k<=0.) return h; return h+k*(.012*(speck(TURN*q*31.)-.5)+.005*(speck(q*83.)-.5)); }
  if(s==0||s==1||s==9){ h=.046*many(p*1.6); float k=seen(.12,foot); h+=k*.017*speck(p*8.7); k=seen(.03,foot); if(k>0.) h+=k*(.0035*speck(p*37.)+.0012*speck(p*117.)); return h; }
  if(s==6) return seen(.20,foot)*.05*speck(vec3(p.xy*7.,p.z*.6))+seen(.10,foot)*.012*speck(p*vec3(15.,15.,4.)); if(s==10) return seen(.05,foot)*.005*speck(vec3(v_uv*vec2(30.,3.),p.z*4.)); return .001*speck(p*20.); }
void main(){
  vec3 E=eyeNow(), r=v_at-E; float t=length(r); vec3 d=r/t, n0=normalize(v_n); float foot=t*cUp.w; if(v_at.z<(cMisc.x>.5?0.:-.03)&&length(v_at.xy)<27.) discard; int s=int(v_stuff+.5);
  if(s==14){ o_color=vec4(rtsEncodeScene(cDay.rgb*vec3(.80,.90,1.05)*2.6),1.); return; }
  if(s==8){ float f=.86+.14*sin(cRight.w*7.+v_at.x*9.)*sin(cRight.w*4.3+v_at.y*7.); o_color=vec4(rtsEncodeScene(airy(v_c.rgb*vec3(1.75,1.30,.86)*f,E,d,t,dots(gl_FragCoord.xy+cRight.w*37.))),1.); return; }
  if(s!=12&&dot(n0,d)>0.) n0=-n0; float e=max(foot*1.5,.004), h=skin(s,v_at,foot); vec3 g=(vec3(skin(s,v_at+vec3(e,0,0),foot),skin(s,v_at+vec3(0,e,0),foot),skin(s,v_at+vec3(0,0,e),foot))-h)/e; vec3 n=normalize(n0-(g-n0*dot(g,n0))*(s==12?1.:.8)); if(dot(n,d)>0.2) n=n0;
  vec3 base=v_c.rgb, p=v_at; float a=many(p*.5), b=many(p*2.7+4.), grain=mix(.5,speck(p*41.),seen(.05,foot)), up=n0.z, stand=1.-smoothstep(.5,.85,abs(up)), streak=speck(vec3(p.xy*3.1,p.z*.22)+5.)*.6+speck(vec3(p.xy*9.,p.z*.5))*.4, gloss=.04, rough=.8, ring=length(p.xy);
  if(s==12){ float bed=speck(vec3(p.xy*.10,p.z*1.1+1.5*a)), band=smoothstep(.45,.62,bed); base=mix(vec3(.250,.135,.075),vec3(.43,.275,.165),.15+.75*bed); base=mix(base,vec3(.50,.40,.29),smoothstep(.60,.78,speck(vec3(p.xy*.07,p.z*.75)+11.)+.12*(b-.5))*.6); base=mix(base,vec3(.115,.062,.040),smoothstep(.50,.80,streak)*.60*stand); base*=(.70+.55*a)*(.86+.28*grain)*(.92+.16*band);
    float c1=abs(speck(TURN*p*vec3(.9,.9,1.6)+3.)-.5), c2=abs(speck(TURN*p*2.7+13.)-.5), kc=smoothstep(.40,.60,a); base*=1.-.16*smoothstep(.030,.004,c1)*seen(.5,foot)*kc*smoothstep(.45,.62,b)*mix(1.,.35,step(p.x,-26.))-.40*smoothstep(.05,.01,c2)*seen(.2,foot)*(1.-kc);
    float walked=smoothstep(.75,.95,up)*step(p.z,12.5); base=mix(base,vec3(.40,.30,.205)*(.75+.4*b),walked*.7);
    float lime=smoothstep(.62,.80,speck(vec3(p.xy*.8,p.z*.10)+21.))*stand*smoothstep(10.,18.,p.z); base=mix(base,vec3(.55,.52,.45),lime*.5); float wet=max(smoothstep(1.5,.0,p.z-.7*b)*step(ring,30.),lime*.7); base*=1.-.45*wet; gloss=mix(.04,.5,wet); rough=mix(.8,.22,wet); base*=1.+clamp(h*3.5,-.45,.3); }
  else if(s==0){ base*=.80+.34*a+.16*(b-.5); base=mix(base,base*vec3(.62,.52,.42),stand*smoothstep(.52,.78,streak+.10*(a-.5))*.55); float foot_=99.; for(int i=0;i<3;i++){ float f=i==0?1.3:i==1?6.2:11.2; if(p.z>f-.35) foot_=p.z-f; } base*=1.-.36*stand*smoothstep(.9,.0,foot_+.5*(b-.5)); base=mix(base,vec3(.33,.225,.145)*(.8+.4*grain),smoothstep(.70,.74,many(p*.62+31.)+.08*(b-.5))*.75*stand); base*=.94+.12*grain; }
  else if(s==1){ base*=.68+.5*b; base*=.9+.2*grain; } else if(s==10){ base*=.55+.8*speck(vec3(v_uv*vec2(38.,2.2),1.)); } else if(s==6){ base=mix(vec3(dot(base,vec3(.3,.5,.2))),base,.72); base*=.78+.40*speck(p*vec3(3.,3.,.9)); base*=.72+.45*speck(vec3(p.xy*7.,p.z*.6)); base*=.90+.2*sin(v_uv.x*520.)*sin(v_uv.y*520.)*seen(.012,foot)+.05; } else if(s==3){ gloss=.5; rough=.35; } else if(s==13){ base*=vec3(.62,.58,.60)*(.55+.8*b); } else if(s==9) base*=.7+.6*b;
  float dust=(s==13||s==3)?0.:smoothstep(.6,.95,n.z)*.30*(.4+a); base=mix(base,vec3(.42,.31,.21),dust);
  // Light: baked day and lamps, the sun itself, what the lake throws up again.
  float open=v_l.w, hole=s==12?clamp(1.+h*5.,.4,1.15):1.; vec3 D=normalize(vec3(-p.xy*.25,30.-p.z)), L=normalize(vec3(-p.xy,-6.)+n0*ring*.6+1e-3); float kd=clamp((max(dot(n,D),0.)+.30)/(max(dot(n0,D),0.)+.30),.3,1.7), kl=clamp((dot(n,L)+.55)/(dot(n0,L)+.55),.35,1.6);
  vec3 light=cDay.rgb*vec3(1.,.95,.87)*v_l.x*kd*hole+FIRE*v_l.y*kl*mix(.7,1.,hole); light+=(cDay.rgb*vec3(.030,.029,.028)+FIRE*.006)*(.25+.75*open)*hole*(.75+.25*n.z);
  float nl=max(dot(n,SUN),0.)*smoothstep(-.02,.12,dot(n0,SUN)); if(s==13) nl=.35+.65*abs(dot(n,SUN)); float sun=v_l.z>.01?sunAt(p)*v_l.z:0.; vec3 S=cDay.rgb*DUSTY*POWER*sun; light+=S*nl;
  if(p.z>.3){ vec3 back=vec3(SUN.xy,-SUN.z); vec2 w=p.xy+SUN.xy/SUN.z*p.z; float hit=length(w)<25.?sunAt(vec3(w,0.)):0.; if(hit>0.) light+=cDay.rgb*DUSTY*hit*max(dot(n,back),0.)*(.05+.55*net(w*1.3+p.xy*.4))*.55*open; }
  float l2=max(t*t,.4), ne=max(dot(n,-d),0.); light+=vec3(1.,.8,.58)*cEye.w*ne*(cMisc.x>.5?0.:1.)/(1.+l2*.09);
  vec3 col=base*light; vec3 H=normalize(SUN-d), re=reflect(d,n); float fres=.04+.96*pow(1.-ne,5.); col+=S*nl*gloss*pow(max(dot(n,H),0.),mix(160.,14.,rough))*(1.6); col+=gloss*fres*(cDay.rgb*v_l.x*1.2*max(re.z,0.)+FIRE*v_l.y*.7);
  o_color=vec4(rtsEncodeScene(airy(col,E,d,t,dots(gl_FragCoord.xy+cRight.w*37.))),1.);
}
)";
    static constexpr const char* kWaterVs="out vec3 v_at; void main(){ v_at=vec3((vec2(gl_VertexID&1,gl_VertexID>>1)*2.-1.)*27.,0.); gl_Position=onto(v_at); }\n";
    // The lake: what lies on its bed, blue-green with the depth, and as much of the upside-down hall as water throws back at this slant.
    static constexpr const char* kWaterFs=R"(
in vec3 v_at; layout(location=0) out vec4 o_color;
float ground(float r){ float x=clamp((r-9.)/16.,0.,1.); return -4.2*(1.-x*x*(3.-2.*x)); }
// Rings that spread where drops fall: under each harp all the time, elsewhere now and then.
vec2 rings(vec2 p,float foot){ vec2 s=vec2(0.); float T=cRight.w; for(int i=0;i<9;i++){ vec2 c; float beat, id=float(i); if(i<6){ c=i%3==0?vec2(-6.,4.):i%3==1?vec2(8.5,8.):vec2(4.,-9.); beat=2.3+.7*id; } else beat=5.+1.7*id; float q=T/beat+id*.37, n=floor(q), a=(q-n)*beat; if(i>=6) c=(vec2(dice(vec3(n,id,1.)),dice(vec3(n,id,2.)))-.5)*34.; else c+=(vec2(dice(vec3(n,id,3.)),dice(vec3(n,id,4.)))-.5)*.5; vec2 e=p-c; float r=length(e), front=r-a*.62, w=.055+.035*a; float k=exp(-front*front/(w*w*6.))*exp(-a*.9)*smoothstep(0.,.1,a); s+=e/max(r,.02)*cos(front/w)*k*seen(w*5.,foot); } return s; }
void main(){ float r=length(v_at.xy); if(r>26.6) discard; vec3 q=v_at-cEye.xyz; float t=length(q); vec3 d=q/t; float foot=t*cUp.w, T=cRight.w;
  vec2 w=.006*(vec2(speck(vec3(v_at.xy*2.1,T*.3)),speck(vec3(v_at.yx*2.1+9.,T*.3)))-.5)*2.+.004*(vec2(speck(vec3(v_at.xy*7.,T*.7)),speck(vec3(v_at.yx*7.+9.,T*.7)))-.5)*2.*seen(.4,foot); vec2 o=rings(v_at.xy,foot); vec3 n=normalize(vec3(-w-o*.16,1.));
  float c=max(dot(n,-d),.02), F=.02+.98*pow(1.-c,5.); vec3 in_=refract(d,n,.75); float deep=-ground(r); vec3 bed=v_at+in_*(max(deep,.02)/max(-in_.z,.2)); deep=max(-ground(length(bed.xy)),.0); bed=v_at+in_*(max(deep,.02)/max(-in_.z,.2));
  float road=deep/max(-in_.z,.2); vec3 takes=vec3(.42,.085,.070), S=cDay.rgb*DUSTY*POWER; float k=many(vec3(bed.xy*.9,1.)), peb=speck(vec3(bed.xy*4.7,2.)); vec3 stone=mix(vec3(.20,.165,.12),vec3(.42,.36,.27),k)*(.7+.5*peb);
  float sun=sunAt(vec3(v_at.xy+(bed.xy-v_at.xy)*.5,0.)), under=sunAt(vec3(bed.xy+vec2(-SUN.x,-SUN.y)*deep*.55*-1.,0.)); vec3 light=S*under*.75*(.55+.9*net(bed.xy*1.2))*exp(-deep*takes)+cDay.rgb*.10*exp(-deep*takes*.8)+FIRE*.05*smoothstep(15.,25.,r);
  vec3 col=stone*light*exp(-road*takes); vec3 milk=vec3(.020,.105,.100); col+=milk*(1.-exp(-road*.30))*(cDay.rgb*.13+S*(.42*sun+.20*sunAt(vec3(v_at.xy+in_.xy*2.,0.))));
  // The slit itself and the lit air in it glitter on rings and ripples.
  vec3 re=reflect(d,n); float glint=pow(max(dot(re,SUN),0.),900.)*sun*18.; col=col*(1.-F)+S*glint; vec3 k2=vec3(exp(-max(t-2.,0.)*.0075)); col=col*k2+cDay.rgb*DUSTY*blade(cEye.xyz,d,t,dots(gl_FragCoord.xy+T*37.))*.043; o_color=vec4(rtsEncodeScene(col),1.-clamp(F*(1.+dot(o,normalize(d.xy+1e-4))*2.2),0.,1.)); }
)";
    static constexpr const char* kThreadVs=R"(
layout(location=0) in vec4 a_at; layout(location=1) in vec4 a_way; out vec3 v_at; out float v_side; out float v_thin; out float v_seed;
void main(){ vec3 p=a_at.xyz, w=a_way.xyz; float sway=.03*sin(cRight.w*.6+a_way.w*40.)*sin((p.z-6.)*.13); p.x+=sway; v_at=p; vec3 E=eyeNow(), r=p-E; float t=length(r), wide=abs(a_at.w), px=t*cUp.w*1.0, now=max(wide,px); vec3 s=cross(w,r); float l=length(s); s=l>1e-4?s/l:vec3(1.,0.,0.); p+=s*sign(a_at.w)*now; v_side=sign(a_at.w); v_thin=wide/now; v_seed=a_way.w; if(cMisc.x>.5) p.z=-p.z; gl_Position=onto(p); }
)";
    // A thread with beads of dew that run down it: bright in the sun, a hair of light elsewhere.
    static constexpr const char* kThreadFs=R"(
in vec3 v_at; in float v_side; in float v_thin; in float v_seed; layout(location=0) out vec4 o_color;
void main(){ if(v_at.z<0.) discard; vec3 E=eyeNow(), r=v_at-E; float t=length(r); float foot=t*cUp.w, bead=0.; for(int i=0;i<2;i++){ float q=v_at.z*(i==0?1.3:3.1)+cRight.w*(i==0?1.7:.9)*(.7+.6*v_seed)+v_seed*50., n=floor(q); bead+=smoothstep(.10,.0,abs(q-n-.5)*(i==0?.7:1.))*step(.45,dice(vec3(n,v_seed*200.,float(i)))); }
  bead=mix(.13,bead,seen(.35,foot)); float sun=sunAt(v_at); vec3 light=cDay.rgb*DUSTY*(sun*3.4*(.55+2.6*bead)+.10*(1.+3.*bead))+FIRE*.03*(1.+4.*bead); float a=v_thin*(1.-.35*v_side*v_side)*(.75+.25*bead); vec3 col=vec3(.62,.58,.50)*light*a*exp(-t*.0075); o_color=vec4(rtsEncodeScene(col),a*.85); }
)";
    static constexpr const char* kDuskVs="void main(){ gl_Position=vec4(vec2(gl_VertexID&1,gl_VertexID>>1)*2.-1.,.5,1.); }\n";
    static constexpr const char* kDuskFs="layout(location=0) out vec4 o_color; void main(){ o_color=vec4(0.,0.,0.,clamp(cBack.w,0.,1.)); }\n";
};
} // namespace genesis::world
