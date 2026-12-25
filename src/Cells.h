#pragma once
// GENESIS, building without buildings: a people has stuffs and hands, and puts matter where life gets easier for it. Nothing here knows a wall, a vault, a post,
// a door or a window. There is a block of ground with the air over it, cut into cells; in a cell is air or one of the stuffs of the place. Every trial takes some
// matter away or puts some down. Physics says whether it stands and what it is like in there; the trial stays if a year of life costs less labour with it.
//
//   const auto have=cells::stuffs(place,hands);              // what can be put down, and how it is worked
//   Site site{place,body,time,have};                          // shelter::place, body and time: weather, bodies, what an hour is worth
//   const auto m=cells::live(site,cells::ground(site),seed);  // the search; minutes on a computer, so it is done ahead and kept (Plan)
//   const auto v=cells::judge(site,m.block);                  // who can lie there, how warm, light, dry and safe; what it cost
//
// What is counted, cell by cell:
//   stands   weight, storm and shaking on an elastic body of the cells (eight-node bricks, conjugate gradients); each stuff has its own pull and pressure
//   way in   a body of their size must get in from outside; whoever cannot be reached does not count
//   heat     the mean of the seasons, the swing of the day and the warmth of the sleepers go through stuff, ground and air; warm air under a hollow stays there
//   light    what comes from the sky along straight lines, through openings and clear stuffs, against what their eyes need to work
//   rain, wind, sun, beasts, rays: along straight lines too. smoke: rises, and stays in every hollow it would have to go down to leave
// Labour: winning, carrying, lifting and laying each cell; digging it out; what has nothing under it must be held up until it is done.
//
// Rough: cells a fifth of a body across; no cracks, no creep, no joints between stuffs; what weather and beasts cost in hours are the estimates of Shelter.h.
// The same numbers give the same thing on every machine that rounds alike. No engine, no files.
#include "Dig.h"
#include "Fabric.h"
#include "Mass.h"
#include "Shelter.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace aiverse::genesis::cells {
using fabric::Kind; using shelter::Body; using shelter::Time; using shelter::kPi;

// ---- What there is ------------------------------------------------------------------------------------------------------------------------------------

/// A stuff as it lies in a cell. fill: share of the cell that is matter; tight: closed to air, rain and sight, or open like a bundle of sticks tied here and there.
struct Stuff { Kind kind=Kind::Cob; double fill=1; bool tight=true; double dense=0, press=0, pull=0, stiff=0, leads=0, hours=0, lasts=10; bool clear=false, own=false; double thick=0, leaks=0; };      // dense: kg in a m3 of cell; press, pull: Pa, stiff: GPa, all of the cell; hours: a kg; own: the ground itself; thick: m of matter across the cell; leaks: share of wind and rain it lets by
/// What hands know, and nothing about ages: 0 is what every people can that grips a thing.
struct Hands { double heat=0, spin=0, living=0, fine=0; bool fire=false, trees=false, plants=false, ice=false, stone=true; double hotK=-1, sheetM=-1, hotHours=-1; bool wool=false; };      // hotK: the heat their ovens hold; sheetM: the widest clear sheet they can make. hotHours: work for a megajoule of it; -1: nobody has said, 0: they have none; wool: beasts that give it

/// The ways a stuff can be put down with those hands, in cells of c metres. First the ground as it lies: soil, then rock.
/// fuel: hours for a megajoule, for what comes out of a fire.
inline std::vector<Stuff> stuffs(const Hands& h, double c, double fuel=.1, dig::Kind soil=dig::Kind::Loam) {
    std::vector<Stuff> o; const auto add=[&](Kind k, double thick, bool tight, double lasts, double work=1) { const auto& p=fabric::kPhysics[std::size_t(k)]; Stuff s; s.kind=k; s.thick=std::min(thick,c); s.tight=tight; s.fill=tight ? s.thick/c : .25*s.thick/c; const double thin=s.fill<.6 ? .5 : 1;       // a thin skin buckles where a block does not
        s.dense=p.dense*s.fill; s.press=p.press*1e6*s.fill*thin; s.pull=p.pull*1e6*s.fill*thin; s.stiff=std::clamp(p.stiff,.05,10.)*std::max(s.fill,.02); s.leads=p.leads; s.hours=p.hours*work; s.lasts=lasts; s.clear=p.clear; o.push_back(s); };
    add(Kind::Cob,c,true,1e4); o.back().own=true; { const auto e=dig::soil(soil); auto& m=o.back(); m.dense=e.density; m.leads=e.holds; m.pull=.5*e.cohesion; m.press=2*e.cohesion*(e.friction+std::sqrt(1+e.friction*e.friction)); m.stiff=.1; }        // Dig.h: as it holds when nobody has kneaded it
     add(Kind::Hewn,c,true,1e4); o.back().own=true; add(Kind::Cob,c,true,60); if (h.stone) { add(Kind::Rubble,c,true,300); o.back().pull*=.1; }
    if (h.plants) { add(Kind::Turf,c,true,20); add(Kind::Thatch,c,true,12); o.back().pull*=.04; /* stalks are strong, a heap of them is not: it lies on something */ add(Kind::Woven,.03,true,10); o.back().leaks=.3; add(Kind::Woven,.05,true,15); { auto& m=o.back(); m.dense+=1600*.03/c; m.hours=(m.hours*(m.dense-1600*.03/c)+.006*1600*.03/c)/m.dense; }      /* bare, and smeared with clay */ add(Kind::Woven,c,false,12); add(Kind::Woven,.06,false,12); } add(Kind::Hide,.004,true,6); if (h.wool) add(Kind::Felt,.02,true,8); if (h.trees) { add(Kind::Timber,.08,true,40); add(Kind::Timber,c,false,40); }
    if (h.ice) { add(Kind::Ice,c,true,1); add(Kind::Ice,c,true,.5); auto& m=o.back(); m.dense=330; m.press=5e4; m.pull=2e4; m.stiff=.05; m.leads=.25; m.hours=.002; }      // the second is snow cut in blocks
    // What a fire makes needs that fire: clay hardens at 1000 K, glass runs at 1450, cement at 1700. Where nobody has said how hot their ovens are, what they know stands for it.
    const auto hot=[&](double K, double level) { return h.hotK>=0 ? h.hotK>=K : h.heat>=level; };
    if ((h.fire || h.hotK>0) && hot(1000,1)) add(Kind::Fired,c,true,200); if (hot(1450,4) && h.sheetM!=0) add(Kind::Glass,.006,true,100,8); if (h.spin>=5) add(Kind::Film,.0004,true,8); if (hot(1700,5)) add(Kind::Concrete,c*.5,true,200); if (h.living>=3) add(Kind::Living,.12,true,90); 
    if (h.hotHours>=0) fuel=h.hotHours; std::erase_if(o,[&](Stuff& s) { const bool hot=s.kind==Kind::Fired || s.kind==Kind::Glass || s.kind==Kind::Film || s.kind==Kind::Concrete; if (hot && fuel>1e3) return true; if (hot) s.hours+=fabric::kPhysics[std::size_t(s.kind)].making*fuel; return false; }); return o;
}

/// The block. 0 air, else a stuff + 1. ground: layers that lie under the level of the ground; soil: layers of them that can be dug by hand.
struct Block { int nx=0, ny=0, nz=0, ground=0, soil=0; double c=.4; std::vector<std::uint8_t> s; int at(int x, int y, int z) const { return (z*ny+y)*nx+x; } int size() const { return nx*ny*nz; }
    int born(int z) const { return z>=ground ? 0 : z>=ground-soil ? 1 : 2; } };
/// Things that must last: m3 of them; hours: of work in them a year that is all lost if they lie in the open. Nothing says what they lie in.
struct Store { double m3=0, hours=0; };
struct Site { shelter::Place place; Body body; Time time; std::vector<Stuff> have; int people=30; double eyes=1; double light=1; int sleeps=-1; Store store{}; dig::Kind soil=dig::Kind::Loam; double landHours=0; };       // landHours: what a square metre taken up costs the others a year      // people: how many of them there are to build it; sleeps: how many of them to live in it, -1 all, 0 only goods; eyes: size against ours, night eyes more; light: of the star, the Earth's 1
/// A piece of ground nobody has touched.
inline Block ground(const Site& s, int wide=20, int high=12, int deep=6) { Block b; b.nx=b.ny=wide; b.nz=high+deep; b.ground=deep; b.c=s.body.heightM/4.5; b.soil=std::min(deep,int(s.place.soilM/b.c+.5)); b.s.resize(std::size_t(b.size())); for (int z=0;z<b.nz;++z) for (int i=0;i<b.nx*b.ny;++i) b.s[std::size_t(z*b.nx*b.ny+i)]=std::uint8_t(b.born(z)); return b; }

enum class Need : std::uint8_t { Warm, Cool, Rain, Beasts, Rays, Light, Ease, Smoke, Keep }; inline constexpr int kNeeds=9;
/// Of all together, hours a year. gives: against the open sky; cost: a year, build: once.
struct Verdict { double net=0, gives=0, cost=0, build=0, dug=0, laid=0, kg=0, over=0, sleepers=0, loose=0, waits=0; std::array<double,kNeeds> need{}; double nightC=0, noonC=0, lux=0, headM=0, doorM=0, worst=0; };      // waits: years until it is done; over: how far beyond its strength, summed over cells; loose: cells that hang on nothing; worst: the highest load against strength
/// Fields kept between trials: a small change needs little new reckoning.
struct Fields { std::vector<float> mean, warm, re, im, out; std::vector<double> u, w; std::vector<float> load, open, lit, tempNight; std::vector<std::uint8_t> floor; };

namespace detail {
using shelter::detail::soft; inline double ramp(double a, double b, double v) { return nation::Ground::ramp(a,b,v); }

// ----- does it stand -------------------------------------------------------------------------------------------------------------------------------------------------
/// Brick of eight nodes, side 1, stiffness 1: forces from shifts, and stress in its middle and in the middles of its six sides from shifts.
struct Brick { double k[24][24]{}, s[7][6][24]{}; float f[24][24]{};
    Brick() { constexpr double nu=.2, a=1/((1+nu)*(1-2*nu)); double D[6][6]{}; for (int i=0;i<3;++i) for (int j=0;j<3;++j) D[i][j]=a*(i==j ? 1-nu : nu); for (int i=3;i<6;++i) D[i][i]=a*(1-2*nu)/2;
        const auto strain=[&](double x, double y, double z, double (&B)[6][24]) { std::memset(B,0,sizeof B); for (int n=0;n<8;++n) { const double q[3]{n&1 ? x : 1-x,n&2 ? y : 1-y,n&4 ? z : 1-z}, d[3]{(n&1 ? 1. : -1.)*q[1]*q[2],(n&2 ? 1. : -1.)*q[0]*q[2],(n&4 ? 1. : -1.)*q[0]*q[1]}; const int k=3*n; B[0][k]=d[0]; B[1][k+1]=d[1]; B[2][k+2]=d[2]; B[3][k]=d[1]; B[3][k+1]=d[0]; B[4][k+1]=d[2]; B[4][k+2]=d[1]; B[5][k]=d[2]; B[5][k+2]=d[0]; } };
        double B[6][24]; const double g[2]{.5-.28867513459481287,.5+.28867513459481287}; for (int i=0;i<8;++i) { strain(g[i&1],g[i>>1&1],g[i>>2],B); for (int r=0;r<24;++r) for (int c=0;c<24;++c) for (int p=0;p<6;++p) for (int q=0;q<6;++q) k[r][c]+=B[p][r]*D[p][q]*B[q][c]/8; }
        const double at[7][3]{{.5,.5,.5},{0,.5,.5},{1,.5,.5},{.5,0,.5},{.5,1,.5},{.5,.5,0},{.5,.5,1}}; for (int i=0;i<7;++i) { strain(at[i][0],at[i][1],at[i][2],B); for (int p=0;p<6;++p) for (int c=0;c<24;++c) for (int q=0;q<6;++q) s[i][p][c]+=D[p][q]*B[q][c]; }
        for (int r=0;r<24;++r) for (int c=0;c<24;++c) f[r][c]=float(k[r][c]); } };
inline const Brick& brick() { static const Brick b; return b; }
/// Largest and smallest principal stress.
inline std::array<double,2> principal(const double (&t)[6]) {
    const double m=(t[0]+t[1]+t[2])/3, a=t[0]-m, b=t[1]-m, c=t[2]-m, p=(a*a+b*b+c*c)/6+(t[3]*t[3]+t[4]*t[4]+t[5]*t[5])/3; if (p<=1e-18) return {m,m}; const double r=std::sqrt(p), det=(a*(b*c-t[4]*t[4])-t[3]*(t[3]*c-t[4]*t[5])+t[5]*(t[3]*t[4]-b*t[5]))/(2*p*r), q=std::clamp(det,-1.,1.);
    const double f=(kPi/2-dmath::atan2(q,std::sqrt(std::max(0.,1-q*q))))/3; return {m+2*r*dmath::cos(f),m+2*r*dmath::cos(f+2*kPi/3)};
}
/// Weight, and weight with a push from the side. Ground that nobody has touched near by does not move. Returns how far beyond strength all cells together are.
/// allowed: more than that and it is given up when the weight alone is too much.
inline double stands(const Site& s, const Block& b, Fields& f, int turns, double& worst, double allowed=1e18) {
    const auto& B=brick(); const int px=b.nx+1, py=b.ny+1, pz=b.nz+1, nodes=px*py*pz; if (f.u.size()!=std::size_t(nodes*3)) { f.u.assign(std::size_t(nodes*3),0); f.w.assign(std::size_t(nodes*3),0); } f.load.assign(std::size_t(b.size()),0); worst=0;
    static thread_local std::vector<int> el; static thread_local std::vector<std::uint8_t> held; static thread_local std::vector<float> diag, r, d, q, F; el.clear(); held.assign(std::size_t(nodes),1); const auto node=[&](int x, int y, int z) { return (z*py+y)*px+x; };
    for (int z=0;z<b.nz;++z) for (int y=0;y<b.ny;++y) for (int x=0;x<b.nx;++x) { const int i=b.at(x,y,z), k=b.s[std::size_t(i)]; if (!k) continue; if (s.have[std::size_t(k-1)].own) { bool near=false; for (int Z=z;Z-->0 && !near;) near=!b.s[std::size_t(b.at(x,y,Z))]; for (int dz=-1;dz<=1 && !near;++dz) for (int dy=-1;dy<=1 && !near;++dy) for (int dx=-1;dx<=1;++dx) { if (dx*dx+dy*dy+dz*dz>1) continue; const int X=x+dx, Y=y+dy, Z=z+dz; if (X<0 || Y<0 || Z<0 || X>=b.nx || Y>=b.ny || Z>=b.ground) continue; if (b.s[std::size_t(b.at(X,Y,Z))]!=b.born(Z)) { near=true; break; } } if (!near) continue; } el.push_back(i); }
    for (int i:el) { const int x=i%b.nx, y=i/b.nx%b.ny, z=i/(b.nx*b.ny); for (int n=0;n<8;++n) held[std::size_t(node(x+(n&1),y+(n>>1&1),z+(n>>2)))]=0; }
    // Untouched ground holds what lies on it, and the edge of the block holds all.
    for (int z=0;z<b.ground;++z) for (int y=0;y<b.ny;++y) for (int x=0;x<b.nx;++x) { const int i=b.at(x,y,z), k=b.s[std::size_t(i)]; if (k && s.have[std::size_t(k-1)].own && !std::binary_search(el.begin(),el.end(),i)) for (int n=0;n<8;++n) held[std::size_t(node(x+(n&1),y+(n>>1&1),z+(n>>2)))]=1; }
    for (int z=0;z<b.ground;++z) for (int y=0;y<py;++y) for (int x=0;x<px;++x) if (!z || !x || !y || x==b.nx || y==b.ny) held[std::size_t(node(x,y,z))]=1;
    const double c=b.c, g=s.place.gravity, storm=.5*s.place.airDense*s.place.stormMps*s.place.stormMps*1.2; double over=0;
    // Only nodes that can move are reckoned with; the last place stands for all that cannot.
    static thread_local std::vector<int> id, back, eight; static thread_local std::vector<float> E; id.assign(std::size_t(nodes),-1); back.clear(); eight.clear(); E.clear(); for (int i:el) { const int x=i%b.nx, y=i/b.nx%b.ny, z=i/(b.nx*b.ny); E.push_back(float(s.have[std::size_t(b.s[std::size_t(i)]-1)].stiff*1e9*c)); for (int n=0;n<8;++n) { const int k=node(x+(n&1),y+(n>>1&1),z+(n>>2)); if (held[std::size_t(k)]) { eight.push_back(-1); continue; } if (id[std::size_t(k)]<0) { id[std::size_t(k)]=int(back.size()); back.push_back(k); } eight.push_back(id[std::size_t(k)]); } }
    const int M=int(back.size()); for (int& k:eight) k=3*(k<0 ? M : k); const std::size_t N=std::size_t(3*M), all_=N+3; r.assign(all_,0); d.assign(all_,0); q.assign(all_,0); F.assign(all_,0); diag.assign(all_,0); static thread_local std::vector<float> sol; const std::size_t cells=el.size();
    const auto times=[&](const std::vector<float>& in, std::vector<float>& out) { std::fill(out.begin(),out.end(),0.f); for (std::size_t e=0;e<cells;++e) { const int* at=&eight[e*8]; float a[24], o[24]{}; for (int n=0;n<8;++n) for (int j=0;j<3;++j) a[3*n+j]=in[std::size_t(at[n]+j)]; for (int p=0;p<24;++p) { const float v=a[p]; for (int j=0;j<24;++j) o[j]+=B.f[p][j]*v; } for (int n=0;n<8;++n) for (int j=0;j<3;++j) out[std::size_t(at[n]+j)]+=E[e]*o[3*n+j]; } for (std::size_t k=N;k<all_;++k) out[k]=0; };
    for (std::size_t e=0;e<cells;++e) for (int n=0;n<8;++n) for (int j=0;j<3;++j) diag[std::size_t(eight[e*8+std::size_t(n)]+j)]+=E[e]*B.f[0][0];
    const auto strain=[&](int push) { over=0; worst=0;
    for (int i:el) { const int x=i%b.nx, y=i/b.nx%b.ny, z=i/(b.nx*b.ny); const auto& m=s.have[std::size_t(b.s[std::size_t(i)]-1)]; double a[24], w[24]; for (int n=0;n<8;++n) { const int k=3*node(x+(n&1),y+(n>>1&1),z+(n>>2)); for (int j=0;j<3;++j) { a[3*n+j]=f.u[std::size_t(k+j)]; w[3*n+j]=f.w[std::size_t(k+j)]; } } const double e=m.stiff*1e9/c; double most=0;
        // A skin wrinkles where it is pressed; that harms nothing while something stiffer beside it carries the weight. Alone it is no vault.
        const auto skin=[](Kind k) { return k==Kind::Hide || k==Kind::Film || k==Kind::Felt; }; bool borne=false; if (skin(m.kind)) for (int q=0;q<6 && !borne;++q) { const int X=x+(q==0)-(q==1), Y=y+(q==2)-(q==3), Z=z+(q==4)-(q==5); if (X<0 || Y<0 || Z<0 || X>=b.nx || Y>=b.ny || Z>=b.nz) continue; const int o=b.s[std::size_t(b.at(X,Y,Z))]; borne=o && !s.have[std::size_t(o-1)].own && !skin(s.have[std::size_t(o-1)].kind); }
        for (int p=0;p<7;++p) { double t0[6], t1[6]; for (int j=0;j<6;++j) { double v0=0, v1=0; for (int k=0;k<24;++k) { v0+=B.s[p][j][k]*a[k]; v1+=B.s[p][j][k]*w[k]; } t0[j]=v0*e; t1[j]=v1*e; } for (int sign=-push;sign<=push;++sign) { double t[6]; for (int j=0;j<6;++j) t[j]=t0[j]+sign*t1[j]; const auto v=principal(t); most=std::max({most,1.5*v[0]/m.pull,borne ? 0. : -1.5*v[1]/m.press}); } }
        f.load[std::size_t(i)]=float(most); worst=std::max(worst,most); if (most>1) over+=.3+std::min(most-1,4.); } };
    for (int side=0;side<2;++side) { auto& u=side ? f.w : f.u; if (side && allowed<1e17) { strain(0); if (over>allowed) return over; } std::fill(F.begin(),F.end(),0.f);
        for (std::size_t e=0;e<cells;++e) { const int i=el[e], x=i%b.nx, y=i/b.nx%b.ny, z=i/(b.nx*b.ny); const auto& m=s.have[std::size_t(b.s[std::size_t(i)]-1)]; const auto none=[&](int X, int Y, int Z) { return X<0 || Y<0 || Z>=b.nz || X>=b.nx || Y>=b.ny || !b.s[std::size_t(b.at(X,Y,Z))]; }; double fx=0, fy=0, fz=0;
            if (!side) { fz=-m.dense*c*c*c*g-(z>=b.ground && none(x,y,z+1) ? 600*g/9.81*c*c : 0); } else if (z>=b.ground) { const double w=m.dense*c*c*c*g*s.place.quake, face=storm*c*c*(m.tight ? 1 : .3); fx=.8*w+(none(x-1,y,z) ? .5*face : 0)+(none(x+1,y,z) ? .3*face : 0); fy=.4*w+(none(x,y-1,z) ? .25*face : 0)+(none(x,y+1,z) ? .15*face : 0); fz=none(x,y,z+1) ? .4*face : 0; }
            for (int n=0;n<8;++n) { const auto k=std::size_t(eight[e*8+std::size_t(n)]); F[k]+=float(fx/8); F[k+1]+=float(fy/8); F[k+2]+=float(fz/8); } }
        for (std::size_t k=N;k<all_;++k) F[k]=0; sol.assign(all_,0); for (int n=0;n<M;++n) for (int j=0;j<3;++j) sol[std::size_t(3*n+j)]=float(u[std::size_t(3*back[std::size_t(n)]+j)]); std::fill(u.begin(),u.end(),0.); double all=0; for (std::size_t k=0;k<N;++k) all+=double(F[k])*F[k]; if (all<=0) continue;
        times(sol,q); double rz=0; for (std::size_t k=0;k<N;++k) { r[k]=F[k]-q[k]; d[k]=r[k]/diag[k]; rz+=double(r[k])*d[k]; }
        for (int t=0;t<turns && rz>0;++t) { times(d,q); double dq=0; for (std::size_t k=0;k<N;++k) dq+=double(d[k])*q[k]; if (dq<=0) break; const float a=float(rz/dq); double rr=0, next=0; for (std::size_t k=0;k<N;++k) { sol[k]+=a*d[k]; r[k]-=a*q[k]; rr+=double(r[k])*r[k]; } if (rr<1e-5*all) break; for (std::size_t k=0;k<N;++k) { q[k]=r[k]/diag[k]; next+=double(r[k])*q[k]; } const float w=float(next/rz); rz=next; for (std::size_t k=0;k<N;++k) d[k]=q[k]+w*d[k]; }
        for (int n=0;n<M;++n) for (int j=0;j<3;++j) u[std::size_t(3*back[std::size_t(n)]+j)]=sol[std::size_t(3*n+j)]; }
    strain(1);
    return over;
}

/// The 26 ways to look from a cell.
struct Ways { int d[26][3]; double len[26]; Ways() { int n=0; for (int z=-1;z<=1;++z) for (int y=-1;y<=1;++y) for (int x=-1;x<=1;++x) if (x || y || z) { d[n][0]=x; d[n][1]=y; d[n][2]=z; len[n++]=std::sqrt(double(x*x+y*y+z*z)); } } };
inline const Ways& ways() { static const Ways w; return w; }
/// From a cell along a line to the sky: how much light, air and mass there is on the way.
struct Look { double light=1, air=1, kg=0; };
inline Look look(const Site& s, const Block& b, int x, int y, int z, int w) {
    const auto& W=ways(); Look o; for (int k=0;k<64;++k) { x+=W.d[w][0]; y+=W.d[w][1]; z+=W.d[w][2]; if (x<0 || y<0 || z<0 || x>=b.nx || y>=b.ny || z>=b.nz) { if (z<b.ground) o.light=o.air=0; return o; } const int k_=b.s[std::size_t(b.at(x,y,z))]; if (!k_) continue; const auto& m=s.have[std::size_t(k_-1)]; o.kg+=m.dense*b.c*W.len[w]; if (m.tight) { o.air*=m.leaks; o.light*=m.clear ? .8 : 0; } else { o.air*=.7; o.light*=.7; } if (o.light<=0 && o.kg>3000) break; } return o;
}
} // namespace detail

/// Everything about a block of cells. turns: how long the fields are worked at; few are enough when little changed since `f`. bears: ask also whether it stands, which takes longest.
inline Verdict judge(const Site& s, const Block& b, Fields& f, int turns=60, bool bears=true) {
    using namespace detail; Verdict v; const auto& p=s.place; const auto& B=s.body; const auto& t=s.time; const int n=b.size(), sheet=b.nx*b.ny; const double c=b.c, h=B.heightM, G=p.gravity/9.81; const auto& W=ways();
    const auto solid=[&](int i) { return b.s[std::size_t(i)]!=0; };
    int low=b.nz, high=0, x0=b.nx, x1=-1, y0=b.ny, y1=-1; for (int i=0;i<n;++i) if (b.s[std::size_t(i)]!=b.born(i/sheet)) { const int x=i%b.nx, y=i/b.nx%b.ny, z=i/sheet; low=std::min(low,z); high=std::max(high,z); x0=std::min(x0,x); x1=std::max(x1,x); y0=std::min(y0,y); y1=std::max(y1,y); }
    if (x1<0) return v; if (bears) v.over=stands(s,b,f,turns,v.worst); double bail=0; const int X0=std::max(0,x0-2), X1=std::min(b.nx-1,x1+2), Y0=std::max(0,y0-2), Y1=std::min(b.ny-1,y1+2), Z0=std::max(0,std::min(low,b.ground)-2), Z1=std::min(b.nz-1,std::max(high,b.ground)+2);      // nothing changes farther off
    // ----- labour
    const dig::Folk digger{B.kg,h,B.loadKg,B.walkMps}; double work[2][64]{}; for (int z=low;z<std::min(b.ground,64);++z) for (int k=0;k<2;++k) work[k][z]=dig::hours(dig::soil(k ? dig::Kind::Rock : s.soil),digger,dig::Tool::Stick,{(b.ground-z-.5)*c,3*h,0},G).all();
    const double spade=t.digs>0 ? t.hand/t.digs : t.byHand(.8);
    double price=0, spoil=0, wear=0, heaved=0; for (int z=low;z<=high;++z) for (int k=y0*b.nx;k<(y1+1)*b.nx;++k) { const int i=z*sheet+k, was=b.born(z), is=b.s[std::size_t(i)]; if (is==was) continue; const double m3=c*c*c;
        if (was) { v.dug+=m3; price+=m3*work[was-1][z]*spade; spoil+=m3*1700; }
        if (is) { const auto& m=s.have[std::size_t(is-1)]; const double kg=m.dense*m3, up=std::max(0.,(z-b.ground+.5)*c); v.kg+=kg; v.laid+=m3; const double take=t.stay<2 ? 2e4/(B.walkMps*3600*B.loadKg)+m.hours*std::max(t.stay,.003)/std::max(m.lasts,.1) : shelter::kNone; double each=kg*std::min(m.hours,take)*t.byHand(.6);      /* who moves on takes along what is lighter to carry for a day than to make again */ if (m.kind==Kind::Cob || m.kind==Kind::Turf) heaved+=kg; else each+=t.carryHours>0 ? kg*t.haulKm/1000*t.carryHours*t.hand : kg*2*t.haulKm*1000/(B.walkMps*3600*B.loadKg)*(m.kind==Kind::Rubble ? .4 : .7);
            each+=kg*p.gravity*up/(75*.25*3600)+c*c*.35*t.byHand(.7); if (up>h*1.2) each*=1.35; if (z && !solid(i-sheet)) { bool beside=false; const int x=k%b.nx, y=k/b.nx; for (int q=0;q<4;++q) { const int X=x+(q==0)-(q==1), Y=y+(q==2)-(q==3); if (X>=0 && Y>=0 && X<b.nx && Y<b.ny && solid(b.at(X,Y,z-1))) beside=true; } each+=c*c*(beside ? .5 : 1.6)*t.byHand(.7)+(m.kind==Kind::Cob || m.kind==Kind::Rubble || m.kind==Kind::Turf ? each*(beside ? .3 : 1) : 0); }
            price+=each; wear+=each/std::max(1.,m.lasts*(p.rainMm<350 ? 2 : 1)); } }
    double pool=0; for (int y=y0;y<=y1;++y) for (int x=x0;x<=x1;++x) { int z=b.nz-1; while (z>=0 && !solid(b.at(x,y,z))) --z; if (z<b.ground-1) pool+=c*c*p.rainMm/1000*dig::bail(digger,dig::Tool::Stick,1,(b.ground-z)*c+1,G)*6; }       // rain that runs into what is open has to be carried out again
    price+=std::max(0.,heaved-spoil)/1700*dig::hours(dig::soil(dig::Kind::Loam),digger,dig::Tool::Stick,{.5,8*h,0},G).all()*spade; v.build=price; bail=pool*t.byHand(.8);
    // ----- what hangs on nothing falls
    static thread_local std::vector<std::uint8_t> seen; static thread_local std::vector<int> line; seen.assign(std::size_t(n),0); line.clear(); for (int k=0;k<sheet;++k) { const int i=std::max(0,low-1)*sheet+k; if (solid(i)) { seen[std::size_t(i)]=1; line.push_back(i); } }
    const auto near=[&](int i, auto&& call) { const int x=i%b.nx, y=i/b.nx%b.ny, z=i/sheet; if (x) call(i-1); if (x+1<b.nx) call(i+1); if (y) call(i-b.nx); if (y+1<b.ny) call(i+b.nx); if (z) call(i-sheet); if (z+1<b.nz) call(i+sheet); };
    for (std::size_t q=0;q<line.size();++q) near(line[q],[&](int j) { const int z=j/sheet; if (z>=low && z<=high && solid(j) && !seen[std::size_t(j)]) { seen[std::size_t(j)]=1; line.push_back(j); } }); for (int z=low;z<=high;++z) for (int y=y0;y<=y1;++y) for (int x=x0;x<=x1;++x) { const int i=b.at(x,y,z); if (solid(i) && !seen[std::size_t(i)]) ++v.loose; }
    // ----- who gets in: from the edge of the block over the ground, the higher the better
    f.floor.assign(std::size_t(n),0); static thread_local std::vector<std::uint8_t> room; room.assign(std::size_t(n),0); for (int k=Y0*b.nx;k<(Y1+1)*b.nx;++k) { int free=0; for (int z=b.nz;z-->Z0;) { const int i=z*sheet+k; if (solid(i)) free=0; else { ++free; int up=0; for (int q=z;q<b.nz && up<6 && !solid(q*sheet+k);++q) ++up; if (z && solid(i-sheet)) room[std::size_t(i)]=std::uint8_t(z+up>=b.nz ? 6 : up); } } }
    for (int tall=2;tall<=5;++tall) { line.clear(); seen.assign(std::size_t(n),0); for (int k=0;k<sheet;++k) { const int x=k%b.nx, y=k/b.nx, i=b.ground*sheet+k; if (x>=X0 && x<=X1 && y>=Y0 && y<=Y1 && (x==X0 || y==Y0 || x==X1 || y==Y1) && room[std::size_t(i)]>=tall) { seen[std::size_t(i)]=1; line.push_back(i); } }
        for (std::size_t q=0;q<line.size();++q) { const int i=line[q], x=i%b.nx, y=i/b.nx%b.ny, z=i/sheet; f.floor[std::size_t(i)]=std::uint8_t(tall); for (int d=0;d<4;++d) { const int X=x+(d==0)-(d==1), Y=y+(d==2)-(d==3); if (X<X0 || Y<Y0 || X>X1 || Y>Y1) continue; for (int up=-2;up<=2;++up) { const int Z=z+up; if (Z<0 || Z>=b.nz) continue; const int j=b.at(X,Y,Z); if (seen[std::size_t(j)] || room[std::size_t(j)]<tall) continue; const int high=std::max(z,Z); bool pass=true; for (int k=0;k<tall && pass;++k) if (high+k<b.nz && (solid(b.at(x,y,high+k)) || solid(b.at(X,Y,high+k)))) pass=false; if (pass) { seen[std::size_t(j)]=1; line.push_back(j); } } } } }
    // ----- how open every hollow is, and where what rises stays
    f.open.assign(std::size_t(n),1); static thread_local std::vector<std::uint8_t> kept; kept.assign(std::size_t(n),0);
    { seen.assign(std::size_t(n),0); line.clear(); for (int z=Z1+1;z-->Z0;) { for (int k=Y0*b.nx;k<(Y1+1)*b.nx;++k) { const int i=z*sheet+k, x=k%b.nx, y=k/b.nx; if (x<X0 || x>X1 || solid(i) || seen[std::size_t(i)]) continue; bool out=z==Z1 || x==X0 || y==Y0 || x==X1 || y==Y1; if (!out) near(i,[&](int j) { if (j/sheet>=z && seen[std::size_t(j)]==1 && !solid(j)) out=true; }); if (!out) continue; seen[std::size_t(i)]=1; line.push_back(i); std::size_t q=line.size()-1; for (;q<line.size();++q) near(line[q],[&](int j) { if (j/sheet>=z && j/sheet<=Z1 && !solid(j) && !seen[std::size_t(j)]) { seen[std::size_t(j)]=std::uint8_t(j/sheet>z ? 2 : 1); if (j/sheet>z) kept[std::size_t(j)]=std::uint8_t(j/sheet-z); line.push_back(j); } }); } for (int i:line) seen[std::size_t(i)]=1; line.clear(); } for (int z=Z0;z<=Z1;++z) for (int y=y0;y<=y1;++y) for (int x=x0;x<=x1;++x) { const int i=b.at(x,y,z); if (!solid(i) && !seen[std::size_t(i)]) kept[std::size_t(i)]=99; } }
    for (int z=low;z<=high;++z) for (int y=y0;y<=y1;++y) for (int x=x0;x<=x1;++x) { const int i=b.at(x,y,z); if (solid(i)) { f.open[std::size_t(i)]=0; continue; } double a=0; int m=0; for (int w=0;w<26;++w) if (W.d[w][2]>=0) { a+=look(s,b,x,y,z,w).air; ++m; } f.open[std::size_t(i)]=float(a/m); }
    // ----- heat. mean: share of the season outside that is felt; re, im: of the swing of the day; warm: degrees for each watt a sleeper gives off
    const double still=4*dmath::pow(p.airDense/1.22,.6), mix=30*p.airDense/1.22, blow=p.airDense*1005*p.windMps*.12*c*c, turn=2*kPi/(p.dayHours*3600);
    static thread_local std::vector<float> K, Gn; static thread_local std::vector<double> cap; K.resize(std::size_t(n)); Gn.resize(std::size_t(n)); cap.resize(std::size_t(n));
    for (int z=Z0;z<=Z1;++z) for (int y=Y0;y<=Y1;++y) for (int x=X0;x<=X1;++x) { const int i=b.at(x,y,z), k=b.s[std::size_t(i)]; if (!k) { K[std::size_t(i)]=float(mix*c); const double o=f.open[std::size_t(i)]; Gn[std::size_t(i)]=float(o>.93 ? 1e9 : blow*o*o*(kept[std::size_t(i)] ? .15 : 1)*(o<.35 ? .1 : 1));      /* a small hole is hung with something for the night */ cap[std::size_t(i)]=p.airDense*1005*c*c*c; } else { const auto& m=s.have[std::size_t(k-1)]; K[std::size_t(i)]=float(m.tight ? c/(m.thick/m.leads+(m.thick<c*.6 ? .06 : 0)) : 5.); Gn[std::size_t(i)]=0; cap[std::size_t(i)]=m.dense*900*c*c*c; } }
    // Sleepers: the best of the floor. First the floor under a roof of any kind, by how open it is.
    static thread_local std::vector<int> beds; beds.clear(); for (int z=std::max(low-1,1);z<=std::min(high,b.nz-1);++z) for (int y=y0;y<=y1;++y) for (int x=x0;x<=x1;++x) { const int i=b.at(x,y,z); if (f.floor[std::size_t(i)] && room[std::size_t(i)]>=3) beds.push_back(i); }
    std::stable_sort(beds.begin(),beds.end(),[&](int i, int j) { return f.open[std::size_t(i)]<f.open[std::size_t(j)]; }); const double each=B.lie()/(c*c); const std::size_t most=std::size_t((s.sleeps<0 ? s.people : s.sleeps)*each); if (beds.size()>most) beds.resize(most);
    // Goods lie on the floor that is left, as high as one reaches; a quarter of the room is for the way to them.
    static thread_local std::vector<int> goods; goods.clear(); double held=0; if (s.store.m3>0) { for (int z=std::max(low-1,1);z<=std::min(high,b.nz-1);++z) for (int y=y0;y<=y1;++y) for (int x=x0;x<=x1;++x) { const int i=b.at(x,y,z); if (f.floor[std::size_t(i)] && std::find(beds.begin(),beds.end(),i)==beds.end()) goods.push_back(i); }
        std::stable_sort(goods.begin(),goods.end(),[&](int i, int j) { return f.open[std::size_t(i)]<f.open[std::size_t(j)]; }); std::size_t k=0; for (;k<goods.size() && held<s.store.m3;++k) held+=.75*std::min<int>(room[std::size_t(goods[k])],4)*c*c*c; goods.resize(k); }
    v.sleepers=beds.size()/each; if (beds.empty() && goods.empty()) { v.cost=v.build*(1/std::max(.05,std::min(t.stay,30.))+1/std::max(t.patience,.1))+bail; v.net=-v.cost; return v; }
    if (f.mean.size()!=std::size_t(n)) { f.mean.assign(std::size_t(n),0); f.warm.assign(std::size_t(n),0); f.re.assign(std::size_t(n),0); f.im.assign(std::size_t(n),0); const double day=.12*std::sqrt(p.dayHours/24); for (int i=0;i<n;++i) { const double under=(b.ground-i/sheet-.5)*c; f.mean[std::size_t(i)]=float(under<0 ? 1 : dmath::exp(-under/2.6)); f.re[std::size_t(i)]=float(under<0 ? 1 : dmath::exp(-under/day)); } }
    static thread_local std::vector<float> q; q.assign(std::size_t(n),0); for (int i:beds) q[std::size_t(i)]=float(B.watts*.8/each);
    const auto link=[&](int i, int j) { const double a=K[std::size_t(i)], d=K[std::size_t(j)]; const bool A=!solid(i), D=!solid(j); return A&&D ? a*c : A ? c*c/(1/still+c/(2*d)) : D ? c*c/(1/still+c/(2*a)) : c*2*a*d/(a+d); };
    static thread_local std::vector<float> lx, ly, lz; lx.assign(std::size_t(n),0); ly.assign(std::size_t(n),0); lz.assign(std::size_t(n),0); for (int z=Z0;z<=Z1;++z) for (int y=Y0;y<=Y1;++y) for (int x=X0;x<=X1;++x) { const int i=b.at(x,y,z); if (x+1<b.nx) lx[std::size_t(i)]=float(link(i,i+1)); if (y+1<b.ny) ly[std::size_t(i)]=float(link(i,i+b.nx)); if (i+sheet<n) lz[std::size_t(i)]=float(link(i,i+sheet)); }
    const int wx=X1-X0-1, wy=Y1-Y0-1, wz=Z1-Z0-1, in=wx*wy*wz; for (int go=0;go<std::max(5,turns/2);++go) for (int e=0;e<in;++e) { const int a_=go&1 ? in-1-e : e, i=b.at(X0+1+a_%wx,Y0+1+a_/wx%wy,Z0+1+a_/(wx*wy)); const auto I=std::size_t(i); if (Gn[I]>1e8f) { f.mean[I]=f.re[I]=1; f.im[I]=f.warm[I]=0; continue; } const int x=i%b.nx, y=i/b.nx%b.ny; double g=Gn[I], m=g, r=g, im=0, w=q[I]; const auto on=[&](double l, int j) { const auto J=std::size_t(j); g+=l; m+=l*f.mean[J]; r+=l*f.re[J]; im+=l*f.im[J]; w+=l*f.warm[J]; };
        if (x) on(lx[I-1],i-1); if (x+1<b.nx) on(lx[I],i+1); if (y) on(ly[I-std::size_t(b.nx)],i-b.nx); if (y+1<b.ny) on(ly[I],i+b.nx); if (i>=sheet) on(lz[I-std::size_t(sheet)],i-sheet); if (i+sheet<n) on(lz[I],i+sheet);
        const double ic=cap[I]*turn, over=1/(g*g+ic*ic); f.mean[I]=float(m/g); f.warm[I]=float(w/g); f.re[I]=float((r*g+im*ic)*over); f.im[I]=float((im*g-r*ic)*over); }
    // ----- what it is worth to lie, sit and work there
    const double air=dmath::pow(p.airDense/1.22,.6), R0=.155*(1.1+2.2*B.fur), skinC=33.5, rest=.75*B.watts/B.skinM2; const auto lack=[&](double T, double wind) { const double R=R0+1/(4.5+7*air*dmath::pow(std::max(wind,.05),.6)); return std::max(0.,(skinC-T)/R-rest)*B.skinM2*.75; };
    const double nights=8*365., fire=t.fuelHours*20, MJ=nights/2*3600/1e6; 
    // Damp air takes no sweat, wind takes more: felt heat after Steadman, against half damp air that hardly moves. How damp it is, the rain tells.
    const double damp=.3+.5*ramp(200,1800,p.rainMm); const auto idle=[&](double T, double wind) { const double x=T+.33*(damp-.5)*6.105*dmath::exp(17.27*T/(237.7+T))-.7*(std::min(wind,4.)-.5); return 900*ramp(29,46,x)*t.hand; }; const double lux0=11000*s.light*(.25+.75*p.clear), wants=120/(s.eyes*s.eyes);
    // Lamps light four square metres before each and cost their force; by them one works three quarters as well as by day. Cold can be made too, for what leaks into the room.
    const double lumen=t.lumen>0 ? t.lumen : t.lamps ? 20 : B.fire ? .3 : 0, lamp=lumen>0 && t.fuelHours<shelter::kNone ? wants*4/lumen*t.indoor*1700*3600/1e6*t.fuelHours : shelter::kNone;
    double cold0=0, hot0=0; for (int e=-1;e<=1;e+=2) { const double T=p.warmC+e*.7*p.seasonC; cold0+=lack(T-p.dayC,p.windMps)*MJ*std::min(t.foodHours,fire); hot0+=idle(T+p.dayC+p.sunK,p.windMps); }
    f.lit.assign(std::size_t(n),0); double doors=0; for (int i:beds) { const auto I=std::size_t(i); const int x=i%b.nx, y=i/b.nx%b.ny, z=i/sheet, eye=std::min(z+2,b.nz-1); const int tall=room[I], E=b.at(x,y,eye); const double share=1/each; double wet=0, lit=0, side=0, sun=0, sunAll=0, kg=0, kgAll=0; int sides=0;
        for (int w=0;w<26;++w) { const int dz=W.d[w][2]; if (dz<0) continue; const auto l=look(s,b,x,y,eye,w); const double up=dz/W.len[w]; lit+=l.light*(.35+.65*up)/9.6; if (dz==0) { side+=l.air; ++sides; } else { const double a=W.len[w]<1.1 ? .5 : .0625; wet+=a*l.air; sun+=a*l.light; sunAll+=a; kg+=a*dmath::exp(-l.kg/900); kgAll+=a; } }
        side/=sides; sun/=sunAll; const double open=f.open[I], T0=p.groundC>-900 ? p.groundC+(p.warmC-p.groundC)*f.mean[I] : p.warmC, still_=.05+p.windMps*side*side, warm=f.warm[I]; double cold=0, hot=0; const bool closed=open<.35;
        for (int e=-1;e<=1;e+=2) { const double T=T0+e*.7*p.seasonC*f.mean[I], swing=p.dayC*std::sqrt(double(f.re[I]*f.re[I]+f.im[I]*f.im[I])), tn=T-swing+warm, td=T+swing+warm*.4+p.sunK*sun; cold+=lack(tn,still_)*MJ*std::min(t.foodHours,fire); hot+=closed && t.cools<shelter::kNone ? std::min(idle(td,still_),.75*B.watts/std::max(warm,.2)*std::max(0.,td-29)*4*365*3600/1e6*t.cools) : idle(td,still_); if (e<0) v.nightC+=tn/beds.size(); else v.noonC+=td/beds.size(); }
        // A fire within warms at a third of the wood of one outside, if its smoke gets out over their heads.
        const double kept_=std::min<double>(kept[std::size_t(E)],4), saved=B.fire && t.fuelHours<shelter::kNone && closed && f.floor[I] ? cold*.55 : 0; v.need[int(Need::Warm)]+=(cold0-cold+saved)*share; if (saved>0) v.need[int(Need::Smoke)]-=share*std::min(saved,60.)*std::min(1.,kept_/2);
        v.need[int(Need::Cool)]+=(hot0-hot)*share; v.need[int(Need::Rain)]+=std::min(2500.,p.rainMm/2.2)*.3*(1-std::min(1.,wet))*std::min(t.hand,3.)*share;
        const double beasts=p.beasts*(B.fire ? .6 : 1)*(nights/std::max(6,std::min(B.band,60))+.004*B.lifeYears*.5*shelter::kHours*.35)*(t.people>400 ? .35 : 1); v.need[int(Need::Beasts)]+=beasts*dmath::exp(-7*side)*share; doors+=side/beds.size();
        const double dose=(1.2+350*dmath::exp(-p.column/150))*(p.magnet ? 1 : 1.6)*1e-3; v.need[int(Need::Rays)]+=dose*.05*B.lifeYears*.4*shelter::kHours*.6*(1-kg/kgAll)*t.hand*share;
        const double lux=lux0*std::min(1.,lit); f.lit[I]=float(lux); v.lux+=lux/beds.size(); const double lost=.12+.35*ramp(200,1500,p.rainMm)+.3*ramp(12,-8,p.warmC), sheltered=1-std::min(1.,wet); const double seen_=soft(lux/wants), gain=t.indoor*1700*std::min(.75,lost)*t.hand*sheltered; v.need[int(Need::Light)]+=std::max(gain*seen_,gain*(.75+.25*seen_)-lamp*(1-seen_))*share;
        const double spare=t.ease*t.spare*shelter::kHours; v.need[int(Need::Ease)]+=spare*sheltered*(.4*ramp(2,5,tall)+.4*ramp(2,5,f.floor[I]))*share; v.headM+=tall*c/beds.size(); v.doorM+=f.floor[I]*c/beds.size(); }
    // Rain spoils them all, vermin most of what they get at, and ten degrees more spoil them twice as fast.
    for (int i:goods) { const auto I=std::size_t(i); const int x=i%b.nx, y=i/b.nx%b.ny, z=i/sheet; double wet=0, side=0; int sides=0; for (int w=0;w<26;++w) { const int dz=W.d[w][2]; if (dz<0) continue; const auto l=look(s,b,x,y,z,w); if (dz==0) { side+=l.air; ++sides; } else wet+=(W.len[w]<1.1 ? .5 : .0625)*l.air; }
        const double T=p.warmC+.35*p.seasonC*f.mean[I]+.5*p.dayC*std::sqrt(double(f.re[I]*f.re[I]+f.im[I]*f.im[I]))+f.warm[I], share=.75*std::min<int>(room[I],4)*c*c*c/std::max(held,s.store.m3); v.need[int(Need::Keep)]+=s.store.hours*share*(1-std::min(1.,wet))*(.3+.7*dmath::exp(-7*side/sides))*std::min(1.,dmath::pow(2.,(8-T)/10)); }
    for (double g:v.need) v.gives+=g; const double stay=std::max(t.stay,.003), lasts=std::min(stay,60.);
    // It is built in the hours left over from food, by all of them, and does nothing until it is done: who moves on in a week builds what an evening builds.
    v.waits=v.build/(std::max(s.people,1)*std::max(t.spare,.05)*shelter::kHours); v.gives*=std::max(0.,1-v.waits/stay); double taken=0; if (s.landHours>0) for (int y=y0;y<=y1;++y) for (int x=x0;x<=x1;++x) { bool used=false; for (int z=std::max(low,b.ground-1);z<=high && !used;++z) used=int(b.s[std::size_t(b.at(x,y,z))])!=b.born(z); taken+=used*c*c; }
    v.cost=taken*s.landHours+v.build*(1/lasts+1/std::max(t.patience,.1))+wear+bail; v.net=v.gives-v.cost; return v;
}
inline Verdict judge(const Site& s, const Block& b) { Fields f; return judge(s,b,f,400); }

// ---- The search ---------------------------------------------------------------------------------------------------------------------------------------

/// One act of hands: a lump of a stuff put down, or taken away (stuff 0), about a place. Lengths in cells. square: 2 round, more: with flat sides. Later acts go over earlier ones.
struct Act { int stuff=0; double x=0, y=0, z=0, rx=2, ry=2, rz=2, turn=0, square=2; };
using Recipe=std::vector<Act>;
/// The block after all acts. What is put into the ground is the ground again.
inline Block done(const Site& s, const Block& from, const Recipe& all) {
    (void)s; Block b=from; for (const auto& a:all) { const double c=dmath::cos(a.turn), w=dmath::sin(a.turn), most=std::max(a.rx,a.ry)*1.42; for (int z=std::max(1,int(std::floor(a.z-a.rz)));z<=std::min(b.nz-2,int(a.z+a.rz+1));++z) for (int y=std::max(1,int(std::floor(a.y-most)));y<=std::min(b.ny-2,int(a.y+most+1));++y) for (int x=std::max(1,int(std::floor(a.x-most)));x<=std::min(b.nx-2,int(a.x+most+1));++x) {
            const double u=std::fabs(((x-a.x)*c+(y-a.y)*w)/a.rx), v=std::fabs(((y-a.y)*c-(x-a.x)*w)/a.ry), t=std::fabs((z-a.z)/a.rz); if (u>1 || v>1 || t>1) continue; const double r=a.square<2.5 ? u*u+v*v+t*t : a.square<6 ? u*u*u*u+v*v*v*v+t*t*t*t : 0; if (r>1) continue;
            const int to=a.stuff && z<b.ground ? b.born(z) : a.stuff; b.s[std::size_t(b.at(x,y,z))]=std::uint8_t(to); } } return b;
}
/// For a scene: the same cells, each cut into `fine`^3; of the untouched ground only the skin round what was dug. laid: the order in which it could be put there, each on what already stands: so many cells through the matter to the ground.
inline ::genesis::world::mass::Mass mass(const Site& s, const Block& b, std::uint32_t seed, int fine=2) {
    using namespace ::genesis::world::mass; Mass m; m.seed=seed; const double c=b.c/fine; m.make(c,-b.nx*b.c/2,-b.ny*b.c/2,-b.ground*b.c,b.nx*fine,b.ny*fine,b.nz*fine);
    std::vector<int> turn(std::size_t(b.size()),0), row; for (int i=0;i<b.size();++i) if (b.s[std::size_t(i)] && s.have[std::size_t(b.s[std::size_t(i)]-1)].own) { turn[std::size_t(i)]=1; row.push_back(i); }
    for (std::size_t q=0;q<row.size();++q) { const int i=row[q], x=i%b.nx, y=i/b.nx%b.ny, z=i/(b.nx*b.ny); const auto go=[&](bool in, int j) { if (in && b.s[std::size_t(j)] && !turn[std::size_t(j)]) { turn[std::size_t(j)]=turn[std::size_t(i)]+1; row.push_back(j); } }; go(x>0,i-1); go(x<b.nx-1,i+1); go(y>0,i-b.nx); go(y<b.ny-1,i+b.nx); go(z>0,i-b.nx*b.ny); go(z<b.nz-1,i+b.nx*b.ny); }
    const auto dug=[&](int x, int y, int z) { return x>=0 && y>=0 && z>=0 && x<b.nx && y<b.ny && z<b.ground && !b.s[std::size_t(b.at(x,y,z))]; };
    for (int z=0;z<b.nz;++z) for (int y=0;y<b.ny;++y) for (int x=0;x<b.nx;++x) { const int k=b.s[std::size_t(b.at(x,y,z))]; Cell e; if (!k) { if (z<b.ground) { bool roof=false; for (int q=z+1;q<b.nz && !roof;++q) roof=b.s[std::size_t(b.at(x,y,q))]!=0; e.fill=std::uint8_t(roof ? Air::Room : Air::Way); } } else { const auto& q=s.have[std::size_t(k-1)]; bool shown=!q.own; for (int a=-1;a<=1 && !shown;++a) for (int d=-1;d<=1 && !shown;++d) for (int w=-1;w<=1 && !shown;++w) shown=dug(x+w,y+d,z+a); if (shown) { e.stuff=std::uint8_t(int(q.kind)+1); e.fill=std::uint8_t(std::clamp(int(q.fill*255),6,255)); e.laid=q.own ? 0 : std::uint16_t(std::max(1,turn[std::size_t(b.at(x,y,z))]-1)); } }
        for (int i=0;i<fine*fine*fine;++i) m.cells[m.at(x*fine+i%fine,y*fine+i/fine%fine,z*fine+i/(fine*fine))]=e; } return m;
}
struct Kept { Block block; Verdict verdict; Recipe recipe; int tried=0, stood=0; };
struct Dice { std::uint64_t r; double roll() { r+=0x9e3779b97f4a7c15ull; std::uint64_t z=r; z=(z^z>>30)*0xbf58476d1ce4e5b9ull; z=(z^z>>27)*0x94d049bb133111ebull; return double((z^z>>31)>>11)*0x1p-53; } int pick(int n) { return std::min(n-1,int(roll()*n)); } double bell() { return (roll()+roll()+roll()+roll()-2)*1.7; } };
/// Trials and errors of many generations: an act more, one less, one done otherwise. At first much is let pass that is worse or would not hold, less and less
/// later. Afterwards hands go over what came out cell by cell. What is given back stands and pays, or it is the untouched ground.
inline Kept live(const Site& s, const Block& from, std::uint64_t seed, int trials=12000, int polish=4000, int again=2) {
    Dice d{(seed^0x5851f42d4c957f2dull)*0xd1342543de82ef95ull}; for (int i=0;i<4;++i) d.r^=std::uint64_t(d.roll()*0x1p52)<<11; Kept best; best.block=from; best.verdict=judge(s,from); const int kinds=int(s.have.size()), sheet=from.nx*from.ny; const double scale=60*std::max(1.,s.time.hand)*std::min<double>(s.people,12), mx=(from.nx-1)/2., my=(from.ny-1)/2.;
    const auto mark=[&](const Verdict& w, double hard) { return w.net-hard*scale*(.35*w.over+.5*w.loose); }; const auto whole=[](const Verdict& w) { return w.over<=0 && w.loose<=0; }; const auto keep=[&](const Verdict& w, const Block& b, const Recipe& r) { if (!whole(w) || w.net<=best.verdict.net) return; const auto sure=judge(s,b); if (whole(sure) && sure.net>best.verdict.net) { best.verdict=sure; best.block=b; best.recipe=r; } };
    const auto fresh=[&](const Recipe& r) { Act a; a.stuff=d.roll()<.45 ? 0 : 3+d.pick(kinds-2); a.square=d.roll()<.5 ? 2 : d.roll()<.5 ? 4 : 9; if (!r.empty() && d.roll()<.7) { const auto& o=r[std::size_t(d.pick(int(r.size())))]; a.x=o.x+d.bell()*o.rx*.5; a.y=o.y+d.bell()*o.ry*.5; a.z=o.z+d.bell()*1.5; const double k=.45+.8*d.roll(); a.rx=o.rx*k; a.ry=o.ry*k; a.rz=o.rz*(.45+.8*d.roll()); a.turn=o.turn; if (d.roll()<.5) a.square=o.square; } else { a.x=mx+d.bell()*4; a.y=my+d.bell()*4; a.z=from.ground+d.bell()*3; a.rx=.6+d.roll()*7; a.ry=d.roll()<.5 ? a.rx : .6+d.roll()*7; a.rz=.6+d.roll()*5; a.turn=d.roll()<.7 ? 0 : d.roll()*kPi; } return a; };
    Recipe r; Fields f; Verdict v=best.verdict;
    for (int k=0;k<trials;++k) {
        const double at=double(k)/trials, heat=scale*(1.5*(1-at)*(1-at)+.01), hard=.15+2.5*at*at; Recipe t=r; const double how=d.roll();
        if (t.empty() || (how<.2 && t.size()<14)) { const auto a=fresh(t); if (d.roll()<.7) t.push_back(a); else t.insert(t.begin()+d.pick(int(t.size())+1),a); if (d.roll()<.3 && t.size()<14) t.push_back(fresh(t)); } else if (how<.32) t.erase(t.begin()+d.pick(int(t.size()))); else if (how<.38 && t.size()>1) std::swap(t[std::size_t(d.pick(int(t.size())))],t[std::size_t(d.pick(int(t.size())))]);
        else if (how<.46) { auto& a=t[std::size_t(d.pick(int(t.size())))]; if (d.roll()<.6 && a.stuff) a.stuff=3+d.pick(kinds-2); else a.square=d.roll()<.4 ? 2 : d.roll()<.5 ? 4 : 9; }
        else { const double far=.25+1.6*(1-at); const int n=d.roll()<.3 ? 2 : 1; for (int q=0;q<n;++q) { auto& a=t[std::size_t(d.pick(int(t.size())))]; switch (d.pick(8)) { case 0: a.x+=d.bell()*far; break; case 1: a.y+=d.bell()*far; break; case 2: a.z+=d.bell()*far; break; case 3: a.rx+=d.bell()*far; break; case 4: a.ry+=d.bell()*far; break; case 5: a.rz+=d.bell()*far; break; case 6: { const double g=1+.25*d.bell()*far; a.rx*=g; a.ry*=g; a.rz*=g; break; } default: { const double g=1+.2*d.bell()*far, x=a.x, y=a.y; for (auto& o:t) { o.x=x+(o.x-x)*g; o.y=y+(o.y-y)*g; o.rx*=g; o.ry*=g; } } } a.rx=std::clamp(a.rx,.55,9.); a.ry=std::clamp(a.ry,.55,9.); a.rz=std::clamp(a.rz,.55,9.); } }
        const Block b=done(s,from,t); ++best.tried; const double least=heat*dmath::log(std::max(d.roll(),1e-12)); auto w=judge(s,b,f={},24,false); if (mark(w,hard)-mark(v,hard)<least) continue; ++best.stood; Fields g; w.over=detail::stands(s,b,g,40,w.worst,(mark(w,hard)-mark(v,hard)-least)/(hard*scale*.35)); if (mark(w,hard)-mark(v,hard)<least) continue; r=t; v=w; keep(w,b,r); if (k%97==0 && at>.5 && best.verdict.net>v.net+scale*2) { r=best.recipe; v=best.verdict; }
    }
    if (best.recipe.empty()) return again>0 ? live(s,from,seed+0x9e3779b97f4a7c15ull,trials,polish,again-1) : best;       // nobody finds everything at the first go
    Block now=best.block; f={}; v=judge(s,now,f,60); std::vector<std::pair<int,std::uint8_t>> undo; const Recipe held=best.recipe;
    for (int k=0;k<polish;++k) { const double at=double(k)/polish, heat=scale*(.04*(1-at)+.001); int i=0; for (int go=0;go<400;++go) { i=now.at(1+d.pick(now.nx-2),1+d.pick(now.ny-2),1+d.pick(now.nz-2)); const bool a=now.s[std::size_t(i)]; if (a!=bool(now.s[std::size_t(i+1)]) || a!=bool(now.s[std::size_t(i-1)]) || a!=bool(now.s[std::size_t(i+now.nx)]) || a!=bool(now.s[std::size_t(i-now.nx)]) || a!=bool(now.s[std::size_t(i+sheet)]) || a!=bool(now.s[std::size_t(i-sheet)])) break; }
        const int side[6]{1,-1,now.nx,-now.nx,sheet,-sheet}; int to=now.s[std::size_t(i+side[d.pick(6)])]; if (d.roll()<.25) to=d.roll()<.5 ? 0 : 3+d.pick(kinds-2); undo.clear(); const auto put=[&](int j) { const int x=j%now.nx, y=j/now.nx%now.ny, z=j/sheet; if (x<1 || y<1 || z<1 || x>now.nx-2 || y>now.ny-2 || z>now.nz-2) return; const int c=to && z<now.ground ? now.born(z) : to==1 || to==2 ? 3 : to; auto& q=now.s[std::size_t(j)]; if (q!=c) { undo.push_back({j,q}); q=std::uint8_t(c); } }; put(i); if (d.roll()<.35) put(i+side[d.pick(6)]); if (undo.empty()) continue;
        ++best.tried; const double least=heat*dmath::log(std::max(d.roll(),1e-12)); auto w=judge(s,now,f,14,false); bool yes=mark(w,2)-mark(v,2)>=least; if (yes) { ++best.stood; w.over=detail::stands(s,now,f,16,w.worst,(mark(w,2)-mark(v,2)-least)/(2*scale*.35)); yes=mark(w,2)-mark(v,2)>=least; } if (yes) { v=w; keep(w,now,held); } else for (std::size_t q=undo.size();q-->0;) now.s[std::size_t(undo[q].first)]=undo[q].second; }
    return best;
}
} // namespace aiverse::genesis::cells
