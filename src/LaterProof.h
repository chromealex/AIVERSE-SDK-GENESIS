#pragma once
// Asks the elastic body (Elastic.h) about what Later.h found: how far the top moves in the storm and how hard its matter is pressed and pulled, against what later::judge said.
// Matter that is thinner than a cell is spread over it: right for how a thing sways and is pressed as a whole, blind to a wall that folds or a hole that tears.
//
//   later::Sought k(site,seed,trials);  while (!k.step()) {}  k.stands      // k.kept: a building of one search that the elastic body did not refute; step(n): so many turns of the elastic body
#include "Elastic.h"
#include "Later.h"
#include <algorithm>
#include <memory>
#include <vector>

namespace aiverse::genesis::later {
struct Asked { double sway=0, said=0, press=0, pull=0, bearPress=0, bearPull=0, c=0; int cells=0, turns=0; bool solved=false; };      // sway, said: of the top against the height, asked and reckoned; press, pull: the most of it but for one cell in two hundred, in Pa of the matter itself; bearPress, bearPull: what it may bear, safety taken off
inline constexpr int kTurns=6000;
/// The question itself, turn by turn: go(n) until it says true, then said().
class Question {
public:
    Question(const Site& s, const Plan& p, const Sum& o, const Body& b) {
        const auto& m=s.have[std::size_t(p.bear)]; const auto& tie=s.have[std::size_t(p.tie)]; E=m.stiff*1e9; H=b.stemUp; const double W=2*b.wide; a.said=o.stem.sway; a.bearPress=m.press*1e0/detail::safe(m); a.bearPull=m.pull/detail::safe(m); if (b.heap.any() && m.weak && !tie.weak) a.bearPull=a.bearPress;      /* where bays are pulled a tie lies that was made for it (heaped) */ const double c=std::max(H/107,W/31); a.c=c; /* half as fine again finds the same things to bear a tenth to a half more and takes four times as long */ const int n=std::max(4,int(W/c)+2), up=int(H/c+.999); const double lo=-n*c/2; q.shape(n,n,up);
        std::vector<int> tier(q.nodes,-1); std::vector<int> count(std::size_t(p.tiers),0); fabric::Kind k; real.assign(q.nodes,0);
        if (b.heap.any()) {      // bays: matter spread through each room as thick as its floor of the house has it on the mean, and bare posts as bars
            const auto& g=b.heap; const auto put=[&](std::size_t i, double stiff, int t) { q.stiff[i]=std::max(q.stiff[i],float(stiff)); if (tier[i]<0) ++count[std::size_t(t)]; real[i]=1; tier[i]=t; };
            for (int z=0;z<up;++z) { const double Z=(z+.5)*c; if (Z>=g.up(g.nz)) continue; const int t=std::min(int(g.level(Z)),p.tiers-1); for (int y=0;y<n;++y) for (int x=0;x<n;++x) { const auto v=g.back(lo+(x+.5)*c,lo+(y+.5)*c,Z); const int I=int(std::floor(v[0])), J=int(std::floor(v[1])); if (g.room(I,J,t)) put(q.cell(x,y,z),E*c*std::clamp(double(o.matter[g.at(I,J,t)]),.005,1.),t); } }
            for (const auto& e:b.parts) if (e.is==Body::Is::Bar) { const double L=std::sqrt((e.X-e.x)*(e.X-e.x)+(e.Y-e.y)*(e.Y-e.y)+(e.Z-e.z)*(e.Z-e.z)); int was[3]{-1,-1,-1}; for (double t=0;t<=1;t+=.4*c/std::max(L,c)) { const int at[3]{std::clamp(int((e.x+(e.X-e.x)*t-lo)/c),0,n-1),std::clamp(int((e.y+(e.Y-e.y)*t-lo)/c),0,n-1),std::clamp(int((e.z+(e.Z-e.z)*t)/c),0,up-1)}; if (was[0]<0) std::copy(at,at+3,was); for (int a=0;a<3;++a) { /* from cell to cell through their faces: by an edge alone it would be a hinge */ was[a]=at[a]; const std::size_t i=q.cell(was[0],was[1],was[2]); if (q.stiff[i]<=0) put(i,E*c*std::min(1.,kPi*e.r*e.r/(c*c)),std::clamp(int(g.level((was[2]+.5)*c)),0,p.tiers-1)); } } } }
        else {
        const int K=p.threaded ? 1 : p.round;
        for (const auto& e:b.parts) { if (e.is==Body::Is::Cell && p.stacked) { const int t=e.tier; const auto& T=o.tiers[std::size_t(t)]; for (int z=0;z<up;++z) { const double Z=(z+.5)*c; if (Z<e.z-.5*c || Z>e.z+e.h+.5*c) continue; const double share=std::clamp(double(T.bears[std::size_t(std::clamp(int((Z-e.z)/e.h*T.cuts),0,T.cuts-1))]),.005,1.); for (int y=0;y<n;++y) for (int x=0;x<n;++x) { const double X=lo+(x+.5)*c, Y=lo+(y+.5)*c, d=b.of(e,X,Y,std::clamp(Z,e.z+.02*e.h,e.z+.98*e.h),k); const std::size_t i=q.cell(x,y,z); if (d<0 || ((x==int((e.x-lo)/c)) && y==int((e.y-lo)/c))) { q.stiff[i]=std::max(q.stiff[i],float(E*c*share)); real[i]=1; tier[i]=t; ++count[std::size_t(t)]; } } } }
        else if (e.is==Body::Is::Stem && !p.stacked) for (int z=0;z<up;++z) { const double Z=(z+.5)*c, u=std::min(1.,Z/e.h), cx=e.x+(e.X-e.x)*u, cy=e.y+(e.Y-e.y)*u, r=b.stem.wide(Z), hole=1-b.stem.wall, A=kPi*r*r*(1-hole*hole); std::vector<std::size_t> in; for (int y=0;y<n;++y) for (int x=0;x<n;++x) { const double X=lo+(x+.5)*c-cx, Y=lo+(y+.5)*c-cy; if (X*X+Y*Y<r*r) in.push_back(q.cell(x,y,z)); } if (in.empty()) { const int x=std::clamp(int((cx-lo)/c),0,n-1), y=std::clamp(int((cy-lo)/c),0,n-1); in.push_back(q.cell(x,y,z)); if (z) { /* a leaning stem steps from cell to cell: both keep it whole */ const double v=std::max(0.,(Z-c)/e.h); const int X=std::clamp(int((e.x+(e.X-e.x)*v-lo)/c),0,n-1), Y=std::clamp(int((e.y+(e.Y-e.y)*v-lo)/c),0,n-1); if (X!=x || Y!=y) { in.push_back(q.cell(X,y,z)); in.push_back(q.cell(X,Y,z)); } } } for (auto i:in) { q.stiff[i]=std::max(q.stiff[i],float(E*c*A/(double(in.size())*c*c))); real[i]=1; int t=0; while (t+1<p.tiers && Z>o.tiers[std::size_t(t+1)].z) ++t; if (Z>=o.tiers[0].z) { tier[i]=t; ++count[std::size_t(t)]; } } }
        else if (e.is==Body::Is::Bar && e.id==1) { const double L=std::sqrt((e.X-e.x)*(e.X-e.x)+(e.Y-e.y)*(e.Y-e.y)+(e.Z-e.z)*(e.Z-e.z)); for (double t=0;t<=1;t+=.4*c/std::max(L,c)) { const int x=std::clamp(int((e.x+(e.X-e.x)*t-lo)/c),0,n-1), y=std::clamp(int((e.y+(e.Y-e.y)*t-lo)/c),0,n-1), z=std::clamp(int((e.z+(e.Z-e.z)*t)/c),0,up-1); const std::size_t i=q.cell(x,y,z); q.stiff[i]=std::max(q.stiff[i],float(tie.stiff*1e9*c*std::min(1.,kPi*e.r*e.r/(c*c)))); } } } }
        // What comes down on a deck comes down through it: the deck and its struts only pass it on, and are not asked themselves, for they are far thinner than a cell (heaped, held).
        const auto pass=[&](double x, double y, double z, double share) { const int X=std::clamp(int((x-lo)/c),0,n-1), Y=std::clamp(int((y-lo)/c),0,n-1), Z=std::clamp(int(z/c),0,up-1); const std::size_t i=q.cell(X,Y,Z); if (q.stiff[i]<=0) q.stiff[i]=float(E*c*share); return std::array<int,3>{X,Y,Z}; }; struct Down { std::array<int,3> at; double newton; }; std::vector<Down> down_;
        for (const auto& e:o.berths) { std::vector<std::array<int,3>> on; const double z=std::min(e.z,H)-.5*c; for (double y=-e.r;y<=e.r;y+=.7*c) for (double x=-e.r;x<=e.r;x+=.7*c) if (x*x+y*y<=e.r*e.r+.5*c*c) on.push_back(pass(e.x+x,e.y+y,z,.15)); for (double t=0;t<=1;t+=.4*c/std::max(e.hang,c)) for (int k=0;k<2;++k) { const auto a=pass(e.x-e.ux*e.hang*1.1*t,e.y-e.uy*e.hang*1.1*t,z-(k ? e.hang*1.1*t : 0),.05); static_cast<void>(a); } for (double t=0;t<=1.2*c && !(e.hang>0);t+=.5*c) pass(e.x,e.y,z-t,.15); if (on.empty()) on.push_back(pass(e.x,e.y,z,.15)); for (const auto& a:on) down_.push_back({a,e.newton/double(on.size())}); }
        for (int y=0;y<=n;++y) for (int x=0;x<=n;++x) q.held[q.node(x,y,0)]=1; q.ready(); auto F=q.field(); u=q.field(); for (const auto& e:down_) for (int j=0;j<8;++j) F[q.node(e.at[0]+(j&1),e.at[1]+(j>>1&1),e.at[2]+(j>>2))+2*q.nodes]-=float(e.newton/8);
        for (int z=0;z<up;++z) for (int y=0;y<n;++y) for (int x=0;x<n;++x) { const std::size_t i=q.cell(x,y,z); const int t=tier[i]; if (t<0 || q.stiff[i]<=0) continue; ++a.cells; const auto& T=o.tiers[std::size_t(t)]; int with=p.stems; if (p.drop>0) { with=0; for (int m=0;m<p.stems;++m) with+=tiersOf(p,m)>t; } const double per=double(with)/count[std::size_t(t)], down=T.kg*s.G*per+(p.stacked ? 1.12*q.stiff[i]/E*c*c*m.dense*s.G : 0), side=(T.push+s.quake*T.kg*s.G)*per; for (int j=0;j<8;++j) { const std::size_t at=q.node(x+(j&1),y+(j>>1&1),z+(j>>2)); F[at+2*q.nodes]-=float(down/8); F[at]+=float(side/8); } }
        most_=kTurns*std::clamp(60000/std::max(a.cells,1),1,8); q.begin(F,u,.002);
    }
    bool go(int turns) { for (;turns>0 && q.turned()<most_ && !q.over();--turns) if (!q.turn(u)) return true; return q.turned()>=most_ || q.over(); }
    Asked said() {
        const int n=q.ny, up=q.nz; a.turns=q.turned(); a.solved=a.turns<most_; /* a net of thin poles with houses on it hardly passes a push on from cell to cell: few cells, but many turns */ double most=0; for (int y=0;y<=n;++y) for (int x=0;x<=n;++x) for (int z=up-2;z<=up;++z) most=std::max(most,double(u[q.node(x,y,z)])); a.sway=most/H; std::vector<double> press, pull;
        q.strains(u,u,[&](std::size_t at, const elastic::Strains& g, const elastic::Strains&) { elastic::Four t[6]; g.stress(0,elastic::four(0),t); for (int j=0;j<4;++j) if (at+std::size_t(j)<real.size() && real[at+std::size_t(j)] && q.stiff[at+std::size_t(j)]>0) { const double v=double(t[2][j])*E; press.push_back(-v); pull.push_back(v); } });
        const auto top=[](std::vector<double>& v) { if (v.empty()) return 0.; const std::size_t i=std::size_t(double(v.size()-1)*.995); std::nth_element(v.begin(),v.begin()+std::ptrdiff_t(i),v.end()); return std::max(0.,v[i]); }; a.press=top(press); a.pull=top(pull); return a;
    }
private:
    Asked a; elastic::Solid q; elastic::Field u; std::vector<std::uint8_t> real; double E=0, H=0; int most_=0;
};
inline Asked ask(const Site& s, const Plan& p, const Sum& o, const Body& b) { Question q(s,p,o,b); while (!q.go(1000)) {} return q.said(); }
/// Whether it stands: it sways less than a seventy-fifth in the storm and nothing in it is pressed or pulled a tenth beyond what it may bear. weak, soft: what it bears of its load, and holds of its sway.
struct Verdict { bool stands=false, asked=false; double weak=0, soft=0; };
inline Verdict verdict(const Asked& a) { Verdict v; if (a.cells<=50) return v; v.asked=true; v.weak=std::min(1.1*a.bearPress/std::max(a.press,1.),1.1*a.bearPull/std::max(a.pull,1.)); v.soft=1/75./std::max(a.sway,1e-9); v.stands=v.weak>=1 && v.soft>1 && a.solved; return v; }
/// They build again and count on less: every stuff is taken for as much weaker and softer as the body said it was overcharged (it is the shape that was misjudged, so another stuff would be too).
inline void doubt(Site& s, const Verdict& v) { for (auto& m:s.have) { m.press*=std::clamp(v.weak,.3,1.); m.pull*=std::clamp(v.weak,.3,1.); m.stiff*=std::clamp(v.soft,.3,1.); } }
/// One search by itself, in steps, for who has one core and wants to be able to stop: it looks, asks, and looks again with what it was told, four times at most. What was left hanging by a corner is nothing against its stuffs: then only luck is another.
class Sought {
public:
    Kept kept; Asked asked; bool stands=false;
    Sought(Site s, std::uint64_t seed_, int trials_) : site(std::move(s)), less(site), seed(seed_), trials(trials_) {}
    /// turns: of the elastic body, some hundredths of a millisecond to a millisecond each; a search goes in steps of a tenth of a second too.
    bool step(int turns=1000) {
        if (over) return true; if (!q) { if (!look) look=std::make_unique<Look>(less,seed+std::uint64_t(round)*7919,trials); if (!look->step()) return false; kept=std::move(look->k); look.reset(); if (!kept.any) return over=true; q=std::make_unique<Question>(site,kept.plan,kept.sum,Body(site,kept.plan,kept.sum)); return false; }
        if (!q->go(turns)) return false; asked=q->said(); q.reset(); const auto v=verdict(asked); stands=v.stands; if (stands || !v.asked || ++round>=4) return over=true; if (asked.solved) doubt(less,v); return false;
    }
    /// The site as they count on it since the body said what it bears: for whoever builds the like of it again.
    const Site& known() const { return less; }
private:
    Site site, less; std::uint64_t seed; int trials, round=0; bool over=false; std::unique_ptr<Question> q; std::unique_ptr<Look> look;
};
} // namespace aiverse::genesis::later
