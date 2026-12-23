#pragma once
// The floating ice of a tile, the worker's half of two layers: its lower side for Floes.h, its upper side for Pack.h. No renderer.
#include "../planet/VentPlaces.h"
#include <cstring>
#include <vector>

namespace genesis::world {

struct Keel {
    float at[3], low;               // from the middle of the tile in the body's axes, metres; metres under the still sea, minus
    std::uint8_t normal[4];         // of the ice, out into the water: 0..254 for -1..1; w: the ice ends where it falls under a half
};
struct Keels {
    static constexpr int kSide=64, kCount=(kSide+1)*(kSide+1)+4*(kSide+1);     // the skirt after the grid
    static double step(int level, double radius) { return planet::Tile{0,level,0,0}.side(radius)/kSide; }

    /// Bytes for Layer::give(): the middle as three doubles, then kCount keels. Empty: no floe here.
    static void grow(const planet::Surface& s, const planet::Tile& t, std::vector<std::uint8_t>& out) {
        const auto* ground=planet::groundOf(const_cast<planet::Surface*>(&s)); if (!ground) return;
        constexpr int N=kSide, W=N+3; static thread_local float low[W*W], there[W*W]; if (!ground->underside(t,N,low,there)) return;
        const double R=s.radius()+s.sea(), step=t.side(R)/N; const planet::Vec middle=t.at(.5,.5)*R;
        std::vector<Keel> v; v.reserve(kCount);
        const auto put=[&](int i, int j, double lift) {
            const auto h=[&](int a, int b) { return double(low[(j+b+1)*W+i+a+1]); };
            const planet::Vec up=t.at(double(i)/N,double(j)/N), p=up*(R+h(0,0)+lift)-middle;
            const planet::Vec a=t.at((i+1.0)/N,double(j)/N)*(R+h(1,0))-t.at((i-1.0)/N,double(j)/N)*(R+h(-1,0)), b=t.at(double(i)/N,(j+1.0)/N)*(R+h(0,1))-t.at(double(i)/N,(j-1.0)/N)*(R+h(0,-1));
            const planet::Vec n=planet::normalize(planet::cross(b,a)); const auto byte=[](double x) { return std::uint8_t(std::lround(std::clamp(x*127+127,0.0,254.0))); };
            v.push_back({{float(p.x),float(p.y),float(p.z)},low[(j+1)*W+i+1],{byte(n.x),byte(n.y),byte(n.z),std::uint8_t(std::lround(std::clamp(double(there[(j+1)*W+i+1]),0.0,1.0)*255))}});
        };
        for (int j=0;j<=N;++j) for (int i=0;i<=N;++i) put(i,j,0);
        // Up into the ice, so that a finer neighbour leaves no gap.
        for (int e=0;e<4;++e) for (int i=0;i<=N;++i) put(e==0 ? i : e==1 ? N : e==2 ? N-i : 0,e==0 ? 0 : e==1 ? i : e==2 ? N : N-i,step*.7);
        out.resize(24+v.size()*sizeof(Keel)); std::memcpy(out.data(),&middle,24); std::memcpy(out.data()+24,v.data(),v.size()*sizeof(Keel));
    }
};

/// The upper side of the ice on the sea, from the face of a planet down to steps of centimetres.
struct Raft {
    float at[3], up;                // from the middle of the tile in the body's axes, metres; metres over the still sea
    std::uint8_t normal[4];         // 0..254 for -1..1; w: the ledge under the water ends where it falls under a half
    std::uint8_t color[4];          // roots of the linear colour of the ice; w: share of the water it covers
    std::uint8_t skin[4];           // x: ice without snow
};
struct Rafts {
    static constexpr int kSide=64, kCount=(kSide+1)*(kSide+1);
    static double step(int level, double radius) { return planet::Tile{0,level,0,0}.side(radius)/kSide; }

    /// Bytes for Layer::give(): the middle as three doubles, then kCount rafts. Empty: open water.
    static void grow(const planet::Surface& s, const planet::Tile& t, std::vector<std::uint8_t>& out) {
        const auto* ground=planet::groundOf(const_cast<planet::Surface*>(&s)); if (!ground) return;
        constexpr int N=kSide, W=N+3; static thread_local planet::Ground::Deck deck[W*W]; if (!ground->deck(t,N,deck)) return;
        const double R=s.radius()+s.sea(), step=t.side(R)/N;
        if (step>30) {          // a wide step ends the ice short of the coast: carry it one step on, the picture of the ground cuts it (Pack.h)
            static thread_local planet::Ground::Deck was[W*W]; std::copy(deck,deck+W*W,was);
            for (int j=1;j<W-1;++j) for (int i=1;i<W-1;++i) if (was[j*W+i].there<=0) for (int q=0;q<9;++q) if (const auto& d=was[(j+q/3-1)*W+i+q%3-1]; d.there>0 && d.share>deck[j*W+i].share) deck[j*W+i]=d;
        }
        const double sag=step*step/(6*R); const planet::Vec middle=t.at(.5,.5)*R;      // the flat squares of a wide tile lie under the round sea
        std::vector<Raft> v; v.reserve(kCount);
        const auto byte=[](double x) { return std::uint8_t(std::lround(std::clamp(x,0.0,1.0)*255)); }; const auto side=[](double x) { return std::uint8_t(std::lround(std::clamp(x*127+127,0.0,254.0))); };
        for (int j=0;j<=N;++j) for (int i=0;i<=N;++i) {
            const auto& d=deck[(j+1)*W+i+1]; const auto h=[&](int a, int b) { const auto& q=deck[(j+b+1)*W+i+a+1]; return q.there>0 ? double(q.up) : double(d.up); };
            const planet::Vec p=t.at(double(i)/N,double(j)/N)*(R+d.up+sag)-middle;
            const planet::Vec a=t.at((i+1.0)/N,double(j)/N)*(R+h(1,0))-t.at((i-1.0)/N,double(j)/N)*(R+h(-1,0)), b=t.at(double(i)/N,(j+1.0)/N)*(R+h(0,1))-t.at(double(i)/N,(j-1.0)/N)*(R+h(0,-1));
            const planet::Vec n=planet::normalize(planet::cross(a,b));
            v.push_back({{float(p.x),float(p.y),float(p.z)},d.up,{side(n.x),side(n.y),side(n.z),byte(d.there)},{byte(std::sqrt(d.color[0])),byte(std::sqrt(d.color[1])),byte(std::sqrt(d.color[2])),byte(d.share)},{byte(d.bare),0,0,0}});
        }
        out.resize(24+v.size()*sizeof(Raft)); std::memcpy(out.data(),&middle,24); std::memcpy(out.data()+24,v.data(),v.size()*sizeof(Raft));
    }
};

} // namespace genesis::world
