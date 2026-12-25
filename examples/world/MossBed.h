#pragma once
// Where moss stands on a tile: the worker's half of Moss.h. No renderer.
// The picture of the ground decides by its own noise what lies at a place (macroGround() of Macro.h); the same noise is asked here, so tufts
// stand on the moss of that picture and end where it ends.
#include "Meadow.h"
#include <array>
#include <cstdint>

namespace genesis::world {

struct Sprig {
    float at[3], size;              // from the middle of the tile in the body's axes, metres; how tall and wide against others, about 1
    float up[3], turn;              // the normal of the ground, body axes; radians
    float color, mat, wood, dice;   // 24 bits, square root of the linear reflectance; how sure moss is here as a crust and as moss of a wood, 0..1; 0..1, its own
};
struct MossBed {
    static constexpr int kSide=24, kSprigs=kSide*kSide;
    static constexpr double kWide=.5625;        // metres
    static int level(double radius) { return std::clamp(int(std::lround(std::log2(radius*planet::kPi/2/kWide))),0,28); }

    // ---- mcNoise() of Macro.h, to the bit but for the rounding of the place
    static std::uint32_t stir(std::uint32_t x) { x^=x>>16; x*=0x7feb352du; x^=x>>15; x*=0x846ca68bu; x^=x>>16; return x; }
    static double hash(std::int64_t x, std::int64_t y, std::uint32_t k) { const auto h=stir(k^stir(std::uint32_t(x))^stir(std::uint32_t(y)^0xa942d51bu)); return double(h>>8)*(2./16777215)-1; }
    static double noise(double x, double y, double size, std::uint32_t k) {
        x/=size; y/=size; const double a=std::floor(x), b=std::floor(y); double u=x-a, v=y-b; u=u*u*(3-2*u); v=v*v*(3-2*v); const auto i=std::int64_t(a), j=std::int64_t(b);
        return (hash(i,j,k)*(1-u)+hash(i+1,j,k)*u)*(1-v)+(hash(i,j+1,k)*(1-u)+hash(i+1,j+1,k)*u)*v;
    }
    static double smooth(double a, double b, double x) { x=std::clamp((x-a)/(b-a),0.,1.); return x*x*(3-2*x); }

    /// Which of the first eight kinds of ground of Macro.h lies at a place of the chart: how strongly each wants it, the strongest gets it.
    static std::array<double,8> claims(const planet::Cover& c, double x, double y) {
        const double sand=c.sand/255., rock=c.rock/255., snow=c.snow/255., ice=c.ice/255., grass=c.grass/255., trees=c.trees/255.;
        const double n1=noise(x,y,2,11)*.45+noise(x,y,.5,12)*.35+noise(x,y,.125,15)*.2, n2=noise(x,y,4,13)*.45+noise(x,y,.8,14)*.35+noise(x,y,.16,16)*.2;
        const double free=std::max(1-snow-ice,0.), wood=smooth(.08,.72,trees+(n1-.5)*.3*(trees>=.02))*(1-.8*rock)*free, green=grass*(1-wood)*free, left=std::max(1-wood-green*.9,0.);
        const double moss=smooth(.46,.68,n1), twig=smooth(.50,.72,n2)*(1-moss);
        const double w[8]={sand*left,std::max(1-sand-rock-snow-ice,0.)*left,rock*left,snow,green,wood*(1-moss)*(1-twig),wood*moss,wood*twig};
        double r1=n1, r2=n2; { const double ex=x+.010*noise(x,y,.0625,21), ey=y+.010*noise(x,y,.0625,22); double size=.03125, much=.34; for (std::uint32_t o=0;o<2;++o, size*=.25, much*=.8) { r1+=much*noise(ex,ey,size,23+o); r2+=much*noise(ex,ey,size,27+o); } }
        std::array<double,8> v; for (int k=0;k<8;++k) v[k]=w[k]*std::exp2(1.5*(std::cos(k*2.4)*r1+std::sin(k*2.4)*r2));
        return v;
    }
    /// How sure it is that moss lies at a place of the chart (metres along the face, from the middle of the planet), -1..1, 0 on its border: as a crust that takes the
    /// place of the meadow, and as moss of a wood. Steep: it lies on the side of the chart, where the noise is another one.
    static std::array<double,2> sure(const planet::Cover& c, double x, double y) {
        if (c.lava>40) return {-1,-1}; const auto v=claims(c,x,y);
        const auto against=[&](int k) { double most=.02; for (int i=0;i<8;++i) if (i!=k) most=std::max(most,v[i]); return (v[k]-most)/(v[k]+most); };
        return {against(4),against(6)};
    }
    /// Bytes for Layer::give(): the middle as three doubles, a fourth without use, then sprigs.
    static void grow(const planet::Surface& s, const planet::Tile& t, std::vector<std::uint8_t>& out) {
        constexpr int N=16, W=N+3; double high[W*W]; planet::Cover cover[W*W]; s.fill(t,N,high,cover); out.clear(); if (s.folded()) return;
        const double R=s.radius(), sea=s.sea(), cell=t.side(R)/kSide; const auto& F=planet::kFaces[t.face]; const planet::Vec middle=t.at(.5,.5)*(R+high[(N/2+1)*W+N/2+1]);
        // Where moss thins out the colour of the ground is half that of soil; the moss itself keeps its own.
        const planet::Cover* green=cover; for (const auto& c:cover) if (c.grass>green->grass) green=&c;
        std::vector<Sprig> all; const bool boggy=s.mire(t.at(.5,.5)).share>.3;
        for (int j=0;j<kSide;++j) for (int i=0;i<kSide;++i) {
            const std::int64_t X=std::int64_t(t.x)*kSide+i, Y=std::int64_t(t.y)*kSide+j; const auto h=Meadow::mix(std::uint32_t(X),std::uint32_t(Y),std::uint32_t(t.face)+31u), g=Meadow::mix(h,77,5);
            const double u=(i+.5+(Meadow::part(h,0)-.5)*.55)/kSide, v=(j+.5+(Meadow::part(h,1)-.5)*.55)/kSide, x=u*N, y=v*N; const int a=std::min(int(x),N-1), b=std::min(int(y),N-1); const double p=x-a, q=y-b;
            const auto at=[&](int n, int m) { return high[(b+m+1)*W+a+n+1]; }; const auto& c=cover[(b+(q>.5)+1)*W+a+(p>.5)+1]; if ((c.grass<8 && c.trees<8) || c.lake>127) continue;
            const double ground=(at(0,0)*(1-p)+at(1,0)*p)*(1-q)+(at(0,1)*(1-p)+at(1,1)*p)*q; if (ground<sea+.03) continue;
            const planet::Vec d=t.at(u,v), P=d*(R+ground); const auto w=sure(c,planet::dot(P,F.across),planet::dot(P,F.along));
            // Beyond the border stand fewer and fewer, small ones; inside it hardly any place is bare.
            const double luck=Meadow::part(h,2); const auto chance=[&](double e) { return luck<.997*std::pow(smooth(-.60,.25,e),1.5) ? std::clamp(.5+.5*e,.02,1.) : 0.; };
            Sprig o; o.mat=float(chance(w[0])); o.wood=float(chance(w[1])); 
            const double peat=boggy ? [&] { const auto m=s.mire(t.at(u,v)); return m.share*(1-m.warm); }() : 0;      // peat moss closes over the whole bog
            if (peat>.3 && luck<peat*.97) o.wood=std::max(o.wood,.92f); if (o.mat<=0 && o.wood<=0) continue;
            const double step=t.side(R)/N; const planet::Vec X1=planet::normalize(t.at(u+.02,v)-t.at(u-.02,v)), Y1=planet::normalize(t.at(u,v+.02)-t.at(u,v-.02)), n=planet::normalize(d-X1*((at(1,0)-at(0,0))/step)-Y1*((at(0,1)-at(0,0))/step)), e=P-middle;
            o.at[0]=float(e.x); o.at[1]=float(e.y); o.at[2]=float(e.z); o.up[0]=float(n.x); o.up[1]=float(n.y); o.up[2]=float(n.z); o.turn=float(Meadow::part(g,0)*2*planet::kPi); o.dice=float((g>>8&65535)/65535.);
            o.size=float(cell/.0234*(.80+.50*Meadow::part(g,3))); { const double own=c.grass>=8 && peat<=.3 ? std::clamp(1.2-1.2*c.grass/std::max<double>(green->grass,1),0.,1.) : 0; double q=0; for (int k=0;k<3;++k) q=q*256+std::round(c.color[k]+(green->color[k]-c.color[k])*own); o.color=float(q); } all.push_back(o);
        }
        if (all.empty()) return;
        const double head[4]{middle.x,middle.y,middle.z,0}; out.resize(sizeof head+all.size()*sizeof(Sprig)); std::memcpy(out.data(),head,sizeof head); std::memcpy(out.data()+sizeof head,all.data(),all.size()*sizeof(Sprig));
    }
};

} // namespace genesis::world
