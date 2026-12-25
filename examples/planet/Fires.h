#pragma once
// Volcanoes at work on land: which ones, where the melt stands and how it runs down. For the layer examples/world/Eruptions.h; no renderer here.
//
//   Fire         one volcano: its crater, its lake of lava, the vent its flow comes from, what it throws out
//   kEarthFires  those of the Earth, from sources (docs/volcanoes.md); its heights are measured, the flows on them are worked out
//   growFires    what a worker answers: the list of an invented planet (Vistas.h finds them), or the lava on the ground round one
//
// The flow follows DOWNFLOW, the way flows of Etna are forecast (Favalli and others, 2005): many ways straight downhill from the vent, each over ground
// whose heights are shaken by a few metres. Where many of them pass, lava lies; where nearly all do, it runs in an open channel. Cells 10 to 20 m wide; the
// shader breaks the edges finer. How far it has come is chosen, to look like flows of basalt some days old.
#include "Ground.h"
#include "Melt.h"
#include "Lake.h"
#include "Tile.h"
#include "Vistas.h"
#include <cstring>
#include <string_view>
#include <vector>

namespace genesis::planet {

/// Metres; east and north from the middle of the crater. A copy of it travels from the worker as it is.
struct Fire {
    double lat=0, lon=0;
    float level=0;                          // of the melt over the radius of the planet; kAsk: a little over the ground that is drawn there
    float lake=0, mouth=100;                // radius of the lake, 0: none; of the crater
    float fountain=0, beat=0;               // height of the melt that is thrown up; seconds from burst to burst, 0: without a pause
    float plume=0, ash=0, wide=20;          // height of what rises, share of ash in it, radius at its foot
    float east=0, north=0, spatter=0;       // the vent on the flank, and how high it spits
    float runs=0;                           // the way of the flow, 0: none
    std::uint32_t seed=1; std::uint32_t past=0;      // past: only with its card, as it was
    std::uint32_t square=0;                 // of an invented planet, Vistas::burns()
};
inline constexpr float kAsk=-1e9f;
struct EarthFire { std::string_view id; Fire fire; };
inline constexpr EarthFire kEarthFires[]{
    // Episodes of fountains since 23 December 2024, 58 by December 2026, 138 m high in episode 53. The heights of the crater are older than its fall of 2018.
    {"kilauea",{19.4048,-155.2900,kAsk,0,420,138,0,1500,.12f,15,0,0,0,900,11,0}},
    {"etna",{37.7466,14.9995,kAsk,0,90,95,7,1300,.75f,28,170,-60,12,3300,12,0}},
    {"stromboli",{38.7927,15.2122,kAsk,0,45,120,19,330,.45f,12,-60,60,9,900,13,0}},
    {"nyiragongo",{-1.5214,29.2496,kAsk,125,550,9,0,1100,.05f,34,0,0,0,0,14,0}},
    {"masaya",{11.9842,-86.1680,kAsk,12.5f,210,3,0,650,.03f,6,0,0,0,0,15,0}},
    {"erta-ale",{13.6033,40.6632,kAsk,30,75,5,0,260,.02f,7,0,0,0,0,17,1}},
};

/// What lies on the ground round a volcano, looked at from above: kSide x kSide points of four bytes, rows from south to north.
///   r  over 127: lava lies here   g  how far it has run, 255: `runs`   b  how much still runs here   a  light of what is hot near by
/// Under them as many again: r, g  which way it runs, east and north, 128: nowhere   b  height of the ground or of the sea over it, `low` + `rise` for each of 255
///   a  lava that runs into the sea here
struct FireMap {
    static constexpr int kSide=320; static constexpr std::size_t kBytes=kSide*kSide*8;
    float x=0, y=0, half=0, top=0;          // its middle, half its side; the highest ground of the crater's rim over the radius
    float low=0, rise=0, sea=-1e9f, spare=0;      // metres over the radius: the lowest ground of the map, a step of its heights, the sea
};
namespace fires {
inline constexpr int kLevel=30, kList=6, kMap=7, kNear=8, kPart=5, kMost=48; inline constexpr double kReach=1.2e5;
inline Tile list() { return {0,kLevel,0,kList}; }
inline Tile map(const Fire& f) { return {0,kLevel,int(f.square),kMap}; }
/// All that are within kReach of the part of the planet over which the eye is.
inline Tile near(Vec eye) { double a, b; const int m=1<<kPart, face=faceOf(normalize(eye),a,b); return {face,kLevel,std::clamp(int((a+1)*.5*m),0,m-1)*m+std::clamp(int((b+1)*.5*m),0,m-1),kNear}; }
/// The smallest tile that holds the ground of a flow of the Earth: its measured heights are brought before the worker looks at it.
inline FireMap frame(const Fire& f, double way) { const double half=f.runs>0 ? f.runs*.55+60 : f.mouth*1.6; FireMap m; m.half=float(half); const double k=f.runs>0 ? half-90 : 0; m.x=float(f.east+k*std::cos(way)); m.y=float(f.north+k*std::sin(way)); return m; }
struct Seat { Vec up, east, north; };
inline Seat seat(const Fire& f) { const Vec u=direction(f.lat,f.lon), e=normalize(std::fabs(u.y)>.9999 ? Vec{0,0,1} : cross({0,1,0},u)); return {u,e,cross(u,e)}; }
/// What one stands on at `d` over the ground there: the skin of the lake with its folds where the melt covers it. `level`: of the melt, metres over the radius R.
inline double skin(const Fire& f, Vec d, double R, double level, double ground) {
    if (!(f.lake>0) || !(ground<level)) return ground;
    const Seat s=seat(f); if (dot(d,s.up)<.9) return ground; const double x=dot(d,s.east)*R, y=dot(d,s.north)*R;
    return x*x+y*y<3.*f.lake*f.lake && shoreOfLake(x,y,f.lake,false)>0 ? level+.17 : ground;
}
inline Tile holds(const Fire& f, double R) {
    const Seat s=seat(f); double a, b; const int face=faceOf(s.up,a,b); const double reach=std::max(f.runs*.6f,f.mouth*1.7f); int level=0;
    for (int l=1;l<14;++l) { const int m=1<<l; const Tile t{face,l,std::clamp(int((a+1)*.5*m),0,m-1),std::clamp(int((b+1)*.5*m),0,m-1)}; if (t.side(R)<reach) break; level=l; }
    const int m=1<<level; return {face,level,std::clamp(int((a+1)*.5*m),0,m-1),std::clamp(int((b+1)*.5*m),0,m-1)};
}
inline std::uint32_t dice(std::uint32_t& s) { s=s*1664525u+1013904223u; return s>>16; }

/// The lava on the ground of one: `out` gets the head and the points.
inline void pour(const Surface& ground, Fire f, std::vector<std::uint8_t>& out) {
    constexpr int S=FireMap::kSide, N=S*S; const Seat s=seat(f); const double R=ground.radius();
    const auto at=[&](double x, double y) { return normalize(s.up+s.east*(x/R)+s.north*(y/R)); };
    // Downhill from the vent, over the first third of the way.
    double way=0; if (f.runs>0) { double low=1e30; for (int k=0;k<48;++k) { const double a=k*kPi/24, h=ground.height(at(f.east+std::cos(a)*f.runs*.35,f.north+std::sin(a)*f.runs*.35),20)+.6*ground.height(at(f.east+std::cos(a)*f.runs*.12,f.north+std::sin(a)*f.runs*.12),20); if (h<low) { low=h; way=a; } } }
    FireMap m=frame(f,way); const double cell=2*m.half/S; m.top=-1e9f; for (int k=0;k<24;++k) { const double a=k*kPi/12; m.top=std::max(m.top,float(ground.height(at(std::cos(a)*f.mouth,std::sin(a)*f.mouth),10))); }
    std::vector<float> h(N), lies(N,0.f), core(N,0.f), far(N,0.f), weight(N,0.f), hot(N,0.f), wx(N,0.f), wy(N,0.f);
    if (f.runs>0) {
        for (int j=0;j<S;++j) for (int i=0;i<S;i+=8) { std::array<Vec,8> d; std::array<double,8> q; for (int k=0;k<8;++k) d[std::size_t(k)]=at(m.x-m.half+(i+k+.5)*cell,m.y-m.half+(j+.5)*cell); ground.heights(d,cell,q); for (int k=0;k<8;++k) h[std::size_t(j*S+i+k)]=float(q[std::size_t(k)]); }
        const int vent=std::clamp(int((f.north-m.y+m.half)/cell),2,S-3)*S+std::clamp(int((f.east-m.x+m.half)/cell),2,S-3);
        static constexpr int dx[8]{1,-1,0,0,1,1,-1,-1}, dy[8]{0,0,1,-1,1,-1,1,-1}; constexpr int kWays=700; std::vector<int> been(N,-1); std::vector<float> passes(N,0.f); std::uint32_t r=f.seed*2654435761u+3;
        for (int w=0;w<kWays;++w) {
            const float reach=f.runs*(w ? .35f+.65f*std::sqrt(float(dice(r))/65535.f) : 1.f), shake=w ? float(cell)*(.10f+.55f*float(w)/kWays) : 0; int c=vent; float gone=0; const float turn=float(dice(r))/65535.f*6.2832f, lx=std::cos(turn)*float(cell)*.05f, ly=std::sin(turn)*float(cell)*.05f;      // on level ground each goes its own way
                const std::uint32_t own=f.seed+std::uint32_t(w)*977u;
            while (gone<reach) {
                const int x=c%S, y=c/S; if (x<2 || y<2 || x>S-3 || y>S-3) break; been[std::size_t(c)]=w; passes[std::size_t(c)]+=1; far[std::size_t(c)]+=gone/f.runs; weight[std::size_t(c)]+=1; if (!w) core[std::size_t(c)]=1;
                int to=-1; float best=-1e30f; for (int n=0;n<8;++n) { const int q=c+dy[n]*S+dx[n]; if (been[std::size_t(q)]==w) continue; std::uint32_t z=own^std::uint32_t(q)*0x9E3779B1u; z^=z>>15; z*=0x85EBCA77u; z^=z>>13; const float drop=(h[std::size_t(c)]-h[std::size_t(q)]+shake*(float(z&0xffff)/32768.f-1.f)+lx*float(dx[n])+ly*float(dy[n]))/(n<4 ? 1.f : 1.41421f); if (drop>best) { best=drop; to=q; } }
                if (to<0 || h[std::size_t(to)]>h[std::size_t(c)]+shake+std::max(float(cell)*.12f,3.f)) break; const float l=std::hypot(float(to%S-x),float(to/S-y)); wx[std::size_t(c)]+=float(to%S-x)/l; wy[std::size_t(c)]+=float(to/S-y)/l; gone+=float(cell)*(std::abs(to-c)==1 || std::abs(to-c)==S ? 1.f : 1.41421f); c=to;
            }
        }
        for (int k=0;k<N;++k) { const auto i=std::size_t(k); const float part=passes[i]/kWays; lies[i]=std::min(1.f,part*60); core[i]=std::max(std::min(1.f,1.5f*std::sqrt(part)),core[i]*.8f); }
        for (int j=-1;j<2;++j) for (int i=-1;i<2;++i) lies[std::size_t(vent+j*S+i)]=1;      // a pool round the vent
    }
    const auto blur=[&](std::vector<float>& v, int r, int times) { std::vector<float> o(N); for (int t=0;t<times;++t) for (int pass=0;pass<2;++pass) { const int step=pass ? S : 1; for (int b=0;b<S;++b) { const int from=pass ? b : b*S; float sum=0; const auto get=[&](int i) { return v[std::size_t(from+std::clamp(i,0,S-1)*step)]; }; for (int i=-r;i<=r;++i) sum+=get(i); for (int i=0;i<S;++i) { o[std::size_t(from+i*step)]=sum/float(2*r+1); sum+=get(i+r+1)-get(i-r); } } v.swap(o); } };
    const auto byte=[](float v) { return std::uint8_t(std::clamp(v,0.f,1.f)*255+.5f); };
    blur(lies,1,3); blur(core,1,1); blur(far,3,2); blur(weight,3,2); for (int k=0;k<N;++k) { const auto i=std::size_t(k); const float g=weight[i]>2e-3f ? far[i]/weight[i] : 1; far[i]=g; lies[i]*=1.9f; core[i]=std::min(1.f,core[i]*2.3f); hot[i]=lies[i]>.3f ? core[i]*core[i]*std::exp(-2.2f*g) : 0; } blur(hot,2,2); blur(wx,3,2); blur(wy,3,2);
    // The heights the fumes start from, and where lava and sea meet: ground of the lava within some metres of the level of the sea.
    std::vector<float> meets(N,0.f); m.sea=float(std::max(ground.sea(),-1e9)); if (f.runs>0) {
        float low=1e30f, high=-1e30f; for (int k=0;k<N;++k) { const auto i=std::size_t(k); if (lies[i]>.5f) meets[i]=std::max(0.f,1-std::fabs(h[i]-m.sea)/6); h[i]=std::max(h[i],m.sea); low=std::min(low,h[i]); high=std::max(high,h[i]); }
        m.low=low; m.rise=std::max(high-low,1.f)/255; blur(meets,2,2); }
    out.resize(sizeof(Fire)+sizeof(FireMap)+FireMap::kBytes); std::memcpy(out.data(),&f,sizeof f); std::memcpy(out.data()+sizeof f,&m,sizeof m); std::uint8_t* p=out.data()+sizeof f+sizeof m;
    for (int k=0;k<N;++k,p+=4) { const auto i=std::size_t(k); p[0]=byte(lies[i]); p[1]=byte(far[i]); p[2]=byte(core[i]); p[3]=byte(std::sqrt(hot[i])); }
    for (int k=0;k<N;++k,p+=4) { const auto i=std::size_t(k); const float l=std::max(std::hypot(wx[i],wy[i]),1e-3f); p[0]=byte(.5f+.5f*wx[i]/l); p[1]=byte(.5f+.5f*wy[i]/l); p[2]=f.runs>0 ? byte((h[i]-m.low)/(m.rise*255)) : 0; p[3]=byte(meets[i]*3); }
}
/// One of an invented planet as the layer takes it.
/// ashy: of a planet with rivers of melt: twice the smoke and nearly all of it ash, so it charges itself and lightning plays in it (Eruptions.h).
inline Fire of(const Vista& v, std::uint32_t square, bool ashy=false) {
    Fire f; f.square=square; f.lat=latitude(v.at); f.lon=longitude(v.at); const auto& c=v.fire; const Seat s=seat(f); const Vec to=v.ahead*c.x+v.aside*c.y;
    f.level=float(v.base+c.melt); f.lake=float(c.lake); f.mouth=float(c.mouth); f.east=float(dot(to,s.east)); f.north=float(dot(to,s.north)); f.seed=v.seed; std::uint32_t r=v.seed; const auto roll=[&] { return dice(r)/65535.f; };
    f.fountain=float(c.mouth)*(.16f+.30f*roll()); f.plume=900+1500*roll(); f.ash=.15f+.55f*roll()*roll(); f.wide=float(c.lake)*.45f; f.spatter=12+22*roll(); f.runs=float(v.wide)*(.24f+.14f*roll()); if (ashy) { f.plume*=2; f.ash=.84f+.14f*f.ash; } return f;
}
} // namespace fires

/// Of the layer "eruptions". fires::list(), fires::near(): an array of Fire; fires::map(f): the lava of one; on the Earth the tile fires::holds() of a volcano. Else nothing.
inline void growFires(const Surface& ground, const Tile& t, std::vector<std::uint8_t>& out) {
    if (const Vistas* v=vistasOf(&ground)) {
        if (t.level!=fires::kLevel) return; std::vector<Vistas::Burning> all; const bool ashy=meltOf(&ground)!=nullptr;
        if (t.y==fires::kMap) { if (const auto* one=v->burns(std::uint32_t(t.x))) fires::pour(ground,fires::of(*one,std::uint32_t(t.x),ashy),out); return; }
        if (t.y==fires::kList) all=v->fires(fires::kMost); else if (t.y==fires::kNear) { constexpr int m=1<<fires::kPart; const Tile part{t.face,fires::kPart,t.x/m,t.x%m}; const Vec mid=part.at(.5,.5); all=v->firesNear(mid,length(part.at(0,0)-mid)*1.12*ground.radius()+fires::kReach); }
        for (const auto& one:all) { const Fire f=fires::of(*one.place,one.square,ashy); const auto* p=reinterpret_cast<const std::uint8_t*>(&f); out.insert(out.end(),p,p+sizeof f); }
        return;
    }
    const Surface* base=&ground; while (base->under()) base=base->under();
    if (const auto* g=dynamic_cast<const Ground*>(base); g && g->planet().earth && t.level<fires::kLevel) for (const auto& e:kEarthFires) if (fires::holds(e.fire,ground.radius())==t) { fires::pour(ground,e.fire,out); return; }
}

} // namespace genesis::planet
