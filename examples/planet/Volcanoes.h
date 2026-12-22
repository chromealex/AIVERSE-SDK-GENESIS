#pragma once
// Volcanoes and hot springs of the sea floor: a Surface laid over another one, under Seabed.h. It lifts the bed to the measured
// summit, cuts the crater or the caldera, and says where the lava is young and what the springs have stained.
//
// The places on the Earth are real: position, depth of the summit, height, size of the caldera are measured (docs/volcanoes.md names
// the sources); ravines, flows and the shape of a vent are drawn. A computed planet has volcanoes where its own seed puts them.
//
// Everything is worked out in doubles from the direction alone, so tiles meet; `step` only hides what a mesh cannot carry.
#include "Tile.h"
#include <algorithm>
#include <array>
#include <memory>
#include <span>
#include <string_view>
#include <utility>
#include <vector>

namespace genesis::planet {

struct Volcano {
    enum Fire : std::uint8_t { None, Ash, Pillows, Fissure };           // bursts of ash and gas; lobes of lava from a vent; a crack in a ridge
    enum Smoke : std::uint8_t { Clear, Black, White, Carbonate, Gas };  // hot springs: sulphides, silica and sulphur, lime towers, drops of liquid CO2
    enum Bed : std::uint8_t { Basalt, Iron, Ashes, Pumice, Mats };      // what lies round about: mats of iron bacteria; ash with boulders; rafts of pumice blocks; white mats
    const char* id="";
    double lat=0, lon=0;
    double top=1000, wide=5000;             // depth of the highest place; radius of the foot, m
    double stretch=1, axis=0;               // length of the foot over its width; where it points, degrees from the north to the east
    double rim=0, oval=1, pit=0;            // half width of the crater, its length over its width, its depth
    double cone=0, coneWide=0;              // a young cone inside it
    double young=0;                         // radius of bare young lava round the vent, m
    Fire fire=None; double fireEast=0, fireNorth=0;         // of the vent from the middle, m
    Smoke smoke=Clear; double smokeEast=0, smokeNorth=0;    // of the springs
    int chimneys=0; double tallest=0;       // of the springs, m
    Bed bed=Basalt;
};

inline constexpr Volcano kEarthVolcanoes[]={
    {.id="axial",.lat=45.95,.lon=-130,.top=1410,.wide=11000,.stretch=1.7,.axis=-20,.rim=1500,.oval=2.67,.pit=110,.young=2600,.smoke=Volcano::Black,.smokeEast=-1070,.smokeNorth=-1850,.chimneys=9,.tallest=5},
    {.id="kamaehuakanaloa",.lat=18.92,.lon=-155.27,.top=975,.wide=11000,.stretch=1.9,.axis=-12,.rim=500,.pit=300,.young=1500,.smoke=Volcano::White,.smokeEast=120,.smokeNorth=-180,.chimneys=5,.tallest=1.2,.bed=Volcano::Iron},
    {.id="kolumbo",.lat=36.525,.lon=25.4833,.top=10,.wide=4200,.rim=750,.pit=495,.smoke=Volcano::White,.smokeEast=230,.smokeNorth=260,.chimneys=12,.tallest=4,.bed=Volcano::Iron},
    {.id="marsili",.lat=39.25,.lon=14.3944,.top=450,.wide=15000,.stretch=2.3,.axis=12,.young=350,.bed=Volcano::Iron},
    {.id="west-mata",.lat=-15.1,.lon=-173.75,.top=1174,.wide=4600,.stretch=1.4,.axis=62,.young=420,.fire=Volcano::Pillows,.fireEast=-55,.fireNorth=-75},
    {.id="nw-rota-1",.lat=14.601,.lon=144.775,.top=517,.wide=8000,.young=160,.fire=Volcano::Ash,.fireNorth=-45,.bed=Volcano::Ashes},
    {.id="brothers",.lat=-34.8667,.lon=179.0667,.top=1350,.wide=6000,.stretch=1.3,.axis=-45,.rim=1500,.oval=1.12,.pit=500,.cone=350,.coneWide=750,.smoke=Volcano::Black,.smokeEast=-880,.smokeNorth=880,.chimneys=16,.tallest=8},
    {.id="havre",.lat=-31.11,.lon=-179,.top=720,.wide=9000,.rim=2250,.pit=800,.bed=Volcano::Pumice},
    {.id="hunga",.lat=-20.545,.lon=-175.3925,.top=20,.wide=10000,.rim=2400,.pit=830,.bed=Volcano::Ashes},
    {.id="kick-em-jenny",.lat=12.3,.lon=-61.64,.top=185,.wide=2700,.rim=160,.pit=55,.smoke=Volcano::Gas,.chimneys=4,.tallest=1.6,.bed=Volcano::Iron},
    {.id="kavachi",.lat=-8.9936,.lon=157.9725,.top=20,.wide=4000,.rim=55,.pit=14,.young=200,.fire=Volcano::Ash,.bed=Volcano::Ashes},
    {.id="fani-maore",.lat=-12.91,.lon=45.71,.top=2580,.wide=2500,.stretch=1.25,.axis=-50,.young=2600},
    {.id="vailuluu",.lat=-14.215,.lon=-169.0583,.top=590,.wide=17000,.stretch=1.2,.axis=90,.rim=1000,.pit=400,.cone=300,.coneWide=520,.young=500},
    {.id="tagoro",.lat=27.6153,.lon=-18.0264,.top=89,.wide=500,.rim=30,.pit=9,.young=320,.smoke=Volcano::Gas,.bed=Volcano::Mats},
    {.id="ahyi",.lat=20.42,.lon=145.03,.top=75,.wide=5200,.rim=120,.pit=45,.young=200,.smoke=Volcano::Gas,.bed=Volcano::Mats},
    {.id="macdonald",.lat=-28.9783,.lon=-140.2583,.top=40,.wide=21000,.young=700},
    {.id="davidson",.lat=35.7167,.lon=-122.7167,.top=1250,.wide=6500,.stretch=3.2,.axis=42},
    {.id="bowie",.lat=53.3,.lon=-135.63,.top=24,.wide=12000,.stretch=2.2,.axis=45},
    {.id="east-pacific-rise",.lat=9.83,.lon=-104.29,.top=2500,.wide=5000,.stretch=3,.axis=-8,.young=900,.fire=Volcano::Fissure,.fireEast=70,.fireNorth=40,.smoke=Volcano::Black,.chimneys=9,.tallest=8},
    {.id="tag",.lat=26.1367,.lon=-44.8267,.top=3620,.wide=4000,.cone=50,.coneWide=130,.smoke=Volcano::Black,.chimneys=14,.tallest=9},
    {.id="rainbow",.lat=36.23,.lon=-33.902,.top=2290,.wide=4000,.smoke=Volcano::Black,.chimneys=12,.tallest=10},
    {.id="lucky-strike",.lat=37.2933,.lon=-32.2733,.top=1700,.wide=6500,.rim=160,.pit=25,.young=300,.smoke=Volcano::Black,.smokeEast=210,.chimneys=11,.tallest=9},
    {.id="endeavour",.lat=47.9487,.lon=-129.0981,.top=2200,.wide=5000,.stretch=3,.axis=20,.smoke=Volcano::Black,.chimneys=15,.tallest=20},
    {.id="kairei",.lat=-25.3195,.lon=70.04,.top=2420,.wide=4000,.smoke=Volcano::Black,.chimneys=10,.tallest=8},
    {.id="beebe",.lat=18.5466,.lon=-81.7182,.top=4957,.wide=5000,.smoke=Volcano::Black,.chimneys=9,.tallest=9},
    {.id="lokis-castle",.lat=73.55,.lon=8.15,.top=2300,.wide=4000,.smoke=Volcano::Black,.chimneys=9,.tallest=11,.bed=Volcano::Mats},
    {.id="lost-city",.lat=30.125,.lon=-42.1183,.top=750,.wide=8000,.smoke=Volcano::Carbonate,.chimneys=16,.tallest=60},
    {.id="nw-eifuku",.lat=21.485,.lon=144.043,.top=1535,.wide=5500,.smoke=Volcano::Gas,.smokeEast=60,.smokeNorth=-90,.chimneys=5,.tallest=.8,.bed=Volcano::Mats},
};

class Volcanoes final : public Surface {
public:
    /// What lies on the bed there, shares 0..1: bare young lava, crusts of the springs, how pale these are, and how much of its shape is the volcano's own.
    struct Skin { float lava=0, crust=0, pale=0, own=0, iron=0, ash=0, pumice=0, mats=0, stack=0; };       // stack: how thick blocks lie

    Volcanoes(std::unique_ptr<Surface> land, std::span<const Volcano> all) : land_(std::move(land)), R_(land_->radius()) { for (const auto& v:all) put(v); }
    /// Volcanoes of a planet nobody has seen: `count` tries on its deep sea floor.
    static std::vector<Volcano> imagine(const Surface& land, std::uint32_t seed, int count) {
        std::vector<Volcano> out;
        std::uint32_t h=seed*0x9E3779B1u^0x5bd1e995u;
        const auto next=[&] { h=(h^h>>15)*0x2C1B3C6Du+0x6D2B79F5u; const std::uint32_t t=(h^h>>14)*(h|61u); return (t^t>>12)/4294967296.; };
        for (int k=0;k<count;++k) {
            const double y=next()*2-1, a=next()*2*kPi, b=next(), c=next(), e=next(), f=next(), g=next();
            const Vec d{std::sqrt(1-y*y)*std::cos(a),y,std::sqrt(1-y*y)*std::sin(a)};
            const double deep=land.sea()-land.height(d,4000);
            if (!(deep>900)) continue;
            Volcano v;
            v.id="computed"; v.lat=latitude(d); v.lon=longitude(d);
            v.top=std::max(60.,deep*(.25+.55*b)); v.wide=std::clamp((deep-v.top)*(3.4+2*c),1500.,16000.);
            v.stretch=1+.9*e*e; v.axis=f*360;
            if (g<.45) { v.rim=v.wide*(.05+.12*c); v.pit=v.rim*(.25+.2*b); }
            const double from=v.rim>0 ? v.rim*.35 : 60, to=a*3;
            v.fireEast=from*std::cos(to); v.fireNorth=from*std::sin(to); v.smokeEast=-v.fireNorth*.8; v.smokeNorth=v.fireEast*.8;
            if (e<.4) { v.fire=f<.4 ? Volcano::Pillows : f<.7 ? Volcano::Ash : Volcano::Fissure; v.young=300+600*c; }
            if (f>.3) { v.smoke=v.top>700 ? (c<.8 ? Volcano::Black : Volcano::White) : Volcano::Gas; v.chimneys=v.top>700 ? 5+int(9*b) : 0; v.tallest=4+9*g; }
            out.push_back(v);
        }
        return out;
    }

    const Surface& land() const { return *land_; }
    const Surface* under() const override { return land_.get(); }
    double radius() const override { return R_; }
    double sea() const override { return land_->sea(); }
    double height(Vec direction, double step) const override {
        const Vec d=normalize(direction);
        double h=land_->height(d,step);
        for (const Peak& p:peaks_) h=lift(p,d,step,h);
        return h;
    }
    void heights(const std::array<Vec,8>& d, double step, std::array<double,8>& h) const override {
        land_->heights(d,step,h);
        for (const Peak& p:peaks_) for (std::size_t i=0;i<8;++i) h[i]=lift(p,d[i],step,h[i]);
    }
    void fill(const Tile& tile, int n, double* height, Cover* cover) const override {
        land_->fill(tile,n,height,cover);
        const Vec mid=tile.at(.5,.5);
        const double half=length(tile.at(0,0)-mid)*1.15, step=tile.side(R_)/n;
        for (const Peak& p:peaks_) {
            if (length(p.at-mid)>half+p.reach/R_) continue;
            for (int j=0;j<n+3;++j) for (int i=0;i<n+3;++i) {
                double& h=height[j*(n+3)+i];
                h=lift(p,normalize(tile.at(double(i-1)/n,double(j-1)/n)),step,h);
            }
        }
    }
    bool near(const Tile& tile) const {
        const Vec mid=tile.at(.5,.5); const double half=length(tile.at(0,0)-mid)*1.15;
        return std::any_of(peaks_.begin(),peaks_.end(),[&](const Peak& p) { return length(p.at-mid)<half+p.reach/R_; });
    }
    Skin skin(Vec d) const {
        Skin o;
        for (const Peak& p:peaks_) {
            double x, y;
            if (!local(p,d,x,y)) continue;
            const auto& v=p.v;
            { const double c=x*p.si+y*p.co, e=x*p.co-y*p.si; o.own=std::max(o.own,float(ramp(1,.55,std::hypot(c/v.stretch,e)/v.wide))); }
            if (v.bed!=Volcano::Basalt) {
                const bool wide=v.bed==Volcano::Ashes || v.bed==Volcano::Pumice; const double u=wide ? x : x-v.smokeEast, w=wide ? y : y-v.smokeNorth;
                const float here=float(wide ? ramp(.60,.35,std::hypot(u,w)/v.wide) : ramp(1.15,.25,std::hypot(u,w)/(v.bed==Volcano::Iron ? 75 : 48)+.35*wavy(u,w,17,p.seed+45)));
                if (v.bed==Volcano::Iron) o.iron=std::max(o.iron,here); else if (v.bed==Volcano::Mats) o.mats=std::max(o.mats,here); else if (v.bed==Volcano::Ashes) { o.ash=std::max(o.ash,here); o.stack=std::max(o.stack,.75f*here); } else { o.pumice=std::max(o.pumice,here); o.stack=std::max(o.stack,here); }
            }
            if (v.young>0) {                        // flows end in tongues
                const bool vent=v.fire!=Volcano::None;
                const double u=x-(vent ? v.fireEast : 0), w=y-(vent ? v.fireNorth : 0), r=std::hypot(u,w)/v.young;
                if (r<1.5) o.lava=std::max(o.lava,float(ramp(1.02,.86,r+.34*wavy(u,w,v.young*.5,p.seed+41)+.17*wavy(u,w,v.young*.17,p.seed+42))));
            }
            if (v.smoke!=Volcano::Clear) {
                const double u=x-v.smokeEast, w=y-v.smokeNorth, wide=v.smoke==Volcano::Carbonate ? 90 : 28+2.2*v.chimneys, r=std::hypot(u,w)/wide;
                if (r<1.6) { o.crust=std::max(o.crust,float(ramp(1.1,.35,r+.5*wavy(u,w,9,p.seed+43)+.3*wavy(u,w,3,p.seed+44)))); if (v.smoke!=Volcano::Black) o.pale=v.smoke==Volcano::Carbonate ? 1.f : .6f; }
            }
        }
        return o;
    }
    std::size_t size() const { return peaks_.size(); }
    const Volcano& operator[](std::size_t i) const { return peaks_[i].v; }
    /// Direction of a place so many metres east and north of a volcano's middle.
    Vec at(std::size_t i, double east, double north) const { const Peak& p=peaks_[i]; return normalize(p.at+p.east*(east/R_)+p.north*(north/R_)); }

private:
    struct Peak { Volcano v; Vec at, east, north; double reach, co, si; std::uint32_t seed; };
    std::unique_ptr<Surface> land_;
    double R_;
    std::vector<Peak> peaks_;

    void put(const Volcano& v) {
        Peak p; p.v=v; p.at=direction(v.lat,v.lon);
        p.east=normalize(std::fabs(p.at.y)>.9999 ? Vec{0,0,1} : cross({0,1,0},p.at)); p.north=cross(p.at,p.east);
        p.reach=v.wide*std::max(v.stretch,1.)*1.25; p.co=std::cos(v.axis*kPi/180); p.si=std::sin(v.axis*kPi/180);
        p.seed=std::uint32_t(std::int64_t(std::floor(v.lat*1000)))*7919u+std::uint32_t(std::int64_t(std::floor(v.lon*1000)))*104729u;
        peaks_.push_back(p);
    }
    static double ramp(double a, double b, double x) { const double t=std::clamp((x-a)/(b-a),0.,1.); return t*t*(3-2*t); }
    static double mix(double a, double b, double t) { return a+(b-a)*t; }
    /// Gradient noise on the volcano's own plane, about -1..1, waves of `l` metres.
    static double wavy(double x, double y, double l, std::uint32_t s) {
        { const double a=double(s%97u)*.0648, c=std::cos(a), q=std::sin(a), was=x; x=(was*c-y*q)/l; y=(was*q+y*c)/l; }    // no two waves share their lattice's directions
        const double fx=std::floor(x), fy=std::floor(y), u=x-fx, w=y-fy;
        const auto corner=[&](int i, int j) {
            std::uint32_t h=s*0x9E3779B1u^std::uint32_t(std::int64_t(fx)+i)*0x85EBCA77u; h^=h>>15; h=(h^std::uint32_t(std::int64_t(fy)+j))*0xC2B2AE3Du; h^=h>>13; h*=0x27D4EB2Fu; h^=h>>16;
            return ((h&0xffffu)/32767.5-1)*(u-i)+((h>>16)/32767.5-1)*(w-j);
        };
        const auto fade=[](double t) { return t*t*t*(t*(t*6-15)+10); };
        return mix(mix(corner(0,0),corner(1,0),fade(u)),mix(corner(0,1),corner(1,1),fade(u)),fade(w))*1.5;
    }
    bool local(const Peak& p, Vec d, double& x, double& y) const {
        const Vec q=d-p.at;
        if (dot(q,q)*R_*R_>p.reach*p.reach) return false;
        x=dot(q,p.east)*R_; y=dot(q,p.north)*R_;
        return true;
    }
    double lift(const Peak& p, Vec d, double step, double base) const {
        double x, y;
        if (!local(p,d,x,y)) return base;
        const Volcano& v=p.v;
        const double shown=ramp(.6,2,v.wide/step), level=land_->sea();
        if (shown<=0) return base;
        const auto seen=[&](double l) { return ramp(1.9,3.6,l/step); };
        // Along the axis and across it; the outline is never a circle.
        const double a=x*p.si+y*p.co, b=x*p.co-y*p.si, round=std::hypot(a,b)+1e-6;
        const double bent=1+.16*wavy(a/round*2.1+7,b/round*2.1,1,p.seed+1)+.07*wavy(a/round*5,b/round*5+3,1,p.seed+2);
        const double r=std::hypot(a/v.stretch,b)*bent;
        const double edge=v.rim>0 ? std::hypot(a/v.oval,b)*(1+.10*wavy(a/round*3,b/round*3+11,1,p.seed+3)+(bent-1)*.4) : 0;
        const double t=v.rim>0 ? std::max(0.,(r-v.rim)/(v.wide-v.rim)) : r/v.wide;
        if (t>=1 && edge>=v.rim*1.2) return base;
        const double u=v.rim>0 ? std::min(t,1.) : std::min(std::sqrt(t*t+.0016)-.04+.0008*t,1.), share=std::pow(1-u,1.55)*(1-.35*u)*ramp(1,.9,u);         // steep above, a long foot below
        const double summit=level-v.top;
        const double tall=std::max(summit-base,0.);
        double h=base+(summit-base)*share;
        // Ravines down the flanks, ribs between them, slides; the summit itself keeps its measured height.
        const double flank=ramp(.03,.35,u)*(1-u), much=std::min(tall,v.wide*.35);
        const double sway=.9*wavy(x,y,v.wide*.35,p.seed+5)+.35*wavy(x,y,v.wide*.12,p.seed+11);
        const double soft=round+v.wide*.003;                                                    // no wedge in the very middle
        const double ribs=.6*std::fabs(wavy(a/soft*2.6+sway,b/soft*2.6-sway*.7,1,p.seed+4))+.4*ramp(.15,.5,u)*std::fabs(wavy(a/soft*6.5+sway*1.7,b/soft*6.5+sway,1,p.seed+12));
        h+=much*flank*(.13*(ribs-.25)*seen(v.wide*.2)+.12*wavy(x,y,v.wide*.32,p.seed+6)*seen(v.wide*.32));
        double low=1;
        if (v.rim>0) {
            low=ramp(.93,1.06,edge/v.rim);                                                      // walls stand steep over the floor
            const double foot=ramp(.55,.93,edge/v.rim), floor=summit-v.pit+v.pit*.13*foot+v.pit*.05*wavy(x,y,v.rim*.45,p.seed+7);
            const double wall=summit-v.pit*.30*ramp(1,.93,edge/v.rim)*(.6+.5*wavy(x,y,v.rim*.25,p.seed+8));     // the ring slid down in steps
            const double lip=summit-v.pit*.16*(.5+.5*wavy(a/round*1.7,b/round*1.7+5,1,p.seed+9))*ramp(1.35,1.02,edge/v.rim);
            h=mix(mix(floor,std::min(wall,h),ramp(.86,.96,edge/v.rim)),h+lip-summit,low);
        }
        if (v.cone>0) {
            const double off=v.rim>0 ? v.rim*.33 : 0, c=std::hypot(x-off*.6,y+off*.8)/v.coneWide*(1+.12*wavy(x,y,v.coneWide*.6,p.seed+10));
            if (c<1) h+=v.cone*(v.rim>0 ? std::pow(1-c,1.25) : 1-c*c)*(1+.10*(ribs-.3)*ramp(0,.3,c))*seen(v.coneWide);
        }
        // Flows and blocks: waves from a kilometre down to where the bed's own forms take over.
        const double rough=(.35+.65*low)*ramp(1,.8,u)*std::clamp(tall/300,.15,1.)*(v.rim>0 ? 1 : .2+.8*ramp(0,.12,u));
        for (double l=std::min(v.wide*.16,1600.);l>40;l*=.5) {
            const double k=seen(l);
            if (k<=0) break;
            const double q=wavy(x,y,l,p.seed+20+std::uint32_t(l));
            h+=k*rough*l*.055*((.42-std::fabs(q)*1.5)*.6+q*.5);
        }
        if (v.fire!=Volcano::None) h+=vent(p,x-v.fireEast,y-v.fireNorth,step);
        // Nothing but an island's own rocks may stand out of the water.
        if (base<level) h=std::min(h,level-std::min(v.top,3.));
        return mix(base,h,shown);
    }
    // The mouth: a funnel in its own ash, or a crack between walls of its own lava.
    double vent(const Peak& p, double x, double y, double step) const {
        const auto seen=[&](double l) { return ramp(1.5,3.5,l/step); };
        const double r=std::hypot(x,y);
        if (r>160) return 0;
        const double rag=1+.22*wavy(x,y,11,p.seed+31)+.10*wavy(x,y,3.7,p.seed+32);
        if (p.v.fire==Volcano::Ash) return seen(30)*(9*std::exp(-(r/34)*(r/34))-11*ramp(12,4.5,r*rag));
        const double along=x*p.si+y*p.co, across=x*p.co-y*p.si+3*wavy(along,0,23,p.seed+33)+.9*wavy(along,0,6,p.seed+34);
        const double half=p.v.fire==Volcano::Fissure ? 55 : 5, end=ramp(half+4,half,std::fabs(along)), c=std::fabs(across)*rag;
        return seen(12)*end*2.2*std::exp(-(c/8)*(c/8))-seen(3)*end*2.8*ramp(1.7,.7,c)+(p.v.fire==Volcano::Pillows ? seen(40)*4*std::exp(-(r/17)*(r/17)) : 0);
    }
};
} // namespace genesis::planet
