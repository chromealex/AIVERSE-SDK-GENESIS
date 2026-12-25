#pragma once
// Where the tufts of the grass layer stand on a tile: the worker's half of Grass.h. No renderer.
#include "../planet/Wood.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>

namespace genesis::world {

/// A tile of about nine metres on the Earth holds up to kTufts.
struct Tuft {
    float at[3], size;              // from the middle of the tile in the body's axes, metres
    float turn, rank, dry, color;   // radians; 0..1: the last to stay when tufts thin out with distance; dry 0..1, less 2 on wet ground, where sedge grows; color: 24 bits, square root of the linear reflectance
};
struct Meadow {
    static constexpr int kSide=24, kTufts=kSide*kSide;
    static constexpr double kWide=9;        // metres
    static constexpr double kFern=8*planet::kPi;       // added to the turn of a tuft that is a fern or a horsetail
    static constexpr double kBloom=12*planet::kPi;      // of a low flowering plant
    static constexpr double kReed=16*planet::kPi;       // of a reed or a cattail, which stand in the water too
    static constexpr double kCotton=20*planet::kPi;     // of cotton grass, over the peat of a cold bog
    static int level(double radius) { return std::clamp(int(std::lround(std::log2(radius*planet::kPi/2/kWide))),0,24); }

    static std::uint32_t mix(std::uint32_t a, std::uint32_t b, std::uint32_t c) { std::uint32_t h=a*0x9E3779B1u^b*0x85EBCA77u^c*0xC2B2AE3Du; h^=h>>15; h*=0x2C1B3C6Du; h^=h>>12; h*=0x297A2D39u; return h^h>>15; }
    static double part(std::uint32_t h, int k) { return double((h>>(k*8))&255)/255; }
    /// Smooth 0..1 over cells of the lattice.
    static double cloud(double x, double y, std::uint32_t seed) {
        const double fx=std::floor(x), fy=std::floor(y); double u=x-fx, v=y-fy; u=u*u*(3-2*u); v=v*v*(3-2*v); const auto c=[&](int i, int j) { return part(mix(std::uint32_t(std::int64_t(fx)+i),std::uint32_t(std::int64_t(fy)+j),seed),1); };
        return (c(0,0)*(1-u)+c(1,0)*u)*(1-v)+(c(0,1)*(1-u)+c(1,1)*u)*v;
    }
    /// Bytes for Layer::give(): the middle as three doubles, then tufts. The first `lawn` low ones come first; their number is the fourth double.
    static void grow(const planet::Surface& s, const planet::Tile& t, std::vector<std::uint8_t>& out) {
        constexpr int N=32, W=N+3; double high[W*W]; planet::Cover cover[W*W]; s.fill(t,N,high,cover);
        const double R=s.radius(), sea=s.sea(), parched=s.parched(); const bool ferns=s.ferns(); const planet::Wood* wood=s.wood(); const planet::Vec middle=t.at(.5,.5)*(R+high[(N/2+1)*W+N/2+1]);
        std::vector<Tuft> low, tall; const planet::Cover* green=cover; for (const auto& c:cover) if (c.lake<=127 && (green->lake>127 || c.grass>green->grass)) green=&c; const float reeds=green->lake>127 ? 60*65536+72*256+34 : green->color[0]*65536+green->color[1]*256+green->color[2]; double marshy=0; for (const auto& q:{std::array{.5,.5},std::array{0.,0.},std::array{1.,0.},std::array{0.,1.},std::array{1.,1.}}) marshy=std::max(marshy,s.mire(t.at(q[0],q[1])).share);
        for (int j=0;j<kSide;++j) for (int i=0;i<kSide;++i) {
            // Numbers of the lattice of the whole face, so neighbours know nothing of tiles.
            const std::int64_t X=std::int64_t(t.x)*kSide+i, Y=std::int64_t(t.y)*kSide+j; const std::uint32_t h=mix(std::uint32_t(X),std::uint32_t(Y),std::uint32_t(t.face)), g=mix(h,77,5);
            const double u=(i+.5+(part(h,0)-.5)*.95)/kSide, v=(j+.5+(part(h,1)-.5)*.95)/kSide, x=u*N, y=v*N; const int a=std::min(int(x),N-1), b=std::min(int(y),N-1); const double p=x-a, q=y-b;
            const auto at=[&](int n, int m) { return high[(b+m+1)*W+a+n+1]; }; const auto& c=cover[(b+(q>.5)+1)*W+a+(p>.5)+1];
            const double ground=(at(0,0)*(1-p)+at(1,0)*p)*(1-q)+(at(0,1)*(1-p)+at(1,1)*p)*q; if (ground<sea+.05 || c.snow>60) continue;
            if (marshy>.3 && c.deep>-1e8f) {        // beds of reeds along the water of a marsh and in it as deep as a knee; cotton grass on wet peat
                const auto mire=s.mire(t.at(u,v)); const double bed=cloud(X*.021,Y*.021,12)*.7+cloud(X*.09,Y*.09,13)*.3, near=std::clamp((c.deep+.26)*7,0.,1.)*std::clamp((.62-c.deep)*4,0.,1.), rich=.35+.65*mire.warm;
                const bool reed=mire.share>.45 && part(mix(h,17,9),0)<near*std::clamp((bed-.62+.16*rich)*7,0.,1.)*.8, cotton=!reed && c.lake<=127 && mire.share>.45 && mire.warm<.5 && part(mix(h,19,9),1)<std::clamp((.30+c.deep)*6,0.,1.)*std::clamp((cloud(X*.05,Y*.05,14)-.50)*4,0.,1.)*.55;
                if (reed || cotton) {
                    const planet::Vec d=t.at(u,v)*(R+ground)-middle; Tuft o; o.at[0]=float(d.x); o.at[1]=float(d.y); o.at[2]=float(d.z); o.turn=float(part(g,0)*2*planet::kPi+(reed ? kReed : kCotton)); o.rank=float((g>>8&65535)/65535.0);
                    o.dry=float((reed ? .18+.30*(1-mire.warm) : .25)+.25*part(g,3)); o.color=reeds; o.size=float(reed ? (1.5+1.1*part(g,1))*(.7+.5*rich) : .8+.5*part(g,1)); tall.push_back(o); continue;
                }
            }
            if (c.lake>127) continue;
            // Bare places between: animals walk there and the rain does not reach.
            const double open=wood && wood->glade>0 && c.trees>0 ? std::clamp((1.25-planet::faunaFar(t.at(u,v),R)/wood->glade)*3,0.,1.) : 0;       // light reaches the grass of a glade
            const double wide=cloud(X*.014,Y*.014,1), fine=cloud(X*.085,Y*.085,2), cover01=std::max(c.grass/255.0,.85*open), share=std::clamp(cover01*1.6-.1,0.,1.)*std::clamp((fine*.6+wide*.7-.18)*2.4,.42,1.);
            if (part(h,2)>=(ferns ? std::clamp(cover01*1.5-.28,0.,1.)*std::clamp((fine-.36+.45*std::clamp((cover01-.88)*9,0.,1.))*3.,0.,1.)*(cover01>.88 ? .84 : .62) : share)) continue;      // ferns are wide: fewer of them, close together in clumps
            const double r=c.color[0]*c.color[0], gr=std::max(1.0,double(c.color[1])*c.color[1]); Tuft o; const planet::Vec d=t.at(u,v)*(R+ground)-middle;
            o.at[0]=float(d.x); o.at[1]=float(d.y); o.at[2]=float(d.z); o.turn=float(part(g,0)*2*planet::kPi); o.rank=float((g>>8&65535)/65535.0); o.dry=float(std::clamp((r/gr-.5)*2.1+(part(g,3)-.5)*.35,0.,1.)*parched*(1-open));
            if (c.wet>150 && o.dry<.5f && part(mix(h,91,3),0)<(c.wet-150)/70.) o.dry-=2;
            o.color=float(int(c.color[0]*(1-.45*open))*65536+int(c.color[1])*256+int(c.color[2]*(1-.35*open)));
            const bool bush=part(h,3)<std::clamp((cloud(X*.037,Y*.037,3)-.47)*1.8,.02,.6); o.size=float((bush ? .5 : 1.0)+.8*part(g,1)*(.5+.5*share)); if (ferns) { o.turn+=float(kFern); o.dry=float(.02+.16*part(g,3)); o.size=float(.65+.75*part(g,1)*(.4+.6*fine));
                // A field grown over whole: tall and low patches, stands of horsetails, some fronds that have turned, flowers in drifts.
                if (cover01>.88) {
                    const double yellow=cloud(X*.034,Y*.034,8), stand=cloud(X*.046,Y*.046,6), drift=cloud(X*.055,Y*.055,9); o.size*=float(.62+1.0*cloud(X*.024,Y*.024,7)); o.dry+=float(std::clamp((yellow-.52)*1.5,0.,.42)*(.5+part(g,2)));
                    if (part(mix(h,53,7),0)<std::clamp((drift-.55)*2.8,.02,.62)) o.turn+=float(kBloom-kFern);
                    else if (stand>.60) while (int(o.turn*97)%4!=3) o.turn+=1/97.f; }
            }
            if (const double pressed=s.trodden(t.at(u,v)); pressed>0) o.size*=float(1-.7*pressed);
            (bush || ferns ? tall : low).push_back(o);
        }
        const double head[4]{middle.x,middle.y,middle.z,double(low.size())}; low.insert(low.end(),tall.begin(),tall.end()); out.resize(sizeof head+low.size()*sizeof(Tuft)); std::memcpy(out.data(),head,sizeof head); if (!low.empty()) std::memcpy(out.data()+sizeof head,low.data(),low.size()*sizeof(Tuft));
    }
};

} // namespace genesis::world
