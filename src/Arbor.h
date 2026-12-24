#pragma once
// A tree with a village in its crown, as a body of the generator: trunk with fins at the foot, boughs under hanging leaves, decks round the
// trunk on struts, woven huts, stairs from deck to deck and a ladder down to the ground. Included by Creature.h; painted by CreatureSkin.h.
// Of the genome: trunk is the height, wide the radius of the trunk, deep the reach of the boughs, legs the number of decks, arms that of the
// fins, shag the length of a leaf; base the bark, belly the wood, mark the leaves, accent the cloth and what grows young.
// Bark, boards, walls and leaves are few places in the pictures, used again by many sheets, so that a hand's breadth of a tall tree is sharp.
#include <functional>

namespace aiverse::genesis::creature {
namespace arbor {
enum Stuff { Bark=10, Boards, Weave, Thatch, Leaf, Door, Lamp, Rope };       // Sheet::what

struct Maker {
    Genome g; Body body; Dice dice; double H, R; int copy=0;
    explicit Maker(const Genome& q):g(q),dice(q.seed^0xa7b0),H(q.trunk),R(q.wide) {}
    std::vector<Sheet> all;

    /// One sheet of a surface f(u,v); its normal points to where v turns against u by the right hand, as on the bodies of animals.
    void sheet(int what, int kind, int rows, int cols, double tall, double round, const std::function<V(double,double)>& f, const std::function<int(double)>& bone, bool turned=false, bool aside=false) {
        Sheet s; s.what=what; s.limb=what*4+kind; s.rows=std::max(2,rows); s.cols=std::max(1,cols)+1; s.long_=tall; s.round=round; s.points.resize(std::size_t(s.rows*s.cols)); const double e=1e-3;
        for (int i=0;i<s.rows;++i) for (int j=0;j<s.cols;++j) { const double u=double(i)/(s.rows-1), v=double(j)/(s.cols-1); Point& o=s.points[std::size_t(i*s.cols+j)]; o.p=f(u,v); const double a=std::max(u-e,0.), b=std::min(u+e,1.), c=std::max(v-e,0.), d=std::min(v+e,1.);
            const V n=cross(f(u,d)-f(u,c),f(b,v)-f(a,v)); o.n=len(n)>1e-14 ? unit(n) : V{0,1,0}; o.u=float(turned ? 1-u : u); o.v=float(aside ? 1-v : v); const int q=bone(u); o.joint[0]=std::uint8_t(q); o.weight[0]=1; }
        all.push_back(std::move(s));
    }
    int fewer(int n, int least) const { static constexpr double k[]{1,.55,.34,.2}; return std::max(least,int(std::lround(n*k[copy]))); }
    /// A round thing along a way, cut into pieces that share one place in the pictures.
    void tube(int what, int kind, const std::function<V(double)>& way, const std::function<double(double)>& radius, double metres, double piece, int rows, int cols, const std::function<int(double)>& bone) {
        const int n=std::max(1,int(std::lround(metres/piece))), each=std::max(2,rows/n+1);
        for (int k=0;k<n;++k) sheet(what,kind,each,cols,metres/n,piece*.9,[&,k](double u, double v) { const double t=(k+u)/n, h=.004; const V p=way(t), along=unit(way(std::min(1.,t+h))-way(std::max(0.,t-h))), side=unit(std::fabs(along.y)<.92 ? cross(V{0,1,0},along) : cross(V{1,0,0},along)), up=cross(along,side); const double a=-2*kPi*v, r=radius(t); return p+side*(std::cos(a)*r)+up*(std::sin(a)*r); },bone);
    }
    /// The bark of the trunk: thinner upwards, fins at the foot.
    double fin(double a, double y) const { double f=0; for (int i=0;i<g.arms;++i) { double d=std::fmod(a-2*kPi*(i+.35*std::sin(i*2.7))/g.arms+20*kPi,2*kPi); d=std::min(d,2*kPi-d); const double w=.10+.10*std::max(0.,y)/H*8; f=std::max(f,std::exp(-d*d/(w*w))*(1+.35*std::sin(i*1.9))); } return f; }
    double thick(double y) const { const double q=std::clamp(y/H,0.,1.); return R*(.20+.80*std::pow(1-q,.8))*std::sqrt(std::max(0.,1-std::pow(q,14.)*.95)); }
    V middle(double y) const { const double q=std::max(0.,y/H); return {R*.9*std::sin(q*3.1+g.trunk)*q,0,R*.8*std::sin(q*2.3+g.wide)*q}; }
    V trunk(double a, double y) const { const double low=std::exp(-std::max(0.,y+.4)/(H*.055)), r=thick(y)*(1+.05*std::sin(a*5+y*.35)+.035*std::sin(a*9-y*.5))+R*2.3*low*fin(a,y); return middle(y)+V{std::cos(a)*r,y,std::sin(a)*r}; }

    void leaf(V root, V out, double L, double w, int kind, int bone, int few, double sag, double twist) {
        out=unit(out); const V side=unit(cross(out,V{0,1,0})+V{1e-6,0,0}); const double wide=w*(few>1 ? .72*std::sqrt(double(few))*1.15 : 1);
        const auto way=[=](double q) { return root+out*(L*(.62*q-.22*q*q))-V{0,1,0}*(L*sag*.80*q*q); };
        sheet(Leaf,kind,copy==0 ? 5 : copy==1 ? 4 : 3,copy<2 ? 2 : 1,g.shag,g.shag*.22,[=](double u, double v) { const double q=u, across=(v-.5)*2, W=wide*std::pow(std::sin(kPi*std::min(1.,.10+.90*q)),.75)*(1-.25*q); const V p=way(q), along=unit(way(std::min(1.,q+.02))-way(std::max(0.,q-.02))), s=unit(side*std::cos(twist*q)+cross(along,side)*std::sin(twist*q)), up=unit(cross(s,along)); return p-s*(across*W)+up*(-W*.32*across*across); },[=](double) { return bone; });
        // The other face of the same leaf.
        Sheet back=all.back(); for (int i=0;i<back.rows;++i) std::reverse(back.points.begin()+i*back.cols,back.points.begin()+(i+1)*back.cols); for (auto& p:back.points) { p.p=p.p-p.n*.004; p.n=p.n*-1; } all.push_back(std::move(back));
    }

    void deck(int k, double y, double out, double from, double open) {        // open: an arc left free for the stairs, radians
        const int parts=copy<2 ? 14 : 8; const V m=middle(y); const double in=thick(y)*.9, T=.16; const auto still=[](double) { return 0; };
        const auto rim=[=](double a) { return out*(1+.05*std::sin(a*3+k)); };
        for (int i=0;i<parts;++i) { const double a0=from+open+(2*kPi-open)*i/parts, a1=from+open+(2*kPi-open)*(i+1)/parts;
            sheet(Boards,0,copy<2 ? 4 : 2,6,(a1-a0)*out*.75,out-in,[=,this](double u, double v) { const double a=mix(a0,a1,u), r1=rim(a), q=v*6; const int e=std::min(int(q),5); const double f=q-e; static constexpr double r[7]{0,.5,1,1,.5,0,0}, h[7]{0,0,0,-1,-1,-1,0}; const double s=mix(r[e],r[e+1],f), z=mix(h[e],h[e+1],f), R1=mix(in,r1,s); return m+V{std::cos(a)*R1,y+z*T,std::sin(a)*R1}; },still,i%2);
            if (copy<3) { const double a=a0; const V foot=m+V{std::cos(a)*in*1.02,y-out*.42,std::sin(a)*in*1.02}, top=m+V{std::cos(a)*rim(a)*.90,y-T,std::sin(a)*rim(a)*.90}; if (i%2==0 || copy==0) tube(Bark,1,[=](double t) { return mix(foot,top,t)+V{0,-.12*std::sin(kPi*t)*out*.3,0}; },[](double t) { return .13-.04*t; },len(top-foot),2.2,4,copy ? 4 : 7,still); }
            if (copy<2) { const V p=m+V{std::cos(a0)*rim(a0)*.97,y-T,std::sin(a0)*rim(a0)*.97}; tube(Bark,1,[=](double t) { return p+V{0,1.18*t,0}; },[](double t) { return .055-.012*t; },1.18,2.2,2,copy ? 4 : 6,still);
                for (int rope=0;rope<2;++rope) tube(Rope,0,[=](double t) { const double b=mix(a0,a1,t); return m+V{std::cos(b)*rim(b)*.97,y-T+(rope ? .62 : 1.10)-.10*std::sin(kPi*t),std::sin(b)*rim(b)*.97}; },[](double) { return .022; },(a1-a0)*out,1.4,6,copy ? 3 : 5,still); } }
    }
    void hut(double y, double a, double dist, double r, int kind) {
        const V m=middle(y)+V{std::cos(a)*dist,y,std::sin(a)*dist}; const double h=r*1.45; const auto still=[](double) { return 0; }; const int parts=copy<2 ? 4 : 2;
        const auto wall=[=](double b, double q) { const double w=r*(.86+.20*std::sin(kPi*std::min(1.,q*.85+.12))); return m+V{std::cos(b)*w,h*q,std::sin(b)*w}; };
        for (int i=0;i<parts;++i) { const double b0=2*kPi*i/parts, b1=2*kPi*(i+1)/parts; sheet(Weave,0,copy<2 ? 6 : 3,fewer(9,3),h,2*kPi*r/4,[=](double u, double v) { return wall(mix(b1,b0,v),u); },still,false,i%2);
            // The roof hangs over the wall in two steps and ends in a point that leans a little.
            for (int step=0;step<2;++step) sheet(Thatch,kind%2,copy<2 ? 6 : 3,fewer(10,3),r*1.15,2*kPi*r/4,[=,this](double u, double v) { const double b=mix(b1,b0,v), rag=copy<2 ? .05*std::sin(b*31+step)*(1-u) : 0, w=step ? r*.86*std::pow(1-u,1.25)+.03 : mix(r*1.42,r*.74,std::pow(u,.85)), z=step ? h+r*(.42+1.02*u) : h-r*.20+r*(.74*u)+rag*r; return m+V{std::cos(b)*w+.12*r*u*step,z,std::sin(b)*w}; },still,false,i%2); }
        if (copy==3) return; const auto patch=[&](int what, double at, double low, double high, double half) { sheet(what,0,copy<2 ? 9 : 5,copy<2 ? 8 : 4,1.8,.9,[=](double u, double v) { const double q=mix(low,high,u), c=std::sqrt(std::max(0.,1-std::pow(std::fabs(2*u-1),what==Door ? 5. : 2.))), b=at+(v-.5)*2*half*c; const V p=wall(b,q); return p+unit(V{p.x-m.x,0,p.z-m.z})*.03; },still); };
        patch(Door,a+.25,.0,.80,.42/r); for (int side:{-1,1}) patch(Lamp,a+.25+side*1.25,.42,.72,.26/r);
        if (copy<2) sheet(Rope,0,12,4,1.4,.3,[=](double u, double v) { const double e=2*kPi*u, c=-2*kPi*v, q=.40+.42*std::cos(e), b=a+.25+.47/r*std::sin(e); const V p=wall(b,q), o=unit(V{p.x-m.x,0,p.z-m.z}); return p+o*(.03+.05*std::cos(c))+V{0,.05*std::sin(c),0}; },still);
    }
    void stairs(double y0, double y1, double a0, double turn) {
        if (copy==3) return; const int n=std::max(3,int(std::ceil((y1-y0)/(copy==0 ? .27 : .54)))); const auto still=[](double) { return 0; };
        for (int i=0;i<n;++i) { const double t=(i+.5)/n, y=mix(y0,y1,t), a=a0+turn*t, half=std::min(.17,.6*std::fabs(turn)*(thick(y)+.7)/n)*(copy ? 1.6 : 1); const V m=middle(y), o{std::cos(a),0,std::sin(a)}, s{-std::sin(a),0,std::cos(a)}; const double in=thick(y)*.93, out=thick(y)+1.35;
            sheet(Boards,1,2,4,1.4,.8,[=](double u, double v) { const double q=v*4; const int e=std::min(int(q),3); const double f=q-e; static constexpr double x[5]{-1,1,1,-1,-1}, z[5]{0,0,-1,-1,0}; return m+o*mix(in,out,u)+s*(-mix(x[e],x[e+1],f)*half)+V{0,y+mix(z[e],z[e+1],f)*.07,0}; },still); }
        if (copy<2) tube(Rope,0,[=,this](double t) { const double y=mix(y0,y1,t), a=a0+turn*t; return middle(y)+V{std::cos(a)*(thick(y)+1.32),y+1.0,std::sin(a)*(thick(y)+1.32)}; },[](double) { return .026; },(y1-y0)*2.2,1.4,40,copy ? 3 : 5,still);
    }
    void ladder(double y, double a, double dist) {
        if (copy==3) return; const auto still=[](double) { return 0; }; const V m=middle(y)+V{std::cos(a)*dist,0,std::sin(a)*dist}, s{-std::sin(a),0,std::cos(a)};
        for (int side:{-1,1}) tube(Rope,0,[=](double t) { return m+s*(side*.27)+V{0,mix(y+.9,-.1,t),0}; },[](double) { return .028; },y+1,1.4,8,copy ? 3 : 5,still);
        const int n=int(y/(copy==0 ? .34 : .68)); for (int i=0;i<n;++i) { const double h=(i+.6)*y/n; tube(Bark,1,[=](double t) { return m+s*mix(-.33,.33,t)+V{0,h,0}; },[](double) { return .030; },.66,2.2,2,copy ? 3 : 5,still); }
    }

    void grow() {
        dice=Dice(g.seed^0xa7b0); const auto still=[](double) { return 0; };
        // Trunk: nine strips round, pieces of them one over the other. At the foot they are laid by the way round the fins, higher up evenly.
        const double piece=std::max(3.2,R*1.5), strip=piece*.75; const int floors=std::max(4,int(std::ceil(H/piece))), strips=9; constexpr int N=360; std::vector<double> way(N+1,0.);
        for (int i=0;i<N;++i) way[std::size_t(i+1)]=way[std::size_t(i)]+len(trunk(2*kPi*(i+1)/N,.6)-trunk(2*kPi*i/N,.6));
        const auto angle=[&](double part, double y) { const double want=part*way.back(); const int i=std::clamp(int(std::upper_bound(way.begin(),way.end(),want)-way.begin())-1,0,N-1); return 2*kPi*mix((i+(want-way[std::size_t(i)])/std::max(way[std::size_t(i+1)]-way[std::size_t(i)],1e-9))/N,part,smooth(.6,H*.22,y)); };
        for (int k=0;k<floors;++k) for (int i=0;i<strips;++i) { const double y0=k ? H*std::pow(double(k)/floors,1.12) : -2.5, y1=H*std::pow(double(k+1)/floors,1.12);
            sheet(Bark,0,k<3 ? fewer(8,3) : fewer(5,2),fewer(k<3 ? 8 : 5,2),piece,strip,[&,i](double u, double v) { const double y=mix(y0,y1,u); return trunk(angle((i+1-v)/strips,y),y); },[&](double u) { return mix(y0,y1,u)>H*.55 ? 1 : 0; }); }
        // Decks and what stands on them.
        const int decks=std::max(1,g.legs); std::vector<double> ys, outs, open; for (int k=0;k<decks;++k) { const double y=H*mix(.21,.60,decks>1 ? double(k)/(decks-1) : 0); ys.push_back(y); outs.push_back(thick(y)+std::max(3.6,R*1.55)*(1-.14*k)*dice.in(.93,1.07)); open.push_back(dice.in(0,2*kPi)); }
        for (int k=0;k<decks;++k) { const double gap=k ? .75 : 0; deck(k,ys[std::size_t(k)],outs[std::size_t(k)],open[std::size_t(k)],gap);
            const int huts=std::max(1,3-k); for (int i=0;i<huts;++i) { const double y=ys[std::size_t(k)], room=outs[std::size_t(k)]-thick(y), r=std::min(room*.36,1.75)*dice.in(.9,1.05), a=open[std::size_t(k)]+gap+1.0+(2*kPi-gap-1.6)*(i+.5)/huts; hut(y,a,thick(y)+room*.48,r,i+k); }
            if (k) stairs(ys[std::size_t(k-1)],ys[std::size_t(k)]-.05,open[std::size_t(k)]+gap*.5-2*kPi*.62,2*kPi*.62); }
        ladder(ys[0],open[0]+.35,outs[0]+.12);
        // Boughs, twigs and leaves.
        const int boughs=19, few=copy==0 ? 1 : copy==1 ? 2 : copy==2 ? 4 : 9; int count=0;
        for (int b=0;b<boughs;++b) { const double q=double(b)/(boughs-1), y=H*mix(.50,.95,std::pow(q,.85)), a=b*2.39996+dice.in(-.25,.25), L=g.deep*mix(1.,.42,std::pow(q,1.4))*dice.in(.88,1.1), rise=mix(.16,.75,q); const int bone=2+b%4; const V d{std::cos(a),0,std::sin(a)}, s{-std::sin(a),0,std::cos(a)}, foot=middle(y)+V{0,y,0}+d*(thick(y)*.4); const double bend=dice.in(-.20,.20), r0=thick(y)*.42;
            const auto way=[=](double t) { return foot+d*(L*t)+s*(L*bend*std::sin(kPi*t*.9)*t)+V{0,L*(rise*t+.18*std::sin(kPi*t)-.20*t*t),0}; }; const auto hold=[=](double t) { return t<.12 ? 1 : bone; };
            tube(Bark,1,way,[=](double t) { return r0*std::pow(1-t,.8)+.05; },L,2.2,fewer(22,6),fewer(9,3),hold);
            const int twigs=15; for (int k=0;k<twigs;++k) { const double t=.20+.79*k/(twigs-1), side=k%2 ? 1 : -1, l=L*.40*(1.15-t*.6)*dice.in(.8,1.2); const V root=way(t), o=unit(d*.55+s*(side*dice.in(.65,1.05))+V{0,dice.in(.05,.45),0}); const auto twig=[=](double p) { return root+o*(l*p)-V{0,l*.16*p*p,0}; };
                if (copy<3) tube(Bark,1,twig,[=](double p) { return (r0*.26*(1-t*.6)+.02)*(1-p*.8); },l,2.2,fewer(6,3),fewer(6,3),hold);
                const int leaves=11; for (int j=0;j<leaves;++j) { const double p=.15+.85*(j+dice.next()%1000/1000.)/leaves, turn=dice.in(0,2*kPi), long_=g.shag*dice.in(.7,1.2), w=g.shag*dice.in(.10,.15); const V out=unit(o*.6+s*std::cos(turn)+V{0,.35+.5*std::sin(turn),0}+d*(.7*std::sin(turn*1.7))); const int kind=dice.luck(.12) ? 1 : 0; const double sag=dice.in(.75,1.25), twist=dice.in(-.5,.5); if ((count++)%few) continue; leaf(twig(std::min(p,1.)),out,long_,w*(few>1 ? std::sqrt(double(few)) : 1),kind,bone,few,sag,twist); } } }
    }

    Body make(bool whole) {
        body.genome=g; const auto bone=[&](const char* n, int parent, V at) { body.bones.push_back({n,parent,at}); }; bone("root",-1,{0,0,0}); bone("trunk",0,middle(H*.5)+V{0,H*.5,0}); for (int i=0;i<4;++i) bone(i==0 ? "bough1" : i==1 ? "bough2" : i==2 ? "bough3" : "bough4",1,middle(H*.7)+V{0,H*.7,0});
        for (copy=whole ? 0 : kCopies-1;copy<kCopies;++copy) { all.clear(); grow(); body.copies.push_back(std::move(all)); all={}; }
        V lo{1e9,1e9,1e9}, hi{-1e9,-1e9,-1e9}; for (const auto& s:body.copies[0]) for (const auto& p:s.points) { lo={std::min(lo.x,p.p.x),std::min(lo.y,p.p.y),std::min(lo.z,p.p.z)}; hi={std::max(hi.x,p.p.x),std::max(hi.y,p.p.y),std::max(hi.z,p.p.z)}; }
        Clip c; c.name="Idle"; c.seconds=9; c.turns.assign(body.bones.size(),std::vector<Q>(kKeys)); c.root.assign(kKeys,{}); for (int k=0;k<kKeys;++k) { const double t=2*kPi*k/kKeys; c.turns[1][std::size_t(k)]=about({0,0,1},.0035*std::sin(t)); for (int i=0;i<4;++i) c.turns[std::size_t(2+i)][std::size_t(k)]=about(unit(V{std::cos(i*1.6),0,std::sin(i*1.6)}),.011*std::sin(t*(1+i%2)+i*1.3)); } body.clips.push_back(c);
        body.length=hi.z-lo.z; body.wide=hi.x-lo.x; body.tall=hi.y; body.speed=1; body.size=H; body.eye=.1; return std::move(body);
    }
};

/// Colour, height of the grain in pixels and roughness of a place in the pictures. u along the sheet, v across, x and y in pixels, k: pixels to a metre.
struct Look { V colour; float high=0, rough=.8f, shade=1; };
template<class Flat> Look look(const Genome& g, int what, int kind, float u, float v, float x, float y, float k, float w, float h, Flat flat) {
    Look o; const auto fuzz=[&](float a, float b, int s) { return flat(x/(a*k),y/(b*k),std::uint32_t(g.seed)+std::uint32_t(s)); }; const float hand=fuzz(.35f,.35f,1), wide=fuzz(1.3f,1.3f,2);
    switch (what) {
        case Bark: {      // meets itself on all four sides
            const auto turn=[&](float a, float b, int nx, int ny, int q) { const float fx=std::floor(a), fy=std::floor(b); a-=fx; b-=fy; a=a*a*(3-2*a); b=b*b*(3-2*b); const auto at=[&](int i, int j) { const int p=((int(fx)+i)%nx+nx)%nx, r=((int(fy)+j)%ny+ny)%ny; return flat(float(p*3+1),float(r*3+1),std::uint32_t(g.seed)+std::uint32_t(q)); }; return (at(0,0)*(1-a)+at(1,0)*a)*(1-b)+(at(0,1)*(1-a)+at(1,1)*a)*b; };
            const auto grain=[&](float a, float b, float shift, int q) { const int nx=std::max(2,int(std::lround(w/(a*k)))), ny=std::max(2,int(std::lround(h/(b*k)))); return turn((v+shift/w)*float(nx),u*float(ny),nx,ny,q); };
            const float bend=grain(.55f,.9f,0,3)*.10f*k, r=std::fabs(grain(.15f,.95f,bend,4)+.30f*grain(.07f,.45f,bend,13)), crack=float(smooth(.0,.24,r)), fibre=grain(.022f,.40f,bend,5), plate=std::fabs(grain(.30f,.13f,bend,6)), broad=grain(1.1f,1.3f,0,14);
            o.colour=mix(g.base*.26,g.base*(1.05+.30*broad+.20*fibre),crack); const double moss=smooth(.18,.60,broad+.45*grain(.3f,.3f,0,15))*(kind ? .35 : .70); o.colour=mix(o.colour,mix(g.mark,g.base,.25)*(1.05+.45*fibre),moss*crack);
            o.high=crack*.040f*k+fibre*.006f*k-(plate<.05f ? .010f*k : 0); o.rough=.88f; o.shade=.42f+.58f*crack; } break;
        case Boards: { const float n=kind ? 1.f : 6.f, q=u*n, one=std::floor(q), f=q-one, gap=float(smooth(.0,.035,f)*smooth(1.,.965,f)), tone=flat(one*7.3f,2.1f,std::uint32_t(g.seed)+7), grain=kind ? flat(x/(.014f*k),y/(.5f*k),std::uint32_t(g.seed)+8) : flat(x/(.5f*k),y/(.014f*k),std::uint32_t(g.seed)+8), knot=fuzz(.12f,.12f,9); o.colour=g.belly*(.80+.22*tone+.16*grain+.07*wide); o.colour=mix(o.colour,g.base*.4,.7*smooth(.72,.9,knot)); o.colour=mix(g.base*.12,o.colour,gap); o.high=gap*.022f*k+grain*.004f*k; o.rough=.74f; o.shade=.35f+.65f*gap; } break;
        case Weave: { const float a=.085f*k, i=std::floor(x/a), j=std::floor(y/(a*.62f)), fx=x/a-i, fy=y/(a*.62f)-j; const bool over=int(i+j+4000)%2; const float bump=over ? std::sin(3.14159f*fy)*(.6f+.4f*std::sin(3.14159f*fx)) : std::sin(3.14159f*fx)*(.6f+.4f*std::sin(3.14159f*fy)), tone=flat(over ? j*3.1f : i*3.1f,over ? 1.f : 9.f,std::uint32_t(g.seed)+10), band=float(smooth(.05,.03,std::fabs(u-.55f))+smooth(.035,.02,std::fabs(u-.93f))); o.colour=mix(g.base*.25,g.belly*(.95+.25*tone+.08*wide),.25+.75*bump); o.colour=mix(o.colour,g.accent*(.4+.6*bump),.85*std::min(1.f,band)); o.high=bump*.020f*k; o.rough=.82f; o.shade=.45f+.55f*bump; } break;
        case Thatch: { const float s=flat(x/(.020f*k),y/(.55f*k),std::uint32_t(g.seed)+11), t=flat(x/(.075f*k),y/(.8f*k),std::uint32_t(g.seed)+12), q=u*5+t*.35f, f=q-std::floor(q); o.colour=mix(mix(g.belly,g.base,.45),kind ? g.accent : g.mark,.25+.10*t)*(.55+.55*f+.22*s); o.high=s*.012f*k+f*.05f*k; o.rough=.9f; o.shade=.40f+.60f*f; } break;
        case Leaf: { const float mid=std::fabs(v-.5f)*2, rib=float(smooth(.09,.03,mid)), vein=std::fabs(std::sin((u*22+mid*2.2f)*3.14159f)), old=float(smooth(.35,.8,u+.3f*hand)); o.colour=mix(g.mark*(.85+.20*wide),kind ? g.accent*.7 : mix(g.mark,g.accent,.20),kind ? .75 : .45*old)*(.86+.18*vein); o.colour=mix(o.colour,g.belly*.8,.45*rib); o.high=rib*.006f*k+vein*.0015f*k; o.rough=.50f; o.shade=.70f+.30f*u; } break;
        case Door: { const double in=smooth(1.,.72,std::fabs(v-.5)*2); o.colour=mix(g.base*.10,g.accent*.10+V{.10,.055,.02},in*smooth(1.,.2,u)); o.rough=.95f; } break;
        case Lamp: { const double c=std::hypot(u-.5,v-.5)*2; const bool bar=std::fabs(v-.5)<.035 || std::fabs(u-.5)<.035; o.colour=mix(V{.95,.72,.34},V{.80,.40,.10},smooth(.1,1.,c))*(1+.08*hand); if (bar || c>.93) { o.colour=g.base*.35; o.high=.02f*k; } o.rough=.35f; } break;
        default: { const float s=std::sin((x/std::max(w,1.f)*2+y/(.05f*k))*6.2832f); o.colour=mix(g.belly,g.base,.35)*(.80+.25*s); o.high=s*.006f*k; o.rough=.9f; } break;
    }
    return o;
}
} // namespace arbor
} // namespace aiverse::genesis::creature
