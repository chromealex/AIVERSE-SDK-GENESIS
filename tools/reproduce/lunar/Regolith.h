// GPU-TWIN: exempt — one-time cosmetic mesh authoring. MACRO shading runs in Renderer3D.
#pragma once
#include "SharedTextures.h"
#include "engine/render/MacroProjectedDetail.h"
#include "engine/game/gen/GenNoise.h"
#include "engine/render/Renderer3D.h"
#include "engine/render/TerraWeaveRockModel.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string_view>
#include <cstring>
#include <memory>
#include <map>
#include <stdexcept>
#include <vector>

namespace lunar::regolith {
namespace r = aiverse::render;
namespace tw = aiverse::terraweave;

inline r::macro::MaterialProfile soil() {
    using namespace r::macro;
    auto p = microstructurePreset(MicrostructurePreset::Sand);
    p.tileMetresU = p.tileMetresV = 3.2768f;
    p.maxDisplacementMetres = .000020f;
    p.grain.layoutVersion = 10; // overlapping, oriented, faceted sites
    p.grain.seed = 0x9aca1abc;
    p.grain.cellMetres = .000025f;
    p.grain.minDiameter = .000010f;
    p.grain.maxDiameter = .000045f;
    p.grain.maxHeight = .000010f;
    p.grain.microShadowStrength = .35f;
    p.appearance.strength = .70f;
    p.appearance.firstScaleMetres = .0008f;
    p.appearance.maxOctaves = 6;
    p.appearance.persistence = .50f;
    p.appearance.chroma = .075f;
    p.appearance.grainMix = .90f;
    p.density = .98f;
    return p;
}

// Do not let a broad draw crossing the eye plane promote a whole
// landscape to analytic grains. Use the engine mask on output pixels,
// allowing twice the target pixel density for the nearer foreground.
// GPU-TWIN: exempt — view-level material selection for Renderer3D.
inline bool resolveGrains(double distance,double fovY,int height) {
    const double density=height/(distance*std::tan(fovY*.5));
    return (r::macro::projectedDetailMask(soil(),density,0,0)&r::macro::screenDetailGrains)!=0;
}
inline void appearanceOnly(std::vector<r::Material>& materials) {
    for (auto& m:materials)
        if (m.macro.mode!=r::macro::MaterialMode::Off) m.macro.maxDetail=1;
}
struct Fragment {
    float x, z, diameter;
    unsigned variant;
    float yaw;
};

class Patch {
public:
    // Smoothly grade the triangulation from the terminal focus to the STRATA apron.
    static constexpr int half = 256, side = half*2+1;
    std::array<float,side> axis{};
    std::vector<float> elevations;
    std::unique_ptr<r::Model> model;
    std::vector<r::Material> bare,appearance;
    std::vector<Fragment> stones;
    // Undetailed stones of a local field draw their finest model out to this
    // radius when larger than the given diameters (a site patch widens it).
    float detailRadius=1,detailLarge=.1f,detailMid=.1f;
    bool contactDarkening=true;   // a site patch darkens its own grid
    std::vector<r::Material> regional;
    // Faded overlays keep their own material per map parity. Two adjacent
    // levels can be layered in one frame and both stay alive until render.
    std::array<std::vector<r::Material>,2> previous;
    int chartBase=-1,chartCount=0;
    bool uploaded = false;
    struct FragmentBatch {
        size_t begin=0,end=0;
        float largest=0;
        std::unique_ptr<r::Model> mesh;
        std::vector<r::Material> bare,appearance;
    };
    std::vector<FragmentBatch> fragments;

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
        // Preserve the terminal terrain, then extend the low-frequency
        // slopes under the scatter beyond the foreground. Suppress octaves
        // too short for the graded spacing at the patch boundary.
        const float u=std::clamp((radius-.75f)*.8f,0.f,1.f);
        float coarse=.086f*noise(x,z,2.1f,985)+.041f*noise(x,z,1.14f,699);
        coarse+=.027f*noise(x,z,.51f,561)*std::clamp(2.f-.20f*radius,0.f,1.f);
        // Shallow hollows and ejecta rims on a larger, nonrepeating grid.
        for (int band=0;band<3;++band) {
            const float pitch=band==0?2.45f:band==1?1.12f:.52f;
            const int a=int(std::floor(x/pitch)), b=int(std::floor(z/pitch));
            const uint32_t bits=aiverse::gen::hashCoords(a,b,band,6511);
            const float cx=(a+.28f+.42f*float(bits&255u)/255)*pitch;
            const float cz=(b+.28f+.42f*float((bits>>8)&255u)/255)*pitch;
            const float r=(.068f+.11f*float((bits>>16)&255u)/255)*pitch;
            const float t=std::hypot(x-cx,z-cz)/r;
            if (t>1.55f) continue;
            const float rim=(t-1)*4.3f;
            coarse+=.32f*r*(.30f*std::exp(-rim*rim)-std::max(0.f,1-t*t));
        }
        return h*.17f+.057f*std::tanh(coarse/.057f)*u*u*(3-2*u);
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
public:
    // Inside the close-up material range, a local metric tile replaces
    // the common landing map. Spatial AA stays in the native HDR pass.
    // The pinned MACRO pipeline also requires a resident tangent-space normal map.
    static r::Image substrate() {
        r::Image image;
        // Preserve the original 0.8 mm texel spacing. Evaluate the broad
        // signal on its own coarser lattice and interpolate in metres.
        constexpr int m=1024, n=4*m;
        image.name="Lunar aggregate normal";
        image.width=image.height=n;
        // One 32-bit height per eventual RGBA texel. Use byte copies so
        // float lifetimes and alignment never depend on the image allocator.
        static_assert(sizeof(float)==4);
        image.rgba.resize(size_t(n)*n*4);
        auto pixel=[&](int i,int j) {
            return image.rgba.data()+4*(((j+n)%n)*n+(i+n)%n);
        };
        auto store=[&](int i,int j,float h) { std::memcpy(pixel(i,j),&h,sizeof h); };
        std::vector<float> fine(m*m),coarse(m*m);
        auto index=[](int i,int j) {return ((j+m)%m)*m+(i+m)%m;};
        for (int j=0;j<m;++j) for (int i=0;i<m;++i) {
            const float u=float(i)/m,v=float(j)/m;
            const float s=u*u*(3-2*u), t=v*v*(3-2*v);
            auto periodic=[&](auto field) {
                return std::lerp(std::lerp(field(i,j),field(i-m,j),s),
                                 std::lerp(field(i,j-m),field(i-m,j-m),s),t);
            };
            fine[index(i,j)]=periodic([](float x,float z) {
                return 3.8f*noise(x,z,38,53)+1.62f*noise(x,z,14,965)+
                       .95f*noise(x,z,6,290)+.5f*noise(x,z,2.1f,883);
            });
            coarse[index(i,j)]=periodic([](float x,float z) {
                return 44.f*noise(x,z,96,713)+20.f*noise(x,z,41,196)+
                       11.f*noise(x,z,19,938)+6.f*noise(x,z,9,688);
            });
        }
        for (int j=0;j<n;++j) for (int i=0;i<n;++i) {
            const int x=i/4,z=j/4;
            const float u=(i%4)*.25f,v=(j%4)*.25f;
            auto row=[&](int k) {return std::lerp(coarse[index(x,k)],coarse[index(x+1,k)],u);};
            store(i,j,fine[index(i,j)]+std::lerp(row(z),row(z+1),v));
        }
        // Bowl-and-rim impressions in the same tangent chart as the aggregate.
        // Deposit through wrapping edges before differentiating the height.
        auto random=[](int i,int axis) {
            return float(aiverse::gen::hashCoords(i,axis,0,41273)>>8)*(1.f/16777216);
        };
        for (int i=0;i<760;++i) {
            const float cx=n*random(i,1),cy=n*random(i,2);
            // Varied shallow depressions break up the fines. A sparse,
            // irregular lip leaves space for tread ridges in grazing light.
            const float radius=4.f/(.073f+.93f*random(i,3));
            const float aspect=.78f+.45f*random(i,4);
            const float depth=.07f+.16f*random(i,5);
            const float skew=.42f*(random(i,6)-.5f);
            const int r=int(std::ceil(1.6f*radius));
            for (int y=int(cy)-r;y<=int(cy)+r;++y)
                for (int x=int(cx)-r;x<=int(cx)+r;++x) {
                    const float u=x-cx,v=y-cy;
                    const float t=std::hypot(u+skew*v,aspect*v)/radius;
                    if (t>1.6f) continue;
                    const float rim=(t-1)*4.5f;
                    float h;
                    std::memcpy(&h,pixel(x,y),sizeof h);
                    h+=depth*radius*(.20f*std::exp(-rim*rim)-std::max(0.f,1-t*t));
                    store(x,y,h);
                }
        }
        auto encode=[](float f){ return uint8_t(std::lround(127.5f*(1+f))); };
        // Save row zero for the wrapped lower derivative. Every iteration
        // snapshots the current row before replacing it with encoded normals.
        std::vector<float> first(n),previous(n),current(n),next(n);
        auto copyRow=[&](int j,auto& row) { std::memcpy(row.data(),pixel(0,j),n*sizeof(float)); };
        copyRow(0,first);
        copyRow(n-1,previous);
        current=first;
        for (int j=0;j<n;++j) {
            if (j+1==n) next=first;
            else copyRow(j+1,next);
            for (int i=0;i<n;++i) {
                const auto v=r::normalize(r::float3{current[(i+n-1)%n]-current[(i+1)%n],
                                                    previous[i]-next[i],2});
                auto* out=pixel(i,j);
                out[0]=encode(v.x); out[1]=encode(v.y); out[2]=encode(v.z); out[3]=255;
            }
            previous.swap(current);
            current.swap(next);
        }
        return image;
    }
    // The one resident copy of that map, for every patch and ring.
    static r::Image aggregate() {
        return shared::Library::get().reference("aggregate",0,[] {
            std::vector<r::Image> all;
            all.push_back(substrate());
            return all;
        });
    }
public:
    // Graded fragments embedded in a darker matrix on the TerraWeave box chart.
    // The coarser fracture planes below are continuous through box-chart seams.
    static std::vector<r::Image> breccia() {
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
        std::vector<r::Image> all;
        all.push_back(std::move(colour));
        all.push_back(std::move(normal));
        return all;
    }
    static void stoneMaterial(r::Model& m, r::Material& mat) {
        mat.baseTex=int(m.images.size());
        m.images.push_back(shared::Library::get().reference("breccia",0,breccia));
        mat.normalTex=int(m.images.size());
        m.images.push_back(shared::Library::get().reference("breccia",1,breccia));
    }
    void terrain(r::Model& m) {
        r::Material dust;
        dust.name = "Lunar fines";
        dust.macro = soil();
        dust.normalTex = 0;
        m.images.push_back(aggregate());
        dust.roughness = .96f;
        dust.baseColor = {.167f,.156f,.145f,1};
        m.materials.push_back(dust);
        for (int i=0;i<side;++i)
            axis[i] = float(16.*std::sinh(8.7*(i-half)/half)/std::sinh(8.7));
        const float offset = relief(0,0);
        elevations.resize(side*side);
        for (int j=0;j<side;++j) for (int i=0;i<side;++i) {
            const float x=axis[i], z=axis[j];
            // Sink the edge into the outer mesh. A radial skirt keeps the
            // corners below its surface even with the irregular triangulation.
            const float t=std::clamp((15.6f-std::hypot(x,z))/2.8f,0.f,1.f);
            elevations[idx(i,j)]=std::lerp(-.020f,relief(x,z)-offset,t*t*(3-2*t));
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
        // The entire rim must pass beneath the apron before the square edge.
        for (int i=0;i<side;++i)
            for (int edge : {0,side-1})
                if (elevations[idx(i,edge)]!=-.020f || elevations[idx(edge,i)]!=-.020f)
                    throw std::runtime_error("Lunar substrate seam");
        endPrimitive(m,0);
    }
    int cell(float coord) const {
        return std::clamp(int(std::upper_bound(axis.begin(),axis.end(),coord)-axis.begin())-1,0,side-2);
    }
    // One world-space lattice crosses the landing/close-up ownership radius.
    // Acceptance never depends on mount order, camera, mesh resolution or height
    // quantization. Sample the owner's actual triangle only when placing a rock.
    static constexpr float seam=15.05f;
    static bool inner(const Fragment& f) {return std::hypot(f.x,f.z)<seam;}
    void scatter(bool local) {
        stones={{-.72f,-.35f,.65f,0,.28f}, {.45f,.08f,.18f,1,1.18f},
                {-.044f,-.010f,.028f,2,2.4f}, {.0046f,-.0033f,.0066f,4,.65f},
                {-.0032f,.0016f,.0033f,2,1.3f}};
        tw::RockScatterSettings s;
        s.spacingCm=100;
        s.radiusMinCm=3;
        s.radiusMaxCm=21;
        s.variants=16;
        s.densityPermille=468;
        for (float step : {1.8f,.51f,.145f,.041f,.0115f,.0032f,.0009f}) {
            s.seed+=291527;
            const float unit=step/100.f;
            const int edge=step>1.f?2450:step>.5f?3800:805;
            const auto group=tw::scatterRocks({-edge,-edge,edge,edge},s,
                [](int64_t,int64_t) {return 0;});
            for (const auto& a:group) {
                const float x=a.xCm*unit, z=a.zCm*unit, diam=2*a.radiusCm*unit;
                if (std::abs(x)<.20f*std::abs(z)+.74f*diam && z>0 && step<.5f) continue;
                // Stagger the end of the fine scatter instead of a visible ring.
                float radius=std::hypot(x,z);
                if (step>1 && radius+.6f*diam>44) continue;
                if (step<1 && step>.5f && radius>13+6*(a.key%1024)/1024.f) continue;
                if (std::any_of(stones.begin(),stones.end(),[&](const Fragment& f) {
                    const float gap=.53f*(diam+f.diameter);
                    return (f.x-x)*(f.x-x)+(f.z-z)*(f.z-z)<gap*gap;
                })) continue;
                stones.push_back({x,z,diam,a.variant,float(a.yawMilliDegrees)*.00001745329252f});
            }
        }
        std::erase_if(stones,[&](const Fragment& f){return inner(f)!=local;});
    }
    static float mineral(r::float3 q,float pitch,uint32_t seed) {
        double k=65536./pitch;
        return float(aiverse::gen::gradNoise3(int64_t(q.x*k),int64_t(q.y*k),int64_t(q.z*k),seed))/65536.f;
    }
    // Gradient noise is zero on every lattice point, so a thin band around its
    // zero set put a crack and a dark vein through a square grid of points and
    // close stones read as a checkerboard. A second field on a rotated, shifted
    // lattice moves the zero set off both grids.
    static float fissure(r::float3 q,float pitch,uint32_t seed) {
        const r::float3 turned{.36f*q.x+.48f*q.y-.80f*q.z+.137f*pitch,
                               -.80f*q.x+.60f*q.y+.291f*pitch,
                               .48f*q.x+.64f*q.y+.60f*q.z-.413f*pitch};
        return .8f*mineral(q,pitch,seed)+.6f*mineral(turned,pitch*.73f,seed+59);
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
    static r::macro::MaterialProfile crystals() {
        using namespace r::macro;
        auto p=microstructurePreset(MicrostructurePreset::Sand);
        p.tileMetresU=p.tileMetresV=.0032f;
        p.grain.layoutVersion=10;
        p.grain.seed=0xd1512c;
        p.grain.cellMetres=.000040f;
        p.grain.minDiameter=.000028f;
        p.grain.maxDiameter=.000058f;
        p.grain.maxHeight=.000013f;
        p.grain.microShadowStrength=.61f;
        p.maxDisplacementMetres=.000015f;
        p.appearance.firstScaleMetres=.00024f;
        p.appearance.strength=.6f;
        p.appearance.grainMix=.76f;
        p.appearance.chroma=.08f;
        p.appearance.roughnessVariation=.33f;
        p.density=.81f;
        return p;
    }
    // Facets of a subdivided specimen keep their own flat chart normal (the
    // analytic MACRO path accepts only 5.7 degrees of bending), so a stone that
    // fills much of the frame shades as a mosaic of squares unless its facets
    // shrink with its coverage. Only a handful of stones take 6 or 8.
    static int split(float coverage,float distance) {
        if (coverage>.55f) return 8;
        if (coverage>.38f) return 6;
        if ((coverage>.12f && distance<.012f) || coverage>.33f) return 4;
        return coverage>.065f ? 2 : 1;
    }
    // Subdivide close specimens in prototype space once, with shared-edge
    // chipping. These triangles never switch LOD during the approach.
    static void facets(r::Model& m,const Fragment& f,const r::Model& src,
                       const r::Primitive& p,r::quat rotation,float scale,float y,float tint,int split) {
        const auto origin=r::float3{f.x,y,f.z};
        const auto seed=271+f.variant;
        auto sample=[&](r::float3 q) {
            float crack=std::max(0.f,1.f-8.f*std::abs(fissure(q,.25f,seed+1)));
            return q*(1+.024f*mineral(q,.088f,seed)-.009f*crack);
        };
        auto emit=[&](r::float3 a,r::float3 b,r::float3 c) {
            const auto edge=rotation.rotate(b-a), sideVector=rotation.rotate(c-a);
            const auto cross=r::cross(edge,sideVector);
            const auto n=cross*(1.f/r::length(cross));
            const auto ax=std::abs(n.x),ay=std::abs(n.y),az=std::abs(n.z);
            const auto major=ay>=ax && ay>=az?r::float3{0,n.y>0?1.f:-1.f,0}:
                ax>=az?r::float3{n.x>0?1.f:-1.f,0,0}:r::float3{0,0,n.z>0?1.f:-1.f};
            const auto ref=major.x==0?r::float3{1,0,0}:r::float3{0,0,1};
            const auto u=r::normalize(ref-n*r::dot(ref,n)), w=r::cross(n,u);
            const auto mid=rotation.rotate(a+b+c)*(scale/3.f);
            const auto offsetU=r::dot(mid,ref-u),offsetV=r::dot(mid,r::cross(major,ref)-w);
            for (auto v:{a,b,c}) {
                const auto q=rotation.rotate(v);
                r::ModelVertex vertex;
                const auto relative=q*scale;
                vertex.pos=relative+origin;
                // Round edges towards a smooth direction only within the angular
                // acceptance cone of the physical chart (dot > .995).
                const auto slope=q-n*r::dot(q,n);
                vertex.nrm=r::normalize(n+slope*std::min(.39f,.091f/(r::length(slope)+1e-5f)));
                const auto t=r::normalize(u-vertex.nrm*r::dot(u,vertex.nrm));
                vertex.tangent={t.x,t.y,t.z,1};
                // Exact orthogonal chart per facet for the native analytical path.
                vertex.uv={(r::dot(relative,u)+offsetU)/crystals().tileMetresU,
                           (r::dot(relative,w)+offsetV)/crystals().tileMetresV};
                const float vein=std::abs(fissure(v,.25f,seed+1));
                const float clast=std::clamp(4.f*(mineral(q,.15f,771)-.23f),0.f,1.f);
                const float luma=tint+.43f*mineral(q,.38f,422)+.30f*clast-
                    .25f*std::max(0.f,1-8*vein)+.20f*mineral(q,.082f,seed);
                vertex.color=grey(luma*std::clamp(.65f+q.y*2,.26f,1.f));
                m.indices.push_back(uint32_t(m.vertices.size()));
                m.vertices.push_back(vertex);
            }
        };
        for (uint32_t j=0;j<p.indexCount;j+=3) {
            auto corner=[&](int k)->const r::ModelVertex& {return src.vertices[src.indices[p.firstIndex+j+k]];};
            const auto& a=corner(0); const auto& b=corner(1); const auto& c=corner(2);
            auto at=[&](int i,int k) {
                const float u=float(split-i-k)/split,v=float(i)/split,w=float(k)/split;
                const auto point=a.pos*u+b.pos*v+c.pos*w;
                // Project the interpolant towards its three parent tangent
                // planes. An edge sample depends only on the two shared corners.
                auto retreat=[&](const r::ModelVertex& vertex) {
                    return vertex.nrm*r::dot(vertex.nrm,point-vertex.pos);
                };
                return sample(point-(retreat(a)*u+retreat(b)*v+retreat(c)*w)*.66f);
            };
            for (int i=0;i<split;++i) for (int k=0;i+k<split;++k) {
                const auto v10=at(i+1,k),v01=at(i,k+1);
                emit(at(i,k),v10,v01);
                if (i+k+1<split) emit(v10,at(i+1,k+1),v01);
            }
        }
    }
    // CPU-only immutable prototypes, shared across landing sites and workers.
    // Position, local bed height and contact shading remain patch-dependent.
    static const auto& rockVariants() {
        static const auto shapes=[] {
            std::array<std::unique_ptr<r::Model>,16> variants;
            for (unsigned i=0;i<variants.size();++i) {
                tw::RockProfile p;
                p.shape=i%4==1?tw::RockShape::Slab:i%4==3?tw::RockShape::Shard:tw::RockShape::Boulder;
                p.weatheringPermille=44+23*i;
                p.heightCm=130+int(i*41%68);
                variants[i]=tw::makeRockModel(p,0xbe550+i*177);
                // TerraWeave emits one vertex per triangle corner. Weld only
                // within a single projection chart and LOD. Retain the UV,
                // position, normal and handedness seams and reconstruct the
                // common tangents before deforming the prototype.
                auto& rock=*variants[i];
                auto original=std::move(rock.vertices);
                rock.vertices.clear();
                for (auto& mesh:rock.meshes) {
                    auto& prim=mesh.primitives.front();
                    std::map<std::array<float,9>,uint32_t> ids;
                    prim.firstVertex=uint32_t(rock.vertices.size());
                    for (size_t j=prim.firstIndex;j<size_t(prim.firstIndex)+prim.indexCount;++j) {
                        auto& id=rock.indices[j];
                        const auto& v=original[id];
                        const std::array<float,9> key{v.pos.x,v.pos.y,v.pos.z,v.nrm.x,v.nrm.y,
                                                       v.nrm.z,v.uv.x,v.uv.y,v.tangent.w};
                        auto [it,inserted]=ids.emplace(key,uint32_t(rock.vertices.size()));
                        if (inserted) rock.vertices.push_back(v);
                        id=it->second;
                    }
                    prim.vertexCount=uint32_t(rock.vertices.size())-prim.firstVertex;
                }
                r::generateTangents(rock.vertices,rock.indices,0,uint32_t(rock.indices.size()));
                for (auto& vertex:rock.vertices) chip(vertex,i+316);
            }
            return variants;
        }();
        return shapes;
    }
    static bool detailed(const Fragment& f) {
        return std::hypot(f.x,f.z)<=.080f && f.diameter>=.00022f;
    }
    struct Layout { unsigned level; int subdivisions; };
    Layout rockLayout(const Fragment& f,bool local) const {
        const float distance=std::hypot(f.x,f.z);
        if (local && detailed(f)) {
            const float coverage=f.diameter/std::max(.02f,distance);
            const bool close=distance<.018f && coverage>.065f;
            return {(close || coverage>.115f) ? 0u : coverage>.045f ? 1u : 2u,
                    split(coverage,distance)};
        }
        return {local && distance<detailRadius ? (f.diameter>detailLarge ? 0u :
                    f.diameter>detailMid ? 1u : 2u) : 2u,0};
    }
    // Allocate the combined field once. Faceted grains have a separate
    // tangent chart per triangle, all other rocks share prototype corners.
    void reserveField(r::Model& m,size_t vertices,size_t indices) const {
        for (const auto& f:stones) {
            const auto [level,n]=rockLayout(f,true);
            const auto& p=rockVariants()[f.variant]->meshes[level].primitives[0];
            vertices+=n ? size_t(p.indexCount)*n*n : p.vertexCount;
            indices+=n ? size_t(p.indexCount)*n*n : p.indexCount;
        }
        m.vertices.reserve(vertices);
        m.indices.reserve(indices);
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
        const auto& variants=rockVariants();
        // All sufficiently large stones in the final field, including the
        // foreground and the far side of the footprint, keep their geometry
        // and native MACRO material for the entire shot. No camera-driven swaps.
        auto first=std::stable_partition(stones.begin(),stones.end(),[&](const Fragment& f) {
            return !local || !detailed(f);
        });
        if (local) std::printf("regolith: macro_rocks=%zu\n",size_t(stones.end()-first));
        for (auto it=stones.begin();it!=stones.end();++it) {
            if (it==first) {
                if (it!=stones.begin()) endPrimitive(m,material);
                breccia.name="Lunar breccia inclusions";
                breccia.macro=crystals();
                breccia.normalScale=.82f;
                m.materials.push_back(breccia);
            }
            const auto& f=*it;
            const auto& src=*variants[f.variant];
            const auto [level,subdivisions]=rockLayout(f,local);
            const bool detail=subdivisions>0;
            const auto& p=src.meshes[level].primitives[0];
            float low=1e6f,high=-1e6f;
            float y=float(bed(f.x,f.z));
            const float scale=f.diameter/std::max(src.boundsMax.x-src.boundsMin.x,src.boundsMax.z-src.boundsMin.z);
            const auto rot=r::quat::axisAngle({0,1,0},f.yaw)*
                r::quat::axisAngle({1,0,0},.52f*std::sin(f.yaw+f.variant));
            const float tint=.36f+.38f*(.5f+.5f*std::sin(f.yaw*7+f.variant*13));
            const auto begin=m.vertices.size();
            if (detail) facets(m,f,src,p,rot,scale,y,tint,subdivisions);
            else for (uint32_t j=0;j<p.vertexCount;++j) {
                auto v=src.vertices[p.firstVertex+j];
                auto q=rot.rotate(v.pos);
                v.pos=q*scale+r::float3{f.x,y,f.z};
                v.nrm=rot.rotate(v.nrm);
                auto t=rot.rotate({v.tangent.x,v.tangent.y,v.tangent.z});
                v.tangent={t.x,t.y,t.z,v.tangent.w};
                float speckle=mineral(q,.12f,771);
                float fleck=mineral(q,.39f,422);
                v.color=grey((tint+.28f*speckle+.46f*fleck)*std::clamp(.65f+q.y*2,.26f,1.f));
                m.vertices.push_back(v);
            }
            if (!detail) for (uint32_t j=0;j<p.indexCount;++j)
                m.indices.push_back(uint32_t(begin)+src.indices[p.firstIndex+j]-p.firstVertex);
            for (size_t k=begin;k<m.vertices.size();++k) {
                const auto& v=m.vertices[k];
                float clearance=v.pos.y-float(bed(v.pos.x,v.pos.z));
                low=std::min(low,clearance);
                high=std::max(high,clearance);
            }
            if (low>=0 || high<=0) throw std::runtime_error("Lunar rock lost ground contact");
            if (!local) continue;
            if (!contactDarkening) continue;
            shadowContact(m,f);
        }
        endPrimitive(m,first!=stones.end()?material+1:material);
    }
    void shadowContact(r::Model& m,const Fragment& f) const {
        // Short-range diffuse contact darkening only. No solar direction is baked.
        for (int j=cell(f.z-f.diameter);j<=cell(f.z+f.diameter);++j)
            for (int i=cell(f.x-f.diameter);i<=cell(f.x+f.diameter);++i) {
                const float u=(axis[i]-f.x)/f.diameter, v=(axis[j]-f.z)/f.diameter;
                auto& color=m.vertices[idx(i,j)].color;
                color=grey(float(color&255u)/255.f*(1-.74f*std::exp(-6.f*(u*u+v*v))));
            }
    }
    static bool checkFacets(const r::Model& mesh,const std::vector<r::Material>& plain) {
        // Check the actual per-facet physical chart. The engine rejects
        // stretched or tilted charts in its analytic fragment path.
        const auto& rock=mesh.meshes[0].primitives.back();
        const auto& mineralProfile=mesh.materials[rock.material].macro;
        if (!r::macro::analyticSurfaceEnabled(mineralProfile) ||
            plain[rock.material].macro.mode!=r::macro::MaterialMode::Off || !rock.indexCount) return false;
        for (uint32_t i=0;i<rock.indexCount;i+=3) {
            auto vertex=[&](uint32_t k)->const r::ModelVertex& {
                return mesh.vertices[mesh.indices[rock.firstIndex+i+k]];
            };
            const auto& v=vertex(0);
            const auto normal=r::cross(vertex(1).pos-v.pos,vertex(2).pos-v.pos);
            const float length=r::length(normal);
            if (!(length>0)) return false;
            for (uint32_t k=0;k<3;++k) {
                const auto& a=vertex(k);
                const auto& b=vertex((k+1)%3);
                const float surface=r::length(b.pos-a.pos);
                const float chart=std::hypot((b.uv.x-a.uv.x)*mineralProfile.tileMetresU,
                                             (b.uv.y-a.uv.y)*mineralProfile.tileMetresV);
                if (!(std::abs(surface-chart)<surface*.005f && r::dot(normal,a.nrm)>.995f*length))
                    return false;
            }
        }
        return true;
    }
    bool verify() const {
        // Check the actual baked mesh before upload releases the CPU arrays.
        if (stones.size()<100 || stones.size()>2100 || model->vertices.size()>1700000 ||
            height(0,0)!=0 || height(16,0)>=-.019 || height(0,16)>=-.019 || model->meshes.size()!=1 ||
            model->meshes[0].primitives.size()!=(fragments.empty()?3u:2u) || bare[0].macro.mode!=r::macro::MaterialMode::Off)
            return false;
        if (fragments.empty() && !checkFacets(*model,bare)) return false;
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
        belt.scatter(false);
        struct Ring {int inner,outer,spacing,minRadius,maxRadius;};
        constexpr std::array<Ring,2> rings={{{44,130,640,12,74},{130,320,1500,24,100}}};
        tw::RockScatterSettings s;
        s.seed=125184;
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
    bool prepare() { return prepare(false); }
    bool prepare(bool deferred) {
        if (model || !r::macro::analyticSurfaceEnabled(soil())) return false;
        model=std::make_unique<r::Model>();
        model->path="genesis/lunar/regolith";
        model->batching.autoLod=false;
        model->meshes.emplace_back();
        scatter(true);
        std::vector<Fragment> close;
        if (deferred) {
            const auto first=std::stable_partition(stones.begin(),stones.end(),[](const auto& f){return !detailed(f);});
            close.assign(first,stones.end());
            stones.erase(first,stones.end());
        }
        reserveField(*model,side*side,6*(side-1)*(side-1));
        terrain(*model);
        rockField(*model,[&](float x,float z){return height(x,z);},true);
        // Keep contact shading and the exact original ordering of all
        // triangles. Separate contiguous batches where the largest remaining
        // diameter drops by at least a factor of two.
        for (size_t i=0;i<close.size();) {
            FragmentBatch batch;
            batch.begin=stones.size();
            size_t end=i;
            for (size_t k=i;k<close.size();++k) batch.largest=std::max(batch.largest,close[k].diameter);
            for (size_t k=i;k<close.size();++k) if (close[k].diameter>.5f*batch.largest) end=k+1;
            // Limit the transient CPU copy during a first upload.
            if (batch.largest>.012f) {
                end=i+1;
                batch.largest=close[i].diameter;
            }
            for (;i<end;++i) {
                shadowContact(*model,close[i]);
                stones.push_back(close[i]);
            }
            batch.end=stones.size();
            fragments.push_back(std::move(batch));
        }
        model->nodes.emplace_back().mesh=0;
        model->finalize();
        appearance=model->materials;
        appearanceOnly(appearance);
        bare=model->materials;
        bare[0].macro={};
        if (bare.size()>2) bare[2].macro={};
        std::printf("regolith: rocks=%zu vertices=%zu triangles=%zu height_min=%.6f height_max=%.6f grain_um=10..45 layout=10\n",
            stones.size(),model->vertices.size(),model->indices.size()/3,
            model->meshes[0].primitives[0].boundsMin.y,model->meshes[0].primitives[0].boundsMax.y);
        return verify();
    }
    void refreshCharts(const r::Model* ground) {
        if (!ground || !model || chartBase<0) return;
        if (ground->images.size()!=size_t(chartCount)) throw std::runtime_error("Lunar atlas slot count changed");
        bool changed=false;
        for (size_t i=0;i<ground->images.size();++i) {
            const auto& src=ground->images[i];
            auto& dst=model->images[size_t(chartBase)+i];
            changed|=dst.tex!=src.tex || dst.width!=src.width || dst.height!=src.height ||
                     dst.gpuNormalXY!=src.gpuNormalXY || dst.gpuCompressed!=src.gpuCompressed;
            dst.tex=src.tex;
            dst.borrowedTexture=true;
            dst.width=src.width;
            dst.height=src.height;
            dst.gpuCompressed=src.gpuCompressed;
            dst.gpuNormalXY=src.gpuNormalXY;
        }
        if (changed) model->markMaterialChanged();
    }
    bool buildFragments(FragmentBatch& batch) const {
        Patch part;
        part.contactDarkening=false;
        part.stones.assign(stones.begin()+batch.begin,stones.begin()+batch.end);
        auto m=std::make_unique<r::Model>();
        m->path="genesis/lunar/fragments/"+std::to_string(batch.begin);
        m->batching.autoLod=false;
        m->meshes.emplace_back();
        part.reserveField(*m,0,0);
        part.rockField(*m,[&](float x,float z){return height(x,z);},true);
        m->nodes.emplace_back().mesh=0;
        m->finalize();
        batch.appearance=m->materials;
        appearanceOnly(batch.appearance);
        batch.bare=m->materials;
        batch.bare.back().macro={};
        if (!checkFacets(*m,batch.bare)) return false;
        batch.mesh=std::move(m);
        return true;
    }
    bool updateFragments(aiverse::gfx::Device& dev,double distance,double fovY,int h,int samples) {
        if (fragments.empty()) return true;
        if (!uploaded || !(distance>0 && fovY>0 && fovY<3.14) || h<=0 || samples<=0) return false;
        // Project the whole diameter at the closest side of the 8 cm field.
        // Allow 25% for aspect of the tilted specimens and the view angle.
        const double scale=1.25*h*samples/(2*std::tan(.5*fovY)*std::max(.001,distance-.12));
        for (auto& batch:fragments) {
            const double coverage=batch.largest*scale;
            if (batch.mesh && coverage<.18) {
                r::releaseModel(dev,*batch.mesh);
                batch.mesh.reset();
            } else if (!batch.mesh && coverage>=.30) {
                if (!buildFragments(batch)) return false;
                const size_t bytes=batch.mesh->vertices.size()*sizeof(r::ModelVertex)+batch.mesh->indices.size()*sizeof(uint32_t);
                if (!shared::Library::get().upload(dev,*batch.mesh)) return false;
                std::printf("Lunar fragments: count=%zu diameter=%.7g bytes=%zu\n",
                            batch.end-batch.begin,batch.largest,bytes);
            }
        }
        return true;
    }
    bool init(aiverse::gfx::Device& dev, const r::Model* ground=nullptr,bool deferred=false) {
        if (ground && (ground->materials.empty() || ground->images.empty())) return false;
        const char* eager=std::getenv("GENESIS_LUNAR_EAGER_FRAGMENTS");
        if (!prepare(deferred && !(eager && std::string_view(eager)=="1"))) return false;
        // Only upload owned geometry and shared local textures. Regional
        // slots may still be empty while the next atlas pair is in flight.
        uploaded=shared::Library::get().upload(dev,*model) && model->images[0].tex.valid() &&
            model->images[1].tex.valid() && model->images[2].tex.valid();
        if (!uploaded) { shutdown(dev); return false; }
        if (ground) {
            chartBase=int(model->images.size());
            chartCount=int(ground->images.size());
            model->images.resize(size_t(chartBase)+chartCount);
            refreshCharts(ground);
            regional=bare;
            regional.front()=ground->materials.front();
            regional.front().macro={};
        }
        return true;
    }
    void draw(r::Renderer3D& renderer, uint64_t id, bool enableMacro=true,float units=1,
              int level=-1,float gain=.17f,float alpha=1,float lift=0,bool grains=true) {
        if (!uploaded) return;
        enableMacro=enableMacro && units==1 && level<0;
        r::ModelDraw d;
        d.model=model.get();
        d.persistentId=id;
        d.world=r::mat4::scale({units,units,units});
        // Transparent draws are sorted by the distance of their bounds.
        // A lift of a few micrometres puts a later overlay deterministically
        // nearer to the camera, which always looks down on the patch.
        if (lift>0) d.world=r::mat4::translate({0,lift*units,0})*d.world;
        if (alpha<1) {
            d.tint.w=alpha;
            d.primitiveMaterialFilter=0;
        }
        if (level>=0) {
            if (chartBase<0 || level>=chartCount/2)
                throw std::runtime_error("Lunar landing map unavailable");
            auto& materials=alpha<1 ? previous[level&1] : regional;
            if (materials.empty()) materials=regional;
            auto& m=materials.front();
            m.baseTex=chartBase+2*level;
            m.normalTex=m.baseTex+1;
            // Undo the local north-positive metric UV, reconstruct the shared
            // east/south chart and compensate the fines' .70 vertex tint.
            const float scale=std::ldexp(soil().tileMetresU/196608.f,level);
            m.uvOffset={.5f,.5f};
            m.uvScale={scale,-scale};
            m.baseColor={gain/.70f,gain/.70f,gain/.70f,1};
            d.materials=&materials;
        } else if (!enableMacro) d.materials=&bare;
        else if (!grains) d.materials=&appearance;
        renderer.drawModel(d);
        if (alpha<1) return; // the transparent overlays draw soil only
        for (auto& batch:fragments) if (batch.mesh) {
            d.model=batch.mesh.get();
            d.materials=!enableMacro ? &batch.bare : grains ? nullptr : &batch.appearance;
            d.persistentId=id^(1ull<<48)^uint64_t(batch.begin);
            renderer.drawModel(d);
        }
    }
    void shutdown(aiverse::gfx::Device& dev) {
        for (auto& batch:fragments) if (batch.mesh) r::releaseModel(dev,*batch.mesh);
        fragments.clear();
        if (model) r::releaseModel(dev,*model);
        model.reset();
        bare.clear();
        appearance.clear();
        regional.clear();
        for (auto& m:previous) m.clear();
        chartBase=-1;
        chartCount=0;
        elevations.clear();
        stones.clear();
        uploaded=false;
    }
};
} // namespace lunar::regolith
