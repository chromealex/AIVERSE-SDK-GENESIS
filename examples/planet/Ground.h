#pragma once
// The ground of a whole planet, from the maps of genesis_globe (docs/globe.md) down to centimetres. No renderer, no JSON,
// no files: the caller fills Look and Maps. The shapes are those of the first viewer (examples/atlas/orbit.js and
// landforms.js), so a planet keeps its face.
//
// Nothing may change when the camera comes closer, details are only added. Every size of relief therefore stands on its
// own lattice, 40 960 m / 2^k wide and fixed to the planet; `step`, the distance between samples, only decides which sizes
// are too fine to be shown.
//
// Two ways lead to the same ground. The edges of a tile and single places are worked out in doubles from the direction
// alone, so neighbours meet. Inside a tile the relief many times wider than the tile is taken at a few nodes and blended,
// and the rest is worked out in floats counted from the tile's middle.
#include "Bands.h"
#include "Bergways.h"
#include "Craters.h"
#include "Ice.h"
#include "Ledges.h"
#include "Noise.h"
#include "Strata.h"
#include "Lavas.h"
#include "Slabs.h"
#include "Wood.h"
#include <string>
#include <functional>
#include <algorithm>
#include <array>
#include <limits>
#include <span>
#include <vector>

namespace genesis::planet {

struct Color { float r=0, g=0, b=0; };               // linear

// What globe.json says.
struct Look {
    double starK=5772, starRad=0;                    // heat of the star and its radius in the sky: hot rock shows its own glow beside such light
    Bands bands;                                    // the climate by latitude, of a planet the model has worked out
    double radiusM=6371000, gravityG=1, rainMm=0, pressurePa=101325, coldC=-19, hotC=36, craterShare=1, crownM=8;
    std::uint64_t seed=0;
    double heat=87;                                  // that comes out of its inside, mW/m2 (Heat.h): whether its volcanoes are at work
    double sandSea=0;                                // the shore of a planet-wide sea of sand, metres: giant dunes, and islands of rock that stand out of them; 0: none
    bool flows=false;                                // all of its rock is the skin of set lava
    bool sea=false, cratered=false, icy=false, canopy=false, herbs=false, mat=false, ferns=false, overcast=false, earth=false;
    bool measuredRelief=false, measuredColor=false, locked=false;
    double cobbles=0;                                // radius of the largest rounded stone, metres; 0: stones are broken rock
    double meltSea=2;                                // cosine of the angle from the star where the shore of a sea of molten rock lies (Melt.h), -1: everywhere; 2: none
    std::string vistas;                              // kinds of places it should have more of, "canyon,buttes" (Vistas.h)
    struct Kept { std::string kind; double lat=0, lon=0, turn=0; std::uint32_t seed=0; };
    std::vector<Kept> kept;                          // those that stay where they are however the rest is dealt out: people live there, a button leads there
    Wood wood;                                       // where canopy
    CrustKind crust;                                 // where icy and without air, or where the whole sea is frozen for good (shell)
    bool shell=false;
    Color soil{.26f,.2f,.13f}, rock{.19f,.18f,.17f}, sand{.42f,.32f,.17f}, leaf, herb, water{.0025f,.011f,.024f};
};
// Height is width x width/2 in metres. Life (trees, herbs, ice) and ground (sand, warmth, tone) are half as wide, three
// bytes a pixel; seen is a measured colour of any width, sRGB, and may be empty. The heights may come packed instead, half the size:
// every worker of a page keeps maps of its own.
struct Fields {
    int width=0, seenWidth=0;
    std::vector<float> height;
    std::vector<std::int16_t> packed;                // of height.bin: steps of 2 m above the sea, of 8 m below it
    std::vector<std::uint8_t> life, ground, seen;
    Tones tones;                                     // instead of `seen`
    bool pictured() const { return !seen.empty() || !tones.tone.empty(); }
    // The differences of height.bin, already out of zlib: the low bytes, then the high ones.
    static std::vector<std::int16_t> heights(std::span<const std::uint8_t> raw,int width) {
        const auto n=std::size_t(width)*std::size_t(width/2);
        std::vector<std::int16_t> h(raw.size()==2*n ? n : 0);
        std::uint16_t last=0;
        for (std::size_t i=0;i<h.size();++i) {
            if (i%std::size_t(width)==0) last=0;
            const unsigned zig=unsigned(raw[i])|unsigned(raw[n+i])<<8;
            last=std::uint16_t(last+std::uint16_t((zig>>1)^(0u-(zig&1u))));
            h[i]=std::int16_t(last);
        }
        return h;
    }
    double high(std::size_t i) const { if (packed.empty()) return height[i]; const int v=packed[i]; return v>0 ? v*2 : v*8; }
    bool whole() const {
        const auto n=std::size_t(width)*std::size_t(width/2);
        return width>=8 && (packed.empty() ? height.size() : packed.size())==n && life.size()==n/4*3 && ground.size()==n/4*3 &&
               (seen.empty() || seen.size()==std::size_t(seenWidth)*std::size_t(seenWidth/2)*3) &&
               (tones.tone.empty() || (tones.whole() && tones.width==seenWidth && tones.height*2==seenWidth));
    }
};

// Measured heights finer than the map: of the Earth, downloaded for the tiles in sight. The answer may depend on the
// direction and the mesh only, never on the tile, or neighbours would not meet.
class Survey {
public:
    static constexpr double dry=-100000;
    struct Place {
        double height=0;                             // metres above the sea; the bed under water; smooth between the measurements
        double water=dry;                            // the level of the sea or the lake here and on its shores, `dry` on land that lies below it behind a dam
        double spacing=30;                           // metres between the measurements; must change smoothly from place to place, or the drawn relief would have a step
        double over=0;                               // metres over the wide mesh of the same survey: more than 0 on spurs, less in the hollows between; 0 where there is but one
        double mud=0;                                // silt in the water of rivers and creeks, 0..1
        // How the height grows to the east and to the north, metres a metre. A survey that knows it saves four questions; not a number: they are asked.
        double east=std::numeric_limits<double>::quiet_NaN(), north=std::numeric_limits<double>::quiet_NaN();
    };
    virtual ~Survey()=default;
    /// The finest spacing a mesh of `step` metres is given; 0 where the map is good enough.
    virtual double spacing(double step) const=0;
    /// False where nothing is at hand: the map stands in.
    virtual bool at(Vec direction,double step,Place&) const=0;
    /// How many times brighter than the colour map the ground was seen here, one on the whole; only a survey that is toned() knows.
    virtual double tone(Vec,double) const { return 1; }
    virtual bool toned() const { return false; }
    /// How many answers were not from what their mesh needs, and how many pieces have come: who keeps a number worked out from
    /// a guess has to work it out again once more is known, or it differs from one worker to another.
    virtual std::uint64_t guesses() const { return 0; }
    virtual std::uint64_t arrivals() const { return 0; }
    /// Switches answers for a draft on or off (Heights::draft()) and says how it was. Who keeps a number for tiles to come asks with drafts off.
    virtual bool sketch(bool) const { return false; }
};

class Ground final : public Surface, private Craters {
public:
    // Tiles of up to `cells` squares a side, a multiple of eight.
    Ground(const Look& look,Fields maps,int cells=128) : look(look), maps(std::move(maps)), largest(cells) {
        R=look.radiusM;
        seed=std::uint32_t(std::uint64_t(double(look.seed))%100003);     // the first viewer reads the seed as a double
        wet=std::clamp(look.rainMm/300,0.,1.);
        const double p=look.pressurePa;
        // How many cells hold a crater, where bowls give way to terraces and peaks, the smallest crater the air lets through.
        crater=look.cratered ? std::clamp(1.15-p/1e5,.12,1.)*(look.rainMm>20 || p>2e4 ? .4 : 1)*look.craterShare : 0;
        terraced=18000*.165/std::max(look.gravityG,.02)*(look.icy ? .15 : 1);
        smallest=3000*std::pow(p/9.2e6,.6)+.4;
        larger=crater>0 && !look.measuredRelief && !look.measuredColor ? 2 : 0; rocky=larger>0;
        airless=p<2000;
        beds=!look.overcast && p>100;               // laid down by water, wind and air: without them craters have ground all to rubble
        bedM=62/std::max(look.gravityG,.4);
        paved=look.overcast && !look.sea && !look.icy && look.coldC>300;   // Venus: slabs of basalt and dark soil (Slabs.h)
        ranged=!look.earth && !look.measuredRelief && !look.measuredColor && !look.sea && !paved && !look.flows && look.sandSea<=0 && R>1e6 && (look.icy || p>2000);      // planets with seas have plates, and those their ranges (Globe.h)
        tallBelt=1500*std::clamp(std::pow(std::max(look.gravityG,.05),-.5),.6,1.7);
        lapse=std::clamp(6.5*look.gravityG,0.,10.);
        const double weak=1/std::max(look.gravityG,.35);
        for (int k=0;k<sizes;++k) light[std::size_t(k)]=std::pow(weak,lerp(.12,.65,ramp(800,20000,wave(k))));   // weak gravity holds higher mountains, but rubble rests at the same angle
        const auto n=std::size_t(cells+3);
        points.resize(n*((n+kLanes-1)/kLanes));
        nodeStates.resize(std::size_t(cells/kLanes+1)*std::size_t(cells/kLanes/kLanes+1));
        nodeValues.resize(std::size_t(cells/kLanes+1)*std::size_t(cells/kLanes+1)*numbers);
        rowValues.resize(std::size_t(cells/kLanes+1)*numbers);
        if (look.earth) loadSeas();
    }
    /// The ice of the sea is no part of the ground: fill() and height() give the bed under it, and deck() and underside() the floes.
    /// Otherwise a mesh has to run from every floe down to the bed, kilometres of it.
    void afloat() { if (!look.sea || floating) return; closeness=packed(); floating=true; }
    /// The ice of the sea at another time of the year, a byte a cell, w x w/2. Instead of the ice of the map; to be set between two calls of fill().
    void frozen(std::vector<std::uint8_t> ice,int w) { if (!floating || ice.size()!=std::size_t(w)*std::size_t(w/2)) return; closeness=std::move(ice); packWidth=w; }
    double radius() const override { return R; }
    double warmth(Vec direction) const override {
        const int w=maps.width/2, h=w/2;
        const int x=std::clamp(int((longitude(direction)+180)/360*w),0,w-1), y=std::clamp(int((90-latitude(direction))/180*h),0,h-1);
        return look.coldC+(look.hotC-look.coldC)*maps.ground[(std::size_t(y)*std::size_t(w)+std::size_t(x))*3+1]/255.;
    }
    double ledged(Vec direction) const override {
        if (look.earth) { double base, west, share; return Strata::at(direction,base,west,share) ? share : 0; }
        if (look.measuredRelief && beds) { double share; return Lavas::at(direction,share) ? share : 0; }
        for (const char* word : {"gorges","canyon","buttes","hoodoos"}) if (look.vistas.find(word)!=std::string::npos) return 1;      // lands that are made of beds
        return 0;
    }
    double sea() const override { return look.sea ? 0 : -std::numeric_limits<double>::infinity(); }
    bool ferns() const override { return look.ferns; }
    double parched() const override { return look.earth ? 1 : 1-.85*std::clamp((look.rainMm-1800)/700,0.,1.); }
    const Look& planet() const { return look; }
    /// Must outlive the ground; to be set between two calls of fill().
    void measure(const Survey* s) { survey=s; }
    /// How much of the land is built over, 0..1: there the small folds that no survey knows were levelled long ago. To be set between two calls of fill();
    /// every mesh step must get the same answer.
    void level(std::function<double(Vec)> built) { built_=std::move(built); }
    /// The level of the water at a place, metres above the radius; -infinity where no water can stand.
    double water(Vec direction,double step) const override {
        Survey::Place q;
        if (!survey || survey->spacing(step)<=0 || !survey->at(normalize(direction),step,q)) return sea();
        return q.water>Survey::dry ? q.water : -std::numeric_limits<double>::infinity();
    }

    double height(Vec direction,double step) const override {
        std::array<Vec,kLanes> d;
        d.fill(normalize(direction));
        State<Exact> s;
        direct(s,d,step);
        return s.coarse[0]+s.fine[0];
    }
    void heights(const std::array<Vec,8>& d,double step,std::array<double,8>& h) const override {
        static_assert(kLanes==8);
        State<Exact> s;
        direct(s,d,step);
        for (int l=0;l<kLanes;++l) h[std::size_t(l)]=s.coarse[l]+s.fine[l];
    }
    const Wood* wood() const override { return look.canopy ? &look.wood : nullptr; }
    bool slabby() const override { return paved; }
    bool drowned(const Vec* q,int n,double* share) const override {
        if (!(look.sandSea>0)) return false;
        for (int i=0;i<n;i+=kLanes) {
            const int m=std::min(kLanes,n-i); std::array<Vec,kLanes> d;
            for (int l=0;l<kLanes;++l) d[std::size_t(l)]=q[i+std::min(l,m-1)];
            State<Exact> s; direct(s,d,30,1);
            for (int l=0;l<m;++l) share[i+l]=s.dunes[l];
        }
        return true;
    }
    double cobbles() const override { return look.cobbles; }
    Climate climate(Vec direction) const override {
        std::array<Vec,kLanes> d;
        d.fill(normalize(direction));
        State<Exact> s;
        direct(s,d,500);
        Climate c{warm(s,Exact(d[0].y),s.coarse+s.fine)[0],s.trees[0],look.earth ? coniferCoast(d[0]) : -1};
        // The map has the warm month; the rest of the year lies as far under it as the model says for this latitude. High land is nearer to its summer (Globe.h).
        if (look.bands.known) {
            const auto y=look.bands.year(look.bands.parallel(d[0])); const double high=std::max((s.coarse+s.fine)[0],0.);
            const double mean=c.warmC-(y.warm-y.mean)-.3e-3*look.bands.lapse*high; c.coldC=mean-(y.mean-y.cold); c.yearC=mean<14 ? mean : std::min(mean,std::max(14.,c.coldC+14));      // 17 is where hot lands begin for the herbarium: there no month is colder than three
        }
        return c;
    }
    /// What the maps say about a place, for whoever puts something there (Vistas.h).
    struct Site { double warmC=0, trees=0, herbs=0, sand=0, ice=0, mountain=0; };
    Site site(Vec direction) const {
        std::array<Vec,kLanes> d;
        d.fill(normalize(direction));
        State<Exact> s;
        direct(s,d,2000);
        return {warm(s,Exact(d[0].y),s.coarse+s.fine)[0],s.trees[0],s.herbs[0],s.sand[0],s.ice[0],s.mountain[0]};
    }
    void fill(const Tile& tile,int n,double* height,Cover* cover) const override {
        if (n<kLanes || n>largest || n%kLanes) return;
        const double step=tile.side(R)/n;
        const int row=n+3, groups=(row+kLanes-1)/kLanes;
        const Frame<Real> frame=blend(tile,n,step);
        const double base=frame.base;
        const IceField<Real> ice(iceKind(),frame,step);
        // The lines of a crust are worked out in doubles where the mesh is fine. Its ridges stand hundreds of metres wide on lines bent by
        // kilometres; in floats two tiles put the same point millimetres apart, and beside the edge they share, which is exact, stood a step.
        static const Frame<Exact> whole{};
        IceField<Exact> lines(iceKind(),whole,step);
        const bool fine=step<.2 && crusted();
        if (fine) { if (!lines.idle()) wide.lay(lines,tile,n,step,R); else wide.off(); }
        const SlabField<Real> slabs(iceKind(),frame,step);
        std::array<Vec,kLanes> d;
        for (int j=0;j<row;++j) {
            if (frame.nodes) rowOfNodes(n,j-1);
            for (int g=0;g<groups;++g) {
                // Groups start at the tile's corner; the border before it and what follows the last cell fill the last one.
                std::array<int,kLanes> at;
                for (int l=0;l<kLanes;++l) at[std::size_t(l)]=g*kLanes+l<=n ? g*kLanes+l : g*kLanes+l==n+1 ? n+1 : -1;
                for (int l=0;l<kLanes;++l) d[std::size_t(l)]=tile.at(double(at[std::size_t(l)])/n,double(j-1)/n);
                Point& p=points[std::size_t(j)*std::size_t(groups)+std::size_t(g)];
                Real dx, dy, dz;
                for (int l=0;l<kLanes;++l) {
                    const Vec q=d[std::size_t(l)];
                    p.n.x[l]=float(q.x); p.n.y[l]=float(q.y); p.n.z[l]=float(q.z);
                    dx[l]=float((q.x-frame.middle.x)*R); dy[l]=float((q.y-frame.middle.y)*R); dz[l]=float((q.z-frame.middle.z)*R);
                }
                const Vec3<Real> P{dx,dy,dz};
                if (frame.nodes) fromNodes(p.s,n,at);
                else start(p.s,d,step,base);
                climb(p.s,frame,P,p.n,step,frame.first,sizes);
                land(p.s,frame,P,step);
                freeze(p.s,ice,P,p.n,base,fine ? &lines : nullptr,d,fine ? &at : nullptr,j-1);
                if (paved) pave(p.s,slabs,P,p.n);
            }
        }
        const auto value=[&](int i,int j) -> std::pair<Point&,int> {     // i, j from -1 to n+1
            const int c=i<0 ? n+2 : i;
            return {points[std::size_t(j+1)*std::size_t(groups)+std::size_t(c/kLanes)],c%kLanes};
        };
        const auto high=[&](int i,int j) { auto [p,l]=value(i,j); return p.s.coarse[l]+p.s.fine[l]; };
        for (int j=-1;j<=n+1;++j) for (int i=-1;i<=n+1;++i) height[(j+1)*row+i+1]=base+double(high(i,j));
        edges(tile,n,step,height);
        if (cover) paint(n,step,height,cover);
    }
    /// The lower side of the floating ice, (n+3)^2 points as in fill(). low: metres from the sea level down to it, minus; there: it ends
    /// where this falls under a half (IceField::Under). high: its upper side at the same places, down the cliff and the ledge to where it
    /// ends. False: no floe over this tile.
    bool underside(const Tile& tile,int n,float* low,float* there,float* high=nullptr) const {
        bool any_=false; const double step=tile.side(R)/n;
        std::fill(there,there+(n+3)*(n+3),-1.f);
        overSea(tile,n,Real(0),[&](const IceField<Real>& ice,const Three<Real>& P,const Three<Real>& up,const Real& h,const Real& share,const std::array<std::size_t,kLanes>& at) {
            const auto i=ice.sea(P,up,share); const auto u=ice.under(i);
            if (high) { const Real top=pick(i.away<=Real(0),most(i.up,Real(.01)),-ledge(i,step)); for (int l=0;l<kLanes;++l) high[at[std::size_t(l)]]=top[l]; }
            const Real sheet=pick(h<u.low,pick(share>Real(0),u.there,Real(0)),Real(0));
            for (int l=0;l<kLanes;++l) { low[at[std::size_t(l)]]=u.low[l]; there[at[std::size_t(l)]]=sheet[l]; any_|=sheet[l]>=.5f; }
        });
        return any_;
    }
    /// The floating ice from above at one place of deck().
    struct Deck {
        float up=0;                                  // metres over the still sea; below it on the ledge that waves leave under the edge of a floe
        float share=0;                               // of the water it covers: about 0 or 1 where the mesh carries the floes, anything between from afar
        float there=0;                               // the ledge ends where this falls under a half
        float bare=0;                                // ice without snow, meltwater
        std::array<float,3> color{};                 // linear, of the ice alone
    };
    /// (n+3)^2 places as in fill(). False: open water all over the tile.
    bool deck(const Tile& tile,int n,Deck* out) const {
        bool any_=false;
        const double step=tile.side(R)/n;
        // Close by the height says where a floe ends (Pack.h). A place without ice, a beach above all, must lie deep under the water then:
        // at zero it was drawn as a floe without a colour, black squares over the shore.
        Deck none_; if (step<.5) none_.up=-2;
        std::fill(out,out+(n+3)*(n+3),none_);
        // Where a step is wider than a floe the ice runs on under the edge of the land, which hides it: a mesh that ends at the last place
        // in the water leaves a dark line of sea along the whole coast, a step wide, and from orbit that is a pixel.
        const Real ashore(step>4 ? float(20+step*.5) : 0);
        overSea(tile,n,ashore,[&](const IceField<Real>& ice,const Three<Real>& P,const Three<Real>& up,const Real& h,const Real& close,const std::array<std::size_t,kLanes>& at) {
            const Real unit(1), none(0);
            auto i=ice.sea(P,up,close);
            i.up*=smooth(0,-1.5,h-ashore);           // no cliff where the ice lies on the beach
            const Real sea=smooth(0,-.3,h-ashore)*pick(close>none,unit,none), young=pick(i.away<=none,none,i.young), cover=most(i.share,young*Real(.9))*sea;
            const Real wide=i.ledge, down=ledge(i,step);
            const Real floe=pick(i.away<=none,unit,none), top=pick(floe>none,most(i.up,Real(.01)),pick(cover>=Real(.5),Real(.012),most(-down,Real(-2))));
            const Real there=pick(floe>none,unit,clamp01(Real(.5)+(wide-i.away)*Real(.25/step)))*sea;
            const auto grey=Three<Real>{Real(.17),Real(.215),Real(.25)}*(Real(.55)+Real(.45)*young), white=IceField<Real>::color(i,Real(0));
            const Real whole=clamp01(i.share/most(cover,Real(.01)));
            auto col=mix(grey,white,whole);
            if (step<=.5) {                          // the ledge goes dark towards its end: the water takes it away without an edge
                const Real on=pick(top<Real(-.005),unit,none), far=smooth(.05,.95,i.away/wide);
                col=mix(col,mix(Three<Real>{Real(.42),Real(.62),Real(.68)},Three<Real>{Real(.006),Real(.05),Real(.075)},far),on);
            }
            const Real bare=most(most(i.bare,i.pond)*whole,Real(.35)*(unit-whole));
            for (int l=0;l<kLanes;++l) {
                auto& o=out[at[std::size_t(l)]];
                o={top[l],cover[l],there[l],bare[l],{col.x[l],col.y[l],col.z[l]}}; if (step<.5 && there[l]<=0) o.up=-2; any_|=cover[l]>.004f || (step<1 && there[l]>.5f);
            }
        });
        return any_;
    }
    /// How deep the upper side of the foot under a floe lies, metres.
    static Real ledge(const IceAt<Real>& i,double step) { return step<.5 ? Real(.015)+Real(kIceLedge)*root(clamp01(i.away/i.ledge)) : i.away*Real(.3); }
    /// Share of the sea under ice at a place, as the map has it.
    double ice(Vec direction) const {
        if (!look.sea) return 0;
        double u, v; onMap(normalize(direction),u,v);
        return floating ? packAt(u,v) : pixels(maps.life,maps.width/2,window(u,v,maps.width/2)).z;
    }

private:
    Look look;
    Fields maps;
    const Survey* survey=nullptr;
    std::function<double(Vec)> built_;
    int largest, larger=0;
    bool floating=false;
    int packWidth=0;                                 // of closeness, 0: that of the map
    std::vector<std::uint8_t> closeness;             // the share of ice on the sea alone, as large as the map of life
    static constexpr double kNamed=1500;             // a mesh of wider steps knows no rock by name
    double bedM=62;                                  // of a bed of rock, metres
    double R=0, wet=0, crater=0, smallest=.4, lapse=6.5;
    std::uint32_t seed=0;
    bool beds=false, paved=false, ranged=false;
    double tallBelt=0;                               // how high a mountain belt lifts the land, metres
    std::array<double,sizes> light{};

    // All that one size of relief hands to the next. Only numbers: nodes are blended field by field.
    template<class F> struct State {
        F coarse, fine;                              // metres, waves above and below 100 m
        F hollow, high, steep, dug, laid, rocks;     // high: near the crests so far; dug: by craters; laid: how fresh the ground is; rocks: the walls of fresh craters
        F dune, lee, dunes;
        F map, ice, trees, herbs, sand, warmth, tone, mountain, fold, inland, deep, rolling, levelled;
        F mud;                                       // silt in the water, 0..1
        F water, finer;                              // the level of the water here; metres between the measurements of a survey, 0 on the map
        F layered;                                   // where beds of rock show
        F table, room;                               // the relief wider than a kilometre, which beds follow; metres the map does not know here
        F strat, bedAt, bedWest;                     // beds of rock known by name (Strata.h): how much they have the say, metres over their level, which of the two columns
        F rim, scarp;                                // metres above the upper edge of a measured slope, and how steep that is
        F patch[6];                                  // patches of colour, from tens of kilometres to a hand; the last: whole countries
        Three<F> slope, before, earlier, bend;       // slopes now, one and two sizes back; how far the ground is pushed aside
        F bedRock, keep;
        F rime;                                      // frost on a crust
        F pack;                                      // share of the sea under ice
        F iced, glaze;                               // ice on it, 2 on water, 1 on land, below zero a crust; Cover::ice
        F slab, glow, sky;                           // paved ground: share of stone, its brightness, the open part of the sky
        Three<F> broad, icing;                       // the slope of the wide relief, the way ice flows; its colour
    };
    static constexpr std::size_t numbers=sizeof(State<Real>)/sizeof(Real);
    struct Point { Three<Real> n; State<Real> s; };
    mutable std::vector<Point> points;
    mutable std::vector<State<Exact>> nodeStates;
    mutable std::vector<float> nodeValues, rowValues;

    /// `each` for groups of eight places of the tile, with the border, where the sea may bear ice: the field of ice, the places, the ground
    /// over the level of the water, the share of ice of the map there (0 on land higher than `ashore`), and where the places stand in an array of (n+3)^2.
    template<class Each> void overSea(const Tile& tile,int n,const Real& ashore,const Each& each) const {
        if (!look.sea || n<kLanes || n>largest || n%kLanes) return;
        const double step=tile.side(R)/n;
        const int row=n+3;
        // The great bergs of the Earth stand in open water; a mesh too coarse to show it leaves it out.
        static thread_local std::vector<BergLane> lanes; lanes.clear();
        if (look.earth && floating && step<900) bergLanes(tile,R,[&](const Vec& v) { return height(v,2000); },lanes);
        const Frame<Real> frame=blend(tile,n,step);
        const IceField<Real> ice(iceKind(),frame,step);
        std::array<Vec,kLanes> d;
        for (int j=0;j<row;++j) {
            if (frame.nodes) rowOfNodes(n,j-1);
            for (int g=0;g<row;g+=kLanes) {
                std::array<int,kLanes> at;                       // groups as in fill(), i=-1 stands in the last
                std::array<std::size_t,kLanes> to;
                Three<Real> P, up;
                for (int l=0;l<kLanes;++l) {
                    const auto k=std::size_t(l);
                    at[k]=g+l<=n+1 ? g+l : -1; to[k]=std::size_t(j*row+at[k]+1);
                    const Vec q=d[k]=tile.at(double(at[k])/n,double(j-1)/n);
                    up.x[l]=float(q.x); up.y[l]=float(q.y); up.z[l]=float(q.z);
                    P.x[l]=float((q.x-frame.middle.x)*R); P.y[l]=float((q.y-frame.middle.y)*R); P.z[l]=float((q.z-frame.middle.z)*R);
                }
                State<Real> s;
                if (frame.nodes) fromNodes(s,n,at);
                else start(s,d,step,frame.base);
                if (!any(s.pack>Real(.004))) continue;
                const Real level=Real(frame.base)-s.water;
                if (any(s.coarse+level>Real(-400))) { climb(s,frame,P,up,step,frame.first,sizes); land(s,frame,P,step); }      // over the deep no hill comes near the surface
                const Real h=s.coarse+s.fine+level; Real share=pick(h<=ashore,s.pack,Real(0));
                for (const auto& w:lanes) { const Vec o=frame.middle*R-w.at; share*=Real(1)-w.open(Three<Real>{P.x+Real(float(o.x)),P.y+Real(float(o.y)),P.z+Real(float(o.z))}); }
                if (any(share>Real(.004))) each(ice,P,up,h,share,to);
            }
        }
    }

    // ----- maps ----------------------------------------------------------------------------------------------------
    struct Window { std::array<int,4> x, y; std::array<double,4> wx, wy, sx, sy; };
    static std::array<double,4> spline(double t) {
        const double s=1-t;
        return {s*s*s/6,(3*t*t*t-6*t*t+4)/6,(3*s*s*s-6*s*s+4)/6,t*t*t/6};
    }
    static std::array<double,4> splineSlope(double t) {
        const double s=1-t;
        return {-s*s/2,(3*t*t-4*t)/2,(-3*s*s+4*s)/2,t*t/2};
    }
    static Window window(double u,double v,int w) {
        const int h=w/2;
        const double a=u*w-.5, b=v*h-.5, x=std::floor(a), y=std::floor(b);
        Window o;
        o.wx=spline(a-x); o.wy=spline(b-y); o.sx=splineSlope(a-x); o.sy=splineSlope(b-y);
        for (int i=0;i<4;++i) {
            o.x[std::size_t(i)]=((int(x)+i-1)%w+w)%w;
            o.y[std::size_t(i)]=std::clamp(int(y)+i-1,0,h-1);
        }
        return o;
    }
    double packAt(double u,double v) const {
        const int w=packWidth ? packWidth : maps.width/2;
        const Window q=window(u,v,w);
        double o=0;
        for (std::size_t j=0;j<4;++j) for (std::size_t i=0;i<4;++i) o+=closeness[std::size_t(q.y[j])*std::size_t(w)+std::size_t(q.x[i])]*q.wx[i]*q.wy[j];
        return o/255;
    }
    /// The ice of the sea from the map of life. There a cell on a shore is a mixture with the land and says nothing about the water, so
    /// a wreath without ice stood round every icy coast: such cells take what the open sea beside them has. Then all is spread over some
    /// sixty kilometres: a map of forty kilometres a cell knows no sharper edge, and what tears it is the noise of IceField::sea().
    std::vector<std::uint8_t> packed() const {
        const int w=maps.width/2, h=w/2;
        const auto at=[&](int x,int y) { return std::size_t(std::clamp(y,0,h-1))*std::size_t(w)+std::size_t((x%w+w)%w); };
        std::vector<float> a(std::size_t(w)*std::size_t(h)), known(a.size()), b(a.size()), c(a.size());
        const auto wide=[&](int y,double cells) { return std::min(int(std::ceil(cells/std::max(std::cos((90-(y+.5)*180/h)*kPi/180),.02))),w/6); };       // as many metres along a parallel
        std::vector<std::uint8_t> dry(a.size());
        for (int y=0;y<h;++y) for (int x=0;x<w;++x) for (int k=0;k<4;++k) dry[at(x,y)]|=maps.high(std::size_t(2*y+(k>>1))*std::size_t(maps.width)+std::size_t(2*x+(k&1)))>0;
        // Means along a row and down a column, twice each: near to a bell.
        const auto spread=[&](std::vector<float>& f,double cells) {
            for (int pass=0;pass<2;++pass) {
                for (int y=0;y<h;++y) {
                    const int r=wide(y,cells); double sum=0;
                    for (int x=-r;x<=r;++x) sum+=f[at(x,y)];
                    for (int x=0;x<w;++x) { c[at(x,y)]=float(sum/(2*r+1)); sum+=f[at(x+r+1,y)]-f[at(x-r,y)]; }
                }
                const int r=std::max(int(cells+.5),1);
                for (int x=0;x<w;++x) for (int y=0;y<h;++y) { double sum=0; for (int k=-r;k<=r;++k) sum+=c[at(x,y+k)]; f[at(x,y)]=float(sum/(2*r+1)); }
            }
        };
        b.assign(dry.begin(),dry.end()); spread(b,2);
        for (std::size_t i=0;i<a.size();++i) { known[i]=b[i]<.02f ? 1.f : 0.f; a[i]=known[i]*float(maps.life[i*3+2])/255; }
        // Wider and wider, until every cell has heard of the open sea.
        std::vector<float> out=a, sure=known;
        for (double cells=2;cells<40;cells*=2) {
            auto x=a, k=known; spread(x,cells); spread(k,cells);
            for (std::size_t i=0;i<a.size();++i) if (sure[i]<.05f && k[i]>.01f) { out[i]=x[i]/k[i]; sure[i]=1; }
        }
        // A computed map knows the water of a shore from the land beside it, the pictures of the Earth do not.
        if (!look.earth) for (std::size_t i=0;i<a.size();++i) if (!dry[i]) out[i]=std::max(out[i],maps.life[i*3+2]/255.f);
        spread(out,1);
        std::vector<std::uint8_t> o(a.size());
        for (std::size_t i=0;i<o.size();++i) o[i]=std::uint8_t(std::lround(std::clamp(double(out[i]),0.,1.)*255));
        return o;
    }
    static Vec pixels(const std::vector<std::uint8_t>& m,int w,const Window& q) {
        Vec o;
        for (std::size_t j=0;j<4;++j) for (std::size_t i=0;i<4;++i) {
            const auto* p=&m[(std::size_t(q.y[j])*std::size_t(w)+std::size_t(q.x[i]))*3];
            o=o+Vec{double(p[0]),double(p[1]),double(p[2])}*(q.wx[i]*q.wy[j]/255);
        }
        return o;
    }
    static Vec pixels(const Tones& m,const Window& q) {
        Vec o;
        for (std::size_t j=0;j<4;++j) for (std::size_t i=0;i<4;++i) o=o+m.at(q.x[i],q.y[j])*(q.wx[i]*q.wy[j]/255);
        return o;
    }
    static void onMap(const Vec& n,double& u,double& v) {
        const double c=std::hypot(n.x,n.z);
        u=(c<1e-9 ? 0 : std::atan2(-n.z,n.x))/(2*kPi)+.5;
        v=.5-std::atan2(n.y,c)/kPi;
    }
    // What the maps say at eight places; heights count from `base`.
    template<class F> void start(State<F>& s,const std::array<Vec,kLanes>& d,double step,double base) const {
        zero(s);
        Exact bx(0), by(0);
        // A drawn map is as smooth as its pixels of 20 km: slow noise bends its lines, so shores get bays and ranges spurs.
        if (!look.measuredRelief) for (int k=0;k<6;++k) {
            const double l=wave(k), w=ramp(1.9,3.6,l/step);
            if (w<=0) break;
            const auto q=noise<true>({0,0,0},scaled(d,k),seed+unsigned(k)*7u+601u).d;
            const Exact a(w*l*(k ? .10 : .07));
            bx+=q.x*a; by+=q.y*a;
        }
        const bool surveyed=survey && survey->spacing(step)>0;
        s.water=F(look.sea ? 0. : Survey::dry); s.mud=F(0);
        using T=std::remove_cvref_t<decltype(s.map.v[0])>;
        std::array<Vec,kLanes> east, north;
        Exact spread, broken, h, rise(0);
        for (int l=0;l<kLanes;++l) {
            const Vec n=d[std::size_t(l)];
            const double c=std::hypot(n.x,n.z), per=ramp(.10,.30,c)/(2*kPi*R);
            double u, v;
            onMap(n,u,v);
            u+=bx[l]*per/std::max(c,.12); v+=by[l]*per*2;
            const Window q=window(u,v,maps.width), half=window(u,v,maps.width/2);
            const auto cell=[&](std::size_t i,std::size_t j) { return maps.high(std::size_t(q.y[j])*std::size_t(maps.width)+std::size_t(q.x[i])); };
            const double h0=cell(1,1);
            double m=0, mm=0, x=0, y=0;
            for (std::size_t j=0;j<4;++j) for (std::size_t i=0;i<4;++i) {
                const double e=cell(i,j)-h0, w=q.wx[i]*q.wy[j];
                m+=e*w; mm+=e*e*w; x+=e*q.sx[i]*q.wy[j]; y+=e*q.wx[i]*q.sy[j];
            }
            const double px=R*2*kPi/maps.width;
            spread[l]=std::sqrt(std::max(mm-m*m,0.)); h[l]=m+h0;
            // An even slope is no mountain range, however high it climbs: on a measured world only what departs from it counts (a third is the spline's own width).
            broken[l]=look.measuredRelief && !look.earth ? std::sqrt(std::max(mm-m*m-(x*x+y*y)/3,0.)) : spread[l];
            double over=0; if (surveyed) {
                Survey::Place q;
                if (measured(n,step,q,x,y,px,c)) {
                    rise[l]=q.height-h[l]-.5*spread[l]; h[l]=q.height;
                    s.water[l]=static_cast<T>(q.water); s.finer[l]=static_cast<T>(q.spacing); s.mud[l]=static_cast<T>(q.mud); over=q.over;
                }
            }
            east[std::size_t(l)]=normalize({n.z+1e-9,0,-n.x}); north[std::size_t(l)]=cross(n,east[std::size_t(l)]);
            const Vec g=east[std::size_t(l)]*(x/(px*std::max(c,.05)))-north[std::size_t(l)]*(y/px);
            s.slope.x[l]=T(g.x); s.slope.y[l]=T(g.y); s.slope.z[l]=T(g.z);
            const Vec life=pixels(maps.life,maps.width/2,half), gr=pixels(maps.ground,maps.width/2,half);
            s.trees[l]=T(life.x); s.herbs[l]=T(life.y); s.ice[l]=T(life.z); s.pack[l]=T(floating ? packAt(u,v) : life.z);
            s.sand[l]=T(gr.x*(1-life.z)); s.warmth[l]=T(gr.y); s.tone[l]=T(gr.z);
            s.coarse[l]=T(h[l]-base);
            if (surveyed && look.measuredRelief && !look.earth && beds && step<kNamed && s.finer[l]>0) {        // the lavas of Mars: their level is the zero of the maps
                double share; if (Lavas::at(n,share)) { s.strat[l]=T(share*ramp(700,350,double(s.finer[l]))); s.bedAt[l]=T(h[l]); s.bedWest[l]=T(over); }
            }
            if (surveyed && look.earth && step<kNamed) { double at, west, share; if (Strata::at(n,at,west,share)) { s.strat[l]=T(share); s.bedAt[l]=T(h[l]-at); s.bedWest[l]=T(west); } }
        }
        s.before=s.earlier=s.broad=s.slope;
        s.map=F(h);
        const F unit(1);
        const F above=s.map-s.water;
        s.inland=look.sea ? pick(s.finer>F(0),unit,smooth(-20,260,above)) : unit;      // measured shores need no calm
        s.deep=look.sea ? smooth(-60,-900,above) : F(0);
        // What is drawn may not reshape what is known: between the pixels the ground hides about as much as it differs from pixel to pixel.
        s.rim=F(rise); s.scarp=root(dot(s.slope,s.slope));
        s.room=pick(s.finer>F(0),root(dot(s.slope,s.slope))*s.finer*F(.5),F(spread)*F(.7))+F(12);
        s.fold=F(smooth(35,520/std::max(look.gravityG,.4),broken))*s.inland;
        if (ranged) {
            const Exact belt=belts(d), up=belt*Exact(tallBelt);
            s.fold=most(s.fold,F(belt)); s.map+=F(up); s.coarse+=F(up); s.rim+=F(up);
        }
        s.mountain=most(s.fold,F(.45*wet)*smooth(500,2200,s.map)*s.inland);
        if (look.measuredRelief && !look.earth) s.mountain=most(s.mountain,F(.6)*smooth(.11,.28,s.scarp));      // a steep flank is gullied though it runs even: in sizes the altimeter could not see
        s.rolling=look.measuredRelief ? F(.2)+F(.8)*F(smooth(4,80,broken)) : unit;      // a plain that was measured flat stays flat
        if (built_ && step<800) for (int l=0;l<kLanes;++l) { using L=std::remove_cvref_t<decltype(s.levelled.v[0])>; s.levelled[l]=L(ramp(.008,.07,built_(d[std::size_t(l)]))); }
        s.high=unit; s.dune=F(.5);
        if (beds) {
            s.layered=F(noise<false>({0,0,0},scaled(d,0),seed+911u).v);
        }
        // Sand seas: the real ones of the Earth, elsewhere where the map has loose sand.
        if (look.earth) {
            F sea(0);
            bool found=false;
            for (int l=0;l<kLanes;++l) for (const Sea& q : seas) if (dot(d[std::size_t(l)],q.middle)>q.reach) found=true;
            if (found) {
                const Exact rough=noise<false>({0,0,0},scaled(d,0),seed+901u).v*Exact(.22)+noise<false>({0,0,0},scaled(d,2),seed+902u).v*Exact(.07);
                for (int l=0;l<kLanes;++l) for (const Sea& q : seas) {
                    if (dot(d[std::size_t(l)],q.middle)<=q.reach) continue;
                    const Vec o=d[std::size_t(l)]-q.middle;
                    const double in=ramp(1.12,.80,std::hypot(dot(o,q.east)/q.e,dot(o,q.north)/q.n)+rough[l]);
                    if (in>double(sea[l])) sea[l]=std::remove_cvref_t<decltype(sea.v[0])>(in);
                }
                s.sand=most(s.sand,sea*(unit-s.ice)*smooth(.45,.1,s.mountain)*mix(unit,dry(s),F(.5)));
            }
        }
        const F field=paved ? F(undae(d)) : unit;
        if (paved) s.sand=most(s.sand,field*F(.7));
        s.dunes=smooth(.25,.62,s.sand)*(unit-s.mountain)*(look.sea ? smooth(8,40,above) : unit)*field;
    }
    /// Mountain belts of a planet of one plate, 0..1. Its crust cannot move aside: it cools, shrinks and is pushed together along long lines, as the
    /// lobate scarps of Mercury and the ridge belts of Venus and of the icy moons are. Between them the plains stay empty. A belt winds, swells
    /// into a highland, thins to a single range and ends; a few short ranges stand apart from them.
    Exact belts(const std::array<Vec,kLanes>& d) const {
        Three<Exact> n; for (int l=0;l<kLanes;++l) { n.x[l]=d[std::size_t(l)].x*R/1e6; n.y[l]=d[std::size_t(l)].y*R/1e6; n.z[l]=d[std::size_t(l)].z*R/1e6; }      // thousands of kilometres
        const auto at=[&](double l, double x, std::uint32_t s) { const Exact k(1/l), o(x); return noise<false>({0,0,0},Three<Exact>{n.x*k+o,n.y*k+o*Exact(.7),n.z*k-o*Exact(.4)},seed+s).v; };
        const auto off=noise<true>({0,0,0},Three<Exact>{n.x*Exact(1/.9)+Exact(.3),n.y*Exact(1/.9),n.z*Exact(1/.9)},seed+961u).d, fray=noise<true>({0,0,0},Three<Exact>{n.x*Exact(1/.21)+Exact(.3),n.y*Exact(1/.21),n.z*Exact(1/.21)},seed+962u).d;
        n=n+off*Exact(.10)+fray*Exact(.022);
        const Exact one(1), wide=smooth(-.45,.55,at(1.3,.2,963u)), there=smooth(-.12,.16,at(2.3,.6,964u)), ragged=at(.16,.1,965u)*Exact(.34)+at(.07,.4,966u)*Exact(.22);
        const auto line=[&](double l, double x, std::uint32_t s) { const Exact v=at(l,x,s); return root(v*v+Exact(1e-6))*Exact(l/1.1); };      // thousands of kilometres from the line, about
        const Exact great=line(3.1,.5,967u)/(Exact(.055)+wide*wide*Exact(.23)), small=line(1.5,.8,968u)/Exact(.05), some=smooth(.12,.34,at(1.1,.9,969u));
        return clamp01(most(smooth(1.15,.35,great+ragged)*there,smooth(1.15,.35,small+ragged)*some*Exact(.8))*(one+at(.35,.7,970u)*Exact(.35)));
    }
    // A place of the survey and its slope, in units of the map's pixels as start() has it.
    bool measured(Vec n,double step,Survey::Place& q,double& x,double& y,double px,double c) const {
        if (!survey->at(n,step,q)) return false;
        if (std::isfinite(q.east) && std::isfinite(q.north)) { x=q.east*px*std::max(c,.05); y=-q.north*px; return true; }
        Survey::Place a, b;
        const double wide=std::max(survey->spacing(step),1.);      // the mesh, not the measurements: two kilometres aside nothing may be at hand
        const Vec e=normalize({n.z+1e-9,0,-n.x})*(wide/R), o=cross(n,e);
        if (survey->at(normalize(n+e),step,a) && survey->at(normalize(n-e),step,b)) x=(a.height-b.height)/(2*wide)*px*std::max(c,.05);
        if (survey->at(normalize(n+o),step,a) && survey->at(normalize(n-o),step,b)) y=-(a.height-b.height)/(2*wide)*px;
        return true;
    }
    template<class F> static F dry(const State<F>& s) { return F(1)-clamp01(s.trees+s.herbs); }
    template<class F> static void zero(State<F>& s) { auto* p=reinterpret_cast<F*>(&s); for (std::size_t i=0;i<numbers;++i) p[i]=F(0); }
    Three<Exact> scaled(const std::array<Vec,kLanes>& d,int k) const {
        Three<Exact> P;
        for (int l=0;l<kLanes;++l) { P.x[l]=d[std::size_t(l)].x*R; P.y[l]=d[std::size_t(l)].y*R; P.z[l]=d[std::size_t(l)].z*R; }
        return turned(k,P)*Exact(1/wave(k));
    }
    struct Sea { Vec middle, east, north; double e, n, reach; };
    std::vector<Sea> seas;
    // Venus has little sand: craters are its only source. The names of the planet hold three fields of dunes: Al-Uzza, Menat and Ningal Undae.
    template<class D> static auto undae(const D& d) {
        static const struct { Vec c; double half; } fields[]={{direction(67.8,90.5),75./6052},{direction(-24.8,339.4),12.5/6052},{direction(9,60.7),110./6052}};
        std::remove_cvref_t<decltype(State<Exact>{}.sand)> o(0);
        for (int l=0;l<kLanes;++l) for (const auto& q : fields) o[l]=std::max(o[l],ramp(1.1,.8,std::acos(std::min(1.,dot(d[std::size_t(l)],q.c)))/q.half));
        return o;
    }
    void loadSeas() {                                // latitude, longitude, half sizes north and east in kilometres
        static constexpr double table[][4]={
            {31,7,200,250},{31,1,120,220},{25,-3,250,350},{27,-6.5,90,220},{27.5,7.5,80,150},{24.8,13,170,180},{27,12.5,70,230},{24.5,21.5,150,180},
            {27,25.7,320,130},{28.5,21.8,200,170},{18,13,200,350},{22,28,150,200},{19.5,-7,250,350},{18.5,-14,120,200},{20,50.5,230,600},{28.3,41,110,200},
            {25,47,280,50},{21.9,58.7,90,45},{30,59.5,120,50},{39.5,59.5,180,350},{42.5,64,200,250},{38.9,83,210,480},{40.3,102.3,110,130},{38.3,104.5,90,100},
            {45.2,87.5,120,230},{27,70.8,230,180},{-24.5,15.2,190,60},{-25.5,20.5,250,200},{-25,137.3,230,180},{-21,125,200,350},{-28.5,128.5,200,380},{-24.5,125.5,130,200},
            {32,-114.3,45,60},{32.9,-106.3,20,12},{37.75,-105.55,9,9},{-5.9,-80.7,60,40}};
        for (const auto& s : table) {
            const Vec c=direction(s[0],s[1]), e=normalize({c.z,0,-c.x});
            seas.push_back({c,e,cross(c,e),s[3]/6371,s[2]/6371,std::cos(std::max(s[2],s[3])/6371*1.6)});
        }
    }

    // ----- relief --------------------------------------------------------------------------------------------------
    // A dune from trough (0) to crest (1): the back steepens to the crest, the slip face is straight down to a short foot.
    template<class F> static F profile(const F& p,const F& slip) {
        const F up=F(1)-slip, a=p/up, b=(F(1)-p)/slip;
        return pick(p<up,a*a*(F(2.2)-F(1.2)*a)*F(.55)+a*a*a*F(.45),pick(b<F(.25),b*b*F(16./7),b*F(8./7)-F(1./7)));
    }
    template<class F> struct Waves { F height, seen, lee; };
    // Crests run along whole numbers of cells, so they do not break between tiles; slow noise bends them and lets them die
    // out. One wind rules, the others blow only where it would blow into the ground.
    template<class F> Waves<F> waves(const Frame<F>& f,int k,const Three<F>& P,const Three<F>& n,double tall,double step,const F* thin=nullptr) const {
        const double l=wave(k), face=tall*1.9/l;
        const Three<F> x=lattice<F>(f.plain[std::size_t(k)],k,P), m=turned(k,n);
        const F wide=value(f,k-2,P,seed+931u+unsigned(k)), near=value(f,k-1,P,seed+941u+unsigned(k)), unit(1), zero(0);
        const F bend=wide*F(1.15)+near*F(.42), lift=clamp(F(.68)+near*F(.75)+wide*F(.45),F(.06),F(1.35));
        const F along[3]={x.x,x.y,x.z}, tilt[3]={unit-m.x*m.x,unit-m.y*m.y,unit-m.z*m.z};
        F q[3], total(0);
        for (int i=0;i<3;++i) {                      // to the power of forty
            const F a=most(tilt[i],zero), a2=a*a, a4=a2*a2, a8=a4*a4, a16=a8*a8;
            q[i]=a16*a16*a8*F(i==0 ? 1 : i==1 ? .02 : .0004)+F(1e-7);
            total+=q[i];
        }
        // The draa of a sea of sand are not of one make. Over a hundred kilometres the wind has another direction; where sand is short a row falls apart into sickles,
        // whose low ends run ahead of the middle; and where winds come from all sides arms meet in stars, the highest dunes there are.
        F far(0), broken(0), star(0), body=lift;
        if (thin) {
            const F broad=value(f,sizes+1,P,seed+981u); far=value(f,sizes,P,seed+982u)*F(6.5)+value(f,1,P,seed+983u)*F(1.6); star=smooth(.16,.40,broad+value(f,0,P,seed+984u)*F(.35));
            broken=*thin*(unit-star); body=lift*mix(unit,smooth(-.05,.42,value(f,k,P,seed+988u)+near*F(.35))*F(1.3),broken); body=body*mix(unit,F(.55)+F(.9)*smooth(-.4,.5,value(f,0,P,seed+985u)),unit-star);
        }
        const F ahead=broken*F(.42)*(unit-clamp01(body*F(1.4)));
        Waves<F> o{zero,zero,zero};
        for (int i=0;i<3;++i) {
            const F share=q[i]/total, w=share*smooth(.02,.03,share);
            if (!any(w>zero)) continue;
            const F p=fract(along[i]+(i==1 ? -bend : bend)+far-ahead), slip=clamp(most(F(face)*body,F(step*3/l))*root(most(tilt[i],F(.05))),F(.02),F(.45));
            o.seen+=w*profile(p,slip)*body;
            o.lee+=w*most(smooth(unit-slip*F(thin ? 3.6 : 1.4),unit-slip,p),unit-smooth(0,.10,p))*least(body*F(2),unit);
        }
        if (thin && any(star>zero)) {
            // Crests of two winds that wander on their own, with two like sides each; where they cross stands the top and arms run down from it.
            const auto crest=[&](std::uint32_t id) { const F v=noise<false>(f.plain[std::size_t(k)].c,x,seed+id).v+near*F(.12), a=root(v*v+F(.0004)); return most(unit-a*F(1.9),zero); };
            const F a=crest(986u), b=crest(987u), arms=(a*a+b*b)*F(.36)+a*b*F(.75), high=arms*(F(.75)+F(.5)*lift);
            o.seen=mix(o.seen,high,star); o.lee=o.lee*(unit-star);
        }
        o.height=o.seen*F(tall);
        return o;
    }
    // Rock that the sand has not covered: islands from forty kilometres down to some hundreds of metres, steep at the shore and flat above. The beds of land()
    // cut their flanks into walls. Every size bends the shore of the wider ones.
    template<class F> void skerries(State<F>& s,const Frame<F>& f,const Three<F>& P,const Three<F>& n,double step) const {
        const F unit(1), zero(0);
        F v(0); Three<F> g{zero,zero,zero};
        double much=1;
        for (int k=0;k<6;++k,much*=.52) {
            const double shown=much*ramp(1.9,3.6,wave(k)/step); if (shown<=0) break;
            const Noise<F> q=noise<true>(f.plain[std::size_t(k)].c,lattice<F>(f.plain[std::size_t(k)],k,P),seed+971u+unsigned(k)*7u);
            v+=q.v*F(shown); g=g+back(k,q.d)*F(shown/wave(k));
        }
        // The shore is torn: tongues of sand run out into the desert, bays of gravel come in, and in the midst of the sand lie bare pans.
        const F ragged=value(f,sizes,P,seed+991u)*F(.55)+value(f,0,P,seed+992u)*F(.38)+value(f,1,P,seed+993u)*F(.24)+value(f,2,P,seed+994u)*F(.13);
        const F bare=smooth(.30,.52,value(f,0,P,seed+995u)*F(.8)+value(f,1,P,seed+996u)*F(.45)+value(f,2,P,seed+997u)*F(.2));
        s.dunes=(unit-s.mountain)*smooth(.12,.85,s.sand+ragged*F(4)*s.sand*(unit-s.sand))*(unit-bare); s.sand=least(s.sand,s.dunes*F(.75)+s.sand*F(.25));
        // They come in archipelagos: over wide stretches there is nothing but sand.
        const F rare=value(f,sizes,P,seed+965u), t=clamp01((v-F(.50)+rare*F(.35))*F(1/.15)), up=t*t*(F(3)-F(2)*t), tall=F(330)+F(220)*value(f,1,P,seed+966u), on=s.dunes*F(1/std::max(look.gravityG,.4));
        s.coarse+=up*tall*on;
        s.slope=s.slope+(g-n*dot(g,n))*(F(6/.15)*t*(unit-t)*tall*on);
        s.dunes*=unit-smooth(0,.45,t); s.sand*=unit-F(.9)*smooth(0,.6,t);
    }
    // Sizes of relief from k0 up to k1, each on the slopes the last one left. P counts from the frame's middle.
    template<class F> void climb(State<F>& s,const Frame<F>& f,const Three<F>& P,const Three<F>& n,double step,int k0,int k1) const {
        const F unit(1), zero(0);
        struct Spot { int k; std::uint32_t s; int patch; double much; };
        static constexpr Spot spots[]={{0,28,0,1},{1,29,0,.7},{2,30,0,.6},{3,31,0,.5},{4,31,1,1},{5,32,1,.5},{6,33,1,.3},{8,34,2,1},{9,35,2,.6},{10,36,2,.4},
                                       {12,37,3,1},{13,38,3,.7},{14,39,3,.5},{16,40,4,1},{18,41,4,.7}};
        const bool known=look.measuredColor && !look.earth;      // over a photograph spots gain their contrast over four levels, or the tiles that first carry them stand out as squares
        for (const Spot& q : spots) {
            const double shown=known ? std::clamp(std::log2(wave(q.k)/step/2)/4,0.,1.) : ramp(2,4,wave(q.k)/step);
            if (q.k>=k0 && q.k<k1 && shown>0) s.patch[q.patch]+=value(f,q.k,P,seed+q.s)*F(q.much*shown);
        }
        if (k0==0 && !f.nodes) s.patch[5]=value(f,sizes,P,seed+26u)+F(.7)*value(f,sizes+1,P,seed+27u);
        if (!any(s.deep<unit)) return;
        const F mt=s.mountain, wild=F(wet)+mt;
        // Lava, dust and rubble run down the measured slopes of Mars in streams narrower than the altimeter could see.
        const F stream=survey && look.measuredRelief && !look.earth && !airless ? pick(s.finer>zero,smooth(.025,.07,s.scarp)*(unit-F(.8)*s.sand)*(unit-s.ice),zero) : zero;
        const bool streams=any(stream>zero), ribs=!look.earth && any(s.strat>zero);
        const bool ranges=any(mt>zero), running=any(wild>F(.15)) || streams, sandy=any(s.dunes>zero) || (look.sandSea>0 && any(s.sand>zero));
        if (k0==0 && !f.nodes) for (int k=sizes;k<sizes+larger;++k) {    // craters between the pixels of the map and the first size, where no spacecraft has measured the ground
            const double l=wave(k);
            const auto c=craters(f.plain[std::size_t(k)].c,lattice<F>(f.plain[std::size_t(k)],k,P),turned(k,n),seed+unsigned(k-sizes)*7u+401u,F(crater)*(unit-s.ice),l,step);
            const F on=(unit-F(.85)*s.laid)*(unit-s.deep);
            s.coarse+=c.height*F(l)*on; s.dug+=c.height*F(l)*on; s.hollow+=c.tone*on; s.laid=most(s.laid,c.laid); if (rocky) s.rocks=most(s.rocks*(unit-c.laid),c.wall);
        }
        if (look.sandSea>0 && k0==0 && !f.nodes && any(s.sand>zero)) skerries(s,f,P,n,step);
        for (int k=k0;k<k1;++k) {
            const double l=wave(k), shown=ramp(1.9,3.6,l/step);
            if (shown<=0) break;
            const F w=F(shown)*unknown(s,l), chute=ribs ? mix(w,F(shown)*(F(1)-smooth(1.6,3.4,F(l)/most(s.finer,unit))),s.strat) : w;      // a stereo camera tells folds apart that are some points wide, and the chutes of a wall are narrower
            const std::uint32_t id=seed+unsigned(k)*7u;
            const auto& from=f.pushed[std::size_t(k)];
            const Three<F> x=lattice<F>(from,k,P+s.bend);
            const Noise<F> nz=noise<true>(from.c,x,id);
            const Three<F> dn=back(k,nz.d);
            // Plains roll, ranges are rough: the big folds carry the height, their flanks are finer and calmer, crests are
            // broken rock, valleys are filled. Fields of sand and ice are smooth at small sizes.
            const double small=ramp(400,20,l), rough=k<4 ? .215 : k==4 ? .18 : k==5 ? .145 : k==6 ? .12 : k<9 ? .10 : .09+.05*small;
            const F calm=unit-s.ice*(unit-F(.8)*mt);
            F slope;
            if (l<1) slope=F(.022*l)*(unit-F(.75)*s.ice)+F(.004);
            else {
                const F range=F(rough)*mix(unit,F(.30)+F(.80)*s.high,F(ramp(1,5,k)));
                const F plain=mix(F(.0085),F(.017),F(small)*(unit-F(.6)*s.sand))*mix(s.rolling,unit,F(small));
                slope=mix(plain,range,k<4 ? mix(s.fold,mt,F(k*.25)) : mt)*(F(.45)+F(.55)*calm)*F(airless ? 1.25 : 1);
                // What broke off lies where it stopped: a wall and a floor that no survey saw are rough at every size, smooth as clay only where they are old.
                if (rocky) slope+=(s.rocks*F(.085)+s.laid*F(.018))*F(ramp(6000,2000,l));
            }
            const F quiet=unit-s.levelled*F(.965*ramp(1500,450,l));
            // Rubble rests at some 35 degrees: on a slope as steep nothing more is piled up, and no crater keeps its rim.
            const F lean=root(dot(s.slope,s.slope)), rest=F(1)-F(.75)*smooth(.5,1.1,lean);
            const F tilt=slope*rest*w*F(light[std::size_t(k)])*mix(F(.45),unit,s.inland)*(unit-s.deep)*quiet;
            F v=nz.v;
            Three<F> dv=dn;
            if (ranges && l>30) {                    // folds with a crest a little worn: the gullies need a slope without jumps
                const F sv=root(v*v+F(.004)), q=unit-sv*F(1.9), much=mt*F(.8);
                dv=mix(dn,dn*(v/sv*F(-1.5)),much);
                v=mix(v,q*F(.8)-F(.35),much);
                s.high=mix(s.high,clamp01(q*F(1.35))*(F(.35)+F(.65)*s.high),w*F(ramp(24000,9000,l)));
            }
            F add=v*tilt*F(l);
            s.slope=s.slope+(dv-n*dot(dv,n))*tilt;
            if (k<2) s.bend=s.bend+dn*F(l*.05);
            // Gullies: water, or falling rock, carves stripes down the slope of two sizes back.
            if (running && l<24000 && l>24) {
                const F turn=root(dot(s.earlier,s.earlier));
                F cut=smooth(.012,.32,root(dot(s.slope,s.slope)))*smooth(0,.03+.32*ramp(400,2400,l),turn)*smooth(.15,.45,wild)*F(lerp(.35,1,wet))*(unit-F(.7)*s.ice*(unit-F(.7)*mt))*(unit-F(.8)*s.sand)
                    *mix(unit,F(.25)+F(1.1)*smooth(-.30,.35,nz.v),mt)*(unit-F(.55*ramp(1500,150,l))*mt);
                if (survey) cut*=pick(s.finer>zero,mix(F(.6)*smooth(-.05,.45,nz.v),F(.8+1.0*ramp(130,300,l))*smooth(-.5,.3,nz.v),look.earth ? zero : s.strat*smooth(.25,.5,s.scarp)),unit);      // a measured flank turns too little to break the stripes up: here and there, not a comb; the walls of Mars are ribs and chutes all over
                // None in the deep: there the whole of this is skipped where no lane needs it, and a tile's edge would hang on who shares its lanes.
                cut*=(unit-s.deep)*quiet*(unit-(ribs ? F(.8)-F(.55)*s.strat : F(.8))*smooth(.7,1.3,root(dot(s.slope,s.slope))));      // the flanks of a gully rest too
                F flow(0);
                if (streams && l<1200) flow=stream*smooth(.02,.06,turn)*smooth(-.55,.35,nz.v)*F(ramp(1200,600,l)*lerp(.018,.030,small))*rest*quiet*w;
                if (any(cut>zero) || any(flow>zero)) {
                    const Three<F> side=cross(n,s.earlier*(unit/(turn+F(1e-5))));
                    const auto st=stripes(from.c,x,turned(k,side),1.35,id+3u);
                    const F deep=cut*chute*F(.052*(1-.4*ramp(600,3000,l))*light[std::size_t(k)])*s.inland+flow;
                    add+=deep*F(l)*(st.c-F(.35*ramp(2200,600,l)));     // wide ones do not lower the land between them: a crest, where they end, stood out as a blade
                    s.slope=s.slope-side*(st.s*deep*F(6.8));
                    s.hollow+=cut*st.c*w*F(.16*ramp(12000,300,l));
                }
            }
            if (crater>0 && l>1.5 && l*.2>step*.45) {
                const double share=crater*ramp(smallest,smallest*6,l);
                const double young=look.pressurePa<100 || !look.measuredRelief ? 0 : ramp(200,1200,l);      // ground that was measured smooth is young, as the lava of Tharsis is: few craters
                if (share>.004) {
                    const auto c=craters(from.c,x,turned(k,n),id+5u,F(share)*unknown(s,l*.3)*mix(unit,F(.06)+F(.94)*smooth(.004,.06,s.fold),F(young))*(unit-F(.75)*s.sand)*(unit-s.ice),l,step);
                    const F on=(unit-F(.85)*s.laid)*smooth(.95,.45,lean)*(unit-s.deep)*(look.earth ? unit : unit-F(.9)*s.strat*smooth(.22,.45,s.scarp)), high=c.height*F(l)*on;
                    add+=high; s.dug+=high; s.hollow+=c.tone*on; s.laid=most(s.laid,c.laid); if (rocky) s.rocks=most(s.rocks*(unit-c.laid),c.wall);
                }
            }
            if (paved && k==5) {
                // The plains of Venus are wrinkled: low arches 1.25 km wide and some 13 km apart (Kreslavsky and Basilevsky 1998, mean of 30 places).
                // Where each one runs is drawn, and so is its height, some tens of metres: no altimeter could see it.
                const auto& wide=f.pushed[2];
                const Noise<F> c=noise<true>(wide.c,lattice<F>(wide,2,P+s.bend),seed+951u);
                const Three<F> g=back(2,c.d), flat=g-n*dot(g,n);
                const F fall=root(dot(flat,flat)+F(.12)), t=c.v/fall*F(wave(2)/625), in=most(unit-t*t,zero);
                const F tall=F(52)*smooth(-.35,.35,value(f,1,P,seed+952u))*smooth(.35,.9,fall)*(unit-most(mt,s.fold))*(unit-s.dunes)*F(shown);      // round a hilltop of the noise no ring
                const F up=in*in*tall;
                s.slope=s.slope-flat*(t*in*tall*F(4./625)/fall);
                add+=up; s.hollow+=up*F(.004);
            }
            if (sandy && paved && k==7) {            // Venus: rows some hundreds of metres apart, as the radar saw them; how high they are nobody has measured
                const Waves<F> d=waves(f,k,P,n,l*.03,step);
                add=add*(unit-F(.85)*s.dunes)+d.height*s.dunes*w; s.lee=most(s.lee,d.lee*s.dunes); s.hollow+=(d.seen-F(.4))*F(.25)*w*s.dunes;
            }
            // On a sea of sand one size more: draa five kilometres apart and 350 m high, the best formed 470, as the tallest of the Earth in Badain Jaran.
            const bool draa=look.sandSea>0; const F thin=draa && k==3 ? unit-smooth(.35,.95,s.dunes) : zero;
            if (sandy && !paved && (k==5 || k==7 || k==9 || (draa && k==3))) {   // giant dunes, dunes on their backs, low ones on those; nothing stands on a slip face
                const Waves<F> d=waves(f,k,P,n,l*(k==3 ? .068 : k==5 ? (draa ? .062 : .100) : k==7 ? (draa ? .055 : .072) : .034),step,draa && k==3 ? &thin : nullptr);
                const F supply=draa && k==3 ? smooth(.02,.40,s.dunes) : k==5 && !draa ? s.dunes : s.dunes*mix(F(.25),unit,s.dune)*(unit-s.lee);
                add=add*(unit-F(.85)*s.dunes)+d.height*supply*w;
                if (k==(draa ? 3 : 5)) s.dune=clamp01(d.seen);
                s.lee=most(s.lee,d.lee*s.dunes);
                s.hollow+=(d.seen-F(.4))*F(.25)*w*supply;
            }
            s.earlier=s.before; s.before=s.slope;
            if (l>20) s.steep=root(dot(s.slope,s.slope));
            if (l>100) s.coarse+=add; else s.fine+=add;
            if (k<6) { s.broad=s.slope; s.table=s.coarse-s.dug; }
        }
    }
    // Known beds of rock on a measured slope (Strata.h). The survey has the walls and shelves of whole rocks and rounds everything smaller than its step: joints that
    // cut a wall into pillars push it to and fro in the plan, then every bed keeps its height and gives its fall to a wall in its hard upper part and to rubble below.
    // Nothing breaks off: a bed ends at the height where the next begins, whatever its shape, and all that differs from rock to rock is mixed over some metres.
    template<class F> void ledges(State<F>& s,const Frame<F>& f,const Three<F>& P,double step) const {
        const F unit(1), zero(0), lean=s.scarp, high=look.earth ? unit : smooth(-150,110,s.bedWest+F(150)*value(f,5,P,seed+1141u)+F(150)*value(f,7,P,seed+1142u)-F(130)*s.hollow), on=s.strat*smooth(.20,.50,lean)*high; if (!any(on>zero)) return;      // on Mars rock stands on the spurs, rubble fills the hollows
        F y=s.bedAt+(s.coarse+s.fine*F(look.earth ? 1 : .2)+F(f.base)-s.map), hard(0), joint(0);      // gentler walls: a bump that reached the next bed grew into a pillar, so there it rides on the beds
        for (int l=0;l<kLanes;++l) if (on[l]>0) { using T=std::remove_cvref_t<decltype(y.v[0])>; if (!look.earth) { hard[l]=T(Lavas::hard(double(y[l]))); joint[l]=T(.45); continue; } hard[l]=T(Strata::soft(y[l],s.bedWest[l],5,[](int k) { return Strata::kRocks[std::size_t(k)].hard; })); joint[l]=T(Strata::soft(y[l],s.bedWest[l],5,[](int k) { return Strata::kRocks[std::size_t(k)].joint; })); }
        F aside(0), deep(0);
        for (int k=9;k<sizes;++k) {                  // eighty metres to a hand
            const double l=wave(k), w=ramp(5,9,l/step); if (w<=0 || l<3) break;
            const F v=value(f,k,P,seed+1101u+unsigned(k)), cut=F(.30)-root(v*v+F(.0025)), much=F(w*l*(k<12 ? .34 : .24))*(k==9 ? unknown(s,l*.6) : unit);
            aside+=cut*much; deep+=smooth(.10,.0,root(v*v+F(1e-6)))*F(w*(k<12 ? .30 : .12));
        }
        const F was=y; y+=least(lean,F(2.2))*aside*joint*on*F(-1);
        // Rubble lies over the beds of a slope here and there, so no ledge runs on for ever; a wall is bare.
        F bare=unit; if (look.earth && step<20) { const F q=value(f,9,P,seed+1131u)+F(.7)*value(f,11,P,seed+1132u)+F(.4*ramp(2,4,wave(13)/step))*value(f,13,P,seed+1133u); bare=most(smooth(-.22,.30,q),smooth(.9,1.6,lean)); }
        if (!look.earth) bare=most(smooth(-.75,-.10,value(f,7,P,seed+1131u)+F(.35)*value(f,9,P,seed+1132u)),smooth(.9,1.6,lean));      // in wide patches: small ones cut a bed of tens of metres into cones
        F wall(0), foot(0);
        for (int q=look.earth ? 0 : -2;q<3;++q) {
            const double thick=q==-2 ? 165 : q<0 ? 52 : q==0 ? 17 : q==1 ? 4.3 : .9, shown=look.earth ? ramp(5,9,thick/step) : ramp(5,22,thick/step); if (shown<=0) break;      // the ledges of Mars hang on gentler slopes: a mesh needs more points for one
            F lift, face, low;
            for (int l=0;l<kLanes;++l) {
                using T=std::remove_cvref_t<decltype(y.v[0])>; lift[l]=face[l]=low[l]=T(0); if (!(on[l]>0)) continue;
                const Ledge o=Ledge::of(double(y[l]),thick,q,double(hard[l]),q<=0 ? .7 : 1.1,double(lean[l]),look.earth ? step : 1.7*step); lift[l]=T(o.lift); face[l]=T(o.face); low[l]=T(o.foot);
            }
            const F w=F(shown*(q<=0 ? .85 : q==1 ? .75 : .6))*on*bare*(q<=0 ? unit : unit-F(q==1 ? .35 : .5)*wall); y+=lift*w; wall=most(wall,face*w); foot=most(foot,low*w);
        }
        s.fine+=y-was; s.bedRock=most(s.bedRock,wall*F(.95)); s.hollow+=(deep*joint*F(.8)-foot*F(.30))*on; s.keep=s.keep*(unit-on*wall);
    }
    // What the finished relief decides: beds of rock, valley floors, woods.
    template<class F> void land(State<F>& s,const Frame<F>& f,const Three<F>& P,double step) const {
        const F unit(1), zero(0), h=s.map-s.water, base(f.base), level=base-s.water, drawn=pick(s.finer>zero,zero,unit);     // from here on heights count from the water
        const bool open=any(drawn>zero);
        // Beds lie flat; the land between them is their tops, the way down a wall and the rubble under it. They follow the relief wider than a
        // kilometre and carry the finer one on their backs: a bed counted from the finished ground made a pillar of every bump that reached the next.
        if (beds && open) {                          // measured cliffs stand by themselves
            const F lean=root(dot(s.broad,s.broad));
            F flat=drawn*(unit-smooth(0,.35,s.dunes))*dry(s)*(unit-s.ice)*(unit-s.mountain)*(unit-smooth(0,1,s.deep));
            if (look.sea) flat*=smooth(20,90,h);
            flat*=smooth(.02,.10,lean);                          // no escarpment runs over level ground
            if (any(flat>zero)) flat*=smooth(-.12,.22,s.layered+F(.15)*s.mountain);
            if (any(flat>zero)) {
                // One thickness for the whole planet: where it changed with the place, kilometres of height above the first bed made the walls of plains follow that change.
                const F thick(bedM), wavy=lean*(F(1100)*value(f,3,P,seed+920u)+F(450)*value(f,4,P,seed+921u)+F(200)*value(f,5,P,seed+917u)+F(55)*value(f,7,P,seed+913u)+F(14)*value(f,9,P,seed+914u));      // spurs and bays; less than the slope, or islands would part from the wall
                flat*=least(s.room*F(2)/thick,unit);
                F y, bed;
                for (int l=0;l<kLanes;++l) {
                    using T=std::remove_cvref_t<decltype(y.v[0])>;
                    const double a=(f.base+double(s.table[l])+double(wavy[l]))/bedM, b=std::floor(a);
                    y[l]=T(a-b); bed[l]=T(b);
                }
                // A wall leans at some 50 degrees and rubble at 30, whatever the slope of the land; a hill that only just reaches the next bed gets no needle.
                const F tilted=root(lean*lean+F(.02*.02));
                F e=clamp(tilted*most(F(.5),F(step*2.5)/thick),F(.004),F(.26));
                const F t0=clamp01(unit-e*F(3.6)), low=F(.10)*least(t0*F(5),unit), foot=low*y/most(t0,F(1e-3));
                const F rubble=mix(low,F(.46),(y-t0)/most(unit-e-t0,F(1e-3))), cliff=mix(F(.46),unit,(y-unit+e)/e);
                // Some beds are hard, most are not, and none is hard all the way: its wall dies out and rises again.
                const F hard=smooth(.58,.82,one<F>(hash(cells(bed),Bits(17u),Bits(3u),915u))+F(.42)*value(f,4,P,seed+918u)+F(.22)*value(f,6,P,seed+919u));
                const F up=mix(y,pick(y<t0,foot,pick(y<unit-e,rubble,cliff)),hard);
                s.coarse+=(up-y)*thick*flat;
                e*=most(hard,F(.02));
                const F wall=smooth(unit-e*F(1.3),unit-e*F(.8),y)*flat;
                s.bedRock=wall*F(.9);
                s.hollow-=F(.35)*flat*smooth(t0,unit-e*F(.999),y)*(unit-wall);
            }
        }
        // Measurements hundreds of metres apart make a ramp of a scarp. Its rock stands in one wall below the upper edge, rubble hides the rest.
        if (beds && any(s.finer>F(200))) {
            const F lean=s.scarp, on=smooth(200,450,s.finer)*smooth(.12,.30,lean)*(unit-smooth(.35,.75,s.mountain))*(unit-s.ice)*(unit-smooth(0,.35,s.dunes));
            if (any(on>zero)) {
                const F tall=least(s.room*F(1.4),F(170))*on, wide=most(tall*lean/most(F(1.25)-lean,F(.4)),lean*F(step*2.5))+unit;
                const F t=clamp01(F(.5)+(s.rim+lean*(F(150)*value(f,6,P,seed+915u)+F(50)*value(f,8,P,seed+916u)))/wide);
                s.coarse-=tall*(unit-t);                     // the edge itself keeps its height, or crests would get horns
                s.bedRock=smooth(0,.25,t)*smooth(1,.75,t)*on;
            }
        }
        if (any(s.strat>zero)) ledges(s,f,P,step);
        // Rivers drain the land: hollows above the sea fill up to a flat floor, they are not holes down to it.
        if (look.sea && open) {
            const F floor=drawn*smooth(12,90,h)*least(h*F(.45),h-F(8));
            if (any(floor>zero)) {
                const F q=s.coarse+(level-floor), m=F(6)+F(.10)*planet::size(h-floor);
                // Only what is filled in, as a small number of its own: taken from heights above the sea, floats round it to a millimetre on a mountain of ten
                // kilometres, and close by every such step ran along the slope as a dark line.
                const F far=root(q*q+m*m), fill=pick(q>zero,F(.5)*m*m/(far+most(q,zero)),F(.5)*(far-q));
                s.coarse+=fill*smooth(0,12,floor);
            }
        }
        // Woods: groves and glades of three sizes, more trees in hollows and along rivers, fewer on steep ground.
        if (look.canopy && any(s.trees>F(.02)) && any(s.deep<unit)) {
            const int k=int(std::clamp(std::floor(std::log2(widest/(std::clamp(look.crownM,2.,20.)*1.7))+.5),0.,24.));
            F grove(0);
            double lost=0;
            for (int j=6;j>=2;j-=2) {
                const int q=std::max(k-j,0);
                const double a=j==6 ? .55 : j==4 ? .50 : .38, w=ramp(2,4.5,wave(q)/step);
                const auto& from=f.pushed[std::size_t(q)];
                if (w>0) grove+=F(a*w)*noise<false>(from.c,lattice<F>(from,q,P+s.bend),77u+unsigned(j)).v;
                lost+=a*(1-w)*.35;
            }
            F moist=clamp(s.hollow*F(-.45),F(-.12),F(.30));
            if (look.sea) { const F r=(s.coarse+level-h*F(.55))/(F(10)+F(.06)*h); moist+=drawn*F(.28)*exp2(least(r*r,F(40))*F(-1.4427))*smooth(12,60,h); }
            const double e=.16+lost;
            s.keep=(smooth(-e,e,grove+(s.trees-F(.42))*F(1.25)+moist)*mix(F(.5),unit,s.trees)*(unit-smooth(.55,1.0,s.steep))+F(.03)*s.trees)*smooth(.0,.02,s.trees);
            if (look.sea) s.keep*=smooth(3,8,s.coarse+s.fine+level);
        }
        // A measured shore stays where it is: what is drawn neither lifts islands out of the water nor floods the land. Lakes keep their floor.
        if (survey && look.sea && any(s.finer>zero)) {
            // At the water's edge there is hardly any play: a beach runs on into its bed without a step, or waves would end at a wall of sand.
            const F q=s.coarse+s.fine+level, u=h*pick(h<zero,F(.8),mix(F(.8),F(.25),smooth(1.5,5,h)));
            const F under=pick(s.water<F(-.5),h,pick(s.water>F(.5),h,clamp(q,u*F(1.75)-smooth(0,-3,h),u)))-q;
            s.coarse+=pick(s.finer>zero,pick(h<zero,under,clamp(q,u,h*F(1.3)+smooth(1,4,h)*h*F(6))-q),zero);
        }
    }

    // The wide lines of a crust are smooth from one sample of a fine tile to the next: worked out at every eighth and blended by cubics.
    // Where two of them meet they are not, so the middle of each square is worked out too, and a square that misses it is done in full.
    struct Wide {
        static constexpr int kGap=kLanes;
        static constexpr double kMiss=.04;           // of a step
        int from=0, cells=0, across=0;               // sizes from here on are left to the samples; 0: nothing is laid
        const IceField<Exact>* field=nullptr;
        const Tile* tile=nullptr;
        double R=1, n=1;
        std::vector<std::array<double,4>> nodes;     // up, light, salt, near
        std::vector<char> bent;
        void off() { from=0; }
        static std::array<double,4> weights(double t) { return {((2-t)*t-1)*t*.5,((3*t-5)*t*t+2)*.5,((4-3*t)*t+1)*t*.5,(t-1)*t*t*.5}; }
        void exact(const std::array<Vec,kLanes>& d,IceAt<Exact>& e,Exact& near) const {
            Three<Exact> up;
            for (int l=0;l<kLanes;++l) { const Vec q=d[std::size_t(l)]; up.x[l]=q.x; up.y[l]=q.y; up.z[l]=q.z; }
            near=field->lines(up*Exact(R),up,e,0,from);
        }
        std::array<double,4> blended(double x,double y) const {
            const int i=std::clamp(int(std::floor(x)),-1,cells), j=std::clamp(int(std::floor(y)),-1,cells);
            const auto u=weights(x-i), v=weights(y-j);
            std::array<double,4> r{};
            for (int b=0;b<4;++b) for (int a=0;a<4;++a) { const auto& q=nodes[std::size_t((j+b+1)*across+i+a+1)]; const double w=u[std::size_t(a)]*v[std::size_t(b)]; for (std::size_t c=0;c<4;++c) r[c]+=q[c]*w; }
            return r;
        }
        // Squares go from -1 to `cells`: the samples outside the tile lie in the outer ones.
        void lay(const IceField<Exact>& lines,const Tile& at,int count,double step,double radius) {
            from=IceField<Exact>::narrow(step*kGap); field=&lines; tile=&at; R=radius; n=count; cells=count/kGap; across=cells+5;
            if (from<=0) return;
            nodes.resize(std::size_t(across*across)); bent.assign(std::size_t((cells+2)*(cells+2)),0);
            std::array<Vec,kLanes> d;
            const auto all=[&](int many,const auto& where,const auto& put) {
                for (int g=0;g<many;g+=kLanes) {
                    for (int l=0;l<kLanes;++l) { const auto [x,y]=where(std::min(g+l,many-1)); d[std::size_t(l)]=tile->at(x*kGap/n,y*kGap/n); }
                    IceAt<Exact> e; Exact near(0.); exact(d,e,near);
                    for (int l=0;l<kLanes && g+l<many;++l) put(g+l,std::array{e.up[l],e.light[l],e.salt[l],near[l]});
                }
            };
            all(across*across,[&](int i) { return std::pair{double(i%across-2),double(i/across-2)}; },[&](int i,const auto& v) { nodes[std::size_t(i)]=v; });
            // The crest of a ridge is a bend that no cubic follows, and the middle of a square may miss it.
            const auto sharp=[&](int i,int j) {
                double most=0;
                for (int b=0;b<4;++b) for (int a=0;a<4;++a) for (const int by : {1,across}) if ((by==1 ? a : b)<2) {
                    const auto k=std::size_t((j+b)*across+i+a), next=std::size_t(by);
                    most=std::max(most,std::fabs(nodes[k][0]-2*nodes[k+next][0]+nodes[k+2*next][0]));
                }
                return most>step*.25;
            };
            const int side=cells+2;
            all(side*side,[&](int i) { return std::pair{i%side-.5,i/side-.5}; },[&](int i,const auto& v) {
                const auto b=blended(i%side-.5,i/side-.5);
                bent[std::size_t(i)]=sharp(i%side,i/side) || std::fabs(b[0]-v[0])>step*kMiss || std::fabs(b[1]-v[1])>.02 || std::fabs(b[2]-v[2])>.02 || std::fabs(b[3]-v[3])>.02;
            });
        }
        void take(const std::array<int,kLanes>& at,int row,IceAt<Exact>& e,Exact& near) const {
            const int side=cells+2, j=int(std::floor(double(row)/kGap));
            std::array<Vec,kLanes> d;
            for (int l=0;l<kLanes;++l) if (bent[std::size_t((j+1)*side+int(std::floor(double(at[std::size_t(l)])/kGap))+1)]) {
                for (int m=0;m<kLanes;++m) d[std::size_t(m)]=tile->at(at[std::size_t(m)]/n,row/n);
                exact(d,e,near);
                return;
            }
            for (int l=0;l<kLanes;++l) { const auto b=blended(double(at[std::size_t(l)])/kGap,double(row)/kGap); e.up[l]=b[0]; e.light[l]=b[1]; e.salt[l]=b[2]; near[l]=std::clamp(b[3],0.,1.); }
        }
    };
    mutable Wide wide;

    IceKind iceKind() const { return {R,seed,look.pressurePa<2000 ? .22 : 1.,look.pressurePa<2000 ? 1. : 0.,look.crust}; }
    bool crusted() const { return look.icy && (look.pressurePa<2000 || look.shell) && !look.sea; }
    // Ice has the last word: floes on the water, glaciers, the crust of a moon that still breaks (an old one has craters instead).
    template<class F> void freeze(State<F>& s,const IceField<F>& field,const Three<F>& P,const Three<F>& n,double base,const IceField<Exact>* lines=nullptr,const std::array<Vec,kLanes>& d={},const std::array<int,kLanes>* at=nullptr,int row=0) const {
        const F unit(1), zero(0);
        s.iced=s.glaze=s.rime=zero; s.icing={zero,zero,zero};
        if (crusted()) {
            IceAt<F> i;
            if (lines) {
                Three<Exact> up;
                for (int l=0;l<kLanes;++l) { const Vec q=d[std::size_t(l)]; up.x[l]=q.x; up.y[l]=q.y; up.z[l]=q.z; }
                IceAt<Exact> e;
                Exact near(0.);
                if (at && wide.from>0) {
                    wide.take(*at,row,e,near);
                    if (wide.from<IceField<Exact>::kLines) {        // the wide ones are later and lie on them
                        IceAt<Exact> thin;
                        const auto by=lines->lines(up*Exact(R),up,thin,wide.from);
                        const Exact left=Exact(1)-near; e.up+=thin.up*left; e.light+=thin.light*left; e.salt+=thin.salt*left; near+=by*left;
                    }
                } else near=lines->lines(up*Exact(R),up,e);
                i.up=F(e.up); i.light=F(e.light); i.salt=F(e.salt);
                field.coat(P,n,F(near),i);
            } else i=field.crust(P,n);
            s.fine+=i.up; s.iced=-unit; s.glaze=i.bare; s.rime=i.frost; s.icing=field.tinge(i);
            return;
        }
        if (!any(s.ice>F(.004))) return;
        const F level=F(base)-s.water, h=s.coarse+s.fine+level, wet=look.sea ? pick(h<=zero,unit,zero) : zero;
        if (floating) s.ice*=unit-wet;
        else
        if (const F share=wet*s.pack; any(share>F(.004))) {
            auto i=field.sea(P,n,share);
            i.up*=smooth(0,-1.5,h);                  // no cliff where the ice lies on the beach
            F top=h; Three<F> color{zero,zero,zero};
            const F clear=field.lay(i,zero,top,color), there=wet*pick(top>h,unit,pick(top<h,unit,zero));
            s.fine+=(top-h)*wet; s.glaze=clear*wet; s.iced=there*F(2); s.icing=color*there;
        }
        if (const F share=(unit-wet)*s.ice; any(share>F(.4))) {
            const auto i=field.land(P,n,share,s.broad); const F on=(unit-wet)*i.share;
            s.fine+=i.up*(unit-wet); s.glaze+=i.bare*(unit-wet); s.iced+=on; s.icing=s.icing+IceField<F>::color(i,zero)*(unit-wet);
        }
    }

    // Slabs and soil lie on what the relief left.
    template<class F> void pave(State<F>& s,const SlabField<F>& field,const Three<F>& P,const Three<F>& n) const {
        const auto a=field.at(P,n,s.steep,clamp01(s.sand));
        s.fine+=a.up; s.slab=a.rock; s.glow=a.light; s.sky=a.open;
    }

    // ----- frames --------------------------------------------------------------------------------------------------
    template<class F> void origins(Frame<F>& f,Vec bend) const {
        for (int k=0;k<sizes+2;++k) for (int moved=0;moved<2;++moved) {
            const Vec q=turned(k,moved ? f.middle*R+bend : f.middle*R)*(1/wave(k));
            auto& o=(moved ? f.pushed : f.plain)[std::size_t(k)];
            const double v[3]={q.x,q.y,q.z};
            for (std::size_t i=0;i<3;++i) { const double b=std::floor(v[i]); o.c[i]=std::uint32_t(std::int64_t(b)); o.f[i]=v[i]-b; }
        }
    }
    // Folds wider than the pixels of a measured map are in the map already.
    template<class F> F unknown(const State<F>& s,double l) const {
        const F map(look.measuredRelief ? 1-ramp(.8,2.2,l*maps.width/(2*kPi*R)) : 1);
        if (!survey) return map;
        // Altimeters of other worlds saw every fold and crater three of their steps wide; the open heights of the Earth are smoother than their mesh.
        return pick(s.finer>F(0),F(1)-smooth(look.earth ? 1.6 : 1.1,look.earth ? 4.4 : 2.7,F(l)/most(s.finer,F(1))),map);
    }
    // Eight places in doubles from their directions alone.
    void direct(State<Exact>& s,const std::array<Vec,kLanes>& d,double step,int upto=sizes) const {
        static const Frame<Exact> whole{};           // the planet's own middle
        Three<Exact> n, P;
        for (int l=0;l<kLanes;++l) { n.x[l]=d[std::size_t(l)].x; n.y[l]=d[std::size_t(l)].y; n.z[l]=d[std::size_t(l)].z; }
        P=n*Exact(R);
        start(s,d,step,0);
        climb(s,whole,P,n,step,0,upto);
        if (upto==sizes) { land(s,whole,P,step); freeze(s,IceField<Exact>(iceKind(),whole,step),P,n,0); if (paved) pave(s,SlabField<Exact>(iceKind(),whole,step),P,n); }
    }
    // Relief many times wider than the tile is smooth over it: it is worked out at every eighth sample and blended.
    Frame<Real> blend(const Tile& tile,int n,double step) const {
        Frame<Real> f;
        f.middle=tile.at(.5,.5);
        const double side=tile.side(R);
        std::array<Vec,kLanes> d;
        Vec bend;
        int first=0;
        const int m=n/kLanes, per=m/kLanes+1;
        const double finer=survey ? survey->spacing(step) : 0;      // between nodes the survey must be smooth too
        if (m>=3 && side<(look.measuredRelief ? 10000 : 900) && (finer<=0 || step*kLanes*2<finer)) {   // the maps are smooth over a tile; drawn ones only past the bends of their shores, which end at 1.3 km
            // Rims of craters and crests of dunes are sharp: nodes would blunt them unless they are far wider than the tile.
            while (first<sizes && wave(first)>=side*(rocky ? 256 : crater>0 ? 128 : 8)) ++first;
            State<Exact> s;
            d.fill(f.middle);
            for (int c=0;c<4;++c) d[std::size_t(c)]=tile.at(c&1,c>>1);
            start(s,d,step,0);
            bool sandy=false;
            for (int l=0;l<kLanes;++l) sandy|=s.dunes[l]>0 || (look.sandSea>0 && s.sand[l]>0);
            if (sandy) first=std::min(first,look.sandSea>0 ? 3 : 5);
            f.nodes=true;
        }
        if (f.nodes) {
            for (int j=0;j<=m;++j) for (int g=0;g<per;++g) {
                for (int l=0;l<kLanes;++l) d[std::size_t(l)]=tile.at(double(std::min(g*kLanes+l,m))/m,double(j)/m);
                direct(nodeStates[std::size_t(j*per+g)],d,step,first);
            }
            const auto& mid=nodeStates[std::size_t(m/2*per+m/2/kLanes)];
            const int l=m/2%kLanes;
            f.base=mid.coarse[l]; f.first=first;
            bend={mid.bend.x[l],mid.bend.y[l],mid.bend.z[l]};
            for (int j=0;j<=m;++j) for (int i=0;i<=m;++i) {
                const auto& s=nodeStates[std::size_t(j*per+i/kLanes)];
                float* to=&nodeValues[std::size_t(j*(m+1)+i)*numbers];
                const auto* from=reinterpret_cast<const Exact*>(&s);
                for (std::size_t q=0;q<numbers;++q) to[q]=float(from[q][i%kLanes]);
                to[index(&State<Real>::coarse)]=float(s.coarse[i%kLanes]-f.base);
                to[index(&State<Real>::table)]=float(s.table[i%kLanes]-f.base);
                const std::size_t b=index(&State<Real>::bend);
                to[b]=float(s.bend.x[i%kLanes]-bend.x); to[b+1]=float(s.bend.y[i%kLanes]-bend.y); to[b+2]=float(s.bend.z[i%kLanes]-bend.z);
            }
        } else {
            State<Exact> s;
            d.fill(f.middle);
            start(s,d,step,0);
            f.base=s.map[0];
        }
        origins(f,bend);
        return f;
    }
    template<class M> static std::size_t index(M State<Real>::*field) {
        static const State<Real> s{};
        return std::size_t(reinterpret_cast<const char*>(&(s.*field))-reinterpret_cast<const char*>(&s))/sizeof(Real);
    }
    static std::array<float,4> cubic(double t) {
        return {float(-t*(t-1)*(t-2)/6),float((t+1)*(t-1)*(t-2)/2),float(-(t+1)*t*(t-2)/2),float((t+1)*t*(t-1)/6)};
    }
    static int span(double at,int m) { return std::clamp(int(std::floor(at)),1,m-2); }
    void rowOfNodes(int n,int j) const {
        const int m=n/kLanes, y=span(double(j)/kLanes,m);
        const auto w=cubic(double(j)/kLanes-y);
        const float* from=&nodeValues[std::size_t((y-1)*(m+1))*numbers];
        const std::size_t row=std::size_t(m+1)*numbers;
        const float* near=&nodeValues[std::size_t(std::clamp((j+kLanes/2)/kLanes,0,m)*(m+1))*numbers];
        for (std::size_t q=0;q<row;++q) rowValues[q]=from[q]*w[0]+from[q+row]*w[1]+from[q+2*row]*w[2]+from[q+3*row]*w[3];
        if (survey) for (std::size_t q=index(&State<Real>::water);q<row;q+=numbers) rowValues[q]=near[q];
    }
    void fromNodes(State<Real>& s,int n,const std::array<int,kLanes>& at) const {
        const int m=n/kLanes;
        Real w[4];
        std::array<int,kLanes> x;
        bool same=true;
        for (int l=0;l<kLanes;++l) {
            const double t=double(at[std::size_t(l)])/kLanes;
            x[std::size_t(l)]=span(t,m); same&=x[std::size_t(l)]==x[0];
            const auto c=cubic(t-x[std::size_t(l)]);
            for (int i=0;i<4;++i) w[i][l]=c[std::size_t(i)];
        }
        auto* to=reinterpret_cast<Real*>(&s);
        const auto nearest=[&] {                     // a level of water is there or not, nothing between
            for (int l=0;l<kLanes;++l) s.water[l]=rowValues[std::size_t(std::clamp((at[std::size_t(l)]+kLanes/2)/kLanes,0,m))*numbers+index(&State<Real>::water)];
        };
        if (same) {
            const float* from=&rowValues[std::size_t(x[0]-1)*numbers];
            for (std::size_t q=0;q<numbers;++q) to[q]=Real(from[q])*w[0]+Real(from[q+numbers])*w[1]+Real(from[q+2*numbers])*w[2]+Real(from[q+3*numbers])*w[3];
        } else for (int l=0;l<kLanes;++l) {
            const float* from=&rowValues[std::size_t(x[std::size_t(l)]-1)*numbers];
            for (std::size_t q=0;q<numbers;++q) to[q][l]=from[q]*w[0][l]+from[q+numbers]*w[1][l]+from[q+2*numbers]*w[2][l]+from[q+3*numbers]*w[3][l];
        }
        if (survey) nearest();
    }
    void edges(const Tile& tile,int n,double step,double* height) const {
        std::array<Vec,kLanes> d;
        std::array<double*,kLanes> to;
        int have=0;
        State<Exact> s;
        const auto flush=[&] {
            for (int l=have;l<kLanes;++l) d[std::size_t(l)]=d[0];
            direct(s,d,step);
            for (int l=0;l<have;++l) *to[std::size_t(l)]=std::floor((s.coarse[l]+s.fine[l])*1048576+.5)/1048576;     // a micrometre: directions of two faces differ in the last digit
            have=0;
        };
        const auto put=[&](int i,int j) {
            d[std::size_t(have)]=tile.at(double(i)/n,double(j)/n); to[std::size_t(have)]=height+(j+1)*(n+3)+i+1;
            if (++have==kLanes) flush();
        };
        for (int i=0;i<=n;++i) { put(i,0); put(i,n); }
        for (int j=1;j<n;++j) { put(0,j); put(n,j); }
        if (have) flush();
    }

    // ----- what lies there -----------------------------------------------------------------------------------------
    static Three<Real> color(const Color& c) { return {Real(c.r),Real(c.g),Real(c.b)}; }
    static Real luma(const Three<Real>& c) { return c.x*Real(.3)+c.y*Real(.59)+c.z*Real(.11); }
    static double luma(const Color& c) { return c.r*.3+c.g*.59+c.b*.11; }
    void paint(int n,double step,const double* height,Cover* cover) const {
        const int row=n+3, groups=(row+kLanes-1)/kLanes;
        // Seen from space, slopes are averaged away: what is steep there is told from slopes drawn steeper.
        const double drawn=1+(airless ? 2.1 : 1.3)*ramp(400,9000,step), per=.5/step;
        for (int j=-1;j<=n+1;++j) for (int g=0;g<groups;++g) {
            const Point& p=points[std::size_t(j+1)*std::size_t(groups)+std::size_t(g)];
            Real hx, hy, bend, h;
            std::array<int,kLanes> at;
            for (int l=0;l<kLanes;++l) {
                const int c=g*kLanes+l, i=c<=n+1 ? c : -1;
                at[std::size_t(l)]=i;
                // The border has no neighbours of its own: it takes the slope of the sample beside it.
                const int x=std::clamp(i,0,n), y=std::clamp(j,0,n);
                const double* q=height+(y+1)*row+x+1;
                hx[l]=float((q[1]-q[-1])*per); hy[l]=float((q[row]-q[-row])*per);
                bend[l]=float((q[1]+q[-1]+q[row]+q[-row]-4*q[0])/step);
                h[l]=float(height[(j+1)*row+i+1]);
            }
            const Real slope=(hx*hx+hy*hy)*Real(drawn*drawn), steep=Real(1)-Real(1)/root(Real(1)+slope);
            Cover out[kLanes];
            shade(out,p,h,steep,clamp(bend*Real(-2.2),Real(-1),Real(1)),step);
            for (int l=0;l<kLanes;++l) if (g*kLanes+l<=n+1 || g*kLanes+l==n+2) cover[(j+1)*row+at[std::size_t(l)]+1]=out[l];
        }
    }
    template<class F> F warm(const State<F>& s,const F& pole,const F& h) const {
        const F t=mix(F(look.coldC),F(look.hotC),s.warmth)-F(lapse/1000)*most(h-most(s.map,F(0)),F(-3000));
        // The climate of the model is some ten degrees too warm on the Earth's middle latitudes: annual mean by latitude (North 1975), nine degrees
        // of summer above it, warmer over high plateaus.
        return look.earth ? least(t,F(38.2)-pole*pole*F(42.9)+most(s.map,F(0))*F(.0016)-most(h,F(0))*F(.0065)) : t;
    }
    void shade(Cover (&out)[kLanes],const Point& p,const Real& h,const Real& steep,const Real& bend,double step) const {
        const State<Real>& s=p.s;
        const Real unit(1), zero(0), mt=s.mountain, wide=s.patch[1], mid=s.patch[2], fine=s.patch[3], finest=s.patch[4];
        // Where a spacecraft has measured the colour, spots wider than a pixel of its map (kilometres) are known: none are made up over them, and those next below are faint.
        const Real own(look.measuredColor && !look.earth && maps.pictured() ? 0 : 1), broad=s.patch[0]*own;
        const Real mott=(broad+wide*mix(Real(.4),unit,own))*Real(.30)+mid*mix(Real(.6),unit,own)*Real(.32)+fine*Real(.28), tone=(s.tone-Real(.5))*Real(1.3)*own+broad*Real(.22);
        const double bare=look.herbs ? 0 : 1;
        const Real temp=warm(s,p.n.y,h);
        const Real above=h-s.water;                   // the water
        const Real hollow=clamp01(s.hollow*Real(.5)+Real(.5));
        const Three<Real> uSoil=color(look.soil), uSand=color(look.sand);
        // Bare ground: soil on the flats, rock on slopes and crests, loose sand in its fields.
        Real rocky=clamp01(smooth(.10,.34,steep+mott*Real(.10)+most(bend,zero)*Real(.05))+mt*Real(ranged ? .18+.30*ramp(400,4000,step) : .18)+smooth(.1,.6,mott+tone)*Real(.22*bare));
        rocky=most(rocky,s.bedRock);
        Real sandy=smooth(.36,.62,s.sand*Real(.80)+mott*Real(.42)+tone*Real(.45))*(unit-smooth(.12,.40,steep));
        if (look.sandSea>0) { sandy=most(sandy,s.dunes); rocky*=unit-s.dunes; }      // a slip face is as steep as rock, but it is sand
        Real herbMap=s.herbs, trees=s.trees;
        const Three<Real> sand=mix(uSand,uSoil,Real(.35*bare))*(unit+mott*Real(.24)+tone*Real(.22)+finest*Real(.08));
        const Three<Real> soil=uSoil*(unit+tone*Real(lerp(.75,1.05,bare))+mott*Real(.48)+finest*Real(.14));
        Real co, layer;
        turn((h+wide*Real(90)+mid*Real(22))*Real(1/(19*2*kPi)),co,layer);
        const Real stained=look.sea && !look.earth && !look.measuredColor && !paved && look.pressurePa>2000 ? clamp(Real(.58)+mott*Real(.6)+tone*Real(.25),Real(.12),Real(.92)) : zero;      // where it rains, rock weathers to the colour of the soil that comes of it
        const Three<Real> rock=mix(color(look.rock),uSoil*Real(.72),stained)*((unit+tone*Real(.45)+mott*Real(.34)+finest*Real(.20))*(unit+layer*Real(.2)*smooth(.16,.42,steep)*Real(.6)));
        Three<Real> col=mix(mix(soil,rock,rocky),sand,sandy);
        if (look.sea) {
            const Real beach=smooth(4.5,1.2,above+mid*Real(2))*smooth(.22,.05,steep)*(unit-Real(.55)*most(trees,herbMap))*Real(std::min(1.,150/step));      // a beach is a hundred metres wide, not a point of a coarse tile
            const Three<Real> strand=mix(uSand,Three<Real>{Real(.36),Real(.32),Real(.25)},Real(.4));
            col=mix(col,strand*mix(Real(.62),Real(1.05),smooth(.2,2,above)),beach*Real(.85));
            sandy=most(sandy,beach); trees*=unit-beach; herbMap*=unit-beach;
        }
        if (paved) {                                 // the slabs are paler than the soil between them; from afar their mean
            const double near=ramp(3,.1,step);
            const Real pale=(unit+tone*Real(.30)+mott*Real(.22)+finest*Real(.10));
            const Three<Real> dark=uSoil*Real(.52)*pale, stone=color(look.rock)*Real(1.25)*pale*(unit+s.glow*Real(.30));
            col=mix(col,mix(dark,stone,s.slab),Real(near));
            rocky=mix(rocky,s.slab,Real(near)); sandy=mix(sandy,(unit-s.slab)*Real(.55),Real(near));
        }
        Three<Real> seen{zero,zero,zero};
        if (maps.pictured()) {                    // the colour a satellite saw gives the tone, the drawn ground its pattern
            const bool toned=survey && survey->toned();
            for (int l=0;l<kLanes;++l) {
                double u, v;
                onMap({double(p.n.x[l]),double(p.n.y[l]),double(p.n.z[l])},u,v);
                const double tone=toned ? survey->tone({double(p.n.x[l]),double(p.n.y[l]),double(p.n.z[l])},step) : 1;
                const Window q=window(u,v,maps.seenWidth); const Vec c=maps.seen.empty() ? pixels(maps.tones,q) : pixels(maps.seen,maps.seenWidth,q);
                seen.x[l]=float(c.x*c.x*tone); seen.y[l]=float(c.y*c.y*tone); seen.z[l]=float(c.z*c.z*tone);
            }
            const double near=ramp(8000,200,step);
            const Real k=luma(col)*Real(1/luma(look.soil));
            col=mix(seen,mix(seen,col*(luma(seen)/most(luma(col),Real(.01))),Real(.3*near))*clamp(k,Real(.45),Real(1.7)),Real(lerp(.12,.8,near)));
        }
        Real grass(0), named(0), talus(0);
        if (look.measuredRelief && !look.earth && any(s.strat>zero)) for (int l=0;l<kLanes;++l) if (s.strat[l]>0) {       // lavas of Mars: bare rock is darker than the dust on it, flow by flow
            const double lean=std::sqrt(std::max(1/((1-double(steep[l]))*(1-double(steep[l])))-1,0.)), y=double(s.bedAt[l])+double(h[l])-double(s.map[l]), on=double(s.strat[l])*ramp(kNamed,500,step), up=ramp(-150,110,double(s.bedWest[l])+130*double(mid[l])+90*double(fine[l])-130*double(s.hollow[l]));
            double tone=0; for (int q=0;q<5;++q) { const double thick=q==0 ? 165 : q==1 ? 52 : q==2 ? 17 : q==3 ? 4.3 : .9, w=ramp(1.2,3,thick/(step*std::max(lean,.3))); if (w<=0) break; tone+=w*Lavas::tone(y,thick,q); }
            const double rock=on*up*ramp(.35,.85,lean), k0=(1+(.45+.5*rock)*tone*on*ramp(.25,.5,lean)*up)*(1-.38*rock)*(1+rock*(.22*double(mid[l])+.28*double(fine[l])+.2*double(finest[l]))), q=double(col.x[l])*.3+double(col.y[l])*.59+double(col.z[l])*.11, grey=.30*rock;
            col.x[l]=float((double(col.x[l])*(1-grey)+q*1.18*grey)*k0); col.y[l]=float((double(col.y[l])*(1-grey)+q*.96*grey)*k0); col.z[l]=float((double(col.z[l])*(1-grey)+q*.82*grey)*k0);
            const double shed=on*(1-up)*ramp(.3,.5,lean)*ramp(-.2,.4,double(mid[l])+.5*double(fine[l])); rocky[l]=float(std::max({double(rocky[l])*(1-.6*on*(1-up)),rock,.5*shed})); sandy[l]=float(double(sandy[l])*(1-rock));
        }
        else if (any(s.strat>zero)) {                    // rocks known by name have their own colours, their rubble that of what stands over it
            const double slack=std::max(1.2,step*.5); const Real on=s.strat*Real(ramp(kNamed,500,step));
            for (int l=0;l<kLanes;++l) if (on[l]>0) {
                const double lean=std::sqrt(std::max(1/((1-double(steep[l]))*(1-double(steep[l])))-1,0.)), y=double(s.bedAt[l])+double(h[l])-double(s.map[l]), t=s.bedWest[l], loose=1-ramp(.45,1.0,lean), over=y+loose*(9+14*mid[l]);
                const auto of=[&](int c) { return Strata::soft(over,t,slack*std::max(lean,.3),[&](int k) { const auto& r=Strata::kRocks[std::size_t(k)]; return c==0 ? r.red : c==1 ? r.green : r.blue; }); };
                const double play=Strata::soft(y,t,4,[](int k) { return Strata::kRocks[std::size_t(k)].play; }); double r=of(0), g=of(1), b=of(2), tone=0;
                for (int q=0;q<3;++q) { const double thick=q==0 ? 17 : q==1 ? 4.3 : .9, w=ramp(1.2,3,thick/(step*std::max(lean,.3))); if (w<=0) break; const double a=y/thick, i=std::floor(a), u=a-i; const double at0=Ledge::part(u<.5 ? i-1 : i,q+7), at1=Ledge::part(u<.5 ? i : i+1,q+7), m=u<.5 ? ramp(0,1,u+.5) : ramp(0,1,u-.5); tone+=w*(at0+(at1-at0)*m-.5)*(q==0 ? .7 : .9); }
                // Rain brings red mud from the Supai and the Hermit down the grey Redwall; where it does not reach the stone is pale. Dark varnish hangs in streaks under the ledges.
                double up, thick; const int k=Strata::find(y,t,up,thick); const double pale=k==Strata::kRed ? ramp(.10,.42,double(mid[l])*.6+double(fine[l])*.6+.3*tone)*ramp(0,.1,up)*ramp(1,.9,up) : 0; r+=(.43-r)*pale; g+=(.385-g)*pale; b+=(.32-b)*pale;
                // What a wall sheds lies at its foot, in fans that thin out downhill.
                const auto hard=[&](double z) { return Strata::soft(z,t,3,[](int n) { return Strata::kRocks[std::size_t(n)].hard; }); };
                if (lean>.2 && lean<1.1 && step<60) talus[l]=float(std::clamp(1.9*std::max({hard(y+10),.8*hard(y+28),.55*hard(y+55)})-hard(y)*.8,0.,1.)*ramp(.2,.42,lean)*ramp(1.1,.85,lean)*ramp(-.55,.25,double(mid[l])+.5*double(fine[l]))*on[l]);
                const double streak=ramp(.05,.55,double(fine[l])+.6*double(finest[l]))*ramp(.8,1.8,lean)*.42, k0=(1+play*1.6*tone)*(1-streak)*(1+.10*double(mott[l])+.10*double(finest[l]))*(1-.10*loose), soil=.35*loose, m=on[l]*ramp(.03,.16,lean);
                named[l]=float(m); const double q=r*.3+g*.59+b*.11;
                col.x[l]=float(col.x[l]+(((r*(1-soil)+soil*(q*1.12))*k0)-col.x[l])*m); col.y[l]=float(col.y[l]+(((g*(1-soil)+soil*(q*.98))*k0)-col.y[l])*m); col.z[l]=float(col.z[l]+(((b*(1-soil)+soil*(q*.76))*k0)-col.z[l])*m);
            }
            rocky=most(rocky,most(named*smooth(.12,.34,steep),talus)); sandy*=unit-named; herbMap*=unit-named*Real(.55); trees*=unit-named*Real(.8); herbMap*=unit-talus*Real(.7);
        }
        if (look.herbs) {
            Real straw=smooth(.85,.15,herbMap+mott*Real(.45)+tone*Real(.3));
            straw=most(straw,Real(.85)*smooth(12,21,temp+mott*Real(3))*smooth(.34,.04,trees+mott*Real(.10)));   // hot open country is straw most of the year
            if (look.ferns) straw*=Real(.45);      // no grass yet to dry up: what grows is green or does not grow
            const double rains=(1-parched())/.85; if (rains>0) straw=straw*Real(parched());      // but not under rain that does not end
            grass=clamp01(herbMap*Real(1.2)+(mott*Real(.62)+tone*Real(.3))*(unit-herbMap*Real(.5)))*smooth(.46,.20,steep)*(unit-rocky*Real(.8));
            if (rains>0) grass=most(grass,Real(.85*rains)*smooth(.05,.30,herbMap+trees+mott*Real(.12))*smooth(.80,.45,steep)*(unit-rocky*Real(.8)));    // there it covers slopes and bald places, too
            // Ferns and horsetails stand in clumps from metres to tens of metres, bare soil between them. From afar their mean.
            if (look.ferns) {
                const Real clump=smooth(-.26,.04,mid*Real(.42)+fine*Real(.34)+finest*Real(.12)+tone*Real(.25)+(herbMap-Real(.5))*Real(.6))*Real(.74)+Real(.05);
                grass=mix(Real(.53),clump,Real(ramp(60,8,step)))*smooth(.04,.34,herbMap)*smooth(.46,.20,steep)*(unit-rocky*Real(.8));
            }
            // A crust of moss is no meadow: it lies where water stays and the star looks in less, in patches from tens of metres to a hand. From afar their mean.
            if (look.mat) {
                const Three<Real> way=look.locked ? Three<Real>{unit,zero,zero} : Three<Real>{p.n.x,zero,p.n.z}; const Real turned=clamp(dot(s.slope,way-p.n*dot(way,p.n)),Real(-.5),Real(.5));
                const Real moist=Real(.41)+(Real(.5)-hollow)*Real(-.9)+turned*Real(.9)+smooth(9,1,above)*Real(look.sea ? .35 : 0)+mott*Real(1.25)+tone*Real(.5)+fine*Real(.20)+finest*Real(.28)+(herbMap-Real(.5))*Real(.35);
                const Real lies=smooth(.24,.74,moist)*Real(.98)+Real(.02); const double close=ramp(120,20,step); grass*=mix(Real(.50),lies,Real(close));
            }
            const Real e(.006);
            const Three<Real> herb=color(look.herb), leaf=color(look.leaf);
            Three<Real> blade=mix(mix(herb,uSoil,Real(.24))+Three<Real>{e,e,e},mix(herb,uSoil,Real(.70))*Real(1.15),straw)*(unit+fine*Real(.28)+finest*Real(.34)+tone*Real(.25));
            if (look.ferns) blade=mix(blade,Three<Real>{Real(.046),Real(.074),Real(.024)}*(unit+fine*Real(.3)+finest*Real(.3)),Real(lerp(.35,.75,ramp(.06,.4,step))));      // from afar it stands for the fronds, near by for the moss under them
            if (maps.pictured()) blade=mix(blade,seen*(mix(luma(blade),luma(seen),Real(.6))/most(luma(seen),Real(.01))),straw*Real(.85))*(unit+clamp(mott*Real(.75)+tone*Real(.35)+(hollow-Real(.5))*Real(.5),Real(-.38),Real(.38))*straw*Real(ramp(3000,150,step)));    // dry grass has the tone the satellite saw, and the patches of the ground it stands on
            col=mix(col,blade,grass*Real(.93));
            // Flats a few metres over a hot sea, where the satellite saw no green: the tide and the rains leave salt on what dries first and dark mud in
            // what stays wet, in patches from hundreds of metres to a stride (the Rann of Kutch).
            if (look.earth && look.sea && maps.pictured() && step<600) {
                const Real dry=smooth(1.04,1.22,seen.x/most(seen.y,Real(.004))), flat=smooth(9,3,above)*smooth(.3,.8,above)*smooth(.03,.008,steep)*smooth(19,24,temp)*dry*(unit-trees)*(unit-smooth(.45,.8,herbMap))*Real(ramp(600,120,step));
                if (any(flat>zero)) {
                    const Real lies=mott*Real(1.25)+tone*Real(.45)+finest*Real(.12)+(hollow-Real(.5))*Real(.8), light=luma(seen);
                    col=mix(col,Three<Real>{Real(1.0),Real(.95),Real(.87)}*most(light*Real(2.3),Real(.30)),flat*smooth(.03,.34,lies)*Real(.72));
                    col=mix(col,Three<Real>{Real(1.0),Real(.86),Real(.72)}*light*Real(.58),flat*smooth(-.12,-.55,lies)*Real(.62));
                }
            }
            // Woods: their crowns from afar; near, where a viewer stands the trees, the floor under them.
            const double afar=ramp(1,3,step);
            const Real lum=Real(look.leaf.r*.3+look.leaf.g*.6+look.leaf.b*.1);
            const Three<Real> crown=mix(leaf,Three<Real>{Real(1.02),Real(1.05),Real(.52)}*lum,Real(.5))*Real(.62)+uSoil*Real(.02);
            col=mix(col,(uSoil*Real(.42)+leaf*Real(.12))*(unit+fine*Real(.3)+finest*Real(.3)),s.keep*Real(.55*(1-afar)))*(unit-s.keep*Real(.22*(1-afar)));
            col=mix(col,crown*(unit+mott*Real(.30)+tone*Real(.30)),least(unit,s.keep*Real(1.15))*Real(afar*.94));
        }
        // Snow: where the map says partly, the heights have it. A sample of kilometres holds both snow and ground.
        const double far=ramp(150,3000,step);
        // Its edge follows the land: up the heights, into hollows and onto slopes turned from the star; the rest is weather, in
        // patches from whole countries to a hand, the wide ones the strongest.
        const Three<Real> star=look.locked ? Three<Real>{unit,zero,zero} : Three<Real>{p.n.x,zero,p.n.z};
        const Real shade=clamp(dot(s.slope,star-p.n*dot(star,p.n)),Real(-.5),Real(.5));
        const Real edge=s.ice*(unit-s.ice)*Real(4), rise=clamp((h-most(s.map,zero))*Real(1./900),Real(-.6),Real(.6));
        const Real drift=shade*Real(.55)+(Real(.5)-hollow)*Real(-.5), weather=s.patch[5]*Real(.34)+s.patch[0]*Real(.15)+wide*Real(.10)+mid*Real(.08)+fine*Real(.06)+finest*Real(.04);
        const Real ice=clamp01(s.ice+edge*(rise*mix(Real(.40),Real(.9),mt)*Real(1-.6*far)+drift*Real(.6)));
        const Real thaw=most(mix(Real(2.6),Real(.7),mt),Real(2.6*far));
        const Real cold=look.rainMm>20 ? smooth(thaw-Real(1.3),-thaw-Real(1.3),temp-shade*Real(14)+weather*Real(9)+bend*Real(1.5)-steep*Real(4))*(unit-s.sand) : zero;
        const Real snow=clamp01(most(smooth(.38-.14*far,.56+.18*far,ice+weather*smooth(.0,.30,s.ice)-most(bend,zero)*Real(.10)),cold))
            *smooth(mix(Real(.42),Real(.62),ice),mix(Real(.24),Real(.40),ice),steep+fine*Real(.03));
        const Real pale=unit+mid*Real(.05)+finest*Real(.03);
        col=mix(col,Three<Real>{Real(.82),Real(.85),Real(.89)}*pale,snow);
        col=col*(unit+bend*mix(Real(.22),Real(.05),snow)+(hollow-Real(.5))*mix(Real(.75),Real(.10),snow));
        Real under(0);
        if (look.sea && any(above<=zero)) {              // clear water absorbs red first
            const Three<Real> silt{Real(.070),Real(.064),Real(.040)}, bed=mix(mix(uSand,uSoil,Real(.35))*Real(.8),silt,s.mud), deep=mix(color(look.water),silt*Real(.45),s.mud);      // a creek runs over mud, not over the sand of a beach
            const auto through=[&](double k) { return exp2(most(least(above,zero)*Real((2*k+.03)*1.4427),Real(-40))); };
            const Three<Real> seen{deep.x+(bed.x-deep.x)*through(.34),deep.y+(bed.y-deep.y)*through(.055),deep.z+(bed.z-deep.z)*through(.022)};
            under=pick(above<=zero,unit,zero);
            col=mix(col,seen,under);
        }
        // Ice: on land no crevasse is deep enough to show rock, but a wall is.
        const auto floating=s.iced>Real(1.5);
        const Real frozen=clamp01(s.iced)*pick(floating,unit,unit-smooth(.38,.50,steep)), glaze=s.glaze*pick(s.iced>zero,frozen,unit);
        if (any(s.iced<zero)) {
            const auto on=s.iced<zero; const Real white=pick(on,(s.rime+s.glaze-Real(1-look.crust.dust))*Real(look.crust.pure),zero), l=luma(col)*Real(1.22);
            col=mix(col,Three<Real>{l*Real(.985),l,l*Real(1.03)},white);
            col.x*=pick(on,s.icing.x,unit); col.y*=pick(on,s.icing.y,unit); col.z*=pick(on,s.icing.z,unit);
        }
        col=mix(col,s.icing,frozen);
        const Real white=mix(pick(s.iced<zero,s.rime,snow),pick(above>zero,unit-s.glaze,zero),frozen);
        const Real herb=grass*(unit-sandy)*(unit-frozen), dryLand=unit-under, open=dryLand*(unit-snow)*(unit-frozen);
        const auto byte=[](float v) { return std::uint8_t(std::clamp(v,0.f,1.f)*255+.5f); };
        // Rock above 700 C glows. Its light is counted as a share of the star's, by Planck's law at 610, 550 and 465 nm, so that it stands in the colour.
        // A melt lies under a skin some hundreds of degrees cooler, torn open between its plates. At night it is lost with the starlight: the colour is all that a tile carries.
        if (look.starRad>0 && look.hotC>700) { const Real skin=smooth(.02,.22,root(mott*mott+Real(1e-4)))*Real(.7)+smooth(.02,.3,root(finest*finest+Real(1e-4)))*Real(.3); for (int l=0;l<kLanes;++l) {
            const double k=std::max(300.,double(temp[l])+423-(temp[l]>1100 ? 650*double(skin[l]) : 150)), a=1/k-1/look.starK, w=1/(look.starRad*look.starRad);
            col.x[l]+=float(std::min(.9,std::exp(-23586*a)*w)); col.y[l]+=float(std::min(.9,std::exp(-26160*a)*w)); col.z[l]+=float(std::min(.9,std::exp(-30942*a)*w));
        } }
        const Three<Real> shown{root(most(col.x,Real(.002))),root(most(col.y,Real(.002))),root(most(col.z,Real(.002)))};
        const Real sands=pick(above<=zero,look.sea ? unit : zero,zero)+open*sandy, rocks=open*(unit-sandy)*rocky, soils=airless ? zero : open*(unit-sandy)*(unit-rocky), tops=pick(white>Real(.4),zero,s.keep)*dryLand*(unit-frozen);
        // Before the grasses no turf hides what the trees round a clearing have dropped: leaves, twigs and moss lie in patches. Only close by, no tree is planted from tiles as fine as these.
        const Real woods=look.ferns && look.canopy && step<=.16 ? most(tops,open*(unit-rocky*Real(.7))*smooth(-.20,.12,mid*Real(.35)+fine*Real(.6)+finest*Real(.6))*Real(.74)) : tops;
        const Real damp=look.sea ? most(under,smooth(2.5,.3,above)*(unit-frozen)) : zero;
        for (int l=0;l<kLanes;++l) {
            Cover& c=out[l];
            c.sand=byte(sands[l]); c.soil=byte(soils[l]); c.rock=byte(rocks[l]); c.snow=byte(white[l]*dryLand[l]); c.ice=byte(glaze[l]); if (look.flows) c.lava=c.rock=byte(1-sands[l]*.35f), c.soil=0, c.sand=byte(sands[l]*.35f);
            c.grass=byte(herb[l]*open[l]); c.trees=byte(woods[l]); c.wet=byte(damp[l]);
            if (paved) c.open=byte(s.sky[l]);
            c.color[0]=byte(shown.x[l]); c.color[1]=byte(shown.y[l]); c.color[2]=byte(shown.z[l]);
            c.silt=byte(s.mud[l]*under[l]);
        }
    }
};
} // namespace genesis::planet
