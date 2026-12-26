#pragma once
// Bogs and swamps: low level land that gets more water than it can lose. A Surface laid over the land of a planet, the Earth or an invented one; the
// films' places keep theirs. No renderer here.
//
//   where     level ground (its height differs by a few metres over a kilometre), low, not steep, not sandy; rain above what the warmth takes back into the air.
//             On an invented planet some of that land, in patches of kilometres; on the Earth within the great wetlands of kWetlands, where the measured ground is level
//   cold      a peat bog: cushions of moss in green, ochre and wine red, long pools between long ridges (strings) that lie across the fall of the land, hummocks,
//             few and small trees on the driest ridges
//   warm      a swamp: round windows of water, reeds at their edges, and woods that stand in the water
//
// The water stands at one level with the land round it, a hand under the tops of the ridges; up to a metre and a half deep, brown as tea from the peat.
// Known: the kinds of ground and where the great wetlands of the Earth lie. Assumed: every single pool, on the Earth too.
//
// Everything follows from the direction alone, so there are no seams. A mesh wider than kCoarsest metres shows none of it.
#include "Ground.h"
#include "Rivers.h"
#include "Turbid.h"
#include "Vistas.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <memory>
#include <unordered_map>
#include <utility>
#include <vector>

namespace genesis::planet {

/// A wetland of the Earth: its middle, half its height and width in kilometres, how much of its level ground is marsh, 0..1.
struct Wetland { double lat, lon, tall, wide, much; };
inline constexpr Wetland kWetlands[]={
    {57.6,80.5,330,480,.9}, {61.5,73,260,420,.8}, {60.5,66.5,200,180,.6},                 // Vasyugan and the bogs of the Ob
    {52.1,27.5,90,260,.7}, {53.5,22.7,45,40,.7}, {59.3,33.2,70,90,.5}, {64.5,38.5,110,140,.5},      // Pripyat, Biebrza, south of Ladoga, Dvina
    {42.1,41.72,22,14,.8}, {45.15,29.35,35,45,.85}, {58.35,-3.9,22,45,.8}, {53.3,-8.1,60,60,.5}, {66.8,27,120,150,.55},      // Kolkheti, delta of the Danube, Flow Country, Ireland, Lapland
    {53.5,-84.5,330,330,.9}, {57,-93,160,170,.8}, {48.1,-94.6,50,80,.7}, {61.8,-162.8,120,130,.7},       // Hudson Bay, Minnesota, Yukon delta
    {25.75,-80.85,75,42,.95}, {29.95,-91.35,55,95,.85}, {30.75,-82.3,32,22,.95}, {35.8,-76.1,35,45,.7},      // Everglades, Atchafalaya, Okefenokee, Albemarle
    {-17.8,-57,190,95,.75}, {9,-61.5,80,90,.8}, {-28.2,-57.3,100,70,.7}, {-4.7,-74.8,170,140,.7},        // Pantanal, Orinoco delta, Ibera, Pastaza
    {-.3,17.6,230,170,.85}, {7.6,30.3,200,120,.9}, {-19.3,22.9,75,75,.8}, {-11.3,30.1,45,60,.8},        // Congo, Sudd, Okavango, Bangweulu
    {31,47.2,75,75,.75}, {21.95,89.2,55,90,.8}, {-12.6,132.6,55,45,.7}, {-2.3,113.9,90,150,.7}, {-7.6,139.3,130,130,.7}, {.8,102.4,110,90,.6}, {47.3,133.7,80,110,.6}};      // Mesopotamia, Sundarbans, Kakadu, Borneo, New Guinea, Sumatra, Sanjiang

class Marsh final : public Surface, private Waves {
public:
    static constexpr double kNode=600, kCoarsest=240;       // metres: between two places where the land is asked; the widest step of a mesh that shows marsh
    static constexpr double kDeepest=1.5;                   // metres of water

    /// Not on worlds without a rain and plants, nor where another layer has told every detail of the land. `keep`: places that stay as they are, for kKeep metres round.
    static std::unique_ptr<Surface> over(std::unique_ptr<Surface> land, const Ground& ground, std::vector<Vec> keep={}) {
        const Look& l=ground.planet(); const bool there=land && !land->folded() && l.sea && l.herbs && !l.icy && !l.shell && !l.flows && l.rainMm>200 && (l.earth ? l.measuredRelief : !l.measuredRelief && !l.measuredColor); if (!there) return land;
        return std::unique_ptr<Surface>(new Marsh(std::move(land),ground,std::move(keep)));
    }
    static constexpr double kKeep=9000;
    const Surface* under() const override { return land_.get(); }
    double radius() const override { return R_; }
    double warmth(Vec d) const override { return land_->warmth(d); }
    double sea() const override { return land_->sea(); }
    /// The heights the land was measured with; to be told of when Ground::measure() is.
    void measure(const Survey* s) const { survey_=s; lastKey_=~0ull; nodes_.clear(); }
    /// Places whose measured heights a tile needs besides its own, by the step they are asked with (Seabed::leans()).
    std::vector<std::pair<double,std::vector<Vec>>> leans(const Tile& tile, int n) const {
        const double step=tile.side(R_)/n; std::vector<std::pair<double,std::vector<Vec>>> out; if (!earth_ || step>kCoarsest) return out;
        const int level=levelOf(step); std::vector<Vec> v; std::vector<std::uint64_t> known;
        for (int j=0;j<=4;++j) for (int i=0;i<=4;++i) {
            const Lattice at=lattice(normalize(tile.at(i/4.,j/4.)),level);
            for (int k=0;k<4;++k) { const int x=at.x+(k&1), y=at.y+(k>>1); const auto id=key(level,at.face,x,y); if (std::find(known.begin(),known.end(),id)!=known.end()) continue; known.push_back(id);
                const Vec q=Tile{at.face,level,x,y}.at(0,0); if (province(q)<=.01) continue; const auto ring=around(q,level); v.insert(v.end(),ring.begin(),ring.end()); }
        }
        if (!v.empty()) out.push_back({asked(level),std::move(v)}); return out;
    }

    /// Whether a mesh of `step` metres shows anything of a marsh at a place; where it does not the land is what it was.
    bool touches(Vec direction, double step) const { return step<=kCoarsest && slow(normalize(direction),step).share>0; }
    Mire mire(Vec direction) const override { const Vec d=normalize(direction); const Slow s=slow(d,1); return {own(s,d*R_,1),s.warm}; }
    double height(Vec direction, double step) const override {
        const double h=land_->height(direction,step); if (step>kCoarsest) return h; const Vec d=normalize(direction); const Slow s=slow(d,step); return s.share>0 ? spot(s,d,step,h).height : h;
    }
    void heights(const std::array<Vec,8>& d, double step, std::array<double,8>& h) const override {
        land_->heights(d,step,h); if (step<=kCoarsest) for (std::size_t i=0;i<8;++i) { const Vec q=normalize(d[i]); if (const Slow s=slow(q,step);s.share>0) h[i]=spot(s,q,step,h[i]).height; }
    }
    double water(Vec direction, double step) const override {
        const double w=land_->water(direction,step); if (step>kCoarsest) return w; const Vec d=normalize(direction); const Slow s=slow(d,step); if (s.share<=0) return w;
        const Spot p=spot(s,d,step,land_->height(d,step)); return p.share>.42 ? std::max(w,p.level) : w;
    }
    double wade(Vec direction) const override { const Vec d=normalize(direction); const Slow s=slow(d,1); return own(s,d*R_,1)>.42 ? kDeepest*flooded(s,d*R_) : 0; }
    /// Peat has no stones.
    bool swept(Vec d, double r) const override { return land_->swept(d,r) || mire(d).share>.3; }

    void fill(const Tile& tile, int n, double* height, Cover* cover) const override {
        land_->fill(tile,n,height,cover); const double step=tile.side(R_)/n; if (step>kCoarsest || !reaches(tile,step)) return;
        const int w=n+3; for (int j=0;j<w;++j) for (int i=0;i<w;++i) {
            const Vec d=normalize(tile.at(double(i-1)/n,double(j-1)/n)); const Slow s=slow(d,step); if (s.share<=0) continue;
            const auto k=std::size_t(j*w+i); const Spot p=spot(s,d,step,height[k]); height[k]=p.height; if (cover && p.share>0) paint(s,p,d*R_,step,cover[k]);
        }
    }

    /// How much of the level land round a place is marsh, before one looks at the land.
    double province(Vec d) const {
        const Vec p=d*R_; const double patch=.62*value(p,23e3,seed_)+.38*value(p,7100,seed_+1u)+.16*value(p,2300,seed_+2u);
        if (!earth_) return ramp(.02,.13,patch);
        double most=0; for (const auto& [at,w]:wet_) {
            const Vec to=d-at; if (dot(to,to)*R_*R_>3.2e11) continue; const double north=(latitude(d)-w->lat)*111.2, east=std::remainder(longitude(d)-w->lon,360.)*111.2*std::cos(d.y>1 ? 0 : std::asin(std::clamp(d.y,-1.,1.)));
            most=std::max(most,ramp(1.05,.8,std::hypot(north/w->tall,east/w->wide)+.3*patch)*ramp(.62-1.15*w->much,.76-1.15*w->much,patch)); }
        return most;
    }

private:
    /// share: how much of the place is marsh; level: of its water; up: the ground over that, below 0 it is under water.
    struct Slow { double share=0, high=0, warm=0; };
    struct Spot { double share=0, level=0, up=0, height=0; };
    struct Node { float share=0, high=0, warm=0; std::uint64_t known=0; bool guess=false; };
    struct Lattice { int face, x, y; double fx, fy; };

    Marsh(std::unique_ptr<Surface> land, const Ground& ground, std::vector<Vec> keep) : land_(std::move(land)), ground_(ground), vistas_(vistasOf(land_.get())), keep_(std::move(keep)), R_(land_->radius()), earth_(ground.planet().earth) {
        seed_=std::uint32_t(std::uint64_t(double(ground.planet().seed))%100003)+7100u; near_=std::max(0,int(std::lround(std::log2(R_*kPi/2/kNode))));
        // Elsewhere what grows is of the colour that the plants of the planet have.
        if (!earth_) { const Look& l=ground.planet(); const double herb[3]={l.herb.r,l.herb.g,l.herb.b}, soil[3]={l.soil.r,l.soil.g,l.soil.b}; for (int i=0;i<3;++i) { moss_[0][i]=herb[i]*1.15+.004; moss_[1][i]=herb[i]*.85+soil[i]*.28; moss_[2][i]=herb[i]*.45+soil[i]*(i ? .12 : .32); moss_[3][i]=herb[i]*.95+.003; moss_[4][i]=herb[i]*1.1+soil[i]*.10; } }
        if (earth_) for (const auto& w:kWetlands) wet_.push_back({direction(w.lat,w.lon),&w});
    }
    /// Noise in space, about -1..1.
    static double value(Vec p, double l, std::uint32_t s) {
        const double x=p.x/l+.31, y=p.y/l+.57, z=p.z/l+.13, fx=std::floor(x), fy=std::floor(y), fz=std::floor(z), u=x-fx, v=y-fy, w=z-fz; const int ix=int(fx), iy=int(fy), iz=int(fz);
        const auto fade=[](double t) { return t*t*t*(t*(t*6-15)+10); }; const double a=fade(u), b=fade(v); double o[2];
        for (int q=0;q<2;++q) { const std::uint32_t deep=hash(iz+q,7,s); double e[4]; for (int k=0;k<4;++k) { const std::uint32_t h=hash(ix+(k&1),iy+(k>>1),deep); e[k]=((h&1023u)/511.5-1)*(u-(k&1))+(((h>>10)&1023u)/511.5-1)*(v-(k>>1))+(((h>>20)&1023u)/511.5-1)*(w-q); }
            o[q]=mix(mix(e[0],e[1],a),mix(e[2],e[3],a),b); }
        return mix(o[0],o[1],fade(w))*1.5;
    }
    static double felt(Vec p, double l, std::uint32_t s, double step) { const double on=seen(l,step); return on>0 ? on*value(p,l,s) : 0; }

    // ---- where: worked out at the nodes of a lattice fixed to the sides of the cube, and blended between them
    int levelOf(double step) const { return step<=60 ? near_ : near_-2; }
    static double asked(int /*level*/) { return 100; }
    static std::uint64_t key(int level, int face, int x, int y) { return std::uint64_t(level)<<58|std::uint64_t(face)<<54|std::uint64_t(std::uint32_t(x))<<27|std::uint64_t(std::uint32_t(y)); }
    static Lattice lattice(Vec d, int level) {
        double a, b; const int face=faceOf(d,a,b), m=1<<level; const double u=(a+1)*.5*m, v=(b+1)*.5*m; const int x=std::clamp(int(u),0,m-1), y=std::clamp(int(v),0,m-1); return {face,x,y,std::clamp(u-x,0.,1.),std::clamp(v-y,0.,1.)};
    }
    std::array<Vec,8> around(Vec d, int level) const {
        const Vec a=normalize(cross(std::fabs(d.y)<.9 ? Vec{0,1,0} : Vec{1,0,0},d)), b=cross(d,a); const double r=.55*R_*kPi/2/(1<<level); std::array<Vec,8> o; o[0]=d;
        for (int k=1;k<8;++k) { const double t=2*kPi*(k-1)/7, q=(k&1 ? 1. : .55)*r/R_; o[std::size_t(k)]=normalize(d+a*(q*std::cos(t))+b*(q*std::sin(t))); } return o;
    }
    Node node(int level, int face, int x, int y) const {
        const auto id=key(level,face,x,y); const auto known=survey_ ? survey_->arrivals() : 0;
        if (const auto f=nodes_.find(id);f!=nodes_.end() && (!f->second.guess || f->second.known==known)) return f->second;
        if (nodes_.size()>60000) nodes_.clear();
        Node o; o.known=known; const Vec d=Tile{face,level,x,y}.at(0,0); double s=province(d); const Look& l=ground_.planet();
        for (const Vec& q:keep_) s*=ramp(kKeep,kKeep*1.4,length(q-d)*R_);
        if (s>.01 && vistas_) if (const auto* v=vistas_->near(d);v && length(v->at-d)*R_<v->reach) s=0;
        if (s>.01) {
            const auto before=survey_ ? survey_->guesses() : 0; const bool drafts=survey_ && survey_->sketch(false);
            std::array<double,8> h; land_->heights(around(d,level),asked(level),h); std::array<double,8> r=h; std::sort(r.begin(),r.end()); const double flat=r[6]-r[1], wide=level<near_ ? 1.8 : 1; o.high=float((r[2]+r[3]+r[4])/3);
            s*=ramp(13*wide,5*wide,flat)*ramp(.7,2.2,o.high)*ramp(1900,1100,o.high);
            if (s>.01) { const auto at=ground_.site(d); const double warm=at.warmC, need=250+34*std::max(warm,0.);        // what the air takes back in a year, mm
                o.warm=float(ramp(7,16,warm)); s*=ramp(-11,-6,warm)*(1-ramp(.25,.6,at.sand))*(1-ramp(.2,.5,at.ice));
                if (!earth_) s*=ramp(.72,1.05,l.rainMm*(.65+.5*std::clamp(at.trees+at.herbs,0.,1.))/need)*ramp(.22,.45,at.trees+at.herbs)*(1-ramp(.3,.7,at.mountain)); }
            if (survey_) survey_->sketch(drafts); o.guess=survey_ && survey_->guesses()!=before;
        }
        o.share=float(s>.01 ? s : 0); nodes_[id]=o; return o;
    }
    Slow slow(Vec d, double step) const {
        const int level=levelOf(step); const Lattice at=lattice(d,level); const double x=at.fx, y=at.fy, w[4]={(1-x)*(1-y),x*(1-y),(1-x)*y,x*y}; Node q[4]; const auto id=key(level,at.face,at.x,at.y); const auto known=survey_ ? survey_->arrivals() : 0;
        if (id!=lastKey_ || known!=lastKnown_) { for (int k=0;k<4;++k) last_[k]=node(level,at.face,at.x+(k&1),at.y+(k>>1)); lastKey_=id; lastKnown_=known; }
        std::copy(last_,last_+4,q); Slow o; double sum=0; for (int k=0;k<4;++k) o.share+=w[k]*q[k].share; if (o.share<=0) return {};
        // A node without marsh knows no level: the others tell it.
        for (int k=0;k<4;++k) { const double u=(w[k]+1e-9)*std::min(q[k].share*5.,1.); sum+=u; o.high+=u*q[k].high; o.warm+=u*q[k].warm; } o.high/=sum; o.warm/=sum; return o;
    }
    bool reaches(const Tile& t, double step) const { const int m=std::max(2,int(std::ceil(t.side(R_)/(R_*kPi/2/(1<<levelOf(step)))*1.5))+1); for (int j=0;j<=m;++j) for (int i=0;i<=m;++i) if (slow(normalize(t.at(-.02+1.04*i/m,-.02+1.04*j/m)),step).share>0) return true; return false; }

    // ---- what it is like
    /// The share with its edge torn into tongues and bays.
    double own(const Slow& s, Vec p, double step) const { const double e=s.share; return e<=0 ? 0 : e>.999 ? 1 : std::clamp(e+4*e*(1-e)*(.42*felt(p,410,seed_+10u,step)+.24*felt(p,130,seed_+11u,step)+.10*felt(p,37,seed_+12u,step)),0.,1.); }
    /// Where a warm marsh is a wood whose trees stand in the water, 0..1.
    double flooded(const Slow& s, Vec p) const { return s.warm<=0 ? 0 : ramp(.4,.9,s.warm)*ramp(-.14,.02,value(p,340,seed_+20u)); }
    /// Metres of the ground over the water without the banks of the marsh itself.
    double relief(const Slow& s, Vec p, double step) const {
        const double open=value(p,390,seed_+30u)*seen(390,step)+.4*felt(p,1300,seed_+31u,step); double f=0; const double cold=1-s.warm;
        // Ridges and pools of a cold bog are drawn out from east to west; those of a warm one are round.
        const auto field=[&](Vec q, std::uint32_t k) { return .60*felt(q,74,seed_+k,step)+.30*felt(q,27,seed_+k+1u,step)+.15*felt(q,9.5,seed_+k+2u,step)+.05*felt(q,3.1,seed_+k+3u,step); };
        if (cold>0) f+=cold*field({p.x,p.y*2.6,p.z},40u); if (cold<1) f+=(1-cold)*field(p,50u);
        double up=(.035+.30*open+f)*2.4+(1-seen(74,step))*.8; if (up<0) return std::max(up*1.15,-kDeepest*(1-std::exp(up)));
        up=.40*(1-std::exp(-up/.34)); const double dry=ramp(.05,.22,up), hump=std::max(0.,felt(p,1.25,seed_+60u,step)+.4*felt(p,.46,seed_+61u,step)-.06);
        return up+dry*(.30*cold+.14)*(1-std::exp(-2.4*hump))+.03*felt(p,.17,seed_+62u,step)*dry;
    }
    Spot spot(const Slow& s, Vec d, double step, double h) const {
        const Vec p=d*R_; Spot o; o.height=h; o.share=own(s,p,step); if (earth_ && o.share>0) { const double w=land_->water(d,step); if (std::isfinite(w)) o.share*=ramp(.3,1.6,h-w); }      // lakes and rivers of the map stay
        o.level=s.high-.15; if (o.share<=.04) { o.share=0; return o; }
        o.up=relief(s,p,step); const double bank=ramp(.78,.46,o.share); o.up=o.up<0 ? std::min(o.up+1.9*bank,.35*bank) : o.up+.35*bank;      // a pool is filled in up to the land beside it, no higher: else a step stands along its shore
        o.height=o.share>.42 && o.up<0 ? o.level : mix(h,o.level+std::max(o.up,.02),ramp(.04,.42,o.share)); if (o.share<=.42) o.up=std::max(o.up,.02); return o;
    }
    void paint(const Slow& s, const Spot& o, Vec p, double step, Cover& c) const {
        const auto lin=[](std::uint8_t b) { const double q=b/255.; return q*q; }; const auto byte=[](double q) { return std::uint8_t(std::clamp(q,0.,1.)*255+.5); };
        const double much=ramp(.10,.50,o.share)*(1-c.snow/255.), wood=flooded(s,p), deep=-o.up, cold=1-s.warm, was=c.trees/255., mott=felt(p,16,seed_+70u,step), fine=felt(p,2.1,seed_+71u,step)+.5*felt(p,.6,seed_+72u,step), tone=std::exp(.22*fine+.16*mott); if (much<=0) return;
        if (o.share>.42 && deep>0) {
            const double murk=1-.35*ramp(.1,1.2,deep), bed[3]={mix(.060,.075,s.warm)*tone*murk,mix(.036,.056,s.warm)*tone*murk,mix(.016,.026,s.warm)*tone*murk};
            c.lake=std::uint8_t(std::max(128.,std::ceil(std::clamp(.5+deep/std::max(.05*step,.25),0.,1.)*255))); c.shoal=std::uint8_t(std::clamp(215*std::exp(-deep/.42),0.,254.)+1); c.deep=float(deep); c.flow[0]=c.flow[1]=128; c.froth=0;
            c.murk=byte(Turbid::at({p,deep,0,.35+.6*s.warm,0,seed_,step})*mix(.35,.8,s.warm));      // the water of peat is brown but clear, that of a warm swamp full of mud
            for (int i=0;i<3;++i) c.color[i]=byte(std::sqrt(bed[i])); c.trees=byte(.46*wood); c.sand=c.rock=c.snow=c.grass=c.ice=c.lava=c.soil=c.silt=0; c.wet=255; c.clear=255; c.stone[0]=c.stone[1]=c.stone[2]=0; return;
        }
        // The kinds of peat moss keep to their own heights over the water: green in the hollows, ochre above, wine red on the hummocks; heather and sedge between.
        const double up=std::max(o.up,0.), hue=up+.10*mott+.07*fine, low=ramp(.16,.03,up), red=ramp(.20,.40,hue)*ramp(-.25,.25,value(p,57,seed_+73u)), ochre=ramp(.05,.17,hue)*(1-red), green=1-std::max(red,ochre);
        double k[3];
        for (int i=0;i<3;++i) { const double peat=green*moss_[0][i]+ochre*moss_[1][i]+red*moss_[2][i], lush=mix(moss_[3][i],moss_[4][i],ramp(.1,.4,hue)); static constexpr double mud[3]={.040,.028,.015}; k[i]=mix(cold*peat+s.warm*lush,mud[i],low*mix(.45,.7,s.warm))*tone; c.color[i]=byte(std::sqrt(mix(lin(c.color[i]),k[i],much))); }
        const auto to=[&](std::uint8_t& v, double q) { v=byte(mix(v/255.,q,much)); };
        const double pines=.30*ramp(.24,.42,up)*ramp(.0,.3,value(p,210,seed_+74u)), stand=mix(was*.10+pines*std::min(1.,.4+was),std::max(.52*wood,was*.45),s.warm);
        to(c.trees,stand); to(c.grass,mix(.58+.30*mott,.92,s.warm)*(1-.55*low)*(1-.35*wood*s.warm)); to(c.sand,0); to(c.rock,0); to(c.ice,0); c.soil=byte(std::min(mix(c.soil/255.,.1+.5*low,much),1-c.snow/255.));
        c.wet=std::uint8_t(std::max(double(c.wet),much*mix(170,255,low)+.5)); to(c.clear,1); if (much>.5) c.stone[0]=c.stone[1]=c.stone[2]=0;
        if (o.share>.42) { c.lake=std::uint8_t(std::min(127.,std::clamp(.5+deep/std::max(.05*step,.25),0.,1.)*255)); c.deep=float(std::max(deep,-2.)); }
    }

    std::unique_ptr<Surface> land_; const Ground& ground_; const Vistas* vistas_; std::vector<Vec> keep_; double R_; bool earth_; std::uint32_t seed_=0; int near_=0; mutable const Survey* survey_=nullptr;
    double moss_[5][3]={{.075,.110,.024},{.150,.128,.048},{.135,.052,.030},{.052,.080,.020},{.105,.110,.034}};       // of peat moss in the hollows, over them and on the hummocks; of the green of a swamp, low and high
    std::vector<std::pair<Vec,const Wetland*>> wet_; mutable std::unordered_map<std::uint64_t,Node> nodes_; mutable Node last_[4]; mutable std::uint64_t lastKey_=~0ull, lastKnown_=~0ull;
};

/// The marshes among the layers of a body, null where there are none.
inline const Marsh* marshOf(const Surface* s) { for (;s;s=s->under()) if (const auto* o=dynamic_cast<const Marsh*>(s)) return o; return nullptr; }

/// The nearest marsh to a direction, a dry place beside its water; false: none was met.
inline bool nearestMarsh(const Surface& ground, Vec from, Vec& at, double* heading=nullptr) {
    const auto* m=marshOf(&ground); if (!m) return false; const double R=ground.radius(); from=normalize(from); const Vec a=normalize(cross(std::fabs(from.y)<.9 ? Vec{0,1,0} : Vec{1,0,0},from)), b=cross(from,a);
    const auto near=[&](Vec d, double r, double t) { return normalize(d*std::cos(r/R)+(a*std::cos(t)+b*std::sin(t))*std::sin(r/R)); };
    for (int k=0;k<40000;++k) {        // a spiral whose turns lie farther apart the farther it has come
        const double r=1200*std::sqrt(double(k))*(1+k/1500.); if (r>R*3.1) break; Vec d=near(from,r,k*2.399963229728653); if (m->province(d)<.5) continue; if (m->mire(d).share<.5) continue;
        const Vec x=normalize(cross(std::fabs(d.y)<.9 ? Vec{0,1,0} : Vec{1,0,0},d)), y=cross(d,x); const auto beside=[&](double e, double u) { return normalize(d+x*(e*std::cos(u)/R)+y*(e*std::sin(u)/R)); };
        Vec best=d; double most=0; for (int i=0;i<40;++i) { const Vec p=beside(120*std::sqrt(double(i)),i*2.399963229728653); if (const double s=m->mire(p).share;s>most) most=s, best=p; } if (most<.85) continue; d=best;
        // First beside open water wide enough to look over, then wherever there is any.
        for (int i=0;i<1400;++i) { const bool open=i<1200; const double u=i*2.399963229728653; const Vec p=beside(12*std::sqrt(double(open ? i : i-1200)),u); if (m->mire(p).share<.8 || (open && m->wade(p)>.05) || m->height(p,1)<m->water(p,1)+.12) continue;
            for (int q=0;q<8;++q) { const auto wet=[&](double r) { const Vec w=normalize(p+x*(r*std::cos(q*.785)/R)+y*(r*std::sin(q*.785)/R)); return m->height(w,1)<=m->water(w,1); }; if (wet(9) && (!open || (wet(16) && wet(28)))) { const Vec w=normalize(p+x*(9*std::cos(q*.785)/R)+y*(9*std::sin(q*.785)/R)); at=p; if (heading) { const Vec e=normalize(cross({0,1,0},p)), to=w-p; *heading=std::atan2(dot(to,e),dot(to,cross(p,e)))*180/kPi; } return true; } } }
    }
    return false;
}

} // namespace genesis::planet
