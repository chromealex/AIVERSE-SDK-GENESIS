#pragma once
// Where rain gathers on the ground round the eye. The heights of the land are read on a lattice that belongs to the body, not to the eye, small unevenness is added, and every hollow is filled
// from its own bottom: to its brim, but no deeper than kDeep. So a puddle lies where it lies from wherever one looks, and none hangs on a slope. The unevenness is drawn, the hollows are those
// of the ground. Without a video card, for the test as well; Rain.h makes a picture of deep() and puts it on the ground. docs/weather.md
#include "../planet/Tile.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <limits>
#include <queue>
#include <utility>
#include <vector>

namespace genesis::world {

class Puddles {
public:
    using Vec=planet::Vec;
    static constexpr int kSide=224;             // cells
    static constexpr double kCell=2.5;          // m
    static constexpr double kDeep=.18;          // m, the most that stands anywhere
    static constexpr double kStep=16;           // cells the eye goes before the square follows it
    static constexpr double kReach=(kSide/2-kStep-1)*kCell;      // m round the eye that the square always covers
    /// Height of the land, m, and how fine what it was read from is. False: not known yet. NAN: no puddles there, such as the sea.
    using Land=std::function<bool(int, Vec, double&, int&)>;

    void clear() { body_=-1; whole_=false; }
    /// Once a picture while the ground is wet: reads some of the land, fills the hollows once all of it is known. True: deep() has changed.
    bool step(int body, Vec eye, double radius, const Land& land, double dt, int many=3000) {
        const Vec up=planet::normalize(eye); bool moved=false;
        if (body!=body_ || radius!=radius_ || planet::length(up-home_)*radius>roam(radius)) { begin(body,up,radius); moved=true; }
        place(up,eyeU_,eyeV_); const int i=int(std::floor(eyeU_/kCell))-kSide/2, j=int(std::floor(eyeV_/kCell))-kSide/2;
        if (std::max(std::abs(i-atI_),std::abs(j-atJ_))>=kStep) { shift(i,j); moved=true; }
        rest_-=dt; if (row_<0 && rest_<=0) row_=0;
        for (;many>0 && row_>=0;many-=kSide) {
            for (int x=0;x<kSide;++x) {
                double h=0; int fine=0; auto& c=cells_[std::size_t(row_*kSide+x)]; const Vec d=way(atI_+x,atJ_+row_);
                // What was read from finer ground stays when that ground has been put away: what one looks at must not depend on where one has looked.
                if (!land(body,d,h,fine) || fine<c.fine) continue;
                if (const float g=float(h); c.fine<0 || std::isnan(g)!=std::isnan(c.land) || std::fabs(g-c.land)>.01f) { if (c.fine<0) c.rough=float(rough(d*radius)); c.land=g; stale_=true; } c.fine=fine;
            }
            if (++row_==kSide) { row_=-1; rest_=whole_ && !stale_ ? 5 : 1; if (std::exchange(stale_,false)) fill(); }
        }
        // A finer look at the ground moves the edge of a puddle: over a second, not at once.
        bool eased=false; const float k=float(1-std::exp(-dt/.5)); if (easing_) { easing_=false; for (auto& c:cells_) if (c.deep!=c.want) { c.deep+=(c.want-c.deep)*k; if (std::fabs(c.deep-c.want)<.001f) c.deep=c.want; else easing_=true; eased=true; } }
        return moved || eased;
    }
    bool ready() const { return whole_; }
    bool busy() const { return easing_ || !whole_; }
    /// Metres of water in a cell of the square, and the square itself: the place of its corner and of the eye, m along x() and y().
    float deep(int i, int j) const { return cells_[std::size_t(j*kSide+i)].deep; }
    /// Metres of water over a place, 0 outside of the square.
    double lies(Vec dir) const { double u=0, v=0; place(planet::normalize(dir),u,v); const int i=int(std::floor(u/kCell))-atI_, j=int(std::floor(v/kCell))-atJ_; return whole_ && i>=0 && j>=0 && i<kSide && j<kSide ? double(deep(i,j)) : 0; }
    double cornerU() const { return atI_*kCell; } double cornerV() const { return atJ_*kCell; }
    double eyeU() const { return eyeU_; } double eyeV() const { return eyeV_; }
    Vec x() const { return x_; } Vec y() const { return y_; }
    /// The middle of a cell on the ball.
    Vec at(int i, int j) const { return way(atI_+i,atJ_+j); }

private:
    struct Cell { float land=0, rough=0, deep=0, want=0; int fine=-1; };
    int body_=-1, atI_=0, atJ_=0, row_=-1; double radius_=1, rest_=0, eyeU_=0, eyeV_=0; bool whole_=false, stale_=false, easing_=false; Vec home_{0,1,0}, x_{1,0,0}, y_{0,0,1}; std::vector<Cell> cells_, old_; std::vector<float> level_, bed_;

    /// The lattice is flat, so it has a home every few kilometres; always the same ones, or one would come back to other puddles.
    static double roam(double radius) { return std::min(3000.,radius*.02); }
    void begin(int body, Vec up, double radius) {
        body_=body; radius_=radius; const double grid=roam(radius)*.8; home_=planet::normalize(Vec{std::round(up.x*radius/grid),std::round(up.y*radius/grid),std::round(up.z*radius/grid)});
        x_=planet::normalize(planet::cross(std::fabs(home_.y)>.9 ? Vec{1,0,0} : Vec{0,1,0},home_)); y_=planet::cross(home_,x_);
        place(up,eyeU_,eyeV_); atI_=int(std::floor(eyeU_/kCell))-kSide/2; atJ_=int(std::floor(eyeV_/kCell))-kSide/2; cells_.assign(std::size_t(kSide*kSide),{}); row_=0; whole_=stale_=easing_=false;
    }
    void place(Vec up, double& u, double& v) const { const double k=radius_/planet::dot(up,home_); u=planet::dot(up,x_)*k; v=planet::dot(up,y_)*k; }
    Vec way(int i, int j) const { return planet::normalize(home_+x_*((i+.5)*kCell/radius_)+y_*((j+.5)*kCell/radius_)); }
    void shift(int i, int j) {
        old_.assign(std::size_t(kSide*kSide),{}); for (int y=0;y<kSide;++y) for (int x=0;x<kSide;++x) { const int a=x+i-atI_, b=y+j-atJ_; if (a>=0 && b>=0 && a<kSide && b<kSide) old_[std::size_t(y*kSide+x)]=cells_[std::size_t(b*kSide+a)]; }
        cells_.swap(old_); atI_=i; atJ_=j; row_=0; stale_=true;
    }

    static double chance(int x, int y, int z) { std::uint32_t n=std::uint32_t(x)*1597334677u^std::uint32_t(y)*3812015801u^std::uint32_t(z)*2798796415u; n=(n^(n>>16))*2654435769u; n^=n>>15; return double(n>>8)/16777215.; }
    static double noise(Vec p) {
        const double i=std::floor(p.x), j=std::floor(p.y), k=std::floor(p.z); const auto s=[](double t) { return t*t*(3-2*t); }; const double x=s(p.x-i), y=s(p.y-j), z=s(p.z-k); double sum=0;
        for (int c=0;c<8;++c) sum+=((c&1) ? x : 1-x)*((c&2) ? y : 1-y)*((c&4) ? z : 1-z)*chance(int(i)+(c&1),int(j)+(c>>1&1),int(k)+(c>>2));
        return sum;
    }
    /// Unevenness smaller than the heights have it, m: low waves, and here and there a pit some metres wide, which holds water on a gentle slope too.
    static double rough(Vec p) { const double t=std::clamp((noise(p*(1/8.))-.55)/.3,0.,1.); return .34*noise(p*(1/17.))+.20*noise(p*(1/6.5))-.7*t*t*(3-2*t); }

    /// Every hollow holds water from its own bottom up to kDeep, or to where it runs over: the lowest level that none of its neighbours lets sink.
    void fill() {
        constexpr float none=-std::numeric_limits<float>::infinity(); const auto n=cells_.size(); bed_.resize(n); level_.resize(n); using Item=std::pair<float,int>; std::vector<Item> all; all.reserve(n*2);
        for (std::size_t c=0;c<n;++c) { const int x=int(c)%kSide, y=int(c)/kSide; const auto& q=cells_[c]; const bool out=q.fine<0 || std::isnan(q.land), rim=x==0 || y==0 || x==kSide-1 || y==kSide-1; bed_[c]=out ? none : q.land+q.rough; level_[c]=out || rim ? bed_[c] : bed_[c]+float(kDeep); all.push_back({level_[c],int(c)}); }
        std::priority_queue<Item,std::vector<Item>,std::greater<Item>> next(std::greater<Item>{},std::move(all));
        while (!next.empty()) {
            const auto [l,c]=next.top(); next.pop(); if (l>level_[std::size_t(c)]) continue; const int x=c%kSide, y=c/kSide;
            for (int k=0;k<8;++k) { static constexpr int dx[]={1,-1,0,0,1,1,-1,-1}, dy[]={0,0,1,-1,1,-1,1,-1}; const int a=x+dx[k], b=y+dy[k]; if (a<0 || b<0 || a>=kSide || b>=kSide) continue; const auto o=std::size_t(b*kSide+a); const float t=std::max(bed_[o],l); if (t<level_[o]) { level_[o]=t; next.push({t,int(o)}); } }
        }
        for (std::size_t c=0;c<n;++c) { const float w=bed_[c]==none ? 0 : level_[c]-bed_[c]; cells_[c].want=w; if (!whole_) cells_[c].deep=w; else if (w!=cells_[c].deep) easing_=true; }
        whole_=true;
    }
};

} // namespace genesis::world
