#pragma once
// What closes the ways and the holes for light of a house of one skin (src/Cast.h), and the lip round them. The model says where a gap is and of what stuff it is closed; how that is done follows from the stuff:
//   what bends     hangs in folds from the top of the gap; at a way in it is two flaps, drawn a little aside
//   what is clear  is stretched over the gap and swells a little, on ribs that grow in from the rim
//   what is stiff  is scales that turn in from the rim and lie over each other, open in the middle
// The outline is found in the skin itself, so nothing gapes whatever the wall does there. No renderer.
#include "AbodeKinds.h"
#include "../../src/Cast.h"
#include <vector>

namespace genesis::world::abode {

struct Gap {
    static constexpr int N=36; V mid, out, X, Y; double thick=.1, mean=.3, lies=0, sill=-1e9; bool door=false; std::uint8_t in=0, wall=0; std::array<double,N> r{}, rise{};      // mid: on the skin; X, Y: across and up; r: of the oval; rise: of the skin along its rim, over the plane through mid, lies: on the whole; sill: nothing hangs lower; in, wall: the stuffs (fabric::Kind + 1) that close it, 0: nothing does, and that it is in
    static double of(const std::array<double,N>& q, double a) { a=a/(2*kPi)*N; a-=N*std::floor(a/N); const int i=int(a)%N; return q[std::size_t(i)]+(q[std::size_t((i+1)%N)]-q[std::size_t(i)])*(a-std::floor(a)); }
    /// k: 0 the middle, 1 the rim; by: over the skin as it would go on there.
    V at(double a, double k, double by=0) const { const double q=of(r,a)*k, e=std::min(k*k,1.); return mid+X*(q*std::cos(a))+Y*(q*std::sin(a))+out*(by+lies*.4*(1-e)+of(rise,a)*e); }
    /// The same by metres across and up.
    V on(double x, double y, double by=0) const { const double a=std::atan2(y,x); return at(a,std::hypot(x,y)/of(r,a),by); }
};

namespace gaps {
/// How far a ray in the plane of a gap goes before it meets the skin, -1: it does not within `most`.
inline double meets(const std::vector<std::array<V,3>>& near, V from, V way, double most) {
    double best=-1; for (const auto& t:near) { const V e=t[1]-t[0], g=t[2]-t[0], p=cross(way,g); const double d=dot(e,p); if (std::fabs(d)<1e-12) continue; const V s=from-t[0]; const double u=dot(s,p)/d; if (u<0 || u>1) continue; const V q=cross(s,e); const double v=dot(way,q)/d; if (v<0 || u+v>1) continue; const double l=dot(g,q)/d; if (l>1e-4 && l<most && (best<0 || l<best)) best=l; } return best;
}
} // namespace gaps

/// The gaps of a skin: an oval across it wherever it looks, and how far the skin rises or falls along the rim of that.
inline std::vector<Gap> gapsOf(const mass::Cast& c) {
    std::vector<Gap> all; const auto p=[&](std::uint32_t i) { const auto& q=c.p[i]; return V{q[0],q[1],q[2]}; };
    for (const auto& w:c.ways) {
        const double half=.5*double(w.wide), high=w.high; if (!(high>.05) || !(half>.05)) continue; Gap g; g.door=!(w.what&1); g.in=std::uint8_t(w.what>>1); g.mid=V{w.mid[0],w.mid[1],w.mid[2]}; g.out=unit(V{w.way[0],w.way[1],w.way[2]}); if (std::fabs(g.out.z)>.98) continue; g.X=unit(cross(V{0,0,1},g.out)); g.Y=cross(g.out,g.X); g.mean=std::sqrt(half*high); const double reach=std::max(half,high);
        for (int i=0;i<Gap::N;++i) { const double a=2*kPi*i/Gap::N; g.r[std::size_t(i)]=1/std::hypot(std::cos(a)/half,std::sin(a)/high); }
        std::vector<std::array<V,3>> near; std::array<int,256> many{}; for (const auto& f:c.face) { const std::array<V,3> t{p(f.v[0]),p(f.v[1]),p(f.v[2])}; const V m=(t[0]+t[1]+t[2])*(1/3.)-g.mid; if (dot(m,m)>(reach+1.6)*(reach+1.6)) continue; near.push_back(t); ++many[f.stuff]; } if (near.empty()) continue; g.wall=std::uint8_t(std::max_element(many.begin(),many.end())-many.begin());
        const double over=.5+.6*reach; std::vector<double> deep; std::array<bool,Gap::N> sure{}; int met=0; for (int i=0;i<Gap::N;++i) { const double a=2*kPi*i/Gap::N, r=g.r[std::size_t(i)]+.05+.05*g.mean; const V at=g.mid+g.X*(r*std::cos(a))+g.Y*(r*std::sin(a))+g.out*over; const double d=gaps::meets(near,at,g.out*-1.,2*over); if (d<0) continue; sure[std::size_t(i)]=true; ++met; g.rise[std::size_t(i)]=over-d; const double e=gaps::meets(near,at-g.out*(d+.01),g.out*-1.,.9); if (e>0) deep.push_back(e); } if (met<Gap::N/3) continue;
        { const auto was=g.rise; for (int i=0;i<Gap::N;++i) if (!sure[std::size_t(i)]) { int k=1, l=1; while (!sure[std::size_t((i-k+Gap::N)%Gap::N)]) ++k; while (!sure[std::size_t((i+l)%Gap::N)]) ++l; g.rise[std::size_t(i)]=(was[std::size_t((i-k+Gap::N)%Gap::N)]*l+was[std::size_t((i+l)%Gap::N)]*k)/(k+l); } } { const auto was=g.rise; for (int i=0;i<Gap::N;++i) g.rise[std::size_t(i)]=.5*was[std::size_t(i)]+.25*(was[std::size_t((i+1)%Gap::N)]+was[std::size_t((i+Gap::N-1)%Gap::N)]); }
        std::sort(deep.begin(),deep.end()); g.thick=std::clamp(deep.empty() ? .1 : deep[deep.size()/2],.05,.4); for (double q:g.rise) g.lies+=q/Gap::N; g.sill=g.door ? std::max(0.,g.mid.z-high*g.Y.z) : -1e9; all.push_back(g);
    }
    return all;
}

/// How the edge of a gap is made, by how its wall holds together. Frame: laths bent round it; Blocks: wedges on their ends; Rounded: stroked smooth; Bound: rolled in and wound with cord; Healed: it grew over by itself.
enum class Edge : std::uint8_t { Frame, Blocks, Rounded, Bound, Healed };
inline Edge edgeOf(aiverse::genesis::fabric::Kind k) {
    using J=aiverse::genesis::fabric::Joint; using K=aiverse::genesis::fabric::Kind; if (k==K::Living || k==K::Grown || k==K::Lime || k==K::Bone) return Edge::Healed; if (k==K::Turf) return Edge::Blocks; const auto i=std::size_t(k); if (i>=aiverse::genesis::fabric::kPhysics.size()) return Edge::Healed;
    switch (aiverse::genesis::fabric::kPhysics[i].joined) { case J::Pegged: return Edge::Frame; case J::Laid: case J::Mortar: return Edge::Blocks; case J::Moulded: case J::Poured: case J::Cut: case J::Frozen: return Edge::Rounded; case J::Sewn: case J::Woven: case J::Tied: return Edge::Bound; default: return Edge::Healed; }
}
/// The load that went through the wall where the gap is now goes round it, so the edge holds as much matter as was cut out at its side. GIVEN(edge-share): a third of that, for a shell gives way there.
template <class Look> void edge(Mesh& m, const Gap& g, const Look& rim, double u, unsigned seed, bool far) {
    namespace fb=aiverse::genesis::fabric; const auto one=[&](unsigned k) { return chance(seed,k); }; const auto over=[&](V p) { p.z=std::max(p.z,g.sill-.03); return p; }; const Edge way=edgeOf(fb::Kind(std::max(int(g.wall)-1,0))); const auto away=[&](double a) { const V t=g.at(a+.06,1)-g.at(a-.06,1), n=cross(t,g.out), ray=g.X*std::cos(a)+g.Y*std::sin(a); return dot(n,n)<1e-12 ? ray : unit(dot(n,ray)<0 ? n*-1. : n); };      // square to the edge, not from the middle
    const double size=std::clamp(std::sqrt(.33*g.thick*g.mean),.035*u,.17*u), depth=.45*g.thick+.05, slack=.035;
    // Round the gap from a0 on by a share of it; p: how square its section is; wide, high: over the skin; b runs round the section, uv in metres along and across.
    const auto ring=[&](double a0, double span, int nu, int nv, double p, double wide, double high, double down, const std::function<double(double,double)>& swell, const std::function<std::array<double,2>(double,double,double,double)>& uv, Colour k, Stuff what) {
        const auto P=[&](double s, double t) { const double a=a0+span*s, b=2*kPi*t, c=std::cos(b), e=std::sin(b), q=swell(s,b); const auto sq=[&](double x) { return std::copysign(std::pow(std::fabs(x),2/p),x); }; const V ray=away(a); return over(g.at(a,1)+ray*((.5*wide*(1+sq(c)*q))-slack)+g.out*(.5*(high*q-down)+.5*(high*q+down)*sq(e))); };
        const auto base=std::uint32_t(m.points.size()); std::vector<double> along(std::size_t(nu)+1,0.), across(std::size_t(nv)+1,0.); for (int i=1;i<=nu;++i) { const V d=P(double(i)/nu,.25)-P(double(i-1)/nu,.25); along[std::size_t(i)]=along[std::size_t(i-1)]+std::sqrt(dot(d,d)); } for (int j=1;j<=nv;++j) { const V d=P(.5,double(j)/nv)-P(.5,double(j-1)/nv); across[std::size_t(j)]=across[std::size_t(j-1)]+std::sqrt(dot(d,d)); }
        for (int j=0;j<=nv;++j) for (int i=0;i<=nu;++i) { const double s=double(i)/nu, t=double(j)/nv, h=.5/nu, w=.35/nv; const V du=P(s+h,t)-P(s-h,t), dv=P(s,t+w)-P(s,t-w); V n=cross(dv,du); n=dot(n,n)>1e-20 ? unit(n) : g.out; const auto q=uv(along[std::size_t(i)],across[std::size_t(j)],s,t); m.point(P(s,t),n,k,as(what),q[0],q[1]); }
        const auto W=std::uint32_t(nu+1); for (int j=0;j<nv;++j) for (int i=0;i<nu;++i) { const std::uint32_t a=base+std::uint32_t(j)*W+std::uint32_t(i); m.face(a,a+W,a+W+1,a+1); } };
    const auto calm=[](double, double) { return 1.; }; const double round=[&] { double l=0; for (int i=0;i<Gap::N;++i) { const V d=g.at(2*kPi*(i+1)/Gap::N,1)-g.at(2*kPi*i/Gap::N,1); l+=std::sqrt(dot(d,d)); } return l; }();
    m.lit(1,.12,.45,.2); switch (way) {
        case Edge::Frame: {      // two or three laths, one over the other, each begun elsewhere
            const int laths=far ? 1 : 2; for (int i=0;i<laths;++i) ring(6.28*one(30+unsigned(i)),2*kPi,far ? 18 : 60,far ? 4 : 12,7,size*(i ? .80 : 1.35),size*(i ? .95 : .55),depth,[&](double s, double) { return 1+.035*std::sin(2*kPi*s*2+6*one(4)+i); },[](double l, double w, double, double) { return std::array<double,2>{w,l+.7}; },rim.k*(i ? .95 : 1.05),rim.s); break; }
        case Edge::Blocks: {      // no arch without wedges: they stand on the gap with their narrow ends
            const double each=std::clamp(1.1*size,.09,.24); const int n=far ? 1 : std::clamp(int(std::lround(round/each)),9,96); std::array<double,97> turn{}; { double l=0; int q=1; V last=g.at(0,1); for (int i=1;i<=384 && q<n && q<96;++i) { const V p=g.at(2*kPi*i/384,1), d=p-last; l+=std::sqrt(dot(d,d)); last=p; while (q<n && q<96 && l>=round*q/n) turn[std::size_t(q++)]=2*kPi*i/384; } while (q<=std::min(n,96)) turn[std::size_t(q++)]=2*kPi; }      // each as long as the next along the edge
            if (n==1) { ring(0,2*kPi,18,4,5,size*1.5,size*.35,depth,calm,[](double l, double w, double, double) { return std::array<double,2>{l,w}; },rim.k,rim.s); break; }
            for (int i=0;i<n;++i) { const double a=turn[std::size_t(i)], b=a+(turn[std::size_t(i)+1]-a)*.93, q=.90+.20*chance(seed+unsigned(i)*13,5), shade=.86+.28*chance(seed+unsigned(i)*13,6); ring(a,b-a,4,8,5,size*1.7*q,size*.30*(.7+.6*chance(seed+unsigned(i)*13,7)),depth,[&](double s, double) { return 1-.10*std::pow(std::fabs(2*s-1),6); },[&](double, double, double, double) { return std::array<double,2>{.31+.62*i,.29+.58*i}; },rim.k*shade,rim.s);
                const double h=size*.24, w=size*1.6*q; for (const auto& [at,back]:{std::pair{a,true},{b,false}}) { const V ray=away(at), o=g.at(at,1)-ray*slack; V c[4]{over(o-g.out*depth),over(o+ray*w-g.out*depth),over(o+ray*w+g.out*h),over(o+g.out*h)}; if (back) std::swap(c[1],c[3]); m.quad(c[0],c[1],c[2],c[3],rim.k*shade*.8,as(rim.s)); } }
            break; }
        case Edge::Rounded: ring(6.28*one(4),2*kPi,far ? 18 : 56,far ? 5 : 14,2,size*2.6,size*.62,depth,[&](double s, double) { const double a=2*kPi*s; return 1+.10*std::sin(3*a+6*one(5))+.06*std::sin(7*a+6*one(6)); },[](double l, double w, double, double) { return std::array<double,2>{l,w}; },rim.k,rim.s); break;
        case Edge::Bound: {
            const double r=size*.95; ring(6.28*one(4),2*kPi,far ? 18 : 60,far ? 5 : 10,2,r*1.7,r*.8,depth*.8,[&](double s, double) { return 1+(far ? 0 : .07*std::sin(2*kPi*s*std::round(round/.13))); },[](double l, double w, double, double) { return std::array<double,2>{l,w}; },rim.k*.92,rim.s); if (far) break;
            const int turns=std::max(8,int(round/.13)), steps=turns*9; const double t0=.0075*u; const auto C=[&](double s) { const double a=2*kPi*s, b=2*kPi*turns*s; const V ray=away(a); return over(g.at(a,1)+ray*(.85*r*(1+1.04*std::cos(b))-slack)+g.out*(.5*(.8*r-.8*depth)+.5*(.8*r+.8*depth)*1.05*std::sin(b))); };
            m.sheet(steps,4,[&](double s, double t) { const V d=unit(C(s+.0005)-C(s-.0005)), x=unit(cross(std::fabs(d.z)<.9 ? V{0,0,1} : V{1,0,0},d)), y=cross(d,x); return C(s)+x*(t0*std::cos(-2*kPi*t))+y*(t0*std::sin(-2*kPi*t)); },rim.k*.75,as(kRope)); break; }
        case Edge::Healed: { const double q=size*(.75+.4*one(1)), wave=.06+.10*one(2), n=3+std::floor(5*one(3)); ring(0,2*kPi,far ? 14 : 56,far ? 4 : 10,2.2,q*2.1,q,depth,[&](double s, double) { const double a=2*kPi*s; return (1+wave*std::sin(n*a+6*one(4))+.05*std::sin(11*a))*(g.door ? 1.15-.25*std::sin(a) : 1); },[](double l, double w, double, double) { return std::array<double,2>{l,w}; },rim.k*.9,rim.s); break; }
    }
}
/// Its lip and what closes it. of(stuff): colour and look of a stuff; u: Style::unit; far: with a tenth of the triangles.
template <class Of> void close(Mesh& m, const Gap& g, const Of& of, double u, unsigned seed, bool far) {
    namespace fb=aiverse::genesis::fabric; const auto one=[&](unsigned k) { return chance(seed,k); }; const auto over=[&](V p) { p.z=std::max(p.z,g.sill-.03); return p; }; const double inside=-(.45*g.thick+.02); const auto& rim=of(g.wall);
    edge(m,g,rim,u,seed,far);
    if (!g.in) return; const auto kind=fb::Kind(g.in-1); const auto& pane=of(g.in); const bool clear=kind==fb::Kind::Glass || kind==fb::Kind::Film, soft=kind==fb::Kind::Hide || kind==fb::Kind::Felt || kind==fb::Kind::Woven || kind==fb::Kind::Thread || kind==fb::Kind::Thatch || kind==fb::Kind::Reed || kind==fb::Kind::Living;
    m.lit(1,clear ? .7 : .3,.3,.5); if (clear) {
        const double swell=.16*g.mean; m.sheet(far ? 12 : 30,far ? 2 : 5,[&](double s, double t) { const double k=1.05*(1-t)+1e-4; return over(g.at(2*kPi*s,k,inside+swell*(1-k*k))); },pane.k,as(kVeil));
        const int ribs=3+int(4*one(5)); const double lean=(one(6)-.5)*1.6; if (!far) for (int i=0;i<ribs;++i) { const double a=2*kPi*(i+.4*one(20+unsigned(i)))/ribs; V was=g.at(a,1.05,inside); for (int j=1;j<=5;++j) { const double k=1.05-.19*j; const V p=over(g.at(a+lean*(1-k),k,inside+swell*(1-k*k)+.01*u)); const double r0=.030*u*std::min(1.,2*g.mean)*(1-.15*(j-1)), r1=.030*u*std::min(1.,2*g.mean)*(1-.15*j); strand(m,was,p,0,r0,r1,rim.k*.8,rim.s,2,5); was=p; } }
        return; }
    if (soft) {      // its width at every height is that of the gap
        const auto edge=[&](double y, int side) { double x=0; bool any=false; for (int i=0;i<Gap::N;++i) { const auto p=[&](int k) { const double a=2*kPi*k/Gap::N, q=g.r[std::size_t(k%Gap::N)]; return std::array<double,2>{q*std::cos(a),q*std::sin(a)}; }; const auto a=p(i), b=p(i+1); if ((a[1]<=y)==(b[1]<=y)) continue; const double s=a[0]+(b[0]-a[0])*(y-a[1])/(b[1]-a[1]); if (!any || s*side>x*side) x=s; any=true; } return x; };
        double top=-1e9, low=1e9; for (int i=0;i<Gap::N;++i) { const double y=g.r[std::size_t(i)]*std::sin(2*kPi*i/Gap::N); top=std::max(top,y); low=std::min(low,y); } top-=.01; low+=.01; if (g.door) low=std::max(low,(g.sill-g.mid.z)/std::max(.2,g.Y.z)); const int flaps=g.door ? 2 : 1; const double drawn=g.door ? .10+.45*one(7) : 0, folds=(3+std::floor(3*one(8))), deep=std::clamp(.10*g.mean,.02,.07);
        for (int f=0;f<flaps;++f) m.sheet(far ? 8 : 30,far ? 4 : 14,[&](double s, double t) { const double y=top+(low+(g.door ? .03 : 0)-top)*t; double l=edge(y,-1)-.05, r=edge(y,1)+.05; const double w=r-l, open=drawn*std::pow(t,1.4)*w*.5, cut=(l+r)/2+(one(9)-.5)*.2*w; if (flaps==2) { if (f) l=std::min(cut-.02+open,r-.03); else r=std::max(cut+.02-open,l+.03); } const double in=std::sin(folds*2*kPi*s+3*one(10+unsigned(f)))+.4*std::sin(folds*4.7*kPi*s+f), x=l+(r-l)*s; return over(g.on(x,y+.015*in,inside+(f ? .02 : 0)+deep*in*(.25+.75*t)*(flaps==2 ? 1.2 : .6))); },pane.k*(.92+.12*one(12+unsigned(f))),as(pane.s));
        return; }
    const int n=5+int(4*one(5)); const double open=g.door ? .16+.30*one(6) : .06+.22*one(6), turn=(one(7)<.5 ? -1 : 1)*(.5+.7*one(8)), swell=(.10+.16*one(9))*g.mean; for (int i=0;i<n;++i) { const double a0=2*kPi*i/n, span=2*kPi/n*1.42; const double shade=.88+.2*chance(seed+unsigned(i)*17,3); m.sheet(far ? 3 : 8,far ? 2 : 8,[&](double s, double t) { const double k=1.06+(open-1.06)*t, a=a0+turn*t+(s-.5)*span*(1-.35*t*t), lift=(s-.5)*(turn>0 ? 1 : -1)*.10*g.mean+.03*g.mean*std::sin(kPi*s); return over(g.at(a,k,inside+swell*(1-k*k)+lift)); },pane.k*shade,as(pane.s)); }
}
} // namespace genesis::world::abode
