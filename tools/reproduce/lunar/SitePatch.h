// GPU-TWIN: exempt — one-time cosmetic mesh authoring. MACRO shading runs in Renderer3D.
//
// Real ground around a landing site. The whole-Moon base grid is 1.9 km per
// cell, so at a site it is one flat facet. This patch replaces it within
// 14 m of the landing with a 4.4 cm relief grid in site metres (east, up,
// south) that carries the same MACRO sand and breccia stones as the
// Copernicus close-up, and that the mapped paths are pressed into:
// astronaut boots as oval prints with a tread, wheel tracks as twin ruts with
// raised shoulders and the chevron pattern of the tyre. The globe beneath is
// lowered by `sink` so that the patch always covers it; towards the rim the
// patch dives below the globe, so no step shows.
#pragma once
#include "Regolith.h"
#include "LunarGravel.h"
#include "Terrain.h"
#include "Sites.h"

#include <cmath>
#include <chrono>
#include <functional>
#include <future>
#include <memory>

namespace lunar::site {
namespace r = aiverse::render;
namespace tw = aiverse::terraweave;
using regolith::Patch;

class SitePatch {
public:
    // The coarse patch covers 14 m at 4.4 cm; the fine one covers 6 m at 1 cm
    // around the landing, where the boot prints and ruts are, and the coarse
    // patch leaves a hole under it.
    static constexpr float fineHalf=6.f;
    int side=641;
    float half=sites::Sites::patchHalf;
    bool fine=false;
    float holeHalf=0;
    void configureFine() { fine=true; half=fineHalf; side=1201; holeHalf=0; }
    void configureCoarse() { fine=false; half=sites::Sites::patchHalf; side=641; holeHalf=fineHalf-.12f; }
    // The base grid is within 0.3 m of the exact facet; the globe is drawn
    // this much lower than the exact plane at the landing.
    static constexpr float sink=24.f;

    // Centre of the patch in site metres: the patch follows the camera, so
    // heights, stones, noise and MACRO uv all come from world coordinates and
    // only the vertex positions are local. The centre is snapped to a multiple
    // of 1.75 m, a whole number of cells for both patches, so a recentred
    // patch carries the same lattice and nothing swims.
    static constexpr float snap=1.75f;
    static constexpr float lattice=.5f,lift=.11f;   // inner ring step; the patch floats this far above it
    float ox=0,oz=0;
    bool withRings=false;
    // The permanent landing occupies exactly [-14,14]^2. Both lattice
    // pitches divide 14 and snap, so no triangle crosses this boundary.
    bool mobile=false;
    size_t stoneCount=0,meshBytes=0;
    size_t impressions() const { return std::count_if(occupied.begin(),occupied.end(),[](auto n){return n!=0;}); }
    static float siteExtent(float x,float z) { return std::max(std::abs(x),std::abs(z)); }
    static bool reserved(float x,float z) { return siteExtent(x,z)<sites::Sites::patchHalf; }
    static float snapTo(float v) { return std::round(v/snap)*snap; }
    bool build(const std::vector<sites::Carve>& carves,uint32_t seed,std::function<float(float,float)> base,float cx=0,float cz=0) {
        shutdownCpu();
        location=seed;
        baseHeight=std::move(base);
        ox=snapTo(cx);
        oz=snapTo(cz);
        carved=carves;
        for (auto& c:carved) for (auto& p:c.points) { p[0]-=ox; p[1]-=oz; }
        printed.clear();
        cell=2*half/float(side-1);
        heights.assign(size_t(side)*side,0.f);
        occupied.assign(size_t(64)*64,0);
        // The ring around the patch is a 0.5 m lattice of terrain(). Sample that
        // same lattice once and interpolate it: the patch then lies on the ring's
        // own surface, and the crater octaves are not paid for per vertex.
        const float g0x=std::floor((ox-half)/lattice)-2,g0z=std::floor((oz-half)/lattice)-2;
        const int gn=int(std::ceil(2*half/lattice))+6;
        std::vector<float> grid(size_t(gn)*gn);
        for (int j=0;j<gn;++j) for (int i=0;i<gn;++i) grid[size_t(j)*gn+i]=terrain((g0x+i)*lattice,(g0z+j)*lattice,lattice,seed+4);
        auto cubic=[](float a,float b,float c,float d,float t) {
            return b+.5f*t*(c-a+t*(2*a-5*b+4*c-d+t*(3*(b-c)+d-a)));
        };
        for (int j=0;j<side;++j) for (int i=0;i<side;++i) {
            const float u=(coord(i)+ox)/lattice-g0x,v=(coord(j)+oz)/lattice-g0z;
            const int a=int(u),b=int(v);
            float row[4];
            for (int k=0;k<4;++k) {
                const float* q=&grid[size_t(b-1+k)*gn+a-1];
                row[k]=cubic(q[0],q[1],q[2],q[3],u-a);
            }
            heights[size_t(j)*side+i]=cubic(row[0],row[1],row[2],row[3],v-b)+ground(coord(i),coord(j),seed);
        }
        rest=heights;
        for (const auto& c:carved) press(c);
        model=std::make_unique<r::Model>();
        model->path="genesis/lunar/site";
        model->batching.autoLod=false;
        model->meshes.emplace_back();
        addFines(*model,"Lunar fines");
        Patch rocks;
        rocks.detailRadius=half;
        rocks.detailLarge=.22f;
        rocks.detailMid=.07f;
        rocks.contactDarkening=false;
        scatter(rocks,seed);
        auto gridIndex=mesh(*model,seed,rocks);
        std::vector<float>().swap(rest);
        stoneCount=rocks.stones.size();
        if (stoneCount) rocks.rockField(*model,[&](float x,float z){return double(height(x,z));},true);
        for (const auto& f:rocks.stones) {   // short-range contact darkening
            const float reach=f.diameter*1.5f;
            each(f.x,f.z,f.x,f.z,reach,[&](int i,int j,float px,float pz) {
                const float u=(px-f.x)/f.diameter,v=(pz-f.z)/f.diameter;
                const auto index=gridIndex[size_t(j)*side+i];
                if (index==absent) return;
                auto& color=model->vertices[index].color;
                color=Patch::grey(float(color&255u)/255.f*(1-.74f*std::exp(-6.f*(u*u+v*v))));
            });
        }
        model->nodes.emplace_back().mesh=0;
        model->finalize();
        std::vector<uint32_t>().swap(gridIndex);
        if (!fine && withRings) {
            rings[3]=ring(240,385,seed+4,0,false,.9f);
            rings[0]=ring(1250,225,seed+4,240,false,.9f);
            rings[1]=ring(8000,225,seed+4,1250,false,.9f);
            rings[2]=ring(64000,225,seed+4,8000,true,.9f);
        }
        if (withRings && !fine) {
            // The first 60 m of this ring follow an exact 0.5 m lattice.
            const auto& bed=rings[3]->vertices;
            chips=flight::gravel([&](float x,float z) {
                const float extent=siteExtent(x,z);
                const float i=x/lattice+192,j=z/lattice+192;
                const int a=int(i),b=int(j);
                const float u=i-a,v=j-b;
                const auto y=[&](int dx,int dz){return bed[(b+dz)*385+a+dx].pos.y;};
                const float base=u+v<=1 ? y(0,0)*(1-u-v)+y(1,0)*u+y(0,1)*v
                    : y(1,1)*(u+v-1)+y(0,1)*(1-u)+y(1,0)*(1-v);
                return extent<half ? std::max(base,height(x,z)) : base;
            });
        }
        shutdownCpu();
        auto bytes=[](const r::Model& m) {
            return m.vertices.size()*sizeof(r::ModelVertex)+m.indices.size()*sizeof(uint32_t);
        };
        meshBytes=bytes(*model)+(chips ? bytes(*chips) : 0);
        for (const auto& m:rings) if (m) meshBytes+=bytes(*m);
        std::printf("ground mesh: mobile=%d fine=%d bytes=%zu\n",int(mobile),int(fine),meshBytes);
        std::printf("site patch: %zu vertices, %zu triangles, %zu stones, %zu paths\n",
                    model->vertices.size(),model->indices.size()/3,rocks.stones.size(),carved.size());
        return true;
    }
    // Mobile patches turn over frequently. Keep them indexed and
    // stream the immutable pad, its embedded rocks and surrounding rings.
    // Loose chips can intersect, which violates STRATA seam certification.
    uint32_t location=0;
    std::array<std::unique_ptr<terrain::detail::Source>,5> cuts;
    bool upload(aiverse::gfx::Device& dev) {
        if (!model) return false;
        // All landing views stop at 2 m. Even at the maximum output
        // height the dust remains below the engine grain threshold.
        regolith::appearanceOnly(model->materials);
        for (auto& ring:rings) if (ring) regolith::appearanceOnly(ring->materials);
        auto stage=[&](r::Model& m,size_t i,size_t budget) {
            if (mobile) return shared::Library::get().upload(dev,m);
            cuts[i]=std::make_unique<terrain::detail::Source>();
            const std::string key=(fine ? "landing-fine-" : "landing-outer-")+std::to_string(location)+"-"+std::to_string(i);
            return cuts[i]->bounded(dev,m,key,budget);
        };
        uploaded=true;
        if (!stage(*model,0,fine ? 4u<<20 : 3u<<20) || (chips && !shared::Library::get().upload(dev,*chips))) {
            release(dev); return false;
        }
        for (size_t i=0;i<rings.size();++i)
            if (rings[i] && !stage(*rings[i],i+1,1u<<20)) { release(dev); return false; }
        // Keep overrides alive until the queued draws have been rendered.
        auto withoutDetail=[](const r::Model& src) {
            auto materials=src.materials;
            for (auto& m:materials) m.macro={};
            return materials;
        };
        bare=withoutDetail(*model);
        for (size_t i=0;i<rings.size();++i)
            if (rings[i]) bareRings[i]=withoutDetail(*rings[i]);
        uploaded=true;
        return true;
    }
    void release(aiverse::gfx::Device& dev) {
        for (auto& cut:cuts) if (cut) { cut->shutdown(dev); cut.reset(); }
        if (uploaded) for (auto& m:rings) if (m) r::releaseModel(dev,*m);
        for (auto& m:rings) m.reset();
        if (chips && uploaded) r::releaseModel(dev,*chips);
        chips.reset();
        if (model && uploaded) r::releaseModel(dev,*model);
        model.reset();
        uploaded=false;
    }
    bool ready() const { return model && uploaded; }
    bool hasLandingOverlap() const {
        if (!mobile || !model) return false;
        const auto& p=model->meshes.front().primitives.front();
        for (size_t j=0;j<p.indexCount;j+=3) {
            const auto v=[&](size_t k){return model->vertices[model->indices[j+k]].pos;};
            const auto c=(v(0)+v(1)+v(2))*(1.f/3);
            if (reserved(ox+c.x,oz+c.z)) return true;
        }
        return false;
    }
    bool draw(r::Renderer3D& renderer,uint64_t id,float units,bool macro,double distance,terrain::WorldSurface& surface) {
        if (!ready()) return false;
        auto submit=[&](r::ModelDraw& draw,size_t k) {
            auto& stats=surface.submitted();
            if (k<cuts.size() && cuts[k]) {
                auto& cut=cuts[k];
                cut->select(draw.world,surface.cameraPasses(),stats);
                if (cut->alias) {
                    draw.model=cut->alias.get();
                    stats.strata=true;
                }
            }
            renderer.drawModel(draw);
            ++stats.drawn;
            for (const auto& mesh:draw.model->meshes)
                for (const auto& p:mesh.primitives) stats.triangles+=p.indexCount/3;
        };
        bool submitted=false;
        // The two outer rings carry the craters between the 14 m patch and
        // the 1.9 km base facets; their rims dive under the globe.
        for (size_t k=0;k<rings.size();++k) {
            static constexpr double reach[4]={110000.,110000.,110000.,110000.};   // each pad shows only once it fills the view
            if (!rings[k] || distance>reach[k]) continue;
            r::ModelDraw d;
            d.model=rings[k].get();
            if (!macro || units!=1) d.materials=&bareRings[k];
            d.persistentId=id+1+k;
            d.flags=r::kDrawNoCastShadow;
            d.world=r::mat4::scale({units,units,units});
            submit(d,k+1);
            submitted=true;
        }
        if (distance>1500) return submitted;
        r::ModelDraw d;
        d.model=model.get();
        if (!macro || units!=1) d.materials=&bare;
        d.persistentId=id;
        d.world=r::mat4::scale({units,units,units})*r::mat4::translate({ox,0,oz});
        submit(d,0);
        if (chips && distance<=400) {
            d.model=chips.get();
            d.materials=nullptr;
            d.persistentId=id+5;
            submit(d,5);
        }
        return true;
    }
    // Ground height at site metres, for placing stones.
    float height(float x,float z) const {
        const float u=(x+half)/cell,v=(z+half)/cell;
        const int i=std::clamp(int(std::floor(u)),0,side-2),j=std::clamp(int(std::floor(v)),0,side-2);
        const float fx=std::clamp(u-i,0.f,1.f),fz=std::clamp(v-j,0.f,1.f);
        auto h=[&](int a,int b) { return heights[size_t(b)*side+a]; };
        return fx+fz<=1 ? h(i,j)+fx*(h(i+1,j)-h(i,j))+fz*(h(i,j+1)-h(i,j))
                        : h(i+1,j+1)+(1-fx)*(h(i,j+1)-h(i+1,j+1))+(1-fz)*(h(i+1,j)-h(i+1,j+1));
    }

private:
    std::vector<sites::Carve> carved;
    std::function<float(float,float)> baseHeight;
    std::unique_ptr<r::Model> chips;
    std::array<std::unique_ptr<r::Model>,4> rings;   // +-1.25 km, +-8 km, +-64 km
    std::vector<std::array<float,2>> printed;
    std::vector<float> heights,rest;
    std::vector<uint8_t> occupied;   // 64 x 64 coarse mask of pressed ground
    std::unique_ptr<r::Model> model;
    float cell=0;
    std::vector<r::Material> bare;
    std::array<std::vector<r::Material>,4> bareRings;
    bool uploaded=false;

    float coord(int i) const { return -half+cell*float(i); }
    static float smooth(float a,float b,float x) {
        const float t=std::clamp((x-a)/(b-a),0.f,1.f);
        return t*t*(3-2*t);
    }
    // Keep only small aggregates (7–133 mm) on the repeating 3.2768 m
    // chart. The larger patches of darker ejecta live in site coordinates.
    static std::vector<r::Image> pigment() {
        constexpr int n=1024;
        std::vector<r::Image> maps(1);
        auto& image=maps.front();
        image.name="Lunar fines pigment";
        image.width=image.height=n;
        image.repeat=true;
        image.rgba.resize(n*n*4,255);
        auto field=[](float x,float z) {
            return 37.f*Patch::noise(x,z,41.5f,180)+55.f*Patch::noise(x,z,15.2f,181)
                 + 66.f*Patch::noise(x,z,6.1f,182)+78.f*Patch::noise(x,z,2.3f,183);
        };
        for (int j=0;j<n;++j) for (int i=0;i<n;++i) {
            // Wrap the spectrum through a narrow strip at each seam.
            const float u=smooth(n-96,n,i),v=smooth(n-96,n,j);
            auto row=[&](int y) {
                return u>0 ? std::lerp(field(i,y),field(i-n,y),u) : field(i,y);
            };
            const float f=v>0 ? std::lerp(row(j),row(j-n),v) : row(j);
            const auto grey=uint8_t(std::clamp(224.f+f,96.f,255.f));
            const int k=4*(j*n+i);
            image.rgba[k]=image.rgba[k+1]=image.rgba[k+2]=grey;
        }
        return maps;
    }
    static void addFines(r::Model& m,const char* name) {
        auto& dust=m.materials.emplace_back();
        dust.name=name;
        dust.macro=regolith::soil();
        dust.roughness=.96f;
        dust.normalTex=int(m.images.size());
        m.images.push_back(Patch::aggregate());
        dust.baseTex=int(m.images.size());
        m.images.push_back(shared::Library::get().reference("surface pigment",0,pigment));
        dust.baseColor={.316f,.297f,.279f,1};   // compensate mean linear albedo of the chart
    }
    // The same outer tone on the patch skirt and all rings, including
    // when a moving patch is rebuilt away from the original landing.
    static float outerTone(float x,float z,uint32_t seed,float tone) {
        const double k=65536./37.;
        const float nz=float(aiverse::gen::gradNoise2(int64_t(x*k)+917,int64_t(z*k)-3311,seed))/65536.f;
        const float broad=Patch::noise(x,z,11.3f,seed+21);
        const float medium=Patch::noise(x,z,3.8f,seed+22);
        const float coarse=Patch::noise(x,z,1.4f,seed+23);
        const float gain=smooth(7.f,15.f,std::max(std::abs(x),std::abs(z)));
        return .83f+.16f*nz*tone+gain*(.20f*broad+.25f*medium+.30f*coarse+.24f*Patch::noise(x,z,.62f,seed+24));
    }
    // Gentle undulation and the rim that dives under the lowered globe.
    float ground(float x,float z,uint32_t seed) const {
        x+=ox; z+=oz;
        auto n=[&](float period,uint32_t s) {
            const double k=65536./period;
            return float(aiverse::gen::gradNoise2(int64_t(x*k)+17317,int64_t(z*k)-27135,seed+s))/65536.f;
        };
        float h=.060f*n(3.1f,11)+.030f*n(1.3f,12)+.017f*n(.55f,13)+.008f*n(.21f,14)+.0028f*n(.083f,15);
        const float r=std::hypot(x,z);
        h*=smooth(.0f,2.0f,r)*.6f+.4f;
        const float lx=x-ox,lz=z-oz,edge=std::max(std::abs(lx),std::abs(lz));
        const float local=fine ? lift+h-.05f*smooth(half-.12f,half,edge)
            : std::lerp(lift+h,.02f,smooth(half-5.f,half-1.f,edge))-.06f*smooth(half-1.f,half,edge);
        // Both outer skirts meet below the continuous terrain ring.
        const float border=siteExtent(x,z)-sites::Sites::patchHalf;
        return mobile ? std::lerp(-.04f,local,smooth(0.f,1.f,border)) : local;
    }
    void mark(float x,float z,float radius) {
        const float k=64/(2*half);
        const int i0=std::clamp(int((x-radius+half)*k),0,63),i1=std::clamp(int((x+radius+half)*k),0,63);
        const int j0=std::clamp(int((z-radius+half)*k),0,63),j1=std::clamp(int((z+radius+half)*k),0,63);
        for (int j=j0;j<=j1;++j) for (int i=i0;i<=i1;++i) occupied[size_t(j)*64+i]=1;
    }
    bool marked(float x,float z) const {
        const float k=64/(2*half);
        const int i=int((x+half)*k),j=int((z+half)*k);
        return i>=0 && j>=0 && i<64 && j<64 && occupied[size_t(j)*64+i];
    }
    void each(float x0,float z0,float x1,float z1,float reach,auto&& f) {
        const int i0=std::max(0,int(std::floor((std::min(x0,x1)-reach+half)/cell)));
        const int i1=std::min(side-1,int(std::ceil((std::max(x0,x1)+reach+half)/cell)));
        const int j0=std::max(0,int(std::floor((std::min(z0,z1)-reach+half)/cell)));
        const int j1=std::min(side-1,int(std::ceil((std::max(z0,z1)+reach+half)/cell)));
        for (int j=j0;j<=j1;++j) for (int i=i0;i<=i1;++i) f(i,j,coord(i),coord(j));
    }
    float& at(int i,int j) { return heights[size_t(j)*side+i]; }

    // Boot print at (x,z) heading h, sole 0.32 x 0.13 m, up to 1.6 cm deep,
    // raised rim, heel and ball ridges across the tread.
    void boot(float x,float z,float h,float pressure) {
        // After AS11-40-5878: a long rectangular sole with a rounded heel and
        // a narrower toe, crisp walls, a flat floor, and twelve flat lug
        // bars across it; the soil stands up between the bars.
        const float c=std::cos(h),s=std::sin(h),a=.16f,b=.065f;
        mark(x,z,.3f);
        each(x,z,x,z,a*1.6f,[&](int i,int j,float px,float pz) {
            const float dx=px-x,dz=pz-z;
            const float u=(dx*c+dz*s)/a;                         // -1 heel .. 1 toe
            const float taper=1-.16f*std::clamp((u+.2f)/1.2f,0.f,1.f);   // narrower at the toe
            const float v=(-dx*s+dz*c)/(b*taper);
            const float e=std::pow(std::abs(u),3.2f)+std::pow(std::abs(v),2.6f);   // squarish outline
            if (e>1.5f) return;
            const float wall=1-smooth(.70f,1.08f,e);              // crisp edge, ~5 mm
            const float bars=12.f;
            const float k=(u*.5f+.5f)*bars;
            const float lug=smooth(.12f,.28f,k-std::floor(k))*(1-smooth(.72f,.88f,k-std::floor(k)));   // bar top
            // Vary compaction under the heel and toe. The raised lip
            // follows the applied load and never exceeds the depression.
            const float contact=pressure*(.85f+.15f*std::cos(u*4.f-2.6f));
            const float depth=.016f*contact*wall*(.51f+.49f*lug);
            const float rim=.0035f*contact*std::exp(-(e-1.12f)*(e-1.12f)*70)*(1-wall);   // lip of thrown soil
            at(i,j)+=rim-depth;
        });
    }
    // One wheel rut of width w along a segment, with the tyre chevrons.
    void rut(float x0,float z0,float x1,float z1,float w,float depth) {
        const float dx=x1-x0,dz=z1-z0,len=std::hypot(dx,dz);
        if (len<1e-4f) return;
        const float ux=dx/len,uz=dz/len;
        mark(.5f*(x0+x1),.5f*(z0+z1),.5f*len+w);
        each(x0,z0,x1,z1,w*1.6f,[&](int i,int j,float px,float pz) {
            const float qx=px-x0,qz=pz-z0;
            const float t=qx*ux+qz*uz,s=-qx*uz+qz*ux;
            if (t<-w*.5f || t>len+w*.5f) return;
            const float as=std::abs(s),hw=.5f*w;
            const float end=smooth(-w*.5f,w*.5f,t)*smooth(-w*.5f,w*.5f,len-t);
            // After the Yutu-2 tracks: a flat-floored band with crisp walls and
            // closely spaced transverse lug blocks, a thin berm along each side.
            float d=depth*(1-smooth(.86f*hw,1.0f*hw,as));
            const float pitch=std::max(.02f,w*.27f);
            const float ph=t/pitch-std::floor(t/pitch);
            const float lug=smooth(.10f,.25f,ph)*(1-smooth(.70f,.85f,ph));
            d*=.45f+.55f*lug;
            const float shoulder=.30f*depth*std::exp(-(as-1.08f*hw)*(as-1.08f*hw)/(.012f*hw*hw+1e-6f));
            at(i,j)+=(shoulder-d)*end;
        });
    }
    void press(const sites::Carve& c) {
        if (c.boots) {
            // A mapped boots path is a walk: mean step length 0.42 m along the path
            // length, alternate feet, however densely the points are mapped.
            float carry=.21f;
            int foot=0;
            for (size_t k=0;k+1<c.points.size();++k) {
                const auto& a=c.points[k];
                const auto& b=c.points[k+1];
                const float dx=b[0]-a[0],dz=b[1]-a[1],len=std::hypot(dx,dz);
                if (len<1e-4f) continue;
                const float h=std::atan2(dz,dx);
                float at=carry;
                while (at<=len) {
                    const float f=at/len;
                    const float sign=(foot&1) ? 1.f : -1.f;
                    // Sample the mapped walk, independent of camera or grid.
                    const auto bits=aiverse::gen::hashCoords(foot++,int(c.points.size()),0,43521);
                    auto sample=[&](int bit){return float((bits>>bit)&255)/255.f;};
                    at+=.365f+.11f*sample(0);
                    const float side=sign*(.072f+.036f*sample(8));
                    const float bx=a[0]+dx*f-side*std::sin(h),bz=a[1]+dz*f+side*std::cos(h);
                    if (std::any_of(printed.begin(),printed.end(),[&](const std::array<float,2>& q) { return (q[0]-bx)*(q[0]-bx)+(q[1]-bz)*(q[1]-bz)<.09f; })) continue;   // no print on a print
                    printed.push_back({bx,bz});
                    boot(bx,bz,h+sign*(.04f+.18f*sample(16)),.52f+.48f*sample(24));
                }
                carry=at-len;
            }
            return;
        }
        const float w=std::max(.12f,c.width);
        const int lanes=c.gauge>0 ? 2 : 1;
        for (size_t k=0;k+1<c.points.size();++k) {
            const auto& a=c.points[k];
            const auto& b=c.points[k+1];
            const float dx=b[0]-a[0],dz=b[1]-a[1],len=std::hypot(dx,dz);
            if (len<1e-4f) continue;
            const float nx=-dz/len,nz=dx/len;
            for (int lane=0;lane<lanes;++lane) {
                const float off=lanes==2 ? (lane ? .5f : -.5f)*c.gauge : 0.f;
                rut(a[0]+nx*off,a[1]+nz*off,b[0]+nx*off,b[1]+nz*off,w,w>.2f ? .03f : .02f);
            }
        }
    }
    static constexpr uint32_t absent=~uint32_t(0);
    // Keep the full height field for pressing and gradients. A dyadic tile
    // may use its corners only if every enclosed sample is close to a plane.
    // The fitted plane bounds both the original and the replacement piecewise
    // linear surface, including triangles meeting a finer neighbour.
    std::vector<uint32_t> mesh(r::Model& m,uint32_t seed,const Patch& rocks) {
        const size_t count=size_t(side)*side;
        std::vector<uint32_t> index(count,absent);
        std::vector<uint8_t> leaf(count);
        auto id=[&](int i,int j){return uint32_t(j*side+i);};
        auto split=[&](auto&& self,int i,int j,int n)->void {
            const float x=coord(i),z=coord(j),halfStep=.5f*n*cell;
            const float fixed=siteExtent(x+halfStep+ox,z+halfStep+oz);
            const float cut=siteExtent(x+halfStep,z+halfStep);
            const float border=sites::Sites::patchHalf;
            if ((mobile && fixed+halfStep<=border+.0001f) ||
                (holeHalf>0 && cut+halfStep<=holeHalf)) return;
            bool flat=(!mobile || fixed-halfStep>=border-.0001f) &&
                      (holeHalf<=0 || cut-halfStep>=holeHalf);
            if (n>1 && flat) {
                const float y=at(i,j);
                const float u=(at(i+n,j)-y)/n,v=(at(i,j+n)-y)/n;
                for (int b=0;b<=n && flat;++b) for (int a=0;a<=n;++a) {
                    const auto k=id(i+a,j+b);
                    const bool pressed=std::abs(heights[k]-rest[k])>.00012f;
                    const float limit=pressed ? .00010f : fine ? .0022f : .0065f;
                    if (std::abs(heights[k]-(y+a*u+b*v))>limit) {flat=false; break;}
                }
            }
            if (n>1 && !flat) {
                const int h=n/2;
                self(self,i,j,h); self(self,i+h,j,h);
                self(self,i,j+h,h); self(self,i+h,j+h,h);
                return;
            }
            leaf[id(i,j)]=uint8_t(n);
            index[id(i,j)]=index[id(i+n,j)]=index[id(i,j+n)]=index[id(i+n,j+n)]=0;
        };
        constexpr int tile=4;
        for (int j=0;j<side-1;j+=tile) for (int i=0;i<side-1;i+=tile) split(split,i,j,tile);
        // Keep all edge subdivisions from adjacent leaves. A fan through
        // the original centre samples joins them without cracks or T joints.
        size_t triangles=0;
        for (int j=0;j<side-1;++j) for (int i=0;i<side-1;++i) {
            const int n=leaf[id(i,j)];
            if (!n) continue;
            unsigned extra=0;
            for (int t=1;t<n;++t) {
                extra+=index[id(i+t,j)]!=absent;
                extra+=index[id(i+t,j+n)]!=absent;
                extra+=index[id(i,j+t)]!=absent;
                extra+=index[id(i+n,j+t)]!=absent;
            }
            if (extra) index[id(i+n/2,j+n/2)]=0;
            triangles+=extra ? 4+extra : 2;
        }
        const auto vertexCount=size_t(std::count(index.begin(),index.end(),0u));
        rocks.reserveField(m,vertexCount,3*triangles);
        const auto& dust=m.materials.front();
        for (int j=0;j<side;++j) for (int i=0;i<side;++i) {
            auto& key=index[id(i,j)];
            if (key==absent) continue;
            key=uint32_t(m.vertices.size());
            const int a=std::max(0,i-1),b=std::min(side-1,i+1),c=std::max(0,j-1),d=std::min(side-1,j+1);
            const float dx=(heights[size_t(j)*side+b]-heights[size_t(j)*side+a])/((b-a)*cell);
            const float dz=(heights[size_t(d)*side+i]-heights[size_t(c)*side+i])/((d-c)*cell);
            const float x=coord(i),z=coord(j);
            r::ModelVertex v;
            v.pos={x,heights[size_t(j)*side+i],z};
            v.nrm=r::normalize(r::float3{-dx,1,-dz});
            const auto t=r::normalize(r::float3{1,dx,0});
            v.tangent={t.x,t.y,0,1};
            v.uv={(x+ox)/dust.macro.tileMetresU,-(z+oz)/dust.macro.tileMetresV};
            // Pressed ground is darker and more compact: tint by depth.
            const float press=std::clamp((rest[size_t(j)*side+i]-v.pos.y)*8.f,0.f,.25f);
            auto pig=[&](float period,uint32_t s) {
                const double k=65536./period;
                return float(aiverse::gen::gradNoise2(int64_t((x+ox)*k)+917,int64_t((z+oz)*k)-3311,s))/65536.f;
            };
            const float bed=.81f+.21f*pig(.9f,140)+.19f*pig(.21f,145)+.09f*pig(.095f,146)-press;
            const float edge=fine ? 0.f : smooth(half-7.f,half-1.f,std::max(std::abs(x),std::abs(z)));
            v.color=Patch::grey(edge>0 ? std::lerp(bed,outerTone(x+ox,z+oz,seed+4,.9f),edge) : bed);
            m.vertices.push_back(v);
        }
        for (int j=0;j<side-1;++j) for (int i=0;i<side-1;++i) {
            const int n=leaf[id(i,j)];
            if (!n) continue;
            const uint32_t a=index[id(i,j)],b=index[id(i,j+n)],c=index[id(i+n,j)],d=index[id(i+n,j+n)];
            const auto center=index[id(i+n/2,j+n/2)];
            if (n==1 || center==absent) {
                m.indices.insert(m.indices.end(),{a,b,c,c,b,d});
                continue;
            }
            auto prev=a;
            auto edge=[&](uint32_t next) {
                if (next!=absent) {
                    m.indices.insert(m.indices.end(),{center,prev,next});
                    prev=next;
                }
            };
            for (int t=1;t<=n;++t) edge(index[id(i,j+t)]);
            for (int t=1;t<=n;++t) edge(index[id(i+t,j+n)]);
            for (int t=1;t<=n;++t) edge(index[id(i+n,j+n-t)]);
            for (int t=1;t<=n;++t) edge(index[id(i+n-t,j)]);
        }
        auto& primitives=m.meshes[0].primitives;
        r::Primitive prim;
        prim.material=0;
        prim.vertexCount=uint32_t(m.vertices.size());
        prim.indexCount=uint32_t(m.indices.size());
        primitives.push_back(prim);
        return index;
    }
    void scatter(Patch& rocks,uint32_t seed) {
        tw::RockScatterSettings s;
        s.seed=seed+125184;
        s.spacingCm=100;
        s.radiusMinCm=3;
        s.radiusMaxCm=21;
        s.variants=16;
        s.densityPermille=468;
        rocks.stones.clear();
        for (float step:{1.8f,.51f}) {
            s.seed+=291527;
            const float unit=step/100.f;
            const int edge=step>1.f?2450:3800;
            const int cx=int(std::lround(ox/unit)),cz=int(std::lround(oz/unit));
            const auto group=tw::scatterRocks({cx-edge,cz-edge,cx+edge,cz+edge},s,[](int64_t,int64_t) {return 0;});
            for (const auto& a:group) {
                const float wx=a.xCm*unit,wz=a.zCm*unit,diam=2*a.radiusCm*unit;
                if (std::hypot(wx,wz)<4.4f+.5f*diam) continue;   // the lander's own footprint
                const float x=wx-ox,z=wz-oz;
                const float radius=std::hypot(x,z);
                const float box=std::max(std::abs(x),std::abs(z));
                if (fine ? box+.6f*diam>half-.3f : (radius+.6f*diam>half-1.5f || box<fineHalf)) continue;
                if (mobile && siteExtent(wx,wz)<sites::Sites::patchHalf+.5f+diam) continue;
                if (marked(x,z)) continue;
                if (std::any_of(rocks.stones.begin(),rocks.stones.end(),[&](const regolith::Fragment& f) {
                    const float gap=.53f*(diam+f.diameter);
                    return (f.x-x)*(f.x-x)+(f.z-z)*(f.z-z)<gap*gap;
                })) continue;
                rocks.stones.push_back({x,z,diam,a.variant,float(a.yawMilliDegrees)*.00001745329252f});
            }
        }
    }
    // Every ring samples one height function: the exact base heights plus
    // hashed craters (bowl and raised rim) of 14 octaves, so neighbouring rings
    // agree where they meet. An outer ring leaves a hole under the next inner
    // one; the inner ring's edge hangs a short skirt over any seam. Only the
    // outermost ring dives under the lowered globe.
    float terrain(float x,float z,float step,uint32_t seed) const {
        auto hash=[](int64_t a,int64_t b,uint32_t s) {
            uint64_t h=uint64_t(a)*0x9E3779B97F4A7C15ull^uint64_t(b)*0xC2B2AE3D27D4EB4Full^(uint64_t(s)*0x165667B19E3779F9ull);
            h^=h>>29; h*=0xBF58476D1CE4E5B9ull; h^=h>>32;
            return float(h&0xFFFFFFu)/16777216.f;
        };
        const float rr=std::hypot(x,z);
        float c=0,small=0;
        uint32_t oct=0;
        for (float P=32000.f;P>1.5f;P/=2.15f) {
            ++oct;
            if (P<5*step) break;
            const int cx=int(std::floor(x/P)),cz=int(std::floor(z/P));
            for (int b=cz-1;b<=cz+1;++b) for (int a=cx-1;a<=cx+1;++a) {
                if (hash(a,b,seed+oct*7)<.40f) continue;
                const float R=P*(.20f+.28f*hash(a,b,seed+oct*7+1));
                const float px=(float(a)+hash(a,b,seed+oct*7+2))*P,pz=(float(b)+hash(a,b,seed+oct*7+3))*P;
                const float t=std::hypot(x-px,z-pz)/R;
                if (t>2.2f) continue;
                const float depth=sink*.8f*std::tanh(.09f*R/(sink*.8f));   // shallow: the mare is nearly flat
                // Small impacts survive near the landing plain. Preserve the
                // flat pad while letting low sunlight pick out their rims.
                const float profile=depth*(.30f*std::exp(-((t-1.05f)/.28f)*((t-1.05f)/.28f))-std::max(0.f,1-t*t));
                c+=profile;
                if (P<30.f) small+=profile*(1.08f-.55f*smooth(8.f,30.f,P));
            }
        }
        c=std::lerp(small*smooth(12.f,22.f,rr),c,smooth(60.f,220.f,rr));   // Apollo 11 sits on a nearly flat plain
        c=std::max(c,-(sink-3.f));
        if (step<1.f) {   // small undulation, tapered towards the 240 m edge
            float und=0;
            for (float per:{7.f,3.f,1.3f}) {
                const double k=65536./per;
                und+=.07f*per*float(aiverse::gen::gradNoise2(int64_t(x*k)+4117,int64_t(z*k)-8831,seed+uint32_t(per*10)))/65536.f;
            }
            const float m=std::max(std::abs(x),std::abs(z))/240.f;
            c+=und*(.35f+.65f*smooth(10.f,25.f,rr))*smooth(5.f,12.f,rr)*(1-smooth(.6f,.95f,m));
        }
        return baseHeight(x,z)+c-std::lerp(lift,.3f,smooth(7.f,12.f,rr));   // level with the footpads at the craft
    }
    std::unique_ptr<r::Model> ring(float halfSize,int n,uint32_t seed,float holeHalf,bool dives,float tone) const {
        // Preserve the original height spectrum and the 0.5 m support
        // lattice near the landing. Increase spacing in the distance only.
        const float step=halfSize==240 ? lattice : halfSize==1250 ? 3.125f : halfSize/320;
        std::vector<float> axis(n);
        const int radius=n/2,flat=halfSize==240 ? 120 : 0;
        for (int i=0;i<n;++i) {
            const float a=std::abs(i-radius);
            const float u=std::max(0.f,(a-flat)/(radius-flat));
            const float pos=a*step+(halfSize-radius*step)*u*u;
            axis[i]=i<radius ? -pos : pos;
        }
        std::vector<float> h(size_t(n)*n);
        for (int j=0;j<n;++j) for (int i=0;i<n;++i) {
            const float x=axis[i],z=axis[j],rr=std::hypot(x,z);
            float v=terrain(x,z,step,seed);
            if (dives) {
                const float edge=smooth(.80f*halfSize,.97f*halfSize,rr);
                v-=edge*(sink+8.f);
            } else if (std::max(i,j)==n-1 || std::min(i,j)==0 || std::max(i,j)==n-2 || std::min(i,j)==1) {
                v-=std::min(3.f,step*.1f+.1f);   // skirt over the seam
            }
            h[size_t(j)*n+i]=v;
        }
        auto m=std::make_unique<r::Model>();
        m->path="genesis/lunar/ring";
        m->batching.autoLod=false;
        m->meshes.emplace_back();
        addFines(*m,"Lunar fines far");
        m->vertices.reserve(size_t(n)*n);
        m->indices.reserve(size_t(n)*n*6);
        for (int j=0;j<n;++j) for (int i=0;i<n;++i) {
            const int a=std::max(0,i-1),b=std::min(n-1,i+1),c=std::max(0,j-1),d=std::min(n-1,j+1);
            const float dx=(h[size_t(j)*n+b]-h[size_t(j)*n+a])/(axis[b]-axis[a]);
            const float dz=(h[size_t(d)*n+i]-h[size_t(c)*n+i])/(axis[d]-axis[c]);
            const float x=axis[i],z=axis[j];
            r::ModelVertex v;
            v.pos={x,h[size_t(j)*n+i],z};
            v.nrm=r::normalize(r::float3{-dx,1,-dz});
            const auto tg=r::normalize(r::float3{1,dx,0});
            v.tangent={tg.x,tg.y,0,1};
            v.uv={x/regolith::soil().tileMetresU,-z/regolith::soil().tileMetresV};
            v.color=Patch::grey(outerTone(x,z,seed,tone));
            const uint32_t q=uint32_t(m->vertices.size());
            m->vertices.push_back(v);
            if (i && j) {
                const float ex=std::max(std::abs(x),std::abs(axis[i-1])),ez=std::max(std::abs(z),std::abs(axis[j-1]));
                if (holeHalf>0 && ex<=holeHalf && ez<=holeHalf) continue;   // under the inner ring
                m->indices.insert(m->indices.end(),{q-n-1,q-1,q-n,q-n,q-1,q});
            }
        }
        r::Primitive prim;
        prim.material=0;
        prim.vertexCount=uint32_t(m->vertices.size());
        prim.indexCount=uint32_t(m->indices.size());
        m->meshes[0].primitives.push_back(prim);
        m->nodes.emplace_back().mesh=0;
        m->finalize();
        return m;
    }
    void shutdownCpu() {
        std::vector<float>().swap(heights);
        std::vector<float>().swap(rest);
        std::vector<sites::Carve>().swap(carved);
        std::vector<std::array<float,2>>().swap(printed);
    }
};

// Keep the site's two meshes and rings resident. Only the clipped second
// pair follows the eye. A worker owns no graphics resources.
class FollowPatch {
    struct Pair {
        SitePatch coarse,fine;
        bool upload(aiverse::gfx::Device& dev) {
            if (coarse.upload(dev) && fine.upload(dev)) return true;
            release(dev);
            return false;
        }
        void release(aiverse::gfx::Device& dev) { fine.release(dev); coarse.release(dev); }
        bool draw(r::Renderer3D& renderer,uint64_t id,float units,bool macro,double distance,terrain::WorldSurface& surface) {
            const bool outer=coarse.draw(renderer,id,units,macro,distance,surface);
            return fine.draw(renderer,id+16,units,macro,distance,surface) || outer;
        }
    };
    struct Retired { Pair pair; int age; };
    std::vector<sites::Carve> carved;
    uint32_t seedValue=0;
    std::function<float(float,float)> baseFn;
    bool active=false;
    uint32_t generation=0;
    std::unique_ptr<Pair> landing,current;
    std::future<Pair> job;
    std::vector<Retired> retired;

    Pair build(bool mobile,float x,float z) const {
        Pair p;
        p.coarse.configureCoarse();
        p.fine.configureFine();
        p.coarse.withRings=!mobile;
        p.coarse.mobile=p.fine.mobile=mobile;
        p.coarse.build(carved,seedValue,baseFn,x,z);
        p.fine.build(carved,seedValue,baseFn,x,z);
        if (checking && (p.coarse.hasLandingOverlap() || p.fine.hasLandingOverlap()))
            throw std::runtime_error("Camera ground intersects the landing");
        return p;
    }
    bool checking=false;
    static bool needsMobile(float x,float z) {
        // Start before reaching the site skirt. A newly snapped fine
        // square must have some ground outside the stationary footprint.
        return SitePatch::siteExtent(SitePatch::snapTo(x),SitePatch::snapTo(z))
            >sites::Sites::patchHalf-SitePatch::fineHalf;
    }
    void retire() {
        if (current) retired.push_back({std::move(*current),0});
        current.reset();
    }
public:
    void begin(const std::vector<sites::Carve>& carves,uint32_t seed,std::function<float(float,float)> base) {
        carved=carves; seedValue=seed; baseFn=std::move(base); active=true;
    }
    void update(aiverse::gfx::Device& dev,float cx,float cz,bool wait=false) {
        if (!active) return;
        for (auto it=retired.begin();it!=retired.end();) {
            if (++it->age>6) { it->pair.release(dev); it=retired.erase(it); }
            else ++it;
        }
        if (!landing) {
            auto fixed=std::make_unique<Pair>(build(false,0,0));
            if (!fixed->upload(dev)) throw std::runtime_error("Landing ground upload failed");
            landing=std::move(fixed);
        }
        const bool away=needsMobile(cx,cz);
        if (!away) retire();
        auto near=[&](const Pair& p) {
            return SitePatch::siteExtent(cx-p.fine.ox,cz-p.fine.oz)<=SitePatch::fineHalf*.25f;
        };
        for (;;) {
            if (job.valid()) {
                if (!wait && job.wait_for(std::chrono::seconds(0))!=std::future_status::ready) return;
                auto pair=job.get();
                if (away && (near(pair) || (!wait && SitePatch::siteExtent(cx-pair.fine.ox,cz-pair.fine.oz)<pair.coarse.half))) {
                    if (!pair.upload(dev)) throw std::runtime_error("Moving ground upload failed");
                    retire();
                    current=std::make_unique<Pair>(std::move(pair));
                    ++generation;
                }
            }
            if (!away || (current && near(*current))) return;
            job=std::async(std::launch::async,[this,cx,cz]{ return build(true,cx,cz); });
            if (!wait) return;
        }
    }
    bool draw(r::Renderer3D& renderer,uint64_t id,float units,bool macro,double distance,terrain::WorldSurface& surface) {
        const bool fixed=landing && landing->draw(renderer,id,units,macro,distance,surface);
        const bool moving=current && current->draw(renderer,id+32+uint64_t(generation&1023)*32,units,macro,distance,surface);
        return fixed || moving;
    }
    void release(aiverse::gfx::Device& dev) {
        if (job.valid()) job.wait();
        job=std::future<Pair>();
        if (landing) landing->release(dev);
        landing.reset();
        if (current) current->release(dev);
        current.reset();
        generation=0;
        for (auto& g:retired) g.pair.release(dev);
        retired.clear();
        active=false;
    }
    // A native regression run exercises the actual background build and
    // main-thread swap. Called only after begin and the first landing upload.
    bool checkTrip(aiverse::gfx::Device& dev) {
        if (!ready() || current || job.valid()) return false;
        checking=true;
        const auto* anchor=landing.get();
        const auto count=anchor->coarse.stoneCount+anchor->fine.stoneCount;
        const auto marks=anchor->coarse.impressions()+anchor->fine.impressions();
        if (!count || (!carved.empty() && !marks)) return false;
        for (auto [x,z]:std::array<std::array<float,2>,4>{{{12,0},{37,0},{-14,12},{0,0}}}) {
            update(dev,x,z,true);
            if (!ready() || landing.get()!=anchor || bool(current)!=needsMobile(x,z)) return false;
            if (current && (!current->coarse.ready() || !current->fine.ready() ||
                current->fine.ox!=SitePatch::snapTo(x) || current->fine.oz!=SitePatch::snapTo(z))) return false;
            std::printf("ground trip %.1f %.1f moving=%d fixed stones=%zu marked cells=%zu\n",
                        x,z,int(bool(current)),count,marks);
            for (int j=0;j<7;++j) update(dev,x,z,true);
            if (!retired.empty()) return false;
        }
        // Return before the queued job finishes. It must not land on the origin.
        update(dev,42,0);
        update(dev,0,0,true);
        checking=false;
        return landing.get()==anchor && ready() && !current && !job.valid() && generation==3;
    }
    bool ready() const { return landing && landing->coarse.ready() && landing->fine.ready(); }
};
} // namespace lunar::site
