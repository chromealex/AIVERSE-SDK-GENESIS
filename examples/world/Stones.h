#pragma once
// Stones on the ground of every body: planets, moons, asteroids, comet 67P. Twelve models of five levels from
// tools/blender/ground.py (examples/atlas/ground/stones.bin, unpacked) and a sixth, finer one (StoneMesh.h); where they lie is worked out by the workers of
// the page, examples/planet/Scree.h.
//
// The viewer calls models() once, light() every frame, stand() for a body whose ground is loaded, asks its workers for wants(), which
// answer with planet::Scree::grow(), and hands the bytes to give().
#include "../planet/Scree.h"
#include "StoneMesh.h"
#include "Air.h"
#include "Ground.h"
#include "Layer.h"
#include "Lying.h"
#include "Paving.h"
#include <algorithm>
#include <functional>
#include <cstring>
#include <map>
#include <memory>
#include <set>
#include <tuple>

namespace genesis::world {

struct StonesQuality {
    double reach=60;                            // how far stones are seen, in steps of their lattice
    int most=9000;                              // in one frame
    double lying=4.5;                           // metres: how far the stones of the pictures of the ground stand as bodies
    static StonesQuality phone() { return {30,3000,2.2}; }
};

class Stones final : public Layer {
public:
    explicit Stones(StonesQuality q={}) : quality_(q) {}
    const char* name() const override { return "stones"; }

    /// stones.bin after inflate. Without the models the layer draws nothing.
    bool models(gfx::Device& dev, const std::uint8_t* b, std::size_t size) {
        const auto u32=[&](std::size_t at) { std::uint32_t v=0; if (at+4<=size) std::memcpy(&v,b+at,4); return v; };
        if (size<8 || u32(0)!=kModels || u32(4)!=kStored) return false;
        std::vector<Point> points;
        std::vector<std::uint16_t> index;
        std::size_t at=8+8*kModels*kStored;
        for (int i=0;i<kModels*kStored;++i) {
            const std::size_t v=u32(8+std::size_t(i)*8), n=u32(12+std::size_t(i)*8), end=at+v*12+n*2;
            if (v>65535 || n>200000 || end>size) return false;
            StoneMesh m; m.index.resize(n); if (n) std::memcpy(m.index.data(),b+at+v*12,n*2);
            for (std::size_t k=0;k<v;++k) m.points.push_back(point(b+at+k*12));
            m.close();
            const auto add=[&](int part) {
                parts_[part]={std::uint32_t(index.size()),std::uint32_t(m.index.size()),std::uint32_t(points.size())};
                points.insert(points.end(),m.points.begin(),m.points.end()); index.insert(index.end(),m.index.begin(),m.index.end());
            };
            const int model=i/kStored, level=i%kStored; add(model*kLevels+level);
            if (level==kStored-1) {
                Shape& q=shapes_[model]; q.at.clear(); q.index=m.index; q.wide=q.high=0; for (const auto& p : m.points) { q.at.push_back({p.at[0],p.at[1],p.at[2]}); q.wide=std::max(q.wide,std::hypot(double(p.at[0]),double(p.at[2]))); q.high=std::max(q.high,double(p.at[1])); }
                m.finer(std::uint32_t(model)); add(model*kLevels+kStored);
            }
            at=(end+3)&~std::size_t(3);
        }
        if (points_.valid()) dev.destroyBuffer(points_);
        if (index_.valid()) dev.destroyBuffer(index_);
        gfx::BufferDesc d; d.size=points.size()*sizeof(Point); d.data=points.data(); d.label="stones"; points_=dev.createBuffer(d);
        d.type=gfx::BufferType::Index; d.size=index.size()*2; d.data=index.data(); index_=dev.createBuffer(d);
        return points_.valid() && index_.valid();
    }
    /// A body has a ground to lie on, or no longer has.
    /// `middle`: of a body that hangs over itself, where a tile lies (Ground::middle); for others it is empty.
    std::function<Vec(int, const planet::Tile&)> middle; std::function<bool(int)> folded;
    void stand(int body, bool on) { if (on) grounds_.insert(body); else grounds_.erase(body); }

    /// Of the ground as it stands in the picture: its height over the radius, false where none is drawn or nobody can tell.
    std::function<bool(int, Vec, double, double&)> shown;
    /// The ground of a body has other heights now, all of it or under one tile. The stones there stay until new ones come, as long as they still lie on it.
    void again(int body, const planet::Tile* t) override {
        for (auto i=beds_.lower_bound({body,0,0,0,0});i!=beds_.end() && std::get<0>(i->first)==body;++i) if (!t || i->first==key(body,*t)) i->second.old=true;
    }

    void again(int body, planet::Vec dir, double R, double metres) { for (auto i=beds_.lower_bound({body,0,0,0,0});i!=beds_.end() && std::get<0>(i->first)==body;++i) { const planet::Tile t{std::get<1>(i->first),std::get<2>(i->first),std::get<3>(i->first),std::get<4>(i->first)}; if (t.side(R)<16 && planet::length(t.at(.5,.5)-dir)*R<metres+t.side(R)*.8) i->second.old=true; } }
    /// The stones of the ground's own pictures (Lying.h): their file, and what the pictures of a body show, empty as long as nobody knows. lean: as Macro::glsl().
    bool lying(const std::uint8_t* p, std::size_t size) { return laid_.file(p,size); }
    std::function<std::vector<Lying::Kind>(int)> pictures; bool lean=false;

    /// Tiles the last frame missed, all of them every time: who asks knows what is on its way and how many fit.
    void wants(std::vector<Want>& out) override { out.insert(out.end(),wants_.begin(),wants_.end()); }
    int ahead(gfx::Device&, const Frame& f, std::vector<Want>& out) override {
        if (!points_.valid() || !grounds_.contains(f.body) || f.altitude>quality_.reach*planet::Scree::kLargest || f.altitude<-1 || (folded && folded(f.body))) return 0;
        const double foot=planet::length(f.eye)-f.altitude; const int first=planet::Scree::first(f.radius), last=planet::Scree::last(f.radius); int all=0;
        const auto look=[&](auto&& self, const planet::Tile& t) -> void {
            const double side=t.side(f.radius), cell=side/planet::Scree::kSide, half=side*.75, d=planet::length(t.at(.5,.5)*foot-f.eye);
            if (d-half-half*.5>quality_.reach*std::min(cell,planet::Scree::kLargest)) return;
            if (t.level>=first && f.needed(t.at(.5,.5)*foot,half)>0) {
                ++all; const auto i=beds_.find(key(f.body,t)); if (i!=beds_.end()) i->second.seen=f.seconds;
                if (i==beds_.end() || !i->second.ready) out.push_back({f.body,t,cell/std::max(d-half,cell)});
            }
            if (t.level<last) for (int k=0;k<4;++k) self(self,{t.face,t.level+1,2*t.x+(k&1),2*t.y+(k>>1)});
        };
        for (int face=0;face<6;++face) look(look,{face,0,0,0}); return all;
    }
    /// A check: how far the stones that were set on the drawn ground stand from it at most, m.
    double hangs(int body, double radius) const {
        double most=0; for (const auto& [id,b]:beds_) if (std::get<0>(id)==body && !b.off) for (std::size_t k=0;k<b.felt.size();++k) {
            const auto& s=b.stones[k]; const auto& e=b.felt[k]; if (e.last!=now_ || std::abs(int(s.under))>=127) continue; const double w[4]{s.turn[0]/32767.,s.turn[1]/32767.,s.turn[2]/32767.,s.turn[3]/32767.}, l=planet::length(b.middle);
            const Vec y{2*(w[0]*w[1]-w[2]*w[3]),1-2*(w[0]*w[0]+w[2]*w[2]),2*(w[1]*w[2]+w[0]*w[3])}, at=b.middle*(1+e.fall/l)+Vec{s.at[0],s.at[1],s.at[2]}+y*(s.size*(s.deep/200.+planet::Stone::footing(s.under))); const double r=planet::length(at); double h=0;
            if (shown(body,at*(1/r),radius,h)) most=std::max(most,std::fabs(radius+h-r));
        }
        return most;
    }
    void give(int body, const planet::Tile& tile, Vec middle, const planet::Stone* s, std::size_t n) {
        Bed& b=beds_[key(body,tile)]; const bool again=b.ready; if (again) gone(body,b,tile);      // who lay there already does not come out of the ground once more
        b.middle=middle; b.town=0; b.lamp.clear(); b.stones.assign(s,s+n); b.widest=0; for (const auto& q:b.stones) b.widest=std::max(b.widest,double(q.size)); b.felt.clear(); b.ground.clear(); b.ready=true; b.old=b.off=false; b.looked=-1; b.seen=now_; b.again=again; if (!again) b.born=now_;
    }
    /// The same from the bytes of a worker, Scree::grow().
    void give(gfx::Device&, int body, const planet::Tile& tile, const std::uint8_t* bytes, std::size_t size) override {
        Vec m; if (size<24) return;
        if (tile.level>=0 && size>24 && (size-24)%sizeof(planet::Stone)!=0) {     // the ground alone, for the stones of its pictures
            std::memcpy(&m,bytes,24); auto& b=beds_[key(body,tile)]; const auto was=std::move(b.stones); const Vec at=b.middle; const bool there=b.ready; give(body,tile,m,nullptr,0); if (there) { b.stones=was; b.middle=at; } b.next=m; b.ground.assign(bytes+24,bytes+size); return;
        }
        if ((size-24)%sizeof(planet::Stone)) return;
        std::vector<planet::Stone> s((size-24)/sizeof(planet::Stone));
        std::memcpy(&m,bytes,24);
        if (!s.empty()) std::memcpy(s.data(),bytes+24,size-24);
        give(body,tile,m,s.data(),s.size());
    }
    /// Towns: no stone on a road, a lawn or among houses; lamps light the rest.
    void town(Paving p) { town_=std::move(p); }
    /// Everything at once and at full size, for stills.
    void instant(bool on) { instant_=on; }

    bool init(gfx::Device& dev) override {
        const std::string apart=Suns::many ? "#define SUNS_APART\n" : "", v=std::string(AIVERSE_GLSL_FRAME)+kBlock+kPlaceGlsl+apart+airGlsl(4)+kModel+kVertex, f=std::string(AIVERSE_GLSL_FRAME)+kBlock+apart+airGlsl(4)+pagedShadowGlsl()+sunsShade("s_sun.w")+kGrain+kFoot+kFragment;
        const std::string c=std::string("#define STONE_CAST\n")+kBlock+kModel+"void main() { vec3 n; vec4 s; vec3 p=stone(n,s); gl_Position=s_clip*vec4(p,1.0); }\n";
        gfx::ShaderDesc s; s.glslVertex=v.c_str(); s.glslFragment=f.c_str(); s.uniformSlots=kSunUniforms; s.textureSlots=kSunTextures; s.label="stones";
        shader_=dev.createShader(s);
        s.glslVertex=c.c_str(); s.glslFragment="void main() {}\n"; s.uniformSlots=1; s.textureSlots=2; s.label="stones, depth";
        depth_=dev.createShader(s);
        // The dark under a stone: the sky it hides from the ground round it. Without it a stone hangs in diffuse light.
        const std::string g=std::string(AIVERSE_GLSL_FRAME)+kBlock+kPlaceGlsl+airGlsl(4)+kModel+kUnder;
        s.glslVertex=g.c_str(); s.glslFragment=kUnderPaint; s.uniformSlots=3; s.textureSlots=7; s.label="stones, dark under them";
        dark_=dev.createShader(s);
        if (!shader_.valid() || !depth_.valid() || !dark_.valid()) return false;
        gfx::PipelineDesc p; p.shader=shader_; p.stride=sizeof(Point); p.indexType=gfx::IndexType::UInt16; p.label="stones";
        p.attrs[0]={0,gfx::VertexFormat::Float4,0}; p.attrs[1]={1,gfx::VertexFormat::UByte4N,16}; p.attrCount=2;
        p.blend=gfx::BlendMode::Alpha; pipe_=dev.createPipeline(p); p.blend=gfx::BlendMode::Opaque;
        const std::string bv=std::string(kBlock)+kPlaceGlsl+kModel+kBedVertex, bf=std::string(kBlock)+kGrain+kFoot+kBedFragment;
        s.glslVertex=bv.c_str(); s.glslFragment=bf.c_str(); s.uniformSlots=1; s.textureSlots=2; s.label="stones of the deep"; bed_=dev.createShader(s); if (!bed_.valid()) return false;
        { auto q=p; q.shader=bed_; q.colorFormat=gfx::PixelFormat::RGBA16F; q.colorAttachmentCount=2; q.additionalColorFormats[0]=gfx::PixelFormat::RGBA8; sheet_=dev.createPipeline(q); }
        auto q=p; q.shader=dark_; q.cull=gfx::CullMode::None; q.blend=gfx::BlendMode::Alpha; q.depthWrite=false; q.label="stones, dark under them";
        under_=dev.createPipeline(q);
        p.shader=depth_; p.depthOnly=true; p.cull=gfx::CullMode::None; p.depthBiasConstant=2; p.depthBiasSlope=2.5f;
        cast_=dev.createPipeline(p);
        static const Point corner[4]={{{-1,0,-1,1},{128,255,128,255}},{{1,0,-1,1},{128,255,128,255}},{{1,0,1,1},{128,255,128,255}},{{-1,0,1,1},{128,255,128,255}}};
        static const std::uint16_t order[6]={0,1,2,0,2,3};
        gfx::BufferDesc b; b.size=sizeof corner; b.data=corner; b.label="dark under a stone"; square_=dev.createBuffer(b);
        b.type=gfx::BufferType::Index; b.size=sizeof order; b.data=order; squares_=dev.createBuffer(b);
        return pipe_.valid() && cast_.valid() && under_.valid() && square_.valid() && squares_.valid() && sheet_.valid();
    }

    bool suns(gfx::Device& dev) override {
        dev.waitIdle(); for (auto* p:{&pipe_,&sheet_,&under_,&cast_}) { if (p->valid()) dev.destroyPipeline(*p); *p={}; } for (auto* s:{&shader_,&depth_,&dark_,&bed_}) { if (s->valid()) dev.destroyShader(*s); *s={}; }
        for (auto* b:{&square_,&squares_}) { if (b->valid()) dev.destroyBuffer(*b); *b={}; } return init(dev);
    }

    void sheet(gfx::Device& dev, const Frame& f, const aiverse::render::mat4& clip) override {
        if (over_<0) return;
        prepare(dev,f);                 // this pass comes first
        const auto i=views_.find(f.body); if (i==views_.end() || !i->second.drawn) return;
        Block u=i->second.block; std::memcpy(u.clip,clip.m,sizeof u.clip);
        const Vec rows[3]={{1,0,0},{0,1,0},{0,0,1}}; for (int k=0;k<3;++k) { const auto a=f.toSceneAxis(rows[k]); u.body[k][0]=a.x; u.body[k][1]=a.y; u.body[k][2]=a.z; u.body[k][3]=0; }
        dev.setPipeline(sheet_); draw(dev,i->second,u,false);
        ready_=f.seconds; readyBody_=f.body;
    }
    void prepare(gfx::Device& dev, const Frame& f) override {
        if (over_>=0 && ready_==f.seconds && readyBody_==f.body) return;
        if (f.seconds!=now_) { now_=f.seconds; wants_.clear(); wanted_=have_=0; trim(); left_=instant_ ? 1<<20 : 24; feels_=12; sinks_=120; changes_=town_.changes ? town_.changes() : 0; }
        auto& v=views_[f.body];
        v.drawn=v.hidden=0; v.close=1e300; v.eye=f.eye;
        if (!points_.valid() || !grounds_.contains(f.body) || f.altitude>quality_.reach*planet::Scree::kLargest || (f.altitude<-1 && over_<0)) return;
        const double over=over_>=0 ? over_ : f.altitude;
        for (auto& l : v.lists) l.clear();
        for (auto& l : v.beside) l.clear();
        v.beds.clear();
        const Lens lens=Lens::of(f);
        const double pixel=2*lens.wide[1]/f.height, foot=planet::length(f.eye)-over;
        const int first=planet::Scree::first(f.radius), last=planet::Scree::last(f.radius);
        beside(v,f,lens,pixel,over);      // before the others: they are what is nearest
        for (int face=0;face<6;++face) walk(v,f,lens,pixel,foot,first,last,{face,0,0,0});
        std::vector<Instance> all;
        for (int i=0;i<kModels*kLevels;++i) {
            v.first[i]=std::uint32_t(all.size());
            all.insert(all.end(),v.lists[i].begin(),v.lists[i].end());
            v.count[i]=std::uint32_t(v.lists[i].size());
            all.insert(all.end(),v.beside[i].begin(),v.beside[i].end()); v.cast[i]=v.count[i]+std::uint32_t(v.beside[i].size());
        }
        v.drawn=int(all.size());
        if (all.empty()) return;
        // One stream of vertices is all a pipeline has here, so what differs from stone to stone is read from a texture.
        const int rows=int((all.size()+kRow-1)/kRow);
        if (!v.sheet.valid() || v.rows<rows) {
            if (v.sheet.valid()) dev.destroyTexture(v.sheet);
            v.rows=rows*3/2+1;
            gfx::TextureDesc t; t.width=kRow*kTexels; t.height=v.rows; t.format=gfx::PixelFormat::RGBA32F; t.filter=gfx::Filter::Nearest; t.label="stones in sight";
            v.sheet=dev.createTexture(t);
        }
        all.resize(std::size_t(rows)*kRow);
        dev.updateTexture(v.sheet,0,0,kRow*kTexels,rows,all.data(),kRow*int(sizeof(Instance)));
        Block& u=v.block;
        u.sun[0]=f.sun.x; u.sun[1]=f.sun.y; u.sun[2]=f.sun.z; u.sun[3]=float(f.unit);
        if (town_.glow) { town_.glow(u.lamp); for (int i=0;i<3;++i) u.lamp[i]/=Paving::kStep; }
        u.view[0]=float(pixel); u.view[1]=float(f.radius);
    }
    double brush(int body, Vec eye, double) const override { const auto i=views_.find(body); return i==views_.end() || !i->second.drawn ? 1e300 : std::max(i->second.close-planet::length(eye-i->second.eye),0.); }
    /// By the very model that is drawn, turned and flattened as the shader does it.
    double solidHit(int body, Vec eye, Vec dir, double far) const override { const planet::Stone* s=nullptr; const Bed* b=nullptr; return strike(body,eye,dir,far,s,b); }
    double told(int body, Vec eye, Vec dir, double far, Told& out) const override {
        const planet::Stone* s=nullptr; const Bed* b=nullptr; const double t=strike(body,eye,dir,far,s,b); if (t<0) return t; const Shape& q=shapes_[s->kind%kModels]; const bool slab=s->kind>=planet::Scree::kFlat;
        const double tall=s->size*(.72+.55*s->chance[1]/256)*(slab ? .38 : 1)*q.high, wide=2*s->size*q.wide, sunk=s->size*s->deep/200.; out=Told("stone");
        out.number("wide",wide).number("high",tall).number("over",std::max(tall-sunk,0.)).number("sunk",std::min(sunk/std::max(tall,1e-6),1.)).number("volume",planet::kPi/6*wide*wide*tall).yes("slab",slab).number("green",s->green).number("sand",s->sand/255.).number("dark",s->dark);
        out.side(Outline::of(q.index.size(),[&](std::size_t i) { const Vec p=q.at[q.index[i]]; return std::array<double,2>{p.x*s->size,p.y*tall/std::max(q.high,1e-9)}; }),wide,tall); return t;
    }
    /// By the width of its model at its widest, and its top over the ground it is sunk into.
    void stands(int body, Vec at, double reach, double least, std::vector<Boulder>& out) const override {
        for (auto i=beds_.lower_bound({body,0,0,0,0});i!=beds_.end() && std::get<0>(i->first)==body;++i) {
            const Bed& b=i->second; if (!b.ready || b.off || b.widest*1.4<least) continue; const planet::Tile t{std::get<1>(i->first),std::get<2>(i->first),std::get<3>(i->first),std::get<4>(i->first)}; const double R=planet::length(at);
            if (planet::length(b.middle-at)>reach+t.side(R)*.8+b.widest*2) continue;
            for (std::size_t k=0;k<b.stones.size();++k) { const auto& s=b.stones[k]; if (s.size*1.4<least || (k<b.lamp.size() && b.lamp[k]==255)) continue; const Shape& q=shapes_[s.kind%kModels];
                const double tall=s.size*((.72+.55*s.chance[1]/256)*(s.kind>=planet::Scree::kFlat ? .38 : 1)*q.high-s.deep/200.), round=s.size*q.wide; if (tall<least) continue; const Vec p=b.middle+Vec{s.at[0],s.at[1],s.at[2]}; if (planet::length(p-at)<reach+round) out.push_back({p,round,tall}); } }
    }
    void submit(aiverse::render::Renderer3D& r, const Frame&) override { renderer_=&r; }
    /// The eye is so many metres over the bed of the sea, below zero: it is not under water. There the stones are part of the ground's
    /// sheet, and the layer of the deep lights them with its lamp. `dark`: with nothing but that lamp; while there is daylight they are drawn like
    /// the bed as well. In the sheet alone a stone is a window without water: the dimmed bed behind it came out pale, with an edge.
    void under(double overBed, bool dark=true) { over_=overBed; lampOnly_=dark; }
    /// The light the ground of this body stands in.
    void light(int body, const Air& air) { views_[body].air=air; }

    void shadow(gfx::Device& dev, const Frame& f) override {
        const auto i=views_.find(f.body);
        if (i==views_.end() || !i->second.drawn || f.column.texel>.3 || f.column.moving) return;
        Block u=i->second.block;
        std::memcpy(u.clip,f.sunClip.m,sizeof u.clip);
        dev.setPipeline(cast_);
        draw(dev,i->second,u,true);
    }
    /// Which stones stand depends on the eye, so a tile tells again after a part of the way over which its stones come out of the ground.
    void casts(const Frame& f, Casts& out) override {
        if (const auto i=views_.find(f.body); i!=views_.end() && i->second.drawn) for (const auto& b:i->second.beds) if (log_.tell(b.key,f.eye,b.step) || b.young) out.changed.push_back({b.at,b.radius});
        std::erase_if(gone_,[&](const auto& g) { if (g.first!=f.body) return false; out.changed.push_back(g.second); return true; });
        log_.sweep();
    }
    void opaque(gfx::Device& dev, const Frame& f) override {
        const auto i=views_.find(f.body);
        if (i==views_.end() || !i->second.drawn || (over_>=0 && lampOnly_) || !renderer_ || !i->second.air.sheets) return;
        // On the ground, before the stones: they cover what of it lies in front of them.
        View& v=i->second;
        dev.setPipeline(under_); bindSun(*renderer_); v.air.bind(dev,4);
        v.block.view[2]=0; dev.setTexture(1,v.sheet); dev.setUniforms(0,&v.block,sizeof v.block); dev.setIndexBuffer(squares_); dev.setVertexBuffer(square_,0);
        dev.drawIndexed(6,0,0,std::uint32_t(v.drawn));
        dev.setPipeline(pipe_); bindSun(*renderer_); i->second.air.bind(dev,4);
        draw(dev,i->second,i->second.block,false);
    }
    void heavy(std::vector<gfx::PipelineHandle>& to) const override { to.push_back(pipe_); }
    bool dress(gfx::Device& dev, const Frame& f, std::size_t) override {
        const auto i=views_.find(f.body); if (i==views_.end() || !renderer_ || !i->second.air.sheets) return false;
        dev.setPipeline(pipe_); bindSun(*renderer_); i->second.air.bind(dev,4); dev.setTexture(1,i->second.sheet); return true;
    }
    double ready() const override { return wanted_ ? double(have_)/wanted_ : 1; }
    int drawn(int body) const { const auto i=views_.find(body); return i==views_.end() ? 0 : i->second.drawn; }
    void shutdown(gfx::Device& dev) override {
        for (auto& [i,v] : views_) if (v.sheet.valid()) dev.destroyTexture(v.sheet);
        views_.clear(); beds_.clear();
        if (points_.valid()) dev.destroyBuffer(points_);
        if (index_.valid()) dev.destroyBuffer(index_);
        for (auto* b : {&square_,&squares_}) if (b->valid()) { dev.destroyBuffer(*b); *b={}; }
        for (auto* p : {&pipe_,&cast_,&under_,&sheet_}) if (p->valid()) { dev.destroyPipeline(*p); *p={}; }
        for (auto* s : {&shader_,&depth_,&dark_,&bed_}) if (s->valid()) { dev.destroyShader(*s); *s={}; }
        points_={}; index_={};
    }

private:
    static constexpr int kModels=12, kStored=5, kLevels=kStored+1, kRow=256;       // the finest level is made here, StoneMesh::finer()
    using Point=StoneMesh::Point;
    static Point point(const std::uint8_t* b) {
        std::int16_t p[4]; std::memcpy(p,b,8);
        Point o;
        for (int k=0;k<4;++k) { o.at[k]=p[k]/16384.f; o.normal[k]=std::uint8_t(b[8+k]^0x80); }
        return o;
    }
    struct Part { std::uint32_t index=0, count=0, point=0; };
    struct Instance { float at[4], turn[4], look[4], up[4], foot[4]; };         // scene units; look: colour, plants and chance; up: of the ground; sand, depth and sky as three numbers in one; foot: the ground round it, three bytes a number: Stone::foot from the first on, then Stone::under
    struct Block { float sun[4], view[4], clip[16], body[3][4], lamp[4]; };
    static constexpr int kTexels=sizeof(Instance)/16;
    struct Felt { double at=-1, sank=-1, last=0; float want=0, fall=0, cast=0; std::int8_t foot[9]; };       // at, sank: when the ground round it and under it was felt; want, fall: metres it goes up to lie on the drawn ground, and has gone; cast: where its kept shadow was thrown
    struct Bed { std::vector<Felt> felt; double widest=0; Vec middle, next; bool again=false; std::vector<planet::Stone> stones; std::vector<std::uint8_t> ground; double born=0, seen=0; bool ready=false, old=false, off=false; double looked=-1; unsigned town=0; std::vector<std::uint8_t> lamp; };       // ground: of a tile whose pictures have not been asked for their stones; lamp: light of the street on a stone, 255: it is not there; old: laid on a ground that is no more, others are on their way; off: they do not lie on the ground that is drawn
    using Key=std::tuple<int,int,int,int,int>;
    static Key key(int body, const planet::Tile& t) { return {body,t.face,t.level,t.x,t.y}; }
    struct View {
        std::vector<Instance> lists[kModels*kLevels], beside[kModels*kLevels];      // beside: out of the picture, they only throw shadows that are kept
        std::uint32_t first[kModels*kLevels]{}, count[kModels*kLevels]{}, cast[kModels*kLevels]{};
        double close=1e300; Vec eye;                                    // metres to the nearest stone in sight, seen from there
        gfx::TextureHandle sheet; int rows=0;
        Block block{}; Air air; int drawn=0, hidden=0;
        struct Near { Vec at; double radius, step; std::uint64_t key; bool young; }; std::vector<Near> beds;     // in sight, for casts()
    };
    StonesQuality quality_;
    Part parts_[kModels*kLevels];
    struct Shape { double wide=1, high=.8; std::vector<Vec> at; std::vector<std::uint16_t> index; } shapes_[kModels];        // the finest models, for solidHit()
    gfx::BufferHandle points_, index_, square_, squares_;
    gfx::ShaderHandle shader_, depth_, dark_, bed_; gfx::PipelineHandle pipe_, cast_, under_, sheet_;
    aiverse::render::Renderer3D* renderer_=nullptr;
    std::map<int,View> views_;
    std::map<Key,Bed> beds_; Lying laid_;
    std::set<int> grounds_;
    std::vector<Want> wants_;
    std::vector<std::pair<int,Casts::Ball>> gone_;
    double now_=-1; int wanted_=0, have_=0, left_=0, feels_=0, sinks_=0; unsigned changes_=0; Paving town_; std::vector<Vec> near_;
    bool instant_=false; bool lampOnly_=true; double over_=-1, ready_=-1; int readyBody_=-1; CastLog log_;

    double strike(int body, Vec eye, Vec dir, double far, const planet::Stone*& stone, const Bed*& bed) const {
        double best=far; bool any=false;
        for (auto i=beds_.lower_bound({body,0,0,0,0});i!=beds_.end() && std::get<0>(i->first)==body;++i) {
            const Bed& b=i->second; if (!b.ready || b.off || b.seen<now_-1) continue;
            for (std::size_t k=0;k<b.stones.size();++k) {
                const auto& s=b.stones[k]; if (k<b.lamp.size() && b.lamp[k]==255) continue;
                const Vec o=eye-(b.middle+Vec{s.at[0],s.at[1],s.at[2]}); const double m=planet::dot(o,dir), out=s.size*1.8; if (-m<-out || -m>best+out || planet::dot(o,o)-m*m>out*out) continue;
                const double w[4]{s.turn[0]/32767.,s.turn[1]/32767.,s.turn[2]/32767.,s.turn[3]/32767.}, tall=(.72+.55*s.chance[1]/256)*(s.kind>=planet::Scree::kFlat ? .38 : 1);
                const Vec x{1-2*(w[1]*w[1]+w[2]*w[2]),2*(w[0]*w[1]+w[2]*w[3]),2*(w[0]*w[2]-w[1]*w[3])}, y{2*(w[0]*w[1]-w[2]*w[3]),1-2*(w[0]*w[0]+w[2]*w[2]),2*(w[1]*w[2]+w[0]*w[3])}, z=planet::cross(x,y);
                const auto in=[&](Vec v) { return Vec{planet::dot(v,x)/s.size,planet::dot(v,y)/(s.size*tall),planet::dot(v,z)/s.size}; };
                const Vec p=in(o), d=in(dir); const Shape& q=shapes_[s.kind%kModels];
                for (std::size_t j=0;j+2<q.index.size();j+=3) {
                    const Vec a=q.at[q.index[j]], e=q.at[q.index[j+1]]-a, f=q.at[q.index[j+2]]-a, c=planet::cross(d,f); const double det=planet::dot(e,c); if (std::fabs(det)<1e-12) continue;
                    const Vec g=p-a; const double u=planet::dot(g,c)/det; if (u<0 || u>1) continue;
                    const Vec h=planet::cross(g,e); const double v=planet::dot(d,h)/det; if (v<0 || u+v>1) continue;
                    const double t=planet::dot(f,h)/det; if (t>1e-4 && t<best) { best=t; any=true; stone=&s; bed=&b; }
                }
            }
        }
        return any ? best : -1;
    }
    // Down the tree to the tiles that stand near enough to the eye. `foot`: how far from the middle of the body the ground is.
    void walk(View& v, const Frame& f, const Lens& lens, double pixel, double foot, int first, int last, const planet::Tile& t) {
        const double side=t.side(f.radius), cell=side/planet::Scree::kSide;
        // Lattices of all the levels below reach no farther than this one.
        const double reach=quality_.reach*std::min(cell,planet::Scree::kLargest);
        const bool fold=folded && folded(f.body); Vec c=fold ? middle(f.body,t) : t.at(.5,.5)*foot;
        double half=side*(fold ? 1.1 : .75*std::max(1.0,foot/f.radius));
        const bool carries=t.level>=first && t.level<=last;
        Bed* b=nullptr;
        if (carries) {
            const auto i=beds_.find(key(f.body,t));
            if (i!=beds_.end()) { b=&i->second; b->seen=now_; if (b->ready) c=b->middle; }
        }
        // Until the stones of a tile came, how high it lies is known from the tile above it, and at first from the eye.
        const double d=planet::length(c-f.eye), slack=t.level<=first ? std::min(foot*.35,5000.) : half*.5;
        if (d-half-slack>reach) return;
        if (carries) {
            if (f.altitude<reach) ++wanted_;
            const bool here=b && b->ready;
            if (here && b->old) wants_.push_back({f.body,t,cell/std::max(d-half,cell)});
            if (here) { foot=planet::length(b->middle); lies(f,*b,t,cell,d*pixel); if (f.altitude<reach) { ++have_; if (!b->off && inside(lens,c-f.eye,half,cell*3)) { if (town_.changes && b->town!=changes_ && (!b->town || left_>0)) { --left_; settle(f.body,*b); } place(v,f,lens,pixel,reach,*b,t); } } }
            else { wants_.push_back({f.body,t,cell/std::max(d-half,cell)}); return; }
        }
        if (t.level<last) for (int k=0;k<4;++k) walk(v,f,lens,pixel,foot,first,last,{t.face,t.level+1,2*t.x+(k&1),2*t.y+(k>>1)});
    }
    /// The tiles round the eye whose stones are those of the pictures of the ground.
    void beside(View& v, const Frame& f, const Lens& lens, double pixel, double over) {
        const double reach=quality_.lying; if (!laid_.ready() || !pictures || std::fabs(over)>reach || (folded && folded(f.body))) return;
        const Vec up=planet::normalize(f.eye); double a, b; const int level=Lying::level(f.radius), face=planet::faceOf(up,a,b); const double k=std::ldexp(1.,level), side=f.radius*planet::kPi/2/k; const int cx=int((a+1)/2*k), cy=int((b+1)/2*k), around=int(reach/(side*.7))+1;
        std::vector<Lying::Kind> kinds; struct Near { double way; planet::Tile t; }; std::vector<Near> all;
        for (int j=-around;j<=around;++j) for (int i=-around;i<=around;++i) {
            planet::Tile t{face,level,cx+i,cy+j}; const Vec there=t.at(.5,.5); const double way=std::hypot(std::max(0.,planet::length(there-up)*f.radius-side*.75),over); if (way>reach) continue;
            if (t.x<0 || t.y<0 || t.x>=int(k) || t.y>=int(k)) { double p, q; const int g=planet::faceOf(there,p,q); t={g,level,std::clamp(int((p+1)/2*k),0,int(k)-1),std::clamp(int((q+1)/2*k),0,int(k)-1)}; }
            all.push_back({way,t});
        }
        std::sort(all.begin(),all.end(),[](const Near& p, const Near& q) { return p.way<q.way; }); int room=instant_ ? 1<<20 : 2;
        for (const auto& [way,t]:all) {
            const auto found=beds_.find(key(f.body,t)); if (found==beds_.end() || !found->second.ready) { wants_.push_back({f.body,t,.05/(1+way)}); continue; }
            Bed& b=found->second; b.seen=now_; if (b.old) wants_.push_back({f.body,t,.05/(1+way)});
            if (!b.ground.empty()) {
                if (room<=0) continue; if (kinds.empty() && (kinds=pictures(f.body)).empty()) return;
                --room; b.middle=b.next; b.stones=laid_.lay(t,b.middle,b.ground.data(),b.ground.size(),kinds,lean); b.ground={}; b.town=0; if (!b.again) b.born=now_;
            }
            if (b.stones.empty()) continue; const Vec c=b.middle-f.eye; lies(f,b,t,.3,way*pixel); if (b.off || !inside(lens,c,side*.75,.3)) continue;
            if (town_.changes && b.town!=changes_ && (!b.town || left_>0)) { --left_; settle(f.body,b); } place(v,f,lens,pixel,reach,b,t,way);
        }
    }
    /// The kept shadow of a tile whose stones are taken away.
    void gone(int body, const Bed& b, const planet::Tile& t) { if (gone_.size()<512) gone_.push_back({body,{b.middle,t.side(planet::length(b.middle))*.8+planet::Scree::kLargest}}); }
    /// Stones lie as high as the ground was when a worker laid them. Where the picture shows another ground, a coarse one on its way to the finer
    /// or one of other maps, they would hang over it: there they wait, and come out of it once it is theirs. cell: metres between them; px: of one pixel there.
    void lies(const Frame& f, Bed& b, const planet::Tile& t, double cell, double px) {
        if (!shown || now_-b.looked<.2) return;
        const double r=planet::length(b.middle); double h=0; if (!(r>0) || !shown(f.body,b.middle*(1/r),f.radius,h)) return;
        const bool off=std::fabs(r-f.radius-h)>std::max(cell*.1,1.)+px*3; b.looked=now_; if (b.off && !off) b.born=now_; else if (off && !b.off) gone(f.body,b,t); b.off=off;
    }
    /// How far a stone goes up or down to lie on the ground of the picture: it was laid on the true one, and where a tile stands in for others or its edge is drawn to
    /// its neighbour's the stone hung in the air. One look a stone, twice a second at most, a small one more seldom, and it glides there.
    double sink(const Frame& f, Bed& b, std::size_t k, Vec y, Vec up, bool small) {
        if (b.felt.size()!=b.stones.size()) b.felt.assign(b.stones.size(),{}); auto& e=b.felt[k]; const bool first=e.sank<0;
        if ((first || now_-e.sank>(small ? 1.8 : .5)+(k%7)*.03) && (sinks_>0 || instant_)) {
            --sinks_; const auto& s=b.stones[k]; const Vec at=b.middle+Vec{s.at[0],s.at[1],s.at[2]}+y*(s.size*(s.deep/200.+planet::Stone::footing(s.under))); const double l=planet::length(at); double h=0;
            if (shown(f.body,at*(1/l),f.radius,h)) { const double w=f.radius+h-l; e.want=std::fabs(w)<4+s.size && std::abs(int(s.under))<127 ? float(w) : 0; e.sank=now_; if (first) { e.fall=e.cast=e.want; e.last=now_; } }
        }
        if (e.last!=now_) { e.fall=instant_ ? e.want : e.fall+(e.want-e.fall)*float(1-std::exp(-8*std::clamp(now_-e.last,0.,1.))); e.last=now_; }
        if (const auto& s=b.stones[k]; std::fabs(e.fall-e.cast)>s.size*.12+.02) { e.cast=e.fall; const Vec at=b.middle+Vec{s.at[0],s.at[1],s.at[2]}; if (gone_.size()<512) gone_.push_back({f.body,{at,s.size*3.+std::fabs(double(e.fall))}}); }
        return e.fall;
    }
    /// The ground round a stone near by, as it stands in the picture: a worker feels the true one, and by the difference of a finger's width the foot of a boulder was
    /// drawn nowhere and its triangles cut the ground along straight lines. Felt anew twice a second, a few in a picture; null: nobody can tell.
    const std::int8_t* feel(const Frame& f, Bed& b, std::size_t k, Vec x, Vec y, Vec up) {
        auto& e=b.felt[k]; if (e.at>=0 && now_-e.at<.5+(k%7)*.03) return e.foot;
        if (feels_<=0 && !instant_) return e.at>=0 ? e.foot : nullptr;
        --feels_; const auto& s=b.stones[k]; const Vec z=planet::cross(x,y), at=b.middle+Vec{s.at[0],s.at[1],s.at[2]}+up*double(e.fall)+y*(s.size*s.deep/200.); double g[9], in[8];
        for (int i=0;i<9;++i) {
            const double t=i*planet::kPi/4; const Vec p=i<8 ? at+(x*std::cos(t)+z*std::sin(t))*double(s.size) : at; const double l=planet::length(p); double h;
            if (!shown(f.body,p*(1/l),f.radius,h)) { e.at=-1; return nullptr; } g[i]=planet::dot(p*((f.radius+h)/l)-p,y)/s.size;
            if (i<8) { const Vec q=at+(p-at)*.55; const double m=planet::length(q); if (shown(f.body,q*(1/m),f.radius,h)) in[i]=planet::dot(q*((f.radius+h)/m)-q,y)/s.size; else in[i]=g[i]; }
        }
        for (int i=0;i<9;++i) e.foot[i]=planet::Stone::footing(i<8 ? std::min(g[i],g[8]+(in[i]-g[8])/.55) : g[i]);      // never over the ground, or the stone would end above it (Scree::around)
        e.at=now_; return e.foot;
    }
    /// Whether it lies where people have built or walk; of a boulder its rim counts too.
    bool built(int body, Vec at, double size) const {
        if (town_.what(body,planet::normalize(at))!=Paving::Wild) return true; if (size<.5) return false; const Vec up=planet::normalize(at), x=planet::normalize(planet::cross(std::fabs(up.y)<.9 ? Vec{0,1,0} : Vec{1,0,0},up)), y=planet::cross(up,x);
        for (const auto& [a,c]:{std::pair{1.,0.},{-1.,0.},{0.,1.},{0.,-1.}}) if (town_.what(body,planet::normalize(at+x*(a*size)+y*(c*size)))!=Paving::Wild) return true; return false;
    }
    void settle(int body, Bed& b) {
        b.town=changes_; b.lamp.assign(b.stones.size(),0); if (!changes_ || b.stones.empty()) return; double wide=0; for (const auto& s:b.stones) wide=std::max(wide,double(std::hypot(s.at[0],s.at[1],s.at[2]))); near_.clear(); town_.lamps(body,b.middle,wide+Paving::kReach,near_);
        for (std::size_t k=0;k<b.stones.size();++k) { const auto& s=b.stones[k]; const Vec at=b.middle+Vec{s.at[0],s.at[1],s.at[2]}; if (built(body,at,s.size)) b.lamp[k]=255; else if (!near_.empty()) b.lamp[k]=std::uint8_t(std::min(Paving::code(Paving::light(at,near_)),254)); }
    }
    /// Whether anything of a ball may be in the picture or throw a shadow into it from `more` metres beside.
    static bool inside(const Lens& lens, Vec p, double half, double more) {
        const double z=half-planet::dot(p,lens.z), x=std::fabs(planet::dot(p,lens.x))-half, y=std::fabs(planet::dot(p,lens.y))-half, far=std::max(z,0.);
        return z>-more && x<=far*lens.wide[0]*(1+std::fabs(lens.wide[2]))+more && y<=far*lens.wide[1]*(1+std::fabs(lens.wide[3]))+more;
    }
    /// lying: metres to the tile of stones that belong to pictures of the ground, below zero for all others.
    void place(View& v, const Frame& f, const Lens& lens, double pixel, double reach, const Bed& b, const planet::Tile& t, double lying=-1) {
        const Vec from=b.middle-f.eye, up=planet::normalize(b.middle);
        const double age=instant_ ? 1 : std::clamp((now_-b.born)/.4,0.,1.);
        const float unit=float(1/f.unit);
        const double farther=lying>=0 ? quality_.reach/.22 : reach/(planet::Scree::kLargest*.22)*(planet::Scree::kLargest/(t.side(f.radius)/planet::Scree::kSide)), wideX=lens.wide[0]*(1+std::fabs(lens.wide[2])), wideY=lens.wide[1]*(1+std::fabs(lens.wide[3]));
        if (f.kept) v.beds.push_back({b.middle,t.side(f.radius)*.8+planet::Scree::kLargest,reach*.12,std::uint64_t(t.face)<<58|std::uint64_t(t.level)<<52|std::uint64_t(std::uint32_t(t.x))<<26|std::uint32_t(t.y),!instant_ && now_-b.born<.5});
        for (const auto& s : b.stones) {
            if (v.drawn>=quality_.most && (!f.kept || v.hidden>=quality_.most)) return; const std::size_t k0=std::size_t(&s-b.stones.data()); const int lamp=k0<b.lamp.size() ? b.lamp[k0] : 0; if (lamp==255) continue;
            const Vec p=from+Vec{s.at[0],s.at[1],s.at[2]};
            const double dd=planet::dot(p,p), far=lying>=0 ? std::min(farther*s.size,reach) : farther*s.size; if (lying>far) break;      // large ones come first
            if (dd>far*far) continue;
            // Beside the picture only what may throw a shadow into it.
            const double z=-planet::dot(p,lens.z), x=std::fabs(planet::dot(p,lens.x)), y=std::fabs(planet::dot(p,lens.y)), more=s.size*9;
            const bool out=z<-more || x>std::max(z,0.)*wideX+more || y>std::max(z,0.)*wideY+more; if (out ? !f.kept || v.hidden>=quality_.most : v.drawn>=quality_.most) continue;       // a kept shadow stays when the eye turns: the whole tile throws it
            const double d=std::sqrt(dd), grow=std::clamp((1-d/far)/.3,0.,1.)*age;       // comes out of the ground, does not pop up
            if (grow<=.02) continue;
            if (!out) v.close=std::min(v.close,std::max(d-s.size*grow*1.4,0.));
            const double r=s.size*grow, px=r/std::max(d,r)/pixel;
            const int level=px>400 ? 5 : px>150 ? 4 : px>55 ? 3 : px>20 ? 2 : px>7 ? 1 : 0;
            Instance i;
            i.at[3]=float(r)*unit;
            // A stone that hardly shows hides no sky from the ground: below zero, no dark under it.
            const bool buried=s.deep/200.>planet::Scree::tall(s.kind)*.55; if (buried) i.at[3]=-i.at[3];
            const double w[4]{s.turn[0]/32767.,s.turn[1]/32767.,s.turn[2]/32767.,s.turn[3]/32767.};
            // The model's x and y in the scene; z is their cross product, so eight numbers carry the whole turn.
            const Vec ax{1-2*(w[1]*w[1]+w[2]*w[2]),2*(w[0]*w[1]+w[2]*w[3]),2*(w[0]*w[2]-w[1]*w[3])}, ay{2*(w[0]*w[1]-w[2]*w[3]),1-2*(w[0]*w[0]+w[2]*w[2]),2*(w[1]*w[2]+w[0]*w[3])};
            Bed& own=const_cast<Bed&>(b); const double fall=shown && px>1.5 && !out ? sink(f,own,k0,ay,up,px<25) : k0<b.felt.size() ? b.felt[k0].fall : 0;
            const auto q=f.toScene(f.eye+p+up*fall); i.at[0]=q.x; i.at[1]=q.y; i.at[2]=q.z;
            const auto X=f.toSceneAxis(ax), Y=f.toSceneAxis(ay);
            i.turn[0]=X.x; i.turn[1]=X.y; i.turn[2]=X.z; 
            // Loose ground is banked up against its foot (not where the picture under it shows the ground as it is): half of what shows, most of it where little does, or that lies on the ground as a plate with a sharp rim.
            const double shows=planet::Scree::tall(s.kind)-s.deep/200.;
            i.turn[3]=float(std::floor(std::clamp(shows*(.30+.18*s.sand/255.+.30*std::clamp((.40-shows)/.25,0.,1.)),0.,lying>=0 ? .02 : std::min(.30,.10*std::max(std::pow(double(s.size),.25),1.)/s.size))*200))+s.chance[0]/256.f;
            const float tall=s.kind>=planet::Scree::kFlat ? .38f : 1.f;       // its length is the height of the model
            i.up[0]=Y.x*tall; i.up[1]=Y.y*tall; i.up[2]=Y.z*tall; i.up[3]=std::floor(s.sand/2.56f)+128*std::floor(s.deep/2.f)+16384*std::floor(s.open/2.f)+2097152*float(s.dark);      // whole numbers a float keeps
            for (int k=0;k<3;++k) { const float c=s.color[k]/255.f; i.look[k]=c*c; }
            { const std::int8_t* felt=shown && !out && px>30 && lying<0 ? feel(f,own,k0,ax,ay,up) : nullptr; if (felt) i.turn[3]=-i.turn[3];
              const auto e=[&](int k) { return float(int(felt ? felt[k] : k<8 ? s.foot[k] : s.under)+128); }; for (int k=0;k<3;++k) i.foot[k]=e(k*3)+256*e(k*3+1)+65536*e(k*3+2); i.foot[3]=0; }
            i.look[3]=float(s.green)+float(s.chance[1])/256+256*float(lamp);
            (out ? v.beside : v.lists)[(s.kind%kModels)*kLevels+level].push_back(i);
            ++(out ? v.hidden : v.drawn);      // those that only throw shadows take no room from those that are seen
        }
    }
    void draw(gfx::Device& dev, View& v, Block& u, bool shade) {
        dev.setTexture(1,v.sheet); dev.setIndexBuffer(index_);
        for (int i=0;i<kModels*kLevels;++i) {
            const auto n=shade ? v.cast[i] : v.count[i]; if (!n) continue;
            // The shadow of a small stone is one level coarser: it is read well above the stone and never falls on it. A large one is thrown by the
            // very model that is seen, or hollows between the two would lie in the shade as dark patches.
            const Part& p=parts_[shade && i%kLevels==1 ? i-1 : i];
            u.view[2]=float(v.first[i]);
            dev.setUniforms(0,&u,sizeof u); dev.setVertexBuffer(points_,p.point*sizeof(Point));
            dev.drawIndexed(p.count,p.index,0,n);
        }
    }
    void trim() {
        if (beds_.size()<900) return;
        for (auto i=beds_.begin();i!=beds_.end();) i=i->second.seen<now_-12 ? beds_.erase(i) : std::next(i);
    }

    static constexpr const char* kBlock="layout(std140) uniform U0 { vec4 s_sun; vec4 s_view; mat4 s_clip; vec4 s_body[3]; vec4 s_lamp; };\n";   // sun, unit; pixel, radius, first stone; body: the axes of the body in the scene
    static constexpr const char* kModel=R"(
uniform highp sampler2D tex1;
layout(location=0) in vec4 a_point; layout(location=1) in vec4 a_normal;
float a_seen,a_bank,a_foot,a_high; vec4 a_at,a_turn,a_look,a_up; vec3 a_lies; float a_lamp;      // a_lies: how deep it is in the ground, radii; share of the sky; how dark the stone is; a_bank: how high the bank at its foot is, radii; a_high: how high over the ground, radii; a_foot: 0 on the bare stone, 1 where the bank runs out on the ground, more below it
// How far the ground under a place of the model rises over the plane the stone lies on, radii: felt on eight sides and in the middle (planet::Stone::foot).
float footing(vec4 c,int k) { int n=int(k<3?c.x:k<6?c.y:c.z),i=k%3; float h=float((i==0?n:i==1?n>>8:n>>16)&255)/127.0-1.007874; return 1.5*h*abs(h); }
float ground(vec4 c,vec2 p) { float t=atan(p.y,p.x)*1.27323954; t=t<0.0?t+8.0:t; int k=int(t)&7; return mix(footing(c,8),mix(footing(c,k),footing(c,(k+1)&7),fract(t)),min(length(p),1.4)); }
// Place in the scene; n: normal in the scene; s: place in the model in radii of the stone, openness.
vec3 stone(out vec3 n,out vec4 s) {
    int k=gl_InstanceID+int(s_view.z+0.5); ivec2 t=ivec2((k&255)*5,k>>8);
    a_at=texelFetch(tex1,t,0); a_seen=step(0.0,a_at.w); a_at.w=abs(a_at.w); a_turn=texelFetch(tex1,t+ivec2(1,0),0); a_look=texelFetch(tex1,t+ivec2(2,0),0); a_lamp=floor(a_look.w/256.0); a_look.w-=256.0*a_lamp; a_up=texelFetch(tex1,t+ivec2(3,0),0); float told=a_turn.w<0.0?-1.0:1.0; a_turn.w=abs(a_turn.w); a_bank=floor(a_turn.w)*0.005; a_turn.w=fract(a_turn.w);
    float three=a_up.w,dark=floor(three/2097152.0); three-=dark*2097152.0; float sky=floor(three/16384.0); three-=sky*16384.0; float deep=floor(three/128.0); a_up.w=(three-deep*128.0)/99.0; a_lies=vec3(deep*0.01,sky/127.0,dark/7.0);
    s=a_point; vec3 m=normalize(a_normal.xyz*255.0-128.0);
    vec3 high=normalize(a_up.xyz);
    float flat_=(0.72+0.55*fract(a_look.w))*length(a_up.xyz);
    s.y*=flat_; m=normalize(m*vec3(1.0,1.0/flat_,1.0));
    mat3 r=mat3(a_turn.xyz,high,cross(a_turn.xyz,high));
    // The foot of the model is drawn out into that bank: steep at the stone, almost level where it meets the ground. A shadow is thrown by
    // the stone alone, a little narrower there, or the ground at its foot would lie in it on the sunny side.
    // Where the ground falls away from under it there is no foot, only the stone.
    a_high=s.y-a_lies.x-ground(texelFetch(tex1,t+ivec2(4,0),0),s.xz); a_foot=clamp((a_bank-a_high)/max(a_bank,0.01),0.0,1.5); vec3 q=s.xyz; vec2 out_=q.xz/max(length(q.xz),1e-3);
#ifdef STONE_CAST
    q.xz*=1.0-0.12*min(a_foot,1.0);
#else
    q.xz+=out_*min(a_foot*a_foot,1.0+a_foot*0.2)*a_bank*1.1; s.xz=q.xz;
#endif
    n=r*m;
    a_bank*=told; return a_at.xyz+r*q*a_at.w;
}
)";
    // The foot in a pixel: between the corners of a boulder's triangles lies more than its whole bank. `lost`: so far under the ground as it was felt that
    // it cannot be seen there, and yet it is: the ground is lower than that, and what is seen is the bare stone.
    static constexpr const char* kFoot=R"(
float footAt(float high,float bank,out float lost) { float b=abs(bank),f=max((b-high)/max(b,0.01),0.0); lost=bank<0.0?smoothstep(4.0,6.0,f):smoothstep(1.7,2.4,f); return min(f,1.5); }      // bank below zero: the ground is felt as it is drawn (feel())
vec3 footTurn(vec3 n,float f,float lost,vec4 s,mat3 r) { vec2 o=s.xz/max(length(s.xz),1e-3); return normalize(mix(n,r*vec3(0.12*o.x,1.0,0.12*o.y),smoothstep(0.1,0.8,f)*(1.0-lost))); }
)";
    static constexpr const char* kVertex=R"(
out vec3 v_pos; out vec3 v_n; out vec4 v_s; out vec3 v_haze; out vec3 v_left; out vec3 v_sun; out vec3 v_sky; flat out vec4 v_look; flat out vec4 v_up; flat out vec4 v_at; flat out vec4 v_x; flat out vec3 v_lies; flat out float v_lit; out float v_high; flat out float v_bank;
void main() {
    v_pos=stone(v_n,v_s); v_look=a_look; v_up=a_up; v_at=a_at; v_x=a_turn; v_lies=a_lies; v_high=a_high; v_bank=a_bank; v_lit=a_lamp;
    vec3 far=v_pos*s_sun.w,up=normalize(far+aEye.xyz);
    float mu=dot(up,aTo.xyz);
    airThrough(normalize(v_pos),length(far),v_haze,v_left);
#ifdef SUNS
    airUp=up;
#endif
    v_sun=airSunAt(max(length(far+aEye.xyz),aSize.x),mu)*0.31830989; v_sky=airSky(mu)*0.31830989;
    gl_Position=u_viewProj*vec4(place(v_pos),1.0);
}
)";
    static constexpr const char* kUnder=R"(
out vec2 v_flat; flat out float v_dark;
void main() {
    vec3 n; vec4 s; stone(n,s);
    vec3 high=normalize(a_up.xyz),side=cross(a_turn.xyz,high),at=a_at.xyz+high*a_at.w*(a_lies.x+0.03);
    at+=high*a_at.w*ground(texelFetch(tex1,ivec2((gl_InstanceID&255)*5+4,gl_InstanceID>>8),0),a_point.xz*0.7071)*2.0;      // it lies on the ground as that is, not across a slope
    float far=length(at)*s_sun.w,size=a_at.w*s_sun.w;
    vec3 pos=at+(a_turn.xyz*a_point.x+side*a_point.z)*a_at.w*2.0,up=normalize(pos*s_sun.w+aEye.xyz);
    float mu=dot(up,aTo.xyz); vec3 sun=airSunAt(max(length(pos*s_sun.w+aEye.xyz),aSize.x),mu)*max(mu,0.0),sky=airSky(mu);
    // Only the light of the sky is hidden here, the sun's has its own shadow. Far stones are too small to see it.
    v_dark=a_seen*0.62*dot(sky,vec3(1.0))/max(dot(sky+sun,vec3(1.0)),1e-9)*smoothstep(6.0,18.0,2.0*size/(far*s_view.x)); v_flat=a_point.xz*2.0;
    v_dark*=smoothstep(1.8,3.5,far/size);       // an eye beside a boulder stands over its square: small rises of the ground would cut that along straight lines
    // Nearer to the eye by half a stone along the line of sight: it stays in place in the picture and small bumps do not cut it.
    gl_Position=u_viewProj*vec4(place(pos*(1.0-min(0.3,0.5*size/max(far,1e-6)))),1.0);
    if(v_dark<0.01) gl_Position=vec4(2.0,2.0,2.0,1.0);
}
)";
    static constexpr const char* kUnderPaint=R"(
in vec2 v_flat; flat in float v_dark; layout(location=0) out vec4 o_color;
void main() { float d=length(v_flat),a=smoothstep(1.55,0.5,d); o_color=vec4(0.0,0.0,0.0,v_dark*a*a); }
)";
    static constexpr const char* kGrain=R"(
uint mixed(ivec3 c) { uvec3 q=uvec3(c)*uvec3(0x9E3779B1u,0x85EBCA77u,0xC2B2AE3Du); uint h=q.x^q.y^q.z; h^=h>>15; h*=0x2C1B3C6Du; h^=h>>12; h*=0x297A2D39u; return h^(h>>15); }
// Smooth noise and its slope.
vec4 grain(vec3 p) {
    ivec3 c=ivec3(floor(p)); vec3 f=fract(p),u=f*f*f*(f*(f*6.0-15.0)+10.0),d=30.0*f*f*(f*(f-2.0)+1.0);
    float v[8]; for(int i=0;i<8;++i) v[i]=float(mixed(c+ivec3(i&1,(i>>1)&1,i>>2))&65535u)/32767.5-1.0;
    float a=v[0],b=v[1]-a,e=v[2]-a,g=v[4]-a,h=a-v[1]-v[2]+v[3],k=a-v[2]-v[4]+v[6],l=a-v[1]-v[4]+v[5],m=-a+v[1]+v[2]-v[3]+v[4]-v[5]-v[6]+v[7];
    return vec4(a+b*u.x+e*u.y+g*u.z+h*u.x*u.y+k*u.y*u.z+l*u.z*u.x+m*u.x*u.y*u.z,d*vec3(b+h*u.y+l*u.z+m*u.y*u.z,e+k*u.z+h*u.x+m*u.z*u.x,g+l*u.x+k*u.y+m*u.x*u.y));
}
)";
    // Under water: colour and normal alone. Mud lies on what looks up and drifts against the foot.
    static constexpr const char* kBedVertex=R"(
out vec3 v_pos; out vec3 v_n; out vec4 v_s; flat out vec4 v_look; flat out vec4 v_up; flat out vec4 v_at; flat out vec4 v_x; flat out float v_bank; out float v_high;
void main() { v_pos=stone(v_n,v_s); v_bank=a_bank; v_high=a_high; v_look=a_look; v_up=a_up; v_at=a_at; v_x=a_turn; gl_Position=s_clip*vec4(place(v_pos),1.0); }
)";
    static constexpr const char* kBedFragment=R"(
in vec3 v_pos; in vec3 v_n; in vec4 v_s; flat in vec4 v_look; flat in vec4 v_up; flat in vec4 v_at; flat in vec4 v_x; flat in float v_bank; in float v_high;
layout(location=0) out highp vec4 o_sheet; layout(location=1) out vec4 o_marks;
void main() {
    float px=length(v_pos)*s_sun.w*s_view.x,size=v_at.w*s_sun.w,ore=step(200.0,v_look.w); vec3 N=normalize(v_n),up=normalize(v_up.xyz);
    mat3 r=mat3(v_x.xyz,up,cross(v_x.xyz,up)); float lost,feet=footAt(v_high,v_bank,lost); N=footTurn(N,feet,lost,v_s,r);
    vec3 m=v_s.xyz*size+vec3(v_x.w*13.7,v_look.w*0.37,v_x.w*5.1),g=vec3(0.0); float tone=0.0,pits=0.0,l=exp2(floor(log2(size*0.9)));
    for(int i=0;i<8;++i) { float w=smoothstep(1.6,4.5,l/px); if(w<=0.0||l<0.0006) break; vec4 q=grain(m/l+float(i)*7.3); g+=q.yzw*w*mix(0.13,0.20,ore); tone+=q.x*w*0.09; pits+=min(q.x+0.3,0.0)*w*0.25; l*=0.46; }
    g=r*g; g-=N*dot(g,N); N=normalize(N-g);
    float big=smoothstep(2.0,9.0,2.0*size/px); N=normalize(mix(up,N,0.4+0.6*big));
    vec3 rock=mix(vec3(0.085,0.077,0.066),v_look.rgb,0.15)*(0.65+0.8*v_x.w),base=mix(rock,vec3(0.034,0.028,0.024)*(0.8+0.5*v_x.w),ore)*clamp(1.0+tone+pits,0.4,1.7);
    float lie=smoothstep(0.62,0.93,dot(N,up)+tone*0.6)*mix(0.85,0.28,ore),foot=(1.0-smoothstep(0.0,0.16,v_high+tone*0.15))*(1.0-lost),bank=smoothstep(0.25,0.60,feet+tone*0.2)*(1.0-lost);
    base=mix(base,v_look.rgb*0.92,max(clamp(max(lie,foot*0.85),0.0,0.95),bank));
    // The lamp hangs at the eye, and what is dusty is as bright at its rim as in its middle, like the full Moon: no black line round a stone.
    vec3 eye=-normalize(v_pos); N=normalize(mix(N,up,bank*0.55)); N=normalize(N+eye*max(0.0,0.62-dot(N,eye)));
    o_sheet=vec4(base*mix(0.5,1.0,max(clamp(v_s.w,0.0,1.0),bank)),-100.0);
    o_marks=vec4(normalize(vec3(dot(N,s_body[0].xyz),dot(N,s_body[1].xyz),dot(N,s_body[2].xyz)))*0.5+0.5,1.0);
}
)";
    static constexpr const char* kFragment=R"(
// What the stone is made of, by the millimetre, by its kind: old lava, a fine mass with bubbles and pale needles; granite, a mosaic of glassy, pale and dark
// crystals, each broken along a plane of its own; sandstone, round grains with pores between them. Chips and cracks in all of them.
// Returns the tint and how open it is; adds to the slope. Only what is wider than two pixels is worked out. spark: how much of it is a plane that shines.
float spark=0.0;
const mat3 kTurn=mat3(0.36,0.48,-0.8,-0.8,0.6,0.0,0.48,0.64,0.6);
float cells(vec3 p,out uint id,out vec3 to) {
    ivec3 c=ivec3(floor(p-0.5)); float a=9.0,b=9.0; id=0u; to=vec3(0.0);
    for(int i=0;i<8;++i) { ivec3 o=c+ivec3(i&1,(i>>1)&1,i>>2); uint h=mixed(o); vec3 d=p-vec3(o)-0.15-0.7*vec3(uvec3(h,h>>8,h>>16)&255u)/255.0; float e=dot(d,d); if(e<a) { b=a; a=e; id=h; to=d; } else b=min(b,e); }
    return sqrt(b)-sqrt(a);
}
vec4 minerals(vec3 m,float size,float px,float chance,inout vec3 g) {
    vec4 o=vec4(1.0); float kind=fract(chance*17.3),much=fract(chance*5.7); uint id; vec3 to,h; bool lava=kind<0.34,sand=kind>0.70;
    float wide=min(lava?mix(0.0012,0.0030,much):sand?mix(0.0005,0.0011,much):mix(0.0016,0.0042,much),size*0.3),seen=smoothstep(2.0,5.0,wide/px); vec3 bent=vec3(0.0);
    if(seen>0.0) {
        bent=grain(m*kTurn/(wide*0.45)+5.3).yzw*0.055;       // no crystal has straight sides
        float gap=cells(kTurn*m/wide+bent*1.6,id,to),line=1.0-smoothstep(0.02,0.07+px/wide,gap),which=float(id>>24)/255.0,r=length(to); h=vec3(uvec3(id,id>>8,id>>16)&255u)/255.0-0.5;
        if(lava) { float in_=step(which,0.30)*(1.0-smoothstep(0.26,0.26+max(0.08,px/wide),r+0.10*sin(float(id&63u)+to.x*9.0)))*seen; g+=(to*kTurn)*in_*1.9; o.w*=1.0-0.66*in_; o.rgb*=1.0-0.28*in_; }
        else if(sand) { g-=(to*kTurn)*seen*1.25*(1.0-line); o.rgb*=mix(vec3(1.0),mix(vec3(0.80,0.74,0.68),vec3(1.20,1.19,1.15),which),seen*0.9); o.w*=1.0-seen*max(0.55*line,step(which,0.09)*0.6); spark=seen*step(0.90,which)*0.6; }
        else { vec3 of=which<0.46?vec3(1.13,1.10,1.05):which<0.85?vec3(0.92,0.93,0.95):vec3(0.50,0.50,0.52); o.rgb*=mix(vec3(1.0),of*(1.0+h.x*0.14+bent.x*1.6),seen); g+=h*seen*(1.0-line)*0.55; o.w*=1.0-0.34*line*seen; spark=seen*(1.0-line)*(which<0.42?0.5:which<0.76?0.25:0.9); }
    }
    wide*=sand?0.30:lava?0.14:0.17; seen=smoothstep(2.0,5.0,wide/px);
    if(seen>0.0) { float e=cells(m*kTurn/wide+bent*4.0,id,to); h=vec3(uvec3(id,id>>8,id>>16)&255u)/255.0-0.5; float in_=smoothstep(0.0,0.22,e),pale=lava?step(0.86,float(id>>24)/255.0):0.0; g+=h*seen*in_*0.42; o.rgb*=1.0+seen*in_*((float(id>>24)/255.0-0.5)*0.36+pale*0.55); o.w*=1.0-0.30*seen*(1.0-in_); spark=max(spark,pale*seen*0.5); }
    // Chips: shallow shells broken out of the skin, their floor fresher than the rest.
#if SHADE_TAPS>1      // not on a phone
    wide=clamp(size*0.30,0.006,0.05); seen=smoothstep(4.0,12.0,wide/px);
    if(seen>0.0) { cells(m*kTurn/wide+bent*0.4+3.7,id,to); float which=float(id>>24)/255.0,r=length(to*vec3(1.0,1.3,0.9))+0.05*sin(to.x*31.0+to.z*23.0),in_=step(which,0.30)*(1.0-smoothstep(0.30,0.33,r))*seen; g+=(kTurn*to)*in_*0.9; o.rgb*=1.0+0.12*in_; o.w*=1.0-0.30*in_*smoothstep(0.24,0.31,r); }
#endif
    float l=clamp(size*0.8,0.012,0.35),gap=min(l*0.012,0.0012); vec4 q=grain(m*kTurn/l+31.7); float away=abs(q.x+0.12)/max(length(q.yzw),0.35)*l,line=(1.0-smoothstep(gap*0.5,gap+px,away))*smoothstep(0.25,1.0,gap/px)*step(0.35,fract(chance*9.1))*smoothstep(-0.25,0.15,grain(m/l*1.7).x);
    o.w*=1.0-0.75*line; o.rgb*=1.0-0.35*line; return o;
}
in vec3 v_pos; in vec3 v_n; in vec4 v_s; in vec3 v_haze; in vec3 v_left; in vec3 v_sun; in vec3 v_sky; flat in vec4 v_look; flat in vec4 v_up; flat in vec4 v_at; flat in vec4 v_x; flat in vec3 v_lies; in float v_high; flat in float v_bank; flat in float v_lit;
layout(location=0) out vec4 o_color;
void main() {
    float far=length(v_pos)*s_sun.w,px=far*s_view.x,size=v_at.w*s_sun.w;       // metres
    vec3 up=normalize(v_up.xyz),v=-normalize(v_pos),sun=aTo.xyz;
    mat3 r=mat3(v_x.xyz,up,cross(v_x.xyz,up)); float lost,feet=footAt(v_high,v_bank,lost); vec3 N=footTurn(normalize(v_n),feet,lost,v_s,r),G=N;
    // The skin of the stone, from a third of it down to a fifth of a millimetre: always the same, finer when nearer.
    vec3 m=v_s.xyz*size+vec3(v_x.w*13.7,v_look.w*0.37,v_x.w*5.1),g=vec3(0.0); float tone=0.0,pits=0.0,l=exp2(floor(log2(size*0.9)));
    // Every step is turned against the one before it, or the cells of all of them line up into bricks. What is wider than the picture is left out.
    vec3 at=m; mat3 back_=mat3(1.0); if(l>px*400.0) l=exp2(floor(log2(px*400.0)));
    for(int i=0;i<9;++i) {
        float w=smoothstep(1.6,4.5,l/px)*(1.0-smoothstep(200.0,400.0,l/px)*step(l,size*0.44)); if(l<0.00005||l<px*1.6) break;
        at=kTurn*at; back_=back_*transpose(kTurn); vec4 q=grain(at/l+float(i)*7.3); q.yzw=back_*q.yzw;
        float cut=smoothstep(-0.55,0.05,q.x);                                    // flat faces between broken edges
        g+=q.yzw*w*(i<2?0.10:0.13)*mix(1.0,1.9*cut*(1.0-cut)*2.0,0.45); float fine=smoothstep(0.006,0.0015,l); tone+=q.x*w*(0.07+0.11*fine); pits+=min(q.x+0.35,0.0)*w*(0.16+0.24*fine);
        l*=0.5;
    }
    vec4 rock=minerals(m,size,px,v_x.w,g);
    // The bank: its edge on the stone is uneven, the skin of the stone does not show through it.
    float bank=smoothstep(0.25,0.60,feet+tone*0.12)*(1.0-lost);
    g=r*g*(1.0-0.65*bank); g-=N*dot(g,N); N=normalize(N-g);
    // A stone of a few pixels is seen as part of the ground.
    float big=smoothstep(2.0,9.0,2.0*size/px); N=normalize(mix(up,N,0.4+0.6*big)); G=normalize(mix(up,G,0.4+0.6*big));
    // Plants colour the ground, not the stone.
    vec3 bare=mix(v_look.rgb,vec3(0.21,0.20,0.185),floor(v_look.w)/255.0);
    bare=mix(bare,vec3(dot(bare,vec3(0.3,0.5,0.2)))*vec3(0.80,0.60,0.49),v_lies.z*0.85);       // dark stone in bright dust
    vec3 base=bare*(0.72+0.66*v_x.w)*mix(vec3(1.03,1.0,0.96),vec3(0.98,1.0,1.03),fract(v_x.w*7.3))*clamp(1.0+tone,0.45,1.7)*mix(vec3(1.0),rock.rgb,0.8);
    float lie=smoothstep(0.55,0.95,dot(N,up))*(0.25+0.6*v_up.w)*step(0.35,fract(v_look.w*7.7)),low=(1.0-smoothstep(0.0,0.12,v_high+v_lies.x))*smoothstep(-0.30,0.0,v_high);
    base=mix(mix(base,v_look.rgb,clamp(max(lie,low*0.7),0.0,0.65)),v_look.rgb*(1.0+tone*1.5),bank);
    base=snowed(base,N,up,1.0);
    float open=mix(0.35,1.0,clamp(v_s.w,0.0,1.0))*clamp(1.0+pits,0.5,1.0)*mix(1.0,rock.w,1.0-bank)*v_lies.y*footShade(v_pos*s_sun.w,up);
    // Next to the ground half of the sky is hidden, under an overhang all of it.
    open=mix(open*mix(smoothstep(-0.05,0.75,v_high)*0.65+0.35,1.0,clamp(dot(N,up),0.0,1.0)),v_lies.y*mix(0.75,1.0,smoothstep(0.4,1.0,feet)),bank); float given=0.60+0.40*open;       // light from the ground gets where the sky does not: a dark side is never a black slit
    float nl=max(dot(N,sun),0.0)*smoothstep(-0.12,0.10,dot(G,sun)),nv=max(dot(N,v),0.0);
    // Read the shadow a little towards the sun: a small stone must not lie in its own.
    float shade=nl>0.0?sunShade(v_pos+sun*v_at.w*(1.0-smoothstep(30.0,120.0,size/px)),G):0.0;
    float disk=mix(nl,2.0*nl/(nl+nv+0.05),airy()?0.12:0.55)*smoothstep(-0.02,0.05,dot(normalize(v_pos*s_sun.w+aEye.xyz),sun));
    // What the lit ground throws back: the only light in the shade where there is no air.
    vec3 back=v_look.rgb*v_sun*max(dot(up,sun),0.0)*(0.5-0.5*dot(N,up));
    vec3 c=base*(v_sun*disk*shade*mix(1.0,open,0.35)+(v_sky*airOn(dot(N,up),v_sun,v_sky,dot(normalize(v_pos*s_sun.w+aEye.xyz),sun))+back*given/max(open,0.05)+(aTorch.x>0.0?torchLight(v_pos*s_sun.w,N)*torchShade(v_pos+normalize(aTorchAt.xyz/s_sun.w-v_pos)*v_at.w*(1.0-smoothstep(30.0,120.0,size/px)),G)+torchBack(v_pos*s_sun.w,N):vec3(0.0))+s_lamp.rgb*v_lit*(0.45+0.55*max(dot(N,up),0.0)))*open);
#ifdef SUNS
    c+=base*moreLight(v_pos+sun*v_at.w*(1.0-smoothstep(30.0,120.0,size/px)),N,G,v,airy()?0.12:0.55,1.0,mix(1.0,open,0.35));
#endif
    if(spark>0.0) { float q=max(dot(N,normalize(sun+v)),0.0); q*=q; q*=q; q*=q; q*=q; c+=v_sun*nl*shade*spark*q*q*0.45*(1.0-bank); }      // planes of crystals that catch the sun
    // Where the bank runs out the ground itself shows through, with its own grain and colour.
    o_color=vec4(rtsEncodeScene(c*v_left+v_haze),max(1.0-smoothstep(0.42,0.95,feet+tone*0.2),lost));
}
)";
};
} // namespace genesis::world
