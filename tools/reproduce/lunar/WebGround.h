// GPU-TWIN: exempt — static mesh decoding for presentation. Renderer3D
// owns filtered material sampling and all dynamic surface shading.
#pragma once
#include "WebRegion.h"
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
    static constexpr int n=321,rings=768,spokes=512;
private:
    static constexpr double tau=2*std::numbers::pi;
    using Point=aiverse::render::float3;
    std::vector<Point> positions;
    std::vector<uint32_t> seam;
    double reference=0;
    std::vector<float> axis;

public:
    double datum() const { return reference; }
    bool build(aiverse::render::Model& m,double latitude,double longitude) {
        namespace r=aiverse::render;
        if (m.meshes.size()!=1 || m.materials.size()!=1 || m.nodes.size()!=1) return false;
        const auto& original=ApolloGrid::instance().axis;
        if (!WebAtlas::ready() || original.empty()) return false;
        // Only the uniformly sampled 120 m square uses a Cartesian grid.
        constexpr int first=(ApolloGrid::n-n)/2;
        axis.assign(original.begin()+first,original.begin()+first+n);
        const MareSurface field(latitude,longitude);
        reference=field.datum();
        auto& material=m.materials.front();
        if (material.baseTex<0 || material.normalTex<0) return false;
        material.macro={};
        material.vertexColors=true;
        material.baseColor={1.f,.985f,.97f,1.f};
        m.batching.autoLod=false;
        constexpr int count=n*n+rings*spokes;
        m.vertices.clear();
        m.vertices.reserve(count);
        m.indices.clear();
        m.indices.reserve(6*count);
        auto add=[&](double x,double z) {
            const auto soil=field.sample(x,z);
            auto& v=m.vertices.emplace_back();
            v.pos={float(x),soil.height,float(z)};
            v.color=0xff000000u|0x010101u*uint32_t(255*soil.tint);
            v.nrm={0,0,0};
            return uint32_t(m.vertices.size()-1);
        };
        auto triangle=[&](uint32_t a,uint32_t b,uint32_t c) {
            auto& A=m.vertices[a];
            auto& B=m.vertices[b];
            auto& C=m.vertices[c];
            const auto normal=r::cross(B.pos-A.pos,C.pos-A.pos);
            A.nrm=A.nrm+normal;
            B.nrm=B.nrm+normal;
            C.nrm=C.nrm+normal;
            m.indices.insert(m.indices.end(),{a,b,c});
        };
        for (int j=0;j<n;++j) for (int i=0;i<n;++i) {
            const auto k=add(axis[i],axis[j]);
            if (i && j) {
                triangle(k-n-1,k-1,k-n);
                triangle(k-n,k-1,k);
            }
        }
        // Merge the 1280 square perimeter edges with the first 512
        // angular intervals. Subsequent rings have common azimuths and
        // a radial pitch close to their transverse pitch at every scale.
        struct Edge { uint32_t index; double turn; };
        std::vector<Edge> inner,outer;
        inner.reserve(4*n);
        outer.reserve(4*n);
        for (int side=0;side<4;++side) for (int i=0;i<n-1;++i) {
            const int last=n-1;
            const int index=side==0 ? last+i*n : side==1 ? n*n-1-i :
                            side==2 ? (last-i)*n : i;
            const double turn=.25*side+.125+std::atan2(axis[i],axis.back())/tau;
            inner.push_back({uint32_t(index),turn});
        }
        const auto seamBegin=m.indices.size();
        for (int band=1;band<=rings;++band) {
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
        positions.clear();
        positions.reserve(count);
        for (auto& v:m.vertices) {
            positions.push_back(v.pos);
            v.nrm=r::normalize(v.nrm);
            terrainUV(v);
        }
        m.meshes[0]={};
        auto& p=m.meshes[0].primitives.emplace_back();
        p.material=0;
        p.indexCount=uint32_t(m.indices.size());
        p.vertexCount=uint32_t(m.vertices.size());
        m.finalize();
        return true;
    }

    // Use the uploaded triangle planes, even outside the uniform core.
    // The angular column and a binary search identify the ring quad.
    double height(double x,double z) const {
        if (positions.empty()) return 0;
        if (std::max(std::abs(x),std::abs(z))>axis.back()) {
            double turn=std::atan2(z,x)/tau+.125;
            if (turn<0) turn+=1;
            const int j=int(turn*spokes)%spokes;
            auto edge=[&](int row,int side)->const Point& {
                return positions[n*n+row*spokes+(j+side)%spokes];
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
        if (s+t<=1) return positions[a].y*(1-s-t)+positions[a+1].y*s+positions[a+n].y*t;
        return positions[a+n+1].y*(s+t-1)+positions[a+1].y*(1-t)+positions[a+n].y*(1-s);
    }
};
}
