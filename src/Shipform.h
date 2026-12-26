#pragma once
// The form of a ship that src/Shipwright.h has weighed. No view of it is kept anywhere: rooms, tanks, holds, engines and sheets are bodies with a volume and
// a mass, and a search moves, splits and stretches them until the whole weighs least; then a skeleton is grown between them out of every bar that could be,
// and those that carry nothing are taken away. What a stuff bears when pulled and when pressed decides how many bars stay and how thick they are.
// The same numbers and seed give the same form. No engine, no renderer. docs/spaceflight.md.
//
//   shipform::Matter of; shipform::Need n; n.ship=design(...); n.of=...     // out of what
//   const auto f=shipform::grow(n, seed);                                   // f.bodies, f.sheets, f.bars, f.bill, all in metres; +z is the way it is pushed
#include "Shipwright.h"
#include <algorithm>
#include <cstdint>
#include <numeric>

namespace aiverse::genesis::shipform {
using P=shipwright::Part;
constexpr double kPi=shipwright::kPi;
struct V { double x=0, y=0, z=0; };
inline V operator+(V a, V b) { return {a.x+b.x,a.y+b.y,a.z+b.z}; } inline V operator-(V a, V b) { return {a.x-b.x,a.y-b.y,a.z-b.z}; } inline V operator*(V a, double k) { return {a.x*k,a.y*k,a.z*k}; }
inline double dot(V a, V b) { return a.x*b.x+a.y*b.y+a.z*b.z; } inline V cross(V a, V b) { return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; } inline double length(V a) { return std::sqrt(dot(a,a)); } inline V unit(V a) { return a*(1/std::max(length(a),1e-12)); }

/// What the frame is made of. pull, press: Pa it bears; stiff: Pa; dense: kg/m3; thin: how many times wider a pressed bar may be than the wall it would have if it were a plain tube: long ones are cages of thin rods; reach: how much a sheet pays for being large, kg/m2 for every metre from its foot: sap or current has to come from there.
struct Matter { double pull=3e8, press=3e8, stiff=2e11, dense=7850, thin=1500, reach=2e-5; };
inline constexpr Matter kSteel{3e8,3e8,2e11,7850,1500,2e-5}, kWood{6e7,3e7,1.4e10,900,500,3e-3};
/// Threads bear a great pull and no press at all until they are glued into a tube.
inline Matter woven(double strong, double dense) { return {strong*.3,2.2e8,6e10,dense,1200,6e-5}; }

struct Need { shipwright::Ship ship; Matter of; double prop=1.1e-4, tall=1.7, air=5e4, jolt=.05, sway=.004, dense=950, shieldDense=1050, eyeR=0, eyeHalf=0, large=1, rolled=0, dust=0; bool burns=false; };      // prop: shipwright::held(), already told in the mass of the sheets; tall: of the folk; air: Pa they breathe; jolt: m/s2 of a berthing, all ways, assumed; sway: m/s2 that the great sheets have to bear, their push and their turning, for at a berth they are furled; large: how many times further apart things may stand than in a ship of some thousand tonnes; rolled: kg of a ring of cold wire that waits on its drums; dust: kg/m2 that what lies between the stars wears off whatever flies ahead; burns: no bar outlasts the jet; dense: of what the tanks hold
/// A tube with round ends: half is half of its straight part. turns: goes round with the home.
struct Body { P::Kind kind=P::Home; V at, axis{0,0,1}; double r=1, half=0, mass=0; bool turns=false; double skin=0; };      // skin: m of shield round it, outside r
struct Sheet { P::Kind kind=P::Mirror; std::vector<V> rim; V face{0,0,1}; double sag=.1; };                              // sag: how deep its edges are drawn in, of their length
struct Bar { V a, b; double r=.05; bool pressed=false; int group=0; };                                                    // group: 0 still, 1 turns with the home, 2 with the sheets that follow the star, 3 a way to walk through
struct Bill { double shells=0, shield=0, tanks=0, ways=0, wires=0, wheels=0, frame=0, wing=0, bare=0; double all() const { return shells+shield+tanks+ways+wires+wheels+frame+wing; } };      // kg; bare: m2 of the home that no tank or hold stands before
struct Form { bool can=false; std::vector<Body> bodies; std::vector<Sheet> sheets, fins; std::vector<Bar> bars; Bill bill; double boom=0, start=0, spin=0; long tried=0; };      // sheets: about the line y at height boom, bright side +z; start: how far out they begin

namespace detail {
struct Dice { std::uint64_t s; double operator()() { s+=0x9e3779b97f4a7c15ull; auto z=s; z=(z^(z>>30))*0xbf58476d1ce4e5b9ull; z=(z^(z>>27))*0x94d049bb133111ebull; return double((z^(z>>31))>>11)*0x1p-53; } };
/// The least way between two lines from a to b and from c to d.
inline double between(V a, V b, V c, V d) {
    const V u=b-a, v=d-c, w=a-c; const double A=dot(u,u), B=dot(u,v), C=dot(v,v), D=dot(u,w), E=dot(v,w), n=A*C-B*B; if (C<=1e-12) return length(w+u*(A>1e-12 ? std::clamp(-D/A,0.,1.) : 0.)); double s=n>1e-12 ? std::clamp((B*E-C*D)/n,0.,1.) : 0, t=C>1e-12 ? (B*s+E)/C : 0; if (t<0 || t>1) { t=std::clamp(t,0.,1.); s=A>1e-12 ? std::clamp((B*t-D)/A,0.,1.) : 0; } return length(w+u*s-v*t);
}
inline V foot(const Body& b) { return b.at-b.axis*b.half; } inline V head(const Body& b) { return b.at+b.axis*b.half; } inline double wide(const Body& b) { return b.r+b.skin; }
inline double gap(const Body& a, const Body& b) { return between(foot(a),head(a),foot(b),head(b))-wide(a)-wide(b); }
/// Radius of a tube with round ends of this volume whose straight part is `slim` radii long.
inline double radius(double volume, double slim) { return std::cbrt(volume/(kPi*(slim+4./3))); }
inline double volume(double r, double half) { return kPi*r*r*(2*half+4./3*r); }
/// m2 of a wall of that thickness if it were laid flat.
inline double coat(const Body& b) { return b.skin>0 ? (volume(b.r+b.skin,b.half)-volume(b.r,b.half))/b.skin : 2*kPi*b.r*(2*b.half+2*b.r); }
inline double area(const Body& b) { return 2*kPi*wide(b)*(2*b.half+2*wide(b)); }

/// kg of a bar that is pulled or pressed by N newtons over L metres, and its half width. A tube that is pressed bends away long before it is crushed; none is so thin that a hand on it would break it.
inline double bar(const Matter& of, double N, double L, bool pressed, double& r) {
    if (!pressed) { const double a=std::max(N/of.pull,3e-6); r=std::max(std::sqrt(a/kPi),.0); return a*L*of.dense; }
    const double w=1/of.thin; r=std::max({std::pow(2*N*L*L/(kPi*kPi*kPi*of.stiff*w),.25),std::sqrt(N/(2*kPi*w*of.press)),L/1200,.02}); return std::max(2*kPi*r*r*w,6e-5)*L*of.dense;      // twice the load, for what is not straight
}
/// A frame out of every bar that could be: nodes, those held, forces of each case. Areas follow the forces until what carries nothing has gone.
struct Joint { V at; bool held=false; int of=-1; std::vector<V> force; };
struct Beam { int a, b; double area=1; bool given=false; };      // given: a body itself, stiff and paid for
struct Frame { double mass=0; std::vector<Bar> bars; bool ok=false; };
/// Whether every place that bears something is joined to one that is held; beams for which out(i) are left aside.
template<class F> bool joined(const std::vector<Joint>& js, const std::vector<Beam>& beams, F out) {
    std::vector<int> up(js.size()+1); for (std::size_t i=0;i<up.size();++i) up[i]=int(i); const auto root=[&](int i) { while (up[std::size_t(i)]!=i) i=up[std::size_t(i)]=up[std::size_t(up[std::size_t(i)])]; return i; }; bool any=false; for (const auto& j:js) any|=j.held;
    for (std::size_t i=0;i<js.size();++i) if (js[i].held || (!any && !i)) up[std::size_t(root(int(i)))]=root(int(js.size())); for (std::size_t i=0;i<beams.size();++i) if (!out(i)) up[std::size_t(root(beams[i].a))]=root(beams[i].b);
    for (std::size_t i=0;i<js.size();++i) for (const auto& f:js[i].force) if (length(f)>0 && root(int(i))!=root(int(js.size()))) return false; return true;
}
inline Frame frame(const Matter& of, const std::vector<Joint>& js, std::vector<Beam> beams, int rounds) {
    Frame out; const int n=int(js.size()); std::vector<int> slot(std::size_t(n),-1); int m=0; for (int i=0;i<n;++i) if (!js[std::size_t(i)].held) { slot[std::size_t(i)]=m; m+=3; } if (!m || beams.empty()) return out; const std::size_t cases=js[0].force.size(), M=std::size_t(m);
    std::vector<double> K(M*M), u(M*cases); std::vector<std::vector<double>> load(beams.size(),std::vector<double>(cases)); double scale=0; for (const auto& j:js) for (const auto& f:j.force) scale=std::max(scale,length(f)); if (scale<=0) return out; double weak=scale; for (const auto& j:js) { double f=0; for (const auto& q:j.force) f=std::max(f,length(q)); if (f>0) weak=std::min(weak,f); } int loaded=0; for (const auto& j:js) for (const auto& f:j.force) if (length(f)>0) { ++loaded; break; } constexpr double kGround=1e-8, least=1e-7;      // weak: what the least loaded place asks; a bar far out carries little beside those at the root and is needed all the same
     double soft=1e300; double lightest=1e300; bool last=false; std::vector<Beam> before;
    for (int round=0;round<rounds;++round) {
        load.assign(beams.size(),std::vector<double>(cases)); std::fill(K.begin(),K.end(),0.); for (const auto& b:beams) { const V d=js[std::size_t(b.b)].at-js[std::size_t(b.a)].at; const double L=length(d), k=(b.given ? 1e3 : b.area)/L; const double c[3]{d.x/L,d.y/L,d.z/L}; const int s[2]{slot[std::size_t(b.a)],slot[std::size_t(b.b)]};
            for (int p=0;p<2;++p) for (int q=0;q<2;++q) if (s[p]>=0 && s[q]>=0) for (int i=0;i<3;++i) for (int j=0;j<3;++j) K[std::size_t(s[p]+i)*M+std::size_t(s[q]+j)]+=(p==q ? k : -k)*c[i]*c[j]; }
        for (std::size_t i=0;i<M;++i) K[i*M+i]+=kGround;
        for (std::size_t i=0;i<M;++i) { double* a=&K[i*M]; for (std::size_t j=0;j<i;++j) { const double* b=&K[j*M]; double s=a[j]; for (std::size_t k=0;k<j;++k) s-=a[k]*b[k]; a[j]=s/b[j]; } double s=a[i]; for (std::size_t k=0;k<i;++k) s-=a[k]*a[k]; if (s<=0) return out; a[i]=std::sqrt(s); }
        for (std::size_t c=0;c<cases;++c) { double* x=&u[c*M]; for (int i=0;i<n;++i) if (const int s=slot[std::size_t(i)];s>=0) { const V f=js[std::size_t(i)].force[c]*(1/scale); x[s]=f.x; x[s+1]=f.y; x[s+2]=f.z; }
            for (std::size_t i=0;i<M;++i) { double s=x[i]; for (std::size_t k=0;k<i;++k) s-=K[i*M+k]*x[k]; x[i]=s/K[i*M+i]; } for (std::size_t i=M;i-->0;) { x[i]/=K[i*M+i]; const double v=x[i]; for (std::size_t k=0;k<i;++k) x[k]-=K[i*M+k]*v; } }
        double top=0, work=0, adrift=0; std::vector<double> force(beams.size()); for (std::size_t c=0;c<cases;++c) for (int i=0;i<n;++i) if (const int s=slot[std::size_t(i)];s>=0) { const V f=js[std::size_t(i)].force[c]; const double* x=&u[c*M]; work+=(f.x*x[s]+f.y*x[s+1]+f.z*x[s+2])/scale; adrift=std::max(adrift,kGround*std::sqrt(x[s]*x[s]+x[s+1]*x[s+1]+x[s+2]*x[s+2])); }
        if (!last && round>3 && (work>soft*30 || adrift>.1*weak/scale || !joined(js,beams,[](std::size_t) { return false; })) && !before.empty()) { beams=before; last=true; continue; } soft=work;      // one bar too many was taken: something hangs in the air, on nothing but the faint ground that keeps the sums solvable
        for (std::size_t q=0;q<beams.size();++q) { auto& b=beams[q]; const V d=js[std::size_t(b.b)].at-js[std::size_t(b.a)].at; const double L=length(d); const V e=d*(1/L); double pull=0, press=0; for (std::size_t c=0;c<cases;++c) { const auto at=[&](int i) { const int s=slot[std::size_t(i)]; return s<0 ? V{} : V{u[c*M+std::size_t(s)],u[c*M+std::size_t(s)+1],u[c*M+std::size_t(s)+2]}; }; const double N=dot(at(b.b)-at(b.a),e)*(b.given ? 1e3 : b.area)/L*scale; load[q][c]=N; pull=std::max(pull,N); press=std::max(press,-N); }
            if (b.given) continue; double r, kg=std::max(pull>0 ? bar(of,pull,L,false,r) : 0,press>.02*pull && press>0 ? bar(of,press,L,true,r) : 0); b.area=std::max((pull>press ? std::max(pull/of.pull,press>0 ? kg/(L*of.dense) : 0.) : kg/(L*of.dense))/1e-4,least); force[q]=std::max(pull,press); top=std::max(top,b.area); }      // a bar as heavy as its force asks: what is dear when pressed draws less force to itself the next time
        // Every bar has its least weight, its two joints and somebody who makes them, so few strong ones beat many weak: each time those that carry least are left out, as long as the whole grows lighter.
        double kgs=0; int bars=0; for (std::size_t q=0;q<beams.size();++q) if (!beams[q].given && force[q]>.02*weak) { const auto& b=beams[q]; double pull=0, press=0, r; for (double N:load[q]) { pull=std::max(pull,N); press=std::max(press,-N); } const double L=length(js[std::size_t(b.b)].at-js[std::size_t(b.a)].at); kgs+=std::max(pull>0 ? bar(of,pull,L,false,r) : 0,press>.05*pull ? bar(of,press,L,true,r) : 0)+2; ++bars; }
        if (last) break; if (round>=3 && kgs<lightest) { lightest=kgs; before=beams; } if (round+1==rounds-1 && !before.empty()) { beams=before; last=true; continue; }
        if (round>=3) { std::vector<double> order; for (std::size_t q=0;q<beams.size();++q) if (!beams[q].given) order.push_back(force[q]); if (order.size()<6) { beams=before; last=true; continue; } const auto cut=order.begin()+std::ptrdiff_t(double(order.size())*(1-std::pow(std::min(1.,std::max(40.,3.*loaded)/std::max(double(order.size()),45.)),1./std::max(rounds-round-2,1)))); std::nth_element(order.begin(),cut,order.end()); const double floor=std::max(*cut,.02*weak); std::size_t at=0; std::erase_if(beams,[&](const Beam& b) { const std::size_t q=at++; return !b.given && force[q]<floor; }); }
    }
    if (load.size()!=beams.size()) load.assign(beams.size(),std::vector<double>(cases));
    std::vector<Bar> all; std::vector<double> kgs, most(beams.size()); for (std::size_t q=0;q<beams.size();++q) { const auto& b=beams[q]; if (b.given) continue; Bar o; o.a=js[std::size_t(b.a)].at; o.b=js[std::size_t(b.b)].at; double pull=0, press=0, r=0, s=0; const double L=length(o.b-o.a); const V e=(o.b-o.a)*(1/L);
        for (std::size_t c=0;c<cases;++c) { const auto at=[&](int i) { const int k=slot[std::size_t(i)]; return k<0 ? V{} : V{u[c*M+std::size_t(k)],u[c*M+std::size_t(k)+1],u[c*M+std::size_t(k)+2]}; }; const double N=dot(at(b.b)-at(b.a),e)*b.area/L*scale; pull=std::max(pull,N); press=std::max(press,-N); }
        const double big=std::max(pull,press); double kg=pull>0 ? bar(of,pull,L,false,r) : 0; if (press>.05*pull) { const double k=bar(of,press,L,true,s); if (k>kg) { kg=k; r=s; o.pressed=true; } } o.r=r; o.group=int(q); all.push_back(o); kgs.push_back(kg); load[q][0]=most[q]=big; }
    const double spare=joined(js,beams,[&](std::size_t i) { return !beams[i].given && most[i]<=.02*weak; }) ? .02*weak : -1;
    for (std::size_t i=0;i<all.size();++i) if (load[std::size_t(all[i].group)][0]>spare) { out.mass+=kgs[i]; all[i].group=0; out.bars.push_back(all[i]); } out.ok=!out.bars.empty(); return out;
}

/// One side of the sheets that follow the star: n of them on a line, each with some corners, and the frame that holds the corners out. Everything beyond `start`.
struct Wing { double cost=1e300, frame=0; std::vector<Sheet> sheets; std::vector<Bar> bars; double half=0, out=0; };
inline Wing wing(const Need& n, double area, double areal, double start, const std::array<double,7>& g, int rounds) {
    Wing w; const int row=1+int(g[0]*7.99), files=1+int(g[1]*1.99), k=3+int(g[2]*5.99); const int count=row*files; const double each=area/count, slim=std::exp((g[3]-.5)*2.2), sag=.10; const double unitArea=.5*k*std::sin(2*kPi/k)*(1-1.33*sag*2*std::sin(kPi/k)*std::sin(kPi/k)/std::max(std::sin(2*kPi/k),.2)); const double R=std::sqrt(each/std::max(unitArea,.2)), rx=R/std::sqrt(slim), ry=R*std::sqrt(slim), turn=g[4]*2*kPi/k;
    std::vector<V> shape; double lo=1e9, hi=-1e9, side=0; for (int i=0;i<k;++i) { const double a=turn+2*kPi*i/k; const V p{rx*std::cos(a),ry*std::sin(a),0}; shape.push_back(p); lo=std::min(lo,p.y); hi=std::max(hi,p.y); side=std::max(side,std::fabs(p.x)); }
    const double pitch=(hi-lo)*1.02, depth=(.03+.4*g[5])*R, pull=areal*n.sway*R/.16+.02; std::vector<Joint> js; std::vector<Beam> beams; const auto add=[&](V p, bool held) { Joint j; j.at=p; j.held=held; j.force.assign(4,{}); js.push_back(j); return int(js.size())-1; };
    const double foot=std::max(1.5,depth*.35); for (V d:{V{foot,0,0},V{-foot,0,0},V{0,0,foot},V{0,0,-foot}}) add({d.x,3,d.z},true);
    for (int f=0;f<files;++f) for (int j=0;j<row;++j) { const V c{files==1 ? 0 : (f ? 1 : -1)*side*1.03,start-lo+pitch*j+.02*R,0}; Sheet s; s.sag=sag; s.kind=P::Mirror; for (const V& p:shape) { const V q=c+p; s.rim.push_back(q); const int i=add(q,false); const double m=each/k*areal*n.sway; const V in=unit(c-q)*(pull*side); js[std::size_t(i)].force[0]=in+V{0,0,m}; js[std::size_t(i)].force[1]=in+V{0,0,-m}; js[std::size_t(i)].force[2]=in+V{m,0,0}; js[std::size_t(i)].force[3]=in+V{0,m,0}; w.out=std::max(w.out,q.y); w.half=std::max(w.half,std::fabs(q.x)); } w.sheets.push_back(s); }
    // Places where bars may meet: along the line, before and behind the sheets.
    const int stations=std::max(2,row+1); for (int j=0;j<=stations;++j) { const double y=3+(w.out-3)*(j+.6)/(stations+.8); add({0,y,0},false); if (j<stations) { add({0,y,depth},false); add({0,y,-depth},false); } if (g[6]>.5 && j<stations) { add({depth,y,0},false); add({-depth,y,0},false); } }
    const double far=std::max((w.out-3)*.62,R*1.6); for (int a=0;a<int(js.size());++a) for (int b=a+1;b<int(js.size());++b) { const auto &p=js[std::size_t(a)], &q=js[std::size_t(b)]; if (p.held && q.held) continue; const double L=length(p.at-q.at); if (L<1e-3 || L>far) continue; beams.push_back({a,b,1,false}); }
    const auto f=frame(n.of,js,std::move(beams),rounds); if (!f.ok) return w; for (const auto& t:w.sheets) for (const V& p:t.rim) if (std::none_of(f.bars.begin(),f.bars.end(),[&](const Bar& b) { return length(b.a-p)<1e-6 || length(b.b-p)<1e-6; })) return w; w.frame=f.mass; w.bars=f.bars; double hem=0, veins=0; for (const auto& s:w.sheets) { V c; for (const V& p:s.rim) c=c+p*(1./double(s.rim.size())); for (std::size_t i=0;i<s.rim.size();++i) hem+=length(s.rim[i]-s.rim[(i+1)%s.rim.size()]); veins+=each*n.of.reach*(.35*R+.15*(c.y-start)); }      // sap goes far easily in a stem and hardly in a leaf
    // To turn after the star, and with the ship, takes wheels as the mass times the square of how far out it is.
    double swing=0; for (const auto& s:w.sheets) for (const V& p:s.rim) swing+=each/double(s.rim.size())*areal*dot(p,p); w.cost=f.mass+hem*3e-3+veins+swing*3e-7+w.half*(.22*n.of.dense*4e-3+.5)+w.sheets.size()*(15+n.of.reach*2e3); return w;
}
/// The places by which a part is held: the two ends of a body and four round it, the corners of a blade and its middle.
inline std::vector<V> holds(const Body& e) { const V a=std::fabs(e.axis.z)<.9 ? unit(cross(e.axis,V{0,0,1})) : V{1,0,0}, b=cross(e.axis,a); const double R=wide(e); return {e.at+e.axis*(e.half+R),e.at-e.axis*(e.half+R),e.at+a*R,e.at-a*R,e.at+b*R,e.at-b*R}; }
inline std::vector<V> holds(const Sheet& s) { V c; for (const V& p:s.rim) c=c+p*(1./double(s.rim.size())); auto o=s.rim; o.push_back(c); return o; }
/// Which of these parts hang on one another by the bars: for each the number of its cluster.
inline std::vector<int> clusters(const std::vector<Body>& bodies, const std::vector<std::vector<V>>& parts, const std::vector<Bar>& bars) {
    std::vector<int> up(parts.size()); std::iota(up.begin(),up.end(),0); const auto top=[&](int i) { while (up[std::size_t(i)]!=i) i=up[std::size_t(i)]; return i; }; std::vector<std::pair<V,int>> meets;
    const auto node=[&](V p) { double best=.3; int at=-1; for (std::size_t i=0;i<parts.size();++i) { for (const V& q:parts[i]) if (const double d=length(p-q);d<best) { best=d; at=int(i); } if (i<bodies.size()) if (const double d=between(p,p,foot(bodies[i]),head(bodies[i]))-wide(bodies[i]);d<best) { best=d; at=int(i); } } if (at>=0) return at; for (const auto& m:meets) if (length(m.first-p)<.05) return m.second; at=int(up.size()); up.push_back(at); meets.push_back({p,at}); return at; };
    for (const auto& b:bars) if (b.group!=2) { const int a=node(b.a), c=node(b.b); up[std::size_t(top(a))]=top(c); } std::vector<int> o; for (std::size_t i=0;i<parts.size();++i) o.push_back(top(int(i))); return o;
}
} // namespace detail

/// What is in one tank as it leaves, kg; the square of how fast the home turns.
inline double wetEachOf(const shipwright::Ship& s, const Form& f) { int n=0; for (const auto& b:f.bodies) n+=b.kind==P::Tank; return s.propellant*.6/std::max(n,1); }
inline double spinRate2(const shipwright::Ship&) { return .314*.314; }

/// The rest of what is in the search: sets of like bodies. Each set goes out along its own ways, evenly round the axis, until it touches nothing.
inline Form grow(const Need& n, std::uint64_t seed=1, int tries=6000) {
    using namespace detail; Form best; const auto& s=n.ship; const auto* home=s.find(P::Home); if (!s.can || !home) return best; Dice dice{seed*7919+17}; const double small=home->mass>0 ? n.tall/1.7 : 1, column=s.is.shield; const bool spins=s.is.weight!=shipwright::Weight::None && s.spin>0;
    // What has to be housed: volume, mass, whether folk go there.
    struct Set { P::Kind kind; double volume, mass; int least, most; bool folk; }; std::vector<Set> sets; const double rooms=home->area>0 ? (spins && s.is.weight==shipwright::Weight::Ring ? kPi*home->wide*home->wide/4*kPi*home->along : 4./3*kPi*std::pow(home->wide/2,3)*1.6) : 1000;
    sets.push_back({P::Home,rooms,home->mass,1,9,true}); if (const auto* t=s.find(P::Tank)) sets.push_back({P::Tank,std::max(s.propellant*.7,1e3)/n.dense,t->mass,1,12,false}); if (const auto* h=s.find(P::Hold)) sets.push_back({P::Hold,h->mass/300,h->mass,1,6,true});
    if (const auto* l=s.find(P::Lander)) sets.push_back({P::Lander,kPi*l->wide*l->wide/4*l->along*.8*l->count,l->mass,l->count,l->count,true}); if (const auto* e=s.find(P::Engine)) sets.push_back({P::Engine,n.eyeR>0 ? detail::volume(n.eyeR,n.eyeHalf) : e->mass/900,e->mass,1,n.eyeR>0 ? 1 : 8,false}); if (const auto* r=s.find(P::Reactor)) sets.push_back({P::Reactor,r->mass/900,r->mass,1,1,false}); if (n.rolled>0) sets.push_back({P::Cable,n.rolled/4000,n.rolled,1,6,false});
    const auto* cool=s.find(P::Radiator); double lit=0, litKg=0; for (const auto& p:s.parts) if (p.kind==P::Mirror || p.kind==P::Sail) { lit+=p.area; litKg+=p.mass; } const double areal=lit>0 ? std::max(litKg/lit-n.prop*std::sqrt(lit),.005) : 0;
    // First the sheets by themselves: how many, how long, with how many corners.
    Wing side; std::array<double,7> wingGene{}; const auto spread=[&](double start, int many, bool fresh) { Wing w; auto g=wingGene; if (!fresh) w=wing(n,lit/2,areal,start,g,16); for (int i=0;i<many;++i) { auto q=g; if (fresh && i<many/3) for (auto& x:q) x=dice(); else for (auto& x:q) if (dice()<.4) x=std::clamp(x+(dice()+dice()-1)*(dice()<.3 ? 1. : .25),0.,1.); const auto t=wing(n,lit/2,areal,start,q,9); if (t.cost<w.cost) { w=t; g=q; } } wingGene=g; return w; };
    if (lit>0) side=spread(25,std::max(60,tries/12),true);
    const int genes=int(sets.size())*7+6; std::vector<double> g(std::size_t(genes),0.), top; double least=1e300; Form form;
    const double heavy=s.wet>0 ? s.wet : s.dry, thrustW=s.power;
    const auto build=[&](const std::vector<double>& q, Form& f) -> double {
        f=Form{}; f.spin=spins ? s.spin : 0; std::vector<std::size_t> order(sets.size()); std::iota(order.begin(),order.end(),0); std::sort(order.begin(),order.end(),[&](std::size_t a, std::size_t b) { return q[a*7]<q[b*7]; }); Bill b;
        for (std::size_t o:order) { const auto& set=sets[o]; const double* x=&q[o*7]; const int count=set.least+int(x[1]*(set.most-set.least+.999)); const double slim=set.kind==P::Lander ? 1.2 : set.kind==P::Engine && n.eyeR>0 ? 2*n.eyeHalf/n.eyeR : x[2]*x[2]*6, r=radius(set.volume/count,slim); if (set.kind==P::Home && r<n.tall*1.15) return 1e300; const double tilt=std::round(x[3]*8)/8*kPi, off=std::round(x[4]*8)/8*2*kPi/count; const int lie=int(x[5]*2.999); const bool turns=spins && (set.kind==P::Home || (set.folk && x[6]>.4));
            std::vector<Body> put; for (int i=0;i<count;++i) { const double a=off+2*kPi*i/count, up=turns ? kPi/2 : tilt; const V d{std::sin(up)*std::cos(a),std::sin(up)*std::sin(a),std::cos(up)}; Body c; c.kind=set.kind; c.r=r; c.half=slim*r/2; c.mass=set.mass/count; c.turns=turns; c.skin=set.kind==P::Home ? column/n.shieldDense : 0; c.at=d; const V round=cross(V{0,0,1},std::fabs(d.z)>.99 ? V{1,0,0} : d); c.axis=set.kind==P::Engine ? V{0,0,1} : lie==0 ? d : lie==1 ? V{0,0,1} : unit(round); put.push_back(c); }
            // Out from the middle until nothing is touched. What turns has its floor where its weight is right, or further out to hold the balance.
            const double step=std::max(.35,r*.12); double way=turns && set.kind==P::Home ? std::max(s.spin-r,1.) : turns ? s.spin*(.15+2.2*(x[3])) : 0; bool stands=false; for (int i=0;i<260 && !stands;++i,way+=step) { stands=true; for (std::size_t c=0;c<put.size() && stands;++c) { auto t=put[c]; t.at=t.at*way; for (const auto& e:f.bodies) { if (gap(t,e)<.15) { stands=false; break; } if (spins && e.turns!=t.turns) { const auto lowest=[](const Body& z) { return z.at.z-std::fabs(z.axis.z)*z.half-wide(z); }; const auto highest=[](const Body& z) { return z.at.z+std::fabs(z.axis.z)*z.half+wide(z); }; const auto inner=[](const Body& z) { return std::max(0.,between(foot(z),head(z),V{0,0,-1e4},V{0,0,1e4})-wide(z)); }; const auto outer=[](const Body& z) { return std::max(std::hypot(foot(z).x,foot(z).y),std::hypot(head(z).x,head(z).y))+wide(z); }; if (lowest(t)<highest(e)+.5 && lowest(e)<highest(t)+.5 && outer(t)>inner(e)-.5 && outer(e)>inner(t)-.5) { stands=false; break; } } } for (std::size_t e=c+1;e<put.size() && stands;++e) { auto z=put[e]; z.at=z.at*way; if (gap(t,z)<.15) stands=false; } } if (stands) break; if (way>400*n.large) return 1e300; }
            if (!stands) return 1e300; for (auto& c:put) { c.at=c.at*way; f.bodies.push_back(c); } }
        // Balance: the push goes through the middle of its mass, full and empty; what turns is balanced about the axis by itself.
        double mass=0, still=0; V c, sway, dry; double dryM=0; const double wetEach=s.propellant*.6; int tanks=0; for (const auto& e:f.bodies) tanks+=e.kind==P::Tank; for (const auto& e:f.bodies) { const double shield=e.kind==P::Home ? column*coat(e) : 0, m=e.mass+shield, full=m+(e.kind==P::Tank ? wetEach/tanks : 0); mass+=full; c=c+e.at*full; dry=dry+e.at*m; dryM+=m; if (e.turns) { sway=sway+e.at*m; still+=m; } } c=c*(1/mass); dry=dry*(1/dryM); double jetX=0, jetY=0, jetZ=0; int jets=0; for (const auto& e:f.bodies) if (e.kind==P::Engine) { jetX+=e.at.x; jetY+=e.at.y; jetZ+=e.at.z; ++jets; }
        double bad=0; if (jets) { jetX/=jets; jetY/=jets; jetZ/=jets; const double lever=std::max(std::fabs(c.z-jetZ),2.); for (const V& m:{c,dry}) bad+=std::max(0.,std::hypot(m.x-jetX,m.y-jetY)/lever-.05)*.6; } if (still>0) bad+=std::max(0.,std::hypot(sway.x,sway.y)/still/s.spin-.02)*3;
        // The jet needs room behind it.
        for (const auto& e:f.bodies) if (e.kind==P::Engine) for (const auto& o:f.bodies) if (&o!=&e) for (V p:{foot(o),o.at,head(o)}) { const double back=e.at.z-e.half-p.z; if (back<-wide(o)) continue; const double off_=std::hypot(p.x-e.at.x,p.y-e.at.y); if (off_<wide(o)+e.r*.7+std::max(back,0.)*.22 && back>0) bad+=.25; }
        // Shells, and stone or water against the rays, but only where no tank or hold stands before the wall.
        const double wall=n.of.pull/n.of.dense; double open=0; for (const auto& e:f.bodies) { if (e.kind!=P::Home) { if (e.kind==P::Tank) b.tanks+=area(e)*3.5+120; continue; } b.shells+=n.air*kPi*e.r*e.r*(2*(2*e.half)+2*e.r)*3/wall+area(e)*9+350*small*small; const int N=48; int seen=0; for (int i=0;i<N;++i) { const double z=1-2*(i+.5)/N, a=i*2.399963, q_=std::sqrt(1-z*z); const V d{q_*std::cos(a),q_*std::sin(a),z}, p=e.at+e.axis*(dot(d,e.axis)*e.half*1.0)+d*wide(e); bool hidden=false; for (const auto& o:f.bodies) if (&o!=&e && (o.kind==P::Tank || o.kind==P::Hold || o.kind==P::Home) && between(p,p+d*(60*n.large),foot(o),head(o))<wide(o)*.8) { hidden=true; break; } seen+=!hidden; } open+=coat(e)*seen/N; } b.bare=open; b.shield=open*column;
        // One room holed by a stone must not empty all of them. Assumed: worth twenty tonnes when there is but one.
        int homes=0; for (const auto& e:f.bodies) homes+=e.kind==P::Home; b.shells+=2e4*small/homes;
        // Ways from room to room, to the holds and the landing craft: the shortest that join them all. Their walls bear air too.
        std::vector<int> in, out; for (int i=0;i<int(f.bodies.size());++i) { const auto k=f.bodies[std::size_t(i)].kind; if (k==P::Home || k==P::Hold || k==P::Lander) (in.empty() ? in : out).push_back(i); } const double lane=n.tall*.62; while (!out.empty()) { double d=1e300; int from=0, pick=0; for (int i:in) for (int j=0;j<int(out.size());++j) if (const double t=std::max(gap(f.bodies[std::size_t(i)],f.bodies[std::size_t(out[std::size_t(j)])]),0.);t<d) { d=t; from=i; pick=j; } const auto &A=f.bodies[std::size_t(from)], &B=f.bodies[std::size_t(out[std::size_t(pick)])]; Bar w; w.a=A.at; w.b=B.at; w.r=lane; w.group=3; w.pressed=A.turns || B.turns; f.bars.push_back(w); b.ways+=(d+1)*2*kPi*lane*28+250; in.push_back(out[std::size_t(pick)]); out.erase(out.begin()+pick); }
        if (spins) { double nearest=1e9; for (const auto& e:f.bodies) if (e.turns) nearest=std::min(nearest,std::hypot(e.at.x,e.at.y)-wide(e)); b.ways+=std::max(nearest,0.)*2*kPi*lane*28; }
        // Sheets stand off as far as the bodies reach, at the height that suits.
        double reachY=0; const double wz=(q[std::size_t(genes-1)]-.5)*80*n.large; f.boom=c.z+wz; if (lit>0) { for (const auto& e:f.bodies) { const double z=e.at.z-f.boom, r=e.turns ? std::max(std::hypot(foot(e).x,foot(e).y),std::hypot(head(e).x,head(e).y))+wide(e) : std::max(std::fabs(foot(e).y),std::fabs(head(e).y))+wide(e); if (std::fabs(z)<side.half+e.half+wide(e)) reachY=std::max(reachY,r); } for (const auto& e:f.bodies) if (e.kind==P::Engine && e.at.z>f.boom-side.half) reachY=std::max(reachY,std::fabs(e.at.y)+e.r+(e.at.z-f.boom+side.half)*.22); f.start=reachY+2; b.wires=thrustW*2e-8*(f.start+std::fabs(jetZ-f.boom)); b.wing=2*(side.cost+f.start*n.of.dense*4e-3); }
        // Fins that send warmth away: some blades round the axis, seen edge on by the star; a body that stands before one takes its worth.
        if (cool && cool->area>1) { const int blades=2+int(q[std::size_t(genes-2)]*5.99); const double slim=.4+q[std::size_t(genes-3)]*4, l=std::sqrt(cool->area/blades*slim), w=l/slim, z0=c.z+(q[std::size_t(genes-4)]-.5)*70*n.large, a0=kPi*q[std::size_t(genes-5)]; double from=0; for (const auto& e:f.bodies) if (std::fabs(e.at.z-z0)<w/2+wide(e)+std::fabs(e.axis.z)*e.half) from=std::max(from,std::max(std::hypot(foot(e).x,foot(e).y),std::hypot(head(e).x,head(e).y))+wide(e)); from=from*.92+.6;
            for (int i=0;i<blades;++i) { const double a=a0+2*kPi*i/blades; const V d{std::cos(a),std::sin(a),0}, up{0,0,1}; Sheet fin; fin.kind=P::Radiator; fin.sag=.02; fin.face=unit(cross(d,up)); for (V p:{d*from-up*(w/2),d*(from+l)-up*(w/2),d*(from+l)+up*(w/2),d*from+up*(w/2)}) fin.rim.push_back(p+V{0,0,z0}); f.fins.push_back(fin); if (lit>0 && std::fabs(z0-f.boom)<side.half+w/2 && std::fabs(d.y)*(from+l)>f.start) bad+=.05; } for (const auto& e:f.bodies) if (e.kind==P::Engine && e.at.z>z0) bad+=e.at.z-z0<w ? 0 : .05; b.wires+=cool->mass*.004*(std::fabs(z0-jetZ)+from+l*.5)+l*blades*n.of.dense*2e-3; }
        // What meets the dust with nothing before it is as wide as the shadow of the whole along its way.
        if (n.dust>0) { double wideX=0; for (const auto& e:f.bodies) wideX=std::max(wideX,std::max(std::hypot(foot(e).x,foot(e).y),std::hypot(head(e).x,head(e).y))+wide(e)); constexpr int N=24; const double cell=2*wideX/N; int hit=0; for (int i=0;i<N;++i) for (int j=0;j<N;++j) { const V p{(i+.5)*cell-wideX,(j+.5)*cell-wideX,0}; for (const auto& e:f.bodies) { V A=foot(e), B=head(e); A.z=B.z=0; if (between(p,p,A,B)<wide(e)) { ++hit; break; } } } b.shield+=hit*cell*cell*n.dust; }
        // To turn the whole, and to bear a jolt at berth: both grow with how far out the mass stands.
        for (const auto& e:f.bodies) { const double m=e.mass+(e.kind==P::Tank ? wetEach/tanks : e.kind==P::Home ? column*coat(e) : 0), d=length(e.at-c); b.wheels+=m*d*d*1e-5/(n.large*n.large);      // a large one takes its time to turn
            b.frame+=m*(e.turns ? n.ship.is.weight==shipwright::Weight::None ? 0 : .098*s.spin : n.jolt)*d*6/wall; }
        f.bill=b; f.can=bad<.02; return b.all()+bad*heavy*.5;
    };
    for (int run=0;run<4;++run) { std::vector<double> now; double was=1e300; for (int i=0;i<tries/4;++i) { ++best.tried; std::vector<double> q=now; const bool wild=now.empty() || i<tries/24; if (wild) { q.resize(std::size_t(genes)); for (auto& x:q) x=dice(); } else for (int k=1+int(dice()*3);k>0;--k) { auto& x=q[std::size_t(dice()*genes)]; x=dice()<.35 ? dice() : std::clamp(x+(dice()-.5)*.3,0.,1.); }
            Form f; const double c=build(q,f), heat=.03*std::max(0.,1-double(i)/(tries/4.)*1.15); if (c<was || (!wild && c<1e299 && dice()<std::exp(-(c/was-1)/std::max(heat*.1,1e-9)))) { was=c; now=q; } if (c<least) { least=c; top=q; form=f; } } }
    if (top.empty()) return best;
    const long tried=best.tried; if (lit>0) { side=spread(form.start,std::max(40,tries/20),false); build(top,form); side=wing(n,lit/2,areal,form.start,wingGene,24); }
    best=form; best.tried=tried; std::vector<Bar> kept=best.bars;
    const auto burnt=[&](V a, V b) { if (n.burns) for (const auto& e:best.bodies) if (e.kind==P::Engine) for (int i=0;i<=24;++i) { const V p=a+(b-a)*(i/24.); const double back=foot(e).z-e.r*.9-p.z; if (back>0 && std::hypot(p.x-e.at.x,p.y-e.at.y)<e.r*.7+back*.2) return true; } return false; };
    // The skeleton of what is still and of what turns. A body is held at its ends and at four places round it.
    for (int turning=0;turning<(spins ? 2 : 1);++turning) {
        std::vector<Joint> js; std::vector<Beam> beams; V low{0,0,1e9}, high{0,0,-1e9}; double broad=0; for (int i=0;i<int(best.bodies.size());++i) { const auto& e=best.bodies[std::size_t(i)]; if (int(e.turns)!=turning) continue; const V a=std::fabs(e.axis.z)<.9 ? unit(cross(e.axis,V{0,0,1})) : V{1,0,0}, b=cross(e.axis,a); const double R=wide(e), full=e.mass+(e.kind==P::Home ? column*coat(e) : e.kind==P::Tank ? wetEachOf(s,best) : 0); const int first=int(js.size()); const bool engine=e.kind==P::Engine;
            for (V p:{e.axis*(e.half+R),e.axis*-(e.half+R),a*R,a*-R,b*R,b*-R}) { Joint j; j.at=e.at+p; j.of=i; j.held=!turning && engine; const double m=full/6; const V out_=turning ? V{e.at.x,e.at.y,0}*(m*spinRate2(s)) : V{}; for (V d:{V{0,0,-1},V{0,0,1},V{1,0,0},V{0,1,0}}) j.force.push_back(out_+d*(m*n.jolt)); js.push_back(j); low.z=std::min(low.z,j.at.z); high.z=std::max(high.z,j.at.z); broad=std::max(broad,std::hypot(j.at.x,j.at.y)); }
            for (int p=0;p<6;++p) for (int q=p+1;q<6;++q) beams.push_back({first+p,first+q,1,true}); }
        if (js.empty()) continue; const double hub=std::max(2.,n.tall*1.2); if (turning || spins) for (int i=0;i<6;++i) { Joint j; const double a=kPi/3*i; j.at={hub*std::cos(a),hub*std::sin(a),turning ? (i%2 ? 1. : -1.)*hub*.6 : low.z>0 ? low.z : 0}; j.held=turning; j.force.assign(4,{}); js.push_back(j); }
        // Empty places round the axis where bars may meet.
        const int floors=5; for (int z=0;z<floors;++z) for (int i=0;i<7;++i) { Joint j; const double a=kPi/3*i+.5*(z%2), r=i==6 ? 0 : broad*(.35+.35*(z%3)/2.); j.at={r*std::cos(a),r*std::sin(a),low.z+(high.z-low.z)*(z+.5)/floors}; j.force.assign(4,{}); bool inside=false; for (const auto& e:best.bodies) inside=inside || between(j.at,j.at,foot(e),head(e))<wide(e)+.1; if (!inside) js.push_back(j); }
        const double far=std::max(broad*1.3,(high.z-low.z)*.55); for (int a=0;a<int(js.size());++a) for (int b=a+1;b<int(js.size());++b) { const auto &p=js[std::size_t(a)], &q=js[std::size_t(b)]; if ((p.held && q.held) || (p.of>=0 && p.of==q.of)) continue; const V d=q.at-p.at; const double L=length(d); if (L<.05 || L>far || burnt(p.at,q.at)) continue; bool through=false; for (int i=0;i<int(best.bodies.size()) && !through;++i) { const auto& e=best.bodies[std::size_t(i)]; const double cut=i==p.of || i==q.of ? .985 : 1.0; const V in=d*.02; through=between(p.at+in,q.at-in,foot(e),head(e))<wide(e)*cut; } if (!through) beams.push_back({a,b,1,false}); }
        auto f=frame(n.of,js,std::move(beams),22); if (turning==0) best.bill.frame=0; best.bill.frame+=f.mass; for (auto& b:f.bars) { b.group=turning; kept.push_back(b); } }
    // Blades that cool, and what bears so little that its bars were taken away, are tied by the three shortest bars there are to what already holds together: three keep it from swinging.
    std::vector<std::vector<V>> parts; std::vector<double> weigh; for (const auto& e:best.bodies) { parts.push_back(holds(e)); weigh.push_back(e.mass+(e.kind==P::Tank ? wetEachOf(s,best) : 0)); } for (const auto& f:best.fins) { parts.push_back(holds(f)); weigh.push_back(cool->mass/double(best.fins.size())); const V in=(f.rim[0]+f.rim[3])*.5, out_=(f.rim[1]+f.rim[2])*.5; Bar spar{in,out_,0,true,0}; best.bill.frame+=bar(n.of,weigh.back()*n.jolt,length(out_-in),true,spar.r); kept.push_back(spar); }
    const auto spinning=[&](std::size_t i) { return i<best.bodies.size() && best.bodies[i].turns; };
    for (std::size_t guard=0;guard<parts.size();++guard) {
        const auto of=clusters(best.bodies,parts,kept); struct Tie { double L; V a, b; std::size_t i; }; std::vector<Tie> ties; int core[2]{-1,-1}; double most[2]{0,0}; for (std::size_t i=0;i<parts.size();++i) { double m=0; for (std::size_t j=0;j<parts.size();++j) if (of[j]==of[i]) m+=weigh[j]; const int t=spinning(i); if (m>most[t]) { most[t]=m; core[t]=of[i]; } }
        for (int strict=1;strict>=0 && ties.empty();--strict) for (std::size_t i=0;i<parts.size();++i) if (of[i]!=core[spinning(i)]) for (std::size_t j=0;j<parts.size();++j) if (of[j]==core[spinning(i)] && spinning(j)==spinning(i)) for (const V& p:parts[i]) for (const V& q:parts[j]) { bool through=strict && burnt(p,q); const V in=(q-p)*.02; for (std::size_t e=0;e<best.bodies.size() && strict && !through;++e) through=between(p+in,q-in,foot(best.bodies[e]),head(best.bodies[e]))<wide(best.bodies[e])*(e==i || e==j ? .985 : 1); if (!through) ties.push_back({length(p-q),p,q,i}); }
        if (ties.empty()) break; std::sort(ties.begin(),ties.end(),[](const Tie& a, const Tie& b) { return a.L<b.L; }); const auto first=ties[0]; int laid=0; std::vector<V> used; double load=0; for (std::size_t j=0;j<parts.size();++j) if (of[j]==of[first.i]) load+=weigh[j];
        for (const auto& t:ties) { if (of[t.i]!=of[first.i] || laid==3) continue; bool again=false; for (const V& u:used) again=again || length(u-t.a)<.05; if (again) continue; used.push_back(t.a); ++laid; Bar b{t.a,t.b,0,true,spinning(t.i) ? 1 : 0}; best.bill.frame+=bar(n.of,load*(spinning(t.i) ? .098*s.spin : n.jolt),std::max(t.L,.1),true,b.r); kept.push_back(b); }
    }
    best.bars=kept; if (lit>0) { // the pin about which the sheets follow the star, out to them from the nearest body
        const Body* near=nullptr; double d=1e300; for (const auto& e:best.bodies) if (!e.turns) if (const double t=std::fabs(e.at.z-best.boom)+std::hypot(e.at.x,e.at.y);t<d) { d=t; near=&e; } if (near) { Bar pin; pin.a={0,0,best.boom}; pin.b=near->at; pin.r=1.2; pin.pressed=true; if (length(pin.b-pin.a)>1) best.bars.push_back(pin); } best.bill.wing=2*side.cost; for (int e:{1,-1}) { for (auto w:side.sheets) { for (auto& p:w.rim) p.y*=e; if (e<0) std::reverse(w.rim.begin(),w.rim.end()); best.sheets.push_back(w); } for (auto b:side.bars) { b.a.y*=e; b.b.y*=e; b.group=2; best.bars.push_back(b); } } }
    return best;
}
/// How far out its sheets and its bodies reach, m.
inline double span(const Form& f) { double r=1; for (const auto& b:f.bodies) r=std::max(r,length(b.at)+b.half+b.r+b.skin); for (const auto* l:{&f.sheets,&f.fins}) for (const auto& s:*l) for (const V& p:s.rim) r=std::max(r,length(p)); return r; }
/// A ball round all of it, its wings at any turn about their pin: how high on the axis its middle is and its radius, m.
struct Ball { double middle=0, r=1; };
inline Ball around(const Form& f) {
    double wing=0; for (const auto& s:f.sheets) for (const V& p:s.rim) wing=std::max(wing,length(p)); double lo=1e300, hi=-1e300; const auto take=[&](double z, double r) { lo=std::min(lo,z-r); hi=std::max(hi,z+r); };
    for (const auto& b:f.bodies) take(b.at.z,b.half+b.r+b.skin); if (wing>0) take(f.boom,wing); for (const auto& s:f.fins) for (const V& p:s.rim) take(p.z,0); if (lo>hi) return {}; Ball o; o.middle=(lo+hi)/2; const V m{0,0,o.middle};
    for (const auto& b:f.bodies) o.r=std::max(o.r,length(b.at-m)+b.half+b.r+b.skin); if (wing>0) o.r=std::max(o.r,std::fabs(f.boom-o.middle)+wing); for (const auto& s:f.fins) for (const V& p:s.rim) o.r=std::max(o.r,length(p-m)); return o;
}
/// The hub that joins the two wings and turns with them on the pin: from every root of one to the same root of the other, a ring through the roots, spokes to the axle. In the axes of the sheets.
inline std::vector<Bar> hub(const Form& f) {
    double least=1e300; for (const auto& b:f.bars) if (b.group==2) for (const V& p:{b.a,b.b}) if (p.y>0) least=std::min(least,p.y); std::vector<V> roots; std::vector<Bar> o; if (least>1e299) return o; const double k=std::min(f.start/6,1.), same=.05*k;      // small things have thin axles
    for (const auto& b:f.bars) if (b.group==2) for (const V& p:{b.a,b.b}) if (p.y>0 && p.y<least+same) { bool had=false; for (const V& q:roots) had|=length(p-q)<same; if (!had) roots.push_back(p); }
    std::sort(roots.begin(),roots.end(),[](const V& a, const V& b) { return std::atan2(a.z,a.x)<std::atan2(b.z,b.x); }); const auto add=[&](V a, V b, double r) { if (length(a-b)<same) return; Bar q; q.a=a; q.b=b; q.r=r*k; q.pressed=true; q.group=2; o.push_back(q); }; const auto other=[](V p) { p.y=-p.y; return p; };
    const V axle{0,least,0}; add(axle,other(axle),1.2); for (std::size_t i=0;i<roots.size();++i) { const V p=roots[i], next=roots[(i+1)%roots.size()]; add(p,other(p),.4); for (int e=0;e<2;++e) { add(e ? other(p) : p,e ? other(axle) : axle,.35); if (roots.size()>2 || i) add(e ? other(p) : p,e ? other(next) : next,.3); } } return o;
}
/// A form as a row of numbers and back, to be kept with the planet of its builders: to grow one takes seconds. Of what stands on both sides of the axis one side is kept.
inline std::vector<double> pack(const Form& f) {
    std::vector<double> o{f.boom,f.start,f.spin,double(f.bodies.size())}; for (const auto& b:f.bodies) o.insert(o.end(),{double(b.kind),b.at.x,b.at.y,b.at.z,b.axis.x,b.axis.y,b.axis.z,b.r,b.half,b.mass,double(b.turns),b.skin});
    const auto sheets=[&](const std::vector<Sheet>& l, std::size_t n) { o.push_back(double(n)); for (std::size_t i=0;i<n;++i) { const auto& s=l[i]; o.insert(o.end(),{double(s.kind),s.face.x,s.face.y,s.face.z,s.sag,double(s.rim.size())}); for (const V& p:s.rim) o.insert(o.end(),{p.x,p.y,p.z}); } }; sheets(f.fins,f.fins.size()); sheets(f.sheets,f.sheets.size()/2);
    std::size_t still=0, winged=0; for (const auto& b:f.bars) (b.group==2 ? winged : still)++; o.push_back(double(still+winged/2)); std::size_t w=0; for (const auto& b:f.bars) { if (b.group==2 && w++>=winged/2) continue; o.insert(o.end(),{b.a.x,b.a.y,b.a.z,b.b.x,b.b.y,b.b.z,b.pressed ? -b.r : b.r,double(b.group)}); } return o;
}
inline Form unpack(const std::vector<double>& v) {
    Form f; std::size_t i=0; bool good=true; const auto n=[&] { if (i<v.size()) return v[i++]; good=false; return 0.; }; const auto many=[&] { return good ? std::size_t(std::clamp(n(),0.,5000.)) : std::size_t(0); }; f.boom=n(); f.start=n(); f.spin=n();
    for (std::size_t k=many();k>0 && good;--k) { Body b; b.kind=P::Kind(int(n())); b.at.x=n(); b.at.y=n(); b.at.z=n(); b.axis.x=n(); b.axis.y=n(); b.axis.z=n(); b.r=n(); b.half=n(); b.mass=n(); b.turns=n()!=0; b.skin=n(); f.bodies.push_back(b); }
    for (auto* l:{&f.fins,&f.sheets}) for (std::size_t k=many();k>0 && good;--k) { Sheet s; s.kind=P::Kind(int(n())); s.face.x=n(); s.face.y=n(); s.face.z=n(); s.sag=n(); for (std::size_t c=many();c>0 && good;--c) { V p; p.x=n(); p.y=n(); p.z=n(); s.rim.push_back(p); } l->push_back(s); }
    for (std::size_t k=many();k>0 && good;--k) { Bar b; b.a.x=n(); b.a.y=n(); b.a.z=n(); b.b.x=n(); b.b.y=n(); b.b.z=n(); b.r=n(); b.pressed=b.r<0; b.r=std::fabs(b.r); b.group=int(n()); f.bars.push_back(b); }
    if (!good) return {}; for (std::size_t k=f.sheets.size(), j=0;j<k;++j) { auto s=f.sheets[j]; for (auto& p:s.rim) p.y=-p.y; std::reverse(s.rim.begin(),s.rim.end()); f.sheets.push_back(s); } for (std::size_t k=f.bars.size(), j=0;j<k;++j) if (f.bars[j].group==2) { auto b=f.bars[j]; b.a.y=-b.a.y; b.b.y=-b.b.y; f.bars.push_back(b); } f.can=!f.bodies.empty(); return f;
}
} // namespace aiverse::genesis::shipform
