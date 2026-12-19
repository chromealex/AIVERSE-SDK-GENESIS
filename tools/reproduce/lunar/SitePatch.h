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
#include "Sites.h"

#include <cmath>
#include <functional>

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

    bool build(const std::vector<sites::Carve>& carves,uint32_t seed,std::function<float(float,float)> base) {
        shutdownCpu();
        baseHeight=std::move(base);
        carved=carves;
        printed.clear();
        cell=2*half/float(side-1);
        heights.assign(size_t(side)*side,0.f);
        occupied.assign(size_t(64)*64,0);
        for (int j=0;j<side;++j) for (int i=0;i<side;++i) heights[size_t(j)*side+i]=baseHeight(coord(i),coord(j))+ground(coord(i),coord(j),seed);
        for (const auto& c:carved) press(c);
        model=std::make_unique<r::Model>();
        model->path="genesis/lunar/site";
        model->batching.autoLod=false;
        model->meshes.emplace_back();
        r::Material dust;
        dust.name="Lunar fines";
        dust.macro=regolith::soil();
        dust.normalTex=0;
        model->images.push_back(Patch::substrate());
        dust.roughness=.96f;
        dust.baseColor={.236f,.222f,.208f,1};   // matches the base globe's tone
        model->materials.push_back(dust);
        mesh(*model,seed);
        Patch rocks;
        rocks.detailRadius=half;
        rocks.detailLarge=.22f;
        rocks.detailMid=.07f;
        rocks.contactDarkening=false;
        scatter(rocks,seed);
        rocks.rockField(*model,[&](float x,float z){return double(height(x,z));},true);
        for (const auto& f:rocks.stones) {   // short-range contact darkening
            const float reach=f.diameter*1.5f;
            each(f.x,f.z,f.x,f.z,reach,[&](int i,int j,float px,float pz) {
                const float u=(px-f.x)/f.diameter,v=(pz-f.z)/f.diameter;
                auto& color=model->vertices[size_t(j)*side+i].color;
                color=Patch::grey(float(color&255u)/255.f*(1-.74f*std::exp(-6.f*(u*u+v*v))));
            });
        }
        model->nodes.emplace_back().mesh=0;
        model->finalize();
        if (!fine) {
        rings[3]=ring(240,961,seed+4,0,false,.9f);
        rings[0]=ring(1250,801,seed+4,240,false,.9f);
        rings[1]=ring(8000,641,seed+4,1250,false,.9f);
        rings[2]=ring(64000,641,seed+4,8000,true,.9f);
        }
        std::printf("site patch: %zu vertices, %zu triangles, %zu stones, %zu paths\n",
                    model->vertices.size(),model->indices.size()/3,rocks.stones.size(),carved.size());
        return true;
    }
    bool upload(aiverse::gfx::Device& dev) {
        if (!model) return false;
        if (!r::uploadModel(dev,*model)) { model.reset(); return false; }
        for (auto& m:rings) if (m && !r::uploadModel(dev,*m)) m.reset();
        uploaded=true;
        return true;
    }
    void release(aiverse::gfx::Device& dev) {
        if (uploaded) for (auto& m:rings) if (m) r::releaseModel(dev,*m);
        for (auto& m:rings) m.reset();
        if (model && uploaded) r::releaseModel(dev,*model);
        model.reset();
        uploaded=false;
    }
    bool ready() const { return model && uploaded; }
    void draw(r::Renderer3D& renderer,uint64_t id,float units,bool macro,double distance) {
        if (!ready()) return;
        renderer.setMacroAutoDetail(macro && units==1);
        // The two outer rings carry the craters between the 14 m patch and
        // the 1.9 km base facets; their rims dive under the globe.
        for (size_t k=0;k<rings.size();++k) {
            static constexpr double reach[4]={110000.,110000.,110000.,110000.};   // each pad shows only once it fills the view
            if (!rings[k] || distance>reach[k]) continue;
            r::ModelDraw d;
            d.model=rings[k].get();
            d.persistentId=id+1+k;
            d.flags=r::kDrawNoCastShadow;
            d.world=r::mat4::scale({units,units,units});
            renderer.drawModel(d);
        }
        if (distance>1500) return;
        renderer.setMacroAutoDetail(macro && units==1);
        r::ModelDraw d;
        d.model=model.get();
        d.persistentId=id;
        d.world=r::mat4::scale({units,units,units});
        renderer.drawModel(d);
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
    std::array<std::unique_ptr<r::Model>,4> rings;   // +-1.25 km, +-8 km, +-64 km
    std::vector<std::array<float,2>> printed;
    std::vector<float> heights;
    std::vector<uint8_t> occupied;   // 64 x 64 coarse mask of pressed ground
    std::unique_ptr<r::Model> model;
    float cell=0;
    bool uploaded=false;

    float coord(int i) const { return -half+cell*float(i); }
    static float smooth(float a,float b,float x) {
        const float t=std::clamp((x-a)/(b-a),0.f,1.f);
        return t*t*(3-2*t);
    }
    // Gentle undulation and the rim that dives under the lowered globe.
    float ground(float x,float z,uint32_t seed) const {
        auto n=[&](float period,uint32_t s) {
            const double k=65536./period;
            return float(aiverse::gen::gradNoise2(int64_t(x*k)+17317,int64_t(z*k)-27135,seed+s))/65536.f;
        };
        float h=.060f*n(3.1f,11)+.030f*n(1.3f,12)+.012f*n(.55f,13)+.004f*n(.21f,14)+.0012f*n(.083f,15);
        const float r=std::hypot(x,z);
        h*=smooth(.0f,2.0f,r)*.6f+.4f;
        if (fine) return h-.05f*smooth(half-.12f,half,std::max(std::abs(x),std::abs(z)));   // skirt over the seam
        return h-1.4f*smooth(half-6.5f,half-.6f,r);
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

    // Oval boot print at (x,z) heading h: sole 0.31 x 0.12 m, 1.2 cm deep,
    // raised rim, heel and ball ridges across the tread.
    void boot(float x,float z,float h,float scale=1) {
        // After AS11-40-5878: a long rectangular sole with a rounded heel and
        // a narrower toe, crisp walls, a flat floor, and twelve flat lug
        // bars across it; the soil stands up between the bars.
        const float c=std::cos(h),s=std::sin(h),a=.16f*scale,b=.065f*scale;
        mark(x,z,.3f);
        each(x,z,x,z,a*1.6f,[&](int i,int j,float px,float pz) {
            const float dx=px-x,dz=pz-z;
            const float u=(dx*c+dz*s)/a;                         // -1 heel .. 1 toe
            const float taper=1-.16f*std::clamp((u+.2f)/1.2f,0.f,1.f);   // narrower at the toe
            const float v=(-dx*s+dz*c)/(b*taper);
            const float e=std::pow(std::abs(u),3.2f)+std::pow(std::abs(v),2.6f);   // squarish outline
            if (e>1.5f) return;
            const float wall=1-smooth(.93f,1.0f,e);              // crisp edge, ~5 mm
            const float bars=12.f;
            const float k=(u*.5f+.5f)*bars;
            const float lug=smooth(.12f,.28f,k-std::floor(k))*(1-smooth(.72f,.88f,k-std::floor(k)));   // bar top
            const float depth=.028f*wall*(.42f+.58f*lug);
            const float rim=.010f*std::exp(-(e-1.12f)*(e-1.12f)*70)*(1-wall);   // lip of thrown soil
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
            // A mapped boots path is a walk: one boot every 0.42 m of path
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
                for (;at<=len;at+=.42f) {
                    const float f=at/len,side=(foot++&1) ? .09f : -.09f;
                    const float bx=a[0]+dx*f-side*std::sin(h),bz=a[1]+dz*f+side*std::cos(h);
                    if (std::any_of(printed.begin(),printed.end(),[&](const std::array<float,2>& q) { return (q[0]-bx)*(q[0]-bx)+(q[1]-bz)*(q[1]-bz)<.09f; })) continue;   // no print on a print
                    printed.push_back({bx,bz});
                    boot(bx,bz,h);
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
    void mesh(r::Model& m,uint32_t) {
        m.vertices.reserve(size_t(side)*side*2);
        m.indices.reserve(size_t(side)*side*6);
        auto dust=m.materials.front();
        for (int j=0;j<side;++j) for (int i=0;i<side;++i) {
            const int a=std::max(0,i-1),b=std::min(side-1,i+1),c=std::max(0,j-1),d=std::min(side-1,j+1);
            const float dx=(heights[size_t(j)*side+b]-heights[size_t(j)*side+a])/((b-a)*cell);
            const float dz=(heights[size_t(d)*side+i]-heights[size_t(c)*side+i])/((d-c)*cell);
            const float x=coord(i),z=coord(j);
            r::ModelVertex v;
            v.pos={x,heights[size_t(j)*side+i],z};
            v.nrm=r::normalize(r::float3{-dx,1,-dz});
            const auto t=r::normalize(r::float3{1,dx,0});
            v.tangent={t.x,t.y,0,1};
            v.uv={x/dust.macro.tileMetresU,-z/dust.macro.tileMetresV};
            // Pressed ground is darker and more compact: tint by depth.
            const float press=std::clamp(-v.pos.y*8.f,0.f,.25f);
            auto pig=[&](float period,uint32_t s) {
                const double k=65536./period;
                return float(aiverse::gen::gradNoise2(int64_t(x*k)+917,int64_t(z*k)-3311,s))/65536.f;
            };
            const float bed=.80f+.16f*pig(.9f,140)+.12f*pig(.21f,145)+.05f*pig(.05f,146)-press;
            v.color=Patch::grey(bed);
            const uint32_t k=uint32_t(m.vertices.size());
            m.vertices.push_back(v);
            if (i && j) {
                if (holeHalf>0 && std::max(std::abs(x),std::abs(coord(i-1)))<=holeHalf && std::max(std::abs(z),std::abs(coord(j-1)))<=holeHalf) continue;
                m.indices.insert(m.indices.end(),{k-side-1,k-1,k-side,k-side,k-1,k});
            }
        }
        auto& primitives=m.meshes[0].primitives;
        r::Primitive prim;
        prim.material=0;
        prim.vertexCount=uint32_t(m.vertices.size());
        prim.indexCount=uint32_t(m.indices.size());
        primitives.push_back(prim);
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
            const auto group=tw::scatterRocks({-edge,-edge,edge,edge},s,[](int64_t,int64_t) {return 0;});
            for (const auto& a:group) {
                const float x=a.xCm*unit,z=a.zCm*unit,diam=2*a.radiusCm*unit;
                const float radius=std::hypot(x,z);
                if (radius<4.4f+.5f*diam) continue;
                const float box=std::max(std::abs(x),std::abs(z));
                if (fine ? box+.6f*diam>half-.3f : (radius+.6f*diam>half-1.5f || box<fineHalf)) continue;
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
        float c=0;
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
                c+=depth*(.30f*std::exp(-((t-1.05f)/.28f)*((t-1.05f)/.28f))-std::max(0.f,1-t*t));
            }
        }
        c*=smooth(60.f,220.f,rr);   // Apollo 11 sits on a nearly flat plain
        c=std::max(c,-(sink-3.f));
        if (step<1.f) {   // small undulation, tapered towards the 240 m edge
            float und=0;
            for (float per:{7.f,3.f,1.3f}) {
                const double k=65536./per;
                und+=.07f*per*float(aiverse::gen::gradNoise2(int64_t(x*k)+4117,int64_t(z*k)-8831,seed+uint32_t(per*10)))/65536.f;
            }
            const float m=std::max(std::abs(x),std::abs(z))/240.f;
            c+=und*(.35f+.65f*smooth(10.f,25.f,rr))*(1-smooth(.6f,.95f,m));
        }
        return baseHeight(x,z)+c-.3f;
    }
    std::unique_ptr<r::Model> ring(float halfSize,int n,uint32_t seed,float holeHalf,bool dives,float tone) const {
        const float step=2*halfSize/float(n-1);
        std::vector<float> h(size_t(n)*n);
        for (int j=0;j<n;++j) for (int i=0;i<n;++i) {
            const float x=-halfSize+step*i,z=-halfSize+step*j,rr=std::hypot(x,z);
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
        r::Material dust;
        dust.name="Lunar fines far";
        dust.roughness=.96f;
        dust.macro=regolith::soil();   // the same MACRO sand as the patch, so the patch edge is not a material change
        dust.baseColor={.236f,.222f,.208f,1};
        dust.normalTex=0;
        m->images.push_back(Patch::substrate());
        m->materials.push_back(dust);
        m->vertices.reserve(size_t(n)*n);
        m->indices.reserve(size_t(n)*n*6);
        for (int j=0;j<n;++j) for (int i=0;i<n;++i) {
            const int a=std::max(0,i-1),b=std::min(n-1,i+1),c=std::max(0,j-1),d=std::min(n-1,j+1);
            const float dx=(h[size_t(j)*n+b]-h[size_t(j)*n+a])/((b-a)*step);
            const float dz=(h[size_t(d)*n+i]-h[size_t(c)*n+i])/((d-c)*step);
            const float x=-halfSize+step*i,z=-halfSize+step*j;
            r::ModelVertex v;
            v.pos={x,h[size_t(j)*n+i],z};
            v.nrm=r::normalize(r::float3{-dx,1,-dz});
            const auto tg=r::normalize(r::float3{1,dx,0});
            v.tangent={tg.x,tg.y,0,1};
            v.uv={x/regolith::soil().tileMetresU,-z/regolith::soil().tileMetresV};
            const double k=65536./37.;
            const float nz=float(aiverse::gen::gradNoise2(int64_t(x*k)+917,int64_t(z*k)-3311,seed))/65536.f;
            v.color=Patch::grey(.80f+.16f*nz*tone+.03f);
            const uint32_t q=uint32_t(m->vertices.size());
            m->vertices.push_back(v);
            if (i && j) {
                const float ex=std::max(std::abs(x),std::abs(x-step)),ez=std::max(std::abs(z),std::abs(z-step));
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
    void shutdownCpu() { heights.clear(); }
};
} // namespace lunar::site
