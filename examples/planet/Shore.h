#pragma once
// Where the sea ends, out of the open map (the water of Overture Maps, that is OpenStreetMap) and not out of the heights: radar
// and lidar leave the sea near a coast anywhere between -5 and +5 m. Heights.h puts the land over the water by it and the sea
// under it, so the ground, the sea, the surf and the streets of Town.h share one line; docs/globe.md, "Высоты Земли".
#include "Tiles.h"
#include <algorithm>
#include <cmath>
#include <span>
#include <vector>

namespace genesis::planet {

/// The water of one map tile of zoom 11, points to 5 m.
class Shore {
public:
    static constexpr int kZoom=11;
    /// Metres from the line as far as it is known: a tile of the map overlaps its neighbours by 1/64 of its side.
    static double reach(double lat) { return std::min(240.,270*std::cos(lat*3.14159265358979/180)); }
    /// What a pixel of the heights is: metres to the line, sea positive, no more than `reach`; the same for rivers, lagoons and docks.
    /// all: to the nearest land, whatever the map calls the water between, empty where only one kind of it is here.
    struct Mask { std::vector<float> sea, inland, muddy, all; };       // empty: none of it; muddy: `inland` without lagoons, where they lie beside it

    explicit Shore(std::span<const std::uint8_t> tile) {
        static constexpr std::array<std::string_view,2> names{"class","subtype"};
        town::detail::things(tile,"water",names,[&](const auto& a, const town::detail::Shape& s) {
            if (s.type!=3) return;
            const auto word=[&](int i) { return a[std::size_t(i)].kind==town::detail::Value::Text ? a[std::size_t(i)].text : std::string_view(); };
            const auto name=word(0), kind=word(1);
            if (kind=="ocean") sea.push_back(s.lines);
            else if (kind=="river" || kind=="canal" || kind=="water" || name=="lagoon" || name=="dock") { if (name!="moat") (name=="lagoon" ? lagoons : inland).push_back(s.lines); }
        });
    }
    /// For the 256 x 256 heights of a tile inside this one; `metres` a pixel.
    Mask mask(int z,int x,int y,double metres,double reach) const {
        Mask m; const int d=z-kZoom, edge=std::min(int(std::ceil(reach/metres))+1,96), side=256+2*edge;
        const auto lay=[&](const Water& all) {
            std::vector<float> part=cover(all,d,x&((1<<d)-1),y&((1<<d)-1),edge,side); std::vector<float> o;
            if (std::any_of(part.begin(),part.end(),[](float v) { return v>.001f; })) o=distance(part,edge,side,metres,reach);
            return o;
        };
        m.sea=lay(sea);
        if (lagoons.empty()) m.inland=lay(inland); else { Water all=inland; all.insert(all.end(),lagoons.begin(),lagoons.end()); m.inland=lay(all); m.muddy=lay(inland); if (m.muddy.empty()) m.muddy.assign(65536,float(-reach)); }
        // The map ends its ocean on a line across every mouth and lagoon. There is no land on that line: counted from it, both beds rose to a bar of sand in the middle of the water.
        if (!m.sea.empty() && !m.inland.empty()) { Water both=sea; both.insert(both.end(),inland.begin(),inland.end()); both.insert(both.end(),lagoons.begin(),lagoons.end()); m.all=lay(both); }
        return m;
    }

private:
    using Water=std::vector<std::vector<town::Ring>>;
    Water sea, inland, lagoons;

    // The share of every pixel under water: exact along a row, four rows a pixel.
    static std::vector<float> cover(const Water& all,int d,int x,int y,int edge,int side) {
        constexpr int R=4; std::vector<float> o(std::size_t(side*side),0); std::vector<std::vector<float>> rows(std::size_t(side*R));
        const double k=std::ldexp(256.,d)/town::kUnit, ox=edge-x*256., oy=edge-y*256.;
        for (const auto& rings:all) {
            int top=side*R, low=-1;
            for (const auto& r:rings) for (std::size_t i=0,j=r.size()-1;i<r.size();j=i++) {
                double ax=r[j].x*k+ox, ay=(r[j].y*k+oy)*R-.5, bx=r[i].x*k+ox, by=(r[i].y*k+oy)*R-.5; if (ay>by) { std::swap(ax,bx); std::swap(ay,by); }
                const int a=std::max(int(std::ceil(ay)),0), b=std::min(int(std::ceil(by))-1,side*R-1); if (a>b) continue;
                top=std::min(top,a); low=std::max(low,b);
                for (int q=a;q<=b;++q) rows[std::size_t(q)].push_back(float(std::clamp(ax+(bx-ax)*(q-ay)/(by-ay),0.,double(side))));
            }
            for (int q=top;q<=low;++q) {
                auto& c=rows[std::size_t(q)]; std::sort(c.begin(),c.end()); float* to=&o[std::size_t(q/R*side)];
                for (std::size_t i=0;i+1<c.size();i+=2) for (int p=int(c[i]);p<side && float(p)<c[i+1];++p) to[p]+=(std::min(c[i+1],float(p+1))-std::max(c[i],float(p)))/R;
                c.clear();
            }
        }
        for (float& v:o) v=std::min(v,1.f);          // two waters that touch are one
        return o;
    }
    // To the nearest pixel the line runs through, handed on from neighbour to neighbour in two passes over the picture.
    static std::vector<float> distance(const std::vector<float>& c,int edge,int side,double metres,double reach) {
        std::vector<int> from(c.size(),-1);
        const auto wet=[&](int p) { return c[std::size_t(p)]>=.5f; };
        for (int j=0;j<side;++j) for (int i=0;i<side;++i) {
            const int p=j*side+i; const bool w=wet(p);
            if ((i+1<side && wet(p+1)!=w) || (i && wet(p-1)!=w) || (j+1<side && wet(p+side)!=w) || (j && wet(p-side)!=w)) from[std::size_t(p)]=p;
        }
        const auto far=[&](int i,int j,int q) { const double x=i-q%side, y=j-q/side; return x*x+y*y; };
        const auto look=[&](int i,int j,int a,int b) {
            if (i+a<0 || i+a>=side || j+b<0 || j+b>=side) return;
            const int q=from[std::size_t((j+b)*side+i+a)]; int& own=from[std::size_t(j*side+i)]; if (q>=0 && (own<0 || far(i,j,q)<far(i,j,own))) own=q;
        };
        for (int j=0;j<side;++j) { for (int i=0;i<side;++i) { look(i,j,-1,0); look(i,j,0,-1); look(i,j,-1,-1); look(i,j,1,-1); } for (int i=side-1;i>=0;--i) look(i,j,1,0); }
        for (int j=side-1;j>=0;--j) { for (int i=side-1;i>=0;--i) { look(i,j,1,0); look(i,j,0,1); look(i,j,1,1); look(i,j,-1,1); } for (int i=0;i<side;++i) look(i,j,-1,0); }
        std::vector<float> o(65536);
        for (int j=0;j<256;++j) for (int i=0;i<256;++i) {
            const int p=(j+edge)*side+i+edge, q=from[std::size_t(p)]; double d=1e9;
            if (q>=0) { const double own=std::fabs(c[std::size_t(q)]-.5); d=std::max(std::sqrt(far(i+edge,j+edge,q))+(wet(q)==wet(p) ? own : -own),0.); }
            o[std::size_t(j*256+i)]=float(std::min(d*metres,reach)*(wet(p) ? 1 : -1));
        }
        return o;
    }
};

} // namespace genesis::planet
