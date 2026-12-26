#pragma once
// Grass around the eye, from the last hundred metres down to the boots: tufts of AIVERSE Terra as real blades, tools/world/grass.py.
// The workers say where they stand (Meadow.h). Far tufts have fewer and wider blades; farther still the ground's own colour is enough.
// At the feet and closer to the eye every blade, stem and spikelet stands by itself: smooth bends, veins, hairs, nodes, husks.
#include "Closeup.h"
#include "Herd.h"
#include "Meadow.h"
#include "Paving.h"
#include "Trample.h"
#include <algorithm>
#include <array>
#include <map>
#include <numeric>

namespace genesis::world {

class Grass final : public Layer {
public:
    using Air=Herd::Air;
    /// air, sunFrame, shadowGlsl: as for the herd; depth: level of the ground's mesh at a place; sun and sky are taken once, at the eye's feet.
    Grass(Air air, std::function<void()> sunFrame, std::string shadowGlsl, std::function<int(int,Vec,bool)> depth) : depth_(std::move(depth)), air_(std::move(air)), sunFrame_(std::move(sunFrame)), shade_(std::move(shadowGlsl)) {}
    const char* name() const override { return "grass"; }
    /// Share of the tufts that is drawn, for slow machines; how far they reach, metres.
    /// near: how much sooner a tuft gives up its finer blades; most: triangles of a frame, past them the tufts thin out by themselves.
    /// rough: the ground is kept coarse (behind the film), tufts take it so.
    /// close, tufts: metres to which tufts stand blade by blade, and how many of them at most.
    void quality(float share, float reach, float near=1, double most=1e9, float close=1.4f, int tufts=40, bool rough=false) { share_=share; far_=reach; near_=near; most_=most; close_=close; tuftsClose_=tufts; rough_=rough; }
    /// Feet and trunks that lay it down; null: nobody does.
    const Trample* trample=nullptr;
    /// Towns: no tuft on a pavement, a lawn is mown and full, lamps light both.
    void town(Paving p) { town_=std::move(p); }

    bool file(gfx::Device& dev, const std::uint8_t* p, std::size_t size) override {
        const std::uint8_t* const end=p+size; const auto take=[&](void* to, std::size_t n) { if (std::size_t(end-p)<n) return false; std::memcpy(to,p,n); p+=n; return true; };
        char mark[4]; std::uint32_t n=0; if (!take(mark,4) || std::memcmp(mark,"GRS1",4) || !take(&n,4) || n>32) return false;
        std::vector<std::uint8_t> vertices; std::vector<std::uint32_t> index;
        for (std::uint32_t k=0;k<n;++k) { Model m; std::uint32_t c[6]; if (!take(&m.kind,4) || !take(&m.top,4) || !take(c,24)) return false;
            Mesh own[3]; for (int l=0;l<3;++l) { own[l].corners.resize(std::size_t(c[l*2])*20); own[l].index.resize((c[l*2+1]+1)&~1u); if (!take(own[l].corners.data(),own[l].corners.size()) || !take(own[l].index.data(),own[l].index.size()*2)) return false; own[l].index.resize(c[l*2+1]); }
            const Mesh all[kLevels]={own[0],own[1],thin(own[1],2),own[2],thin(own[2],2),thin(own[2],4)};
            for (int l=0;l<kLevels;++l) { const auto base=std::uint32_t(vertices.size()/20); vertices.insert(vertices.end(),all[l].corners.begin(),all[l].corners.end()); m.first[l]=std::uint32_t(index.size()); m.count[l]=std::uint32_t(all[l].index.size()); for (const auto i:all[l].index) index.push_back(base+i); }
            models_.push_back(m); }
        if (!take(mark,4) || std::memcmp(mark,"GRN1",4)) return false;
        std::vector<float> t; const auto s16=[](const std::uint8_t* q) { std::int16_t v; std::memcpy(&v,q,2); return float(v)/40000.f; }; const auto s8=[](std::uint8_t v) { return float(std::int8_t(v))/127.f; };
        for (auto& m:models_) { std::uint32_t c[2]; if (!take(c,8) || std::size_t(end-p)<std::size_t(c[0])*88+std::size_t(c[1])*16) return false; m.strips=int(c[0]); m.seeds=int(c[1]); m.stripAt=int(t.size()/4);
            for (std::uint32_t i=0;i<c[0];++i, p+=88) for (int k=0;k<7;++k) { const auto* q=p+k*12; const float row[8]{s16(q),s16(q+2),s16(q+4),float(q[6])/20000.f,s8(q[7]),s8(q[8]),s8(q[9]),float(q[10])+256*float(k ? p[85] : p[84])}; t.insert(t.end(),row,row+8); }
            m.seedAt=int(t.size()/4); for (std::uint32_t i=0;i<c[1];++i, p+=16) { const float row[8]{s16(p),s16(p+2),s16(p+4),float(p[12])/20000.f,s16(p+6),s16(p+8),s16(p+10),float(p[13])+256*float(p[14])}; t.insert(t.end(),row,row+8); } }
        gfx::TextureDesc d; d.width=512; d.height=int((t.size()/4+511)/512); nodes_=t;
        // A ball round every strip and spikelet: most are passed by without a look at their nodes.
        for (auto& m:models_) { m.ballAt=int(balls_.size()/4); for (int i=0;i<m.strips+m.seeds;++i) { const bool seed=i>=m.strips; const float* q=&nodes_[std::size_t(seed ? m.seedAt+(i-m.strips)*2 : m.stripAt+i*14)*4]; const int n=seed ? 2 : 7, step=seed ? 4 : 8; float lo[3]{1e9f,1e9f,1e9f}, hi[3]{-1e9f,-1e9f,-1e9f}, wide=0; for (int k=0;k<n;++k) { wide=std::max(wide,q[seed ? 3 : k*8+3]); for (int a=0;a<3;++a) { lo[a]=std::min(lo[a],q[k*step+a]); hi[a]=std::max(hi[a],q[k*step+a]); } }
            const float x=hi[0]-lo[0], y=hi[1]-lo[1], z=hi[2]-lo[2]; balls_.insert(balls_.end(),{(lo[0]+hi[0])*.5f,(lo[1]+hi[1])*.5f,(lo[2]+hi[2])*.5f,std::sqrt(x*x+y*y+z*z)*(seed ? .85f : .5f)+wide*1.3f}); } }
        t.resize(std::size_t(d.height)*2048); d.format=gfx::PixelFormat::RGBA32F; d.filter=gfx::Filter::Nearest; d.data=t.data(); d.label="grass pieces"; pieces_=dev.createTexture(d);
        // A piece 0..1 along and -1..1 across: a blade at the eye, a blade at the feet, a spikelet at the eye, one at the feet.
        for (const auto& [rows,cols]:{std::pair{12,4},{6,2},{4,4},{2,3}}) { std::vector<float> v; std::vector<std::uint16_t> ix; const int w=cols+1; for (int i=0;i<=rows;++i) for (int k=0;k<=cols;++k) { v.push_back(float(i)/float(rows)); v.push_back(float(k)/float(cols)*2-1); }
            for (int i=0;i<rows;++i) for (int k=0;k<cols;++k) for (const int q:{0,1,w,1,w+1,w}) ix.push_back(std::uint16_t(i*w+k+q));
            Piece g; g.count=std::uint32_t(ix.size()); gfx::BufferDesc e; e.size=v.size()*4; e.data=v.data(); g.vertices=dev.createBuffer(e); e.type=gfx::BufferType::Index; e.size=ix.size()*2; e.data=ix.data(); g.indices=dev.createBuffer(e); grids_.push_back(g); }
        gfx::BufferDesc b; b.size=vertices.size(); b.data=vertices.data(); vb_=dev.createBuffer(b); b={}; b.type=gfx::BufferType::Index; b.size=index.size()*4; b.data=index.data(); ib_=dev.createBuffer(b);
        return vb_.valid() && ib_.valid();
    }
    /// The lists of what stands here, ten megabytes: made when somebody comes down to the grass, given back half a minute after the eye has left.
    bool lists(gfx::Device& dev, bool on) {
        if (on==tufts_.valid()) return on;
        if (!on) { clear(); for (auto* t:{&tufts_,&patches_,&list_,&keptList_}) { if (t->valid()) dev.destroyTexture(*t); *t={}; } return false; }
        gfx::TextureDesc t; t.format=gfx::PixelFormat::RGBA32F; t.filter=gfx::Filter::Nearest;
        t.width=Meadow::kTufts*2; t.height=kPatches; t.label="grass tufts"; tufts_=dev.createTexture(t); t.width=Meadow::kTufts; t.height=1+kTrodden; t.label="grass patches"; patches_=dev.createTexture(t); t.width=kRow; t.height=kList; t.label="grass list"; list_=dev.createTexture(t); t.height=kKept; t.label="grass that throws kept shadows"; keptList_=dev.createTexture(t);
        return tufts_.valid() && patches_.valid() && list_.valid() && keptList_.valid();
    }
    bool init(gfx::Device& dev) override {
        vs_=std::string(AIVERSE_GLSL_FRAME)+air_.glsl(5)+kPlaceGlsl+Trample::kGlsl+kCommon+kVertex; fs_=std::string(AIVERSE_GLSL_FRAME)+air_.glsl(5)+shade_+kLight+kFragment;
        gfx::ShaderDesc s; s.glslVertex=vs_.c_str(); s.glslFragment=fs_.c_str(); s.textureSlots=16; s.uniformSlots=7; s.label="grass"; shader_=dev.createShader(s);
        gfx::PipelineDesc p; p.shader=shader_; p.stride=20; p.attrCount=3; p.indexType=gfx::IndexType::UInt32; p.cull=gfx::CullMode::None; p.label="grass";
        p.attrs[0]={0,gfx::VertexFormat::Float3,0}; p.attrs[1]={1,gfx::VertexFormat::UByte4N,12}; p.attrs[2]={2,gfx::VertexFormat::UByte4N,16}; pipe_=dev.createPipeline(p);
        // Without a discard the card shades only the blade in front, however many stand behind it.
        wholeFs_="#define WHOLE\n"+fs_; s.glslFragment=wholeFs_.c_str(); s.label="grass, whole tufts"; wholeShader_=dev.createShader(s); p.shader=wholeShader_; p.label=s.label; wholePipe_=dev.createPipeline(p);
        cast_="#define GENESIS_CAST\n"+vs_; s.glslVertex=cast_.c_str(); s.glslFragment="void main(){}"; s.label="grass shadow"; castShader_=dev.createShader(s); p.shader=castShader_; p.depthOnly=true; p.depthBiasConstant=1; p.depthBiasSlope=1.5f; castPipe_=dev.createPipeline(p);
        closeVs_=std::string(AIVERSE_GLSL_FRAME)+air_.glsl(5)+kPlaceGlsl+Trample::kGlsl+kCommon+kCloseVs; closeFs_=std::string(AIVERSE_GLSL_FRAME)+air_.glsl(5)+shade_+Closeup::kNoise+kLight+kCloseFs;
        s.glslVertex=closeVs_.c_str(); s.glslFragment=closeFs_.c_str(); s.label="grass close up"; closeShader_=dev.createShader(s); { gfx::PipelineDesc c; c.shader=closeShader_; c.stride=8; c.attrCount=1; c.attrs[0]={0,gfx::VertexFormat::Float2,0}; c.indexType=gfx::IndexType::UInt16; c.cull=gfx::CullMode::None; c.label="grass close up"; closePipe_=dev.createPipeline(c); }
        for (int i=kPatches-1;i>=0;--i) free_.push_back(i);
        if (!pipe_.valid() || !wholePipe_.valid() || !closePipe_.valid() || !castPipe_.valid()) return false;
        rows_.resize(std::size_t(kRow)*kList*4); return true;
    }
    void wants(std::vector<Want>& out) override { out.insert(out.end(),missing_.begin(),missing_.end()); }
    int ahead(gfx::Device& dev, const Frame& f, std::vector<Want>& out) override {
        if (f.altitude>60 || f.altitude<-1 || models_.empty() || (f.body!=body_ && now_-last_<1)) return 0;
        if (f.body!=body_) { clear(); body_=f.body; } now_=last_=f.seconds; if (!lists(dev,true)) return 0;
        const Vec up=normalize(f.eye); const int level=Meadow::level(f.radius); double a, b; const int face=planet::faceOf(up,a,b); const double k=std::ldexp(1.0,level), side=f.radius*planet::kPi/2/k; const int cx=int((a+1)/2*k), cy=int((b+1)/2*k), reach=int(far_/side)+1; int all=0;
        for (int j=-reach;j<=reach;++j) for (int i=-reach;i<=reach;++i) {
            const planet::Tile t{face,level,cx+i,cy+j}; if (t.x<0 || t.y<0 || t.x>=int(k) || t.y>=int(k)) continue;
            const Vec there=t.at(.5,.5); const double way=std::max(0.,length(there-up)*f.radius-side*.7); if (way>far_) continue; ++all;
            if (const auto found=map_.find(key(t)); found!=map_.end()) { found->second.seen=now_; continue; }
            out.push_back({f.body,t,(f.needed(there*length(f.eye),side*.8)>=1 ? 2 : 1)/(1+way)});
        }
        return all;
    }
    void give(gfx::Device& dev, int body, const planet::Tile& t, const std::uint8_t* bytes, std::size_t size) override {
        const auto was=map_.find(key(t)); if (body!=body_ || (was!=map_.end() && !was->second.old) || !tufts_.valid()) return;
        Patch p; p.tile=t; p.seen=now_; if (was!=map_.end()) { p.depth=was->second.depth; if (was->second.row>=0) free_.push_back(was->second.row); leave(was->second); map_.erase(was); }
        if (size>=32) { double head[4]; std::memcpy(head,bytes,32); p.middle={head[0],head[1],head[2]}; p.low=int(head[3]); const std::size_t n=std::min((size-32)/sizeof(Tuft),std::size_t(Meadow::kTufts)); p.tufts.resize(n); if (n) std::memcpy(p.tufts.data(),bytes+32,n*sizeof(Tuft)); }
        p.wild=p.tufts; p.wildLow=p.low; if (!settle(dev,p,true)) return;
        map_[key(t)]=std::move(p);
    }
    void again(int body, const planet::Tile* t) override { if (body==body_) for (auto& [k,p]:map_) if (!t || p.tile==*t) p.old=true; }
    /// Other plants grow within `metres` of a place now: its tufts stand until the new ones come.
    void again(int body, Vec dir, double R, double metres) { if (body==body_) for (auto& [k,p]:map_) if (length(p.tile.at(.5,.5)-dir)*R<metres+p.tile.side(R)*.8) p.old=true; }
    void prepare(gfx::Device& dev, const Frame& f) override {
        // The nearest body with a place to stand on.
        if (f.body!=body_) { if (f.altitude>200 || models_.empty()) return; clear(); body_=f.body; }
        bodyRadius_=f.radius; missing_.clear(); near_by_.clear(); casters_.clear(); drawn_=0; if (!f.kept || f.altitude>200) kept_=0, keptIs_=0; now_=f.seconds; beside_.clear(); for (int i=0;i<3;++i) turn_[i]=f.turn[i]; if (f.altitude>200 || models_.empty()) { if (now_-last_>30) lists(dev,false); return; }
        last_=now_; if (!lists(dev,true)) return;
        const Vec up=normalize(f.eye); const int level=Meadow::level(f.radius); double a, b; const int face=planet::faceOf(up,a,b); const double k=std::ldexp(1.0,level), side=f.radius*planet::kPi/2/k; const int cx=int((a+1)/2*k), cy=int((b+1)/2*k), reach=int(far_/side)+1;
        std::vector<float> places(std::size_t(kPatches)*4); lists_.resize(models_.size()*(kLevels+3)); struct Near { float d, id; int model; }; std::vector<Near> close; for (auto& l:lists_) l.clear();
        mapped_=0; for (int k=0;k<f.mapCount;++k) if (const auto& c=f.maps[k];c.texel<.03) { mapped_|=1u<<c.level; auto& m=maps_[c.level]; m.lists.resize(models_.size()*2); for (auto& l:m.lists) l.clear(); }
        int left=32; const unsigned changes=town_.changes ? town_.changes() : 0; const mat4 view=f.camera.view(); const float th=std::tan(f.camera.fovY*.5f), wide=th*float(f.width)/float(f.height), unit=float(f.unit);
        const float crisp=std::max(float(f.height)/(2*th)/1350,.3f);      // blades of afar are as wide as a pixel of this picture
        // The camera's axes in those of the body: a tile is wide, most of its tufts may stand beside the picture. Two metres are left for their shadows.
        const auto axis=[&](int k) { return f.turn[0]*double(view.m[k])+f.turn[1]*double(view.m[k+4])+f.turn[2]*double(view.m[k+8]); }; const Vec ax=axis(0), ay=axis(1), az=axis(2);
        const float px[3]{float(ax.x),float(ax.y),float(ax.z)}, py[3]{float(ay.x),float(ay.y),float(ay.z)}, pz[3]{float(az.x),float(az.y),float(az.z)};
        const float wx=wide*(1.03f+std::fabs(f.camera.lensShift.x)), wy=th*(1.03f+std::fabs(f.camera.lensShift.y)), mx=2*std::sqrt(1+wx*wx), my=2*std::sqrt(1+wy*wy);
        for (int j=-reach;j<=reach;++j) for (int i=-reach;i<=reach;++i) {
            planet::Tile t{face,level,cx+i,cy+j}; const Vec there=t.at(.5,.5); const double way=std::max(0.,length(there-up)*f.radius-side*.7); if (way>far_) continue;
            if (t.x<0 || t.y<0 || t.x>=int(k) || t.y>=int(k)) { double p, q; const int g=planet::faceOf(there,p,q); t={g,level,std::clamp(int((p+1)/2*k),0,int(k)-1),std::clamp(int((q+1)/2*k),0,int(k)-1)}; }
            const auto found=map_.find(key(t)); const float3 c=view.transformPoint(f.toScene(found==map_.end() ? there*length(f.eye) : found->second.middle)); const float r=float(side*.8/unit); const bool in=c.z<r && std::fabs(c.x)<-c.z*wide*1.05f+r*1.6f;
            if (found==map_.end()) { missing_.push_back({f.body,t,(in ? 2 : 1)/(1+way)}); continue; }
            Patch& p=found->second; p.seen=now_; if (p.old) missing_.push_back({f.body,t,(in ? 1. : .5)/(1+way)}); const bool all=f.kept && way<24; if (!in && !all) continue;
            if (town_.changes && p.town!=changes && left>0) { --left; settle(dev,p,false); }
            if (p.row<0) continue;
            // No tuft hangs over a ground that is still coarse.
            // Beside the picture the ground stays a draft, but tall blades at the feet reach into it: there a draft will do, and any quarter of the patch.
            // Behind the film the ground is coarser, and the camera stays off it: blades would wait for ground that never comes.
            const int fine=level-(rough_ ? way<9 ? 2 : way<20 ? 3 : 4 : way<20 ? 1 : way<45 ? 2 : 3); for (int n=0;n<4 && p.depth<fine;++n) {
                const Vec at=p.tile.at(.25+.5*(n&1),.25+.5*(n>>1)), v=at*length(p.middle)-f.eye; const double ahead=-dot(az,v), room=side*.36, high=std::fabs(dot(ay,v)), across=std::fabs(dot(ax,v));
                p.depth=std::max(p.depth,depth_(f.body,at,ahead<-room || across>std::max(ahead,0.)*wx+room || high>std::max(ahead,0.)*wy+room)); }
            if (p.depth<fine) continue;
            if (all) { side_=side*.75+2; near_by_.push_back({p.middle,key(t)}); casters_.push_back(&p); }      // its shadow stays when the eye turns: no tuft is left out
            const float3 o=f.toScene(p.middle); float* to=places.data()+std::size_t(p.row)*4; to[0]=o.x; to[1]=o.y; to[2]=o.z; to[3]=way<26 && in ? float(tread(dev,p,way)) : 0; if (to[3]<=0) leave(p); if (!in) continue;
            const Vec from=f.eye-p.middle; const float ex=float(from.x), ey=float(from.y), ez=float(from.z);
            const float most=keep(float(std::max(0.,length(from)-p.reach)))*share_*thin_;
            for (const auto n:p.order) { const Tuft& q=p.tufts[n]; if (q.rank>most) break; const float dx=q.at[0]-ex, dy=q.at[1]-ey, dz=q.at[2]-ez;
                const float ahead=-(pz[0]*dx+pz[1]*dy+pz[2]*dz); if (ahead<-2 || std::fabs(px[0]*dx+px[1]*dy+px[2]*dz)>ahead*wx+mx || std::fabs(py[0]*dx+py[1]*dy+py[2]*dz)>ahead*wy+my) continue;
                const float d=std::sqrt(dx*dx+dy*dy+dz*dz); if (q.rank>keep(d)*share_*thin_) continue;
                const int m=p.model[n]; const float near=d*(.88f+.24f*q.rank)*near_; const int l=near<6.5f ? 0 : near<15*std::min(crisp,1.f) ? 1 : near<22 ? 2 : near<44*crisp ? 3 : near<88*crisp ? 4 : 5;
                if (d<1.5f && beside_.size()<120) beside_.push_back({p.middle+Vec{q.at[0],q.at[1],q.at[2]},{q.at[0],q.at[1],q.at[2]},q.size,q.turn,m,trample && trample->any(body_) ? pressed(p,q) : Vec{}});
                // Into each map of the sun only the tufts that stand under it: the finest is a few metres wide.
                if (l<3 && mapped_) { const Vec at{dx,dy,dz}; for (int k=0;k<f.mapCount;++k) if (const auto& c=f.maps[k];(mapped_>>c.level&1) && c.meets(at,1.2)) maps_[c.level].lists[std::size_t(m*2+(l>0))].push_back(float(p.row*Meadow::kTufts+int(n))); }
                if (d<close_) close.push_back({d,float(p.row*Meadow::kTufts+int(n)),m}); lists_[d<close_*1.02f+.02f ? models_.size()*kLevels+std::size_t(m) : std::size_t(m*kLevels+l)].push_back(float(p.row*Meadow::kTufts+int(n))); }
        }
        // Too many at the feet: all of them come from less far.
        std::sort(close.begin(),close.end(),[](const Near& a, const Near& b) { return a.d<b.d; }); here_=close_; if (int(close.size())>tuftsClose_) { here_=close[std::size_t(tuftsClose_)].d; close.resize(std::size_t(tuftsClose_)); }
        int fine=0; for (const auto& c:close) if (c.d<here_) lists_[models_.size()*(kLevels+1)+std::size_t(c.model)*2+(c.d<.6f && ++fine<=4 ? 0 : 1)].push_back(c.id);
        double triangles=0; for (std::size_t l=0;l<models_.size()*kLevels;++l) triangles+=double(lists_[l].size())*models_[l/kLevels].count[l%kLevels]/3;
        thin_=std::clamp(thin_*std::clamp(float(most_/std::max(triangles,1.0)),.9f,1.05f),.05f,1.f);
        std::size_t at=0; const std::size_t most=std::size_t(kRow)*kList*4; for (auto& l:lists_) { if (at+l.size()>most) l.resize(most-at); std::copy(l.begin(),l.end(),rows_.begin()+std::ptrdiff_t(at)); at+=l.size(); }
        drawn_=at; if (f.kept) keepers(dev,f); if (!at && !kept_) return;
        for (int k=0;k<4;++k) if (mapped_>>k&1) { maps_[k].from=at; for (auto& l:maps_[k].lists) { if (at+l.size()>most) l.resize(most-at); std::copy(l.begin(),l.end(),rows_.begin()+std::ptrdiff_t(at)); at+=l.size(); } }
        dev.updateTexture(patches_,0,0,kPatches,1,places.data(),kPatches*16); const int lines=int((at/4+kRow-1)/kRow); dev.updateTexture(list_,0,0,kRow,std::max(1,lines),rows_.data(),kRow*16);
    }
    /// Tufts within twenty metres darken the ground and the legs among them; their far copies do for that.
    void shadow(gfx::Device& dev, const Frame& f) override { if (f.body==body_ && (f.column.pages ? kept_ : drawn_) && f.column.texel<.03 && f.column.still()) draw(dev,f,true); }
    /// Which tufts stand depends on the eye, so near patches tell again after a few steps.
    void casts(const Frame& f, Casts& out) override {
        if (f.body==body_ && kept_) for (const auto& [at,k]:near_by_) if (log_.tell(k,f.eye,2.)) out.changed.push_back({at,side_});
        log_.sweep();
    }
    void heavy(std::vector<gfx::PipelineHandle>& to) const override { to.push_back(wholePipe_); to.push_back(pipe_); to.push_back(closePipe_); }
    bool dress(gfx::Device& dev, const Frame& f, std::size_t k) override {
        if (models_.empty() || f.altitude<200) return false; if (f.body!=body_) { clear(); body_=f.body; } dev.setPipeline(k>1 ? closePipe_ : k ? pipe_ : wholePipe_); sunFrame_(); air_.bind(dev,5); dev.setTexture(1,tufts_); dev.setTexture(2,patches_); dev.setTexture(3,list_); dev.setTexture(4,pieces_); return true;
    }
    void opaque(gfx::Device& dev, const Frame& f) override { if (f.body==body_ && drawn_) draw(dev,f,false); }
    double breeze=1;            // how much the wind bends it against that of a usual day
    /// Every blade and spikelet beside the eye, where stand() and place() of the shader have it, wind and all.
    double brush(int body, Vec eye, double seconds) const override {
        if (body!=body_ || beside_.empty()) return 1e300;
        const auto scene=[&](Vec v) { return Vec{dot(turn_[0],v),dot(turn_[1],v),dot(turn_[2],v)}; }; const Vec up=scene(normalize(eye)), e=normalize(planet::cross(std::fabs(up.z)<.9 ? Vec{0,0,1} : Vec{1,0,0},up)), n=planet::cross(up,e), lean=e*.8+n*.6; const double w=std::fmod(seconds,3600.); constexpr double kFar=1.2; double best=kFar;
        for (const auto& b:beside_) {
            const Model& m=models_[std::size_t(b.model)]; const double size=std::fabs(b.size), flat=b.size<=0 ? .34 : 1, c=std::cos(b.turn), s=std::sin(b.turn), reach=m.top*size*1.6; const Vec o=scene(b.at-eye); if (planet::length(o)-reach>best) continue; const Vec X=e*c+n*s, Z=n*c-e*s;
            const Vec press=scene(b.press); const double high=m.top*size*flat; const double sway=(1-std::min(planet::length(press),1.))*(std::sin(w*1.7+b.turn*3)*.5+std::sin(w*.6+b.in[0]*.31+b.in[1]*.17+b.in[2]*.23)*.9)*kSway*breeze*size*m.top*2;
            const auto at=[&](const float* q) { const double tall=std::clamp(q[1]/double(m.top),0.,1.); const Vec p=Trample::bend(X*(q[0]*size)+Z*(q[2]*size)+up*(q[1]*size*flat-.012)+lean*(sway*tall*tall),up,press,high); return o+p; };
            const auto passed=[&](int i) { const float* q=&balls_[std::size_t(m.ballAt+i)*4]; const Vec p=at(q); const double r=q[3]*size+std::fabs(sway)+best; return dot(p,p)>r*r; };
            for (int i=0;i<m.strips;++i) { if (passed(i)) continue; const float* q=&nodes_[std::size_t(m.stripAt+i*14)*4]; Vec a=at(q); for (int k=1;k<7;++k) { const Vec z=at(q+k*8); best=std::min(best,Closeup::away(a,z)-1.2*size*std::max(q[k*8-5],q[k*8+3])); a=z; } }
            for (int i=0;i<m.seeds;++i) { if (passed(m.strips+i)) continue; const float* q=&nodes_[std::size_t(m.seedAt+i*2)*4]; const Vec a=at(q), z=at(q+4); best=std::min(best,Closeup::away(a,a+(z-a)*1.35)-size*q[3]); }
        }
        return best<kFar ? std::max(best-.0005,0.) : 1e300;
    }
private:
    std::vector<std::pair<Vec,std::uint64_t>> near_by_; double side_=1; CastLog log_;      // patches whose tufts throw a shadow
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
        p.order.resize(p.tufts.size()); std::iota(p.order.begin(),p.order.end(),std::uint16_t(0)); std::sort(p.order.begin(),p.order.end(),[&](std::uint16_t a, std::uint16_t b) { return p.tufts[a].rank<p.tufts[b].rank; });
        p.model.resize(p.tufts.size()); for (std::size_t n=0;n<p.tufts.size();++n) { const auto& q=p.tufts[n]; p.model[n]=std::uint8_t(pick(q.turn>Meadow::kCotton-1 ? 7 : q.turn>Meadow::kReed-1 ? 6 : q.turn>Meadow::kBloom-1 ? 5 : q.turn>Meadow::kFern-1 ? 4 : q.dry<-1 ? 3 : int(n)<p.low ? 0 : q.dry>.45f ? 1 : 2,q.turn)); }
        p.reach=0; for (const auto& q:p.tufts) p.reach=std::max(p.reach,length(Vec{q.at[0],q.at[1],q.at[2]}));
        p.town=now; if (p.tufts.empty()) return true;
        if (p.row<0) { if (free_.empty()) drop(); if (free_.empty()) return false; p.row=free_.back(); free_.pop_back(); }
        auto up=p.tufts; if (now && !up.empty()) { lampsAt_.clear(); town_.lamps(body_,p.middle,Paving::kReach+8,lampsAt_); if (!lampsAt_.empty() || town_.what(body_,normalize(p.middle))!=Paving::Wild) for (auto& q:up) q.dry=std::clamp(q.dry<-1 ? q.dry+2 : q.dry,0.f,.999f)+2*float(Paving::code(Paving::light(p.middle+Vec{q.at[0],q.at[1],q.at[2]},lampsAt_))); }
        dev.updateTexture(tufts_,0,p.row,int(up.size())*2,1,up.data(),int(up.size())*32); return true;
    }
    /// The tufts near the eye on all sides, for shadows that are kept. Only a step or another patch changes the list: who stands still pays nothing.
    void keepers(gfx::Device& dev, const Frame& f) {
        std::uint64_t is=1469598103934665603ull; for (const Patch* p:casters_) for (const std::uint64_t v:{std::uint64_t(p->row),key(p->tile),std::uint64_t(p->town)}) is=(is^v)*1099511628211ull;
        if (is==keptIs_ && length(f.eye-keptEye_)<.5) return;
        keptIs_=is; keptEye_=f.eye; keep_.resize(models_.size()*2); for (auto& l:keep_) l.clear();
        for (const Patch* p:casters_) { const Vec from=f.eye-p->middle; const float most=keep(float(std::max(0.,length(from)-p->reach)))*share_*thin_; for (const auto n:p->order) {
            const Tuft& q=p->tufts[n]; if (q.rank>most) break; const float dx=q.at[0]-float(from.x), dy=q.at[1]-float(from.y), dz=q.at[2]-float(from.z), d=std::sqrt(dx*dx+dy*dy+dz*dz); if (q.rank>keep(d)*share_*thin_) continue;
            const float near=d*(.88f+.24f*q.rank)*near_; if (near>=22) continue;
            keep_[std::size_t(p->model[n]*2+(near<6.5f ? 0 : 1))].push_back(float(p->row*Meadow::kTufts+int(n))); } }
        const std::size_t most=std::size_t(kRow)*kKept*4; std::vector<float> all; for (auto& l:keep_) { if (all.size()+l.size()>most) l.resize(most-all.size()); all.insert(all.end(),l.begin(),l.end()); }
        kept_=all.size(); if (!kept_) return; const std::size_t lines=(kept_/4+kRow-1+(kept_%4 ? 1 : 0))/kRow; all.resize(lines*kRow*4); dev.updateTexture(keptList_,0,0,kRow,int(lines),all.data(),kRow*16);
    }
    /// How a tuft leans under what walks here.
    Vec pressed(const Patch& p, const Tuft& q) const { return trample->press(p.middle+Vec{q.at[0],q.at[1],q.at[2]},.45*std::fabs(q.size)*(q.size<=0 ? .34 : 1),.16*std::fabs(q.size)); }
    /// The row of the texture of patches that says how each tuft of this one leans, 0: none does. Quickly where somebody moves, a few times a second where it only rises.
    int tread(gfx::Device& dev, Patch& p, double way) {
        if (!trample || !trample->any(body_)) return 0; const int stir=trample->stir(p.middle,p.reach); if (!stir) return 0;
        bool fresh=false; if (p.trodden<0) for (int i=0;i<kTrodden && p.trodden<0;++i) if (!rowsTaken_[std::size_t(i)]) { p.trodden=i; rowsTaken_[std::size_t(i)]=true; fresh=true; }
        if (p.trodden<0) return 0; if (!fresh && now_>=p.felt && now_-p.felt<(stir>1 ? way>14 ? .03 : 0. : .1)) return p.trodden+1;
        p.felt=now_; lean_.assign(Meadow::kTufts*4,0.f); for (std::size_t n=0;n<p.tufts.size();++n) { const Vec v=pressed(p,p.tufts[n]); lean_[n*4]=float(v.x); lean_[n*4+1]=float(v.y); lean_[n*4+2]=float(v.z); }
        dev.updateTexture(patches_,0,1+p.trodden,Meadow::kTufts,1,lean_.data(),Meadow::kTufts*16); return p.trodden+1;
    }
    void leave(Patch& p) { if (p.trodden>=0) rowsTaken_[std::size_t(p.trodden)]=false; p.trodden=-1; }
    void draw(gfx::Device& dev, const Frame& f, bool cast) {
        struct { float turn[3][4], misc[4], eye[4], wind[4], clip[16], piece[4], lamp[4]; } u{}; if (town_.glow) { town_.glow(u.lamp); for (int i=0;i<3;++i) u.lamp[i]/=Paving::kStep; } std::memcpy(u.clip,f.sunClip.m,sizeof u.clip); for (int i=0;i<3;++i) { u.turn[i][0]=float(f.turn[i].x); u.turn[i][1]=float(f.turn[i].y); u.turn[i][2]=float(f.turn[i].z); }
        dev.setPipeline(cast ? castPipe_ : wholePipe_); if (!cast) sunFrame_(); air_.bind(dev,5);   // the shadow shares the vertex shader, block U2 with it
        dev.setTexture(1,tufts_); dev.setTexture(2,patches_); dev.setTexture(3,list_); dev.setTexture(4,pieces_); dev.setVertexBuffer(vb_); dev.setIndexBuffer(ib_);
        u.misc[1]=float(1/f.unit); u.misc[2]=far_; u.wind[0]=float(std::fmod(f.seconds,3600.)); u.wind[1]=float(kSway*breeze); u.wind[2]=cast ? 0 : here_; const Vec up=normalize(f.eye); u.eye[0]=float(dot(f.turn[0],up)); u.eye[1]=float(dot(f.turn[1],up)); u.eye[2]=float(dot(f.turn[2],up));
        if (cast && f.column.pages) {
            std::size_t at=0; dev.setTexture(3,keptList_); u.wind[1]=0;      // a kept piece is a still one
            for (std::size_t i=0;i<keep_.size();++i) { const auto n=keep_[i].size(); if (n) { const Model& m=models_[i/2]; const int l=i%2 ? 3 : 1; u.misc[0]=float(at); u.misc[3]=m.top; dev.setUniforms(0,&u,sizeof u); dev.drawIndexed(m.count[l],m.first[l],0,std::uint32_t(n)); } at+=n; }
            return;
        }
        if (const int k=f.column.level; cast && f.column.half<1e299 && !f.column.lamp && (mapped_>>k&1)) {
            std::size_t at=maps_[k].from;
            for (std::size_t i=0;i<maps_[k].lists.size();++i) { const auto n=maps_[k].lists[i].size(); if (n) { const Model& m=models_[i/2]; const int l=i%2 ? 3 : 1; u.misc[0]=float(at); u.misc[3]=m.top; dev.setUniforms(0,&u,sizeof u); dev.drawIndexed(m.count[l],m.first[l],0,std::uint32_t(n)); } at+=n; }
            return;
        }
        std::size_t at=0; const std::size_t far=models_.size()*kLevels, whole=far+models_.size(); bool cuts=false;      // up to far: tufts drawn whole, up to whole: those at the feet, that turn into single blades
        for (std::size_t i=0;i<whole;++i) { const auto n=lists_[i].size(); const int rough=i<far ? int(i%kLevels) : 0; if (n && (!cast || rough<3)) { const Model& m=models_[i<far ? i/kLevels : i-far]; if (const bool cut=i>=far || m.kind>=4;!cast && cut!=cuts) { dev.setPipeline(cut ? pipe_ : wholePipe_); cuts=cut; } const int l=cast ? rough ? 3 : 1 : m.kind>=4 && rough ? 3 : rough;      // a fern is all its leaflets or whole fronds with a comb
                u.misc[0]=float(at); u.misc[3]=m.top; dev.setUniforms(0,&u,sizeof u); dev.drawIndexed(m.count[l],m.first[l],0,std::uint32_t(n)); } at+=n; }
        if (cast) return;
        bool set=false;
        for (std::size_t i=whole;i<lists_.size();++i) { const auto n=lists_[i].size(); const std::size_t k=i-whole; const Model& m=models_[k/2]; const bool fine=k%2==0;
            if (n) for (const bool seeds:{false,true}) { const int count=seeds ? m.seeds : m.strips; if (!count) continue; if (!set) { dev.setPipeline(closePipe_); set=true; }
                const Piece& g=grids_[(seeds ? 2 : 0)+(fine ? 0 : 1)]; u.misc[0]=float(at); u.misc[3]=m.top; u.piece[0]=float(seeds ? m.seedAt : m.stripAt); u.piece[1]=float(count); u.piece[2]=seeds; u.piece[3]=float(m.kind); dev.setUniforms(0,&u,sizeof u); dev.setVertexBuffer(g.vertices); dev.setIndexBuffer(g.indices); dev.drawIndexed(g.count,0,0,std::uint32_t(n*std::size_t(count))); }
            at+=n; }
    }
public:
    double ready() const override { double near=0, all=0; for (const auto& w:missing_) near+=w.weight; all=near+double(map_.size())*.1; return missing_.empty() ? 1 : std::clamp(1-near/std::max(all,1e-6),0.,.99); }
    int body() const { return body_; }
    std::size_t tufts() const { return drawn_; }
    void shutdown(gfx::Device& dev) override {
        for (auto& g:grids_) { dev.destroyBuffer(g.vertices); dev.destroyBuffer(g.indices); } grids_.clear(); if (closePipe_.valid()) dev.destroyPipeline(closePipe_); if (closeShader_.valid()) dev.destroyShader(closeShader_); closePipe_={}; closeShader_={};
        for (auto* t:{&tufts_,&patches_,&list_,&pieces_,&keptList_}) if (t->valid()) { dev.destroyTexture(*t); *t={}; } for (auto* b:{&vb_,&ib_}) if (b->valid()) { dev.destroyBuffer(*b); *b={}; }
        if (pipe_.valid()) dev.destroyPipeline(pipe_); if (shader_.valid()) dev.destroyShader(shader_); pipe_={}; shader_={}; if (wholePipe_.valid()) dev.destroyPipeline(wholePipe_); if (wholeShader_.valid()) dev.destroyShader(wholeShader_); wholePipe_={}; wholeShader_={}; if (castPipe_.valid()) dev.destroyPipeline(castPipe_); if (castShader_.valid()) dev.destroyShader(castShader_); castPipe_={}; castShader_={}; map_.clear(); models_.clear();
    }
private:
    struct Map { std::vector<std::vector<float>> lists; std::size_t from=0; }; Map maps_[4]; unsigned mapped_=0;       // tufts by map of the sun, model and detail
    std::vector<const Patch*> casters_; std::vector<std::vector<float>> keep_; std::size_t kept_=0; std::uint64_t keptIs_=0; Vec keptEye_; gfx::TextureHandle keptList_;      // keepers()
    static constexpr int kPatches=512, kRow=256, kList=256, kKept=128, kTrodden=32; static constexpr double kSway=.05;
    std::array<bool,kTrodden> rowsTaken_{}; std::vector<float> lean_;      // rows of the texture of patches in use; one of them
    struct Beside { Vec at; float in[3], size, turn; int model; Vec press; };      // a tuft within arm's reach: in the body's axes, and from the middle of its tile
    static constexpr int kLevels=6;
    struct Model { std::uint32_t kind=0; float top=1; std::uint32_t first[kLevels]{}, count[kLevels]{}; int strips=0, seeds=0, stripAt=0, seedAt=0, ballAt=0; };
    struct Piece { gfx::BufferHandle vertices, indices; std::uint32_t count=0; };
    struct Patch { int trodden=-1; double felt=-1; bool old=false; planet::Tile tile; Vec middle; int row=-1, low=0, depth=-1; double seen=0; std::vector<Tuft> tufts, wild; std::vector<std::uint16_t> order; std::vector<std::uint8_t> model; double reach=0; int wildLow=0; unsigned town=0; };      // wild: as the worker sent them, before a town took its part; order: of tufts by rank, those that stay longest first; model: which each of them is; reach: of them from the middle
    static std::uint64_t key(const planet::Tile& t) { return std::uint64_t(t.face)<<56|std::uint64_t(std::uint32_t(t.x))<<28|std::uint32_t(t.y); }
    float keep(float d) const { const float one=1/far_, a=1-.62f*std::clamp((d-14)*one*(1/.45f),0.f,1.f), e=std::clamp((far_-d)*one*(1/.35f),0.f,1.f); return a*e; }
    int pick(int kind, float turn) const { int n=0; for (const auto& m:models_) n+=int(m.kind)==kind; if (!n) return 0; int k=int(turn*97)%n; for (std::size_t i=0;i<models_.size();++i) if (int(models_[i].kind)==kind && !k--) return int(i); return 0; }
    /// Levels between those of the file and beyond them: of a level every step-th ribbon, as much wider. A ribbon is pairs of corners and a tip.
    struct Mesh { std::vector<std::uint8_t> corners; std::vector<std::uint16_t> index; };
    static Mesh thin(const Mesh& m, std::size_t step) {
        Mesh out; std::size_t ribbon=0;
        for (std::size_t i=0;i<m.index.size();++ribbon) {
            const std::size_t from=i, base=m.index[i]; std::size_t last=base; do { for (int k=0;k<3;++k) last=std::max(last,std::size_t(m.index[i+std::size_t(k)])); i+=3; } while (i<m.index.size() && m.index[i]<=last);
            if (ribbon%step) continue; const std::size_t to=out.corners.size()/20; out.corners.insert(out.corners.end(),m.corners.begin()+std::ptrdiff_t(base*20),m.corners.begin()+std::ptrdiff_t((last+1)*20));
            for (std::size_t k=0;k+1<last+1-base;k+=2) { float at[2][3]; auto* const p=out.corners.data()+(to+k)*20; std::memcpy(at[0],p,12); std::memcpy(at[1],p+20,12); for (int a=0;a<3;++a) { const float mid=(at[0][a]+at[1][a])*.5f, half=(at[1][a]-at[0][a])*.5f*float(step); at[0][a]=mid-half; at[1][a]=mid+half; } std::memcpy(p,at[0],12); std::memcpy(p+20,at[1],12); }
            for (std::size_t k=from;k<i;++k) out.index.push_back(std::uint16_t(m.index[k]-base+to));
        }
        return out;
    }
    void drop() { auto old=map_.end(); for (auto i=map_.begin();i!=map_.end();++i) if (i->second.row>=0 && i->second.seen<now_-1 && (old==map_.end() || i->second.seen<old->second.seen)) old=i; if (old!=map_.end()) { free_.push_back(old->second.row); leave(old->second); map_.erase(old); } }
    double last_=0;          // seconds: when the eye was last down here
    void clear() { for (auto& [k,p]:map_) if (p.row>=0) free_.push_back(p.row); map_.clear(); rowsTaken_.fill(false); drawn_=0; }

    // A tuft: where it stands, how it leans in the wind, its colour and the light at its foot.
    static constexpr const char* kCommon=R"(
layout(std140) uniform U0 { vec4 t_turn[3]; vec4 t_misc; vec4 t_up; vec4 t_wind; mat4 t_clip; vec4 t_piece; vec4 t_lamp; };
uniform highp sampler2D tex1; uniform highp sampler2D tex2; uniform highp sampler2D tex3; uniform highp sampler2D tex4;
struct Stand { vec3 root,X,Z,e,n,up,at,press; float d,size,rank,turn,dry,near,mown,lamp; vec3 ground; };
Stand stand(int i){ int id=int(texelFetch(tex3,ivec2((i/4)%256,i/1024),0)[i%4]+0.5), row=id/576, k=(id%576)*2; Stand s;
  vec4 at=texelFetch(tex1,ivec2(k,row),0), more=texelFetch(tex1,ivec2(k+1,row),0); vec4 o4=texelFetch(tex2,ivec2(row,0),0); vec3 o=o4.xyz; s.at=at.xyz; s.press=vec3(0.0); if(o4.w>0.5){ vec3 w=texelFetch(tex2,ivec2(id%576,int(o4.w+0.5)),0).xyz; s.press=vec3(dot(t_turn[0].xyz,w),dot(t_turn[1].xyz,w),dot(t_turn[2].xyz,w)); } s.turn=more.x; s.rank=more.y; s.lamp=max(floor(more.z*0.5),0.0); more.z-=2.0*s.lamp; s.mown=step(at.w,0.0); s.dry=more.z<-1.0?more.z+2.0:more.z;
  s.root=o+vec3(dot(t_turn[0].xyz,at.xyz),dot(t_turn[1].xyz,at.xyz),dot(t_turn[2].xyz,at.xyz))*t_misc.y; float d=length(s.root)/t_misc.y; s.d=d;
  vec3 up=t_up.xyz; s.up=up; s.e=normalize(cross(abs(up.z)<0.9?vec3(0,0,1):vec3(1,0,0),up)); s.n=cross(up,s.e); float c=cos(more.x), n=sin(more.x); s.X=s.e*c+s.n*n; s.Z=s.n*c-s.e*n;
  // Tufts that are about to thin out sink first, so none of them blinks.
  float far=t_misc.z, keep=(1.0-0.62*clamp((d-14.0)/(far*0.45),0.0,1.0))*clamp((far-d)/(far*0.35),0.0,1.0); s.size=abs(at.w)*smoothstep(0.0,0.12,keep-more.y+0.001)*(1.0+0.35*clamp((d-14.0)/(far*0.45),0.0,1.0));
  s.size*=1.0-0.92*smoothstep(0.10,0.55,aSeason.x+0.18*(fract(more.x*5.0)-0.5));       // under the snow; the tallest go last
  s.dry=mix(s.dry,1.0,max(aSeason.y,0.0)*(s.mown>0.5?0.55:0.9)); s.dry*=1.0-0.7*max(-aSeason.y,0.0);
  s.near=t_wind.z>0.0?clamp((t_wind.z-d)/(t_wind.z*0.25),0.0,1.0):0.0;       // 1: blade by blade
  s.ground=vec3(floor(more.w/65536.0),mod(floor(more.w/256.0),256.0),mod(more.w,256.0))/255.0; s.ground*=s.ground; return s; }
vec3 place(Stand s,vec3 p,float sway,inout vec3 turn){ float tall=clamp(p.y/t_misc.w,0.0,1.0); p*=s.size*vec3(1.0,mix(1.0,0.34,s.mown),1.0); float w=t_wind.x, gust=sin(w*1.7+s.turn*3.0)*0.5+sin(w*0.6+dot(s.at,vec3(0.31,0.17,0.23)))*0.9;
  vec3 q=s.X*p.x+s.Z*p.z+s.up*(p.y-0.012); q+=(s.e*0.8+s.n*0.6)*(gust*t_wind.y*tall*tall*s.size*t_misc.w*2.0*sway)*(1.0-min(length(s.press),1.0)); q=trodden(q,s.up,s.press,s.size*t_misc.w*mix(1.0,0.34,s.mown),0.0,turn); return s.root+q*t_misc.y; }
vec3 tinted(Stand s,float dry){ bool petal=dry>0.98; dry=clamp(s.dry+(dry-0.5)*0.7,0.0,1.0); vec3 g=s.ground, own=(s.turn>48.0?mix(vec3(0.120,0.165,0.045),vec3(0.42,0.31,0.15),dry):s.turn>24.0?mix(vec3(0.082,0.106,0.040),vec3(0.34,0.24,0.10),dry):mix(vec3(0.150,0.225,0.060),vec3(0.60,0.475,0.255),dry))*(0.8+0.4*fract(s.turn*7.0)); if(s.turn>24.0&&s.turn<48.0) g*=0.62;      // a fern is darker than a meadow
  if(s.turn>60.0&&petal) return vec3(0.86,0.85,0.80); if(s.turn>48.0&&petal) return mix(vec3(0.115,0.055,0.025),vec3(0.20,0.13,0.085),fract(s.turn*3.7));      // the wool of cotton grass; cobs of cattail, plumes of reed
  if(s.turn>36.0&&petal){ float k=fract(s.turn*3.7); return mix(k<0.45?vec3(0.78,0.75,0.66):k<0.8?vec3(0.74,0.46,0.50):vec3(0.78,0.62,0.20),vec3(0.8),0.15*fract(s.turn*19.0)); }
  float lum=dot(g,vec3(0.3,0.6,0.1)); return mix(own,own*(g/max(lum,0.01))*0.55+g*0.9,0.45); }
out vec3 v_pos; out vec3 v_nrm; out vec3 v_col; out vec4 v_look; out vec3 v_haze; out vec3 v_left; out vec3 v_lamp; out vec3 v_comb; flat out vec3 v_sun; flat out vec3 v_sky; flat out vec3 v_soil; flat out vec2 v_metre;
void lit(Stand s){ v_metre=vec2(1.0/t_misc.y,s.near); v_soil=s.ground; v_lamp=t_lamp.rgb*s.lamp*(1.0+0.7*s.mown); if(aLife.x>0.0){ float a=fract(s.turn*11.3); v_lamp=lifeTone(0.10+0.75*fract(s.turn*5.7))*(0.10+1.5*smoothstep(0.78,0.97,a))*(0.75+0.25*sin(aLife.z*(0.5+0.6*a)+s.turn*31.0))*lifeDark(dot(s.up,aTo.xyz)); }      // a mown blade is as light as the lawn it stands in
  vec3 h=v_pos/t_misc.y; float r=length(h+aEye.xyz), mu=dot(s.up,aTo.xyz); airThrough(normalize(s.root),s.d,v_haze,v_left); v_sun=airSunAt(max(r,aSize.x),mu)*0.31830989; v_sky=airSky(mu)*0.31830989; }
)";
    static constexpr const char* kVertex=R"(
layout(location=0) in vec3 a_pos; layout(location=1) in vec4 a_nrm; layout(location=2) in vec4 a_look;
void main(){
  Stand s=stand(int(t_misc.x+0.5)+gl_InstanceID); vec3 m=a_nrm.xyz*2.0-1.0; m=s.X*m.x+s.Z*m.z+s.up*m.y; v_pos=place(s,a_pos,a_look.z,m);
#ifdef GENESIS_CAST
  gl_Position=t_clip*vec4(v_pos,1.0); return;
#else
  v_nrm=m; v_look=vec4(mix(a_nrm.w,1.0,0.6*s.mown),a_look.x,a_look.w,clamp(s.d/30.0,0.0,1.0)); v_col=tinted(s,a_look.y); lit(s); v_comb=vec3(0.0); if(abs(a_look.w-0.5)<0.03){ v_comb=vec3(a_look.x*2.0-1.0,a_look.z,1.0); v_look.y=0.70+0.25*fract(s.turn*13.0); }      // a whole frond on one ribbon: the fragment cuts its leaflets
  gl_Position=s.near>=1.0?vec4(2.0,2.0,2.0,1.0):u_viewProj*vec4(place(v_pos),1.0);
#endif
}
)";
    // Light of a blade: the sun on it and through it, the sky, what the sunlit ground and the straw around throw back.
    static constexpr const char* kLight=R"(
in vec3 v_pos; in vec3 v_nrm; in vec3 v_col; in vec4 v_look; in vec3 v_haze; in vec3 v_left; in vec3 v_lamp; in vec3 v_comb; flat in vec3 v_sun; flat in vec3 v_sky; flat in vec3 v_soil; flat in vec2 v_metre;
layout(location=0) out vec4 o_color;
float grain(){ return fract(52.9829189*fract(dot(floor(gl_FragCoord.xy),vec2(.06711056,.00583715)))); }
// open: the sun over the tuft; it comes down between the blades, from one to the next, so the inside of a tuft is dim and warm and never black.
vec3 blade(vec3 base,vec3 N,vec3 V,float tall,float pass,float shade,float open){ vec3 L=aTo.xyz, up=vec3(0.0,1.0,0.0); float nl=dot(N,L), deep=mix(0.30,1.0,smoothstep(0.0,0.75,tall)), mu=max(L.y,0.0);
  float through=pass*(max(-nl,0.0)*0.62+0.10+0.35*pow(max(dot(-V,L),0.0),4.0)); vec3 glow=base*mix(vec3(1.25,1.12,0.62),vec3(1.0),smoothstep(0.9,1.4,base.r/max(base.g,1e-3)));
  vec3 round_=v_sun*mu*mix(v_soil,v_col,0.5)*(0.55-0.35*N.y)*mix(0.45*open,1.0,shade); vec3 among=v_sun*mu*open*(0.13+0.32*tall)*(0.8+0.2*N.y)*mix(vec3(1.0),vec3(1.15,1.15,0.7),0.6);
  vec3 c=base*(v_sun*shade*max(nl,0.0)*0.85*deep+v_sky*(0.45+0.55*tall)*(0.7+0.3*N.y)+among+round_*mix(0.6,1.0,tall))+glow*v_sun*shade*through*deep;
  c+=base*v_lamp*(0.45+0.55*tall)*deep; if(aLife.x>0.0) c+=v_lamp*(0.02+0.55*pow(tall,5.0));      // living light sits in the tips
  if(aTorch.x>0.0) c+=base*(torchLight(v_pos*v_metre.x,N)*0.7+torchLight(v_pos*v_metre.x,V)*0.25)*deep*torchShade(v_pos,up)+base*torchBack(v_pos*v_metre.x,N)*deep; return c; }
)";
    static constexpr const char* kFragment=R"(
void main(){
#ifndef WHOLE
  if(v_metre.y>0.0&&grain()<v_metre.y) discard;
  float gap=0.0; if(v_comb.z>0.5){ // leaflets lean to the tip; where they are finer than a pixel the frond is as much narrower
    float x=abs(v_comb.x), u=v_comb.y*13.0-x*0.9+step(0.0,v_comb.x)*0.5, fine=smoothstep(0.35,0.8,fwidth(v_comb.y)*13.0), saw=abs(fract(u)-0.5)*2.0; gap=mix(smoothstep(0.25,0.85,saw),0.5,fine);
    if(x>0.10&&(fine<0.5?saw>1.0-0.55*smoothstep(0.05,0.35,x)-0.25*x:x>0.66)) discard; }
#endif
  vec3 V=-normalize(v_pos), L=aTo.xyz, up=vec3(0.0,1.0,0.0), N=normalize(v_nrm); if(dot(N,V)<0.0) N=-N; N=normalize(mix(N,up,(0.35+0.35*v_look.w)*smoothstep(0.02,0.2,v_look.w)+.12));
  float shade=sunShade(v_pos,up), open=v_look.w<0.6?max(shade,sunShade(v_pos+L/v_metre.x,up)):shade, tall=v_look.x; vec3 H=normalize(V+L), base=v_col*(0.55+0.6*v_look.y);
#ifndef WHOLE
  base*=1.0-0.45*gap;
#endif
 
  if(aWet.x+aWet.w>0.0) base=dewed(base);
  vec3 c=blade(base,N,V,tall,v_look.z,shade,open)+v_sun*shade*(0.05+0.09*aWet.x)*pow(max(dot(N,H),0.0),18.0)*tall;
  o_color=vec4(rtsEncodeScene(c*v_left+v_haze),1.0); }
)";
    // ---- blade by blade
    static constexpr const char* kCloseVs=R"(
layout(location=0) in vec2 a_at; out vec4 v_skin; flat out vec4 v_own;
vec4 node(int k){ return texelFetch(tex4,ivec2(k%512,k/512),0); }
vec4 along(vec4 a,vec4 b,vec4 c,vec4 d,float f){ return b+0.5*f*(c-a+f*(2.0*a-5.0*b+4.0*c-d+f*(3.0*(b-c)+d-a))); }
vec4 slope(vec4 a,vec4 b,vec4 c,vec4 d,float f){ return 0.5*(c-a+f*(2.0*(2.0*a-5.0*b+4.0*c-d)+f*3.0*(3.0*(b-c)+d-a))); }
void main(){
  int n=int(t_piece.y+0.5), i=gl_InstanceID/n, k=gl_InstanceID%n; Stand s=stand(int(t_misc.x+0.5)+i); float t=a_at.x, x=a_at.y, dry, sway=1.0; vec3 p, N, D;
  if(t_piece.z>0.5){ // a spikelet: two husks round a grain, drawn out into an awn
    int b=int(t_piece.x+0.5)+k*2; vec4 A=node(b), B=node(b+1); vec3 d=B.xyz-A.xyz; float l=length(d); d/=max(l,1e-6); vec3 u=normalize(cross(d,abs(d.y)<0.9?vec3(0,1,0):vec3(1,0,0))), v=cross(d,u); float own=floor(B.w/256.0)/255.0, w=x*3.14159265+own*6.28;
    float f=t*1.35, r=A.w*0.62*(f<1.0?pow(sin(3.14159*pow(clamp(f*0.96+0.02,0.0,1.0),0.72)),0.7):0.0)+0.00004; vec3 o=u*cos(w)+v*sin(w)*0.6; p=A.xyz+d*l*f+o*r; N=normalize(u*cos(w)*0.6+v*sin(w)); D=d; dry=mod(B.w,256.0)/255.0; v_skin=vec4(x*A.w*1500.0,f*l*1000.0,f,A.w*1000.0); v_own=vec4(own,3.0,0.0,l*1000.0);
  } else {
    int b=int(t_piece.x+0.5)+k*14; float y=t*6.0; int j=min(int(y),5); float f=y-float(j); ivec4 q=ivec4(max(j-1,0),j,j+1,min(j+2,6))*2+b; vec4 A=node(q.x), B=node(q.y), C=node(q.z), E=node(q.w), P=along(A,B,C,E,f), M=slope(A,B,C,E,f), a=node(q.y+1), c=node(q.z+1);
    float what=floor(node(b+1).w/256.0), own=floor(node(b+3).w/256.0)/255.0, l=0.0; for(int g=0;g<6;g++) l+=distance(node(b+g*2).xyz,node(b+g*2+2).xyz);
    vec3 up=normalize(mix(a.xyz,c.xyz,f)); D=normalize(M.xyz+up*1e-6); vec3 W=normalize(cross(D,up)); up=cross(W,D); float h=max(P.w,0.00002); dry=mix(mod(a.w,256.0),mod(c.w,256.0),f)/255.0;
    if(what>0.5&&what<1.5){ float w=x*3.14159265, z=t*l*1000.0, gap=78.0+34.0*own, ring=exp(-pow((fract(z/gap+own)-0.5)*gap/1.3,2.0)); h=(h*1.0+0.00016)*(1.0+0.42*ring); N=W*cos(w)+up*sin(w); p=P.xyz+N*h; v_skin=vec4(x*h*3141.6,z,t,h*1000.0); }
    else { // a groove along the middle, edges that roll in as it dries, a little life in the margin
      float roll=(0.42+0.75*dry)*(0.6+0.8*own), e=x*roll*1.5; vec3 o=W*(sin(e)/max(roll*1.5,1e-3))+up*((1.0-cos(e))/max(roll*1.5,1e-3)); float wave=sin(t*l*1000.0*0.16+own*50.0)*0.10*x*x*step(0.5,abs(x)); p=P.xyz+(o+up*wave)*h; N=normalize(up*cos(e)-W*sin(e)); v_skin=vec4(x*h*1000.0,t*l*1000.0,t,h*1000.0); }
    v_own=vec4(own,what,node(b+4).w*1000.0,l*1000.0); sway=clamp(p.y/t_misc.w*1.4,0.0,1.0); }
  vec3 w=s.X*N.x+s.Z*N.z+s.up*N.y; v_pos=place(s,p,sway,w); v_nrm=w; v_look=vec4(clamp(p.y/t_misc.w,0.0,1.0),dry,s.dry,s.turn); v_col=tinted(s,dry); lit(s);
  gl_Position=s.near<=0.0?vec4(2.0,2.0,2.0,1.0):u_viewProj*vec4(place(v_pos),1.0);
}
)";
    static constexpr const char* kCloseFs=R"(
in vec4 v_skin; flat in vec4 v_own;
float seen(float size,float px){ return 1.0-smoothstep(0.14,0.42,px/size); }
void main(){ if(grain()>=v_metre.y) discard;
  vec3 V=-normalize(v_pos), L=aTo.xyz, up=vec3(0.0,1.0,0.0), G=normalize(v_nrm); bool under=dot(G,V)<0.0; if(under) G=-G; int s=int(v_own.x*255.0)*37+int(v_look.w*100.0);
  float xm=v_skin.x, ym=v_skin.y, h=v_skin.w, t=v_skin.z, px=max(length(fwidth(v_skin.xy)),1e-4), what=v_own.y, own=v_own.x, dry=v_look.y, place_=clamp(v_skin.x/max(v_skin.w,1e-5),-1.0,1.0), side=abs(place_), high=0.0, shade=0.6, pass=0.5, rough=0.5; vec2 lie=vec2(0.0); vec3 tone=vec3(1.0);      // millimetres; lie: the slope of the relief where it is known
  float dust=fuzz(vec2(xm*1.1,ym*0.09),s+30);
  if(what<0.5||(what>1.5&&what<2.5)){
    // Ribs with grooves between, the keel below, rows of long cells, hairs, teeth of silica along the edge.
    float count=clamp(floor(v_own.z*2.0/0.42),5.0,15.0), u=(place_*0.5+0.5)*count, wave=max(0.5-0.5*cos(6.2831853*u),1e-4), rib=pow(wave,0.7)*seen(0.4,px), keel=max(h*0.10,0.09), mid=exp(-xm*xm/(keel*keel)), row=floor(u*5.0), fibre, streak=fuzz(vec2(xm*2.2,ym*0.03),s+1)-0.5;
    vec3 f3=fuzzy(vec2(xm*26.0,ym*0.8),s)*seen(0.04,px), c3=fuzzy(vec2(u*15.0,ym*5.0+dice(ivec2(int(row),1),s)*7.0),s+2)*seen(0.05,px), h3=px<0.03?downy(vec2(xm,ym),vec2(0.17,0.85),0.014,0.34,px,s+3)*seen(0.05,px):vec3(0.0); fibre=f3.x-0.5*seen(0.04,px);
    float cells=c3.x-0.5*seen(0.05,px), hair=h3.x, turns=count*0.5/max(h,1e-3), ridge=(under?0.22:-0.16)*min(h/2.5,1.0), tooth=abs(fract(ym/0.38+own)-0.5)*2.0; if(side>1.0-0.035*tooth*seen(0.3,px)) discard;
    lie=vec2(0.075*seen(0.4,px)*0.7*pow(wave,-0.3)*3.14159265*sin(6.2831853*u)*turns-2.0*xm/(keel*keel)*mid*ridge,0.0)+0.018*f3.yz*vec2(26.0,0.8)+0.010*c3.yz*vec2(15.0*turns,5.0)+0.013*h3.yz; shade=0.50+0.15*rib+0.10*mid+0.20*streak+0.13*fibre+0.10*cells+0.14*hair; pass=0.72-0.26*rib-0.34*mid+0.18*streak;
    float brown=smoothstep(0.62,0.9,fuzz(vec2(xm*1.4,ym*0.05),s+4)*0.7+0.3*fuzz(vec2(xm*4.0,ym*0.6),s+5)); tone=mix(vec3(1.0),vec3(0.62,0.50,0.38),brown*(0.25+0.75*dry)); tone=mix(tone,vec3(1.35,1.0,0.55),smoothstep(0.86,1.0,t)*(1.0-dry)*0.8); tone*=mix(vec3(1.0),vec3(1.20,1.03,0.74),smoothstep(0.10,0.0,t)); rough=0.44+0.24*dry;
    if(what>1.5){ tone*=mix(vec3(0.62,0.58,0.54),vec3(0.95,0.93,0.88),own); pass*=0.4; rough=0.85; }
    if(under) { shade*=1.06; rough+=0.12; }
  } else if(what<1.5){
    // A stem: nodes, above each the sheath of a leaf that wraps it, open along one side.
    float gap=78.0+34.0*own, z=fract(ym/gap+own)-0.5, ring=exp(-pow(z*gap/1.1,2.0)), sheath=step(0.0,z)*step(z,0.27+0.1*own), lip=exp(-pow((z-0.27-0.1*own)*gap/0.5,2.0)), rib=(0.5-0.5*cos(xm*(sheath>0.5?17.0:9.0)))*seen(0.4,px), fibre=(fuzz(vec3(xm*20.0,ym*0.5,1.0),s)-0.5)*seen(0.05,px), slit=smoothstep(0.10,0.0,abs(xm-h*0.4))*sheath*seen(0.15,px);
    high=0.05*rib+0.02*fibre+0.12*sheath+0.10*lip-0.12*slit; shade=0.60+0.07*rib+0.16*fibre-0.26*ring+0.07*sheath-0.25*slit+0.10*lip; pass=0.10; tone=mix(vec3(1.0),vec3(0.75,0.50,0.40),ring*0.8)*mix(vec3(1.0),vec3(0.90,1.0,0.88),sheath); rough=mix(0.34,0.55,sheath);
  } else {
    // A husk: nerves to the point, a thin papery edge, short bristles; past it the awn.
    float w=v_skin.w, nerve=pow(0.5+0.5*cos(xm/max(w,0.05)*21.0),4.0)*seen(w*0.2,px), edge=smoothstep(0.35,0.5,abs(fract(xm/max(w*1.5,0.05)*0.5+0.25)-0.5)), awn=step(0.99,t), skin;
    vec3 b3=px<0.04?downy(vec2(xm,ym),vec2(0.16,0.70),0.016,0.55,px,s+6)*seen(0.06,px):vec3(0.0), k3=fuzzy(vec2(xm*22.0,ym*6.0),s+7)*seen(0.05,px); float brist=b3.x; skin=k3.x-0.5*seen(0.05,px); lie=0.014*b3.yz+0.015*k3.yz*vec2(22.0,6.0);
    high=0.05*nerve-0.08*edge; shade=0.52+0.16*nerve+0.10*brist+0.14*skin+0.12*edge-0.16*smoothstep(0.55,0.95,t)*(1.0-awn); pass=0.32+0.35*edge; tone=mix(vec3(1.0,0.96,0.88),vec3(0.86,0.62,0.48),smoothstep(0.5,1.0,t)*(1.0-awn)*fract(own*13.0)); rough=0.6;
  }
  float on=0.0, rime=0.0; if(aWet.x+aWet.w>0.0){ vec3 w=drops(v_skin.xy,px,s+40); on=w.x; lie=mix(lie,vec2(0.0),on)+w.yz; high*=1.0-0.8*on; rime=aWet.w*(0.35+0.65*smoothstep(0.25,0.7,fuzz(v_skin.xy*vec2(24.0,13.0),s+41)+0.5*smoothstep(0.6,1.0,side))); shade*=1.0-0.12*on; rough=mix(mix(rough,0.17,on),0.8,rime); }      // drops, white frost: Layer.h
  vec3 dx=dFdx(v_pos), dy=dFdy(v_pos), r1=cross(dy,G), r2=cross(G,dx); float det=dot(dx,r1), k=0.001/v_metre.x; vec2 rise=vec2(dFdx(high)+dot(lie,dFdx(v_skin.xy)),dFdy(high)+dot(lie,dFdy(v_skin.xy))); vec3 g=sign(det)*(rise.x*r1+rise.y*r2)*k; float lim=2.0*abs(det)/max(length(g),1e-20); vec3 N=normalize(abs(det)*G-g*min(lim,1.0));
  float shadow=sunShade(v_pos,up), open=max(shadow,sunShade(v_pos+L/v_metre.x,up)), tall=v_look.x, nl=max(dot(N,L),0.0); vec3 base=v_col*tone*(0.30+1.15*shade)*(0.86+0.28*own); base=mix(base,v_soil*1.15,(0.10+0.30*smoothstep(0.12,0.0,tall))*smoothstep(0.25,0.85,dust)); if(on+rime>0.0) base=mix(base*(1.0+on*(1.2*max(-dot(N-G,L),0.0)-0.12)),vec3(0.74,0.78,0.82),rime*0.75);
  vec3 c=blade(base,N,V,tall,pass,shadow,open), H=normalize(V+L); float a=rough*rough, nh=max(dot(N,H),0.0), q=nh*nh*(a*a-1.0)+1.0, f=0.04+0.96*pow(1.0-max(dot(V,H),0.0),5.0);
  c+=v_sun*shadow*a*a/(q*q)*f*nl*0.25/max(nl*max(dot(N,V),0.0)*0.7+0.3,0.1)*mix(0.35,1.0,tall)+v_sky*0.03*(1.0-rough)*pow(1.0-max(dot(N,V),0.0),4.0)*tall;
  o_color=vec4(rtsEncodeScene(c*v_left+v_haze),1.0); }
)";
    Paving town_; std::vector<Vec> lampsAt_; double bodyRadius_=0;
    std::function<int(int,Vec,bool)> depth_; Air air_; std::function<void()> sunFrame_; std::string shade_, vs_, fs_, cast_; float share_=1, far_=85, near_=1.6f, thin_=1; double most_=1e9; bool rough_=false;
    std::vector<Model> models_; std::map<std::uint64_t,Patch> map_; std::vector<int> free_; std::vector<Want> missing_; std::vector<std::vector<float>> lists_; std::vector<float> rows_; int body_=-1; double now_=0; std::size_t drawn_=0;
    std::vector<Beside> beside_; std::vector<float> nodes_, balls_; Vec turn_[3];
    gfx::BufferHandle vb_, ib_; std::vector<Piece> grids_; float close_=1.4f, here_=1.4f; int tuftsClose_=40; std::string closeVs_, closeFs_, wholeFs_; gfx::ShaderHandle closeShader_; gfx::PipelineHandle closePipe_; gfx::TextureHandle tufts_, patches_, list_, pieces_; gfx::ShaderHandle shader_, wholeShader_, castShader_; gfx::PipelineHandle pipe_, wholePipe_, castPipe_;
};

} // namespace genesis::world
