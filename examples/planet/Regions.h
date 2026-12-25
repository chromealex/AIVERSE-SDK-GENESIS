#pragma once
// The land a famous place belongs to. A canyon is never alone: a whole plateau is cut by its river, by the brooks that run to it and by those that run
// to them; a table mountain is the last of thousands, a white pan one of a chain. Vistas.h composes the places, here are the hundreds of kilometres
// of the same relief round them, made of the same rock and in the same colours, so that a place has no neighbour that is not its kin.
//
//   canyons   a plateau with a net of valleys of four orders; each is cut the deeper the nearer it comes to the one it runs to; hard and soft beds
//   tables    what is left of such a plateau: table mountains and pillars, close together here, far apart there
//   badlands  clay in painted beds that every rain cuts
//   karst     limestone towers in families, on land and in shallow sea
//   salt      white pans in the hollows of a dry plain, large ones and strings of small ones
//   alps      mountains between valleys of four orders: every point lies as high as the way up from the nearest brook lets it
//
// Where they lie: fields as wide as provinces, the same that Vistas.h asks before it puts a place anywhere, and the surroundings of each place.
// Everything is worked out from the direction alone with noise in space, so there is no seam and no middle; `step` only says what a mesh can carry.
// Lengths are metres. No renderer here.
#include "Ground.h"
#include "Rivers.h"
#include "Turbid.h"
#include <functional>
#include <unordered_map>
#include <vector>

namespace genesis::planet {

class Regions : private Waves {
public:
    enum Kind : std::uint8_t { Canyons, Tables, Badlands, Karst, Salt, Alps, kKinds };
    /// What a place asks of the land round it.
    struct Anchor { Vec at; Kind kind=Canyons; double far=0, much=1; Vec ahead, aside; bool gap=false; double reach=0; };      // far: nothing beyond; gap: only a free view ahead; reach: of the place itself, which has its own water
    struct Land {
        double h=0, own=0;                           // the height; how much of the region is here, 0..1
        double beds=0, salt=0, bare=0;               // naked beds of rock; a crust of salt; rock whatever the slope
        double brink=-1e9, bed=0, fast=0; Vec along;         // near a river: its level, the ground under it; which way it runs
        double sands=0, ice=0;                       // gravel and sand in which a river seeps away; a river that has frozen
        double lift=0, warm=10;                      // metres over the ground that was, degrees there
        Kind kind=Canyons;
    };
    static constexpr double kCoarse=6000;            // a mesh of wider steps shows nothing of them

    explicit Regions(const Ground& ground) : ground_(ground), R_(ground.radius()), seed_(std::uint32_t(ground.planet().seed^(ground.planet().seed>>32))) {
        const Look& l=ground.planet(); high_=std::clamp(std::pow(std::max(l.gravityG,.05),-.5),.6,1.7); alive_=l.pressurePa>2000 && !l.flows && l.vistas.find("melt")==std::string::npos; gorged_=l.vistas.find("gorges")!=std::string::npos; ranged_=l.vistas.find("ranges")!=std::string::npos;
    }
    /// Slow noise all over the planet, about -1..1, waves of `l` metres.
    double broad(Vec d, double l, std::uint32_t s) const { return value(d*R_,l,s); }
    /// Beds that make canyons and tables, beds of limestone: 0..1. Vistas.h puts its places by them.
    double plateau(Vec d) const { return broad(d,1500e3,seed_+401u)+.35*broad(d,420e3,seed_+402u); }
    double limestone(Vec d) const { return broad(d,1300e3,seed_+403u)+.35*broad(d,400e3,seed_+404u); }

    /// Tells the places whose land may reach a direction. Asked for nodes of the lattice only.
    using Lands=std::function<const std::vector<const Anchor*>&(Vec)>;
    Land land(Vec d, double step, double h, const Lands& lands) const {
        Land o; o.h=h; if (!alive_ || step>kCoarse) return o;
        const Look& l=ground_.planet(); if (l.sea && h<-230) return o;
        const Node n=slow(d,step,lands); const Vec p=d*R_;
        // One kind of land at a place: the strongest holds, the others give way before they meet it.
        int best=0; for (int k=1;k<kKinds;++k) if (n.s[k]>n.s[best]) best=k;
        if (n.s[best]<=.004f) return o;
        double own=holds(n,best);
        if (own<1) own=std::clamp(own+.30*own*(1-own)*4*(value(p,9e3,seed_+412u)+.45*value(p,2600,seed_+409u)*seen(2600,step)),0.,1.);      // the edge itself is torn
        if (l.sea) own*=best==Karst ? ramp(-220,-130,h) : ramp(12,70,h);
        if (own<=.004) return o;
        own*=ramp(.004,.03,own);                                 // a hundredth of a mountain is a wall too, where it would begin at once
        o.own=own; o.kind=Kind(best); const Around round{d,step,lands};
        switch (o.kind) {
        case Canyons: canyons(n,round,p,step,h,own,o); break;
        case Tables: tables(p,step,h,own,o); break;
        case Badlands: badlands(p,step,h,own,o); break;
        case Karst: karst(p,step,h,own,o); break;
        case Salt: salt(n.high,p,step,h,own,o); break;
        case Alps: alps(n,round,p,step,h,own,o); break;
        default: break;
        }
        o.lift=o.h-h; o.warm=n.warm; return o;
    }
    /// The colours and the cover of a point. `slope` of the new ground.
    void paint(const Land& o, Vec d, double slope, double step, Cover& c) const {
        const double warm=o.warm;
        const Look& l=ground_.planet(); const Vec p=d*R_; if (l.sea && o.h<=0) return;
        const double green=l.sea ? std::max(c.trees/255.*.9,c.grass/255.*.55) : 0, steep=slope*(1+.6*ramp(20,300,step)), mott=value(p,2300,seed_+431u)*.5+value(p,310,seed_+432u)*seen(310,step)*.4;
        const double hold=(o.kind==Alps ? .42 : .20)*green, cliff=ramp(.52+hold,1.05+hold,steep+.14*mott)*ramp(0,.2,o.own), rock=std::clamp(std::max(cliff,o.bare*(1-.75*green)),0.,1.);
        const double fell=std::clamp(6.5*l.gravityG,0.,10.)*o.lift/1000, white=l.sea && o.kind==Alps ? ramp(-1.5,-7,warm-fell+2.5*mott)*ramp(1.5,.75,slope) : 0;
        const auto lin=[](std::uint8_t b) { const double q=b/255.; return q*q; }; double col[3]={lin(c.color[0]),lin(c.color[1]),lin(c.color[2])}, stone[3]={l.rock.r,l.rock.g,l.rock.b};
        if (o.beds>0 && !l.icy) {
            double red=0, pale=0, thick=o.kind==Badlands ? 46 : 95, w=1; const double lie=o.h+70*value(p,42e3,seed_+433u)+9*value(p,1500,seed_+434u);
            for (int k=0;k<3;++k,thick*=.37,w*=.6) { const double at_=lie/thick+.35*k; const int i=int(std::floor(at_)); const auto part=[&](int n, int m) { return ((hash(i+n,k,seed_+435u)>>(m*8))&255)/255.-.5; }; const double t=ramp(.80,1,at_-i); red+=w*mix(part(0,0),part(1,0),t); pale+=w*mix(part(0,1),part(1,1),t); }
            const bool vivid=o.kind==Badlands; const double iron=std::clamp(.62+.9*red,0.,1.), light=(vivid ? .31 : .27)*std::exp(.42*pale), rust=l.sea || (l.pressurePa>300 && l.hotC<200 && l.soil.r>l.soil.b*1.5f) ? 1 : .5, much=o.beds*rust*(1-.55*green);
            const double hue[3]={light*mix(1.10,1.26,iron),light*mix(.92,vivid ? .55 : .62,iron),light*mix(.70,vivid ? .33 : .37,iron)}; for (int i=0;i<3;++i) stone[i]=mix(stone[i],hue[i],much);
        }
        if (l.sea) { const double soil[3]={l.soil.r,l.soil.g,l.soil.b}, much=(1-.8*o.beds)*std::clamp(.55+.5*mott,.12,.9); for (int i=0;i<3;++i) stone[i]=mix(stone[i],soil[i]*.72,much); }
        const double dust=l.icy ? 0 : o.beds*o.own*(1-green)*.72*(1-rock);                       // what has crumbled from the beds lies all over the land between them
        static constexpr double crust[3]={.66,.63,.57}; const double shade=std::exp(.22*mott);
        for (int i=0;i<3;++i) { double q=mix(col[i],stone[i]*.98,dust); q=mix(q,stone[i]*std::exp(.28*mott),rock); q=mix(q,std::min(crust[i]*shade,.8),o.salt); q=mix(q,i==2 ? .89 : i ? .85 : .82,white); c.color[i]=std::uint8_t(std::sqrt(std::clamp(q,.002,1.))*255+.5); }
        const double left=(1-rock)*(1-white)*(1-o.salt), kept=1-.75*ramp(.55,1.1,steep), cold=l.sea && o.kind==Alps ? ramp(1,6,warm-fell+2*mott) : 1; const auto byte=[](double q) { return std::uint8_t(std::clamp(q,0.,1.)*255+.5); };
        c.trees=byte(c.trees/255.*left*kept*cold); c.grass=byte(c.grass/255.*left*mix(1,kept,.5)); 
        const double snow=std::max(c.snow/255.*(1-rock*.7),white), stony=std::min(std::max(rock*(1-white),c.rock/255.*left),1-snow), sand=std::min(c.sand/255.*left,1-snow-stony);
        c.snow=byte(snow); c.rock=byte(stony); c.sand=byte(sand); c.soil=byte(std::clamp(left-sand-stony,0.,1-snow-stony-sand)); if (o.salt>0) c.clear=byte(std::max(double(c.clear)/255,std::min(1.,o.salt*2)*.93));
        if (o.sands>0 || o.ice>0) {
            const double gravel=o.sands*(1-.35*ramp(-.1,.4,value(p,30,seed_+570u)*seen(30,step))), snowed=.55*ramp(-.2,.35,value(p,190,seed_+571u)+.4*value(p,38,seed_+572u)*seen(38,step)), pebble[3]={l.rock.r*.55+l.soil.r*.30+.09,l.rock.g*.55+l.soil.g*.30+.085,l.rock.b*.55+l.soil.b*.30+.07}, blue[3]={.38,.55,.66};
            for (int i=0;i<3;++i) c.color[i]=byte(std::sqrt(mix(mix(lin(c.color[i]),pebble[i]*std::exp(.25*mott),gravel),mix(blue[i],.86,snowed),o.ice)));
            const double rest=(1-gravel)*(1-o.ice); c.trees=byte(c.trees/255.*rest); c.grass=byte(c.grass/255.*rest); c.soil=byte(c.soil/255.*rest); c.rock=byte(c.rock/255.*rest); c.sand=byte(c.sand/255.*rest+gravel*(1-o.ice)); c.snow=byte(c.snow/255.*rest+o.ice*snowed); c.ice=byte(std::max(c.ice/255.,o.ice*(1-snowed)));
        }
        if (o.brink>-1e8) {
            const double deep=o.brink-o.bed; c.deep=float(deep); const double wet=ramp(-.14,-.02,deep), stones=ramp(-1.4,-.2,deep)*o.own; const double grey[3]={l.rock.r*.75+.03,l.rock.g*.75+.03,l.rock.b*.75+.025};
            for (int i=0;i<3;++i) { const double was=lin(c.color[i]); c.color[i]=byte(std::sqrt(mix(was,grey[i]*std::exp(.3*mott),stones)*(1-.45*wet))); }
            c.trees=byte(c.trees/255.*ramp(-1.2,-2.2,deep)); c.grass=byte(c.grass/255.*(1-stones)); c.rock=byte(std::max(c.rock/255.,.7*stones)); c.soil=byte(c.soil/255.*(1-stones));
            const double share=std::clamp(.5+deep/std::max(.05*step,.25),0.,1.);
            if (deep>0) {
                c.lake=std::uint8_t(std::max(128.,std::ceil(share*255))); c.sand=c.rock=c.snow=c.grass=c.trees=c.ice=c.lava=c.soil=0; c.wet=255; c.shoal=std::uint8_t(std::clamp(254*std::exp(-deep/1.1),0.,254.)+1);
                const Vec east=normalize(std::fabs(d.y)>.9999 ? Vec{0,0,1} : cross({0,1,0},d)), north=cross(d,east); c.flow[0]=std::uint8_t(std::lround(128+127*o.fast*dot(o.along,east))); c.flow[1]=std::uint8_t(std::lround(128+127*o.fast*dot(o.along,north))); c.froth=std::uint8_t(60*o.fast);
                c.murk=std::uint8_t(std::lround(255*Turbid::at({p,deep,o.fast,o.kind==Badlands ? .75 : .45,0,seed_,step})));
            } else c.lake=std::uint8_t(std::min(127.,share*255));
        }
    }

private:
    const Ground& ground_; double R_, high_=1; std::uint32_t seed_; bool alive_=false, gorged_=false, ranged_=false;

    /// Where a point lies, for whoever asks how the land is some way off.
    struct Around { Vec d; double step; const Lands& lands; };
    /// What changes slowly: how strong each kind of land is, the share of a sea of sand, the height of the land without its small folds, its warmth. Worked
    /// out at the nodes of a lattice fixed to the sides of the cube and blended between them.
    struct Node { float s[kKinds]{}, sand=0, high=0, warm=0, taken=0; };      // taken: by a place, 0..1
    struct Block { Node at[17][17]; };
    mutable std::unordered_map<std::uint64_t,Block> blocks_; mutable const Block* last_=nullptr; mutable std::uint64_t lastKey_=~0ull;
    Node slow(Vec d, double step, const Lands& lands) const {
        const int level=std::max(0,int(std::floor(std::log2(R_*kPi/2/16/(step>1500 ? 12000 : 3000))))); double a, b; const int face=faceOf(d,a,b), m=1<<level;
        const double u=(a+1)*.5*m, v=(b+1)*.5*m; const int x=std::clamp(int(u),0,m-1), y=std::clamp(int(v),0,m-1); const std::uint64_t key=(std::uint64_t(level)<<56)|(std::uint64_t(face)<<48)|(std::uint64_t(x)<<24)|std::uint64_t(y);
        if (key!=lastKey_) {
            auto i=blocks_.find(key); if (i==blocks_.end()) { if (blocks_.size()>700) blocks_.clear(); i=blocks_.emplace(key,block({face,level,x,y},lands)).first; }
            last_=&i->second; lastKey_=key;
        }
        const double fx=std::clamp((u-x)*16,0.,15.999999), fy=std::clamp((v-y)*16,0.,15.999999); const int i=int(fx), j=int(fy); const float s=float(fx-i), t=float(fy-j); Node o;
        const float w[4]={(1-s)*(1-t),s*(1-t),(1-s)*t,s*t}; const Node* q[4]={&last_->at[j][i],&last_->at[j][i+1],&last_->at[j+1][i],&last_->at[j+1][i+1]};
        for (int k=0;k<4;++k) { for (int e=0;e<kKinds;++e) o.s[e]+=w[k]*q[k]->s[e]; o.sand+=w[k]*q[k]->sand; o.high+=w[k]*q[k]->high; o.taken+=w[k]*q[k]->taken; o.warm+=w[k]*q[k]->warm; }
        return o;
    }
    Block block(const Tile& t, const Lands& lands) const {
        Block o; const bool sea=ground_.planet().sea; const double sandy=ground_.planet().sandSea; std::vector<Vec> d; std::vector<Node*> to;
        for (int j=0;j<17;++j) for (int i=0;i<17;++i) { Node& n=o.at[j][i]; const Vec q=t.at(i/16.,j/16.); strength(q,lands(q),n); float most=0; for (float s:n.s) most=std::max(most,s); if (most>.002f) d.push_back(q), to.push_back(&n); }
        if (d.empty()) return o;
        while (d.size()%8) d.push_back(d.back());
        std::array<Vec,8> eight; std::array<double,8> h, sand;
        for (std::size_t k=0;k<d.size();k+=8) {
            std::copy_n(d.begin()+long(k),8,eight.begin()); ground_.heights(eight,6000,h); sand.fill(0); if (sandy>0) ground_.drowned(eight.data(),8,sand.data());
            for (std::size_t e=0;e<8 && k+e<to.size();++e) { Node& n=*to[k+e]; n.high=float(h[e]); n.sand=float(sand[e]); if (sea && n.s[Alps]+n.s[Canyons]>0) n.warm=float(ground_.site(eight[e]).warmC); }
        }
        return o;
    }
    void strength(Vec d, const std::vector<const Anchor*>& anchors, Node& n) const {
        const Look& l=ground_.planet(); const Vec p=d*R_; double s[kKinds]{};
        // Provinces, and the lands round the places. No edge is a line: it goes in and out by tens of kilometres.
        const double ragged=.62*value(p,95e3,seed_+410u)+.34*value(p,31e3,seed_+411u);
        if (!l.icy) {
            const double dry=ramp(.17,.36,plateau(d)+.10*ragged), kind=broad(d,520e3,seed_+413u)+.12*ragged, lime=l.sea ? ramp(.20,.38,limestone(d)+.10*ragged) : 0;
            s[Canyons]=dry*ramp(.16,.04,std::fabs(kind)); s[Tables]=dry*ramp(.05,.17,kind); s[Badlands]=dry*ramp(-.05,-.17,kind)*.9; s[Karst]=lime;
        }
        // Asked for by the word `ranges`: mountains stand in belts across the lands, wide here and thin there, with plains between them.
        if (ranged_ && l.sea) { const double belt=std::fabs(broad(d,1500e3,seed_+419u)+.35*value(p,410e3,seed_+420u)), full=broad(d,2300e3,seed_+421u); s[Alps]=ramp(-.02,.24,.27+.22*full-belt+.12*ragged)*(1-.9*std::max({s[Canyons],s[Tables],s[Badlands]})); s[Karst]*=1-s[Alps]; }
        // Round a place its own land holds, whatever the province would be; between two places of different kinds each has its side.
        double near[kKinds]{}, held[kKinds]{}, first=0, all=0; const Vec moved=normalize(bent(bent(p,78e3,30e3,seed_+415u),24e3,8500,seed_+418u));
        for (const Anchor* a:anchors) if (!a->gap) {
            const double q=length(mix3(d,moved,ramp(.15,.5,length(d-a->at)*R_/a->far))-a->at)*R_/a->far; if (q>=1) continue; const double much=a->much*ramp(.88,.38,q+.45*ragged*ramp(0,.45,q))*ramp(1,.88,q);
            held[a->kind]=std::max(held[a->kind],much); near[a->kind]=std::max(near[a->kind],(1-q)*a->much); first=std::max(first,near[a->kind]); all=std::max(all,much); }
        for (int k=0;k<kKinds;++k) s[k]=std::max(s[k]*(1-all),held[k]*ramp(.24,.03,first-near[k]+.10*ragged*ramp(0,.1,first-near[k])));
        if (gorged_) { s[Tables]=std::max(s[Tables],s[Canyons]*.8); s[Canyons]=0; }      // Canyons.h cuts this planet
        for (const Anchor* a:anchors) if (a->gap) {           // the star goes down there: nothing new may stand before it
            const Vec to=d-a->at; const double x=dot(to,a->ahead)*R_, y=dot(to,a->aside)*R_+(7000*value(p,38e3,seed_+414u)+2500*value(p,9e3,seed_+416u))*ramp(8000,50000,x); if (x<-a->far*.1 || x>a->far) continue;
            const double open=1-ramp(10500+.035*x,4200+.015*x,std::fabs(y))*ramp(.8,.35,x/a->far+.25*ragged)*ramp(-a->far*.1,-a->far*.02,x); for (double& v:s) v*=open;
        }
        for (int k=0;k<kKinds;++k) n.s[k]=float(s[k]);
        for (const Anchor* a:anchors) n.taken=std::max(n.taken,float(ramp(a->reach*1.25,a->reach*.6,length(d-a->at)*R_)));
    }

    /// Noise in space, about -1..1, and which way it grows, per metre.
    struct Rise { double v=0; Vec g{}; };
    static Rise at(Vec p, double l, std::uint32_t s) {
        const double x=p.x/l+.31, y=p.y/l+.57, z=p.z/l+.13, fx=std::floor(x), fy=std::floor(y), fz=std::floor(z), u=x-fx, v=y-fy, w=z-fz; const int ix=int(fx), iy=int(fy), iz=int(fz);
        const auto fade=[](double t) { return t*t*t*(t*(t*6-15)+10); }; const auto grow=[](double t) { return 30*t*t*(t*(t-2)+1); };
        const double a[2]={1-fade(u),fade(u)}, b[2]={1-fade(v),fade(v)}, c[2]={1-fade(w),fade(w)}, da=grow(u), db=grow(v), dc=grow(w); Rise o;
        for (int q=0;q<2;++q) { const std::uint32_t deep=hash(iz+q,7,s); for (int j=0;j<2;++j) for (int i=0;i<2;++i) {
            const std::uint32_t h=hash(ix+i,iy+j,deep); const double gx=(h&1023u)/511.5-1, gy=((h>>10)&1023u)/511.5-1, gz=((h>>20)&1023u)/511.5-1, e=gx*(u-i)+gy*(v-j)+gz*(w-q), k=a[i]*b[j]*c[q];
            o.v+=k*e; o.g.x+=k*gx+(i ? da : -da)*b[j]*c[q]*e; o.g.y+=k*gy+a[i]*(j ? db : -db)*c[q]*e; o.g.z+=k*gz+a[i]*b[j]*(q ? dc : -dc)*e; } }
        o.v*=1.5; o.g=o.g*(1.5/l); return o;
    }
    static double value(Vec p, double l, std::uint32_t s) {
        const double x=p.x/l+.31, y=p.y/l+.57, z=p.z/l+.13, fx=std::floor(x), fy=std::floor(y), fz=std::floor(z), u=x-fx, v=y-fy, w=z-fz; const int ix=int(fx), iy=int(fy), iz=int(fz);
        const auto fade=[](double t) { return t*t*t*(t*(t*6-15)+10); }; const double a=fade(u), b=fade(v); double o[2];
        for (int q=0;q<2;++q) { const std::uint32_t deep=hash(iz+q,7,s); double e[4]; for (int k=0;k<4;++k) { const std::uint32_t h=hash(ix+(k&1),iy+(k>>1),deep); e[k]=((h&1023u)/511.5-1)*(u-(k&1))+(((h>>10)&1023u)/511.5-1)*(v-(k>>1))+(((h>>20)&1023u)/511.5-1)*(w-q); }
            o[q]=mix(mix(e[0],e[1],a),mix(e[2],e[3],a),b); }
        return mix(o[0],o[1],fade(w))*1.5;
    }
    /// Metres to the nearest line of a net with meshes of about `l`, and the place moved so that the lines wind.
    static Vec mix3(Vec a, Vec b, double t) { return a+(b-a)*t; }
    static Vec bent(Vec p, double l, double much, std::uint32_t s) { return p+Vec{value(p,l,s),value(p,l,s+1),value(p,l,s+2)}*much; }
    struct Net { double d[5]{1e9,1e9,1e9,1e9,1e9}, up=0, side[2]{}, sure[2]{}; Vec along[2]{}, grow{}; };      // grow: which way `up` grows, per metre
    /// A place moved so that straight lines wind, and how to bring a slope measured there back to where it was.
    struct Bend { Vec g[3]; double much=0; Vec back(Vec w) const { return w+(g[0]*w.x+g[1]*w.y+g[2]*w.z)*much; } };
    static Vec bent(Vec p, double l, double much, std::uint32_t s, Bend& b) { const Rise x=at(p,l,s), y=at(p,l,s+1), z=at(p,l,s+2); b={{x.g,y.g,z.g},much}; return p+Vec{x.v,y.v,z.v}*much; }
    /// Valleys of up to five orders: how far the middle of the nearest of each is, in metres.
    Net net(Vec p, double step, std::uint32_t s, double flat, bool small=false) const {
        Net n; const Vec up=p*(1/R_); Bend b[3]; int bends=2; Vec q=bent(p,52e3,14000,s,b[0]); q=bent(q,14500,3300,s+3,b[1]); if (step<1200) q=bent(q,3600,600,s+6,b[2]), bends=3;
        // The greatest valley parts the land: on its other side the lesser ones are others, so each runs out into it and none crosses it. They are as deep as it is where they meet, so no edge shows.
        bool other=false; const auto line=[&](int k, double l) {
            const Rise r=at(q,l,s+9+unsigned(k)+(k==1 && other ? 40961u : 0));  Vec g=r.g; for (int i=bends;i-->0;) g=b[i].back(g); g=g-up*dot(g,up); const double steep=std::sqrt(dot(g,g)); n.d[k]=std::fabs(r.v)/std::sqrt(steep*steep+.09/(l*l));
            if (!k) n.up=std::fabs(r.v)*l*.8, n.grow=g*(r.v<0 ? -l*.8 : l*.8);      // about as far, but never growing in leaps: what a river climbs by on its way from the greatest valley
            if (k<2) { const double own=steep+.02/l; n.side[k]=r.v/own; n.along[k]=cross(up,g)*(1/own); n.sure[k]=ramp(.02,.08,steep*l); if (!k) other=n.side[0]<swings(p,flat); } };      // sure: no line that closes upon itself after a few steps
        line(0,120e3); line(1,40e3); if (step<2600) line(2,13500); if (step<900) line(3,4600); if (small && step<320) line(4,1550); return n;
    }
    /// How far from the middle of a floor of `flat` metres to each side its river runs.
    double swings(Vec p, double flat) const { return flat*.55*(value(p,flat*7,seed_+560u)+.35*value(p,flat*2.3,seed_+561u)); }
    /// The river on the floor of a valley of order k. smooth: the floor without the small folds of the land; half: metres of level floor to each side.
    /// `level(node, up)`: how high its water stands by what changes slowly and by the way to the greatest valley. Water only runs down: a divide, where the floor is highest, parts two rivers that
    /// begin there as brooks; in a hollow of the floor two of them end in one lake.
    template<class Level> void river(const Node& slow_, const Around& round, const Net& n, int k, Vec p, double step, Level&& at, double flat, double own, Land& o) const {
        if (!ground_.planet().sea || slow_.warm<-8 || own<.6 || step>220 || n.sure[k]<=0 || n.d[k]>flat*2.2) return;
        constexpr double away=1600; const double turned=std::max(length(n.along[k]),1e-9); const Vec way=n.along[k]*(1/turned); const double more=dot(n.grow,way)*away;
        // Its level is that of its middle line, straight across the bed, however the land leans that it runs over.
        const double sway=swings(p,flat); const Vec over=cross(way,round.d)*(sway-n.side[k]), mid=normalize(round.d+over*(1/R_)); const double up=std::fabs(n.up+dot(n.grow,over)), smooth=at(slow(mid,round.step,round.lands),up); if (smooth<4) return;
        Node far[2]; const auto there=[&](int s) { return at(far[s>0]=slow(normalize(mid+way*(s*away/R_)),round.step,round.lands),std::fabs(up+s*more)); }; const double ahead=there(1), behind=there(-1), fall=(behind-ahead)/(2*away), hollow=ramp(-1,1,(ahead+behind)*.5-smooth);
        const double still=1-ramp(.0004,.0022,std::fabs(fall));
        const double held=ramp(.6,.9,own)*ramp(.80,.92,inner(slow_,o.kind)), full=held*n.sure[k]*ramp(-8,-4,slow_.warm)*ramp(4,12,smooth)*(1-still*(1-hollow)), broad=1+still*hollow*(k ? 3.2 : 5.5), size=std::max(k ? 17. : 38.,step*.55), half=std::max((k ? 17. : 38.)*(1+.45*value(p,1500,seed_+562u))*full*broad,step*.55);
        const double edge=std::fabs(n.side[k]-sway)-half+half*(.34*value(p,size*2.6,seed_+563u)+.16*value(p,size*.9,seed_+564u)*seen(size*.9,step));      // metres from the water, minus in it. The waves of its edge are as long everywhere: p is millions of metres long, a length that changed with the place would tear them to noise
        // The floor beside it is what it has laid down itself: level, rising slowly to the walls.
        const double level=smooth, plain=level+.7+.012*std::max(edge,0.)+1.1*ramp(4,40,edge)+.6*value(p,90,seed_+565u)*ramp(5,30,edge), much=ramp(flat*1.5,flat*.7,n.d[k])*ramp(0,.35,full), fill=ramp(flat*2.2,flat*1.3,n.d[k])*ramp(0,.35,full);      // the land has come to the level of the river before there is one
        // A lesser river that is here already runs on over this floor, down to the level of the greater one.
        const bool before=o.brink>-1e8, wet=before && o.bed<o.brink; double under=1e9; if (before) { const double down=(level-o.brink)*much; o.brink+=down; o.bed+=down; }
        if (wet) o.h=o.brink, under=o.bed; else { o.h+=std::max(plain-o.h,0.)*fill; o.h=mix(o.h,plain,ramp(flat*1.05,flat*.5,n.d[k])*much); if (before) o.bed=o.h=std::max(o.h,o.brink+.05); }
        if (edge>half*3+step*3+60 || (wet && edge>=0) || full<.08) return;
        // Where the wide land ends below it the river spreads over gravel and sand and seeps away in them.
        const Node& below=far[ahead<behind]; const double leaves=ramp(.93,.80,inner(below,o.kind)), sinks=o.kind==Canyons ? ramp(330,110,below.high-std::min(ahead,behind)) : 0; const double wide=flat*mix(.35,1.1,ramp(1,.3,held))*(1+.5*value(p,160,seed_+567u)+.25*value(p,45,seed_+568u)*seen(45,step));
        o.sands=std::max(o.sands,std::max(leaves,sinks)*ramp(0,.12,held)*ramp(1,.75,held)*(1-still)*n.sure[k]*ramp(-2,0,slow_.warm)*ramp(1,.6,std::fabs(n.side[k]-sway)/wide));
        if (o.h<level-2) return;                                // nor does a brook stand over a land too low for it
        const double deep=(k ? 1.1 : 2.2)*ramp(0,-half*.8,edge)+.08; if (edge<0) o.h=std::min({o.h,level-deep,under}); else o.h=mix(o.h,level+std::min(edge*.09,.7),ramp(14,2,edge));
        if (edge>14 && o.h<level+.3) return;                    // the floor has not come to the level of the river here
        // In the frost it runs on under ice, farther out under snow.
        if (slow_.warm+.5*value(p,420,seed_+569u)<-2) { o.ice=ramp(1,-1,edge)*ramp(.08,.3,full); if (edge<0) o.h=level; return; }
        o.brink=level; o.bed=edge<0 ? o.h : std::max(o.h,level+.02); o.along=n.along[k]*(fall>0 ? 1. : -1.); o.fast=std::max(.35+.3*value(p,700,seed_+566u),0.)*(1-still); o.bare*=ramp(-2,20,edge); if (edge<0) o.h=level;
    }
    // Steps of hard and soft beds at one height all over the land.
    double stair(double e, Vec p, double bed) const { const double lie=70*value(p,42e3,seed_+433u), v=(e+lie)/bed, k=std::floor(v), u=v-k, hard=.45+.4*((hash(int(k),5,seed_+436u)&1023u)/1023.), soft=.76-.3*hard; return (k+(u<soft ? u/soft*(1-hard) : 1-hard+hard*(u-soft)/(1-soft)))*bed-lie; }

    /// How much of a kind of land a node has, before its edge is torn.
    static double holds(const Node& n, int kind, double apart=.07) { double second=0; for (int k=0;k<kKinds;++k) if (k!=kind) second=std::max(second,double(n.s[k])); return n.s[kind]*ramp(0,apart,n.s[kind]-second)*ramp(.30,.02,n.sand); }
    /// How far inside its land a node lies, 1 where neither its edge nor the coast nor a place with water of its own is near. No river leaves: the floors climb a little before each of these,
    /// so the waters gather in a lake behind the sill, as behind the moraines at the foot of the Alps, and the brooks beyond it are left out.
    static double inner(const Node& n, int kind) { return holds(n,kind,.20)*(1-.4*n.taken)*(1-.4*ramp(110,30,double(n.high))); }
    static double sill(const Node& n, int kind) { return ramp(.985,.74,inner(n,kind)); }
    /// How deep a plateau is cut at most.
    double cut(double h, const Node& n) const { return ground_.planet().sea ? std::min(1250*high_,(h-14)*.82)*(1-.35*sill(n,Canyons)) : 1500*high_; }
    static double second(double most, double up) { return most*std::max(.26,.86*ramp(34e3,0,up)+.14*ramp(6500,500,up)); }

    void canyons(const Node& slow_, const Around& round, Vec p, double step, double h, double own, Land& o) const {
        const Net n=net(p,step,seed_+440u,310); const double most=cut(h,slow_)*ramp(0,.8,own); if (most<12) return;
        const auto begins=[](double d) { return d*ramp(12,60,d); };      // no step where the cutting begins
        const double big=value(p,5200,seed_+455u), mid=value(p,1700,seed_+456u)*seen(1700,step), fine=value(p,520,seed_+457u)*seen(520,step), rill=value(p,170,seed_+458u)*seen(170,step);
        // A valley is cut as deep as the one it runs to where they meet, and is but a groove a day's walk up.
        const double to0=n.up, to1=n.d[1], to2=n.d[2]; const auto near=[](double d, double l) { return ramp(l,0,d); };
        double deep[4]={begins(most),second(most,to0),0,0}; deep[2]=std::max({deep[0]*.72*near(to0,13e3),deep[1]*.80*near(to1,12e3),most*.05}); deep[3]=std::max({deep[0]*.45*near(to0,6500),deep[1]*.55*near(to1,5200),deep[2]*.72*near(to2,4200)});
        static constexpr double half[4]={620,300,130,45}, spread[4]={3.0,2.5,2.0,1.6}; double low=h, side=1;
        // The rest of a higher bed stands on the land between the valleys, in long low steps.
        const double rest=value(p,21e3,seed_+459u)+.45*value(p,7000,seed_+460u)+.18*mid+.08*fine, up=own*most*.17*(ramp(.10,.17,rest)+ramp(.36,.42,rest)); double floor=h+up;
        for (int k=1;k<4;++k) deep[k]=begins(deep[k]);
        // The floors of the two greater ones lie where their rivers run, however the land above them rolls: a river neither climbs a fold of it nor crosses a dip on a dam.
        const double all=cut(slow_.high,slow_), lies[2]={slow_.high-all,slow_.high-second(all,to0)}; double gap[4]={0,0,deep[2],deep[3]}; for (int k=0;k<2;++k) gap[k]=begins(std::max((h-lies[k])*ramp(0,.8,own),0.));
        // Each valley has its walls in steps of its own; the lowest holds, so that none breaks off where two meet.
        for (int k=0;k<4;++k) if (deep[k]>0 && n.d[k]<1e8) {
            const double size=deep[k]/most, wide=deep[k]*spread[k]*(1+.5*big)+1, t=(n.d[k]-half[k]*(.35+.65*size)*(1+.4*mid))/wide; if (t>1.7) continue;
            const double in=ramp(0,.25,t), e=h-gap[k]*(1-std::max(t+in*(.12*mid+.09*std::fabs(fine)-.03+.05*std::fabs(rill)-.015),0.)); if (e<low) low=e, side=std::clamp(t,0.,1.);
            const double on=std::clamp(t,0.,1.); double own_=std::min(e,h)+up-std::min(up,2*deep[k])*(1-ramp(.7,1,on));      // a gully does not split a bed higher than itself
            if (const double much=step<1200 ? ramp(.02,.12,on)*ramp(1,.93,on)*ramp(40,300,deep[k])*ramp(1200,500,step) : 0;much>0) {
                const double great=ramp(400,600,deep[k]); own_=mix(own_,(great<1 ? (1-great)*stair(own_,p,75) : 0)+(great>0 ? great*stair(own_,p,150) : 0),much);
            }
            floor=std::min(floor,own_);
        }
        o.h=floor+(6*rill+9*fine)*own*ramp(12,60,most); const double wall=ramp(4,60,h-low);
        o.beds=own*std::max(wall,.55); o.bare=own*std::max(.62*wall*ramp(.0,.12,side),.18);
        for (int k:{1,0}) river(slow_,round,n,k,p,step,[&](const Node& q, double up) { const double cuts=cut(q.high,q); return q.high-(k ? second(cuts,up) : cuts); },half[k]*.5,own*ramp(40,300,slow_.high-lies[k]),o);
    }

    /// Stones of a mosaic: the middles stand in a lattice in space, those near the sphere count. Calls with metres to each middle, its size 0..1 and its number.
    template<class Call> void strewn(Vec p, double cell, std::uint32_t s, Call&& call) const {
        const Vec up=p*(1/R_); const int ix=int(std::floor(p.x/cell)), iy=int(std::floor(p.y/cell)), iz=int(std::floor(p.z/cell));
        for (int c=-1;c<2;++c) { const std::uint32_t deep=hash(iz+c,11,s); for (int b=-1;b<2;++b) for (int a=-1;a<2;++a) {
            const std::uint32_t h=hash(ix+a,iy+b,deep); const Vec m{(ix+a+(h&1023u)/1023.)*cell,(iy+b+((h>>10)&1023u)/1023.)*cell,(iz+c+((h>>20)&1023u)/1023.)*cell}, to=p-m; const double off=dot(to,up);
            if (std::fabs(std::sqrt(dot(m,m))-R_)>cell*.42) continue;      // by the stone alone, or a line would cut some in two
            const double flat=dot(to,to)-off*off; if (flat>cell*cell*.81) continue;
            const std::uint32_t q=hash(int(h>>4),a-a+3,s+1); call(std::sqrt(std::max(flat,0.)),q,to-up*off); } }
    }
    void tables(Vec p, double step, double h, double own, Land& o) const {
        const Vec up=p*(1/R_), q=bent(p,7400,1500,seed_+470u); const double fine=value(p,420,seed_+476u)*seen(420,step), rill=value(p,120,seed_+477u)*seen(120,step);
        // What the rivers have left of the old plateau: tongues and islands of it with bays between, in some parts most of the land, in others little.
        const Rise big=at(q,23e3,seed_+478u); const double more=value(p,95e3,seed_+479u)+.4*value(p,41e3,seed_+474u), torn=.36*value(q,8200,seed_+475u)+.20*value(p,3100,seed_+480u)*seen(3100,step)+.10*value(p,1200,seed_+481u)*seen(1200,step)+.035*fine+.010*rill;
        const Vec grown=big.g-up*dot(big.g,up); const double inside=big.v+torn-(.46-.34*more)-1.1*(1-ramp(0,.6,own)), out=-inside/std::sqrt(dot(grown,grown)+1.2/(23e3*23e3));       // metres to the edge, minus on top
        const double tall0=(330+110*value(p,33e3,seed_+482u))*high_, wall0=std::max(tall0*.32,step*5); double top=0, side=9, foot=0;
        if (const double t=out/wall0;t<8) { const double head=t<=0 ? 1 : t<1 ? 1-.60*std::pow(t,.75) : .40*std::pow(std::max(0.,1-(t-1)*wall0/(tall0*3.4)),1.6); top=head*tall0; side=t; foot=tall0; }
        // Before the cliffs stand those that came away from them, the farther the smaller.
        const double crowd=ramp(15000,1500,out)*ramp(-600,300,out)*ramp(.1,.6,own);
        if (crowd>0) for (int size=0;size<2;++size) { const double cell=size ? 1900 : 5200; if (step>cell*.16) continue;
            strewn(normalize(bent(p,1100,120*seen(1100,step),seed_+473u))*R_,cell,seed_+484u+unsigned(size)*2u,[&](double far, std::uint32_t n, Vec to) {
                const double a=(n&255u)/255., b=((n>>8)&255u)/255., c=((n>>16)&255u)/255.; const double here=ramp(0,.10,crowd*(size ? .40 : .62)-a)*ramp(.88,.55,far/cell); if (here<=0) return;
                const double turn=((n>>24)&255u)/40.6; const Vec e=normalize(cross(std::fabs(up.y)>.9 ? Vec{1,0,0} : Vec{0,1,0},up)), f=cross(up,e); const double x=dot(to,e)*std::cos(turn)+dot(to,f)*std::sin(turn), y=dot(to,f)*std::cos(turn)-dot(to,e)*std::sin(turn), r=std::hypot(x/(1+1.4*c),y);
                const double half=cell*(size ? .03+.08*b : .06+.11*b), tall=tall0*(size ? .30+.45*c : .62+.38*c)*here, wall=std::max(tall*.25,step*5), t=(r-half+half*.42*fine+half*.12*rill)/wall;
                const double head=t<=0 ? 1 : t<1 ? 1-.62*std::pow(t,.7) : .38*std::pow(std::max(0.,1-(t-1)*wall/(tall*2.6)),1.5); if (head*tall>top) { top=head*tall; side=t; foot=tall; } });
        }
        // The walls are piles of beds. How the height is remade depends on the height alone, so nothing can break off, and a flat top stays flat.
        if (top>0) { const double kept=top; for (int n=0;n<4;++n) { const double thick=n==0 ? 74 : n==1 ? 21 : n==2 ? 5.2 : 1.3, w=ramp(5,9,thick/step); if (w<=0) break; top+=Ledge::of(top,thick,n+24,.62,n==0 ? .7 : 1.1,1.3,step).lift*.75*w*ramp(4,40,kept); } }
        const double swell=own*(26*value(p,9000,seed_+488u)+9*value(p,1900,seed_+489u)*seen(1900,step)); o.h=h+swell+top*ramp(0,.4,own);
        const double on=foot>0 ? ramp(4.5,1.2,side) : 0; o.beds=ramp(0,.5,own)*std::max(on,.60); o.bare=ramp(0,.5,own)*std::max(on*ramp(1.6,.9,side)*(side>0 ? .85 : .30),.10);
    }
    void badlands(Vec p, double step, double h, double own, Land& o) const {
        // Hills between gullies of every size, none where the rain has washed all away.
        const double full=ramp(-.18,.22,value(p,34e3,seed_+490u)+.5*value(p,11e3,seed_+491u))*own; const Vec q=bent(p,2600,420,seed_+492u); const auto ridge=[&](double l, unsigned s) { return std::fabs(value(q,l,seed_+s))*seen(l,step*1.4); };
        const double hill=130*ridge(5200,495u)+95*ridge(1900,496u)+46*ridge(640,497u)+20*ridge(230,498u)+8*ridge(85,499u); o.h=h+high_*full*(hill*1.5-20); o.beds=own*mix(.55,1,full); o.bare=own*mix(.12,.8,full);
    }
    void karst(Vec p, double step, double h, double own, Land& o) const {
        const Vec q=bent(p,900,140*seen(900,step),seed_+500u); const double bush=value(p,190,seed_+503u)*seen(190,step), rill=value(p,60,seed_+504u)*seen(60,step);
        const double crowd=ramp(-.34,.16,value(p,27e3,seed_+505u)+.6*value(p,7500,seed_+506u))*own; double top=0, wall=0; const double dry=ramp(-14,0,h), base=mix(1.15,1,dry), most=mix(.5,.8,dry);
        for (int size=0;size<3;++size) { const double cell=size==2 ? 430 : size ? 820 : 1700; if (step>cell*.30) continue;
            strewn(normalize(q)*R_,cell,seed_+510u+unsigned(size)*2u,[&](double far, std::uint32_t n, Vec) {
                const double a=(n&255u)/255., b=((n>>8)&255u)/255., c=((n>>16)&255u)/255.; const double here=ramp(0,.06,crowd*most-a); if (here<=0) return;
                const double half=cell*(size ? .13+.15*b : .09+.13*b), tall=(size==2 ? 40+70*c : size ? 80+130*c : 140+210*c)*high_*base*here, t=far/half*(1+.22*bush+.08*rill), head=t<.55 ? 1-.18*t*t : t<1.15 ? mix(.945,.10,ramp(.55,1.15,t)) : .10*std::max(0.,1-(t-1.15)/.9); if (head*tall>top) { top=head*tall; wall=ramp(.5,.65,t)*ramp(1.25,1.05,t); } });
        }
        // From afar they are one rough upland.
        if (step>230) top=mix(top,120*high_*crowd*(.5+.6*value(p,step*4,seed_+507u)),ramp(230,570,step));
        o.h=h+std::max(top,0.); o.bare=own*wall*.75; if (h<0 && o.h>0) o.bare=std::max(o.bare,own*.3);
    }
    void salt(double level, Vec p, double step, double h, double own, Land& o) const {
        // The hollows of the plain: great pans with bays, between them strings of small ones.
        // They lie along the lowest lines of the plain, one behind another, and hardly any stands apart from those.
        const double chain=ramp(.24,.07,std::fabs(value(p,240e3,seed_+519u)+.22*value(p,62e3,seed_+518u))), dry=.15*(1-chain);
        const double shore=.30*value(p,5200,seed_+524u)*seen(5200,step)+.22*value(p,1900,seed_+525u)*seen(1900,step)+.12*value(p,620,seed_+526u)*seen(620,step)+.06*value(p,180,seed_+527u)*seen(180,step);
        const double great=value(p,46e3,seed_+520u)+.42*value(p,17e3,seed_+521u)+.42*shore-dry, small=value(p,8800,seed_+522u)+.35*value(p,3000,seed_+523u)+.7*shore-dry*1.3;
        const double on=std::max(ramp(.30,.35,great),ramp(.52,.58,small)*(step<1800 ? 1 : 0)), hollow=std::max(ramp(.02,.32,great),ramp(.36,.54,small)); if (hollow*own<=.003) return;
        o.h=mix(h,level-26+3*value(p,30e3,seed_+528u),hollow*ramp(0,.5,own)*ramp(.003,.03,hollow*own))+on*own*.25*value(p,24,seed_+529u)*seen(24,step); o.salt=on*ramp(.10,.45,own+.25*shore)*mix(.35,1,ramp(-.30,.02,value(p,1500,seed_+516u)+.6*value(p,540,seed_+517u)*seen(540,step)+.9*(great-.36)))+.26*hollow*(1-on)*ramp(-.35,.45,value(p,6200,seed_+515u)+.4*value(p,1500,seed_+514u)+.3*great)*own;      // white dust lies round them
    }
    void alps(const Node& slow_, const Around& round, Vec p, double step, double h, double own, Land& o) const {
        const Net n=net(p,step,seed_+530u,320,true); const double big=value(p,6800,seed_+544u), mid=value(p,1700,seed_+545u)*seen(1700,step), fine=value(p,520,seed_+546u)*seen(520,step), rill=value(p,170,seed_+547u)*seen(170,step), grain=value(p,55,seed_+548u)*seen(55,step);
        // The floor of each valley climbs from the one it runs to; between them the walls meet in ridges.
        const double a=std::min(n.d[0],36e3), b=std::min(n.d[1],13e3), c=std::min(n.d[2],4600.), d=std::min(n.d[3],1700.); const auto off=[](double x, double half) { return std::max(0.,x-half); };
        // Ice and rivers have cut the valleys as troughs: a cliff at the side of the floor, broken by ledges and clefts, then the slopes up to the ridges.
        const double cleft=170*std::fabs(fine)+70*std::fabs(rill)+22*std::fabs(grain); const auto side=[&](double x, double cliff, double slope) { x=std::max(0.,x-cleft*ramp(0,60,x)); return std::min(x*2.3,cliff*(1+.45*mid)*(1-std::exp(-x*2.3/cliff))+x*slope); };
        double e=side(off(a,620*(1+.5*big)),620,.36); const double f1=.040*off(std::min(n.up,36e3),500), f2=f1+.080*b, f3=f2+.16*c; e=std::min(e,f1+side(off(b,330*(1+.5*big)),430,.40)); if (n.d[2]<1e8) e=std::min(e,f2+side(off(c,90),210,.46)); const double f4=f3+.26*d; if (n.d[3]<1e8) e=std::min(e,f3+.68*d); else e=std::min(e,f3+350); if (n.d[4]<1e8) e=std::min(e,f4+.85*std::min(n.d[4],620.)+30);
        const double rise=150*sill(slow_,Alps); e=std::max(e,0.)+rise*ramp(700,0,e); const double high=ramp(150,900,e); e+=high*(130*std::fabs(fine)+60*std::fabs(rill)+22*std::fabs(grain)-60); const double rolls=ramp(500,2000,a)*ramp(260,1200,b); o.h=h+(slow_.high-h)*(1-rolls)*own+std::max(e,0.)*high_*own*.92;      // the floors lie as the rivers run o.bare=own*ramp(1300,2300,e+260*mid)*.55;
        for (int k:{1,0}) river(slow_,round,n,k,p,step,[&](const Node& q, double up) { return q.high+150*sill(q,Alps)*high_*holds(q,Alps)*.92+(k ? .040*std::max(std::min(up,36e3)-500,0.)*high_*holds(q,Alps)*.92 : 0); },k ? 150 : 320,own,o);
    }
};

} // namespace genesis::planet
