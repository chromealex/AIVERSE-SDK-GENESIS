#pragma once
// GENESIS, the body of a plant that its planet has chosen: from the plan of its shoot (Sprout.h) and what it weighs (Verdure.h) to the triangles and pictures of a scene.
// The twin of Skin.h of the animals. It speaks the language of Flora.h, so that Forest.h draws it as it draws any plant, but nothing is taken from Herbarium.h: no habit, no
// outline of a crown, no leaf from a list. How many axes bud, how long, at what angle, how wide a blade is and how thick a bough, all of it is in the plan.
//
// A tree has a hundred thousand leaves and more, and a card of a phone draws some thousand triangles. So what is too small for a mesh is grown all the same, leaf by leaf and at its true
// size, and painted: one picture shows so many neighbours on their piece of twig, and stands where they stand. From afar fewer are painted, each as much larger, and the green stays the same.
//
// What the plan does not say, and is put in by hand:
//   GIVEN(crook)    a way grows a little crooked, by a tenth of its length
//   GIVEN(bark)     bark is brown by its tannins; it cracks once the wood under it is wider than a hand, as dead cork cannot grow
//   GIVEN(blade)    the outline of a blade is an ellipse drawn out by its width; edges, lobes and veins are not in the genes yet
#include "FloraGrow.h"
#include "Pigment.h"
#include "Verdure.h"

namespace aiverse::genesis::shoot {
using flora::V; using flora::Dice; using flora::cross; using flora::dot; using flora::len; using flora::unit; using flora::mix; using flora::smooth; using flora::kPi;

/// Colours a planet gives its plants, linear.
struct Tint { V leaf{.05,.11,.03}, bark{.13,.085,.055}; };
inline Tint tint(const pigment::Light& l) { const auto r=pigment::of(l); return {V{double(r.leaf[0]),double(r.leaf[1]),double(r.leaf[2])}*.001,{.13,.085,.055}}; }

inline bool webbed(const sprout::Axis& a) { return a.green>.05 && a.wide>a.thick; }
/// The order of buds that holds most of the green: its leaves. What still buds from those is finer than a leaf, and not drawn.
inline int leafy(const sprout::Plan& p) { int o=p.forks-1; double most=0; for (int k=0;k<p.forks;++k) { const auto& a=p.axis[std::size_t(k)]; const double m=a.green>.05 ? a.all*a.length*std::max(.75*a.wide,a.thick) : 0; if (m>most) { most=m; o=k; } } return o; }

/// The plan in the words of the painter of leaves and rind. Its habit and outline stay empty: the wood is laid by Body.
inline flora::Genome words(const verdure::Trait& t, const Tint& c, std::uint64_t seed) {
    flora::Genome g; g.seed=seed; const auto& P=t.plan; const double R=t.foot*.5; auto& w=g.wood; w.height=std::max(t.plan.stem.length,.004); w.radius=R; w.orders=0; w.fork=0; w.flute=.15*smooth(.05,.4,R); w.root=R>.04 ? flora::Root::flare : flora::Root::plain; w.rootHigh=std::min(.2,3*R/w.height); w.rootWide=.12;
    auto& l=g.leaf; const auto& a=P.forks ? P.axis[std::size_t(leafy(P))] : P.stem; l.present=P.forks>0; l.length=std::max(.002,a.length); const double wide=a.wide/std::max(a.length,1e-6); l.width=webbed(a) ? std::clamp(wide,.012,2.) : std::clamp(a.thick/std::max(a.length,1e-6),.004,.3); l.tip=0; l.tuft=true; l.order=a.rows>.5 ? flora::Order::two_rows : flora::Order::spiral;
    l.blade=l.width<.05 ? flora::Blade::thread : l.width<.13 ? flora::Blade::ribbon : l.width<.3 ? flora::Blade::lance : flora::Blade::oval; l.veins=l.width<.13 ? flora::Veins::parallel : flora::Veins::pinnate; l.stalk=0; l.wave=.1; l.sere=0; l.droop=.3; l.curl=.1;
    // A thick leaf lets less light through and shines more; its green deepens with the nitrogen it is paid in; wax turns it grey.
    l.thick=std::clamp((a.thick-1e-4)/2e-3,0.,1.); l.shine=.6*std::exp(-a.thick/6e-4); l.gloss=std::clamp(.62-.25*t.whole.wax-.1*l.thick,.3,.8); const double deep=std::clamp(1.35-.25*a.green,.6,1.3); l.top=mix(c.leaf*deep,V{.24,.27,.24},.35*t.whole.wax); l.under=mix(l.top*1.7,V{.25,.28,.22},.15); l.vein=mix(l.top,V{.22,.26,.12},.45); l.young=mix(l.top,V{.16,.2,.05},.4);
    auto& b=g.rind; const bool green=P.stem.green>.05; const double crack=green ? 0 : smooth(.03,.16,R); b.kind=green ? flora::Bark::fleshy : crack>.3 ? flora::Bark::fissured : flora::Bark::smooth; b.rough=green ? .15 : .25+.6*crack; b.tile=std::max(.004,std::min(green ? .6 : 1.1,2*kPi*std::max(R,.0005))); const double pale=std::clamp((600-t.woodDense)/900,-.3,.6);
    b.base=green ? mix(l.top*1.1,b.base,.15) : mix(c.bark*(1+pale),V{.2,.19,.17},.35); b.deep=b.base*.35; b.patch=mix(b.base*(green ? 1.15 : 1.5),V{.27,.26,.24},green ? .06 : .4); return g;
}

/// One axis where it stands: a way of straight pieces, thinner towards its end.
struct Limb { std::vector<V> way; std::vector<double> r; V side; double length=0; std::uint64_t id=1; int order=-1, copy=0; double phase=0;
    V at(double t) const { const double q=std::clamp(t,0.,1.)*double(way.size()-1); const auto i=std::min(std::size_t(q),way.size()-2); return mix(way[i],way[i+1],q-double(i)); }
    V dir(double t) const { const auto i=std::min(std::size_t(std::clamp(t,0.,1.)*double(way.size()-1)),way.size()-2); return unit(way[i+1]-way[i]); }
    double thick(double t) const { const double q=std::clamp(t,0.,1.)*double(way.size()-1); const auto i=std::min(std::size_t(q),way.size()-2); return mix(r[i],r[i+1],q-double(i)); } };
/// Where a child sits on its parent and how it leaves it.
struct Bud { double t=0, az=0; sprout::Axis axis; std::uint64_t id=0; };

class Body {
public:
    const verdure::Trait& t; const sprout::Plan& P; flora::Genome g; std::uint64_t seed; int F; double boughR;
    Body(const verdure::Trait& trait, const Tint& c, std::uint64_t s) : t(trait), P(trait.plan), g(words(trait,c,s)), seed(s), F(trait.plan.forks ? leafy(trait.plan)+1 : 0), boughR(trait.grows[verdure::kSizes-1].bough) {}

    static std::uint64_t mixed(std::uint64_t a, std::uint64_t b) { a^=(b+1)*0x9e3779b97f4a7c15ull; a^=a>>30; a*=0xbf58476d1ce4e5b9ull; a^=a>>27; a*=0x94d049bb133111ebull; return a^(a>>31); }
    static double luck(std::uint64_t id, int k) { return double(mixed(id,std::uint64_t(k)+77)>>11)*0x1p-53; }
    const sprout::Axis& ends() const { return F ? P.axis[std::size_t(F-1)] : P.stem; }
    double many(int order) const { return order<0 ? 1 : order==0 ? sum0() : P.axis[std::size_t(order)].many; }
    double sum0() const { double s=0; for (const auto& b:P.bough) s+=b.many; return s; }
    double all(int order) const { double n=1; for (int k=0;k<=order;++k) n*=many(k); return n; }

    /// What buds from an axis. The three storeys of boughs that were judged are three places of one row that runs up the stem.
    std::vector<Bud> buds(const Limb& of) const {
        std::vector<Bud> o; const int k=of.order+1; if (k>=F) return o; double before=k ? luck(of.id,40) : luck(seed,40)+of.copy/3.;      // of three storeys with a third of a leaf each, one bears a leaf, and of three individuals each another
        const auto next=[&](double m) { const int n=int(std::floor(before+m+1e-9)-std::floor(before)); before+=m; return n; }; const double spin=2*kPi*luck(of.id,1);
        const auto turned=[&](const sprout::Axis& a, int i) { return a.rows>.5 ? (i%2)*kPi+.5*(luck(of.id,900+i)-.5) : spin+i*2.399963+.4*(luck(of.id,900+i)-.5); };
        if (k==0) {
            int i=0; for (int s=0;s<sprout::kHeights;++s) { const auto& b=P.bough[std::size_t(s)]; const int n=next(b.many); for (int j=0;j<n;++j) { const double h=std::clamp(s+(s==2 ? -.5*(n>1 ? 1-(j+.5)/n : 0) : s==0 ? .5*(j+.5)/n : (j+.5)/n-.5),0.,2.); const int lo=std::min(1,int(h)); const double f=h-lo; const auto &A=P.bough[std::size_t(lo)], &B=P.bough[std::size_t(lo+1)];
                sprout::Axis a=b; a.angle=mix(A.angle,B.angle,f); if (!webbed(A) && !webbed(B)) a.length=mix(A.length,B.length,f);      // a crown of boughs is rounded off between its storeys; blades stay as they were weighed
                o.push_back({h<1 ? mix(.12,.5,h) : mix(.5,1.,h-1),turned(a,i),a,mixed(of.id,std::uint64_t(i)+100)}); ++i; } }
            std::sort(o.begin(),o.end(),[](const Bud& a, const Bud& b) { return a.t<b.t; }); return o; }
        const auto& a=P.axis[std::size_t(k)]; const int n=std::max(1,next(a.many)); for (int i=0;i<n;++i) o.push_back({n==1 ? 1 : .25+.75*(i+.6)/n,turned(a,i),a,mixed(of.id,std::uint64_t(i)+100)}); return o; }

    Limb stem(int copy) const {
        Limb l; l.copy=copy; l.id=mixed(seed,std::uint64_t(copy)+5); l.length=std::max(P.stem.length,1e-4); l.phase=luck(l.id,2); l.side={1,0,0}; const int n=F ? 18 : 12; const double r=t.foot*.5, power=F ? .27 : .125, least=std::min(r,F>1 ? std::max(boughR,5e-4) : std::max(P.stem.thick*.5,r*.2));      // so that its wood is the .65 or .8 of a cylinder that Verdure weighs, and its tip no thicker than a bough
        V p{}, d{0,1,0}; for (int i=0;i<=n;++i) { l.way.push_back(p); l.r.push_back(std::max(least,r*std::pow(1-double(i)/n,power))); const double a=2*kPi*luck(l.id,300+i), bend=.055*luck(l.id,400+i); d=unit(d+V{std::cos(a),0,std::sin(a)}*bend+V{0,.12,0}); p=p+d*(l.length/n); } return l; }

    /// The axis that grows out of a bud. A bough is as thick as Verdure needs it, and what buds from it shares its pipes (Shinozaki et al. 1964).
    Limb limb(const Limb& of, const Bud& b) const {
        Limb l; l.id=b.id; l.order=of.order+1; l.length=b.axis.length*(.85+.3*luck(b.id,3)); l.phase=l.order ? of.phase+.08*(luck(b.id,2)-.5) : luck(b.id,2); const V d=of.dir(b.t); V x=cross(d,V{0,1,0}); x=len(x)<.15 ? unit(of.side-d*dot(of.side,d)) : unit(x); const V z=cross(x,d);
        V go=unit(d*std::cos(b.axis.angle)+(x*std::cos(b.az)+z*std::sin(b.az))*std::sin(b.axis.angle)); const V at=of.at(b.t); const bool last=l.order==F-1; l.side=x; const int n=last ? 1 : l.order==0 ? 8 : 4; const double kids=last ? 1 : many(l.order+1), r0=std::min(of.thick(b.t)*.95,l.order==0 ? std::max(boughR,5e-4) : std::max(of.r[0]/std::sqrt(std::max(many(l.order),1.)),4e-4));
        V p=at; for (int i=0;i<=n;++i) { const double q=double(i)/n; l.way.push_back(p); l.r.push_back(last ? r0 : r0*std::sqrt(std::max(1/std::max(kids,2.),1-std::max(0.,q-.25)/.75*(1-1/std::max(kids,1.))))); if (i<n) { if (i) { const double a=2*kPi*luck(l.id,300+i); const V u=flora::detail::aside(go), v=cross(go,u); go=unit(go+(u*std::cos(a)+v*std::sin(a))*.13); } p=p+go*(l.length/n); if (p.y<0) p.y=0; } }
        return l; }

    /// How high and how wide the largest of three of them stands, without its mesh: by its stem, its boughs and as much as the rest of a bough reaches on.
    struct Extent { double high=0, wide=0; };
    Extent extent() const {
        Extent e; double on=0; for (int k=1;k<F;++k) on+=.6*P.axis[std::size_t(k)].length*std::sin(std::min(P.axis[std::size_t(k)].angle,kPi/2));
        for (int copy=0;copy<3;++copy) { const Limb trunk=stem(copy); e.high=std::max(e.high,trunk.way.back().y); e.wide=std::max(e.wide,t.foot); for (const auto& b:buds(trunk)) { const auto l=limb(trunk,b); for (const V& p:l.way) { e.high=std::max(e.high,p.y); e.wide=std::max(e.wide,2*(std::hypot(p.x,p.z)+on)); } } } e.high=std::max(e.high,.004); return e; }

    // ---- pictures ------------------------------------------------------------------------------------------------------------------------------------------
    /// Which axes one card shows: `group` neighbours of an order, on their piece of the axis before. alone: single blades, every one a surface of its own.
    /// keep: from afar only so many of the cards are laid, each with blades as much larger, so that the green stays what it was.
    struct Cut { int order=0, group=1; bool alone=false; double cards=0, keep=1; double larger() const { return 1/std::sqrt(keep); } };
    Cut cut(double most) const {
        Cut c; if (!F) return c; for (int k=F-1;k>=0;--k) { const double n=all(k), here=std::max(1.,std::ceil(many(k))); c.order=k; c.group=std::max(1,int(std::ceil(n/most))); if (k && c.group>here && all(k-1)<=3000 && most*here>=n/16) c.group=int(here); c.cards=n/c.group; c.keep=k ? std::min(1.,most/c.cards) : 1; if (c.group<=here) break; }
        // A card of whole boughs is mostly air, and one of the last twigs is not.
        c.alone=c.order==F-1 && c.group==1; return c; }
    /// The piece of a parent that so many neighbours take.
    double piece(int order, int group) const { const double L=order ? P.axis[std::size_t(order-1)].length : P.stem.length; return .75*L*group/std::max(many(order),double(group)); }

    struct Picture { flora::detail::Still still; double lo=0, hi=0, wide=0, leaf=0; };
    /// half: 0, 1: the buds that lie in the plane of the picture and those across it, which hang on a card that crosses the first; -1: all.
    Picture picture(const flora::detail::Kit& k, const Cut& c, int half, int which) const {
        Picture o; const double long_=piece(c.order,c.group), many_=std::min(many(c.order),double(c.group)), leaves=c.group*all(F-1)/all(c.order); const double skip=std::max(1.,leaves/1500), larger=std::sqrt(skip)*c.larger(); long n=0;
        Limb root; root.id=mixed(seed,std::uint64_t(7000+which*10)); root.order=c.order-1; root.length=long_; root.way={{0,0,0},{0,long_,0}}; const double r=c.order==0 ? t.foot*.35 : c.order==1 ? boughR*.6 : boughR/std::sqrt(all(c.order-1)/many(0))*.6; root.r={std::max(r,4e-4),std::max(r*.8,4e-4)}; root.side={1,0,0}; if (c.order) stick(o,k,root);
        const auto& a=c.order ? P.axis[std::size_t(c.order)] : P.bough[2]; const int m=std::max(1,int(std::lround(many_))); const bool flat=a.rows>.5; int own=0;
        for (int i=0;i<m;++i) { Bud b; b.t=(i+.6)/m; b.id=mixed(root.id,std::uint64_t(i)+100); b.axis=a; const double az=flat ? (i%2)*kPi+.5*(luck(b.id,9)-.5) : i*2.399963; const bool in=std::fabs(std::cos(az))>=std::sqrt(.5); if (half>=0 && in!=(half==0)) continue; b.az=half==1 ? az-kPi/2 : az; ++own; grow(o,k,root,b,skip,larger,n); }
        if (!own) { Bud b; b.t=.6; b.id=mixed(root.id,99); b.axis=a; b.az=0; grow(o,k,root,b,skip,larger,n); }
        flora::detail::deepen(o.still,.55); for (const auto& q:o.still.pieces) { const V e=q.at+q.dir*q.long_; const double w=.5*k.form.wide*q.long_; for (const V& p:{q.at,e}) { o.lo=std::min(o.lo,p.y-w); o.hi=std::max(o.hi,p.y+w); o.wide=std::max(o.wide,std::fabs(p.x)+w); } } for (const auto& q:o.still.stalks) for (const V& p:{q.a,q.c}) { o.lo=std::min(o.lo,p.y-q.ra); o.hi=std::max(o.hi,p.y+q.ra); o.wide=std::max(o.wide,std::fabs(p.x)+q.ra); } return o; }

    // ---- the whole ----------------------------------------------------------------------------------------------------------------------------------------
    struct Card { V at, dir, side; double phase=0; int which=0; double size=1, wider=1; };
    static constexpr int kPictures=2;
    static constexpr double kCards[flora::kLevels]{1500,620,190};
    static constexpr int kPlace[flora::kLevels]{9000,2600,700};
    /// size: pixels of the atlas; the rind has half. variants: individuals. many, radius: where a scene has fewer places than there are stems, so many neighbours stand in one, so far around it.
    flora::Model model(int size, int variants, int many=1, double radius=0) const {
        many=std::max(many,1); const int fine=many>6 ? 3 : 1;
        using namespace flora; Model m; m.genome=g; detail::Kit kit(g); Atlas atlas; std::vector<Picture> drawn; Cut cuts[kLevels]; std::size_t first[kLevels]{}; const std::size_t kLeaf=0;
        if (F) {
            const bool web=webbed(ends()); (void)web; const double h=std::max(ends().length,1e-4), w=std::max(h*kit.form.wide*1.08,1e-5); atlas.cells.push_back({Cell::leaf,0,0,0,std::min(.6,.5*w/h),.5,w,h*1.02,.5,1/1.02}); drawn.emplace_back(); drawn.back().still.pieces.push_back({&kit.form,&kit.look,{0,0,0},{0,1,0},{1,0,0},{},h,0,1,0,3,0}); atlas.cells.push_back({Cell::leaf,3,0,0,std::min(.5,.35*w/h),.35,w,h*1.02,.5,1/1.02}); drawn.push_back(drawn[0]);
            for (int l=0;l<kLevels;++l) { cuts[l]=cut(std::max(4.,kCards[l]/many)); first[l]=atlas.cells.size(); if (cuts[l].alone) continue; if (l && cuts[l].order==cuts[l-1].order && cuts[l].group==cuts[l-1].group && cuts[l].keep==cuts[l-1].keep) { first[l]=first[l-1]; continue; }
                for (int q=0;q<kPictures;++q) for (int half=0;half<2;++half) { auto p=picture(kit,cuts[l],half,q); const double tall=std::max(p.hi-p.lo,1e-5)*1.02, wide=std::max(2*p.wide,1e-5)*1.02, high=l==0 ? .5 : l==1 ? .32 : .22; double u=high*wide/tall, v=high; if (u>high) { v*=high/u; u=high; } atlas.cells.push_back({Cell::sprig,q*2+half,0,0,u,v,wide,tall,.5,std::clamp((p.hi+.01*tall)/tall,.01,1.)}); drawn.push_back(std::move(p)); } } }
        if (atlas.cells.empty()) size=8; atlas.skin={Image(size,size),Image(size,size)}; for (std::size_t i=0;i<atlas.skin.relief.px.size();i+=4) { atlas.skin.relief.px[i]=atlas.skin.relief.px[i+1]=128; atlas.skin.relief.px[i+3]=200; }
        if (!atlas.cells.empty()) { detail::pack(atlas.cells,size); for (std::size_t i=0;i<atlas.cells.size();++i) { const auto& c=atlas.cells[i]; const auto px=[&](double q) { return int(std::lround(q*size)); }; detail::Canvas o(c,std::max(1,px(c.w)),std::max(1,px(c.h))); if (i==1) { std::swap(kit.look.top,kit.look.under); drawn[i].still.paint(o); std::swap(kit.look.top,kit.look.under); } else drawn[i].still.paint(o); o.hand(atlas.skin,px(c.u),px(c.v)); } }
        m.rind=paintRind(g,size/2);
        const auto stand=[&](int copy, int l, int room, Level& o, std::vector<Strand>* shoots) {
            const Limb trunk=stem(copy); Skeleton s; s.height=P.stem.length; std::vector<Card> cards; if (P.stem.length>=.05*P.bough[0].length || !F) strand(s,trunk); if (F) walk(s,trunk,cuts[l],l,cards); double wide=t.foot; for (const auto& c:cards) wide=std::max(wide,std::hypot(c.at.x,c.at.z)); s.crown=wide; if (t.foot>.08) feet(s,trunk);
            if (many>1) {      // each of a crowd is drawn coarser than one alone, and its finest twigs not at all
                const auto bulk=[](const Strand& w) { return w.nodes[0].r*w.nodes[0].r*len(w.nodes.back().at-w.nodes.front().at); }; const std::size_t most=std::size_t(std::max(1,room/(fine>1 ? 24 : 60)));
                if (s.strands.size()>most) { std::stable_sort(s.strands.begin(),s.strands.end(),[&](const auto& a, const auto& b) { return bulk(a)>bulk(b); }); s.strands.resize(most); }
                if (fine>1) for (auto& w:s.strands) if (w.nodes.size()>3) w.nodes={w.nodes.front(),w.nodes[w.nodes.size()/2],w.nodes.back()}; }
            coverWood(g,s,fine>1 ? kLevels-1 : many>1 ? std::min(l+1,kLevels-1) : l,o.rind,shoots); if (F) dress(kit,atlas,first[l]==0 ? kLeaf : first[l],cuts[l],l,cards,o.leaf,std::max(room-int(o.rind.index.size()/3),2*int(cards.size()))); };
        for (int copy=0;copy<variants;++copy) { Variant v;
            for (int l=0;l<kLevels;++l) { auto& o=v.level[l]; const int seen=many>12 ? std::max(1,many*(kLevels-l)/kLevels) : many;      // from afar a third or two of a tuft
                for (int k=0;k<seen;++k) { Level one; std::vector<Strand> thin; stand(copy+4*k,l,(many>1 ? kPlace[l]/fine : kMost[l])/seen,one,l ? nullptr : &thin); const double r=many>1 ? radius*std::sqrt((k+.5)/many) : 0, a=2.399963*k+copy, c=many>1 ? std::cos(1.7*k) : 1, e=many>1 ? std::sin(1.7*k) : 0; const V to{r*std::cos(a),0,r*std::sin(a)}; const auto turn=[&](V p) { return V{p.x*c-p.z*e,p.y,p.x*e+p.z*c}; };
                    for (const auto& [from,into]:{std::pair{&one.rind,&o.rind},std::pair{&one.leaf,&o.leaf}}) { const auto base=std::uint32_t(into->vertices.size()); for (auto q:from->vertices) { q.p=turn(q.p)+to; q.n=turn(q.n); q.top=turn(q.top); into->vertices.push_back(q); } for (const auto i:from->index) into->index.push_back(base+i); }
                    for (auto& s:thin) { for (auto& q:s.nodes) q.at=turn(q.at)+to; v.shoots.push_back(std::move(s)); } }
                if (l==0) { double top=.001, far=.001; for (const auto* x:{&o.rind,&o.leaf}) for (const auto& q:x->vertices) { top=std::max(top,q.p.y); far=std::max(far,std::hypot(q.p.x,q.p.z)); } v.height=top; v.crown=far; } }
            m.variants.push_back(std::move(v)); }
        m.leaves=std::move(atlas.skin); return m; }

private:
    void stick(Picture& o, const flora::detail::Kit& k, const Limb& l) const { const auto e=l.way.size()-1; const V bark=g.rind.base; const bool green=l.order>=0 && l.order<sprout::kForks && P.axis[std::size_t(l.order)].green>.05; o.still.stalks.push_back({l.way[0],l.way[e/2],l.way[e],l.r[0],l.r[e],green || l.r[0]<.0012 ? mix(k.look.top,bark,.4) : bark,1,l.way[0].z-1e-3}); }
    void grow(Picture& o, const flora::detail::Kit& k, const Limb& of, const Bud& b, double skip, double larger, long& n) const {
        const int order=of.order+1; if (order==F-1) { if (std::fmod(double(n++),skip)>=1) return; blade(o,k,limb(of,b),larger); return; }
        const Limb l=limb(of,b); if (l.r[0]>1e-4) stick(o,k,l); for (const auto& c:buds(l)) grow(o,k,l,c,skip,larger,n); }
    void blade(Picture& o, const flora::detail::Kit& k, const Limb& l, double larger) const {
        const V d=unit(l.way.back()-l.way[0]); const double L=l.length*larger; const auto& a=ends(); if (!webbed(a)) { const V c=a.green>.05 ? k.look.top : g.rind.base; o.still.stalks.push_back({l.way[0],mix(l.way[0],l.way.back(),.5),l.way.back(),std::max(a.thick*.5,2e-5)*larger,std::max(a.thick*.3,1e-5)*larger,c,1,l.way[0].z}); return; }
        V n=unit(V{.7*(luck(l.id,11)-.5),.7*(luck(l.id,12)-.5),1}); V s=cross(d,n); s=len(s)<.05 ? flora::detail::aside(d) : unit(s); o.still.pieces.push_back({&k.form,&k.look,l.way[0],d,s,V{0,0,-.1*L},L,.25*(luck(l.id,13)-.5),1,2*luck(l.id,14)-1,std::uint32_t(l.id),l.way[0].z+.5*d.z*L}); o.leaf+=.75*a.wide*a.length*larger*larger; }

    static void strand(flora::Skeleton& s, const Limb& l) { flora::Strand k; k.kind=l.order<0 ? flora::Kind::trunk : l.order<2 ? flora::Kind::bough : flora::Kind::twig; k.order=std::max(0,l.order+1); k.phase=l.phase-std::floor(l.phase); for (std::size_t i=0;i<l.way.size();++i) k.nodes.push_back({l.way[i],l.r[i]}); s.strands.push_back(std::move(k)); }
    /// Coarse roots leave the foot all round and dive: as many as the plan of the root says, their wood that of the stem.
    void feet(flora::Skeleton& s, const Limb& trunk) const { const double R=t.foot*.5; const int n=std::clamp(int(std::lround(P.root.many)),3,9); for (int i=0;i<n;++i) { const double a=2*kPi*(i+.5*luck(trunk.id,500+i))/n, r=R*.8/std::sqrt(double(n))*(.8+.4*luck(trunk.id,520+i)); flora::Strand k; k.kind=flora::Kind::root; k.order=0; const V o{std::cos(a),0,std::sin(a)}; for (int j=0;j<=6;++j) { const double q=j/6.; k.nodes.push_back({o*(R*(.35+3.6*q))+V{0,R*(.75*(1-q)*(1-q)-.42*q),0},r*(1-.6*q)}); } s.strands.push_back(std::move(k)); } }
    /// A blade beside the one in the picture: how much broader for its length.
    double wider(const sprout::Axis& a) const { return a.wide/std::max(a.length,1e-6)/g.leaf.width; }
    /// Boughs that are blades themselves are seen from afar if there is much of them, and few.
    bool bold(int k, int level) const { const auto &a=P.axis[std::size_t(k)], &e=ends(); return all(k)<=.5*kCards[level] && all(k)*a.length*a.wide>.1*all(F-1)*e.length*std::max(e.wide,e.thick); }
    void walk(flora::Skeleton& s, const Limb& of, const Cut& c, int level, std::vector<Card>& cards) const {
        const auto b=buds(of); const int k=of.order+1; if (b.empty()) return;
        if (k==c.order) {
            if (c.alone) { for (const auto& q:b) { if (luck(q.id,61)>=c.keep) continue; Limb l=limb(of,q); if (!webbed(q.axis)) { for (auto& e:l.r) e=std::max(q.axis.thick*.5,2e-5); l.r.back()*=.6; strand(s,l); continue; } cards.push_back({l.way[0],unit(l.way.back()-l.way[0]),{},l.phase,int(l.id&1),l.length/std::max(ends().length,1e-6)*c.larger(),wider(q.axis)}); } return; }
            for (std::size_t i=0;i<b.size();i+=std::size_t(c.group)) { if (luck(b[i].id,61)>=c.keep) continue; const std::size_t n=std::min(b.size()-i,std::size_t(c.group)); const double step=n>1 ? (b[i+n-1].t-b[i].t)/double(n-1) : 0, from=std::max(0.,b[i].t-.6*step); const V d=n>1 ? unit(of.at(b[i+n-1].t)-of.at(from)+of.dir(b[i].t)*1e-6) : of.dir(b[i].t); V x=cross(d,V{0,1,0}); x=len(x)<.15 ? unit(of.side-d*dot(of.side,d)) : unit(x);
                const auto& a=b[i].axis; if (a.rows<=.5) { const double e=2*kPi*luck(b[i].id,5); const V z=cross(x,d); x=x*std::cos(e)+z*std::sin(e); } cards.push_back({of.at(from),d,x,of.phase+.1*luck(b[i].id,6),int(b[i].id&1),std::sqrt(double(n)/c.group)*(k==0 ? a.length/std::max(P.bough[2].length,1e-6) : 1)}); } return; }
        for (const auto& q:b) { const Limb l=limb(of,q); strand(s,l); if (webbed(q.axis) && (!level || bold(k,level))) cards.push_back({l.way[0],l.dir(0),{},l.phase,-1,l.length/std::max(ends().length,1e-6),wider(q.axis)}); walk(s,l,c,level,cards); } }

    void dress(const flora::detail::Kit& kit, const flora::Atlas& a, std::size_t first, const Cut& c, int level, const std::vector<Card>& cards, flora::Mesh& out, int room) const {
        using flora::detail::Dresser; using flora::detail::Hang; Dresser o(kit,a,out,room); if (cards.empty()) return; V sum{}, lo{1e30,1e30,1e30}, hi{-1e30,-1e30,-1e30}; for (const auto& q:cards) { sum=sum+q.at; lo={std::min(lo.x,q.at.x),std::min(lo.y,q.at.y),std::min(lo.z,q.at.z)}; hi={std::max(hi.x,q.at.x),std::max(hi.y,q.at.y),std::max(hi.z,q.at.z)}; }
        o.middle=sum*(1./double(cards.size())); const V half{std::max(hi.x-lo.x,1e-6)*.5,std::max(hi.y-lo.y,1e-6)*.5,std::max(hi.z-lo.z,1e-6)*.5}, mid=(lo+hi)*.5; o.middle.y-=.4*half.y; const double own=t.grows[verdure::kSizes-1].own, soft=cards.size()>60 ? .5 : .1;
        const auto open=[&](V p) { const V q{(p.x-mid.x)/half.x,(p.y-mid.y)/half.y,(p.z-mid.z)/half.z}; const double e=std::min(1.,len(q)); return cards.size()<12 ? 1. : .25+.75*std::exp(-.5*own*(1-e)); };      // how much sky is left under so much green
        const int per=int(double(o.left)/double(cards.size())); std::size_t i=0; for (const auto& q:cards) { ++i; const double light=open(q.at), phase=q.phase-std::floor(q.phase);
            if (c.alone) { const auto& cell=a.cells[0]; V n=V{0,1,0}-q.dir*q.dir.y; if (len(n)<.25) { const V away{q.at.x+q.dir.x,0,q.at.z+q.dir.z}; n=len(away)>1e-6 ? away*-1. : V{0,0,1}; } Hang h; h.droop=.12+.35*(1-kit.l.thick); h.fold=.25*(1-kit.l.thick); h.turn=.5*(luck(seed+i,3)-.5); const bool slim=kit.form.wide<.16; const int rows=per>=48 ? 8 : per>=16 ? 4 : per>=8 ? 2 : 1, cols=per>=8 && !slim ? 2 : 1; o.strip(cell,q.at,q.dir,n,q.size,q.wider,rows,cols,h,light,phase,.1,.8,soft); continue; }
            const auto pic=q.which<0 ? 0 : first+std::size_t(q.which*2); const V x=q.side, z=cross(q.dir,x)*-1.; const int fine=per>=12 ? 2 : 1; Hang h; h.droop=0; h.fold=0; V n=cross(x,q.dir); if (n.y<0) n=n*-1.; o.strip(a.cells[pic],q.at,q.dir,n,q.size,q.wider,fine,1,h,light,phase,.12,.85,soft); V n2=x; if (n2.y<0) n2=n2*-1.; if (level<2 || per>=4) o.strip(a.cells[pic+1],q.at,q.dir,n2,q.size,1,1,1,h,light,phase,.12,.85,soft); (void)z; } }
};
} // namespace aiverse::genesis::shoot
