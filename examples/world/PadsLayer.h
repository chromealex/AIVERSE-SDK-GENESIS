#pragma once
// Plants that float on lakes and slow rivers: water lilies, Victoria, lotus, hyacinth, duckweed, and on other planets their own (src/WaterPlants.h).
// The workers say where they lie (Pads.h). Nothing is loaded: the bodies are made here when the eye first comes to a body with plants.
//
//   to far_ metres     single plants, four forms each; past a third of that way they thin out and those that stay grow wider, so the water stays as covered as it was
//   from there on      cells of nine metres, one flat square each, blended: the same leaves worked out in the shader, then only their mean colour
//   under the water    stalks down to the bed; from above the bed is a picture on the water (Fresh.h) and hides them, so they are not drawn at all
//
// They heave with the ripples, what stands sways in the wind; under snow there are none.
#include "Grass.h"
#include "Pads.h"
#include <array>
#include <unordered_map>

namespace genesis::world {

class PadsLayer final : public Layer {
public:
    /// air, sunFrame, shadowGlsl, depth: as for Grass; sunk: the eye is under the water.
    PadsLayer(Grass::Air air, std::function<void()> sunFrame, std::string shadowGlsl, std::function<int(int,Vec,bool)> depth, std::function<bool()> sunk)
        : depth_(std::move(depth)), sunk_(std::move(sunk)), air_(std::move(air)), sunFrame_(std::move(sunFrame)), shade_(std::move(shadowGlsl)) {}
    const char* name() const override { return "pads"; }
    /// The plants of a body; none: nothing floats there and the workers are not asked.
    std::function<std::vector<flat::Species>(int)> kinds;
    /// reach: metres of single plants; wide: of the cells; near: how much sooner a plant gives up its finer form; most: triangles of a frame, past them they thin out by themselves.
    void quality(float reach, float wide, float near, double most) { far_=reach; wide_=wide; near_=near; most_=most; }
    const std::string& error() const { return error_; }
    std::size_t plants() const { return drawn_; }
    std::size_t cells() const { return cells_; }
    double triangles() const { return triangles_; }

    bool init(gfx::Device& dev) override {
        const std::string head=std::string(AIVERSE_GLSL_FRAME)+air_.glsl(2)+kPlaceGlsl+kBlock; vs_=head+kVertex; cast_="#define GENESIS_CAST\n"+vs_; const std::string fs=head+shade_+kFragment; fs_=fs; cutFs_="#define GENESIS_CUT\n"+fs; wideFs_="#define GENESIS_WIDE\n"+fs;
        const auto make=[&](const std::string& v, const char* p, const char* label, bool blend, bool depth, bool sheet=false) {
            gfx::ShaderDesc s; s.glslVertex=v.c_str(); s.glslFragment=p; s.textureSlots=2+air_.textures; s.uniformSlots=3; s.label=label; const auto h=dev.createShader(s); if (!h.valid()) { error_=std::string(label)+": "+std::string(dev.lastError()); return gfx::PipelineHandle{}; } shaders_.push_back(h);
            gfx::PipelineDesc d; d.shader=h; d.stride=sizeof(flat::Corner); d.attrCount=3; d.indexType=gfx::IndexType::UInt32; d.cull=gfx::CullMode::None; d.label=label; d.attrs[0]={0,gfx::VertexFormat::Float3,0}; d.attrs[1]={1,gfx::VertexFormat::UByte4N,12}; d.attrs[2]={2,gfx::VertexFormat::UByte4N,16};
            if (blend) { d.blend=gfx::BlendMode::Premultiplied; d.depthWrite=false; } if (depth) { d.depthOnly=true; d.depthBiasConstant=1; d.depthBiasSlope=1.5f; }
            if (sheet) { d.colorFormat=gfx::PixelFormat::RGBA16F; d.colorAttachmentCount=2; d.additionalColorFormats[0]=gfx::PixelFormat::RGBA8; }
            return dev.createPipeline(d); };
        pipe_=make(vs_,fs_.c_str(),"floating plants",false,false); cutPipe_=make(vs_,cutFs_.c_str(),"duckweed",false,false); widePipe_=make(vs_,wideFs_.c_str(),"floating plants, far",true,false); castPipe_=make(cast_,"void main(){}\n","floating plants, shadow",false,true);
        sheetPipe_=make("#define GENESIS_SHEET\n"+cast_,"layout(location=0) out vec4 o; layout(location=1) out vec4 oMarks; in vec4 v_sheet; void main(){ o=v_sheet; oMarks=vec4(0.0,0.5,0.0,0.0); }\n","floating plants, depth under water",false,false,true);
        return pipe_.valid() && cutPipe_.valid() && widePipe_.valid() && castPipe_.valid() && sheetPipe_.valid();
    }
    void wants(std::vector<Want>& out) override { out.insert(out.end(),missing_.begin(),missing_.end()); }
    void give(gfx::Device&, int body, const planet::Tile& t, const std::uint8_t* bytes, std::size_t size) override {
        if (body!=body_) return; Patch& p=map_[key(t)]; const double seen=p.seen; p={}; p.seen=std::max(seen,now_); p.here=true; if (size<32) return;
        double head[4]; std::memcpy(head,bytes,32); p.middle={head[0],head[1],head[2]}; p.pads.resize(std::min((size-32)/sizeof(Pad),std::size_t(Pads::kPads))); if (!p.pads.empty()) std::memcpy(p.pads.data(),bytes+32,p.pads.size()*sizeof(Pad));
        std::sort(p.pads.begin(),p.pads.end(),[](const Pad& a, const Pad& b) { return a.rank<b.rank; }); for (const auto& q:p.pads) p.reach=std::max(p.reach,length(Vec{q.at[0],q.at[1],q.at[2]}));
    }
    void again(int body, const planet::Tile* t) override { if (body!=body_) return; for (auto& [k,p]:map_) if (!t || k==key(*t)) p.old=true; }

    void prepare(gfx::Device& dev, const Frame& f) override {
        missing_.clear(); beside_.clear(); drawn_=cells_=0; now_=f.seconds; const bool low=f.altitude<wide_*.7 && f.altitude>-20;
        if (f.body!=body_) { if (!low) return; map_.clear(); body_=f.body; species_=kinds ? kinds(body_) : std::vector<flat::Species>{}; grown_=false; }
        if (!low || species_.empty()) { if (now_-last_>30) { rest(dev,body_); } return; }
        last_=now_; const Vec up=normalize(f.eye); const bool sunk=sunk_ && sunk_(); east_=normalize(planet::cross(std::fabs(up.y)<.99 ? Vec{0,1,0} : Vec{1,0,0},up));
        const mat4 view=f.camera.view(); const auto axis=[&](int k) { return f.turn[0]*double(view.m[k])+f.turn[1]*double(view.m[k+4])+f.turn[2]*double(view.m[k+8]); }; const Vec ax=axis(0), ay=axis(1), az=axis(2);
        const double th=std::tan(f.camera.fovY*.5), wx=th*f.width/f.height*(1.03+std::fabs(f.camera.lensShift.x)), wy=th*(1.03+std::fabs(f.camera.lensShift.y)), sx=std::sqrt(1+wx*wx), sy=std::sqrt(1+wy*wy), crisp=std::clamp(f.height/(2*th)/1350,.35,1.6);
        const auto seen=[&](Vec d, double r) { const double ahead=-dot(az,d); return ahead>-r && std::fabs(dot(ax,d))<std::max(ahead,0.)*wx+r*sx && std::fabs(dot(ay,d))<std::max(ahead,0.)*wy+r*sy; };
        const std::size_t kinds=species_.size(), bins=kinds*(flat::kLevels*2+1)+flat::kRoles; bins_.resize(bins); for (auto& b:bins_) b.clear(); double triangles=0;
        const auto put=[&](std::size_t bin, Vec d, float size, const Pad& q, float dice) { const auto s=f.toSceneAxis(d); auto& b=bins_[bin]; b.insert(b.end(),{s.x,s.y,s.z,size,q.turn,q.deep,dice,q.rank}); };
        // ---- single plants
        const double reach=far_*crisp;
        if (f.altitude<reach) around(f,Pads::level(f.radius),reach,seen,[&](Patch& p, const planet::Tile& t, double way) {
            if (p.depth<t.level-5) p.depth=std::max(p.depth,depth_(f.body,t.at(.5,.5),way>30)); if (p.depth<t.level-5) return;      // the water is not there yet
            const Vec from=p.middle-f.eye; const double some=Pads::ramp(0,1,std::fmod((t.x>>1)*.618034+(t.y>>1)*.414214,1.)); const float most=keep(std::max(0.,length(from)-p.reach),reach)*thin_;
            for (const auto& q:p.pads) {
                if (q.rank>most) break; const Vec d=from+Vec{q.at[0],q.at[1],q.at[2]}; const double away=length(d); const float share=keep(away,reach)*thin_; const int role=std::clamp(int(q.own),0,flat::kRoles-1); if (q.rank>share && !(role==1 && away<reach)) continue;
                const float dice=q.own-float(role); const int k=pick(role,std::fmod(some+dice*.35,1.)); if (k<0) continue; const auto& s=species_[std::size_t(k)];
                // Those that stay are wider by what has gone, and at the end of their reach each sinks into the cells.
                const float size=q.size*(role==1 ? 1.f : std::min(1/std::sqrt(std::max(share,.12f)),2.2f))*float(1-Pads::ramp(reach*.86,reach,away)); if (size<.03f) continue; const double r=(s.wideM+s.standM+s.flowerUpM+s.flowerM)*size;
                if (!seen(d,r)) continue; const double near=away*near_/(crisp*(.55+.9*std::min(s.wideM,2.))); const int l=near<3.4 ? 0 : near<11 ? 1 : near<34 ? 2 : 3;
                const std::size_t at=std::size_t(k)*(flat::kLevels*2+1); put(at+std::size_t(l),d,size,q,dice); triangles+=double(count_(at+std::size_t(l)))/3; if (away<2.5 && role!=4) beside_.push_back({d+f.eye,s.wideM*.55*size,(s.standM+s.rimM+std::max(s.cupM,0.)+(role==3 ? s.wideM*.5 : .01))*size});
                if (s.blooms>0 && std::fmod(dice*53.7f,1.f)<s.blooms && q.size>.62f && (role!=2 || q.deep>.1f)) { const double w=dice*40; const Vec n=planet::cross(up,east_), e=role==3 ? d : d+(east_*std::cos(w)+n*std::sin(w))*(s.wideM*size*(role==2 ? .4 : .62)); const float own=std::min(size,1.25f); put(at+flat::kLevels+std::size_t(l),e,own,q,dice); triangles+=double(count_(at+flat::kLevels+std::size_t(l)))/3; }
                if (sunk && role<3 && away<30) put(at+flat::kLevels*2,d,size,q,dice);
            } });
        // ---- cells
        if (!sunk) around(f,Pads::far(f.radius),wide_,seen,[&](Patch& p, const planet::Tile&, double) {
            const Vec from=p.middle-f.eye; const double cell=Pads::kFarWide/Pads::kSide*(f.radius*planet::kPi/2/std::ldexp(1.,Pads::far(f.radius))/Pads::kFarWide);
            for (const auto& q:p.pads) { const Vec d=from+Vec{q.at[0],q.at[1],q.at[2]}; const double away=length(d); if (away<reach*.45-cell || away>wide_ || !seen(d,cell)) continue; const int role=std::clamp(int(q.own),0,flat::kRoles-1); if (pick(role,.1)<0) continue; put(kinds*(flat::kLevels*2+1)+std::size_t(role),d,float(cell*1.45),q,std::clamp(q.size,0.f,1.f)); ++cells_; } });
        if (map_.size()>900) std::erase_if(map_,[&](const auto& i) { return i.second.seen<now_-3; });
        thin_=std::clamp(thin_*std::clamp(float(most_/std::max(triangles,1.)),.92f,1.04f),.08f,1.f); triangles_=triangles;
        std::size_t all=0; first_.assign(bins,0); many_.assign(bins,0); const std::size_t room=std::size_t(kRow)*kLines; for (std::size_t i=0;i<bins;++i) { first_[i]=all; many_[i]=std::min(bins_[i].size()/8,room-all); all+=many_[i]; } drawn_=all-std::min(all,cells_); if (!all) return;
        if (!grown_ && !grow(dev)) { drawn_=cells_=0; many_.assign(bins,0); return; }
        rows_.resize(room*8); for (std::size_t i=0;i<bins;++i) std::copy_n(bins_[i].begin(),many_[i]*8,rows_.begin()+std::ptrdiff_t(first_[i]*8)); dev.updateTexture(list_,0,0,kRow*2,int((all+kRow-1)/kRow),rows_.data(),kRow*32);
    }
    /// For an eye under water: the sea dims and veils what is in the picture by the depths of this pass, which comes before prepare().
    void sheet(gfx::Device& dev, const Frame& f, const mat4& clip) override { if (!sunk_ || !sunk_() || !sheetPipe_.valid()) return; prepare(dev,f); if (f.body==body_ && drawn_) { clip_=&clip; draw(dev,f,sheetPipe_,true); clip_=nullptr; } }
    void shadow(gfx::Device& dev, const Frame& f) override { if (f.body==body_ && drawn_ && !f.column.pages && f.column.still() && f.column.texel<.05) draw(dev,f,castPipe_,true); }
    void opaque(gfx::Device& dev, const Frame& f) override { if (f.body==body_ && drawn_) draw(dev,f,pipe_,false); }
    void blend(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_ || !cells_ || !grown_) return; begin(dev,widePipe_,false); const std::size_t from=species_.size()*(flat::kLevels*2+1);
        for (int role=0;role<flat::kRoles;++role) if (const auto n=many_[from+std::size_t(role)]) { const int k=pick(role,.1); const Form& g=square_; one(dev,f,species_[std::size_t(k)],2,first_[from+std::size_t(role)],g,n); }
    }
    /// The eye may come close to a leaf: the near plane keeps off it.
    double brush(int body, Vec eye, double) const override {
        if (body!=body_) return 1e300; double best=1e300; const Vec up=normalize(eye); for (const auto& b:beside_) { const Vec d=eye-b.at; const double h=dot(d,up), across=length(d-up*h); best=std::min(best,std::hypot(std::max(h>0 ? h-b.top-.02 : -h-.02,0.),std::max(across-b.reach,0.))); } return best;
    }
    int body() const { return body_; }
    void rest(gfx::Device& dev, int body) override {
        if (body!=body_) return; map_.clear(); for (auto* b:{&vb_,&ib_}) { if (b->valid()) dev.destroyBuffer(*b); *b={}; } if (list_.valid()) dev.destroyTexture(list_); list_={}; forms_.clear(); drain(rows_); drain(bins_); many_.clear(); first_.clear(); drawn_=cells_=0; grown_=false;
    }
    void shutdown(gfx::Device& dev) override { rest(dev,body_); for (auto* p:{&pipe_,&cutPipe_,&widePipe_,&castPipe_,&sheetPipe_}) { if (p->valid()) dev.destroyPipeline(*p); *p={}; } for (auto s:shaders_) dev.destroyShader(s); shaders_.clear(); }

private:
    static constexpr int kRow=256, kLines=96;
    const mat4* clip_=nullptr;      // of the pass of depths, while it runs
    struct Form { std::uint32_t first=0, count=0; };
    struct Patch { Vec middle; std::vector<Pad> pads; double seen=0, reach=0; int depth=-1; bool here=false, old=false; };
    struct Beside { Vec at; double reach, top; };
    static std::uint64_t key(const planet::Tile& t) { return std::uint64_t(t.face)<<61|std::uint64_t(t.level)<<56|std::uint64_t(std::uint32_t(t.x))<<28|std::uint32_t(t.y); }
    static float keep(double d, double reach) { const double k=std::max(d/reach-.3,0.); return float(1/(1+9*k*k*2.2)); }
    std::size_t count_(std::size_t i) const { return i<forms_.size() ? forms_[i].count : 300; }
    /// A species of a role by a number 0..1; -1: this planet has none.
    int pick(int role, double x) const { double all=0; for (const auto& s:species_) if (int(s.role)==role) all+=s.share; int last=-1; x*=all; for (std::size_t i=0;i<species_.size();++i) if (int(species_[i].role)==role) { last=int(i); if ((x-=species_[i].share)<0) break; } return last; }

    /// The tiles of a level round the eye that are in the picture; those not here yet are asked for, those before the eye first.
    template<class Seen, class Do> void around(const Frame& f, int level, double reach, const Seen& seen, const Do& act) {
        const Vec up=normalize(f.eye); double a, b; const int face=planet::faceOf(up,a,b); const double k=std::ldexp(1.,level), side=f.radius*planet::kPi/2/k; const int cx=int((a+1)/2*k), cy=int((b+1)/2*k), n=int(reach/side)+1;
        for (int j=-n;j<=n;++j) for (int i=-n;i<=n;++i) {
            planet::Tile t{face,level,cx+i,cy+j}; const Vec there=t.at(.5,.5); const double way=std::max(0.,length(there-up)*f.radius-side*.75); if (way>reach) continue;
            if (t.x<0 || t.y<0 || t.x>=int(k) || t.y>=int(k)) { double p, q; const int g=planet::faceOf(there,p,q); t={g,level,std::clamp(int((p+1)/2*k),0,int(k)-1),std::clamp(int((q+1)/2*k),0,int(k)-1)}; }
            const auto found=map_.find(key(t)); const Vec c=(found!=map_.end() && !found->second.pads.empty() ? found->second.middle : there*(length(f.eye)-f.altitude))-f.eye; const bool in=seen(c,side*.8+2);
            if (found==map_.end() || !found->second.here) { if (in || way<30) missing_.push_back({f.body,t,(in ? .8 : .3)/(1+way)}); continue; }
            Patch& p=found->second; p.seen=now_; if (p.old) missing_.push_back({f.body,t,.4/(1+way)}); if (in && !p.pads.empty()) act(p,t,way);
        }
    }
    bool grow(gfx::Device& dev) {
        std::vector<flat::Corner> corners; std::vector<std::uint32_t> index; forms_.clear();
        const auto add=[&](const flat::Mesh& m) { Form g; g.first=std::uint32_t(index.size()); g.count=std::uint32_t(m.index.size()); const auto base=std::uint32_t(corners.size()); corners.insert(corners.end(),m.corners.begin(),m.corners.end()); for (const auto i:m.index) index.push_back(base+i); return g; };
        for (const auto& s:species_) { for (int l=0;l<flat::kLevels;++l) forms_.push_back(add(flat::body(s,l))); for (int l=0;l<flat::kLevels;++l) forms_.push_back(add(flat::flower(s,l))); forms_.push_back(add(flat::stalk(0))); }
        { flat::Species s; s.role=flat::Role::carpet; s.wideM=1; square_=add(flat::body(s,0)); }
        gfx::BufferDesc b; b.size=corners.size()*sizeof(flat::Corner); b.data=corners.data(); b.label="floating plants"; vb_=dev.createBuffer(b); b={}; b.type=gfx::BufferType::Index; b.size=index.size()*4; b.data=index.data(); ib_=dev.createBuffer(b);
        gfx::TextureDesc t; t.format=gfx::PixelFormat::RGBA32F; t.filter=gfx::Filter::Nearest; t.width=kRow*2; t.height=kLines; t.label="floating plants, list"; list_=dev.createTexture(t);
        return grown_=vb_.valid() && ib_.valid() && list_.valid();
    }
    struct Uniforms { float clip[16], misc[4], east[4], top[4], under[4], vein[4], petal[4], foot[4], heart[4], more[4]; };
    void begin(gfx::Device& dev, gfx::PipelineHandle p, bool cast) { dev.setPipeline(p); if (!cast) sunFrame_(); air_.bind(dev,2); dev.setTexture(1,list_); dev.setVertexBuffer(vb_); dev.setIndexBuffer(ib_); }
    /// what: 0 a plant, 1 a stalk under water, 2 a cell of far ones.
    void one(gfx::Device& dev, const Frame& f, const flat::Species& s, int what, std::size_t first, const Form& g, std::size_t n) {
        Uniforms u{}; const mat4& c=clip_ ? *clip_ : f.sunClip; std::copy(c.m,c.m+16,u.clip); u.more[0]=sunk_ && sunk_() ? 1.f : 0.f; u.misc[0]=float(first); u.misc[1]=float(1/f.unit); u.misc[2]=float(std::fmod(f.seconds,3600.)); u.misc[3]=float(what); const auto e=f.toSceneAxis(east_); u.east[0]=e.x; u.east[1]=e.y; u.east[2]=e.z; u.east[3]=float(s.wideM);
        const auto put=[](float* to, flat::V3 c, double w) { to[0]=float(c.x); to[1]=float(c.y); to[2]=float(c.z); to[3]=float(w); };
        put(u.top,s.top,s.ribs); put(u.under,s.under,s.role==flat::Role::stand ? 1 : 0); put(u.vein,s.vein,int(s.role)); put(u.petal,s.petal,s.role==flat::Role::stand ? s.standM : 0); put(u.foot,s.foot,far_*.45); put(u.heart,s.heart,s.wideM);
        dev.setUniforms(0,&u,sizeof u); dev.drawIndexed(g.count,g.first,0,std::uint32_t(n));
    }
    void draw(gfx::Device& dev, const Frame& f, gfx::PipelineHandle pipe, bool cast) {
        if (!grown_) return; constexpr std::size_t each=flat::kLevels*2+1; begin(dev,pipe,cast);
        for (const bool cut:{false,true}) { bool set=!cut; for (std::size_t k=0;k<species_.size();++k) { const auto& s=species_[k]; if ((s.role==flat::Role::carpet)!=cut || (cut && cast && !clip_)) continue;
            for (std::size_t l=0;l<each;++l) { const auto n=many_[k*each+l]; const auto& g=forms_[k*each+l]; if (!n || !g.count || (cast && !clip_ && (l==each-1 || l%flat::kLevels==3))) continue; if (!set && !cast) { begin(dev,cutPipe_,false); set=true; } one(dev,f,s,l==each-1 ? 1 : 0,first_[k*each+l],g,n); } } }
    }

    static constexpr const char* kBlock="layout(std140) uniform U0 { mat4 m_clip; vec4 m_misc,m_east,m_top,m_under,m_vein,m_petal,m_foot,m_heart,m_more; };\n";
    static constexpr const char* kVertex=R"(
uniform highp sampler2D tex1;
#ifdef GENESIS_SHEET
out vec4 v_sheet;      // colour and height over the water
#endif
layout(location=0) in vec3 a_pos; layout(location=1) in vec4 a_nrm; layout(location=2) in vec4 a_uv;
#ifndef GENESIS_CAST
out vec3 v_pos; out vec3 v_nrm; out vec3 v_haze; out vec3 v_left; out vec2 v_uv; out float v_tone; flat out float v_part; flat out vec4 v_own; flat out vec3 v_sun; flat out vec3 v_sky;
#endif
float s8(float v){ v=floor(v*255.0+0.5); return (v>127.5?v-256.0:v)/127.0; }
void main(){
  int i=int(m_misc.x+0.5)+gl_InstanceID; ivec2 g=ivec2(i%256*2,i/256); vec4 A=texelFetch(tex1,g,0), B=texelFetch(tex1,g+ivec2(1,0),0);
  vec3 up=normalize(A.xyz+aEye.xyz), X=normalize(m_east.xyz-up*dot(m_east.xyz,up)), Z=cross(X,up); float c=cos(B.x), s=sin(B.x), time=m_misc.z; vec3 E=X*c+Z*s, N=Z*c-X*s, p=a_pos, m=vec3(s8(a_nrm.x),s8(a_nrm.y),s8(a_nrm.z));
  float size=A.w*(1.0-smoothstep(0.03,0.35,aSeason.x)), own=B.z*39.7;
  if(m_misc.w>1.5){ size=A.w; p.xz*=size; p.y=0.05; }
  else if(m_misc.w>0.5){ float t=-p.y, r=0.004+0.005*size*m_heart.w; p.xz=p.xz*r+vec2(sin(t*3.1416)*0.10*sin(own),sin(t*5.0+time*0.35+own)*0.05*t*(1.0-t)*4.0)*B.y*min(size*4.0,1.0); p.y=-t*(B.y+0.05); }
  else {
    p*=size;
    // The ripples lift one side of a leaf after the other; what stands bends in the wind.
    float w=time*1.15+own; vec2 lean=vec2(sin(w),cos(w*0.83+1.7))*0.012/max(m_heart.w*size,0.25)*0.35; p.y+=dot(p.xz,lean)+0.003*sin(w*1.31)+0.0055+0.007*fract(own); m.xz-=lean;
    float tall=max(p.y-0.05,0.0); p.xz+=vec2(sin(time*1.7+own)+0.6*sin(time*0.6),cos(time*1.3+own)*0.5)*0.035*tall*tall*(1.0+aFall.x*40.0);
    p.y+=length(A.xyz)*0.0004;      // far off the depth cannot tell a leaf from the water it lies on
  }
  if(m_more.x>0.5) p.y-=0.04+min(length(A.xyz)*0.01,0.25);      // seen from below the leaves hang under the ripples, or the skin of the water hides them
  vec3 at=A.xyz+E*p.x+N*p.z+up*p.y;
#ifdef GENESIS_CAST
#ifdef GENESIS_SHEET
  v_sheet=vec4(m_misc.w>0.5?vec3(0.07,0.06,0.03):m_under.rgb,min(p.y,-0.03)); gl_Position=m_clip*vec4(place(at*m_misc.y),1.0);
#else
  gl_Position=m_clip*vec4(at*m_misc.y,1.0);
#endif
#else
  v_pos=at; v_nrm=normalize(E*m.x+N*m.z+up*m.y); v_part=floor(a_nrm.w*255.0+0.5); v_uv=vec2(s8(a_uv.x),s8(a_uv.y)); v_tone=a_uv.z; v_own=vec4(own,size,B.z,B.w);
  float r=length(at+aEye.xyz), mu=dot(up,aTo.xyz); airThrough(normalize(at),length(at),v_haze,v_left); v_sun=airSunAt(max(r,aSize.x),mu)*0.31830989; v_sky=airSky(mu)*0.31830989;
  v_pos=at*m_misc.y; gl_Position=u_viewProj*vec4(place(v_pos),1.0);
  if(m_more.x>0.5){ vec4 q=u_viewProj*vec4(place(v_pos*0.5),1.0); gl_Position.z=q.z/max(q.w,1e-6)*gl_Position.w; }      // and before it by half of the way: near the eye the skin is drawn nearer than it is, and its waves reach lower than any leaf
#endif
}
)";
    static constexpr const char* kFragment=R"(
in vec3 v_pos; in vec3 v_nrm; in vec3 v_haze; in vec3 v_left; in vec2 v_uv; in float v_tone; flat in float v_part; flat in vec4 v_own; flat in vec3 v_sun; flat in vec3 v_sky;
layout(location=0) out vec4 o_color;
vec2 padDice(vec2 c){ uvec2 q=uvec2(ivec2(c)+8192); uint h=q.x*0x9E3779B1u^q.y*0x85EBCA77u; h^=h>>15; h*=0x2C1B3C6Du; h^=h>>12; return vec2(float(h&65535u),float(h>>16))/65535.0; }
float padNoise(vec2 p){ vec2 c=floor(p), f=p-c; f=f*f*(3.0-2.0*f); return mix(mix(padDice(c).x,padDice(c+vec2(1,0)).x,f.x),mix(padDice(c+vec2(0,1)).x,padDice(c+vec2(1,1)).x,f.x),f.y); }
// Round leaves strewn over a plane, one to a cell, `cover` of the cells taken: x how much of the pixel lies on one, y a number of its own, zw from its middle, -1..1.
vec4 padStrewn(vec2 p,float cover,float px){
  vec2 b=floor(p); vec4 o=vec4(0.0); float top=-1.0;
  for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){ vec2 c=b+vec2(i,j), h=padDice(c), k=padDice(c+vec2(371.0,97.0)); if(h.x>cover) continue; vec2 e=(p-c-0.5-(k-0.5)*0.86)/(0.40+0.22*h.y); float l=length(e*(1.0+vec2(0.22,-0.05)*(k.x-0.3))); if(l<1.0+px&&k.y>top){ top=k.y; o=vec4(smoothstep(1.0+px,1.0-px,l),h.y,e); } }
  return o; }
vec3 padLit(vec3 alb,vec3 through,vec3 N,vec3 V,vec3 up,float gloss,float shade,float open){
  vec3 L=aTo.xyz, H=normalize(V+L); float nl=dot(N,L), day=smoothstep(-0.02,0.05,dot(up,L)); vec3 sun=v_sun*shade*day, c=alb*(sun*max(nl,0.0)+v_sky*airOn(dot(N,up),v_sun,v_sky,dot(up,L))*open)+through*(sun*max(-nl,0.0)+v_sky*0.12*open);
  float f=0.04+0.96*pow(1.0-clamp(dot(N,V),0.0,1.0),5.0); return c+gloss*(v_sky*f*0.9*open+sun*(0.04+0.96*pow(1.0-max(dot(V,H),0.0),5.0))*9.0*pow(max(dot(N,H),0.0),70.0)); }
void main(){
  vec3 V=-normalize(v_pos), up=normalize(aEye.xyz+v_pos/m_misc.y), N=normalize(v_nrm); float metre=1.0/m_misc.y, away=length(v_pos)*metre;
#ifdef GENESIS_WIDE
  // v_own.z: the share of the cell that is covered.
  vec2 p=v_uv*0.5*v_own.y, q=p+v_own.x*vec2(3.7,1.9); float px=max(length(dFdx(p)),length(dFdy(p))), leaf=m_vein.w>3.5?0.30:m_vein.w>0.5&&m_vein.w<1.5?2.1:m_heart.w*1.15, seen=smoothstep(0.8,0.25,px/leaf);
  float edge=smoothstep(1.0,0.45,length(v_uv)+0.55*(padNoise(q*0.45)-0.5)+0.3*(padNoise(q*1.7)-0.5))*smoothstep(1.0,0.72,max(abs(v_uv.x),abs(v_uv.y))), thick=m_vein.w>3.5?0.9:0.68, cover=clamp(v_own.z*thick,0.0,1.0)*edge, own=0.5, a=cover*0.68; if(seen>0.0){ vec4 s=padStrewn(q/leaf,cover,px/leaf); a=mix(a,s.x,seen); own=mix(own,s.y,seen); }
  a*=smoothstep(m_foot.w,m_foot.w*2.0,away)*(1.0-smoothstep(0.03,0.35,aSeason.x)); if(a<0.004) discard;
  vec3 alb=m_top.rgb*(0.8+0.5*own)*mix(1.0,0.75+0.5*padNoise(q*0.8),0.6), c=padLit(alb,vec3(0.0),up,V,up,m_vein.w>3.5?0.25:0.7,1.0,1.0); o_color=vec4(rtsEncodeScene(c*v_left+v_haze)*a,a); return;
#else
  float shade=away<90.0?sunShade(v_pos,up):1.0; vec3 alb, through; float gloss=0.0, open=0.55+0.45*v_tone;
#ifdef GENESIS_CUT
  // Duckweed: a frond is four millimetres long, two or three hold together. Past the point where a pixel is wider it is a green skin with torn edges.
  vec2 p=v_uv*0.5*m_heart.w*v_own.y, q=p+v_own.x*vec2(1.37,0.71); float px=max(length(dFdx(p)),length(dFdy(p))), cell=0.0052, seen=smoothstep(0.75,0.28,px/cell);
  float edge=1.0-length(v_uv)+0.85*(padNoise(q*5.0)-0.5)+0.45*(padNoise(q*19.0)-0.5), cover=smoothstep(0.02,0.42,edge), skin=0.72+0.5*(padNoise(q*41.0)-0.5); vec4 s=vec4(1.0,0.5,0.0,0.0);
  if(seen>0.0){ s=padStrewn(q/cell,cover*1.05,px/cell); if(mix(cover>0.35?1.0:0.0,s.x,seen)<0.5) discard; } else if(cover<0.35+0.3*(padNoise(q*70.0)-0.5)) discard;
  alb=mix(m_top.rgb*skin,mix(m_top.rgb,m_vein.rgb,s.y*0.6)*(0.75+0.5*s.y),seen); N=normalize(N+seen*0.55*(m_east.xyz*s.z+cross(m_east.xyz,up)*s.w)); through=alb*0.4; gloss=0.35; open=1.0;
#else
  bool below=dot(N,V)<0.0; if(below) N=-N; float old=smoothstep(0.90,1.0,fract(v_own.x*7.3));
  if(v_part<0.5){
    float r=length(v_uv), a=atan(v_uv.y,v_uv.x); if(m_vein.w>2.5){ r=v_uv.y; }      // a leaf of a rosette is known across and along
    float ribs=m_top.w, lines, px, wide=m_heart.w*v_own.y*0.5;
    if(m_vein.w>2.5){ float d=abs(fract(v_uv.x*ribs*0.5+0.5)-0.5); px=max(fwidth(v_uv.x*ribs*0.5),1e-4); lines=smoothstep(0.16+px,0.05,d)*smoothstep(1.1,0.3,px); }
    else { vec2 dir=v_uv/max(r,1e-4); px=max(length(dFdx(v_uv)),length(dFdy(v_uv))); float k=a*ribs*0.15915494, d=abs(fract(k)-0.5)*6.2831853*r/ribs, k2=k*2.0+0.5, e=abs(fract(k2)-0.5)*3.1415927*r/ribs, w=0.014*(1.15-r);
      lines=smoothstep(w+px,w*0.4,abs(3.1415927*r/ribs-d))*smoothstep(3.0,0.8,px/w); lines=max(lines,0.6*smoothstep(w*0.6+px,w*0.2,abs(1.5707963*r/ribs-e))*smoothstep(0.42,0.6,r)*smoothstep(2.0,0.5,px/w)); lines=max(lines,smoothstep(0.05,0.02,r)); }
    float blot=padNoise(v_uv*3.0+v_own.x), fine=padNoise(v_uv*wide*260.0+v_own.x); vec3 top=m_top.rgb*(0.72+0.55*blot)*(0.85+0.4*fract(v_own.x*3.1));
    top=mix(top,m_vein.rgb,lines*0.55); top*=mix(1.0,0.86+0.28*fine,smoothstep(0.004,0.0012,length(dFdx(v_pos))*metre)); top=mix(top,m_under.rgb*1.1,0.45*smoothstep(0.90,1.0,r)*step(m_vein.w,1.5)); { float rot=padNoise(v_uv*2.3+v_own.x*1.7)*0.6+padNoise(v_uv*9.0+v_own.x)*0.28+0.12*fine+0.30*r*r; top=mix(top,mix(vec3(0.20,0.19,0.035),vec3(0.13,0.075,0.030),smoothstep(0.75,0.98,rot)),old*smoothstep(0.42,0.80,rot)*(1.0-0.35*lines)); }
    top=mix(top,vec3(0.24,0.17,0.06),clamp(aSeason.y,0.0,1.0)*0.75); vec3 low=mix(m_under.rgb*(0.8+0.4*blot),m_under.rgb*1.7+0.02,lines); alb=below?low:top; through=(below?top:low)*mix(vec3(0.55,0.75,0.25),vec3(0.8),0.3)*0.8*(1.0-0.5*lines); gloss=below?0.25:m_under.w>0.5?0.35:0.95;
    if(!below&&length(dFdx(v_pos))*metre<0.01) N=normalize(N+0.10*(blot-0.5)*V.zxy-0.10*lines*up*0.0+0.05*(fine-0.5)*V.yzx);
  } else if(v_part<1.5){ float t=v_uv.y, line=0.5+0.5*cos(v_uv.x*34.0); alb=mix(m_foot.rgb,m_petal.rgb,smoothstep(0.0,0.62,t))*(0.93+0.07*line*smoothstep(0.2,0.05,fwidth(v_uv.x*5.4))); alb*=0.82+0.18*t; through=alb*0.55; gloss=0.12; }
  else if(v_part<2.5){ alb=mix(m_top.rgb,m_under.rgb,0.35)*1.15; through=alb*0.15; gloss=0.35; }
  else if(v_part<3.5){ alb=m_heart.rgb*(0.7+0.4*v_uv.y); through=alb*0.3; }
  else { alb=vec3(0.045,0.035,0.030); through=alb*0.2; }
#endif
  if(m_misc.w>0.5){ alb=mix(m_top.rgb,vec3(0.16,0.10,0.05),0.5)*0.8; open=0.8; shade=1.0; }
  vec3 c=padLit(alb,through,N,V,up,gloss,shade,open); if(aTorch.x>0.0) c+=alb*(torchLight(v_pos*metre,N)*torchShade(v_pos,up)+torchBack(v_pos*metre,N));
  o_color=vec4(rtsEncodeScene(c*v_left+v_haze),1.0);
#endif
}
)";
    std::function<int(int,Vec,bool)> depth_; std::function<bool()> sunk_; Grass::Air air_; std::function<void()> sunFrame_; std::string shade_, vs_, cast_, fs_, cutFs_, wideFs_, error_;
    std::vector<flat::Species> species_; std::vector<Form> forms_; Form square_; std::unordered_map<std::uint64_t,Patch> map_; std::vector<Want> missing_; std::vector<Beside> beside_; std::vector<std::vector<float>> bins_; std::vector<float> rows_; std::vector<std::size_t> first_, many_;
    gfx::BufferHandle vb_, ib_; gfx::TextureHandle list_; gfx::PipelineHandle pipe_, cutPipe_, widePipe_, castPipe_, sheetPipe_; std::vector<gfx::ShaderHandle> shaders_;
    Vec east_{1,0,0}; int body_=-1; bool grown_=false; std::size_t drawn_=0, cells_=0; double now_=0, last_=-1e9, most_=7e5, triangles_=0; float far_=110, wide_=900, near_=1, thin_=1;
};

} // namespace genesis::world
