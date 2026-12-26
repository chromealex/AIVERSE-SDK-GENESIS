#pragma once
// Cities of the Earth for the viewer of worlds, docs/cities.md. One place, one city from orbit to the pavement:
//   from orbit      built-up land and the lights of the night, a map of the world and a window of 460 m a pixel
//   below 130 km    ready pictures of whole blocks, 12 m a pixel, on eleven nested sheets of 128 m to 12 cm a pixel laid over the ground
//   below 9 km      streets, water, parks and roofs from the map itself on the finer of those sheets
//   below 8 km      houses that rise out of those same roofs; near by windows, true roofs, lamps, bridges
// The layer never touches the ground's shader: it reads groundDepth. It has to stand before everything that grows or drives.
//
//   auto c=std::make_unique<Cities>(earth, renderer, [&](int body) { return &views[body].air; });
//   c->ask=[](Cities::Wish w) { ... };      the page answers with world(), raster() and give()
//   c->known(cells);                        z14 cells that lie ready on the site; others are asked for only close to the ground
#include "Hearing.h"
#include "Etc.h"
#include "People.h"
#include "Street.h"
#include "../planet/Town.h"
#include "Ground.h"
#include "Pave.h"
#include "TownLight.h"
#include "Volume.h"
#include <chrono>
#include <functional>
#include <map>
#include <memory>

namespace genesis::world {

class Cities final : public Layer {
public:
    struct Wish { enum Kind { World, Raster, Over, Net, Flat, Mesh, Built, Front, Cars, Ahead } kind=World; int a=0, b=0, detail=0; };   // World: a square of the lights, 4 x 2; Built: of the built share, 2 x 1; Raster: row and column of 6 degrees; Over: x and y of 4 x 4 cells; Net: x and y at zoom 8; Ahead: a cell the camera comes to, nothing is sent back; the rest: x and y of a cell
    std::function<void(const Wish&)> ask;
    std::size_t most=320u<<20;                      // bytes of houses and streets kept on the GPU
    int side=512;                                   // of a module of a front, dots; 256 on a phone
    bool packed=false;                              // pictures of fronts and streets come as Etc.h says
    bool live=true;                                 // cells that are not on the site may be asked for
    double lamps=1;                                 // brightness of the night
    bool lean=false;                                // a phone: before init(). Half the streets' dots, models near by only, houses to 3.5 km
    int instant=0;                                  // for stills: every sheet in one frame

    Cities(int body, aiverse::render::Renderer3D& r, std::function<const Air*(int)> air) : body_(body), renderer_(r), air_(std::move(air)) {}
    const char* name() const override { return "cities"; }
    /// Which of the bodies is the Earth.
    void body(int b) { body_=b; }
    /// How green the ground between the houses is: rain by latitude, without the great deserts.
    static double green(double lat, double lon) {
        const double a=std::fabs(lat); double g=a<12 ? 1 : a<18 ? 1-(a-12)/6*.5 : a<33 ? .3 : a<42 ? .3+(a-33)/9*.6 : 1; if (lat>12 && lat<33 && lon>85) g=.9; if (lat>20 && lat<33 && lon<-75 && lon>-98) g=.8; if (lat>12 && lat<42 && lon>-17 && lon<72 && a<38) g=std::min(g,.2); return g;
    }
    int body() const { return body_; }
    const std::string& error() const { return error_; }

    void known(const std::vector<std::array<int,2>>& cells) { for (const auto& c:cells) known_.insert({key(c[0],c[1]),1}), blocks_[key(c[0]>>2,c[1]>>2)];
        // How many cells a known one lies from the edge: seen from above the ready pictures melt over that width.
        for (auto& [k,deep]:known_) { const int x=int(k&0xfffff), y=int(k>>20); deep=kMelt; for (int j=-kMelt;j<=kMelt;++j) for (int i=-kMelt;i<=kMelt;++i) if (!known_.count(key(x+i,y+j))) deep=std::min(deep,std::max(std::abs(i),std::abs(j))); } }
    /// Cells of zoom 8 with main roads and railways, town::Net.
    void nets(const std::vector<std::array<int,2>>& cells) { for (const auto& c:cells) nets_[key(c[0],c[1])]; }
    /// Railways for whoever drives on them: zoom 14 around the eye with true heights, zoom 8 of the whole Earth on the sphere; none: the cell is gone.
    /// The ground as the frame draws it, for everybody who stands on it: height over the radius along a direction.
    std::function<std::function<bool(Vec, double&, Vec*)>(const Frame&)> floor;
    const town::Drivers& drivers() const { return drivers_; }
    /// Whether the streets of the cell are there: it is drawn with its own rails and wipes the main lines of the Earth.
    bool detailed(Vec d) const {
        const double la=std::atan2(d.y,std::hypot(d.x,d.z)), lo=std::atan2(-d.z,d.x); const auto c=cells_.find(key(int(std::floor((lo/planet::kPi+1)*8192)),int(std::floor((1-std::asinh(std::tan(la))/planet::kPi)*8192))));
        return c!=cells_.end() && c->second.part[3].there;
    }
    std::function<void(int z, int x, int y, const std::vector<town::RailLine>&)> onTracks;
    /// For the forest and the stones: a house, a road or water of the map stands at this direction. False where no cell is loaded; `changes` grows when one comes or goes.
    bool taken(Vec direction) const { const auto [x,y]=mercator(direction); const auto i=cells_.find(key(int(std::floor(x)),int(std::floor(y)))); return i!=cells_.end() && i->second.mask.taken(direction); }
    unsigned changes=0, lit=0;      // lit grows when the lamps of a street come or go
    /// The share of built ground by the raster, 0..1.
    double builtAt(Vec direction) const {
        const double x=std::fmod(planet::longitude(direction)+540,360)/6*kSheet-.5, y=(90-planet::latitude(direction))/6*kSheet-.5; const int c=std::clamp(int((x+.5)/kSheet),0,59), l=std::clamp(int((y+.5)/kSheet),0,29); const auto i=sheets_.find(l*60+c); if (i==sheets_.end() || i->second.share[0].empty()) return 0;
        const double u=std::clamp(x-c*double(kSheet),0.,kSheet-1.001), v=std::clamp(y-l*double(kSheet),0.,kSheet-1.001); const int a=int(u), b=int(v); const auto at=[&](int q, int w) { return i->second.share[0][std::size_t(w)*std::size_t(kSheet)+std::size_t(q)]/255.; };
        const double f=(at(a,b)*(a+1-u)+at(a+1,b)*(u-a))*(b+1-v)+(at(a,b+1)*(a+1-u)+at(a+1,b+1)*(u-a))*(v-b); return f*f;
    }
    /// Paved, built or wet; a lawn; among houses; or nothing of a town. Where a town stands close, the street shader paves the gaps of the map too.
    int ground(Vec direction) const { const auto [x,y]=mercator(direction); const auto i=cells_.find(key(int(std::floor(x)),int(std::floor(y)))); if (i==cells_.end()) return 0; const auto& m=i->second.mask; return m.is(direction,town::Mask::Hard) ? 1 : m.is(direction,town::Mask::Lawn) ? 2 : builtAt(direction)>.27 ? 1 : m.taken(direction) ? 3 : 0; }
    /// Heads of the street lamps within reach of a place, metres from the centre of the body; how bright they are now.
    void lampsNear(Vec at, double reach, std::vector<Vec>& out) const { for (const auto& [k,c]:cells_) if (c.near) for (const auto& s:*c.near) if (s.there && planet::length(s.centre-at)<s.reach+reach) { for (const auto& t:s.stands) if (t.kind==town::Lamp || t.kind==town::Lantern) {      // where the models of tools/street/things.py have their light
        const Vec foot=s.centre+Vec{t.at[0],t.at[1],t.at[2]}; if (planet::length(foot-at)>reach+9) continue; const Vec up=planet::normalize(Vec{double(t.up[0]),double(t.up[1]),double(t.up[2])}), ahead=planet::normalize(Vec{double(t.ahead[0]),double(t.ahead[1]),double(t.ahead[2])});
        if (const Vec p=t.kind==town::Lamp ? foot+up*8.3+ahead*1.6 : foot+up*3.75; planet::length(p-at)<reach) out.push_back(p); } } }
    float lampGlow=0;
    /// How much of the ground under the eye is street and house, 0..1: a camera is set for that, not for a lawn.
    double paved(Vec eye, double altitude, double radius) const {
        const Vec up=planet::normalize(eye), east=planet::normalize(planet::cross({0,1,0},up)), north=planet::cross(up,east); const double step=std::clamp(altitude*.3,25.,600.)/radius; int n=0;
        for (int j=-3;j<=3;++j) for (int i=-3;i<=3;++i) n+=taken(planet::normalize(up+east*(i*step)+north*(j*step))); return n/49.;
    }
    /// Single trees (town::Tree) near a direction, body axes, metres from the centre, on the ground.
    template <class F> void trees(Vec direction, double metres, F&& each) const { const Vec p=planet::normalize(direction); for (const auto& [k,c]:cells_) for (const auto& t:c.trees) { const Vec d=t.at-p*planet::length(t.at); if (planet::dot(d,d)<metres*metres) each(t); } }
    /// Rows and columns of the window that hold anything.
    void rasters(const std::vector<std::array<int,2>>& list) { for (const auto& c:list) sheets_[c[0]*60+c[1]]; }
    /// A square of the whole Earth, one byte a texel, square roots: lights (8192 x 4096) or the built share (4096 x 2048).
    void world(gfx::Device& dev, Wish::Kind kind, int a, int b, int side, const std::uint8_t* bytes) {
        const bool built=kind==Wish::Built; auto& t=built ? builtWorld_ : world_; const int across=built ? 2 : 4, down=built ? 1 : 2; if (a<0 || b<0 || a>=across || b>=down) return;
        // A phone's picture of the whole Earth has seven hundred dots across, and the towns have squares of their own: half the side will do.
        std::vector<std::uint8_t> half; if (lean && side%2==0) { half.resize(std::size_t(side)*side/4); for (int y=0;y<side/2;++y) for (int x=0;x<side/2;++x) { const auto* p=bytes+std::size_t(2*y)*side+2*x; half[std::size_t(y)*(side/2)+x]=std::uint8_t((p[0]+p[1]+p[side]+p[side+1]+2)/4); } bytes=half.data(); side/=2; }
        if (!t.valid()) { worldSide_[built]=side; gfx::TextureDesc d; d.width=across*side; d.height=down*side; d.format=gfx::PixelFormat::R8; d.mipmaps=true; d.label=built ? "built land of the world" : "lights of the world"; t=dev.createTexture(d); }
        if (side==worldSide_[built]) dev.updateTexture(t,a*side,b*side,side,side,bytes,side);
        worldHas_|=1u<<(built ? 8+a : b*4+a);
    }
    /// The built share in a square of 6 degrees, 1440 a side, one byte a pixel, square roots.
    void raster(int row, int column, int w, int h, const std::uint8_t* bytes) {
        auto& s=sheets_[row*60+column]; if (w!=kSheet || h!=kSheet) { s.missing=true; return; }
        s.share[0].assign(bytes,bytes+std::size_t(w)*std::size_t(h));
        for (int m=1;m<3;++m) { const std::size_t n=std::size_t(kSheet>>m); s.share[m].resize(n*n); const auto& f=s.share[m-1]; for (std::size_t y=0;y<n;++y) for (std::size_t x=0;x<n;++x) { double q=0; for (int k=0;k<4;++k) { const double v=f[(2*y+std::size_t(k>>1))*2*n+2*x+std::size_t(k&1)]; q+=v*v; } s.share[m][y*n+x]=std::uint8_t(std::sqrt(q*.25)+.5); } }
        s.used=now_; windowAt_[0]=-1; ++changes;
    }
    /// A picture of tools/cities/overview: 512 x 1024.
    void over(gfx::Device& dev, int x, int y, int w, int h, const std::uint8_t* rgba) {
        const auto i=blocks_.find(key(x,y)); if (i==blocks_.end() || w!=512 || h!=1024) return; auto& b=i->second;
        gfx::TextureDesc t; t.width=t.height=512; t.mipmaps=true; t.label="city from above"; t.data=rgba; drop(dev,b.color); b.color=dev.createTexture(t); t.data=rgba+512*512*4; drop(dev,b.light); b.light=dev.createTexture(t);
        for (int l=kFar;l<kLevels;++l) levels_[std::size_t(l)].stale=true;
    }
    /// A parcel of town::parcel().
    bool give(gfx::Device& dev, const std::uint8_t* bytes, std::size_t size) {
        town::Parcel p; if (size<sizeof p) return false; std::memcpy(&p,bytes,sizeof p); const auto* d=bytes+sizeof p;
        const bool flat=p.kind==2;
        if (p.kind==3) {
            const auto i=nets_.find(key(int(p.x),int(p.y))); const std::size_t a=std::size_t(p.points)*sizeof(town::FlatVertex), b=std::size_t(p.index)*4; if (i==nets_.end() || p.z!=8 || size!=sizeof p+a+b+p.rails) return false;
            auto& n=i->second; free(dev,n.part); auto& s=n.part; s.there=true; s.bytes=a+b; s.used=now_; held_+=s.bytes; s.count=p.index; std::copy(p.first,p.first+town::Net::Layers+1,s.first);
            gfx::BufferDesc q; q.type=gfx::BufferType::Vertex; q.size=a; q.data=d; if (a) s.points=dev.createBuffer(q); q.type=gfx::BufferType::Index; q.size=b; q.data=d+a; if (b) s.index=dev.createBuffer(q);
            for (auto& l:levels_) l.stale=true;
            if (onTracks) onTracks(8,int(p.x),int(p.y),town::railLines(d+a+b,p.rails)); return true;
        }
        const std::size_t a=std::size_t(p.points)*(flat ? sizeof(town::FlatVertex) : sizeof(town::Vertex)), b=std::size_t(p.index)*4, e=flat ? std::size_t(p.lights)*sizeof(town::LightVertex) : 0;
        const bool near=!flat && p.detail==0;
        if ((!flat && (p.kind!=1 || p.detail>2)) || p.z!=(near ? 16u : 14u) || size!=sizeof p+a+b+e+p.stands*sizeof(town::Stand)+std::size_t(p.lanes)*(flat ? sizeof(town::Flow) : sizeof(town::Lane))+p.tracks+(flat ? p.rails+p.trees*sizeof(town::Tree)+town::Mask::bytes(int(p.mask)) : 0)) return false;
        const auto at=near ? key(int(p.x>>2),int(p.y>>2)) : key(int(p.x),int(p.y)); auto& c=cells_[at]; c.x=int(p.x>>(near ? 2 : 0)); c.y=int(p.y>>(near ? 2 : 0)); c.metres=p.metres;
        if (near && !c.near) c.near=std::make_unique<std::array<Part,16>>();
        auto& s=near ? (*c.near)[(p.y&3)*4+(p.x&3)] : c.part[flat ? 3 : p.detail]; free(dev,s); s.there=true; s.bytes=a+b+e; s.used=now_; held_+=s.bytes; s.born=now_;
        const auto buffer=[&](gfx::BufferType t, std::size_t n, const std::uint8_t* data) { gfx::BufferDesc q; q.type=t; q.size=n; q.data=data; return n ? dev.createBuffer(q) : gfx::BufferHandle{}; };
        s.points=buffer(gfx::BufferType::Vertex,a,d); s.index=buffer(gfx::BufferType::Index,b,d+a); s.count=p.index;
        if (flat) { s.lights=buffer(gfx::BufferType::Vertex,e,d+a+b); s.lightCount=p.lights; std::copy(p.first,p.first+town::Flat::Layers+1,s.first); for (auto& l:levels_) if (l.touches(c.x,c.y)) l.stale=true; const auto* t=d+a+b+e; if (onTracks) onTracks(14,c.x,c.y,town::railLines(t,p.rails));
            c.trees.resize(p.trees); if (p.trees) std::memcpy(c.trees.data(),t+p.rails,p.trees*sizeof(town::Tree)); c.mask=town::Mask(p.x,p.y,14,int(p.mask),t+p.rails+p.trees*sizeof(town::Tree)); s.told=true; ++changes;
            s.centre={p.centre[0],p.centre[1],p.centre[2]}; s.reach=p.reach; s.flowCount=p.lanes*6; if (p.lanes) { std::vector<town::Flow> l(p.lanes); std::memcpy(l.data(),t+p.rails+p.trees*sizeof(town::Tree)+town::Mask::bytes(int(p.mask)),p.lanes*sizeof(town::Flow)); const std::vector<town::Flow> six=corners(l); s.flow=buffer(gfx::BufferType::Vertex,six.size()*sizeof(town::Flow),reinterpret_cast<const std::uint8_t*>(six.data())); s.bytes+=six.size()*sizeof(town::Flow); held_+=six.size()*sizeof(town::Flow); } }
        else { s.centre={p.centre[0],p.centre[1],p.centre[2]}; s.reach=p.reach; std::copy(p.part,p.part+19,s.squares); std::copy(&p.ball[0][0],&p.ball[0][0]+64,&s.ball[0][0]); s.stands.resize(p.stands); if (p.stands) std::memcpy(s.stands.data(),d+a+b,p.stands*sizeof(town::Stand)); s.lanes.resize(p.lanes); if (p.lanes) std::memcpy(s.lanes.data(),d+a+b+p.stands*sizeof(town::Stand),p.lanes*sizeof(town::Lane)); s.tracks=town::trackList(d+a+b+p.stands*sizeof(town::Stand)+p.lanes*sizeof(town::Lane),p.tracks);
            if (near && light_.on) { s.light=std::int64_t(p.y)<<20|std::int64_t(p.x); std::vector<town::Vertex> v(p.points); std::vector<std::uint32_t> i(p.index); if (a) std::memcpy(v.data(),d,a); if (b) std::memcpy(i.data(),d+a,b); light_.take(s.light,s.centre,v.data(),v.size(),i.data(),i.size()); light_.lamps(s.light,s.stands); } if (near) ++lit; }
        return true;
    }
    /// index.bin of the files on the site: "CTI1", three counts, then cells (two u16), nets and squares of the window (two bytes each).
    bool file(gfx::Device&, const std::uint8_t* p, std::size_t size) override {
        std::uint32_t n[3]; if (size<16 || std::memcmp(p,"CTI1",4)) return false; std::memcpy(n,p+4,12); if (size!=16+4*std::size_t(n[0])+2*std::size_t(n[1])+2*std::size_t(n[2])) return false; p+=16;
        std::vector<std::array<int,2>> a, b, c; for (std::uint32_t i=0;i<n[0];++i,p+=4) a.push_back({p[0]|p[1]<<8,p[2]|p[3]<<8}); for (std::uint32_t i=0;i<n[1];++i,p+=2) b.push_back({p[0],p[1]}); for (std::uint32_t i=0;i<n[2];++i,p+=2) c.push_back({p[0],p[1]});
        known(a); nets(b); rasters(c); return true;
    }
    /// The workers bring everything: a wish goes as a tile whose face is its kind, level its detail, x and y its place.
    void wants(std::vector<Want>& list) override { for (const auto& [w,q]:open_) list.push_back({body_,{int(q.kind),q.detail,q.a,q.b},w*.05}); }
    void give(gfx::Device& dev, int, const planet::Tile& t, const std::uint8_t* bytes, std::size_t size) override {
        const Wish w{Wish::Kind(t.face),t.x,t.y,t.level}; if (w.kind==Wish::Ahead) { ahead_[key(w.a,w.b)*2+std::uint64_t(w.detail)]=now_; return; } const auto side=std::size_t(std::lround(std::sqrt(double(size)))); if (w.kind==Wish::Front) { if (packed ? size==2*etcSize(this->side) : size==std::size_t(side)*std::size_t(side)*8) front(dev,w.a,bytes); else failed(w); return; }
        if (w.kind==Wish::Cars) { if (!cars(dev,w,bytes,size)) failed(w); return; }
        if (size && (w.kind==Wish::World || w.kind==Wish::Built) && side*side==size) return world(dev,w.kind,w.a,w.b,int(side),bytes);
        if (size==std::size_t(kSheet*kSheet) && w.kind==Wish::Raster) return raster(w.a,w.b,kSheet,kSheet,bytes);
        if (size==512*1024*4 && w.kind==Wish::Over) return over(dev,w.a,w.b,512,1024,bytes);
        if (w.kind<Wish::Net || w.kind>Wish::Mesh || !give(dev,bytes,size)) failed(w);
    }
    /// What stands in the streets, tools/street: models, then twelve pictures, then the people.
    bool cars(gfx::Device& dev, const Wish& w, const std::uint8_t* p, std::size_t size) { return !w.a ? street_.models(dev,p,size) : w.a>Street::kPictures ? people_.models(dev,p,size) : street_.picture(dev,w.a-1,p,size); }
    /// One module of a front, tools/blender/facades.py: 512 x 512 of `look`, then of `form`, four bytes each.
    void front(gfx::Device& dev, int layer, const std::uint8_t* bytes) {
        if (layer<0 || layer>=kFronts || frontHas_>>layer&1) return;
        if (packed) {      // no wall shows them before all are here
            if (!stack_.on()) stack_.start(side,kFronts); if (!stack_.put(layer,bytes,2*etcSize(side))) return;
            frontHas_|=1ull<<layer; if (frontHas_!=(1ull<<kFronts)-1) return;
            gfx::TextureHandle t[2]{frontLook_,frontForm_}; if (!stack_.build(dev,now_,t,"fronts, packed")) error_="cities: fronts"; frontLook_=t[0]; frontForm_=t[1]; stack_.stop();
            return;
        }
        if (!frontLook_.valid()) {
            gfx::TextureDesc t; t.dimension=gfx::TextureDimension::Texture2DArray; t.width=t.height=side; t.arrayLayers=kFronts; t.mipLevels=side==512 ? 10 : 9; t.label="fronts"; frontLook_=dev.createTexture(t); t.label="fronts, form"; frontForm_=dev.createTexture(t);
            gfx::TextureViewDesc v; v.dimension=t.dimension; v.mipLevelCount=t.mipLevels; v.arrayLayerCount=kFronts; frontView_[0]=dev.createTextureView(frontLook_,v); frontView_[1]=dev.createTextureView(frontForm_,v);
            gfx::SamplerDesc s; s.addressU=s.addressV=gfx::SamplerAddressMode::Repeat; s.maxAnisotropy=8; frontSampler_=dev.createSampler(s);
        }
        for (int i=0;i<2;++i) {
            const std::size_t half=std::size_t(side)*std::size_t(side)*4; std::vector<std::uint8_t> a(bytes+std::size_t(i)*half,bytes+std::size_t(i+1)*half); int n=side;
            for (int level=0;level<10;++level,n/=2) {
                gfx::TextureUploadDesc u; u.mipLevel=level; u.arrayLayer=layer; u.width=u.height=n; u.rowPitchBytes=n*4; u.data=a.data(); if (!dev.updateTextureRegion(i ? frontForm_ : frontLook_,u)) { error_="cities: fronts"; return; }
                if (n==1) break; const auto m=std::size_t(n), h=m/2; std::vector<std::uint8_t> b(h*h*4); for (std::size_t y=0;y<h;++y) for (std::size_t x=0;x<h;++x) for (std::size_t q=0;q<4;++q) b[(y*h+x)*4+q]=std::uint8_t((a[(2*y*m+2*x)*4+q]+a[(2*y*m+2*x+1)*4+q]+a[((2*y+1)*m+2*x)*4+q]+a[((2*y+1)*m+2*x+1)*4+q]+2)/4); a=std::move(b);
            }
        }
        frontHas_|=1ull<<layer;
    }
    /// The cells the camera comes to. Their map and heights are a chain of a dozen answers of the net, seconds in all, so the workers fetch them
    /// while it is still on its way: at the start of a flight, or once the hand holds over a place from sixty kilometres. From higher up only
    /// the directories of the map are read, one worker after another. Wishes of the picture come first, and none of this counts as missing.
    void early(const Frame& f, double mx, double my) {
        const bool flies=now_-bound.at<1; double x=mx, y=my; if (flies) std::tie(x,y)=mercator(bound.to); else if (f.altitude<kLive || f.altitude>1.5e6) { still_=now_; return; }
        const bool whole=flies || f.altitude<6e4; const double grain=whole ? 1 : 64; if (!flies && (std::floor(x/grain)!=std::floor(stillX_/grain) || std::floor(y/grain)!=std::floor(stillY_/grain))) { stillX_=x; stillY_=y; still_=now_; }
        if (!flies && now_-still_<.4) return; std::erase_if(ahead_,[&](const auto& a) { return now_-a.second>120; });
        std::vector<std::pair<double,Wish>> all; const auto add=[&](int cx, int cy, int part, double d) { if (cy>=0 && cy<int(kCells) && !ahead_.count(key(cx&(int(kCells)-1),cy)*2+std::uint64_t(part))) all.push_back({d,{Wish::Ahead,cx&(int(kCells)-1),cy,part}}); };
        const int ix=int(std::floor(x)), iy=int(std::floor(y));
        if (whole) { const double reach=lean ? .5 : 1; for (int j=-1;j<=1;++j) for (int i=-1;i<=1;++i) { const double d=std::max(std::fabs(ix+i+.5-x),std::fabs(iy+j+.5-y))-.5; if (d<reach && (live || known_.count(key(ix+i,iy+j)))) add(ix+i,iy+j,1,std::max(d,0.)); } }
        else if (live) for (int i=0;i<8;++i) add(ix&~63,(iy&~63)|i,0,i);
        std::sort(all.begin(),all.end(),[](const auto& a, const auto& b) { return a.first<b.first; }); if (all.size()>4) all.resize(4);
        for (const auto& [d,w]:all) open_.push_back({1e-3/(1+d),w});
        // The plain houses of the place are built on the way, so that they stand when the camera comes.
        if (flies) for (int j=-1;j<=1;++j) for (int i=-1;i<=1;++i) {
            const double d=std::max({std::fabs(ix+i+.5-x),std::fabs(iy+j+.5-y),.5})-.5; const int cx=(ix+i)&(int(kCells)-1), cy=iy+j; if (d>=(lean ? .5 : 1) || cy<0 || cy>=int(kCells) || (!known_.count(key(cx,cy)) && !ahead_.count(key(cx,cy)*2+1))) continue;
            const auto c=cells_.find(key(cx,cy)); if (c==cells_.end() || (!c->second.part[2].there && !c->second.part[1].there && now_>c->second.part[2].asked)) open_.push_back({1/(1+d),{Wish::Mesh,cx,cy,2}});
        }
    }
    struct { Vec to; double at=-1e9; } bound;      // where a flight ends, and when that was said last
    /// The page could not bring it; it is asked for again later each time, a piece of a town at first in three seconds: a net that stumbled once is no
    /// reason to look at a bare field for two minutes.
    void failed(const Wish& w) { if (w.kind==Wish::Ahead) return; if (w.kind==Wish::Front) frontAsked_=now_+60; else if (w.kind==Wish::Cars) carsAsked_=now_+60; else if (w.kind==Wish::Raster) sheets_[w.a*60+w.b].missing=true; else if (w.kind==Wish::Net) nets_[key(w.a,w.b)].part.asked=now_+120; else if (w.kind==Wish::Over) blocks_[key(w.a,w.b)].asked=now_+120; else if (w.kind==Wish::World || w.kind==Wish::Built) worldAsked_[w.kind==Wish::Built ? 8+w.a : w.b*4+w.a]=now_+60; else { auto& s=part(w); s.asked=now_+std::min(120.,3.*double(1<<std::min(s.failed++,6))); } }

    bool init(gfx::Device& dev) override {
        const auto fail=[&](const char* what) { error_=std::string(what)+": "+dev.lastError(); return false; };
        if (!paper(dev,false)) return fail("cities: sheets");
        gfx::ShaderDesc d; d.uniformSlots=1; d.textureSlots=0;
        d.glslVertex=kFlatVertex; d.glslFragment=kFlatFragment; d.label="Cities flat"; flatShader_=dev.createShader(d);
        d.glslVertex=kLightVertex; d.glslFragment=kLightFragment; d.label="Cities lights"; lightShader_=dev.createShader(d);
        if (!flatShader_.valid() || !lightShader_.valid()) return fail("cities: flat shaders");
        gfx::PipelineDesc p; p.cull=gfx::CullMode::None; p.depthTest=p.depthWrite=false; p.indexType=gfx::IndexType::UInt32;
        p.shader=flatShader_; p.stride=sizeof(town::FlatVertex); p.attrs[0]={0,gfx::VertexFormat::Float2,0}; p.attrs[1]={1,gfx::VertexFormat::UByte4N,8}; p.attrCount=2; p.colorAttachmentCount=2; p.label="Cities flat"; flatPipe_=dev.createPipeline(p);
        p.shader=lightShader_; p.stride=sizeof(town::LightVertex); p.attrs[1]={1,gfx::VertexFormat::UByte4N,8}; p.attrs[2]={2,gfx::VertexFormat::UByte4N,12}; p.attrCount=3; p.colorAttachmentCount=1; p.blend=gfx::BlendMode::AdditiveUnweighted; p.label="Cities lights"; lightPipe_=dev.createPipeline(p);
        d.glslVertex=kLineVertex; d.glslFragment=kLineFragment; d.label="Cities roads"; lineShader_=dev.createShader(d); if (!lineShader_.valid()) return fail("cities: road shader");
        p.shader=lineShader_; p.stride=sizeof(town::FlatVertex); p.attrs[1]={1,gfx::VertexFormat::UByte4N,8}; p.attrCount=2; p.colorAttachmentCount=2; p.blend=gfx::BlendMode::Opaque; p.label="Cities roads"; linePipe_=dev.createPipeline(p);
        if (!linePipe_.valid() || !flatPipe_.valid() || !lightPipe_.valid()) return fail("cities: flat pipelines");
        if (!resolve_.init(dev,"Cities resolve",{kResolve,3,1,{gfx::PixelFormat::RGBA8,gfx::PixelFormat::RGBA8}})) { error_=resolve_.error(); return false; }
        if (!over_.init(dev,"Cities from above",{kOver,2,1,{gfx::PixelFormat::RGBA8,gfx::PixelFormat::RGBA8}})) { error_=over_.error(); return false; }
        const std::string lay=std::string(AIVERSE_GLSL_FRAME)+airGlsl(3)+kShadowGlsl+kPlaceGlsl+TownLight::glsl(13,14)+kShared+pave(lean)+kLay;
        if (!lay_.init(dev,"Cities laid",{lay,15,5,{gfx::PixelFormat::RGBA8},gfx::BlendMode::Premultiplied})) { error_=lay_.error(); return false; }
        if (!whole_.init(dev,"Cities, where the ground is hidden",{std::string(AIVERSE_GLSL_FRAME)+airGlsl(3)+kShadowGlsl+kPlaceGlsl+"#define WHOLE\n"+kShared+kLay,15,5,{gfx::PixelFormat::RGBA8}})) { error_=whole_.error(); return false; }
        if (lean && !spread_.init(dev,"Cities from afar",{std::string(AIVERSE_GLSL_FRAME)+airGlsl(3)+kPlaceGlsl+kShared+kSpread,11,5,{gfx::PixelFormat::RGBA8},gfx::BlendMode::Premultiplied})) { error_=spread_.error(); return false; }
        if (lean && !thin_.init(dev,"Cities from above the houses",{std::string(AIVERSE_GLSL_FRAME)+brief(airGlsl(3))+kShadowGlsl+kPlaceGlsl+"#define THIN\n"+kShared+kLay,13,5,{gfx::PixelFormat::RGBA8},gfx::BlendMode::Premultiplied})) { error_=thin_.error(); return false; }
        if (lean && !mid_.init(dev,"Cities over the roofs",{std::string(AIVERSE_GLSL_FRAME)+brief(airGlsl(3))+kShadowGlsl+kPlaceGlsl+"#define MID\n"+kShared+kLay,13,5,{gfx::PixelFormat::RGBA8},gfx::BlendMode::Premultiplied})) { error_=mid_.error(); return false; }
        // The kerb is ground too: a low step under the same streets, painted by the same shader. A phone goes without: one more long shader to build.
        if (!lean) { const std::string low=std::string(AIVERSE_GLSL_FRAME)+kPlaceGlsl+kKerbVertex, stone=std::string(AIVERSE_GLSL_FRAME)+"#define KERB\n"+airGlsl(3)+kShadowGlsl+kPlaceGlsl+TownLight::glsl(13,14)+kShared+pave(lean)+kLay;
        d.glslVertex=low.c_str(); d.glslFragment=stone.c_str(); d.uniformSlots=5; d.textureSlots=15; d.label="Cities kerbs"; kerbShader_=dev.createShader(d); if (!kerbShader_.valid()) return fail("cities: kerbs");
        { gfx::PipelineDesc q; q.shader=kerbShader_; q.cull=gfx::CullMode::None; q.indexType=gfx::IndexType::UInt16; q.stride=4; q.attrs[0]={0,gfx::VertexFormat::UByte4,0}; q.attrCount=1; q.label="Cities kerbs"; kerbPipe_=dev.createPipeline(q); if (!kerbPipe_.valid()) return fail("cities: kerbs");
          std::uint8_t at[20][4]{}; std::uint16_t order[30]; for (int i=0;i<5;++i) for (int k=0;k<4;++k) at[i*4+k][0]=std::uint8_t(k&1), at[i*4+k][1]=std::uint8_t(i), at[i*4+k][2]=std::uint8_t(k>>1); for (int i=0;i<5;++i) for (int k=0;k<6;++k) order[i*6+k]=std::uint16_t(i*4+std::array<int,6>{0,1,2,2,1,3}[std::size_t(k)]);
          gfx::BufferDesc b; b.type=gfx::BufferType::Vertex; b.size=sizeof at; b.data=at; kerbPoints_=dev.createBuffer(b); b.type=gfx::BufferType::Index; b.size=sizeof order; b.data=order; kerbIndex_=dev.createBuffer(b); } }
        const std::string sky=std::string(AIVERSE_GLSL_FRAME)+airGlsl(3)+kPlaceGlsl+kShared+kGlow;
        d.glslVertex=kGlowVertex; d.glslFragment=sky.c_str(); d.uniformSlots=4; d.textureSlots=10; d.label="Cities glow"; skyShader_=dev.createShader(d); if (!skyShader_.valid()) return fail("cities: glow of the sky");
        { gfx::PipelineDesc q; q.shader=skyShader_; q.cull=gfx::CullMode::None; q.indexType=gfx::IndexType::None; q.depthWrite=false; q.blend=gfx::BlendMode::Premultiplied; q.label="Cities glow"; skyPipe_=dev.createPipeline(q); if (!skyPipe_.valid()) return fail("cities: glow of the sky"); }
        const std::string halo=std::string(AIVERSE_GLSL_FRAME)+kPlaceGlsl+kHaloVertex, shine=std::string(AIVERSE_GLSL_FRAME)+kHaloFragment; d.glslVertex=halo.c_str(); d.glslFragment=shine.c_str(); d.uniformSlots=2; d.textureSlots=0; d.label="Cities lamps"; haloShader_=dev.createShader(d); if (!haloShader_.valid()) return fail("cities: lamps");
        { gfx::PipelineDesc q; q.shader=haloShader_; q.cull=gfx::CullMode::None; q.indexType=gfx::IndexType::None; q.depthWrite=false; q.blend=gfx::BlendMode::Premultiplied; q.label="Cities lamps"; haloPipe_=dev.createPipeline(q); if (!haloPipe_.valid()) return fail("cities: lamps"); }
        { const std::string v=std::string(AIVERSE_GLSL_FRAME)+kPlaceGlsl+airGlsl(1)+kHouseBlockPlain+kFlowVertex, f=std::string(AIVERSE_GLSL_FRAME)+kFlow; gfx::ShaderDesc q; q.glslVertex=v.c_str(); q.glslFragment=f.c_str(); q.uniformSlots=3; q.textureSlots=3; q.label="Cities, traffic from afar"; flowShader_=dev.createShader(q); if (!flowShader_.valid()) return fail("cities: traffic from afar");
          gfx::PipelineDesc p; p.shader=flowShader_; p.stride=sizeof(town::Flow); p.cull=gfx::CullMode::None; p.indexType=gfx::IndexType::None; p.depthWrite=false; p.blend=gfx::BlendMode::Premultiplied; p.attrCount=3; p.attrs[0]={0,gfx::VertexFormat::Float3,0}; p.attrs[1]={1,gfx::VertexFormat::UByte4,12}; p.attrs[2]={2,gfx::VertexFormat::UByte4,16}; p.label="Cities, traffic from afar"; flowPipe_=dev.createPipeline(p); if (!flowPipe_.valid()) return fail("cities: traffic from afar"); }
        const std::string block=(lean ? "#define LEAN\n#define FAR 3500.\n#define PLAIN 900.\n#define FINE_FROM 80.\n#define FINE_TO 140.\n" : "#define FAR 8000.\n#define PLAIN 3000.\n#define FINE_FROM 260.\n#define FINE_TO 430.\n")+std::string(kHouseBlock);      // where houses rise, and where dormers and parapets are gone: as in prepare(). A quarter of a million corners a square of 400 m: a phone has them at arm's length only
        const std::string v=std::string(AIVERSE_GLSL_FRAME)+kPlaceGlsl+airGlsl(1)+kShared+block+kHouseVertex, f=std::string(AIVERSE_GLSL_FRAME)+(lean ? "#define LEAN\n" : "")+airGlsl(1)+kShadowGlsl+(lean ? std::string(kNoTownLight) : TownLight::glsl(TownLight::kHeights,TownLight::kProbes))+kShared+block+pave(lean)+kHouse, cast=block+kCast;
        d.glslVertex=v.c_str(); d.glslFragment=f.c_str(); d.uniformSlots=5; d.textureSlots=kFrontSlot+3; d.label="Cities houses"; houseShader_=dev.createShader(d);
        if (!houseShader_.valid()) return fail("cities: houses");
        // Only the railing of a bridge drops pixels. A program that can drop them makes the tiled cards of Apple shade every wall behind a wall:
        // the closed houses, nearly all of a city, have one that cannot.
        if (!lean) { const std::string walls="#define WALLS\n"+f; d.glslFragment=walls.c_str(); d.label="Cities houses, outside"; wallShader_=dev.createShader(d); if (!wallShader_.valid()) return fail("cities: houses, outside"); }
        d.glslVertex=cast.c_str(); d.glslFragment="void main() {}\n"; d.uniformSlots=1; d.textureSlots=0; d.label="Cities shadow"; castShader_=dev.createShader(d);
        if (!castShader_.valid()) return fail("cities: shadow");
        gfx::PipelineDesc h; h.shader=houseShader_; h.stride=sizeof(town::Vertex); h.indexType=gfx::IndexType::UInt32; h.cull=gfx::CullMode::None; h.label="Cities houses";
        h.attrs[0]={0,gfx::VertexFormat::Float3,0}; h.attrs[1]={1,gfx::VertexFormat::UByte4,12}; h.attrs[2]={2,gfx::VertexFormat::Float2,16}; h.attrs[3]={3,gfx::VertexFormat::UByte4,24}; h.attrs[4]={4,gfx::VertexFormat::UByte4,28}; h.attrCount=6;
        // `deep` is read as the second half of a pair: there is no single float.
        h.attrs[5]={5,gfx::VertexFormat::Float2,28};
        housePipe_=dev.createPipeline(h); h.shader=wallShader_; h.cull=gfx::CullMode::Back; h.label="Cities houses, outside"; if (!lean) wallPipe_=dev.createPipeline(h);      // a program of its own for the card: a phone stands still for each, a second and more
        h.cull=gfx::CullMode::None;
        h.shader=castShader_; h.depthOnly=true; h.depthBiasConstant=2; h.depthBiasSlope=2.5f; h.label="Cities shadow"; castPipe_=dev.createPipeline(h);
        if (!housePipe_.valid() || (!lean && !wallPipe_.valid()) || !castPipe_.valid()) return fail("cities: house pipelines");
        street_.side=side*2; street_.packed=packed; if (!street_.init(dev,kShared)) { error_=street_.error(); return false; } if (!people_.init(dev,kShared)) { error_=people_.error(); return false; }
        light_.on=!lean && side>256; if (!light_.init(dev)) return fail("cities: light of the streets");
        const std::uint8_t none[4]={0,0,0,255}; gfx::TextureDesc one; one.width=one.height=1; one.data=none; empty_=dev.createTexture(one);
        std::vector<std::uint32_t> quads; for (std::uint32_t i=0;i<kLights;++i) for (const std::uint32_t k:{0u,1u,2u,2u,1u,3u}) quads.push_back(4*i+k);
        gfx::BufferDesc b; b.type=gfx::BufferType::Index; b.size=quads.size()*4; b.data=quads.data(); quads_=dev.createBuffer(b);
        const town::FlatVertex corners[4]{{0,0,{0,0,0},0},{1,0,{0,0,0},0},{0,1,{0,0,0},0},{1,1,{0,0,0},0}}; b.type=gfx::BufferType::Vertex; b.size=sizeof corners; b.data=corners; square_=dev.createBuffer(b);
        return empty_.valid() && quads_.valid() && square_.valid();
    }

    void prepare(gfx::Device& dev, const Frame& f) override {
        if (f.body!=body_) return;
        now_=f.seconds; draw_.clear(); shown_=f.pixels>40 && air_(body_); if (!shown_) return;
        open_.clear(); if (f.altitude<kDeep) { shown_=false; share_=1; if (low_>0 && now_-low_>30) rest(dev,body_); return; }      // a wreck on the bed of the sea has no streets above it
        if (f.altitude<kHigh) { low_=now_; if (!big_.valid() && !paper(dev,true)) { error_="cities: sheets"; shown_=false; return; } } else if (low_>0 && now_-low_>30) rest(dev,body_);
        if (worldHas_!=0x3ff) {
            for (int i=0;i<10;++i) if (!(worldHas_>>i&1) && now_>=worldAsked_[i]) { const Wish w=i<8 ? Wish{Wish::World,i%4,i/4,0} : Wish{Wish::Built,i-8,0,0}; if (ask) { worldAsked_[i]=now_+30; ask(w); } else open_.push_back({1e3,w}); }
            const double clock=std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); if (began_<0) began_=clock;
            missing_=1; share_=clock-began_<12 ? .5 : 1; return;      // files that never come do not hold the picture for ever
        }
        const double R=f.radius; const Vec up=planet::normalize(f.eye);
        // The place looked at, not farther than a few heights: detail gathers there.
        const auto v=f.camera.view(); const Vec ahead=(f.turn[0]*double(v.at(2,0))+f.turn[1]*double(v.at(2,1))+f.turn[2]*double(v.at(2,2)))*-1.;
        const double sink=-planet::dot(ahead,up), high=std::max(f.altitude,1.6), way=std::min(sink>.05 ? high/sink : 1e18,high*2.2);
        const Vec focus=planet::normalize(f.eye+ahead*std::min(way,R*.3)); const double lat=planet::latitude(focus), lon=planet::longitude(focus);
        const auto [mx,my]=mercator(focus); const auto [ex,ey]=mercator(up);
        const double metres=town::kGirth*std::cos(lat*planet::kPi/180)/kCells;
        anchor(f,focus,mx,my);
        if (f.altitude<5e6) window(dev,lat,lon,f.altitude<3.5e5 ? 0 : f.altitude<1.2e6 ? 1 : 2);
        const bool polar=std::fabs(lat)>80;
        // ---- which cells
        std::vector<std::pair<double,Wish>> wishes; const double pixel=2*std::tan(f.camera.fovY*.5)/f.height;
        if (f.altitude<kHigh && !polar) for (auto& [k,b]:blocks_) {
            const int x=int(k&0xfffff), y=int(k>>20); const double d=std::hypot(x+.5-ex/4,y+.5-ey/4)*4*metres; if (d>70000 || (b.color.valid() && b.light.valid()) || now_<=b.asked) continue; wishes.push_back({5e4/(d+2000),{Wish::Over,x,y,0}}); }
        if (f.altitude<kHigh && !polar) for (int y=int(std::floor((my-40)/64));y<=int(std::floor((my+40)/64));++y) for (int x=int(std::floor((mx-40)/64));x<=int(std::floor((mx+40)/64));++x) {
            const auto i=nets_.find(key(x&255,y)); if (i==nets_.end()) continue; auto& s=i->second.part; s.used=now_; if (!s.there && now_>s.asked) wishes.push_back({f.altitude<4500 ? 3. : 40.,{Wish::Net,x&255,y,0}}); }
        if (f.altitude<9500 && !polar) {
            const double foot=planet::length(f.eye)-f.altitude;     // of the middle of a square on the ground
            const auto middle=[&](double x, double y) { const double lo=(x/kCells*2-1)*planet::kPi, la=std::atan(std::sinh(planet::kPi*(1-2*y/kCells))); return Vec{std::cos(la)*std::cos(lo),std::sin(la),-std::cos(la)*std::sin(lo)}*foot; };
            const double end=lean ? 3500 : 8000, plain=lean ? 900 : 2200, near=lean ? 140 : kNear, far=end/metres; const int n=int(std::ceil(far));
            for (int y=int(ey)-n;y<=int(ey)+n;++y) for (int x=int(ex)-n;x<=int(ex)+n;++x) {
                const auto k=key(x,y); const bool ready=known_.count(k)>0;
                const double dx=std::max({x-ex,ex-x-1,0.})*metres, dy=std::max({y-ey,ey-y-1,0.})*metres, side=std::hypot(dx,dy), d=std::hypot(side,f.altitude);
                if (side>far*metres || (!ready && (!live || f.altitude>kLive || side>std::min(3200.,f.altitude*1.2+1300)))) continue;
                auto& c=cells_[k]; c.x=x; c.y=y; c.metres=float(metres); c.seen=now_;
                const auto want=[&](int part, double weight) { auto& s=c.part[part]; s.used=now_; if (!s.there && now_>s.asked) wishes.push_back({weight*(1.5-(ready ? 0 : .5)),{part==3 ? Wish::Flat : Wish::Mesh,x,y,part}}); };
                // The fine houses are for what the camera sees (Frame::needed); behind it the coarse ones stand.
                const double need=f.needed(middle(x+.5,y+.5),metres*.71+300); if (need>0) c.part[1].view=now_;
                if (!ready || side<std::max(1600.,std::min(f.altitude*1.4,6000.))) want(3,(need>0 ? 5e4 : 1e4)/(d+300));
                const bool fine=d<plain && (need>0 || (c.part[1].there && now_-c.part[1].view<Frame::kIdle)); const int part=fine ? 1 : 2; if (part==2 && d>end) continue;
                // A phone's worker takes seconds over streets and trees and thirty milliseconds over plain houses: all of those in sight go first.
                const double first=lean ? 4e5 : 2.5e4; want(part,part==2 ? (need>0 ? first : 2.5e4)/(d+300) : need*1.2e4/(d+300));
                if (fine && need>0 && !c.part[1].there) want(2,(lean ? 4e5 : need*6e4)/(d+300));      // a hundredth of the bytes: the town stands while its fine houses are on their way
                bool full[16]{};
                if (d<near) for (int q=0;q<16;++q) {
                    const double x0=x+(q&3)*.25, y0=y+(q>>2)*.25, sx=std::max({x0-ex,ex-x0-.25,0.})*metres, sy=std::max({y0-ey,ey-y0-.25,0.})*metres, e=std::hypot(sx,sy,f.altitude); if (e>near) continue;
                    const double must=f.needed(middle(x0+.125,y0+.125),metres*.18+120);
                    const Wish w{Wish::Mesh,x*4+(q&3),y*4+(q>>2),0}; auto& s=this->part(w); if (must>0) s.view=now_;
                    if (s.there) { if (c.part[1].there ? now_-s.view>Frame::kIdle : c.part[2].there) continue; s.used=now_; full[q]=true; draw_.push_back({&s,e,0,s.count}); } else if (must>0 && now_>s.asked) wishes.push_back({must*3e4/(e+300),w});
                }
                const int i=c.part[part].there ? part : c.part[1].there ? 1 : 2; auto& s=c.part[i]; if (!s.there) continue; s.used=now_;
                if (i==2) { if (s.count) draw_.push_back({&s,d,0,s.count}); continue; }
                const auto draw=[&](std::uint32_t a, std::uint32_t b) { if (b>a) draw_.push_back({&s,d+1,a,b-a}); }; std::uint32_t from=0;
                for (int q=0;q<16;++q) if (full[q]) { draw(from,s.squares[q]); from=s.squares[q+1]; }
                draw(from,d<1300 ? s.count : s.squares[17]);
            }
        }
        if (f.altitude<6000 && !draw_.empty() && now_>=frontAsked_) for (int i=0;i<kFronts;++i) if (!(frontHas_>>i&1)) wishes.push_back({12.,{Wish::Front,i,side/256,packed}});
        if (f.altitude<1300 && !draw_.empty() && now_>=carsAsked_) { if (!street_.ready()) wishes.push_back({11.5,{Wish::Cars,0,0,0}}); for (int i=0;i<Street::kPictures;++i) if (street_.lacks(i)) wishes.push_back({11.,{Wish::Cars,i+1,street_.side/256,packed}}); if (!people_.ready()) wishes.push_back({10.5,{Wish::Cars,Street::kPictures+1,0,0}}); }
        std::sort(draw_.begin(),draw_.end(),[](const auto& a, const auto& b) { return a.distance<b.distance; });
        std::sort(wishes.begin(),wishes.end(),[](const auto& a, const auto& b) { return a.first>b.first; });
        missing_=wishes.size(); if (!ask) open_.insert(open_.end(),wishes.begin(),wishes.begin()+std::min<std::ptrdiff_t>(std::ptrdiff_t(wishes.size()),24)); int room=instant ? 100000 : 6; for (const auto& [w,q]:wishes) { if (!ask || room--<=0) break; if (q.kind==Wish::Over) blocks_[key(q.a,q.b)].asked=now_+30; else if (q.kind==Wish::Net) nets_[key(q.a,q.b)].part.asked=now_+30; else if (q.kind==Wish::Front) frontAsked_=now_+1; else if (q.kind==Wish::Cars) carsAsked_=now_+3; else part(q).asked=now_+30; ask(q); }
        if (!ask && !polar) early(f,mx,my);
        trim(dev);
        // ---- the nested sheets
        const double finest=std::max(f.altitude*pixel*.5,.0); int budget=instant ? kLevels : 2; share_=missing_ ? 1./(1.+double(missing_)) : 1;
        for (int l=kLevels-1;l>=0;--l) {
            auto& s=levels_[std::size_t(l)]; const double half=.5*kSide*texel(l)/metres;
            s.live=f.altitude<kHigh && !polar && texel(l)>finest*.7;
            if (!s.live) continue;
            const bool away=std::max(std::fabs(s.x-mx),std::fabs(s.y-my))>half*.22 || std::fabs(s.half/half-1)>.02;
            if ((s.stale || away) && budget>0) { --budget; s.x=mx; s.y=my; s.half=half; s.stale=!paint(dev,l,metres); s.drawn=!s.stale; if (s.stale) s.drawn=false; }
        }
        fillShared(f,pixel);
        hide(dev,f);
        // ---- the light between the houses
        const double mu=f.sun.y, dusk=std::clamp((.05-mu)/.12,0.,1.);
        lampGlow=float(dusk*dusk*(3-2*dusk)*shared_.more.x*60); if (const Air* air=air_(body_)) light_.follow(dev,f,air->block,dusk*dusk*(3-2*dusk),shared_.more.x,instant);
        light_.above(dev,f,houses(),[&](const Frame& g) { dev.setPipeline(castPipe_); for (const auto& d:draw_) { if (d.distance>700) break; HouseBlock h=block(g,*d.part); std::memcpy(h.clip,g.sunClip.m,sizeof h.clip); put(dev,d,h); } });
        street_.seconds=now_; street_.begin(f); street_.floor=people_.floor=floor ? [this,floor=floor(f)](Vec d, double& h, Vec* n) { return floor(d,h,n); } : std::function<bool(Vec, double&, Vec*)>{};
        if (street_.ready() && f.altitude<2000) for (const auto& d:draw_) if (!d.part->stands.empty()) street_.add(f,d.part->centre,d.part->stands);
        // The traffic goes on wherever its streets are loaded, also behind the eye.
        if (street_.ready() && f.altitude<2000) { std::vector<town::Drivers::Part> parts; for (const auto& d:draw_) if (!d.part->tracks.empty() || !d.part->lanes.empty()) parts.push_back({d.part,d.part->centre,&d.part->lanes,&d.part->tracks}); drivers_.most=lean ? 160 : 900; drivers_.roads(parts); const double dt=std::clamp(now_-drove_,0.,.5); drove_=now_; drivers_.seconds=now_-dt; if (dt>0) drivers_.step(dt,f.eye); street_.drive(f,drivers_); }
        static_assert(sizeof shared_.car/sizeof(float4)==2*Street::kBeams); street_.shine(shared_.car,lean ? 3 : Street::kBeams);
        people_.seconds=now_; { const auto u=f.toSceneAxis(up); people_.begin(std::clamp(.22f+(u.x*f.sun.x+u.y*f.sun.y+u.z*f.sun.z)*3,.12f,1.f)); } if (people_.ready() && f.altitude<700) for (const auto& d:draw_) { if (!d.part->stands.empty()) people_.stay(f,d.part->centre,d.part->stands); if (!d.part->lanes.empty()) people_.walk(f,d.part->centre,d.part->lanes); } people_.end(f);
        for (const auto& t:people_.feet) street_.tread(t.at,t.ahead,t.up,t.size);
    }

    /// Metres to the nearest houses of the last picture. The shaders of the streets have no room for the virtual maps of the sun, so near them the nested ones serve.
    double streets(int body) const { return body!=body_ || !shown_ || draw_.empty() ? 1e300 : draw_.front().distance; }
    void casts(const Frame& f, Casts& out) override {
        if (shown_ && f.body==body_) for (const auto& d:draw_) {
            if (d.distance>SunShade::kReach) break;
            if (log_.tell(std::uint64_t(reinterpret_cast<std::uintptr_t>(d.part))<<24^std::uint64_t(d.from)<<2^d.count,f.eye)) out.changed.push_back({d.part->centre,double(d.part->reach)});
        }
        log_.sweep();
    }
    void shadow(gfx::Device& dev, const Frame& f) override {
        if (!shown_ || f.body!=body_ || draw_.empty() || f.altitude>9000 || f.column.moving) return;
        dev.setPipeline(castPipe_);
        for (const auto& d:draw_) { if (d.distance>(f.column.pages ? SunShade::kReach : std::max(f.altitude*8,1500.))) break; if (!f.column.meets(d.part->centre-f.eye,d.part->reach)) continue; HouseBlock h=block(f,*d.part); std::memcpy(h.clip,f.sunClip.m,sizeof h.clip); const double far=lean ? std::max(f.altitude*5,600.) : 1e9; pieces(d,[&](Vec p, double r) { return planet::length(p-f.eye)-r<far && f.column.meets(p-f.eye,r); },[&](const Shown& s) { put(dev,s,h); }); }
        if (f.column.pages) return;     // nobody walks or drives there: streets() keeps the virtual maps away from them
        street_.draw(dev,f,Street::Cast,nullptr,0,[]{}); people_.draw(dev,f,true,nullptr,0,[]{});
    }

    void heavy(std::vector<gfx::PipelineHandle>& to) const override { to.push_back(wallPipe_); to.push_back(housePipe_); }
    bool dress(gfx::Device& dev, const Frame&, std::size_t k) override {
        const Air* air=air_(body_); if (!air || !air->sheets) return false; dev.setPipeline(k ? housePipe_ : wallPipe_); looks(dev,*air); return true;
    }
    void opaque(gfx::Device& dev, const Frame& f) override {
        if (!shown_ || f.body!=body_ || worldHas_!=0x3ff) return;
        const Air* air=air_(body_); if (!air || !air->sheets) return;
        lay(dev,f); kerbs(dev,f);
        if (!draw_.empty()) {
            dev.setPipeline(wallPipe_.valid() ? wallPipe_ : housePipe_);
            looks(dev,*air);
            // Houses are closed: half of their triangles look away. Bridges and railways, at the end of the middle detail, are seen from both sides.
            std::vector<Shown> both; for (const auto& d:draw_) if (inView(f,*d.part)) {
                Shown walls=d; if (const auto end=d.part->squares[16]; end && d.from+d.count>end) { Shown rest=d; rest.from=std::max(d.from,end); rest.count=d.from+d.count-rest.from; both.push_back(rest); walls.count=end>d.from ? end-d.from : 0; }
                pieces(walls,[&](Vec p, double r) { return seen(f,p,r); },[&](const Shown& s) { put(dev,s,block(f,*d.part)); }); }
            if (!both.empty()) { dev.setPipeline(housePipe_); for (const auto& d:both) put(dev,d,block(f,*d.part)); }
            const auto bind=[&] { bindSun(renderer_); air->bind(dev,1); light_.bind(dev,6,7); }; const auto folk=[&] { bindSun(renderer_); air->bind(dev,1); light_.bind(dev,5,6); }; street_.draw(dev,f,Street::Under,&shared_,sizeof shared_,bind); street_.draw(dev,f,Street::Solid,&shared_,sizeof shared_,bind); people_.draw(dev,f,false,&shared_,sizeof shared_,folk); street_.draw(dev,f,Street::Sparks,nullptr,0,bind);
        }
    }
    /// What is heard of the cars that drive here: 6, name, where from the eye, length, speed: the nearest few within a hundred metres; 7: all others together. put: as World::sources() has it.
    template <class F> void heard(Vec eye, int few, F&& put) const {
        if (!street_.ready()) return; struct Near { double metres; town::Drivers::Pose p; Vec d; }; std::vector<Near> near; hearing::Streets rest; const auto loud=[](const auto& p) { return hearing::car(p.speed,p.length>7); };
        drivers_.each([&](const town::Drivers::Pose& p) { const Vec d=p.at+p.up*.5-eye; const double metres=planet::length(d); if (metres>1500) return; if (metres<100) near.push_back({metres,p,d}); else rest.add(d,loud(p)); });
        std::sort(near.begin(),near.end(),[](const Near& a, const Near& b) { return a.metres<b.metres; }); for (std::size_t i=0;i<near.size();++i) { const auto& n=near[i]; if (i<std::size_t(few)) put(6,n.p.name,n.d,n.p.length,n.p.speed,1); else rest.add(n.d,loud(n.p)); }
        if (rest.loud()>25) put(7,0,rest.at(),rest.loud(),0,1); }
    /// The lamps of the traffic beyond the cars that are driven one by one: they go by the clock along the lanes of the main streets.
    void flow(gfx::Device& dev, const Frame& f, const Air& air) {
        const auto up=f.toSceneAxis(planet::normalize(f.eye)); const double t=std::clamp((.05-(up.x*f.sun.x+up.y*f.sun.y+up.z*f.sun.z))/.12,0.,1.), dusk=t*t*(3-2*t); if (dusk<=0 || f.altitude>9500) return; bool on=false;
        for (auto& [k,c]:cells_) { auto& s=c.part[3]; if (!s.there || !s.flowCount || !s.flow.valid() || !inView(f,s)) continue; if (!on) { on=true; dev.setPipeline(flowPipe_); bindSun(renderer_); air.bind(dev,1); } auto h=block(f,s); dev.setVertexBuffer(s.flow);
            const float q=float(1/std::tan(f.camera.fovY*.5)); h.clip[0]=float(std::fmod(f.seconds,4096.)); h.clip[2]=float(dusk*std::clamp((9500-f.altitude)/3000,0.,1.)); h.clip[3]=q; h.clip[4]=float(f.width)/float(f.height); h.clip[5]=float(460*std::max(.45*q,.6));
            for (const float end:{1.f,-1.f}) { h.clip[1]=end; dev.setUniforms(0,&h,sizeof h); dev.draw(s.flowCount); } }
    }
    /// The glass of cars and stops, after all that is behind it.
    void blend(gfx::Device& dev, const Frame& f) override {
        if (!shown_ || f.body!=body_ || worldHas_!=0x3ff) return;
        const Air* air=air_(body_); if (!air || !air->sheets) return;
        flow(dev,f,*air);
        if (f.altitude<25000 && f.sun.y<.08) { dev.setPipeline(skyPipe_); bindSun(renderer_); air->bind(dev,3); dev.setTexture(9,world_); dev.setUniforms(0,&laid_,sizeof laid_); dev.setUniforms(3,&shared_,sizeof shared_); dev.draw(3); }
        if (lampGlow>.6f && f.altitude<1500) halos(dev,f);
        if (draw_.empty()) return;
        street_.draw(dev,f,Street::Clear,&shared_,sizeof shared_,[&] { bindSun(renderer_); air->bind(dev,1); light_.bind(dev,6,7); });
    }
    /// lay() paints the whole picture by the depth of the bare ground and knows nothing of what stands on it: trees drawn before are painted over.
    bool lays(int body) const { return shown_ && body==body_ && worldHas_==0x3ff; }
    /// Where the streets will cover the bare ground entirely, a point for every two by two of the picture (r above a half); nothing: nowhere.
    /// The ground works out no leaves and grains there: in a street of Manaus they were more than half of the picture's time, and all of it was painted over.
    gfx::TextureHandle hidden(int body) const { return lays(body) && hides_ ? hidden_ : gfx::TextureHandle{}; }
    void hide(gfx::Device& dev, const Frame& f) {
        hides_=false; if (!lays(f.body) || f.altitude>kHides || !f.groundDepth.valid()) return;
        const Air* air=air_(body_); if (!air || !air->sheets) return;
        const int w=(f.width+1)/2, h=(f.height+1)/2;
        if (w!=hiddenW_ || h!=hiddenH_) { drop(dev,hidden_); hidden_=target(dev,w,h,gfx::PixelFormat::RGBA8,false,"ground under streets"); hiddenW_=w; hiddenH_=h; }
        if (!hidden_.valid() || !openTargets(dev,{hidden_},true,false)) return;
        Laid l=laid_; l.x.w=2.f*w/f.width; l.y.w=2.f*h/f.height;       // a picture of odd size ends in the middle of its last points
        whole_.use(dev); sheets(dev,f,*air); dev.setUniforms(0,&l,sizeof l); dev.setUniforms(3,&shared_,sizeof shared_); dev.draw(3); dev.endPass(); hides_=true;
    }
    /// The streets: after the bare ground, before anything stands on it.
    void lay(gfx::Device& dev, const Frame& f) {
        if (!lays(f.body)) return;
        const Air* air=air_(body_); if (!air || !air->sheets) return;
        (!lean ? lay_ : f.altitude>kAfar ? spread_ : laid_.clip.z*f.altitude>2.5 ? thin_ : laid_.clip.z*f.altitude>.05 ? mid_ : lay_).use(dev); sheets(dev,f,*air); dev.setUniforms(0,&laid_,sizeof laid_); dev.setUniforms(3,&shared_,sizeof shared_); dev.draw(3);
    }
    /// What the shaders of the houses read.
    void looks(gfx::Device& dev, const Air& air) {
        bindSun(renderer_); air.bind(dev,1); for (int i=0;i<2;++i) if (const auto t=i ? frontForm_ : frontLook_; t.valid()) etcBind(dev,kFrontSlot+i,t,frontView_[i],frontSampler_); else dev.setTexture(kFrontSlot+i,color_); street_.names(dev,kFrontSlot+2,color_); dev.setUniforms(3,&shared_,sizeof shared_); light_.bind(dev,TownLight::kHeights,TownLight::kProbes);
    }
    void sheets(gfx::Device& dev, const Frame& f, const Air& air) {
        bindSun(renderer_); dev.setTexture(1,f.groundDepth); dev.setTexture(2,f.groundSheet); air.bind(dev,3);
        dev.setTexture(6,color_); dev.setTexture(7,mark_); dev.setTexture(8,window_.valid() ? window_ : empty_); dev.setTexture(9,world_); dev.setTexture(10,builtWorld_); for (int i=0;i<2;++i) if (const auto t=i ? frontForm_ : frontLook_; t.valid()) etcBind(dev,11+i,t,frontView_[i],frontSampler_); else dev.setTexture(11+i,color_); light_.bind(dev,13,14);
    }
    /// For the page: milliseconds of the light in the last frame, probes that wait, faces known to the rays.
    const TownLight& light() const { return light_; }
    TownLight& light() { return light_; }
    /// The step between road and pavement, for the eye of a walker.
    void kerbs(gfx::Device& dev, const Frame& f) {
        if (!kerbPipe_.valid() || f.altitude>60 || draw_.empty() || !sLookReady()) return; const Air* air=air_(body_); if (!air || !air->sheets) return;
        const auto v=f.camera.view(); const double k=1/f.unit, side=std::tan(f.camera.fovY*.5)*1.1*std::max(1.,double(f.width)/f.height); struct { Laid laid; float4 at[kKerbs*3]; } b; int n=0;
        const auto send=[&] { if (!n) return; dev.setUniforms(0,&b,sizeof b); dev.drawIndexed(30,0,0,std::uint32_t(n)); n=0; }; bool bound=false;
        for (const auto& d:draw_) for (const auto& s:d.part->stands) { if (s.kind!=town::Kerb) continue; Vec p=d.part->centre-f.eye+Vec{s.at[0],s.at[1],s.at[2]}, fore{s.ahead[0]/127.,s.ahead[1]/127.,s.ahead[2]/127.}, top{s.up[0]/127.,s.up[1]/127.,s.up[2]/127.}; const double far=std::sqrt(planet::dot(p,p)); if (far>kKerbFar) continue; street_.seat(f,p,fore,top,s.paint[0]*.05,0,2);
            const auto o=f.toSceneAxis(p); const float z=-(v.at(2,0)*o.x+v.at(2,1)*o.y+v.at(2,2)*o.z), x=std::fabs(v.at(0,0)*o.x+v.at(0,1)*o.y+v.at(0,2)*o.z); if (z<-4 || x>z*side+6) continue;
            if (!bound) { bound=true; b.laid=laid_; dev.setPipeline(kerbPipe_); sheets(dev,f,*air); dev.setUniforms(3,&shared_,sizeof shared_); dev.setVertexBuffer(kerbPoints_); dev.setIndexBuffer(kerbIndex_); }
            const auto a=f.toSceneAxis(planet::normalize(fore)), u=f.toSceneAxis(planet::normalize(top));
            b.at[n*3]={float(o.x*k),float(o.y*k),float(o.z*k),s.paint[0]*.05f}; b.at[n*3+1]={a.x,a.y,a.z,float(s.paint[1])}; b.at[n*3+2]={u.x,u.y,u.z,float(std::clamp((kKerbFar-far)/12,0.,1.))}; if (++n==kKerbs) send(); }
        send();
    }
    bool sLookReady() const { return shared_.look.y>.5f; }
    int host() const override { return body_; }
    double ready() const override { return shown_ ? share_ : 1; }
    std::size_t bytes() const { return held_; }
    std::size_t houses() const { std::size_t n=0; for (const auto& d:draw_) n+=d.count/3; return n; }

    /// The sheets of the streets while a phone's eye rests high above: a card gives them their memory at the first drawing, a tenth of a second of a flight.
    void warm(gfx::Device& dev) {
        if (!lean || !shown_ || big_.valid() || worldHas_!=0x3ff || !paper(dev,true)) return;
        if (openTargets(dev,{big_,bigKind_},true,true)) dev.endPass(); if (openTargets(dev,{glow_},true,true)) dev.endPass();
        for (int l=0;l<kLevels;++l) if (openTargets(dev,{color_,mark_},true,true,0,l)) dev.endPass();
        const struct { float at[4], block[4], known[64][4]; } k{};
        if (openTargets(dev,{color_,mark_},true,true,0,0)) { resolve_.use(dev); dev.setTexture(0,big_); dev.setTexture(1,bigKind_); dev.setTexture(2,glow_); dev.setUniforms(0,&k,sizeof k); dev.draw(3); dev.endPass(); }
    }
    /// The air before the streets in two steps instead of up to four: a phone works it out for the whole picture.
    static std::string brief(std::string air) {
        for (const auto& [a,b]:{std::pair<std::string,std::string>{"b-a<aSize.w*8.?3:AIR_FAR","2"}}) if (const auto at=air.find(a); at!=std::string::npos) air.replace(at,a.size(),b);
        return air;
    }
    /// The programs before the flight needs them: 0 the streets from above the houses, 1 the houses, the longest of all, 2 the streets over the roofs.
    void warm(gfx::Device& dev, int what) { if (!lean) return; if (what==1) dev.warmPipelineColorStatus(housePipe_,gfx::PixelFormat::RGBA16F); else (what ? mid_ : thin_).make(dev); }
    /// The houses, streets, fronts, cars and people: a third of a gigabyte that is only seen from under kHigh.
    void rest(gfx::Device& dev, int body) override {
        if (body!=body_) return;
        low_=0; draw_.clear(); open_.clear();
        for (auto& [k,c]:cells_) { if (onTracks && c.part[3].told) onTracks(14,c.x,c.y,{}); for (auto& p:c.part) free(dev,p); if (c.near) for (auto& p:*c.near) free(dev,p); }
        if (!cells_.empty()) { cells_.clear(); ++changes; }
        for (auto& [k,n]:nets_) if (n.part.there) { if (onTracks) onTracks(8,int(k&0xfffff),int(k>>20),{}); free(dev,n.part); n.part.told=false; n.part.asked=-1; }
        for (auto& [k,b]:blocks_) { drop(dev,b.color); drop(dev,b.light); b.asked=-1; }
        fronts(dev); street_.rest(dev); light_.rest(dev); if (big_.valid()) paper(dev,false); frontAsked_=carsAsked_=0;
        if (lean) { drop(dev,world_); drop(dev,builtWorld_); worldHas_=0; for (double& t:worldAsked_) t=0; }     // from the page's own store again on the way back
    }

    void shutdown(gfx::Device& dev) override {
        for (auto& [k,c]:cells_) { for (auto& p:c.part) free(dev,p); if (c.near) for (auto& p:*c.near) free(dev,p); } cells_.clear(); for (auto& [k,b]:blocks_) { drop(dev,b.color); drop(dev,b.light); } blocks_.clear(); for (auto& [k,n]:nets_) free(dev,n.part); nets_.clear();
        fronts(dev);
        for (auto* t:{&color_,&mark_,&big_,&bigKind_,&glow_,&world_,&builtWorld_,&window_,&empty_}) drop(dev,*t);
        light_.shutdown(dev); street_.shutdown(dev); people_.shutdown(dev); resolve_.shutdown(dev); over_.shutdown(dev); lay_.shutdown(dev); whole_.shutdown(dev); drop(dev,hidden_); hiddenW_=hiddenH_=0; spread_.shutdown(dev); thin_.shutdown(dev); mid_.shutdown(dev);
        for (auto* p:{&haloPipe_,&kerbPipe_,&flowPipe_,&skyPipe_,&flatPipe_,&lightPipe_,&linePipe_,&housePipe_,&wallPipe_,&castPipe_}) { if (p->valid()) dev.destroyPipeline(*p); *p={}; }
        for (auto* s:{&haloShader_,&kerbShader_,&flowShader_,&skyShader_,&flatShader_,&lightShader_,&lineShader_,&houseShader_,&wallShader_,&castShader_}) { if (s->valid()) dev.destroyShader(*s); *s={}; }
        for (auto* b:{&kerbPoints_,&kerbIndex_,&quads_,&square_}) { if (b->valid()) dev.destroyBuffer(*b); *b={}; }
    }

private:
    static constexpr int kFrontSlot=6, kMelt=3, kFronts=38; static constexpr int kLevels=13, kFar=8,     // from kFar on the sheets are filled with ready pictures where there are any
        kSide=1024, kSheet=1440, kWindow=2048;
    static constexpr std::uint32_t kLights=60000;
    static constexpr double kCells=16384, kNear=450;
    static constexpr double kHigh=130000, kDeep=-20;
    static double texel(int level) { return .03125*std::ldexp(1.,level); }
    static std::int64_t key(int x, int y) { return std::int64_t(y)<<20|std::int64_t(x&16383); }
    static std::pair<double,double> mercator(Vec d) { return {(planet::longitude(d)/360+.5)*kCells,(1-std::asinh(d.y/std::max(std::hypot(d.x,d.z),1e-9))/planet::kPi)*.5*kCells}; }

    struct Part { std::int64_t light=-1; std::uint32_t squares[19]{}; float ball[16][4]{}; std::vector<town::Stand> stands; std::vector<town::Lane> lanes; std::vector<town::Run> tracks; bool there=false, told=false; int failed=0; double asked=-1, used=0, born=0, view=-1e9; std::size_t bytes=0; std::uint32_t count=0, lightCount=0, flowCount=0, first[town::Flat::Layers+1]{}; Vec centre; float reach=0; gfx::BufferHandle points, index, lights, flow; };
    struct Cell { int x=0, y=0; float metres=1; double seen=0; Part part[4]; std::unique_ptr<std::array<Part,16>> near; std::vector<town::Tree> trees; town::Mask mask; };       // three details of the houses and the flat sheet
    struct Level { double x=-1e9, y=0, half=1; bool stale=true, drawn=false, live=false; bool touches(int cx, int cy) const { return cx+1>x-half && cx<x+half && cy+1>y-half && cy<y+half; } };
    struct Sheet6 { std::vector<std::uint8_t> share[3]; double used=0; bool asked=false, missing=false; };
    struct Block { gfx::TextureHandle color, light; double asked=-1; };        // 4 x 4 cells from above
    struct Main { Part part; };
    CastLog log_;
    struct Shown { Part* part; double distance; std::uint32_t from=0, count=0; };
    struct HouseBlock { float turn[3][4], offset[4], up[4], clip[16]; };
    struct Shared { float4 up, more, look, car[24]; };        // up of the place, a pixel at one metre; night, lamps, seconds, radius; eye's height, haze
    struct Laid { float4 lens, x, y, z, clip, upR, east, north, at, geo, window, grain, level[kLevels]; };

    /// The nearest houses come by squares of zoom 16.
    Part& part(const Wish& w) { if (w.kind==Wish::Flat || w.detail) return cells_[key(w.a,w.b)].part[w.kind==Wish::Flat ? 3 : w.detail]; auto& c=cells_[key(w.a>>2,w.b>>2)]; if (!c.near) c.near=std::make_unique<std::array<Part,16>>(); return (*c.near)[std::size_t((w.b&3)*4+(w.a&3))]; }

    TownLight light_; Street street_; People people_; town::Drivers drivers_; double drove_=0; double carsAsked_=0;

    int body_; aiverse::render::Renderer3D& renderer_; std::function<const Air*(int)> air_;
    static constexpr double kLive=6500;             // metres up from which cells that are not on the site are drawn
    std::unordered_map<std::uint64_t,double> ahead_; double still_=0, stillX_=-1, stillY_=-1;
    std::string error_; double now_=0, share_=1, began_=-1; bool shown_=false; unsigned worldHas_=0; int worldSide_[2]{}; double worldAsked_[10]{}; std::vector<std::pair<double,Wish>> open_;  std::size_t held_=0, missing_=0;
    std::map<std::int64_t,int> known_; std::map<std::int64_t,Cell> cells_; std::map<int,Sheet6> sheets_; std::map<std::int64_t,Block> blocks_; std::map<std::int64_t,Main> nets_; std::vector<Shown> draw_; std::array<Level,kLevels> levels_;
    int windowAt_[2]={-1,-1}; int windowMip_=0; double windowLon_=0, windowLat_=0, windowTime_=0; std::size_t windowHas_=0;
    EtcStack stack_; gfx::TextureHandle color_, mark_, big_, bigKind_, glow_, world_, builtWorld_, frontLook_, frontForm_, window_, empty_; gfx::TextureViewHandle frontView_[2]; gfx::SamplerHandle frontSampler_; std::uint64_t frontHas_=0; double frontAsked_=0, low_=0; gfx::PipelineHandle flowPipe_; gfx::ShaderHandle flowShader_, flatShader_, lightShader_, lineShader_, wallShader_, houseShader_, castShader_; gfx::ShaderHandle skyShader_; gfx::PipelineHandle skyPipe_, flatPipe_, lightPipe_, linePipe_, housePipe_, wallPipe_, castPipe_; gfx::BufferHandle quads_, square_;
    static constexpr int kKerbs=96; static constexpr double kKerbFar=90; gfx::ShaderHandle kerbShader_, haloShader_; gfx::PipelineHandle kerbPipe_, haloPipe_; gfx::BufferHandle kerbPoints_, kerbIndex_;
    static constexpr double kHides=2500;            // metres up to which the ground is told where streets hide it; higher it is cheap
    Program whole_; gfx::TextureHandle hidden_; int hiddenW_=0, hiddenH_=0; bool hides_=false;
    Program resolve_, over_, lay_, spread_, thin_, mid_;     // the last three: the ground of towns from near by, from orbit, and between: no stuff of the streets, for a pixel is wider than a pavement
    // A phone paid 190 ms of 260 for the first of them at thirty kilometres over the Alps, where there is hardly a town.
    Shared shared_{}; Laid laid_{};
    double anchorX_=0, anchorY_=0;

    /// Six corners of a lamp for every piece of a lane : its number goes into the two lowest bits of `share`.
    static std::vector<town::Flow> corners(const std::vector<town::Flow>& l) { std::vector<town::Flow> o; o.reserve(l.size()*6); for (auto p:l) for (const int c:{0,1,2,2,1,3}) { p.share=std::uint8_t((p.share&~3)|c); o.push_back(p); } return o; }
    void free(gfx::Device& dev, Part& s) { if (s.light>=0) { light_.forget(s.light); s.light=-1; } for (auto* b:{&s.points,&s.index,&s.lights,&s.flow}) { if (b->valid()) dev.destroyBuffer(*b); *b={}; } if (s.there) held_-=s.bytes; s.there=false; s.bytes=0; s.count=0; drain(s.stands); drain(s.lanes); drain(s.tracks); }
    /// What the streets are painted on, a hundred and fifty megabytes: only under kHigh; above it a dot stands for them.
    bool paper(gfx::Device& dev, bool on) {
        for (auto* t:{&color_,&mark_,&big_,&bigKind_,&glow_}) drop(dev,*t); for (auto& l:levels_) l=Level{};
        gfx::TextureDesc t; const int dots=!on ? 1 : lean ? kSide/2 : kSide; t.width=t.height=dots; t.dimension=gfx::TextureDimension::Texture2DArray; t.arrayLayers=kLevels; t.renderTarget=true; t.mipLevels=1;
        t.label="streets"; color_=dev.createTexture(t); t.label="street lights"; mark_=dev.createTexture(t); if (!on) return color_.valid() && mark_.valid();
        big_=target(dev,2*dots,2*dots,gfx::PixelFormat::RGBA8,false,"streets, fine"); bigKind_=target(dev,2*dots,2*dots,gfx::PixelFormat::RGBA8,false,"street kinds, fine"); glow_=target(dev,dots,dots,gfx::PixelFormat::RGBA8,false,"pools of light");
        return color_.valid() && mark_.valid() && big_.valid() && bigKind_.valid() && glow_.valid();
    }
    void fronts(gfx::Device& dev) {
        for (auto& v:frontView_) { if (v.valid()) dev.destroyTextureView(v); v={}; } if (frontSampler_.valid()) dev.destroySampler(frontSampler_); frontSampler_={}; frontHas_=0; stack_.stop();
        drop(dev,frontLook_); drop(dev,frontForm_);
    }
    void trim(gfx::Device& dev) {
        // What the camera has not seen for a while goes at once, if something coarser is there or the place is out of reach.
        for (auto& [k,c]:cells_) {
            const bool out=c.seen<now_; const auto idle=[&](const Part& p) { return p.there && p.used<now_ && now_-p.view>Frame::kIdle; };
            if (c.near && (out || c.part[1].there || c.part[2].there)) for (auto& p:*c.near) if (idle(p)) { free(dev,p); p.asked=-1; }
            if (idle(c.part[1]) && (out || c.part[2].there)) { free(dev,c.part[1]); c.part[1].asked=-1; }
        }
        while (held_>most) { Part* old=nullptr; for (auto& [k,c]:cells_) { const auto look=[&](Part& p) { if (p.there && p.used<now_ && (!old || p.used<old->used)) old=&p; }; for (auto& p:c.part) look(p); if (c.near) for (auto& p:*c.near) look(p); } for (auto& [k,n]:nets_) if (n.part.there && n.part.used<now_ && (!old || n.part.used<old->used)) old=&n.part; if (!old) return;
            for (auto& [k,c]:cells_) if (old==&c.part[3] && old->told) { drain(c.trees); c.mask={}; ++changes; if (onTracks) onTracks(14,c.x,c.y,{}); }
            if (onTracks) { for (auto& [k,n]:nets_) if (old==&n.part) onTracks(8,int(k&0xfffff),int(k>>20),{}); }
            free(dev,*old); old->told=false; old->asked=-1; }
        if (cells_.size()>4000) std::erase_if(cells_,[&](const auto& c) { for (const auto& p:c.second.part) if (p.there) return false; if (c.second.near) for (const auto& p:*c.second.near) if (p.there) return false; return c.second.seen<now_-60; });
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
        // Patterns are drawn in metres of a whole belt of latitude: else they would slide with every step of the anchor.
        const double belt=std::pow(1.03,std::round(std::log(metres)/std::log(1.03))); const auto phase=[&](double v, double wrap) { const double m=std::fmod(v*belt,wrap); return float(m<0 ? m+wrap : m); };
        laid_.geo={float(lo/(2*planet::kPi)+.5),float(.5-la/planet::kPi),phase(anchorX_,256),phase(anchorY_,256)}; laid_.grain={float(belt),float(town::quay(planet::latitude(d),planet::longitude(d))),phase(anchorX_,8192),phase(anchorY_,8192)};
    }
    /// The window around the place looked at, 2048 pixels of 460 m, 0.9 or 1.9 km.
    void window(gfx::Device& dev, double lat, double lon, int mip) {
        const int side=kSheet>>mip; const double k=side/6.; const int cx=int(std::floor((lon+180)*k)), cy=int(std::floor((90-lat)*k)); std::size_t has=0;
        const auto down=[](int a, int b) { return a>=0 ? a/b : -((b-1-a)/b); };
        for (int r=std::max(down(cy-kWindow/2,side),0);r<=std::min(down(cy+kWindow/2,side),29);++r) for (int c=down(cx-kWindow/2,side);c<=down(cx+kWindow/2,side);++c) {
            const auto i=sheets_.find(r*60+(c+120)%60); if (i==sheets_.end()) continue; i->second.used=now_; if (!i->second.share[0].empty()) { ++has; continue; }
            if (i->second.missing || i->second.asked) continue; const Wish w{Wish::Raster,r,(c+120)%60,0}; if (ask) { i->second.asked=true; ask(w); } else open_.push_back({200,w}); }
        if (windowAt_[0]>=0 && windowMip_==mip && std::abs(cx-windowAt_[0])<kWindow/8 && std::abs(cy-windowAt_[1])<kWindow/8 && (has==windowHas_ || now_<windowTime_+(lean ? 2 : .5)) && !(instant && has!=windowHas_)) return;
        const int x0=cx-kWindow/2, y0=cy-kWindow/2, round=60*side; std::vector<std::uint8_t> o(std::size_t(kWindow)*kWindow,0);      // a byte: 0 unknown, else one more than the share; four of them held a phone for 40 ms, ten times on the way down
        for (int y=0;y<kWindow;++y) { const int gy=y0+y; if (gy<0 || gy>=30*side) continue;
            for (int x=0;x<kWindow;) { const int gx=((x0+x)%round+round)%round, run=std::min(kWindow-x,side-gx%side); const auto i=sheets_.find(gy/side*60+gx/side); auto* d=&o[std::size_t(y)*kWindow+std::size_t(x)];
                if (i!=sheets_.end() && !i->second.share[0].empty()) { const auto* s=&i->second.share[mip][std::size_t(gy%side)*std::size_t(side)+std::size_t(gx%side)]; for (int q=0;q<run;++q) d[q]=std::uint8_t(1+(s[q]*254+127)/255); }
                else if (i==sheets_.end()) std::fill_n(d,run,std::uint8_t(1));       // nothing is built there
                x+=run; } }
        gfx::TextureDesc t; t.width=t.height=kWindow; t.format=gfx::PixelFormat::R8; t.data=o.data(); t.mipmaps=true; t.label="built-up window"; drop(dev,window_); window_=dev.createTexture(t);
        windowAt_[0]=cx; windowAt_[1]=cy; windowHas_=has; windowMip_=mip; windowTime_=now_; windowLon_=x0/(60.*side); windowLat_=y0/(30.*side);
        std::size_t held=0; for (const auto& [q,s]:sheets_) held+=!s.share[0].empty();
        while (held>(lean ? 12 : 70)) { Sheet6* old=nullptr; for (auto& [q,s]:sheets_) if (!s.share[0].empty() && s.used<now_ && (!old || s.used<old->used)) old=&s; if (!old) break; for (auto& v:old->share) drain(v); old->asked=false; --held; }
    }
    bool paint(gfx::Device& dev, int l, double metres) {
        const auto& s=levels_[std::size_t(l)]; const double t=texel(l); using F=town::Flat;
        struct { float at[4], more[4]; } u{};
        const auto each=[&](auto&& fn) { for (int y=int(std::floor(s.y-s.half));y<=int(std::floor(s.y+s.half));++y) for (int x=int(std::floor(s.x-s.half));x<=int(std::floor(s.x+s.half));++x) { const auto i=cells_.find(key(x,y)); if (i==cells_.end() || !i->second.part[3].there) continue;
            i->second.part[3].used=now_; u.at[0]=float((x-s.x)/s.half); u.at[1]=float((y-s.y)/s.half); u.at[2]=float(1/s.half); u.at[3]=float(metres); fn(i->second); } };
        // Which cells are known, four corners a cell: the edge of the known city melts into the window.
        struct { float at[4], block[4], known[64][4]; } k{}; const double step=std::max(1.0,std::ceil(s.half*2/14)); const auto known=[&](auto&& there) {
            const int bx=int(std::floor(s.x/step))-7, by=int(std::floor(s.y/step))-7; k.at[0]=float(s.x/step-bx); k.at[1]=float(s.y/step-by); k.at[2]=float(s.half/step);
            for (int j=0;j<16;++j) for (int i=0;i<16;++i) { const int x=int((bx+i)*step), y=int((by+j)*step); k.known[(j*16+i)/4][(j*16+i)%4]=std::min({float(there(x-1,y-1)),float(there(x,y-1)),float(there(x-1,y)),float(there(x,y))}); } };
        bool above=false; if (l>=kFar) for (const auto& [q,b]:blocks_) if (b.color.valid() && b.light.valid()) { const double x=double(q&0xfffff)*4, y=double(q>>20)*4; above|=x<s.x+s.half && x+4>s.x-s.half && y<s.y+s.half && y+4>s.y-s.half; }
        if (!openTargets(dev,{big_,bigKind_},true,true)) return false;
        // Main roads first: thinner than a pixel they keep their width in how much of it they cover. A cell with its own streets wipes them.
        dev.setPipeline(linePipe_); const double pixel=t*.5;
        for (auto& [q,n]:nets_) {
            auto& p=n.part; if (!p.there || !p.index.valid()) continue; const double nx=double(q&0xfffff)*64, ny=double(q>>20)*64; if (nx>=s.x+s.half || nx+64<=s.x-s.half || ny>=s.y+s.half || ny+64<=s.y-s.half) continue;
            u.at[0]=float((nx-s.x)/s.half); u.at[1]=float((ny-s.y)/s.half); u.at[2]=float(64/s.half); dev.setVertexBuffer(p.points); dev.setIndexBuffer(p.index); p.used=now_;
            // From above a road is its whole corridor: verges, banks, both ways.
            static constexpr double near[]{3.4,8,9,11,12}, corridor[]{8,12,17,25,32}; static constexpr float tint[][3]{{.42f,.38f,.34f},{.40f,.39f,.37f},{.41f,.40f,.38f},{.42f,.41f,.39f},{.43f,.42f,.40f}}; const double above=std::clamp((t-.5)/3.5,0.,1.);
            for (int k=0;k<town::Net::Layers;++k) { if (p.first[k+1]==p.first[k]) continue; const double wide=near[k]+(corridor[k]-near[k])*above, drawn=std::max(wide,pixel*1.2); u.at[3]=float(drawn*.5/metres/s.half); u.more[0]=float(std::min(1.,1.5*wide/drawn)); std::copy(tint[k],tint[k]+3,u.more+1); dev.setUniforms(0,&u,sizeof u); dev.drawIndexed(p.first[k+1]-p.first[k],p.first[k]); }
        }
        dev.setPipeline(flatPipe_);
        const auto layers=[&](const Part& p, int from, int to) { if (p.first[to]>p.first[from]) dev.drawIndexed(p.first[to]-p.first[from],p.first[from]); };
        for (int pass=0;pass<3;++pass) each([&](const Cell& c) {
            if (pass==0) { u.more[0]=0; dev.setUniforms(0,&u,sizeof u); dev.setVertexBuffer(square_); dev.setIndexBuffer(quads_); dev.drawIndexed(6); return; }
            const Part& p=c.part[3]; if (!p.points.valid() || !p.index.valid()) return;
            u.more[0]=1; dev.setUniforms(0,&u,sizeof u); dev.setVertexBuffer(p.points); dev.setIndexBuffer(p.index);
            if (pass==1) { layers(p,F::Areas,F::Paths); if (t<4) layers(p,F::Paths,F::Kerbs); if (t<8) layers(p,F::Kerbs,F::Roads); layers(p,F::Roads,F::Marks); if (t<.6) layers(p,F::Marks,F::Cars); if (t<2 && t>.3) layers(p,F::Cars,F::Roofs); }
            if (pass==2) { layers(p,F::Roofs,F::Crowns); if (t>=1) layers(p,F::Crowns,F::Layers); } });
        dev.endPass();
        if (!openTargets(dev,{glow_},true,true)) return false;
        dev.setPipeline(lightPipe_); dev.setIndexBuffer(quads_);
        each([&](const Cell& c) { const Part& p=c.part[3]; if (!p.lights.valid()) return; dev.setUniforms(0,&u,sizeof u); dev.setVertexBuffer(p.lights); dev.drawIndexed(std::min(p.lightCount/4,kLights)*6); });
        dev.endPass();
        if (!openTargets(dev,{color_,mark_},false,true,0,l)) return false;
        known([&](int x, int y) { const auto i=cells_.find(key(x,y)); return i!=cells_.end() && i->second.part[3].there; });
        resolve_.use(dev); dev.setTexture(0,big_); dev.setTexture(1,bigKind_); dev.setTexture(2,glow_); dev.setUniforms(0,&k,sizeof k); dev.draw(3); dev.endPass();
        if (above) {
            if (!openTargets(dev,{color_,mark_},false,true,0,l)) return false;
            known([&](int x, int y) { const auto i=blocks_.find(key(x>>2,y>>2)); const auto at=known_.find(key(x,y)); return at!=known_.end() && i!=blocks_.end() && i->second.color.valid() ? float(at->second)/float(kMelt) : 0.f; });
            over_.use(dev);
            for (const auto& [q,b]:blocks_) if (b.color.valid() && b.light.valid()) {
                const double x=double(q&0xfffff)*4, y=double(q>>20)*4; if (x>=s.x+s.half || x+4<=s.x-s.half || y>=s.y+s.half || y+4<=s.y-s.half) continue;
                k.block[0]=float((s.x-x)/4); k.block[1]=float((s.y-y)/4); k.block[2]=float(s.half/4); dev.setTexture(0,b.color); dev.setTexture(1,b.light); dev.setUniforms(0,&k,sizeof k); dev.draw(3);
            }
            dev.endPass(); return true;
        }
        return true;
    }
    void fillShared(const Frame& f, double pixel) {
        const auto v=f.camera.view(); const auto p=f.camera.proj(float(f.width)/float(f.height),false);
        const auto axis=[&](int r) { return float4{v.at(r,0),v.at(r,1),v.at(r,2),0}; };
        laid_.x=axis(0); laid_.y=axis(1); laid_.z=axis(2); laid_.lens={1/p.at(0,0),1/p.at(1,1),-p.at(0,2),-p.at(1,2)};
        const double n=f.camera.zNear, r=f.camera.zFar; laid_.clip={float(n*r/(r-n)),float(n/(r-n)),float(pixel),float(f.unit)};
        laid_.window={float(windowLon_),float(windowLat_),float(60.*(kSheet>>windowMip_)/kWindow),float(30.*(kSheet>>windowMip_)/kWindow)}; if (!window_.valid() || windowAt_[0]<0) laid_.window.z=0;
        for (int l=0;l<kLevels;++l) { const auto& s=levels_[std::size_t(l)]; laid_.level[l]={float(s.x-anchorX_),float(s.y-anchorY_),float(.5/s.half),s.live && s.drawn ? 1.f : 0.f}; }
        const auto up=f.toSceneAxis(planet::normalize(f.eye));
        // A camera in orbit is set for the lights, one in a street for the street.
        const double open=std::clamp((std::log(std::max(f.altitude,1.))-std::log(2e3))/std::log(2e5/2e3),0.,1.);
        const Vec here=planet::normalize(f.eye);        // the country and its climate: the Earth's axes, not the scene's
        shared_.up={up.x,up.y,up.z,float(pixel)}; shared_.more={float(lamps*(1+open*open*open*open*42)*(1+.8*std::clamp(1.3-f.altitude/800,0.,1.))),float(std::fmod(f.seconds,4096.)),float(f.altitude),float(f.radius)}; shared_.look={float(f.unit),frontHas_==(1ull<<kFronts)-1 ? 1.f : 0.f,float(green(planet::latitude(here),planet::longitude(here))),street_.named() ? float(town::kit(planet::latitude(here),planet::longitude(here))+1) : 0.f};
    }
    HouseBlock block(const Frame& f, const Part& p) const {
        HouseBlock h{}; const auto col=[&](Vec v, float* o) { const auto q=f.toSceneAxis(v); o[0]=float(q.x/f.unit); o[1]=float(q.y/f.unit); o[2]=float(q.z/f.unit); };
        col({1,0,0},h.turn[0]); col({0,1,0},h.turn[1]); col({0,0,1},h.turn[2]); const auto top=f.toSceneAxis(planet::normalize(f.eye)); h.up[0]=float(top.x); h.up[1]=float(top.y); h.up[2]=float(top.z); h.up[3]=float(2*std::tan(f.camera.fovY*.5)/f.height);
        const auto o=f.toScene(p.centre); h.offset[0]=o.x; h.offset[1]=o.y; h.offset[2]=o.z; h.offset[3]=float(f.unit);
        return h;
    }
    static bool inView(const Frame& f, const Part& p) { return seen(f,p.centre,p.reach); }
    static bool seen(const Frame& f, Vec at, double reach) {
        const auto c=f.toScene(at); const auto v=f.camera.view(); const float r=float(reach/f.unit); const float z=-(v.at(2,0)*c.x+v.at(2,1)*c.y+v.at(2,2)*c.z); if (z<-r) return false;
        const float th=std::tan(f.camera.fovY*.5f)*1.3f, as=float(f.width)/float(f.height), x=std::fabs(v.at(0,0)*c.x+v.at(0,1)*c.y+v.at(0,2)*c.z), y=std::fabs(v.at(1,0)*c.x+v.at(1,1)*c.y+v.at(1,2)*c.z);
        const float tx=th*as*(1+std::fabs(f.camera.lensShift.x)), ty=th*(1+std::fabs(f.camera.lensShift.y)); return x<z*tx+r*std::sqrt(1+tx*tx) && y<z*ty+r*std::sqrt(1+ty*ty);
    }
    /// The middle detail of a cell has up to a million corners and a camera under a kilometre looks at a sixteenth of them: only the squares that
    /// `in` lets through, neighbours in one call. What follows the squares, bridges and railways, always goes.
    template<class In, class Do> static void pieces(const Shown& d, In&& in, Do&& go) {
        const auto& s=*d.part; const std::uint32_t end=d.from+d.count, last=s.squares[16]; if (!last) { go(d); return; }
        Shown run=d; run.count=0; const auto add=[&](std::uint32_t a, std::uint32_t b) { a=std::max(a,d.from); b=std::min(b,end); if (b<=a) return; if (run.count && run.from+run.count==a) { run.count=b-run.from; return; } if (run.count) go(run); run.from=a; run.count=b-a; };
        for (int q=0;q<16;++q) if (s.squares[q+1]>d.from && s.squares[q]<end && s.squares[q+1]>s.squares[q] && in(s.centre+Vec{s.ball[q][0],s.ball[q][1],s.ball[q][2]},double(s.ball[q][3]))) add(s.squares[q],s.squares[q+1]);
        add(last,end); if (run.count) go(run);
    }
    static void put(gfx::Device& dev, const Shown& s, const HouseBlock& h) { if (!s.count) return; dev.setUniforms(0,&h,sizeof h); dev.setVertexBuffer(s.part->points); dev.setIndexBuffer(s.part->index); dev.drawIndexed(s.count,s.from); }

    // ---- shaders: the flat sheets
    static constexpr const char* kFlatVertex=R"(
layout(std140) uniform U0 { vec4 uAt, uMore; };
layout(location=0) in vec2 a_pos; layout(location=1) in vec4 a_col; out vec4 v_col;
void main(){ v_col=a_col; gl_Position=vec4(uAt.xy+a_pos*uAt.z,0.,1.); }
)";
    static constexpr const char* kFlatFragment=R"(
layout(std140) uniform U0 { vec4 uAt, uMore; };
in vec4 v_col; layout(location=0) out vec4 o; layout(location=1) out vec4 oKind;
void main(){ o=vec4(v_col.rgb,1.)*uMore.x; oKind=vec4(v_col.a,0.,0.,1.)*uMore.x; }
)";
    static constexpr const char* kLineVertex=R"(
layout(std140) uniform U0 { vec4 uAt, uMore; };
layout(location=0) in vec2 a_pos; layout(location=1) in vec4 a_side;
void main(){ gl_Position=vec4(uAt.xy+a_pos*uAt.z+(a_side.xy*2.-1.)*uAt.w,0.,1.); }
)";
    static constexpr const char* kLineFragment=R"(
layout(std140) uniform U0 { vec4 uAt, uMore; };
layout(location=0) out vec4 o; layout(location=1) out vec4 oKind;
void main(){ o=vec4(uMore.yzw,uMore.x); oKind=vec4(.08,0.,0.,1.); }
)";
    static constexpr const char* kLightVertex=R"(
layout(std140) uniform U0 { vec4 uAt, uMore; };
layout(location=0) in vec2 a_pos; layout(location=1) in vec4 a_how; layout(location=2) in vec4 a_power; out vec2 v_at; out vec4 v_how;
void main(){ v_at=a_how.xy*2.-1.; float r=a_how.z*63.75*(1.+a_power.y*255.); v_how=vec4(a_how.w,a_power.x,r,0.); gl_Position=vec4(uAt.xy+(a_pos+v_at*r/uAt.w)*uAt.z,0.,1.); }
)";
    static constexpr const char* kLightFragment=R"(
in vec2 v_at; in vec4 v_how; layout(location=0) out vec4 o;
void main(){ float d=dot(v_at,v_at); if(d>1.) discard; float e=v_how.y*pow(1.+d*5.,-1.5)*(1.-d); o=vec4(mix(vec3(1.,.50,.17),vec3(1.,.88,.72),v_how.x)*e*.5,1.); }
)";
    static constexpr const char* kResolve=R"(
layout(std140) uniform U0 { vec4 uAt, uBlock; vec4 uKnown[64]; };
uniform sampler2D tex0, tex1, tex2; in vec2 vUv; layout(location=0) out vec4 o; layout(location=1) out vec4 oMark;
float corner(ivec2 c){ if(any(lessThan(c,ivec2(0)))||any(greaterThan(c,ivec2(15)))) return 0.; int i=c.y*16+c.x; return uKnown[i>>2][i&3]; }
void main(){ ivec2 p=ivec2(gl_FragCoord.xy)*2; vec4 c=vec4(0.); float k=0.,w=0.;
  for(int i=0;i<4;i++){ ivec2 q=p+ivec2(i&1,i>>1); vec4 s=texelFetch(tex0,q,0); c+=vec4(s.rgb*s.rgb,1.)*s.a; float a=s.a*texelFetch(tex1,q,0).r; k=max(k,a); }
  vec2 g=uAt.xy+(vUv*2.-1.)*uAt.z; ivec2 b=ivec2(floor(g)); vec2 f=g-vec2(b); f=f*f*(3.-2.*f);
  float known=mix(mix(corner(b),corner(b+ivec2(1,0)),f.x),mix(corner(b+ivec2(0,1)),corner(b+ivec2(1,1)),f.x),f.y);
  vec3 l=textureLod(tex2,vUv,0.).rgb; o=vec4(sqrt(c.rgb/max(c.a,.001)),c.a*.25); oMark=vec4(sqrt(l.r*known),clamp((l.g/max(l.r,.002)-.5)/.38,0.,1.),known,k); }
)";
    // Ready pictures of blocks on the far sheets.
    static constexpr const char* kOver=R"(
layout(std140) uniform U0 { vec4 uAt, uBlock; vec4 uKnown[64]; };
uniform sampler2D tex0, tex1; in vec2 vUv; layout(location=0) out vec4 o; layout(location=1) out vec4 oMark;
float corner(ivec2 c){ if(any(lessThan(c,ivec2(0)))||any(greaterThan(c,ivec2(15)))) return 0.; int i=c.y*16+c.x; return uKnown[i>>2][i&3]; }
void main(){ vec2 e=uBlock.xy+(vUv*2.-1.)*uBlock.z; vec2 dx=dFdx(e),dy=dFdy(e); if(any(lessThan(e,vec2(0.)))||any(greaterThanEqual(e,vec2(1.)))) discard;
  vec4 c=textureGrad(tex0,e,dx,dy), m=textureGrad(tex1,e,dx,dy); vec2 g=uAt.xy+(vUv*2.-1.)*uAt.z; ivec2 b=ivec2(floor(g)); vec2 f=g-vec2(b); f=f*f*(3.-2.*f);
  float known=mix(mix(corner(b),corner(b+ivec2(1,0)),f.x),mix(corner(b+ivec2(0,1)),corner(b+ivec2(1,1)),f.x),f.y), cover=m.g*known;
  if(known<.01) discard; o=vec4(c.rgb,cover); oMark=vec4(m.r*1.41421*sqrt(known),.35,known,m.b>.5?1.:.4); }
)";
    static constexpr const char* kShared=R"(
layout(std140) uniform U3 { vec4 sUp, sMore, sLook, sCar[24]; };
// The lamps of the nearest cars: two cones cut off flat a little below the horizon in front, two red ones behind. p: metres from the eye.
#ifndef LEAN
vec3 carLight(vec3 p,vec3 n){ vec3 s=vec3(0.); for(int i=0;i<12;++i){ vec4 a=sCar[2*i], b=sCar[2*i+1]; if(a.w<.5) break; vec3 v=p-a.xyz; float x=dot(v,b.xyz); vec3 side=cross(sUp.xyz,b.xyz);
    if(x>.05){ if(x<60.) for(int k=-1;k<2;k+=2){ vec3 w=v-side*(float(k)*.62); float y=dot(w,side)/x, z=dot(w,sUp.xyz)/x, l2=dot(w,w); float beam=exp(-y*y*5.5)*smoothstep(.03,-.03,z)*(.18+.82*exp(-(z+.05)*(z+.05)*90.)); s+=vec3(1.,.93,.80)*620.*beam*max(-dot(n,w),0.)/(sqrt(l2)*(l2+.6))*smoothstep(60.,35.,x); } }
    else { x=-x-b.w; vec3 w=v+b.xyz*b.w; float l2=dot(w,w); if(x>-.4&&l2<144.) s+=vec3(1.,.035,.015)*(a.w>1.5?1.1:.32)*max(-dot(n,w)+.06,0.)/(sqrt(l2)*(l2+.35))*smoothstep(-.4,.4,x)*(1.-l2/144.); } } return s; }
#endif
float nightAt(float mu){ return smoothstep(.05,-.07,mu); }
float hash(vec2 p){ vec3 q=fract(vec3(p.xyx)*.1031); q+=dot(q,q.yzx+33.33); return fract((q.x+q.y)*q.z); }
float grain(vec2 p,float wrap){ vec2 i=floor(p),f=p-i; f=f*f*(3.-2.*f); vec2 a=mod(i,wrap),b=mod(i+1.,wrap); return mix(mix(hash(a),hash(vec2(b.x,a.y)),f.x),mix(hash(vec2(a.x,b.y)),hash(b),f.x),f.y); }
float rafts(vec3 p){ float z=floor(p.z), f=p.z-z; return mix(grain(p.xy+z*17.,512.),grain(p.xy+z*17.+17.,512.),f*f*(3.-2.*f)); }      // the same in space
)";
    // Streets, water, parks and the far city laid over the ground.
    // The sky over a town at night: its own light come back from the air. After everything else, where nothing stands.
    // Light round the head of a lamp: the glass itself, and what the eye and the damp air make of it.
    static constexpr int kHalos=240;
    static constexpr const char* kHaloVertex=R"(
layout(std140) uniform U0 { vec4 hLens, hTint, hAt[240]; }; out vec2 v_at; out float v_k;
void main(){ int c=gl_VertexID%6; vec4 a=hAt[gl_VertexID/6]; v_at=vec2(c==1||c==2||c==4?1.:-1.,c==2||c==4||c==5?1.:-1.); float d=length(a.xyz), m=d*hLens.z; v_k=a.w;
  vec4 p=u_viewProj*vec4(place(a.xyz*(1.-min(.5/max(m,1.),.5))),1.); p.xy+=v_at*max(1.5/max(m,1.),hLens.w*5.)*hLens.xy*p.w; gl_Position=p; }
)";
    static constexpr const char* kHaloFragment=R"(
layout(std140) uniform U0 { vec4 hLens, hTint, hAt[240]; }; in vec2 v_at; in float v_k; layout(location=0) out vec4 o;
void main(){ float d=dot(v_at,v_at); if(d>1.) discard; float edge=(1.-d)*(1.-d); o=vec4(rtsEncodeScene(hTint.rgb*v_k*edge*(2.2*exp(-d*90.)+.10/(1.+d*26.))),0.); }
)";
    void halos(gfx::Device& dev, const Frame& f) {
        struct { float lens[4], tint[4], at[kHalos][4]; } u{}; const float far=700; std::vector<Vec> all; lampsNear(f.eye,far,all); if (all.empty()) return;
        std::vector<std::pair<double,Vec>> near; near.reserve(all.size()); for (const auto& p:all) near.push_back({planet::length(p-f.eye),p}); const std::size_t n=std::min(near.size(),std::size_t(kHalos)); std::partial_sort(near.begin(),near.begin()+std::ptrdiff_t(n),near.end(),[](const auto& a, const auto& b) { return a.first<b.first; });
        const double last=n==std::size_t(kHalos) ? near[n-1].first : far; for (std::size_t i=0;i<n;++i) { const auto q=f.toScene(near[i].second); u.at[i][0]=q.x; u.at[i][1]=q.y; u.at[i][2]=q.z; u.at[i][3]=float(std::clamp((last-near[i].first)/(last*.2),0.,1.)); }
        const auto p=f.camera.proj(float(f.width)/float(f.height),false); u.lens[0]=p.at(0,0); u.lens[1]=p.at(1,1); u.lens[2]=float(f.unit); u.lens[3]=float(2*std::tan(f.camera.fovY*.5)/f.height); const float k=lampGlow/60; u.tint[0]=k; u.tint[1]=k*.74f; u.tint[2]=k*.44f;
        dev.setPipeline(haloPipe_); bindSun(renderer_); dev.setUniforms(0,&u,sizeof u); dev.draw(std::uint32_t(n*6)); }
    static constexpr const char* kGlowVertex="out vec2 vUv; void main(){ vUv=vec2((gl_VertexID<<1)&2,gl_VertexID&2); gl_Position=vec4(vUv*2.-1.,.99998,1.); }\n";
    static constexpr const char* kGlow=R"(
layout(std140) uniform U0 { vec4 uLens,uX,uY,uZ,uClip,uUp,uEast,uNorth,uAt,uGeo,uWindow,uGrain,uLevel[13]; };
uniform highp sampler2D tex9; in vec2 vUv; layout(location=0) out vec4 o;
void main(){ vec2 s=(vUv*2.-1.-uLens.zw)*uLens.xy; vec3 d=normalize(uX.xyz*s.x+uY.xyz*s.y-uZ.xyz), over=normalize(aEye.xyz);
  float rise=max(dot(d,over),0.), dark=nightAt(dot(over,aTo.xyz))*smoothstep(25000.,2000.,sMore.z); if(dark<=0.) discard;
  vec2 to=vec2(dot(d,uEast.xyz),-dot(d,uNorth.xyz))*.0006*(1.-rise); float lit=textureLod(tex9,uGeo.xy+to,2.).r;
  o=vec4(rtsEncodeScene(vec3(1.,.66,.42)*lit*lit*dark*sMore.x*(.008+.034*exp(-rise*4.5))),0.); }
)";
    // Five strips along the edge of a carriageway: the gutter, the face of the stone, its worn edge, its top, the pavement that rises to it.
    static constexpr const char* kKerbVertex=R"(
layout(std140) uniform U0 { vec4 uLens,uX,uY,uZ,uClip,uUp,uEast,uNorth,uAt,uGeo,uWindow,uGrain,uLevel[13]; vec4 kAt[288]; };
layout(location=0) in vec4 a_at; out vec3 v_p; out vec3 v_n; out vec4 v_k;
void main(){ vec4 a=kAt[gl_InstanceID*3], h=kAt[gl_InstanceID*3+1], u=kAt[gl_InstanceID*3+2]; vec3 left=cross(u.xyz,h.xyz);
  vec2 P[6]=vec2[6](vec2(-.32,.003),vec2(.02,.003),vec2(.03,.098),vec2(.055,.118),vec2(.20,.120),vec2(1.25,-.05)); vec2 N[5]=vec2[5](vec2(0.,1.),vec2(-.99,.12),vec2(-.62,.78),vec2(0.,1.),vec2(.05,1.));
  int i=int(a_at.y+.5); vec2 p=P[i+int(a_at.z+.5)]; if(i==1&&a_at.z<.5) p.y=-.06; float at=a_at.x<.5?0.:1., ends=floor(h.w+.5), low=at<.5?mod(ends,2.):floor(ends*.5); p.y*=u.w*(low>.5?.16:1.);
  v_k=vec4((at-.5)*a.w,p.x,float(i),a_at.z); v_n=normalize(left*N[i].x+u.xyz*N[i].y); v_p=a.xyz*uClip.w+h.xyz*((at-.5)*(a.w+.012))+left*p.x+u.xyz*p.y; gl_Position=u_viewProj*vec4(place(v_p/uClip.w*(i==0?.9996:.9994)),1.); }
)";
    // From above kAfar no street is drawn: what is left of kLay is built land and its light. A phone paid for all of it
    // over the whole picture, 100 ms of 200 at three thousand kilometres. Nothing here but what kLay does there: a change of one belongs to the other.
    static constexpr double kAfar=65000;      // on a phone a pixel is a hundred metres wide there: streets are gone sooner than for a computer, whose sheets fade from 130 to 95 km
    static constexpr const char* kSpread=R"(
in vec2 vUv; layout(std140) uniform U0 { vec4 uLens,uX,uY,uZ,uClip,uUp,uEast,uNorth,uAt,uGeo,uWindow,uGrain,uLevel[13]; };
uniform highp sampler2D tex1; uniform highp sampler2D tex2; uniform highp sampler2D tex8; uniform highp sampler2D tex9; uniform highp sampler2D tex10;
layout(location=0) out vec4 o;
void main(){
  float sea=textureLod(tex2,vUv,0.).a; if(sea<=-6.) discard;
  vec2 s=(vUv*2.-1.-uLens.zw)*uLens.xy; vec3 d=normalize(uX.xyz*s.x+uY.xyz*s.y-uZ.xyz); vec2 h=hit(aEye.xyz,d,sMore.w); if(h.x<=0.||h.x>=1e29) discard;
  float t=h.x; vec3 P=d*t, q=vec3(dot(P,uEast.xyz),dot(P,uNorth.xyz),dot(P,uUp.xyz))+uAt.xyz;
  float U=uUp.w+q.z, x=U*uEast.w-q.y*uNorth.w, dl=atan(q.x,x), df=atan(U*uNorth.w+q.y*uEast.w,length(vec2(q.x,x)))-atan(uNorth.w,uEast.w);
  float foot=t*uClip.z; vec3 up=normalize(P+aEye.xyz); float mu=dot(up,aTo.xyz), nv=max(-dot(d,up),.02), night=nightAt(mu)*sMore.x, wide=foot/sqrt(nv);
  vec2 g=vec2(uGeo.x+dl/6.2831853,uGeo.y-df/3.14159265), gw=vec2(fract(g.x),g.y); float shine=textureLod(tex9,gw,max(0.,log2(wide/4887.))).r, built=textureLod(tex10,gw,max(0.,log2(wide/9774.))).r; shine*=shine; built*=built;
  if(uWindow.z>0.){ vec2 e=vec2(fract(g.x-uWindow.x+.25)-.25,g.y-uWindow.y)*uWindow.zw; vec2 m=abs(e-.5); float in1=smoothstep(.5,.44,max(m.x,m.y));
    if(in1>0.){ float b=textureLod(tex8,e,max(0.,log2(wide*uWindow.z/19575.))).r*255., f=max(b-1.,0.)/254.; f*=f; in1*=min(b,1.)*smoothstep(12000.,4500.,wide); shine=mix(shine,min(shine*(.15+f)/(.15+built),1.)*smoothstep(0.,.06,f)*min(.22+1.05*f,1.),in1); built=mix(built,f,in1); } }
  float A=min(built*1.3,.93)*smoothstep(-6.,-.5,sea); vec3 glow=mix(vec3(1.2,.72,.33),vec3(1.12,.74,.42),smoothstep(.1,.9,shine))*(shine*shine*.030)*night;
  if(A<.004&&dot(glow,vec3(1.))<1e-5) discard;
  vec3 L,T; airThrough(d,t,L,T); vec3 sun=airSunAt(max(length(P+aEye.xyz),aSize.x),mu)*.31830989, sky=airSky(mu)*.31830989;
  vec3 r=vec3(.182,.174,.150)*(sun*max(mu,0.)*smoothstep(-.02,.04,mu)+sky);
  o=vec4(rtsEncodeScene((r*A+glow)*T+L*A),A); }
)";
    // WHOLE: only where nothing of the bare ground will be seen through it. THIN: from above the houses. MID: a phone over the roofs, a pixel wider than a hand: no stuff of the streets under the lens, no banks, no light between the walls.
    static constexpr const char* kLay=R"(
#if !defined(THIN) && !defined(MID) && !defined(WHOLE)
#define FINE
#endif
#ifdef KERB
in vec3 v_p; in vec3 v_n; in vec4 v_k; layout(std140) uniform U0 { vec4 uLens,uX,uY,uZ,uClip,uUp,uEast,uNorth,uAt,uGeo,uWindow,uGrain,uLevel[13]; vec4 kAt[288]; };
#else
in vec2 vUv; layout(std140) uniform U0 { vec4 uLens,uX,uY,uZ,uClip,uUp,uEast,uNorth,uAt,uGeo,uWindow,uGrain,uLevel[13]; };
#endif
uniform highp sampler2D tex1; uniform highp sampler2D tex2; uniform highp sampler2DArray tex6; uniform highp sampler2DArray tex7; uniform highp sampler2D tex8; uniform highp sampler2D tex9; uniform highp sampler2D tex10; uniform highp sampler2DArray tex11; uniform highp sampler2DArray tex12;
layout(location=0) out vec4 o;
bool inside(int l,vec2 c,out vec2 uv){ uv=(c-uLevel[l].xy)*uLevel[l].z+.5; vec2 e=abs(uv-.5); return uLevel[l].w>.5&&max(e.x,e.y)<.485; }
// Colour and how much of it is drawn; light, its tone, how far the map knows the place, kind.
void sheet(int l,vec2 c,vec2 along,out vec4 a,out vec4 m){ a=vec4(0.); m=vec4(0.); vec2 uv=(c-uLevel[l].xy)*uLevel[l].z+.5, s=along*uLevel[l].z;
#ifdef THIN
  // Straight from above the four looks would fall on one and the same place.
  if(dot(s,s)*float(textureSize(tex6,0).x*textureSize(tex6,0).x)<1.){ vec3 q=vec3(uv,float(l)); vec4 t=textureLod(tex6,q,0.),u=textureLod(tex7,q,0.); a=vec4(t.rgb*t.rgb,t.a); m=vec4(u.r*u.r,u.g*u.r*u.r,u.b,u.a); return; }
#endif
  float big=1e-4; for(int i=0;i<4;i++){ vec3 q=vec3(uv+s*((float(i)+.5)*.25-.5),float(l)); vec4 t=textureLod(tex6,q,0.),u=textureLod(tex7,q,0.); a+=vec4(t.rgb*t.rgb*(t.a+1e-4),t.a); big+=t.a+1e-4; m+=vec4(u.r*u.r,u.g*u.r*u.r,u.b,0.); m.a=max(m.a,u.a); }
  a.rgb/=big; a.a*=.25; m.xyz*=.25; }
// Streets nobody has mapped for us yet: a bent net with a mean of one, for the light (x) and as a line (y), and roofs (z).
vec3 net(vec2 p,float foot){ vec2 q=p+(vec2(grain(p/512.,16.),grain(p/512.+7.5,16.))-.5)*190.+(vec2(grain(p/2048.,4.),grain(p/2048.+2.5,4.))-.5)*900.;
  vec2 b=abs(fract(q/vec2(128.,81.92))-.5)*vec2(128.,81.92); float f=max(foot,3.); vec2 B=1.-smoothstep(vec2(4.),vec2(4.+f*1.5),vec2(64.,40.96)-b); float small=max(B.x,B.y), ms=(8.+f*1.5)*(1./128.+1./81.92);
  return vec3(.70+.30*small/max(ms,.05),small*.6,grain(q/11.,8192./11.)*.5+grain(q/29.,8192./29.)*.5); }
bool river(int l,vec2 c){ vec2 uv; for(;l<13;l++) if(inside(l,c,uv)) return textureLod(tex7,vec3(uv,float(l)),0.).a>.885; return true; }
// The share of water round a place, metres: .5 at a bank, 1 as far from it. Even in steps of a twentieth, and those are lost in the grain of the ground.
float soak(int l,vec2 c,float r,float turn){ float s=0.; for(int i=0;i<18;i++){ float w=float(i)*2.39996+turn; vec2 p=c+vec2(cos(w),sin(w))*sqrt((float(i)+.5)/18.)*r*uAt.w, uv; float a=1.; for(int k=l;k<13;k++) if(inside(k,p,uv)){ a=smoothstep(.80,.93,textureLod(tex7,vec3(uv,float(k)),0.).a); break; } s+=a; } return s/18.; }
// Plates of dried ground, `wrap` of them before they come again: how far their joints are, and the tone of each.
vec2 plates(vec2 p,float wrap){ vec2 i=floor(p),f=p-i; float a=9.,b=9.,t=0.; for(int y=-1;y<=1;y++) for(int x=-1;x<=1;x++){ vec2 k=vec2(x,y), id=mod(i+k,wrap), q=k+.15+.7*vec2(hash(id),hash(id+31.7))-f; float e=length(q); if(e<a){ b=a; a=e; t=hash(id+7.3); } else b=min(b,e); } return vec2(b-a,t); }
// How far along a way over the water, 0..1, its bank stands; 2 where none does.
float bank(int l,vec2 c,vec2 way,float steps){ float a=0.; for(float i=1.;i<=steps;i++){ float b=i/steps; b*=.35+.65*b; if(!river(l,c+way*b)){ for(int k=0;k<6;k++){ float n=(a+b)*.5; if(river(l,c+way*n)) a=n; else b=n; } return b; } a=b; } return 2.; }
// Dressed stone of an embankment: metres along it, down from its edge and up from the water.
vec3 ashlar(vec2 q,float up,float foot){ float row=floor(q.y/.42); vec2 b=vec2(fract(q.x/1.1+.5*mod(row,2.)),fract(q.y/.42)); vec2 e=min(b,1.-b)*vec2(1.1,.42); float fine=1.-smoothstep(.03,.15,foot);
  vec3 s=vec3(.235,.215,.175)*(.86+.28*mix(.5,grain(vec2(floor(q.x/1.1+.5*mod(row,2.)),row)+.5,256.),fine))*(.8+.4*grain(q*vec2(.35,.12),256.)); s*=1.-.4*fine*smoothstep(.02+foot,.0,min(e.x,e.y));
  float run=grain(vec2(q.x*.9,q.y*.05),256.)*.6+grain(vec2(q.x*3.1,q.y*.1),1024.)*.4; s=mix(s,vec3(.42,.40,.36),smoothstep(.60,.78,run)*.55); s*=1.-.5*smoothstep(.45,.28,run);
  s=mix(s,vec3(.33,.31,.27),smoothstep(.36,.30,q.y)); return mix(s,vec3(.035,.042,.022),smoothstep(1.3,.5,up+grain(vec2(q.x*.7,3.),256.)*.6)); }
// What lies about on a street, a cell at a time: leaves, the ends of cigarettes, scraps of paper, pebbles. Colour and how much of it is there.
vec4 scraps(vec2 p,float cell,float many,float foot,bool small){
  vec2 q=p/cell, id=mod(floor(q),256./cell), f=(fract(q)-.5)*cell; float h=hash(id+3.7); if(h>many) return vec4(0.); h/=max(many,1e-3); float a=hash(id+11.3)*6.2832, w=hash(id+23.1), z=hash(id+5.9);
  f-=(vec2(hash(id+31.7),hash(id+47.3))-.5)*cell*.55; f=vec2(f.x*cos(a)+f.y*sin(a),f.y*cos(a)-f.x*sin(a)); float e=max(foot*.7,.0008);
  if(small){ if(w<.55) return vec4(mix(vec3(.62,.60,.55),vec3(.52,.28,.10),step(.004,f.x)),smoothstep(e,-e,max(abs(f.x)-.013,abs(f.y)-.0036))); float r=.003+.005*z; return vec4(mix(vec3(.10,.095,.085),vec3(.34,.32,.29),z),smoothstep(e,-e,length(f)-r)); }
  if(w<.84){ float n=.022+.022*z, x=f.x/n, y=abs(f.y+.1*n*x*x); float leaf=(1.-x*x)*(.46+.10*sin(x*14.+z*9.))*n; vec3 c=z<.35?vec3(.20,.105,.035):z<.62?vec3(.33,.21,.05):z<.85?vec3(.13,.075,.04):vec3(.14,.17,.035); c*=.75+.5*smoothstep(0.,.35*n,y); return vec4(c,smoothstep(e,-e,y-leaf)*step(abs(x),1.)); }
  vec2 s=vec2(.012+.018*z,.008+.012*w); return vec4(w>.95?vec3(.45,.08,.06):vec3(.58,.57,.53),smoothstep(e,-e,max(abs(f.x)-s.x,abs(f.y)-s.y+.004*sin(f.x*200.)))); }
// The street round a puddle, as still water shows it: a broken line of roofs and the sky over them.
vec3 mirrored(vec3 re,vec3 up,vec3 sky,vec3 sun,float mu,float night){
  float h=dot(re,up); vec3 side=re-up*h; vec2 w=vec2(dot(side,uEast.xyz)/max(length(uEast.xyz),1e-6),dot(side,uNorth.xyz)/max(length(uNorth.xyz),1e-6)); float turn=atan(w.y,w.x)*2.546, id=floor(turn), top=.38+.55*hash(vec2(id,3.7));
  vec3 wall=vec3(.30,.27,.23)*(sky*.45+sun*max(mu,0.)*.12);
  if(night>0.){ vec2 q=vec2(fract(turn)*11.,h*34.), g=abs(fract(q)-.5); wall+=night*vec3(1.,.66,.34)*(.012+.15*smoothstep(.26,.18,g.x)*smoothstep(.36,.26,g.y)*step(.66,hash(vec2(id*7.+floor(q.x),floor(q.y))))); vec2 l=vec2((fract(turn*.5)-.5)*1.6,(h-.26)*.35); wall+=night*vec3(1.,.70,.40)*.0016/(.0007+dot(l,l)); }
  return mix(wall,sky*mix(1.4,.85,h),smoothstep(top-.012,top+.012,h)); }
void main(){
#ifdef KERB
  vec3 P=v_p; float t=length(P); vec3 d=P/max(t,1e-4);
#else
#ifdef WHOLE
  vec2 at0=vUv*vec2(uX.w,uY.w);
#define vUv at0
#endif
  vec2 s=(vUv*2.-1.-uLens.zw)*uLens.xy; vec3 d=normalize(uX.xyz*s.x+uY.xyz*s.y-uZ.xyz); float along=max(-dot(d,uZ.xyz),1e-4);
  float back=1.-textureLod(tex1,vUv,0.).r, t;
  if(back<=0.) discard;
  { float z=uClip.x/(back+uClip.y)/along; t=(z>50.?50.*exp(z/50.-1.):z)*uClip.w; }
  if(sMore.z>40000.){ vec2 h=hit(aEye.xyz,d,sMore.w); if(h.x>0.&&h.x<1e29) t=mix(t,h.x,smoothstep(40000.,90000.,sMore.z)); }
  vec3 P=d*t;
#endif
  vec3 q=vec3(dot(P,uEast.xyz),dot(P,uNorth.xyz),dot(P,uUp.xyz))+uAt.xyz;
  // Longitude and latitude from the anchor, exact near it: no large number is ever subtracted.
  float U=uUp.w+q.z, x=U*uEast.w-q.y*uNorth.w, dl=atan(q.x,x), rho=length(vec2(q.x,x)), dr=q.x*q.x/(rho+x+1e-6); if(x<0.) dr=rho-x;
  float df=atan(q.y-dr*uNorth.w,U+dr*uEast.w), tl=uNorth.w/uEast.w;
  float foot=t*uClip.z; vec3 up=normalize(P+aEye.xyz); float mu=dot(up,aTo.xyz), nv=max(-dot(d,up),.02), night=nightAt(mu)*sMore.x;
  vec2 c=vec2(dl*2607.5946,-(df*(1.+df*(tl*.5+df*(1.+2.*tl*tl)/6.)))/uEast.w*2607.5946);     // cells of zoom 14
  vec3 flatD=d-up*dot(d,up); float fl=length(flatD); vec2 dir=fl>1e-3?vec2(dot(flatD,uEast.xyz),-dot(flatD,uNorth.xyz))/fl:vec2(0.);
  // The far city: how much of the ground is built and how it shines at night.
  vec2 g=vec2(uGeo.x+dl/6.2831853,uGeo.y-df/3.14159265); float wide=foot/sqrt(nv);
  vec2 gw=vec2(fract(g.x),g.y); float shine=textureLod(tex9,gw,max(0.,log2(wide/4887.))).r, built=textureLod(tex10,gw,max(0.,log2(wide/9774.))).r; shine*=shine; built*=built;
  if(uWindow.z>0.){ vec2 e=vec2(fract(g.x-uWindow.x+.25)-.25,g.y-uWindow.y)*uWindow.zw; vec2 m=abs(e-.5); float in1=smoothstep(.5,.44,max(m.x,m.y));
    if(in1>0.){ float b=textureLod(tex8,e,max(0.,log2(wide*uWindow.z/19575.))).r*255., f=max(b-1.,0.)/254.; f*=f; in1*=min(b,1.)*smoothstep(12000.,4500.,wide); shine=mix(shine,min(shine*(.15+f)/(.15+built),1.)*smoothstep(0.,.06,f)*min(.22+1.05*f,1.),in1); built=mix(built,f,in1); } }
  float sea=
#ifdef KERB
  1.;
#else
  textureLod(tex2,vUv,0.).a;
#endif
  float dry=smoothstep(-6.,-.5,sea);
  vec4 a=vec4(0.),m=vec4(0.); int lev=13; float cover=0., known=0.; float fs=max(foot,foot/nv*.25); bool got=false; vec2 uv;
  if(sMore.z<130000.){
    vec2 smear=dir*max(foot/nv-foot,0.)*uAt.w*.9; float want=log2(max(fs*.9,.0313)/.03125); int l0=int(want);
    for(int l=l0;l<13;l++) if(inside(l,c,uv)){ sheet(l,c,smear,a,m); got=true; lev=l;
      float k=l==l0?fract(want):0.;
#ifdef THIN
      k=max(k*2.-1.,0.);      // the second sheet only where it is nearly due: half of the heights do with one
#endif
      vec2 e=abs(uv-.5); k=max(k,smoothstep(.40,.485,max(e.x,e.y))); vec2 u2; if(k>0.&&l<12&&inside(l+1,c,u2)){ vec4 a2,m2; sheet(l+1,c,smear,a2,m2); a=mix(a,a2,k); m=mix(m,m2,k); } else if(l==12) a.a*=1.-k; break; }
    if(got){ float fade=
#ifdef THIN
      smoothstep(65000.,48000.,sMore.z);
#else
      smoothstep(130000.,95000.,sMore.z);
#endif
       known=m.b*fade; cover=a.a*fade;
#ifdef FINE
       // Close by, the dots of the sheet are larger than those of the frame, and the kind of a place cannot be mixed with its neighbour's: the water ended in steps, with a rim of what lies between
       // water and nothing. Its line goes through the middle of the dots, and on either side stands what is there.
       if(m.a>.02&&foot<.03125*exp2(float(lev))&&lev<12){ vec2 at=((c-uLevel[lev].xy)*uLevel[lev].z+.5)*float(textureSize(tex7,0).x)-.5, f=fract(at); ivec2 b=ivec2(floor(at)); vec4 wx=vec4((1.-f.x)*(1.-f.x)*(1.-f.x),f.x*f.x*(3.*f.x-6.)+4.,0.,f.x*f.x*f.x)/6., wy=vec4((1.-f.y)*(1.-f.y)*(1.-f.y),f.y*f.y*(3.*f.y-6.)+4.,0.,f.y*f.y*f.y)/6.; wx.z=1.-wx.x-wx.y-wx.w; wy.z=1.-wy.x-wy.y-wy.w;
         float s=0., best0=0., best1=0.; ivec2 dryAt=b, wetAt=b; for(int y=0;y<4;y++) for(int x=0;x<4;x++){ ivec2 k=b+ivec2(x-1,y-1); float w=wx[x]*wy[y]; if(texelFetch(tex7,ivec3(k,lev),0).a>.885){ s+=w; if(w>best1){ best1=w; wetAt=k; } } else if(w>best0){ best0=w; dryAt=k; } }
         if(best1>0.&&best0>0.){ vec2 g9=c*uGrain.x+uGeo.zw; bool in9=s+(grain(g9*11.,2816.)-.5)*.30>.5; vec4 t=texelFetch(tex6,ivec3(in9?wetAt:dryAt,lev),0); a=vec4(t.rgb*t.rgb,in9?1.:t.a); m.a=texelFetch(tex7,ivec3(in9?wetAt:dryAt,lev),0).a; cover=a.a*fade; } }
#endif
     } }
#ifndef WHOLE
  // Bare land, nearly all of the Earth: nothing below is worked out for it. The bank of a pond in open country is painted where the sheet itself is silent.
#if defined(FINE) && !defined(KERB)
  if(max(cover,built*1.3*dry)<.002&&(night<=0.||max(shine*shine*.03,m.r)*night<1e-6)&&(!got||foot>=.05)) discard;
#elif defined(THIN) || defined(MID)
  if(max(cover,built*1.3*dry)<.004&&(night<=0.||max(shine*shine*.03,m.r)*night<1e-5)) discard;
#endif
#endif
  // Built land seen from afar keeps the mean colour of roofs and streets.
  vec3 web=vec3(1.,0.,.5); float close=
#ifdef THIN
    (1.-smoothstep(12.,28.,foot))
#else
    (1.-smoothstep(30.,120.,foot))
#endif
    *step(known,.995); if(close>0.&&shine+built>.02) web=mix(web,net(c*uGrain.x+uGrain.zw,foot),close);
  float share=min(built*1.3,.93)*dry; vec3 town=vec3(.182,.174,.150)*(1.+(web.z-.5)*1.1*close*(1.-smoothstep(4.,16.,foot)))*mix(1.,.55,web.y*close); share*=(1.-known)*(1.-cover); float A=min(share+cover,1.);
  vec3 base=(town*share+a.rgb*cover)/max(A,1e-4);
  vec3 body=base; float kind=m.a*255.; bool wet=kind>225.&&cover>.5; if(kind>185.&&kind<215.&&cover>.5) discard;      // ruins: Town.h, kRuins
#ifndef KERB
  bool dirt=kind>132.&&kind<180.&&cover>.1;
#ifndef WHOLE
  // Between a street and water the kinds blend through these numbers too: there something higher lies a texel away.
  if(dirt&&lev<13){ vec2 u5=(c-uLevel[lev].xy)*uLevel[lev].z+.5; float t5=1.6/float(textureSize(tex7,0).x), l5=float(lev); dirt=max(max(textureLod(tex7,vec3(u5+vec2(t5,0.),l5),0.).a,textureLod(tex7,vec3(u5-vec2(t5,0.),l5),0.).a),max(textureLod(tex7,vec3(u5+vec2(0.,t5),l5),0.).a,textureLod(tex7,vec3(u5-vec2(0.,t5),l5),0.).a))<.71; }
#endif
  if(dirt) A*=.94;      // a dirt road (Town.h, dirt): the ground of the place shows through it
#endif
#ifdef WHOLE
  // The rim of a dry lake is torn, and the line of the water runs between the dots (below): the ground stays under both.
  if(kind>121.&&kind<126.) A=0.;
  if(kind>30.&&foot<.1&&lev<12){ vec2 o7=vec2(1.7*.03125*exp2(float(lev))*uAt.w,0.); int n7=int(river(lev,c+o7))+int(river(lev,c-o7))+int(river(lev,c+o7.yx))+int(river(lev,c-o7.yx)); if(n7!=(wet?4:0)) A=0.; }
  o=vec4(step(.998,A),0.,0.,1.);
#else
  // Between the streets and the houses the map is silent: worn grass where it rains, trodden earth where it does not.
#ifndef THIN
  float gap=known*(1.-cover)*smoothstep(.015,.07,built)*dry*(1.-smoothstep(.5,2.,foot)); if(gap>0.&&cover<.5){ vec2 g2=vec2(c.x,c.y)*uGrain.x+uGeo.zw; float bald=smoothstep(.40,.62,grain(g2*.13,256.)*.6+grain(g2*.9,256.)*.4+.32-.40*sLook.z); base=mix(vec3(.052,.078,.022),vec3(.175,.138,.094),bald); kind=bald>.5?150.:80.; float paved=smoothstep(.44,.56,grain(g2*.045+5.,256.)*.55+grain(g2*.31,256.)*.15+.62*smoothstep(.12,.62,built)-.05); base=mix(base,vec3(.165,.158,.146),paved); if(paved>.5) kind=40.; A=max(A,gap); cover=max(cover,gap); }
#ifdef FINE
  // A lake or a pond in open country ends in wet mud, torn by the lie of the ground, not along a cut.
  if(got&&!wet&&gap<=0.&&cover<.5&&built<.07&&foot<.05){ vec2 g3=vec2(c.x,c.y)*uGrain.x+uGeo.zw; float near3=0.; for(int i=0;i<4;i++){ vec2 o2=vec2(i<2?1.:-1.,i==0||i==3?1.:-1.)*2.2*uAt.w; near3+=float(river(lev,c+o2)); }
    if(near3>0.){ near3=soak(lev,c,3.4,grain(g3*7.,2048.)*.8); near3+=(grain(g3*.35,256.)*.5+grain(g3*1.6,512.)*.3+grain(g3*6.,1536.)*.2-.5)*.42*smoothstep(0.,.08,near3); }
    float damp3=smoothstep(.10,.34,near3)*(1.-smoothstep(.02,.05,foot))*.78, all3=max(A,damp3); if(damp3>0.){ base=mix(vec3(.058,.046,.032)*(.75+.5*grain(g3*9.,2048.)),base,clamp(A/max(all3,1e-4),0.,1.)); A=all3; } }
#endif
#endif
  vec2 pm=vec2(c.x,c.y)*uGrain.x+uGeo.zw;            // metres, the pattern repeats every 256
  // What a lake leaves when it is gone for the season: a crust in plates with raised joints, whiter where the last water stood; fine cracks in the silt.
  if(kind>0.&&kind<121.&&cover>0.&&cover<.99&&lev<12){ vec2 u6=(c-uLevel[lev].xy)*uLevel[lev].z+.5; float t6=1.2/float(textureSize(tex7,0).x), l6=float(lev), k6=255.*max(max(textureLod(tex7,vec3(u6+vec2(t6,0.),l6),0.).a,textureLod(tex7,vec3(u6-vec2(t6,0.),l6),0.).a),max(textureLod(tex7,vec3(u6+vec2(0.,t6),l6),0.).a,textureLod(tex7,vec3(u6-vec2(0.,t6),l6),0.).a)); if(k6>121.&&k6<130.) A=0.; }      // between its first dot and nothing
  if(kind>121.&&kind<130.&&cover>.05){ vec3 q=mat3(.36,.48,-.8,-.8,.6,0.,.48,.64,.6)*(P+aEye.xyz)*.045; float wide=mix(rafts(q),.5,smoothstep(3.,14.,foot)), torn=mix(rafts(q*7.),.5,smoothstep(.6,3.,foot)), in5=clamp((kind-122.)/7.,0.,1.); vec2 w2=pm+(vec2(grain(pm*.5,128.),grain(pm*.5+9.,128.))-.5)*1.7, p1=plates(w2*.5,128.), p2=plates(w2*3.,768.); float f5=max(foot,foot/nv*.4); float n1=(1.-smoothstep(.10,.40,f5))*smoothstep(.35,.9,in5+(torn-.5)*.8), n2=1.-smoothstep(.015,.07,f5);
    A*=smoothstep(.30,.62,in5*1.6+torn*.7); base*=mix(vec3(.74,.71,.66),vec3(1.06),smoothstep(.30,.68,wide*.6+torn*.4)); base*=1.+n1*((p1.y-.5)*.22+.20*(1.-smoothstep(.05+f5,.20+f5,p1.x))-.45*(1.-smoothstep(.012+f5*.5,.035+f5,p1.x))*(1.-smoothstep(.02,.08,f5))); base*=1.-n2*.40*(1.-smoothstep(.02+f5*2.,.07+f5*3.,p2.x))*smoothstep(.72,.44,wide); }
  // A river of a town lies deeper than its streets. The ground of the planet does not know that: the eye's ray goes on under the
)"
R"(  // sheet until it meets the water or the wall where the sheet's water ends. Piers stand in the sheet as islands.
  vec3 gn=up; float deep=0.; bool stone=false; vec2 low=c; 
#ifdef FINE
  if(wet&&kind>246.&&foot<4.){ deep=uGrain.y*smoothstep(.02,.10,textureLod(tex10,gw,2.).r)*(1.-smoothstep(1.5,4.,foot));
    if(deep>.2){ vec2 way=dir*min(deep*sqrt(max(1.-nv*nv,0.))/nv,500.)*uAt.w; float h=bank(lev,c,way,28.);
      if(h<1.5){ stone=true; wet=false; low=c+way*h; vec2 e=vec2(max(.7,foot)*uAt.w,0.), n=vec2(float(river(lev,low+e.xy))-float(river(lev,low-e.xy)),float(river(lev,low+e.yx))-float(river(lev,low-e.yx)))+vec2(float(river(lev,low+e.xx*.7))-float(river(lev,low-e.xx*.7)))*.7+vec2(1.,-1.)*(float(river(lev,low+vec2(e.x,-e.x)*.7))-float(river(lev,low+vec2(-e.x,e.x)*.7)))*.7;
        n=length(n)>.1?normalize(n):-dir; gn=normalize(uEast.xyz)*n.x-normalize(uNorth.xyz)*n.y; vec2 at=low*uGrain.x+uGeo.zw; base=ashlar(vec2(dot(at,vec2(-n.y,n.x)),deep*h),deep*(1.-h),foot); }
      else low=c+way; } }
#endif
#ifndef THIN
  if(foot<.6&&cover>0.&&!wet&&!stone){ float near=1.-smoothstep(.15,.6,foot);
    float n=grain(pm*1.,256.)*.5+grain(pm*8.,2048.)*.5*(1.-smoothstep(.03,.12,foot)), fine=grain(pm*64.,16384.)*(1.-smoothstep(.004,.016,foot));
    float k=1.+near*(n-.42)*(kind<30.?.35:kind<100.?.55:.4)+(fine-.5)*(1.-smoothstep(.004,.016,foot))*.55; if(kind>70.&&kind<100.) base=mix(base,base*vec3(1.25,1.05,.7),grain(pm*.35,256.)*near*.5);
    if(kind>30.&&kind<60.&&sLook.y<.5){ vec2 j=abs(fract(pm*2.)-.5)*.5; float line=smoothstep(.012+foot,.004,.25-max(j.x,j.y)); k*=1.-line*.35*(1.-smoothstep(.02,.1,foot)); }
    base*=k; }
#endif
#if !defined(THIN) && !defined(KERB)
  // Its edge is torn over a metre, wheels have pressed two tracks into it, dust and small stones lie between them and at the sides.
  if(dirt){ float near4=1.-smoothstep(.12,.5,foot), deep4=min((kind-140.)/24.,1.), n4=grain(pm*.7+11.,256.)*.5+grain(pm*2.6,1024.)*.3*near4+grain(pm*11.,2816.)*.2*near4;
    float at4=mix(.45,clamp(.42+(n4-.5)*2.6,.04,.86),near4), soft4=mix(.45,.12,near4); A*=smoothstep(at4-soft4,at4+soft4,deep4);
    float track=smoothstep(.25,.75,clamp((kind-164.)/10.,0.,1.)+(n4-.5)*1.8); base*=mix(1.06+.45*(n4-.5),.86+.35*(n4-.5),track);
#ifdef FINE
    if(foot<.03) for(int i=0;i<2;i++){ float cell=i==0?.125:.0625; vec2 q4=pm/cell+float(i)*3.; vec2 id4=mod(floor(q4),256./cell); float h4=hash(id4+7.1); if(h4>(i==0?.16:.30)*(1.-.8*track)*smoothstep(.30,.62,n4)*1.6) continue;
      float r4=.16+.20*hash(id4+2.3); vec2 e4=fract(q4)-.5-(vec2(hash(id4+4.7),hash(id4+9.1))-.5)*(1.-2.*r4); e4.x*=.75+.5*hash(id4+1.9); float t4=hash(id4+3.3)*6.283; e4=mat2(cos(t4),sin(t4),-sin(t4),cos(t4))*e4; float l4=max(max(abs(e4.x),abs(e4.y)),(abs(e4.x)*.8+abs(e4.y)*.7)*1.05+.10*e4.x)/r4, w4=(1.-smoothstep(1.-min(foot/cell/r4,.6)-.08,1.,l4))*(1.-smoothstep(cell*.10,cell*.30,foot));
      base=mix(base*(1.-.35*(1.-smoothstep(1.,1.5,l4))*(1.-smoothstep(cell*.10,cell*.30,foot))),mix(vec3(.17,.135,.095),vec3(.29,.25,.195),hash(id4+5.5))*(.8+.4*n4),w4); gn=normalize(gn+(normalize(uEast.xyz)*e4.x-normalize(uNorth.xyz)*e4.y)/r4*w4*.45); A=mix(A,max(A,smoothstep(.1,.6,deep4)),w4); }
#endif
  }
#endif
  float rub=1., pool=0., pvSky=1., pvLit=1., pvRough=.9;
#ifdef KERB
  if(cover<.5) discard; gn=normalize(v_n); float ao=v_k.z<.5?mix(1.,.42,smoothstep(-.28,.01,v_k.y)):v_k.z<1.5?mix(.45,.95,v_k.w):1., gutter=v_k.z<.5?smoothstep(-.30,-.10,v_k.y):0.;
  if(v_k.z>.5&&v_k.z<3.5){ kind=30.; base=vec3(.29,.275,.25)*(.72+.5*grain(pm*vec2(1.1)+3.,256.))*mix(.62,1.,v_k.z<1.5?smoothstep(.1,.9,v_k.w):1.); base*=1.-.6*smoothstep(.006+foot,.002,abs(fract(v_k.x+.5)-.5))*(1.-smoothstep(.01,.04,foot)); }
  base=mix(base,vec3(.085,.075,.060)*(.7+.6*grain(pm*7.,2048.)),gutter*(.35+.35*grain(pm*.6,256.)));
#else
  const float gutter=0.;
#endif
#ifdef FINE
  if(foot<.12&&cover>0.&&!wet&&!stone&&sLook.y>.5){
    // The stuff itself, two metres a tile; asphalt, grass and earth lie twice over each other so that no tile is seen again.
    float layer=kind<30.?26.:kind<46.?27.:kind<60.?28.:kind<110.?29.:30., near=1.-smoothstep(.03,.12,foot); vec2 q=pm*.5, gx=(uX.xy*0.+1.)*0.+vec2(foot/nv*.5,0.), gy=vec2(0.,foot/nv*.5); bool loose=layer!=27.&&layer!=28.;
    vec3 east=normalize(uEast.xyz), north=normalize(uNorth.xyz); gx=dir*foot/nv*.5; gy=vec2(-dir.y,dir.x)*foot*.5;
    vec4 look=textureGrad(tex11,vec3(q,layer),gx,gy), form=textureGrad(tex12,vec3(q,layer),gx,gy);
    if(loose){ vec2 q2=vec2(q.x*.6-q.y*.8,q.x*.8+q.y*.6)+.37; vec2 g2x=vec2(gx.x*.6-gx.y*.8,gx.x*.8+gx.y*.6), g2y=vec2(gy.x*.6-gy.y*.8,gy.x*.8+gy.y*.6); vec4 l2=textureGrad(tex11,vec3(q2,layer),g2x,g2y), f2=textureGrad(tex12,vec3(q2,layer),g2x,g2y); float w=smoothstep(-.12,.12,grain(pm*.9,256.)-.5+(l2.a-look.a)*.35); f2.rg=vec2(f2.r*2.-1.,f2.g*2.-1.)*mat2(.6,-.8,.8,.6)*.5+.5; look=mix(look,l2,w); form=mix(form,f2,w); }
    if(kind>52.&&kind<58.){      // setts laid in straight rows, the old squares of Russia: 10 x 20 cm, each of its own tone and a little askew
      vec2 g=vec2(dot(pm,vec2(.8,.6)),dot(pm,vec2(.6,-.8))); g.x+=.008*(grain(pm*2.,512.)-.5); float row=mod(floor(g.x*10.),512.), slip=fract(sin(row*12.9898)*43758.5453), u=g.y*5.+slip+.12*sin(g.y*3.+slip*40.), col=mod(floor(u),256.); vec2 f=vec2(fract(g.x*10.),fract(u));
      // What a pixel covers across the rows and along them: joints finer than that melt into their mean, or rings run over the square.
      vec2 way=vec2(dot(dir,vec2(.8,.6)),dot(dir,vec2(.6,-.8))), wide=abs(way)*foot/nv+abs(way.yx)*foot, stay=1.-smoothstep(vec2(.02,.04),vec2(.06,.12),wide), gap=.004*(grain(pm*24.,6144.)-.5)+min(f,1.-f)*vec2(.1,.2), open=smoothstep(vec2(.002),.013+wide,gap); open=mix(vec2(.86,.93),open,stay);
      float own=mix(.5,fract(sin(row*78.233+col*37.719)*43758.5453),stay.x*stay.y), up1=open.x*open.y; vec3 k=vec3((.72+.56*own)*(.40+.60*up1)*(.88+.24*mix(.5,grain(pm*40.,10240.),stay.x)));
      look=vec4(.5*k*mix(vec3(1.),vec3(1.05,1.,.94),fract(own*7.)),up1); vec2 b=(vec2(pow(abs(f.x*2.-1.),3.)*sign(f.x-.5),pow(abs(f.y*2.-1.),6.)*sign(f.y-.5))*.55+(vec2(own,fract(own*13.))-.5)*.10)*stay; form.rg=(b.x*vec2(.8,-.6)+b.y*vec2(.6,.8))*.5+.5; }      // pm runs to the south
    if(layer==27.) look.rgb=mix(vec3(.5),look.rgb,.6); else if(layer==26.) look.rgb=mix(vec3(.5),look.rgb,.55); else if(layer==28.&&!(kind>52.&&kind<58.)) look.rgb=mix(vec3(dot(look.rgb,vec3(.3,.5,.2))),look.rgb,.45); base*=mix(vec3(1.),look.rgb*2.,near); vec2 t=(form.rg*2.-1.)*near; gn=normalize(gn+east*t.x+north*t.y);
    if(kind<16.){ float a=abs(grain(pm*.125+7.,32.)+.10*grain(pm*1.5,384.)+.05*grain(pm*6.,1536.)-.55)*3., crack=smoothstep(.004+foot*.15,.0,a*.35)*step(.55,grain(pm*.11,256.)); base*=1.-.55*crack*near; float oil=smoothstep(.62,.9,grain(pm*.7+31.,256.)); base*=1.-.25*oil; }
    else if(kind>30.&&kind<60.){ float spot=smoothstep(.80,.84,grain(pm*5.+3.,2048.)); base*=1.-.18*spot*near; base*=.90+.2*grain(pm*.4+11.,256.);
      if(layer==27.){ float row=floor(pm.y*2.); vec2 stone=vec2(floor(pm.x*2.+mod(row,2.)*.5),row); float a=hash(mod(stone,512.)); base*=(.86+.26*a)*(a>.955?.72:1.);           // no two stones alike, some of them newer
        vec2 g=pm/.31, id=mod(floor(g),825.); float gum=length((fract(g)-.5-(vec2(hash(id+2.1),hash(id+8.3))-.5)*.7)*.31)-(.009+.011*hash(id+5.5)); base*=1.-.42*smoothstep(foot+.0015,-foot-.0015,gum)*step(hash(id+17.),.05+.45*smoothstep(.45,.75,grain(pm*.21+40.,256.))); } }
    // Water stays in the hollows after rain, with a dark rim that dries last.
    if(kind<60.){ float low=grain(pm*.0625+3.,16.)*.55+grain(pm*.25+9.,64.)*.33+grain(pm*2.,512.)*.12+gutter*.05; low-=kind<30.?0.:.035; float slant=foot/nv, flat2=1.-smoothstep(.10,.32,slant), damp=smoothstep(.68,.755,low)*(.35+.65*flat2); pool=smoothstep(.755-slant*.03,.766+slant*.12,low)*near*flat2; base*=1.-.50*damp*near; gn=normalize(mix(gn,up,pool)); }
    if(foot<.02&&kind<130.){ float heap=smoothstep(.52,.80,grain(pm*.28+61.,256.)), dirty=(kind>60.?.03:.07+.50*heap)+gutter*(.40+.6*heap), fine=1.-smoothstep(.004,.02,foot); vec4 a=scraps(pm,.25,dirty*.55,foot,false), b=scraps(pm+.41,.125,dirty*.40,foot,true); b.a*=1.-smoothstep(.002,.007,foot); a.a*=fine;
      base*=1.-.35*scraps(pm+vec2(.006,-.005),.25,dirty*.55,foot+.006,false).a*fine; base=mix(base,b.rgb,b.a); base=mix(base,a.rgb,a.a); pool*=1.-max(a.a,b.a); }
    rub=mix(1.,smoothstep(.0,.55,look.a)*.35+.65,near*(kind>60.&&kind<110.?1.:.4)*(1.-pool));
#ifdef PAVE
    int pv=kind<16.?1:kind<26.?5:kind<36.?4:kind<46.?3:kind<60.?(look.a<.35?2:4):0;      // between the setts lies sand
    if(pv>0&&foot<.004){ vec3 X=normalize(uEast.xyz), Y=-normalize(uNorth.xyz), h=vec3(dot(gn,X),dot(gn,Y),max(dot(gn,up),.05)); vec2 b=floor(pm/8.); paveMacro(pv,pm-b*8.,ivec2(b),foot,vec3(-dot(d,X),-dot(d,Y),-dot(d,up)),vec3(dot(aTo.xyz,X),dot(aTo.xyz,Y),mu),pool,base,h,pvRough,pvSky,pvLit); gn=normalize(X*h.x+Y*h.y+up*h.z); }
#endif
  }
#endif
  // The time of the year: lawns dry up, and snow lies whole on them, trodden on the pavements, ploughed to the edges of the streets.
  if(!wet&&!stone){ float lawn=smoothstep(55.,75.,kind)*step(kind,130.)*step(.001,A), woods=lawn*step(.5,cover)*(1.-smoothstep(.075,.11,a.g));      // Town.h: woods are darker than lawns; half of their trees shed
#ifdef THIN
    // From so high the patches of a lawn are a pixel or less: their mean.
    vec3 leaf=mix(vec3(.24,.135,.028),vec3(.088,.075,.062),aSeason.z); base=mix(base,leaf,woods*max(aSeason.w,aSeason.z)*.5); lawn*=1.-woods; base=mix(base,vec3(.175,.140,.072),lawn*max(aSeason.y,0.)*.75);
#else
    vec3 leaf=mix(vec3(.24,.135,.028),vec3(.088,.075,.062),aSeason.z)*(.55+.9*grain(pm*.11+31.,256.)); base=mix(base,leaf,woods*max(aSeason.w,aSeason.z)*.5); lawn*=1.-woods;
    base=mix(base,vec3(.175,.140,.072)*(.7+.6*grain(pm*.9,256.)),lawn*max(aSeason.y,0.)*.75);
#endif
    base=wetted(base);
    if(aSeason.x>0.){ float heap=.5;
#ifndef THIN
      if(foot<3.) heap=mix(.5,grain(pm*.22+17.,256.)*.6+grain(pm*1.7+5.,512.)*.4,1.-smoothstep(.5,3.,foot));
#endif
      float share2=kind>60.||cover<.5?.95:kind>30.?.50:.16; float lies=clamp(aSeason.x*1.35*share2+(heap-.5)*(share2>.9?.35:1.1)*aSeason.x,0.,1.); lies*=smoothstep(.2,.7,dot(gn,up))*(1.-.4*woods); base=mix(base,mix(vec3(.46,.46,.47),vec3(.80,.83,.87),smoothstep(.2,.8,share2)),lies); pool*=1.-lies; rub=mix(rub,1.,lies); } }
#ifdef THIN
  float shade=1., open=1.; vec4 sent=vec4(0.);
#elif !defined(FINE)
  float shade=sunShade(P/uClip.w,up), open=1.; vec4 sent=vec4(0.);
#else
  float shade=sunShade(P/uClip.w,up); vec3 spot=townAt(P), wn=townWay(gn); float near2=townKnown(spot), jit=townNoise(gl_FragCoord.xy), open=mix(1.,.72,smoothstep(3.,.2,foot)*cover); vec4 sent=vec4(0.); shade*=pvLit; open*=pvSky;
  if(near2>0.&&!wet){ if(mu>0.) shade*=mix(1.,townFree(spot,townWay(aTo.xyz),jit,260.),near2); open=mix(open,townSky(spot,wn,jit),near2); sent=townBounce(spot,wn); }
#endif
  vec3 L,T; airThrough(d,t,L,T); vec3 sun=airSunAt(max(length(P+aEye.xyz),aSize.x),mu)*.31830989, sky=airSky(mu)*.31830989;
  float tone=m.g/max(m.r,1e-4); vec3 e=mix(vec3(1.,.50,.17),vec3(1.,.88,.72),tone)*m.r*night*6.;                   // light of the lamps on the ground
#ifndef FINE
  const vec3 cars=vec3(0.);
#else
  vec3 cars=night>0.&&t<220.?carLight(P,normalize(mix(gn,up,.45+.45*smoothstep(4.,25.,t))))*night:vec3(0.);      // far off the grains hide each other's shadows
#endif
  vec3 r=base*rub*(sun*max(dot(gn,aTo.xyz),0.)*smoothstep(-.02,.04,mu)*shade+sky*open+mix(sun*vec3(1.,.93,.82)*max(mu,0.)*.13*cover*(1.-shade),sent.rgb,sent.a)+e+cars+torchOn(P/uClip.w,gn,up,uClip.w));
#ifdef PAVE
  // Beads of road paint, worn stone and bitumen shine a little.
  if(pvRough<.89&&mu>0.){ vec3 h=normalize(aTo.xyz-d); float nl=max(dot(gn,aTo.xyz),0.), a2=pow(max(pvRough,.12),4.), nh=max(dot(gn,h),0.), k=nh*nh*(a2-1.)+1., f=.04+.96*pow(1.-max(dot(h,aTo.xyz),0.),5.); r+=sun*shade*nl*min(f*a2/(k*k*4.*max(nl,.1)+1e-5),20.)+sky*open*(.04+.96*pow(1.-nv,5.))*(1.-pvRough); }
)"
R"(#endif
#ifdef FINE
  if(stone) r=base*(sun*max(dot(gn,aTo.xyz),0.)*smoothstep(-.02,.04,mu)*shade+sky*.62+sun*max(mu,0.)*.10+e*.35+torchOn(P/uClip.w,gn,up,uClip.w));
#endif
  if(kind>238.&&kind<246.){      // Brine is thick and has a colour of its own (Town.h, kBrine): darker where it is deeper, and where it is about to dry up rafts of salt swim. By the place on the planet, for a pond is wider than the pattern of the ground repeats.
    vec3 q=mat3(.36,.48,-.8,-.8,.6,0.,.48,.64,.6)*(P+aEye.xyz)*.0125; float wide=rafts(q); q=q*4.3+wide*2.5; float fine=mix(rafts(q),.5,smoothstep(4.,12.,foot)), v=wide*.68+fine*.32, pale=dot(base,vec3(.33));
    body=base*mix(vec3(.51,.55,.53),vec3(.69,.66,.65),smoothstep(.22,.78,v)); body=mix(body,vec3(.44,.42,.38),smoothstep(.60,.80,v)*.55*smoothstep(.24,.50,pale)); }
#ifdef THIN
  if(wet){      // no waves can be told apart from here
    float f=.02+.98*pow(1.-max(nv,.03),5.), nh=max(dot(up,normalize(aTo.xyz-d)),0.); r=body*(sun*max(mu,0.)+sky+e*.5)+sky*(1.25-.45*nv)*f*1.1+sun*f*pow(nh,600.)*50.+e*f*.6;
    float ice=smoothstep(.55,.8,aSeason.x); r=mix(r,vec3(.655,.696,.747)*(sun*max(mu,0.)+sky+e),ice); }
#else
  // The pattern of the ground comes again after 256 m, and on a pond the copies stood in rows: gusts fixed to the planet push it aside, and between them the water is a mirror.
  if(wet){ vec2 q=low*uGrain.x+uGeo.zw; float w=sMore.y, fine=1.-smoothstep(.05,.8,foot), tiny=1.-smoothstep(.012,.10,foot); vec2 k=vec2(0.);
    vec3 far3=mat3(.36,.48,-.8,-.8,.6,0.,.48,.64,.6)*(P+aEye.xyz); float gust=mix(rafts(far3*.021+vec3(w*.03,0.,0.))*.65+rafts(far3*.083-vec3(0.,w*.05,0.))*.35,.5,smoothstep(12.,60.,foot)); q+=vec2(rafts(far3*.013+3.),rafts(far3*.013+40.))*70.; gust=mix(.30,1.35,smoothstep(.34,.66,gust));
    if(foot<6.){ vec2 t2=vec2(q.x+q.y,q.y-q.x); k=(vec2(grain(q*.5+vec2(w*.12,0.),128.),grain(q*.5+vec2(9.,-w*.10),128.))-.5)*.055+(vec2(grain(t2+vec2(w*.31,w*.1),256.),grain(t2+vec2(5.,-w*.29),256.))-.5)*.065*(1.-smoothstep(.15,1.6,foot))+(vec2(grain(q*3.+vec2(-w*.7,w*.4),768.),grain(q*3.+vec2(17.,w*.8),768.))-.5)*.085*fine;
      if(tiny>0.) k+=(vec2(grain(t2*5.+vec2(w*1.6,-w*.9),1280.),grain(t2*5.+vec2(31.,w*1.7),1280.))-.5)*.10*tiny; k*=gust; }
#ifdef FINE
    // A pond has a bank that goes on under the water: its bed is seen as far as the light comes back.
    if(deep<=.2&&foot<.35&&(kind<238.||kind>=246.)){ vec2 b2=low*uGrain.x+uGeo.zw; float s4=soak(lev,low,5.,grain(b2*5.,1280.)*.9), in4=clamp((s4-.46)*1.95,0.,1.), wade=1.7*in4*in4*(.8+.4*grain(b2*.6,154.))+.35*in4; if(in4<.97){ vec2 on=b2+dir*vec2(1.)*wade*.75+k*wade*3.;
      float g4=grain(on*1.5,384.)*.45+grain(on*7.,1792.)*.35*(1.-smoothstep(.04,.2,foot))+grain(on*31.,7936.)*.20*tiny; vec3 bed=mix(vec3(.27,.205,.125),vec3(.105,.085,.055),clamp(sLook.z,0.,1.))*(.62+.76*g4);
      vec3 left=exp(-vec3(2.3,1.55,1.9)*wade*(1.+1./max(nv,.25))*.62); body=mix(body,bed*.62,left*(1.-smoothstep(.12,.35,foot))*(1.-smoothstep(.85,.97,in4))); k*=smoothstep(0.,.10,in4); } }
#endif
    vec3 n=normalize(up+(normalize(uEast.xyz)*k.x-normalize(uNorth.xyz)*k.y)*(1.-smoothstep(1.,6.,foot))); float c1=max(-dot(d,n),.03), f=.02+.98*pow(1.-c1,5.); vec3 b=reflect(d,n); float bu=max(dot(b,up),.03); vec3 back=sky*(1.25-.45*bu);
#ifdef FINE
    if(deep>.2){ vec3 bh=b-up*dot(b,up); vec2 way=vec2(dot(bh,uEast.xyz)/length(uEast.xyz),-dot(bh,uNorth.xyz)/length(uNorth.xyz)); float h=bank(lev,low,way*min(deep/bu,120.)*uAt.w,10.); if(h<1.5) back=ashlar(vec2(dot(low+way,vec2(37.,61.)),deep*(1.-h)),deep*h,1.)*(sky*.62+sun*max(mu,0.)*.3);
      if(mu>.05){ vec2 to=vec2(dot(aTo.xyz,uEast.xyz)/length(uEast.xyz),-dot(aTo.xyz,uNorth.xyz)/length(uNorth.xyz)); if(bank(lev,low,to*deep/mu*uAt.w,8.)<1.5) shade=0.; } }
#endif
    float nh=max(dot(n,normalize(aTo.xyz-d)),0.); r=body*(sun*max(mu,0.)*shade+sky+e*.5)+back*f*1.1+sun*shade*f*pow(nh,600.)*50.+e*f*.6;
    // Where snow lies for good, lakes, ponds and canals are under ice: snow on it in drifts, the dark ice bare between them.
    float ice=smoothstep(.55,.8,aSeason.x); if(ice>0.){ float lies=smoothstep(.30,.52,grain(q*.055+23.,256.)*.6+grain(q*.4+7.,512.)*.4); r=mix(r,mix(vec3(.17,.21,.23),vec3(.74,.78,.83),mix(lies,.85,smoothstep(1.,8.,foot)))*(sun*max(mu,0.)*shade+sky+e),ice); } }
#endif
#ifdef KERB
  r*=ao;
#endif
#ifdef FINE
  if(pool>0.){ float f=.02+.98*pow(1.-nv,5.); vec3 h=normalize(aTo.xyz-d), re=reflect(d,normalize(up+(gn-up)*.05+uX.xyz*(grain(pm*vec2(5.,5.),1280.)-.5)*.02)); float nh=max(dot(up,h),0.); r=mix(r,r*.55*(1.-f)+f*(mirrored(re,up,sky,sun,mu,night)+e*.10)+sun*shade*f*min(pow(nh,1800.)*200.,60.),pool); }
#endif
  float road=cover*(1.-smoothstep(0.,.25,known)); vec3 far=mix(vec3(1.2,.72,.33),vec3(1.12,.74,.42),smoothstep(.1,.9,shine))*(shine*shine*.030*web.x*(1.+road*4.)+road*.0012)*night*(1.-known);
  vec3 glow=far+e*.07*(1.-A);
  o=vec4(rtsEncodeScene((r*A+glow)*T+L*A),A); if(A<.002&&dot(glow,vec3(1.))<1e-5) discard;
#endif
}
)";
    // The stuffs of Pave.h below 4 mm a pixel. A phone goes without: it stands on the ground with half the dots and has no room for a longer shader.
    static std::string pave(bool lean) { return lean ? "" : std::string("#define PAVE\n#define MC_STEPS 3\n")+kGrainGlsl+kPaveGlsl; }
    // ---- shaders: houses
    static constexpr const char* kHouseBlock=R"(
layout(std140) uniform U0 { vec4 hTurn[3]; vec4 hOffset; vec4 hUp; mat4 hClip; };
// A house rises out of its own roof on the street sheet while it is still smaller than a pixel or two, and the small ones
// where the mesh that has them begins. Far off the true roof is the flat one of the lighter mesh.
vec3 risen(vec3 p,vec4 normal,vec4 form,float deep,out float tall){
  vec3 s=hOffset.xyz+mat3(hTurn[0].xyz,hTurn[1].xyz,hTurn[2].xyz)*p; float dist=length(s)*hOffset.w, real=(form.x+form.y*256.)*.1; tall=real;
  if(normal.w<2.5) tall+=fract(deep)*16.*smoothstep(FINE_FROM,FINE_TO,dist); else if(normal.w>15.5) tall-=deep*smoothstep(FINE_FROM,FINE_TO,dist);
  float k=smoothstep(.5,2.,tall/(dist*hUp.w))*smoothstep(FAR,FAR*.6875,dist); if(mod(form.w,16.)>7.5) k=min(k,smoothstep(PLAIN,PLAIN*.633,dist));
  return s+hUp.xyz*(tall*k-real)/hOffset.w; }
)";
    static constexpr const char* kHouseBlockPlain="layout(std140) uniform U0 { vec4 hTurn[3]; vec4 hOffset; vec4 hUp; mat4 hClip; };\n";
    static constexpr const char* kFlowVertex=R"(
layout(location=0) in vec3 a_from; layout(location=1) in vec4 a_ahead; layout(location=2) in vec4 a_lane; out vec2 v_at; flat out vec4 v_glow;
void main(){ vec3 ahead=normalize(a_ahead.xyz-256.*step(127.5,a_ahead.xyz)); float len=a_ahead.w*.25, corner=mod(a_lane.w,4.), end=hClip[0].y, gone=(hClip[0].x*a_lane.z)/len+a_lane.x*.37, car=floor(gone), part=gone-car, id=mod(a_lane.y-car,256.);
  vec2 q=vec2(mod(corner,2.),floor(corner*.5))*2.-1.; float dice=fract(sin(id*12.9898+a_lane.x*78.233)*43758.5453); v_at=vec2(0.); v_glow=vec4(0.); gl_Position=vec4(2.,2.,2.,1.); if(dice*252.>a_lane.w) return;
  mat3 m=mat3(hTurn[0].xyz,hTurn[1].xyz,hTurn[2].xyz); vec3 s=hOffset.xyz+m*(a_from+ahead*(part*len+end*2.1)); float far=length(s)*hOffset.w, seen=smoothstep(hClip[1].y*.97,hClip[1].y*1.13,far)*smoothstep(8000.,5500.,far)*hClip[0].z; if(seen<=0.) return;
  vec3 w=normalize(m*ahead), look=-normalize(s); float into=dot(look,w)*end, over=max(dot(look,hUp.xyz),0.); if(into<-.35) return;
  float strong=end>0.?.16+.22*over+.9*pow(max(into,0.),4.):.20+.16*over+.34*max(into,0.); strong*=1.5*smoothstep(-.35,-.05,into);
  float least=far*hUp.w*1.25, core=max(.16,least), wide=core+min(.10+far*.004,3.)+least; vec3 haze, left; airThrough(-look,far,haze,left); v_at=q*wide/core; v_glow=vec4((end>0.?vec3(1.,.90,.74):vec3(1.,.05,.02))*left*strong*seen*mix(1.,pow(.16/core,.5),.75),wide/core);
  gl_Position=u_viewProj*vec4(place(s*.997),1.); gl_Position.xy+=q*wide*hClip[0].w/far*vec2(1./hClip[1].x,1.)*gl_Position.w; }
)";
    static constexpr const char* kFlow=R"(
in vec2 v_at; flat in vec4 v_glow; layout(location=0) out vec4 o_color;
void main(){ float d=length(v_at), rim=1.-smoothstep(v_glow.w*.55,v_glow.w,d); o_color=vec4(rtsEncodeScene(v_glow.rgb*(5.*exp(-d*d*1.6)+.35/(1.+d*d))*rim),0.); }
)";
    static constexpr const char* kCast=R"(
layout(location=0) in vec3 a_pos; layout(location=1) in vec4 a_normal; layout(location=4) in vec4 a_form; layout(location=5) in vec2 a_deep;
void main(){ float tall; gl_Position=hClip*vec4(risen(a_pos,a_normal,a_form,a_deep.y,tall),1.); if(abs(mod(a_normal.w,16.)-3.)<.5&&a_form.z>95.5&&a_form.z<97.) gl_Position=vec4(2.,2.,2.,1.); }     // a railing throws no wall of shadow
)";
    static constexpr const char* kHouseVertex=R"(
layout(location=0) in vec3 a_pos; layout(location=1) in vec4 a_normal; layout(location=2) in vec2 a_way; layout(location=3) in vec4 a_tint; layout(location=4) in vec4 a_form; layout(location=5) in vec2 a_deep;
out vec3 v_pos; out vec3 v_n; out vec2 v_way; out vec3 v_haze; out vec3 v_left; out float v_tall; flat out uvec2 v_pack; flat out float v_deep;      // as little as can be: Apple's cards keep all of it for every triangle of the frame
void main(){ mat3 m=mat3(hTurn[0].xyz,hTurn[1].xyz,hTurn[2].xyz); float tall; vec3 s=risen(a_pos,a_normal,a_form,a_deep.y,tall); float dist=length(s)*hOffset.w;
  v_pos=s; v_n=normalize(m*(a_normal.xyz/127.-1.)); v_way=a_way; v_tall=tall; uvec4 t=uvec4(a_tint+.5); uvec3 k=uvec3(vec3(a_form.zw,a_normal.w)+.5); v_pack=uvec2(t.x|t.y<<8|t.z<<16|t.w<<24,k.x|k.y<<8|k.z<<16); v_deep=a_normal.w<2.5?floor(a_deep.y):a_deep.y; float kind=mod(a_normal.w,16.);
  airThrough(normalize(s),dist,v_haze,v_left); if(kind>4.5&&kind<6.5) s*=.988; else if(kind>2.5&&kind<3.5) s*=.9985; else if(kind<.5) s*=1.-.0012*a_tint.w/255.; gl_Position=u_viewProj*vec4(place(s),1.); }       // of two houses the map puts into one wall one is nearer; rails and their bed: nearer than the coarse ground under them; decks a little, so that a ramp is not lost in it
)";
    /// Without the light between houses (TownLight.h): the same questions, answered as if nothing were known of the town.
    static constexpr const char* kNoTownLight="vec3 townAt(vec3 m){ return m; }\nvec3 townWay(vec3 n){ return n; }\nfloat townKnown(vec3 q){ return 0.; }\nfloat townNoise(vec2 p){ return fract(52.9829189*fract(dot(p,vec2(.06711056,.00583715)))); }\n"
        "float townSky(vec3 q,vec3 n,float j){ return 1.; }\nfloat townFree(vec3 q,vec3 d,float j,float far){ return 1.; }\nvec4 townBounce(vec3 q,vec3 n){ return vec4(0.); }\nvec3 townLamps(vec3 q,vec3 n){ return vec3(0.); }\n";
    static constexpr const char* kHouse=R"(
uniform highp sampler2DArray tex6; uniform highp sampler2DArray tex7; uniform highp sampler2DArray tex8;
in vec3 v_pos; in vec3 v_n; in vec2 v_way; in vec3 v_haze; in vec3 v_left; in float v_tall; flat in uvec2 v_pack; flat in float v_deep;
layout(location=0) out vec4 o_color;
vec4 v_tint, v_form; float v_kind; vec3 v_sun, v_sky;       // unpacked at the start of main()
// Share of a pixel that a row of openings covers, one in every unit from a to b.
float row(float x,float w,float a,float b){ w=max(w,1e-4); vec2 t=vec2(x-w*.5,x+w*.5), i=floor(t), s=i*(b-a)+clamp(t-i-a,0.,b-a); return (s.y-s.x)/w; }
float one(float x,float w,float a,float b){ w=max(w,1e-4); return clamp((min(x+w*.5,b)-max(x-w*.5,a))/w,0.,1.); }
// Which module stands in a bay of a storey. Columns keep to themselves: a loggia over a loggia, a stair over a door.
// What shopkeepers paint their fronts: bottle green, black, navy, oxblood, cream, bare oak, grey blue.
#ifndef LEAN
// What stands on the shelves of a shop: rows .42 m high, goods of unlike width and colour; far off they run together.
vec3 shelf(vec2 p, float own, float foot){ float r=floor(p.y/.42), y=p.y-r*.42, bay=floor(p.x/1.2), w=mix(.06,.22,hash(vec2(r+bay*3.,own*91.))), c=floor(p.x/w), a=hash(vec2(c,r+own*57.)), b=hash(vec2(r+7.,c+own*33.)), x=fract(p.x/w); vec3 hue=.5+.5*cos(6.28*(a*.55+own+vec3(0.,.33,.67))); hue=mix(vec3(dot(hue,vec3(.33))),hue,.38)*vec3(1.08,1.,.86)*mix(.14,.78,b*b);
  float high=.14+.20*hash(vec2(bay,r+own*13.))+.05*a, in1=step(y,high)*step(.05,x)*step(.10,a); vec3 k=mix(vec3(.085,.075,.062),hue*(.62+.38*sin(3.14*x))*mix(1.,1.5,step(abs(y-high*.45),high*.16)),in1); k=mix(k,vec3(.42,.36,.28),max(step(y,.03),step(fract(p.x/1.2),.03))); k=p.y>2.3?vec3(.46,.44,.40):k; return mix(k,vec3(.20,.18,.155),smoothstep(.03,.12,foot)); }
// The window itself: a low stage and what is shown on it, clothes on figures or goods in piles and vases. a: how much of it hides the shop.
vec4 display(vec2 p, float own, float foot){ if(p.y<.42) return vec4(own>.5?vec3(.55,.53,.49):vec3(.24,.15,.09),1.); float w=own<.45?.85:.42, c=floor(p.x/w), a=hash(vec2(c,own*71.)), b=hash(vec2(own*29.,c)), x=(fract(p.x/w)-.5)*w, y=p.y-.42, half2=0.; vec3 hue=.5+.5*cos(6.28*(b+vec3(0.,.33,.67))); hue=mix(vec3(dot(hue,vec3(.33))),hue,.32)*vec3(1.05,1.,.90)*mix(.05,.75,a*a);
  if(own<.45){ if(a>.62) return vec4(0.); float t=y/1.68; half2=t<.04?.14:t<.50?(b>.45?mix(.13,.165,t*2.):mix(.15+.16*b,.14,t*2.)):t<.60?mix(.135,.15,(t-.5)/.1):t<.78?mix(.15,.225,(t-.60)/.18):t<.835?mix(.21,.05,(t-.78)/.055):t<.86?.045:t<1.?.075*sqrt(max(1.-pow((t-.93)/.07,2.),0.)):0.; hue=t<.04||t>.815?vec3(.52,.47,.42):t<.5&&b>.45?vec3(.05,.055,.07)+hue.brg*.35:hue;
    if(t<.47&&b>.45&&abs(x)<.018) half2=0.; hue*=1.-.55*step(t,.77)*step(.46,t)*smoothstep(.018,.0,abs(abs(x)-.135)); hue*=.86+.14*grain(vec2(x*26.+a*9.,y*3.),4096.); }
  else { if(a>.80) return vec4(0.); float high=.12+.50*b; half2=y>high?0.:a<.3?.17:(.07+.05*sin(y/high*5.+a*9.)); hue=mix(hue,vec3(.62,.56,.46),step(abs(y-high*.5),high*.12)*step(a,.3)); }
  float edge=max(foot,.004), in1=clamp((half2-abs(x))/edge+.5,0.,1.)*step(.001,half2); float round2=sqrt(max(1.-pow(x/max(half2,.01),2.),0.)); return vec4(hue*(.40+.60*round2),in1*(1.-.5*smoothstep(.05,.2,foot))); }
#endif
vec3 joinery(float a){ return a<.20?vec3(.018,.050,.032):a<.38?vec3(.014,.014,.016):a<.54?vec3(.016,.028,.070):a<.68?vec3(.110,.018,.018):a<.78?vec3(.44,.40,.31):a<.89?vec3(.13,.065,.030):vec3(.10,.15,.18); }
float door5(vec2 id,float seed){ return step(mod(id.x+floor(seed*5.),7.),.5); }
float module(vec2 id,float front,float floors,float seed,bool trade){
  if(front>12.5) return 2.; float col=hash(vec2(id.x+3.,seed*83.+front)), one=hash(id+seed*61.); bool ground=id.y<.5&&floors>1.5;
  // Old streets: joinery of shops two bays long, arched windows, a gate to the court every now and then.
  if(ground&&front<2.5){ float at=id.x+floor(seed*7.), gate=mod(at,front<1.5?9.:11.); if(gate>6.5&&gate<7.5) return 36.; if(!trade) return door5(id,seed)>.5?23.:front<1.5&&fract(seed*41.)<.6?37.:22.;
    float unit=floor(at*.5), kind=hash(vec2(unit+5.,seed*47.)); bool second=mod(at,2.)>.5; if(fract(seed*17.)<.30) return 35.; return kind<.70?(second?34.:33.):kind<.77?20.:kind<.87?21.:kind<.985?35.:25.; }
  if(ground&&trade){ if(front>8.5&&front<9.5||front>7.5&&front<8.5&&one<.4) return one<.35?25.:one<.8?20.:21.; return one<.08?25.:fract(seed*17.)<.5?20.:21.; }
  float door=step(mod(id.x+floor(seed*5.),front<3.5||front>5.5?7.:5.),.5);
  if(front<1.5){ if(ground) return door>.5?23.:22.; return id.y>1.5&&id.y<2.5&&floors>3.5||id.y>4.5&&id.y<5.5?0.:fract(seed*29.)<.35&&col<.5||one<.05?31.:1.; }
  if(front<2.5){ if(ground) return door>.5?23.:22.; float k=fract(seed*23.); return id.y<1.5&&floors>2.5?(k<.35?32.:2.):k>.72?2.:3.; }
  if(front<3.5){ if(ground) return door>.5?24.:4.; return mod(id.x+floor(seed*9.),3.)<.5+step(.5,fract(seed*3.))?5.:4.; }
  if(front<4.5){ if(ground) return door>.5?24.:6.; return mod(id.x+floor(seed*9.),4.)<.5?7.:6.; }
  if(front<5.5){ if(ground) return door>.5?23.:22.; return floors>3.5&&col<.16&&sLook.w>3.5&&sLook.w<4.5?9.:8.;      // iron stairs down the front are American
  }
  if(front<6.5) return 10.; if(front<7.5) return 11.;
  if(front<8.5){ if(ground) return door>.5?23.:12.; return col<.3?13.:12.; }
  if(front<9.5){ if(ground) return door>.5?24.:14.; return mod(id.x+floor(seed*7.),3.)<.5+step(.6,fract(seed*3.))?15.:14.; }
  if(front<10.5) return 16.; if(front<11.5) return id.y>floors-1.5&&col<.85?18.:17.; return 19.; }
#ifndef LEAN
// What a pane mirrors: the sky where the way is free, else the houses across the street in the light they have.
vec3 across(vec3 q,vec3 wall,vec3 re,vec3 sky,float known,float j){ if(known<=0.) return sky; vec3 d=townWay(re); vec4 b=townBounce(q+wall*2.,d); return mix(sky,mix(mix(v_sky*.25,b.rgb,b.a),sky,d.y<-.02?0.:townFree(q+wall*.6,d,j,160.)),known); }
#endif
void main(){
  { uvec2 k=v_pack; v_tint=vec4(k.x&255u,k.x>>8&255u,k.x>>16&255u,k.x>>24)/255.; v_form=vec4(float(k.y&255u)/40.,float(k.y>>12&15u),float(k.y>>8&7u),v_deep); v_kind=float(k.y>>16&15u);
    float high=dot(sUp.xyz,aTo.xyz); v_sun=airSunAt(max(length(v_pos*hOffset.w+aEye.xyz),aSize.x),high)*.31830989; v_sky=airSky(high)*.31830989; }
  vec3 up=sUp.xyz, n=normalize(v_n), v=-normalize(v_pos); vec2 fw=fwidth(v_way), gx=dFdx(v_way), gy=dFdy(v_way); int kind=int(v_kind+.5), use=int(v_form.y+.5), stuff=int(v_form.z+.5);
  vec3 lamped=vec3(0.);      // light of the lamps of a bridge on its road, as the street sheet has it from its own
  float dist=length(v_pos)*hOffset.w, foot=dist*sUp.w, mu=dot(up,aTo.xyz), night=nightAt(mu)*sMore.x, seed=v_tint.a;
  vec3 base=v_tint.rgb*v_tint.rgb, glow=vec3(0.), mirror=vec3(0.); float open=1., hidden=1.; bool relief=false;
  vec3 stead=townAt(v_pos*hOffset.w); float known=townKnown(stead), jit=townNoise(gl_FragCoord.xy); vec3 wall0=townWay(n); float over=.56+.44*dot(n,up), sees=over*mix(.42,1.,clamp(v_tall/16.,0.,1.)); if(known>0.) sees=mix(sees,townSky(stead,wall0,jit),known);
  if(kind==0){
    float W=max(v_form.x,.3), front=floor(v_form.w/256.), floors=mod(v_form.w,256.), y=v_way.y, H=use==3||use==7?3.7:use==5?5.:use==4?4.:3.1; bool blank=W>6.2||use==8||use==9;
    vec2 m=v_way*vec2(W,H);
    if(sLook.y>.5&&!blank&&front>.5&&y>-1.&&y<floors+.02){
#ifdef LEAN
      // Phones: the picture of the front with its slopes, panes that mirror the sky, a lamp behind some of them. A long program stops the page there while it is compiled.
      vec3 side=normalize(cross(up,n)), wall=n; bool trade=use==4||use==3||((use==1||use==0)&&seed>(front<1.5?.3:.55)&&floors>2.5); vec2 id=floor(v_way); float layer=module(id,front,floors,seed,trade), melt=1.+1.6*smoothstep(.16,.45,max(fw.x,fw.y)); vec3 at=vec3(v_way.x,-v_way.y,layer); vec2 dx=vec2(gx.x,-gx.y)*melt, dy=vec2(gy.x,-gy.y)*melt;
      vec4 look=textureGrad(tex6,at,dx,dy), form=textureGrad(tex7,at,dx,dy); vec3 k=look.rgb*look.rgb; if(layer>32.5&&layer<34.5) base=joinery(hash(vec2(floor((id.x+floor(seed*7.))*.5)+9.,seed*19.))); base=mix(k,base*k/.6,look.a);
      vec3 t=vec3(form.rg*2.-1.,0.); t.z=sqrt(max(1.-dot(t.xy,t.xy),.04)); n=normalize(side*t.x+up*t.y+wall*t.z); base*=(.86+.28*grain(m*.31+seed*17.,4096.))*(1.-.4*smoothstep(1.7,0.,v_tall));
      bool shop=layer>19.5&&layer<21.5||layer>32.5&&layer<35.5, tower=front>6.5&&front<7.5; float calm=smoothstep(.35,.9,max(fw.x,fw.y)), h=mix(hash(id+seed*91.),.5,calm), glass=form.a, facing=clamp(dot(wall,v),0.,1.), f=max(.04+.96*pow(1.-facing,5.),tower?.40:.09), part=use==10?0.:shop?.8:use==3?.17:.24; vec3 re=reflect(-v,wall);
      mirror=glass*(mix(v_sky*.30+v_sun*max(mu,0.)*.07,v_sky*1.15,smoothstep(-.02,.46,dot(re,up)))*f*(tower?mix(vec3(1.),v_tint.rgb*v_tint.rgb*3.5,.5):vec3(1.))+(v_sky*.10+vec3(.02)*night)*(1.-f)*mix(.5,1.2,h)); glow=glass*vec3(1.,.74,.45)*mix(step(h,part),part,calm)*night*(shop?.45:.16); base*=1.-glass; relief=true; open*=mix(.90,1.,fract(v_way.y)); } else {
#else
      // The front is a relief .9 m deep whose outermost things lie on the wall of the map: the eye's ray runs into it.
      vec3 side=normalize(cross(up,n)), wall=n; float vz=max(dot(v,n),.16), near=1.-smoothstep(.05,.16,foot); vec2 run=vec2(dot(v,side),dot(v,up))/vz/vec2(W,H)*near; run*=min(1.,2.4/max(abs(run.x),1e-3)); vec2 uv=v_way-run*.45; bool trade=use==4||use==3||((use==1||use==0)&&seed>(front<1.5?.3:.55)&&floors>2.5); float d=.45;
      if(foot<.05){ float last=0., gap=0., steps=mix(48.,12.,smoothstep(.15,.7,vz)); d=0.; vec2 hx=vec2(gx.x,-gx.y), hy=vec2(gy.x,-gy.y), pace=vec2(run.x,-run.y)*.9/steps*smoothstep(.55,.25,vz)*.8; if(dot(pace,pace)>dot(hx,hx)) hx=pace;      // a bar thinner than the step would be hit by one pixel and missed by the next
        for(int i=0;i<48;i++){ if(float(i)>=steps) break; vec2 q=v_way-run*d; float at=.9-1.1*textureGrad(tex7,vec3(q.x,-q.y,module(floor(q),front,floors,seed,trade)),hx,hy).b; at=max(at,0.); if(at<=d){ if(i>0) for(int k=0;k<5;k++){ float mid=(last+d)*.5; q=v_way-run*mid; if(max(.9-1.1*textureGrad(tex7,vec3(q.x,-q.y,module(floor(q),front,floors,seed,trade)),hx,hy).b,0.)<=mid) d=mid; else last=mid; } break; } gap=at-d; last=d; d+=.9/steps; } d=min(d,.9); uv=v_way-run*(d+.02*smoothstep(.75,.35,vz)); }      // a hair past the hit: on the cheek of a door the picture would flip between the door and the wall
      vec2 id=floor(uv); float calm=smoothstep(.35,.9,max(fw.x,fw.y)), layer=module(id,front,floors,seed,trade); vec3 at=vec3(uv.x,-uv.y,layer); float melt=1.+1.6*smoothstep(.16,.45,max(fw.x,fw.y)); vec2 dx=vec2(gx.x,-gx.y)*melt, dy=vec2(gy.x,-gy.y)*melt;      // far off the windows run together before they make stripes
      vec4 look=textureGrad(tex6,at,dx,dy), form=textureGrad(tex7,at,dx,dy); vec3 k=look.rgb*look.rgb; bool wood=layer>32.5&&layer<34.5; float trade2=hash(vec2(floor((id.x+floor(seed*7.))*.5)+9.,seed*19.)); if(wood) base=joinery(trade2)*(.8+.4*grain(vec2(uv.x*2.,uv.y*30.),4096.)); base=mix(k,base*k/.6,look.a); if(front>1.5&&front<2.5&&base.r>base.b*1.12) base=mix(base,vec3(.60,.585,.54)*dot(k,vec3(.55)),look.a*smoothstep(.415,.36,.9-1.1*form.b)*.85);      // what stands out of coloured plaster is painted white
     
      vec3 t=vec3(form.rg*2.-1.,0.); t.z=sqrt(max(1.-dot(t.xy,t.xy),.04)); n=normalize(side*t.x+up*t.y+wall*t.z);
      // What juts out throws its shadow on what lies behind.
      float dark=1., sz=dot(aTo.xyz,wall); if(foot<.03&&sz>.05){ vec2 sun=vec2(dot(aTo.xyz,side),dot(aTo.xyz,up))/max(sz,.12)/vec2(W,H); for(int i=1;i<=7;i++){ float e=d*(1.-float(i)/8.); vec2 q=uv+sun*(d-e); float h=max(.9-1.1*textureGrad(tex7,vec3(q.x,-q.y,module(floor(q),front,floors,seed,trade)),dx,dy).b,0.); dark=min(dark,smoothstep(-.03,.03,h-e+.02)); } dark=mix(dark,1.,smoothstep(.015,.03,foot)); }
      hidden=dark;
      // Weather: rain draws dust down from under the sills, splashes climb from the pavement, no two bays aged alike.
)"
R"(      float dry=grain(vec2(m.x*2.6,m.y*.22)+seed*31.,4096.), spot=grain(m*.31+seed*17.,4096.); base*=1.-(front>6.5&&front<7.5?.06:.12+.24*fract(seed*53.))*smoothstep(.45,.95,dry)*(.4+.6*fract(uv.y))*(1.-smoothstep(.3,1.5,foot)); base*=.86+.28*mix(spot,.5,smoothstep(1.,4.,foot)); if(look.a>.5) n=normalize(mix(wall,n,.6)); base*=1.-.46*smoothstep(1.7,0.,v_tall+.8*(spot-.5));
      if(front<6.5||front>7.5){      // plaster and stone age: hairline cracks, patches of repair, here and there the brick shows
        float age=fract(seed*53.), thin=1.-smoothstep(.006,.03,foot); float cr=abs(grain(m*.55+seed*71.,4096.)+.30*grain(m*2.9,4096.)+.12*grain(m*11.,4096.)-.70); base*=1.-.32*look.a*thin*smoothstep(.007+foot*.3,.0,cr*.5)*step(.35,age);
        float mend=smoothstep(.71,.725,grain(m*.23+seed*13.,4096.)); base*=mix(vec3(1.),vec3(1.10,1.08,1.05)*.92,mend*look.a*(1.-smoothstep(.1,.5,foot)));
        float bare=smoothstep(.735,.75,grain(m*.42+seed*29.,4096.)+.10*grain(m*3.7,4096.)-.10*smoothstep(2.,14.,v_tall))*look.a*step(.86,age)*(1.-smoothstep(.05,.14,foot))*(front>1.5&&front<2.5||front>7.5&&front<8.5?1.:0.)*step(v_tall,5.); if(bare>0.){ float r=floor(m.y/.075); vec2 b=vec2(fract(m.x/.25+mod(r,2.)*.5),fract(m.y/.075)); float line=max(step(b.x,.06),step(b.y,.16)); base=mix(base,mix(vec3(.23,.085,.05)*(.7+.6*hash(vec2(r,floor(m.x/.25+mod(r,2.)*.5)))),vec3(.32,.29,.25),mix(line,.2,1.-thin)),bare); } }
      if(stuff==2&&layer<5.5||stuff==2&&layer>9.5){ float close=1.-smoothstep(.012,.06,foot), r=floor(m.y/.075), c2=floor(m.x/.25+mod(r,2.)*.5); vec2 b=vec2(fract(m.x/.25+mod(r,2.)*.5),fract(m.y/.075)); float line=max(step(b.x,.05),step(b.y,.15)); base*=mix(1.,mix(.72+.56*hash(vec2(r,c2)),1.7,line),close*look.a*.85); }
      if(layer>5.5&&layer<9.5||front>4.5&&front<5.5) base*=1.+(hash(floor(vec2(m.x*4.,m.y/.075)))-.5)*.18*(1.-smoothstep(.02,.08,foot));
      if(front>1.5&&front<2.5&&v_form.w>=512.){      // rain pipes, sheet iron, one for every few windows
        float bays=5.+floor(fract(seed*19.)*3.), px=(fract((uv.x+.02)/bays)*bays)*W, wide2=max(fw.x*W,.004); float pipe=clamp((min(px+wide2*.5,.13)-max(px-wide2*.5,0.))/wide2,0.,1.); base=mix(base,vec3(.40,.41,.41)*(.55+.7*sin(clamp(px/.13,0.,1.)*3.14)),pipe*step(.12,v_tall)); base*=1.-.35*clamp((min(px+wide2*.5,.21)-max(px-wide2*.5,.13))/wide2,0.,1.); }
      float glass=form.a, h=mix(hash(id+seed*91.),.5,calm), h2=mix(hash(id.yx+seed*57.),.5,calm); bool shop=layer>19.5&&layer<21.5||layer>32.5&&layer<35.5, tower=front>6.5&&front<7.5; float shut=(front<1.5||front>7.5&&front<8.5)&&!shop&&use<3?step(.80,fract(h*7.3+h2*3.1))*(1.-calm)+.2*calm:0.; base*=1.-glass; base+=vec3(.34,.33,.30)*glass*shut*(.8+.2*sin(uv.y*160.)*(1.-smoothstep(.01,.03,foot))); glass*=1.-shut;      // closed shutters
     
      if(glass>.004){
        // Behind the glass a room: four walls, a ceiling, curtains to its sides. Panes are never quite plane.
        vec2 bend=vec2(grain(uv*vec2(1.3,1.1)+h*40.,4096.),grain(uv*vec2(1.2,1.4)+h2*40.,4096.))-.5; vec3 pane=normalize(wall+side*bend.x*.035+up*bend.y*.035), re=reflect(-v,pane);
        float facing=clamp(dot(wall,v),0.,1.), fr=.04+.96*pow(1.-facing,5.), f=tower?max(fr,.40):max(fr*1.4,.09);
        // An empty house: most panes are gone, of some a jagged rest stands in the frame.
        if(use==10){ float held=smoothstep(.48,.50,grain(uv*vec2(5.,6.)+h*70.,4096.)+(h2-.62)*1.5); f*=mix(held,.42,calm); }
        vec3 inward=vec3(-dot(v,side),-dot(v,up),max(dot(v,wall),.05)); vec3 box=vec3(W*(shop?2.:1.),H,shop?7.:4.), from=vec3(shop?mod(uv.x,2.)*W:fract(uv.x)*W,fract(uv.y)*H,0.); vec3 far=(step(0.,inward)*box-from)/(inward+vec3(1e-4)*sign(inward+1e-6)); float s=min(min(far.x,far.y),far.z); vec3 hit=from+inward*s;
        vec3 paint=mix(vec3(.46,.42,.36),vec3(.34,.38,.40),h); paint=s==far.y?(inward.y>0.?vec3(.62):vec3(.20,.13,.08)):paint; float deep=clamp(hit.z/box.z,0.,1.); paint*=.75+.5*grain(hit.xy*1.7+hit.z*2.1+h*90.,4096.);
        float part=use==10?0.:use==1||use==0?.30:use==2?.24:use==3?.17:use==5?.08:.15; part*=.55+.9*fract(seed*37.); if(shop) part=.8; float lit=mix(step(h,part),part,calm);
        vec3 lamp=mix(vec3(1.,.58,.25),tower||use==3||shop?vec3(1.,.92,.78):vec3(1.,.74,.45),h2), day=(v_sky*1.4*sees+v_sun*max(sz,0.)*.10)*mix(.55,.05,sqrt(deep));
        vec4 shown=vec4(0.); float own=fract(seed*23.+hash(vec2(floor((id.x+floor(seed*7.))*.5),seed*3.)));
        if(shop&&foot<.25){ bool back=s==far.z; vec2 on=back?vec2(hit.x+floor(uv.x*.5)*box.x,hit.y):hit.zy; vec3 goods=s==far.y?(inward.y>0.?vec3(.62):mix(vec3(.30,.19,.11),vec3(.36,.35,.33),step(.5,own))*(.85+.15*step(.04,fract(hit.x*4.)))):shelf(on,own,foot*max(hit.z,1.)); paint=goods;
          float ways=.55/inward.z; vec2 stage=vec2(uv.x*W,from.y)+inward.xy*ways; shown=display(stage,own,foot); if(stage.y>H*.98) shown.a=0.; }
        // Shops burn their lamps by day too: rows of them on the ceiling, light on the goods in the window.
        float inside=shop?.16*dot(v_sky,vec3(.33)):0.; float bulb=shop&&s==far.y&&inward.y>0.?step(length((fract(hit.xz/vec2(1.3,1.5))-.5)*vec2(1.3,1.5)),.11)*(1.-smoothstep(.03,.15,foot)):0.;
        vec3 room=paint*(day+inside*lamp*(1.1-.4*deep))+bulb*lamp*inside*14., warm=paint*lamp*lit*night*(shop?1.15:.10+.75*h2*h2)*(1.1-.5*deep)+bulb*lamp*lit*night*5.;
        room=mix(room,shown.rgb*(v_sky*.62*sees+v_sun*max(sz,0.)*.30*sunShade(v_pos,wall)+inside*lamp*1.7),shown.a); warm=mix(warm,shown.rgb*lamp*lit*night*.85,shown.a);
        if(!tower&&!shop&&use!=5&&use!=10){ float w=fract(uv.x)-.5, open2=mix(.05,.5,h2*h2), fold=.82+.18*sin(uv.x*140.+h*9.); float veil=smoothstep(open2,open2+.02,abs(w))*step(.25,h); vec3 cloth=mix(vec3(.60,.57,.50),h>.8?vec3(.38,.16,.13):vec3(.62,.58,.48),step(.6,h))*fold; room=mix(room,cloth*(v_sky*.8*sees+v_sun*max(sz,0.)*.16),veil*.92); warm=mix(warm,cloth*lamp*lit*night*.16*(.3+h2),veil*.92); }
        vec3 low=v_sky*.30+v_sun*max(mu,0.)*.07, seen=mix(low,mix(v_sky,vec3(dot(v_sky,vec3(.3,.5,.2))),.45)*1.15,smoothstep(-.02,.46,dot(re,up)+(grain(vec2(dot(re,side)*6.+seed*9.,seed*50.),4096.)-.5)*.35));
        if(!tower) seen=across(stead,wall0,re,seen,known,jit);
        // A tower mirrors the houses across the street: blocks of unlike height with rows of windows.
        if(tower){ vec3 re=reflect(-v,normalize(wall+side*bend.x*.005+up*bend.y*.005)); seen=mix(low+v_sun*max(mu,0.)*.09,v_sky*1.25,smoothstep(-.12,.10,dot(re,up))); vec2 to=vec2(atan(dot(re,side),max(dot(re,wall),.02)),dot(re,up)/max(length(vec2(dot(re,side),dot(re,wall))),.05)); to.x+=m.x*.012; to.y+=(m.y-floors*H*.35)*.012; float b2=floor(to.x*3.2+seed*7.), rise2=.10+.75*hash(vec2(b2,seed*31.)); vec2 w2=fract(vec2(to.x*3.2*7.,to.y*26.)); float hole=step(.28,w2.x)*step(.30,w2.y)*(1.-smoothstep(.05,.3,foot)), in2=smoothstep(rise2+.012,rise2-.012,to.y); vec3 k2=1.7*mix(vec3(.30,.27,.23),vec3(.42,.40,.36),hash(vec2(b2,3.)))*(v_sky*.55+v_sun*(.10+.22*hash(vec2(b2,7.)))*max(mu,0.)); seen=mix(seen,k2*(1.-.38*hole)+vec3(1.,.74,.45)*night*.25*hole*step(.7,hash(floor(vec2(to.x*22.4,to.y*26.)))),in2*step(.0,dot(re,wall))*smoothstep(.45,.10,foot)); } float hot=pow(max(dot(re,aTo.xyz),0.),1800.);
        mirror=glass*(seen*f*(tower?mix(vec3(1.),v_tint.rgb*v_tint.rgb*3.5,.5):vec3(1.))+v_sun*hot*f*24.*sunShade(v_pos,wall)+room*(1.-f)*(tower?.35:.9)); glow=glass*warm*(tower?.55:1.);
        if(tower) mirror*=(.72+.5*smoothstep(0.,1.,uv.y/max(floors,1.)))*mix(1.,.80+.40*hash(id*1.7+seed*23.),.55*(1.-calm))*(1.-.30*(1.-calm)*step(hash(vec2(id.y,seed*41.)),.06)); }
      if(wood&&sLook.w>.5&&foot<.25){ // gilt letters on the fascia
        float n=floor((id.x+floor(seed*7.))*.5), pick=1.+floor(hash(vec2(n,seed*77.))*6.99), x2=fract(uv.x); vec2 cell=vec2(pick,sLook.w-1.), at=vec2((x2-.5)*W/1.15*.92+.5,.70-.40*clamp((fract(uv.y)-.775)/.12,0.,1.)); vec3 board=textureLod(tex8,vec3((cell+vec2(.5,.13))*.125,10.),2.).rgb, name=abs(at.x-.5)<.44?textureLod(tex8,vec3((cell+at)*.125,10.),log2(max(foot*110.,1.))).rgb:board;
        float ink=smoothstep(.12,.45,length(name-board))*step(abs(at.y-.5),.145)*(1.-mod(id.x+floor(seed*7.),2.))*step(.775,fract(uv.y))*step(fract(uv.y),.895)*(1.-smoothstep(.10,.25,foot)); base=mix(base,trade2>.68&&trade2<.78?vec3(.02):trade2<.38?vec3(.50,.38,.14):vec3(.62,.58,.48),ink); }
      if(shop&&layer<21.5){ float sign=smoothstep(.75,.77,fract(uv.y))*smoothstep(.93,.91,fract(uv.y)); float white=step(.5,look.g); float own=fract(seed*23.+hash(vec2(floor(uv.x/6.),seed))); vec3 hue=.5+.5*cos(6.28*(own+vec3(0.,.33,.67))); hue=mix(vec3(dot(hue,vec3(.33))),hue,.55)*(own>.6?.35:.8); base=mix(base,mix(hue*.34,vec3(.75),white),sign*(1.-look.a)*.85); float named=sLook.w>.5?sign*(1.-look.a)*(1.-smoothstep(.10,.25,foot)):0.; sign*=1.-named; glow+=mix(hue,vec3(1.),white)*sign*(1.-look.a)*night*(white>.5?1.1:.10)*step(.3,fract(seed*41.));
        // Close by the name of the shop in the language of the place: one of the eight of its country, half as high as the board.
        if(named>0.){ float n=floor(uv.x/3.), pick=floor(hash(vec2(n,seed*77.))*7.99), lod=log2(max(foot*110.,1.)); vec2 cell=vec2(pick,sLook.w-1.), at=vec2((uv.x/3.-n-.5)*3.*W/1.15+.5,.70-.40*clamp((fract(uv.y)-.765)/.145,0.,1.));
          vec3 board=textureLod(tex8,vec3((cell+vec2(.5,.13))*.125,10.),2.).rgb, name=abs(at.x-.5)<.44?textureLod(tex8,vec3((cell+at)*.125,10.),lod).rgb:board; name*=name; base=mix(base,name*.9,named); glow+=name*named*night*.9*step(.3,fract(seed*41.)); } }
#ifdef PAVE
      if(foot<.004&&look.a>.5&&glass<.01&&!wood){ int pv=stuff==2&&(layer<5.5||layer>9.5)?7:stuff==3||stuff==6?2:8; vec2 q=mod(m,256.), b=floor(q/8.); vec3 h=vec3(dot(n,side),dot(n,up),max(dot(n,wall),.05)); float rough=.9, o2=1., l2=1.; paveMacro(pv,q-b*8.,ivec2(b)+ivec2(seed*4096.),foot,vec3(dot(v,side),dot(v,up),dot(v,wall)),vec3(dot(aTo.xyz,side),dot(aTo.xyz,up),dot(aTo.xyz,wall)),0.,base,h,rough,o2,l2); n=normalize(side*h.x+up*h.y+wall*h.z); open*=o2; hidden*=l2; }
#endif
      relief=true; open*=mix(.90,1.,fract(uv.y)); } else {
#endif
    // Rows of courses, panels, plaster: gone before they could shimmer.
    float close=1.-smoothstep(.01,.05,foot);
    if(stuff==2&&close>0.){ float r=floor(m.y/.075); vec2 b=vec2(fract(m.x/.25+mod(r,2.)*.5),fract(m.y/.075)); float line=max(step(b.x,.05),step(b.y,.14)); base*=mix(1.,mix(.82+.36*hash(vec2(r,floor(m.x/.25+mod(r,2.)*.5))),1.5,line),close*.8); }
    else base*=1.+(grain(m*1.7,4096.)-.5)*.20*(1.-smoothstep(.1,.5,foot));
    base*=1.-.30*smoothstep(.5,.95,grain(vec2(m.x*2.1,m.y*.17)+seed*31.,4096.))*(1.-smoothstep(.3,1.5,foot)); base*=.82+.36*mix(grain(m*.21+seed*17.,4096.),.5,smoothstep(1.,4.,foot)); base*=1.-.3*smoothstep(1.6,0.,v_tall);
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
)"
R"(      vec3 re=reflect(-v,n); float fr=.04+.96*pow(1.-clamp(dot(n,v),0.,1.),5.), f=stuff==4?max(fr,.28):max(fr,.07); if(use==10) f*=mix(step(.62,h2),.4,calm);
      vec3 room=vec3(.022,.024,.026); float drawn=smoothstep(.45,.5,h2)*(1.-calm)+calm*.5; if(stuff!=4&&!shop&&use!=5&&use!=10) room=mix(room,vec3(.30,.28,.25)*(v_sky*.6+v_sun*.12),drawn*.6); else room*=v_sky+v_sun*.3;
      vec3 seen=mix(v_sky*.32+v_sun*max(mu,0.)*.06,v_sky*1.15,smoothstep(-.12,.35,dot(re,up)));
#ifndef LEAN
      if(stuff!=4) seen=across(stead,wall0,re,seen,known,jit);
#endif
      float hot=pow(max(dot(re,aTo.xyz),0.),2500.);
      mirror=(seen*f+v_sun*hot*f*30.*sunShade(v_pos,n))*(stuff==4?mix(vec3(1.),base*4.,.4)*(.72+.5*smoothstep(0.,1.,y/max(floors,1.)))*mix(1.,.62+.76*h,.55*(1.-calm)):vec3(1.));
      float part=use==10?0.:use==1||use==0?.30:use==2?.24:use==3?.17:use==5?.08:use==8?.0:.15; part*=.55+.9*fract(seed*37.); if(shop) part=.75; float lit=mix(step(h,part),part,calm);
      vec3 lamp=mix(vec3(1.,.60,.27),stuff==4||use==3||shop?vec3(1.,.90,.74):vec3(1.,.74,.45),h2); glow=lamp*lit*(shop?.45:.05+.42*h2*h2*mix(1.,.8,calm))*night*glass;
      base*=1.-.45*(hole-glass)*(1.-calm); base=mix(base,room,0.); base*=1.-glass; mirror=mirror*glass+room*glass; }
    if(stuff==6&&!blank){ float iron=(one(y,fw.y,2.,2.32)+one(y,fw.y,5.,5.32))*step(4.5,floors); base=mix(base,vec3(.03),iron*.55*(1.-.5*smoothstep(.02,.2,foot))); }
    if(!blank&&floors>2.5&&stuff!=4) base*=1.-.3*one(y,fw.y+.02,floors-.14,floors-.08)-.18*one(y,fw.y+.02,.96,1.);
    if(shop) base=mix(base,mix(vec3(.05),vec3(.25,.10,.06),step(.5,fract(seed*13.)))*(.4+fract(seed*29.)),one(y,fw.y,.78,.95)*.85);
    open*=.86+.14*smoothstep(0.,1.5,v_tall); } }
  else if(kind==1){ float g=grain(v_way*.9+seed*40.,4096.)*.5+grain(v_way*.17+seed*9.,4096.)*.5; base*=1.+(g-.5)*.42*(1.-smoothstep(.6,3.,foot)); base*=1.-.1*(1.-smoothstep(.02,.1,foot))*row(v_way.x*.4,fw.x*.4+.02,.0,.02); }
  else if(kind==2){ if(v_form.w>1.5){      // sheet iron: standing seams, sheets of unlike age, rust that runs down
        float near=1.-smoothstep(.03,.2,foot), sheet=hash(vec2(floor(v_way.x/.62),floor(v_way.y/1.9+hash(vec2(floor(v_way.x/.62),seed*7.))*3.)+seed*90.)); base*=1.+(sheet-.5)*.22*(1.-smoothstep(.2,1.,foot)); base*=1.-.45*near*row(v_way.x/.62,fw.x/.62,.0,.045);
        float old=grain(v_way*vec2(.9,.16)+seed*40.,4096.); base=mix(base,vec3(.20,.105,.06),smoothstep(.62,.88,old)*step(.45,fract(seed*23.))*.55); base*=.86+.28*grain(v_way*.35+seed*11.,4096.); vec3 re=reflect(-v,n); mirror=v_sky*(.05+.5*pow(1.-clamp(dot(n,v),0.,1.),4.))*.5; }
      else if(v_form.w>.5){ float far=smoothstep(.10,.22,foot), pale=row(v_way.x,fw.x,.24,.76)*one(v_way.y,fw.y,.06,.80), pane=row(v_way.x,fw.x,.33,.67)*one(v_way.y,fw.y,.12,.66); base=mix(base,vec3(.42,.38,.31),far*pale*.8); base=mix(base,vec3(.03),far*pane*.9); base*=1.-.16*(1.-smoothstep(.02,.1,foot))*row(v_way.x*5.,fw.x*5.,.0,.12); base*=.93+.14*hash(vec2(floor(v_way.x*5.),seed*90.)); }
    else { float c2=1.-smoothstep(.02,.12,foot); base*=1.-.35*c2*row(v_way.y*3.3,fw.y*3.3,.0,.2)-.12*c2*row(v_way.x*4.,fw.x*4.,.0,.15); base*=.88+.24*mix(hash(floor(v_way*vec2(4.,3.3))),.5,1.-c2); } }
  else if(kind==3){      // bridges (planet/Bridges.h): the road on the deck, its sides, railings; metres across and along
    float code=floor(v_form.x*40.+.5), cw=v_form.w, close=1.-smoothstep(.03,.12,foot); open=1.;
    if(code>95.5){ float y=v_way.y, k=max(max(row(v_way.x/.125,fw.x/.125,0.,.14)*step(y,1.),row(v_way.x/2.,fw.x/2.,0.,.030)),max(one(y,fw.y,.96,1.04),one(y,fw.y,.07,.11))); 
#ifndef WALLS
      if(k<.02+.96*townNoise(gl_FragCoord.xy)) discard;
#endif
      if(dot(n,v)<0.) n=-n; }
    else if(code>79.5){ bool lid=abs(dot(n,up))>.7; float wear=grain(v_way*.9+seed*40.,4096.), run=grain(v_way*vec2(1.7,.12)+seed*90.,4096.), damp=smoothstep(1.2,.0,v_tall)*(lid?0.:1.); base*=.84+.32*wear;
      if(code>80.5&&!lid){ float r=floor(v_way.y/.42), u=v_way.x/.86+.5*mod(r,2.)+.13*sin(r*7.), c1=floor(u), own=hash(vec2(c1,r+seed*31.)), fine=1.-smoothstep(.04,.16,foot); vec2 f=vec2(fract(u)*.86,fract(v_way.y/.42)*.42), e=min(f,vec2(.86,.42)-f); float seam=smoothstep(.004+foot*.5,.014+foot,min(e.x,e.y)); base*=mix(1.,(.72+.5*own),fine)*mix(1.,mix(.42,1.,seam),fine); base=mix(base,base*vec3(1.08,.98,.84),own*fine); }
      else if(!lid){ float seam=row(v_way.x/3.,fw.x/3.,0.,.008); base*=1.-.45*seam*(1.-smoothstep(.02,.1,foot)); }
      base*=1.-(lid?.0:.38)*smoothstep(.52,.86,run); base=mix(base,base*vec3(.42,.46,.36),damp*.7*smoothstep(.3,.7,wear+damp*.3)); if(dot(n,v)<0.) n=-n; }
    else { vec2 uv0=v_way; float x=v_way.x, y=v_way.y; bool walk=abs(x)>cw+.02||code>31.5&&code<47.5, steps=code>47.5&&code<63.5; float layer=walk?27.:26.; vec4 look=textureGrad(tex6,vec3(v_way*.5,layer),gx*.5,gy*.5);
      if(walk) base=vec3(.215,.205,.19); else base*=.90+.2*grain(vec2(x*.9,y*.07),256.)-.10*smoothstep(.55,.8,grain(v_way*.13+7.,64.));
      base*=mix(vec3(1.),mix(vec3(.5),look.rgb,.6)*2.,close); if(steps){ float t=fract(y/.32); base*=mix(.62,1.,smoothstep(.0,.12+fw.y,t))*(t>.86?1.18:1.); }
      if(!walk&&!steps&&n==n&&dot(n,up)>.3){ float lanes=mod(code,16.), gone=step(15.5,code)*step(code,31.5), off=gone>.5?9.:5., lane=(2.*cw-.8)/max(lanes,1.), u=(x+cw-.4)/lane, k=floor(u+.5), line=0.; if(k>.5&&k<lanes-.5) line=one((u-k)*lane,fw.x,-.065,.065)*row((y-off*.5)/(3.+off),fw.y/(3.+off),0.,3./(3.+off)); line=max(line,gone*one(abs(x),fw.x,cw-.425,cw-.275)); if(v_tint.a>.002&&night>0.){ float gap=gone>.5?38.:30., i0=floor(y/gap), first=floor(v_tint.a*255.+.5)-1., pools=0.; for(float i=max(i0-1.,0.);i<i0+1.5;i++){ vec2 q=vec2(x-cw*(mod(first+i,2.)>.5?-1.:1.),y-(i+.5)*gap)/19.; float l2=dot(q,q); if(l2<1.) pools+=pow(1.+l2*5.,-1.5)*(1.-l2); } lamped=vec3(1.,.77,.52)*(pools*1.05+.12)*night; } base=mix(base,vec3(.58)*(.75+.35*grain(v_way*3.,4096.)),line*.92);
#ifdef PAVE
        if(foot<.004){ vec3 qx=dFdx(v_pos), qy=dFdy(v_pos); float det=gx.x*gy.y-gx.y*gy.x; vec3 A=normalize((qx*gy.y-qy*gx.y)*sign(det)), B=normalize((qy*gx.x-qx*gy.x)*sign(det)), N=dot(n,v)<0.?-n:n; A=normalize(A-N*dot(A,N)); B=normalize(cross(N,A))*sign(dot(cross(N,A),B)); vec2 q=mod(uv0,256.), b=floor(q/8.); vec3 h=vec3(0.,0.,1.); float rough=.9, o2=1., l2=1.;
          paveMacro(walk?3:line>.5?5:1,q-b*8.,ivec2(b),foot,vec3(dot(v,A),dot(v,B),dot(v,N)),vec3(dot(aTo.xyz,A),dot(aTo.xyz,B),dot(aTo.xyz,N)),0.,base,h,rough,o2,l2); n=normalize(A*h.x+B*h.y+N*h.z); open*=o2; hidden*=l2; }
#endif
      }
      glow=vec3(1.,.62,.3)*base*night*.16; } }
  else if(kind==6){ float near=1.-smoothstep(.01,.06,foot); base*=.8+.4*mix(.5,grain(v_way*9.,4096.),near); float s=one(v_way.x,fw.x,-1.3,1.3)*row(v_way.y/.62,fw.y/.62,.0,.42); base=mix(base,seed>.25?vec3(.27,.26,.24):vec3(.09,.07,.055),s*.9); open=1.; }
  else if(kind==7){      // the skin of a dome: standing seams, or what the old masters laid
#ifdef LEAN
    float gold=step(.2,base.r-base.b)*step(base.r*.45,base.g), hot=pow(max(dot(reflect(-v,n),aTo.xyz),0.),60.); mirror=(v_sky*.6+v_sun*hot*3.)*mix(vec3(.05),vec3(1.,.74,.32)*.75,gold); base*=1.-.7*gold; }
#else
    float a=v_way.x, t=v_way.y, code=floor(v_form.x*40.+.5), skin=mod(code,32.), pick=floor(code/32.), wa=max(fw.x,1e-5); if(wa>.5) wa=.004; vec3 other=pick<.5?vec3(.80,.78,.72):pick<1.5?vec3(.62,.42,.07):vec3(.05,.20,.09), side=normalize(cross(up,n)); float N=skin<.5?24.:skin<1.5?16.:skin<2.5?12.:skin<3.5?10.:16., x=a*N, soft=N*wa+.02;
    if(skin<.5){ float s=one(x,soft,-.05,.05); base*=1.-.35*s; n=normalize(n+side*(fract(x)-.5)*.10); }
    else if(skin<1.5){ x+=t*5.; float f=fract(x); base=mix(base,other,smoothstep(.5-soft,.5+soft,f)*(1.-smoothstep(1.-soft,1.,f))); n=normalize(n+side*cos(f*12.566)*.55); }
    else if(skin<2.5){ vec2 q=vec2(x+t*7.,x-t*7.), f=fract(q)-.5; float odd=mod(floor(q.x)+floor(q.y),2.); base=mix(base,other,odd); n=normalize(n+side*(f.x+f.y)*.8+up*(f.x-f.y)*.8); base*=1.-.4*smoothstep(.40,.5,max(abs(f.x),abs(f.y))); }
    else if(skin<3.5){ float z=t*11.+abs(fract(x)-.5)*1.6, f=fract(z); base=mix(base,other,step(.5,f)); n=normalize(n+side*sign(fract(x)-.5)*.30+up*(f-.5)*.3); }
    else n=normalize(n+side*cos(fract(x)*6.283)*.5);
    base*=.86+.28*grain(vec2(a*60.,t*9.)+seed*20.,4096.); float gold=step(.2,base.r-base.b)*step(base.r*.45,base.g); vec3 re=reflect(-v,n); float fr=.05+.95*pow(1.-clamp(dot(n,v),0.,1.),5.); vec3 seen=mix(v_sky*.32+v_sun*max(mu,0.)*.06,v_sky*1.15,smoothstep(-.12,.35,dot(re,up))); float hot=pow(max(dot(re,aTo.xyz),0.),60.);
    mirror=(seen+v_sun*hot*3.*sunShade(v_pos,n))*mix(vec3(fr*.6),vec3(1.,.74,.32)*.75,gold); base*=1.-.7*gold; }
#endif
  else if(kind==9){      // signs one above another, each lit from within
    float cellAt=floor(v_way.y), fy=fract(v_way.y), frame=max(step(.94,fy),step(fy,.06)); base=vec3(.30);
#ifndef LEAN
    if(v_form.w>.5){ float gap=step(.12,hash(vec2(cellAt,seed*37.))); vec3 board=.5+.5*cos(6.28*(hash(vec2(cellAt,seed*91.))+vec3(0.,.33,.67))); board=mix(vec3(dot(board,vec3(.33))),board,.75)*.6; vec3 name=board;
      if(sLook.w>.5){ vec2 cell=vec2(mod(floor(seed*63.)+cellAt*3.,8.),sLook.w-1.), at=vec2((v_way.x-.5)*.9+.5,.70-.40*fy); name=textureLod(tex8,vec3((cell+at)*.125,10.),log2(max(foot*150.,1.))).rgb; name*=name; }
      name=mix(vec3(.62,.62,.58),name,gap); base=mix(name*.9,vec3(.22),frame); glow=name*night*.85*(1.-frame)*step(.15,hash(vec2(cellAt,seed*13.))); }
#endif
    }
  else if(kind==5&&seed>.99) glow=vec3(1.,.76,.46)*2.2*night*smoothstep(.2,-.4,dot(n,up));
  // Forty years without paint: soot under every ledge, moss where water stands, plates that fell off and left the grey wall.
#ifndef LEAN
  if(use==10&&(kind==0||kind==1)){ vec2 m=kind==0?v_way*vec2(max(v_form.x,.3),3.1):v_way; float a=grain(m*.35+seed*23.,4096.), b=grain(m*1.9+seed*5.,4096.), run=grain(vec2(m.x*1.4,m.y*.09)+seed*41.,4096.); base*=mix(.62,1.05,a)*mix(1.,.55,smoothstep(.5,.85,run)*(kind==0?1.:0.)); vec3 moss=mix(vec3(.050,.062,.026),vec3(.10,.10,.045),b); float wet=kind==1?smoothstep(.42,.62,a*.6+b*.4):smoothstep(3.2,0.,v_tall)*smoothstep(.35,.6,a*.5+b*.5); base=mix(base,moss,wet*.8); }
#endif
  // Snow on roofs and ledges; it slides off what is steep and off sheet iron first.
  if(aSeason.x>0.&&!(kind==3&&v_form.x*40.<79.5)){ vec3 bare=base; base=snowed(base,relief?normalize(mix(normalize(v_n),n,.6)):n,up,kind==2?.95:kind==7?.45:1.); mirror*=1.-clamp(length(base-bare)*1.4,0.,1.); }
  else if(aSeason.x>0.) base=snowed(base,n,up,abs(v_way.x)>v_form.w?.5:.12);
  float nl=max(dot(n,aTo.xyz),0.), shade=nl>0.?sunShade(v_pos,relief?normalize(v_n):n)*hidden:0.; if(kind==4||kind==5) open=1.;
  vec3 wn=townWay(n), wall=townWay(normalize(v_n)); float sunny=dot(normalize(v_n),aTo.xyz)>0.&&mu>0.?(known>0.?mix(1.,townFree(stead+wall*.5,townWay(aTo.xyz),jit,260.),known):1.):0.; if(known>0.) shade*=sunny;
  sees*=mix(1.,(.56+.44*dot(n,up))/max(over,.12),relief?.6:1.); vec4 back=townBounce(stead,relief?normalize(wn+wall):wn);      // what hangs over a wall has light from the wall
  vec3 light=v_sun*nl*shade*smoothstep(-.02,.04,mu)+v_sky*open*sees+mix((v_sun*max(mu,0.)*.6+v_sky*.4)*.30*(1.-.75*dot(n,up))*mix(.42,1.,clamp(v_tall/16.,0.,1.)),back.rgb,back.a)*open;
  // The hollows of a relief are lit by the sunny wall around them, too small a thing for the probes.
  if(relief) light+=v_sun*max(dot(normalize(v_n),aTo.xyz),0.)*(1.-hidden)*sunny*.16;
  { float lamps=known*smoothstep(130.,80.,dist); light+=mix(vec3(1.,.64,.36)*night*.34*exp(-v_tall/8.)*(kind==0||kind==5?1.:.2)+lamped,townLamps(stead,wn),lamps);
#ifndef LEAN
    if(night>0.&&dist<220.) light+=carLight(v_pos*hOffset.w,n)*night;
#endif
  }
  light+=vec3(1.,.74,.5)*night*.03+torchOn(v_pos,n,relief?normalize(v_n):n,hOffset.w);
  vec3 c=base*light+mirror+glow; o_color=vec4(rtsEncodeScene(c*v_left+v_haze),1.); }
)";
};

} // namespace genesis::world
