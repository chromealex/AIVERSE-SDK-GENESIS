#pragma once
// What the water of the Earth looks like, measured: a year of Sentinel-2 as one picture (tools/silt/pack.py, docs/sea.md).
//
//   Murk murk; murk.open(bytes);
//   murk.at(lat,lon)          // how thick the sea stands: 0 clear .. 1 the mouth of a great river
//   murk.look(lat,lon)        // its colour too, and what makes it: silt, algae, peat; how far a diver sees
//
// The map of coasts knows rivers and creeks (Shore.h) but calls the channel of a port and the head of a muddy gulf open sea.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <span>
#include <vector>

namespace genesis::planet {

struct WaterLook {
    bool known=false;                    // measured here or close by; else the rest means nothing
    std::array<float,3> color{};         // linear reflectance of deep water, red, green, blue
    float thick=0;                       // 0 clear .. 1 the mouth of a great river
    float silt=0, algae=0, peat=0;       // what makes it so; together `thick`
    /// Metres until a diver sees nothing any more: tens in clear water, less than one in thick silt.
    double sight() const { return 45*std::pow(.7/45,double(thick)); }

    /// What is in water of such a colour. Clear water sends back next to no red light, silt a tenth. Algae and peat take the blue. Pale sand under a few metres
    /// of clear water is as bright as silt, but has far less red than green.
    static WaterLook of(std::array<float,3> c) {
        const auto rise=[](float a, float b, float x) { const float t=std::clamp((x-a)/(b-a),0.f,1.f); return t*t*(3-2*t); };
        const float r=c[0], g=std::max(c[1],1e-4f), b=std::max(c[2],1e-4f); WaterLook o; o.known=true; o.color=c;
        const float bed=rise(.05f,.08f,g)*(1-rise(.34f+.12f*rise(.09f,.14f,g),.42f+.14f*rise(.09f,.14f,g),r/g));
        const float mud=rise(.012f,.055f,r)*rise(.65f,1.15f,r/b)*(1-bed), other=(1-rise(.85f,1.35f,b/g))*(.40f+.35f*rise(.01f,.05f,g))*(1-bed), brown=rise(.60f,.95f,r/g);
        o.thick=std::max(mud,other); o.silt=mud; const float rest=o.thick-mud; o.algae=rest*(1-brown); o.peat=rest*brown; return o;
    }
};

class Murk {
public:
    static constexpr int kTints=10;      // cells a degree
    /// The file: for each of 360 x 180 square degrees, from the south and from 180 W, the number of its block, two bytes, 0: no water known. Then the blocks:
    /// 10 x 10 colours from the south-west, two bytes each, 5, 6 and 5 bits for twice the root of red, green and blue, 0: not known. False: not such a
    /// file, everything stays clear.
    bool open(std::span<const std::uint8_t> file) {
        constexpr std::size_t head=360*180*2; squares_.clear(); blocks_.clear();
        if (file.size()<head || (file.size()-head)%kBlock) return false;
        std::vector<std::uint16_t> s(360*180); const std::size_t n=(file.size()-head)/kBlock;
        for (std::size_t i=0;i<s.size();++i) if (s[i]=std::uint16_t(file[i*2]|file[i*2+1]<<8); s[i]>n) return false;
        squares_=std::move(s); blocks_.assign(file.begin()+head,file.end()); return true;
    }
    bool empty() const { return blocks_.empty(); }
    double at(double lat, double lon) const { return look(lat,lon).thick; }
    WaterLook look(double lat, double lon) const {
        if (empty()) return {};
        const double y=(lat+90)*kTints-.5, x=(lon+180)*kTints-.5, j=std::floor(y), i=std::floor(x), v=y-j, u=x-i; double sum=0; std::array<double,3> c{};
        for (int k=0;k<4;++k) if (const int t=tint(int(j)+(k>>1),int(i)+(k&1)); t) {
            const double w=(k&1 ? u : 1-u)*(k&2 ? v : 1-v)+1e-6, q[3]={(t>>11)/62.,(t>>5&63)/126.,(t&31)/62.}; sum+=w; for (std::size_t m=0;m<3;++m) c[m]+=q[m]*w; }
        if (sum<=0) return {};
        std::array<float,3> o; for (std::size_t m=0;m<3;++m) o[m]=float(c[m]/sum*(c[m]/sum)); return WaterLook::of(o);
    }

private:
    static constexpr std::size_t kBlock=kTints*kTints*2;
    int tint(int j, int i) const {
        constexpr int H=180*kTints, W=360*kTints; j=std::clamp(j,0,H-1); i=(i%W+W)%W; const int s=squares_[std::size_t(j/kTints*360+i/kTints)]; if (!s) return 0;
        const auto* p=&blocks_[std::size_t(s-1)*kBlock+std::size_t(j%kTints*kTints+i%kTints)*2]; return p[0]|p[1]<<8;
    }
    std::vector<std::uint16_t> squares_;
    std::vector<std::uint8_t> blocks_;
};
} // namespace genesis::planet
