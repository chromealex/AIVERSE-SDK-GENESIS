#pragma once
// GENESIS, where all ways of building meet. Rooms out of squares, hollows of any outline, lumps of matter, shells in one piece, what is grown, blown or gathered: each searches
// as it likes and believes of itself what it likes. Here they bring what they found as matter (Mass.h) and nothing else; one and the same reckoning (Cells.h) weighs it all, by
// what lies where. So no way of building is preferred to another, and a new one needs nothing but a function that gives houses.
//
//   std::vector<ways::Built> mine(const cells::Site& site, std::uint64_t seed);      // some houses that differ, not only the best
//   const auto all=ways::weigh(site,built);            // the best first; all[i].stands, .worth, .verdict
//   ways::weigh(site,built,taste,keen)                 // taste(mass) -1..1: how a people likes the look of it; keen: how much of its worth a house may gain or lose by that
//
// What a Mass has to say: matter with its fill; free cells under the ground marked as Air (what is not marked there is ground nobody has touched); Air::Way, Light and Smoke
// where one comes in, where light does and where smoke goes out. Such gaps are left free: what is hung or set in them is decided here, for all alike. z=0 is the ground.
#include "Rooms.h"
#include <atomic>
#include <functional>
#include <map>
#include <string>
#include <thread>

namespace aiverse::genesis::ways {
using cells::Block; using cells::Site; using cells::Stuff; using cells::Verdict; using fabric::Kind; using ::genesis::world::mass::Air; using ::genesis::world::mass::Mass;

/// A house somebody found. way: who found it, for a table and for nothing else; more: stuffs that Site::have does not know, as they lie in a plain cell.
struct Built { std::string way; Mass mass; std::vector<Stuff> more; };
struct Weighed { Built built; Site site; Block block; Verdict verdict; double liked=0, worth=0; bool stands=false; int hung=0, mended=0, footed=0; double floorM2=0, lived=0; int chambers=0; std::vector<std::array<std::uint16_t,2>> lies; std::vector<std::array<float,2>> full; std::vector<int> base; };      // hung: gaps with something in them; mended: cells laid thicker than they were found; footed: of them, cells of ground dug out for a footing; floorM2: under a cover and high enough; lived: hours a year that this floor adds or takes, see lives(); chambers: hollows one may lie in with walls about them; lies, full: the two kinds there is most of in a cell, and how much; base: which stuff each kind is
using Way=std::function<std::vector<Built>(const Site&, std::uint64_t)>;
using Taste=std::function<double(const Mass&)>;

namespace detail {
/// So many pieces of work, side by side if there are hands for it; each knows its own number, so what comes of it does not depend on who did it.
template<class Do> inline void share(int n, int hands, const Do& does) { std::atomic<int> next{0}; const auto work=[&] { for (int i;(i=next++)<n;) does(i); }; std::vector<std::thread> all; for (int i=1;i<std::min(hands,n);++i) all.emplace_back(work); work(); for (auto& t:all) t.join(); }
inline constexpr std::array<double,9> kFull{.03,.055,.09,.15,.25,.4,.6,.8,1};
/// So thin that no picture of it tells how thin.
inline bool sheet(const Stuff& m, double c) { return m.tight && m.thick<c*.1 && (m.clear || m.kind==Kind::Hide || m.kind==Kind::Felt || m.kind==Kind::Film || m.kind==Kind::Glass || m.kind==Kind::Thread); }
/// The same stuff in a cell of c metres where it takes `full` of it; at: what the cells were for which it was made.
inline Stuff as(Stuff m, double full, double at, double c) {
    const double was=m.thick, thick=sheet(m,at) && full*c<8*m.thick+.02 ? std::min(m.thick,c) : full*c, fill=thick/c*(m.tight ? 1 : .25), k=fill/std::max(m.fill,1e-6); const auto buckles=[&](double f) { return f<.6 && m.tight ? .5 : 1.; };
    const double bears=k*buckles(fill)/buckles(m.fill); m.sets*=c/at; if (m.ahead>0) m.ahead*=thick/std::max(was,1e-4); m.thick=thick; m.fill=fill; m.dense*=k; m.press*=bears; m.pull*=bears; m.stiff*=k; m.cracks*=k; return m;
}
/// Two in one cell, as a cover on its beams: both bear, both cost, warmth goes through one and then the other.
inline Stuff both(const Stuff& a, const Stuff& b) { Stuff m=a.tight || !b.tight ? a : b; const double kg=a.dense+b.dense; m.hours=(a.hours*a.dense+b.hours*b.dense)/kg; m.lasts=1/((a.hours*a.dense/std::max(a.lasts,.1)+b.hours*b.dense/std::max(b.lasts,.1))/std::max(m.hours*kg,1e-9)); m.dense=kg; m.press=a.press+b.press; m.pull=a.pull+b.pull; m.stiff=a.stiff+b.stiff; m.thick=a.thick+b.thick; m.leads=m.thick/(a.thick/a.leads+b.thick/b.leads); m.fill=std::min(1.,a.fill+b.fill); m.leaks=std::min(a.leaks,b.leaks); m.airs=std::min(a.airs,b.airs); m.enters=std::min(a.enters,b.enters); m.shows=a.shows*b.shows; m.clear=a.clear && b.clear; m.brittle=a.brittle && b.brittle; m.ahead=std::max(a.ahead,b.ahead); m.sets=std::max(a.sets,b.sets); return m; }
/// The number of what lies in a cell among the stuffs of the site; made when it is first asked for.
struct Shelf { Weighed& w; double at; std::map<std::array<int,4>,int> had; int grade(double full) const { int g=0; while (g+1<int(kFull.size()) && std::fabs(std::log(kFull[std::size_t(g+1)]/full))<std::fabs(std::log(kFull[std::size_t(g)]/full))) ++g; return g; }
    int of(int a, double fa, int b, double fb) { auto& have=w.site.have; const auto base=[&](int kind) { auto& k=w.base[std::size_t(kind)]; if (!k) { Stuff m; m.kind=Kind(kind-1); const auto& q=fabric::kPhysics[std::size_t(kind-1)]; m.thick=at; m.dense=q.dense; m.press=q.press*1e6; m.pull=q.pull*1e6; m.stiff=std::clamp(q.stiff,.05,10.); m.leads=q.leads; m.hours=q.hours; m.lasts=20; m.clear=q.clear; m.shows=q.clear ? .8 : 0; have.push_back(m); k=int(have.size()); } return k; };
        const int ka=base(a), kb=b && fb>.02 ? base(b) : 0; const std::array<int,4> key{ka,grade(std::clamp(fa,.02,1.)),kb,kb ? grade(fb) : 0}; auto& k=had[key]; if (!k) { if (have.size()>=250) return ka; auto m=as(have[std::size_t(ka-1)],kFull[std::size_t(key[1])],at,w.block.c); if (kb) m=key[1]==0 && fa<.02 ? as(have[std::size_t(kb-1)],kFull[std::size_t(key[3])],at,w.block.c) : both(m,as(have[std::size_t(kb-1)],kFull[std::size_t(key[3])],at,w.block.c)); m.from=0; m.in=0; have.push_back(m); k=int(have.size()); } return k; } };
}

/// Matter in the cells that are reckoned with. fine: how many of them go along a plain one, 0: as many as time allows. hang: what may be shut is shut.
inline Weighed read(const Site& from, const Built& built, bool hang, int fine=0) {
    using namespace detail; Weighed o; o.built=built; o.site=from; auto& have=o.site.have; have.resize(std::size_t(cells::plain(have))); const int known=int(have.size()); for (const auto& m:built.more) have.push_back(m); const int plain=int(have.size()); const auto& M=built.mass; const double at=from.body.heightM/4.5;
    if (!M.good()) return o; const double wide=M.nx*M.cell, deep=M.ny*M.cell, low=std::max(0.,-M.z0), high=std::max(M.cell,M.z0+M.nz*M.cell);
    if (!fine) { fine=2; const double c=at/2; if ((wide/c+8)*(deep/c+8)*((high+low)/c+8)>220000) fine=1; }
    auto& b=o.block; const double c=at/fine; b.c=c; b.fine=fine; const int rim=2*fine+1; b.nx=int(std::ceil(wide/c))+2*rim; b.ny=int(std::ceil(deep/c))+2*rim; b.ground=std::max(int(std::ceil(low/c))+1,3*fine); b.nz=b.ground+int(std::ceil(high/c))+rim; b.soil=std::min(b.ground,int(from.place.soilM/c+.5)); b.s.assign(std::size_t(b.size()),0);
    // Which stuff a kind of matter is: the tight one that takes most of a cell, if there are several.
    std::array<int,256> of{}; for (int i=0;i<plain;++i) { const auto& m=have[std::size_t(i)]; if (m.own) continue; auto& k=of[std::size_t(int(m.kind)+1)]; const auto better=[&](const Stuff& a, const Stuff& d) { return a.tight!=d.tight ? a.tight : a.leaks!=d.leaks ? a.leaks<d.leaks : a.hours*a.dense<d.hours*d.dense; }; if (!k || i>=known || better(m,have[std::size_t(k-1)])) k=i+1; }
    o.base.assign(of.begin(),of.end()); Shelf shelf{o,at,{}};
    const double X0=M.x0+wide/2-b.nx*c/2, Y0=M.y0+deep/2-b.ny*c/2; const int q=std::clamp(int(c/M.cell+.7),1,4); o.lies.assign(std::size_t(b.size()),{}); o.full.assign(std::size_t(b.size()),{}); std::vector<std::uint8_t> kind(std::size_t(b.size()),0), mark(std::size_t(b.size()),0); std::vector<float> full(std::size_t(b.size()),0.f);
    for (int z=0;z<b.nz;++z) for (int y=0;y<b.ny;++y) for (int x=0;x<b.nx;++x) { const auto I=std::size_t(b.at(x,y,z)); std::array<float,8> much{}; std::array<int,8> who{}; int kinds=0; std::array<int,6> air{}; double all=0; for (int i=0;i<q*q*q;++i) { const double px=X0+(x+(i%q+.5)/q)*c, py=Y0+(y+(i/q%q+.5)/q)*c, pz=(z-b.ground+(i/(q*q)+.5)/q)*c; const auto e=M.get(int(std::floor((px-M.x0)/M.cell)),int(std::floor((py-M.y0)/M.cell)),int(std::floor((pz-M.z0)/M.cell)));
            if (e.stuff==::genesis::world::mass::kNothing || e.stuff==::genesis::world::mass::kWater) { ++air[std::min<std::size_t>(e.fill,5)]; continue; } int k=0; while (k<kinds && who[std::size_t(k)]!=e.stuff) ++k; if (k==kinds) { if (kinds==8) continue; who[std::size_t(kinds++)]=e.stuff; } much[std::size_t(k)]+=e.fill/255.f; all+=e.fill/255.; }
        const int n=q*q*q; if (kinds) { int best=0; for (int k=1;k<kinds;++k) if (much[std::size_t(k)]>much[std::size_t(best)]) best=k; int next=-1; for (int k=0;k<kinds;++k) if (k!=best && (next<0 || much[std::size_t(k)]>much[std::size_t(next)])) next=k; kind[I]=std::uint8_t(who[std::size_t(best)]); full[I]=float(all/n); o.lies[I]={std::uint16_t(who[std::size_t(best)]),std::uint16_t(next<0 ? 0 : who[std::size_t(next)])}; o.full[I]={much[std::size_t(best)]/n,next<0 ? 0 : much[std::size_t(next)]/n}; } int a=0; for (int k=1;k<6;++k) if (air[std::size_t(k)]>air[std::size_t(a)] || (!a && air[std::size_t(k)]*2>n-int(all+.5))) a=k; mark[I]=std::uint8_t(a && all<.5*n ? a : 0); }
    const int sheet_=b.nx*b.ny; const std::array<int,6> side{1,-1,b.nx,-b.nx,sheet_,-sheet_}; for (int i=0;i<b.size();++i) { const auto I=std::size_t(i); const int z=i/sheet_, x=i%b.nx, y=i/b.nx%b.ny; const bool rimmed=!x || !y || !z || x==b.nx-1 || y==b.ny-1 || z==b.nz-1;
        if (z<b.ground && (!kind[I] || kind[I]==int(Kind::Cob)+1) && !(mark[I] && !kind[I])) { b.s[I]=std::uint8_t(b.born(z)); continue; } if (!kind[I]) continue;
        // The blurred rim of something thick is none of it; a film stays, however thin.
        const bool thin=of[kind[I]] && sheet(have[std::size_t(of[kind[I]]-1)],at); if (!thin && full[I]<.3 && !rimmed) { bool by=false; for (int d:side) by=by || (kind[std::size_t(i+d)] && full[std::size_t(i+d)]>=.5f); if (by) continue; } if (!thin && full[I]<.02) continue; b.s[I]=std::uint8_t(shelf.of(o.lies[I][0],o.full[I][0],o.lies[I][1],o.full[I][1])); }
    // A slope in cells is a stair, and where its steps meet only at an edge nothing would hold them: the lower one goes on under the upper.
    for (int z=std::max(1,b.ground);z<b.nz-1;++z) for (int y=1;y<b.ny-1;++y) for (int x=1;x<b.nx-1;++x) { const int i=b.at(x,y,z); if (!o.lies[std::size_t(i)][0] || !b.s[std::size_t(i)]) continue; const auto join=[&](int d, int e) { const int j=i+d+e; if (!b.s[std::size_t(j)] || b.s[std::size_t(i+d)] || b.s[std::size_t(i+e)] || mark[std::size_t(i+e)]==int(Air::Way)) return; const auto I=std::size_t(i), J=std::size_t(i+e); o.lies[J]=o.lies[I]; o.full[J]={o.full[I][0]*.5f,o.full[I][1]*.5f}; b.s[J]=std::uint8_t(shelf.of(o.lies[J][0],o.full[J][0],o.lies[J][1],o.full[J][1])); };
        for (int k=0;k<4;++k) { join(sheet_,side[std::size_t(k)]); if (z>b.ground) join(-sheet_,side[std::size_t(k)]); } join(side[0],side[2]); join(side[0],side[3]); }
    // What hangs on nothing is a crumb of the picture and no part of the house.
    { std::vector<std::uint8_t> held(std::size_t(b.size()),0); std::vector<int> row; for (int i=0;i<sheet_;++i) if (b.s[std::size_t(i)]) { held[std::size_t(i)]=1; row.push_back(i); } for (std::size_t q_=0;q_<row.size();++q_) for (int d:side) { const int j=row[q_]+d; if (j>=0 && j<b.size() && b.s[std::size_t(j)] && !held[std::size_t(j)]) { held[std::size_t(j)]=1; row.push_back(j); } } for (int i=0;i<b.size();++i) if (!held[std::size_t(i)]) b.s[std::size_t(i)]=0; }
    if (!hang) return o;
    // In a gap to the open: what is clear where light comes in, else the lightest that hands put aside.
    int leaf=0, clear=0; double least=1e18, best=1e18; for (int i=0;i<plain;++i) { const auto& m=have[std::size_t(i)]; if (m.own || !m.tight || m.thick>at*.5) continue; const double v=m.dense*m.hours/std::max(m.lasts,1.)+.05*m.leads/m.thick; if (m.clear) { if (v<best) { best=v; clear=i+1; } } else if (!m.brittle && v<least) { least=v; leaf=i+1; } }
    if (leaf && have.size()<250) { auto m=as(have[std::size_t(leaf-1)],.03,at,c); m.from=leaf; m.moves=true; m.gap=c; m.leaks=std::min(1.,m.leaks+.02/c); m.airs=1; m.shows=1; m.enters=have[std::size_t(leaf-1)].leaks; m.hours*=1.5; have.push_back(m); leaf=int(have.size()); } else leaf=0; if (clear && have.size()<250) { have.push_back(as(have[std::size_t(clear-1)],.03,at,c)); clear=int(have.size()); } else clear=0;
    for (int i=0;i<b.size();++i) { const auto I=std::size_t(i); const int a=mark[I], x=i%b.nx, y=i/b.nx%b.ny, z=i/sheet_; if (b.s[I] || (a!=int(Air::Way) && a!=int(Air::Light)) || !x || !y || !z || x==b.nx-1 || y==b.ny-1 || z==b.nz-1) continue; bool out=false; for (int d:side) out=out || (!b.s[std::size_t(i+d)] && !mark[std::size_t(i+d)] && !kind[std::size_t(i+d)]); if (!out) continue; const int k=a==int(Air::Light) && clear ? clear : leaf; if (k) { b.s[I]=std::uint8_t(k); ++o.hung; } }
    return o;
}

/// Whoever sees a crack lays it thicker there, and pays for it: cell by cell till it stands, or till nothing more goes in. false: it falls.
inline bool mend(Weighed& w, cells::Fields& f, int rounds=40) {
    detail::Shelf shelf{w,w.site.body.heightM/4.5,{}}; auto& b=w.block; double worst=0; int hard=0; double strong=0; { double most=0; const auto& have=w.site.have; for (int i=0;i<int(have.size());++i) { const auto& m=have[std::size_t(i)]; const auto k=std::size_t(int(m.kind)+1); if (m.own || m.from || !m.tight || m.brittle || w.base[k]!=i+1 || detail::sheet(m,shelf.at)) continue; const double v=std::min(m.press,8*m.pull)*shelf.at/std::max(m.thick,.01); if (v>most) { most=v; hard=int(k); strong=m.pull; } } }  for (int k=0;k<=rounds;++k) { if (cells::detail::stands(w.site,b,f,k ? 200 : 400,worst)<=0) return true; if (k==rounds || w.site.have.size()>=249) break; bool any=false; for (int i=0;i<b.size();++i) { const auto I=std::size_t(i); if (!b.s[I] || f.load[I]<=.97f) continue;
            if (!w.lies[I][0]) { // The ground gives way under a wall or beside it: it is dug out there, and the wall goes on down, or a foot of it goes out. What is a film, or no more than wicker, is no footing.
                const int sheet=b.nx*b.ny, x=i%b.nx, y=i/b.nx%b.ny, z=i/sheet; if (f.load[I]<=1 || !w.site.have[std::size_t(b.s[I]-1)].own || x<1 || y<1 || z<1 || x>b.nx-2 || y>b.ny-2 || z>b.nz-2) continue; int foot=0; bool by=false; for (int d:{sheet,1,-1,b.nx,-b.nx,-sheet}) { const int k=w.lies[std::size_t(i+d)][0]; if (!k || !b.s[std::size_t(i+d)] || (d==-sheet && foot)) continue; by=true; const auto& m=w.site.have[std::size_t(w.base[std::size_t(k)]-1)]; if (!foot && m.tight && !m.clear && !detail::sheet(m,shelf.at)) foot=k; } if (!by) continue; if (!foot) foot=hard; if (!foot) continue;
                w.lies[I]={std::uint16_t(foot),0}; w.full[I]={1,0}; b.s[I]=std::uint8_t(shelf.of(foot,1,0,0)); any=true; ++w.mended; ++w.footed; continue; }
            auto& q=w.full[I]; // A little of the strongest they have, laid into what is weak, as a pole in clay, does more than much of the same.
            if (hard && w.lies[I][0]!=hard && w.site.have[std::size_t(w.base[w.lies[I][0]]-1)].pull*4<strong && q[1]<.9f) { if (w.lies[I][1]!=hard) { w.lies[I][1]=std::uint16_t(hard); q[1]=0; } const float more=std::max(.03f,std::clamp(.6f*(f.load[I]-.8f),.12f,1.f)*q[1]); q[1]=std::min(1.f,q[1]+more); q[0]=std::min(q[0],1-q[1]); b.s[I]=std::uint8_t(shelf.of(w.lies[I][0],q[0],hard,q[1])); any=true; ++w.mended; continue; }
            const float room=1-q[0]-q[1]; if (room<=.01f) { // full: what more there must be goes beside it, where it is free, and first under it
                const int sheet=b.nx*b.ny, x=i%b.nx, y=i/b.nx%b.ny, z=i/sheet; if (f.load[I]<1 || x<1 || y<1 || z<=b.ground || x>b.nx-2 || y>b.ny-2 || z>b.nz-2) continue; for (int d:{-sheet,1,-1,b.nx,-b.nx,sheet}) { const auto J=std::size_t(i+d); if (b.s[J] || (d==-sheet && z<=b.ground+1)) continue; w.lies[J]=w.lies[I]; w.full[J]={q[0]*.4f,q[1]*.4f}; b.s[J]=std::uint8_t(shelf.of(w.lies[J][0],w.full[J][0],w.lies[J][1],w.full[J][1])); any=true; ++w.mended; break; } continue; } const float more=std::min(room,std::max(.03f,std::clamp(.6f*(f.load[I]-.8f),.12f,1.f)*(q[0]+q[1]))); q[std::size_t(w.lies[I][1] && w.site.have[std::size_t(w.base[w.lies[I][1]]-1)].pull>w.site.have[std::size_t(w.base[w.lies[I][0]]-1)].pull)]+=more; b.s[I]=std::uint8_t(shelf.of(w.lies[I][0],q[0],w.lies[I][1],q[1])); any=true; ++w.mended; } if (!any) break; } return false;
}
/// What Cells.h leaves out, because it looks for one room: that every doing wants floor of its own, and who sleeps wants to be out of sight. Hours a year, to be added to what judge() says.
/// The doings, their floor and their worth are those of Rooms.h; what is worth most for its floor gets it first. By day the beds are floor like any other.
inline double lives(Weighed& w, const cells::Fields& f) {
    const auto& b=w.block; const auto& s=w.site; const auto& v=w.verdict; const int sheet=b.nx*b.ny; w.floorM2=0; w.chambers=0; if (f.floor.size()<std::size_t(b.size()) || v.sleepers<=0) return 0; const double c2=b.c*b.c, body=s.body.wideM;
    std::vector<std::uint8_t> in(std::size_t(b.size()),0); for (int i=sheet;i<b.size();++i) if (f.floor[std::size_t(i)] && f.open[std::size_t(i)]<.6 && !b.s[std::size_t(i)]) { in[std::size_t(i)]=1; w.floorM2+=c2; }
    // A way through is where the free width on one side is less than two bodies; what lies beyond it is another hollow.
    const int most=std::max(1,int(2*body/b.c)); const auto run=[&](int i, int d, int at, int end) { int n=1; for (int k=1;k<=most && at-k>=0 && in[std::size_t(i-k*d)];++k) ++n; for (int k=1;k<=most && at+k<end && in[std::size_t(i+k*d)];++k) ++n; return n; };
    std::vector<std::uint8_t> open(in.size(),0); for (int i=sheet;i<b.size();++i) if (in[std::size_t(i)]) open[std::size_t(i)]=run(i,1,i%b.nx,b.nx)>most && run(i,b.nx,i/b.nx%b.ny,b.ny)>most; std::vector<int> row; for (int i=sheet;i<b.size();++i) if (open[std::size_t(i)]) { open[std::size_t(i)]=0; row.assign(1,i); for (std::size_t q=0;q<row.size();++q) for (int d:{1,-1,b.nx,-b.nx,sheet,-sheet}) { const int j=row[q]+d; if (j>=0 && j<b.size() && open[std::size_t(j)]) { open[std::size_t(j)]=0; row.push_back(j); } } if (double(row.size())*c2>=s.body.lie()) ++w.chambers; }
    const auto home=rooms::site(s,std::max(1,int(v.sleepers+.5))); auto parts=home.parts; std::erase_if(parts,[](const rooms::Part& p) { return p.does==rooms::Does::Sleep; }); std::sort(parts.begin(),parts.end(),[](const auto& a, const auto& d) { return a.worth*d.wantM2>d.worth*a.wantM2; });
    double left=w.floorM2*.87, more=0; std::array<double,std::size_t(rooms::kDoes)> got{}, all{}; for (const auto& p:parts) { const double some=std::min(1.,left/std::max(p.wantM2,.01)); left=std::max(0.,left-p.wantM2); got[std::size_t(p.does)]+=some*p.worth; all[std::size_t(p.does)]+=p.worth; }      // .87: walls apart, a seventh of a floor is lost to ways, as in asks()
    const auto share=[&](std::initializer_list<rooms::Does> d) { double g=0, a=0; for (auto q:d) { g+=got[std::size_t(q)]; a+=all[std::size_t(q)]; } return a>0 ? g/a : 1; }; using rooms::Does;
    more-=(1-share({Does::Rest}))*std::max(0.,v.need[int(cells::Need::Ease)]); more-=(1-share({Does::Make,Does::Fine}))*std::max(0.,v.need[int(cells::Need::Light)]); for (auto d:{Does::Cook,Does::Keep,Does::Wash}) more+=got[std::size_t(d)];
    const double pairs=std::max(1.,v.sleepers/2); more+=.03*shelter::kHours*s.time.hand*v.sleepers*std::min(1.,w.chambers/pairs)*(pairs>1);      // the same thirtieth of a year as among strangers, Need::Seen
    return w.lived=more/(1+std::max(0.,v.waits)/std::max(s.time.patience,1.));
}
/// One house, weighed: its gaps free or shut, whichever is better.
inline Weighed weigh(const Site& from, const Built& built, int fine=0) {
    Weighed best; for (bool hang:{false,true}) { auto w=read(from,built,hang,fine); if (w.block.s.empty()) return w; if (hang && !w.hung) break; cells::Fields f; mend(w,f); w.verdict=cells::judge(w.site,w.block,f,400); w.stands=w.verdict.over<=0 && w.verdict.loose<=0; w.worth=w.verdict.net+lives(w,f); if (best.block.s.empty() || (w.stands && !best.stands) || (w.stands==best.stands && w.worth>best.worth)) best=std::move(w); } return best;
}
/// All of them, the best first; what does not stand comes last. A taste moves the worth of a house by no more than `keen` of it.
inline std::vector<Weighed> weigh(const Site& from, const std::vector<Built>& all, const Taste& taste={}, double keen=0, int fine=0, int hands=1) {
    std::vector<Weighed> o, each(all.size()); detail::share(int(all.size()),hands,[&](int i) { each[std::size_t(i)]=weigh(from,all[std::size_t(i)],fine); }); for (std::size_t i=0;i<all.size();++i) { const auto& b=all[i]; auto w=std::move(each[i]); if (w.block.s.empty()) continue; if (taste) { w.liked=std::clamp(taste(b.mass),-1.,1.); w.worth+=std::fabs(w.worth)*keen*w.liked; } o.push_back(std::move(w)); }
    std::stable_sort(o.begin(),o.end(),[](const Weighed& a, const Weighed& b) { return a.stands!=b.stands ? a.stands : a.worth>b.worth; }); return o;
}
/// What every way finds there. Each has luck of its own.
inline std::vector<Built> gather(const Site& site, std::uint64_t seed, const std::vector<Way>& all, int hands=1) { std::vector<Built> o; std::vector<std::vector<Built>> each(all.size()); detail::share(int(all.size()),hands,[&](int i) { each[std::size_t(i)]=all[std::size_t(i)](site,seed*0x9e3779b97f4a7c15ull+std::uint64_t(i)+1); }); for (auto& e:each) for (auto& b:e) o.push_back(std::move(b)); return o; }
} // namespace aiverse::genesis::ways
