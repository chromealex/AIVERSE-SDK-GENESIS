#pragma once
// Ice of a planet for the ground's tiles: floes of the sea, glaciers, the crust of icy moons.
// No renderer, no allocation, eight places at once (Lanes.h). Every floe, crack and drift belongs to a wavelength and to a cell
// of the planet's lattice, never to a tile: a finer mesh only adds, and the same point asked twice gives the same bits.
//
//   sea()     floes with cliffs, leads, young grey ice, ridges, ponds of meltwater (icebergs are bodies: Iceberg.h)
//   land()    crevasses, icefalls, bands of flow, blue ice; polygons where it never thaws
//   crust()   double ridges, rafts of broken plates, frost, clear ice and dust of an icy moon
//
// Sizes are those of the Earth: floes from 10 km to a metre in falling numbers (Rothrock & Thorndike 1984), 0.1-0.6 m of ice
// above the water, ridges of 1-3 m. Where they lie is drawn; how much ice there is comes from the map.
#include "Noise.h"
#include "Tile.h"
#include <algorithm>
#include <limits>
#include <tuple>
#include <utility>

namespace genesis::planet {

/// The crust of a moon without air, 0..1 each. No spacecraft has seen one closer than some metres a pixel (Huygens on Titan apart), so
/// what is smaller is worked out: frost grows and sinters where water vapour or nitrogen settles, clear ice shows where slabs broke,
/// dust stays behind when the ice under it goes to vapour. Colours multiply that of the map.
struct CrustKind {
    double ridges=1, chaos=1;       // double ridges; rafts of broken plates
    double blocks=.6, rough=.8;     // lumps lying about; how uneven the ground is between them
    double clear=.12;               // share of clear ice without frost
    double dust=.3;                 // share under a dark crust of dust
    double pits=0;                  // bowls of ice that goes to vapour
    double pure=.6;                 // how far frost and clear ice are whiter than the map, which mixes them with what stains them
    double salt=0;                  // stains along ridges and in chaos
    double stain[3]={1,1,1}, dark[3]={.62,.57,.52};
    double cracks=0;                // share of the ridges that are open cracks instead
    double grooves=0;               // lanes of parallel grooves between older ground, as on Ganymede
    double knobs=0;                 // bright peaks that stand out of the dust, as on Callisto
    double depth=1;                 // how dark the cracks are; more under air, whose light fills the shadows
};

/// How the ice of a planet behaves. flow: 1 where glaciers creep, .22 in air too thin for meltwater; frost: 1 where the cold cracks the ground.
struct IceKind { double radius=6371000; std::uint32_t seed=1; double flow=1, frost=0; CrustKind crust{}; };

/// The ice at eight places. `up` is metres above the ground, or above the still sea.
template<class F> struct IceAt {
    F share{0.}, up{0.};    // of the place under ice, pieces too small for the mesh included
    F bare{0.};             // clear ice without snow
    F pond{0.}, young{0.};  // meltwater on it; thin grey ice between the floes
    F light{0.};            // -1 a crack, +1 a crest
    F tint{.5};             // tells one piece from another
    F away{1e6};            // metres to the nearest floe the mesh shows, 0 on it
    F pack{0.};             // 1 inside the ice fields, 0 in the open sea
    F deep{0.}, thick{0.};  // metres from the edge of the floe inwards; its height over the water with the ridges, without snow and grains
    F frost{1.}, salt{0.}, dust{0.};    // of a crust: grains of frost on it, stains, dark dust
    F ledge{.9};            // how far its foot stands out under the water, metres
};

/// Waves melt a floe at the water line, so under it stands a ledge, wider than the floe. The ground's mesh carries its upper side
/// down to kIceLedge metres; Ground::afloat() leaves the floes out of the ground, for a viewer that draws them apart,
/// and the underside is a mesh of its own (under()).
inline constexpr double kIceLedge=.5;

template<class F> class IceField : protected Lattice {
public:
    using V=Vec3<F>;

    /// The frame is the tile's own; it has to outlive this. When F holds doubles it is the empty one, the centre of the planet.
    IceField(const IceKind& kind, const Frame<F>& frame, double step) : kind_(kind), step_(step), from_(frame.plain) {
        const Vec middle=frame.middle*kind.radius;
        for (int k=0;k<3;++k) { const Vec q=turned(k,middle); const double v[3]={q.x,q.y,q.z}; for (int i=0;i<3;++i) { const int j=(i+1)%3; less_[k][i]=v[i]-v[j]; more_[k][i]=v[i]+v[j]; } }
    }

    /// P: the places, metres from the frame's middle; n: their directions. closeness: share of the sea under ice in the map.
    IceAt<F> sea(const V& P, const V& n, const F& closeness) const {
        IceAt<F> o; const F unit(1), none(0); if (!any(closeness>F(.004))) return o;
        // How closely the ice is packed: the map, torn by currents.
        V torn=P; for (int q=-2;q<5;++q) { const int k=q<0 ? sizes+2+q : q; const double w=drawn(k,2,4); if (w<=0) break; torn=torn+slope(k,torn,881u+unsigned(k))*F(wave(k)*(q<0 ? .05 : .09)*w); }
        const F edge=F(4)*closeness*(unit-closeness), tear=F(1.1)*value(sizes,torn,888)+F(1.1)*value(sizes+1,torn,889)+value(0,torn,891)+F(.75)*value(1,torn,892)+F(.6)*value(2,torn,893)+F(.52)*value(3,torn,894)+F(.45)*value(4,torn,895)+F(.36)*value(5,torn,896)+F(.26)*value(6,torn,898);
        const F c=pick(closeness>F(.004),closeness*F(1.16)+tear*(F(.13)+F(.30)*edge)-F(.07)-leads(torn,n)*F(.92),F(-1)); o.pack=smooth(0,.12,c);
        if (!any(c>F(.01)) && !any(closeness>F(.02))) return o;
        const V bent=bend(P), q=P+bent;
        // Sizes from 10 km to 2.5 m, large to small; each fills what the larger ones left. A size the mesh cannot carry enters as its mean share.
        constexpr double freeboard[7]={.52,.50,.42,.34,.26,.17,.09};
        const double foot=std::min(1.5*step_,.06);
        const F slack=mix(F(.085),F(.011),smooth(.45,1.06,c))*(unit+F(1.1)*value(3,P,897)+F(.8)*value(5,P,898)), loose=F(.42)*(unit-smooth(.75,1.05,c)), tight=smooth(.6,1,c), drift=F(.13)*(unit-smooth(.55,.85,c));
        const bool fields=any(loose>none);
        F rest(1), open(1e6), large(3), d(0), size(0), id(.5), was=fields ? value(3,torn,854) : none;
        for (int l=0;l<7;++l) {
            const int k=2+l*2; const double lam=wave(k), s=l/6., w=drawn(k,3,8); F some(0);
            if (l>1 && fields) { const F v=value(k-3,torn,853); some=loose*most(F(.25)-v-F(.6)*was,none); was=v; }       // small floes lie in fields
            const F p=smooth(lerp(.48,.12,s),lerp(.98,.56,s),c-some); if (!any(p*rest>F(.002))) continue;
            F gap=most(slack*F(lerp(1,2.2,s)),F(.0015)); const F mean=p*most(unit-gap*F(4.5),none);
            if (w<=0) { o.share+=rest*mean; rest*=unit-mean; continue; }
            const Piece v=piece(k,q,n,801u+unsigned(l),p,lerp(.035,.11,s)); gap*=mix(unit,F(.18)+F(2.6)*v.border*v.border,tight);
            const F live=p-v.id; F in=pick(live>none,v.edge-gap-F(.42)*(unit-clamp01(live*F(6))),-v.other-gap)*F(lam);
            in=least(in,open-F(std::max(lam*.012,.10)))-F(lam)*drift*fract(v.id*F(93.1));
            const F on=pick(p>none,smooth(-.6,.6,(in+F(foot))*F(1/step_)),none), first=pick(on>F(.5),pick(size>none,none,unit),none);
            size=pick(first>none,F(lam),size); d=pick(first>none,in,d); id=pick(first>none,fract(v.id*F(37.7)),id); o.up=pick(first>none,F(freeboard[l]*w)*(F(.40)+F(1.5)*id*id),o.up);     // each its own age and thickness
            { const auto closer=pick(p>none,pick(in<none,-in,open),open)<open; open=pick(closer,-in,open); large=pick(closer,F(lam),large); }
            const F m=mix(mean,on,F(w)); o.share+=rest*m; rest*=unit-m; if (!any(rest>F(.004))) break;
        }
        o.away=pick(size>none,none,open); o.tint=id; o.ledge=least(pick(size>none,size,large)*F(.13),F(1.2))*clamp(F(.7)+F(.6)*value(11,P,871)+F(.7)*value(13,P,872)+F(.3)*value(15,P,873),F(.2),F(1.5));
        const F floe=pick(size>none,unit,none);
        if (any(floe>none)) {
            const F rim=least(size*F(.022),F(.30))*(unit+F(.8)*value(16,P,855)+F(.5)*value(18,P,856));
            { const F t=clamp01((d+F(foot))/most(rim,least(F(6*step_),size*F(.12)))); o.up*=F(.04)+F(.96)*t*(F(2)-t); }      // the cliff leans over a few steps, the mesh can follow it
            { const F hump=F(.45)*value(9,q,861)+F(.35)*value(11,q,862)+F(.25)*value(13,q,863); o.up*=(F(.78)+F(.5)*smooth(none,size*F(.3),d))*(F(1)+hump*smooth(none,F(3),d)); }      // no top is flat: thicker to the middle, with old swells
            if (any(size>F(1000))) {        // leads that have frozen over
                const Piece v=piece(5,q,n,821,unit,.02); const F x=v.edge*F(wave(5)), wide=F(6)+F(30)*fract(v.border*F(7.7));
                const F on=pick(size>F(1000),pick(v.border>F(.42),v.fork*(unit-smooth(wide*F(.8),wide,x))*seen(wide),none),none);
                o.bare=on*F(.5); o.light-=on*F(.12); o.up*=unit-F(.45)*on;
            }
            if (step_<30 && any(size>F(100))) {
                const F push=pick(size>F(100),smooth(.35,.95,c),none); Piece v=piece(7,q,n,823,unit,.015);
                ridge(P,n,v.edge*F(wave(7)),F(1.2)+F(1.9)*fract(v.border*F(9.1)),4.2,smooth(.40,.62,v.border+F(.35)*value(9,P,825))*push*v.fork,o);
                if (step_<8) { v=piece(9,q,n,827,unit,.02); ridge(P,n,v.edge*F(wave(9)),F(.45)+F(.7)*fract(v.border*F(9.1)),1.6,smooth(.55,.72,v.border+F(.4)*value(11,P,829))*push*v.fork,o); }
                if (any(size>F(600)) && any(d<F(14))) ridge(P,n,d,F(1.4),3.5,pick(size>F(600),smooth(.10,.5,value(8,P,831)+F(.1))*push,none),o);
            }
            if (step_<2 && any(size>F(30))) {       // cracks of the cold
                const Piece v=piece(10,q,n,833,unit,.004); const F t=fract(v.border*F(5.3)), on=pick(size>F(30),pick(v.border>F(.45),line(v.edge*F(wave(10)),F(.02)+F(.16)*t*t)*v.fork,none),none);
                o.up-=on*o.up*F(.55); o.light-=on*F(1.1); o.bare=most(o.bare,on);
            }
            o.deep=pick(size>none,d,none); o.thick=o.up*floe; skin(P,n,F(.14)*clamp01(size*F(1/300.)),o); o.up=most(o.up,F(.02));
            o.up=least(o.up,(F(.04)+F(.96)*clamp01((d+F(foot))*F(10)))*F(.06)+most(d+F(foot),none)*F(3.5));     // a ridge at the edge slopes down to it
            if (any(size>F(30))) {          // meltwater lies in the hollows of ice near the open sea
                const F wet=F(.7)*value(11,q,842)+F(.35)*value(13,q,843)+value(9,q,841)-smooth(.45,.95,c)*F(.5)-F(.25)*value(5,P,844)-F(.2)*value(7,P,850);
                o.pond=pick(size>F(30),smooth(.27,.33,wet)*smooth(1,4,d),none); o.up=mix(o.up,most(o.up*F(.45),F(.02)),o.pond); o.light*=unit-o.pond;
            }
            o.up*=floe; o.bare*=floe; o.light*=floe; o.pond*=floe;
        }
        if (step_>20) o.light+=(clamp(tear,F(-1),F(1))*F(.26)+F(.08))*F(ramp(20,200,step_));       // fields of old and of new ice
        if (any(floe<unit)) {               // young grey ice in the leads: sheets with sharp edges, cracked again
            const F cold=smooth(.70,1,c+F(.40)*value(3,P,846)+F(.30)*value(5,P,847))*(unit-floe);
            if (any(cold>none)) {
                const double w=ramp(3,7,40/step_); o.young=cold;
                if (w>0) {
                    const Piece v=piece(10,q,n,849,cold,.02); F t=smooth(-.6,.6,(pick(v.id<cold,v.edge,-v.other)-F(.004))*F(40/step_));
                    if (step_<1.5) { const Piece u=piece(13,q,n,851,unit,.01); t*=unit-F(.8)*line(u.edge*F(5),F(.02)+F(.08)*u.border*u.border); }
                    o.young=pick(cold>none,mix(cold,t*(F(.7)+F(.3)*v.border),F(w)),none);
                }
            }
        }
        o.share=clamp01(o.share); return o;
    }

    /// Ice on land. share: of the ground under ice in the map; uphill: slope of the large relief, metres per metre, along the ground.
    IceAt<F> land(const V& P, const V& n, const F& share, const V& uphill) const {
        IceAt<F> o; const F unit(1), none(0); o.share=smooth(.40,.62,share); if (!any(o.share>none)) return o;
        const F steep=root(dot(uphill,uphill)), run=F(kind_.flow)*smooth(.003,.05,steep); const V flow=uphill*(unit/(steep+F(1e-6))), q=P+bend(P); const bool runs=any(run>none);
        F blue=smooth(.12,.5,value(3,P,861)+F(.8)*value(5,P,862)+F(.55)*value(7,P,863)+F(.4)*value(9,P,864)-F(.06)+run*F(.12));
        if (runs) for (int k=5;k<8;k+=2) { const double w=drawn(k,3,7); if (w<=0) break; const F v=stripe(k,q,flow,1.3,865u+unsigned(k)).c*run*F(w); o.up+=v*F(wave(k)*.006); o.light+=v*F(.10); blue+=v*F(.18); }
        const F rim=most(smooth(.05,.14,steep),unit-smooth(.72,.92,share)); o.bare=clamp01(blue)*F(.8)*rim;     // the calm middle of an ice sheet lies under snow, clear ice is for its slopes and rims
        if (runs) for (int k=8;k<12;k+=k==8 ? 1 : 2) {      // crevasses
            const double wide=wave(k)*.030, shown=ramp(.35,1.6,wide*1.6/step_); if (shown<=0) break;
            const F m=smooth(.02,.40,value(k-3,P,871)+F(.6)*value(k-1,P,872)+run*F(.55)-F(.22))*run; if (!any(m>none)) continue;
            const V dir=unitary(flow+cross(n,flow)*(F(.35)*value(4,P,873))); const F v=stripe(k,q,dir,1.55,875u+unsigned(k)).c, th=mix(F(1.02),F(.90),m), crack=smooth(th,th+F(.05),v)*F(shown);
            o.up-=crack*F(std::min(wide*3.2,9.))*m; o.light+=F(.12*shown)*smooth(th-F(.25),th,v)*(unit-crack)*m-crack*F(1.5); o.bare=most(o.bare,crack);
        }
        if (kind_.flow>0) if (const F fall=smooth(.16,.42,steep)*F(kind_.flow); any(fall>none)) for (int k=10;k<13;++k) {     // blocks of an icefall
            const double lam=wave(k), w=drawn(k,4,9); if (w<=0) break;
            const Piece v=piece(k,q,n,877u+unsigned(k),unit,.02); const F gap=unit-smooth(.02,.07,v.edge), lean=(v.id-F(.5))*smooth(0,.12,v.edge), on=fall*F(w);
            o.up+=(lean*F(.22)-gap*F(.20))*F(lam)*on; o.light+=((v.id-F(.5))*F(.5)-gap*F(1.1))*on; o.bare=most(o.bare,gap*on);
        }
        if (kind_.frost>0) for (int k=11;k<14;k+=2) { const double w=drawn(k,4,9)*kind_.frost; if (w<=0) break; const Piece v=piece(k,q,n,879u+unsigned(k),unit,.05); const F t=bell(v.edge*v.edge*F(260)); o.up+=(F(.35)-t)*F(wave(k)*.022*w); o.light-=t*F(.45*w); }
        skin(P,n,F(.10)-F(.10)*run+F(.9)*(unit-rim),o); o.up*=o.share; o.bare*=o.share; o.light*=o.share; return o;
    }

    /// The crust of an icy moon: double ridges along old cracks, rafts of broken plates, and over them frost, clear ice and dust.
    IceAt<F> crust(const V& P, const V& n) const { IceAt<F> o; const F near=lines(P,n,o); coat(P,n,near,o); return o; }
    /// The wide forms alone; how far they cover what is older comes back. They want doubles where the mesh is fine: see Ground::freeze.
    /// from, to: the sizes of ridges wanted; what is broken into rafts comes with the widest.
    /// As Galileo saw Europa at 9 to 26 m a pixel: ridges run for tens and hundreds of kilometres almost straight, mostly as pairs of crests
    /// with a valley between them; the later cross the earlier; plains are nothing but ridges on ridges; smooth bands opened between two
    /// halves of older ground; and in places all of it broke into rafts that drifted in a lower, lumpy, darker matrix.
    F lines(const V& P, const V& n, IceAt<F>& o, int from=0, int to=kLines) const {
        const CrustKind& c=kind_.crust; const F unit(1), none(0), half(.5); F cover(0); o.share=unit; if (idle()) return cover;
        const Broken b=broken(P,n,from==0); const V q=P+arcs(P)+b.moved;
        if (c.ridges>0) for (int k=to-1;k>=from;--k) {      // the widest are the latest
            const double lam=wave(k), wide=kHalf[k]; if (ramp(.35,1.6,lam*wide*1.6/step_)<=0) continue;
            const V at=lattice(k,q), t=turned(k,n); const auto& f=from_[std::size_t(k)];
            const F weak=value(k<3 ? sizes+k/2 : k-3,P,701u+unsigned(k))+F(.16)*value(k,P,721u+unsigned(k)), rough=value(k+2,P,741u+unsigned(k)), worn=value(k+4,P,751u+unsigned(k))+F(.6)*value(k+6,P,781u+unsigned(k));
            const F place[3]={at.x,at.y,at.z}, lean[3]={t.x,t.y,t.z};
            for (int i=0;i<3;++i) {         // one line in each layer of the lattice, across each of its axes
                const F s=root(most(unit-lean[i]*lean[i],F(.04))), fl=whole(place[i]); const Bits h=hash(cells(fl)+Bits(f.c[std::size_t(i)]),Bits(unsigned(i)),Bits(unsigned(k)),kind_.seed+761u);
                const V r=three<F>(h); const F id=one<F>(h), much=fract(id*F(37.7)), kind=unit-(unit-fract(id*F(91.3)))*F(1-c.cracks);
                // It ends by growing narrow and low, never at a cut.
                const F on=smooth(.02,.30,weak*F(i==0 ? 1.15 : i==1 ? -1.15 : .5)+(r.y-half)*F(1.1)+F(kOften[k]))*smooth(.42,.66,s)*F(c.ridges); if (!any(on>none)) continue;
                const auto band=fract(id*F(173.1))>F(k>0 && k<4 ? .82 : 2.); const F w=F(lam*wide)*(F(.45)+F(.75)*much)*(F(.35)+F(.65)*on)*(unit+F(.22)*rough)*pick(band,F(2.6),unit);
                const F d=(place[i]-fl-half-(r.x-half)*F(k<5 ? .46 : .60))*F(lam)/s, a=size(d)/w+worn*F(.06), shown=clamp01((w*F(1.5/step_)-F(.35))*F(.8));
                o.salt=o.salt-shown*on*F(kMean[k]); if (!any(a<F(3.9))) continue;
                const F high=w*F(.21)*(F(.70)+F(.6)*r.z)*(unit+F(.35)*rough+F(.22)*worn), here=smooth(1.,.82,a)*shown*smooth(0,.25,on);
                const F pair=most(least((unit-a)*F(1.72),F(.22)+F(1.86)*a),none), saw=size(fract(a*F(2.4)+F(.35)*r.z+F(.2))-half)*F(2), many=most(unit-a*a,none)*(F(.35)+F(.45)*saw), split=bell((a-F(.62))*(a-F(.62))*F(22))*F(.40)-bell(a*a*F(9))*F(.55);
                F up=pick(kind<F(.56),pair,pick(kind<F(k<5 ? .72 : .86),many,split))*high, salt=smooth(.34,.05,a)*F(.55)+(k<5 ? smooth(.45,1.02,a)*smooth(2.9,1.05,a+rough*F(.7))*smooth(.25,.75,much)*F(k<4 ? .95 : .5) : smooth(.7,1.05,a)*smooth(1.7,1.05,a)*F(.35))*smooth(0,.4,on), light=(up/(high+F(1e-3))-F(.35))*F(.55);
                if (k>0 && k<4 && any(band)) {      // a band: new ice, striped along its middle as it opened, low, with a rim
                    F stripes(0), dim(0); for (const double e : {900.,330.,120.,47.}) { const double seen=ramp(2.5,6,e/step_); if (seen<=0) break; const F x=d*F(1/e)+F(.8)*rough+r.z*F(9), v=unit-size(fract(x)-half)*F(2), tall=F(.4)+F(.6)*one<F>(hash(cells(whole(x)),h,Bits(3u),kind_.seed)); stripes+=(v*tall-F(.35))*F(e*.085*seen); dim+=(v*tall-F(.35))*F(.35*seen); }
                    const F edge=bell((a-F(.93))*(a-F(.93))*F(500))*F(55); up=pick(band,(stripes-F(25))*smooth(1.,.9,a)+edge,up); salt=pick(band,smooth(1.02,.93,a)*(F(.35)+F(.5)*much-dim*F(.5)),salt); light=pick(band,dim*smooth(1.,.9,a),light);
                }
                o.up=mix(o.up,up,here); o.salt=mix(o.salt,none,here)+salt*shown*on; o.light=mix(o.light,light,here); cover+=here*(unit-cover);
            }
        }
        if (from==0 && c.grooves>0) furrows(P,n,o,cover);
        if (from==0) {     // rafts stand higher where nothing sank, too
            o.up=mix(o.up,b.up,b.sunk)+b.lift; o.salt=mix(o.salt,b.salt,b.sunk)-b.mean; o.light=mix(o.light,b.light,b.sunk); cover+=b.sunk*(unit-cover); }
        return cover;
    }
    bool idle() const { return kind_.crust.ridges<=0 && kind_.crust.chaos<=0 && kind_.crust.grooves<=0; }
    static constexpr int kLines=10;         // sizes of ridges
    /// The first size of ridges too narrow to be worked out every `gap` metres and blended between.
    static int narrow(double gap) { int k=0; while (k<kLines && wave(k)*kHalf[k]*.45>gap*5) ++k; return k; }

    /// What lies on a crust. No wind has ever blown here: no drifts and no ripples, only hummocks, cracks of the cold, lumps thrown
    /// about, and frost that rounds everything. Below some centimetres the mesh leaves the word to the grains of the shader.
    void coat(const V& P, const V& n, const F& near, IceAt<F>& o) const {
        const CrustKind& c=kind_.crust; const F unit(1), none(0); const V near_=bend(P,9);      // no wide bends: their metres would cost the last digits of a float
        const F broken=smooth(-.10,.40,value(8,P,893)+F(.6)*value(10,P,894)+F(.35)*value(12,P,895)+near*F(.5)), uneven=(F(.35)+F(.65)*broken)*F(c.rough);
        F low(0), film(0), lag(0);
        for (int k=8;k<sizes;++k) { const double lam=wave(k), w=drawn(k,2,4); if (w<=0) break; const F v=value(k,P,951u+unsigned(k)); o.up+=v*F(lam*(k<15 ? .040 : k<18 ? .032 : .020))*uneven; if (k>9 && k<16) low+=v*F(.5); o.light+=v*F(.07);
            // Frost is left on what stands up and dust gathers below, so both follow the same waves; clear ice mixes them another way.
            const double part=1/(1+.30*std::max(0,k-9)); lag-=v*F(part); film+=v*F((k&1 ? -1.15 : 1.)*part); }
        F peak(0);
        if (c.knobs>0) for (int k=6;k<13;k+=2) {        // what is left of rims and hills: ice too steep for the dust to stay
            const double lam=wave(k), w=drawn(k,4,16)*c.knobs; if (w<=0) break;
            const F herd=smooth(.05,.40,value(k-4,P,991)+F(.6)*value(k-3,P,992)); if (!any(herd>none)) continue;
            const F t=most(value(k,P,975u+unsigned(k))+F(.40)*value(k+1,P,985u+unsigned(k))+F(.12)*value(k+3,P,993u+unsigned(k))-F(.62)+F(.42)*herd,none)*herd; if (!any(t>none)) continue;
            o.up+=t*F(lam*.36*w); peak=most(peak,smooth(.05,.34,t+F(.30)*value(k+2,P,995u+unsigned(k))*pick(t>none,unit,none))*F(w*.75)*smooth(0,.06,t));
        }
        if (c.pits>0) for (int k=9;k<17;k+=3) {         // each bowl has eaten into its neighbours: sharp rims between round floors
            const double lam=wave(k), w=drawn(k,4,9)*c.pits; if (w<=0) break;
            const F some=smooth(-.40,.05,value(k-3,P,972)); if (!any(some>none)) continue;
            const Piece v=piece(k,P+near_,n,971u+unsigned(k),unit,.03); const F floor=smooth(0,.34,v.edge);
            o.up-=floor*some*F(lam*.055*w)*(F(.6)+F(.8)*v.id); o.light+=(F(.45)-floor)*some*F(.35*w); low-=floor*some*F(.12*w);
        }
        const double seen=std::clamp(std::log2(wave(10)/step_/2)/6,0.,1.);     // fields of clear ice and of dust get their edges little by little, over six levels: at once they stood in the land as squares
        const auto part=[&](const F& v, double share) { return share<=0 ? none : mix(F(share),smooth(-.32,.32,v+F((share-.5)*1.9)),F(seen)); };
        o.dust=part(lag,c.dust); F bare=part(film-near*F(.1),c.clear);
        V lump{none,none,none}; for (int k=12;k<21;k+=3) { const double w=drawn(k,2,5); if (w<=0) break; lump=lump+slope(k,P,937u+unsigned(k))*F(wave(k)*.11*w); }     // no straight edges
        if (step_<8) for (int k=11;k<18;k+=3) {         // cracks of the cold, the ice in them is clear
            const double lam=wave(k), w=drawn(k,5,10); if (w<=0) break;
            const F here=smooth(-.15,.10,value(k-2,P,943)); if (!any(here>none)) continue;
            const Piece v=piece(k,P+near_+lump,n,941u+unsigned(k),unit,.01); const F t=fract(v.border*F(5.3)), wide=F(lam*.004)+F(lam*.012)*t*t, on=pick(v.border>F(.60),v.fork*F(w)*here*(F(.55)+F(1.2)*value(k+2,P,944)),none), cut=line(v.edge*F(lam),wide)*on;
            o.up-=cut*wide*F(.9); o.light-=cut*F(.9); bare=most(bare,cut*F(.8)); o.dust*=unit-cut*F(.7);
        }
        if (step_<4 && c.blocks>0) {
            const F heap=mix(F(.03),F(.34),broken*broken)*F(c.blocks);
            for (int k=13;k<20;++k) { const double w=drawn(k,2.5,6); if (w<=0) break; const Slab v=slabs(k,P+lump,n,895u+unsigned(k),heap,.13); const auto there=v.up>none;
                o.up+=v.up*F(wave(k)*w*(k<15 ? .55 : .75)); o.light+=pick(there,(v.id-F(.4))*F(.2*w),none); o.tint=pick(there,v.id,o.tint);
                const F face=smooth(.02,.10,v.up)*F(w); bare=mix(bare,pick(v.id>F(1-c.clear*1.6),unit,none),face*F(.8)); o.dust*=unit-face*F(k<16 ? .6 : .2); o.salt*=unit-face*F(.5); }
        }
        o.dust*=unit-peak*F(.9); o.salt*=mix(F(.85),F(.6)+F(.5)*smooth(-.4,.5,lag),F(seen)); o.bare=clamp01(bare)*(unit-o.dust); o.frost=(unit-o.bare)*(unit-o.dust);
    }

    /// Colour of the crust as a factor to that of the map, one on the whole.
    V tinge(const IceAt<F>& i) const {
        const CrustKind& c=kind_.crust; const F unit(1); const auto rgb=[](double r, double g, double b) { return V{F(r),F(g),F(b)}; };
        const V white=rgb(1,1,1), clear=rgb(.80,.89,.96), dark=rgb(c.dark[0],c.dark[1],c.dark[2]), ground=mix(mix(white,clear,i.bare),dark,i.dust), mean=mix(mix(white,clear,F(c.clear)),dark,F(c.dust));
        const V a{ground.x/mean.x,ground.y/mean.y,ground.z/mean.z}, s=mix(white,rgb(c.stain[0],c.stain[1],c.stain[2]),clamp(i.salt,F(-.4),unit)*F(c.salt)*(unit-F(.35)*i.bare));
        return V{a.x*s.x,a.y*s.y,a.z*s.z}*(unit+F(.12)*clamp01(i.light)-F(std::min(.30*c.depth,.75))*clamp01(-i.light));
    }

    /// Linear reflectance of ice or of the snow on it. tone: of the ground, about -1..1.
    static V color(const IceAt<F>& i, const F& tone) {
        const F unit(1); const auto rgb=[](double r, double g, double b) { return V{F(r),F(g),F(b)}; };
        const V clear=mix(rgb(.30,.51,.62),rgb(.50,.68,.75),clamp01(i.tint*F(.8)+tone*F(.3)));
        const V c=mix(mix(rgb(.69,.74,.79)*(unit+F(.045)*tone),clear,clamp01(i.bare)*F(.86)),rgb(.07,.27,.42),clamp01(-i.light)*F(.85))*(unit+F(.13)*clamp01(i.light));
        return mix(c,rgb(.12,.42,.50)*(unit+F(.2)*tone),i.pond*F(.75));
    }

    /// Lays sea ice on the ground of a tile. height: above the sea level, in the bed, out what the mesh shows; ground: its linear colour.
    /// Returns Cover::ice: above the water the share of clear ice without snow, below it the floating ice the mesh leaves out.
    F lay(const IceAt<F>& i, const F& tone, F& height, V& ground) const {
        const F unit(1), none(0), bed=height; const auto rgb=[](double r, double g, double b) { return V{F(r),F(g),F(b)}; };
        const F water=pick(bed<none,unit,none), floe=pick(i.away<=none,pick(i.share>=F(.5),water,none),none), thin=pick(floe>none,none,pick(i.young>F(.4),pick(bed<F(-.05),unit,none),none));
        // The ledge passes through the water line where the floe ends, however coarse the mesh is.
        const F wide=i.ledge, down=step_<.5 ? F(.015)+F(kIceLedge)*root(clamp01(i.away/wide)) : least(F(.8/std::max(.3,6*step_))*i.away,F(kIceLedge));
        const F shelf=pick(floe+thin>none,none,pick(i.away<most(wide,F(1.6*step_+std::min(1.5*step_,.06))),pick(-down>bed,water,none),none));
        height=pick(floe>none,most(i.up,F(.005)),pick(thin>none,F(.012),pick(shelf>none,-down,bed)));
        const auto choose=[&](const F& on, const V& a, const V& b) { return V{pick(on>none,a.x,b.x),pick(on>none,a.y,b.y),pick(on>none,a.z,b.z)}; };
        const V top=mix(rgb(.012,.03,.045),color(i,tone),i.share), grey=rgb(.17,.215,.25)*(F(.55)+F(.45)*i.young), ledge=mix(rgb(.42,.62,.68),rgb(.006,.05,.075),smooth(.05,.95,i.away/wide));       // sea between the floes too small to see counts too
        ground=choose(floe,top,choose(thin,grey,choose(shelf,ledge,ground)));
        return water*pick(floe>none,most(most(i.bare,i.pond),F(.02)),pick(thin>none,F(.35),most(i.share,shelf*F(.02))));
    }

    /// The underside of a floe and of its ledge. low: metres from the sea level down to it, minus; there: more than a half where it is.
    /// One step beyond the edge it goes on, so that a shader that drops there<.5 draws the edge itself and not the squares of the mesh.
    struct Under { F low, there; };
    Under under(const IceAt<F>& i) const {
        const F none(0), unit(1), half(.5), in=i.ledge-i.away, keel=F(kIceLedge)+i.thick*F(6.5);       // nine tenths of ice are under water, less the snow; ridges have keels
        const F deep=(keel-F(kIceLedge))*(unit-bell(most(i.deep,none)/most(keel*F(.6),F(.3))));
        const F have=pick(i.share>=half,unit,pick(i.away>none,unit,none));
        return {F(-kIceLedge)-pick(i.away<=none,i.ledge*F(.8)+deep,most(in,none)*F(.8)),have*clamp01(half+in*F(.25/step_))};
    }

protected:       // broken slabs of rock are pieces of a sheet too: Slabs.h
    // Of the ridges of a size: half the width of the widest, of the way to the next one; how common they are; the mean of their stains.
    static constexpr double kHalf[]={.040,.050,.060,.070,.085,.110,.130,.140,.145,.150}, kOften[]={.05,.02,-.02,-.02,.02,.16,.24,.26,.26,.26}, kMean[]={.075,.085,.10,.075,.065,.06,.05,.045,.04,.04};
    IceKind kind_; double step_;
    const std::array<typename Frame<F>::Origin,sizes+2>& from_;
    double less_[3][3], more_[3][3];    // of the middle: differences and sums of its turned axes, for the borders where the pieces change their axis

    static GENESIS_LANES F bell(const F& x) { return exp2(x*F(-1.4426950409)); }
    static GENESIS_LANES V unitary(const V& a) { return a*(F(1)/root(dot(a,a))); }
    /// 0 for waves the mesh cannot carry, 1 for those it draws in full.
    /// Long cracks through the pack, 0..1, kilometres wide where the plates of 82 km part. A mesh too coarse for them has them wider and paler.
    F leads(const V& P, const V& n) const {
        F o(0);
        for (int q=0;q<3;++q) {
            const int k=q ? 2*q-1 : sizes+1; const double lam=wave(k), wide=lam*(q ? .010 : .016), shown=std::max(wide,step_*1.3), pale=wide/shown; if (pale<.06) continue;
            const Piece v=piece(k,P,n,861u+unsigned(q),F(1),.02); const F half=most(F(wide)*(F(.35)+F(.9)*fract(v.border*F(17.3)))*clamp(F(.9)+F(1.7)*value(3,P,865)+F(1.2)*value(5,P,866)+F(.7)*value(7,P,867),F(.12),F(2)),F(step_*1.3));      // no two banks run alike
            o=most(o,pick(v.border>F(.40),(F(1)-smooth(half*F(.5),half,v.edge*F(lam)))*smooth(0,.3,v.fork)*F(std::sqrt(pale)),F(0)));
        }
        return o;
    }
    double drawn(int k, double a, double b) const { return ramp(a,b,wave(k)/step_); }
    /// A thing narrower than a step fades out of the ground.
    F seen(const F& size) const { return smooth(.35,1.6,size*F(1/step_)); }
    /// A line of width w at d metres, never thinner than the mesh.
    F line(const F& d, const F& w) const { const F q=most(w,F(step_*.8)); return bell(d*d/(q*q))*least(F(1),w/q); }
    GENESIS_LANES V lattice(int k, const V& P) const { return Lattice::lattice<F>(from_[std::size_t(k)],k,P); }
    F value(int k, const V& P, std::uint32_t s) const { const double w=drawn(k,2,4); return w<=0 ? F(0) : noise<false>(from_[std::size_t(k)].c,lattice(k,P),kind_.seed+s).v*F(w); }
    V slope(int k, const V& P, std::uint32_t s) const { return back(k,noise<true>(from_[std::size_t(k)].c,lattice(k,P),kind_.seed+s).d); }
    Stripes<F> stripe(int k, const V& P, const V& dir, double often, std::uint32_t s) const { return stripes(from_[std::size_t(k)].c,lattice(k,P),turned(k,dir),often,kind_.seed+s); }

    /// The piece of a broken sheet a place belongs to. The pieces are flat: seen along the axis of the lattice nearest to the
    /// zenith, 9 neighbours to look at instead of 27; where that axis changes runs a wavy border like any other.
    struct Piece {
        F edge;         // way to its border, in cells; zero or less is outside
        F other;        // way to the nearest piece that is kept
        F id;           // its hash
        F border;       // hash of the nearest border, the same from both sides
        F fork;         // 0 where a third piece is as near as the second: what differs from border to border has to end there, or it stands as a wall
        F x, y;         // from the place to the piece's middle, in cells
    };
    Piece piece(int k, const V& P, const V& n, std::uint32_t s, const F& keep, double round, int reach=1) const {
        const double lam=wave(k); s+=kind_.seed; const V t=turned(k,n), at=lattice(k,P), p=turned(k,P); const F none(0), unit(1);
        // |a|-|b| for each pair of axes, exact near zero, where the choice between them turns.
        const F a[3]={p.x,p.y,p.z}; F gap[3];
        const auto pairs=[&](const V& push) { const F w[3]={push.x,push.y,push.z}; for (int i=0;i<3;++i) { const int j=(i+1)%3; const F l=F(less_[k%3][i])+(a[i]+w[i]-a[j]-w[j]), m=F(more_[k%3][i])+(a[i]+w[i]+a[j]+w[j]); const F far=least(planet::size(l),planet::size(m)); gap[i]=pick(l*m<none,-far,far); } };
        const auto lead=[&](const F& x, const F& y, const F& z) { return most(least(x,-z),most(least(y,-x),least(z,-y))); };      // how far the greatest axis is ahead
        pairs({none,none,none}); F seam=lead(gap[0],gap[1],gap[2])*F(.707);
        if (any(seam<F(lam*.8))) { const V d=noise<true>(from_[std::size_t(k)].c,at,s+77u).d; const F on=pick(seam<F(lam*.8),F(.1*lam),none); pairs(d*on); seam=lead(gap[0],gap[1],gap[2])*F(.707); }
        const auto ax=gap[0]>=none, ay=gap[1]>=none, az=gap[2]>=none;       // x>=y, y>=z, z>=x
        const auto choose=[&](const auto& x, const auto& y, const auto& z) { return pick(ax,pick(az,z,x),pick(ay,y,z)); };       // the greatest axis gives x, y or z
        const V fl{whole(at.x),whole(at.y),whole(at.z)}, w=at-fl; const auto& o=from_[std::size_t(k)];
        const Bits X=cells(fl.x)+Bits(o.c[0]), Y=cells(fl.y)+Bits(o.c[1]), Z=cells(fl.z)+Bits(o.c[2]);
        const auto bits=[&](const Bits& x, const Bits& y, const Bits& z) { Bits r; for (int i=0;i<kLanes;++i) r[i]=ax[i] ? az[i] ? z[i] : x[i] : ay[i] ? y[i] : z[i]; return r; };
        const Bits iu=bits(Y,Z,X), iv=bits(Z,X,Y), which=bits(Bits(0u),Bits(1u),Bits(2u)), ten(1023u);
        const F wu=choose(w.y,w.z,w.x), wv=choose(w.z,w.x,w.y), nu=choose(t.y,t.z,t.x), nv=choose(t.z,t.x,t.y), spread(.72/1023), first(.14);
        const bool shared=alike(which) && alike(iu) && alike(iv);
        F best(99), bx(0), by(0), ox(0), oy(0); Bits ih(0u);
        const auto seat=[&](const F& x, const F& y, F& cx, F& cy) { const Bits a=iu+cells(x), b=iv+cells(y), h=shared && alike(a) && alike(b) ? Bits(hash(a.v[0],b.v[0],which.v[0],s)) : hash(a,b,which,s); cx=x+first-wu+number<F>(h&ten)*spread; cy=y+first-wv+number<F>((h>>10)&ten)*spread; return h; };
        for (int y=-1;y<2;++y) for (int x=-1;x<2;++x) {
            F cx, cy; const Bits h=seat(F(double(x)),F(double(y)),cx,cy); const F d=cx*cx+cy*cy; const auto near=d<best;
            best=pick(near,d,best); bx=pick(near,F(double(x)),bx); by=pick(near,F(double(y)),by); ox=pick(near,cx,ox); oy=pick(near,cy,oy); for (int i=0;i<kLanes;++i) ih[i]=near[i] ? h[i] : ih[i];
        }
        F d1(9), d2(9), near(9), next(9); Bits with(0u); const F half(.5), soft(.5/round);
        for (int y=-reach;y<=reach;++y) for (int x=-reach;x<=reach;++x) {
            if (!x && !y) continue;
            F cx, cy; const Bits h=seat(bx+F(double(x)),by+F(double(y)),cx,cy);
            const F ex=cx-ox, ey=cy-oy, l2=ex*ex+ey*ey, lean=ex*nu+ey*nv, d=((cx+ox)*ex+(cy+oy)*ey)*half/root(most(l2-lean*lean,l2*F(.08))), d0=cx*cx+cy*cy;
            const auto closer=d0<near; next=pick(closer,near,least(next,d0)); near=pick(closer,d0,near); for (int i=0;i<kLanes;++i) with[i]=closer[i] ? h[i] : with[i];
            const F j=clamp01(half+(d-d1)*soft); d1=mix(d,d1,j)-F(round)*j*(unit-j); d2=pick(one<F>(h)<keep,least(d2,d),d2);
        }
        seam=most(seam*F(1/lam),none);
        return {most(least(d1,seam),none),least(d2,seam),one<F>(ih),one<F>(ih+with),smooth(0,.09,next-near)*smooth(0,.25,seam),ox,oy};
    }

    /// Broken slabs lying across each other: height in cells, and which one. worn: how wide their edges have rounded off, cells.
    struct Slab { F up, id; };
    Slab slabs(int k, const V& P, const V& up, std::uint32_t s, const F& keep, double worn=.022) const {
        const F none(0), half(.5), unit(1); s+=kind_.seed; Slab best{none,none}; if (!any(keep>none)) return best;
        const V f=lattice(k,P)-V{half,half,half}, fl{whole(f.x),whole(f.y),whole(f.z)}, w=f-fl, n=turned(k,up); const auto& o=from_[std::size_t(k)];
        const Bits x=cells(fl.x)+Bits(o.c[0]), y=cells(fl.y)+Bits(o.c[1]), z=cells(fl.z)+Bits(o.c[2]);
        for (unsigned j=0;j<8;++j) {
            const Bits h=hash(x+Bits(j&1),y+Bits((j>>1)&1),z+Bits(j>>2),s); const F id=one<F>(h); if (!any(id<keep)) continue;
            const V r=three<F>(h); const F q(.6); V c{F(double(j&1))+(r.x-half)*q-w.x,F(double((j>>1)&1))+(r.y-half)*q-w.y,F(double(j>>2))+(r.z-half)*q-w.z};
            const F off=dot(c,n), aside=planet::size(off); c=c-n*off; V e{r.y-half,r.z-half,r.x-half}; e=unitary(e-n*dot(e,n)+V{F(1e-4),F(2e-4),none});
            const F b=dot(c,cross(n,e)), t=fract(id*F(71.3)), u=fract(id*F(31.7)), a=dot(c,e)+b*(t-half)*half;
            const F d=most(most(planet::size(a)-(F(.24)+F(.20)*t),planet::size(b)-(F(.15)+F(.17)*u)),(planet::size(a)+planet::size(b)-F(.46)-F(.1)*u)*F(.75));
            const F high=most((F(.10)+F(.20)*r.x+a*(F(.25)+F(.7)*r.y)+b*(r.z-half)*half)*smooth(.45,.33,aside),F(.02))*smooth(0,-worn,d)*smooth(none,F(.10)*keep+F(.004),keep-id)*pick(aside<F(.45),unit,none);
            const auto over=high>best.up; best.up=pick(over,high,best.up); best.id=pick(over,fract(id*F(17.9)),best.id);
        }
        return best;
    }

    /// Bends the borders of all pieces, so that they are not straight.
    V bend(const V& P, int from=3) const { V w{F(0),F(0),F(0)}; for (int k=from;k<19;k+=3) { const double on=drawn(k,6,14); if (on<=0) break; w=w+slope(k,P,901u+unsigned(k))*F(wave(k)*(k<13 ? .040 : .026)*on); } return w; }

    /// Long arcs of the lines of a crust: the ice cracked along the pull of the tide, which turns from place to place.
    V arcs(const V& P) const { V w{F(0),F(0),F(0)}; for (const auto& [k,much] : {std::pair{sizes+1,.075},{0,.050},{2,.034},{4,.020},{6,.014},{8,.010}}) { const double on=drawn(k,3,7); if (on<=0) break; w=w+slope(k,P,905u+unsigned(k))*F(wave(k)*much*on); } return w; }

    /// Lanes tens of kilometres wide where the ice was pulled apart: each has its own direction, and blocks tilted side by side within it.
    void furrows(const V& P, const V& n, IceAt<F>& o, F& cover) const {
        const double w=drawn(1,8,16); if (w<=0) return;
        const F unit(1), none(0), half(.5); const V q=P+bend(P,1)*F(1.3); const Piece v=piece(0,q,n,801u,unit,.02,2);
        const F mine=pick(v.id<F(.66*kind_.crust.grooves),smooth(.004,.035,v.edge),none)*F(w); if (!any(mine>none)) return;
        const F turn_=fract(v.id*F(57.3)), axis=fract(v.id*F(311.7)); const V r=P+arcs(P);
        for (int k=3;k<5;++k) {
            const F here=mine*pick(turn_<half,F(k==3 ? 1. : 0.),F(k==4 ? 1. : 0.)); if (!any(here>none)) continue;
            const V at=lattice(k,r), t=turned(k,n); const auto pickAxis=[&](const V& a) { return pick(axis<F(.34),a.x,pick(axis<F(.67),a.y,a.z)); };
            const F x=pickAxis(at), lean=pickAxis(t), flat=smooth(.45,.70,root(most(unit-lean*lean,none))); const auto& f=from_[std::size_t(k)];
            const F high=here*flat*(F(.75)+F(.5)*value(1,P,803)), old=here*flat*half; o.up*=unit-old; o.salt*=unit-old; o.light*=unit-old; cover+=old*(unit-cover);     // half of what was there is torn up
            for (const auto& [many,tall] : {std::pair{1,.050},{3,.050},{8,.050},{23,.045}}) {
                const double lam=wave(k)/many, seen=ramp(2.5,6,lam/step_); if (seen<=0) break;
                // Tilted blocks: one side long, one steep; none is as high as its neighbour.
                const F y=x*F(double(many)), fl=whole(y); const Bits b=cells(fl), h=hash(pick(axis<F(.34),Bits(f.c[0]*unsigned(many)),pick(axis<F(.67),Bits(f.c[1]*unsigned(many)),Bits(f.c[2]*unsigned(many))))+b,Bits(unsigned(k)),Bits(unsigned(many)),kind_.seed+805u);
                const F u=y-fl, e=one<F>(h), top=F(.42)+F(.36)*e, form=pick(u<top,u/top,(unit-u)/(unit-top)), round=form*form*(F(3)-F(2)*form);
                o.up+=(round*(F(.35)+F(.9)*fract(e*F(7.7)))-F(.40))*high*F(lam*tall*seen); o.light+=(round-half)*high*F(.42*seen);
            }
        }
    }

    /// Where the crust broke into rafts. sunk: 1 in the lumpy matrix between them, which lies lower; moved: how far the raft drifted.
    struct Broken { F sunk{0.}, up{0.}, lift{0.}, light{0.}, salt{0.}, mean{0.}; V moved{F(0.),F(0.),F(0.)}; };
    Broken broken(const V& P, const V& n, bool all) const {
        Broken b; const F unit(1), none(0), half(.5); const double c=kind_.crust.chaos, on=drawn(3,4,10); if (c<=0 || on<=0) return b;
        const F deep=value(0,P,881)+F(.7)*value(1,P,882)+F(.28)*value(3,P,883)+F(.07)*value(5,P,884)-F(.21+.35*(1-c)); if (!any(deep>none)) return b;
        const V q=P+bend(P,4)*F(1.6); const F in=smooth(0,.022,deep)*F(on), far=smooth(.02,.30,deep);
        F raft(0), taken(0), beside(0);         // around a wide raft first the small ones end, then their way changes to its own, all under the matrix
        for (const auto& [k,keep,gap] : {std::tuple{3,.62,.055},{5,.42,.10}}) {
            const double w=drawn(k,4,9); if (w<=0) break; const Piece v=piece(k,q,n,885u+unsigned(k),F(keep),.03,2); const F mine=pick(v.id<F(keep),unit,none), body=smooth(gap,gap*2.0,v.edge)*mine*(unit-taken)*F(w), h1=fract(v.id*F(57.3)), h2=fract(v.id*F(171.9)), h3=fract(v.id*F(311.7));
            b.moved=b.moved+V{h1-half,h2-half,h3-half}*(F(wave(k)*.9)*far*mine*smooth(gap*.8,gap,v.edge)*(unit-beside));
            b.lift+=body*F(wave(k))*((h1-F(.3))*F(k==3 ? .014 : .010)+(v.x*(h2-half)+v.y*(h3-half))*F(.040))*far; raft=most(raft,body); taken=most(taken,mine*smooth(gap*.05,gap*.40,v.edge)); beside=most(beside,mine*smooth(gap*.42,gap*.75,v.edge));
        }
        b.sunk=in*(unit-raft); b.mean=in*F(.30); if (!all || !any(b.sunk>none)) return b;
        F lumps(0); for (int k=5;k<10;++k) { const double w=drawn(k,2.5,5); if (w<=0) break; const F v=value(k,q,711u+unsigned(k)); lumps+=(size(v)*F(-1.6)+F(.42))*F(wave(k)*(k<7 ? .075 : .050)*w); b.light+=v*F(.12*w); }
        b.up=lumps-F(60); b.salt=F(.85)-smooth(0,34,lumps)*F(.5); b.light=b.light-F(.10); return b;
    }

    /// The skin of old ice and snow: drifts along the wind, sastrugi, crust, grains.
    void skin(const V& P, const V& n, const F& deep, IceAt<F>& o) const {
        const F unit(1); const V wind=cross(n,V{F(.31),F(.2),F(.93)}), side=unitary(cross(n,wind)+n*F(1e-5));
        const F ten=value(10,P,922), drift=value(8,P,921)+F(.6)*ten+F(.45)*value(12,P,923), bare=smooth(.10,.42,drift-deep+F(.15)*value(14,P,924));
        o.bare=most(o.bare,bare); const F snow=unit-bare*F(.85), on=mix(F(.25),unit,smooth(-.25,.35,value(10,P,941)+F(.6)*value(13,P,942)+F(.1)));
        for (int k=11;k<18;k+=k<13 ? 2 : 1) {
            const double lam=wave(k), w=drawn(k,2.4,5); if (w<=0) break;
            const auto st=stripe(k,P,side,k<13 ? .9 : 1.25,930u+unsigned(k)); F c=st.c*F(.5)+F(.5); c=(c*c+smooth(.15,.95,c)*(F(.75)+F(.25)*st.s))*F(.5);
            o.up+=F(lam*(k<13 ? .011 : .020)*w)*snow*on*(c-F(.3)); o.light+=(c-F(.45))*F(.30*w)*snow*on;
        }
        for (int k=15;k<sizes;++k) { const double lam=wave(k), w=drawn(k,2,4); if (w<=0) break; const F v=value(k,P,951u+unsigned(k)); o.up+=v*F(lam*(k<21 ? .022 : .10))*mix(unit,F(.16),bare); o.light+=v*F(.18)*snow; }
    }

    /// A pressure ridge at d metres from its line: a low swell of snow with a wall of slabs on it.
    void ridge(const V& P, const V& n, const F& d, const F& high, double wide, const F& much, IceAt<F>& o) const {
        const F none(0), unit(1), on=pick(d<F(wide*4),much,none); const double shown=ramp(.35,1.6,wide*1.4/step_); if (shown<=0 || !any(on>none)) return;
        const F x=d*F(1/wide), body=bell(x*x), swell=most(bell(x*F(1/1.7))-F(.096),none);
        o.up+=high*on*F(shown)*(body*F(.42)+swell*F(.18)); o.bare*=unit-swell*on; o.light+=body*on*F(.22*shown);
        const F heap=on*bell(x*x*F(1/1.7)); if (!any(heap>F(.004))) return;
        for (int k=13;k<17;++k) {
            const double lam=wave(k), w=drawn(k,2.5,6); if (w<=0) break;
            const Slab q=slabs(k,P,n,961u+unsigned(k),heap*F(k<14 ? .62 : .9)); const auto there=q.up>none;
            o.up+=q.up*F(lam*w)*least(unit,high*F(.55)); o.tint=pick(there,mix(o.tint,q.id,F(w)),o.tint); o.light+=pick(there,(q.id-F(.35))*F(.5*w),heap*F(-.16*w)); o.bare=pick(q.id>F(.66),most(o.bare,F(.75*w)),o.bare);
        }
    }
};

} // namespace genesis::planet
