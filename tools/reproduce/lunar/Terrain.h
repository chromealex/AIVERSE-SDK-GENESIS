// Presentation-only import and scheduling. Renderer3D and STRATA own the draws.
#pragma once
#include "engine/render/StrataPortableRender.h"
#include "engine/render/Renderer3D.h"
#include <algorithm>
#include <array>
#include "Regolith.h"
#include "engine/game/gen/GenNoise.h"
#include <bit>
#include <vector>
#include <string>
#include <cmath>
#include <cstdlib>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <string_view>

namespace lunar::terrain {
namespace fs=std::filesystem;
namespace r=aiverse::render;
namespace gfx=aiverse::gfx;
namespace st=r::strata;

struct Stats {
    unsigned drawn=0,nodes=0,pages=0,resident=0,requested=0;
    bool strata=false;
    uint64_t uploadedBytes=0,triangles=0,diskBytes=0;
};

// One angular chart, anchored to the IAU centre of Copernicus. Reuse the
// V1 model attributes, UV frame and texture owner before engine upload.
namespace detail {
constexpr double degree=3.14159265358979323846/180.,lon=-20.08*degree,lat=9.62*degree,radius=1737400.;
inline double smooth(double a,double b,double x) {
    const auto t=std::clamp((x-a)/(b-a),0.,1.);
    return t*t*(3-2*t);
}
inline r::float3 local(double x,double y,double z) {
    const double m=std::cos(lon)*x-std::sin(lon)*z;
    return {float(-std::sin(lon)*x-std::cos(lon)*z),
            float(std::cos(lat)*m+std::sin(lat)*y),
            float(std::sin(lat)*m-std::cos(lat)*y)};
}
inline bool read(const fs::path& path,std::string& data) {
    std::ifstream input(path,std::ios::binary);
    if (!input) return false;
    data.assign(std::istreambuf_iterator<char>(input),{});
    return !input.bad();
}

struct Grid {
    std::vector<int16_t> h;
    double centre=0;
    // Keep only the centre strip of the V1 material until the landing
    // mesh has inherited its colour and tangent-space slopes.
    struct PatchImage {
        int w=0,h=0;
        std::vector<uint8_t> pixels;
        bool copy(const r::Image& image) {
            w=image.width; h=image.height;
            if (w<8||h<8||w>8192||h>8192) return false;
            const auto& src=image.rgba.empty() && image.sharedRgba ? *image.sharedRgba : image.rgba;
            if (src.size()!=size_t(w)*h*4) return false;
            pixels.assign(src.begin()+4*w*(h*4/10),src.begin()+4*w*(h*6/10));
            return true;
        }
        double sample(double x,double z,int channel) const {
            const double u=w*(.5+x/(6*degree*radius*std::cos(lat)))-.5;
            const double t=h*(.5+z/(6*degree*radius))-.5;
            const int a=int(u),b=int(t),k=4*(w*(b-h*4/10)+a)+channel;
            auto at=[&](int row){return std::lerp(double(pixels.at(k+row)),double(pixels.at(k+row+4)),u-a);};
            return std::lerp(at(0),at(4*w),t-b)/255.;
        }
    };
    PatchImage colour,slopes;
    bool load(const fs::path& path) {
        if (std::endian::native!=std::endian::little) return false;
        h.resize(513*513);
        std::ifstream f(path,std::ios::binary);
        if (!f.read(reinterpret_cast<char*>(h.data()),h.size()*2) || f.peek()!=EOF) return false;
        for (auto v:h) if (v>6000 || v < -8500) return false;
        centre=.5*h[h.size()/2];
        return true;
    }
    void globe(r::ModelVertex& v) const {
        const auto p=v.pos,n=v.nrm;
        const auto t=v.tangent;
        v.nrm=local(n.x,n.y,n.z);
        const auto a=local(t.x,t.y,t.z);
        v.tangent={a.x,a.y,a.z,t.w};
        auto q=local(p.x,p.y,p.z);
        const double s=std::hypot(q.x,q.z);
        // Keep the low-resolution cap beneath the local surface. Both assets
        // draw through the overlap, avoiding a distance-triggered swap.
        if (q.y>0) q.y-=float(4200*(1-smooth(38000,79000,s)));
        q.y-=float(radius+centre);
        v.pos=q;
    }
    static double warp(double u) {
        const double x=2*u-1;
        return x*(.015+.985*std::pow(std::abs(x),1.4));
    }
    void regional(r::ModelVertex& v) const {
        const auto i=std::clamp(int(std::lround(512*v.uv.x)),0,512);
        const auto j=std::clamp(int(std::lround(512*v.uv.y)),0,512);
        const double u=warp(i/512.),t=warp(j/512.);
        v.uv={float(.5+.5*u),float(.5+.5*t)};
        const auto phi=lat-3*t*degree, lambda=lon+3*u*degree;
        const double x=std::cos(lambda)*std::cos(phi),y=std::sin(phi),z=-std::sin(lambda)*std::cos(phi);
        const double rr=radius+.5*h[j*513+i];
        auto q=local(rr*x,rr*y,rr*z);
        // Local vertical from a double-precision dot product, avoiding
        // roundoff from subtracting a million-metre translation in float.
        const double h0=rr*(std::cos(lat)*std::cos(lambda-lon)*std::cos(phi)+std::sin(lat)*y)-radius-centre;
        const double s=std::hypot(q.x,q.z);
        q.y=float(-.08+(h0+.08)*smooth(35,180,s)-2300*smooth(53500,85000,s)-400*(1-smooth(2600,5250,s)));
        v.pos=q;
        v.nrm=local(x,y,z);
        const auto a=local(-std::sin(lambda),0,-std::cos(lambda));
        v.tangent={a.x,a.y,a.z,1};
        // The modeled landing site uses a subdued, uniform colour scale
        // toward the centre. The measured albedo remains the texture input.
        const uint32_t c=uint32_t(88+167*smooth(400,5750,s));
        v.color=0xff000000u|c|c<<8|c<<16;
    }
};


// The intermediate height chart samples the same SLDEM measurements.
// Below the measurement scale, deterministic AIVERSE GEN roughness and
// dust are artist assumptions. Keep the 32 m rock bed clear of this mesh.
struct Landing {
    std::unique_ptr<r::Model> model;
    static float noise(double x,double z,double pitch,unsigned seed) {
        return float(aiverse::gen::gradNoise2(int64_t(x*65536/pitch)+31717,
                                             int64_t(z*65536/pitch)-1653,seed))/65536.f;
    }
    static r::Image mineral() {
        r::Image image;
        constexpr int n=512;
        image.name="Lunar mineral aggregates";
        image.width=image.height=n;
        std::vector<float> h(n*n);
        auto at=[&](int i,int j)->float& {return h[((j+n)%n)*n+(i+n)%n];};
        auto band=[](int x,int y) {
            return .68f*noise(x,y,24,342)+.35f*noise(x,y,7,811)+.27f*noise(x,y,2.1,670);
        };
        for (int j=0;j<n;++j) for (int i=0;i<n;++i) {
            const float s=float(smooth(0,n,i)),t=float(smooth(0,n,j));
            at(i,j)=std::lerp(std::lerp(band(i,j),band(i-n,j),s),
                              std::lerp(band(i,j-n),band(i-n,j-n),s),t);
        }
        auto encode=[](float f){return uint8_t(std::lround(127.5f*(1+f)));};
        image.rgba.reserve(n*n*4);
        for (int j=0;j<n;++j) for (int i=0;i<n;++i) {
            const auto v=r::normalize(r::float3{at(i-1,j)-at(i+1,j),at(i,j-1)-at(i,j+1),1.6f});
            image.rgba.insert(image.rgba.end(),{encode(v.x),encode(v.y),encode(v.z),255});
        }
        return image;
    }
    // GPU-TWIN: exempt — one-time presentation asset import, no simulation.
    bool init(gfx::Device& dev,const Grid& land) {
        constexpr int w=513;
        std::array<double,w> axis,uv;
        for (int i=0;i<w;++i) {
            axis[i]=7000*std::sinh(7.5*(i-256)/256.)/std::sinh(7.5);
            uv[i]=Grid::warp(i/512.);
        }
        auto index=[&](double u){
            int a=int(std::upper_bound(uv.begin(),uv.end(),u)-uv.begin())-1;
            return a+(u-uv[a])/(uv[a+1]-uv[a]);
        };
        model=std::make_unique<r::Model>();
        auto& m=*model;
        m.path="genesis/lunar/landing";
        m.batching.autoLod=false;
        m.images.push_back(mineral());
        auto& mat=m.materials.emplace_back();
        mat.baseColor={1,1,1,1};
        mat.normalTex=0; mat.roughness=.96f;
        m.vertices.resize(w*w);
        m.indices.reserve(6*(w-1)*(w-1));
        auto at=[&](int i,int j)->r::ModelVertex& {return m.vertices[size_t(j*w+i)];};
        for (int j=0;j<w;++j) for (int i=0;i<w;++i) {
            const double x=axis[i],z=axis[j],s=std::hypot(x,z);
            const double u=index(x/(3*degree*radius*std::cos(lat))),t=index(z/(3*degree*radius));
            const int a=int(u),b=int(t),k=a+w*b;
            auto sample=[&](int row){return std::lerp(double(land.h[k+row]),double(land.h[k+row+1]),u-a);};
            const double source=.5*std::lerp(sample(0),sample(w),t-b)-land.centre-s*s/(2*radius);
            const double pitch=std::max(.4,.03*std::max(std::abs(x),std::abs(z)));
            double rough=0,pigment=0;
            for (int f=0;f<10;++f) {
                const double scale=128*std::pow(.47,f);
                const double weight=smooth(pitch,3*pitch,scale);
                if (weight<=0) break;
                auto p=noise(x,z,scale,850+f);
                rough+=.048*scale*weight*p;
                pigment+=.28*weight*p;
            }
            const double fade=smooth(15,140,s);
            const double contact=smooth(10,14.5,s+noise(x,z,3,111));
            const double y=-.08+.088*contact+source*smooth(35,270,s)+rough*fade-410*smooth(4410,6400,s);
            auto& v=at(i,j);
            v.pos={float(x),float(y),float(z)};
            const auto frequency=(1-smooth(15,28,s))/.82+1./13;
            v.uv={float(x*frequency),float(-z*frequency)};
            v.color=0xff000000u;
            for (int c=0;c<3;++c) {
                const double base=(.167-.011*c)*.70*(1+.63*pigment*smooth(14,33,s));
                const double parent=std::pow(land.colour.sample(x,z,c),2.2)*((88+167*smooth(400,5750,s))/255.);
                const double luma=std::lerp(base,parent,smooth(650,3700,s));
                v.color|=uint32_t(255*std::clamp(luma,.025,1.))<<(8*c);
            }
        }
        for (int j=0;j<w;++j) for (int i=0;i<w;++i) {
            const auto a=at(std::max(i-1,0),j).pos,b=at(std::min(i+1,w-1),j).pos;
            const auto c=at(i,std::max(j-1,0)).pos,d=at(i,std::min(j+1,w-1)).pos;
            const float dx=(b.y-a.y)/(b.x-a.x),dz=(d.y-c.y)/(d.z-c.z);
            auto& v=at(i,j);
            v.nrm=r::normalize(r::float3{-dx,1,-dz});
            const auto x=axis[i],z=axis[j];
            const auto slope=[&](int c){return float(2*land.slopes.sample(x,z,c)-1);};
            const auto normal=r::normalize(r::float3{slope(0),slope(2),-slope(1)});
            v.nrm=r::normalize(r::lerp(v.nrm,normal,float(smooth(3000,4000,std::hypot(x,z)))));
            const auto tangent=r::normalize(r::float3{v.nrm.y,-v.nrm.x,0});
            v.tangent={tangent.x,tangent.y,0,1};
            const unsigned k=j*w+i;
            if (i&&j) m.indices.insert(m.indices.end(),{k-w-1,k-1,k-w,k-w,k-1,k});
        }
        auto& p=m.meshes.emplace_back().primitives.emplace_back();
        p.vertexCount=uint32_t(m.vertices.size());
        p.indexCount=uint32_t(m.indices.size());
        const auto count=regolith::Patch::addBelt(m,[&](float x,float z) {
            auto cell=[&](float coord){return int(std::upper_bound(axis.begin(),axis.end(),coord)-axis.begin())-1;};
            const int a=cell(x),b=cell(z);
            const auto u=(x-axis[a])/(axis[a+1]-axis[a]),t=(z-axis[b])/(axis[b+1]-axis[b]);
            auto h=[&](int dx,int dz){return at(a+dx,b+dz).pos.y;};
            return float(u+t<=1 ? (1-u-t)*h(0,0)+u*h(1,0)+t*h(0,1)
                                : (u+t-1)*h(1,1)+(1-u)*h(0,1)+(1-t)*h(1,0));
        });
        if (!count) return false;
        std::printf("Landing belt: %zu rocks.\n",count);
        m.nodes.emplace_back().mesh=0;
        m.finalize();
        return r::uploadModel(dev,m);
    }
    void draw(r::Renderer3D& renderer,const r::mat4& world,Stats& stats) const {
        r::ModelDraw d;
        d.model=model.get(); d.world=world;
        renderer.drawModel(d);
        ++stats.drawn;
        for (const auto& p:model->meshes.front().primitives) stats.triangles+=p.indexCount/3;
    }
    void shutdown(gfx::Device& dev){
        if (model) r::releaseModel(dev,*model);
        model.reset();
    }
};

struct Source {
    std::unique_ptr<r::Model> model;
    st::SceneStaging staging;
    st::PortableSource streaming;
    st::PortableLodHistory history;
    std::unique_ptr<r::Model> alias;
    std::vector<st::IndexDemand> demands;
    bool active=false;
    unsigned nodes=0;
    bool init(gfx::Device& dev,const fs::path& folder,Grid& land,bool regional) {
        const std::string name=regional?"copernicus.glb":"moon.glb";
        model=r::loadModel(name,[&](const std::string& key,std::string& blob) {
            return key==name && read(folder/name,blob);
        });
        if (!model || model->vertices.size()!=(regional?263169u:205759u)) return false;
        for (auto& v:model->vertices) {
            if (regional) land.regional(v); else land.globe(v);
        }
        // Suppress high-frequency slope detail towards the boundary of
        // the regional map, where it meets the lower resolution globe.
        if (regional) for (const auto& m:model->materials) if (m.normalTex>=0) {
            auto& image=model->images.at(m.normalTex);
            if (!land.slopes.copy(image) || !land.colour.copy(model->images.at(m.baseTex))) return false;
            if (image.rgba.empty() && image.sharedRgba) {
                image.rgba=*image.sharedRgba; image.sharedRgba.reset();
            }
            if (image.rgba.size()!=size_t(4)*image.width*image.height) return false;
            for (int j=0;j<image.height;++j) for (int i=0;i<image.width;++i) {
                const double s=181940*std::hypot((i+.5)/image.width-.5,(j+.5)/image.height-.5);
                const double f=smooth(45000,70000,s);
                auto* p=image.rgba.data()+4*(i+j*image.width);
                for (int k=0;k<3;++k) p[k]=uint8_t(std::lround((1-f)*p[k]+f*(k==2?255:128)));
            }
        }
        model->finalize();
        if (const char* flag=std::getenv("AIVERSE_STRATA"); flag && std::string_view(flag)=="off") {
            model->batching.autoLod=false;
            return r::uploadModel(dev,*model);
        }
        st::prepareStrataOnlySource(*model);
        const auto cache=std::getenv("GENESIS_LUNAR_CACHE");
        const fs::path directory=cache ? fs::path(cache) : fs::path{};
        if (!directory.empty()) {
            fs::create_directories(directory);
            st::CookIo io;
            io.read=[directory](const std::string& key,std::string& data){return read(directory/key,data);};
            io.writeDirectory=directory.string();
            staging.setCookIo(std::move(io));
        }
        staging.setAllowPreparedRootLods(true);
        const bool ok=staging.stage(name,*model);
        const auto* asset=staging.find(name);
        if (!r::uploadModel(dev,*model)) return false;
        if (!ok || !asset) {
            std::fprintf(stderr,"Lunar STRATA import unavailable, original draw retained.\n");
            return true;
        }
        std::shared_ptr<st::DiskIndexPages> archive;
        if (!directory.empty()) {
            archive=std::make_shared<st::DiskIndexPages>();
            const auto path=(directory/st::DiskIndexPages::archiveFilename(name)).string();
            if (!archive->open(path,*asset) &&
                !(st::DiskIndexPages::writeArchive(path,*asset) && archive->open(path,*asset))) return false;
        }
        std::string error;
        streaming.setMergeAdjacentClusters(true);
        const auto total=staging.stats().indexBytes;
        nodes=unsigned(staging.stats().clusterNodes);
        active=streaming.stage(dev,*model,*asset,&error,std::min<uint64_t>(total,10<<20),true,1<<20,archive);
        if (active && archive) staging.discardArchivedCpuIndices(name);
        std::printf("Lunar %s STRATA %u clusters %llu index bytes %s\n",name.c_str(),nodes,
                    (unsigned long long)total,active?"streamed":"fallback");
        return true;
    }
    void select(const r::mat4& world,const std::vector<st::PortablePassView>& view,Stats& stats) {
        alias.reset();
        if (!active) return;
        demands.clear();
        const auto from=streaming.stats().selectedClusters;
        if (!streaming.collectResidencyDemands(world,view,false,demands,&history,.12f) ||
            !streaming.updateResidency(demands)) return;
        auto next=std::make_unique<r::Model>();
        if (!streaming.prepareModel(world,view,false,*next,nullptr,&history,.12f)) return;
        alias=std::move(next);
        stats.nodes+=unsigned(streaming.stats().selectedClusters-from);
        stats.pages+=nodes;
        stats.requested+=unsigned(demands.size());
        const auto& d=*streaming.residencyStats();
        stats.resident+=d.residentNodes;
        stats.uploadedBytes+=d.uploadedBytes;
        stats.diskBytes+=d.diskBytesRead;
    }
    void draw(r::Renderer3D& renderer,const r::mat4& world,Stats& stats) const {
        r::ModelDraw draw;
        draw.model=alias?alias.get():model.get();
        draw.world=world;
        for (const auto& m:draw.model->meshes)
            for (const auto& p:m.primitives) stats.triangles+=p.indexCount/3;
        renderer.drawModel(draw);
        ++stats.drawn;
        stats.strata=stats.strata || bool(alias);
    }
    void shutdown(gfx::Device& dev) {
        alias.reset();
        streaming.shutdown(dev);
        if (model) r::releaseModel(dev,*model);
        model.reset();
        staging.clear();
    }
};
} // namespace detail

class WorldSurface {
    detail::Source sphere,crater;
    detail::Grid grid;
    detail::Landing apr;
    Stats current{};
    gfx::Device* device=nullptr;
    std::vector<st::PortablePassView> passes;
public:
    bool init(gfx::Device& dev,const fs::path& folder) {
        device=&dev;
        const bool ok=grid.load(folder/"landing.i16") && sphere.init(dev,folder,grid,false) &&
               crater.init(dev,folder,grid,true) && apr.init(dev,grid);
        grid={};
        if (!ok) shutdown(dev);
        return ok;
    }
    static double units(double d) {return d<=200 ? 1 : 200/d;}
    void setCamera(const r::Camera3D& camera,int w,int h) {
        const bool depth=device->info().clipDepthZeroToOne;
        passes={{camera.proj(float(w)/h,depth)*camera.view(),w,h,depth,.9f}};
        current={};
    }
    void draw(r::Renderer3D& renderer,double d,uint64_t /*entity*/) {
        const float u=float(units(d));
        const auto world=r::mat4::scale({u,u,u});
        current.strata=false;
        const bool global=d>22000;
        if (d>420000) sphere.select(world,passes,current);
        else sphere.alias.reset();
        if (d>2200) crater.select(world,passes,current);
        if (global) sphere.draw(renderer,world,current);
        if (d>2200) crater.draw(renderer,world,current);
        if (d<1000000) apr.draw(renderer,world,current);
    }
    const Stats& stats() const { return current; }
    void shutdown(gfx::Device& dev) {apr.shutdown(dev);crater.shutdown(dev); sphere.shutdown(dev);}
};
} // namespace lunar::terrain
