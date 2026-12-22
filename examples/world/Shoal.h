#pragma once
// A school of fish that has no shape of its own: every fish steers by the few around it. A guide that nobody sees swims ahead; one fish in
// eight knows of it, the rest follow whom they see. So a turn runs through the school as a wave, the school stretches, thins and closes,
// parts before whoever comes near and closes behind. A frightened fish frightens its neighbours a moment later, and they stand closer.
//
//   Shoal shoal;  shoal.fill(420, .18, 1, dice, guide, heading);     // how many, metres between them, 1: a school, 0: a loose layer
//   shoal.step(dt, around);                                          // Around: the guide, who is feared, floor and ceiling
//
// Metres in any level frame with y up; no renderer.
#include "engine/spatial/NeighborList.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <vector>

namespace genesis::world {

class Shoal {
public:
    using V3=std::array<double,3>;
    struct Fish { V3 at{}, way{}; double size=1, luck=0, fear=0, phase=0, floor=-1e9, bend=0; };   // way: metres a second; bend: how hard it turns, -1..1
    struct Around {
        V3 guide{}, ahead{}, feared{};    // where the guide is and which way it swims, unit
        double speed=.9, turn=3;            // metres a second at ease; how fast a fish turns, 1/s
        double shy=2.5, bare=1.2;           // from here on they give way to the feared one; nobody comes nearer than this
        double ceiling=-.1, rate=9;         // height of the surface; strokes, radians a second at ease
        std::function<double(double,double)> floor;
    };

    bool empty() const { return fish_.empty(); }
    std::size_t size() const { return fish_.size(); }
    const std::vector<Fish>& fish() const { return fish_; }

    template<class Dice> void fill(int count, double space, double tight, Dice&& dice, V3 guide, V3 heading, double speed) {
        space_=space; tight_=tight; fish_.assign(std::size_t(std::max(count,1)),{}); near_=Near(reach(),mm(space*.8)); turn_=0;
        // An egg on its side, as wide as so many fish need.
        const double r=space*std::cbrt(double(count)*.24/.62)*(1+(1-tight)*.3);
        for (std::size_t i=0;i<fish_.size();++i) for (int tries=0;tries<12;++tries) {
            Fish& f=fish_[i]; double x, y, z; do { x=dice()*2-1; y=dice()*2-1; z=dice()*2-1; } while (x*x+y*y+z*z>1);
            const double a=x*r*1.6, b=z*r, l=std::max(std::hypot(heading[0],heading[2]),1e-6), c=heading[0]/l, s=heading[2]/l;
            f.at={guide[0]+a*c-b*s,guide[1]+y*r*(tight>.5 ? .62 : .4),guide[2]+a*s+b*c};
            const double off=(dice()-.5)*mix(1.2,.3,tight);
            f.way={(c*std::cos(off)-s*std::sin(off))*speed,(dice()-.5)*.1*speed,(s*std::cos(off)+c*std::sin(off))*speed};
            f.luck=dice(); f.size=.88+.24*dice(); f.phase=dice()*40;
            if (std::none_of(fish_.begin(),fish_.begin()+std::ptrdiff_t(i),[&](const Fish& q) { return len(sub(q.at,f.at))<space*.5; })) break;
        }
    }
    void move(V3 by) { for (auto& f:fish_) for (std::size_t i=0;i<3;++i) f.at[i]+=by[i]; }

    void step(double dt, const Around& a) {
        if (fish_.empty() || dt<=0) return;
        // Minds forty times a second at most, bodies every frame.
        if ((due_+=dt)<.024) { for (auto& f:fish_) { for (std::size_t c=0;c<3;++c) f.at[c]+=f.way[c]*dt; f.phase+=dt*stroke(f,a); } return; }
        const double full=std::min(due_,.1); due_=0;
        const std::size_t n=fish_.size();
        items_.resize(n);
        for (std::size_t i=0;i<n;++i) items_[i]={std::uint32_t(i),{mm(fish_[i].at[0]),mm(fish_[i].at[1]),mm(fish_[i].at[2])}};
        near_.update(items_);
        was_=fish_;
        const double wide=space_*std::cbrt(double(n))*mix(1.6,1.,tight_);
        for (std::size_t i=0;i<n;++i) {
            const Fish& o=was_[i]; Fish& f=fish_[i];
            // Neighbours: apart, alike, together.
            V3 apart{}, alike{}, middle{}, push{}; double count=0, fear=0; const double space=space_*(1-.35*o.fear);
            near_.forEachNeighbor(i,[&](std::uint32_t k) {
                const Fish& q=was_[k]; const V3 d=sub(o.at,q.at); const double l=std::max(len(d),1e-4), w=l<space ? 1-l/space : 0;
                // What is behind is hardly seen.
                const double seen=dot(d,o.way)>.6*l*len(o.way) ? .25 : 1;
                for (std::size_t c=0;c<3;++c) { apart[c]+=d[c]/l*w*2.2; alike[c]+=q.way[c]*seen; middle[c]+=q.at[c]*seen; }
                if (l<space_*.36) for (std::size_t c=0;c<3;++c) push[c]+=d[c]/l*(space_*.36-l)*.5;      // two bodies do not share a place
                count+=seen; fear=std::max(fear,q.fear);
            });
            V3 want=mul(o.way,1/std::max(len(o.way),1e-4));
            if (count>0) for (std::size_t c=0;c<3;++c) want[c]+=apart[c]+(alike[c]/count/a.speed)*mix(.45,1.1,tight_)+(middle[c]/count-o.at[c])/space_*mix(.03,.22,tight_);
            // The guide: a few keep it in sight, everyone comes back who has strayed.
            const V3 to=sub(a.guide,o.at); const double far=std::max(len(to),1e-4), knows=o.luck<.125 ? 1 : 0, pull=knows*1.6*std::min(1.,far/wide)+1.1*std::max(0.,far/(wide*1.3)-1);
            for (std::size_t c=0;c<3;++c) want[c]+=to[c]/far*std::min(pull,2.5)+a.ahead[c]*knows*1.4;
            // Its own mind.
            const double t=turn_*(.5+.5*o.luck)+o.luck*90, own=mix(.45,.13,tight_);
            want[0]+=own*std::sin(t*.9); want[1]+=own*.5*std::sin(t*.7+1); want[2]+=own*std::cos(t*.8+2);
            // Whoever comes near is passed on the side where the fish is already.
            const V3 from=sub(o.at,a.feared); const double d=std::max(len(from),1e-3), shock=smooth(a.shy,a.bare,d);
            if (shock>0) for (std::size_t c=0;c<3;++c) want[c]+=from[c]/d*shock*3.2;
            f.fear=std::max({o.fear*std::exp(-full/1.6),shock,std::min(fear*.86,o.fear+full*7)});
            // Ground and surface.
            if ((i+tick_)%8==0 && a.floor) f.floor=a.floor(o.at[0],o.at[2]);
            const double low=f.floor+space_*.8, high=a.ceiling-space_*.6;
            want[1]*=.7; if (o.at[1]<low+space_*2) want[1]+=(low+space_*2-o.at[1])/space_*.6; if (o.at[1]>high-space_*2) want[1]-=(o.at[1]-high+space_*2)/space_*.6;
            const double l=std::max(len(want),1e-4), speed=a.speed*(.92+.16*o.luck)*(1+1.7*f.fear);
            want[1]=std::clamp(want[1],-.55*l,.55*l);
            const double k=1-std::exp(-full*a.turn*(1+2*f.fear)); const V3 before=o.way;
            for (std::size_t c=0;c<3;++c) f.way[c]+=(want[c]/std::max(len(want),1e-4)*speed-f.way[c])*k;
            for (std::size_t c=0;c<3;++c) f.at[c]+=f.way[c]*dt+push[c];
            if (const V3 b=sub(f.at,a.feared);len(b)<a.bare) for (std::size_t c=0;c<3;++c) f.at[c]=a.feared[c]+b[c]*(1+(a.bare/std::max(len(b),1e-3)-1)*std::min(1.,full*8));
            if (f.at[1]>high) f.at[1]=std::max(high,f.at[1]-full*2);
            f.at[1]=std::max(f.at[1],f.floor+space_*.3);
            const double side=(before[0]*f.way[2]-before[2]*f.way[0])/std::max(1e-6,full*std::hypot(before[0],before[2])*std::hypot(f.way[0],f.way[2]));
            f.bend+=(std::clamp(side*.35,-1.,1.)-f.bend)*(1-std::exp(-full*6));
            f.phase+=dt*stroke(f,a);
        }
        turn_+=full; ++tick_;
    }

private:
    using Near=aiverse::lib::algorithms::VerletNeighborList<3,std::uint32_t>;
    static std::int64_t mm(double x) { return std::llround(x*1000); }
    static double stroke(const Fish& f, const Around& a) { return a.rate*(.35+.65*len(f.way)/a.speed)*(.85+.3*f.luck); }
    static double mix(double a, double b, double t) { return a+(b-a)*t; }
    static double smooth(double a, double b, double x) { const double t=std::clamp((x-a)/(b-a),0.,1.); return t*t*(3-2*t); }
    static double dot(const V3& a, const V3& b) { return a[0]*b[0]+a[1]*b[1]+a[2]*b[2]; }
    static double len(const V3& a) { return std::sqrt(dot(a,a)); }
    static V3 sub(const V3& a, const V3& b) { return {a[0]-b[0],a[1]-b[1],a[2]-b[2]}; }
    static V3 mul(const V3& a, double k) { return {a[0]*k,a[1]*k,a[2]*k}; }
    std::int64_t reach() const { return mm(space_*1.9); }

    std::vector<Fish> fish_, was_;
    std::vector<Near::Item> items_;
    double space_=.2, tight_=1, turn_=0, due_=1; std::size_t tick_=0;
    Near near_{100,50};
};

} // namespace genesis::world
