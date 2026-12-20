// Presentation-only import and scheduling. Renderer3D and STRATA own the draws.
#pragma once
#include "engine/render/StrataPortableRender.h"
#include "engine/render/Renderer3D.h"
#include <algorithm>
#include <array>
#include "Regolith.h"
#include "LunarChart.h"
#include "engine/game/gen/GenNoise.h"
#include <bit>
#include <vector>
#include <string>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <cstdio>
#include <deque>
#include <filesystem>
#include <fstream>
#include <future>
#include <iterator>
#include <limits>
#include <memory>
#include <string_view>

namespace lunar::terrain {
namespace fs=std::filesystem;
namespace r=aiverse::render;
namespace gfx=aiverse::gfx;
namespace st=r::strata;

struct Levels {
    int lo=-1,hi=-1;
    void add(int i) {
        if (lo<0 || lo>i) lo=i;
        if (hi<i) hi=i;
    }
    std::string label(std::string name) const {
        if (lo<0) return name+" OFF";
        name+=" "+std::to_string(lo);
        if (hi!=lo) name+="-"+std::to_string(hi);
        return name;
    }
};
struct Stats {
    Levels lod,depth,macro;
    unsigned drawn=0,nodes=0,pages=0,resident=0,requested=0;
    bool strata=false,site=false,globe=false;
    int mapLevel=-1;
    float oldWeight=0;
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
    // A cooked globe exceeds a gigabyte. Read directly into its final
    // buffer instead of growing an iterator-backed string geometrically.
    std::ifstream input(path,std::ios::binary|std::ios::ate);
    const std::streamoff n=input.tellg();
    if (n<0 || uint64_t(n)>data.max_size() || n>std::numeric_limits<std::streamsize>::max()) return false;
    data.resize(size_t(n));
    return input.seekg(0) && input.read(data.data(),std::streamsize(n)) &&
           input.peek()==EOF && !input.bad();
}

// One chart covers the entire ground footprint. Higher indices are
// nested crops with a halved span. Their metric origin never moves.
constexpr int levels=14;
inline int mapSize(int level) {return level<2?4096:level<=3?3072:2048;}
// A final synthetic facet band from the engine's terrain generator. Each
// nested field uses its own texel pitch in metres, with a second shared
// octave at double pitch. Bake before mip generation, never on a frame.
// GPU-TWIN: exempt — optional presentation-only asset import, no simulation.
inline void facets(r::Image& image,int level,bool base=false) {
    constexpr int n=1024;
    std::vector<float> h(n*n);
    for (int j=0;j<n;++j) for (int i=0;i<n;++i)
        h[j*n+i]=float(aiverse::gen::hashCoords(i,j,0,49031)>>16)*(1.f/65536);
    auto at=[&](int i,int j){return h[(i&(n-1))+n*(j&(n-1))];};
    // The metre-scale soil sheets have a large projected texel near
    // their handoff. Preserve their low bands and give the added facets
    // two samples per source interval in both axes.
    const bool soil=!base && ((level>=6 && level<=10) || level==-1);
    if (soil) {
        facets(image,level,true);
        const int half=image.width;
        const int size=2*half;
        auto src=std::move(image.rgba);
        image.rgba.resize(4*size*size);
        image.width=image.height=size;
        for (int j=0;j<size;++j) for (int i=0;i<size;++i) {
            const int a=i/2,b=j/2;
            const int u=std::clamp(a+(i%2 ? 1:-1),0,half-1);
            const int v=std::clamp(b+(j%2 ? 1:-1),0,half-1);
            for (int c=0;c<4;++c) {
                auto p=[&](int x,int y){return src[4*(x+y*half)+c];};
                image.rgba[4*(i+j*size)+c]=uint8_t((9*p(a,b)+3*p(u,b)+3*p(a,v)+p(u,v)+8)/16);
            }
        }
    }
    const int w=image.width;
    const float power=soil ? 26.f:level<9 ? 28.f:18.f;
    for (int j=0;j<w;++j) for (int i=0;i<w;++i) {
        const int u=i+w/2,v=j+w/2;
        auto* p=&image.rgba[4*(j*w+i)];
        const float dx=at(u-1,v)-at(u,v)+.45f*(at(u/2-1,v/2)-at(u/2,v/2));
        const float dy=at(u,v)-at(u,v-1)+.45f*(at(u/2,v/2)-at(u/2,v/2-1));
        p[0]=uint8_t(std::clamp(p[0]+power*dx+.5f,0.f,255.f));
        p[1]=uint8_t(std::clamp(p[1]+power*dy+.5f,0.f,255.f));
    }
}
// Remove from a tangent-space normal map what a box of (2r+1) texels
// averages, so it adds only relief finer than that window. Sliding sums
// keep it linear in the texel count.
// GPU-TWIN: exempt — one-time presentation asset import, no simulation.
inline void highPass(r::Image& image,int r) {
    const int w=image.width,h=image.height;
    // Keep only horizontal sums for rows that can still contribute.
    // Read each source row before modifying it. All window sums are exact.
    const int stride=2*r+1;
    std::vector<int> ring(size_t(stride)*w),columns(w);
    for (int c=0;c<2;++c) {
        std::fill(columns.begin(),columns.end(),0);
        for (int end=0;end<h+r;++end) {
            auto* slot=ring.data()+size_t(end%stride)*w;
            if (end>=stride) for (int i=0;i<w;++i) columns[i]-=slot[i];
            if (end<h) {
                const auto* row=image.rgba.data()+size_t(end)*w*4+c;
                int total=0;
                for (int k=0;k<w+r;++k) {
                    if (k<w) total+=row[4*k];
                    if (k>=stride) total-=row[4*(k-stride)];
                    if (k>=r) {
                        slot[k-r]=total;
                        columns[k-r]+=total;
                    }
                }
            }
            if (end<r) continue;
            const int j=end-r;
            const int ny=std::min(h,end+1)-std::max(0,j-r);
            for (int i=0;i<w;++i) {
                const int nx=std::min(w,i+1+r)-std::max(0,i-r);
                auto& v=image.rgba[4*(size_t(j)*w+i)+c];
                v=uint8_t(std::clamp(std::lround(128+v-columns[i]/double(nx*ny)),0l,255l));
            }
        }
    }
    for (size_t k=0;k<size_t(w)*h;++k) {
        const double x=image.rgba[4*k]/127.5-1,y=image.rgba[4*k+1]/127.5-1;
        image.rgba[4*k+2]=uint8_t(std::lround(127.5+127.5*std::sqrt(std::max(0.,1-x*x-y*y))));
    }
}
// One map of the region chart; `normal` selects the normal map of the pair.
inline bool loadMap(const fs::path& data,const std::string& name,int w,int h,r::Image& image) {
    std::string blob;
    if (!read(data/"v3"/name,blob) || !r::decodeImage(blob,image) || image.width!=w || image.height!=h) return false;
    image.name=name;
    image.repeat=false;
    return true;
}
inline bool regionMap(const fs::path& data,int level,bool normal,bool geometryRelief,r::Image& image,bool native=false) {
    if (!loadMap(data,"field"+std::to_string(level)+(normal ? "-normal.jpg" : "-color.jpg"),
                 mapSize(level),mapSize(level),image)) return false;
    // The uniform region mesh carries the broad relief the 48 m
    // chart normals encoded. Level 0 keeps what is finer than a
    // 13-texel (~620 m) window: STRATA draws coarse clusters at tens
    // of kilometres, so that band must come from the map there.
    if (geometryRelief && level==0 && normal) highPass(image,6);
    if (normal) facets(image,level,native);
    return true;
}
// Keep the globe at full global coverage. Overlay the same tangent
// material as the crater on its surrounding floor. The far margin
// has zero coverage, including all clamped taps outside this inset.
inline bool basinMap(const fs::path& data,bool normal,r::Image& image,bool sourceResolution=false) {
    if (!loadMap(data,normal ? "basin-normal.jpg" : "basin-color.jpg",4096,4096,image)) return false;
    if (normal) facets(image,-1,sourceResolution);
    else for (int j=0;j<4096;++j) for (int i=0;i<4096;++i) {
        const double x=i+.5-2048,z=j+.5-2048;
        const double t=1-smooth(1330,2000,std::sqrt(x*x+z*z));
        image.rgba[4*(4096*j+i)+3]=uint8_t(std::lround(255*t));
    }
    return true;
}
// Only the globe's own pair is permanent; the region lends the others.
inline bool globeMaps(r::Model& model,const fs::path& data) {
    if (model.materials.empty()) return false;
    model.images.clear();
    for (const auto* name:{"disk-color.jpg","disk-normal.jpg"})
        if (!loadMap(data,name,6144,4096,model.images.emplace_back())) return false;
    auto& mat=model.materials.front();
    mat.baseTex=0; mat.normalTex=1;
    return true;
}
inline void bindMap(r::Material& mat,int level,float gain) {
    mat.baseTex=level*2; mat.normalTex=level*2+1;
    mat.baseColor={gain,gain,gain,1};
    const float k=float(1<<level);
    mat.uvOffset={.5f,.5f};
    mat.uvScale={k,k};
}

// Both passes reference the same vertices, texel origin and lighting.
// Submit the older material with native opacity over the finer depth pass.
// The filter excludes the independent stone belt. Retain both overrides
// until renderer.render has consumed all draws.
inline void fadeMap(r::Renderer3D& renderer,r::ModelDraw d,Stats& stats,float shade,
                    std::vector<r::Material>& previous) {
    if (stats.oldWeight<=0) return;
    if (previous.empty()) previous=*d.materials;
    bindMap(previous.front(),stats.mapLevel-1,shade);
    d.materials=&previous;
    d.tint.w=stats.oldWeight;
    d.primitiveMaterialFilter=0;
    renderer.drawModel(d);
    ++stats.drawn;
    for (const auto& m:d.model->meshes)
        for (const auto& p:m.primitives) if (p.material==0) stats.triangles+=p.indexCount/3;
}
struct Grid {
    std::vector<int16_t> h;
    double centre=0;
    // Linear coordinates common to every geometry level. Both patches
    // use exactly the same material transform for any given view.
    static r::float2 chart(double x,double z) {
        return {float(x/196608.),float(z/196608.)};
    }
    static double inset(double x,double a,double b,double left,double width) {
        if (x<a) return x*left/a/width;
        if (x>b) return 1-(1-x)*(width-left-2048)/(1-b)/width;
        return (left+2048*(x-a)/(b-a))/width;
    }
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
        v.uv={float(inset(v.uv.x,260./640,308./640,1792,6144)),
              float(inset(v.uv.y,119./320,167./320,896,4096))};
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
    // The whole Moon on one latitude/longitude grid from v5/globe.i16
    // (LOLA LDEM_16: 2880 x 5760 cell centres, about 1.9 km at the equator),
    // plus a pole row at each end and a duplicated seam column. Vertices are
    // made in the moon.glb frame (planet-centred metres, u from longitude
    // -180, v from the north pole) and then pass through globe(), so maps,
    // the regional overlap and the cap beneath the crater stay unchanged.
    // GPU-TWIN: exempt — one-time presentation asset import, no simulation.
    bool globeGrid(r::Model& m,const fs::path& path) const {
        constexpr int rows=2880,cols=5760,w=cols+1,hgt=rows+2;
        std::vector<int16_t> z(size_t(rows)*cols);
        std::ifstream f(path,std::ios::binary);
        if (!f.read(reinterpret_cast<char*>(z.data()),z.size()*2) || f.peek()!=EOF) return false;
        if (m.meshes.empty() || m.meshes.front().primitives.empty()) return false;
        auto prim=m.meshes.front().primitives.front();
        double north=0,south=0;
        for (int i=0;i<cols;++i) { north+=z[i]; south+=z[size_t(rows-1)*cols+i]; }
        north=.5*north/cols; south=.5*south/cols;
        m.vertices.assign(size_t(w)*hgt,{});
        std::vector<r::float3> planet(m.vertices.size());
        auto at=[&](int i,int j)->size_t {return size_t(j)*w+size_t(i);};
        for (int j=0;j<hgt;++j) for (int i=0;i<w;++i) {
            const double phi=j==0 ? 90*degree : j==hgt-1 ? -90*degree : (90-(j-.5)/16.)*degree;
            const double lambda=(-180+(i+.5)/16.)*degree;
            const double e=j==0 ? north : j==hgt-1 ? south : .5*z[size_t(j-1)*cols+size_t(i%cols)];
            const double rr=radius+e;
            planet[at(i,j)]={float(rr*std::cos(lambda)*std::cos(phi)),float(rr*std::sin(phi)),
                             float(-rr*std::sin(lambda)*std::cos(phi))};
            auto& v=m.vertices[at(i,j)];
            v.uv={float((i+.5)/cols),float(j==0 ? 0. : j==hgt-1 ? 1. : (j-.5)/rows)};
            v.color=0xffffffffu;
        }
        m.indices.clear();
        m.indices.reserve(size_t(6)*cols*(hgt-1));
        for (int j=1;j<hgt;++j) for (int i=1;i<w;++i) {
            const unsigned k=unsigned(at(i,j));
            // The pole rows collapse to one point; skip their zero-area halves.
            if (j>1) m.indices.insert(m.indices.end(),{k-w-1,k-1,k-w});
            if (j<hgt-1) m.indices.insert(m.indices.end(),{k-w,k-1,k});
        }
        for (int j=0;j<hgt;++j) for (int i=0;i<w;++i) {
            auto& v=m.vertices[at(i,j)];
            const auto p=planet[at(i,j)];
            const r::float3 radial=r::normalize(p);
            r::float3 nrm=radial;
            if (j>0 && j<hgt-1) {
                // Central differences over +-3 cells (about 11 km). STRATA's
                // coarse clusters keep vertex normals over long triangles; a
                // one-cell baseline shades them, and LOLA track noise, in
                // streaks across the maria. The seam column wraps.
                constexpr int k=3;
                const auto a=planet[at((i+k)%cols,j)],b=planet[at((i+cols-k)%cols,j)];
                const auto c=planet[at(i,std::min(j+k,hgt-1))],d=planet[at(i,std::max(j-k,0))];
                const r::float3 du{a.x-b.x,a.y-b.y,a.z-b.z},dv{c.x-d.x,c.y-d.y,c.z-d.z};
                nrm=r::normalize(r::cross(dv,du));
                if (r::dot(nrm,radial)<0) nrm=-nrm;
            }
            const double lambda=(-180+(i+.5)/16.)*degree;
            v.pos=p; v.nrm=nrm;
            r::float3 east{float(-std::sin(lambda)),0,float(-std::cos(lambda))};
            const float along=r::dot(east,nrm);
            east=r::normalize(east-nrm*along);
            v.tangent={east.x,east.y,east.z,1};
            globe(v);
        }
        prim.firstVertex=0; prim.vertexCount=uint32_t(m.vertices.size());
        prim.firstIndex=0; prim.indexCount=uint32_t(m.indices.size());
        m.meshes.resize(1);
        m.meshes.front().primitives.assign(1,prim);
        m.meshes.front().lods.clear();
        m.meshes.front().shadowBatch={};
        m.meshes.front().materialBatches.clear();
        for (const auto& node:m.nodes) if (node.mesh>0) return false;
        return true;
    }
    static double warp(double u) {
        const double x=2*u-1;
        return x*(.015+.985*std::pow(std::abs(x),1.4));
    }
    // One uniform grid over the whole region from v4/region.i16 (2049 per
    // side across +-3 degrees). Same chart, frame and vertical terms as the
    // warped V1 grid, so materials and the landing mesh line up unchanged.
    // GPU-TWIN: exempt — one-time presentation asset import, no simulation.
    bool region(r::Model& m,const fs::path& path) const {
        constexpr int n=2049;
        std::vector<int16_t> z(size_t(n)*n);
        std::ifstream f(path,std::ios::binary);
        if (!f.read(reinterpret_cast<char*>(z.data()),z.size()*2) || f.peek()!=EOF) return false;
        if (m.meshes.empty() || m.meshes.front().primitives.empty()) return false;
        auto prim=m.meshes.front().primitives.front();
        m.vertices.assign(size_t(n)*n,{});
        m.indices.clear();
        m.indices.reserve(size_t(6)*(n-1)*(n-1));
        for (int j=0;j<n;++j) for (int i=0;i<n;++i) {
            const double u=2.*i/(n-1)-1,t=2.*j/(n-1)-1;
            place(m.vertices[size_t(j)*n+i],u,t,.5*z[size_t(j)*n+i]);
            const unsigned k=unsigned(j*n+i);
            if (i&&j) m.indices.insert(m.indices.end(),{k-n-1,k-1,k-n,k-n,k-1,k});
        }
        // Shade relief from the surface itself: central differences of the
        // placed positions, so geometry carries what the chart normals did.
        auto at=[&](int i,int j)->r::ModelVertex& {
            return m.vertices[size_t(std::clamp(j,0,n-1))*n+size_t(std::clamp(i,0,n-1))];
        };
        std::vector<r::float3> normals(m.vertices.size());
        for (int j=0;j<n;++j) for (int i=0;i<n;++i) {
            const auto a=at(i+1,j).pos,b=at(i-1,j).pos,c=at(i,j+1).pos,d=at(i,j-1).pos;
            const r::float3 du{a.x-b.x,a.y-b.y,a.z-b.z},dv{c.x-d.x,c.y-d.y,c.z-d.z};
            auto nrm=r::normalize(r::cross(dv,du));
            if (nrm.y<0) nrm={-nrm.x,-nrm.y,-nrm.z};
            normals[size_t(j)*n+i]=nrm;
        }
        for (size_t k=0;k<normals.size();++k) {
            auto& v=m.vertices[k];
            v.nrm=normals[k];
            r::float3 t{v.tangent.x,v.tangent.y,v.tangent.z};
            const float along=t.x*v.nrm.x+t.y*v.nrm.y+t.z*v.nrm.z;
            t=r::normalize(r::float3{t.x-along*v.nrm.x,t.y-along*v.nrm.y,t.z-along*v.nrm.z});
            v.tangent={t.x,t.y,t.z,v.tangent.w};
        }
        prim.firstVertex=0; prim.vertexCount=uint32_t(m.vertices.size());
        prim.firstIndex=0; prim.indexCount=uint32_t(m.indices.size());
        m.meshes.resize(1);
        m.meshes.front().primitives.assign(1,prim);
        m.meshes.front().lods.clear();
        m.meshes.front().shadowBatch={};
        m.meshes.front().materialBatches.clear();
        for (const auto& node:m.nodes) if (node.mesh>0) return false;
        return true;
    }
    void place(r::ModelVertex& v,double u,double t,double elevation) const {
        v.uv=chart(3*u*degree*radius*std::cos(lat),3*t*degree*radius);
        const auto phi=lat-3*t*degree, lambda=lon+3*u*degree;
        const double x=std::cos(lambda)*std::cos(phi),y=std::sin(phi),z=-std::sin(lambda)*std::cos(phi);
        const double rr=radius+elevation;
        auto q=local(rr*x,rr*y,rr*z);
        const double h0=rr*(std::cos(lat)*std::cos(lambda-lon)*std::cos(phi)+std::sin(lat)*y)-radius-centre;
        const double s=std::hypot(q.x,q.z);
        q.y=float(-.08+(h0+.08)*smooth(35,180,s)-2300*smooth(53500,85000,s)-350*(1-smooth(10800,13900,s)));
        v.pos=q;
        v.nrm=local(x,y,z);
        const auto a=local(-std::sin(lambda),0,-std::cos(lambda));
        v.tangent={a.x,a.y,a.z,1};
        v.color=0xffffffffu;
    }
    void regional(r::ModelVertex& v) const {
        const auto i=std::clamp(int(std::lround(512*v.uv.x)),0,512);
        const auto j=std::clamp(int(std::lround(512*v.uv.y)),0,512);
        const double u=warp(i/512.),t=warp(j/512.);
        v.uv=chart(3*u*degree*radius*std::cos(lat),3*t*degree*radius);
        const auto phi=lat-3*t*degree, lambda=lon+3*u*degree;
        const double x=std::cos(lambda)*std::cos(phi),y=std::sin(phi),z=-std::sin(lambda)*std::cos(phi);
        const double rr=radius+.5*h[j*513+i];
        auto q=local(rr*x,rr*y,rr*z);
        // Local vertical from a double-precision dot product, avoiding
        // roundoff from subtracting a million-metre translation in float.
        const double h0=rr*(std::cos(lat)*std::cos(lambda-lon)*std::cos(phi)+std::sin(lat)*y)-radius-centre;
        const double s=std::hypot(q.x,q.z);
        q.y=float(-.08+(h0+.08)*smooth(35,180,s)-2300*smooth(53500,85000,s)-350*(1-smooth(10800,13900,s)));
        v.pos=q;
        v.nrm=local(x,y,z);
        const auto a=local(-std::sin(lambda),0,-std::cos(lambda));
        v.tangent={a.x,a.y,a.z,1};
        v.color=0xffffffffu;
    }
};


struct Source {
    std::vector<r::Material> inset,centre;
    std::unique_ptr<r::Model> model;
    st::SceneStaging staging;
    st::PortableSource streaming;
    st::PortableLodHistory history;
    std::unique_ptr<r::Model> alias;
    std::vector<st::IndexDemand> demands;
    bool active=false, vertexPages=false;
    std::vector<r::Material> toned,previous;
    unsigned nodes=0;
    bool uniform=false;
    // Borrowed maps of the region, appended to the source's own images. The
    // source model itself never changes: STRATA pins its material revision.
    std::vector<r::Image> lent;
    size_t own=0;
    void lend(const r::Image* first,size_t n) {
        lent.assign(first,first+n);
        alias.reset();
        if (!active) {   // drawn without STRATA
            model->images.resize(own);
            model->images.insert(model->images.end(),lent.begin(),lent.end());
            model->markMaterialChanged();
        }
    }
    bool init(gfx::Device& dev,const fs::path& folder,Grid& land,bool regional,bool tryCached=true) {
        const std::string name=regional?"copernicus.glb":"moon.glb";
        model=r::loadModel(name,[&](const std::string& key,std::string& blob) {
            return key==name && read(folder/name,blob);
        });
        if (!model || model->vertices.size()!=(regional?263169u:205759u)) return false;
        // The uniform region grid needs mesh pages (no resident 4M-vertex
        // buffer) and the linear STRATA builder of the same engine line.
        const auto region=folder/"v4"/"region.i16";
        // The whole-Moon base grid replaces the V1 globe the same way.
        const auto base=folder/"v5"/"globe.i16";
#ifdef AIVERSE_STRATA_MESH_PAGES
        uniform=fs::exists(regional ? region : base);
#endif
        if (uniform && regional) {
            if (!land.region(*model,region)) return false;
        } else if (uniform) {
            if (!land.globeGrid(*model,base)) return false;
        } else for (auto& v:model->vertices) {
            if (regional) land.regional(v); else land.globe(v);
        }
        if (regional) model->images.clear();
        else if (!globeMaps(*model,folder)) return false;
        own=model->images.size();
        model->finalize();
        if (regional) toned=model->materials;
        else {
            inset=model->materials;
            auto& m=inset.front();
            // The globe's 27 degree inset has been remapped to a 2048
            // square. Undo that transform in the material, keeping baked
            // vertex positions, cluster hierarchy and topology intact.
            const double u=(1792+(lon/degree+33.75)*2048/27)/6144;
            const double v=(896+(23.0625-lat/degree)*2048/27)/4096;
            const double a=3*27*degree*radius*std::cos(lat)/393216.;
            const double b=2*27*degree*radius/393216.;
            m.baseTex=2; m.normalTex=3;
            m.uvScale={float(a),float(b)};
            m.uvOffset={float(.5-u*a),float(.5-v*b)};
            m.alpha=r::AlphaMode::Blend;
            m.castShadow=false;
        }
        if (const char* flag=std::getenv("AIVERSE_STRATA"); flag && std::string_view(flag)=="off") {
            model->batching.autoLod=false;
            return r::uploadModel(dev,*model);
        }
        st::prepareStrataOnlySource(*model);
        const auto cache=std::getenv("GENESIS_LUNAR_CACHE");
        const fs::path directory=cache ? fs::path(cache) : fs::path{};
        const char* pagesFlag=std::getenv("GENESIS_LUNAR_MESH_PAGES");
#ifdef AIVERSE_STRATA_MESH_PAGES
        const bool meshPages=!directory.empty() &&
            (dev.info().backend==gfx::Backend::Metal || dev.info().backend==gfx::Backend::Vulkan) &&
            !(pagesFlag && std::string_view(pagesFlag)=="off");
#else
        const bool meshPages=false; // engine pin predates mesh pages
        (void)pagesFlag;
#endif
        const size_t count=model->vertices.size();
        std::string path;
#ifdef AIVERSE_STRATA_COMPACT_PAGES
        const bool compact=!(pagesFlag && std::string_view(pagesFlag)=="raw");
        const auto codec=compact ? st::MeshPageCodec::Compact : st::MeshPageCodec::Raw;
#endif
#ifdef AIVERSE_STRATA_MESH_PAGES
        if (meshPages) {
            // The archive identity covers the hierarchy only; name the file by
            // the baked vertex bytes too, so a changed bake never reads stale
            // records from the cache.
            uint64_t bake=1469598103934665603ull;
            const auto* bytes=reinterpret_cast<const unsigned char*>(model->vertices.data());
            for (size_t i=0;i<model->vertices.size()*sizeof(r::ModelVertex);++i)
                bake=(bake^bytes[i])*1099511628211ull;
#ifdef AIVERSE_STRATA_COMPACT_PAGES
            // Compact pages: shared position/UV grid, 16-bit normals, zstd.
            // GENESIS_LUNAR_MESH_PAGES=raw keeps the 60-byte records.
            const char* kind=compact ? "#compact-" : "#mesh-";
#else
            const char* kind="#mesh-";
#endif
            path=(directory/st::DiskIndexPages::archiveFilename(
                name+kind+std::to_string(bake))).string();
        }
#endif
        const bool cached=tryCached && meshPages && uniform && fs::exists(path);
        if (!directory.empty()) {
            fs::create_directories(directory);
            st::CookIo io;
            // The pinned SceneStaging computes the source key before invoking
            // this synchronous reader. A cooked-only pass needs no geometry
            // after that point. Avoid holding the complete grid alongside
            // the encoded and decoded hierarchy. Keep metadata for draws.
            io.cookedOnly=cached;
            io.read=[directory,cached,this](const std::string& key,std::string& data) {
                if (cached) {
                    std::vector<r::ModelVertex>().swap(model->vertices);
                    std::vector<uint32_t>().swap(model->indices);
                }
                return read(directory/key,data);
            };
            io.writeDirectory=directory.string();
            staging.setCookIo(std::move(io));
        }
        staging.setAllowPreparedRootLods(true);
        // The uniform region grid is 2049 squared (25 million leaf indices);
        // the whole-Moon base is 5761 x 2882 (16.6 million vertices, 99.6
        // million indices).
        staging.setLimits({20000000,120000000});
        const bool ok=staging.stage(name,*model);
        const auto* asset=staging.find(name);
        // Mesh pages: every cluster's vertex records stream from disk with
        // its indices, so the surface keeps no resident vertex buffer. The
        // cold path retains source arrays until STRATA accepts the archive.
        // Metal and Vulkan stream, other backends upload the full geometry.
        std::shared_ptr<st::DiskIndexPages> archive;
        std::vector<r::ModelVertex> heldVertices;
        std::vector<uint32_t> heldIndices;
        if (meshPages && ok && asset) {
#ifdef AIVERSE_STRATA_MESH_PAGES
            archive=std::make_shared<st::DiskIndexPages>();
            if (!(archive->open(path,*asset,count>1000000 ? 64<<20 : 8<<20,4096) && archive->meshPages()) &&
#ifdef AIVERSE_STRATA_COMPACT_PAGES
                !(!cached && st::DiskIndexPages::writeArchive(path,*asset,nullptr,model->vertices,codec) &&
#else
                !(!cached && st::DiskIndexPages::writeArchive(path,*asset,nullptr,model->vertices) &&
#endif
                  archive->open(path,*asset,count>1000000 ? 64<<20 : 8<<20,4096) && archive->meshPages())) archive.reset();
            if (archive) {
                heldVertices.swap(model->vertices);
                heldIndices.swap(model->indices);
            }
#endif
        }
        // A stale hierarchy, missing pages or backend refusal must still
        // rebuild from the same source, including the full-geometry fallback.
        auto retry=[&] {
            shutdown(dev);
            archive.reset();
            return init(dev,folder,land,regional,false);
        };
        if (cached && !archive) return retry();
        const size_t streamedVertices=cached ? count : heldVertices.size();
        if (!r::uploadModel(dev,*model)) return false;
        if (!ok || !asset) {
            std::fprintf(stderr,"Lunar STRATA import unavailable, original draw retained.\n");
            return true;
        }
        if (!archive && !directory.empty()) {
            archive=std::make_shared<st::DiskIndexPages>();
            const auto path=(directory/st::DiskIndexPages::archiveFilename(name)).string();
            if (!archive->open(path,*asset) &&
                !(st::DiskIndexPages::writeArchive(path,*asset) && archive->open(path,*asset))) return false;
        }
        std::string error;
        streaming.setMergeAdjacentClusters(true);
        streaming.setDebugCaptureEnabled(true);
        const auto total=staging.stats().indexBytes;
        nodes=unsigned(staging.stats().clusterNodes);
        // A uniform region keeps ~226 MB of hierarchy indices on disk; give its
        // resident frontier room for a full screen of fine clusters.
        const auto indexBudget=std::min<uint64_t>(total,streamedVertices>1000000 ? 48<<20 : 10<<20);
        // Vertex records are about three times the bytes of their indices;
        // scale the arena and the per-update upload cap to match.
#ifdef AIVERSE_STRATA_MESH_PAGES
        if (streamedVertices) streaming.setVertexStreaming(size_t(std::min<uint64_t>(indexBudget*4,256ull<<20)));
#endif
        active=streaming.stage(dev,*model,*asset,&error,indexBudget,true,
                               !streamedVertices ? 1<<20 : streamedVertices>1000000 ? 16<<20 : 4<<20,archive);
        if (!active && cached) return retry();
        if (!active && !heldVertices.empty()) {
            // Refused: restore and upload the full source geometry.
            std::fprintf(stderr,"Lunar %s mesh pages refused (%s), full geometry uploaded.\n",
                         name.c_str(),error.c_str());
            model->vertices.swap(heldVertices);
            model->indices.swap(heldIndices);
            r::releaseModel(dev,*model);
            if (!r::uploadModel(dev,*model)) return false;
            return true;
        }
        if (active && archive) staging.discardArchivedCpuIndices(name);
#ifdef AIVERSE_STRATA_MESH_PAGES
        vertexPages=active && streaming.vertexStreaming();
#endif
        std::printf("Lunar %s STRATA %u clusters %llu index bytes %s%s\n",name.c_str(),nodes,
                    (unsigned long long)total,active?"streamed":"fallback",
                    vertexPages?" with vertex pages":"");
        return true;
    }
    // Keep an ordinary vertex buffer and the fallback draw. Only the
    // selected hierarchy indices use a root-pinned streaming arena.
    bool bounded(gfx::Device& dev,r::Model& mesh,const std::string& key,size_t budget) {
        const auto* flag=std::getenv("AIVERSE_STRATA");
        auto upload=[&]{return shared::Library::get().upload(dev,mesh);};
        if (flag && std::string_view(flag)=="off") return upload();
        const auto* cache=std::getenv("GENESIS_LUNAR_CACHE");
        if (!cache || !*cache) return upload();
        const auto directory=fs::path(cache)/"bounded";
        const auto path=(directory/st::DiskIndexPages::archiveFilename(key)).string();
        const auto* prepare=std::getenv("GENESIS_LUNAR_COOK");
        const bool cook=prepare && std::string_view(prepare)=="1";
        // Never block a normal first visit on hierarchy construction.
        if (!cook && !fs::exists(path))
            return upload();
        st::prepareStrataOnlySource(mesh);
        st::CookIo io;
        io.cookedOnly=!cook;
        io.read=[directory](const std::string& file,std::string& data) {return read(directory/file,data);};
        if (cook) {
            fs::create_directories(directory);
            io.writeDirectory=directory.string();
        }
        staging.setCookIo(std::move(io));
        staging.setAllowPreparedRootLods(true);
        const bool ok=staging.stage(key,mesh);
        const auto* asset=staging.find(key);
        if (!upload()) return false;
        if (!ok || !asset) {
            std::fprintf(stderr,"Lunar STRATA indexed fallback %s (%zu warnings)\n",key.c_str(),staging.warnings().size());
            for (const auto& warning:staging.warnings()) std::fprintf(stderr,"%s\n",warning.c_str());
            return true;
        }
        auto archive=std::make_shared<st::DiskIndexPages>();
        auto open=[&]{return archive->open(path,*asset,1<<20,512);};
        if (!open() && !(cook && st::DiskIndexPages::writeArchive(path,*asset) && open())) {
            staging.clear();
            std::fprintf(stderr,"Lunar STRATA page archive unavailable for %s, using indexed draw.\n",key.c_str());
            return true;
        }
        streaming.setMergeAdjacentClusters(true);
        streaming.setDebugCaptureEnabled(true);
        std::string error;
        nodes=unsigned(staging.stats().clusterNodes);
        const auto cap=std::min<uint64_t>(budget,staging.stats().indexBytes);
        active=streaming.stage(dev,mesh,*asset,&error,cap,true,512<<10,archive);
        staging.releaseMeshUploadData();
        if (active && archive) staging.discardArchivedCpuIndices(key);
        std::printf("Lunar STRATA %s nodes=%u budget=%llu active=%d disk=%d %s\n",key.c_str(),
                    nodes,(unsigned long long)cap,int(active),int(bool(archive)),error.c_str());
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
        if (!lent.empty()) {
            next->images.resize(own);
            next->images.insert(next->images.end(),lent.begin(),lent.end());
        }
        alias=std::move(next);
        // Only a successful preparation publishes a new frontier.
        const auto levels=st::summarizeSelectionDepth(*streaming.debugAsset(),streaming.debugSelection());
        if (levels.clusters) {
            stats.depth.add(levels.minDepth);
            stats.depth.add(levels.maxDepth);
        }
        stats.nodes+=unsigned(streaming.stats().selectedClusters-from);
        stats.pages+=nodes;
        stats.requested+=unsigned(demands.size());
        const auto& d=*streaming.residencyStats();
        stats.resident+=d.residentNodes;
        stats.uploadedBytes+=d.uploadedBytes;
        stats.diskBytes+=d.diskBytesRead;
    }
    void draw(r::Renderer3D& renderer,const r::mat4& world,Stats& stats,float shade=1) {
        r::ModelDraw draw;
        if (!toned.empty()) {
            bindMap(toned.front(),stats.mapLevel,shade);
            draw.materials=&toned;
        }
        draw.model=alias?alias.get():model.get();
        draw.world=world;
        for (const auto& m:draw.model->meshes)
            for (const auto& p:m.primitives) stats.triangles+=p.indexCount/3;
        renderer.drawModel(draw);
        if (!centre.empty()) {
            draw.materials=&centre;
            draw.tint.w=.985f;
            renderer.drawModel(draw);
            ++stats.drawn;
            for (const auto& m:draw.model->meshes)
                for (const auto& p:m.primitives) stats.triangles+=p.indexCount/3;
        }
        if (!inset.empty() && !lent.empty()) {
            draw.materials=&inset;
            draw.tint.w=.985f;
            renderer.drawModel(draw);
            ++stats.drawn;
            for (const auto& m:draw.model->meshes)
                for (const auto& p:m.primitives) stats.triangles+=p.indexCount/3;
        }
        if (!toned.empty()) fadeMap(renderer,draw,stats,shade,previous);
        ++stats.drawn;
        stats.strata=stats.strata || bool(alias);
    }
    void shutdown(gfx::Device& dev) {
        alias.reset();
        lent.clear();
        streaming.shutdown(dev);
        active=vertexPages=false; history={}; nodes=0;
        centre.clear(); inset.clear(); toned.clear(); previous.clear(); own=0;
        if (model) r::releaseModel(dev,*model);
        model.reset();
        staging.clear();
    }
};

// The intermediate height chart samples the same SLDEM measurements.
// Below the measurement scale, deterministic AIVERSE GEN roughness and
// dust are artist assumptions. Keep the 32 m rock bed clear of this mesh.
struct Landing {
    std::unique_ptr<Source> cut;
    std::unique_ptr<r::Model> model;
    std::vector<r::Material> toned,previous;
    static float noise(double x,double z,double pitch,unsigned seed) {
        return float(aiverse::gen::gradNoise2(int64_t(x*65536/pitch)+31717,
                                             int64_t(z*65536/pitch)-1653,seed))/65536.f;
    }
    // GPU-TWIN: exempt — one-time presentation asset import, no simulation.
    // CPU only, on a worker thread; attach() then uploads it.
    bool build(const Grid& land,const r::Material& surface,const fs::path& data,bool compact=false) {
        constexpr int sourceWidth=1025;
        std::vector<int16_t> h(sourceWidth*sourceWidth);
        std::ifstream dem(data/"v3"/"summit.i16",std::ios::binary);
        if (!dem.read(reinterpret_cast<char*>(h.data()),h.size()*2) || dem.peek()!=EOF) return false;
        for (auto v:h) if (v>6000 || v < -8500) return false;
        // Preserve the full central chart and the original height samples
        // through 2.6 km. Only thin the distant skirt of the summit mesh.
        std::vector<int> sourceIndex;
        std::vector<double> axis;
        for (int i=0;i<sourceWidth;++i) {
            const int j=std::abs(i-512);
            if (compact && ((j>192 && j%2) || (j>320 && j%4))) continue;
            const auto x=.15*std::expm1(std::min(128,j)*.051)+39*std::max(j-128,0);
            axis.push_back(i<512 ? -x : x);
            sourceIndex.push_back(i);
        }
        const int w=int(axis.size());
        model=std::make_unique<r::Model>();
        auto& m=*model;
        m.path="genesis/lunar/landing";
        m.batching.autoLod=false;
        m.images.resize(2*levels);   // lent by the region, which outlives this mesh
        m.materials.push_back(surface);
        m.vertices.resize(w*w);
        m.indices.reserve(6*(w-1)*(w-1));
        auto at=[&](int i,int j)->r::ModelVertex& {return m.vertices[size_t(j*w+i)];};
        for (int j=0;j<w;++j) for (int i=0;i<w;++i) {
            const double x=axis[i],z=axis[j],s=std::hypot(x,z);
            const double source=.5*h[sourceIndex[j]*sourceWidth+sourceIndex[i]]-land.centre-s*s/(2*radius);
            const double pitch=std::min(39.,std::max(.4,.051*std::max(std::abs(x),std::abs(z))));
            double rough=0;
            for (int f=0;f<10;++f) {
                const double scale=128*std::pow(.47,f);
                const double weight=smooth(pitch,3*pitch,scale);
                if (weight<=0) break;
                auto p=noise(x,z,scale,850+f);
                rough+=.027*scale*weight*p;
            }
            const double fade=smooth(15,140,s);
            const double contact=smooth(12.8,15.6,s);
            const double y=-.08+.068*contact+source*smooth(35,270,s)+rough*fade-400*smooth(13300,14900,s);
            auto& v=at(i,j);
            v.pos={float(x),float(y),float(z)};
            v.uv=Grid::chart(x,z);
            v.color=0xffffffffu;
        }
        for (int j=0;j<w;++j) for (int i=0;i<w;++i) {
            const auto a=at(std::max(i-1,0),j).pos,b=at(std::min(i+1,w-1),j).pos;
            const auto c=at(i,std::max(j-1,0)).pos,d=at(i,std::min(j+1,w-1)).pos;
            const float dx=(b.y-a.y)/(b.x-a.x),dz=(d.y-c.y)/(d.z-c.z);
            auto& v=at(i,j);
            v.nrm=r::normalize(r::float3{-dx,1,-dz});
            const auto x=axis[i],z=axis[j];
            const auto sphere=r::normalize(r::float3{float(x/radius),1,float(z/radius)});
            v.nrm=r::normalize(r::lerp(v.nrm,sphere,float(smooth(20,250,std::hypot(x,z)))));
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
        std::printf("Landing belt: %zu rocks, %zu vertices.\n",count,m.vertices.size());
        m.nodes.emplace_back().mesh=0;
        m.finalize();
        toned=m.materials;
        return true;
    }
    bool attach(gfx::Device& dev,const std::vector<r::Image>& charts,bool compact=false) {
        std::copy_n(charts.begin(),2*levels,model->images.begin());
        if (compact) {
            cut=std::make_unique<Source>();
            return cut->bounded(dev,*model,"summit",20u<<20);
        }
        return shared::Library::get().upload(dev,*model);
    }
    void draw(r::Renderer3D& renderer,const r::mat4& world,Stats& stats,float shade,
              const std::vector<st::PortablePassView>& passes) {
        r::ModelDraw d;
        bindMap(toned.front(),stats.mapLevel,shade);
        d.materials=&toned;
        d.model=model.get(); d.world=world;
        if (cut) {
            cut->select(world,passes,stats);
            if (cut->alias) {
                // Region replaces borrowed charts as distance changes.
                std::copy_n(model->images.begin(),2*levels,cut->alias->images.begin());
                d.model=cut->alias.get();
                stats.strata=true;
            }
        }
        renderer.drawModel(d);
        fadeMap(renderer,d,stats,shade,previous);
        ++stats.drawn;
        for (const auto& mesh:d.model->meshes) for (const auto& p:mesh.primitives) stats.triangles+=p.indexCount/3;
    }
    void shutdown(gfx::Device& dev){
        if (cut) cut->shutdown(dev);
        cut.reset();
        if (model) r::releaseModel(dev,*model);
        model.reset();
    }
};

// The maps and the landing mesh of Copernicus: more than 1.5 GB of textures
// that only a view of that region needs. They load on worker threads, a few
// decoded images at a time, and go away a few frames after the last draw.
class Region {
public:
    enum State { Away,Loading,Ready,Broken };
    static constexpr size_t maps=2*levels+2;   // charts, then the globe's inset pair
    void configure(const fs::path& folder,const Grid& land,const r::Material& material,bool relief,bool budgeted=false) {
        data=folder; centre.centre=land.centre; surface=material; geometryRelief=relief;
        limited=budgeted;
        if (limited) {
            proxy.materials={surface};
            proxy.images.resize(2*levels);
            for (auto& i:proxy.images) i.borrowedTexture=true;
        }
    }
    r::Model* groundMaps() { return limited ? &proxy : mesh.model.get(); }

    // Only the two charts participating in the octave blend are sampled.
    // The local patch borrows fixed indices from a small proxy even before
    // the summit mesh is needed. Retire handles after the last GPU reader.
    bool focus(gfx::Device& dev,int level,bool basin,bool landing,bool native,bool distant) {
        if (!limited) return true;
        if (now!=Ready || level>=levels) return false;
        const auto previousUse=lastUse;
        lastUse=dev.gpuSubmissionFence();
        if (activeLevel==level && compactNormals==native && distantBasin==distant && inset==basin && landing==bool(mesh.model)) return true;
        Retired old{};
        old.fence=previousUse;
        for (size_t k=0;k<maps;++k) {
            const bool field=k<2*levels;
            const int index=int(k/2);
            const bool need=field ? (level>=0 && (index==level || index==level-1)) : basin;
            auto& image=charts[k];
            const bool resize=field ? (native!=compactNormals && (index<2 || (k%2 && index>=6 && index<=10)))
                                    : (level<0)!=(activeLevel<0) || distant!=distantBasin || native!=compactNormals;
            if ((!need || resize) && image.tex.valid()) {
                old.charts.push_back(std::move(image));
                image={};
            }
        }
        if (!landing && mesh.model) {
            old.mesh=std::move(mesh);
            mesh={};
        }
        if (!old.charts.empty() || old.mesh.model) {
            if (old.fence && old.fence<=dev.gpuCompletedFence()) old.release(dev);
            else retired.push_back(std::move(old));
        }
        for (size_t k=0;k<maps;++k) {
            const bool field=k<2*levels;
            const int index=int(k/2);
            const bool need=field ? (level>=0 && (index==level || index==level-1)) : basin;
            auto& image=charts[k];
            if (need && !image.tex.valid()) {
                const bool normal=k%2!=0;
                const auto source=data/"v3"/((field ? "field"+std::to_string(index) : std::string("basin"))+
                                               (normal ? "-normal.jpg" : "-color.jpg"));
                const bool doubled=normal && !native && index>=6 && index<=10;
                const int authored=field ? mapSize(index)*(doubled ? 2 : 1) : level<0 || distant ? 1024 : 4096;
                const int side=native && authored==4096 ? 2048 : authored;
                auto load=[&] {
                    if (field) {
                        if (!regionMap(data,index,normal,geometryRelief,image,native)) return false;
                    } else if (!basinMap(data,normal,image,true)) return false;
                    // Sample the authored mip chain at orbital scale.
                    while (image.width>side) {
                        image.rgba=r::bc_encode::nextMip(image.rgba,image.width,image.height,!normal,normal);
                        image.width/=2;
                        image.height/=2;
                    }
                    return true;
                };
                if (!cachedChart(dev,image,source,side,normal,!field,geometryRelief,load)) {
                    stop(dev);
                    return false;
                }
            }
            if (field) {
                proxy.images[k]=image;
                proxy.images[k].borrowedTexture=true;
            }
        }
        if (landing && !mesh.model) {
            if (!mesh.build(centre,surface,data,true) || !mesh.attach(dev,proxy.images,true)) {
                stop(dev);
                return false;
            }
        } else if (landing) {
            std::copy_n(proxy.images.begin(),2*levels,mesh.model->images.begin());
            if (!mesh.cut || !mesh.cut->active) mesh.model->markMaterialChanged();
        }
        compactNormals=native;
        distantBasin=distant;
        activeLevel=level;
        inset=basin;
        return true;
    }
    State state() const { return now; }
    const std::vector<r::Image>& images() const { return charts; }
    Landing& landing() { return mesh; }
    void begin() {
        if (now!=Away) return;
        now=Loading;
        charts.assign(maps,{});
        if (limited) {
            activeLevel=-2;
            now=Ready;
            return;
        }
        next=0;
        ground=std::async(std::launch::async,[this] {
            auto made=std::make_unique<Landing>();
            if (!made->build(centre,surface,data)) made.reset();
            return made;
        });
    }
    // Upload at most one finished image per frame, or everything with `wait`.
    void advance(gfx::Device& dev,bool wait) {
        for (auto it=retired.begin();it!=retired.end();)
            if (it->fence ? it->fence<=dev.gpuCompletedFence() : ++it->age>6) { it->release(dev); it=retired.erase(it); } else ++it;
        if (now!=Loading) return;
        do {
            while (next<maps && jobs.size()<6) {
                const size_t k=next++;
                jobs.push_back({k,std::async(std::launch::async,[this,k] {
                    r::Image image;
                    const bool ok=k<2*levels ? regionMap(data,int(k/2),k%2,geometryRelief,image)
                                             : basinMap(data,k%2,image);
                    if (!ok) image={};
                    return image;
                })});
            }
            if (!jobs.empty()) {
                if (!wait && !done(jobs.front().image)) return;
                auto image=jobs.front().image.get();
                const size_t k=jobs.front().index;
                jobs.pop_front();
                if (image.rgba.empty() || !r::uploadStandaloneImage(dev,image)) return stop(dev);
                std::vector<uint8_t>{}.swap(image.rgba);
                charts[k]=std::move(image);
            } else {
                if (!wait && !done(ground)) return;
                auto made=ground.get();
                if (!made) return stop(dev);
                auto lent=charts;
                for (auto& image:lent) image.borrowedTexture=true;
                mesh=std::move(*made);
                if (!mesh.attach(dev,lent)) return stop(dev);
                now=Ready;
            }
        } while (wait && now==Loading);
    }
    void unload() {
        settle();
        retired.push_back({std::move(charts),std::move(mesh),0});
        charts.clear();
        for (auto& image:proxy.images) { image={}; image.borrowedTexture=true; }
        mesh={};
        now=Away;
    }
    void shutdown(gfx::Device& dev) {
        unload();
        for (auto& r:retired) r.release(dev);
        retired.clear();
    }
private:
    struct Job { size_t index; std::future<r::Image> image; };
    struct Retired {
        std::vector<r::Image> charts;
        Landing mesh;
        int age;
        uint64_t fence=0;
        void release(gfx::Device& dev) {
            mesh.shutdown(dev);
            for (auto& image:charts) if (image.tex.valid()) dev.destroyTexture(image.tex);
        }
    };
    template<class T> static bool done(const std::future<T>& f) {
        return f.wait_for(std::chrono::seconds(0))==std::future_status::ready;
    }
    void settle() {
        for (auto& job:jobs) job.image.wait();
        jobs.clear();
        if (ground.valid()) ground.get();
    }
    void stop(gfx::Device& dev) {
        std::fprintf(stderr,"Lunar Copernicus maps unavailable.\n");
        shutdown(dev);
        now=Broken;
    }
    fs::path data;
    Grid centre;
    r::Material surface;
    bool limited=false,inset=false,compactNormals=false,distantBasin=false;
    uint64_t lastUse=0;
    int activeLevel=-2;
    r::Model proxy;
    bool geometryRelief=false;
    State now=Away;
    std::vector<r::Image> charts;
    Landing mesh;
    size_t next=0;
    std::deque<Job> jobs;
    std::future<std::unique_ptr<Landing>> ground;
    std::vector<Retired> retired;
};
#include "OrbitGrid.inl"
} // namespace detail

class WorldSurface {
    detail::OrbitGrid orbit;
    bool showGlobe=false,showCrater=false,showLanding=false;
    detail::Source sphere,crater;
    detail::Grid grid;
    detail::Region region;
    double separation=0;   // of the site from Copernicus, radians
    Stats current{};
    double footprint=0,required=0,anchorCentre=0;
    // Anchor-to-view transform: identity at Copernicus, a site frame elsewhere.
    r::mat4 frame{};
    bool elsewhere=false;
    gfx::Device* device=nullptr;
    std::vector<st::PortablePassView> passes;
public:
    bool init(gfx::Device& dev,const fs::path& folder) {
        device=&dev;
        const char* audit=std::getenv("GENESIS_LUNAR_AUDIT");
        orbit.enabled=!(audit && std::string_view(audit)=="1") &&
                      fs::exists(folder/"v5"/"globe.i16") && fs::exists(folder/"v4"/"region.i16");
        orbit.data=folder;
        if (!grid.load(folder/"landing.i16")) return false;
        if (!budgeted() && (!sphere.init(dev,folder,grid,false) || !crater.init(dev,folder,grid,true))) {
            shutdown(dev);
            return false;
        }
        region.configure(folder,grid,budgeted() ? detail::OrbitGrid::surface() : crater.model->materials.front(),
                         budgeted() || crater.uniform,budgeted());
        anchorCentre=grid.centre;
        std::vector<int16_t>().swap(grid.h);
        return true;
    }
    bool budgeted() const { return orbit.enabled; }
    r::Model* ground() { return region.groundMaps(); }
    // Whether any of the region can be in view from a camera within `d`
    // metres of the site: the inset reaches 6.4 degrees from Copernicus and
    // 5 km relief shows 4.3 degrees beyond the smooth horizon.
    bool inView(double d) const {
        if (!elsewhere) return true;
        return separation<10.7*detail::degree+std::acos(detail::radius/(detail::radius+d))+d/detail::radius;
    }
    // Keep the region's textures only while it can be seen, with a margin
    // ahead of the camera and a wider one behind. False: needed but missing.
    bool stream(double d,bool wait) {
        using detail::Region;
        if (budgeted()) {
            region.begin();
            region.advance(*device,true);
            return region.state()==Region::Ready;
        }
        const bool held=region.state()==Region::Ready || region.state()==Region::Loading;
        const bool want=inView((held ? 2.2 : 1.6)*d);
        if (want) region.begin();
        else if (region.state()==Region::Ready) {
            crater.lend(nullptr,0);
            sphere.lend(nullptr,0);
            region.unload();
            std::puts("Lunar Copernicus maps: released");
        }
        const bool before=region.state()==Region::Ready;
        region.advance(*device,wait);
        if (!before && region.state()==Region::Ready) {
            auto lent=region.images();
            for (auto& image:lent) image.borrowedTexture=true;
            crater.lend(lent.data(),2*detail::levels);
            sphere.lend(lent.data()+2*detail::levels,2);
            std::puts("Lunar Copernicus maps: resident");
        }
        return !want || !wait || region.state()==Region::Ready;
    }
    double centre() const { return anchorCentre; }
    static double anchorLatitude() { return detail::lat; }
    static double anchorLongitude() { return detail::lon; }
    static double fromAnchor(double lat,double lon) {
        return std::acos(std::clamp(std::sin(lat)*std::sin(detail::lat)+
                                    std::cos(lat)*std::cos(detail::lat)*std::cos(lon-detail::lon),-1.,1.));
    }
    void setFrame(const r::mat4& m,bool site,double angle=0,double latitude=detail::lat,double longitude=detail::lon) {
        frame=m; elsewhere=site; separation=angle;
        if (latitude!=orbit.latitude || longitude!=orbit.longitude) orbit.relocate=true;
        orbit.latitude=latitude;
        orbit.longitude=longitude;
    }
    static float gain(double d) {
        return float(.17+.83*detail::smooth(0,1,std::log(d/950)/std::log(22000./950)));
    }
    static double units(double d) {return d<=200 ? 1 : 200/d;}
    bool setCamera(const r::Camera3D& camera,int w,int h,double d,bool horizon) {
        const bool depth=device->info().clipDepthZeroToOne;
        passes={{camera.proj(float(w)/h,depth)*camera.view(),w,h,depth,.9f}};
        current={};
        const double half=std::tan(camera.fovY*.5);
        const double sp=std::sin(camera.pitch),cp=std::cos(camera.pitch);
        const double v=half/std::max(.08,sp-half*cp);
        const double u=v*sp*w/h;
        const double a=std::abs(std::cos(camera.yaw)),b=std::abs(std::sin(camera.yaw));
        footprint=std::max(1.7,2.065*std::max(a*u+b*v,a*v+b*u));
        required=std::max({footprint,2.065*(a*u+b*v+std::abs(camera.target.x/camera.distance)),
                           2.065*(a*v+b*u+std::abs(camera.target.z/camera.distance))});
        if (!budgeted()) return true;
        // The landing rings reach 64 km. Leave room for their buried rim
        // and for relief in the view footprint, including eastward offsets.
        // The crater DEM reaches 89 km. For a footprint within 48 km
        // the nearer region covers the globe, including foreshortening.
        showGlobe=elsewhere ? d>6000 || required*d>40000 : d*required>98304;
        const bool seen=inView(1.6*d) && (!elsewhere || showGlobe);
        showCrater=seen && d>2200 && d<=1000000;
        // A ground-level camera can still see beyond the local patch.
        showLanding=!elsewhere && (d>4 || horizon) && d<110000;
        const bool basin=seen && showGlobe;
        const int level=showCrater || (showLanding && d<=2200)
            ? std::clamp(int(std::floor(std::log2(196608./(d*required)))),0,detail::levels-1) : -1;
        if (sphere.model && (!showGlobe || orbit.relocate)) sphere.shutdown(*device);
        orbit.relocate=false;
        if (crater.model && !showCrater) crater.shutdown(*device);
        // At up to 1024 output pixels keep the authored 2048-pixel soil
        // normals. Larger views also get the synthetic half-texel octave.
        // Outside Copernicus, its inset subtends only a small orbital arc.
        if (!region.focus(*device,level,basin,showLanding,w<=1024,elsewhere && separation>.5 && d>400000)) return false;
        current.mapLevel=level;
        const auto& images=region.images();
        auto lend=[&](detail::Source& src,size_t offset,size_t n) {
            if (src.lent.size()==n && std::equal(src.lent.begin(),src.lent.end(),images.begin()+offset,
                    [](const auto& a,const auto& b){return a.tex==b.tex;})) return;
            std::vector<r::Image> borrowed(images.begin()+offset,images.begin()+offset+n);
            for (auto& item:borrowed) item.borrowedTexture=true;
            src.lend(n ? borrowed.data() : images.data(),n);
        };
        if (showGlobe) {
            if (!orbit.ensure(*device,sphere,grid,true)) return false;
            lend(sphere,2*detail::levels,basin ? 2 : 0);
        }
        if (showCrater) {
            if (!orbit.ensure(*device,crater,grid,false)) return false;
            lend(crater,0,2*detail::levels);
        }
        return true;
    }
    void draw(r::Renderer3D& renderer,double d,uint64_t /*entity*/) {
        const float u=float(units(d));
        const auto world=r::mat4::scale({u,u,u})*frame;
        current.strata=false;
        // Cross-fade nested maps over the whole octave. Directly after a
        // switch the coarser map covers the finer one; its weight reaches
        // zero exactly where the next map takes over. Each pixel therefore
        // changes continuously with distance, at any zoom speed.
        const double level=std::log2(196608./(d*required));
        const bool regional=region.state()==detail::Region::Ready;
        if (!budgeted() && regional && (!elsewhere || d>2200))
            current.mapLevel=std::clamp(int(std::floor(level)),0,detail::levels-1);
        if (current.mapLevel>0 && level-current.mapLevel<1) {
            current.oldWeight=float(std::min(.985,1-detail::smooth(0,1,level-current.mapLevel)));
            if (current.oldWeight>0) current.lod.add(current.mapLevel-1);
            else current.oldWeight=0;
        }
        const bool global=budgeted() ? showGlobe : d>22000 || elsewhere;
        // A mesh-page globe has no resident geometry to fall back on, so it
        // keeps selecting clusters for as long as it is drawn.
        if (budgeted() ? global : (d>420000 || (global && sphere.vertexPages))) sphere.select(world,passes,current);
        else sphere.alias.reset();
        if (budgeted() ? showCrater : regional && d>2200) crater.select(world,passes,current);
        if (global) {
            sphere.draw(renderer,world,current);
            current.globe=true;
            current.lod.add(0);
        }
        if (current.mapLevel>=0) current.lod.add(current.mapLevel);
        // Adapt the common map gain to the linear albedo of the grains
        // as a function of distance, never as a spotlight under the camera.
        const float k=gain(d);
        if (budgeted() ? showCrater : regional && d>2200) crater.draw(renderer,world,current,k);
        if (region.landing().model && (budgeted() ? showLanding : regional && d<1000000 && (!elsewhere || d>2200)))
            region.landing().draw(renderer,world,current,k,passes);
    }
    Stats& submitted() {return current;}
    const auto& cameraPasses() const {return passes;}
    const Stats& stats() const { return current; }
    void shutdown(gfx::Device& dev) {region.shutdown(dev);crater.shutdown(dev); sphere.shutdown(dev);}
};
} // namespace lunar::terrain
