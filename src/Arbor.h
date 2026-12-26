#pragma once
// A tree with a village in its crown, as a body of the generator: trunk with fins at the foot and furrowed bark, boughs under hanging leaves,
// decks of planks on joists, struts and a ring beam, huts of wattle under layers of straw, stairs on a stringer from deck to deck and a
// ladder down to the ground. Included by Creature.h; the stuffs it is made of are painted by ArborSkin.h.
// Of the genome: trunk is the height, wide the radius of the trunk, deep the reach of the boughs, legs the number of decks, arms that of the
// fins, shag the length of a leaf; base the bark, belly the wood, mark the leaves, accent what grows young.
// Bark, planks, wattle and straw are few places in the pictures, used again by many sheets, so that a hand's breadth of a tall tree is sharp.
// What the pictures cannot know stands in the vertices (Point::tint): shade under decks and eaves, moss at the foot, planks that differ.
#include <functional>

namespace aiverse::genesis::creature {
namespace arbor {
enum Stuff { Bark=10, Boards, Weave, Thatch, Leaf, Hide, Lamp, Rope, End };       // Sheet::what; Bark 1: poles without bark; Rope 1: a lashing
inline constexpr int kKinds=4;        // Sheet::limb is what*kKinds+kind

/// Size of a place in the pictures in metres, along (u) and across (v), and how much finer than the bark it is to be.
struct Swatch { double tall, wide, dense; };
inline Swatch swatch(const Genome& g, int what, int kind) {
    if (g.plan==Plan::upright) switch (what) {      // what the small folk carry (Folk.h)
        case Bark: return {.80,.11,1.2};
        case Weave: return kind==1 ? Swatch{.12,.12,2.7} : kind==2 ? Swatch{.24,.05,2.4} : kind==3 ? Swatch{.16,.16,2.} : Swatch{.34,.34,1.2};      // 1 cloth, 2 a woven band, 3 wool
        case Thatch: return {.30,.60,1.3};
        case Leaf: return {.22,.12,1.2};
        case Lamp: return {.09,.09,1.4};
        case Rope: return kind==2 ? Swatch{.16,.036,2.4} : kind ? Swatch{.05,.12,1.6} : Swatch{.50,.030,1.4};      // 2 a plait
        case Hide: return kind==1 ? Swatch{.22,.22,1.8} : kind==2 ? Swatch{.10,.10,2.2} : kind==3 ? Swatch{.20,.040,2.4} : Swatch{.40,.40,1};      // 1 leather, 2 fur, 3 a strap with its stitches
        case End: return kind ? Swatch{.05,.05,1.4} : Swatch{.09,.09,1};      // 1 metal, 2 bone
        default: return {.09,.09,1};
    }
    switch (what) {
        case Bark: return kind ? Swatch{2.2,.7,1.35} : Swatch{4.4,3.3,1};
        case Boards: return {3.2,1.12,1.45};
        case Weave: return {1.6,1.6,1.35};
        case Thatch: return {1.2,2.4,1.45};
        case Leaf: return {g.shag,g.shag*.22,1.1};
        case Hide: return {1.4,1.0,1};
        case Lamp: return {.6,.6,1};
        case Rope: return kind ? Swatch{.30,.40,1.5} : Swatch{1.4,.10,2};
        default: return {.5,.5,1.2};
    }
}

inline std::uint32_t mixed(int x, int y, std::uint32_t s) { std::uint32_t h=std::uint32_t(x)*0x8da6b343u^std::uint32_t(y)*0xd8163841u^s; h^=h>>15; h*=0x2c1b3c6du; h^=h>>12; h*=0x297a2d39u; return h^h>>15; }
inline float part(std::uint32_t h) { return float(h>>8)*(1.f/16777216.f); }
/// Soft noise of -1..1 with nx, ny cells over a place; meets itself on all four sides.
inline float tiled(float u, float v, int nx, int ny, std::uint32_t s) {
    const float a=v*float(nx), b=u*float(ny), fa=std::floor(a), fb=std::floor(b); float x=a-fa, y=b-fb; x=x*x*(3-2*x); y=y*y*(3-2*y);
    const auto at=[&](int i, int j) { return part(mixed(((int(fa)+i)%nx+nx)%nx,((int(fb)+j)%ny+ny)%ny,s)); };
    return 2*((at(0,0)*(1-x)+at(1,0)*x)*(1-y)+(at(0,1)*(1-x)+at(1,1)*x)*y)-1;
}
/// Plates of bark: how far a place is from the furrow round its plate, 0..1 and a little more. nx, ny plates over the place; own: a number of the plate.
inline float plates(float u, float v, int nx, int ny, float squeeze, std::uint32_t s, float& own) {
    const float a=v*float(nx), b=u*float(ny); const int i0=int(std::floor(a)), j0=int(std::floor(b)); float d1=9, d2=9;
    for (int j=-1;j<=1;++j) for (int i=-1;i<=1;++i) { const int p=i0+i, q=j0+j; const auto h=mixed((p%nx+nx)%nx,(q%ny+ny)%ny,s); const float dx=float(p)+.15f+.7f*float(h&1023)/1023.f-a, dy=(float(q)+float(h>>10&1023)/1023.f-b)*squeeze, d=std::sqrt(dx*dx+dy*dy); if (d<d1) { d2=d1; d1=d; own=float(h>>20)/4095.f; } else if (d<d2) d2=d; }
    return d2-d1;
}
/// Height of the trunk's bark over the bottom of its furrows, 0..1: one shape for the mesh and for the picture.
inline float furrows(float u, float v, std::uint32_t s, float* own=nullptr) {
    float o=0, o2=0; const float bend=.030f*tiled(u,v,4,5,s+1)+.014f*tiled(u,v,11,13,s+2)+.0045f*tiled(u,v,37,31,s+5), lift=.02f*tiled(u,v,9,4,s+3)+.006f*tiled(u,v,31,23,s+6), q=plates(u+lift,v+bend,13,4,.42f,s+4,o), q2=plates(u+lift*1.4f,v+bend*.8f,27,11,.42f,s+7,o2); if (own) *own=o;
    // A deep furrow between plates, shallow ones across them; a plate is highest along its middle and torn at its sides.
    const float a=std::clamp((q-.01f)/.62f,0.f,1.f), b=std::clamp((q2+.02f)/.40f,0.f,1.f), one=std::pow(a,.62f)*(.80f+.20f*o), two=std::sqrt(b); return std::clamp(one*(.70f+.30f*two)+.05f*(o2-.5f)*a,0.f,1.f);
}
inline constexpr double kFurrow=.085;       // depth of a furrow, metres

/// The part of a place in the pictures a sheet shows.
struct Window { double u0=0, u1=1, v0=0, v1=1; };

struct Maker {
    Genome g; Body body; Dice dice; double H, R; int copy=0;
    explicit Maker(const Genome& q):g(q),dice(q.seed^0xa7b0),H(q.trunk),R(q.wide) {}
    std::vector<Sheet> all;
    struct Floor { V at; double out, in; }; struct Tree { V at; std::vector<double> ys, outs, open; struct Home { double y, a, dist, r; int kind; }; std::vector<Home> homes; }; struct House { V at; double r; }; std::vector<Floor> floors_; std::vector<House> houses_; V here{}; double turned=0;       // here: foot of the tree that is being built
    using Way=std::function<V(double)>; using Skin2=std::function<V(double,double)>; using Tone=std::function<V(const V&,const V&)>;

    /// What of the open sky a place sees, by what stands over it: for the shade the pictures cannot hold.
    double open(const V& p, const V& n) const {
        double o=1; for (const auto& f:floors_) { const double rr=std::hypot(p.x-f.at.x,p.z-f.at.z), over=f.at.y-.2-p.y; if (rr>f.out+1) continue; if (over>0) o*=1-.62*smooth(f.out+.8,f.out-1.6,rr)*std::exp(-over/3.4); else if (over>-1.6) o*=1-.35*smooth(f.in+1.1,f.in,rr)*std::exp(over/.5); }
        for (const auto& h:houses_) { const double d=std::hypot(p.x-h.at.x,p.z-h.at.z), up=p.y-h.at.y; if (up>-.12 && up<h.r*1.2 && d<h.r*1.75) { const double wall=std::max(0.,d-h.r); o*=(1-.55*std::exp(-wall/.28)*std::exp(-std::max(0.,up)/.5))*(1-.30*smooth(h.r*1.75,h.r*1.2,d)); } }
        return o*(.86+.14*n.y);
    }
    void put(Sheet&& s, const V& tint, bool shaded=true) { for (auto& p:s.points) p.tint=tint*(shaded ? open(p.p,p.n) : 1); all.push_back(std::move(s)); }
    Sheet blank(int what, int kind, int rows, int cols) const { const auto w=swatch(g,what,kind); Sheet s; s.what=what; s.limb=what*kKinds+kind; s.rows=std::max(2,rows); s.cols=std::max(1,cols)+1; s.long_=w.tall*w.dense; s.round=w.wide*w.dense; s.points.resize(std::size_t(s.rows*s.cols)); return s; }

    /// One sheet of a surface f(u,v); its normal points to where v turns against u by the right hand, as on the bodies of animals. plain: the
    /// same surface without what the picture's own normals already say.
    int draped=0;      // 1: a sheet laid over a body; 2: and it goes on past its sides, where the next one begins
    void sheet(int what, int kind, int rows, int cols, const Skin2& f, const Window& w={}, const V& tint={1,1,1}, const std::function<int(double)>& bone={}, const Skin2* plain=nullptr) {
        Sheet s=blank(what,kind,rows,cols); const Skin2& q=plain ? *plain : f; const double e=1e-3;
        if (draped) {      // laid over a body step by step: every place is dear, so the slope comes from the neighbours
            for (int i=0;i<s.rows;++i) for (int j=0;j<s.cols;++j) { const double u=double(i)/(s.rows-1), v=double(j)/(s.cols-1); Point& o=s.points[std::size_t(i*s.cols+j)]; o.p=f(u,v); o.u=float(mix(w.u0,w.u1,u)); o.v=float(mix(w.v0,w.v1,v)); o.joint[0]=std::uint8_t(bone ? bone(u) : 0); o.weight[0]=1; }
            const int R=s.rows-1, C=s.cols-1; std::vector<V> side[2]; if (draped==2) for (int i=0;i<=R;++i) { side[0].push_back(f(double(i)/R,-1./C)); side[1].push_back(f(double(i)/R,1+1./C)); }
            const auto at=[&](int i, int j) { return j<0 ? side[0][std::size_t(i)] : j>C ? side[1][std::size_t(i)] : s.points[std::size_t(i*s.cols+j)].p; }; bool closed=C>2 && draped==1; for (int i=0;i<=R && closed;++i) closed=len(at(i,0)-at(i,C))<1e-6;
            for (int i=0;i<=R;++i) for (int j=0;j<=C;++j) { const int l=j || draped==2 ? j-1 : closed ? C-1 : 0, r=j<C || draped==2 ? j+1 : closed ? 1 : C; const V n=cross(at(i,r)-at(i,l),at(std::min(R,i+1),j)-at(std::max(0,i-1),j)); s.points[std::size_t(i*s.cols+j)].n=len(n)>1e-14 ? unit(n) : V{0,1,0}; }
            put(std::move(s),tint); return; }
        for (int i=0;i<s.rows;++i) for (int j=0;j<s.cols;++j) { const double u=double(i)/(s.rows-1), v=double(j)/(s.cols-1); Point& o=s.points[std::size_t(i*s.cols+j)]; o.p=f(u,v); const double a=std::max(u-e,0.), b=std::min(u+e,1.), c=std::max(v-e,0.), d=std::min(v+e,1.);
            const V n=cross(q(u,d)-q(u,c),q(b,v)-q(a,v)); o.n=len(n)>1e-14 ? unit(n) : V{0,1,0}; o.u=float(mix(w.u0,w.u1,u)); o.v=float(mix(w.v0,w.v1,v)); o.joint[0]=std::uint8_t(bone ? bone(u) : 0); o.weight[0]=1; }
        put(std::move(s),tint);
    }
    /// A flat piece: middle, half its length, the way it looks, half its width.
    void quad(int what, int kind, const V& c, const V& U, const V& n, double half, const Window& w={}, const V& tint={1,1,1}, int rows=2) {
        Sheet s=blank(what,kind,rows,1); const V E=unit(cross(U,n))*half;
        for (int i=0;i<s.rows;++i) for (int j=0;j<2;++j) { const double u=double(i)/(s.rows-1); Point& o=s.points[std::size_t(i*2+j)]; o.p=c+U*(2*u-1)+E*(2*j-1); o.n=n; o.u=float(mix(w.u0,w.u1,u)); o.v=float(mix(w.v0,w.v1,j)); o.weight[0]=1; }
        put(std::move(s),tint);
    }
    /// A plank: half its length, the way up, half thickness and half width. which: one of the four planks of the picture.
    void plank(const V& c, const V& U, const V& up, double thin, double half, int which, double from, const V& tint, int rows=2) {
        const V side=unit(cross(U,up)), along=unit(U); const double L=len(U)*2/3.2, u0=std::min(from,std::max(0.,1-L)), u1=std::min(1.,u0+L), v0=(which+.02)/4, v1=(which+.98)/4, rim=.23*thin*2/.28; const Window face{u0,u1,v0,v1};
        quad(Boards,0,c+up*thin,U,up,half,face,tint,rows); if (copy<2) quad(Boards,0,c-up*thin,U,up*-1,half,face,tint*.8,rows);
        for (int s:{-1,1}) { quad(Boards,0,c+side*(s*half),U,side*s,thin,{u0,u1,v0+.02,v0+.02+rim},tint*.75); if (copy<2) quad(End,0,c+along*(s*len(U)),side*half,along*s,thin,{.1,.9,.42,.58},tint); }
    }
    int fewer(int n, int least) const { static constexpr double k[]{1,.55,.34,.2}; return std::max(least,int(std::lround(n*k[copy]))); }
    /// A round thing along a way, cut into pieces that share one place in the pictures.
    void tube(int what, int kind, const Way& way, const std::function<double(double)>& radius, double metres, int rows, int cols, const V& tint={1,1,1}, const std::function<int(double)>& bone={}) {
        const double piece=swatch(g,what,kind).tall, shift=part(mixed(int(all.size()),what,std::uint32_t(g.seed))); const int n=std::max(1,int(std::ceil(metres/piece-.05))), each=std::max(2,rows/n+1); const double used=std::min(1.,metres/n/piece), u0=n==1 ? shift*(1-used) : 0;
        for (int k=0;k<n;++k) sheet(what,kind,each,cols,[&,k](double u, double v) { const double t=(k+u)/n, h=.004; const V p=way(t), along=unit(way(std::min(1.,t+h))-way(std::max(0.,t-h))), side=unit(std::fabs(along.y)<.92 ? cross(V{0,1,0},along) : cross(V{1,0,0},along)), up=cross(along,side); const double a=2*kPi*v, r=radius(t); return p+side*(std::cos(a)*r)+up*(std::sin(a)*r); },{u0,u0+used,0,1},tint,bone);
    }
    /// A pole or a log from a to b, not quite straight, with sawn ends.
    void pole(const V& a, const V& b, double r0, double r1, int cols, double crook=.012, bool ends=true) {
        const double L=len(b-a), t0=dice.in(0,6.28), tone=dice.in(.82,1.12); const V along=unit(b-a), s=unit(std::fabs(along.y)<.9 ? cross(V{0,1,0},along) : cross(V{1,0,0},along)), q=cross(along,s); const double c=copy<2 ? crook*L : 0;
        const auto way=[=](double t) { const double w=std::sin(kPi*t)*c; return mix(a,b,t)+s*(w*std::sin(t0+t*2.4))+q*(w*std::cos(t0+t*3.1)); };
        tube(Bark,1,way,[=](double t) { return mix(r0,r1,t); },L,copy ? 2 : std::max(3,int(L/.7)+1),copy ? std::max(4,cols*2/3) : cols,V{tone,tone,tone*.98});
        if (ends && copy<2 && r1>.03) for (int e:{0,1}) { const V n=e ? along : along*-1, at=e ? b : a; const double r=e ? r1 : r0; const V x=unit(cross(std::fabs(n.y)<.9 ? V{0,1,0} : V{1,0,0},n)), y=cross(n,x); sheet(End,0,2,copy ? 5 : cols,[=](double u, double v) { const double w=2*kPi*v; return at+n*.002+(x*std::cos(w)+y*std::sin(w))*(r*(1-u)*.99); },{}); auto& last=all.back(); for (int i=0;i<last.rows;++i) for (int j=0;j<last.cols;++j) { auto& p=last.points[std::size_t(i*last.cols+j)]; const double w=2*kPi*j/(last.cols-1), h=i ? 0 : .49; p.n=n; p.u=float(.5+h*std::sin(w)); p.v=float(.5+h*std::cos(w)); } }
    }
    /// Cord wound round a joint.
    void lash(const V& at, const V& along, double r, double wide) {
        if (copy>0) return; const V d=unit(along); tube(Rope,1,[=](double t) { return at+d*(wide*(t-.5)); },[=](double t) { return r*(1+.10*std::sin(kPi*t)); },wide,3,6,V{1,1,1}*dice.in(.8,1.1));
    }
    /// The bark of the trunk: thinner upwards, fins at the foot.
    double fin(double a, double y) const { a+=turned; double f=0; for (int i=0;i<g.arms;++i) { double d=std::fmod(a-2*kPi*(i+.35*std::sin(i*2.7))/g.arms+20*kPi,2*kPi); d=std::min(d,2*kPi-d); const double w=.10+.10*std::max(0.,y)/H*8; f=std::max(f,std::exp(-d*d/(w*w))*(1+.35*std::sin(i*1.9))); } return f; }
    double thick(double y) const { const double q=std::clamp(y/H,0.,1.); return R*(.20+.80*std::pow(1-q,.8))*std::sqrt(std::max(0.,1-std::pow(q,14.)*.95)); }
    V middle(double y) const { const double q=std::max(0.,y/H); return here+V{R*.9*std::sin(q*3.1+g.trunk+turned)*q,0,R*.8*std::sin(q*2.3+g.wide+turned)*q}; }
    V trunk(double a, double y, double off=0) const { const double low=std::exp(-std::max(0.,y+.4)/(H*.055)), r=thick(y)*(1+.05*std::sin(a*5+y*.35)+.035*std::sin(a*9-y*.5)+.02*std::sin(a*4-y*1.3))+R*(2.3)*low*fin(a,y)+off; return middle(y)+V{std::cos(a)*r,y,std::sin(a)*r}; }

    void leaf(V root, V out, double L, double w, int kind, int bone, int few, double sag, double twist, const V& tint) {
        out=unit(out); const V side=unit(cross(out,V{0,1,0})+V{1e-6,0,0}); const double wide=w*(few>1 ? .72*std::sqrt(double(few))*1.15 : 1);
        const auto way=[=](double q) { return root+out*(L*(.62*q-.22*q*q))-V{0,1,0}*(L*sag*.80*q*q); };
        sheet(Leaf,kind,copy==0 ? 5 : copy==1 ? 4 : 3,copy<2 ? 2 : 1,[=](double u, double v) { const double q=u, across=(v-.5)*2, W=wide*std::pow(std::sin(kPi*std::min(1.,.10+.90*q)),.75)*(1-.25*q); const V p=way(q), along=unit(way(std::min(1.,q+.02))-way(std::max(0.,q-.02))), s=unit(side*std::cos(twist*q)+cross(along,side)*std::sin(twist*q)), up=unit(cross(s,along)); return p-s*(across*W)+up*(-W*.32*across*across); },{},tint,[=](double) { return bone; });
        // The other face of the same leaf.
        Sheet back=all.back(); for (int i=0;i<back.rows;++i) std::reverse(back.points.begin()+i*back.cols,back.points.begin()+(i+1)*back.cols); for (auto& p:back.points) { p.p=p.p-p.n*.004; p.n=p.n*-1; p.tint=p.tint*.92; } all.push_back(std::move(back));
    }
    /// A few leaves out of one root: ferns in the furrows of the trunk and at its foot.
    void fern(const V& root, const V& out, double L) {
        const int n=copy ? 5 : 8; const double t0=dice.in(0,6.28), tone=dice.in(.7,1.1); const V x=unit(cross(out,V{0,1,0})+V{1e-6,0,0}), y=cross(x,out);
        for (int i=0;i<n;++i) { const double a=t0+2*kPi*i/n; leaf(root,unit(out*.8+x*std::cos(a)+y*(std::sin(a)*.8)+V{0,.35,0}),L*dice.in(.7,1.15),L*.09,0,0,1,dice.in(.5,.9),0,V{.62,.70,.40}*tone); }
    }

    /// Where a line on a deck lies on it: from the trunk to the rim, out of the gap for the stairs. Calls run(a,b) for each part.
    template<class Run> void across(const V& m, const V& p, const V& d, double in, double out, const std::function<double(double)>& rim, double from, double gap, double least, const Run& run) const {
        double start=1e9; for (double t=-out*1.2;t<=out*1.2+.1;t+=.08) { const V q=p+d*t; const double r=std::hypot(q.x-m.x,q.z-m.z), a=std::fmod(std::atan2(q.z-m.z,q.x-m.x)-from+20*kPi,2*kPi); const bool on=r>in && r<rim(a+from) && a>=gap && t<=out*1.2; if (on && start>1e8) start=t; if (!on && start<1e8) { if (t-start>least) run(start,t-.04); start=1e9; } }
    }
    void deck(int k, double y, double out, double from, double gap) {        // gap: an arc left free for the stairs, radians
        const V m=middle(y); const double in=thick(y)*1.02, T=.036, turn=from+1.1+k*.7; const auto rim=[=](double a) { return out*(1+.035*std::sin(a*3+k)+.015*std::sin(a*11)); }; const V d{std::cos(turn),0,std::sin(turn)}, s{-std::sin(turn),0,std::cos(turn)}, up{0,1,0};
        // Planks side by side, with joints over the joists, no two of one length.
        const int each=copy<2 ? 1 : 4; const double wide=.268*each, step=wide+(copy<2 ? .014 : .02); const int n=int(out*1.05/step)+1;
        for (int i=-n;i<=n;++i) { const V p=m+s*(i*step)+V{0,y-T,0}; across(m,p,d,in*.96,out,rim,from,gap,.4,[&](double a, double b) {
                a+=dice.in(-.10,.08); b+=dice.in(-.08,.10); double t=a; const double first=dice.in(1.5,3.1); bool one=true; while (t<b-.05) { double e=std::min(b,t+(one ? first : 3.1)); if (b-e<.5) e=b; if (e-t>3.19) e=t+3.1; one=false; const double tone=dice.in(.72,1.12), warm=dice.in(-.05,.05); const V c=p+d*((t+e)*.5)+V{0,copy<2 ? dice.in(-.008,.008) : 0,0};
                    if (copy<2) plank(c,d*((e-t)*.5-.006),unit(up+s*dice.in(-.02,.02)),T,wide*.5,int(dice.pick(4)),dice.in(0,1),V{tone+warm,tone,tone-warm},copy ? 2 : 1+std::max(1,int((e-t)/.55)));
                    else { const double L=std::min(1.,(e-t)/3.2); quad(Boards,0,c+up*T,d*((e-t)*.5),up,wide*.5,{0,L,0,1},{.92,.92,.92}); quad(Boards,0,c-up*(T+.1),d*((e-t)*.5),up*-1,wide*.5,{0,L,0,1},{.5,.5,.5}); }
                    t=e; } }); }
        if (copy==3) return;
        // Joists under the planks, a ring of logs under the joists, struts out of the trunk under the ring.
        const double r1=.085, r2=.125, y1=y-2*T-r1, y2=y1-r1-r2+.02, ring=out*.76; const int sides=copy<2 ? 9 : 5;
        if (copy<2) for (double q=-out;q<=out;q+=1.45) { const V p=m+d*q+V{0,y1,0}; across(m,p,s,in*.96,out,rim,from,gap,.8,[&](double a, double b) { pole(p+s*(a-.05),p+s*(b-.12),r1*dice.in(.9,1.1),r1*dice.in(.85,1.),sides,.004); }); }
        const int struts=copy<2 ? 11 : 7; std::vector<V> heads; for (int i=0;i<struts;++i) { const double a=from+2*kPi*(i+.5)/struts+dice.in(-.06,.06); heads.push_back(m+V{std::cos(a)*ring,y2,std::sin(a)*ring}); }
        for (int i=0;i<struts;++i) { const V& h=heads[std::size_t(i)]; const V o=unit(V{h.x-m.x,0,h.z-m.z}); const V a=h, b=heads[std::size_t((i+1)%struts)], w=unit(b-a); pole(a-w*.35,b+w*.2+V{0,i%2 ? .05 : 0,0},r2,r2*.92,sides,.006);
            const double low=y-out*dice.in(.50,.60); const V mid=middle(low), foot=mid+o*(thick(low)*.93)+V{0,low,0}; pole(foot,h+o*.22+V{0,-r2*.6,0},.165,.12,sides,.02); lash(h,h-foot,r2*1.75,.30); lash(h+w*.2,w,r2*1.12,.22); lash(foot+unit(h-foot)*.55,h-foot,.17,.16); }
        if (copy>1) return;
        // Railing: posts on the edge, crooked poles tied to them, wattle in some of the bays.
        const int posts=int((2*kPi-gap)*out/1.35); V before{}; double had=0; bool any=false;
        for (int i=0;i<=posts;++i) { const double a=from+gap+(2*kPi-gap)*i/posts, r=rim(a)*.965; const bool door=k==0 && std::fabs(std::remainder(a-from-.35,2*kPi))<.62/out; const V p=m+V{std::cos(a)*r,y-.32,std::sin(a)*r}; const double tall=dice.in(1.30,1.55); const V top=p+V{dice.in(-.05,.05),tall,dice.in(-.05,.05)};
            pole(p,top,.055,.043,7,.012); if (any && !door) { const double h1=.92+had*.02+.32, h0=.50+.32; const V w=unit(p-before); for (double h:{h0,h1}) { const V q=before+V{0,h+dice.in(-.03,.03),0}, e=p+V{0,h+dice.in(-.03,.03),0}; pole(q-w*dice.in(.10,.30),e+w*dice.in(.10,.30),dice.in(.030,.040),dice.in(.026,.034),6,.02); lash(e,V{0,1,0},.064,.10); }
                if (dice.luck(.34)) for (int face:{-1,1}) { const V o=unit(V{std::cos(a),0,std::sin(a)}), c=mix(before,p,.5)+V{0,.36+.42,0}+o*(.012*face); const double half=len(p-before)*.5; const double from2=dice.in(0,1-half*2/1.6-.01); quad(Weave,0,c,V{0,.40,0},o*face,half,{.1,.6,from2,from2+half*2/1.6},V{.95,.93,.9}); } }
            before=p; had=dice.in(-1,1); any=true; }
    }

    /// Straw that hangs over the edge of a layer.
    void tufts(const V& m, double z, double w, double fall, int n, const V& tint) {
        for (int i=0;i<n;++i) { const double a=2*kPi*(i+dice.in(0,1))/n, L=dice.in(.10,.30), half=dice.in(.02,.055); const V o{std::cos(a),0,std::sin(a)}, s{-std::sin(a),0,std::cos(a)}, p=m+o*(w-.05)+V{0,z+dice.in(.01,.05),0}, down=unit(o*dice.in(.45,1.)-V{0,fall*dice.in(.9,1.5),0}+s*dice.in(-.35,.35)); const V n2=unit(cross(cross(down,unit(cross(o+V{0,1,0},down))),down)*1); const V face=dot(n2,o+V{0,1,0})>0 ? n2 : n2*-1;
            const double v=dice.in(0,.95), tone=dice.in(.65,1.1); Sheet q=blank(Thatch,0,2,1); const V E=unit(cross(down,face))*half; for (int r=0;r<2;++r) for (int c=0;c<2;++c) { Point& t=q.points[std::size_t(r*2+c)]; t.p=p+down*(r ? 0. : L)+E*((2*c-1)*(r ? 1. : .35))+face*.02; t.n=face; t.u=r ? .28f : .02f; t.v=float(v+c*.03); t.weight[0]=1; } if (dot(cross(q.points[1].p-q.points[0].p,q.points[2].p-q.points[0].p),face)<0) for (int r=0;r<2;++r) std::swap(q.points[std::size_t(r*2)].p,q.points[std::size_t(r*2+1)].p); put(std::move(q),tint*tone); }
    }
    void hut(double y, double a, double dist, double r, int kind) {
        const V m=middle(y)+V{std::cos(a)*dist,y,std::sin(a)*dist}; const double h=r*1.12, door=a+.35, lean=dice.in(-.05,.05); const int parts=copy<2 ? 6 : copy==2 ? 4 : 3;
        const auto wall=[=](double b, double q, double off=0) { const double w=r*(1-.05*q)+off; return m+V{std::cos(b)*w,h*q,std::sin(b)*w}; };
        const int tiers=copy<2 ? 2 : 1; for (int t=0;t<tiers;++t) for (int i=0;i<parts;++i) { const double b0=2*kPi*i/parts, b1=2*kPi*(i+1)/parts, tone=dice.in(.85,1.05); sheet(Weave,0,copy<2 ? 3 : 2,copy<2 ? 4 : 2,[=](double u, double v) { return wall(mix(b1,b0,v),(t+u)/tiers); },{0,std::min(1.,h/tiers/1.6),0,1},{tone,tone,tone}); }
        const auto outward=[=](double b) { return V{std::cos(b),0,std::sin(b)}; };
        if (copy<2) { const int posts=9; for (int i=0;i<posts;++i) { const double b=door+.26*(1.7/r)+(2*kPi-.52*(1.7/r))*i/(posts-1); pole(wall(b,-.03,.02),wall(b,1.06,.02),.062,.052,7,.01); }
            for (double q:{.03,.50,.985}) for (int i=0;i<posts-1;++i) { const double b=door+.26*(1.7/r)+(2*kPi-.52*(1.7/r))*i/(posts-1), e=door+.26*(1.7/r)+(2*kPi-.52*(1.7/r))*(i+1)/(posts-1); pole(wall(b,q,.045)-outward(b+kPi/2)*.10,wall(e,q,.045)+outward(e+kPi/2)*.10,.036,.032,6,.008,false); if (q>.4) lash(wall(b,q,.03),V{0,1,0},.075,.12); } }
        // The roof: layers of straw, each with a cut edge of its own and loose ends over it.
        const int layers=copy==0 ? 5 : copy==1 ? 4 : copy==2 ? 2 : 1; const double tall=r*1.75, eave=r*1.48, drop=r*.30; const V tone=kind%3==0 ? V{1,.98,.94} : kind%3==1 ? V{.80,.80,.80} : V{.88,.92,.76};
        const auto shape=[=](double q) { const double w=eave*std::pow(1-q,1.10)+.05; return V{w,h-drop+(tall+drop)*(.90*q+.10*q*q),0}; };
        const auto on=[=](double b, double w, double z) { const double q=std::clamp((z-h+drop)/(tall+drop),0.,1.); return m+V{std::cos(b)*w+lean*tall*q*q,z,std::sin(b)*w+lean*.6*tall*q*q}; };
        for (int l=0;l<layers;++l) { const double q0=double(l)/layers, q1=std::min(1.,double(l+1)/layers+.04); const V lo=shape(q0), hi=shape(q1); const double thickness=copy<2 ? .11 : .05, L=std::min(1.,len(hi-lo)/1.2); const int round=std::max(copy<2 ? 3 : 2,int(std::ceil(2*kPi*lo.x/2.4))); const double own=dice.in(.88,1.08), wave=dice.in(0,6);
            for (int i=0;i<round;++i) { const double b0=2*kPi*i/round, b1=2*kPi*(i+1)/round; const auto edge=[=,this](double b) { return copy<2 ? .030*std::sin(b*5+wave)+.018*std::sin(b*13+wave*2) : 0.; };
                sheet(Thatch,0,copy<2 ? 4 : 2,copy==0 ? 8 : copy==1 ? 5 : 4,[=](double u, double v) { const double b=mix(b1,b0,v), puff=thickness*(1-.75*u)+.02*std::sin(kPi*u); return on(b,mix(lo.x+edge(b),hi.x,u)+puff*.6,mix(lo.y+edge(b),hi.y,u)+puff*.7); },{0,L,0,1},tone*own);
                if (copy<2) sheet(Thatch,0,2,copy==0 ? 8 : 5,[=](double u, double v) { const double b=mix(b1,b0,v); return on(b,lo.x+edge(b)+thickness*.6*u-(1-u)*.10,lo.y+edge(b)+thickness*.7*u-(1-u)*.02); },{.02,.12,0,1},tone*(own*.55));
                if (l==0) sheet(Thatch,0,2,copy<2 ? 6 : 3,[=](double u, double v) { const double b=mix(b0,b1,v); return on(b,mix(lo.x+edge(b),r*.92,u),mix(lo.y+edge(b),h*1.0,u)); },{.3,.8,0,1},tone*.42); }
            if (copy==0) tufts(on(0,0,lo.y)-V{0,lo.y,0},lo.y+thickness*.5,lo.x+thickness*.5,1.,int(lo.x*80),tone*own); }
        if (copy<2) { const V top=on(0,0,h+tall*.93); for (int i=0;i<3;++i) { const double b=i*2.1+kind; pole(top+outward(b)*-.12-V{0,.25,0},top+outward(b)*.24+V{0,.62,0},.030,.022,6,.01); } lash(top+V{0,.02,0},V{0,1,0},.115,.20);
            const int rafters=copy ? 0 : 14; for (int i=0;i<rafters;++i) { const double b=2*kPi*(i+.3)/rafters; const V lo=shape(0.); pole(on(b,r*.9,h*1.0-.02),on(b,lo.x-.03,lo.y-.05),.034,.028,6,0); } }
        if (copy==3) return;
        // A doorway with posts, a lintel and a hide drawn half across; round windows of thin horn; a light by the door.
        const double half=.40/r, high=std::min(.90,1.72/h); const auto patch=[&](int what, double at, double low, double top, double w, const V& tint, double off, const Window& win) { sheet(what,0,copy<2 ? 7 : 3,copy<2 ? 8 : 4,[=](double u, double v) { const double q=mix(low,top,u), c=std::sqrt(std::max(0.,1-std::pow(std::fabs(2*u-1),what==Lamp ? 2. : 40.))); return wall(at-(v-.5)*2*w*c,q,off); },win,tint); };
        patch(Hide,door,.0,high,half,{.05,.045,.04},.03,{}); for (int side:{-1,1}) patch(Lamp,door+side*1.25,.40,.40+.50/h,.25/r,{1,1,1},.035,{});
        if (copy<2) { for (int side:{-1,1}) pole(wall(door+side*half*1.08,-.02,.07),wall(door+side*half*1.08,high+.05,.07),.058,.050,7,.012); pole(wall(door-half*1.5,high,.12),wall(door+half*1.5,high+.01,.12),.055,.05,7,.01); for (int side:{-1,1}) lash(wall(door+side*half*1.08,high,.10),V{0,1,0},.085,.14);
            sheet(Hide,0,copy ? 4 : 9,copy ? 6 : 16,[=](double u, double v) { const double fold=.035*std::sin(v*21)*(1.1-.8*u), b=door+half*(1.-mix(1.25,1.0,u)*v); return wall(b,mix(.03+.02*std::sin(v*9),high-.01,u),.085+fold); },{0,1,0,1},V{.95,.9,.85});
            for (int side:{-1,1}) { const double at=door+side*1.25, q=.40+.25/h; const auto way=[=](double t) { const double e=2*kPi*t; return wall(at+.27/r*std::sin(e),q+.27/h*std::cos(e),.05); }; tube(Bark,1,way,[](double) { return .026; },1.7,copy ? 9 : 17,5); if (copy==0) for (int bar:{-1,0,1}) { pole(wall(at+bar*.11/r,q-.24/h,.055),wall(at+bar*.11/r,q+.24/h,.055),.010,.010,4,0,false); pole(wall(at-.24/r,q+bar*.11/h,.055),wall(at+.24/r,q+bar*.11/h,.055),.010,.010,4,0,false); } }
            lantern(wall(door+half*2.1,high+.16,.34)); }
    }
    /// A light in a gourd of thin horn, hung on a cord.
    void lantern(const V& top) {
        const V c=top-V{0,.42,0}; tube(Rope,0,[=](double t) { return mix(top,c+V{0,.14,0},t); },[](double) { return .009; },.3,2,4);
        sheet(Lamp,0,copy ? 5 : 9,copy ? 7 : 12,[=](double u, double v) { const double w=.105*std::pow(std::sin(kPi*mix(.07,.95,u)),.8), b=-2*kPi*v; return c+V{std::cos(b)*w,mix(-.14,.14,u),std::sin(b)*w}; },{.2,.8,.2,.8}); lash(c+V{0,.135,0},V{0,1,0},.035,.04);
    }
    /// A basket, rows of wattle round a hollow.
    void basket(const V& at, double r, double tall) {
        const double v0=dice.in(0,.4), tone=dice.in(.7,1.05); const auto side=[=](double v, double q, double w) { const double a=-2*kPi*v, k=w*(.78+.32*std::sin(kPi*(.15+.6*q))); return at+V{std::cos(a)*k,tall*q,std::sin(a)*k}; };
        sheet(Weave,0,copy ? 3 : 6,copy ? 8 : 14,[=](double u, double v) { return side(v,u,r); },{.1,.1+tall/1.6,v0,v0+.6},{tone,tone,tone}); sheet(Weave,0,2,copy ? 8 : 14,[=](double u, double v) { return side(1-v,mix(.35,1.,u),r*.93); },{.1,.4,v0,v0+.6},V{.35,.33,.3}); sheet(Thatch,0,2,8,[=](double u, double v) { return side(v,.5,r*.93*(1-u)); },{.2,.6,0,.4},V{.55,.5,.42});
        tube(Rope,0,[=](double t) { return side(-t,1.,r*.97); },[](double) { return .018; },2*kPi*r,copy ? 9 : 15,5);
    }
    void firewood(const V& at, double turn, int rows) {
        const V d{std::cos(turn),0,std::sin(turn)}, s{-std::sin(turn),0,std::cos(turn)}; for (int j=0;j<rows;++j) for (int i=0;i<rows+2-j;++i) { const double r=dice.in(.055,.075); const V c=at+s*((i-(rows+1-j)*.5)*.145)+V{0,.07+j*.122,0}+d*dice.in(-.04,.04); pole(c-d*.27,c+d*.27,r,r*.95,7,0); }
    }
    void stairs(double y0, double y1, double a0, double turn) {
        if (copy==3) return; const int n=std::max(3,int(std::ceil((y1-y0)/(copy<2 ? .25 : .5)))); const double out=1.32; const auto at=[=,this](double t, double r) { const double y=mix(y0,y1,t), a=a0+turn*t; return middle(y)+V{std::cos(a)*(thick(y)+r),y,std::sin(a)*(thick(y)+r)}; };
        const double run=std::fabs(turn)*(thick((y0+y1)*.5)+.8), L=std::hypot(run,y1-y0);
        // Treads are split logs: one end sits in the trunk, the other on a log that climbs along with them.
        for (int i=0;i<n;++i) { const double t=(i+.5)/n, half=std::clamp(run/n*.60,.13,.21)*(copy<2 ? 1 : 1.7), tone=dice.in(.75,1.1); const V in=at(t,-.12), end=at(t,out+dice.in(.0,.10)); plank((in+end)*.5,(end-in)*.5,{0,1,0},.048,half,int(dice.pick(4)),dice.in(0,1),{tone,tone*.98,tone*.95}); }
        for (double r:{.38,out-.12}) if (r>1 || copy==0) tube(Bark,1,[=](double t) { return at(t,r)-V{0,.15,0}; },[](double) { return .095; },L,copy<2 ? 60 : 16,copy ? 5 : 8);
        if (copy>1) return; const int props=std::max(3,int(L/1.9)); V last{}; for (int i=0;i<=props;++i) { const double t=double(i)/props; if (i && i<props) { const double y=mix(y0,y1,t); const V head=at(t,out-.12)-V{0,.24,0}, low=at(t,-.15)-V{0,1.25+.1*std::sin(y),0}; pole(low,head,.085,.070,7,.015); lash(head,head-low,.10,.20); }
            const V foot=at(t,out-.03)-V{0,.10,0}, top=foot+V{0,1.18,0}; pole(foot,top,.044,.036,6,.012); if (i) { const V w=unit(top-last); pole(last-V{0,.13,0}-w*.15,top-V{0,.13,0}+w*.15,.034,.029,6,.015); pole(last-V{0,.62,0}-w*.1,top-V{0,.62,0}+w*.1,.027,.023,5,.02); lash(top-V{0,.13,0},V{0,1,0},.055,.09); } last=top; }
    }
    void ladder(double y, double a, double dist) {
        if (copy==3) return; const V m=middle(y)+V{std::cos(a)*dist,0,std::sin(a)*dist}, s{-std::sin(a),0,std::cos(a)};
        for (int side:{-1,1}) tube(Rope,0,[=](double t) { return m+s*(side*.27+.02*std::sin(t*9))+V{0,mix(y+.9,-.1,t),0}; },[](double) { return .024; },y+1,copy ? 8 : 24,copy ? 3 : 6);
        const int n=int(y/(copy==0 ? .34 : .68)); for (int i=0;i<n;++i) { const double h=(i+.6)*y/n; pole(m+s*-.36+V{0,h,0},m+s*.36+V{0,h+dice.in(-.02,.02),0},.032,.028,copy ? 4 : 7,.01); for (int side:{-1,1}) lash(m+s*(side*.27)+V{0,h,0},s,.040,.07); }
    }

    /// Where the tree stands, its decks and the huts on them.
    Tree plan() {
        Tree q; const int decks=std::max(1,g.legs); q.at={};
        for (int k=0;k<decks;++k) { const double y=H*mix(.21,.60,decks>1 ? double(k)/(decks-1) : 0); q.ys.push_back(y); q.outs.push_back(thick(y)+std::max(3.6,R*1.55)*(1-.14*k)*dice.in(.93,1.07)); q.open.push_back(dice.in(0,2*kPi)); }
        for (int k=0;k<decks;++k) { const double gap=k ? .75 : 0, y=q.ys[std::size_t(k)], out=q.outs[std::size_t(k)], room=out-thick(y); floors_.push_back({middle(y)+V{0,y,0},out,thick(y)});
            const int huts=std::max(1,3-k); for (int i=0;i<huts;++i) { const double r=std::min(room*.36,1.75)*dice.in(.9,1.05), a=q.open[std::size_t(k)]+gap+1.0+(2*kPi-gap-1.6)*(i+.5)/huts; q.homes.push_back({y,a,thick(y)+room*.48,r,i+k}); houses_.push_back({middle(y)+V{std::cos(a)*(thick(y)+room*.48),y,std::sin(a)*(thick(y)+room*.48)},r}); } }
        return q;
    }
    void grow() {
        dice=Dice(g.seed^0xa7b0); floors_.clear(); houses_.clear(); here={}; turned=0; const Tree tree=plan(); std::size_t h=0;
        dice=Dice(g.seed^0x77e1); trunks(std::uint32_t(g.seed)); decks(tree,h); dice=Dice(g.seed^0xb0b5); crown();
    }
    void trunks(std::uint32_t own) {
        // Trunk: nine strips round, pieces of them one over the other. At the foot they are laid by the way round the fins, higher up evenly.
        // The furrows of the lower floors stand in the mesh as well as in the picture.
        const double piece=4.4; const int floors=std::max(4,int(std::ceil(H/piece))), strips=9; constexpr int N=360; std::vector<double> way(N+1,0.);
        for (int i=0;i<N;++i) way[std::size_t(i+1)]=way[std::size_t(i)]+len(trunk(2*kPi*(i+1)/N,.6)-trunk(2*kPi*i/N,.6));
        const auto angle=[&](double part, double y) { const double want=part*way.back(); const int i=std::clamp(int(std::upper_bound(way.begin(),way.end(),want)-way.begin())-1,0,N-1); return 2*kPi*mix((i+(want-way[std::size_t(i)])/std::max(way[std::size_t(i+1)]-way[std::size_t(i)],1e-9))/N,part,smooth(.6,H*.22,y)); };
        for (int k=0;k<floors;++k) for (int i=0;i<strips;++i) { const double y0=k ? H*std::pow(double(k)/floors,1.08) : -2.5, y1=H*std::pow(double(k+1)/floors,1.08); const double deep=k<7 ? kFurrow*(copy==0 ? 1.25 : 1) : 0;
            const Window w; const Skin2 plain=[&,i](double u, double v) { const double y=mix(y0,y1,u); return trunk(angle((i+1-v)/strips,y),y); }; const Skin2 cut=[&,i](double u, double v) { const double y=mix(y0,y1,u); return trunk(angle((i+1-v)/strips,y),y,deep*(furrows(float(mix(w.u0,w.u1,u)),float(mix(w.v0,w.v1,v)),own)-.62)); };
            const int rows=k<3 ? fewer(16,3) : k<7 ? fewer(11,2) : fewer(5,2), cols=k<3 ? fewer(30,3) : k<7 ? fewer(18,2) : fewer(6,2);
            sheet(Bark,0,rows,cols,deep>0 && copy<2 ? cut : plain,w,{1,1,1},[&](double u) { return mix(y0,y1,u)>H*.55 ? 1 : 0; },&plain);
            for (auto& p:all.back().points) { const double a=std::atan2(p.p.z-middle(p.p.y).z,p.p.x-middle(p.p.y).x), wet=.5+.5*std::sin(a*2+1+p.p.y*.09), foot=smooth(5.5,.2,p.p.y+std::sin(a*7)*1.2), moss=std::clamp(.55*foot+.35*smooth(.45,.95,wet)*smooth(H*.6,H*.1,p.p.y),0.,1.), streak=1-.30*smooth(.35,.9,std::sin(a*23+std::sin(p.p.y*.4)))*smooth(.2,.8,.5+.5*std::sin(a*3+2)); const V t=mix(V{1,1,1},V{.68,.86,.42},moss)*(streak*(1-.45*smooth(.9,-.2,p.p.y))); p.tint={p.tint.x*t.x,p.tint.y*t.y,p.tint.z*t.z}; } }
        // What has settled on the trunk.
        if (copy<2) for (int i=0;i<44;++i) { const double y=std::pow(dice.in(.02,1.),1.5)*H*.5, a=dice.in(0,2*kPi); const V p=trunk(a,y,-.03); fern(p,V{std::cos(a),.15,std::sin(a)},dice.in(.45,.95)); }
    }
    /// Decks and what stands on them. h: how many huts there are already.
    void decks(const Tree& t, std::size_t& h) {
        const int many=int(t.ys.size()); for (int k=0;k<many;++k) { const double gap=k ? .75 : 0, y=t.ys[std::size_t(k)], out=t.outs[std::size_t(k)], from=t.open[std::size_t(k)]; deck(k,y,out,from,gap); const V m=middle(y)+V{0,y,0};
            for (std::size_t n=0, i=0;n<t.homes.size();++n) { if (t.homes[n].y!=y) continue; const auto& q=t.homes[n]; struct Next { std::size_t &a, &b; ~Next() { ++a; ++b; } } next{h,i}; hut(q.y,q.a,q.dist,q.r,q.kind); if (copy<2) { const V c=houses_[h].at; const V side{-std::sin(q.a),0,std::cos(q.a)}, o{std::cos(q.a),0,std::sin(q.a)}; basket(c+side*(q.r+.42)+o*.55,.26,.40); if (i%2==0) basket(c+side*(q.r+.55)-o*.05,.19,.30); else firewood(c-side*(q.r+.45)+o*.3,q.a,3); } }
            if (copy<2) for (int i=0;i<5;++i) { const double a=from+gap+.35+(2*kPi-gap-.5)*(i+.5)/5; const V p=m+V{std::cos(a)*out*.93,1.62,std::sin(a)*out*.93}; pole(p-V{0,1.95,0},p+V{0,.05,0},.046,.036,6,.01); const V tip=p-V{std::cos(a),0,std::sin(a)}*.45+V{0,.10,0}; pole(p-V{0,.08,0},tip,.026,.018,5,.01); lantern(tip); }
            if (k) stairs(t.ys[std::size_t(k-1)],y-.05,from+gap*.5-2*kPi*.62,2*kPi*.62); }
        ladder(t.ys[0],t.open[0]+.35,t.outs[0]+.12);
    }
    /// The crown of a broad-leaved giant: boughs, twigs and leaves.
    void crown() {
        const int boughs=19, few=copy==0 ? 1 : copy==1 ? 2 : copy==2 ? 4 : 9; int count=0;
        for (int b=0;b<boughs;++b) { const double q=double(b)/(boughs-1), y=H*mix(.50,.95,std::pow(q,.85)), a=b*2.39996+dice.in(-.25,.25), L=g.deep*mix(1.,.42,std::pow(q,1.4))*dice.in(.88,1.1), rise=mix(.16,.75,q); const int bone=2+b%4; const V d{std::cos(a),0,std::sin(a)}, s{-std::sin(a),0,std::cos(a)}, foot=middle(y)+V{0,y,0}+d*(thick(y)*.4); const double bend=dice.in(-.20,.20), r0=thick(y)*.42;
            const auto way2=[=](double t) { return foot+d*(L*t)+s*(L*bend*std::sin(kPi*t*.9)*t)+V{0,L*(rise*t+.18*std::sin(kPi*t)-.20*t*t),0}; }; const auto hold=[=](double t) { return t<.12 ? 1 : bone; };
            tube(Bark,0,way2,[=](double t) { return r0*std::pow(1-t,.8)+.05; },L,fewer(22,6),fewer(12,3),V{.95,.95,.9},hold);
            const int twigs=15; for (int k=0;k<twigs;++k) { const double t=.20+.79*k/(twigs-1), side=k%2 ? 1 : -1, l=L*.40*(1.15-t*.6)*dice.in(.8,1.2); const V root=way2(t), o=unit(d*.55+s*(side*dice.in(.65,1.05))+V{0,dice.in(.05,.45),0}); const auto twig=[=](double p) { return root+o*(l*p)-V{0,l*.16*p*p,0}; };
                if (copy<3) tube(Bark,1,twig,[=](double p) { return (r0*.26*(1-t*.6)+.02)*(1-p*.8); },l,fewer(6,3),fewer(6,3),V{.55,.50,.45},hold);
                const int leaves=11; for (int j=0;j<leaves;++j) { const double p=.15+.85*(j+dice.next()%1000/1000.)/leaves, turn=dice.in(0,2*kPi), long_=g.shag*dice.in(.7,1.2), w=g.shag*dice.in(.10,.15); const V out=unit(o*.6+s*std::cos(turn)+V{0,.35+.5*std::sin(turn),0}+d*(.7*std::sin(turn*1.7))); const int kind=dice.luck(.12) ? 1 : 0; const double sag=dice.in(.75,1.25), twist=dice.in(-.5,.5), tone=dice.in(.78,1.12); if ((count++)%few) continue; const double inside=.50+.50*smooth(.15,.85,t*.7+p*.3); leaf(twig(std::min(p,1.)),out,long_,w*(few>1 ? std::sqrt(double(few)) : 1),kind,bone,few,sag,twist,V{1,1,1}*std::min(1.,tone*inside)); } } }
    }

    Body make(bool whole) {
        body.genome=g; const auto bone=[&](const char* n, int parent, V at) { body.bones.push_back({n,parent,at}); }; bone("root",-1,{0,0,0}); bone("trunk",0,middle(H*.5)+V{0,H*.5,0}); for (int i=0;i<4;++i) bone(i==0 ? "bough1" : i==1 ? "bough2" : i==2 ? "bough3" : "bough4",1,middle(H*.7)+V{0,H*.7,0});
        for (copy=whole ? 0 : kCopies-1;copy<kCopies;++copy) { all.clear(); grow(); for (auto& q:all) for (auto& p:q.points) p.tint=mix(V{1,1,1},p.tint,.58); body.copies.push_back(std::move(all)); all={}; }
        V lo{1e9,1e9,1e9}, hi{-1e9,-1e9,-1e9}; for (const auto& s:body.copies[0]) for (const auto& p:s.points) { lo={std::min(lo.x,p.p.x),std::min(lo.y,p.p.y),std::min(lo.z,p.p.z)}; hi={std::max(hi.x,p.p.x),std::max(hi.y,p.p.y),std::max(hi.z,p.p.z)}; }
        Clip c; c.name="Idle"; c.seconds=9; c.turns.assign(body.bones.size(),std::vector<Q>(kKeys)); c.root.assign(kKeys,{}); for (int k=0;k<kKeys;++k) { const double t=2*kPi*k/kKeys; c.turns[1][std::size_t(k)]=about({0,0,1},.0035*std::sin(t)); for (int i=0;i<4;++i) c.turns[std::size_t(2+i)][std::size_t(k)]=about(unit(V{std::cos(i*1.6),0,std::sin(i*1.6)}),.011*std::sin(t*(1+i%2)+i*1.3)); } body.clips.push_back(c);
        body.length=hi.z-lo.z; body.wide=hi.x-lo.x; body.tall=hi.y; body.speed=1; body.size=H; body.eye=.1; return std::move(body);
    }
};
} // namespace arbor
} // namespace aiverse::genesis::creature
