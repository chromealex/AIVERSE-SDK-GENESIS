#pragma once
// Pits, heaps, sunken courts and ditches that a people has dug into the ground (docs/digging.md): a Surface over another Surface. Who digs, where and how much is told by
// world/Diggings.h; here is only the form of it and what lies open in it. No renderer.
//
// The form is worked out on the plane of a work, metres ahead (the way out) and to the left. Everything goes down from the ground as it was, so a pit on a slope lies on
// the slope and its rim meets the meadow without a step. What a mesh is too coarse for is not cut but averaged: benches become an even slope, a small pit a dark patch.
#include "Noise.h"
#include "Tile.h"
#include <algorithm>
#include <array>
#include <cstring>
#include <functional>
#include <memory>
#include <span>
#include <utility>
#include <vector>

namespace genesis::planet {

/// One place where ground was taken or thrown. Plain memory: it travels to every worker as it lies.
struct Work {
    enum Kind : std::int32_t { Pit, Heap, Court, Ditch, Found };      // Ditch: a way for water, told by nodes (Way); Found: whatever somebody dug under what they built, told point by point
    std::int32_t kind=Pit; std::uint32_t seed=1; Vec at;
    double heading=0;                       // radians from north towards east: where the way out of a pit leads
    double along=20, across=16, deep=5;     // half of its length and width at the rim, metres down; Heap: up
    double bench=1.6, face=3, side=1.2;     // height of one step, rise over run of its wall; rise over run of the whole wall, or of the heap
    double way=1.6, grade=.18;              // half the width of the ramp and how steep it goes; way 0: none
    double old=0;                           // 0: in use; to 1: given up, the walls have run down and the meadow has come back
    double wet=0;                           // 0..1 how damp the floor is
    float soil[3]{.20f,.14f,.09f}, under[3]{.30f,.24f,.17f}, rock[3]{.24f,.23f,.21f};     // linear: the top half metre, what lies under it, what lies under that
    double rockAt=6;                        // metres down to the hard ground
    double level=0;                         // Found: metres over the radius that the ground round it was brought to, over the length and width; it goes over into the land within `ease` metres
    double ease=4, grid=0;                  // grid: metres of one square of dug, which lies round the middle; dug: how deep, 255: deep. Rows from right to left, each from the back to the way ahead
    static constexpr int kGrid=48; std::array<std::uint8_t,std::size_t(kGrid*kGrid)> dug{};
    /// One point of a ditch, eight bytes of `dug`. x, y: ahead and to the left, 5 cm each; bed: over `level`, cm; water: how deep it stands, cm; form: 0..63 half the width of the bed in 4 cm, +64: the way to the next is a hollow under whole ground, +128: over it a shaft comes up here. `grid` counts them; side: how far the wall lies back for a metre up; deep: the most metres under the ground.
    struct Way { std::int16_t x=0, y=0, bed=0; std::uint8_t water=0, form=0; }; static constexpr int kWays=128; static_assert(sizeof(Way)==8);
    Way way_(int i) const { Way w; std::memcpy(&w,dug.data()+std::size_t(i)*8,8); return w; }
    void way_(int i, const Way& w) { std::memcpy(dug.data()+std::size_t(i)*8,&w,8); }
};

class Delve final : public Surface {
public:
    /// The ground with a place for works in it, once: where one is under it already it comes back as it is.
    static std::unique_ptr<Surface> bare(std::unique_ptr<Surface> ground) { if (!ground || ground->folded() || of(ground.get())) return ground; auto t=std::unique_ptr<Delve>(new Delve); t->ground_=std::move(ground); return t; }
    static Delve* of(Surface* s) { return const_cast<Delve*>(of(static_cast<const Surface*>(s))); }
    static const Delve* of(const Surface* s) { for (;s;s=s->under()) if (const auto* d=dynamic_cast<const Delve*>(s)) return d; return nullptr; }
    /// The land as it was before anybody dug: plans are made on it, or the pits of a town would move its houses, and these the pits.
    static const Surface& untouched(const Surface& s) { const auto* d=of(&s); return d ? *d->ground_ : s; }
    /// How high the ground will be with these works in it, for who has only the ground without them, which has to live as long.
    static std::function<double(Vec, double)> dug(const Surface& ground, std::span<const Work> works) { auto t=std::shared_ptr<Delve>(new Delve); t->radius_=ground.radius(); t->dig(works); return [&ground,t=std::move(t)](Vec d, double step) { return t->cut(ground.height(d,step),d,step); }; }
    void dig(std::span<const Work> works) { pits_.clear(); for (const auto& w:works) pits_.push_back(set(w)); }
    bool any() const { return !pits_.empty(); }

    const Surface* under() const override { return ground_.get(); }
    double radius() const override { return ground_ ? ground_->radius() : radius_; }
    double sea() const override { return ground_->sea(); }
    double warmth(Vec d) const override { return ground_->warmth(d); }
    double height(Vec d, double step) const override { return cut(ground_->height(d,step),d,step); }
    void heights(const std::array<Vec,8>& d, double step, std::array<double,8>& h) const override { ground_->heights(d,step,h); if (!pits_.empty()) for (std::size_t i=0;i<8;++i) h[i]=cut(h[i],d[i],step); }
    bool swept(Vec d, double r) const override { for (const auto& p:pits_) if (p.w.old<.5 && near(p,d)) { const auto [u,v]=on(p,d); if (p.w.kind==Work::Found && yard(p.w,u,v)>.5) return true; if (p.w.kind==Work::Ditch) { const Run q=run(p,u,v); if (q.off<1e8 && !q.under && q.off-q.half-q.water*p.w.side<.5+r) return true; if (q.shaft<2.6+r) return true; continue; } if (inside(p.w,u,v)>(p.w.kind==Work::Found ? -.6-r : p.w.kind==Work::Court ? -2 : -3)) return true; } return ground_->swept(d,r); }
    void boulders(const Tile& t, double least, double most, std::vector<Boulder>& out) const override { const auto from=out.size(); ground_->boulders(t,least,most,out); if (!pits_.empty()) out.erase(std::remove_if(out.begin()+std::ptrdiff_t(from),out.end(),[&](const Boulder& b) { return swept(b.dir,b.radius); }),out.end()); }
    void fill(const Tile& tile, int n, double* height, Cover* cover) const override {
        ground_->fill(tile,n,height,cover); const double R=radius(), step=tile.side(R)/n;
        // Only the points round a work are looked at: where it lies on the tile follows from its sides, straight enough for so small a piece of a ball.
        const Vec mid=tile.at(.5,.5), du=tile.at(1,.5)-tile.at(0,.5), dv=tile.at(.5,1)-tile.at(.5,0); const double uu=dot(du,du), vv=dot(dv,dv), uv=dot(du,dv), det=uu*vv-uv*uv; const bool flat=tile.side(R)<R*.01 && det>0;
        for (const auto& p:pits_) { if (length(mid-p.w.at)*R>p.reach+tile.side(R)*.9+4*step || step>=p.reach) continue; int i0=-1, i1=n+1, j0=-1, j1=n+1;
            if (flat) { const Vec to=p.w.at-mid; const double a=dot(to,du), b=dot(to,dv), x=(.5+(a*vv-b*uv)/det)*n, y=(.5+(b*uu-a*uv)/det)*n, r=p.reach*n/(R*std::sqrt(det/std::max(uu,vv)))+2; i0=std::max(i0,int(std::floor(x-r))); i1=std::min(i1,int(std::ceil(x+r))); j0=std::max(j0,int(std::floor(y-r))); j1=std::min(j1,int(std::ceil(y+r))); }
            for (int j=j0;j<=j1;++j) for (int i=i0;i<=i1;++i) { const Vec d=tile.at(double(i)/n,double(j)/n); if (!near(p,d)) continue; const auto [u,v]=on(p,d); const auto at=std::size_t((j+1)*(n+3)+i+1); if (p.w.kind==Work::Ditch) { const Run q=run(p,u,v); if (q.off<1e8) lead(p,q,d,step,height[at],cover+at); continue; } const double seen=ease(2-step/(p.reach*.5)), lift=shape(p.w,u,v,step)*seen; height[at]=evened(p.w,u,v,height[at],seen)+lift; cover[at]=open(p.w,u,v,lift,step,cover[at]); } }
    }

    /// Metres the ground went up at a place of the plane of a work, u ahead and v to the left; step: of the mesh.
    static double shape(const Work& w, double u, double v, double step) {
        if (w.kind==Work::Court) return court(w,u,v,step); if (w.kind==Work::Found) return -w.deep*found(w,u,v); const double in=inside(w,u,v); if (w.kind==Work::Heap) return heap(w,u,v,in,step); if (in<-3 && !(w.way>0 && u>0)) return 0;
        const double run=w.bench/std::max(w.side,.05), wall=std::min(std::max(w.bench/std::max(w.face,.1),3.5*step),.8*run), even=ease((step/std::max(run*.5,.05)-.5)*1.2), mild=std::max(w.old,even);
        const double sag=std::clamp((in+.35)*w.side,0.,w.deep); double down=0; if (mild<1) { const int n=int(std::ceil(w.deep/w.bench-1e-6)); for (int k=0;k<n;++k) { const double b=std::min(w.bench,w.deep-k*w.bench), x=in-k*run-.35*grain(u,v,3.1,step,w.seed+20+unsigned(k)); if (x<-.3) break; down+=b*soft(x/std::max(wall,.05)); } }
        // An old pit is a hollow: its benches ran down and filled the floor.
        const double hollow=.72*w.deep*ease(in*w.side/w.deep*.62); down=std::lerp(down,std::lerp(sag,hollow,w.old),mild);
        if (w.way>0) { const double from=mouth(w), c=v-bend(w,u), ramp=soften((from-u)*w.grade,w.deep), foot=from-w.deep/w.grade, x=(std::max(std::fabs(c)-w.way,0.)+std::max(foot-u,0.))*std::lerp(std::min(w.face*.6,1.4),w.side,mild); const double cutIn=std::clamp(down,ramp-x,ramp+x); down=std::lerp(cutIn,down,w.old); }
        const double rough=(.10*grain(u,v,1.3,step,w.seed+3)+.05*grain(u,v,.5,step,w.seed+4)+.16*grain(u,v,5,step,w.seed+5))*std::min(down,1.)*(1-.5*w.old); return -std::max(down+rough,0.);
    }
    /// Loose measure of what it took out of the ground (or put on it), cubic metres.
    static double volume(const Work& w) { const double a=std::max(w.along,w.across)*1.5+6, d=std::max(.25,a/160); double sum=0; for (double u=-a+d/2;u<a;u+=d) for (double v=-a+d/2;v<a;v+=d) sum+=shape(w,u,v,.01); return std::fabs(sum)*d*d; }
    /// Where the ramp of a pit begins, metres ahead of its middle; it goes down along one wall and turns in to the floor. bend(): its middle line there, metres to the left.
    static double mouth(const Work& w) { return .90*w.along+1.5; }
    static double bend(const Work& w, double u) { return (w.seed&1 ? 1 : -1)*w.across*(.56-.44*ease((mouth(w)-u)*w.grade/std::max(w.deep,.1)-.15)+.02*std::sin(u*.21)); }
    /// The wall of a sunken court from its middle, metres; `look` tells one from another. The walls of world/AbodeSunken.h stand on the same line.
    static double rim(double a, unsigned look, double angle) { const double n=3+look%3; return a*(1+.085*std::cos(n*angle+1.7*look)+.045*std::cos((n+2)*angle+2.9*look+1)); }
    /// How much of its depth a place of a Found has, 0..1: a wall is as thick as one square.
    static double found(const Work& w, double u, double v) {
        if (w.grid<=0) return 0; const double x=u/w.grid+Work::kGrid*.5-.5, y=v/w.grid+Work::kGrid*.5-.5; const int i=int(std::floor(x)), j=int(std::floor(y)); if (i<-1 || j<-1 || i>=Work::kGrid || j>=Work::kGrid) return 0; const auto at=[&](int a, int b) { return a<0 || b<0 || a>=Work::kGrid || b>=Work::kGrid ? 0. : w.dug[std::size_t(b*Work::kGrid+a)]/255.; };
        const double a=x-i, b=y-j; return std::lerp(std::lerp(at(i,j),at(i+1,j),a),std::lerp(at(i,j+1),at(i+1,j+1),a),b);
    }
    /// The ground round something that was built on a level: its height there where it was `h`.
    static double evened(const Work& w, double u, double v, double h, double much=1) { if (w.kind!=Work::Found) return h; const double x=std::max(std::fabs(u)-w.along,0.), y=std::max(std::fabs(v)-w.across,0.); return std::lerp(h,w.level,much*ease(1-std::hypot(x,y)/std::max(w.ease,.1))); }
    /// How clear those who live there keep the ground round what they built, 0..1: no trees at the wall, little grass.
    static double yard(const Work& w, double u, double v) { return ease((4-std::hypot(std::max(std::fabs(u)-w.along,0.),std::max(std::fabs(v)-w.across,0.)))/2.5); }
    /// Metres inside the rim, below zero outside of it: an outline that nobody drew with a cord.
    static double inside(const Work& w, double u, double v) {
        if (w.kind==Work::Found) { const double r=w.grid*.75; double most=0; for (const auto& [a,b]:{std::pair{0.,0.},{r,0.},{-r,0.},{0.,r},{0.,-r}}) most=std::max(most,found(w,u+a,v+b)); return most>.02 ? found(w,u,v)*w.grid : -9.; }
        if (w.kind==Work::Court) return rim(w.along,w.seed,std::atan2(v,u))-std::hypot(u,v); const double x=u/w.along, y=v/w.across, q=std::hypot(x,y); if (w.kind==Work::Heap) return (1-q)*std::min(w.along,w.across); const double c=q>1e-6 ? x/q : 1, s=q>1e-6 ? y/q : 0;
        return (1-q*(1+.13*grain(c*1.3+5,s*1.3,1,0,w.seed)+.05*grain(c*3.1,s*3.1+9,1,0,w.seed+1)))*std::min(w.along,w.across);
    }

private:
    struct Pit { Work w; Vec ahead, left; double reach=0; double cell=0, far=0; std::vector<std::array<std::uint8_t,2>> by; };      // of a ditch: which of its nodes a square of the map has to ask, kMap a side of `cell` metres; far: how wide it works
    static constexpr int kMap=40;
    /// The nearest place of a ditch. off: metres from its middle line; half, bed, water: of it there; shaft: metres to the nearest shaft; ahead: the way it runs, in the plane.
    struct Run { double off=1e9, half=0, bed=0, water=0, shaft=1e9, x=0, y=0; bool under=false; };
    static Run run(const Pit& p, double u, double v) {
        Run o; const int a=int(std::floor(u/p.cell+kMap*.5)), b=int(std::floor(v/p.cell+kMap*.5)); if (a<0 || b<0 || a>=kMap || b>=kMap) return o; const auto [from,to]=p.by[std::size_t(b*kMap+a)]; if (from>to) return o; double under=1e9; Run low;
        for (int i=from;i<=to;++i) { const auto s=p.w.way_(i), e=p.w.way_(i+1); const double x0=s.x*.05, y0=s.y*.05, dx=e.x*.05-x0, dy=e.y*.05-y0, l=std::max(dx*dx+dy*dy,1e-9), t=std::clamp(((u-x0)*dx+(v-y0)*dy)/l,0.,1.), off=std::hypot(u-x0-dx*t,v-y0-dy*t); for (const auto& q:{s,e}) if (q.form&128) o.shaft=std::min(o.shaft,std::hypot(u-q.x*.05,v-q.y*.05));
            Run& q=(s.form&64) ? low : o; double& best=(s.form&64) ? under : o.off; if (off<best) { best=off; const double L=std::sqrt(l); q.half=std::lerp(double(s.form&63),double(e.form&63),t)*.04; q.bed=std::lerp(double(s.bed),double(e.bed),t)*.01; q.water=std::lerp(double(s.water),double(e.water),t)*.01; q.x=dx/L; q.y=dy/L; } }
        if (o.off>1e8 && under<1e8) { const double shaft=o.shaft; o=low; o.off=under; o.shaft=shaft; o.under=true; } return o;
    }
    /// The ground and what lies on it at a ditch: cut down to the bed, or banks set up where the land lies lower than the water; the soil on both sides, the water in it, and round a shaft the ring of what was hauled up.
    double lead(const Pit& p, const Run& q, const Vec& d, double step, double& h, Cover* cover) const {
        const auto& w=p.w; const double land=h; const auto at=[&](double u) { const Vec m=(d-w.at)*radius(); return grain(dot(m,p.ahead),dot(m,p.left),u,step,w.seed); };
        if (q.shaft<4) { const double r=q.shaft+.12*at(.9); h+=(.55*ease((3-r)/1.6)*ease((r-.35)/.6)-2.6*ease((.95-r)/.4))*ease(2-step/.7); if (cover && r<3.4) dye(*cover,ease((3.4-r)/1.2)*.85,w.under,1); }
        if (q.under) return h; const double level=w.level+q.bed+q.water, down=std::max(land-w.level-q.bed,0.);
        // Knots farther apart than the ditch is wide would hit it now and then: to such a mesh it is wider and its walls lie flatter, and farther off it goes over into the land.
        const double half=q.half+.55*step, side=std::max(w.side,1.5*step/std::max(down,.4)), edge=half+q.water*side, lip=half+down*side+.35, seen=ease(2.2-step/std::max(.5,.45*(q.half+down*w.side+.35))), r=q.off+.05*at(.7);
        const double cut=w.level+q.bed+std::max(r-half,0.)/std::max(side,.05), bank=level+.16-std::max(r-edge-.45,0.)*.6, heap=std::min(.55,.32*std::sqrt(std::max(down*(2*q.half+down*w.side),0.)));
        double y=std::max(land,std::min(bank,land+2.5)); y+=heap*ease(1-std::fabs(r-lip-.5)/.95)*(1+.4*at(1.6)); y=std::min(y,cut); const double wet=level-cut; h=std::lerp(land,y,seen);
        if (!cover) return h; Cover& c=*cover; const double cover1=std::min(1.,(2*edge+.5)/std::max(step,.01)), bare=ease((lip+1.3-r)/.8)*(r<edge+.1 ? 1 : .8); if (bare>0) dye(c,bare*std::max(seen,.8*cover1),w.under,.95-.3*ease((edge+.5-r)/.5));
        // Along the water it is green on both sides, seen from afar when the ditch is not.
        const double green=ease((edge+3.2+.8*at(2.3)-r)/2)*(1-ease((edge+.55-r)/.4)*seen)*std::min(1.,3.2/std::max(step*.7,1.)); if (green>0) { c.grass=std::uint8_t(std::max(double(c.grass),215*green)); const double leaf[3]{w.rock[0],w.rock[1],w.rock[2]}; for (int i=0;i<3;++i) { const double was=double(c.color[i])/255; c.color[i]=std::uint8_t(std::clamp(std::lround(255*std::sqrt(std::lerp(was*was,leaf[i],.6*green))),0l,255l)); } }
        if (q.water>.004 && seen>.5 && step<1.1*(q.half+q.water*w.side)) { const double most=std::max(.05*step,.05), share=std::clamp(.5+wet/(2*most),0.,1.); c.deep=float(std::max(wet,-2.)); if (wet>0) { h=std::max(h,level); c.lake=std::uint8_t(std::max(128.,std::ceil(share*255))); c.wet=255; c.grass=c.trees=0; c.shoal=std::uint8_t(std::clamp(254*std::exp(-wet/.5),0.,254.)+1); c.froth=0; c.clear=255;
                const Vec east=normalize(std::fabs(d.y)>.9999 ? Vec{0,0,1} : cross({0,1,0},d)), north=cross(d,east), along=p.ahead*q.x+p.left*q.y; c.flow[0]=std::uint8_t(std::lround(128+70*dot(along,east))); c.flow[1]=std::uint8_t(std::lround(128+70*dot(along,north))); } else c.lake=std::max(c.lake,std::uint8_t(std::min(127.,share*255))); }
        return h;
    }
    static void dye(Cover& c, double much, const float* rgb, double k) { much=std::clamp(much,0.,1.); const auto fade=[&](std::uint8_t& o, double to) { o=std::uint8_t(std::clamp(std::lround(std::lerp(double(o),to,much)),0l,255l)); }; fade(c.grass,0); fade(c.trees,0); fade(c.rock,0); fade(c.sand,0); fade(c.snow,0); fade(c.soil,250); if (much>.3) c.clear=255; const bool own=c.stone[0]|c.stone[1]|c.stone[2]; for (int i=0;i<3;++i) { const double was=double(c.color[i])/255, soil=own ? double(c.stone[i])/255 : was, to=std::lerp(soil*soil,double(rgb[i]),.4)*k; c.color[i]=std::uint8_t(std::clamp(std::lround(255*std::sqrt(std::lerp(was*was,to,much))),0l,255l)); } }
    static void map(Pit& p) {
        const auto& w=p.w; double most=1; const int n=std::clamp(int(w.grid),0,Work::kWays); for (int i=0;i<n;++i) { const auto q=w.way_(i); most=std::max({most,std::fabs(q.x*.05),std::fabs(q.y*.05)}); } p.far=3.5+w.deep*w.side+1.2; most+=p.far; p.cell=2*most/kMap; p.reach=most*1.4143; p.by.assign(std::size_t(kMap*kMap),{255,0});
        for (int i=0;i+1<n;++i) { const auto a=w.way_(i), b=w.way_(i+1); const auto in=[&](double v) { return std::clamp(int(std::floor(v/p.cell+kMap*.5)),0,kMap-1); }; const int u0=in(std::min(a.x,b.x)*.05-p.far), u1=in(std::max(a.x,b.x)*.05+p.far), v0=in(std::min(a.y,b.y)*.05-p.far), v1=in(std::max(a.y,b.y)*.05+p.far); for (int v=v0;v<=v1;++v) for (int u=u0;u<=u1;++u) { auto& o=p.by[std::size_t(v*kMap+u)]; if (o[0]>o[1]) o={std::uint8_t(i),std::uint8_t(i)}; else o={std::uint8_t(std::min<int>(o[0],i)),std::uint8_t(std::max<int>(o[1],i))}; } }
    }
    std::unique_ptr<Surface> ground_; double radius_=0; std::vector<Pit> pits_;

    static Pit set(const Work& w) { Pit p; p.w=w; const Vec e=std::fabs(w.at.y)<.9999 ? normalize(cross(Vec{0,1,0},w.at)) : Vec{1,0,0}, n=cross(w.at,e); p.ahead=n*std::cos(w.heading)+e*std::sin(w.heading); p.left=cross(w.at,p.ahead); p.reach=w.kind==Work::Found ? std::hypot(w.along,w.across)+w.ease+.5 : std::max(w.along,w.across)*1.35+9; if (w.kind==Work::Ditch) map(p); return p; }
    bool near(const Pit& p, const Vec& d) const { return length(d-p.w.at)*radius()<p.reach; }
    std::pair<double,double> on(const Pit& p, const Vec& d) const { const Vec q=(d-p.w.at)*radius(); return {dot(q,p.ahead),dot(q,p.left)}; }
    double cut(double h, const Vec& d, double step) const { for (const auto& p:pits_) if (near(p,d)) { const auto [u,v]=on(p,d); if (p.w.kind==Work::Ditch) { const Run q=run(p,u,v); if (q.off<1e8) lead(p,q,d,step,h,nullptr); continue; } const double seen=ease(2-step/(p.reach*.5)); h=evened(p.w,u,v,h,seen)+shape(p.w,u,v,step)*seen; } return h; }

    static double ease(double t) { t=std::clamp(t,0.,1.); return t*t*(3-2*t); }
    /// 0 .. 1 over a wall with a worn lip above and crumbled soil at its foot: no edge is sharp.
    static double soft(double t) { return ease((t+.28)/1.62); }
    static double soften(double v, double most) { const double k=.35; v=v<-k ? 0 : v<k ? (v+k)*(v+k)/(4*k) : v; const double r=most-v; return r<-k ? most : r<k ? most-(r+k)*(r+k)/(4*k) : v; }
    static double grain(double x, double y, double size, double step, std::uint32_t seed) {
        const double keep=ease((.5-step/size)*4); if (keep<=0) return 0; x/=size; y/=size; const double fx=std::floor(x), fy=std::floor(y); x-=fx; y-=fy;
        const auto at=[&](int i, int j) { const auto h=Lattice::hash(std::uint32_t(std::int64_t(fx)+i),std::uint32_t(std::int64_t(fy)+j),7u,seed); return (double(h&0xffffu)/32767.5-1)*(x-i)+(double(h>>16)/32767.5-1)*(y-j); };
        const double a=ease(x), b=ease(y); return keep*std::clamp(1.4*std::lerp(std::lerp(at(0,0),at(1,0),a),std::lerp(at(0,1),at(1,1),a),b),-1.,1.);
    }
    /// Heaps grow basket by basket from several places: cones that ran into one another.
    static double heap(const Work& w, double u, double v, double in, double step) {
        if (in<-2) return 0; double h=-1e9; for (unsigned k=0;k<7;++k) { const auto r=Lattice::hash(k,3u,9u,w.seed); const double a=double(r&0xffffu)/65536*2*kPi, far=k ? .62*std::sqrt(double(r>>16)/65536) : 0, high=w.deep*(k ? .55+.4*double((r>>8)&255u)/255 : 1);
            const double t=high-w.side*(std::sqrt(std::pow(std::hypot(u-far*w.along*std::cos(a),v-far*w.across*std::sin(a)),2)+1.2)-1.1), s=.5+.5*std::clamp((t-h)/.7,-1.,1.); h=std::lerp(h<-1e8 ? t : h,t,s)+.7*s*(1-s)*.5; }
        const double k=.45; h+=.22*grain(u,v,2.3,step,w.seed+3)+.08*grain(u,v,.7,step,w.seed+4); h=h<-k ? 0 : h<k ? (h+k)*(h+k)/(4*k) : h; return h*ease((in+2)/2.5)*std::lerp(1.,.72,w.old);
    }
    /// Behind the walls of a court, under the ring round it, the ground falls to below its floor. The mesh of the ground is three steps wide: a coarse one falls within the court, so it never gapes outside of the ring.
    static double court(const Work& w, double u, double v, double step) { const double out=inside(w,u,v)+1.05; return out<=0 ? 0 : -w.deep*ease(out/std::max(.80,4.5*step)); }
    static Cover open(const Work& w, double u, double v, double lift, double step, Cover c) {
        if (w.kind==Work::Found) if (const double k=yard(w,u,v); k>0) { c.trees=std::uint8_t(c.trees*(1-k)); c.grass=std::uint8_t(c.grass*(1-.75*k)); if (k>.5) c.clear=255; }
        if (w.kind==Work::Court || w.kind==Work::Found) { const double in=inside(w,u,v), b=w.kind==Work::Found ? ease((in+.6)/.6) : ease((in+2.2+.5*grain(u,v,1.7,step,w.seed+11))/1.2); if (b<=0) return c; const auto fade=[&](std::uint8_t& o, double to) { o=std::uint8_t(std::lerp(double(o),to,b)); }; fade(c.grass,0); fade(c.trees,0); fade(c.rock,0); fade(c.soil,250); fade(c.snow,0); c.clear=255; const bool own=c.stone[0]|c.stone[1]|c.stone[2]; for (int i=0;i<3;++i) fade(c.color[i],own ? c.stone[i] : c.color[i]); c.stone[0]=c.stone[1]=c.stone[2]=0; return c; }
        const double in=inside(w,u,v), down=-lift, blot=grain(u,v,2.7,step,w.seed+11), fine=grain(u,v,.9,step,w.seed+12), wide=grain(u,v,8,step,w.seed+13); const bool up=w.kind==Work::Heap; const double edge=up ? lift*2.6-.5 : in+1.6;
        double bare=ease((edge+1.5*blot+.8*fine+1.3*wide+1.1)/3.4); if (!up && w.way>0 && u>0) { const double x=std::fabs(v-bend(w,u))-w.way; bare=std::max(bare,ease((.7-x+.5*blot)/1.5)*ease((mouth(w)+1.5-u)/3+.4*blot)); }
        bare*=1-w.old*std::clamp(.93+.3*wide,0.,1.); if (bare<=.004) return c;
        // What the spade has laid open: the dark top, then the ground under it in its beds, then the hard one, each going over into the next. All of it is kin to the soil that lies there, so its colour
        // is taken from that. A heap has everything, turned over.
        const double bed=down+.18*blot+.02*u, band=.5+.5*std::sin(bed*4.1+w.seed%13+1.7*std::sin(bed*1.3)); const double top=up ? .22+.30*ease(.5+wide)+.5*ease(1-lift/.7) : 1-ease((bed-.10)/.8), hard=up ? .10*ease(wide+.5) : ease((bed-w.rockAt+1.2*wide)/3), flat=ease((down-w.deep+.35)/.3);
        double k=(up ? .92 : std::lerp(.82+.30*band,.93,flat))*(1+.10*fine+.10*blot); if (!up) k*=1-.30*w.wet*flat*ease(.5+1.2*wide);
        const auto share=[&](std::uint8_t& o, double v2) { o=std::uint8_t(std::clamp(std::lround(std::lerp(double(o),v2,bare)),0l,255l)); }; const double rock=hard*110; share(c.rock,rock); share(c.soil,250-rock); share(c.sand,0); share(c.grass,0); share(c.trees,0); share(c.snow,c.snow*(up ? .8 : .5)); share(c.lava,0); share(c.wet,255*w.wet*flat*.6);
        const bool own=c.stone[0]|c.stone[1]|c.stone[2]; for (int i=0;i<3;++i) { const double was=double(c.color[i])/255, soil=own ? double(c.stone[i])/255 : was, fresh=std::lerp(std::min(soil*soil*1.9,.7),double(w.under[i]),.45), deep=std::lerp(fresh,std::lerp(fresh*.9,double(w.rock[i]),.30*(1+.7*wide)),hard), now=std::clamp(std::lerp(deep,soil*soil*1.05,top)*k,0.,.9); c.color[i]=std::uint8_t(std::clamp(std::lround(255*std::sqrt(std::lerp(was*was,now,bare))),0l,255l)); }
        c.stone[0]=c.stone[1]=c.stone[2]=0;
        if (bare>.3) c.clear=std::max<std::uint8_t>(c.clear,255); if (!up && down>.3) c.open=std::uint8_t(std::clamp(c.open*(1-.42*std::clamp(down/(std::max(in,0.)+1.2),0.,1.)*(1-w.old)),40.,255.)); return c;
    }
};

} // namespace genesis::planet
