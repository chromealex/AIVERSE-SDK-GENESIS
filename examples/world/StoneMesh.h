#pragma once
// The model of a stone between the file and the card: closed below and, for a boulder near the eye, four times finer. No renderer.
//
// tools/blender/ground.py cuts the models off a third of a radius under the soil line, so half of them have a hole there. Under a stone
// that lies in level ground nobody sees it; one that stands out from a slope needs its underside.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <map>
#include <utility>
#include <vector>

namespace genesis::world {

struct StoneMesh {
    struct Point { float at[4]; std::uint8_t normal[4]; };              // in radii of the stone, openness; normal: 128 is zero
    std::vector<Point> points;
    std::vector<std::uint16_t> index;

    /// Sharp edges have a point for each side; `same` gives all of them one number.
    std::vector<int> joined() const {
        std::map<std::array<float,3>,int> seen; std::vector<int> same;
        for (const auto& p : points) same.push_back(seen.try_emplace({p.at[0],p.at[1],p.at[2]},int(seen.size())).first->second);
        return same;
    }
    /// Edges of one triangle only, as (from, to) in its turn.
    std::vector<std::pair<int,int>> open() const {
        const auto same=joined(); std::map<std::pair<int,int>,int> edges;
        for (std::size_t i=0;i+2<index.size();i+=3) for (std::size_t k=0;k<3;++k) if (const int a=same[index[i+k]], b=same[index[i+(k+1)%3]]; a!=b) ++edges[{a,b}];
        std::vector<std::pair<int,int>> out; for (const auto& [e,n] : edges) { const auto back=edges.find({e.second,e.first}); if (back==edges.end() || back->second<n) out.push_back(e); }
        return out;
    }
    /// Every hole gets a belly: a ring half way in and a point in the middle, a little lower and never quite even.
    void close() {
        const auto same=joined(); std::vector<int> first(points.size(),-1); for (std::size_t i=0;i<same.size();++i) if (first[std::size_t(same[i])]<0) first[std::size_t(same[i])]=int(i);
        std::multimap<int,int> next; for (const auto& e : open()) next.insert(e);
        while (!next.empty()) {
            std::vector<int> loop{next.begin()->first};
            for (;;) { const auto i=next.find(loop.back()); if (i==next.end()) break; const int to=i->second; next.erase(i); if (to==loop.front()) break; loop.push_back(to); }
            const std::size_t n=loop.size(); if (n<3 || points.size()+2*n+1>65535) continue;
            float mid[3]{}, wide=0; std::vector<std::array<float,3>> rim;
            for (const int i : loop) { const auto& p=points[std::size_t(first[std::size_t(i)])]; rim.push_back({p.at[0],p.at[1],p.at[2]}); for (int k=0;k<3;++k) mid[k]+=p.at[k]/float(n); }
            for (const auto& p : rim) wide=std::max(wide,std::hypot(p[0]-mid[0],p[2]-mid[2]));
            const auto from=points.size(); const auto add=[&](float x, float y, float z, float nx, float ny, float nz) {
                const float l=std::sqrt(nx*nx+ny*ny+nz*nz); points.push_back({{x,y,z,.05f},{code(nx/l),code(ny/l),code(nz/l),128}}); };
            for (const auto& p : rim) add(p[0],p[1],p[2],(p[0]-mid[0])/std::max(wide,1e-4f)*1.2f,-1,(p[2]-mid[2])/std::max(wide,1e-4f)*1.2f);
            for (const auto& p : rim) { const float x=mid[0]+(p[0]-mid[0])*.55f, z=mid[2]+(p[2]-mid[2])*.55f; add(x,mid[1]-wide*(.10f+.03f*std::sin(7*x+3)*std::sin(6*z+1)),z,(p[0]-mid[0])/std::max(wide,1e-4f)*.4f,-1,(p[2]-mid[2])/std::max(wide,1e-4f)*.4f); }
            add(mid[0],mid[1]-wide*.13f,mid[2],0,-1,0);
            const auto put=[&](std::size_t a, std::size_t b, std::size_t c) { for (const auto e : {a,b,c}) index.push_back(std::uint16_t(from+e)); };
            for (std::size_t i=0;i<n;++i) { const std::size_t j=(i+1)%n; put(j,i,n+i); put(j,n+i,n+j); put(n+j,n+i,2*n); }      // against the turn of the edge it closes
        }
    }
    /// Every triangle in four, the new points out on the round of the old ones' normals, broken a little: the outline of a boulder, and of its
    /// shadow, is no longer a row of straight pieces as long as a man.
    void finer(std::uint32_t seed) {
        const auto same=joined(); const std::size_t old=points.size(); std::vector<std::array<float,3>> round(old,{0,0,0});
        for (std::size_t i=0;i<old;++i) for (int k=0;k<3;++k) round[std::size_t(same[i])][std::size_t(k)]+=(points[i].normal[k]-128)/127.f;
        for (auto& r : round) { const float l=std::max(std::sqrt(r[0]*r[0]+r[1]*r[1]+r[2]*r[2]),1e-4f); for (auto& e : r) e/=l; }
        std::map<std::pair<int,int>,std::uint16_t> made; std::vector<std::uint16_t> out; out.reserve(index.size()*4);
        const auto half=[&](std::uint16_t a, std::uint16_t b) {
            const auto [i,fresh]=made.try_emplace(std::minmax<int>(a,b),std::uint16_t(points.size())); if (!fresh) return i->second;
            const Point p=points[a], q=points[b]; const auto lo=std::min(same[a],same[b]), hi=std::max(same[a],same[b]); const auto &u=round[std::size_t(same[a])], &v=round[std::size_t(same[b])];
            float d[3], l=0; for (int k=0;k<3;++k) { d[k]=q.at[k]-p.at[k]; l+=d[k]*d[k]; } l=std::sqrt(l);
            const float du=d[0]*u[0]+d[1]*u[1]+d[2]*u[2], dv=d[0]*v[0]+d[1]*v[1]+d[2]*v[2], lift=std::clamp((du-dv)/8,-.12f*l,.12f*l);      // how far a round line over both ends stands off the straight one: both see the other end below their level
            std::uint32_t h=std::uint32_t(lo)*0x9E3779B1u^std::uint32_t(hi)*0x85EBCA77u^seed*0xC2B2AE3Du; h^=h>>15; h*=0x2C1B3C6Du; h^=h>>13;
            const float push=-lift+(float(h&65535u)/65535.f-.5f)*.10f*l; Point o; float n[3], w=0;
            for (int k=0;k<3;++k) { const float up=(u[std::size_t(k)]+v[std::size_t(k)])*.5f; o.at[k]=(p.at[k]+q.at[k])*.5f+up*push; n[k]=float(p.normal[k])+float(q.normal[k])-256; w+=n[k]*n[k]; }
            o.at[3]=(p.at[3]+q.at[3])*.5f; w=std::max(std::sqrt(w),1e-4f); for (int k=0;k<3;++k) o.normal[k]=code(n[k]/w); o.normal[3]=128;
            points.push_back(o); return i->second;
        };
        for (std::size_t i=0;i+2<index.size();i+=3) {
            const std::uint16_t a=index[i], b=index[i+1], c=index[i+2], ab=half(a,b), bc=half(b,c), ca=half(c,a);
            for (const auto e : {a,ab,ca, ab,b,bc, ca,bc,c, ab,bc,ca}) out.push_back(e);
        }
        index=std::move(out);
    }
    static std::uint8_t code(float v) { return std::uint8_t(std::lround(std::clamp(v,-1.f,1.f)*127)+128); }
};
} // namespace genesis::world
