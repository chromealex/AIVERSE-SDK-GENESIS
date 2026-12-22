// GPU-TWIN: exempt — static mesh decoding for presentation. Renderer3D
// owns filtered material sampling and all dynamic surface shading.
#pragma once
#include "WebBudget.h"
#include "WebRegion.h"
#include "WebTracks.h"
#include "engine/render/Model.h"
#include "WebTerrainUV.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <vector>

namespace lunar::flight {
class WebGround {
public:
    static constexpr double apolloApproachX=-6.;
    // Set once from the device budget before the first build.
    inline static int n=321,rings=896,spokes=640;
private:
    static constexpr double tau=2*std::numbers::pi;
    using Point=aiverse::render::float3;
    std::vector<Point> positions,meshNormals;
    using UV=decltype(aiverse::render::ModelVertex{}.uv);
    std::vector<UV> meshUV;
    std::vector<uint8_t> pigments;
    WebTracks tracks;
    std::vector<uint32_t> seam;
    std::vector<bool> diagonal;
    double reference=0;
    std::vector<float> axis;

public:
    // A rigid landing footprint follows the local grade. Settle only
    // residual procedural bumps, with a skirt outside the contact area.
    struct Footprint {
        float x,z,radius;
        bool fourPads=false,impact=false;
        float y=0,gx=0,gz=0,phase=0;
        bool rover=false;
        void fit(const MareSurface& field) {
            y=field.sample(x,z).height;
            const float r=radius;
            gx=(field.sample(x+r,z).height-field.sample(x-r,z).height)/(2*r);
            gz=(field.sample(x,z+r).height-field.sample(x,z-r).height)/(2*r);
        }
        aiverse::render::mat4 pose() const {
            using M=aiverse::render::mat4;
            const float roll=std::atan(gx);
            return M::rotateZ(roll)*M::rotateX(-std::atan(gz*std::cos(roll)));
        }
        void settle(Point& p) const {
            const float dx=p.x-x,dz=p.z-z;
            const float skirt=std::max(.7f,radius*.45f);
            // Include the triangles under the outer edge of each pad.
            const float margin=.24f+.7f*std::min(1.f,(std::max(std::abs(x),std::abs(z))+radius)/55.f);
            if(std::max(std::abs(dx),std::abs(dz))>radius+margin+skirt) return;
            const float t=std::clamp((std::hypot(dx,dz)-radius-margin)/skirt,0.f,1.f);
            float surface=y+gx*dx+gz*dz;
            if(impact) {
                // Preserve local roughness inside the bowl. Warp the rim in
                // azimuth, then taper back to the support plane under fragments.
                const float r=std::hypot(dx,dz);
                if(r<1.93f) {
                    const float a=std::atan2(dz,dx)+phase;
                    const float ripple=std::sin(5*a)+.52f*std::sin(11*a+.5f)+.23f*std::sin(23*a);
                    // Slumped sectors cut through the crest and deposit material
                    // partway down the wall. Keep angular effects off the centre.
                    const float cut=std::clamp(.85f*std::sin(3*a+phase)+.53f*std::sin(8*a)+.24f*ripple,0.f,1.f);
                    const float q=r/(1.27f+.103f*ripple-.09f*cut);
                    const float slump=std::max(0.f,1-std::abs(q-.74f)*4.3f);
                    const float wall=std::clamp(1-q*q,0.f,1.f);
                    const float rim=std::max(0.f,1-std::abs(q-1)*3.6f);
                    const float noise=std::sin(22*dx+5*dz+phase)*std::sin(19*dz-7*dx)+
                        .48f*std::sin(39*dx+41*dz+std::sin(25*dz));
                    const float blend=std::clamp((1.93f-r)*3.5f,0.f,1.f);
                    surface+=blend*(-.38f*wall+(.155f+.049f*ripple-.158f*cut)*rim*rim+
                        .092f*cut*slump*slump+
                        (.018f+.029f*rim+.013f*slump)*noise+.38f*std::clamp(p.y-surface,-.09f,.09f));
                }
            }
            p.y=std::lerp(surface,p.y,t*t*(3-2*t));
        }
    };
    std::vector<Footprint> footprints;
    float groundTint=1;
    size_t coreSize=n*n;
    float wheelYaw(double x,double z,bool landing) const {return tracks.wheelYaw(x,z,landing);}
    double datum() const { return reference; }
    // Half width of the carved core, in metres.
    float coreReach() const { return axis.empty()?0.f:axis.back(); }
    const std::vector<uint32_t>& joint() const { return seam; }
    uint32_t coreIndices=0;
    const WebGround* pressed=nullptr;
    std::vector<std::pair<float,uint8_t>> uncut;
    static auto emit(aiverse::render::Model& m) {
        namespace r=aiverse::render;
        return [&m](uint32_t a,uint32_t b,uint32_t c) {
            auto& A=m.vertices[a];
            auto& B=m.vertices[b];
            auto& C=m.vertices[c];
            const auto normal=r::cross(B.pos-A.pos,C.pos-A.pos);
            A.nrm=A.nrm+normal;
            B.nrm=B.nrm+normal;
            C.nrm=C.nrm+normal;
            m.indices.insert(m.indices.end(),{a,b,c});
        };
    }
    void triangulate(aiverse::render::Model& m,auto triangle) {
        for (int j=1;j<n;++j) for (int i=1;i<n;++i) {
            const auto k=uint32_t(j*n+i);
            if (tracks.refine(m,k-n-1,n,triangle)) continue;
            // Avoid running the same diagonal across every crater wall.
            // Choose the shorter edge in 3D and retain it for collision
            // and procedural grains, which must use these exact planes.
            auto y=[&](uint32_t i){return m.vertices[i].pos.y;};
            if (std::abs(y(k)-y(k-n-1))<std::abs(y(k-1)-y(k-n))) {
                diagonal[k-n-1]=true;
                triangle(k-n-1,k-1,k);
                triangle(k-n-1,k,k-n);
            } else {
                triangle(k-n-1,k-1,k-n);
                triangle(k-n,k-1,k);
            }
        }
        tracks.finish(m,n);
        coreSize=m.vertices.size();
        coreIndices=uint32_t(m.indices.size());
    }
    // `chart` holds the coordinates of the leading vertices, if known.
    void cacheVertices(aiverse::render::Model& m,size_t start,size_t end,
                       const std::vector<aiverse::render::float2>* chart=nullptr) {
        const auto count=m.vertices.size();
        if(!start) {
            positions.resize(count);
            meshNormals.resize(count);
            meshUV.resize(count);
            pigments.resize(count);
        }
        for(size_t i=start;i<end;++i) {
            auto& v=m.vertices[i];
            positions[i]=v.pos;
            meshNormals[i]=v.nrm=aiverse::render::normalize(v.nrm);
            if(chart && i<chart->size()) {
                v.uv=(*chart)[i];
                const auto t=aiverse::render::normalize(aiverse::render::cross(v.nrm,{-.362f,0,.932f}));
                v.tangent={t.x,t.y,t.z,-1};
            } else terrainUV(v);
            meshUV[i]=v.uv;
            pigments[i]=uint8_t(v.color&255);
        }
    }
    void cacheMesh(aiverse::render::Model& m,bool prepared=false,const std::vector<aiverse::render::float2>* chart=nullptr) {
        if(!prepared)cacheVertices(m,0,m.vertices.size(),chart);
        m.meshes[0]={};
        auto& p=m.meshes[0].primitives.emplace_back();
        p.material=0;
        p.indexCount=uint32_t(m.indices.size());
        p.vertexCount=uint32_t(m.vertices.size());
        m.finalize();
    }
    bool nearBoot(double x,double z) const { return tracks.nearBoot(x,z); }
    bool nearWheel(double x,double z) const { return tracks.nearWheel(x,z); }
    bool nearTrack(double x,double z) const {
        return !axis.empty() && std::max(std::abs(x),std::abs(z))<axis.back() && tracks.nearTrack(x,z);
    }
    // Three parts of similar length, so that a rebuild never holds one frame: press, shape, chart.
    void press(const WebGround& bed,const std::vector<WebTracks::Boot>& trail,double x,double z,double range) {
        axis=bed.axis;
        diagonal.assign(n*n,false);
        tracks.press(bed.tracks,axis,trail,x,z,range);
    }
    void shape(aiverse::render::Model& m,const WebGround& bed) {
        m.vertices.clear();m.indices.clear();
        m.vertices.reserve(n*n+tracks.additional());
        m.indices.reserve(6*m.vertices.capacity());
        for(int i=0;i<n*n;++i) {
            auto& v=m.vertices.emplace_back();
            v.pos=bed.positions[i];v.pos.y=bed.uncut[i].first;
            v.color=0xff000000u|0x010101u*bed.uncut[i].second;
            v.nrm={0,0,0};
        }
        triangulate(m,emit(m));
        m.markGeometryChanged();
    }
    void chart(aiverse::render::Model& m,const WebGround& bed) {
        // The grid keeps its positions on the ground plane. Phones reuse its
        // chart and evaluate only the vertices added for the tread.
        std::vector<aiverse::render::float2> plane;
        if(WebBudget::phone())plane.assign(bed.meshUV.begin(),bed.meshUV.begin()+n*n);
        cacheMesh(m,false,plane.empty()?nullptr:&plane);
    }
    struct Edge { uint32_t index; double turn; };
    std::vector<Edge> inner;
    int row=0,ring=0;
    size_t cached=0;
    void restart() { row=ring=0; cached=0; }
    bool complete() const { return ring>rings+1; }

    bool build(aiverse::render::Model& m,double latitude,double longitude,double focusX=0,bool staged=false) {
        namespace r=aiverse::render;
        const MareSurface field(latitude,longitude);
        std::vector<Edge> outer;
        if(!row) {
            pressed=nullptr;
            if (m.meshes.size()!=1 || m.materials.size()!=1 || m.nodes.size()!=1) return false;
            const auto& original=ApolloGrid::instance().axis;
            if (!WebAtlas::ready() || original.empty()) return false;
            // Retain the same vertex budget and square perimeter. Redistribute
            // samples continuously from 14 cm at the centre to 61 cm near
            // the first 74 cm radial ring. No per-view retessellation.
            const int step=320/(n-1),first=(ApolloGrid::n-321)/2;
            axis.resize(n);
            for(int i=0;i<n;++i)axis[i]=original[first+i*step];
            for (auto& x:axis) x-=float(60*.62/std::numbers::pi*std::sin(std::numbers::pi*x/60));
            // Concentrate the existing samples near the inspection point.
            // The profile is monotone and leaves both the perimeter and
            // surveyed equipment grids unchanged.
            if(footprints.empty())for(auto& x:axis)
                x*=1.f-.78f*std::exp(-x*x/12.f);
            diagonal.assign(n*n,false);
            reference=field.datum();
            tracks.clearContacts();
            for(auto& f:footprints) f.fit(field);
            for(auto& f:footprints) {
                // Co-located experiments (e.g. Apollo 16) must use a common
                // grade. The largest overlapping base owns that plane.
                for(const auto& g:footprints) {
                    if(g.radius<=f.radius || std::hypot(f.x-g.x,f.z-g.z)>f.radius+g.radius+1.6f) continue;
                    f.gx=g.gx;
                    f.gz=g.gz;
                    f.y=g.y+g.gx*(f.x-g.x)+g.gz*(f.z-g.z);
                }
                if(f.fourPads) {
                    // Flag base in web_apollo.py shares the descent stage plane.
                    // Keep the surrounding boot depressions clear of the pole.
                    tracks.protect(f.x-3.08f,f.z+3.03f,.42f);
                    // Preserve the EVA trail between the lunar module legs.
                    for(float a:{-4.1f,4.1f}) {
                        tracks.protect(f.x+a,f.z,.95f);
                        tracks.protect(f.x,f.z+a,.95f);
                    }
                } else if(!f.rover)tracks.protect(f.x,f.z,f.radius+.32f);
            }
            auto& material=m.materials.front();
            if (material.baseTex<0 || material.normalTex<0) return false;
            material.macro={};
            material.vertexColors=true;
            material.baseColor={1.f,.985f,.97f,1.f};
            m.batching.autoLod=false;
            if (!tracks.prepare(axis,latitude,longitude,focusX)) return false;
            const size_t count=n*n+rings*spokes+tracks.additional();
            m.vertices.clear();
            m.vertices.reserve(count);
            m.indices.clear();
            m.indices.reserve(6*count);
        }
        auto add=[&](double x,double z) {
            const auto soil=field.sample(x,z);
            auto& v=m.vertices.emplace_back();
            v.pos={float(x),soil.height,float(z)};
            if(std::max(std::abs(x),std::abs(z))<=60)
                for(const auto& f:footprints) f.settle(v.pos);
            v.color=0xff000000u|0x010101u*uint32_t(255*soil.tint);
            v.nrm={0,0,0};
            return uint32_t(m.vertices.size()-1);
        };
        auto triangle=emit(m);
        if(row<n) {
            const int end=staged ? std::min(n,row+48) : n;
            for(;row<end;++row)for(int i=0;i<n;++i)add(axis[i],axis[row]);
            if(row<n)return true;
            groundTint=float(m.vertices[(n*n)/2].color&255)/255.f;
            uncut.clear();
            for(const auto& v:m.vertices)uncut.emplace_back(v.pos.y,uint8_t(v.color));
            triangulate(m,triangle);
            // Merge the 1280 square perimeter edges with the first 640
            // angular intervals. Subsequent rings have common azimuths and
            // a radial pitch close to their transverse pitch at every scale.
            inner.clear();
            inner.reserve(4*n);
            outer.reserve(4*n);
            for (int side=0;side<4;++side) for (int i=0;i<n-1;++i) {
                const int last=n-1;
                const int index=side==0 ? last+i*n : side==1 ? n*n-1-i :
                                side==2 ? (last-i)*n : i;
                const double turn=.25*side+.125+std::atan2(axis[i],axis.back())/tau;
                inner.push_back({uint32_t(index),turn});
            }
            ring=1;
            if(staged)return true;
        }
        const auto seamBegin=m.indices.size();
        const int stop=staged ? std::min(rings+1,ring+28) : rings+1;
        for (;ring<stop;++ring) {
            const int band=ring;
            const double span=axis.back()*std::pow(1050000./axis.back(),double(band)/rings);
            const double u=std::min(1.,band/120.);
            const double roundness=u*u*(3-2*u);
            outer.clear();
            for (int j=0;j<spokes;++j) {
                const double turn=double(j)/spokes;
                const double x=std::cos(tau*(turn-.125)),z=std::sin(tau*(turn-.125));
                const double square=1/std::max(std::abs(x),std::abs(z));
                const double d=span*(square+(1-square)*roundness);
                outer.push_back({add(x*d,z*d),turn});
            }
            const auto ni=inner.size(),no=outer.size();
            inner.push_back({inner.front().index,1});
            outer.push_back({outer.front().index,1});
            size_t i=0,j=0;
            while (i<ni || j<no) {
                if (j==no || (i<ni && inner[i+1].turn<=outer[j+1].turn)) {
                    triangle(inner[i].index,inner[i+1].index,outer[j].index);
                    ++i;
                } else {
                    triangle(inner[i].index,outer[j+1].index,outer[j].index);
                    ++j;
                }
            }
            if (band==1) seam.assign(m.indices.begin()+seamBegin,m.indices.end());
            outer.pop_back();
            inner.swap(outer);
        }
        if(ring<=rings)return true;
        const size_t total=m.vertices.size();
        const size_t end=staged ? std::min(total,cached+24576) : total;
        cacheVertices(m,cached,end);
        cached=end;
        if(cached<total)return true;
        cacheMesh(m,true);
        ++ring;
        return true;
    }

    // Reuse the receiving mesh's interpolated normal on the powder bed.
    // Tiny real height differences belong in the grain derivative, but
    // differentiating the large triangles again would expose every edge.
    Point smoothNormal(double x,double z,float* pigment=nullptr,UV* uv=nullptr) const {
        if(pressed && std::max(std::abs(x),std::abs(z))<axis.back()) {
            const auto normal=pressed->smoothNormal(x,z,pigment,uv);
            // The carved copy keeps raw pigments. Relate them to this soil.
            if(pigment)*pigment*=pressed->groundTint/groundTint;
            return normal;
        }
        using aiverse::render::normalize;
        if (meshNormals.empty()) return {0,1,0};
        if (std::max(std::abs(x),std::abs(z))>axis.back()) {
            WebTracks::Hit q{};
            height(x,z,&q);
            return attributes(q,pigment,uv);
        }
        auto cell=[&](double v) {
            const int upper=int(std::upper_bound(axis.begin(),axis.end(),v)-axis.begin());
            return std::clamp(upper,1,n-1)-1;
        };
        const int i=cell(x),j=cell(z),a=i+n*j;
        const float u=float((x-axis[i])/(axis[i+1]-axis[i]));
        const float v=float((z-axis[j])/(axis[j+1]-axis[j]));
        WebTracks::Hit q;
        // Follow the same triangle and barycentric weights as the
        // host rasterizer. Re-evaluating the nonlinear chart on a denser
        // lattice would shift individual grains across the overlap.
        if (!tracks.hit(a,u,v,q,positions)) {
            const auto k=uint32_t(a);
            if (diagonal[a]) {
                if (v>u) q={k,k+n,k+n+1,1-v,v-u,u};
                else q={k,k+1,k+n+1,1-u,u-v,v};
            } else if (u+v<=1) q={k,k+1,k+n,1-u-v,u,v};
            else q={k+n+1,k+1,k+n,u+v-1,1-v,1-u};
        }
        return attributes(q,pigment,uv);
    }
    Point attributes(const WebTracks::Hit& q,float* pigment,UV* uv) const {
        const auto& N=meshNormals;
        if (pigment) *pigment=(pigments[q.a]*q.x+pigments[q.b]*q.y+pigments[q.c]*q.z)/
            std::max(1.f,255*groundTint);
        if (uv) {
            const auto& A=meshUV[q.a];
            const auto& B=meshUV[q.b];
            const auto& C=meshUV[q.c];
            *uv={A.x*q.x+B.x*q.y+C.x*q.z,A.y*q.x+B.y*q.y+C.y*q.z};
        }
        return aiverse::render::normalize(N[q.a]*q.x+N[q.b]*q.y+N[q.c]*q.z);
    }

    bool touchesSole(double x,double z,float radius) const {
        return tracks.touchesSole(axis,x,z,radius);
    }

    // Use the uploaded triangle planes, even outside the uniform core.
    // The angular column and a binary search identify the ring quad.
    double height(double x,double z,WebTracks::Hit* ringHit=nullptr) const {
        if(pressed && std::max(std::abs(x),std::abs(z))<axis.back())return pressed->height(x,z,ringHit);
        if (positions.empty()) return 0;
        if (std::max(std::abs(x),std::abs(z))>axis.back()) {
            double turn=std::atan2(z,x)/tau+.125;
            if (turn<0) turn+=1;
            const int j=int(turn*spokes)%spokes;
            auto edge=[&](int row,int side)->const Point& {
                return positions[coreSize+row*spokes+(j+side)%spokes];
            };
            auto orient=[&](const Point& a,const Point& b) {
                return (a.x-x)*(b.z-z)-(a.z-z)*(b.x-x);
            };
            int lo=0,hi=rings;
            while (lo<hi) {
                const int mid=(lo+hi)/2;
                if (orient(edge(mid,0),edge(mid,1))>=0) hi=mid;
                else lo=mid+1;
            }
            auto plane=[&](const Point& a,const Point& b,const Point& c) {
                const double u=orient(b,c),v=orient(c,a),w=orient(a,b);
                if (ringHit) {
                    const auto index=[&](const Point& p){return uint32_t(&p-positions.data());};
                    const double inv=1./(u+v+w);
                    *ringHit={index(a),index(b),index(c),float(u*inv),float(v*inv),float(w*inv)};
                }
                return (u*a.y+v*b.y+w*c.y)/(u+v+w);
            };
            if (lo==0) {
                // Irregular triangles occur only in this sub-metre strip.
                for (size_t i=0;i<seam.size();i+=3) {
                    const auto& a=positions[seam[i]];
                    const auto& b=positions[seam[i+1]];
                    const auto& c=positions[seam[i+2]];
                    if (orient(a,b)<=1e-8 && orient(b,c)<=1e-8 && orient(c,a)<=1e-8)
                        return plane(a,b,c);
                }
                lo=1;
            }
            lo=std::min(lo,rings-1);
            const auto& a=edge(lo-1,0);
            const auto& b=edge(lo-1,1);
            const auto& c=edge(lo,0);
            const auto& d=edge(lo,1);
            return orient(b,c)<=0 ? plane(a,b,c) : plane(b,d,c);
        }
        auto cell=[&](double v) {
            const int upper=int(std::upper_bound(axis.begin(),axis.end(),v)-axis.begin());
            return std::clamp(upper,1,n-1)-1;
        };
        const int i=cell(x),j=cell(z),a=i+n*j;
        const double s=std::clamp((x-axis[i])/(axis[i+1]-axis[i]),0.,1.);
        const double t=std::clamp((z-axis[j])/(axis[j+1]-axis[j]),0.,1.);
        WebTracks::Hit q;
        if(tracks.hit(a,s,t,q,positions))
            return positions[q.a].y*q.x+positions[q.b].y*q.y+positions[q.c].y*q.z;
        if (diagonal[a]) {
            if (t>s) return positions[a].y*(1-t)+positions[a+n].y*(t-s)+positions[a+n+1].y*s;
            return positions[a].y*(1-s)+positions[a+1].y*(s-t)+positions[a+n+1].y*t;
        }
        if (s+t<=1) return positions[a].y*(1-s-t)+positions[a+1].y*s+positions[a+n].y*t;
        return positions[a+n+1].y*(s+t-1)+positions[a+1].y*(1-t)+positions[a+n].y*(1-s);
    }
};
}
