#pragma once
// GENESIS, the plan of a machine that stands (LabourForm.h): neither a gear nor a stand is drawn beforehand.
//
//  - The drive: between what a force gives (a turn or a pull, at its own pace) and what the edge asks for lie parts that change one into the other: a pair of wheels with teeth, a
//    band, a lever, a crank, a screw, a drum, a block of pulleys, a pipe under pressure, an arm that is pushed round. Every order of up to four of them is tried; how far each changes the pace is shared
//    out between them, each gets as large as its load asks for, and the cheapest over the year, with what it loses on the way, stays.
//  - The stand: between the places where the machine pushes and the ground all bars are allowed that do not pass through what has to stay free (edge, matter, hands). Those that
//    carry little lose their stuff to those that carry much, until the least stuff holds all loads (a ground structure, Dorn 1964; Michell 1904). Long bars that are pressed count as heavier, for they buckle.
//
//   const auto chain=stand::drive(from, to, stuffs);  const auto frame=stand::brace(loads, grounds, free, stuff);
//
// No engine, no pictures, no files, no chance. docs/labour.md
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <utility>
#include <vector>

namespace aiverse::genesis::labour::stand {
using P=std::array<double,3>; inline constexpr double kPi=3.14159265358979323846;
inline P sub(P a, P b) { return {a[0]-b[0],a[1]-b[1],a[2]-b[2]}; } inline double len(P a) { return std::sqrt(a[0]*a[0]+a[1]*a[1]+a[2]*a[2]); }

enum class Part : std::uint8_t { Gear, Band, Lever, Crank, Screw, Drum, Block, Pipe, Arm }; inline constexpr int kParts=9;
/// big: radius of the larger wheel, of a drum, a crank or a pipe, or the longer arm of a lever; small: the other one; far: between their middles; wide: of a rim; turns: it gives a turn; pace: rad/s or m/s it gives; load: N m or N it gives.
struct Link { Part part=Part::Gear; double ratio=1, big=.1, small=.1, far=.2, wide=.05, kg=0, pace=0, load=0; bool turns=true; };
/// What gives or takes: a turn (rad/s, N m) or a pull (m/s, N); sweep: m it goes to and fro, 0 for a turn or a long way.
struct Motion { bool turns=true; double pace=10, watts=1000, sweep=0; };
struct Stuffs { double pa=1e8, dense=7800, price=1, ropePa=0, years=10, craft=5; double watt=0, pipePa=0; bool teeth=true, thread=true; };      // pipePa: of a liquid in a pipe, 0: they have none; teeth, thread: they have wheels with teeth, screws; pa: that it may bear; ropePa: of a band or rope, 0: they have none; watt: price of a watt for a year at the hours it runs
struct Drive { bool can=false; std::vector<Link> links; double keeps=1, cost=1e30, kg=0; int tried=0; };

// GIVEN(labour-stand): what every part keeps of the force and the craft it asks for; the places where bars may meet (LabourForm.h); to come out of Devise.h and a finer net.
inline constexpr std::array<double,kParts> kKeeps{.96,.95,.97,.93,.35,.96,.93,.85,.93}, kKnown{3,2.5,0,4,3.5,1.5,2,6,2};
inline Drive drive(Motion from, Motion to, const Stuffs& s) {
    Drive best; const auto in=[](Part p) { return p==Part::Gear || p==Part::Band || p==Part::Crank || p==Part::Screw || p==Part::Drum; }; const auto out=[](Part p) { return p==Part::Gear || p==Part::Band || p==Part::Arm; };
    const auto weigh=[&](const std::vector<Part>& seq) {
        ++best.tried; Drive d; double keep=1; for (Part p:seq) keep*=kKeeps[std::size_t(p)]; double turn=from.turns ? from.pace : 0, pull=from.turns ? 0 : from.pace, W=from.watts;
        // What the parts of fixed size leave has to be shared among those that change a pace. A turn becomes a pull at a radius that the last part sets.
        double lo=0, hi=0; std::vector<std::array<double,2>> range; int pivot=-1; for (std::size_t i=0;i<seq.size();++i) { std::array<double,2> r{0,0}; switch (seq[i]) { case Part::Gear: r={std::log(1/6.),std::log(6.)}; break; case Part::Band: r={std::log(1/5.),std::log(5.)}; break; case Part::Lever: r={std::log(1/8.),std::log(8.)}; if (to.sweep<=0) return; break; case Part::Block: r={std::log(1/6.),std::log(6.)}; break; case Part::Arm: r={std::log(kPi/2/.8),std::log(kPi/2/.04)}; break; case Part::Pipe: r={std::log(1/8.),std::log(8.)}; if (to.sweep<=0) return; break;
            case Part::Crank: if (to.sweep<=0) return; pivot=int(i); break; case Part::Screw: r={std::log(.004/2/kPi),std::log(.05/2/kPi)}; if (to.sweep<=0) return; break; case Part::Drum: r={std::log(.04),std::log(1.6)}; break; } range.push_back(r); lo+=r[0]; hi+=r[1]; }
        double want; if (from.turns==to.turns) want=std::log(to.pace/from.pace); else want=std::log(to.pace/from.pace);      // m/s for a rad/s: a radius
        if (pivot>=0) { double after=1; (void)after; want-=std::log(to.sweep/kPi*1.); }      // a crank gives its sweep in half a turn
        if (want<lo-1e-9 || want>hi+1e-9) return; double t=hi>lo ? (want-lo)/(hi-lo) : 0; if (lo<=0 && hi>=0 && hi>lo) {      // as little change as will do: from none towards the end that is asked for
            t=-1; } W=from.watts; double cost=0;
        for (std::size_t i=0;i<seq.size();++i) { Link k; k.part=seq[i]; double r=t>=0 ? range[i][0]+(range[i][1]-range[i][0])*t : want>=0 ? range[i][1]*(want/std::max(hi,1e-9)) : range[i][0]*(want/std::min(lo,-1e-9)); if (seq[i]==Part::Crank) r=std::log(to.sweep/kPi); k.ratio=std::exp(r); W*=kKeeps[std::size_t(seq[i])]; double moving=0; const bool last=i+1==seq.size();
            const auto wheel=[&](double T, double a, double share) { return std::cbrt(std::max(T,.01)/(a*share*s.pa)); };
            switch (seq[i]) {
                case Part::Gear: case Part::Band: { const double was=turn; turn*=k.ratio; const double T=W/std::min(was,turn); if (seq[i]==Part::Gear) { k.big=std::max(wheel(T,.3,.045),.03); k.wide=.3*k.big; k.small=k.big*std::min(k.ratio,1/k.ratio); if (k.small<.12*k.big) return; k.far=k.big+k.small; k.kg=s.dense*kPi*k.wide*(k.big*k.big*.45+k.small*k.small*.8); moving=k.big*std::min(was,turn); if (moving>18) return; }
                    else { if (s.ropePa<=0) return; k.big=std::max(std::cbrt(T/(.35*.012*s.ropePa*.5)),.06); k.wide=.35*k.big; k.small=k.big*std::min(k.ratio,1/k.ratio); k.far=std::max(2.2*(k.big+k.small),.4); k.kg=s.dense*(2*kPi*k.wide*k.big*k.big*.07+kPi*k.small*k.small*k.wide*.5)+60*k.wide*k.far; moving=k.big*std::min(was,turn); if (moving>30) return; } k.pace=turn; k.load=W/turn; k.turns=true; break; }
                case Part::Lever: { pull*=k.ratio; const double F=W/std::max(pull,1e-3), way=last ? to.sweep : to.sweep/std::max(k.ratio,.01); const double a=std::max(1.3*way,.15), b=a/k.ratio; k.big=std::max(a,b); k.small=std::min(a,b); if (k.big>6 || k.small<.03) return; k.far=k.big+k.small; const double M=F*a*2, z=M/s.pa; k.wide=std::cbrt(6*z/.5); k.kg=s.dense*.5*k.wide*k.wide*k.far*.6; k.pace=pull; k.load=F; k.turns=false; break; }
                case Part::Crank: { k.big=to.sweep/2; pull=turn*to.sweep/kPi; const double F=W/std::max(pull,1e-3)*1.6; k.small=std::max(std::cbrt(16*F*k.big/(kPi*s.pa)),.02); k.far=3.2*k.big; k.wide=k.small; k.kg=s.dense*(k.small*k.small*4*(k.big+k.far)+kPi*k.big*k.big*k.small); k.pace=pull; k.load=F; k.turns=false; break; }
                case Part::Screw: { pull=turn*k.ratio; const double F=W/std::max(pull,1e-4); k.big=std::max(std::sqrt(F/(kPi*s.pa*.35)),.015); k.small=k.big*.8; k.far=to.sweep+4*k.big; if (k.ratio*2*kPi>k.big*1.5) return; k.wide=2*k.big; k.kg=s.dense*kPi*k.big*k.big*(k.far+4*k.big); k.pace=pull; k.load=F; k.turns=false; break; }
                case Part::Drum: { if (s.ropePa<=0) return; pull=turn*k.ratio; const double F=W/std::max(pull,1e-3), rope=std::sqrt(F/(kPi*s.ropePa*.17)); k.big=k.ratio; k.small=rope; if (k.big<10*rope) return; k.wide=std::max(.3*k.big,8*rope); k.far=0; k.kg=s.dense*(2*kPi*k.big*k.wide*std::max(.006,rope*.7)+2*kPi*k.big*k.big*.006); k.pace=pull; k.load=F; k.turns=false; break; }
                case Part::Block: { if (s.ropePa<=0) return; pull*=k.ratio; const double F=W/std::max(pull,1e-3); const double n=std::max(1.,std::round(std::max(k.ratio,1/k.ratio))); if (n<2) return; const double rope=std::sqrt(F/(k.ratio<1 ? n : 1.)/(kPi*s.ropePa*.17)); k.small=rope; k.big=std::max(10*rope,.04); k.wide=3*rope*n; k.far=0; k.kg=s.dense*kPi*k.big*k.big*k.wide*.5; k.pace=pull; k.load=F; k.turns=false; break; }
                case Part::Arm: { turn=pull*k.ratio; const double T=W/turn*1.6; k.big=kPi/2/k.ratio; k.small=std::max(std::cbrt(16*T/(kPi*s.pa)),.015); k.far=3.2*k.big; k.wide=k.small; k.kg=s.dense*k.small*k.small*4*(k.big+k.far); k.pace=turn; k.load=W/turn; k.turns=true; break; }
                case Part::Pipe: { const double was=pull; pull*=k.ratio; const double F=W/std::max(pull,1e-3), bar=std::min(s.pipePa,.12*s.pa); k.big=std::max(std::sqrt(F/(kPi*bar)),.012); k.small=std::max(std::sqrt(W/std::max(was,1e-3)/(kPi*bar)),.012); const double wall=std::max(bar*k.big/s.pa,.003), way=to.sweep; k.far=way; k.wide=wall; k.kg=s.dense*2*kPi*wall*(k.big*way*1.3+k.small*way/std::max(k.ratio,.01)*1.3)+900*kPi*k.big*k.big*way; k.pace=pull; k.load=F; k.turns=false; break; } }
            if (!std::isfinite(k.kg)) return; cost+=k.kg*s.price*2/s.years+.01*(seq[i]==Part::Pipe ? 3 : seq[i]==Part::Gear ? 2 : seq[i]==Part::Screw ? 2 : 1)*std::pow(.8,s.craft)/s.years*(1+std::cbrt(k.kg/20)); d.kg+=k.kg; d.links.push_back(k); }
        d.can=true; d.keeps=keep; d.cost=cost+(1/keep-1)*to.watts*s.watt; if (d.cost<best.cost) { const int n=best.tried; best=d; best.tried=n; } };
    std::vector<Part> seq; if (from.turns==to.turns && std::fabs(std::log(to.pace/from.pace))<.05) { best.can=true; best.cost=0; return best; }
    const auto grow=[&](const auto& self, bool turns) -> void { if (!seq.empty() && turns==to.turns) weigh(seq); if (seq.size()>=4) return; for (int i=0;i<kParts;++i) { const Part p=Part(i); if (in(p)!=turns || s.craft<kKnown[std::size_t(i)] || (p==Part::Pipe && s.pipePa<2e5) || (p==Part::Gear && !s.teeth) || (p==Part::Screw && !s.thread)) continue; seq.push_back(p); self(self,out(p)); seq.pop_back(); } }; grow(grow,from.turns); return best;
}

/// A place that is pushed: one force for every case.
struct Load { P at{}; std::vector<P> push; };
struct Free { P low{}, high{}; };      // a room that no bar crosses
struct Bar { int a=0, b=0; double r=.02, newton=0; };      // newton: above 0 it is pulled, below it is pressed
struct Frame { bool can=false; std::vector<P> node; std::vector<Bar> bar; std::vector<char> foot; double kg=0, stonesN=0; int tried=0; };      // stonesN: N of stones on the feet that would lift
struct Beams { double pa=1e8, stiff=5e10, dense=7800, joint=2, stone=0; };      // joint: kg of the stuff that the work on the two ends of one bar is worth; stone: the same for each N that a foot has to be held down with

/// loads: first in the list of nodes and always there; grid: places where bars may meet; those at z 0 stand on the ground.
inline Frame brace(const std::vector<Load>& loads, const std::vector<P>& grid, const std::vector<Free>& free, const Beams& s) {
    Frame o; if (loads.empty()) return o; const std::size_t given=loads[0].push.size(), cases=given+2;      // two more, in which every place that is pressed is also shoved aside a little: what only stands because nobody touches it does not count
    for (const auto& l:loads) o.node.push_back(l.at); const auto inside=[&](P p) { for (const auto& f:free) { bool in=true; for (int i=0;i<3;++i) in=in && p[std::size_t(i)]>f.low[std::size_t(i)]+1e-6 && p[std::size_t(i)]<f.high[std::size_t(i)]-1e-6; if (in) return true; } return false; };
    for (const auto& p:grid) { if (inside(p)) continue; bool near=false; for (const auto& q:o.node) near=near || len(sub(p,q))<.04; if (!near) o.node.push_back(p); } const std::size_t N=o.node.size(); o.foot.assign(N,0); double wide=0; for (std::size_t i=0;i<N;++i) { o.foot[i]=o.node[i][2]<1e-6; for (std::size_t j=0;j<i;++j) wide=std::max(wide,len(sub(o.node[i],o.node[j]))); }
    struct Way { int a, b; double l; P d; double keep, area; };      // what is alike on both sides is made alike on both sides
    std::vector<int> twin(N,-1); bool alike=true; for (std::size_t i=0;i<N;++i) { for (std::size_t j=0;j<N;++j) if (len({o.node[i][0]-o.node[j][0],o.node[i][1]+o.node[j][1],o.node[i][2]-o.node[j][2]})<1e-3) twin[i]=int(j); alike=alike && twin[i]>=0; }
    std::vector<Way> ways;
    for (std::size_t i=0;i<N;++i) for (std::size_t j=i+1;j<N;++j) { if (o.foot[i] && o.foot[j]) continue; const P e=sub(o.node[j],o.node[i]); const double l=len(e); bool no=l<1e-3; const int steps=int(std::clamp(l/.04,8.,60.)); if (!free.empty()) for (int k=1;k<steps && !no;++k) { const double u=double(k)/steps; no=inside({o.node[i][0]+e[0]*u,o.node[i][1]+e[1]*u,o.node[i][2]+e[2]*u}); }
        for (std::size_t k=0;k<N && !no;++k) if (k!=i && k!=j) { const P q=sub(o.node[k],o.node[i]); const double u=(q[0]*e[0]+q[1]*e[1]+q[2]*e[2])/l/l; if (u>.02 && u<.98) no=len({q[0]-e[0]*u,q[1]-e[1]*u,q[2]-e[2]*u})<1e-3*l+.004; } if (!no) ways.push_back({int(i),int(j),l,{e[0]/l,e[1]/l,e[2]/l},l,1}); }
    std::vector<int> dof(N,-1); int D=0; for (std::size_t i=0;i<N;++i) if (!o.foot[i]) { dof[i]=D; D+=3; } if (!D) return o; const std::size_t n=std::size_t(D);
    std::vector<double> K(n*n), F(n*cases), U; for (std::size_t i=0;i<loads.size();++i) if (dof[i]>=0) for (std::size_t c=0;c<cases;++c) for (int k=0;k<3;++k) F[c*n+std::size_t(dof[i]+k)]=loads[i].push[c<given ? c : 0][std::size_t(k)]; double top=0; for (const double f:F) top=std::max(top,std::fabs(f)); if (top<=0) return o; for (auto& f:F) f/=top; const auto still=F;
    std::vector<double> force(ways.size()*cases);
    const auto solve=[&] {
        std::fill(K.begin(),K.end(),0.); for (const auto& w:ways) if (w.area>0) { const double k=w.area/w.keep; const int a=dof[std::size_t(w.a)], b=dof[std::size_t(w.b)]; for (int i=0;i<3;++i) for (int j=0;j<3;++j) { const double v=k*w.d[std::size_t(i)]*w.d[std::size_t(j)]; if (a>=0) K[std::size_t(a+i)*n+std::size_t(a+j)]+=v; if (b>=0) K[std::size_t(b+i)*n+std::size_t(b+j)]+=v; if (a>=0 && b>=0) { K[std::size_t(a+i)*n+std::size_t(b+j)]-=v; K[std::size_t(b+i)*n+std::size_t(a+j)]-=v; } } }
        double most=0; for (std::size_t i=0;i<n;++i) most=std::max(most,K[i*n+i]); for (std::size_t i=0;i<n;++i) K[i*n+i]+=1e-9*most;
        for (std::size_t j=0;j<n;++j) { double d=K[j*n+j]; for (std::size_t k=0;k<j;++k) d-=K[j*n+k]*K[j*n+k]; if (d<=0) return false; const double q=std::sqrt(d); K[j*n+j]=q; for (std::size_t i=j+1;i<n;++i) { double v=K[i*n+j]; const double *x=&K[i*n], *y=&K[j*n]; for (std::size_t k=0;k<j;++k) v-=x[k]*y[k]; K[i*n+j]=v/q; } }
        U=F; for (std::size_t c=0;c<cases;++c) { double* u=&U[c*n]; for (std::size_t i=0;i<n;++i) { double v=u[i]; for (std::size_t k=0;k<i;++k) v-=K[i*n+k]*u[k]; u[i]=v/K[i*n+i]; } for (std::size_t i=n;i-->0;) { double v=u[i]; for (std::size_t k=i+1;k<n;++k) v-=K[k*n+i]*u[k]; u[i]=v/K[i*n+i]; } }
        for (std::size_t i=0;i<ways.size();++i) { const auto& w=ways[i]; for (std::size_t c=0;c<cases;++c) { double e=0; for (int k=0;k<3;++k) { if (dof[std::size_t(w.b)]>=0) e+=w.d[std::size_t(k)]*U[c*n+std::size_t(dof[std::size_t(w.b)]+k)]; if (dof[std::size_t(w.a)]>=0) e-=w.d[std::size_t(k)]*U[c*n+std::size_t(dof[std::size_t(w.a)]+k)]; } force[i*cases+c]=e*w.area/w.keep; } } return true; };
    constexpr int kRounds=56;
    // A pressed bar needs a wall that keeps it straight: a tube of radius r with walls a tenth of that buckles at pi^2 E I / l^2.
    const auto tube=[&](double f, double l) { const double yield=std::sqrt(f/(s.pa*.6)), euler=std::pow(f*3*l*l/(kPi*kPi*kPi*s.stiff*.095),.25); return std::max(yield,euler); };      // its radius; metal in it: .6 r^2
    // Each round every bar is worth what it carried for each kg of it: what costs more than it carries fades, and few thick bars outdo many thin ones.
    const auto metal=[&](double pull, double press, double l) { const bool rod=press<.02*pull; const double r=rod ? std::sqrt(pull/(kPi*s.pa)) : std::max(tube(press,l),std::sqrt(pull/(s.pa*.6))); return s.dense*l*(rod ? kPi : .6)*r*r; };
    for (int turn=0;turn<kRounds;++turn) { ++o.tried; if (!solve()) return o; double most=0; for (std::size_t i=0;i<ways.size();++i) { auto& w=ways[i]; double pull=0, press=0; for (std::size_t c=0;c<cases;++c) { pull=std::max(pull,force[i*cases+c]); press=std::max(press,-force[i*cases+c]); }
            const double up=std::max(pull,press); w.area=up; if (up>1e-12) w.keep=turn<6 ? w.l : (metal(pull*top,press*top,w.l)+s.stone*pull*top*(o.foot[std::size_t(w.a)] || o.foot[std::size_t(w.b)] ? std::fabs(w.d[2]) : 0.)+s.joint*std::min(1.,(turn-6)/12.))/up; most=std::max(most,up); }
        if (turn>=6) { std::vector<double> aside(N,0.); for (std::size_t i=0;i<ways.size();++i) { double press=0; for (std::size_t c=0;c<given;++c) press=std::max(press,-force[i*cases+c]); aside[std::size_t(ways[i].a)]+=.01*press; aside[std::size_t(ways[i].b)]+=.01*press; } F=still; for (std::size_t i=0;i<N;++i) if (dof[i]>=0) for (std::size_t k=0;k<2;++k) F[(given+k)*n+std::size_t(dof[i])+k]+=aside[i]; }
        if (alike) { std::vector<std::pair<long,std::size_t>> at; at.reserve(ways.size()); const auto key=[&](int a, int b) { return long(std::min(a,b))*long(N)+std::max(a,b); }; for (std::size_t i=0;i<ways.size();++i) at.push_back({key(ways[i].a,ways[i].b),i}); std::sort(at.begin(),at.end()); for (auto& w:ways) { const long k=key(twin[std::size_t(w.a)],twin[std::size_t(w.b)]); const auto it=std::lower_bound(at.begin(),at.end(),std::pair<long,std::size_t>{k,0}); if (it!=at.end() && it->first==k) { auto& v=ways[it->second]; if (v.area>w.area) { w.area=v.area; w.keep=v.keep; } else { v.area=w.area; v.keep=w.keep; } } } }
        if (turn<6) { for (auto& w:ways) w.area=std::max(w.area,1e-6*most); continue; } double all=0; for (const auto& w:ways) if (w.area>1e-3*most) all+=w.keep*w.area; const double floor=(turn<16 ? 1e-5 : turn<40 ? 5e-4 : 4e-3)*most; std::size_t left=0; for (const auto& w:ways) if (w.area>=floor) ways[left++]=w; ways.resize(left); force.assign(left*cases,0); if (all<=0) return o; for (auto& w:ways) w.keep/=all; }
    if (!solve()) return o; double off=0; { std::vector<double> sum=F; for (std::size_t i=0;i<ways.size();++i) for (std::size_t c=0;c<cases;++c) { const double f=force[i*cases+c]; for (int k=0;k<3;++k) { if (dof[std::size_t(ways[i].a)]>=0) sum[c*n+std::size_t(dof[std::size_t(ways[i].a)]+k)]+=f*ways[i].d[std::size_t(k)]; if (dof[std::size_t(ways[i].b)]>=0) sum[c*n+std::size_t(dof[std::size_t(ways[i].b)]+k)]-=f*ways[i].d[std::size_t(k)]; } } for (const double v:sum) off=std::max(off,std::fabs(v)); } if (off>.05) return o;
    std::vector<double> lift(N*cases,0.); std::vector<int> number(N,-1); std::vector<P> node; std::vector<char> foot; const auto keep=[&](int i) { auto& k=number[std::size_t(i)]; if (k<0) { k=int(node.size()); node.push_back(o.node[std::size_t(i)]); foot.push_back(o.foot[std::size_t(i)]); } return k; }; for (std::size_t i=0;i<loads.size();++i) keep(int(i));
    for (std::size_t i=0;i<ways.size();++i) { const auto& w=ways[i]; double pull=0, press=0; for (std::size_t c=0;c<cases;++c) { const double f=force[i*cases+c]*top; pull=std::max(pull,f); press=std::max(press,-f); for (int e:{0,1}) { const int at=e ? w.b : w.a; if (o.foot[std::size_t(at)]) lift[std::size_t(at)*cases+c]+=f*w.d[2]*(e ? -1 : 1); } }
        Bar b; b.a=keep(w.a); b.b=keep(w.b); const bool rod=press<.02*pull; b.r=std::max(rod ? std::sqrt(pull/(kPi*s.pa)) : std::max(tube(press,w.l),std::sqrt(pull/(s.pa*.6))),.004); b.newton=rod ? pull : -press; o.kg+=s.dense*w.l*(rod ? kPi : .6)*b.r*b.r; o.bar.push_back(b); }
    for (std::size_t i=0;i<N;++i) { double up=0; for (std::size_t c=0;c<cases;++c) up=std::max(up,lift[i*cases+c]); o.stonesN+=up; } o.node=std::move(node); o.foot=std::move(foot); o.can=!o.bar.empty(); return o;
}
} // namespace aiverse::genesis::labour::stand
