#pragma once
// One wide open place in the land of another age: a level field of ferns and horsetails with a single great tree, hills round it with groves, and
// mountains behind them in the west. The film about the Universe comes down here to the triceratops (docs/bygone.md).
//
// Known: the rocks of Hell Creek were laid down on a plain, broad trees were common there (leaves called Dryophyllum, kin of beeches and
// oaks, and planes), no grass grew, and mountains were rising in the
// west (the Laramide ranges). Assumed: this very field, and that the mountains are so near; none stood in sight of it.
//
// A Surface laid over the ground. Within kInner metres nothing of that ground is asked for, so its tiles cost a small part of the usual. Heights and
// colours come from the place alone, so there are no seams. Lengths are metres, x east and y north of the middle. No renderer here.
#include "Wood.h"
#include <cmath>
#include <limits>
#include <memory>
#include <optional>
#include <utility>

namespace genesis::planet {

class Vale final : public Surface {
public:
    static constexpr double kInner=22e3, kOuter=96e3, kField=520;       // to where this land is whole, to where it reaches at most, the level field
    static constexpr double kTree[2]{-78,30};                           // the tree stands here
    static constexpr double kTrail[2]{36,-8}, kTrailWay=100*kPi/180;    // the middle of the trail the herd has trodden bare, and where it goes, from north to east: there the film looks at a foot (docs/bygone.md)

    static std::unique_ptr<Surface> over(std::unique_ptr<Surface> ground, double lat, double lon) {
        if (!ground || ground->folded()) return ground;
        return std::unique_ptr<Surface>(new Vale(std::move(ground),lat,lon));
    }
    /// The great tree joins the kinds of a wood: whoever draws it (World.cpp) needs the same list as the one who plants.
    static void dress(Wood& w, double lat, double lon) {
        const double la=lat*kPi/180, lo=lon*kPi/180, R=6371000; const Vec up=direction(lat,lon), east{-std::sin(lo),0,-std::cos(lo)}, north{-std::sin(la)*std::cos(lo),std::cos(la),std::sin(la)*std::sin(lo)};
        w.kinds.push_back({.model="elder",.share=0,.tall=1,.wide=1,.tint=1.02,.hue=.05});      // grown for this place (tools/plants/species.h), never sown
        w.alone.push_back({normalize(up*R+east*kTree[0]+north*kTree[1]),int(w.kinds.size())-1,26,15.2});
    }
    const Surface* under() const override { return ground_.get(); }
    double radius() const override { return R_; }
    double warmth(Vec d) const override { return ground_->warmth(d); }
    double sea() const override { return ground_->sea(); }
    double height(Vec d, double step) const override {
        const Spot p=spot(d); const double k=p.share(); if (k<=0) return ground_->height(d,step);
        const double h=base_+land(p.x,p.y,step); return k>=1 ? h : wood::mix(ground_->height(d,step),h,k);
    }
    void heights(const std::array<Vec,8>& d, double step, std::array<double,8>& h) const override {
        bool out=true, in=true; for (const Vec& q:d) { const double k=spot(q).share(); out=out && k<=0; in=in && k>=1; }
        if (!in) ground_->heights(d,step,h);
        if (!out) for (std::size_t i=0;i<8;++i) { const Spot p=spot(d[i]); if (const double k=p.share(); k>0) h[i]=k>=1 ? base_+land(p.x,p.y,step) : wood::mix(h[i],base_+land(p.x,p.y,step),k); }
    }
    double water(Vec d, double step) const override { return spot(d).share()>.5 ? -std::numeric_limits<double>::infinity() : ground_->water(d,step); }
    /// The field has no loose stone: nothing brought any there. On the hills they lie as everywhere.
    bool swept(Vec d, double r) const override { const Spot p=spot(d); if (r<.05 && trail(p.x,p.y,.1)>.6) return ground_->swept(d,r); return p.r<kField*2.2+300*cloud(p.x/260,p.y/260,31) || ground_->swept(d,r); }
    Climate climate(Vec d) const override { Climate c=ground_->climate(d); if (spot(d).share()>.5) { c.trees=.6; c.broad=.35; } return c; }
    const Wood* wood() const override { return wood_ ? &*wood_ : nullptr; }

    void fill(const Tile& tile, int n, double* height, Cover* cover) const override {
        const double side=tile.side(R_), step=side/n, far=length(tile.at(.5,.5)-up_)*R_; if (far>kOuter+side) { ground_->fill(tile,n,height,cover); return; }
        const int w=n+3; std::vector<std::uint8_t> drowned; if (cover) drowned.assign(std::size_t(w*w),0); const auto place=[&](int i, int j) { return spot(tile.at(double(i-1)/n,double(j-1)/n)); };
        if (far+side*.85>kInner) ground_->fill(tile,n,height,cover); else if (cover) std::fill(cover,cover+w*w,Cover{});
        for (int j=0;j<w;++j) for (int i=0;i<w;++i) { const Spot p=place(i,j); if (const double k=p.share(); k>0) { double& h=height[j*w+i]; if (cover && p.r>kInner) drowned[std::size_t(j*w+i)]=h<ground_->sea() || cover[j*w+i].lake; h=k>=1 ? base_+land(p.x,p.y,step) : wood::mix(h,base_+land(p.x,p.y,step),k); } }
        if (cover) for (int j=0;j<w;++j) for (int i=0;i<w;++i) {
            const Spot p=place(i,j); const bool water=drowned[std::size_t(j*w+i)]; const double q0=water ? p.share()>.5 : p.green(); if (q0<=0) continue; Cover& to=cover[j*w+i]; const Cover was=to;
            const int a=std::clamp(i,1,w-2), b=std::clamp(j,1,w-2); const double* q=height+b*w+a; paint(p,*q-base_,std::hypot(q[1]-q[-1],q[w]-q[-w])/(2*step),step,to); if (q0<1) blend(to,was,q0);
        }
    }

private:
    struct Spot { double x=0, y=0, r=1e9;
        /// The distance with the edge of this land drawn out into bays and tongues, metres; whole within kInner. Seen from orbit it must not be a disc.
        double ragged() const { const double k=ramp(kInner,46e3,r); return k<=0 ? r : r+k*(46e3*(cloud(x/31e3,y/31e3,91)-.5)+17e3*(cloud(x/11e3,y/11e3,92)-.5)+7e3*(cloud(x/4100,y/4100,93)-.5)); }
        double share() const { return r<=kInner ? 1 : r>=kOuter ? 0 : ramp(61e3,30e3,ragged())*ramp(kOuter,78e3,r); }
        /// How much of the colours is of this land: they thin out in patches, sooner than the heights.
        double green() const { if (r<=kInner) return 1; if (r>=kOuter) return 0; const double k=ramp(60e3,20e3,ragged())*ramp(kOuter,78e3,r); return std::clamp(k+4*k*(1-k)*(.55*(cloud(x/2600,y/2600,94)-.5)+.45*(cloud(x/900,y/900,95)-.5)),0.,1.); } };
    static void blend(Cover& to, const Cover& was, double k) {
        for (const auto part:{&Cover::sand,&Cover::soil,&Cover::rock,&Cover::snow,&Cover::grass,&Cover::trees,&Cover::wet,&Cover::ice}) to.*part=std::uint8_t(wood::mix(was.*part,to.*part,k)+.5);
        for (int i=0;i<3;++i) { to.color[i]=std::uint8_t(wood::mix(was.color[i],to.color[i],k)+.5); if (was.stone[0]|was.stone[1]|was.stone[2]) to.stone[i]=std::uint8_t(wood::mix(was.stone[i],to.stone[i],k)+.5); }
        if (k<.5) { to.clear=was.clear; to.open=was.open; to.seen=was.seen; }
    }
    Vale(std::unique_ptr<Surface> ground, double lat, double lon) : ground_(std::move(ground)), R_(ground_->radius()), up_(direction(lat,lon)) {
        const double la=lat*kPi/180, lo=lon*kPi/180; east_={-std::sin(lo),0,-std::cos(lo)}; north_={-std::sin(la)*std::cos(lo),std::cos(la),std::sin(la)*std::sin(lo)};
        base_=std::max(ground_->height(up_,4000),ground_->sea()>-1e30 ? ground_->sea()+90 : -1e30);
        if (const Wood* w=ground_->wood()) {
            wood_.emplace(*w); wood_->glade=0; dress(*wood_,lat,lon);
        }
    }
    Spot spot(Vec d) const { if (dot(d,up_)<.99) return {}; Spot p; p.x=dot(d,east_)*R_; p.y=dot(d,north_)*R_; p.r=std::hypot(p.x,p.y); return p; }
    static double ramp(double a, double b, double v) { const double t=std::clamp((v-a)/(b-a),0.,1.); return t*t*(3-2*t); }
    static double seen(double l, double step) { return ramp(1.6,3.4,l/step); }       // what a mesh of this step can carry of waves that long
    static double corner(double x, double y, std::uint32_t s) { std::uint32_t h=std::uint32_t(std::int64_t(x))*0x9E3779B1u^std::uint32_t(std::int64_t(y))*0x85EBCA77u^s*0xC2B2AE3Du; h^=h>>15; h*=0x2C1B3C6Du; h^=h>>12; h*=0x297A2D39u; h^=h>>15; return double(h>>8)/16777216; }
    /// Smooth, 0..1; `dx`, `dy`: its slope.
    static double cloud(double x, double y, std::uint32_t s, double* dx=nullptr, double* dy=nullptr) {
        const double fx=std::floor(x), fy=std::floor(y), p=x-fx, q=y-fy, u=p*p*p*(p*(p*6-15)+10), v=q*q*q*(q*(q*6-15)+10);
        const double a=corner(fx,fy,s), b=corner(fx+1,fy,s), c=corner(fx,fy+1,s), d=corner(fx+1,fy+1,s);
        if (dx) { *dx=30*p*p*(p*(p-2)+1)*(b-a+(a-b-c+d)*v); *dy=30*q*q*(q*(q-2)+1)*(c-a+(a-b-c+d)*u); }
        return a+(b-a)*u+(c-a)*v+(a-b-c+d)*u*v;
    }
    /// How far a place belongs to the mountains: they stand in the west, half of the skyline, and run out into hills.
    static double range(double x, double y, double r) { const double west=-x/std::max(r,1.), a=west+.16*(cloud(x/7000,y/7000,3)-.5)+ramp(17e3,34e3,r)*(1.5*(cloud((x*.8+y*.6)/23e3,(y*.8-x*.6)/23e3,4)-.5)+.5*(cloud((x*.6-y*.8)/8e3,(y*.6+x*.8)/8e3,5)-.5)); return ramp(7.5e3,17e3,r)*ramp(-.10,.62,a)*(r<24e3 ? 1 : ramp(66e3,24e3,r+34e3*ramp(24e3,40e3,r)*(cloud(x/19e3,y/19e3,6)-.5))); }
    /// Metres over the field.
    static double land(double x, double y, double step) {
        const double r=std::hypot(x,y); double h=0;
        // The field: long swells, then what the feet feel.
        static constexpr double wave[][2]={{190,1.5},{63,.46},{17,.13},{5.1,.045},{1.6,.016},{.52,.0065},{.17,.0025}}; std::uint32_t s=11;
        for (const auto& w:wave) { const double on=seen(w[0],step); if (on<=0) break; const double c=s&1 ? .8 : .6, d=s&1 ? .6 : -.8; h+=on*w[1]*(cloud((x*c+y*d)/w[0],(y*c-x*d)/w[0],s)-.5)*2; ++s; }
        // Hills: rounded, higher the farther.
        const double hills=ramp(kField,2200,r); if (hills>0) {
            double sum=0; s=21; for (const auto& w:{std::array{2300.,1.},std::array{1050.,.52},std::array{430.,.20},std::array{160.,.055},std::array{60.,.017}}) { const double on=seen(w[0],step); if (on<=0) break; sum+=on*w[1]*cloud(x/w[0]+s*.37,y/w[0],s); ++s; }
            h+=hills*(46+ramp(1500,7e3,r)*95)*std::max(sum*1.6-.62,-.12);
        }
        // Mountains: ridges whose flanks are cut by gullies; where it is steep already smaller forms are weaker, so water seems to have worked there.
        const double m=range(x,y,r); if (m>0) {
            const double wx=x+900*(cloud(x/3100,y/3100,41)-.5), wy=y+900*(cloud(x/3100,y/3100,42)-.5); double l=6400, a=1, sum=0, gx=0, gy=0, keep=1; s=51;
            for (int k=0;k<12;++k, l*=.49, a*=.5, ++s) {
                const double on=seen(l,step); if (on<=0) break; const double c=k&1 ? .8 : .28, d=k&1 ? .6 : .96; double dx, dy; const double v=cloud((wx*c+wy*d)/l,(wy*c-wx*d)/l,s,&dx,&dy)*2-1, e=std::sqrt(v*v+.0025), ridge=1-e;
                const double back=-2*v/e; gx+=a*back*(dx*c-dy*d); gy+=a*back*(dx*d+dy*c); sum+=on*a*(ridge*ridge*keep)/(1+.028*(gx*gx+gy*gy)); keep=std::clamp(ridge*1.7,.15,1.);
            }
            const double peaks=.55+.45*cloud(x/9500,y/9500,61); h+=m*(120+2150*peaks*std::max(sum-.18,-.05));
        }
        return h;
    }
    void paint(const Spot& p, double h, double slope, double step, Cover& c) const {
        const double x=p.x, y=p.y, m=range(x,y,p.r), hills=ramp(kField*1.15,kField*2.4,p.r+200*(cloud(x/210,y/210,71)-.5));
        const auto patch=[&](double l, std::uint32_t s) { const double on=seen(l,step); return on>0 ? on*(cloud(x/l,y/l,s)-.5) : 0; };
        const double wide=cloud(x/340,y/340,72)-.5, mid=patch(46,73), fine=patch(9,74), finest=patch(1.7,75)+.6*patch(.42,76), tone=wide*.5+mid*.5+fine*.45+finest*.12;
        // Rock where it is steep and on the heights; there is no line, ribs come down and green climbs between them.
        const double high=ramp(950,1700,h+500*(cloud(x/800,y/800,77)-.5)), rock=std::clamp(m*ramp(.62,1.02,slope+.55*high+.35*patch(130,78)+.2*patch(37,79)),0.,1.);
        double woods=hills*ramp(.44,.62,cloud(x/520,y/520,81)*.65+cloud(x/170,y/170,82)*.35+.16*m*(1-high))*(1-rock)*(1-high)*ramp(.95,.6,slope);
        const double field[3]={.050,.080,.023}, horsetail[3]={.092,.104,.034}, damp[3]={.031,.058,.018}, crown[3]={.018,.034,.011}, heath[3]={.078,.082,.040}, stone[3]={.165,.150,.132}, dark[3]={.092,.084,.076}, soil[3]={.105,.075,.046};
        double k[3]; const double pale=ramp(.0,.42,tone+.1), low=ramp(-.02,-.40,tone);
        for (int i=0;i<3;++i) {
            double v=field[i]+(horsetail[i]-field[i])*pale*.75; v+=(damp[i]-v)*low*.7; v+=(heath[i]-v)*std::max(high,m*.45)*.8; v+=(crown[i]-v)*woods*(step>14 ? .92 : .45);
            const double beds=.5+.5*std::sin(h/23+4*(cloud(x/900,y/900,83))); v+=(stone[i]+(dark[i]-stone[i])*(.35*beds+.5*std::clamp(.5+patch(75,84)*1.6,0.,1.))-v)*rock; k[i]=v*(1+.22*fine+.13*finest);
        }
        const double bare=p.r<200 ? trail(x,y,step) : 0; if (bare>0) for (int i=0;i<3;++i) k[i]+=(soil[i]*(.80+.35*fine+.42*finest)-k[i])*bare;
        c=Cover{}; for (int i=0;i<3;++i) { c.color[i]=byte(std::sqrt(std::clamp(k[i],0.,1.))); c.stone[i]=byte(std::sqrt(wood::mix(soil[i],stone[i],std::max(rock,.35)))); }
        const double green=(1-rock)*(1-.35*woods*(step<14))*(1-bare); c.grass=byte(green); c.rock=byte(rock); c.soil=byte((1-rock)*(1-green)); c.trees=byte(p.r<6500 ? woods*.8*ramp(6500,5200,p.r) : 0); c.wet=byte(.28+.4*low+.12*bare); c.clear=byte(hills<.5);
    }
    /// 0..1: how bare the trail of the herd is, a strip some seven metres wide and sixty long with a ragged edge.
    static double trail(double x, double y, double step) {
        const double u=x-kTrail[0], v=y-kTrail[1], along=u*std::sin(kTrailWay)+v*std::cos(kTrailWay), across=u*std::cos(kTrailWay)-v*std::sin(kTrailWay)+2.2*std::sin(along/11); if (std::fabs(across)>9 || std::fabs(along)>46) return 0;
        const double torn=2.4*(cloud(x/3.1,y/3.1,86)-.5)+seen(.8,step)*1.1*(cloud(x/.8,y/.8,87)-.5)+seen(.23,step)*.4*(cloud(x/.23,y/.23,88)-.5); return ramp(4.6,3.3,std::fabs(across)+torn)*ramp(42,24,std::fabs(along)+4*torn);
    }
    static std::uint8_t byte(double v) { return std::uint8_t(std::clamp(v,0.,1.)*255+.5); }

    std::unique_ptr<Surface> ground_; double R_, base_=0; Vec up_, east_, north_; std::optional<Wood> wood_;
};

} // namespace genesis::planet
