#pragma once
// Stones on the ground of every body: planets, moons, asteroids, comet 67P. Twelve models of five levels from
// tools/blender/ground.py (examples/atlas/ground/stones.bin, unpacked); where they lie is worked out by the workers of
// the page, examples/planet/Scree.h.
//
// The viewer calls models() once, light() every frame, stand() for a body whose ground is loaded, asks its workers for wants(), which
// answer with planet::Scree::grow(), and hands the bytes to give().
#include "../planet/Scree.h"
#include "Air.h"
#include "Ground.h"
#include "Layer.h"
#include "Paving.h"
#include <algorithm>
#include <cstring>
#include <map>
#include <memory>
#include <set>
#include <tuple>

namespace genesis::world {

struct StonesQuality {
    double reach=60;                            // how far stones are seen, in steps of their lattice
    int most=9000;                              // in one frame
    static StonesQuality phone() { return {30,3000}; }
};

class Stones final : public Layer {
public:
    explicit Stones(StonesQuality q={}) : quality_(q) {}
    const char* name() const override { return "stones"; }

    /// stones.bin after inflate. Without the models the layer draws nothing.
    bool models(gfx::Device& dev, const std::uint8_t* b, std::size_t size) {
        const auto u32=[&](std::size_t at) { std::uint32_t v=0; if (at+4<=size) std::memcpy(&v,b+at,4); return v; };
        if (size<8 || u32(0)!=kModels || u32(4)!=kLevels) return false;
        std::vector<Point> points;
        std::vector<std::uint16_t> index;
        std::size_t at=8+8*kModels*kLevels;
        for (int i=0;i<kModels*kLevels;++i) {
            const std::size_t v=u32(8+std::size_t(i)*8), n=u32(12+std::size_t(i)*8), end=at+v*12+n*2;
            if (v>65535 || n>200000 || end>size) return false;
            parts_[i]={std::uint32_t(index.size()),std::uint32_t(n),std::uint32_t(points.size())};
            for (std::size_t k=0;k<v;++k) points.push_back(point(b+at+k*12));
            if (i%kLevels==kLevels-1) { Shape& m=shapes_[i/kLevels]; m.at.clear(); for (std::size_t k=points.size()-v;k<points.size();++k) m.at.push_back({points[k].at[0],points[k].at[1],points[k].at[2]}); m.index.resize(n); if (n) std::memcpy(m.index.data(),b+at+v*12,n*2); }
            const auto from=index.size();
            index.resize(from+n);
            if (n) std::memcpy(&index[from],b+at+v*12,n*2);
            at=(end+3)&~std::size_t(3);
        }
        if (points_.valid()) dev.destroyBuffer(points_);
        if (index_.valid()) dev.destroyBuffer(index_);
        gfx::BufferDesc d; d.size=points.size()*sizeof(Point); d.data=points.data(); d.label="stones"; points_=dev.createBuffer(d);
        d.type=gfx::BufferType::Index; d.size=index.size()*2; d.data=index.data(); index_=dev.createBuffer(d);
        return points_.valid() && index_.valid();
    }
    /// A body has a ground to lie on, or no longer has.
    void stand(int body, bool on) { if (on) grounds_.insert(body); else grounds_.erase(body); }

    /// Tiles the last frame missed, all of them every time: who asks knows what is on its way and how many fit.
    void wants(std::vector<Want>& out) override { out.insert(out.end(),wants_.begin(),wants_.end()); }
    void give(int body, const planet::Tile& tile, Vec middle, const planet::Stone* s, std::size_t n) {
        Bed& b=beds_[key(body,tile)];
        b.middle=middle; b.town=0; b.lamp.clear(); b.stones.assign(s,s+n); b.ready=true; b.born=b.seen=now_;
    }
    /// The same from the bytes of a worker, Scree::grow().
    void give(gfx::Device&, int body, const planet::Tile& tile, const std::uint8_t* bytes, std::size_t size) override {
        if (size<24 || (size-24)%sizeof(planet::Stone)) return;
        Vec m;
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
        const std::string v=std::string(AIVERSE_GLSL_FRAME)+kBlock+kPlaceGlsl+airGlsl(4)+kModel+kVertex, f=std::string(AIVERSE_GLSL_FRAME)+kBlock+airGlsl(4)+kShadowGlsl+kGrain+kFragment;
        const std::string c=std::string(kBlock)+kModel+"void main() { vec3 n; vec4 s; vec3 p=stone(n,s); gl_Position=s_clip*vec4(p,1.0); }\n";
        gfx::ShaderDesc s; s.glslVertex=v.c_str(); s.glslFragment=f.c_str(); s.uniformSlots=3; s.textureSlots=7; s.label="stones";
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
        pipe_=dev.createPipeline(p);
        const std::string bv=std::string(kBlock)+kPlaceGlsl+kModel+kBedVertex, bf=std::string(kBlock)+kGrain+kBedFragment;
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
        if (f.seconds!=now_) { now_=f.seconds; wants_.clear(); wanted_=have_=0; trim(); left_=instant_ ? 1<<20 : 24; changes_=town_.changes ? town_.changes() : 0; }
        auto& v=views_[f.body];
        v.drawn=0; v.close=1e300; v.eye=f.eye;
        if (!points_.valid() || !grounds_.contains(f.body) || f.altitude>quality_.reach*planet::Scree::kLargest || (f.altitude<-1 && over_<0)) return;
        const double over=over_>=0 ? over_ : f.altitude;
        for (auto& l : v.lists) l.clear();
        const Lens lens=Lens::of(f);
        const double pixel=2*lens.wide[1]/f.height, foot=planet::length(f.eye)-over;
        const int first=planet::Scree::first(f.radius), last=planet::Scree::last(f.radius);
        for (int face=0;face<6;++face) walk(v,f,lens,pixel,foot,first,last,{face,0,0,0});
        std::vector<Instance> all;
        for (int i=0;i<kModels*kLevels;++i) {
            v.first[i]=std::uint32_t(all.size());
            all.insert(all.end(),v.lists[i].begin(),v.lists[i].end());
            v.count[i]=std::uint32_t(v.lists[i].size());
        }
        v.drawn=int(all.size());
        if (all.empty()) return;
        // One stream of vertices is all a pipeline has here, so what differs from stone to stone is read from a texture.
        const int rows=int((all.size()+kRow-1)/kRow);
        if (!v.sheet.valid() || v.rows<rows) {
            if (v.sheet.valid()) dev.destroyTexture(v.sheet);
            v.rows=rows*3/2+1;
            gfx::TextureDesc t; t.width=kRow*4; t.height=v.rows; t.format=gfx::PixelFormat::RGBA32F; t.filter=gfx::Filter::Nearest; t.label="stones in sight";
            v.sheet=dev.createTexture(t);
        }
        all.resize(std::size_t(rows)*kRow);
        dev.updateTexture(v.sheet,0,0,kRow*4,rows,all.data(),kRow*int(sizeof(Instance)));
        Block& u=v.block;
        u.sun[0]=f.sun.x; u.sun[1]=f.sun.y; u.sun[2]=f.sun.z; u.sun[3]=float(f.unit);
        if (town_.glow) { town_.glow(u.lamp); for (int i=0;i<3;++i) u.lamp[i]/=Paving::kStep; }
        u.view[0]=float(pixel); u.view[1]=float(f.radius);
    }
    double brush(int body, Vec eye, double) const override { const auto i=views_.find(body); return i==views_.end() || !i->second.drawn ? 1e300 : std::max(i->second.close-planet::length(eye-i->second.eye),0.); }
    /// By the very model that is drawn, turned and flattened as the shader does it.
    double solidHit(int body, Vec eye, Vec dir, double far) const override {
        double best=far; bool any=false;
        for (auto i=beds_.lower_bound({body,0,0,0,0});i!=beds_.end() && std::get<0>(i->first)==body;++i) {
            const Bed& b=i->second; if (!b.ready || b.seen<now_-1) continue;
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
                    const double t=planet::dot(f,h)/det; if (t>1e-4 && t<best) { best=t; any=true; }
                }
            }
        }
        return any ? best : -1;
    }
    void submit(aiverse::render::Renderer3D& r, const Frame&) override { renderer_=&r; }
    /// The eye is so many metres over the bed of the sea, below zero: it is not under water. There the stones are part of the ground's
    /// sheet, and the layer of the deep lights them with its lamp.
    void under(double overBed) { over_=overBed; }
    /// The light the ground of this body stands in.
    void light(int body, const Air& air) { views_[body].air=air; }

    void shadow(gfx::Device& dev, const Frame& f) override {
        const auto i=views_.find(f.body);
        if (i==views_.end() || !i->second.drawn || f.column.texel>.3) return;
        Block u=i->second.block;
        std::memcpy(u.clip,f.sunClip.m,sizeof u.clip);
        dev.setPipeline(cast_);
        draw(dev,i->second,u,true);
    }
    void opaque(gfx::Device& dev, const Frame& f) override {
        const auto i=views_.find(f.body);
        if (i==views_.end() || !i->second.drawn || over_>=0 || !renderer_ || !i->second.air.sheets) return;
        // On the ground, before the stones: they cover what of it lies in front of them.
        View& v=i->second;
        dev.setPipeline(under_); bindSun(*renderer_); v.air.bind(dev,4);
        v.block.view[2]=0; dev.setTexture(1,v.sheet); dev.setUniforms(0,&v.block,sizeof v.block); dev.setIndexBuffer(squares_); dev.setVertexBuffer(square_,0);
        dev.drawIndexed(6,0,0,std::uint32_t(v.drawn));
        dev.setPipeline(pipe_); bindSun(*renderer_); i->second.air.bind(dev,4);
        draw(dev,i->second,i->second.block,false);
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
    static constexpr int kModels=12, kLevels=5, kRow=256;
    struct Point { float at[4]; std::uint8_t normal[4]; };              // in radii of the stone, openness
    static Point point(const std::uint8_t* b) {
        std::int16_t p[4]; std::memcpy(p,b,8);
        Point o;
        for (int k=0;k<4;++k) { o.at[k]=p[k]/16384.f; o.normal[k]=std::uint8_t(b[8+k]^0x80); }
        return o;
    }
    struct Part { std::uint32_t index=0, count=0, point=0; };
    struct Instance { float at[4], turn[4], look[4], up[4]; };         // scene units; look: colour, plants and chance; up: of the ground; sand, depth and sky as three numbers in one
    struct Block { float sun[4], view[4], clip[16], body[3][4], lamp[4]; };
    struct Bed { Vec middle; std::vector<planet::Stone> stones; double born=0, seen=0; bool ready=false; unsigned town=0; std::vector<std::uint8_t> lamp; };       // lamp: light of the street on a stone, 255: it is not there
    using Key=std::tuple<int,int,int,int,int>;
    static Key key(int body, const planet::Tile& t) { return {body,t.face,t.level,t.x,t.y}; }
    struct View {
        std::vector<Instance> lists[kModels*kLevels];
        std::uint32_t first[kModels*kLevels]{}, count[kModels*kLevels]{};
        double close=1e300; Vec eye;                                    // metres to the nearest stone in sight, seen from there
        gfx::TextureHandle sheet; int rows=0;
        Block block{}; Air air; int drawn=0;
    };
    StonesQuality quality_;
    Part parts_[kModels*kLevels];
    struct Shape { std::vector<Vec> at; std::vector<std::uint16_t> index; } shapes_[kModels];        // the finest models, for solidHit()
    gfx::BufferHandle points_, index_, square_, squares_;
    gfx::ShaderHandle shader_, depth_, dark_, bed_; gfx::PipelineHandle pipe_, cast_, under_, sheet_;
    aiverse::render::Renderer3D* renderer_=nullptr;
    std::map<int,View> views_;
    std::map<Key,Bed> beds_;
    std::set<int> grounds_;
    std::vector<Want> wants_;
    double now_=-1; int wanted_=0, have_=0, left_=0; unsigned changes_=0; Paving town_; std::vector<Vec> near_;
    bool instant_=false; double over_=-1, ready_=-1; int readyBody_=-1;

    // Down the tree to the tiles that stand near enough to the eye. `foot`: how far from the middle of the body the ground is.
    void walk(View& v, const Frame& f, const Lens& lens, double pixel, double foot, int first, int last, const planet::Tile& t) {
        const double side=t.side(f.radius), cell=side/planet::Scree::kSide;
        // Lattices of all the levels below reach no farther than this one.
        const double reach=quality_.reach*std::min(cell,planet::Scree::kLargest);
        Vec c=t.at(.5,.5)*foot;
        double half=side*.75*std::max(1.0,foot/f.radius);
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
            if (here) { foot=planet::length(b->middle); if (f.altitude<reach) { ++have_; if (inside(lens,c-f.eye,half,cell*3)) { if (town_.changes && b->town!=changes_ && (!b->town || left_>0)) { --left_; settle(f.body,*b); } place(v,f,lens,pixel,reach,*b,t); } } }
            else { wants_.push_back({f.body,t,cell/std::max(d-half,cell)}); return; }
        }
        if (t.level<last) for (int k=0;k<4;++k) walk(v,f,lens,pixel,foot,first,last,{t.face,t.level+1,2*t.x+(k&1),2*t.y+(k>>1)});
    }
    void settle(int body, Bed& b) {
        b.town=changes_; b.lamp.assign(b.stones.size(),0); if (!changes_ || b.stones.empty()) return; double wide=0; for (const auto& s:b.stones) wide=std::max(wide,double(std::hypot(s.at[0],s.at[1],s.at[2]))); near_.clear(); town_.lamps(body,b.middle,wide+Paving::kReach,near_);
        for (std::size_t k=0;k<b.stones.size();++k) { const auto& s=b.stones[k]; const Vec at=b.middle+Vec{s.at[0],s.at[1],s.at[2]}; if (town_.what(body,planet::normalize(at))!=Paving::Wild) b.lamp[k]=255; else if (!near_.empty()) b.lamp[k]=std::uint8_t(std::min(Paving::code(Paving::light(at,near_)),254)); }
    }
    /// Whether anything of a ball may be in the picture or throw a shadow into it from `more` metres beside.
    static bool inside(const Lens& lens, Vec p, double half, double more) {
        const double z=half-planet::dot(p,lens.z), x=std::fabs(planet::dot(p,lens.x))-half, y=std::fabs(planet::dot(p,lens.y))-half, far=std::max(z,0.);
        return z>-more && x<=far*lens.wide[0]*(1+std::fabs(lens.wide[2]))+more && y<=far*lens.wide[1]*(1+std::fabs(lens.wide[3]))+more;
    }
    void place(View& v, const Frame& f, const Lens& lens, double pixel, double reach, const Bed& b, const planet::Tile& t) {
        const Vec from=b.middle-f.eye;
        const double age=instant_ ? 1 : std::clamp((now_-b.born)/.4,0.,1.);
        const float unit=float(1/f.unit);
        const double farther=reach/(planet::Scree::kLargest*.22)*(planet::Scree::kLargest/(t.side(f.radius)/planet::Scree::kSide)), wideX=lens.wide[0]*(1+std::fabs(lens.wide[2])), wideY=lens.wide[1]*(1+std::fabs(lens.wide[3]));
        for (const auto& s : b.stones) {
            if (int(room(v))>=quality_.most) return; const std::size_t k0=std::size_t(&s-b.stones.data()); const int lamp=k0<b.lamp.size() ? b.lamp[k0] : 0; if (lamp==255) continue;
            const Vec p=from+Vec{s.at[0],s.at[1],s.at[2]};
            const double dd=planet::dot(p,p), far=farther*s.size;
            if (dd>far*far) continue;
            // Beside the picture only what may throw a shadow into it.
            const double z=-planet::dot(p,lens.z), x=std::fabs(planet::dot(p,lens.x)), y=std::fabs(planet::dot(p,lens.y)), more=s.size*9;
            if (z<-more || x>std::max(z,0.)*wideX+more || y>std::max(z,0.)*wideY+more) continue;
            const double d=std::sqrt(dd), grow=std::clamp((1-d/far)/.3,0.,1.)*age;       // comes out of the ground, does not pop up
            if (grow<=.02) continue;
            v.close=std::min(v.close,std::max(d-s.size*grow*1.4,0.));
            const double r=s.size*grow, px=r/std::max(d,r)/pixel;
            const int level=px>150 ? 4 : px>55 ? 3 : px>20 ? 2 : px>7 ? 1 : 0;
            Instance i;
            const auto q=f.toScene(f.eye+p);
            i.at[0]=q.x; i.at[1]=q.y; i.at[2]=q.z; i.at[3]=float(r)*unit;
            // A stone that hardly shows hides no sky from the ground: below zero, no dark under it.
            const bool buried=s.deep/200.>planet::Scree::tall(s.kind)*.55; if (buried) i.at[3]=-i.at[3];
            const double w[4]{s.turn[0]/32767.,s.turn[1]/32767.,s.turn[2]/32767.,s.turn[3]/32767.};
            // The model's x and y in the scene; z is their cross product, so eight numbers carry the whole turn.
            const Vec ax{1-2*(w[1]*w[1]+w[2]*w[2]),2*(w[0]*w[1]+w[2]*w[3]),2*(w[0]*w[2]-w[1]*w[3])}, ay{2*(w[0]*w[1]-w[2]*w[3]),1-2*(w[0]*w[0]+w[2]*w[2]),2*(w[1]*w[2]+w[0]*w[3])};
            const auto X=f.toSceneAxis(ax), Y=f.toSceneAxis(ay);
            i.turn[0]=X.x; i.turn[1]=X.y; i.turn[2]=X.z; i.turn[3]=s.chance[0]/255.f;
            const float tall=s.kind>=planet::Scree::kFlat ? .38f : 1.f;       // its length is the height of the model
            i.up[0]=Y.x*tall; i.up[1]=Y.y*tall; i.up[2]=Y.z*tall; i.up[3]=std::floor(s.sand/2.56f)+128*std::floor(s.deep/2.f)+16384*std::floor(s.open/2.f)+2097152*float(s.dark);      // whole numbers a float keeps
            for (int k=0;k<3;++k) { const float c=s.color[k]/255.f; i.look[k]=c*c; }
            i.look[3]=float(s.green)+float(s.chance[1])/256+256*float(lamp);
            v.lists[(s.kind%kModels)*kLevels+level].push_back(i);
            ++v.drawn;
        }
    }
    static std::size_t room(const View& v) { return std::size_t(v.drawn); }
    void draw(gfx::Device& dev, View& v, Block& u, bool shade) {
        dev.setTexture(1,v.sheet); dev.setIndexBuffer(index_);
        for (int i=0;i<kModels*kLevels;++i) {
            if (!v.count[i]) continue;
            // The shadow of a small stone is one level coarser: it is read well above the stone and never falls on it. A large one is thrown by the
            // very model that is seen, or hollows between the two would lie in the shade as dark patches.
            const Part& p=parts_[shade && i%kLevels==1 ? i-1 : i];
            u.view[2]=float(v.first[i]);
            dev.setUniforms(0,&u,sizeof u); dev.setVertexBuffer(points_,p.point*sizeof(Point));
            dev.drawIndexed(p.count,p.index,0,v.count[i]);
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
float a_seen; vec4 a_at,a_turn,a_look,a_up; vec3 a_lies; float a_lamp;      // a_lies: how deep it is in the ground, radii; share of the sky; how dark the stone is
// Place in the scene; n: normal in the scene; s: place in the model in radii of the stone, openness.
vec3 stone(out vec3 n,out vec4 s) {
    int k=gl_InstanceID+int(s_view.z+0.5); ivec2 t=ivec2((k&255)*4,k>>8);
    a_at=texelFetch(tex1,t,0); a_seen=step(0.0,a_at.w); a_at.w=abs(a_at.w); a_turn=texelFetch(tex1,t+ivec2(1,0),0); a_look=texelFetch(tex1,t+ivec2(2,0),0); a_lamp=floor(a_look.w/256.0); a_look.w-=256.0*a_lamp; a_up=texelFetch(tex1,t+ivec2(3,0),0);
    float three=a_up.w,dark=floor(three/2097152.0); three-=dark*2097152.0; float sky=floor(three/16384.0); three-=sky*16384.0; float deep=floor(three/128.0); a_up.w=(three-deep*128.0)/99.0; a_lies=vec3(deep*0.01,sky/127.0,dark/7.0);
    s=a_point; vec3 m=normalize(a_normal.xyz*255.0-128.0);
    vec3 high=normalize(a_up.xyz);
    float flat_=(0.72+0.55*fract(a_look.w))*length(a_up.xyz);
    s.y*=flat_; m=normalize(m*vec3(1.0,1.0/flat_,1.0));
    mat3 r=mat3(a_turn.xyz,high,cross(a_turn.xyz,high));
    n=r*m;
    return a_at.xyz+r*s.xyz*a_at.w;
}
)";
    static constexpr const char* kVertex=R"(
out vec3 v_pos; out vec3 v_n; out vec4 v_s; out vec3 v_haze; out vec3 v_left; out vec3 v_sun; out vec3 v_sky; flat out vec4 v_look; flat out vec4 v_up; flat out vec4 v_at; flat out vec4 v_x; flat out vec3 v_lies; flat out float v_lit;
void main() {
    v_pos=stone(v_n,v_s); v_look=a_look; v_up=a_up; v_at=a_at; v_x=a_turn; v_lies=a_lies; v_lit=a_lamp;
    vec3 far=v_pos*s_sun.w,up=normalize(far+aEye.xyz);
    float mu=dot(up,aTo.xyz);
    airThrough(normalize(v_pos),length(far),v_haze,v_left);
    v_sun=airSunAt(max(length(far+aEye.xyz),aSize.x),mu)*0.31830989; v_sky=airSky(mu)*0.31830989;
    gl_Position=u_viewProj*vec4(place(v_pos),1.0);
}
)";
    static constexpr const char* kUnder=R"(
out vec2 v_flat; flat out float v_dark;
void main() {
    vec3 n; vec4 s; stone(n,s);
    vec3 high=normalize(a_up.xyz),side=cross(a_turn.xyz,high),at=a_at.xyz+high*a_at.w*(a_lies.x+0.03);
    float far=length(at)*s_sun.w,size=a_at.w*s_sun.w;
    vec3 pos=at+(a_turn.xyz*a_point.x+side*a_point.z)*a_at.w*2.0,up=normalize(pos*s_sun.w+aEye.xyz);
    float mu=dot(up,aTo.xyz); vec3 sun=airSunAt(max(length(pos*s_sun.w+aEye.xyz),aSize.x),mu)*max(mu,0.0),sky=airSky(mu);
    // Only the light of the sky is hidden here, the sun's has its own shadow. Far stones are too small to see it.
    v_dark=a_seen*0.62*dot(sky,vec3(1.0))/max(dot(sky+sun,vec3(1.0)),1e-9)*smoothstep(6.0,18.0,2.0*size/(far*s_view.x)); v_flat=a_point.xz*2.0;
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
out vec3 v_pos; out vec3 v_n; out vec4 v_s; flat out vec4 v_look; flat out vec4 v_up; flat out vec4 v_at; flat out vec4 v_x; flat out float v_deep;
void main() { v_pos=stone(v_n,v_s); v_deep=a_lies.x; v_look=a_look; v_up=a_up; v_at=a_at; v_x=a_turn; gl_Position=s_clip*vec4(place(v_pos),1.0); }
)";
    static constexpr const char* kBedFragment=R"(
in vec3 v_pos; in vec3 v_n; in vec4 v_s; flat in vec4 v_look; flat in vec4 v_up; flat in vec4 v_at; flat in vec4 v_x; flat in float v_deep;
layout(location=0) out highp vec4 o_sheet; layout(location=1) out vec4 o_marks;
void main() {
    float px=length(v_pos)*s_sun.w*s_view.x,size=v_at.w*s_sun.w,ore=step(200.0,v_look.w); vec3 N=normalize(v_n),up=normalize(v_up.xyz);
    vec3 m=v_s.xyz*size+vec3(v_x.w*13.7,v_look.w*0.37,v_x.w*5.1),g=vec3(0.0); float tone=0.0,pits=0.0,l=exp2(floor(log2(size*0.9)));
    for(int i=0;i<8;++i) { float w=smoothstep(1.6,4.5,l/px); if(w<=0.0||l<0.0006) break; vec4 q=grain(m/l+float(i)*7.3); g+=q.yzw*w*mix(0.13,0.20,ore); tone+=q.x*w*0.09; pits+=min(q.x+0.3,0.0)*w*0.25; l*=0.46; }
    mat3 r=mat3(v_x.xyz,up,cross(v_x.xyz,up)); g=r*g; g-=N*dot(g,N); N=normalize(N-g);
    float big=smoothstep(2.0,9.0,2.0*size/px); N=normalize(mix(up,N,0.4+0.6*big));
    vec3 rock=mix(vec3(0.085,0.077,0.066),v_look.rgb,0.15)*(0.65+0.8*v_x.w),base=mix(rock,vec3(0.034,0.028,0.024)*(0.8+0.5*v_x.w),ore)*clamp(1.0+tone+pits,0.4,1.7);
    float lie=smoothstep(0.62,0.93,dot(N,up)+tone*0.6)*mix(0.85,0.28,ore),foot=1.0-smoothstep(0.0,0.16,v_s.y-v_deep+tone*0.15);
    base=mix(base,v_look.rgb*0.92,clamp(max(lie,foot*0.85),0.0,0.95));
    o_sheet=vec4(base*mix(0.5,1.0,clamp(v_s.w,0.0,1.0)),-100.0);
    o_marks=vec4(normalize(vec3(dot(N,s_body[0].xyz),dot(N,s_body[1].xyz),dot(N,s_body[2].xyz)))*0.5+0.5,1.0);
}
)";
    static constexpr const char* kFragment=R"(
in vec3 v_pos; in vec3 v_n; in vec4 v_s; in vec3 v_haze; in vec3 v_left; in vec3 v_sun; in vec3 v_sky; flat in vec4 v_look; flat in vec4 v_up; flat in vec4 v_at; flat in vec4 v_x; flat in vec3 v_lies; flat in float v_lit;
layout(location=0) out vec4 o_color;
void main() {
    float far=length(v_pos)*s_sun.w,px=far*s_view.x,size=v_at.w*s_sun.w;       // metres
    vec3 N=normalize(v_n),G=N,up=normalize(v_up.xyz),v=-normalize(v_pos),sun=aTo.xyz;
    // The skin of the stone, from a third of it down to a fifth of a millimetre: always the same, finer when nearer.
    vec3 m=v_s.xyz*size+vec3(v_x.w*13.7,v_look.w*0.37,v_x.w*5.1),g=vec3(0.0); float tone=0.0,pits=0.0,l=exp2(floor(log2(size*0.9)));
    for(int i=0;i<10;++i) {
        float w=smoothstep(1.6,4.5,l/px); if(w<=0.0||l<0.0002) break;
        vec4 q=grain(m/l+float(i)*7.3);
        float cut=smoothstep(-0.55,0.05,q.x);                                    // flat faces between broken edges
        g+=q.yzw*w*(i<2?0.10:0.13)*mix(1.0,1.9*cut*(1.0-cut)*2.0,0.45); float fine=smoothstep(0.006,0.0015,l); tone+=q.x*w*(i<3?0.10:0.07+0.11*fine); pits+=min(q.x+0.35,0.0)*w*(0.16+0.24*fine);
        l*=0.46;
    }
    mat3 r=mat3(v_x.xyz,up,cross(v_x.xyz,up));
    g=r*g; g-=N*dot(g,N); N=normalize(N-g);
    // A stone of a few pixels is seen as part of the ground.
    float big=smoothstep(2.0,9.0,2.0*size/px); N=normalize(mix(up,N,0.4+0.6*big)); G=normalize(mix(up,G,0.4+0.6*big));
    // Plants colour the ground, not the stone.
    vec3 bare=mix(v_look.rgb,vec3(0.21,0.20,0.185),floor(v_look.w)/255.0);
    bare=mix(bare,vec3(dot(bare,vec3(0.3,0.5,0.2)))*vec3(0.80,0.60,0.49),v_lies.z*0.85);       // dark stone in bright dust
    vec3 base=bare*(0.72+0.66*v_x.w)*mix(vec3(1.03,1.0,0.96),vec3(0.98,1.0,1.03),fract(v_x.w*7.3))*clamp(1.0+tone,0.45,1.7);
    float lie=smoothstep(0.55,0.95,dot(N,up))*(0.25+0.6*v_up.w)*step(0.35,fract(v_look.w*7.7)),low=1.0-smoothstep(0.0,0.12,v_s.y);
    base=mix(base,v_look.rgb,clamp(max(lie,low*0.7),0.0,0.65));
    float open=mix(0.35,1.0,clamp(v_s.w,0.0,1.0))*clamp(1.0+pits,0.5,1.0)*v_lies.y;
    // Next to the ground half of the sky is hidden, under an overhang all of it.
    open*=mix(smoothstep(-0.05,0.75,v_s.y-v_lies.x)*0.65+0.35,1.0,clamp(dot(N,up),0.0,1.0)); float given=0.60+0.40*open;       // light from the ground gets where the sky does not: a dark side is never a black slit
    float nl=max(dot(N,sun),0.0)*smoothstep(-0.12,0.10,dot(G,sun)),nv=max(dot(N,v),0.0);
    // Read the shadow a little towards the sun: a small stone must not lie in its own.
    float shade=nl>0.0?sunShade(v_pos+sun*v_at.w*(1.0-smoothstep(30.0,120.0,size/px)),G):0.0;
    float disk=mix(nl,2.0*nl/(nl+nv+0.05),airy()?0.12:0.55)*smoothstep(-0.02,0.05,dot(normalize(v_pos*s_sun.w+aEye.xyz),sun));
    // What the lit ground throws back: the only light in the shade where there is no air.
    vec3 back=v_look.rgb*v_sun*max(dot(up,sun),0.0)*(0.5-0.5*dot(N,up));
    vec3 c=base*(v_sun*disk*shade*mix(1.0,open,0.35)+(v_sky*airOn(dot(N,up),v_sun,v_sky,dot(normalize(v_pos*s_sun.w+aEye.xyz),sun))+back*given/max(open,0.05)+(aTorch.x>0.0?torchLight(v_pos*s_sun.w,N)*torchShade(v_pos+normalize(aTorchAt.xyz/s_sun.w-v_pos)*v_at.w*(1.0-smoothstep(30.0,120.0,size/px)),G):vec3(0.0))+s_lamp.rgb*v_lit*(0.45+0.55*max(dot(N,up),0.0)))*open);
    o_color=vec4(rtsEncodeScene(c*v_left+v_haze),1.0);
}
)";
};
} // namespace genesis::world
