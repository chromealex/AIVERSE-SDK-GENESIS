#pragma once
// Moss around the eye, from two metres down to a leaflet at the lens: tufts of AIVERSE Terra (its generator arbor_moss.py) as real bodies, a cushion, a creeping mat and
// turf, packed by tools/world/moss.py. The workers say where they stand (MossBed.h). Farther off the sheet of moss in Macro.h is enough.
#include "Grass.h"
#include "MossBed.h"
#include <array>
#include <unordered_map>

namespace genesis::world {

class Moss final : public Layer {
public:
    enum Where { Nowhere=0, Crust=1, Wood=2 };
    /// air, sunFrame, shadowGlsl, depth: as for Grass; where: what on this body is moss, Where bits.
    Moss(Grass::Air air, std::function<void()> sunFrame, std::string shadowGlsl, std::function<int(int,Vec,bool)> depth, std::function<int(int)> where)
        : depth_(std::move(depth)), where_(std::move(where)), air_(std::move(air)), sunFrame_(std::move(sunFrame)), shade_(std::move(shadowGlsl)) {}
    const char* name() const override { return "moss"; }
    /// reach: metres; near: how much sooner a tuft gives up its finer leaflets; most: triangles of a frame, past them that comes sooner by itself.
    void quality(float reach, float near, double most) { far_=reach; near_=near; most_=most; }
    /// Towns: none on a pavement.
    void town(Paving p) { town_=std::move(p); }
    /// Its file is worth asking for: a body with moss is under the eye and the file has not come.
    bool longing() const { return longing_ && forms_.empty(); }

    bool init(gfx::Device& dev) override {
        gfx::TextureDesc t; t.format=gfx::PixelFormat::RGBA32F; t.filter=gfx::Filter::Nearest; t.width=kRow*3; t.height=kLines; t.label="moss tufts"; list_=dev.createTexture(t); rows_.resize(std::size_t(kRow)*kLines*12);
        vs_=std::string(AIVERSE_GLSL_FRAME)+air_.glsl(3)+kPlaceGlsl+kVertex; fs_=std::string(AIVERSE_GLSL_FRAME)+air_.glsl(3)+shade_+kFragment;
        gfx::ShaderDesc s; s.glslVertex=vs_.c_str(); s.glslFragment=fs_.c_str(); s.textureSlots=3+air_.textures; s.uniformSlots=3; s.label="moss"; shader_=dev.createShader(s);
        gfx::PipelineDesc p; p.shader=shader_; p.stride=16; p.attrCount=2; p.indexType=gfx::IndexType::UInt32; p.cull=gfx::CullMode::None; p.label="moss"; p.attrs[0]={0,gfx::VertexFormat::Float3,0}; p.attrs[1]={1,gfx::VertexFormat::UByte4N,12}; pipe_=dev.createPipeline(p);
        return pipe_.valid() && list_.valid();
    }
    /// MOS1 of tools/world/moss.py.
    bool file(gfx::Device& dev, const std::uint8_t* p, std::size_t size) override {
        const auto* const end=p+size; const auto take=[&](void* to, std::size_t n) { if (std::size_t(end-p)<n) return false; std::memcpy(to,p,n); p+=n; return true; };
        char mark[4]; std::uint32_t forms=0; if (!forms_.empty() || !take(mark,4) || std::memcmp(mark,"MOS1",4) || !take(&forms,4) || !forms || forms>7) return false;
        std::vector<Corner> corners; std::vector<std::uint32_t> index; std::vector<Form> all;
        const auto s16=[](const std::uint8_t* q) { std::int16_t v; std::memcpy(&v,q,2); return float(v)*1e-6f; }; const auto s8=[](std::uint8_t v) { return float(std::int8_t(v))/127.f; };
        for (std::uint32_t k=0;k<forms;++k) {
            std::uint32_t n[3]; Form f; if (!take(n,12) || !take(&f.reach,4) || !take(&f.top,4) || !take(f.colour,12) || n[0]>20000 || n[1]>4000 || n[2]>20000 || std::size_t(end-p)<std::size_t(n[0])*28+std::size_t(n[1])*12+std::size_t((n[2]+1)&~1u)*2) return false;
            const auto* leaves=p; const auto* mat=p+std::size_t(n[0])*28; const auto* faces=mat+std::size_t(n[1])*12; p=faces+std::size_t((n[2]+1)&~1u)*2;
            for (int l=0;l<kLevels;++l) {
                f.first[l]=std::uint32_t(index.size());
                // The mat under the leaflets is dark, alone it has their mean tone.
                const auto base=std::uint32_t(corners.size()); for (std::uint32_t i=0;i<n[1];++i) { const auto* q=mat+i*12; corners.push_back(corner({s16(q),s16(q+2),s16(q+4)},{s8(q[6]),s8(q[7]),s8(q[8])},float(q[9])/128*(l==0 ? .24f : l==1 ? .46f : l==2 ? .60f : 1.f))); }
                for (std::uint32_t i=0;i<n[2];++i) { std::uint16_t v; std::memcpy(&v,faces+i*2,2); if (v>=n[1]) return false; index.push_back(base+v); }
                // Full leaflets of five triangles, then one triangle each, then a third of them and as much wider.
                if (l==0) f.leaves=std::uint32_t(corners.size());
                const std::uint32_t count=l<2 ? n[0] : l==2 ? n[0]*3/10 : 0; const float wide=l==0 ? 1.f : l==1 ? 1.28f : 2.7f;
                for (std::uint32_t i=0;i<count;++i) {
                    const auto* q=leaves+i*28; float3 at[4]; for (int e=0;e<4;++e) at[e]={s16(q+e*6),s16(q+e*6+2),s16(q+e*6+4)}; const float3 w=float3{s8(q[24]),s8(q[25]),s8(q[26])}*(.0008f*wide); const float tone=float(q[27])/128;
                    const auto side=[&](float3 along) { auto m=cross(w,along); m=m*(1/std::max(length(m),1e-12f)); return m.y<0 ? m*-1.f : m; }; const auto put=[&](float3 v, float3 m, float t) { corners.push_back(corner(v,m,tone*t)); };
                    const auto b=std::uint32_t(corners.size());
                    if (l==0) {     // the generator's own ladder of tones along a leaflet
                        const float3 m0=side(at[1]-at[0]), m1=side(at[2]-at[0]), m2=side(at[3]-at[1]);
                        put(at[0]-w*.52f,m0,.075f); put(at[0]+w*.52f,m0,.075f); put(at[1]-w,m1,.31f); put(at[1]+w,m1,.33f); put(at[2]-w*.64f,m2,.78f); put(at[2]+w*.64f,m2,.82f); put(at[3],m2,1.24f);
                        for (const std::uint32_t e:{0,1,2,2,1,3,2,3,4,4,3,5,4,5,6}) index.push_back(b+e);
                    } else { const float3 m=side(at[3]-at[0]); put(at[0]-w,m,.12f); put(at[0]+w,m,.12f); put(at[3],m,1.06f); for (const std::uint32_t e:{0,1,2}) index.push_back(b+e); }
                }
                f.count[l]=std::uint32_t(index.size())-f.first[l];
            }
            const float light=f.colour[0]*.3f+f.colour[1]*.59f+f.colour[2]*.11f; for (float& c:f.colour) c/=std::max(light,1e-4f); all.push_back(f);
        }
        all.push_back(stalks(corners,index));
        gfx::BufferDesc b; b.size=corners.size()*sizeof(Corner); b.data=corners.data(); vb_=dev.createBuffer(b); b={}; b.type=gfx::BufferType::Index; b.size=index.size()*4; b.data=index.data(); ib_=dev.createBuffer(b);
        if (!vb_.valid() || !ib_.valid()) return false; forms_=std::move(all); return true;
    }
    void wants(std::vector<Want>& out) override { out.insert(out.end(),missing_.begin(),missing_.end()); }
    void give(gfx::Device&, int body, const planet::Tile& t, const std::uint8_t* bytes, std::size_t size) override {
        if (body!=body_ || map_.count(key(t))) return;
        Patch p; p.tile=t; p.seen=now_; if (size>=32) { double head[3]; std::memcpy(head,bytes,24); p.middle={head[0],head[1],head[2]}; p.sprigs.resize(std::min((size-32)/sizeof(Sprig),std::size_t(MossBed::kSprigs))); if (!p.sprigs.empty()) std::memcpy(p.sprigs.data(),bytes+32,p.sprigs.size()*sizeof(Sprig)); }
        map_[key(t)]=std::move(p);
    }
    void again(int body, const planet::Tile* t) override { if (body!=body_) return; if (t) map_.erase(key(*t)); else map_.clear(); }
    void prepare(gfx::Device& dev, const Frame& f) override {
        missing_.clear(); drawn_=0; now_=f.seconds; beside_.clear(); const int where=f.altitude<200 ? where_(f.body) : 0; if (f.body==body_ || where) longing_=where!=0;
        if (f.body!=body_) { if (!where) return; map_.clear(); body_=f.body; }
        const double tall=2*std::tan(f.camera.fovY*.5)/std::max(f.height,1), reach=std::min(double(far_),.0032/tall); if (!where || forms_.empty() || f.altitude>reach) return;      // pixel: the angle of one; past three millimetres in a pixel the sheet is the same
        const Vec up=planet::normalize(f.eye); const int level=MossBed::level(f.radius); double a, b; const int face=planet::faceOf(up,a,b); const double k=std::ldexp(1.0,level), side=f.radius*planet::kPi/2/k; const int cx=int((a+1)/2*k), cy=int((b+1)/2*k), around=int(reach/side)+1;
        const mat4 view=f.camera.view(); const float th=std::tan(f.camera.fovY*.5f), wide=th*float(f.width)/float(f.height); const unsigned town=town_.changes ? town_.changes() : 0;
        const auto axis=[&](int i) { const float3 v{view.m[i],view.m[i+4],view.m[i+8]}; return v; }; const float3 ax=axis(0), ay=axis(1), az=axis(2); const float wx=wide*(1.03f+std::fabs(f.camera.lensShift.x)), wy=th*(1.03f+std::fabs(f.camera.lensShift.y)), sx=std::sqrt(1+wx*wx), sy=std::sqrt(1+wy*wy);
        struct One { float v[12]; int bin; }; static thread_local std::vector<One> all; all.clear(); std::array<std::uint32_t,kForms*kLevels> many{}; double triangles=0;
        for (int j=-around;j<=around;++j) for (int i=-around;i<=around;++i) {
            planet::Tile t{face,level,cx+i,cy+j}; const Vec there=t.at(.5,.5); const double way=std::max(0.,planet::length(there-up)*f.radius-side*.75); if (way>reach) continue;
            if (t.x<0 || t.y<0 || t.x>=int(k) || t.y>=int(k)) { double p, q; const int g=planet::faceOf(there,p,q); t={g,level,std::clamp(int((p+1)/2*k),0,int(k)-1),std::clamp(int((q+1)/2*k),0,int(k)-1)}; }
            const auto found=map_.find(key(t)); if (found==map_.end()) { missing_.push_back({f.body,t,1/(1+way)}); continue; }
            Patch& p=found->second; p.seen=now_; if (p.sprigs.empty()) continue;
            if (p.depth<level-7) p.depth=std::max(p.depth,depth_(f.body,there,false)); if (p.depth<level-7) continue;      // no moss over a ground that is still coarse
            for (const auto& q:p.sprigs) {
                const bool crust=where&Crust && q.mat>0; const float sure=std::max(crust ? q.mat : 0.f,where&Wood ? q.wood : 0.f); if (sure<=0) continue;
                const Vec e=p.middle+Vec{q.at[0],q.at[1],q.at[2]}-f.eye; const float3 c=f.toSceneAxis(e); const float d=length(c); if (d>reach) continue;
                const int form=std::min(q.dice<.48f ? 0 : q.dice<.86f ? 1 : 2,int(forms_.size())-2); const Form& g=forms_[std::size_t(form)];      // the turf, whose leaflets stand like blades, is the rarest
                // Small at the border; at the end of their reach they sink into the sheet; under the lens they are trodden down.
                const float size=q.size*kScale[std::size_t(form)]*(.30f+.70f*std::clamp((sure-.25f)*2.4f,0.f,1.f)), flat=std::hypot(c.x,c.z); float height=size*std::clamp((float(reach)-d)/(float(reach)*.3f),.05f,1.f);
                const float most=std::max(.45f*float(f.altitude),.001f)+std::max(flat-g.reach*size-.004f,0.f)*.9f; height=std::min(height,most/g.top);
                const float r=std::max(g.reach,g.top)*size*1.2f, ahead=-dot(az,c); if (ahead<-r || std::fabs(dot(ax,c))>ahead*wx+r*sx || std::fabs(dot(ay,c))>ahead*wy+r*sy) { if (d>.1f) continue; }
                if (town && town_.what(f.body,planet::normalize(f.eye+e))==Paving::Hard) continue;
                const float leaf=float(d*tall)*near_*thin_/std::max(size,.1f); const int l=leaf<.00010f ? 0 : leaf<.00036f ? 1 : leaf<.00085f ? 2 : 3, bin=form*kLevels+l;
                const float3 m=f.toSceneAxis({q.up[0],q.up[1],q.up[2]}); if (d<.25f) beside_.push_back({p.middle+Vec{q.at[0],q.at[1],q.at[2]},g.reach*size,g.top*height});
                all.push_back({{c.x,c.y,c.z,size,height,q.turn,q.color,q.dice,m.x,m.y,m.z,0},bin}); ++many[std::size_t(bin)]; triangles+=g.count[l]/3;
                // One tuft in seven has ripe capsules, those deep in the moss sooner than those at its border.
                if (l<3 && sure>.7f && std::fmod(q.dice*61.f,1.f)<.14f) { auto one=all.back(); const int own=int(forms_.size()-1)*kLevels+l; one.v[3]=size; one.v[4]=height/kScale[std::size_t(form)]*.8f; one.bin=own; all.push_back(one); ++many[std::size_t(own)]; triangles+=forms_.back().count[l]/3; }
            }
        }
        if (map_.size()>600) std::erase_if(map_,[&](const auto& i) { return i.second.seen<now_-2; });
        thin_=std::clamp(thin_*std::clamp(float(std::sqrt(triangles/most_)),.96f,1.15f),1.f,6.f); if (all.empty()) return;
        std::array<std::uint32_t,kForms*kLevels> to{}; std::uint32_t at=0; for (std::size_t i=0;i<many.size();++i) { to[i]=at; from_[i]=at; at+=many[i]; }
        const std::uint32_t room=std::uint32_t(kRow)*kLines; for (std::size_t i=0;i<many.size();++i) many_[i]=from_[i]>=room ? 0 : std::min(many[i],room-from_[i]);
        for (const auto& o:all) { const auto n=to[std::size_t(o.bin)]++; if (n<room) std::copy(o.v,o.v+12,rows_.begin()+std::ptrdiff_t(n)*12); }
        drawn_=std::min(at,room); triangles_=triangles; dev.updateTexture(list_,0,0,kRow*3,int((drawn_+kRow-1)/kRow),rows_.data(),kRow*48);
    }
    void heavy(std::vector<gfx::PipelineHandle>& to) const override { to.push_back(pipe_); }
    bool dress(gfx::Device& dev, const Frame& f, std::size_t) override { if (forms_.empty() || f.altitude<200 || !where_(f.body)) return false; if (f.body!=body_) { map_.clear(); body_=f.body; } dev.setPipeline(pipe_); sunFrame_(); air_.bind(dev,3); dev.setTexture(1,list_); return true; }
    void opaque(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_ || !drawn_) return;
        struct { float misc[4], colour[4]; } u{}; dev.setPipeline(pipe_); sunFrame_(); air_.bind(dev,3); dev.setTexture(1,list_); dev.setVertexBuffer(vb_); dev.setIndexBuffer(ib_); u.misc[1]=float(1/f.unit);
        for (std::size_t i=0;i<many_.size();++i) if (many_[i]) { const Form& g=forms_[i/kLevels]; u.misc[0]=float(from_[i]); u.misc[2]=g.top; u.misc[3]=i%kLevels==0 && g.leaves!=~0u ? float(g.leaves) : 1e9f; std::copy(g.colour,g.colour+3,u.colour); u.colour[3]=i/kLevels+1==forms_.size() ? 1.f : 0.f; dev.setUniforms(0,&u,sizeof u); dev.drawIndexed(g.count[i%kLevels],g.first[i%kLevels],0,many_[i]); }
    }
    double brush(int body, Vec eye, double) const override {
        if (body!=body_) return 1e300; double best=1e300; const Vec up=planet::normalize(eye);
        for (const auto& b:beside_) { const Vec d=eye-b.at; const double h=planet::dot(d,up), across=planet::length(d-up*h); best=std::min(best,std::hypot(std::max(h-b.top*1.15,0.),std::max(across-b.reach*1.15,0.))); }
        return best;
    }
    double ready() const override { return !longing_ || missing_.empty() ? 1 : std::clamp(1-double(missing_.size())/double(missing_.size()+map_.size()),0.,.99); }
    int body() const { return body_; }
    std::size_t tufts() const { return drawn_; }
    double triangles() const { return triangles_; }
    void shutdown(gfx::Device& dev) override {
        for (auto* b:{&vb_,&ib_}) if (b->valid()) { dev.destroyBuffer(*b); *b={}; } if (list_.valid()) dev.destroyTexture(list_); if (pipe_.valid()) dev.destroyPipeline(pipe_); if (shader_.valid()) dev.destroyShader(shader_); list_={}; pipe_={}; shader_={}; map_.clear(); forms_.clear();
    }
private:
    static constexpr int kForms=8, kLevels=4, kRow=128, kLines=48;
    static constexpr std::array<float,8> kScale{.74f,1.36f,.86f,1,1,1,1,1};      // the tufts of the oak, brought to one height and to the lattice of MossBed.h
    struct Corner { float at[3]; std::uint8_t more[4]; };
    static Corner corner(float3 p, float3 n, float tone) { const auto b=[](float v) { return std::uint8_t(std::clamp(v,0.f,1.f)*255+.5f); }; return {{p.x,p.y,p.z},{b(n.x*.5f+.5f),b(n.y*.5f+.5f),b(n.z*.5f+.5f),b(tone*.5f)}}; }
    struct Form { float reach=0, top=0, colour[3]{}; std::uint32_t first[kLevels]{}, count[kLevels]{}, leaves=~0u; };      // leaves: the first corner of the full leaflets
    /// What the generator does not make: capsules on red stalks, by which one tells moss from grass. Bryum: 10 to 20 mm, the capsule nods.
    static Form stalks(std::vector<Corner>& corners, std::vector<std::uint32_t>& index) {
        Form f; f.reach=.012f; f.top=.019f; f.colour[0]=.135f; f.colour[1]=.046f; f.colour[2]=.018f;
        for (int l=0;l<3;++l) { f.first[l]=std::uint32_t(index.size()); const int round=l==0 ? 8 : l==1 ? 5 : 3, rings=l==0 ? 20 : l==1 ? 11 : 7;
            for (int s=0;s<5;++s) {
                const float a=float(s)*2.4f+.7f, out=.0035f+.0016f*float(s), lean=.15f+.09f*float(s%3), tall=.0125f+.0012f*float((s*7)%5); const float3 to{std::cos(a),0,std::sin(a)}, root=to*out;
                // Up along a slight bow, over in a hook, and down with the capsule.
                const auto at=[&](float t) { if (t<.7f) { const float q=t/.7f; return root+to*(lean*tall*q*q*.5f)+float3{0,tall*q,0}; } const float q=(t-.7f)/.3f, w=q*2.3f, r=.0011f; return root+to*(lean*tall*.5f+r*(1-std::cos(w))+q*q*.0006f)+float3{0,tall+r*std::sin(w)-q*q*q*.0016f,0}; };
                const auto wide=[](float t) { const float q=(t-.82f)/.18f; return q<0 ? .00011f : .00011f+.00052f*std::pow(std::sin(3.14159f*std::min(std::pow(q,.8f)*.93f,1.f)),.8f); };
                const auto b=std::uint32_t(corners.size()); for (int i=0;i<=rings;++i) { float t=float(i)/float(rings); t=t<.35f ? t*1.6f : .56f+(t-.35f)/.65f*.44f; const float3 p=at(t); float3 d=at(std::min(t+.01f,1.f))-at(std::max(t-.01f,0.f)); d=d*(1/std::max(length(d),1e-9f)); float3 x=cross(d,std::fabs(d.y)<.9f ? float3{0,1,0} : float3{1,0,0}); x=x*(1/length(x)); const float3 y=cross(d,x);
                    for (int k=0;k<round;++k) { const float w=6.2831853f*float(k)/float(round); const float3 n=x*std::cos(w)+y*std::sin(w); corners.push_back(corner(p+n*wide(t),n,t<.82f ? .55f+.5f*t : t>.96f ? 1.9f : 1.25f)); } }
                for (int i=0;i<rings;++i) for (int k=0;k<round;++k) { const auto p=b+std::uint32_t(i*round+k), q=b+std::uint32_t(i*round+(k+1)%round), e=std::uint32_t(round); for (const auto v:{p,q,p+e,q,q+e,p+e}) index.push_back(v); }
            }
            f.count[l]=std::uint32_t(index.size())-f.first[l]; }
        return f;
    }
    struct Patch { planet::Tile tile; Vec middle; std::vector<Sprig> sprigs; double seen=0; int depth=-1; };
    struct Beside { Vec at; float reach, top; };
    static std::uint64_t key(const planet::Tile& t) { return std::uint64_t(t.face)<<56|std::uint64_t(std::uint32_t(t.x))<<28|std::uint32_t(t.y); }

    static constexpr const char* kVertex=R"(
layout(std140) uniform U0 { vec4 m_misc; vec4 m_colour; };
uniform highp sampler2D tex1;
layout(location=0) in vec3 a_pos; layout(location=1) in vec4 a_look;
out vec3 v_pos; out vec3 v_nrm; out vec3 v_col; out vec3 v_haze; out vec3 v_left; out float v_tall; out vec3 v_leaf; flat out vec3 v_sun; flat out vec3 v_sky; flat out float v_metre;
void main(){
  int i=int(m_misc.x+0.5)+gl_InstanceID; ivec2 g=ivec2(i%128*3,i/128); vec4 A=texelFetch(tex1,g,0), B=texelFetch(tex1,g+ivec2(1,0),0), C=texelFetch(tex1,g+ivec2(2,0),0);
  float high=B.x*(1.0-0.97*smoothstep(0.08,0.5,aSeason.x)); vec3 up=normalize(C.xyz), X=normalize(cross(abs(up.z)<0.9?vec3(0,0,1):vec3(1,0,0),up)), Z=cross(X,up); float c=cos(B.y), s=sin(B.y); vec3 E=X*c+Z*s, N=Z*c-X*s;
  vec3 m=a_look.xyz*2.0-1.0; v_pos=A.xyz+E*(a_pos.x*A.w)+N*(a_pos.z*A.w)+up*(a_pos.y*high-0.0016); v_metre=1.0/m_misc.y; v_tall=clamp(a_pos.y/m_misc.z,0.0,1.0); v_nrm=normalize(E*m.x+N*m.z+up*m.y);
  // The hue of the planet's own moss, whatever its light has made it (teal under a red star); of the generator's three a part of what tells one kind from another.
  vec3 q=vec3(floor(B.z/65536.0),mod(floor(B.z/256.0),256.0),mod(B.z,256.0))/255.0; q*=q; float l=dot(q,vec3(0.3,0.59,0.11)); vec3 kind=m_colour.rgb*l; float leafy=smoothstep(0.75,0.35,q.b/max(q.g,1e-3)); q=max(l+(q-l)*(1.45-0.35*leafy),0.0); v_col=mix(q,kind*mix(q/max(l,1e-3),vec3(1.0),0.4*leafy),0.05+0.30*leafy)*(0.75+0.5*fract(B.w*37.0)); if(m_colour.w>0.5) v_col=mix(m_colour.rgb,vec3(0.150,0.108,0.034),step(0.6,fract(B.w*13.0))*0.75)*a_look.w*2.0; else v_col*=a_look.w*2.0*1.75*mix(vec3(1.0),mix(vec3(1.12,1.10,1.05),vec3(1.45,1.15,0.72),leafy),smoothstep(0.3,0.62,a_look.w));      // the young tips are paler
  // Across a leaflet -1..1, along it 0..1, a number of its own; below zero: not a leaflet, or too far to tell.
  int e=gl_VertexID-int(min(m_misc.w,1e8)); v_leaf=vec3(a_pos.x,-1.0,a_pos.z); if(e>=0){ int o=e%7; v_leaf=vec3(o==6?0.0:(o&1)==0?-1.0:1.0,o<2?0.0:o<4?0.39:o<6?0.74:1.0,float((e/7)%97)); }
  v_col=wetted(v_col); float r=length(v_pos+aEye.xyz), mu=dot(normalize(aEye.xyz),aTo.xyz); airThrough(normalize(v_pos),length(v_pos),v_haze,v_left); v_sun=airSunAt(max(r,aSize.x),mu)*0.31830989; v_sky=airSky(mu)*0.31830989;
  v_pos*=m_misc.y; gl_Position=u_viewProj*vec4(place(v_pos),1.0);
}
)";
    // Leaflets are one cell thick: light goes through them, and the cushion is lit from within. The tone holds the shade between them.
    static constexpr const char* kFragment=R"(
in vec3 v_pos; in vec3 v_nrm; in vec3 v_col; in vec3 v_haze; in vec3 v_left; in float v_tall; in vec3 v_leaf; flat in vec3 v_sun; flat in vec3 v_sky; flat in float v_metre;
layout(location=0) out vec4 o_color;
void main(){
  vec3 V=-normalize(v_pos), L=aTo.xyz, up=normalize(aEye.xyz), N=normalize(v_nrm); if(dot(N,V)<0.0) N=-N; float nl=dot(N,L), mu=max(dot(up,L),0.0), shade=sunShade(v_pos,up), day=smoothstep(-0.02,0.05,dot(up,L));
  // A rib along the middle and rows of long cells, each full of green grains; the wall between two of them lets more light through.
  vec3 v_col_=v_col; if(v_leaf.y>=0.0){ vec2 q=vec2(v_leaf.x*5.0,v_leaf.y*26.0+0.5*mod(floor(v_leaf.x*5.0),2.0)), w=max(fwidth(v_leaf.xy)*vec2(5.0,26.0),vec2(1e-4)), g=abs(fract(q)-0.5); float seen=smoothstep(0.55,0.15,max(w.x,w.y)), h=fract(sin(dot(floor(q)+v_leaf.z,vec2(12.99,78.23)))*437.58), wall=max(smoothstep(0.5-0.16-w.x,0.5,g.x),smoothstep(0.5-0.12-w.y,0.5,g.y));
    v_col_*=1.0+seen*(0.30*(h-0.5)+0.38*wall-0.10)+0.30*smoothstep(0.16+w.x*0.2,0.04,abs(v_leaf.x))*smoothstep(0.35,0.10,w.x*0.2)*smoothstep(1.0,0.8,v_leaf.y); N=normalize(N+seen*0.12*(h-0.5)*V.yzx); }
  // The mat, all that is left of a tuft farther off: shoots seen from above, each a tuft of rays round a light tip, no two alike, dark between them.
  else { vec2 q=v_leaf.xz/0.0014,o=floor(q-0.5),to=vec2(9.0); float w=max(length(dFdx(q)),length(dFdy(q))),seen=smoothstep(0.9,0.25,w),near=9.0,own=0.0,k=fract(sin(dot(floor(q/3.5+0.6*sin(q.yx*0.7)),vec2(39.3,11.1)))*437.58);
    if(seen>0.0) for(int i=0;i<4;i++){ vec2 c=o+vec2(i&1,i>>1),r=fract(sin(vec2(dot(c,vec2(127.1,311.7)),dot(c,vec2(269.5,183.3))))*437.585),e=q-c-0.5-(r-0.5)*0.9; float l=dot(e,e)*(0.7+0.8*r.x); if(l<near){ near=l; to=e; own=r.y; } }
    float ray=0.5+0.5*cos(atan(to.y,to.x)*(own<0.5?5.0:7.0)+own*40.0),tip=smoothstep(0.62,0.05,sqrt(near)+0.22*(1.0-ray)),wide=smoothstep(1.6,0.6,w/3.5);
    v_col_*=1.0+seen*(1.75*tip*(0.45+0.75*own)-0.72)+wide*0.35*(k-0.5); N=normalize(N+seen*0.75*vec3(to.x,0.0,to.y)*step(near,8.0)); }
  vec3 glow=v_col_*vec3(1.10,1.12,mix(0.55,0.95,smoothstep(0.35,0.75,v_col.b/max(v_col.g,1e-3)))), H=normalize(V+L);
  vec3 c=v_col_*(v_sun*shade*day*(max(nl,0.0)*0.80+0.22*mu)+v_sky*(0.62+0.38*dot(N,up))*(0.55+0.45*v_tall))+glow*v_sun*shade*day*(max(-nl,0.0)*0.60+0.25*pow(max(dot(-V,L),0.0),3.0)*v_tall);
  c+=v_sun*shade*day*0.035*pow(max(dot(N,H),0.0),24.0)*v_tall; if(aTorch.x>0.0) c+=v_col*(torchLight(v_pos*v_metre,N)*0.7+torchLight(v_pos*v_metre,V)*0.3)*torchShade(v_pos,up);
  o_color=vec4(rtsEncodeScene(c*v_left+v_haze),1.0); }
)";
    std::function<int(int,Vec,bool)> depth_; std::function<int(int)> where_; Paving town_; Grass::Air air_; std::function<void()> sunFrame_; std::string shade_, vs_, fs_;
    std::vector<Form> forms_; std::vector<float> rows_; std::unordered_map<std::uint64_t,Patch> map_; std::vector<Want> missing_; std::vector<Beside> beside_; std::array<std::uint32_t,kForms*kLevels> from_{}, many_{};
    gfx::BufferHandle vb_, ib_; gfx::TextureHandle list_; gfx::ShaderHandle shader_; gfx::PipelineHandle pipe_;
    int body_=-1; std::size_t drawn_=0; double now_=0, most_=1.1e6, triangles_=0; float far_=1.8f, near_=1, thin_=1; bool longing_=false;
};

} // namespace genesis::world
