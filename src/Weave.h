#pragma once
// GENESIS, what a piece of a town looks like where a square metre of floor is worth so much. Nothing here knows a house, a row, a court or a street. There is a square of ground that
// goes on beyond its edges as it begins, cut into cells of a room each; every cell is open or built some storeys high. A change stays if the square then brings more in a year.
//
//   weave::Site s; s.floor=6;  const auto w=weave::grow(s,seed);        // half a second
//   w.high[y*w.n+x]      storeys;      w.courts, w.lanes, w.pieces ...   what has come out, named afterwards
//
// What speaks for and against: floor has the day that comes in through its sides over the roofs opposite; each metre of outer wall and each corner is work, and lets the warmth out;
// each storey more is dearer and further up; every built cell has to be reached from the open that leads on, by those who walk; who passes there is heard inside, and nobody passes
// where the open leads nowhere; open ground by the house is worth something in itself, the first metres most. Hours of life a year for a square metre. Rough: square cells, flat ground, no slant roofs.
#include "DetMath.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace aiverse::genesis::weave {
struct Site {
    double floor=6, c=4, storeyM=2.6;            // what a m2 with full day and no noise is worth; metres of a cell and of a storey
    double dark=.4;                              // what floor without day is worth against that
    double slab=1.2, skin=.9, corner=1.0;        // a year: a m2 of floor; a m2 of outer wall with the warmth it lets out; a metre of an upright edge
    double bears=4, up=.06;                      // storeys over the first that double the work of a floor; what a m2 a storey higher loses by the climb
    double lift=0;                               // with lifts: what a m2 loses by waiting for one, and no storey costs a climb any more; 0: none
    double noise=.6, green=1.3;                   // what passers-by take from a m2 behind an open side; what open ground by the house is worth to a m2 of floor, when there is plenty of it
    double laneM=3; bool feet=true; int most=24; // the least breadth of a way; whether they come along the ground
};
struct Weave { int n=0; double c=0; std::vector<std::uint8_t> high; double net=-1e300, floors=0, covers=0, day=0;      // hours a year, floor and cover for a m2 of ground; day: 0..1 of the mean floor
    double courts=0, lanes=0; int pieces=0; double courtM=0, storeys=0, dim=0;        // shares of the ground that is open and leads nowhere, or leads on; pieces that stand apart; metres across the mean court; storeys of what is built; share of the floor that has next to no day
    int at(int x, int y) const { return ((y%n+n)%n)*n+(x%n+n)%n; } };

namespace detail {
struct Judge { const Site& s; int n; std::vector<int> mark, queue, offX, offY; std::vector<std::uint8_t> through;
    Judge(const Site& a, int n_) : s(a), n(n_), mark(std::size_t(n_*n_)), offX(mark.size()), offY(mark.size()), through(mark.size()) {}
    int at(int x, int y) const { return ((y%n+n)%n)*n+(x%n+n)%n; }
    /// Which open ground leads on: it comes back to itself over the edge of the square. Returns how many parts there are of that for which want holds.
    template<class F> int parts(const F& want, std::vector<std::uint8_t>* on) { std::fill(mark.begin(),mark.end(),-1); int k=0; for (int i=0;i<n*n;++i) { if (mark[std::size_t(i)]>=0 || !want(i)) continue; queue.assign(1,i); mark[std::size_t(i)]=k; offX[std::size_t(i)]=i%n; offY[std::size_t(i)]=i/n; bool goes=false;
            for (std::size_t q=0;q<queue.size();++q) { const int a=queue[q], X=offX[std::size_t(a)], Y=offY[std::size_t(a)]; static constexpr int d[4][2]{{1,0},{0,1},{-1,0},{0,-1}}; for (const auto& v:d) { const int x=X+v[0], y=Y+v[1], b=at(x,y); if (!want(b)) continue; if (mark[std::size_t(b)]<0) { mark[std::size_t(b)]=k; offX[std::size_t(b)]=x; offY[std::size_t(b)]=y; queue.push_back(b); } else if (offX[std::size_t(b)]!=x || offY[std::size_t(b)]!=y) goes=true; } }
            if (on) for (int a:queue) (*on)[std::size_t(a)]=goes; ++k; } return k; }
    double worth(const std::vector<std::uint8_t>& h, Weave* out=nullptr) {
        std::fill(through.begin(),through.end(),std::uint8_t(0)); parts([&](int i) { return !h[std::size_t(i)]; },&through); static constexpr int d[4][2]{{1,0},{0,1},{-1,0},{0,-1}}; const double c=s.c, a=c*c, reach=2.6*s.storeyM; double sum=0, floors=0, days=0, dim=0; int open=0;
        for (int i=0;i<n*n;++i) { const int H=h[std::size_t(i)], x=i%n, y=i/n; if (!H) { ++open; continue; }
            int near=99; if (s.feet) { for (const auto& v:d) for (int k=1;k<=5;++k) { const int b=at(x+v[0]*k,y+v[1]*k); if (!h[std::size_t(b)]) { if (through[std::size_t(b)]) near=std::min(near,k); else continue; break; } } } else near=1;
            // By every side: how far through the rooms to the open, what is opposite, who passes.
            for (int l=0;l<H;++l) { double lit=0, loud=0, warm=0; for (int k=0;k<4;++k) { const auto& v=d[k]; int in=0; while (in<4 && h[std::size_t(at(x+v[0]*(in+1),y+v[1]*(in+1)))]>l) ++in; if (in==4) continue; double rise=0; int seen=0; for (int q=1;q<=12;++q) { const int b=at(x+v[0]*(in+q),y+v[1]*(in+q)), o=h[std::size_t(b)]; if (o>l) rise=std::max(rise,(o-l-.5)*s.storeyM/((q-.5)*c)); else if (!seen) seen=q; }
                    const double sky=1-rise/std::sqrt(1+rise*rise), dim_=dmath::exp(-in*c/reach); lit+=sky*dim_; if (!in) warm+=1; const int b=at(x+v[0]*(in+1),y+v[1]*(in+1)); if (!h[std::size_t(b)] && through[std::size_t(b)]) loud+=dim_*dmath::exp(-l*.35); }
                if (l==H-1) lit+=.35; const double day=1-dmath::exp(-1.6*lit); double v=s.floor*(s.dark+(1-s.dark)*day)-s.noise*std::min(1.,loud)-s.slab*(1+dmath::pow(l/s.bears,1.6))-(s.lift>0 ? std::min(s.up*l,s.lift) : s.up*l*(1+l*.12)); sum+=v*a-warm*c*s.storeyM*s.skin; days+=day; dim+=day<.3; ++floors; }
            sum-=s.slab*a*.35; /* roof and foot */ if (near>4) sum-=s.floor*a*H*.8; else if (near>1) sum-=.06*(near-1)*s.floor*a*H; }
        // Upright edges, where two walls meet.
        for (int i=0;i<n*n;++i) { const int x=i%n, y=i/n, q[4]{h[std::size_t(i)],h[std::size_t(at(x+1,y))],h[std::size_t(at(x+1,y+1))],h[std::size_t(at(x,y+1))]}; int lo[4]{q[0],q[1],q[2],q[3]}; std::sort(lo,lo+4); for (int l=0;l<lo[3];++l) { const bool b[4]{q[0]>l,q[1]>l,q[2]>l,q[3]>l}; const int k=b[0]+b[1]+b[2]+b[3]; if (k==1 || k==3) sum-=s.corner*s.storeyM; else if (k==2 && b[0]==b[2]) sum-=2*s.corner*s.storeyM; } }
        const double share=double(open)/(n*n), of=floors/double(n*n); if (floors>0) sum+=s.green*a*floors*(1-dmath::exp(-open/floors));       // beasts, washing, a garden, children
        if (s.feet) { int goes=0; for (auto t:through) goes+=t; if (!goes) sum-=1e6; const int wide=std::max(1,int(std::ceil(s.laneM/c-.3))); if (wide>1) for (int i=0;i<n*n;++i) if (through[std::size_t(i)]) { const int x=i%n, y=i/n; int w=1, v=1; for (int k=1;k<wide && !h[std::size_t(at(x+k,y))];++k) ++w; for (int k=1;k<wide && !h[std::size_t(at(x-k,y))];++k) ++w; for (int k=1;k<wide && !h[std::size_t(at(x,y+k))];++k) ++v; for (int k=1;k<wide && !h[std::size_t(at(x,y-k))];++k) ++v; if (std::min(w,v)<wide) sum-=s.floor*a*.8; } }
        const double all=a*n*n; if (out) { out->net=sum/all; out->floors=of; out->covers=1-share; out->day=floors ? days/floors : 0; out->dim=floors ? dim/floors : 0; out->storeys=open<n*n ? floors/(n*n-open) : 0; int goes=0; for (auto t:through) goes+=t; out->lanes=double(goes)/(n*n); out->courts=double(open-goes)/(n*n); auto t=through; const int yards=parts([&](int i) { return !h[std::size_t(i)] && !t[std::size_t(i)]; },nullptr); out->courtM=yards ? std::sqrt(double(open-goes)/yards)*c : 0; out->pieces=parts([&](int i) { return h[std::size_t(i)]>0; },nullptr); }
        return sum/all; } };
} // namespace detail

/// The best of what one start leads to. n: cells along the square.
inline Weave grow(const Site& s, std::uint64_t seed=1, int n=14, int tries=24000) {
    std::uint64_t dice=seed*0x9e3779b97f4a7c15ull+11; const auto luck=[&] { dice^=dice<<13; dice^=dice>>7; dice^=dice<<17; return double(dice>>11)*0x1p-53; }; detail::Judge j(s,n); Weave w; w.n=n; w.c=s.c; std::vector<std::uint8_t> h(std::size_t(n*n),0); double now=-1e300; std::vector<std::uint8_t> best=h;
    for (int k=0;k<40;++k) { auto t=h; const double thick=luck(); const int up=1+int(luck()*luck()*s.most); for (auto& v:t) v=luck()<thick ? up : 0; const double q=j.worth(t); if (q>now) { now=q; best=t; } } h=best; double top=now;
    for (int k=0;k<tries;++k) { const double cool=1-double(k)/tries; auto t=h; const int x=int(luck()*n), y=int(luck()*n); const double what=luck();
        if (what<.35) { auto& v=t[std::size_t(j.at(x,y))]; v=luck()<.5 ? 0 : std::uint8_t(std::clamp(int(h[std::size_t(j.at(x+(luck()<.5 ? 1 : -1),y))])+int(luck()*3)-1,0,s.most)); }
        else if (what<.75) { const int wx=1+int(luck()*luck()*n), wy=1+int(luck()*luck()*n), v=luck()<.45 ? 0 : h[std::size_t(j.at(x+int(luck()*5)-2,y+int(luck()*5)-2))]; for (int b=0;b<wy;++b) for (int a=0;a<wx;++a) t[std::size_t(j.at(x+a,y+b))]=std::uint8_t(v); }
        else if (what<.9) { const int step=luck()<.5 ? 1 : -1, r=1+int(luck()*n/2); for (int b=-r;b<=r;++b) for (int a=-r;a<=r;++a) { auto& v=t[std::size_t(j.at(x+a,y+b))]; if (v && (2*r+1<=n || (a+r<n && b+r<n))) v=std::uint8_t(std::clamp(int(h[std::size_t(j.at(x+a,y+b))])+step,1,s.most)); } }
        else { const int dx=int(luck()*3)-1, dy=int(luck()*3)-1, r=1+int(luck()*n/3); for (int b=0;b<r;++b) for (int a=0;a<r;++a) t[std::size_t(j.at(x+a,y+b))]=h[std::size_t(j.at(x+a+dx,y+b+dy))]; }
        const double q=j.worth(t); if (q>now || luck()<dmath::exp((q-now)/(s.floor*.05*cool*cool+1e-9))) { h=t; now=q; if (q>top) { top=q; best=h; } } }
    w.high=best; if (top<=0) std::fill(w.high.begin(),w.high.end(),std::uint8_t(0)); j.worth(w.high,&w); if (top<=0) w.net=0; return w;
}
} // namespace aiverse::genesis::weave
