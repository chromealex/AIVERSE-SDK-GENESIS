#pragma once
// Grass around the eye, from the last hundred metres down to the boots: tufts of AIVERSE Terra as real blades, tools/world/grass.py.
// The workers say where they stand (Meadow.h). Far tufts have fewer and wider blades; farther still the ground's own colour is enough.
#include "Herd.h"
#include "Meadow.h"
#include "Paving.h"
#include <map>

namespace genesis::world {

class Grass final : public Layer {
public:
    using Air=Herd::Air;
    /// air, sunFrame, shadowGlsl: as for the herd; depth: level of the ground's mesh at a place; sun and sky are taken once, at the eye's feet.
    Grass(Air air, std::function<void()> sunFrame, std::string shadowGlsl, std::function<int(int,Vec)> depth) : depth_(std::move(depth)), air_(std::move(air)), sunFrame_(std::move(sunFrame)), shade_(std::move(shadowGlsl)) {}
    const char* name() const override { return "grass"; }
    /// Share of the tufts that is drawn, for slow machines; how far they reach, metres.
    void quality(float share, float reach) { share_=share; far_=reach; }
    /// Towns: no tuft on a pavement, a lawn is mown and full, lamps light both.
    void town(Paving p) { town_=std::move(p); }

    bool file(gfx::Device& dev, const std::uint8_t* p, std::size_t size) override {
        const std::uint8_t* const end=p+size; const auto take=[&](void* to, std::size_t n) { if (std::size_t(end-p)<n) return false; std::memcpy(to,p,n); p+=n; return true; };
        char mark[4]; std::uint32_t n=0; if (!take(mark,4) || std::memcmp(mark,"GRS1",4) || !take(&n,4) || n>32) return false;
        std::vector<std::uint8_t> vertices; std::vector<std::uint32_t> index;
        for (std::uint32_t k=0;k<n;++k) { Model m; std::uint32_t c[6]; if (!take(&m.kind,4) || !take(&m.top,4) || !take(c,24)) return false;
            for (int l=0;l<3;++l) { const std::uint32_t base=std::uint32_t(vertices.size()/20); vertices.resize(vertices.size()+c[l*2]*20); if (!take(vertices.data()+base*20,c[l*2]*20)) return false;
                std::vector<std::uint16_t> ix((c[l*2+1]+1)&~1u); if (!take(ix.data(),ix.size()*2)) return false; m.first[l]=std::uint32_t(index.size()); m.count[l]=c[l*2+1]; for (std::uint32_t i=0;i<c[l*2+1];++i) index.push_back(base+ix[i]); }
            models_.push_back(m); }
        gfx::BufferDesc b; b.size=vertices.size(); b.data=vertices.data(); vb_=dev.createBuffer(b); b={}; b.type=gfx::BufferType::Index; b.size=index.size()*4; b.data=index.data(); ib_=dev.createBuffer(b);
        return vb_.valid() && ib_.valid();
    }
    bool init(gfx::Device& dev) override {
        gfx::TextureDesc t; t.format=gfx::PixelFormat::RGBA32F; t.filter=gfx::Filter::Nearest;
        t.width=Meadow::kTufts*2; t.height=kPatches; t.label="grass tufts"; tufts_=dev.createTexture(t); t.width=kPatches; t.height=1; t.label="grass patches"; patches_=dev.createTexture(t); t.width=kRow; t.height=kList; t.label="grass list"; list_=dev.createTexture(t);
        vs_=std::string(AIVERSE_GLSL_FRAME)+air_.glsl(4)+kPlaceGlsl+kVertex; fs_=std::string(AIVERSE_GLSL_FRAME)+kAirBlock+kTorchGlsl+shade_+kFragment;
        gfx::ShaderDesc s; s.glslVertex=vs_.c_str(); s.glslFragment=fs_.c_str(); s.textureSlots=4+air_.textures; s.uniformSlots=3; s.label="grass"; shader_=dev.createShader(s);
        gfx::PipelineDesc p; p.shader=shader_; p.stride=20; p.attrCount=3; p.indexType=gfx::IndexType::UInt32; p.cull=gfx::CullMode::None; p.label="grass";
        p.attrs[0]={0,gfx::VertexFormat::Float3,0}; p.attrs[1]={1,gfx::VertexFormat::UByte4N,12}; p.attrs[2]={2,gfx::VertexFormat::UByte4N,16}; pipe_=dev.createPipeline(p);
        cast_="#define GENESIS_CAST\n"+vs_; s.glslVertex=cast_.c_str(); s.glslFragment="void main(){}"; s.label="grass shadow"; castShader_=dev.createShader(s); p.shader=castShader_; p.depthOnly=true; p.depthBiasConstant=1; p.depthBiasSlope=1.5f; castPipe_=dev.createPipeline(p);
        for (int i=kPatches-1;i>=0;--i) free_.push_back(i);
        if (!pipe_.valid() || !castPipe_.valid() || !tufts_.valid() || !patches_.valid() || !list_.valid()) return false;
        rows_.resize(std::size_t(kRow)*kList*4); return true;
    }
    void wants(std::vector<Want>& out) override { out.insert(out.end(),missing_.begin(),missing_.end()); }
    void give(gfx::Device& dev, int body, const planet::Tile& t, const std::uint8_t* bytes, std::size_t size) override {
        if (body!=body_ || map_.count(key(t))) return;
        Patch p; p.tile=t; p.seen=now_;
        if (size>=32) { double head[4]; std::memcpy(head,bytes,32); p.middle={head[0],head[1],head[2]}; p.low=int(head[3]); const std::size_t n=std::min((size-32)/sizeof(Tuft),std::size_t(Meadow::kTufts)); p.tufts.resize(n); if (n) std::memcpy(p.tufts.data(),bytes+32,n*sizeof(Tuft)); }
        p.wild=p.tufts; p.wildLow=p.low; if (!settle(dev,p,true)) return;
        map_[key(t)]=std::move(p);
    }
    void prepare(gfx::Device& dev, const Frame& f) override {
        // The nearest body with a place to stand on.
        if (f.body!=body_) { if (f.altitude>200 || models_.empty()) return; clear(); body_=f.body; }
        bodyRadius_=f.radius; missing_.clear(); drawn_=0; now_=f.seconds; if (f.altitude>200 || models_.empty()) return;
        const Vec up=normalize(f.eye); const int level=Meadow::level(f.radius); double a, b; const int face=planet::faceOf(up,a,b); const double k=std::ldexp(1.0,level), side=f.radius*planet::kPi/2/k; const int cx=int((a+1)/2*k), cy=int((b+1)/2*k), reach=int(far_/side)+1;
        std::vector<float> places(std::size_t(kPatches)*4); lists_.resize(models_.size()*3); for (auto& l:lists_) l.clear();
        int left=32; const unsigned changes=town_.changes ? town_.changes() : 0; const mat4 view=f.camera.view(); const float th=std::tan(f.camera.fovY*.5f), wide=th*float(f.width)/float(f.height), unit=float(f.unit);
        for (int j=-reach;j<=reach;++j) for (int i=-reach;i<=reach;++i) {
            planet::Tile t{face,level,cx+i,cy+j}; const Vec there=t.at(.5,.5); const double way=std::max(0.,length(there-up)*f.radius-side*.7); if (way>far_) continue;
            if (t.x<0 || t.y<0 || t.x>=int(k) || t.y>=int(k)) { double p, q; const int g=planet::faceOf(there,p,q); t={g,level,std::clamp(int((p+1)/2*k),0,int(k)-1),std::clamp(int((q+1)/2*k),0,int(k)-1)}; }
            const auto found=map_.find(key(t)); const float3 c=view.transformPoint(f.toScene(found==map_.end() ? there*length(f.eye) : found->second.middle)); const float r=float(side*.8/unit); const bool in=c.z<r && std::fabs(c.x)<-c.z*wide*1.05f+r*1.6f;
            if (found==map_.end()) { missing_.push_back({f.body,t,(in ? 2 : 1)/(1+way)}); continue; }
            Patch& p=found->second; p.seen=now_; if (!in) continue;
            if (town_.changes && p.town!=changes && left>0) { --left; settle(dev,p,false); }
            if (p.row<0) continue;
            // No tuft hangs over a ground that is still coarse.
            const int fine=level-(way<20 ? 1 : way<45 ? 2 : 3); if (p.depth<fine && (p.depth=depth_(f.body,normalize(p.middle)))<fine) continue;
            const float3 o=f.toScene(p.middle); float* to=places.data()+std::size_t(p.row)*4; to[0]=o.x; to[1]=o.y; to[2]=o.z; to[3]=0;
            const Vec from=f.eye-p.middle;
            for (std::size_t n=0;n<p.tufts.size();++n) { const Tuft& q=p.tufts[n]; const float dx=q.at[0]-float(from.x), dy=q.at[1]-float(from.y), dz=q.at[2]-float(from.z), d=std::sqrt(dx*dx+dy*dy+dz*dz);
                if (q.rank>keep(d)*share_) continue;
                const bool low=int(n)<p.low; const int kind=low ? 0 : q.dry>.45f ? 1 : 2; const int m=pick(kind,q.turn); const float near=d*(.88f+.24f*q.rank); const int l=near<6.5f ? 0 : near<22 ? 1 : 2;
                lists_[std::size_t(m*3+l)].push_back(float(p.row*Meadow::kTufts+int(n))); }
        }
        std::size_t at=0; const std::size_t most=std::size_t(kRow)*kList*4; for (auto& l:lists_) { if (at+l.size()>most) l.resize(most-at); std::copy(l.begin(),l.end(),rows_.begin()+std::ptrdiff_t(at)); at+=l.size(); }
        drawn_=at; if (!at) return;
        dev.updateTexture(patches_,0,0,kPatches,1,places.data(),kPatches*16); const int lines=int((at/4+kRow-1)/kRow); dev.updateTexture(list_,0,0,kRow,std::max(1,lines),rows_.data(),kRow*16);
    }
    /// Tufts within twenty metres darken the ground and the legs among them; their far copies do for that.
    void shadow(gfx::Device& dev, const Frame& f) override { if (f.body==body_ && drawn_) draw(dev,f,true); }
    void opaque(gfx::Device& dev, const Frame& f) override { if (f.body==body_ && drawn_) draw(dev,f,false); }
private:
    struct Patch;
    /// What of the wild tufts is left in a town, the lawn between them, and the light of the lamps on each.
    bool settle(gfx::Device& dev, Patch& p, bool fresh) {
        const unsigned now=town_.changes ? town_.changes() : 0; if (now) {
            std::vector<Tuft> low, tall; bool any=false;
            for (int k=0;k<Meadow::kTufts;++k) { const int i=k%Meadow::kSide, j=k/Meadow::kSide; const auto h=Meadow::mix(std::uint32_t(std::int64_t(p.tile.x)*Meadow::kSide+i),std::uint32_t(std::int64_t(p.tile.y)*Meadow::kSide+j),std::uint32_t(p.tile.face)); const auto g=Meadow::mix(h,77,5);
                const Vec d=p.tile.at((i+.5+(Meadow::part(h,0)-.5)*.95)/Meadow::kSide,(j+.5+(Meadow::part(h,1)-.5)*.95)/Meadow::kSide); const auto what=town_.what(body_,d); any|=what!=Paving::Wild; if (what!=Paving::Lawn) continue; double high=0; if (!town_.height(body_,d,high)) continue;
                const Vec at=d*(bodyRadius_+high)-p.middle; Tuft o; o.at[0]=float(at.x); o.at[1]=float(at.y); o.at[2]=float(at.z); o.size=-float(.95+.5*Meadow::part(g,1)); o.turn=float(Meadow::part(g,0)*2*planet::kPi); o.rank=float((g>>8&65535)/65535.); o.dry=float(.10+.16*Meadow::part(g,3)); o.color=float(80*65536+101*256+50); low.push_back(o); }
            if (any || !fresh) { for (std::size_t k=0;k<p.wild.size();++k) { const auto& q=p.wild[k]; const auto what=town_.what(body_,normalize(p.middle+Vec{q.at[0],q.at[1],q.at[2]})); if (what==Paving::Hard || what==Paving::Lawn) continue; (int(k)<p.wildLow ? low : tall).push_back(q); }
                p.low=int(low.size()); low.insert(low.end(),tall.begin(),tall.end()); if (low.size()>std::size_t(Meadow::kTufts)) low.resize(Meadow::kTufts); p.low=std::min(p.low,int(low.size())); p.tufts=std::move(low); } }
        p.town=now; if (p.tufts.empty()) return true;
        if (p.row<0) { if (free_.empty()) drop(); if (free_.empty()) return false; p.row=free_.back(); free_.pop_back(); }
        auto up=p.tufts; if (now && !up.empty()) { near_.clear(); town_.lamps(body_,p.middle,Paving::kReach+8,near_); if (!near_.empty() || town_.what(body_,normalize(p.middle))!=Paving::Wild) for (auto& q:up) q.dry=std::clamp(q.dry,0.f,.999f)+2*float(Paving::code(Paving::light(p.middle+Vec{q.at[0],q.at[1],q.at[2]},near_))); }
        dev.updateTexture(tufts_,0,p.row,int(up.size())*2,1,up.data(),int(up.size())*32); return true;
    }
    void draw(gfx::Device& dev, const Frame& f, bool cast) {
        struct { float turn[3][4], misc[4], eye[4], wind[4], clip[16], lamp[4]; } u{}; if (town_.glow) { town_.glow(u.lamp); for (int i=0;i<3;++i) u.lamp[i]/=Paving::kStep; } std::memcpy(u.clip,f.sunClip.m,sizeof u.clip); for (int i=0;i<3;++i) { u.turn[i][0]=float(f.turn[i].x); u.turn[i][1]=float(f.turn[i].y); u.turn[i][2]=float(f.turn[i].z); }
        dev.setPipeline(cast ? castPipe_ : pipe_); if (!cast) sunFrame_(); air_.bind(dev,4);   // the shadow shares the vertex shader, block U2 with it
        dev.setTexture(1,tufts_); dev.setTexture(2,patches_); dev.setTexture(3,list_); dev.setVertexBuffer(vb_); dev.setIndexBuffer(ib_);
        u.misc[1]=float(1/f.unit); u.misc[2]=far_; u.wind[0]=float(std::fmod(f.seconds,3600.)); u.wind[1]=.05f; const Vec up=normalize(f.eye); u.eye[0]=float(dot(f.turn[0],up)); u.eye[1]=float(dot(f.turn[1],up)); u.eye[2]=float(dot(f.turn[2],up));
        std::size_t at=0;
        for (std::size_t i=0;i<lists_.size();++i) { const auto n=lists_[i].size(); if (n && (!cast || i%3<2)) { const Model& m=models_[i/3]; const int l=cast ? 2 : int(i%3); u.misc[0]=float(at); u.misc[3]=m.top; dev.setUniforms(0,&u,sizeof u); dev.drawIndexed(m.count[l],m.first[l],0,std::uint32_t(n)); } at+=n; }
    }
public:
    double ready() const override { double near=0, all=0; for (const auto& w:missing_) near+=w.weight; all=near+double(map_.size())*.1; return missing_.empty() ? 1 : std::clamp(1-near/std::max(all,1e-6),0.,.99); }
    int body() const { return body_; }
    std::size_t tufts() const { return drawn_; }
    void shutdown(gfx::Device& dev) override {
        for (auto* t:{&tufts_,&patches_,&list_}) if (t->valid()) { dev.destroyTexture(*t); *t={}; } for (auto* b:{&vb_,&ib_}) if (b->valid()) { dev.destroyBuffer(*b); *b={}; }
        if (pipe_.valid()) dev.destroyPipeline(pipe_); if (shader_.valid()) dev.destroyShader(shader_); pipe_={}; shader_={}; if (castPipe_.valid()) dev.destroyPipeline(castPipe_); if (castShader_.valid()) dev.destroyShader(castShader_); castPipe_={}; castShader_={}; map_.clear(); models_.clear();
    }
private:
    static constexpr int kPatches=512, kRow=256, kList=256;
    struct Model { std::uint32_t kind=0; float top=1; std::uint32_t first[3]{}, count[3]{}; };
    struct Patch { planet::Tile tile; Vec middle; int row=-1, low=0, depth=-1; double seen=0; std::vector<Tuft> tufts, wild; int wildLow=0; unsigned town=0; };      // wild: as the worker sent them, before a town took its part
    static std::uint64_t key(const planet::Tile& t) { return std::uint64_t(t.face)<<56|std::uint64_t(std::uint32_t(t.x))<<28|std::uint32_t(t.y); }
    float keep(float d) const { const float a=1-.62f*std::clamp((d-14)/(far_*.45f),0.f,1.f), e=std::clamp((far_-d)/(far_*.35f),0.f,1.f); return a*e; }
    int pick(int kind, float turn) const { int n=0; for (const auto& m:models_) n+=int(m.kind)==kind; if (!n) return 0; int k=int(turn*97)%n; for (std::size_t i=0;i<models_.size();++i) if (int(models_[i].kind)==kind && !k--) return int(i); return 0; }
    void drop() { auto old=map_.end(); for (auto i=map_.begin();i!=map_.end();++i) if (i->second.row>=0 && i->second.seen<now_-1 && (old==map_.end() || i->second.seen<old->second.seen)) old=i; if (old!=map_.end()) { free_.push_back(old->second.row); map_.erase(old); } }
    void clear() { for (auto& [k,p]:map_) if (p.row>=0) free_.push_back(p.row); map_.clear(); drawn_=0; }

    static constexpr const char* kVertex=R"(
layout(std140) uniform U0 { vec4 t_turn[3]; vec4 t_misc; vec4 t_up; vec4 t_wind; mat4 t_clip; vec4 t_lamp; };
layout(location=0) in vec3 a_pos; layout(location=1) in vec4 a_nrm; layout(location=2) in vec4 a_look;
uniform highp sampler2D tex1; uniform highp sampler2D tex2; uniform highp sampler2D tex3;
out vec3 v_pos; out vec3 v_nrm; out vec3 v_col; out vec4 v_look; out vec3 v_haze; flat out vec3 v_sun; flat out vec3 v_sky; flat out float v_metre; out vec3 v_lamp;
void main(){
  int i=int(t_misc.x+0.5)+gl_InstanceID, id=int(texelFetch(tex3,ivec2((i/4)%256,i/1024),0)[i%4]+0.5), row=id/576, k=(id%576)*2;
  vec4 at=texelFetch(tex1,ivec2(k,row),0), more=texelFetch(tex1,ivec2(k+1,row),0); vec3 o=texelFetch(tex2,ivec2(row,0),0).xyz;
  vec3 root=o+vec3(dot(t_turn[0].xyz,at.xyz),dot(t_turn[1].xyz,at.xyz),dot(t_turn[2].xyz,at.xyz))*t_misc.y; float d=length(root)/t_misc.y;
  vec3 up=t_up.xyz, e=normalize(cross(abs(up.z)<0.9?vec3(0,0,1):vec3(1,0,0),up)), n=cross(up,e); float c=cos(more.x), s=sin(more.x); vec3 X=e*c+n*s, Z=n*c-e*s;
  // Tufts that are about to thin out sink first, so none of them blinks.
  float far=t_misc.z, keep=(1.0-0.62*clamp((d-14.0)/(far*0.45),0.0,1.0))*clamp((far-d)/(far*0.35),0.0,1.0), mown=step(at.w,0.0), size=abs(at.w)*smoothstep(0.0,0.12,keep-more.y+0.001)*(1.0+0.35*clamp((d-14.0)/(far*0.45),0.0,1.0));
  float lit=floor(more.z*0.5); more.z-=2.0*lit; v_lamp=t_lamp.rgb*lit*(1.0+0.7*mown);      // a mown blade is as light as the lawn it stands in
  vec3 p=a_pos*size*vec3(1.0,mix(1.0,0.34,mown),1.0); float tall=a_nrm.w, w=t_wind.x, gust=sin(w*1.7+more.x*3.0)*0.5+sin(w*0.6+dot(at.xyz,vec3(0.31,0.17,0.23)))*0.9;
  vec3 q=X*p.x+Z*p.z+up*(p.y-0.012); q+=(e*0.8+n*0.6)*(gust*t_wind.y*tall*tall*size*t_misc.w*2.0*a_look.z);
  v_pos=root+q*t_misc.y;
#ifdef GENESIS_CAST
  gl_Position=t_clip*vec4(v_pos,1.0); return;
#else
  vec3 m=a_nrm.xyz*2.0-1.0; v_nrm=X*m.x+Z*m.z+up*m.y; v_look=vec4(mix(tall,1.0,0.6*mown),a_look.x,a_look.w,clamp(d/30.0,0.0,1.0));
  vec3 g=vec3(floor(more.w/65536.0),mod(floor(more.w/256.0),256.0),mod(more.w,256.0))/255.0; g*=g;
  float dry=clamp(more.z+(a_look.y-0.5)*0.7,0.0,1.0); vec3 own=mix(vec3(0.10,0.155,0.040),vec3(0.60,0.475,0.255),dry)*(0.8+0.4*fract(more.x*7.0));
  float lum=dot(g,vec3(0.3,0.6,0.1)); v_col=mix(own,own*(g/max(lum,0.01))*0.55+g*0.9,0.45);
  v_metre=1.0/t_misc.y; vec3 h=v_pos/t_misc.y; float r=length(h+aEye.xyz), mu=dot(up,aTo.xyz); vec3 left; airThrough(normalize(root),d,v_haze,left); v_col*=left; v_sun=airSunAt(max(r,aSize.x),mu)*0.31830989; v_sky=airSky(mu)*0.31830989;
  gl_Position=u_viewProj*vec4(place(v_pos),1.0);
#endif
}
)";
    static constexpr const char* kFragment=R"(
in vec3 v_pos; in vec3 v_nrm; in vec3 v_col; in vec4 v_look; in vec3 v_haze; flat in vec3 v_sun; flat in vec3 v_sky; flat in float v_metre; in vec3 v_lamp;
layout(location=0) out vec4 o_color;
void main(){
  vec3 V=-normalize(v_pos), L=aTo.xyz, up=vec3(0.0,1.0,0.0), N=normalize(v_nrm); if(dot(N,V)<0.0) N=-N; N=normalize(mix(N,up,0.35+0.35*v_look.w));
  float nl=dot(N,L), shade=sunShade(v_pos,up), tall=v_look.x, deep=mix(0.30,1.0,smoothstep(0.0,0.75,tall)), through=v_look.z*0.55*max(-dot(N,L)*0.7+0.3,0.0)*(0.6+1.6*pow(max(dot(-V,L),0.0),4.0));
  vec3 H=normalize(V+L); float shine=0.05*pow(max(dot(N,H),0.0),18.0)*tall;
  vec3 base=v_col*(0.55+0.6*v_look.y);
  vec3 c=base*(v_sun*shade*(max(nl,0.0)*0.85+through)*deep+v_sky*(0.35+0.65*tall)*(0.6+0.4*N.y))+v_sun*shade*shine;
  c+=base*v_lamp*(0.45+0.55*tall)*deep;
  if(aTorch.x>0.0) c+=base*(torchLight(v_pos*v_metre,N)*0.7+torchLight(v_pos*v_metre,V)*0.25)*deep;
  o_color=vec4(rtsEncodeScene(c+v_haze),1.0); }
)";
    Paving town_; std::vector<Vec> near_; double bodyRadius_=0; std::function<int(int,Vec)> depth_; Air air_; std::function<void()> sunFrame_; std::string shade_, vs_, fs_, cast_; float share_=1, far_=85;
    std::vector<Model> models_; std::map<std::uint64_t,Patch> map_; std::vector<int> free_; std::vector<Want> missing_; std::vector<std::vector<float>> lists_; std::vector<float> rows_; int body_=-1; double now_=0; std::size_t drawn_=0;
    gfx::BufferHandle vb_, ib_; gfx::TextureHandle tufts_, patches_, list_; gfx::ShaderHandle shader_, castShader_; gfx::PipelineHandle pipe_, castPipe_;
};

} // namespace genesis::world
