#pragma once
// The picture of the caves under the towers of M6-117 (CaveForm.h, Caves.h): one mesh with the light baked at its corners, the shafts of daylight worked out along every look,
// the flock on the vaults, grubs that glow, a weak lamp at the camera. Earth and patterns are those of the towers (Spires.h).
//
//   layer.init(dev, phone);  layer.give(dev, bytes, size) what Worker.cpp made (cave::pack);  each frame inside: layer.prepare(dev, way, frame, day, dark);  in the main pass: layer.draw(dev, bind);
#include "Caves.h"
#include "Spires.h"
#include "Volume.h"

namespace genesis::world {

class CaveLayer {
public:
    static constexpr int kBeams=12, kRow=128;
    /// step of the net the worker is asked for, metres
    static float step(bool phone) { return phone ? .75f : .5f; }
    bool init(gfx::Device& dev, bool phone=false) {
        phone_=phone; const auto with=[&](const char* block) { return std::string(AIVERSE_GLSL_FRAME)+kPlaceGlsl+block+(phone ? "#define BEAMS 6\n" : "#define BEAMS 12\n")+kAirs; }; const std::string head=with(kBlock), flock=with(kFlockBlock); gfx::ShaderDesc d; d.uniformSlots=2; d.textureSlots=1; const auto make=[&](gfx::ShaderHandle& s, const std::string& v, const std::string& f, const char* name) { d.glslVertex=v.c_str(); d.glslFragment=f.c_str(); d.label=name; s=dev.createShader(d); return s.valid(); };
        if (!make(wall_,head+kWallVs,head+kEarthGlsl+kWallFs,"caves") || !make(bird_,flock+kPose+kBirdVs,flock+kBirdFs,"caves, flock") || !make(close_,head+kPose+kCloseVs,head+kEarthGlsl+kCloseFs,"caves, close by") || !make(grub_,head+kGrubVs,head+kGrubFs,"caves, grubs") || !make(dusk_,kDuskVs,std::string(kBlock)+kDuskFs,"caves, dark of a shaft")) { error_=std::string("caves: ")+dev.lastError(); return false; }
        gfx::PipelineDesc p; p.shader=wall_; p.stride=sizeof(cave::Point); p.indexType=gfx::IndexType::UInt32; p.cull=gfx::CullMode::None; p.label="caves"; p.attrCount=4; p.attrs[0]={0,gfx::VertexFormat::Float3,0}; p.attrs[1]={1,gfx::VertexFormat::UByte4N,12}; p.attrs[2]={2,gfx::VertexFormat::UByte4N,16}; p.attrs[3]={3,gfx::VertexFormat::UByte4N,20}; wallPipe_=dev.createPipeline(p);
        gfx::PipelineDesc b; b.shader=bird_; b.indexType=gfx::IndexType::UInt16; b.cull=gfx::CullMode::None; b.label="caves, flock"; birdPipe_=dev.createPipeline(b);
        gfx::PipelineDesc c=b; c.shader=close_; c.stride=sizeof(spire::Fine::Corner); c.attrCount=2; c.attrs[0]={0,gfx::VertexFormat::Float4,0}; c.attrs[1]={1,gfx::VertexFormat::Float4,16}; c.label="caves, close by"; closePipe_=dev.createPipeline(c);
        { const auto one=spire::fine(); gfx::BufferDesc q; q.type=gfx::BufferType::Vertex; q.size=one.points.size()*sizeof(spire::Fine::Corner); q.data=one.points.data(); q.label="caves, close by"; closePoints_=dev.createBuffer(q); q.type=gfx::BufferType::Index; q.size=one.index.size()*2; q.data=one.index.data(); closeIndex_=dev.createBuffer(q); closeCorners_=std::uint32_t(one.index.size()); }
        b.shader=grub_; b.blend=gfx::BlendMode::Premultiplied; b.depthWrite=false; b.label="caves, grubs"; grubPipe_=dev.createPipeline(b); b.shader=dusk_; b.depthTest=false; b.label="caves, dark"; duskPipe_=dev.createPipeline(b);
        for (int k=0;k<2;++k) { body_[k]=spire::body(k==0); gfx::BufferDesc i; i.type=gfx::BufferType::Index; i.size=body_[k].index.size()*2; i.data=body_[k].index.data(); i.label="caves, flock"; birdIndex_[k]=dev.createBuffer(i); }
        const std::uint16_t quad[]{0,1,2,2,1,3}; gfx::BufferDesc i; i.type=gfx::BufferType::Index; i.size=sizeof quad; i.data=quad; i.label="caves, quad"; quad_=dev.createBuffer(i);
        if (!wallPipe_.valid() || !birdPipe_.valid() || !closePipe_.valid() || !grubPipe_.valid() || !duskPipe_.valid()) { error_=std::string("caves: ")+dev.lastError(); return false; } return true;
    }
    const std::string& error() const { return error_; }
    bool give(gfx::Device& dev, const std::uint8_t* bytes, std::size_t size, const cave::Field& field, int flock) {
        cave::Cave c; if (!cave::unpack(bytes,size,c) || c.index.empty()) return false; for (auto* q:{&points_,&index_}) if (q->valid()) dev.destroyBuffer(*q); drop(dev,places_); drop(dev,grubs_);
        gfx::BufferDesc b; b.type=gfx::BufferType::Vertex; b.size=c.points.size()*sizeof(cave::Point); b.data=c.points.data(); b.label="caves"; points_=dev.createBuffer(b); b.type=gfx::BufferType::Index; b.size=c.index.size()*4; b.data=c.index.data(); index_=dev.createBuffer(b); corners_=std::uint32_t(c.index.size());
        many_=std::uint32_t(c.grubs.size()); if (many_) { c.grubs.resize((many_+kRow-1)/kRow*kRow); gfx::TextureDesc d; d.width=kRow; d.height=int(c.grubs.size())/kRow; d.format=gfx::PixelFormat::RGBA32F; d.filter=gfx::Filter::Nearest; d.label="caves, grubs"; d.data=c.grubs.data(); grubs_=dev.createTexture(d); }
        shafts_=c.shafts; for (const auto& s:shafts_) tall_.push_back(field.towers()[std::size_t(s.tower)].tall); colony_.set(c,field,flock); gfx::TextureDesc d; d.width=kRow*2; d.height=(colony_.count()+kRow-1)/kRow; d.format=gfx::PixelFormat::RGBA32F; d.filter=gfx::Filter::Nearest; d.label="caves, flock"; places_=dev.createTexture(d); told_=false; return true;
    }
    bool ready() const { return points_.valid(); }
    cave::Colony& colony() { return colony_; }
    int drawn() const { return int(shown_[0]+shown_[1]+shown_[2]); }
    double took() const { return took_; }

    /// day: colour and strength of the daylight over the mouths, 1: a clear noon; soil, sand: of the planet; black: 0..1, how much of the picture is the dark of a shaft.
    void prepare(gfx::Device& dev, const cave::Way& w, const Frame& f, float3 day, bool dark, const SpireSpec& spec, double black) {
        const auto t=w.axes(); const Vec e=w.eye(); const auto pack=[](Vec v, double k) { return float4{float(v.x),float(v.y),float(v.z),float(k)}; }; Block& u=u_; u.right=pack(t.right,f.seconds>0 ? std::fmod(f.seconds,3600) : 0); u.up=pack(t.up,2*std::tan(f.camera.fovY*.5)/f.height); u.back=pack(t.back,black); u.eye=pack(e,.5+1.0*std::max(cave::ease(float(-e.z-36)/8),.8f*cave::ease((.5f-day.x)/.4f)));      // the lamp comes up where it is dark
        u.day={day.x,day.y,day.z,1}; u.soil={spec.soil[0],spec.soil[1],spec.soil[2],float(Dot::size(f.height))}; u.sand={spec.sand[0],spec.sand[1],spec.sand[2],0};
        // The nearest shafts are seen in the haze; a far one in another hall is behind rock.
        order_.clear(); for (std::size_t i=0;i<shafts_.size();++i) order_.push_back({float(std::hypot(shafts_[i].x-e.x,shafts_[i].y-e.y)),i}); std::sort(order_.begin(),order_.end()); for (int i=0;i<kBeams;++i) { u.shaft[i]={0,0,1,0}; u.deep[i]={0,0,0,0}; if (std::size_t(i)<order_.size()) { const auto q=order_[std::size_t(i)].second; const auto& s=shafts_[q]; if (order_[std::size_t(i)].first>60) break; u.shaft[i]={s.x,s.y,s.r,.5f+.5f*cave::ease((tall_[q]-8)/18)}; u.deep[i]={s.out+1.2f,s.floor,0,0}; } }
        fly(dev,f,dark,e);
    }
    /// Over the scene outside, in a shaft: only the dark that grows.
    void shade(double black) { u_.back.w=float(black); }
    void drawShade(gfx::Device& dev) { if (u_.back.w<=.001f) return; dev.setPipeline(duskPipe_); dev.setUniforms(0,&u_,sizeof(Block)); dev.setIndexBuffer(quad_); dev.drawIndexed(6); }
    void draw(gfx::Device& dev, const std::function<void()>& bind) {
        if (!points_.valid()) return; dev.setPipeline(wallPipe_); bind(); dev.setUniforms(0,&u_,sizeof(Block)); dev.setVertexBuffer(points_); dev.setIndexBuffer(index_); dev.drawIndexed(corners_);
        if (shown_[2]) { dev.setPipeline(closePipe_); bind(); dev.setTexture(0,places_); u_.misc={0,0,0,0}; dev.setUniforms(0,&u_,sizeof(Block)); dev.setVertexBuffer(closePoints_); dev.setIndexBuffer(closeIndex_); dev.drawIndexed(closeCorners_,0,0,shown_[2]); }
        if (shown_[0] || shown_[1]) { dev.setPipeline(birdPipe_); bind(); dev.setTexture(0,places_); for (int k=0;k<2;++k) if (shown_[k]) { u_.misc={float(shown_[2]+(k ? shown_[0] : 0)),0,0,0}; std::copy(body_[k].points.begin(),body_[k].points.end(),u_.body.begin()); dev.setUniforms(0,&u_,sizeof u_); dev.setIndexBuffer(birdIndex_[k]); dev.drawIndexed(std::uint32_t(body_[k].index.size()),0,0,shown_[k]); } }
        if (many_) { dev.setPipeline(grubPipe_); bind(); dev.setTexture(0,grubs_); dev.setUniforms(0,&u_,sizeof(Block)); dev.setIndexBuffer(quad_); dev.drawIndexed(6,0,0,many_); }
        drawShade(dev);
    }
    void shutdown(gfx::Device& dev) {
        for (auto* q:{&points_,&index_,&birdIndex_[0],&birdIndex_[1],&quad_,&closePoints_,&closeIndex_}) { if (q->valid()) dev.destroyBuffer(*q); *q={}; } drop(dev,places_); drop(dev,grubs_); for (auto* p:{&wallPipe_,&birdPipe_,&closePipe_,&grubPipe_,&duskPipe_}) { if (p->valid()) dev.destroyPipeline(*p); *p={}; } for (auto* s:{&wall_,&bird_,&close_,&grub_,&dusk_}) { if (s->valid()) dev.destroyShader(*s); *s={}; } }

private:
    // Blocks as the shaders have them; `body` only for the flock.
    struct Block { float4 right, up, back, eye, day, soil, sand, misc, shaft[kBeams], deep[kBeams]; };
    struct Whole : Block { std::array<std::array<float,4>,96> body; };
    void fly(gfx::Device& dev, const Frame& f, bool dark, Vec e) {
        const auto start=std::chrono::steady_clock::now(); shown_[0]=shown_[1]=shown_[2]=0; if (!colony_.count()) return; colony_.step(std::min(f.dt,.1f),f.seconds,dark); close_by_.clear(); near_.clear(); far_.clear(); const double close=phone_ ? 4 : 11; const std::size_t most=phone_ ? 40 : 220;
        for (std::size_t i=0;i<std::size_t(colony_.count());++i) { spire::Bird b; if (!colony_.bird(i,f.seconds,b)) continue; const double d=std::hypot(b.at[0]-e.x,b.at[1]-e.y,b.at[2]-e.z); if (d>95) continue; (d<close ? close_by_ : d<16 && near_.size()<1500 ? near_ : far_).push_back(b); }
        // The smooth body for the nearest only.
        if (close_by_.size()>most) { const auto off=[&](const spire::Bird& b) { return (b.at[0]-e.x)*(b.at[0]-e.x)+(b.at[1]-e.y)*(b.at[1]-e.y)+(b.at[2]-e.z)*(b.at[2]-e.z); }; std::nth_element(close_by_.begin(),close_by_.begin()+std::ptrdiff_t(most),close_by_.end(),[&](const auto& a, const auto& b) { return off(a)<off(b); }); near_.insert(near_.end(),close_by_.begin()+std::ptrdiff_t(most),close_by_.end()); close_by_.resize(most); }
        shown_[0]=std::uint32_t(near_.size()); shown_[1]=std::uint32_t(far_.size()); shown_[2]=std::uint32_t(close_by_.size()); near_.insert(near_.begin(),close_by_.begin(),close_by_.end()); near_.insert(near_.end(),far_.begin(),far_.end()); if (near_.empty()) return; const int rows=int(near_.size()+kRow-1)/kRow; near_.resize(std::size_t(rows)*kRow); dev.updateTexture(places_,0,0,kRow*2,rows,near_.data(),kRow*int(sizeof(spire::Bird)));
        took_=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
    }
    bool phone_=false, told_=false; std::string error_; Whole u_{}; std::vector<cave::Shaft> shafts_; std::vector<float> tall_; std::vector<std::pair<float,std::size_t>> order_; cave::Colony colony_; spire::Body body_[2]; std::vector<spire::Bird> close_by_, near_, far_; std::uint32_t corners_=0, many_=0, shown_[3]{}, closeCorners_=0; double took_=0;
    gfx::BufferHandle points_, index_, birdIndex_[2], quad_, closePoints_, closeIndex_; gfx::TextureHandle places_, grubs_; gfx::ShaderHandle wall_, bird_, close_, grub_, dusk_; gfx::PipelineHandle wallPipe_, birdPipe_, closePipe_, grubPipe_, duskPipe_;

    // cRight.w: seconds, cUp.w: a dot at one metre, cBack.w: the dark over all, cEye.w: the lamp; cShaft: axis, width, share of light; cDeep: where a shaft ends in the vault, the ground.
    static constexpr const char* kBlock="layout(std140) uniform U0 { vec4 cRight,cUp,cBack,cEye,cDay,cSoil,cSand,cMisc,cShaft[12],cDeep[12]; };\n";
    static constexpr const char* kFlockBlock="layout(std140) uniform U0 { vec4 cRight,cUp,cBack,cEye,cDay,cSoil,cSand,cMisc,cShaft[12],cDeep[12],cBody[96]; };\n";
    static constexpr const char* kAirs=R"(
vec4 onto(vec3 p){ vec3 r=p-cEye.xyz; return u_viewProj*vec4(place(vec3(dot(r,cRight.xyz),dot(r,cUp.xyz),dot(r,cBack.xyz))),1.); }
const vec3 GRUB=vec3(.10,.72,.62), LAMP=vec3(1.,.90,.76), MURK=vec3(.0040,.0034,.0030);
float bell(float x){ float a=.147*x*x, b=x*x*(1.27324+a)/(1.+a); return sign(x)*sqrt(1.-exp(-b)); }       // erf
// How wide the light of a shaft is at a height, and how much is left of it.
float wideAt(int i,float z){ return cShaft[i].z*(.52+.05*max(-z-1.,0.))+.018*max(cDeep[i].x-z,0.); }
float beamAt(vec3 p){ float s=0.; for(int i=0;i<BEAMS;i++){ if(cShaft[i].w<=0.) break; if(p.z>cDeep[i].x+1.) continue; float w=wideAt(i,p.z), r=length(p.xy-cShaft[i].xy)/w, a=cShaft[i].z/w; s+=exp(-r*r)*a*a*cShaft[i].w; } return s; }
// Daylight that the dust throws at the eye along a look of t metres.
float beams(vec3 o,vec3 d,float t,out vec3 at){ float s=0.; at=vec3(0.); float flat_=length(d.xy);
  for(int i=0;i<BEAMS;i++){ if(cShaft[i].w<=0.) break; float a=0., b=t; if(abs(d.z)>1e-4){ float u=(cDeep[i].x-o.z)/d.z, v=(cDeep[i].y-.6-o.z)/d.z; a=max(a,min(u,v)); b=min(b,max(u,v)); } else if(o.z>cDeep[i].x) continue; if(b<=a) continue;
    vec2 h=o.xy-cShaft[i].xy; float m=flat_>1e-4?-dot(h,d.xy)/(flat_*flat_):a, c=clamp(m,a,b), z=o.z+d.z*c, w=wideAt(i,z), k=cShaft[i].z/w; vec2 q=h+d.xy*(flat_>1e-4?m:0.); float r=dot(q,q)/(w*w); if(r>9.) continue;
    float f=flat_/w, l=f*(b-a)<.02?b-a:.886227*(bell((b-m)*f)-bell((a-m)*f))/f, g=exp(-r)*l*k*k*cShaft[i].w; s+=g; at+=(o+d*c)*g; }
  at/=max(s,1e-6); return 13.*(1.-exp(-s/13.)); }
vec3 murky(vec3 col,float t){ float k=exp(-t*.012); return col*k+MURK*(1.-k); }
)";
    static constexpr const char* kWallVs=R"(
layout(location=0) in vec3 a_at; layout(location=1) in vec4 a_n; layout(location=2) in vec4 a_from; layout(location=3) in vec4 a_more;
out vec3 v_at; out vec3 v_n; out vec3 v_from; out vec4 v_light; out vec2 v_more;
void main(){ v_at=a_at; v_n=a_n.xyz*2.-1.; v_from=a_from.xyz*2.-1.; v_light=vec4(a_from.w*a_from.w*2.,a_more.x*a_more.x*1.5,a_more.y*a_more.y*2.,a_n.w); v_more=a_more.zw; gl_Position=onto(a_at); }
)";
    // Beds of earth with streaks where water once ran, dust and droppings on the ground, a polish where thousands of wings have brushed.
    static constexpr const char* kWallFs=R"(
in vec3 v_at; in vec3 v_n; in vec3 v_from; in vec4 v_light; in vec2 v_more; layout(location=0) out vec4 o_color;
void main(){
  vec3 r=v_at-cEye.xyz; float t=length(r); vec3 d=r/t, n0=normalize(v_n), spot; float foot=t*cUp.w, beam=beams(cEye.xyz,d,t,spot);
  if(v_more.y>.9){ o_color=vec4(rtsEncodeScene(cDay.rgb*(1.6+beam*.02)),1.); return; }
  float e=max(foot*1.5,.004), h=skin(v_at,foot); vec3 g=(vec3(skin(v_at+vec3(e,0,0),foot),skin(v_at+vec3(0,e,0),foot),skin(v_at+vec3(0,0,e),foot))-h)/e; float flat_=smoothstep(.55,.9,n0.z); vec3 n=normalize(n0-(g-n0*dot(g,n0))*mix(1.,.62,flat_));
  float a=speck(v_at*vec3(.7,.7,.5)), streak=speck(vec3(v_at.xy*2.6,v_at.z*.20)+5.), bed=speck(vec3(v_at.xy*.16,v_at.z*1.5+1.6*a)), grain=speck(v_at*38.), blot=speck(TURN*v_at*.34+4.);
  vec3 base=mix(cSoil.rgb*.62,mix(cSoil.rgb,cSand.rgb,.40),.12+.62*bed); base=mix(base,cSoil.rgb*vec3(.34,.29,.28),smoothstep(.42,.80,streak)*.75*(1.-flat_)); base=mix(base,cSand.rgb*.85,smoothstep(.62,.86,blot)*.45); base*=(.72+.40*v_more.x)*(.80+.34*a)*mix(1.,.80+.40*grain,seen(.05,foot));
  // The ground: dust, pale droppings under where they hang, crumbs of the vault.
  float dust=flat_*smoothstep(.25,.65,a+.25*n.z), pale=flat_*smoothstep(.60,.78,speck(v_at*1.9)*.55+speck(v_at*7.3)*.45); base=mix(base,mix(cSoil.rgb,cSand.rgb,.42)*(.72+.35*grain),dust*.75); base=mix(base,vec3(.42,.38,.31),pale*.45); base*=1.+clamp(h*4.2,-.48,.30);
  float open=v_light.w, hole=clamp(1.+h*7.,.35,1.15); vec3 from=normalize(v_from+n0*1e-3); float turn=clamp((max(dot(n,from),0.)+.06)/(max(dot(n0,from),0.)+.22),0.,1.9);
  vec3 day=cDay.rgb, red=mix(vec3(1.),base*2.6,.75), light=(day*(v_light.x*1.35+v_light.z*1.5*red)+GRUB*v_light.y*1.7)*turn*mix(.6,1.,hole); light+=(day*.010*red+vec3(.0035,.0040,.0046))*open*hole;
  float l2=max(t*t,.3), nl=max(dot(n,-d),0.), cone=smoothstep(-1.,.6,dot(d,-cBack.xyz)); vec3 lamp=LAMP*cEye.w*cone/(1.+l2*.085); light+=lamp*nl*mix(.55,1.,open)*hole;
  float gloss=pow(max(dot(n,-d),0.),22.)*(.35+.65*smoothstep(.5,.8,streak))*(1.-dust); vec3 col=base*light+lamp*gloss*.055;
  vec3 half_=normalize(from-d); col+=(day*v_light.z+GRUB*v_light.y)*pow(max(dot(n,half_),0.),26.)*.10*(1.-dust);
  col=murky(col,t); float mote=.72+.56*speck(TURN*spot*.45+vec3(0.,0.,cRight.w*.08))*(.7+.6*speck(TURN*spot*1.7+vec3(cRight.w*.05,0.,cRight.w*.14))); col+=day*beam*.066*mote; o_color=vec4(rtsEncodeScene(col),1.);
}
)";
    // One animal as it hangs or flies: q in spans, w how far out on the wing; the answer in spans, in the axes of the caves.
    static constexpr const char* kPose=R"(
vec3 pose(vec4 q,vec4 way,vec3 to,vec3 side,vec3 top){ float s=abs(q.w); vec3 p;
  if(way.w<0.){ // hangs by its feet, head down, the wings wrapped round it; now and then one stretches
    float phase=-1.-way.w, wake=pow(max(sin(cRight.w*(.21+.2*phase)+phase*40.),0.),30.), wrap=mix(1.35,.55,wake), sway=sin(cRight.w*(.7+phase)+phase*20.)*.05; float x=abs(q.x), r=.085+.05*wake+q.z*.8; vec3 own=vec3(way.xy,0.), face=vec3(-way.y,way.x,0.); float a=min(x/(.085+.05*wake),3.6*wrap)*.62, e=sign(q.x);
    p=s<.02?vec3(q.x,q.z,0.):vec3(e*sin(a)*r*(1.15-.2*s)+e*wake*s*.22,cos(a)*r*.9-.02,0.); float down=.43+(s<.02?q.y:q.y*1.75+.015)*.92-s*.16, slim=(.42+.70*smoothstep(.02,.34,down))*(1.-.45*smoothstep(.46,.70,down)); p.xy*=slim; p.x+=sway*down; return own*p.x*1.08+face*p.y*1.08+vec3(0.,0.,-down*.86);
  }
  float beat=way.w*6.2831853, up=sin(beat)*.75+.16, late=sin(beat-1.1)*.55, turn=up+late*max(s-.45,0.), y=q.y-(.5+.5*cos(beat))*.05*s; p=vec3(q.x*cos(turn),y,q.z+abs(q.x)*sin(turn)-.05*sin(beat)); return side*p.x+to*p.y+top*p.z; }
void axes(vec4 way,out vec3 to,out vec3 side,out vec3 top){ to=normalize(way.xyz+vec3(0.,0.,1e-4)); side=cross(to,vec3(0.,0.,1.)); float l=length(side); side=l>.05?side/l:vec3(1.,0.,0.); top=cross(side,to); }
)";
    static constexpr const char* kBirdVs=R"(
uniform highp sampler2D tex0; out vec3 v_at; out vec3 v_own; out vec3 v_lit;
void main(){ int who=gl_InstanceID+int(cMisc.x+.5); ivec2 cell=ivec2((who&127)*2,who>>7); vec4 at=texelFetch(tex0,cell,0), way=texelFetch(tex0,cell+ivec2(1,0),0), q=cBody[gl_VertexID]; float size=at.w; vec3 to, side, top; axes(way,to,side,top); if(way.w>=0.) size=max(size,length(at.xyz-cEye.xyz)*cUp.w*cSoil.w*2.2);
  v_own=vec3(q.xy,abs(q.w)); v_at=at.xyz+pose(q,way,to,side,top)*size; float day=beamAt(v_at); v_lit=cDay.rgb*(day*.85+.035)+vec3(.004); gl_Position=onto(v_at); }
)";
    static constexpr const char* kCloseVs=R"(
layout(location=0) in vec4 a_q; layout(location=1) in vec4 a_face; uniform highp sampler2D tex0; out vec3 v_at; out vec3 v_n; out vec4 v_own; out vec3 v_lit; flat out float v_part; flat out float v_who;
void main(){ int who=gl_InstanceID; ivec2 cell=ivec2((who&127)*2,who>>7); vec4 at=texelFetch(tex0,cell,0), way=texelFetch(tex0,cell+ivec2(1,0),0); vec3 to, side, top; axes(way,to,side,top); vec3 p=pose(a_q,way,to,side,top);
  // How it faces once it hangs or beats its wings: two small steps over its skin go the same way.
  vec3 t=normalize(cross(a_face.xyz,abs(a_face.x)<.7?vec3(1.,0.,0.):vec3(0.,1.,0.))), b=cross(a_face.xyz,t); float out_=abs(a_q.w)>.02?2.:0.; const float E=.004; vec3 u=pose(a_q+vec4(t,t.x*out_)*E,way,to,side,top)-p, v=pose(a_q+vec4(b,b.x*out_)*E,way,to,side,top)-p; v_n=cross(u,v); float l=length(v_n); v_n=l>1e-12?v_n/l:top;
  v_own=vec4(a_q.xyz,abs(a_q.w)); v_part=a_face.w; v_who=fract(at.w*91.7+way.x*7.3); v_at=at.xyz+p*at.w; v_lit=cDay.rgb*(beamAt(v_at)*.85+.035)+vec3(.004); gl_Position=onto(v_at); }
)";
    static constexpr const char* kCloseFs=R"(
in vec3 v_at; in vec3 v_n; in vec4 v_own; in vec3 v_lit; flat in float v_part; flat in float v_who; layout(location=0) out vec4 o_color;
void main(){ vec3 r=v_at-cEye.xyz; float t=length(r); vec3 d=r/t, n=normalize(v_n); if(dot(n,d)>0.) n=-n; bool web=v_part>.5&&v_part<1.5, claw=v_part>3.5;
  // Hide with folds and warts; skin of the wing with veins that branch from the fingers and small creases across it.
  vec3 q=v_own.xyz; float fine=speck(q*(web?90.:150.)+v_who*17.), folds=speck(vec3(q.x*70.,q.y*(web?24.:110.),q.z*70.)+v_who*9.), warts=speck(q*420.), stain=speck(q*14.+v_who*31.); float vein=0.;
  if(web){ float a=speck(q*22.+v_who*5.)-.5, b=speck(q*47.+3.)-.5; vein=max(.45*smoothstep(.024,.0,abs(a)),.12*smoothstep(.035,.0,abs(b)))*smoothstep(9.,2.,t); }
  float bump=(folds*.6+fine*.4+warts*.25)*(claw?0.:1.)-vein*.35, at=web?.0022:.0014; vec3 dx=dFdx(v_at), dy=dFdy(v_at), across=cross(dy,n), down=cross(n,dx); float det=dot(dx,across); n=normalize(abs(det)*n-sign(det)*(dFdx(bump)*across+dFdy(bump)*down)*at*smoothstep(12.,3.,t)*2.);
  vec3 base=web?mix(vec3(.150,.092,.070),vec3(.085,.060,.052),stain):claw?vec3(.030,.026,.023):mix(vec3(.105,.092,.084),vec3(.062,.055,.052),stain); base*=(.80+.36*folds)*(1.-.45*vein); if(v_part<.5) base*=1.-.35*smoothstep(-.01,-.03,v_own.z);
  float nl=max(dot(n,-d),0.), cone=smoothstep(-1.,.6,dot(d,-cBack.xyz)); vec3 lamp=LAMP*cEye.w*cone/(1.+t*t*.085); float over=.5+.5*n.z, through=web?.30*(1.-.6*vein):0.;
  vec3 col=base*(v_lit*(.28+.72*over*over+through)+lamp*nl*1.25); if(web) col+=base*vec3(1.,.42,.26)*v_lit*through; float wet=pow(nl,claw?60.:24.)*(.4+.8*fine), rim=pow(1.-nl,4.); col+=lamp*wet*(claw?.10:web?.022:.040)+v_lit*rim*.045+v_lit*pow(max(dot(n,normalize(vec3(0.,0.,1.)-d)),0.),30.)*.12;
  vec3 spot; float beam=beams(cEye.xyz,d,t,spot); col=murky(col,t)+cDay.rgb*beam*.066; o_color=vec4(rtsEncodeScene(col),1.); }
)";
    static constexpr const char* kBirdFs=R"(
in vec3 v_at; in vec3 v_own; in vec3 v_lit; layout(location=0) out vec4 o_color;
void main(){ vec3 r=v_at-cEye.xyz; float t=length(r); vec3 d=r/t, n=cross(dFdx(v_at),dFdy(v_at)); n=dot(n,n)>0.?normalize(n):-d; if(dot(n,d)>0.) n=-n; float skin=smoothstep(.03,.12,v_own.z), bone=smoothstep(.02,.0,abs(fract(v_own.z*4.2+v_own.y*1.5)-.5)*.2);
  vec3 base=mix(vec3(.115,.105,.10),vec3(.155,.105,.085),skin)*(1.-.45*bone*skin); float nl=max(dot(n,-d),0.), cone=smoothstep(-1.,.6,dot(d,-cBack.xyz)); vec3 lamp=LAMP*cEye.w*cone/(1.+t*t*.085), col=base*(v_lit*(.45+.55*max(n.z,0.)+.25*skin)+lamp*nl*1.1)+lamp*pow(nl,30.)*.05*(1.-.5*skin);
  vec3 spot; float beam=beams(cEye.xyz,d,t,spot); col=murky(col,t)+cDay.rgb*beam*.066; o_color=vec4(rtsEncodeScene(col),1.); }
)";
    static constexpr const char* kGrubVs=R"(
uniform highp sampler2D tex0; out vec2 v_on; out float v_far; out float v_who;
void main(){ vec4 g=texelFetch(tex0,ivec2(gl_InstanceID&127,gl_InstanceID>>7),0); vec2 c=vec2(gl_VertexID&1,gl_VertexID>>1)*2.-1.; float who=fract(float(gl_InstanceID)*.61803), t=length(g.xyz-cEye.xyz), a=who*6.28+.5*sin(cRight.w*(.3+.4*who)+who*30.), size=max(g.w*6.,t*cUp.w*3.); vec2 q=vec2(c.x*cos(a)-c.y*sin(a),c.x*sin(a)+c.y*cos(a))*size; v_on=c*size/g.w; v_far=t; v_who=who; gl_Position=onto(g.xyz+cRight.xyz*q.x+cUp.xyz*q.y+(cEye.xyz-g.xyz)/t*min(.14,t*.3)); }
)";
    // A soft body of three beads that glows from within, with a faint halo in the damp.
    static constexpr const char* kGrubFs=R"(
in vec2 v_on; in float v_far; in float v_who; layout(location=0) out vec4 o_color;
void main(){ float bend=.30*sin(v_on.x*1.1+v_who*20.+cRight.w*.8), y=v_on.y-bend, x=clamp(v_on.x,-1.3,1.3), wide=.42+.09*cos(v_on.x*7.), r=length(vec2(v_on.x-x,y)), px=v_far*cUp.w*8., body=smoothstep(wide+max(.12,px),wide-max(.12,px),r), pulse=.72+.28*sin(cRight.w*(.5+.5*v_who)+v_who*50.), halo=exp(-r*r*.42)*smoothstep(6.,3.,length(v_on));
  vec3 core=mix(vec3(.10,.72,.62),vec3(.55,1.,.86),smoothstep(wide,.0,r)); vec3 col=(core*body*(.75+.25*cos(v_on.x*7.))*1.15+vec3(.05,.42,.38)*halo*.13)*pulse*exp(-v_far*.02); o_color=vec4(rtsEncodeScene(col),body*.9); }
)";
    static constexpr const char* kDuskVs="void main(){ gl_Position=vec4(vec2(gl_VertexID&1,gl_VertexID>>1)*2.-1.,.5,1.); }\n";
    static constexpr const char* kDuskFs="layout(location=0) out vec4 o_color; void main(){ o_color=vec4(0.,0.,0.,clamp(cBack.w,0.,1.)); }\n";
};
} // namespace genesis::world
