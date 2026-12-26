// The houses of Verna's city seen from straight above: from the wall between two of them inward there is roof, and then the court, and no gap between; near, from afar and in the coarse pieces.
//   roof_check
#include "AbodeTall.h"
#include <cstdio>

using namespace genesis::world::abode;
int main() {
    int bad=0; Tint c{}; c.stone={.7,.7,.7}; c.dark={.2,.2,.2}; c.warm={.6,.5,.4}; c.paint=c.second=c.warm; c.face.known=true;
    for (const float sun:{0.f,.72f}) { c.face.roof[7]=sun; c.face.f[10][1]=sun>0 ? .16f : .45f; for (int which=0;which<grown::kCities;which+=2) { city()=which; for (const int piece:{40,78}) for (int detail=0;detail<3;++detail) {
        Mesh m; clothe(m,c,piece,detail); const V o=middleOf(piece); struct Up { double x[3], y[3], z[3], a; }; constexpr int kSide=40; std::vector<std::vector<Up>> at(kSide*kSide); const auto cellOf=[&](double v) { return std::clamp(int((v/kPiece+.75)/1.5*kSide),0,kSide-1); };
        // Only what looks up and is a roof: neither trees nor the ground of the courts.
        for (std::size_t i=0;i+2<m.index.size();i+=3) { Up t; bool roof=true; for (int k=0;k<3;++k) { const auto& p=m.points[m.index[i+std::size_t(k)]]; t.x[k]=p.x; t.y[k]=p.y; t.z[k]=p.z; roof=roof && p.n[3]!=std::uint8_t(kDeep); } t.a=(t.x[1]-t.x[0])*(t.y[2]-t.y[0])-(t.x[2]-t.x[0])*(t.y[1]-t.y[0]); if (!roof || t.a<1e-6) continue; const auto [x0,x1]=std::minmax({t.x[0],t.x[1],t.x[2]}); const auto [y0,y1]=std::minmax({t.y[0],t.y[1],t.y[2]}); for (int y=cellOf(y0);y<=cellOf(y1);++y) for (int x=cellOf(x0);x<=cellOf(x1);++x) at[std::size_t(y*kSide+x)].push_back(t); }
        const auto top=[&](V p) { double z=-1e9; for (const auto& t:at[std::size_t(cellOf(p.y)*kSide+cellOf(p.x))]) { const double u=((t.x[1]-p.x)*(t.y[2]-p.y)-(t.x[2]-p.x)*(t.y[1]-p.y))/t.a, v=((t.x[2]-p.x)*(t.y[0]-p.y)-(t.x[0]-p.x)*(t.y[2]-p.y))/t.a, w=1-u-v; if (u>=-1e-5 && v>=-1e-5 && w>=-1e-5) z=std::max(z,u*t.z[0]+v*t.z[1]+w*t.z[2]); } return z; };
        int all=0, open=0; for (const int i:housesOf(piece)) { const auto& h=houses()[std::size_t(i)]; const auto& l=lots()[std::size_t(i)]; if (l.use!=kLived) continue; const std::size_t n=h.corner.size(); for (std::size_t k=0;k<n;++k) for (const double along:{.1,.35,.6,.85}) { const V r=h.corner[k]+(h.corner[(k+1)%n]-h.corner[k])*along; bool fell=false, gap=false; for (double q=.99;q>.3;q-=.01) { const bool low=top(h.at+(r-h.at)*q-o)<l.high-1; if (low && !fell) { fell=true; gap=q>.97; } if (!low && fell) gap=true; if (gap) break; } ++all; open+=gap; } }
        std::printf("plates %.2f, city %d, piece %d, detail %d: %d lines over roofs, %d with a gap\n",sun,which,piece,detail,all,open); bad+=open; } } }
    std::printf("%d faults\n",bad); return bad!=0;
}
