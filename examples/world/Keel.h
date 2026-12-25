#pragma once
// The floating ice of a tile, the worker's half of two layers: the closed bodies of the floes for Floes.h, their upper side for Pack.h. No renderer.
#include "../planet/VentPlaces.h"
#include <array>
#include <cstring>
#include <vector>

namespace genesis::world {

struct Keel {
    float at[3], up;                // from the middle of the tile in the body's axes, metres; metres over the still sea
    std::uint8_t normal[4];         // of the ice, outwards: 0..254 for -1..1; w: 255 on its upper side, 0 on the lower, 128 where they meet
};
/// The floes of a tile as closed bodies: the lower side, the upper side and one line where they meet, cut out of the squares of the
/// grid. Two meshes that end each by itself leave slits and windows at the edge. On the border of the tile a wall shuts the body, so
/// a neighbour of another size opens no gap either.
struct Keels {
    static constexpr int kSide=64, kGrid=(kSide+1)*(kSide+1);
    static double step(int level, double radius) { return planet::Tile{0,level,0,0}.side(radius)/kSide; }
    struct Head { double middle[3]; std::uint32_t points, below, all; };          // below: indices of the lower side with the walls of the border, they come first

    /// Bytes for Layer::give(): the head, the depth of the ice at every place of the grid in centimetres (0: none), the points, the indices. Empty: no floe here.
    static void grow(const planet::Surface& s, const planet::Tile& t, std::vector<std::uint8_t>& out) {
        const auto* ground=planet::groundOf(const_cast<planet::Surface*>(&s)); if (!ground) return;
        constexpr int N=kSide, W=N+3; static thread_local float low[W*W], there[W*W], high[W*W]; if (!ground->underside(t,N,low,there,high)) return;
        for (int k=0;k<W*W;++k) low[k]=std::min(low[k],high[k]-.02f);
        const double R=s.radius()+s.sea(); const planet::Vec middle=t.at(.5,.5)*R; const auto k=[](int i, int j) { return (j+1)*W+i+1; }; const auto in=[&](int i, int j) { return there[k(i,j)]>=.5f; };
        std::vector<Keel> v; std::vector<std::uint16_t> below, above; static thread_local std::int32_t name[2][kGrid], edge[2][kGrid];
        for (auto* a:{name[0],name[1],edge[0],edge[1]}) std::fill(a,a+kGrid,-1);
        const auto put=[&](const planet::Vec& p, double h, const planet::Vec& n, int top) { const auto byte=[](double x) { return std::uint8_t(std::lround(std::clamp(x*127+127,0.0,254.0))); };
            v.push_back({{float(p.x),float(p.y),float(p.z)},float(h),{byte(n.x),byte(n.y),byte(n.z),std::uint8_t(top)}}); return int(v.size())-1; };
        // A corner of the grid on one of the sides. Slopes are taken inside the ice only: past its edge the numbers mean nothing.
        const auto corner=[&](int i, int j, bool top) {
            auto& id=name[top][j*(N+1)+i]; if (id>=0) return int(id);
            const float* h=top ? high : low; const auto place=[&](int a, int b) { const bool ice=in(i+a,j+b); return t.at((i+double(a))/N,(j+double(b))/N)*(R+double(h[ice ? k(i+a,j+b) : k(i,j)])); };
            const planet::Vec n=planet::normalize(planet::cross(place(1,0)-place(-1,0),place(0,1)-place(0,-1)))*(top ? 1. : -1.); return int(id=put(place(0,0)-middle,double(h[k(i,j)]),n,top ? 255 : 0)); };
        // Where the ice ends between two corners: one point for both sides, so the light goes over from the wall to the keel without a line.
        const auto rim=[&](int i, int j, bool down) {
            auto& id=edge[down][j*(N+1)+i]; if (id>=0) return int(id); const int a=k(i,j), b=down ? k(i,j+1) : k(i+1,j); const bool ice=in(i,j);
            const double A=there[a], B=there[b], f=std::clamp((.5-A)/(B-A),.02,.98), h=.5*(double(low[ice ? a : b])+double(high[ice ? a : b])), sunk=std::min(h,-.02); const double x=i+(down ? 0 : f), y=j+(down ? f : 0);
            const planet::Vec up=t.at(x/N,y/N); const auto away=[&](double dx, double dy) { return t.at((x+dx)/N,(y+dy)/N)-t.at((x-dx)/N,(y-dy)/N); };
            const auto slope=[&](int q) { return .5*((double(there[a+q])-there[a-q])+(double(there[b+q])-there[b-q])); }; planet::Vec out=away(1,0)*-slope(1)+away(0,1)*-slope(W); const double l=planet::length(out); out=l>1e-15 ? out*(1/l) : up*0.;
            return int(id=put(up*(R+sunk)-middle,sunk,planet::normalize(out-up*.15),128)); };
        for (int j=0;j<N;++j) for (int i=0;i<N;++i) {
            // Round the square: its corners (c) and the ends of the ice between them, in one turn.
            constexpr int X[4]={0,1,1,0}, Y[4]={0,0,1,1}; struct End { int i, j; bool corner, down; }; End ring[8]; int many=0; bool ice[4]; int mask=0; for (int c=0;c<4;++c) { ice[c]=in(i+X[c],j+Y[c]); mask|=ice[c]<<c; } if (!mask) continue;
            const auto cut=[&](int c) -> End { return c==0 ? End{i,j,false,false} : c==1 ? End{i+1,j,false,true} : c==2 ? End{i,j+1,false,false} : End{i,j,false,true}; };
            const auto lay=[&](const End* e, int n) {
                int lo[8], hi[8]; for (int q=0;q<n;++q) { if (e[q].corner) { lo[q]=corner(e[q].i,e[q].j,false); hi[q]=corner(e[q].i,e[q].j,true); } else { lo[q]=rim(e[q].i,e[q].j,e[q].down); hi[q]=lo[q]; } }
                for (int q=2;q<n;++q) { for (int w:{lo[0],lo[q],lo[q-1]}) below.push_back(std::uint16_t(w)); for (int w:{hi[0],hi[q-1],hi[q]}) above.push_back(std::uint16_t(w)); }
                // The wall on the border of the tile.
                for (int q=0;q<n;++q) { const End &a=e[q], &b=e[(q+1)%n]; const int r=(q+1)%n; const auto on=[&](int side) { const auto lies=[&](const End& p) { return side==0 ? p.j==0 && !(!p.corner && p.down) : side==1 ? p.i==N && !(!p.corner && !p.down) : side==2 ? p.j==N && !(!p.corner && p.down) : p.i==0 && !(!p.corner && !p.down); }; return lies(a) && lies(b); };
                    if (!on(0) && !on(1) && !on(2) && !on(3)) continue;
                    if (a.corner) for (int w:{lo[q],lo[r],hi[q]}) below.push_back(std::uint16_t(w));
                    if (b.corner) for (int w:{hi[q],lo[r],hi[r]}) below.push_back(std::uint16_t(w)); } };
            if (mask==5 || mask==10) { for (int c=0;c<4;++c) if (ice[c]) { const End e[3]={cut((c+3)&3),{i+X[c],j+Y[c],true,false},cut(c)}; lay(e,3); } continue; }      // two corners across: two pieces
            for (int c=0;c<4;++c) { if (ice[c]) ring[many++]={i+X[c],j+Y[c],true,false}; if (ice[c]!=ice[(c+1)&3]) ring[many++]=cut(c); }
            lay(ring,many);
        }
        if (below.empty()) return;
        Head h{{middle.x,middle.y,middle.z},std::uint32_t(v.size()),std::uint32_t(below.size()),std::uint32_t(below.size()+above.size())}; below.insert(below.end(),above.begin(),above.end());
        static thread_local std::int16_t deep[kGrid]; for (int j=0;j<=N;++j) for (int i=0;i<=N;++i) deep[j*(N+1)+i]=in(i,j) ? std::int16_t(std::clamp(low[k(i,j)]*-100.f,1.f,32000.f)) : std::int16_t(0);
        out.resize(sizeof h+sizeof deep+v.size()*sizeof(Keel)+below.size()*2); auto* to=out.data(); const auto add=[&](const void* p, std::size_t n) { std::memcpy(to,p,n); to+=n; };
        add(&h,sizeof h); add(deep,sizeof deep); add(v.data(),v.size()*sizeof(Keel)); add(below.data(),below.size()*2);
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
        static thread_local std::array<planet::Vec,kCount> slope; static thread_local std::array<bool,kCount> edge;
        const double sag=step*step/(6*R); const planet::Vec middle=t.at(.5,.5)*R;      // the flat squares of a wide tile lie under the round sea
        std::vector<Raft> v; v.reserve(kCount);
        const auto byte=[](double x) { return std::uint8_t(std::lround(std::clamp(x,0.0,1.0)*255)); }; const auto side=[](double x) { return std::uint8_t(std::lround(std::clamp(x*127+127,0.0,254.0))); };
        for (int j=0;j<=N;++j) for (int i=0;i<=N;++i) {
            const auto& d=deck[(j+1)*W+i+1]; const auto h=[&](int a, int b) { const auto& q=deck[(j+b+1)*W+i+a+1]; return q.there>0 ? double(q.up) : double(d.up); };
            const planet::Vec p=t.at(double(i)/N,double(j)/N)*(R+d.up+sag)-middle;
            const planet::Vec a=t.at((i+1.0)/N,double(j)/N)*(R+h(1,0))-t.at((i-1.0)/N,double(j)/N)*(R+h(-1,0)), b=t.at(double(i)/N,(j+1.0)/N)*(R+h(0,1))-t.at(double(i)/N,(j-1.0)/N)*(R+h(0,-1));
            planet::Vec n=planet::normalize(planet::cross(a,b));
            // A wall on a grid is a row of steps: each would look its own way and light the wall in stripes. The share of ice around knows how the edge runs.
            const auto ice=[&](int x, int y) { return double(deck[(j+y+1)*W+i+x+1].there); }; const double gx=ice(1,-1)-ice(-1,-1)+2*(ice(1,0)-ice(-1,0))+ice(1,1)-ice(-1,1), gy=ice(-1,1)-ice(-1,-1)+2*(ice(0,1)-ice(0,-1))+ice(1,1)-ice(1,-1);
            const planet::Vec up=t.at(double(i)/N,double(j)/N), away=(t.at((i+1.0)/N,double(j)/N)-t.at((i-1.0)/N,double(j)/N))*-gx+(t.at(double(i)/N,(j+1.0)/N)-t.at(double(i)/N,(j-1.0)/N))*-gy; const double l=planet::length(away), flat=std::clamp(planet::dot(n,up),0.,1.);
            if (std::hypot(gx,gy)>.5 && l>1e-15 && flat<.95) n=up*flat+away*(std::sqrt(1-flat*flat)/l);
            slope[std::size_t(j*(N+1)+i)]=n; edge[std::size_t(j*(N+1)+i)]=std::hypot(gx,gy)>.2 && l>1e-15;
            v.push_back({{float(p.x),float(p.y),float(p.z)},d.up,{side(n.x),side(n.y),side(n.z),byte(d.there)},{byte(std::sqrt(d.color[0])),byte(std::sqrt(d.color[1])),byte(std::sqrt(d.color[2])),byte(d.share)},{byte(d.bare),0,0,0}});
        }
        // Corners that stand out and those that stand back share their light, or the rim looks like teeth.
        for (int j=0;j<=N;++j) for (int i=0;i<=N;++i) if (edge[std::size_t(j*(N+1)+i)]) {
            planet::Vec n{0,0,0}; for (int b=std::max(j-1,0);b<=std::min(j+1,N);++b) for (int a=std::max(i-1,0);a<=std::min(i+1,N);++a) if (edge[std::size_t(b*(N+1)+a)]) n=n+slope[std::size_t(b*(N+1)+a)];
            n=planet::normalize(n); auto& to=v[std::size_t(j*(N+1)+i)].normal; to[0]=side(n.x); to[1]=side(n.y); to[2]=side(n.z);
        }
        out.resize(24+v.size()*sizeof(Raft)); std::memcpy(out.data(),&middle,24); std::memcpy(out.data()+24,v.data(),v.size()*sizeof(Raft));
    }
};

} // namespace genesis::world
