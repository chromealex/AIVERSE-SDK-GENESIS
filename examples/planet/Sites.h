#pragma once
// The land under the places of a film on a desert planet (docs/film-planets.md, Tatooine): the yard of a farm whose rooms lie in the ground, the plain of a port
// town with its sunken bays, a rocky upland cut by narrow gorges between them, and the track of a machine that has come over the sand. Laid over the ground of the
// planet; it knows the plans in metres, and what is built there (examples/world/Settlement.h) takes the same numbers from here. No renderer.
//
// Where holes are: a height over a ball has no caves, so the ground is taken away over a whole pit with all its rooms, a little wider than they are, and what is
// built puts walls, vaults and the soil over them. All plans: x to the east, y to the north, z up from the level ground of the place.
#include "Rivers.h"
#include "Tile.h"
#include <algorithm>
#include <array>
#include <vector>

namespace genesis::planet {

namespace sites {
struct Pit { double x, y, r, deep; };                                              // round, open to the sky
struct Room { double x, y, turn, length, wide, high, floor; };                     // from a point of the wall of its pit, `turn` degrees from the east against the clock; the floor lies so deep
inline constexpr Pit kYard{-14,0,9,8}, kGarage{24,-6,7,4.5}, kStore{9,-27,5,5};    // the farm
inline constexpr double kPi180=kPi/180;
/// Rooms of the farm. The first five open on the yard, then the way up to the dome, one room of the garage, one of the store.
enum FarmRoom { kDining, kKitchen, kBoys, kBedroom, kPantry, kStairs, kWorkshop, kCellar, kFarmRooms };
inline Room of(const Pit& p, double turn, double length, double wide, double high) { return {p.x+p.r*std::cos(turn*kPi180),p.y+p.r*std::sin(turn*kPi180),turn,length,wide,high,p.deep}; }
inline Room farmRoom(int i) {
    switch (i) {
    case kDining: return of(kYard,200,9,4.2,2.9); case kKitchen: return of(kYard,235,7,3.6,2.6); case kBoys: return of(kYard,150,8,4,2.7);
    case kBedroom: return of(kYard,100,7,3.6,2.6); case kPantry: return of(kYard,290,7,3.6,2.5); case kStairs: return of(kYard,5.4,9.6,2.2,2.5);
    case kWorkshop: return of(kGarage,52,6.5,4.6,3); default: return of(kStore,200,5,3,2.4);
    }
}
inline constexpr std::array<double,3> kDome{3,1.6,2.7}, kWorkDome{31,3,2.2};        // x, y, half its width: over the stairs, over the workshop
inline constexpr std::array<double,4> kRamp{24,-13,24,-29};                         // down to the garage from the south, 4 m wide: from the floor up to the ground
inline constexpr double kRampWide=4.2, kBerm=1.25;                                  // the bank of earth round every pit, metres high
inline constexpr std::array<double,3> kCrawler{84,-74,148};                         // its middle, and where its nose points: at the farm, degrees from the east
inline constexpr double kCrawlerLong=37, kCrawlerWide=14, kTrackOff=4.7, kTrackWide=3.4;     // the two rows of tracks run so far to each side of the middle
inline constexpr std::array<double,2> kTown{9500,9000}, kUpland{-1800,9000};        // from the farm
inline constexpr double kTownReach=600;
/// Bays where ships come down, from the middle of the town. The first is number 94.
inline constexpr std::array<Pit,9> kBays{{{-150,-235,27,7},{-250,-90,24,6},{-265,110,29,7},{-90,300,24,6},{130,285,28,7},{290,150,25,6},{310,-60,30,7},{190,-265,25,6},{20,-350,22,6}}};
inline constexpr std::array<double,2> kCantina{-60,-265}, kWreck{0,0};
/// The town is laid out like a wheel: two straight streets through the middle, eight lanes from the first ring outwards, five rings. Metres to the nearest edge of one, below 0 on it.
inline constexpr std::array<std::array<double,2>,5> kRings{{{52,5},{118,6},{215,5},{330,5},{455,4.5}}};
inline double street(double x, double y) {
    const double q=std::hypot(x,y), bend=9*std::sin(q/61); double lane=1e9; if (q>112) for (int i=0;i<8;++i) { const double a=(22.5+45*i)*kPi180, c=std::cos(a), s=std::sin(a); if (x*c+y*s>0) lane=std::min(lane,std::fabs(y*c-x*s+bend)-3.6); }
    double best=std::min({std::fabs(x+y*.12)-8,std::fabs(y-x*.10)-7,lane,q-30}); for (const auto& r:kRings) best=std::min(best,std::fabs(q-r[0])-r[1]); return best;
}
inline double inRoom(const Room& r, double x, double y, double& along) {             // metres to its walls, below 0 inside
    const double c=std::cos(r.turn*kPi180), s=std::sin(r.turn*kPi180), dx=x-r.x, dy=y-r.y; along=dx*c+dy*s; const double b=std::fabs(dy*c-dx*s)-r.wide/2, a=std::max(-along-1.,along-r.length);
    return a>0 && b>0 ? std::hypot(a,b) : std::max(a,b);
}
} // namespace sites

class Sites final : public Surface, private Waves {
public:
    struct Leg { double x0, y0, x1, y1, z0, z1, half0, half1; };                     // of a gorge: metres from the farm, floor over the plain, half the width of the floor
    static constexpr double kPad=135, kFade=330, kTownPad=660, kTownFade=1250, kAround=9500, kCoarse=900;

    static std::unique_ptr<Surface> over(std::unique_ptr<Surface> land, double lat, double lon) { return std::unique_ptr<Surface>(new Sites(std::move(land),lat,lon)); }
    const Surface* under() const override { return land_.get(); }
    double radius() const override { return R_; }
    double warmth(Vec d) const override { return land_->warmth(d); }
    double sea() const override { return land_->sea(); }
    double height(Vec v, double step) const override { const Vec d=normalize(v); return at(d,step,land_->height(d,step),nullptr).h; }
    void heights(const std::array<Vec,8>& d, double step, std::array<double,8>& h) const override { land_->heights(d,step,h); for (std::size_t i=0;i<8;++i) h[i]=at(d[i],step,h[i],nullptr).h; }
    void fill(const Tile& tile, int n, double* height, Cover* cover) const override {
        land_->fill(tile,n,height,cover); const double step=tile.side(R_)/n; if (step>kCoarse || (!near(tile,farm_,kAround+5500) && !near(tile,town_,kTownFade))) return;
        std::vector<Leg> legs; const double half=tile.side(R_)*.75; double tx=0, ty=0; plan(farm_,tile.at(.5,.5),tx,ty);
        for (const auto& l:legs_) if (away(l,tx,ty)[0]<half+420) legs.push_back(l);
        const int w=n+3; std::vector<Made> made(std::size_t(w*w)); bool any=false;
        for (int j=0;j<w;++j) for (int i=0;i<w;++i) { const auto k=std::size_t(j*w+i); made[k]=at(tile.at(double(i-1)/n,double(j-1)/n),step,height[k],&legs); height[k]=made[k].h; any|=made[k].any(); }
        if (!any || !cover) return;
        for (int j=0;j<w;++j) for (int i=0;i<w;++i) if (const Made& m=made[std::size_t(j*w+i)]; m.any()) {
            const int a=std::clamp(i,1,w-2), b=std::clamp(j,1,w-2); const double* q=height+b*w+a; paint(m,std::hypot((q[1]-q[-1])/(2*step),(q[w]-q[-w])/(2*step)),step,cover[j*w+i]); }
    }
    /// Yards and streets are clear of what one would trip over.
    bool swept(Vec d, double r) const override {
        double x, y; if (plan(farm_,d,x,y) && std::hypot(x,y)<150 && (r>.10 || hole(x,y,0)<2.5 || std::hypot(x,y)<42)) return true;
        if (plan(town_,d,x,y) && std::hypot(x,y)<sites::kTownReach+40 && (r>.12 || sites::street(x,y)<1)) return true;
        return land_->swept(d,r);
    }

    struct Frame { Vec up, east, north; double level=0; };
    const Frame& farm() const { return farm_; }
    const Frame& town() const { return town_; }
    const std::vector<Leg>& gorges() const { return legs_; }
    Vec place(const Frame& f, double x, double y) const { return normalize(f.up*R_+f.east*x+f.north*y); }
    static Frame frame(double lat, double lon) { Frame f; f.up=direction(lat,lon); f.east=normalize(cross({0,1,0},f.up)); f.north=cross(f.up,f.east); return f; }
    /// The town of a farm.
    static Frame town(const Frame& f, double R) { Frame t; t.up=normalize(f.up*R+f.east*sites::kTown[0]+f.north*sites::kTown[1]); t.east=normalize(cross({0,1,0},t.up)); t.north=cross(t.up,t.east); return t; }

private:
    struct Made { double h=0, x=0, y=0, pad=0, town=0, rock=0, floor=0, dug=0, track=0, up=0; bool any() const { return pad>0 || town>0 || rock>0 || track>0; } };
    std::unique_ptr<Surface> land_; double R_; Frame farm_, town_; std::vector<Leg> legs_;

    Sites(std::unique_ptr<Surface> land, double lat, double lon) : land_(std::move(land)), R_(land_->radius()), farm_(frame(lat,lon)), town_(town(farm_,R_)) {
        const auto level=[&](Frame& f, double r) { double sum=0; for (int i=0;i<8;++i) sum+=land_->height(place(f,r*std::cos(i*kPi/4),r*std::sin(i*kPi/4)),60)/8; f.level=sum; }; level(farm_,150); level(town_,500);
        cut();
    }
    bool near(const Tile& t, const Frame& f, double far) const { return length(t.at(.5,.5)-f.up)*R_<far+t.side(R_)*.75; }
    bool plan(const Frame& f, Vec d, double& x, double& y) const { const double k=dot(d,f.up); if (k<.99) return false; x=dot(d,f.east)*R_/k; y=dot(d,f.north)*R_/k; return true; }
    static std::array<double,2> away(const Leg& l, double x, double y) { const double dx=l.x1-l.x0, dy=l.y1-l.y0, u=std::clamp(((x-l.x0)*dx+(y-l.y0)*dy)/std::max(dx*dx+dy*dy,1.),0.,1.); return {std::hypot(x-l.x0-dx*u,y-l.y0-dy*u),u}; }

    // ----- gorges ----------------------------------------------------------------------------------------------------
    static double part(int a, int b, std::uint32_t s) { return (hash(a,b,s)&0xffffffu)/16777215.; }
    using Way=std::vector<std::array<double,2>>;
    static void wander(Way& to, std::array<double,2> a, std::array<double,2> b, double least, double much, std::uint32_t s, int deep=0) {
        const double dx=b[0]-a[0], dy=b[1]-a[1]; if (std::hypot(dx,dy)<least || deep>10) { to.push_back(b); return; }
        const double off=(part(deep,int(to.size()),s)*2-1)*much, u=.42+.16*part(deep,int(to.size()),s+1); const std::array<double,2> m{a[0]+dx*u-dy*off,a[1]+dy*u+dx*off}; wander(to,a,m,least,much,s*2654435761u+1,deep+1); wander(to,m,b,least,much,s*2654435761u+7,deep+1);
    }
    void lead(std::array<double,2> a, std::array<double,2> b, double z0, double z1, double half, std::uint32_t s) {
        Way w{a}; wander(w,a,b,150,.22,s); double all=0, gone=0; for (std::size_t i=1;i<w.size();++i) all+=std::hypot(w[i][0]-w[i-1][0],w[i][1]-w[i-1][1]);
        const auto wide=[&](double u) { return half*(.65+.7*part(int(u*23),3,s))*(1-.45*u); };
        for (std::size_t i=1;i<w.size();++i) { const double u0=gone/all; gone+=std::hypot(w[i][0]-w[i-1][0],w[i][1]-w[i-1][1]); const double u1=gone/all; legs_.push_back({w[i-1][0],w[i-1][1],w[i][0],w[i][1],mix(z0,z1,u0),mix(z0,z1,u1),wide(u0),wide(u1)}); }
    }
    void cut() {
        // Two halves of the way through; the others leave from points of it, at its level.
        const std::array<double,2> gate{-1150,4150}, heart{-2050,8300}, back{-3000,13600}; lead(gate,heart,0,26,13,11); lead(back,heart,0,26,11,12);
        const auto from=[&](double x, double y) { const Leg* o=&legs_[0]; double best=1e9; for (const auto& l:legs_) if (const double q=std::hypot(l.x1-x,l.y1-y); q<best) best=q, o=&l; return *o; };
        const auto side=[&](double x, double y, std::array<double,2> to, double rise, double half, std::uint32_t s) { const Leg l=from(x,y); lead({l.x1,l.y1},to,l.z1,l.z1+rise,half,s); };
        side(-1700,7000,{3300,9500},55,8,13); side(-2050,8300,{-7100,9700},60,9,14); side(-2600,10700,{1700,12300},55,7,15); side(-1500,5900,{-4600,6700},60,6,16); side(-1400,5300,{1500,6300},55,6,17);
        side(1000,8600,{1400,10600},45,4,18); side(-4600,9000,{-5300,7300},45,5,19); side(-4600,9200,{-4900,11400},45,5,20); side(-2300,11600,{-4700,12300},40,5,21);
    }
    /// Metres of rock over the plain, without the gorges. The edge is torn, the foot lies in its own rubble; lone rocks stand before it.
    static double upland(double x, double y, double step) {
        const double torn=.21*wave(x,y,3300,401)+.13*wave(x,y,1250,402)+.05*fine(x,y,430,403,step)+.008*fine(x,y,120,404,step)+.003*fine(x,y,42,405,step);
        const auto rise=[&](double in, double tall) { return tall*(.20*ramp(-150,20,in)+.62*ramp(-5,75,in)+.18*ramp(60,900,in)); };      // in: metres behind the edge
        double h=0; { const double r=std::hypot((x-sites::kUpland[0])/6000,(y-sites::kUpland[1])/4300); if (r<1.5) h=rise((1-r-torn)*4600,150+28*wave(x,y,2300,406)); }
        static constexpr double lone[][4]{{-6900,3900,520,62},{2700,4300,340,46},{4700,5800,260,38},{-3900,3300,230,30},{-8900,6600,420,58},{5300,12100,380,52},{1300,3150,120,20},{5600,7300,130,22}};
        for (const auto& o:lone) if (const double q=std::hypot(x-o[0],y-o[1]); q<o[2]*2.2) h=std::max(h,rise((1-q/o[2]-torn*1.8)*o[2]*.9,o[3]));
        return h;
    }

public:
    // ----- holes, tracks ---------------------------------------------------------------------------------------------
    /// Metres to the nearest edge of the farm's pits and rooms, below 0 over them. `deep`: of that hole.
    /// A coarse ground leaves the rooms out: they lie under it unseen, and a hole of its wide steps would show beside the lids and domes that cover them.
    static double hole(double x, double y, double* deep, double step=0) {
        double best=1e9, b=0; const auto take=[&](double q, double d) { if (q<best) best=q, b=d; }; for (const auto& p:{sites::kYard,sites::kGarage,sites::kStore}) take(std::hypot(x-p.x,y-p.y)-p.r,p.deep);
        if (step<.55) for (int i=0;i<sites::kFarmRooms;++i) { double u; const auto r=sites::farmRoom(i); take(sites::inRoom(r,x,y,u),r.floor); }
        if (deep) *deep=b; return best;
    }
private:
    /// `wide`: how many of its steps the ground keeps off the wall that hides its edge. The way across a square of the net is 1.41 of them.
    static double under(double q, double deep, double step, double wide=1.05) { const double room=.45+std::min(step,3.)*wide; return -(deep+.25)*ramp(room+.35,room-.05,q); }
    /// The way the machine came: from its tail to the south-east, then in a long bend to the dunes. Metres off its middle line; along: metres behind the tail.
    static double trail(double x, double y, double& along) {
        const double a=sites::kCrawler[2]*sites::kPi180, dx=x-sites::kCrawler[0], dy=y-sites::kCrawler[1]; along=-(dx*std::cos(a)+dy*std::sin(a)); const double side=dy*std::cos(a)-dx*std::sin(a);
        return side-70*(1-std::cos(std::clamp(along,0.,1e5)/260))*ramp(30,900,along)-9*std::sin(std::max(along,0.)/71);
    }
    Made at(Vec d, double step, double h, const std::vector<Leg>* some) const {
        Made o; o.h=h; if (step>kCoarse) return o; double x, y; if (!plan(farm_,d,x,y) || x*x+y*y>16500.*16500.) return o; o.x=x; o.y=y;
        // Rock first, then what people have levelled.
        if (const double up=upland(x,y,step); up>.05) {
            double top=h+up, low=1e9, in=0;
            const double wx=x+26*wave(x,y,190,411)+9*fine(x,y,61,412,step)+2.6*fine(x,y,19,413,step)+.8*fine(x,y,6.5,414,step), wy=y+26*wave(x,y,190,415)+9*fine(x,y,61,416,step)+2.6*fine(x,y,19,417,step)+.8*fine(x,y,6.5,418,step);
            top+=std::min(up/60,1.)*(5*wave(x,y,310,419)+7*(.33-std::fabs(fine(x,y,105,420,step)))+3.4*(.33-std::fabs(fine(x,y,37,421,step)))+1.2*(.33-std::fabs(fine(x,y,13,422,step)))+.4*(.33-std::fabs(fine(x,y,4.6,423,step))));
            for (const auto& l:some ? *some : legs_) { const auto q=away(l,wx,wy); if (q[0]>420) continue; const double half=mix(l.half0,l.half1,q[1]), z=h+mix(l.z0,l.z1,q[1]), out=q[0]-half;
                // The floor, a foot of rubble, a steep wall, and above it slopes that rain has laid back.
                const double e=z+(out<0 ? .02*q[0] : .02*half+.45*std::min(out,5.)+2.9*std::clamp(out-5,0.,14.)+1.05*std::max(out-19,0.)); if (e<low) { low=e; in=out; } }
            double e=std::min(top,low); const double gone=std::max(top-e,0.);
            // Beds: one hard and one soft every seven metres, at one height all through the rock.
            const double bend=4*wave(x,y,900,424)+.006*x, bed=6.8, v=(e-farm_.level+bend)/bed, k=std::floor(v), u=v-k, hard=.35+.4*part(int(k),5,425), soft=.72-.3*hard, stair=u<soft ? u/soft*(1-hard) : 1-hard+hard*(u-soft)/(1-soft);
            const double much=.8*ramp(4,14,e-h)*(low<1e8 ? ramp(2,9,in) : 1)*ramp(3.5,1.2,step/2); e=mix(e,(k+stair)*bed-bend+farm_.level,much);
            o.rock=ramp(1.5,9,up); o.floor=low<1e8 ? ramp(3,-1,in)*ramp(1,6,gone) : 0; if (o.floor>0) e+=o.floor*(.35*fine(x,y,9,426,step)+.10*fine(x,y,2.2,427,step)); o.h=e; o.up=up;
        }
        const double q=std::hypot(x,y);
        if (q<kFade) {
            double deep; const double gap=hole(x,y,&deep,step), rough=.16*wave(x,y,37,431)+.05*fine(x,y,8,432,step)+.018*fine(x,y,2.1,433,step); o.pad=ramp(kFade,kPad,q);
            o.h=mix(o.h,farm_.level+rough*ramp(8,26,gap),o.pad);
            const auto& g=sites::kRamp; if (std::fabs(x-g[0])<sites::kRampWide/2+2+step && y<g[1]+4 && y>g[3]-2) { const double u=std::clamp((y-g[1])/(g[3]-g[1]),0.,1.), side=std::fabs(x-g[0])-sites::kRampWide/2; o.h=std::min(o.h,farm_.level-(sites::kGarage.deep+.05)*(1-u)*ramp(.9+std::min(step,2.),.1,side)); o.dug=1-u; }
            if (step<6 && gap<6) { const double z=under(gap,deep,step); if (z<0) { o.h=std::min(o.h,farm_.level+z); o.dug=std::max(o.dug,std::min(-z,1.)); } }
        }
        if (double along; q<2600 && step<3) { const double side=trail(x,y,along); if (along>0 && along<1900) if (const double t=std::fabs(std::fabs(side)-sites::kTrackOff)-sites::kTrackWide/2; t<.7) {
            const double fresh=ramp(1900,300,along)*ramp(3,1,step)*(.7+.3*wave(x,y,31,434)), in=ramp(.25,-.15,t); o.track=fresh*in; o.h+=fresh*(-.10*in+.07*ramp(.7,.2,t)*ramp(-.1,.2,t)); if (step<.16) o.h+=.045*fresh*in*ramp(.2,.6,std::fabs(std::sin(along*kPi/.62)))*ramp(.16,.06,step); } }
        double tx, ty; if (plan(town_,d,tx,ty)) if (const double t=std::hypot(tx,ty); t<kTownFade) {
            o.x=tx; o.y=ty; o.town=ramp(kTownFade,kTownPad,t); const double busy=ramp(3,-1,sites::street(tx,ty)); o.h=mix(o.h,town_.level+.05*fine(tx,ty,14,441,step)+.012*fine(tx,ty,1.7,442,step)-.06*busy,o.town);
            if (step<10) for (const auto& b:sites::kBays) if (const double e=std::hypot(tx-b.x,ty-b.y)-b.r; e<7) { const double z=under(e,b.deep+.1,step,1.55); if (z<0) { o.h=town_.level+z; o.dug=1; } }
            // What wheels and feet have worn: ruts that keep their way along a street, a hard dark middle, soft pale sand at its edges.
            const double e=sites::street(tx,ty); double worn=ramp(1,-2.4,e); if (step<1.2 && e<1) for (int i=0;i<3;++i) { const double way=e+1.5+1.25*i+.45*wave(tx,ty,23+7*i,443+i)+.12*fine(tx,ty,3.1,447,step), in=ramp(.24,.06,std::fabs(way))*ramp(1.2,.4,step)*(.55+.45*wave(tx,ty,17,450+i)); o.h-=o.town*.055*in; worn=std::max(worn,.6*worn+.75*in); }
            o.track=worn;
        }
        o.h=std::floor(o.h*1048576+.5)/1048576; return o;
    }
    void paint(const Made& m, double slope, double step, Cover& o) const {
        const auto put=[&](const double (&c)[3], double much) { for (int i=0;i<3;++i) { const double was=o.color[i]/255.; o.color[i]=std::uint8_t(std::sqrt(std::clamp(mix(was*was,c[i],much),.002,1.))*255+.5); } };
        const auto shares=[&](double rock, double sand, double much) { o.rock=std::uint8_t(mix(o.rock,rock*255,much)); o.sand=std::uint8_t(mix(o.sand,sand*255,much)); o.soil=std::uint8_t(std::max(0,255-o.rock-o.sand)); };
        if (m.rock>0) {
            // Pale tan rock, soft and layered; pink beds between; the floors hold the sand that fell from it.
            const double v=(m.h-farm_.level+4*wave(m.x,m.y,900,424)+.006*m.x), a=wave(v,3.1,5.2,451), b=wave(v,7.7,1.7,452)*seen(1.7,step*.5), mott=.5*wave(m.x,m.y,160,453)+.3*fine(m.x,m.y,23,454,step), bright=std::exp(.24*a+.12*b+.12*mott), pink=std::clamp(.45+.9*a,0.,1.);
            const double c[3]{mix(.47,.44,pink)*bright,mix(.33,.255,pink)*bright,mix(.205,.145,pink)*bright}, bare=m.rock*(1-m.floor)*mix(.55,1,ramp(.3,.9,slope*(1+.5*ramp(5,60,step)))); put(c,bare); shares(1,0,bare);
            const double s[3]{.53*(1+.1*mott),.375*(1+.1*mott),.225*(1+.1*mott)}; put(s,m.floor*.9); shares(0,1,m.floor*.9);
        }
        if (m.pad>0) { const double s[3]{.47,.315,.185}, f=1+.07*wave(m.x,m.y,19,461)+.05*fine(m.x,m.y,3.1,462,step), c[3]{s[0]*f,s[1]*f,s[2]*f}; const double much=m.pad*ramp(kFade,40,std::hypot(m.x,m.y)); put(c,much); shares(0,.55,much); if (m.dug>0) shares(0,.2,m.dug); }
        if (m.town>0) { const double f=1+.08*wave(m.x,m.y,41,463)+.06*fine(m.x,m.y,5,464,step)+.05*(1-m.track)-.20*m.track*(1+.25*fine(m.x,m.y,2.3,465,step)), grey=.06*m.track, c[3]{(.50-.5*grey)*f,.355*f,(.225+.2*grey)*f}; put(c,m.town*.9); shares(0,.7,m.town*.9); }
        if (m.track>0 && m.town<=0) { const double c[3]{.40,.262,.150}; put(c,m.track*.6); }
    }
};
inline const Sites* sitesOf(const Surface* s) { for (;s;s=s->under()) if (const auto* o=dynamic_cast<const Sites*>(s)) return o; return nullptr; }

} // namespace genesis::planet
