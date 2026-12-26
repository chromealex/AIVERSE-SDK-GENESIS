#pragma once
// Wheel ruts, footprints of people and of heavy animals and the craters of fallen spacecraft pressed into the ground of any body: a Surface over another Surface. The routes are lines from
// published positions (docs/lunar-sites.md); single prints and lugs are illustrative. No renderer here.
//
// A mark belongs to the route and not to the tile: on a finer step it only gains detail. What a step cannot hold is not
// pressed but darkens the ground by its share, so a route stays visible from as far as it is on photographs.
#include "Noise.h"
#include "Soil.h"
#include <cstring>
#include <memory>
#include <span>
#include <utility>
#include <vector>

namespace genesis::planet {

class Tracks final : public Surface {
public:
    enum Kind : unsigned { boots=1, lrv, lunokhod, yutu, pragyan, crater };
    /// How a kind marks the ground, metres. gauge: half the distance between the ruts, tread: half the width of one.
    struct Mark { double gauge, tread, depth, pitch; };
    static Mark mark(unsigned kind) {
        switch (kind) {
            case lrv: return {.915,.115,.013,.098};
            case lunokhod: return {.80,.15,.022,.070};
            case yutu: return {.62,.075,.013,.047};
            case pragyan: return {.29,.04,.008,.032};
            default: return {.11,.075,.018,.035};
        }
    }
    static constexpr double coarsest=4;     // metres of a step beyond which nothing is left to see

    /// Bytes of tracks.bin: sections, then kind | flags << 8 (1 starts at a lander, 2 ends under the vehicle), source, points,
    /// and latitude, longitude in 1e-7 degree; little-endian words. A crater: the ends of its longer axis in the order of flight,
    /// flag 4 for dark ejecta, and for the source its width | depth << 16 in centimetres (tools/craft/moon_craters.py). A broken file leaves the ground as it is.
    static std::unique_ptr<Surface> press(std::unique_ptr<Surface> ground, std::span<const std::uint8_t> file) {
        auto t=std::unique_ptr<Tracks>(new Tracks);
        if (!ground || !t->read(file,ground->radius())) return ground;
        t->ground_=std::move(ground);
        return t;
    }
    const Surface& ground() const { return *ground_; }
    const Surface* under() const override { return ground_.get(); }
    /// The same without a route yet, for a walker (tread()). A ground that has tracks already comes back as it is.
    static std::unique_ptr<Surface> bare(std::unique_ptr<Surface> ground) {
        if (!ground || dynamic_cast<Tracks*>(ground.get())) return ground;
        auto t=std::unique_ptr<Tracks>(new Tracks); t->ground_=std::move(ground); return t;
    }
    /// Fresh footprints: the next place of a walk, `begins` where a new one starts (after a jump). Tiles within a metre of it
    /// have to be filled again. The oldest walk goes when there are too many points.
    void tread(Vec place, bool begins) {
        const double R=radius();
        if (begins || walks_==0) {
            Section s; s.kind=boots; s.seed=0x5eedu+2654435761u*++trodden_; s.points.push_back(place); s.along.push_back(0); sections_.push_back(std::move(s)); ++walks_;
            while (walks_>64) { sections_.erase(sections_.end()-walks_); --walks_; }
            return;
        }
        Section& s=sections_.back(); const double way=length(place-s.points.back())*R; if (way<1e-3) return;
        s.points.push_back(place); s.along.push_back(s.along.back()+way);
        const Mark m=mark(boots); s.wide=m.gauge+m.tread+.12; s.whole=s.along.back(); const int last=int(s.points.size())-1;
        if (s.chunks.empty() || s.chunks.back().to-s.chunks.back().from>=32) s.chunks.push_back(bound(s,last-1,last,R)); else s.chunks.back()=bound(s,s.chunks.back().from,last,R);
        const Chunk all=bound(s,0,last,R); s.middle=all.middle; s.reach=all.reach;
        if (last>=2000) { const Vec at=place; tread(at,true); }
    }

    /// A foot as it stands on the ground, metres: a pad and digits that spread from its middle. Angles from ahead, positive outwards; hoof: it ends in one.
    struct Sole { struct Digit { double angle, length, wide; bool hoof; }; double pad=.18, area=.16, middle=0; std::vector<Digit> digits; double across=0; };      // middle: of the whole length, ahead of the middle of the pad; across: the pad lies outward by so much
    // GIVEN(trail): it walks at the weight of its own drawn body, 11.6 cubic metres of water, on dense dry sand, half of it on the fore feet, each foot down for .69 of a step; by the ground of the place.
    static const Sole& sole(bool hind) {
        static const Sole fore{.165,.160,.09,{{-.91,.22,.070,true},{-.38,.27,.075,true},{.14,.27,.075,true},{.66,.21,.066,false},{1.15,.17,.060,false}},.014},
                          back{.185,.234,.15,{{-.63,.33,.078,true},{-.24,.39,.085,true},{.14,.39,.085,true},{.52,.34,.078,true}}};      // Triceratops (tools/blender/dinos_macro.py)
        return hind ? back : fore;
    }
    /// Metres that foot goes down: the weight of the body on it and the ground under it (Soil.h).
    static double depth(bool hind, double size, double gravity=9.81, const Soil& soil=Soil::dense()) { const Sole& s=sole(hind); return soil.sinks(Soil::load(11600*size*size*size,gravity,4,.69),s.area*size*size,s.pad*size); }
    /// The print of one foot: heading from north to east, side 1 of a left foot and -1 of a right one. The ground within 1.2 m has to be filled again.
    void paw(Vec place, double heading, bool hind, int side, double size) {
        const Vec e=std::fabs(place.y)<.9999 ? normalize(cross(Vec{0,1,0},place)) : Vec{1,0,0}, n=cross(place,e), ahead=n*std::cos(heading)+e*std::sin(heading);
        paws_.push_back({place,ahead,cross(place,ahead)*double(side),size,.62*size,depth(hind,size)/size,hind,0xb0b5u+2654435761u*++trodden_}); if (paws_.size()>64) paws_.erase(paws_.begin());
    }

    /// None of them was ever here: the same step shown again must not go down into its own old print.
    void unpaw() { trodden_-=std::uint32_t(paws_.size()); paws_.clear(); }

    double trodden(Vec d, double around=0) const override {
        double most=0; for (const auto& c:paws_) if (length(d-c.middle)*radius()<c.reach+around) { if (around>0) return 1; const Vec p=(d-c.middle)*(radius()/c.size); double hoof=0; most=std::max(most,ease(outline(c,dot(p,c.ahead),dot(p,c.out),hoof)/.02+.5)); }
        return std::max(most,ground_->trodden(d,around));
    }
    /// Lumps of soil that a foot has pushed out: most at the rim, the large ones nearest.
    void boulders(const Tile& t, double least, double most, std::vector<Boulder>& out) const override {
        ground_->boulders(t,least,most,out); const double R=radius();
        for (const auto& c:paws_) {
            if (length(t.at(.5,.5)-c.middle)*R>c.reach+t.side(R)*.9) continue;
            for (std::uint32_t i=0;i<kClods;++i) {
                const auto h=Lattice::hash(i,11u,5u,c.seed), g=Lattice::hash(i,12u,5u,c.seed); const double a=(h&0xffffu)/65536.*2*kPi, big=(h>>16)/65536., far=(g&0xffffu)/65536.;
                const double r=.0032*std::pow(10.,big*std::sqrt(big))*c.size; if (r<least || r>=most) continue;
                const double x=std::cos(a), y=std::sin(a); double hoof=0, q=sole(c.hind).pad*.8; while (q<.62 && outline(c,x*q,y*q,hoof)>0) q+=.006;
                q+=-.012+.012*big-std::log(1-far*.97)*std::lerp(.085,.028,big); if (q>.6) continue;
                const Vec d=normalize(c.middle+(c.ahead*(x*q)+c.out*(y*q))*(c.size/R)); const auto on=onTile(t,d); if (on.first<0 || on.first>=1 || on.second<0 || on.second>=1) continue;
                out.push_back({d,r,height(d,std::clamp(r*.5,.003,.02)),g*2654435761u,true});
            }
        }
    }

    double radius() const override { return ground_->radius(); }
    double warmth(Vec d) const override { return ground_->warmth(d); }
    double sea() const override { return ground_->sea(); }
    double height(Vec d, double step) const override {
        return ground_->height(d,step)+pressed(d,step);
    }
    void heights(const std::array<Vec,8>& d, double step, std::array<double,8>& h) const override {
        ground_->heights(d,step,h);
        for (std::size_t i=0;i<8;++i) h[i]+=pressed(d[i],step);
    }
    /// What wheels and crashes did to the ground there, metres.
    double pressed(const Vec& d, double step) const {
        double fell=0, lift=0;
        for (const auto& c:craters_) if (length(d-c.middle)*radius()<c.reach) fell+=bowl(c,d,step).lift;
        Trod trod; for (const auto& c:paws_) if (length(d-c.middle)*radius()<c.reach) trod.add(c,pad(c,d,step)); fell+=trod.lift();
        if (step>coarsest) return fell;
        for (const auto& s:sections_) {
            if (s.chunks.empty() || length(d-s.middle)*radius()>s.reach) continue;
            Near best;
            for (const auto& c:s.chunks) if (length(d-c.middle)*radius()<=c.reach) for (int i=c.from;i<c.to;++i) approach(s,i,d,step,best);
            if (best.segment>=0) { const Print p=print(s,best,step); if (std::fabs(p.lift)>std::fabs(lift)) lift=p.lift; }
        }
        return fell+lift;
    }
    void fill(const Tile& tile, int n, double* height, Cover* cover) const override {
        ground_->fill(tile,n,height,cover);
        const double R=radius(), step=tile.side(R)/n;
        for (const auto& c:craters_) {
            if (length(tile.at(.5,.5)-c.middle)*R>c.reach+tile.side(R)*.9+4*step || step>4*c.half) continue;
            for (int j=-1;j<=n+1;++j) for (int i=-1;i<=n+1;++i) {
                const Vec d=tile.at(double(i)/n,double(j)/n); if (length(d-c.middle)*R>=c.reach) continue;
                const Print p=bowl(c,d,step); const auto at=std::size_t((j+1)*(n+3)+i+1);
                height[at]+=p.lift; tint(cover[at],p.shade);
            }
        }
        if (step>coarsest) return;
        std::vector<Trod> trod;
        for (const auto& c:paws_) {
            if (length(tile.at(.5,.5)-c.middle)*R>c.reach+tile.side(R)*.9+4*step || step>c.reach) continue; trod.resize(std::size_t(n+3)*std::size_t(n+3));
            for (int j=-1;j<=n+1;++j) for (int i=-1;i<=n+1;++i) {
                const Vec d=tile.at(double(i)/n,double(j)/n); if (length(d-c.middle)*R>=c.reach) continue;
                trod[std::size_t((j+1)*(n+3)+i+1)].add(c,pad(c,d,step));
            }
        }
        for (std::size_t i=0;i<trod.size();++i) if (trod[i].any) { height[i]+=trod[i].lift(); tint(cover[i],trod[i].shade()); }
        const Vec middle=tile.at(.5,.5); const double around=tile.side(R)*.9+4*step;
        const int w=n+3; const auto count=std::size_t(w)*std::size_t(w);
        std::vector<Near> near; std::vector<int> touched; std::vector<Print> prints;
        for (const auto& s:sections_) {
            if (s.chunks.empty() || length(middle-s.middle)*R>s.reach+around) continue;
            if (near.empty()) { near.resize(count); prints.resize(count); }
            touched.clear();
            for (const auto& c:s.chunks) {
                if (length(middle-c.middle)*R>c.reach+around) continue;
                for (int k=c.from;k<c.to;++k) {
                    // Only the points of the tile this piece can reach.
                    const auto a=onTile(tile,s.points[std::size_t(k)]), b=onTile(tile,s.points[std::size_t(k)+1]);
                    const double pad=(s.wide+step)/step*1.5+1;       // a face stretches its tiles by up to a third
                    const int i0=std::max(-1,int(std::floor(std::min(a.first,b.first)*n-pad))), i1=std::min(n+1,int(std::ceil(std::max(a.first,b.first)*n+pad)));
                    const int j0=std::max(-1,int(std::floor(std::min(a.second,b.second)*n-pad))), j1=std::min(n+1,int(std::ceil(std::max(a.second,b.second)*n+pad)));
                    for (int j=j0;j<=j1;++j) for (int i=i0;i<=i1;++i) {
                        const int at=(j+1)*w+i+1; Near& q=near[std::size_t(at)];
                        const bool fresh=q.segment<0;
                        approach(s,k,tile.at(double(i)/n,double(j)/n),step,q);
                        if (fresh && q.segment>=0) touched.push_back(at);
                    }
                }
            }
            for (const int at:touched) {
                Near& q=near[std::size_t(at)];
                const Print p=print(s,q,step);
                Print& o=prints[std::size_t(at)];
                if (std::fabs(p.lift)>std::fabs(o.lift)) o.lift=p.lift;      // the deeper mark wins where two cross
                if (std::fabs(p.shade-1)>std::fabs(o.shade-1)) o.shade=p.shade;
                q={};
            }
        }
        if (near.empty()) return;
        for (std::size_t i=0;i<count;++i) {
            height[i]+=prints[i].lift;
            tint(cover[i],prints[i].shade);
        }
    }

private:
    struct Chunk { int from=0, to=0; Vec middle; double reach=0; };
    struct Section {
        unsigned kind=0; std::uint32_t seed=0;
        double from=0, wide=0, whole=0;     // metres: where the marks start, how far they reach aside, length
        std::vector<Vec> points; std::vector<double> along;
        std::vector<Chunk> chunks; Vec middle; double reach=-1;             // -1: a walk of one place, nothing to press yet
    };
    struct Near { int segment=-1; double away=1e30, along=0, side=0; };
    struct Print { double lift=0, shade=1; };
    /// What a fall leaves. along: the way of flight, metres: half the length and the width, depth, how far anything is to be seen.
    struct Crater { Vec middle, along, side; double longer=0, half=0, depth=0, reach=0; bool dark=false; std::uint32_t seed=0; };
    std::unique_ptr<Surface> ground_;
    std::vector<Crater> craters_;
    struct Paw { Vec middle, ahead, out; double size=1, reach=0, depth=.03; bool hind=false; std::uint32_t seed=0; };      // depth: of a body of size 1
    /// Feet that stood on one place: the ground bears there what it bore the first time, so the second goes no deeper than the deeper of the two would alone. A hind foot comes down in the print of the fore one at nearly every step.
    struct Trod { double down=0, up=0, dark=1, pale=1, soft=.01; bool any=false;
        void add(const Paw& c, const Print& p) { any=true; soft=.01*c.size; down=std::min(down,p.lift); up=std::max(up,p.lift); dark=std::min(dark,p.shade); pale=std::max(pale,p.shade); }
        double lift() const { return down+up*std::max(0.,1+down/soft); }      // the rim of one is trodden down by the other
        double shade() const { return dark*pale; } };
    std::vector<Paw> paws_;                 // of paw(), the last ones
    std::vector<Section> sections_;         // the walks of tread() last
    std::ptrdiff_t walks_=0; std::uint32_t trodden_=0;

    static double ease(double t) { t=std::clamp(t,0.,1.); return t*t*(3-2*t); }
    static std::pair<double,double> onTile(const Tile& t, Vec d) {
        const Face& f=kFaces[t.face]; const double k=std::max(dot(d,f.out),1e-3), s=std::ldexp(2.0,-t.level);
        return {(std::atan(dot(d,f.across)/k)*4/kPi+1)/s-t.x,(std::atan(dot(d,f.along)/k)*4/kPi+1)/s-t.y};
    }
    /// The nearest place of the route. Counted from the point the piece begins at, so every tile gets the same bits.
    void approach(const Section& s, int k, Vec d, double step, Near& best) const {
        const double R=ground_->radius(); const Vec a=s.points[std::size_t(k)], ab=(s.points[std::size_t(k)+1]-a)*R, p=(d-a)*R;
        const double l=length(ab); if (!(l>0)) return;
        const Vec t=ab*(1/l); const double u=dot(p,t), v=dot(p,cross(a,t)), end=std::clamp(u,0.,l), away=std::hypot(u-end,v);
        if (away>=best.away || away>s.wide+step) return;
        // Past the first and the last point nothing has rolled.
        const bool out=(k==0 && u<0) || (std::size_t(k)+2==s.points.size() && u>l);
        best={k,away,s.along[std::size_t(k)]+(out ? u : end),v<0 ? -away : away};
    }
    /// Noise -1..1 that stays with the route; gone before its size falls under two steps.
    static double soil(double x, double y, double size, double step, std::uint32_t seed) {
        const double keep=ease((.5-step/size)*4); if (keep<=0) return 0;
        x/=size; y/=size; const double fx=std::floor(x), fy=std::floor(y); x-=fx; y-=fy;
        const auto at=[&](int i, int j) {
            const auto h=Lattice::hash(std::uint32_t(std::int64_t(fx)+i),std::uint32_t(std::int64_t(fy)+j),7u,seed);
            return (double(h&0xffffu)/32767.5-1)*(x-i)+(double(h>>16)/32767.5-1)*(y-j);
        };
        const double a=ease(x), b=ease(y);
        return keep*std::clamp(1.4*std::lerp(std::lerp(at(0,0),at(1,0),a),std::lerp(at(0,1),at(1,1),a),b),-1.,1.);
    }
    /// Share of a step's square that lies inside a strip `wide` across, from the distance to its edge.
    static double share(double edge, double wide, double step) { return ease(edge/std::max(step,1e-9)+.5)*std::min(1.,wide/step); }

    static void tint(Cover& o, double shade) { if (shade!=1) for (auto& c:o.color) c=std::uint8_t(std::clamp(std::lround(c*std::sqrt(shade)),0l,255l)); }     // colour is a square root
    /// A bowl with a flat floor, an uneven rim, hummocks and streaks of ejecta, more of them ahead of a grazing fall.
    Print bowl(const Crater& c, Vec d, double step) const {
        const Vec p=(d-c.middle)*radius(); const double u=dot(p,c.along), v=dot(p,c.side), x=u/c.longer, y=v/c.half, q=std::hypot(x,y);
        const double cs=q>1e-6 ? x/q : 1, sn=q>1e-6 ? y/q : 0, size=c.half*.55;
        const double r=q*(1+.07*soil(cs*1.4,sn*1.4,1,0,c.seed)+.04*soil(cs*3.4,sn*3.4,1,0,c.seed+1)), lump=soil(u,v,size,step,c.seed+2), clod=soil(u,v,size*.37,step,c.seed+3);
        const double rim=.24*c.depth, wall=std::clamp((r-.30)/.70,0.,1.), out=std::max(r-1,0.);
        const double shape=r<1 ? -c.depth+(c.depth+rim)*wall*wall*(1.55-.55*wall) : rim/((1+out)*(1+out)*(1+out))*ease((3.2-r)/1.4);
        const double rough=c.depth*(.10*lump+.05*clod)*ease((r-.25)/.4)*ease((2.6-r)/1.2);
        const double fine=ease(2-step/(c.half*.5)), seen=ease(2-step/(c.half*2));
        const double ahead=std::lerp(1.,.25+.75*ease(.5+.8*cs),std::clamp((c.longer/c.half-1)*.7,0.,1.));
        const double ray=.35+.65*ease(.5+.9*soil(cs*4.5,sn*4.5,1,0,c.seed+4)), spread=std::exp(-out/2.4)*ease((9-r)/4)*ease((r-.55)/.5)*ray*ahead;
        return {(shape+rough)*fine,1+seen*((c.dark ? -.34 : .42)*spread+.12*ease((1.25-r)/.4)*(1-ease((.8-r)/.3))-.10*ease((.7-r)/.4))};
    }

    static constexpr std::uint32_t kClods=720;
    /// Metres inside the outline of a foot of size 1, below zero outside; hoof: 1 under one.
    static double outline(const Paw& c, double u, double v, double& hoof) {
        const Sole& s=sole(c.hind); const double fold=.045; v-=s.across; double in=s.pad-std::hypot(u,v); hoof=0;
        for (const auto& t:s.digits) {
            const double x=std::cos(t.angle), y=std::sin(t.angle), k=std::clamp((u*x+v*y)/t.length,0.,1.), r=t.wide*(t.hoof ? 1.06 : 1.)-std::hypot(u-x*t.length*k,v-y*t.length*k), h=std::max(0.,fold-std::fabs(in-r))/fold;
            in=std::max(in,r)+h*h*fold*.25; if (t.hoof) hoof=std::max(hoof,ease((t.wide*1.1-std::hypot(u-x*t.length,v-y*t.length))/.03));
        }
        return in;
    }
    /// A heavy foot: the floor of the print is flat and a little deeper under the hooves, its wall crumbles, the soil it pushed out lies round it and is cracked.
    Print pad(const Paw& c, Vec d, double step) const {
        const Sole& s=sole(c.hind); const Vec p=(d-c.middle)*(radius()/c.size); const double u=dot(p,c.ahead), v=dot(p,c.out), fine=ease(2-step/(.05*c.size)); if (fine<=0) return {0,1-.25*share(s.pad-std::hypot(u,v),2*s.pad,step)};
        double hoof=0; const double in=outline(c,u,v,hoof);
        const double at=step/c.size, slump=soil(u,v,.11,at,c.seed), lump=soil(u,v,.043,at,c.seed+1), clod=soil(u,v,.018,at,c.seed+2), edge=in+.007*slump+.005*lump+.003*clod;
        const double wall=ease((edge+.004)/std::max(.017,at)), out=std::max(0.,-edge), berm=ease((.115+.03*slump-out)/.09)*(1-wall);
        const double lift=c.size*(-wall*(c.depth*(1+.10*slump)+.3*c.depth*hoof+.0035*lump+.0025*clod)+berm*(.013+.008*slump+.009*lump+.008*clod));
        return {lift*fine,1-fine*(.34*wall-.09*berm*(1+lump))};
    }

    Print print(const Section& s, const Near& q, double step) const {
        const Mark m=mark(s.kind);
        if (q.along<s.from || q.along>s.whole) return {};
        return s.kind==boots ? sole(s,m,q,step) : rut(s,m,q,step);
    }
    Print rut(const Section& s, const Mark& m, const Near& q, double step) const {
        const double v=std::fabs(q.side)-m.gauge, x=q.along, y=q.side;
        const double scale=m.tread/.115, lump=soil(x,y,.061,step,s.seed), clod=soil(x,y,.023,step,s.seed+1), slump=soil(x,y,.17,step,s.seed+2);
        const double edge=m.tread-std::fabs(v)+scale*(.010*slump+.006*lump+.0035*clod);
        const double fine=ease(2-step/m.tread);                         // the strip has two steps at least
        const double wall=ease((edge+.003)/std::max(.019,step)), dark=share(m.tread-std::fabs(v),2*m.tread,step);
        const double berm=ease((edge+.055*scale)/(.045*scale))*(1-wall);
        // Lugs press bars across the way, those of the lunar rover chevrons.
        const double held=ease((.42-step/m.pitch)*5), z=x+(s.kind==lrv ? -.49*std::fabs(v) : 0.)+.003*clod;
        const double worn=std::clamp(1-.9*std::max(0.,lump)-.7*std::max(0.,slump),.15,1.);          // slumped walls bury the bars
        const double bar=held*worn*ease((.25-std::fabs(std::remainder(z,m.pitch))/m.pitch)/.17);
        const double lift=fine*(m.depth*(-wall+.30*berm+.28*bar*wall)+.0022*clod*berm);
        return {lift,1-.30*dark*(1-.35*bar)+.08*berm*fine};
    }
    /// Prints along a walk: left and right in turn, each a little off the line.
    Print sole(const Section& s, const Mark& m, const Near& q, double step) const {
        constexpr double stride=.62, half=.165;
        const double dark=share(m.gauge+m.tread-std::fabs(q.side),2*(m.gauge+m.tread),step)*.42;     // the share of the strip the soles cover
        const double seen=ease(1.6-step/.06);
        if (seen<=0) return {0,1-.30*dark};
        Print o;
        const auto near=std::int64_t(std::floor(q.along/stride));
        for (std::int64_t i=near-1;i<=near+1;++i) {
            const auto h=Lattice::hash(std::uint32_t(i),3u,5u,s.seed);
            const double foot=i&1 ? 1 : -1, c=(double(h&255u)/255-.5), e=(double((h>>8)&255u)/255-.5), turn=foot*.12+.12*c;
            const double x=q.along-(double(i)+.5+.16*e)*stride, y=q.side-foot*m.gauge-.05*c;
            if ((double(i)+.5)*stride>s.whole-half || i<0) continue;
            const double u=x*std::cos(turn)+y*std::sin(turn), v=y*std::cos(turn)-x*std::sin(turn);
            // The outline of a sole 33 cm long, wider at the toe.
            const double width=.075+.032*u-.005*ease(1-std::fabs(u+.045)/.065), r=u>0 ? .073 : .054, a=std::fabs(u)-(half-r), b=std::fabs(v)-(width-r);
            double edge=r-std::hypot(std::max(a,0.),std::max(b,0.))-std::min(0.,std::max(a,b));
            if (edge<-.05) continue;
            const double lump=soil(u,v,.022,step,h), clod=soil(u,v,.011,step,h+1);
            edge+=.0011*clod+.0015*lump;
            const double wall=ease((edge+.001)/std::max(.006,step)), inside=ease((edge-.008)/.004);
            const double held=ease((.42-step/m.pitch)*5), bar=held*inside*ease((.137-std::fabs(u))/.008)*ease((.012-std::fabs(std::remainder(u,m.pitch)))/.009);
            const double berm=ease((edge+.031+.009*lump)/.020)*(1-wall);
            const double lift=berm*std::max(.001,.0032+.0022*lump+.0024*clod)-m.depth*wall+.0048*bar;
            if (std::fabs(lift)>std::fabs(o.lift)) o={lift,1-.45*wall+.40*bar+.10*berm};
        }
        return {o.lift*seen,std::lerp(1-.30*dark,o.shade,seen)};
    }

    bool read(std::span<const std::uint8_t> file, double R) {
        std::size_t at=0;
        const auto word=[&](std::uint32_t& v) { if (at+4>file.size()) return false; v=std::uint32_t(file[at])|std::uint32_t(file[at+1])<<8|std::uint32_t(file[at+2])<<16|std::uint32_t(file[at+3])<<24; at+=4; return true; };
        std::uint32_t count=0; if (!word(count) || count>10000) return false;
        for (std::uint32_t k=0;k<count;++k) {
            std::uint32_t head=0, source=0, points=0;
            if (!word(head) || !word(source) || !word(points) || points<2 || points>65535 || (file.size()-at)/8<points) return false;
            if ((head&255)==crater) {
                std::uint32_t w[4]; for (auto& v:w) if (!word(v)) return false;
                const auto place=[&](int i) { return direction(double(std::int32_t(w[i]))*1e-7,double(std::int32_t(w[i+1]))*1e-7); };
                const Vec a=place(0), b=place(2); Crater c; c.middle=normalize(a+b); c.longer=length(b-a)*R/2; c.half=double(source&0xffffu)/200; c.depth=double(source>>16)/100;
                if (points!=2 || !(c.longer>.05) || !(c.half>.05)) return false;
                c.along=normalize((b-a)-c.middle*dot(b-a,c.middle)); c.side=cross(c.middle,c.along); c.reach=9.5*c.longer; c.dark=(head&1024)!=0; c.seed=k*2654435761u+29;
                craters_.push_back(c); continue;
            }
            Section s; s.kind=head&255; s.seed=k*2654435761u+17;
            if (s.kind<boots || s.kind>pragyan) return false;
            for (std::uint32_t i=0;i<points;++i) {
                std::uint32_t la=0, lo=0; word(la); word(lo);
                const Vec d=direction(double(std::int32_t(la))*1e-7,double(std::int32_t(lo))*1e-7);
                if (!s.points.empty() && length(d-s.points.back())*R<1e-4) continue;
                s.along.push_back(s.points.empty() ? 0 : s.along.back()+length(d-s.points.back())*R); s.points.push_back(d);
            }
            if (s.points.size()<2) continue;
            const Mark m=mark(s.kind); s.wide=m.gauge+m.tread+.12; s.whole=s.along.back();
            if (head&256) s.from=s.kind==lunokhod ? 4.2 : s.kind==yutu ? 4 : s.kind==pragyan ? 3 : 0;    // the foot of the ramp
            const int last=int(s.points.size())-1;
            for (int i=0;i<last;i+=32) s.chunks.push_back(bound(s,i,std::min(i+32,last),R));
            const Chunk all=bound(s,0,last,R); s.middle=all.middle; s.reach=all.reach;
            sections_.push_back(std::move(s));
        }
        return at==file.size() && !(sections_.empty() && craters_.empty());
    }
    static Chunk bound(const Section& s, int from, int to, double R) {
        Vec low{2,2,2}, high{-2,-2,-2};
        for (int i=from;i<=to;++i) { const Vec p=s.points[std::size_t(i)]; low={std::min(low.x,p.x),std::min(low.y,p.y),std::min(low.z,p.z)}; high={std::max(high.x,p.x),std::max(high.y,p.y),std::max(high.z,p.z)}; }
        Chunk c{from,to,(low+high)*.5,0};
        for (int i=from;i<=to;++i) c.reach=std::max(c.reach,length(s.points[std::size_t(i)]-c.middle)*R);
        c.reach+=s.wide+coarsest; return c;
    }
};

} // namespace genesis::planet
