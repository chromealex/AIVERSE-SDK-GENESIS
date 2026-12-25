#pragma once
// Forests that a blast laid down: where the trunks lie and which way, for the layer Fallen (examples/world/Fallen.h). docs/land-places.md.
// Mount St. Helens, 18 May 1980, and the Tunguska, 30 June 1908: tops away from the blast. On Spirit Lake trunks have floated ever since; where the
// raft lies is read off the picture of 9 September 2022. Single trunks, their number and size are drawn: nobody has counted them. No renderer.
#include "Patches.h"
#include <cstring>

namespace genesis::planet {

/// Metres from the middle of its tile in the body's axes: the thick end, its radius there, the thin end; more: 0..1 its own number, and how much moss.
struct Log { float foot[3], radius, top[3], more; };

namespace felled {
inline constexpr int kLogs=512;
inline constexpr double kWide=80;      // metres of a tile
struct Place { const char* id; double lat, lon, reach; };
inline constexpr Place kHelens{"helens",46.1995,-122.1880,27000}, kTunguska{"tunguska",60.8860,101.8940,40000};
inline constexpr double kLakeLat=46.2730, kLakeLon=-122.1350, kNorth=6371000*kPi/180;
inline constexpr Corner kRaftEast[]{{128,1792},{811,1963},{555,1365},{341,939},{0,555},{-384,85},{-939,-68},{-725,213},{-427,640},{-213,1067}};
inline constexpr Corner kRaftWest[]{{-1835,1067},{-1579,939},{-1493,486},{-1707,427},{-1835,-213},{-1707,-683},{-1920,-1067},{-1877,-1493},{-2347,-1152},{-2176,-725},{-2133,384}};

inline int level(double radius) { return std::clamp(int(std::lround(std::log2(radius*kPi/2/kWide))),0,24); }
inline std::uint32_t mix(std::uint32_t a, std::uint32_t b, std::uint32_t c) { std::uint32_t h=a*0x9E3779B1u^b*0x85EBCA77u^c*0xC2B2AE3Du; h^=h>>15; h*=0x2C1B3C6Du; h^=h>>12; h*=0x297A2D39u; return h^h>>15; }
inline double part(std::uint32_t h, std::uint32_t k) { return double(mix(h,k,71)>>8)/16777216; }
inline double ramp(double a, double b, double v) { const double t=std::clamp((v-a)/(b-a),0.,1.); return t*t*(3-2*t); }
/// Metres east and north of a place.
inline Corner flat(Vec d, double lat, double lon) { double o=longitude(d)-lon; o-=360*std::round(o/360); return {o*kNorth*std::cos(lat*kPi/180),(latitude(d)-lat)*kNorth}; }

/// How far the forest of the Tunguska lay, metres from the middle, by the bearing in degrees. The body came from the bearing 115; its two wings reach farthest.
/// The form is a sketch after the maps of the fall (Longo et al. 2005), its area is the measured 2150 square kilometres.
inline double tunguska(double bearing) {
    const double p=std::fabs(std::remainder(bearing-115,360.)); double s=0; for (const double w:{-1.,1.}) { const double e=(p-74*w)/34; s+=std::exp(-e*e); }
    return 17600+21600*std::min(s,1.)-5200*std::exp(-p*p/500)+3000*ramp(120,180,p);
}
/// Share of the trunks that lie at a place, and the bearing of their tops in degrees.
struct Lie { double share=0, bearing=0, moss=0; bool afloat=false; };
inline Lie at(Vec d) {
    Lie o;
    if (length(d-direction(kHelens.lat,kHelens.lon))*6371000<kHelens.reach) {
        const Corner w=flat(d,kLakeLat,kLakeLon); if (std::fabs(w.x)<3500 && std::fabs(w.y)<3500) for (const auto ring:{std::span<const Corner>(kRaftEast),std::span<const Corner>(kRaftWest)}) if (const double b=beyond(ring,w.x,w.y); b<30) { o.afloat=true; o.share=ramp(30,-40,b); return o; }
        const Corner p=flat(d,kHelens.lat,kHelens.lon); const double r=std::hypot(p.x,p.y), bearing=std::atan2(p.x,p.y)*180/kPi, off=std::fabs(std::remainder(bearing-8,360.)), far=23500-9000*ramp(20,95,off);      // north-west to east; nearer than some eight kilometres the blast took the trunks away
        o.share=ramp(6500,9500,r)*ramp(far,far*.86,r)*ramp(100,80,off); o.bearing=bearing; o.moss=.12;
    } else if (length(d-direction(kTunguska.lat,kTunguska.lon))*6371000<kTunguska.reach) {
        const Corner p=flat(d,kTunguska.lat,kTunguska.lon); const double r=std::hypot(p.x,p.y), bearing=std::atan2(p.x,p.y)*180/kPi, far=tunguska(bearing); o.share=.5*ramp(far,far*.9,r)*ramp(900,3500,r); o.bearing=bearing; o.moss=.75;
    }
    return o;
}
inline bool near(Vec d) { for (const auto& p:{kHelens,kTunguska}) if (length(d-direction(p.lat,p.lon))*6371000<p.reach) return true; return false; }

/// Bytes for Layer::give(): the middle of the tile as three doubles, their number as the fourth, then the trunks, the thickest first.
inline void grow(const Surface& s, const Tile& t, std::vector<std::uint8_t>& out) {
    const double R=s.radius(); const Vec mid=normalize(t.at(.5,.5)); std::vector<Log> logs; Vec middle=mid*R;
    if (std::fabs(R-6371000)<30000 && near(mid)) {
        constexpr int N=16, W=N+3; double high[W*W]; Cover cover[W*W]; s.fill(t,N,high,cover); middle=mid*(R+high[(N/2+1)*W+N/2+1]);
        const auto ground=[&](double u, double v) { const double x=std::clamp(u*N+1,0.,double(N+2)-1e-6), y=std::clamp(v*N+1,0.,double(N+2)-1e-6); const int i=int(x), j=int(y); const double p=x-i, q=y-j; const auto h=[&](int a, int b) { return high[(j+b)*W+i+a]; }; return (h(0,0)*(1-p)+h(1,0)*p)*(1-q)+(h(0,1)*(1-p)+h(1,1)*p)*q; };
        const Lie all=at(mid); const int many=(all.afloat ? kLogs : all.moss>.5 ? 90 : 160); const double side=t.side(R); const Vec ex=normalize(t.at(1,.5)-t.at(0,.5)), ey=normalize(t.at(.5,1)-t.at(.5,0)), east=normalize(cross({0,1,0},mid)), north=cross(mid,east);
        for (int k=0;k<many;++k) {
            const std::uint32_t h=mix(std::uint32_t(t.x)*4u+std::uint32_t(t.face),std::uint32_t(t.y),std::uint32_t(k)); const double u=part(h,1), v=part(h,2); const Vec d=normalize(t.at(u,v)); const Lie lie=at(d); const auto& c=cover[(int(v*N+.5)+1)*W+int(u*N+.5)+1];
            // On open water nothing lies, and a road or a field of snow has been cleared.
            const bool lake=!lie.afloat && c.color[2]>=c.color[0]+6 && int(c.color[0])+c.color[1]+c.color[2]<150; if (lake || part(h,3)>=lie.share) continue;
            const double big=part(h,4), l=(lie.afloat ? 6 : 7)+19*big*big*(lie.moss>.5 ? .7 : 1), r=(.13+.30*part(h,5))*std::sqrt(l/16)*(lie.moss>.5 ? .8 : 1);
            const double way=(lie.afloat ? 360*part(h,6)*(part(h,7)<.6 ? .12 : 1)+40 : lie.bearing+(part(h,6)+part(h,7)-1)*22)*kPi/180; const Vec to=east*std::sin(way)+north*std::cos(way);
            const double du=dot(to,ex)*l/side, dv=dot(to,ey)*l/side, sink=lie.afloat ? -.15 : .55*(1-lie.moss*.7); double a=ground(u,v)+r*sink, b=ground(u+du,v+dv)+r*.5*sink; const double m=ground(u+du*.5,v+dv*.5)+r*.3-(a+b)*.5; if (m>0) { a+=m; b+=m; }      // it lies on a hump, not in it
            if (std::fabs(b-a)>l*.9) continue;
            const Vec foot=d*(R+a)-middle, end=normalize(d*R+to*l)*(R+b)-middle; const float own=float(int(part(h,8)*200))+float(lie.moss*.99); logs.push_back({{float(foot.x),float(foot.y),float(foot.z)},float(r),{float(end.x),float(end.y),float(end.z)},own});
        }
        std::sort(logs.begin(),logs.end(),[](const Log& a, const Log& b) { return a.radius>b.radius; });
    }
    const double head[4]{middle.x,middle.y,middle.z,double(logs.size())}; out.resize(sizeof head+logs.size()*sizeof(Log)); std::memcpy(out.data(),head,sizeof head); if (!logs.empty()) std::memcpy(out.data()+sizeof head,logs.data(),logs.size()*sizeof(Log));
}
} // namespace felled
} // namespace genesis::planet
