#pragma once
// The smooth way as src/Track.h found it, on the ground from end to end: rails, what lies across, broken stone. docs/cart.md
//
//   const auto w=trackForm(track, then, 40, 9000);      // z=0: the top of the rail, the ground lies track.stackM() under it; 40 m to both sides; 9000 stones one by one near the middle
#include "../../src/Track.h"
#include "CraftForm.h"

namespace genesis::world::ware {
inline Mesh trackForm(const aiverse::genesis::track::Track& w, const goods::Then& t, double half=40, int stones=9000) {
    Mesh m; if (!w.known) return m; using aiverse::genesis::track::kFall; const Colour rail=hue(w.rail), tie=hue(w.tie), stone=hue(int(goods::Make::Flint)); const double seat=-w.railHighM, top=seat-w.tieHighM+w.sinkM, foot=top-w.sinkM-w.bedM; const int bolt=t.of(goods::Make::Iron).price>0 ? int(goods::Make::Iron) : w.tie;
    // A foot, a neck and a head: what bends lies far from its middle. Where wheels run it shines.
    m.lit(1,0,.2,1); const double W=w.railWideM/2, H=w.railHighM; const std::vector<std::array<double,2>> cut{{W*1.25,-H},{W*1.25,-H*.86},{W*.42,-H*.70},{W*.42,-H*.36},{W,-H*.24},{W,-H*.05},{W*.86,0},{-W*.86,0},{-W,-H*.05},{-W,-H*.24},{-W*.42,-H*.36},{-W*.42,-H*.70},{-W*1.25,-H*.86},{-W*1.25,-H}};
    for (int s:{-1,1}) for (std::size_t i=0;i+1<cut.size();++i) { const double y=s*w.gaugeM/2; m.lit(1,0,i==6 ? 0 : .5,i==6 ? 1 : 0); m.quad({-half,y+cut[i][0],cut[i][1]},{half,y+cut[i][0],cut[i][1]},{half,y+cut[i+1][0],cut[i+1][1]},{-half,y+cut[i+1][0],cut[i+1][1]},rail,made(w.rail)); }
    m.lit(1,0,.6,.2); const int ties=int(2*half/w.stepM); for (int i=0;i<ties;++i) { const double x=-half+w.stepM*(i+.5), tilt=.012*(dice(i,3)-.5), age=.8+.4*dice(i,5); const V X{std::cos(tilt),std::sin(tilt),0}, Y{-X.y,X.x,0}; m.block({x,.03*(dice(i,4)-.5),seat-w.tieHighM/2},{w.tieWideM/2,w.tieLongM/2,w.tieHighM/2},tie*age,made(w.tie),X,Y,.008);
        for (int s:{-1,1}) for (int e:{-1,1}) { const V at{x+e*w.tieWideM*.2,s*w.gaugeM/2+e*W*1.6,seat}; m.block(at+V{0,-e*W*.25,H*.10},{.018,W*.55,H*.05+.004},hue(bolt),made(bolt),{1,0,0},{0,1,0},.002); m.turned(at+V{0,e*W*.1,H*.15},{0,0,1},{{.011,0},{.011,.012},{.008,.016},{0,.016}},6,hue(bolt),made(bolt)); } }
    // Its bed: even on top, then falling as steep as broken stone lies, down into the ground that was made ready for it (track::Grade).
    const int nx=std::max(8,int(half*2/.25)); const double wide=w.topM+kFall*(top-foot+.03); const auto flank=[&](double y) { return y<=w.topM ? top : top-(y-w.topM)/kFall; };
    for (int s:{-1,1}) { const auto bed=[&](double u, double v) { const double x=half*(2*u-1)*s, y=wide*v; return V{x,s*y,flank(y)+.008*noise({x*9,y*9,double(s)})}; }; m.lit(.9,0,.6,0); m.sheet(nx,22,bed,stone,made(goods::Make::Flint));
        // Stones one by one, thick near the middle: broken, so with flat sides and sharp edges.
        static constexpr double q=1.618; static constexpr V in[12]{{-1,q,0},{1,q,0},{-1,-q,0},{1,-q,0},{0,-1,q},{0,1,q},{0,-1,-q},{0,1,-q},{q,0,-1},{q,0,1},{-q,0,-1},{-q,0,1}}; static constexpr int face[20][3]{{0,11,5},{0,5,1},{0,1,7},{0,7,10},{0,10,11},{1,5,9},{5,11,4},{11,10,2},{10,7,6},{7,1,8},{3,9,4},{3,4,2},{3,2,6},{3,6,8},{3,8,9},{4,9,5},{2,4,11},{6,2,10},{8,6,7},{9,8,1}};
        m.lit(1,0,.35,0); for (int i=0;i<stones/2;++i) { const unsigned id=unsigned(i*2+(s>0)); const double a=2*dice(id,11)-1, x=half*.98*a*std::fabs(a), y=wide*std::sqrt(dice(id,12))*1.02, r=.016+.022*dice(id,13)*dice(id,14); const double tone=.65+.8*dice(id,15); V p[12]; for (int k=0;k<12;++k) p[k]=in[k]*(r/1.9*(.62+.7*dice(id*13u+unsigned(k),16))); const double c=std::cos(6.28*dice(id,17)), d=std::sin(6.28*dice(id,17)); for (auto& o:p) o=V{x+o.x*c-o.y*d,s*y+o.x*d+o.y*c,flank(y)+r*.35+o.z*.8};
            bool under=false; const double n=std::round((x+half)/w.stepM-.5), tx=-half+w.stepM*(n+.5); under=std::fabs(x-tx)<w.tieWideM/2+r*.7 && y<w.tieLongM/2+r; if (under) continue; for (const auto& f:face) { const V A=p[f[0]], B=p[f[1]], C=p[f[2]], N=unit(cross(B-A,C-A)); const auto b=m.point(A,N,stone*tone,hamlet::as(made(goods::Make::Flint)),0,0); m.point(B,N,stone*tone,hamlet::as(made(goods::Make::Flint)),0,0); m.point(C,N,stone*tone,hamlet::as(made(goods::Make::Flint)),0,0); m.index.insert(m.index.end(),{b,b+1,b+2}); } } }
    m.settle(); return m;
}
} // namespace genesis::world::ware
