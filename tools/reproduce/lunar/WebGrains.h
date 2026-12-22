// GPU-TWIN: exempt — cosmetic mesh authoring only. Renderer3D handles
// visibility, surface lighting, temporal reprojection and shadow casting.
#pragma once
#include "LunarRocks.h"
#include "WebGround.h"
#include "engine/render/Renderer3D.h"

#include <algorithm>
#include <array>
#include <emscripten.h>
#include <cmath>
#include <cstdint>
#include <vector>

namespace lunar::flight {
class WebGrains {
    using Model=aiverse::render::Model;
    using Device=aiverse::gfx::Device;
    struct Band { float width; int count; };
    // Two interleaved populations per coarse cell, each with a separate
    // stable onset. Both close tiers sample one continuous bed.
    static constexpr int coarseSide=5,groups=2,coarseSlots=coarseSide*coarseSide*groups;
    static constexpr std::array<Band,4> bands{{
        {.78f,26}, {.245f,32}, {.072f,39}, {.023f,70}
    }};
    static constexpr double focusStep=.018,focusRadius=.116;
    struct Tile {
        Model mesh;
        int x=0,z=0,focusX=0,focusZ=0;
        bool inspect=false;
        uint32_t site=0;
        float offset=0;
        bool resident=false,visible=false,empty=false,bed=false;
    };
    std::array<Tile,coarseSlots+9*(bands.size()-1)> tiles;
    int visibleLevel=0;
    double lastX=0,lastZ=0;
    bool tracking=false,catchUp=false;
    std::vector<aiverse::render::Material> powderMaterial,rockMaterial;
    static constexpr double fineStart=.041,fineFull=.022;

    // Metres of the landing frame on the chart of the stones. Tiles count
    // their cells there, so a new frame finds the same fragments.
    double anchorX=0,anchorZ=0;
    uint32_t frame=0;
    static constexpr uint32_t soil=0x5e7825abu;
    static uint32_t mix(uint32_t x) {
        x^=x>>16; x*=0x7feb352du; x^=x>>15; x*=0x846ca68bu;
        return x^(x>>16);
    }
    static int wrap(int k,int n) { return (k%n+n)%n; }
    static float ease(double v) {
        const float u=float(std::clamp(v,0.,1.));
        return u*u*(3-2*u);
    }

    // A runtime distribution of rounded fines. Accumulate isotropic
    // mounds before taking derivatives, so individual grains have a lit
    // shoulder and a shaded side, without ridges along cell diagonals.
    aiverse::render::Image facets,pigment,basalt,fracture;

    // Seamless fractured stone. Broad mineral patches, pits and chips
    // share one height field so the light follows the dark recesses.
    bool stoneMaps(Device& dev) {
        namespace r=aiverse::render;
        constexpr int n=512;
        basalt.name="genesis/lunar/basalt";
        fracture.name="genesis/lunar/fracture";
        for(auto* image:{&basalt,&fracture}) {
            image->width=image->height=n;
            image->repeat=true;
            image->rgba.resize(4*n*n,255);
        }
        std::vector<float> h(n*n);
        auto at=[&](int x,int y)->float& {return h[(x&511)+n*(y&511)];};
        for(int y=0;y<n;++y)for(int x=0;x<n;++x) {
            auto noise=[&](int step) {
                const int mask=n/step-1;
                auto value=[&](int i,int j) {
                    return float(mix((i&mask)+n*(j&mask)+step*39011u)&65535)/32768.f-1;
                };
                const int i=x/step,j=y/step;
                const float s=float(x%step)/step,t=float(y%step)/step;
                return (1-t)*((1-s)*value(i,j)+s*value(i+1,j))+
                    t*((1-s)*value(i,j+1)+s*value(i+1,j+1));
            };
            const float field=noise(64)+.43f*noise(16)+.14f*noise(4);
            const float chips=noise(8)+.53f*noise(2),grain=noise(1);
            const float seam=std::max(0.f,1-11*std::abs(field));
            const float pit=std::max(0.f,-chips-.58f);
            at(x,y)=4*field+1.23f*chips+.32f*grain-1.6f*seam-3*pit;
            const auto tone=uint8_t(std::clamp(151+30*field+24*chips+26*grain-45*seam-66*pit,42.f,233.f));
            auto* p=&basalt.rgba[4*(x+y*n)];
            p[0]=p[1]=p[2]=tone;
        }
        for(int y=0;y<n;++y)for(int x=0;x<n;++x) {
            const auto v=r::normalize(r::float3{at(x-1,y)-at(x+1,y),at(x,y-1)-at(x,y+1),2});
            auto* p=&fracture.rgba[4*(x+y*n)];
            p[0]=uint8_t(127.5f*(1+v.x));
            p[1]=uint8_t(127.5f*(1+v.y));
            p[2]=uint8_t(127.5f*(1+v.z));
        }
        for(auto* image:{&basalt,&fracture}) {
            if(!r::uploadStandaloneImage(dev,*image))return false;
            std::vector<uint8_t>{}.swap(image->rgba);
        }
        return true;
    }
    float powderGain=1;
    bool ensureFacets(Device& dev) {
        namespace r=aiverse::render;
        if (facets.tex.valid()) return true;
        constexpr int side=512;
        facets.name="genesis/lunar/mineral-slopes";
        facets.width=facets.height=side;
        facets.repeat=true;
        facets.rgba.resize(4*side*side);
        pigment.name="genesis/lunar/mineral-pigment";
        pigment.width=pigment.height=side;
        pigment.repeat=true;
        pigment.rgba.resize(4*side*side);
        std::vector<float> relief(side*side);
        const auto at=[&](int i,int j)->float& {
            return relief[(i&(side-1))+side*(j&(side-1))];
        };
        // The nominal texel pitch is 10 microns. Independent dust,
        // sand and sparse agglutinates share the same two mipmapped images.
        for (uint32_t i=0;i<118000;++i) {
            const auto a=mix(i+0x9d04713bu),b=mix(a);
            const float x=float(a&65535)/128,y=float(a>>16)/128;
            const float size=float(b&1023)/1023;
            const float r=i<1700 ? 2.72f+1.91f*size :
                          i<35500 ? 1.63f+1.04f*size : .9f+.71f*size;
            // A stable value per grain, independent of sun and slope.
            // Multi-texel flecks survive mip filtering at grazing angles.
            const uint32_t mineral=mix(b^0x18b17233u);
            const float tone=float(mineral&255)/255;
            const uint8_t shade=uint8_t(tone<.14f ? 65+346*tone :
                tone<.82f ? 125+135*tone : 232+22*(tone-.82f)/.18f);
            const float amp=(.18f+.32f*float((b>>12)&255)/255)*r;
            for (int j=int(y-r);j<=int(y+r);++j) for (int k=int(x-r);k<=int(x+r);++k) {
                const float dx=k-x,dy=j-y;
                const float t=1-(dx*dx+dy*dy)/(r*r);
                if (amp*t>at(k,j)) {
                    at(k,j)=amp*t;
                    pigment.rgba[4*((k&(side-1))+side*(j&(side-1)))]=shade;
                }
            }
        }
        uint64_t sum=0;
        for (int j=0;j<side;++j) for (int i=0;i<side;++i) {
            const uint32_t sub=mix(uint32_t(i+side*j)^0x24574ddfu);
            const float gx=.5f*(at(i+1,j)-at(i-1,j))+.18f*(float(sub&255)/255-.5f);
            const float gz=.5f*(at(i,j+1)-at(i,j-1))+.18f*(float((sub>>8)&255)/255-.5f);
            const auto normal=r::normalize(r::float3{-gx,-gz,1});
            auto* dst=facets.rgba.data()+4*(i+side*j);
            dst[0]=uint8_t(127.5f*(1+normal.x));
            dst[1]=uint8_t(127.5f*(1+normal.y));
            dst[2]=uint8_t(127.5f*(1+normal.z));
            dst[3]=255;
            auto* color=pigment.rgba.data()+4*(i+side*j);
            const int dust=int(sub>>24)-128;
            const int mineral=color[0]?int(color[0]):164;
            const int value=std::clamp(164+4*(mineral-164)/5+dust/4,42,255);
            color[0]=color[1]=color[2]=uint8_t(value);
            color[3]=255;
            sum+=value;
        }
        // Match the unresolved mineral map to the host's 153 sRGB
        // sediment, compensating the mean vertex pigment of the powder.
        const float mean=float(sum)/(side*side);
        // Match the broad layer's extra contrast retained across its
        // independently authored mips (the mineral mips use box averages).
        powderGain=1.04f*std::pow((153.f+14.025f)/(mean+14.025f),2.4f)/.6075f;
        const bool ok=r::uploadStandaloneImage(dev,facets) && r::uploadStandaloneImage(dev,pigment);
        if (!ok) {
            if (facets.tex.valid()) dev.destroyTexture(facets.tex);
            facets={};
            pigment={};
            return false;
        }
        std::vector<uint8_t>{}.swap(pigment.rgba);
        std::vector<uint8_t>{}.swap(facets.rgba);
        return ok;
    }

    // A continuous shear breaks up repetition. Both independent tiles
    // evaluate exactly the same UV and tangent at every shared vertex.
    static void grainsUV(aiverse::render::ModelVertex& v) {
        namespace r=aiverse::render;
        const auto p=v.pos;
        const float u=.87f*p.x+.47f*p.z+.08f*p.y;
        const float w=.87f*p.z-.47f*p.x-.06f*p.y;
        const float phase=431*u+139*w;
        v.uv={u+.00058f*std::sin(358*w-213*u),w+.00056f*std::sin(phase)};
        const float warp=.00056f*std::cos(phase);
        const auto grad=r::float3{-.47f,-.06f,.87f}*(1+139*warp)+
                        r::float3{.87f,.08f,.47f}*(431*warp);
        const auto t=r::normalize(r::cross(v.nrm,grad));
        v.tangent={t.x,t.y,t.z,-1};
    }

    // Subdivide every face of one chip by the same count. Integer weights
    // and a commutative seed make the two traces of every edge coincide.
    // Local relief and pigment follow the stone rather than the view.
    static void crag(Model& mesh,uint32_t a,uint32_t b,uint32_t c,uint32_t first,
                     uint32_t key,int n,float radius,float colour,float hue,float amount) {
        namespace r=aiverse::render;
        const auto A=mesh.vertices[a],B=mesh.vertices[b],C=mesh.vertices[c];
        const float inv=1.f/n;
        const uint32_t start=uint32_t(mesh.vertices.size());
        const auto local=mesh.vertices[first].pos;
        for (int j=0;j<=n;++j) for (int i=0;i+j<=n;++i) {
            const int k=n-i-j;
            const auto p=(A.pos*float(k)+B.pos*float(i)+C.pos*float(j))*inv;
            const auto outward=r::normalize(A.nrm*float(k)+B.nrm*float(i)+C.nrm*float(j));
            const auto q=(p-local)*(1.f/radius);
            const auto part=[&](uint32_t corner,int weight) {
                return weight ? mix(31u*(corner-first)+uint32_t(weight)) : 0u;
            };
            const uint32_t tag=mix(key^part(a,k)^part(b,i)^part(c,j));
            const float chip=float(tag&1023)/1023.f;
            const float fleck=float((tag>>10)&1023)/1023.f;
            const float crack=std::abs(std::sin(12*q.x-5*q.y+9*q.z+2*std::sin(7*q.z)));
            const float vein=std::sin(24*q.x+18*q.y-12*q.z);
            const float ridge=.019f*(crack-.55f)+.008f*vein;
            // Preserve every parent edge and the exact chip silhouette.
            const float edge=std::min(1.f,4.f*inv*std::min({i,j,k}));
            const float raise=amount*edge*(ridge+(chip-.51f)*.39f*inv)*radius;
            r::ModelVertex vertex{};
            vertex.pos=p+outward*raise;
            vertex.nrm={};
            // Save the parent shading normal until facet accumulation is done.
            vertex.tangent={outward.x,outward.y,outward.z,1.f};
            const float value=colour*(.52f+.51f*fleck+.27f*crack+.09f*vein+
                                       (fleck>.94f ? .46f : 0.f));
            const float tint=hue+.012f*(chip-.5f);
            auto channel=[&](float scale,int shift) {
                const auto get=[&](uint32_t color){return float((color>>shift)&255);};
                const float parent=(k*get(A.color)+i*get(B.color)+j*get(C.color))*inv;
                return uint32_t(std::clamp(std::lerp(parent,value*scale*255,amount),0.f,255.f));
            };
            vertex.color=0xff000000u|channel(1+tint,0)|(channel(1,8)<<8)|(channel(1-tint,16)<<16);
            mesh.vertices.push_back(vertex);
        }
        // Area-weighted geometric normals resolve chips and mineral ridges.
        // Each original face has its own normals at shared edges so the
        // main fracture stays sharp. Scale first for micrometre triangles.
        auto tri=[&](uint32_t i,uint32_t j,uint32_t k) {
            auto& x=mesh.vertices[i];auto& y=mesh.vertices[j];auto& z=mesh.vertices[k];
            const float scale=n/radius;
            const auto normal=r::cross((y.pos-x.pos)*scale,(z.pos-x.pos)*scale);
            x.nrm=x.nrm+normal;y.nrm=y.nrm+normal;z.nrm=z.nrm+normal;
            mesh.indices.insert(mesh.indices.end(),{i,j,k});
        };
        uint32_t row=start;
        for (int j=0;j<n;++j) {
            const uint32_t next=row+n+1-j;
            for (int i=0;i<n-j;++i) {
                tri(row+i,row+i+1,next+i);
                if (i<n-j-1) tri(row+i+1,next+i+1,next+i);
            }
            row=next;
        }
        const auto pole=r::normalize(r::cross((B.pos-A.pos)*(1.f/radius),(C.pos-A.pos)*(1.f/radius)));
        for (size_t i=start;i<mesh.vertices.size();++i) {
            auto& v=mesh.vertices[i];
            const r::float3 parent{v.tangent.x,v.tangent.y,v.tangent.z};
            const auto facet=r::normalize(r::normalize(v.nrm)+pole*.12f);
            v.nrm=r::normalize(parent*(1.f-amount)+facet*amount);
            // Map the actual facet plane, including near-vertical fractured
            // sides. The powder's top-down projection collapses on these.
            const auto axis=std::abs(pole.y)>.8f?r::float3{0,0,1}:r::float3{0,1,0};
            const auto u=r::normalize(r::cross(axis,pole)),w=r::cross(pole,u);
            const auto delta=v.pos-local;
            v.uv={local.x+r::dot(delta,u),local.z+r::dot(delta,w)};
            const auto tangent=r::normalize(u-v.nrm*r::dot(v.nrm,u));
            v.tangent={tangent.x,tangent.y,tangent.z,1};
        }
    }

    struct Powder { float lift,tint; };
    // Smooth irregular drifts. All contact heights and the compacted
    // bed use the same fine relief, regardless of the current view.
    static Powder powder(double x,double z,uint32_t site) {
        auto settling=[&](double u,double v,uint32_t salt) {
            const int a=int(std::floor(u)),b=int(std::floor(v));
            auto h=[&](int i,int j) {
                const auto t=mix((uint32_t(i)*0xd192ed03u+uint32_t(j)*0x94d049bbu+salt)^site);
                return float(t&65535)/65535.f-.5f;
            };
            const float t=ease(u-a);
            return std::lerp(std::lerp(h(a,b),h(a+1,b),t),
                             std::lerp(h(a,b+1),h(a+1,b+1),t),ease(v-b));
        };
        // Perturb the sampling coordinates at a longer wavelength than
        // the clumps. The different orientations avoid an aligned grid.
        const float drift=settling(178*x-91*z,178*z+91*x,41401u);
        const float swell=settling(493*x+271*z+drift,493*z-271*x,2219u);
        const double u=x+.00019*drift+.00009*swell;
        const double v=z-.00017*swell+.00007*drift;
        const float clump=settling(1213*u-786*v,1213*v+786*u,1453u);
        Powder out{.000228f+.000085f*drift+.000061f*swell+.000033f*clump,
                   .24f*drift+.19f*swell+.047f*clump};
        const float fines=settling(2881*u+967*v,2881*v-967*u,3911u);
        out.lift+=.000011f+.000019f*fines;
        out.tint+=.025f*fines;
        return out;
    }

    // Loose fragments do not stay on the steep wall of a print or rut.
    static bool rolls(const WebGround& bed,double x,double z,uint32_t key) {
        const float hold=float(mix(key^0x4c1f5u)&255)/255;
        return bed.smoothNormal(x,z).y<.72f+.16f*hold;
    }

    bool fill(Device& device,Tile& tile,const WebGround& bed,const SurfaceCharts& charts,
                     int tx,int tz,int band,int group,bool inspect,int fx,int fz) {
        namespace r=aiverse::render;
        constexpr uint32_t site=soil;
        Model& m=tile.mesh;
        if (tile.resident) r::releaseModel(device,m);
        tile.resident=false;
        tile.x=tx; tile.z=tz; tile.site=frame;
        tile.inspect=inspect; tile.focusX=fx; tile.focusZ=fz;
        const auto [width,count]=bands[band];
        const float spacing=width/count;
        auto tileSalt=[&](int i,int j) {
            return mix(site+uint32_t(band)*0x9e3779b9u)^
                   mix(uint32_t(i)*0x632be5abu)^mix(uint32_t(j)*0x85157af5u);
        };
        const uint32_t salt=tileSalt(tx,tz);
        m.path="genesis/lunar/grains";
        m.batching.autoLod=false;
        m.vertices.clear();
        m.indices.clear();
        // Two separate sheets only 11 microns apart used to slide
        // through each other during the 41–22 mm approach. Use one
        // fixed support instead. Band 3 only adds loose grains.
        // 209² samples per tile instead of 121² + 211².
        tile.bed=band==2;
        const int cells=tile.bed ? WebBudget::phone() ? 144 : 208 : 0;
        // Jitter ownership across the nominal tile edge. Overlapping
        // populations leave no aligned square when an outer tile recedes.
        auto jitter=[](uint32_t key) {
            return .36*(double(mix(key)>>8)/16777216.-.5);
        };
        m.vertices.reserve(count*count*11+(cells+1)*(cells+1));
        m.indices.reserve(count*count*45+cells*cells*6);
        // A connected bed of compacted fines fills the gaps at microscope
        // distance. Integer sample coordinates make adjacent edges coincide
        // even at negative positions and after a tile has been recycled.
        if (cells) {
            // Reserve part of the existing grid for a buried overlap.
            // Matching world indices keep neighbouring tessellation identical.
            const int border=cells/6+(cells==208);
            const int stride=cells-2*border;
            const double step=double(width)/stride;
            constexpr float relief=.0000195f;
            // Warp the sampling lattice in the same world frame for
            // adjacent tiles. Keep each shear below 0.4 so a row cannot
            // fold back onto itself or trace an axis-aligned border.
            auto bend=[&](int row,uint32_t salt) {
                const double u=1.65*double(row)/stride;
                const auto a=int(std::floor(u));
                auto h=[&](int i) {
                    return double(mix(site^salt^uint32_t(i))&65535)/65535.-.5;
                };
                return width*.155*std::lerp(h(a),h(a+1),double(ease(u-a)));
            };
            auto point=[&](int i,int j,float* shade=nullptr) {
                const int a=tx*stride+i-border,b=tz*stride+j-border;
                const uint32_t bits=mix(site^mix(uint32_t(a))^mix(0x9e3779b9u+uint32_t(b)));
                const float f=float(bits&1023)/1023;
                const float chip=float((bits>>10)&255)/255;
                const double x=bend(b,528211u)+step*(a+.32*(double((bits>>18)&127)/127-.5))-anchorX;
                const double z=bend(a,77597u)+step*(b+.32*(double(bits>>25)/127-.5))-anchorZ;
                const auto dust=powder(x,z,site);
                const float light=std::max(0.f,dust.tint);
                const float grain=.31f*chip+.69f*f;
                const float fleck=chip>.954f ? .105f : chip<.06f ? -.104f : 0.f;
                if (shade) *shade=.6075f+.062f*(grain-.5f)+.36f*dust.tint+.45f*fleck;
                const float lift=dust.lift+relief*grain*(1+2.7f*light);
                return r::float3{float(x),lift,float(z)};
            };
            for (int j=0;j<=cells;++j) for (int i=0;i<=cells;++i) {
                const int a=tx*stride+i-border,b=tz*stride+j-border;
                const uint32_t bits=mix(site^mix(uint32_t(a))^mix(0x9e3779b9u+uint32_t(b)));
                const uint32_t k=uint32_t(m.vertices.size());
                r::ModelVertex vertex{};
                float tint=0;
                vertex.pos=point(i,j,&tint);
                const int edge=std::min({i,j,cells-i,cells-j});
                if (edge<border) {
                    // A continuous, irregular coverage falloff avoids both
                    // a straight cliff and alpha-sorting on the lunar ground.
                    const float t=1.f-float(edge)/border;
                    const float fleck=float(mix(bits^0x443591u)&65535)/65535.f;
                    // Stagger the transition over a centimetre-scale apron.
                    // Adjacent cores share exactly the same world samples;
                    // a skirt can only recede beneath a neighbouring core.
                    const float coverage=1.f-ease(t);
                    tint=std::lerp(.6075f,tint,coverage);
                    const float sink=t*(1.f+(1-t)*(1.96f*fleck-.98f));
                    vertex.uv.x=sink*.00044f;
                }
                vertex.color=0xff000000u|0x010101u*uint32_t(255*std::clamp(tint,0.f,1.f));
                m.vertices.push_back(vertex);
                if (i && j) {
                    const auto prev=k-cells-1;
                    if (bits&1) m.indices.insert(m.indices.end(),{prev-1,k-1,prev,prev,k-1,k});
                    else m.indices.insert(m.indices.end(),{prev-1,k-1,k,prev-1,k,prev});
                }
            }
            const float scale=float(1/step);
            auto at=[&](int i,int j) {
                if (i<0 || j<0 || i>cells || j>cells) return point(i,j);
                return m.vertices[j*(cells+1)+i].pos;
            };
            // Include the adjacent tile's first row in both derivatives,
            // even if that tile is not resident yet.
            for (int j=0;j<=cells;++j) for (int i=0;i<=cells;++i) {
                auto dx=(at(i+1,j)-at(i-1,j))*scale;
                auto dz=(at(i,j+1)-at(i,j-1))*scale;
                auto& v=m.vertices[j*(cells+1)+i];
                // The displacement derivative comes from powder alone.
                // Add the continuous bed gradient to each tangent once,
                // without baking the support mesh's face breaks into it.
                float compression=1;
                const float sink=v.uv.x;
                v.uv.x=NAN;
                const auto normal=bed.smoothNormal(v.pos.x,v.pos.z,&compression,&v.uv);
                v.tangent.w=sink;
                if (compression!=1)
                    v.color=0xff000000u|0x010101u*uint32_t(std::clamp(compression*(v.color&255),0.f,255.f));
                const float inv=1.f/std::max(.05f,normal.y);
                dx.y-=(normal.x*dx.x+normal.z*dx.z)*inv;
                dz.y-=(normal.x*dz.x+normal.z*dz.z)*inv;
                const float blend=ease(float(std::min({i,j,cells-i,cells-j}))/border);
                v.nrm=r::normalize(normal*(1-blend)+r::normalize(r::cross(dz,dx))*blend);
            }
            // Keep the actual surface position on the support triangles.
            for(auto& v:m.vertices) {
                // Apply the skirt only after differentiating actual relief.
                v.pos.y+=float(bed.height(v.pos.x,v.pos.z))-v.tangent.w;
                const auto uv=v.uv;
                terrainUV(v);
                if (std::isfinite(uv.x)) v.uv=uv;
            }
        }
        // Sparse angular fragments between centimetre clasts. A separate
        // stream keeps all larger stones fixed when fragment counts change.
        if (band==0) for (uint32_t i=group;i<1100;i+=groups) {
            const auto key=mix(salt+0x9e3779b9u+i);
            const double x=width*(tx+double(key&65535)/65536+jitter(key))-anchorX;
            const double z=width*(tz+double(key>>16)/65536+jitter(key^0x73ea41u))-anchorZ;
            const auto bits=mix(key);
            const float radius=.00023f+.00091f*float(bits&255)/255;
            if(bed.touchesSole(x,z,1.3f*radius))continue;
            if(rolls(bed,x,z,bits))continue;
            const float top=radius*(.42f+.62f*float((bits>>8)&255)/255);
            const float angle=6.2831853f*float(bits>>16)/65536;
            const float u=radius*std::cos(angle),v=radius*std::sin(angle);
            const float yOffset=powder(x,z,site).lift;
            const float y=float(bed.height(x,z))+yOffset;
            const uint32_t first=uint32_t(m.vertices.size());
            auto emit=[&](float dx,float dz,float h,float tint) {
                auto& p=m.vertices.emplace_back();
                p.pos={float(x)+dx,y+h,float(z)+dz};
                p.nrm=r::normalize(r::float3{dx/radius,.62f,dz/radius});
                const auto t=r::normalize(r::cross({0,0,1},p.nrm));
                p.tangent={t.x,t.y,t.z,1};
                p.color=0xff000000u|0x010101u*uint32_t(tint*(113+(bits>>25)));
            };
            // A tilted broken face above three uneven sides.
            const float corner[3][2]{{1,0},{-.58f,.74f},{-.73f,-.52f}};
            for(int k=0;k<3;++k) {
                const float a=corner[k][0],b=corner[k][1],cut=.50f+.11f*float((bits>>(3*k))&3);
                const float du=a*u-b*v,dv=a*v+b*u;
                emit(cut*du,cut*dv,top*(.62f+.19f*float((bits>>(2*k+9))&2)),1);
                emit(du,dv,-.15f*radius-yOffset,.62f+.09f*k);
            }
            m.indices.insert(m.indices.end(),{first,first+4,first+2});
            for(uint32_t k=0;k<3;++k) {
                const uint32_t a=first+2*k,b=first+2*((k+1)%3);
                m.indices.insert(m.indices.end(),{a,b,b+1,a,b+1,a+1});
            }
        }
        // Interleave ownership across the fragment boundaries. Keep each
        // original cell seed and position, including on negative tile indices.
        const int apron=band==1 || band==3 ? count/6 : 0;
        for (int j=-apron;j<count+apron;++j) for (int i=-apron;i<count+apron;++i) {
            const int cellX=apron?wrap(i,count):i,cellZ=apron?wrap(j,count):j;
            const int sourceX=tx+(i-cellX)/count,sourceZ=tz+(j-cellZ)/count;
            const auto key=mix((apron?tileSalt(sourceX,sourceZ):salt)+uint32_t(cellZ*count+cellX));
            if (apron) {
                const int ix=i+int(mix(key^0x2143u)%uint32_t(apron*2+1))-apron;
                const int iz=j+int(mix(key^0xff13u)%uint32_t(apron*2+1))-apron;
                if (ix<0 || ix>=count || iz<0 || iz>=count) continue;
            }
            if (!band && int(key&1)!=group) continue;
            // Keep a few separate angular inclusions in the connected
            // powder, not a gravel cap at every microscopic grid point.
            if (band>=2 && (mix(key^0x7530u)&15u)>=(band==3 ? 4u : 3u)) continue;
            uint32_t state=key|1u;
            auto random=[&] {
                state^=state<<13; state^=state>>17; state^=state<<5;
                return float(state>>8)*(1.f/16777216);
            };
            // A jittered world cell with a broad size distribution; shape
            // and occasional pale inclusions vary independently of the view.
            const double x=double(width)*(sourceX+(cellX+random())/count+(band?0:jitter(key)))-anchorX;
            const double z=double(width)*(sourceZ+(cellZ+random())/count+(band?0:jitter(key^0x58ab03u)))-anchorZ;
            const float size=random();
            // The broad field contains partly buried gravel, not a
            // centimetre rock in every 30 mm cell. Keep a long fine tail.
            const float radius=band==3 ? .0000165f+.0000455f*size*size :
                               band==2 ? .000025f+.00009f*size*size :
                               spacing*(.024f+.22f*size*size*size);
            if(bed.touchesSole(x,z,1.6f*radius))continue;
            if(rolls(bed,x,z,key))continue;
            const float height=radius*(.34f+.52f*random())*(band>=2?.75f:.82f);
            // Anchor each crown to the compacted bed before the finer
            // mesh arrives. The rim still extends below the bare terrain.
            const float base=powder(x,z,site).lift+.0000105f-.05f*radius;
            const float aspect=.41f+.56f*random();
            const float angle=6.2831853f*random();
            const float cs=std::cos(angle),sn=std::sin(angle);
            const float lean=(random()-.5f)*.60f;
            const float colour=.46f+.30f*random()+.18f*random();
            const float hue=(random()-.5f)*.03f;
            const uint32_t begin=uint32_t(m.vertices.size());
            // The pebbles are the stones that LunarGravel.h scatters.
            const bool large=radius>.0015f;
            const uint32_t sides=radius>.00066f ? 5 : 4+state%3;
            constexpr uint32_t rings=2;
            const float bedY=large?float(bed.height(x,z)):0.f;
            const auto slope=large?bed.smoothNormal(x,z):r::float3{0,1,0};
            auto emit=[&](float u,float v,float altitude,r::float3 normal,float occlusion) {
                const double px=x+radius*(cs*u-sn*v),pz=z+radius*(sn*u+cs*v);
                r::ModelVertex vertex{};
                // The crown rests on one support plane. Sampling the
                // tread under each crown vertex would stretch a pebble
                // across a boot groove. Only the buried rim follows it.
                float support=bedY;
                if(large) support-=float((px-x)*slope.x+(pz-z)*slope.z)/std::max(.75f,slope.y);
                if(!large || altitude<0) {
                    const float local=float(bed.height(px,pz));
                    support=large?std::min(support,local):local;
                }
                vertex.pos={float(px),support+base+altitude,float(pz)};
                vertex.nrm=r::normalize(normal);
                const auto t=r::normalize(r::cross({0,0,1},vertex.nrm));
                vertex.tangent={t.x,t.y,t.z,1};
                const auto channel=[&](float factor) {
                    return uint32_t(std::clamp(colour*occlusion*factor,0.f,1.f)*255);
                };
                vertex.color=0xff000000u|channel(1+hue)|(channel(1)<<8)|(channel(1-hue)<<16);
                m.vertices.push_back(vertex);
            };
            // An oblique, broad cap with an eroded shoulder. All rings
            // share one angular order and one centre, so the silhouette
            // stays fixed when microscopic facets are resolved.
            const float cx=.57f*lean,cz=.11f*aspect*(random()-.5f);
            const float tiltX=.26f*(random()-.5f),tiltZ=.20f*(random()-.5f);
            const float seam=6.2831853f*random();
            if(!large)emit(cx,cz,height*.92f,{-cs*tiltX+sn*tiltZ,1,-sn*tiltX-cs*tiltZ},1);
            if(!large)for (uint32_t s=0;s<sides;++s) {
                const float theta=(s+.38f*random())*6.2831853f/sides;
                const float dx=std::cos(theta),dz=std::sin(theta);
                const float extent=.93f+.13f*random()+.10f*std::sin(3*theta+seam);
                const float u=extent*dx-cx,v=extent*dz*aspect-cz;
                const float nx=cs*dx-sn*dz,nz=sn*dx+cs*dz;
                const float cut=.52f+.21f*random();
                const float top=.77f+.16f*random()+tiltX*dx+tiltZ*dz;
                emit(cx+cut*u,cz+cut*v,top*height,
                     {.31f*nx,1,.31f*nz},.90f+.15f*random());
                // The drawn powder can lie lower than the exact height on a
                // sharp crest. A short root keeps fine grains from standing
                // there like bristles.
                emit(cx+u,cz+v,-.13f*radius-std::clamp(base,0.f,2*radius),{nx,.13f,nz},.48f);
            }
            const auto& part=LunarRocks::parts[mix(key^0x3c51u)%LunarRocks::stones][1];
            if(large)for(uint32_t q=0;q<part.vertices;++q) {
                const int16_t* p=LunarRocks::points+7*(part.vertex+q);
                const float X=LunarRocks::unit*p[0],Y=LunarRocks::unit*p[1],Z=aspect*LunarRocks::unit*p[2];
                const float nx=p[3],ny=p[4]*radius/(1.25f*height),nz=p[5]/aspect;
                emit(X,Z,Y>0?1.25f*height*Y:Y/.3f*(.13f*radius+std::clamp(base,0.f,2*radius)),
                     {cs*nx-sn*nz,ny,sn*nx+cs*nz},p[6]/127.f);
            }
            // Decay extra chips towards the parent surface, instead of
            // changing every stone at the same inspection radius.
            float detail=0.f;
            if (inspect && radius>.00042f) {
                const double range=std::hypot(x-focusStep*fx,z-focusStep*fz)-radius;
                const double reach=std::min(focusRadius,.058+18.*radius);
                detail=ease((reach-range)/(reach-.028));
            }
            const int full=std::clamp(int(radius/(large ? .00022f : .00013f)),5,12);
            const int n=2+int((full-2)*detail+.5f);
            auto face=[&](uint32_t a,uint32_t b,uint32_t c) {
                if (detail>0) crag(m,a,b,c,begin,state,n,radius,colour,hue,detail);
                else m.indices.insert(m.indices.end(),{a,b,c});
            };
            if(large)for(uint32_t q=0;q<part.triangles;++q) {
                const uint16_t* f=LunarRocks::indices+3*(part.triangle+q);
                face(begin+f[0],begin+f[1],begin+f[2]);
            }
            else for (uint32_t s=0;s<sides;++s) {
                const uint32_t a=begin+1+rings*s,b=begin+1+rings*((s+1)%sides);
                face(begin,b,a);
                for(uint32_t row=0;row+1<rings;++row) {
                    face(a+row,b+row,b+row+1);
                    face(a+row,b+row+1,a+row+1);
                }
            }
        }
        // A tile entirely under a boot may contain no free fragments.
        // Cache that result without uploading or drawing an empty model.
        // Upload can discard CPU indices. Remember occupancy beforehand.
        tile.empty=m.indices.empty();
        if(tile.empty){tile.resident=true;return true;}
        const size_t support=cells && charts.first>=0 ? (cells+1)*(cells+1) : 0;
        for (size_t i=support;i<m.vertices.size();++i) {
            auto& vertex=m.vertices[i];
            if (tile.bed && charts.first>=0) terrainUV(vertex);
            else if (vertex.uv.x==0 && vertex.uv.y==0) grainsUV(vertex);
        }
        if (tile.bed && charts.first>=0) m.images={charts.slope,charts.dust};
        else m.images={facets,pigment};
        for (auto& image:m.images) image.borrowedTexture=true;
        m.materials.resize(1);
        auto& surface=m.materials[0];
        const float tint=band>=2 ? powderGain*bed.groundTint : .789f;
        surface.baseColor={tint,.985f*tint,.97f*tint,1};
        surface.baseTex=1;
        surface.roughness=.91f;
        surface.normalTex=0;
        surface.normalScale=band>=2 ? 1.02f : .94f;
        // All tiers use the same physical pitch so zoom never rescales
        // the mineral pattern or shifts its phase at a layer boundary.
        surface.uvScale={194.f,194.f};
        m.markMaterialChanged();
        surface.vertexColors=true;
        m.meshes.resize(1);
        m.meshes.front()={};
        auto& p=m.meshes.front().primitives.emplace_back();
        p.material=0;
        p.indexCount=uint32_t(m.indices.size());
        p.vertexCount=uint32_t(m.vertices.size());
        m.nodes.resize(1);
        m.nodes.front().mesh=0;
        m.markGeometryChanged();
        m.finalize();
        if (!r::uploadModel(device,m)) {
            r::releaseModel(device,m);
            return false;
        }
        tile.resident=true;
        return true;
    }

public:
    static void bindGravel(Model& stones,const Model& ground) {
        stones.images=ground.images;
        for (auto& image:stones.images) {
            image.borrowedTexture=true;
            image.virtualAlphaMask={};
        }
        auto& material=stones.materials.front();
        material=ground.materials.front();
        // Ground and gravel share sediment reflectance. The vertex
        // pigment already accounts for stone colour and contact shading.
        material.baseColor={1.f,.985f,.97f,1};
        material.uvScale={11.f,11.f};
        material.normalScale=.74f;
        material.roughness=.94f;
        material.vertexColors=true;
        // Reserve borrowed mineral maps for the full-resolution rock draw.
        stones.images.resize(stones.images.size()+2);
        stones.markMaterialChanged();
    }
    bool macroRocks(Model& stones,aiverse::render::ModelDraw& draw) {
        if(level()!=3 || !basalt.tex.valid() || !fracture.tex.valid())return false;
        const int base=int(stones.images.size())-2;
        stones.images[base]=basalt;
        stones.images[base+1]=fracture;
        stones.images[base].borrowedTexture=stones.images[base+1].borrowedTexture=true;
        rockMaterial=stones.materials;
        for(auto& mat:rockMaterial) {
            mat.baseTex=base;
            mat.normalTex=base+1;
            mat.uvScale={21.f,21.f};
            mat.normalScale=1.18f;
        }
        draw.materials=&rockMaterial;
        return true;
    }

    static constexpr int slots=coarseSlots+9*int(bands.size()-1);
    Model* model(int i) { return &tiles[i].mesh; }
    bool owns(const Model* model) const {
        for (const auto& t:tiles) if (&t.mesh==model) return true;
        return false;
    }
    bool powder(const Model* model) const {
        for (const auto& t:tiles) if (&t.mesh==model) return t.bed;
        return false;
    }
    bool pending() const { return catchUp; }
    bool active() const { return visibleLevel>0; }
    bool closeRock=false;
    int level() const { return closeRock ? 3 : visibleLevel; }

    bool update(Device& dev,const WebGround& bed,const SurfaceCharts& charts,double x,double z,double distance,
                uint32_t frameId,double ax,double az,bool enabled) {
        frame=frameId;anchorX=ax;anchorZ=az;
        for (auto& t:tiles) t.visible=false;
        visibleLevel=0;
        // A fixed modulo cache bounds the number of GPU resources. Keep
        // it across nearby zoom reversals, retire it on a wider departure.
        // Half the pixels resolve the same fragment at half the distance.
        const double lens=WebBudget::phone() ? .55 : 1.;
        if (!enabled || distance>=4.*lens) {
            tracking=catchUp=false;
            if ((!enabled || distance>=6.*lens) && facets.tex.valid()) release(dev);
            return true;
        }
        // Resolve the high-frequency slope response on the existing
        // bed, including compressed footprints with no loose particles.
        // Avoid rebuilding a whole patch per frame when sweeping across
        // a slope. Keep matching tiles, converge in bounded batches once
        // the eye slows down, and let the existing bed carry the texture.
        const double travel=tracking ? std::hypot(x-lastX,z-lastZ) : 0.;
        lastX=x;lastZ=z;tracking=true;
        const bool transit=travel>focusStep;
        if(distance<.72 && !basalt.tex.valid() && !stoneMaps(dev)) return false;
        const double deadline=emscripten_get_now()+4.;
        int budget=transit ? (distance<fineStart ? 3 : 0) : 5;
        catchUp=false;
        bool powderBound=false;
        const float fine=ease((fineStart-distance)/(fineStart-fineFull));
        const int fx=int(std::round(x/focusStep)),fz=int(std::round(z/focusStep));
        for (int pass=0;pass<int(bands.size());++pass) {
            const int k=distance<fineStart ? (pass+3)%4 : pass;
            const auto [width,count]=bands[k];
            const int side=k ? 3 : coarseSide;
            const int cx=int(std::floor((x+ax)/width)),cz=int(std::floor((z+az)/width));
            // Fine layers start earlier than the resolvable range, keeping
            // the 85 mm and 20 mm inspection stops fully populated.
            const double far=k==3 ? fineStart : k==2 ? .145 : k==1 ? .455 : 4.*lens;
            const double near=k==3 ? fineFull : k==2 ? .086 : k==1 ? .245 : 1.4;
            if (distance>=far*(k ? 1.12 : 1.)) break;
            const double margin=focusRadius+.6*width/count+.18*width;
            constexpr int order[]={0,-1,1,-2,2};
            for (int row=0;row<side;++row) for (int col=0;col<side;++col) {
                const int i=cx+order[col],j=cz+order[row];
                const int slot=side*wrap(j,side)+wrap(i,side);
                const double dx=(x+ax)/width-(i+.5),dz=(z+az)/width-(j+.5);
                const bool inspect=k<2 && distance<.115 &&
                    std::abs(focusStep*fx+ax-(i+.5)*width)<width*.5+margin &&
                    std::abs(focusStep*fz+az-(j+.5)*width)<width*.5+margin;
                for (int group=0;group<(k?1:groups);++group) {
                    const int index=k ? coarseSlots+9*(k-1)+slot : groups*slot+group;
                    auto& tile=tiles[index];
                    float fraction;
                    if (!k) {
                        const auto bits=mix(soil^uint32_t(i)*0xd192ed03u^uint32_t(j)*0x94d049bbu);
                        const double phase=(group+double(bits&65535)/65536)/groups;
                        const double start=(2.65+1.35*phase)*lens;
                        const double full=(near+.35*phase)*lens;
                        // Zero before the cache slot wraps, independent of
                        // the view distance. No geometry changes under 1.4 m.
                        const double reach=2.47-.15*phase;
                        const float edge=ease((reach-std::hypot(dx,dz))/(reach-1.68));
                        fraction=edge*ease((start-distance)/(start-full));
                    } else {
                        fraction=ease((far-distance)/(far-near));
                        // Let a retiring group settle beneath the soil before
                        // its slot wraps. Never translate separate bed tiles.
                        if (k==1 || k==3)
                            fraction*=ease((1.5-std::hypot(dx,dz))/.40);
                    }
                    // Prewarm the entire fine footprint before its
                    // uppermost fragment emerges from the bed.
                    if (fraction<=0 && !k) continue;
                    if (!ensureFacets(dev)) return false;
                    // A more detailed tile is still valid when backing out.
                    // Only replace it when inspecting a different footprint.
                    const bool refocus=inspect &&
                        (!tile.inspect || tile.focusX!=fx || tile.focusZ!=fz);
                    const bool missing=!tile.resident || tile.x!=i || tile.z!=j || tile.site!=frame;
                    if (missing || refocus) {
                        if (budget<=0 || emscripten_get_now()>=deadline) {
                            catchUp=true;
                            if (missing) continue;
                        } else {
                            if (!fill(dev,tile,bed,charts,i,j,k,group,inspect,fx,fz)) return false;
                            budget-=k==2 ? 3 : 1;
                        }
                    }
                    if (fraction<=0) continue;
                    if(tile.empty)continue;
                    tile.visible=true;
                    if (tile.bed && !powderBound) {
                        powderBound=true;
                        powderMaterial=tile.mesh.materials;
                        if (charts.first>=0) {
                            // The tile contributes real relief, but the
                            // mineral response on either side is identical.
                            auto& mat=powderMaterial.front();
                            mat=charts.fine.front();
                            mat.baseTex=1;
                            mat.normalTex=0;
                            const float tint=bed.groundTint/.6075f;
                            mat.baseColor={tint,tint,tint,1};
                        }
                    }
                    visibleLevel=std::max(visibleLevel,k==3 ? 3 : k ? 2 : 1);
                    const float remaining=1-fraction;
                    tile.offset=-remaining*remaining*(k==3 ? .000105f : k==2 ? .00045f : k==1 ? .00135f : .0041f);
                }
            }
        }
        return true;
    }
    bool prepare(aiverse::render::ModelDraw& draw) const {
        for (const auto& tile:tiles) if (draw.model==&tile.mesh) {
            if (!tile.visible) return false;
            if (tile.bed) draw.materials=&powderMaterial;
            draw.world=aiverse::render::mat4::translate({0,tile.offset,0});
            return true;
        }
        return false;
    }
    // Fragments narrower than a shadow texel only cost depth samples.
    bool casts(const Model* model,float texel) const {
        for (size_t i=0;i<tiles.size();++i) if (&tiles[i].mesh==model) {
            const auto& band=bands[int(i)<coarseSlots ? 0 : 1+(i-coarseSlots)/9];
            return !tiles[i].bed && texel<.13f*band.width/band.count;
        }
        return false;
    }
    void release(Device& dev) {
        for (auto& t:tiles) if (t.resident) {
            aiverse::render::releaseModel(dev,t.mesh);
            t.resident=t.visible=false;
        }
        if (facets.tex.valid()) dev.destroyTexture(facets.tex);
        if (pigment.tex.valid()) dev.destroyTexture(pigment.tex);
        for(auto* image:{&basalt,&fracture}) {
            if(image->tex.valid())dev.destroyTexture(image->tex);
            *image={};
        }
        powderMaterial.clear();
        facets={};
        pigment={};
        visibleLevel=0;
    }
};
}
