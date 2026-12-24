#pragma once
// Life that spreads from a camp of settlers over ground where nothing grew before: a Surface laid over the ground, told the years since the landing
// (docs/film-planets.md, "Зелень вокруг лагеря"). It changes what covers the ground, not its form; blades and materials follow from the cover by themselves.
//
//   fields    watered beds of crops between the camp and the river; as many as hands can keep
//   crust     cyanobacteria that bind the dust: first to come, 13 years to full cover at 230 mm of rain a year (Tabernas, south-east Spain)
//   lichens   on that crust: about half of what they will be after 17 years there
//   mosses    where the ground stays damp
//   grass     only where its roots reach the water of the river; elsewhere 124 mm of rain a year feed no closed sward
//
// Grass with manure around it took 0.03, 6.6 and 12.1 hectares in the years 3, 13 and 27 of the gulls of Surtsey: a front of about 8 metres a year,
// 90 % of the ground behind it. Assumed: crust and lichens slow down as the rain does; the river carries seeds three times as fast as they walk;
// spores fly ahead of the grass; it is an Earth's life that takes to this soil at all. No renderer here.
#include "Tile.h"
#include <algorithm>
#include <cmath>
#include <memory>
#include <utility>
#include <vector>

namespace genesis::planet {

class Verdure final : public Surface {
public:
    static constexpr double kReach=1500, kMost=200, kCell=10;       // metres round the camp; years; metres of the map of damp ground
    static constexpr double kWalk=8, kFloat=24, kSpore=16;          // metres a year: grass over land, seeds along the river, spores
    static constexpr double kRainThere=230;                         // mm a year where the crusts were counted
    /// Shares of the ground, 0..1; furrow: across the beds, 0 between two of them; ripe: how far the crop of this field has turned to straw.
    struct Life { double crust=0, lichen=0, moss=0, grass=0, crop=0, furrow=1, ripe=0; };

    /// `rainMm`: of the planet. A ground that has a camp already comes back as it is.
    static std::unique_ptr<Surface> over(std::unique_ptr<Surface> ground, double lat, double lon, double rainMm) {
        if (!ground || ground->folded() || dynamic_cast<Verdure*>(ground.get())) return ground;
        return std::unique_ptr<Surface>(new Verdure(std::move(ground),lat,lon,rainMm));
    }
    void years(double t) const { years_=std::clamp(t,0.,kMost); }
    double years() const { return years_; }

    const Surface* under() const override { return ground_.get(); }
    double radius() const override { return R_; }
    double warmth(Vec d) const override { return ground_->warmth(d); }
    double sea() const override { return ground_->sea(); }
    double height(Vec d, double step) const override { return ground_->height(d,step); }
    void heights(const std::array<Vec,8>& d, double step, std::array<double,8>& h) const override { ground_->heights(d,step,h); }
    /// The yard was cleared of what is larger than a fist, the fields of everything, those of later years too.
    bool swept(Vec d, double r) const override {
        const double x=dot(d,east_)*R_, y=dot(d,north_)*R_, far=x*x+y*y; if (far>450*450 || dot(d,up_)<0) return ground_->swept(d,r);
        const double edge=50+14*cloud(x/11,y/11,31); if (far<edge*edge && r>.09) return true;
        const Damp& m=damp(); if (m.nearest>kReach) return false; const double u=x*m.to[0]+y*m.to[1], v=y*m.to[0]-x*m.to[1];
        for (const auto& p:m.beds) if (std::fabs(u-p[0])<kWide/2+r+.3 && std::fabs(v-p[1])<kLong/2+r+.3) return true;
        return false;
    }
    void fill(const Tile& tile, int n, double* height, Cover* cover) const override {
        ground_->fill(tile,n,height,cover); const double step=tile.side(R_)/n;
        if (!cover || years_<=0 || step>120 || length(tile.at(.5,.5)-up_)*R_>kReach+tile.side(R_)*.9) return;
        const int w=n+3; for (int j=0;j<w;++j) for (int i=0;i<w;++i) {
            const Vec d=tile.at(double(i-1)/n,double(j-1)/n); const double x=dot(d,east_)*R_, y=dot(d,north_)*R_; if (x*x+y*y>=kReach*kReach || dot(d,up_)<0) continue;
            const int a=std::clamp(i,1,w-2), b=std::clamp(j,1,w-2); const double* q=height+b*w+a; Cover& c=cover[j*w+i]; if (c.lake>127 || c.ice>127) continue;
            Life l=at(x,y,std::hypot(q[1]-q[-1],q[w]-q[-w])/(2*step),step);
            paint(strewn(l,x,y,step),x,y,step,c);
        }
    }
    /// What lives x metres east and y north of the camp on a slope; `step`: what the asker can tell apart.
    Life at(double x, double y, double slope=0, double step=0) const {
        Life o; const double t=years_, r=std::hypot(x,y), rim=ramp(kReach,kReach*.8,r); if (t<=0 || rim<=0) return o;
        const Damp& m=damp(); const auto [wet,along]=m.at(x,y); const double flat=ramp(.75,.35,slope), spots=cloud(x/9,y/9,3)*.6+cloud(x/2.3,y/2.3,4)*.4, wide=cloud(x/70,y/70,5);
        const auto since=[&](double start, double speed, double way) { return t-start-way*(.65+.7*wide)/speed; };       // the front is ragged
        const auto grown=[](double age, double full) { return age<=0 ? 0. : 1-std::exp(-3*age/full); };                 // 95 % when `full` years have passed
        const double slow=std::max(kRainThere/rain_,1.);
        // Crusts: the wind sows them. Patches first, then all but the places the wind scours.
        const double c=grown(since(1,kSpore,r),13*slow), l=grown(since(5,kSpore,r),75*slow/3);
        o.crust=.80*ramp(1-c,1.35-c,spots*.7+.35*c+.15*wet)*ramp(.9,.5,slope)*rim; o.lichen=std::min(o.crust,.45*l*ramp(.35,.65,cloud(x/4.1,y/4.1,6)*.5+cloud(x/1.1,y/1.1,7)*.5));
        // Seeds go down to the river, then along it. Behind the front the sward closes in some seven years.
        const double toWater=std::max(m.nearest-20,0.), way=std::min(r/kWalk,toWater/kWalk+along/kFloat), g=grown(t-3-way*(.65+.7*wide),10), roots=ramp(.18,.62,wet+.22*(spots-.5));
        o.grass=.95*g*roots*ramp(1.05-g,1.4-g,spots+.35*g)*flat*rim;
        // What runs off the yard and the beds feeds a ring of its own round the camp.
        const double manured=ramp(34+.6*std::min(t,30.),14,r+18*(wide-.5))*grown(t-2,14); o.grass=std::max(o.grass,.55*manured*ramp(.45,.8,spots)*flat);
        const double mo=grown(t-8-std::min(r/kSpore,way)*(.65+.7*wide),40); o.moss=.75*mo*ramp(.05,.40,wet+.2*(spots-.5))*ramp(1.1,.6,slope)*ramp(.35,.7,cloud(x/3.1,y/3.1,8)*.6+cloud(x/.9,y/.9,9)*.4)*(1-.6*o.grass);
        field(x,y,step,o); return o;
    }
    /// How many fields there are after t years: hands and mouths grow in number, and level ground by the water ends.
    int fields(double t) const { return t<1 ? 0 : std::min(int(1+t*.45),int(damp().beds.size())); }
    static constexpr int kFields=40;                                // at most: 1.8 hectares, bread for some ten people
    static constexpr double kLong=26, kWide=17, kBed=1.5;           // metres of a field, and from one bed to the next
    /// Middle of field k, metres east and north of the camp.
    std::array<double,2> field(int k) const { const Damp& m=damp(); const auto [u,v]=m.beds[std::size_t(k)]; return {m.to[0]*u-m.to[1]*v,m.to[1]*u+m.to[0]*v}; }
    /// Metres from the camp to the water; 1e9 where there is none within reach.
    double water() const { return damp().nearest; }
    /// The same unit vector the fields follow: east and north.
    std::array<double,2> toWater() const { return damp().to; }
    Vec place(double x, double y) const { return normalize(up_*R_+east_*x+north_*y); }

private:
    /// How damp the ground is by its height over the river and the way to it, worked out once for the whole circle.
    struct Damp {
        static constexpr int kSide=int(2*kReach/kCell)+1; std::vector<float> wet, away, along; double nearest=1e9; std::array<double,2> to{1,0};
        std::vector<std::array<double,2>> beds;                  // middles of the fields: u metres from the camp to the water, v along it
        std::array<double,2> at(double x, double y) const {      // how damp, and metres along the river from where the camp is nearest to it
            const double u=std::clamp((x+kReach)/kCell,0.,kSide-1.001), v=std::clamp((y+kReach)/kCell,0.,kSide-1.001); const int i=int(u), j=int(v); const double p=u-i, q=v-j;
            const auto get=[&](const std::vector<float>& f) { const float* c=&f[std::size_t(j*kSide+i)]; return (c[0]*(1-p)+c[1]*p)*(1-q)+(c[kSide]*(1-p)+c[kSide+1]*p)*q; }; return {get(wet),get(along)};
        }
    };
    Verdure(std::unique_ptr<Surface> ground, double lat, double lon, double rainMm) : ground_(std::move(ground)), R_(ground_->radius()), rain_(std::max(rainMm,20.)), up_(direction(lat,lon)) {
        const double la=lat*kPi/180, lo=lon*kPi/180; east_={-std::sin(lo),0,-std::cos(lo)}; north_={-std::sin(la)*std::cos(lo),std::cos(la),std::sin(la)*std::sin(lo)};
    }
    static double ramp(double a, double b, double v) { const double t=std::clamp((v-a)/(b-a),0.,1.); return t*t*(3-2*t); }
    static double cloud(double x, double y, std::uint32_t s) {
        const double fx=std::floor(x), fy=std::floor(y); double u=x-fx, v=y-fy; u=u*u*(3-2*u); v=v*v*(3-2*v);
        const auto c=[&](int i, int j) { std::uint32_t h=std::uint32_t(std::int64_t(fx)+i)*0x9E3779B1u^std::uint32_t(std::int64_t(fy)+j)*0x85EBCA77u^s*0xC2B2AE3Du; h^=h>>15; h*=0x2C1B3C6Du; h^=h>>12; h*=0x297A2D39u; h^=h>>15; return double(h>>8)/16777216; };
        return (c(0,0)*(1-u)+c(1,0)*u)*(1-v)+(c(0,1)*(1-u)+c(1,1)*u)*v;
    }
    const Damp& damp() const {
        if (!damp_.wet.empty()) return damp_;
        Damp m; constexpr int S=Damp::kSide; const std::size_t n=std::size_t(S)*S; std::vector<float> high(n), level(n,0); m.wet.assign(n,0); m.away.assign(n,1e9f); m.along.assign(n,1e9f); std::vector<std::array<float,2>> from(n,{1e6f,1e6f});
        for (int j=0;j<S;++j) for (int i=0;i<S;++i) { const std::size_t k=std::size_t(j*S+i); const double x=i*kCell-kReach, y=j*kCell-kReach; if (x*x+y*y>(kReach+40)*(kReach+40)) continue;
            const Vec d=place(x,y); const double h=ground_->height(d,kCell), w=ground_->water(d,kCell); high[k]=float(h); if (std::isfinite(w) && w>=h-1e-6 && w>-1e29) { m.away[k]=0; from[k]={float(x),float(y)}; level[k]=float(w); if (const double r=std::hypot(x,y); r<m.nearest) { m.nearest=r; m.to={x/std::max(r,1e-9),y/std::max(r,1e-9)}; } } }
        // The nearest water of every place: two sweeps each way over the neighbours.
        for (int round=0;round<4;++round) for (int a=0;a<S;++a) for (int b=0;b<S;++b) { const int j=round&1 ? S-1-a : a, i=round&2 ? S-1-b : b; const std::size_t k=std::size_t(j*S+i); const float x=float(i*kCell-kReach), y=float(j*kCell-kReach);
            for (const auto& s:{std::array<int,2>{-1,0},{1,0},{0,-1},{0,1},{-1,-1},{1,1},{-1,1},{1,-1}}) { const int p=i+s[0], q=j+s[1]; if (p<0 || q<0 || p>=S || q>=S) continue; const std::size_t o=std::size_t(q*S+p); if (m.away[o]>=1e9f) continue;
                if (const float d=std::hypot(x-from[o][0],y-from[o][1]); d<m.away[k]) { m.away[k]=d; from[k]=from[o]; level[k]=level[o]; } } }
        for (std::size_t k=0;k<n;++k) if (m.away[k]<1e9f) {
            m.wet[k]=float(ramp(2.6,.4,high[k]-level[k])*ramp(110,25,m.away[k]));         // roots of grass reach two metres down, and the ground water sinks with the way from the bank
            m.along[k]=float(std::hypot(from[k][0]-m.to[0]*m.nearest,from[k][1]-m.to[1]*m.nearest));
        } else { m.away[k]=1e5f; m.along[k]=1e6f; }
        // Fields go in pairs up and down the river from the camp, wherever the ground is level, dry and low enough to be watered by a ditch.
        if (m.nearest<kReach) for (int c=0;c<80 && int(m.beds.size())<kFields;++c) {
            const double u=50+(c%2)*(kWide+3.5), v=((c/2)%2 ? -1 : 1)*((c/2+1)/2)*(kLong+4.); double low=1e9, top=-1e9; bool good=true;
            for (const auto& s:{std::array<double,2>{0,0},{-1,-1},{-1,1},{1,-1},{1,1}}) {
                const double a=u+s[0]*kWide/2, b=v+s[1]*kLong/2, x=m.to[0]*a-m.to[1]*b, y=m.to[1]*a+m.to[0]*b; const std::size_t k=std::size_t(int((y+kReach)/kCell+.5)*S+int((x+kReach)/kCell+.5));
                low=std::min(low,double(high[k])); top=std::max(top,double(high[k])); good=good && m.away[k]>=20 && m.away[k]<250 && high[k]-level[k]>.4 && high[k]-level[k]<9;
            }
            if (good && top-low<3.5) m.beds.push_back({u,v});
        }
        damp_=std::move(m); return damp_;
    }
    void field(double x, double y, double step, Life& o) const {
        const Damp& m=damp(); if (m.nearest>kReach) return; const double u=x*m.to[0]+y*m.to[1], v=y*m.to[0]-x*m.to[1];
        for (int k=0, n=fields(years_);k<n;++k) { const auto p=m.beds[std::size_t(k)]; const double a=std::fabs(u-p[0]), b=std::fabs(v-p[1]), e=kWide/2-a, g=kLong/2-b; if (e<=0 || g<=0) continue;
            // Dug by hand: corners are round, and the edge wanders by a metre and a half.
            const double round=e<4 && g<4 ? 4-std::hypot(4-e,4-g) : std::min(e,g), in=round-1.3*cloud(x/3.7,y/3.7,13)-.5*cloud(x/.8,y/.8,14); if (in<=0) return;
            const double edge=std::min(in/.4,1.), age=years_-(k<1 ? 1 : k/.45), full=ramp(-.2,1.5,age)*(.92-.25*cloud(x/5,y/5,11)), row=std::fabs(u/kBed-std::floor(u/kBed)-.5)*2;       // 0 in the middle of a bed
            const double sharp=ramp(.8,.3,step), bed=sharp*ramp(.72,.52,row)+(1-sharp)*.78; o.crop=std::max(o.crop,edge*full*bed); o.furrow=1-edge*(1-bed); o.ripe=ramp(.35,.95,cloud(k*3.7+.5,k*1.9+.5,17)*.8+.3*cloud(x/6,y/6,18)); o.grass*=1-edge; o.crust*=1-edge; o.lichen*=1-edge; o.moss*=1-edge; return; }
    }
    /// A share of the ground as plants cover it: seen from afar a mean, nearby in patches that thin out over a hand's breadth
    /// (`soft`), their edges torn down to centimetres.
    static double patch(double share, double x, double y, double step, std::uint32_t s, double soft=.05) {
        if (share<=.002 || share>=.998) return share;
        static constexpr double size[5]={2.9,.93,.31,.105,.034}, much[5]={.42,.28,.16,.09,.05}; double sum=0, seen=0, lost=0;
        for (int k=0;k<5;++k) { const double on=ramp(1.6,3.2,size[k]/step), u=x*.8+y*.6*(k&1 ? -1 : 1), v=y*.8-x*.6*(k&1 ? -1 : 1); sum+=much[k]*(on>0 ? on*(cloud(u/size[k],v/size[k],s+std::uint32_t(k))-.5) : 0); seen+=much[k]*on; lost+=much[k]*much[k]*(1-on); }
        if (seen<=0) return share;
        const double line=.125*std::log((1-share)/share)/1.7, wide=soft+.30*std::sqrt(lost); return share+(ramp(line-wide,line+wide,sum)-share)*std::min(seen/.42,1.);
    }
    /// Plants stand among the pebbles, they do not dye them.
    static Life strewn(Life l, double x, double y, double step) {
        l.grass=patch(l.grass,x,y,step,41); l.moss=patch(l.moss,x,y,step,51)*(1-l.grass); l.lichen=patch(l.lichen*.8,x,y,step,61); l.crust=std::max(patch(l.crust,x,y,step,71,.13)*(1-.55*ramp(.5,.05,step)),0.); return l;
    }
    void paint(Life l, double x, double y, double step, Cover& c) const {
        if (c.shoal) { const double dry=1-c.shoal/255.; l.crust*=dry; l.lichen*=dry; l.moss*=dry; l.grass*=dry; }        // a flood takes what roots on the bars of a river
        if (l.crust+l.moss+l.grass+l.crop<=.003 && l.furrow>=1) return;
        const auto lin=[](std::uint8_t b) { const double q=b/255.; return q*q; }; double k[3]={lin(c.color[0]),lin(c.color[1]),lin(c.color[2])};
        const double bare=1-c.snow/255., tone=.82+.36*(cloud(x/1.7,y/1.7,21)*ramp(2,.5,step)+.5*(1-ramp(2,.5,step))), rock=c.rock/255.;
        const auto lay=[&](const double (&to)[3], double share) { share=std::clamp(share*bare,0.,1.); for (int i=0;i<3;++i) k[i]+=(to[i]*tone-k[i])*share; };
        if (l.furrow<1) { const double soil[3]={k[0]*.45,k[1]*.42,k[2]*.40}; lay(soil,(1-l.furrow)*.9); }                 // wet furrows between the beds
        std::copy(c.color,c.color+3,c.stone); const double dark[3]={k[0]*.45+.010,k[1]*.48+.009,k[2]*.50+.008}, pale[3]={.27,.27,.21}, rust[3]={.23,.14,.050}, moss[3]={.050,.078,.016}, thirst=l.grass>.02 ? .60*(1-ramp(.1,.8,damp().at(x,y)[0]))*(.6+.8*cloud(x/3.3,y/3.3,29)) : 0, blade[3]={.052+.090*thirst,.088+.045*thirst,.022+.028*thirst}, crop[3]={.040+.150*l.ripe,.088+.036*l.ripe,.018+.024*l.ripe};
        lay(dark,l.crust*.75); lay(cloud(x/2.7,y/2.7,23)>.72 ? rust : pale,l.lichen*(.55+.45*rock)); lay(moss,l.moss); lay(blade,(1-(1-l.grass)*(1-l.grass))*.94); lay(crop,l.crop*.95);
        for (int i=0;i<3;++i) c.color[i]=std::uint8_t(std::sqrt(std::clamp(k[i],0.,1.))*255+.5);
        const double green=std::max({l.grass,l.crop,.95*l.moss})*bare, all=std::clamp(green+l.crust*.2,0.,1.); const auto less=[&](std::uint8_t& v, double s) { v=std::uint8_t(v*(1-s)+.5); };
        less(c.sand,all); less(c.rock,green); less(c.soil,green*.5); c.grass=std::uint8_t(std::max(double(c.grass),255*green)+.5);
        if (l.grass>.1) { const double w=damp().at(x,y)[0]; c.wet=std::uint8_t(std::max(double(c.wet),std::clamp(110+95*w,0.,225.)*ramp(.45,.9,w))+.5); }
    }

    std::unique_ptr<Surface> ground_; double R_, rain_; mutable double years_=0; Vec up_, east_, north_; mutable Damp damp_;
};

/// The layer of life among those of a body, null where there is none. Only its years change.
inline const Verdure* verdureOf(const Surface* s) { for (;s;s=s->under()) if (const auto* o=dynamic_cast<const Verdure*>(s)) return o; return nullptr; }

} // namespace genesis::planet
