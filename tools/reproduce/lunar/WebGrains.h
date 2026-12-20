// GPU-TWIN: exempt — cosmetic mesh authoring only. Renderer3D handles
// visibility, surface lighting, temporal reprojection and shadow casting.
#pragma once
#include "WebGround.h"
#include "engine/render/Renderer3D.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace lunar::flight {
class WebGrains {
    using Model=aiverse::render::Model;
    using Device=aiverse::gfx::Device;
    struct Band { float width; int count; };
    // Two interleaved populations per coarse cell, each with a separate
    // stable onset. The finer beds share edges and stay on one datum.
    static constexpr int coarseSide=5,groups=2,coarseSlots=coarseSide*coarseSide*groups;
    static constexpr std::array<Band,4> bands{{
        {.78f,26}, {.245f,32}, {.072f,39}, {.023f,70}
    }};
    struct Tile {
        Model mesh;
        int x=0,z=0,focusX=0,focusZ=0;
        bool inspect=false;
        uint32_t site=0;
        float offset=0;
        bool resident=false,visible=false;
    };
    std::array<Tile,coarseSlots+9*(bands.size()-1)> tiles;
    int visibleLevel=0;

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
    aiverse::render::Image facets,pigment;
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
        // At the 2 cm stop a texel spans 20 microns. Independent dust,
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
            const float amp=(.22f+.39f*float((b>>12)&255)/255)*r;
            for (int j=int(y-r);j<=int(y+r);++j) for (int k=int(x-r);k<=int(x+r);++k) {
                const float dx=k-x,dy=j-y;
                const float t=1-(dx*dx+dy*dy)/(r*r);
                if (amp*t>at(k,j)) {
                    at(k,j)=amp*t;
                    pigment.rgba[4*((k&(side-1))+side*(j&(side-1)))]=shade;
                }
            }
        }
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
            const int value=std::clamp((color[0]?int(color[0]):164)+dust/4,42,255);
            color[0]=color[1]=color[2]=uint8_t(value);
            color[3]=255;
        }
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
                     uint32_t key,int n,float radius,float colour,float hue) {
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
            const float raise=(ridge+(chip-.51f)*.39f*inv)*radius;
            r::ModelVertex vertex{};
            vertex.pos=p+outward*raise;
            vertex.nrm={};
            const float value=colour*(.52f+.51f*fleck+.27f*crack+.09f*vein+
                                       (fleck>.94f ? .46f : 0.f));
            const float tint=hue+.056f*(chip-.5f);
            auto channel=[&](float scale) {
                return uint32_t(std::clamp(value*scale,0.f,1.f)*255);
            };
            vertex.color=0xff000000u|channel(1+tint)|(channel(1)<<8)|(channel(1-tint)<<16);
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
        const auto axis=r::normalize(B.pos-A.pos);
        const auto across=r::cross(pole,axis);
        for (size_t i=start;i<mesh.vertices.size();++i) {
            auto& v=mesh.vertices[i];
            v.nrm=r::normalize(r::normalize(v.nrm)+pole*.12f);
            v.uv={r::dot(axis,v.pos),r::dot(across,v.pos)};
            const auto t=r::normalize(r::cross(across,v.nrm));
            v.tangent={t.x,t.y,t.z,1};
        }
    }

    struct Powder { float lift,tint; };
    // Two physical size ranges share the same world coordinates. A
    // jittered impact and its ejecta fit within one corner's support,
    // so four corners are sufficient even across negative tile indices.
    static Powder powder(double x,double z,uint32_t site,bool fine) {
        // Low frequency settling is shared across tile boundaries and
        // both fine scales. Small pits collect denser, darker dust.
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
        const float swell=settling(337*x+193*z,337*z-193*x,41401u);
        const float clump=settling(1213*x-786*z,1213*z+786*x,2219u);
        Powder out{.000456f+.000185f*swell+.000091f*clump,.105f*swell+.09f*clump};
        x+=.00016*clump;
        z+=.00013*swell;
        auto impacts=[&](double spacing,uint32_t salt) {
            const double a=x/spacing,b=z/spacing;
            const int ix=int(std::floor(a)),iz=int(std::floor(b));
            const float dx=float(a-ix),dz=float(b-iz);
            const uint32_t origin=uint32_t(ix)*0xd192ed03u+uint32_t(iz)*0x94d049bbu+salt;
            for (int i=0;i<4;++i) {
                const auto k=mix(origin+(i&1)*0xd192ed03u+(i>>1)*0x94d049bbu);
                if ((k&7)<(spacing<.002 ? 5u : 2u)) continue;
                const float u=dx-(i&1)+.0027f*(float((k>>3)&255)-127.5f);
                const float v=dz-(i>>1)+.0027f*(float((k>>11)&255)-127.5f);
                const float r=.215f+.00047f*float((k>>19)&255);
                const float q=((u+.085f*v)*(u+.085f*v)+v*v)/(r*r);
                if (q>=2.56f) continue;
                const float d=std::sqrt(q);
                const float age=float(k>>27)/31;
                const float bowl=1-ease((d-.07f)*1.13f);
                const float rim=ease((d-.42f)*1.77f)*ease((1.6f-d)*1.6f);
                out.lift+=float(spacing)*r*(.267f-.101f*age)*(.60f*rim-.76f*bowl);
                out.tint+=.137f*rim-.108f*bowl;
            }
        };
        impacts(.00626,site+0x9e3779b9u);
        out.lift=std::max(out.lift,.000042f);
        if (fine) {
            out.lift+=.000172f;
            out.lift+=.000042f*settling(2881*x+967*z,2881*z-967*x,1453u);
            impacts(.00126,site+0x1bd11bdau);
        }
        return out;
    }

    bool fill(Device& device,Tile& tile,const WebGround& bed,
                     int tx,int tz,uint32_t site,int band,int group,bool inspect,int fx,int fz) {
        namespace r=aiverse::render;
        Model& m=tile.mesh;
        if (tile.resident) r::releaseModel(device,m);
        tile.resident=false;
        tile.x=tx; tile.z=tz; tile.site=site;
        tile.inspect=inspect; tile.focusX=fx; tile.focusZ=fz;
        const auto [width,count]=bands[band];
        const float spacing=width/count;
        const uint32_t salt=mix(site+uint32_t(band)*0x9e3779b9u)^
                            mix(uint32_t(tx)*0x632be5abu)^mix(uint32_t(tz)*0x85157af5u);
        m.path="genesis/lunar/grains";
        m.batching.autoLod=false;
        m.vertices.clear();
        m.indices.clear();
        const int cells=band==3 ? 210 : band==2 ? 120 : 0;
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
            const double step=double(width)/cells;
            const float relief=band==3 ? .000039f : .000041f;
            auto point=[&](int i,int j,float* shade=nullptr) {
                const int a=tx*cells+i,b=tz*cells+j;
                const uint32_t bits=mix(site^mix(uint32_t(a))^mix(0x9e3779b9u+uint32_t(b)));
                const float f=float(bits&1023)/1023;
                const float chip=float((bits>>10)&255)/255;
                const double x=step*(a+.42*(double((bits>>18)&127)/127-.5));
                const double z=step*(b+.42*(double(bits>>25)/127-.5));
                const auto dust=powder(x,z,site,band==3);
                const float light=std::max(0.f,dust.tint);
                const float grain=.31f*chip+.69f*f;
                const float fleck=chip>.954f ? .163f : chip<.06f ? -.162f : 0.f;
                if (shade) *shade=.49f+.235f*grain+.72f*dust.tint+fleck;
                const float lift=dust.lift+relief*grain*(1+2.7f*light);
                return r::float3{float(x),float(bed.height(x,z))+lift,float(z)};
            };
            for (int j=0;j<=cells;++j) for (int i=0;i<=cells;++i) {
                const int a=tx*cells+i,b=tz*cells+j;
                const uint32_t bits=mix(site^mix(uint32_t(a))^mix(0x9e3779b9u+uint32_t(b)));
                const uint32_t k=uint32_t(m.vertices.size());
                r::ModelVertex vertex{};
                float tint=0;
                vertex.pos=point(i,j,&tint);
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
                const auto dx=(at(i+1,j)-at(i-1,j))*scale;
                const auto dz=(at(i,j+1)-at(i,j-1))*scale;
                m.vertices[j*(cells+1)+i].nrm=r::normalize(r::cross(dz,dx));
            }
        }
        // Sparse angular fragments between centimetre clasts. A separate
        // stream keeps all larger stones fixed when fragment counts change.
        if (band==0) for (uint32_t i=group;i<1700;i+=groups) {
            const auto key=mix(salt+0x9e3779b9u+i);
            const double x=width*(tx+double(key&65535)/65536+jitter(key));
            const double z=width*(tz+double(key>>16)/65536+jitter(key^0x73ea41u));
            const auto bits=mix(key);
            const float radius=.00023f+.00091f*float(bits&255)/255;
            const float top=radius*(.21f+.55f*float((bits>>8)&255)/255);
            const float angle=6.2831853f*float(bits>>16)/65536;
            const float u=radius*std::cos(angle),v=radius*std::sin(angle);
            const float y=float(bed.height(x,z));
            const uint32_t first=uint32_t(m.vertices.size());
            auto emit=[&](float dx,float dz,float h,float tint) {
                auto& p=m.vertices.emplace_back();
                p.pos={float(x)+dx,y+h,float(z)+dz};
                p.nrm=r::normalize(r::float3{dx/radius,.62f,dz/radius});
                const auto t=r::normalize(r::cross({0,0,1},p.nrm));
                p.tangent={t.x,t.y,t.z,1};
                p.color=0xff000000u|0x010101u*uint32_t(tint*(113+(bits>>25)));
            };
            emit(.16f*u,.16f*v,top,1);
            emit(u,v,-.15f*radius,.6f);
            emit(-.58f*u-.74f*v,-.58f*v+.74f*u,-.15f*radius,.72f);
            emit(-.73f*u+.52f*v,-.73f*v-.52f*u,-.15f*radius,.8f);
            m.indices.insert(m.indices.end(),{first,first+2,first+1,first,first+3,first+2,first,first+1,first+3});
        }
        for (int j=0;j<count;++j) for (int i=0;i<count;++i) {
            const auto key=mix(salt+uint32_t(j*count+i));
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
            const double x=double(width)*(tx+(i+random())/count+(band?0:jitter(key)));
            const double z=double(width)*(tz+(j+random())/count+(band?0:jitter(key^0x58ab03u)));
            const float size=random();
            // The broad field contains partly buried gravel, not a
            // centimetre rock in every 30 mm cell. Keep a long fine tail.
            const float radius=band==3 ? .000033f+.000091f*size*size :
                               band==2 ? .00005f+.00018f*size*size :
                               spacing*(.024f+.22f*size*size*size);
            const float height=radius*(.19f+.49f*random())*(band>=2?.75f:.69f);
            const float base=band>=2 ? powder(x,z,site,band==3).lift+.000021f : 0.f;
            const float aspect=.41f+.56f*random();
            const float angle=6.2831853f*random();
            const float cs=std::cos(angle),sn=std::sin(angle);
            const float lean=(random()-.5f)*.60f;
            const float colour=.29f+.44f*random()+.23f*random();
            const float hue=(random()-.5f)*.13f;
            const uint32_t begin=uint32_t(m.vertices.size());
            const uint32_t sides=4+state%3;
            auto emit=[&](float u,float v,float altitude,r::float3 normal,float occlusion) {
                const double px=x+radius*(cs*u-sn*v),pz=z+radius*(sn*u+cs*v);
                r::ModelVertex vertex{};
                vertex.pos={float(px),float(bed.height(px,pz))+base+altitude,float(pz)};
                vertex.nrm=r::normalize(normal);
                const auto t=r::normalize(r::cross({0,0,1},vertex.nrm));
                vertex.tangent={t.x,t.y,t.z,1};
                const auto channel=[&](float factor) {
                    return uint32_t(std::clamp(colour*occlusion*factor,0.f,1.f)*255);
                };
                vertex.color=0xff000000u|channel(1+hue)|(channel(1)<<8)|(channel(1-hue)<<16);
                m.vertices.push_back(vertex);
            };
            // Angular crowns, asymmetric fractured shoulders and an embedded
            // rim. Every contact samples the actual bed triangles on slopes.
            emit(lean,0,height,{cs*lean,1,sn*lean},1);
            for (uint32_t s=0;s<sides;++s) {
                const float theta=(s+.34f*random())*6.2831853f/sides;
                const float dx=std::cos(theta),dz=std::sin(theta);
                const float extent=.76f+.34f*random();
                const float u=extent*dx,v=extent*dz*aspect;
                const float nx=cs*dx-sn*dz,nz=sn*dx+cs*dz;
                const float cut=.46f+.42f*random();
                const float lift=.31f+.51f*random();
                emit(cut*u+(1-cut)*lean,cut*v,lift*height,
                     {nx,1.48f*lift,nz},.82f+.18f*random());
                emit(u,v,-.13f*radius,{nx,.13f,nz},.48f);
            }
            // A 16 mm snap keeps the detail footprint stationary during
            // small pans. Only clasts near the eye need microscopic relief.
            if (inspect && radius>.00066f &&
                std::hypot(x-.016*fx,z-.016*fz)<.025+radius) {
                const int n=std::clamp(int(radius/.000155f),5,17);
                for (uint32_t s=0;s<sides;++s) {
                    const uint32_t a=begin+1+2*s,b=begin+1+2*((s+1)%sides);
                    crag(m,begin,b,a,begin,state,n,radius,colour,hue);
                    crag(m,a,b,b+1,begin,state,n,radius,colour,hue);
                    crag(m,a,b+1,a+1,begin,state,n,radius,colour,hue);
                }
                continue;
            }
            // Break the larger facets with asymmetric cleavage planes. The
            // interior vertex is shared by three faces; boundary vertices are
            // untouched, so different fracture counts cannot open cracks.
            const int depth=radius>.0015f ? 1 : 0;
            auto fracture=[&](auto&& self,uint32_t a,uint32_t b,uint32_t c,int level)->void {
                if (!level) {
                    m.indices.insert(m.indices.end(),{a,b,c});
                    return;
                }
                const auto& A=m.vertices[a];
                const auto& B=m.vertices[b];
                const auto& C=m.vertices[c];
                const float f=.18f+.27f*random(),g=.18f+.28f*random();
                const auto u=(B.pos-A.pos)*(1.f/radius),v=(C.pos-A.pos)*(1.f/radius);
                const auto face=r::normalize(r::cross(u,v));
                const auto avg=r::normalize(A.nrm+B.nrm+C.nrm);
                const float fleck=random(),cut=random()-.45f;
                const auto n=r::normalize(avg*.16f+face*.84f+u*(cut*.62f)+v*((fleck-.5f)*.58f));
                r::ModelVertex mid{};
                mid.pos=A.pos+(u*f+v*g+face*(cut*(level==depth ? .13f : .055f)))*radius;
                mid.nrm=n;
                const auto t=r::normalize(r::cross({0,0,1},n));
                mid.tangent={t.x,t.y,t.z,1};
                const float inclusion=fleck>.91f ? 1.48f : .56f+.53f*fleck;
                auto channel=[&](float tint) {
                    return uint32_t(std::clamp(colour*inclusion*tint,0.f,1.f)*255);
                };
                mid.color=0xff000000u|channel(1+hue)|(channel(1)<<8)|(channel(1-hue)<<16);
                const auto k=uint32_t(m.vertices.size());
                m.vertices.push_back(mid);
                self(self,a,b,k,level-1);
                self(self,b,c,k,level-1);
                self(self,c,a,k,level-1);
            };
            for (uint32_t s=0;s<sides;++s) {
                const uint32_t a=begin+1+2*s,b=begin+1+2*((s+1)%sides);
                fracture(fracture,begin,b,a,depth);
                fracture(fracture,a,b,b+1,depth);
                fracture(fracture,a,b+1,a+1,depth);
            }
        }
        for (auto& vertex:m.vertices) {
            if (vertex.uv.x==0 && vertex.uv.y==0) grainsUV(vertex);
        }
        m.images={facets,pigment};
        for (auto& image:m.images) image.borrowedTexture=true;
        m.materials.resize(1);
        auto& surface=m.materials[0];
        surface.baseColor={.789f,.778f,.763f,1};
        surface.baseTex=1;
        surface.roughness=.91f;
        surface.normalTex=0;
        surface.normalScale=band>=2 ? 1.02f : .94f;
        surface.uvScale={97.f,97.f};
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
    // LunarGravel emits contiguous fans with an optional shoulder.
    // Use one subdivision count for every face of a connected stone.
    static void finishGravel(Model& m) {
        namespace r=aiverse::render;
        auto faces=std::move(m.indices);
        m.indices.clear();
        m.indices.reserve(faces.size()*2);
        for (auto& v:m.vertices) {
            v.uv={v.pos.x+.38f*v.pos.y,v.pos.z-.34f*v.pos.y};
            const auto t=r::normalize(r::cross(v.nrm,r::float3{0,-.34f,1}));
            v.tangent={t.x,t.y,t.z,-1};
        }
        uint32_t first=0;
        for (size_t j=0;j<faces.size();) {
            const size_t start=j;
            uint32_t end=first;
            do {
                end=std::max({end,faces[j]+1,faces[j+1]+1,faces[j+2]+1});
                j+=3;
            } while (j<faces.size() && faces[j]<end);
            const auto apex=m.vertices[first].pos;
            const float distance=std::hypot(apex.x,apex.z);
            float radius=0;
            for (auto i=first+1;i<end;++i) {
                const auto p=m.vertices[i].pos-apex;
                radius=std::max(radius,std::hypot(p.x,p.z));
            }
            const float pitch=distance<9.f ? .009f : distance<17.f ? .025f : .087f;
            const int n=std::min(12,int(radius/pitch));
            if (n<2 || distance>25.f) {
                m.indices.insert(m.indices.end(),faces.begin()+start,faces.begin()+j);
            } else {
                const auto colour=float(m.vertices[first].color&255)/255;
                for (auto i=start;i<j;i+=3) {
                    const auto off=m.vertices.size();
                    crag(m,faces[i],faces[i+1],faces[i+2],first,mix(first),n,radius,colour,.025f);
                    const auto a=m.vertices[faces[i]].pos;
                    const auto U=r::normalize(m.vertices[faces[i+1]].pos-a);
                    const auto V=r::normalize(r::cross(U,m.vertices[faces[i+2]].pos-a));
                    const auto W=r::cross(V,U);
                    for (auto k=off;k<m.vertices.size();++k) {
                        auto& v=m.vertices[k];
                        v.uv={r::dot(U,v.pos),r::dot(W,v.pos)};
                        const auto t=r::normalize(r::cross(W,v.nrm));
                        v.tangent={t.x,t.y,t.z,1};
                    }
                }
            }
            first=end;
        }
        auto& p=m.meshes.front().primitives.front();
        p.indexCount=uint32_t(m.indices.size());
        p.vertexCount=uint32_t(m.vertices.size());
        m.markGeometryChanged();
        m.finalize();
    }
    static void bindGravel(Model& stones,const Model& ground) {
        stones.images=ground.images;
        for (auto& image:stones.images) {
            image.borrowedTexture=true;
            image.virtualAlphaMask={};
        }
        auto& material=stones.materials.front();
        material=ground.materials.front();
        material.baseColor={.49f,.477f,.46f,1};
        material.uvScale={11.f,11.f};
        material.normalScale=.74f;
        material.roughness=.94f;
        material.vertexColors=true;
        stones.markMaterialChanged();
    }

    static constexpr int slots=coarseSlots+9*int(bands.size()-1);
    Model* model(int i) { return &tiles[i].mesh; }
    bool owns(const Model* model) const {
        for (const auto& t:tiles) if (&t.mesh==model) return true;
        return false;
    }
    bool active() const { return visibleLevel>0; }
    int level() const { return visibleLevel; }

    bool update(Device& dev,const WebGround& bed,double x,double z,double distance,
                uint32_t seed,bool enabled) {
        for (auto& t:tiles) t.visible=false;
        visibleLevel=0;
        // A fixed modulo cache bounds the number of GPU resources. Keep
        // it across nearby zoom reversals, retire it on a wider departure.
        if (!enabled || distance>=4.) {
            if ((!enabled || distance>=6.) && facets.tex.valid()) release(dev);
            return true;
        }
        const int fx=int(std::round(x/.016)),fz=int(std::round(z/.016));
        for (int k=0;k<int(bands.size());++k) {
            const auto [width,count]=bands[k];
            const int side=k ? 3 : coarseSide;
            const int cx=int(std::floor(x/width)),cz=int(std::floor(z/width));
            // Fine layers start earlier than the resolvable range, keeping
            // the 85 mm and 20 mm inspection stops fully populated.
            const double far=k==3 ? .041 : k==2 ? .145 : k==1 ? .455 : 4.;
            const double near=k==3 ? .022 : k==2 ? .086 : k==1 ? .245 : 1.4;
            if (distance>=far) break;
            const double margin=.025+.6*width/count+(k ? 0 : .18*width);
            for (int j=cz-side/2;j<=cz+side/2;++j) for (int i=cx-side/2;i<=cx+side/2;++i) {
                const int slot=side*wrap(j,side)+wrap(i,side);
                const double dx=x/width-(i+.5),dz=z/width-(j+.5);
                const bool inspect=k<3 && distance<.061 &&
                    std::abs(.016*fx-(i+.5)*width)<width*.5+margin &&
                    std::abs(.016*fz-(j+.5)*width)<width*.5+margin;
                for (int group=0;group<(k?1:groups);++group) {
                    const int index=k ? coarseSlots+9*(k-1)+slot : groups*slot+group;
                    auto& tile=tiles[index];
                    float fraction;
                    if (!k) {
                        const auto bits=mix(seed^uint32_t(i)*0xd192ed03u^uint32_t(j)*0x94d049bbu);
                        const double phase=(group+double(bits&65535)/65536)/groups;
                        const double start=2.65+1.35*phase;
                        const double full=near+.35*phase;
                        // Zero before the cache slot wraps, independent of
                        // the view distance. No geometry changes under 1.4 m.
                        const double reach=2.47-.15*phase;
                        const float edge=ease((reach-std::hypot(dx,dz))/(reach-1.68));
                        fraction=edge*ease((start-distance)/(start-full));
                    } else fraction=ease((far-distance)/(far-near));
                    if (fraction<=0) continue;
                    if (!ensureFacets(dev)) return false;
                    // A more detailed tile is still valid when backing out.
                    // Only replace it when inspecting a different footprint.
                    const bool refocus=inspect &&
                        (!tile.inspect || tile.focusX!=fx || tile.focusZ!=fz);
                    if ((!tile.resident || tile.x!=i || tile.z!=j || tile.site!=seed || refocus) &&
                        !fill(dev,tile,bed,i,j,seed,k,group,inspect,fx,fz)) return false;
                    tile.visible=true;
                    visibleLevel=k==3 ? 3 : k ? 2 : 1;
                    const float remaining=1-fraction;
                    tile.offset=-remaining*remaining*(k==3 ? .00125f : k==2 ? .00155f : .55f*width/count);
                }
            }
        }
        return true;
    }
    bool prepare(aiverse::render::ModelDraw& draw) const {
        for (const auto& tile:tiles) if (draw.model==&tile.mesh) {
            if (!tile.visible) return false;
            draw.world=aiverse::render::mat4::translate({0,tile.offset,0});
            return true;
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
        facets={};
        pigment={};
        visibleLevel=0;
    }
};
}
