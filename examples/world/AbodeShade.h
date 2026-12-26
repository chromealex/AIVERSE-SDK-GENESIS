#pragma once
// What a city that goes on for ever takes of the light, on one map of its whole pattern (AbodeTall.h): how high the shade of one house lies on the next, at any distance, where no shadow map reaches;
// how much of the sky the houses round a place take; how much of the sun comes back from what stands round it. AbodesLook.inc reads it, one look for a pixel.
//   CityShade c;  c.build();                      once: every roof on a grid, some tenths of a second
//   c.cast(sx,sy,sz)                              where the star stands, east, north and up of the city: 512 x 512 x 4 bytes
#include "AbodeTall.h"

namespace genesis::world::abode {
struct CityShade {
    static constexpr int kSide=512; static constexpr double kCell=kWide/kSide, kTall=640; static constexpr double kNear=45, kFar=220;      // kTall: metres of 255; kNear, kFar: how wide the two means of the heights reach
    std::vector<float> high, close, broad; std::array<double,3> star{}; int of=-1;      // of: which city()
    static int at(int x, int y) { return (y&(kSide-1))*kSide+(x&(kSide-1)); }
    /// The mean of what lies within so many metres: a box laid over it twice.
    static std::vector<float> mean(std::vector<float> v, double metres) { const int r=std::max(1,int(metres/kCell+.5)); std::vector<float> o(v.size()); for (int turn=0;turn<2;++turn) for (int way=0;way<2;++way) { for (int j=0;j<kSide;++j) { const auto id=[&](int i) { return std::size_t(way ? at(j,i) : at(i,j)); }; double sum=0; for (int i=-r;i<=r;++i) sum+=v[id(i)]; for (int i=0;i<kSide;++i) { o[id(i)]=float(sum/(2*r+1)); sum+=v[id(i+r+1)]-v[id(i-r)]; } } v.swap(o); } return v; }
    void build() {
        if (of==city()) return; of=city(); high.assign(std::size_t(kSide)*kSide,0); constexpr int F=4; std::vector<float> sum(high.size(),0); const auto look=[&](double x0, double x1) { return std::array{int(std::floor(x0/kCell*F)),int(std::ceil(x1/kCell*F))}; };
        for (std::size_t i=0;i<houses().size();++i) { const auto& h=houses()[i]; const auto& l=lots()[i]; if (l.use==kOpen) continue; const double court=l.use==kLived ? matAt(h.here.worth).court*.46 : 0; double x0=1e9, x1=-1e9, y0=1e9, y1=-1e9; for (const V c:h.corner) { x0=std::min(x0,c.x); x1=std::max(x1,c.x); y0=std::min(y0,c.y); y1=std::max(y1,c.y); }
            const auto ex=look(x0,x1), ey=look(y0,y1); for (int y=ey[0];y<=ey[1];++y) for (int x=ex[0];x<=ex[1];++x) { const double px=(x+.5)*kCell/F, py=(y+.5)*kCell/F; if (std::hypot(px-h.at.x,py-h.at.y)<court) continue; bool in=true; for (std::size_t k=0;k<h.corner.size() && in;++k) { const V a=h.corner[k], b=h.corner[(k+1)%h.corner.size()]; in=(b.x-a.x)*(py-a.y)-(b.y-a.y)*(px-a.x)>=0; } if (in) sum[std::size_t(at(x>>2,y>>2))]+=float(l.high)/(F*F); } }
        high=std::move(sum); const auto stands=[&](double X, double Y, double reach, const auto& top) { const int c=int(reach/kCell)+2, x0=int(std::floor(X/kCell)), y0=int(std::floor(Y/kCell)); for (int y=y0-c;y<=y0+c;++y) for (int x=x0-c;x<=x0+c;++x) { auto& h=high[std::size_t(at(x,y))]; h=std::max(h,float(top(std::max(std::hypot((x+.5)*kCell-X,(y+.5)*kCell-Y)-kCell*.35,0.)))); } };
        for (std::size_t k=0;k<middles().size();++k) { const auto& q=grown::kHalls[city()][k]; stands(middles()[k].x,middles()[k].y,q.radius,[&](double d) { return d<q.radius ? q.foot+q.rise*(1-d*d/(q.radius*q.radius)) : 0.; }); }
        for (const auto& r:risen()) if (r.shape.high>=40) stands(r.x,r.y,r.reach,[&](double d) { for (double z=r.shape.high;z>0;z-=6) if (ringOf(r,z)>=d) return z; return 0.; });
        close=mean(high,kNear); broad=mean(high,kFar); }
    /// 0: up to what height it is dark there, 1, 2: the means of the heights, near and far, all in kTall/255; 3: what share of all round lies in the sun.
    std::vector<std::uint8_t> cast(double sx, double sy, double sz) {
        build(); star={sx,sy,sz}; const double flat=std::max(std::hypot(sx,sy),1e-6), fall=std::max(sz,.02)/flat; sx/=flat; sy/=flat; const auto look=[&](const std::vector<float>& v, double x, double y) { const double fx=std::floor(x), fy=std::floor(y); const int i=int(fx), j=int(fy); const float u=float(x-fx), w=float(y-fy); return (v[std::size_t(at(i,j))]*(1-u)+v[std::size_t(at(i+1,j))]*u)*(1-w)+(v[std::size_t(at(i,j+1))]*(1-u)+v[std::size_t(at(i+1,j+1))]*u)*w; };
        std::vector<float> now=high, next(now.size()); double step=kCell*.75; for (int k=0;step<kTall/fall && step<9000;++k,step*=2) { const float down=float(step*fall); const double dx=sx*step/kCell, dy=sy*step/kCell; for (int y=0;y<kSide;++y) for (int x=0;x<kSide;++x) next[std::size_t(at(x,y))]=std::max(now[std::size_t(at(x,y))],look(now,x+dx,y+dy)-down); now.swap(next); }
        std::vector<float> sunny(now.size()); { const double d=kCell*1.1; for (int y=0;y<kSide;++y) for (int x=0;x<kSide;++x) { next[std::size_t(at(x,y))]=std::max(0.f,look(now,x+sx*d/kCell,y+sy*d/kCell)-float(d*fall)); sunny[std::size_t(at(x,y))]=sz>0 ? std::clamp((high[std::size_t(at(x,y))]-next[std::size_t(at(x,y))])/8+.5f,0.f,1.f) : 0; } } sunny=mean(std::move(sunny),60);
        std::vector<std::uint8_t> o(now.size()*4); const auto byte=[](double v) { return std::uint8_t(std::clamp(v*255+.5,0.,255.)); }; for (std::size_t i=0;i<now.size();++i) { o[i*4]=byte(next[i]/kTall); o[i*4+1]=byte(close[i]/kTall); o[i*4+2]=byte(broad[i]/kTall); o[i*4+3]=byte(sunny[i]); } return o; }
};
} // namespace genesis::world::abode
