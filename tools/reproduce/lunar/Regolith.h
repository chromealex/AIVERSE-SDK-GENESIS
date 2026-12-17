// GPU-TWIN: exempt — one-time cosmetic mesh authoring. MACRO shading runs in Renderer3D.
#pragma once
#include "engine/game/gen/GenNoise.h"
#include "engine/render/Renderer3D.h"
#include "engine/render/TerraWeaveRockModel.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <stdexcept>
#include <vector>

namespace lunar::regolith {
namespace r = aiverse::render;
namespace tw = aiverse::terraweave;

inline r::macro::MaterialProfile soil() {
    using namespace r::macro;
    auto p = microstructurePreset(MicrostructurePreset::Sand);
    p.tileMetresU = p.tileMetresV = .8192f;
    p.maxDisplacementMetres = .000060f;
    p.grain.layoutVersion = 10; // overlapping, oriented, faceted sites
    p.grain.seed = 0x9aca1abc;
    p.grain.cellMetres = .000080f;
    p.grain.minDiameter = .000045f;
    p.grain.maxDiameter = .000145f;
    p.grain.maxHeight = .000043f;
    p.grain.microShadowStrength = .85f;
    p.appearance.strength = .84f;
    p.appearance.chroma = .075f;
    p.appearance.grainMix = .90f;
    p.density = .98f;
    return p;
}

struct Fragment {
    float x, z, diameter;
    unsigned variant;
    float yaw;
};

class Patch {
    // Smoothly grade the triangulation from the terminal focus to the STRATA apron.
    static constexpr int half = 256, side = half*2+1;
    std::array<float,side> axis{};
    std::vector<float> elevations;
    std::unique_ptr<r::Model> model;
    std::vector<r::Material> bare;
    std::vector<Fragment> stones;
    bool uploaded = false;

    static float noise(float x, float z, float period, uint32_t seed) {
        const double k = 65536./period;
        return float(aiverse::gen::gradNoise2(int64_t(x*k)+17317, int64_t(z*k)-27135, seed))/65536.f;
    }
    static float relief(float x,float z) {
        float h = 0;
        // Irregular slopes down to aggregates. Attenuate unresolved frequencies.
        const float radius = std::max(std::abs(x),std::abs(z));
        float period = 2.4f;
        for (int i=0; i<10; ++i) {
            float weight = std::clamp(2.f-(.00017f+.033f*radius)/period*3,0.f,1.f);
            if (!weight) break;
            h += weight*period*(i<3?.021f:i<6?.043f:.089f)*noise(x,z,period,317+i);
            const float xx = .8f*x + .6f*z;
            z = .8f*z - .6f*x;
            x = xx;
            period *= .393f;
        }
        return h*.17f;  // leave the steepest slopes to the normal map and analytical grains
    }
    static uint32_t grey(float f) {
        return 0xff000000u | (0x010101u*uint32_t(std::clamp(f,0.f,1.f)*255.f+.5f));
    }
    static int idx(int i,int j) { return j*side+i; }
    void endPrimitive(r::Model& m, int material) {
        auto& primitives = m.meshes[0].primitives;
        r::Primitive prim;
        prim.material = material;
        if (!primitives.empty()) {
            const auto& prev = primitives.back();
            prim.firstVertex = prev.firstVertex+prev.vertexCount;
            prim.firstIndex = prev.firstIndex+prev.indexCount;
        }
        prim.vertexCount = uint32_t(m.vertices.size()) - prim.firstVertex;
        prim.indexCount = uint32_t(m.indices.size()) - prim.firstIndex;
        primitives.push_back(prim);
    }
    // A repeatable submillimetre aggregate layer between the mesh and the grains.
    // The pinned MACRO pipeline also requires a resident tangent-space normal map.
    static r::Image substrate() {
        r::Image image;
        constexpr int n=1024;
        image.name="Lunar aggregate normal";
        image.width=image.height=n;
        std::vector<float> h(n*n);
        auto at=[&](int i,int j)->float& { return h[((j+n)%n)*n+(i+n)%n]; };
        for (int j=0;j<n;++j) for (int i=0;i<n;++i) {
            const float u=float(i)/n,v=float(j)/n;
            const float s=u*u*(3-2*u), t=v*v*(3-2*v);
            auto signal=[](float x,float z) {
                return 3.8f*noise(x,z,38,53)+1.62f*noise(x,z,14,965)+
                       .95f*noise(x,z,6,290)+.5f*noise(x,z,2.1f,883);
            };
            at(i,j)=std::lerp(std::lerp(signal(i,j),signal(i-n,j),s),
                              std::lerp(signal(i,j-n),signal(i-n,j-n),s),t);
        }
        auto encode=[](float f){ return uint8_t(std::lround(127.5f*(1+f))); };
        image.rgba.reserve(n*n*4);
        for (int j=0;j<n;++j) for (int i=0;i<n;++i) {
            const auto v=r::normalize(r::float3{at(i-1,j)-at(i+1,j),at(i,j-1)-at(i,j+1),2});
            image.rgba.insert(image.rgba.end(),{encode(v.x),encode(v.y),encode(v.z),255});
        }
        return image;
    }
    // Graded fragments embedded in a darker matrix on the TerraWeave box chart.
    // The coarser fracture planes below are continuous through box-chart seams.
    static void stoneMaterial(r::Model& m, r::Material& mat) {
        constexpr int n=512;
        r::Image colour,normal;
        colour.width=colour.height=normal.width=normal.height=n;
        colour.name="Breccia inclusions"; normal.name="Breccia pits";
        std::vector<float> h(n*n);
        auto at=[&](int i,int j)->float& { return h[((j+n)%n)*n+(i+n)%n]; };
        auto signal=[](float x,float z) {
            float a=noise(x,z,24,51), b=noise(x,z,6,913), c=noise(x,z,1.9f,317);
            float matrix=.62f*a+.53f*b+.37f*c;
            float inclusions=std::clamp((b+.41f*c-.23f)*5,0.f,1.f);
            return r::float3{1.8f*matrix+inclusions*.36f,.81f+matrix*.31f+.17f*inclusions,0};
        };
        auto encode=[](float v){ return uint8_t(std::lround(255*std::clamp(v,0.f,1.f))); };
        for (int j=0;j<n;++j) for (int i=0;i<n;++i) {
            const float u=float(i)/n,v=float(j)/n;
            const float s=u*u*(3-2*u), t=v*v*(3-2*v);
            const auto v0=r::lerp(signal(i,j),signal(i-n,j),s);
            const auto v1=r::lerp(signal(i,j-n),signal(i-n,j-n),s);
            const auto q=r::lerp(v0,v1,t);
            at(i,j)=q.x;
            const uint8_t c=encode(q.y);
            colour.rgba.insert(colour.rgba.end(),{c,c,c,255});
        }
        for (int j=0;j<n;++j) for (int i=0;i<n;++i) {
            auto v=r::normalize(r::float3{at(i-1,j)-at(i+1,j),at(i,j-1)-at(i,j+1),2});
            normal.rgba.insert(normal.rgba.end(),
                {encode(.5f+.5f*v.x),encode(.5f+.5f*v.y),encode(.5f+.5f*v.z),255});
        }
        mat.baseTex=int(m.images.size());
        m.images.push_back(std::move(colour));
        mat.normalTex=int(m.images.size());
        m.images.push_back(std::move(normal));
    }
    void terrain(r::Model& m) {
        r::Material dust;
        dust.name = "Lunar fines";
        dust.macro = soil();
        dust.normalTex = 0;
        m.images.push_back(substrate());
        dust.roughness = .96f;
        dust.baseColor = {.167f,.156f,.145f,1};
        m.materials.push_back(dust);
        for (int i=0;i<side;++i)
            axis[i] = float(16.*std::sinh(8.7*(i-half)/half)/std::sinh(8.7));
        const float offset = relief(0,0);
        elevations.resize(side*side);
        for (int j=0;j<side;++j) for (int i=0;i<side;++i) {
            const float x=axis[i], z=axis[j];
            const float t=std::clamp((16.f-std::max(std::abs(x),std::abs(z)))/3.f,0.f,1.f);
            elevations[idx(i,j)]=std::lerp(-.081f,relief(x,z)-offset,t*t*(3-2*t));
        }
        for (int j=0;j<side;++j) for (int i=0;i<side;++i) {
            const int a=std::max(0,i-1), b=std::min(side-1,i+1);
            const int c=std::max(0,j-1), d=std::min(side-1,j+1);
            float dx=(elevations[idx(b,j)]-elevations[idx(a,j)])/(axis[b]-axis[a]);
            float dz=(elevations[idx(i,d)]-elevations[idx(i,c)])/(axis[d]-axis[c]);
            const float x=axis[i], z=axis[j];
            r::ModelVertex v;
            v.pos={x,elevations[idx(i,j)],z};
            v.nrm=r::normalize(r::float3{-dx,1,-dz});
            const auto t=r::normalize(r::float3{1,dx,0});
            v.tangent={t.x,t.y,0,1};
            v.uv={x/dust.macro.tileMetresU,-z/dust.macro.tileMetresV};
            const float spacing=std::max(axis[b]-axis[a],axis[d]-axis[c])*.5f;
            auto pigment=[&](float pitch,uint32_t seed) {
                return noise(x,z,pitch,seed)*std::clamp(2.f-4*spacing/pitch,0.f,1.f);
            };
            float bed=.70f+.26f*pigment(.43f,140)+.23f*pigment(.072f,145);
            const float veins=pigment(.00072f,142)+.76f*pigment(.0029f,241);
            v.color=grey(bed+.25f*pigment(.013f,110)+.32f*veins);
            const uint32_t k=uint32_t(m.vertices.size());
            m.vertices.push_back(v);
            if (i && j)
                m.indices.insert(m.indices.end(), {k-side-1,k-1,k-side, k-side,k-1,k});
        }
        endPrimitive(m,0);
    }
    int cell(float coord) const {
        return std::clamp(int(std::upper_bound(axis.begin(),axis.end(),coord)-axis.begin())-1,0,side-2);
    }
    void scatter() {
        stones={{-.72f,-.35f,.65f,0,.28f}, {.45f,.08f,.18f,1,1.18f},
                {-.044f,-.010f,.028f,2,2.4f}, {.0046f,-.0033f,.0066f,4,.65f},
                {-.0032f,.0016f,.0033f,2,1.3f}};
        // Scaled TerraWeave prototype spaces keep the native integer lattice down
        // to the millimetre field. All merges and height queries are in metres.
        tw::RockScatterSettings s;
        s.spacingCm=100;
        s.radiusMinCm=3;
        s.radiusMaxCm=21;
        s.variants=16;
        s.densityPermille=468;
        for (float step : {1.8f,.51f,.145f,.041f,.0115f,.0032f,.0009f}) {
            s.seed+=291527;
            const float unit=step/100.f;
            const auto instances=tw::scatterRocks({-805,-805,805,805},s,
                [&](int64_t x,int64_t z) { return int32_t(std::lround(height(x*unit,z*unit)/unit)); });
            for (const auto& a:instances) {
                const float x=a.xCm*unit, z=a.zCm*unit, diam=2*a.radiusCm*unit;
                if (std::abs(x)<.20f*std::abs(z)+.74f*diam && z>0) continue;
                if (std::any_of(stones.begin(),stones.end(),[&](const Fragment& f) {
                    const float gap=.53f*(diam+f.diameter);
                    return (f.x-x)*(f.x-x)+(f.z-z)*(f.z-z)<gap*gap;
                })) continue;
                stones.push_back({x,z,diam,a.variant,float(a.yawMilliDegrees)*.00001745329252f});
            }
        }
    }
    static float mineral(r::float3 q,float pitch,uint32_t seed) {
        double k=65536./pitch;
        return float(aiverse::gen::gradNoise3(int64_t(q.x*k),int64_t(q.y*k),int64_t(q.z*k),seed))/65536.f;
    }
    // Radial chipping displaces identical positions identically, including vertices
    // duplicated at UV boundaries. The inverse Jacobian carries the original normals.
    static void chip(r::ModelVertex& v,uint32_t seed) {
        auto factor=[seed](r::float3 q) {
            return 1+.115f*mineral(q,.38f,seed)-.086f*std::abs(mineral(q,.21f,seed+7));
        };
        const auto q=v.pos;
        const float k=factor(q);
        constexpr float e=.013f;
        const r::float3 gradient=r::float3{
            factor(q+r::float3{e,0,0})-factor(q-r::float3{e,0,0}),
            factor(q+r::float3{0,e,0})-factor(q-r::float3{0,e,0}),
            factor(q+r::float3{0,0,e})-factor(q-r::float3{0,0,e})}*(.5f/e);
        v.pos=q*k;
        const auto n=v.nrm*(k+r::dot(gradient,q))-gradient*r::dot(q,v.nrm);
        v.nrm=r::normalize(n);
        const r::float3 t={v.tangent.x,v.tangent.y,v.tangent.z};
        auto tangent=r::normalize(t*k+q*r::dot(t,gradient));
        v.tangent={tangent.x,tangent.y,tangent.z,v.tangent.w};
    }
    template<class Height>
    void rockField(r::Model& m,Height&& bed,bool local) {
        r::Material breccia;
        breccia.name="Lunar breccia";
        breccia.baseColor={.314f,.303f,.293f,1};
        breccia.roughness=.91f;
        stoneMaterial(m,breccia);
        const int material=int(m.materials.size());
        m.materials.push_back(breccia);
        std::array<std::unique_ptr<r::Model>,16> variants;
        for (unsigned i=0;i<variants.size();++i) {
            tw::RockProfile p;
            p.shape=i%4==1?tw::RockShape::Slab:i%4==3?tw::RockShape::Shard:tw::RockShape::Boulder;
            p.weatheringPermille=44+23*i;
            p.heightCm=130+int(i*41%68);
            variants[i]=tw::makeRockModel(p,0xbe550+i*177);
            for (auto& vertex:variants[i]->vertices) chip(vertex,i+316);
        }
        for (size_t n=0;n<stones.size();++n) {
            const auto& f=stones[n];
            const auto& src=*variants[f.variant];
            const auto& p=src.meshes[local && n<5?0:2].primitives[0];
            float low=1e6f,high=-1e6f;
            float y=float(bed(f.x,f.z));
            const float scale=f.diameter/std::max(src.boundsMax.x-src.boundsMin.x,src.boundsMax.z-src.boundsMin.z);
            const auto rot=r::quat::axisAngle({0,1,0},f.yaw)*
                r::quat::axisAngle({1,0,0},.52f*std::sin(f.yaw+f.variant));
            const float tint=.36f+.38f*(.5f+.5f*std::sin(f.yaw*7+f.variant*13));
            for (uint32_t j=0;j<p.indexCount;++j) {
                auto v=src.vertices[src.indices[p.firstIndex+j]];
                auto q=rot.rotate(v.pos);
                v.pos=q*scale+r::float3{f.x,y,f.z};
                v.nrm=rot.rotate(v.nrm);
                auto t=rot.rotate({v.tangent.x,v.tangent.y,v.tangent.z});
                v.tangent={t.x,t.y,t.z,v.tangent.w};
                float speckle=mineral(q,.12f,771);
                float fleck=mineral(q,.39f,422);
                v.color=grey((tint+.28f*speckle+.46f*fleck)*std::clamp(.65f+q.y*2,.26f,1.f));
                float clearance=v.pos.y-float(bed(v.pos.x,v.pos.z));
                low=std::min(low,clearance);
                high=std::max(high,clearance);
                m.indices.push_back(uint32_t(m.vertices.size()));
                m.vertices.push_back(v);
            }
            if (low>=0 || high<=0) throw std::runtime_error("Lunar rock lost ground contact");
            if (!local) continue;
            // Short-range diffuse contact darkening only. No solar direction is baked.
            for (int j=cell(f.z-f.diameter);j<=cell(f.z+f.diameter);++j)
                for (int i=cell(f.x-f.diameter);i<=cell(f.x+f.diameter);++i) {
                    const float u=(axis[i]-f.x)/f.diameter, v=(axis[j]-f.z)/f.diameter;
                    auto& color=m.vertices[idx(i,j)].color;
                    color=grey(float(color&255u)/255.f*(1-.74f*std::exp(-6.f*(u*u+v*v))));
                }
        }
        endPrimitive(m,material);
    }
    bool verify() const {
        // Check the actual baked mesh before upload releases the CPU arrays.
        if (stones.size()<100 || stones.size()>1400 || model->vertices.size()>720000 ||
            height(0,0)!=0 || height(16,0)>=-.08 || model->meshes.size()!=1 ||
            model->meshes[0].primitives.size()!=2 || bare[0].macro.mode!=r::macro::MaterialMode::Off)
            return false;
        const auto& p=model->materials[0].macro;
        const auto& ground=model->meshes[0].primitives[0];
        if (!r::macro::analyticSurfaceEnabled(p) || p.maxDetail!=3 ||
            ground.vertexCount!=side*side || ground.indexCount!=6*(side-1)*(side-1)) return false;
        // Real MACRO kernel, ray in the camera-facing +Z direction (-V).
        unsigned hits=0;
        for (int j=-16;j<16;++j) for (int i=-16;i<16;++i) {
            r::macro::AnalyticSample s;
            s.lattice={i+.37f,j+.51f};
            s.toward={0,-.8f,.6f};
            s.footprintCells=.25f;
            const auto h=r::macro::intersectAnalyticGrains(p,s);
            if (h.hit) {
                ++hits;
                if (!(h.rayCells>0 && h.rayCells*s.toward.z*p.grain.cellMetres<=p.maxDisplacementMetres))
                    return false;
            }
        }
        if (hits<128) return false;
        for (uint32_t i=0;i<ground.vertexCount;++i) {
            const auto& v=model->vertices[i];
            if (!(v.nrm.y>0 && std::abs(r::length(v.nrm)-1)<1e-5f &&
                std::abs(v.pos.x-v.uv.x*p.tileMetresU)<2e-6f &&
                std::abs(v.pos.z+v.uv.y*p.tileMetresV)<2e-6f &&
                std::abs(v.tangent.x*v.nrm.x+v.tangent.y*v.nrm.y)<1e-5f)) return false;
        }
        for (uint32_t i=0;i<ground.indexCount;i+=3) {
            const auto a=model->vertices[model->indices[i]].pos;
            const auto b=model->vertices[model->indices[i+1]].pos;
            const auto c=model->vertices[model->indices[i+2]].pos;
            const auto normal=r::cross(b-a,c-a);
            if (!(normal.y>0)) return false;
            if (std::abs(a.x)<.05f && std::abs(a.z)<.05f) {
                // Pinned analytical path rejects stretched or tilted charts.
                const auto n=normal*(1/r::length(normal));
                if (std::abs(n.x/n.y)>.14f || std::abs(n.z/n.y)>.14f) return false;
                for (uint32_t j=0;j<3;++j)
                    if (r::dot(n,model->vertices[model->indices[i+j]].nrm)<.995f) return false;
            }
        }
        std::printf("regolith: analytic_hits=%u/1024 metric_uv=ok winding=ok\n",hits);
        return true;
    }
public:
    // Append to the existing landing mesh before its node and finalize().
    // Height must query the original terrain triangles by index, never a pointer
    // into the model's vertex array (the appended geometry can reallocate it).
    template<class Height>
    static size_t addBelt(r::Model& m,Height&& height) {
        if (m.meshes.size()!=1 || m.meshes[0].primitives.size()!=1 ||
            m.meshes[0].primitives[0].vertexCount!=m.vertices.size() ||
            m.meshes[0].primitives[0].indexCount!=m.indices.size())
            throw std::invalid_argument("Expected a single landing surface");
        Patch belt;
        struct Ring {int inner,outer,spacing,minRadius,maxRadius;};
        constexpr std::array<Ring,3> rings={{{17,44,230,5,45},{44,130,640,12,74},{130,320,1500,24,100}}};
        tw::RockScatterSettings s;
        s.seed=125183;
        s.densityPermille=628;
        s.variants=16;
        for (const auto& ring:rings) {
            ++s.seed;
            s.spacingCm=ring.spacing;
            s.radiusMinCm=ring.minRadius;
            s.radiusMaxCm=ring.maxRadius;
            int edge=ring.outer*100;
            const auto group=tw::scatterRocks({-edge,-edge,edge,edge},s,
                [&](int64_t x,int64_t z){return int32_t(std::lround(100*height(.01f*x,.01f*z)));});
            for (const auto& a:group) {
                float x=.01f*a.xCm,z=.01f*a.zCm,diameter=.02f*a.radiusCm;
                float r0=std::hypot(x,z);
                if (r0<ring.inner+.6f*diameter || r0>ring.outer-.6f*diameter ||
                    std::max(std::abs(x),std::abs(z))<16+.6f*diameter) continue;
                belt.stones.push_back({x,z,diameter,a.variant,float(a.yawMilliDegrees)*.00001745329252f});
            }
        }
        if (!belt.stones.empty()) belt.rockField(m,height,false);
        return belt.stones.size();
    }
    double height(double x,double z) const {
        if (elevations.empty()||std::max(std::abs(x),std::abs(z))>16) return -.08;
        const int i=cell(float(x)),j=cell(float(z));
        double u=(x-axis[i])/(axis[i+1]-axis[i]),v=(z-axis[j])/(axis[j+1]-axis[j]);
        const float h00=elevations[idx(i,j)],h01=elevations[idx(i,j+1)];
        const float h10=elevations[idx(i+1,j)],h11=elevations[idx(i+1,j+1)];
        return u+v<=1 ? h00+u*(h10-h00)+v*(h01-h00) : h11+(1-u)*(h01-h11)+(1-v)*(h10-h11);
    }
    bool prepare() {
        if (model || !r::macro::analyticSurfaceEnabled(soil())) return false;
        model=std::make_unique<r::Model>();
        model->path="genesis/lunar/regolith";
        model->batching.autoLod=false;
        model->meshes.emplace_back();
        model->vertices.reserve(525000);
        model->indices.reserve(1900000);
        terrain(*model);
        scatter();
        rockField(*model,[&](float x,float z){return height(x,z);},true);
        model->nodes.emplace_back().mesh=0;
        model->finalize();
        bare=model->materials;
        bare[0].macro={};
        std::printf("regolith: rocks=%zu vertices=%zu triangles=%zu height_min=%.6f height_max=%.6f grain_um=45..145 layout=10\n",
            stones.size(),model->vertices.size(),model->indices.size()/3,
            model->meshes[0].primitives[0].boundsMin.y,model->meshes[0].primitives[0].boundsMax.y);
        return verify();
    }
    bool init(aiverse::gfx::Device& dev) {
        if (!prepare()) return false;
        uploaded=r::uploadModel(dev,*model) && model->images[0].tex.valid() &&
            model->images[1].tex.valid() && model->images[2].tex.valid();
        if (!uploaded) shutdown(dev);
        return uploaded;
    }
    void draw(r::Renderer3D& renderer, uint64_t id, bool enableMacro=true) const {
        if (!uploaded) return;
        renderer.setMacroAutoDetail(enableMacro);
        r::ModelDraw d;
        d.model=model.get();
        d.persistentId=id;
        d.world=r::mat4::identity();
        if (!enableMacro) d.materials=&bare;
        renderer.drawModel(d);
    }
    void shutdown(aiverse::gfx::Device& dev) {
        if (model) r::releaseModel(dev,*model);
        model.reset();
        bare.clear();
        elevations.clear();
        stones.clear();
        uploaded=false;
    }
};
} // namespace lunar::regolith
