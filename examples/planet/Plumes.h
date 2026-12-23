#pragma once
// Eruptions into space of four moons: where they stand, how high they go, and the ground round their mouths. No renderer here.
//
//   Enceladus  100 geysers on the tiger stripes (PlumeTables.h) and the faint curtains between them
//   Io         umbrellas of sulphur dioxide over volcanoes, lava at their mouths
//   Triton     two dark columns of 8 km that the wind carries away, as Voyager 2 filmed them
//   Europa     three places where plumes were suspected and never confirmed
//
// Places, heights and widths are measured where `source` says so (docs/plumes.md); shapes smaller than that are drawn.
// Vented lays the mouths into the ground of the moon. All is worked out in doubles from the direction alone, so tiles meet.
#include "Lake.h"
#include "PlumeTables.h"
#include "Tile.h"
#include <algorithm>
#include <array>
#include <memory>
#include <span>
#include <string_view>
#include <vector>

namespace genesis::planet {

struct Plume {
    enum Kind : std::uint8_t { Umbrella, Wind, Vapour };
    /// How sure it is: seen on pictures with its height; seen, height typical for its kind; suspected and not confirmed.
    enum Proof : std::uint8_t { Measured, Seen, Suspected };
    const char *body, *id;
    double lat, lon;                        // degrees, east
    Kind kind; Proof proof;
    double tall;                            // m: top of an umbrella, of the column of a geyser, scale height of vapour
    double wide;                            // m: how far an umbrella reaches, how long the cloud is that the wind draws, width of vapour at its foot
    float tint[3];                          // reflected colour of its dust
    float thick=.1f;                        // optical depth from the side near the foot, drawn
    double lava=0, lavaEast=0, lavaNorth=0; // radius of the open lava, m; its middle from the mouth
    double tilt=0, azimuth=0;               // of the axis, degrees; a geyser of Triton: where the wind blows
    int year=0;                             // of the picture it is drawn after
};

inline constexpr Plume kPlumes[]={
    // Io. Heights: Pele, Prometheus, Ra: McEwen et al. 1997; Tvashtar, Thor: Turtle et al. 2004; Pillan, Masubi: Lopes 2015. The others are
    // dust plumes, "typically less than 100 km" (Geissler, McMillan 2008).
    {"io","pele",-18.72,104.72,Plume::Umbrella,Plume::Measured,300e3,560e3,{.86f,.62f,.42f},.055f,9000,0,0,0,0,1979},
    {"io","prometheus",-1.52,206.07,Plume::Umbrella,Plume::Measured,75e3,125e3,{.80f,.86f,1.f},.24f,5200,3000,0,0,0,1996},
    {"io","tvashtar",62.77,236.47,Plume::Umbrella,Plume::Measured,330e3,520e3,{.70f,.82f,1.f},.075f,14000,0,0,0,0,2007},
    {"io","loki",17.9,57.4,Plume::Umbrella,Plume::Seen,90e3,140e3,{.92f,.88f,.80f},.16f,100e3,-194.37e3,-153.13e3,0,0,1979},
    {"io","amirani",24.47,245.32,Plume::Umbrella,Plume::Seen,80e3,120e3,{.86f,.88f,.95f},.17f,5000,0,0,0,0,1979},
    {"io","marduk",-29.28,150.27,Plume::Umbrella,Plume::Seen,85e3,130e3,{.92f,.80f,.66f},.15f,4000,0,0,0,0,1979},
    {"io","masubi",-49.6,303.82,Plume::Umbrella,Plume::Measured,100e3,150e3,{.84f,.88f,1.f},.15f,4500,0,0,0,0,1979},
    {"io","volund",28.62,187.5,Plume::Umbrella,Plume::Seen,75e3,115e3,{.84f,.88f,1.f},.15f,4000,0,0,0,0,1979},
    {"io","zamama",18.43,187.42,Plume::Umbrella,Plume::Seen,70e3,110e3,{.84f,.88f,1.f},.13f,3500,0,0,0,0,1996},
    // Triton. Smith, Soderblom et al. 1990: columns of 8 km, tens of metres to a kilometre in radius, clouds over 100 km long to the west.
    {"triton","mahilani",-49,2,Plume::Wind,Plume::Measured,8000,110e3,{.20f,.17f,.15f},1.3f,0,0,0,0,268,1989},
    {"triton","hili",-57,28,Plume::Wind,Plume::Measured,8000,100e3,{.24f,.20f,.18f},1.1f,0,0,0,0,274,1989},
    // Europa. The magnetometer of Galileo, December 1997 (Jia et al. 2018); Hubble in transit, 2014 and 2016 (Sparks et al. 2017); Hubble in the light
    // of hydrogen, 2012 (Roth et al. 2014), whose own authors gave it up as evidence in 2026.
    {"europa","galileo-e12",-5,115,Plume::Vapour,Plume::Suspected,150e3,9000,{.80f,.90f,1.f},.030f,0,0,0,15,90,1997},
    {"europa","pwyll",-16.4,84.3,Plume::Vapour,Plume::Suspected,25e3,6000,{.80f,.90f,1.f},.045f,0,0,0,0,0,2014},
    {"europa","roth-2012",-75,-90,Plume::Vapour,Plume::Suspected,200e3,14000,{.80f,.90f,1.f},.022f,0,0,0,0,0,2012},
};

struct Axes3 { Vec up, east, north; };
inline Axes3 standing(Vec d) { const Vec e=normalize(std::fabs(d.y)>.99999 ? Vec{0,0,1} : cross({0,1,0},d)); return {d,e,cross(d,e)}; }
/// Unit vector so many degrees from the vertical, its azimuth from the north to the east.
inline Vec leaning(const Axes3& a, double tilt, double azimuth) { tilt*=kPi/180; azimuth*=kPi/180; return a.up*std::cos(tilt)+(a.east*std::sin(azimuth)+a.north*std::cos(azimuth))*std::sin(tilt); }

/// The stripes: unit vectors, metres along each, and where the open crack runs inside the trough.
class Stripes {
public:
    static constexpr double kRadius=252100, kDeep=430, kHalf=950, kRidge=1500;       // depth, half width, where the ridge has its crest, m
    struct Near { double away=1e30, along=0; int crack=-1; };
    static const Stripes& get() { static const Stripes s; return s; }

    int size() const { return int(lines_.size()); }
    double length_(int c) const { return lines_[std::size_t(c)].along.back(); }
    /// Signed metres to the nearest crack, metres along it. Beyond `reach` nothing is looked for.
    Near nearest(Vec d, double reach) const {
        Near best;
        if (d.y>-.9) return best;
        for (std::size_t c=0;c<lines_.size();++c) {
            const Line& l=lines_[c];
            if (length(d-l.middle)*kRadius>l.reach+reach) continue;
            for (std::size_t i=0;i<l.legs.size();++i) {
                const Leg& g=l.legs[i]; const Vec p=(d-l.at[i])*kRadius;
                if (dot(p,p)>(g.length+reach)*(g.length+reach)) continue;
                const double u=dot(p,g.on), v=dot(p,g.aside), e=std::clamp(u,0.,g.length), away=std::sqrt((u-e)*(u-e)+v*v);
                if (away<std::fabs(best.away)) best={v<0 ? -away : away,l.along[i]+e,int(c)}, reach=std::min(reach,away);
            }
        }
        return best;
    }
    Vec at(int crack, double along) const {
        const Line& l=lines_[std::size_t(crack)]; std::size_t i=0; while (i+2<l.at.size() && l.along[i+1]<along) ++i;
        return normalize(l.at[i]+(l.at[i+1]-l.at[i])*std::clamp((along-l.along[i])/(l.along[i+1]-l.along[i]),0.,1.));
    }
    /// How far the open crack lies aside of the line, m.
    static double sway(double along, int crack) { const std::uint32_t s=std::uint32_t(crack)*17u+3u; return 150*wave(along/2300,s)+34*wave(along/410,s+1)+9*wave(along/90,s+2)+2.6*wave(along/21,s+3)+.7*wave(along/5.3,s+4); }
    /// The mouth's place in the crack: a direction.
    Vec mouth(int crack, double along) const {
        const Vec a=at(crack,along), t=normalize(at(crack,std::min(along+5,length_(crack)))-at(crack,std::max(along-5,0.)));
        return normalize(a+cross(a,t)*(sway(along,crack)/kRadius));
    }
    /// Smooth noise on a line, -1..1.
    static double wave(double x, std::uint32_t s) {
        const double f=std::floor(x), t=x-f, u=t*t*(3-2*t);
        const auto r=[&](double c) { std::uint32_t h=(std::uint32_t(std::int64_t(c))*0x9E3779B1u)^(s*0x85EBCA77u); h^=h>>15; h*=0xC2B2AE3Du; h^=h>>13; h*=0x27D4EB2Fu; h^=h>>16; return h/2147483648.-1; };
        return r(f)*(1-u)+r(f+1)*u;
    }
private:
    struct Leg { Vec on, aside; double length=0; };
    struct Line { std::vector<Vec> at; std::vector<double> along; std::vector<Leg> legs; Vec middle; double reach=0; };
    std::vector<Line> lines_;
    Stripes() {
        for (std::size_t c=0;c+1<std::size(kCrackFrom);++c) {
            Line l;
            for (int i=kCrackFrom[c];i<kCrackFrom[c+1];++i) { const Vec d=direction(kCracks[i].lat,kCracks[i].lon); l.along.push_back(l.at.empty() ? 0 : l.along.back()+length(d-l.at.back())*kRadius); l.at.push_back(d); }
            for (std::size_t i=0;i+1<l.at.size();++i) { const Vec ab=(l.at[i+1]-l.at[i])*kRadius, t=normalize(ab); l.legs.push_back({t,cross(l.at[i],t),length(ab)}); }
            Vec m; for (const Vec& v:l.at) m=m+v;
            l.middle=normalize(m); for (const Vec& v:l.at) l.reach=std::max(l.reach,length(v-l.middle)*kRadius);
            lines_.push_back(std::move(l));
        }
    }
};

/// A geyser of Enceladus on the ground.
struct Jet { Vec at, axis; int crack=-1; double along=0; float strength=1; };
inline const std::vector<Jet>& jetsOfEnceladus() {
    static const std::vector<Jet> all=[] {
        std::vector<Jet> out; const auto& s=Stripes::get(); std::uint32_t k=0;
        for (const auto& j:kJets) {
            Jet o; o.at=direction(j.lat,j.lon); o.crack=j.crack;
            if (j.crack>=0) { o.along=s.nearest(o.at,20000).along; double best=1e30; const double whole=s.length_(j.crack); for (double a=0;a<=whole;a+=100) { const double r=length(s.at(j.crack,a)-o.at); if (r<best) { best=r; o.along=a; } } o.at=s.mouth(j.crack,o.along); }
            // Tilts beyond 30 degrees do not agree with where the snow falls (Southworth et al. 2019): such jets lean less here.
            o.axis=leaning(standing(o.at),std::min(double(j.tilt),30.),j.azimuth);
            o.strength=float(.62+.38*Stripes::wave(++k*1.37,91)+.25*(j.crack==0 || j.crack==2));    // Damascus and Baghdad blow hardest
            out.push_back(o);
        }
        return out; }();
    return all;
}

/// Where the lava of a plume of Io lies: the axes of its middle.
inline Axes3 lakeOf(const Plume& p, double R) { const auto a=standing(direction(p.lat,p.lon)); return standing(normalize(a.up+a.east*(p.lavaEast/R)+a.north*(p.lavaNorth/R))); }

class Vented final : public Surface {
public:
    static bool knows(std::string_view name) { return name=="Enceladus" || name=="Io" || name=="Triton"; }
    static std::unique_ptr<Surface> over(std::unique_ptr<Surface> land, std::string_view name) {
        if (!land || !knows(name)) return land;
        return std::make_unique<Vented>(std::move(land),name);
    }
    Vented(std::unique_ptr<Surface> land, std::string_view name) : land_(std::move(land)), R_(land_->radius()), ice_(name=="Enceladus") {
        for (const auto& p:kPlumes) if (std::string_view(p.body)==(name=="Io" ? "io" : name=="Triton" ? "triton" : "")) {
            const auto a=standing(direction(p.lat,p.lon)); const double wide=p.lava>3e4 ? 210e3 : p.lava*4; spots_.push_back({&p,a,lakeOf(p,R_),p.kind==Plume::Wind ? 26000. : std::max(wide+std::hypot(p.lavaEast,p.lavaNorth),3000.),wide});
        }
        if (ice_) for (const auto& j:jetsOfEnceladus()) { mouths_.push_back(j.at); axes_.push_back(standing(j.at)); }
    }
    const Surface& land() const { return *land_; }
    const Surface* under() const override { return land_.get(); }
    double radius() const override { return R_; }
    double sea() const override { return land_->sea(); }
    double warmth(Vec d) const override { return land_->warmth(d); }
    double height(Vec direction, double step) const override { const Vec d=normalize(direction); const double h=land_->height(d,step); return h+shape(d,step,h,nullptr); }
    void fill(const Tile& tile, int n, double* height, Cover* cover) const override {
        land_->fill(tile,n,height,cover);
        const Vec mid=tile.at(.5,.5); const double step=tile.side(R_)/n, half=length(tile.at(0,0)-mid)*1.15*R_;
        if (ice_ ? mid.y>-.9+half/R_ || (std::fabs(Stripes::get().nearest(mid,half+kReach).away)>half+kReach && !anyMouth(mid,half+400))
                 : std::none_of(spots_.begin(),spots_.end(),[&](const Spot& s) { return length(s.axes.up-mid)*R_<half+s.reach; })) return;
        std::vector<int> near; for (std::size_t i=0;i<mouths_.size();++i) if (length(mouths_[i]-mid)*R_<half+410) near.push_back(int(i));
        for (int j=0;j<n+3;++j) for (int i=0;i<n+3;++i) { const std::size_t k=std::size_t(j*(n+3)+i); height[k]+=shape(normalize(tile.at(double(i-1)/n,double(j-1)/n)),step,height[k],&cover[k],&near); if (ice_) cover[k].snow=std::min<int>(cover[k].snow,255-cover[k].ice); }      // frost, clear ice and dust are shares of one ground
    }

private:
    static constexpr double kReach=4200;
    struct Spot { const Plume* plume; Axes3 axes, lake; double reach, wide; mutable double level=1e30; };
    std::unique_ptr<Surface> land_; double R_; bool ice_;
    std::vector<Spot> spots_; std::vector<Vec> mouths_; std::vector<Axes3> axes_;

    static double ramp(double a, double b, double x) { const double t=std::clamp((x-a)/(b-a),0.,1.); return t*t*(3-2*t); }
    bool anyMouth(Vec d, double reach) const { for (const Vec& m:mouths_) if (length(m-d)*R_<reach) return true; return false; }
    /// Gradient noise on a plane, about -1..1, waves of l metres.
    static double wavy(double x, double y, double l, std::uint32_t s) {
        { const double a=double(s%97u)*.0648, c=std::cos(a), q=std::sin(a), was=x; x=(was*c-y*q)/l; y=(was*q+y*c)/l; }
        const double fx=std::floor(x), fy=std::floor(y), u=x-fx, w=y-fy;
        const auto corner=[&](int i, int j) {
            std::uint32_t h=s*0x9E3779B1u^std::uint32_t(std::int64_t(fx)+i)*0x85EBCA77u; h^=h>>15; h=(h^std::uint32_t(std::int64_t(fy)+j))*0xC2B2AE3Du; h^=h>>13; h*=0x27D4EB2Fu; h^=h>>16;
            return ((h&0xffffu)/32767.5-1)*(u-i)+((h>>16)/32767.5-1)*(w-j); };
        const auto fade=[](double t) { return t*t*t*(t*(t*6-15)+10); }; const auto mix=[](double a, double b, double t) { return a+(b-a)*t; };
        return mix(mix(corner(0,0),corner(1,0),fade(u)),mix(corner(0,1),corner(1,1),fade(u)),fade(w))*1.5;
    }
    static void tint(Cover& c, const double* linear, double k) { for (int i=0;i<3;++i) { const double was=c.color[i]/255., v=was*was*(1-k)+linear[i]*k; c.color[i]=std::uint8_t(std::lround(std::sqrt(std::clamp(v,0.,1.))*255)); } }
    double shape(Vec d, double step, double land, Cover* c, const std::vector<int>* near=nullptr) const { return ice_ ? stripe(d,step,c,near) : spots(d,step,land,c); }

    double stripe(Vec d, double step, Cover* c, const std::vector<int>* near) const {
        const auto seen=[&](double l) { return ramp(1.5,3.5,l/step); };
        // What a mesh of this step cannot show is not reckoned.
        const auto grain=[&](double l, double x, double y, double wave, std::uint32_t s) { const double k=seen(l); return k>0 ? k*wavy(x,y,wave,s) : 0.; };
        const auto q=Stripes::get().nearest(d,kReach); double h=0;
        if (q.crack>=0 && std::fabs(q.away)<kReach) {
            const std::uint32_t s=std::uint32_t(q.crack)*31u+7u;
            const double whole=Stripes::get().length_(q.crack), ends=ramp(0,5000,q.along)*ramp(0,5000,whole-q.along);
            const double x=q.away, a=q.along, wide=1+.28*Stripes::wave(a/5200,s+1)+.10*Stripes::wave(a/900,s+2);
            const double r=std::fabs(x)/(Stripes::kHalf*wide), bent=r+.10*wavy(x,a,700,s+3)+.05*wavy(x,a,190,s+4);
            // The trough and its two ridges; the walls slid down in steps and lie in blocks.
            const double deep=Stripes::kDeep*(1+.25*Stripes::wave(a/7000,s+5)), t=std::clamp(1-bent,0.,1.);
            double form=-deep*(t*t*(1.65-.65*t))+105*(1+.5*Stripes::wave(a/2600,s+6))*std::exp(-std::pow((std::fabs(x)-Stripes::kRidge*wide)/560,2));
            const double wall=ramp(1.1,.75,bent)*ramp(.02,.12,bent);
            if (wall>0) form+=wall*(26*grain(300,x,a*.35,300,s+8)+11*grain(90,x,a*.5,90,s+9)+4.2*grain(28,x,a,28,s+10)+1.3*std::fabs(grain(9,x,a,9,s+11))+.45*grain(3,x,a,3,s+12));
            // Lesser cracks run along the great one.
            if (seen(60)>0) for (int k=0;k<4;++k) { const double off=(k<2 ? 1 : -1)*(260+430*(k&1)+90*Stripes::wave(a/1500,s+20u+std::uint32_t(k)))+18*Stripes::wave(a/130,s+30u+std::uint32_t(k)), y=std::fabs(x-off); if (y>140) continue; const double w=5+4*Stripes::wave(a/300,s+40u+std::uint32_t(k)); form-=seen(12)*14*ramp(w+3,w*.3,y)*ramp(-.1,.4,Stripes::wave(a/2100,s+50u+std::uint32_t(k)));
                form+=seen(60)*6*std::exp(-std::pow((y-34)/22,2)); }
            // The open crack: metres wide, its lips heaped with what fell back.
            const double y=std::fabs(x-Stripes::sway(a,q.crack)), half=4.6+2.2*Stripes::wave(a/61,s+13)+1.1*Stripes::wave(a/11,s+14)+.35*Stripes::wave(a/2.3,s+15);
            const double open=ramp(half+1.1,half-.5,y);
            if (y<140 && seen(60)>0) form+=seen(60)*13*std::exp(-std::pow(y/30,2))*(1+.4*wavy(x,a,24,s+16));
            if (y<40 && seen(12)>0) form+=seen(12)*2.4*std::exp(-std::pow((y-half-2.4)/2.6,2))*(1+.6*wavy(x,a,5,s+17))+.16*grain(1.2,x,a,1.2,s+18)*ramp(40,6,y);
            form-=seen(8)*open*70;
            h+=form*ends;
            if (c) {
                const double fresh=ramp(2600,300,std::fabs(x))*ends, snow[3]{.86,.90,.94}, blue[3]{.44,.66,.80}, black[3]{.015,.03,.05};
                tint(*c,snow,.55*fresh);                                                        // new snow
                const double bare=wall>0 ? wall*ramp(-.15,.45,wavy(x,a*.4,420,s+60)+.5*grain(60,x,a,60,s+61)) : 0;
                tint(*c,blue,.62*bare*ends); c->ice=std::max(c->ice,std::uint8_t(std::lround(190*bare*ends)));
                tint(*c,blue,.75*ramp(half+7,half+1,y)*seen(8)*ends);
                tint(*c,black,(step>4 ? std::min(2*half/step,1.)*ramp(half+step,0,y)*.7 : open*.95)*ends);     // where a mesh is too coarse the crack is a dark line
                c->snow=std::max(c->snow,std::uint8_t(std::lround(235*fresh*(1-bare))));
            }
        }
        // Where a geyser stands the crack opens into a mouth.
        for (std::size_t n=0;n<(near ? near->size() : mouths_.size());++n) {
            const std::size_t i=near ? std::size_t((*near)[n]) : n;
            const Vec o=(d-mouths_[i])*R_; const double r=length(o); if (r>400) continue;
            const auto& f=axes_[i]; const double x=dot(o,f.east), y=dot(o,f.north), size=11+7*Stripes::wave(double(i)*1.9,71), e=r*(1+.24*wavy(x,y,15,std::uint32_t(i)+80)+.10*wavy(x,y,4,std::uint32_t(i)+81)*seen(4));
            h+=seen(90)*17*std::exp(-std::pow(r/85,2))+seen(24)*4*std::exp(-std::pow((e-size-5)/6,2))-seen(14)*52*ramp(size+2,size*.35,e);
            if (c) { const double blue[3]{.40,.64,.80}, black[3]{.012,.025,.045}; tint(*c,blue,.7*ramp(size+16,size,e)*seen(14)); tint(*c,black,.93*ramp(size*.95,size*.45,e)*seen(14)); }
        }
        return h;
    }

    /// A caldera with steep walls and a level floor; the melt on the floor is drawn by the viewer's layer inside the same shore.
    double patera(std::size_t i, Vec d, double step, double land, Cover* c) const {
        const Spot& s=spots_[i]; const auto& a=s.lake; if (dot(d,a.up)<.9) return 0;
        const double x=dot(d,a.east)*R_, y=dot(d,a.north)*R_, R=s.plume->lava; const bool loki=R>3e4;
        if (std::hypot(x,y)>s.wide) return 0;
        const auto seen=[&](double l) { return ramp(1.5,3.5,l/step); };
        const double e=shoreOfLake(x,y,R,loki,step), wide=(loki ? 420 : 210)*(.75+.5*lake::fine(x/1900,y/1900,31u)), t=std::clamp(-e/wide,0.,1.4);
        // Rubble at the foot, then the cliff, broken into steps where it slid.
        const double step1=.5+.5*lake::fine(x/700,y/700,32u); double up=t<.30 ? .22*ramp(0,.30,t)*(.4+t/.5) : .22+.78*(step1*ramp(.30,.52,t)+(1-step1)*ramp(.72,1.0,t));
        double h=(floorOf(i)-land)*(1-std::min(up,1.));
        const double wall=ramp(.02,.15,t)*ramp(1.3,.95,t);
        if (wall>0) h+=wall*(seen(120)*16*wavy(x,y,120,41)+seen(34)*7*wavy(x,y,34,42)+seen(10)*2.4*wavy(x,y,10,43)+seen(3)*.7*wavy(x,y,3,44)+seen(1)*.2*wavy(x,y,1,45));
        // Old flows lie one over another round the lake, thin, with lobed fronts.
        const double out=ramp(0,1500,-e)*ramp(s.wide,s.wide*.6,std::hypot(x,y)); double flow=0, edge=0, paint[3]{};
        if (out>0) for (int k=0;k<4;++k) { const double l=(loki ? 21000 : 5200)/std::pow(3.1,k); if (seen(l*.3)<=0) break; const double n=wavy(x,y,l,50u+unsigned(k))+.45*wavy(x,y,l*.31,60u+unsigned(k))+.2*wavy(x,y,l*.09,70u+unsigned(k)), w=std::max(.012,2.2*step/l);
            flow+=ramp(-w,w,n)*(26/std::pow(1.9,k)); paint[k%3]+=ramp(-w,w,n-.10-.12*k)*ramp(.9,.5,n)*seen(l*.2)/(1+.4*k); edge+=std::exp(-std::pow(n/.05,2))*seen(l*.1)/(k+1.); }
        h+=out*flow*seen(200);
        if (out>0) for (double l=1100, tall=26;l>1.5;l*=.30, tall*=.33) { if (seen(l)<=0) break; h+=out*seen(l)*tall*wavy(x,y,l,100u+unsigned(l)); }
        // Three narrow troughs cross the island of Loki from the north-east; the picture shows them.
        double trough=0; if (loki && e<0 && std::hypot(x+9000,y-6000)<70000) {
            static constexpr double line[3][4]={{3e3,24e3,-42e3,-3e3},{3e3,24e3,-27e3,-11e3},{5e3,25e3,-37e3,15e3}};
            for (int k=0;k<3;++k) { const double ax=line[k][0], ay=line[k][1], bx=line[k][2]-ax, by=line[k][3]-ay, l=bx*bx+by*by, q=std::clamp(((x-ax)*bx+(y-ay)*by)/l,0.,1.);
                const double r=std::hypot(x-ax-bx*q,y-ay-by*q)+900*wavy(x,y,9000,91)+260*wavy(x,y,1700,92)+60*wavy(x,y,300,93), half=(260+160*wavy(x,y,5000,94+unsigned(k)))*ramp(1.0,.8,q)*ramp(0,.05,q)+step*.5; trough=std::max(trough,ramp(half*1.6,half*.4,std::fabs(r))*std::min(1.,500/half)); }
            h-=trough*seen(500)*130; }
        if (c) {
            const double basalt[3]{.030,.027,.026}, plain[3]{.47,.35,.13}, frost[3]{.74,.70,.60}, rust[3]{.36,.17,.055}, olive[3]{.27,.23,.085};
            const double in=ramp(-.02*wide,.03*wide+step*.3,e), lum=(c->color[0]*c->color[0]+c->color[1]*c->color[1]+c->color[2]*c->color[2])/195075.;
            if (loki && e<0) {      // the lake on the picture is blurred over its shore
                const double m=std::clamp(.5+.55*wavy(x,y,26000,88)+.35*wavy(x,y,7000,89)+.2*wavy(x,y,1900,90),0.,1.); double land3[3]; for (int k=0;k<3;++k) land3[k]=(plain[k]*(1-m)+(m>.5 ? olive[k]*1.25 : rust[k])*m)*.85;
                tint(*c,land3,ramp(-14000,-6000,e)*ramp(.24,.12,lum)); }
            const double sort=wavy(x,y,loki ? 9000 : 3000,81)+.5*wavy(x,y,2100,82)+.35*wavy(x,y,420,83)*seen(420)+.25*wavy(x,y,90,84)*seen(90);
            tint(*c,frost,out*.30*ramp(.1,1.3,sort)); tint(*c,olive,out*.45*ramp(-.2,-.8,sort)); tint(*c,rust,out*.35*std::min(edge,1.)); tint(*c,olive,out*.60*std::min(paint[0],1.)); tint(*c,plain,out*.45*std::min(paint[1],1.)); tint(*c,rust,out*.42*std::min(paint[2],1.));
            if (trough>0) { const double floor3[3]{.10,.075,.035}; tint(*c,floor3,.75*trough); }
            if (wall>0) { const double band=std::sin((land+h)*.055+3*wavy(x,y,600,85)); tint(*c,basalt,wall*(.72+.2*band)); tint(*c,plain,wall*.38*ramp(.55,.95,band)); tint(*c,frost,wall*.5*ramp(.35,.8,wavy(x,y,160,86)+.4*wavy(x,y,30,87))*ramp(.5,1,t)); c->rock=std::max(c->rock,std::uint8_t(230*wall)); }
            // Round the lesser lakes lie flows of basalt that ran over the brim: still dark, their skin as it set.
            const double ran=loki ? 0 : out*ramp(R*3.2,R*1.5,std::hypot(x,y))*std::min(paint[0]+paint[1],1.), old=std::max({in,.7*wall,ran});
            tint(*c,basalt,.88*ran); tint(*c,basalt,.97*in); c->snow=std::uint8_t(c->snow*(1-old)); if (old>.02) { c->rock=std::max(c->rock,std::uint8_t(255*old)); set(*c,old); }
        }
        return h;
    }
    /// The ground's word for the skin of a flow (Cover::lava, Macro.h), on a Cover that has one.
    static void set(auto& c, double share) { if constexpr (requires { c.lava; }) c.lava=std::max(c.lava,std::uint8_t(255*share)); }
    /// Level of a lake: under the mean land of its shore.
    double floorOf(std::size_t i) const {
        const Spot& s=spots_[i]; if (s.level<1e29) return s.level; const double R=s.plume->lava; double sum=0;
        for (int k=0;k<12;++k) { const double a=k*kPi/6, r=(R>3e4 ? 1.12 : 1.2)*R; sum+=land_->height(normalize(s.lake.up+s.lake.east*(std::cos(a)*r/R_)+s.lake.north*(std::sin(a)*r/R_)),R*.2)/12; }
        return s.level=sum-(R>3e4 ? 420 : 240);
    }

    double spots(Vec d, double step, double land, Cover* c) const {
        const auto seen=[&](double l) { return ramp(1.5,3.5,l/step); }; double h=0;
        for (std::size_t i=0;i<spots_.size();++i) {
            const Spot& s=spots_[i]; const Vec o=(d-s.axes.up)*R_; if (dot(o,o)>s.reach*s.reach) continue;
            const double x=dot(o,s.axes.east), y=dot(o,s.axes.north), r=std::hypot(x,y); const auto k=std::uint32_t(i)*13u+5u;
            if (s.plume->kind==Plume::Wind) {
                // A mouth in nitrogen ice, dark dust thrown round it and drawn out by the wind.
                const double az=s.plume->azimuth*kPi/180, down=x*std::sin(az)+y*std::cos(az), over=x*std::cos(az)-y*std::sin(az);
                const double size=42, e=r*(1+.2*wavy(x,y,50,k)+.09*wavy(x,y,14,k+1));
                h+=seen(500)*38*std::exp(-std::pow(r/420,2))+seen(60)*9*std::exp(-std::pow((e-size-16)/18,2))-seen(60)*70*ramp(size+6,size*.4,e);
                if (c) { const double a=std::max(down,0.)+std::max(-down,0.)*4, soot=std::exp(-std::pow(a/9000,1.2)-std::pow(over/(900+.22*std::fabs(down)),2))*(.75+.5*wavy(down*.3,over,1700,k+2)+.25*wavy(down*.3,over,380,k+3)*seen(380));
                    const double dark[3]{.12,.10,.085}, hole[3]{.02,.018,.016}; tint(*c,dark,std::clamp(.72*soot,0.,.85)); tint(*c,hole,.9*ramp(size,size*.5,e)*seen(60)); c->snow=std::uint8_t(c->snow*(1-std::clamp(soot,0.,1.))); }
            } else if (s.plume->lava>0) h+=patera(i,d,step,land,c);
        }
        return h;
    }
};
} // namespace genesis::planet
