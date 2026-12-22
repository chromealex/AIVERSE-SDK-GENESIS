#pragma once
// Cities of the Earth for the viewer of worlds, docs/cities.md. One place, one city from orbit to the pavement:
//   from orbit      built-up land and the lights of the night, a map of the world and a window of 460 m a pixel
//   below 45 km     streets, water, parks and roofs drawn into ten nested sheets, 32 m to 6 cm a pixel, laid over the ground
//   below 25 km     houses that rise out of those same roofs; near by windows, true roofs, lamps, bridges
// The layer never touches the ground's shader: it reads groundDepth. It has to stand before everything that grows or drives.
//
//   auto c=std::make_unique<Cities>(earth, renderer, [&](int body) { return &views[body].air; });
//   c->ask=[](Cities::Wish w) { ... };      the page answers with world(), raster() and give()
//   c->known(cells);                        z14 cells that lie ready on the site; others are asked for only close to the ground
#include "../planet/Town.h"
#include "Ground.h"
#include "Volume.h"
#include <functional>
#include <map>

namespace genesis::world {

class Cities final : public Layer {
public:
    struct Wish { enum Kind { World, Raster, Flat, Mesh } kind=World; int a=0, b=0, detail=0; };   // Raster: row and column of 6 degrees; the rest: x and y of a cell
    std::function<void(const Wish&)> ask;
    std::size_t most=700u<<20;                      // bytes of houses and streets kept on the GPU
    bool live=true;                                 // cells that are not on the site may be asked for
    double lamps=1;                                 // brightness of the night
    int instant=0;                                  // for stills: every sheet in one frame

    Cities(int body, aiverse::render::Renderer3D& r, std::function<const Air*(int)> air) : body_(body), renderer_(r), air_(std::move(air)) {}
    const char* name() const override { return "cities"; }
    const std::string& error() const { return error_; }

    void known(const std::vector<std::array<int,2>>& cells) { for (const auto& c:cells) known_.insert({key(c[0],c[1]),true}); }
    /// Rows and columns of the window that hold anything.
    void rasters(const std::vector<std::array<int,2>>& list) { for (const auto& c:list) sheets_[c[0]*60+c[1]]; }
    void world(gfx::Device& dev, int w, int h, const std::uint8_t* rgba) {
        gfx::TextureDesc t; t.width=w; t.height=h; t.data=rgba; t.mipmaps=true; t.label="cities of the world"; drop(dev,world_); world_=dev.createTexture(t);
    }
    /// One picture of 6 degrees, 1440 a side; only red counts.
    void raster(int row, int column, int w, int h, const std::uint8_t* rgba) {
        auto& s=sheets_[row*60+column]; if (w!=kSheet || h!=kSheet) { s.missing=true; return; }
        s.share.resize(std::size_t(w)*std::size_t(h)); for (std::size_t i=0;i<s.share.size();++i) s.share[i]=rgba[4*i]; windowAt_[0]=-1;
    }
    /// A parcel of town::parcel().
    bool give(gfx::Device& dev, const std::uint8_t* bytes, std::size_t size) {
        town::Parcel p; if (size<sizeof p) return false; std::memcpy(&p,bytes,sizeof p); const auto* d=bytes+sizeof p;
        const bool flat=p.kind==2; const std::size_t a=std::size_t(p.points)*(flat ? sizeof(town::FlatVertex) : sizeof(town::Vertex)), b=std::size_t(p.index)*4, e=flat ? std::size_t(p.lights)*sizeof(town::LightVertex) : 0;
        if ((!flat && (p.kind!=1 || p.detail>2)) || p.z!=14 || size!=sizeof p+a+b+e) return false;
        auto& c=cells_[key(int(p.x),int(p.y))]; c.x=int(p.x); c.y=int(p.y); c.metres=p.metres;
        auto& s=c.part[flat ? 3 : p.detail]; free(dev,s); s.there=true; s.bytes=a+b+e; s.used=now_; held_+=s.bytes; s.born=now_;
        const auto buffer=[&](gfx::BufferType t, std::size_t n, const std::uint8_t* data) { gfx::BufferDesc q; q.type=t; q.size=n; q.data=data; return n ? dev.createBuffer(q) : gfx::BufferHandle{}; };
        s.points=buffer(gfx::BufferType::Vertex,a,d); s.index=buffer(gfx::BufferType::Index,b,d+a); s.count=p.index;
        if (flat) { s.lights=buffer(gfx::BufferType::Vertex,e,d+a+b); s.lightCount=p.lights; std::copy(p.first,p.first+town::Flat::Layers+1,s.first); for (auto& l:levels_) if (l.touches(c.x,c.y)) l.stale=true; }
        else { s.centre={p.centre[0],p.centre[1],p.centre[2]}; s.reach=p.reach; }
        return true;
    }
    /// The page could not bring it; it is not asked for again soon.
    void failed(const Wish& w) { if (w.kind==Wish::Raster) sheets_[w.a*60+w.b].missing=true; else if (w.kind!=Wish::World) cells_[key(w.a,w.b)].part[w.kind==Wish::Flat ? 3 : w.detail].asked=now_+120; }

    bool init(gfx::Device& dev) override {
        const auto fail=[&](const char* what) { error_=std::string(what)+": "+dev.lastError(); return false; };
        gfx::TextureDesc t; t.width=t.height=kSide; t.dimension=gfx::TextureDimension::Texture2DArray; t.arrayLayers=kLevels; t.renderTarget=true; t.mipLevels=1;
        t.label="streets"; color_=dev.createTexture(t); t.label="street lights"; mark_=dev.createTexture(t);
        big_=target(dev,2*kSide,2*kSide,gfx::PixelFormat::RGBA8,false,"streets, fine"); bigKind_=target(dev,2*kSide,2*kSide,gfx::PixelFormat::RGBA8,false,"street kinds, fine"); glow_=target(dev,kSide,kSide,gfx::PixelFormat::RGBA8,false,"pools of light");
        if (!color_.valid() || !mark_.valid() || !big_.valid() || !bigKind_.valid() || !glow_.valid()) return fail("cities: sheets");
        gfx::ShaderDesc d; d.uniformSlots=1; d.textureSlots=0;
        d.glslVertex=kFlatVertex; d.glslFragment=kFlatFragment; d.label="Cities flat"; flatShader_=dev.createShader(d);
        d.glslVertex=kLightVertex; d.glslFragment=kLightFragment; d.label="Cities lights"; lightShader_=dev.createShader(d);
        if (!flatShader_.valid() || !lightShader_.valid()) return fail("cities: flat shaders");
        gfx::PipelineDesc p; p.cull=gfx::CullMode::None; p.depthTest=p.depthWrite=false; p.indexType=gfx::IndexType::UInt32;
        p.shader=flatShader_; p.stride=sizeof(town::FlatVertex); p.attrs[0]={0,gfx::VertexFormat::Float2,0}; p.attrs[1]={1,gfx::VertexFormat::UByte4N,8}; p.attrCount=2; p.colorAttachmentCount=2; p.label="Cities flat"; flatPipe_=dev.createPipeline(p);
        p.shader=lightShader_; p.stride=sizeof(town::LightVertex); p.attrs[1]={1,gfx::VertexFormat::UByte4N,8}; p.attrs[2]={2,gfx::VertexFormat::UByte4N,12}; p.attrCount=3; p.colorAttachmentCount=1; p.blend=gfx::BlendMode::AdditiveUnweighted; p.label="Cities lights"; lightPipe_=dev.createPipeline(p);
        if (!flatPipe_.valid() || !lightPipe_.valid()) return fail("cities: flat pipelines");
        if (!resolve_.init(dev,"Cities resolve",{kResolve,3,1,{gfx::PixelFormat::RGBA8,gfx::PixelFormat::RGBA8}})) { error_=resolve_.error(); return false; }
        const std::string lay=std::string(AIVERSE_GLSL_FRAME)+airGlsl(3)+kShadowGlsl+kPlaceGlsl+kShared+kLay;
        if (!lay_.init(dev,"Cities laid",{lay,10,4,{gfx::PixelFormat::RGBA8},gfx::BlendMode::Premultiplied})) { error_=lay_.error(); return false; }
        const std::string v=std::string(AIVERSE_GLSL_FRAME)+kPlaceGlsl+airGlsl(1)+kShared+kHouseBlock+kHouseVertex, f=std::string(AIVERSE_GLSL_FRAME)+airGlsl(1)+kShadowGlsl+kShared+kHouseBlock+kHouse, cast=std::string(kHouseBlock)+kCast;
        d.glslVertex=v.c_str(); d.glslFragment=f.c_str(); d.uniformSlots=4; d.textureSlots=4; d.label="Cities houses"; houseShader_=dev.createShader(d);
        if (!houseShader_.valid()) return fail("cities: houses");
        d.glslVertex=cast.c_str(); d.glslFragment="void main() {}\n"; d.uniformSlots=1; d.textureSlots=0; d.label="Cities shadow"; castShader_=dev.createShader(d);
        if (!castShader_.valid()) return fail("cities: shadow");
        gfx::PipelineDesc h; h.shader=houseShader_; h.stride=sizeof(town::Vertex); h.indexType=gfx::IndexType::UInt32; h.cull=gfx::CullMode::None; h.label="Cities houses";
        h.attrs[0]={0,gfx::VertexFormat::Float3,0}; h.attrs[1]={1,gfx::VertexFormat::UByte4,12}; h.attrs[2]={2,gfx::VertexFormat::Float2,16}; h.attrs[3]={3,gfx::VertexFormat::UByte4,24}; h.attrs[4]={4,gfx::VertexFormat::UByte4,28}; h.attrs[5]={5,gfx::VertexFormat::Float2,28}; h.attrCount=5;
        // `deep` is read as the second half of a pair: there is no single float.
        h.attrs[5]={5,gfx::VertexFormat::Float2,28}; h.attrCount=6;
        housePipe_=dev.createPipeline(h);
        h.shader=castShader_; h.depthOnly=true; h.depthBiasConstant=2; h.depthBiasSlope=2.5f; h.attrCount=1; h.label="Cities shadow"; castPipe_=dev.createPipeline(h);
        if (!housePipe_.valid() || !castPipe_.valid()) return fail("cities: house pipelines");
        const std::uint8_t none[4]={0,0,0,255}; gfx::TextureDesc one; one.width=one.height=1; one.data=none; empty_=dev.createTexture(one);
        std::vector<std::uint32_t> quads; for (std::uint32_t i=0;i<kLights;++i) for (const std::uint32_t k:{0u,1u,2u,2u,1u,3u}) quads.push_back(4*i+k);
        gfx::BufferDesc b; b.type=gfx::BufferType::Index; b.size=quads.size()*4; b.data=quads.data(); quads_=dev.createBuffer(b);
        return empty_.valid() && quads_.valid();
    }

    void prepare(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_) return;
        now_=f.seconds; draw_.clear(); shown_=f.pixels>40 && air_(body_); if (!shown_) return;
        if (!world_.valid()) { if (ask && !worldAsked_) { worldAsked_=true; ask({}); } return; }
        const double R=f.radius; const Vec up=planet::normalize(f.eye);
        // The place looked at, not farther than a few heights: detail gathers there.
        const auto v=f.camera.view(); const Vec ahead=(f.turn[0]*double(v.at(2,0))+f.turn[1]*double(v.at(2,1))+f.turn[2]*double(v.at(2,2)))*-1.;
        const double sink=-planet::dot(ahead,up), high=std::max(f.altitude,1.6), way=std::min(sink>.05 ? high/sink : 1e18,high*2.2);
        const Vec focus=planet::normalize(f.eye+ahead*std::min(way,R*.3)); const double lat=planet::latitude(focus), lon=planet::longitude(focus);
        const auto [mx,my]=mercator(focus); const auto [ex,ey]=mercator(up);
        const double metres=town::kGirth*std::cos(lat*planet::kPi/180)/kCells;
        anchor(f,focus,mx,my);
        if (f.altitude<2.5e6) window(dev,lat,lon);
        const bool polar=std::fabs(lat)>80;
        // ---- which cells
        std::vector<std::pair<double,Wish>> wishes; const double pixel=2*std::tan(f.camera.fovY*.5)/f.height;
        if (f.altitude<70000 && !polar) {
            const double far=std::clamp(f.altitude*2.5+6000,6000.,70000.)/metres; const int n=int(std::ceil(far));
            for (int y=int(ey)-n;y<=int(ey)+n;++y) for (int x=int(ex)-n;x<=int(ex)+n;++x) {
                const auto k=key(x,y); const bool ready=known_.count(k)>0;
                const double dx=std::max({x-ex,ex-x-1,0.})*metres, dy=std::max({y-ey,ey-y-1,0.})*metres, side=std::hypot(dx,dy), d=std::hypot(side,f.altitude);
                if (side>far*metres || (!ready && (!live || f.altitude>4500 || side>std::min(3200.,f.altitude*1.2+1300)))) continue;
                auto& c=cells_[k]; c.x=x; c.y=y; c.metres=float(metres); c.seen=now_;
                const auto want=[&](int part, double weight) { auto& s=c.part[part]; s.used=now_; if (!s.there && now_>s.asked) wishes.push_back({weight*(1.5-(ready ? 0 : .5)),{part==3 ? Wish::Flat : Wish::Mesh,x,y,part}}); };
                if (f.altitude<45000) want(3,3e4/(d+300));
                const int part=d<1300 ? 0 : d<13000 ? 1 : 2;
                want(part,(part==2 ? .3 : 1)*2e4/(d+300));
                if (part==0) want(1,4e4/(d+300));       // stands in until the full one comes
                for (int i:{part,1,0,2}) if (c.part[i].there) { if (c.part[i].count) draw_.push_back({&c.part[i],d}); c.part[i].used=now_; break; }
            }
        }
        std::sort(draw_.begin(),draw_.end(),[](const auto& a, const auto& b) { return a.distance<b.distance; });
        std::sort(wishes.begin(),wishes.end(),[](const auto& a, const auto& b) { return a.first>b.first; });
        missing_=wishes.size(); int room=instant ? 100000 : 6; for (const auto& [w,q]:wishes) { if (!ask || room--<=0) break; auto& s=cells_[key(q.a,q.b)].part[q.kind==Wish::Flat ? 3 : q.detail]; s.asked=now_+30; ask(q); }
        trim(dev);
        // ---- the nested sheets
        const double finest=std::max(f.altitude*pixel*.5,.0); int budget=instant ? kLevels : 2; share_=missing_ ? 1./(1.+double(missing_)) : 1;
        for (int l=kLevels-1;l>=0;--l) {
            auto& s=levels_[std::size_t(l)]; const double half=.5*kSide*texel(l)/metres;
            s.live=f.altitude<45000 && !polar && texel(l)>finest*.7;
            if (!s.live) continue;
            const bool away=std::max(std::fabs(s.x-mx),std::fabs(s.y-my))>half*.22 || std::fabs(s.half/half-1)>.02;
            if ((s.stale || away) && budget>0) { --budget; s.x=mx; s.y=my; s.half=half; s.stale=!paint(dev,l,metres); s.drawn=!s.stale; if (s.stale) s.drawn=false; }
        }
        fillShared(f,pixel);
    }

    void shadow(gfx::Device& dev, const Frame& f) override {
        if (!shown_ || f.body!=body_ || draw_.empty() || f.altitude>40000) return;
        dev.setPipeline(castPipe_);
        for (const auto& d:draw_) { if (d.distance>std::max(f.altitude*8,1500.)) break; HouseBlock h=block(f,*d.part); std::memcpy(h.clip,f.sunClip.m,sizeof h.clip); put(dev,*d.part,h); }
    }

    void opaque(gfx::Device& dev, const Frame& f) override {
        if (!shown_ || f.body!=body_ || !world_.valid()) return;
        const Air* air=air_(body_); if (!air || !air->sheets) return;
        dev.setPipeline(gfx::PipelineHandle{}.id ? housePipe_ : housePipe_);
        if (!draw_.empty()) {
            renderer_.bindCustomSunFrame(); air->bind(dev,1); dev.setUniforms(3,&shared_,sizeof shared_);
            for (const auto& d:draw_) if (inView(f,*d.part)) put(dev,*d.part,block(f,*d.part));
        }
        (void)air;
    }
    /// The streets: after the bare ground, before anything stands on it.
    void lay(gfx::Device& dev, const Frame& f) {
        if (!shown_ || f.body!=body_ || !world_.valid()) return;
        const Air* air=air_(body_); if (!air || !air->sheets) return;
        lay_.use(dev); renderer_.bindCustomSunFrame(); dev.setTexture(1,f.groundDepth); dev.setTexture(2,f.groundSheet); air->bind(dev,3);
        dev.setTexture(6,color_); dev.setTexture(7,mark_); dev.setTexture(8,window_.valid() ? window_ : empty_); dev.setTexture(9,world_);
        dev.setUniforms(0,&laid_,sizeof laid_); dev.setUniforms(3,&shared_,sizeof shared_); dev.draw(3);
    }
    double ready() const override { return shown_ ? share_ : 1; }
    std::size_t bytes() const { return held_; }
    std::size_t houses() const { std::size_t n=0; for (const auto& d:draw_) n+=d.part->count/3; return n; }

    void shutdown(gfx::Device& dev) override {
        for (auto& [k,c]:cells_) for (auto& p:c.part) free(dev,p); cells_.clear();
        for (auto* t:{&color_,&mark_,&big_,&bigKind_,&glow_,&world_,&window_,&empty_}) drop(dev,*t);
        resolve_.shutdown(dev); lay_.shutdown(dev);
        for (auto* p:{&flatPipe_,&lightPipe_,&housePipe_,&castPipe_}) { if (p->valid()) dev.destroyPipeline(*p); *p={}; }
        for (auto* s:{&flatShader_,&lightShader_,&houseShader_,&castShader_}) { if (s->valid()) dev.destroyShader(*s); *s={}; }
        if (quads_.valid()) dev.destroyBuffer(quads_); quads_={};
    }

private:
    static constexpr int kLevels=10, kSide=1024, kSheet=1440, kWindow=2048;
    static constexpr std::uint32_t kLights=60000;
    static constexpr double kCells=16384;
    static double texel(int level) { return .0625*std::ldexp(1.,level); }
    static std::int64_t key(int x, int y) { return std::int64_t(y)<<20|std::int64_t(x&16383); }
    static std::pair<double,double> mercator(Vec d) { return {(planet::longitude(d)/360+.5)*kCells,(1-std::asinh(d.y/std::max(std::hypot(d.x,d.z),1e-9))/planet::kPi)*.5*kCells}; }

    struct Part { bool there=false; double asked=-1, used=0, born=0; std::size_t bytes=0; std::uint32_t count=0, lightCount=0, first[town::Flat::Layers+1]{}; Vec centre; float reach=0; gfx::BufferHandle points, index, lights; };
    struct Cell { int x=0, y=0; float metres=1; double seen=0; Part part[4]; };       // three details of the houses and the flat sheet
    struct Level { double x=-1e9, y=0, half=1; bool stale=true, drawn=false, live=false; bool touches(int cx, int cy) const { return cx+1>x-half && cx<x+half && cy+1>y-half && cy<y+half; } };
    struct Sheet6 { std::vector<std::uint8_t> share; bool asked=false, missing=false; };
    struct Shown { Part* part; double distance; };
    struct HouseBlock { float turn[3][4], offset[4], clip[16]; };
    struct Shared { float4 up, more, look; };        // up of the place, a pixel at one metre; night, lamps, seconds, radius; eye's height, haze
    struct Laid { float4 lens, x, y, z, clip, upR, east, north, at, geo, window, level[kLevels]; };

    int body_; aiverse::render::Renderer3D& renderer_; std::function<const Air*(int)> air_;
    std::string error_; double now_=0, share_=1; bool shown_=false, worldAsked_=false; std::size_t held_=0, missing_=0;
    std::map<std::int64_t,bool> known_; std::map<std::int64_t,Cell> cells_; std::map<int,Sheet6> sheets_; std::vector<Shown> draw_; std::array<Level,kLevels> levels_;
    int windowAt_[2]={-1,-1}; double windowLon_=0, windowLat_=0; std::size_t windowHas_=0;
    gfx::TextureHandle color_, mark_, big_, bigKind_, glow_, world_, window_, empty_; gfx::ShaderHandle flatShader_, lightShader_, houseShader_, castShader_; gfx::PipelineHandle flatPipe_, lightPipe_, housePipe_, castPipe_; gfx::BufferHandle quads_;
    Program resolve_, lay_; Shared shared_{}; Laid laid_{};
    double anchorX_=0, anchorY_=0;

    void free(gfx::Device& dev, Part& s) { for (auto* b:{&s.points,&s.index,&s.lights}) { if (b->valid()) dev.destroyBuffer(*b); *b={}; } if (s.there) held_-=s.bytes; s.there=false; s.bytes=0; s.count=0; }
    void trim(gfx::Device& dev) {
        while (held_>most) { Part* old=nullptr; for (auto& [k,c]:cells_) for (auto& p:c.part) if (p.there && p.used<now_ && (!old || p.used<old->used)) old=&p; if (!old) return; free(dev,*old); old->asked=-1; }
        if (cells_.size()>4000) std::erase_if(cells_,[&](const auto& c) { for (const auto& p:c.second.part) if (p.there) return false; return c.second.seen<now_-60; });
    }
    /// The frame at the place looked at. It moves in steps, so grains on the asphalt stay where they are.
    void anchor(const Frame& f, Vec focus, double mx, double my) {
        const double step=f.altitude<3e5 ? 1/64. : 8; anchorX_=std::round(mx/step)*step; anchorY_=std::clamp(std::round(my/step)*step,1.,kCells-1); (void)focus;
        const double lo=(anchorX_/kCells*2-1)*planet::kPi, la=std::atan(std::sinh(planet::kPi*(1-2*anchorY_/kCells))), R=f.radius;
        const Vec up{std::cos(la)*std::cos(lo),std::sin(la),-std::cos(la)*std::sin(lo)}, east{-std::sin(lo),0,-std::cos(lo)}, north=planet::cross(up,east), d=f.eye-up*R;
        const auto axis=[&](Vec v, double w) { const auto q=f.toSceneAxis(v); return float4{q.x,q.y,q.z,float(w)}; };
        laid_.upR=axis(up,R); laid_.east=axis(east,std::cos(la)); laid_.north=axis(north,std::sin(la));
        const double metres=town::kGirth*std::cos(la)/kCells;
        laid_.at={float(planet::dot(d,east)),float(planet::dot(d,north)),float(planet::dot(d,up)),float(1/metres)};
        const auto phase=[&](double v) { const double m=std::fmod(v*metres,256.); return float(m<0 ? m+256 : m); };
        laid_.geo={float(lo/(2*planet::kPi)+.5),float(.5-la/planet::kPi),phase(anchorX_),phase(anchorY_)};
    }
    /// The window of 460 m a pixel around the place looked at, 8.5 degrees wide.
    void window(gfx::Device& dev, double lat, double lon) {
        constexpr double k=kSheet/6.; const int cx=int(std::floor((lon+180)*k)), cy=int(std::floor((90-lat)*k)); std::size_t has=0;
        for (int r=(cy-kWindow/2)/kSheet-1;r<=(cy+kWindow/2)/kSheet;++r) for (int c=int(std::floor(double(cx-kWindow/2)/kSheet));c<=int(std::floor(double(cx+kWindow/2)/kSheet));++c) {
            const auto i=sheets_.find(r*60+(c+60)%60); if (r<0 || i==sheets_.end()) continue; if (!i->second.share.empty()) { ++has; continue; }
            if (!i->second.asked && ask) { i->second.asked=true; ask({Wish::Raster,r,(c+60)%60,0}); } }
        if (windowAt_[0]>=0 && std::abs(cx-windowAt_[0])<kWindow/8 && std::abs(cy-windowAt_[1])<kWindow/8 && has==windowHas_) return;
        const int x0=cx-kWindow/2, y0=cy-kWindow/2; std::vector<std::uint8_t> o(std::size_t(kWindow)*kWindow*4,0);
        for (int y=0;y<kWindow;++y) { const int gy=y0+y; if (gy<0 || gy>=30*kSheet) continue;
            for (int x=0;x<kWindow;) { const int gx=((x0+x)%(60*kSheet)+60*kSheet)%(60*kSheet), run=std::min(kWindow-x,kSheet-gx%kSheet); const auto i=sheets_.find(gy/kSheet*60+gx/kSheet); auto* d=&o[(std::size_t(y)*kWindow+std::size_t(x))*4];
                if (i!=sheets_.end() && !i->second.share.empty()) { const auto* s=&i->second.share[std::size_t(gy%kSheet)*kSheet+std::size_t(gx%kSheet)]; for (int q=0;q<run;++q) { d[4*q]=s[q]; d[4*q+3]=255; } }
                else if (i==sheets_.end()) for (int q=0;q<run;++q) d[4*q+3]=255;       // nothing is built there
                x+=run; } }
        gfx::TextureDesc t; t.width=t.height=kWindow; t.data=o.data(); t.mipmaps=true; t.label="built-up window"; drop(dev,window_); window_=dev.createTexture(t);
        windowAt_[0]=cx; windowAt_[1]=cy; windowHas_=has; windowLon_=x0/(60.*kSheet); windowLat_=y0/(30.*kSheet);
    }
    bool paint(gfx::Device& dev, int l, double metres) {
        const auto& s=levels_[std::size_t(l)]; const double t=texel(l); using F=town::Flat;
        struct { float at[4], more[4]; } u{};
        const auto each=[&](auto&& fn) { for (int y=int(std::floor(s.y-s.half));y<=int(std::floor(s.y+s.half));++y) for (int x=int(std::floor(s.x-s.half));x<=int(std::floor(s.x+s.half));++x) { const auto i=cells_.find(key(x,y)); if (i==cells_.end() || !i->second.part[3].there) continue;
            i->second.part[3].used=now_; u.at[0]=float((x-s.x)/s.half); u.at[1]=float((y-s.y)/s.half); u.at[2]=float(1/s.half); u.at[3]=float(metres); fn(i->second); } };
        if (!openTargets(dev,{big_,bigKind_},true,true)) return false;
        dev.setPipeline(flatPipe_);
        const auto layers=[&](const Part& p, int from, int to) { if (p.first[to]>p.first[from]) dev.drawIndexed(p.first[to]-p.first[from],p.first[from]); };
        // A known cell says so even where nothing is built: half of the alpha.
        for (int pass=0;pass<3;++pass) each([&](const Cell& c) {
            const Part& p=c.part[3]; if (!p.points.valid() || !p.index.valid()) return;
            u.more[0]=pass==0 ? .5f : 1; dev.setUniforms(0,&u,sizeof u); dev.setVertexBuffer(p.points); dev.setIndexBuffer(p.index);
            if (pass==1) { layers(p,F::Areas,F::Paths); if (t<4) layers(p,F::Paths,F::Kerbs); if (t<8) layers(p,F::Kerbs,F::Roads); layers(p,F::Roads,F::Marks); if (t<.6) layers(p,F::Marks,F::Roofs); }
            if (pass==2) { layers(p,F::Roofs,F::Crowns); if (t>=1) layers(p,F::Crowns,F::Layers); } });
        dev.endPass();
        if (!openTargets(dev,{glow_},true,true)) return false;
        dev.setPipeline(lightPipe_); dev.setIndexBuffer(quads_);
        each([&](const Cell& c) { const Part& p=c.part[3]; if (!p.lights.valid()) return; dev.setUniforms(0,&u,sizeof u); dev.setVertexBuffer(p.lights); dev.drawIndexed(std::min(p.lightCount/4,kLights)*6); });
        dev.endPass();
        if (!openTargets(dev,{color_,mark_},false,true,0,l)) return false;
        // Which cells of the sheet are known, four corners a cell: the edge of the known city melts into the window.
        struct { float at[4]; float known[64][4]; } k{}; k.at[0]=float(s.x-std::floor(s.x)); k.at[1]=float(s.y-std::floor(s.y)); k.at[2]=float(s.half); k.at[3]=16;
        const int bx=int(std::floor(s.x))-16, by=int(std::floor(s.y))-16;
        const auto there=[&](int x, int y) { const auto i=cells_.find(key(x,y)); return i!=cells_.end() && i->second.part[3].there; };
        // Corners of 32 x 32 cells in bits would need integers; a float holds four corners as tenths is not worth it: 16 x 16 around the middle is enough for the widest sheet at any latitude but the far north.
        for (int j=0;j<16;++j) for (int i=0;i<16;++i) { const int x=bx+8+i, y=by+8+j; k.known[(j*16+i)/4][(j*16+i)%4]=there(x-1,y-1) && there(x,y-1) && there(x-1,y) && there(x,y) ? 1.f : 0.f; }
        k.at[3]=8;
        resolve_.use(dev); dev.setTexture(0,big_); dev.setTexture(1,bigKind_); dev.setTexture(2,glow_); dev.setUniforms(0,&k,sizeof k); dev.draw(3); dev.endPass();
        return true;
    }
    void fillShared(const Frame& f, double pixel) {
        const auto v=f.camera.view(); const auto p=f.camera.proj(float(f.width)/float(f.height),false);
        const auto axis=[&](int r) { return float4{v.at(r,0),v.at(r,1),v.at(r,2),0}; };
        laid_.x=axis(0); laid_.y=axis(1); laid_.z=axis(2); laid_.lens={1/p.at(0,0),1/p.at(1,1),-p.at(0,2),-p.at(1,2)};
        const double n=f.camera.zNear, r=f.camera.zFar; laid_.clip={float(n*r/(r-n)),float(n/(r-n)),float(pixel),float(f.unit)};
        laid_.window={float(windowLon_),float(windowLat_),float(60.*kSheet/kWindow),float(30.*kSheet/kWindow)}; if (!window_.valid() || windowAt_[0]<0) laid_.window.z=0;
        for (int l=0;l<kLevels;++l) { const auto& s=levels_[std::size_t(l)]; laid_.level[l]={float(s.x-anchorX_),float(s.y-anchorY_),float(.5/s.half),s.live && s.drawn ? 1.f : 0.f}; }
        const auto up=f.toSceneAxis(planet::normalize(f.eye));
        // A camera in orbit is set for the lights, one in a street for the street.
        const double open=std::clamp((std::log(std::max(f.altitude,1.))-std::log(2e3))/std::log(2e5/2e3),0.,1.);
        shared_.up={up.x,up.y,up.z,float(pixel)}; shared_.more={float(lamps*(1+open*open*4)),float(std::fmod(f.seconds,4096.)),float(f.altitude),float(f.radius)}; shared_.look={float(f.unit),0,0,0};
    }
    HouseBlock block(const Frame& f, const Part& p) const {
        HouseBlock h{}; const auto col=[&](Vec v, float* o) { const auto q=f.toSceneAxis(v); o[0]=float(q.x/f.unit); o[1]=float(q.y/f.unit); o[2]=float(q.z/f.unit); };
        col({1,0,0},h.turn[0]); col({0,1,0},h.turn[1]); col({0,0,1},h.turn[2]); h.turn[0][3]=float(2*std::tan(f.camera.fovY*.5)/f.height);
        const auto o=f.toScene(p.centre); h.offset[0]=o.x; h.offset[1]=o.y; h.offset[2]=o.z; h.offset[3]=float(f.unit);
        const auto up=planet::normalize(p.centre); h.turn[1][3]=float(up.x); h.turn[2][3]=float(up.y); (void)up; return h;
    }
    static bool inView(const Frame& f, const Part& p) {
        const auto c=f.toScene(p.centre); const auto v=f.camera.view(); const float r=float(p.reach/f.unit); const float z=-(v.at(2,0)*c.x+v.at(2,1)*c.y+v.at(2,2)*c.z); if (z<-r) return false;
        const float th=std::tan(f.camera.fovY*.5f)*1.3f, as=float(f.width)/float(f.height), x=std::fabs(v.at(0,0)*c.x+v.at(0,1)*c.y+v.at(0,2)*c.z), y=std::fabs(v.at(1,0)*c.x+v.at(1,1)*c.y+v.at(1,2)*c.z);
        const float tx=th*as*(1+std::fabs(f.camera.lensShift.x)), ty=th*(1+std::fabs(f.camera.lensShift.y)); return x<z*tx+r*std::sqrt(1+tx*tx) && y<z*ty+r*std::sqrt(1+ty*ty);
    }
    static void put(gfx::Device& dev, const Part& p, const HouseBlock& h) { if (!p.count) return; dev.setUniforms(0,&h,sizeof h); dev.setVertexBuffer(p.points); dev.setIndexBuffer(p.index); dev.drawIndexed(p.count); }

    // ---- shaders: the flat sheets
    static constexpr const char* kFlatVertex=R"(
layout(std140) uniform U0 { vec4 uAt, uMore; };
layout(location=0) in vec2 a_pos; layout(location=1) in vec4 a_col; out vec4 v_col;
void main(){ v_col=a_col; gl_Position=vec4(uAt.xy+a_pos*uAt.z,0.,1.); }
)";
    static constexpr const char* kFlatFragment=R"(
in vec4 v_col; layout(location=0) out vec4 o; layout(location=1) out vec4 oKind;
void main(){ o=vec4(v_col.rgb,1.); oKind=vec4(v_col.a,0.,0.,1.); }
)";
    static constexpr const char* kLightVertex=R"(
layout(std140) uniform U0 { vec4 uAt, uMore; };
layout(location=0) in vec2 a_pos; layout(location=1) in vec4 a_how; layout(location=2) in vec4 a_power; out vec2 v_at; out vec4 v_how;
void main(){ v_at=a_how.xy*2.-1.; float r=a_how.z*63.75; v_how=vec4(a_how.w,a_power.x,r,0.); gl_Position=vec4(uAt.xy+(a_pos+v_at*r/uAt.w)*uAt.z,0.,1.); }
)";
    static constexpr const char* kLightFragment=R"(
in vec2 v_at; in vec4 v_how; layout(location=0) out vec4 o;
void main(){ float d=dot(v_at,v_at); if(d>1.) discard; float e=v_how.y*pow(1.+d*5.,-1.5)*(1.-d); o=vec4(mix(vec3(1.,.50,.17),vec3(1.,.88,.72),v_how.x)*e*.5,1.); }
)";
    static constexpr const char* kResolve=R"(
layout(std140) uniform U0 { vec4 uAt; vec4 uKnown[64]; };
uniform sampler2D tex0, tex1, tex2; in vec2 vUv; layout(location=0) out vec4 o; layout(location=1) out vec4 oMark;
float corner(ivec2 c){ if(any(lessThan(c,ivec2(0)))||any(greaterThan(c,ivec2(15)))) return 0.; int i=c.y*16+c.x; return uKnown[i>>2][i&3]; }
void main(){ ivec2 p=ivec2(gl_FragCoord.xy)*2; vec4 c=vec4(0.); float k=0.,w=0.;
  for(int i=0;i<4;i++){ ivec2 q=p+ivec2(i&1,i>>1); vec4 s=texelFetch(tex0,q,0); c+=vec4(s.rgb*s.rgb,1.)*s.a; float a=s.a*texelFetch(tex1,q,0).r; k=max(k,a); }
  vec2 g=uAt.xy+(vUv*2.-1.)*uAt.z+uAt.w; ivec2 b=ivec2(floor(g)); vec2 f=g-vec2(b); f=f*f*(3.-2.*f);
  float known=mix(mix(corner(b),corner(b+ivec2(1,0)),f.x),mix(corner(b+ivec2(0,1)),corner(b+ivec2(1,1)),f.x),f.y);
  float cover=c.a*.25; o=vec4(sqrt(c.rgb/max(c.a,.001)),max(known,cover)*.5+cover*.5); oMark=vec4(textureLod(tex2,vUv,0.).rgb,k); }
)";
    static constexpr const char* kShared=R"(
layout(std140) uniform U3 { vec4 sUp, sMore, sLook; };
float nightAt(float mu){ return smoothstep(.05,-.07,mu); }
float hash(vec2 p){ vec3 q=fract(vec3(p.xyx)*.1031); q+=dot(q,q.yzx+33.33); return fract((q.x+q.y)*q.z); }
float grain(vec2 p,float wrap){ vec2 i=floor(p),f=p-i; f=f*f*(3.-2.*f); vec2 a=mod(i,wrap),b=mod(i+1.,wrap); return mix(mix(hash(a),hash(vec2(b.x,a.y)),f.x),mix(hash(vec2(a.x,b.y)),hash(b),f.x),f.y); }
)";
    // Streets, water, parks and the far city laid over the ground.
    static constexpr const char* kLay=R"(
layout(std140) uniform U0 { vec4 uLens,uX,uY,uZ,uClip,uUp,uEast,uNorth,uAt,uGeo,uWindow,uLevel[10]; };
uniform highp sampler2D tex1; uniform highp sampler2D tex2; uniform highp sampler2DArray tex6; uniform highp sampler2DArray tex7; uniform highp sampler2D tex8; uniform highp sampler2D tex9;
in vec2 vUv; layout(location=0) out vec4 o;
bool inside(int l,vec2 c,out vec2 uv){ uv=(c-uLevel[l].xy)*uLevel[l].z+.5; vec2 e=abs(uv-.5); return uLevel[l].w>.5&&max(e.x,e.y)<.485; }
void sheet(int l,vec2 c,vec2 along,out vec4 a,out vec4 m){ a=vec4(0.); m=vec4(0.); vec2 uv=(c-uLevel[l].xy)*uLevel[l].z+.5, s=along*uLevel[l].z;
  float big=0.; for(int i=0;i<4;i++){ vec3 q=vec3(uv+s*((float(i)+.5)*.25-.5),float(l)); vec4 t=textureLod(tex6,q,0.),u=textureLod(tex7,q,0.); a+=vec4(t.rgb*t.rgb,1.)*vec2(clamp(t.a*2.-1.,0.,1.)+1e-4,t.a).xxxy; big+=clamp(t.a*2.-1.,0.,1.)+1e-4; m+=vec4(u.rgb,0.); m.a=max(m.a,u.a); }
  a.rgb/=big; a.a*=.25; m.rgb*=.25; }
void main(){
  vec2 s=(vUv*2.-1.-uLens.zw)*uLens.xy; vec3 d=normalize(uX.xyz*s.x+uY.xyz*s.y-uZ.xyz); float along=max(-dot(d,uZ.xyz),1e-4);
  float back=1.-textureLod(tex1,vUv,0.).r, t; if(back<=0.) discard;
  { float z=uClip.x/(back+uClip.y)/along; t=(z>50.?50.*exp(z/50.-1.):z)*uClip.w; }
  if(sMore.z>40000.){ vec2 h=hit(aEye.xyz,d,sMore.w); if(h.x>0.&&h.x<1e29) t=mix(t,h.x,smoothstep(40000.,90000.,sMore.z)); }
  vec3 P=d*t, q=vec3(dot(P,uEast.xyz),dot(P,uNorth.xyz),dot(P,uUp.xyz))+uAt.xyz;
  // Longitude and latitude from the anchor, exact near it: no large number is ever subtracted.
  float U=uUp.w+q.z, x=U*uEast.w-q.y*uNorth.w, dl=atan(q.x,x), rho=length(vec2(q.x,x)), dr=q.x*q.x/(rho+x+1e-6); if(x<0.) dr=rho-x;
  float df=atan(q.y-dr*uNorth.w,U+dr*uEast.w), tl=uNorth.w/uEast.w;
  float foot=t*uClip.z; vec3 up=normalize(P+aEye.xyz); float mu=dot(up,aTo.xyz), nv=max(-dot(d,up),.02), night=nightAt(mu)*sMore.x;
  vec2 c=vec2(dl*2607.5946,-(df*(1.+df*(tl*.5+df*(1.+2.*tl*tl)/6.)))/uEast.w*2607.5946);     // cells of zoom 14
  vec3 flatD=d-up*dot(d,up); float fl=length(flatD); vec2 dir=fl>1e-3?vec2(dot(flatD,uEast.xyz),-dot(flatD,uNorth.xyz))/fl:vec2(0.);
  // The far city: how much of the ground is built and how it shines at night.
  vec2 g=vec2(uGeo.x+dl/6.2831853,uGeo.y-df/3.14159265); float wide=foot/sqrt(nv);
  vec3 w=textureLod(tex9,vec2(fract(g.x),g.y),max(0.,log2(wide/4887.))).rgb; w*=w; float built=w.g, shine=w.r;
  if(uWindow.z>0.){ vec2 e=vec2(fract(g.x-uWindow.x+.25)-.25,g.y-uWindow.y)*uWindow.zw; vec2 m=abs(e-.5); float in1=smoothstep(.5,.44,max(m.x,m.y));
    if(in1>0.){ vec4 b=textureLod(tex8,e,max(0.,log2(wide/464.))); float f=b.r*b.r; in1*=b.a*smoothstep(9000.,2500.,wide); shine=mix(shine,min(shine*(.15+f)/(.15+built)+0.*f,1.)*(.25+.75*smoothstep(0.,.25,f)),in1); built=mix(built,f,in1); } }
  float sea=textureLod(tex2,vUv,0.).a; float dry=smoothstep(-6.,-.5,sea);
  vec4 a=vec4(0.),m=vec4(0.); float cover=0., known=0.; float fs=max(foot,foot/nv*.25); bool got=false; vec2 uv;
  if(sMore.z<45000.){
    vec2 smear=dir*max(foot/nv-foot,0.)*uAt.w*.9; float want=log2(max(fs*.9,.0626)/.0625); int l0=int(want);
    for(int l=l0;l<10;l++) if(inside(l,c,uv)){ sheet(l,c,smear,a,m); got=true;
      float k=l==l0?fract(want):0.; vec2 e=abs(uv-.5); k=max(k,smoothstep(.40,.485,max(e.x,e.y))); vec2 u2; if(k>0.&&l<9&&inside(l+1,c,u2)){ vec4 a2,m2; sheet(l+1,c,smear,a2,m2); a=mix(a,a2,k); m=mix(m,m2,k); } else if(l==9) a.a*=1.-k; break; }
    if(got){ float fade=smoothstep(45000.,34000.,sMore.z); known=clamp(a.a*2.,0.,1.)*fade; cover=clamp(a.a*2.-1.,0.,1.)*fade; } }
  // Built land seen from afar keeps the mean colour of roofs and streets.
  float share=min(built*1.05,.86)*dry; vec3 town=vec3(.138,.130,.117); share*=1.-known; float A=share+cover*1.; A=min(A,1.);
  vec3 base=(town*share+a.rgb*cover)/max(A,1e-4);
  float kind=m.a*255.; bool wet=kind>225.&&cover>.5;
  vec2 pm=vec2(c.x,c.y)/uAt.w+uGeo.zw;            // metres, the pattern repeats every 256
  if(foot<.6&&cover>0.&&!wet){ float near=1.-smoothstep(.15,.6,foot);
    float n=grain(pm*1.,256.)*.5+grain(pm*8.,2048.)*.5*(1.-smoothstep(.03,.12,foot)), fine=grain(pm*64.,16384.)*(1.-smoothstep(.004,.016,foot));
    float k=1.+near*(n-.42)*(kind<30.?.35:kind<100.?.55:.4)+(fine-.5)*(1.-smoothstep(.004,.016,foot))*.55; if(kind>70.&&kind<100.) base=mix(base,base*vec3(1.25,1.05,.7),grain(pm*.35,256.)*near*.5);
    if(kind>30.&&kind<60.){ vec2 j=abs(fract(pm*2.)-.5)*.5; float line=smoothstep(.012+foot,.004,.25-max(j.x,j.y)); k*=1.-line*.35*(1.-smoothstep(.02,.1,foot)); }
    base*=k; }
  float shade=sunShade(P/uClip.w,up); vec3 L,T; airThrough(d,t,L,T); vec3 sun=airSunAt(max(length(P+aEye.xyz),aSize.x),mu)*.31830989, sky=airSky(mu)*.31830989;
  vec3 e=m.rgb*known*night*2.2;                   // light of the lamps on the ground
  vec3 r=base*(sun*max(mu,0.)*shade+sky*mix(1.,.72,smoothstep(3.,.2,foot)*cover)+e);
  if(wet){ float f=.02+.98*pow(1.-nv,5.); vec3 h=normalize(aTo.xyz-d); float nh=max(dot(up,h),0.); r=vec3(.010,.022,.022)*(sun*max(mu,0.)*shade+sky+e*.5)+sky*f*1.1+sun*shade*f*pow(nh,900.)*60.+e*f*.6; }
  vec3 far=mix(vec3(1.,.62,.30),vec3(1.,.80,.56),smoothstep(.1,.9,shine))*shine*shine*.42*night*(1.-known);
  vec3 glow=far+e*.07*(1.-A);
  o=vec4(rtsEncodeScene((r*A+glow)*T+L*A),A); if(A<.002&&dot(glow,vec3(1.))<1e-5) discard; }
)";
    // ---- shaders: houses
    static constexpr const char* kHouseBlock="layout(std140) uniform U0 { vec4 hTurn[3]; vec4 hOffset; mat4 hClip; };\n";
    static constexpr const char* kCast=R"(
layout(location=0) in vec3 a_pos; void main(){ gl_Position=hClip*vec4(hOffset.xyz+mat3(hTurn[0].xyz,hTurn[1].xyz,hTurn[2].xyz)*a_pos,1.); }
)";
    static constexpr const char* kHouseVertex=R"(
layout(location=0) in vec3 a_pos; layout(location=1) in vec4 a_normal; layout(location=2) in vec2 a_way; layout(location=3) in vec4 a_tint; layout(location=4) in vec4 a_form; layout(location=5) in vec2 a_deep;
out vec3 v_pos; out vec3 v_n; out vec2 v_way; out vec3 v_haze; out vec3 v_left; out float v_tall; out vec3 v_sun; out vec3 v_sky; flat out vec4 v_tint; flat out vec4 v_form; flat out float v_kind;
void main(){ mat3 m=mat3(hTurn[0].xyz,hTurn[1].xyz,hTurn[2].xyz); vec3 s=hOffset.xyz+m*a_pos; float tall=(a_form.x+a_form.y*256.)*.1, dist=length(s)*hOffset.w;
  // A house rises out of its own roof on the street sheet while it is still smaller than a pixel or two.
  float k=smoothstep(.5,2.,tall/(dist*hTurn[0].w)); s-=sUp.xyz*tall*(1.-k)/hOffset.w;
  v_pos=s; v_n=normalize(m*(a_normal.xyz/127.-1.)); v_way=a_way; v_tall=tall; v_tint=a_tint/255.; v_form=vec4(a_form.z/40.,floor(a_form.w/16.),mod(a_form.w,16.),a_deep.y); v_kind=a_normal.w;
  float mu=dot(sUp.xyz,aTo.xyz); v_sun=airSunAt(max(length(s*hOffset.w+aEye.xyz),aSize.x),mu)*.31830989; v_sky=airSky(mu)*.31830989; airThrough(normalize(s),dist,v_haze,v_left); gl_Position=u_viewProj*vec4(place(s),1.); }
)";
    static constexpr const char* kHouse=R"(
in vec3 v_pos; in vec3 v_n; in vec2 v_way; in vec3 v_haze; in vec3 v_left; in float v_tall; in vec3 v_sun; in vec3 v_sky; flat in vec4 v_tint; flat in vec4 v_form; flat in float v_kind;
layout(location=0) out vec4 o_color;
// Share of a pixel that a row of openings covers, one in every unit from a to b.
float row(float x,float w,float a,float b){ w=max(w,1e-4); vec2 t=vec2(x-w*.5,x+w*.5), i=floor(t), s=i*(b-a)+clamp(t-i-a,0.,b-a); return (s.y-s.x)/w; }
float one(float x,float w,float a,float b){ w=max(w,1e-4); return clamp((min(x+w*.5,b)-max(x-w*.5,a))/w,0.,1.); }
void main(){
  vec3 up=sUp.xyz, n=normalize(v_n), v=-normalize(v_pos); vec2 fw=fwidth(v_way); int kind=int(v_kind+.5), use=int(v_form.y+.5), stuff=int(v_form.z+.5);
  float dist=length(v_pos)*hOffset.w, foot=dist*sUp.w, mu=dot(up,aTo.xyz), night=nightAt(mu)*sMore.x, seed=v_tint.a;
  vec3 base=v_tint.rgb*v_tint.rgb, glow=vec3(0.), mirror=vec3(0.); float open=mix(.42,1.,clamp(v_tall/16.,0.,1.)), gloss=0.;
  if(kind==0){
    float W=max(v_form.x,.3), floors=v_form.w, y=v_way.y, H=use==3||use==7?3.7:use==5?5.:use==4?4.:3.1; bool blank=W>6.2||use==8||use==9;
    // Rows of courses, panels, plaster: gone before they could shimmer.
    vec2 m=v_way*vec2(W,H); float close=1.-smoothstep(.01,.05,foot);
    if(stuff==2&&close>0.){ float r=floor(m.y/.075); vec2 b=vec2(fract(m.x/.25+mod(r,2.)*.5),fract(m.y/.075)); float line=max(step(b.x,.05),step(b.y,.14)); base*=mix(1.,mix(.82+.36*hash(vec2(r,floor(m.x/.25+mod(r,2.)*.5))),1.5,line),close*.8); }
    else base*=1.+(grain(m*1.7,4096.)-.5)*.14*(1.-smoothstep(.1,.5,foot));
    if(stuff==3||(stuff==1&&seed>.6)) base*=1.-.22*(1.-smoothstep(.05,.25,foot))*max(row(v_way.x,fw.x+.012,.0,.01),row(y,fw.y+.012,.0,.01));
    float low=y<1.&&floors>2.?1.:0.; bool shop=low>.5&&(use==4||use==3||((use==1||use==0)&&seed>.45));
    vec4 r=stuff==4?vec4(.03,.97,.05,.97):use==3||use==7?vec4(.12,.88,.24,.86):use==5?vec4(.06,.94,.62,.86):use==4?vec4(.1,.9,.1,.7):use==6?vec4(.3,.7,.15,.9):vec4(.29-.06*seed,.71+.06*seed,.27-.17*step(.62,fract(seed*7.)),.83);
    if(shop) r=vec4(.08,.92,.1,.74);
    if(!blank&&y>-.02&&y<floors+.02){
      // The glass stands back in the wall: what hides it is the reveal.
      vec3 side=normalize(cross(up,n)); float vz=max(dot(v,n),.08); vec2 back=vec2(dot(v,side),dot(v,up))/vz*(stuff==4?.03:.2)/vec2(W,H); back*=1.-smoothstep(.02,.12,foot);
      float hole=row(v_way.x,fw.x,r.x,r.y)*row(y,fw.y,r.z,r.w), glass=min(hole,row(v_way.x-back.x,fw.x,r.x,r.y)*row(y-back.y,fw.y,r.z,r.w));
      vec2 at=vec2(v_way.x-back.x,y-back.y), id=floor(at); float calm=smoothstep(.35,.9,max(fw.x,fw.y)), h=mix(hash(id+seed*91.),.5,calm), h2=mix(hash(id.yx+seed*57.),.5,calm);
      float bars=stuff==4||shop?0.:one(fract(at.x),fw.x,.48,.52)*(1.-calm)+one(fract(at.y),fw.y,r.w-.17,r.w-.14)*(1.-calm); glass*=1.-clamp(bars,0.,1.)*.9;
      vec3 re=reflect(-v,n); float fr=.04+.96*pow(1.-clamp(dot(n,v),0.,1.),5.), f=stuff==4?max(fr,.28):max(fr,.07);
      vec3 room=vec3(.022,.024,.026); float drawn=smoothstep(.45,.5,h2)*(1.-calm)+calm*.5; if(stuff!=4&&!shop&&use!=5) room=mix(room,vec3(.30,.28,.25)*(v_sky*.6+v_sun*.12),drawn*.6); else room*=v_sky+v_sun*.3;
      vec3 seen=mix(v_sky*.32+v_sun*max(mu,0.)*.06,v_sky*1.15,smoothstep(-.12,.35,dot(re,up))); float hot=pow(max(dot(re,aTo.xyz),0.),2500.);
      mirror=(seen*f+v_sun*hot*f*30.*sunShade(v_pos,n))*(stuff==4?mix(vec3(1.),base*4.,.4):vec3(1.));
      float part=use==1||use==0?.40:use==2?.34:use==3?.30:use==5?.12:use==8?.0:.25; if(shop) part=.75; float lit=mix(step(h,part),part,calm);
      vec3 lamp=mix(vec3(1.,.60,.27),stuff==4||use==3||shop?vec3(1.,.90,.74):vec3(1.,.74,.45),h2); glow=lamp*lit*(shop?.55:.30)*(.55+.9*h2)*night*glass;
      base*=1.-.45*(hole-glass)*(1.-calm); base=mix(base,room,0.); base*=1.-glass; mirror=mirror*glass+room*glass; }
    if(stuff==6&&!blank){ float iron=(one(y,fw.y,2.,2.32)+one(y,fw.y,5.,5.32))*step(4.5,floors); base=mix(base,vec3(.03),iron*.55*(1.-.5*smoothstep(.02,.2,foot))); }
    if(!blank&&floors>2.5&&stuff!=4) base*=1.-.3*one(y,fw.y+.02,floors-.14,floors-.08)-.18*one(y,fw.y+.02,.96,1.);
    if(shop) base=mix(base,mix(vec3(.05),vec3(.25,.10,.06),step(.5,fract(seed*13.)))*(.4+fract(seed*29.)),one(y,fw.y,.78,.95)*.85);
    open*=.86+.14*smoothstep(0.,1.5,v_tall); }
  else if(kind==1){ float g=grain(v_way*.9+seed*40.,4096.)*.5+grain(v_way*.17+seed*9.,4096.)*.5; base*=1.+(g-.5)*.42*(1.-smoothstep(.6,3.,foot)); base*=1.-.1*(1.-smoothstep(.02,.1,foot))*row(v_way.x*.4,fw.x*.4+.02,.0,.02); }
  else if(kind==2){ if(v_form.w>.5){ base*=1.-.16*(1.-smoothstep(.02,.1,foot))*row(v_way.x*5.,fw.x*5.,.0,.12); float hole=row(v_way.x,fw.x,.32,.68)*one(v_way.y,fw.y,.16,.74), calm=smoothstep(.35,.9,max(fw.x,fw.y)), h=mix(hash(vec2(floor(v_way.x),seed*90.)),.5,calm); base=mix(base,vec3(.32,.30,.27),row(v_way.x,fw.x,.27,.73)*one(v_way.y,fw.y,.1,.82)); base*=1.-hole; mirror=v_sky*.16*hole; glow=vec3(1.,.72,.42)*mix(step(h,.3),.3,calm)*.3*hole*night; }
    else { float c2=1.-smoothstep(.02,.12,foot); base*=1.-.35*c2*row(v_way.y*3.3,fw.y*3.3,.0,.2)-.12*c2*row(v_way.x*4.,fw.x*4.,.0,.15); base*=.88+.24*mix(hash(floor(v_way*vec2(4.,3.3))),.5,1.-c2); } }
  else if(kind==3){ if(n==n&&dot(n,up)>0.){ float w=max(v_form.w,.5); base*=1.+(grain(v_way*2.,4096.)-.5)*.2; float line=one(v_way.x,fw.x,-.07,.07)*row(v_way.y/8.,fw.y/8.,0.,.38); if(w>3.) base=mix(base,vec3(.55),line); glow=vec3(1.,.62,.3)*base*night*.55; } open=1.; }
  else if(kind==5&&seed>.99) glow=vec3(1.,.76,.46)*2.2*night*smoothstep(.2,-.4,dot(n,up));
  float nl=max(dot(n,aTo.xyz),0.), shade=nl>0.?sunShade(v_pos,n):0.; if(kind==4||kind==5) open=1.;
  vec3 light=v_sun*nl*shade*smoothstep(-.02,.04,mu)+v_sky*open*(.56+.44*dot(n,up))+(v_sun*max(mu,0.)*.5+v_sky*.4)*.16*(1.-dot(n,up))*open;
  light+=vec3(1.,.62,.32)*night*.16*exp(-v_tall/7.)*(kind==0||kind==5?1.:.2);
  vec3 c=base*light+mirror+glow; o_color=vec4(rtsEncodeScene(c*v_left+v_haze),1.); }
)";
};

} // namespace genesis::world
