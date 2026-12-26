#pragma once
// The rooms inside the rusty machine as they are drawn (a part of Settlement.h): one shader for walls and things, up to eight lamps a room, the first four with shadows
// from maps that are drawn once, dust in their beams, rusty iron, tread plate, glowing metal, screens. Nothing of it exists before somebody comes near the open machine.
// All light is counted in the metres of CrawlerPlan.h, so it does not depend on where the machine stands.
#include "Air.h"
#include "CrawlerForm.h"
#include "CrawlerInside.h"
#include "Layer.h"
#include "Shade.h"
#include "Suns.h"
#include "engine/render/Shaders.h"
#include <cstring>
#include <functional>
#include <string>

namespace genesis::world {
namespace gfx=aiverse::gfx;

class CrawlerRooms {
public:
    static constexpr double kNearBy=132, kGone=200;       // metres: made and drawn from here, given back beyond
    /// Where the machine stands: its middle in the axes of the body, and how far the nose is open.
    struct Place { Vec at, x, y, up; double open=1; float soil[3]{.47f,.315f,.185f}; };

    bool init(gfx::Device& dev, bool lean) {
        lean_=lean; const std::string apart=Suns::many ? "#define SUNS_APART\n" : "", v=std::string(AIVERSE_GLSL_FRAME)+kPlaceGlsl+kBlock+kVertex, f=std::string(AIVERSE_GLSL_FRAME)+(lean ? "#define LEAN\n" : "")+apart+airGlsl(4)+kBlock+pagedShadowGlsl()+sunsShade("cAt.w")+kFragment, c=std::string(kBlock)+kCast;
        gfx::ShaderDesc d; d.uniformSlots=kSunUniforms; d.textureSlots=kSunTextures; d.glslVertex=v.c_str(); d.glslFragment=f.c_str(); d.label="crawler rooms"; shader_=dev.createShader(d); if (!shader_.valid()) { error_="crawler rooms: "+std::string(dev.lastError()); return false; }
        d.uniformSlots=1; d.textureSlots=0; d.glslVertex=c.c_str(); d.glslFragment="in vec4 v_tile;\nvoid main(){ if(max(abs(v_tile.x),abs(v_tile.y))>v_tile.w) discard; }\n"; d.label="crawler rooms, lamps"; cast_=dev.createShader(d); if (!cast_.valid()) { error_="crawler rooms, lamps: "+std::string(dev.lastError()); return false; }
        gfx::PipelineDesc p; p.shader=shader_; p.stride=sizeof(hamlet::Point); p.indexType=gfx::IndexType::UInt32; p.cull=gfx::CullMode::None; p.label="crawler rooms"; p.attrCount=5;
        p.attrs[0]={0,gfx::VertexFormat::Float3,0}; p.attrs[1]={1,gfx::VertexFormat::UByte4,12}; p.attrs[2]={2,gfx::VertexFormat::UByte4N,16}; p.attrs[3]={3,gfx::VertexFormat::Float2,20}; p.attrs[4]={4,gfx::VertexFormat::UByte4N,28};
        pipe_=dev.createPipeline(p); p.shader=cast_; p.attrCount=1; p.depthOnly=true; p.depthBiasConstant=1; p.depthBiasSlope=1.5f; p.label="crawler rooms, lamps"; castPipe_=dev.createPipeline(p); return pipe_.valid() && castPipe_.valid();
    }
    const std::string& error() const { return error_; }
    std::size_t bytes() const { return bytes_; }
    std::size_t triangles() const { return triangles_; }
    bool shown() const { return shown_; }
    /// A bit for each room that is drawn.
    unsigned seen() const { unsigned o=0; if (shown_) for (int r=0;r<kRooms;++r) o|=unsigned(bool(seen_[std::size_t(r)]))<<r; return o; }

    /// eye: in the axes of the machine, metres. True while anything is to be drawn.
    bool prepare(gfx::Device& dev, const Frame& f, const Place& at, hamlet::V eye) {
        shown_=false; const double off=std::sqrt(camp::dot(eye,eye)); if (off>kGone) { release(dev); return false; } if (off>kNearBy || at.open<=0) return false;
        place_=at; eye_=eye; if (!made_) { build(); made_=true; loaded_=false; return false; }
        if (!loaded_) { std::size_t n=0; for (auto& p:parts_) if (!p.points.valid() && n<4'000'000) n+=load(dev,p); if (n) return false; loaded_=true; }
        if (!lamps_.valid()) shine(dev); choose(f); shown_=true; return true;
    }
    void draw(gfx::Device& dev, const Frame& f, const std::function<void()>& sun, const Air& air) {
        if (!shown_) return; triangles_=0; dev.setPipeline(pipe_); sun(); air.bind(dev,4); dev.setTexture(1,lamps_);
        for (int r=0;r<kRooms;++r) if (seen_[std::size_t(r)]) { Block b{}; fill(b,f,r); for (const auto& k:batches_[std::size_t(r)]) one(dev,b,k,&triangles_); }
    }
    void release(gfx::Device& dev) {
        for (auto& p:parts_) for (auto* b:{&p.points,&p.index}) if (b->valid()) dev.destroyBuffer(*b); drain(parts_); for (auto& b:batches_) drain(b); if (lamps_.valid()) dev.destroyTexture(lamps_); lamps_={}; made_=loaded_=shown_=false; bytes_=triangles_=0;
    }
    void shutdown(gfx::Device& dev) { release(dev); for (auto* p:{&pipe_,&castPipe_}) { if (p->valid()) dev.destroyPipeline(*p); *p={}; } for (auto* s:{&shader_,&cast_}) { if (s->valid()) dev.destroyShader(*s); *s={}; } }

private:
    static constexpr int kRooms=hamlet::rooms::kRooms, kThrow=4, kLamps=8, kBatch=32, kAcross=8, kDown=4;
    struct Part { hamlet::Mesh mesh; gfx::BufferHandle points, index; std::uint32_t count=0; };
    struct Batch { int part=0, n=0; float one[kBatch][4]{}, two[kBatch][4]{}; };
    struct Block { float right[4], ahead[4], up[4], at[4], eye[4], lo[4], hi[4], round[4], how[4], door[4], doorway[4], soil[4], lampAt[kLamps][4], lampTo[kLamps][4], lampHue[kLamps][4], clip[kThrow][16], one[kBatch][4], two[kBatch][4]; };
    static_assert(sizeof(Block)<=4096);

    void build() {
        auto in=hamlet::rooms::build(hamlet::rooms::Hull{}); for (auto& m:in.rooms) parts_.push_back({std::move(m)}); for (auto& m:in.forms) parts_.push_back({std::move(m)});
        for (int r=0;r<kRooms;++r) { Batch b; b.part=r; b.n=1; b.one[0][3]=1; b.two[0][0]=1; batches_[std::size_t(r)].push_back(b); }
        for (const auto& t:in.things) { auto& all=batches_[std::size_t(t.room)]; const int part=kRooms+t.form; Batch* b=nullptr; for (auto& q:all) if (q.part==part && q.n<kBatch) b=&q; if (!b) { all.push_back({}); b=&all.back(); b->part=part; }
            const float one[4]{float(t.at.x),float(t.at.y),float(t.at.z),float(t.scale)}, two[4]{float(std::cos(t.turn*planet::kPi/180)),float(std::sin(t.turn*planet::kPi/180)),float(t.tilt*planet::kPi/180),float(t.spin)}; std::copy(one,one+4,b->one[b->n]); std::copy(two,two+4,b->two[b->n]); ++b->n; }
    }
    std::size_t load(gfx::Device& dev, Part& m) {
        if (m.mesh.index.empty()) return 0; const auto p=m.mesh.packed(); gfx::BufferDesc b; b.type=gfx::BufferType::Vertex; b.size=p.size()*sizeof(hamlet::Point); b.data=p.data(); b.label="crawler rooms"; m.points=dev.createBuffer(b); std::size_t n=b.size;
        b.type=gfx::BufferType::Index; b.size=m.mesh.index.size()*4; b.data=m.mesh.index.data(); m.index=dev.createBuffer(b); n+=b.size; m.count=std::uint32_t(m.mesh.index.size()); m.mesh=hamlet::Mesh{}; bytes_+=n; return n;
    }
    static aiverse::render::mat4 look(const hamlet::rooms::Lamp& l, bool zero) {
        using namespace aiverse::render; const float3 a{float(l.at.x),float(l.at.y),float(l.at.z)}, d=normalize(float3{float(l.to.x),float(l.to.y),float(l.to.z)}); const float wide=float(std::min(l.wide+3,74.)*planet::kPi/180);
        return mat4::perspective(wide*2,1,kFrom,kTo,zero)*mat4::lookAt(a,a+d,std::fabs(d.z)>.8f ? float3{1,0,0} : float3{0,0,1});
    }
    static constexpr double kGlow=3.4;       // the eye has got used to the dark in there
    static constexpr float kFrom=.12f, kTo=26.f;
    /// The maps of all lamps in one sheet, once: what turns by itself is round. The tile is laid in the vertex shader, so it lies the same way in every API.
    void shine(gfx::Device& dev) {
        const int side=lean_ ? 256 : 512; gfx::TextureDesc t; t.width=side*kAcross; t.height=side*kDown; t.format=gfx::PixelFormat::Depth; t.filter=gfx::Filter::Nearest; t.renderTarget=true; t.label="crawler rooms, lamps"; lamps_=dev.createTexture(t); bytes_+=std::size_t(t.width)*t.height*4;
        gfx::PassDesc p; p.depthTarget=lamps_; p.requireLinkedPrograms=true; dev.beginPass(p); dev.setPipeline(castPipe_); const auto& all=hamlet::rooms::light(); zero_=dev.info().clipDepthZeroToOne;
        for (int r=0;r<kRooms;++r) for (int i=0;i<kThrow && i<int(all[std::size_t(r)].lamps.size());++i) { const auto& l=all[std::size_t(r)].lamps[std::size_t(i)]; if (l.wide<=0) continue; Block b{}; const auto m=look(l,zero_); std::memcpy(b.clip[0],m.m,64); const int k=r*kThrow+i; b.how[0]=1.f/kAcross; b.how[1]=1.f/kDown; b.how[2]=(float(k%kAcross)*2+1)/kAcross-1; b.how[3]=(float(k/kAcross)*2+1)/kDown-1; for (const auto& q:batches_[std::size_t(r)]) one(dev,b,q,nullptr); }
        dev.endPass();
    }
    /// Which rooms can be seen: from the one the eye is in through every opening that is in the picture.
    void choose(const Frame& f) {
        using namespace hamlet::rooms; seen_.fill(false); const auto inside=[&](const Box& b, double wider) { return eye_.x>b.lo.x-wider && eye_.x<b.hi.x+wider && eye_.y>b.lo.y-wider && eye_.y<b.hi.y+wider && eye_.z>b.lo.z-wider && eye_.z<b.hi.z+wider; };
        const auto near=[&](const Box& b) { if (inside(b,.6)) return true; const auto m=(b.lo+b.hi)*.5, h=(b.hi-b.lo)*.5; return f.needed(world(m),std::sqrt(camp::dot(h,h)))>=1; };
        std::vector<int> open; const auto see=[&](int r) { if (!seen_[std::size_t(r)]) { seen_[std::size_t(r)]=true; open.push_back(r); } }; const int in=roomAt(eye_);
        // From outside through the open nose, and out of it again.
        if (in<0) { see(kHold); see(kHall); } else see(in); static const std::array<Door,4> more{{ {kHall,kCabins,{{1.5,4.0,15.6},{3.1,5.5,16.3}}}, {kCabins,kBridge,{{.7,3.05,16.05},{1.9,4.4,18.0}}}, {kHold,kHall,{{7.5,-6,7},{12,6,8.6}}}, {kHall,kBridge,{{1.5,4.0,15.6},{3.1,5.5,16.3}}} }};
        const auto through=[&](const Door& d, int r) { if (d.a==d.b || (d.a!=r && d.b!=r) || !near(d.box)) return; see(d.a==r ? d.b : d.a); };
        for (std::size_t i=0;i<open.size();++i) { const int r=open[i]; for (const auto& d:kDoors) through(d,r); for (const auto& d:more) through(d,r); }
    }
    Vec world(hamlet::V p) const { return place_.at+place_.x*p.x+place_.y*p.y+place_.up*p.z; }
    void fill(Block& b, const Frame& f, int r) const {
        const auto set=[&](float* o, Vec v) { const auto q=f.toSceneAxis(v); o[0]=float(q.x/f.unit); o[1]=float(q.y/f.unit); o[2]=float(q.z/f.unit); }; const auto four=[](float* o, double x, double y, double z, double w) { o[0]=float(x); o[1]=float(y); o[2]=float(z); o[3]=float(w); };
        set(b.right,place_.x); set(b.ahead,place_.y); set(b.up,place_.up); const auto o=f.toScene(place_.at); four(b.at,o.x,o.y,o.z,f.unit); four(b.eye,eye_.x,eye_.y,eye_.z,2*std::tan(f.camera.fovY*.5)/f.height);
        const auto& box=hamlet::rooms::kBox[r]; const auto& l=hamlet::rooms::light()[std::size_t(r)]; four(b.lo,box.lo.x,box.lo.y,box.lo.z,std::fmod(f.seconds,3600.)); four(b.hi,r==hamlet::rooms::kHold ? 11 : r==hamlet::rooms::kHall ? hamlet::rooms::kBulkhead : r==hamlet::rooms::kBridge ? 17.6 : box.hi.x,box.hi.y,box.hi.z,r); four(b.round,l.round.r*kGlow*.45,l.round.g*kGlow*.45,l.round.b*kGlow*.45,lean_ ? 256 : 512); four(b.soil,place_.soil[0],place_.soil[1],place_.soil[2],0);
        const int n=std::min(int(l.lamps.size()),kLamps); four(b.how,n,r*kThrow,kFrom,kTo);
        // The opening the day comes in by: the leaning door of hold and hall, the panes of the bridge.
        using namespace hamlet::rooms; if (r==kHold || r==kHall) { const double z0=r==kHold ? kDeck0 : kDeck1, z1=r==kHold ? kTop0 : kTop1, z=(z0+z1)/2; four(b.door,doorAt(z),0,z,2*narrow(doorAt(z))*(z1-z0)*1.25*.55*place_.open); four(b.doorway,-.798,0,.602,1); } else if (r==kBridge) { four(b.door,17.4,0,19.2,2.6); four(b.doorway,-1,0,0,1); }
        for (int i=0;i<n;++i) { const auto& q=l.lamps[std::size_t(i)]; const auto d=hamlet::unit(q.to); const bool cone=i<kThrow && q.wide>0; four(b.lampAt[i],q.at.x,q.at.y,q.at.z,q.power*kGlow); four(b.lampTo[i],d.x,d.y,d.z,cone ? std::cos(q.wide*planet::kPi/180) : -2); four(b.lampHue[i],q.hue.r,q.hue.g,q.hue.b,cone ? q.beam : 0); if (cone) { const auto m=look(q,zero_); std::memcpy(b.clip[i],m.m,64); } }
    }
    void one(gfx::Device& dev, Block& b, const Batch& k, std::size_t* sum) const {
        const auto& p=parts_[std::size_t(k.part)]; if (!p.points.valid()) return; std::memcpy(b.one,k.one,sizeof b.one); std::memcpy(b.two,k.two,sizeof b.two); dev.setVertexBuffer(p.points); dev.setIndexBuffer(p.index); dev.setUniforms(0,&b,sizeof b); dev.drawIndexed(p.count,0,0,std::uint32_t(k.n)); if (sum) *sum+=p.count/3*std::size_t(k.n);
    }

    bool lean_=false, made_=false, loaded_=false, shown_=false, zero_=false; std::string error_; std::size_t bytes_=0, triangles_=0; Place place_; hamlet::V eye_; std::vector<Part> parts_; std::array<std::vector<Batch>,kRooms> batches_; std::array<bool,kRooms> seen_{};
    gfx::ShaderHandle shader_, cast_; gfx::PipelineHandle pipe_, castPipe_; gfx::TextureHandle lamps_;

    // cEye.w: width of a pixel at one metre. cLo.w: seconds. cHi.w: the room. cRound.w: texels of a lamp's map. cHow: lamps, first tile, near and far end of the maps
    // (for the maps themselves: size and place of the tile). cDoor.w: its area; cDoorway: the way its light goes.
    static constexpr const char* kBlock=R"(
layout(std140) uniform U0 { vec4 cRight, cAhead, cUp, cAt, cEye, cLo, cHi, cRound, cHow, cDoor, cDoorway, cSoil, lampAt[8], lampTo[8], lampHue[8]; mat4 lampClip[4]; vec4 cOne[32], cTwo[32]; };
vec3 turned(vec3 p,vec4 t,float s){ float a=t.z+t.w*s, c=cos(a), q=sin(a); p=vec3(p.x*c+p.z*q,p.y,p.z*c-p.x*q); return vec3(p.x*t.x-p.y*t.y,p.x*t.y+p.y*t.x,p.z); }
)";
    static constexpr const char* kCast=R"(
layout(location=0) in vec3 a_at; out vec4 v_tile;
void main(){ vec4 o=cOne[gl_InstanceID]; vec4 c=lampClip[0]*vec4(turned(a_at*o.w,cTwo[gl_InstanceID],0.)+o.xyz,1.); v_tile=c; gl_Position=vec4(c.xy*cHow.xy+cHow.zw*c.w,c.zw); }
)";
    static constexpr const char* kVertex=R"(
layout(location=0) in vec3 a_at; layout(location=1) in vec4 a_n; layout(location=2) in vec4 a_c; layout(location=3) in vec2 a_uv; layout(location=4) in vec4 a_l;
out vec3 v_pos; out vec3 v_at; out vec3 v_n; out vec3 v_own; out vec4 v_c; out vec4 v_l; out vec2 v_uv; flat out float v_skin;
void main(){ vec4 o=cOne[gl_InstanceID], t=cTwo[gl_InstanceID]; vec3 p=turned(a_at*o.w,t,cLo.w)+o.xyz; v_n=turned(a_n.xyz/127.5-1.,t,cLo.w); v_at=p; v_own=a_at*o.w+o.xyz*.37; v_c=vec4(a_c.rgb*a_c.rgb,a_c.a); v_l=a_l; v_uv=a_uv*o.w; v_skin=a_n.w;
  v_pos=cAt.xyz+cRight.xyz*p.x+cAhead.xyz*p.y+cUp.xyz*p.z; gl_Position=u_viewProj*vec4(place(v_pos),1.); }
)";
    static constexpr const char* kFragment=R"(
uniform highp sampler2D tex1;
in vec3 v_pos; in vec3 v_at; in vec3 v_n; in vec3 v_own; in vec4 v_c; in vec4 v_l; in vec2 v_uv; flat in float v_skin;
layout(location=0) out vec4 o_color;
#ifdef LEAN
#define DUST 3
#else
#define DUST 9
#endif
float dice(vec3 i){ i=mod(i,289.); return fract(sin(dot(i,vec3(127.1,311.7,74.7)))*4375.8547); }
float speck(vec3 p){ vec3 i=floor(p), f=p-i; f=f*f*(3.-2.*f); return mix(mix(mix(dice(i),dice(i+vec3(1,0,0)),f.x),mix(dice(i+vec3(0,1,0)),dice(i+vec3(1,1,0)),f.x),f.y),mix(mix(dice(i+vec3(0,0,1)),dice(i+vec3(1,0,1)),f.x),mix(dice(i+vec3(0,1,1)),dice(i+vec3(1,1,1)),f.x),f.y),f.z); }
float many(vec3 p){ return speck(p)*.55+speck(p*2.13+7.)*.28+speck(p*4.7+3.)*.17; }
float line(float x,float step,float w,float foot){ float d=abs(fract(x/step+.5)-.5)*step, a=max(foot,w); return smoothstep(a,a*.35,d)*min(w/a,1.); }
// Metres to the first thing a lamp meets at a texel of its map, and whether the place lies before it.
float far(ivec2 t,ivec2 lo,ivec2 hi){ float d=texelFetch(tex1,clamp(t,lo,hi),0).r; return cHow.z*cHow.w/(cHow.w-d*(cHow.w-cHow.z)); }
bool tile(int i,vec3 p,out vec2 m,out float w,out ivec2 lo){ vec4 c=lampClip[i]*vec4(p,1.); w=c.w; int k=int(cHow.y+.5)+i; vec2 cell=vec2(float(k%8),float(k/8)); lo=ivec2(0); m=vec2(0.); if(w<cHow.z) return false; vec2 a=c.xy/w; if(max(abs(a.x),abs(a.y))>1.) return false;
  if(u_shadow.x>.5){ a.y=-a.y; cell.y=3.-cell.y; } lo=ivec2(cell*cRound.w+.5); m=(cell+a*.5+.5)*cRound.w-.5; return true; }
float held(int i,vec3 p,vec3 n){ vec2 m; float w; ivec2 lo; float d=length(p-lampAt[i].xyz); if(!tile(i,p+n*(.006+.006*d),m,w,lo)) return 1.; ivec2 hi=lo+int(cRound.w)-1; w-=.012+.006*w; float lit=0.;
#ifdef LEAN
  vec2 f=fract(m); ivec2 a=ivec2(floor(m)); vec4 s=step(vec4(w),vec4(far(a,lo,hi),far(a+ivec2(1,0),lo,hi),far(a+ivec2(0,1),lo,hi),far(a+ivec2(1),lo,hi))); return mix(mix(s.x,s.y,f.x),mix(s.z,s.w,f.x),f.y);
#else
  // A lamp is a disc of some eight centimetres: the edge widens with the way from what throws it.
  float turn=6.2831853*fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715)))), way=0., met=0.; for(int j=0;j<5;++j){ float r=(float(j)+.5)*1.6, q=turn+float(j)*2.3999632, s=far(ivec2(floor(m+.5+r*vec2(cos(q),sin(q)))),lo,hi); if(s<w){ way+=s; met+=1.; } } if(met<.5) return 1.; way/=met;
  float wide=clamp(.05*(w-way)/way/w*cRound.w*.35,.7,9.); for(int j=0;j<10;++j){ float r=sqrt((float(j)+.5)/10.)*wide, q=turn+float(j)*2.3999632; vec2 e=m+r*vec2(cos(q),sin(q)), f=fract(e); ivec2 a=ivec2(floor(e)); a+=ivec2(step(vec2(.5),f)); lit+=step(w,far(a,lo,hi)); } return lit*.1;
#endif
}
float cone(int i,float c){ float o=lampTo[i].w; return smoothstep(o,mix(o,1.,.45),c); }
float ggx(float nh,float nl,float nv,float al){ float a2=al*al, d=nh*nh*(a2-1.)+1., k=al*.5; return a2/(3.14159265*d*d)*.25/((nv*(1.-k)+k)*(nl*(1.-k)+k)); }
// Height of a skin in metres: its slope tilts the normal.
float skin(int s,vec3 p,float near){
  if(s==1){ vec2 q=v_uv/.11, i=floor(q), f=fract(q)-.5; if(mod(i.x+i.y,2.)>.5) f=f.yx; f=vec2(f.x+f.y,f.x-f.y)*.7071; return .004*smoothstep(1.,.55,length(f*vec2(2.3,8.)))*near+.003*speck(p*3.); }
  if(s==0) return .004*speck(p*2.)+near*.0016*speck(p*31.); if(s==2) return .008*speck(p*1.1)+near*.0035*many(p*9.); if(s==6) return .03*speck(p*vec3(4.,4.,1.2))+near*.0015*speck(p*vec3(80.,80.,60.));
  if(s==9) return .05*many(p*2.6+vec3(0.,0.,cLo.w*.05)); if(s==10) return near*.004*speck(p*vec3(26.,26.,3.)); if(s==13) return .003*line(v_uv.x+cLo.w*.35,.28,.03,.004); return .0015*speck(p*2.)+near*.0006*speck(p*40.); }
void main(){
  int s=int(v_skin+.5); vec3 ray=v_at-cEye.xyz; float off=length(ray); vec3 v=-ray/max(off,1e-4), n=normalize(v_n), skew=cross(dFdx(v_at)*64.,dFdy(v_at)*64.), face=dot(skew,skew)>1e-12?normalize(skew):n; if(dot(face,v)<0.) face=-face; if(dot(n,face)<0.) n=-n;
  float foot=off*cEye.w, near=smoothstep(.02,.004,foot), rough=mix(.92,.28,v_c.a), metal=0., t=cLo.w; vec3 p=v_own, base=v_c.rgb, glow=vec3(0.);
  if(s!=7&&s!=8&&s!=12&&s!=14){ float e=max(foot*1.3,.0025), h0=skin(s,p,near); vec3 g; if(s==1||s==13){ vec2 du=dFdx(v_uv), dv=dFdy(v_uv); float hx=dFdx(h0), hy=dFdy(h0); vec3 px=dFdx(v_at), py=dFdy(v_at), r1=cross(py,n), r2=cross(n,px); float det=dot(px,r1); g=abs(det)>1e-12?sign(det)*(hx*r1+hy*r2)/abs(det):vec3(0.); }
    else g=(vec3(skin(s,p+vec3(e,0,0),near),skin(s,p+vec3(0,e,0),near),skin(s,p+vec3(0,0,e),near))-h0)/e; n=normalize(n-clamp(g-n*dot(g,n),-1.,1.)*(.4+1.1*v_l.a)*smoothstep(.10,.02,foot)); }
  float lift=n.z, stand=1.-smoothstep(.5,.85,abs(lift)), a=many(p*.8), b=many(p*4.3), dirt=v_l.b, runs=speck(vec3(p.xy*7.,p.z*.5))*.6+speck(vec3(p.xy*23.,p.z*1.1))*.4, oil=smoothstep(.55,.75,many(p*1.3+9.));
  if(s==0){ base*=.7+.6*a; metal=.35; rough=mix(.55,.8,b); base=mix(base,vec3(.16,.075,.035),smoothstep(.5,.75,b)*.5*dirt); }
  else if(s==1){ float worn=smoothstep(.45,.65,a); base=mix(base*(.6+.5*b),vec3(.20,.185,.16),worn*.5*skin(1,p,1.)/.007); metal=.7; rough=mix(.62,.36,worn); base=mix(base,vec3(.13,.065,.035),smoothstep(.52,.7,b)*.6); base=mix(base,vec3(.30,.20,.12),smoothstep(.5,.85,many(p*.9+30.))*.45); }
  else if(s==2){ base*=.62+.7*many(vec3(p.xy*1.6,p.z*.6)); base=mix(base,base*vec3(1.7,1.2,.85),smoothstep(.48,.75,b)*.7); base=mix(base,vec3(.035,.024,.018),smoothstep(.55,.8,many(p*1.7+31.))*.6); base=mix(base,base*.4,smoothstep(.5,.85,runs)*.7*stand); base*=1.-.45*line(v_uv.y,.62,.006,foot); rough=.72+.2*b; metal=.25; }
  else if(s==3){ float rust=smoothstep(.58,.72,b+.25*(dirt-.5)); base*=.75+.5*a; base=mix(base,vec3(.15,.07,.035),rust*.7); metal=.85*(1.-rust); rough=mix(clamp(rough,.3,.6),.85,rust); }
  else if(s==4){ base*=.7+.6*b; rough=.75; }
  else if(s==5){ float chip=smoothstep(.57,.63,many(p*3.1)*.7+speck(p*21.)*.12+.30*(dirt-.35)); base*=.8+.4*a; base=mix(base,mix(vec3(.13,.065,.035),vec3(.17,.16,.14),step(.66,b)),chip*.85); base=mix(base,base*.45,smoothstep(.5,.85,runs)*stand*dirt); rough=mix(clamp(rough,.35,.75),.88,chip); }
  else if(s==6){ base*=.7+.5*a; rough=.95; } else if(s==10){ base*=.55+.7*speck(p*vec3(24.,24.,2.)); rough=.8; } else if(s==11){ base*=.7; rough=.85; }
  else if(s==13){ base*=.7+.5*b; rough=.7; base=mix(base,vec3(.22,.14,.08),smoothstep(.5,.8,many(vec3(v_uv.x+t*.35,v_uv.y,1.)*4.))*.6); }
  else if(s==9){ float q=many(p*2.6+vec3(0.,t*.03,t*.05)), k=smoothstep(.36,.60,q); glow=mix(vec3(1.,.14,.015)*.5,vec3(1.,.50,.12)*7.,k*k); glow*=.92+.08*sin(t*5.+p.x*3.); base=vec3(.03); }
  if(s==8) glow=v_c.rgb*v_c.rgb*5.; if(s==9) metal=0.;
  if(s==12){ vec2 q=v_uv; float kind=fract(v_c.a*7.31), row=floor(q.y/.018), on; if(kind<.4){ float x=q.x*22., y=.5+.32*sin(x+t*2.2+v_c.a*40.)*speck(vec3(x*.6,floor(t*2.),v_c.a*9.)); on=smoothstep(.09,.0,abs(q.y/.23-y))+.10*step(.86,fract(q.x/.032)); } else on=step(.38,dice(vec3(floor(q.x/.011),row,floor(t*.7+row*.37)+v_c.a*50.)))*step(.35,fract(q.y/.018))*step(.12,fract(q.x/.011)); float far_=smoothstep(.010,.003,foot); glow=v_c.rgb*v_c.rgb*mix(.30,.05+1.5*on,far_)*(.93+.07*sin(t*31.)); base=vec3(.01); rough=.25; }
  if(s==14){ float q=many(vec3(p.xy*5.,p.z*2.2-t*2.6)), w=many(vec3(p.xy*11.,p.z*6.-t*4.)); glow=mix(vec3(.10,.30,1.),vec3(.75,.95,1.),smoothstep(.45,.75,q*.6+w*.4))*(1.4+3.*q)*(.55+.45*pow(clamp(dot(n,v),0.,1.),.7)); base=vec3(0.); }
  // Dust lies on what looks up.
  if(s!=12&&s!=14&&s!=9&&s!=8){ float lies=smoothstep(.6,.97,lift)*(.25+.75*a)*(s==1?.35:.75)*(.4+.6*dirt); base=mix(base,cSoil.rgb*.45,lies*.42); metal*=1.-lies*.6; rough=mix(rough,.95,lies*.7); }
  float nv=clamp(dot(n,v),.03,1.), al=max(rough*rough,.02); vec3 F0=mix(vec3(.04),base,metal), skinned=base*(1.-metal), sum=vec3(0.), dust=vec3(0.);
  vec3 lo=max(v_at-cLo.xyz,0.), hi=max(cHi.xyz-v_at,0.); vec3 near2=smoothstep(vec3(-.12),vec3(.75),min(lo,vec3(cHi.w<1.5?9.:hi.x,hi.yz))); float ao=mix(1.,near2.x*near2.y*near2.z,.55)*mix(1.,.62,dirt*smoothstep(.62,.35,a));
  int lamps=int(cHow.x+.5);
  for(int i=0;i<8;++i){ if(i>=lamps) break; vec3 w=lampAt[i].xyz-v_at; float d2=dot(w,w), d=sqrt(d2); vec3 l=w/max(d,1e-3); float nl=dot(n,l); vec3 c=lampHue[i].rgb*lampAt[i].w;
    if(lampTo[i].w<-1.){ float q=clamp((nl+.35)/1.35,0.,1.)/(d2+.12); sum+=(skinned*.31831+F0*.10)*c*q*ao; continue; }
    float k=cone(i,-dot(l,lampTo[i].xyz)); sum+=skinned*c*(.0075/(1.+d2*.12))*(.6-.3*dot(n,lampTo[i].xyz))*ao;      // what its spot throws back into the room
    if(nl<=0.||k<=0.) continue; float q=k*nl/(d2+.02)*held(i,v_at,face); if(q<=0.) continue; vec3 h=normalize(v+l); vec3 F=F0+(1.-F0)*pow(1.-max(dot(h,v),0.),5.); sum+=c*q*(skinned*.31831*(1.-F)+F*min(ggx(max(dot(n,h),0.),nl,nv,al),14.)); }
  vec3 re=reflect(-v,n); sum+=cRound.rgb*(skinned*(.75+.35*lift)+(F0+(max(vec3(1.-rough),F0)-F0)*pow(1.-nv,5.))*(.7+.9*smoothstep(-.3,.8,re.z)))*ao;
  // The day: from the opening as a sheet of light, the sun itself where its shadow map lets it in.
  vec3 up=normalize(cAt.xyz*cAt.w+aEye.xyz); float mu=dot(up,aTo.xyz); vec3 sky=airSky(mu)*.31831, sunny=airSun(max(length(v_pos*cAt.w+aEye.xyz),aSize.x),mu)*.31831, ground=cSoil.rgb*(sunny*max(mu,0.)*smoothstep(-.02,.04,mu)+sky);
  if(cDoor.w>0.){ vec3 w=cDoor.xyz-v_at; float d2=dot(w,w); vec3 l=w*inversesqrt(d2+.01); float out_=max(dot(-l,cDoorway.xyz),0.), q=cDoor.w*out_*clamp((dot(n,l)+.25)/1.25,0.,1.)/(3.14159*d2+cDoor.w); sum+=(skinned+F0*.25)*mix(ground*1.8,sky*3.2,.45+.35*n.z)*q*ao;
    if(cHi.w<1.5){ vec3 m=normalize(cRight.xyz*n.x+cAhead.xyz*n.y+cUp.xyz*n.z), g=normalize(cRight.xyz*face.x+cAhead.xyz*face.y+cUp.xyz*face.z); float nl=max(dot(m,aTo.xyz),0.)*smoothstep(-.02,.04,mu); if(nl>0.&&v_at.x>-9.){ sum+=(skinned+F0*.3)*sunny*nl*sunShade(v_pos,g); }
#ifdef SUNS
      sum+=(skinned+F0*.3)*moreLight(v_pos,m,g,v,.12,1.,1.);
#endif
    } }
  if(aTorch.x>0.){ vec3 m=normalize(cRight.xyz*n.x+cAhead.xyz*n.y+cUp.xyz*n.z); sum+=(skinned+F0*.4)*torchOn(v_pos,m,m,cAt.w); }
  if(s==7){ vec3 d=normalize(v_pos); float m=dot(d,up); vec3 L, T; airHaze(d,m<0.?max(18./max(-m,.002),30.):1e30,L,T); glow=(m<0.?ground*T*.9:vec3(0.))+L; glow*=.55+.35*(1.-smoothstep(.45,.8,many(v_own*3.))); sum=vec3(0.); }
  sum+=glow;
  // Dust in the beams: from the eye to the place through this room only.
  vec3 d=ray/max(off,1e-4), inv=1./(d+vec3(equal(d,vec3(0.)))*1e-6), t0=(cLo.xyz-cEye.xyz)*inv, t1=(cHi.xyz-cEye.xyz)*inv; vec3 q0=min(t0,t1), q1=max(t0,t1); float in_=max(max(max(q0.x,q0.y),q0.z),0.), out_=min(min(min(q1.x,q1.y),q1.z),off), grain=fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715))));
  if(out_>in_+.05){ for(int i=0;i<4;++i){ if(i>=lamps||lampHue[i].w<=0.) continue; vec3 w=lampAt[i].xyz-cEye.xyz; float mid=dot(w,d), h=sqrt(max(dot(w,w)-mid*mid,.01)), a0=atan((in_-mid)/h), a1=atan((out_-mid)/h), got=0.;      // steps even in the angle seen from the lamp, so the light of each is the same
      for(int j=0;j<DUST;++j){ float x=mid+h*tan(mix(a0,a1,(float(j)+grain)/float(DUST))); vec3 y=cEye.xyz+d*x, l=normalize(y-lampAt[i].xyz); float c=dot(l,lampTo[i].xyz), k=smoothstep(max(lampTo[i].w,.80),mix(max(lampTo[i].w,.80),1.,.75),c)*exp(-.42*length(y-lampAt[i].xyz)); if(k<=.002) continue; vec2 m; float z; ivec2 o; if(tile(i,y,m,z,o)) k*=step(z-.03,far(ivec2(m+.5),o,o+int(cRound.w)-1)); got+=k*smoothstep(.15,.85,speck(y*2.6+vec3(0.,0.,-t*.06))); }
      dust+=lampHue[i].rgb*lampAt[i].w*lampHue[i].w*got/float(DUST)*(a1-a0)/h*.010; } }
  o_color=vec4(rtsEncodeScene(sum+dust),1.);
}
)";
};

} // namespace genesis::world
