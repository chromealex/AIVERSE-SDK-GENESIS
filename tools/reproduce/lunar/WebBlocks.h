// GPU-TWIN: exempt — static index authoring and per-view range selection.
#pragma once
#include "LunarGravel.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <vector>

namespace lunar::flight {
// Phone index layout for the landing mesh and the gravel. Each block is one
// node, so Renderer3D culls it on its own against the camera and the sun.
// Every level of detail indexes the same vertices: no second vertex buffer,
// no worker and no uploads while the camera moves.
class WebBlocks {
    using Model=aiverse::render::Model;
    using Point=aiverse::render::float3;
    static constexpr int levels=4;
    struct Range { uint32_t first=0,count=0; };
    struct Block {
        enum Kind { Core,Plain,Seam,Body,Link } kind;
        int band=0,level=0,inner=0;     // Link: ring stride on the core side
        Range range;
        Point lo,hi;                    // Core and Plain at the full level
    };
    struct Heap {
        Point lo,hi;
        Range range;
        std::vector<std::pair<float,uint32_t>> prefix;   // smallest size, index count
    };
    std::vector<Block> blocks;
    std::vector<Heap> heaps;
    std::vector<float> radius;
    std::vector<uint32_t> casts,plain;
    static void open(Model& m) { m.meshes.clear(); m.nodes.clear(); }
    static Range close(Model& m,uint32_t first) {
        Range r{first,uint32_t(m.indices.size())-first};
        auto& mesh=m.meshes.emplace_back();
        auto& p=mesh.primitives.emplace_back();
        p.firstIndex=r.first; p.indexCount=r.count; p.vertexCount=uint32_t(m.vertices.size());
        m.nodes.emplace_back().mesh=int(m.meshes.size())-1;
        return r;
    }
public:
    static constexpr int rows=32,sectors=12,tiles=6;
    bool empty() const { return blocks.empty(); }

    // Rebuild the index buffer of a finished WebGround mesh. Its ring rows
    // follow the core vertices; `seam` holds the triangles that join them.
    void ground(Model& m,int n,int rings,int spokes,uint32_t core,uint32_t coreIndices,const std::vector<uint32_t>& seam) {
        const std::vector<uint32_t> fine(m.indices.begin(),m.indices.begin()+coreIndices);
        std::vector<uint32_t>{}.swap(m.indices);
        m.indices.reserve(coreIndices+size_t(n)*n*9+size_t(rings)*spokes*9);
        open(m);
        blocks.clear();
        const auto add=[&](Block b,uint32_t first) { b.range=close(m,first); blocks.push_back(b); };
        const float edge=m.vertices[size_t(n)*n-1].pos.x;
        // Full core, with the tessellated tracks, by square tiles.
        std::array<std::vector<uint32_t>,tiles*tiles> parts;
        const auto line=[&](float v) {
            const auto end=m.vertices.begin()+n;
            const int k=int(std::upper_bound(m.vertices.begin(),end,v,
                [](float a,const auto& b){return a<b.pos.x;})-m.vertices.begin())-1;
            return std::clamp(k*tiles/(n-1),0,tiles-1);
        };
        for(size_t i=0;i<fine.size();i+=3) {
            const auto c=(m.vertices[fine[i]].pos+m.vertices[fine[i+1]].pos+m.vertices[fine[i+2]].pos)*(1.f/3);
            auto& part=parts[line(c.x)+tiles*line(c.z)];
            part.insert(part.end(),fine.begin()+i,fine.begin()+i+3);
        }
        for(const auto& part:parts) {
            const auto first=uint32_t(m.indices.size());
            m.indices.insert(m.indices.end(),part.begin(),part.end());
            add({Block::Core},first);
        }
        // The same tiles without the tessellated tracks. A boot tread is
        // narrower than a pixel from a few tens of metres.
        for(int z=0;z<tiles;++z)for(int x=0;x<tiles;++x) {
            const auto first=uint32_t(m.indices.size());
            const auto from=[&](int t){return (t*(n-1)+tiles-1)/tiles;};
            for(int j=from(z);j<from(z+1);++j)for(int i=from(x);i<from(x+1);++i) {
                const uint32_t a=j*n+i,b=a+1,c=a+n,d=c+1;
                m.indices.insert(m.indices.end(),{a,c,b,b,c,d});
            }
            add({Block::Plain},first);
        }
        for(int level=1;level<levels;++level) {
            const int s=1<<level;
            const auto first=uint32_t(m.indices.size());
            for(int j=0;j+s<n;j+=s)for(int i=0;i+s<n;i+=s) {
                const uint32_t a=j*n+i,b=a+s,c=a+s*n,d=c+s;
                m.indices.insert(m.indices.end(),{a,c,b,b,c,d});
            }
            add({Block::Core,0,level},first);
        }
        const auto at=[&](int row,int spoke) { return core+uint32_t(row*spokes+spoke%spokes); };
        // Core perimeter to the first ring, one variant per shared stride.
        for(int level=0;level<levels;++level) {
            const auto first=uint32_t(m.indices.size());
            if(!level)m.indices.insert(m.indices.end(),seam.begin(),seam.end());
            else {
                const int s=1<<level,last=n-1;
                struct Edge { uint32_t index; double turn; };
                std::vector<Edge> in,out;
                for(int side=0;side<4;++side)for(int i=0;i<last;i+=s) {
                    const int index=side==0 ? last+i*n : side==1 ? n*n-1-i : side==2 ? (last-i)*n : i;
                    in.push_back({uint32_t(index),.25*side+.125+std::atan2(m.vertices[i].pos.x,edge)/(2*std::numbers::pi)});
                }
                for(int j=0;j<spokes;j+=s)out.push_back({at(0,j),double(j)/spokes});
                zip(m,in,out);
            }
            add({Block::Seam,0,level},first);
        }
        const int bands=(rings-1)/rows;
        radius.assign(bands+1,0);
        for(int band=0;band<=bands;++band) {
            const auto p=m.vertices[at(std::min(band*rows,rings-1),0)].pos;
            radius[band]=std::hypot(p.x,p.z);
        }
        const auto quad=[&](int row,int next,int j,int s) {
            const auto a=at(row,j),b=at(row,j+s),c=at(next,j),d=at(next,j+s);
            // The full level keeps the triangles that WebGround::height reads.
            if(s>1 && std::abs(m.vertices[a].pos.y-m.vertices[d].pos.y)<std::abs(m.vertices[b].pos.y-m.vertices[c].pos.y))
                m.indices.insert(m.indices.end(),{a,b,d,a,d,c});
            else m.indices.insert(m.indices.end(),{a,b,c,b,d,c});
        };
        const int arc=spokes/sectors;
        for(int band=0;band<bands;++band)for(int level=0;level<levels;++level) {
            const int s=1<<level,row=band*rows;
            // Coarse bands are a few hundred triangles. Do not split them.
            const int split=level<2 ? sectors : 1,width=level<2 ? arc : spokes;
            for(int k=0;k<split;++k) {
                auto first=uint32_t(m.indices.size());
                // Narrow columns keep the previous row in the vertex cache.
                for(int c=k*width;c<(k+1)*width;c+=12*s)for(int r=row+s;r<row+rows;r+=s)
                    for(int j=c;j<std::min(c+12*s,(k+1)*width);j+=s)quad(r,r+s,j,s);
                add({Block::Body,band,level},first);
            }
            // The row next to the previous band exists for both of its strides.
            for(int inner=level;inner<=std::min(level+1,levels-1);++inner) {
                const int t=1<<inner;
                const auto first=uint32_t(m.indices.size());
                for(int j=0;j<spokes;j+=t) {
                    if(t==s)quad(row,row+s,j,s);
                    else {
                        const auto a=at(row,j),b=at(row,j+t),c=at(row+s,j),d=at(row+s,j+s),e=at(row+s,j+t);
                        m.indices.insert(m.indices.end(),{a,d,c,a,b,d,b,e,d});
                    }
                }
                add({Block::Link,band,level,inner},first);
            }
        }
        m.markGeometryChanged();
        m.finalize();
        for(size_t i=0;i<blocks.size();++i) {
            blocks[i].lo=m.meshes[i].boundsMin;
            blocks[i].hi=m.meshes[i].boundsMax;
        }
    }
    template<class Edge> static void zip(Model& m,std::vector<Edge>& in,std::vector<Edge>& out) {
        const auto ni=in.size(),no=out.size();
        in.push_back({in.front().index,1});
        out.push_back({out.front().index,1});
        for(size_t i=0,j=0;i<ni || j<no;) {
            if(j==no || (i<ni && in[i+1].turn<=out[j+1].turn)) {
                m.indices.insert(m.indices.end(),{in[i].index,in[i+1].index,out[j].index});++i;
            } else {
                m.indices.insert(m.indices.end(),{in[i].index,out[j+1].index,out[j].index});++j;
            }
        }
    }

    // Index counts of the ground without its tracks, for shadow maps with
    // texels wider than a tread rib.
    const std::vector<uint32_t>& smooth() const { return plain; }
    static constexpr float rib=.012f;
    static constexpr float tread=.014f;     // metres per pixel that hide a boot tread
    static float away(Point eye,const Block& b) {
        const auto gap=[](float v,float lo,float hi) { return std::max({0.f,lo-v,v-hi}); };
        const Point d{gap(eye.x,b.lo.x,b.hi.x),gap(eye.y,b.lo.y,b.hi.y),gap(eye.z,b.lo.z,b.hi.z)};
        return std::sqrt(d.x*d.x+d.y*d.y+d.z*d.z);
    }
    // Both versions of a tile must agree on its distance.
    const Block& tile(size_t i) const { return blocks[i%(tiles*tiles)]; }

    // Choose one stride per ring band. `eye` is in metres, `pixel` the angle
    // of one pixel. Neighbouring bands never differ by more than one level.
    void select(Model& m,Point eye,float pixel,float cell,int spokes,bool carved) {
        const int bands=int(radius.size())-1;
        std::vector<int> pick(bands);
        const float out=std::hypot(eye.x,eye.z),up=std::max(.05f,eye.y);
        for(int band=0;band<bands;++band) {
            const float gap=std::max({0.f,radius[band]-out,out-radius[band+1]});
            const float size=radius[band+1]*6.2831853f/spokes;
            const float pixels=size/(std::hypot(gap,up)*pixel);
            pick[band]=pixels>cell*.5f ? 0 : pixels>cell*.25f ? 1 : pixels>cell*.125f ? 2 : 3;
        }
        for(int band=bands-2;band>=0;--band)pick[band]=std::min(pick[band],pick[band+1]+1);
        for(int band=1;band<bands;++band)pick[band]=std::min(pick[band],pick[band-1]);
        // The core grid is finest at its centre, where the rings say nothing.
        if(!pick.empty() && !pick[0] && up*pixel>.03f)pick[0]=1;
        const int core=pick.empty()?0:pick[0];
        plain.resize(blocks.size());
        for(size_t i=0;i<blocks.size();++i) {
            const auto& b=blocks[i];
            bool on=false;
            switch(b.kind) {
                case Block::Core:
                    on=!carved && b.level==core && (b.level || pixel*away(eye,tile(i))<tread);
                    break;
                case Block::Plain: on=!carved && !core && pixel*away(eye,tile(i))>=tread; break;
                case Block::Seam: on=b.level==core; break;
                case Block::Body: on=b.level==pick[b.band]; break;
                case Block::Link: on=b.level==pick[b.band] && b.inner==(b.band?pick[b.band-1]:core); break;
            }
            m.meshes[i].primitives.front().indexCount=on?b.range.count:0;
            const bool full=b.level==0 && core==0;
            plain[i]=b.kind==Block::Plain ? (full ? b.range.count : 0) :
                     b.kind==Block::Core && b.level==0 ? 0 : on || (b.kind==Block::Core && b.level==core) ? b.range.count : 0;
        }
    }

    // One block per field cell, largest stones first. A prefix of the range
    // then drops exactly those stones that would be smaller than a pixel.
    void gravel(Model& m,std::vector<GravelPiece> pieces) {
        static constexpr std::array<float,7> lines{-400.f,-38.f,-12.f,0.f,12.f,38.f,400.f};
        const auto cell=[&](float v) {
            int k=0;
            while(k<5 && v>=lines[k+1])++k;
            return k;
        };
        std::sort(pieces.begin(),pieces.end(),[&](const auto& a,const auto& b) {
            const int i=cell(a.x)+6*cell(a.z),j=cell(b.x)+6*cell(b.z);
            return i!=j ? i<j : a.size!=b.size ? a.size>b.size : a.first<b.first;
        });
        const auto old=std::move(m.indices);
        m.indices.clear();
        m.indices.reserve(old.size());
        open(m);
        heaps.clear();
        for(size_t i=0;i<pieces.size();) {
            const int tile=cell(pieces[i].x)+6*cell(pieces[i].z);
            const auto first=uint32_t(m.indices.size());
            Heap heap;
            for(;i<pieces.size() && cell(pieces[i].x)+6*cell(pieces[i].z)==tile;++i) {
                const auto& p=pieces[i];
                m.indices.insert(m.indices.end(),old.begin()+p.first,old.begin()+p.first+p.count);
                heap.prefix.emplace_back(p.size,uint32_t(m.indices.size())-first);
            }
            heap.range=close(m,first);
            heaps.push_back(std::move(heap));
        }
        m.markGeometryChanged();
        m.finalize();
        for(size_t i=0;i<heaps.size();++i) {
            heaps[i].lo=m.meshes[i].boundsMin;
            heaps[i].hi=m.meshes[i].boundsMax;
        }
    }
    // `texel` is the shadow map resolution in metres. Returns the index
    // counts of the stones that are wide enough to leave a shadow.
    const std::vector<uint32_t>& select(Model& m,Point eye,float pixel,float least,float texel) {
        casts.resize(heaps.size());
        for(size_t i=0;i<heaps.size();++i) {
            const auto& h=heaps[i];
            const auto gap=[](float v,float lo,float hi) { return std::max({0.f,lo-v,v-hi}); };
            const Point d{gap(eye.x,h.lo.x,h.hi.x),gap(eye.y,h.lo.y,h.hi.y),gap(eye.z,h.lo.z,h.hi.z)};
            const float size=least*pixel*std::sqrt(d.x*d.x+d.y*d.y+d.z*d.z);
            const auto end=std::partition_point(h.prefix.begin(),h.prefix.end(),[&](const auto& p){return p.first>=size;});
            m.meshes[i].primitives.front().indexCount=end==h.prefix.begin() ? 0 : std::prev(end)->second;
            const float wide=std::max(size,texel);
            const auto last=std::partition_point(h.prefix.begin(),end,[&](const auto& p){return p.first>=wide;});
            casts[i]=last==h.prefix.begin() ? 0 : std::prev(last)->second;
        }
        return casts;
    }
    // Divide the triangles of a mesh with very uneven density into nodes of
    // similar size. Used for the carved contact mesh.
    static void split(Model& m) {
        struct Face { float x,z; uint32_t first; };
        std::vector<Face> faces;
        faces.reserve(m.indices.size()/3);
        for(uint32_t i=0;i+2<m.indices.size();i+=3) {
            const auto c=m.vertices[m.indices[i]].pos+m.vertices[m.indices[i+1]].pos+m.vertices[m.indices[i+2]].pos;
            faces.push_back({c.x,c.z,i});
        }
        const auto old=std::move(m.indices);
        m.indices.clear();
        m.indices.reserve(old.size());
        open(m);
        const auto cut=[&](const auto& self,size_t begin,size_t end)->void {
            if(end-begin>6000) {
                Point lo{1e9f,0,1e9f},hi{-1e9f,0,-1e9f};
                for(size_t i=begin;i<end;++i) {
                    lo.x=std::min(lo.x,faces[i].x);hi.x=std::max(hi.x,faces[i].x);
                    lo.z=std::min(lo.z,faces[i].z);hi.z=std::max(hi.z,faces[i].z);
                }
                const bool wide=hi.x-lo.x>hi.z-lo.z;
                const auto middle=begin+(end-begin)/2;
                std::nth_element(faces.begin()+begin,faces.begin()+middle,faces.begin()+end,
                    [&](const Face& a,const Face& b){return wide ? a.x<b.x : a.z<b.z;});
                self(self,begin,middle);
                self(self,middle,end);
                return;
            }
            std::sort(faces.begin()+begin,faces.begin()+end,[](const Face& a,const Face& b){return a.first<b.first;});
            const auto first=uint32_t(m.indices.size());
            for(size_t i=begin;i<end;++i)
                m.indices.insert(m.indices.end(),old.begin()+faces[i].first,old.begin()+faces[i].first+3);
            close(m,first);
        };
        cut(cut,0,faces.size());
        m.markGeometryChanged();
        m.finalize();
    }
};
}
