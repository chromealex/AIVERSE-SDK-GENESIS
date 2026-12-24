#pragma once
// The home of the leaf-eared folk, as a body of the generator: one broad tree, its trunk leaning and forked, and under its limbs large woven drops
// on ropes, as weaver birds hang them: a round mouth with a wound rim and a basket for a sill, round windows of thin horn, an awning of leaves,
// nets that sag from drop to drop and ladders of rope. Included by Creature.h; the helpers and the stuffs are those of Arbor.h and ArborSkin.h.
// Of the genome: trunk is the height, wide the radius of the trunk, deep the reach of the limbs, legs the number of drops, arms that of the
// fins at the foot, shag the length of a leaf; base the bark, belly the wood and the straw, mark the leaves, accent what grows young.
#include "Arbor.h"

namespace aiverse::genesis::creature {
namespace nests {
using arbor::Bark; using arbor::Weave; using arbor::Thatch; using arbor::Leaf; using arbor::Hide; using arbor::Lamp; using arbor::Rope; using arbor::Window;

struct Maker : arbor::Maker {
    using arbor::Maker::Maker;
    struct Limb { V a, b, c, d, side; double r, L, wave; };
    struct Drop { V hold, neck, foot; double r, h, a, limb; };        // hold: under the limb; neck: where the rope ends; foot: the lowest place; a: where the mouth looks
    std::vector<Limb> limbs; std::vector<Drop> drops; double fork=0;
    static constexpr V up{0,1,0};

    // ---- The tree ----
    V axis(double y) const { const double q=std::max(0.,y)/fork; return {R*(1.75*q*q+.25*std::sin(q*3.4)),y,R*(.55*q+.35*std::sin(q*2.6))}; }
    double stout(double y) const { const double q=std::clamp(y/fork,0.,1.2); return R*(1-.30*q+.16*q*q*q); }
    double round(double a, double y) const { const double low=std::exp(-std::max(0.,y+.4)/(H*.060)), turn=a+y*.10; return stout(y)*(1+.085*std::sin(turn*3+.7)+.045*std::sin(turn*5-y*.3)+.022*std::sin(a*9+y*.8))+R*1.9*low*fin(a,y); }
    /// The trunk and the limbs are one wood: how far a place is from the skin of them all, with the corners between them filled.
    static constexpr int kKnots=36; std::vector<std::array<std::pair<V,double>,kKnots+1>> knots;
    void knot() { knots.assign(limbs.size(),{}); for (std::size_t i=0;i<limbs.size();++i) for (int k=0;k<=kKnots;++k) { const double t=std::pow(double(k)/kKnots,1.4); knots[i][std::size_t(k)]={on(limbs[i],t),girth(limbs[i],t)}; } }
    double skin(const V& p) const {
        const double top=fork*.36, y=std::min(p.y,top); const V x=axis(y); const V o=p-x; double d=len(o)-round(std::atan2(o.z,o.x),y);
        for (const auto& l:knots) { double best=1e9, r=1; for (int k=0;k<kKnots;++k) { const auto& [a,ra]=l[std::size_t(k)]; const auto& [b,rb]=l[std::size_t(k+1)]; const V e=b-a; const double t=std::clamp(dot(p-a,e)/dot(e,e),0.,1.), g=mix(ra,rb,t), w=len(p-a-e*t)-g; if (w<best) { best=w; r=g; } }
            const double soft=std::max(.05,r*1.15), h=std::max(0.,soft-std::fabs(d-best))/soft; d=std::min(d,best)-h*h*soft*.25; }
        return d;
    }
    /// From a place under the skin outwards along a way, no farther than `most`.
    double reach(const V& from, const V& way, double least, double most) const { double s=least; for (int i=0;i<16;++i) { const double d=skin(from+way*s); if (std::fabs(d)<.004) break; s=std::clamp(s-d*.75,least,most); } return s; }
    V bole(double a, double y, double off=0) const {
        const double q=y/fork, r=round(a,y); const V x=axis(y), d{std::cos(a),0,std::sin(a)}; const double s=q>.12 ? reach(x,d,q>.33 ? r*.2 : r,r+R) : r; return x+d*((s+off-R*.45*smooth(.46,.70,q))*std::sqrt(std::max(.0004,1-std::pow(smooth(.70,.81,q),2.))));      // sinks under the limbs and closes there
    }
    static V on(const Limb& l, double t) { const double s=1-t; return l.a*(s*s*s)+l.b*(3*s*s*t)+l.c*(3*s*t*t)+l.d*(t*t*t)+l.side*(l.L*.022*std::sin(t*9+l.wave)*t)+V{0,l.L*.016*std::sin(t*12+l.wave*2)*t,0}; }
    static V along(const Limb& l, double t) { return unit(on(l,std::min(1.,t+.01))-on(l,std::max(0.,t-.01))); }
    static double girth(const Limb& l, double t) { return l.r*(std::pow(1-t*.97,.72)+.16*std::exp(-t*13))+.035; }
    Limb limb(const V& from, const V& way, double turn, double reach, double top, double r) {
        const V d{std::cos(turn),0,std::sin(turn)}; Limb l; l.a=from; l.d=V{from.x+d.x*reach,top,from.z+d.z*reach}; l.L=len(l.d-l.a)*1.08; l.b=from+way*(l.L*.20); l.c=mix(from,l.d,.52)+V{0,(top-from.y)*.50,0}; l.side={-d.z,0,d.x}; l.r=r; l.wave=dice.in(0,6); return l;
    }
    void lay() {
        fork=H*.27; limbs.clear(); drops.clear(); dice=Dice(g.seed^0x4e57); const double y0=fork*.50, a0=dice.in(-.25,.25); const V start=axis(y0), way=unit(axis(fork)-axis(y0)), s=V{std::cos(a0),0,std::sin(a0)}; const double D=g.deep;
        limbs.push_back(limb(start+s*(R*.10),unit(way+s*.35),a0,D*1.02,H*.50,R*.80)); limbs.push_back(limb(start-s*(R*.14),unit(way-s*.95),a0+kPi+.35,D*.98,H*.58,R*.76));
        const auto off=[&](int from, double t, double turn, double reach, double top, double k) { const Limb p=limbs[std::size_t(from)]; const V d{std::cos(turn),0,std::sin(turn)}; limbs.push_back(limb(on(p,t),unit(along(p,t)*.8+d*.35+up*.25),turn,reach,top,girth(p,t)*k)); };
        off(0,.22,a0+1.25,D*.88,H*.60,.82); off(1,.24,a0+kPi+1.45,D*.90,H*.52,.82); off(0,.30,a0-.80,D*.66,H*.70,.74); off(1,.32,a0+kPi-.85,D*.74,H*.68,.74); off(2,.24,a0+2.15,D*.46,H*.80,.72); knot();
        // Where a drop hangs free: far from the trunk, the limbs and the other drops.
        for (int go=0;go<4000 && int(drops.size())<g.legs;++go) {
            const std::size_t k=go<2000 ? drops.size()%6 : dice.pick(int(limbs.size())); const Limb& l=limbs[k]; const double t=dice.in(.34,.86); Drop q; const V p=on(l,t); q.limb=girth(l,t); q.r=dice.in(.98,1.32); q.h=q.r*dice.in(3.2,3.6); q.hold=p-up*q.limb*.9; q.neck=q.hold-up*dice.in(.7,go<1200 ? 3.6 : 5.5)+V{dice.in(-.1,.1),0,dice.in(-.1,.1)}; q.foot=q.neck-up*q.h; if (q.foot.y<2.3) continue;
            const V c=q.foot+up*(q.h*.36); bool free=std::hypot(c.x-axis(std::min(c.y,fork)).x,c.z-axis(std::min(c.y,fork)).z)>R+q.r+1.1; for (const auto& o:drops) { const V e=o.foot+up*(o.h*.36); if (std::hypot(e.x-c.x,e.z-c.z)<q.r+o.r+1.9) free=false; }
            for (std::size_t i=0;free && i<limbs.size();++i) for (double w=0;w<1;w+=.03) for (double h:{0.,.36,.7}) if (len(on(limbs[i],w)-(q.foot+up*(q.h*h)))<girth(limbs[i],w)+q.r*(h>.5 ? .7 : 1.1)+.35 && !(i==k && std::fabs(w-t)<.08 && h>.5)) free=false;
            if (free) drops.push_back(q); }
        std::sort(drops.begin(),drops.end(),[](const Drop& a, const Drop& b) { return std::atan2(a.foot.z,a.foot.x)<std::atan2(b.foot.z,b.foot.x); });
        // The mouth looks past the next drop, outwards.
        for (std::size_t i=0;i<drops.size();++i) { auto& q=drops[i]; const V m=axis(fork); q.a=std::atan2(q.foot.z-m.z,q.foot.x-m.x)+dice.in(-.5,.5); }
    }
    /// Bark round a limb: whole pictures one after another, so that no furrow is cut.
    void bark(const std::function<V(double,double,double)>& f, double round, double L, int rows, int cols, const std::function<int(double)>& hold) {
        const int strips=std::max(1,int(std::lround(round/3.0))), n=std::max(1,int(std::lround(L/4.2))); const double cut=copy<2 ? arbor::kFurrow*1.1 : 0;
        for (int k=0;k<n;++k) for (int i=0;i<strips;++i) { const Skin2 plain=[&](double u, double v) { return f(2*kPi*(i+1-v)/strips,(k+u)/n,0); };
            const Skin2 rough=[&](double u, double v) { return f(2*kPi*(i+1-v)/strips,(k+u)/n,cut*(1-.6*(k+u)/n)*(arbor::furrows(float(u),float(v),std::uint32_t(g.seed))-.62)); };
            sheet(Bark,0,rows,cols,cut>0 ? rough : plain,{},{1,1,1},[&](double u) { return hold((k+u)/n); },&plain); }
    }
    void wood() {
        const double y0=-1.8, y1=fork*.60;
        // The bole: strips laid by the way round the fins below, evenly above.
        constexpr int N=360; std::vector<double> way(N+1,0.); for (int i=0;i<N;++i) way[std::size_t(i+1)]=way[std::size_t(i)]+len(bole(2*kPi*(i+1)/N,.5)-bole(2*kPi*i/N,.5));
        const auto angle=[&](double part, double y) { const double want=part*way.back(); const int i=std::clamp(int(std::upper_bound(way.begin(),way.end(),want)-way.begin())-1,0,N-1); return 2*kPi*mix((i+(want-way[std::size_t(i)])/std::max(way[std::size_t(i+1)]-way[std::size_t(i)],1e-9))/N,part,smooth(.5,H*.18,y)); };
        const int floors=std::max(1,int(std::lround((y1-y0)/4.2))), strips=std::clamp(int(std::lround(way.back()/3.6)),4,9); for (int k=0;k<floors;++k) for (int i=0;i<strips;++i) { const double a=mix(y0,y1,double(k)/floors), b=mix(y0,y1,double(k+1)/floors);
            const Skin2 plain=[&](double u, double v) { const double y=mix(a,b,u); return bole(angle((i+1-v)/strips,y),y); }; const Skin2 rough=[&](double u, double v) { const double y=mix(a,b,u); return bole(angle((i+1-v)/strips,y),y,arbor::kFurrow*1.1*(arbor::furrows(float(u),float(v),std::uint32_t(g.seed))-.62)); };
            sheet(Bark,0,fewer(26,4),fewer(30,3),copy<2 ? rough : plain,{},{1,1,1},{},&plain);
            for (auto& p:all.back().points) { const double y=p.p.y, r=std::atan2(p.p.z-axis(y).z,p.p.x-axis(y).x), foot=smooth(4.2,.2,y+std::sin(r*7)*.9), top=smooth(.1,.9,p.n.y), wet=.5+.5*std::sin(r*2+1+y*.2), moss=std::clamp(.62*foot+.35*smooth(.4,.95,wet)+.4*top,0.,1.), in=smooth(.0,1.,fin(r,y)); const V t=mix(V{1,1,1},V{.66,.88,.40},moss)*((1-.45*smooth(.9,-.2,y))*(1-.22*smooth(2.4,0,y)*(1-in))); p.tint={p.tint.x*t.x,p.tint.y*t.y,p.tint.z*t.z}; } }
        for (std::size_t i=0;i<limbs.size();++i) { const Limb& l=limbs[i]; const int bone=2+int(i)%4; const std::size_t from=all.size();
            bark([&](double a, double t, double off) { const V d=along(l,t), s=unit(cross(up,d)+V{1e-6,0,0}), q=cross(d,s); const double r=girth(l,t)*(1+.07*std::sin(a*3+t*7+l.wave)+.035*std::sin(a*5-t*11))+off; const V c=on(l,t), w=s*std::cos(a)+q*std::sin(a); const double bare=r-off, near=girth(l,t), out=reach(c,w,bare,bare+near*1.1); return c+w*((mix(bare*.55,out,smooth(.0,.035,t))+off)); },2*kPi*l.r,l.L,fewer(16,3),fewer(l.r>.5 ? 18 : 14,4),[=](double t) { return t<.75 ? 1 : bone; });
            for (std::size_t k=from;k<all.size();++k) for (auto& p:all[k].points) { const double moss=smooth(.15,.95,p.n.y)*(.45+.35*std::sin(p.p.x*1.3+p.p.z*.9)), low=.86+.14*p.n.y; const V t=mix(V{1,1,1},V{.66,.90,.40},std::max(0.,moss))*low; p.tint={p.tint.x*t.x,p.tint.y*t.y,p.tint.z*t.z}; }
            if (copy<2) for (int k=0;k<9;++k) { const double t=dice.in(.05,.7); const V d=along(l,t), s=unit(cross(up,d)); fern(on(l,t)+up*(girth(l,t)*.93),unit(up+s*dice.in(-.6,.6)),dice.in(.35,.7)); } }
        if (copy<2) for (int i=0;i<16;++i) { const double y=std::pow(dice.in(.0,1.),1.4)*fork*.95, a=dice.in(0,2*kPi); fern(bole(a,y,-.03),V{std::cos(a),.2,std::sin(a)},dice.in(.35,.75)); }
        else for (int i=0;i<25;++i) for (int k=0;k<2;++k) dice.next();
    }
    /// A leaf of the crown, with both its faces: a narrow foot, widest at a third, a hanging point.
    void blade(const V& root, V out, double L, double w, int kind, int bone, double sag, double twist, const V& tint) {
        out=unit(out); const V side=unit(cross(out,up)+V{1e-6,0,0}); static constexpr double at[]{0,.30,.66,1}, broad[]{.22,.97,.80,.03}; const int rows=copy>1 ? 3 : 4; const auto way=[&](double q) { return root+out*(L*(.62*q-.22*q*q))-up*(L*sag*.80*q*q); };
        for (int face:{1,-1}) { const int cols=copy || face<0 ? 1 : 2; Sheet s=blank(Leaf,kind,rows,cols); for (int i=0;i<rows;++i) { const int k=rows==4 ? i : i==2 ? 3 : i; const double q=at[k]; const V p=way(q), d=unit(way(std::min(1.,q+.02))-way(std::max(0.,q-.02))), a=unit(side*std::cos(twist*q)+cross(d,side)*std::sin(twist*q)), n=unit(cross(a,d));
                for (int j=0;j<s.cols;++j) { Point& o=s.points[std::size_t(i*s.cols+j)]; const double x=(2.*j/cols-1)*face; o.p=p-a*(x*w*broad[k])-n*(w*.32*broad[k]*x*x)-n*(face<0 ? .004 : 0.); o.n=unit(n-a*(.45*x))*face; o.u=float(q); o.v=float(.5+.5*x); o.joint[0]=std::uint8_t(bone); o.weight[0]=1; } }
            put(std::move(s),tint*(face>0 ? 1 : .92)); }
    }
    /// Boughs, twigs and leaves: a low broad dome, so that the drops hang in its shade.
    void leaves() {
        const int few=copy==0 ? 1 : copy==1 ? 2 : copy==2 ? 4 : 9; int count=0;
        for (std::size_t i=0;i<limbs.size();++i) { const Limb& l=limbs[i]; const int bone=2+int(i)%4, boughs=i<4 ? 10 : 8; for (int b=0;b<boughs;++b) { const double t=.26+.73*b/(boughs-1); const V d=along(l,t), s=unit(cross(up,d))*(b%2 ? 1. : -1.), root=on(l,t); const double L=g.deep*mix(.46,.28,t)*dice.in(.85,1.15), rise=dice.in(.25,.75+.7*t), r0=std::min(girth(l,t)*.62,.17); const V o=unit(d*dice.in(.3,.9)+s*dice.in(.5,1.)+up*rise);
            const auto way=[=](double p) { return root+o*(L*p)+up*(L*(.10*std::sin(kPi*p)-.20*p*p)); }; const auto hold=[=](double p) { return p<.08 ? 1 : bone; };
            tube(Bark,0,way,[=](double p) { return r0*(1-p*.8)+.012; },L,fewer(10,3),fewer(8,3),V{.9,.9,.85},hold);
            const int twigs=9; for (int k=0;k<twigs;++k) { const double q=.18+.82*k/(twigs-1), l2=L*.42*dice.in(.8,1.25); const V from=way(q), z=unit(cross(up,o))*(k%2 ? 1. : -1.), w=unit(o*.6+z*dice.in(.4,1.)+up*dice.in(-.05,.55)); const auto twig=[=](double p) { return from+w*(l2*p)-up*(l2*.22*p*p); };
                if (copy<3) tube(Bark,1,twig,[=](double p) { return .030*(1-p*.75); },l2,fewer(4,2),fewer(5,3),V{.55,.50,.45},[=](double) { return bone; });
                const int many=12; for (int j=0;j<many;++j) { const double p=.12+.88*(j+dice.in(0,1))/many, turn=dice.in(0,2*kPi), long_=g.shag*dice.in(.7,1.2), wide=g.shag*dice.in(.14,.20); const V out=unit(w*.6+z*std::cos(turn)+up*(.25+.5*std::sin(turn))+o*(.6*std::sin(turn*1.7))); const int kind=dice.luck(.14) ? 1 : 0; const double sag=dice.in(.25,.85), twist=dice.in(-.5,.5), tone=dice.in(.80,1.14); if ((count++)%few) continue;
                    const double inside=.62+.38*smooth(.1,.8,q*.6+p*.5); blade(twig(std::min(p,1.)),out,long_*(few>1 ? std::pow(few,.22) : 1),wide*(few>1 ? std::pow(few,.62) : 1),kind,bone,sag,twist,V{1,1,1}*std::min(1.05,tone*inside)); } } } }
    }

    // ---- The drops ----
    static double belly(double q) { if (q<.36) return std::sqrt(std::max(0.,1-std::pow((.36-q)/.36,2.3))); const double s=(q-.36)/.64; return std::pow(.5+.5*std::cos(kPi*std::min(1.,s)),1.05)*.93+.07; }
    V wall(const Drop& q, double b, double y, double off=0) const { const double w=q.r*(belly(y)*(1+.030*std::sin(b*3+q.a*5)+.018*std::sin(b*7+y*14)))+off; const double lean=.10*q.r*std::sin(kPi*std::clamp(y,0.,1.)); return mix(q.foot,q.neck,y)+V{std::cos(b)*w+std::cos(q.a)*lean,0,std::sin(b)*w+std::sin(q.a)*lean}; }
    void cord(const V& a, const V& b, double sag, double r, int rows, int cols=5, const V& tint={1,1,1}) { tube(Rope,0,[=](double t) { return mix(a,b,t)-up*(sag*4*t*(1-t)); },[=](double) { return r; },len(b-a)+sag,rows,cols,tint); }
    void shade(std::size_t from, const std::function<double(const V&)>& f) { for (std::size_t k=from;k<all.size();++k) for (auto& p:all[k].points) p.tint=p.tint*f(p.p); }
    void drop(const Drop& q, int kind) {
        const std::size_t first=all.size(); static constexpr V tones[]{{1.12,1.02,.80},{.86,1.0,.56},{.96,.80,.64},{1.06,1.12,.74}}; const V tone=tones[kind%4]; const bool near=copy<2; const double m=.46, mouth=.385, A=.80/q.r, y0=.185, y1=.60; const V o{std::cos(q.a),0,std::sin(q.a)}, s{-o.z,0,o.x};
        const double tiers[]{0,y0,y1,.80,1.}; const int floors=4;
        const auto cell=[&](double b0, double b1, double a, double b, int rows, int cols, const V& t, int floor) { const double mid=q.r*belly((a+b)*.5), v=std::min(1.,(b1-b0)*mid/1.6), high=std::min(1.,(b-a)*q.h/1.6), at=dice.in(0,1-v);
            sheet(Weave,0,rows,cols,[&,b0,b1,a,b](double u, double v2) { const double y=mix(a,b,u), lip=floor>0 ? .055*std::exp(-u*6)+.012 : 0; return wall(q,mix(b1,b0,v2),y,lip); },{0,high,at,at+v},t);
            for (auto& p:all.back().points) { const double y=(p.p.y-q.foot.y)/q.h; p.tint=p.tint*(near ? 1-.38*smooth(.10,.0,(b-y)*q.h*.6)*(floor<floors-1) : 1)*mix(.80,1.,smooth(0,.45,y)); } };
        for (int f=0;f<floors;++f) { const bool open=f==1 && near; const double b0=q.a+A, span=2*kPi-(f==1 ? 2*A : 0); const int parts=near ? (f==1 ? 4 : f==3 ? 3 : 5) : f==1 ? 3 : 3; for (int i=0;i<parts;++i) cell(b0+span*i/parts,b0+span*(i+1)/parts,tiers[f],tiers[f+1],copy==0 ? 9 : copy==1 ? 6 : f==1 ? 4 : 3,copy==0 ? 9 : copy==1 ? 5 : 3,tone*dice.in(.86,1.08),f);
            if (f==1 && !open) cell(q.a-A,q.a+A,y0,y1,3,3,tone,f);
            // Round the mouth the wall is laid from the rim to the sides of its field, so that the mouth is a true hole.
            if (open) for (int c=0;c<4;++c) { const auto rim=[&](double w) { return std::pair{q.a+m*std::cos(w)/q.r,mouth+m*std::sin(w)/q.h}; }; const auto side=[&](double w) { const double x=std::cos(w), y=std::sin(w), k=1/std::max(std::fabs(x),std::fabs(y)); return std::pair{q.a+A*x*k,y>0 ? mix(mouth,y1,y*k) : mix(mouth,y0,-y*k)}; };
                const double w0=kPi/4+c*kPi/2; const auto at=[&](double u, double v) { const double w=w0+kPi/2*v; const auto a=rim(w), b=side(w); return std::pair{mix(a.first,b.first,u),mix(a.second,b.second,u)}; };
                sheet(Weave,0,copy ? 4 : 6,copy ? 7 : 12,[&](double u, double v) { const auto p=at(u,v); const double e=(p.second-y0)/(y1-y0); return wall(q,p.first,p.second,.055*std::exp(-e*6)+.012); },{},tone);
                auto& z=all.back(); for (int i=0;i<z.rows;++i) for (int j=0;j<z.cols;++j) { auto& p=z.points[std::size_t(i*z.cols+j)]; const auto e=at(double(i)/(z.rows-1),double(j)/(z.cols-1)); p.u=float(std::clamp((e.second-y0)*q.h/1.75,0.,1.)); p.v=float(std::clamp(.5-(e.first-q.a)*q.r/1.65,0.,1.)); p.tint=p.tint*(1-.30*std::exp(-double(i)/(z.rows-1)*5)); } } }
        // Loose ends of grass over the seams and at the foot.
        if (near) { const int n=copy ? 40 : 110; for (int f=1;f<floors;++f) { const V c=mix(q.foot,q.neck,tiers[f]); const V l=o*(.10*q.r*std::sin(kPi*tiers[f])); tufts(c+l-up*c.y,c.y+.02,q.r*belly(tiers[f])+.09,1.6,int(n*belly(tiers[f])),tone*.92); }
            for (int k=0;k<(copy ? 8 : 26);++k) { const double b=dice.in(0,2*kPi), w=dice.in(.0,.30); const V p=q.foot+V{std::cos(b)*w,.05,std::sin(b)*w}; cord(p,p+V{std::cos(b)*w*.5,-dice.in(.25,.65),std::sin(b)*w*.5},0,.007,2,3,tone); } }
        // What holds it: a thick rope out of two strands, wound at the limb and at the neck, and a net of cords that carries the drop.
        const V high=q.hold+up*(q.limb*.5); const double Lr=len(high-q.neck); for (int k=0;k<(copy<3 ? 2 : 1);++k) tube(Rope,0,[=,this](double t) { const double w=t*Lr*5+k*kPi; return mix(q.neck-up*.1,high,t)+V{std::cos(w),0,std::sin(w)}*(copy<3 ? .035 : 0); },[=,this](double) { return copy<3 ? .048 : .07; },Lr,near ? std::max(10,int(Lr*(copy ? 5 : 11))) : 3,near ? 7 : 4,V{1,.96,.9});
        if (near) { const V c=q.hold+up*(q.limb*.9); V best{1,0,0}; double d=1e9; for (const auto& l:limbs) for (double t=0;t<1;t+=.01) if (len(on(l,t)-c)<d) { d=len(on(l,t)-c); best=along(l,t); } const V x=unit(cross(up,best)), y=cross(best,x); for (int k=-2;k<=2;++k) tube(Rope,0,[=](double t) { const double w=2*kPi*t; return c+best*(k*.095+.03*std::sin(w))+(x*std::cos(w)+y*std::sin(w))*(q.limb*1.12+.035); },[](double) { return .046; },2*kPi*q.limb,copy ? 10 : 20,copy ? 4 : 6);
            tube(Rope,1,[=](double t) { return q.neck+up*(.30*(t-.75)); },[=](double t) { return q.r*.075+.045+.02*std::sin(kPi*t); },.35,5,copy ? 7 : 12);
            const int ropes=8; for (int k=0;k<ropes;++k) for (int turn:{-1,1}) { const double b0=q.a+2*kPi*(k+.5)/ropes; tube(Rope,0,[=,this](double t) { const double y=mix(.985,.02,t); const double b=b0+turn*(kPi/ropes)*2.*t; const double dx=std::remainder(b-q.a,2*kPi)*q.r, dy=(y-mouth)*q.h, e=std::exp(-(dx*dx+dy*dy)/(m*m*1.2)); return wall(q,b+(dx>0 ? 1 : -1)*e*.42*m/q.r*1.6,y,.052); },[](double) { return .0165; },q.h*1.2,copy ? 10 : 18,copy ? 3 : 4,V{1,.92,.78}); } }
        if (copy==3) { shade(first,[&](const V&) { return .9; }); return; }
        const V c=wall(q,q.a,mouth); const auto ring=[=](double w, double k, double z) { return c+(s*std::cos(w)+up*std::sin(w))*k+o*(z-(k*k*std::cos(w)*std::cos(w))/(2*q.r)); };
        if (!near) { sheet(Hide,0,3,8,[=](double u, double v) { return ring(-2*kPi*v,m*(1-u)+.001,.05); },{},{.06,.05,.04}); }
        else {
            // The rim: a short sleeve and a thick wound ring; behind it the room: its wall, straw on the floor and a light.
            sheet(Weave,0,3,copy ? 10 : 22,[=](double u, double v) { return ring(-2*kPi*v,mix(m*1.30,m*1.06,u),mix(.0,.20,u)); },{0,.2,0,1},tone*.85); sheet(Weave,0,3,copy ? 10 : 22,[=](double u, double v) { return ring(-2*kPi*v,mix(m*1.0,m*.98,u),mix(.20,-.12,u)); },{0,.2,0,1},tone*.5);
            for (int k=0;k<3;++k) tube(Rope,k==1 ? 0 : 1,[=](double t) { return ring(2*kPi*t,m*(k==1 ? 1.14 : 1.03)+(k==2 ? .11 : 0),k==1 ? .235 : k==0 ? .20 : .12); },[=](double) { return k==1 ? .032 : .062; },2*kPi*m,copy ? 14 : 30,copy ? 5 : 8,k==1 ? V{.8,.7,.55} : tone);
            for (int k=0;k<4;++k) { const double b0=q.a+A+2*kPi*k/4; sheet(Weave,0,copy ? 4 : 7,copy ? 4 : 7,[=,this](double u, double v) { return wall(q,mix(b0,b0+kPi/2,v),mix(.10,.97,u),-.05-.04*(1-u)); },{0,1,0,1},V{.42,.32,.20}); }
            sheet(Thatch,0,3,12,[=,this](double u, double v) { const V p=wall(q,q.a-2*kPi*v,.19,-.08), m0=mix(q.foot,q.neck,.19); return mix(p,m0,u)+up*(.02*std::sin(v*31)); },{.2,.9,0,1},V{.55,.45,.32}); lantern(wall(q,q.a+2.9,.58,-.55)); lantern(wall(q,q.a-2.3,.50,-.40));
            // A hide drawn to one side of the mouth.
            sheet(Hide,0,copy ? 4 : 9,copy ? 5 : 12,[=](double u, double v) { const double x=mix(mix(-.25,-.66,std::sin(kPi*u)),-.99,v)*m, top=std::sqrt(std::max(0.,m*m-x*x)), y=mix(-top*.9,top,u); return c+s*x+up*y+o*(.07+.026*std::sin(v*17)*(1.1-.8*u)-x*x/(2*q.r)); },{0,1,0,.6},V{.80,.70,.62});
            // The sill: half a basket on two cords.
            const double wide=.74, out=.62, drop_=m+.05; const auto tray=[=](double u, double v) { const double w=kPi*v, k=1-u; return c-up*(drop_+.10*std::sin(kPi*.5*k)-.25*std::pow(k,4.))+s*(std::cos(w)*wide*mix(.25,1.,k))+o*(std::sin(w)*out*k-.10+.02); };
            sheet(Weave,0,copy ? 4 : 7,copy ? 8 : 16,[=](double u, double v) { return tray(u,v); },{.1,.6,.05,.95},tone*.95); if (dot(all.back().points[std::size_t(all.back().cols*2+all.back().cols/2)].n,up)<0) { auto& z=all.back(); for (int i=0;i<z.rows;++i) std::reverse(z.points.begin()+i*z.cols,z.points.begin()+(i+1)*z.cols); for (auto& p:z.points) p.n=p.n*-1; }
            Sheet under=all.back(); for (int i=0;i<under.rows;++i) std::reverse(under.points.begin()+i*under.cols,under.points.begin()+(i+1)*under.cols); for (auto& p:under.points) { p.n=p.n*-1; p.p=p.p+p.n*.025; p.tint=p.tint*.62; } all.push_back(std::move(under));
            tube(Rope,1,[=](double t) { return tray(0,t); },[](double) { return .042; },1.9,copy ? 10 : 22,copy ? 5 : 7,tone*.9); for (double v:{.16,.84}) cord(tray(0,v),wall(q,q.a+(v<.5 ? 1 : -1)*.62,.78,.05),0,.017,4,copy ? 3 : 5);
            // An awning of leaves on a bent rod.
            const V rod=wall(q,q.a,.64,.03); pole(rod-s*.62-up*.05,rod+s*.62-up*.05,.028,.024,6,.03); const int blades=7; for (int k=0;k<blades;++k) { const double e=(k-(blades-1)*.5)/((blades-1)*.5); leaf(rod+s*(e*.55)+up*(.03-.05*e*e),unit(o+s*(e*.55)+up*.12),dice.in(1.15,1.45),.19,k%3==1 ? 1 : 0,1,1,dice.in(.32,.46),dice.in(-.15,.15),V{.95,1.0,.80}*dice.in(.95,1.25)); }
            for (int k=0;k<7;++k) { const double b=2*kPi*k/7+kind; const V d{std::cos(b),0,std::sin(b)}; leaf(q.neck-up*.12+d*.10,unit(d+up*.35),dice.in(.7,1.05),.13,0,1,1,dice.in(.9,1.3),dice.in(-.2,.2),V{.85,.92,.70}*dice.in(.85,1.1)); }
            lantern(wall(q,q.a-A*1.02,.66,.24)); }
        // Round windows of thin horn, each in a wound ring.
        const std::array<std::array<double,3>,4> eyes{{{1.32,.47,.20},{-1.40,.40,.22},{2.55,.52,.17},{-2.62,.36,.20}}}; for (const auto& e:eyes) { const double b=q.a+e[0], y=e[1], r=e[2]; const V n=unit(V{std::cos(b),0,std::sin(b)}); (void)n; const auto at=[=,this](double w, double k, double off) { return wall(q,b+k*std::cos(w)/q.r,y+k*std::sin(w)/q.h,off); };
            sheet(Lamp,0,near ? 4 : 2,near ? 14 : 7,[=](double u, double v) { return at(2*kPi*v,r*(1-u)+.001,.062); },{}); auto& z=all.back(); for (int i=0;i<z.rows;++i) for (int j=0;j<z.cols;++j) { auto& p=z.points[std::size_t(i*z.cols+j)]; const double w=2*kPi*j/(z.cols-1), k=.46*(1-double(i)/(z.rows-1)); p.u=float(.5+k*std::sin(w)); p.v=float(.5+k*std::cos(w)); p.n=unit(V{std::cos(b),0,std::sin(b)}); } if (dot(cross(z.points[std::size_t(z.cols)].p-z.points[0].p,z.points[1].p-z.points[0].p),z.points[0].n)>0) for (int i=0;i<z.rows;++i) std::reverse(z.points.begin()+i*z.cols,z.points.begin()+(i+1)*z.cols);
            if (near) { tube(Rope,1,[=](double t) { return at(2*kPi*t,r*1.08,.065); },[](double) { return .038; },2*kPi*r,copy ? 9 : 18,copy ? 4 : 7,tone*.9); if (copy==0) for (double w:{.2,.2+kPi/2}) pole(at(w,r,.085),at(w+kPi,r,.085),.011,.010,5,0,false); } }
        // Shade under the awning, in the room and under the leaves.
        shade(first,[&](const V&) { return .95; });
    }
    /// A small drop without a mouth, for stores.
    void pantry(const V& hold, double rope, double r) {
        Drop q; q.r=r; q.h=r*3.1; q.hold=hold; q.neck=hold-up*rope; q.foot=q.neck-up*q.h; q.a=dice.in(0,6.28); q.limb=.1; const V tone=V{1,.92,.78}*dice.in(.8,1.05);
        for (int i=0;i<3;++i) sheet(Weave,0,copy ? 5 : 12,copy ? 4 : 7,[&](double u, double v) { return wall(q,2*kPi*(i+1-v)/3,u); },{0,std::min(1.,q.h/1.6),0,std::min(1.,2.1*r/1.6)},tone); cord(q.neck-up*.05,hold+up*.1,0,.026,copy ? 2 : 5); if (copy<2) { tube(Rope,1,[=](double t) { return q.neck+up*(.14*(t-.7)); },[=](double) { return r*.08+.035; },.15,3,8); for (int k=0;k<4;++k) { const double b=q.a+k*kPi/2; tube(Rope,0,[=,this](double t) { return wall(q,b+t*1.2,mix(.97,.03,t),.012); },[](double) { return .010; },q.h,copy ? 7 : 14,4); } tufts(q.foot-up*q.foot.y,q.foot.y+q.h*.10,r*.62,1.7,copy ? 8 : 22,tone); }
    }
    /// A net that sags from one sill to another, with a cord for the hands on both sides.
    void net(const V& a, const V& b) {
        const V d=b-a; const double L=std::hypot(d.x,d.z), sag=L*.13; const V s=unit(V{-d.z,0,d.x}); const auto at=[=](double t, double x) { const double w=mix(.42,.34,std::sin(kPi*t)); return mix(a,b,t)-up*(sag*4*t*(1-t)+.16*(1-x*x)*std::min(1.,8*t*(1-t)))+s*(x*w); };
        const auto run=[&](const Way& w, double r, double l, int rows, int cols) { tube(Rope,0,w,[=](double) { return r; },l,rows,cols,V{.95,.9,.8}); };
        for (int e:{-1,1}) run([=](double t) { return at(t,e); },.030,L*1.1,fewer(int(L*4),5),copy ? 3 : 6); if (copy>1) { quad(Weave,0,mix(a,b,.5)-up*sag*.9,d*.3,up,.25,{0,1,0,.4},V{.5,.48,.4}); return; }
        const int n=int(L/(copy ? .5 : .26)); for (int k=-3;k<n;++k) for (int turn:{-1,1}) run([=](double u) { const double t=std::clamp((k+u*3.)/n,0.,1.); return at(t,turn*(2*u-1)); },.0125,1.1,copy ? 3 : 5,copy ? 3 : 4);
        for (int e:{-1,1}) { const auto hand=[=](double t) { return at(t,e*1.25)+up*(.70*smooth(0,.22,std::min(t,1-t))); }; run(hand,.021,L*1.1,fewer(int(L*3),5),copy ? 3 : 5); const int posts=std::max(3,int(L/.55)); for (int i=1;i<posts;++i) { const double t=double(i)/posts; run([=](double u) { return mix(at(t,e),hand(t),u); },.011,.6,2,3); } }
    }
    void rungs(const V& top, const V& foot, const V& side) {
        const double L=len(top-foot); const auto at=[=](double t, double e) { return mix(top,foot,t)+side*(e*.22)+cross(up,side)*(.10*std::sin(t*6))*t+V{0,0,0}; }; for (int e:{-1,1}) tube(Rope,0,[=](double t) { return at(t,e); },[](double) { return .021; },L,fewer(int(L*3),4),copy ? 3 : 5);
        const int n=int(L/(copy<2 ? .30 : .75)); for (int i=0;i<n;++i) { const double t=(i+.6)/n; pole(at(t,-1.25),at(t,1.25)+up*dice.in(-.02,.02),.021,.019,copy ? 4 : 6,.012,copy==0); for (int e:{-1,1}) lash(at(t,e),side,.031,.055); }
    }
    void village() {
        const std::size_t first=all.size(); const std::size_t n=drops.size(); const auto sill=[&](const Drop& q, const V& to) { const V o{std::cos(q.a),0,std::sin(q.a)}, s{-o.z,0,o.x}, c=wall(q,q.a,.385); const double e=dot(to-c,s)>0 ? 1 : -1; return c-up*.47+o*.36+s*(e*.62); };
        for (std::size_t i=0;i<n;++i) { dice=Dice(g.seed^(0xd40full+i*977)); const std::size_t from=all.size(); drop(drops[i],int(i)); for (std::size_t k=from;k<all.size();++k) for (auto& p:all[k].points) p.joint[0]=std::uint8_t(6+i); }
        dice=Dice(g.seed^0x9e7); if (copy<3) {
            struct Way2 { double L; std::size_t i, j; }; std::vector<Way2> ways; for (std::size_t i=0;i<n;++i) for (std::size_t j=i+1;j<n;++j) { const Drop &p=drops[i], &q=drops[j]; const V a=sill(p,q.foot), b=sill(q,p.foot); const double L=std::hypot(b.x-a.x,b.z-a.z); bool free=L<11 && L>1.9 && std::fabs(b.y-a.y)<L*.60; const V d=unit(V{b.x-a.x,0,b.z-a.z});
                if (dot(d,V{std::cos(p.a),0,std::sin(p.a)})<-.80 || dot(d,V{std::cos(q.a),0,std::sin(q.a)})>.80) free=false;
                for (double t=.08;free && t<.93;t+=.03) { const V m=mix(a,b,t)-up*(L*.13*4*t*(1-t)); const V x=axis(std::clamp(m.y,0.,fork)); if (m.y<fork*1.2 && std::hypot(m.x-x.x,m.z-x.z)<R+.6) free=false; for (const auto& o:drops) { const bool ends=(&o==&p && t<.3) || (&o==&q && t>.7); const double y=(m.y-o.foot.y)/o.h; if (y>-.1 && y<1.1 && std::hypot(m.x-o.foot.x,m.z-o.foot.z)<o.r*belly(std::clamp(y,.02,1.))+(ends ? -.12 : .4)) free=false; } for (const auto& l:limbs) for (double w=0;w<1;w+=.04) if (len(on(l,w)-m)<girth(l,w)+.55) free=false; }
                if (free) ways.push_back({L,i,j}); }
            std::sort(ways.begin(),ways.end(),[](const Way2& a, const Way2& b) { return a.L<b.L; }); std::vector<int> used(n,0); int spun=0; for (const auto& w:ways) if (spun<4 && used[w.i]<2 && used[w.j]<2) { ++used[w.i]; ++used[w.j]; ++spun; net(sill(drops[w.i],drops[w.j].foot),sill(drops[w.j],drops[w.i].foot)); }
            // Ladders: from the lowest sills to the ground, from the highest to the limb above.
            std::vector<std::size_t> by(n); for (std::size_t i=0;i<n;++i) by[i]=i; std::sort(by.begin(),by.end(),[&](std::size_t a, std::size_t b) { return drops[a].foot.y<drops[b].foot.y; });
            for (std::size_t i=0;i<n;++i) { const Drop& q=drops[by[i]]; const V o{std::cos(q.a),0,std::sin(q.a)}, s{-o.z,0,o.x}, c=wall(q,q.a,.385); if (i<3) { const V top=c-up*.42+o*.56; rungs(top,V{top.x+o.x*.25,-.05,top.z+o.z*.25},s); } else if (i+3>=n) { const V side=wall(q,q.a+1.9,.5,.30); const V d{std::cos(q.a+1.9),0,std::sin(q.a+1.9)}; rungs(q.hold+d*(q.limb*.8),side-up*.8,V{-d.z,0,d.x}); } }
            for (int i=0;i<7;++i) { const Limb& l=limbs[dice.pick(int(limbs.size()))]; const double t=dice.in(.40,.90), rope=dice.in(.5,1.8), r=dice.in(.26,.40); const V p=on(l,t)-up*girth(l,t)*.8; bool free=true; for (const auto& q:drops) if (std::hypot(p.x-q.foot.x,p.z-q.foot.z)<q.r+r+.5) free=false; if (free) pantry(p,rope,r); }
            if (copy<2) for (int i=0;i<14;++i) { const Limb& l=limbs[dice.pick(int(limbs.size()))]; const double t=dice.in(.25,.92), rope=dice.in(.3,2.2); const V p=on(l,t)-up*girth(l,t)*.8; bool free=true; for (const auto& q:drops) if (std::hypot(p.x-q.foot.x,p.z-q.foot.z)<q.r+.4) free=false; if (free) { cord(p+up*.1,p-up*rope,0,.009,2,4); lantern(p-up*rope); } }
        }
        for (std::size_t k=first;k<all.size();++k) for (auto& p:all[k].points) if (p.joint[0]<6) p.joint[0]=1;
    }
    void grow() { lay(); dice=Dice(g.seed^0x77e1); wood(); dice=Dice(g.seed^0xb0b5); leaves(); village(); }

    Body make(bool whole) {
        lay(); body.genome=g; body.bones.push_back({"root",-1,{0,0,0}}); body.bones.push_back({"trunk",0,axis(fork*.5)}); for (int i=0;i<4;++i) body.bones.push_back({i==0 ? "bough1" : i==1 ? "bough2" : i==2 ? "bough3" : "bough4",1,on(limbs[std::size_t(i)],.4)}); for (std::size_t i=0;i<drops.size();++i) body.bones.push_back({"drop"+std::to_string(i+1),1,drops[i].hold});      // a drop swings on its rope, by no more than the nets give
        for (copy=whole ? 0 : kCopies-1;copy<kCopies;++copy) { all.clear(); grow(); for (auto& q:all) for (auto& p:q.points) p.tint=mix(V{1,1,1},p.tint,.75); body.copies.push_back(std::move(all)); all={}; }
        V lo{1e9,1e9,1e9}, hi{-1e9,-1e9,-1e9}; for (const auto& s:body.copies[0]) for (const auto& p:s.points) { lo={std::min(lo.x,p.p.x),std::min(lo.y,p.p.y),std::min(lo.z,p.p.z)}; hi={std::max(hi.x,p.p.x),std::max(hi.y,p.p.y),std::max(hi.z,p.p.z)}; }
        Clip c; c.name="Idle"; c.seconds=9; c.turns.assign(body.bones.size(),std::vector<Q>(kKeys)); c.root.assign(kKeys,{}); for (int k=0;k<kKeys;++k) { const double t=2*kPi*k/kKeys; c.turns[1][std::size_t(k)]=about({0,0,1},.0035*std::sin(t)); for (int i=0;i<4;++i) c.turns[std::size_t(2+i)][std::size_t(k)]=about(unit(V{std::cos(i*1.6),0,std::sin(i*1.6)}),.011*std::sin(t*(1+i%2)+i*1.3)); for (std::size_t i=0;i<drops.size();++i) c.turns[6+i][std::size_t(k)]=about(unit(V{std::cos(i*2.4),0,std::sin(i*2.4)}),.010*std::sin(t*(2+int(i)%2)+double(i)*1.9)); } body.clips.push_back(c);
        body.length=hi.z-lo.z; body.wide=hi.x-lo.x; body.tall=hi.y; body.speed=1; body.size=H; body.eye=.1; return std::move(body);
    }
};
} // namespace nests
} // namespace aiverse::genesis::creature
