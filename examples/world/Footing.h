#pragma once
// How a building sits in the ground: nobody's wall ends in a straight line on a level floor. Soil thrown out by the builders lies in a ragged bank against the wall, slides
// from it, is trodden flat at the doors; the wall itself runs out in lumps where it was laid wet; stones and what broke off lie round it, many and small close by, few and
// large farther off. For any building on any ground (moon bases: MoonBase.h; houses: Abodes.h). Out of the form alone, in its own axes, so one mesh serves all that share
// the form: the bank goes down `dip` below its floor and the ground cuts it where it will. Metres, x and y along the ground, z up from the floor. No renderer.
//
//   auto feet=footing::contours(points,triangles,at,.12);       // the section of a mesh just over the ground: any number of closed walls, posts, roots
//   footing::Ask ask; ask.feet=feet; ask.gates={{x,y,wide}};     // or feet given by hand; footing::along(line,half) for a tube that lies on the ground
//   footing::Skirt s=footing::skirt(ask);                        // points with normal, place in the grain, light, what they are of; triangles
//   footing::glsl()                                              // footVeil(): how the soil goes over into the ground without an edge
//   footing::near(ask,x,y,z)                                     // for a point of the wall: 1 where soil lies on it .. 0 a man's height over that
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace genesis::world::footing {

struct P { double x=0, y=0, z=0; };
inline P operator+(P a, P b) { return {a.x+b.x,a.y+b.y,a.z+b.z}; }
inline P operator-(P a, P b) { return {a.x-b.x,a.y-b.y,a.z-b.z}; }
inline P operator*(P a, double k) { return {a.x*k,a.y*k,a.z*k}; }
inline P cross(P a, P b) { return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; }
inline double dot(P a, P b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
inline P unit(P a) { const double l=std::sqrt(dot(a,a)); return l>1e-12 ? a*(1/l) : P{0,0,1}; }

/// The foot of a wall: places along it and the way out of each. closed: it comes back to its beginning. size: half the width of what stands on it.
struct Edge { std::vector<P> at, out; bool closed=true; double size=1; };
/// Where feet go in and out: no bank there, trodden ground.
struct Gate { double x=0, y=0, wide=2; };
struct Ask {
    std::vector<Edge> feet; std::vector<Gate> gates; std::uint32_t seed=1;
    double high=.95, wide=4.2;         // of the bank against a wall some metres across; less against a post
    double stones=1, slumps=1;         // how many; 0: none
    double dip=.45, step=.42;          // how deep the outer edge goes under the floor; metres from point to point along the wall
    int most=6000;                     // triangles, stones are left out first
};
enum What : std::uint8_t { kSoil, kStone, kWall };        // soil of the place; a stone of the place; the stuff of the wall itself, a lump of it or a shard
/// u, v: soil: 0 at the wall .. 1 at its edge, metres along the wall; the others: metres. open: sky it sees. trod: 0..1.
struct Grain { P at, n; double u=0, v=0, open=1, trod=0; What what=kSoil; };
/// soil: so many of the last indices are soil, to be drawn over the finished ground with footVeil(). quiet: so many of these are thin and outermost: they lie flat on the ground and
/// must throw no shadow, or a dark seam runs round the building.
struct Skirt { std::vector<Grain> points; std::vector<std::uint32_t> index; std::size_t soil=0, quiet=0; };

inline double dice(std::uint32_t s, std::uint32_t k) { std::uint32_t a=s*0x9E3779B1u^k*0x85EBCA77u; a^=a>>15; a*=0xC2B2AE35u; a^=a>>13; a*=0x27D4EB2Fu; a^=a>>16; return a/4294967296.; }
inline double ease(double a, double b, double x) { const double t=std::clamp((x-a)/(b-a),0.,1.); return t*t*(3-2*t); }
/// 0..1, waves of a metre.
inline double wave(double x, double y, std::uint32_t s) { const double X=std::floor(x), Y=std::floor(y); const auto h=[&](double p, double q) { return dice(s+std::uint32_t(int(p))*7919u,std::uint32_t(int(q))+77u); }; const double u=ease(0,1,x-X), v=ease(0,1,y-Y); return (h(X,Y)*(1-u)+h(X+1,Y)*u)*(1-v)+(h(X,Y+1)*(1-u)+h(X+1,Y+1)*u)*v; }

/// The walls of a mesh cut `z` over its floor. at(i): the i-th point; index: triangles. Pieces that touch are one wall, seen from its middle, so it takes the outline of
/// what bulges and ignores what is inside. least: posts thinner than this are left out.
template<class At> std::vector<Edge> contours(const std::vector<std::uint32_t>& index, const At& at, double z, double least=.1) {
    struct Cut { P a, b; }; std::vector<Cut> cuts; for (std::size_t i=0;i+2<index.size();i+=3) { const P t[3]{at(index[i]),at(index[i+1]),at(index[i+2])}; P q[3]; int n=0; for (int k=0;k<3;++k) { const P &a=t[k], &b=t[(k+1)%3]; if ((a.z<z)!=(b.z<z)) q[n++]=a+(b-a)*((z-a.z)/(b.z-a.z)); } if (n==2) cuts.push_back({q[0],q[1]}); }
    // What lies within a hand of each other belongs together: squares of a grid, joined with their neighbours.
    constexpr double kCell=.16; struct Cell { int x, y; std::size_t cut; }; std::vector<Cell> cells; for (std::size_t i=0;i<cuts.size();++i) { const auto& c=cuts[i]; const int n=std::max(1,int(std::ceil(std::hypot(c.b.x-c.a.x,c.b.y-c.a.y)/kCell))); for (int k=0;k<=n;++k) { const P p=c.a+(c.b-c.a)*(double(k)/n); cells.push_back({int(std::floor(p.x/kCell)),int(std::floor(p.y/kCell)),i}); } }
    std::sort(cells.begin(),cells.end(),[](const Cell& a, const Cell& b) { return a.x!=b.x ? a.x<b.x : a.y!=b.y ? a.y<b.y : a.cut<b.cut; }); std::vector<std::size_t> head(cuts.size()); for (std::size_t i=0;i<head.size();++i) head[i]=i; const auto root=[&](std::size_t i) { while (head[i]!=i) i=head[i]=head[head[i]]; return i; };
    for (std::size_t i=0;i<cells.size();++i) for (const auto& d:{std::array{0,0},std::array{0,1},std::array{1,-1},std::array{1,0},std::array{1,1}}) { const int x=cells[i].x+d[0], y=cells[i].y+d[1]; auto j=std::lower_bound(cells.begin(),cells.end(),std::array{x,y},[](const Cell& a, const std::array<int,2>& b) { return a.x!=b[0] ? a.x<b[0] : a.y<b[1]; }); if (j!=cells.end() && j->x==x && j->y==y) head[root(cells[i].cut)]=root(j->cut); if (!d[0] && !d[1]) for (;j!=cells.end() && j->x==x && j->y==y;++j) head[root(cells[i].cut)]=root(j->cut); }
    std::vector<std::vector<std::size_t>> groups; std::vector<int> group(cuts.size(),-1); for (std::size_t i=0;i<cuts.size();++i) { const auto r=root(i); if (group[r]<0) { group[r]=int(groups.size()); groups.emplace_back(); } groups[std::size_t(group[r])].push_back(i); }
    std::vector<Edge> o; for (const auto& g:groups) {
        P lo{1e9,1e9,0}, hi{-1e9,-1e9,0}; for (auto i:g) for (const P& p:{cuts[i].a,cuts[i].b}) { lo.x=std::min(lo.x,p.x); lo.y=std::min(lo.y,p.y); hi.x=std::max(hi.x,p.x); hi.y=std::max(hi.y,p.y); } const P mid{(lo.x+hi.x)*.5,(lo.y+hi.y)*.5,0}; const double size=std::min(hi.x-lo.x,hi.y-lo.y)*.5; if (size*2<least) continue;
        const int n=std::clamp(int(std::max(hi.x-lo.x,hi.y-lo.y)*3.2/.25),12,320); std::vector<double> r(std::size_t(n),0.); for (auto i:g) { P a=cuts[i].a-mid, b=cuts[i].b-mid; a.z=b.z=0; const double t0=std::atan2(a.y,a.x); double turn=std::atan2(b.y,b.x)-t0; turn-=2*M_PI*std::round(turn/(2*M_PI)); const double k0=t0/(2*M_PI)*n, k1=(t0+turn)/(2*M_PI)*n; const int from=int(std::ceil(std::min(k0,k1)-1e-6)), to=int(std::floor(std::max(k0,k1)+1e-6)); for (int k=from;k<=to;++k) { const double q=2*M_PI*k/n, cx=std::cos(q), sy=std::sin(q); const P d=b-a; const double w=cx*d.y-sy*d.x, l=std::fabs(w)>1e-9 ? (a.x*d.y-a.y*d.x)/w : std::max(std::hypot(a.x,a.y),std::hypot(b.x,b.y)); auto& e=r[std::size_t(((k%n)+n)%n)]; e=std::max(e,std::min(l,std::max(std::hypot(a.x,a.y),std::hypot(b.x,b.y)))); } }
        if (std::count(r.begin(),r.end(),0.)>n/3) continue; for (int k=0;k<n;++k) if (r[std::size_t(k)]<=0) { int a=1, b=1; while (r[std::size_t((k-a+n)%n)]<=0) ++a; while (r[std::size_t((k+b)%n)]<=0) ++b; r[std::size_t(k)]=(r[std::size_t((k-a+n)%n)]*b+r[std::size_t((k+b)%n)]*a)/(a+b); }
        Edge e; e.size=size; for (int k=0;k<n;++k) { const double q=2*M_PI*k/n; e.at.push_back(mid+P{std::cos(q)*r[std::size_t(k)],std::sin(q)*r[std::size_t(k)],0}); } for (int k=0;k<n;++k) { const P d=e.at[std::size_t((k+1)%n)]-e.at[std::size_t((k+n-1)%n)]; e.out.push_back(unit({d.y,-d.x,0})); } o.push_back(std::move(e)); }
    return o;
}
/// Both sides of something long that lies on the ground, `half` wide each way.
inline std::vector<Edge> along(const std::vector<P>& line, double half) {
    std::vector<Edge> o(2); for (int side=0;side<2;++side) { auto& e=o[std::size_t(side)]; e.closed=false; e.size=half; for (std::size_t i=0;i<line.size();++i) { P d=line[std::min(i+1,line.size()-1)]-line[i ? i-1 : 0]; d.z=0; d=unit(d); const P n=side ? P{-d.y,d.x,0} : P{d.y,-d.x,0}; e.at.push_back(line[i]+n*half); e.out.push_back(n); } } return o;
}

/// How high the soil lies against the wall there, how far it reaches: more in one place than in another, next to nothing at a gate. trod: at a gate.
struct Bank { double high, wide, trod; };
inline Bank bank(const Ask& a, const Edge& e, P p) {
    const double small=std::clamp(std::sqrt(e.size/2.6),.16,1.); double trod=0; for (const auto& g:a.gates) trod=std::max(trod,1-ease(g.wide*.55,g.wide*1.15,std::hypot(p.x-g.x,p.y-g.y)));
    const double slow=wave(p.x*.31,p.y*.31,a.seed), mid=wave(p.x*.9+9,p.y*.9,a.seed+5), fine=wave(p.x*2.7,p.y*2.7+3,a.seed+9); return {a.high*small*(.22+1.35*slow*slow+.55*mid*slow+.16*fine)*(1-.93*trod),a.wide*small*(.42+.85*slow+.40*mid)*(1+.25*trod),trod};
}
/// Share of its height the soil has at t: a steep heap at the wall, then an apron that runs out into the ground. From .8 on there is nothing left to throw a shadow.
inline double fall(double t) { return .70*std::pow(std::max(1-t/.40,0.),1.5)+.30*std::pow(std::max(1-t/.80,0.),1.9); }
/// How close a point of the wall is to the soil on it: 1 there and under it, 0 from a man's height on.
inline double near(const Ask& a, double x, double y, double z, double reach=1.5) {
    const Edge* of=nullptr; std::size_t k=0; double best=1e18; for (const auto& e:a.feet) for (std::size_t i=0;i<e.at.size();++i) { const double d=(e.at[i].x-x)*(e.at[i].x-x)+(e.at[i].y-y)*(e.at[i].y-y); if (d<best) { best=d; of=&e; k=i; } } if (!of) return 0;
    const double small=std::clamp(std::sqrt(of->size/2.6),.3,1.); return 1-std::clamp((z-of->at[k].z-bank(a,*of,of->at[k]).high)/(reach*small),0.,1.);
}

/// A stone out of a ball of twenty faces, broken flat here and there; sunk by a third. Its faces do not share points: the edges stay sharp.
inline void stone(Skirt& s, P at, P half, std::uint32_t seed, bool fine, What what, double open) {
    static constexpr double t=1.618034; static const std::array<P,12> ball{{{-1,t,0},{1,t,0},{-1,-t,0},{1,-t,0},{0,-1,t},{0,1,t},{0,-1,-t},{0,1,-t},{t,0,-1},{t,0,1},{-t,0,-1},{-t,0,1}}}; static constexpr std::uint8_t faces[20][3]{{0,11,5},{0,5,1},{0,1,7},{0,7,10},{0,10,11},{1,5,9},{5,11,4},{11,10,2},{10,7,6},{7,1,8},{3,9,4},{3,4,2},{3,2,6},{3,6,8},{3,8,9},{4,9,5},{2,4,11},{6,2,10},{8,6,7},{9,8,1}};
    P cut[5]; double deep[5]; for (std::uint32_t i=0;i<5;++i) { cut[i]=unit({dice(seed,i*3+1)*2-1,dice(seed,i*3+2)*2-1,dice(seed,i*3+3)*1.6-.5}); deep[i]=.62+.3*dice(seed,40+i); } const double turn=dice(seed,60)*6.283, c=std::cos(turn), n=std::sin(turn);
    const auto place=[&](P d) { d=unit(d); double r=.86+.26*wave(d.x*1.7+d.z*2+5,d.y*1.7-d.z+5,seed); for (int i=0;i<5;++i) { const double q=dot(d,cut[i]); if (q*r>deep[i]) r=deep[i]/q; } const P p{d.x*r*half.x,d.y*r*half.y,d.z*r*half.z}; return P{at.x+p.x*c-p.y*n,at.y+p.x*n+p.y*c,at.z+p.z}; };
    const auto face=[&](P a, P b, P d) { const P x=place(a), y=place(b), z=place(d); if (x.z<at.z-half.z*.5 && y.z<at.z-half.z*.5 && z.z<at.z-half.z*.5) return; const P m=unit(cross(y-x,z-x)); for (const P& p:{x,y,z}) { s.index.push_back(std::uint32_t(s.points.size())); s.points.push_back({p,m,p.x-at.x,p.y-at.y,open*(.45+.55*ease(-.4,.6,(p.z-at.z)/half.z)),0,what}); } };
    for (const auto& f:faces) { const P a=unit(ball[f[0]]), b=unit(ball[f[1]]), d=unit(ball[f[2]]); if (!fine) { face(a,b,d); continue; } const P x=unit(a+b), y=unit(b+d), z=unit(d+a); face(a,x,z); face(x,b,y); face(z,y,d); face(x,y,z); }
}

inline Skirt skirt(const Ask& a) {
    Skirt s; std::vector<std::uint32_t> heap, thin; constexpr int kRings=10; double whole=0; struct Walk { const Edge* e; double length; }; std::vector<Walk> walks; for (const auto& e:a.feet) { double l=0; const std::size_t n=e.at.size(); for (std::size_t i=0;i+(e.closed ? 0 : 1)<n;++i) { const P d=e.at[(i+1)%n]-e.at[i]; l+=std::hypot(d.x,d.y); } if (n>2) { walks.push_back({&e,l}); whole+=l; } }
    if (whole<=0) return s; const double step=std::max(a.step,whole*2*kRings/std::max(a.most*.6,1.)); struct Spot { P at, out; }; const auto spot=[](const Edge& e, double length, double u) { const std::size_t n=e.at.size(); double left=u*length; for (std::size_t i=0;i+(e.closed ? 0 : 1)<n;++i) { const P p=e.at[i], q=e.at[(i+1)%n], d=q-p; const double l=std::hypot(d.x,d.y); if (left<=l || i+(e.closed ? 1 : 2)>=n) { const double k=l>0 ? std::clamp(left/l,0.,1.) : 0; return Spot{p+d*k,unit(e.out[i]*(1-k)+e.out[(i+1)%n]*k)}; } left-=l; } return Spot{e.at[0],e.out[0]}; };
    for (const auto& w:walks) { const Edge& e=*w.e; const int n=std::max(e.closed ? 7 : 2,int(std::ceil(w.length/std::min(step,std::max(e.size*.7,.07))))); const auto base=std::uint32_t(s.points.size()); const double small=std::clamp(std::sqrt(e.size/2.6),.16,1.), tuck=std::min(.30*small,e.size*.6);
        const auto at=[&](double u, double t) { if (e.closed) u-=std::floor(u); const Spot q=spot(e,w.length,u); const Bank b=bank(a,e,q.at); const double go=-tuck+(b.wide+tuck)*t; const P p=q.at+q.out*go; const double lumps=(wave(p.x*1.9,p.y*1.9,a.seed+21)-.5)*.22+(wave(p.x*5.1,p.y*5.1,a.seed+22)-.5)*.08; return P{p.x,p.y,p.z+b.high*fall(t)+lumps*small*ease(0,.18,t)*(1-b.trod)*(1-ease(.30,.70,t))*std::min(b.high/a.high/small*2.2,1.)-(a.dip*small+.04)*std::pow(ease(.70,1,t),1.3)+.02}; };
        for (int i=0;i<=n;++i) { const double u=double(i)/n; const Bank b=bank(a,e,spot(e,w.length,e.closed && i==n ? 0 : u).at); for (int j=0;j<=kRings;++j) { const double t=double(j)/kRings, h=.25/std::max(w.length,1.); const P p=at(u,t), x=at(e.closed ? u+h : std::min(u+h,1.),t)-at(e.closed ? u-h : std::max(u-h,0.),t), y=at(u,std::min(t+.04,1.))-at(u,std::max(t-.04,0.)); P m=unit(cross(y,x)); if (m.z<0) m=m*-1; s.points.push_back({p,m,t,u*w.length,.42+.58*ease(.02,.55,t),b.trod,kSoil}); } }
        for (int i=0;i<n;++i) for (int j=0;j<kRings;++j) { const auto k=base+std::uint32_t(i*(kRings+1)+j), l=k+kRings+1; auto& to=j*10>=kRings*3 ? thin : heap; to.insert(to.end(),{k,k+1,l+1,k,l+1,l}); }
    }
    // Lumps of the wall that ran out while it was wet, and what broke off it later.
    std::uint32_t id=100; const auto room=[&](int more) { return int((s.index.size()+heap.size()+thin.size())/3)+more<=a.most; };
    for (const auto& w:walks) { const Edge& e=*w.e; const double small=std::clamp(std::sqrt(e.size/2.6),.16,1.); const auto free_=[&](P p, double r) { for (const auto& g:a.gates) if (std::hypot(p.x-g.x,p.y-g.y)<g.wide*.62+r) return false; return true; };
        if (e.size>.7) for (int i=0, n=int(w.length*.42*a.slumps);i<n;++i,++id) { const Spot q=spot(e,w.length,(i+dice(a.seed,id*7))/n); const double r=(.45+.95*dice(a.seed,id*7+1))*small; if (!free_(q.at,r) || !room(200)) continue; const P side{-q.out.y,q.out.x,0}; const double up=r*(.55+.5*dice(a.seed,id*7+2)), deep=r*(.40+.3*dice(a.seed,id*7+3)); const auto from=std::uint32_t(s.points.size()); constexpr int nu=12, nv=7;
            const auto at=[&](double u, double v) { const double b=M_PI*(u-.5)*1.08, c=std::pow(1-v,.7), k=1+.30*(wave(u*4+id,v*3,a.seed+31)-.5); return q.at+side*(std::sin(b)*r*c*k)+q.out*(std::cos(b)*deep*c*k-.16*small-.22*up*v)+P{0,0,-.25+(up+.25)*v*(1+.2*(k-1))}; };
            for (int j=0;j<=nv;++j) for (int k=0;k<=nu;++k) { const double u=double(k)/nu, v=double(j)/nv; const P p=at(u,v), x=at(std::min(u+.03,1.),std::min(v,.95))-at(std::max(u-.03,0.),std::min(v,.95)), y=at(u,std::min(v+.04,1.))-at(u,std::max(v-.04,0.)); s.points.push_back({p,unit(cross(x,y)),(u-.5)*r*3,p.z,.45+.55*ease(0,.7,v),0,kWall}); } for (int j=0;j<nv;++j) for (int k=0;k<nu;++k) { const auto f=from+std::uint32_t(j*(nu+1)+k), g=f+nu+1; s.index.insert(s.index.end(),{f,f+1,g+1,f,g+1,g}); } }
        for (int i=0, n=int(w.length*(4.6*a.stones)*std::max(small,.4));i<n;++i,++id) { const double q=dice(a.seed,id*7), far=dice(a.seed,id*7+1), kind=dice(a.seed,id*7+2); const Spot p=spot(e,w.length,dice(a.seed,id*7+3)); const Bank b=bank(a,e,p.at); const double size=std::min(.035/std::pow(q+.004,.62),.42)*(.55+.45*small), away=b.wide*(.10+.95*far*far+.25*far)+size; const P o=p.at+p.out*away; if (!free_(o,size)) continue; const bool fine=size>.15; if (!room(fine ? 80 : 20)) break;
            const double t=std::clamp(away/std::max(b.wide,.1),0.,1.), lies=t<1 ? b.high*fall(t) : 0; const bool shard=kind<.28*a.slumps && e.size>.7; const P half{size*(.8+.5*dice(a.seed,id*7+4)),size*(.7+.4*dice(a.seed,id*7+5)),size*(shard ? .30 : .55+.3*dice(a.seed,id*7+6))}; stone(s,{o.x,o.y,o.z+lies*.9+half.z*.22},half,a.seed+id,fine,shard ? kWall : kStone,.6+.4*t); }
    }
    s.quiet=thin.size(); s.soil=heap.size()+thin.size(); for (const auto* l:{&heap,&thin}) s.index.insert(s.index.end(),l->begin(),l->end()); return s;
}

/// The same for a shader that has speck(vec3) and many(vec3), noises of 0..1. t: u of the soil; p: metres of the building; foot: metres of a pixel. False: no soil here any more; it
/// thins out to single clods and never ends in a line. blend: 0 a heap of its own .. 1 the ground itself: then take the colour of the ground as it is, its normal, no grain and no shade of one's own.
///
/// Better where the soil can be drawn after the ground: footVeil() tells how much of the ground it hides, 0..1, and the picture mixes the two. No colour has to be guessed then, and
/// ground that lies askew cannot cut the soil off in a line. rise: metres it stands over the ground behind it, along the plumb line; a great number where that is not known.
inline const char* glsl() { return R"(
float footVeil(float t,vec3 p,float rise,float foot){ float k=t+.62*(many(vec3(p.xy*.9,3.))-.5)+.26*(many(vec3(p.xy*3.7,7.))-.5), a=1.-smoothstep(.12,.74,k); a+=(many(vec3(p.xy*19.,1.))-.5)*2.4*a*(1.-a); return clamp(a,0.,1.)*(1.-smoothstep(.45,.74,t))*smoothstep(0.,.32+foot*3.,rise); }
bool footSoil(float t,vec3 p,float foot,out float blend){ float k=t+.62*(many(vec3(p.xy*.9,3.))-.5)+.22*(speck(vec3(p.xy*4.3,7.))-.5); blend=smoothstep(.02,.46,k); float left=1.-smoothstep(.40,.86,k), size=max(.045,foot*3.); return left>.04+.92*(.6*speck(vec3(p.xy/size,1.))+.4*speck(vec3(p.xy/(size*2.9),5.))); }
)"; }


} // namespace genesis::world::footing
