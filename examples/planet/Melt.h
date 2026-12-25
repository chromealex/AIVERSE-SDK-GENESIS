// A planet whose rivers are molten rock: a Surface over the ground of a dry invented planet. Asked for by the word `melt` among
// the places of a planet (Look::vistas); the volcanoes of Vistas.h stand on top of it.
//
//   level    one smooth field over the whole planet, cut into terraces: whatever is molten lies at this level, so every river that comes to the edge
//            of a terrace falls over it, and the edge itself goes on as a black scarp through the land on both sides
//   rivers   lines where a noise is zero, three nets of them: seas of melt that are seen from orbit, rivers, brooks. A line has no end and no spring;
//            the melt runs along it to where the smooth field is lower. Where the noise is flat a river widens into a lake by itself
//   sea      where the star itself melts the rock, or the planet has not yet set after its birth (Look::meltSea): flat, its shore a circle round the point
//            under the star, torn by noise; the terraces come down to it. Everywhere: with rafts of crust as large as countries. Rivers of such a planet
//            run only near the sea, unless its inside is hot as well
//   land     walls over the melt, plains of set lava, jagged ridges away from the rivers
//
// The ground under the melt is the skin of the melt: what is drawn there glows (examples/world/Melts.h), told by growMelt(). Drawn, not derived: no
// heat of a real body keeps rivers of rock open over a whole planet. Metres and doubles, worked out from the direction alone. No renderer here.
#pragma once

#include "Ground.h"
#include "Rivers.h"
#include <cstring>
#include <vector>

namespace genesis::planet {

/// Rock made level for a building: where, how far from its middle, metres.
struct LevelRock { double lat=0, lon=0, reach=0; };
class Melt final : public Surface, private Waves {
public:
    struct Spot { double level=0, shore=-1e9, wide=0, fall=0, height=0; };      // metres: of the melt over the radius; into the melt from its edge, below 0 on land; half the river; 0..1; of the ground
    static constexpr double kRivers=2000;                                       // mW/m2 from the inside that keep rivers open far from a sea (examples/site/forge/lava.js)
    static constexpr double kStep=64;                                           // from terrace to terrace, m
    Melt(std::unique_ptr<Surface> land, const Look& l, const LevelRock& y={}) : land_(std::move(land)), R_(land_->radius()), seed_(std::uint32_t(l.seed^(l.seed>>32))%60000u), sea_(l.meltSea), rivers_(l.heat>=kRivers) { if (y.reach>0) { const Vec d=direction(y.lat,y.lon); deck_=at(d,1).level+13; yard_=y.reach; yardAt_=d; } }
    static bool suits(const Look& l) { return !l.sea && !l.earth && !l.measuredRelief && l.vistas.find("melt")!=std::string::npos; }

    const Surface* under() const override { return land_.get(); }
    double radius() const override { return R_; }
    double warmth(Vec d) const override { return land_->warmth(d); }
    double sea() const override { return land_->sea(); }
    double height(Vec d, double step) const override { return at(d,step).height; }
    void heights(const std::array<Vec,8>& d, double step, std::array<double,8>& h) const override { for (std::size_t i=0;i<8;++i) h[i]=at(d[i],step).height; }
    void fill(const Tile& tile, int n, double* height, Cover* cover) const override {
        const double step=tile.side(R_)/n; const int w=n+3; std::vector<Spot> all(std::size_t(w*w));
        for (int j=0;j<w;++j) for (int i=0;i<w;++i) height[j*w+i]=(all[std::size_t(j*w+i)]=at(tile.at(double(i-1)/n,double(j-1)/n),step)).height;
        if (!cover) return; std::fill_n(cover,w*w,Cover{});
        for (int j=0;j<w;++j) for (int i=0;i<w;++i) {
            const int a=std::clamp(i,1,w-2), b=std::clamp(j,1,w-2); const double* q=height+b*w+a;
            paint(all[std::size_t(j*w+i)],tile.at(double(i-1)/n,double(j-1)/n),std::hypot((q[1]-q[-1])/(2*step),(q[w]-q[-w])/(2*step)),step,cover[j*w+i]); }
    }
    /// Noise in space, about -1..1, waves of `l` metres.
    double wave(Vec p, double l, std::uint32_t s) const {
        const double x=p.x/l+s*.731, y=p.y/l+s*.297, z=p.z/l-s*.519, fx=std::floor(x), fy=std::floor(y), fz=std::floor(z), u=x-fx, v=y-fy, w=z-fz; const int i=int(fx), j=int(fy), k=int(fz); s+=seed_;
        const auto fade=[](double t) { return t*t*t*(t*(t*6-15)+10); }; const double a=fade(u), b=fade(v), c=fade(w);
        const auto one=[&](int o, int q, int r) { const std::uint32_t h=hash(i+o,j+q,s+std::uint32_t(k+r)*0x9E3779B1u); return ((h&1023u)/511.5-1)*(u-o)+(((h>>10)&1023u)/511.5-1)*(v-q)+(((h>>20)&1023u)/511.5-1)*(w-r); };
        const auto flat=[&](int r) { return mix(mix(one(0,0,r),one(1,0,r),a),mix(one(0,1,r),one(1,1,r),a),b); };
        return mix(flat(0),flat(1),c)*1.35;
    }
    /// The field that says which way is down, before the terraces.
    double slope(Vec p) const { return 900*wave(p,170000,1)+430*wave(p,56000,2)+150*wave(p,17000,3); }
    /// Which way the melt runs at a place, not of one length, 0: nowhere.
    Vec way(Vec d) const {
        const Vec p=d*R_, e=normalize(std::fabs(d.y)>.9 ? cross({1,0,0},d) : cross({0,1,0},d)), n=cross(d,e); double best=-1e30; int net=0; for (int k=0;k<3;++k) if (const double s=shoreOf(p,k,e,n).x; s>best) { best=s; net=k; }
        const bool open=seaShore(p,d)>0; if (open) net=0;      // the stream of a sea is one everywhere
        const double z=line(p,net), x=line(p+e*40,net)-z, y=line(p+n*40,net)-z; const Vec t=e*(-y)+n*x; const double l=length(t); if (l<=0) return {};
        const Vec u=t*(1/l); if (open) return u; return slope(p+u*400)<slope(p-u*400) ? u : u*-1.;
    }
    /// Has it a sea of melt.
    bool flooded() const { return sea_<=1; }
    /// Metres into the sea of melt from its shore, below 0 on land; a planet without one is all far inland.
    double seaShore(Vec p, Vec d) const {
        if (sea_>1) return -1e9; if (sea_<=-1) return (.27+wave(p,1100000,101)+.45*wave(p,310000,102)+.2*wave(p,90000,103))*110000;
        return (std::acos(std::clamp(sea_,-1.,1.))-std::acos(std::clamp(d.x,-1.,1.)))*R_+90000*wave(p,520000,101)+38000*wave(p,150000,102)+15000*wave(p,47000,103)+6000*wave(p,14000,104);
    }
    Spot at(Vec direction, double step) const {
        const Vec d=normalize(direction), p=d*R_; const Vec e=normalize(std::fabs(d.y)>.9 ? cross({1,0,0},d) : cross({0,1,0},d)), n=cross(d,e); Spot s;
        const auto fine=[&](double l, std::uint32_t i) { const double on=seen(l,step); return on>0 ? on*wave(p,l,i) : 0.; };
        // The terraces. Their edges are as torn as rock is; between them the level sinks a little.
        const double coast=seaShore(p,d), calm=coast>-1e8 ? ramp(-45000,-1500,coast) : 0;      // 1: at the level of the sea
        const double torn=(7*fine(420,11)+3.2*fine(130,12)+1.3*fine(37,13))*(1-calm), b=(mix(slope(p)+(coast>-1e8 ? 900 : 0),kStep*.5,calm)+torn)/kStep, k=std::floor(b), f=b-k, edge=std::clamp(std::max(.030,step*.0012),0.,1.); s.fall=ramp(1-edge*1.25,1-edge*.8,f)*ramp(0,.02,1-f)*ramp(200,60,step); const double rise=ramp(1-edge,1,f);
        s.level=kStep*(k+.16*f+.84*rise);
        // The nets of rivers.
        s.shore=-1e9; for (int i=0;i<3;++i) { const Vec q=shoreOf(p,i,e,n); if (q.x>s.shore) { s.shore=q.x; s.wide=q.y; } }
        if (!rivers_ && coast>-1e8) s.shore-=60*ramp(-120000,-260000,coast)*(1+s.wide);
        if (coast>s.shore) { s.shore=coast; s.wide=1e6; }
        s.shore+=(6.5*fine(75,21)+2.6*fine(21,22)+.9*fine(6.5,23)+.35*fine(2.1,24))*std::min(1.,.25+s.wide/60);
        const double away=std::max(-s.shore,0.);
        // Rock: walls that stand over the melt in two ledges, blocks at their foot, plains of set lava behind them, and ridges like broken glass.
        const double tall=mix(9,58,ramp(-.35,.55,wave(p,2600,31)))*mix(.55,1.25,std::min(1.,s.wide/120)), w1=10+tall*.35, crag=crags(p,step);
        const double wall=tall*(.42*ramp(1.5,w1*.55,away)+.58*ramp(w1*.8,w1*2.1,away+6*fine(48,32)))+std::min(away*.16,1.6);
        const double plain=2.6*fine(160,33)+1.1*fine(34,34)+.45*fine(9,35)+.18*fine(2.4,36), ridge=1-std::fabs(wave(p,5200,37)+.32*fine(1500,38)), high=ramp(-.22,.50,wave(p,38000,39))*ramp(40,3600,away)*(sea_<=-1 ? .12 : 1.);
        const double peak=high*(120+780*ridge*ridge*ridge+170*ridge*(1-std::fabs(fine(900,40)))*seen(900,step)+60*ridge*(1-std::fabs(fine(260,41)))*seen(260,step)+18*(1-std::fabs(fine(80,42)))*seen(80,step));
        const double land=wall+plain*ramp(0,30,away)+crag*mix(.75,1,ramp(2,60,away))*ramp(0,7,away)*std::clamp(.45+tall/45+high*2,0.,2.)+peak;
        s.height=s.level+(s.shore>0 ? 0 : std::max(land,.15*std::min(away,2.)));
        if (yard_>0 && s.shore<=0 && dot(d,yardAt_)>0) if (const double off=length(d-yardAt_)*R_; off<yard_*1.5) s.height=mix(s.height,deck_+.10*wave(p,9,97),ramp(yard_*1.5,yard_,off)*ramp(1,16,away));
        return s;
    }

private:
    std::unique_ptr<Surface> land_; double R_, yard_=0, deck_=0; Vec yardAt_; std::uint32_t seed_; double sea_; bool rivers_;

    /// The line of net i runs where this is zero.
    double line(Vec p, int i) const {
        static constexpr double kLong[3]{210000,30000,7400}; const double l=kLong[i]; const auto s=std::uint32_t(50+i*7);
        return wave(p,l,s)+.36*wave(p,l*.31,s+1)+.13*wave(p,l*.105,s+2)+.045*wave(p,l*.034,s+3);
    }
    /// x: metres into the river of net i, y: half its width.
    Vec shoreOf(Vec p, int i, Vec e, Vec n) const {
        static constexpr double kLong[3]{210000,30000,7400}, kWide[3]{900,86,17}; const double l=kLong[i], v=line(p,i); if (std::fabs(v)*l>l*.55) return {-std::fabs(v)*l*.25,kWide[i],0};
        const double q=l*.004, gx=(line(p+e*q,i)-v)/q, gy=(line(p+n*q,i)-v)/q, g=std::max(std::hypot(gx,gy),.75/l), wide=kWide[i]*std::exp(1.15*wave(p,l*.55,std::uint32_t(80+i)))*(i==2 ? ramp(-.15,.12,wave(p,26000,84)) : 1);
        return {wide-std::fabs(v)/g,wide,0};
    }
    /// Broken rock: sharp crests, metres.
    double crags(Vec p, double step) const { double h=0, a=15, l=120; for (std::uint32_t i=0;i<6;++i,l*=.42,a*=.46) { const double on=seen(l,step); if (on<=0) break; const double v=1-std::fabs(wave(p,l,60+i))*2; h+=on*a*(v*std::fabs(v)-.1); } return h; }

    /// Black glass and cinders; rust where steam has been at work, pale salts of sulphur at the shores.
    void paint(const Spot& s, Vec d, double slope, double step, Cover& c) const {
        const Vec p=d*R_; const double away=std::max(-s.shore,0.), m=.5*wave(p,700,91)+.35*wave(p,120,92)*seen(120,step)+.3*wave(p,22,93)*seen(22,step), rust=ramp(.18,.6,wave(p,1900,94)+.35*m)*.55, sulphur=ramp(.42,.7,wave(p,260,95)*seen(260,step)+.3*m)*ramp(130,15,away)*.5, ash=ramp(.55,.15,slope)*ramp(-.1,.5,wave(p,5200,96)+.3*m)*.8;
        double col[3]{.040,.037,.036}; const double red[3]{.082,.043,.028}, pale[3]{.20,.165,.075}, dust[3]{.070,.066,.063}; const double tone=std::exp(.40*m-.25*ramp(.5,1.4,slope));
        for (int i=0;i<3;++i) { double q=mix(col[i],dust[i],ash); q=mix(q,red[i],rust); q=mix(q,pale[i],sulphur)*tone; const double hot[3]{.42,.085,.012}; const double part=step>60 ? std::clamp((s.shore+step*.5)/step,0.,1.)*std::min(1.,2*s.wide/step) : 0; q=mix(q,hot[i],part*.8); c.color[i]=c.stone[i]=std::uint8_t(std::sqrt(std::clamp(q,.002,1.))*255+.5); }
        c.sand=0; c.soil=std::uint8_t(120*ash); c.rock=std::uint8_t(255-c.soil); c.lava=std::uint8_t(s.shore>0 ? 0 : 200*(1-ash)); c.snow=c.ice=c.grass=c.trees=c.wet=c.lake=0; c.clear=s.shore>-1 ? 255 : 0;
    }
};
inline const Melt* meltOf(const Surface* s) { for (;s;s=s->under()) if (const auto* o=dynamic_cast<const Melt*>(s)) return o; return nullptr; }

/// The melt round a place, seen from above, for the layer: kSide x kSide points on the plane that touches the planet at `at`, rows from south to north.
///   first   r metres into the melt from its edge, in 1/16 of a cell, 128 at the edge   g light of what is hot near by   b, a which way it runs, east and north
///   below   r how steeply it falls   g its level: 128 the head's, a step `rise`   b half the width of the river over a cell, 1/32   a nothing
struct MeltMap {
    static constexpr int kSide=256, kRings=7; static constexpr std::size_t kBytes=kSide*kSide*8;
    double x=0, y=1, z=0, level=0; float half=0, rise=0;      // `at`; metres over the radius
    /// Half its side: 700 m, then four times as much each. sea: of a planet with a sea of melt, whose last map holds all of the side one sees.
    static double reach(int ring, double R=0, bool sea=false) { const double r=700*std::pow(4.,ring); return sea && ring==kRings-1 ? std::max(r,R*.98) : r; }
    static constexpr int kLevel=31;
    /// The tile that names the ring round this eye: x and y are squares a third of its reach wide.
    static Tile round(Vec eye, int ring, double R, bool sea=false) { double a, b; const int m=std::max(1,int(R*kPi/2/(reach(ring,R,sea)/1.5))), face=faceOf(normalize(eye),a,b); return {face,kLevel,ring*4000000+std::clamp(int((a+1)*.5*m),0,m-1),std::clamp(int((b+1)*.5*m),0,m-1)}; }
    static Vec middle(const Tile& t, double R, bool sea=false) { const int ring=t.x/4000000, m=std::max(1,int(R*kPi/2/(reach(ring,R,sea)/1.5))); return onFace(t.face,-1+(t.x%4000000+.5)*2/m,-1+(t.y+.5)*2/m); }
};
inline void growMelt(const Surface& ground, const Tile& t, std::vector<std::uint8_t>& out) {
    const Melt* melt=meltOf(&ground); if (!melt || t.level!=MeltMap::kLevel) return; constexpr int S=MeltMap::kSide, N=S*S; const double R=ground.radius(); const int ring=t.x/4000000;
    const bool sea=melt->flooded(); MeltMap m; const Vec up=MeltMap::middle(t,R,sea), e=normalize(std::fabs(up.y)>.9999 ? Vec{0,0,1} : cross({0,1,0},up)), n=cross(up,e); m.x=up.x; m.y=up.y; m.z=up.z; m.half=float(std::min(MeltMap::reach(ring,R,sea),R*.98)); const double cell=2.*m.half/S;
    std::vector<Melt::Spot> all(std::size_t(N)+0); std::vector<std::uint8_t> on(std::size_t(N),0); m.level=melt->at(up,cell).level; m.rise=float(std::clamp(m.half*.12,160.,3200.)/127); std::vector<float> hot(std::size_t(N),0.f);
    const auto dir=[&](int i, int j, bool& in) { const double a=(-m.half+(i+.5)*cell)/R, b=(-m.half+(j+.5)*cell)/R, q=1-a*a-b*b; in=q>1e-4; return up*std::sqrt(std::max(q,1e-4))+e*a+n*b; };
    out.assign(sizeof m+MeltMap::kBytes,0); std::memcpy(out.data(),&m,sizeof m); std::uint8_t* p=out.data()+sizeof m; const auto byte=[](double v) { return std::uint8_t(std::clamp(v,0.,1.)*255+.5); };
    for (int j=0;j<S;++j) for (int i=0;i<S;++i) { bool in; const Vec d=dir(i,j,in); const auto k=std::size_t(j*S+i); auto& s=all[k]; if (in) s=melt->at(d,cell);
        if (s.shore>-cell && cell<400 && ground.height(d,cell)>s.level+4+cell*.2) s.shore=-cell*4;       // a volcano stands there
        if (in && sea && ring==MeltMap::kRings-1) { s.shore=melt->seaShore(d*R,d); s.wide=1e6; s.fall=0; }      // cells of tens of kilometres hold the sea alone: a river in one would tear its shore
        hot[k]=float(std::clamp((s.shore+cell*.5)/cell,0.,1.)*std::min(1.,2*std::max(s.wide,.1)/cell));
        std::uint8_t* q=p+k*4; q[0]=byte(.5+s.shore/(cell*16)); q[2]=q[3]=128;
        if (s.shore>-cell*2 && cell<800) { const Vec w=melt->way(d); q[2]=byte(.5+.5*dot(w,e)); q[3]=byte(.5+.5*dot(w,n)); }
        q+=N*4; q[0]=byte(s.fall); q[1]=byte((128+(s.level-m.level)/m.rise)/255); q[2]=byte(s.wide/cell*32/255); }
    // Light of what is hot near by: wide and narrow together.
    const auto blur=[&](std::vector<float> v, int r) { std::vector<float> o(v.size()); for (int t=0;t<3;++t) for (int pass=0;pass<2;++pass) { const int step=pass ? S : 1; for (int b=0;b<S;++b) { const int from=pass ? b : b*S; float sum=0; const auto get=[&](int i) { return v[std::size_t(from+std::clamp(i,0,S-1)*step)]; }; for (int i=-r;i<=r;++i) sum+=get(i); for (int i=0;i<S;++i) { o[std::size_t(from+i*step)]=sum/float(2*r+1); sum+=get(i+r+1)-get(i-r); } } v.swap(o); } return v; };
    const auto a=blur(hot,2), b=blur(hot,9); for (int k=0;k<N;++k) p[k*4+1]=byte(std::sqrt(.5*a[std::size_t(k)]+.5*b[std::size_t(k)]));
}
} // namespace genesis::planet
