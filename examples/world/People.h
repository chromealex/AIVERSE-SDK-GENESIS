#pragma once
// People in the streets of Cities.h: walkers on the pavements and squares, those who sit at a table or wait for a bus. Bodies, clothes and
// poses are made by tools/street/people.py; the ways come from the workers (`Lane` with 128 in its phase, examples/planet/Street.h). Who is where
// follows from the clock, so a street is the same for everybody. Light, shadow and haze are the scene's.
//
//   models(dev, bytes, size)      town/street/people.bin, inflated
//   begin(share); walk(...), stay(...) for what is loaded; draw(dev, f, cast, shared, size, bind)
#include "TownLight.h"
#include "Street.h"

namespace genesis::world {

class People {
public:
    static constexpr int kDetails=4, kLot=128;
    double seconds=0;
    const std::string& error() const { return error_; }
    bool ready() const { return points_.valid(); }

    bool init(gfx::Device& dev, const std::string& shared) {
        const auto fail=[&](const char* what) { error_=std::string(what)+": "+dev.lastError(); return false; };
        const std::string pose=std::string(kBlock)+kPose, v=std::string(AIVERSE_GLSL_FRAME)+kPlaceGlsl+airGlsl(1)+TownLight::glsl(5,6)+shared+pose+kVertex, f=std::string(AIVERSE_GLSL_FRAME)+airGlsl(1)+kShadowGlsl+shared+kBlock+kFragment, c=pose+kCast;
        gfx::ShaderDesc d; d.glslVertex=v.c_str(); d.glslFragment=f.c_str(); d.uniformSlots=5; d.textureSlots=7; d.label="People"; shader_=dev.createShader(d); if (!shader_.valid()) return fail("people");
        d.glslVertex=c.c_str(); d.glslFragment="void main() {}\n"; d.uniformSlots=1; d.label="People, shadow"; castShader_=dev.createShader(d); if (!castShader_.valid()) return fail("people: shadow");
        gfx::PipelineDesc p; p.shader=shader_; p.stride=20; p.indexType=gfx::IndexType::UInt16; p.cull=gfx::CullMode::None; p.attrCount=5; p.label="People"; for (int i=0;i<5;++i) p.attrs[i]={std::uint32_t(i),i==3 ? gfx::VertexFormat::UByte4N : gfx::VertexFormat::UByte4,std::uint32_t(4*i)};
        pipe_=dev.createPipeline(p); p.shader=castShader_; p.depthOnly=true; p.depthBiasConstant=2; p.depthBiasSlope=2.5f; castPipe_=dev.createPipeline(p);
        return (pipe_.valid() && castPipe_.valid()) || fail("people: pipelines");
    }
    bool models(gfx::Device& dev, const std::uint8_t* p, std::size_t size) {
        if (points_.valid()) return true;
        std::uint32_t n[3]; if (size<16 || std::memcmp(p,"GPP1",4)) return false; std::memcpy(n,p+4,12); const std::size_t head=n[0]*44u, poses=std::size_t(n[0])*n[1]*n[2]*48; if (!n[0] || n[0]>64 || n[1]>64 || n[2]<=kWalk || size<16+head+poses) return false;
        bones_=int(n[1]); rows_=int(n[2]); const auto* h=p+16; const auto* d=p+16+head+poses; std::vector<std::uint8_t> points, index; kinds_.assign(n[0],{});
        for (auto& k:kinds_) { std::uint32_t sex; std::memcpy(&k.tall,h,4); std::memcpy(&k.stride,h+4,4); std::memcpy(&sex,h+8,4); k.female=sex; for (int l=0;l<kDetails;++l) { std::uint32_t c[2]; std::memcpy(c,h+12+8*l,8); const std::size_t a=c[0]*std::size_t(20), b=(c[1]*std::size_t(2)+3)&~std::size_t(3); if (std::size_t(p+size-d)<a+b) return false;
            k.part[l]={std::uint32_t(index.size()/2),c[1],std::int32_t(points.size()/20)}; points.insert(points.end(),d,d+a); index.insert(index.end(),d+a,d+a+b); d+=a+b; } h+=44; }
        gfx::TextureDesc t; t.width=bones_*3; t.height=int(n[0])*rows_; t.format=gfx::PixelFormat::RGBA32F; t.filter=gfx::Filter::Nearest; t.data=p+16+head; t.label="people, poses"; poses_=dev.createTexture(t);
        gfx::BufferDesc q; q.type=gfx::BufferType::Vertex; q.size=points.size(); q.data=points.data(); points_=dev.createBuffer(q); q.type=gfx::BufferType::Index; q.size=index.size(); q.data=index.data(); index_=dev.createBuffer(q);
        return points_.valid() && index_.valid() && poses_.valid();
    }

    /// Where somebody stands on the ground: the dark spot between the shoes and the road is laid by Street.
    struct Foot { float at[3], ahead[3], up[3], size; }; std::vector<Foot> feet;
    std::function<bool(Vec, double&, Vec*)> floor;        // as in Street

    /// share: of the people of a day that are out now.
    void begin(float share) { share_=share; feet.clear(); heap_.resize(kinds_.size()); cast_.resize(kinds_.size()); for (auto& k:heap_) for (auto& l:k) l.clear(); for (auto& k:cast_) for (auto& l:k) l.clear(); }
    void walk(const Frame& f, Vec centre, const std::vector<town::Lane>& lanes) {
        if (kinds_.empty()) return; const Street::Eye e(f); const Vec c=centre-f.eye;
        struct Goer { float at, side, phase, turn; std::uint32_t name; }; std::vector<Goer> all; std::uint32_t id=0; bool have=false;
        for (const auto& l:lanes) {
            if (!(l.phase&128)) continue; const Vec a=c+Vec{l.at[0],l.at[1],l.at[2]}; if (planet::dot(a,a)>kFar*kFar) continue;
            if (!have || l.id!=id) {
                have=true; id=l.id; all.clear(); const float L=l.next, most=l.most/8.f; const int n=int(most)+(town::chance(id^0x2f)<most-std::floor(most)); const float spread=l.count[0] ? l.count[0]*.1f : l.way==0 ? 1.7f : .55f;
                for (int i=0;i<n;++i) {
                    const auto name=town::mix(id+std::uint32_t(i)*7919u); if (town::chance(name^0x99)>share_) continue; const bool two=town::chance(name^0x1d)<.34f; const float pace=.92f+.16f*town::chance(name^0x71), side=(town::chance(name^0x13)*2-1)*spread;
                    for (int k=0;k<(two ? 2 : 1);++k) { const auto who=k ? town::mix(name^0xabcdu) : name; const auto& m=kinds_[std::size_t(person(who,l.kit))]; const double speed=m.stride/(two ? 1.10 : 1.06/pace), way=two ? kinds_[std::size_t(person(name,l.kit))].stride/1.10 : speed;
                        const double u=std::fmod(town::chance(name^0x5b)*2.*L+way*seconds,2.*L); const bool back=u>L; const float at=float(back ? 2*L-u : u), rest=back ? at : L-at, start=back ? L-at : at; float turn=back ? 3.14159f : 0; if (rest<.45f) turn+=(.45f-rest)/.45f*1.5708f; if (start<.45f) turn-=(.45f-start)/.45f*1.5708f;
                        all.push_back({at,side+(k ? (side>0 ? -.62f : .62f) : 0),float(std::fmod((way*seconds)/way*speed/m.stride+town::chance(who),1.)),turn,who}); } }
            }
            for (const auto& g:all) if (g.at>=l.s && g.at<l.s+l.run) {
                const Vec fore=planet::normalize(Vec{l.ahead[0]/127.,l.ahead[1]/127.,l.ahead[2]/127.}), up=planet::normalize(Vec{l.up[0]/127.,l.up[1]/127.,l.up[2]/127.}), left=planet::cross(up,fore); one(e,a+fore*double(g.at-l.s)+left*double(g.side),fore*std::cos(g.turn)+left*std::sin(g.turn),up,person(g.name,l.kit),g.phase*kWalk,g.name,l.ahead[3]!=0);
            }
        }
    }
    /// Those who stay: at tables, on benches, at stops.
    void stay(const Frame& f, Vec centre, const std::vector<town::Stand>& stands) {
        if (kinds_.empty()) return; const Street::Eye e(f); const Vec c=centre-f.eye;
        for (const auto& s:stands) {
            const bool chair=s.kind==town::CafeChair, bench=s.kind==town::Bench || s.kind==town::BenchParis, stop=s.kind==town::Shelter; if (!chair && !bench && !stop) continue; const Vec a=c+Vec{s.at[0],s.at[1],s.at[2]}; if (planet::dot(a,a)>kFar*kFar*.5) continue;
            const auto name=town::mix(std::uint32_t(std::int32_t(s.at[0]*8))*31u+std::uint32_t(std::int32_t(s.at[1]*8))*7919u+std::uint32_t(std::int32_t(s.at[2]*8))); const int kit=std::uint8_t(s.ahead[3]); const Vec fore=planet::normalize(Vec{s.ahead[0]/127.,s.ahead[1]/127.,s.ahead[2]/127.}), up=planet::normalize(Vec{s.up[0]/127.,s.up[1]/127.,s.up[2]/127.}), left=planet::cross(up,fore);
            if (chair) { if (town::chance(name)<.42f*share_) one(e,a+fore*.02,fore,up,seated(person(name,kit)),kWalk+3,name); }
            else if (bench) { for (int i=0;i<2;++i) { const auto who=town::mix(name+std::uint32_t(i)*77u); if (town::chance(who)<.20f*share_) { const bool paris=s.kind==town::BenchParis; const double way=paris && who&16 ? -1 : 1; one(e,a+fore*(paris ? .16*way : .05)+left*(i ? .45 : -.45),fore*way,up,seated(person(who,kit)),kWalk+3,who); } } }
            else for (int i=0;i<4;++i) { const auto who=town::mix(name+std::uint32_t(i)*77u); if (town::chance(who)>.55f*share_) continue; const float turn=(town::chance(who^7)-.5f)*2.4f; one(e,a+fore*(.1+.9*town::chance(who^3))+left*(-1.6+1.05*i),fore*std::cos(turn)+left*std::sin(turn),up,person(who,kit),float(kWalk+int(who>>4)%3),who); }
        }
    }
    std::size_t count() const { std::size_t n=0; for (const auto& k:heap_) for (const auto& l:k) n+=l.size(); return n; }
    std::size_t triangles() const { std::size_t n=0; for (std::size_t i=0;i<heap_.size();++i) for (int l=0;l<kDetails;++l) n+=heap_[i][std::size_t(l)].size()*kinds_[i].part[l].count/3; return n; }

    template <class Bind> void draw(gfx::Device& dev, const Frame& f, bool cast, const void* shared, std::size_t sharedSize, Bind&& bind) {
        if (!points_.valid() || heap_.size()!=kinds_.size()) return; const auto& heap=cast ? cast_ : heap_; bool any=false; for (const auto& k:heap) for (const auto& l:k) any=any || !l.empty(); if (!any) return;
        Block b{}; std::memcpy(b.clip,f.sunClip.m,sizeof b.clip); b.more={float(f.unit),float(2*std::tan(f.camera.fovY*.5)/f.height),0,0}; dev.setPipeline(cast ? castPipe_ : pipe_); if (!cast) { bind(); dev.setUniforms(3,shared,sharedSize); } dev.setTexture(4,poses_); dev.setVertexBuffer(points_); dev.setIndexBuffer(index_);
        for (std::size_t i=0;i<heap.size();++i) for (int l=0;l<kDetails;++l) { const auto& a=heap[i][std::size_t(l)]; std::size_t n=0; const auto lot=[&] { if (!n) return; dev.setUniforms(0,&b,sizeof b); const auto& m=kinds_[i].part[l]; dev.drawIndexed(m.count,m.first,m.base,std::uint32_t(n)); n=0; }; for (const auto& o:a) { if (cast && !f.falls(o.at,2.6)) continue; b.one[n++]=o; if (n==kLot) lot(); } lot(); }
    }
    void shutdown(gfx::Device& dev) {
        for (auto* b:{&points_,&index_}) if (b->valid()) { dev.destroyBuffer(*b); *b={}; } for (auto* p:{&pipe_,&castPipe_}) if (p->valid()) { dev.destroyPipeline(*p); *p={}; } for (auto* s:{&shader_,&castShader_}) if (s->valid()) { dev.destroyShader(*s); *s={}; } if (poses_.valid()) dev.destroyTexture(poses_); poses_={}; kinds_.clear(); heap_.clear(); cast_.clear();
    }
private:
    /// A coat or a skirt that hangs does not fold over a seat: another one of the same looks, in trousers, sits down instead.
    static int seated(int who) { constexpr int k[]={0,9,0,9,4,4,6,6,8,9,10,11}; return k[who%12]; }
    static constexpr int kWalk=32; static constexpr double kFar=230;
    struct Part { std::uint32_t first=0, count=0; std::int32_t base=0; };
    struct Kind { float tall=1.7f, stride=1.3f; bool female=false; Part part[kDetails]; };
    struct One { float at[4], ahead[4], up[4], more[4]; };           // paint of the top; size; paint of the bottom; row of poses, share of the next, colours of skin, hair, shoes and bag, seed
    struct Block { float clip[16]; float4 more; One one[kLot]; };
    std::vector<Kind> kinds_; std::vector<std::array<std::vector<One>,kDetails>> heap_, cast_; int bones_=0, rows_=0; float share_=1;
    gfx::BufferHandle points_, index_; gfx::ShaderHandle shader_, castShader_; gfx::PipelineHandle pipe_, castPipe_; gfx::TextureHandle poses_; std::string error_;

    /// The order of PEOPLE in tools/street/people.py: who lives where, roughly.
    int person(std::uint32_t s, int kit) const {
        static constexpr float kMix[town::kKits][2]{{.80f,.90f},{.72f,.90f},{.93f,.94f},{.62f,.80f},{.02f,.03f},{.76f,.88f},{.01f,.99f},{.03f,.05f}}; static constexpr int kPale[6]{0,1,2,3,8,9}, kDark[3]{4,5,11}, kEast[3]{6,7,10}; const float r=town::chance(s^0x3d); const auto k=town::mix(s^0x77);
        return std::min(r<kMix[kit&7][0] ? kPale[k%6] : r<kMix[kit&7][1] ? kDark[k%3] : kEast[k%3],int(kinds_.size())-1); }
    static float dye(std::uint32_t s, bool top) {
        // What people wear on a warm day, as photographs of streets show it: mostly white, grey, navy and black above, with every fourth one in a colour; denim and beige below.
        static constexpr std::uint32_t kCloth[32]={0xe9e7e2,0xe2e0da,0xdcd6c8,0xf0efec,0xcfd3d6,0xb9bec4,0x9aa0a6,0x74797f,0x4a4f55,0x24272c,0x17191d,0x1c2338,0x26365a,0x34507c,0x5f86b4,0x9fbcd6,0xc9d8e4,0xb23a34,0x8c2430,0xd4705e,0xe0a49c,0xc65a86,0xd9a43a,0xe3cf7a,0x2e7a62,0x3fa08c,0x5c7a42,0x8a9a6a,0xb79a72,0x8a6a48,0x6e4a86,0x2f6f94},
            kLegs[16]={0x16181c,0x1c1f26,0x22304a,0x2c3f60,0x3a5278,0x54719a,0x7d98b8,0x33363b,0x5a5e62,0x8a8478,0xb4a688,0xcfc4ac,0xe4e0d6,0x6e6654,0x24344e,0x466288};
        const auto c=top ? kCloth[int(town::chance(s^0x21)*32)] : kLegs[int(town::chance(s^0x45)*16)]; float o=0, m=1; for (int i=2;i>=0;--i) { const float x=float(c>>(8*i)&255)/255, l=x<=.04045f ? x/12.92f : std::pow((x+.055f)/1.055f,2.4f); o+=m*float(std::lround(std::sqrt(l)*255)); m*=256; } return o; }
    void one(const Street::Eye& eye, Vec e, Vec ahead, Vec top, int kind, float row, std::uint32_t name, bool deck=false) {
        const auto& f=eye.f; const auto& v=eye.v; const auto& m=kinds_[std::size_t(kind)]; const double far=std::sqrt(planet::dot(e,e)); const float grown=float(1-std::clamp((far-kFar*.85)/(kFar*.15),0.,1.)); if (grown<=0) return;
        const auto o0=f.toSceneAxis(e); const float z=-(v.at(2,0)*o0.x+v.at(2,1)*o0.y+v.at(2,2)*o0.z), x=std::fabs(v.at(0,0)*o0.x+v.at(0,1)*o0.y+v.at(0,2)*o0.z), y=std::fabs(v.at(1,0)*o0.x+v.at(1,1)*o0.y+v.at(1,2)*o0.z); const bool seen=z>-2 && x<z*eye.th*eye.as+3 && y<z*eye.th+3, casts=far<60 && z>-15; if (!seen && !casts) return;
        if (floor && !deck) { const Vec d=planet::normalize(f.eye+e); double h=0; if (floor(d,h,nullptr)) e=d*(f.radius+h)-f.eye; } const auto o=f.toSceneAxis(e);
        const auto a=f.toSceneAxis(planet::normalize(ahead)), u=f.toSceneAxis(planet::normalize(top)); const float base=std::floor(row), next=base<kWalk ? (base+1>=kWalk ? 0 : base+1) : base; const int l=far<9*std::max(eye.zoom,.5) ? 0 : far<30*std::max(eye.zoom,.5) ? 1 : far<85*std::max(eye.zoom,.5) ? 2 : 3;
        const float looks=float(int(town::chance(name^0x61)*4)+4*int(town::chance(name^0x67)*4)+16*int(town::chance(name^0x6d)*4)+64*(kind==4 || kind==5 || kind==11 ? 1 : kind==6 || kind==7 || kind==10 ? 2 : 0)+256*(kind==2 || kind==3 || kind==10 ? 1 : 0));
        const One q{{o.x*eye.k,o.y*eye.k,o.z*eye.k,dye(name,true)},{a.x,a.y,a.z,grown*(.95f+.10f*town::chance(name^0x35))},{u.x,u.y,u.z,dye(name,false)},{float(kind*rows_)+base+(row-base)*.999f,float(kind*rows_)+next,looks,float(name&255)}};
        if (seen && far<50) feet.push_back({{q.at[0],q.at[1],q.at[2]},{a.x,a.y,a.z},{u.x,u.y,u.z},grown});
        if (seen) heap_[std::size_t(kind)][std::size_t(l)].push_back(q); if (casts) cast_[std::size_t(kind)][std::size_t(std::min(l+1,3))].push_back(q);
    }

    static constexpr const char* kBlock=R"(
struct One { vec4 at, ahead, up, more; };
layout(std140) uniform U0 { mat4 cClip; vec4 cMore; One cOne[128]; };
)";
    static constexpr const char* kPose=R"(
uniform highp sampler2D tex4;
layout(location=0) in vec4 a_at; layout(location=1) in vec4 a_made; layout(location=2) in vec4 a_n; layout(location=3) in vec4 a_color; layout(location=4) in vec4 a_more;
vec3 set(One c,vec3 p){ return p.x*c.ahead.xyz+p.y*cross(c.up.xyz,c.ahead.xyz)+p.z*c.up.xyz; }
float two(float lo,float hi){ float v=lo+hi*256.; return v-65536.*step(32768.,v); }
vec4 line(int bone,int k,ivec2 row,float s){ int x=bone*3+k; return mix(texelFetch(tex4,ivec2(x,row.x),0),texelFetch(tex4,ivec2(x,row.y),0),s); }
// The two bones of a corner, between two rows of poses.
void pose(One c,out vec3 p,out vec3 n){
  vec3 at=vec3(two(a_at.x,a_at.y),two(a_at.z,a_at.w),two(a_made.x,a_made.y))*.001; vec2 e=vec2(two(a_n.x,a_n.y),two(a_n.z,a_n.w))/32767.; n=vec3(e,1.-abs(e.x)-abs(e.y)); if(n.z<0.) n.xy=(1.-abs(n.yx))*mix(vec2(-1.),vec2(1.),step(0.,n.xy)); n=normalize(n);
  float base=floor(c.more.x), s=c.more.x-base; ivec2 row=ivec2(int(base+.5),int(c.more.y+.5)); int a=int(a_made.w+.5), b=int(a_more.x+.5); float w=a_more.y/255.;
  vec4 x=line(a,0,row,s), y=line(a,1,row,s), z=line(a,2,row,s); if(w>.01){ x=mix(x,line(b,0,row,s),w); y=mix(y,line(b,1,row,s),w); z=mix(z,line(b,2,row,s),w); }
  p=vec3(dot(x,vec4(at,1.)),dot(y,vec4(at,1.)),dot(z,vec4(at,1.))); n=vec3(dot(x.xyz,n),dot(y.xyz,n),dot(z.xyz,n)); }
)";
    static constexpr const char* kCast=R"(
void main(){ One c=cOne[gl_InstanceID]; vec3 p, n; pose(c,p,n); gl_Position=cClip*vec4(c.at.xyz+set(c,p*c.ahead.w)/cMore.x,1.); }
)";
    static constexpr const char* kVertex=R"(
out vec3 v_pos; out vec3 v_n; out vec3 v_at; out vec3 v_haze; out vec3 v_left; out vec3 v_sun; out vec3 v_sky; out vec4 v_color; flat out vec4 v_more; flat out vec4 v_paint; flat out vec4 v_legs; out float v_high; out vec2 v_town; out vec4 v_back;
vec3 split(float k){ return vec3(mod(k,256.),mod(floor(k/256.),256.),floor(k/65536.))/255.; }
void main(){ One c=cOne[gl_InstanceID]; vec3 p, n; pose(c,p,n); v_n=set(c,n); v_at=vec3(two(a_at.x,a_at.y),two(a_at.z,a_at.w),two(a_made.x,a_made.y))*.001; v_color=a_color; v_high=p.z; v_more=vec4(floor(a_made.z+.5),c.more.zw,0.); v_paint=vec4(split(c.at.w),0.); v_legs=vec4(split(c.up.w),0.);
  v_pos=c.at.xyz+set(c,p*c.ahead.w)/cMore.x; float dist=length(v_pos)*cMore.x, mu=dot(sUp.xyz,aTo.xyz);
  v_sun=airSunAt(max(length(v_pos*cMore.x+aEye.xyz),aSize.x),mu)*.31830989; v_sky=airSky(mu)*.31830989; airThrough(normalize(v_pos),dist,v_haze,v_left); gl_Position=u_viewProj*vec4(place(v_pos),1.);
  { vec3 q=townAt(v_pos*cMore.x), w=townWay(v_n); v_town=vec2(1.); v_back=vec4(0.); float k=townKnown(q); if(k>0.){ v_town=mix(vec2(1.),vec2(townFree(q+vec3(0.,.3,0.),townWay(aTo.xyz),.5,200.),townSky(q,vec3(0.,1.,0.),.5)),k); v_back=townBounce(q,w); v_back.rgb+=townLamps(q,w)*v_back.a; } } }
)";
    static constexpr const char* kFragment=R"(
in vec3 v_pos; in vec3 v_n; in vec3 v_at; in vec3 v_haze; in vec3 v_left; in vec3 v_sun; in vec3 v_sky; in vec4 v_color; flat in vec4 v_more; flat in vec4 v_paint; flat in vec4 v_legs; in float v_high; in vec2 v_town; in vec4 v_back;
layout(location=0) out vec4 o_color;
vec3 four(vec3 a,vec3 b,vec3 c,vec3 d,float k){ return k<.5?a:k<1.5?b:k<2.5?c:d; }
void main(){
  float slot=v_more.x, looks=floor(v_more.y+.5), seed=v_more.z/255., foot=length(v_pos)*cMore.x*cMore.y; vec3 up=sUp.xyz, v=-normalize(v_pos), n=normalize(v_n); if(dot(n,v)<0.) n=-n;
  float tone=mod(looks,4.), lock=mod(floor(looks/4.),4.), shoe=mod(floor(looks/16.),4.), kin=mod(floor(looks/64.),4.), old=floor(looks/256.);
  vec3 tint=v_color.rgb*v_color.rgb, color; float rough=v_color.a, soft=0., sheen=0., strand=0.;
  if(slot<.5){ color=kin<.5?four(vec3(.58,.36,.265),vec3(.50,.29,.205),vec3(.62,.41,.31),vec3(.44,.25,.17),tone):kin<1.5?four(vec3(.115,.056,.032),vec3(.17,.085,.05),vec3(.075,.036,.021),vec3(.24,.13,.08),tone):four(vec3(.52,.33,.215),vec3(.46,.28,.18),vec3(.57,.38,.26),vec3(.40,.235,.145),tone); color*=.96+.08*grain(v_at.yz*260.,4096.); soft=1.; rough=.46; }
  else if(slot<1.5){ color=old>.5?four(vec3(.34,.33,.31),vec3(.20,.19,.18),vec3(.46,.45,.43),vec3(.10,.085,.07),lock):kin>.5?vec3(.010,.008,.007):four(vec3(.030,.017,.010),vec3(.075,.040,.020),vec3(.013,.010,.008),vec3(.24,.15,.075),lock); strand=1.; float g=hash(vec2(floor(v_at.y*900.),floor(v_at.x*700.)))*(1.-smoothstep(.0008,.003,foot)); color*=.72+.56*mix(.5,g,.7); }
  else if(slot<2.5) { color=v_paint.rgb*v_paint.rgb; sheen=1.; float far=smoothstep(.02,.006,foot), light=step(.18,dot(color,vec3(.33))); vec3 other=mix(color*4.+.10,color*.22,light);
    if(seed<.13) color=mix(color,other,far*smoothstep(-.12,.12,sin(v_at.z*150.))*.85+(1.-far)*.42); else if(seed<.24){ float a=smoothstep(-.3,.3,sin(v_at.z*80.)), b=smoothstep(-.3,.3,sin((v_at.y+v_at.x*.6)*80.)); color=mix(color,other,mix(.4,(a+b)*.4,far)); } }      // stripes and checks
  else if(slot<4.5) color=four(vec3(.018,.016,.015),vec3(.085,.045,.024),vec3(.55,.54,.51),vec3(.03,.032,.04),shoe);
  else if(slot<5.5) { color=four(vec3(.62,.62,.60),vec3(.05,.055,.065),vec3(.30,.33,.38),vec3(.40,.10,.09),tone); sheen=1.; } else if(slot<6.5) color=four(vec3(.022,.021,.021),vec3(.14,.065,.03),vec3(.05,.07,.10),vec3(.23,.17,.11),shoe); else color=vec3(1.);
  color*=tint;
  if(sheen>.5){ float near=1.-smoothstep(.0006,.0022,foot); vec2 w=vec2(atan(v_at.y,v_at.x+.0001)*.16+v_at.x*.3,v_at.z)*900.; color*=1.+near*.22*(sin(w.x)*sin(w.y))+.10*(grain(vec2(v_at.y,v_at.z)*38.+seed*40.,4096.)-.5); }
  float mu=dot(up,aTo.xyz), night=nightAt(mu)*sMore.x, raw=dot(n,aTo.xyz), nl=max(raw,0.), shade=sunShade(v_pos,n)*v_town.x, nu=dot(n,up), open=mix(.55,1.,smoothstep(0.,1.2,v_high+max(nu,0.)*.5))*v_town.y;
  vec3 low=v_sky*.16+v_sun*max(mu,0.)*.10, lit=vec3(nl); low=mix(low,v_back.rgb,v_back.a); if(soft>.5) lit=max((raw+vec3(.16,.07,.04))/(1.+vec3(.16,.07,.04)),0.);          // light goes on under the skin
  vec3 day=v_sun*lit*smoothstep(-.02,.04,mu)*shade+v_sky*open*(.52+.48*nu)*.92+low*mix((1.-nu)*.6*open,1.,v_back.a); day+=vec3(1.,.66,.36)*night*.10*open*(1.-v_back.a)+torchOn(v_pos,n,n,cMore.x); if(night>0.) day+=carLight(v_pos*cMore.x,n)*night;
  day+=vec3(1.,.72,.44)*night*(.24+.30*max(nu,0.)+.14*max(dot(n,v),0.))*(1.-.45*v_back.a);       // floodlights of squares and shop windows, which the lamps of the street do not know of
  float nv=max(dot(n,v),.02), fe=pow(1.-nv,5.); vec3 h=normalize(v+aTo.xyz); float nh=max(dot(n,h),0.), a2=pow(max(rough,.08),4.), k=nh*nh*(a2-1.)+1., spec=a2/(k*k*3.14159*4.*max(nl,.12))*nl*shade*step(0.,mu);
  if(strand>.5){ vec3 t=normalize(up-n*nu+vec3(1e-4)); float th=dot(t,h); spec=.10*pow(max(1.-th*th,0.),40.)*nl*shade; }
  vec3 c=color*day+(.04+.96*pow(1.-max(dot(h,v),0.),5.))*v_sun*3.14159*min(spec,12.)+(.03+fe*(1.-rough)*.6)*mix(low,v_sky,.5+.5*nu)*open*(1.-rough*.7); if(sheen>.5) c+=color*fe*v_sky*open*.8;
  o_color=vec4(rtsEncodeScene(c*v_left+v_haze),1.); }
)";
};

} // namespace genesis::world
