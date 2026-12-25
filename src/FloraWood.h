#pragma once
// GENESIS flora, wood: trunks, boughs, roots, lianas (Skeleton), and the rind over them (Mesh).
//
// A strand starts on the axis of the one that bears it, so that nothing can come off; its mesh starts on the skin of that one, with a collar.
// Where an axis divides into equal ones, the first of them is the same strand going on: a tree has no joints that a surface could show.
// Broad crowns (dome, umbrella, vase) are laid out from the light inwards: billows of foliage are given their places on the outline first, evenly
// round the trunk, and wood grows to each by the cheapest way, heavy boughs first (Grower::billow). So no side stays bare, and a bough is as
// thick as what hangs on it. Spires, floors, weeping and forked crowns grow bough by bough from the trunk.
// Of a Skeleton: Kind::root has order 0 for a round root, 1 for a buttress (the nodes run along its crest, r is half its thickness), 2 for a knee.
#include "Flora.h"

namespace aiverse::genesis::flora {
namespace detail {
/// A strand between its nodes: smooth place, linear radius. t counts nodes.
inline V placeOn(const Strand& w, double t) {
    const int n=int(w.nodes.size()); if (n==1) return w.nodes[0].at; t=std::clamp(t,0.,n-1.); const int i=std::min(int(t),n-2); const double f=t-i; const V b=w.nodes[std::size_t(i)].at, c=w.nodes[std::size_t(i+1)].at;
    const V a=i ? w.nodes[std::size_t(i-1)].at : b*2-c, d=i+2<n ? w.nodes[std::size_t(i+2)].at : c*2-b; const V m=(c-a)*.5, k=(d-b)*.5; const double f2=f*f, f3=f2*f; return b*(2*f3-3*f2+1)+m*(f3-2*f2+f)+c*(3*f2-2*f3)+k*(f3-f2);
}
inline double girthOn(const Strand& w, double t) { const int n=int(w.nodes.size()); t=std::clamp(t,0.,n-1.); const int i=std::min(int(t),std::max(0,n-2)); return n<2 ? w.nodes[0].r : mix(w.nodes[std::size_t(i)].r,w.nodes[std::size_t(i+1)].r,t-i); }
inline V alongOn(const Strand& w, double t) { const double n=double(w.nodes.size())-1; return unit(placeOn(w,std::min(n,t+.25))-placeOn(w,std::max(0.,t-.25))); }

/// How far the skin of a strand is from its axis: a stem is no perfect circle, it has ribs, and it spreads towards its roots.
struct Girth {
    const Genome& g; const Skeleton& s; double H; struct Lobe { double a, amount; }; struct Foot { std::size_t strand; V at; double r, length; std::vector<Lobe> lobes; }; std::vector<Foot> feet;
    Girth(const Genome& q, const Skeleton& k):g(q),s(k),H(std::max(k.height,1e-3)) {
        for (std::size_t i=0;i<s.strands.size();++i) if (s.strands[i].kind==Kind::trunk) { const auto& w=s.strands[i]; double l=0; for (std::size_t j=1;j<w.nodes.size();++j) l+=len(w.nodes[j].at-w.nodes[j-1].at); feet.push_back({i,w.nodes[0].at,w.nodes[0].r,l,{}}); }
        if (feet.empty()) return;
        for (const auto& w:s.strands) if (w.kind==Kind::root && w.order<2 && w.nodes.size()>2) { Foot* best=nullptr; double d=1e30; for (auto& f:feet) { const V o=w.nodes[0].at-f.at; const double q=std::hypot(o.x,o.z); if (q<d) { d=q; best=&f; } } if (d>best->r*3) continue;
            V o{}; for (const auto& n:w.nodes) { o=n.at-best->at; if (std::hypot(o.x,o.z)>best->r*1.7) break; } best->lobes.push_back({std::atan2(o.z,o.x),w.order ? .5 : 1}); }
    }
    double footHigh(double r) const { const auto& w=g.wood; return w.root==Root::plain || w.root==Root::stilts ? r : std::min(H*.4,std::max(r*1.3,H*w.rootHigh*(w.root==Root::buttress ? 1.3 : 1))); }
    /// i: strand; r: radius of its axis there; p: place on the axis; d: way of the strand; o: unit, square to it; along: metres from its foot.
    double at(std::size_t i, double r, V p, V d, V o, double along) const {
        const Strand& w=s.strands[i]; if (w.kind==Kind::liana || w.kind==Kind::beard) return r;
        const double f=w.phase*39, a=along/std::max(r,1e-6)*.16; double k=1+.045*std::sin(2.6*o.x+f+a)+.045*std::sin(2.9*o.z-f*1.7-a*.8)+.03*std::sin(3.7*o.y+2*o.x+f*2.3+a*1.3); if (w.kind!=Kind::trunk) return r*k;
        const Foot* q=nullptr; for (const auto& e:feet) if (e.strand==i) q=&e;
        const auto& z=g.wood; const double az=std::atan2(o.z,o.x), stand=smooth(.35,.8,std::fabs(d.y)), up=std::max(0.,p.y);
        if (z.flute>0) { const int n=5+int(g.seed%4); const double c=std::fabs(std::cos(n*.5*(az+2*kPi*z.twist*along/std::max(q->length,1e-6)+f)+.35*std::sin(a*.7+f))); k+=std::min(z.flute,1.)*.55*stand*(c-.7)*(1-.5*std::min(1.,along/q->length)); }
        if (z.joints>0) { const double step=q->length/z.joints, e=(along/step-std::floor(along/step)-.5)*step/std::max(r*.45,1e-6); k+=.17*std::exp(-e*e); }
        const double high=footHigh(q->r); double base=.08, lobe=0; switch (z.root) { case Root::plain: case Root::stilts: break; case Root::flare: base=.28; lobe=.75; break; case Root::buttress: base=.16; lobe=.35; break; case Root::props: base=.25; lobe=.6; break; case Root::knees: base=.75; lobe=.55; break; case Root::mound: base=.1; break; }
        double far=0; if (lobe>0 && up<high*2.5) for (const auto& l:q->lobes) { const double e=std::remainder(az-l.a,2*kPi), wide=.24+.16*std::min(1.,up/high); far=std::max(far,l.amount*std::exp(-e*e/(2*wide*wide))); }
        const double low=std::exp(-up*3.2/high); k+=low*base+lobe*far*std::exp(-up*(z.root==Root::flare ? 3.8 : 2.4)/high); double out=r*k;
        if (z.root==Root::mound) { const double t=std::max(0.,1-up/high), wide=std::max(H*z.rootWide*.55,q->r*1.2); out+=(wide-q->r)*std::pow(t,1.7)*(1+.13*std::sin(az*3+f)+.09*std::sin(az*7+f*2+up*5/high)+.05*std::sin(az*13+f*3)); } return out;
    }
};

/// Grows the strands of one individual.
struct Grower {
    const Genome& g; const Wood& w; int copy, orders; double H, R; Skeleton s; struct Note { int parent; double length, r, taper; bool end; }; std::vector<Note> notes;
    static constexpr std::size_t kMostStrands=4200;
    Grower(const Genome& q, int c):g(q),w(q.wood),copy(c),H(std::clamp(q.wood.height,.01,200.)),R(0) { R=std::clamp(w.radius,H*.0006,H*.22); orders=std::clamp(w.orders,0,w.fork>1 ? 8 : 3); }
    static constexpr V up{0,1,0};

    struct Way { double lift=0, crook=.1, sharp=1, goal=1.5; };           // sharp: below 1 it turns early
    /// A crooked way from a point. It sets out along `first` and soon goes `d`; its rise ends at goal*lift.
    std::vector<V> way(V from, V first, V d, double length, Way k, int n, Dice& luck) const {
        const auto seed=std::uint32_t(luck.next()); d=unit(d); V flat{d.x,0,d.z}; const double spin=luck.in(0,2*kPi); flat=len(flat)>.02 ? unit(flat) : V{std::cos(spin),0,std::sin(spin)}; const V side{-flat.z,0,flat.x}; const double e0=std::asin(std::clamp(d.y,-1.,1.)), end=k.lift<0 ? -k.goal : k.goal, share=std::min(1.,std::fabs(k.lift));
        std::vector<V> out{from}; V p=from; for (int i=0;i<n;++i) { const double q=(i+.5)/n, e=mix(e0,end,share*std::pow(q,k.sharp)), ramp=std::min(1.,q*4); V t=flat*std::cos(e)+up*std::sin(e); const V over=cross(side,t); const auto x=float(q);
            t=t+side*(k.crook*ramp*(1.5*noise(x*2.3f,.3f,seed)+1.3*noise(x*6.1f,.7f,seed+1)))+over*(k.crook*ramp*(1.0*noise(x*2.9f,.3f,seed+2)+1.1*noise(x*6.7f,.7f,seed+3))); t=unit(mix(unit(first),unit(t),smooth(-.02,.22,q))); p=p+t*(length/n); out.push_back(p); } return out;
    }
    int add(Kind kind, int order, const std::vector<V>& p, double r, double taper, double phase, int parent, bool end) {
        Strand k; k.kind=kind; k.order=order; k.phase=phase-std::floor(phase); double l=0; for (std::size_t i=0;i<p.size();++i) { k.nodes.push_back({p[i],r*(1-taper*double(i)/double(p.size()-1))}); if (i) l+=len(p[i]-p[i-1]); } s.strands.push_back(std::move(k)); notes.push_back({parent,l,r,taper,end}); return int(s.strands.size())-1;
    }
    /// An end that bears no rosette runs out thin.
    void sharpen(int i) { if (g.leaf.present && g.leaf.tuft) return; auto& n=s.strands[std::size_t(i)].nodes; for (std::size_t j=0;j<n.size();++j) n[j].r*=mix(1,.3,smooth(.62,1.02,double(j)/double(n.size()-1))); }

    double outline(double q) const { switch (w.outline) { case Outline::cone: return 1-.88*q; case Outline::column: return .5*(1-.55*q*q*q); case Outline::dome: case Outline::weeping: return std::max(.32,std::sqrt(std::max(0.,1-std::pow((q-.3)/.78,2)))); case Outline::umbrella: return 1-.35*q; case Outline::vase: return .7+.3*q; case Outline::tiers: return 1-.62*q; } return 1; }
    /// The side axes of one strand, and theirs.
    void sides(int parent, int order, Dice& d, double share=1) {
        if (order>orders) return; const Axis& ax=w.axis[order-1]; const Note me=notes[std::size_t(parent)]; const double L=me.length, last=std::max(0.,double(s.strands[std::size_t(parent)].nodes.size())-1); const bool tiers=order==1 && w.outline==Outline::tiers;
        const int most=order==1 ? 120 : order==2 ? 40 : 24; const int n=std::clamp(int(std::lround(ax.count*share)),0,most); if (!n) return;
        const int group=tiers || ax.order==Order::whorl ? std::clamp(ax.whorl,2,16) : ax.order==Order::opposite ? 2 : 1, groups=(n+group-1)/group; const double from=std::clamp(ax.from,0.,1.), to=std::clamp(ax.to,from,1.), spin=d.in(0,2*kPi);
        struct Side { double q, r, length; V first, go; Way way; }; std::vector<Side> all;
        for (int i=0;i<n;++i) {
            const int j=i/group, m=i%group; const double h=std::clamp((j+.5+(group==1 ? d.in(-.35,.35) : d.in(-.06,.06)))/groups,0.,1.), q=mix(from,to,h), t=q*last; const V a=alongOn(s.strands[std::size_t(parent)],t);
            double az=d.in(-.28,.28)+(order==1 ? spin : 0); switch (tiers ? Order::whorl : ax.order) { case Order::spiral: az+=i*2.399963; break; case Order::opposite: az+=m*kPi+j*kPi/2; break; case Order::whorl: az+=m*2*kPi/group+j*kPi/group; break; case Order::two_rows: az+=i*kPi; break; }
            const V x=std::fabs(a.y)<.93 ? unit(cross(up,a)) : aside(a), o=x*std::cos(az)+cross(a,x)*std::sin(az); const bool leader=w.outline==Outline::cone || w.outline==Outline::column || w.outline==Outline::tiers;
            const double angle=(ax.angle*(order>1 ? 1.1-.3*h : leader ? 1.1-.25*h : 1.15-.55*h)+d.in(-1,1)*ax.spread)*kPi/180; const V go=a*std::cos(angle)+o*std::sin(angle); Way k{std::clamp(ax.lift,-1.,1.),std::max(0.,ax.wander),1,1.5};
            double l=ax.length*L*d.in(.78,1.2)*(order==1 ? outline(h) : (1.12-.78*h)*(.8+.2*o.y));
            if (order==1 && w.outline==Outline::umbrella) { const double rise=std::asin(std::clamp(go.y,-1.,1.)), room=H*.98-placeOn(s.strands[std::size_t(parent)],t).y; k.lift=.92; k.goal=.12; l=std::clamp(room/std::max(.3,std::sin((rise+.12)*.5)),l*.45,l*1.35); }
            if (w.outline==Outline::weeping) { if (order==1 && orders>1) { k.lift=-.75; k.sharp=1.5; } else { k.lift=-.98; k.sharp=.32; l*=2.1; } }
            const double here=girthOn(s.strands[std::size_t(parent)],t); all.push_back({q,std::min(here*.74,me.r*.86*std::pow(std::max(l,0.)/std::max(L,1e-9),1.08)),l,unit(mix(a,go,.45)),go,k});
        }
        if (order==1) balance(all);
        // What leaves a stem is missing above it: the stem thins at its boughs and little between them.
        double sum=0; for (const auto& e:all) sum+=std::pow(e.r,2.3); auto& nodes=s.strands[std::size_t(parent)].nodes; if (sum>0) for (std::size_t i=0;i<nodes.size();++i) { const double q=double(i)/last; double gone=0; for (const auto& e:all) gone+=std::pow(e.r,2.3)*smooth(-.02,.045,q-e.q); nodes[i].r=me.r*(1-me.taper*mix(q,gone/sum,.62)); } sharpen(parent);
        for (const auto& e:all) { if (s.strands.size()>=kMostStrands || e.length<H*.002) continue; const Strand& p=s.strands[std::size_t(parent)]; const double r=std::max(H*.00012,std::min(e.r,girthOn(p,e.q*last)*.8)), wind=order==1 ? d.roll() : p.phase+d.in(-.05,.05);
            const Node base=linear(p,e.q*last); const int i=add(order==1 ? Kind::bough : order==2 ? Kind::bough : Kind::twig,order,way(base.at,e.first,e.go,e.length,e.way,order==1 ? 14 : order==2 ? 9 : 5,d),r,std::clamp(ax.taper,0.,.95),wind,parent,true);
            if (order==orders) sharpen(i); else sides(i,order+1,d,std::pow(std::clamp(e.length/std::max(L*ax.length,1e-9),.1,1.2),.7)); }
    }
    /// A bough heavier than those across from it is cut back a little, and they reach further: a crown keeps its weight over its foot.
    template <class S> static void balance(std::vector<S>& all) { for (int k=0;k<6;++k) { V m{}; double sum=1e-12; for (const auto& e:all) { const V o{e.go.x,0,e.go.z}; m=m+o*(e.length*e.length); sum+=e.length*e.length; } m=m*(1/sum); for (auto& e:all) e.length*=std::clamp(1-.9*dot(V{e.go.x,0,e.go.z},m),.72,1.3); } }

    // ---- broad crowns, from their outline inwards ----------------------------------------------------------------------------------
    struct Billow { V at; double r=1; int strand=-1; std::vector<int> twigs; }; std::vector<Billow> billows; double crownWide=1;
    bool broad() const { return crownOf(g,H).broad; }
    /// Share of the height at which the trunk has gone over into its boughs.
    double trunkTop() const { const double deep=crownOf(g,H).deep/H; return 1-deep*(w.outline==Outline::umbrella ? .66 : w.outline==Outline::vase ? .62 : .30); }
    double rim(double h) const { switch (w.outline) { case Outline::vase: return h<.72 ? .42+.58*std::sin(h/.72*kPi/2) : std::sqrt(std::max(0.,1-std::pow((h-.72)/.30,2.))); default: return h<.34 ? std::sqrt(std::max(0.,1-std::pow((.34-h)/.50,2.))) : std::sqrt(std::max(0.,1-std::pow((h-.34)/.68,2.))); } }
    /// A curve from a point along t0 to a point it reaches along t1.
    static std::vector<V> bend(V a, V t0, V b, V t1, int n, double crook, std::uint32_t seed) {
        const double l=len(b-a); const V m=t0*(l*1.05), k=t1*(l*.75); const V d=l>1e-9 ? (b-a)*(1/l) : V{0,1,0}, x=aside(d), y=cross(d,x); std::vector<V> o; for (int i=0;i<=n;++i) { const double f=double(i)/n, f2=f*f, f3=f2*f, z=std::sin(kPi*f); const auto q=float(f); o.push_back(a*(2*f3-3*f2+1)+m*(f3-2*f2+f)+b*(3*f2-2*f3)+k*(f3-f2)+(x*(noise(q*2.6f,.3f,seed)+.45*noise(q*7.f,.7f,seed+1))+y*(noise(q*2.9f,.6f,seed+2)+.45*noise(q*6.5f,.2f,seed+3)))*(l*crook*z)); } return o; }
    void billow() {
        Dice d=dice(g,2,copy); std::vector<int> stems; for (std::size_t i=0;i<s.strands.size();++i) if (s.strands[i].kind==Kind::trunk) stems.push_back(int(i)); if (stems.empty()) return;
        const Axis &a0=w.axis[0], &a1=w.axis[1]; const bool flat=w.outline==Outline::umbrella; const Crown shape=crownOf(g,H); const double deep=shape.deep, base=shape.base, reach=shape.reach; crownWide=reach;
        const auto middle=[&](double y) { V m{}; for (int i:stems) m=m+linear(s.strands[std::size_t(i)],onHeight(s.strands[std::size_t(i)],y)).at; m=m*(1./double(stems.size())); m.y=y; return m; };
        // How much outline there is to cover, and how large a billow must be for its share.
        double area=0; { double x0=flat ? 0 : reach*rim(0), y0=0; for (int i=1;i<=24;++i) { const double q=i/24., x=flat ? reach*q : reach*rim(q), y=flat ? deep*.62*std::pow(q,2.4) : deep*q; area+=kPi*(x+x0)*std::hypot(x-x0,y-y0); x0=x; y0=y; } }
        const int want=std::clamp(int(std::lround(std::clamp(a0.count,1,120)*std::clamp(a1.count,1,40)*.42)),9,72); const double r0=std::min({1.22*std::sqrt(area/(kPi*want)),reach*.46,deep*.42}); const auto seed=std::uint32_t(d.next());
        for (int i=0;i<want;++i) { Billow best; double most=-1; for (int k=0;k<18;++k) { Billow b; b.r=r0*d.in(.72,1.24); const double az=d.in(0,2*kPi), lump=1+.17*noise(float(std::cos(az)*1.6+5),float(std::sin(az)*1.6+5),seed); double y, x; if (flat) { const double q=std::sqrt(d.roll()); x=(reach*lump-b.r*.8)*q; y=H-b.r*.72-deep*(.60*std::pow(q,2.4)+(d.luck(.16) ? d.in(.12,.30) : d.in(0,.07))); } else { double h=d.roll(); while (d.roll()>rim(h)) h=d.roll(); x=std::max(0.,reach*lump*rim(h)-b.r*.8)*(d.luck(.12) ? d.in(.35,.8) : 1); y=std::min(base+deep*h,H-b.r*.75); y=std::max(y,base+b.r*.35); }
                b.at=middle(y)+V{std::cos(az)*x,0,std::sin(az)*x}; double near=9; for (const auto& o:billows) near=std::min(near,len(o.at-b.at)/(o.r+b.r)); if (near>most) { most=near; best=b; } }
            if (most<.36) break; billows.push_back(best); }
        // The heavy boughs go to billows far out and far from one another; every other grows from what stands nearest, forward and not back.
        struct Link { int strand=-1; double t=0, cost=1e30; }; std::vector<Link> link(billows.size()); std::vector<double> path(s.strands.size(),0.), load(s.strands.size(),0.), foot(s.strands.size(),0.); for (int i:stems) foot[std::size_t(i)]=notes[std::size_t(i)].r; struct Born { int child, parent; double t; }; std::vector<Born> born; const double top=trunkTop()*H; const int limb=std::clamp(int(std::lround(a0.count*(flat ? .55 : .85))),std::max(3,int(stems.size())),18);
        const auto target=[&](std::size_t j) { return billows[j].at-V{0,billows[j].r*.32,0}; };
        const auto see=[&](int i) { const Strand& k=s.strands[std::size_t(i)]; const bool stem=k.kind==Kind::trunk; if (k.order>2) return; const auto n=k.nodes.size(); double l=path[std::size_t(i)]; for (std::size_t e=1;e<n;++e) { l+=stem ? 0 : len(k.nodes[e].at-k.nodes[e-1].at); const V p=k.nodes[e].at; if (stem ? p.y<base-H*.02 : e<3 || e+1>=n) continue; const V a=alongOn(k,double(e)); for (std::size_t j=0;j<billows.size();++j) { if (billows[j].strand>=0) continue; const V v=target(j)-p; const double z=len(v), c=z>1e-9 ? dot(v,a)/z : 1; if (c<-.15) continue; const double cost=z*(1.3-.42*c)*(v.y<0 ? 1+.8*std::min(1.,-v.y/z) : 1)+.30*l+(stem ? reach*.22 : 0); if (cost<link[j].cost) link[j]={i,double(e),cost}; } } };
        const auto grow_=[&](std::size_t j, int from, double t, bool heavy) {
            Billow& b=billows[j]; const Strand& k=s.strands[std::size_t(from)]; const bool stem=k.kind==Kind::trunk; const V p=linear(k,t).at, a=alongOn(k,t), q=target(j); V out{q.x-p.x,0,q.z-p.z}; out=len(out)>1e-6 ? unit(out) : V{0,1,0}; const double open=a0.angle*kPi/180*(stem ? 1 : .8); const V dir=unit(q-p), t0=stem ? unit(mix(up*std::cos(open)+out*std::sin(open),dir,.45)) : unit(a*.55+dir*.75), t1=unit(dir*.55+up*(.35+.5*std::clamp(a0.lift,-1.,1.))+out*.25);
            const double all=std::max(1.,double(k.nodes.size())-1); const int order=std::min(k.order+1,3); const int me=add(order>2 ? Kind::twig : Kind::bough,order,bend(p,t0,q,t1,heavy ? 14 : 9,std::min(.30,(stem ? a0.wander : a1.wander)*.42),std::uint32_t(d.next())),R*.1,.5,stem ? d.roll() : k.phase+d.in(-.05,.05),from,true);       // from here k points at nothing: the list has grown
            b.strand=me; path.push_back(path[std::size_t(from)]+t/all*(stem ? 0 : notes[std::size_t(from)].length)); load.push_back(b.r*b.r); foot.push_back(foot[std::size_t(from)]); born.push_back({me,from,t}); return me; };
        std::vector<std::size_t> chief; for (int k=0;k<limb && k<int(billows.size());++k) { double most=-1; std::size_t best=0; for (std::size_t j=0;j<billows.size();++j) { if (billows[j].strand>=0 || std::find(chief.begin(),chief.end(),j)!=chief.end()) continue; const V m=middle(std::min(billows[j].at.y,top)), o=billows[j].at-m; double near=std::hypot(o.x,o.z)*1.1; for (auto c:chief) { const V u=billows[c].at-middle(std::min(billows[c].at.y,top)); near=std::min(near,len(o-u)); } near*=.35+std::hypot(o.x,o.z)/reach; if (near>most) { most=near; best=j; } } if (most>0) chief.push_back(best); }
        std::vector<int> bears(chief.size(),-1); for (int i:stems) { const V p=s.strands[std::size_t(i)].nodes.back().at; double best=1e30; std::size_t to=0; for (std::size_t c=0;c<chief.size();++c) if (bears[c]<0 && len(target(chief[c])-p)<best) { best=len(target(chief[c])-p); to=c; } if (best<1e29) bears[to]=i; }       // no stem ends without a bough
        for (std::size_t c=0;c<chief.size();++c) { const V q=target(chief[c]); int from=stems[0]; double best=1e30, t=0; for (int i:stems) { if (bears[c]>=0 && i!=bears[c]) continue; const Strand& k=s.strands[std::size_t(i)]; const double high=std::min(top,k.nodes.back().at.y), far=std::hypot(q.x-k.nodes.back().at.x,q.z-k.nodes.back().at.z), y=std::clamp(q.y-far/std::tan(std::clamp(a0.angle+d.in(-1,1)*a0.spread,18.,88.)*kPi/180),std::min(base+(flat ? 0 : .02*H),high),high)-(flat ? d.in(0,.05) : d.in(-.02,.02))*H; const double at_=std::max(1.,onHeight(k,y)); const double z=len(linear(k,at_).at-q); if (z<best) { best=z; from=i; t=at_; } } grow_(chief[c],from,t,true); }
        for (std::size_t i=0;i<s.strands.size();++i) see(int(i));
        for (std::size_t left=billows.size()-chief.size();left>0;--left) { std::size_t j=billows.size(); double low=1e29; for (std::size_t e=0;e<billows.size();++e) if (billows[e].strand<0 && link[e].cost<low) { low=link[e].cost; j=e; } if (j==billows.size()) break; see(grow_(j,link[j].strand,link[j].t,false)); }
        billows.erase(std::remove_if(billows.begin(),billows.end(),[](const Billow& b) { return b.strand<0; }),billows.end());
        // As thick as what it carries (da Vinci, with a power between his 2 and the pipes' 2.5).
        for (std::size_t i=born.size();i-->0;) load[std::size_t(born[i].parent)]+=load[std::size_t(born[i].child)]; double all=1e-12; for (int i:stems) all=std::max(all,load[std::size_t(i)]); const double thick=.80, power=1/2.35;
        for (std::size_t i=0;i<s.strands.size();++i) { auto& k=s.strands[i]; if (k.kind!=Kind::trunk && k.kind!=Kind::bough && k.kind!=Kind::twig) continue; const bool stem=k.kind==Kind::trunk; const double last=double(k.nodes.size())-1, full=load[i], own=foot[i], r=stem ? own : std::max(H*.0009,own*thick*std::pow(full/all,power));
            for (std::size_t e=0;e<k.nodes.size();++e) { double left=full; const double q=double(e)/last; for (const auto& b:born) if (b.parent==int(i)) left-=load[std::size_t(b.child)]*smooth(-.03,.05,q-b.t/last); const double carry=std::pow(std::clamp(left/std::max(full,1e-12),0.,1.),power); k.nodes[e].r=stem ? k.nodes[e].r/std::max(1e-9,1-notes[i].taper*q)*(1-.28*w.taper*std::min(1.,k.nodes[e].at.y/std::max(base,1e-6)))*std::max(carry,.16)*(1-.4*smooth(.85,1.,q)) : r*(1-.22*q)*std::max(carry,.3)*mix(1,.55,smooth(.6,1,q)); } }
        // Twigs spread in every billow, up and outwards.
        const int per=std::clamp(int(420/std::max<std::size_t>(1,billows.size())),4,9); for (auto& b:billows) { const int from=b.strand; const double spin=d.in(0,2*kPi), last=double(s.strands[std::size_t(from)].nodes.size())-1; for (int i=0;i<per && s.strands.size()<kMostStrands;++i) { const double y=1-1.25*(i+.5)/per, x=std::sqrt(std::max(0.,1-y*y)), az=spin+i*2.399963; const V u{std::cos(az)*x,y,std::sin(az)*x}, q=b.at+u*(b.r*d.in(.62,.84)); const Node p=linear(s.strands[std::size_t(from)],last*(i%3==0 ? 1 : d.in(.72,.97))); const V a=alongOn(s.strands[std::size_t(from)],last*.9); if (len(q-p.at)<b.r*.12) continue;
                b.twigs.push_back(add(Kind::twig,3,bend(p.at,unit(a*.6+unit(q-p.at)*.8),q,unit(u+up*.25),5,.10,std::uint32_t(d.next())),std::max(H*.0003,p.r*d.in(.42,.62)),.78,s.strands[std::size_t(from)].phase+d.in(-.04,.04),from,true)); } }
    }
    /// A point of the drawn axis itself, not of the smooth one, for what starts there must be on it at any later scale.
    static Node linear(const Strand& k, double t) { const int n=int(k.nodes.size()); t=std::clamp(t,0.,n-1.); const int i=std::min(int(t),n-2); return {mix(k.nodes[std::size_t(i)].at,k.nodes[std::size_t(i+1)].at,t-i),girthOn(k,t)}; }
    /// The end of a strand divides into equal ones; the first goes on in the same strand.
    void split(int i, V a, double r, double length, int order, double spin, Dice& d) {
        if (order>orders || s.strands.size()>=kMostStrands) return; const Axis& ax=w.axis[std::min(order-1,2)]; const int n=std::clamp(w.fork,2,6); const V from=s.strands[std::size_t(i)].nodes.back().at, x=std::fabs(a.y)<.97 ? unit(cross(up,a)) : aside(a), y=cross(a,x); const double thin=r*std::pow(double(n),-1/2.35);
        struct Next { int strand; V a; double r, length; }; std::vector<Next> next; for (int k=0;k<n;++k) { const double az=spin+2*kPi*k/n+d.in(-.3,.3), q=(w.forkAngle+d.in(-1,1)*ax.spread)*kPi/180, l=length*std::clamp(ax.length*2,.2,1.1)*d.in(.75,1.2), e=thin*d.in(.92,1.06), t=std::min(.5,ax.taper*.3); const V go=a*std::cos(q)+(x*std::cos(az)+y*std::sin(az))*std::sin(q);
            const auto p=way(from,unit(mix(a,go,.3)),go,l,{std::clamp(ax.lift,-1.,1.),std::max(0.,ax.wander),1,1.5},order<3 ? 14 : order<5 ? 8 : 6,d); const auto ease=[&](std::size_t j) { const double q=double(j)/double(p.size()-1); return e*(1-t*q)+(r-e)*std::exp(-std::pow(q*l/(r*1.6),1.5)); };        // the girth of the fork runs out into its arms
            int to=i; if (!k) { auto& o=s.strands[std::size_t(i)].nodes; for (std::size_t j=1;j<p.size();++j) o.push_back({p[j],ease(j)}); notes[std::size_t(i)].length+=l; } else { to=add(Kind::bough,order,p,e,t,order==1 ? d.roll() : s.strands[std::size_t(i)].phase+d.in(-.06,.06),i,true); auto& o=s.strands[std::size_t(to)].nodes; for (std::size_t j=0;j<o.size();++j) o[j].r=std::min(ease(j),r*.86); }
            next.push_back({to,unit(p.back()-p[p.size()-2]),e*(1-t),l}); }
        for (const auto& k:next) { if (order==orders) sharpen(k.strand); else split(k.strand,k.a,k.r,k.length,order+1,spin+d.in(1.1,2.0),d); }
    }

    void trunks() {
        Dice d=dice(g,1,copy); const int n=std::clamp(w.trunks,1,16); const double fused=std::clamp(w.fused,0.,1.), spin=d.in(0,2*kPi), lean=std::clamp(w.lean,-2.,2.), heading=d.in(0,2*kPi), most=std::min(8.,H/(R*(1+std::max(0.,w.swell))*7)), turns=std::clamp(w.coil,-most,most);        // no tighter than the stem is thick
        const bool wide_=broad(), forked=w.fork>1 && orders>0; const bool dissolve=!forked && orders>0 && (w.outline==Outline::dome || w.outline==Outline::umbrella || w.outline==Outline::vase || w.outline==Outline::weeping);
        for (int k=0;k<n;++k) { const auto seed=std::uint32_t(d.next()); const double core=smooth(.35,.75,fused), own=n==1 ? R : R*mix(1.2/std::sqrt(double(n)),k ? .85/std::pow(double(n),.5)*d.in(.75,1.2) : .74,core), ring=n==1 ? 0 : mix(R*1.5+own,k ? R*1.02-own*.75 : 0,core), tall=(k ? d.in(.76,1) : 1)*(forked ? std::clamp(w.axis[0].from,.08,.9) : wide_ ? trunkTop() : w.outline==Outline::umbrella ? .8 : w.outline==Outline::vase ? .75 : 1), out=d.in(.75,1.25), hand=spin+2*kPi*k/n+d.in(-.2,.2)*(1-fused), plait=2*kPi*.42*fused;
            std::vector<V> p; const int steps=std::min(120,26+int(std::fabs(turns)*18)+(n>1 ? 8 : 0)); const double crook=std::max(0.,w.crook)*H, coil=std::fabs(turns)>1e-3 ? std::min(H*.075,R*1.5+H*.022) : 0;
            for (int i=0;i<=steps;++i) { const double q=double(i)/steps*tall; const auto x=float(q); V at{0,H*q,0}; const double off=lean*H*(1.35*q-.35*q*q); at=at+V{std::cos(heading)*off,0,std::sin(heading)*off};
                const double ramp=smooth(0,.45,q), loose=dissolve ? 1+1.6*smooth(std::min(w.axis[0].from,.95),1,q) : 1; at=at+V{noise(x*1.7f+.31f,.3f,seed)+.45*noise(x*5.3f,.7f,seed+1),0,noise(x*1.9f+.17f,.3f,seed+2)+.45*noise(x*4.9f,.7f,seed+3)}*(crook*.28*ramp*loose);
                if (coil>0) { const double low=std::clamp(w.rootHigh,0.,.3)*.8, e=smooth(low,low+.14,q)*(1-.65*q), a=2*kPi*turns*q+heading; at=at+V{std::cos(a),0,std::sin(a)}*(coil*e); }
                if (n>1) { const double apart=std::max(0.,q-fused*.8), a=hand+plait*q*(k%3==2 ? -1.1 : 1)+.7*fused*noise(x*4,.4f,seed+4), o=ring*(1+.25*fused*noise(x*5,.6f,seed+5))+std::pow(apart,1.6)*H*.42*out*(1-fused*.6); at=at+V{std::cos(a),0,std::sin(a)}*o; }
                p.push_back(at); }
            const int me=add(Kind::trunk,0,p,own,std::clamp(w.taper,0.,.97),d.roll(),-1,true); auto& nodes=s.strands[std::size_t(me)].nodes; Dice e(d.next());
            if (forked) { const double t=std::min(.5,w.taper*.35); for (std::size_t i=0;i<nodes.size();++i) nodes[i].r=own*(1-t*double(i)/double(nodes.size()-1)); const V a=unit(p.back()-p[p.size()-2]); const double l=H*tall*std::clamp(w.axis[0].from<.45 ? 1. : .6,0.,1.); split(me,a,own*(1-t),l,1,e.in(0,2*kPi),e); }
            else { if (wide_) {} else if (orders) sides(me,1,e,n==1 ? 1 : std::max(1./n,.25)); else sharpen(me); }
            // The barrel of a bottle tree, under its boughs.
            if (w.swell!=0) { auto& o=s.strands[std::size_t(me)].nodes; const double clear=orders ? std::clamp(w.axis[0].from,.15,.9) : .8; for (auto& q:o) { const double y=q.at.y/H, m=clear*.42, z=(y-m)/(y<m ? .40*clear+.02 : .36*clear); q.r*=1+std::clamp(w.swell,-.7,4.)*std::exp(-z*z); } } }
        if (wide_) billow();
        // As high as the genome says, whatever its boughs did.
        double top=0; for (const auto& k:s.strands) for (const auto& q:k.nodes) top=std::max(top,q.at.y); const double want=H-(g.leaf.present && g.leaf.tuft ? std::min(H*.3,g.leaf.length*.45) : 0), z=want/std::max(top,H*.05); for (auto& k:s.strands) for (auto& q:k.nodes) q.at=q.at*z; for (auto& q:notes) q.length*=z; for (auto& b:billows) { b.at=b.at*z; b.r*=z; }
        // Nothing of the crown grows into the ground: it ends above it.
        const double low=H*.035; for (std::size_t i=0;i<s.strands.size();++i) { auto& k=s.strands[i]; if (k.kind==Kind::trunk) { for (auto& q:k.nodes) if (q.at.y<0) q.at.y=0; if (w.fork<2) continue; } std::size_t keep=k.kind==Kind::trunk ? 3 : 2; while (keep<k.nodes.size() && k.nodes[keep].at.y>low) ++keep; if (k.kind==Kind::trunk && keep<20) continue; k.nodes.resize(std::max<std::size_t>(2,std::min(keep,k.nodes.size()))); for (auto& q:k.nodes) q.at.y=std::max(q.at.y,k.kind==Kind::trunk ? 0. : low*.5); }
    }

    const Strand& trunkOf(int k) const { int n=0; for (const auto& q:s.strands) if (q.kind==Kind::trunk) { if (n==k) return q; ++n; } return s.strands[0]; }
    double onHeight(const Strand& k, double y) const { for (std::size_t i=1;i<k.nodes.size();++i) if (k.nodes[i].at.y>=y) return double(i)-1+std::clamp((y-k.nodes[i-1].at.y)/std::max(1e-9,k.nodes[i].at.y-k.nodes[i-1].at.y),0.,1.); return double(k.nodes.size())-1; }

    void roots() {
        Dice d=dice(g,3,copy); const int n=std::clamp(w.roots,0,24), stems=std::clamp(w.trunks,1,16); const double spin=d.in(0,2*kPi), high=std::clamp(w.rootHigh,0.,.6)*H, wide=std::clamp(w.rootWide,.005,1.)*H; if (w.root==Root::plain || !n) return; const bool apart=stems>1 && w.fused<.3; double all=R*.5; for (const auto& k:s.strands) if (k.kind==Kind::trunk) all=std::max(all,std::hypot(k.nodes[0].at.x,k.nodes[0].at.z)+k.nodes[0].r*.8); const auto ground=[&](double a, double far) { return V{std::cos(a)*far,0,std::sin(a)*far}; };
        // Round roots that leave the foot, lie half in the earth and dive at their ends.
        const auto run=[&](V foot, double from, double a, double r, double length, double high0, int fork) { std::vector<V> p; const auto seed=std::uint32_t(d.next()); double h=a; V at=foot+V{0,high0,0}; p.push_back(at); const int m=13; for (int i=1;i<=m;++i) { const double q=double(i)/m; h=a+1.5*noise(float(q*2.6),.3f,seed)*q+.5*noise(float(q*8),.7f,seed); const double y=std::max(high0*std::pow(std::max(0.,1-q*4.2),1.6)+r*(.35-1.35*q*q)+r*.35*noise(float(q*6),.5f,seed+1),-.045*H); if (i==1) at=foot+ground(a,from); else at=at+ground(h,length/m); p.push_back({at.x,y,at.z}); }
            const int me=add(Kind::root,0,p,r,.8,d.roll(),-1,false); for (int k=0;k<fork;++k) { const double q=d.in(.3,.6); const Node b=linear(s.strands[std::size_t(me)],q*m); std::vector<V> o; double e=a+(k%2 ? -1 : 1)*d.in(.5,.9); V z=b.at; o.push_back(z); for (int i=1;i<8;++i) { e+=d.in(-.25,.25); z=z+ground(e,length*.5/7); o.push_back({z.x,std::max(b.at.y-b.r*1.1*i/7.,-.045*H),z.z}); } add(Kind::root,0,o,b.r*.7,.75,d.roll(),me,false); } };
        for (int i=0;i<n;++i) {
            const double a=spin+2*kPi*(i+d.in(-.22,.22))/n; const Strand stem=trunkOf(apart ? i%stems : 0); const double own=stem.nodes[0].r; const V foot=apart ? stem.nodes[0].at : V{0,0,0}; const double r=stems>1 && !apart ? all : own;
            switch (w.root) {
            case Root::plain: break;
            case Root::flare: case Root::props: run(foot,r*1.05,a,r*d.in(.26,.40),wide*d.in(1.1,2.2),r*.55,d.luck(.6) ? 1 : 0); break;
            case Root::buttress: { const double tall=high*d.in(.62,1.12), out=wide*d.in(.65,1.2), bend=d.in(-.55,.55), t=std::max(r*.055,tall*.013)*d.in(.85,1.25); const auto seed=std::uint32_t(d.next()); const auto board=[&](V c, double from, double h, double a0, double reach, double tops, double thick) { std::vector<V> p; V at=c+ground(a0,from); const int m=18; for (int j=0;j<=m;++j) { const double q=double(j)/m, y=tops*(.62*std::pow(1-q,1.7)+.38*std::exp(-q*8.5)-.38*std::exp(-8.5)*q); p.push_back({at.x,y+(1-q)*thick*.5-.006*H*q*q,at.z}); at=at+ground(a0+h*q*1.6+.75*noise(float(q*2.7),.4f,seed)*q+.25*noise(float(q*7),.6f,seed),reach/m); } return p; };
                const auto p=board(foot,r*.55,bend,a,out,tall,t); const int me=add(Kind::root,1,p,t*1.25,.45,d.roll(),-1,false); (void)me; const V tail=p[14], on=unit(V{p[16].x-p[13].x,0,p[16].z-p[13].z}); const double ta=std::atan2(on.z,on.x);
                if (d.luck(.55)) { const int j=6+d.pick(4); const V b=p[std::size_t(j)], e=unit(V{p[std::size_t(j+1)].x-b.x,0,p[std::size_t(j+1)].z-b.z}); const double ba=std::atan2(e.z,e.x)+(d.luck(.5) ? 1 : -1)*d.in(.45,.8); add(Kind::root,1,board({b.x,0,b.z},0,bend*.4,ba,out*d.in(.35,.6),b.y*.96,t*.85),t,.45,d.roll(),me,false); }
                std::vector<V> o{{tail.x,tail.y*.4,tail.z}}; V z=o[0]; double e=ta; for (int j=1;j<10;++j) { e+=d.in(-.3,.3); z=z+ground(e,out*.09); o.push_back({z.x,std::max(tail.y*.4*(1-j/4.)-(j>4 ? t*.5*(j-4) : 0),-.04*H),z.z}); } add(Kind::root,0,o,t*1.5,.7,d.roll(),me,false); break; }
            case Root::stilts: { const double from=std::max(high,r)*(.35+.65*((i*5)%n+.5)/n)*d.in(.9,1.1), t=onHeight(stem,from); const Node b=linear(stem,t); const double reach=std::max(wide*std::pow(from/std::max(high,r),.7)*d.in(.75,1.2),r*1.5); std::vector<V> p{b.at}; const auto seed=std::uint32_t(d.next()); const int m=13; for (int j=1;j<=m;++j) { const double q=double(j)/m, k=a+.35*noise(float(q*3),.4f,seed)*q; const V o=ground(k,reach*(1-std::pow(1-q,1.7))); p.push_back({b.at.x+o.x,mix(b.at.y,-.012*H,std::pow(q,1.75)),b.at.z+o.z}); }
                const int me=add(Kind::root,0,p,std::max(r*d.in(.16,.27),H*.0015),.25,d.roll(),0,false); if (d.luck(.45)) { const Node f=linear(s.strands[std::size_t(me)],8); std::vector<V> o{f.at}; const double e=a+(d.luck(.5) ? 1 : -1)*d.in(.5,1); for (int j=1;j<8;++j) { const double q=j/7.; const V z=ground(e,reach*.4*q); o.push_back({f.at.x+z.x,mix(f.at.y,-.012*H,std::pow(q,1.3)),f.at.z+z.z}); } add(Kind::root,0,o,f.r*.75,.25,d.roll(),me,false); } break; }
            case Root::knees: { run(foot,r*1.05,a,r*d.in(.24,.36),wide*d.in(.8,1.3),r*.5,1); for (int k=0;k<2;++k) { const double z=d.roll(), h=std::max(high*(.16+.9*z*z),r*.15), far=r*1.9+wide*d.in(0,.9), b=a+d.in(-.4,.4); const V at=foot+ground(b,far); std::vector<V> p; const V tilt=ground(d.in(0,2*kPi),h*d.in(.05,.3)); for (int j=0;j<8;++j) { const double q=j/7.; p.push_back(at+tilt*(q*q)+V{0,mix(-std::min(.1*h,.03*H),h,q),0}); } const int me=add(Kind::root,2,p,std::min(h*d.in(.24,.42),r*.6),0,d.roll(),-1,false); auto& o=s.strands[std::size_t(me)].nodes; for (std::size_t j=0;j<o.size();++j) { const double q=double(j)/7; o[j].r*=.26+.74*std::pow(1-q,1.25)+.06*std::sin(q*7+k*2+i); } } break; }
            case Root::mound: { const double h=high*d.in(.7,1.2); const Girth skin(g,s); const auto me=std::size_t(&trunkOf(apart ? i%stems : 0)-s.strands.data()); for (int k=0;k<3;++k) { const auto seed=std::uint32_t(d.next()); std::vector<V> p; const double t=r*d.in(.10,.2)*(k ? .7 : 1), a0=a+k*2*kPi/3/n, y0=h*(k==1 ? .62 : k ? .85 : 1.15); p.push_back(linear(stem,onHeight(stem,y0)).at); const int m=16; double far=0;
                for (int j=1;j<=m;++j) { const double q=double(j)/m, z=std::min(1.,q/.72), y=y0*std::pow(1-z,1.35), e=a0+.9*noise(float(q*2.4),.3f,seed)*q*1.6; const Node c=linear(stem,onHeight(stem,y)); const V o=ground(e,1); const double on=skin.at(me,c.r,c.at,up,o,y); if (z<1) far=on; else far+=wide*.045; p.push_back(V{c.at.x,y-(z<1 ? 0 : (q-.72)*t*3.2),c.at.z}+o*(far+t*.15)); } add(Kind::root,0,p,t,.45,d.roll(),0,false); } break; }
            }
        }
        // On stilts a stem is thin below: it began there as a seedling.
        if (w.root==Root::stilts) for (auto& k:s.strands) if (k.kind==Kind::trunk) for (auto& q:k.nodes) q.r*=mix(.38,1,smooth(0,std::max(high,1e-6),q.at.y));
    }

    std::vector<int> boughs() const { std::vector<int> o; for (std::size_t i=0;i<s.strands.size();++i) { const auto& k=s.strands[i]; if (k.kind==Kind::bough && k.nodes.size()>3 && (k.order==1 || (w.fork>1 && k.order<4))) o.push_back(int(i)); } return o; }
    /// A rope between two points, `slack` longer than the way: the curve of hyperbolic cosines, solved for its length.
    static std::vector<V> rope(V a, V b, double slack, int n) {
        V flat{b.x-a.x,0,b.z-a.z}; const double h=std::max(len(flat),1e-6), v=b.y-a.y, L=std::hypot(h,v)*(1+slack), k=std::sqrt(std::max(L*L-v*v,h*h*1.0001))/h; double z=std::sqrt(6*(k-1)); for (int i=0;i<14;++i) { const double f=std::sinh(z)/z-k, e=(std::cosh(z)*z-std::sinh(z))/(z*z); z=std::clamp(z-f/std::max(e,1e-9),1e-4,12.); }
        const double c=h/(2*z), m=std::atanh(std::clamp(v/L,-.99999,.99999)), x0=h/2-c*m, y0=a.y-c*std::cosh(x0/c); std::vector<V> o; for (int i=0;i<=n;++i) { const double q=double(i)/n, x=h*q; o.push_back(V{a.x+flat.x*q,y0+c*std::cosh((x-x0)/c),a.z+flat.z*q}); } return o;
    }
    void lianas() {
        const double much=std::clamp(w.lianas,0.,1.); if (much<=0) return; Dice d=dice(g,4,copy); const Girth girth(g,s); const auto on=boughs(); const int n=1+int(much*11); std::vector<int> stems; for (std::size_t i=0;i<s.strands.size();++i) if (s.strands[i].kind==Kind::trunk) stems.push_back(int(i));
        struct Rope { std::vector<V> p; double r; }; std::vector<Rope> made;
        const auto hold=[&](double r, bool over) { const auto& k=s.strands[std::size_t(on[std::size_t(d.pick(int(on.size())))])]; const Node q=linear(k,d.in(.25,.8)*double(k.nodes.size()-1)); return q.at+V{0,over ? q.r+r*.4 : -q.r*.6,0}; };
        for (int i=0;i<n;++i) {
            const double r=std::clamp(R*d.in(.045,.13),H*.0006,.07); std::vector<V> p; const bool climbs=on.empty() || i%3!=1;
            if (climbs) { const int stem=stems[std::size_t(d.pick(int(stems.size())))]; const auto& k=s.strands[std::size_t(stem)]; const double top=H*(on.empty() ? d.in(.4,.8) : std::clamp(w.axis[0].from,.15,.8)*d.in(.95,1.25)), a0=d.in(0,2*kPi), turns=d.in(.35,1.3)*(d.luck(.5) ? 1 : -1), foot=H*.03+R; const auto seed=std::uint32_t(d.next()); const int m=30;
                for (int j=0;j<=m;++j) { const double q=double(j)/m, y=top*q; const double t=onHeight(k,y); const Node c=linear(k,t); const double a=a0+2*kPi*turns*q+.5*noise(float(q*5),.4f,seed); const V o{std::cos(a),0,std::sin(a)}; const double skin=girth.at(std::size_t(stem),c.r,c.at,up,o,y), loose=foot*3*std::pow(std::max(0.,1-q*3.5),2)+R*.5*std::max(0.,noise(float(q*7),.8f,seed)-.25); p.push_back(V{c.at.x,y,c.at.z}+o*(skin+r*.75+loose)); } }
            if (!on.empty()) { const int hops=1+d.pick(3); V at=climbs ? p.back() : hold(r,true); if (!climbs) p.push_back(at); for (int j=0;j<hops;++j) { V to=hold(r,true); for (int e=0;e<5 && (len(to-at)>H*.45 || len(to-at)<H*.05);++e) to=hold(r,true); const auto c=rope(at,to,d.in(.06,.4),12); for (std::size_t e=1;e<c.size();++e) p.push_back(c[e]); at=to; }
                // The end hangs free, or as far as the ground.
                const double drop=d.luck(.45) ? at.y : at.y*d.in(.2,.7); const V sway{d.in(-1,1)*H*.02,0,d.in(-1,1)*H*.02}; for (int j=1;j<=9;++j) { const double q=j/9.; p.push_back(at+V{0,-drop*q,0}+sway*std::sin(q*3)+V{noise(float(q*4),.2f,std::uint32_t(i+7)),0,noise(float(q*4),.6f,std::uint32_t(i+9))}*(H*.008*q)); } }
            for (auto& q:p) q.y=std::max(q.y,r*.3); made.push_back({std::move(p),r});
        }
        for (auto& m:made) add(Kind::liana,0,m.p,m.r,.45,d.roll(),-1,false);
    }
    void props() {
        const double much=std::clamp(std::max(w.props,w.root==Root::props ? .35 : 0.),0.,1.); const auto on=boughs(); if (much<=0 || on.empty()) return; Dice d=dice(g,5,copy); const int n=1+int(much*32);
        for (int i=0;i<n;++i) { const int b=on[std::size_t(d.pick(int(on.size())))]; const Strand k=s.strands[std::size_t(b)]; const double t=d.in(.22,.8)*double(k.nodes.size()-1); if (std::fabs(alongOn(k,t).y)>.8) continue; const Node q=linear(k,t); const bool lands=d.luck(.72); const double r=std::min(q.r*.75,std::max(H*.0008,R*(lands ? d.in(.05,.3)*d.in(.5,1) : .035))), drop=(q.at.y+.01*H)*(lands ? 1 : d.in(.3,.8)); const auto seed=std::uint32_t(d.next()); std::vector<V> p; const int m=14; const V off{d.in(-.05,.05)*H,0,d.in(-.05,.05)*H};
            for (int j=0;j<=m;++j) { const double z=double(j)/m; p.push_back(q.at+V{0,-drop*z,0}+off*(z*z)+V{noise(float(z*3),.3f,seed),0,noise(float(z*3),.6f,seed+1)}*(H*.012*std::min(1.,z*3))); } const int me=add(Kind::prop,k.order+1,p,r,lands ? 0 : .6,k.phase,b,false); if (lands) { auto& o=s.strands[std::size_t(me)].nodes; for (std::size_t j=0;j<o.size();++j) { const double z=double(j)/m; o[j].r*=mix(.8,1.05,z)*(1+.9*std::exp(-(1-z)*drop/(r*3))); } } }
    }

    static V square(V want, V along) { const V u=want-along*dot(want,along); return len(u)>.08 ? unit(u) : aside(along); }
    void anchors() {
        const bool leaves=g.leaf.present; std::vector<Anchor> all; Dice d=dice(g,6,copy); double total=0; const auto span=[&](const Strand& k, const Note& q, double& from) { if (k.kind==Kind::root || k.kind==Kind::liana || k.kind==Kind::prop || !q.end) return false; from=orders==0 ? std::clamp(w.axis[0].from,0.,.9) : k.order>=orders ? .12 : k.order==orders-1 ? .62 : .86; if (w.fork>1 && orders) { from=k.order>=orders-1 ? .45 : .92; } return true; };
        for (std::size_t i=0;i<notes.size();++i) { double f; if (span(s.strands[i],notes[i],f)) total+=notes[i].length*(1-f); }
        if (leaves && g.leaf.tuft) { for (std::size_t i=0;i<notes.size();++i) { double f; if (!span(s.strands[i],notes[i],f)) continue; const auto& k=s.strands[i]; const V a=alongOn(k,double(k.nodes.size())); all.push_back({k.nodes.back().at,a,square(V{std::cos(i*2.4),.2,std::sin(i*2.4)},a),d.in(.88,1.1),1,k.phase,Anchor::rosette,k.order}); } }
        else if (leaves && !billows.empty()) {
            // The skin of the billows, thickest above and outside. None where a billow looks into the crown: no leaf lives there.
            const double S=sprigSize(g,H), want=2.6/(.42*S*S); V mid{}; for (const auto& b:billows) mid=mid+b.at*(1./double(billows.size())); mid.y=std::max(H*.02,mid.y-crownWide*.35); double sum=0; for (const auto& b:billows) sum+=2*kPi*b.r*b.r*want; const double less=std::min(1.,2600/std::max(sum,1.));
            for (const auto& b:billows) { const int n=std::max(int(b.twigs.size())*2,int(2*kPi*b.r*b.r*want*less)); const V on=unit(b.at-mid); for (int i=0;i<n && !b.twigs.empty();++i) { const auto& k=s.strands[std::size_t(b.twigs[std::size_t(i)%b.twigs.size()])]; const bool tip=i<int(b.twigs.size()); const double last=double(k.nodes.size())-1, t=tip ? last : last*(1-.72*std::pow(d.roll(),1.3)); const V p=placeOn(k,t), a=alongOn(k,t), x=std::fabs(a.y)<.93 ? unit(cross(up,a)) : aside(a), y=cross(a,x); const double az=i*2.399963+d.in(-.4,.4); const V o=x*std::cos(az)+y*std::sin(az), from=unit(p-b.at+up*(b.r*.15));
                const V go=unit(tip ? a+from*.5 : a*.45+o*.75+from*.65+up*.12); if (dot(go,on)<-.45) continue; Anchor q{p+o*(tip ? 0 : girthOn(k,t)*.7),go,square(up*.6+from,go),d.in(.8,1.2)*(tip ? 1.08 : 1),1,k.phase+d.in(-.05,.05),Anchor::sprig,k.order}; const V r=(p+go*(S*.5)-b.at)*(1/b.r); q.open=std::clamp((.30+.70*smooth(-.75,.75,r.y+.35*dot(r,on)))*(.45+.55*smooth(-.5,.35,dot(p-mid,on)/std::max(crownWide*.55,1e-6))),.05,1.); q.heart=b.at; q.bulk=b.r; all.push_back(q); } }
        }
        else if (leaves) {
            const double natural=std::max(1e-4,g.leaf.length*(g.leaf.compound==Compound::simple || g.leaf.compound==Compound::trifoliate ? 1.1 : .55)), step=std::max(natural,total/9000);
            for (std::size_t i=0;i<notes.size();++i) { double f; if (!span(s.strands[i],notes[i],f)) continue; const auto& k=s.strands[i]; const double L=notes[i].length*(1-f), last=double(k.nodes.size())-1; const int n=std::max(1,int(L/step+d.roll())); const double spin=d.in(0,2*kPi);
                for (int j=0;j<=n;++j) { const bool tip=j==n; const double q=tip ? 1 : f+(1-f)*(j+d.in(.1,.9))/n; const V a=alongOn(k,q*last), x=std::fabs(a.y)<.93 ? unit(cross(up,a)) : aside(a), y=cross(a,x); double az=spin*(g.leaf.order==Order::two_rows ? .06 : 1)+d.in(-.3,.3); switch (g.leaf.order) { case Order::spiral: az+=j*2.399963; break; case Order::opposite: az+=j*kPi+j/2*kPi/2; break; case Order::whorl: az+=j*2.0944+j/3*1.05; break; case Order::two_rows: az+=j*kPi; break; }
                    const V o=x*std::cos(az)+y*std::sin(az); const V go=tip ? a : unit(a*d.in(.45,.9)+o*.9+up*.12); all.push_back({placeOn(k,q*last)+o*(tip ? 0 : girthOn(k,q*last)*.7),go,square(up+o*.25,go),d.in(.8,1.18)*(tip ? 1.05 : 1),1,k.phase+d.in(-.06,.06),Anchor::sprig,k.order}); } }
        }
        // Light: how deep under the skin of the crown, measured in each direction from its middle. Inside, few leaves live.
        if (!all.empty() && !billows.empty() && !g.leaf.tuft) for (auto& a:all) a.phase-=std::floor(a.phase);
        else if (!all.empty()) { V c{}; for (const auto& a:all) c=c+a.at; c=c*(1./double(all.size())); constexpr int A=14, B=7; double far[A][B]={}; const auto bin=[&](V o, int& i, int& j) { i=std::clamp(int((std::atan2(o.z,o.x)+kPi)/(2*kPi)*A),0,A-1); j=std::clamp(int((unit(o).y*.5+.5)*B),0,B-1); };
            for (const auto& a:all) { int i, j; const V o=a.at-c; bin(o,i,j); far[i][j]=std::max(far[i][j],len(o)); }
            const bool crowd=all.size()>160 && !g.leaf.tuft; std::vector<Anchor> kept; for (auto a:all) { int i, j; const V o=a.at-c; bin(o,i,j); const double e=len(o)/std::max(1e-9,far[i][j]); a.open=crowd ? std::clamp(smooth(.2,.95,e)*(.82+.18*unit(o).y)+.05,0.,1.) : mix(.75,1,smooth(0,1,e)); a.phase-=std::floor(a.phase); if (crowd && d.roll()>mix(.12,1,smooth(.3,.72,e))) continue; kept.push_back(a); }
            if (kept.size()>6000) { const double keep=6000./double(kept.size()); std::vector<Anchor> o; for (const auto& a:kept) if (d.luck(keep)) o.push_back(a); kept=std::move(o); } all=std::move(kept); }
        flowers(all); guests(all); for (auto& a:all) a.at.y=std::max(a.at.y,H*.002);
        // In no order: the first so many of them are a fair sample of the crown.
        for (std::size_t i=all.size();i>1;--i) std::swap(all[i-1],all[std::size_t(d.pick(int(i)))]); s.anchors=std::move(all);
    }
    /// A place on the skin of trunk or boughs; `low`: the share of the trunk below which nothing sits.
    Anchor bark(Dice& d, bool above, bool withTrunk, Anchor::What what) const {
        std::vector<int> on=boughs(); if (withTrunk || on.empty()) { const std::size_t n=on.size(); for (std::size_t i=0;i<s.strands.size();++i) if (s.strands[i].kind==Kind::trunk) for (std::size_t k=0;k<1+n/3;++k) on.push_back(int(i)); }
        const auto& k=s.strands[std::size_t(on[std::size_t(d.pick(int(on.size())))])]; const bool stem=k.kind==Kind::trunk; const double t=d.in(stem ? .1 : .06,stem ? .85 : .7)*double(k.nodes.size()-1); const V a=alongOn(k,t); const double az=above ? d.in(-.7,.7) : d.in(-kPi,kPi); const V x=std::fabs(a.y)<.93 ? unit(cross(up,a)) : aside(a), y=cross(a,x), o=x*std::sin(az)+y*std::cos(az); const Node q=linear(k,t); return {q.at+o*(q.r*.97),o,square(a.y<0 ? a*-1 : a,o),d.in(.6,1.3),.6,k.phase,what,k.order};
    }
    void flowers(std::vector<Anchor>& all) const {
        const Bloom& b=g.bloom; Dice d=dice(g,7,copy); const std::size_t n=all.size(); const auto put=[&](double dense, double size, Anchor::What what) { if (dense<=0) return; dense=std::min(dense,1.); if (b.onTrunk) { const int m=1+int(dense*70*std::clamp(H*.02/std::max(size,1e-4),.15,2.)); for (int i=0;i<m;++i) { Anchor a=bark(d,false,true,what); if (what==Anchor::fruit) { a.up=a.along; a.along=unit(a.along*.45+up*-1); a.up=square(a.up,a.along); } all.push_back(a); } return; }
            if (!n) { for (std::size_t i=0;i<s.strands.size();++i) { const auto& k=s.strands[i]; if (!notes[i].end || k.order<orders || k.kind==Kind::root || k.kind==Kind::liana || k.kind==Kind::prop || !d.luck(std::max(dense,.3))) continue; const V a=alongOn(k,double(k.nodes.size())); all.push_back({k.nodes.back().at,a,square(up,a),d.in(.85,1.15),1,k.phase,what,k.order}); } return; }
            const double p=std::min(dense,900./double(n)); for (std::size_t i=0;i<n;++i) { Anchor a=all[i]; const bool rosette=a.what==Anchor::rosette; if (!rosette && a.open<.45) continue; if (!d.luck(rosette ? std::max(dense,.35) : p)) continue; a.what=what; a.size=d.in(.8,1.2); if (what==Anchor::fruit) { a.at=a.at+up*(-size*.2); a.along=unit(a.along*.3+up*-1); } else a.along=unit(a.along+up*.5); a.up=square(up,a.along); all.push_back(a); } };
        if (b.flower!=Corolla::none) put(b.dense,b.size,Anchor::flower); put(b.fruit,b.fruitSize,Anchor::fruit);
    }
    void guests(std::vector<Anchor>& all) const {
        const double sit=std::clamp(w.guests,0.,1.), hang=std::clamp(w.beard,0.,1.); if (sit>0) { Dice d=dice(g,8,copy); const int n=1+int(sit*60); for (int i=0;i<n;++i) { Anchor a=bark(d,true,i%5==0,Anchor::guest); const V o=a.along; a.along=unit(o+up*.8); a.up=square(a.up,a.along); a.size=d.in(.5,1.4); a.open=.75; all.push_back(a); } }
        if (hang>0) { Dice d=dice(g,9,copy); const int n=2+int(hang*240); std::vector<int> on; for (std::size_t i=0;i<s.strands.size();++i) if (s.strands[i].kind==Kind::bough || s.strands[i].kind==Kind::twig || (!orders && s.strands[i].kind==Kind::trunk)) on.push_back(int(i)); if (on.empty()) return; for (int i=0;i<n;++i) { const auto& k=s.strands[std::size_t(on[std::size_t(d.pick(int(on.size())))])]; const double t=d.in(.15,1)*double(k.nodes.size()-1); const V a=alongOn(k,t); const double b=d.in(0,2*kPi); const Node q=linear(k,t); all.push_back({q.at+up*(-q.r*.8),{0,-1,0},square(std::fabs(a.y)<.9 ? unit(cross(a,up)) : V{std::cos(b),0,std::sin(b)},{0,-1,0}),d.in(.45,1.35),d.in(.6,1),k.phase,Anchor::beard,k.order}); } }
    }
    Skeleton grow() {
        s.height=H; trunks(); roots(); props(); lianas(); anchors(); s.crown=H*.02; for (const auto& k:s.strands) if (k.kind!=Kind::root) for (const auto& q:k.nodes) s.crown=std::max(s.crown,std::hypot(q.at.x,q.at.z)); return std::move(s);
    }
};

/// Lays rind over a skeleton.
struct Coverer {
    const Genome& g; const Skeleton& s; int level; Mesh& out; Girth girth; double H, R=0, tile; std::vector<std::vector<double>> metres; std::vector<int> parent; std::vector<double> bornAt; std::vector<std::vector<double>> joints; struct Ball { V at; double r; }; std::vector<Ball> balls; V heart{}; double wide=1, tall=1; bool crown=false;
    Coverer(const Genome& q, const Skeleton& k, int l, Mesh& m):g(q),s(k),level(std::clamp(l,0,2)),out(m),girth(q,k),H(std::max(k.height,1e-3)),tile(std::max(q.rind.tile,1e-4)),metres(k.strands.size()),parent(k.strands.size(),-1),bornAt(k.strands.size()),joints(k.strands.size()) {
        for (const auto& w:s.strands) { V m{}; double q=0; for (const auto& e:w.nodes) m=m+e.at*(1./double(w.nodes.size())); for (const auto& e:w.nodes) q=std::max(q,len(e.at-m)); balls.push_back({m,q}); } for (const auto& w:s.strands) if (w.kind==Kind::trunk) R=std::max(R,w.nodes[0].r); std::size_t n=0; V lo{1e30,1e30,1e30}, hi{-1e30,-1e30,-1e30}; for (const auto& a:s.anchors) if (a.what==Anchor::sprig) { ++n; lo={std::min(lo.x,a.at.x),std::min(lo.y,a.at.y),std::min(lo.z,a.at.z)}; hi={std::max(hi.x,a.at.x),std::max(hi.y,a.at.y),std::max(hi.z,a.at.z)}; } if (n>160) { crown=true; heart=(lo+hi)*.5; wide=std::max({hi.x-lo.x,hi.z-lo.z,1e-6})*.5; tall=std::max(hi.y-lo.y,1e-6)*.5; }
    }
    const std::vector<double>& ways(std::size_t i) { auto& m=metres[i]; if (m.empty()) { const auto& n=s.strands[i].nodes; m.push_back(0); for (std::size_t j=1;j<n.size();++j) m.push_back(m.back()+len(n[j].at-n[j-1].at)); } return m; }
    double alongAt(std::size_t i, double t) { const auto& m=ways(i); const double n=double(m.size())-1; if (n<1) return 0; t=std::clamp(t,0.,n); const int k=std::min(int(t),int(n)-1); return mix(m[std::size_t(k)],m[std::size_t(k+1)],t-k); }
    double indexAt(std::size_t i, double along) { const auto& m=ways(i); if (along<=0 || m.size()<2) return 0; const auto k=std::size_t(std::lower_bound(m.begin(),m.end(),along)-m.begin()); return k>=m.size() ? double(m.size())-1 : double(k)-1+(along-m[k-1])/std::max(m[k]-m[k-1],1e-12); }
    /// The point of an axis nearest to p, near node t.
    double nearest(std::size_t i, V p, double& d2) const { const auto& n=s.strands[i].nodes; double best=0; d2=1e30; for (std::size_t j=1;j<n.size();++j) { const V a=n[j-1].at, e=n[j].at-a; const double f=std::clamp(dot(p-a,e)/std::max(dot(e,e),1e-18),0.,1.); const V o=p-a-e*f; const double q=dot(o,o); if (q<d2) { d2=q; best=double(j)-1+f; } } return best; }
    static bool aerial(Kind k) { return k==Kind::trunk || k==Kind::bough || k==Kind::twig; }
    void findParent(std::size_t i) {
        const auto& w=s.strands[i]; if (w.kind==Kind::trunk || w.kind==Kind::liana || (w.kind==Kind::root && w.order)) return; const V p=w.nodes[0].at; double best=H*H*1e-10; for (std::size_t j=0;j<s.strands.size();++j) { const auto& k=s.strands[j]; if (j==i || k.nodes[0].r<w.nodes[0].r*.85 || len(p-balls[j].at)>balls[j].r+k.nodes[0].r) continue; if (w.kind==Kind::root ? !(k.kind==Kind::trunk || (k.kind==Kind::root && !k.order && j<i)) : !(aerial(k.kind) && k.order<=w.order && j<i)) continue; double d; const double t=nearest(j,p,d); const double most=w.kind==Kind::root && k.kind==Kind::trunk ? k.nodes[0].r*k.nodes[0].r*.5 : best; if (d<=most) { parent[i]=int(j); bornAt[i]=t; if (w.kind!=Kind::root) best=d; if (d<H*H*1e-14 || w.kind==Kind::root) return; } }
    }
    double skin(std::size_t i, double t, V o) { const auto& w=s.strands[i]; return girth.at(i,girthOn(w,t),placeOn(w,t),alongOn(w,t),o,alongAt(i,t)); }
    double light(V p) const { double k=1; if (g.wood.present) k*=.62+.38*smooth(-.02,.05,p.y/H); if (crown) { const V o=p-heart; const double e=std::sqrt((o.x*o.x+o.z*o.z)/(wide*wide)+o.y*o.y/(tall*tall)); k*=.55+.45*smooth(.35,1.05,e); } return k; }
    double sway(V p) const { const double y=std::clamp(p.y/H,0.,1.2), o=std::hypot(p.x,p.z)/std::max(s.crown,H*.05); return std::clamp(y*(.35*y+.65*std::min(1.,o)*std::min(1.,o)),0.,1.); }        // of the place alone: what touches moves together

    struct Plan { std::size_t strand; int sides; std::vector<double> rings; double from=0; bool collar=false; };
    int sidesFor(double r, double c) const { static constexpr double k[]{190,108,64}; return std::clamp(int(std::lround(k[level]*std::sqrt(r/H)/std::sqrt(c))),3,level==0 ? 40 : level==1 ? 16 : 7); }
    bool plan(std::size_t i, double c, Plan& p) {
        const auto& w=s.strands[i]; const double last=double(w.nodes.size())-1; double r=0; for (const auto& q:w.nodes) r=std::max(r,q.r); const bool stem=w.kind==Kind::trunk; if (!stem) c*=w.order<2 ? 1.25 : 2.4;        // the many thin ones pay for the few thick ones
        p={i,sidesFor(r*(stem ? 1.25 : 1),c),{}}; if (stem && level==0) p.sides=std::max(p.sides,int((8+std::min(26.,22*g.wood.flute+(footed() ? g.wood.root==Root::buttress ? 6 : 13 : 0)))/std::sqrt(c))); if (stem && level==1) p.sides=std::max(p.sides,8); p.sides+=p.sides>=12 ? (4-p.sides%4)%4 : 0; const double end=alongAt(i,last); if (w.kind==Kind::liana) p.sides=std::clamp(int(p.sides*.7),3,6);
        double from=0; if (parent[i]>=0) { const auto j=std::size_t(parent[i]); const auto& k=s.strands[j]; const double pr=girthOn(k,bornAt[i]), step=std::min(pr*.25,end/24+1e-9); double a=0; bool free=false; for (int n=0;n<200 && a<end*.98;++n) { const V q=placeOn(w,indexAt(i,a)); double d2; const double t=nearest(j,q,d2); const V ax=alongOn(k,t), o=q-placeOn(k,t); const V rad=o-ax*dot(o,ax); if (d2>1e-16 && len(o)>skin(j,t,unit(len(rad)>1e-9 ? rad : o))) { free=true; break; } a+=step; } if (!free) return false; from=a; p.collar=level<2 || w.nodes[0].r>pr*.3; }
        p.from=from; const double r0=girthOn(w,indexAt(i,from)); auto& o=p.rings; o.push_back(from); if (p.collar && p.sides>5) o.push_back(from+r0*.45); if (p.collar) o.push_back(from+r0*(p.sides>5 ? 1.4 : 1.)); if (stem) { o[0]=0; const double high=girth.footHigh(r); if (footed()) for (double q:{.06,.15,.27,.42,.62,.9,1.3}) if (level==0 || (q!=.06 && q!=.27 && q!=.62 && q!=.9)) if (level<2 || q>.4) o.push_back(high*q); }
        if (g.wood.joints>0 && stem && level==0) { const double step=end/g.wood.joints; for (int k=0;k<g.wood.joints && k<60;++k) for (double q:{-.8,-.3,.0,.3,.8}) { const double z=(k+.5)*step; o.push_back(z+q*girthOn(w,indexAt(i,z))); } }
        // A ring where the way has turned, the girth has changed or the last is far below.
        std::sort(o.begin(),o.end()); while (o.size()>1 && o.back()>end*.97) o.pop_back(); std::vector<double> need=o; o.clear(); static constexpr double bend[]{.16,.32,.6}; const double most=std::min(level==2 ? .8 : .5,bend[level]*std::pow(c,.8))*(w.kind==Kind::liana || w.kind==Kind::prop ? .6 : r<H*.004 ? 1.7 : 1), reach=std::max(end/(level==0 ? 24 : level==1 ? 9 : 4),r*(level==0 ? 5 : 14)*c); std::size_t k=0; for (;k<need.size();++k) if (o.empty() || need[k]-o.back()>r*.05) o.push_back(need[k]);
        const auto fixed=o; o.clear(); double turned=0, girthLast=0; const int cut=stem ? 3 : 2; const auto n=int(last)*cut; std::size_t f=0; V was{}; bool begun=false; for (int j=0;j<=n;++j) { const double t=double(j)/cut, a=alongAt(i,t); while (f<fixed.size() && fixed[f]<=a) { o.push_back(fixed[f]); girthLast=girthOn(w,indexAt(i,fixed[f])); turned=0; ++f; begun=true; } if (!begun) { was=alongOn(w,t); continue; }
            const V d=alongOn(w,t); turned+=std::acos(std::clamp(dot(d,was),-1.,1.)); was=d; const double q=girthOn(w,t); const bool ahead=f<fixed.size() && fixed[f]-a<r*.3; if (!ahead && a-o.back()>q*.7 && a<end*.985 && (turned>most || (turned>.12 && (a-o.back())*turned>q*(level==0 ? 6 : 9)) || a-o.back()>reach || std::fabs(std::log(std::max(q,1e-9)/std::max(girthLast,1e-9)))>(level==0 ? .28 : .5)*c)) { o.push_back(a); girthLast=q; turned=0; } }
        while (f<fixed.size()) o.push_back(fixed[f++]); if (end-o.back()<r*.02) o.pop_back(); if (o.empty()) return false; o.push_back(end); return true;
    }
    bool footed() const { return g.wood.root!=Root::plain && g.wood.root!=Root::stilts; }

    void emit(Vertex v) { v.p.y=std::max(v.p.y,-.049*H); out.vertices.push_back(v); }
    void tube(const Plan& p) {
        const std::size_t i=p.strand; const auto& w=s.strands[i]; const int S=p.sides; const auto rows=p.rings.size(); struct Ring { std::vector<Vertex> v; double r, along; V at, d; }; std::vector<Ring> ring(rows); V x{}, dLast{};
        for (std::size_t j=0;j<rows;++j) { auto& o=ring[j]; const double t=indexAt(i,p.rings[j]); o.along=p.rings[j]; o.at=placeOn(w,t); o.d=alongOn(w,t); o.r=girthOn(w,t); if (!j) { x=std::fabs(o.d.y)>.6 ? V{1,0,0} : V{0,1,0}; } else { const V axis=cross(dLast,o.d); const double z=len(axis); if (z>1e-9) x=turn(x,axis*(1/z),std::asin(std::min(1.,z))); } x=unit(x-o.d*dot(x,o.d)); dLast=o.d; const V z=cross(o.d,x); o.v.resize(std::size_t(S+1));
            const double past=(o.along-p.from)/std::max(o.r,1e-9), flare=p.collar ? 1+.5*std::exp(-past*2.1) : 1; if (w.kind==Kind::trunk && !j) o.at.y-=std::min(o.r*.4,.02*H);
            for (int k=0;k<=S;++k) { auto& v=o.v[std::size_t(k)]; if (k==S) { o.v[0].p.y=std::max(o.v[0].p.y,-.047*H); v=o.v[0]; continue; } const double a=2*kPi*k/S; const V e=x*std::cos(a)+z*std::sin(a); v.p=o.at+e*(girth.at(i,o.r,o.at,o.d,e,o.along)*flare); v.n=e; v.top=o.d; v.p.y=std::max(v.p.y,-.047*H); } }
        // The collar: its first ring lies in the skin of the bearer, and shares its normal.
        std::vector<V> soft; if (p.collar) { const auto j=std::size_t(parent[i]); const auto& k=s.strands[j]; auto& o=ring[0]; double d2; const double t0=nearest(j,o.at,d2); const V ax=alongOn(k,t0); V N=o.at-placeOn(k,t0); N=N-ax*dot(N,ax); N=len(N)>1e-9 ? unit(N) : o.d; const double steep=std::max(.42,dot(o.d,N));
            for (int q=0;q<=S;++q) { auto& v=o.v[std::size_t(q)]; const V e=v.p-o.at, slid=e-o.d*(dot(e,N)/steep); V to=o.at+slid; const double t=nearest(j,to,d2); const V c=placeOn(k,t); const V rad=to-c; const double l=len(rad); if (l>1e-9) { const V n=rad*(1/l); const V a=alongOn(k,t); const V sq=n-a*dot(n,a); if (len(sq)>.5) { const V u=unit(sq); to=c+a*dot(rad,a)+u*(skin(j,t,u)*.975); soft.push_back(u); } else { to=c+n*std::min(l,girthOn(k,t)*.97); soft.push_back(n); } } else soft.push_back(N); v.p=to;
                // Where it lies long on the bearer the next rings lean the same way, or the skin would fold.
                const double off=dot(to-o.at,o.d); for (std::size_t h=1;h<rows && h<4;++h) { const double gone=(ring[h].along-o.along)/std::max(o.r,1e-9), shift=off*(off>0 ? .72 : .3)*std::exp(-gone*.75); ring[h].v[std::size_t(q)].p=ring[h].v[std::size_t(q)].p+o.d*shift; } } }
        // Normals of what really stands there, ribs and spread foot and all.
        for (std::size_t j=0;j<rows;++j) for (int k=0;k<S;++k) { const auto a=std::size_t((k+S-1)%S), b=std::size_t((k+1)%S), q=std::size_t(k); auto& v=ring[j].v[q]; const V round=ring[j].v[b].p-ring[j].v[a].p, on=ring[std::min(j+1,rows-1)].v[q].p-ring[j ? j-1 : 0].v[q].p; const V n=cross(round,on); const double l=len(n); if (l>1e-16) { const V m=n*(1/l); if (dot(m,v.n)>-.2) v.n=m; } }
        for (std::size_t j=0;j<rows && !soft.empty() && j<3;++j) { const double k=j==0 ? .8 : j==1 ? .28 : 0; for (int q=0;q<S;++q) ring[j].v[std::size_t(q)].n=unit(mix(ring[j].v[std::size_t(q)].n,soft[std::size_t(q)],k)); }
        // The picture: a whole number of tiles round, stepped only where a bough leaves; as many up as metres say, more on what is too thin for one tile.
        const auto whole=[&](double r) { return std::max(1,int(std::lround(2*kPi*r/tile))); }; std::size_t mid=0; while (mid+1<rows && w.kind==Kind::trunk && ring[mid].along<girth.footHigh(ring[0].r)) ++mid; int n=whole(ring[mid].r); double v=0; const auto& js=joints[i]; std::size_t next=0; int sides=S; std::uint32_t before=0; int hadSides=0;
        const auto put=[&](Ring& o, int tiles, int step) { const auto base=std::uint32_t(out.vertices.size()); double round=0; for (int k=0;k<S;++k) round+=len(o.v[std::size_t(k+1)].p-o.v[std::size_t(k)].p); double a=0; for (int k=0;k<=S;++k) { if (k) a+=len(o.v[std::size_t(k)].p-o.v[std::size_t(k-1)].p); if (k%step) continue; Vertex q=o.v[std::size_t(k)]; if (k==S) { q.n=o.v[0].n; } q.top=square(q.top,q.n); q.u=tiles*(round>0 ? a/round : 0); q.v=-v; q.open=light(q.p)*(p.collar ? 1-.42*std::exp(-(o.along-p.from)/std::max(o.r,1e-9)*1.1) : 1); q.sway=sway(q.p); q.phase=w.phase; emit(q); } return base; };
        const auto flatten=[&](Ring& o, int step) { for (int k=step;k<S;k+=2*step) { auto& q=o.v[std::size_t(k)]; const auto &a=o.v[std::size_t(k-step)], &b=o.v[std::size_t(k+step)]; q.p=mix(a.p,b.p,.5); q.n=unit(a.n+b.n); } }; int step=1; double wideAt=ring[mid].r;
        for (std::size_t j=0;j<rows;++j) { auto& o=ring[j]; if (j) { const double e=2*kPi*o.r/(n*tile); v+=(o.along-ring[j-1].along)/(tile*(e<.7 ? std::pow(std::max(e,.01)/.7,.7) : 1)); }
            const bool fewer=j>mid && j+1<rows && sides%2==0 && sides>=12 && o.r<wideAt*.62 && level<2; if (fewer) flatten(o,step); const auto base=put(o,n,step); if (j) stitch(before,base,hadSides); before=base; hadSides=sides;
            bool born=false; while (next<js.size() && js[next]<=o.along) { born=true; ++next; } const int want=whole(o.r); const bool other=j && j+1<rows && born && want!=n; if (fewer) { step*=2; sides/=2; wideAt=o.r; } if (other) n=want; if (fewer || other) { before=put(o,n,step); hadSides=sides; } }
        // The end is round: blunt under a rosette, a point elsewhere.
        const auto& o=ring[rows-1]; const double r=o.r; if (w.kind!=Kind::root || w.order==2 || w.nodes.back().at.y>0) { std::uint32_t low=before; if (level==0 && r>H*.0022) { Ring c=o; for (auto& q:c.v) { q.p=o.at+(q.p-o.at)*.68+o.d*(r*.5); q.n=unit(q.n+o.d*.9); } v+=r*.6/tile; low=put(c,n,step); stitch(before,low,sides); } const auto tip=std::uint32_t(out.vertices.size()); for (int k=0;k<sides;++k) { Vertex q=out.vertices[low+std::uint32_t(k)]; q.p=o.at+o.d*(r*.8); q.top=q.n; q.n=o.d; q.top=unit(square(q.top,o.d)); q.u+=.5*n/sides; q.v-=.5*r/tile; emit(q); } for (int k=0;k<sides;++k) tri(low+std::uint32_t(k),low+std::uint32_t(k+1),tip+std::uint32_t(k)); }
    }
    static V square(V a, V d) { const V u=a-d*dot(a,d); return len(u)>1e-6 ? unit(u) : aside(d); }
    void tri(std::uint32_t a, std::uint32_t b, std::uint32_t c) { out.index.insert(out.index.end(),{a,b,c}); }
    void stitch(std::uint32_t low, std::uint32_t high, int sides) { for (int k=0;k<sides;++k) { const auto a=low+std::uint32_t(k), b=high+std::uint32_t(k); tri(a,a+1,b); tri(b,a+1,b+1); } }

    /// A buttress: a thin board under its crest, thicker at the ground, with a fillet where it meets the stem.
    void board(std::size_t i, double c) {
        const auto& w=s.strands[i]; const int cols=level==0 ? std::max(6,int(15/c)) : level==1 ? 6 : 3; static constexpr double rows0[]{1,.62,.3,.1,.025,0}, rows1[]{1,.35,.05,0}, rows2[]{1,0}; const double* f=level==0 ? rows0 : level==1 ? rows1 : rows2; const int half=level==0 ? 5 : level==1 ? 3 : 1, m=half*2+1; const double last=double(w.nodes.size())-1, deep=std::min(.012*H,R*.3); const V in=w.nodes[0].at; const bool stem=std::hypot(in.x,in.z)<R*4 && in.y>H*.02;
        const auto at=[&](int a, int b) { const double t=last*a/cols; const V p=placeOn(w,t), d=alongOn(w,t), flat=unit(V{d.x,0,d.z}), side{-flat.z,0,flat.x}; const double r=girthOn(w,t), q=f[b<=half ? b : 2*half-b], y=mix(p.y,-deep,q), far=std::hypot(p.x-in.x,p.z-in.z); double h=q<=0 ? 0 : r*(q<.05 ? .62 : 1+.35*q)+r*.9*std::pow(q,5); if (stem && q>0) h+=R*.42*std::exp(-far/(R*.42))*(q<.05 ? .5 : 1); const double bow=r*1.1*std::sin(y/(H*.02+r*4)*1.3+w.phase*20)*(1-double(a)/cols)*q; return V{p.x,y,p.z}+side*(bow+h*(b<half ? -1 : b>half ? 1 : 0)); };
        std::vector<V> p(std::size_t((cols+1)*m)); for (int a=0;a<=cols;++a) for (int b=0;b<m;++b) p[std::size_t(a*m+b)]=at(a,b); const auto base=std::uint32_t(out.vertices.size()); std::vector<double> far(std::size_t(cols+1),0); for (int a=1;a<=cols;++a) far[std::size_t(a)]=far[std::size_t(a-1)]+std::hypot(p[std::size_t(a*m+half)].x-p[std::size_t((a-1)*m+half)].x,p[std::size_t(a*m+half)].z-p[std::size_t((a-1)*m+half)].z);
        for (int a=0;a<=cols;++a) for (int b=0;b<m;++b) { Vertex v; v.p=p[std::size_t(a*m+b)]; const V x=p[std::size_t(std::min(a+1,cols)*m+b)]-p[std::size_t(std::max(a-1,0)*m+b)], y=p[std::size_t(a*m+std::min(b+1,m-1))]-p[std::size_t(a*m+std::max(b-1,0))]; v.n=unit(cross(y,x)); const V crest=unit(p[std::size_t(std::max(a-1,0)*m+half)]-p[std::size_t(std::min(a+1,cols)*m+half)]); v.top=square(V{0,1,0}+crest*.6,v.n); v.u=far[std::size_t(a)]/tile; v.v=-v.p.y/tile; v.open=light(v.p)*mix(.62,1,smooth(0,R*1.5,far[std::size_t(a)])); v.phase=w.phase; emit(v); }
        for (int a=0;a<cols;++a) for (int b=0;b+1<m;++b) { const auto q=base+std::uint32_t(a*m+b), z=q+std::uint32_t(m); tri(q,q+1,z); tri(z,q+1,z+1); }
    }
    /// Triangles of a plan; the sides halve on the way up as in tube().
    int cost(const Plan& p) { double most=0; int n=0, sides=p.sides; const auto& w=s.strands[p.strand]; for (double a:p.rings) { const double r=girthOn(w,indexAt(p.strand,a)); most=std::max(most,r); if (level<2 && sides>=12 && sides%2==0 && r<most*.62) { sides/=2; most=r; } n+=2*sides; } return n; }
    void run(std::vector<Strand>* shoots) {
        const bool leafy=g.leaf.present; const int room=leafy ? (level==0 ? 12400 : level==1 ? 3000 : 600) : (level==0 ? 21000 : level==1 ? 5600 : 1450); static constexpr double thin[]{.0006,.0013,.0026}; const double cut=std::min({H*thin[level],level==0 ? .0105 : 1e9,R*.55});
        // Thickest first. All of them coarser until they fit; when that would show, the thinnest go.
        struct One { double r; std::size_t i; }; std::vector<One> all; std::vector<std::size_t> boards; std::vector<std::uint8_t> small(s.strands.size(),0); for (std::size_t i=0;i<s.strands.size();++i) { const auto& w=s.strands[i]; if (w.nodes.size()<2 || w.kind==Kind::beard) continue; if (w.kind==Kind::root && w.order==1) { boards.push_back(i); continue; } if (level==2 && w.kind==Kind::root && !w.order && g.wood.root!=Root::stilts) continue; double r=0; for (const auto& q:w.nodes) r=std::max(r,q.r); if (w.kind==Kind::trunk) r=1e6+r; else if (r<cut) { small[i]=1; continue; } if (w.kind==Kind::liana || w.kind==Kind::root) r*=.6; all.push_back({r,i}); }
        std::stable_sort(all.begin(),all.end(),[](const One& a, const One& b) { return a.r>b.r; }); for (const auto& a:all) findParent(a.i); std::vector<Plan> plans; static constexpr double step[]{.7,1,1.35,1.8,2.4,3.2,5,9}; double c=1; const int first=level ? 0 : 1, last=level==0 ? 4 : 5;
        for (int k=first;k<8;++k) { c=step[k]; plans.clear(); int count=int(boards.size())*(level==0 ? std::max(6,int(15/c))*20 : level==1 ? 72 : 12), over=0; for (const auto& a:all) { Plan p; if (!plan(a.i,c,p)) continue; const int n=cost(p); if (count+n>room) { ++over; if (a.r>1e5 || k<last) break; small[a.i]=1; continue; } count+=n; small[a.i]=0; plans.push_back(std::move(p)); } if (!over || (k>=last && plans.size()>=std::min(all.size(),std::size_t(g.wood.trunks)))) break; }
        for (const auto& p:plans) if (parent[p.strand]>=0) joints[std::size_t(parent[p.strand])].push_back(alongAt(std::size_t(parent[p.strand]),bornAt[p.strand])); for (auto& j:joints) std::sort(j.begin(),j.end()); for (const auto& p:plans) tube(p); for (auto i:boards) board(i,c);
        if (shoots) for (std::size_t i=0;i<small.size();++i) if (small[i]) shoots->push_back(s.strands[i]);
    }
};
}

/// The wood of one individual. Empty where the genome has none.
inline Skeleton growWood(const Genome& g, int copy) { if (!g.wood.present) { Skeleton s; s.height=std::max(g.wood.height,.01); return s; } return detail::Grower(g,copy).grow(); }
/// Its rind at a distance of kLevels. `shoots`: wood too thin for level 0 goes there.
inline void coverWood(const Genome& g, const Skeleton& s, int level, Mesh& out, std::vector<Strand>* shoots) { if (!s.strands.empty()) detail::Coverer(g,s,level,out).run(shoots); }
} // namespace aiverse::genesis::flora
